#pragma once
// v125: Blizzard for two (docs/COOP.md "Blizzard"; duo.inc has what it does in the game). Which of the two a creature fights, what the harder life
// of the creatures is, the rules as they travel and the messages the two games send each other. Pure (tested).
#include "shooter/shooter_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::shooter::duo {

using math::V3;

// ScTell::kind, from 32 on (below: gameplay/herd_math.hpp).
enum Told : uint32_t {
    kWound = 32,        // a creature was hit. pos: where; a: damage, what it has left, in the head, it flinches
    kDown = 33,         // ... and that was its last. pos: where it stood; a: which way x z, how far back, bits (1 its head, 2 over an edge), m to the edge, m down
    kPushed = 34,       // one that is the partner's was pushed. pos: from where; a: s, m
    kThrown = 35,       // something is thrown. pos: from where; a: speed x y z, Pack0, Pack1, Pack2
    kGone = 36,         // it is no more: parried, or shot apart. a: its number, whether the teller threw it
    kGround = 37,       // icicles, fire, a ring of snow. pos; a: radius, warning, life, kind + 10 x damage, growth
    kFired = 38,        // the partner shot. pos: the muzzle; a: direction x length, weapon, 1: it flies
    kWinds = 39,        // a creature winds up where it stands. a: pose::Act, pose::Heave, s, 1: from close by
    kMate = 40,         // how the partner is. a: health, armour, weapon, creatures they beat, % of their shots that hit
    kFoundGun = 41,     // the level's weapon. a: which
};

// ---- the leader's rules in the 16 bytes that are the creatures' in the platform game. The first says that they are Blizzard's ----
struct Rules { int level = 1, balance = 0; bool paths = true, tough = true, share = true; };
constexpr uint8_t kMark = 0xB1;
inline void Pack(const Rules& r, uint8_t out[16]) {
    std::fill_n(out, 16, uint8_t(0));
    out[0] = kMark;
    out[1] = uint8_t(std::clamp(r.level, 0, 3));
    out[2] = uint8_t(r.balance == 1);
    out[3] = uint8_t((r.paths ? 1 : 0) | (r.tough ? 2 : 0) | (r.share ? 4 : 0));
}
inline bool Unpack(const uint8_t in[16], Rules& r) {
    if (in[0] != kMark) return false;
    r = { std::min<int>(in[1], 3), in[2] ? 1 : 0, (in[3] & 1) != 0, (in[3] & 2) != 0, (in[3] & 4) != 0 };
    return true;
}
// How long the friend stands beside him, in tenths of a second.
constexpr uint8_t kThawTenths[3] = { 10, 20, 30 };

// ---- whom it fights ----
// The nearer of the two. About as near to both: every second one is the leader's, so both games say the same. mine, theirs: m.
constexpr float kAsNear = 2.f;
inline float Far(V3 a, V3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)) + 1.5f * std::fabs(a.y - b.y); }
inline bool Theirs(float mine, float theirs, uint32_t index, bool leader) {
    if (std::fabs(mine - theirs) > kAsNear) return theirs < mine;
    return (index % 2 == 0) != leader;
}

// ---- how hard it is ----
// A creature's health for two, in %. Two shoot twice as much, and each is attacked by half of them. Measured (scit_fight_lab two): with these a
// fight lasts 74 to 83 % as long as alone and each of the two is hurt 73 to 89 % as much; with 100 % it would be 25 to 44 %, with 200 % as much as alone.
constexpr int kToughFor[4] = { 150, 160, 160, 160 };
inline int Health(int alone, int level, bool tough) { return tough ? std::max(1, (alone * kToughFor[std::clamp(level, 0, 3)] + 50) / 100) : alone; }
// What he has after he was thawed, and s in which nothing hurts him.
constexpr int kThawed[4] = { 75, 60, 50, 40 };
constexpr double kThawSafe = 2.0;

// Both games count what a creature loses. `left`: what it has where it was hit; mine: here, after this hit. They only differ while both hit it at once,
// and then what was hit here is still on its way. Quiet for a while: theirs counts.
constexpr double kSettled = 1.0;
inline int Left(int mine, int left, double sinceMine) { return sinceMine > kSettled ? left : mine; }

// ---- something thrown, in six numbers ----
struct Throw { int kind = 0, damage = 0; bool roll = false, quill = false, back = false; float grav = 0.f, radius = 0.2f, burst = 0.f; uint32_t id = 0; };
inline float Pack0(const Throw& t) { return float((t.kind & 15) | (t.roll ? 16 : 0) | (t.quill ? 32 : 0) | (t.back ? 64 : 0) | std::clamp(t.damage, 0, 1023) << 7); }
inline float Pack1(const Throw& t) { return float(int(std::lround(std::clamp(t.grav, 0.f, 25.f) * 40.f)) + 1024 * int(std::lround(std::clamp(t.radius, 0.f, 2.f) * 200.f))); }
inline float Pack2(const Throw& t) { return float(int(t.id & 0xFFFFu) + 65536 * int(std::lround(std::clamp(t.burst, 0.f, 6.f) * 10.f))); }
inline Throw Unthrow(const float a[3]) {
    const auto whole = [](float x) { return std::isfinite(x) && x > 0.f && x < 16777216.f ? int(x) : 0; };
    const int p = whole(a[0]), q = whole(a[1]), r = whole(a[2]);
    return { p & 15, p >> 7 & 1023, (p & 16) != 0, (p & 32) != 0, (p & 64) != 0, float(q % 1024) / 40.f, std::clamp(float(q / 1024) / 200.f, 0.05f, 2.f), std::min(float(r / 65536) / 10.f, 6.f), uint32_t(r & 0xFFFF) };
}

} // namespace scit::shooter::duo
