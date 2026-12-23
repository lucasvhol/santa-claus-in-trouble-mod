#pragma once
// v122: how the moving pieces of a level (platforms, pushers, hammers, flaps) stand, in the few numbers the game keeps for each, and how far
// one game is behind the other. Everything the game moves goes by "state + time", so two games in the same state stay in step on their own.
// No game code (docs/ENGINE_NOTES.md "Moving pieces").
#include <cmath>
#include <cstdint>

namespace scit::gameplay::moving {

enum class Kind {
    None,
    Swing,      // platforms to and fro by themselves: place on their line, speed (it eases), direction (0 out, 1 back)
    Contact,    // platforms that go while somebody is on them: place, speed, and how long somebody still counts as on it
    Shuttle,    // lifts, ravens and icicles: place, a steady speed, direction
    Turner,     // turn or hang by a timer
    Flipper,    // flaps: a timer in each of four phases
    Pusher,     // pushers and buffers: a timer in two phases, how far out, speed
    Clock,      // the level's own clock (what turns steadily)
};
struct Track {
    Kind kind = Kind::None;
    float length = 0.f;             // of the line, m
    float speed = 0.f;              // m/s
    float even = 0.f, odd = 0.f;    // s: how long the phases 0, 2 and 1, 3 last
};
struct State { float a = 0.f, v = 0.f, b = 0.f; uint32_t phase = 0; };   // a: the place or the timer; b: Contact's time left, Pusher's way out

constexpr float kInStep = 0.15f;    // s: as near as the way between two PCs allows
constexpr float kFarOff = 0.6f;     // s: put right at once; what lies between only when it was so twice (one late message is no reason)

inline float Wrap(float d, float round) {      // the short way round a circle this long
    if (!(round > 0.f)) return d;
    d = std::fmod(d, round);
    return d > round * 0.5f ? d - round : d < -round * 0.5f ? d + round : d;
}
// Where in its round it is, in m or s.
inline float Along(const Track& k, const State& s) {
    switch (k.kind) {
    case Kind::Swing:
    case Kind::Shuttle: return s.phase & 1 ? 2.f * k.length - s.a : s.a;
    case Kind::Flipper: return s.a + (s.phase > 0 ? k.even : 0.f) + (s.phase > 1 ? k.odd : 0.f) + (s.phase > 2 ? k.even : 0.f);
    case Kind::Pusher: return s.a + (s.phase & 1 ? k.even : 0.f);
    default: return s.a;
    }
}
inline float Round(const Track& k) {
    switch (k.kind) {
    case Kind::Swing:
    case Kind::Shuttle: return 2.f * k.length;
    case Kind::Flipper: return 2.f * (k.even + k.odd);
    case Kind::Pusher: return 2.f * k.even;
    default: return 0.f;
    }
}
// How many seconds mine is behind theirs (less than 0: ahead).
inline float Behind(const Track& k, const State& mine, const State& theirs) {
    const float d = Wrap(Along(k, theirs) - Along(k, mine), Round(k));
    if (k.kind == Kind::Turner || k.kind == Kind::Flipper || k.kind == Kind::Pusher || k.kind == Kind::Clock) return d;
    return k.speed > 0.05f ? d / k.speed : 0.f;
}
// It came from another PC: only what such a piece can be.
inline bool Sane(const Track& k, const State& s) {
    if (!std::isfinite(s.a) || !std::isfinite(s.v) || !std::isfinite(s.b) || s.phase > 3) return false;
    switch (k.kind) {
    case Kind::Swing:
    case Kind::Contact:
    case Kind::Shuttle: return s.phase < 2 && s.a > -1.f && s.a < k.length + 1.f && std::fabs(s.v) <= k.speed * 1.5f + 0.5f && std::fabs(s.b) < 1e6f;
    case Kind::Flipper: return s.a >= 0.f && s.a <= std::fmax(k.even, k.odd) + 1.f;
    case Kind::Pusher: return s.phase < 2 && s.a >= 0.f && s.a <= k.even + 1.f && std::fabs(s.v) < 200.f && std::fabs(s.b) < 50.f;
    case Kind::Turner:
    case Kind::Clock: return s.a >= 0.f && s.a < 1e6f;
    default: return false;
    }
}
// Whether to put mine right now: far off at once, a little off when it was so the time before too.
struct Judge {
    float last = 0.f;
    bool Due(float behind) {
        const float before = last;
        last = 0.f;
        if (std::fabs(behind) < kInStep) return false;
        if (std::fabs(behind) >= kFarOff || before * behind > 0.f) return true;
        last = behind;
        return false;
    }
};

} // namespace scit::gameplay::moving
