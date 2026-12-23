#pragma once
// v120 "the raven's measure" in the platform game (Blizzard has its own: shooter/guard.hpp). A creature shows what it is about to
// do, long enough to answer it; never two things at once; nothing while he rides a moving platform or has just stepped off it.
// Until v120 only the old Adventure mode had such times, and the choices of the Play screen never use that mode. Tested without the game.
#include <algorithm>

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

constexpr float kSlamWarn = 0.85f, kSlamSpeed = 5.f, kSlamReach = 8.f;   // a troll's ring of snow (was 0.42 s, 6 m/s, 10 m)
constexpr float kLandWarn = 0.3f, kLandReach = 3.5f;                     // the small one of a landing (was none, 4 m)
constexpr float kRollWarn = 0.6f;                                        // the snowball lies there before it rolls (was none)
constexpr float kThrowWarn = 0.75f, kThrowGap = 0.28f, kThrowSpeed = 11.f;   // three in a row (was 0.45 s, 0.10 s, 15 m/s)
constexpr float kDiveLeast = 1.7f, kDiveAim = 0.28f;                     // a dive is there at half its time and stops aiming at this part of it
constexpr float kSpineLife = 3.5f;
constexpr int kSpines = 4;

struct Turns {
    float between = 0.f, busy = 0.f, ride = 0.f;
    void Step(float dt, bool riding, bool grounded) {
        between = std::max(0.f, between - dt);
        busy = std::max(0.f, busy - dt);
        if (riding) ride = kRide; else if (grounded) ride = std::max(0.f, ride - dt);   // in the air it waits: he has not landed yet
    }
    void Special(float over) { between = std::max(kBetween, over + kAfterStrike); busy = over; }   // over: s until it has reached him
    void Hurt() { ride = kBreath; }        // a hit cost him a bell: they step back as well, or the one that stands in him takes the next as soon as it can
    void Strike() { between = std::max(between, kAfterStrike); }
    bool MayStrike() const { return busy <= 0.f && ride <= 0.f; }
    bool MaySpecial() const { return between <= 0.f && MayStrike(); }
};

} // namespace scit::gameplay::measure
