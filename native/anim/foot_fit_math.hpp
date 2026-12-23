#pragma once
// v22.1 "Feet on the ground": fits Santa's legs to the floor under each boot. Pure maths on the bones as the shader gets
// them (skin matrices in model space: +y up, he faces -z, the floor he stands on at y = 0), unit-tested.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "anim/santa_skin.hpp"

namespace scit::anim::footfit {

struct V { float v[3]; float& operator[](size_t i) { return v[i]; } float operator[](size_t i) const { return v[i]; } };
inline V operator+(V a, V b) { return { a[0] + b[0], a[1] + b[1], a[2] + b[2] }; }
inline V operator-(V a, V b) { return { a[0] - b[0], a[1] - b[1], a[2] - b[2] }; }
inline V operator*(V a, float k) { return { a[0] * k, a[1] * k, a[2] * k }; }
inline float Dot(V a, V b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V Cross(V a, V b) { return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; }
inline float Len(V a) { return std::sqrt(Dot(a, a)); }
inline V Norm(V a) { const float l = Len(a); return l > 1e-9f ? a * (1.f / l) : V{ 0, 1, 0 }; }
inline float Ease(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }

struct Mat { float m[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }; };
inline V Mul(const Mat& r, V a) { return { r.m[0][0] * a[0] + r.m[0][1] * a[1] + r.m[0][2] * a[2], r.m[1][0] * a[0] + r.m[1][1] * a[1] + r.m[1][2] * a[2],
                                           r.m[2][0] * a[0] + r.m[2][1] * a[1] + r.m[2][2] * a[2] }; }
inline Mat Mul(const Mat& a, const Mat& b) {
    Mat o;
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) o.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
    return o;
}
// The smallest turn that takes direction a to b.
inline Mat FromTo(V a, V b) {
    a = Norm(a); b = Norm(b);
    const V c = Cross(a, b);
    const float d = Dot(a, b), k = 1.f / std::max(1.f + d, 1e-4f);
    Mat r;
    r.m[0][0] = d + k * c[0] * c[0];    r.m[0][1] = k * c[0] * c[1] - c[2]; r.m[0][2] = k * c[0] * c[2] + c[1];
    r.m[1][0] = k * c[0] * c[1] + c[2]; r.m[1][1] = d + k * c[1] * c[1];    r.m[1][2] = k * c[1] * c[2] - c[0];
    r.m[2][0] = k * c[0] * c[2] - c[1]; r.m[2][1] = k * c[1] * c[2] + c[0]; r.m[2][2] = d + k * c[2] * c[2];
    return r;
}

// ---- Santa's skeleton ----
constexpr size_t kPelvis = 2;
constexpr size_t kLeg[2][5] = { { 38, 39, 40, 41, 42 }, { 43, 44, 45, 46, 47 } };   // thigh, calf, foot, toes, their tip; left, right
constexpr size_t kBones = 47;              // what the game gives the body's draw: all but the tip of his right boot (bone 47, see ToeTip)
struct Skeleton { size_t pelvis = kPelvis; size_t leg[2][5] = { { 38, 39, 40, 41, 42 }, { 43, 44, 45, 46, 47 } }; size_t bones = kBones; float ankleHigh = 0.111f, ballHigh = 0.007f; };   // high: standing flat
inline const Skeleton kSantaBones{};
inline const Skeleton kRabbitBones{ 2, { { 37, 38, 39, 41, 40 }, { 42, 43, 44, 46, 45 } }, 47, 0.148f, 0.009f };   // the Definitive edition's (his "toe" is the heel, the ball the bone after it)
using Bind = std::vector<V>;               // where each joint is in the unposed model
inline Bind BindPositions(const std::vector<std::array<float, 16>>& inverse) {   // santa_skin ReadBindMatrices
    Bind b(inverse.size());
    for (size_t i = 0; i < b.size(); ++i)
        for (size_t j = 0; j < 3; ++j) b[i][j] = -(inverse[i][12] * inverse[i][j * 4] + inverse[i][13] * inverse[i][j * 4 + 1] + inverse[i][14] * inverse[i][j * 4 + 2]);
    return b;
}
inline V At(const skin::Bone34& b, V p) {
    V o;
    for (size_t i = 0; i < 3; ++i) o[i] = b.r[i][0] * p[0] + b.r[i][1] * p[1] + b.r[i][2] * p[2] + b.r[i][3];
    return o;
}
// The bone turned by r about `from`, which goes to `to`.
inline skin::Bone34 Move(const skin::Bone34& b, const Mat& r, V from, V to) {
    skin::Bone34 o{};
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) o.r[i][j] = r.m[i][0] * b.r[0][j] + r.m[i][1] * b.r[1][j] + r.m[i][2] * b.r[2][j];
    const V t = Mul(r, V{ b.r[0][3], b.r[1][3], b.r[2][3] } - from) + to;
    for (size_t i = 0; i < 3; ++i) o.r[i][3] = t[i];
    return o;
}
inline float ScaleOf(const skin::Bone34& b) { return std::sqrt(b.r[0][0] * b.r[0][0] + b.r[1][0] * b.r[1][0] + b.r[2][0] * b.r[2][0]); }

struct Leg { V hip, knee, ankle, ball; };
inline Leg LegOf(const std::vector<skin::Bone34>& m, const Bind& bind, int side, const Skeleton& k = kSantaBones) {
    const size_t* i = k.leg[side];
    return { At(m[i[0]], bind[i[0]]), At(m[i[1]], bind[i[1]]), At(m[i[2]], bind[i[2]]), At(m[i[3]], bind[i[3]]) };
}
// Are these Santa's bones in the order we think? A joint is in the same place seen from both bones that meet there.
inline bool IsSkeleton(const std::vector<skin::Bone34>& m, const Bind& bind, const Skeleton& b = kSantaBones) {
    if (m.size() < b.bones || bind.size() < b.bones) return false;
    const float s = ScaleOf(m[b.pelvis]);
    if (!(s > 0.3f && s < 4.f)) return false;
    for (const auto& leg : b.leg) {
        if (Len(At(m[b.pelvis], bind[leg[0]]) - At(m[leg[0]], bind[leg[0]])) > 0.06f * s) return false;
        for (int k = 0; k < 3; ++k)   // (the steps may stretch a leg by a tenth)
            if (Len(At(m[leg[k]], bind[leg[k + 1]]) - At(m[leg[k + 1]], bind[leg[k + 1]])) > 0.06f * s) return false;
    }
    return true;
}

// The floor under one boot, in model units and axes: its height over the floor he stands on, and which way it faces.
struct Ground { float up = 0.f; V n{ 0, 1, 0 }; };

// Lowers the body so the lower boot can reach, bends the legs so each ankle is as high over its own floor as it was over
// the flat one, and tilts a boot that is down to lie on it. A leg never gets longer.
inline void Fit(std::vector<skin::Bone34>& m, const Bind& bind, const Ground (&g)[2], const Skeleton& sk = kSantaBones) {
    const float s = ScaleOf(m[sk.pelvis]);
    const Leg was[2] = { LegOf(m, bind, 0, sk), LegOf(m, bind, 1, sk) };
    // The hips go with the slope as far as a body does (his shins are short: the knees alone can't make up for much).
    const V mid = (was[0].hip + was[1].hip) * 0.5f, across = was[0].hip - was[1].hip;
    const float tip = std::clamp(std::atan2(g[0].up - g[1].up, std::max(0.05f * s, Len(across))) * 0.68f, -0.4f, 0.4f);
    const Mat roll = FromTo(across, V{ across[0], across[1] + std::tan(tip) * Len(across), across[2] });
    V hips[2];
    for (int k = 0; k < 2; ++k) hips[k] = mid + Mul(roll, was[k].hip - mid);
    float drop = std::max({ 0.f, -g[0].up - (was[0].hip[1] - hips[0][1]), -g[1].up - (was[1].hip[1] - hips[1][1]) });
    for (int k = 0; k < 2; ++k) {   // never so low that the other boot would go through its floor
        const float l1 = Len(was[k].knee - was[k].hip), l2 = Len(was[k].ankle - was[k].knee);
        drop = std::min(drop, std::max(0.f, hips[k][1] - was[k].ankle[1] - g[k].up - 1.04f * std::fabs(l1 - l2)));
    }
    for (size_t i = 0; i < m.size(); ++i) {
        if (i == sk.pelvis) m[i] = Move(m[i], roll, mid, mid);
        m[i].r[1][3] -= drop;
    }
    for (int side = 0; side < 2; ++side) {
        const Leg& w = was[side];
        const size_t* ix = sk.leg[side];
        const V hip = hips[side] - V{ 0, drop, 0 };
        const float lift = std::min(w.ankle[1] - sk.ankleHigh * s, w.ball[1] - sk.ballHigh * s) / s;
        const float down = 1.f - Ease(0.02f, 0.09f, lift);       // 1 = on the floor
        const V n = Norm(V{ g[side].n[0] * down, g[side].n[1], g[side].n[2] * down });
        const Mat tilt = FromTo({ 0, 1, 0 }, n);
        // The ankle stays over its spot, as far off the slope as it was off the flat floor (leaning it out with the boot
        // would take it out of the short leg's reach).
        V ankle{ w.ankle[0], g[side].up + w.ankle[1] / n[1], w.ankle[2] };

        const V a = w.knee - w.hip, b = w.ankle - w.knee, whole = w.ankle - w.hip;
        const float l1 = Len(a), l2 = Len(b), longest = std::max(Len(whole), (l1 + l2) * 0.998f);
        V way = ankle - hip;
        const float dist = std::clamp(Len(way), std::min(Len(whole), std::fabs(l1 - l2) * 1.02f), longest);
        way = Norm(way);
        ankle = hip + way * dist;
        // Turn the leg as a whole, then bend the knee the way it was bent (toward the boot's tip when it was straight).
        const Mat turn = FromTo(whole, way);
        const V ta = Mul(turn, a), tb = Mul(turn, b);
        V bend = ta - way * Dot(ta, way);
        const V ahead = Mul(turn, V{ w.ball[0] - w.ankle[0], 0.f, w.ball[2] - w.ankle[2] });
        const V front = Norm(ahead - way * Dot(ahead, way));
        bend = bend + front * (std::max(0.f, 0.02f * s - Dot(bend, front)) * Ease(0.f, 0.02f * s, Len(whole) - dist));
        if (Len(bend) < 1e-5f) bend = front;
        bend = Norm(bend - way * Dot(bend, way));
        const float c = std::clamp((l1 * l1 + dist * dist - l2 * l2) / (2.f * l1 * dist), -1.f, 1.f);
        const V knee = hip + way * (l1 * c) + bend * (l1 * std::sqrt(std::max(0.f, 1.f - c * c)));
        // (the bones were lowered with the body: so are their old joints)
        m[ix[0]] = Move(m[ix[0]], Mul(FromTo(ta, knee - hip), turn), w.hip - V{ 0, drop, 0 }, hip);
        m[ix[1]] = Move(m[ix[1]], Mul(FromTo(tb, ankle - knee), turn), w.knee - V{ 0, drop, 0 }, knee);
        for (int k = 2; k < 5; ++k) if (ix[k] < m.size()) m[ix[k]] = Move(m[ix[k]], tilt, w.ankle - V{ 0, drop, 0 }, ankle);
    }
}

// ---- from the rays to a Ground ----
struct Probe { bool hit = false; float up = 0.f; V n{ 0, 1, 0 }; };   // over the floor he stands on; n is the surface's normal
// Heel and ball of one boot (metres): on a slope the plane under the ankle, on a step the higher of the two.
inline Ground Choose(const Probe& heel, const Probe& ball, V heelAt, V ballAt, V ankleAt) {
    const auto usable = [](const Probe& p) { return p.hit && p.up > -0.26f && p.up < 0.24f && p.n[1] > 0.6f; };
    const bool h = usable(heel), b = usable(ball);
    if (!h && !b) return {};
    const bool useBall = b && (!h || ball.up > heel.up + 0.002f);
    const Probe& p = useBall ? ball : heel;
    const V at = useBall ? ballAt : heelAt;
    if (p.n[1] > 0.9985f) return { p.up, { 0, 1, 0 } };   // under 3 degrees
    const float up = p.up - (p.n[0] * (ankleAt[0] - at[0]) + p.n[2] * (ankleAt[2] - at[2])) / p.n[1];
    return { std::clamp(up, -0.26f, 0.24f), p.n };
}
// All four rays on one even floor: whatever its height, he stands as the game has him.
inline bool Even(const Probe (&p)[2][2]) {
    for (const auto& boot : p)
        for (const Probe& q : boot) if (!q.hit || q.n[1] <= 0.9985f || std::fabs(q.up - p[0][0].up) > 0.008f) return false;
    return true;
}
// Follows what the rays say, one boot each.
struct Follow {
    Ground now[2];
    void Step(const Ground (&to)[2], float dt, float tau = 0.05f) {
        const float k = 1.f - std::exp(-dt / tau);
        for (int s = 0; s < 2; ++s) {
            now[s].up += (to[s].up - now[s].up) * k;
            now[s].n = Norm(now[s].n + (to[s].n - now[s].n) * k);
        }
    }
    bool Flat() const {
        for (const Ground& g : now) if (std::fabs(g.up) > 0.004f || g.n[1] < 0.9997f) return false;
        return true;
    }
};

// Scale each weighted region about a shared anatomical pivot. Facial features
// and the hat follow the head, fingers follow the wrist. Leave soles untouched.
// 322 points of his right boot hang on bone 47 too, but the game never uploads it: they went where that register happened to point, and
// the front of the boot was pulled up into a flat grey sheet. The tip goes with the toe. True: there is one bone more now.
inline bool ToeTip(std::vector<skin::Bone34>& m) {
    if (m.size() != kBones) return false;
    const skin::Bone34 toe = m[kBones - 1];
    m.push_back(toe);
    return true;
}
inline void Tailor(std::vector<skin::Bone34>& m,const Bind& bind){
    if(m.size()<kBones || bind.size()<kBones)return;
    auto shape=[&](int first,int last,int anchor,float x,float y,float z){
        const V p=bind[anchor];
        const float scale[]={x,y,z};
        for(int i=first;i<=last && size_t(i)<m.size();++i)for(auto& r:m[i].r)
            for(int j=0;j<3;++j){
                r[3]+=r[j]*p[j]*(1-scale[j]);
                r[j]*=scale[j];
            }
    };
    shape(1,3,2,1.055f,1.0f,1.065f);
    // Pad the sleeves across the arm without lengthening the reach.
    // In the bind pose both arms extend along X.
    for (int shoulder : {5,18}) {
        shape(shoulder,shoulder,shoulder,1.f,1.065f,1.065f);
        shape(shoulder+1,shoulder+1,shoulder+1,1.f,1.085f,1.085f);
    }
    shape(7,11,7,1.075f,1.075f,1.075f);
    shape(20,24,20,1.075f,1.075f,1.075f);
    // Preserve the tie in the palm, add volume towards the sack's base.
    shape(13,15,12,1.085f,1.075f,1.025f);
    shape(26,37,26,1.04f,1.035f,1.04f);
    shape(31,31,31,1.095f,1.095f,1.095f); // pompom
    shape(40,42,40,1.055f,1.f,1.035f);
    shape(45,47,45,1.055f,1.f,1.035f);
}
} // namespace scit::anim::footfit
