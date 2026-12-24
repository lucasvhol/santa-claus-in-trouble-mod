// See pit_rescue.hpp.
#include "gameplay/pit_rescue.hpp"

#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/team.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace scit::gameplay::pit {
namespace {

using diagnostics::LogLevel;

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

struct Safe { game::Vec3 pos{}; float yaw = 0.f; bool valid = false; };
Safe g_safe;
void* g_level = nullptr;
int g_episode = -1, g_number = -1;
uint32_t g_step = 0;
int g_logs = 0;
double g_fadeAt = -100.0;
int g_fall = 0;                 // 1: asked for, 2: the pit reaches up to him for this one update
adv::RescueGuard g_guard;
constexpr float kAround = 0.55f;     // m: floor must be there on all four sides
constexpr double kFadeSec = 0.45;
constexpr uint32_t kTypeHurts = 1u << 14;   // the flag the game's enemy loop tests (0x427233)

bool On() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    if (adventure::On()) return true;
    return c.gameplay_enabled && c.pit_rescue && (c.game_mode != 3 || coop::Active());
}

// A new level (also the same one started again): the old spot is gone.
bool SameLevel() {
    void* first = nullptr;
    int e = 0, l = 0;
    if (!game::FirstElement(first) || !game::SessionLevel(e, l)) return false;
    static uint32_t s_run = 0;
    if (first != g_level || e != g_episode || l != g_number || s_run != game::LevelRuns()) {
        s_run = game::LevelRuns();
        g_level = first;
        g_episode = e;
        g_number = l;
        g_safe = Safe{};
    }
    return true;
}

bool DangerNear(const game::Vec3& at) {
    bool close = false;
    game::ForEachElement([&](const game::Element& e) {
        uint32_t tf = 0;
        if ((e.flags & 3) || !game::ReadU32(e.type + game::kTypeFlags, tf) || !(tf & kTypeHurts)) return true;
        float r = 0.5f;
        game::ReadF(e.type + game::kTypeSphereRadius, r);
        const float d = 2.0f + std::clamp(r, 0.f, 3.f);
        const float dx = e.pos.x - at.x, dy = e.pos.y - at.y, dz = e.pos.z - at.z;
        if (dx * dx + dy * dy + dz * dz < d * d) { close = true; return false; }
        return true;
    });
    return close;
}

} // namespace

bool Quiet(const game::Vec3& at) { return !DangerNear(at); }

void GroundStep(void* controller, const game::Vec3& feet) {
    if ((++g_step % 10) != 0 || !(On() || team::On()) || !game::ray::Usable() || !SameLevel()) return;
    const float dx = feet.x - g_safe.pos.x, dy = feet.y - g_safe.pos.y, dz = feet.z - g_safe.pos.z;
    if (g_safe.valid && dx * dx + dy * dy + dz * dz < 1.f) return;
    static const float around[5][2] = { { 0, 0 }, { kAround, 0 }, { -kAround, 0 }, { 0, kAround }, { 0, -kAround } };
    for (const auto& a : around) {
        game::ray::Hit h;
        if (game::ray::Cast(controller, feet.x + a[0], feet.y + 0.5f, feet.z + a[1], 0.f, -1.f, 0.f, 0.9f, h) != 1) return;
        if (h.ny < 0.94f || std::fabs(h.dist - 0.5f) > 0.3f) return;   // within 20 degrees of flat, level with his feet
    }
    if (DangerNear(feet)) return;
    g_safe.pos = feet;
    g_safe.valid = true;
    if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_safe.yaw);
}

bool Frame(bool airborne) {
    if (g_fall || !airborne || !(On() || team::BubbleAllowed()) || !SameLevel() || !g_safe.valid) return false;
    auto* world = static_cast<uint8_t*>(game::World());
    float kill = 0.f;
    game::Vec3 feet{}, v{};
    if (!world || !game::ReadF(world + game::kWorldKillHeight, kill) || !std::isfinite(kill) || !game::GetPos(feet) ||
        !game::GetVelocity(v) || v.y > -1.f || feet.y > kill + adv::CatchMargin(v.y))
        return false;
    if (team::Fell(g_safe.pos, true, "a pit")) { g_fadeAt = Now(); return true; }   // v18
    if (!On()) return false;
    if (!g_guard.Allow(Now())) return false;
    if (adventure::On() && !adventure::OnPit()) return false;   // the last heart: the game's own death
    const game::Vec3 to{ g_safe.pos.x, g_safe.pos.y + 0.15f, g_safe.pos.z };
    if (!game::Teleport(to)) return false;
    if (uint8_t* pl = game::Player()) game::WriteF(pl + game::kPlayerYaw, g_safe.yaw);
    analog::ResetCamera();
    g_fadeAt = Now();
    game::PlaySound(adventure::On() ? "Player_Hurt" : "Player_Respawn", &to, 0.8f);
    game::SpawnPresentSparkle(to, 1);
    if (++g_logs <= 20)
        diagnostics::Logger::Instance().Log(LogLevel::Info, "pit", "caught at %.1f (kill height %.1f), back to (%.1f %.1f %.1f)",
                                            double(feet.y), double(kill), double(to.x), double(to.y), double(to.z));
    return true;
}

using LevelSettingsFn = void(__fastcall*)(uint8_t* world, void* edx);
LevelSettingsFn g_levelSettings = nullptr;
void __fastcall HookLevelSettings(uint8_t* world, void*) {
    g_fall = 0;   // asked for in the level before: its height must not come back in this one
    float before = 0.f, now = 0.f;
    const bool known = game::ReadF(world + game::kWorldKillHeight, before);
    if (known) game::WriteF(world + game::kWorldKillHeight, game::kFirstKillHeight);
    g_levelSettings(world, nullptr);
    if (known && game::ReadF(world + game::kWorldKillHeight, now))
        diagnostics::Logger::Instance().Log(LogLevel::Info, "pit", "this level: Santa dies below %.1f m (the level before: %.1f)", double(now), double(before));
}
void Install() {
    if (!game::Ready()) return;
    g_levelSettings = reinterpret_cast<LevelSettingsFn>(game::Rva<void>(game::kRvaLevelSettings));
    if (!game::PatchCall(game::kRvaLevelSettingsCall, game::kRvaLevelSettings, reinterpret_cast<void*>(&HookLevelSettings)))
        diagnostics::Logger::Instance().Log(LogLevel::Warn, "pit", "the game reads a level's settings elsewhere than expected: a level can keep the deadly height of the one before");
}

// What the log says about a death.
char g_touch[96] = "";
bool g_dead = false;
int g_deaths = 0;
void Touched(const uint8_t* type, const float* pos) {
    uint32_t id = 0, size = 0, room = 0;
    game::Vec3 at{};
    if (!game::ReadU32(type + game::kTypeId, id) || !game::ReadF(pos, at.x) || !game::ReadF(pos + 1, at.y) || !game::ReadF(pos + 2, at.z)) return;
    // The type's name, a std::string right after its number: up to 15 letters inside it, longer ones elsewhere.
    const uint8_t* s = type + game::kTypeId + 4;
    char name[32] = "?";
    void* text = const_cast<uint8_t*>(s);
    if (game::ReadU32(s + 16, size) && game::ReadU32(s + 20, room) && size > 0 && size < 200 && room >= size && (room < 16 || game::ReadPtr(s, text))) {
        uint32_t i = 0, four = 0;
        for (; i < size && i < sizeof name - 1; ++i) {
            if (i % 4 == 0 && !game::ReadU32(static_cast<uint8_t*>(text) + i, four)) break;
            name[i] = char(four >> (i % 4 * 8));
        }
        name[i] = 0;
    }
    snprintf(g_touch, sizeof g_touch, "touched %s (%u) at (%.1f %.1f %.1f)", name, id, double(at.x), double(at.y), double(at.z));
}
void Struck(const char* by) { snprintf(g_touch, sizeof g_touch, "%s", by); }
void Watch() {
    float death = -1.f;
    uint8_t* pl = game::Player();
    if (!pl || !game::ReadF(pl + game::kPlayerDeath, death)) return;
    const bool dead = death >= 0.f;
    if (dead && !g_dead && ++g_deaths <= 200) {
        game::Vec3 feet{};
        float kill = 0.f;
        auto* world = static_cast<uint8_t*>(game::World());
        game::GetPos(feet);
        if (world) game::ReadF(world + game::kWorldKillHeight, kill);
        char fell[64];
        snprintf(fell, sizeof fell, "fell below %.1f m", double(kill));
        diagnostics::Logger::Instance().Log(LogLevel::Info, "pit", "Santa died at (%.1f %.1f %.1f): %s", double(feet.x), double(feet.y), double(feet.z), g_fall == 2 ? "sent back to the checkpoint" : g_touch[0] ? g_touch : fell);
    }
    g_dead = dead;
    g_touch[0] = 0;
}

uint8_t* g_fallWorld = nullptr;
float g_fallHeight = 0.f;
void FallNow() { if (!g_fall) g_fall = 1; }
void Step() {
    if (!g_fall) return;
    auto* world = static_cast<uint8_t*>(game::World());
    if (g_fall == 2) {
        if (world && world == g_fallWorld) game::WriteF(world + game::kWorldKillHeight, g_fallHeight);
        g_fall = 0;
        return;
    }
    game::Vec3 feet{};
    g_fall = 0;
    if (!world || !game::GetPos(feet) || !game::ReadF(world + game::kWorldKillHeight, g_fallHeight) || !std::isfinite(g_fallHeight)) return;
    g_fallWorld = world;
    if (!game::WriteF(world + game::kWorldKillHeight, feet.y + 50.f)) return;
    g_fall = 2;
    g_fadeAt = Now();
    diagnostics::Logger::Instance().Log(LogLevel::Info, "pit", "back to the checkpoint, from the pause menu");
}

bool LastSafe(game::Vec3& at, float& yaw) {
    if (!g_safe.valid || !SameLevel() || !g_safe.valid) return false;
    at = g_safe.pos;
    yaw = g_safe.yaw;
    return true;
}
void StartFade() { g_fadeAt = Now(); }

float Fade() { return float(std::clamp(1.0 - (Now() - g_fadeAt) / kFadeSec, 0.0, 1.0)); }

} // namespace scit::gameplay::pit
