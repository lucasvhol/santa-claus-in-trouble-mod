#pragma once
// What the models of our own pieces are made with (own_models.cpp, own_toys.cpp): tubes, balls, boxes, turned shapes and snow.
#include "importer/model.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace scit::importer::own {
inline constexpr float kPi = 3.14159265f;
inline V3 Add(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 Sub(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 Mul(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline V3 Unit(V3 a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-9f ? Mul(a, 1.f / l) : V3{ 0, 1, 0 }; }
inline float Soft(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }

// Where the stripes and the snow lie in the picture "candy".
constexpr float kStripesFrom = 0.03f, kStripesTo = 0.75f, kSnowFrom = 0.83f, kSnowTo = 0.97f;
inline float Grain(int x, int y) {   // smooth noise that repeats with the picture
    const auto at = [](int i, int j) { uint32_t h = uint32_t((i & 31) * 374761393 + (j & 31) * 668265263); h = (h ^ h >> 13) * 1274126177u; return float((h ^ h >> 16) & 255) / 255.f; };
    const float fx = float(x) / 16.f, fy = float(y) / 16.f, tx = fx - std::floor(fx), ty = fy - std::floor(fy);
    const int i = int(fx), j = int(fy);
    return (at(i, j) * (1 - tx) + at(i + 1, j) * tx) * (1 - ty) + (at(i, j + 1) * (1 - tx) + at(i + 1, j + 1) * tx) * ty;
}

struct Maker {
    ModelPart part;
    Maker() { part.texture = "candy"; }
    void Tri(uint32_t a, uint32_t b, uint32_t c) {   // turned outwards by its own normals (the winding of the game's meshes)
        const auto &p = part.v[a], &q = part.v[b], &r = part.v[c];
        const V3 n = Cross(Sub(q.p, p.p), Sub(r.p, p.p));
        if (Dot(n, n) < 1e-14f) return;
        if (Dot(n, Add(p.n, Add(q.n, r.n))) < 0) std::swap(b, c);
        for (uint32_t i : { a, b, c }) part.index.push_back(i);
    }
    // A cane along these points; the last `point` metres run out into a tip (0: a rounded end).
    void Cane(const std::vector<V3>& way, float radius, float point, int around, float spin) {
        std::vector<float> at(way.size(), 0.f);
        for (size_t i = 1; i < way.size(); ++i) at[i] = at[i - 1] + std::sqrt(Dot(Sub(way[i], way[i - 1]), Sub(way[i], way[i - 1])));
        const float whole = at.back(), tile = radius * 6.6f, step = radius * 1.1f;
        const auto place = [&](float d) {
            size_t i = 1;
            while (i + 1 < way.size() && at[i] < d) ++i;
            return Add(way[i - 1], Mul(Sub(way[i], way[i - 1]), std::clamp((d - at[i - 1]) / std::max(1e-5f, at[i] - at[i - 1]), 0.f, 1.f)));
        };
        std::vector<float> stops;   // rings; doubled where the picture starts again
        const int n = std::max(3, int(whole / step));
        for (int i = 0; i <= n; ++i) stops.push_back(whole * float(i) / float(n));
        for (float d = tile; d < whole - 0.02f; d += tile) stops.push_back(d);
        const float end = point > 0 ? whole - point : whole - radius;
        for (int i = 0; i <= 5; ++i) stops.push_back(end + (whole - end) * float(i) / 5.f);
        std::sort(stops.begin(), stops.end());
        stops.erase(std::unique(stops.begin(), stops.end(), [&](float a, float b) { return b - a < 0.004f; }), stops.end());
        V3 side{ 1, 0, 0 };
        int before = -1;
        float turn = spin;
        const auto ring = [&](float d, float v) {
            const V3 dir = Unit(Sub(place(std::min(whole, d + 0.05f)), place(std::max(0.f, d - 0.05f))));
            if (std::fabs(Dot(side, dir)) > 0.98f) side = V3{ 0, 0, 1 };
            side = Unit(Sub(side, Mul(dir, Dot(side, dir))));   // carried along, so the stripes don't twist by themselves
            const V3 up = Cross(dir, side), c = place(d);
            const float f = d <= end ? 0.f : (d - end) / (whole - end);
            const float r = std::max(0.004f, point > 0 ? radius * (1.f - f) * (1.f + 0.35f * f) : radius * std::sqrt(std::max(0.f, 1.f - f * f)));
            const float slope = point > 0 ? (f > 0 ? radius / point : 0.f) : f / std::sqrt(std::max(0.02f, 1.f - f * f));
            const int first = int(part.v.size());
            for (int k = 0; k <= around; ++k) {
                const float a = 2 * kPi * float(k) / float(around) + turn;
                const V3 out = Add(Mul(side, std::cos(a)), Mul(up, std::sin(a)));
                ModelVertex q;
                q.p = Add(c, Mul(out, r));
                q.n = Unit(Add(out, Mul(dir, slope)));
                q.u = kStripesFrom + (kStripesTo - kStripesFrom) * float(k) / float(around);
                q.v = v;
                part.v.push_back(q);
            }
            return first;
        };
        for (size_t i = 0; i < stops.size(); ++i) {
            const float turns = stops[i] / tile, v = turns - std::floor(turns + 1e-3f);
            const bool seam = i > 0 && v < 0.01f;
            const int now = ring(stops[i], seam ? 1.f : std::max(0.f, v));
            if (before >= 0)
                for (int k = 0; k < around; ++k) {
                    const uint32_t a = uint32_t(before + k), b = a + 1, c = uint32_t(now + k), e = c + 1;
                    Tri(a, b, c);
                    Tri(b, e, c);
                }
            before = seam ? ring(stops[i], 0.f) : now;
        }
    }
    // Snow at its foot: a low mound with an uneven edge.
    void Mound(float cx, float cz, float radius, float high, uint32_t seed) {
        constexpr int kAround = 14, kRings = 4;
        const auto edge = [&](int k) { return radius * (0.86f + 0.28f * (Grain(int((k % kAround) * 13 + seed * 7), int(seed * 29)) - 0.2f)); };
        const int first = int(part.v.size());
        for (int j = 0; j <= kRings; ++j) for (int k = 0; k < kAround; ++k) {
            const float f = float(j) / kRings, a = 2 * kPi * float(k) / kAround, r = edge(k) * f;
            ModelVertex q;
            q.p = { cx + r * std::cos(a), high * (1.f - f * f) - 0.06f * f, cz + r * std::sin(a) };
            q.n = Unit({ std::cos(a) * f * 1.4f * high / radius, 1.f - 0.45f * f * f, std::sin(a) * f * 1.4f * high / radius });
            q.u = kSnowFrom + (kSnowTo - kSnowFrom) * (0.5f + 0.5f * f * std::cos(a));
            q.v = 0.5f + 0.2f * f * std::sin(a);
            part.v.push_back(q);
        }
        for (int j = 0; j < kRings; ++j) for (int k = 0; k < kAround; ++k) {
            const uint32_t a = uint32_t(first + j * kAround + k), b = uint32_t(first + j * kAround + (k + 1) % kAround);
            Tri(a, b, a + kAround);
            Tri(b, b + kAround, a + kAround);
        }
    }
    // A stake: from below the snow, leaning towards `dir` degrees.
    void Stake(float x, float z, float dir, float lean, float high, float radius, float below = 0.35f) {
        const float d = dir * kPi / 180, l = lean * kPi / 180;
        const V3 way{ std::cos(d) * std::sin(l), std::cos(l), std::sin(d) * std::sin(l) };
        Cane({ Add({ x, 0, z }, Mul(way, -below)), Add({ x, 0, z }, Mul(way, high)) }, radius, radius * 3.4f, 10, d);
    }
    // A whole cane with its hook: `high` to the top of the hook, which turns towards `dir`.
    void Hook(float x, float z, float dir, float high, float radius, float bow, float round, int around, float lean = 0.f, float below = 0.5f) {
        const float d = dir * kPi / 180;
        std::vector<V3> way{ { x, -below, z }, { x + std::cos(d) * lean, high - bow, z + std::sin(d) * lean } };
        for (int i = 1; i <= 14; ++i) {
            const float a = round * kPi / 180 * float(i) / 14, s = lean + bow * (1.f - std::cos(a));
            way.push_back({ x + std::cos(d) * s, high - bow + bow * std::sin(a), z + std::sin(d) * s });
        }
        Cane(way, radius, 0.f, around, d);
    }
    float Column(int colour) const { return (float(colour) + 0.5f) / 5.f; }
    void Ball(V3 at, float radius, int colour, int around, int rings) {
        const int first = int(part.v.size());
        for (int j = 0; j <= rings; ++j) for (int k = 0; k <= around; ++k) {
            const float t = kPi * float(j) / float(rings), a = 2 * kPi * float(k) / float(around);
            ModelVertex q;
            q.n = { std::sin(t) * std::cos(a), std::cos(t), std::sin(t) * std::sin(a) };
            q.p = Add(at, Mul(q.n, radius));
            q.u = Column(colour) + 0.05f * std::sin(a);
            q.v = 0.02f + 0.96f * float(j) / float(rings);
            part.v.push_back(q);
        }
        const uint32_t row = uint32_t(around + 1);
        for (int j = 0; j < rings; ++j) for (int k = 0; k < around; ++k) { const uint32_t a = uint32_t(first) + uint32_t(j) * row + uint32_t(k); Tri(a, a + 1, a + row); Tri(a + 1, a + 1 + row, a + row); }
    }
    // A star with five points, thick in its middle: ten flat faces on either side.
    void Star(float out, float in, float thick) {
        for (int side = 0; side < 2; ++side) for (int k = 0; k < 10; ++k) {
            const auto rim = [&](int i) { const float a = kPi / 2 + kPi * float(i % 10) / 5, r = i % 2 ? in : out; return V3{ r * std::cos(a), r * std::sin(a), 0 }; };
            const V3 c[3] = { { 0, 0, side ? thick : -thick }, rim(k), rim(k + 1) };
            V3 n = Unit(Cross(Sub(c[1], c[0]), Sub(c[2], c[0])));
            if ((n.z > 0) != (side == 1)) n = Mul(n, -1.f);
            const uint32_t first = uint32_t(part.v.size());
            for (int j = 0; j < 3; ++j) { ModelVertex q; q.p = c[j]; q.n = n; q.u = Column(4) + (j == 0 ? -0.03f : 0.03f); q.v = j == 0 ? 0.05f : k % 2 ? 0.55f : 0.9f; part.v.push_back(q); }
            Tri(first, first + 1, first + 2);
        }
    }
    std::string File(std::vector<ModelPart> more = {}) {
        Model m;
        m.parts.push_back(std::move(part));
        for (auto& p : more) m.parts.push_back(std::move(p));
        Unwrap(m);
        WriteOptions o;   // "candy", "glass" and "toys" are ours, the rest are the game's own pictures
        const auto ours = [](const std::string& n) { return n == "candy" || n == "glass" || n == "toys" ? "sc_" : ""; };
        o.colour = [=](const std::string& n) { return ours(n) + n + "_c"; };
        o.shine = [=](const std::string& n) { return ours(n) + n + "_x"; };
        return WriteCrf(m, o);
    }
};
} // namespace scit::importer::own
