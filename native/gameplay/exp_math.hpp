#pragma once
// Pure helpers of the experimental moves (unit-tested; no game access).
#include <algorithm>
#include <cmath>

namespace scit::gameplay::exp {

constexpr float kHopWindow = 0.12f;      // s on the ground that still counts as a hop
constexpr float kHopGain = 1.08f;        // build speed: per hop
constexpr float kHopBuildCap = 1.6f;     // build speed: x the run speed
constexpr float kHopKeepCap = 2.2f;      // never more than the dash speed

// Speed carried into the air by a hop. mode 1 keeps the landing speed, 2 builds on it.
inline float NextHopSpeed(int mode, float landed, float run) {
    if (landed <= 0.f || run <= 0.f) return 0.f;
    const float kept = std::min(landed, kHopKeepCap * run);
    if (mode != 2) return kept;
    const float built = std::min(std::max(landed, run) * kHopGain, kHopBuildCap * run);
    return std::max(built, kept);
}

// Direction away from a wall Santa ran into: against the attempted displacement, or against his facing when
// he was barely moving. Returns false if neither gives a direction.
inline bool WallAway(float dx, float dz, float fx, float fz, float& nx, float& nz) {
    float len = std::sqrt(dx * dx + dz * dz);
    if (len > 1e-4f) { nx = -dx / len; nz = -dz / len; return true; }
    len = std::sqrt(fx * fx + fz * fz);
    if (len > 1e-4f) { nx = -fx / len; nz = -fz / len; return true; }
    return false;
}

// Santa's yaw (degrees) that faces along (x, z): forward = (sin yaw, cos yaw).
inline float YawFacing(float x, float z) { return std::atan2(x, z) * 57.29578f; }

// Low gravity: the vertical velocity to add this step to make gravity k times the game's.
inline float LowGravityLift(int mode, float gravity, float dt) {
    const float k = mode == 1 ? 0.6f : mode == 2 ? 0.8f : 1.f;
    return (1.f - k) * gravity * dt;
}

// Ledge grab: 0 out of reach, 1 low enough to vault straight over, 2 hang and climb. `height` = ledge top
// above Santa's feet.
inline int LedgeKind(float height) {
    if (height < 0.9f || height > 2.1f) return 0;
    return height < 1.4f ? 1 : 2;
}

// v19.1 ledges. He hangs with his feet this far below the edge, this far from the wall.
constexpr float kHangBelow = 1.55f, kHangGap = 0.42f;
constexpr float kHangMin = 0.2f;         // s he hangs before a push toward the wall climbs
constexpr float kShimmySpeed = 1.2f;     // m/s along the edge
constexpr float kPushTime = 0.25f;       // s against a block before he climbs it
constexpr float kCatchDrop = 2.5f;       // m: a drop deeper than this is caught when he walks off slowly
constexpr float kCatchTime = 0.4f;

// When hanging ends in a climb. Both of the game's control schemes report every update, the idle one always "nothing
// pushed", so letting go only counts after three reports in a row without a push.
struct HangRule {
    int quiet = 0;
    bool released = false, caught = false;   // caught: turned around at an edge, so the stick must come back to rest first
    void Start(bool turned) { quiet = 0; released = false; caught = turned; }
    bool Climb(bool toward, bool resting, float hung) {
        quiet = (caught ? resting : !toward) ? quiet + 1 : 0;
        if (quiet >= 3) released = true;
        return toward && released && hung >= kHangMin;
    }
};
// Along the edge: 1 to his right, -1 to his left, 0 stays. toward / side: the stick seen from the wall.
inline int ShimmyWay(float toward, float side) {
    return std::fabs(side) < 0.4f || std::fabs(side) <= std::fabs(toward) ? 0 : side > 0.f ? 1 : -1;
}
// Does the edge go on (its top and the wall's direction, before and after)?
inline bool EdgeGoesOn(float top, float toX, float toZ, float nextTop, float nextX, float nextZ) {
    return std::fabs(nextTop - top) < 0.12f && toX * nextX + toZ * nextZ > 0.9f;
}
// A block low enough to climb from the ground.
inline bool LowBlock(float height) { return height >= 0.5f && height <= 1.4f; }
// Pushing against something: true once after kPushTime, then again every kPushTime / 2.
struct Push {
    float t = 0.f;
    bool Step(bool pushing, float dt) {
        t = pushing ? t + dt : 0.f;
        if (t < kPushTime) return false;
        t = kPushTime * 0.5f;
        return true;
    }
};
// Walking off an edge slowly catches it. `wanted`: the speed the stick asks for, `speed`: how fast he goes.
inline bool CatchSpeed(float wanted, float speed, float run) { return wanted < 0.5f * run && speed < 0.5f * run; }

// Belly slide: acceleration along the slide direction (dx, dz, unit) on ground with normal (nx, ny, nz), or 0 on
// ground flatter than 12 degrees or when sliding across / up the slope.
inline float SlopeAccel(float nx, float ny, float nz, float dx, float dz, float gravity) {
    const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len < 1e-5f) return 0.f;
    const float hx = nx / len, hz = nz / len;
    const float sinT = std::sqrt(hx * hx + hz * hz);
    if (sinT < 0.2079f) return 0.f;               // sin 12 degrees
    const float along = (hx * dx + hz * dz) / sinT;   // 1 = straight downhill
    return along > 0.3f ? gravity * sinT * along : 0.f;
}

// Wall run: moving (mx, mz) along a wall with horizontal normal (nx, nz) rather than into or away from it
// (within 35 degrees of the wall).
inline bool WallRunOk(float mx, float mz, float nx, float nz) {
    const float m = std::sqrt(mx * mx + mz * mz), n = std::sqrt(nx * nx + nz * nz);
    if (m < 1e-4f || n < 1e-4f) return false;
    return std::fabs((mx * nx + mz * nz) / (m * n)) < 0.5736f;   // sin 35 degrees
}

// v120: sliding down a wall. The contact comes and goes from step to step: he is on it once it has held for kWallIn s, and off it
// kWallOut s after the last touch, so his pose never changes back and forth.
constexpr float kWallIn = 0.05f, kWallOut = 0.12f;
struct WallHold {
    float on = 0.f, off = 1.f;
    bool held = false;
    bool Step(bool touches, float dt) {
        if (touches) { on += dt; off = 0.f; } else { off += dt; if (off > kWallOut) on = 0.f; }
        held = held ? off <= kWallOut : on >= kWallIn;
        return held;
    }
    void Let() { *this = {}; }
};
// He turns to `to` at `rate` degrees a second, the short way (a kick off a wall turned him round from one picture to the next).
constexpr float kFaceTurn = 1500.f, kFaceKick = 0.45f;   // s after a kick that the stick doesn't turn him back to the wall
inline float FaceStep(float yaw, float to, float dt, float rate = kFaceTurn) {
    float d = std::fmod(to - yaw, 360.f);
    d = d > 180.f ? d - 360.f : d < -180.f ? d + 360.f : d;
    const float s = rate * dt;
    return yaw + (d > s ? s : d < -s ? -s : d);
}
// One run along a wall: the same wall again only after the ground, a kick or another wall (else: run, fall, run, fall ...).
inline bool SameWall(float ax, float az, float bx, float bz) { return ax * bx + az * bz > 0.8f; }

} // namespace scit::gameplay::exp
