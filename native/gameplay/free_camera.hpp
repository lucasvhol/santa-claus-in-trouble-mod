#pragma once
// The free camera of the third-person view (option "Camera: Free"): the mouse or the right stick turns the view all round Santa, up and down
// too, with every kind of controls. The game's own camera already goes round him by a yaw and a pitch and stops at walls: camera_control.cpp
// hands it these angles. Here is only the arithmetic (unit-tested). Degrees; + pitch looks down; turning right raises the yaw.
#include <algorithm>
#include <cmath>

namespace scit::gameplay::freecam {

inline float Wrap(float a) { a = std::fmod(a, 360.f); return a > 180.f ? a - 360.f : a < -180.f ? a + 360.f : a; }

// How far the view goes up (negative) and down from the game's own angle. The camera stands 3 m up and 7 m back, times the two settings; it
// sinks to just above his feet and rises to nearly overhead. Further up it stays where it is and only tilts, to look at the way above him.
constexpr float kLowest = 2.f, kHighest = 80.f, kTilt = 32.f;
struct Reach { float sink, up, down; };          // sink: as far as the camera itself goes down
inline Reach ReachOf(float distance, float height) {
    const float stands = std::atan2(3.f * height, 7.f * distance) * 57.29578f;
    const float sink = std::min(0.f, kLowest - stands);
    return { sink, sink - kTilt, std::max(0.f, kHighest - stands) };
}
struct Pitch { float round, tilt; };             // round him; then on the spot (0 or less)
inline Pitch Split(float look, const Reach& r) { const float round = std::max(look, r.sink); return { round, look - round }; }

// With tank controls the camera turns with Santa, as in the original game; this is how far it is turned away from behind him. It stays there
// while he stands, and comes back when he runs on: he steers by where he faces.
struct Orbit {
    float off = 0.f, idle = 10.f;                // idle: seconds without a hand on it
    void Step(float turn, bool behind, float run, float follow, float dt) {
        if (turn != 0.f) { off = Wrap(off + turn); idle = 0.f; return; }
        idle += dt;
        const float away = std::fabs(off);
        const float rate = behind ? 900.f : idle > 0.6f && run > 0.3f ? 90.f * std::max(1.f, follow) * run * std::min(1.f, 0.15f + away / 30.f) : 0.f;
        off = away <= rate * dt ? 0.f : off - std::copysign(rate * dt, off);
    }
};

// The point looked at, turned up around the eye by -tilt degrees.
inline void TiltUp(const float eye[3], const float at[3], float tilt, float to[3]) {
    const float x = at[0] - eye[0], y = at[1] - eye[1], z = at[2] - eye[2], flat = std::sqrt(x * x + z * z), away = std::sqrt(flat * flat + y * y);
    if (flat < 0.01f) { for (int i = 0; i < 3; ++i) to[i] = at[i]; return; }
    const float a = std::min(std::atan2(y, flat) - tilt * 0.017453292f, 1.4f), k = std::cos(a) * away / flat;
    to[0] = eye[0] + x * k; to[1] = eye[1] + std::sin(a) * away; to[2] = eye[2] + z * k;
}

} // namespace scit::gameplay::freecam
