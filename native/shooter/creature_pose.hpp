#pragma once
// v117: movements the game has no clip for: the raven that rears up before it stoops, folds its wings and spreads them
// again; the snowman that leans back and heaves (it has no arms, only an idle loop and a jump). The game's own clip goes on
// underneath; these are turns of single bones on top of it, put on a copy of the bones just before each draw
// (rendering/creature_skin.cpp). Pure; checked in TestPose, drawn by scit_creature_view.
//
// Bones as the game's shader has them: skin matrices (posed x inverse unposed), so an unposed model is all identity and
// a bone's turn against its parent is a turn about its unposed joint. Model space: ahead -Z, left +X, up +Y.
#include "anim/foot_fit_math.hpp"
#include "anim/santa_skin.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace scit::shooter::pose {
using Mat = anim::skin::Bone34;
using P3 = std::array<float, 3>;
using Quat = std::array<float, 4>;   // x y z w
constexpr float kRad = 0.01745329f;

inline float Ease(float a, float b, float x) { const float k = std::clamp((x - a) / (b - a), 0.f, 1.f); return k * k * (3.f - 2.f * k); }
inline Quat About(int axis, float deg) { Quat q{ 0.f, 0.f, 0.f, std::cos(deg * kRad * 0.5f) }; q[size_t(axis)] = std::sin(deg * kRad * 0.5f); return q; }
inline Quat Mul(const Quat& a, const Quat& b) {   // first b, then a
    return { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
             a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] };
}
inline Quat Blend(const Quat& a, Quat b, float w) {
    const float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    Quat q{};
    float l = 0.f;
    for (size_t i = 0; i < 4; ++i) { q[i] = a[i] * (1.f - w) + (d < 0.f ? -b[i] : b[i]) * w; l += q[i] * q[i]; }
    l = 1.f / std::sqrt(std::max(1e-9f, l));
    for (float& f : q) f *= l;
    return q;
}
using Rot = std::array<std::array<float, 3>, 3>;
inline Rot ToRot(const Quat& q) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    return { { { 1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w) }, { 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w) }, { 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y) } } };
}
inline Quat FromRot(const Rot& r) {
    const float t = r[0][0] + r[1][1] + r[2][2];
    Quat q{};
    if (t > 0.f) { const float s = std::sqrt(t + 1.f) * 2.f; q = { (r[2][1] - r[1][2]) / s, (r[0][2] - r[2][0]) / s, (r[1][0] - r[0][1]) / s, s * 0.25f }; }
    else {
        const size_t i = r[0][0] > r[1][1] ? (r[0][0] > r[2][2] ? 0u : 2u) : (r[1][1] > r[2][2] ? 1u : 2u), j = (i + 1) % 3, k = (i + 2) % 3;
        const float s = std::sqrt(std::max(1e-9f, 1.f + r[i][i] - r[j][j] - r[k][k])) * 2.f;
        q[i] = s * 0.25f; q[j] = (r[j][i] + r[i][j]) / s; q[k] = (r[k][i] + r[i][k]) / s; q[3] = (r[k][j] - r[j][k]) / s;
    }
    return Blend(q, q, 0.f);
}
inline P3 Apply(const Mat& m, const P3& p) {
    P3 o{};
    for (size_t c = 0; c < 3; ++c) o[c] = m.r[c][0] * p[0] + m.r[c][1] * p[1] + m.r[c][2] * p[2] + m.r[c][3];
    return o;
}
inline Mat Times(const Mat& a, const Mat& b) {
    Mat o{};
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 4; ++j) o.r[i][j] = a.r[i][0] * b.r[0][j] + a.r[i][1] * b.r[1][j] + a.r[i][2] * b.r[2][j] + (j == 3 ? a.r[i][3] : 0.f);
    return o;
}
inline float ScaleOf(const Mat& m) { return std::sqrt(m.r[0][0] * m.r[0][0] + m.r[1][0] * m.r[1][0] + m.r[2][0] * m.r[2][0]); }
inline Mat Inverse(const Mat& m) {      // a turn, an even scale and a place
    const float s = ScaleOf(m), k = 1.f / std::max(1e-9f, s * s);
    Mat o{};
    for (int i = 0; i < 3; ++i) { for (int j = 0; j < 3; ++j) o.r[i][j] = m.r[j][i] * k; }
    for (int i = 0; i < 3; ++i) o.r[i][3] = -(o.r[i][0] * m.r[0][3] + o.r[i][1] * m.r[1][3] + o.r[i][2] * m.r[2][3]);
    return o;
}
// `turn` (x `scale`) about `at`, which goes to `to`.
inline Mat TurnAt(const Rot& turn, const P3& scale, const P3& at, const P3& to) {
    Mat o{};
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < 3; ++j) o.r[i][j] = turn[i][j] * scale[j];
        o.r[i][3] = to[i] - (o.r[i][0] * at[0] + o.r[i][1] * at[1] + o.r[i][2] * at[2]);
    }
    return o;
}

struct Rig { std::vector<int> parent; std::vector<P3> joint; };   // of the unposed model; a parent comes before its children
constexpr int kSnowmanBones = 11, kRavenBones = 29;

// Is this `count` bones of `rig`: turns with one scale, each joint where its parent has it.
inline bool Fits(const std::vector<Mat>& m, const Rig& rig) {
    if (m.size() != rig.parent.size() || m.empty()) return false;
    float far_ = 0.f;
    for (const P3& j : rig.joint) far_ = std::max({ far_, std::fabs(j[0]), std::fabs(j[1]), std::fabs(j[2]) });
    for (size_t i = 0; i < m.size(); ++i) {
        const float s = ScaleOf(m[i]);
        if (!(s > 0.4f && s < 2.5f)) return false;
        float n1 = 0.f, dot = 0.f;
        for (int k = 0; k < 3; ++k) { n1 += m[i].r[k][1] * m[i].r[k][1]; dot += m[i].r[k][0] * m[i].r[k][1]; }
        if (std::fabs(std::sqrt(n1) - s) > 0.06f * s || std::fabs(dot) > 0.06f * s * s) return false;
        if (rig.parent[i] < 0) continue;
        const P3 a = Apply(m[i], rig.joint[i]), b = Apply(m[size_t(rig.parent[i])], rig.joint[i]);
        for (size_t k = 0; k < 3; ++k) if (std::fabs(a[k] - b[k]) > 0.25f * far_) return false;
    }
    return true;
}

// ---- what is asked of a bone ----
struct Bone { float weight = 0.f; Quat to{ 0, 0, 0, 1 }; Quat plus{ 0, 0, 0, 1 }; float place = 0.f; P3 at{}; };   // its own turn becomes `to` by `weight`; then `plus` on top; its joint goes to `at` by `place` (v118)
struct Ask { std::vector<Bone> bone; Quat body{ 0, 0, 0, 1 }; P3 about{}, scale{ 1, 1, 1 }; };
inline void Put(std::vector<Mat>& m, const Rig& rig, const Ask& a) {
    std::vector<Mat> own(m.size());
    for (size_t i = 0; i < m.size(); ++i) own[i] = rig.parent[i] < 0 ? m[i] : Times(Inverse(m[size_t(rig.parent[i])]), m[i]);
    const Mat body = TurnAt(ToRot(a.body), a.scale, a.about, a.about);
    for (size_t i = 0; i < m.size(); ++i) {
        const Bone& b = a.bone[i];
        const float s = ScaleOf(own[i]);
        Rot r{};
        for (int x = 0; x < 3; ++x) for (int y = 0; y < 3; ++y) r[size_t(x)][size_t(y)] = own[i].r[x][y] / s;
        Quat q = FromRot(r);
        if (b.weight > 0.f) q = Blend(q, b.to, b.weight);
        q = Mul(b.plus, q);
        P3 at = Apply(own[i], rig.joint[i]);
        for (size_t k = 0; k < 3; ++k) at[k] += (b.at[k] - at[k]) * b.place;
        const Mat rel = TurnAt(ToRot(q), { s, s, s }, rig.joint[i], at);
        m[i] = Times(rig.parent[i] < 0 ? body : m[size_t(rig.parent[i])], rel);
    }
}

// ---- the raven ----
// All 0: as the game has it. `rear` it rears up with its wings high (it is about to stoop), `beat` -1 .. 1 where the big
// beats of that are, `tuck` wings folded back, `wide` wings spread and still (it pulls up); `pitch` nose up, `roll` to its right, degrees.
struct Raven { float rear = 0.f, beat = 0.f, tuck = 0.f, wide = 0.f, pitch = 0.f, roll = 0.f; };
inline Ask AskOf(const Raven& r) {
    Ask a;
    a.bone.resize(kRavenBones);
    const float rear = std::clamp(r.rear, 0.f, 1.f), tuck = std::clamp(r.tuck, 0.f, 1.f), wide = std::clamp(r.wide, 0.f, 1.f), all = std::clamp(rear + tuck + wide, 0.f, 1.f);
    const float k = 1.f / std::max(1.f, rear + tuck + wide);
    for (int side = 0; side < 2; ++side) {
        const float s = side ? -1.f : 1.f;             // the left wing points to +X: up is a turn about Z, back one about Y
        const size_t arm = side ? 23u : 18u;
        const auto turn = [&](float up, float back) { return Mul(About(1, -back * s), About(2, up * s)); };
        const float beat = r.beat;
        const Quat rearTo[3] = { turn(26.f + 28.f * beat, 4.f), turn(4.f + 8.f * beat, 2.f), turn(-8.f + 10.f * beat, 4.f) };
        const Quat tuckTo[3] = { turn(16.f, 62.f), turn(-6.f, -16.f), turn(-10.f, 40.f) };
        const Quat wideTo[3] = { turn(16.f, -6.f), turn(6.f, 2.f), turn(10.f, 8.f) };
        for (size_t j = 0; j < 3; ++j) {
            Bone& b = a.bone[arm + j];
            b.weight = all;
            Quat q = Blend(rearTo[j], tuckTo[j], tuck + rear > 0.f ? tuck / (tuck + rear) : 0.f);
            b.to = Blend(q, wideTo[j], wide * k);
        }
        a.bone[arm - 1].weight = all;                  // (the game's own beat begins at the collarbone)
        // The claws come forward as it rears, and lie back along the tail as it stoops.
        Bone& thigh = a.bone[side ? 7u : 3u];
        thigh.plus = About(0, 34.f * rear * k - 52.f * tuck * k + 26.f * wide * k);
        a.bone[side ? 8u : 4u].plus = About(0, 22.f * rear * k);
    }
    // It keeps its eye on him whatever the body does; the tail fans down as a brake.
    a.bone[14].plus = About(0, -0.42f * r.pitch * rear * k);
    a.bone[15].plus = About(0, -0.40f * r.pitch * rear * k);
    a.bone[11].plus = About(0, 24.f * rear * k + 18.f * wide * k - 6.f * tuck * k);
    a.body = Mul(About(0, r.pitch), About(2, r.roll));
    a.about = { 0.f, 0.005f, 0.03f };
    return a;
}

// ---- the snowman ----
// `lean` back (+) or ahead (-), `twist` to its left, `head` back, degrees; `tall` x its height (its width makes up for it), `size` x all of it.
struct Snowman { float lean = 0.f, twist = 0.f, head = 0.f, tall = 1.f, size = 1.f; };
inline Ask AskOf(const Snowman& s) {
    Ask a;
    a.bone.resize(kSnowmanBones);
    a.bone[1].plus = Mul(About(1, s.twist * 0.55f), About(0, s.lean * 0.30f));   // (about X, + brings the top from ahead to behind)
    a.bone[2].plus = Mul(About(1, s.twist * 0.45f), About(0, s.lean * 0.34f));
    a.bone[3].plus = About(0, s.lean * 0.10f + s.head);
    a.bone[4].plus = a.bone[7].plus = About(0, std::max(0.f, -s.lean) * 0.7f);    // the ends of its scarf hang as it bows (leaning back they lie on its belly)
    a.body = About(0, s.lean * 0.26f);
    const float wide = 1.f / std::sqrt(std::max(0.3f, s.tall));
    a.scale = { wide * s.size, s.tall * s.size, wide * s.size };
    return a;
}

// ---- in time ----
// A raven before its stoop: `u` 0 .. 1 of the warning, `len` s long. Two or three heavy beats, then the wings stand high for a
// moment: that is the moment before it comes.
inline Raven Rears(float u, float len) {
    Raven r;
    r.rear = Ease(0.f, 0.22f, u);
    const float beats = std::max(1.f, std::floor(len * 0.72f / 0.30f + 0.5f)), v = std::clamp(u / 0.72f, 0.f, 1.f);
    r.beat = u < 0.72f ? std::cos(v * beats * 6.2831853f) : 1.f;
    r.beat *= r.rear;
    r.pitch = 34.f * r.rear;
    return r;
}
// On its way: `t` 0 .. 1 of the flight (0.5 at him), `up` how steeply it goes (-1 .. 1, the climb of its path), `turn` degrees it leans into the curve.
inline Raven Stoops(float t, float climb, float turn) {
    Raven r;
    r.tuck = Ease(0.f, 0.07f, t) * (1.f - Ease(0.43f, 0.53f, t));
    r.rear = 1.f - Ease(0.f, 0.07f, t);
    r.beat = r.rear;
    r.wide = Ease(0.43f, 0.53f, t) * (1.f - Ease(0.72f, 0.90f, t));
    r.pitch = 34.f * r.rear + std::asin(std::clamp(climb, -1.f, 1.f)) / kRad * 0.85f * (1.f - r.rear) * (1.f - Ease(0.80f, 1.f, t)) + 14.f * r.wide;
    r.roll = turn * (1.f - r.rear) * (1.f - Ease(0.80f, 1.f, t));
    return r;
}
enum class Heave { Throw, Fan, Call };       // a snowball; three at once, from near; icicles called down
// The snowman: `t` s since it began, `len` s until what it does happens; from then on it settles again, over kSettle.
constexpr float kSettle = 0.75f;
inline Snowman Heaves(Heave h, float t, float len) {
    Snowman s;
    const float u = std::clamp(t / std::max(0.05f, len), 0.f, 1.f), after = t - len;
    const float big = h == Heave::Fan ? 1.3f : 1.f;
    if (after < 0.f) {
        const float back = Ease(0.f, 0.62f, u), shiver = Ease(0.55f, 0.95f, u) * std::sin(t * 62.f);
        if (h == Heave::Call) {              // it stretches up, its face to the sky
            s.tall = 1.f - 0.10f * Ease(0.f, 0.25f, u) + 0.32f * Ease(0.25f, 0.70f, u);
            s.head = 30.f * back;
            s.lean = 8.f * back;
            s.twist = 5.f * shiver;
        } else {                             // it leans back and turns away, wound up like a spring
            s.lean = 54.f * big * back;
            s.twist = (h == Heave::Fan ? 10.f : 42.f) * back + 4.f * shiver;
            s.head = -20.f * back;           // (its eyes stay on him)
            s.tall = 1.f - 0.13f * back;
            s.size = 1.f + (h == Heave::Fan ? 0.16f : 0.f) * back;
        }
        return s;
    }
    // It lets go: ahead in a tenth of a second, and swings to rest.
    const float snap = Ease(0.f, 0.10f, after), fade = std::exp(-after * 5.2f) * (1.f - Ease(kSettle * 0.7f, kSettle, after)), swing = std::cos(std::max(0.f, after - 0.10f) * 13.f);
    const Snowman was = Heaves(h, len * 0.999f - 0.0001f, len);
    const auto go = [&](float from, float peak) { return (from + (peak - from) * snap) * (after < 0.10f ? 1.f : swing * fade / std::exp(-0.52f)); };
    if (h == Heave::Call) {
        s.lean = go(was.lean, -14.f);
        s.head = go(was.head, -16.f);
        s.tall = 1.f + go(was.tall - 1.f, -0.20f);
    } else {
        s.lean = go(was.lean, -64.f * (h == Heave::Fan ? 1.15f : 1.f));
        s.twist = go(was.twist, h == Heave::Fan ? 0.f : -26.f);
        s.head = go(was.head, 20.f);
        s.tall = 1.f + go(was.tall - 1.f, 0.14f);
        s.size = 1.f + (was.size - 1.f) * (1.f - snap);
    }
    return s;
}

// ---- v118: everyone else ----
// The ravens' measure (guard.hpp) needs a sign that is seen with the whole body, and these had none: a troll that ran at him
// walked a little faster. All of them share one set of numbers, moved smoothly from one frame to the next, so nothing jumps
// whatever they are interrupted by. Where the game has a clip that it never shows here (the hedgehog's roll, the penguin's
// slide, the yeti's throw), that is laid over the walk.
enum class Beast { Raven, Snowman, Troll, Hedgehog, Yeti, Bear, Penguin, Count };
inline Beast BeastOf(uint32_t id) {
    switch (id) {
    case 2: case 366: case 367: case 397: case 399: return Beast::Troll;
    case 1: return Beast::Hedgehog;
    case 16: case 17: case 18: case 19: case 20: return Beast::Yeti;
    case 13: case 14: case 15: case 400: return Beast::Bear;
    case 11: case 12: return Beast::Penguin;
    default: return Beast::Count;
    }
}
constexpr int kBonesOf[int(Beast::Count)] = { kRavenBones, kSnowmanBones, 30, 30, 27, 23, 21 };
constexpr const char* kClipOf[int(Beast::Count)] = { "", "", "", "hedgehog_roll_loop_01", "yeti_throw_01", "", "penguin_slide_loop_01" };

constexpr int kMoments = 32;
// (The last twelfth of the game's roll is broken: for one moment its head is under the ground.)
inline float MomentAt(Beast b, int i) { return float(i) / float(kMoments) * (b == Beast::Hedgehog ? 0.92f : 1.f); }
struct Key { Quat turn{ 0, 0, 0, 1 }; P3 at{}; };                  // of a bone against its parent, as Put has it
struct Moves { std::vector<Key> key; bool Any() const { return !key.empty(); } };   // a clip: kMoments times every bone
inline void AddMoment(Moves& c, const std::vector<Mat>& m, const Rig& rig) {
    for (size_t i = 0; i < m.size(); ++i) {
        const Mat own = rig.parent[i] < 0 ? m[i] : Times(Inverse(m[size_t(rig.parent[i])]), m[i]);
        const float s = ScaleOf(own);
        Rot q{};
        for (int x = 0; x < 3; ++x) for (int y = 0; y < 3; ++y) q[size_t(x)][size_t(y)] = own.r[x][y] / s;
        c.key.push_back({ FromRot(q), Apply(own, rig.joint[i]) });
    }
}
inline Key At(const Moves& c, size_t bones, size_t bone, float phase) {
    const float f = (phase - std::floor(phase)) * float(kMoments);
    const size_t a = size_t(f) % size_t(kMoments), b = (a + 1) % size_t(kMoments);
    const Key &p = c.key[a * bones + bone], &q = c.key[b * bones + bone];
    const float w = f - std::floor(f);
    Key o;
    o.turn = Blend(p.turn, q.turn, w);
    for (size_t k = 0; k < 3; ++k) o.at[k] = p.at[k] + (q.at[k] - p.at[k]) * w;
    return o;
}

// Degrees, but for the arms' and the clip's weight and `Tall`, `Size` (added to 1). Lean, Head, Pitch: + back; Twist: + its right
// shoulder goes back; Pitch, Roll: all of it, the first about its heels or the end of its sled. An arm: `Up` from the side of
// the body (90 straight up), then `Swing` about the shoulders (a raised arm + back, a hanging one + ahead), `Bend` of the elbow.
enum Part { Lean, Twist, Head, Pitch, Roll, Tall, Size, Clip, ArmL, UpL, SwingL, BendL, ArmR, UpR, SwingR, BendR, kParts };
using Walker = std::array<float, size_t(kParts)>;
inline void Arms(Walker& w, float k, float up, float swing, float bend = 0.f) { w[ArmL] = w[ArmR] = k; w[UpL] = w[UpR] = up; w[SwingL] = w[SwingR] = swing; w[BendL] = w[BendR] = bend; }
inline void ArmLeft(Walker& w, float k, float up, float swing, float bend = 0.f) { w[ArmL] = k; w[UpL] = up; w[SwingL] = swing; w[BendL] = bend; }
inline void ArmRight(Walker& w, float k, float up, float swing, float bend = 0.f) { w[ArmR] = k; w[UpR] = up; w[SwingR] = swing; w[BendR] = bend; }

enum class Act { None, Run, Hit, Toss, Slam, Leap, Flail, Spent };        // Flail: over an edge and down; Run: it winds up to run at him; Hit: a strike from close by; Spent: it is open
struct Doing { Act act = Act::None; float t = 0.f, len = 1.f; bool goes = false; };   // `goes`: the sign is over, it does it now, since `t`
struct Shown { Walker w{}; float phase = -1.f, spin = 0.f; };      // the clip: where it is, or (-1) how many times a second it runs through

constexpr float kThrown = 0.70f;             // where the yeti's clip lets go
inline Shown Shows(Beast b, const Doing& d) {
    Shown o;
    Walker& w = o.w;
    const float t = d.t, u = std::clamp(t / std::max(0.05f, d.len), 0.f, 1.f);
    const float in = Ease(0.f, 0.34f, u), last = Ease(0.74f, 1.f, u), shiver = Ease(0.35f, 0.9f, u) * std::sin(t * 46.f);
    const float rest = 1.f - Ease(0.22f, 0.60f, t);                // of a blow: it comes to rest again
    const float side = b == Beast::Yeti ? 0.8f : 1.f;              // (a yeti is nearly all head: it turns less)
    if (d.act == Act::None) return o;
    if (d.act == Act::Flail) {                                     // out over the edge: arms and all
        const float k = Ease(0.f, 0.12f, t), a = std::sin(t * 19.f);
        w[Lean] = 14.f * k; w[Head] = 10.f * k; w[Twist] = 12.f * k * std::sin(t * 13.f); w[Roll] = 9.f * k * std::sin(t * 11.f);
        ArmLeft(w, k, 40.f, 55.f * a); ArmRight(w, k, 40.f, -55.f * a);
        return o;
    }
    if (b == Beast::Bear) {                                        // it rides a sled: all of it tips up like a horse
        switch (d.act) {
        case Act::Run:
            if (d.goes) { w[Pitch] = -3.f; w[Lean] = -24.f; w[Head] = 16.f; w[Roll] = 2.f * std::sin(t * 23.f); break; }
            w[Pitch] = 25.f * in * (1.f - 0.35f * last) + 1.6f * shiver; w[Lean] = 12.f * in - 26.f * last; w[Head] = 10.f * in; w[Roll] = 2.2f * shiver; break;
        case Act::Hit:
            if (d.goes) { w[Pitch] = -7.f * rest; w[Lean] = -34.f * rest; break; }
            w[Pitch] = 36.f * in + 1.5f * shiver; w[Lean] = 16.f * in; w[Head] = -14.f * in; break;
        case Act::Toss:
            if (d.goes) { w[Lean] = -34.f * rest; w[Twist] = -26.f * rest; w[Pitch] = -5.f * rest; break; }
            w[Lean] = 30.f * in; w[Twist] = 34.f * in + 2.f * shiver; w[Pitch] = 9.f * in; w[Head] = -12.f * in; break;
        case Act::Slam:
            if (d.goes) { w[Pitch] = -7.f * rest; w[Lean] = -30.f * rest; break; }
            w[Pitch] = 38.f * in + 2.f * shiver; w[Size] = 0.05f * in; break;
        case Act::Spent: { const float k = 1.f - Ease(0.75f, 1.f, u); w[Lean] = -20.f * k; w[Head] = -16.f * k; w[Roll] = 7.f * k * std::sin(t * 7.f); break; }
        default: break;
        }
        return o;
    }
    const bool rolls = b == Beast::Hedgehog && (d.act == Act::Run), slides = b == Beast::Penguin && d.goes && (d.act == Act::Run || d.act == Act::Hit);
    if (rolls) {                                                   // it curls up, spins where it is, faster and faster, and is off
        w[Clip] = d.goes ? 1.f : Ease(0.f, 0.30f, u);
        o.spin = d.goes ? 3.2f : 3.6f * Ease(0.30f, 0.9f, u);
        w[Size] = d.goes ? 0.f : 0.08f * std::fabs(shiver);
        return o;
    }
    if (slides) { w[Clip] = 1.f; o.spin = 1.4f; return o; }        // on its belly
    if (b == Beast::Penguin && d.act == Act::Spent && u < 0.62f) { // v119: there it lies, and rocks to get up
        w[Clip] = 1.f; w[Roll] = 9.f * Ease(0.f, 0.25f, u) * std::sin(t * 11.f);
        return o;
    }
    if (b == Beast::Yeti && (d.act == Act::Toss || d.act == Act::Slam)) {   // the game's own: it beats its chest, arms up, and down with them
        w[Clip] = d.goes ? 1.f - Ease(0.35f, 0.65f, t) : Ease(0.f, 0.22f, u);
        o.phase = d.goes ? std::min(0.99f, kThrown + t * 0.75f) : 0.24f + (kThrown - 0.24f) * u;
        if (!d.goes && d.act == Act::Slam) { w[Size] = 0.10f * in; w[Tall] = 0.10f * last; }
        return o;
    }
    switch (d.act) {
    case Act::Run:                                                 // arms wide, it roars; then it bows, its arms back, and is off
        if (d.goes) { w[Lean] = -34.f; w[Head] = 24.f; Arms(w, 1.f, -46.f, -58.f, 12.f); break; }
        w[Lean] = 24.f * in - 50.f * last; w[Head] = 16.f * in + 6.f * last; w[Size] = 0.08f * in; w[Roll] = 2.6f * shiver * (1.f - last);
        Arms(w, in, 46.f - 92.f * last, 8.f - 62.f * last, 26.f - 14.f * last);
        break;
    case Act::Hit:                                                 // one arm high, and it comes down
        if (d.goes) { w[Lean] = -36.f * rest; w[Twist] = -34.f * side * rest; w[Tall] = -0.08f * rest; ArmRight(w, rest, 56.f, -98.f, 8.f); ArmLeft(w, rest, -34.f, -40.f); break; }
        w[Lean] = 20.f * in; w[Twist] = 34.f * side * in; w[Head] = -8.f * in; w[Tall] = 0.06f * in; w[Roll] = 1.6f * shiver;
        ArmRight(w, in, 68.f, 34.f, 22.f); ArmLeft(w, in, -12.f, -18.f, 20.f);
        break;
    case Act::Toss:                                                // as one throws a ball
        if (b == Beast::Hedgehog) {                                // it bows, its spines at him and all on end
            if (d.goes) { w[Lean] = 16.f * rest; w[Size] = -0.06f * rest; break; }
            w[Lean] = -46.f * in; w[Head] = -24.f * in; w[Size] = 0.13f * in + 0.02f * shiver; w[Roll] = 3.f * shiver;
            break;
        }
        if (d.goes) { w[Lean] = -38.f * rest; w[Twist] = -36.f * side * rest; ArmRight(w, rest, 34.f, -92.f, 4.f); ArmLeft(w, rest, -40.f, -46.f); break; }
        w[Lean] = 26.f * in; w[Twist] = 48.f * side * in + 2.f * shiver; w[Head] = -14.f * in;
        ArmRight(w, in, 34.f, 58.f, 42.f); ArmLeft(w, in, 8.f, -26.f, 10.f);
        break;
    case Act::Slam:                                                // both arms, as high as it can
        if (d.goes) { w[Lean] = -52.f * rest; w[Tall] = -0.18f * rest; Arms(w, rest, 62.f, -112.f); break; }
        w[Lean] = 22.f * in; w[Tall] = 0.15f * in; w[Head] = 14.f * in; w[Roll] = 2.f * shiver;
        Arms(w, in, 74.f, 22.f, 14.f);
        break;
    case Act::Leap:                                                // deep down, and up
        if (d.goes) { w[Tall] = 0.12f; w[Lean] = -14.f; Arms(w, 1.f, 52.f, -40.f); break; }
        w[Tall] = -0.32f * in; w[Lean] = -20.f * in; w[Head] = 20.f * in; w[Roll] = 2.f * shiver; Arms(w, in, -44.f, -52.f, 16.f);
        break;
    case Act::Spent: {                                             // out of breath: now is the time
        const float k = 1.f - Ease(0.72f, 1.f, u);
        w[Lean] = -26.f * k; w[Head] = -16.f * k; w[Tall] = (0.035f * std::sin(t * 10.f) - 0.05f) * k; w[Twist] = 9.f * k * std::sin(t * 5.f); Arms(w, k, -76.f, 20.f);
        break;
    }
    default: break;
    }
    return o;
}
// From what it shows to what it should: quickly, never at once. `clip`: 0 .. 1 of the clip it is in.
inline void Follow(Beast b, Walker& now, float& clip, const Shown& to, bool goes, float dt) {
    const float k = 1.f - std::exp(-dt * (goes ? 26.f : 15.f));
    for (const int a : { int(ArmL), int(ArmR) })                   // an arm that was not held yet begins where it is asked to be; one let go keeps its place
        for (int j = 1; j < 4; ++j) {
            const size_t q = size_t(a + j);
            if (now[size_t(a)] < 0.04f) now[q] = to.w[q];
            else if (to.w[size_t(a)] > 0.f) now[q] += (to.w[q] - now[q]) * k;
        }
    for (const int q : { int(Lean), int(Twist), int(Head), int(Pitch), int(Roll), int(Tall), int(Size), int(ArmL), int(ArmR) }) now[size_t(q)] += (to.w[size_t(q)] - now[size_t(q)]) * k;
    float want = to.w[Clip];
    if (to.phase >= 0.f) clip = to.phase;
    else if (want > 0.f) { clip += to.spin * dt; clip -= std::floor(clip); }
    else if (b == Beast::Hedgehog && now[Clip] > 0.5f && clip > 0.f && clip < 1.f) {       // a roll is finished before it stands up
        clip += dt * 3.2f;
        if (clip < 1.f) want = 1.f; else clip = 0.f;
    }
    now[Clip] += (want - now[Clip]) * k;
    if (now[Clip] < 0.004f) { now[Clip] = 0.f; if (want <= 0.f) clip = 0.f; }
}
inline bool Still(const Walker& w) { for (size_t i = 0; i < w.size(); ++i) if (std::fabs(w[i]) > (i == Tall || i == Size || i == Clip || i == ArmL || i == ArmR ? 0.004f : 0.2f) && (i < size_t(ArmL) || i == ArmL || i == ArmR)) return false; return true; }

struct Limbs { int chest, chest2, neck, head, arm[2], fore[2]; float face; P3 heel; };      // -1: it has none. `face` 1: this model, unposed, looks to +Z
constexpr Limbs kLimbs[int(Beast::Count)] = {
    {}, {},
    { 3, -1, 4, 5, { 9, 15 }, { 10, 16 }, 1.f, { 0.f, 0.f, 0.f } },            // the troll
    { 3, 4, 5, 6, { 11, 16 }, { 12, 17 }, -1.f, { 0.f, 0.f, 0.1f } },          // the hedgehog
    { 3, -1, 4, 5, { 8, 14 }, { 9, 15 }, -1.f, { 0.f, 0.f, 0.08f } },          // the yeti
    { 2, 3, 4, 5, { -1, -1 }, { -1, -1 }, -1.f, { 0.f, 0.f, 1.35f } },         // the bear (its pelvis carries the sled)
    { 3, -1, 4, 5, { 8, 10 }, { -1, -1 }, -1.f, { 0.f, 0.f, 0.f } },           // the penguin
};
inline Ask AskOf(Beast beast, const Walker& w, const Moves& clip, float phase) {
    Ask a;
    const size_t n = size_t(kBonesOf[int(beast)]);
    const Limbs& l = kLimbs[int(beast)];
    a.bone.resize(n);
    const auto face = [&](Quat q) { if (l.face > 0.f) { q[0] = -q[0]; q[2] = -q[2]; } return q; };      // (turned round by half a circle)
    const float own = 1.f - w[Clip];
    if (clip.Any() && w[Clip] > 0.f)
        for (size_t i = 0; i < n; ++i) { const Key k = At(clip, n, i, phase); a.bone[i].weight = a.bone[i].place = w[Clip]; a.bone[i].to = k.turn; a.bone[i].at = k.at; }
    const float two = l.chest2 >= 0 ? 0.5f : 1.f;
    for (const int c : { l.chest, l.chest2 })
        if (c >= 0) a.bone[size_t(c)].plus = face(Mul(About(1, w[Twist] * 0.7f * two * own), About(0, w[Lean] * 0.55f * two * own)));
    a.bone[size_t(l.neck)].plus = face(Mul(About(1, w[Twist] * 0.3f * own), About(0, w[Lean] * 0.20f * own)));
    a.bone[size_t(l.head)].plus = face(Mul(About(1, -w[Twist] * 0.8f * own), About(0, (w[Head] - 0.25f * w[Lean]) * own)));   // its face stays on him
    for (int side = 0; side < 2; ++side) {
        const int arm = l.arm[side], fore = l.fore[side];
        const size_t p = size_t(side ? ArmR : ArmL);
        const float k = w[p] * own, s = side ? -1.f : 1.f;
        if (arm < 0 || k <= 0.f) continue;
        const auto hold = [&](int bone, const Quat& to) {      // beside what the clip asks of it
            Bone& b = a.bone[size_t(bone)];
            b.to = Blend(b.to, to, k / (k + b.weight));
            b.weight = std::min(1.f, b.weight + k);
        };
        hold(arm, face(Mul(About(0, w[p + 2]), About(2, w[p + 1] * s))));
        hold(arm - 1, Quat{ 0, 0, 0, 1 });                    // (the walk swings the collarbone too)
        if (fore >= 0) hold(fore, face(About(1, w[p + 3] * s)));
    }
    a.body = Mul(About(2, w[Roll]), About(0, w[Pitch] + w[Lean] * 0.22f * own));      // (posed they all look to -Z)
    a.about = l.heel;
    const float tall = 1.f + w[Tall] * own, wide = 1.f / std::sqrt(std::max(0.3f, tall)), size = 1.f + w[Size];
    a.scale = { wide * size, tall * size, wide * size };
    return a;
}
} // namespace scit::shooter::pose
