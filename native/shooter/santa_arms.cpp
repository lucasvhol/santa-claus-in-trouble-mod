// See santa_arms.hpp.
#include "shooter/santa_arms.hpp"

#include "anim/anim_data.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace scit::shooter::arms {
namespace {

template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) std::memcpy(&v, d.data() + p, sizeof v); return v; }

// The inverse of a rigid 4x4 (row-major rows or columns: tried both by the caller) gives where a bone is in the bind pose.
bool Origin(const std::array<float, 16>& m, bool columns, float out[3]) {
    // p' = R p + t maps model space into the bone's; the bone's origin in model space is -R^T t.
    float r[3][3], t[3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) r[i][j] = columns ? m[size_t(j) * 4 + i] : m[size_t(i) * 4 + j];
        t[i] = columns ? m[12 + size_t(i)] : m[size_t(i) * 4 + 3];
    }
    for (int j = 0; j < 3; ++j) out[j] = -(r[0][j] * t[0] + r[1][j] * t[1] + r[2][j] * t[2]);
    return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
}

} // namespace

bool Read(const std::string& d, Model& m, std::string& err) {
    std::vector<santa_anim::Bone> bones;
    if (!santa_anim::ReadSkeleton(d, bones, err)) return false;
    static const uint8_t tail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
    size_t p = 0x34;
    for (uint32_t k = 0; k < At<uint32_t>(d, 0x18); ++k) {
        bool found = false;
        for (size_t q = p; q < p + 512; ++q) {
            const uint32_t nv = At<uint32_t>(d, q), nt = At<uint32_t>(d, q + 4);
            if (!nv || nv > 60000 || !nt || nt > 60000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || std::memcmp(d.data() + f + 1, tail, 8) != 0) continue;
            const uint32_t base = uint32_t(m.v.size());
            for (uint32_t i = 0; i < nt * 3; ++i) m.ix.push_back(base + At<uint16_t>(d, q + 8 + i * 2));
            const size_t verts = f + 9, skin = verts + size_t(nv) * 40 + 8 + 8;
            for (uint32_t i = 0; i < nv; ++i) {
                Vert v{};
                const size_t o = verts + size_t(i) * 32, s = skin + size_t(i) * 8;
                for (int a = 0; a < 3; ++a) { v.p[a] = At<float>(d, o + a * 4); v.n[a] = (At<uint8_t>(d, o + 12 + a) - 128) / 127.f; }
                v.u = At<int16_t>(d, o + 20);
                v.v = At<int16_t>(d, o + 22);
                for (int a = 0; a < 4; ++a) { v.w[a] = At<uint8_t>(d, s + a) / 255.f; v.b[a] = At<uint8_t>(d, s + 4 + a); }
                m.v.push_back(v);
            }
            p = skin + size_t(nv) * 8;
            found = true;
            break;
        }
        if (!found) { err = "santa_claus_01.crf: a mesh part was not found"; return false; }
    }
    std::vector<std::array<float, 16>> inv;
    const uint32_t dir = At<uint32_t>(d, 8), n = At<uint32_t>(d, 16);
    for (uint32_t i = 0; i < n; ++i) {
        if (At<uint32_t>(d, dir + i * 32) != 0xB8FA7643) continue;
        const uint32_t sk = At<uint32_t>(d, dir + i * 32 + 8), nb = At<uint32_t>(d, sk + 4);
        for (uint32_t b = 0; b < nb; ++b) inv.push_back(At<std::array<float, 16>>(d, sk + 8 + size_t(b) * 64));
    }
    if (inv.empty() || m.v.empty()) { err = "santa_claus_01.crf: no skin"; return false; }
    // Which way the matrices are written: the one that puts the bones inside the model's own box.
    float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
    for (const Vert& v : m.v) for (int a = 0; a < 3; ++a) { lo[a] = std::min(lo[a], v.p[a]); hi[a] = std::max(hi[a], v.p[a]); }
    int inside[2] = {};
    for (int way = 0; way < 2; ++way)
        for (const auto& mat : inv) {
            float o[3];
            if (Origin(mat, way == 1, o) && o[0] > lo[0] - 0.1f && o[0] < hi[0] + 0.1f && o[1] > lo[1] - 0.1f && o[1] < hi[1] + 0.1f && o[2] > lo[2] - 0.1f && o[2] < hi[2] + 0.1f) ++inside[way];
        }
    const bool columns = inside[1] > inside[0];
    for (size_t b = 0; b < inv.size(); ++b) {
        BoneInfo bi;
        if (b < bones.size()) { bi.name = bones[b].name; bi.parent = bones[b].parent; }
        Origin(inv[b], columns, bi.at);
        m.bones.push_back(bi);
    }
    return true;
}

namespace {
struct V { float x = 0, y = 0, z = 0; };
V operator-(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V operator+(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V operator*(V a, float k) { return { a.x * k, a.y * k, a.z * k }; }
float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V Cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
V Unit(V a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-9f ? a * (1.f / l) : V{ 0, 0, 1 }; }
// v turned about the unit axis k by `rad`.
V Turn(V v, V k, float rad) {
    const float c = std::cos(rad), s = std::sin(rad);
    return v * c + Cross(k, v) * s + k * (Dot(k, v) * (1.f - c));
}
// A turn about a point: the one that takes the direction `from` to `to` (or by `rad` when `to` is not given).
struct Joint {
    V pivot, axis{ 0, 1, 0 };
    float rad = 0.f;
    V P(V p) const { return pivot + Turn(p - pivot, axis, rad); }
    V N(V n) const { return Turn(n, axis, rad); }
};
Joint Toward(V pivot, V from, V to, float rad = -1.f) {
    Joint j;
    j.pivot = pivot;
    const V a = Cross(Unit(from), Unit(to));
    if (Dot(a, a) < 1e-8f) return j;
    j.axis = Unit(a);
    j.rad = rad >= 0.f ? rad : std::acos(std::clamp(Dot(Unit(from), Unit(to)), -1.f, 1.f));
    return j;
}
}

bool Cut(const Model& m, int side, const Pose& pose, const std::vector<uint8_t>& picture, uint32_t pw, uint32_t ph, Arm& out, std::string& note) {
    const std::string pre = side ? "Bip01L" : "Bip01R";
    const auto bone = [&](const char* nm) { for (size_t i = 0; i < m.bones.size(); ++i) if (m.bones[i].name == pre + nm) return int(i); return -1; };
    const int upper = bone("UpperArm"), fore = bone("Forearm"), hand = bone("Hand");
    const int finger[4] = { bone("Finger0"), bone("Finger1"), bone("Finger2"), bone("Finger3") };
    if (upper < 0 || fore < 0 || hand < 0 || finger[0] < 0 || finger[1] < 0 || finger[2] < 0 || finger[3] < 0) { note = "the arm's bones were not found"; return false; }
    // Into the frame the weapon wants (santa_arms.hpp). The model: y up, he faces -z, his right arm along -x, palms down.
    const auto frame = [side](V p) { return side ? V{ p.x, -p.y, -p.z } : V{ p.y, -p.z, -p.x }; };
    const auto at = [&](int b) { return V{ m.bones[size_t(b)].at[0], m.bones[size_t(b)].at[1], m.bones[size_t(b)].at[2] }; };
    // 0 arm (sleeve), 1 hand, 2 thumb, 3 fingers; -1 not his arm.
    const auto kind = [&](int b) { return b == hand ? 1 : b == finger[0] ? 2 : (b == finger[1] || b == finger[2] || b == finger[3]) ? 3 : (b == upper || b == fore) ? 0 : -1; };
    // The palm: the middle of the hand's own corners, on their under side.
    // (The fur cuff hangs on the hand's bone too and is much wider, so the under side is taken from the fingers.)
    V lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
    for (const Vert& v : m.v) {
        int best = 0;
        for (int a = 1; a < 4; ++a) if (v.w[a] > v.w[best]) best = a;
        if (kind(v.b[best]) != 3) continue;
        lo = { std::min(lo.x, v.p[0]), std::min(lo.y, v.p[1]), std::min(lo.z, v.p[2]) };
        hi = { std::max(hi.x, v.p[0]), std::max(hi.y, v.p[1]), std::max(hi.z, v.p[2]) };
    }
    const V knuckle = (at(finger[1]) + at(finger[2]) + at(finger[3])) * (1.f / 3.f), wrist = at(hand);
    const V palmM{ (wrist.x + knuckle.x) * 0.5f, lo.y, (lo.z + hi.z) * 0.5f };
    const V dirFinger = Unit(frame(knuckle) - frame(wrist)), palmOut = frame(V{ 0, -1, 0 }), dirThumb = frame(V{ 0, 0, -1 });
    const V wristF = frame(wrist - palmM), knuckleF = frame(knuckle - palmM), thumbF = frame(at(finger[0]) - palmM);
    const float kRad = 3.14159265f / 180.f;
    // How far the fingers reach past the knuckles, for their second bend.
    float reach = 0.01f;
    for (const Vert& v : m.v) {
        int best = 0;
        for (int a = 1; a < 4; ++a) if (v.w[a] > v.w[best]) best = a;
        if (kind(v.b[best]) == 3) reach = std::max(reach, Dot(frame(V{ v.p[0], v.p[1], v.p[2] } - knuckle), dirFinger));
    }
    const V bendAxis = Unit(Cross(dirFinger, palmOut));
    const V elbowF = frame(at(fore) - palmM), armDir = Unit(elbowF - wristF);
    const Joint joints[4] = {
        Toward(wristF, dirFinger * -1.f, V{ pose.elbow[0], pose.elbow[1], pose.elbow[2] }),
        Joint{},
        Toward(thumbF, dirThumb, palmOut, pose.thumb * kRad),
        Toward(knuckleF, dirFinger, palmOut, pose.curl * kRad),
    };
    std::vector<int> map(m.v.size(), -1);
    for (size_t i = 0; i < m.v.size(); ++i) {
        const Vert& v = m.v[i];
        float mine = 0.f, all = 0.f, w[4] = {};
        // The fur cuff hangs on the hand's bone, but it is the sleeve's end: behind the wrist it goes with the arm.
        const float ahead = Dot(frame(V{ v.p[0], v.p[1], v.p[2] } - wrist), dirFinger);
        bool cuff = ahead < 0.f;
        if (pw && ph && picture.size() >= size_t(pw) * ph * 4) {
            const float tu = v.u / 65534.f + 0.5f, tv = v.v / 65534.f + 0.5f;
            const uint8_t* q = &picture[(size_t(int((tv - std::floor(tv)) * float(ph)) % int(ph)) * pw + size_t(int((tu - std::floor(tu)) * float(pw)) % int(pw))) * 4];
            cuff = !(q[1] > q[0] + 8 && q[1] > q[2] + 8);   // not the mitten's green: fur, or the sleeve's lining
        }
        for (int a = 0; a < 4; ++a) {
            all += v.w[a];
            int k = kind(v.b[a]);
            if (k == 1 && cuff) k = 0;
            if (k >= 0) { mine += v.w[a]; w[k] += v.w[a]; }
        }
        if (all <= 0.f || mine < 0.5f * all) continue;
        w[0] += all - mine;   // what hangs on the shoulder goes with the sleeve
        const V p = frame(V{ v.p[0], v.p[1], v.p[2] } - palmM), n = frame(V{ v.n[0], v.n[1], v.n[2] });
        // The sleeve and the cuff, slimmer about the arm's own line.
        const float alongArm = Dot(p - wristF, armDir), more = std::max(0.f, alongArm - 0.10f) * (pose.stretch - 1.f);
        const V onLine = wristF + armDir * alongArm, pArm = onLine + (p - onLine) * pose.slim + armDir * (pose.back + more);
        // The fingers' second bend, before the first.
        const float was = Dot(p - knuckleF, dirFinger);
        V pFin = was > 0.f ? p + dirFinger * (was * (pose.longer - 1.f)) : p, nFin = n;
        const float full = reach * pose.longer, along = was > 0.f ? was * pose.longer : was, half = full * 0.46f, soft = full * 0.14f;
        const float tt = std::clamp((along - half + soft) / (2.f * soft), 0.f, 1.f), bend = pose.curl2 * kRad * tt * tt * (3.f - 2.f * tt);
        if (bend > 0.f) {
            const V mid = knuckleF + dirFinger * half + palmOut * Dot(p - knuckleF, palmOut) * 0.f;
            pFin = mid + Turn(pFin - mid, bendAxis, bend);
            nFin = Turn(n, bendAxis, bend);
        }
        // The mitten's own wrist: a narrowing tube that follows the arm back into the cuff, so the fur stands clear
        // of the hand instead of lying over it.
        const float wt = cuff ? 0.f : std::clamp((0.045f - ahead) / 0.07f, 0.f, 1.f), wrap = wt * wt * (3.f - 2.f * wt);
        const V pWrist = onLine + (p - onLine) * (1.f - 0.30f * wrap) + armDir * (pose.back * 0.55f * wrap);
        const float toArm = w[1] * wrap;
        V po, no;
        for (int k = 0; k < 4; ++k) {
            const V pk = k == 0 ? pArm : k == 3 ? pFin : p, nk = k == 3 ? nFin : n;
            const float wk = k == 1 ? w[1] - toArm : w[k];
            po = po + joints[k].P(pk) * (wk / all);
            no = no + joints[k].N(nk) * (wk / all);
        }
        po = po + joints[0].P(pWrist) * (toArm / all);
        no = no + joints[0].N(n) * (toArm / all);
        no = Unit(no);
        if (out.v.size() >= 65000) break;
        map[i] = int(out.v.size());
        po = po * pose.size;
        out.v.push_back({ { po.x, po.y, po.z }, { no.x, no.y, no.z }, v.u / 65534.f + 0.5f, v.v / 65534.f + 0.5f, uint8_t(cuff ? 0 : ahead < 0.012f ? 2 : 1) });
    }
    for (size_t t = 0; t + 2 < m.ix.size(); t += 3) {
        const int a = map[m.ix[t]], b = map[m.ix[t + 1]], c = map[m.ix[t + 2]];
        if (a < 0 || b < 0 || c < 0) continue;
        out.ix.push_back(uint16_t(a)); out.ix.push_back(uint16_t(b)); out.ix.push_back(uint16_t(c));
    }
    char b[320];
    std::snprintf(b, sizeof b, "%s arm: %zu corners, %zu triangles, palm at (%.3f %.3f %.3f), hand %.3f long, fingers %.3f, palm %.3f wide and %.3f thick", side ? "left" : "right", out.v.size(), out.ix.size() / 3,
                  double(palmM.x), double(palmM.y), double(palmM.z), double(std::sqrt(Dot(knuckle - wrist, knuckle - wrist))), double(reach), double(hi.z - lo.z), double(hi.y - lo.y));
    note = b;
    return !out.ix.empty();
}

bool Boot(const Model& m, int side, Arm& out, std::string& note) {
    const std::string pre = side ? "Bip01L" : "Bip01R";
    const auto bone = [&](const char* nm) { for (size_t i = 0; i < m.bones.size(); ++i) if (m.bones[i].name == pre + nm) return int(i); return -1; };
    const int part[4] = { bone("Thigh"), bone("Calf"), bone("Foot"), bone("Toe0") };
    if (part[2] < 0 || part[3] < 0) { note = "the foot's bones were not found"; return false; }
    const float* o = m.bones[size_t(part[2])].at;
    std::vector<int> map(m.v.size(), -1);
    for (size_t i = 0; i < m.v.size(); ++i) {
        const Vert& v = m.v[i];
        float mine = 0.f;
        for (int a = 0; a < 4; ++a) if (std::find(part, part + 4, int(v.b[a])) != part + 4) mine += v.w[a];
        // Boot and rolled edge are the lowest pieces of his picture; his trousers lie above them.
        const float u = v.u / 65534.f + 0.5f, t = v.v / 65534.f + 0.5f;
        if (mine < 0.5f || v.p[1] > 0.22f || t < 0.703f || u < 0.37f || u > 0.89f || out.v.size() >= 65000) continue;
        map[i] = int(out.v.size());
        // The model: y up, he faces -z, his right along -x. Half a turn about y.
        out.v.push_back({ { o[0] - v.p[0], v.p[1] - o[1], o[2] - v.p[2] }, { -v.n[0], v.n[1], -v.n[2] }, u, t, 0 });
    }
    for (size_t t = 0; t + 2 < m.ix.size(); t += 3) {
        const int a = map[m.ix[t]], b = map[m.ix[t + 1]], c = map[m.ix[t + 2]];
        if (a < 0 || b < 0 || c < 0) continue;
        out.ix.push_back(uint16_t(a)); out.ix.push_back(uint16_t(b)); out.ix.push_back(uint16_t(c));
    }
    note = std::string(side ? "left" : "right") + " boot: " + std::to_string(out.v.size()) + " corners, " + std::to_string(out.ix.size() / 3) + " triangles";
    return out.ix.size() > 300;
}

} // namespace scit::shooter::arms
