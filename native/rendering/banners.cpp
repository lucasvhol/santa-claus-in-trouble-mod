// See banners.hpp.
#include "rendering/banners.hpp"
#include <algorithm>
#include <cmath>
#include <functional>

namespace scit::rendering::banners {
namespace {
struct Col { float r, g, b; };
constexpr Col Hex(uint32_t c) { return { float(c >> 16 & 255) / 255.f, float(c >> 8 & 255) / 255.f, float(c & 255) / 255.f }; }
Col Mix(Col a, Col b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
float Sat(float v) { return std::clamp(v, 0.f, 1.f); }
float Hash(int a, int b = 0) {
    uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 15)) * 2246822519u;
    h = (h ^ (h >> 13)) * 3266489917u;
    return float((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f;
}
float Noise(float x, int k) {   // smooth, 0..1
    const float f = std::floor(x), t = x - f, s = t * t * (3.f - 2.f * t);
    return Hash(int(f), k) * (1.f - s) + Hash(int(f) + 1, k) * s;
}

// x and y in banner heights: y 0 (top) to 1, x 0 to `wide`.
struct Canvas {
    int w, h;
    float wide;
    std::vector<Col> px;
    Canvas(int w_, int h_) : w(w_), h(h_), wide(float(w_) / float(h_)), px(size_t(w_) * size_t(h_)) {}
    void Blend(int x, int y, Col c, float a) { Col& p = px[size_t(y) * size_t(w) + size_t(x)]; p = Mix(p, c, a); }
    void Sky(Col top, Col bottom) {
        for (int y = 0; y < h; ++y) { const Col c = Mix(top, bottom, std::pow(float(y) / float(h), 0.8f)); for (int x = 0; x < w; ++x) px[size_t(y) * size_t(w) + size_t(x)] = c; }
    }
    void Glow(float cx, float cy, float r, Col c, float a) {
        const int x0 = std::max(0, int((cx - r) * float(h))), x1 = std::min(w - 1, int((cx + r) * float(h)));
        for (int y = 0; y < h; ++y) for (int x = x0; x <= x1; ++x) {
            const float dx = (float(x) + .5f) / float(h) - cx, dy = (float(y) + .5f) / float(h) - cy, d = Sat(1.f - std::sqrt(dx * dx + dy * dy) / r);
            if (d > 0.f) Blend(x, y, c, a * d * d);
        }
    }
    void Oval(float cx, float cy, float rx, float ry, Col top, Col bottom, float a = 1.f) {
        const float H = float(h);
        const int x0 = std::max(0, int((cx - rx) * H) - 1), x1 = std::min(w - 1, int((cx + rx) * H) + 1), y0 = std::max(0, int((cy - ry) * H) - 1), y1 = std::min(h - 1, int((cy + ry) * H) + 1);
        const float edge = std::min(rx, ry) * H;
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float dx = ((float(x) + .5f) / H - cx) / rx, dy = ((float(y) + .5f) / H - cy) / ry, cov = Sat((1.f - std::sqrt(dx * dx + dy * dy)) * edge + .5f);
            if (cov > 0.f) Blend(x, y, Mix(top, bottom, Sat(dy * .5f + .5f)), a * cov);
        }
    }
    void Disc(float cx, float cy, float r, Col c, float a = 1.f) { Oval(cx, cy, r, r, c, c, a); }
    void Box(float x, float y, float bw, float bh, Col c, float a = 1.f) {
        const float H = float(h), l = x * H, r = (x + bw) * H, t = y * H, b = (y + bh) * H;
        for (int j = std::max(0, int(t)); j < std::min(float(h), b); ++j) for (int i = std::max(0, int(l)); i < std::min(float(w), r); ++i) {
            const float cov = Sat(std::min(float(i + 1), r) - std::max(float(i), l)) * Sat(std::min(float(j + 1), b) - std::max(float(j), t));
            if (cov > 0.f) Blend(i, j, c, a * cov);
        }
    }
    // Everything below the line top(x). The colour goes from `up` to `down` over `depth` below that line.
    template <class F> void Land(F top, Col up, Col down, float depth = .5f, float a = 1.f) {
        const float H = float(h);
        for (int x = 0; x < w; ++x) {
            float t[4], lo = 1e9f, hi = -1e9f, mid = 0.f;
            for (int s = 0; s < 4; ++s) { t[s] = top((float(x) + (float(s) + .5f) * .25f) / H) * H; lo = std::min(lo, t[s]); hi = std::max(hi, t[s]); mid += t[s] * .25f; }
            for (int y = std::max(0, int(std::floor(lo))); y < h; ++y) {
                float cov = 1.f;
                if (float(y) < hi) { cov = 0.f; for (float v : t) cov += Sat(float(y + 1) - v) * .25f; }
                if (cov > 0.f) Blend(x, y, Mix(up, down, Sat((float(y) - mid) / (depth * H))), a * cov);
            }
        }
    }
};

struct Painter {
    Canvas& c;
    int seed;
    bool day;
    float W;
    float At(int i, int k) const { return Hash(seed * 131 + i, k); }

    // --- shapes as height lines ---
    static float Fir(float x, float cx, float width, float high) {   // how high a fir stands above its foot at x
        const float u = 1.f - std::fabs(x - cx) / (width * .5f);
        if (u <= 0.f) return 0.f;
        const float s = u * 4.f, f = s - std::floor(s);
        return high * std::max(.04f, (std::floor(s) + std::pow(f, .55f) * 1.35f - .1f) / 4.3f);
    }
    std::function<float(float)> Hills(float base, float swing, float size, int k) const {
        const float p = Hash(seed, k) * 40.f;
        return [=](float x) { return base - swing * (Noise(x / size + p, k) + .35f * Noise(x / size * 2.7f + p, k + 1)); };
    }
    struct Tree { float x, w, h; };
    std::vector<Tree> Row(float step, float size, float vary, int k) const {
        std::vector<Tree> v;
        int i = 0;
        for (float x = -step * At(99, k); x < W + step; x += step * (.6f + .8f * At(i, k)), ++i) { const float s = size * (1.f - vary + vary * At(i, k + 1)); v.push_back({ x, s * .62f, s }); }
        return v;
    }
    void Firs(const std::vector<Tree>& row, const std::function<float(float)>& ground, Col up, Col down, bool snow, Col white) {
        const auto line = [&](float x) { float h = 0.f; for (const Tree& t : row) if (std::fabs(x - t.x) < t.w * .5f) h = std::max(h, Fir(x, t.x, t.w, t.h)); return ground(x) - h; };
        if (snow) c.Land(line, white, Mix(white, down, .5f), .5f);
        const float cap = snow ? .028f : 0.f;
        c.Land([&](float x) { return line(x) + cap * (.7f + .6f * Noise(x * 22.f, 77)); }, up, down, .45f);
    }
    struct House { float x, w, wall, roof; };
    void Houses(const std::vector<House>& row, float ground, Col wall, Col shade, Col white, Col light, float lit) {
        const auto line = [&](float x, float in) {
            float h = 0.f;
            for (const House& o : row) {
                const float dx = std::fabs(x - o.x), half = o.w * .5f;
                if (dx < half * 1.12f - in) h = std::max(h, o.wall + o.roof * (1.f - dx / (half * 1.12f)) - in * 1.2f);
                if (std::fabs(x - (o.x + o.w * .24f)) < o.w * .06f) h = std::max(h, o.wall + o.roof * .98f - in * .5f);   // the chimney
            }
            return ground - h;
        };
        c.Land([&](float x) { return line(x, 0.f); }, white, Mix(white, shade, .3f), .4f);
        c.Land([&](float x) { return line(x, .034f); }, wall, shade, .45f);
        int i = 0;
        for (const House& o : row) {
            for (int n = 0; n < 2; ++n, ++i) {
                if (At(i, 31) > lit) continue;
                const float wx = o.x + (n ? .12f : -.32f) * o.w, wy = ground - o.wall * .78f, s = std::min(o.w * .2f, o.wall * .5f);
                c.Glow(wx + s * .5f, wy + s * .5f, s * 2.6f, light, .35f);
                c.Box(wx, wy, s, s, light);
                c.Box(wx + s * .46f, wy, s * .1f, s, shade, .8f);
                c.Box(wx, wy + s * .46f, s, s * .1f, shade, .8f);
            }
        }
    }
    void Ground(const std::function<float(float)>& top, bool snow) {
        if (snow) c.Land(top, day ? Hex(0xffffff) : Hex(0xeef5ff), day ? Hex(0xb9d6ef) : Hex(0x8fafd6), .4f);
        else c.Land(top, day ? Hex(0x9ad04f) : Hex(0x3f7a4a), day ? Hex(0x4f8f2c) : Hex(0x1d4432), .35f);
    }
    void Stars() {
        for (int i = 0; i < int(W * 26.f); ++i) c.Disc(At(i, 1) * W, At(i, 2) * .62f, .006f + .008f * At(i, 3) * At(i, 3), Hex(0xeaf3ff), .35f + .6f * At(i, 4));
    }
    void Clouds(int n, float a) {
        for (int i = 0; i < n; ++i) {
            const float x = At(i, 11) * W, y = .12f + .28f * At(i, 12), s = .10f + .09f * At(i, 13);
            for (int k = 0; k < 5; ++k) c.Oval(x + (float(k) - 2.f) * s * .75f, y + (k % 2 ? -.35f : .1f) * s, s * (k == 2 ? .95f : .7f), s * (k == 2 ? .75f : .5f), Hex(0xffffff), Hex(0xdcebf8), a);
        }
    }
    void Snowfall(int n) {
        for (int i = 0; i < n; ++i) { const float s = At(i, 23); c.Disc(At(i, 21) * W, At(i, 22), .008f + .016f * s * s, Hex(0xffffff), .35f + .45f * (1.f - s)); }
    }
    void Flowers(const std::function<float(float)>& top, int n) {
        static const uint32_t col[4] = { 0xffd94a, 0xff7fa5, 0xffffff, 0xff9a3d };
        for (int i = 0; i < n; ++i) {
            const float x = At(i, 41) * W, y = top(x) + .05f + .3f * At(i, 42), s = .014f + .012f * At(i, 43);
            for (int k = 0; k < 5; ++k) c.Disc(x + std::cos(float(k) * 1.2566f) * s, y + std::sin(float(k) * 1.2566f) * s * .8f, s * .62f, Hex(col[int(At(i, 44) * 4.f) & 3]), day ? 1.f : .6f);
            c.Disc(x, y, s * .5f, Hex(0xfff2a0), day ? 1.f : .6f);
        }
    }
    void Trunk(float x, float half, float top, Col lit, Col dark) {   // a tree too big for the picture, or a stump
        const float H = float(c.h);
        for (int px = std::max(0, int((x - half * 1.5f) * H)); px < std::min(c.w, int((x + half * 1.5f) * H)); ++px)
            for (int y = std::max(0, int(top * H)); y < c.h; ++y) {
                const float fy = float(y) / H, wide = half * (1.f + .4f * std::pow(Sat((fy - .6f) / .4f), 2.f)), u = ((float(px) + .5f) / H - x) / wide;
                const float cov = Sat((1.f - std::fabs(u)) * wide * H);
                if (cov <= 0.f) continue;
                const float bark = .5f + .5f * std::sin(u * 17.f + 2.f * Noise(fy * 5.f, int(x * 50.f))), round = Sat(.75f - .55f * u) * (1.f - .4f * u * u);
                c.Blend(px, y, Mix(dark, lit, Sat(round * (.72f + .28f * bark))), cov);
            }
    }
    void Stump(float x, float half, float top, bool snow) {
        Trunk(x, half, top, day ? Hex(0xb98a56) : Hex(0x8a6a58), day ? Hex(0x5f3f22) : Hex(0x2c2433));
        if (snow) { c.Oval(x, top, half * 1.08f, half * .34f, Hex(0xffffff), Hex(0xc4daf2)); return; }
        c.Oval(x, top, half, half * .3f, Hex(0xe8c58a), Hex(0xcfa468));
        c.Oval(x, top, half * .62f, half * .18f, Hex(0xd3a86a), Hex(0xd3a86a));
        c.Oval(x, top, half * .5f, half * .14f, Hex(0xe8c58a), Hex(0xdcb679));
    }

    void Paint(int scene) {
        const bool snow = scene < kMeadow;
        const float moon = W * (.60f + .28f * At(0, 51)), high = .2f + .14f * At(0, 52);
        const Col white = day ? Hex(0xffffff) : Hex(0xe3eefc);
        // The sky.
        if (day) {
            if (snow) c.Sky(Hex(0x4f9fe0), Hex(0xd9effb)); else c.Sky(Hex(0x3f9be6), Hex(0xd3f1f7));
            c.Glow(moon, high, 1.1f, Hex(0xfff3c4), .75f);
            c.Disc(moon, high, .13f, Hex(0xfff6cf));
            Clouds(int(W * .7f), .85f);
        } else {
            static const uint32_t sky[kMeadow + 1][2] = { { 0x0f2a5c, 0x5b86c4 }, { 0x0c2f4f, 0x4c96a6 }, { 0x1b2560, 0x8a86cf }, { 0x24164a, 0xb0628a }, { 0x0a1a3e, 0x3f6fc0 }, { 0x4a1620, 0xd9805a }, { 0x331a3a, 0xc9707a }, { 0x101c46, 0x4a6fa0 } };
            const auto& s = sky[std::min(scene, int(kMeadow))];
            c.Sky(Hex(s[0]), Hex(s[1]));
            Stars();
            c.Glow(moon, high, 1.0f, Hex(0xd8e6ff), .5f);
            c.Disc(moon, high, .12f, Hex(0xf7f4e4));
            c.Disc(moon - .035f, high - .03f, .024f, Hex(0xdcd9cb), .7f);
            c.Disc(moon + .04f, high + .035f, .032f, Hex(0xdcd9cb), .6f);
        }
        const Col air = day ? Hex(0xbfe0f4) : Mix(c.px[size_t(c.h - 1) * size_t(c.w)], Hex(0x8fb2dc), .2f);   // what is far off takes the sky's colour
        const auto dim = [&](Col x, float t) { return Mix(x, air, t); };
        const Col fir = day ? Hex(0x3d8155) : Hex(0x1f4d52), firLow = day ? Hex(0x255a3c) : Hex(0x10293a);

        const auto back = Hills(.72f, .28f, 1.7f, 3);
        if (scene == kPeaks) {
            const auto ridge = [&](float base, float size, float tall, int k) {
                return [=, this](float x) {
                    float h = 0.f;
                    const float p = x / size + Hash(seed, k) * 9.f;
                    for (int i = int(std::floor(p)) - 1; i <= int(std::floor(p)) + 1; ++i) { const float m = float(i) + .2f + .6f * Hash(i, k); h = std::max(h, (.55f + .45f * Hash(i, k + 1)) * (1.f - std::fabs(p - m) * 1.05f)); }
                    return base - tall * std::max(0.f, h) - .02f * Noise(x * 14.f, k);
                };
            };
            const auto a = ridge(.92f, 1.0f, .62f, 5), b = ridge(1.02f, 1.35f, .82f, 8);
            c.Land(a, dim(white, .35f), dim(Hex(0x7f95c8), .5f), .5f);
            c.Land([&](float x) { return a(x) + .10f + .10f * Noise(x * 13.f, 6); }, dim(Hex(0x5a6fae), .4f), dim(Hex(0x5a6fae), .7f), .4f);
            c.Land(b, white, Hex(0xb4c7ea), .5f);
            c.Land([&](float x) { return b(x) + .11f + .15f * Noise(x * 10.f, 9); }, day ? Hex(0x6f86bd) : Hex(0x3d4a8c), day ? Hex(0x93abd8) : Hex(0x5a69ac), .5f);
        } else if (snow) {
            c.Land(back, dim(day ? Hex(0xeaf4fd) : Hex(0x9db9e0), .45f), dim(day ? Hex(0xcfe4f5) : Hex(0x6f92c4), .4f), .4f);
            if (scene != kCity) Firs(Row(.17f, .26f, .4f, 61), [&](float x) { return back(x) + .06f; }, dim(fir, .55f), dim(firLow, .45f), false, white);
        } else {
            c.Land(back, dim(day ? Hex(0x9bcf7a) : Hex(0x3c6d5a), .4f), dim(day ? Hex(0x6fae52) : Hex(0x2b5148), .3f), .4f);
        }

        const auto front = Hills(.93f, .1f, 1.3f, 21);
        switch (scene) {
        case kVillage: {
            std::vector<House> row;
            for (float x = .5f + .3f * At(1, 71); x < W; x += .62f + .5f * At(int(x * 9.f), 72)) row.push_back({ x, .34f + .12f * At(int(x * 9.f), 73), .22f + .08f * At(int(x * 9.f), 74), .24f });
            Houses(row, .94f, day ? Hex(0xb5694a) : Hex(0x7a4048), day ? Hex(0x7d3f30) : Hex(0x3a2038), white, Hex(0xffd873), day ? .25f : .9f);
            Firs(Row(.95f, .5f, .3f, 75), [&](float x) { return front(x) + .05f; }, fir, firLow, true, white);
            break;
        }
        case kWoods:
            Firs(Row(.24f, .56f, .35f, 81), [](float) { return .92f; }, dim(fir, .22f), dim(firLow, .2f), true, dim(white, .3f));
            Firs(Row(.42f, .84f, .35f, 83), [&](float x) { return front(x) + .1f; }, fir, firLow, true, white);
            break;
        case kPeaks:
            Firs(Row(.5f, .44f, .5f, 85), [&](float x) { return front(x) + .05f; }, fir, firLow, true, white);
            break;
        case kRoofs: {   // one roof beside the other, close by
            std::vector<House> far_, near_;
            for (float x = 0.f; x < W + .4f; x += .44f + .2f * At(int(x * 9.f), 91)) far_.push_back({ x, .42f, .30f + .16f * At(int(x * 9.f), 92), .22f });
            Houses(far_, 1.0f, day ? Hex(0xa86d86) : Hex(0x5b3a68), day ? Hex(0x7c4a66) : Hex(0x37224c), white, Hex(0xffcf6a), day ? .2f : .7f);
            for (float x = .2f; x < W + .6f; x += .86f + .3f * At(int(x * 9.f), 93)) near_.push_back({ x, .74f, .08f + .12f * At(int(x * 9.f), 94), .34f });
            Houses(near_, 1.06f, day ? Hex(0xb84a3c) : Hex(0x84303c), day ? Hex(0x7c2a26) : Hex(0x431a30), white, Hex(0xffe08a), 0.f);
            break;
        }
        case kCity: {
            const auto blocks = [&](float step, float low, float tall, Col wall, Col shade, float lit, int k) {
                struct B { float x, w, h; };
                std::vector<B> v;
                for (float x = -.1f; x < W; ) { const int n = int(v.size()); const float w = step * (.7f + .6f * At(n, k)); v.push_back({ x, w, low + tall * At(n, k + 1) }); x += w * 1.04f; }
                const auto line = [&](float x) { for (const B& b : v) if (x >= b.x && x < b.x + b.w) return 1.f - b.h; return 1.1f; };
                c.Land(line, white, white, .2f);
                c.Land([&](float x) { return line(x) + .022f; }, wall, shade, .8f);
                for (size_t n = 0; n < v.size(); ++n) {
                    const B& b = v[n];
                    const int cols = std::max(2, int(b.w / .065f)), rows = int(b.h / .085f);
                    const float sx = b.w / (float(cols) + .4f);
                    for (int i = 0; i < cols; ++i) for (int j = 0; j < rows; ++j)
                        if (At(int(n) * 97 + i * 13 + j, k + 2) < lit) c.Box(b.x + sx * (.45f + float(i)), 1.f - b.h + .055f + .085f * float(j), sx * .5f, .04f, At(i + j * 7 + int(n), k + 3) < .75f ? Hex(0xffdd86) : Hex(0xa8e0ff), .92f);
                }
            };
            blocks(.24f, .34f, .42f, dim(Hex(0x41589a), .35f), dim(Hex(0x41589a), .55f), day ? .15f : .35f, 101);
            blocks(.36f, .20f, .42f, day ? Hex(0x5d74ae) : Hex(0x24356e), day ? Hex(0x435892) : Hex(0x16224c), day ? .25f : .55f, 111);
            break;
        }
        case kYard: {   // the village of 2002: an old wall with a gate, a house behind it
            Houses({ { W * (.52f + .1f * At(2, 121)), .5f, .3f, .3f }, { W * (.78f + .08f * At(3, 121)), .42f, .24f, .26f } }, .86f, day ? Hex(0xc2835a) : Hex(0x9c4c42), day ? Hex(0x86502f) : Hex(0x56202c), white, Hex(0xffd873), .9f);
            const float step = .15f;
            const auto wall = [&](float x) { const float t = std::fmod(x + At(4, 122), step * 2.f); return t < step ? .66f : .73f; };
            c.Land(wall, white, white, .1f);
            c.Land([&](float x) { return wall(x) + .026f; }, day ? Hex(0xa79a9c) : Hex(0x7d6470), day ? Hex(0x776b72) : Hex(0x452f42), .4f);
            for (int j = 0; j < 3; ++j) for (float x = (j % 2 ? .1f : 0.f); x < W; x += .2f) c.Box(x, .78f + .075f * float(j), .18f, .009f, day ? Hex(0x665a62) : Hex(0x38243a), .7f);
            break;
        }
        case kStumps:
            for (int i = 0; i < int(W * 1.3f); ++i) Stump((float(i) + .2f + .6f * At(i, 131)) / 1.3f, .09f + .05f * At(i, 132), .42f + .3f * At(i, 133), true);
            break;
        case kMeadow:
            for (int i = 0; i < int(W * .8f); ++i) {   // round trees
                const float x = (float(i) + At(i, 141)) / .8f, y = .52f + .1f * At(i, 142), s = .15f + .06f * At(i, 143);
                c.Box(x - .018f, y, .036f, .5f, day ? Hex(0x7c5530) : Hex(0x33283a));
                for (int k = 0; k < 4; ++k) c.Disc(x + (k == 0 ? 0.f : k == 1 ? -.6f : k == 2 ? .6f : .1f) * s, y + (k == 0 ? -.5f : k == 3 ? .1f : -.05f) * s, s * .66f, k == 0 ? (day ? Hex(0x7fc247) : Hex(0x356b4e)) : (day ? Hex(0x68ad3c) : Hex(0x2b5a46)));
            }
            break;
        case kPines:
            Firs(Row(.24f, .56f, .35f, 151), [](float) { return .94f; }, dim(day ? Hex(0x4f9a63) : fir, .35f), dim(day ? Hex(0x3b7f50) : firLow, .4f), false, white);
            c.Glow(W * .5f, .8f, W * .5f, day ? Hex(0xe6f6f2) : Hex(0x8fb0c8), .5f);   // the mist between them
            c.Glow(W * .85f, .85f, W * .4f, day ? Hex(0xe6f6f2) : Hex(0x8fb0c8), .4f);
            Firs(Row(.6f, .86f, .3f, 153), [&](float x) { return front(x) + .1f; }, day ? Hex(0x3f8a4d) : fir, day ? Hex(0x1f5a34) : firLow, false, white);
            break;
        case kGiants:
            for (int i = 0; i < int(W * 1.6f); ++i) Trunk((float(i) + At(i, 161)) / 1.6f, .05f + .03f * At(i, 162), -.1f, dim(day ? Hex(0xb0905f) : Hex(0x5b5566), .5f), dim(day ? Hex(0x6d5a3c) : Hex(0x2b2a44), .5f));
            for (int i = 0; i < int(W * .55f); ++i) Trunk((float(i) + .2f + .6f * At(i, 163)) / .55f, .14f + .06f * At(i, 164), -.1f, day ? Hex(0xc08d55) : Hex(0x6b5560), day ? Hex(0x55361c) : Hex(0x241c30));
            for (int i = 0; i < int(W * 9.f); ++i) c.Disc(At(i, 165) * W, -.02f + .13f * At(i, 166), .06f + .05f * At(i, 167), At(i, 168) < .5f ? (day ? Hex(0x4f9434) : Hex(0x23503f)) : (day ? Hex(0x6db244) : Hex(0x2f6549)));
            break;
        case kRuins: {
            const auto wall = [&](float x) { const float n = std::floor((x + At(5, 171)) / .34f); return .36f + .3f * Hash(int(n), seed + 172) + .03f * Noise(x * 16.f, 173); };
            const Col stone = day ? Hex(0xc4b896) : Hex(0x73728a), low = day ? Hex(0x8d8265) : Hex(0x3c3d58);
            c.Land([&](float x) { return wall(x) - .02f; }, day ? Hex(0x7db24a) : Hex(0x356a4c), day ? Hex(0x7db24a) : Hex(0x356a4c), .1f);   // moss
            c.Land([&](float x) { return wall(x) + .015f; }, stone, low, .55f);
            for (int j = 0; j < 7; ++j) for (int i = 0; i < int(W / .17f) + 1; ++i) {
                const float x = (float(i) + (j % 2 ? .5f : 0.f)) * .17f, y = .34f + .09f * float(j);
                if (y > wall(x) + .06f && y > wall(x + .15f) + .06f) { c.Box(x, y, .16f, .010f, low, .75f); c.Box(x, y, .008f, .09f, low, .6f); }
            }
            for (int i = 0; i < int(W * .5f); ++i) {   // its gates
                const float x = (float(i) + .25f + .5f * At(i, 174)) / .5f, s = .11f;
                c.Disc(x, .74f, s, Hex(day ? 0x4d4a3c : 0x1b1c33));
                c.Box(x - s, .74f, s * 2.f, .3f, Hex(day ? 0x4d4a3c : 0x1b1c33));
            }
            break;
        }
        case kBeans:
            for (int i = 0; i < int(W * .75f); ++i) {
                const float x0 = (float(i) + .2f + .6f * At(i, 181)) / .75f, p = At(i, 182) * 6.f;
                for (int k = 0; k <= 60; ++k) {
                    const float y = 1.f - float(k) / 60.f * 1.05f, x = x0 + .07f * std::sin(y * 7.f + p);
                    c.Disc(x, y, .034f, day ? Hex(0x4b9a35) : Hex(0x2b6349));
                    c.Disc(x - .010f, y, .012f, day ? Hex(0x9bd864) : Hex(0x5c9a78), .7f);
                }
                for (int k = 0; k < 7; ++k) {
                    const float y = .08f + .13f * float(k), side = k % 2 ? 1.f : -1.f, x = x0 + .07f * std::sin(y * 7.f + p) + side * .10f;
                    c.Oval(x, y, .085f, .040f, day ? Hex(0x8fd35a) : Hex(0x4a8a63), day ? Hex(0x4f9c36) : Hex(0x2a5f48));
                }
            }
            break;
        case kEggs: default: break;
        }
        Ground(front, snow);
        if (!snow) Flowers(front, int(W * (scene == kMeadow || scene == kEggs ? 7.f : 3.f)));
        if (scene == kEggs) {
            static const uint32_t egg[4][2] = { { 0x4f8fe6, 0xffffff }, { 0xffcf3f, 0xe8503c }, { 0xe84a5c, 0xffe38a }, { 0x9b5bd0, 0xb7f07a } };
            for (int i = 0; i < int(W * 1.5f); ++i) {
                const float x = (float(i) + .2f + .6f * At(i, 191)) / 1.5f, s = .11f + .05f * At(i, 192), y = front(x) - s * .55f;
                const auto& e = egg[(i + seed) & 3];
                const Col a = Mix(Hex(e[0]), Hex(0x18264c), day ? 0.f : .35f), b = Mix(Hex(e[1]), Hex(0x18264c), day ? 0.f : .35f);
                c.Oval(x, y + s * 1.15f, s * .9f, s * .16f, Hex(0x20401c), Hex(0x20401c), .35f);
                c.Oval(x, y, s * .8f, s * 1.1f, Mix(a, Hex(0xffffff), .25f), Mix(a, Hex(0x000000), .18f));
                for (int k = -1; k <= 1; ++k) {   // painted bands, as wide as the egg is there
                    const float yy = float(k) * .42f, half = .8f * std::sqrt(1.f - yy * yy / 1.21f) * .93f;
                    for (float u = -half; u < half; u += .1f) c.Disc(x + u * s, y + (yy + .06f * std::sin(u * 14.f)) * s, s * .085f, b, .95f);
                }
                c.Oval(x - s * .28f, y - s * .5f, s * .17f, s * .26f, Hex(0xffffff), Hex(0xffffff), .45f);
            }
        }
        if (snow) Snowfall(int(W * 9.f));
    }
};
}  // namespace

void Paint(int scene, int seed, bool day, int w, int h, float radius, std::vector<uint32_t>& out) {
    const bool words = seed >= 0;
    seed = std::abs(seed);
    w = std::clamp(w, 8, 4096); h = std::clamp(h, 8, 1024);
    Canvas c(w, h);
    Painter p{ c, seed, day, c.wide };
    p.Paint(std::clamp(scene, 0, kScenes - 1));
    out.resize(size_t(w) * size_t(h));
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const float across = float(x) / float(w), shade = !words ? 0.f : .66f * std::pow(Sat(1.f - across / .62f), .8f) + .14f * Sat((float(y) / float(h) - .7f) / .3f);
        const Col v = Mix(c.px[size_t(y) * size_t(w) + size_t(x)], Hex(0x0d1530), std::min(.8f, shade));
        const float dx = std::max({ radius - (float(x) + .5f), (float(x) + .5f) - (float(w) - radius), 0.f }), dy = std::max({ radius - (float(y) + .5f), (float(y) + .5f) - (float(h) - radius), 0.f });
        const float a = dx > 0.f && dy > 0.f ? Sat(radius - std::sqrt(dx * dx + dy * dy) + .5f) : 1.f;
        const auto b = [](float f) { return uint32_t(Sat(f) * 255.f + .5f); };
        out[size_t(y) * size_t(w) + size_t(x)] = b(a) << 24 | b(v.r) << 16 | b(v.g) << 8 | b(v.b);
    }
}

namespace {
struct Made { int scene = -1, seed = 0, w = 0, h = 0; bool day = false; IDirect3DTexture9* tex = nullptr; unsigned long long used = 0; };
Made g_made[24];   // a chapter's levels, the games, and those looked at before
unsigned long long g_lastMade = 0;
}  // namespace

IDirect3DTexture9* Get(IDirect3DDevice9* dev, int scene, int seed, bool day, int w, int h, float radius) {
    const unsigned long long now = GetTickCount64();
    Made* oldest = &g_made[0];
    for (Made& m : g_made) {
        if (m.tex && m.scene == scene && m.seed == seed && m.day == day && m.w == w && m.h == h) { m.used = now; return m.tex; }
        if (!m.tex) { if (oldest->tex) oldest = &m; } else if (oldest->tex && m.used < oldest->used) oldest = &m;
    }
    if (w < 8 || h < 8 || w > 4096 || h > 1024 || now - g_lastMade < 12) return nullptr;   // one a frame: each takes a few milliseconds
    std::vector<uint32_t> px;
    Paint(scene, seed, day, w, h, radius, px);
    if (oldest->tex) { oldest->tex->Release(); oldest->tex = nullptr; }
    IDirect3DTexture9* t = nullptr;
    D3DLOCKED_RECT r{};
    if (FAILED(dev->CreateTexture(UINT(w), UINT(h), 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) { g_lastMade = now; return nullptr; }
    if (FAILED(t->LockRect(0, &r, nullptr, 0))) { t->Release(); g_lastMade = now; return nullptr; }
    for (int y = 0; y < h; ++y) memcpy(static_cast<char*>(r.pBits) + y * r.Pitch, &px[size_t(y) * size_t(w)], size_t(w) * 4);
    t->UnlockRect(0);
    *oldest = { scene, seed, w, h, day, t, now };
    g_lastMade = GetTickCount64();
    return t;
}
void Release() { for (Made& m : g_made) { if (m.tex) m.tex->Release(); m = Made{}; } }
} // namespace scit::rendering::banners
