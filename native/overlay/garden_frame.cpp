// See garden_frame.hpp.
#include "overlay/garden_frame.hpp"
#include "overlay/game_skin.hpp"

#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::max;   // (GDI+'s headers ask for them)
using std::min;
#include <gdiplus.h>

#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#pragma comment(lib, "gdiplus.lib")

namespace scit::overlay::garden {
namespace {

namespace g = Gdiplus;
IDirect3DTexture9 *g_frame = nullptr, *g_things = nullptr;
bool g_frameTried = false, g_thingsTried = false;

constexpr float kFine = 2.5f;                           // pixels a unit of the page
constexpr int kSide = 160, kSheetW = 1024, kSheetH = 768, kCols = 6;   // a cell is kSide pixels
constexpr int kCornerY = 2 * kSide;

IDirect3DTexture9* Upload(IDirect3DDevice9* dev, const skin::Image& img) {
    IDirect3DTexture9* tex = nullptr;
    const UINT levels = UINT(img.levels.size());
    if (FAILED(dev->CreateTexture(img.w, img.h, levels, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)) || !tex) return nullptr;
    uint32_t w = img.w, h = img.h;
    for (UINT lv = 0; lv < levels; ++lv, w = max(1u, w / 2), h = max(1u, h / 2)) {
        D3DLOCKED_RECT r{};
        if (FAILED(tex->LockRect(lv, &r, nullptr, 0))) { tex->Release(); return nullptr; }
        for (uint32_t y = 0; y < h; ++y) memcpy(static_cast<uint8_t*>(r.pBits) + size_t(y) * r.Pitch, &img.levels[lv][size_t(y) * w * 4], size_t(w) * 4);
        tex->UnlockRect(lv);
    }
    return tex;
}

g::Color Rgb(uint32_t c, int a = 255) { return g::Color(BYTE(a), BYTE(c >> 16), BYTE(c >> 8), BYTE(c)); }
void Pen(g::Graphics& x, const g::GraphicsPath& p, uint32_t c, float w) {
    g::Pen pen(Rgb(c), w);
    pen.SetLineJoin(g::LineJoinRound);
    pen.SetStartCap(g::LineCapRound);
    pen.SetEndCap(g::LineCapRound);
    x.DrawPath(&pen, &p);
}
struct Path : g::GraphicsPath {   // as an SVG path says it, in absolute places
    g::PointF at{ 0, 0 };
    Path& M(float x, float y) { StartFigure(); at = { x, y }; return *this; }
    Path& C(float a, float b, float c, float d, float e, float f) { AddBezier(at, g::PointF(a, b), g::PointF(c, d), g::PointF(e, f)); at = { e, f }; return *this; }
    Path& Q(float a, float b, float e, float f) { return C(at.X + (a - at.X) * 2 / 3, at.Y + (b - at.Y) * 2 / 3, e + (a - e) * 2 / 3, f + (b - f) * 2 / 3, e, f); }
    Path& L(float x, float y) { AddLine(at, g::PointF(x, y)); at = { x, y }; return *this; }
    Path& Z() { CloseFigure(); return *this; }
};
// Soft strokes of a lighter colour inside a shape: painted, not poured.
void Wash(g::Graphics& x, const g::GraphicsPath& inside, uint32_t c, int a) {
    const auto s = x.Save();
    x.SetClip(&inside, g::CombineModeIntersect);
    unsigned r = 77;
    const auto next = [&r](int n) { r = r * 1103515245u + 12345u; return float(int(r >> 16 & 0x7fff) % n); };
    g::SolidBrush b(Rgb(c, a));
    for (int i = 0; i < 9; ++i) { const float w = 8.f + next(16), h = 4.f + next(6); x.FillEllipse(&b, next(40) - 20.f - w * 0.5f, next(40) - 20.f - h * 0.5f, w, h); }
    x.Restore(s);
}
void Across(g::LinearGradientBrush& b, uint32_t c0, uint32_t c1, uint32_t c2, float mid) {
    const g::Color c[3] = { Rgb(c0), Rgb(c1), Rgb(c2) };
    const g::REAL at[3] = { 0.f, mid, 1.f };
    b.SetInterpolationColors(c, at, 3);
    b.SetWrapMode(g::WrapModeTileFlipXY);
}

constexpr uint32_t kInk = 0x3d2614;
void Carrot(g::Graphics& x, float cx, float cy, float scale, float angle) {
    const auto s = x.Save();
    x.TranslateTransform(cx, cy);
    x.RotateTransform(angle * 57.29578f);
    x.ScaleTransform(scale, scale);
    static constexpr float leaf[5][2] = { { -0.5f, 15 }, { 0, 18 }, { 0.5f, 15 }, { -0.95f, 11 }, { 0.95f, 11 } };
    for (const auto& l : leaf) {
        const auto t = x.Save();
        x.TranslateTransform(0, -13);
        x.RotateTransform(l[0] * 57.29578f);
        const float n = l[1];
        Path p;
        p.M(0, 0).C(-5, -n * 0.4f, -4, -n * 0.9f, 0, -n).C(4, -n * 0.9f, 5, -n * 0.4f, 0, 0).Z();
        g::LinearGradientBrush b(g::PointF(-4, 1), g::PointF(4, -n - 1), Rgb(0x4f7f1f), Rgb(0xa9d14a));
        b.SetWrapMode(g::WrapModeTileFlipXY);
        x.FillPath(&b, &p);
        Pen(x, p, 0x2f4a12, 1.1f);
        x.Restore(t);
    }
    Path body;
    body.M(-9, -11).C(-10, -16, 10, -16, 9, -11).C(9, 0, 4, 13, 0, 20).C(-4, 13, -9, 0, -9, -11).Z();
    g::LinearGradientBrush b(g::PointF(-10, 0), g::PointF(11, 3), Rgb(0xffb453), Rgb(0xb34c10));
    Across(b, 0xffb453, 0xf08322, 0xb34c10, 0.45f);
    x.FillPath(&b, &body);
    Wash(x, body, 0xffd08a, 71);
    static constexpr float line[4][3] = { { -8, -6, 6 }, { 2, -1, 6 }, { -6, 4, 5 }, { 1, 9, 3 } };
    for (const auto& l : line) { Path p; p.M(l[0], l[1]).Q(l[0] + l[2] / 2, l[1] + 2, l[0] + l[2], l[1]); Pen(x, p, 0x9c430f, 1.2f); }
    Pen(x, body, kInk, 1.7f);
    x.Restore(s);
}
struct Shell { uint32_t light, deep; bool dots; };
constexpr Shell kShells[4] = { { 0x8fd0f2, 0x2f7fb8, true }, { 0xffb3cf, 0xc74b80, false }, { 0xffe58c, 0xd59a20, true }, { 0xc6b0f0, 0x7450b8, false } };
void Egg(g::Graphics& x, float cx, float cy, float scale, float angle, const Shell& c) {
    const auto s = x.Save();
    x.TranslateTransform(cx, cy);
    x.RotateTransform(angle * 57.29578f);
    x.ScaleTransform(scale, scale);
    Path e;
    e.M(0, -14).C(7, -14, 11, -3, 11, 3).C(11, 10, 6, 14, 0, 14).C(-6, 14, -11, 10, -11, 3).C(-11, -3, -7, -14, 0, -14).Z();
    g::GraphicsPath round;
    round.AddEllipse(-18.f, -18.f, 36.f, 36.f);
    g::PathGradientBrush b(&round);
    b.SetCenterPoint(g::PointF(-4, -5));
    const g::Color in[4] = { Rgb(c.deep), Rgb(c.light), Rgb(0xffffff), Rgb(0xffffff) };   // from the rim to the middle
    const g::REAL at[4] = { 0.f, 0.62f, 0.94f, 1.f };
    b.SetInterpolationColors(in, at, 4);
    x.FillPath(&b, &e);
    const auto t = x.Save();
    x.SetClip(&e, g::CombineModeIntersect);
    Path zig;
    zig.M(-12, -4);
    for (int i = 1; i <= 6; ++i) zig.L(float(-12 + 4 * i), i & 1 ? 0.f : -4.f);
    Pen(x, zig, 0xfffbe8, 2.6f);
    if (c.dots) { g::SolidBrush d(Rgb(0xffe27a)); for (const float i : { -7.f, 0.f, 7.f }) x.FillEllipse(&d, i - 1.9f, 4.1f, 3.8f, 3.8f); }
    else { Path l; l.M(-12, 6).Q(0, 9, 12, 6); Pen(x, l, 0xfffbe8, 2.f); }
    x.Restore(t);
    Wash(x, e, 0xffffff, 30);
    Pen(x, e, kInk, 1.6f);
    x.Restore(s);
}
void Daisy(g::Graphics& x, float cx, float cy, float scale, float turn, uint32_t c) {
    const auto s = x.Save();
    x.TranslateTransform(cx, cy);
    x.ScaleTransform(scale, scale);
    x.RotateTransform(turn);
    for (int i = 0; i < 8; ++i) {
        const auto t = x.Save();
        x.RotateTransform(float(i) * 45.f);
        g::GraphicsPath p;
        p.AddEllipse(-3.5f, -13.6f, 7.f, 11.2f);
        g::LinearGradientBrush b(g::PointF(0, -14), g::PointF(0, -2), Rgb(c), Rgb(0xd8cbe8));
        x.FillPath(&b, &p);
        Pen(x, p, 0x4a3a5a, 0.9f);
        x.Restore(t);
    }
    g::GraphicsPath m;
    m.AddEllipse(-4.4f, -4.4f, 8.8f, 8.8f);
    g::PathGradientBrush b(&m);
    b.SetCenterPoint(g::PointF(-1, -1));
    b.SetCenterColor(Rgb(0xffe98a));
    const g::Color rim = Rgb(0xd9921c);
    int one = 1;
    b.SetSurroundColors(&rim, &one);
    x.FillPath(&b, &m);
    Pen(x, m, 0x6b3f08, 0.9f);
    x.Restore(s);
}
void Leaf(g::Graphics& x, const Path& p, g::PointF a, g::PointF b, float line) {
    g::LinearGradientBrush f(a, b, Rgb(0x477a1c), Rgb(0xb4da55));
    f.SetWrapMode(g::WrapModeTileFlipXY);
    x.FillPath(&f, &p);
    Pen(x, p, 0x2f4a12, line);
}
void PaintCorner(g::Graphics& x) {   // on 150 x 130
    Path a, b, c;
    a.M(8, 8).C(40, 2, 78, 8, 100, 26).C(72, 34, 34, 30, 8, 8).Z();
    b.M(8, 8).C(2, 38, 6, 76, 24, 98).C(34, 70, 30, 34, 8, 8).Z();
    c.M(8, 8).C(40, 20, 62, 44, 68, 72).C(40, 62, 16, 40, 8, 8).Z();
    Leaf(x, a, { 8, 34 }, { 100, 3 }, 2.f);
    Leaf(x, b, { 4, 98 }, { 34, 8 }, 2.f);
    Leaf(x, c, { 8, 72 }, { 68, 8 }, 2.f);
    Path v;
    v.M(12, 11).C(40, 14, 68, 18, 94, 26).M(11, 13).C(14, 44, 18, 70, 23, 92).M(12, 13).C(32, 30, 50, 48, 64, 68);
    Pen(x, v, 0x3c611a, 1.5f);
    auto s = x.Save();
    x.TranslateTransform(56, 46);
    x.RotateTransform(-52);
    Path l1, l2, l3, body;
    l1.M(0, -6).C(-9, -16, -8, -30, -3, -36).C(2, -28, 3, -16, 0, -6).Z();
    l2.M(0, -6).C(-3, -20, 6, -32, 13, -34).C(14, -24, 9, -12, 0, -6).Z();
    l3.M(0, -6).C(-14, -12, -20, -22, -20, -28).C(-10, -26, -3, -16, 0, -6).Z();
    for (const Path* p : { &l1, &l2, &l3 }) Leaf(x, *p, { -10, -4 }, { 12, -36 }, 1.8f);
    body.M(-12, 0).C(-13, -10, 13, -10, 12, 0).C(12, 16, 5, 34, 0, 44).C(-5, 34, -12, 16, -12, 0).Z();
    g::LinearGradientBrush o(g::PointF(-13, 0), g::PointF(13, 0), Rgb(0xffb850), Rgb(0xb0480e));
    Across(o, 0xffb850, 0xf08322, 0xb0480e, 0.5f);
    x.FillPath(&o, &body);
    Path rings;
    rings.M(-11, 6).Q(-6, 9, -2, 6).M(3, 13).Q(7, 16, 11, 13).M(-8, 21).Q(-4, 24, -1, 21).M(1, 28).Q(4, 30, 6, 28);
    Pen(x, rings, 0x9c430f, 1.8f);
    Pen(x, body, kInk, 2.4f);
    x.Restore(s);
    Egg(x, 34, 34, 1.36f, -0.49f, kShells[0]);
}

} // namespace

uint32_t Recolour(uint32_t p) {
    float r = float(p >> 16 & 255) / 255.f, gr = float(p >> 8 & 255) / 255.f, b = float(p & 255) / 255.f;
    float M = max(r, max(gr, b));
    const float m = min(r, min(gr, b)), k = M - m;
    float h = 0.f, s = M > 0.f ? k / M : 0.f;
    if (k > 0.f) { h = M == r ? std::fmod((gr - b) / k + 6.f, 6.f) : M == gr ? (b - r) / k + 2.f : (r - gr) / k + 4.f; h *= 60.f; }
    if ((h > 325.f || h < 14.f) && s > 0.42f) { h = 26.f; s = min(1.f, s * 1.12f); M = min(1.f, M * 1.16f); }
    else if (h < 60.f && s < 0.42f && M < 0.62f && M > 0.14f) { h = 33.f; s = min(1.f, s * 1.5f + 0.12f); M = min(1.f, M * 1.18f); }
    else if (h > 60.f && h < 190.f) { h = h * 0.55f + 44.f; s = min(1.f, s * 1.18f); M = min(1.f, M * 1.2f); }
    const float C = M * s, X = C * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f)), q = M - C;
    static constexpr int order[6][3] = { { 0, 1, 2 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 }, { 1, 2, 0 }, { 0, 2, 1 } };
    const float t[3] = { C, X, 0.f };
    const auto& o = order[min(5, int(h / 60.f))];
    const auto byte = [&](int i) { return uint32_t((t[o[i]] + q) * 255.f + 0.5f); };
    return (p & 0xff000000u) | byte(0) << 16 | byte(1) << 8 | byte(2);
}

IDirect3DTexture9* Frame(IDirect3DDevice9* dev, IDirect3DTexture9* atlas) {
    if (g_frameTried || !dev || !atlas) return g_frame;
    g_frameTried = true;
    const RECT area{ kX, kY, kX + kWide, kY + kHigh };
    D3DLOCKED_RECT r{};
    if (FAILED(atlas->LockRect(0, &r, &area, D3DLOCK_READONLY))) return nullptr;
    std::vector<uint8_t> rgba(size_t(kWide) * kHigh * 4, 0);
    for (int y = 0; y < kHigh; ++y) {
        const auto* row = reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(r.pBits) + size_t(y) * r.Pitch);
        for (int x = 0; x < (y < kBand + 8 ? kWide : kBand + 8); ++x) {
            const uint32_t c = Recolour(row[x]);
            uint8_t* o = &rgba[(size_t(y) * kWide + x) * 4];
            o[0] = uint8_t(c >> 16); o[1] = uint8_t(c >> 8); o[2] = uint8_t(c); o[3] = uint8_t(c >> 24);
        }
    }
    atlas->UnlockRect(0);
    return g_frame = Upload(dev, skin::BuildMips(rgba, kWide, kHigh));
}

Uv At(int i) {
    const float x = float(i % kCols * kSide), y = float(i / kCols * kSide);
    return { x / kSheetW, y / kSheetH, (x + kSide) / kSheetW, (y + kSide) / kSheetH };
}
Uv Corner() { return { 0.f, float(kCornerY) / kSheetH, kCornerW * kFine / kSheetW, (float(kCornerY) + kCornerH * kFine) / kSheetH }; }

IDirect3DTexture9* Things(IDirect3DDevice9* dev) {
    if (g_thingsTried || !dev) return g_things;
    g_thingsTried = true;
    g::GdiplusStartupInput in;
    ULONG_PTR token = 0;
    if (g::GdiplusStartup(&token, &in, nullptr) != g::Ok) return nullptr;
    std::vector<uint8_t> rgba;
    {
        g::Bitmap bmp(kSheetW, kSheetH, PixelFormat32bppARGB);
        {
            g::Graphics x(&bmp);
            x.SetSmoothingMode(g::SmoothingModeAntiAlias);
            x.SetPixelOffsetMode(g::PixelOffsetModeHalf);
            for (int i = 0; i < kThings; ++i) {
                x.ResetTransform();
                x.TranslateTransform(float(i % kCols * kSide) + kSide * 0.5f, float(i / kCols * kSide) + kSide * 0.5f);
                x.ScaleTransform(kFine, kFine);
                if (i == kCarrotFlat) Carrot(x, 0, 1, 0.92f, 1.15f);
                else if (i == kCarrotUp) Carrot(x, 0, 1, 0.92f, 0.5f);
                else if (i <= kEgg3) Egg(x, 0, 0, 1.12f, -0.3f, kShells[i - kEgg0]);
                else if (i <= kEggUp3) Egg(x, 0, 0, 1.12f, 0.25f, kShells[i - kEggUp0]);
                else Daisy(x, 0, 0, 1.18f, i == kDaisy ? 12.f : 33.f, i == kDaisy ? 0xffffff : 0xcda9f0);
            }
            x.ResetTransform();
            x.TranslateTransform(0, float(kCornerY));
            x.ScaleTransform(kFine, kFine);
            PaintCorner(x);
        }
        g::BitmapData d;
        const g::Rect all(0, 0, kSheetW, kSheetH);
        if (bmp.LockBits(&all, g::ImageLockModeRead, PixelFormat32bppARGB, &d) == g::Ok) {
            rgba.resize(size_t(kSheetW) * kSheetH * 4);
            for (int y = 0; y < kSheetH; ++y) for (int x = 0; x < kSheetW; ++x) {
                const uint8_t* p = static_cast<const uint8_t*>(d.Scan0) + ptrdiff_t(y) * d.Stride + x * 4;
                uint8_t* o = &rgba[(size_t(y) * kSheetW + x) * 4];
                o[0] = p[2]; o[1] = p[1]; o[2] = p[0]; o[3] = p[3];
            }
            bmp.UnlockBits(&d);
        }
    }
    g::GdiplusShutdown(token);
    return rgba.empty() ? nullptr : g_things = Upload(dev, skin::BuildMips(rgba, kSheetW, kSheetH));
}

void Release() {
    for (IDirect3DTexture9** t : { &g_frame, &g_things }) { if (*t) (*t)->Release(); *t = nullptr; }
    g_frameTried = g_thingsTried = false;
}

} // namespace scit::overlay::garden
