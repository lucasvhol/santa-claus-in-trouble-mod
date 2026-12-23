#include "importer/own_toys.hpp"
#include "importer/own_maker.hpp"
#include "importer/texture.hpp"
#include <array>
#include <tuple>
#include <utility>

namespace scit::importer::own {
namespace {
struct Cell { float u0, v0, u1, v1; };

// ---- the picture "toys": 8 x 8 places of 128 texels, some things take four of them -----------------------------
constexpr int kToys = 1024, kGrid = 8;
enum Place : int {
    kCapRed = 0, kCapBlue = 2, kFloe = 4, kWreathSnow = 6,                                       // rows 0 and 1, two by two
    kRed = 16, kGold, kBlue, kGreen, kCream, kPine, kBlack, kSilver,
    kGills = 24, kStem, kSnow, kIceSide, kFlame, kBrown, kSkin, kWax,
    kStarFace = 32, kTreeFace, kHeartFace, kFlakeFace, kGiftRed, kGiftGreen, kGiftBlue, kBand,
    kDrumSide = 40, kDrumTop, kFace, kCoat, kBalloonRed, kBalloonCream, kWindow, kSnowBlocks,
    kDoor = 48, kPlaster, kLit, kRope, kIron, kLogEnd, kClock, kPaper,
    kPane = 56, kCrystal
};
Cell At(int place) {
    const float s = 1.f / kGrid, x = float(place % kGrid) * s, y = float(place / kGrid) * s, w = place < 8 ? 2 * s : s, in = place < 8 ? 0.012f : 0.007f;
    return { x + in, y + in, x + w - in, y + w - in };
}
struct Col { float r, g, b; };
Col Mix(Col a, Col b, float t) { t = std::clamp(t, 0.f, 1.f); return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
Col operator*(Col a, float s) { return { a.r * s, a.g * s, a.b * s }; }
constexpr Col cRed{ 204, 30, 36 }, cDeep{ 150, 14, 24 }, cGold{ 236, 178, 54 }, cBlue{ 44, 96, 190 }, cGreen{ 34, 122, 62 }, cCream{ 246, 238, 220 }, cSnow{ 230, 237, 248 }, cIce{ 128, 182, 226 }, cBrown{ 126, 82, 46 }, cBlack{ 34, 32, 42 };

float Star5(float x, float y) {   // < 0 inside a star with five points of radius 1
    float a = std::atan2(x, -y);
    const float r = std::hypot(x, y), step = 2 * kPi / 5;
    a = std::fabs(a - step * std::round(a / step));   // 0 at a point, step/2 between two
    const float ax = 0.f, ay = 1.f, bx = 0.40f * std::sin(step / 2), by = 0.40f * std::cos(step / 2);
    const float px = r * std::sin(a), py = r * std::cos(a), ex = bx - ax, ey = by - ay;
    return ((px - ax) * ey - (py - ay) * ex) / std::hypot(ex, ey) * -1.f;
}
// One place's colour at (u, v) in 0..1, v down; g: grain in -0.5..0.5.
Col Paint(int place, float u, float v, float g) {
    const float x = 2 * u - 1, y = 2 * v - 1, r = std::hypot(x, y);
    const auto dots = [&](Col base, Col dark) {
        Col c = Mix(base, dark, Soft(0.45f, 1.f, r));
        static const float d[][3] = { { 0.03f, -0.05f, .17f }, { .42f, .12f, .13f }, { .1f, .47f, .12f }, { -.36f, .28f, .14f }, { -.42f, -.22f, .12f }, { -.02f, -.5f, .13f }, { .42f, -.38f, .11f }, { .74f, -.12f, .10f },
                                      { .62f, .48f, .11f }, { .26f, .80f, .09f }, { -.18f, .78f, .10f }, { -.62f, .58f, .10f }, { -.80f, .12f, .10f }, { -.72f, -.46f, .10f }, { -.32f, -.80f, .10f }, { .22f, -.82f, .09f }, { .70f, -.62f, .09f } };
        for (auto& q : d) { const float e = std::hypot(x - q[0], y - q[1]) + 0.02f * g; c = Mix(c, cCream, 1.f - Soft(q[2] - 0.022f, q[2] + 0.012f, e)); }
        return c;
    };
    const auto panel = [&](Col base) {   // a toy block's face: a cream edge, a thin line, the colour
        const float e = std::max(std::fabs(x), std::fabs(y));
        Col c = Mix(base, base * 0.86f, Soft(0.2f, 1.f, r));
        c = Mix(c, cGold, Soft(0.69f, 0.71f, e));
        return Mix(c, cCream, Soft(0.755f, 0.775f, e));
    };
    const auto wrap = [&](Col base, Col mark, int kind) {
        Col c = base;
        if (kind == 0) { const float s = std::fmod(u + v + 2.f, 0.25f) / 0.25f; c = Mix(c, mark, Soft(0.40f, 0.44f, s) - Soft(0.60f, 0.64f, s)); }
        else {
            const float cx = std::fmod(u * 4 + (int(v * 4) & 1 ? 0.5f : 0.f), 1.f) - 0.5f, cy = std::fmod(v * 4, 1.f) - 0.5f;
            const float d = kind == 1 ? Star5(cx / 0.34f, cy / 0.34f) * 0.34f : std::hypot(cx, cy) - 0.18f;
            c = Mix(mark, c, Soft(-0.02f, 0.03f, d));
        }
        return c;
    };
    switch (place) {
    case kCapRed: return dots(cRed, cDeep);
    case kCapBlue: return dots({ 58, 108, 214 }, { 30, 58, 150 });
    case kFloe: {   // clear ice with cracks inside a rim of snow
        float crack = 1.f;
        for (int k = 0; k < 7; ++k) {
            const float a = float(k) * 0.93f + 0.4f, d = std::fabs(x * std::sin(a) - y * std::cos(a) + 0.05f * std::sin(7 * (x * std::cos(a) + y * std::sin(a)) + float(k)) + 0.22f * std::sin(float(k) * 2.4f));
            crack = std::min(crack, Soft(0.f, 0.018f, d) * 0.6f + 0.4f + 0.6f * Soft(0.35f, 0.8f, std::fabs(x * std::cos(a) + y * std::sin(a) - 0.3f * std::sin(float(k)))));
        }
        Col c = Mix({ 226, 242, 252 }, Mix({ 120, 176, 226 }, { 92, 148, 210 }, Soft(0.f, 0.8f, r) + g * 0.8f), crack);
        const float edge = 0.70f + 0.06f * std::sin(5 * std::atan2(y, x)) + 0.04f * std::sin(11 * std::atan2(y, x) + 1.f);
        return Mix(c, cSnow, Soft(edge - 0.05f, edge + 0.05f, r));
    }
    case kWreathSnow: {
        Col c = Mix(cSnow, { 206, 220, 240 }, Soft(0.3f, 1.f, r) + 0.6f * g);
        return Mix(cGold, c, Soft(-0.02f, 0.02f, Star5(x / 0.42f, y / 0.42f) * 0.42f));
    }
    case kRed: return Mix(cRed, cDeep, 0.35f * v) * (1.f + 0.10f * g);
    case kGold: return Mix({ 252, 210, 104 }, { 190, 126, 30 }, v) * (1.f + 0.10f * g);
    case kBlue: return Mix(cBlue, { 26, 62, 140 }, 0.4f * v) * (1.f + 0.10f * g);
    case kGreen: return Mix(cGreen, { 18, 80, 42 }, 0.4f * v) * (1.f + 0.10f * g);
    case kCream: return Mix(cCream, { 222, 208, 180 }, 0.4f * v) * (1.f + 0.08f * g);
    case kPine: {   // needles: short strokes both ways from the twig in the middle
        const float s = std::sin((v * 9.f + std::fabs(x) * 1.6f) * 2 * kPi), t = std::sin((v * 23.f + std::fabs(x) * 3.1f + 2.f * g) * 2 * kPi);
        Col c = Mix({ 14, 62, 34 }, { 46, 132, 62 }, 0.5f + 0.32f * s + 0.25f * t);
        c = Mix(c, { 80, 58, 36 }, 1.f - Soft(0.02f, 0.07f, std::fabs(x)));
        return Mix(c, { 214, 232, 240 }, 0.7f * Soft(0.30f, 0.45f, g + 0.12f * t));   // a little frost
    }
    case kBlack: return cBlack * (1.f + 0.3f * g);
    case kSilver: return Mix({ 206, 214, 226 }, { 118, 128, 146 }, v) * (1.f + 0.1f * g);
    case kGills: { const float s = 0.5f + 0.5f * std::sin(u * 2 * kPi * 9); return Mix({ 236, 222, 196 }, { 178, 152, 120 }, 0.7f * s + 0.3f * v); }
    case kStem: { const float s = std::sin(u * 2 * kPi * 5 + 3 * g); return Mix({ 244, 236, 214 }, { 206, 188, 156 }, 0.45f + 0.25f * s + 0.25f * std::fabs(x)); }
    case kSnow: return Mix(cSnow, { 204, 218, 240 }, 0.35f * v - 0.5f * g);
    case kIceSide: { const float s = std::sin(u * 2 * kPi * 3 + 1.5f * std::sin(v * 5)); return Mix(Mix({ 214, 236, 250 }, { 104, 164, 220 }, Soft(0.f, 0.9f, v)), { 236, 248, 255 }, 0.35f * Soft(0.6f, 1.f, s) + 0.3f * std::max(0.f, g)); }
    case kFlame: return Mix({ 255, 244, 190 }, { 255, 132, 26 }, Soft(0.15f, 0.95f, 1.f - v) * 0.85f);
    case kBrown: return Mix(cBrown, { 90, 54, 30 }, 0.5f + 0.4f * std::sin(v * 2 * kPi * 6 + 5 * g));
    case kSkin: return Col{ 240, 196, 164 } * (1.f + 0.05f * g);
    case kWax: { const float s = std::sin(u * 2 * kPi * 2 + v * 3); return Mix({ 214, 34, 38 }, { 160, 16, 26 }, 0.4f + 0.3f * s + 0.2f * g); }
    case kStarFace: return Mix(cGold, panel(cRed), Soft(-0.03f, 0.03f, Star5(x / 0.56f, (y - 0.03f) / 0.56f) * 0.56f));
    case kTreeFace: {
        Col c = panel(cGreen);
        float in = 0.f;
        for (int k = 0; k < 3; ++k) { const float top = -0.56f + 0.27f * float(k), bot = top + 0.42f, half = (0.22f + 0.10f * float(k)) * (y - top) / 0.42f; if (y > top && y < bot) in = std::max(in, 1.f - Soft(half - 0.03f, half + 0.02f, std::fabs(x))); }
        if (y >= 0.38f && y < 0.56f && std::fabs(x) < 0.08f) in = 1.f;
        return Mix(c, cCream, in);
    }
    case kHeartFace: {
        const float px = std::fabs(x) / 0.88f, py = (0.54f - y) / 0.88f;   // how far from a heart 1.1 high that stands on its point
        const auto far2 = [&](float a, float b) { return (px - a) * (px - a) + (py - b) * (py - b); };
        const float m = 0.5f * std::max(px + py, 0.f), d = px + py > 1.f ? std::sqrt(far2(0.25f, 0.75f)) - 0.35355f : std::sqrt(std::min(far2(0.f, 1.f), far2(m, m))) * (px > py ? 1.f : -1.f);
        return Mix(cCream, panel(cBlue), Soft(-0.02f, 0.03f, d));
    }
    case kFlakeFace: {
        Col c = panel({ 232, 170, 48 });
        float a = std::atan2(y, x);
        a = std::fabs(a - kPi / 3 * std::round(a / (kPi / 3)));
        const float px = r * std::cos(a), py = r * std::sin(a);
        float d = px < 0.58f ? py - 0.035f : 1.f;
        for (float s : { 0.24f, 0.42f }) if (py < 0.17f) d = std::min(d, std::fabs((px - s) - py * 0.8f) - 0.03f);
        return Mix(cCream, c, Soft(-0.01f, 0.02f, d));
    }
    case kGiftRed: return wrap(cRed, cCream, 0);
    case kGiftGreen: return wrap(cGreen, cGold, 1);
    case kGiftBlue: return wrap(cBlue, cCream, 2);
    case kBand: {   // gold with little stars, round a bauble
        const float cx = std::fmod(u * 3, 1.f) - 0.5f;
        Col c = Mix({ 250, 206, 96 }, { 196, 134, 36 }, std::fabs(y));
        return Mix(cCream, c, Soft(-0.02f, 0.03f, Star5(cx / 0.30f, y / 0.75f) * 0.3f));
    }
    case kDrumSide: {   // the cords go up and down over the red
        const float s = std::fabs(std::fmod(u, 1.f) * 2 - 1), d = std::fabs(s - v) - 0.045f;
        return Mix(Mix({ 252, 226, 150 }, cCream, 0.4f), Mix(cRed, cDeep, 0.4f * v), Soft(-0.01f, 0.03f, d));
    }
    case kDrumTop: return Mix({ 250, 244, 228 }, { 226, 206, 168 }, Soft(0.3f, 1.f, r) + 0.3f * g);
    case kFace: {   // a nutcracker: eyes, brows, a pink nose, the moustache, big teeth
        Col c = { 242, 198, 166 };
        for (float s : { -1.f, 1.f }) {
            c = Mix(c, { 236, 130, 116 }, 0.6f * (1.f - Soft(0.10f, 0.20f, std::hypot(x - s * 0.56f, y - 0.12f))));
            c = Mix(c, { 250, 250, 250 }, 1.f - Soft(0.15f, 0.17f, std::hypot((x - s * 0.34f) * 1.1f, y + 0.22f)));
            c = Mix(c, { 40, 70, 130 }, 1.f - Soft(0.075f, 0.095f, std::hypot(x - s * 0.32f, y + 0.20f)));
            if (std::fabs(x - s * 0.36f) < 0.24f) c = Mix(c, cBlack, 1.f - Soft(0.03f, 0.05f, std::fabs(y + 0.50f - 0.10f * std::fabs(x - s * 0.36f))));
        }
        c = Mix(c, { 228, 120, 104 }, 1.f - Soft(0.09f, 0.12f, std::hypot(x, (y - 0.06f) * 0.8f)));
        const float m = y - 0.32f - 0.16f * x * x;
        if (std::fabs(x) < 0.66f) c = Mix(c, cBlack, 1.f - Soft(0.07f - 0.05f * std::fabs(x), 0.10f - 0.05f * std::fabs(x), std::fabs(m)));
        if (std::fabs(x) < 0.36f && y > 0.46f && y < 0.82f) c = std::fmod(x + 1.f, 0.18f) < 0.025f ? Col{ 120, 90, 80 } : Col{ 252, 250, 240 };
        return c;
    }
    case kCoat: {   // buttons and braid down the front
        Col c = Mix(cRed, cDeep, 0.4f * std::fabs(x));
        const float row = std::fmod(v * 4, 1.f) - 0.5f;
        if (std::fabs(x) < 0.62f) c = Mix(c, cGold, 1.f - Soft(0.05f, 0.09f, std::fabs(row)));
        for (float s : { -0.5f, 0.f, 0.5f }) c = Mix(c, { 255, 226, 130 }, 1.f - Soft(0.11f, 0.15f, std::hypot(x - s, row * 0.5f)));
        return c;
    }
    case kBalloonRed: return Mix({ 216, 40, 44 }, cDeep, Soft(0.55f, 1.f, std::fabs(x))) * (1.f + 0.06f * g);
    case kBalloonCream: return Mix({ 248, 240, 222 }, { 206, 190, 160 }, Soft(0.55f, 1.f, std::fabs(x))) * (1.f + 0.06f * g);
    case kWindow: {   // a tall lit window with a round top
        const float top = y < -0.35f ? std::hypot(x / 0.55f, (y + 0.35f) / 0.55f) : std::max(std::fabs(x) / 0.55f, y > 0.86f ? 1.2f : 0.f);
        Col glass = Mix({ 255, 226, 140 }, { 244, 150, 52 }, Soft(0.1f, 0.9f, r));
        glass = Mix(glass, { 96, 58, 34 }, std::max(1.f - Soft(0.045f, 0.065f, std::fabs(x)), 1.f - Soft(0.045f, 0.065f, std::fabs(y - 0.18f))));
        return Mix(Mix(glass, { 92, 86, 104 }, Soft(0.97f, 1.03f, top)), { 134, 128, 150 }, Soft(1.18f, 1.24f, top));
    }
    case kSnowBlocks: {
        const float row = v * 3, cx = std::fmod(u * 2 + (int(row) & 1 ? 0.5f : 0.f), 1.f), cy = std::fmod(row, 1.f);
        const float e = std::min({ cx, 1 - cx, (cy) * 0.66f, (1 - cy) * 0.66f });
        return Mix({ 160, 188, 220 }, Mix({ 236, 243, 252 }, { 208, 222, 242 }, cy * 0.7f - 0.6f * g), Soft(0.01f, 0.05f, e));
    }
    case kDoor: {
        const float s = std::fmod(u * 5, 1.f);
        Col c = Mix({ 150, 34, 34 }, { 96, 16, 22 }, 1.f - Soft(0.02f, 0.10f, std::min(s, 1 - s)));
        for (float h : { -0.6f, 0.6f }) c = Mix(c, { 58, 54, 62 }, 1.f - Soft(0.05f, 0.07f, std::fabs(y - h)));
        return Mix(c, cGold, 1.f - Soft(0.06f, 0.09f, std::hypot(x - 0.62f, y - 0.02f)));
    }
    case kPlaster: return Mix({ 236, 224, 200 }, { 204, 186, 156 }, 0.4f - 1.1f * g);
    case kLit: return { 255, 238, 176 };
    case kRope: { const float s = std::fmod(v * 6 + u, 1.f); return Mix({ 206, 170, 112 }, { 142, 104, 60 }, 1.f - Soft(0.f, 0.3f, std::min(s, 1 - s))); }
    case kIron: return Mix({ 92, 92, 106 }, { 58, 58, 70 }, v) * (1.f + 0.4f * g);
    case kClock: {   // a lit dial: twelve strokes, the quarters longer
        Col c = Mix({ 255, 244, 206 }, { 250, 214, 140 }, Soft(0.2f, 1.f, r));
        float a = std::atan2(x, -y) / (kPi / 6);
        const float near = std::round(a), off = std::fabs(a - near) * kPi / 6 * r;
        const bool quarter = (int(near) + 12) % 3 == 0;
        c = Mix(c, cBlack, (1.f - Soft(quarter ? 0.045f : 0.022f, quarter ? 0.06f : 0.036f, off)) * Soft(quarter ? 0.56f : 0.66f, quarter ? 0.58f : 0.68f, r) * (1.f - Soft(0.84f, 0.86f, r)));
        return Mix(c, cGold * 0.8f, Soft(0.90f, 0.92f, r));
    }
    case kPaper: { const float s = std::fabs(std::fmod(v * 7, 1.f) - 0.5f) * 2; return Mix(Mix({ 255, 226, 140 }, { 246, 138, 52 }, Soft(0.f, 1.f, std::fabs(y - 0.25f))), { 214, 92, 34 }, 0.30f * Soft(0.75f, 1.f, s) + 0.12f * std::max(0.f, g)); }
    case kPane: {   // a warm window with a dark frame and a cross
        const float e = std::max(std::fabs(x), std::fabs(y));
        Col c = Mix({ 255, 232, 154 }, { 246, 168, 66 }, Soft(0.f, 1.1f, r));
        c = Mix(c, { 84, 52, 34 }, std::max(1.f - Soft(0.04f, 0.06f, std::fabs(x)), 1.f - Soft(0.05f, 0.07f, std::fabs(y))));
        return Mix(c, { 84, 52, 34 }, Soft(0.86f, 0.89f, e));
    }
    case kCrystal: {   // clear ice, white at the tip and where the faces meet, deep blue below
        const float half = std::fabs(std::fmod(u * 2, 1.f) - 0.5f) * 2;
        Col c = Mix({ 226, 246, 255 }, { 74, 150, 226 }, Soft(0.f, 0.75f, v));
        c = Mix(c, { 40, 96, 190 }, Soft(0.6f, 1.f, v));
        c = Mix(c, { 240, 251, 255 }, 0.75f * Soft(0.80f, 0.98f, half));
        return Mix(c, { 220, 242, 255 }, 0.45f * Soft(0.30f, 0.5f, std::fabs(g)) + 0.22f * Soft(0.4f, 1.f, std::sin(9 * u + 14 * v)));
    }
    default: return { 128, 128, 128 };
    }
}
Picture Toys() {
    Picture p;
    p.w = p.h = kToys;
    p.px.resize(size_t(kToys) * kToys * 4);
    const int side = kToys / kGrid;
    for (int y = 0; y < kToys; ++y) for (int x = 0; x < kToys; ++x) {
        const int cx = x / side, cy = y / side;
        const bool wide = cy < 2;
        const int place = wide ? cx & ~1 : cy * kGrid + cx, w = wide ? 2 * side : side, x0 = wide ? (cx & ~1) * side : cx * side, y0 = wide ? 0 : cy * side;
        // The edges of a place are stretched a little beyond it, so that small mipmaps don't mix neighbours.
        const float in = wide ? 0.012f * kGrid / 2 : 0.007f * kGrid, k = 1.f / (1.f - 2 * in);
        const float u = std::clamp(((float(x - x0) + 0.5f) / float(w) - in) * k, 0.f, 0.9999f), v = std::clamp(((float(y - y0) + 0.5f) / float(w) - in) * k, 0.f, 0.9999f);
        const Col c = Paint(place, u, v, Grain(x * 2, y * 2) * 0.6f + Grain(x * 5 + 7, y * 5 + 3) * 0.4f - 0.5f);
        uint8_t* q = p.At(x, y);
        q[0] = uint8_t(std::clamp(c.r, 0.f, 255.f)); q[1] = uint8_t(std::clamp(c.g, 0.f, 255.f)); q[2] = uint8_t(std::clamp(c.b, 0.f, 255.f)); q[3] = 255;
    }
    return p;
}

// ---- shapes -------------------------------------------------------------------------------------------------
constexpr Cell kBrick{ 0.f, 0.f, 1.f, 1.f };                                       // the game's wall_01: repeats every 3 m
constexpr Cell kSlates{ 0.50f, 0.50f, 0.995f, 0.995f }, kPlanksUp{ 0.005f, 0.005f, 0.49f, 0.405f }, kTiles{ 0.535f, 0.005f, 0.995f, 0.405f };   // the game's houses_01
constexpr Cell kBoards{ 0.215f, 0.57f, 0.985f, 0.985f };                           // the game's wood_01: five boards along u
Cell Part(Cell c, float u0, float u1, float v0 = 0, float v1 = 1) { return { c.u0 + (c.u1 - c.u0) * u0, c.v0 + (c.v1 - c.v0) * v0, c.u0 + (c.u1 - c.u0) * u1, c.v0 + (c.v1 - c.v0) * v1 }; }

struct Shaper : Maker {
    explicit Shaper(const char* texture = "toys") { part.texture = texture; }
    uint32_t Put(V3 p, V3 n, float u, float v) {
        ModelVertex q;
        q.p = p; q.n = n; q.u = u; q.v = v;
        part.v.push_back(q);
        return uint32_t(part.v.size() - 1);
    }
    // a b
    // d c   with a normal at each corner; the picture's top at a-b
    void Quad(const V3 (&p)[4], const V3 (&n)[4], Cell c) {
        const uint32_t a = Put(p[0], n[0], c.u0, c.v0), b = Put(p[1], n[1], c.u1, c.v0), d = Put(p[2], n[2], c.u1, c.v1), e = Put(p[3], n[3], c.u0, c.v1);
        Tri(a, b, d);
        Tri(a, d, e);
    }
    void Flat(V3 a, V3 b, V3 c, V3 d, Cell cell, V3 out) {
        V3 n = Unit(Cross(Sub(b, a), Sub(d, a)));
        if (Dot(Cross(Sub(b, a), Sub(d, a)), Cross(Sub(b, a), Sub(d, a))) < 1e-10f) n = Unit(Cross(Sub(c, b), Sub(d, b)));
        if (Dot(n, out) < 0) n = Mul(n, -1.f);
        Quad({ a, b, c, d }, { n, n, n, n }, cell);
    }
    // A box with its edges cut off. `side`, `top`, `bottom`: what its faces show (u0 == u1: not drawn).
    void Box(V3 lo, V3 hi, float cut, Cell side, Cell top, Cell bottom) {
        const V3 c = Mul(Add(lo, hi), 0.5f), h = Mul(Sub(hi, lo), 0.5f);
        const V3 axis[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
        const float half[3] = { h.x, h.y, h.z };
        const auto at = [&](V3 n, V3 r, V3 d, float a, float b, float hn, float hr, float hd) { return Add(c, Add(Mul(n, hn), Add(Mul(r, a * (hr - cut)), Mul(d, b * (hd - cut))))); };
        for (int k = 0; k < 3; ++k) for (float s : { -1.f, 1.f }) {
            const Cell& q = k == 1 ? s > 0 ? top : bottom : side;
            if (q.u0 == q.u1) continue;
            const V3 n = Mul(axis[k], s), d = k == 1 ? V3{ 0, 0, -1 } : V3{ 0, 1, 0 }, r = Cross(d, n);
            const float hn = half[k], hd = k == 1 ? h.z : h.y, hr = k == 1 ? h.x : k == 0 ? h.z : h.x;
            Flat(at(n, r, d, -1, 1, hn, hr, hd), at(n, r, d, 1, 1, hn, hr, hd), at(n, r, d, 1, -1, hn, hr, hd), at(n, r, d, -1, -1, hn, hr, hd), q, n);
        }
        if (cut <= 0) return;
        // The cut edges, and a small triangle at each corner.
        for (int k = 0; k < 3; ++k) for (float a : { -1.f, 1.f }) for (float b : { -1.f, 1.f }) {
            const int i = (k + 1) % 3, j = (k + 2) % 3;
            const Cell& q = (i == 1 && a > 0) || (j == 1 && b > 0) ? top : side;
            if (q.u0 == q.u1 || ((i == 1 && a < 0) || (j == 1 && b < 0) ? bottom.u0 == bottom.u1 : false)) continue;
            const V3 ni = Mul(axis[i], a), nj = Mul(axis[j], b), along = Mul(axis[k], half[k] - cut);
            const V3 p = Add(c, Add(Mul(ni, half[i]), Mul(nj, half[j] - cut))), w = Add(c, Add(Mul(ni, half[i] - cut), Mul(nj, half[j])));
            Flat(Add(p, along), Sub(p, along), Sub(w, along), Add(w, along), Part(q, 0.02f, 0.98f, 0.02f, 0.06f), Add(ni, nj));
        }
        for (float a : { -1.f, 1.f }) for (float b : { -1.f, 1.f }) for (float d : { -1.f, 1.f }) {
            if (b < 0 && bottom.u0 == bottom.u1) continue;
            const V3 n = Unit({ a, b, d }), x = Add(c, { a * h.x, b * (h.y - cut), d * (h.z - cut) }), y = Add(c, { a * (h.x - cut), b * h.y, d * (h.z - cut) }), z = Add(c, { a * (h.x - cut), b * (h.y - cut), d * h.z });
            const Cell& q = b > 0 ? top : side;
            const uint32_t i = Put(x, n, q.u0 + 0.004f, q.v0 + 0.004f), j = Put(y, n, q.u0 + 0.008f, q.v0 + 0.004f), k = Put(z, n, q.u0 + 0.004f, q.v0 + 0.008f);
            Tri(i, j, k);
        }
    }
    // A turned shape: `line` = radius and height from the top down. The picture goes `wraps` times around and once down `rows` steps
    // (0: once over all). `map` (optional): the picture seen from straight above instead.
    struct Ring { float r, y; };
    void Turn(const std::vector<Ring>& line, V3 at, int around, Cell cell, int wraps = 1, int rows = 0, bool above = false, const std::function<float(float)>& bend = {}, float crease = 0.62f) {
        const int n = int(line.size());
        if (!rows) rows = n - 1;
        std::vector<V3> face(static_cast<size_t>(std::max(0, n - 1)));   // each step's own slope (x: outwards, y: up)
        for (int j = 0; j + 1 < n; ++j) { const float dr = line[size_t(j) + 1].r - line[size_t(j)].r, dy = line[size_t(j) + 1].y - line[size_t(j)].y; face[size_t(j)] = Unit({ -dy, dr, 0 }); }
        const auto slope = [&](int j, int from) {   // at ring j for the step `from`
            const int other = j == from ? from - 1 : from + 1;
            const V3 a = face[size_t(from)];
            if (other < 0 || other >= n - 1 || Dot(face[size_t(other)], a) < crease) return a;
            return Unit(Add(a, face[size_t(other)]));
        };
        float whole = 0;   // from above: how far along the line
        std::vector<float> far{ line[0].r };
        for (int j = 0; j + 1 < n; ++j) far.push_back(far.back() + std::hypot(line[size_t(j) + 1].r - line[size_t(j)].r, line[size_t(j) + 1].y - line[size_t(j)].y));
        whole = far.back();
        const int per = std::max(1, around / wraps);
        for (int j = 0; j + 1 < n; ++j) for (int k = 0; k < around; ++k) {
            const float a[2] = { 2 * kPi * float(k) / float(around), 2 * kPi * float(k + 1) / float(around) };
            V3 p[4], m[4];
            for (int q = 0; q < 4; ++q) {
                const float t = a[q == 1 || q == 2], grow = bend ? bend(t) : 1.f;
                const Ring& r = line[size_t(j + (q >= 2))];
                const V3 s = slope(j + (q >= 2), j);
                p[q] = Add(at, { std::cos(t) * r.r * grow, r.y, std::sin(t) * r.r * grow });
                m[q] = Unit({ std::cos(t) * s.x, s.y, std::sin(t) * s.x });
            }
            if (above) {
                const float cu = (cell.u0 + cell.u1) / 2, cv = (cell.v0 + cell.v1) / 2, hu = (cell.u1 - cell.u0) / 2, hv = (cell.v1 - cell.v0) / 2;
                uint32_t i[4];
                for (int q = 0; q < 4; ++q) { const float t = a[q == 1 || q == 2], d = far[size_t(j + (q >= 2))] / whole; i[q] = Put(p[q], m[q], cu + hu * d * std::cos(t), cv + hv * d * std::sin(t)); }
                Tri(i[0], i[1], i[2]);
                Tri(i[0], i[2], i[3]);
            } else {
                const float u0 = float(k % per) / float(per), v0 = float(j % rows) / float(rows);
                Quad(p, m, Part(cell, u0, u0 + 1.f / float(per), v0, v0 + 1.f / float(rows)));
            }
        }
    }
    void Globe(V3 at, float rx, float ry, int around, int rings, Cell cell, int wraps = 1) {
        std::vector<Ring> l;
        for (int j = 0; j <= rings; ++j) { const float t = kPi * float(j) / float(rings); l.push_back({ rx * std::sin(t), ry * std::cos(t) }); }
        Turn(l, at, around, cell, wraps, 0, false, {}, -1.f);
    }
    // A tube along points; `rough`: how far every second corner stands out (twigs of a garland).
    void Tube(const std::vector<V3>& way, float radius, int around, Cell cell, float tile, float rough = 0.f, bool closed = false, float fromTo[2] = nullptr) {
        std::vector<V3> at, dir;
        std::vector<float> d{ 0.f };
        for (size_t i = 1; i < way.size(); ++i) d.push_back(d.back() + std::sqrt(Dot(Sub(way[i], way[i - 1]), Sub(way[i], way[i - 1]))));
        const int steps = std::max(1, int(std::lround(d.back() / tile)));
        for (int i = 0; i <= steps; ++i) {
            const float s = d.back() * float(i) / float(steps);
            size_t j = 1;
            while (j + 1 < way.size() && d[j] < s) ++j;
            at.push_back(Add(way[j - 1], Mul(Sub(way[j], way[j - 1]), std::clamp((s - d[j - 1]) / std::max(1e-5f, d[j] - d[j - 1]), 0.f, 1.f))));
        }
        for (int i = 0; i <= steps; ++i) {
            const V3 a = i > 0 ? at[size_t(i) - 1] : closed ? at[size_t(steps) - 1] : at[0], b = i < steps ? at[size_t(i) + 1] : closed ? at[1] : at[size_t(steps)];
            dir.push_back(Unit(Sub(b, a)));
        }
        V3 side{ 0, 1, 0 };
        if (std::fabs(Dot(side, dir[0])) > 0.9f) side = { 1, 0, 0 };
        std::vector<std::vector<V3>> ring, normal;
        for (int i = 0; i <= steps; ++i) {
            side = Unit(Sub(side, Mul(dir[size_t(i)], Dot(side, dir[size_t(i)]))));
            const V3 up = Cross(dir[size_t(i)], side);
            const float grow = fromTo ? fromTo[0] + (fromTo[1] - fromTo[0]) * float(i) / float(steps) : 1.f;
            ring.emplace_back();
            normal.emplace_back();
            for (int k = 0; k <= around; ++k) {
                const int q = k % around, i0 = closed && i == steps ? 0 : i;
                const float a = 2 * kPi * float(q) / float(around), out = rough > 0 && ((q + i0) & 1) ? 1.f + rough * (0.75f + 0.5f * Grain(q * 37 + i0 * 11, i0 * 23)) : 1.f;
                const V3 o = Add(Mul(side, std::cos(a)), Mul(up, std::sin(a)));
                ring.back().push_back(Add(at[size_t(i)], Mul(o, radius * grow * out)));
                normal.back().push_back(o);
            }
        }
        for (int i = 0; i < steps; ++i) for (int k = 0; k < around; ++k)
            Quad({ ring[size_t(i)][size_t(k)], ring[size_t(i)][size_t(k) + 1], ring[size_t(i) + 1][size_t(k) + 1], ring[size_t(i) + 1][size_t(k)] },
                 { normal[size_t(i)][size_t(k)], normal[size_t(i)][size_t(k) + 1], normal[size_t(i) + 1][size_t(k) + 1], normal[size_t(i) + 1][size_t(k)] },
                 rough > 0 ? Part(cell, k & 1 ? 0.5f : 0.f, k & 1 ? 1.f : 0.5f) : Part(cell, float(k) / float(around), float(k + 1) / float(around)));
    }
    // Snow on something flat: over the edge and hanging down outside. edge(a) = the rim at angle a.
    void Snow(const std::function<V3(float)>& edge, float y, float high, float hang, int around, bool whole, float inner = 0.8f) {
        const Cell c = At(kSnow);
        std::vector<std::array<V3, 7>> p, n;
        for (int k = 0; k <= around; ++k) {
            const float a = 2 * kPi * float(k % around) / float(around), h = hang * (1.f + 0.55f * std::sin(3 * a + 0.4f) + 0.4f * std::sin(7 * a) + 0.25f * std::sin(11 * a + 1.f));
            const V3 e = edge(a), out = Unit(V3{ std::cos(a), 0, std::sin(a) });
            const struct { float grow, up, side, lift; } ring[7] = { { whole ? 0.f : inner, whole ? high : 0.004f, whole ? 0.f : -0.4f, 1.f }, { whole ? 0.55f : inner + 0.05f, high, 0.f, 1.f }, { 0.96f, high * 0.95f, 0.25f, 1.f }, { 1.02f, high * 0.45f, 0.9f, 0.6f },
                                                                    { 1.035f, -0.25f * h, 1.f, 0.05f }, { 1.03f, -0.8f * h, 1.f, -0.05f }, { 1.0f, -h, 0.7f, -0.7f } };
            p.emplace_back(); n.emplace_back();
            for (int j = 0; j < 7; ++j) { p.back()[size_t(j)] = Add(Mul(e, ring[j].grow), { 0, y + ring[j].up, 0 }); n.back()[size_t(j)] = Unit({ out.x * ring[j].side, ring[j].lift, out.z * ring[j].side }); }
        }
        for (size_t k = 0; k < size_t(around); ++k) for (size_t j = 0; j < 6; ++j) {
            const float u = float(k % 8) / 8.f;
            Quad({ p[k][j], p[k + 1][j], p[k + 1][j + 1], p[k][j + 1] }, { n[k][j], n[k + 1][j], n[k + 1][j + 1], n[k][j + 1] }, Part(c, u, u + 0.125f, float(j) / 6.f, float(j + 1) / 6.f));
        }
    }
    void Bow(V3 at, float size, Cell c) {   // two loops, a knot, two ends; lies with its back on -y
        for (float s : { -1.f, 1.f }) {
            std::vector<V3> loop;
            for (int i = 0; i <= 10; ++i) { const float t = 2 * kPi * float(i) / 10; loop.push_back(Add(at, { s * size * (0.55f - 0.55f * std::cos(t)), size * (0.30f + 0.28f * std::sin(t)), size * 0.10f * std::sin(t) })); }
            for (size_t i = 0; i + 1 < loop.size(); ++i) {
                const V3 w{ 0, 0, size * 0.22f }, a = loop[i], b = loop[i + 1];
                const V3 out = Unit(Sub(Mul(Add(a, b), 0.5f), Add(at, { s * size * 0.55f, size * 0.3f, 0 })));
                Flat(Sub(a, w), Sub(b, w), Add(b, w), Add(a, w), c, out);
                Flat(Sub(a, w), Sub(b, w), Add(b, w), Add(a, w), c, Mul(out, -1.f));
            }
        }
        Globe(Add(at, { 0, size * 0.25f, 0 }), size * 0.24f, size * 0.2f, 8, 5, c);
    }
    uint32_t Size() const { return uint32_t(part.v.size()); }
    // Everything put since `from`, turned a quarter and more about y and moved.
    void Move(uint32_t from, float degrees, V3 by, float scale = 1.f) {
        const float c = std::cos(degrees * kPi / 180), s = std::sin(degrees * kPi / 180);
        const auto turn = [&](V3 p) { return V3{ p.x * c - p.z * s, p.y, p.x * s + p.z * c }; };
        for (uint32_t i = from; i < part.v.size(); ++i) { auto& q = part.v[i]; q.p = Add(turn(Mul(q.p, scale)), by); q.n = turn(q.n); }
    }
};
using Rings = std::vector<Shaper::Ring>;
const Cell kNone{ 0, 0, 0, 0 };
std::string Save(std::vector<Shaper> parts) {
    std::vector<ModelPart> more;
    for (size_t i = 1; i < parts.size(); ++i) if (!parts[i].part.index.empty()) more.push_back(std::move(parts[i].part));
    return parts[0].File(std::move(more));
}
std::vector<V3> Arc(V3 a, V3 b, float sag, int n) {
    std::vector<V3> w;
    for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n); V3 p = Add(a, Mul(Sub(b, a), t)); p.y -= 4 * sag * t * (1 - t); w.push_back(p); }
    return w;
}

// ---- the pieces ---------------------------------------------------------------------------------------------
std::string Toadstool(int cap, float stem, float foot) {   // the cap's top at 0: 3.6 m across, a stem that goes `stem` m down
    Shaper m;
    m.Turn({ { 0, 0 }, { 0.5f, -0.01f }, { 0.95f, -0.06f }, { 1.3f, -0.18f }, { 1.56f, -0.38f }, { 1.74f, -0.66f }, { 1.80f, -0.92f }, { 1.76f, -1.06f } }, {}, 24, At(cap), 1, 0, true, {}, -1.f);
    m.Turn({ { 1.76f, -1.06f }, { 1.2f, -0.94f }, { 0.42f, -0.80f } }, {}, 24, At(kGills), 4, 0, false, {}, -1.f);
    Rings l{ { 0.42f, -0.8f }, { 0.40f, -1.3f }, { 0.43f, -1.9f }, { 0.50f, -2.6f }, { 0.60f, -3.4f } };
    for (float y = 3.4f; y + 4.f < stem; y += 4.f) l.push_back({ 0.6f + (foot - 0.6f) * (y + 4.f - 3.4f) / stem, -(y + 4.f) });
    if (stem <= 3.5f) l.pop_back(), l.push_back({ foot, -stem });
    m.Turn(l, {}, 12, At(kStem), 2, 1, false, {}, -1.f);
    m.Turn({ { 0.42f, -1.32f }, { 0.60f, -1.46f }, { 0.74f, -1.72f }, { 0.70f, -1.74f }, { 0.44f, -1.52f } }, {}, 12, At(kStem), 2, 0, false, {}, -1.f);   // the skirt
    return m.File();
}
std::string Troop() {   // a few small brown ones at the edge of the way, for the eye only
    Shaper m;
    const float s[4][4] = { { 0, 0, 0.24f, 0.42f }, { 0.34f, 0.12f, 0.17f, 0.28f }, { -0.20f, 0.30f, 0.14f, 0.22f }, { 0.12f, -0.30f, 0.12f, 0.18f } };
    for (auto& q : s) {
        m.Turn({ { 0, q[3] }, { q[2] * 0.6f, q[3] - q[2] * 0.12f }, { q[2] * 0.95f, q[3] - q[2] * 0.5f }, { q[2], q[3] - q[2] * 0.7f }, { 0.04f, q[3] - q[2] * 0.55f } }, { q[0], 0, q[1] }, 10, At(kBrown), 1, 0, false, {}, -1.f);
        m.Turn({ { q[2] * 0.22f, q[3] - q[2] * 0.5f }, { q[2] * 0.3f, -0.05f } }, { q[0], 0, q[1] }, 8, At(kStem));
    }
    return m.File();
}
std::string Plank() {   // a piece of a drawbridge on a post: 3 x 3 m of boards, its top at 0
    Shaper wood("wood_01"), iron;
    for (int i = 0; i < 5; ++i) {
        const float z = -1.5f + 0.6f * float(i), dy = i & 1 ? -0.015f : 0.f;
        const Cell c = Part(kBoards, 0.01f, 0.75f, 0.2f * float(i) + 0.01f, 0.2f * float(i + 1) - 0.01f);
        wood.Box({ -1.5f + 0.02f * float(i % 3), -0.22f, z + 0.015f }, { 1.5f - 0.03f * float((i + 1) % 3), dy, z + 0.585f }, 0.03f, c, c, c);
    }
    for (float x : { -0.95f, 0.95f }) {
        const Cell c = Part(kBoards, 0.f, 0.8f, 0.42f, 0.58f);
        wood.Box({ x - 0.16f, -0.52f, -1.42f }, { x + 0.16f, -0.22f, 1.42f }, 0.03f, c, c, c);
        iron.Box({ x - 0.09f, -0.02f, -1.52f }, { x + 0.09f, 0.022f, 1.52f }, 0.01f, At(kIron), At(kIron), At(kIron));
        for (int i = 0; i < 5; ++i) iron.Globe({ x, 0.02f, -1.2f + 0.6f * float(i) }, 0.055f, 0.04f, 6, 4, At(kSilver));
    }
    // The post shows the game's upright boards from the houses' picture: a part of its own.
    Shaper post("houses_01");
    for (int j = 0; j < 7; ++j) { const float y = -0.5f - 3.f * float(j); post.Box({ -0.3f, y - 3.f, -0.3f }, { 0.3f, y, 0.3f }, 0.f, Part(kPlanksUp, 0.01f, 0.29f), kNone, kNone); }
    for (int j = 0; j < 7; ++j) iron.Box({ -0.33f, -1.3f - 3.f * float(j), -0.33f }, { 0.33f, -1.12f - 3.f * float(j), 0.33f }, 0.01f, At(kIron), At(kIron), At(kIron));
    return Save({ std::move(wood), std::move(post), std::move(iron) });
}
std::string FloatingBauble(int colour) {   // 4.6 m of glass with a flat cap of snow, its top at 0; a gold band and a drop below
    Shaper glass("glass"), m;
    constexpr float kR = 2.3f, kC = -1.75f;
    Rings l;
    for (int j = 3; j <= 14; ++j) { const float t = kPi * float(j) / 14; l.push_back({ kR * std::sin(t), kR * 0.92f * std::cos(t) }); }
    const float u = (float(colour) + 0.5f) / 5.f;
    glass.Turn(l, { 0, kC, 0 }, 24, { u - 0.06f, 0.04f, u + 0.06f, 0.98f }, 2, 0, false, {}, -1.f);
    m.Turn({ { kR * 1.012f, 0.24f }, { kR * 1.03f, 0.f }, { kR * 1.012f, -0.24f } }, { 0, kC, 0 }, 24, At(kBand), 6, 0, false, {}, -1.f);
    m.Turn({ { 0.34f, 0 }, { 0.36f, -0.16f }, { 0.20f, -0.34f }, { 0.24f, -0.5f }, { 0.12f, -0.78f }, { 0, -1.1f } }, { 0, kC - kR * 0.92f + 0.06f, 0 }, 10, At(kGold), 2, 0, false, {}, -1.f);
    m.Snow([](float a) { const float r = 1.98f * (1.f + 0.03f * std::sin(5 * a)); return V3{ r * std::cos(a), 0, r * std::sin(a) }; }, -0.10f, 0.10f, 0.42f, 40, true);
    return Save({ std::move(glass), std::move(m) });
}
std::string Floe() {   // a sheet of ice, 4.3 m across with corners, its top at 0
    Shaper m;
    const auto bend = [](float a) { return 1.f + 0.07f * std::cos(3 * a + 0.5f) + 0.05f * std::cos(5 * a + 2.f) + 0.03f * std::cos(8 * a); };
    m.Turn({ { 0, 0 }, { 1.1f, 0.f }, { 1.9f, 0.f }, { 2.12f, -0.05f } }, {}, 20, At(kFloe), 1, 0, true, bend, -1.f);
    m.Turn({ { 2.12f, -0.05f }, { 2.08f, -0.45f }, { 1.6f, -1.0f }, { 0.9f, -1.6f }, { 0.f, -2.2f } }, {}, 20, At(kIceSide), 5, 2, false, bend, 0.8f);
    return m.File();
}
std::string Log(float radius, float half, santa_anim::Clip& clip) {   // lies across the way and rolls; its middle at `radius`
    Shaper bark("tree_giant_01"), cut("tree_giant_cut_01"), snow;
    constexpr int kAround = 20;
    const auto wide = [&](int k) { return radius * (0.97f + 0.05f * std::sin(float(k % kAround) * 2.1f) * std::cos(float(k % kAround) * 0.9f)); };
    const auto at = [&](int k, float x) { const float a = 2 * kPi * float(k) / kAround; return V3{ x, radius + std::cos(a) * wide(k), std::sin(a) * wide(k) }; };
    const auto out = [&](int k) { const float a = 2 * kPi * float(k) / kAround; return V3{ 0, std::cos(a), std::sin(a) }; };
    for (int k = 0; k < kAround; ++k) {
        const float u = float(k % (kAround / 2)) / float(kAround / 2);   // the bark's picture stands: along the trunk is down in it
        bark.Quad({ at(k, -half), at(k + 1, -half), at(k + 1, half), at(k, half) }, { out(k), out(k + 1), out(k + 1), out(k) }, { 0.016f + 0.666f * u, 0.05f, 0.016f + 0.666f * (u + 2.f / kAround), 0.05f + half * 0.25f });
        for (float s : { -1.f, 1.f }) {
            const V3 n{ s, 0, 0 };
            uint32_t i[3];
            const V3 p[3] = { { s * half, radius, 0 }, at(k, s * half), at(k + 1, s * half) };
            for (int q = 0; q < 3; ++q) i[q] = cut.Put(p[q], n, 0.5f + 0.48f * p[q].z / radius, 0.5f - 0.48f * (p[q].y - radius) / radius);
            cut.Tri(i[0], i[1], i[2]);
        }
    }
    for (int j = 0; j < 5; ++j) {   // sawn-off twigs, so that one sees it turn
        const float a = 1.3f * float(j) + 0.4f, x = half * (-0.72f + 0.36f * float(j));
        const V3 o{ 0, std::cos(a), std::sin(a) }, c = Add({ x, radius, 0 }, Mul(o, radius * 0.9f)), e = Add({ x, radius, 0 }, Mul(o, radius * 1.22f));
        snow.Tube({ c, e }, radius * 0.13f, 7, At(kBrown), 1.f);
        snow.Globe(e, radius * 0.135f, radius * 0.06f, 7, 4, At(kCream));
    }
    Model m;
    for (Shaper* s : { &bark, &cut, &snow }) m.parts.push_back(std::move(s->part));
    Rolling(m, { 0, radius, 0 }, 24, 1.f, clip);
    WriteOptions o;
    o.surface = 0;
    const auto name = [](const std::string& n) { return (n == "toys" ? "sc_" : "") + n; };
    o.colour = [=](const std::string& n) { return name(n) + "_c"; };
    o.shine = [=](const std::string& n) { return name(n) + "_x"; };
    return WriteCrf(m, o);
}
std::string Block(int a, int b) {   // a toy block of 3 m, its top at 0
    Shaper m;
    m.Box({ -1.5f, -3.f, -1.5f }, { 1.5f, 0.f, 1.5f }, 0.12f, At(a), At(b), At(kCream));
    return m.File();
}
std::string Gift(int paper, int ribbon, bool bow) {   // 3.9 m of present, the lid 4.2 m and flat, its top at 0
    Shaper m;
    m.Box({ -1.95f, -3.9f, -1.95f }, { 1.95f, -0.75f, 1.95f }, 0.05f, At(paper), kNone, At(paper));
    m.Box({ -2.1f, -0.85f, -2.1f }, { 2.1f, 0.f, 2.1f }, 0.06f, Part(At(paper), 0, 1, 0, 0.21f), At(paper), At(paper));
    const Cell r = At(ribbon);
    for (int k = 0; k < 4; ++k) {   // the ribbon: up each side, over the lid
        const uint32_t from = m.Size();
        m.Flat({ -0.32f, -0.75f, 1.97f }, { 0.32f, -0.75f, 1.97f }, { 0.32f, -3.9f, 1.97f }, { -0.32f, -3.9f, 1.97f }, r, { 0, 0, 1 });
        m.Flat({ -0.32f, 0.f, 2.12f }, { 0.32f, 0.f, 2.12f }, { 0.32f, -0.85f, 2.12f }, { -0.32f, -0.85f, 2.12f }, r, { 0, 0, 1 });
        m.Flat({ -0.32f, 0.02f, 0.f }, { 0.32f, 0.02f, 0.f }, { 0.32f, 0.02f, 2.12f }, { -0.32f, 0.02f, 2.12f }, r, { 0, 1, 0 });
        m.Move(from, 90.f * float(k), {});
    }
    if (bow) { m.Bow({ 0, 0.f, 0 }, 1.5f, r); const uint32_t from = m.Size(); m.Bow({ 0, 0, 0 }, 1.15f, r); m.Move(from, 90, { 0, 0.05f, 0 }); }
    return m.File();
}
std::string Drum() {   // 3.5 m across; the skin at 0 throws him up
    Shaper m;
    m.Turn({ { 0, 0 }, { 1.0f, 0.f }, { 1.66f, 0.f } }, {}, 28, At(kDrumTop), 1, 0, true);
    m.Turn({ { 1.66f, 0.f }, { 1.70f, 0.06f }, { 1.80f, 0.06f }, { 1.82f, -0.02f }, { 1.82f, -0.26f }, { 1.70f, -0.30f } }, {}, 28, At(kGold), 4, 0, false, {}, 0.4f);
    m.Turn({ { 1.70f, -0.28f }, { 1.70f, -1.62f } }, {}, 32, At(kDrumSide), 8);
    m.Turn({ { 1.70f, -1.6f }, { 1.82f, -1.64f }, { 1.82f, -1.9f }, { 1.70f, -1.94f } }, {}, 28, At(kGold), 4, 0, false, {}, 0.4f);
    for (int k = 0; k < 8; ++k) { const float a = 2 * kPi * float(k) / 8; m.Globe({ 1.78f * std::cos(a), -0.42f, 1.78f * std::sin(a) }, 0.11f, 0.11f, 7, 5, At(kGold)); }
    return m.File();
}
std::string Jack() {   // what jumps out of the box: a padded top 2.3 m square on a spring that goes 14 m down (the game's Buffer has the same body)
    Shaper m;
    m.Box({ -1.15f, -0.62f, -1.15f }, { 1.15f, 0.05f, 1.15f }, 0.14f, At(kGold), At(kStarFace), At(kRed));
    m.Turn({ { 0.62f, -0.6f }, { 0.7f, -0.75f }, { 0.62f, -0.95f }, { 0.3f, -1.0f } }, {}, 14, At(kBlue), 2, 0, false, {}, -1.f);
    std::vector<V3> spring;
    for (int i = 0; i <= 13 * 10; ++i) { const float a = 2 * kPi * float(i) / 10; spring.push_back({ 0.40f * std::cos(a), -1.f - 13.f * float(i) / 130.f, 0.40f * std::sin(a) }); }
    m.Tube(spring, 0.075f, 5, At(kSilver), 0.26f);
    m.Tube({ { 0, -0.9f, 0 }, { 0, -14.2f, 0 } }, 0.12f, 8, At(kRed), 1.4f);
    return m.File();
}
std::string JackCase() {   // the open box it comes out of: 3 m, its edge at 0
    Shaper m;
    constexpr float kH = 1.5f, kT = 0.16f;
    const int face[4] = { kStarFace, kTreeFace, kHeartFace, kFlakeFace };
    for (int k = 0; k < 4; ++k) {
        const uint32_t from = m.Size();
        m.Box({ -kH, -3.f, kH - kT }, { kH, 0.f, kH }, 0.03f, At(face[k]), At(kGold), At(kCream));
        m.Move(from, 90.f * float(k), {});
    }
    m.Flat({ -kH, -2.6f, -kH }, { kH, -2.6f, -kH }, { kH, -2.6f, kH }, { -kH, -2.6f, kH }, At(kBlack), { 0, 1, 0 });
    m.Flat({ -kH, -3.f, -kH }, { kH, -3.f, -kH }, { kH, -3.f, kH }, { -kH, -3.f, kH }, At(kCream), { 0, -1, 0 });
    return m.File();
}
std::string Nutcracker() {   // a guard of 6 m on a round stand, looking to +z
    Shaper m;
    m.Turn({ { 0, 0.5f }, { 1.45f, 0.5f }, { 1.5f, 0.42f }, { 1.5f, 0.08f }, { 1.6f, 0.f }, { 1.6f, -0.4f } }, {}, 20, At(kGreen), 2);
    for (float s : { -1.f, 1.f }) {
        m.Box({ s * 0.42f - 0.33f, 0.5f, -0.42f }, { s * 0.42f + 0.33f, 0.92f, 0.62f }, 0.08f, At(kBlack), At(kBlack), kNone);
        m.Turn({ { 0.31f, 2.35f }, { 0.33f, 1.7f }, { 0.31f, 1.68f }, { 0.36f, 1.6f }, { 0.34f, 0.9f } }, { s * 0.42f, 0, 0 }, 12, At(s < 0 ? kCream : kCream), 1);
        m.Turn({ { 0.37f, 1.62f }, { 0.35f, 0.88f } }, { s * 0.42f, 0, 0 }, 12, At(kBlack));
        // an arm: the shoulder with its fringe, the sleeve, the glove
        m.Globe({ s * 1.02f, 4.02f, 0 }, 0.36f, 0.24f, 12, 6, At(kGold));
        m.Turn({ { 0.23f, 4.0f }, { 0.25f, 3.3f }, { 0.21f, 2.7f } }, { s * 1.06f, 0, 0 }, 10, At(kRed), 1, 0, false, {}, -1.f);
        m.Turn({ { 0.26f, 2.78f }, { 0.26f, 2.6f } }, { s * 1.06f, 0, 0 }, 10, At(kGold));
        m.Globe({ s * 1.06f, 2.46f, 0.02f }, 0.21f, 0.24f, 10, 6, At(kCream));
    }
    // the coat: a skirt, a belt, the chest with buttons in front
    m.Turn({ { 0.80f, 2.75f }, { 0.92f, 2.1f }, { 0.84f, 2.08f } }, {}, 18, At(kRed), 2);
    m.Turn({ { 0.83f, 2.9f }, { 0.84f, 2.68f } }, {}, 18, At(kBlack), 2);
    m.Turn({ { 0.45f, 4.28f }, { 0.80f, 4.12f }, { 0.90f, 3.7f }, { 0.80f, 2.88f } }, {}, 18, At(kRed), 2, 0, false, {}, -1.f);
    for (int k = 0; k < 6; ++k) {   // the front's picture lies just over the chest
        const float a0 = kPi / 2 + 0.62f - 1.24f * float(k) / 6, a1 = kPi / 2 + 0.62f - 1.24f * float(k + 1) / 6;
        const auto p = [&](float a, float r, float y) { return V3{ r * std::cos(a), y, r * std::sin(a) }; };
        const V3 n0{ std::cos(a0), 0, std::sin(a0) }, n1{ std::cos(a1), 0, std::sin(a1) };
        m.Quad({ p(a0, 0.86f, 4.05f), p(a1, 0.86f, 4.05f), p(a1, 0.92f, 3.7f), p(a0, 0.92f, 3.7f) }, { n0, n1, n1, n0 }, Part(At(kCoat), float(k) / 6, float(k + 1) / 6, 0, 0.3f));
        m.Quad({ p(a0, 0.92f, 3.7f), p(a1, 0.92f, 3.7f), p(a1, 0.825f, 2.92f), p(a0, 0.825f, 2.92f) }, { n0, n1, n1, n0 }, Part(At(kCoat), float(k) / 6, float(k + 1) / 6, 0.3f, 1));
        m.Quad({ p(a0, 0.625f, 5.18f), p(a1, 0.625f, 5.18f), p(a1, 0.625f, 4.3f), p(a0, 0.625f, 4.3f) }, { n0, n1, n1, n0 }, Part(At(kFace), float(k) / 6, float(k + 1) / 6));
    }
    m.Turn({ { 0.5f, 5.25f }, { 0.60f, 5.16f }, { 0.61f, 4.4f }, { 0.45f, 4.22f } }, {}, 18, At(kSkin), 2, 0, false, {}, -1.f);
    m.Turn({ { 0.66f, 5.14f }, { 0.70f, 4.5f }, { 0.62f, 4.42f } }, {}, 18, At(kSnow), 2, 0, false, [](float a) { return std::sin(a) > 0.45f ? 0.80f : 1.f; });   // white hair behind
    {   // the beard: a wedge below the mouth
        const V3 a{ -0.34f, 4.36f, 0.58f }, b{ 0.34f, 4.36f, 0.58f }, c{ 0.12f, 3.72f, 1.02f }, d{ -0.12f, 3.72f, 1.02f };
        m.Flat(a, b, c, d, At(kSnow), { 0, 0, 1 });
        m.Flat({ -0.34f, 4.36f, 0.58f }, { -0.12f, 3.72f, 1.02f }, { -0.10f, 3.8f, 0.7f }, { -0.30f, 4.3f, 0.4f }, At(kSnow), { -1, 0, 0 });
        m.Flat({ 0.34f, 4.36f, 0.58f }, { 0.12f, 3.72f, 1.02f }, { 0.10f, 3.8f, 0.7f }, { 0.30f, 4.3f, 0.4f }, At(kSnow), { 1, 0, 0 });
    }
    m.Turn({ { 0, 6.55f }, { 0.66f, 6.55f }, { 0.72f, 6.5f }, { 0.68f, 5.9f }, { 0.66f, 5.35f } }, {}, 18, At(kBlack), 2, 0, false, {}, 0.5f);   // the tall hat
    m.Turn({ { 0.69f, 5.42f }, { 0.70f, 5.36f }, { 0.70f, 5.18f }, { 0.68f, 5.12f } }, {}, 18, At(kGold), 4);
    { std::vector<V3> pl{ { 0, 5.5f, 0.7f }, { 0, 6.3f, 0.78f }, { 0, 6.9f, 0.72f } }; m.Tube(pl, 0.12f, 6, At(kRed), 0.2f, 0.5f); }
    m.Snow([](float a) { return V3{ 0.71f * std::cos(a), 0, 0.71f * std::sin(a) }; }, 6.53f, 0.08f, 0.10f, 24, true);
    return m.File();
}
std::string Airship() {   // a deck of 4.4 m, its boards at 0, under a striped balloon that lies along z
    Shaper m, wood("wood_01"), hull("houses_01");
    wood.Flat({ -2.2f, 0, -2.2f }, { -2.2f, 0, 2.2f }, { 2.2f, 0, 2.2f }, { 2.2f, 0, -2.2f }, kBoards, { 0, 1, 0 });
    for (int k = 0; k < 4; ++k) {
        const uint32_t from = hull.Size();
        hull.Flat({ -2.3f, 0.12f, 2.3f }, { 2.3f, 0.12f, 2.3f }, { 1.5f, -1.5f, 1.5f }, { -1.5f, -1.5f, 1.5f }, kPlanksUp, { 0, -0.2f, 1 });
        hull.Move(from, 90.f * float(k), {});
        const uint32_t f2 = m.Size();
        m.Box({ -2.34f, 0.02f, 2.18f }, { 2.34f, 0.16f, 2.36f }, 0.02f, At(kGold), At(kGold), At(kGold));
        m.Turn({ { 0.09f, 0.95f }, { 0.09f, 0.f } }, { 2.2f, 0, 2.2f }, 8, At(kGold));
        m.Globe({ 2.2f, 1.02f, 2.2f }, 0.14f, 0.14f, 8, 6, At(kGold));
        m.Tube({ { 2.2f, 0.95f, 2.2f }, { 1.75f, 6.6f, 2.0f } }, 0.045f, 5, At(kRope), 0.9f);
        m.Tube(Arc({ -2.2f, 0.9f, 2.2f }, { 2.2f, 0.9f, 2.2f }, 0.22f, 8), 0.035f, 5, At(kRope), 0.6f);
        m.Move(f2, 90.f * float(k), {});
    }
    hull.Flat({ -1.5f, -1.5f, -1.5f }, { 1.5f, -1.5f, -1.5f }, { 1.5f, -1.5f, 1.5f }, { -1.5f, -1.5f, 1.5f }, kPlanksUp, { 0, -1, 0 });
    // the balloon: sixteen strips from tip to tip, red and cream in turn
    constexpr int kStrips = 16, kRings = 14;
    constexpr float kY = 8.6f, kA = 2.7f, kL = 5.2f;
    const auto at = [&](int k, int j) { const float a = 2 * kPi * float(k) / kStrips, t = kPi * float(j) / kRings; return V3{ kA * std::sin(t) * std::cos(a), kY + kA * std::sin(t) * std::sin(a), kL * std::cos(t) }; };
    const auto up = [&](V3 p) { return Unit({ p.x / (kA * kA), (p.y - kY) / (kA * kA), p.z / (kL * kL) }); };
    for (int k = 0; k < kStrips; ++k) for (int j = 0; j < kRings; ++j) {
        const V3 p[4] = { at(k, j), at(k + 1, j), at(k + 1, j + 1), at(k, j + 1) };
        m.Quad({ p[0], p[1], p[2], p[3] }, { up(p[0]), up(p[1]), up(p[2]), up(p[3]) }, Part(At((k / 2) & 1 ? kBalloonCream : kBalloonRed), k & 1 ? 0.5f : 0.f, k & 1 ? 1.f : 0.5f, float(j) / kRings, float(j + 1) / kRings));
    }
    for (float z : { -2.0f, 2.0f }) {   // two gold hoops
        const float r = kA * std::sqrt(1 - z * z / (kL * kL)) + 0.03f;
        std::vector<V3> hoop;
        for (int i = 0; i <= 24; ++i) { const float a = 2 * kPi * float(i) / 24; hoop.push_back({ r * std::cos(a), kY + r * std::sin(a), z }); }
        m.Tube(hoop, 0.08f, 6, At(kGold), 0.7f, 0, true);
    }
    for (int k = 0; k < 4; ++k) {   // four fins at the stern
        const float a = kPi / 4 + kPi / 2 * float(k), c = std::cos(a), s = std::sin(a);
        const auto fin = [&](float r, float z, float w) { return V3{ r * c - w * s, kY + r * s + w * c, z }; };
        for (float w : { -0.05f, 0.05f }) m.Flat(fin(1.2f, -3.6f, w), fin(2.5f, -4.8f, w), fin(2.5f, -6.0f, w), fin(0.3f, -5.2f, w), At(kGreen), { -s * w, c * w, 0 });
    }
    m.Globe({ 0, kY, kL }, 0.24f, 0.24f, 10, 7, At(kGold));
    m.Tube({ { 0, 5.95f, 0 }, { 0, 5.3f, 0 } }, 0.05f, 5, At(kRope), 0.6f);   // a lantern under it
    m.Turn({ { 0.05f, 5.35f }, { 0.30f, 5.2f }, { 0.26f, 5.16f }, { 0.22f, 4.8f }, { 0.12f, 4.7f }, { 0, 4.7f } }, {}, 8, At(kLit), 1);
    return Save({ std::move(m), std::move(wood), std::move(hull) });
}

void Bricks(Shaper& w, float r, float from, float to, int wraps) {   // a round wall, the game's stones 3 m to a picture
    Rings l;
    for (float y = from; y > to + 0.01f; y -= 3.f) l.push_back({ r, y });
    l.push_back({ r, to });
    w.Turn(l, {}, wraps * 4, kBrick, wraps, 1, false, {}, -1.f);
}
std::string Tower(bool roof) {   // a round tower; 0 = its walk, 30 m down
    Shaper wall("wall_01"), top("houses_01"), m;
    constexpr float kR = 3.4f, kOut = 4.0f;
    Bricks(wall, kR, -1.5f, -31.5f, 7);
    wall.Turn({ { kOut, 0.55f }, { kOut, -0.7f }, { kR, -1.6f } }, {}, 32, kBrick, 8, 0, false, {}, 0.9f);
    wall.Turn({ { 0, -0.02f }, { kOut - 0.5f, -0.02f } }, {}, 32, kBrick, 1, 0, true);
    wall.Turn({ { kOut - 0.5f, 0.55f }, { kOut, 0.55f } }, {}, 32, Part(kBrick, 0, 1, 0, 0.1f), 8);
    for (int k = 0; k < 10; ++k) {   // the teeth
        const float a = 2 * kPi * float(k) / 10;
        const uint32_t f = wall.Size();
        wall.Box({ -0.62f, 0.5f, -0.25f }, { 0.62f, 1.45f, 0.25f }, 0.f, Part(kBrick, 0.02f, 0.44f, 0.f, 0.32f), Part(kBrick, 0.02f, 0.44f, 0.f, 0.16f), kNone);
        const V3 to{ (kOut - 0.25f) * std::cos(a), 0, (kOut - 0.25f) * std::sin(a) };
        wall.Move(f, a * 180 / kPi - 90.f, to);
        const uint32_t g = m.Size();
        m.Box({ -0.68f, 1.42f, -0.31f }, { 0.68f, 1.58f, 0.31f }, 0.06f, At(kSnow), At(kSnow), At(kSnow));
        m.Move(g, a * 180 / kPi - 90.f, to);
    }
    const auto window = [&](float y, float deg, float r, float size) {   // a lit window on the wall
        const uint32_t f = m.Size();
        m.Flat({ -size, 2 * size, r }, { size, 2 * size, r }, { size, 0, r }, { -size, 0, r }, At(kWindow), { 0, 0, 1 });
        m.Box({ -size * 1.15f, -0.14f, r - 0.1f }, { size * 1.15f, 0.f, r + 0.22f }, 0.03f, At(kSnow), At(kSnow), At(kSnow));
        m.Move(f, deg, { 0, y, 0 });
    };
    for (int k = 0; k < 4; ++k) { window(-6.5f, 90.f * float(k), kR + 0.03f, 0.75f); window(-14.5f, 90.f * float(k) + 45.f, kR + 0.03f, 0.75f); }
    if (roof) {
        Rings neck;
        for (float y : { 5.f, 2.f, 0.f }) neck.push_back({ 2.5f, y });
        wall.Turn(neck, {}, 20, kBrick, 5, 1, false, {}, -1.f);
        for (int k = 0; k < 4; ++k) window(2.1f, 90.f * float(k) + 45.f, 2.53f, 0.6f);
        top.Turn({ { 0.f, 13.f }, { 0.85f, 10.6f }, { 1.75f, 8.1f }, { 2.6f, 5.9f }, { 3.25f, 4.7f } }, {}, 20, kSlates, 5, 2, false, {}, -1.f);
        top.Turn({ { 3.25f, 4.7f }, { 2.5f, 4.9f } }, {}, 20, Part(kPlanksUp, 0, 1, 0, 0.2f), 5);
        m.Snow([](float a) { const float r = 3.3f; return V3{ r * std::cos(a), 0, r * std::sin(a) }; }, 4.7f, 0.10f, 0.30f, 40, false, 0.80f);
        m.Turn({ { 0, 13.6f }, { 0.3f, 13.1f }, { 0.55f, 12.0f }, { 0.75f, 11.0f }, { 0.72f, 10.8f } }, {}, 12, At(kSnow), 2, 0, false, [](float a) { return 1.f + 0.12f * std::sin(4 * a); }, -1.f);
        m.Globe({ 0, 13.9f, 0 }, 0.34f, 0.34f, 10, 7, At(kGold));
        m.Tube({ { 0, 14.f, 0 }, { 0, 16.6f, 0 } }, 0.05f, 6, At(kGold), 1.f);
        for (int i = 0; i < 4; ++i) {   // a pennant in the wind
            const auto p = [&](int k, float s) { const float t = float(k) / 4; return V3{ 0.05f + 2.2f * t, 16.0f + s * 0.45f * (1 - t), 0.22f * std::sin(5 * t) }; };
            for (float s : { -1.f, 1.f }) m.Flat(p(i, 1), p(i + 1, 1), p(i + 1, -1), p(i, -1), At(kRed), { 0, 0, s });
        }
    }
    return Save({ std::move(wall), std::move(m), std::move(top) });
}
std::string CastleWall() {   // 9 m of wall along x, 2 m thick; 0 = its walk, 30 m down; teeth to both sides
    Shaper wall("wall_01"), m;
    for (int j = 0; j < 10; ++j) for (int i = 0; i < 3; ++i) for (float s : { -1.f, 1.f }) {
        const float x = -4.5f + 3.f * float(i), y = -3.f * float(j);
        wall.Flat({ x, y, s }, { x + 3, y, s }, { x + 3, y - 3, s }, { x, y - 3, s }, kBrick, { 0, 0, s });
    }
    for (float s : { -1.f, 1.f }) wall.Flat({ s * 4.5f, 0, -1 }, { s * 4.5f, 0, 1 }, { s * 4.5f, -30, 1 }, { s * 4.5f, -30, -1 }, Part(kBrick, 0, 0.6f), { s, 0, 0 });
    wall.Flat({ -4.5f, 0, -1 }, { 4.5f, 0, -1 }, { 4.5f, 0, 1 }, { -4.5f, 0, 1 }, Part(kBrick, 0, 1, 0, 0.7f), { 0, 1, 0 });
    for (float s : { -1.f, 1.f }) {
        wall.Box({ -4.5f, -0.35f, s * 1.0f - 0.22f }, { 4.5f, 0.55f, s * 1.0f + 0.22f }, 0.f, Part(kBrick, 0, 1, 0, 0.3f), Part(kBrick, 0, 1, 0, 0.1f), Part(kBrick, 0, 1, 0, 0.1f));
        for (int i = 0; i < 5; ++i) {
            const float x = -3.6f + 1.8f * float(i);
            wall.Box({ x - 0.5f, 0.5f, s - 0.22f }, { x + 0.5f, 1.4f, s + 0.22f }, 0.f, Part(kBrick, 0.02f, 0.36f, 0, 0.3f), Part(kBrick, 0.02f, 0.36f, 0, 0.15f), kNone);
            m.Box({ x - 0.56f, 1.37f, s - 0.28f }, { x + 0.56f, 1.52f, s + 0.28f }, 0.06f, At(kSnow), At(kSnow), At(kSnow));
        }
    }
    m.Flat({ -4.5f, 0.03f, -0.78f }, { 4.5f, 0.03f, -0.78f }, { 4.5f, 0.03f, 0.78f }, { -4.5f, 0.03f, 0.78f }, At(kSnow), { 0, 1, 0 });
    for (float x : { -2.7f, 0.f, 2.7f }) for (float s : { -1.f, 1.f }) {
        m.Flat({ x - s * 0.55f, -4.2f, s * 1.03f }, { x + s * 0.55f, -4.2f, s * 1.03f }, { x + s * 0.55f, -6.4f, s * 1.03f }, { x - s * 0.55f, -6.4f, s * 1.03f }, At(kWindow), { 0, 0, s });
        m.Box({ x - 0.66f, -6.55f, s * 1.1f - 0.16f }, { x + 0.66f, -6.4f, s * 1.1f + 0.16f }, 0.03f, At(kSnow), At(kSnow), At(kSnow));
    }
    // v120: walls in a row stand 8 m apart and overlap by a metre, in one plane: their stones flickered through each other. Now a wall is
    // 5 cm thinner and 3 cm lower at its far end, so that of two that overlap one always lies behind the other.
    for (Shaper* s : { &wall, &m }) for (auto& v : s->part.v) { const float t = (v.p.x + 4.5f) / 9.f; v.p.z *= 1.f - 0.026f * t; if (v.p.y > -29.f) v.p.y -= 0.03f * t; }
    return Save({ std::move(wall), std::move(m) });
}
std::string Parapet() {   // stands at a tile's edge on its -z side, as the game's fence does: 0.6 m with two teeth to 1.3 m
    Shaper wall("wall_01"), m;
    wall.Box({ -1.5f, -0.05f, -1.5f }, { 1.5f, 0.6f, -1.06f }, 0.f, Part(kBrick, 0, 1, 0.02f, 0.24f), Part(kBrick, 0, 1, 0, 0.14f), kNone);
    for (float x : { -0.8f, 0.8f }) {
        wall.Box({ x - 0.45f, 0.55f, -1.5f }, { x + 0.45f, 1.25f, -1.06f }, 0.f, Part(kBrick, 0.03f, 0.33f, 0.24f, 0.48f), kNone, kNone);
        m.Box({ x - 0.52f, 1.2f, -1.56f }, { x + 0.52f, 1.36f, -1.0f }, 0.06f, At(kSnow), At(kSnow), At(kSnow));
    }
    return Save({ std::move(wall), std::move(m) });
}
std::string SnowFort() {   // a wall of snow to hide behind: 3.2 m wide, 1.5 m high
    Shaper m;
    m.Box({ -1.6f, -0.1f, -0.45f }, { 1.6f, 1.05f, 0.45f }, 0.07f, At(kSnowBlocks), At(kSnow), kNone);
    m.Box({ -1.45f, 1.0f, -0.38f }, { -0.35f, 1.5f, 0.38f }, 0.08f, Part(At(kSnowBlocks), 0, 0.5f, 0, 0.34f), At(kSnow), kNone);
    m.Box({ 0.35f, 1.0f, -0.38f }, { 1.45f, 1.5f, 0.38f }, 0.08f, Part(At(kSnowBlocks), 0, 0.5f, 0, 0.34f), At(kSnow), kNone);
    m.Globe({ 0, 1.13f, 0 }, 0.17f, 0.16f, 9, 6, At(kSnow));
    m.Globe({ -1.72f, 0.12f, 0.25f }, 0.24f, 0.22f, 9, 6, At(kSnow));
    m.Globe({ 1.75f, 0.10f, -0.2f }, 0.2f, 0.18f, 9, 6, At(kSnow));
    return m.File();
}
std::string Candle(bool tall) {   // on the floor 3 m high; the tall one stands beside the way, 6 m over it and 20 m down
    Shaper m;
    const float r = tall ? 0.62f : 0.34f, top = tall ? 6.f : 2.9f, low = tall ? -20.f : -0.2f;
    Rings l;
    for (float y = top - 0.1f; y > low; y -= tall ? 3.f : 1.5f) l.push_back({ r * (1.f + 0.02f * (top - y)), y });
    l.push_back({ r * (1.f + 0.02f * (top - low)), low });
    m.Turn(l, {}, 16, At(kWax), 2, 1, false, {}, -1.f);
    m.Turn({ { 0, top - 0.10f }, { r * 0.7f, top - 0.06f }, { r * 0.95f, top + 0.04f }, { r * 1.08f, top - 0.06f }, { r * 1.1f, top - 0.3f }, { r * 1.0f, top - 0.5f } }, {}, 16, At(kCream), 2, 0, false, [](float a) { return 1.f + 0.05f * std::sin(3 * a); }, -1.f);
    for (int k = 0; k < 6; ++k) {   // wax that ran down
        const float a = 2 * kPi * float(k) / 6 + 0.3f, h = (tall ? 1.6f : 0.8f) * (0.6f + 0.7f * Grain(k * 31, 7));
        const V3 p{ r * 1.03f * std::cos(a), 0, r * 1.03f * std::sin(a) };
        m.Tube({ Add(p, { 0, top - 0.2f, 0 }), Add(p, { 0, top - 0.2f - h, 0 }) }, r * 0.17f, 6, At(kCream), h);
        m.Globe(Add(p, { 0, top - 0.2f - h, 0 }), r * 0.2f, r * 0.26f, 6, 5, At(kCream));
    }
    const float f = tall ? 1.7f : 1.f;
    m.Tube({ { 0, top - 0.1f, 0 }, { 0.02f, top + 0.16f * f, 0 } }, 0.035f * f, 5, At(kBlack), 0.3f);
    m.Turn({ { 0, top + 0.80f * f }, { 0.05f * f, top + 0.66f * f }, { 0.12f * f, top + 0.46f * f }, { 0.155f * f, top + 0.30f * f }, { 0.13f * f, top + 0.17f * f }, { 0.05f * f, top + 0.09f * f } }, {}, 10, At(kFlame), 1, 0, false, {}, -1.f);
    if (!tall) { Maker mound; mound.Mound(0, 0, 0.72f, 0.22f, 9); mound.part.texture = "candy"; return m.File({ std::move(mound.part) }); }
    for (float y : { 1.4f, -4.f }) m.Turn({ { r * 1.05f, y + 0.22f }, { r * 1.22f, y + 0.16f }, { r * 1.22f, y - 0.16f }, { r * 1.05f, y - 0.22f } }, {}, 16, At(kGold), 2, 0, false, {}, 0.5f);
    return m.File();
}
void Hang(Shaper& m, const std::vector<V3>& way, float radius, float every, int first) {   // lights and baubles along a garland
    static const int kinds[5] = { kLit, kRed, kLit, kGold, kBlue };
    float next = every * 0.5f, d = 0;
    int k = first;
    for (size_t i = 1; i < way.size(); ++i) {
        const V3 s = Sub(way[i], way[i - 1]);
        const float l = std::sqrt(Dot(s, s));
        for (; next <= d + l; next += every, ++k) {
            const V3 p = Add(way[i - 1], Mul(s, (next - d) / l));
            const bool lit = kinds[k % 5] == kLit;
            const V3 out = Unit(Add(Cross(Unit(s), { 0, 1, 0 }), { 0, lit ? 0.5f : -0.5f, 0 }));
            m.Globe(Add(p, Mul(out, (k & 1 ? 1.f : -1.f) * radius * 1.15f)), lit ? 0.085f : 0.15f, lit ? 0.085f : 0.15f, 8, 6, At(kinds[k % 5]));
        }
        d += l;
    }
}
std::string GarlandWay() {   // 3 m of a hanging bridge along x: boards between two garlands, its top at 0
    Shaper m, wood("wood_01");
    for (int i = 0; i < 6; ++i) {
        const float x = -1.5f + 0.5f * float(i);
        const Cell c = Part(kBoards, 0.05f + 0.1f * float(i % 4), 0.4f + 0.1f * float(i % 4), 0.2f * float(i % 5) + 0.01f, 0.2f * float(i % 5) + 0.19f);
        const uint32_t from = wood.Size();
        wood.Box({ -0.78f, -0.14f, -0.22f }, { 0.78f, i & 1 ? -0.01f : 0.f, 0.22f }, 0.02f, c, c, c);
        wood.Move(from, 90, { x + 0.25f, 0, 0 });
    }
    for (float s : { -1.f, 1.f }) {
        const std::vector<V3> w{ { -1.5f, -0.02f, s * 0.92f }, { 1.5f, -0.02f, s * 0.92f } };
        m.Tube(w, 0.17f, 8, At(kPine), 0.25f, 0.55f);
        Hang(m, w, 0.2f, 0.6f, s > 0 ? 0 : 2);
    }
    return Save({ std::move(m), std::move(wood) });
}
std::string Wreath() {   // lies flat, 4.4 m across: snow inside a ring of fir, four candles and a bow; its top at 0
    Shaper m;
    m.Turn({ { 0, 0 }, { 0.9f, 0.f }, { 1.62f, -0.02f } }, {}, 24, At(kWreathSnow), 1, 0, true);
    m.Turn({ { 1.6f, -0.05f }, { 1.5f, -0.4f }, { 0, -0.5f } }, {}, 24, At(kBrown), 4);
    std::vector<V3> ring;
    for (int i = 0; i <= 48; ++i) { const float a = 2 * kPi * float(i) / 48; ring.push_back({ 1.80f * std::cos(a), -0.12f, 1.80f * std::sin(a) }); }
    m.Tube(ring, 0.33f, 10, At(kPine), 0.235f, 0.42f, true);
    Hang(m, ring, 0.36f, 0.70f, 0);
    const uint32_t b = m.Size();
    m.Bow({ 0, 0, 0 }, 0.95f, At(kRed));
    m.Move(b, 0, { 0, -0.05f, 2.05f });
    return m.File();
}
std::string GarlandBow() {   // hangs between two places 9 m apart, 1.5 m deep
    Shaper m;
    const auto w = Arc({ -4.5f, 0, 0 }, { 4.5f, 0, 0 }, 1.5f, 24);
    m.Tube(w, 0.17f, 8, At(kPine), 0.27f, 0.55f);
    Hang(m, w, 0.22f, 0.55f, 0);
    return m.File();
}
std::string Sleigh() {   // 3.4 m long, looking to +x, with a sack and presents
    Shaper m;
    const std::vector<std::pair<float, float>> side{ { -1.45f, 1.62f }, { -1.62f, 1.0f }, { -1.30f, 0.42f }, { -0.4f, 0.36f }, { 0.7f, 0.36f }, { 1.25f, 0.55f }, { 1.55f, 1.05f }, { 1.50f, 1.28f }, { 1.05f, 1.02f }, { 0.4f, 0.86f }, { -0.45f, 0.98f }, { -1.0f, 1.42f } };
    const int n = int(side.size());
    for (float s : { -1.f, 1.f }) {
        const float z = s * 0.72f;
        for (int i = 1; i + 1 < n; ++i) {
            uint32_t q[3];
            const std::pair<float, float> t[3] = { { -0.2f, 0.6f }, side[size_t(i)], side[size_t(i + 1)] };
            for (int k = 0; k < 3; ++k) q[k] = m.Put({ t[k].first, t[k].second, z }, { 0, 0, s }, At(kRed).u0 + 0.05f + 0.02f * t[k].first, At(kRed).v0 + 0.03f + 0.02f * t[k].second);
            m.Tri(q[0], q[1], q[2]);
        }
        { uint32_t q[3]; const std::pair<float, float> t[3] = { { -0.2f, 0.6f }, side[0], side[1] }; for (int k = 0; k < 3; ++k) q[k] = m.Put({ t[k].first, t[k].second, z }, { 0, 0, s }, At(kRed).u0 + 0.05f, At(kRed).v0 + 0.05f); m.Tri(q[0], q[1], q[2]); }
        { uint32_t q[3]; const std::pair<float, float> t[3] = { { -0.2f, 0.6f }, side[size_t(n) - 1], side[0] }; for (int k = 0; k < 3; ++k) q[k] = m.Put({ t[k].first, t[k].second, z }, { 0, 0, s }, At(kRed).u0 + 0.05f, At(kRed).v0 + 0.05f); m.Tri(q[0], q[1], q[2]); }
        std::vector<V3> rim;
        for (int i = 0; i <= n; ++i) rim.push_back({ side[size_t(i % n)].first, side[size_t(i % n)].second, z });
        m.Tube(rim, 0.05f, 6, At(kGold), 0.25f, 0, true);
        const float x = s * 0.62f;
        m.Tube({ { -1.75f, 0.10f, x }, { -1.5f, 0.03f, x }, { 1.2f, 0.03f, x }, { 1.7f, 0.14f, x }, { 1.95f, 0.45f, x }, { 1.88f, 0.78f, x }, { 1.62f, 0.80f, x } }, 0.055f, 6, At(kGold), 0.25f);
        for (float p : { -0.9f, 0.1f, 0.95f }) m.Tube({ { p, 0.03f, x }, { p, 0.45f, x } }, 0.045f, 6, At(kGold), 0.4f);
    }
    for (int i = 0; i + 1 < 8; ++i) {   // the shell from the back, along the bottom, to the bow
        const V3 a{ side[size_t(i)].first, side[size_t(i)].second, -0.72f }, b{ side[size_t(i + 1)].first, side[size_t(i + 1)].second, -0.72f };
        const V3 mid = Mul(Add(a, b), 0.5f), out = Sub(mid, { -0.1f, 0.95f, -0.72f });
        const V3 w{ 0, 0, 1.44f };
        m.Flat(a, b, Add(b, w), Add(a, w), At(kRed), out);
        m.Flat(a, b, Add(b, w), Add(a, w), At(kBrown), Mul(out, -1.f));
    }
    m.Box({ -0.55f, 0.6f, -0.68f }, { -0.15f, 0.92f, 0.68f }, 0.05f, At(kGreen), At(kGreen), kNone);
    m.Turn({ { 0.0f, 1.9f }, { 0.12f, 1.82f }, { 0.10f, 1.66f }, { 0.34f, 1.5f }, { 0.52f, 1.15f }, { 0.50f, 0.72f }, { 0.4f, 0.5f } }, { -1.0f, 0, 0 }, 12, At(kBrown), 2, 0, false, {}, -1.f);
    for (auto& [x, z, s, p] : std::vector<std::tuple<float, float, float, int>>{ { 0.35f, 0.25f, 0.27f, kGiftGreen }, { 0.75f, -0.2f, 0.24f, kGiftBlue }, { 0.3f, -0.36f, 0.2f, kGiftRed } }) {
        m.Box({ x - s, 0.5f, z - s }, { x + s, 0.5f + 2 * s, z + s }, 0.02f, At(p), At(p), kNone);
        m.Bow({ x, 0.5f + 2 * s, z }, s * 0.7f, At(kGold));
    }
    return m.File();
}
void Spear(Shaper& m, V3 tip, float r, float high, float lean) {   // an icicle: its tip at `tip`, widening upwards in rings
    Rings l;
    for (int j = 7; j >= 0; --j) { const float f = float(j) / 7; l.push_back({ std::max(0.006f, r * std::pow(f, 0.85f) * (1.f + 0.13f * std::sin(f * 21.f))), high * f }); }
    const uint32_t from = m.Size();
    m.Turn(l, {}, 9, { At(kIceSide).u0, At(kIceSide).v1, At(kIceSide).u1, At(kIceSide).v0 }, 3, 0, false, [](float a) { return 1.f + 0.10f * std::sin(3 * a); }, -1.f);
    for (uint32_t i = from; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p.x += lean * q.p.y; q.p = Add(q.p, tip); }
}
std::string Icicle(bool alone) {   // alone: the one that comes down, 5 m with its tip at 0; else a row that hangs from 0
    Shaper m;
    if (alone) {
        Spear(m, {}, 0.55f, 5.f, 0);
        Spear(m, { 0.42f, 1.3f, 0.2f }, 0.30f, 3.7f, 0);
        Spear(m, { -0.40f, 1.7f, 0.12f }, 0.28f, 3.3f, 0);
        Spear(m, { 0.05f, 1.5f, -0.45f }, 0.30f, 3.5f, 0);
        m.Turn({ { 0, 5.35f }, { 0.6f, 5.25f }, { 0.95f, 5.0f }, { 0.8f, 4.8f }, { 0.3f, 4.75f } }, {}, 12, At(kSnow), 2, 0, false, {}, -1.f);
        return m.File();
    }
    const float h[7] = { 1.2f, 2.3f, 1.5f, 3.4f, 1.9f, 2.7f, 1.3f };
    for (int i = 0; i < 7; ++i) Spear(m, { -1.5f + 0.5f * float(i), -h[i], 0.18f * std::sin(float(i) * 2.1f) }, 0.12f + 0.06f * h[i], h[i], 0);
    m.Tube({ { -1.8f, 0.05f, 0 }, { 1.8f, 0.05f, 0 } }, 0.34f, 8, At(kSnow), 0.5f, 0.2f);
    return m.File();
}
std::string Arch() {   // over the way: 12 m wide inside, 9 m high, of ice and snow, its feet 24 m down; icicles in its bow
    Shaper m;
    std::vector<V3> way{ { -6.6f, -24.f, 0 }, { -6.5f, -8.f, 0 }, { -6.3f, 0.f, 0 } };
    for (int i = 1; i < 12; ++i) { const float a = kPi * float(i) / 12; way.push_back({ -6.3f * std::cos(a), 2.4f + 6.6f * std::sin(a), 0 }); }
    for (V3 p : { V3{ 6.3f, 0.f, 0 }, V3{ 6.5f, -8.f, 0 }, V3{ 6.6f, -24.f, 0 } }) way.push_back(p);
    m.Tube(way, 1.05f, 9, At(kIceSide), 1.5f, 0.16f);
    std::vector<V3> top(way.begin() + 4, way.end() - 4);
    for (V3& p : top) p.y += 0.72f;
    m.Tube(top, 0.72f, 8, At(kSnow), 0.9f, 0.14f);
    for (int i = -4; i <= 4; ++i) {
        const float x = 1.15f * float(i), y = 2.4f + 6.6f * std::sqrt(std::max(0.f, 1.f - x * x / 39.7f)) - 0.75f, l = 1.1f + 1.5f * Grain(i * 41 + 300, 17);
        Spear(m, { x, y - l, 0.25f * std::sin(float(i) * 1.7f) }, 0.12f + 0.07f * l, l, 0);
    }
    return m.File();
}
// A mountain of rock with snow on its top: 0 = where the snow and the bare rock have long parted, `high` m up, 62 m down. (The game's own hill
// has a plain grey foot below its rock, which only the mist hides.)
void Peak(Shaper& m, V3 at, float high, float wide, uint32_t seed) {
    constexpr int kAround = 30, kUp = 11, kDown = 9;
    std::vector<std::vector<V3>> ring;
    std::vector<float> v;
    const float turn = float(seed) * 1.7f;
    for (int j = 0; j <= kUp + kDown; ++j) {
        const float f = float(j) / kUp, d = j <= kUp ? high * std::pow(f, 1.25f) : high + 6.9f * float(j - kUp);   // m under the top
        const float r = j <= kUp ? wide * (0.02f + 0.98f * std::pow(d / high, 0.82f)) : wide * (1.f + 0.42f * (d - high) / 62.f);
        std::vector<V3> now;
        for (int k = 0; k < kAround; ++k) {
            const float a = 2 * kPi * float(k) / kAround;
            const float ridge = 0.17f * std::sin(3 * a + turn) + 0.11f * std::sin(5 * a - 2.1f * turn + 0.05f * d) + 0.05f * std::sin(9 * a + 1.3f * turn + 0.3f * d) + 0.15f * (Grain(k * 512 / kAround, int(seed) * 97 + int(d * 9.f)) - 0.5f) * 2.f;
            const float q = r * (1.f + ridge * std::min(1.f, 2.5f * f));
            now.push_back(Add(at, { q * std::cos(a), high - d - (j && j < kUp ? 0.5f * std::sin(4 * a + turn) * f : 0.f), q * std::sin(a) }));
        }
        ring.push_back(now);
        // The picture: snow, then rock; below that the rock again and again, up and down, so that no seam shows.
        const float w = d / high * 0.62f;
        const float back = std::fmod(std::max(0.f, w - 0.62f), 0.44f);
        v.push_back(w < 0.62f ? 0.02f + w : back < 0.22f ? 0.64f - back : 0.20f + back);
    }
    const auto place = [&](int j, int k) { return ring[size_t(std::clamp(j, 0, kUp + kDown))][size_t((k + kAround) % kAround)]; };
    for (int half = 0; half < 2; ++half) {   // the picture twice around; its places can't be past 1, so each half has corners of its own
    constexpr int kHalf = kAround / 2;
    const uint32_t first = m.Size();
    for (int j = 0; j <= kUp + kDown; ++j) for (int i = 0; i <= kHalf; ++i) {
        const int k = half * kHalf + i;
        const V3 p = place(j, k), side = Sub(place(j, k + 1), place(j, k - 1)), down = Sub(place(j + 1, k), place(j - 1, k));
        V3 n = Unit(Cross(side, down));
        if (n.x * (p.x - at.x) + n.z * (p.z - at.z) + 0.3f * n.y < 0) n = Mul(n, -1.f);
        if (j == 0) n = { 0, 1, 0 };
        m.Put(p, n, float(i) / kHalf, v[size_t(j)]);
    }
    for (int j = 0; j < kUp + kDown; ++j) for (int i = 0; i < kHalf; ++i) {
        const uint32_t a = first + uint32_t(j * (kHalf + 1) + i), b = a + 1, d = a + kHalf + 1, e = d + 1;
        m.Tri(a, b, d);
        m.Tri(b, e, d);
    }
    }
}
// Santa's own house, 11 m wide and 8 m deep, its front to -z and its floor at 0: round logs, a steep roof under thick snow, lit windows,
// a red door with a wreath over it, two tall canes beside the step, a chimney, and a garland of lights along the gable.
std::string House() {
    Shaper wood("wood_01"), stone("wall_01"), roof("houses_01"), candy("candy"), m;
    constexpr float kX = 5.2f, kZ = 3.8f, kLog = 0.29f, kEave = 3.5f, kTop = 10.2f, kOver = 6.7f;   // the roof's foot is at x = kOver
    const auto slope = [&](float x) { return kTop - (kTop - 2.35f) * std::fabs(x) / kOver; };          // height of the roof's underside
    const auto log = [&](V3 a, V3 b, int k) {
        wood.Tube({ a, b }, kLog, 9, Part(kBoards, 0.2f * float(k % 5) + 0.01f, 0.2f * float(k % 5) + 0.19f), 2.6f);
        const V3 d = Unit(Sub(b, a));
        for (float e : { -1.f, 1.f }) {   // the cut ends, a little lighter
            const V3 at = e < 0 ? a : b, n = Mul(d, e), r = Unit(Cross({ 0, 1, 0 }, n));
            const uint32_t mid = wood.Put(at, n, kBoards.u0 + 0.05f, kBoards.v0 + 0.1f);
            for (int i = 0; i < 9; ++i) {
                const auto rim = [&](int q) { const float t = 2 * kPi * float(q) / 9; return wood.Put(Add(at, Add(Mul(r, kLog * std::cos(t)), { 0, kLog * std::sin(t), 0 })), n, kBoards.u0 + 0.05f + 0.03f * std::cos(t), kBoards.v0 + 0.1f + 0.03f * std::sin(t)); };
                wood.Tri(mid, rim(i), rim(i + 1));
            }
        }
    };
    stone.Box({ -kX - 0.25f, -0.6f, -kZ - 0.25f }, { kX + 0.25f, 0.55f, kZ + 0.25f }, 0.f, Part(kBrick, 0, 1, 0, 0.35f), Part(kBrick, 0, 1, 0, 0.2f), kNone);
    const auto open = [&](float y) { return y < 3.35f ? 0.85f : 0.f; };   // half of the door's width
    for (int j = 0; j < 17; ++j) {
        const float y = 0.55f + kLog + 0.53f * float(j), half = std::min(kX + 0.45f, (kTop - 0.35f - y) / (kTop - 2.35f) * kOver);
        if (half < 0.35f) break;
        for (float z : { -kZ, kZ }) {
            const float d = z < 0 ? open(y) : 0.f;
            if (d > 0) { log({ -half, y, z }, { -d, y, z }, j); log({ d, y, z }, { half, y, z }, j + 2); }
            else log({ -half, y, z }, { half, y, z }, j + (z > 0));
        }
        if (y < kEave + 0.3f) for (float x : { -kX, kX }) log({ x, y + 0.26f, -kZ - 0.45f }, { x, y + 0.26f, kZ + 0.45f }, j + 3);
    }
    // the roof: slates, boards below, and snow over the upper part with a soft lower edge
    constexpr float kFront = -5.0f, kBack = 5.0f, kThick = 0.24f;
    for (float s : { -1.f, 1.f }) {
        const V3 n = Unit({ s * (kTop - 2.35f), kOver, 0 }), along = Unit({ s * kOver, -(kTop - 2.35f), 0 });
        const float whole = std::hypot(kOver, kTop - 2.35f);
        const auto at = [&](float d, float z, float up) { return Add({ 0, kTop, z }, Add(Mul(along, d), Mul(n, up))); };
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) {
            const float z0 = kFront + (kBack - kFront) * float(i) / 4, z1 = kFront + (kBack - kFront) * float(i + 1) / 4, d0 = whole * float(j) / 4, d1 = whole * float(j + 1) / 4;
            roof.Flat(at(d0, z0, kThick), at(d0, z1, kThick), at(d1, z1, kThick), at(d1, z0, kThick), kSlates, n);
            roof.Flat(at(d0, z0, 0), at(d0, z1, 0), at(d1, z1, 0), at(d1, z0, 0), Part(kPlanksUp, 0, 1, 0, 0.6f), Mul(n, -1.f));
        }
        for (float z : { kFront, kBack }) m.Flat(at(0, z, kThick + 0.05f), at(whole, z, kThick + 0.05f), at(whole, z, -0.22f), at(0, z, -0.22f), At(kCream), { 0, 0, z });
        m.Flat(at(whole, kFront, kThick), at(whole, kBack, kThick), at(whole, kBack, 0), at(whole, kFront, 0), At(kCream), along);
        // snow: a skin of 24 x 9 squares, thick in the middle, rolled over its edges
        constexpr int kI = 24, kJ = 9;
        const auto snow = [&](int i, int j) {
            const float z = kFront - 0.16f + (kBack - kFront + 0.32f) * float(i) / kI, end = whole * (0.86f + 0.05f * std::sin(float(i) * 1.1f + s) + 0.035f * std::sin(float(i) * 2.7f));
            const float f = float(j) / kJ, side = std::min(1.f, 5.f * std::min(float(i) / kI, 1.f - float(i) / kI)), edge = std::min(1.f, 4.2f * (1.f - f));
            const float high = 0.05f + 0.40f * std::sqrt(std::max(0.f, edge)) * std::sqrt(side) * (1.f + 0.16f * std::sin(float(i) * 0.9f + float(j) * 1.3f));
            return at(end * f - (j == 0 ? 0.02f : 0.f), z, kThick + (j == kJ ? -0.04f : high));
        };
        for (int i = 0; i < kI; ++i) for (int j = 0; j < kJ; ++j) {
            const auto normal = [&](int a, int b) {
                const V3 u = Sub(snow(std::min(kI, a + 1), b), snow(std::max(0, a - 1), b)), v = Sub(snow(a, std::min(kJ, b + 1)), snow(a, std::max(0, b - 1)));
                V3 q = Unit(Cross(u, v));
                return Dot(q, n) < 0 ? Mul(q, -1.f) : q;
            };
            m.Quad({ snow(i, j), snow(i + 1, j), snow(i + 1, j + 1), snow(i, j + 1) }, { normal(i, j), normal(i + 1, j), normal(i + 1, j + 1), normal(i, j + 1) }, Part(At(kSnow), float(i % 6) / 6, float(i % 6 + 1) / 6, float(j) / kJ, float(j + 1) / kJ));
        }
        // a garland under the edge of the gable
        std::vector<V3> way;
        for (int i = 0; i <= 16; ++i) { const float f = float(i) / 16; V3 p = at(whole * (0.03f + 0.95f * f), kFront - 0.12f, -0.30f); p.y -= 0.16f * std::fabs(std::sin(4 * kPi * f)); way.push_back(p); }
        m.Tube(way, 0.15f, 7, At(kPine), 0.22f, 0.45f);
        Hang(m, way, 0.17f, 0.42f, s < 0 ? 0 : 2);
    }
    m.Tube({ { 0, kTop + kThick + 0.42f, kFront - 0.16f }, { 0, kTop + kThick + 0.42f, kBack + 0.16f } }, 0.36f, 9, At(kSnow), 0.9f, 0.10f);   // the ridge
    for (float z : { kFront - 0.16f, kBack + 0.16f }) m.Globe({ 0, kTop + kThick + 0.42f, z }, 0.36f, 0.36f, 9, 6, At(kSnow));
    // windows: two in front, two on each side, one under the gable; white frames, green shutters, snow on the sills
    const auto window = [&](V3 at, float deg, float w, float h, bool shutters) {
        const uint32_t f = m.Size();
        m.Flat({ -w, h, 0.02f }, { w, h, 0.02f }, { w, 0, 0.02f }, { -w, 0, 0.02f }, Part(At(kLit), 0.2f, 0.8f, 0.2f, 0.8f), { 0, 0, 1 });
        for (float x : { -w, 0.f, w }) m.Box({ x - (x == 0.f ? 0.045f : 0.09f), -0.05f, 0.f }, { x + (x == 0.f ? 0.045f : 0.09f), h + 0.05f, x == 0.f ? 0.07f : 0.13f }, 0.f, At(kCream), At(kCream), At(kCream));
        for (float y : { 0.f, h * 0.55f, h }) m.Box({ -w - 0.09f, y - (y > 0 && y < h ? 0.045f : 0.09f), 0.f }, { w + 0.09f, y + (y > 0 && y < h ? 0.045f : 0.09f), y > 0 && y < h ? 0.07f : 0.13f }, 0.f, At(kCream), At(kCream), At(kCream));
        if (shutters) for (float s : { -1.f, 1.f }) {
            const float x = s * (w + 0.52f);
            m.Box({ x - 0.38f, -0.05f, 0.02f }, { x + 0.38f, h + 0.05f, 0.12f }, 0.02f, At(kGreen), At(kGreen), At(kGreen));
            m.Flat({ x - 0.24f, h * 0.5f + 0.24f, 0.13f }, { x + 0.24f, h * 0.5f + 0.24f, 0.13f }, { x + 0.24f, h * 0.5f - 0.24f, 0.13f }, { x - 0.24f, h * 0.5f - 0.24f, 0.13f }, Part(At(kHeartFace), 0.2f, 0.8f, 0.2f, 0.8f), { 0, 0, 1 });
        }
        m.Box({ -w - 0.2f, -0.24f, 0.f }, { w + 0.2f, -0.08f, 0.36f }, 0.03f, At(kCream), At(kSnow), At(kCream));
        m.Box({ -w - 0.16f, -0.10f, 0.03f }, { w + 0.16f, 0.05f, 0.34f }, 0.06f, At(kSnow), At(kSnow), kNone);
        m.Move(f, deg, at);
    };
    for (float s : { -1.f, 1.f }) {
        window({ s * 3.05f, 1.45f, -kZ - kLog }, 180, 0.72f, 1.6f, true);
        for (float z : { -1.75f, 1.75f }) window({ s * (kX + kLog), 1.55f, z }, s < 0 ? 90.f : -90.f, 0.62f, 1.35f, false);
        window({ s * 2.4f, 1.45f, kZ + kLog }, 0, 0.72f, 1.6f, false);
    }
    window({ 0, 5.45f, -kZ - kLog }, 180, 0.62f, 1.35f, false);
    // the door with its frame, two steps, a wreath with a bow over it
    m.Flat({ -0.85f, 3.35f, -kZ - 0.12f }, { 0.85f, 3.35f, -kZ - 0.12f }, { 0.85f, 0.55f, -kZ - 0.12f }, { -0.85f, 0.55f, -kZ - 0.12f }, At(kDoor), { 0, 0, -1 });
    for (float s : { -1.f, 1.f }) m.Box({ s * 0.95f - 0.13f, 0.5f, -kZ - 0.46f }, { s * 0.95f + 0.13f, 3.45f, -kZ + 0.1f }, 0.03f, At(kCream), At(kCream), kNone);
    m.Box({ -1.2f, 3.3f, -kZ - 0.52f }, { 1.2f, 3.6f, -kZ + 0.1f }, 0.04f, At(kCream), At(kSnow), At(kCream));
    m.Box({ -1.15f, 3.55f, -kZ - 0.5f }, { 1.15f, 3.74f, -kZ + 0.05f }, 0.08f, At(kSnow), At(kSnow), kNone);
    stone.Box({ -1.9f, -0.3f, -kZ - 1.75f }, { 1.9f, 0.28f, -kZ }, 0.f, Part(kBrick, 0, 1, 0, 0.18f), Part(kBrick, 0, 1, 0, 0.4f), kNone);
    stone.Box({ -1.5f, 0.2f, -kZ - 1.05f }, { 1.5f, 0.55f, -kZ }, 0.f, Part(kBrick, 0, 1, 0, 0.12f), Part(kBrick, 0, 1, 0, 0.3f), kNone);
    {
        std::vector<V3> ring;
        for (int i = 0; i <= 18; ++i) { const float a = 2 * kPi * float(i) / 18; ring.push_back({ 0.44f * std::cos(a), 2.45f + 0.44f * std::sin(a), -kZ - 0.24f }); }
        m.Tube(ring, 0.12f, 7, At(kPine), 0.16f, 0.45f, true);
        const uint32_t f = m.Size();
        m.Bow({}, 0.34f, At(kRed));
        m.Move(f, 0, { 0, 1.92f, -kZ - 0.40f });
        for (int i = 0; i < 6; ++i) { const float a = 2 * kPi * (float(i) + 0.5f) / 6; m.Globe({ 0.44f * std::cos(a), 2.45f + 0.44f * std::sin(a), -kZ - 0.37f }, 0.07f, 0.07f, 7, 5, At(i & 1 ? kGold : kRed)); }
    }
    for (float s : { -1.f, 1.f }) {
        candy.Hook(s * 1.72f, -kZ - 1.45f, s < 0 ? 0.f : 180.f, 3.9f, 0.17f, 0.42f, 200.f, 12, 0.f, 0.1f);
        const uint32_t f = m.Size();
        m.Bow({}, 0.42f, At(kGreen));
        m.Move(f, 0, { s * 1.72f, 1.9f, -kZ - 1.66f });
    }
    // the chimney at the back on the right: 2.4 m wide, for the round top that every level of the game ends with (the plan puts it there)
    stone.Box({ 2.1f, 4.4f, 0.45f }, { 4.5f, 9.3f, 2.85f }, 0.f, Part(kBrick, 0, 0.8f, 0, 1), kNone, kNone);
    stone.Box({ 1.9f, 9.1f, 0.25f }, { 4.7f, 9.6f, 3.05f }, 0.f, Part(kBrick, 0, 0.9f, 0, 0.18f), Part(kBrick, 0, 0.9f, 0, 0.9f), Part(kBrick, 0, 0.9f, 0, 0.9f));
    m.Box({ 1.86f, 9.55f, 0.21f }, { 4.74f, 9.68f, 3.09f }, 0.06f, At(kSnow), At(kSnow), kNone);
    // the star over the gable
    {
        const uint32_t f = m.Size();
        for (int side = 0; side < 2; ++side) for (int k = 0; k < 10; ++k) {
            const auto rim = [&](int i) { const float a = kPi / 2 + kPi * float(i % 10) / 5, r = i % 2 ? 0.42f : 1.0f; return V3{ r * std::cos(a), r * std::sin(a), 0 }; };
            m.Flat({ 0, 0, side ? 0.3f : -0.3f }, rim(k), rim(k + 1), { 0, 0, side ? 0.3f : -0.3f }, At(kGold), { 0, 0, side ? 1.f : -1.f });
        }
        m.Tube({ { 0, -1.4f, 0 }, { 0, 0, 0 } }, 0.07f, 6, At(kGold), 0.7f);
        m.Move(f, 0, { 0, kTop + 2.0f, kFront + 0.1f });
    }
    return Save({ std::move(m), std::move(wood), std::move(stone), std::move(roof), std::move(candy) });
}
std::string Mountain(bool large) {
    Shaper m("hills_01");
    if (large) { Peak(m, {}, 19.f, 12.5f, 3); Peak(m, { 7.5f, -3.f, 4.f }, 13.f, 8.5f, 8); Peak(m, { -6.f, -5.f, 5.f }, 11.f, 8.f, 13); }
    else { Peak(m, {}, 12.f, 7.6f, 5); Peak(m, { -4.f, -2.f, 2.5f }, 8.f, 5.4f, 11); }
    return m.File();
}
#include "importer/own_landmarks.inc"
} // namespace

void ToyFiles(std::map<std::string, std::string>& out) {
    out["assets/sc_toadstool.crf"] = Toadstool(kCapRed, 3.4f, 0.60f);
    out["assets/sc_toadstool_tall.crf"] = Toadstool(kCapRed, 26.f, 1.5f);
    out["assets/sc_toadstool_high.crf"] = Toadstool(kCapBlue, 26.f, 1.5f);
    out["assets/sc_toadstools.crf"] = Troop();
    out["assets/sc_plank.crf"] = Plank();
    for (int i = 0; i < 3; ++i) out[std::string("assets/sc_float_") + char('a' + i) + ".crf"] = FloatingBauble(i);
    out["assets/sc_floe.crf"] = Floe();
    santa_anim::Clip clip;
    out["assets/sc_log.crf"] = Log(0.62f, 1.9f, clip);
    out["assets/sc_log_roll.caf"] = santa_anim::Encode(clip);
    out["assets/sc_log_big.crf"] = Log(1.05f, 2.7f, clip);
    out["assets/sc_log_big_roll.caf"] = santa_anim::Encode(clip);
    out["assets/sc_block_a.crf"] = Block(kStarFace, kTreeFace);
    out["assets/sc_block_b.crf"] = Block(kTreeFace, kHeartFace);
    out["assets/sc_block_c.crf"] = Block(kHeartFace, kFlakeFace);
    out["assets/sc_block_d.crf"] = Block(kFlakeFace, kStarFace);
    out["assets/sc_gift_a.crf"] = Gift(kGiftGreen, kRed, false);
    out["assets/sc_gift_b.crf"] = Gift(kGiftRed, kGold, true);
    out["assets/sc_gift_c.crf"] = Gift(kGiftBlue, kGold, true);
    out["assets/sc_drum.crf"] = Drum();
    out["assets/sc_jack.crf"] = Jack();
    out["assets/sc_jack_case.crf"] = JackCase();
    out["assets/sc_nutcracker.crf"] = Nutcracker();
    out["assets/sc_airship.crf"] = Airship();
    out["assets/sc_tower.crf"] = Tower(true);
    out["assets/sc_keep.crf"] = Tower(false);
    out["assets/sc_castle_wall.crf"] = CastleWall();
    out["assets/sc_parapet.crf"] = Parapet();
    out["assets/sc_snowfort.crf"] = SnowFort();
    out["assets/sc_candle.crf"] = Candle(false);
    out["assets/sc_candle_tall.crf"] = Candle(true);
    out["assets/sc_garland_way.crf"] = GarlandWay();
    out["assets/sc_wreath.crf"] = Wreath();
    out["assets/sc_garland_bow.crf"] = GarlandBow();
    out["assets/sc_sleigh.crf"] = Sleigh();
    out["assets/sc_mountain_a.crf"] = Mountain(true);
    out["assets/sc_mountain_b.crf"] = Mountain(false);
    out["assets/sc_icicle.crf"] = Icicle(true);
    out["assets/sc_icicles.crf"] = Icicle(false);
    out["assets/sc_ice_arch.crf"] = Arch();
    out["assets/sc_house.crf"] = House();
    LandmarkFiles(out);
    const Picture toys = Toys();
    out["textures/sc_toys_c.dds"] = EncodeDds(toys);
    out["textures/sc_toys_x.dds"] = EncodeDds(Shine(toys, 0.28f));
}
} // namespace scit::importer::own
