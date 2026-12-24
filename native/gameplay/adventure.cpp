// See adventure.hpp.
#include "gameplay/adventure.hpp"

#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/creature_brain.hpp"
#include "gameplay/moves.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <tuple>
#include <vector>

namespace scit::gameplay::adventure {
namespace {

using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char b[200];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "adventure", "%s", b);
}
double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

adv::Hearts g_hearts;
adv::Recovery g_recovery;
int g_episode = -1, g_level = -1;
double g_protectUntil = 0.0, g_hurtAt = -100.0, g_noteAt = -100.0;
const char* g_note = "";
bool g_wasDead = false;
uint32_t g_seed = 0;
int g_logs = 0;

struct Foe { int hits = 0; double stunUntil = 0.0; };
std::map<uint8_t*, Foe> g_foes;             // creatures hit in this level

// A heart piece counts once per chapter, also when its present comes back with a respawn or a restart:
// known by its level and place.
using PieceKey = std::tuple<int, int, int, int>;
struct Piece { uint8_t* elem; PieceKey key; };
std::vector<Piece> g_pieces;
std::set<PieceKey> g_taken;
bool g_scanned = false;

void Note(const char* text) { g_note = text; g_noteAt = Now(); }

int HitsOf(const uint8_t* elem) {
    void* type = nullptr;
    uint32_t id = 0;
    if (!game::ReadPtr(elem + game::kElemType, type) || !type || !game::ReadU32(static_cast<uint8_t*>(type) + game::kTypeId, id)) return 1;
    return brain::Hits(brain::KindOf(id), On(), herd::Rules().tough);
}

void Scan() {
    g_pieces.clear();
    std::vector<uint8_t*> elems;
    moves::OffTrailPresents(elems);
    if (elems.empty()) return;              // not loaded yet, or none: looked at again next frame
    for (uint8_t* el : elems) {
        game::Element e{};
        void* next = nullptr;
        if (!game::ReadElement(el, e, next)) continue;
        g_pieces.push_back({ el, { g_level, int(std::lround(e.pos.x * 4)), int(std::lround(e.pos.y * 4)), int(std::lround(e.pos.z * 4)) } });
    }
    g_scanned = true;
    Log("level %d-%d: %d heart pieces, %d of %d hearts", g_episode, g_level, int(g_pieces.size()), g_hearts.now, g_hearts.max);
}

} // namespace

bool On() {
    return core::AdventureLike(core::PluginMain::Instance().GetConfig().game_mode) && !coop::Active() && game::InLevel();
}

bool Absorb(uint8_t* elem, const game::Vec3& feet, const game::Vec3&, bool dashing, bool& knock, int hearts) {
    knock = false;
    if (!On()) return false;
    const double now = Now();
    const auto it = g_foes.find(elem);
    if (dashing || now < g_protectUntil || (it != g_foes.end() && now < it->second.stunUntil)) return true;
    g_hurtAt = now;
    if (!g_hearts.Hurt(hearts)) { Log("the last heart"); return false; }
    g_protectUntil = now + adv::kProtect;
    knock = true;
    game::PlaySound("Player_Hurt", &feet, 1.0f);
    if (++g_logs <= 30) Log("hurt: %d of %d hearts left", g_hearts.now, g_hearts.max);
    return true;
}

int Worth(int damage, bool twice) { return (damage >= 3 ? 2 : 1) * (twice ? 2 : 1); }
bool Count(uint8_t* elem, int hits, bool stuns) {
    Foe& f = g_foes[elem];
    f.hits += hits;
    if (f.hits >= HitsOf(elem)) { g_foes.erase(elem); return true; }
    if (stuns) f.stunUntil = std::max(f.stunUntil, Now() + adv::kStun);
    return false;
}
bool Strike(uint8_t* elem, const game::Vec3& at, int damage, bool twice, bool stuns) {
    Foe& f = g_foes[elem];
    const bool finish = twice && On() && core::Nightmare(core::PluginMain::Instance().GetConfig());   // v38: after a parry
    f.hits += On() ? damage * (twice ? 2 : 1) : Worth(damage, twice);   // outside Adventure one hit is one hit (a ground pound two)
    if (finish) f.hits += HitsOf(elem) <= 3 ? 3 : damage;   // the small ones at once, x3 on the big ones
    const int total=HitsOf(elem);
    if(On()){
        // A rising arc for a counter, a low expanding ring for a finisher.
        const bool down=f.hits>=total;
        const int count=down?6:twice?4:1;
        for(int j=0;j<count;++j){
            const float angle=6.283185f*float(j)/float(count);
            const float radius=down?.50f:twice?.32f:0.f;
            game::SpawnPresentSparkle({at.x+radius*std::cos(angle),at.y+.22f+(twice?.17f*j:.08f*(j%2)),at.z+radius*std::sin(angle)},twice?2:down?1:0);
        }
    }
    if (f.hits < total) {
        if (stuns) {
            // Reward counters without turning ordinary swings into a permanent stun.
            const double bonus=On() && twice?.14:On() && damage>=3?.08:0.;
            f.stunUntil=std::max(f.stunUntil,Now()+adv::kStun+bonus);
        }
        return false;
    }
    g_foes.erase(elem);
    if (!On()) return true;
    if (!g_seed) g_seed = GetTickCount() | 1u;
    const bool regular = core::PluginMain::Instance().GetConfig().game_mode == 4;
    if (g_recovery.Award(adv::DropsHeart(g_seed), g_hearts.now, regular) && g_hearts.Heal()) {
        Note("+1 heart");
        game::PlaySound("Player_Extralife", &at, 0.6f);
        game::SpawnPresentSparkle(at, 2);
    }
    return true;
}

void Stun(uint8_t* elem, double seconds) {
    Foe& f = g_foes[elem];
    f.stunUntil = std::fmax(f.stunUntil, Now() + seconds);
}
bool Stunned(uint8_t* elem) {
    const auto it = g_foes.find(elem);
    return it != g_foes.end() && Now() < it->second.stunUntil;
}
void HitsLeft(uint8_t* elem, int& left, int& total) {
    game::Element e{};
    void* next = nullptr;
    left = total = 0;
    if (!elem || !game::ReadElement(elem, e, next) || !e.type) return;
    total = HitsOf(elem);
    const auto it = g_foes.find(elem);
    left = total - (it != g_foes.end() ? it->second.hits : 0);
}

bool OnPit() {
    const double now = Now();
    g_hurtAt = now;
    if (!g_hearts.Hurt()) return false;
    g_protectUntil = now + adv::kProtect;
    if (++g_logs <= 30) Log("fell: %d of %d hearts left", g_hearts.now, g_hearts.max);
    return true;
}

void Frame(bool newLevel, int episode, int level) {
    if (newLevel) {
        // Hearts and pieces last for a chapter: a new chapter, or its first level, starts over.
        if (episode != g_episode || level == 1) { g_hearts = adv::Hearts{}; g_taken.clear(); }
        g_episode = episode;
        g_level = level;
        g_recovery = {};
        g_hearts.Refill();
        g_foes.clear();
        g_pieces.clear();
        g_scanned = false;
        g_wasDead = false;
        g_protectUntil = 0.0;
    }
    if (On() && !g_scanned) Scan();
    float death = -1.f;
    uint8_t* pl = game::Player();
    const bool dead = pl && game::ReadF(pl + game::kPlayerDeath, death) && death >= 0.f;
    if (dead && On()) g_hearts.now = 0;
    if (dead || g_hearts.now != 1 || !On()) g_recovery = {};
    if (!dead && g_wasDead) { g_hearts.Refill(); g_foes.clear(); g_protectUntil = Now() + adv::kProtect; }
    g_wasDead = dead;
    if (!On()) return;
    for (const Piece& p : g_pieces) {
        uint32_t flags = 0;
        if (!game::ReadU32(p.elem + game::kElemFlags, flags) || !(flags & 1) || !g_taken.insert(p.key).second) continue;
        const bool full = g_hearts.max >= adv::kMaxHearts;
        const bool heart = g_hearts.AddPiece();
        game::Vec3 feet{};
        if (heart && game::GetPos(feet)) {
            game::PlaySound("Player_Extralife", &feet, 1.0f);
            game::SpawnPresentSparkle(feet, 2);
        }
        Note(heart ? "New heart!" : full ? "All hearts found" : "Heart piece");
        Log("heart piece: %d of %d, %d hearts", g_hearts.pieces, adv::kPiecesPerHeart, g_hearts.max);
    }
}

void Leave() { g_foes.clear(); g_pieces.clear(); g_scanned = false; }

View Get() {
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "adventure");
    }();
    View v;
    if (preview) {
        v.show = true;
        v.hearts = 3; v.max = 5; v.pieces = 2; v.pieces_left = 4; v.pieces_total = 6;
        char buf[64]{};
        GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf);
        if (strstr(buf, "full")) { v.hearts = v.max = 6; v.pieces = 0; v.pieces_left = 0; }
        if (strstr(buf, "low")) { v.hearts = 1; v.max = 3; v.pieces = 0; v.pieces_left = 6; }
        if (strstr(buf, "three")) { v.hearts = v.max = 5; v.pieces = 3; v.note = "Heart piece"; v.note_age = 1.f; }
        return v;
    }
    if (!On()) return v;
    const double now = Now();
    v.show = true;
    v.hearts = g_hearts.now;
    v.max = g_hearts.max;
    v.pieces = g_hearts.pieces;
    v.pieces_total = int(g_pieces.size());
    for (const Piece& p : g_pieces) v.pieces_left += g_taken.count(p.key) ? 0 : 1;
    v.hurt = float(std::fmax(0.0, 1.0 - (now - g_hurtAt) / 0.6));
    v.note = g_note;
    v.note_age = float(now - g_noteAt);
    return v;
}

} // namespace scit::gameplay::adventure
