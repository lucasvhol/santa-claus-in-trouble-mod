// v105 Blizzard: Santa's legs in a slide, built anew every frame (included by view_mesh.cpp).
//
// The boots are the game's own, cut from his model (arms::Boot) and drawn with his own picture. His trousers there are only
// a hand's breadth long, hidden under the coat; between boot and hip they are made here, as a leg with a knee, and laid
// on the very piece of his picture his trousers have: the creases over the boot are the painted ones.
namespace leg1 {
using arm2::V3; using arm2::Dot; using arm2::Cross; using arm2::Len; using arm2::Unit;

struct Pose { V3 hip, ankle, pole; float toe, out, roll; };   // view space; degrees: toes up, turned out, tipped over
constexpr float kBig = 1.5f * 0.66f;                          // the game draws him 1.5 times as large; beside a weapon less
constexpr float kPart = 0.46f;                                // the length of thigh and shin
// 0 right, 1 left. He slides on his back: his left leg nearly straight, the right one drawn up a little.
constexpr Pose kSlide[2] = { { { .02f, -.63f, .05f }, { -.055f, -.375f, .82f }, { .5f, .7f, 0.f }, 60.f, 3.f, -7.f },
                             { { -.24f, -.62f, .05f }, { -.355f, -.405f, .97f }, { -.5f, .6f, 0.f }, 64.f, -8.f, 10.f } };

inline V3 Way(const M34& m, V3 d) { return { m.r[0][0] * d.x + m.r[0][1] * d.y + m.r[0][2] * d.z, m.r[1][0] * d.x + m.r[1][1] * d.y + m.r[1][2] * d.z, m.r[2][0] * d.x + m.r[2][1] * d.y + m.r[2][2] * d.z }; }
inline M34 Foot(const Pose& q) { return Mul(Move(q.ankle.x, q.ankle.y, q.ankle.z), Mul(RotY(q.out), Mul(RotX(q.toe), RotZ(q.roll)))); }

inline void Trousers(int side, const Pose& q, Part& p) {
    const M34 foot = Foot(q);
    const V3 shaft = Way(foot, { 0, 1, 0 }), outer = Way(foot, { side ? -1.f : 1.f, 0, 0 });
    V3 front = Way(foot, { 0, 0, 1 });
    const V3 start = q.ankle + shaft * (.055f * kBig);
    // The knee: where thigh and shin meet, on the side it is drawn to.
    V3 n = q.ankle - q.hip;
    const float d = std::min(Len(n), 2.f * kPart * .995f);
    n = Unit(n);
    const V3 up = q.pole - n * Dot(q.pole, n);
    const V3 knee = q.hip + n * (d * .5f) + Unit(up) * std::sqrt(std::max(0.f, kPart * kPart - d * d * .25f));
    // The line through the middle: out of the boot the way its shaft points, along the shin, round the knee, to the hip.
    constexpr int kRings = 26, kAround = 24;
    V3 mid[kRings];
    const auto bez = [](float t, V3 a, V3 b, V3 c) { return a * ((1.f - t) * (1.f - t)) + b * (2.f * t * (1.f - t)) + c * (t * t); };
    const V3 k1 = knee + (q.ankle - knee) * .30f, k2 = knee + (q.hip - knee) * .30f, st = start + shaft * (.07f * kBig);
    int c = 0;
    for (int i = 0; i < 6; ++i) mid[c++] = bez(float(i) / 6.f, start, st, st + (k1 - st) * .35f);
    const V3 e = mid[c - 1];
    for (int i = 1; i < 7; ++i) mid[c++] = e + (k1 - e) * (float(i) / 7.f);
    for (int i = 0; i < 8; ++i) mid[c++] = bez(float(i) / 8.f, k1, knee, k2);
    for (int i = 0; i < 6; ++i) mid[c++] = k2 + (q.hip - k2) * (float(i) / 5.f);
    float along[kRings] = {};
    for (int i = 1; i < kRings; ++i) along[i] = along[i - 1] + Len(mid[i] - mid[i - 1]);
    std::vector<V3> at(size_t(kRings) * (kAround + 1));
    p.v.resize(at.size());
    for (int i = 0; i < kRings; ++i) {
        const V3 t = Unit(mid[std::min(kRings - 1, i + 1)] - mid[std::max(0, i - 1)]);
        front = Unit(front - t * Dot(front, t));
        V3 out = Cross(t, front);
        if (Dot(out, outer) < 0.f) out = out * -1.f;
        const float w = along[i] / along[kRings - 1];
        const auto roll = [w](float where, float wide) { return std::exp(-(w - where) * (w - where) / (wide * wide)); };
        const float r = kBig * (.086f + .026f * std::min(1.f, w / .30f) + .040f * std::max(0.f, w - .25f) / .75f) * (1.f + .10f * roll(.085f, .035f) + .06f * roll(.19f, .04f));
        for (int j = 0; j <= kAround; ++j) {
            // His picture has the front of the leg in one piece and its back in another; the seam is outside, behind.
            const float deg = 107.f - 360.f * float(j % kAround) / float(kAround), th = deg * kPi / 180.f, turn = 107.f - 360.f * float(j) / float(kAround);
            const float rr = r * (1.f + .02f * std::sin(3.f * th + w * 23.f) + .015f * std::sin(2.f * th - w * 40.f));
            at[size_t(i * (kAround + 1) + j)] = mid[i] + (front * std::cos(th) + out * std::sin(th)) * rr;
            const auto part = [turn](float a, float b, float u, float v) { return u + (v - u) * std::clamp((a - turn) / (a - b), 0.f, 1.f); };
            Vtx& o = p.v[size_t(i * (kAround + 1) + j)];
            o.u = turn > 0.f ? part(107.f, 0.f, .396f, .535f) : turn > -85.f ? part(0.f, -85.f, .535f, .652f) : part(-85.f, -253.f, .652f, .846f);
            o.v = .703f - .135f * std::pow(w, .8f);
            o.c = 0xFFB4848Cu;                         // (his sleeves beside it are a little brighter than the picture)
        }
    }
    for (int i = 0; i < kRings; ++i)
        for (int j = 0; j <= kAround; ++j) {
            const auto P = [&](int a, int b) { return at[size_t(std::clamp(a, 0, kRings - 1) * (kAround + 1) + (b + kAround) % kAround)]; };
            V3 m = Unit(Cross(P(i, j + 1) - P(i, j - 1), P(i + 1, j) - P(i - 1, j)));
            if (Dot(m, P(i, j) - mid[i]) < 0.f) m = m * -1.f;
            Vtx& o = p.v[size_t(i * (kAround + 1) + j)];
            const V3 a = P(i, j);
            o.p[0] = a.x; o.p[1] = a.y; o.p[2] = a.z; o.n[0] = m.x; o.n[1] = m.y; o.n[2] = m.z;
        }
    for (int i = 0; i + 1 < kRings; ++i)
        for (int j = 0; j < kAround; ++j) {
            const uint16_t a = uint16_t(i * (kAround + 1) + j), b = uint16_t(a + 1), f = uint16_t(a + kAround + 1), g = uint16_t(f + 1);
            for (uint16_t x : side ? std::array<uint16_t, 6>{ a, b, f, b, g, f } : std::array<uint16_t, 6>{ a, f, b, b, f, g }) p.ix.push_back(x);
        }
}
// Both legs for a slide that is `in` (0 .. 1) under way.
inline void Make(const arms::Arm* const boots[2], float in, float time, std::vector<Part>& to) {
    for (int side = 0; side < 2; ++side) {
        if (!boots[side]) continue;
        Pose q = kSlide[side];
        // From under him to the front as he goes down, heels first; then every stone goes through them.
        const float off = 1.f - in, shake = std::sin(time * (side ? 47.f : 41.f)) * .0035f * in;
        q.ankle = q.ankle + V3{ 0.f, -.42f * off + shake, -.42f * off };
        q.hip.y -= .10f * off;
        q.toe += -26.f * off + shake * 420.f;
        Part boot;
        boot.mat = paint::kSanta;
        const M34 m = Foot(q);
        for (const arms::ArmVert& a : boots[side]->v) {
            const V3 v = Way(m, { a.p[0] * kBig, a.p[1] * kBig, a.p[2] * kBig }) + q.ankle, n = Way(m, { a.n[0], a.n[1], a.n[2] });
            Vtx o{};
            o.p[0] = v.x; o.p[1] = v.y; o.p[2] = v.z; o.n[0] = n.x; o.n[1] = n.y; o.n[2] = n.z; o.c = 0xFF808080u; o.u = a.u; o.v = a.v;
            boot.v.push_back(o);
        }
        boot.ix = boots[side]->ix;
        Part cloth;
        cloth.mat = paint::kSanta;
        Trousers(side, q, cloth);
        to.push_back(std::move(boot));
        to.push_back(std::move(cloth));
    }
}
} // namespace leg1
