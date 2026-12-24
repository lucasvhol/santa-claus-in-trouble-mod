#include "shooter/attack_fx.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "shooter/attack_art.hpp"
#include "shooter/original_art.hpp"

namespace scit::shooter::afx {
namespace {

using vm::M34;
constexpr float kPi = 3.14159265f, kTurn = 2.f * kPi, kDeg = 180.f / kPi;
enum Piece : int { kIcicle = 21, kIcicle2, kCoal, kEmber, kQuills, kPatch, kBall1, kBall2, kRoll, kBauble, kClod1, kClod2, kBallRed, kQuill, kCrystal1, kCrystal2, kFlake3, kStar3 };   // attacks.py

struct Dye { float r, g, b; };
constexpr Dye kDusk{ .84f, .88f, 1.f };   // v105
constexpr Dye kPuff{ .75f, .84f, 1.f }, kWhite{ 1.f, 1.f, 1.f }, kSnow{ 1.13f, 1.03f, .95f }, kNight{ 0.f, 0.f, .05f }, kOrange{ 1.f, .38f, .07f };   // kSnow: the models' snow, whiter: right by night and by day

float Sm(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
float Fract(float x) { return x - std::floor(x); }
// Always the same for the same two numbers, 0 .. 1.
float H(int i, int salt) {
    uint32_t x = uint32_t(i) * 374761393u + uint32_t(salt) * 668265263u + 1274126177u;
    x = (x ^ (x >> 13)) * 1274126177u;
    x = (x ^ (x >> 16)) * 2246822519u;
    return float((x ^ (x >> 15)) >> 8) / 16777216.f;
}
float H(int i, int salt, float a, float b) { return a + (b - a) * H(i, salt); }
V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
V3 Norm(V3 a, V3 other = { 0, 0, 1 }) { const float l = math::Len(a); return l > 1e-5f ? a * (1.f / l) : other; }

struct Stage {
    const View& view;
    const float density, thin;                        // thin: with fewer soft pieces each is smaller too, or a few large ones are left standing about
    vm::Drawn& solid;
    Soft& soft;
    V3 r, u, f, eye;                                  // the view's own axes in the world
    float sx, sy;

    Stage(const View& v, float d, vm::Drawn& a, Soft& b) : view(v), density(d), thin(.62f + .38f * std::min(1.f, d)), solid(a), soft(b) {
        const auto& m = v.at.r;
        const V3 rows[3] = { { m[0][0], m[0][1], m[0][2] }, { m[1][0], m[1][1], m[1][2] }, { m[2][0], m[2][1], m[2][2] } };
        sx = math::Len(rows[0]); sy = math::Len(rows[1]);
        r = Norm(rows[0]); u = Norm(rows[1]); f = Norm(rows[2]);
        eye = r * (-m[0][3] / std::max(sx, 1e-5f)) + u * (-m[1][3] / std::max(sy, 1e-5f)) + f * (-m[2][3] / std::max(math::Len(rows[2]), 1e-5f));
    }
    V3 In(V3 p) const {
        const auto& m = view.at.r;
        return { m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3], m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3], m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3] };
    }
    V3 Way(V3 p) const {
        const auto& m = view.at.r;
        return { m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z, m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z, m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z };
    }
    bool Sees(const V3& c, float size) const {
        return c.z + size > .15f && std::fabs(c.x) - size * 1.5f < std::max(0.f, c.z) * view.tanX + size && std::fabs(c.y) - size * 1.5f < std::max(0.f, c.z) * view.tanY + size;
    }
    static uint32_t Colour(Dye d, float a, float cover) {
        const auto b8 = [](float v) { return uint32_t(std::clamp(v, 0.f, 1.f) * 255.f + .5f); };
        return b8(a * cover) << 24 | b8(d.r * a) << 16 | b8(d.g * a) << 8 | b8(d.b * a);
    }
    float Angle(V3 d) const { return std::atan2(math::Dot(d, u), math::Dot(d, r)) * kDeg; }   // how a way runs across the picture

    struct How { float turn = 0.f, aspect = 1.f; bool up = false, foot = false, hard = false; };   // up: it stands; foot: `p` is its lower edge; hard: also close by
    void Card(V3 p, float size, const Rect& pic, Dye dye, float a, float cover, const How& how = {}) const {
        const V3 c = In(p);
        const float tall = size * how.aspect;
        if (size <= .001f || !Sees(c, std::max(size, tall) * (how.foot ? 2.f : 1.f)) || c.z < .2f || soft.v.size() + 4 > 65000) return;
        if (!how.hard) a *= std::clamp((c.z - .35f) / (.4f + size), 0.f, 1.f);   // nothing soft over the whole picture
        if (a < .012f) return;
        V3 X{ sx, 0, 0 }, Y{ 0, sy, 0 };
        if (how.up) {
            const V3 d = p - eye;
            Y = Way({ 0, 1, 0 });
            X = Way(Norm({ d.z, 0, -d.x }, { 1, 0, 0 }));
        }
        if (how.turn != 0.f) {
            const float co = std::cos(how.turn / kDeg), si = std::sin(how.turn / kDeg);
            const V3 x = X * co + Y * si;
            Y = Y * co - X * si;
            X = x;
        }
        X = X * size; Y = Y * tall;
        const V3 m = how.foot ? c + Y : c;
        const uint32_t col = Colour(dye, a, cover);
        soft.cards.push_back({ c.z, uint32_t(soft.v.size()) });
        const V3 q[4] = { m - X + Y, m + X + Y, m + X - Y, m - X - Y };
        const float uv[4][2] = { { pic.u0, pic.v0 }, { pic.u1, pic.v0 }, { pic.u1, pic.v1 }, { pic.u0, pic.v1 } };
        for (int i = 0; i < 4; ++i) soft.v.push_back({ { q[i].x, q[i].y, q[i].z }, col, uv[i][0], uv[i][1] });
    }
    // v104: a band from a to b that is turned to him, `wide` to each side (never thinner than it can be seen), its colour and
    // strength going from one end to the other.
    void Band(V3 a, V3 b, float wide, Dye da, Dye db, float fa, float fb, float cover) const {
        V3 p = In(a), q = In(b);
        constexpr float kNear = .12f;
        if ((p.z < kNear && q.z < kNear) || soft.v.size() + 4 > 65000 || std::max(fa, fb) < .012f) return;
        if (p.z < kNear) p = p + (q - p) * ((kNear - p.z) / (q.z - p.z));
        if (q.z < kNear) q = q + (p - q) * ((kNear - q.z) / (p.z - q.z));
        const float wx = view.tanX * 1.3f, wy = view.tanY * 1.3f;
        if ((p.x > p.z * wx && q.x > q.z * wx) || (p.x < -p.z * wx && q.x < -q.z * wx) || (p.y > p.z * wy && q.y > q.z * wy) || (p.y < -p.z * wy && q.y < -q.z * wy)) return;
        const V3 side = Norm(math::Cross(q - p, (p + q) * .5f), { 1, 0, 0 });
        const V3 sp = side * std::max(wide, .0011f * p.z * view.tanY), sq = side * std::max(wide, .0011f * q.z * view.tanY);
        const Rect pic = Of(Pic::Streak);
        const uint32_t ca = Colour(da, fa, cover), cb = Colour(db, fb, cover);
        soft.cards.push_back({ (p.z + q.z) * .5f, uint32_t(soft.v.size()) });
        const V3 c[4] = { p - sp, q - sq, q + sq, p + sp };
        const float uv[4][2] = { { pic.u0, pic.v0 }, { pic.u1, pic.v0 }, { pic.u1, pic.v1 }, { pic.u0, pic.v1 } };
        for (int i = 0; i < 4; ++i) soft.v.push_back({ { c[i].x, c[i].y, c[i].z }, i == 0 || i == 3 ? ca : cb, uv[i][0], uv[i][1] });
    }
    // v104: flat on any surface; n: away from it.
    void Lay(V3 p, V3 n, float rad, const Rect& pic, Dye dye, float a, float cover, float turn, float lift) const {
        if (rad <= .01f || a < .012f || soft.v.size() + 4 > 65000 || !Sees(In(p), rad) || math::Dot(n, eye - p) <= 0.f) return;
        const V3 x0 = Norm(math::Cross(std::fabs(n.y) > .9f ? V3{ 1, 0, 0 } : V3{ 0, 1, 0 }, n), { 1, 0, 0 }), y0 = math::Cross(n, x0);
        const float co = std::cos(turn / kDeg), si = std::sin(turn / kDeg);
        const V3 x = (x0 * co + y0 * si) * rad, y = (y0 * co - x0 * si) * rad, m = p + n * lift;
        const uint32_t col = Colour(dye, a, cover);
        const auto first = uint16_t(soft.v.size());
        const V3 q[4] = { m - x + y, m + x + y, m + x - y, m - x - y };
        const float uv[4][2] = { { pic.u0, pic.v0 }, { pic.u1, pic.v0 }, { pic.u1, pic.v1 }, { pic.u0, pic.v1 } };
        for (int i = 0; i < 4; ++i) { const V3 v = In(q[i]); soft.v.push_back({ { v.x, v.y, v.z }, col, uv[i][0], uv[i][1] }); }
        soft.ix.insert(soft.ix.end(), { first, uint16_t(first + 1), uint16_t(first + 2), first, uint16_t(first + 2), uint16_t(first + 3) });
    }
    // On the ground, 24 corners round its middle, each as high as the ground is there; no ground: that slice is left out.
    void Flat(V3 p, float rad, const Rect& pic, Dye dye, float a, float cover, float turn = 0.f, float lift = .03f, const float* ground = nullptr) const {
        if (rad <= .01f || a < .012f || soft.v.size() + 25 > 65000 || !Sees(In(p), rad)) return;
        const uint32_t col = Colour(dye, a, cover);
        const auto first = uint16_t(soft.v.size());
        const float co = std::cos(turn / kDeg), si = std::sin(turn / kDeg);
        const auto put = [&](float x, float z, float y) {
            const V3 q = In({ p.x + x * rad, p.y + y * rad + lift, p.z + z * rad });
            const float i = x * co + z * si, j = z * co - x * si;
            soft.v.push_back({ { q.x, q.y, q.z }, col, pic.u0 + (pic.u1 - pic.u0) * (.5f + .5f * i), pic.v0 + (pic.v1 - pic.v0) * (.5f - .5f * j) });
        };
        put(0, 0, 0);
        for (int j = 0; j < 24; ++j) put(std::cos(kTurn * float(j) / 24.f), std::sin(kTurn * float(j) / 24.f), ground && ground[j] < 90.f ? ground[j] : 0.f);
        for (int j = 0; j < 24; ++j) {
            const int next = (j + 1) % 24;
            if (ground && (ground[j] >= 90.f || ground[next] >= 90.f)) continue;
            soft.ix.insert(soft.ix.end(), { first, uint16_t(first + 1 + next), uint16_t(first + 1 + j) });
        }
    }
    void Solid(int piece, V3 p, const M34& turned, V3 size, Dye tint = kWhite, float reach = 1.4f) const {
        if (std::min({ size.x, size.y, size.z }) < .003f || !Sees(In(p), reach * std::max({ size.x, size.y, size.z }))) return;
        vm::BuildPiece(piece, vm::Mul(view.at, vm::Mul(vm::Move(p.x, p.y, p.z), vm::Mul(turned, vm::Scale(size.x, size.y, size.z)))), tint.r, tint.g, tint.b, solid);
    }
    void Solid(int piece, V3 p, const M34& turned, float size, Dye tint = kWhite, float reach = 1.4f) const { Solid(piece, p, turned, V3{ size, size, size }, tint, reach); }
    int Some(float n) const { return int(n * density + .5f); }
    float Trail() const { return .40f + .60f * std::min(1.f, density); }   // a calmer trail is a shorter one: thinned out it would be a row of dots
    static Rect Burst(int i) { return Of(i % 2 ? Pic::BurstB : Pic::BurstA); }
    static Rect Spray(int i) { return Of(i % 2 ? Pic::SprayB : Pic::SprayA); }

    // "Now": a gold sparkle; seen on snow as well as against the night, so a part of it covers.
    void Glint(V3 p, float size, float turn = 0.f, float a = 1.f) const {
        const Rect g = Of(Pic::Glint);
        const V3 n = f * -.01f;
        size = std::min(size, .04f + .085f * std::max(0.f, In(p).z));   // close by it must not hide what it marks
        Card(p, size * 1.15f, Of(Pic::Soft), { 1.f, .50f, .08f }, .28f * a, 1.f, { .hard = true });
        Card(p + n, size * 1.05f, g, { 1.f, .66f, .10f }, a, 1.f, { .turn = turn, .hard = true });
        Card(p + n * 2.f, size, g, { .85f, .50f, .06f }, .55f * a, 0.f, { .turn = turn, .hard = true });
        Card(p + n * 3.f, size * .42f, g, { 1.f, .92f, .60f }, a, 0.f, { .turn = turn, .hard = true });
    }
    void Now(const Shot& q, V3 p, float size, float a = 1.f) const { if (q.cued && q.star > 0.f) Glint(p, size * q.star, 8.f, a); }
    void Shade(V3 p, float floorY, float rad, float a = .75f) const { Flat({ p.x, floorY, p.z }, rad, Of(Pic::Shade), kNight, a, 1.f); }
    M34 Facing(float turn = 0.f) const {              // toward him; turned about its own height
        M34 m;
        const V3 back = f * -1.f;
        const V3 way[3] = { r, u, back };
        for (int i = 0; i < 3; ++i) { m.r[0][i] = way[i].x; m.r[1][i] = way[i].y; m.r[2][i] = way[i].z; }
        return vm::Mul(m, vm::RotY(turn));
    }
};

// v103: where a thrown thing was `t` s ago, and what it has lost on the way since. That stays where it was lost and thins
// out there: tied to the thing itself it looks as if it hovered round it. One every `every` s: f(which, how far gone 0 .. 1, where).
V3 Was(const Shot& q, float t) { return q.at - q.dir * t - V3{ 0, .5f * q.fall * t * t, 0 }; }
template <class F> void Shed(const Shot& q, float every, float life, F f) {
    for (int n = int(q.age / every); n >= 0; --n) {
        const float old = q.age - float(n) * every;
        if (old > life) break;
        f(n, old / life, Was(q, old));
    }
}
// Something thrown up from `p`: where it is after `t` s. It comes to rest on the ground at height `y`.
V3 Thrown(V3 p, V3 v, float t, float g, float y) {
    const float h = p.y - y, up = (v.y + std::sqrt(std::max(0.f, v.y * v.y + 2.f * g * h))) / g;   // when it is down
    t = std::min(t, up);
    return { p.x + v.x * t, std::max(y, p.y + v.y * t - .5f * g * t * t), p.z + v.z * t };
}

// Goes round a ring without a seam: a few waves of different lengths on top of each other; two of them, a quarter
// apart, so that it can be let run.
constexpr int kRound = 144;
struct Ring {
    std::array<float, kRound> a{}, b{};
    Ring(int seed, int waves) {
        float most = .01f;
        for (int k = 1; k < waves; ++k) {
            const float g = H(k, seed, .3f, 1.f) / std::pow(float(k), .55f), at = H(k, seed + 50) * kTurn;
            for (int i = 0; i < kRound; ++i) {
                const float t = kTurn * float(i * k % kRound) / float(kRound) + at;
                a[size_t(i)] += g * std::sin(t);
                b[size_t(i)] += g * std::cos(t);
            }
        }
        for (float v : a) most = std::max(most, std::fabs(v));
        for (auto* q : { &a, &b }) for (float& v : *q) v /= most;
    }
};

// How high the ground is `out` from the middle, that way; false: there is none.
bool GroundAt(const Shot& q, float a, float out, float& y) {
    y = 0.f;
    if (!q.ground) return true;
    float of[24];
    std::copy_n(q.ground, 24, of);
    return math::FloorOffset(of, a, out, y);
}

// v106: a low bank of broken snow round a hole, its crest at `r`, `wide` to each side. What faces the hole has the colour
// of what shines in it. `run`: it goes round, turns.
void Bank(const Stage& s, const Shot& q, float r, float wide, float high, int seed, Dye in, float run = 0.f) {
    if (high < .01f || r < .05f || !s.Sees(s.In(q.at), r + wide)) return;
    struct Line { float out, up, light; bool lit; };
    static constexpr Line kLine[] = { { .98f, -.12f, .66f, false }, { .74f, .26f, .74f, false }, { .46f, .66f, .84f, false }, { .16f, .97f, 1.06f, false },
                                      { -.10f, 1.f, 1.08f, false }, { -.34f, .74f, .95f, true }, { -.60f, .34f, 1.f, true }, { -.96f, -.10f, .92f, true } };
    constexpr int kLines = int(std::size(kLine)), kN = 72;
    static const Ring low(61, 6), mid(67, 19), high_(71, 46);
    static vm::Part body;                             // (one thread draws)
    static const int snow = art::Find("psnow");
    body.v.clear(); body.ix.clear();
    body.mat = snow < 0 ? int(paint::kFur) : snow;
    static std::array<std::array<V3, kLines>, kN> p;
    std::array<bool, kN> there;
    std::array<float, kN> rough;
    const float away = math::Len(s.In(q.at)) - r;     // farther off every second or third of the same points is enough
    const int step = away < 7.f ? 1 : away < 14.f ? 2 : 3;
    const float shift = Fract(run + H(seed, 41)) * float(kRound), part = shift - std::floor(shift);
    const auto at = [&](const Ring& g, int i) { const int a = (i * 2 + int(shift)) % kRound; return g.a[size_t(a)] * (1.f - part) + g.a[size_t((a + 1) % kRound)] * part; };
    for (int i = 0; i < kN; i += step) {
        const float a = kTurn * float(i) / float(kN), ca = std::cos(a), sa = std::sin(a);
        float y = 0.f;
        there[size_t(i)] = GroundAt(q, a, r + wide * .6f, y);
        const float h = high * std::max(.16f, .80f + .44f * at(low, i) + .52f * at(mid, i) + .30f * at(high_, i)), o = wide * (.26f * at(low, i) + .34f * at(mid, i));
        rough[size_t(i)] = at(high_, i);
        for (int j = 0; j < kLines; ++j) {
            const Line& n = kLine[j];
            const float rr = r + n.out * wide + o * (1.f - std::fabs(n.out)) + .24f * wide * rough[size_t(i)] * std::sin(float(j) * 2.3f + a * 17.f);
            p[size_t(i)][size_t(j)] = { q.at.x + ca * rr, q.at.y + y + n.up * h, q.at.z + sa * rr };
        }
    }
    for (int i = 0; i <= kN; i += step) {
        const int m = i % kN, before = (m + kN - step) % kN, after = (m + step) % kN;
        for (int j = 0; j < kLines; ++j) {
            const V3 along = p[size_t(after)][size_t(j)] - p[size_t(before)][size_t(j)], over = p[size_t(m)][size_t(std::min(j + 1, kLines - 1))] - p[size_t(m)][size_t(std::max(j - 1, 0))];
            const V3 n = Norm(math::Cross(over, along), { 0, 1, 0 });
            const float l = kLine[j].light * (1.f + .07f * rough[size_t(m)]);
            const Dye d = kLine[j].lit ? Dye{ in.r * l, in.g * l, in.b * l } : l < .92f ? Dye{ .66f * l, .79f * l, 1.06f * l } : Dye{ .82f * l, .90f * l, 1.03f * l };
            const auto b8 = [](float v) { return uint32_t(std::clamp(v * 127.5f, 0.f, 255.f)); };
            const V3& o = p[size_t(m)][size_t(j)];
            body.v.push_back({ { o.x, o.y, o.z }, { n.x, n.y, n.z }, (kLine[j].lit ? 0xB0000000u : 0xFF000000u) | b8(d.r) << 16 | b8(d.g) << 8 | b8(d.b), float(i) / 9.f, float(j) / 7.f });
            if (i && j && there[size_t(m)] && there[size_t(before)]) {
                const auto v = uint16_t(body.v.size() - 1);
                body.ix.insert(body.ix.end(), { uint16_t(v - kLines - 1), uint16_t(v - 1), v, uint16_t(v - kLines - 1), v, uint16_t(v - kLines) });
            }
        }
    }
    vm::BuildPart(body, s.view.at, s.solid);
    for (int j = 0, n = 9 + int(r * 9.f); j < n; ++j) {   // lumps of it: on its crest, on its outer side, fallen off it
        const int i = seed * 37 + j, w = j % 3;
        const float turns = Fract((float(j) + H(i, 42, -.3f, .3f)) / float(n) - run), a = turns * kTurn, out = r + wide * (w == 0 ? H(i, 43, -.15f, .25f) : w == 1 ? H(i, 43, .45f, .75f) : H(i, 43, .80f, 1.05f));
        float y = 0.f;
        if (!GroundAt(q, a, out, y)) continue;
        const float z = (w == 0 ? H(i, 44, .22f, .42f) : w == 1 ? H(i, 44, .24f, .48f) : H(i, 44, .12f, .26f)) * wide * std::min(1.f, high / (wide * .6f));
        s.Solid(j % 2 ? kClod1 : kClod2, q.at + V3{ std::cos(a) * out, y + (w == 0 ? .90f : w == 1 ? .42f : .06f) * high, std::sin(a) * out }, vm::Mul(vm::RotY(360.f * H(i, 45)), vm::RotX(360.f * H(i, 46))), z, w == 0 ? kSnow : Dye{ .98f, .98f, .98f });
    }
}
// v106: crystals of ice that come up out of the ground, a ring of them that ends where the danger ends.
// grown: 0 .. 1, each at its own moment; tall: m, about.
void Crystals(const Stage& s, const Shot& q, float rad, float grown, float tall, int seed) {
    const int n = std::max(9, int(rad * 13.f));
    for (int j = 0; j < n; ++j) {
        const int i = seed * 31 + j;
        const float a = (float(j) + H(i, 1, -.28f, .28f)) / float(n) * kTurn, from = H(i, 2, 0.f, .55f), up = std::clamp((grown - from) / .32f, 0.f, 1.f);
        if (up <= 0.f) continue;
        const float pop = up < 1.f ? 1.f - std::pow(1.f - up, 3.f) + .16f * std::sin(kPi * up) : 1.f;
        const float out = rad * H(i, 3, .87f, .97f), z = tall * (j % 3 == 0 ? H(i, 4, 1.05f, 1.40f) : H(i, 4, .55f, .85f));
        float y = 0.f;
        if (!GroundAt(q, a, out, y)) continue;
        const float lean = H(i, 5, 6.f, 26.f);        // outward, away from what is to come
        s.Solid(j % 2 ? kCrystal2 : kCrystal1, q.at + V3{ std::cos(a) * out, y, std::sin(a) * out }, vm::Mul(vm::RotY(90.f - a * kDeg), vm::Mul(vm::RotX(-lean), vm::RotY(360.f * H(i, 6)))),
                V3{ z * .95f, z * pop, z * .95f });
    }
}
// Where icicles will land: the ring of crystals, and a snowflake of ice that grows out of the ground in it.
void IceMark(const Stage& s, const Shot& q, float first, float grown, float a) {   // first: the frost, which is there at once: he must know in time
    const Rect rime = Of(Pic::Rime);
    s.Flat(q.at, q.size / kRing, rime, { .80f, .93f, 1.f }, (.92f - .34f * grown) * a * first, 1.f, 12.f, .04f, q.ground);
    s.Flat(q.at, q.size * .80f, Of(Pic::Soft), { .16f, .42f, .90f }, (.16f + .26f * grown) * a * first, 0.f, 0.f, .045f, q.ground);
    Crystals(s, q, q.size, grown * a, .17f + .13f * q.size, q.seed);
    float y = 0.f;
    const float wide = q.size * (q.minor ? .66f : .60f) * (1.f - std::pow(1.f - std::clamp(grown * 1.25f, 0.f, 1.f), 3.f)) * a;
    if (wide > .05f) s.Solid(kFlake3, q.at + V3{ 0, y + .02f, 0 }, vm::Mul(vm::RotY(23.f * float(q.seed % 5)), vm::RotX(90.f)), V3{ wide, wide, (.45f + .75f * a) * std::min(1.f, wide) }, kWhite, 1.1f);
}

// 1. The slam: a bank of snow with a lip that curls over, running out: clods it ploughs up and throws, powder behind it.
void Wave(const Stage& s, const Shot& q) {
    struct Line { float out, up, light; };
    static constexpr Line kLine[] = { { .62f, -.04f, .66f }, { .52f, .07f, .72f }, { .40f, .17f, .66f }, { .33f, .28f, .58f }, { .36f, .37f, .70f }, { .40f, .45f, .98f },
                                      { .30f, .53f, 1.12f }, { .12f, .545f, 1.10f }, { -.08f, .47f, 1.04f }, { -.32f, .32f, .98f }, { -.62f, .15f, .90f }, { -.95f, -.03f, .78f } };
    constexpr int kLines = int(std::size(kLine));
    static const Ring low(3, 15), mid(9, 38), high(31, 46), out(5, 24), lip(13, 38), light(21, 44);
    const float r = q.size, whole = q.minor ? .74f : 1.f;
    const float grow = Sm(0.f, .14f, q.age) * (1.f - .8f * Sm(.80f, 1.f, q.k)) * whole;
    if (r < .05f || grow < .02f) return;
    const float c1 = std::cos(q.age * 5.f), s1 = std::sin(q.age * 5.f), c2 = std::cos(q.age * 9.f), s2 = std::sin(q.age * 9.f);
    const auto at = [](const Ring& g, int i, float c, float sn) { return g.a[size_t(i)] * c + g.b[size_t(i)] * sn; };
    const auto ground = [&](float turns, float& y) {   // how high the ground is there, and how much of the wave there is
        const float x = Fract(turns) * 24.f;
        const int j = std::min(23, int(x)), n = (j + 1) % 24;
        const float t = x - float(j), a = q.here ? q.here[j] : 1.f, b = q.here ? q.here[n] : 1.f;
        y = q.ground ? q.ground[j] * (1 - t) + q.ground[n] * t : 0.f;
        return a * (1 - t) + b * t;
    };
    static vm::Part body;                             // (one thread draws)
    static const int snow = art::Find("psnow");
    body.v.clear(); body.ix.clear();
    body.mat = snow < 0 ? int(paint::kFur) : snow;
    static std::array<std::array<V3, kLines>, kRound> p;
    static std::array<float, kRound> there, lift, ragged;
    const float near_ = std::min(1.f, r / .9f);       // (a small ring: its foot must not reach past its middle)
    for (int i = 0; i < kRound; ++i) {
        const float a = kTurn * float(i) / float(kRound), ca = std::cos(a), sa = std::sin(a);
        there[size_t(i)] = ground(float(i) / float(kRound), lift[size_t(i)]);
        const float h = (.74f + .24f * at(low, i, c1, s1) + .24f * at(mid, i, c2, s2) + .10f * at(high, i, c2, -s2)) * grow * there[size_t(i)];
        const float o = .15f * at(out, i, c1, s1), l = .16f * at(lip, i, c2, s2), e = at(light, i, 1, 0);
        ragged[size_t(i)] = e;
        for (int j = 0; j < kLines; ++j) {
            const Line& n = kLine[j];
            const float rr = r + (n.out * (n.out < 0 ? near_ : 1.f) + (n.up > .3f ? l : 0.f) + .05f * e * std::sin(float(j) * 2.1f + a * 31.f)) * whole + o;
            p[size_t(i)][size_t(j)] = { q.at.x + ca * rr, q.at.y + lift[size_t(i)] + (n.up > 0 ? n.up * h : n.up), q.at.z + sa * rr };
        }
    }
    for (int i = 0; i <= kRound; ++i) {
        const int m = i % kRound, before = (m + kRound - 1) % kRound, after = (m + 1) % kRound;
        for (int j = 0; j < kLines; ++j) {
            const V3 along = p[size_t(after)][size_t(j)] - p[size_t(before)][size_t(j)], over = p[size_t(m)][size_t(std::min(j + 1, kLines - 1))] - p[size_t(m)][size_t(std::max(j - 1, 0))];
            const V3 n = Norm(math::Cross(over, along), { 0, 1, 0 });
            const float l = kLine[j].light, w = (1.f + .07f * ragged[size_t(m)]) * .5f * 255.f;
            const Dye d = l < .9f ? Dye{ .62f * l, .76f * l, 1.06f * l } : Dye{ .82f * l, .90f * l, 1.03f * l };
            const auto b8 = [w](float v) { return uint32_t(std::clamp(v * w, 0.f, 255.f)); };
            const V3& o = p[size_t(m)][size_t(j)];
            body.v.push_back({ { o.x, o.y, o.z }, { n.x, n.y, n.z }, 0xFF000000u | b8(d.r) << 16 | b8(d.g) << 8 | b8(d.b), float(i) / 3.f, float(j) / 6.f });
            if (i && j && (there[size_t(m)] > .05f || there[size_t(before)] > .05f)) {
                const auto v = uint16_t(body.v.size() - 1);
                body.ix.insert(body.ix.end(), { uint16_t(v - kLines - 1), uint16_t(v - 1), v, uint16_t(v - kLines - 1), v, uint16_t(v - kLines) });
            }
        }
    }
    vm::BuildPart(body, s.view.at, s.solid);

    const auto place = [&](float turns, float away, float y, float& is) {
        float g = 0;
        is = ground(turns, g);
        const float a = turns * kTurn;
        return V3{ q.at.x + std::cos(a) * (r + away * whole), q.at.y + g + y * grow, q.at.z + std::sin(a) * (r + away * whole) };
    };
    const float clods = std::min(84.f, 10.f + 9.f * r);
    for (int j = 0; float(j) < clods; ++j) {          // rolled before it, on its foot, on its lip, on its back, thrown
        const int w = j % 5;
        const float ph = Fract(q.age * (1.5f + .5f * H(j, 1)) + H(j, 2)), t = H(j, 3), z = H(j, 4);
        const float away = w == 0 ? .45f + .40f * t : w == 1 ? .40f + .22f * t : w == 2 ? .05f + .37f * t : w == 3 ? -.7f * t : .15f + (.4f + .6f * t) * ph;
        const float y = w == 0 ? .05f : w == 1 ? .08f : w == 2 ? .40f : w == 3 ? .30f * (1 - t) + .05f : .50f + (1.1f + t) * ph - 1.9f * ph * ph;
        const float size = (w == 0 ? .07f + .13f * z : w == 1 ? .10f + .15f * z : w == 2 ? .08f + .10f * z : w == 3 ? .05f + .07f * z : (.035f + .055f * z) * Sm(0, .1f, ph) * Sm(1.f, .8f, ph));
        float is = 0;
        const V3 o = place(H(j, 5), away, y, is);
        const float k = std::min(1.f, clods - float(j)) * std::min(1.f, grow * 1.3f) * is;
        const Dye d = w < 2 ? Dye{ 1.04f, 1.f, .98f } : kSnow;
        if (k > .1f) s.Solid(j % 2 ? kClod1 : kClod2, o, vm::Mul(vm::RotY(360.f * H(j, 6)), vm::RotX(w < 2 || w == 4 ? 420.f * q.age + 90.f * t : 360.f * z)), size * k, d);
    }
    const int back = s.Some(std::min(76.f, 8.f + 7.f * r)), front = s.Some(std::min(44.f, 4.f + 5.f * r));
    for (int j = 0; j < back + front; ++j) {
        const bool low_ = j >= back;
        const float ph = Fract(q.age * (low_ ? 2.1f : 1.5f) + H(j, 7)), rise = std::pow(std::sin(kPi * ph), .7f);
        float is = 0;
        const V3 o = place(Fract((float(j) + .8f * H(j, 8)) * .618034f), low_ ? .50f + .4f * ph : .34f - 1.15f * ph, low_ ? .16f + .10f * ph : .46f + .42f * ph, is);
        const float size = (low_ ? .24f + .18f * ph : .34f + .36f * ph) * whole * (.8f + .4f * H(j, 9)) * s.thin;
        const bool smoke = j % 4 == 0;
        s.Card(o, size, smoke ? Puff(int(ph * 12.f)) : Stage::Burst(j), kPuff, (low_ ? .75f : .85f) * rise * is * std::min(1.f, grow * 1.5f), 1.f, { .turn = float(j) * 53.f + 30.f * ph });
    }
    if (q.cued) {
        V3 d = s.eye - q.at;
        d.y = 0;
        const float far_ = math::Len(d), to = std::min(r + .75f, std::max(r * .5f, far_ - .9f));
        s.Now(q, q.at + Norm(d) * to + V3{ 0, .66f, 0 }, .34f, 1.f - Sm(far_ + .1f, far_ + .7f, r));   // (gone once it is past him)
    }
}

// 2. Icicles off a roof: snow still on them, spindrift after them; rime grows on the ground where they will land.
struct One { float x, z, l, up, tilt; int piece; };
constexpr One kAll[] = { { 0, 0, 2.1f, .25f, -2.f, kIcicle }, { .457f, .130f, 1.4f, .0f, 0.f, kIcicle2 }, { -.348f, .326f, 1.5f, .45f, 2.5f, kIcicle2 }, { -.109f, -.457f, 1.25f, .15f, 4.f, kIcicle2 } };
void Icicles(const Stage& s, const Shot& q) {
    const float k = std::clamp(q.k, 0.f, 1.f), h = 16.f * (1.f - k) * (1.f - k), pulse = .5f + .5f * std::cos(18.f * k);
    s.Flat(q.at, q.size * (.25f + .75f * k), Of(Pic::Shade), kNight, .85f, 1.f, 0.f, .03f, q.ground);
    IceMark(s, q, Sm(0.f, .08f, k), Sm(0.f, .62f, k) * (.97f + .03f * pulse), 1.f);
    for (int j = 0; j < (q.minor ? 1 : 4); ++j) {
        const One& o = kAll[j];
        const float size = (q.minor ? .7f : o.piece == kIcicle ? 1.f : o.l / 1.4f), len = q.minor ? o.l * .7f : o.l;
        const V3 p = q.at + V3{ o.x * q.size, h + o.up * (1.f - k * k * k * k), o.z * q.size }, top = p + V3{ 0, len, 0 };
        const float r = (o.piece == kIcicle ? .30f : .20f) * size;
        s.Solid(o.piece, p, vm::Mul(vm::RotX(o.tilt), vm::Mul(vm::RotZ(-o.tilt), vm::RotY(97.f * float(j)))), size, kWhite, 2.3f);
        s.Card(top + V3{ 0, 1.f, 0 }, r * 2.9f, Stage::Spray(j), kPuff, .42f, 1.f, { .turn = j % 2 ? 180.f : 0.f, .aspect = 2.2f, .up = true });
        s.Card(top + V3{ 0, .22f, 0 }, r * 2.3f, Stage::Burst(j), kPuff, .55f, 1.f, { .turn = float(j) * 40.f + 90.f * q.age });
    }
    for (int j = 0, n = s.Some(q.minor ? 12.f : 26.f); j < n; ++j) {   // flakes come down with it
        const float a = H(j, 1) * kTurn + q.age, d = q.size * H(j, 2, .1f, 1.f), ph = Fract(q.age * .8f + H(j, 3));
        s.Card(q.at + V3{ std::cos(a) * d, .15f + (1.f - ph) * std::min(h + 2.2f, 4.5f), std::sin(a) * d }, H(j, 4, .03f, .07f), Of(j % 2 ? Pic::FlakeA : Pic::FlakeB), { .85f, .95f, 1.f },
               .9f * std::sin(kPi * ph), 1.f, { .turn = float(j) * 31.f + 60.f * q.age });
    }
    const float tall = (q.minor ? 1.47f : 2.1f) + .35f;   // over the snow on them, not in front of the ice
    s.Now(q, q.at + V3{ 0, h + tall, 0 }, .42f);
}
// v103: they land: the big one sticks fast in the ground, the small ones fly to pieces, and powder runs out over the
// ground. The rime goes at once: there is no danger any more. k: 0 .. 1 of what is seen of it; spin: how high up they
// were struck apart (0: on the ground).
// A splinter of it: four sides, a long point and a short one, no two edges alike. About 1 m long, round its middle.
const vm::Part& Splinter(int kind, bool pale = false) {   // v125 pale: as thick ice is, for the friend
    static vm::Part made[4];
    vm::Part& p = made[(kind & 1) + (pale ? 2 : 0)];
    if (!p.ix.empty()) return p;
    const int ice = art::Find("ice");
    p.mat = ice < 0 ? int(paint::kIce) : ice;
    const float w = kind & 1 ? .20f : .15f;
    const V3 top{ .04f, .62f, -.03f }, foot{ -.05f, -.38f, .04f };
    const V3 belt[4] = { { w, -.06f, .02f }, { .03f, .05f, w * .7f }, { -w * .8f, -.10f, -.02f }, { -.02f, .02f, -w * .8f } };
    constexpr float kTone[4] = { 1.f, .62f, .84f, .50f };
    for (int i = 0; i < 4; ++i)
        for (int half = 0; half < 2; ++half) {
            const V3 a = belt[i], b = belt[(i + 1) % 4], c = half ? foot : top;
            V3 n = Norm(math::Cross(b - a, c - a));
            if (math::Dot(n, a + b) < 0.f) n = n * -1.f;
            const float l = kTone[i] * (half ? .72f : 1.f) * 127.f;
            const uint32_t col = pale ? 0xB8000000u | uint32_t(l * 1.12f) << 16 | uint32_t(l * 1.52f) << 8 | uint32_t(l * 1.86f) : 0xA8000000u | uint32_t(l * .72f) << 16 | uint32_t(l * 1.08f) << 8 | uint32_t(l * 1.50f);   // (alpha: it glows a little of itself, as the icicles do)
            const auto first = uint16_t(p.v.size());
            const float u = .25f * float(i);
            p.v.push_back({ { a.x, a.y, a.z }, { n.x, n.y, n.z }, col, u, .5f });
            p.v.push_back({ { b.x, b.y, b.z }, { n.x, n.y, n.z }, col, u + .25f, .5f });
            p.v.push_back({ { c.x, c.y, c.z }, { n.x, n.y, n.z }, pale ? 0xB8D8F0FFu : 0xA890B4C8u, u + .12f, half ? 1.f : 0.f });
            p.ix.insert(p.ix.end(), { first, uint16_t(first + 1), uint16_t(first + 2) });
        }
    return p;
}
void Shatter(const Stage& s, const Shot& q) {
    const float k = std::clamp(q.k, 0.f, 1.f), up = q.spin, t = q.age, gone = Sm(1.f, .72f, k);
    if (k < .22f) IceMark(s, q, 1.f, 1.f, 1.f - Sm(0.f, .22f, k));   // (it goes to pieces at once)
    s.Flat(q.at, q.size * .8f, Of(Pic::Soft), { .45f, .75f, 1.f }, .55f * Sm(.16f, 0.f, k), 0.f, 0.f, .06f, q.ground);
    const int many = q.minor ? 1 : 4;
    if (up <= 0.f) {                                  // it shivers as it strikes, then sinks away
        const float size = q.minor ? .7f : 1.f, shiver = 5.f * std::sin(t * 60.f) * std::exp(-t * 9.f);
        s.Solid(kIcicle, q.at - V3{ 0, (.62f + .9f * Sm(.55f, 1.f, k)) * size, 0 }, vm::Mul(vm::RotZ(7.f + shiver), vm::RotY(30.f)), V3{ size, size, size } * (.55f + .45f * gone), kWhite, 2.3f);
        for (int j = 0; j < 5; ++j) {                 // snow heaped round its foot
            const float a = float(j) * 1.257f + .4f;
            s.Solid(j % 2 ? kClod1 : kClod2, q.at + V3{ std::cos(a) * .30f * size, .03f, std::sin(a) * .30f * size }, vm::RotY(80.f * float(j)), V3{ .20f, .12f, .20f } * (size * gone * Sm(0.f, .08f, k) * H(j, 21, .8f, 1.3f)), kSnow);
        }
    }
    for (int j = up > 0.f ? 0 : 1; j < std::max(2, many); ++j) {
        const One& o = kAll[j];
        const V3 from = q.at + V3{ o.x * q.size * (q.minor ? .3f : 1.f), up + .25f, o.z * q.size * (q.minor ? .3f : 1.f) };
        for (int i = 0; i < 6; ++i) {                 // six pieces of each
            const int n = j * 6 + i;
            const float a = float(i) * 1.047f + H(n, 22) * .9f, out = H(n, 23, 1.2f, 4.2f);
            const V3 p = Thrown(from + V3{ 0, .18f * float(i), 0 }, { std::cos(a) * out, H(n, 24, 1.8f, 4.6f), std::sin(a) * out }, t, 13.f, q.at.y + .04f);
            const float turn = std::min(t, .55f) * H(n, 25, 300.f, 900.f), size = H(n, 26, .22f, .60f) * gone;
            if (size > .01f && s.Sees(s.In(p), size))
                vm::BuildPart(Splinter(n), vm::Mul(s.view.at, vm::Mul(vm::Move(p.x, p.y, p.z), vm::Mul(vm::RotY(a * kDeg), vm::Mul(vm::RotX(80.f + turn), vm::Scale(size, size, size))))), s.solid);
        }
    }
    const int puffs = 5 + s.Some(11.f);
    for (int j = 0; j < puffs; ++j) {                 // powder, out along the ground and up where they struck
        const float a = float(j) * 2.4f, run = std::min(1.f, t / .50f), ease = 1.f - (1.f - run) * (1.f - run), out = q.size * (.15f + .75f * ease * H(j, 27, .7f, 1.1f));
        s.Card(q.at + V3{ std::cos(a) * out, up * (1.f - .7f * run) + .18f + .30f * ease * H(j, 28), std::sin(a) * out }, (.22f + .34f * ease) * s.thin, Stage::Burst(j), kPuff, .85f * (1.f - run), 1.f, { .turn = float(j) * 53.f });
    }
}

// v125: someone out of health, frozen until the friend has thawed them: crystals round them up to the chest, frost over all of it, their
// head free. As they thaw the crystals sink, and it drips.
void Ice(const Stage& s, const Shot& q) {
    const float left = 1.f - .72f * std::clamp(q.k, 0.f, 1.f), in = Sm(0.f, .16f, q.age), grown = in * (1.f + .10f * std::exp(-q.age * 7.f) * std::sin(q.age * 34.f));
    s.Flat(q.at, 1.55f, Of(Pic::Shade), kNight, .55f * in, 1.f, 0.f, .02f, q.ground);
    s.Flat(q.at, 1.75f, Of(Pic::Soft), { .42f, .76f, 1.f }, .50f * in * (.85f + .15f * std::sin(q.age * 2.1f)), 0.f, 0.f, .05f, q.ground);
    for (int j = 0; j < 15; ++j) {                    // two rings, the outer one lower and leaning out
        const bool outer = j >= 8;
        const float a = float(j) * (outer ? kTurn / 7.f : kTurn / 8.f) + (outer ? .35f : 0.f) + H(j, 41) * .35f, far1 = outer ? H(j, 42, .64f, .80f) : H(j, 42, .40f, .50f);
        const float tall = (outer ? H(j, 43, .70f, 1.25f) : H(j, 43, 1.45f, 2.15f)) * grown * left, wide = (outer ? 1.7f : 1.9f) * (.55f + .45f * left) * in;
        const float lean = outer ? H(j, 44, 14.f, 26.f) : H(j, 44, 2.f, 9.f);
        const V3 p = q.at + V3{ std::cos(a) * far1, .05f * tall, std::sin(a) * far1 };   // its thickest place at the ground, its foot under it
        if (tall > .02f && s.Sees(s.In(p), tall))
            vm::BuildPart(Splinter(j, true), vm::Mul(s.view.at, vm::Mul(vm::Move(p.x, p.y, p.z), vm::Mul(vm::RotY(90.f - a * kDeg), vm::Mul(vm::RotX(lean), vm::Mul(vm::RotY(57.f * float(j)), vm::Scale(wide, tall, wide)))))), s.solid);
    }
    s.Card(q.at + V3{ 0, .80f, 0 }, .95f, Of(Pic::Soft), { .62f, .86f, 1.f }, .30f * in * left, .55f, { .aspect = 1.15f, .up = true });
    for (int j = 0, n = 5 + s.Some(6.f); j < n; ++j) { // cold air sinks off it, and a glint here and there
        const float ph = Fract(q.age * .32f + H(j, 45)), a = H(j, 46) * kTurn + q.age * .2f, d = .45f + .55f * ph;
        s.Card(q.at + V3{ std::cos(a) * d, 1.25f * (1.f - ph) * left + .08f, std::sin(a) * d }, H(j, 47, .16f, .28f), Stage::Spray(j), kPuff, .26f * std::sin(kPi * ph) * in, 1.f, { .turn = float(j) * 47.f });
    }
    for (int j = 0; j < 4; ++j) {
        const float ph = Fract(q.age * .55f + float(j) * .25f), a = H(int(q.age * .55f + float(j) * .25f) * 4 + j, 48) * kTurn;
        s.Card(q.at + V3{ std::cos(a) * .55f, H(j, 49, .35f, 1.15f) * left, std::sin(a) * .55f }, .16f * std::sin(kPi * ph), Of(Pic::Glint), kWhite, .9f * in, 0.f);
    }
    if (q.k > .02f) for (int j = 0; j < 7; ++j) {     // drops, as it thaws
        const float ph = Fract(q.age * 1.5f + H(j, 50)), a = H(j, 51) * kTurn;
        s.Card(q.at + V3{ std::cos(a) * .62f, .95f * (1.f - ph * ph) * left, std::sin(a) * .62f }, .035f, Of(Pic::Soft), { .75f, .92f, 1.f }, .9f, .4f, { .aspect = 1.7f, .up = true });
    }
}

// 3. Where the lump of coal broke: glowing pieces on scorched ground, the game's own flames on them.
void Fire(const Stage& s, const Shot& q) {
    const float left = std::clamp((q.k) / .8f, 0.f, 1.f), in = Sm(0.f, .22f, q.age), on = left * in;   // k: s it still burns
    const Rect burnt = Of(Pic::Scorch), soft = Of(Pic::Soft);
    const float edge = q.size * 1.10f;
    s.Flat(q.at, edge, burnt, { .10f, .075f, .085f }, std::min(1.f, .25f + left) * in, 1.f, 25.f, .03f, q.ground);
    s.Flat(q.at, edge * .86f, burnt, { .16f, .09f, .08f }, .95f * std::min(1.f, .25f + left) * in, 1.f, 110.f, .035f, q.ground);
    s.Flat(q.at, edge * 1.05f, soft, { 1.f, .36f, .06f }, .62f * on * (.9f + .1f * std::sin(q.age * 13.f)), 0.f, 0.f, .045f, q.ground);
    if (q.age < .45f) {                               // it bursts: a ball of fire, once
        const float t = q.age / .45f;
        for (int i = 0; i < 2; ++i) s.Card(q.at + V3{ 0, .55f + .5f * t, 0 }, q.size * (.38f + .22f * t) * (i ? .8f : 1.f), Blaze(int(t * 24.f)), { 1.f, i ? .75f : .50f, i ? .35f : .15f }, 1.f - t * t, i ? 0.f : .3f, { .turn = float(i) * 80.f });
    }
    const int coals = 9 + s.Some(6.f);
    for (int j = 0; j < coals; ++j) {
        const float a = float(j) * 2.4f, out = q.size * (.10f + .78f * std::sqrt(float(j) / float(coals))), size = H(j, 1, .12f, .24f) * (1.15f - .35f * float(j) / float(coals));
        float g = 0.f;
        if (q.ground) { float of[24]; std::copy_n(q.ground, 24, of); if (!math::FloorOffset(of, a, out, g)) continue; }
        const V3 p = q.at + V3{ std::cos(a) * out, g + size * .34f, std::sin(a) * out };
        s.Solid(kEmber, p, vm::Mul(vm::RotY(77.f * float(j)), vm::RotX(19.f * float(j % 3))), size * (.55f + .45f * in), { .4f + .6f * on, .4f + .6f * on, .4f + .6f * on });
        const float tall = (1.05f + .25f * std::min(1.f, s.density)) * (1.1f - .6f * out / q.size) * H(j, 2, .85f, 1.12f) * (.35f + .65f * on);
        for (int c = 0; c < 2; ++c) {                 // one comes up as the other dies
            const float ph = Fract(q.age * .95f + H(j, 3) + .5f * float(c));
            const float w = std::pow(std::sin(kPi * ph), .55f) * on;
            const Rect flame = Flame(2 + int(ph * 17.f));
            const V3 foot = p - V3{ 0, size * .34f + .03f, 0 };
            const Stage::How up{ .up = true, .foot = true };
            s.Card(foot, tall * .62f, flame, { 1.f, .42f, .10f }, .95f * w, .40f, up);
            s.Card(foot - s.f * .01f, tall * .58f, flame, { 1.f, .66f, .25f }, w, 0.f, up);
            if (j % 2 == c) s.Card(foot - s.f * .02f, tall * .36f, flame, { 1.f, .86f, .50f }, .9f * w, 0.f, up);
        }
    }
    s.Card(q.at + V3{ 0, .6f, 0 }, q.size * 1.05f, soft, { 1.f, .38f, .08f }, .40f * on, 0.f);
    for (int j = 0, n = s.Some(18.f); j < n; ++j) {   // sparks
        const float ph = Fract(q.age * H(j, 4, .5f, .9f) + H(j, 5)), a = H(j, 6) * kTurn + ph, d = q.size * H(j, 7, .1f, .75f);
        s.Card(q.at + V3{ std::cos(a) * d, .3f + 1.8f * ph, std::sin(a) * d }, H(j, 8, .02f, .045f), soft, { 1.f, .60f, .18f }, on * std::sin(kPi * ph) * 1.2f, 0.f);
    }
    for (int j = 0, n = s.Some(4.f); j < n; ++j) {    // and smoke
        const float ph = Fract(q.age * .45f + float(j) * .25f);
        s.Card(q.at + V3{ .5f * std::sin(float(j) * 2.4f), 1.1f + 1.3f * ph, .5f * std::cos(float(j) * 2.4f) }, .40f + .45f * ph, Puff(int(ph * 20.f)), { .20f, .19f, .26f }, .40f * std::sin(kPi * ph) * on, 1.f, { .turn = float(j) * 70.f + 40.f * ph });
    }
}

void Coal(const Stage& s, const Shot& q) {
    const V3 d = Norm(q.dir);
    const float r = q.size, turn = s.Angle(d * -1.f) - 90.f;
    if (q.floor) {
        s.Shade(q.at, q.floorY, r * 2.4f);
        s.Flat({ q.at.x, q.floorY, q.at.z }, r * 4.2f, Of(Pic::Soft), { 1.f, .35f, .07f }, .34f * std::clamp(1.4f - (q.at.y - q.floorY) / 4.f, 0.f, 1.f), 0.f, 0.f, .04f);
    }
    s.Solid(kCoal, q.at, vm::Mul(vm::RotY(std::atan2(d.x, d.z) * kDeg), vm::RotX(q.age * -260.f)), r);   // (a turn below 0 rolls it ahead)
    Shed(q, .040f, .55f * s.Trail(), [&](int n, float old, V3 p) {   // smoke hangs where it flew
        s.Card(p + V3{ 0, .10f + .30f * old, 0 }, r * (.55f + .75f * old) * s.thin, Puff(2 + int(old * 17.f)), { .15f, .14f, .21f }, .50f * Sm(0.f, .15f, old) * (1.f - old), 1.f, { .turn = float(n) * 61.f + 40.f * old });
    });
    s.Card(q.at, r * 2.5f, Of(Pic::Soft), kOrange, .62f, 0.f);
    const int beat = int(q.age * 22.f);
    for (int i = 7; i >= 0; --i) {
        V3 p = q.at - d * (r * (.30f + .46f * float(i)));
        const bool front = i < 2;
        if (front) p = p - s.f * (math::Dot(p - q.at, s.f) + r * 1.34f);   // round it, also on the side he sees, whichever way it flies
        const float z = r * (1.45f - .12f * float(i));
        s.Card(p, z, Flame(9 + (beat + i * 3) % 8), { 1.f, .62f, .24f }, front ? .80f : .90f, .30f, { .turn = turn });
        s.Card(p + s.u * (.04f * float(i) * r * 2.f), z * .75f, Flame(9 + (beat + i * 3 + 4) % 8), { 1.f, .80f, .40f }, .70f, 0.f, { .turn = turn + (i % 2 ? -12.f : 12.f) });
    }
    Shed(q, .05f, .60f * s.Trail(), [&](int n, float old, V3 p) {   // sparks drop from it
        s.Card(p + V3{ H(n, 1, -.25f, .25f) * (.4f + old), H(n, 2, -.1f, .2f) - 1.1f * old * old, H(n, 3, -.25f, .25f) * (.4f + old) }, .035f, Of(Pic::Soft), { 1.f, .62f, .2f }, 1.f - old, 0.f);
    });
    s.Now(q, q.at - s.f * (r * 1.15f) + (s.u + s.r) * (r * .75f), r * .95f);
}

// 4. The hedgehog's own quills.
void Quills(const Stage& s, const Shot& q) {
    const V3 d = Norm(q.dir);
    const M34 along = vm::Mul(vm::RotY(std::atan2(d.x, d.z) * kDeg), vm::RotX(std::asin(std::clamp(d.y, -1.f, 1.f)) * kDeg));
    s.Solid(kQuills, q.at, vm::Mul(along, vm::RotZ(q.age * 420.f)), q.size / .14f, kWhite, .8f);
    if (q.floor) s.Shade(q.at, q.floorY, .34f, .65f);
    Shed(q, .016f, .14f * s.Trail(), [&](int n, float old, V3 p) {
        s.Card(p - d * .5f, (.13f + .12f * old) * s.thin, Stage::Burst(n), { 1.f, .72f, .42f }, .30f * (1.f - old), .3f, { .turn = float(n) * 50.f });
    });
    s.Now(q, q.at + d * .2f + s.u * .20f, .24f);
}
// v106: where it has rolled its quills stand in a hole they have broken in the snow, a glow under them. They shoot up, the
// middle first, and shake; at the end they go down again. The bank ends where the danger ends.
// Before it burns: a warm ring as large as the fire will be, a second one that closes in on it, and the ground going dark.
void Heat(const Stage& s, const Shot& q) {
    const float k = std::clamp(q.k, 0.f, 1.f), in = Sm(0.f, .12f, k);
    s.Flat(q.at, q.size * (.35f + .6f * k), Of(Pic::Scorch), kWhite, .75f * k, 1.f, 25.f, .03f, q.ground);
    s.Flat(q.at, q.size * 1.05f, Of(Pic::Soft), { 1.f, .38f, .10f }, .45f * in * (.4f + .6f * k), 0.f, 0.f, .04f, q.ground);
    s.Flat(q.at, q.size / kRing, Of(Pic::Warn), { 1.f, .50f, .16f }, in, .55f, 14.f * q.age, .05f, q.ground);
    s.Flat(q.at, q.size * (1.f - .85f * k) / kRing, Of(Pic::Warn), { 1.f, .84f, .42f }, .85f * in, .3f, -26.f * q.age, .06f, q.ground);
    for (int j = 0, n = s.Some(4.f + 12.f * k); j < n; ++j) {
        const float a = H(j, 41) * kTurn, d = q.size * H(j, 42, .15f, .9f), ph = Fract(q.age * 1.3f + H(j, 43));
        s.Glint(q.at + V3{ std::cos(a) * d, .08f + 1.1f * ph, std::sin(a) * d }, H(j, 44, .05f, .11f), float(j) * 50.f, std::sin(kPi * ph));
    }
}
void Patch(const Stage& s, const Shot& q) {
    const float R = q.size, t = q.age, left = q.k, up = Sm(0.f, .11f, t) * Sm(0.f, .42f, left), beat = .84f + .16f * std::sin(t * 4.2f + float(q.seed));   // k: s it still lies there
    s.Flat(q.at, R * 1.42f, Of(Pic::Shade), kNight, .80f * up, 1.f, 0.f, .02f, q.ground);
    s.Flat(q.at, R * .80f, Of(Pic::Scorch), { .13f, .05f, .06f }, up, 1.f, float(q.seed) * 40.f, .03f, q.ground);
    s.Flat(q.at, R * 1.02f, Of(Pic::Soft), { 1.f, .34f, .05f }, .95f * up * beat, 0.f, 0.f, .04f, q.ground);
    Bank(s, q, R * .79f, R * .21f, R * .25f * up, q.seed, { 1.02f * beat, .50f * beat, .26f });
    constexpr int kQuills_ = 17;
    for (int j = 0; j < kQuills_; ++j) {
        const int i = q.seed * 19 + j;
        const float at = std::sqrt((float(j) + .35f) / float(kQuills_)), a = float(j) * 2.39996f + H(q.seed, 1) * kTurn, out = R * .70f * at;   // at: 0 in the middle .. 1 at the bank
        const float since = t - .02f - .13f * at - .05f * H(i, 2), down = Sm(0.f, .26f, left - .14f * H(i, 3));
        if (since <= 0.f || down <= 0.f) continue;
        float y = 0.f;
        if (!GroundAt(q, a, out, y)) continue;
        const float spring = 1.f - std::exp(-since * 26.f) * std::cos(since * 38.f), shake = 9.f * std::exp(-since * 7.f) * std::sin(since * 52.f);
        const float tall = R * H(i, 4, .84f, 1.16f) * (1.f - .30f * at) * spring * down, wide = R * H(i, 5, .66f, .86f) * (.5f + .5f * down);
        if (tall < .02f) continue;
        s.Solid(kQuill, q.at + V3{ std::cos(a) * out, y - .03f, std::sin(a) * out },
                vm::Mul(vm::RotY(90.f - a * kDeg + H(i, 6, -14.f, 14.f)), vm::RotX(-(4.f + 50.f * at * at + H(i, 7, -6.f, 6.f) + shake))), V3{ wide, tall, wide });
    }
    if (t < .55f) {                                   // the ground breaks open: clods and powder
        for (int j = 0; j < 9; ++j) {
            const int i = q.seed * 23 + j;
            const float a = float(j) * .70f + H(i, 8), out = H(i, 9, .6f, 1.9f);
            const V3 p = Thrown(q.at + V3{ std::cos(a) * R * .5f, .05f, std::sin(a) * R * .5f }, { std::cos(a) * out, H(i, 10, 1.6f, 3.4f), std::sin(a) * out }, t, 10.f, q.at.y + .03f);
            s.Solid(j % 2 ? kClod1 : kClod2, p, vm::Mul(vm::RotY(80.f * float(j)), vm::RotX(520.f * std::min(t, .4f))), R * H(i, 11, .07f, .15f) * Sm(.55f, .38f, t), kSnow);
        }
        const float run = t / .55f, ease = 1.f - (1.f - run) * (1.f - run);
        for (int j = 0, n = 3 + s.Some(6.f); j < n; ++j) {
            const float a = float(j) * 2.4f, out = R * (.35f + .85f * ease);
            s.Card(q.at + V3{ std::cos(a) * out, .16f + .35f * ease, std::sin(a) * out }, R * (.34f + .42f * ease) * s.thin, Stage::Burst(j), kPuff, .80f * (1.f - run), 1.f, { .turn = float(j) * 53.f });
        }
    }
    for (int j = 0, n = s.Some(7.f); j < n; ++j) {    // sparks out of the hole
        const float ph = Fract(t * H(j, 12, .55f, .95f) + H(j + q.seed, 13)), a = H(j, 14) * kTurn, out = R * .5f * H(j, 15);
        s.Card(q.at + V3{ std::cos(a) * out, .08f + .75f * R * ph, std::sin(a) * out }, .022f, Of(Pic::Soft), { 1.f, .55f, .15f }, up * std::sin(kPi * ph) * 1.2f, 0.f);
    }
}

// 5. Snowballs: packed by hand, powder coming off them. Hot ones are red; one sent back trails gold.
void Ball(const Stage& s, const Shot& q) {
    const V3 d = Norm(q.dir);
    const float r = q.size;
    if (q.floor) s.Shade(q.at, q.floorY, r * (1.2f + 1.6f * std::clamp(1.f - (q.at.y - q.floorY) / 6.f, 0.f, 1.f)));
    const Dye dust = q.back ? Dye{ 1.f, .80f, .40f } : q.red ? Dye{ 1.f, .42f, .22f } : kPuff;
    // v105: the way it came, a soft streak that is widest at the ball: where it comes from is seen at a glance.
    for (int i = 0, n = 5; i < n; ++i) {
        const float t0 = std::min(q.age, .022f * float(i)), t1 = std::min(q.age, .022f * float(i + 1)), a0 = 1.f - float(i) / float(n), a1 = 1.f - float(i + 1) / float(n);
        if (t1 > t0) s.Band(Was(q, t0), Was(q, t1), r * (.55f + .30f * a0), dust, dust, .34f * a0 * s.Trail(), .34f * a1 * s.Trail(), .5f);
    }
    Shed(q, q.back ? .009f : .015f, (q.back ? .15f : .28f) * s.Trail(), [&](int n, float old, V3 p) {   // powder off it, left behind in the air
        s.Card(p + V3{ H(n, 1, -.09f, .09f), H(n, 2, -.09f, .09f) - .12f * old, H(n, 3, -.09f, .09f) }, r * (.55f + .75f * old) * H(n, 7, .75f, 1.25f), Stage::Burst(n), dust, .50f * Sm(0.f, .1f, old) * (1.f - old), q.back ? 0.f : 1.f, { .turn = float(n) * 67.f });
    });
    Shed(q, .060f, .42f * s.Trail(), [&](int n, float old, V3 p) {   // and crumbs, which fall
        const float z = r * H(n, 11, .09f, .19f) * (1.f - old), t = old * .42f;
        s.Solid(n % 2 ? kClod1 : kClod2, p + V3{ H(n, 12, -.5f, .5f) * t, H(n, 13, .1f, .8f) * t - 4.f * t * t, H(n, 14, -.5f, .5f) * t } + q.dir * (.35f * t), vm::Mul(vm::RotY(float(n) * 67.f), vm::RotX(600.f * t)), z, kDusk);
    });
    // It turns about a line of its own, not just over its front. By night it is no whiter than the snow it was made of.
    const float spin = 250.f + 40.f * float(q.seed % 4);
    s.Solid(q.red ? kBallRed : q.seed % 2 ? kBall1 : kBall2, q.at,
            vm::Mul(vm::RotY(std::atan2(d.x, d.z) * kDeg + 25.f * float(q.seed % 3 - 1)), vm::Mul(vm::RotX(q.age * -spin), vm::RotZ(70.f * float(q.seed % 5) + 60.f * q.age))), r * (q.red ? .98f : 1.05f), q.back ? kSnow : q.red ? kWhite : kDusk);
    if (q.red) s.Card(q.at, r * 2.3f, Of(Pic::Soft), { 1.f, .25f, .08f }, .42f, 0.f);
    if (q.back) {
        s.Card(q.at, r * 2.6f, Of(Pic::Soft), { 1.f, .60f, .15f }, .60f, 0.f);
        Shed(q, .030f, .20f * s.Trail(), [&](int n, float old, V3 p) { s.Glint(p + V3{ H(n, 4, -.12f, .12f), H(n, 5, -.12f, .12f) - .3f * old, H(n, 6, -.12f, .12f) }, .17f * (1.f - .7f * old), float(n) * 20.f, 1.f - old); });
    }
    s.Now(q, q.at - s.f * (r * 1.1f) + (s.u + s.r) * (r * .75f), r * 1.25f);
}
void Roll(const Stage& s, const Shot& q) {
    V3 d = Norm(q.dir);
    const float r = q.size, y = q.at.y - r;
    const V3 side{ d.z, 0, -d.x };
    s.Shade(q.at, y, r * 1.5f, .95f);
    // Where it has been: a dark furrow with a little bank on each side. Its places stay where they are.
    for (int i = 0; i < q.paths; ++i) {
        const V3& p = q.path[i];                      // on the ground
        const float back = math::Len(p - V3{ q.at.x, y, q.at.z }), old = std::clamp(back / 4.2f, 0.f, 1.f), w = r * (1.f - .55f * old);
        if (back < r * .3f) continue;
        s.Flat(p, w * .62f, Of(Pic::Shade), { .02f, .05f, .14f }, .42f * (1.f - old), 1.f, 0.f, .025f);
        const int n = int(std::floor(p.x * 7.f)) + int(std::floor(p.z * 7.f)) * 31;
        for (int e = 0; e < 4; ++e) {
            const float across = (e & 1 ? 1.f : -1.f) * w * H(n + e, 1, .68f, .82f), along = (e & 2 ? .11f : -.11f);
            s.Solid(e % 2 ? kClod1 : kClod2, p + side * across + d * along + V3{ 0, .01f, 0 }, vm::RotY(360.f * H(n + e, 2)), V3{ .17f, .085f, .17f } * (H(n + e, 3, .8f, 1.3f) * (r / .9f + .3f) * (1.f - .75f * old)), { 1.17f, 1.08f, .98f });
        }
    }
    const float speed = math::Len(q.dir), grown = std::max(.1f, r - .45f) + .45f;
    const float turned = speed / .30f * std::log(grown / .45f) * kDeg;   // it grows by .30 m a second: so much of a turn it has made
    s.Solid(kRoll, q.at, vm::Mul(vm::RotY(std::atan2(d.x, d.z) * kDeg), vm::RotX(-turned)), r, kSnow);
    for (int i = 0, n = s.Some(12.f); i < n; ++i) {   // the snow it pushes
        const float a = (float(i) + .5f) / float(n) * 2.f - 1.f, ph = Fract(q.age * 2.4f + H(i, 1));
        const V3 p = q.at + side * (a * r) + d * (r * (.55f - .4f * std::fabs(a)));
        s.Card({ p.x, y + r * .18f + .14f * ph, p.z }, r * (.34f + .22f * ph), Stage::Burst(i), kPuff, .85f * std::sin(kPi * ph), 1.f, { .turn = float(i) * 47.f });
    }
    for (int i = 0, n = s.Some(6.f); i < n; ++i) {
        const V3 p = q.at - d * (r * (.9f + .55f * float(i)));
        s.Card({ p.x, y + r * .30f, p.z }, r * (.55f - .05f * float(i)), Puff((int(q.age * 14.f) + i * 3) % 20), kPuff, .42f * (1.f - float(i) / 8.f), 1.f, { .turn = float(i) * 47.f });
    }
    s.Now(q, q.at - s.f * (r * .6f) + s.u * (r * .95f), r * .45f + .12f);
}

// 6. Leaving and arriving: the star portal of the game's exits opens on the ground, snow and stars turn up out of it.
void Portal(const Stage& s, const Shot& q) {
    const float rad = q.size, a = std::clamp(q.k, 0.f, 1.f), turn = q.age * 40.f;
    s.Flat(q.at, rad * 1.75f, Of(Pic::Soft), { .20f, .50f, 1.f }, .50f * a, 0.f, 0.f, .02f);
    s.Flat(q.at, rad * 1.10f, Of(Pic::Portal), { .95f, 1.f, 1.f }, a, 1.f, turn, .04f);
    s.Flat(q.at, rad * 1.10f, Of(Pic::Portal), { .30f, .45f, .80f }, .22f * a * (1.f + .4f * std::sin(q.age * 7.f)), 0.f, turn, .045f);
    // v106: it is a hole: the snow stands round it, runs round with it and is lit out of it, and stars come up through it.
    Bank(s, q, rad * 1.03f, .10f + .12f * rad, (.07f + .10f * rad) * Sm(0.f, .5f, a), 3, { .62f, .96f, 1.40f }, -q.age * .16f);
    for (int j = 0, m = 7; j < m; ++j) {
        const float w = Fract(float(j) / float(m) + q.age * .30f), b = w * 8.f + float(j) * 2.4f, out = rad * (.62f - .30f * w), z = (.06f + .05f * rad) * Sm(0.f, .15f, w) * Sm(1.f, .75f, w) * a;
        s.Solid(kStar3, q.at + V3{ std::cos(b) * out, -.05f + w * (.85f + .55f * rad), std::sin(b) * out }, vm::Mul(vm::RotY(170.f * q.age + 60.f * float(j)), vm::RotZ(18.f * std::sin(q.age * 3.f + float(j)))), z, { 1.15f, 1.10f, 1.05f });
        if (j < 5) s.Solid(j % 2 ? kClod1 : kClod2, q.at + V3{ std::cos(-b * .7f) * rad * 1.05f, .10f + .22f * H(j, 3), std::sin(-b * .7f) * rad * 1.05f }, vm::RotX(300.f * q.age), (.03f + .035f * rad) * a, kSnow);
    }
    s.Card(q.at + V3{ 0, 1.45f, 0 }, rad * .92f, Of(Pic::Soft), { .22f, .52f, 1.f }, .28f * a, 0.f, { .aspect = 1.9f, .up = true });
    const int n = std::max(12, s.Some(48.f));
    const float high = .75f + .55f * rad;             // v103: about its feet and knees; what arrives is seen
    for (int j = 0; j < n; ++j) {
        const float w = Fract(float(j) / float(n) + q.age * .45f), b = w * 11.f + float(j % 2) * kPi + H(j, 1, -.25f, .25f), out = rad * (.98f - .52f * w), show = a * Sm(0.f, .08f, w) * Sm(1.f, .86f, w);
        const V3 p = q.at + V3{ std::cos(b) * out, .10f + w * high + H(j, 2, -.1f, .1f), std::sin(b) * out };
        if (j % 3 == 0) s.Card(p, .34f * (1 - .45f * w), Stage::Burst(j), { .72f, .86f, 1.f }, .60f * (1 - .6f * w) * show, 1.f, { .turn = float(j) * 41.f });
        else if (j % 3 == 1) s.Card(p, .125f * (1 - .3f * w), Of(j % 2 ? Pic::FlakeA : Pic::FlakeB), { .90f, .97f, 1.f }, .95f * show, 1.f, { .turn = float(j) * 29.f + 90.f * q.age });
        else s.Card(p, .21f * (1 - .25f * w), Of(Pic::Glint), j % 2 ? Dye{ 1.f, .88f, .50f } : Dye{ .75f, .90f, 1.f }, .95f * show * (.72f + .28f * std::sin(q.age * 9.f + float(j))), .25f, { .turn = float(j) * 17.f });
    }
}

// 7. The raven: rime where it comes down, its own shadow over it. The feathers and the snow it loses are pieces of their
// own (shooter.cpp StepBirds): they hang in the air where it lost them.
void Rime(const Stage& s, const Shot& q) {            // v106: ice comes up in a ring; as the raven comes down (minor) it is all there and trembles
    const float grown = q.minor ? 1.f : Sm(0.f, .75f, q.k), beat = .5f + .5f * std::cos(18.f * q.k);
    s.Flat(q.at, q.size / kRing, Of(Pic::Rime), { .80f, .93f, 1.f }, .90f - .36f * grown, 1.f, 12.f, .05f, q.ground);
    s.Flat(q.at, q.size * 1.1f, Of(Pic::Soft), { .14f, .38f, .85f }, (.20f + .22f * beat) * (.5f + .5f * grown), 0.f, 0.f, .055f, q.ground);
    Crystals(s, q, q.size, grown, .26f * (q.minor ? 1.f + .06f * beat : 1.f), 2);
}
void Beak(const Stage& s, const Shot& q) {            // before its beak, on the side he sees
    const V3 to = s.eye - q.at;
    s.Now(q, q.at + V3{ 0, .22f, 0 } + Norm(to) * std::min(1.05f, .45f * math::Len(to)), .27f);
}

// v103: a snowball where it meets something: a puff, lumps thrown off the way it came from, and snow that stays stuck
// there for a moment. dir: straight away from what it met; none: it met him, so nothing before his eyes and nothing stuck.
void Splat(const Stage& s, const Shot& q) {
    const bool stuck = math::Len(q.dir) > .5f;
    const V3 n = stuck ? Norm(q.dir) : V3{ 0, 1, 0 };
    const V3 side = Norm(math::Cross(std::fabs(n.y) > .9f ? V3{ 1, 0, 0 } : V3{ 0, 1, 0 }, n), { 1, 0, 0 }), over = math::Cross(side, n);
    const float r = q.size, t = q.age, run = std::min(1.f, t / .38f), ease = 1.f - (1.f - run) * (1.f - run), gone = Sm(1.f, .8f, q.k);
    if (stuck && !q.minor) {
        const M34 lie{ { { side.x, n.x, over.x, 0 }, { side.y, n.y, over.y, 0 }, { side.z, n.z, over.z, 0 } } };
        for (int j = 0; j < 5; ++j) {
            const float a = float(j) * 1.4f + H(q.seed, 31) * kTurn, out = j ? r * H(q.seed + j, 32, .45f, .95f) : 0.f, z = r * (j ? H(q.seed + j, 33, .28f, .48f) : .80f) * Sm(0.f, .06f, t) * gone;
            s.Solid(j % 2 ? kClod1 : kClod2, q.at + side * (std::cos(a) * out) + over * (std::sin(a) * out) - V3{ 0, (std::fabs(n.y) > .7f ? 0.f : .25f * r * q.k), 0 }, vm::Mul(lie, vm::RotY(97.f * float(j + q.seed))), V3{ z, z * .38f, z }, kSnow);
        }
    }
    if (stuck) for (int j = 0; j < 2; ++j)
        s.Card(q.at + n * (.10f + .15f * ease), r * (1.0f + 1.3f * ease) * (j ? .7f : 1.f), Stage::Burst(j + q.seed), kPuff, .95f * (1.f - run), 1.f, { .turn = float(q.seed) * 67.f + 80.f * float(j) });
    const int lumps = q.minor ? 3 : 5 + s.Some(5.f);
    for (int j = 0; j < lumps; ++j) {
        const int i = q.seed * 7 + j;
        const float a = float(j) * 2.4f + H(q.seed, 34), out = H(i, 35, .8f, 2.6f);
        const V3 v = n * H(i, 36, .8f, 2.6f) + side * (std::cos(a) * out) + over * (std::sin(a) * out) + V3{ 0, 1.f, 0 };
        const float z = r * H(i, 37, .10f, .27f) * Sm(.60f, .35f, t);
        if (z > .004f) s.Solid(j % 2 ? kClod1 : kClod2, q.at + n * .05f + v * t - V3{ 0, 4.5f * t * t, 0 }, vm::Mul(vm::RotY(60.f * float(j)), vm::RotX(500.f * t)), z, kSnow);
    }
    for (int j = 0, m = s.Some(6.f); j < m; ++j) {
        const float a = float(j) * 1.05f + H(q.seed, 38) * kTurn;
        s.Card(q.at + (side * std::cos(a) + over * std::sin(a)) * (r * (.5f + 1.6f * ease)) + n * .12f, r * (.45f + .55f * ease) * s.thin, Stage::Burst(j), kPuff, .60f * (1.f - run), 1.f, { .turn = float(j) * 71.f });
    }
}

// 8. The two marks.
void MarkBlue(const Stage& s, const Shot& q) {
    const float turn = 6.f + 11.f * std::sin(q.age * 3.f);
    s.Card(q.at, q.size * 1.55f, Of(Pic::Soft), { .10f, .36f, 1.f }, .50f + .08f * std::sin(q.age * 7.f), 0.f, { .hard = true });
    // v106: cut out of ice: it turns to one side and the other, and the light runs over its edges.
    s.Solid(kFlake3, q.at, vm::Mul(s.Facing(34.f * std::sin(q.age * 2.1f)), vm::RotZ(turn)), V3{ q.size, q.size, q.size * 1.25f }, { 1.12f, 1.10f, 1.05f }, 1.1f);
    s.Card(q.at - s.f * (q.size * .3f) + s.r * (q.size * .30f * std::sin(q.age * 2.1f)) + s.u * (q.size * .34f), q.size * .30f, Of(Pic::Glint), { .85f, .96f, 1.f }, .45f + .35f * std::sin(q.age * 5.f), 0.f, { .turn = 12.f, .hard = true });
}
void MarkGold(const Stage& s, const Shot& q) {
    const float z = q.size, swing = 11.f * std::sin(q.age * 5.f) + 3.f * std::sin(q.age * 10.f);
    s.Card(q.at + s.f * .3f, z * 1.7f, Of(Pic::Soft), { 1.f, .42f, .06f }, .52f + .08f * std::sin(q.age * 7.f), 0.f, { .hard = true });
    s.Solid(kBauble, q.at, vm::Mul(s.Facing(), vm::Mul(vm::Move(0, .95f * z, 0), vm::Mul(vm::RotZ(swing), vm::Move(0, -.95f * z, 0)))), z);
    s.Card(q.at - s.f * z - s.r * (z * .28f) + s.u * (z * .36f), z * .34f, Of(Pic::Glint), { 1.f, .95f, .75f }, .6f + .3f * std::sin(q.age * 6.f), 0.f, { .turn = 10.f, .hard = true });
}

#include "shooter/shot_fx.inc"

} // namespace

void Soft::Finish() {
    std::stable_sort(cards.begin(), cards.end(), [](const Card& a, const Card& b) { return a.z > b.z; });
    ix.reserve(ix.size() + cards.size() * 6);
    for (const Card& c : cards) for (int k : { 0, 1, 2, 0, 2, 3 }) ix.push_back(uint16_t(c.first + uint32_t(k)));
    cards.clear();
}

View ViewFrom(const V3& eye, float yaw, float pitch) {
    View v;
    v.at = vm::Mul(vm::RotX(-pitch), vm::Mul(vm::RotY(-yaw), vm::Move(-eye.x, -eye.y, -eye.z)));
    return v;
}

void Build(const Shot& q, const View& view, float density, vm::Drawn& solid, Soft& soft) {
    const Stage s(view, density, solid, soft);
    switch (q.is) {
    case Is::Wave: Wave(s, q); break;
    case Is::Icicles: Icicles(s, q); break;
    case Is::Fire: Fire(s, q); break;
    case Is::Coal: Coal(s, q); break;
    case Is::Quills: Quills(s, q); break;
    case Is::Patch: Patch(s, q); break;
    case Is::Ball: Ball(s, q); break;
    case Is::Roll: Roll(s, q); break;
    case Is::Portal: Portal(s, q); break;
    case Is::Rime: Rime(s, q); break;
    case Is::RavenShade: s.Flat(q.at, q.size, Of(Pic::Raven), kWhite, .92f, 1.f, -std::atan2(q.dir.x, q.dir.z) * kDeg, .07f); break;
    case Is::Beak: Beak(s, q); break;
    case Is::MarkBlue: MarkBlue(s, q); break;
    case Is::MarkGold: MarkGold(s, q); break;
    case Is::Shatter: Shatter(s, q); break;
    case Is::Splat: Splat(s, q); break;
    case Is::Flash: Flash(s, q); break;
    case Is::Trail: Trail(s, q); break;
    case Is::Dent: Dent(s, q); break;
    case Is::Met: Met(s, q); break;
    case Is::Bits: Bits(s, q); break;
    case Is::Skid: Skid(s, q); break;
    case Is::Speed: Speed(s, q); break;
    case Is::Clash: Clash(s, q); break;
    case Is::Heat: Heat(s, q); break;
    case Is::Ice: Ice(s, q); break;
    case Is::Count: break;
    case Is::Spark: s.Glint(q.at, q.size * 1.6f, q.spin, 1.f - q.k * q.k); break;
    case Is::Snow:
        s.Card(q.at, q.size * (1.6f + 1.8f * q.k), Stage::Burst(q.seed), kPuff, .85f * (1.f - q.k), 1.f, { .turn = float(q.seed) * 67.f });
        if (q.seed % 3 == 0 && q.size > .06f) s.Solid(q.seed % 2 ? kClod1 : kClod2, q.at, vm::Mul(vm::RotZ(q.spin), vm::RotX(q.age * 300.f)), q.size * .7f * (1.f - q.k * q.k), kSnow);
        break;
    case Is::Crystal: s.Card(q.at, q.size * 1.2f, Of(q.seed % 2 ? Pic::FlakeA : Pic::FlakeB), { .85f, .95f, 1.f }, 1.f - q.k * q.k, 1.f, { .turn = q.spin + q.age * 200.f }); break;
    case Is::Feather: s.Card(q.at, q.size * 1.9f, Of(Pic::Feather), kWhite, Sm(0.f, .06f, q.k) * Sm(1.f, .6f, q.k), 1.f, { .turn = q.spin + 34.f * std::sin(q.age * 5.f + float(q.seed)) + q.age * 60.f }); break;
    }
}

} // namespace scit::shooter::afx
