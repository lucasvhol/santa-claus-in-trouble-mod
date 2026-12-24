#include <array>
#include "shooter/baked.hpp"
#include "shooter/original_art.hpp"
// See view_mesh.hpp.
#include "shooter/view_mesh.hpp"
#include "shooter/sfx_voices.hpp"

#include "shooter/paint.hpp"
#include "shooter/santa_arms.hpp"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <cmath>

namespace scit::shooter::vm {
namespace {

constexpr float kPi = 3.14159265f, kRad = kPi / 180.f;

// The toy shop's paints (ARGB).
constexpr uint32_t kRed = 0xFF8A211B, kDarkRed = 0xFF581512, kWhite = 0xFFC4BDAF, kFur = 0xFFBAB4A8, kGold = 0xFFA8842F,
                   kBrass = 0xFF75591F, kWood = 0xFF5C3A22, kDarkWood = 0xFF362119, kGreen = 0xFF27502F, kDarkGreen = 0xFF193620,
                   kBlack = 0xFF1B1918, kSteel = 0xFF636970, kSkin = 0xFFC2916F, kFlashA = 0xFFFFF3B0, kFlashB = 0xFFFFC23C,
                   kGun = 0xFF3A3E44, kGunDark = 0xFF24262A;

void Apply(const M34& m, const float p[3], float o[3]) {
    for (int i = 0; i < 3; ++i) o[i] = m.r[i][0] * p[0] + m.r[i][1] * p[1] + m.r[i][2] * p[2] + m.r[i][3];
}
void Turn(const M34& m, const float n[3], float o[3]) {
    for (int i = 0; i < 3; ++i) o[i] = m.r[i][0] * n[0] + m.r[i][1] * n[1] + m.r[i][2] * n[2];
    const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
    if (l > 1e-6f) { o[0] /= l; o[1] /= l; o[2] /= l; }
}

// Builds one part: solids are added in the frame set by `at`.
struct Maker {
    Part& part;
    M34 at;
    bool ownUv = false;       // the solid being built gives its own u, v (su, sv); else by the side a corner faces
    float su = 0.f, sv = 0.f;
    uint16_t Add(const float p[3], const float n[3], uint32_t c) {
        Vtx v{};
        Apply(at, p, v.p);
        // Normals go through the inverse transpose; the frames here only turn, move and scale along the axes.
        float s[3], sn[3];
        for (int k = 0; k < 3; ++k) s[k] = at.r[0][k] * at.r[0][k] + at.r[1][k] * at.r[1][k] + at.r[2][k] * at.r[2][k];
        for (int i = 0; i < 3; ++i) sn[i] = at.r[i][0] * n[0] / std::max(s[0], 1e-9f) + at.r[i][1] * n[1] / std::max(s[1], 1e-9f) + at.r[i][2] * n[2] / std::max(s[2], 1e-9f);
        const float l = std::sqrt(sn[0] * sn[0] + sn[1] * sn[1] + sn[2] * sn[2]);
        for (int i = 0; i < 3; ++i) v.n[i] = l > 1e-9f ? sn[i] / l : n[i];
        v.c = c;
        const float per = paint::kPerMetre[std::clamp(part.mat, 0, int(paint::kMats) - 1)];
        if (ownUv) { v.u = su; v.v = sv; }
        else {
            // Laid on from the side the corner faces, in the solid's own measure (so the grain runs along the piece).
            const float ax = std::fabs(n[0]), ay = std::fabs(n[1]), az = std::fabs(n[2]);
            const float len[3] = { std::sqrt(s[0]), std::sqrt(s[1]), std::sqrt(s[2]) };
            if (ax >= ay && ax >= az) { v.u = p[2] * len[2] * per; v.v = p[1] * len[1] * per; }
            else if (ay >= az) { v.u = p[2] * len[2] * per; v.v = p[0] * len[0] * per; }
            else { v.u = p[0] * len[0] * per; v.v = p[1] * len[1] * per; }
        }
        part.v.push_back(v);
        return uint16_t(part.v.size() - 1);
    }
    void Tri(uint16_t a, uint16_t b, uint16_t c) { part.ix.push_back(a); part.ix.push_back(b); part.ix.push_back(c); }
    void Quad(uint16_t a, uint16_t b, uint16_t c, uint16_t d) { Tri(a, b, c); Tri(a, c, d); }

    // A box around (cx, cy, cz) with half sizes; `bevel` cuts the long edges a little so it reads as painted wood.
    void Box(float cx, float cy, float cz, float hx, float hy, float hz, uint32_t c) {
        static const float f[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        for (const auto& n : f) {
            // Two axes across the face.
            const float u[3] = { n[1], n[2], n[0] }, w[3] = { n[2], n[0], n[1] };
            uint16_t q[4];
            static const float sg[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
            for (int k = 0; k < 4; ++k) {
                const float d[3] = { n[0] + u[0] * sg[k][0] + w[0] * sg[k][1], n[1] + u[1] * sg[k][0] + w[1] * sg[k][1], n[2] + u[2] * sg[k][0] + w[2] * sg[k][1] };
                const float p[3] = { cx + d[0] * hx, cy + d[1] * hy, cz + d[2] * hz };
                q[k] = Add(p, n, c);
            }
            Quad(q[0], q[1], q[2], q[3]);
        }
    }
    // v58: a box with its edges and corners rounded off by `r`, and its sides in a grid fine enough for a highlight to show.
    void RBox(float cx, float cy, float cz, float hx, float hy, float hz, float r, uint32_t c, float cell = 0.012f) {
        r = std::min({ r, hx, hy, hz });
        const float h[3] = { hx, hy, hz }, cen[3] = { cx, cy, cz };
        // The six sides as grids over the whole box; every corner is pulled onto the rounded shape and gets its normal from it.
        for (int axis = 0; axis < 3; ++axis)
            for (int sign = -1; sign <= 1; sign += 2) {
                const int ua = (axis + 1) % 3, va = (axis + 2) % 3;
                const int nu = std::clamp(int(2.f * h[ua] / cell + 0.5f), 2, 14), nv = std::clamp(int(2.f * h[va] / cell + 0.5f), 2, 14);
                std::vector<uint16_t> grid(size_t(nu + 1) * (nv + 1));
                for (int j = 0; j <= nv; ++j)
                    for (int i = 0; i <= nu; ++i) {
                        float q[3];
                        q[axis] = float(sign) * h[axis];
                        q[ua] = -h[ua] + 2.f * h[ua] * float(i) / float(nu);
                        q[va] = -h[va] + 2.f * h[va] * float(j) / float(nv);
                        // The nearest point of the box shrunk by r, and from there r outward.
                        float in[3], n[3], l = 0.f;
                        for (int k = 0; k < 3; ++k) { in[k] = std::clamp(q[k], -(h[k] - r), h[k] - r); n[k] = q[k] - in[k]; l += n[k] * n[k]; }
                        l = std::sqrt(l);
                        if (l < 1e-7f) { n[0] = n[1] = n[2] = 0.f; n[axis] = float(sign); l = 1.f; }
                        float pp[3];
                        for (int k = 0; k < 3; ++k) { n[k] /= l; pp[k] = cen[k] + in[k] + n[k] * r; }
                        grid[size_t(j) * (nu + 1) + i] = Add(pp, n, c);
                    }
                for (int j = 0; j < nv; ++j)
                    for (int i = 0; i < nu; ++i) {
                        const size_t a = size_t(j) * (nu + 1) + i, b = a + nu + 1;
                        Quad(grid[a], grid[a + 1], grid[b + 1], grid[b]);
                    }
            }
    }
    // A round bar along z from z0 (radius r0) to z1 (radius r1), centred on (cx, cy). Colour by a function of (ring, segment)
    // when `stripes` > 0: a candy twist of that many turns of two colours.
    void Bar(float cx, float cy, float z0, float z1, float r0, float r1, uint32_t c, int seg = 14, bool capA = true, bool capB = true,
             uint32_t c2 = 0, int rings = 1, float twist = 0.f) {
        const float slope = (r0 - r1) / std::max(1e-5f, std::fabs(z1 - z0));
        for (int r = 0; r < rings; ++r) {
            const float ta = float(r) / float(rings), tb = float(r + 1) / float(rings);
            const float za = z0 + (z1 - z0) * ta, zb = z0 + (z1 - z0) * tb, ra = r0 + (r1 - r0) * ta, rb = r0 + (r1 - r0) * tb;
            for (int s = 0; s < seg; ++s) {
                const float a0 = 2 * kPi * float(s) / float(seg), a1 = 2 * kPi * float(s + 1) / float(seg);
                uint32_t col = c;
                if (c2) {
                    const float turn = (float(s) + 0.5f) / float(seg) + twist * (ta + tb) * 0.5f;
                    col = (int(std::floor(turn * 4.f)) & 1) ? c2 : c;
                }
                const float n0[3] = { std::cos(a0), std::sin(a0), slope }, n1[3] = { std::cos(a1), std::sin(a1), slope };
                const float p00[3] = { cx + std::cos(a0) * ra, cy + std::sin(a0) * ra, za }, p10[3] = { cx + std::cos(a1) * ra, cy + std::sin(a1) * ra, za };
                const float p01[3] = { cx + std::cos(a0) * rb, cy + std::sin(a0) * rb, zb }, p11[3] = { cx + std::cos(a1) * rb, cy + std::sin(a1) * rb, zb };
                // Around it a whole number of times, so there is no seam; along it by its length.
                const float per = paint::kPerMetre[std::clamp(part.mat, 0, int(paint::kMats) - 1)];
                const float around = std::max(1.f, std::round(2.f * kPi * std::max(r0, r1) * per));
                const float u0 = around * float(s) / float(seg), u1 = around * float(s + 1) / float(seg);
                ownUv = true;
                su = za * per; sv = u0; const uint16_t i00 = Add(p00, n0, col);
                sv = u1; const uint16_t i10 = Add(p10, n1, col);
                su = zb * per; const uint16_t i11 = Add(p11, n1, col);
                sv = u0; const uint16_t i01 = Add(p01, n0, col);
                ownUv = false;
                Quad(i00, i10, i11, i01);
            }
        }
        for (int end = 0; end < 2; ++end) {
            if (!(end ? capB : capA)) continue;
            const float z = end ? z1 : z0, r = end ? r1 : r0, n[3] = { 0, 0, end ? 1.f : -1.f };
            if (r < 1e-5f) continue;
            const float pc[3] = { cx, cy, z };
            const uint16_t mid = Add(pc, n, c);
            for (int s = 0; s < seg; ++s) {
                const float a0 = 2 * kPi * float(s) / float(seg), a1 = 2 * kPi * float(s + 1) / float(seg);
                const float p0[3] = { cx + std::cos(a0) * r, cy + std::sin(a0) * r, z }, p1[3] = { cx + std::cos(a1) * r, cy + std::sin(a1) * r, z };
                Tri(mid, Add(p0, n, c), Add(p1, n, c));
            }
        }
    }
    // v81: a body turned on a lathe about the line through (cx, cy) along z: `n` rings of (z, radius), each with the
    // colour of the band up to the next. `waves` > 0 crimps it: a ring's radius goes in and out that many times round
    // it, by its `crimp` share (a paper frill, a star-shaped mouth).
    struct Turned { float z, r; uint32_t c; float crimp; };
    void Lathe(float cx, float cy, const Turned* p, int n, int seg = 32, int waves = 0, bool capA = true, bool capB = true) {
        const float per = paint::kPerMetre[std::clamp(part.mat, 0, int(paint::kMats) - 1)];
        const auto rad = [&](int i, float a) { return p[i].r * (1.f + (waves ? p[i].crimp * std::cos(float(waves) * a) : 0.f)); };
        const auto slope = [&](int i) {   // -dr/dz there, from its neighbours
            const int a = std::max(0, i - 1), b = std::min(n - 1, i + 1);
            return -(p[b].r - p[a].r) / std::max(1e-5f, p[b].z - p[a].z);
        };
        for (int i = 0; i + 1 < n; ++i)
            for (int s = 0; s < seg; ++s) {
                const float a0 = 2 * kPi * float(s) / float(seg), a1 = 2 * kPi * float(s + 1) / float(seg);
                const float s0 = std::clamp(slope(i), -3.f, 3.f), s1 = std::clamp(slope(i + 1), -3.f, 3.f);
                // Add the tangential component -dr/dAngle / radius for fluted metal.
                const auto normal=[&](int row,float angle,float dz,float out[3]){
                    const float c=std::cos(angle), sn=std::sin(angle);
                    const float q=p[row].crimp, wave=float(waves)*angle;
                    const float tangent=waves?q*float(waves)*std::sin(wave)/std::max(.1f,1.f+q*std::cos(wave)):0.f;
                    out[0]=c-sn*tangent; out[1]=sn+c*tangent; out[2]=dz;
                };
                float n00[3],n10[3],n01[3],n11[3];
                normal(i,a0,s0,n00); normal(i,a1,s0,n10);
                normal(i+1,a0,s1,n01); normal(i+1,a1,s1,n11);
                const float p00[3] = { cx + std::cos(a0) * rad(i, a0), cy + std::sin(a0) * rad(i, a0), p[i].z }, p10[3] = { cx + std::cos(a1) * rad(i, a1), cy + std::sin(a1) * rad(i, a1), p[i].z };
                const float p01[3] = { cx + std::cos(a0) * rad(i + 1, a0), cy + std::sin(a0) * rad(i + 1, a0), p[i + 1].z }, p11[3] = { cx + std::cos(a1) * rad(i + 1, a1), cy + std::sin(a1) * rad(i + 1, a1), p[i + 1].z };
                ownUv = true;
                su = p[i].z * per; sv = float(s) / float(seg) * 2.f; const uint16_t i00 = Add(p00, n00, p[i].c);
                sv = float(s + 1) / float(seg) * 2.f; const uint16_t i10 = Add(p10, n10, p[i].c);
                su = p[i + 1].z * per; const uint16_t i11 = Add(p11, n11, p[i].c);
                sv = float(s) / float(seg) * 2.f; const uint16_t i01 = Add(p01, n01, p[i].c);
                ownUv = false;
                Quad(i00, i10, i11, i01);
            }
        for (int end = 0; end < 2; ++end) {
            if (!(end ? capB : capA)) continue;
            const int i = end ? n - 1 : 0;
            if (p[i].r < 1e-5f) continue;
            const float nn[3] = { 0, 0, end ? 1.f : -1.f }, pc[3] = { cx, cy, p[i].z };
            const uint32_t c = p[end ? std::max(0, n - 2) : 0].c;
            const uint16_t mid = Add(pc, nn, c);
            for (int s = 0; s < seg; ++s) {
                const float a0 = 2 * kPi * float(s) / float(seg), a1 = 2 * kPi * float(s + 1) / float(seg);
                const float p0[3] = { cx + std::cos(a0) * rad(i, a0), cy + std::sin(a0) * rad(i, a0), p[i].z }, p1[3] = { cx + std::cos(a1) * rad(i, a1), cy + std::sin(a1) * rad(i, a1), p[i].z };
                Tri(mid, Add(p0, nn, c), Add(p1, nn, c));
            }
        }
    }
    // A ball with its own radius along each axis.
    void Ball(float cx, float cy, float cz, float rx, float ry, float rz, uint32_t c, int seg = 12, int rows = 8) {
        std::vector<uint16_t> grid(size_t(seg + 1) * (rows + 1));
        for (int j = 0; j <= rows; ++j) {
            const float v = kPi * float(j) / float(rows), sv = std::sin(v), cv = std::cos(v);
            for (int i = 0; i <= seg; ++i) {
                const float u = 2 * kPi * float(i) / float(seg);
                const float d[3] = { std::cos(u) * sv, cv, std::sin(u) * sv };
                const float p[3] = { cx + d[0] * rx, cy + d[1] * ry, cz + d[2] * rz };
                const float n[3] = { d[0] / rx, d[1] / ry, d[2] / rz };
                const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                const float nn[3] = { n[0] / l, n[1] / l, n[2] / l };
                const float per = paint::kPerMetre[std::clamp(part.mat, 0, int(paint::kMats) - 1)];
                ownUv = true;
                su = std::max(1.f, std::round(2.f * kPi * std::max(rx, rz) * per)) * float(i) / float(seg);
                this->sv = kPi * ry * per * float(j) / float(rows);
                grid[size_t(j) * (seg + 1) + i] = Add(p, nn, c);
                ownUv = false;
            }
        }
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < seg; ++i) {
                const size_t a = size_t(j) * (seg + 1) + i, b = a + seg + 1;
                Quad(grid[a], grid[a + 1], grid[b + 1], grid[b]);
            }
    }
    // A ring (a torus) lying in the plane across z, centred on (cx, cy, cz).
    void Ring(float cx, float cy, float cz, float big, float thin, uint32_t c, int seg = 16, int tube = 8, float from = 0.f, float to = 360.f) {
        for (int s = 0; s < seg; ++s) {
            const float a0 = (from + (to - from) * float(s) / float(seg)) * kRad, a1 = (from + (to - from) * float(s + 1) / float(seg)) * kRad;
            for (int t = 0; t < tube; ++t) {
                const float b0 = 2 * kPi * float(t) / float(tube), b1 = 2 * kPi * float(t + 1) / float(tube);
                auto at2 = [&](float a, float b, float p[3], float n[3]) {
                    n[0] = std::cos(a) * std::cos(b); n[1] = std::sin(a) * std::cos(b); n[2] = std::sin(b);
                    p[0] = cx + std::cos(a) * big + n[0] * thin; p[1] = cy + std::sin(a) * big + n[1] * thin; p[2] = cz + n[2] * thin;
                };
                float p[4][3], n[4][3];
                at2(a0, b0, p[0], n[0]); at2(a1, b0, p[1], n[1]); at2(a1, b1, p[2], n[2]); at2(a0, b1, p[3], n[3]);
                Quad(Add(p[0], n[0], c), Add(p[1], n[1], c), Add(p[2], n[2], c), Add(p[3], n[3], c));
            }
        }
    }
    // A flat star facing -z (toward the eye), for the flash.
    // v64: a flat piece cut from sheet metal, standing in the frame's y-z plane. `pts`: its outline's corners as (z, y,
    // half its thickness there: next to nothing at a cutting edge); (mz, my) is where it is thickest, `mh` half of that.
    // Every face is flat and has its own corners, so the grind lines are sharp.
    void Sheet(const float (*pts)[3], int n, float mz, float my, float mh, uint32_t c, uint32_t dark) {
        const auto face = [&](const float* a, const float* b, const float* d, const float want[3], uint32_t ca, uint32_t cb, uint32_t cd) {
            const float e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { d[0] - a[0], d[1] - a[1], d[2] - a[2] };
            float nn[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
            const float l = std::sqrt(nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2]);
            if (l < 1e-12f) return;
            const bool with = nn[0] * want[0] + nn[1] * want[1] + nn[2] * want[2] > 0.f;
            for (int k = 0; k < 3; ++k) nn[k] = (with ? nn[k] : -nn[k]) / l;
            const uint16_t ia = Add(a, nn, ca), ib = Add(b, nn, cb), id = Add(d, nn, cd);
            if (with) Tri(ia, id, ib); else Tri(ia, ib, id);   // (as the other solids here wind theirs)
        };
        for (int i = 0; i < n; ++i) {
            const float* a = pts[i];
            const float* b = pts[(i + 1) % n];
            for (int side = -1; side <= 1; side += 2) {
                const float f = float(side), p0[3] = { f * mh, my, mz }, p1[3] = { f * a[2], a[1], a[0] }, p2[3] = { f * b[2], b[1], b[0] }, want[3] = { f, 0.f, 0.f };
                face(p0, p1, p2, want, c, a[2] < 0.0006f ? dark : c, b[2] < 0.0006f ? dark : c);
            }
            if (a[2] > 0.0006f || b[2] > 0.0006f) {   // its rim, where it has a thickness
                const float q0[3] = { a[2], a[1], a[0] }, q1[3] = { b[2], b[1], b[0] }, q2[3] = { -b[2], b[1], b[0] }, q3[3] = { -a[2], a[1], a[0] };
                const float want[3] = { 0.f, (a[1] + b[1]) * 0.5f - my, (a[0] + b[0]) * 0.5f - mz };
                face(q0, q1, q2, want, dark, dark, dark);
                face(q0, q2, q3, want, dark, dark, dark);
            }
        }
    }
    void Star(float cx, float cy, float cz, float outer, float inner, int points, uint32_t mid, uint32_t tip, float turn = 0.f) {
        const float n[3] = { 0, 0, -1 }, pc[3] = { cx, cy, cz };
        const uint16_t m = Add(pc, n, mid);
        for (int i = 0; i < points * 2; ++i) {
            const float a0 = turn + kPi * float(i) / float(points), a1 = turn + kPi * float(i + 1) / float(points);
            const float r0 = (i & 1) ? inner : outer, r1 = (i & 1) ? outer : inner;
            const float p0[3] = { cx + std::cos(a0) * r0, cy + std::sin(a0) * r0, cz }, p1[3] = { cx + std::cos(a1) * r1, cy + std::sin(a1) * r1, cz };
            Tri(m, Add(p0, n, (i & 1) ? mid : tip), Add(p1, n, (i & 1) ? tip : mid));
        }
    }
};

// Santa's right arm, holding a grip whose top is at the origin and which leans back by `lean` degrees: the mitten around
// the grip, the fur cuff, and the sleeve going down and back out of the picture.
// v58: Santa's own arms (santa_arms.hpp), when the game's model could be read. A weapon asks for one while it is built;
// it becomes a part of its own, in his own picture, once the weapon is done.
const arms::Arm* g_boot[2] = {};  // v105: right, left
const arms::Arm* g_arm[3] = {};   // right; left under a fore-end; v64: left under the pistol
// For the picture tool, to try a framing without building again: added to where the weapon is held (x, y, z, yaw, pitch),
// and the arms' directions (right x y z, left x y z) when [5] is not 0; the hand's pose; the hand's place on the grip.
float g_try[32] = {};
#include "shooter/view_mesh_hand.inc"
// v66: a hand asked for while a weapon is built: which piece it rides on, which hand, where its own frame is in the
// weapon (view_mesh_hand.inc; a left hand's includes the mirror), and how it is closed.
struct ArmAsk { int id; int side; M34 at; hand::Pose pose; };
std::vector<ArmAsk> g_asks;
void AddArms(Model& mo) {
    for (const ArmAsk& ask : g_asks) {
        const int hd = ask.side != 0 ? 1 : 0;
        const hand::Mesh mesh = hand::Make(ask.pose);
        Part glove;
        glove.id = ask.id;
        glove.arm = true;
        glove.hand = hd;
        glove.mat = paint::kGlove;
        glove.v.reserve(mesh.v.size());
        for (const Vtx& v : mesh.v) {
            Vtx o = v;
            Apply(ask.at, v.p, o.p);
            Turn(ask.at, v.n, o.n);
            glove.v.push_back(o);
        }
        glove.ix = mesh.ix;
        if (hd == 1) for (size_t i = 0; i + 2 < glove.ix.size(); i += 3) std::swap(glove.ix[i + 1], glove.ix[i + 2]);   // a mirror image: the other way round
        // Where the glove ends and the sleeve begins, the way back along the arm, and where its rod is.
        const hand::V3 r = hand::RodAt(ask.pose);
        const float wrist[3] = { 0.f, 0.f, -0.016f }, back[3] = { 0.f, 0.f, -1.f }, rod[3] = { r.x, r.y, r.z };
        float w[3], b[3], c[3];
        Apply(ask.at, wrist, w);
        Turn(ask.at, back, b);
        Apply(ask.at, rod, c);
        mo.armPart[hd] = ask.id;
        mo.wristR[hd] = hand::kWristR * 0.92f;
        for (int k = 0; k < 3; ++k) { mo.wrist[hd][k] = w[k]; mo.armBack[hd][k] = b[k]; }
        if (hd == 1) { for (int k = 0; k < 3; ++k) mo.left[k] = c[k]; mo.hasLeft = true; }
        else for (int k = 0; k < 3; ++k) { mo.fist[k] = c[k]; mo.fore[k] = b[k]; }
        mo.parts.push_back(std::move(glove));
    }
    g_asks.clear();
}
// A hand's frame set on a rod: `c` the rod's middle in the weapon, `base` how the hand's axes lie there, then turned
// about the rod (`round`, degrees) and about the palm's own direction (`across`: the rod crosses the palm at a slant).
M34 HandOn(const float c[3], const M34& base, const hand::Pose& pose, float round, float across, bool mirror) {
    const hand::V3 r = hand::RodAt(pose);
    M34 m = Mul(Move(c[0], c[1], c[2]), Mul(base, Mul(RotX(round), Mul(Move(0.f, r.y, 0.f), Mul(RotY(across), Move(0.f, -r.y, 0.f))))));
    m = Mul(m, Move(-r.x, -r.y, -r.z));
    if (mirror) m = Mul(m, Scale(-1.f, 1.f, 1.f));
    return m;
}
M34 Axes(float xx, float xy, float xz, float yx, float yy, float yz, float zx, float zy, float zz) {   // where the hand's x, y and z point
    M34 m;
    m.r[0][0] = xx; m.r[1][0] = xy; m.r[2][0] = xz;
    m.r[0][1] = yx; m.r[1][1] = yy; m.r[2][1] = yz;
    m.r[0][2] = zx; m.r[1][2] = zy; m.r[2][2] = zz;
    return m;
}

// His right hand around a grip that leans by `lean`: the grip lies across his palm, the thumb's side up, the fingers
// around its front, the wrist behind it and lower. `around`: a round grip straight up (the knife), held as a hammer is.
void RightArm(Part& fixed, float lean, bool around = false, float rod = 0.0165f, bool cane = false) {
    hand::Pose pose;
    pose.rod = around ? 0.0112f : rod;
    pose.index = around ? 1.f : 1.9f;                                    // at the trigger: not closed like the others
    pose.seat = around ? 0.30f : 0.50f;
    if (around) { pose.thumb1 = { -0.10f, -0.72f, 0.68f }; pose.thumb2 = { 0.45f, -0.75f, 0.48f }; }   // over the fingers
    else { pose.thumb1 = { -0.12f, -0.74f, 0.66f }; pose.thumb2 = { 0.22f, -0.50f, 0.84f }; }          // around to the other side, forward and down
    const float mid[3] = { 0.f, around ? -0.046f : -0.048f, around ? 0.f : 0.002f };
    float c[3];
    Apply(RotX(lean), mid, c);
    const M34 base = Mul(RotX(lean), Axes(0.f, -1.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f));
    g_asks.push_back({ fixed.id, 0, HandOn(c, base, pose, (cane ? -8.f : around ? 18.f : 24.f) + g_try[13], (cane ? -23.f : around ? 14.f : -20.f) + g_try[14], false), pose });
}

void Flash(Part& flash, int points, float size);

// v58: a weapon's piece with its own surface. Pieces with the same id move together.
Part& On(Model& mo, int id, int mat, bool glow = false) {
    for (Part& p : mo.parts) if (p.id == id && p.mat == mat && p.glow == glow) return p;
    mo.parts.emplace_back();   // (the models reserve their room first, so the pieces already handed out stay where they are)
    Part& p = mo.parts.back();
    p.id = id; p.mat = mat; p.glow = glow;
    return p;
}

// v58: the corners where pieces meet are darker, as dust and shadow gather there. Worked out once per weapon: a corner
// with much of the weapon close in front of it gets less light. Kept in the corners' colours.
void Shade(Model& mo) {
    struct P { float p[3]; };
    std::vector<P> all;
    for (const Part& part : mo.parts) {
        if (part.glow || part.arm) continue;
        for (size_t i = 0; i + 2 < part.ix.size(); i += 3) {   // the middles of the triangles stand for the surface
            P m{};
            for (int k = 0; k < 3; ++k) m.p[k] = (part.v[part.ix[i]].p[k] + part.v[part.ix[i + 1]].p[k] + part.v[part.ix[i + 2]].p[k]) / 3.f;
            all.push_back(m);
        }
    }
    constexpr float kReach = 0.022f;
    // v82: the middles sorted into boxes one reach wide, so a corner asks only the boxes around it (the same answer
    // as asking them all, in a small part of the time: the Festive weapons have many more corners).
    const auto boxOf = [](float x) { return int(std::floor(x / kReach)); };
    const auto keyOf = [](int x, int y, int z) { return (uint64_t(uint32_t(x) & 0x1FFFFF) << 42) | (uint64_t(uint32_t(y) & 0x1FFFFF) << 21) | uint64_t(uint32_t(z) & 0x1FFFFF); };
    std::unordered_map<uint64_t, std::vector<P>> boxes;
    for (const P& q : all) boxes[keyOf(boxOf(q.p[0]), boxOf(q.p[1]), boxOf(q.p[2]))].push_back(q);
    std::vector<P> near;
    for (Part& part : mo.parts) {
        if (part.glow || part.arm) continue;
        for (Vtx& v : part.v) {
            near.clear();
            for (int bx = -2; bx <= 2; ++bx)
                for (int by = -2; by <= 2; ++by)
                    for (int bz = -2; bz <= 2; ++bz) {
                        const auto it = boxes.find(keyOf(boxOf(v.p[0]) + bx, boxOf(v.p[1]) + by, boxOf(v.p[2]) + bz));
                        if (it != boxes.end()) near.insert(near.end(), it->second.begin(), it->second.end());
                    }
            // Eight directions around the corner's own; how many of them have something close.
            float open = 0.f, total = 0.f;
            float t1[3] = { v.n[1], -v.n[0], 0.f };
            if (std::fabs(v.n[2]) > 0.9f) { t1[0] = 1.f; t1[1] = 0.f; t1[2] = 0.f; }
            const float l1 = std::sqrt(t1[0] * t1[0] + t1[1] * t1[1] + t1[2] * t1[2]);
            for (float& k : t1) k /= std::max(l1, 1e-6f);
            const float t2[3] = { v.n[1] * t1[2] - v.n[2] * t1[1], v.n[2] * t1[0] - v.n[0] * t1[2], v.n[0] * t1[1] - v.n[1] * t1[0] };
            float hit[9] = {};
            for (const P& q : near) {
                const float d[3] = { q.p[0] - v.p[0], q.p[1] - v.p[1], q.p[2] - v.p[2] };
                const float dn = d[0] * v.n[0] + d[1] * v.n[1] + d[2] * v.n[2];
                if (dn < 0.0035f || dn > kReach) continue;
                const float d1 = d[0] * t1[0] + d[1] * t1[1] + d[2] * t1[2], d2 = d[0] * t2[0] + d[1] * t2[1] + d[2] * t2[2];
                const float side = std::sqrt(d1 * d1 + d2 * d2);
                if (side > kReach) continue;
                const float w = 1.f - std::max(dn, side) / kReach;
                int slot = 8;                                       // straight ahead
                if (side > dn * 0.6f) slot = int((std::atan2(d2, d1) + kPi) / (2.f * kPi) * 8.f) & 7;
                hit[slot] = std::max(hit[slot], w);
            }
            for (int k = 0; k < 9; ++k) { const float w = k == 8 ? 2.f : 1.f; open += w * (1.f - hit[k]); total += w; }
            const float visibility=open/total;
            const float light=.41f+.59f*visibility*(1.10f-.10f*visibility);
            const auto ch = [&](int shift) { return uint32_t(float((v.c >> shift) & 255) * light + 0.5f) << shift; };
            v.c = (v.c & 0xFF000000u) | ch(16) | ch(8) | ch(0);
        }
    }
}

// His left hand. which 1: under a fore-end that runs forward through (0, y, z): the palm under it, the fingers up its
// far side, the thumb up the near side, the wrist below and to the left. which 2: around his other fist on a pistol.
void LeftArm(Part& part, float y, float z, int which = 1, float rod = 0.0190f, float roll = -38.f, float across = 36.f) {
    hand::Pose pose;
    if (which == 2) {
        pose.rod = 0.034f;
        pose.seat = 0.55f;
        pose.thumb1 = { -0.30f, -0.55f, 0.78f }; pose.thumb2 = { 0.05f, -0.50f, 0.86f };
        const float c[3] = { 0.f, y + 0.012f, z };
        const M34 base = Axes(0.f, 1.f, 0.f, -1.f, 0.f, 0.f, 0.f, 0.f, 1.f);
        g_asks.push_back({ part.id, 1, HandOn(c, base, pose, 20.f + g_try[23], 30.f + g_try[24], true), pose });
        return;
    }
    pose.rod = rod;
    pose.seat = 0.85f;                                                   // the fore-end lies in his palm
    pose.open = 1.35f;                                                   // cupped under it: no fingertips over its top
    pose.thumb1 = { -0.50f, -0.62f, 0.60f }; pose.thumb2 = { -0.15f, -0.90f, 0.40f };   // up the near side
    const float c[3] = { 0.f + g_try[20], y + g_try[21], z + g_try[22] };
    const M34 base = Axes(0.f, 0.f, 1.f, 0.f, -1.f, 0.f, 1.f, 0.f, 0.f);
    g_asks.push_back({ part.id, 1, HandOn(c, base, pose, roll + g_try[23], across + g_try[24], true), pose });
}
// Carry the SMG by the rail below the barrel. Reloads use the same grip anchor.
void SmgSupport(Part& fixed, Maker& metal, Maker& enamel, uint32_t body, uint32_t trim) {
    enamel.RBox(0,.001f,.215f,.012f,.015f,.047f,.006f,body);
    metal.RBox(0,-.010f,.215f,.013f,.005f,.049f,.003f,trim);
    for(float z:{.174f,.256f})
        metal.RBox(0,.005f,z,.013f,.010f,.002f,.0015f,trim);
    LeftArm(fixed,-.014f,.215f,1,.019f,-15.f,22.f);
}
void Flash(Part& flash, int points, float size) {
    flash.id = kFlash;
    flash.glow = true;
    Maker f{ flash, M34{} };
    f.Star(0.f, 0.f, 0.f, 0.062f * size, 0.022f * size, points, kFlashA, kFlashB, 0.2f);   // v63: smaller
    f.Star(0.f, 0.f, 0.004f, 0.036f * size, 0.013f * size, 4, 0xFFFFFFFF, kFlashA, 0.6f);
}
// v58: a weapon's pieces by surface.
struct Kit {
    Model& mo;
    Maker operator()(int mat, int id = kFixed, const M34& at = M34{}) const { return Maker{ On(mo, id, mat), at }; }
};
// A grip leaning back under the origin, as the pistol's: stained wood, darker cheeks held by two screws, an iron cap.
void Grip(Model& mo, float lean, uint32_t wood, uint32_t inlay, uint32_t cap) {
    const M34 at = RotX(lean);
    Maker g{ On(mo, kFixed, paint::kWood), at };
    g.RBox(0.f, -0.050f, 0.f, 0.0160f, 0.056f, 0.0245f, 0.0095f, wood);
    g.RBox(0.f, -0.052f, -0.001f, 0.0176f, 0.038f, 0.0155f, 0.0050f, inlay);
    Maker c{ On(mo, kFixed, paint::kMetal), at };
    c.RBox(0.f, -0.108f, 0.f, 0.0186f, 0.0062f, 0.0272f, 0.0045f, cap);
    for (int i = 0; i < 2; ++i) {
        Maker sc{ c.part, Mul(at, Mul(Move(0.f, -0.028f - 0.048f * float(i), -0.001f), RotY(90.f))) };
        sc.Bar(0.f, 0.f, -0.0186f, 0.0186f, 0.0034f, 0.0034f, kSteel, 10);
    }
}
void Guard(Model& mo, float z, uint32_t c) {
    Maker g{ On(mo, kFixed, paint::kMetal), Mul(Move(0.f, -0.006f, z), RotY(90.f)) };
    g.Ring(0.f, 0.f, 0.f, 0.0225f, 0.0034f, c, 18, 8, 180.f, 360.f);
    Maker t{ g.part, Mul(Move(0.f, -0.004f, z - 0.003f), RotX(-16.f)) };
    t.RBox(0.f, 0.f, 0.f, 0.0028f, 0.0115f, 0.0034f, 0.0022f, kSteel, 0.02f);
}
// A shoulder stock going back and a little down from the body, with an iron plate at its end.
void Stock(Model& mo, float y, float z, float len, uint32_t wood) {
    const M34 at = Mul(Move(0.f, y, z), RotX(-10.f));
    Maker g{ On(mo, kFixed, paint::kWood), at };
    g.RBox(0.f, -0.006f, -len * 0.5f, 0.0150f, 0.0200f, len * 0.5f, 0.0080f, wood);
    g.RBox(0.f, -0.020f, -len * 0.78f, 0.0140f, 0.0240f, len * 0.22f, 0.0080f, wood);
    Maker c{ On(mo, kFixed, paint::kMetal), at };
    c.RBox(0.f, -0.014f, -len - 0.003f, 0.0158f, 0.0300f, 0.0040f, 0.0030f, kGun, 0.02f);
    c.RBox(0.f, -0.006f, -0.004f, 0.0162f, 0.0212f, 0.0050f, 0.0030f, kGunDark, 0.02f);
}
// Small round heads of rivets or pins along a side (both sides).
void Rivets(Maker& m, float x, float y, float z0, float step, int n, uint32_t c) {
    for (int i = 0; i < n; ++i)
        for (int sgn = -1; sgn <= 1; sgn += 2) m.Ball(x * float(sgn), y, z0 + step * float(i), 0.0020f, 0.0030f, 0.0030f, c, 6, 4);
}

// ---- v63, the Cracker Pistol: a slim service automatic of worn blued steel with walnut cheeks. What is left of the
// nutcracker: a thin red line along the slide, a brass star on the grip, a spur hammer. Both hands on it. ----
Model MakePistol() {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kHammer;
    const float lean = -14.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    // The frame under the slide, its rails, the tang over his hand.
    met.RBox(0.f, 0.0100f, 0.066f, 0.0150f, 0.0090f, 0.094f, 0.0040f, kGunDark);
    met.RBox(0.f, 0.0130f, -0.036f, 0.0105f, 0.0060f, 0.0130f, 0.0040f, kGunDark);
    met.RBox(0.f, 0.0015f, 0.110f, 0.0128f, 0.0030f, 0.0400f, 0.0020f, kGun, 0.03f);           // the rail under the front
    Rivets(met, 0.0152f, 0.0100f, 0.020f, 0.050f, 2, kSteel);                                  // its two pins
    // The barrel's end and the spring's guide under it, looking out of the slide.
    met.Bar(0.f, 0.0340f, 0.180f, 0.196f, 0.0082f, 0.0082f, kSteel, 16);
    plain.Bar(0.f, 0.0340f, 0.1962f, 0.1966f, 0.0052f, 0.0052f, kBlack, 14);
    met.Bar(0.f, 0.0215f, 0.176f, 0.188f, 0.0040f, 0.0040f, kSteel, 10);
    Guard(mo, 0.050f, kGun);
    Grip(mo, lean, kWood, kDarkWood, kGun);
    {   // the brass star let into each cheek
        Maker st{ met.part, Mul(RotX(lean), Mul(Move(0.0180f, -0.052f, -0.001f), RotY(90.f))) };
        st.Star(0.f, 0.f, 0.f, 0.0085f, 0.0036f, 5, kGold, kBrass, kPi * 0.5f);
        Maker st2{ met.part, Mul(RotX(lean), Mul(Move(-0.0180f, -0.052f, -0.001f), RotY(-90.f))) };
        st2.Star(0.f, 0.f, 0.f, 0.0085f, 0.0036f, 5, kGold, kBrass, kPi * 0.5f);
    }
    RightArm(fixed, lean);
    LeftArm(fixed, -0.072f, 0.004f, 2);                                                         // the other hand under and around his fist
    // The slide: it runs back with every shot.
    Maker sl = k(paint::kMetal, kSlide), slp = k(paint::kPlain, kSlide), sll = k(paint::kLacquer, kSlide);
    sl.RBox(0.f, 0.0340f, 0.f, 0.0158f, 0.0150f, 0.1150f, 0.0048f, kGun);
    sl.RBox(0.f, 0.0495f, 0.f, 0.0080f, 0.0012f, 0.1100f, 0.0010f, kGunDark, 0.03f);           // the flat along its top
    for (int i = 0; i < 7; ++i)
        for (int sgn = -1; sgn <= 1; sgn += 2) slp.Box(0.0160f * float(sgn), 0.0350f, -0.104f + 0.0075f * float(i), 0.0004f, 0.0105f, 0.0019f, kGunDark);   // to pull it back by
    slp.Box(0.0160f, 0.0400f, 0.006f, 0.0005f, 0.0062f, 0.0200f, kBlack);                       // where the case leaves
    for (int sgn = -1; sgn <= 1; sgn += 2) sll.Box(0.0161f * float(sgn), 0.0245f, 0.030f, 0.0003f, 0.0014f, 0.0700f, kRed);   // the red line
    sl.RBox(0.f, 0.0525f, 0.104f, 0.0014f, 0.0032f, 0.0045f, 0.0010f, kSteel, 0.02f);          // sights: a blade, two ears
    sl.RBox(-0.0062f, 0.0525f, -0.104f, 0.0020f, 0.0034f, 0.0034f, 0.0010f, kSteel, 0.02f);
    sl.RBox(0.0062f, 0.0525f, -0.104f, 0.0020f, 0.0034f, 0.0034f, 0.0010f, kSteel, 0.02f);
    // The hammer, about its pin.
    Maker h = k(paint::kMetal, kHammer);
    h.RBox(0.f, 0.0100f, -0.0030f, 0.0040f, 0.0105f, 0.0042f, 0.0020f, kSteel, 0.02f);
    h.RBox(0.f, 0.0205f, -0.0075f, 0.0048f, 0.0030f, 0.0062f, 0.0018f, kSteel, 0.02f);         // the spur
    Flash(mo.parts[2], 6, 0.9f);
    mo.muzzle[0] = 0.f; mo.muzzle[1] = 0.034f; mo.muzzle[2] = 0.205f;
    mo.hold[0] = -0.012f; mo.hold[1] = 0.004f; mo.hold[2] = 0.010f;
    mo.turn = 4.f;
    mo.flash = 0.9f; mo.lift = 7.f; mo.back = 0.030f;
    mo.port[0] = 0.018f; mo.port[1] = 0.042f; mo.port[2] = 0.075f;
    return mo;
}

// ---- the Tinsel SMG: a short blackened gun, its barrel sleeve wound with old tinsel wire, a dented gift-box magazine,
// a brass bell for a mouth ----
Model MakeSmg() {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -12.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), plain = k(paint::kPlain);
    met.RBox(0.f, 0.030f, 0.085f, 0.0210f, 0.0260f, 0.125f, 0.0060f, kGun);                    // the body
    met.RBox(0.f, 0.0575f, 0.085f, 0.0125f, 0.0035f, 0.118f, 0.0020f, kGunDark, 0.03f);        // a rail on top
    for (int i = 0; i < 6; ++i) met.RBox(0.f, 0.0618f, -0.012f + 0.036f * float(i), 0.0125f, 0.0016f, 0.0070f, 0.0010f, kSteel, 0.03f);
    plain.Box(0.0212f, 0.036f, 0.095f, 0.0005f, 0.0090f, 0.0260f, kBlack);                     // where the cases fly out
    met.Ball(0.f, 0.030f, -0.040f, 0.0190f, 0.0220f, 0.0220f, kGunDark, 12, 8);                // the rounded back end
    met.Ball(0.f, 0.030f, -0.064f, 0.0065f, 0.0065f, 0.0065f, kGold, 8, 5);
    Rivets(met, 0.0212f, 0.0120f, -0.005f, 0.060f, 4, kSteel);
    // The barrel in a sleeve wound with tinsel: dull wire over black.
    met.Bar(0.f, 0.034f, 0.210f, 0.330f, 0.0190f, 0.0190f, kGunDark, 18, true, true, kSteel, 12, 3.f);
    for (int i = 0; i < 3; ++i) met.Bar(0.f, 0.034f, 0.212f + 0.054f * float(i), 0.220f + 0.054f * float(i), 0.0206f, 0.0206f, kGun, 18);
    met.Bar(0.f, 0.034f, 0.330f, 0.352f, 0.0105f, 0.0105f, kSteel, 14);
    met.Bar(0.f, 0.034f, 0.352f, 0.384f, 0.0120f, 0.0250f, kGold, 18, true, false);            // the bell
    met.Bar(0.f, 0.034f, 0.380f, 0.386f, 0.0258f, 0.0258f, kBrass, 18);
    plain.Bar(0.f, 0.034f, 0.3865f, 0.3870f, 0.0190f, 0.0190f, kBlack, 16);
    // Sights.
    met.RBox(0.f, 0.0680f, 0.195f, 0.0025f, 0.0070f, 0.0050f, 0.0012f, kSteel, 0.03f);
    met.RBox(-0.0070f, 0.0680f, -0.020f, 0.0022f, 0.0060f, 0.0040f, 0.0010f, kSteel, 0.03f);
    met.RBox(0.0070f, 0.0680f, -0.020f, 0.0022f, 0.0060f, 0.0040f, 0.0010f, kSteel, 0.03f);
    // The magazine: a long gift box, its paint knocked off, tied with a wire ribbon.
    {
        const M34 at = Mul(Move(0.f, 0.f, 0.118f), RotX(6.f));
        Maker g = k(paint::kLacquer, kFixed, at), gm = k(paint::kMetal, kFixed, at);
        g.RBox(0.f, -0.062f, 0.f, 0.0150f, 0.0640f, 0.0210f, 0.0040f, kRed);
        gm.RBox(0.f, -0.062f, 0.f, 0.0156f, 0.0645f, 0.0042f, 0.0015f, kGold, 0.03f);
        gm.RBox(0.f, -0.062f, 0.f, 0.0156f, 0.0050f, 0.0214f, 0.0015f, kGold, 0.03f);
        gm.RBox(0.f, -0.128f, 0.f, 0.0170f, 0.0040f, 0.0230f, 0.0020f, kGun, 0.03f);
        gm.RBox(0.f, -0.004f, 0.f, 0.0172f, 0.0080f, 0.0236f, 0.0030f, kGunDark, 0.03f);       // the well it sits in
    }
    Guard(mo, 0.050f, kGun);
    Grip(mo, lean, kWood, kDarkWood, kGun);
    RightArm(fixed, lean);
    // The bolt handle on the side: it runs back and forth while he shoots.
    Maker b = k(paint::kMetal, kSlide);
    b.RBox(0.f, 0.040f, 0.f, 0.0225f, 0.0060f, 0.0140f, 0.0020f, kSteel, 0.03f);
    b.Ball(-0.030f, 0.040f, 0.f, 0.0090f, 0.0090f, 0.0090f, kGunDark, 10, 6);
    Flash(mo.parts[2], 5, 0.85f);
    mo.muzzle[1] = 0.034f; mo.muzzle[2] = 0.395f;
    mo.hold[0] = 0.022f; mo.hold[1] = -0.030f; mo.hold[2] = 0.030f;
    mo.turn = 5.f;
    mo.flash = 0.85f; mo.lift = 2.2f; mo.back = 0.014f;
    mo.port[0] = 0.024f; mo.port[1] = 0.038f; mo.port[2] = 0.095f;
    return mo;
}

// ---- the Candy Cane Rifle: a long rifle of dark iron and walnut; the barrel is wrapped like a cane whose red has
// worn thin, the stock ends in the cane's crook, a holly sprig is the rear sight ----
Model MakeRifle() {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -16.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), wood = k(paint::kWood), plain = k(paint::kPlain);
    met.RBox(0.f, 0.030f, 0.070f, 0.0190f, 0.0250f, 0.135f, 0.0060f, kGun);                    // the receiver
    lac.RBox(0.f, 0.011f, 0.070f, 0.0195f, 0.0040f, 0.136f, 0.0020f, kRed);
    met.RBox(0.f, 0.058f, 0.050f, 0.0120f, 0.0040f, 0.110f, 0.0020f, kGunDark, 0.03f);         // the top cover
    plain.Box(0.0192f, 0.038f, 0.075f, 0.0005f, 0.0080f, 0.0300f, kBlack);
    Rivets(met, 0.0192f, 0.0200f, -0.040f, 0.075f, 4, kSteel);
    // Fore-end: walnut with two iron bands.
    wood.RBox(0.f, 0.024f, 0.300f, 0.0180f, 0.0180f, 0.095f, 0.0080f, kWood);
    met.RBox(0.f, 0.024f, 0.215f, 0.0188f, 0.0188f, 0.0050f, 0.0030f, kSteel, 0.03f);
    met.RBox(0.f, 0.024f, 0.385f, 0.0188f, 0.0188f, 0.0050f, 0.0030f, kSteel, 0.03f);
    // The barrel: a straight cane; an iron mouth with slots.
    lac.Bar(0.f, 0.036f, 0.200f, 0.560f, 0.0098f, 0.0098f, kWhite, 14, true, true, kRed, 22, 5.f);
    met.Bar(0.f, 0.036f, 0.556f, 0.602f, 0.0140f, 0.0140f, kGun, 14);
    for (int i = 0; i < 3; ++i) met.Bar(0.f, 0.036f, 0.564f + 0.012f * float(i), 0.568f + 0.012f * float(i), 0.0152f, 0.0152f, kGunDark, 14);
    plain.Bar(0.f, 0.036f, 0.6025f, 0.6030f, 0.0080f, 0.0080f, kBlack, 12);
    met.RBox(0.f, 0.058f, 0.585f, 0.0022f, 0.0090f, 0.0040f, 0.0010f, kSteel, 0.03f);          // front sight
    // Rear sight: two holly leaves and a berry.
    lac.Ball(-0.008f, 0.068f, 0.010f, 0.0070f, 0.0040f, 0.0120f, kGreen, 8, 5);
    lac.Ball(0.008f, 0.068f, 0.010f, 0.0070f, 0.0040f, 0.0120f, kGreen, 8, 5);
    lac.Ball(0.f, 0.070f, -0.002f, 0.0050f, 0.0050f, 0.0050f, kRed, 8, 5);
    // The magazine: a curved iron box with ribs.
    {
        const M34 at = Mul(Move(0.f, 0.f, 0.130f), RotX(14.f));
        Maker g = k(paint::kMetal, kFixed, at);
        g.RBox(0.f, -0.050f, 0.f, 0.0130f, 0.0500f, 0.0240f, 0.0045f, kGunDark);
        for (int i = 0; i < 3; ++i) g.RBox(0.f, -0.030f - 0.024f * float(i), 0.f, 0.0136f, 0.0022f, 0.0246f, 0.0015f, kGun, 0.03f);
    }
    // The stock: the cane's crook in walnut, going back and bending down to the shoulder.
    wood.Bar(0.f, 0.030f, -0.200f, -0.065f, 0.0150f, 0.0150f, kWood, 14);
    {
        Maker g = k(paint::kWood, kFixed, Mul(Move(0.f, -0.012f, -0.200f), RotY(90.f)));
        g.Ring(0.f, 0.f, 0.f, 0.0420f, 0.0150f, kWood, 14, 10, 90.f, 270.f);
    }
    met.Bar(0.f, 0.030f, -0.072f, -0.060f, 0.0166f, 0.0166f, kSteel, 14);
    met.Bar(0.f, 0.030f, -0.150f, -0.142f, 0.0162f, 0.0162f, kSteel, 14);
    Guard(mo, 0.050f, kGun);
    Grip(mo, lean, kWood, kDarkWood, kGun);
    RightArm(fixed, lean);
    LeftArm(fixed, 0.002f, 0.300f);
    Maker b = k(paint::kMetal, kSlide);
    b.RBox(0.f, 0.044f, 0.f, 0.0205f, 0.0050f, 0.0180f, 0.0020f, kSteel, 0.03f);
    b.Ball(-0.028f, 0.044f, 0.f, 0.0080f, 0.0080f, 0.0080f, kGunDark, 10, 6);
    Flash(mo.parts[2], 6, 1.0f);
    mo.muzzle[1] = 0.036f; mo.muzzle[2] = 0.612f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f;
    mo.lift = 3.f; mo.back = 0.020f;
    mo.port[0] = 0.022f; mo.port[1] = 0.040f; mo.port[2] = 0.075f;
    return mo;
}

// ---- the Chimney Shotgun: two sooty brick chimneys side by side, bound with iron straps, old snow on their tops;
// the pump is a ribbed wooden sleeve ----
Model MakeShotgun() {
    // v63: a slim pump gun, soot black: one long barrel over the tube the pump runs on. What is left of the chimney:
    // a panel of brick let into each side of the body, a cap stone for a muzzle ring, soot at its mouth.
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    Part& pump = mo.parts[1];
    pump.id = kSlide;
    const float lean = -18.f;
    constexpr uint32_t kBrickC = 0xFF7E3B2A, kStone = 0xFF6E6A64, kSoot = 0xFF1E1B1A;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), brick = k(paint::kBrick), stone = k(paint::kLacquer), plain = k(paint::kPlain);
    met.RBox(0.f, 0.0260f, 0.050f, 0.0185f, 0.0250f, 0.105f, 0.0060f, kGun);                   // the body
    met.RBox(0.f, 0.0530f, 0.040f, 0.0090f, 0.0016f, 0.0900f, 0.0012f, kGunDark, 0.03f);
    for (int sgn = -1; sgn <= 1; sgn += 2) brick.Box(0.0187f * float(sgn), 0.0300f, 0.035f, 0.0004f, 0.0130f, 0.0600f, kBrickC);
    plain.Box(0.0188f, 0.0340f, 0.105f, 0.0005f, 0.0085f, 0.0300f, kSoot);                     // where the shells fly out
    Rivets(met, 0.0188f, 0.0080f, -0.030f, 0.060f, 4, kSteel);
    met.Bar(0.f, 0.0360f, 0.150f, 0.560f, 0.0102f, 0.0098f, kGunDark, 16);                     // the barrel
    stone.Bar(0.f, 0.0360f, 0.548f, 0.562f, 0.0122f, 0.0122f, kStone, 16);                     // the cap stone
    plain.Bar(0.f, 0.0360f, 0.5622f, 0.5626f, 0.0078f, 0.0078f, kSoot, 14);
    met.RBox(0.f, 0.0475f, 0.340f, 0.0028f, 0.0014f, 0.1950f, 0.0010f, kGun, 0.03f);           // the rib along its top
    met.Ball(0.f, 0.0505f, 0.540f, 0.0026f, 0.0026f, 0.0026f, kGold, 8, 5);                    // the bead
    met.Bar(0.f, 0.0040f, 0.150f, 0.500f, 0.0090f, 0.0090f, kGun, 12);                         // the tube under it
    met.Bar(0.f, 0.0040f, 0.496f, 0.508f, 0.0104f, 0.0104f, kSteel, 12);
    met.RBox(0.f, 0.0200f, 0.492f, 0.0125f, 0.0280f, 0.0050f, 0.0040f, kGun, 0.03f);           // the band that holds the two
    Stock(mo, 0.022f, -0.055f, 0.160f, kWood);
    Guard(mo, 0.045f, kGun);
    Grip(mo, lean, kWood, kDarkWood, kGun);
    RightArm(fixed, lean);
    // The pump with his left hand on it.
    Maker p = k(paint::kWood, kSlide);
    p.Bar(0.f, 0.004f, -0.060f, 0.060f, 0.0165f, 0.0165f, kDarkWood, 14);
    for (int i = 0; i < 5; ++i) p.Bar(0.f, 0.004f, -0.050f + 0.023f * float(i), -0.043f + 0.023f * float(i), 0.0176f, 0.0176f, kWood, 14);
    Maker pm = k(paint::kMetal, kSlide);
    pm.Bar(0.f, 0.004f, -0.065f, -0.060f, 0.0170f, 0.0170f, kGun, 14);
    pm.Bar(0.f, 0.004f, 0.060f, 0.065f, 0.0170f, 0.0170f, kGun, 14);
    LeftArm(pump, -0.012f, 0.f);
    Flash(mo.parts[2], 8, 1.7f);
    mo.muzzle[1] = 0.036f; mo.muzzle[2] = 0.575f;
    mo.hold[0] = 0.020f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f;
    mo.flash = 1.7f; mo.lift = 9.f; mo.back = 0.060f;
    mo.port[0] = 0.022f; mo.port[1] = 0.038f; mo.port[2] = 0.105f;
    return mo;
}

// ---- the Icicle Rifle: a long rifle of blued iron rimed with frost, one icicle for a barrel, a scope with lenses of ice ----
Model MakeIcicle() {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -16.f;
    constexpr uint32_t kIce = 0xFF9CC4D6, kIceDeep = 0xFF5C8FAE, kFrost = 0xFFC8D6DE, kBlued = 0xFF27364E, kBluedDark = 0xFF182233;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), ice = k(paint::kIce), frost = k(paint::kFur);
    met.RBox(0.f, 0.030f, 0.060f, 0.0180f, 0.0230f, 0.135f, 0.0060f, kBlued);                  // the body
    frost.RBox(0.f, 0.0535f, 0.060f, 0.0150f, 0.0026f, 0.128f, 0.0020f, kFrost, 0.03f);        // rime on top
    met.RBox(0.f, 0.012f, 0.060f, 0.0185f, 0.0030f, 0.136f, 0.0015f, kGold, 0.03f);
    Rivets(met, 0.0182f, 0.0300f, -0.040f, 0.066f, 4, kSteel);
    met.RBox(0.f, 0.022f, 0.280f, 0.0150f, 0.0140f, 0.085f, 0.0060f, kBluedDark);              // the fore-end
    met.RBox(0.f, 0.022f, 0.365f, 0.0158f, 0.0148f, 0.0040f, 0.0020f, kGold, 0.03f);
    // The barrel: one long icicle, thick at the body, a point at the end, with rings of frost.
    ice.Bar(0.f, 0.036f, 0.190f, 0.760f, 0.0150f, 0.0035f, kIce, 12, true, true, kIceDeep, 12, 1.5f);
    ice.Bar(0.f, 0.036f, 0.760f, 0.800f, 0.0035f, 0.0002f, kFrost, 8, false, false);
    for (int i = 0; i < 3; ++i) frost.Ring(0.f, 0.036f, 0.330f + 0.130f * float(i), 0.0125f - 0.003f * float(i), 0.0030f, kFrost, 12, 6);
    met.Bar(0.f, 0.036f, 0.186f, 0.200f, 0.0172f, 0.0172f, kGun, 14);                          // the iron collar that holds it
    // The scope. v62: a real one: a long worn tube that widens to a bell at the front and to the eyepiece at the back,
    // two turrets on its middle, held by two rings with their screws, and a lens of ice in each end with a point of
    // light on the front one.
    constexpr float sy = 0.082f;
    met.Bar(0.f, sy, -0.050f, 0.170f, 0.0118f, 0.0118f, kGunDark, 16);                         // the tube
    met.Bar(0.f, sy, 0.170f, 0.205f, 0.0118f, 0.0205f, kGunDark, 16, false, false);            // widening to the bell
    met.Bar(0.f, sy, 0.205f, 0.250f, 0.0205f, 0.0205f, kBluedDark, 16);
    met.Bar(0.f, sy, 0.246f, 0.252f, 0.0218f, 0.0218f, kGun, 16);                              // its worn rim
    met.Bar(0.f, sy, -0.078f, -0.050f, 0.0165f, 0.0125f, kGunDark, 16, true, false);           // the eyepiece
    met.Bar(0.f, sy, -0.084f, -0.076f, 0.0178f, 0.0178f, kGun, 16);
    ice.Ball(0.f, sy, 0.249f, 0.0190f, 0.0190f, 0.0050f, kIceDeep, 14, 6);                     // the front lens, deep blue
    ice.Ball(0.006f, sy + 0.007f, 0.2535f, 0.0040f, 0.0040f, 0.0012f, 0xFFF2FAFF, 8, 4);       // ... and the light in it
    ice.Ball(0.f, sy, -0.083f, 0.0150f, 0.0150f, 0.0040f, kFrost, 12, 6);
    met.Bar(0.f, sy + 0.012f, 0.052f, 0.068f, 0.0062f, 0.0062f, kGun, 10);                     // the turret on top (lying along z: a knob)
    met.RBox(0.f, sy + 0.017f, 0.060f, 0.0058f, 0.0060f, 0.0058f, 0.0020f, kGunDark, 0.03f);
    met.RBox(0.016f, sy, 0.060f, 0.0060f, 0.0058f, 0.0058f, 0.0020f, kGunDark, 0.03f);         // ... and the one on its side
    for (float rz : { 0.000f, 0.120f }) {                                                      // the rings and their feet
        met.Bar(0.f, sy, rz - 0.007f, rz + 0.007f, 0.0142f, 0.0142f, kSteel, 14);
        met.RBox(0.f, 0.064f, rz, 0.0060f, 0.0070f, 0.0070f, 0.0015f, kGun, 0.03f);
        met.Ball(0.0140f, sy + 0.004f, rz, 0.0022f, 0.0022f, 0.0022f, kGold, 6, 4);
    }
    met.RBox(0.f, 0.0555f, 0.060f, 0.0075f, 0.0022f, 0.075f, 0.0010f, kGunDark, 0.03f);        // the rail they stand on
    met.RBox(0.f, 0.046f, -0.105f, 0.0120f, 0.0070f, 0.040f, 0.0050f, kBluedDark);             // a rest for his cheek on the stock
    Stock(mo, 0.026f, -0.070f, 0.160f, kDarkWood);
    Guard(mo, 0.050f, kGun);
    Grip(mo, lean, kDarkWood, kWood, kGun);
    RightArm(fixed, lean);
    LeftArm(fixed, 0.002f, 0.285f);
    Maker b = k(paint::kMetal, kSlide);
    b.Bar(0.f, 0.f, -0.012f, 0.012f, 0.0050f, 0.0050f, kSteel, 8);
    b.Ball(-0.030f, 0.040f, 0.f, 0.0090f, 0.0090f, 0.0090f, kGunDark, 10, 6);
    b.RBox(-0.022f, 0.040f, 0.f, 0.0080f, 0.0030f, 0.0030f, 0.0015f, kSteel, 0.03f);
    Flash(mo.parts[2], 4, 0.9f);
    for (Vtx& v : mo.parts[2].v) v.c = v.c == 0xFFFFFFFF ? v.c : v.c == kFlashA ? 0xFFD8F2FF : 0xFF8CCBF0;   // a cold flash
    mo.muzzle[1] = 0.036f; mo.muzzle[2] = 0.810f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.046f; mo.hold[2] = -0.020f;   // v63: it is long: held further back
    mo.turn = 5.5f; mo.lift = 6.f; mo.back = 0.055f; mo.flash = 0.9f;
    return mo;
}

// ---- the Bauble Launcher: a fat tube in chipped green paint between iron bands, a glass bauble waiting in its
// mouth, a drum of them below ----
Model MakeBaubleAs(bool arena);
Model MakeBauble() { return MakeBaubleAs(false); }
Model MakeBauble2() { return MakeBaubleAs(true); }
Model MakeBaubleAs(bool arena) {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kHammer;
    const float lean = -18.f;
    // v64 `arena`: the second look: as stout as it was first built, in the manner of an arena shooter's heavy weapon,
    // brighter, with a bigger drum whose six baubles are each their own colour, a carrying handle, lit rings.
    const uint32_t kBlue = arena ? 0xFF2A58A8 : 0xFF254C86, kPurple = arena ? 0xFF7A34A0 : 0xFF64307A;
    const uint32_t tube = arena ? 0xFF1E8052 : kGreen, band = arena ? 0xFFD9AA3C : kGun, body = arena ? 0xFF3C4A66 : kGun, red = arena ? 0xFFC0341E : kRed;
    const float ring = arena ? 0.0370f : 0.0300f, ball = arena ? 0.0215f : 0.0170f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), glass = k(paint::kIce), wood = k(paint::kWood), plain = k(paint::kPlain);
    met.RBox(0.f, 0.028f, 0.020f, 0.0220f, 0.0240f, 0.070f, 0.0060f, body);                    // the body
    met.RBox(0.f, 0.054f, 0.020f, 0.0120f, 0.0030f, 0.060f, 0.0015f, kGunDark, 0.03f);
    // v79, the small things: a gold line along each side of the body, holly on his side.
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0220f, 0.0440f, 0.020f, 0.0010f, 0.0026f, 0.0600f, 0.0009f, kGold, 0.004f);   // v80: bolder
    lac.Ball(-0.0226f, 0.0220f, -0.012f, 0.0016f, 0.0076f, 0.0150f, 0xFF1E6A34, 10, 6);
    lac.Ball(-0.0226f, 0.0220f, 0.028f, 0.0016f, 0.0076f, 0.0150f, 0xFF1E6A34, 10, 6);
    for (float z : { 0.004f, 0.012f }) lac.Ball(-0.0238f, z > 0.008f ? 0.0245f : 0.0198f, z, 0.0042f, 0.0042f, 0.0042f, 0xFFD42A18, 10, 7);
    // The tube, with a band at each end and a wide brass mouth.
    lac.Bar(0.f, 0.040f, 0.090f, 0.400f, 0.0400f, 0.0400f, tube, 20);
    met.Bar(0.f, 0.040f, 0.090f, 0.110f, 0.0425f, 0.0425f, band, 20);
    met.Bar(0.f, 0.040f, 0.250f, 0.262f, 0.0420f, 0.0420f, band, 20);
    if (arena) {
        // A handle to carry it by, over the tube; two rings of light around it.
        met.RBox(0.f, 0.1020f, 0.180f, 0.0045f, 0.0045f, 0.0700f, 0.0030f, body, 0.03f);
        for (float z : { 0.116f, 0.244f }) met.RBox(0.f, 0.0900f, z, 0.0045f, 0.0130f, 0.0050f, 0.0025f, body, 0.03f);
        Maker lit{ On(mo, kFixed, paint::kPlain, true), M34{} };
        for (float z : { 0.150f, 0.330f }) lit.Bar(0.f, 0.040f, z, z + 0.005f, 0.0408f, 0.0408f, 0xFFFFE08A, 20);
    }
    met.Bar(0.f, 0.040f, 0.385f, 0.415f, 0.0425f, 0.0480f, kGold, 20, true, false);
    met.Bar(0.f, 0.040f, 0.411f, 0.417f, 0.0490f, 0.0490f, kBrass, 20);
    plain.Bar(0.f, 0.040f, 0.4050f, 0.4055f, 0.0400f, 0.0400f, kBlack, 18);
    glass.Ball(0.f, 0.040f, 0.400f, 0.0310f, 0.0310f, 0.0200f, red, 14, 8);                   // the next one, seen in the mouth
    met.RBox(0.f, 0.092f, 0.395f, 0.0030f, 0.0080f, 0.0040f, 0.0012f, kSteel, 0.03f);          // a sight on top of the mouth
    met.RBox(0.f, 0.086f, 0.100f, 0.0060f, 0.0050f, 0.0040f, 0.0012f, kSteel, 0.03f);
    // A carrying strap's rings, and a short stock.
    wood.RBox(0.f, 0.026f, -0.090f, 0.0130f, 0.0160f, 0.045f, 0.0070f, kWood);
    met.RBox(0.f, 0.026f, -0.137f, 0.0140f, 0.0180f, 0.0040f, 0.0025f, kGun, 0.03f);
    Guard(mo, 0.045f, kGun);
    Grip(mo, lean, kWood, kDarkWood, kGun);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.006f, 0.290f, 1, 0.034f);
    // The drum under the tube: six baubles of three colours around an axle; it turns one on with every shot.
    Maker d = k(paint::kMetal, kHammer), dg = k(paint::kIce, kHammer);
    d.Bar(0.f, 0.f, -0.030f, 0.030f, 0.0100f, 0.0100f, kGun, 12);
    d.Bar(0.f, 0.f, -0.034f, -0.028f, ring, ring, arena ? 0xFFD9AA3C : kGunDark, 14);
    if (arena) d.Ring(0.f, 0.f, 0.026f, ring, 0.0030f, 0xFFD9AA3C, 18, 6);   // a hoop in front of them
    for (int i = 0; i < 6; ++i) {
        const float a = float(i) * 1.0472f;
        static constexpr uint32_t kSix[6] = { 0xFFC0341E, 0xFF2A58A8, 0xFFD9AA3C, 0xFF7A34A0, 0xFF1E8052, 0xFFB8C4D0 };
        dg.Ball(std::cos(a) * ring, std::sin(a) * ring, 0.f, ball, ball, 0.0220f, arena ? kSix[i] : i % 3 == 0 ? kRed : i % 3 == 1 ? kBlue : kPurple, 12, 8);
        d.Ball(std::cos(a) * ring, std::sin(a) * ring, 0.022f, 0.0050f, 0.0050f, 0.0040f, kGold, 8, 5);   // their caps
    }
    Flash(mo.parts[2], 6, 1.3f);
    mo.muzzle[1] = 0.040f; mo.muzzle[2] = 0.430f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.052f; mo.hold[2] = 0.050f;
    mo.turn = 6.f; mo.lift = 9.f; mo.back = 0.055f; mo.flash = 1.3f;
    if (arena) { mo.slim[0] = 0.92f; mo.slim[1] = 1.f; mo.hold[1] = -0.062f; }
    return mo;
}

// ---- the Star Cannon: a cannon the blue of midnight, hooped and riveted with tarnished brass; the tree's star turns
// at its mouth ----
Model MakeStarAs(bool arena);
Model MakeStar() { return MakeStarAs(false); }
Model MakeStar2() { return MakeStarAs(true); }
Model MakeStarAs(bool arena) {
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kHammer;
    const float lean = -18.f;
    // v64 `arena`: the second look: stout, a brighter midnight blue, rings of light between its hoops, a bigger star with
    // a lit heart, a handle on top.
    const uint32_t kNight = arena ? 0xFF24367E : 0xFF1A2548, kNightDeep = arena ? 0xFF182452 : 0xFF10172E, kStarGold = 0xFFD9A93A;
    const float star = arena ? 0.054f : 0.046f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), wood = k(paint::kWood), plain = k(paint::kPlain);
    met.RBox(0.f, 0.030f, 0.030f, 0.0260f, 0.0280f, 0.090f, 0.0070f, kNightDeep);              // the body
    met.RBox(0.f, 0.060f, 0.030f, 0.0180f, 0.0030f, 0.080f, 0.0015f, kGold, 0.03f);
    // v79, the small things: three small gold stars inlaid along each side of the body, over the rivets.
    for (float side : { -1.f, 1.f })
        for (int n = 0; n < 3; ++n) {
            Maker st{ met.part, Mul(Move(side * 0.0268f, 0.0460f, -0.030f + 0.060f * float(n)), RotY(-side * 90.f)) };   // v80: faces outward
            st.Star(0.f, 0.f, 0.f, 0.0105f - 0.0020f * float(n % 2), 0.0044f, 5, 0xFFFFF0C0, kStarGold, kPi * 0.5f);   // v80: bolder
        }
    // The barrel: wide, getting wider, with brass hoops and rivets on them.
    lac.Bar(0.f, 0.042f, 0.110f, 0.430f, 0.0440f, 0.0520f, kNight, 22);
    for (int i = 0; i < 3; ++i) {
        const float z = 0.118f + 0.140f * float(i), r = 0.0465f + 0.0035f * float(i);
        met.Bar(0.f, 0.042f, z, z + 0.014f, r, r + 0.0003f, kGold, 22);
        for (int j = 0; j < 8; ++j) {
            const float a = float(j) * 0.7854f + 0.39f;
            met.Ball(std::cos(a) * (r + 0.0008f), 0.042f + std::sin(a) * (r + 0.0008f), z + 0.007f, 0.0028f, 0.0028f, 0.0028f, kBrass, 6, 4);
        }
    }
    if (arena) {
        Maker lit{ On(mo, kFixed, paint::kPlain, true), M34{} };
        for (int i = 0; i < 2; ++i) { const float z = 0.196f + 0.140f * float(i), r = 0.0468f + 0.0035f * float(i); lit.Bar(0.f, 0.042f, z, z + 0.006f, r, r + 0.0002f, 0xFFFFE08A, 22); }
        met.RBox(0.f, 0.1100f, 0.200f, 0.0050f, 0.0050f, 0.0750f, 0.0032f, kGold, 0.03f);
        for (float z : { 0.132f, 0.270f }) met.RBox(0.f, 0.0980f, z, 0.0050f, 0.0140f, 0.0055f, 0.0028f, kGold, 0.03f);
    }
    met.Bar(0.f, 0.042f, 0.425f, 0.445f, 0.0540f, 0.0580f, kGold, 22, true, false);
    met.Bar(0.f, 0.042f, 0.442f, 0.448f, 0.0590f, 0.0590f, kBrass, 22);
    plain.Bar(0.f, 0.042f, 0.4400f, 0.4405f, 0.0500f, 0.0500f, kBlack, 20);
    // Small stars let into its sides.
    for (int i = 0; i < 5; ++i) {
        const float z = 0.165f + 0.055f * float(i), up = (i & 1) ? 0.062f : 0.034f;
        met.Ball(-0.047f - 0.0012f * float(i), up, z, 0.0030f, 0.0070f, 0.0070f, kStarGold, 6, 4);
        met.Ball(0.047f + 0.0012f * float(i), up, z + 0.02f, 0.0030f, 0.0070f, 0.0070f, kStarGold, 6, 4);
    }
    wood.RBox(0.f, 0.030f, -0.095f, 0.0140f, 0.0180f, 0.040f, 0.0070f, kDarkWood);             // a short stock
    met.RBox(0.f, 0.030f, -0.137f, 0.0150f, 0.0200f, 0.0040f, 0.0025f, kGold, 0.03f);
    Guard(mo, 0.045f, kGold);
    Grip(mo, lean, kDarkWood, kWood, kGold);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.010f, 0.280f, 1, 0.034f);
    // The star in the mouth: both sides, a little thick in the middle.
    Maker s = k(paint::kMetal, kHammer);
    s.Star(0.f, 0.f, -0.004f, star, star * 0.41f, 5, 0xFFF2D890, kStarGold, 1.5708f);
    s.at = RotY(180.f);
    s.Star(0.f, 0.f, -0.004f, star, star * 0.41f, 5, 0xFFF2D890, kStarGold, 1.5708f);
    s.at = M34{};
    s.Ball(0.f, 0.f, 0.f, 0.0140f, 0.0140f, 0.0080f, 0xFFF2D890, 8, 5);
    if (arena) { Maker heart{ On(mo, kHammer, paint::kPlain, true), M34{} }; heart.Ball(0.f, 0.f, 0.f, 0.0150f, 0.0150f, 0.0090f, 0xFFFFF2B8, 8, 5); }
    Flash(mo.parts[2], 5, 1.9f);
    mo.muzzle[1] = 0.042f; mo.muzzle[2] = 0.460f;
    mo.hold[0] = 0.036f; mo.hold[1] = -0.058f; mo.hold[2] = 0.050f;
    mo.turn = 6.f; mo.lift = 12.f; mo.back = 0.075f; mo.flash = 1.9f;
    if (arena) { mo.slim[0] = 0.92f; mo.slim[1] = 1.f; mo.hold[1] = -0.068f; }
    return mo;
}

constexpr float kCaneFoot = -0.078f, kCaneHook = 0.0210f, kCaneMid = 0.050f, kCaneSide = -1.f;   // v80: where the shaft ends under his fist, the crook's radius, the cane's middle
// ---- the Sack: his own, of coarse cloth gone dark with use, held by the neck in one fist and swung at whatever is close ----
Model MakeSack(bool festive=false) {
    // v80: the Candy Knife is a candy cane. Its crook hooks under his fist, red and white wind all the way up it, and the
    // straight end is licked to a point, the last of it clear as glass. A green bow where a guard would be. The cane is
    // a part of its own (kClip): he can throw it up and catch it (PartMove).
    Model mo;
    mo.parts.reserve(48);
    mo.parts.resize(1);
    Part& fixed = mo.parts[0];
    constexpr uint32_t kCandy = 0xFFC2241C, kCream = 0xFFF6F1E6, kTip = 0xFFF6DCDC, kBow = 0xFF1F7A3A, kBowDark = 0xFF14562A;
    const Kit k{ mo };
    const M34 up = RotX(90.f);   // along the cane: this frame's z is up out of his fist, its -y is forward
    // Rotate the hook across the sight line so its open side reads in first person.
    Maker lac = k(paint::kLacquer, kClip, festive ? Mul(up,RotZ(108.f)) : up);
    Maker ice = k(paint::kIce, kClip, up);
    // One tube from the crook's end, round under his fist and up to where the point begins. Its corners go round it
    // as they go along it, so the bands of colour between them wind: a wide red one and a thin one on white.
    {
        struct At { float y, z, r, s; float ty, tz; };
        std::vector<At> path;
        float run = 0.f;
        const auto add = [&](float y, float z, float r, float ty, float tz) {
            if (!path.empty()) run += std::sqrt((y - path.back().y) * (y - path.back().y) + (z - path.back().z) * (z - path.back().z));
            path.push_back({ y, z, r, run, ty, tz });
        };
        constexpr float kR = 0.0098f, kEnd = 0.016f;
        if (festive) {
            // Sweep a single striped surface through the crook and round off both ends.
            constexpr float radius=.0112f, bend=.034f, bottom=-.119f, shoulder=.119f;
            for(int j=6;j>0;--j){
                const float t=j*kPi/12.f;
                add(0,bottom-radius*std::sin(t),radius*std::cos(t),0,1);
            }
            for(int j=0;j<=64;++j) add(0,bottom+(shoulder-bottom)*j/64.f,radius,0,1);
            for(int j=1;j<=40;++j){
                const float t=j*kPi/40.f;
                add(bend*(1-std::cos(t)),shoulder+bend*std::sin(t),radius,std::sin(t),std::cos(t));
            }
            for(int j=1;j<=6;++j) add(2*bend,shoulder-.004f*j,radius,0,-1);
            for(int j=1;j<=6;++j){
                const float t=j*kPi/12.f;
                add(2*bend,shoulder-.024f-radius*std::sin(t),radius*std::cos(t),0,-1);
            }
        } else {
        const float hook = kCaneHook * kCaneSide;
        for (int n = 0; n < 2; ++n) add(2.f * hook, kCaneFoot + kEnd * (1.f - float(n) / 2.f), kR, 0.f, -1.f);
        for (int n = 0; n <= 16; ++n) {
            const float f = kPi * float(n) / 16.f;
            add(hook + hook * std::cos(f), kCaneFoot - kCaneHook * std::sin(f), kR, -kCaneSide * std::sin(f), -std::cos(f));
        }
        for (int n = 1; n <= 26; ++n) add(0.f, kCaneFoot + (0.128f - kCaneFoot) * float(n) / 26.f, kR, 0.f, 1.f);
        for (int n = 1; n <= 6; ++n) add(0.f, 0.128f + 0.044f * float(n) / 6.f, kR + (0.0046f - kR) * float(n) / 6.f, 0.f, 1.f);
        }
        const int kSeg = festive ? 36 : 18;
        static constexpr bool kRed[9] = { true, true, true, false, false, true, false, false, false };
        constexpr float kWind = 2.f * kPi / 0.085f;   // once round in this much of its length
        const auto corner = [&](const At& a, int i, float out[3], float nrm[3]) {
            const float th = 2.f * kPi * float(i) / float(kSeg) + kWind * a.s, c = std::cos(th), sn = std::sin(th);
            nrm[0] = c; nrm[1] = sn * a.tz; nrm[2] = -sn * a.ty;          // across (x) and the other way across (T x X)
            out[0] = a.r * nrm[0]; out[1] = a.y + a.r * nrm[1]; out[2] = a.z + a.r * nrm[2];
        };
        for (size_t n = 0; n + 1 < path.size(); ++n)
            for (int i = 0; i < kSeg; ++i) {
                const uint32_t col = kRed[(festive ? i/2 : i) % 9] ? kCandy : kCream;
                float p[4][3], nn[4][3];
                corner(path[n], i, p[0], nn[0]); corner(path[n], i + 1, p[1], nn[1]);
                corner(path[n + 1], i + 1, p[2], nn[2]); corner(path[n + 1], i, p[3], nn[3]);
                const uint16_t a0 = lac.Add(p[0], nn[0], col), a1 = lac.Add(p[1], nn[1], col), a2 = lac.Add(p[2], nn[2], col), a3 = lac.Add(p[3], nn[3], col);
                lac.Quad(a0, a1, a2, a3);
            }
        if(!festive) lac.Ball(0.f, 2.f * kCaneHook * kCaneSide, kCaneFoot + kEnd, kR, kR, kR, kCream, 14, 8);
    }
    if(!festive) ice.Bar(0.f, 0.f, 0.172f, 0.200f, 0.0046f, 0.0004f, kTip, 14, false, true);                                  // ... to a clear point
    // A narrow velvet tie with a folded tail instead of a bulky guard.
    if(festive){
        Maker tie=k(paint::kLacquer,kClip,up);
        tie.Bar(0,0,.009f,.022f,.0125f,.0125f,0xff106341,32);
        for(float z:{.009f,.022f}) tie.Ring(0,0,z,.0123f,.0008f,kGold,28);
        for(float side:{-1.f,1.f}){
            Maker fold=k(paint::kLacquer,kClip,Mul(Move(0,.016f,-.011f),RotZ(side*57)));
            fold.RBox(0,.012f,0,.005f,.013f,.002f,.0018f,kBow);
            fold.RBox(0,.022f,-.002f,.005f,.0007f,.0004f,.0003f,kGold);
        }
        k(paint::kMetal,kClip).Star(0,.016f,-.015f,.009f,.004f,5,kCream,kGold);
    } else {
        Maker bow = k(paint::kLacquer, kDetail, Mul(up, Move(0.f, 0.f, 0.026f)));
        bow.Bar(0.f, 0.f, -0.0045f, 0.0045f, 0.0112f, 0.0112f, kBowDark, 16);
        for (float side : { -1.f, 1.f }) {
            bow.Ball(side * 0.0200f, -0.0030f, 0.0040f, 0.0120f, 0.0040f, 0.0085f, kBow, 12, 8);      // a loop
            bow.Ball(side * 0.0150f, -0.0050f, -0.0170f, 0.0050f, 0.0030f, 0.0130f, kBow, 10, 6);     // an end hanging
        }
        bow.Ball(0.f, -0.0100f, 0.f, 0.0062f, 0.0050f, 0.0062f, kBowDark, 10, 6);                     // the knot
    }
    RightArm(fixed, 0.f, true, .0112f, festive);
    mo.muzzle[1] = 0.13f; mo.muzzle[2] = 0.12f;
    mo.hold[0] = 0.020f; mo.hold[1] = -0.040f; mo.hold[2] = 0.030f;
    mo.lift = 0.f; mo.back = 0.f;
    return mo;
}

#include "shooter/view_mesh_look2.inc"
#include "shooter/view_mesh_look3.inc"

constexpr float kSize = 1.5f;   // toys are bigger than the real thing, and it reads better
#include "shooter/view_mesh_arms.inc"
#include "shooter/view_mesh_legs.inc"
constexpr float kSlim = 0.74f, kLong = 1.10f;   // v63: across and up, and along (see Weapon)

float Clamp01(float v) { return std::clamp(v, 0.f, 1.f); }
float Sm(float from, float to, float t) { const float u = Clamp01((t - from) / (to - from)); return u * u * (3.f - 2.f * u); }   // v64: an eased step
// The kick of a shot: quickly there, slower back. 1 at its top.
float Kick(float since, float length) {
    if (since < 0.f || since >= length) return 0.f;
    // v63: sharper: back at once, and most of the way home in the first third.
    const float t = since / length, up = 0.07f, u = 1.f - (t - up) / (1.f - up);
    return t < up ? t / up : u * u * u;
}

// v58: a number 0 .. 1 that belongs to one shot (and to `k`), the same all through its kick.
float Chance(unsigned shots, int k) {
    uint32_t h = shots * 2654435761u + uint32_t(k) * 40503u + 0x9E3779B9u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return float(h & 0xFFFF) / 65535.f;
}
// v58: the hand-worked actions, 0 at rest .. 1 fully back: the shotgun's pump and the icicle rifle's bolt.
float Work(math::Gun g, const Anim& a) {
    float t = -1.f;
    if (g == math::Gun::Shotgun) t = (a.shot - 0.22f) / 0.38f;   // (the bolt: view_mesh_bolt.inc)
    if (t <= 0.f || t >= 1.f) return 0.f;
    const float way = t < 0.45f ? t / 0.45f : 1.f - (t - 0.45f) / 0.55f;
    return way * way * (3.f - 2.f * way);
}

#include "shooter/view_mesh_look4.inc"

} // namespace

M34 Mul(const M34& a, const M34& b) {
    M34 o;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) o.r[i][j] = a.r[i][0] * b.r[0][j] + a.r[i][1] * b.r[1][j] + a.r[i][2] * b.r[2][j];
        o.r[i][3] = a.r[i][0] * b.r[0][3] + a.r[i][1] * b.r[1][3] + a.r[i][2] * b.r[2][3] + a.r[i][3];
    }
    return o;
}
M34 Move(float x, float y, float z) { M34 m; m.r[0][3] = x; m.r[1][3] = y; m.r[2][3] = z; return m; }
M34 Scale(float x, float y, float z) { M34 m; m.r[0][0] = x; m.r[1][1] = y; m.r[2][2] = z; return m; }
M34 RotX(float deg) {   // a positive angle lifts the front (+z) up
    M34 m;
    const float c = std::cos(deg * kRad), s = std::sin(deg * kRad);
    m.r[1][1] = c; m.r[1][2] = s; m.r[2][1] = -s; m.r[2][2] = c;
    return m;
}
M34 RotY(float deg) {   // a positive angle turns the front (+z) to the right (+x)
    M34 m;
    const float c = std::cos(deg * kRad), s = std::sin(deg * kRad);
    m.r[0][0] = c; m.r[0][2] = s; m.r[2][0] = -s; m.r[2][2] = c;
    return m;
}
M34 RotZ(float deg) {   // a positive angle rolls the top (+y) to the left (-x)
    M34 m;
    const float c = std::cos(deg * kRad), s = std::sin(deg * kRad);
    m.r[0][0] = c; m.r[0][1] = -s; m.r[1][0] = s; m.r[1][1] = c;
    return m;
}

namespace {
constexpr int kLooks = 5;   // 0 the first ones, 1 Minimal, 2 Festive (v110: no longer in the menu), 3 Original, 4 Original without the decoration (v110)
Model g_modelSets[kLooks][int(math::Gun::Count)];
bool g_builtSets[kLooks][int(math::Gun::Count)] = {};
// v82: the models are also made ahead on a second thread (Prepare), so the first sight of a weapon in a level does
// not hold a picture up. One at a time, whoever makes it.
std::recursive_mutex g_buildLock;
std::atomic<bool> g_ready[kLooks][int(math::Gun::Count)] = {};
std::atomic<bool> g_ahead[kLooks] = {};
int g_look = 1;   // v64; v65: the second look is the one in the game (approved from the sheet); 0 is kept for comparing
}
void SetLook(int look) { g_look = std::clamp(look, 0, kLooks - 1); }
int LookNow() { return g_look; }
namespace {
namespace load1 { void Learn(Model& mo, const ArmAsk& ask, const hand::Pose& to, float wide); hand::Pose Pinch(); }
namespace bolt1 { hand::Pose Grasp(); hand::V3 KnobOf(const Model& mo); }
bool ReadWeapon(Model& result,int id) {
    auto r=baked::resource(id);
    Model model;
    uint32_t count;
    if(!r.read(static_cast<RigData*>(&model)) || !r.read(&count) || count>128) return false;
    model.parts.resize(count);
    for(auto& p:model.parts) {
        if(!r.read(&p.id) || !r.read(&p.glow) || !r.read(&p.mat) || !r.read(&p.arm) ||
           !r.read(&p.hand) || !r.array(p.v) || !r.array(p.ix)) return false;
    }
    if(r.left) return false;
    result=std::move(model);
    return true;
}
const Model& WeaponOf(int look, math::Gun g) {
    const int i = std::clamp(int(g), 0, int(math::Gun::Count) - 1);
    if (look == 4 && look4::kPlainer[i] == i) return WeaponOf(3, g);   // (the same in both)
    Model* const g_models = g_modelSets[look];
    if (g_ready[look][i].load(std::memory_order_acquire)) return g_models[i];
    const std::lock_guard<std::recursive_mutex> hold(g_buildLock);
    bool* const g_built = g_builtSets[look];
    if (!g_built[i] && ReadWeapon(g_models[i],500+look*10+i)) g_built[i]=true;
    if (!g_built[i]) {   // each when it is first wanted: the corner shading takes a moment
        g_built[i] = true;
        Model (*const make[kLooks][int(math::Gun::Count)])() = {
            { []{return MakeSack();}, MakePistol, MakeSmg, MakeRifle, MakeShotgun, MakeIcicle, MakeBauble, MakeStar },
            { look4::KnifeBow, look2::Pistol, look4::With<look2::Smg, 18>, look4::With<look2::Rifle, 19>, look4::With<look2::Shotgun, 20>, look4::With<look2::Icicle, 16>, look4::Anew<MakeBauble2, 14>, look4::Anew<MakeStar2, 15> },
            { look3::Knife, look3::Pistol, look4::Anew<look3::Smg, 11>, look4::Anew<look3::Rifle, 12>, look4::Anew<look3::Shotgun, 13>, look3::Icicle, look3::Bauble, look3::Star },
            { look4::Make<0>, look4::Make<1>, look4::Make<2>, look4::Make<3>, look4::Make<4>, look4::Make<5>, look4::Make<6>, look4::Make<7> },
            { look4::Make<0, true>, look4::Make<1, true>, look4::Make<2, true>, look4::Make<3, true>, look4::Make<4, true>, look4::Make<5, true>, look4::Make<6, true>, look4::Make<7, true> },
        };
        g_asks.clear();
        g_models[i] = make[look][i]();
        if (g == math::Gun::Sack) g_models[i].slim[0] = g_models[i].slim[1] = 1.f;
        if (look < 2 && g == math::Gun::Sack)
            for (Part& p : g_models[i].parts) if (p.id == kDetail) p.id = kClip;
        if (look == 2 && !g_models[i].made) {
            Model& toy = g_models[i];
            // Broaden the shell without shifting the grip, sights or bore.
            constexpr float width[] = {1.14f,1.00f,1.14f,1.16f,1.11f,1.00f,1.00f,1.00f};
            for (Part& part : toy.parts) {
                if (part.arm || part.glow || part.id == kFlash) continue;
                for (Vtx& v : part.v) {
                    v.p[0] *= width[i];
                    v.n[0] /= width[i];
                    // Shade measures distances along these normals before final scaling.
                    const float len=std::sqrt(std::max(1e-12f,v.n[0]*v.n[0]+v.n[1]*v.n[1]+v.n[2]*v.n[2]));
                    for(float& component:v.n)component/=len;
                }
            }
            workshop::Shape(toy,g);
        }
        if (look < 3 && !g_models[i].made) Shade(g_models[i]);   // (what comes from the file carries its shading)
        // v63: slimmer. The first weapons were built as stout toys; each is made narrower and lower and a little longer
        // about its grip (where the hand is). His arms are not. v64: by what the model itself says (the second look is
        // built slim and is left as it is).
        {
            Model& mo = g_models[i];
            const float s[3] = { mo.slim[0], mo.slim[0], mo.slim[1] };
            for (Part& p : mo.parts)
                for (Vtx& v : p.v) {
                    float l = 0.f;
                    for (int k = 0; k < 3; ++k) { v.p[k] *= s[k]; v.n[k] /= s[k]; l += v.n[k] * v.n[k]; }
                    l = std::sqrt(std::max(l, 1e-12f));
                    for (int k = 0; k < 3; ++k) v.n[k] /= l;
                }
            for (int k = 0; k < 3; ++k) { mo.muzzle[k] *= s[k]; mo.port[k] *= s[k]; mo.clip[k] *= s[k]; }
            for (ArmAsk& ask : g_asks)
                for (int k = 0; k < 3; ++k) ask.at.r[k][3] *= s[k];
        }
        if (look >= 3 && g == math::Gun::Shotgun && g_models[i].plain) for (const ArmAsk& ask : g_asks) if (ask.side) { load1::Learn(g_models[i], ask, load1::Pinch(), 0.f); break; }
        if (look && g == math::Gun::Icicle) for (const ArmAsk& ask : g_asks) if (ask.side) { load1::Learn(g_models[i], ask, bolt1::Grasp(), 1.1f); const hand::V3 k = bolt1::KnobOf(g_models[i]); g_models[i].knob[0] = k.x; g_models[i].knob[1] = k.y; g_models[i].knob[2] = k.z; break; }   // v107
        AddArms(g_models[i]);
        if (look >= 3) look4::Mittens(g_models[i]);
    }
    g_ready[look][i].store(true, std::memory_order_release);
    return g_models[i];
}
}
const Model& Weapon(math::Gun g) { return WeaponOf(g_look, g); }
void Prepare() {
    const int look = g_look;
    if (g_ahead[look].exchange(true)) return;
    std::thread([look] { if (look >= 3) art::Prepare(); for (int i = 0; i < int(math::Gun::Count); ++i) WeaponOf(look, math::Gun(i)); }).detach();
}
void UseArms(const arms::Arm* right, const arms::Arm* left, const arms::Arm* under) {
    const std::lock_guard<std::recursive_mutex> hold(g_buildLock);
    g_arm[0] = right;
    g_arm[1] = left;
    g_arm[2] = under;
    for (auto& set : g_ready) for (auto& b : set) b.store(false);
    for (auto& set : g_builtSets) for (bool& b : set) b = false;
    for (auto& a : g_ahead) a.store(false);
}
void UseBoots(const arms::Arm* right, const arms::Arm* left) { g_boot[0] = right; g_boot[1] = left; }
bool RealArms() { return g_arm[0] != nullptr; }
// The right hand closes around a grip and the arm goes back, down and out to the right, to where his shoulder would be.
// v64: a turn about any line through the origin (degrees; the direction of unit length).
M34 RotAbout(const float d[3], float deg) {
    const float a = deg * kPi / 180.f, c = std::cos(a), sn = std::sin(a), t = 1.f - c;
    M34 m;
    m.r[0][0] = t * d[0] * d[0] + c;        m.r[0][1] = t * d[0] * d[1] - sn * d[2]; m.r[0][2] = t * d[0] * d[2] + sn * d[1];
    m.r[1][0] = t * d[0] * d[1] + sn * d[2]; m.r[1][1] = t * d[1] * d[1] + c;        m.r[1][2] = t * d[1] * d[2] - sn * d[0];
    m.r[2][0] = t * d[0] * d[2] - sn * d[1]; m.r[2][1] = t * d[1] * d[2] + sn * d[0]; m.r[2][2] = t * d[2] * d[2] + c;
    return m;
}
arms::Pose RightPose() {
    // v63: the fist closed further, the cuff right behind the hand, and the arm going back to his shoulder rather than
    // down out of the picture: the sleeve is seen.
    arms::Pose p{ 88.f, 95.f, 1.35f, 0.44f, 45.f, { 0.45f, -0.42f, -0.79f }, 0.03f, 0.52f, 4.6f };   // v64: the fist a little smaller
    if (g_try[5] != 0.f) for (int k = 0; k < 3; ++k) p.elbow[k] = g_try[6 + k];
    if (g_try[12] != 0.f) p.back = g_try[12];
    if (g_try[13] != 0.f) p.curl = g_try[13];
    if (g_try[14] != 0.f) p.curl2 = g_try[14];
    if (g_try[15] != 0.f) p.longer = g_try[15];
    if (g_try[16] != 0.f) p.size = g_try[16];
    if (g_try[17] != 0.f) p.thumb = g_try[17];
    return p;
}
void Try(int i, float v) { if (i >= 0 && i < 32) g_try[i] = v; }
// v64: the left hand under the pistol: cupped under his other fist, the arm in from the lower left.
arms::Pose UnderPose() {
    arms::Pose p{ 80.f, 60.f, 1.2f, 0.50f, 30.f, { -0.62f, -0.34f, -0.71f }, 0.03f, 0.50f, 2.6f };
    return p;
}
// The left lies under the fore-end, the arm going back, down and to the left.
arms::Pose LeftPose() {
    // v64: closed around the pump or the fore-end from below instead of lying open beside it; the forearm thicker and
    // in from the lower left corner, like the right one, not straight up out of the bottom edge.
    arms::Pose p{ 95.f, 80.f, 1.3f, 0.55f, 20.f, { -0.30f, -0.66f, -0.69f }, 0.03f, 0.52f, 1.f };   // v65: the wrist points down to where his elbow is (view_mesh_arms.inc)
    if (g_try[5] != 0.f) for (int k = 0; k < 3; ++k) p.elbow[k] = g_try[9 + k];
    if (g_try[12] != 0.f) p.back = g_try[12];
    if (g_try[16] != 0.f) p.size = g_try[16];
    if (g_try[23] != 0.f) p.curl = g_try[23];
    if (g_try[24] != 0.f) p.curl2 = g_try[24];
    if (g_try[25] != 0.f) p.slim = g_try[25];
    if (g_try[26] != 0.f) p.longer = g_try[26];
    return p;
}

namespace {
float Interval(math::Gun g, const Anim& a) { return a.interval > 0.f ? a.interval : math::Def(g).interval; }
}

// v61: every weapon comes up its own way. Where it is and how it is turned while put away (added to its place at rest),
// how far it swings past its place on the way up, and how long the way takes.
namespace {
struct DrawStyle { float x, y, z, pitch, yaw, roll, over, overRoll, time; };
constexpr DrawStyle kDraw[int(math::Gun::Count)] = {
    // v64: longer and eased (Rig): each comes up past its place and settles, and something on it is worked on the way.
    { 0.10f, -0.34f, -0.05f, -10.f, 12.f, -16.f, 0.f, 0.f, 0.42f },     // the knife: up from his belt, turning over in his hand (Rig)
    { 0.03f, -0.30f, 0.00f, -52.f, 10.f, -8.f, 4.f, 0.f, 0.40f },       // the pistol: flicked up, the slide racked
    { 0.20f, -0.26f, -0.05f, -18.f, 46.f, -34.f, 2.f, -4.f, 0.46f },    // the SMG: from the hip at his side, muzzle swinging in
    { 0.02f, -0.38f, -0.07f, -56.f, 16.f, -18.f, 2.f, 0.f, 0.52f },     // the rifle: muzzle first out of the low ready
    { 0.06f, -0.38f, -0.05f, -42.f, 24.f, -30.f, 3.f, 2.f, 0.60f },     // the shotgun: heavy, then the pump is worked
    { 0.00f, -0.44f, -0.10f, -66.f, 6.f, -12.f, 2.f, 0.f, 0.66f },      // the icicle rifle: long, straight up from below
    { 0.10f, -0.42f, -0.04f, -30.f, 28.f, -40.f, 4.f, 3.f, 0.66f },     // the launcher: heaved up and rolled level
    { -0.03f, -0.44f, 0.00f, -26.f, 8.f, 0.f, 3.f, 0.f, 0.74f },        // the star cannon: lifted with both arms, slowly
};
#include "shooter/view_mesh_moves.inc"
#include "shooter/view_mesh_load.inc"
#include "shooter/view_mesh_bolt.inc"
namespace look4 {
float Wound(float reload) { return reload < 0.f || reload >= 1.f ? 0.f : moves::Wound(math::Gun::Smg, reload); }
float Grate(float reload) { return load1::Open(reload); }
float Spun(float inspect) { return moves::Touched(math::Gun::Smg, Weapon(math::Gun::Smg), inspect, true); }
float Straightened(float inspect) { const float k = moves::Touched(math::Gun::Rifle, Weapon(math::Gun::Rifle), inspect, false); return 16.f * std::sin(k * 2.f * kPi) * (1.f - k); }
}
// What is worked by hand on the way up (the slide, the bolt, the pump), back and home in the last part of it; and in a
// reload, when his hand is at it.
float DrawWork(math::Gun g, const Anim& a) {
    if (g == math::Gun::Icicle) { const bolt1::State s = bolt1::Now(a); return .25f * s.turn + .75f * s.pull; }   // v107
    if (a.reload >= 0.f && a.reload < 1.f && g != math::Gun::Sack) return moves::WorkIn(g, a.reload);
    if (g == math::Gun::Sack || g == math::Gun::Bauble || g == math::Gun::Star) return 0.f;
    const float t = (Clamp01(a.raise) - 0.52f) / 0.42f;
    if (t <= 0.f || t >= 1.f) return 0.f;
    const float way = t < 0.45f ? t / 0.45f : 1.f - (t - 0.45f) / 0.55f;
    return way * way * (3.f - 2.f * way);
}
}
namespace {
Model g_rounds[int(math::Gun::Count)];
bool g_roundBuilt[int(math::Gun::Count)] = {};
const Model& RoundModel(math::Gun g) {
    const int i = std::clamp(int(g), 0, int(math::Gun::Count) - 1);
    if (g_look >= 3) if (const Model* own = look4::Round(g, g_look == 4)) return *own;
    if (!g_roundBuilt[i]) {
        g_roundBuilt[i] = true;
        Model mo;
        mo.parts.reserve(6);
        const Kit k{ mo };
        Maker met = k(paint::kMetal), lac = k(paint::kLacquer);
        switch (g) {
        case math::Gun::Pistol: met.RBox(0.f, 0.f, 0.f, 0.0085f, 0.046f, 0.016f, 0.002f, kGunDark); met.RBox(0.f, 0.047f, 0.002f, 0.006f, 0.004f, 0.010f, 0.001f, kGold); break;
        case math::Gun::Smg: met.RBox(0.f, 0.f, 0.f, 0.010f, 0.062f, 0.017f, 0.002f, kGunDark); lac.RBox(0.f, -0.030f, 0.f, 0.0108f, 0.008f, 0.0178f, 0.001f, kRed); met.RBox(0.f, 0.064f, 0.002f, 0.007f, 0.004f, 0.011f, 0.001f, kGold); break;
        case math::Gun::Rifle: met.RBox(0.f, 0.f, 0.f, 0.011f, 0.040f, 0.026f, 0.002f, kGunDark); lac.RBox(0.f, -0.020f, 0.f, 0.0118f, 0.007f, 0.0268f, 0.001f, kGreen); met.RBox(0.f, 0.042f, 0.002f, 0.008f, 0.004f, 0.018f, 0.001f, kGold); break;
        case math::Gun::Shotgun: lac.Bar(0.f, 0.f, -0.030f, 0.022f, 0.0105f, 0.0105f, kRed, 12); met.Bar(0.f, 0.f, 0.022f, 0.034f, 0.0112f, 0.0112f, kGold, 12); break;
        case math::Gun::Icicle: { Maker ice = k(paint::kIce); met.RBox(0.f, -0.012f, 0.f, 0.012f, 0.012f, 0.030f, 0.002f, kGunDark);
                                   for (int n = 0; n < 3; ++n) ice.Bar(-0.008f + 0.008f * float(n), 0.010f, -0.045f, 0.050f, 0.0050f, 0.0008f, 0xFF9CC4D6, 8); break; }
        case math::Gun::Bauble: look3::launcher::Ornament(met,lac,.030f); break;
        case math::Gun::Star: look3::launcher::Topper(met,lac,.050f); break;
        default: break;
        }
        Shade(mo);
        g_rounds[i] = std::move(mo);
    }
    return g_rounds[i];
}
}
namespace {
}
// v64: his left hand, beyond what it holds: to the clip and back in a reload, away from the weapon while he looks it
// over, and a moment later than the weapon when that comes up.
M34 LeftHand(math::Gun g, const Anim& a) {
    const Model& mo = Weapon(g);
    float x = 0.f, y = 0.f, z = 0.f;
    // v104: in a reload and while he looks it over his hand goes the way of view_mesh_moves.inc. A pistol held in one hand
    // has the other out of the picture, one held in two has it round the lower fingers of the first.
    const bool brace = g == math::Gun::Pistol && mo.ink;
    const auto cup = [](float weight) { return Mul(RotX(-11.f * weight), RotY(12.f * weight)); };
    const float restAt[3] = { g != math::Gun::Pistol ? 0.f : brace ? -.012f : -0.10f, g != math::Gun::Pistol ? 0.f : brace ? -.022f : -0.40f, g != math::Gun::Pistol ? 0.f : brace ? .016f : -0.08f };
    const bool loads = a.reload >= 0.f && a.reload < 1.f && g != math::Gun::Sack;
    if (load1::On(g, mo, a.reload)) return load1::Hand(mo, a.reload);
    if (loads && bolt1::On(g, mo)) return bolt1::Hand(mo, moves::About(mo, moves::LoadPalm(g, mo, a.reload, restAt)), bolt1::Now(a));   // v107
    if (loads)
        return moves::About(mo, moves::LoadPalm(g, mo, a.reload, restAt), brace ? cup(1.f - (Sm(0.f, .10f, a.reload) - Sm(.92f, 1.f, a.reload))) : M34{});
    if (a.inspect >= 0.f && a.inspect < 1.f && g != math::Gun::Sack)
        return moves::About(mo, moves::InspectPalm(g, mo, a.inspect, restAt), brace ? cup(1.f - (Sm(0.f, .10f, a.inspect) - Sm(.92f, 1.f, a.inspect))) : M34{});
    if (bolt1::On(g, mo)) if (const bolt1::State s = bolt1::Now(a); s.hand > 0.f) return bolt1::Hand(mo, M34{}, s);
    const float late = 1.f - Sm(0.35f, 0.90f, Clamp01(a.raise));
    x += -0.05f * late; y += -0.16f * late;
    if (a.dash > 0.f && mo.ink) { x -= .10f * a.dash; y -= .045f * a.dash; z -= .15f * a.dash * (.4f + .6f * std::fabs(a.dashAhead)); }   // v104: his free arm swings back with a dash
    if (g == math::Gun::Pistol && brace && a.parry >= 0.f && a.parry < 1.f && a.raise >= 1.f) {   // v105
        const float on = Clamp01(moves::Guarded(a));
        return Mul(moves::GuardFist(mo, a), Mul(Move(x + restAt[0] * (1.f - on), y + restAt[1] * (1.f - on), z + restAt[2] * (1.f - on)),
                   Mul(Move(mo.left[0], mo.left[1], mo.left[2]), Mul(cup(1.f - on), Move(-mo.left[0], -mo.left[1], -mo.left[2])))));
    }
    if (g == math::Gun::Pistol) {
        // The supporting palm cups the lower fingers.
        if (!brace) return Move(x + restAt[0], y + restAt[1], z + restAt[2]);
        const float join = 1.f - Sm(.58f, .98f, Clamp01(a.raise));
        return Mul(Move(x + restAt[0] - .055f * join, y + restAt[1] - .055f * join, z + restAt[2]),
                   Mul(Move(mo.left[0], mo.left[1], mo.left[2]), Mul(cup(1.f - join), Move(-mo.left[0], -mo.left[1], -mo.left[2]))));
    }
    return Move(x, y, z);
}
namespace {
}
float DrawTime(math::Gun g) { return kDraw[std::clamp(int(g), 0, int(math::Gun::Count) - 1)].time; }
void Palm(math::Gun g, const Anim& a, const Look& look, float out[3]) { Apply(Mul(Rig(g, a, look), LeftHand(g, a)), Weapon(g).left, out); }
namespace {
void BoltCues(const bolt1::Times& k, std::vector<LoadSound>& out) {
    for (const LoadSound& s : { LoadSound{ k.at + .35f * (k.up - k.at), voice::Lift }, { k.back1, voice::Back }, { k.home1, voice::Home }, { k.down1, voice::Lock } }) if (s.t > 0.f) out.push_back(s);
}
}
std::span<const LoadSound> LoadCues(math::Gun g) {
    static std::vector<LoadSound> made[2][int(math::Gun::Count)];
    const Model& mo = Weapon(g);
    std::vector<LoadSound>& out = made[mo.plain ? 1 : 0][std::clamp(int(g), 0, int(math::Gun::Count) - 1)];
    if (!out.empty()) return out;
    const moves::Plan& p = moves::PlanOf(g);
    const bool hearth = load1::On(g, mo, 0.f);
    const float wide = p.work[1] - p.work[0];
    int round = 0;
    for (const LoadSound& s : p.heard) switch (s.what) {
    case 0: out.push_back({ hearth ? .135f : p.hold[0][0], voice::Out }); break;
    case 1: out.push_back({ hearth ? .745f : p.hold[0][1], voice::In }); break;
    case 2: out.push_back({ p.work[0] + .50f * wide, voice::Back }); out.push_back({ p.work[0] + (g == math::Gun::Shotgun ? .98f : .82f) * wide, voice::Home }); break;
    case 3: BoltCues(bolt1::kLoad, out); break;
    case 4: out.push_back({ hearth ? load1::kIn[round] : p.hold[round][1], voice::Round }); round = 1; break;
    case 5: out.push_back({ s.t, voice::Latch }); break;
    default: out.push_back({ s.t, voice::Wind }); break;
    }
    std::sort(out.begin(), out.end(), [](const LoadSound& a, const LoadSound& b) { return a.t < b.t; });
    return out;
}
std::span<const LoadSound> DrawCues(math::Gun g) {     // what is checked on the way up (DrawWork)
    static const std::vector<LoadSound> slide = { { .709f, voice::Back }, { .940f, voice::Home } }, none;
    static const std::vector<LoadSound> bolt = [] { std::vector<LoadSound> v; BoltCues(bolt1::kDraw, v); return v; }();
    if (g == math::Gun::Icicle) return bolt;
    if (g == math::Gun::Sack || g == math::Gun::Bauble || g == math::Gun::Star) return none;
    for (const Part& p : Weapon(g).parts) if (p.id == kSlide && !p.arm) return slide;
    return none;                                       // (the Original SMG has a key instead)
}
std::span<const LoadSound> WorkCues(math::Gun g, bool quick) {
    static const std::vector<LoadSound> pump = { { .391f, voice::Back }, { .596f, voice::Home } }, none;
    static const std::vector<LoadSound> bolt[2] = { [] { std::vector<LoadSound> v; BoltCues(bolt1::kShot, v); return v; }(), [] { std::vector<LoadSound> v; BoltCues(bolt1::kQuick, v); return v; }() };
    return g == math::Gun::Shotgun ? pump : g == math::Gun::Icicle ? bolt[quick ? 1 : 0] : none;
}
float InspectTime(math::Gun g) { return g == math::Gun::Sack ? 3.9f : 3.4f; }   // v81: the cane has four tricks
float FlourishTime(int trick) { return trick == 1 ? 0.80f : trick == 2 ? 0.55f : 0.f; }
// v80: the cane's tricks. Thrown: it leaves his fist, goes up and comes down as a thrown thing does (fastest at his
// hand, slow at the top) and turns evenly, whole turns, so it is caught as it was held. Spun: it slides until the
// middle of its crook is at his fist, goes round that, and slides back.
CaneAir CaneTrick(const Anim& a) {
    CaneAir c;
    const auto thrown = [&c](float u, float high, float turns, float rolls = 0.f) {      // u: 0 leaves the hand .. 1 back in it
        if (u <= 0.f || u >= 1.f) return;
        c.up = high * 4.f * u * (1.f - u);
        c.turn = 360.f * turns * u;
        c.roll = 360.f * rolls * u;
        c.about = 0;
    };
    const auto spun = [&c](float u, float turns) {
        if (u <= 0.f || u >= 1.f) return;
        c.slide = Sm(0.f, 0.16f, u) - Sm(0.84f, 1.f, u);
        c.turn = 360.f * turns * Sm(0.10f, 0.90f, u);
        c.about = 1;
    };
    if (a.inspect >= 0.f && a.inspect < 1.f) {
        if(a.trick<0 && LookNow()>=2){   // v105: rolled between his two hands: the stripes run round like a barber's pole
            c.roll = 360.f * Sm(.29f, .57f, a.inspect);
            return c;
        }
        if(a.trick<0){
            if(a.trick==-1) spun((a.inspect-.34f)/.14f,-1.f);
            return c;
        }
        // v81, four tricks, in his fist for a beat between each: round his finger three times; back the other way
        // twice; a low flip that also rolls round its own length; and thrown high, three turns and two rolls.
        const float i = a.inspect;
        if (i < 0.31f) spun((i - 0.08f) / 0.22f, 3.f);
        else if (i < 0.50f) spun((i - 0.34f) / 0.14f, -2.f);
        else if (i < 0.655f) thrown((i - 0.52f) / 0.12f, 0.10f, 1.f, 1.f);
        else thrown((i - 0.67f) / 0.23f, LookNow() >= 3 ? 0.155f : LookNow() == 2 ? 0.115f : 0.25f, 3.f, 2.f);   // v105: no higher than can be seen
    } else if (a.twirl && a.parry >= .46f && a.parry < 1.f) {   // v105: caught, and once round his finger on the way back
        spun((a.parry - .46f) / .52f, 1.f);
    } else if (a.flourish >= 0.f && a.flourish < 1.f) {
        if (a.trick == 1) thrown((a.flourish - 0.16f) / 0.74f, 0.17f, 1.f);
        else if (a.trick == 3) {
            const float u=a.flourish;
            spun(u,-1.f);
            c.turn=-180.f*(Sm(.04f,.4f,u)+Sm(.56f,.96f,u));
        } else if (a.trick == 4) thrown((a.flourish-.12f)/.76f,.085f,-1.f,1.f);
        else if (a.trick == 2) spun((a.flourish - 0.06f) / 0.90f, 2.f);
    }
    return c;
}

M34 Rig(math::Gun g, const Anim& a, const Look& look) {
    const Model& mo = Weapon(g);
    const float shotLen = Interval(g, a);
    const float kick = Kick(a.shot, std::min(0.30f, std::max(0.07f, shotLen * 0.9f)));
    const float amount = Clamp01(a.bobAmount) * look.bobScale;
    const float bobX = std::sin(a.bob) * 0.011f * amount, bobY = -(1.f + std::cos(2.f*a.bob)) * .0045f * amount;
    const float breathe = std::sin(a.time * 1.7f) * 0.0018f, drift = std::sin(a.time * 0.85f);
    // v64: on its way up it goes a little (a twentieth) past its place and settles there, the way a thing with weight
    // arrives, instead of gliding in at an even pace.
    const float up1 = Clamp01(a.raise) - 1.f, lowered = -(2.2f * up1 * up1 * up1 + 1.2f * up1 * up1);
    const float fall = std::clamp(a.fall, -1.f, 1.f);
    // v58: a kick is never twice the same: it throws the front a little to one side and twists the weapon in the
    // hand, and after it the weapon shakes itself still. A heavy weapon does all of it more.
    const float side = Chance(a.shots, 1) * 2.f - 1.f, twist = Chance(a.shots, 2) < 0.5f ? -1.f : 1.f;
    const float shake = a.shot >= 0.f && a.shot < 0.7f ? std::sin(a.shot * 36.f) * std::exp(-a.shot * 8.5f) : 0.f;
    // The pump or the bolt being worked: the weapon dips and rolls with it. v64: a slide or a bolt handle checked on the
    // way up is a small thing, and moves it far less.
    const float work = std::max(Work(g, a), DrawWork(g, a) * (g == math::Gun::Shotgun ? 1.f : g == math::Gun::Icicle ? (a.raise < 1.f ? 0.45f : 1.f) : 0.3f));
    const bolt1::State bolt = g == math::Gun::Icicle ? bolt1::Now(a) : bolt1::State{};   // v107: it is brought up to his hand, and takes the stops
    const float coming = std::sin(Clamp01(a.raise) * kPi);   // on its way up
    const DrawStyle& ds = kDraw[std::clamp(int(g), 0, int(math::Gun::Count) - 1)];
    const float hurt = Clamp01(a.hurt), hurtK = hurt * hurt;
    float inHand = 0.f;   // v64: degrees it is turned in his hand, about his forearm
    const float dry = a.dry >= 0.f && a.dry < 0.25f ? std::sin(a.dry * 60.f) * (1.f - a.dry / 0.25f) : 0.f;
    float x = (look.centre ? 0.f : 0.150f + mo.hold[0] * kSize) + bobX - a.swayX * 0.014f + drift * 0.0012f + side * kick * 0.004f + lowered * ds.x + hurtK * 0.020f;
    float y = -0.125f + mo.hold[1] * kSize + bobY + breathe - a.swayY * 0.010f + fall * 0.012f - a.land * 0.030f + lowered * ds.y + kick * mo.back * 0.30f
              - work * 0.012f - hurtK * 0.050f + (a.reload < 0.f && a.raise >= 1.f ? bolt.hand * 0.034f : 0.f);
    float z = 0.54f + mo.hold[2] * kSize - kick * mo.back - work * 0.015f + lowered * ds.z - hurtK * 0.03f - bolt.jolt * 0.010f;
    float pitch = kick * mo.lift + shake * mo.lift * 0.30f + a.swayY * 2.f + lowered * ds.pitch - a.land * 4.f + coming * ds.over - work * 5.f
                  + std::sin(a.bob * 2.f) * 0.5f * amount + std::sin(a.time * 1.7f + 1.f) * 0.25f - hurtK * 9.f + bolt.jolt * 1.6f;
    float yaw = (look.centre ? 0.f : -2.5f - mo.turn) - a.swayX * 2.5f + side * kick * mo.lift * 0.35f + lowered * ds.yaw + std::cos(a.bob) * 0.6f * amount + hurtK * 6.f;
    float roll = a.swayX * 3.f + std::sin(a.bob) * 1.2f * amount + twist * kick * (1.5f + mo.lift * 0.30f) + shake * 1.2f + lowered * ds.roll + coming * ds.overRoll
                 + work * (g == math::Gun::Icicle ? 9.f : 5.f) + drift * 0.35f + hurtK * 14.f + dry * 3.f;
    if (a.reload >= 0.f && a.reload < 1.f && g != math::Gun::Sack) {
        // v62: something new goes in. v104: the weapon is brought up before him with the side turned to him that he works at
        // (moves::Plan), gives as the old one leaves, is pushed as the new one goes home, and shakes a little at every
        // turn of the key; a heavy one less than a light one.
        const float t = a.reload;
        const moves::Plan& plan = moves::PlanOf(g);
        const float down = Sm(0.f, 0.17f, t) - Sm(0.86f, 1.f, t);
        const auto bump = [t](float at, float wide) { return std::exp(-(t - at) * (t - at) / wide); };
        const bool rounds = plan.hold[1][0] < 1.f, star = g == math::Gun::Star;
        const float off = rounds || star ? 0.f : bump(plan.hold[0][0] + 0.03f, 0.0010f);
        const float home = bump(plan.hold[0][1], 0.0007f) + (rounds ? bump(plan.hold[1][1], 0.0007f) : 0.f);
        float click = 0.f;
        for (int i = 0; i < plan.turns; ++i) click += bump(plan.work[0] + (float(i) + 0.35f) * (plan.work[1] - plan.work[0]) / float(plan.turns), 0.0005f);
        x += plan.pose[0] * down - 0.010f * off + 0.012f * home;
        y += (plan.pose[1] + std::clamp(-0.8f * look.ofs[1], 0.f, 0.08f)) * down - 0.008f * off + 0.011f * home - 0.005f * click;
        z += plan.pose[2] * down;
        yaw += plan.pose[3] * down + 3.f * off - 3.5f * home;
        pitch += plan.pose[4] * down - 3.f * off + 3.f * home + 1.2f * click;
        roll += plan.pose[5] * down - 4.f * off + 5.f * home - 2.5f * click;
    }
    if (const float on = moves::Guarded(a); on != 0.f || a.met >= 0.f) {   // v68; v105: each weapon its own way
        const moves::Guard& to = moves::GuardOf(g, mo);
        const moves::Given gave = moves::Gave(a);
        const float busy = a.reload >= 0.f && a.reload < 1.f ? .35f : 1.f;     // (his hands are full: it is only pushed forward)
        const float lift = std::clamp(-look.ofs[1], 0.f, .08f) * .8f;          // held low, it is brought up to where it is needed
        x += to.x * on * busy; y += (to.y + lift) * on; z += to.z * on;
        yaw += to.yaw * on * busy; pitch += to.pitch * on * busy; roll += to.roll * on * busy; inHand += to.turn * on;
        z -= .070f * gave.back; y -= .012f * gave.back; pitch += 7.f * gave.back; roll += 5.f * gave.shake; yaw += 3.f * gave.shake;
        x += .060f * gave.off; z += .035f * gave.off; yaw += 15.f * gave.off; roll -= 12.f * gave.off;
    }
    if (a.inspect >= 0.f && a.inspect < 1.f) {
        // v64: he looks it over because he was asked to. His left hand lets go; the weapon is brought up before him and
        // turned in his hand so that its left side is seen, held, turned the other way round so that its right side is
        // seen (its mouth to the left), held, and brought back. A long one is swung less, or it would leave the picture.
        const float i = a.inspect, wa = Sm(0.06f, 0.20f, i) - Sm(0.42f, 0.56f, i), wb = Sm(0.42f, 0.56f, i) - Sm(0.84f, 0.98f, i);
        const float live = std::sin(i * 21.f) * (wa + wb);
        if (g == math::Gun::Sack) {
            // v65: the knife, in three parts, each a thing a hand can do. He brings it up before him and turns his
            // palm up, so the blade lies across the picture with one flat side to him; he rolls his forearm over, palm
            // down, and the other side shows, the blade swinging through upright on the way; and he takes it back.
            // No more than a quarter turn of the forearm either way from where it rests.
            // v80: the cane's tricks (CaneTrick): his hand comes up before him and holds still under it; it flicks up
            // as the cane leaves it and gives as it lands.
            // v81: four tricks; his wrist goes round with each spin (and the other way with the second, his hand
            // drifting across); a small flick and catch for the low flip, a big one for the high throw, his hand
            // dipping first, reaching up to meet the cane and giving under it.
            const float held = Sm(0.02f, 0.08f, i) - Sm(0.92f, 0.995f, i);
            const auto bump = [i](float at, float wide) { return std::exp(-(i - at) * (i - at) / wide); };
            const float dip = bump(0.655f, 0.0002f), toss = bump(0.675f, 0.0003f), land = bump(0.905f, 0.0005f), reach = Sm(0.80f, 0.89f, i) - Sm(0.90f, 0.94f, i);
            const float toss1 = bump(0.525f, 0.0002f), land1 = bump(0.645f, 0.0002f);
            const float round = i > 0.08f && i < 0.30f ? std::sin((i - 0.08f) / 0.22f * 6.f * kPi) : i > 0.34f && i < 0.48f ? -std::sin((i - 0.34f) / 0.14f * 4.f * kPi) : 0.f;
            const float roundC = i > 0.08f && i < 0.30f ? std::cos((i - 0.08f) / 0.22f * 6.f * kPi) * (Sm(0.08f, 0.11f, i) - Sm(0.27f, 0.30f, i)) : 0.f;
            const float across = Sm(0.31f, 0.37f, i) - Sm(0.46f, 0.52f, i);
            if (a.trick < 0 && mo.ink) {   // v105: held up slantwise before him, in both hands (CaneHand), looked at, and its bell rung
                const float up = Sm(.01f, .13f, i) - Sm(.86f, .99f, i), take = std::exp(-(i - .275f) * (i - .275f) / .0004f), ring = std::exp(-(i - .725f) * (i - .725f) / .0003f);
                const float sway = std::sin(i * 15.f) * up, near = Sm(.30f, .44f, i) - Sm(.52f, .64f, i);
                x += -.135f * up; y += .150f * up + .006f * near - .006f * take; z += (.045f - .030f * near) * up;
                yaw += -4.f * up; pitch += 20.f * up + .8f * sway; roll += -22.f * up + 2.5f * take - 3.f * ring + 1.2f * sway;
                inHand += 8.f * up;
            } else if(a.trick<0) {
                const float show=Sm(.08f,.26f,i)-Sm(.65f,.88f,i);
                x-=.085f*held;
                y+=.018f*held;
                yaw-=16.f*held;
                pitch+=19.f*held;
                roll+=30.f*show-15.f*held;
                inHand+=45.f*show;
            } else {
            {   // v105: high enough for the whole round of the spins to be seen; down again for what is thrown
                const float up = Sm(.03f, .10f, i) - Sm(.47f, .53f, i);
                x -= .015f * up; y += .098f * up; z += .100f * up;
            }
            x += -0.100f * held + 0.005f * roundC - 0.022f * across;
            y += 0.030f * held + 0.006f * round + 0.014f * toss1 - 0.010f * land1 - 0.016f * dip + 0.034f * toss + 0.020f * reach - 0.030f * land;
            z += -0.01f * held;
            yaw += -8.f * held + 6.f * across;
            pitch += 30.f * held + 5.f * toss1 - 4.f * land1 - 6.f * dip + 12.f * toss - 10.f * land;
            roll += 3.f * round - 6.f * across;
            inHand += 20.f * held + 4.f * round;
            }
        } else if (mo.ink && (g==math::Gun::Icicle || g==math::Gun::Bauble || g==math::Gun::Star)) {
            // Turn long weapons broadside, then roll the mechanism into view.
            const float held=wa+wb;
            x-=.086f*held;
            y+=.078f*wa+.045f*wb;
            z+=.068f*held;
            yaw+=-37.f*wa-13.f*wb+live;
            pitch+=6.f*wa+4.f*wb;
            roll+=-4.f*wa+27.f*wb+live;
        } else {
            const float k = std::clamp(0.30f / std::max(0.1f, mo.muzzle[2]), 0.50f, 1.f);
            x += -0.080f * wa - 0.060f * wb; y += (0.040f * wa + 0.045f * wb) * k; z += -0.02f * (wa + wb);
            yaw += (30.f * wa - 70.f * wb) * k + live * 0.5f;
            pitch += (10.f * wa + 12.f * wb) * k + live * 0.4f;
            if(g==math::Gun::Pistol && g_look>=2){
                const float trace=Sm(.56f,.72f,i)-Sm(.75f,.9f,i);
                z-=.035f*trace;
                yaw+=12.f*trace;
                roll-=13.f*trace;
            }
            inHand += -50.f * wa - 16.f * wb + live;
        }
    }
    if (g == math::Gun::Sack) {
        // v64: the knife. Held with the blade up out of his fist, tipped forward and in toward the middle. Everything it
        // does is a turn in his hand and a move of his arm, so that his forearm stays where a forearm can be. The quick
        // attack is a slash from the right across, and the next one back from the left; the hard one (the other button)
        // is drawn back to his side and driven forward. One that meets something stops there for a moment.
        if (mo.ink) {
            pitch -= 17.f; yaw -= 9.f; roll += 19.f;
            x += .039f; y -= .047f; z += .051f;
        } else { pitch -= 42.f; yaw -= 12.f; roll += 22.f; }
        if (a.flourish >= 0.f && a.flourish < 1.f && !(a.inspect >= 0.f && a.inspect < 1.f)) {   // v80: drawn with a trick: the flick and the catch
            const float f = a.flourish, toss = a.trick == 1 ? std::exp(-(f - 0.16f) * (f - 0.16f) / 0.004f) : 0.f, land = a.trick == 1 ? std::exp(-(f - 0.92f) * (f - 0.92f) / 0.004f) : 0.f;
            const float open = Sm(0.f, 0.15f, f) - Sm(0.85f, 1.f, f);
            x += -0.050f * open; y += 0.025f * open + 0.026f * toss - 0.020f * land;
            pitch += 18.f * open + 9.f * toss - 7.f * land;
        }
        // v65: it comes up point first from low at his side and his wrist straightens: no turning over in a still fist.
        const float low = std::max(0.f, lowered);
        pitch += -46.f * low; inHand += 38.f * low; roll += -14.f * low;
        const float len = a.stab ? 0.78f : 0.42f, meet = a.stab ? 0.33f : 0.36f;
        constexpr float kStop = 0.07f;
        float since = a.shot;
        if (a.struck && since > meet * len) since = std::max(meet * len, since - kStop);   // held where it met
        const float t = since >= 0.f && since < len ? since / len : 1.f;
        // Every attack: drawn back (w), then fast through (on), then slowly home, dipping a little on the way as an arm
        // that has swung does. `w` and `on` weigh the two poses each attack is made of.
        struct Pose { float x, y, z, yaw, pitch, roll, turn; };
        const auto play = [&](float t0, float t1, float t2, const Pose& back, const Pose& through) {
            const float u = Clamp01((t - t0) / (t1 - t0)), go = u * u * (3.f - 2.f * u) * (0.6f + 0.4f * u);   // slow off, fast at the end
            const float w = Sm(0.f, t0, t) * (1.f - go), home = Sm(t2, 1.f, t), on = go * (1.f - home);
            const float dip = std::sin(home * kPi) * go;
            x += back.x * w + through.x * on; y += back.y * w + through.y * on - 0.022f * dip; z += back.z * w + through.z * on - 0.02f * dip;
            yaw += back.yaw * w + through.yaw * on; pitch += back.pitch * w + through.pitch * on; roll += back.roll * w + through.roll * on;
            inHand += back.turn * w + through.turn * on;
        };
        if (a.stab)   // drawn back to his side, the point forward, and driven straight in
            play(0.24f, 0.37f, 0.52f, { 0.05f, -0.025f, -0.13f, 4.f, -30.f, -16.f, 10.f }, { -0.06f, 0.050f, 0.25f, -14.f, -30.f, -12.f, -8.f });
        else if (a.shots % 2 == 0)   // from the upper right down across to the left, the edge leading
            play(0.17f, 0.40f, 0.54f, { 0.06f, 0.045f, -0.03f, 16.f, 14.f, -26.f, 12.f }, { -0.23f, -0.045f, 0.10f, -24.f, -26.f, 52.f, -30.f });
        else                         // and back: his hand across to the left first, then out to the right
            play(0.24f, 0.46f, 0.60f, { -0.21f, 0.01f, 0.05f, -26.f, -16.f, 58.f, -34.f }, { 0.06f, 0.00f, 0.11f, 20.f, -6.f, -40.f, 16.f });
    }
    x += g_try[0] + (look.centre ? 0.f : look.ofs[0]); y += g_try[1] + look.ofs[1]; z += g_try[2] + look.ofs[2]; yaw += g_try[3]; pitch += g_try[4];
    // Secondary motion is driven by event time, never the number of rendered frames.
    // The grip, support hand, sight and flash all inherit this transform.
    struct Handling {
        float mass, bank, drive, lift, check, seat, rollIn, inspect;
    };
    static constexpr Handling feel[] = {
        {.64f,  9, .016f,  4,  .22f,.58f,  14, -6}, // cane
        {.73f, -6, .017f,  5,  .30f,.66f, -12, 14}, // free wrist
        {.54f,  3, .009f,  2,  .31f,.60f,  10,-12}, // compact
        {1.0f, -3, .016f,  3,  .31f,.60f,   7,  9}, // shoulder stock
        {1.5f,  5, .035f,  6,  .34f,.64f, -10,  7}, // pump
        {1.2f, -4, .025f,  4,  .29f,.61f,  -9,-11}, // bolt
        {1.3f,  7, .027f,  5,  .33f,.63f,  11, 13}, // break action
        {1.6f, -7, .033f,  6,  .35f,.65f, -12,-12}, // cannon
    };
    static_assert(sizeof(feel)/sizeof(*feel)==int(math::Gun::Count));
    const Handling& h=feel[int(g)];
    const float w=h.mass;
    // Brace against acceleration. The stock tucks under the shoulder on a
    // slide and the whole rig banks opposite the sidestep, hands included.
    const float carry = look.bobScale * Clamp01(a.raise) * (a.reload >= 0.f || a.inspect >= 0.f ? .35f : 1.f);
    const float tuck = carry * (.7f*a.dash + a.slide);
    const float bank = carry * a.strafe;
    x -= .012f*bank + .018f*tuck;
    y -= (.020f+.006f*w)*tuck;
    z -= .032f*w*tuck;
    pitch += 3.f*a.slide*carry - 4.f*a.dash*carry;
    roll += 4.f*bank + 11.f*tuck;
    yaw -= 1.6f*bank;
    {   // v104: a dash is seen in the whole weapon: it lags behind his way and tips to it
        const float d = carry*a.dash;
        x -= .040f*a.dashSide*d; z -= .045f*a.dashAhead*d; y -= .014f*d;
        roll -= 12.f*a.dashSide*d; yaw -= 5.f*a.dashSide*d; pitch -= 5.f*a.dashAhead*d;
    }
    const auto beat=[](float u,float start,float peak,float end){
        return Sm(start,peak,u)-Sm(peak,end,u);
    };
    // Carry the weight forward on the leading foot. Dampen lateral motion at centre.
    const float stride=amount*std::sin(a.bob-.32f*w);
    const float foot=amount*std::sin(2.f*a.bob-.6f*w);
    const float breath=std::sin(a.time*2.15f/w)*look.bobScale;
    x+=(look.centre?.002f:.006f)*stride;
    y+=w*(.0016f*breath+.0028f*foot);
    z-=.010f*amount*w+.004f*foot;
    pitch-=amount*1.6f*w+fall*1.15f*look.bobScale;
    roll+=1.8f*stride-.9f*a.swayX*w+.25f*breath;
    const float draw=beat(a.raise,.15f,.60f,.89f)-.25f*beat(a.raise,.82f,.93f,1.f);
    yaw+=draw*h.bank; roll+=draw*h.rollIn; y+=draw*.013f;
    if(g==math::Gun::Sack){
        const float u=a.shot/(a.stab?.78f:.42f);
        const float follow=beat(u,.38f,.53f,.90f);
        const float recoil=a.struck?beat(u,.37f,.47f,.72f):0.f;
        const float direction=a.stab?0.f:(a.shots%2?1.f:-1.f);
        roll+=direction*(9.f*follow-13.f*recoil);
        pitch+=6.f*recoil-4.f*follow;
        z+=.018f*follow-.032f*recoil;
    } else {
        // Short impulse, delayed muzzle rise and a smaller counterstroke.
        const float u=a.shot/std::min(.32f*w,shotLen);
        const float impulse=beat(u,0,.13f,.52f), climb=beat(u,.04f,.26f,.71f);
        const float settle=beat(u,.46f,.73f,1.f);
        z+=h.drive*(.23f*settle-impulse);
        // A wide bell needs clearance below the flying round during the kick.
        const bool launcher=mo.ink && (g==math::Gun::Bauble || g==math::Gun::Star);
        pitch+=h.lift*(climb-.28f*settle)*(launcher?.52f:1.f);
        roll+=h.bank*(climb-.42f*settle);
        yaw+=h.bank*.32f*(impulse-settle)*(launcher?.32f:1.f);
        if(g==math::Gun::Shotgun){ x-=.016f*work; roll-=10.f*work; }
        if(g==math::Gun::Icicle){ y+=.014f*work; yaw+=6.f*work; }
    }
    if (a.inspect >= 0.f && a.inspect < 1.f && g != math::Gun::Sack) {   // v104: it gives under his hand as he touches it
        const moves::Touch touch = moves::TouchOf(g, mo);
        const float met = beat(a.inspect, touch.on - .02f, touch.on + .02f, touch.off + .04f) / w;
        y -= .007f*met; roll -= 3.f*met; yaw += 1.5f*met;
        y += .8f*(Sm(0.f,.14f,a.inspect)-Sm(.86f,1.f,a.inspect))*std::clamp(-look.ofs[1],0.f,.08f);   // held low, it is brought up to be looked at
    }
    const float show=beat(a.inspect,.08f,.30f,.49f)-beat(a.inspect,.48f,.71f,.96f);
    roll+=h.inspect*show;
    pitch+=h.lift*.75f*show;
    z-=std::abs(show)*.021f;
    inHand += g_try[28];
    M34 m = Move(x, y, z);
    m = Mul(m, RotY(yaw));
    m = Mul(m, RotX(pitch));
    m = Mul(m, RotZ(roll));
    if (inHand != 0.f) {   // v64: turned in his hand: about his forearm, through his fist, so that his arm stays where it is
        const M34 about = Mul(Move(mo.fist[0], mo.fist[1], mo.fist[2]), Mul(RotAbout(mo.fore, inHand), Move(-mo.fist[0], -mo.fist[1], -mo.fist[2])));
        m = Mul(m, about);
    }
    m = Mul(m, Scale(kSize, kSize, kSize));
    return m;
}

// v63: the pieces are slimmer (Weapon), and so is the way each moving one is set into its weapon.
M34 Slimmed(math::Gun g, int part, M34 m) {
    if (part == kFlash || part == kClip) return m;   // (the flash is set at the mouth, which is already where it is)
    const Model& mo = Weapon(g);
    m.r[0][3] *= mo.slim[0]; m.r[1][3] *= mo.slim[0]; m.r[2][3] *= mo.slim[1];
    return m;
}
namespace {
// v104: what is in his hand goes exactly where his hand goes: from where it is when the thing is home.
bool Carries(math::Gun g, const Model& mo, int part) {
    return g == math::Gun::Star ? mo.plain && part == kTrim : part == kClip && g != math::Gun::Sack && g != math::Gun::Shotgun && g != math::Gun::Bauble;
}
M34 Carried(math::Gun g, const Anim& a, int which) {
    Anim home = a;
    home.reload = moves::PlanOf(g).hold[which][1];
    return Mul(LeftHand(g, a), moves::Undo(LeftHand(g, home)));
}
M34 OwnMove(math::Gun g, int part, const Anim& a);
}
M34 PartMove(math::Gun g, int part, const Anim& a) {
    const M34 own = OwnMove(g, part, a);
    if (const int held = moves::Held(g, a.reload); held >= 0 && Carries(g, Weapon(g), part)) return Mul(Carried(g, a, held), own);
    if (g == math::Gun::Star && part == kTrim && a.reload > 0.f && a.reload < moves::PlanOf(g).hold[0][0] && Weapon(g).plain) {   // the spent one drops off its back
        const float t = a.reload / moves::PlanOf(g).hold[0][0];
        return Mul(Move(-0.03f * t, 0.02f * t - 0.42f * t * t, -0.05f * t), Mul(Move(0.f, 0.041f, -0.112f), Mul(RotX(-150.f * t), Mul(Move(0.f, -0.041f, 0.112f), own))));
    }
    return own;
}
namespace {
M34 OwnMove(math::Gun g, int part, const Anim& a) {
    if (g == math::Gun::Sack) {   // v80: the cane out of his hand, in its own frame (z up out of his fist), then back into the weapon's
        if (part == kDetail) {
            const float rung = a.trick < 0 && a.inspect > .725f && a.inspect < 1.f ? (a.inspect - .725f) * InspectTime(g) : -1.f;   // v105: by his finger
            const float swing = 18.f*std::sin(a.shot*30.f)*std::exp(-8.f*std::max(0.f,a.shot)) + (rung > 0.f ? 62.f * std::sin(rung * 27.f) * std::exp(-3.f * rung) : 0.f);
            const M34 pivot=Move(-.016f,.021f,-.013f);
            const M34 rock=Mul(RotZ(swing+7.f*a.swayX),RotX(9.f*a.land+4.f*std::sin(a.bob)*a.bobAmount));
            return Mul(PartMove(g,kClip,a),Mul(pivot,Mul(rock,Move(.016f,-.021f,.013f))));
        }
        if (part != kClip) return M34{};
        const CaneAir c = CaneTrick(a);
        if (c.up == 0.f && c.turn == 0.f && c.slide == 0.f && c.roll == 0.f) return M34{};
        const bool cane=LookNow()>=2;
        const float py = c.about && !cane ? kCaneHook * kCaneSide : 0.f;
        const float pz = cane ? (c.about ? -.026f : .016f) : (c.about ? kCaneFoot : kCaneMid);
        // Shift the spinning cane left and slightly toward the eye, clear of the closed knit fingers.
        const float clearX = cane && c.about ? -0.028f * c.slide : 0.f;
        const float clearY = cane && c.about ? 0.038f * c.slide : 0.f;
        const float clearZ = cane && !c.about ? 0.020f * std::sin(std::clamp(c.up / 0.17f, 0.f, 1.f) * kPi * 0.5f) : 0.f;
        const M34 local = Mul(Move(clearX, clearY - py * c.slide, c.up + clearZ - (c.about ? pz * c.slide : 0.f)), Mul(Move(0.f, py, pz), Mul(RotX(-c.turn), Mul(RotZ(c.roll), Move(0.f, -py, -pz)))));
        return Mul(RotX(90.f), Mul(local, RotX(-90.f)));
    }
    if (Weapon(g).plain && (part == kDetail || part == kTrim || part == kClip))
        if (M34 own; look4::Move(g, part, a, own)) return own;
    if (part == kDetail) {
        const float t = std::max(0.f,a.shot);
        const float kick = std::sin(32.f*t)*std::exp(-9.f*t);
        const auto hinge = [](float y, float z, M34 rotation) {
            return Mul(Move(0,y,z),Mul(rotation,Move(0,-y,-z)));
        };
        switch (g) {
        case math::Gun::Pistol: {
            const float flare = 1.f+.32f*std::max(0.f,kick);
            return hinge(Weapon(g).muzzle[1],.116f,Scale(flare,flare,1.f));
        }
        case math::Gun::Smg: return hinge(.056f,-.050f,RotX(17.f*kick+5.f*a.land));
        case math::Gun::Rifle: return hinge(.056f,-.020f,RotZ(13.f*kick-6.f*a.swayX));
        case math::Gun::Shotgun:
            return Mul(PartMove(g,kSlide,a),hinge(.001f,.508f,RotX(24.f*kick+14.f*Work(g,a))));
        default: return M34{};
        }
    }
    if (part == kTrim) {
        const float t = std::max(0.f,a.shot);
        const float kick = std::sin(25.f*t)*std::exp(-9.f*t);
        const float wind = moves::Touched(g,Weapon(g),a.inspect,true);
        const float lift = std::sin(moves::Touched(g,Weapon(g),a.inspect,false)*kPi);
        const float on = moves::Notches(g,a.reload);
        const auto spin = [](float y,float angle) {
            return Mul(Move(0,y,0),Mul(RotZ(angle),Move(0,-y,0)));
        };
        switch(g) {
        case math::Gun::Pistol: return Mul(PartMove(g,kSlide,a),Move(0,-.015f*kick-.007f*lift,0));
        case math::Gun::Smg: return spin(.028f,720.f*wind+45.f*(float(a.shots%8)-1.f+Sm(0,.075f,t)));
        case math::Gun::Rifle: return spin(.033f,19.f*kick+5.f*a.swayX+lift*12.f*std::sin(22.f*a.inspect));
        case math::Gun::Shotgun: return Move(0,.003f*std::sin(12.f*a.time)+.008f*kick,0);
        case math::Gun::Bauble:
            return spin(look3::launcher::axis,60.f*(float(a.shots%6)-1.f+Sm(0,.34f,t)+on)+720.f*wind);
        case math::Gun::Star:
            return spin(look3::launcher::axis,24.f*a.time+360.f*Sm(0,.68f,t)+720.f*wind+(a.reload>=0.f ? 720.f*Sm(.60f,.96f,a.reload) : 0.f));
        default: return M34{};
        }
    }
    if (part != kFlash && part != kClip && Weapon(g).own) {   // v64: the second look: built where it rests
        const Model& mo = Weapon(g);
        if (part != kSlide) return M34{};
        float way = 0.f;
        if (g == math::Gun::Shotgun || g == math::Gun::Icicle) way = std::max(Work(g, a), DrawWork(g, a));
        else {
            const float len = g == math::Gun::Pistol ? 0.13f : Interval(g, a), t = a.shot >= 0.f && a.shot < len ? a.shot / len : 1.f;
            way = std::max(t < 0.28f ? t / 0.28f : t < 1.f ? 1.f - (t - 0.28f) / 0.72f : 0.f, DrawWork(g, a));
        }
        if (g == math::Gun::Icicle) return bolt1::Bolt(mo, bolt1::Now(a));
        M34 m = Move(0.f, 0.f, -mo.slideBack * way);
        if (mo.slideTurn != 0.f)
            m = Mul(m, Mul(Move(mo.slideAxis[0], mo.slideAxis[1], 0.f), Mul(RotZ(mo.slideTurn * std::min(1.f, way * 4.f)), Move(-mo.slideAxis[0], -mo.slideAxis[1], 0.f))));
        return m;
    }
    if (g == math::Gun::Bauble && part == kHammer) {   // the drum: a sixth of a turn with every shot
        const float t = std::clamp(a.shot / 0.35f, 0.f, 1.f);
        return Mul(Move(0.f, -0.022f, 0.150f), RotZ(-60.f * (1.f - t * t * (3.f - 2.f * t)) + 360.f * Sm(0.30f, 0.95f, Clamp01(a.raise))
                                                         - 60.f * moves::Notches(g, a.reload) + 720.f * moves::Touched(g, Weapon(g), a.inspect, true)));   // v64: spun as it comes up
    }
    if (g == math::Gun::Star && part == kHammer) {     // the star: always turning slowly, fast right after a shot
        const float spin = a.time * 70.f + 900.f * std::max(0.f, 1.f - a.shot / 1.2f) * std::max(0.f, 1.f - a.shot / 1.2f)
                           + 540.f * Clamp01(a.raise) * Clamp01(a.raise);                        // v61: it runs up as the cannon is lifted
        return Mul(Move(0.f, 0.042f, 0.452f), RotZ(spin));
    }
    if (g == math::Gun::Icicle && part == kSlide) {    // the bolt: lifted, pulled back and pushed home after the shot
        const float way = std::max(Work(g, a), DrawWork(g, a));
        return Mul(Move(0.f, 0.f, 0.030f - 0.060f * way), RotZ(-35.f * std::min(1.f, way * 4.f)));
    }
    if (part == kClip && g == math::Gun::Smg && Weapon(g).ink) {
        const float angle = 60.f*(float(a.shots%6)-1.f+Sm(0.f,.075f,a.shot));
        return Mul(Move(0.f,-.044f,.110f),
                   Mul(RotX(angle),Move(0,.044f,-.110f)));
    }
    if (part == kClip) return M34{};
    if (g == math::Gun::Pistol && part == kSlide) {    // v63: the slide: thrown back by the shot and home again at once
        const float t = a.shot >= 0.f && a.shot < 0.13f ? a.shot / 0.13f : 1.f;
        const float way = std::max(t < 0.28f ? t / 0.28f : t < 1.f ? 1.f - (t - 0.28f) / 0.72f : 0.f, DrawWork(g, a));   // v64: racked as it comes up
        return Move(0.f, 0.f, 0.072f - 0.040f * way);
    }
    if (part == kSlide) {
        const float len = Interval(g, a);
        if (g == math::Gun::Shotgun) {
            // The pump: back and forward again once the kick is over.
            return Move(0.f, 0.f, 0.330f - 0.085f * std::max(Work(g, a), DrawWork(g, a)));
        }
        // A bolt: thrown back by the shot, forward again before the next.
        const float t = a.shot >= 0.f && a.shot < len ? a.shot / len : 1.f;
        const float way = std::max(t < 0.3f ? t / 0.3f : t < 1.f ? 1.f - (t - 0.3f) / 0.7f : 0.f, DrawWork(g, a));   // v64: and checked on the way up
        return Move(0.f, 0.f, (g == math::Gun::Rifle ? 0.060f : 0.110f) - 0.045f * way);
    }
    if (g == math::Gun::Pistol && part == kHammer) {
        // Hinged at the back of the frame: it falls forward with the shot and is cocked again right after.
        // (v58: it snaps down at once, stays down while the weapon kicks, and is thumbed back with a little overshoot.)
        const float t = a.shot;
        float k = 0.f;
        if (t >= 0.f && t < 0.02f) k = t / 0.02f;
        else if (t < 0.11f) k = 1.f;
        else if (t < 0.26f) { const float u = (t - 0.11f) / 0.15f; k = 1.f - u * u * (3.f - 2.f * u) - 0.12f * std::sin(u * kPi); }
        return Mul(Move(0.f, 0.0225f, -0.047f), RotX(-34.f + k * 42.f));
    }
    if (part == kFlash) {
        const Model& mo = Weapon(g);
        return Mul(Move(mo.muzzle[0], mo.muzzle[1], mo.muzzle[2] + 0.02f), RotZ(a.shot * 5000.f + a.time * 900.f));
    }
    return M34{};
}
}

bool FlashOn(math::Gun g, const Anim& a) { return g != math::Gun::Sack && a.shot >= 0.f && a.shot < 0.045f; }

// An octahedron with dark tips concentrates additive light at its waist.
static void Spark(Maker m,float width,float length,uint32_t tint) {
    const float low[]={0.f,0.f,-length}, high[]={0.f,0.f,length};
    const float n[]={0.f,0.f,-1.f};
    const auto a=m.Add(low,n,0xff000000), b=m.Add(high,n,0xff000000);
    uint16_t ring[4];
    for(int i=0;i<4;++i) {
        const float angle=.5f*kPi*i;
        const float p[]={width*std::cos(angle),width*std::sin(angle),0.f};
        ring[i]=m.Add(p,n,tint);
    }
    for(int i=0;i<4;++i) {
        m.Tri(a,ring[i],ring[(i+1)%4]);
        m.Tri(b,ring[(i+1)%4],ring[i]);
    }
}

static void LaunchFlash(Part& light,const M34& muzzle,bool star,float t,float amount,unsigned seed) {
    const float u=t/.21f;
    const int count=int(std::ceil(amount*(star?15:12)));
    for(int i=0;i<count;++i) {
        const float spin=360.f*i/count+Chance(seed,10+i)*18.f;
        const float angle=22.f+48.f*Chance(seed,40+i);
        const float travel=(.045f+u*(.19f+.15f*Chance(seed,70+i)))*(star?1.18f:1.f);
        const float r=amount*(1-u);
        const M34 path=Mul(RotZ(spin+u*(star?68.f:12.f)),RotX(angle));
        Spark({light,Mul(muzzle,Mul(path,Move(0,0,travel)))},
              (.003f+.008f*(1-Sm(0,.055f,t)))*r,
              (star?.056f:.043f)*r*(.52f+.76f*Chance(seed,90+i)),
              i%3==0?0xffab7332:star?0xff4682ae:0xffb42916);
    }
    if(t<.06f) {
        const float r=amount*(1-Sm(.012f,.06f,t));
        Spark({light,Mul(muzzle,Move(0,0,.091f))},.046f*r,.106f*r,0xffffb761);
    }
}

namespace {
// v104: his gloves in the colour asked for. In the Original look the cloth is a grey picture and the corners carry the
// colour; in the others the corners are red as they are made, and are given the new colour's share.
uint32_t GloveTint(uint32_t c, int mat, int gloves) {
    static constexpr float kFelt[kGloves][3] = { { .62f, .035f, .03f }, { .30f, .155f, .07f }, { .165f, .33f, .055f }, { .06f, .10f, .36f }, { .085f, .08f, .095f }, { .74f, .66f, .50f } };
    static constexpr float kWool[kGloves][3] = { { 184.f, 32.f, 43.f }, { 122.f, 68.f, 36.f }, { 42.f, 106.f, 44.f }, { 36.f, 62.f, 142.f }, { 46.f, 44.f, 50.f }, { 206.f, 196.f, 172.f } };
    const int i = std::clamp(gloves, 0, kGloves - 1);
    if (mat != art::kFelt && i == 0) return c;
    const float light = float(std::max({ (c >> 16) & 255, (c >> 8) & 255, c & 255 }));
    const auto ch = [&](int k) { return uint32_t(std::clamp(mat == art::kFelt ? light * kFelt[i][k] / art::kFeltMean : light / 184.f * kWool[i][k], 0.f, 255.f)); };
    return (c & 0xFF000000u) | ch(0) << 16 | ch(1) << 8 | ch(2);
}
}
namespace {
// v105: his left hand on the cane while he looks at it: it takes the cane by its foot, turns it round in the other one, and
// flicks the bell. The glove is the one he has on the rifle's handguard, with its own sleeve.
void CaneHand(const Anim& a, const M34& rig, const Look& look, std::vector<Part>& extra, std::vector<M34>& extraAt) {
    if (a.inspect <= .10f || a.inspect >= .90f || a.trick >= 0) return;
    const float i = a.inspect;
    const Model& from = Weapon(math::Gun::Rifle);
    if (from.armPart[1] < 0) return;
    using arm2::V3; using arm2::Dot; using arm2::Cross; using arm2::Unit;
    const auto at = [&rig](float x, float y, float z) { const float p[3] = { x, y, z }; float o[3]; Apply(rig, p, o); return V3{ o[0], o[1], o[2] }; };
    const V3 foot = at(0.f, 0.f, 0.f), up = Unit(at(0.f, .1f, 0.f) - foot);
    // Where its palm is: out of the picture, on the stem, at the bell, out of the picture.
    const V3 stem = at(0.f, -.092f, 0.f), bell = at(-.030f, .020f, -.010f) + V3{ -.050f, -.030f, -.020f }, gone = stem + V3{ -.20f, -.42f, -.10f };
    const float in = Sm(.10f, .26f, i), down = Sm(.60f, .69f, i), flick = std::exp(-(i - .725f) * (i - .725f) / .00018f), out = Sm(.75f, .89f, i);
    V3 p = gone + (stem - gone) * in;
    p = p + (bell - p) * down + V3{ .034f, .012f, .010f } * flick;
    p = p + (gone - p) * out + V3{ -.05f, 0.f, 0.f } * std::sin(kPi * in) * (in < 1.f ? 1.f : 0.f);
    // It holds the stem as one holds a staff: the thumb up along it, the palm to the right and away.
    const V3 z = Unit(up + V3{ -.35f, -.2f, .25f } * (1.f - in + down));
    V3 y = V3{ .80f, .05f, .55f };
    y = Unit(y - z * Dot(y, z));
    const V3 x = Cross(y, z);
    M34 hand;
    const V3 axis[3] = { x, y, z };
    for (int k = 0; k < 3; ++k) { hand.r[0][k] = axis[k].x; hand.r[1][k] = axis[k].y; hand.r[2][k] = axis[k].z; }
    hand.r[0][3] = p.x; hand.r[1][3] = p.y; hand.r[2][3] = p.z;
    const M34 m = Mul(hand, Mul(Scale(kSize, kSize, kSize), Move(-from.left[0], -from.left[1] - .026f, -from.left[2])));
    for (const Part& q : from.parts) if (q.arm && q.hand == 1) {
        extra.push_back(q); extraAt.push_back(m);
        for (Vtx& c : extra.back().v) c.c = GloveTint(c.c, q.mat, look.gloves);
    }
    float w[3], b[3];
    Apply(m, from.wrist[1], w);
    Turn(m, from.armBack[1], b);
    Part sleeve, cuff;
    sleeve.mat = paint::kCloth;
    cuff.mat = paint::kFur;
    arm2::Make(1, { w[0], w[1], w[2] }, { b[0], b[1], b[2] }, from.wristR[1] * kSize, sleeve, cuff, std::clamp(.65f * a.land * look.bobScale, 0.f, 1.f));
    if (from.plain) { look4::Dress(sleeve, art::kRedCloth); look4::Dress(cuff, art::kFur); }
    extra.push_back(std::move(sleeve)); extraAt.push_back(M34{});
    extra.push_back(std::move(cuff)); extraAt.push_back(M34{});
}
}
void Build(math::Gun g, const Anim& a, const Look& look, Drawn& out) {
    out.v.clear();
    out.ix.clear();
    out.batches.clear();
    const Model& mo = Weapon(g);
    const M34 rig = Rig(g, a, look);
    // v58: what a shot throws off: an empty case, sparks, smoke. All of it follows from the time since the shot alone.
    static std::vector<Part> extra;
    static std::vector<M34> extraAt;
    extra.clear();
    extraAt.clear();
    const float t = a.shot;
    if (g != math::Gun::Sack && t >= 0.f && t < 1.3f) {
        const bool hasPort = mo.port[0] != 0.f || mo.port[1] != 0.f || mo.port[2] != 0.f;
        const float since = g == math::Gun::Shotgun ? t - 0.36f : t;       // the shotgun's shell leaves as the pump comes back
        if (hasPort && since >= 0.f && since < 0.6f) {
            // Out to the right and up, turning over, and down under its own weight (in the weapon's own space).
            const float vx = 0.75f + 0.5f * Chance(a.shots, 3), vy = 0.85f + 0.4f * Chance(a.shots, 4), vz = -0.25f - 0.3f * Chance(a.shots, 5);
            const M34 at = Mul(rig, Mul(Move(mo.port[0] + vx * since, mo.port[1] + vy * since - 3.27f * since * since, mo.port[2] + vz * since),
                                        Mul(RotY(40.f + since * 700.f), RotX(since * 1500.f))));
            const bool shell = g == math::Gun::Shotgun;
            extra.emplace_back();
            extra.back().mat = paint::kMetal;
            Maker c{ extra.back(), M34{} };
            if (shell) { c.Bar(0.f, 0.f, -0.020f, -0.008f, 0.0090f, 0.0090f, kGold, 10); c.Bar(0.f, 0.f, -0.008f, 0.022f, 0.0086f, 0.0086f, kRed, 10); }
            else { c.Bar(0.f, 0.f, -0.010f, 0.008f, 0.0044f, 0.0044f, kGold, 8); c.Bar(0.f, 0.f, 0.008f, 0.012f, 0.0044f, 0.0034f, kGold, 8, false, true); }
            extraAt.push_back(at);
        }
        float mz[3];
        Apply(rig, mo.muzzle, mz);
        extra.emplace_back();
        Part& lightPart = extra.back();
        lightPart.glow = true;
        extraAt.push_back(M34{});
        const float n[3] = { 0.f, 0.f, -1.f };
        const auto tri = [&](const float* p0, const float* p1, const float* p2, uint32_t c0, uint32_t c1, uint32_t c2) {
            const uint16_t base = uint16_t(lightPart.v.size());
            Vtx v{};
            for (int k = 0; k < 3; ++k) v.n[k] = n[k];
            for (int k = 0; k < 3; ++k) v.p[k] = p0[k];
            v.c = c0; lightPart.v.push_back(v);
            for (int k = 0; k < 3; ++k) v.p[k] = p1[k];
            v.c = c1; lightPart.v.push_back(v);
            for (int k = 0; k < 3; ++k) v.p[k] = p2[k];
            v.c = c2; lightPart.v.push_back(v);
            lightPart.ix.push_back(base); lightPart.ix.push_back(uint16_t(base + 1)); lightPart.ix.push_back(uint16_t(base + 2));
        };
        const auto grey = [](float v, float r, float gr, float b) {
            const auto ch = [&](float k) { return uint32_t(std::clamp(v * k * 255.f, 0.f, 255.f)); };
            return 0xFF000000u | ch(r) << 16 | ch(gr) << 8 | ch(b);
        };
        const bool launcher=g==math::Gun::Star || g==math::Gun::Bauble;
        const float fire = look.worldFlash ? 0.f : look.flash;
        if(launcher && fire>0 && t<.21f)
            LaunchFlash(lightPart,Mul(rig,Move(mo.muzzle[0],mo.muzzle[1],mo.muzzle[2])),
                        g==math::Gun::Star,t,fire,a.shots);
        const bool cold = g == math::Gun::Icicle;
        // Sparks: short bright streaks thrown forward out of the mouth, falling as they go out.
        if (fire > 0.f && t < 0.22f && !launcher) {
            const int count = int(std::ceil((g == math::Gun::Shotgun ? 12 : 7)*look.flash));
            const float fade = 1.f - t / 0.22f;
            for (int i = 0; i < count; ++i) {
                const float ang = Chance(a.shots, 10 + i) * 2.f * kPi, wide = 0.25f + 0.75f * Chance(a.shots, 40 + i), fast = (0.9f + 1.6f * Chance(a.shots, 70 + i)) * mo.flash;
                const float d[3] = { std::cos(ang) * wide * 0.55f, std::sin(ang) * wide * 0.55f + 0.15f, 0.8f };
                float head[3], tail[3], sidev[3];
                const float tb = std::max(0.f, t - 0.035f);
                for (int k = 0; k < 3; ++k) { head[k] = mz[k] + d[k] * fast * t; tail[k] = mz[k] + d[k] * fast * tb; }
                head[1] -= 2.4f * t * t; tail[1] -= 2.4f * tb * tb;
                sidev[0] = -d[1]; sidev[1] = d[0]; sidev[2] = 0.f;
                const float sl = std::sqrt(sidev[0] * sidev[0] + sidev[1] * sidev[1]) + 1e-6f, w = 0.0022f;
                const float p1[3] = { tail[0] + sidev[0] / sl * w, tail[1] + sidev[1] / sl * w, tail[2] }, p2[3] = { tail[0] - sidev[0] / sl * w, tail[1] - sidev[1] / sl * w, tail[2] };
                const uint32_t hot = cold ? grey(fade, 0.75f, 0.92f, 1.f) : grey(fade, 1.f, 0.80f, 0.40f), dim = cold ? grey(fade * 0.3f, 0.5f, 0.8f, 1.f) : grey(fade * 0.3f, 1.f, 0.45f, 0.1f);
                tri(head, p1, p2, hot, dim, dim);
            }
        }
        // Smoke: a few soft puffs that leave the mouth, rise, spread and thin out.
        if (fire > 0.f && t > 0.03f) {
            const int puffs = int(std::ceil((g == math::Gun::Shotgun || g == math::Gun::Star || g == math::Gun::Bauble ? 5 : 3)*look.flash));
            for (int i = 0; i < puffs; ++i) {
                const float born = 0.03f + 0.05f * float(i), age = t - born, life = 0.85f + 0.12f * float(i);
                if (age <= 0.f || age >= life) continue;
                const float u = age / life, size = (0.018f + 0.075f * std::sqrt(u)) * (0.7f + 0.3f * mo.flash);
                const float strength = look.flash * (cold ? 0.20f : 0.15f) * (1.f - u) * (1.f - u) * std::min(1.f, age / 0.05f);
                const float cx = mz[0] + (Chance(a.shots, 100 + i) - 0.5f) * 0.05f * u + 0.02f * u, cy = mz[1] + 0.012f + (0.10f + 0.04f * float(i)) * u;
                const float cz = mz[2] + 0.02f + 0.10f * u * (1.f - 0.5f * u);
                const uint32_t mid = cold ? grey(strength, 0.8f, 0.92f, 1.f) : grey(strength, 1.f, 0.96f, 0.90f);
                const float turn0 = Chance(a.shots, 130 + i) * 6.f;
                const float c0[3] = { cx, cy, cz };
                for (int s = 0; s < 10; ++s) {   // a disc that is brightest in the middle and nothing at its edge, a little uneven
                    const float a0 = turn0 + float(s) * 0.6283f, a1 = a0 + 0.6283f;
                    const float r0 = size * (0.82f + 0.18f * std::sin(a0 * 3.f)), r1 = size * (0.82f + 0.18f * std::sin(a1 * 3.f));
                    const float e0[3] = { cx + std::cos(a0) * r0, cy + std::sin(a0) * r0, cz }, e1[3] = { cx + std::cos(a1) * r1, cy + std::sin(a1) * r1, cz };
                    tri(c0, e0, e1, mid, 0xFF000000u, 0xFF000000u);
                }
            }
        }
        if (mo.ink && !launcher && t>=0 && t<.23f && fire>0) {
            // Individual sparks, with the same size control as the main flash.
            constexpr int points[] = {4,5,4,6,4,6,5,8};
            constexpr uint32_t tint[] = {0,0xffffbd65,0xff80ffc4,0xffff7663,0xffff8035,0xff72dbff,0xffff86a5,0xffffde78};
            const float progress=t/.23f;
            const int count=std::max(3,int(std::ceil(points[int(g)]*look.flash)));
            for(int j=0;j<count;++j) {
                const float angle=j*2*kPi/count+progress*.7f;
                const float radius=(.017f+.089f*progress)*mo.flash;
                const float size=.012f*(1-progress)*look.flash;
                Maker fleck{lightPart,Move(mz[0]+radius*std::cos(angle),mz[1]+radius*std::sin(angle),mz[2]+.12f*progress)};
                fleck.Star(0,0,0,size,size*.34f,count,0xfffff4ce,tint[int(g)],angle);
            }
        }
        if (lightPart.ix.empty()) { extra.pop_back(); extraAt.pop_back(); }

    }
    // Keep the magazine sparkle only on reload.
    if (look.flash > 0.f) {
        const auto twinkle = [&](const float* at, float size, float turn, uint32_t ca, uint32_t cb) {
            extra.emplace_back();
            extra.back().glow = true;
            Maker st{ extra.back(), M34{} };
            st.Star(0.f, 0.f, 0.f, size, size * 0.20f, 4, ca, cb, turn);
            st.Star(0.f, 0.f, 0.001f, size * 0.50f, size * 0.15f, 4, 0xFFFFFFFF, ca, turn + 0.7854f);
            extraAt.push_back(Mul(rig, Move(at[0], at[1], at[2])));
        };
        const bool clip = mo.clip[0] != 0.f || mo.clip[1] != 0.f || mo.clip[2] != 0.f;
        const float home = moves::PlanOf(g).hold[0][1] - 0.01f;
        if (clip && !load1::On(g, mo, a.reload) && a.reload >= home && a.reload < home + 0.15f) {
            const float k = (a.reload - home) / 0.15f;
            const float at[3] = { mo.clip[0], mo.clip[1] - 0.012f, mo.clip[2] - 0.035f };   // before the grip's foot, not inside his hand
            twinkle(at, 0.046f * look.flash * std::sin(k * kPi), k * 1.6f, kFlashA, kFlashB);
        }
    }
    if (load1::On(g, mo, a.reload)) if (const float f = load1::Flares(a.reload); f > .02f) {   // v106: the fire in the hearth takes the shell (also without a muzzle flash)
        const load1::V3 in = load1::Mouth(mo);
        const float t = a.reload * 90.f;
        extra.emplace_back();
        extra.back().glow = true;
        Maker fire{ extra.back(), M34{} };
        for (int k = 0; k < 7; ++k) {                 // tongues of it, out of the mouth and up
            const float at = (float(k) - 3.f) * .0062f, tall = f * (.030f + .012f * std::sin(t + 2.1f * float(k)) - .0016f * float((k - 3) * (k - 3))), w = .0052f, lean = .004f * std::sin(t * .7f + float(k));
            const float n[3] = { -1.f, 0.f, 0.f }, x = in.x - .0035f - .0012f * float(k % 3), y = in.y - .008f;
            const auto up = [&](float z, float h, float d, uint32_t c) { const float p[3] = { x - .25f * h - d, y + h, in.z + at + z }; return fire.Add(p, n, c); };
            fire.Tri(up(w, 0.f, 0.f, 0xFFFF7A1E), up(lean, tall, 0.f, 0xFFB43208), up(-w, 0.f, 0.f, 0xFFFF7A1E));
            fire.Tri(up(w * .5f, 0.f, .001f, 0xFFFFE08A), up(lean * .6f, tall * .55f, .001f, 0xFFFF9A2C), up(-w * .5f, 0.f, .001f, 0xFFFFE08A));
        }
        extraAt.push_back(rig);
    }
    // v70: what he loads, in his left hand; and the pistol's old clip falling away.
    if (a.reload >= 0.f && a.reload < 1.f && g != math::Gun::Sack && !look.noArms) {
        // v79: only what has no clip of its own is shown as a thing in his hand (a load, a bauble, a star): a weapon's own
        // clip is the one he holds (PartMove). v104: it is where the hand is, and at its place when it is home.
        bool ownClip = g == math::Gun::Star && mo.plain;
        for (const Part& p : mo.parts) ownClip = ownClip || p.id == kClip;
        if (load1::On(g, mo, a.reload)) {
            const size_t before = extra.size();
            load1::Shells(mo, a.reload, extra);
            for (size_t k = before; k < extra.size(); ++k) extraAt.push_back(rig);
        } else if (const int held = moves::Held(g, a.reload); held >= 0 && !ownClip) {
            float in[3];
            moves::SeatAt(g, mo, in);
            const M34 at = Mul(rig, Mul(Carried(g, a, held), Mul(Move(in[0], in[1], in[2]), Mul(g == math::Gun::Shotgun && mo.plain ? RotY(62.f) : M34{}, Scale(1.3f, 1.3f, 1.3f)))));
            for (const Part& p : RoundModel(g).parts) { extra.push_back(p); extraAt.push_back(at); }
        }
    }
    // v104: the snow he wipes off the chimney's roof, and the frost off the ice rifle's end.
    if (((g == math::Gun::Shotgun && mo.plain) || g == math::Gun::Icicle) && a.inspect >= 0.f && a.inspect < 1.f) {
        static const int own = art::Find("psnow");
        const int snow = mo.plain && own >= 0 ? own : int(paint::kPlain);
        const moves::Touch touch = moves::TouchOf(g, mo);
        for (int i = 0; i < 14 && snow >= 0; ++i) {
            const float k = (float(i) + 0.5f) / 14.f, age = (a.inspect - touch.on - k * (touch.off - touch.on)) * InspectTime(g);
            if (age <= 0.f || age > 0.7f) continue;
            const float from[3] = { touch.a[0] + (touch.b[0] - touch.a[0]) * k + 0.030f, g == math::Gun::Shotgun ? 0.062f : 0.012f, touch.a[2] + (touch.b[2] - touch.a[2]) * k };
            float at[3];
            Apply(rig, from, at);
            const float size = (0.004f + 0.006f * Chance(7, i)) * kSize;
            extra.emplace_back();
            extra.back().mat = snow;
            Maker c{ extra.back(), M34{} };
            c.RBox(0.f, 0.f, 0.f, size, size * 0.8f, size, size * 0.3f, 0xFF8890A0);
            extraAt.push_back(Mul(Move(at[0] - (0.10f + 0.16f * Chance(8, i)) * age, at[1] + (0.05f + 0.20f * Chance(9, i)) * age - 1.6f * age * age, at[2] - 0.05f * age), RotX(float(i) * 50.f + 400.f * age)));
        }
    }
    // v104, v105: he slides on his back: his legs are in front of him, wherever he looks.
    if (a.slide > .01f && look.legs && !look.noArms) {
        // (Three times as large and three times as far off is the same picture, but behind the weapon and his arms.)
        const M34 level = Mul(Scale(3.f, 3.f, 3.f), Mul(RotX(-a.pitch), RotY(a.slideWay)));
        std::vector<Part> legs;
        leg1::Make(g_boot, Sm(0.f, 1.f, a.slide), a.time, legs);
        for (Part& p : legs) { extra.push_back(std::move(p)); extraAt.push_back(level); }
    }
    if (g == math::Gun::Sack && mo.ink && !look.noArms) CaneHand(a, rig, look, extra, extraAt);
    // v65: his arms, from the gloves on the weapon back over the elbows to his shoulders.
    // v106: which of his left hands is drawn: the one that belongs there, or a step of the one that loads or works the bolt.
    const bolt1::State bolt = g == math::Gun::Icicle ? bolt1::Now(a) : bolt1::State{};
    int glove2 = -1;
    if (load1::On(g, mo, a.reload) && load1::Closed(a.reload) > 0.f) glove2 = load1::Glove(a.reload);
    else if (bolt1::On(g, mo) && bolt.hand > 0.f) glove2 = bolt1::Glove(bolt);
    const bool leftAway = a.inspect > 0.11f && a.inspect < 0.91f && (g == math::Gun::Sack || LeftHand(g, a).r[1][3] < -0.29f);
    if (!look.noArms)
        for (int hand = 0; hand < 2; ++hand) {
            if (mo.armPart[hand] < 0 || (hand == 1 && leftAway)) continue;
            M34 m = Slimmed(g, mo.armPart[hand], PartMove(g, mo.armPart[hand], a));
            if (hand == 1) m = Mul(LeftHand(g, a), m);
            m = Mul(rig, m);
            float w[3], b[3];
            Apply(m, mo.wrist[hand], w);
            Turn(m, mo.armBack[hand], b);
            Part sleeve, cuff;
            sleeve.mat = paint::kCloth;
            cuff.mat = paint::kFur;
            arm2::Make(hand, { w[0], w[1], w[2] }, { b[0], b[1], b[2] }, mo.wristR[hand] * kSize, sleeve, cuff,
                       std::clamp(.65f*a.land*look.bobScale + .48f*std::exp(-16.f*std::max(0.f,a.shot)),0.f,1.f));
            if (mo.plain) { look4::Dress(sleeve, art::kRedCloth); look4::Dress(cuff, art::kFur); }
            extra.push_back(std::move(sleeve)); extraAt.push_back(M34{});
            extra.push_back(std::move(cuff)); extraAt.push_back(M34{});
        }
    // Lit parts surface by surface, then what glows.
    for (int run = 0; run <= int(paint::kMats); ++run) {
        const bool glow = run == int(paint::kMats);
        if (glow) out.glowFrom = out.ix.size();
        const size_t first = out.ix.size();
        for (size_t e = 0; e < extra.size(); ++e) {
            const Part& p = extra[e];
            if (p.glow != glow || (!glow && p.mat != run)) continue;
            const uint16_t base = uint16_t(out.v.size());
            for (const Vtx& v : p.v) {
                Vtx o = v;
                Apply(extraAt[e], v.p, o.p);
                Turn(extraAt[e], v.n, o.n);
                out.v.push_back(o);
            }
            for (uint16_t i : p.ix) out.ix.push_back(uint16_t(base + i));
        }
        for (const Part& p : mo.parts) {
            if (p.glow != glow || (!glow && p.mat != run)) continue;
            if (p.id == kFlash && (math::Def(g).flies || !FlashOn(g, a) || look.flash <= 0.f || look.worldFlash)) continue;
            if (p.hand == 1 && leftAway) continue;   // v64: his left hand is away
            if (p.arm && look.noArms == 1) continue;
            if (p.arm && p.hand == 1 && mo.hasGloves && (p.id >= kFeed ? p.id != glove2 : glove2 >= kFeed)) continue;   // v106: another hand while it loads or works the bolt
            M34 m = Slimmed(g, p.id, PartMove(g, p.id, a));
            if (p.hand == 1) m = Mul(LeftHand(g, a), m);   // v64
            if (p.id == kFlash) {
                // A bright short core with a tapered tail. Avoid the old hard cut.
                const float flash = look.flash * (1.f-Sm(.015f,.045f,a.shot));
                m = Mul(m, Scale(flash,flash,flash));
            }
            m = Mul(rig, m);
            const uint16_t base = uint16_t(out.v.size());
            const bool ink = mo.ink && !mo.plain && !look.noInk && !glow && !p.arm && p.hand == 0;   // v81: the weapon itself, not his arms
            const bool glove = p.arm && (p.mat == paint::kGlove || (mo.plain && p.mat == art::kFelt));
            for (const Vtx& v : p.v) {
                Vtx o = v;
                Apply(m, v.p, o.p);
                Turn(m, v.n, o.n);
                if (glove) o.c = GloveTint(o.c, p.mat, look.gloves);
                if (ink) {
                    // The eye is at the start of this space: where the surface turns edge-on to it, the colour goes
                    // to a dark line.
                    const float pl = std::sqrt(o.p[0] * o.p[0] + o.p[1] * o.p[1] + o.p[2] * o.p[2]), nl = std::sqrt(o.n[0] * o.n[0] + o.n[1] * o.n[1] + o.n[2] * o.n[2]);
                    const float face = std::fabs(o.p[0] * o.n[0] + o.p[1] * o.n[1] + o.p[2] * o.n[2]) / std::max(1e-6f, pl * nl);
                    const float k = 1.f - 0.44f * (1.f - Sm(0.02f, 0.32f, face));
                    const auto ch = [&](int sh) { return uint32_t(float((o.c >> sh) & 255) * k) << sh; };
                    o.c = (o.c & 0xFF000000u) | ch(16) | ch(8) | ch(0);
                }
                out.v.push_back(o);
            }
            for (uint16_t i : p.ix) out.ix.push_back(uint16_t(base + i));
        }
        if (out.ix.size() > first) out.batches.push_back({ glow ? int(paint::kPlain) : run, glow, first, out.ix.size() - first });
    }
    if (look.left && !look.centre) {   // v65: in his left hand: the same picture seen in a mirror
        for (Vtx& v : out.v) { v.p[0] = -v.p[0]; v.n[0] = -v.n[0]; }
        for (size_t i = 0; i + 2 < out.ix.size(); i += 3) std::swap(out.ix[i + 1], out.ix[i + 2]);
    }
}

// ---- v62: things lying in the world ----
namespace {
// Collected until Finish: corners with their surface (kMats: glows).
struct LooseTri { int mat; uint16_t ix[3]; };
std::vector<LooseTri> g_loose;
void AddPart(const Part& p, const M34& m, Drawn& out, int matOverride = -1) {
    if (out.v.size() + p.v.size() > 60000) return;
    const uint16_t base = uint16_t(out.v.size());
    for (const Vtx& v : p.v) {
        Vtx o = v;
        Apply(m, v.p, o.p);
        Turn(m, v.n, o.n);
        out.v.push_back(o);
    }
    const int mat = p.glow ? int(paint::kMats) : matOverride >= 0 ? matOverride : p.mat;
    for (size_t i = 0; i + 2 < p.ix.size(); i += 3) g_loose.push_back({ mat, { uint16_t(base + p.ix[i]), uint16_t(base + p.ix[i + 1]), uint16_t(base + p.ix[i + 2]) } });
}
Model g_boxes[int(math::Ammo::Count)];
bool g_boxBuilt[int(math::Ammo::Count)] = {};
const Model& BoxModel(math::Ammo kind) {
    const int i = std::clamp(int(kind), 1, int(math::Ammo::Count) - 1);
    if (!g_boxBuilt[i]) {
        g_boxBuilt[i] = true;
        // A small worn crate with iron corners and a band in the colour of what it holds, and a sign of it on top.
        static constexpr uint32_t band[int(math::Ammo::Count)] = { 0, 0xFFA8842F, 0xFF8A211B, 0xFF7FB6D0, 0xFF27502F, 0xFFD9B23C };
        Model mo;
        mo.parts.reserve(8);
        const Kit k{ mo };
        Maker wood = k(paint::kWood), met = k(paint::kMetal), lac = k(paint::kLacquer);
        wood.RBox(0.f, 0.f, 0.f, 0.070f, 0.045f, 0.050f, 0.006f, kDarkWood);
        lac.RBox(0.f, 0.f, 0.f, 0.072f, 0.016f, 0.052f, 0.003f, band[i], 0.03f);
        for (float sx : { -1.f, 1.f }) for (float sz : { -1.f, 1.f }) met.RBox(sx * 0.064f, 0.f, sz * 0.044f, 0.008f, 0.047f, 0.008f, 0.002f, kGunDark, 0.03f);
        switch (math::Ammo(i)) {
        case math::Ammo::Pellets: for (int n = 0; n < 4; ++n) met.Bar(-0.036f + 0.024f * float(n), 0.050f, -0.020f, 0.020f, 0.0050f, 0.0050f, kGold, 8); break;
        case math::Ammo::Shells: for (int n = 0; n < 3; ++n) lac.Bar(-0.030f + 0.030f * float(n), 0.052f, -0.024f, 0.024f, 0.0080f, 0.0080f, kRed, 10); break;
        case math::Ammo::Icicles: { Maker ice = k(paint::kIce); for (int n = 0; n < 3; ++n) ice.Bar(-0.030f + 0.030f * float(n), 0.050f, -0.040f, 0.044f, 0.0070f, 0.0008f, 0xFF9CC4D6, 8); break; }
        case math::Ammo::Baubles: lac.Ball(-0.024f, 0.062f, 0.f, 0.020f, 0.020f, 0.020f, kRed, 12, 8); lac.Ball(0.026f, 0.060f, 0.004f, 0.018f, 0.018f, 0.018f, kGreen, 12, 8); break;
        default: lac.Star(0.f, 0.050f, 0.f, 0.040f, 0.017f, 5, 0xFFE8C860, kGold); break;
        }
        Shade(mo);
        g_boxes[i] = std::move(mo);
    }
    return g_boxes[i];
}
}
void BuildLoose(math::Gun g, const M34& at, Drawn& out, bool held) {
    const Model& mo = Weapon(g);
    const Anim rest;
    // Around its own middle (between the grip and the mouth), so it turns in place.
    // Held by a Santa two metres tall (v125): so large that it is seen in his mittens, the short ones most of all (0.5 to 1.4 m).
    const float k = mo.muzzle[2] < 0.15f ? 2.f : std::clamp(0.32f / mo.muzzle[2] + 1.3f, 1.7f, 2.7f);
    const M34 m = held ? Mul(at, Scale(k, k, k)) : Mul(at, Move(-mo.muzzle[0] * 0.5f, -0.03f, -mo.muzzle[2] * 0.45f));
    for (const Part& p : mo.parts) {
        if (p.arm || p.glow || p.id == kFlash) continue;   // not his arms, and no flash
        AddPart(p, Mul(m, Slimmed(g, p.id, PartMove(g, p.id, rest))), out);
    }
}
namespace {
Model g_fx[kFxKinds + 1];
bool g_fxBuilt[kFxKinds + 1] = {};
const Model& FxModel(int kind) {
    const int i = std::clamp(kind, 1, kFxKinds);
    if (!g_fxBuilt[i]) {
        g_fxBuilt[i] = true;
        Model mo;
        mo.parts.reserve(8);
        const Kit k{ mo };
        Maker snow = k(paint::kFur), lac = k(paint::kLacquer), ice = k(paint::kIce), met = k(paint::kMetal);
        Maker glow{ On(mo, kFixed, paint::kPlain, true), M34{} };
        switch (i) {
        case 1:
            for (int j=0; j<6; ++j) {
                const float a = float(j)*1.0472f;
                snow.Ball(.76f*std::cos(a),.76f*std::sin(a),.25f*std::sin(a*3.5f),.31f,.32f,.33f,0xffe3efff,8,5);
            }
            snow.Ball(0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0xFFF4F8FF, 14, 10); ice.Ball(0.3f, 0.35f, -0.5f, 0.55f, 0.5f, 0.55f, 0xFFBFE0F6, 10, 8); break;
        // v83: what was red is gold round the edge: it can be parried, by a key just before it.
        case 2: lac.Ball(0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0xFFE2401C, 12, 8); met.Bar(0.f, 0.f, -0.22f, 0.22f, 1.04f, 1.04f, 0xFFF2C84A, 12);  break;
        case 3: lac.Ball(0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0xFFA8201A, 16, 12); met.Bar(0.f, 0.f, -0.20f, 0.20f, 1.03f, 1.03f, 0xFFF2C84A, 18);  break;
        case 4:
            snow.Ball(0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0xFFF0F5FC, 18, 14);
            for (int n = 0; n < 7; ++n) {
                const float a = float(n) * 2.4f, b = -0.9f + 0.3f * float(n);
                snow.Ball(std::cos(a) * std::cos(b) * 0.88f, std::sin(b) * 0.88f, std::sin(a) * std::cos(b) * 0.88f, 0.26f, 0.22f, 0.26f, 0xFFCFDDEC, 8, 6);
            }
            break;
        case 5:
            for(int n=0;n<4;++n) {
                const float a=n*2.0944f, r=n ? .14f : 0.f;
                const float x=r*std::cos(a), y=r*std::sin(a), base=n ? .12f : .215f;
                ice.Bar(x,y,n ? -.38f : -.94f,.61f,.002f,base,0xff73bbec,6);
                snow.Bar(x,y,.61f,.88f,base,base*.72f,0xffdcf6ff,6);
                ice.Bar(x-base*.6f,y,-.12f,.64f,.003f,.032f,0xffefffff,5);
            }
            break;
        case 6:
            for(int n=0;n<9;++n) {
                const float a=n*2.4f,r=.23f*std::sqrt(float(n)),x=r*std::cos(a),y=r*std::sin(a);
                const float h=.36f+.26f*(.5f+.5f*std::cos(n*1.7f));
                Maker thorn{lac.part,Mul(Move(x,y,0),Mul(RotZ(a/kRad),RotY(11.f+float(n%4)*4)))};
                snow.Ball(x,y,.028f,.14f,.12f,.055f,0xff8da0b4,8,4);
                thorn.Bar(0,0,0,h*.48f,.105f,.071f,0xff42243a,7);
                thorn.Bar(0,0,h*.48f,h*.65f,.071f,.053f,0xffbe4930,7);
                Maker tip{lac.part,Mul(Mul(Move(x,y,0),Mul(RotZ(a/kRad),RotY(11.f+float(n%4)*4))),Mul(Move(0,0,h*.65f),RotY(13)))};
                tip.Bar(0,0,0,h*.35f,.054f,.002f,0xfff4bd74,7);
            }
            break;
        case 7: {
            // Staggered curved flame tips with amber cores.
            for (int n=-1; n<=1; ++n) {
                const float x=.245f*n, height=n==0 ? 1.24f : .78f;
                constexpr uint32_t palette[]={0xffd74422,0xffee4e13,0xffff7623,0xffffa031,0xffffc444,0xffffe677,0xfffff3b6};
                for(int l=0;l<=6;++l) {
                    const float u=l/6.f, width=.225f*(1-u*u)*(.8f+.2f*std::sin(u*6.f));
                    for(int j=0;j<=10;++j) {
                        const float a=j*kPi/5, c=std::cos(a), b=std::sin(a);
                        const float point[]={x+.18f*u*std::sin(5*u+n)+width*c,.07f*n+width*b,u*height};
                        const float normal[]={c,b,.35f*u};
                        const uint16_t v=lac.Add(point,normal,palette[l]);
                        if(l && j) lac.part.ix.insert(lac.part.ix.end(),
                          {uint16_t(v-12),uint16_t(v-11),v,uint16_t(v-12),v,uint16_t(v-1)});
                    }
                }
                glow.Ball(x,-.13f,.29f,.16f,.15f,.32f,0xff613112,8,5);
            }
            break;
        }
        // v77: a piece of the wave that runs out from a slam: a ridge of snow along z; pieces stand side by side round
        // the ring. v79: a low drift, knee high (it was chest high seen from near, with a red bar on it): soft lumps,
        // two holly berries and a leaf, and the game's own kind of star sparkles dancing over it (BuildFx adds them,
        // kind 19). (A wave is up to forty of these: few faces each.)
        case 8:
            // Overlapping strips give the rolling front one soft, curling lip.
            for(int j=0;j<=10;++j) {
                const float z=-1.06f+.212f*j, wave=std::sin(z*3.1f);
                for(int l=0;l<=8;++l) {
                    const float angle=kPi*l/8.f;
                    const float h=std::sin(angle);
                    const float pos[]={-.77f*std::cos(angle)+.15f*h*h-.10f*z*z,
                                       (.40f+.05f*wave)*h-.018f,z};
                    const float normal[]={-std::cos(angle),h,-.08f*wave};
                    const uint16_t v=snow.Add(pos,normal,l<2 || l>6 ? 0xffa4d4ec : l==5 ? 0xffe1f5ff : 0xfff4faff);
                    if(j && l) snow.part.ix.insert(snow.part.ix.end(),
                      {uint16_t(v-10),uint16_t(v-1),v,uint16_t(v-10),v,uint16_t(v-9)});
                }
            }
            for(int j=0;j<4;++j) {
                const float z=-.83f+.49f*j;
                snow.Ball(.22f,.29f+.055f*std::sin(3*z),z,.13f,.09f,.26f,0xfff3fbff,8,4);
            }
            break;
        // v79: a star sparkle, as round the game's lanterns: four points, white in the middle and gold at the tips,
        // seen from every side, with a light of its own.
        case 20:
            snow.Ball(0,0,0,.85f,.74f,.82f,0xffc0defa,7,5);
            snow.Ball(.33f,.35f,.18f,.56f,.51f,.5f,0xfff6fcff,6,4);
            snow.Ball(-.47f,.18f,-.25f,.47f,.37f,.45f,0xffe4f8ff,6,4);
            break;
        case 21:{
            static constexpr Maker::Turned crystal[]={
                {-1.1f,.01f,0xff367bcc,0},{-.44f,.39f,0xff62bcf3,0},
                {.48f,.32f,0xffb4f6ff,0},{1.25f,.01f,0xffffffff,0}};
            Maker shard{ice.part,RotX(90)};
            shard.Lathe(0,0,crystal,4,6);
            break;
        }
        case 22:
            for(int j=0;j<5;++j) {
                const float k=float(j)*.25f;
                lac.Ball(k*k*.34f,k*1.5f-.65f,0,.32f-.17f*k,.39f,.085f,j%2 ? 0xff414871 : 0xff626e9f,6,4);
            }
            snow.Ball(.055f,-.18f,-.084f,.035f,.83f,.024f,0xffcddaf1,6,4);
            break;
        case 19:
            for (int n = 0; n < 4; ++n) {
                Maker face{ met.part, RotY(90.f * float(n)) }, light{ glow.part, RotY(90.f * float(n)) };
                face.Star(0.f, 0.f, 0.f, 1.f, 0.2f, 4, 0xFFFFFFFF, 0xFFF2D060);
                light.Star(0.f, 0.f, 0.f, 1.5f, 0.45f, 4, 0xFF7A6420, 0xFF2A2008, 0.7854f);
            }
            break;
        case 9: lac.Bar(0.f, 0.f, 0.f, 0.9f, 0.30f, 0.01f, 0xFFD42A18, 8); glow.Bar(0.f, 0.f, 0.f, 1.2f, 0.5f, 0.02f, 0xFF8A1C0C, 8); break;
        // v77: a warp. 12: the column of snow that turns where it leaves and rises where it arrives.
        // v78, 11: a frost star on the ground where it will come out (it grows), six arms with side twigs, a crystal
        // standing at each tip. Pale blue with a light of its own: nothing else in a fight is.
        case 11:
            for (int n = 0; n < 6; ++n) {
                const M34 spoke = RotZ(60.f * float(n));
                Maker arm{ ice.part, Mul(spoke, RotY(90.f)) };
                arm.Bar(0.f, 0.f, 0.f, 1.f, 0.055f, 0.02f, 0xFF9FE0F8, 6);
                for (int side = -1; side <= 1; side += 2)
                    for (int at = 0; at < 2; ++at) {
                        Maker twig{ ice.part, Mul(spoke, Mul(Move(0.38f + 0.28f * float(at), 0.f, 0.f), Mul(RotZ(55.f * float(side)), RotY(90.f)))) };
                        twig.Bar(0.f, 0.f, 0.f, 0.26f - 0.08f * float(at), 0.035f, 0.01f, 0xFFC4ECFC, 5);
                    }
                Maker tip{ ice.part, Mul(spoke, Move(1.f, 0.f, 0.f)) };
                tip.Bar(0.f, 0.f, -0.02f, 0.10f, 0.07f, 0.06f, 0xFFD8F4FF, 6); tip.Bar(0.f, 0.f, 0.10f, 0.30f, 0.06f, 0.f, 0xFFEAFAFF, 6);
            }
            ice.Ball(0.f, 0.f, 0.f, 0.13f, 0.13f, 0.06f, 0xFFD8F4FF, 8, 4);

            break;
        case 12:
            for(int j=0;j<2;++j) for(int n=0;n<30;++n) {
                const float u=float(n)/30, a=u*10.f+j*kPi, radius=.53f-.27f*u;
                const float x=std::cos(a)*radius,y=std::sin(a)*radius;
                const float size=.018f+.048f*std::sin(u*kPi);
                Maker crystal{ice.part,Mul(Move(x,y,u*2.1f),Mul(RotZ(a/kRad),RotX(90)))};
                crystal.Star(0,0,0,size*1.5f,size*.45f,6,0xffffffff,0xff79d6ed);
                if(n%3==0) snow.Ball(x,y,u*2.1f,size*.6f,size*.6f,size*.6f,0xffeeffff,6,4);
            }
            break;
        // v77: what stands over a creature about to act; the shape tells them apart as well as the colour.
        // v78, 13: a snowflake of blue ice, upright: it can be answered with the parry. 14: a red bauble with a gold
        // cap, swinging: get away from it.
        case 13:
            for(int n=0;n<6;++n) {
                float a=n*kPi/3;
                met.Ball(.95f*std::cos(a),0,.95f*std::sin(a),.078f,.078f,.078f,0xffb7f8ff,8,4);
            }
            for (int n = 0; n < 3; ++n) {
                const M34 spoke = RotY(60.f * float(n));
                Maker arm{ ice.part, spoke };
                arm.Bar(0.f, 0.f, -1.f, 0.f, 0.04f, 0.13f, 0xFF4CA8FF, 6); arm.Bar(0.f, 0.f, 0.f, 1.f, 0.13f, 0.04f, 0xFF4CA8FF, 6);
                for (int end = -1; end <= 1; end += 2)
                    for (int side = -1; side <= 1; side += 2) {
                        Maker twig{ ice.part, Mul(spoke, Mul(Move(0.f, 0.f, 0.55f * float(end)), RotY(float(end > 0 ? 0 : 180) + 50.f * float(side)))) };
                        twig.Bar(0.f, 0.f, 0.f, 0.36f, 0.085f, 0.025f, 0xFF8CCBFF, 5);
                    }
            }
            ice.Ball(0.f, 0.f, 0.f, 0.24f, 0.24f, 0.24f, 0xFFCFE8FF, 8, 6);

            break;
        case 14:
            // v83: gold (it was red: "get away"): a parry just before it answers this too. A red band keeps it apart
            // from the blue snowflake at a glance.
            for(float side : {-1.f,1.f}) {
                lac.Ball(side*.21f,0,.79f,.24f,.088f,.125f,0xffc5333b,12,6);
                met.Ring(0,0,side*.135f,.61f,.022f,0xffffe8a1,24,5);
            }
            met.Ball(0,0,.81f,.105f,.105f,.105f,0xffffe5a4);
            for(int j=0;j<10;++j) {
                float a=j*.6283185f;
                lac.Ball(.635f*std::cos(a),.635f*std::sin(a),0,.048f,.048f,.048f,0xffffedb4,6,4);
            }
            met.Ball(0.f, 0.f, 0.f, 0.62f, 0.62f, 0.62f, 0xFFF2C84A, 16, 12);
            met.Ball(-0.2f, -0.42f, 0.26f, 0.16f, 0.1f, 0.2f, 0xFFFFF4C8, 8, 6);     // the shine on it
            met.Bar(0.f, 0.f, 0.56f, 0.76f, 0.2f, 0.17f, kGold, 10);
            lac.Bar(0.f, 0.f, -0.1f, 0.1f, 0.635f, 0.635f, 0xFFD42A18, 18, false, false);  // a red band round its middle

            break;
        // Small irregular embers tucked naturally inside the feathered scorch ring.
        case 18:
            for (int n = 0; n < 10; ++n) {
                const float j = std::sin(float(n) * 3.7f);
                const float a = float(n) * 0.6283185f + 0.16f * j;
                const float r = 0.78f + 0.08f * std::cos(float(n) * 2.3f);
                const float sx = 0.048f + 0.018f * (0.5f + 0.5f * std::sin(float(n) * 1.9f));
                const float sy = sx * (0.68f + 0.25f * (0.5f + 0.5f * j));
                const float px = std::cos(a) * r, py = std::sin(a) * r;
                lac.Ball(px, py, 0.022f, sx, sy, sx * 0.42f, 0xFF332322, 6, 4);
                glow.Ball(px, py, 0.042f, sx * 0.55f, sy * 0.55f, sx * 0.30f, n % 2 ? 0xFFB85418 : 0xFF9E3012, 6, 4);
            }
            break;
        // v78: the glint of a weak spot, seen through the scope: a four-pointed gold star with a light of its own.
        case 17:
            for (int ax = 0; ax < 3; ++ax) {   // a long point up and down, shorter ones to the sides
                Maker arm{ met.part, ax == 0 ? M34{} : ax == 1 ? RotY(90.f) : RotX(90.f) };
                const float l = ax == 0 ? 1.f : 0.6f;
                arm.Bar(0.f, 0.f, -l, 0.f, 0.02f, 0.2f, kGold, 4); arm.Bar(0.f, 0.f, 0.f, l, 0.2f, 0.02f, kGold, 4);
            }

            break;
        default: lac.Ball(0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 0xFFE8C860, 12, 8);  break;
        }
        Shade(mo);
        g_fx[i] = std::move(mo);
    }
    return g_fx[i];
}
}
void BuildPart(const Part& p, const M34& at, Drawn& out) { AddPart(p, at, out); }
void BuildPiece(int piece, const M34& at, float r, float g, float b, Drawn& out) {
    constexpr int kFirst = 21;
    static Model made[art::kModels - kFirst];
    static int state[art::kModels - kFirst] = {};
    const int i = piece - kFirst;
    if (i < 0 || i >= art::kModels - kFirst) return;
    if (!state[i]) state[i] = look4::Read(piece, made[i]) ? 1 : -1;
    if (state[i] < 0) return;
    const size_t first = out.v.size();
    for (const Part& p : made[i].parts) AddPart(p, at, out);
    if (r == 1.f && g == 1.f && b == 1.f) return;
    for (size_t n = first; n < out.v.size(); ++n) {
        const uint32_t c = out.v[n].c;
        const auto k = [c](int shift, float by) { return uint32_t(std::clamp(float(c >> shift & 255) * by, 0.f, 255.f)) << shift; };
        out.v[n].c = (c & 0xFF000000u) | k(16, r) | k(8, g) | k(0, b);
    }
}
void BuildFx(int kind, const M34& at, float t, Drawn& out, float turn, const float* ground) {
    // Adventure sack swings. The transform carries the contact height and reach,
    // turn is Santa's facing, and t is the fraction of the active hit window.
    if (kind >= 24 && kind <= 27) {
        const bool spin=kind>=26, finish=kind==27;
        const float phase=std::clamp(t,0.f,1.f);
        const float span=spin ? 2*kPi : 2*kPi/3;
        const float direction=kind==25 ? -1.f : 1.f;
        const M34 frame=Mul(at,RotY(turn));
        const auto point=[&](float u,float radius) {
            const float a=(u-.5f)*span*direction;
            return std::array<float,3>{radius*std::sin(a),.095f*std::sin(a*1.5f),radius*std::cos(a)};
        };
        Part trail,light;
        light.glow=true;
        const float length=std::min(phase,spin?.39f:.7f);
        const float fade=std::min(1.f,(1.f-phase)*6.f);
        if(length<=0 || fade<=0) return;
        for(int j=0;j<=28;++j) {
            const float w=float(j)/28.f;
            const float u=phase-length*(1.f-w);
            const float width=std::sin(w*kPi)*fade*(finish?.065f:.045f);
            for(Part* piece:{&trail,&light}) {
                for(int k=-1;k<=1;++k) {
                    const auto p=point(u,.96f+float(k)*width*(piece->glow?2.2f:1.f));
                    const uint32_t color=piece->glow ? (k ? 0xff000000u : finish ? 0xffb46717u : 0xff24658du)
                        : k<0 ? (finish ? 0xffae4328u : 0xff267cb5u)
                        : k>0 ? (finish ? 0xffffbb43u : 0xff84e3ffu) : 0xfffff8e1u;
                    const auto v=uint16_t(piece->v.size());
                    piece->v.push_back({{p[0],p[1],p[2]},{0,1,0},color,0,0});
                    if(j && k>-1) piece->ix.insert(piece->ix.end(),
                        {uint16_t(v-4),uint16_t(v-1),v,uint16_t(v-4),v,uint16_t(v-3)});
                }
            }
        }
        AddPart(trail,frame,out);
        AddPart(light,frame,out);
        for(int i=0;i<5;++i) {
            const float w=float(i+1)*.2f;
            const auto p=point(phase-length*(1.f-w),.95f+.08f*std::sin(7.f*i+phase*4.f));
            const float r=(.013f+.034f*w)*fade;
            BuildFx(finish || i==4 ? 19 : 21,Mul(frame,Mul(Move(p[0],p[1]+.06f*(1.f-w),p[2]),Scale(r,r,r))),phase,out,i*71.f);
        }
        return;
    }
    if (kind==11 || kind==15 || kind==16 || kind==18 || kind==23) {
        Part mark;
        mark.mat=kind==11 ? paint::kPortal : kind==15 ? paint::kShadow : kind==18 ? paint::kScorch :
                 kind==23 ? paint::kThorns : paint::kFrostMark;
        const float pulse=kind==16 ? .82f+.18f*std::cos(18.f*turn) : kind==11 ? .85f+.15f*std::sin(7*t) : 1.f;
        const uint32_t colour=(uint32_t(pulse*255)<<24)|0xffffff;
        mark.v.push_back({{0,0,0},{0,1,0},colour,.5f,.5f});
        for(int j=0;j<24;++j) {
            const float a=2*kPi*float(j)/24, x=std::cos(a), z=std::sin(a);
            mark.v.push_back({{x,ground ? ground[j] : 0.f,z},{0,1,0},colour,.5f+.5f*x,.5f+.5f*z});
            const int next=(j+1)%24;
            if(!ground || (ground[j]<90 && ground[next]<90))
                mark.ix.insert(mark.ix.end(),{0,uint16_t(next+1),uint16_t(j+1)});
        }
        AddPart(mark,at,out);
        if(kind!=18 && kind!=11) return;
        // A full ring of modelled coals would hang past a clipped marking.
        if(kind==18 && ground && std::any_of(ground,ground+24,[](float h){return h>=90.f;})) return;
    }
    M34 m = at;
    switch (kind) {
    case 20: case 21: case 22: m = Mul(at,Mul(RotZ(turn+t*310.f),RotY(t*190.f))); break;
    case 4: m = Mul(at, RotX(t * 230.f)); break;                                             // it rolls
    case 5: m = Mul(at, RotX(90.f)); break;                                                  // its point down
    case 6: m=Mul(at,Mul(RotX(90),Scale(1,1,.85f+.15f*Sm(0,.12f,t)))); break;
    case 9: m = Mul(at, RotX(90.f)); break;                                          // standing in the snow
    case 7: m = Mul(at, Mul(RotX(90.f), Scale(1.f + 0.12f * std::sin(t * 23.f), 1.f + 0.12f * std::cos(t * 19.f), 0.82f + 0.22f * std::sin(t * 17.f)))); break;   // it flickers
    case 1: m = Mul(at, RotY(t * 90.f)); break;
    case 8: m = Mul(at, Mul(RotY(turn),Scale(1,1+.16f*std::sin(8*t+turn*.15f),1))); break;                                                  // v77: along the ring
    case 11: m = Mul(at, Mul(RotY(6.f*std::sin(t*3.f)), RotX(90.f))); break;                            // lying, turning slowly
    case 12: m = Mul(at, Mul(RotY(t * 205.f), RotX(90.f))); break;                           // standing, whirling
    case 13: m=Mul(at,Mul(RotZ(13.f*std::sin(t*3.f)),RotX(90.f))); break;                           // upright, turning
    case 14: m = Mul(at, Mul(Move(0.f, 0.76f, 0.f), Mul(RotZ(11.f * std::sin(t * 5.f) + 3.f * std::sin(t * 10.f)), Mul(Move(0.f, -0.76f, 0.f), RotX(90.f))))); break;   // it swings from its cap
    case 15: case 18: m = Mul(at, RotX(90.f)); break;

    case 17: m = Mul(at, Mul(RotY(t * 160.f), Mul(RotX(90.f), Scale(1.f, 1.f, 1.f + 0.25f * std::sin(t * 9.f))))); break;   // it turns and twinkles
    default: break;
    }
    for (const Part& p : FxModel(kind).parts) AddPart(p, m, out, (kind == 8 || kind == 20) ? int(paint::kMats) + 1 : -1);
    // Screen-facing soft glow, depth-tested at the effect centre.
    if (kind==2 || kind==3 || kind==7 || kind==13 || kind==14 || kind==17 || kind==10) {
        const float centre[] = {at.r[0][3],at.r[1][3],at.r[2][3]};
        const float scale = std::sqrt(at.r[0][0]*at.r[0][0]+at.r[1][0]*at.r[1][0]+at.r[2][0]*at.r[2][0]);
        BuildGlow(centre,scale*(1.78f+.12f*std::sin(t*7.f)),kind==13 ? 0xff225799 : kind==7 ? 0xff842907 : 0xff754315,out);
    }
    if (kind==12 || kind==11) {
        const float radius=std::hypot(at.r[0][0],at.r[0][2]);
        for(int j=0;j<6;++j) {
            const float phase=std::fmod(t*1.15f+j*.16667f,1.f),a=phase*5.8f+j*2.4f;
            float centre[3];
            const float src[]={.61f*std::cos(a),kind==12 ? phase*2.1f : .06f,.61f*std::sin(a)};
            Apply(at,src,centre);
            BuildGlow(centre,radius*(.10f+.12f*std::sin(phase*kPi)),0xff134064,out);
        }
    }
    if (kind==7 || kind==12) {
        for (int j=0;j<5;++j) {
            const float phase = std::fmod(t*(kind==7 ? 1.35f : .72f)+float(j)*.2f,1.f);
            const float a = phase*6.283f+float(j)*2.4f;
            const float r = kind==7 ? .31f : .52f*(1-.55f*phase);
            const float size = (kind==7 ? .065f : .095f)*std::sin(phase*kPi);
            if(size<.006f) continue;
            const M34 mote=Mul(at,Mul(Move(r*std::cos(a),phase*2.25f,r*std::sin(a)),Scale(size,size,size)));
            for(const Part& p:FxModel(kind==7 ? 19 : 21).parts) AddPart(p,mote,out);
        }
    }
    if (kind == 8)   // v79: three sparkles over a piece of the wave, each coming and going in its own time
        for (int k = 0; k < 3; ++k) {
            const float s = 0.24f * std::max(0.f, std::sin(t * 5.f + 2.1f * float(k) + turn * 0.07f));
            if (s < 0.03f) continue;
            const M34 at2 = Mul(m, Mul(Move(0.06f * float(k - 1), 0.46f + 0.10f * float((k * 2) % 3), -0.62f + 0.62f * float(k)), Mul(RotY(t * 120.f), Scale(s, s, s))));
            for (const Part& p : FxModel(19).parts) AddPart(p, at2, out);
        }
}
// Work in metres relative to the simulated shot. The world renderer supplies
// camera orientation, perspective and depth, just as it does for dropped items.
void BuildLauncherFx(const LauncherFx& shot,const M34& at,float t,float amount,Drawn& out) {
    const bool star=shot.gun==math::Gun::Star;
    const auto point=[&](math::V3 p) { return Mul(at,Move(p.x,p.y,p.z)); };
    const auto glow=[&](const M34& m,float r,uint32_t color) {
        const float c[]={m.r[0][3],m.r[1][3],m.r[2][3]};
        const float scale=std::sqrt(at.r[0][0]*at.r[0][0]+at.r[1][0]*at.r[1][0]+at.r[2][0]*at.r[2][0]);
        BuildGlow(c,r*scale,color,out);
    };
    Part light;
    light.glow=true;
    if(shot.reach>0.f) {
        // Expanding shell of tumbling enamel and brass. Keep a clear centre
        // after the initial flash so a close blast doesn't hide the next target.
        const float u=std::clamp(t/kLauncherBlastTime,0.f,1.f);
        if(u>=1.f) return;
        const float fade=1-u, radius=shot.reach*(.05f+.54f*(1-fade*fade));
        const int count=int(std::ceil(amount*(star?32:24)));
        Part chips;
        chips.mat=paint::kMetal;
        for(int j=0;j<count;++j) {
            const float angle=137.508f*j, pitch=std::asin((2.f*j+1)/count-1.f)/kRad;
            const float d=radius*(.55f+.45f*Chance(13,j));
            const M34 direction=Mul(RotY(angle),RotX(pitch));
            const M34 pos=Mul(Move(0,.35f*u-.83f*u*u,0),Mul(direction,Move(0,0,d)));
            const float size=(.048f+.095f*Chance(23,j))*fade;
            const uint32_t color=j%3==0?0xffffca59:star?0xff83dbff:0xffe12434;
            Maker chip{chips,Mul(pos,Mul(RotX(u*470.f),RotY(angle+u*280.f)))};
            const float cut[][3]={{-size,0,.06f*size},{0,size*.55f,.06f*size},
                                  {size,0,.06f*size},{0,-size*.55f,.06f*size}};
            if(star && j%5==1) {
                float tips[10][3];
                for(int k=0;k<10;++k) {
                    const float r=size*(k%2?.57f:1.4f);
                    tips[k][0]=r*std::cos(.2f*k*kPi);
                    tips[k][1]=r*std::sin(.2f*k*kPi);
                    tips[k][2]=size*.08f;
                }
                chip.Sheet(tips,10,0,0,.41f*size,0xffffd869,0xffb86a24);
            } else chip.Sheet(cut,4,0,0,.36f*size,color,0xffb86a24);
            const float streak=std::min(d*.48f,size*4.5f);
            Spark({light,Mul(pos,Move(0,0,-streak*.74f))},size*.32f,streak,
                  j%3?star?0xff366b96:0xffa82b13:0xffd99942);
        }
        AddPart(chips,at,out);
        AddPart(light,at,out);
        glow(at,shot.reach*(.18f+.32f*u)*fade*amount,star?0xff779fdd:0xffed6825);
        return;
    }

    // Launch from the visible barrel and converge on the ballistic path over
    // the first few frames. No displacement is applied to collision or damage.
    const auto offset=[&](float age) { return math::Mul(shot.offset,1-Sm(0,.095f,age)); };
    const float yaw=std::atan2(shot.velocity.x,shot.velocity.z)/kRad;
    const float pitch=std::atan2(shot.velocity.y,std::hypot(shot.velocity.x,shot.velocity.z))/kRad;
    const M34 along=Mul(RotY(yaw),RotX(pitch));
    const M34 centre=point(offset(t));
    const M34 rotation=star?Mul(RotX(19.f*std::cos(12*t)),RotZ(t*510.f))
                           :Mul(RotZ(22.f*std::sin(12*t)),RotY(t*211.f));
    const float growth=Sm(0,.10f,t);
    const float scale=1.f+growth*(star?5.f:4.33f);
    const M34 frame=Mul(centre,Mul(along,Mul(rotation,Scale(scale,scale,scale))));
    for(const Part& part:RoundModel(shot.gun).parts) AddPart(part,frame,out);
    glow(centre,(star?.42f:.26f)*(.25f+.75f*growth)*amount,star?0xff855b1d:0xff821707);

    // Reconstruct a short section of the arc from the current velocity.
    // The two tight streams hug the flight axis, independent of camera yaw.
    if(shot.showTrails) {
        const int steps=int(std::ceil((star?16:12)*amount));
        for(int strand=0;strand<2;++strand) {
            const uint32_t tint=strand?0xff9e6618:star?0xff245fa6:0xff961910;
            uint16_t previous[4]{};
            for(int i=0;i<=steps;++i) {
                const float f=float(i)/steps, lag=f*(star?.103f:.090f);
                if(lag>=t) break;
                math::V3 p=math::Sub(offset(t-lag),math::Mul(shot.velocity,lag));
                p.y-=.5f*shot.gravity*lag*lag;
                const float angle=strand*180.f+t*560.f-f*(star?240.f:140.f);
                const float r=(star?.14f:.09f)*(.45f+.70f*f)*Sm(0,.085f,t-lag);
                const M34 tail=Mul(Move(p.x,p.y,p.z),Mul(along,Mul(RotZ(angle),Move(r,0,0))));
                const float w=(1.f-.92f*f)*Sm(0,.055f,t-lag);
                const float width=(star?.014f:.011f)*w*amount;
                // Tapered four-sided tubes stay visible from the side and end-on.
                Maker stream{light,tail};
                uint16_t row[4];
                for(int j=0;j<4;++j) {
                    const float a=j*kPi*.5f, n[]={std::cos(a),std::sin(a),0};
                    const float v[]={n[0]*width,n[1]*width,0};
                    row[j]=stream.Add(v,n,tint);
                }
                if(i>0) for(int j=0;j<4;++j)
                    stream.Quad(previous[j],previous[(j+1)%4],row[(j+1)%4],row[j]);
                std::copy_n(row,4,previous);
            }
        }
    }
    if(!light.ix.empty()) AddPart(light,at,out);
}

void BuildBox(math::Ammo kind, const M34& at, Drawn& out) {
    for (const Part& p : BoxModel(kind).parts) AddPart(p, at, out);
}
void BuildGlow(const float c[3], float radius, uint32_t colour, Drawn& out) {
    Part p;
    p.glow = true;
    Vtx v{};
    v.n[2] = -1.f;
    for (int k = 0; k < 3; ++k) v.p[k] = c[k];
    v.c = colour;
    p.v.push_back(v);
    constexpr int seg = 14;
    for (int i = 0; i < seg; ++i) {
        const float a = 2.f * kPi * float(i) / float(seg);
        v.p[0] = c[0] + std::cos(a) * radius; v.p[1] = c[1] + std::sin(a) * radius; v.p[2] = c[2];
        v.c = 0xFF000000u;                    // added to the picture: black is nothing
        p.v.push_back(v);
    }
    for (int i = 0; i < seg; ++i) { p.ix.push_back(0); p.ix.push_back(uint16_t(1 + i)); p.ix.push_back(uint16_t(1 + (i + 1) % seg)); }
    AddPart(p, M34{}, out);
}
// v63: a beam of light standing on a place: two crossed sheets from `foot` along `up`, bright below and gone above.
void BuildBeam(const float foot[3], const float up[3], float height, float width, uint32_t colour, Drawn& out) {
    Part p;
    p.glow = true;
    // Across: square to `up` and to the line of sight (the place itself, seen from the eye at the origin).
    float side[3] = { up[1] * foot[2] - up[2] * foot[1], up[2] * foot[0] - up[0] * foot[2], up[0] * foot[1] - up[1] * foot[0] };
    const float l = std::sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
    if (l < 1e-4f) return;
    for (float& s : side) s *= width * 0.5f / l;
    Vtx v{};
    v.n[2] = -1.f;
    constexpr int rows = 6;
    for (int i = 0; i <= rows; ++i) {
        const float t = float(i) / float(rows), k = (1.f - t) * (1.f - t);
        const uint32_t r = uint32_t(float((colour >> 16) & 255u) * k), g = uint32_t(float((colour >> 8) & 255u) * k), b = uint32_t(float(colour & 255u) * k);
        for (int e = -1; e <= 1; ++e) {             // dark edge, bright middle, dark edge
            for (int c = 0; c < 3; ++c) v.p[c] = foot[c] + up[c] * height * t + side[c] * float(e);
            v.c = e == 0 ? 0xFF000000u | r << 16 | g << 8 | b : 0xFF000000u;
            p.v.push_back(v);
        }
    }
    for (int i = 0; i < rows; ++i)
        for (int e = 0; e < 2; ++e) {
            const uint16_t a = uint16_t(i * 3 + e), b = uint16_t(a + 1), c = uint16_t(a + 3), d = uint16_t(a + 4);
            for (uint16_t ix : { a, b, c, b, d, c }) p.ix.push_back(ix);
        }
    AddPart(p, M34{}, out);
}
void Finish(Drawn& out) {
    out.ix.clear();
    out.batches.clear();
    // Draw the translucent snow after opaque geometry and before additive glows.
    for (int pass = 0; pass <= int(paint::kMats) + 1; ++pass) {
        const bool powder = pass == int(paint::kMats);
        const int run = powder ? pass + 1 : pass > int(paint::kMats) ? pass - 1 : pass;
        const bool glow = run == int(paint::kMats);
        if (glow) out.glowFrom = out.ix.size();
        const size_t first = out.ix.size();
        for (const LooseTri& t : g_loose) if (t.mat == run) { out.ix.push_back(t.ix[0]); out.ix.push_back(t.ix[1]); out.ix.push_back(t.ix[2]); }
        if (out.ix.size() > first) out.batches.push_back({ glow ? int(paint::kPlain) : (powder ? int(paint::kFur) : run), glow, first, out.ix.size() - first, powder });
    }
    g_loose.clear();
}

void Muzzle(math::Gun g, const Anim& a, const Look& look, float out[3]) {
    Apply(Rig(g, a, look), Weapon(g).muzzle, out);
    if (look.left && !look.centre) out[0] = -out[0];
}

} // namespace scit::shooter::vm
