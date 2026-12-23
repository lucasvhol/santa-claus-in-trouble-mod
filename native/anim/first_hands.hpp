#pragma once
// The first-person view with the original rules: the hero's own hands before the eye, moved by his own clips (standing, running,
// jumping, falling). Pure code (tests, the offline viewer and the game use it).
//
// Only the left arm is taken: in Santa's clips the right one holds the sack on his shoulder and does not swing. The right hand is the
// left one in a mirror, half a step later.
// Everything is in model units with the eye at the origin: -Z ahead, +X to his left, +Y up (the axes of the heroes' models).
#include "anim/anim_data.hpp"
#include "anim/santa_skin.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace scit::anim::hands {

struct Rig {
    std::vector<santa_anim::Bone> bones;
    std::vector<std::array<float, 16>> inverse;   // rows: x, y, z, translation (as the .crf has them)
    santa_anim::Clip idle, run, jump, fall;
    std::vector<uint8_t> arm;                     // per bone: 1 = hangs on the left upper arm
    int upper = -1;
    float idleCalm = 0.f;                         // 0: his standing clip as it is; more: that share of it stays at its first moment
    float idleLift = 9.f;                         // degrees on top of Place::lift while he stands (see Settle)
};
inline bool Prepare(Rig& r) {
    r.arm.assign(r.bones.size(), 0);
    for (size_t i = 0; i < r.bones.size(); ++i) {
        if (r.bones[i].name == "Bip01LUpperArm") { r.arm[i] = 1; r.upper = int(i); }
        else if (r.bones[i].parent >= 0 && r.arm[size_t(r.bones[i].parent)]) r.arm[i] = 1;
    }
    return r.upper >= 0 && r.inverse.size() >= r.bones.size();
}
// How much of each clip shows now, and where in it (0..1). The shares add up to 1.
struct Mix {
    float idle = 1.f, run = 0.f, jump = 0.f, fall = 0.f;
    float idleAt = 0.f, runAt = 0.f, jumpAt = 0.f, fallAt = 0.f;
};
// Where the arm is put: its shoulder (his left), and how far it is lifted ahead (degrees) so that the hand comes into the picture.
struct Place { float x = 0.20f, y = -0.27f, z = -0.27f, lift = 48.f, turn = 12.f, size = 0.76f; };
constexpr float kJumpLift = -4.f, kFallLift = 75.f, kJumpLow = 0.11f;   // each clip's own share on top (falling, his arms are behind him)

using V4 = santa_anim::Vec4;
inline V4 Mul(const V4& a, const V4& b) {
    return { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
             a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] };
}
inline V4 Turn(const V4& q, const V4& p) {
    const float x = q[1] * p[2] - q[2] * p[1] + q[3] * p[0], y = q[2] * p[0] - q[0] * p[2] + q[3] * p[1], z = q[0] * p[1] - q[1] * p[0] + q[3] * p[2];
    return { p[0] + 2 * (q[1] * z - q[2] * y), p[1] + 2 * (q[2] * x - q[0] * z), p[2] + 2 * (q[0] * y - q[1] * x), 0.f };
}

// The skin matrices of one hand (as many as the model has bones; the ones off the arm go with the upper arm, so that the sleeve's
// end keeps its form). right: the mirrored one.
inline std::vector<skin::Bone34> Pose(const Rig& r, const Mix& mix, const Place& at, bool right) {
    const size_t n = r.bones.size();
    std::vector<V4> pos(n, V4{ 0, 0, 0, 0 }), rot(n, V4{ 0, 0, 0, 0 });
    const auto add = [&](const santa_anim::Clip& c, float share, float phase) {
        if (share <= 0.001f) return;
        phase -= std::floor(phase);
        std::vector<V4> p, q;
        santa_anim::JointPose(c, r.bones, std::min(phase, 0.9999f), p, q);
        const V4 root = p[size_t(r.upper)];
        for (size_t i = 0; i < n; ++i) {
            if (!r.arm[i]) continue;
            const float dot = rot[i][0] * q[i][0] + rot[i][1] * q[i][1] + rot[i][2] * q[i][2] + rot[i][3] * q[i][3], s = dot < 0.f ? -share : share;
            for (int k = 0; k < 4; ++k) rot[i][k] += s * q[i][k];
            for (int k = 0; k < 3; ++k) pos[i][k] += share * (p[i][k] - root[k]);
        }
    };
    add(r.idle, mix.idle * (1.f - r.idleCalm), mix.idleAt);
    add(r.idle, mix.idle * r.idleCalm, 0.f);
    add(r.run, mix.run, mix.runAt + (right ? 0.5f : 0.f));
    add(r.jump, mix.jump, mix.jumpAt);
    add(r.fall, mix.fall, mix.fallAt);
    const float a = (at.lift + mix.idle * r.idleLift + mix.jump * kJumpLift + mix.fall * kFallLift) * 0.00872665f, b = at.turn * 0.00872665f;   // half angles
    const V4 q = Mul(V4{ 0, std::sin(b), 0, std::cos(b) }, V4{ std::sin(a), 0, 0, std::cos(a) });
    const float side = right ? -1.f : 1.f;
    std::vector<skin::Bone34> out(n);
    const auto matrix = [&](size_t i) {
        V4 o = rot[i];
        const float len = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2] + o[3] * o[3]);
        for (float& v : o) v /= std::max(1e-6f, len);
        o = Mul(q, o);
        const V4 p = Turn(q, pos[i]);
        const float where[3] = { p[0] * at.size + at.x, p[1] * at.size + at.y - mix.jump * kJumpLow, p[2] * at.size + at.z };
        const auto& inv = r.inverse[i];
        for (int j = 0; j < 4; ++j) {
            const V4 v = Turn(o, V4{ inv[size_t(j) * 4], inv[size_t(j) * 4 + 1], inv[size_t(j) * 4 + 2], 0.f });
            for (int k = 0; k < 3; ++k) out[i].r[k][j] = v[k] * at.size + (j == 3 ? where[k] : 0.f);
        }
        for (int j = 0; j < 4; ++j) out[i].r[0][j] *= side;
    };
    for (size_t i = 0; i < n; ++i) if (r.arm[i]) matrix(i);
    for (size_t i = 0; i < n; ++i) if (!r.arm[i]) out[i] = out[size_t(r.upper)];
    return out;
}
// How high the highest joint of the standing hand is in the picture (height over distance ahead; the eye's middle is 0), and how far
// it goes up and down.
inline float StandingHeight(const Rig& r, const Place& at = {}, float* moves = nullptr) {
    float sum = 0.f, low = 1e9f, high = -1e9f;
    constexpr int kLooks = 16;
    for (int k = 0; k < kLooks; ++k) {
        Mix m;
        m.idleAt = float(k) / kLooks;
        const auto b = Pose(r, m, at, false);
        float top = -10.f;
        for (size_t i = 0; i < b.size(); ++i) {
            if (!r.arm[i] || int(i) == r.upper) continue;
            // The joint itself: the bone's matrix undoes the bind pose, so its place is where the inverse bind's origin goes.
            const auto& inv = r.inverse[i];
            V4 o{ 0, 0, 0, 0 };
            for (int a = 0; a < 3; ++a) { o[size_t(a)] = 0.f; float len = 0.f; for (int j = 0; j < 3; ++j) { const float v = inv[size_t(a) * 4 + size_t(j)]; o[size_t(a)] -= v * inv[12 + size_t(j)]; len += v * v; } o[size_t(a)] /= std::max(1e-6f, len); }
            float p[3];
            for (int a = 0; a < 3; ++a) p[a] = b[i].r[a][0] * o[0] + b[i].r[a][1] * o[1] + b[i].r[a][2] * o[2] + b[i].r[a][3];
            if (p[2] < -0.05f) top = std::max(top, p[1] / -p[2]);
        }
        sum += top;
        low = std::min(low, top); high = std::max(high, top);
    }
    if (moves) *moves = high - low;
    return sum / kLooks;
}
// The heroes hold their arms differently when they stand (Rosso's paws are up before his chest): each one's are brought as low in the
// picture as Santa's, so that the way ahead stays free. Rosso also
// shakes them five times in his standing clip, right before the eye: a quarter of that is left. Call it once the clips are there.
constexpr float kStandHigh = -0.44f;
inline void Settle(Rig& r) {
    float moves = 0.f;
    StandingHeight(r, {}, &moves);
    if (moves > 0.2f) r.idleCalm = 0.75f;
    float best = 1e9f, lift = r.idleLift;
    for (float l = 30.f; l >= -60.f; l -= 1.f) {
        r.idleLift = l;
        const float off = std::fabs(StandingHeight(r) - kStandHigh);
        if (off < best) { best = off; lift = l; }
    }
    r.idleLift = lift;
}
// The triangles of a part that belong to the arm.
inline std::vector<uint16_t> Triangles(const Rig& r, const skin::SkinPart& p) {
    std::vector<uint16_t> out;
    const auto on = [&](uint16_t v) {
        int w = 0;
        for (size_t k = 0; k < 4; ++k) if (p.bone[v][k] < r.arm.size() && r.arm[p.bone[v][k]]) w += p.weight[v][k];
        return w > 100;
    };
    for (size_t t = 0; t + 2 < p.index.size(); t += 3)
        if (on(p.index[t]) && on(p.index[t + 1]) && on(p.index[t + 2])) out.insert(out.end(), { p.index[t], p.index[t + 1], p.index[t + 2] });
    return out;
}

} // namespace scit::anim::hands
