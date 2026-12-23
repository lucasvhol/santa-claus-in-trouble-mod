#pragma once
// v120 "the raven's measure" in the platform game (Blizzard has its own: shooter/guard.hpp). A creature shows what it is about to
// do, long enough to answer it; never two things at once; nothing while he rides a moving platform or has just stepped off it.
// Until v120 only the old Adventure mode had such times, and the choices of the Play screen never use that mode. Tested without the game.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::gameplay::measure {

constexpr float kLook = 1.3f;       // s it has him before its first attack of its own on the ground
constexpr float kBetween = 4.5f;    // s between two such attacks, whoever makes them
constexpr float kAfterStrike = 1.5f;// s after a strike or a charge began in which no such attack does
constexpr float kRest = 1.1f;       // s the one that made it stands there afterwards: his turn
constexpr float kRide = 1.2f;       // s of solid ground after a moving platform before they are at him again
constexpr float kBreath = 2.8f;     // s after a hit that cost him a bell: it rests first (1.1 to 1.5 s), then steps back
constexpr float kClear = 2.4f;      // m out of reach that they leave free where he comes off it
constexpr float kStepOff = 4.f;     // m further from their path than usual, so that they can
constexpr float kLeast = 1.f;       // s from the first sign of a charge until it is there, also from near
constexpr float kLastSign = 0.5f;   // s before it is there: the sign to jump or swing
constexpr float kWindup = 0.65f, kFollow = 0.52f;   // a strike, and the next one of a row (on the creature's own clock)
// v121
constexpr float kCrouch = 0.65f;    // before a leap (on its own clock); with the flight a second or more
constexpr float kBeside = 0.35f;    // m out of touch at which it lands
constexpr float kOwnRest = 1.f;     // s after a yeti's own snowball in which none of them throws the next: the others' turn
constexpr float kOwnBall = 7.5f;    // m/s, the game's snowball
constexpr float kStandNear = 2.6f, kStandFar = 7.f;   // m from which a troll that keeps its place slams the ground
constexpr float kStandBody = 1.3f;  // m round its middle that say nothing about walls and floor: some stand right in a fence

constexpr float kSlamWarn = 0.85f, kSlamSpeed = 5.f, kSlamReach = 8.f;   // a troll's ring of snow (was 0.42 s, 6 m/s, 10 m)
constexpr float kLandWarn = 0.3f, kLandReach = 3.5f;                     // the small one of a landing (was none, 4 m)
constexpr float kRollWarn = 0.6f;                                        // the snowball lies there before it rolls (was none)
constexpr float kThrowWarn = 0.75f, kThrowGap = 0.28f, kThrowSpeed = 11.f;   // three in a row (was 0.45 s, 0.10 s, 15 m/s)
constexpr float kDiveLeast = 1.7f, kDiveAim = 0.28f;                     // a dive is there at half its time and stops aiming at this part of it
constexpr float kSpineLife = 3.5f;
constexpr int kSpines = 4;

// v121: a ring of snow is a wave on the ground, looked at in 24 parts. The part that has met a wall or a gap is over for good (it came
// out again on the far side), and it hits him only where its own part still runs.
constexpr int kParts = 24;
constexpr float kGap = 0.7f;        // m without ground that end it
struct RingPart {
    float ground = 0.f, looked = 0.f;   // m from the middle: the last ground, and how far it has been looked at
    bool over = false;
    bool Step(bool there, bool wall, float r) {
        if (wall || (!there && r - ground > kGap)) over = true;
        if (there && !over) ground = r;
        looked = std::max(looked, r);
        return !over;
    }
};
inline int PartAt(float dx, float dz) { return int(std::lround(std::atan2(dz, dx) * float(kParts) / 6.2831853f) + kParts) % kParts; }

// v121: m over its feet at which a creature's mark stands. `own`: its number in elements.txt, `kind`: brain::KindOf.
constexpr float MarkHigh(uint32_t own, uint32_t kind) {
    if (own == 472 || (own >= 764 && own <= 766)) return 2.9f;   // the giants that are not trolls
    switch (kind) {
    case 367: return 4.4f;                                       // the big troll
    case 13: case 14: case 15: case 400: return 2.6f;            // bears
    case 16: case 17: case 18: case 19: return 2.4f;             // yetis
    case 3: case 4: case 6: case 7: case 8: case 368: return 2.2f;
    case 399: return 2.1f;
    case 11: case 12: return 1.7f;
    case 20: return 1.6f;
    case 1: return 1.3f;
    default: return 1.9f;
    }
}

struct Turns {
    float between = 0.f, busy = 0.f, ride = 0.f, own = 0.f, peace = 0.f;
    void Step(float dt, bool riding, bool grounded) {
        between = std::max(0.f, between - dt);
        busy = std::max(0.f, busy - dt);
        own = std::max(0.f, own - dt);
        peace = std::max(0.f, peace - dt);
        if (riding) ride = kRide; else if (grounded) ride = std::max(0.f, ride - dt);   // in the air it waits: he has not landed yet
    }
    void Special(float over) { between = std::max(kBetween, over + kAfterStrike); busy = over; }   // over: s until it has reached him
    void Hurt() { ride = peace = kBreath; }        // a hit cost him a bell: they step back as well, or the one that stands in him takes the next as soon as it can
    // v121: peace: s in which the mere touch of one that is not at an attack costs nothing (it may still stand in him).
    void Strike() { between = std::max(between, kAfterStrike); }
    // v121: what a yeti throws by the game's own clock. On a moving platform too: there the level is as it was made.
    void Own(float over) { busy = std::max(busy, over); own = busy + kOwnRest; }
    bool MayThrow() const { return busy <= 0.f && own <= 0.f; }
    bool MayStrike() const { return busy <= 0.f && ride <= 0.f; }
    bool MaySpecial() const { return between <= 0.f && MayStrike(); }
};

} // namespace scit::gameplay::measure
