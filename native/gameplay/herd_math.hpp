#pragma once
// v123: the creatures of a level when two play (herd.cpp; crates/coop/src/herd.rs carries it): what one is doing in the few bits the other game
// needs, how the leader's rules for them travel, and how far two games of one level are apart on a creature's path. No game code.
#include "core/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::gameplay::herd {

// ScBeast::what: one that is after its player.
enum What : uint32_t {
    kHarmless = 1,      // its touch costs nothing now
    kSign = 2,          // a mark stands over it: it is about to do something
    kGold = 4,          // and it is gold: only the last moment stops it
    kNow = 8,           // which is this one: a swing turns it away
    kStrikes = 16,      // its strike or charge goes on
    kRuns = 32, kRushes = 64,
    kAir = 128,         // in a leap
    kOpen = 256,        // parried: the next hit counts twice
    kSlides = 512,      // a penguin on its belly
    kFlies = 1024,      // a raven's dive
    kWindsUp = 2048,    // v126: with kStrikes: only the sign so far, the blow has not come
    kPuppet = 1u << 31, // never sent: it is one of the partner's
};
// v126: may one that is after the partner be touched here for nothing? It only runs past or gets ready: no sign of it was meant for this player,
// and its own player's touch rules say the same. `shooter`: Blizzard, where the time of the sign is free as well.
constexpr bool OnlyPasses(uint32_t what, bool shooter) {
    if (what & kFlies) return false;                       // a raven says itself when its dive counts
    if (what & kRuns) return false;
    return !(what & kStrikes) || (shooter && (what & kWindsUp));
}
// ScTell::kind.
enum Told : uint32_t {
    kHit = 1,           // a: how many it counts, whether it stuns
    kParried = 2,
    kDizzy = 3,         // a: s
    kZone = 4,          // a: kind, radius, warning, life, growth, core
    kRoll = 5,          // a: direction x z, how far, how long it lies there first
    kMark = 6,          // a: s, gold, how high
    kBall = 7,          // a: where to, speed, its number
    kBallBack = 8,      // a: its number, whether the teller's game threw it
};
constexpr float kRateOne = 32.f;   // ScBeast::rate of an animation at its own pace

// ---- the leader's rules in 16 bytes. All of them 0: the creatures as the game made them ----
inline void Pack(const core::CreatureSet& s, bool attacks, uint8_t out[16]) {
    std::fill_n(out, 16, uint8_t(0));
    out[0] = uint8_t((s.fights ? 1 : 0) | (s.fierce ? 2 : 0) | (attacks ? 4 : 0));
    out[1] = uint8_t(std::clamp(s.reach, 0, 3));
    out[2] = uint8_t(std::clamp(s.sight, 0, 9));
    out[3] = uint8_t(std::clamp(s.attackers, 0, 99));
    out[4] = uint8_t(std::clamp(s.tough, 0, 9));
    out[5] = uint8_t(std::clamp(s.knock, 0, 9));
    out[6] = uint8_t(std::clamp(s.quick, 0, 9));
    out[7] = uint8_t(std::clamp(s.damage, 1, 99));
    out[8] = uint8_t(std::clamp(s.rush, 0, 3));
    out[9] = uint8_t(std::lround(std::clamp(s.speed, 1.f, 1.75f) * 100.f) - 100);
}
inline core::CreatureSet Unpack(const uint8_t in[16], bool& attacks) {
    core::CreatureSet s;
    s.fights = in[0] & 1;
    s.fierce = (in[0] & 2) != 0;
    attacks = s.fights && (in[0] & 4) != 0;
    s.reach = std::min<int>(in[1], 3);
    s.sight = std::min<int>(in[2], 2);
    s.attackers = std::min<int>(in[3], 9);
    s.tough = std::min<int>(in[4], 2);
    s.knock = std::min<int>(in[5], 2);
    s.quick = std::min<int>(in[6], 2);
    s.damage = std::clamp<int>(in[7], 1, 9);
    s.rush = std::min<int>(in[8], 3);
    s.speed = 1.f + float(std::min<int>(in[9], 75)) / 100.f;
    if (!in[0] && !in[3]) s.attackers = 1;
    return s;
}

// ---- on its path ----
struct Path { float pos[3]{}, from[3]{}, to[3]{}; float speed = 0.f, yaw = 0.f; };
constexpr float kElsewhere = 99.f;
inline float Apart(const float a[3], const float b[3]) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
inline bool One(const float a[3], const float b[3]) { return Apart(a, b) < 0.02f; }
// How many s mine is behind theirs (less than 0: ahead); kElsewhere: not on the same stretch of its way, nor on the next or the last one.
inline float Behind(const Path& mine, const Path& theirs) {
    const float v = std::max(std::fabs(mine.speed), std::fabs(theirs.speed));
    if (v < 0.05f) return Apart(mine.pos, theirs.pos) < 0.1f ? 0.f : kElsewhere;
    float best = kElsewhere;
    const auto take = [&](float s) { if (std::fabs(s) < std::fabs(best)) best = s; };
    if (One(mine.from, theirs.from) && One(mine.to, theirs.to)) take((Apart(mine.pos, mine.to) - Apart(theirs.pos, theirs.to)) / v);
    if (One(mine.to, theirs.from)) take((Apart(mine.pos, mine.to) + Apart(theirs.from, theirs.pos)) / v);
    if (One(theirs.to, mine.from)) take(-(Apart(theirs.pos, theirs.to) + Apart(mine.from, mine.pos)) / v);
    return best;
}
// The speed at which mine comes to the end of this stretch together with theirs. 0: there is no time for that, or it would be seen.
inline float SpeedFor(const Path& mine, const Path& theirs) {
    const float v = std::fabs(theirs.speed);
    if (v < 0.05f || !One(mine.from, theirs.from) || !One(mine.to, theirs.to)) return 0.f;
    const float left = Apart(theirs.pos, theirs.to) / v, need = Apart(mine.pos, mine.to);
    if (left < 0.25f || need < 0.05f) return 0.f;
    const float k = need / left / v;
    return k > 0.55f && k < 1.7f ? k * v : 0.f;
}
constexpr float kInStep = 0.12f, kFarOff = 0.7f;   // s
enum class Fix { No, Speed, There };
// Far off: put there. A little off, twice the same way (one late message is no reason): by its speed, on a stretch long enough; if
// that hasn't helped in a few seconds, put there after all.
struct Keeper {
    float last = 0.f;
    int tries = 0;
    Fix Do(float behind, bool bySpeed) {
        const float before = last;
        last = behind;
        if (std::fabs(behind) < kInStep) { last = 0.f; tries = 0; return Fix::No; }
        if (std::fabs(behind) >= kFarOff) { last = 0.f; tries = 0; return Fix::There; }
        if (before * behind <= 0.f) return Fix::No;
        if (++tries > 8) { last = 0.f; tries = 0; return Fix::There; }
        return bySpeed ? Fix::Speed : Fix::No;
    }
};
// It came from another PC: only what a creature's way can be.
inline bool Sane(const Path& p) {
    for (int i = 0; i < 3; ++i)
        for (float x : { p.pos[i], p.from[i], p.to[i] }) if (!std::isfinite(x) || std::fabs(x) > 1e5f) return false;
    return std::isfinite(p.speed) && std::fabs(p.speed) < 40.f && std::isfinite(p.yaw) && std::fabs(p.yaw) < 1000.f;
}
// Which way it looks (the game's degrees: 180 - atan2(dx, dz)).
inline void Ahead(float yaw, float& x, float& z) {
    const float a = (180.f - yaw) * 0.01745329252f;
    x = std::sin(a);
    z = std::cos(a);
}

} // namespace scit::gameplay::herd
