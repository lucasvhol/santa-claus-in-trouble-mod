// See santa_skin.hpp.
#include "anim/santa_skin.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace scit::anim::skin {
namespace {

constexpr float kDeg = 3.14159265358979f / 180.f;

template <class T> bool Get(const std::string& d, size_t at, T& v) {
    if (at + sizeof v > d.size()) return false;
    std::memcpy(&v, d.data() + at, sizeof v);
    return true;
}
template <class T> void Put(std::string& s, T v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }

struct Quat { float x, y, z, w; };

Quat FromRotation(const float m[3][3]) {
    Quat q{};
    const float tr = m[0][0] + m[1][1] + m[2][2];
    if (tr > 0.f) {
        const float s = std::sqrt(tr + 1.f) * 2.f;
        q = { (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, 0.25f * s };
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        const float s = std::sqrt(1.f + m[0][0] - m[1][1] - m[2][2]) * 2.f;
        q = { 0.25f * s, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s, (m[2][1] - m[1][2]) / s };
    } else if (m[1][1] > m[2][2]) {
        const float s = std::sqrt(1.f + m[1][1] - m[0][0] - m[2][2]) * 2.f;
        q = { (m[0][1] + m[1][0]) / s, 0.25f * s, (m[1][2] + m[2][1]) / s, (m[0][2] - m[2][0]) / s };
    } else {
        const float s = std::sqrt(1.f + m[2][2] - m[0][0] - m[1][1]) * 2.f;
        q = { (m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, 0.25f * s, (m[1][0] - m[0][1]) / s };
    }
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n > 0.f) { q.x /= n; q.y /= n; q.z /= n; q.w /= n; }
    if (q.w < 0.f) { q.x = -q.x; q.y = -q.y; q.z = -q.z; q.w = -q.w; }
    return q;
}

void ToRotation(const Quat& q, float m[3][3]) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    m[0][0] = 1 - 2 * (y * y + z * z); m[0][1] = 2 * (x * y - z * w);     m[0][2] = 2 * (x * z + y * w);
    m[1][0] = 2 * (x * y + z * w);     m[1][1] = 1 - 2 * (x * x + z * z); m[1][2] = 2 * (y * z - x * w);
    m[2][0] = 2 * (x * z - y * w);     m[2][1] = 2 * (y * z + x * w);     m[2][2] = 1 - 2 * (x * x + y * y);
}

Quat Slerp(Quat a, Quat b, float f) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.f) { b = { -b.x, -b.y, -b.z, -b.w }; d = -d; }
    float wa = 1.f - f, wb = f;
    if (d < 0.9995f) {
        const float th = std::acos(std::min(d, 1.f)), s = std::sin(th);
        wa = std::sin((1.f - f) * th) / s;
        wb = std::sin(f * th) / s;
    }
    Quat q{ a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb };
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n > 0.f) { q.x /= n; q.y /= n; q.z /= n; q.w /= n; }
    return q;
}

// A bone as scale x rotation + offset.
struct Parts { float scale; Quat q; float t[3]; };
Parts Split(const Bone34& b) {
    Parts p{};
    float n = 0.f;
    for (int c = 0; c < 3; ++c) n += std::sqrt(b.r[0][c] * b.r[0][c] + b.r[1][c] * b.r[1][c] + b.r[2][c] * b.r[2][c]);
    p.scale = n / 3.f;
    float m[3][3];
    const float inv = p.scale > 1e-6f ? 1.f / p.scale : 0.f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) m[i][j] = b.r[i][j] * inv;
    p.q = FromRotation(m);
    for (int i = 0; i < 3; ++i) p.t[i] = b.r[i][3];
    return p;
}
Bone34 Join(const Parts& p) {
    Bone34 b{};
    float m[3][3];
    ToRotation(p.q, m);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) b.r[i][j] = m[i][j] * p.scale;
        b.r[i][3] = p.t[i];
    }
    return b;
}

int16_t Q16(float v, float k) { return int16_t(std::clamp(std::lround(v * k), -32767L, 32767L)); }

} // namespace

// ---- rigid moves ----
Rigid Identity() { return Rigid{ { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, { 0, 0, 0 } }; }

Rigid YawMove(const float from[3], float fromYaw, const float to[3], float toYaw) {
    const float th = (toYaw - fromYaw) * kDeg, c = std::cos(th), s = std::sin(th);
    Rigid m{ { { c, 0, s }, { 0, 1, 0 }, { -s, 0, c } }, { 0, 0, 0 } };
    float rf[3];
    ApplyPoint(Rigid{ { { c, 0, s }, { 0, 1, 0 }, { -s, 0, c } }, { 0, 0, 0 } }, from, rf);
    for (int i = 0; i < 3; ++i) m.t[i] = to[i] - rf[i];
    return m;
}

Rigid Inverse(const Rigid& m) {
    Rigid r{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) r.R[i][j] = m.R[j][i];
    for (int i = 0; i < 3; ++i) r.t[i] = -(r.R[i][0] * m.t[0] + r.R[i][1] * m.t[1] + r.R[i][2] * m.t[2]);
    return r;
}

Rigid Compose(const Rigid& b, const Rigid& a) {
    Rigid r{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) r.R[i][j] = b.R[i][0] * a.R[0][j] + b.R[i][1] * a.R[1][j] + b.R[i][2] * a.R[2][j];
        r.t[i] = b.R[i][0] * a.t[0] + b.R[i][1] * a.t[1] + b.R[i][2] * a.t[2] + b.t[i];
    }
    return r;
}

void ApplyPoint(const Rigid& m, const float p[3], float out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = m.R[i][0] * p[0] + m.R[i][1] * p[1] + m.R[i][2] * p[2] + m.t[i];
}

Bone34 Apply(const Rigid& m, const Bone34& b) {
    Bone34 o{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) o.r[i][j] = m.R[i][0] * b.r[0][j] + m.R[i][1] * b.r[1][j] + m.R[i][2] * b.r[2][j];
        o.r[i][3] += m.t[i];
    }
    return o;
}

// ---- network pose: u8 version 1, u8 count, then per bone u16 scale (1/16384), i16 quaternion xyzw
// (1/32767), i16 offset xyz (1/4096 m: +-8 m) ----
std::string EncodePose(const std::vector<Bone34>& local) {
    std::string s;
    const size_t n = std::min<size_t>(local.size(), kMaxPoseBones);
    s.reserve(2 + n * 16);
    Put(s, uint8_t(1));
    Put(s, uint8_t(n));
    for (size_t i = 0; i < n; ++i) {
        const Parts p = Split(local[i]);
        Put(s, uint16_t(std::clamp(std::lround(p.scale * 16384.f), 0L, 65535L)));
        for (float v : { p.q.x, p.q.y, p.q.z, p.q.w }) Put(s, Q16(v, 32767.f));
        for (float v : p.t) Put(s, Q16(v, 4096.f));
    }
    return s;
}

bool DecodePose(const std::string& blob, std::vector<Bone34>& local) {
    uint8_t ver = 0, n = 0;
    if (!Get(blob, 0, ver) || !Get(blob, 1, n) || ver != 1 || n == 0 || n > kMaxPoseBones || blob.size() != 2 + size_t(n) * 16) return false;
    local.resize(n);
    size_t at = 2;
    for (uint8_t i = 0; i < n; ++i) {
        uint16_t sc = 0;
        int16_t v[7] = {};
        Get(blob, at, sc);
        for (int k = 0; k < 7; ++k) Get(blob, at + 2 + size_t(k) * 2, v[k]);
        at += 16;
        Parts p{};
        p.scale = sc / 16384.f;
        p.q = { v[0] / 32767.f, v[1] / 32767.f, v[2] / 32767.f, v[3] / 32767.f };
        const float qn = std::sqrt(p.q.x * p.q.x + p.q.y * p.q.y + p.q.z * p.q.z + p.q.w * p.q.w);
        if (qn < 0.5f) return false;
        p.q = { p.q.x / qn, p.q.y / qn, p.q.z / qn, p.q.w / qn };
        for (int k = 0; k < 3; ++k) p.t[k] = v[4 + k] / 4096.f;
        local[i] = Join(p);
    }
    return true;
}

bool BlendPoses(const std::vector<Bone34>& a, const std::vector<Bone34>& b, float f, std::vector<Bone34>& out) {
    if (a.size() != b.size() || a.empty()) return false;
    f = std::clamp(f, 0.f, 1.f);
    out.resize(a.size());
    for (size_t i = 0; i < a.size(); ++i) {
        const Parts pa = Split(a[i]), pb = Split(b[i]);
        Parts p{};
        p.scale = pa.scale + (pb.scale - pa.scale) * f;
        p.q = Slerp(pa.q, pb.q, f);
        for (int k = 0; k < 3; ++k) p.t[k] = pa.t[k] + (pb.t[k] - pa.t[k]) * f;
        out[i] = Join(p);
    }
    return true;
}

// ---- register layouts ----
int RegsPerBone(Layout l) { return l == Layout::R34 ? 3 : l == Layout::None ? 0 : 4; }
const char* LayoutName(Layout l) {
    switch (l) {
    case Layout::R34: return "4x3 (3 registers per bone)";
    case Layout::R44T: return "4x4 columns";
    case Layout::R44: return "4x4 rows";
    default: return "none";
    }
}

Layout DetectLayout(const float* regs, uint32_t count) {
    if (!regs) return Layout::None;
    auto bones = [](uint32_t n) { return n >= 40 && n <= 64; };
    if (count % 4 == 0 && bones(count / 4)) {
        // Every 4th register (0, 0, 0, 1): columns; every 4th register's w 1 and the others' w 0: rows.
        bool cols = true, rows = true;
        for (uint32_t b = 0; b < count / 4; ++b) {
            const float* r = regs + size_t(b) * 16;
            cols &= std::fabs(r[12]) < 1e-4f && std::fabs(r[13]) < 1e-4f && std::fabs(r[14]) < 1e-4f && std::fabs(r[15] - 1.f) < 1e-4f;
            rows &= std::fabs(r[3]) < 1e-4f && std::fabs(r[7]) < 1e-4f && std::fabs(r[11]) < 1e-4f && std::fabs(r[15] - 1.f) < 1e-4f;
        }
        if (cols) return Layout::R44T;
        if (rows) return Layout::R44;
    }
    if (count % 3 == 0 && bones(count / 3)) return Layout::R34;
    return Layout::None;
}

bool ReadBone(Layout l, const float* regs, Bone34& out) {
    switch (l) {
    case Layout::R34:
    case Layout::R44T:
        std::memcpy(out.r, regs, sizeof out.r);
        return true;
    case Layout::R44:   // rows of the row-vector matrix: column-vector form is its transpose
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) out.r[i][j] = regs[j * 4 + i];
            out.r[i][3] = regs[12 + i];
        }
        return true;
    default: return false;
    }
}

void WriteBone(Layout l, const Bone34& b, float* regs) {
    switch (l) {
    case Layout::R34:
        std::memcpy(regs, b.r, sizeof b.r);
        break;
    case Layout::R44T:
        std::memcpy(regs, b.r, sizeof b.r);
        regs[12] = regs[13] = regs[14] = 0.f;
        regs[15] = 1.f;
        break;
    case Layout::R44:
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) regs[j * 4 + i] = b.r[i][j];
            regs[12 + i] = b.r[i][3];
        }
        regs[3] = regs[7] = regs[11] = 0.f;
        regs[15] = 1.f;
        break;
    default: break;
    }
}

// ---- the suit ----
SuitMask BuildSuitMask(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    // The suit is a deep, strongly saturated red in large areas; the cheeks are small red spots, the nose
    // and the sack brown, the buckle gold. So: red enough (hue, saturation, soft edges), and part of a
    // connected red area of at least 0.5 % of the texture.
    SuitMask mask;
    auto ramp = [](float v, float a, float b) { return std::clamp((v - a) / (b - a), 0.f, 1.f); };
    const size_t n = size_t(w) * h;
    if (rgba.size() < n * 4 || n == 0) return mask;
    std::vector<float> k(n, 0.f);
    std::vector<float> hue(n, 0.f);
    for (size_t p = 0; p < n; ++p) {
        const float r = rgba[p * 4] / 255.f, g = rgba[p * 4 + 1] / 255.f, b = rgba[p * 4 + 2] / 255.f;
        const float mx = std::max({ r, g, b }), mn = std::min({ r, g, b }), d = mx - mn;
        if (mx < 0.06f || d <= 0.f || mx != r) continue;
        float hh = 60.f * std::fmod((g - b) / d, 6.f);
        if (hh > 180.f) hh -= 360.f;
        if (hh < -180.f) hh += 360.f;
        hue[p] = hh;
        k[p] = ramp(d / mx, 0.5f, 0.62f) * (1.f - ramp(std::fabs(hh), 20.f, 24.f));
    }
    // Connected areas of k > 0.5 (4-neighbours); small ones (cheeks, specks) are left alone.
    std::vector<int32_t> comp(n, -1);
    std::vector<size_t> size;
    std::vector<size_t> stack;
    for (size_t p = 0; p < n; ++p) {
        if (k[p] <= 0.5f || comp[p] >= 0) continue;
        const int32_t id = int32_t(size.size());
        size.push_back(0);
        stack.push_back(p);
        comp[p] = id;
        while (!stack.empty()) {
            const size_t q = stack.back();
            stack.pop_back();
            ++size[size_t(id)];
            const size_t x = q % w, y = q / w;
            const size_t nb[4] = { x > 0 ? q - 1 : q, x + 1 < w ? q + 1 : q, y > 0 ? q - w : q, y + 1 < h ? q + w : q };
            for (size_t m : nb)
                if (m != q && comp[m] < 0 && k[m] > 0.5f) { comp[m] = id; stack.push_back(m); }
        }
    }
    const size_t big = n / 200;
    // Soft edge pixels (k <= 0.5) follow a big area next to them.
    auto inBig = [&](size_t p) { return comp[p] >= 0 && size[size_t(comp[p])] >= big; };
    mask.pixels.reserve(n / 6);
    for (size_t p = 0; p < n; ++p) {
        if (k[p] <= 0.f) continue;
        bool ok = inBig(p);
        if (!ok && comp[p] < 0) {
            const size_t x = p % w, y = p / w;
            for (int dy = -2; dy <= 2 && !ok; ++dy)
                for (int dx = -2; dx <= 2 && !ok; ++dx) {
                    const long xx = long(x) + dx, yy = long(y) + dy;
                    if (xx >= 0 && yy >= 0 && xx < long(w) && yy < long(h)) ok = inBig(size_t(yy) * w + size_t(xx));
                }
        }
        if (ok) mask.pixels.push_back({ uint32_t(p), k[p], hue[p] });
    }
    return mask;
}

size_t RecolourWithMask(std::vector<uint8_t>& rgba, const SuitMask& mask, float hueShift) {
    size_t changed = 0;
    for (const SuitMask::Pixel& m : mask.pixels) {
        uint8_t* px = rgba.data() + size_t(m.index) * 4;
        const float r = px[0] / 255.f, g = px[1] / 255.f, b = px[2] / 255.f;
        const float mx = std::max({ r, g, b }), mn = std::min({ r, g, b }), c = mx - mn;
        const float nh = std::fmod(m.hue + hueShift + 720.f, 360.f);
        const float x = c * (1.f - std::fabs(std::fmod(nh / 60.f, 2.f) - 1.f));
        float rr = 0, gg = 0, bb = 0;
        switch (int(nh / 60.f) % 6) {
        case 0: rr = c; gg = x; break;
        case 1: rr = x; gg = c; break;
        case 2: gg = c; bb = x; break;
        case 3: gg = x; bb = c; break;
        case 4: rr = x; bb = c; break;
        default: rr = c; bb = x; break;
        }
        const float out[3] = { rr + mn, gg + mn, bb + mn }, in[3] = { r, g, b };
        for (int c3 = 0; c3 < 3; ++c3) px[c3] = uint8_t(std::lround((in[c3] + (out[c3] - in[c3]) * m.k) * 255.f));
        if (m.k > 0.5f) ++changed;
    }
    return changed;
}

size_t RecolourSuit(std::vector<uint8_t>& rgba, uint32_t w, uint32_t h, float hueShift) {
    return RecolourWithMask(rgba, BuildSuitMask(rgba, w, h), hueShift);
}

// ---- the mesh ----
bool ParseSkinnedCrf(const std::string& d, std::vector<SkinPart>& parts, std::string& why) {
    static const uint8_t kTail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0x00, 0x00, 0x00 };
    parts.clear();
    uint32_t magic = 0, count = 0;
    if (!Get(d, 0, magic) || magic != 0x636E6B66 || !Get(d, 0x18, count) || count == 0 || count > 64) { why = "not a mesh"; return false; }
    size_t p = 0x34;
    for (uint32_t k = 0; k < count; ++k) {
        size_t at = std::string::npos;
        for (size_t q = p; q + 8 <= d.size() && q < p + 4096; ++q) {
            uint32_t nv = 0, nt = 0;
            Get(d, q, nv);
            Get(d, q + 4, nt);
            if (nv == 0 || nv > 200000 || nt == 0 || nt > 400000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || std::memcmp(d.data() + f + 1, kTail, 8) != 0) continue;
            at = q;
            break;
        }
        if (at == std::string::npos) { why = "part " + std::to_string(k) + " not found"; return false; }
        SkinPart sp;
        Get(d, at, sp.vertices);
        Get(d, at + 4, sp.triangles);
        size_t q = at + 8 + size_t(sp.triangles) * 6;
        if (uint8_t(d[q]) != 3) { why = "part " + std::to_string(k) + " is not skinned"; return false; }
        q += 9;
        const size_t nv = sp.vertices;
        sp.vertexAt = q;
        if (q + nv * 48 + 16 > d.size()) { why = "cut short"; return false; }
        sp.pos.resize(nv);
        sp.nrm.resize(nv);
        sp.uv.resize(nv);
        for (size_t i = 0; i < nv; ++i) {
            const size_t o = q + i * 32;
            std::memcpy(sp.pos[i].data(), d.data() + o, 12);
            for (size_t a = 0; a < 3; ++a) sp.nrm[i][a] = (float(uint8_t(d[o + 12 + a])) - 128.f) / 127.f;
            int16_t uv[2];
            std::memcpy(uv, d.data() + o + 20, 4);
            for (size_t a = 0; a < 2; ++a) sp.uv[i][a] = float(uv[a]) / 65534.f + 0.5f;
        }
        sp.index.resize(size_t(sp.triangles) * 3);
        std::memcpy(sp.index.data(), d.data() + at + 8, sp.index.size() * 2);
        q += nv * 32 + 8 + nv * 8;   // vertices, lightmap UV stream
        uint32_t h0 = 0, h1 = 0;
        Get(d, q, h0);
        Get(d, q + 4, h1);
        if (h0 != 12 || h1 != 8) { why = "no skin stream"; return false; }
        q += 8;
        sp.skinAt = q;
        sp.weight.resize(nv);
        sp.bone.resize(nv);
        for (size_t i = 0; i < nv; ++i) {
            std::memcpy(sp.weight[i].data(), d.data() + q + i * 8, 4);
            std::memcpy(sp.bone[i].data(), d.data() + q + i * 8 + 4, 4);
        }
        q += nv * 8;
        parts.push_back(std::move(sp));
        p = q;
    }
    return true;
}

size_t PolishBoots(std::vector<uint8_t>& rgba, uint32_t w, uint32_t h, const std::string& crf) {
    std::vector<SkinPart> parts;
    std::string why;
    if (rgba.size() < size_t(w) * h * 4 || !ParseSkinnedCrf(crf, parts, why)) return 0;
    const auto ramp = [](float v, float a, float b) { const float t = std::clamp((v - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); };
    // The boots' triangles, drawn into the texture: for each pixel its place on the unposed boot and the way it faces.
    struct Texel { float on = 0.f, y = 0.f, z = 0.f, nx = 0.f, ny = 0.f, nz = 0.f; };   // sums: both boots and both their sides share pixels
    std::vector<Texel> t(size_t(w) * h);
    float low = 1e9f, front = 1e9f, back = -1e9f;
    int x0 = int(w), x1 = -1, y0 = int(h), y1 = -1;
    for (int pass = 0; pass < 2; ++pass)
        for (const SkinPart& p : parts) {
            const auto boot = [&](size_t i) {
                int s = 0;
                for (size_t k = 0; k < 4; ++k) { const int b = p.bone[i][k]; if ((b >= 39 && b <= 42) || (b >= 44 && b <= 47)) s += p.weight[i][k]; }
                return s > 127;
            };
            for (size_t i = 0; i + 2 < p.index.size(); i += 3) {
                const size_t v[3] = { p.index[i], p.index[i + 1], p.index[i + 2] };
                if (v[0] >= p.pos.size() || v[1] >= p.pos.size() || v[2] >= p.pos.size() || !boot(v[0]) || !boot(v[1]) || !boot(v[2])) continue;
                if (pass == 0) {
                    for (size_t k : v) { low = std::min(low, p.pos[k][1]); front = std::min(front, p.pos[k][2]); back = std::max(back, p.pos[k][2]); }
                    continue;
                }
                float X[3], Y[3];
                for (int k = 0; k < 3; ++k) { X[k] = p.uv[v[k]][0] * float(w); Y[k] = p.uv[v[k]][1] * float(h); }
                const float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (Y[1] - Y[0]) * (X[2] - X[0]);
                if (std::fabs(area) < 1e-4f) continue;
                const int ax = std::max(0, int(std::min({ X[0], X[1], X[2] })) - 2), bx = std::min(int(w) - 1, int(std::max({ X[0], X[1], X[2] })) + 2);
                const int ay = std::max(0, int(std::min({ Y[0], Y[1], Y[2] })) - 2), by = std::min(int(h) - 1, int(std::max({ Y[0], Y[1], Y[2] })) + 2);
                const float slack = 1.5f / std::sqrt(std::fabs(area));   // a little over the edges: no seams
                for (int y = ay; y <= by; ++y)
                    for (int x = ax; x <= bx; ++x) {
                        const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
                        const float b = ((fx - X[0]) * (Y[2] - Y[0]) - (fy - Y[0]) * (X[2] - X[0])) / area;
                        const float c = ((X[1] - X[0]) * (fy - Y[0]) - (Y[1] - Y[0]) * (fx - X[0])) / area, a = 1.f - b - c;
                        const float in = std::min({ a, b, c });
                        Texel& o = t[size_t(y) * w + size_t(x)];
                        if (in < -slack) continue;
                        const auto mix = [&](const std::vector<std::array<float, 3>>& f, size_t k) { return a * f[v[0]][k] + b * f[v[1]][k] + c * f[v[2]][k]; };
                        const float part = in < 0.f ? 0.01f : 1.f;
                        o.on += part;
                        o.y += part * mix(p.pos, 1);
                        o.z += part * mix(p.pos, 2);
                        o.ny += part * mix(p.nrm, 1);
                        o.nz += part * mix(p.nrm, 2);
                        const float sx = mix(p.nrm, 0);
                        o.nx += part * std::fabs(sx);
                        x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y);
                    }
            }
        }
    if (x1 < x0) return 0;
    for (Texel& e : t) if (e.on > 0.f) for (float* f : { &e.y, &e.z, &e.nx, &e.ny, &e.nz }) *f /= e.on;
    // The leather's own light and dark, smoothed over a few pixels: what stands out from it gets stronger.
    const int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
    std::vector<float> lum(size_t(bw) * size_t(bh)), k(lum.size());
    for (int y = 0; y < bh; ++y)
        for (int x = 0; x < bw; ++x) {
            const size_t at = size_t(y) * size_t(bw) + size_t(x), q = size_t(y + y0) * w + size_t(x + x0);
            const float r = rgba[q * 4], g = rgba[q * 4 + 1], b = rgba[q * 4 + 2], mx = std::max({ r, g, b }), mn = std::min({ r, g, b });
            lum[at] = (0.3f * r + 0.59f * g + 0.11f * b) / 255.f;
            // Boot: dark and without much colour (his trousers are on some of the same triangles).
            k[at] = t[q].on > 0.f ? (1.f - ramp(mx, 95.f, 125.f)) * (1.f - ramp(mx - mn, 26.f, 44.f)) : 0.f;
        }
    const auto smooth = [&](const std::vector<float>& what, int r) {
        std::vector<float> sum = what, wt = k, out(lum.size());
        for (size_t i = 0; i < sum.size(); ++i) sum[i] *= wt[i];
        for (std::vector<float>* f : { &sum, &wt })
            for (int turn = 0; turn < 2; ++turn)
                for (int dir = 0; dir < 2; ++dir) {
                    const int n = dir ? bh : bw, lines = dir ? bw : bh;
                    std::vector<float> line(static_cast<size_t>(n));
                    for (int l = 0; l < lines; ++l) {
                        const auto at = [&](int i) -> float& { return (*f)[dir ? size_t(i) * size_t(bw) + size_t(l) : size_t(l) * size_t(bw) + size_t(i)]; };
                        float run = 0.f;
                        for (int i = 0; i < std::min(n, r); ++i) run += at(i);
                        for (int i = 0; i < n; ++i) { if (i + r < n) run += at(i + r); if (i - r - 1 >= 0) run -= at(i - r - 1); line[size_t(i)] = run / float(2 * r + 1); }
                        for (int i = 0; i < n; ++i) at(i) = line[size_t(i)];
                    }
                }
        for (size_t i = 0; i < out.size(); ++i) out[i] = wt[i] > 1e-4f ? sum[i] / wt[i] : what[i];
        return out;
    };
    const std::vector<float> fine = smooth(lum, 3), wide = smooth(lum, 22);
    const float length = std::max(0.01f, back - front);
    // The shine, as if lit from above and ahead: broad over the boot, tighter on the toes. Smoothed, so no triangle shows.
    std::vector<float> gleam(lum.size(), 0.f);
    for (int y = 0; y < bh; ++y)
        for (int x = 0; x < bw; ++x) {
            const Texel& e = t[size_t(y + y0) * w + size_t(x + x0)];
            if (e.on <= 0.f) continue;
            const float len = std::max(0.2f, std::sqrt(e.nx * e.nx + e.ny * e.ny + e.nz * e.nz));
            const float n = std::max(0.f, (e.ny * 0.82f - e.nz * 0.57f) / len), toe = ramp(1.f - (e.z - front) / length, 0.45f, 0.8f);
            gleam[size_t(y) * size_t(bw) + size_t(x)] = 0.035f * n * n + toe * (0.07f * std::pow(n, 5.f) + 0.20f * std::pow(n, 22.f));
        }
    const std::vector<float> shines = smooth(gleam, 14);
    size_t changed = 0;
    for (int y = 0; y < bh; ++y)
        for (int x = 0; x < bw; ++x) {
            const size_t at = size_t(y) * size_t(bw) + size_t(x), q = size_t(y + y0) * w + size_t(x + x0);
            if (k[at] <= 0.f) continue;
            const Texel& e = t[q];
            const float up = (e.y - low) / length;
            float l = wide[at] + (fine[at] - wide[at]) * 1.6f + (lum[at] - fine[at]) * 1.5f;   // creases, then their edges
            const float sole = 1.f - ramp(up, 0.075f, 0.09f);
            const float shine = shines[at] * (1.f - sole);
            const float edge = ramp(up, 0.085f, 0.10f) * (1.f - ramp(up, 0.115f, 0.135f));   // the seam above the sole
            l = std::clamp(l * (1.05f - 0.7f * sole) + shine + edge * 0.035f, 0.f, 1.f);
            // Warm dark brown; the shine itself is nearly white.
            const float share = std::clamp(shine * 3.5f, 0.f, 0.75f), tint[3] = { 1.28f, 0.92f, 0.74f };
            for (size_t c = 0; c < 3; ++c) {
                uint8_t& px = rgba[q * 4 + c];
                const float to = l * (tint[c] + (1.f - tint[c]) * share) * 255.f;
                px = uint8_t(std::clamp(std::lround(float(px) + (to - float(px)) * k[at]), 0L, 255L));
            }
            ++changed;
        }
    return changed;
}

bool ReadBindMatrices(const std::string& d, std::vector<std::array<float, 16>>& out, std::string& why) {
    uint32_t dir = 0, chunks = 0;
    if (!Get(d, 8, dir) || !Get(d, 16, chunks) || chunks > 4096) { why = "no directory"; return false; }
    uint32_t sk = 0;
    for (uint32_t i = 0; i < chunks; ++i) {
        uint32_t type = 0, off = 0;
        if (!Get(d, size_t(dir) + i * 32, type) || !Get(d, size_t(dir) + i * 32 + 8, off)) break;
        if (type == 0xB8FA7643) sk = off;
    }
    uint32_t ver = 0, n = 0;
    if (!sk || !Get(d, sk, ver) || !Get(d, size_t(sk) + 4, n) || ver != 1 || n == 0 || n > 256) { why = "no skeleton"; return false; }
    out.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        if (size_t(sk) + 8 + size_t(i + 1) * 64 > d.size()) { why = "cut short"; return false; }
        std::memcpy(out[i].data(), d.data() + sk + 8 + size_t(i) * 64, 64);
        out[i][3] = 0.f;   // the parent index lives there
    }
    return true;
}

} // namespace scit::anim::skin
