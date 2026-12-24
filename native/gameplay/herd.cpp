// See herd.hpp; the numbers are explained in herd_math.hpp and docs/ENGINE_NOTES.md "Creatures".
#include "gameplay/herd.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/moves.hpp"
#include "shooter/duo_math.hpp"
#include "shooter/shooter.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace scit::gameplay::herd {
namespace {

uint32_t g_logs = 0;
void Log(const char* fmt, ...) {
    if (++g_logs > 120) return;
    char b[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "herd", "%s", b);
}
double Now() {
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

constexpr uint32_t kLevelArray = 0x13BC, kLevelCount = 0x1CC37C, kElemSize = 0xBC, kMost = 10000, kElemPhase = 0x80;
constexpr uint32_t kShuttle = 12, kSlider = 18, kPenguin = 12;   // two behaviours, and a number in elements.txt

struct Known {
    uint8_t* elem; uint8_t* type;
    uint32_t index, id, behaviour;          // behaviour: at the start of the level
    Keeper keeper;
    float own = 0.f, now = 0.f, until[3]{}; // its own speed, the one it was given to come in step, and the point up to which it has that. now 0: its own
};
std::vector<Known> g_all;
struct Doll {
    uint32_t index;
    uint8_t* elem;
    uint8_t* type;
    Path path;                      // how it walked here before: back to that when its owner is gone without a word
    float rest[3]{};                // from where it is told to be to where it was drawn, fading
    double since = 0, quiet = 0;
    uint32_t what = 0;
    bool used = false, here = true; // used: the double hit of this parry
    bool penguin = false;
};
std::vector<Doll> g_dolls;
struct Ball { uint8_t* elem; uint32_t id; bool mine, back; float life; };
std::vector<Ball> g_balls;
uint32_t g_ballId = 0, g_nudged = 0, g_putThere = 0, g_said = 0, g_heard = 0;
double g_ballsAt = 0;

bool Read3(const uint8_t* p, float out[3]) {
    for (int i = 0; i < 3; ++i) if (!game::ReadF(p + 4 * i, out[i]) || !std::isfinite(out[i])) return false;
    return true;
}
void Write3(uint8_t* p, const float v[3]) { for (int i = 0; i < 3; ++i) game::WriteF(p + 4 * i, v[i]); }
float Of(const uint8_t* p) { float f = 0.f; return game::ReadF(p, f) && std::isfinite(f) ? f : 0.f; }
bool Alive(const uint8_t* elem) { uint32_t f = 3; return elem && game::ReadU32(elem + game::kElemFlags, f) && !(f & 3u); }
Known* Find(uint32_t index) {
    const auto it = std::lower_bound(g_all.begin(), g_all.end(), index, [](const Known& k, uint32_t i) { return k.index < i; });
    return it != g_all.end() && it->index == index ? &*it : nullptr;
}
Doll* DollOf(const uint8_t* elem) {
    for (Doll& d : g_dolls) if (d.elem == elem) return &d;
    return nullptr;
}
bool ReadPath(const uint8_t* elem, Path& p) {
    p.speed = Of(elem + game::kElemSpeed);
    p.yaw = Of(elem + game::kElemYaw);
    return Read3(elem + game::kElemPos, p.pos) && Read3(elem + game::kElemPrev, p.from) && Read3(elem + game::kElemTarget, p.to);
}
void WritePath(const Known& k, const Path& p, bool turn) {
    Write3(k.elem + game::kElemPos, p.pos);
    Write3(k.elem + game::kElemPrev, p.from);
    Write3(k.elem + game::kElemTarget, p.to);
    game::WriteF(k.elem + game::kElemSpeed, p.speed);
    if (turn) game::WriteF(k.elem + game::kElemYaw, p.yaw);
    const float dx = p.to[0] - p.from[0], dz = p.to[2] - p.from[2];
    float to = p.yaw;
    if (dx * dx + dz * dz > 1e-4f) { to = 180.f - std::atan2(dx, dz) * 57.29578f; if (to >= 360.f) to -= 360.f; }
    game::WriteF(k.elem + game::kElemYawTo, to);
}
// A penguin the game itself lets slide along its path: only while this Santa is in line with it, so it is this player's for so long.
bool Slides(const Known& k) {
    if (k.id != kPenguin) return false;
    const float roll = Of(k.type + game::kTypeMisc), v = Of(k.elem + game::kElemSpeed);
    return roll > 0.5f && v == roll && v != Of(k.type + game::kTypeSpeed);
}
// In step again: at the next point of its path it takes its own speed back (some kinds do that by themselves, some never).
void GiveSpeed(Known& k) {
    float to[3];
    if (k.now == 0.f || (Read3(k.elem + game::kElemTarget, to) && One(to, k.until))) return;
    if (Of(k.elem + game::kElemSpeed) == k.now) game::WriteF(k.elem + game::kElemSpeed, k.own);
    k.now = 0.f;
}
bool MineNow(const Known& k) { return creature_ai::Off(k.elem) || hazards::Diving(k.elem) || shooter::Dives(k.elem) || Slides(k); }
void BackToPath(const Known& k, const Path& p, bool turn) {
    WritePath(k, p, turn);
    creature_ai::PlayRate(k.elem, k.type, 1.f);
    if (k.id == kPenguin) game::SetClip(k.elem, 0u, 0.2f);
}

// ---- snowballs: each one that leaves a hand here flies in the other game too ----
void Balls() {
    const double now = Now();
    if (now - g_ballsAt < 0.02) return;
    g_ballsAt = now;
    static std::vector<uint8_t*> seen;
    seen.clear();
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != game::kBehaviourBullet || (e.flags & 3)) return true;
        seen.push_back(e.elem);
        const float life = Of(e.elem + game::kElemLife);
        Ball* b = nullptr;
        for (Ball& q : g_balls) if (q.elem == e.elem) b = &q;
        const bool back = moves::BallBack(e.elem);
        if (b && life > b->life + 0.4f && !back) { *b = g_balls.back(); g_balls.pop_back(); b = nullptr; }   // its place in the list was used again
        if (!b) {
            if (g_balls.size() >= 48) return true;
            float to[3]{}, from[3]{ e.pos.x, e.pos.y, e.pos.z };
            const float speed = Of(e.elem + game::kElemSpeed);
            g_balls.push_back({ e.elem, ++g_ballId, true, back, life });
            if (!Read3(e.elem + game::kElemTarget, to) || speed < 0.5f || back) return true;
            Tell(kBall, moves::ThrowerOf(e.elem), from, to[0], to[1], to[2], speed, float(g_ballId));
            return true;
        }
        b->life = life;
        if (back && !b->back) {
            b->back = true;
            const float at[3]{ e.pos.x, e.pos.y, e.pos.z };
            Tell(kBallBack, nullptr, at, float(b->id), b->mine ? 1.f : 0.f);
        }
        return true;
    });
    std::erase_if(g_balls, [](const Ball& b) { return std::find(seen.begin(), seen.end(), b.elem) == seen.end(); });
}

} // namespace

core::CreatureSet Rules() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    if (!coop::Active() || shooter::On()) return core::ResolveCreatures(c, false);   // (Blizzard's copy of the settings has the leader's already)
    bool attacks = false;
    return Unpack(coop::TeamNow().rules.beasts, attacks);
}
bool OwnAttacks() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    if (!coop::Active() || shooter::On()) return c.creature_attacks != 0 && core::ResolveCreatures(c, false).fights;
    bool attacks = false;
    Unpack(coop::TeamNow().rules.beasts, attacks);
    return attacks;
}

uint32_t IndexOf(const uint8_t* elem) {
    const auto* level = static_cast<const uint8_t*>(game::Level());
    uint32_t count = 0;
    if (!level || !elem || elem < level + kLevelArray || !game::ReadU32(level + kLevelCount, count)) return kScNone;
    const size_t off = size_t(elem - (level + kLevelArray));
    return off % kElemSize == 0 && off / kElemSize < std::min(count, kMost) ? uint32_t(off / kElemSize) : kScNone;
}

void Forget() { g_all.clear(); g_dolls.clear(); g_balls.clear(); }
void NewLevel() {
    Forget();
    g_logs = g_nudged = g_putThere = g_said = g_heard = 0;
    game::ForEachElement([&](const game::Element& e) {
        const uint32_t index = IndexOf(e.elem);
        if (index == kScNone || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == kShuttle) || !game::IsCreatureType(e.type)) return true;
        uint32_t id = 0;
        game::ReadU32(e.type + game::kTypeId, id);
        g_all.push_back({ e.elem, e.type, index, id, e.behaviour, {} });
        return true;
    });
    std::sort(g_all.begin(), g_all.end(), [](const Known& a, const Known& b) { return a.index < b.index; });
}

bool Shared() { return coop::Together(); }
bool Lives(const uint8_t* elem) { return Alive(elem); }
uint32_t State(const uint8_t* elem) {
    if (g_dolls.empty()) return 0;
    const Doll* d = DollOf(elem);
    return !d ? 0u : d->what | kPuppet | (Now() < d->quiet ? uint32_t(kHarmless) : 0u);
}
bool Busy(const uint8_t* elem) { return Puppet(elem) || hazards::Diving(elem) || creature_ai::Off(elem); }
float OwnSpeed(const uint8_t* elem, float speed) {
    if (!Shared()) return speed;
    for (const Known& k : g_all) if (k.elem == elem) return k.now != 0.f && k.now == speed ? k.own : speed;
    return speed;
}
bool TakeOpen(const uint8_t* elem) {
    Doll* d = g_dolls.empty() ? nullptr : DollOf(elem);
    if (!d || !(d->what & kOpen) || d->used) return false;
    return d->used = true;
}
void Quiet(const uint8_t* elem, float seconds) {
    if (Doll* d = DollOf(elem)) d->quiet = std::max(d->quiet, Now() + seconds);
}
void Tell(Told kind, const uint8_t* elem, const float at[3], float a, float b, float c, float d, float e, float f) {
    if (!Shared()) return;
    static constexpr const char* kName[] = { "?", "a hit", "a parry", "dizzy", "an attack on the ground", "a rolling snowball", "a mark", "a snowball", "a snowball hit back" };
    if (kind != kMark && ++g_said <= 60) Log("told: %s of creature #%d (%.2f %.2f %.2f)", kName[size_t(kind) < std::size(kName) ? size_t(kind) : 0], elem ? int(IndexOf(elem)) : -1, double(a), double(b), double(c));
    coop::TellPartner({ uint32_t(kind), elem ? IndexOf(elem) : kScNone, { at[0], at[1], at[2] }, { a, b, c, d, e, f } });
}

const std::vector<ScBeast>& Mine() {
    static std::vector<ScBeast> out;
    out.clear();
    for (Known& k : g_all) GiveSpeed(k);
    if (!Shared()) return out;
    creature_ai::Mine(out);
    hazards::Mine(out);
    shooter::Mine(out);
    for (const Known& k : g_all) {
        if (k.id != kPenguin || !Slides(k) || !Alive(k.elem) || Puppet(k.elem) || creature_ai::Off(k.elem)) continue;
        float at[3];
        if (Read3(k.elem + game::kElemPos, at)) out.push_back({ k.index, { at[0], at[1], at[2] }, Of(k.elem + game::kElemYaw), kSlides, uint32_t(kRateOne) });
    }
    if (out.size() > kScMostBeasts) out.resize(kScMostBeasts);
    Balls();
    return out;
}

void Show(const ScBeast* list, uint32_t n) {
    const double now = Now();
    for (Doll& d : g_dolls) d.here = false;
    for (uint32_t i = 0; i < n; ++i) {
        const ScBeast& b = list[i];
        const Known* k = Find(b.index);
        const float at[3]{ b.pos.x, b.pos.y, b.pos.z };
        if (!k || !Alive(k->elem) || !std::isfinite(at[0] + at[1] + at[2] + b.yaw) || shooter::GoesDown(k->elem)) continue;
        Doll* d = DollOf(k->elem);
        if (!d) {
            Doll fresh{ b.index, k->elem, k->type };
            float was[3]{};
            if (!Read3(k->elem + game::kElemPos, was)) continue;
            const bool ran = creature_ai::LetGo(k->elem, fresh.path) || hazards::LetGo(k->elem, fresh.path) || shooter::LetGo(k->elem, fresh.path);   // both had noticed their player: the leader's word counts
            if (!ran && !ReadPath(k->elem, fresh.path)) continue;
            if (Apart(was, at) < 4.f) for (int j = 0; j < 3; ++j) fresh.rest[j] = was[j] - at[j];
            fresh.since = now;
            if (Known* own = Find(b.index); own && own->now != 0.f) {   // not at the speed it had to come in step
                if (!ran && fresh.path.speed == own->now) fresh.path.speed = own->own;
                own->now = 0.f;
            }
            fresh.penguin = k->id == kPenguin;
            g_dolls.push_back(fresh);
            d = &g_dolls.back();
            Log("creature #%u (%u) is after the partner%s", b.index, k->id, ran ? ": this game lets go of it" : "");
        }
        d->here = true;
        const uint32_t before = d->what;
        d->what = b.what & 0xFFFFu;
        if (!(d->what & kOpen)) d->used = false;
        const float left = std::exp(-float(now - d->since) / 0.08f);
        float x = 0.f, z = 1.f;
        Ahead(b.yaw, x, z);
        const float pos[3]{ at[0] + d->rest[0] * left, at[1] + d->rest[1] * left, at[2] + d->rest[2] * left };
        // It stands: what it goes to is a step ahead and its speed 0. A sliding kind looks up instead, or the game sees this Santa in line with it.
        const bool up = d->penguin;
        const float to[3]{ up ? pos[0] : pos[0] + 0.6f * x, up ? pos[1] + 0.6f : pos[1], up ? pos[2] : pos[2] + 0.6f * z };
        Write3(k->elem + game::kElemPos, pos);
        Write3(k->elem + game::kElemPrev, pos);
        Write3(k->elem + game::kElemTarget, to);
        game::WriteF(k->elem + game::kElemSpeed, 0.f);
        game::WriteF(k->elem + game::kElemYaw, b.yaw);
        game::WriteF(k->elem + game::kElemYawTo, b.yaw);
        creature_ai::PlayRate(k->elem, k->type, float(b.rate) / kRateOne);
        if (d->penguin) game::SetClip(k->elem, d->what & kSlides ? 2u : 0u, 0.2f);
        if (const uint32_t rises = d->what & ~before) creature_ai::PuppetCue(k->elem, rises);
    }
    for (size_t i = 0; i < g_dolls.size();) {
        if (g_dolls[i].here) { ++i; continue; }
        const Doll d = g_dolls[i];
        g_dolls[i] = g_dolls.back();
        g_dolls.pop_back();
        if (const Known* k = Find(d.index); k && !shooter::GoesDown(k->elem)) BackToPath(*k, d.path, true);   // beaten, or its owner fell silent: as it was here
    }
}

const std::vector<ScWalk>& Walks(uint32_t only) {
    static std::vector<ScWalk> out;
    out.clear();
    for (const Known& k : g_all) {
        if (only != kScNone ? k.index != only : k.behaviour == 16 || k.behaviour == kShuttle) continue;   // 16 stands, 12 goes with the moving pieces
        Path p;
        uint32_t phase = 0;
        if (!Alive(k.elem) || Puppet(k.elem) || MineNow(k) || !ReadPath(k.elem, p)) continue;
        if (k.behaviour == kShuttle) game::ReadU32(k.elem + kElemPhase, phase);
        out.push_back({ k.index, { p.pos[0], p.pos[1], p.pos[2] }, { p.from[0], p.from[1], p.from[2] }, { p.to[0], p.to[1], p.to[2] }, p.speed, p.yaw, phase });
    }
    return out;
}

void Put(const uint8_t* walks, uint32_t count, bool freed) {
    for (uint32_t i = 0; i < count; ++i) {
        ScWalk w;
        memcpy(&w, walks + i * sizeof w, sizeof w);
        Known* k = Find(w.index);
        Path theirs{ { w.pos.x, w.pos.y, w.pos.z }, { w.from.x, w.from.y, w.from.z }, { w.to.x, w.to.y, w.to.z }, w.speed, w.yaw }, mine;
        if (!k || !Sane(theirs) || !Alive(k->elem)) continue;
        if (freed) {
            std::erase_if(g_dolls, [&](const Doll& d) { return d.index == w.index; });
            if (MineNow(*k)) continue;
            BackToPath(*k, theirs, true);
            if (k->behaviour == kShuttle) game::WriteU32(k->elem + kElemPhase, w.phase & 3u);
            k->keeper = {};
            k->now = 0.f;
            Log("creature #%u goes its way again", w.index);
            continue;
        }
        if (Puppet(k->elem) || MineNow(*k) || !ReadPath(k->elem, mine)) continue;
        const float behind = Behind(mine, theirs), v = SpeedFor(mine, theirs);
        switch (k->keeper.Do(behind, v > 0.f)) {
        case Fix::Speed:
            if (k->now == 0.f) k->own = mine.speed;
            k->now = v;
            std::copy_n(mine.to, 3, k->until);
            game::WriteF(k->elem + game::kElemSpeed, v);   // until the next point of its path
            if (++g_nudged <= 6) Log("creature #%u is %.2f s %s: %.2f m/s until its next point", w.index, double(std::fabs(behind)), behind > 0.f ? "behind" : "ahead", double(v));
            break;
        case Fix::There:
            WritePath(*k, theirs, true);
            k->now = 0.f;
            if (++g_putThere <= 12) Log("creature #%u was elsewhere (%.2f s): put where the leader has it", w.index, double(behind));
            break;
        default: break;
        }
    }
}

void Hear(const ScTell& t) {
    const float at[3]{ t.pos.x, t.pos.y, t.pos.z };
    for (float x : at) if (!std::isfinite(x) || std::fabs(x) > 1e5f) return;
    for (float x : t.a) if (!std::isfinite(x) || std::fabs(x) > 1e6f) return;
    Known* k = t.index == kScNone ? nullptr : Find(t.index);
    uint8_t* elem = k && Alive(k->elem) ? k->elem : nullptr;
    if (t.kind >= shooter::duo::kWound) { shooter::Hear(t, elem); return; }   // v125
    if (t.kind != kMark && ++g_heard <= 60) Log("heard: kind %u of creature #%d at %.1f %.1f %.1f (%.2f %.2f %.2f)", t.kind, int(t.index), double(at[0]), double(at[1]), double(at[2]), double(t.a[0]), double(t.a[1]), double(t.a[2]));
    switch (t.kind) {
    case kHit: {
        if (!elem) return;
        const game::Vec3 head{ Of(elem + game::kElemPos), Of(elem + game::kElemPos + 4) + 0.9f, Of(elem + game::kElemPos + 8) };
        game::SpawnPresentSparkle(head, 0);
        game::PlaySound("Shoot_01", &head, 0.5f);
        if (adventure::Count(elem, std::clamp(int(t.a[0]), 1, 9), t.a[1] != 0.f)) {   // both hit it at once, and together it was enough
            uint32_t flags = 0;
            if (game::ReadU32(elem + game::kElemFlags, flags)) game::WriteU32(elem + game::kElemFlags, flags | 1u);
            Log("creature #%u: the partner's hit was the last it took", t.index);
        } else creature_ai::Struck(elem, 0, at, 0.f);
        return;
    }
    case kParried: if (elem) creature_ai::Struck(elem, 1, at, 0.f); return;
    case kDizzy: if (elem) creature_ai::Struck(elem, 2, at, std::clamp(t.a[0], 0.1f, 6.f)); return;
    case kZone:
    case kRoll:
    case kMark: hazards::Hear(t, k ? k->elem : nullptr); return;
    case kBall: {
        const float to[3]{ t.a[0], t.a[1], t.a[2] };
        if (!game::CanThrowSnowball() || g_balls.size() >= 48 || Apart(at, to) < 0.05f) return;
        const game::Vec3 from{ at[0], at[1], at[2] };
        uint8_t* ball = game::ThrowSnowball(from, { to[0], to[1], to[2] }, std::clamp(t.a[3], 1.f, 30.f));
        if (!ball) return;
        std::erase_if(g_balls, [&](const Ball& b) { return b.elem == ball; });
        g_balls.push_back({ ball, uint32_t(t.a[4]), false, false, Of(ball + game::kElemLife) });
        moves::BallFrom(ball, elem);
        game::PlaySound("Shoot_01", &from, 1.0f);
        return;
    }
    case kBallBack:
        for (Ball& b : g_balls)
            if (b.id == uint32_t(t.a[0]) && b.mine == (t.a[1] == 0.f) && !b.back) { b.back = true; moves::BallTurned(b.elem); }
        return;
    default: return;
    }
}

std::string Sample() {
    std::string out;
    for (const Known& k : g_all) {
        float p[3];
        if (!Read3(k.elem + game::kElemPos, p)) continue;
        char b[96];
        const uint32_t s = State(k.elem);
        std::snprintf(b, sizeof b, "%s%u:%u:%.2f:%.2f:%.2f:%d:%u", out.empty() ? "" : " ", k.index, k.id, double(p[0]), double(p[1]), double(p[2]),
                      !Alive(k.elem) ? 3 : s ? 2 : MineNow(k) ? 1 : 0, s & 0xFFFFu);
        out += b;
        if (out.size() > 3000) break;
    }
    return out;
}

} // namespace scit::gameplay::herd
