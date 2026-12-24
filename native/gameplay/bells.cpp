// See bells.hpp.
#include "gameplay/bells.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/moves.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>

namespace scit::gameplay::bells {
namespace {

struct Hidden { uint8_t* elem; game::Vec3 pos; bool found; };
std::vector<Hidden> g_hidden;
int g_bells = 0;
bool g_scanned = false, g_wasDead = false;
double g_safeUntil = 0, g_rangAt = -100, g_foundAt = -100, g_glintAt = 0;

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
int Choice() { return core::PluginMain::Instance().GetConfig().bells; }
int AtStart() { return Choice() == 2 ? 1 : 0; }

void Scan() {
    std::vector<uint8_t*> elems;
    moves::OffTrailPresents(elems);
    if (elems.empty()) return;   // not loaded yet, or none: looked at again next frame
    std::vector<Hidden> all;
    for (uint8_t* el : elems) {
        game::Element e{};
        void* next = nullptr;
        if (game::ReadElement(el, e, next)) all.push_back({ el, e.pos, (e.flags & 1) != 0 });
    }
    // The same ones every time, whatever order the game keeps them in.
    std::sort(all.begin(), all.end(), [](const Hidden& a, const Hidden& b) { return a.pos.z != b.pos.z ? a.pos.z < b.pos.z : a.pos.x < b.pos.x; });
    g_hidden.clear();
    for (int i : Pick(int(all.size()))) g_hidden.push_back(all[size_t(i)]);
    g_scanned = true;
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "bells", "%d hidden among %d presents off the way, %d at the start", int(g_hidden.size()), int(all.size()), AtStart());
}

} // namespace

std::vector<int> Pick(int presents) {
    std::vector<int> v;
    const int n = std::min(presents, kHidden);
    for (int i = 0; i < n; ++i) v.push_back((2 * i + 1) * presents / (2 * n));
    return v;
}

bool On() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    return !core::kDefinitive && c.bells > 0 && !core::AdventureLike(c.game_mode) && !shooter::Active() && !night::Active() && game::InLevel();
}

void Frame(bool newLevel) {
    if (newLevel) { Leave(); g_bells = AtStart(); }
    if (!On()) return;
    if (!g_scanned) Scan();
    float death = -1.f;
    uint8_t* pl = game::Player();
    const bool dead = pl && game::ReadF(pl + game::kPlayerDeath, death) && death >= 0.f;
    if (g_wasDead && !dead) { g_bells = AtStart(); g_safeUntil = Now() + kSafe; }   // a new life
    g_wasDead = dead;
    const double now = Now();
    game::Vec3 feet{};
    const bool here = game::GetPos(feet), glint = now >= g_glintAt;
    if (glint) g_glintAt = now + 0.9;
    for (Hidden& h : g_hidden) {
        uint32_t flags = 0;
        if (h.found || !game::ReadU32(h.elem + game::kElemFlags, flags)) continue;
        if (flags & 1) {   // taken: once a level, also when the present comes back with a new life
            h.found = true;
            g_bells = std::min(kMost, g_bells + 1);
            g_foundAt = now;
            game::PlaySound("Player_Extralife", &h.pos, 0.6f);
            game::SpawnPresentSparkle(h.pos, 2);
        } else if (glint && here) {   // it glitters, so one can tell which present it is
            const float dx = h.pos.x - feet.x, dy = h.pos.y - feet.y, dz = h.pos.z - feet.z;
            if (dx * dx + dy * dy + dz * dz < 30.f * 30.f) game::SpawnPresentSparkle({ h.pos.x, h.pos.y + 0.5f, h.pos.z }, 2);
        }
    }
}
void Leave() {
    g_hidden.clear();
    g_scanned = g_wasDead = false;
    g_bells = 0;
    g_safeUntil = 0;
}
bool Absorb() {
    if (!On()) return false;
    const double now = Now();
    if (now < g_safeUntil) return true;
    if (g_bells <= 0 && !endless) return false;
    if (!endless) --g_bells;
    g_safeUntil = now + kSafe;
    creature_ai::Breathe();
    g_rangAt = now;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        game::PlaySound("Player_Hurt", &feet, 0.7f);
        game::SpawnPresentSparkle({ feet.x, feet.y + 1.f, feet.z }, 1);
    }
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "bells", "one took a hit, %d left", g_bells);
    return true;
}
View Get() {
    static const bool preview = [] { char b[32]{}; return GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b) && std::strstr(b, "bells"); }();
    if (preview) return { true, 2, 1, 100.f, 0.6f };
    View v;
    if (!On()) return v;
    const double now = Now();
    v.show = true;
    v.bells = g_bells;
    for (const Hidden& h : g_hidden) v.left += h.found ? 0 : 1;
    v.rang = float(now - g_rangAt);
    v.found = float(now - g_foundAt);
    return v;
}

} // namespace scit::gameplay::bells
