#pragma once
// Door 25: Santa comes home. The house and the square lie dark until he is near; then its lights go on one after another, and rockets go up
// behind the roof. Pure, for the tests: the scenery draws what comes out (rendering/backdrop.cpp).
#include "rendering/backdrop_plan.hpp"

namespace scit::rendering::backdrop::plan {
constexpr float kPartyNear = 23.f;       // m from the house's middle
constexpr float kPartyDark = 26.f;       // the lights this near to the house wait for him
constexpr double kPartyLights = 2.6;     // s until the last one is on
constexpr double kFirstRocket = 1.6, kRise = 0.95, kBurst = 2.3;

struct Rocket { double start; float x, z, high; int colour; };
// The k-th rocket: two every second at first, later one every other second.
inline Rocket RocketAt(int k) {
    const auto h = [k](int i) { return Hash(float(k) * 1.37f + 0.5f, float(k * 7 % 31) + 0.25f, 40 + i); };
    const double start = kFirstRocket + (k < 30 ? 0.45 * k : 13.5 + 1.5 * (k - 30));
    return { start + 0.25 * double(h(0)), (h(1) - 0.5f) * 44.f, 6.f + 20.f * h(2), 17.f + 13.f * h(3), k % 5 };
}
inline int RocketsUntil(double t) { int n = 0; while (n < 4000 && RocketAt(n).start <= t) ++n; return n; }

// How bright a light near the house is, t s after he came (t < 0: not yet).
inline float LitAt(double t, float distance) {
    if (t < 0) return 0.f;
    const double on = kPartyLights * std::clamp(double(distance) / double(kPartyDark), 0.0, 1.0);
    return float(std::clamp((t - on) / 0.35, 0.0, 1.0));
}
inline void Fireworks(double t, const V3& house, std::vector<Glow>& out) {
    static constexpr float rgb[5][3] = { { 1.f, .12f, .08f }, { 1.f, .62f, .10f }, { .12f, 1.f, .22f }, { .16f, .42f, 1.f }, { 1.f, .25f, .75f } }, white[3] = { 1.f, .95f, .88f };
    const auto put = [&](float x, float y, float z, float size, const float c[3], float light, int times = 1) {
        if (light <= 0.02f) return;
        const float half[3] = { c[0], c[1], c[2] };
        out.push_back({ x, y, z, size, (Shade(half, std::min(1.f, light)) & 0x00FFFFFFu) | uint32_t(std::clamp(light, 0.f, 1.f) * 255.f) << 24, times });
    };
    for (int k = 0, n = RocketsUntil(t); k < n; ++k) {
        const Rocket r = RocketAt(k);
        const float s = float(t - r.start), x = house.x + r.x, z = house.z + r.z, top = house.y + r.high;
        if (s > float(kRise + kBurst)) continue;
        if (s < float(kRise)) {   // on its way up, with a short tail
            for (int i = 0; i < 5; ++i) {
                const float f = std::max(0.f, s / float(kRise) - 0.03f * float(i)), y = house.y + 2.f + (r.high - 2.f) * (1.f - (1.f - f) * (1.f - f));
                put(x + 0.5f * std::sin(6.f * f + float(k)), y, z, 1.1f - 0.16f * float(i), rgb[1], 1.f - 0.18f * float(i), 3);
            }
            continue;
        }
        const float b = (s - float(kRise)) / float(kBurst), fade = 1.f - b * b * b;   // the ball opens fast, hangs, and sinks
        const float full = 6.5f + 3.5f * Hash(float(k), 3.f, 7), reach = full * (1.f - std::pow(1.f - b, 3.f));
        const float* second = rgb[(r.colour + 1 + k % 3) % 5];
        if (b < 0.14f) put(x, top, z, 13.f * (1.f - b / 0.14f), white, 1.f);
        put(x, top - 2.f * b * b, z, full * 1.7f, rgb[r.colour], 0.30f * (1.f - b));   // the sky around it takes its colour
        const auto ball = [&](int count, float part, const float col[3], float size) {
            for (int i = 0; i < count; ++i) {
                const float up = 1.f - 2.f * (float(i) + 0.5f) / float(count), flat = std::sqrt(1.f - up * up), a = 2.39996f * float(i) + float(k);
                const float twinkle = b > 0.6f && ((i + int(s * 14.f)) & 1) ? 0.4f : 1.f;
                const auto at = [&](float away, float light, float sz, const float colour[3], int times) {
                    put(x + away * flat * std::cos(a), top + away * up - 4.2f * b * b * (away / full), z + away * flat * std::sin(a), sz, colour, light, times);
                };
                at(reach * part, fade * twinkle, size * (1.f - 0.4f * b), col, 4);
                at(reach * part * (0.94f - 0.10f * (1.f - b)), 0.5f * fade * twinkle, size * 0.75f * (1.f - 0.4f * b), col, 2);   // its tail
                if (b < 0.45f) at(reach * part, 1.f - b / 0.45f, size * 0.42f, white, 2);
            }
        };
        ball(54, 1.f, rgb[r.colour], 1.25f);
        ball(18, 0.5f, second, 1.05f);
    }
}
} // namespace scit::rendering::backdrop::plan
