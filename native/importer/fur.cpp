// The Deluxe rabbit's own work on his old model: joints that bend softly, eyelids, and a coat of painted strokes that lie the way fur does.
#include "importer/fur.hpp"

#include "anim/life.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <set>

namespace scit::importer {
namespace {
constexpr float kPi = 3.14159265f;
V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Unit(V3 a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-12f ? a * (1.f / l) : V3{ 0, -1, 0 }; }
float Ease(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
std::tuple<int, int, int> At(V3 p) { return { int(std::lround(p.x * 20000)), int(std::lround(p.y * 20000)), int(std::lround(p.z * 20000)) }; }
int Heaviest(const ModelVertex& v) { int k = 0; for (int q = 1; q < 4; ++q) if (v.w[q] > v.w[k]) k = q; return v.bone[k]; }
bool Has(const std::string& s, const char* t) { return s.find(t) != std::string::npos; }
enum Kind : uint8_t { kNone, kFur, kEye, kBasket, kBow };
struct Texel { float du = 0, dv = 0, dim = 0, pale = 0; uint8_t kind = kNone; };
} // namespace

V3 JointOf(const ModelBone& b) {   // where it is in the unposed model
    const Mat& m = b.bind;
    // The old bones carry a scale: solve p * M = 0 with M's rows square to each other.
    V3 p{};
    float* o = &p.x;
    for (int i = 0; i < 3; ++i) {
        const float *r = &m[size_t(i) * 4], l = r[0] * r[0] + r[1] * r[1] + r[2] * r[2];
        o[i] = l > 1e-12f ? -(m[12] * r[0] + m[13] * r[1] + m[14] * r[2]) / l : 0.f;
    }
    return p;
}

void SoftenJoints(Model& m, int rounds) {
    std::map<std::tuple<int, int, int>, int> id;
    std::vector<std::vector<float>> w;
    const size_t nb = m.bones.size();
    for (auto& p : m.parts) for (auto& v : p.v) {
        auto [it, fresh] = id.emplace(At(v.p), int(w.size()));
        if (!fresh) continue;
        w.emplace_back(nb, 0.f);
        for (int q = 0; q < 4; ++q) w.back()[size_t(v.bone[q])] += v.w[q];
    }
    std::vector<std::set<int>> near_(w.size());
    for (auto& p : m.parts) for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
        int c[3];
        for (size_t k = 0; k < 3; ++k) c[k] = id[At(p.v[p.index[t + k]].p)];
        for (int k = 0; k < 3; ++k) if (c[k] != c[(k + 1) % 3]) { near_[size_t(c[k])].insert(c[(k + 1) % 3]); near_[size_t(c[(k + 1) % 3])].insert(c[k]); }
    }
    for (int r = 0; r < rounds; ++r) {
        auto next = w;
        for (size_t i = 0; i < w.size(); ++i) {
            if (near_[i].empty()) continue;
            const float k = 0.55f / float(near_[i].size());
            for (size_t b = 0; b < nb; ++b) {
                float s = 0;
                for (int j : near_[i]) s += w[size_t(j)][b];
                next[i][b] = w[i][b] * 0.45f + s * k;
            }
        }
        w.swap(next);
    }
    for (auto& p : m.parts) for (auto& v : p.v) {
        const auto& s = w[size_t(id[At(v.p)])];
        std::vector<std::pair<float, int>> o;
        for (size_t b = 0; b < nb; ++b) if (s[b] > 0.004f) o.push_back({ s[b], int(b) });
        std::sort(o.rbegin(), o.rend());
        if (o.empty()) continue;
        o.resize(4);
        const float sum = o[0].first + o[1].first + o[2].first + o[3].first;
        for (size_t q = 0; q < 4; ++q) { v.w[q] = o[q].first / sum; v.bone[q] = o[q].second; }
    }
}

// A lid over each eyeball, wide open: a shell that turns about the eyeball's middle. It hangs on the eyebrow's bone, which carries nothing in
// the old model and which no clip moves (anim/life.hpp turns it).
void AddLids(Model& m) {
    if (m.parts.empty()) return;
    ModelPart& p = m.parts[0];
    for (int side = 0; side < 2; ++side) {
        int ball = -1, brow = -1;
        for (size_t i = 0; i < m.bones.size(); ++i) {
            if (m.bones[i].name == (side ? "Cone02" : "Cone01")) ball = int(i);
            if (m.bones[i].name == (side ? "KnochenAugenbraun2" : "KnochenAugenbraun1")) brow = int(i);
        }
        if (ball < 0 || brow < 0) return;
        V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
        for (auto& v : p.v) if (Heaviest(v) == ball) { lo = { std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z) }; hi = { std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z) }; }
        const V3 mid = (lo + hi) * 0.5f;
        const float R = (hi.x - lo.x) * 0.5f;
        const uint32_t first = uint32_t(p.v.size());
        anim::life::Lid({ mid.x, mid.y, mid.z }, R, anim::life::kLidOpenRosso, first, [&](anim::footfit::V at, anim::footfit::V n, float along, float across) {
            ModelVertex v;
            v.p = { at[0], at[1], at[2] };
            v.n = { n[0], n[1], n[2] };
            const bool edge = along < 0.1f;
            v.u = edge ? kLash[0] : 0.450f + 0.04f * across;
            v.v = edge ? kLash[1] : 0.190f + 0.04f * along;
            v.bone[0] = brow;
            v.w[0] = 1.f;
            p.v.push_back(v);
        }, [&](uint32_t a, uint32_t b, uint32_t c) { for (uint32_t q : { a, b, c }) p.index.push_back(q); });
    }
}

// ---- the coat ----
bool PaintCoat(const Model& m, Picture& pic, Picture& shine) {
    if (m.parts.empty() || pic.w < 256) return false;
    const ModelPart& p = m.parts[0];
    const int W = pic.w, H = pic.h;
    const size_t nb = m.bones.size(), nv = p.v.size();
    std::vector<V3> joint(nb), way(nb);
    std::vector<uint8_t> kind(nb, kFur);
    int head = -1;
    for (size_t i = 0; i < nb; ++i) {
        joint[i] = JointOf(m.bones[i]);
        const std::string& n = m.bones[i].name;
        if (n == "Bip01Head") head = int(i);
        if (Has(n, "Cone")) kind[i] = kEye;
        else if (n == "Box02") kind[i] = kBow;
        else if (n == "Object01") kind[i] = kBasket;
    }
    if (head < 0) return false;
    for (size_t i = 0; i < nb; ++i) {   // which way the hair lies on what a bone carries: on toward the next joint
        const std::string& n = m.bones[i].name;
        way[i] = { 0, -1, 0 };
        for (size_t j = 0; j < nb; ++j) if (m.bones[j].parent == int(i) && kind[j] == kFur) { way[i] = Unit(joint[j] - joint[i]); break; }
        if (Has(n, "Ponytail") || Has(n, "Finger") || Has(n, "Tail1") || Has(n, "Toe01")) way[i] = Unit(joint[i] - joint[size_t(std::max(0, m.bones[i].parent))]);
        if (Has(n, "Spine") || Has(n, "Pelvis") || n == "Bip01") way[i] = { 0, -1, 0 };
        if (Has(n, "Finger")) for (size_t j = 0; j < nb; ++j) if (int(j) == m.bones[i].parent) way[i] = way[j] = Unit(joint[i] - joint[j]);
    }
    V3 nose{ 0, 0, 1e9f };
    for (auto& v : p.v) if (Heaviest(v) == head && v.p.z < nose.z) nose = v.p;
    // Which way, how much light reaches it, and what it is, for every corner.
    std::vector<V3> lie(nv);
    std::vector<float> dim(nv, 0.f), size(nv, 0.f), pale(nv, 0.f);
    std::vector<uint8_t> what(nv);
    for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
        const V3 a = p.v[p.index[t]].p, e = p.v[p.index[t + 1]].p - a, f = p.v[p.index[t + 2]].p - a;
        const V3 c{ e.y * f.z - e.z * f.y, e.z * f.x - e.x * f.z, e.x * f.y - e.y * f.x };
        for (size_t k = 0; k < 3; ++k) size[p.index[t + k]] += std::sqrt(Dot(c, c)) / 6.f;
    }
    for (size_t i = 0; i < nv; ++i) {
        const auto& v = p.v[i];
        what[i] = kind[size_t(Heaviest(v))];
        V3 d{};
        for (int q = 0; q < 4; ++q) if (v.w[q] > 0) {
            const V3 b = v.bone[q] == head ? Unit(Unit(v.p - nose) + V3{ 0, -0.25f, 0.35f }) : way[size_t(v.bone[q])];
            d = d + b * v.w[q];
        }
        d = d - v.n * Dot(d, v.n);
        lie[i] = Unit(d + V3{ 0, -0.02f, 0 });
        if (what[i] != kFur) continue;
        for (int q = 0; q < 4; ++q) if (Has(m.bones[size_t(v.bone[q])].name, "Ponytail13") || Has(m.bones[size_t(v.bone[q])].name, "Ponytail23")) pale[i] = std::max(pale[i], v.w[q] * Ease(0.375f, 0.47f, v.p.y));   // white tips
        float s = 0;
        for (size_t j = 0; j < nv; ++j) {
            const V3 r = p.v[j].p - v.p;
            const float l2 = Dot(r, r);
            if (l2 < 1e-5f || l2 > 0.09f) continue;
            const float l = std::sqrt(l2), c1 = Dot(v.n, r) / l, c2 = -Dot(p.v[j].n, r) / l;
            if (c1 > 0.05f && c2 > 0.05f) s += size[j] * c1 * c2 / (kPi * l2 + size[j]) * (1.f - Ease(0.12f, 0.3f, l));
        }
        dim[i] = std::min(1.f, s * 1.3f);
    }
    std::vector<Texel> map(size_t(W) * H);
    for (size_t t = 0; t + 2 < p.index.size(); t += 3) {
        const uint32_t ix[3] = { p.index[t], p.index[t + 1], p.index[t + 2] };
        const auto &A = p.v[ix[0]], &B = p.v[ix[1]], &C = p.v[ix[2]];
        const float ax = A.u * W, ay = A.v * H, bx = B.u * W, by = B.v * H, cx = C.u * W, cy = C.v * H, area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        if (std::fabs(area) < 0.5f) continue;
        // What one texel to the right / down is on the body; and from a way on the body back to the picture.
        const V3 e1 = B.p - A.p, e2 = C.p - A.p, U = (e1 * (cy - ay) - e2 * (by - ay)) * (1.f / area), V = (e2 * (bx - ax) - e1 * (cx - ax)) * (1.f / area);
        const float uu = Dot(U, U), vv = Dot(V, V), uv = Dot(U, V), det = uu * vv - uv * uv;
        if (det < 1e-20f) continue;
        const int x0 = std::max(0, int(std::min({ ax, bx, cx })) - 1), x1 = std::min(W - 1, int(std::max({ ax, bx, cx })) + 1), y0 = std::max(0, int(std::min({ ay, by, cy })) - 1), y1 = std::min(H - 1, int(std::max({ ay, by, cy })) + 1);
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float fx = x + 0.5f, fy = y + 0.5f, wb = ((fx - ax) * (cy - ay) - (fy - ay) * (cx - ax)) / area, wc = ((bx - ax) * (fy - ay) - (by - ay) * (fx - ax)) / area, wa = 1 - wb - wc;
            if (wa < -0.02f || wb < -0.02f || wc < -0.02f) continue;
            Texel& o = map[size_t(y) * W + x];
            const float dm = wa * dim[ix[0]] + wb * dim[ix[1]] + wc * dim[ix[2]];
            if (o.kind) { o.dim = std::min(o.dim, dm); continue; }
            const V3 d = lie[ix[0]] * wa + lie[ix[1]] * wb + lie[ix[2]] * wc;
            const float du = Dot(d, U), dv = Dot(d, V);
            o.du = (du * vv - dv * uv) / det; o.dv = (dv * uu - du * uv) / det;
            const float l = std::sqrt(o.du * o.du + o.dv * o.dv);
            if (l > 1e-9f) { o.du /= l; o.dv /= l; }
            o.dim = dm;
            o.pale = wa * pale[ix[0]] + wb * pale[ix[1]] + wc * pale[ix[2]];
            o.kind = what[ix[0]];
        }
    }
    // The coat's own colours, evened out: the old picture's steps and its dark blots (between the legs, under the arms) go, its marks stay.
    const auto coat = [&](size_t i) {
        const int r = pic.px[i * 4], g = pic.px[i * 4 + 1], b = pic.px[i * 4 + 2], hi = std::max({ r, g, b }), lo = std::min({ r, g, b });
        return map[i].kind == kFur ? (r > b ? 1.f - Ease(34.f, 60.f, float(hi - lo)) : 1.f) * ((int(i % size_t(W)) > W * 42 / 100 && int(i / size_t(W)) < H * 2 / 5) || (int(i % size_t(W)) > W * 36 / 100 && int(i / size_t(W)) > H / 5 && int(i / size_t(W)) < H * 44 / 100) ? Ease(58.f, 96.f, float(lo)) : Ease(34.f, 74.f, float(lo))) : 0.f;
    };
    std::vector<float> fur(size_t(W) * H);
    for (size_t i = 0; i < fur.size(); ++i) fur[i] = coat(i);
    const Picture was = pic;
    std::vector<float> base(size_t(W) * H * 3);
    {
        const int r = W / 170;
        std::vector<float> sum(size_t(W) * H * 4), tmp = sum;
        for (size_t i = 0; i < fur.size(); ++i) { for (size_t c = 0; c < 3; ++c) sum[i * 4 + c] = float(was.px[i * 4 + c]) * fur[i]; sum[i * 4 + 3] = fur[i]; }
        for (int pass = 0; pass < 2; ++pass) {
            for (int along = 0; along < 2; ++along) {
                const int n = along ? H : W, lines = along ? W : H;
                for (int l = 0; l < lines; ++l) {
                    float run[4]{};
                    const auto at = [&](int k) { return (along ? size_t(k) * W + l : size_t(l) * W + k) * 4; };
                    for (int k = -r; k < n; ++k) {
                        if (k + r < n) for (size_t c = 0; c < 4; ++c) run[c] += sum[at(k + r) + c];
                        if (k - r - 1 >= 0) for (size_t c = 0; c < 4; ++c) run[c] -= sum[at(k - r - 1) + c];
                        if (k >= 0) for (size_t c = 0; c < 4; ++c) tmp[at(k) + c] = run[c];
                    }
                }
                sum.swap(tmp);
            }
        }
        for (size_t i = 0; i < fur.size(); ++i) {
            const float n = std::max(1e-3f, sum[i * 4 + 3]);
            float c[3], l = 0;
            for (size_t k = 0; k < 3; ++k) { c[k] = fur[i] > 0.01f ? sum[i * 4 + k] / n : float(was.px[i * 4 + k]); l += c[k] / 3.f; }
            // White muzzle, belly and paws stay creamy; the coat is a warm silver, a clear step darker, so his markings read again.
            const float cream = std::max(map[i].pale, 1.f - Ease(7.f, 24.f, c[2] - (c[0] + c[1]) * 0.5f)), light = std::max(l, 178.f + 0.25f * (l - 178.f)) / 255.f;
            const float to[2][3] = { { 168.f, 158.f, 160.f }, { 232.f, 222.f, 204.f } };
            const float up = (0.50f + 0.62f * light) * (1.f - 0.10f * cream * (1.f - light)) - 0.34f * std::max(0.f, map[i].dim - 0.10f);
            for (size_t k = 0; k < 3; ++k) base[i * 3 + k] = (to[0][k] + (to[1][k] - to[0][k]) * cream) * up;
        }
    }
    std::vector<float> out(size_t(W) * H * 3);
    for (size_t i = 0; i < fur.size(); ++i) for (size_t c = 0; c < 3; ++c) out[i * 3 + c] = float(was.px[i * 4 + c]) * (1.f - fur[i]) + base[i * 3 + c] * fur[i];
    std::mt19937 rng(2004);
    std::uniform_real_distribution<float> any(0.f, 1.f);
    const float unit = float(W) / 2048.f;
    struct Pass { int per; float length, width, tone, spread, alpha; } passes[] = {
        { 2600, 130.f, 13.f, 0.62f, 0.06f, 0.75f }, { 1700, 105.f, 10.f, 1.18f, 0.06f, 0.80f }, { 900, 66.f, 5.0f, 0.68f, 0.09f, 0.70f }, { 700, 58.f, 4.2f, 1.30f, 0.07f, 0.75f } };
    for (const Pass& s : passes) {
        const size_t n = size_t(double(W) * H / (double(s.per) * unit * unit));
        for (size_t k = 0; k < n; ++k) {
            float x = any(rng) * W, y = any(rng) * H;
            const float tone = s.tone + (any(rng) - 0.5f) * 2.f * s.spread, len = s.length * unit * (0.6f + 0.8f * any(rng)), wide = s.width * unit * (0.7f + 0.6f * any(rng)), curl = (any(rng) - 0.5f) * 0.5f;
            size_t at = size_t(y) * W + size_t(x);
            if (fur[at] < 0.5f) continue;
            float px = map[at].du, py = map[at].dv;
            for (float l = 0; l < len; l += 1.f) {
                if (x < 1 || y < 1 || x >= W - 1 || y >= H - 1) break;
                at = size_t(y) * W + size_t(x);
                const Texel& q = map[at];
                if (fur[at] < 0.3f || q.du * px + q.dv * py < 0.2f) break;   // another piece of him
                px = q.du; py = q.dv;
                const float f = l / len, half = 0.5f * wide * std::sin(kPi * std::pow(f, 0.7f)) + 0.35f, turn = curl * (f - 0.3f), dx = px - py * turn, dy = py + px * turn;
                for (float o = -half; o <= half; o += 0.7f) {
                    const int ix = int(x - dy * o), iy = int(y + dx * o);
                    if (ix < 0 || iy < 0 || ix >= W || iy >= H) continue;
                    const size_t j = size_t(iy) * W + ix;
                    const float a = s.alpha * 0.45f * fur[j] * (1.f - std::fabs(o) / (half + 0.7f)) * std::min(1.f, 6.f * (1.f - f));
                    for (size_t c = 0; c < 3; ++c) out[j * 3 + c] += (std::min(255.f, base[j * 3 + c] * tone) - out[j * 3 + c]) * a;
                }
                x += dx; y += dy;
            }
        }
    }
    // Inside the ears: rose instead of orange, softer at the edge. And how much each stuff shines: fur hardly, eyes and nose do.
    shine = pic;
    for (size_t i = 0; i < fur.size(); ++i) {
        float* c = &out[i * 3];
        const float r = was.px[i * 4], g = was.px[i * 4 + 1], b = was.px[i * 4 + 2], u = float(i % size_t(W)) / W, v = float(i / size_t(W)) / H;
        if (map[i].kind == kFur && u > 0.40f && u < 0.70f && v > 0.40f && v < 0.84f) {
            const float o = Ease(12.f, 50.f, r - b);
            const float l = (r * 0.5f + g * 0.35f + b * 0.15f) / 172.f, rose[3] = { 240.f, 168.f, 158.f };
            for (size_t k = 0; k < 3; ++k) c[k] += (rose[k] * std::clamp(0.62f + 0.42f * l, 0.f, 1.06f) - c[k]) * o * 0.88f;
        }
        const float l = (c[0] + c[1] + c[2]) / 3.f;
        const uint8_t k = map[i].kind;
        const bool noseHere = k == kFur && fur[i] < 0.5f && r > g + 24.f && u > 0.8f && v < 0.34f;
        const float s = k == kEye ? 0.9f : noseHere ? 0.7f : k == kBow ? 0.55f : k == kBasket ? 0.16f : 0.02f;
        for (size_t q = 0; q < 3; ++q) {
            pic.px[i * 4 + q] = uint8_t(std::clamp(c[q], 0.f, 255.f));
            shine.px[i * 4 + q] = uint8_t(std::clamp(s * (k == kEye ? 150.f : k == kFur && !noseHere ? 255.f : l * 0.8f), 0.f, 255.f));
        }
    }
    // Past the edge of each piece its colour goes on, so that nothing of the old ground shows in the seams or far away.
    std::vector<uint8_t> done(fur.size()), next;
    for (size_t i = 0; i < done.size(); ++i) done[i] = map[i].kind != kNone;
    for (int ring = 0; ring < W / 85; ++ring) {
        next = done;
        for (int y = 1; y < H - 1; ++y) for (int x = 1; x < W - 1; ++x) {
            const size_t i = size_t(y) * W + x;
            if (done[i]) continue;
            int n = 0, a[3]{}, b[3]{};
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const size_t j = size_t(y + dy) * W + size_t(x + dx);
                if (!done[j]) continue;
                ++n;
                for (size_t c = 0; c < 3; ++c) { a[c] += pic.px[j * 4 + c]; b[c] += shine.px[j * 4 + c]; }
            }
            if (!n) continue;
            for (size_t c = 0; c < 3; ++c) { pic.px[i * 4 + c] = uint8_t(a[c] / n); shine.px[i * 4 + c] = uint8_t(b[c] / n); }
            next[i] = 1;
        }
        done.swap(next);
    }
    return true;
}
} // namespace scit::importer
