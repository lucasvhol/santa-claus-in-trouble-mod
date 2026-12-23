#include "shooter/attack_art.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>

#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "shooter/original_art.hpp"

namespace scit::shooter::afx {
namespace {

struct Box { int x, y, w, h; };
constexpr Box kFlameAt{ 0, 0, 512, 512 }, kPuffAt{ 512, 0, 512, 512 };
constexpr Box kAt[int(Pic::Count)] = {
    { 384, 0, 128, 128 }, { 1920, 512, 128, 128 }, { 0, 512, 128, 128 }, { 128, 512, 128, 128 }, { 0, 640, 128, 128 }, { 128, 640, 128, 128 },
    { 1792, 512, 128, 128 }, { 256, 512, 256, 256 }, { 1792, 768, 64, 64 }, { 1856, 768, 64, 64 }, { 1024, 0, 512, 512 }, { 1920, 640, 128, 128 },
    { 1536, 0, 512, 512 }, { 512, 512, 512, 512 }, { 1024, 512, 256, 256 }, { 1280, 512, 256, 256 }, { 1536, 512, 256, 256 }, { 1792, 640, 128, 128 },
    { 0, 768, 256, 256 }, { 256, 768, 256, 256 }, { 1024, 768, 256, 256 }, { 1280, 768, 256, 256 }, { 1536, 768, 256, 64 }, { 1920, 768, 64, 64 },
};
Rect UvOf(const Box& b, float in) {
    return { (float(b.x) + in) / kSheetW, (float(b.y) + in) / kSheetH, (float(b.x + b.w) - in) / kSheetW, (float(b.y + b.h) - in) / kSheetH };
}
Rect Small(const Box& sheet, int n) { return UvOf({ sheet.x + n % 8 * 64, sheet.y + n / 8 * 64, 64, 64 }, 1.f); }

float Sm(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }

struct Px { float c[4]; };                            // red, green, blue (times alpha), alpha: 0 .. 1
struct Picture {
    std::vector<uint8_t> p;
    uint32_t w = 0, h = 0;
    Px at(int x, int y) const {
        const uint8_t* q = &p[(size_t(std::clamp(y, 0, int(h) - 1)) * w + size_t(std::clamp(x, 0, int(w) - 1))) * 4];
        const float a = float(q[3]) / 255.f;
        return { { float(q[0]) / 255.f * a, float(q[1]) / 255.f * a, float(q[2]) / 255.f * a, a } };
    }
};
bool Read(const std::wstring& dir, const char* name, Picture& out) {
    std::string dds;
    return menu::PakReadFile(dir + L"\\data_textures_win32.pak", std::string("textures/") + name + ".dds", dds) &&
           overlay::skin::DecodeDds(dds, out.p, out.w, out.h) && out.w && out.h;
}
// A place of a picture between its pixels, held within the piece it belongs to. smooth: rounder than sharp.
Px Sample(const Picture& s, const float (&r)[4], float u, float v, bool smooth = false) {
    const float x = r[0] + (r[2] - r[0]) * u - .5f, y = r[1] + (r[3] - r[1]) * v - .5f;
    const int xi = int(std::floor(x)), yi = int(std::floor(y));
    const auto weights = [smooth](float t, float (&w)[4]) {
        if (smooth) {
            w[0] = (1 - t) * (1 - t) * (1 - t) / 6; w[1] = (3 * t * t * t - 6 * t * t + 4) / 6; w[3] = t * t * t / 6;
        } else {
            w[0] = ((2 - t) * t - 1) * t * .5f; w[1] = ((3 * t - 5) * t * t + 2) * .5f; w[3] = (t - 1) * t * t * .5f;
        }
        w[2] = 1 - w[0] - w[1] - w[3];
    };
    float wx[4], wy[4];
    weights(x - float(xi), wx); weights(y - float(yi), wy);
    Px o{};
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            const Px q = s.at(std::clamp(xi - 1 + i, int(r[0]), int(r[2]) - 1), std::clamp(yi - 1 + j, int(r[1]), int(r[3]) - 1));
            for (int k = 0; k < 4; ++k) o.c[k] += q.c[k] * wx[i] * wy[j];
        }
    for (float& f : o.c) f = std::clamp(f, 0.f, 1.f);
    return o;
}

// Uneven, as if brushed: about -2 .. 2, `cells` lumps across.
struct Rough {
    int n;
    std::vector<float> g;
    Rough(int cells, uint32_t seed) : n(cells), g(size_t(cells) * cells) {
        uint32_t s = seed * 2654435761u + 12345u;
        for (float& f : g) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; f = (float(s >> 8) / 16777216.f * 2.f - 1.f) * 2.2f; }
    }
    float at(float u, float v) const {
        const float x = u * float(n), y = v * float(n);
        const int xi = int(std::floor(x)), yi = int(std::floor(y));
        const float a = Sm(0, 1, x - float(xi)), b = Sm(0, 1, y - float(yi));
        const auto q = [&](int i, int j) { return g[size_t((j % n + n) % n) * n + size_t((i % n + n) % n)]; };
        return (q(xi, yi) * (1 - a) + q(xi + 1, yi) * a) * (1 - b) + (q(xi, yi + 1) * (1 - a) + q(xi + 1, yi + 1) * a) * b;
    }
};

using Sheet = std::vector<uint32_t>;
template <class F> void Fill(Sheet& s, const Box& b, F&& f) {   // f(u, v) -> Px
    for (int y = 0; y < b.h; ++y)
        for (int x = 0; x < b.w; ++x) {
            const Px q = f((float(x) + .5f) / float(b.w), (float(y) + .5f) / float(b.h));
            const auto b8 = [](float v) { return uint32_t(std::clamp(v, 0.f, 1.f) * 255.f + .5f); };
            s[size_t(b.y + y) * kSheetW + size_t(b.x + x)] = b8(q.c[3]) << 24 | b8(q.c[0]) << 16 | b8(q.c[1]) << 8 | b8(q.c[2]);
        }
}
Px Dye(float r, float g, float b, float a) { return { { r * a, g * a, b * a, a } }; }
Px Fade(Px p, float k) { for (float& f : p.c) f *= k; return p; }
void Blur(std::vector<float>& a, int n, int r) {      // three plain means: near enough a soft one
    std::vector<float> b(a.size());
    for (int pass = 0; pass < 6; ++pass) {
        const bool across = pass % 2 == 0;
        for (int j = 0; j < n; ++j) {
            const auto at = [&](std::vector<float>& v, int i) -> float& { return across ? v[size_t(j) * n + i] : v[size_t(i) * n + j]; };
            float sum = 0;
            for (int i = -r; i <= r; ++i) sum += at(a, std::clamp(i, 0, n - 1));
            for (int i = 0; i < n; ++i) { at(b, i) = sum / float(2 * r + 1); sum += at(a, std::min(n - 1, i + r + 1)) - at(a, std::max(0, i - r)); }
        }
        a.swap(b);
    }
}

// The raven from above, its beak up: one half, the other is its mirror.
constexpr float kRaven[][2] = { { 0, -.70f }, { .045f, -.54f }, { .10f, -.42f }, { .13f, -.27f }, { .42f, -.37f }, { .74f, -.33f }, { .98f, -.12f }, { .87f, -.10f }, { .92f, .03f },
                                { .77f, -.01f }, { .79f, .12f }, { .63f, .05f }, { .60f, .16f }, { .40f, .09f }, { .18f, .15f }, { .10f, .30f }, { .21f, .66f }, { .08f, .59f }, { 0, .68f } };
bool InRaven(float x, float y) {
    x = std::fabs(x);
    bool in = false;
    constexpr int n = int(std::size(kRaven));
    for (int i = 0, j = n - 1; i < n; j = i++) {
        const auto &a = kRaven[i], &b = kRaven[j];
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) in = !in;
    }
    return in;
}

std::mutex g_lock;
std::vector<uint32_t> g_levels[kSheetLevels];
std::atomic<int> g_state{ 0 };                        // 0 not asked for, 1 being read, 2 read, 3 on the card, -1 not to be had

} // namespace

Rect Of(Pic p) { return UvOf(kAt[int(p)], 1.f); }
Rect Flame(int n) { return Small(kFlameAt, 16 + std::clamp(n, 0, kFlames - 1)); }
Rect Blaze(int n) { return Small(kFlameAt, 39 + std::clamp(n, 0, kBlazes - 1)); }
Rect Puff(int n) { return Small(kPuffAt, 24 + std::clamp(n, 0, kPuffs - 1)); }

bool MakeSheet(std::vector<uint32_t> (&levels)[kSheetLevels]) {
    const std::wstring dir = art::GameDir();
    Picture shapes, steam, tiny, fire, misc;
    if (dir.empty() || !Read(dir, "fx_fireshapes", shapes) || !Read(dir, "fx_steam_02", steam) || !Read(dir, "fx_01_c", tiny) ||
        !Read(dir, "fx_fire_02", fire) || !Read(dir, "misc_01_c", misc)) return false;
    for (size_t i = 3; i < misc.p.size(); i += 4) misc.p[i] = 255;   // (its alpha is not meant for that)
    Sheet& s = levels[0];
    s.assign(size_t(kSheetW) * kSheetH, 0);
    const auto box = [&](Pic p) { return kAt[int(p)]; };
    // A piece of a picture, its corners in the pixels it has at full size (`across` of them), whatever size the player's file is.
    const auto cut = [&](const Box& to, const Picture& from, float across, float x0, float y0, float x1, float y1, auto&& change) {
        const float k = float(from.w) / across;
        const float r[4] = { x0 * k, y0 * k, x1 * k, y1 * k };
        Fill(s, to, [&](float u, float v) { return change(Sample(from, r, u, v), u * 2 - 1, v * 2 - 1); });
    };
    const auto same = [](Px p, float, float) { return p; };
    cut(kFlameAt, shapes, 512, 0, 0, 512, 512, same);
    cut(kPuffAt, steam, 512, 0, 0, 512, 512, same);
    cut(box(Pic::Soft), shapes, 512, 384, 0, 512, 128, [](Px p, float x, float y) { return Fade(p, std::clamp((1 - std::hypot(x, y)) / .35f, 0.f, 1.f)); });
    cut(box(Pic::Glint), tiny, 512, 64, 64, 128, 128, same);
    cut(box(Pic::FlakeA), tiny, 512, 128, 64, 192, 128, same);
    cut(box(Pic::FlakeB), tiny, 512, 192, 64, 256, 128, same);
    cut(box(Pic::BurstA), fire, 1024, 768, 512, 896, 640, same);
    cut(box(Pic::BurstB), fire, 1024, 896, 512, 1024, 640, same);
    cut(box(Pic::SprayA), fire, 1024, 768, 640, 896, 768, same);
    cut(box(Pic::SprayB), fire, 1024, 896, 640, 1024, 768, same);
    cut(box(Pic::Rings), fire, 1024, 256, 384, 384, 512, same);
    cut(box(Pic::Scorch), fire, 1024, 262, 512, 506, 768, same);
    // The game's round shadow is kept in a way DecodeDds does not read; this is as dark at every distance from its middle.
    Fill(s, box(Pic::Shade), [](float u, float v) { return Dye(1, 1, 1, .87f * (1 - Sm(.02f, .74f, std::hypot(u * 2 - 1, v * 2 - 1)))); });
    cut(box(Pic::Portal), misc, 1024, 574, 572, 1004, 1002, [](Px p, float x, float y) { return Fade(p, Sm(.99f, .80f, std::hypot(x, y))); });

    // Painted here. The snowflake's shape is the game's small one, made large and cut clean.
    const float k01 = float(tiny.w) / 512.f, flakeAt[4] = { 128 * k01, 64 * k01, 192 * k01, 128 * k01 };
    const Rough big(8, 7), fine(44, 3), fibre(26, 9);
    const auto arms = [&](float x, float y) { x /= .74f; y /= .74f; return std::fabs(x) >= 1 || std::fabs(y) >= 1 ? 0.f : Sample(tiny, flakeAt, x * .5f + .5f, y * .5f + .5f, true).c[3]; };
    const auto ice = [&](bool star) {
        Fill(s, box(star ? Pic::Frost : Pic::Rime), [&, star](float u, float v) {
            const float x = u * 2 - 1, y = v * 2 - 1, r = std::hypot(x, y), s2 = big.at(u, v), th = std::atan2(y, x);
            // (three layers across each other, so no squares are seen in it)
            const float s3 = (fine.at(u * .8f + v * .6f, v * .8f - u * .6f) + fine.at(u * .55f - v * .83f + .37f, v * .55f + u * .83f + .1f * s2) + .8f * fibre.at(v * 1.4f + .3f, u * 1.4f)) * .72f;
            const float f = star ? Sm(.24f, .50f, arms(x, y) + .04f * s3) : 0.f;
            const float d = (r - kRing + .020f * s3) / .035f, c = std::max(0.f, std::cos(th * 36 + 3 * s2));
            const float edge = std::exp(-d * d) + .55f * c * c * c * Sm(.70f, .88f, r) * Sm(.93f, .88f, r);
            const float veil = Sm(star ? .35f : .55f, .92f, r) * std::clamp(.34f + .16f * s3, 0.f, .6f) + (star ? .14f : 0.f);
            const float a = std::clamp(f * .92f + edge * .95f * std::clamp(.8f + .3f * s2, 0.f, 1.f) + veil, 0.f, 1.f) * Sm(1.f, .95f, r);
            const float w = std::clamp(f * .35f + edge * .35f, 0.f, 1.f), l = 1 + .05f * s2;
            return Dye(std::min(1.f, (.60f + .40f * w) * l), std::min(1.f, (.81f + .19f * w) * l), 1.f, a);
        });
    };
    ice(true);
    ice(false);
    {   // the blue mark: lit from above on the left, a dark rim round it
        const int n = kAt[int(Pic::Flake)].w;
        std::vector<float> m(size_t(n) * n), soft, rim(m.size());
        float most = .01f;
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) most = std::max(most, m[size_t(y) * n + x] = Sample(tiny, flakeAt, (float(x) + .5f) / float(n), (float(y) + .5f) / float(n), true).c[3]);
        for (float& f : m) f = Sm(.40f, .52f, f / most);
        soft = m;
        Blur(soft, n, 2);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x) {
                float t = 0;
                for (int j = -4; j <= 4; ++j) for (int i = -4; i <= 4; ++i) if (i * i + j * j <= 18) t = std::max(t, m[size_t(std::clamp(y + j, 0, n - 1)) * n + std::clamp(x + i, 0, n - 1)]);
                rim[size_t(y) * n + x] = t;
            }
        Blur(rim, n, 1);
        Fill(s, box(Pic::Flake), [&](float u, float v) {
            const int x = std::min(n - 1, int(u * float(n))), y = std::min(n - 1, int(v * float(n)));
            const auto q = [&](int i, int j) { return soft[size_t(std::clamp(j, 0, n - 1)) * n + std::clamp(i, 0, n - 1)]; };
            const float gx = (q(x + 1, y) - q(x - 1, y)) * .5f, gy = (q(x, y + 1) - q(x, y - 1)) * .5f, lit = std::clamp(.5f - (gx + gy * 1.6f) * 7.f, 0.f, 1.f);
            const float a = m[size_t(y) * n + x], o = rim[size_t(y) * n + x] * .95f * (1 - a), l = .97f + .05f * big.at(u, v);
            const Px in = Dye((.26f + .64f * lit) * l, (.55f + .43f * lit) * l, std::min(1.f, (.92f + .08f * lit) * l), a), out = Dye(.03f, .06f, .20f, o);
            return Px{ { in.c[0] + out.c[0], in.c[1] + out.c[1], in.c[2] + out.c[2], a + o } };
        });
    }
    Fill(s, box(Pic::Warn), [&](float u, float v) {
        const float r = std::hypot(u * 2 - 1, v * 2 - 1) + .008f * big.at(u, v), a = (r - kRing) / .030f, b = (r - kRing) / .10f;
        return Dye(1, 1, 1, std::clamp(std::exp(-a * a) * std::clamp(.82f + .16f * fibre.at(u, v), 0.f, 1.f) + .30f * std::exp(-b * b), 0.f, 1.f) * Sm(1.f, .96f, r));
    });
    {
        const int n = kAt[int(Pic::Raven)].w;
        std::vector<float> m(size_t(n) * n);
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) m[size_t(y) * n + x] = InRaven((float(x) + .5f) / float(n) * 2.08f - 1.04f, (float(y) + .5f) / float(n) * 2.08f - 1.04f) ? 1.f : 0.f;
        Blur(m, n, 2);
        Fill(s, box(Pic::Raven), [&](float u, float v) { return Dye(.02f, .03f, .10f, m[size_t(std::min(n - 1, int(v * float(n)))) * n + size_t(std::min(n - 1, int(u * float(n))))]); });
    }
    // v104: where a shot went in, seen from straight ahead. The level's own light must stay: so what is deep only takes light
    // away (little colour, much alpha), and what is thrown up or splintered adds a little (colour, hardly any alpha).
    for (int kind = 0; kind < 4; ++kind) {
        const auto h = [kind](int a, int b) { uint32_t x = uint32_t(a * 7919 + kind * 104729 + b * 1299709); x = (x ^ (x >> 13)) * 1274126177u; x = (x ^ (x >> 16)) * 2246822519u; return float((x ^ (x >> 15)) >> 8) / 16777216.f; };
        float at[14], much[14];
        for (int q = 2; q < 14; ++q) { at[q] = h(q, 1) * 6.2832f; much[q] = (.3f + .7f * h(q, 2)) / float(q); }
        const auto grain = [&h](float x, float y) {   // small lumps
            const int xi = int(std::floor(x)), yi = int(std::floor(y));
            const float a = Sm(0, 1, x - float(xi)), b = Sm(0, 1, y - float(yi));
            const auto q = [&](int i, int k) { return h(i + 311, k + 97); };
            return (q(xi, yi) * (1 - a) + q(xi + 1, yi) * a) * (1 - b) + (q(xi, yi + 1) * (1 - a) + q(xi + 1, yi + 1) * a) * b;
        };
        float crack[9], reach[9];
        const int cracks = kind == 3 ? 9 : 6;
        for (int q = 0; q < cracks; ++q) { crack[q] = (float(q) + .75f * h(q, 5)) * 6.2832f / float(cracks); reach[q] = .45f + .5f * h(q, 6); }
        Fill(s, box(Pic(int(Pic::DentSnow) + kind)), [&](float u, float v) {
            const float x = u * 2 - 1, y = v * 2 - 1, r = std::hypot(x, y), th = std::atan2(y, x), n = grain(x * 7 + 20, y * 7 + 20) - .5f, n2 = grain(x * 17 + 60, y * 17 + 60) - .5f;
            float w = 0;
            for (int q = 2; q < 14; ++q) w += std::sin(th * float(q) + at[q]) * much[q];
            const float edge = Sm(1.f, .86f, r), below = std::clamp(.5f + .75f * y / std::max(.12f, r) * Sm(0.f, .25f, r), 0.f, 1.f);
            const auto px = [&](float a, float cr, float cg, float cb, float dr, float dg, float db) {   // a: how much light goes; c: what is seen in the deep; d: added
                a = std::clamp(a, 0.f, 1.f) * edge;
                return Px{ { std::min(1.f, cr * a + dr * edge), std::min(1.f, cg * a + dg * edge), std::min(1.f, cb * a + db * edge), a } };
            };
            if (kind == 0) {                          // a soft hollow, deep in the middle, snow thrown up round it
                const float r0 = .42f + .13f * w + .10f * n, in = Sm(r0 + .06f, r0 - .30f, r), wall = Sm(r0 + .05f, r0 - .06f, r) * Sm(r0 - .34f, r0 - .06f, r);
                const float up = std::exp(-(r - r0 - .12f) * (r - r0 - .12f) / .012f) * (.55f + 1.1f * grain(x * 6 + 5, y * 6 + 9));
                const float lit = up * (.35f + .65f * below) * .20f + wall * below * .10f + std::max(0.f, n2) * Sm(.95f, .5f, r) * Sm(r0, r0 + .15f, r) * .16f;
                return px(in * .62f + wall * (1 - below) * .34f + up * (1 - below) * .10f, .05f, .10f, .24f, lit * .92f, lit, lit * 1.10f);
            }
            if (kind == 2) {                          // a torn hole, longer along the grain, pale splinters out of it
                const float fib = std::sin(x * 55.f + 3.f * std::sin(y * 4.f) + 9.f * n) * .5f + .5f, r0 = .20f + .08f * w, rr = std::hypot(x, y * .72f), in = Sm(r0 + .03f, r0 - .07f, rr);
                const float half = (.17f + .10f * fib) * std::pow(std::max(0.f, 1.f - std::fabs(y) * (1.05f + .5f * fib)), .8f), torn = Sm(half + .03f, half - .05f, std::fabs(x + .03f * std::sin(y * 7.f))) * (1 - in);
                const float lit = torn * (.10f + .16f * fib);
                return px(in * .90f + torn * (.18f + .30f * (1 - fib)) + .25f * Sm(half + .12f, half, std::fabs(x)) * Sm(.8f, .3f, std::fabs(y)) * (1 - torn), .04f, .025f, .02f, lit, lit * .74f, lit * .42f);
            }
            float line = 0;                           // a deep small hole and cracks out of it, each its own length; in ice they are white
            for (int q = 0; q < cracks; ++q) {
                const float d = std::remainder(th - crack[q] - .30f * std::sin(r * 9.f + at[q % 12 + 2]) * (r - .15f), 6.2832f), wide = (kind == 3 ? .020f : .026f) * Sm(reach[q], .1f, r) + .001f;
                line = std::max(line, Sm(wide * 1.7f, wide * .5f, std::fabs(d) * r) * Sm(reach[q], reach[q] * .72f, r));
            }
            if (kind == 3) {
                const float r0 = .15f + .06f * w, in = Sm(r0 + .03f, r0 - .06f, r), star = Sm(.62f, .12f, r) * (.35f + .65f * grain(th * 3 + 30, r * 5 + 3)) * (1 - in);
                const float lit = line * .42f + star * .24f;
                return px(in * .55f + line * .22f + star * .15f, .10f, .22f, .42f, lit * .80f, lit * .95f, lit);
            }
            const float r0 = .26f + .11f * w + .06f * n, in = Sm(r0 + .02f, r0 - .09f, r), chip = Sm(r0 + .20f + .12f * n, r0 + .10f + .12f * n, r) * (1 - in);   // the hole, and the bright place the stone broke off round it
            const float lit = chip * (.05f + .13f * below + .10f * std::max(0.f, n2));
            return px(in * .86f + line * (r > r0 ? .62f : 0.f) + chip * (1 - below) * .22f, .035f, .035f, .055f, lit, lit * 1.02f, lit * 1.08f);
        });
    }
    Fill(s, box(Pic::Streak), [](float u, float v) { const float y = v * 2 - 1, k = std::max(0.f, 1.f - y * y); return Dye(1, 1, 1, k * k * Sm(0.f, .06f, u) * Sm(1.f, .94f, u)); });
    Fill(s, box(Pic::Paper), [](float u, float v) { return Dye(1, 1, 1, Sm(1.f, .86f, std::max(std::fabs(u * 2 - 1), std::fabs(v * 2 - 1)))); });
    Fill(s, box(Pic::Feather), [&](float x, float y) {   // dark blue at its root, white at the tip
        const float side = x - .5f - .07f * std::sin(y * 3.f), body = std::sin(3.14159f * std::clamp((y - .03f) / .80f, 0.f, 1.f));
        const float w = .17f * std::pow(std::max(0.f, body), .6f) * (1 - .25f * y), st = std::sin((y + std::fabs(side) * 1.6f) * 95.f) * .5f + .5f;
        float a = Sm(0, .012f, w - std::fabs(side) + .012f * st - .006f) * (y < .84f ? 1.f : 0.f);
        const float t = Sm(.42f, .18f, y), l = (1.15f - .35f * st) * (side < 0 ? 1.6f : 1.f), white = 1 - .16f * st;
        float c[3] = { .20f * l * (1 - t) + .86f * white * t, .26f * l * (1 - t) + .90f * white * t, .38f * l * (1 - t) + .98f * white * t };
        if (std::fabs(side) < .014f && y > .05f && y < .97f) { c[0] = .70f; c[1] = .72f; c[2] = .78f; a = 1.f; }
        return Dye(std::min(c[0], 1.f), std::min(c[1], 1.f), std::min(c[2], 1.f), a);
    });

    for (int l = 1; l < kSheetLevels; ++l) {
        const int w = kSheetW >> l, h = kSheetH >> l;
        const Sheet& from = levels[l - 1];
        Sheet& to = levels[l];
        to.resize(size_t(w) * h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const uint32_t* q = &from[size_t(y) * 2 * (size_t(w) * 2) + size_t(x) * 2];
                const uint32_t p[4] = { q[0], q[1], q[w * 2], q[w * 2 + 1] };
                uint32_t out = 0;
                for (int k = 0; k < 32; k += 8) out |= (((p[0] >> k & 255) + (p[1] >> k & 255) + (p[2] >> k & 255) + (p[3] >> k & 255) + 2) / 4) << k;
                to[size_t(y) * w + x] = out;
            }
    }
    return true;
}

void Prepare() {
    int none = 0;
    if (!g_state.compare_exchange_strong(none, 1)) return;
    std::thread([] {
        std::vector<uint32_t> made[kSheetLevels];
        const bool ok = MakeSheet(made);
        const std::lock_guard<std::mutex> hold(g_lock);
        for (int i = 0; i < kSheetLevels; ++i) g_levels[i] = std::move(made[i]);
        g_state = ok ? 2 : -1;
    }).detach();
}
bool Ready() { return g_state == 3; }
void Placed(bool there) { g_state = there ? 3 : -1; }
bool Take(std::vector<uint32_t> (&levels)[kSheetLevels]) {
    const std::lock_guard<std::mutex> hold(g_lock);
    if (g_state != 2 || g_levels[0].empty()) return false;
    for (int i = 0; i < kSheetLevels; ++i) levels[i] = std::move(g_levels[i]);
    for (auto& l : g_levels) l.clear();
    return true;
}
void Forget() { int there = 3; g_state.compare_exchange_strong(there, 0); }

} // namespace scit::shooter::afx
