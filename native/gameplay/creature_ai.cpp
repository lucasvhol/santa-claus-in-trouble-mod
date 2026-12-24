// See creature_ai.hpp.
#include "gameplay/creature_ai.hpp"
#include "gameplay/snow_fx.hpp"
#include <windows.h>

#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/coop.hpp"
#include "shooter/enemy_brain.hpp"
#include "shooter/creature_pose.hpp"
#include "shooter/guard.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "gameplay/creature_brain.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/safe_start.hpp"
#include "gameplay/measure.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "gameplay/team.hpp"
#include "net/scit_coop.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <vector>

namespace scit::gameplay::creature_ai {
namespace {

using brain::V;

int g_logs = 0;
void Log(const char* fmt, ...) {
    if (++g_logs > 150) return;
    char b[200];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "creature", "%s", b);
}
const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }

bool ReadV(const uint8_t* p, V& v) {
    return game::ReadF(p, v.x) && game::ReadF(p + 4, v.y) && game::ReadF(p + 8, v.z) && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
void WriteV(uint8_t* p, V v) { game::WriteF(p, v.x); game::WriteF(p + 4, v.y); game::WriteF(p + 8, v.z); }
uint32_t IdOf(const uint8_t* type) { uint32_t id = 0; return game::ReadU32(type + game::kTypeId, id) ? id : 0; }
bool Animated(const uint8_t* type) { return game::IsCreatureType(type); }

// The rate its current animation plays at: x the rate in elements.txt.
void SetRate(uint8_t* elem, const uint8_t* type, float k) {
    void *object = nullptr, *animator = nullptr, *first = nullptr, *last = nullptr;
    uint32_t clip = 0;
    if (!game::ReadPtr(elem + game::kElemObject, object) || !object) return;
    auto* obj = static_cast<uint8_t*>(object);
    if (!game::ReadPtr(obj + 0xB0, animator) || !animator || !game::ReadU32(obj + 0xB4, clip) ||
        !game::ReadPtr(type + game::kTypeAnims, first) || !game::ReadPtr(type + game::kTypeAnims + 4, last) || !first) return;
    for (auto* a = static_cast<uint8_t*>(first); a < static_cast<uint8_t*>(last); a += 0x24) {
        uint32_t id = 0;
        float rate = 0.f, now = 0.f;
        if (!game::ReadU32(a, id) || id != clip) continue;
        if (game::ReadF(a + 0x1C, rate) && rate > 0.f && rate < 5.f && game::ReadF(static_cast<uint8_t*>(animator) + 8, now) && now != rate * k)
            game::WriteF(static_cast<uint8_t*>(animator) + 8, rate * k);
        return;
    }
}

// ---- speed ---------------------------------------------------------------------------------------------
// The game copies a type's speed into the creature at every waypoint, and the rolling penguins switch between two
// of the type's numbers, so the types are scaled, and the creatures that have the old number with them. The originals
// are kept by id: elements.txt never changes while the game runs.
struct Orig { float walk = 0.f, roll = 0.f; };
std::map<uint32_t, Orig> g_orig;
float g_speedNow = 1.f;
double g_speedWait = 0.0;

// Not the trolls and snowmen of the Elevator kind: they may stand on a platform that moves with them.
bool Speeds(uint32_t behaviour, uint32_t id) { id = brain::KindOf(id); return behaviour == 9 || behaviour == 13 || behaviour == 18 || id == 8 || id == 10; }

// v119 Blizzard: a sled that races round its track keeps the speed it has there. v121: in the platform game too, and it stays on it.
bool g_measured = false;                // v120: the creatures' times are those of measure.hpp (the platform game outside the old Adventure modes)
bool Racer(uint32_t own) {
    return g_measured ? shooter::guard::Races(brain::KindOf(own))
                      : shooter::Active() && core::PluginMain::Instance().GetConfig().blizzard_paths && shooter::guard::Races(own);
}

// v119 Blizzard: the game's own sliding penguin (behaviour 18, number 12) only goes faster along its path while he stands in
// line with it. It becomes one that walks (13), as its sister number 11 is, and with that one of the brain's, which lets it
// throw itself at him. Two steps, so that the game itself ends a slide it is in: it sees nobody any more and has its walking
// speed; a moment later it is another kind. Put back as soon as the mode is over.
// Looked up anew each time: nothing is kept of a level that may be gone.
bool Managed(const uint8_t* elem);
float g_slideRange = 50.f;                   // m, the type's own
double g_slideWait = 0.0, g_slideEnds = 0.0;
int g_slideLogs = 0;
void Sliders(bool want, double dt, bool newLevel) {
    g_slideWait -= dt;
    g_slideEnds -= dt;
    if (g_slideWait > 0.0 && !newLevel) return;
    g_slideWait = 0.2;
    uint8_t* done = nullptr;
    bool begun = false;
    game::ForEachElement([&](const game::Element& e) {
        if (e.type == done || (e.behaviour != 13 && e.behaviour != 18) || IdOf(e.type) != 12) return true;
        if (!want) {
            if (e.behaviour == 13 && Managed(e.elem)) return false;   // v121: one is still on its way home
            if (e.behaviour == 13) { game::WriteF(e.type + game::kTypeRange, g_slideRange); game::WriteU32(e.type + game::kTypeBehaviour, 18); }
            done = e.type;
            return true;
        }
        if (e.behaviour == 13) { done = e.type; return true; }
        float range = 0.f, walk = 0.f;
        if (!game::ReadF(e.type + game::kTypeRange, range)) return true;
        if (range > 0.f) {
            g_slideRange = range;
            game::WriteF(e.type + game::kTypeRange, 0.f);
            g_slideEnds = 0.15;
            begun = true;
        } else if (!begun && g_slideEnds <= 0.0) {
            if (game::WriteU32(e.type + game::kTypeBehaviour, 13) && ++g_slideLogs <= 4) Log("the sliding penguins walk now, and come for him");
            done = e.type;
            return true;
        }
        if (game::ReadF(e.type + game::kTypeSpeed, walk) && walk > 0.f) game::WriteF(e.elem + game::kElemSpeed, walk);
        return true;
    });
}

// What it is to the brain: the sliding penguin that walks now is one as number 11.
uint32_t KindNow(const game::Element& e) { const uint32_t own = IdOf(e.type); return own == 12 && e.behaviour == 13 ? 11u : brain::KindOf(own); }

void ApplySpeed(float k, bool force) {
    const float was = g_speedNow;
    if (k == 1.f && was == 1.f) return;
    if (!force && k == was && g_speedWait > 0.0) return;
    g_speedWait = 0.25;
    g_speedNow = k;
    int changed = 0;
    game::ForEachElement([&](const game::Element& e) {
        const uint32_t id = IdOf(e.type);
        if (!id || !Speeds(e.behaviour, id) || !Animated(e.type)) return true;
        auto it = g_orig.find(id);
        if (it == g_orig.end()) {
            Orig o;
            if (!game::ReadF(e.type + game::kTypeSpeed, o.walk) || !(o.walk > 0.05f && o.walk < 50.f)) return true;
            if (e.behaviour == 18) game::ReadF(e.type + game::kTypeMisc, o.roll);
            it = g_orig.emplace(id, o).first;
        }
        const Orig& o = it->second;
        const float asked = k, k = Racer(id) ? 1.f : asked;   // v119
        const auto set = [&](uint8_t* at, float orig) {
            float v = 0.f;
            if (orig > 0.f && game::ReadF(at, v) && v != orig * k) game::WriteF(at, orig * k);
        };
        set(e.type + game::kTypeSpeed, o.walk);
        if (e.behaviour == 18) set(e.type + game::kTypeMisc, o.roll);
        if (Managed(e.elem)) return true;
        float v = 0.f;
        if (!game::ReadF(e.elem + game::kElemSpeed, v)) return true;
        for (float orig : { o.walk, o.roll }) {
            if (orig <= 0.f || (v != orig && v != orig * was)) continue;
            if (v != orig * k) { game::WriteF(e.elem + game::kElemSpeed, orig * k); ++changed; }
            break;
        }
        float jump = 0.f;
        if (!game::ReadF(e.type + game::kTypeJump, jump) || jump == 0.f) SetRate(e.elem, e.type, k);   // feet keep pace
        return true;
    });
    if (k != was || changed) Log("speed x%.2f: %d creatures changed", double(k), changed);
}

// ---- the walkers near Santa ------------------------------------------------------------------------------
struct Slot {
    uint8_t* elem; uint8_t* type;
    uint32_t id;                  // brain::KindOf
    uint32_t own = 0;             // v119: its number in elements.txt
    const char* voice = "Goblin_Idle";
    float reach;                  // touching distance on the ground
    brain::Body b;
    V last;
    bool held = false;                    // v61: going down, moved by the mode that shot it
    float roused = 0.f;                   // v66: s it still knows where he is, from however far
    bool extra = false;                   // v77: set down far from its own path (SetDown): that path is no leash for it
    int warpTry = 0;                      // v67: places tried for a warp
    float close = 0.f, turret = 0.f;       // v69: s he has been near it while it has not left its path; s until it throws from there again
    float warpRest = 0.f;                 // s until it may warp again
    shooter::guard::Temper temper;        // v114
    float strikeNear = 0.f;               // v115: how near its strike came to him, for the log
    float len = 1.f, pace = 1.f, deep = 1.f;   // v118: how long its sign is and how fast its clock runs, for its movement; how deep its voice is
    float since = 0.f;                    // v118: s since the first sign of what it is doing, for the log
    float sinceThere = -1.f;              // and how many it had been when it was at him
    float winds = -1.f;                   // v118: s until it throws from where it stands
    bool checked = false, sent = false;   // does it go where it is sent? (Follows)
    V sentDir;
    float checkT = 0.f, along = 0.f;
    float rate = 1.f;                     // v123: x its walking animation now
};
constexpr size_t kMax = 16;
std::vector<Slot> g_slots;
struct Post { uint8_t* elem; float last; bool go = false, here = true, aim = false; float age = 0.f; };   // v121: OwnThrows
std::vector<Post> g_posts;
int g_active = 0;                 // attacking now
float g_platformGap = 0.f;
struct PuppetSign { uint8_t* elem; };
bool g_away = false;              // v123: playing together he is down, or in a bubble: nobody comes for him, and those that did go back
std::vector<PuppetSign> g_puppetSigns;   // v123: the partner's creatures that have shown a sign lately
measure::Turns g_turns;                 // v120: the platform game's, outside the old Adventure modes
int g_angry = 0;                  // v114: that are coming for him now
unsigned g_angryLogs = 0, g_strikeLogs = 0;
shooter::enemy::PatrolPace g_patrol;
size_t g_next = 0;
bool g_sideNext = false;
double g_scanWait = 0.0;
bool g_wasDead = false;
V g_santa, g_santaVel;
float g_santaAir = 0.f, g_santaHigh = 0.f, g_santaUp = 0.f;   // v116: s until he lands, and how he flies
brain::Rules g_rules;
brain::Perch g_perch;             // v49

Slot* Find(const uint8_t* elem) {
    for (Slot& s : g_slots) if (s.elem == elem) return &s;
    return nullptr;
}
bool Managed(const uint8_t* elem) { const Slot* s = Find(elem); return (s && s->b.engaged) || herd::Puppet(elem); }

float Walk(const Slot& s) {
    float v = 0.f;
    return game::ReadF(s.type + game::kTypeSpeed, v) && std::isfinite(v) ? std::clamp(std::fabs(v), 0.5f, 25.f) : 1.5f;
}
// v62: in the first-person mode every kind has its own job (shooter/enemy_brain.hpp); everywhere else one set for all.
constexpr float kThrowAfter = 1.2f;       // s of getting nowhere
constexpr float kTossRest[3] = { 3.4f, 2.5f, 1.8f };   // v68: s between two throws of one of them
std::vector<TossEvent> g_tossEvents;
std::vector<uint8_t*> g_shades;         // v69
unsigned g_nearLogs = 0, g_turretLogs = 0;
constexpr float kWarpAfter[3] = { 4.5f, 3.2f, 2.4f }, kWarpTime[3] = { 1.5f, 1.2f, 1.0f }, kWarpRest[3] = { 14.f, 10.f, 7.f };   // by the mode's level
std::vector<WarpEvent> g_warpEvents;
int g_warps = 0;
// v113: this one fights from its own path (shooter/guard.hpp). Not the extra creatures, which are set down near him, nor
// the frost shades: those hunt him, as before.
bool OnPaths(const Slot& s) {
    return shooter::Active() && Cfg().blizzard_paths && !s.extra && std::find(g_shades.begin(), g_shades.end(), s.elem) == g_shades.end();
}
brain::Rules RulesOf(const Slot& s) {
    brain::Rules r = g_rules;
    if (r.platformCombat) {
        brain::PlatformPattern(r, s.id);
        r.deferAttack = g_platformGap > 0.f;
    }
    if (g_measured) {                     // v120
        r.deferAttack = !g_turns.MayStrike();
        r.windup = measure::kWindup;
        r.follow = measure::kFollow;
        r.least = measure::kLeast;
        r.chargeSign = measure::kLastSign;
        r.crouch = measure::kCrouch;         // v121: a leap is seen for a second, and comes down beside him
        r.landOff = s.reach + measure::kBeside;
        if (Racer(s.own) && !s.b.engaged) r.wait = true;
        if (g_turns.ride > 0.f) { r.clear = measure::kClear; r.roam += measure::kStepOff; if (!s.b.engaged) r.wait = true; }   // on a moving platform the level is as it was made
    }
    if (shooter::Experimental()) {
        using shooter::enemy::Role;
        const auto role=shooter::enemy::RoleOf(s.id,false);
        if (role==Role::Rusher) r.extraRecovery=.15f;
        if (role==Role::Leaper) r.extraLanding=.18f;
        if (role==Role::Thrower) r.extraToss=.12f;
    }
    if (shooter::Active()) {
        r.deferAttack = shooter::WarningBusy();
        const auto role = shooter::enemy::RoleOf(s.id, false);
        if (s.b.st != brain::St::Throw && (shooter::ThrowsBusy() || (OnPaths(s) && !shooter::ThrowFits(s.elem, brain::HDist(s.b.pos, g_santa))))) { if (OnPaths(s)) r.hush = true; else if (role == shooter::enemy::Role::Thrower) r.deferAttack = true; }   // v117, v118: they take turns
        shooter::enemy::RoleRules(role, r);
        const int asked = core::PluginMain::Instance().GetConfig().blizzard_level, level = std::clamp(asked, 0, 2);
        const bool stuck = s.b.stuck > kThrowAfter, nightmare = asked >= 3;
        if (std::find(g_shades.begin(), g_shades.end(), s.elem) != g_shades.end()) { r.run *= 1.3f; r.roused = true; r.sight += 70.f; r.roam += 45.f; }
        shooter::enemy::Approach(role, r, stuck);
        r.tossFrom = std::max(r.tossFrom, 32.f);
        r.tossRest = kTossRest[level] * (stuck ? 0.6f : 1.f) * (nightmare ? 0.7f : 1.f);
        if (stuck) r.tossAfter = 0.2f;
    }
    if (s.roused > 0.f) {                 // v66
        r.roused = true;
        r.sight += 70.f;
        r.roam += 45.f;
        r.noticeUp = std::max(r.noticeUp, 30.f);
        if (r.toss) r.tossFrom += 25.f;
    }
    if (OnPaths(s)) {                     // v113, v114
        shooter::guard::Apply(shooter::enemy::RoleOf(s.id, false), r, core::PluginMain::Instance().GetConfig().blizzard_level, s.temper, s.b.stuck > kThrowAfter, s.own);
        if (Racer(s.own) && !s.extra && !s.b.engaged && s.temper.fire <= 0.f) r.wait = true;   // v119: it races on until he shoots at it
        if (shooter::enemy::RoleOf(s.id, false) == shooter::enemy::Role::Brute && !s.b.token) {   // v116
            int big = 0;
            for (const Slot& o : g_slots) big += &o != &s && o.b.token && shooter::enemy::RoleOf(o.id, false) == shooter::enemy::Role::Brute;
            r.waits = big >= shooter::guard::kBigAtOnce[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)];
        }
        r.vel = g_santaVel;               // v115
        r.air = g_santaAir; r.high = g_santaHigh; r.up = g_santaUp;   // v116
        shooter::Coming().Tell(s.elem, r, core::PluginMain::Instance().GetConfig().blizzard_level);   // v118: two are never there together
        if (g_angry > 0 && !s.temper.Angry() && r.attackers > 1) --r.attackers;   // the ones at his throat have the say
    }
    if (s.extra) { r.roam += 400.f; r.sight += 60.f; }   // v77: it hunts him where it was put, however far that is from its path
    if (g_away) r.on = false;             // v123
    if (!s.b.engaged && shooter::Theirs(s.elem, &s.b.pos.x)) r.wait = true;   // v125: nearer to the partner
    return r;
}
void Write(Slot& s, const brain::Out& o) {
    if (o.place) { WriteV(s.elem + game::kElemPos, o.at); s.b.pos = o.at; s.last = o.at; }   // (v67: a warp is far: it is not "put back by the game")
    if (o.restore) {
        WriteV(s.elem + game::kElemPrev, s.b.prev);
        WriteV(s.elem + game::kElemTarget, s.b.target);
        game::WriteF(s.elem + game::kElemSpeed, Walk(s));
        game::WriteF(s.elem + game::kElemYawTo, brain::Yaw(brain::HDir(s.b.prev, s.b.target)));
        SetRate(s.elem, s.type, g_speedNow);
        s.rate = 1.f;
    } else if (o.drive) {
        WriteV(s.elem + game::kElemPrev, s.b.pos);
        WriteV(s.elem + game::kElemTarget, o.target);
        game::WriteF(s.elem + game::kElemSpeed, o.speed);
        game::WriteF(s.elem + game::kElemYawTo, o.yaw);
        SetRate(s.elem, s.type, g_speedNow * o.rate);
        s.rate = o.rate;
    }
    const game::Vec3 head{ s.b.pos.x, s.b.pos.y + std::min(2.2f, 0.8f + s.reach * 0.6f), s.b.pos.z };
    switch (o.cue) {
    case brain::Cue::Notice:
        game::SpawnPresentSparkle(head, 1);
        if (shooter::Active()) { audio::music::ArmPitch(s.deep); game::PlaySound(s.voice, &head, 0.7f); audio::music::DisarmPitch(); }   // v62: a fight has a start
        Log("%u noticed Santa", s.id);
        break;
    case brain::Cue::Warn:
        game::SpawnPresentSparkle(head, 2);
        audio::music::ArmPitch(s.deep);
        game::PlaySound(s.voice, &head, 0.9f);
        audio::music::DisarmPitch();
        Log("%u warns at %.1f m (touch %.1f)", s.id, double(brain::HDist(s.b.pos, g_santa)), double(s.reach));
        break;
    case brain::Cue::Charge:   // v24: a deeper call than a strike's
        game::SpawnPresentSparkle(head, 2);
        audio::music::ArmPitch(0.75f * s.deep);
        game::PlaySound(s.voice, &head, 1.0f);
        audio::music::DisarmPitch();
        Log("%u %s from %.1f m", s.id, s.b.rushing ? "rushes" : "charges", double(brain::HDist(s.b.pos, g_santa)));
        break;
    case brain::Cue::Strike: {   // the sign to swing
        game::SpawnPresentSparkle(head, 0);
        game::SpawnPresentSparkle({ head.x, head.y + 0.3f, head.z }, 1);
        audio::music::ArmPitch(1.6f);
        game::PlaySound("Jumper_Action", &head, 0.9f);
        audio::music::DisarmPitch();
        if (OnPaths(s) && s.b.charging) shooter::LastSound();   // v118: as a raven's, half a second before it is there
        break;
    }
    case brain::Cue::Crouch:   // v26
        ++g_perch.leaps;
        game::SpawnPresentSparkle(head, 1);
        audio::music::ArmPitch(1.25f);
        game::PlaySound(s.voice, &head, 1.0f);
        audio::music::DisarmPitch();
        Log("%u leaps %.1f m, %+.1f m high", s.id, double(brain::HDist(s.b.pos, s.b.leapTo)), double(s.b.leapTo.y - s.b.pos.y));
        break;
    case brain::Cue::Aim:
        game::SpawnPresentSparkle(head, 2);
        game::SpawnPresentSparkle({ head.x, head.y + 0.4f, head.z }, 0);
        audio::music::ArmPitch(1.5f);
        game::PlaySound(s.voice, &head, 1.0f);
        audio::music::DisarmPitch();
        break;
    case brain::Cue::Wall:
        game::SpawnPresentSparkle(head, 0);
        audio::music::ArmPitch(0.5f);
        game::PlaySound("Shoot_01", &head, 0.9f);
        audio::music::DisarmPitch();
        Log("%u ran into a wall", s.id);
        break;
    case brain::Cue::GaveUp: Log("%u gives up", s.id); break;
    case brain::Cue::Home: Log("%u back on its path", s.id); break;
    default: break;
    }
    if (o.toss) ++g_perch.throws;
    if (o.toss) {   // v26: the game's own snowball, aimed at where he is now, in Nightmare at where he will be
        const V dir = brain::HDir(s.b.pos, g_santa);
        const game::Vec3 from{ s.b.pos.x + dir.x * 0.5f, s.b.pos.y + 1.1f, s.b.pos.z + dir.z * 0.5f }, to = [&] {
            const float lead = g_rules.run > 0.f ? std::min(1.f, brain::HDist(s.b.pos, g_santa) / g_rules.ball) * 0.85f : 0.f;   // v39
            return game::Vec3{ g_santa.x + g_santaVel.x * lead, g_santa.y + 0.9f, g_santa.z + g_santaVel.z * lead };
        }();
        uint8_t* ball = nullptr;
        if (shooter::Active()) {              // v68: the mode's own projectile
            if (g_tossEvents.size() < 16) g_tossEvents.push_back({ s.elem, { from.x, from.y, from.z }, { to.x, to.y, to.z } });
            ball = s.elem;
        } else {
            ball = game::ThrowSnowball(from, to, g_rules.ball);
            if (ball) { moves::BallFrom(ball, s.elem); game::PlaySound("Shoot_01", &from, 1.0f); }
        }
        Log("%u throws from %.1f m, %+.1f m%s", s.id, double(brain::HDist(s.b.pos, g_santa)), double(g_santa.y - s.b.pos.y), ball ? "" : ": no snowball");
    }
    s.sent = o.drive && o.speed > 0.f && s.b.st == brain::St::Chase;
    if (s.sent) s.sentDir = brain::HDir(s.b.pos, o.target);
    s.last = s.b.pos;
}
void Drop(size_t i) {
    if (g_slots[i].b.token) --g_active;
    g_slots[i] = g_slots.back();
    g_slots.pop_back();
}
void Clear() { g_puppetSigns.clear(); g_away = false; g_perch = {}; g_patrol = {}; g_posts.clear(); g_slots.clear(); g_active = 0; g_platformGap = 0.f; g_turns = {}; g_measured = false; g_scanWait = 0.0; }
SafeStart g_safe;   // v40
bool FrontView(const game::Vec3& me) {
    auto* w = static_cast<uint8_t*>(game::World());
    uint8_t* pl = game::Player();
    void* cam = nullptr;
    float ex = 0.f, ez = 0.f, yaw = 0.f;
    if (!w || !pl || !game::ReadPtr(w + game::kWorldCamera, cam) || !cam) return false;
    auto* c = static_cast<uint8_t*>(cam);
    return game::ReadF(c + 0x28, ex) && game::ReadF(c + 0x30, ez) && game::ReadF(pl + game::kPlayerYaw, yaw) && SeesFront(ex, ez, me.x, me.z, yaw);   // its eye
}

// v123: playing together they are not sent home at once: the partner sees them too. They walk back (g_away).
void AllHome() { if (!herd::Shared()) for (Slot& s : g_slots) Write(s, brain::Home(s.b, g_active)); }

// v121: the yetis (and Rosso's chicks) throw by the game's own clock, whoever else is at him. Here that clock waits at a third of
// a second until it is their turn, and what they throw counts as a turn.
void OwnThrows(float dt, const game::Vec3& me) {
    const auto busy = [] {
        for (const Slot& o : g_slots)
            if (o.b.st == brain::St::Windup || o.b.st == brain::St::Lunge || o.b.st == brain::St::Charge || o.b.st == brain::St::Throw || o.b.st == brain::St::Leap) return true;
        return false;
    };
    for (Post& p : g_posts) p.here = false;
    game::ForEachElement([&](const game::Element& e) {
        float range = 0.f, pause = 0.f, aim = 0.f;
        if (e.behaviour != 16 || (e.flags & 3) || !Animated(e.type) || !game::ReadF(e.type + game::kTypeRange, range) || !(range > 0.1f && range < 100.f)) return true;
        const float dx = me.x - e.pos.x, dy = me.y - e.pos.y, dz = me.z - e.pos.z, d = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d > range + 3.f || !game::ReadF(e.elem + game::kElemLife, pause)) return true;
        Post* p = nullptr;
        for (Post& q : g_posts) if (q.elem == e.elem) p = &q;
        if (!p) { if (g_posts.size() >= 32) return true; g_posts.push_back({ e.elem, pause }); p = &g_posts.back(); }
        p->here = true;
        float windup = 1.65f;
        game::ReadF(e.type + game::kTypeMisc + 4, windup);
        const float over = std::clamp(windup, 0.f, 4.f) + d / measure::kOwnBall;
        if (pause > p->last + 0.5f) { if (!p->go) g_turns.Own(over); p->go = false; }   // it has begun
        else if (p->go) { if ((p->age += dt) > 1.f) p->go = false; }
        else if (pause < 0.3f) {
            if (d < range && g_turns.MayThrow() && !busy()) { p->go = true; p->age = 0.f; g_turns.Own(pause + over); }
            else if (game::WriteF(e.elem + game::kElemLife, 0.35f)) pause = 0.35f;
        }
        p->last = pause;
        p->aim = game::ReadF(e.elem + game::kElemAim, aim) && aim > 0.f && aim < 5.f;
        return true;
    });
    std::erase_if(g_posts, [](const Post& p) { return !p.here; });
}
// v121 Naughty: the sliding penguins walk (Sliders), so that they can come for him. What they did before they still do: with him
// in line with its way one slides along it (0x433E04). And off its path it slides at him.
void Penguins(const game::Vec3& me) {
    game::ForEachElement([&](const game::Element& e) {
        V to;
        float speed = 0.f, roll = 0.f;
        if (e.behaviour != 13 || (e.flags & 3) || IdOf(e.type) != 12 || herd::Puppet(e.elem)) return true;
        bool slides = false;
        if (const Slot* s = Find(e.elem); s && s->b.engaged) slides = s->b.st == brain::St::Charge || s->b.st == brain::St::Lunge;
        else if (game::ReadF(e.elem + game::kElemSpeed, speed) && game::ReadF(e.type + game::kTypeMisc, roll) && roll > 0.5f && roll < 25.f && ReadV(e.elem + game::kElemTarget, to)) {
            const float ax = to.x - e.pos.x, ay = to.y - e.pos.y, az = to.z - e.pos.z, bx = me.x - e.pos.x, by = me.y - e.pos.y, bz = me.z - e.pos.z;
            const float la = std::sqrt(ax * ax + ay * ay + az * az), lb = std::sqrt(bx * bx + by * by + bz * bz);
            slides = speed == roll || (la > 0.01f && lb > 0.01f && lb < g_slideRange && (ax * bx + ay * by + az * bz) / (la * lb) > 0.8f);
            if (slides && speed != roll) game::WriteF(e.elem + game::kElemSpeed, roll);   // until its next waypoint, as in the game
        }
        game::SetClip(e.elem, slides ? 2u : 0u, 0.2f);
        return true;
    });
}

bool g_rouseAsk = false;
V g_rouseAt;
float g_rouseAround = 0.f, g_rouseFor = 0.f;
int g_rouses = 0;
void Scan() {
    float body = 0.4f;                                  // Santa's share of the touching distance
    if (uint8_t* set = game::CharSettings()) game::ReadF(set + 0x9C, body);
    if (!(body > 0.f && body < 2.f)) body = 0.4f;
    game::ForEachElement([&](const game::Element& e) {
        if (g_slots.size() >= kMax) return false;
        if ((e.flags & 3) || (e.behaviour != 9 && e.behaviour != 13) || herd::Puppet(e.elem)) return true;
        const uint32_t own = IdOf(e.type), id = KindNow(e);
        const V p{ e.pos.x, e.pos.y, e.pos.z };
        const bool roused = g_rouseAsk && brain::HDist(p, g_rouseAt) <= g_rouseAround && std::fabs(p.y - g_rouseAt.y) < 8.f;
        if (!brain::Walker(id) || !Animated(e.type) || (!roused && brain::HDist(p, g_santa) > std::max(24.f, g_rules.sight + 6.f)) || Find(e.elem)) return true;
        Slot s{};
        if (roused) s.roused = g_rouseFor;
        s.elem = e.elem;
        s.type = e.type;
        s.id = id;
        s.own = own;
        s.voice = brain::VoiceOf(own);
        if (shooter::Active() && (own == id || own == 12)) {   // v118: each its own voice; the bears and the big ones a deep one
            if (id == 1) s.voice = "Hedgehog_Idle"; else if (id == 11) s.voice = "Penguin_Idle"; else if (id == 20) s.voice = "Minitroll_Idle";
            if (shooter::enemy::RoleOf(id, false) == shooter::enemy::Role::Brute) s.deep = 0.62f;
        }
        float rad = 1.f;
        game::ReadF(e.type + game::kTypeSphereRadius, rad);
        s.reach = std::clamp(rad + body, 0.6f, 4.5f);
        s.b.combo = brain::ComboOf(id);
        s.b.side = (g_sideNext = !g_sideNext) ? 1.f : -1.f;   // v62: in turn to his left and his right
        s.b.pos = s.last = p;
        g_slots.push_back(s);
        return true;
    });
    g_rouseAsk = false;
}

// The first chase of each creature: does it go where it is sent? One that doesn't keeps its own path.
bool Follows(Slot& s, V pos, float dt) {
    if (s.checked || !s.sent) return true;
    s.along += (pos.x - s.last.x) * s.sentDir.x + (pos.z - s.last.z) * s.sentDir.z;
    s.checkT += dt;
    if (s.checkT < 0.6f) return true;
    s.checked = true;
    Log("%u chases: %.2f m the right way in 0.6 s", s.id, double(s.along));
    return s.along > 0.05f;
}

} // namespace

void StepSets(float dt);
void ClearSets();
const uint8_t* g_traceElem = nullptr;   // v77 (developer check): the one just set down is followed in the log for a few seconds
float g_traceFor = 0.f, g_traceNext = 0.f;
void Frame(bool newLevel, bool paused, double dtReal) {
    const auto& c = Cfg();
    const bool together = coop::Active();
    if (newLevel) { Clear(); ClearSets(); g_wasDead = false; g_logs = 0; Shelter(); }   // the old creatures are gone
    g_speedWait -= dtReal;
    const core::CreatureSet set = herd::Rules();   // v38; v123: playing together the leader's
    g_measured = set.fights && (together || !core::AdventureLike(c.game_mode)) && !set.nightmare && !shooter::Active() && !night::Active();
    ApplySpeed(std::clamp(set.speed, 1.f, 1.75f), newLevel);
    Sliders((shooter::Active() && c.blizzard_paths && set.fights) || (g_measured && set.fierce), dtReal, newLevel);   // v119, v121

    g_rules.on = set.fights;
    g_rules.fierce = set.fierce;
    g_rules.rush = set.rush;
    {   // v24: a loud moment is heard a little longer than it lasts
        static int held = 0;
        static double left = 0.0;
        const int now = moves::Noise();
        left -= dtReal;
        if (now >= held || left <= 0.0) { held = now; left = 0.4; }
        g_rules.noise = held;
    }
    g_rules = [] { brain::Rules fresh; fresh.noise = g_rules.noise; return fresh; }();   // v39: nothing of the hunt stays behind
    g_rules.on = set.fights;
    g_rules.fierce = set.fierce;
    g_rules.rush = set.rush;
    g_rules.sight = brain::SightOf(set.sight);
    g_rules.jump = (set.reach & 1) != 0;
    g_rules.toss = (set.reach & 2) != 0 && game::CanThrowSnowball();
    g_rules.attackers = set.attackers;
    g_rules.pace = brain::PaceOf(set.quick);
    g_rules.platformCombat = core::AdventureLike(c.game_mode) && !together && !shooter::Active() && !night::Active();
    g_rules.adventureTiming = g_rules.platformCombat && !set.nightmare;
    brain::Climb(g_rules, set.quick);   // v49
    if (set.nightmare) brain::Hunt(g_rules, game::MoveSpeed());
    if (shooter::Active()) { shooter::enemy::Rules(g_rules, game::MoveSpeed(), c.blizzard_level); shooter::enemy::Squad(g_rules, c.blizzard_level); }   // v58: the first-person mode's own
    if (night::Active()) shooter::enemy::Rules(g_rules, game::MoveSpeed(), 1);                    // v60: the loot mode hunts the same way
    if (!g_rules.on && g_slots.empty()) return;
    uint8_t* pl = game::Player();
    game::Vec3 me{};
    float death = -1.f;
    if (!pl || !game::GetPos(me)) return;
    {   // v39: which way he runs (the snowballs lead), and a jump is not high ground (v49: nowhere, it was in the hunt only)
        static V was{};
        static float groundY = 0.f;
        float air = 0.f;
        game::ReadF(pl + game::kPlayerAirTime, air);
        if (air <= 0.f || me.y < groundY || me.y - groundY > 4.f) groundY = me.y;
        if (dtReal > 0.0005 && dtReal < 0.1) {
            const float k = std::min(1.f, float(dtReal) * 8.f), vx = (me.x - was.x) / float(dtReal), vz = (me.z - was.z) / float(dtReal);
            if (vx * vx + vz * vz < 25.f * 25.f) { g_santaVel.x += (vx - g_santaVel.x) * k; g_santaVel.z += (vz - g_santaVel.z) * k; }
            else g_santaVel = {};
        }
        was = { me.x, me.y, me.z };
        g_santa = { me.x, groundY, me.z };
        game::Vec3 fly{};
        g_santaAir = air > 0.f && game::GetVelocity(fly) ? shooter::guard::Landing(me.y - groundY, fly.y) : 0.f;
        g_santaHigh = g_santaAir > 0.f ? std::max(0.f, me.y - groundY) : 0.f;
        g_santaUp = g_santaAir > 0.f ? fly.y : 0.f;
    }
    const bool dead = game::ReadF(pl + game::kPlayerDeath, death) && death >= 0.f;
    if (dead && !g_wasDead) { AllHome(); g_perch = {}; }
    if (!dead && g_wasDead) Shelter();   // v40: back at the checkpoint
    g_wasDead = dead;
    g_away = herd::Shared() && (dead || team::Down());
    if ((dead && !g_away) || paused || dtReal <= 0.0) return;
    const float dt = float(std::min(dtReal, 0.05));
    g_platformGap = std::max(0.f, g_platformGap - dt);
    if (g_measured) {
        const moves::Motion m = moves::GetMotion();
        g_turns.Step(dt, m.riding || ride::Active(), m.grounded);
        if (g_away) g_turns.own = std::max(g_turns.own, 0.5f);
        OwnThrows(dt, me);
        if (set.fierce) Penguins(me);
    }
    {   // v40
        const bool on = g_safe.On(), opening = on && g_safe.Opening(true), front = on && FrontView(me);
        float air = 0.f;
        game::ReadF(pl + game::kPlayerAirTime, air);
        g_safe.Tick(dt, me.x, me.z, air > 0.f, front);
        if (opening && on && !g_safe.Opening(front) && g_safe.left + dt >= SafeStart::kTime) Log("safe start: he can look around after %.1f s", double(g_safe.total));
        if (on && !g_safe.On()) Log("safe start over after %.1f s", double(g_safe.total));
        g_rules.wait = g_safe.On();
    }
    g_scanWait -= dt;
    if (g_rules.on && g_scanWait <= 0.0) { g_scanWait = 0.4; Scan(); }
    StepSets(float(dt));
    if (shooter::Active() && g_rules.on && !c.blizzard_paths) {
        Slot* nearest = nullptr;
        float range = g_rules.sight + 5.f;
        bool busy = g_safe.On() || g_active > 0 || shooter::WarningBusy();
        for (Slot& s : g_slots) {
            const float d = brain::HDist(s.b.pos, g_santa);
            if (s.held || !s.b.los || std::fabs(s.b.pos.y - g_santa.y) > 5.f) continue;
            if (s.b.engaged && d < 20.f) busy = true;
            if (s.b.st == brain::St::Patrol && s.b.floorKnown && !s.b.noFloor &&
                s.b.rest <= 0.f && s.roused <= 0.f && d < range) {
                nearest = &s;
                range = d;
            }
        }
        if (g_patrol.Ready(dt, busy, c.blizzard_level) && nearest) {
            nearest->roused = 5.f;
            g_patrol = {};
        }
    }
    snow::Signals cues;
    g_angry = 0;
    for (const Slot& s : g_slots) g_angry += s.temper.Angry() && s.b.engaged && !s.held;
    bool outOfReach = false, struckAt = false;   // v49
    for (size_t i = 0; i < g_slots.size();) {
        Slot& s = g_slots[i];
        game::Element e{};
        void* next = nullptr;
        V pos, prev, target;
        float speed = 0.f;
        if (herd::Puppet(s.elem)) { Drop(i); continue; }   // v123
        if (!game::ReadElement(s.elem, e, next) || e.type != s.type || !ReadV(s.elem + game::kElemPos, pos) || !ReadV(s.elem + game::kElemPrev, prev) ||
            !ReadV(s.elem + game::kElemTarget, target) || !game::ReadF(s.elem + game::kElemSpeed, speed)) { Drop(i); continue; }
        speed = herd::OwnSpeed(s.elem, speed);
        if (s.elem == g_traceElem && g_traceFor > 0.f) {
            g_traceFor -= float(dt);
            if ((g_traceNext -= float(dt)) <= 0.f || (e.flags & 3) || (s.b.engaged && brain::HDist(pos, s.last) > 3.f)) {
                g_traceNext = 1.0f;
                Log("trace %u: at %.1f %.1f %.1f (last %.1f %.1f %.1f), flags %u, engaged %d, flying %d, warp %d, state %d, roused %.0f, speed %.2f", s.id, double(pos.x), double(pos.y), double(pos.z),
                    double(s.last.x), double(s.last.y), double(s.last.z), unsigned(e.flags), int(s.b.engaged), int(s.b.flying), int(s.b.warp), int(s.b.st), double(s.roused), double(speed));
            }
        }
        if (e.flags & 3) { Write(s, brain::Home(s.b, g_active)); Drop(i); continue; }   // defeated: its own path again for when it comes back
        if (s.b.engaged && brain::HDist(pos, s.last) > 3.f) { Drop(i); continue; }      // the game put it back itself
        if (s.held) { ++i; continue; }                                                  // v61: until it is marked defeated
        s.roused = std::max(0.f, s.roused - dt);
        if (s.extra && s.b.engaged) s.roused = std::max(s.roused, 30.f);   // v77: while it is out there it stays after him
        s.warpRest = std::max(0.f, s.warpRest - dt);
        if (shooter::Active()) {
            // v69: the user's log had 8 warps in 8 levels: most of those that "stood stuck" had never left their path.
            // A fence between them and him is no free line, and one that looks the other way sees nothing. Now: he is
            // near for more than a second, and it knows (it hears him), fence or not. One that then still cannot
            // leave its path (no floor it knows, or too far from its path) throws from where it stands.
            const int asked = core::PluginMain::Instance().GetConfig().blizzard_level, level = std::clamp(asked, 0, 2);
            const float d = brain::HDist(pos, g_santa);
            if (!s.b.engaged && d < 0.6f * g_rules.sight && std::fabs(g_santa.y - pos.y) < 12.f) s.close += dt;
            else s.close = std::max(0.f, s.close - 2.f * dt);
            const bool stays = OnPaths(s);   // v113
            const bool races = Racer(s.own) && !s.extra && !s.b.engaged && s.temper.fire <= 0.f;   // v119
            if (races) { s.temper = {}; s.close = 0.f; }
            else if (stays && !g_safe.On()) {     // v114
                const auto role = shooter::enemy::RoleOf(s.id, false);
                if (s.temper.Step(role, asked, d, s.b.engaged ? brain::SegDist(g_santa, s.b.prev, s.b.target) : brain::SegDist(g_santa, prev, target), g_santa.y - pos.y, s.b.los, dt) && shooter::guard::Comes(role) && s.b.floorKnown && !s.b.noFloor) {
                    const game::Vec3 at{ pos.x, pos.y + 1.6f, pos.z };
                    game::SpawnPresentSparkle(at, 2);
                    audio::music::ArmPitch(0.8f);
                    game::PlaySound(s.voice, &at, 1.0f);
                    audio::music::DisarmPitch();
                    if (++g_angryLogs <= 40) Log("%u comes for him from %.1f m%s", s.id, double(d), s.temper.fire > 0.f ? ", shot at" : "");
                }
            } else s.temper = {};
            if (s.close > 1.2f && s.roused < 4.f && (!stays || (s.b.los && !s.b.engaged))) {
                s.roused = 8.f;
                if (++g_nearLogs <= 12) Log("%u knows he is near (%.0f m) without seeing him", s.id, double(d));
            }
            if (asked >= 3 && s.b.engaged && !stays) s.roused = std::max(s.roused, 40.f);   // Nightmare: one that has seen him follows him through the level
            s.turret = std::max(0.f, s.turret - dt);
            const bool under = stays && (s.temper.fire > 0.f || s.temper.Angry());   // v114: it can't come, so it throws all the faster
            if (s.winds >= 0.f && (s.winds -= dt) <= 0.f) {   // v118: it has wound up where all can see it: now it throws
                s.winds = -1.f;
                if (!s.b.engaged && s.b.los && !g_safe.On() && g_tossEvents.size() < 16) g_tossEvents.push_back({ s.elem, { pos.x, pos.y + 1.1f, pos.z }, { g_santa.x, g_santa.y + 0.9f, g_santa.z } });
            }
            if (!s.b.engaged && s.winds < 0.f && !shooter::Theirs(s.elem, &pos.x) && !(stays && shooter::ThrowsBusy()) && (s.close > 2.5f || (under && s.b.noFloor)) && s.b.los && d > (under ? 2.f : 4.f) && d < (under ? 50.f : 30.f) && s.turret <= 0.f && !g_safe.On() && !shooter::WarningBusy() && g_tossEvents.size() < 16) {
                shooter::StartWarning();
                s.turret = under ? shooter::guard::kTossFire[std::clamp(asked, 0, 3)] : kTossRest[level] * 1.4f;
                s.winds = stays ? shooter::guard::kHeave[std::clamp(asked, 0, 3)] : 0.01f;
                s.turret += s.winds;
                if (stays) shooter::ThrowTurn(s.elem, s.winds, shooter::enemy::RoleOf(s.id, false) == shooter::enemy::Role::Thrower);
                if (++g_turretLogs <= 12) Log("%u cannot leave its path: it throws from there (%.0f m)", s.id, double(d));
            }
        }
        const bool follows = Follows(s, pos, dt);
        s.b.pos = s.last = pos;
        const auto before=s.b.st;
        const bool struck = before == brain::St::Lunge || before == brain::St::Charge;
        const brain::Rules rules = RulesOf(s);
        const float walk = Walk(s);
        brain::Out o = brain::Tick(s.b, rules, g_santa, s.reach, walk, prev, target, speed, g_active, dt);
        if (shooter::Active()) {             // v118: what its movement needs, and when it will be there
            s.pace = std::max(0.5f, rules.pace);
            s.since = before != s.b.st && s.b.st == brain::St::Windup ? 0.f : s.since + dt;
            if (brain::HDist(pos, g_santa) <= s.reach + 0.1f && s.sinceThere < 0.f && (s.b.st == brain::St::Charge || s.b.st == brain::St::Lunge)) s.sinceThere = s.since;
            if (s.b.st == brain::St::Windup) s.sinceThere = -1.f;
            s.len = s.b.st == brain::St::Windup ? (s.b.warn > 0.f ? s.b.warn : rules.StrikeTime(s.b.charging, s.b.strikes)) : s.b.st == brain::St::Throw ? brain::kTossWarn + rules.extraToss
                  : s.b.st == brain::St::Leap ? brain::kCrouch : (rules.fierce ? brain::kOpen : brain::kRecover) + rules.extraRecovery;
            const float d = brain::HDist(pos, g_santa);
            if (s.b.st == brain::St::Windup) shooter::Coming().Add(s.elem, shooter::guard::ThereIn(s.b, rules, d, s.reach, walk));
            else if (s.b.st == brain::St::Charge) shooter::Coming().Add(s.elem, std::max(0.f, d - s.reach) / std::max(1.f, s.b.rushing ? rules.Rush(walk) : rules.Charge(walk)));
            else if (before == brain::St::Windup || before == brain::St::Charge) { if (s.b.st != brain::St::Lunge) shooter::Coming().Drop(s.elem); }
        }
        if (before != s.b.st && (s.b.st == brain::St::Windup || s.b.st == brain::St::Throw || s.b.st == brain::St::Leap)) {
            if (g_rules.platformCombat) g_platformGap = set.nightmare ? .18f : .30f;
            if (g_measured) g_turns.Strike();
            if (shooter::Active()) shooter::StartWarning();
            if (shooter::Active() && s.b.st == brain::St::Throw && (OnPaths(s) || shooter::enemy::RoleOf(s.id, false) == shooter::enemy::Role::Thrower)) shooter::ThrowTurn(s.elem, s.len / s.pace, shooter::enemy::RoleOf(s.id, false) == shooter::enemy::Role::Thrower);   // v117
        }
        if (shooter::Active()) {             // v115: what became of every strike: the next numbers come from here
            const bool strikes = s.b.st == brain::St::Lunge || s.b.st == brain::St::Charge;
            if (strikes) s.strikeNear = struck ? std::min(s.strikeNear, brain::HDist(pos, g_santa)) : brain::HDist(pos, g_santa);
            else if (struck && ++g_strikeLogs <= 80) Log("%u %s: nearest %.1f m (touch %.1f), he %.1f m up at %.1f m/s, then %s; there %.2f s after its first sign", s.id, before == brain::St::Charge ? "ran at him" : "struck", double(s.strikeNear), double(s.reach),
                double(me.y - g_santa.y), double(std::hypot(g_santaVel.x, g_santaVel.z)), s.b.st == brain::St::Stagger ? "stunned" : "over", double(s.sinceThere));
        }
        if (s.elem == g_traceElem && g_traceFor > 0.f && (o.restore || !follows || s.b.st == brain::St::Return))
            Log("trace %u: restore %d, place %d, follows %d, state %d, cue %d, crumbs %d, t %.1f, hunt %.1f, unseen %.1f, blocked %.1f", s.id, int(o.restore), int(o.place), int(follows), int(s.b.st), int(o.cue),
                int(s.b.nCrumbs), double(s.b.t), double(s.b.hunt), double(s.b.unseen), double(s.b.blocked));
        if (!follows) { o = brain::Home(s.b, g_active); s.b.noFloor = s.b.rooted = true; }
        // v77: one that was set down far from its path has no way back worth taking (it would warp home at once):
        // when it would give up it goes on hunting; stuck, it throws and warps nearer like any other.
        if (s.extra && s.b.engaged && s.b.st == brain::St::Return && g_rules.on && !g_wasDead) {
            brain::Set(s.b, brain::St::Chase, g_active);
            s.b.hunt = s.b.unseen = s.b.blocked = 0.f;
        }
        Write(s, o);
        if (g_rules.platformCombat && (g_rules.fierce || s.b.rushing) &&
            brain::HDist(s.b.pos,g_santa) < 14.f) {
            game::Vec3 head{s.b.pos.x,s.b.pos.y+std::min(2.2f,.8f+s.reach*.6f)+.42f,s.b.pos.z};
            if (s.b.st == brain::St::Stagger && s.b.open) {
                for (int j=0;j<3;++j) {
                    const float a=s.b.t*6.f+j*2.0944f;
                    cues.Add({{head.x+.32f*std::cos(a),head.y,head.z+.32f*std::sin(a)},19,.115f,s.b.t});
                }
            } else if (s.b.st == brain::St::Throw && !s.b.tossed) {
                cues.Add({head,21,.23f+.14f*s.b.t,s.b.t});
            } else if (brain::Danger(s.b)) {
                if (brain::Parryable(s.b) && moves::ParryReady())
                    cues.Add({head,19,.39f,s.b.t});
                else cues.Add({head,14,.29f,s.b.t});
            }
        }
        outOfReach = outOfReach || brain::OutOfReach(s.b, g_santa);
        struckAt = struckAt || s.b.st == brain::St::Lunge || s.b.st == brain::St::Charge;
        if (!s.b.engaged && s.roused <= 0.f && (!g_rules.on || brain::HDist(pos, g_santa) > std::max(30.f, g_rules.sight + 12.f))) { Drop(i); continue; }
        ++i;
    }
    if (g_rules.platformCombat) snow::Publish(cues,GetTickCount64());
    const brain::Perch was = g_perch;
    g_perch.Tick(outOfReach, struckAt, dt);
    if (was.t >= 2.f && g_perch.t == 0.f) Log("he stood out of reach for %.1f s at y %.1f: %d throws, %d leaps", double(was.t), double(g_santa.y), was.throws, was.leaps);
}

bool Perched() { return g_rules.on && g_perch.On(); }

void Shelter() {
    game::Vec3 me{};
    game::GetPos(me);
    if (g_rules.on) AllHome();
    g_safe.Begin(me.x, me.z);
}
void EndShelter() { g_safe.End(); g_rules.wait = false; }
bool Sheltered() { return g_rules.on && g_safe.On(); }

void Leave() {
    if (!g_slots.empty()) Clear();
    ClearSets();
}

// v67 (Blizzard): one that has got nowhere for long enough looks for a place near him: floor at about his height,
// 4.5 to 8 m from him, with a free line to him. One place a call. Found: it warps there. True = rays were used.
template <class Ray> bool TryWarp(Slot& s, Ray&& ray) {
    if (!shooter::Active() || OnPaths(s) || s.held || !s.b.engaged || s.b.flying || s.warpRest > 0.f || !s.b.floorKnown || s.b.noFloor) return false;
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 2);
    const float soon = core::PluginMain::Instance().GetConfig().blizzard_level >= 3 ? 0.7f : 1.f;
    if (s.b.stuck < kWarpAfter[level] * soon || brain::Danger(s.b) || s.b.st == brain::St::Stagger) return false;
    if (s.b.los && brain::HDist(s.b.pos, g_santa) < 10.f) return false;   // v68: near and with a free line: it throws, a warp of 4 m is no help
    const int t = s.warpTry++;
    if (t >= 36) { s.warpTry = 0; s.warpRest = 3.f; s.b.stuck = kThrowAfter + 0.1f; return false; }   // nowhere to go: it keeps throwing, and looks again later
    const float ang = float(t) * 2.39996f + float(s.id % 7), rad = 5.5f + float(t % 4) * 1.15f;   // v69: never nearer than 5.5 m, wherever he looks
    const V at{ g_santa.x + std::cos(ang) * rad, g_santa.y, g_santa.z + std::sin(ang) * rad };
    float hit = 0.f;
    if (ray(V{ at.x, at.y + 2.2f, at.z }, V{ 0.f, -1.f, 0.f }, 4.4f, hit) != 1) return true;
    const float floorY = at.y + 2.2f - hit;
    if (hit < 1.1f || std::fabs(floorY - g_santa.y) > 1.3f) return true;                // under a roof, or a step too high or low
    const V from{ at.x, floorY + 1.f, at.z };
    const float dx = g_santa.x - from.x, dy = g_santa.y + 0.9f - from.y, dz = g_santa.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
    const int r = ray(from, V{ dx / l, dy / l, dz / l }, l, hit);
    if (!(r == 0 || (r == 1 && hit >= l - 0.3f))) return true;                          // something between it and him
    // And floor on the way to him, so it does not come out on a ledge of its own.
    if (ray(V{ at.x + dx / l * 1.5f, floorY + 1.f, at.z + dz / l * 1.5f }, V{ 0.f, -1.f, 0.f }, 2.2f, hit) != 1) return true;
    const V to{ at.x, floorY + s.b.floorOff, at.z };
    WarpEvent e{ { s.b.pos.x, s.b.pos.y, s.b.pos.z }, { to.x, to.y, to.z }, kWarpTime[level] };
    if (g_warpEvents.size() < 8) g_warpEvents.push_back(e);
    if (++g_warps <= 20) Log("%u got nowhere for %.1f s: it warps %.0f m, to %.1f m from him", s.id, double(s.b.stuck), double(brain::HDist(s.b.pos, to)), double(rad));
    brain::Warp(s.b, to, kWarpTime[level]);
    s.warpTry = 0;
    s.warpRest = kWarpRest[level];
    s.roused = std::max(s.roused, 20.f);     // far from its own path: it stays after him
    return true;
}
// v77: see SetDown.
struct Set { uint8_t* elem; V to; float seconds, age, floorOff; };
std::vector<Set> g_sets;
bool SetDown(uint8_t* elem, const float* to, float seconds, float floorOff) {
    game::Element e{};
    void* next = nullptr;
    if (!elem || !to || !g_rules.on || g_sets.size() >= 4 || !game::ReadElement(elem, e, next)) return false;
    if ((e.behaviour != 9 && e.behaviour != 13) || !brain::Walker(KindNow(e)) || !Animated(e.type)) return false;
    g_sets.push_back({ elem, V{ to[0], to[1], to[2] }, seconds, 0.f, std::clamp(floorOff, -0.6f, 0.6f) });
    return true;
}
void ClearSets() { g_sets.clear(); }
void StepSets(float dt) {
    for (size_t i = 0; i < g_sets.size();) {
        Set& q = g_sets[i];
        q.age += dt;
        bool done = false;
        Slot* s = Find(q.elem);
        if (!s) {
            V at;
            if (i == 0 && !g_rouseAsk && ReadV(q.elem + game::kElemPos, at)) {   // taken up at the next look round, wherever it is
                g_rouseAsk = true;
                g_rouseAt = at;
                g_rouseAround = 0.5f;
                g_rouseFor = 90.f;
                g_scanWait = 0.0;
            }
        } else {
            s->roused = std::max(s->roused, 90.f);
            if (!s->held && !s->b.engaged) {              // off its path now, as the brain does it when it notices him
                V prev, target;
                float speed = 0.f;
                if (ReadV(s->elem + game::kElemPrev, prev) && ReadV(s->elem + game::kElemTarget, target) && game::ReadF(s->elem + game::kElemSpeed, speed)) {
                    if (!s->b.floorKnown) { s->b.floorOff = q.floorOff; s->b.floorKnown = true; }
                    s->b.noFloor = false;
                    brain::Engage(s->b, prev, target, herd::OwnSpeed(s->elem, speed));
                }
            }
            if (!s->held && s->b.engaged && !s->b.flying && s->b.floorKnown && !s->b.noFloor) {
                const V to{ q.to.x, q.to.y + s->b.floorOff, q.to.z };
                if (g_warpEvents.size() < 8) g_warpEvents.push_back({ { to.x, to.y - s->b.floorOff, to.z }, { to.x, to.y - s->b.floorOff, to.z }, q.seconds });
                Log("%u is set down %.0f m from him (an extra creature)", s->id, double(brain::HDist(to, g_santa)));
                brain::Warp(s->b, to, q.seconds);
                if (std::getenv("SCIT_CHECK")) { g_traceElem = s->elem; g_traceFor = 9.f; g_traceNext = 0.f; }   // only in the developer check
                s->extra = true;
                s->checked = true;                        // (not the "does it go where it is sent" test: it may stand and throw first)
                s->warpTry = 0;
                s->warpRest = 6.f;
                done = true;
            }
        }
        if (done || q.age > 8.f) {
            if (!done) Log("an extra creature stays on its own path (it did not leave it in 8 s)");
            g_sets.erase(g_sets.begin() + i);
        } else ++i;
    }
}

bool TakeWarp(WarpEvent& e) {
    if (g_warpEvents.empty()) return false;
    e = g_warpEvents.front();
    g_warpEvents.erase(g_warpEvents.begin());
    return true;
}
int Warps() { return g_warps; }
void RouseAround(const float* at, float around, float seconds) {
    if (!at || !g_rules.on) return;
    const V a{ at[0], at[1], at[2] };
    for (Slot& s : g_slots)
        if (!s.held && brain::HDist(s.b.pos, a) <= around && std::fabs(s.b.pos.y - a.y) < 14.f) s.roused = std::max(s.roused, seconds);
}
void ShotAt(const float* from, const float* dir, float length, float wide) {
    if (!from || !dir || !g_rules.on || g_safe.On()) return;
    namespace guard = shooter::guard;
    const int level = core::PluginMain::Instance().GetConfig().blizzard_level;
    const shooter::math::V3 eye{ from[0], from[1], from[2] }, way{ dir[0], dir[1], dir[2] };
    std::vector<Slot*> met;
    // (Further off than they see, nobody has asked yet whether the way is free: it is asked before it throws.)
    const auto knows = [](const Slot& s) { return s.b.los || (s.b.st == brain::St::Patrol && brain::HDist(s.b.pos, g_santa) > g_rules.sight); };
    for (Slot& s : g_slots)
        if (!s.held && knows(s) && OnPaths(s) && guard::Miss(eye, way, length, { s.b.pos.x, s.b.pos.y + 0.9f, s.b.pos.z }) < wide) met.push_back(&s);
    if (met.empty()) return;
    int late = 0;
    for (Slot& s : g_slots) {
        if (s.held || !knows(s) || !OnPaths(s)) continue;
        const bool itself = std::find(met.begin(), met.end(), &s) != met.end();
        bool beside = itself;
        for (const Slot* m : met) beside = beside || (brain::HDist(m->b.pos, s.b.pos) < guard::kBeside && std::fabs(m->b.pos.y - s.b.pos.y) < 5.f);
        if (!beside || (!itself && Racer(s.own))) continue;
        const auto role = shooter::enemy::RoleOf(s.id, false);
        // Those beside it only throw: one that he does not shoot at comes when he is near, not before.
        if (!s.temper.ShotAt(role, level, itself ? brain::HDist(s.b.pos, g_santa) : 1e9f)) continue;
        const float first = guard::kReact[std::clamp(level, 0, 3)] * (1.f + 0.6f * float(late++));   // one after the other
        s.b.tossWait = s.b.engaged ? std::min(s.b.tossWait, first * g_rules.pace) : first * g_rules.pace;
        s.turret = std::min(s.turret, first + 0.6f);
        s.roused = std::max(s.roused, guard::kFireFor[std::clamp(level, 0, 3)]);
    }
}
bool Planted(const uint8_t* elem) { const Slot* s = Find(elem); return s && s->b.noFloor && !s->held; }
float AngryFor(const uint8_t* elem) { const Slot* s = Find(elem); return s && s->b.engaged && s->temper.Angry() ? s->temper.angryFor : 0.f; }
void SetShade(uint8_t* elem) { if (elem && g_shades.size() < 64 && std::find(g_shades.begin(), g_shades.end(), elem) == g_shades.end()) g_shades.push_back(elem); }
void ClearShades() { g_shades.clear(); }
bool Has(const uint8_t* elem) { return Find(elem) != nullptr; }
bool Airborne(const uint8_t* elem) { const Slot* s = Find(elem); return s && s->b.flying; }
bool Quiet() { return g_safe.On() || g_away; }
bool Acting(const uint8_t* elem, int& act, float& t, float& len, bool& goes) {
    using shooter::pose::Act;
    if (const uint32_t w = herd::State(elem)) return shooter::PuppetActs(elem, w, act, t, len, goes);   // v125
    const Slot* s = Find(elem);
    if (!s || s->held) return false;
    const auto say = [&](Act a, float since, float whole, bool now) { act = int(a); t = std::max(0.f, since); len = std::max(0.05f, whole); goes = now; return true; };
    if (s->winds >= 0.f) return say(Act::Toss, shooter::guard::kHeave[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)] - s->winds, shooter::guard::kHeave[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)], false);
    if (!s->b.engaged) return false;
    const float t0 = s->b.t / s->pace, len0 = s->len / s->pace;     // (the clocks of a sign run at the pace of the level)
    switch (s->b.st) {
    case brain::St::Windup: return say(s->b.charging ? Act::Run : Act::Hit, t0, len0, false);
    case brain::St::Charge: return say(Act::Run, s->b.t, 1.f, true);
    case brain::St::Lunge: return say(Act::Hit, s->b.t, 1.f, true);
    case brain::St::Throw: return s->b.tossed ? say(Act::Toss, t0 - len0, 1.f, true) : say(Act::Toss, t0, len0, false);
    case brain::St::Leap: return s->b.tossed ? false : say(Act::Leap, t0, len0, s->b.flying);
    case brain::St::Recover: return say(Act::Spent, t0, len0, false);
    default: return s->b.flying ? say(Act::Leap, 0.f, 1.f, true) : false;
    }
}
bool TakeToss(TossEvent& e) {
    if (g_tossEvents.empty()) return false;
    e = g_tossEvents.front();
    g_tossEvents.erase(g_tossEvents.begin());
    return true;
}

void Probe(void* controller) {
    if (g_slots.empty() || !game::ray::Usable()) return;
    const auto ray = [&](V from, V dir, float len, float& dist) {
        game::ray::Hit h;
        const int r = game::ray::Cast(controller, from.x, from.y, from.z, dir.x, dir.y, dir.z, len, h);
        dist = h.dist;
        return r;
    };
    const size_t n = g_slots.size();
    int done = 0;
    size_t k = 0;
    for (; k < n && done < 4; ++k) {
        Slot& s = g_slots[(g_next + k) % n];
        const bool knew = s.b.noFloor;
        if (TryWarp(s, ray)) { ++done; continue; }
        if (brain::Probe(s.b, g_santa, RulesOf(s), ray)) ++done;
        if (s.b.noFloor && !knew) Log("%u has no fixed floor under it: left on its path", s.id);
        if (!s.b.noFloor && knew) Log("%u has a floor under it after all", s.id);   // v119
    }
    g_next = (g_next + k) % n;
}

bool Managed(uint8_t* elem) { return Managed(static_cast<const uint8_t*>(elem)); }
// ---- v123: playing together (herd.hpp) ----
namespace {
struct Place { float at[3]; };
Place Him() { return { { g_santa.x, g_santa.y, g_santa.z } }; }
}
bool Off(const uint8_t* elem) { const Slot* s = Find(elem); return s && s->b.engaged; }
void Mine(std::vector<ScBeast>& out) {
    for (const Slot& s : g_slots) {
        V at;
        float yaw = 0.f;
        const uint32_t index = herd::IndexOf(s.elem);
        if (!s.b.engaged || s.held || index == kScNone || !herd::Lives(s.elem) || !ReadV(s.elem + game::kElemPos, at) || !game::ReadF(s.elem + game::kElemYaw, yaw)) continue;
        const bool strikes = brain::Danger(s.b), leaps = s.b.st == brain::St::Leap && !s.b.flying && !s.b.tossed, throws = s.b.st == brain::St::Throw && !s.b.tossed;
        uint32_t w = 0;
        if (brain::Harmless(s.b) || s.b.flying || (s.b.st == brain::St::Leap && s.b.tossed)) w |= herd::kHarmless;
        if (strikes) w |= herd::kStrikes;
        if (s.b.st == brain::St::Windup) w |= herd::kWindsUp;
        if (strikes || leaps || throws) w |= herd::kSign;
        if (strikes && g_rules.fierce) w |= herd::kGold;
        if (strikes && brain::Parryable(s.b)) w |= herd::kNow;
        if (s.b.st == brain::St::Charge) w |= herd::kRuns;
        if (strikes && s.b.rushing) w |= herd::kRushes;
        if (s.b.flying) w |= herd::kAir;
        if (s.b.st == brain::St::Stagger && s.b.open) w |= herd::kOpen;
        if (s.own == 12 && (s.b.st == brain::St::Charge || s.b.st == brain::St::Lunge)) w |= herd::kSlides;
        out.push_back({ index, { at.x, at.y, at.z }, yaw, w, uint32_t(std::lround(std::clamp(s.rate, 0.f, 7.f) * herd::kRateOne)) });
    }
}
bool LetGo(uint8_t* elem, herd::Path& p) {
    for (size_t i = 0; i < g_slots.size(); ++i) {
        const Slot& s = g_slots[i];
        if (s.elem != elem) continue;
        const bool off = s.b.engaged;
        if (off) {
            const V at = s.b.crumbs[0];
            p = { { at.x, at.y, at.z }, { s.b.prev.x, s.b.prev.y, s.b.prev.z }, { s.b.target.x, s.b.target.y, s.b.target.z }, Walk(s), brain::Yaw(brain::HDir(s.b.prev, s.b.target)) };
        }
        Drop(i);
        return off;
    }
    return false;
}
void PlayRate(uint8_t* elem, const uint8_t* type, float k) { SetRate(elem, type, g_speedNow * k); }
void PuppetCue(uint8_t* elem, uint32_t rises) {
    void* type = nullptr;
    V at;
    if (!game::ReadPtr(elem + game::kElemType, type) || !type || !ReadV(elem + game::kElemPos, at)) return;
    const uint32_t own = IdOf(static_cast<uint8_t*>(type));
    const game::Vec3 head{ at.x, at.y + 1.4f, at.z };
    if (rises & herd::kSign) {
        if (std::none_of(g_puppetSigns.begin(), g_puppetSigns.end(), [&](const PuppetSign& p) { return p.elem == elem; }) && g_puppetSigns.size() < 64) g_puppetSigns.push_back({ elem });
        game::SpawnPresentSparkle(head, 2);
        if (rises & herd::kRushes) audio::music::ArmPitch(0.75f);
        game::PlaySound(brain::VoiceOf(own), &head, 0.8f);
        audio::music::DisarmPitch();
    }
    if (rises & (herd::kNow | herd::kAir)) {
        game::SpawnPresentSparkle(head, rises & herd::kNow ? 0 : 1);
        audio::music::ArmPitch(rises & herd::kNow ? 1.6f : 1.25f);
        game::PlaySound("Jumper_Action", &head, 0.7f);
        audio::music::DisarmPitch();
    }
}
void OthersTurn(float over) { if (g_measured) g_turns.Special(std::clamp(over, 0.f, 6.f)); }
bool Harmless(uint8_t* elem) {
    if (const uint32_t w = herd::State(elem)) return (w & herd::kHarmless) != 0;
    const Slot* s = Find(elem);
    // v121: a leap is no attack: what it does once it is down is one, with a sign of its own.
    return s && (s->held || brain::Harmless(s->b) || (g_measured && (s->b.flying || (s->b.st == brain::St::Leap && s->b.tossed) || (g_turns.peace > 0.f && brain::Preparing(s->b)))));
}
bool Preparing(uint8_t* elem) {
    if (const uint32_t w = herd::State(elem))   // v126: the partner's: it hurts here by its attack, not by running past
        return g_rules.on && (g_measured || g_rules.platformCombat || shooter::Active()) && herd::OnlyPasses(w, shooter::Active());
    const Slot* s = Find(elem);
    return s && g_rules.on && (g_rules.platformCombat || shooter::Active()) && brain::Preparing(s->b);
}
void Breathe() { if (g_measured) g_turns.Hurt(); }
bool HasHim(uint8_t* elem) { const Slot* s = Find(elem); return !g_safe.On() && !herd::Puppet(elem) && (!s || s->b.engaged || s->b.noFloor); }
bool Fair() { return !g_measured || g_turns.ride <= 0.f; }
bool Measured() { return g_measured; }
bool Free() { return !g_measured || g_turns.busy <= 0.f; }
std::string Doing(const uint8_t* elem) {
    static constexpr const char* kName[] = { "patrol", "alert", "chase", "windup", "lunge", "recover", "stagger", "return", "charge", "leap", "throw" };
    const Slot* s = Find(elem);
    if (!s) return "no brain";
    char b[140];
    std::snprintf(b, sizeof b, "%s (%d) for %.2f s%s%s%s, he has %.1f s of peace", size_t(s->b.st) < std::size(kName) ? kName[size_t(s->b.st)] : "?", int(s->b.st), double(s->b.t),
                  s->b.engaged ? "" : ", not engaged", s->b.flying ? ", in the air" : "", s->b.open ? ", open" : "", double(g_turns.ride));
    return b;
}
void Signs(std::vector<Sign>& out) {
    out.clear();
    if (!g_measured) return;
    const auto top = [](const uint8_t* elem, uint32_t own, Sign& s) {
        V at;
        if (!ReadV(elem + game::kElemPos, at)) return false;
        const float high = measure::MarkHigh(own, brain::KindOf(own));
        s.at[0] = at.x; s.at[1] = at.y + high; s.at[2] = at.z;
        s.size = high > 4.f ? 1.6f : high > 2.5f ? 1.25f : 1.f;
        return true;
    };
    for (const Slot& s : g_slots) {
        const bool strikes = brain::Danger(s.b), leaps = s.b.st == brain::St::Leap && !s.b.flying && !s.b.tossed, throws = s.b.st == brain::St::Throw && !s.b.tossed;
        Sign m;
        if (!s.b.engaged || !(strikes || leaps || throws) || !top(s.elem, s.own, m)) continue;
        m.gold = strikes && g_rules.fierce;      // blue: a swing stops it at any time; gold: only in the last moment
        if (strikes && brain::Parryable(s.b)) m.size *= 1.35f;
        out.push_back(m);
    }
    for (const PuppetSign& p : g_puppetSigns) {   // v123: the partner's
        const uint32_t w = herd::State(p.elem);
        void* type = nullptr;
        Sign m;
        if (!(w & herd::kSign) || !game::ReadPtr(p.elem + game::kElemType, type) || !type || !top(p.elem, IdOf(static_cast<uint8_t*>(type)), m)) continue;
        m.gold = (w & herd::kGold) != 0;
        if (w & herd::kNow) m.size *= 1.35f;
        out.push_back(m);
    }
    for (const Post& p : g_posts) {
        void* type = nullptr;
        Sign m;
        if (p.aim && game::ReadPtr(p.elem + game::kElemType, type) && type && top(p.elem, IdOf(static_cast<uint8_t*>(type)), m)) out.push_back(m);
    }
}
bool CanSpecial(uint8_t* elem) {
    if (g_safe.On() || g_platformGap > 0.f || shooter::WarningBusy()) return false;
    if (g_measured) {
        if (!g_turns.MaySpecial()) return false;
        for (const Slot& o : g_slots)     // never two things at once
            if (o.b.st == brain::St::Windup || o.b.st == brain::St::Lunge || o.b.st == brain::St::Charge || o.b.st == brain::St::Throw || o.b.st == brain::St::Leap) return false;
    }
    const Slot* s = Find(elem);
    if (!s) return true; // native throwers and ravens have no walker state
    return !s->held && !s->b.flying && s->b.special <= 0.f &&
           (s->b.st == brain::St::Chase || s->b.st == brain::St::Patrol);
}
void StartSpecial(uint8_t* elem, float hold, float over) {
    if (g_measured) { g_turns.Special(over); hold += measure::kRest; }
    if (shooter::Active()) shooter::StartWarning();
    else if (g_rules.platformCombat) g_platformGap = g_rules.adventureTiming ? .30f : .18f;
    if (Slot* s = Find(elem); s && s->b.st == brain::St::Chase) {
        s->b.special = hold * (g_measured ? std::max(1.f, g_rules.pace) : 1.f);
        if (g_measured) { s->b.chargeWait = std::max(s->b.chargeWait, s->b.special + 1.f); s->b.rushWait = std::max(s->b.rushWait, s->b.special + 1.f); }
    }
}
// v64: one that has left its path and has no free line to him is behind a wall or a house: its touch is nothing.
bool Walled(uint8_t* elem) { const Slot* s = Find(elem); return s && s->b.engaged && !s->b.los && s->b.unseen > 0.15f; }
bool Rushing(uint8_t* elem, float* dx, float* dz) {
    if (const uint32_t w = herd::State(elem)) {
        float yaw = 0.f, x = 0.f, z = 1.f;
        if (!(w & herd::kRushes) || !(w & herd::kRuns) || !game::ReadF(elem + game::kElemYaw, yaw)) return false;
        herd::Ahead(yaw, x, z);
        if (dx) *dx = x;
        if (dz) *dz = z;
        return true;
    }
    const Slot* s = Find(elem);
    if (!s || s->b.st != brain::St::Charge || !s->b.rushing) return false;
    if (dx) *dx = s->b.dir.x;
    if (dz) *dz = s->b.dir.z;
    return true;
}
bool Charging(uint8_t* elem) { if (const uint32_t w = herd::State(elem)) return (w & herd::kRuns) != 0; const Slot* s = Find(elem); return s && s->b.st == brain::St::Charge; }
bool Danger(uint8_t* elem) { if (const uint32_t w = herd::State(elem)) return (w & herd::kStrikes) != 0; const Slot* s = Find(elem); return s && brain::Danger(s->b); }

bool Fierce(uint8_t* elem) { return g_rules.on && g_rules.fierce && (Find(elem) || herd::Puppet(elem)); }
bool Unmoved(uint8_t* elem) { if (const uint32_t w = herd::State(elem)) return (w & herd::kStrikes) != 0 && (g_rules.fierce || (w & herd::kRushes)); const Slot* s = Find(elem); return s && g_rules.on && (g_rules.fierce || s->b.rushing) && brain::Danger(s->b); }
bool TakeOpen(uint8_t* elem) {
    if (herd::Puppet(elem)) return herd::TakeOpen(elem);
    Slot* s = Find(elem);
    if (!s || s->b.st != brain::St::Stagger || !s->b.open) return false;
    s->b.open = false;
    return true;
}
bool SwingParry(uint8_t* elem) {
    if (const uint32_t w = herd::State(elem)) {   // v123: its own game makes it dizzy; until that is heard of it is harmless here
        if (!(w & herd::kNow) || (w & herd::kHarmless) || !(g_rules.fierce || (w & herd::kRushes))) return false;
        herd::Quiet(elem, 0.7f);
        herd::Tell(herd::kParried, elem, Him().at);
        return true;
    }
    Slot* s = Find(elem);
    if (!s || !g_rules.on || !(g_rules.fierce || s->b.rushing) || !brain::Parryable(s->b)) return false;
    const bool charge = s->b.st == brain::St::Charge, rush = s->b.rushing;
    brain::Stagger(s->b, g_santa, brain::kSwingStagger, 0.8f, g_active);
    s->b.open = true;
    Log("%u parried with the sack%s", s->id, rush ? " out of its rush" : charge ? " out of its charge" : "");
    return true;
}

bool Dizzy(uint8_t* elem, float seconds) {
    if (herd::Puppet(elem)) { herd::Quiet(elem, 0.7f); herd::Tell(herd::kDizzy, elem, Him().at, seconds); return true; }
    Slot* s = Find(elem);
    if (!s || !s->b.engaged) return false;
    brain::Stagger(s->b, g_santa, seconds, 0.6f, g_active);
    if (s->b.st == brain::St::Stagger) s->b.open = g_rules.fierce;
    return true;
}

bool Hit(uint8_t* elem, const float* from) {
    if (herd::Puppet(elem)) {                // v123: its own game staggers it
        if (!Unmoved(elem)) { herd::Quiet(elem, 0.5f); if (shooter::On()) shooter::TellPush(elem, 0.f, 0.f); }
        return true;
    }
    Slot* s = Find(elem);
    if (s && Unmoved(elem)) return true;   // v24: only a parry stops it
    V prev, target;
    float speed = 0.f;
    if (!s || !g_rules.on || !ReadV(elem + game::kElemPrev, prev) || !ReadV(elem + game::kElemTarget, target) || !game::ReadF(elem + game::kElemSpeed, speed) ||
        !brain::Engage(s->b, prev, target, herd::OwnSpeed(s->elem, speed))) return false;
    brain::TakeHit(s->b, g_rules.fierce, from ? V{ from[0], from[1], from[2] } : g_santa, g_active);
    return true;
}
void Struck(uint8_t* elem, int how, const float from[3], float seconds) {
    Slot* s = Find(elem);
    if (!s || !s->b.engaged || s->held || !g_rules.on) return;
    const V at{ from[0], from[1], from[2] };
    if (how == 0) {
        TakeOpen(elem);                      // (what it counted is in the hit that was told)
        if (!Unmoved(elem)) brain::TakeHit(s->b, g_rules.fierce, at, g_active);
        return;
    }
    brain::Stagger(s->b, at, how == 1 ? brain::kSwingStagger : seconds, how == 1 ? 0.8f : 0.6f, g_active);
    if (s->b.st == brain::St::Stagger) s->b.open = how == 1 || g_rules.fierce;
    Log("%u %s by the partner", s->id, how == 1 ? "parried" : "made dizzy");
}
void Rouse(uint8_t* elem, float seconds, float around) {
    V at;
    if (!elem || !g_rules.on || !ReadV(elem + game::kElemPos, at)) return;
    int known = 0;
    for (Slot& s : g_slots)
        if (!s.held && brain::HDist(s.b.pos, at) <= around) { s.roused = std::max(s.roused, seconds); ++known; }
    g_rouseAsk = true;                    // and those the brain has not taken up yet, at the next look round (now)
    g_rouseAt = at;
    g_rouseAround = around;
    g_rouseFor = seconds;
    g_scanWait = 0.0;
    if (++g_rouses <= 12) Log("shot from %.0f m: %d already known within %.0f m of it are roused for %.0f s", double(brain::HDist(at, g_santa)), known, double(around), double(seconds));
}
bool Shove(uint8_t* elem, float seconds, float metres, const float* from) {
    if (herd::Puppet(elem)) { herd::Quiet(elem, std::min(seconds, 1.f)); shooter::TellPush(elem, seconds, metres); return true; }   // v125
    Slot* s = Find(elem);
    V prev, target;
    float speed = 0.f;
    if (!s || s->held || !g_rules.on || !ReadV(elem + game::kElemPrev, prev) || !ReadV(elem + game::kElemTarget, target) || !game::ReadF(elem + game::kElemSpeed, speed) ||
        !brain::Engage(s->b, prev, target, herd::OwnSpeed(s->elem, speed))) return false;
    brain::Stagger(s->b, from ? V{ from[0], from[1], from[2] } : g_santa, seconds, metres, g_active);
    return true;
}
void Hold(uint8_t* elem) {
    if (Slot* s = Find(elem)) s->held = true;
}
bool Parry(uint8_t* elem) {
    if (const uint32_t w = herd::State(elem)) {   // v125: the partner's, in the middle of its strike
        if (!(w & (herd::kStrikes | herd::kRuns)) || (w & herd::kHarmless)) return false;
        herd::Quiet(elem, 1.f);
        shooter::TellPush(elem, brain::kParryStagger, 0.8f);
        return true;
    }
    Slot* s = Find(elem);
    if (!s || !(s->b.st == brain::St::Lunge || s->b.st == brain::St::Charge || (s->b.st == brain::St::Windup && !s->b.charging && s->b.t > 0.35f))) return false;
    brain::Stagger(s->b, g_santa, brain::kParryStagger, 0.8f, g_active);
    Log("%u parried", s->id);
    return true;
}
void HurtSanta(uint8_t* elem) {
    Slot* s = Find(elem);
    if (!s || !s->b.engaged || s->b.st == brain::St::Return || s->b.flying) return;
    brain::Set(s->b, brain::St::Recover, g_active);
    s->b.t = -0.5f;
}

} // namespace scit::gameplay::creature_ai
