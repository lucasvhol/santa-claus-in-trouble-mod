#pragma once
// v56 Blizzard: what the creatures are in this mode. How they move and attack is the mod's creature brain
// (gameplay/creature_brain.hpp: they notice him by sight and by the noise he makes, chase, strike, charge, leap up to
// him and throw), switched on for this mode in its hardest form. Here is what the shooter adds: a role for each by what
// the game made it, and with the role how much it takes, how hard it hits and how easily a hit makes it flinch.
// Pure rules, tested.
#include "gameplay/creature_brain.hpp"
#include "shooter/shooter_math.hpp"

namespace scit::shooter::enemy {

enum class Role : int { Rusher, Thrower, Leaper, Brute, Roller, Flyer, Count };   // v63: the hedgehog rolls, the ravens dive
constexpr const char* kRoleName[int(Role::Count)] = { "rusher", "thrower", "leaper", "brute", "roller", "flyer" };

// By its number in the game's elements.txt (the same numbers the creature brain goes by), and by whether its kind
// throws by itself (behaviour 12). v54 went by the size of its ball, and every troll of the first level was a brute.
inline Role RoleOf(uint32_t id, bool throws) {
    switch (id) {
    case 367: case 13: case 14: case 15: case 400: return Role::Brute;    // the big troll, the polar bears
    case 16: case 17: case 18: case 19: return Role::Brute;               // v70: the yetis that stand and throw
    case 3: case 4: case 6: case 7: case 8: case 368: return Role::Thrower;   // v70: every snowman, walking or not
    case 12: return Role::Leaper;                                         // v70: the penguin that slides
    case 20: case 11: return Role::Leaper;                                // the little yeti and its like
    case 1: return Role::Roller;                                          // the hedgehog
    case 9: case 10: case 369: case 398: return Role::Flyer;              // the ravens
    case 2: case 366: case 397: case 399: return Role::Rusher;            // trolls
    default: return throws ? Role::Thrower : Role::Rusher;
    }
}

struct Stats {
    int health;       // what it takes
    int touch;        // what its touch costs him
    float pain;       // the chance that a hit of 25 makes it flinch (more for a harder hit, less for a lighter)
};
// v58: three or four mistakes end a life on Normal. (Long Night builds on these numbers too: its own rules scale them.)
constexpr Stats kStats[int(Role::Count)] = {
    { 100, 28, 0.40f },    // rusher: the common one
    { 80, 20, 0.60f },     // thrower: weak up close, flinches easily
    { 60, 24, 0.70f },     // leaper: small and quick
    { 300, 45, 0.10f },    // brute: big, slow to stop
    { 100, 28, 0.40f },    // roller, flyer: as the common one here (Long Night counts on these numbers);
    { 100, 28, 0.40f },    // what they are in Blizzard is below
};
inline const Stats& Of(Role r) { return kStats[std::clamp(int(r), 0, int(Role::Count) - 1)]; }
// v61, Blizzard: what one takes. Enough to reach him (the first play's log had every rusher down in under a second, 6 to
// 12 m away): the pistol needs five shots for the common one. More with every chapter, as he has more to shoot with by
// then, and by the mode's difficulty.
// v76: the later chapters on Hard took whole clips for one creature (a brute of chapter 3: 936, of chapter 5: 1152).
// A chapter adds 7 % now, not 15; the difficulty 80 / 100 / 110 / 120 % (Nightmare had Hard's); the brute starts lower.
constexpr int kBlizzardHealth[int(Role::Count)] = { 180, 130, 130, 520, 140, 40 };   // a raven: one shot of anything (v119: the leapers had 100, and were down before their first leap)
inline int HealthAt(Role r, int chapter, int level, bool trial=false) {
    if (trial && r==Role::Flyer && level==1) return 40;
    static constexpr int kLevel[4] = { 80, 100, 110, 120 };
    const int c = std::clamp(chapter, 1, 5);
    // Let slow, exposed targets scale less than flankers. Keep early breakpoints.
    constexpr int growth[]={5,4,6,4,5,7};
    const int i=std::clamp(int(r),0,int(Role::Count)-1);
    return kBlizzardHealth[i]*(100+growth[i]*(c-1))/100*kLevel[std::clamp(level,0,3)]/100;
}
// How long a weapon takes for that much if every shot hits whole: the first shot at once, then its pace.
inline float TimeToKill(math::Gun g, int health) {
    const math::GunDef& d = math::Def(g);
    const int a_shot = d.damage * d.pellets;
    return float((health + a_shot - 1) / a_shot - 1) * d.interval;
}
// The mode's own difficulty (0 easy, 1 normal, 2 hard): what a hit of theirs costs.
// v114: and what a kill gives him back: more from close by, little from far off (but never less when he is nearly gone).
inline int RecoveryFor(Role role,int level,int hp,float dist=10.f) {
    if(level>=3)return dist<7.f?6:0;   // v115: Nightmare gives only to who goes near
    const bool low=hp<=25 && level<=1;
    const int base=(level<=0?7:level==1?5:4)+(dist<7.f?4:dist>15.f && !low?-3:0);
    return base+(role==Role::Brute?4:0)+(hp<=25 && level<=1?3:0);
}
// v116: but never more than this at once. A bear's charge took 98 of his 100 on Nightmare: one mistake, and it was over.
constexpr int kMostAtOnce[4] = { 40, 50, 60, 72 };
inline int TouchAt(int damage, int level) { return std::min(kMostAtOnce[std::clamp(level, 0, 3)], level <= 0 ? std::max(1, damage * 3 / 5) : level == 1 ? damage : level == 2 ? damage * 3 / 2 : damage * 2); }   // v69: Nightmare twice

// v58: how they hunt in this mode, on top of the creature brain's hunt (made for Nightmare). They see as far as a
// shooter's fights are fought, hear a shot from nearly as far, leave their paths for good, run nearly as fast as he does,
// throw while they come, and leap to wherever he stands.
inline void Rules(gameplay::brain::Rules& r, float santaRun, int level) {
    const int l = std::clamp(level, 0, 2);
    static constexpr float kRun[3] = { 0.85f, 1.0f, 1.15f }, kSight[3] = { 20.f, 26.f, 32.f }, kNear[3] = { 12.f, 9.f, 7.f };
    static constexpr float kFrom[3] = { 22.f, 28.f, 34.f }, kRest[3] = { 3.65f, 2.8f, 2.1f }, kBall[3] = { 12.f, 15.f, 19.f };
    gameplay::brain::Hunt(r, santaRun * kRun[l]);
    r.sight = kSight[l];
    r.noticeUp = 15.f;
    r.roam = 25.f;
    r.patience = 3.f;
    r.jump = true;
    r.tossNear = kNear[l];
    r.tossFrom = kFrom[l];
    r.tossRest = kRest[l];
    r.ball = kBall[l];
    if (level >= 3) {                       // v69 Nightmare: further, faster, sooner
        r.sight += 8.f;
        r.run *= 1.2f;
        r.tossRest *= 0.7f;
        r.ball *= 1.2f;
    }
}
// v62, Blizzard only (Long Night keeps the hunt above as it was): they take turns, two to four at once, the others come
// round to his side meanwhile; and one that has left its path stays after him for a while, whatever is in its way.
inline void Squad(gameplay::brain::Rules& r, int level) {
    static constexpr int kAtOnce[3] = { 2, 3, 4 };
    r.attackers = level >= 3 ? 6 : kAtOnce[std::clamp(level, 0, 2)];
    r.flank = 3.5f;
    r.commit = 6.f;
}
// v62: one clear job each, on top of the rules above (the first play had every troll running, leaping, charging and
// throwing from 28 m all at once). The ones the game itself makes throw (snowmen, yetis) are not the brain's: they stay
// where they are and throw, which is their job.
// Shared only by new attack warnings. In-flight attacks and parry timing stay intact.
struct WarningGap {
    double next=0;
    bool Busy(double now) const { return now<next; }
    void Start(double now, double gap=.24) { next=now+gap; }
};
inline void RoleRules(Role role, gameplay::brain::Rules& r) {
    switch (role) {
    case Role::Rusher:                      // runs at him and strikes; gets up to him where it must; never throws
        r.toss = false; r.tossNear = 0.f;
        break;
    case Role::Leaper:                      // jumps: up, down, across, and at him from further off; never throws or charges
        r.toss = false; r.tossNear = 0.f;
        r.rush = 0;
        r.leapRest = 0.3f;
        r.leapFar += 2.f;
        r.lungeLen = 3.4f;
        break;
    case Role::Brute:                       // walks, slowly, and charges from far; stays on its floor
        r.toss = false; r.tossNear = 0.f;
        r.jump = false;
        r.run *= 0.62f;
        r.rush = std::max(r.rush, 2);
        r.rushFrom = 16.f;
        break;
    case Role::Roller:                      // v63, the hedgehog: curls up and rolls at him, fast and nearly straight,
        r.toss = false; r.tossNear = 0.f;   // from far off and again and again; it neither leaps nor throws
        r.jump = false;
        r.rush = 3;
        r.rushFrom = 22.f;
        r.rushTurn = 0.9f;
        r.chargeSign = 0.5f;
        break;
    default: break;
    }
}
// Keep ranged attacks across gaps. On open ground let snowmen shoot
// from the back line and leave space for melee enemies to close.
inline void Approach(Role role, gameplay::brain::Rules& r, bool stuck) {
    r.toss = true;
    r.tossNear = role == Role::Thrower ? 6.f : role == Role::Rusher ? 17.f : 0.f;
    if (stuck) r.tossNear = 6.f;
    if (role == Role::Brute) { r.chargeWarn = .84f; r.rushTurn *= .65f; r.extraRecovery += .3f; }
    if (role == Role::Leaper || role == Role::Roller) r.chainLimit = 1;
}

// v63: a hedgehog rolled up is all spines: a shot does this much of its damage (at least 1) until it has uncurled.
inline int Rolled(int damage) { return std::max(1, damage * 3 / 10); }
// v78: what a hit really takes, by what made it and what it met. Every weapon has creatures it is the answer to:
//  - the icicle goes through packed snow and spines (neither rule below holds for it) and takes a brute a quarter harder;
//  - a burst (bauble, star) and the shotgun inside 6 m break a snowman: half as much again, and no snow rule;
//  - a burst and the knife's stab get at a hedgehog that is rolled up.
// And two openings anyone can use: a hedgehog that has just uncurled (half as much again), and the back of a brute that
// has just run past him (double). `weak` says that one of these counted: he is told.
struct HitBy { math::Gun gun = math::Gun::Pistol; bool blast = false, stab = false; };
struct HitOn { Role role = Role::Rusher; bool head = false, walks = false, rolled = false, opening = false, back = false; float dist = 0.f; };
constexpr float kSnowFar = 10.f, kShotgunNear = 6.f, kOpenFor = 2.f, kUncurlFor = 1.6f;
inline int Dealt(int damage, const HitBy& by, const HitOn& on, bool* weak = nullptr, bool trial=false) {
    bool w = false;
    float d = float(damage);
    const bool icicle = by.gun == math::Gun::Icicle && !by.blast;
    if (on.head && !by.blast && !by.stab) d *= math::FeelOf(by.gun).head;
    switch (on.role) {
    case Role::Thrower: {
        const bool breaks = by.blast || (by.gun == math::Gun::Shotgun && on.dist <= kShotgunNear);
        if (breaks) { d *= 1.5f; w = true; }
        else if (!icicle && !on.head) d *= on.walks ? 2.f / 3.f : on.dist > kSnowFar ? (trial ? 2.f/3.f : 0.5f) : 1.f;
        break;
    }
    case Role::Roller:
        if (on.rolled) { if (by.blast || by.stab) w = true; else if (!icicle) d *= 0.3f; }
        else if (on.opening) { d *= 1.5f; w = true; }
        break;
    case Role::Leaper:                                       // v119: a penguin that has slid past him lies on its belly
        if (on.opening) { d *= 1.5f; w = true; }
        break;
    case Role::Brute:
        if (icicle) { d *= 1.25f; w = true; }
        if (on.opening && on.back && !by.blast) { d *= 2.f; w = true; }
        break;
    default: break;
    }
    if (weak) *weak = w;
    return std::max(1, int(d + 0.5f));
}
// Shots a weapon needs for one of `role` at `dist` m (in the body, standing; a snowman that stands), and how long
// that takes: the first shot at once, then its pace. The star and the bauble count as their burst's middle.
inline int ShotsFor(math::Gun g, Role role, int health, float dist) {
    const math::GunDef& def = math::Def(g);
    const int one = Dealt(def.flies ? def.damage : math::AtRange(def, dist), { g, def.flies, false }, { role, false, false, false, false, false, dist }) * def.pellets;
    return (health + one - 1) / one;
}
inline float TimeFor(math::Gun g, Role role, int health, float dist) { return float(ShotsFor(g, role, health, dist) - 1) * math::Def(g).interval; }
// v63: the ravens. One flies its own path until he is near; then, one at a time, it stoops at his head, goes through and
// climbs back to where it left its path. The place it makes for follows him for the first part of the way and then
// stands, so a step aside is enough if it is taken late.
constexpr float kDiveFrom = 20.f, kDiveAim = 0.40f, kDiveRest = 2.5f, kDiveSide = 2.2f;
inline int DivesAtOnce(int level) { return level <= 0 ? 1 : level == 1 ? 2 : level == 2 ? 3 : 4; }
inline float DiveTime(float dist) { return std::clamp(dist / 7.f, 1.4f, 3.2f); }
// Where it is `u` (0 .. 1) of the way: down to `to` at the half, and back up to `from` on the other side of a loop.
inline math::V3 DiveAt(math::V3 from, math::V3 to, float u) {
    u = std::clamp(u, 0.f, 1.f);
    const float w = std::sin(u * 3.14159265f), k = w * w;                  // 0, 1 at the half, 0
    const math::V3 d = math::Sub(to, from);
    const float l = std::max(0.01f, std::hypot(d.x, d.z));
    const float side = std::sin(u * 6.2831853f) * kDiveSide;               // out to one side going down, the other coming up
    return { from.x + d.x * k - d.z / l * side, from.y + d.y * k, from.z + d.z * k + d.x / l * side };
}
// Smooth raven facing helpers (engine convention: 180 - atan2(dx, dz) degrees, wrapped to [0, 360)).
inline float RavenYaw(math::V3 dir) {
    const float y = 180.f - std::atan2(dir.x, dir.z) / math::kDeg;
    return y < 0.f ? y + 360.f : y >= 360.f ? y - 360.f : y;
}
inline float TurnYaw(float current, float target, float maxStep) {
    const float diff = std::remainder(target - current, 360.f);
    float y = current + std::clamp(diff, -maxStep, maxStep);
    return y < 0.f ? y + 360.f : y >= 360.f ? y - 360.f : y;
}
// Forward swoop-through flight path: dives smoothly into `to` at u=0.5, continues FORWARD past `to`
// during pull-up, then banks gently back up to `from` so the bird never whips sideways or flies backward.
inline math::V3 SwoopAt(math::V3 from, math::V3 to, float u, float side = 1.f) {
    u = std::clamp(u, 0.f, 1.f);
    const math::V3 d = math::Sub(to, from);
    const float hDist = std::max(0.5f, std::hypot(d.x, d.z));
    const float fx = d.x / hDist, fz = d.z / hDist;
    const float rx = -fz * (side >= 0.f ? 1.f : -1.f), rz = fx * (side >= 0.f ? 1.f : -1.f);
    const float pi = 3.14159265f;
    const float s = std::sin(u * pi);
    const float down = s * s;                                               // 0 -> 1 at u=0.5 -> 0
    const float overshoot = u > 0.5f ? std::sin((u - 0.5f) * 2.f * pi) * std::min(5.f, hDist * 0.42f) : 0.f;
    const float bank = u <= 0.5f ? std::sin(u * 2.f * pi) * 0.85f
                                 : std::sin((u - 0.5f) * 2.f * pi) * std::min(3.8f, 1.6f + hDist * 0.18f);
    return { from.x + d.x * down + fx * overshoot + rx * bank,
             from.y + d.y * down,
             from.z + d.z * down + fz * overshoot + rz * bank };
}
constexpr float kRavenWarn = 0.62f;
// A creature shot comes back after this long (s), once he is this far (m) from its place; 0: it stays down.
inline float BackAfter(int level) { return level <= 0 ? 0.f : level == 1 ? 50.f : level == 2 ? 30.f : 12.f; }   // v69 Nightmare: soon, once, as a frost shade
constexpr float kBackFrom = 18.f;

// v77 "Extra creatures" (0 off, 1 some, 2 many): creatures that were shot are set down again ahead of him. How many may
// be about at once, how many a level gets in all, how many of those by now (`progress` 0 .. 1: the share of the level's
// presents he has), how long between two, and which of `n` shot ones sorted from weak to strong: the stronger the
// further he is.
constexpr float kExtraNear = 15.f, kExtraFar = 45.f;     // m from him: never nearer, never further
inline int ExtraAtOnce(int extra, int level) { return extra <= 0 ? 0 : (extra >= 2 ? 3 : 2) + (level >= 2 ? 1 : 0); }
inline int ExtraInAll(int extra, int chapter, int level) { return extra <= 0 ? 0 : (extra >= 2 ? 10 : 5) + std::clamp(chapter, 1, 5) + 2 * std::clamp(level, 0, 3); }
inline int ExtraByNow(int extra, int chapter, int level, float progress) {
    return extra <= 0 ? 0 : std::min(ExtraInAll(extra, chapter, level), 1 + int(std::clamp(progress, 0.f, 1.f) * float(ExtraInAll(extra, chapter, level))));
}
inline float ExtraGap(int extra, int level, int nearby = 2) {
    static constexpr float kBy[4] = { 1.25f, 1.f, 0.85f, 0.7f };
    const float spacing = nearby == 0 ? .55f : nearby == 1 ? .75f : 1.f;
    return (extra >= 2 ? 14.f : 24.f) * kBy[std::clamp(level, 0, 3)] * spacing;
}
// During a lull bring one visible patrol into the encounter. No spawns
// or changes to the level's kill count when extras are disabled.
struct PatrolPace {
    float quiet = 0.f;
    bool Ready(float dt, bool busy, int level) {
        quiet = busy ? 0.f : quiet + dt;
        return quiet >= (level <= 0 ? 7.f : level == 1 ? 4.5f : 3.f);
    }
};
inline int ExtraPick(int n, float progress, float roll) {   // roll 0 .. 1: a little chance around the place progress points at
    if (n <= 1) return 0;
    const float at = std::clamp(progress, 0.f, 1.f) * float(n - 1) + (std::clamp(roll, 0.f, 1.f) - 0.5f) * 1.5f;
    return std::clamp(int(std::lround(at)), 0, n - 1);
}

// Does this hit make it flinch? A hit that would take a quarter of a full life always shows on the small ones.
inline bool Pain(Role r, int damage, math::Rng& rng) {
    const float chance = Of(r).pain * float(damage) / 25.f;
    return rng.Next() < chance;
}

// A burst `dist` away from something: all of it within a third of its reach, then less, a quarter at the edge.
inline int BlastDamage(int damage, float dist, float reach) {
    if (!(dist < reach) || reach <= 0.f) return 0;
    const float third = reach / 3.f;
    const float k = dist <= third ? 1.f : 1.f - 0.75f * (dist - third) / (reach - third);
    return std::max(1, int(float(damage) * k + 0.5f));
}
// What a burst does to him: thrown away from it (m/s along the ground and up), and a small part of the damage.
struct Push { float along = 0.f, up = 0.f; int damage = 0; };
inline Push BlastPush(int damage, float dist, float reach) {
    const int d = BlastDamage(damage, dist, reach);
    if (!d) return {};
    const float k = float(d) / float(std::max(1, damage));
    return { 9.f * k, 4.f + 9.f * k, std::min(30, d / 4) };
}

// A thing that flies: the bauble in an arc, the star straight.
struct Flight { float speed, gravity, lift, life; };
inline Flight FlightOf(math::Gun g) {
    return g == math::Gun::Bauble ? Flight{ 24.f, 16.f, 0.10f, 4.f } : Flight{ 32.f, 0.f, 0.f, 3.f };
}

} // namespace scit::shooter::enemy
