#include "importer/model.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <numeric>
#include <set>
#include <tuple>

namespace scit::importer {
namespace {
constexpr float kPi = 3.14159265f;
V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
V3 Unit(V3 a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-12f ? a * (1.f / l) : V3{ 0, 1, 0 }; }

Mat Identity() { Mat m{}; m[0] = m[5] = m[10] = m[15] = 1; return m; }
Mat Mul(const Mat& a, const Mat& b) {
    Mat r{};
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) for (int k = 0; k < 4; ++k) r[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
    return r;
}
V3 Point(V3 p, const Mat& m) {
    return { p.x * m[0] + p.y * m[4] + p.z * m[8] + m[12], p.x * m[1] + p.y * m[5] + p.z * m[9] + m[13], p.x * m[2] + p.y * m[6] + p.z * m[10] + m[14] };
}
V3 Dir(V3 p, const Mat& m) { return { p.x * m[0] + p.y * m[4] + p.z * m[8], p.x * m[1] + p.y * m[5] + p.z * m[9], p.x * m[2] + p.y * m[6] + p.z * m[10] }; }
float Det3(const Mat& m) { return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]); }
Mat InverseRigid(const Mat& m) {   // rotation + translation only
    Mat r = Identity();
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) r[i * 4 + j] = m[j * 4 + i];
    for (int j = 0; j < 3; ++j) r[12 + j] = -(m[12] * r[j] + m[13] * r[4 + j] + m[14] * r[8 + j]);
    return r;
}
Mat FromNumbers(const std::vector<double>& v, size_t at) {
    Mat m = Identity();
    if (at + 16 <= v.size()) for (size_t i = 0; i < 16; ++i) m[i] = float(v[at + i]);
    return m;
}
std::string TextureKey(std::string s) {
    s = Key(s);
    if (const auto p = s.find_last_of("/:"); p != std::string::npos) s = s.substr(p + 1);
    if (const auto p = s.find_last_of('.'); p != std::string::npos) s.resize(p);
    s.erase(std::remove(s.begin(), s.end(), '#'), s.end());
    return s;
}

// The old exporter swapped each bone's Y and Z on the way; the HD rig (the same Biped) has them as they were. In the HD
// axes the shipped clips and the mod's own animations fit the old characters.
const Mat kAxes = { 1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1 };

// The CAF's quaternion q reads as the matrix rows: M[i][j] = (column rotation of q)[i][j].
santa_anim::Vec4 Quat(const Mat& m) {
    const float a = m[0], b = m[5], c = m[10], t = a + b + c;
    santa_anim::Vec4 q{};
    if (t > 0) { const float s = std::sqrt(t + 1) * 2; q = { (m[9] - m[6]) / s, (m[2] - m[8]) / s, (m[4] - m[1]) / s, s / 4 }; }
    else if (a > b && a > c) { const float s = std::sqrt(1 + a - b - c) * 2; q = { s / 4, (m[1] + m[4]) / s, (m[2] + m[8]) / s, (m[9] - m[6]) / s }; }
    else if (b > c) { const float s = std::sqrt(1 + b - a - c) * 2; q = { (m[1] + m[4]) / s, s / 4, (m[6] + m[9]) / s, (m[2] - m[8]) / s }; }
    else { const float s = std::sqrt(1 + c - a - b) * 2; q = { (m[2] + m[8]) / s, (m[6] + m[9]) / s, s / 4, (m[4] - m[1]) / s }; }
    float n = 0;
    for (float v : q) n += v * v;
    for (float& v : q) v /= std::sqrt(n);
    return q;
}
Mat FromQuat(const santa_anim::Vec4& q) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    Mat m = Identity();
    m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y - z * w); m[2] = 2 * (x * z + y * w);
    m[4] = 2 * (x * y + z * w); m[5] = 1 - 2 * (x * x + z * z); m[6] = 2 * (y * z - x * w);
    m[8] = 2 * (x * z - y * w); m[9] = 2 * (y * z + x * w); m[10] = 1 - 2 * (x * x + y * y);
    return m;
}
V3 RowScale(const Mat& m) {
    auto l = [&](int i) { return std::sqrt(m[i] * m[i] + m[i + 1] * m[i + 1] + m[i + 2] * m[i + 2]); };
    return { l(0), l(4), l(8) };
}
Mat Unscaled(Mat m, V3 s) {
    const float f[3] = { s.x, s.y, s.z };
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m[i * 4 + j] /= std::max(f[i], 1e-6f);
    return m;
}

void CollectMeshes(const XNode& n, const Mat& world, std::vector<std::pair<const XNode*, Mat>>& out) {
    for (auto& k : n.kids) {
        if (k->type == "Frame") {
            const XNode* t = k->Kid("FrameTransformMatrix");
            CollectMeshes(*k, t ? Mul(FromNumbers(t->num, 0), world) : world, out);
        } else if (k->type == "Mesh") out.push_back({ k.get(), world });
    }
}
void CollectFrames(const XNode& n, int parent, std::vector<Frame>& out) {
    for (auto& k : n.kids) {
        if (k->type != "Frame") continue;
        const XNode* t = k->Kid("FrameTransformMatrix");
        out.push_back({ k->name, parent, t ? FromNumbers(t->num, 0) : Identity() });
        CollectFrames(*k, int(out.size()) - 1, out);
    }
}
struct PosKey {
    int x, y, z;
    explicit PosKey(V3 p) : x(int(std::lround(p.x * 20000))), y(int(std::lround(p.y * 20000))), z(int(std::lround(p.z * 20000))) {}
    auto operator<=>(const PosKey&) const = default;
};
} // namespace

std::vector<Frame> Frames(const XNode& root) { std::vector<Frame> f; CollectFrames(root, -1, f); return f; }

uint32_t BoneHash(const std::string& s) {
    uint32_t h = 0;
    for (unsigned char c : s) { h ^= c; for (int i = 0; i < 8; ++i) h = (h >> 1) ^ (h & 1 ? 0xEDB88320u : 0u); }
    return h;
}
std::string BoneName(const std::string& o) { std::string s = o; s.erase(std::remove(s.begin(), s.end(), '_'), s.end()); return s; }

bool BuildModel(const XNode& x, float scale, Model& out, std::string& err) {
    out = {};
    std::vector<std::pair<const XNode*, Mat>> meshes;
    CollectMeshes(x, Identity(), meshes);
    if (meshes.empty()) { err = "no mesh"; return false; }
    const auto frames = Frames(x);
    std::map<std::string, int> frameOf;
    for (size_t i = 0; i < frames.size(); ++i) frameOf.emplace(frames[i].name, int(i));
    bool skinned = false;
    std::vector<int> boneOf(frames.size(), -1);
    std::map<int, Mat> bindOf;   // frame -> model to bone
    for (auto& [m, _] : meshes) for (auto& k : m->kids) if (k->type == "SkinWeights" && !k->str.empty()) {
        auto f = frameOf.find(k->str[0]);
        if (f == frameOf.end() || k->num.empty()) continue;
        const size_t n = size_t(k->num[0]);
        if (k->num.size() < 1 + n * 2 + 16) { err = "short skin"; return false; }
        skinned = true;
        Mat b = FromNumbers(k->num, 1 + n * 2);
        for (int i = 12; i < 15; ++i) b[size_t(i)] *= scale;
        bindOf[f->second] = b;
    }
    if (skinned) {
        std::set<int> keep;
        for (auto& [f, _] : bindOf) for (int i = f; i >= 0; i = frames[size_t(i)].parent) keep.insert(i);
        // The old file's own root carries nothing but the body's place: it goes into the first bone.
        for (auto it = keep.begin(); it != keep.end();) {
            if (frames[size_t(*it)].parent < 0 && !bindOf.count(*it) && frames[size_t(*it)].name.rfind("Bip", 0) != 0) it = keep.erase(it);
            else ++it;
        }
        std::vector<int> order;
        // The Biped first: the HD game takes bone 0 as the body.
        for (int f : keep) if (frames[size_t(f)].name.rfind("Bip", 0) == 0) { order.push_back(f); break; }
        for (int f : keep) if (order.empty() || f != order[0]) order.push_back(f);
        for (int f : order) {
            ModelBone b;
            b.name = BoneName(frames[size_t(f)].name);
            b.frame = f;
            for (int p = frames[size_t(f)].parent; p >= 0; p = frames[size_t(p)].parent) if (boneOf[size_t(p)] >= 0) { b.parent = boneOf[size_t(p)]; break; }
            if (b.parent < 0 && !out.bones.empty()) b.parent = 0;
            b.bind = bindOf.count(f) ? bindOf[f] : Mat{};   // (0: not skinned to; made from the pose in BuildClips)
            boneOf[size_t(f)] = int(out.bones.size());
            out.bones.push_back(b);
        }
    }
    std::map<std::string, size_t> partOf;
    for (auto& [m, world0] : meshes) {
        const bool sk = m->Kid("SkinWeights") != nullptr;
        if (skinned && !sk) continue;   // (helpers beside a skinned body)
        const Mat world = sk ? Identity() : world0;
        const auto& a = m->num;
        if (a.empty()) continue;
        const size_t nv = size_t(a[0]);
        if (nv > 65535 || a.size() < 2 + nv * 3) { err = "short mesh"; return false; }
        std::vector<ModelVertex> base(nv);
        for (size_t i = 0; i < nv; ++i) base[i].p = Point(V3{ float(a[1 + i * 3]), float(a[2 + i * 3]), float(a[3 + i * 3]) }, world) * scale;
        for (auto& k : m->kids) if (k->type == "SkinWeights" && !k->str.empty()) {
            auto f = frameOf.find(k->str[0]);
            if (f == frameOf.end()) continue;
            const size_t n = size_t(k->num[0]);
            for (size_t i = 0; i < n; ++i) {
                const size_t v = size_t(k->num[1 + i]);
                const float w = float(k->num[1 + n + i]);
                if (v >= nv || w <= 0) continue;
                int slot = 0;
                for (int q = 1; q < 4; ++q) if (base[v].w[q] < base[v].w[slot]) slot = q;
                if (w > base[v].w[slot]) { base[v].w[slot] = w; base[v].bone[slot] = boneOf[size_t(f->second)]; }
            }
        }
        if (sk) for (auto& v : base) {
            float s = v.w[0] + v.w[1] + v.w[2] + v.w[3];
            if (s <= 0) { v.w[0] = 1; s = 1; }
            for (float& w : v.w) w /= s;
        }
        if (const XNode* t = m->Kid("MeshTextureCoords"); t && t->num.size() >= 1 + nv * 2)
            for (size_t i = 0; i < nv; ++i) { base[i].u = float(t->num[1 + i * 2]); base[i].v = float(t->num[2 + i * 2]); }
        // Faces (of 3 corners or more), their materials and their own normals.
        std::vector<std::vector<uint32_t>> face, faceN;
        auto readFaces = [](const std::vector<double>& s, size_t p, std::vector<std::vector<uint32_t>>& f) {
            if (p >= s.size()) return;
            const size_t n = size_t(s[p++]);
            for (size_t i = 0; i < n && p < s.size(); ++i) {
                const size_t c = size_t(s[p++]);
                if (c > 64 || p + c > s.size()) return;
                f.emplace_back();
                for (size_t k = 0; k < c; ++k) f.back().push_back(uint32_t(s[p++]));
            }
        };
        readFaces(a, 1 + nv * 3, face);
        std::vector<V3> normals;
        if (const XNode* n = m->Kid("MeshNormals"); n && !n->num.empty()) {
            const size_t c = size_t(n->num[0]);
            if (n->num.size() >= 1 + c * 3) {
                for (size_t i = 0; i < c; ++i) normals.push_back(Unit(Dir({ float(n->num[1 + i * 3]), float(n->num[2 + i * 3]), float(n->num[3 + i * 3]) }, world)));
                readFaces(n->num, 1 + c * 3, faceN);
            }
        }
        std::vector<std::string> tex;
        std::vector<int> faceMat(face.size(), 0);
        if (const XNode* l = m->Kid("MeshMaterialList")) {
            for (auto& k : l->kids) if (k->type == "Material") { const XNode* t = k->Kid("TextureFilename"); tex.push_back(t && !t->str.empty() ? TextureKey(t->str[0]) : ""); }
            for (size_t i = 0; i < face.size() && l->num.size() > 2; ++i) faceMat[i] = int(l->num[2 + std::min(i, l->num.size() - 3)]);
        }
        const bool flip = Det3(world) < 0;
        std::map<std::tuple<size_t, uint32_t, int, int, int>, uint32_t> seen;
        for (size_t f = 0; f < face.size(); ++f) {
            const std::string t = size_t(faceMat[f]) < tex.size() ? tex[size_t(faceMat[f])] : "";
            auto [it, fresh] = partOf.emplace(t, out.parts.size());
            if (fresh) { out.parts.emplace_back(); out.parts.back().texture = t; }
            ModelPart& p = out.parts[it->second];
            std::vector<uint32_t> ids;
            bool ok = face[f].size() >= 3;
            for (uint32_t c : face[f]) ok = ok && c < nv;
            if (!ok) continue;
            const V3 flat = Unit(Cross(base[face[f][1]].p - base[face[f][0]].p, base[face[f][2]].p - base[face[f][0]].p));
            for (size_t c = 0; c < face[f].size(); ++c) {
                ModelVertex v = base[face[f][c]];
                v.n = f < faceN.size() && c < faceN[f].size() && faceN[f][c] < normals.size() ? normals[faceN[f][c]] : flat;
                const auto key = std::make_tuple(it->second, face[f][c], int(v.n.x * 500), int(v.n.y * 500), int(v.n.z * 500));
                auto [s, isNew] = seen.emplace(key, uint32_t(p.v.size()));
                if (isNew) p.v.push_back(v);
                ids.push_back(s->second);
            }
            for (size_t c = 2; c < ids.size(); ++c) {
                if (ids[0] == ids[c - 1] || ids[0] == ids[c] || ids[c - 1] == ids[c]) continue;
                p.index.push_back(ids[0]);
                p.index.push_back(ids[flip ? c : c - 1]);
                p.index.push_back(ids[flip ? c - 1 : c]);
            }
        }
        // (seen is per mesh: vertices of two meshes are never shared)
    }
    out.parts.erase(std::remove_if(out.parts.begin(), out.parts.end(), [](const ModelPart& p) { return p.index.empty(); }), out.parts.end());
    if (out.parts.empty()) { err = "no triangles"; return false; }
    return true;
}

void Smooth(Model& m, float crease) {
    const float limit = std::cos(crease * kPi / 180);
    std::map<PosKey, std::vector<V3>> at;   // area-weighted face normals round each point
    for (auto& p : m.parts) for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
        const V3 a = p.v[p.index[t]].p, b = p.v[p.index[t + 1]].p, c = p.v[p.index[t + 2]].p;
        const V3 n = Cross(b - a, c - a);
        for (int k = 0; k < 3; ++k) at[PosKey(p.v[p.index[t + k]].p)].push_back(n);
    }
    for (auto& p : m.parts) for (auto& v : p.v) {
        V3 s{};
        for (const V3& n : at[PosKey(v.p)]) if (Dot(Unit(n), v.n) > limit) s = s + n;
        if (Dot(s, s) > 1e-16f) v.n = Unit(s);
    }
}

void Refine(Model& m) {
    for (auto& p : m.parts) {
        std::vector<uint32_t> out;
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> mid;
        auto middle = [&](uint32_t a, uint32_t b) {
            const auto key = std::minmax(a, b);
            auto [it, fresh] = mid.emplace(key, uint32_t(p.v.size()));
            if (!fresh) return it->second;
            const ModelVertex A = p.v[a], B = p.v[b];
            ModelVertex v = A;
            const V3 e = B.p - A.p;
            const float len2 = Dot(e, e);
            // The cubic through both ends, square to their normals, at its middle.
            v.p = (A.p + B.p) * 0.5f + (B.n * Dot(e, B.n) - A.n * Dot(e, A.n)) * 0.125f;
            V3 n = A.n + B.n;
            const float k = len2 > 1e-12f ? Dot(e, n) / len2 : 0;
            v.n = Unit(n - e * k * 0.75f);
            v.u = (A.u + B.u) / 2; v.v = (A.v + B.v) / 2;
            std::map<int, float> w;
            for (int q = 0; q < 4; ++q) { w[A.bone[q]] += A.w[q] / 2; w[B.bone[q]] += B.w[q] / 2; }
            std::vector<std::pair<float, int>> s;
            for (auto [bone, x] : w) s.push_back({ x, bone });
            std::sort(s.rbegin(), s.rend());
            s.resize(4);
            const float sum = s[0].first + s[1].first + s[2].first + s[3].first;
            for (int q = 0; q < 4; ++q) { v.w[q] = sum > 0 ? s[size_t(q)].first / sum : float(q == 0); v.bone[q] = s[size_t(q)].second; }
            p.v.push_back(v);
            return it->second;
        };
        for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
            const uint32_t a = p.index[t], b = p.index[t + 1], c = p.index[t + 2];
            const uint32_t ab = middle(a, b), bc = middle(b, c), ca = middle(c, a);
            for (uint32_t i : { a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca }) out.push_back(i);
        }
        p.index = std::move(out);
    }
}

void Unwrap(Model& m) {
    for (auto& p : m.parts) {
        const size_t nt = p.index.size() / 3;
        std::vector<int> axis(nt), root(nt);
        std::iota(root.begin(), root.end(), 0);
        auto find = [&](int a) { while (root[size_t(a)] != a) a = root[size_t(a)] = root[size_t(root[size_t(a)])]; return a; };
        std::map<std::pair<PosKey, PosKey>, std::vector<int>> edges;
        for (size_t t = 0; t < nt; ++t) {
            const V3 a = p.v[p.index[t * 3]].p, b = p.v[p.index[t * 3 + 1]].p, c = p.v[p.index[t * 3 + 2]].p;
            const V3 n = Cross(b - a, c - a);
            const float x = std::fabs(n.x), y = std::fabs(n.y) * 1.02f, z = std::fabs(n.z);
            axis[t] = y >= x && y >= z ? (n.y > 0 ? 2 : 3) : x >= z ? (n.x > 0 ? 0 : 1) : (n.z > 0 ? 4 : 5);
            const PosKey k[3] = { PosKey(a), PosKey(b), PosKey(c) };
            for (int e = 0; e < 3; ++e) edges[std::minmax(k[e], k[(e + 1) % 3])].push_back(int(t));
        }
        for (auto& [_, l] : edges) for (size_t i = 1; i < l.size(); ++i)
            for (size_t j = 0; j < i; ++j) if (axis[size_t(l[i])] == axis[size_t(l[j])]) root[size_t(find(l[i]))] = find(l[j]);
        struct Chart { float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }, x = 0, y = 0; };
        std::map<int, Chart> charts;
        auto flat = [&](V3 q, int ax, float o[2]) {
            o[0] = ax < 2 ? q.z : q.x;
            o[1] = ax == 2 || ax == 3 ? q.z : q.y;
        };
        float area = 0, widest = 0;
        for (size_t t = 0; t < nt; ++t) for (int k = 0; k < 3; ++k) {
            float o[2];
            flat(p.v[p.index[t * 3 + size_t(k)]].p, axis[t], o);
            Chart& c = charts[find(int(t))];
            for (int j = 0; j < 2; ++j) { c.lo[j] = std::min(c.lo[j], o[j]); c.hi[j] = std::max(c.hi[j], o[j]); }
        }
        for (auto& [_, c] : charts) { area += (c.hi[0] - c.lo[0]) * (c.hi[1] - c.lo[1]); widest = std::max({ widest, c.hi[0] - c.lo[0], c.hi[1] - c.lo[1] }); }
        std::vector<Chart*> order;
        for (auto& [_, c] : charts) order.push_back(&c);
        std::sort(order.begin(), order.end(), [](const Chart* a, const Chart* b) { return a->hi[1] - a->lo[1] > b->hi[1] - b->lo[1]; });
        float side = std::max(std::sqrt(area), widest) * 1.05f;
        for (int tries = 0; tries < 60; ++tries, side *= 1.05f) {   // shelves
            const float gap = side * 0.04f;
            float x = gap, y = gap, row = 0;
            bool fits = true;
            for (Chart* c : order) {
                const float w = c->hi[0] - c->lo[0], h = c->hi[1] - c->lo[1];
                if (x + w + gap > side) { x = gap; y += row + gap; row = 0; }
                if (x + w + gap > side || y + h + gap > side) { fits = false; break; }
                c->x = x; c->y = y;
                x += w + gap;
                row = std::max(row, h);
            }
            if (fits) break;
        }
        std::vector<ModelVertex> v;
        std::map<std::pair<uint32_t, int>, uint32_t> made;
        for (size_t t = 0; t < nt; ++t) {
            const int r = find(int(t));
            const Chart& c = charts[r];
            for (size_t k = 0; k < 3; ++k) {
                uint32_t& ix = p.index[t * 3 + k];
                auto [it, fresh] = made.emplace(std::make_pair(ix, r), uint32_t(v.size()));
                if (fresh) {
                    ModelVertex q = p.v[ix];
                    float o[2];
                    flat(q.p, axis[t], o);
                    q.lu = std::clamp((o[0] - c.lo[0] + c.x) / side, 0.f, 1.f);
                    q.lv = std::clamp((o[1] - c.lo[1] + c.y) / side, 0.f, 1.f);
                    v.push_back(q);
                }
                ix = it->second;
            }
        }
        p.v = std::move(v);
        p.lightSide = side;
    }
}

// ---- .crf ---------------------------------------------------------------------------------------------------
namespace {
struct Out {
    std::string s;
    template <class T> void P(const T& v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }
    void U(uint32_t v) { P(v); }
    void F(float v) { P(v); }
    void V(V3 v) { P(v.x); P(v.y); P(v.z); }
    void Tag(const char* t) { for (int i = 3; i >= 0; --i) s += t[i]; }   // stored backwards
    void Str(const std::string& t) { U(uint32_t(t.size())); s += t; }
};
struct Bounds {
    V3 lo{ 1e30f, 1e30f, 1e30f }, hi{ -1e30f, -1e30f, -1e30f };
    void Add(V3 p) { lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) }; hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) }; }
    void Write(Out& o) const { o.V(lo); o.V(hi); }
};
uint8_t Pack8(float v) { return uint8_t(std::clamp(int(std::lround(v * 127)) + 128, 1, 255)); }
int16_t PackUv(float v) { return int16_t(std::clamp(int(std::lround((v - 0.5f) * 65534)), -32767, 32767)); }

void SkinBytes(const ModelVertex& v, const std::vector<int>& slot, Out& o) {
    int w[4], sum = 0, big = 0;
    for (int k = 0; k < 4; ++k) { w[k] = int(std::lround(v.w[k] * 255)); sum += w[k]; if (w[k] > w[big]) big = k; }
    w[big] += 255 - sum;
    for (int k = 0; k < 4; ++k) o.s += char(w[k]);
    for (int k = 0; k < 4; ++k) o.s += char(w[k] ? slot[size_t(v.bone[k])] : 0);
}
struct Welded { std::vector<V3> pos, nrm; std::vector<ModelVertex> src; std::vector<uint32_t> index; };
Welded Weld(const Model& m, bool byNormal) {
    Welded w;
    std::map<std::tuple<PosKey, int, int, int>, uint32_t> at;
    for (auto& p : m.parts) for (uint32_t i : p.index) {
        const auto& v = p.v[i];
        const auto key = byNormal ? std::make_tuple(PosKey(v.p), int(v.n.x * 60), int(v.n.y * 60), int(v.n.z * 60)) : std::make_tuple(PosKey(v.p), 0, 0, 0);
        auto [it, fresh] = at.emplace(key, uint32_t(w.pos.size()));
        if (fresh) { w.pos.push_back(v.p); w.nrm.push_back(v.n); w.src.push_back(v); }
        w.index.push_back(it->second);
    }
    return w;
}
struct Node { V3 lo, hi; uint32_t left = 0, right = 0; int32_t parent = -1; uint32_t depth = 0, first = 0, count = 0; };
void Tree(const std::vector<V3>& pos, std::vector<uint32_t>& ix, std::vector<Node>& nodes, uint32_t first, uint32_t count, int parent, uint32_t depth) {
    const size_t me = nodes.size();
    Bounds b;
    for (uint32_t i = first; i < first + count; ++i) b.Add(pos[ix[i]]);
    Node n;
    n.lo = b.lo; n.hi = b.hi; n.parent = parent; n.depth = depth; n.first = first; n.count = count;
    nodes.push_back(n);
    if (count <= 36 || depth > 24) return;   // twelve triangles in a leaf, like the game's own
    const V3 d = b.hi - b.lo;
    const int ax = d.x >= d.y && d.x >= d.z ? 0 : d.y >= d.z ? 1 : 2;
    struct T { uint32_t i[3]; float c; };
    std::vector<T> t(count / 3);
    for (size_t k = 0; k < t.size(); ++k) {
        float c = 0;
        for (size_t j = 0; j < 3; ++j) { t[k].i[j] = ix[first + k * 3 + j]; const V3 q = pos[t[k].i[j]]; c += ax == 0 ? q.x : ax == 1 ? q.y : q.z; }
        t[k].c = c;
    }
    std::stable_sort(t.begin(), t.end(), [](const T& a, const T& c) { return a.c < c.c; });
    for (size_t k = 0; k < t.size(); ++k) for (size_t j = 0; j < 3; ++j) ix[first + k * 3 + j] = t[k].i[j];
    const uint32_t half = uint32_t(t.size() / 2) * 3;
    nodes[me].left = uint32_t(nodes.size());
    Tree(pos, ix, nodes, first, half, int(me), depth + 1);
    nodes[me].right = uint32_t(nodes.size());
    Tree(pos, ix, nodes, first + half, count - half, int(me), depth + 1);
}
} // namespace

std::string WriteCrf(const Model& m, const WriteOptions& opt) {
    const bool sk = !m.bones.empty();
    Bounds all;
    for (auto& p : m.parts) for (auto& v : p.v) all.Add(v.p);
    // The game leaves out what has its box outside the picture. The old heroes' vertices lie around their middle and the bones lift
    // them onto their feet, so the box of the vertices ends at their waist: at the edge of the picture, and from their own eyes, they
    // were gone. The HD Santa's box goes from his feet to his hat; so does theirs.
    const auto stand = [&opt](Bounds& b) { if (opt.hero) { b.Add({ -0.9f, -0.05f, -0.9f }); b.Add({ 0.9f, 1.4f, 0.9f }); } };
    stand(all);
    // Meshes of 16-bit indices: a part with more vertices than that would have to be split (none of the old models comes near).
    Out mf, pal;
    mf.U(0xFFFF8008u);
    mf.U(uint32_t(m.parts.size()));
    all.Write(mf);
    pal.U(uint32_t(m.parts.size()));
    for (size_t k = 0; k < m.parts.size(); ++k) {
        const ModelPart& p = m.parts[k];
        std::vector<int> slot(std::max<size_t>(1, m.bones.size()), 0);
        if (sk) {
            // Every bone in its own place (as the shipped creatures have it; the mod's skinning relies on it).
            pal.U(uint32_t(m.bones.size()));
            for (size_t b = 0; b < m.bones.size(); ++b) { slot[b] = int(b); pal.P(uint16_t(b)); }
        }
        std::vector<V3> tan(p.v.size());
        std::vector<float> hand(p.v.size());
        for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
            const auto &a = p.v[p.index[t]], &b = p.v[p.index[t + 1]], &c = p.v[p.index[t + 2]];
            const float s1 = b.u - a.u, s2 = c.u - a.u, t1 = b.v - a.v, t2 = c.v - a.v, r = s1 * t2 - s2 * t1;
            if (std::fabs(r) < 1e-12f) continue;
            const V3 tg = Unit((((b.p - a.p) * t2) - ((c.p - a.p) * t1)) * (r > 0 ? 1.f : -1.f));
            for (int q = 0; q < 3; ++q) { tan[p.index[t + size_t(q)]] = tan[p.index[t + size_t(q)]] + tg; hand[p.index[t + size_t(q)]] += r > 0 ? 1.f : -1.f; }
        }
        Bounds b;
        mf.U(uint32_t(p.v.size()));
        mf.U(uint32_t(p.index.size() / 3));
        for (uint32_t i : p.index) mf.P(uint16_t(i));
        mf.s += char(sk ? 3 : 2);
        mf.U(0x0C018021u); mf.U(32);
        for (size_t i = 0; i < p.v.size(); ++i) {
            const auto& v = p.v[i];
            b.Add(v.p);
            mf.V(v.p);
            for (float c : { v.n.x, v.n.y, v.n.z }) mf.s += char(Pack8(c));
            mf.s += char(255);
            V3 tg = tan[i] - v.n * Dot(tan[i], v.n);
            if (Dot(tg, tg) < 1e-10f) tg = Cross(v.n, std::fabs(v.n.y) < 0.9f ? V3{ 0, 1, 0 } : V3{ 1, 0, 0 });
            tg = Unit(tg);
            for (float c : { tg.x, tg.y, tg.z }) mf.s += char(Pack8(c));
            mf.s += char(hand[i] < 0 ? 1 : 255);
            mf.P(PackUv(v.u)); mf.P(PackUv(v.v));
            mf.P(int16_t(-32767)); mf.P(int16_t(-32767));
            mf.s += "\x80\x80\x80"; mf.s += '\0';
        }
        mf.U(0x80000u); mf.U(8);
        for (auto& v : p.v) { mf.F(v.lu); mf.F(v.lv); }
        if (sk) { mf.U(0xCu); mf.U(8); for (auto& v : p.v) SkinBytes(v, slot, mf); }
        stand(b);
        b.Write(mf);
        mf.s += "sm";
        mf.U(1); mf.U(2);
        mf.Tag("dffs"); mf.Str(opt.colour(p.texture)); mf.U(0);
        mf.Tag("spcl"); mf.Str(opt.shine(p.texture)); mf.U(0);
        if (sk) {
            mf.U(1); mf.Tag("cst2"); for (float c : opt.rim) mf.F(c);
            mf.U(2); mf.Tag("cst2"); mf.F(0.5f); mf.Tag("cst3"); mf.F(1.f);
        } else { mf.U(0); mf.U(0); }
        mf.U(0); mf.U(sk ? 0 : opt.surface);
        mf.U(uint32_t(k));
    }
    {   // the shape alone, for shadows
        const Welded w = Weld(m, true);
        std::vector<int> slot(std::max<size_t>(1, m.bones.size()));
        std::iota(slot.begin(), slot.end(), 0);
        mf.U(uint32_t(w.pos.size())); mf.U(uint32_t(w.index.size() / 3));
        for (uint32_t i : w.index) mf.P(uint16_t(i));
        mf.s += char(sk ? 2 : 1);
        mf.U(0x801u); mf.U(24);
        for (size_t i = 0; i < w.pos.size(); ++i) { mf.V(w.pos[i]); mf.V(w.nrm[i]); }
        if (sk) { mf.U(0xCu); mf.U(8); for (auto& v : w.src) SkinBytes(v, slot, mf); }
        all.Write(mf);
    }
    for (size_t k = 0; k < m.parts.size(); ++k) {
        char name[96]{};
        std::string n = m.parts[k].texture.empty() ? "plain" : m.parts[k].texture;
        n.erase(std::remove(n.begin(), n.end(), '_'), n.end());
        memcpy(name, n.data(), std::min<size_t>(n.size(), 95));
        mf.s += char(k); mf.s += char(1);
        mf.s.append(name, 96);
    }
    mf.s += "\xFF\xFF";

    Welded w = Weld(m, false);
    // Triangles that close up when welded would give the ray tests an empty normal.
    {
        std::vector<uint32_t> keep;
        for (size_t t = 0; t + 2 < w.index.size(); t += 3) {
            const uint32_t a = w.index[t], b = w.index[t + 1], c = w.index[t + 2];
            if (a != b && b != c && a != c) { keep.push_back(a); keep.push_back(b); keep.push_back(c); }
        }
        if (!keep.empty()) w.index = std::move(keep);
    }
    std::vector<Node> nodes;
    Tree(w.pos, w.index, nodes, 0, uint32_t(w.index.size()), -1, 0);
    Out geo, obb, joints, skel;
    geo.s += char(2);
    all.Write(geo);
    geo.U(uint32_t(w.index.size()));
    for (uint32_t i : w.index) geo.U(i);
    geo.U(uint32_t(w.pos.size()));
    for (V3 p : w.pos) { geo.V(p); geo.F(0); }
    obb.s += "bbog"; obb.s += char(3);
    obb.U(uint32_t(nodes.size()));
    for (const Node& n : nodes) {
        const V3 h = (n.hi - n.lo) * 0.5f, c = (n.hi + n.lo) * 0.5f;
        for (float f : { std::max(h.x, 1e-5f), 0.f, 0.f, 0.f, std::max(h.y, 1e-5f), 0.f, 0.f, 0.f, std::max(h.z, 1e-5f) }) obb.F(f);
        obb.V(c);
        obb.U(n.left); obb.U(n.right); obb.P(n.parent); obb.U(n.depth);
        obb.U(n.first / 3); obb.U(n.count / 3);   // triangles, not indices: the ray test reads past the list otherwise
    }
    obb.U(uint32_t(w.index.size() / 3));
    for (uint32_t i : w.index) obb.U(i);
    if (sk) {
        joints.P(uint16_t(w.pos.size()));
        for (auto& v : w.src) {
            for (float x : v.w) joints.F(x);
            for (int q = 0; q < 4; ++q) joints.U(v.w[q] > 0 ? uint32_t(v.bone[q]) : 0u);
        }
        skel.U(1); skel.U(uint32_t(m.bones.size()));
        for (auto& b : m.bones) {
            Mat x = b.bind;
            memcpy(&x[3], &b.parent, 4);
            x[7] = x[11] = x[15] = 0;
            skel.P(x);
        }
        skel.U(uint32_t(m.bones.size()));
        std::vector<std::pair<uint32_t, uint32_t>> byHash;
        for (size_t i = 0; i < m.bones.size(); ++i) byHash.push_back({ BoneHash(m.bones[i].name), uint32_t(i) });
        std::sort(byHash.begin(), byHash.end());
        for (auto [h, i] : byHash) {
            skel.U(h); skel.U(i); skel.Str(m.bones[i].name);
            std::vector<uint32_t> kids;
            for (size_t j = 0; j < m.bones.size(); ++j) if (m.bones[j].parent == int(i)) kids.push_back(uint32_t(j));
            skel.U(uint32_t(kids.size()));
            for (uint32_t j : kids) skel.U(j);
        }
        const Mat one = Identity();
        skel.P(one);
        skel.s += char(1);
    }
    // The file: header, the chunks in this order, their table (sorted by hash), their names.
    struct Chunk { uint32_t hash; const std::string* data; const char* name; };
    std::vector<Chunk> ch;
    ch.push_back({ 0x1B4F7CC7u, &mf.s, "meshfile" });
    if (sk) {
        ch.push_back({ 0xBD9D53A3u, &pal.s, "skininfo" });
        ch.push_back({ 0x485AF799u, &joints.s, "jointmap" });
        ch.push_back({ 0xB8FA7643u, &skel.s, "skeleton" });
    }
    ch.push_back({ 0xCD61E954u, &geo.s, "geomesh" });
    ch.push_back({ 0x4D4A37B0u, &obb.s, "obbtree" });
    Out f;
    f.s = "fknc";
    f.U(1);
    uint32_t total = 0x14;
    std::vector<uint32_t> at;
    for (auto& c : ch) { at.push_back(total); total += uint32_t(c.data->size()); }
    f.U(total); f.U(total + 32 * uint32_t(ch.size() + 1)); f.U(uint32_t(ch.size() + 1));
    for (auto& c : ch) f.s += *c.data;
    std::vector<size_t> order(ch.size());
    std::iota(order.begin(), order.end(), size_t(0));
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return ch[a].hash < ch[b].hash; });
    for (uint32_t v : { 0u, 0u, 0u, 0u, 0xFFFFFFFFu, 1u, uint32_t(ch.size()), 0u }) f.U(v);
    for (size_t i : order) for (uint32_t v : { ch[i].hash, uint32_t(i + 1), at[i], uint32_t(ch[i].data->size()), 0u, 0u, 0u, 0u }) f.U(v);
    f.U(0); f.U(0); f.Str("root node");
    for (size_t i : order) { f.U(uint32_t(i + 1)); f.Str(ch[i].name); f.U(0); }
    return f.s;
}

bool TreeOk(const std::string& f) {
    const auto u = [&](size_t p) { uint32_t v = 0xFFFFFFFFu; if (p + 4 <= f.size()) memcpy(&v, &f[p], 4); return v; };
    if (f.size() < 0x40) return false;
    size_t o = 0;
    for (size_t t = u(8), i = 0; i < u(16) && t + 32 <= f.size(); ++i, t += 32) if (u(t) == 0x4D4A37B0u) o = u(t + 8);
    if (!o) return true;   // none
    const uint32_t n = u(o + 5);
    if (n > f.size() / kTreeNode || o + 9 + n * kTreeNode + 4 > f.size()) return false;
    for (uint32_t i = 0; i < n; ++i) {
        const size_t p = o + 9 + i * kTreeNode;
        for (size_t k = 0; k < 12; ++k) { float x; memcpy(&x, &f[p + k * 4], 4); if (!(std::fabs(x) < 1e6f)) return false; }
        for (size_t k = 12; k < 14; ++k) if (const uint32_t kid = u(p + k * 4); kid && (kid <= i || kid >= n)) return false;
    }
    return true;
}

// ---- .caf ---------------------------------------------------------------------------------------------------
bool BuildClips(const XNode& x, const std::vector<AniClip>& ani, float scale, Model& m, std::vector<santa_anim::Clip>& out, std::string& err) {
    const auto frames = Frames(x);
    std::map<std::string, int> frameOf;
    for (size_t i = 0; i < frames.size(); ++i) frameOf.emplace(frames[i].name, int(i));
    std::vector<int> frameOfNode;
    if (const XNode* set = x.Kid("AnimationSet"))
        for (auto& a : set->kids) if (a->type == "Animation") {
            const XNode* r = a->Kid("ref");
            auto f = r ? frameOf.find(r->name) : frameOf.end();
            frameOfNode.push_back(f == frameOf.end() ? -1 : f->second);
        }
    std::reverse(frameOfNode.begin(), frameOfNode.end());   // the .ani lists them from the last to the first
    if (frameOfNode.empty() || m.bones.empty()) { err = "no animation set"; return false; }
    out.clear();
    std::vector<V3> strip(m.bones.size(), V3{ 1, 1, 1 });
    bool first = true;
    for (const AniClip& c : ani) {
        if (c.size() != frameOfNode.size()) { err = "animation and model differ"; return false; }
        uint32_t last = 0;
        for (auto& t : c) if (!t.empty()) last = std::max(last, t.back().tick);
        const int n = std::max(1, int((last + 80) / 160));
        std::vector<std::vector<Mat>> bone(m.bones.size(), std::vector<Mat>(size_t(n) + 1));
        for (int s = 0; s <= n; ++s) {
            std::vector<Mat> local(frames.size()), world(frames.size());
            for (size_t i = 0; i < frames.size(); ++i) local[i] = frames[i].local;
            for (size_t k = 0; k < c.size(); ++k) {
                if (frameOfNode[k] < 0 || c[k].empty()) continue;
                const auto& t = c[k];
                const float tick = std::min(float(s) * 160.f, float(last));
                size_t j = 0;
                while (j + 1 < t.size() && float(t[j + 1].tick) <= tick) ++j;
                Mat a = t[j].m;
                if (j + 1 < t.size() && tick > float(t[j].tick)) {
                    const Mat& b = t[j + 1].m;
                    const float f = (tick - float(t[j].tick)) / float(t[j + 1].tick - t[j].tick);
                    const V3 sa = RowScale(a), sb = RowScale(b);
                    auto qa = Quat(Unscaled(a, sa));
                    const auto qb = Quat(Unscaled(b, sb));
                    float d = 0, l = 0;
                    for (int q = 0; q < 4; ++q) d += qa[q] * qb[q];
                    for (int q = 0; q < 4; ++q) { qa[q] = qa[q] * (1 - f) + (d < 0 ? -qb[q] : qb[q]) * f; l += qa[q] * qa[q]; }
                    for (float& q : qa) q /= std::sqrt(l);
                    Mat r = FromQuat(qa);
                    const float sc[3] = { sa.x + (sb.x - sa.x) * f, sa.y + (sb.y - sa.y) * f, sa.z + (sb.z - sa.z) * f };
                    for (int i = 0; i < 3; ++i) { for (int q = 0; q < 3; ++q) r[i * 4 + q] *= sc[i]; r[12 + i] = a[12 + i] + (b[12 + i] - a[12 + i]) * f; }
                    a = r;
                }
                local[size_t(frameOfNode[k])] = a;
            }
            for (size_t i = 0; i < frames.size(); ++i) world[i] = frames[i].parent < 0 ? local[i] : Mul(local[i], world[size_t(frames[i].parent)]);
            for (size_t b = 0; b < m.bones.size(); ++b) {
                Mat w = world[size_t(m.bones[b].frame)];
                if (first && s == 0) strip[b] = RowScale(w);
                w = Unscaled(w, RowScale(w));
                for (int i = 12; i < 15; ++i) w[size_t(i)] *= scale;
                bone[b][size_t(s)] = Mul(kAxes, w);
            }
        }
        if (first) for (size_t b = 0; b < m.bones.size(); ++b) {
            Mat& o = m.bones[b].bind;
            if (o[15] == 0.f) { o = InverseRigid(bone[b][0]); continue; }   // (carries no skin: any place will do)
            const float f[3] = { strip[b].x, strip[b].y, strip[b].z };
            for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) o[i * 4 + j] *= f[j];
            o = Mul(o, InverseRigid(kAxes));
        }
        first = false;
        santa_anim::Clip clip;
        clip.duration = float(n) / 30.f;
        clip.loop = 1;
        clip.events = std::string(4, '\0');
        for (size_t b = 0; b < m.bones.size(); ++b) {
            std::vector<santa_anim::Vec4> pos, rot;
            for (int s = 0; s <= n; ++s) {
                const Mat l = m.bones[b].parent < 0 ? bone[b][size_t(s)] : Mul(bone[b][size_t(s)], InverseRigid(bone[size_t(m.bones[b].parent)][size_t(s)]));
                pos.push_back({ l[12], l[13], l[14], 1 });
                auto q = Quat(l);
                if (s) { float d = 0; for (int k = 0; k < 4; ++k) d += q[k] * rot.back()[k]; if (d < 0) for (float& v : q) v = -v; }
                rot.push_back(q);
            }
            for (int kind = 0; kind < 2; ++kind) {
                const auto& v = kind ? rot : pos;
                clip.tracks.push_back({ uint32_t(clip.times.size()), uint32_t(n + 1), uint32_t(kind), BoneHash(m.bones[b].name) });
                for (int s = 0; s <= n; ++s) {
                    const int a = std::max(0, s - 1), z = std::min(n, s + 1);
                    santa_anim::Value k{ v[size_t(s)], {} };
                    for (int j = 0; j < 4; ++j) k.tangent[j] = (v[size_t(z)][j] - v[size_t(a)][j]) * float(n) / float(z - a);
                    clip.times.push_back(float(s) / float(n));
                    clip.values.push_back(k);
                }
            }
        }
        if (!santa_anim::Validate(clip, err)) return false;
        out.push_back(std::move(clip));
    }
    return true;
}

void Rolling(Model& m, V3 pivot, int keys, float seconds, santa_anim::Clip& out) {
    ModelBone b;
    b.name = "Bip01";
    const Mat at = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, pivot.x, pivot.y, pivot.z, 1 };
    b.bind = Mul(InverseRigid(at), InverseRigid(kAxes));
    m.bones = { b };
    for (auto& p : m.parts) for (auto& v : p.v) { v.bone[0] = 0; v.w[0] = 1.f; }
    out = {};
    out.duration = seconds;
    out.loop = 1;
    out.events = std::string(4, '\0');
    std::vector<santa_anim::Vec4> pos, rot;
    for (int s = 0; s <= keys; ++s) {
        const float a = -2.f * 3.14159265f * float(s) / float(keys), co = std::cos(a), si = std::sin(a);
        const Mat turn = { 1, 0, 0, 0, 0, co, si, 0, 0, -si, co, 0, 0, 0, 0, 1 };   // the top goes to -z
        const Mat w = Mul(kAxes, Mul(turn, at));
        pos.push_back({ w[12], w[13], w[14], 1 });
        auto q = Quat(w);
        if (s) { float d = 0; for (int k = 0; k < 4; ++k) d += q[size_t(k)] * rot.back()[size_t(k)]; if (d < 0) for (float& v : q) v = -v; }
        rot.push_back(q);
    }
    for (int kind = 0; kind < 2; ++kind) {
        const auto& v = kind ? rot : pos;
        out.tracks.push_back({ uint32_t(out.times.size()), uint32_t(keys + 1), uint32_t(kind), BoneHash(b.name) });
        for (int s = 0; s <= keys; ++s) {
            const int a = std::max(0, s - 1), z = std::min(keys, s + 1);
            santa_anim::Value k{ v[size_t(s)], {} };
            for (size_t j = 0; j < 4; ++j) k.tangent[j] = (v[size_t(z)][j] - v[size_t(a)][j]) * float(keys) / float(z - a);
            out.times.push_back(float(s) / float(keys));
            out.values.push_back(k);
        }
    }
}
} // namespace scit::importer
