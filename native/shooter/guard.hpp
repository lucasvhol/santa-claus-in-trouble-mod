#pragma once
// v113 "On their path": the way of fighting made for the original levels as they are. Those are paths of one to three
// tiles over a drop, and every creature walks up and down on its own piece of one. So:
//  1. it stays there (creature_brain.hpp, Rules::guard): it faces him from its path and attacks along it, and goes no
//     further from it than its leash. Nothing hunts him through the level or comes out of the snow behind him. The little
//     yetis are the exception: they leap over to him, and go back;
//  2. an edge is a weapon: a hard hit throws it over the nearest one, and that is a kill;
//  3. a kill gives the dodge dash back, in the air too.
// v114 "As he does to them" (the first play of the above: far off they hardly answered, close by they stood still):
//  4. whoever is shot at from far answers in kind: a line of fire that meets one or goes close by it counts, and those
//     beside it join in. Left alone they throw seldom;
//  5. whoever has him near loses its temper: it leaves its path and comes at him, runs, charges again and again and gets
//     over a gap; a shot from half far does the same. When he is well away again it goes back.
// Pure rules, tested (TestGuard).
#include "shooter/enemy_brain.hpp"

#include <cmath>
#include <vector>

namespace scit::shooter::guard {
using enemy::Role;

constexpr float kLeash[int(Role::Count)] = { 5.f, 3.f, 14.f, 8.f, 12.f, 0.f };   // m from its own path
// s between two throws of one of them: left alone, and under fire. How long it stays under fire after the last shot, and
// how long until the first answer (the 0.6 s in which it is seen to aim come on top).
constexpr float kTossCalm[4] = { 6.0f, 4.2f, 3.0f, 2.2f }, kTossFire[4] = { 3.4f, 2.1f, 1.45f, 1.0f };
constexpr float kFireFor[4] = { 3.f, 4.f, 5.f, 6.f }, kReact[4] = { 1.0f, 0.65f, 0.4f, 0.2f };
constexpr float kNearMiss = 2.2f, kBeside = 10.f;                                 // m from the line of fire; m from one that was shot at
constexpr float kFarBall[4] = { 0.f, 0.2f, 0.35f, 0.45f };                        // x faster, what is thrown from 36 m (from 12 m on, evenly; v120: it was up to 0.7)
constexpr int kComing[4] = { 2, 3, 4, 5 };                                        // the ones that only stand and throw add none when this many are on their way
// m: nearer than this it comes for him. x this, when he shoots at it from there. x that, until he is away again.
constexpr float kNear[4] = { 6.f, 8.5f, 11.f, 14.f }, kNearShot = 1.6f, kNearKeep = 1.5f;
constexpr float kAngryFor[4] = { 1.5f, 2.5f, 4.f, 6.f };                          // s it goes on after that
constexpr float kChase[4] = { 8.f, 12.f, 16.f, 22.f };                            // m from its own path it comes at most
constexpr float kPace[4] = { 1.05f, 1.15f, 1.15f, 1.05f };                        // x the run of enemy::Rules: Normal just catches him walking backwards
constexpr float kWaveRest[4] = { 7.f, 5.2f, 4.2f, 3.2f };                         // ... two waves of one troll
constexpr float kWaveNear = 3.f, kWaveFar = 14.f, kWaveEnd = 17.f;                // m: from where to where it slams; how far the wave runs

// v115: what makes Hard hard (the log of the first play on Hard and Nightmare: 15 came at him, none ever touched him).
// Their strikes go to where he will be (x his speed; 0: to where he is), they walk on while they wind up (x their run),
// a rush turns after him until so long before it is there, and Hard and Nightmare throw a second ball behind the first.
constexpr float kLead[4] = { 0.f, 0.45f, 0.8f, 1.f }, kPress[4] = { 0.f, 0.35f, 0.65f, 0.85f }, kFix[4] = { 0.24f, 0.18f, 0.13f, 0.09f };
constexpr float kSecondBall[4] = { 0.f, 0.f, 0.5f, 1.f }, kSecondAfter = 0.17f;   // how often; s after the first
// v116: he jumps over a charge, and on Easy and Normal that is a sure way out of it. On Hard and Nightmare one that would
// pass under him waits until it meets him as he comes down, and runs to where he will land. (Waiting for the landing
// itself made them milder: who hops all the time was hardly attacked any more.)
constexpr bool kTimed[4] = { false, false, true, true };
// The ones that only stand (snowmen, the big yetis, trolls on a lift) had nothing for one who stands before them: a
// snowman throws three at once, side by side, the others slam the ground. Shown first for so long, and then not again for:
constexpr float kNearTell[4] = { 0.9f, 0.75f, 0.62f, 0.52f }, kNearRest[4] = { 4.5f, 3.2f, 2.3f, 1.7f };
constexpr float kPostNear = 0.8f;            // x kNear
// The ravens, which were the same at every level: m from where they dive, s between two dives (shared by those that may
// dive at once). One he shoots at and misses is the next.
constexpr float kDiveFar[4] = { 15.f, 18.f, 21.f, 24.f }, kDiveRest[4] = { 3.4f, 2.7f, 2.1f, 1.6f }, kDiveShot = 36.f;
// v117 (the user: "ravens come really fast and without a cue"; from 28 m one arrived 1.6 s after a hop of 0.6 s, a new one
// every 0.35 s): s it rears up first, m/s on its way down on average, s it takes at least, how many at once, s between two
// arrivals, and s before it is there that it is heard. What a dive costs, before the difficulty (it was 28).
constexpr float kDiveWarn[4] = { 1.1f, 0.95f, 0.85f, 0.75f }, kDiveSpeed[4] = { 8.f, 9.5f, 11.f, 12.5f }, kDiveLeast[4] = { 0.95f, 0.85f, 0.75f, 0.68f };
constexpr int kDivesAtOnce[4] = { 1, 1, 2, 2 }, kDiveTouch = 18;
constexpr float kDiveApart = 0.9f, kDiveHeard = 0.5f;
inline float DiveFor(int level, float dist) { const int l = std::clamp(level, 0, 3); return 2.f * std::max(kDiveLeast[l], dist / kDiveSpeed[l]); }   // there and back
// v117: the snowmen (and all that stand and throw) take turns. In 2-2 eleven stand within 20 m, each with its own clock: 14
// attacks in 3.5 s on Nightmare. Now one begins after the other, so many in a row, and then all rest a moment: that is his
// turn. Each one is seen to wind up for so long first.
constexpr float kTurnGap[4] = { 1.5f, 1.15f, 0.85f, 0.65f }, kTurnPause[4] = { 3.2f, 2.6f, 2.0f, 1.6f }, kHeave[4] = { 0.8f, 0.7f, 0.6f, 0.5f };
constexpr int kTurnRow[4] = { 2, 3, 4, 5 };
struct Turns {
    float gap = 0.f;
    int row = 0;
    void Step(float dt) { gap -= dt; if (gap < -2.f) row = 0; }        // (a while of nothing: the row begins anew)
    bool May() const { return gap <= 0.f; }
    void Take(int level) {
        const int l = std::clamp(level, 0, 3);
        gap = kTurnGap[l];
        if (++row >= kTurnRow[l]) { row = 0; gap = kTurnPause[l]; }
    }
};
constexpr float kBigLead = 0.55f;            // x kLead: a step to the side, and it runs past (its back is then open)
// v118 "The raven's measure" (the user on v117: "Ravens all perfect, can you balance the enemies with a similar
// philosophy?"). What made them right, asked of everyone: it is seen first, with its whole body; from that sign on he has a
// time he can count on, however near it is; it has a top speed; half a second before it is there it is heard; two are never
// there together; and what one mistake costs is a third less. In exchange they do it more often and from further off: on
// Nightmare most trolls were down before they had begun anything (played: 11 strikes in six levels).
//  s a charge is wound up; m/s it runs at most; s from its first sign until it is there, at least.
constexpr float kRunWarn[4] = { 1.0f, 0.78f, 0.66f, 0.6f }, kRunTop[4] = { 9.f, 12.f, 14.f, 15.f }, kRunLeast[4] = { 1.7f, 1.4f, 1.2f, 1.15f };
constexpr float kRunFrom[4] = { 10.f, 13.f, 16.f, 19.f }, kRunRest[4] = { 8.f, 5.5f, 3.6f, 2.6f }, kRunHeard = 0.5f;   // m; s between two of one of them; s before it is there
//  s it stands ready while he is in the air: every charge that missed on Hard went under him at the top of a jump.
constexpr float kHold[4] = { 0.f, 0.5f, 0.8f, 0.85f };
constexpr float kRunUp[4] = { 0.f, 0.5f, 0.7f, 0.85f };      // x its run, meanwhile
//  s a strike from close by is wound up, and the ones that follow it.
constexpr float kHitWarn[4] = { 0.75f, 0.60f, 0.52f, 0.46f }, kHitNext[4] = { 0.60f, 0.50f, 0.44f, 0.40f };
//  s between two that arrive, whoever they are.
constexpr float kApart[4] = { 1.2f, 0.85f, 0.65f, 0.55f };
//  x its run while it winds up a strike (kPress was for half as long), and how much of his speed it reckons with.
constexpr float kStay[4] = { 0.f, 0.75f, 0.85f, 0.95f }, kAims[4] = { 0.f, 0.7f, 0.95f, 1.f };
//  By what it is: x the time it is wound up (the heavy ones are slower), x its top speed.
constexpr float kSlow[int(Role::Count)] = { 1.f, 1.f, 0.72f, 1.25f, 1.f, 1.f }, kQuick[int(Role::Count)] = { 1.f, 1.f, 1.f, 0.95f, 1.12f, 1.f };
//  What a touch costs, before the difficulty (it was 28, 20, 24, 45, 28; the raven's is kDiveTouch).
constexpr int kTouch[int(Role::Count)] = { 24, 17, 20, 32, 21, kDiveTouch };
//  s the slam of a troll is shown (it was .8 to .35).
constexpr float kSlamTell[4] = { 0.95f, 0.8f, 0.68f, 0.58f };
// v119 "The others" (the user on v118: "I loved it, can you balance and do other improvements to the other creatures"): those
// that had been left behind. Three little yetis or penguins did 4 damage on Nightmare to one who looks, three trolls 46.
//  The penguins throw themselves on their belly from far off, dead straight, and slide on past him: one step aside, and it
//  lies there. (The game's own sliding penguin, 35 of them, only went faster along its path when he stood in line with it:
//  it is one of these now.)
constexpr bool Slides(uint32_t id) { return id == 11 || id == 12; }
constexpr float kSlideFrom[4] = { 8.f, 11.f, 14.f, 17.f }, kSlidePast[4] = { 3.f, 3.5f, 4.f, 4.5f }, kSlideOpen[4] = { 1.0f, 0.8f, 0.6f, 0.5f };
//  The little yetis hop to and fro as they come, turn after him, and do it again and again: s between two of one.
constexpr float kSmallRest[4] = { 6.f, 3.4f, 2.0f, 1.4f }, kWeave[4] = { 0.2f, 0.35f, 0.5f, 0.6f };
//  The bears on racing sleds (9 and 12 m/s) go round their track in the original, and he crosses it between two of them. Eight
//  of them share the one of 3-2. They stay on it until he shoots at one: that one leaves it and comes for him.
constexpr bool Races(uint32_t id) { return id == 14 || id == 15; }
constexpr int kBump = 22, kRacerHealth = 60;                                      // what one costs that only went by; % of a bear's health
constexpr float kStride[4] = { 4.5f, 5.5f, 6.5f, 7.2f };                          // m/s: a bear on its way to him
//  Whatever is thrown from near is in the air for so long at least (s), and is no slower than this (m/s).
constexpr float kFlyLeast[4] = { 0.8f, 0.7f, 0.62f, 0.55f }, kFlySlow = 7.f;       // (v120: it was .75 to .45)
inline float BallSpeed(float speed, float dist, int level) { return speed * (1.f + kFarBall[std::clamp(level, 0, 3)] * std::clamp((dist - 12.f) / 24.f, 0.f, 1.f)); }
inline float FlySpeed(float speed, float dist, int level) { return std::min(speed, std::max(kFlySlow, dist / kFlyLeast[std::clamp(level, 0, 3)])); }
//  Something that goes its own way: in how many s it is nearest to him, and how near (m). `rel` from him to it, `vel` its own.
struct Pass { float in = 99.f, miss = 99.f; };
inline Pass Passing(math::V3 rel, math::V3 vel) {
    const float v2 = math::Dot(vel, vel), a = -math::Dot(rel, vel);
    if (v2 < 0.01f || a <= 0.f) return {};
    const float t = a / v2;
    return { t, math::Len(math::Add(rel, math::Mul(vel, t))) };
}
// v120 "The balls too" (played on Nightmare, 90 minutes: of 45 hits 19 were balls and cost 548 health, all creatures but the ravens
// together 7). They had been left out of the raven's measure: thrown from up to 40 m, where nobody sees an arm go up, only those from
// behind had an arrow at the crosshair, none was heard before it was there, and two of three were red without any order. Now: one that
// will meet him is shown for the last second from wherever it comes and heard for the last half, it counts among those that arrive (two
// are never there together), and what it costs is a quarter less. Red and blue take turns; what comes three at a time (one parry sends all back) is blue.
constexpr int kBall = 12, kBallFan = 10, kBallSmall = 11, kBallSpine = 10, kBallBig = 20;   // before the difficulty: a snowball, one of three, a little yeti's, a quill, the red one that bursts
constexpr float kBallShown = 1.f, kBallHeard = 0.5f, kBallNear = 1.1f;       // s; s; m: passing further off it is none of his business
constexpr bool RedBall(int level, unsigned n) { return level >= 3 && (n & 1u) == 0; }   // n: 1, 2, 3 ... the balls of one level
//  s from the beginning of the throw until it is there, from so far off.
constexpr float kBallFast[4] = { 0.85f, 1.f, 1.15f, 1.3f };
inline float BallIn(float dist, int level) { const int l = std::clamp(level, 0, 3); return kHeave[l] + dist / FlySpeed(BallSpeed(15.f * kBallFast[l], dist, l), dist, l); }
//  One he only walks into, while it does nothing: this much of its touch.
constexpr int Brush(int touch) { return touch * 2 / 3; }
struct Arrivals {                            // who is on his way to him, and in how many s
    struct One { const void* who; float in; };
    std::vector<One> list;
    void Step(float dt) { for (One& o : list) o.in -= dt; std::erase_if(list, [](const One& o) { return o.in < -0.2f; }); }
    void Add(const void* who, float in) { Drop(who); if (list.size() < 16) list.push_back({ who, in }); }
    void Drop(const void* who) { std::erase_if(list, [&](const One& o) { return o.who == who; }); }
    bool Free(const void* who, float in, float apart) const { for (const One& o : list) if (o.who != who && std::fabs(o.in - in) < apart) return false; return true; }
    void Tell(const void* who, gameplay::brain::Rules& r, int level) const {
        r.apart = kApart[std::clamp(level, 0, 3)];
        for (const One& o : list) if (o.who != who && r.dues < 6) r.due[r.dues++] = o.in;
    }
};
inline void Measure(Role role, gameplay::brain::Rules& r, int level) {
    const int l = std::clamp(level, 0, 3), k = std::clamp(int(role), 0, int(Role::Count) - 1);
    r.windup = kHitWarn[l] * kSlow[k] * r.pace;                 // (these run at the pace of the level)
    r.follow = kHitNext[l] * kSlow[k] * r.pace;
    r.press = kStay[l] * (role == Role::Brute ? 0.5f : 1.f);
    r.lead = kAims[l] * (role == Role::Brute ? kBigLead : 1.f);
    r.chargeWarn = kRunWarn[l] * kSlow[k] * r.pace;
    r.least = kRunLeast[l] * (role == Role::Brute ? 1.12f : role == Role::Leaper ? 0.8f : 1.f);
    r.top = kRunTop[l] * kQuick[k];
    r.rushRest = kRunRest[l] * (role == Role::Brute ? 1.25f : 1.f);
    r.runUp = role == Role::Rusher ? kRunUp[l] : 0.f;           // the trolls come on with their arms up; the others gather themselves where they are
    r.chargeSign = kRunHeard;
    r.holds = kHold[l];
    r.timed = false;                         // (it waits when it is ready now, not before it begins)
    r.extraToss = std::max(0.f, kHeave[l] * r.pace - gameplay::brain::kTossWarn);
}
// How long until it is there, for one that winds up.
inline float ThereIn(const gameplay::brain::Body& b, const gameplay::brain::Rules& r, float dist, float reach, float walk) {
    const float wait = std::max(0.f, (b.warn > 0.f ? b.warn : r.StrikeTime(b.charging, b.strikes)) - b.t) / std::max(0.5f, r.pace), way = std::max(0.f, dist - reach - (b.charging ? wait * r.runUp * r.Chase(walk) : 0.f));
    return wait + (b.charging ? way / std::max(1.f, b.rushing ? r.Rush(walk) : r.Charge(walk)) : 0.12f);
}
// How long until he is on the floor again, `high` m above it and going up at `up` m/s (the game's gravity: 9.2).
inline float Landing(float high, float up) { return high <= 0.02f && up <= 0.f ? 0.f : std::clamp((up + std::sqrt(std::max(0.f, up * up + 18.4f * std::max(0.f, high)))) / 9.2f, 0.f, 1.8f); }
// The bears and the big yetis take turns: so many run at him or strike at once. Two at once took Hard from a hard fight to
// a lost one (simulated with the weapons he has by chapter 3).
constexpr int kBigAtOnce[4] = { 1, 1, 1, 1 };
constexpr float kBigOpen[4] = { 0.f, 0.f, 0.5f, 0.6f }, kBigPace[4] = { 1.3f, 1.3f, 1.2f, 1.1f };   // s longer that it stands open after a strike; x its run when angry
// The little yetis struck only when they touched him already, and he is the faster one: three of them did him no harm at any
// level. Now they come at him from so far in one quick dash, when he is near or has shot at them from near (0: they don't).
constexpr float kPounce[4] = { 0.f, 7.f, 10.f, 13.f };       // (v119: from further; it was 6, 8.5, 11)
// A pistol's hit in the head stuns: s, and s until the next one of the same can. It froze every one of them for 0.6 of
// each second, in the middle of a charge too. From Normal on a strike goes on; on Nightmare it stuns nobody. Over an edge
// it still goes with a hit in the head, at every level.
constexpr float kStun[4] = { 0.6f, 0.45f, 0.35f, 0.f }, kStunRest[4] = { 1.f, 1.8f, 3.f, 1e9f };
inline bool HeadStuns(int level, bool strikes, double since) {
    const int l = std::clamp(level, 0, 3);
    return kStun[l] > 0.f && since > double(kStunRest[l]) && (l == 0 || !strikes);
}
inline float NearOf(Role role, int level) {
    static constexpr float kBy[int(Role::Count)] = { 1.f, 0.9f, 1.25f, 1.1f, 1.3f, 1.f };
    return kNear[std::clamp(level, 0, 3)] * kBy[std::clamp(int(role), 0, int(Role::Count) - 1)];
}
inline float ChaseOf(Role role, int level) { return std::max(kChase[std::clamp(level, 0, 3)], kLeash[std::clamp(int(role), 0, int(Role::Count) - 1)] + 3.f); }   // never less than when it is calm
inline bool Comes(Role role) { return role != Role::Thrower && role != Role::Flyer; }   // the snowmen stay and throw all the faster
// m from `p` to the line of fire (behind its start or past its end: far).
inline float Miss(math::V3 from, math::V3 dir, float length, math::V3 p) {
    const math::V3 d = math::Sub(p, from);
    const float along = math::Dot(d, dir);
    return along < 0.f || along > length ? 1e9f : math::Len(math::Sub(d, math::Mul(dir, along)));
}
struct Temper {
    float fire = 0.f, anger = 0.f, angryFor = 0.f;      // s left of both; s it has been angry
    bool Angry() const { return anger > 0.f; }
    // Shot at from `dist` m. True: it was not under fire yet, so its first answer comes after kReact.
    bool ShotAt(Role role, int level, float dist) {
        const int l = std::clamp(level, 0, 3);
        const bool first = fire <= 0.f;
        fire = kFireFor[l];
        if (dist < NearOf(role, l) * kNearShot) anger = std::max(anger, kAngryFor[l]);
        return first;
    }
    // One frame. `sees`: a free line to him; `off`: m from its path to him: further than it would come it stays, and throws.
    // True: it loses its temper now.
    bool Step(Role role, int level, float dist, float off, float up, bool sees, float dt) {
        const int l = std::clamp(level, 0, 3);
        const bool was = angryFor > 0.f;
        fire = std::max(0.f, fire - dt);
        anger = std::max(0.f, anger - dt);
        if (sees && std::fabs(up) < 3.5f && dist < NearOf(role, l) * (was ? kNearKeep : 1.f)) anger = kAngryFor[l];
        if (Comes(role) && off > ChaseOf(role, l) + (was ? 1.5f : 0.f)) anger = 0.f;
        angryFor = anger > 0.f ? angryFor + dt : 0.f;
        return !was && angryFor > 0.f;
    }
};

// On top of everything enemy_brain.hpp says about this one.
// `stuck`: it has been after him for a while and got no nearer.
inline void Apply(Role role, gameplay::brain::Rules& r, int level, const Temper& temper = {}, bool stuck = false, uint32_t id = 0) {
    const int l = std::clamp(level, 0, 3);
    const bool angry = temper.Angry(), fire = temper.fire > 0.f || (angry && !Comes(role));
    r.again = fire || angry;
    if (angry) r.alert = 0.15f;
    r.lead = kLead[l] * (role == Role::Brute ? kBigLead : 1.f);
    r.press = kPress[l] * (role == Role::Brute ? 0.5f : 1.f);
    r.fix = kFix[l];
    if (role == Role::Brute) r.extraRecovery += kBigOpen[l];
    r.timed = kTimed[l];
    Measure(role, r, l);                     // v118
    if (role == Role::Brute) r.stride = kStride[l];                  // v119
    r.askFloor = true;
    r.patience = 1.2f;
    r.flank = 0.f;
    r.tossRest = (fire ? kTossFire[l] : kTossCalm[l]) * r.pace;      // (its clock runs at the pace of the level)
    if (role == Role::Leaper && (angry || !fire)) {   // it does come, as far as its leash, and turns back there
        r.commit = 2.f;
        r.roam = 0.f;
        r.roam = (angry ? ChaseOf(role, l) : kLeash[int(role)]) - r.Leash();
        if (angry) {
            r.leapRest = 0.15f; r.run *= kPace[l];
            if (Slides(id)) {                // v119: the penguin, on its belly
                r.rush = std::max(1, l); r.rushFrom = kSlideFrom[l]; r.rushTurn = 0.35f; r.chargeMin = 1.6f; r.past = kSlidePast[l];
                r.extraRecovery += kSlideOpen[l];
            } else if (kPounce[l] > 0.f) { r.rush = l; r.rushFrom = kPounce[l]; r.rushTurn = 1.4f; r.chargeMin = 1.2f; r.rushRest = kSmallRest[l]; }   // v116
            r.weave = Slides(id) ? 0.f : kWeave[l];
        }
        return;
    }
    // (A little yeti shot at from too far to come stands and answers as the others do.)
    if (angry && Comes(role)) {              // off its path and at him
        static constexpr int kRush[4] = { 1, 2, 3, 3 };
        static constexpr float kUp[4] = { 0.f, 1.3f, 2.5f, 3.5f }, kDown[4] = { 0.f, 3.f, 5.f, 8.f }, kFar[4] = { 0.f, 4.25f, 5.f, 6.f };
        r.guard = 0.f;
        r.commit = 1.f;
        r.flank = 1.f;
        r.run *= kPace[l] * (role == Role::Brute ? kBigPace[l] : 1.f);
        r.rush = std::max(r.rush, kRush[l]);
        r.rushFrom = std::max(r.rushFrom, kRunFrom[l]);              // v118
        r.jump = role == Role::Rusher && l > 0;                      // over a gap to him, up a step: not on Easy
        r.leapUp = kUp[l]; r.leapDown = kDown[l]; r.leapFar = kFar[l];
        r.leapAfter = 0.25f; r.leapRest = 0.8f;
        r.toss = true;
        r.tossNear = stuck ? 3.f : 0.f;      // only when it can't get to him
        r.tossRest = kTossFire[l] * r.pace;
        r.roam = 0.f;
        r.roam = ChaseOf(role, l) - r.Leash();
        return;
    }
    r.guard = std::max(1.f, kLeash[std::clamp(int(role), 0, int(Role::Count) - 1)]);
    r.jump = false;
    r.commit = 0.f;
    r.toss = true;
    r.tossNear = role == Role::Thrower ? 2.f : NearOf(role, l);      // nearer: it comes
    if (role == Role::Rusher) r.rush = std::min(r.rush, 2);
}

// ---- edges ----
struct Push { float metres = 0.f, turn = 0.f, seconds = 0.6f; };   // how far, how far aside it may be turned towards an edge (radians)
constexpr Push kKick{ 2.0f, 0.5f, 0.9f }, kSentBack{ 2.2f, 0.87f, 0.7f }, kParried{ 1.8f, 0.6f, 1.2f };
constexpr int kKickDamage = 40;
constexpr float kPistolRest = 1.f;           // s until the pistol pushes the same one again
inline Push PushOf(math::Gun g, bool stab) {
    switch (g) {
    case math::Gun::Sack:    return stab ? Push{ 2.2f, 0.87f, 0.7f } : Push{ 1.6f, 0.44f, 0.6f };
    case math::Gun::Pistol:  return { 1.8f, 0.5f, 0.6f };      // only in the head
    case math::Gun::Shotgun: return { 2.6f, 0.87f, 0.7f };     // only with half its load
    case math::Gun::Icicle:  return { 2.2f, 0.6f, 0.7f };
    case math::Gun::Bauble: case math::Gun::Star: return { 3.0f, 1.0f, 0.8f };
    default: return {};                                        // the fast ones wear them down, they push nobody
    }
}
// A brute is too heavy until little is left of it, or for the heaviest hits. A raven has nothing to fall off.
inline bool GoesOver(Role role, int damage, int left, int full) {
    if (role == Role::Flyer) return false;
    return role != Role::Brute || damage >= 200 || left * 5 <= full * 2;
}

constexpr float kDrop = 3.f, kDeep = 14.f;   // m: less is a step, not an edge; deeper is not looked
struct Edge { math::V2 dir{}; float at = 0.f, drop = kDeep; };      // which way, m to it, m down from there
// The nearest way over an edge for one at `feet` pushed `away` (a unit direction): straight first, then turned aside.
// ray(from, direction, length, distance): 1 hit, 0 nothing, -1 can't ask.
template <class Ray> bool FindEdge(math::V3 feet, math::V2 away, Push p, Ray&& ray, Edge& e) {
    const math::V3 down{ 0.f, -1.f, 0.f };
    float hit = 0.f;
    if (p.metres <= 0.f || ray(math::V3{ feet.x, feet.y + 1.1f, feet.z }, down, 2.3f, hit) != 1) return false;   // on something that moves, or in the air
    const float floor = feet.y + 1.1f - hit;
    for (const float k : { 0.f, 0.5f, -0.5f, 1.f, -1.f }) {
        if (k != 0.f && p.turn <= 0.f) break;
        const float c = std::cos(k * p.turn), s = std::sin(k * p.turn);
        const math::V2 dir{ away.x * c - away.z * s, away.x * s + away.z * c };
        float ground = floor;
        const auto open = [&](float d) { return ray(math::V3{ feet.x + dir.x * d, ground + 1.1f, feet.z + dir.z * d }, down, 1.1f + kDrop, hit); };
        for (float d = 0.6f; d <= p.metres + 0.01f; d += 0.4f) {
            const int r = open(d);
            if (r < 0) return false;
            if (r == 1) {
                const float y = ground + 1.1f - hit;
                if (y > ground + 0.7f) break;                                       // a block in the way
                ground = y;
                continue;
            }
            if (open(d + 0.35f) != 0) continue;                                     // the joint between two tiles is no edge
            if (ray(math::V3{ feet.x, floor + 0.9f, feet.z }, math::V3{ dir.x, 0.f, dir.z }, d + 0.3f, hit) != 0) break;   // a fence or a wall
            e.dir = dir;
            e.at = d;
            e.drop = ray(math::V3{ feet.x + dir.x * (d + 0.35f), floor, feet.z + dir.z * (d + 0.35f) }, down, kDeep, hit) == 1 ? hit : kDeep;
            return true;
        }
    }
    return false;
}
// `s` seconds after it was thrown over an edge `at` m away: how far out it is, how high above where it stood, and
// whether it is gone. It is in the air until it is past the edge, so it never sinks through the path.
struct Fall { float along = 0.f, up = 0.f; bool gone = false; };
inline Fall FallAt(float s, float at, float drop) {
    constexpr float kOut = 7.5f, kOn = 2.5f, kG = 11.f;
    const float past = (at + 0.6f) / kOut, rise = std::max(2.4f, kG * past);
    Fall f;
    f.along = s < past ? kOut * s : kOut * past + kOn * (s - past);
    f.up = rise * s - kG * s * s;
    f.gone = f.up <= -drop || s > 2.f;
    return f;
}

// Is there a path from `a` to `b`, so that a wave along the ground gets there? One place of five may be missing.
template <class Ray> bool Joined(math::V3 a, math::V3 b, Ray&& ray) {
    int missing = 0;
    for (int i = 1; i <= 5; ++i) {
        const float k = float(i) / 6.f, y = a.y + (b.y - a.y) * k;
        float hit = 0.f;
        if (ray(math::V3{ a.x + (b.x - a.x) * k, y + 1.4f, a.z + (b.z - a.z) * k }, math::V3{ 0.f, -1.f, 0.f }, 3.2f, hit) != 1) ++missing;
    }
    return missing <= 1;
}

// v114: a hit throws him back about kBackBy m, and the paths are 3 m wide: how much of that there is floor for (0 .. 1).
constexpr float kBackBy = 3.2f;
constexpr int kRunDown = 4;                  // more damage from one that runs him down (it was 10, when they seldom did)
template <class Ray> float ThrowBack(math::V3 feet, math::V2 dir, Ray&& ray) {
    float hit = 0.f;
    const auto floor = [&](float d) { return ray(math::V3{ feet.x + dir.x * d, feet.y + 1.1f, feet.z + dir.z * d }, math::V3{ 0.f, -1.f, 0.f }, 1.1f + 1.6f, hit); };
    for (const float k : { 1.f, 0.7f, 0.4f, 0.2f }) {
        const int a = floor(kBackBy * k), b = floor(kBackBy * k + 0.35f);
        if (a < 0 || b < 0) return 1.f;
        if (a == 1 && b == 1) return k;
    }
    return 0.f;
}

// ---- the dash ----
inline bool GiveDash(math::Moves& m) {       // true: it was not ready
    const bool was = m.dashRest > 0.f || m.airUsed;
    m.dashRest = 0.f;
    m.airUsed = false;
    return was;
}
} // namespace scit::shooter::guard
