#pragma once
// v125: a Santa who holds something in both hands before his chest, whatever his legs and his body are doing: the friend in Blizzard for two
// (their game sends the pose of the platform game, whose arms swing). Two bones each, like the legs in foot_fit_math.hpp. Pure (tested).
#include "anim/foot_fit_math.hpp"

#include <string>

namespace scit::anim::hold {
using footfit::V;
using footfit::At;
using footfit::Bind;

struct Arms {                              // left, right: the upper arm, the fore arm, the hand; and what hangs on each bone
    size_t upper[2]{}, fore[2]{}, hand[2]{};
    std::vector<int> parent;
    size_t sack = 1000;                    // Santa's hangs on his right hand: it stays on his back
    bool ok = false;
};
inline Arms Know(const std::vector<std::string>& names, const std::vector<int>& parents) {
    Arms a;
    const auto find = [&](const char* n, size_t& at) { for (size_t i = 0; i < names.size(); ++i) if (names[i] == n) { at = i; return true; } return false; };
    a.ok = names.size() == parents.size() && find("Bip01LUpperArm", a.upper[0]) && find("Bip01LForearm", a.fore[0]) && find("Bip01LHand", a.hand[0]) &&
           find("Bip01RUpperArm", a.upper[1]) && find("Bip01RForearm", a.fore[1]) && find("Bip01RHand", a.hand[1]);
    a.parent = parents;
    find("Box25", a.sack);
    return a;
}
inline bool Under(const Arms& a, size_t bone, size_t top) {   // is it `top`, or does it hang on it?
    for (int i = int(bone), n = 0; i >= 0 && size_t(i) < a.parent.size() && n < 64; i = a.parent[size_t(i)], ++n) if (size_t(i) == top) return true;
    return false;
}

// One arm's hand goes to `to`, the elbow out to `out`.
inline void Reach(std::vector<skin::Bone34>& m, const Bind& bind, const Arms& a, int side, V to, V out) {
    const V s = At(m[a.upper[side]], bind[a.upper[side]]), e = At(m[a.fore[side]], bind[a.fore[side]]), h = At(m[a.hand[side]], bind[a.hand[side]]);
    const float l1 = footfit::Len(e - s), l2 = footfit::Len(h - e);
    if (l1 < 0.01f || l2 < 0.01f) return;
    V way = to - s;
    const float d = std::clamp(footfit::Len(way), std::fabs(l1 - l2) * 1.05f + 0.01f, (l1 + l2) * 0.985f);
    way = footfit::Norm(way);
    const V bend = footfit::Norm(out - way * footfit::Dot(out, way));
    const float c = std::clamp((l1 * l1 + d * d - l2 * l2) / (2.f * l1 * d), -1.f, 1.f);
    const V elbow = s + way * (l1 * c) + bend * (l1 * std::sqrt(std::max(0.f, 1.f - c * c))), hand = s + way * d;
    const footfit::Mat r1 = footfit::FromTo(e - s, elbow - s), r2 = footfit::FromTo(h - e, hand - elbow);
    for (size_t i = 0; i < m.size(); ++i) {
        if (!Under(a, i, a.upper[side]) || Under(a, i, a.sack)) continue;
        if (Under(a, i, a.hand[side])) m[i] = footfit::Move(m[i], r2, h, hand);
        else if (Under(a, i, a.fore[side])) m[i] = footfit::Move(m[i], r2, e, elbow);
        else m[i] = footfit::Move(m[i], r1, s, s);
    }
}
inline V kNeck{ 0.20f, 0.06f, 0.02f };     // the sack's neck from the middle between his shoulders: right, up, ahead
// Both hands on a weapon. `ahead`: which way the model faces (a level direction). Returns where its grip is. (His arms are short: 0.31 long
// on shoulders 0.44 apart, in the model's own measure.)
inline V Hold(std::vector<skin::Bone34>& m, const Bind& bind, const Arms& a, V ahead) {
    const size_t most = std::max({ a.upper[0], a.fore[0], a.hand[0], a.upper[1], a.fore[1], a.hand[1] });
    if (!a.ok || m.size() <= most || bind.size() <= most) return {};
    const V up{ 0, 1, 0 }, right = footfit::Cross(up, ahead);
    const V mid = (At(m[a.upper[0]], bind[a.upper[0]]) + At(m[a.upper[1]], bind[a.upper[1]])) * 0.5f;
    // The sack hangs over his right shoulder, its neck on top of it: where his hand kept it, before his chest, it would hide what he holds.
    if (a.sack < m.size() && a.sack < bind.size()) {
        const V neck = At(m[a.sack], bind[a.sack]), over = mid + right * kNeck[0] + up * kNeck[1] + ahead * kNeck[2];
        for (size_t i = 0; i < m.size(); ++i) if (Under(a, i, a.sack)) m[i] = footfit::Move(m[i], footfit::Mat{}, neck, over);
    }
    const V grip = mid + ahead * 0.17f + right * 0.12f - up * 0.14f;
    Reach(m, bind, a, 1, grip, right * 0.8f - up * 1.f);
    Reach(m, bind, a, 0, mid + ahead * 0.27f + right * 0.02f - up * 0.12f, right * -0.8f - up * 1.f);
    return grip;
}
} // namespace scit::anim::hold
