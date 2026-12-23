// Offline animation viewer: the real Santa (skinned, textured, read from the installed game) playing a generated clip
// over a floor that passes at the speed he travels, so a sliding boot shows at once. Never starts the game.
//
//   scit_anim_view <game dir> sheet <out.bmp> <clip> [cols]      contact sheet: rows = views, columns = phases
//   scit_anim_view <game dir> gif   <out.gif> <clip[,clip...]> [view yaw] [cycles]
//   scit_anim_view <game dir> feet  <clip>                       numbers: slide, reach, boots crossing the floor
// Clips: jump  oldjump  arc  go:<m/s>  back:<m/s>  stand:<StandClip>  move:<MoveClip>  old:<l|r>  side:<angle>[:<m/s>]  run  ready  (angle: travel from the facing, + = to his right)
#include "anim/preview_scene.hpp"
#include "anim/first_hands.hpp"
namespace {
void WriteBmp(const std::wstring& out, const Image& im) {
    const int row = (im.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * im.h, '\0');
    auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(im.w)); put(22, uint32_t(im.h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < im.h; ++y)
        for (int x = 0; x < im.w; ++x)
            for (int k = 0; k < 3; ++k) d[54 + size_t(im.h - 1 - y) * row + size_t(x) * 3 + k] = char(im.rgb[(size_t(y) * im.w + x) * 3 + 2 - k]);
    std::ofstream(out, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}

// A plain animated GIF: a fixed 6 x 7 x 6 palette, ordered dither, LZW.
struct Gif {
    std::ofstream f;
    void U16(int v) { f.put(char(v & 255)); f.put(char(v >> 8)); }
    Gif(const std::wstring& p, int w, int h) : f(p, std::ios::binary) {
        f << "GIF89a";
        U16(w); U16(h);
        f.put('\xF7'); f.put(0); f.put(0);
        for (int i = 0; i < 256; ++i) {
            const int r = i / 42, g = (i / 6) % 7, b = i % 6;
            f.put(char(i < 252 ? r * 51 : 0)); f.put(char(i < 252 ? g * 255 / 6 : 0)); f.put(char(i < 252 ? b * 51 : 0));
        }
        f.write("\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00", 19);
    }
    void Frame(const Image& im, int centis) {
        f.write("\x21\xF9\x04\x04", 4); U16(centis); f.put(0); f.put(0);
        f.put(0x2C); U16(0); U16(0); U16(im.w); U16(im.h); f.put(0); f.put(8);
        static const int bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        std::string block;
        uint32_t acc = 0;
        int bits = 0;
        auto flush = [&] { f.put(char(block.size())); f.write(block.data(), std::streamsize(block.size())); block.clear(); };
        auto code = [&](int c, int n) {
            acc |= uint32_t(c) << bits;
            bits += n;
            while (bits >= 8) { block += char(acc & 255); acc >>= 8; bits -= 8; if (block.size() == 255) flush(); }
        };
        std::vector<int16_t> next(4096 * 256, -1);
        int size = 9, used = 258, cur = -1;
        code(256, 9);
        for (int i = 0; i < im.w * im.h; ++i) {
            const float t = (float(bayer[(i / im.w % 4) * 4 + i % im.w % 4]) + 0.5f) / 16.f;
            const uint8_t* p = &im.rgb[size_t(i) * 3];
            const int r = std::min(5, int(p[0] / 51.f + t)), g = std::min(6, int(p[1] / 42.5f + t)), b = std::min(5, int(p[2] / 51.f + t));
            const int px = r * 42 + g * 6 + b;
            if (cur < 0) { cur = px; continue; }
            int16_t& n = next[size_t(cur) * 256 + size_t(px)];
            if (n >= 0) { cur = n; continue; }
            code(cur, size);
            if (used < 4096) {
                n = int16_t(used++);
                if (used > (1 << size) && size < 12) ++size;
            } else {
                code(256, size);
                std::fill(next.begin(), next.end(), int16_t(-1));
                size = 9;
                used = 258;
            }
            cur = px;
        }
        code(cur, size);
        code(257, size);
        if (bits) block += char(acc & 255);
        if (!block.empty()) flush();
        f.put(0);
    }
    ~Gif() { f.put(0x3B); }
};

// Numbers: what a viewer would notice. Uses the boots' real vertices, not only the joints.
int Feet(const Assets& a, const Shot& s) {
    const int n = 120;
    const float units = s.mps / kScale / std::max(0.01f, s.rate);   // ground speed at rate 1, model units a second
    const float ta = s.angle * kPi / 180, dx = -std::sin(ta), dz = -std::cos(ta);
    printf("%s: %.2f s a cycle at %.1f m/s = %.1f steps a second\n", s.name.c_str(), double(s.clip.duration / s.rate), double(s.mps), double(2 * s.rate / s.clip.duration));
    {   // where the face points (the eyes' bone from the head's), + = to his right
        float lo = 1e9f, hi = -1e9f;
        for (int j = 0; j < 24; ++j) {
            const auto q = JointPositions(s.clip, a.bones, s.still ? 0.999f : float(j) / 24.f);
            size_t h = 0, e = 0;
            for (size_t i = 0; i < a.bones.size(); ++i) { if (a.bones[i].name == "Bip01Head") h = i; if (a.bones[i].name == "KnochenAugen") e = i; }
            const float d = std::atan2(-(q[e][0] - q[h][0]), -(q[e][2] - q[h][2])) * 180.f / kPi;
            lo = std::min(lo, d);
            hi = std::max(hi, d);
        }
        printf("  face %+.0f..%+.0f degrees\n", double(lo), double(hi));
    }
    for (int side = 0; side < 2; ++side) {
        std::vector<int> vi;
        for (size_t i = 0; i < a.model.v.size(); ++i) {
            float w = 0;
            for (int k = 0; k < 4; ++k) {
                const std::string& nm = a.bones[std::min(size_t(a.model.v[i].b[k]), a.bones.size() - 1)].name;
                if (nm.rfind(side ? "Bip01RFoot" : "Bip01LFoot", 0) == 0 || nm.rfind(side ? "Bip01RToe" : "Bip01LToe", 0) == 0) w += a.model.v[i].w[k];
            }
            if (w > 0.6f) vi.push_back(int(i));
        }
        std::vector<std::vector<std::array<float, 3>>> p(n);
        for (int j = 0; j < n; ++j) {
            std::vector<Vec4> pos, rot;
            JointPose(s.clip, a.bones, float(j) / n, pos, rot);
            for (int i : vi) {
                const Vert& v = a.model.v[size_t(i)];
                std::array<float, 3> o{};
                for (int k = 0; k < 4; ++k) {
                    if (v.w[k] <= 0) continue;
                    const auto& m = a.model.inv[v.b[k]];
                    float r[3];
                    for (int c = 0; c < 3; ++c) r[c] = v.p[0] * m[c] + v.p[1] * m[4 + c] + v.p[2] * m[8 + c] + m[12 + c];
                    const Vec4& q = rot[v.b[k]];
                    const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
                    o[0] += v.w[k] * (r[0] + 2 * (q[1] * cz - q[2] * cy) + pos[v.b[k]][0]);
                    o[1] += v.w[k] * (r[1] + 2 * (q[2] * cx - q[0] * cz) + pos[v.b[k]][1]);
                    o[2] += v.w[k] * (r[2] + 2 * (q[0] * cy - q[1] * cx) + pos[v.b[k]][2]);
                }
                p[size_t(j)].push_back(o);
            }
        }
        if (getenv("DETAIL")) {   // the leg's joints: along the way (with the floor taken out), height, hip-ankle distance
            auto at = [&](const char* nm) { for (size_t i = 0; i < a.bones.size(); ++i) if (a.bones[i].name == std::string(side ? "Bip01R" : "Bip01L") + nm) return i; return size_t(0); };
            for (int j = 0; j < n; j += 4) {
                const auto q = JointPositions(s.clip, a.bones, float(j) / n);
                const Vec4 &H = q[at("Thigh")], &A = q[at("Foot")], &B = q[at("Toe0")];
                const float gone = float(j) / n * s.clip.duration * units;
                printf("    %.2f  hip %+.3f,%.3f  ankle %+.3f,%.3f  ball %+.3f,%.3f (floor %+.3f)  leg %.3f\n", double(j) / n, double(H[0] * dx + H[2] * dz), double(H[1]),
                       double(A[0] * dx + A[2] * dz), double(A[1]), double(B[0] * dx + B[2] * dz), double(B[1]), double(B[0] * dx + B[2] * dz + gone),
                       double(std::sqrt((H[0] - A[0]) * (H[0] - A[0]) + (H[1] - A[1]) * (H[1] - A[1]) + (H[2] - A[2]) * (H[2] - A[2]))));
            }
        }
        if (getenv("SOLE")) {   // how far the sole goes, along -Z, from the ankle
            float back = -1e9f, front = 1e9f, wide = 0.f;
            const auto q = JointPositions(s.clip, a.bones, 0.f);
            const Vec4 A = q[size_t(side ? 44 : 39)];
            for (const auto& o : p[0]) if (o[1] < 0.03f) { back = std::max(back, o[2] - A[2]); front = std::min(front, o[2] - A[2]); wide = std::max(wide, std::fabs(o[0] - A[0])); }
            printf("    sole: %+.3f behind the ankle to %+.3f ahead, %.3f aside\n", double(back), double(-front), double(wide));
        }
        // Planted = a vertex within 6 mm of the floor in two neighbouring frames; it should move with the floor.
        const float dt = s.clip.duration / n;
        float slideSum = 0, low = 1e9f;
        int planted = 0;
        for (int j = 0; j < n; ++j) {
            const auto &A = p[size_t(j)], &B = p[size_t((j + 1) % n)];
            float best = 1e9f, lj = 1e9f;
            for (size_t i = 0; i < A.size(); ++i) {
                low = std::min(low, A[i][1]);
                lj = std::min(lj, A[i][1]);
                if (A[i][1] > kSole + 0.006f || B[i][1] > kSole + 0.006f) continue;
                const float vx = (B[i][0] - A[i][0]) / dt + dx * units, vz = (B[i][2] - A[i][2]) / dt + dz * units;
                best = std::min(best, std::sqrt(vx * vx + vz * vz));
            }
            if (getenv("DETAIL") && j % 4 == 0) printf("    %.2f lowest %+.3f%s", double(j) / n, double(lj - kSole), best < 1e8f ? "" : "\n");
            if (getenv("DETAIL") && j % 4 == 0 && best < 1e8f) printf("  slide %.2f\n", double(best * kScale * s.rate));
            if (best < 1e8f) { ++planted; slideSum += best; }
        }
        printf("  %s boot: on the floor %2d%% of the cycle, sliding at %.2f m/s there (he moves at %.1f), lowest point %+.3f\n", side ? "right" : "left ",
               planted * 100 / n, planted ? double(slideSum / planted * kScale * s.rate) : 0.0, double(s.mps), double(low - kSole));
    }
    return 0;
}
// The hands of the first-person view: rows = standing, running, jumping, falling; columns = phases. 16:9 with the game's field of view.
namespace fh = scit::anim::hands;
void HandsPicture(const Assets& a, const fh::Rig& rig, const std::vector<uint8_t>& on, const fh::Mix& mix, const fh::Place& at, float fov, Image& im, int ox, int oy, int W, int H) {
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { uint8_t* o = &im.rgb[(size_t(oy + y) * im.w + ox + x) * 3]; o[0] = y > H / 2 ? 205 : 60; o[1] = y > H / 2 ? 214 : 80; o[2] = y > H / 2 ? 230 : 120; }
    const float focal = float(H) * 0.5f / std::tan(fov * 0.5f * kPi / 180.f);
    for (int right = 0; right < 2; ++right) {
        const auto bone = fh::Pose(rig, mix, at, right != 0);
        std::vector<std::array<float, 6>> out(a.model.v.size());
        for (size_t i = 0; i < a.model.v.size(); ++i) {
            const Vert& v = a.model.v[i];
            float p[3] = {}, n[3] = {};
            for (int k = 0; k < 4; ++k) { if (v.b[k] >= bone.size()) continue; const auto& m = bone[v.b[k]]; for (int c = 0; c < 3; ++c) { p[c] += v.w[k] * (m.r[c][0] * v.p[0] + m.r[c][1] * v.p[1] + m.r[c][2] * v.p[2] + m.r[c][3]); n[c] += v.w[k] * (m.r[c][0] * v.n[0] + m.r[c][1] * v.n[1] + m.r[c][2] * v.n[2]); } }
            const float d = -p[2];
            out[i] = { float(ox) + W * 0.5f - p[0] / std::max(d, 0.01f) * focal, float(oy) + H * 0.5f - p[1] / std::max(d, 0.01f) * focal, d, v.u, v.v, std::clamp(0.62f + 0.38f * (n[0] * 0.35f + n[1] * 0.75f + n[2] * 0.45f), 0.25f, 1.1f) };
        }
        for (size_t t = 0; t + 2 < a.model.ix.size(); t += 3) {
            if (!on[a.model.ix[t]] || !on[a.model.ix[t + 1]] || !on[a.model.ix[t + 2]]) continue;
            const auto &A = out[a.model.ix[t]], &B = out[a.model.ix[t + 1]], &C = out[a.model.ix[t + 2]];
            if (A[2] < 0.067f || B[2] < 0.067f || C[2] < 0.067f) continue;
            const float area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
            if (std::fabs(area) < 1e-6f) continue;
            const int x0 = std::max(ox, int(std::min({ A[0], B[0], C[0] }))), x1 = std::min(ox + W - 1, int(std::max({ A[0], B[0], C[0] })) + 1);
            const int y0 = std::max(oy, int(std::min({ A[1], B[1], C[1] }))), y1 = std::min(oy + H - 1, int(std::max({ A[1], B[1], C[1] })) + 1);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                const float fx = x + 0.5f, fy = y + 0.5f, wb = ((fx - A[0]) * (C[1] - A[1]) - (fy - A[1]) * (C[0] - A[0])) / area, wc = ((B[0] - A[0]) * (fy - A[1]) - (B[1] - A[1]) * (fx - A[0])) / area, wa = 1 - wb - wc;
                if (wa < 0 || wb < 0 || wc < 0) continue;
                const float z = wa * A[2] + wb * B[2] + wc * C[2];
                float& zb = im.z[size_t(y) * im.w + x];
                if (z >= zb) continue;
                zb = z;
                const float u = (wa * A[3] + wb * B[3] + wc * C[3]) / 65534.f + 0.5f, w = (wa * A[4] + wb * B[4] + wc * C[4]) / 65534.f + 0.5f, l = wa * A[5] + wb * B[5] + wc * C[5];
                const uint8_t* q = &a.tex[(size_t(int((w - std::floor(w)) * a.th) % int(a.th)) * a.tw + size_t(int((u - std::floor(u)) * a.tw) % int(a.tw))) * 4];
                for (int k = 0; k < 3; ++k) im.rgb[(size_t(y) * im.w + x) * 3 + k] = uint8_t(std::clamp(q[k] * l * 1.15f, 0.f, 255.f));
            }
        }
    }
}
} // namespace

int main(int argc, char** argv) {
    auto W = [](const char* s) { return std::wstring(s, s + strlen(s)); };
    if (argc < 4) { fprintf(stderr, "usage: see the top of tools/anim_view.cpp\n"); return 2; }
    Assets a;
    if (!Load(W(argv[1]), a)) { fprintf(stderr, "can't read Santa from %s\n", argv[1]); return 1; }
    const std::string cmd = argv[2];
    if (cmd == "hands") {   // hands <out.bmp>  (PLACE=x,y,z,lift,turn,size  FOV=vertical degrees)
        fh::Rig rig;
        rig.bones = a.bones; rig.inverse = a.model.inv; rig.idle = a.idle; rig.run = a.walk; rig.jump = a.jump; rig.fall = a.fall;
        if (!fh::Prepare(rig)) return 1;
        fh::Place at;
        if (const char* e = getenv("PLACE")) sscanf_s(e, "%f,%f,%f,%f,%f,%f", &at.x, &at.y, &at.z, &at.lift, &at.turn, &at.size);
        if (getenv("SETTLE")) fh::Settle(rig);
        printf("standing: %.3f high at %.0f degrees\n", double(fh::StandingHeight(rig, at)), double(rig.idleLift));
        if (getenv("DETAIL")) for (int k = 0; k < 16; ++k) {
            fh::Mix m;
            m.idleAt = float(k) / 16;
            const auto b = fh::Pose(rig, m, at, false);
            float top = -10.f;
            for (size_t v = 0; v < a.model.v.size(); ++v) {
                const auto& w = a.model.v[v];
                float p[3]{}, sum = 0;
                for (int q = 0; q < 4; ++q) if (rig.arm[w.b[q]]) { sum += w.w[q]; for (int i = 0; i < 3; ++i) { const auto& r = b[w.b[q]].r[i]; p[i] += w.w[q] * (r[0] * w.p[0] + r[1] * w.p[1] + r[2] * w.p[2] + r[3]); } }
                if (sum > 0.95f && p[2] < -0.05f) top = std::max(top, p[1] / -p[2]);
            }
            printf("%.2f ", double(top));
        }
        printf("\n");
        const float fov = getenv("FOV") ? float(atof(getenv("FOV"))) : 60.f;
        std::vector<uint8_t> on(a.model.v.size());
        for (size_t i = 0; i < on.size(); ++i) { float w = 0; for (int k = 0; k < 4; ++k) if (a.model.v[i].b[k] < rig.arm.size() && rig.arm[a.model.v[i].b[k]]) w += a.model.v[i].w[k]; on[i] = w > 0.4f; }
        const int cw = 480, ch = 270, cols = 5;
        Image im; im.w = cw * cols; im.h = ch * 4; im.rgb.assign(size_t(im.w) * im.h * 3, 0); im.z.assign(size_t(im.w) * im.h, 1e9f);
        for (int r = 0; r < 4; ++r) for (int c = 0; c < cols; ++c) {
            fh::Mix m;
            m.idle = float(r == 0); m.run = float(r == 1); m.jump = float(r == 2); m.fall = float(r == 3);
            m.idleAt = m.runAt = m.jumpAt = m.fallAt = float(c) / float(cols);
            HandsPicture(a, rig, on, m, at, fov, im, c * cw, r * ch, cw, ch);
        }
        WriteBmp(W(argv[3]), im);
        printf("clips: idle %.2f run %.2f jump %.2f fall %.2f s\n", a.idle.duration, a.walk.duration, a.jump.duration, a.fall.duration);
        return 0;
    }
    std::vector<Shot> shots;
    const std::string specs = cmd == "feet" ? argv[3] : argc > 4 ? argv[4] : "";
    for (size_t p = 0; p <= specs.size();) {
        const size_t e = std::min(specs.find(',', p), specs.size());
        Shot s;
        if (!MakeShot(a, specs.substr(p, e - p), s)) { fprintf(stderr, "unknown clip\n"); return 2; }
        shots.push_back(std::move(s));
        p = e + 1;
    }
    if (cmd == "joints") {   // joints <anything> <clip>: every bone's place at the start of the clip
        const auto p = JointPositions(shots[0].clip, a.bones, 0.f);
        for (size_t i = 0; i < a.bones.size(); ++i) printf("%2d <%2d %-22s %+.3f %+.3f %+.3f\n", int(i), a.bones[i].parent, a.bones[i].name.c_str(), double(p[i][0]), double(p[i][1]), double(p[i][2]));
        return 0;
    }
    if (cmd == "shake") {   // shake <anything> <clips>: how jerkily the joints move against the chest, 60 pictures a second
        size_t chest = 0;
        for (size_t i = 0; i < a.bones.size(); ++i) if (a.bones[i].name == "Bip01Spine1") chest = i;
        for (const Shot& s : shots) {
            const int n = std::max(8, int(s.clip.duration * 60.f));
            std::vector<std::vector<Vec4>> at;
            for (int f = 0; f <= n; ++f) {
                std::vector<Vec4> p, r;
                JointPose(s.clip, a.bones, std::min(0.9999f, float(f) / float(n)), p, r);
                const Vec4 q = r[chest];   // v' = q* v q
                for (auto& v : p) {
                    const float d[3] = { v[0] - p[chest][0], v[1] - p[chest][1], v[2] - p[chest][2] };
                    if (&v == &p[chest]) continue;
                    const float x = -q[0], y = -q[1], z = -q[2], w = q[3];
                    const float t[3] = { 2 * (y * d[2] - z * d[1]), 2 * (z * d[0] - x * d[2]), 2 * (x * d[1] - y * d[0]) };
                    v = { d[0] + w * t[0] + y * t[2] - z * t[1], d[1] + w * t[1] + z * t[0] - x * t[2], d[2] + w * t[2] + x * t[1] - y * t[0], 0 };
                }
                p[chest] = {};
                at.push_back(std::move(p));
            }
            double worst = 0, sum = 0; int turns = 0; size_t who = 0;
            for (size_t i = 0; i < a.bones.size(); ++i)
                for (int f = 1; f < n; ++f) {
                    double acc = 0, dot = 0, l0 = 0, l1 = 0;
                    for (int c = 0; c < 3; ++c) {
                        const double v0 = at[f][i][c] - at[f - 1][i][c], v1 = at[f + 1][i][c] - at[f][i][c];
                        acc += (v1 - v0) * (v1 - v0); dot += v0 * v1; l0 += v0 * v0; l1 += v1 * v1;
                    }
                    acc = std::sqrt(acc); sum += acc;
                    if (acc > worst) { worst = acc; who = i; }
                    if (dot < 0 && l0 > 4e-6 && l1 > 4e-6) ++turns;   // it went back on itself, by more than 2 mm a picture
                }
            printf("shake: mean %.2f mm, worst %.1f mm (%s), %d reversals\n", 1000 * sum / double(a.bones.size()) / (n - 1), 1000 * worst, a.bones[who].name.c_str(), turns);
        }
        return 0;
    }
    if (cmd == "feet") { for (const Shot& s : shots) Feet(a, s); return 0; }
    const int cw = getenv("CELL") ? atoi(getenv("CELL")) : 250, ch = cw * 116 / 100;
    auto blank = [](int w, int h) { Image im; im.w = w; im.h = h; im.rgb.assign(size_t(w) * h * 3, 0); im.z.assign(size_t(w) * h, 1e9f); return im; };
    if (cmd == "sheet") {
        const int cols = argc > 5 ? atoi(argv[5]) : 8;
        static const float tilt = getenv("PITCH") ? float(atof(getenv("PITCH"))) : 8.f;
        static const View views[] = { { 0, 18 }, { 180, tilt }, { 90, 8 } };   // the game's camera, from the front, from a side
        const int rows = getenv("LEGS") ? 1 : 3;
        const View side[] = { { getenv("YAW") ? float(atof(getenv("YAW"))) : 90.f, getenv("YAW") ? 18.f : 5.f } };
        Image im = blank(cw * cols, ch * rows * int(shots.size()));
        for (size_t k = 0; k < shots.size(); ++k)
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < cols; ++c) {
                    const float ph = float(c) / cols, t = ph * shots[k].clip.duration / shots[k].rate;
                    Draw(a, shots[k], ph, t * shots[k].mps / kScale, rows == 1 ? side[0] : views[r], im, c * cw, (int(k) * rows + r) * ch, cw, ch);
                }
        WriteBmp(W(argv[3]), im);
    } else if (cmd == "gif") {
        const float yaw = argc > 5 ? float(atof(argv[5])) : 0.f, seconds = argc > 6 ? float(atof(argv[6])) : 2.f;
        Gif g(W(argv[3]), cw * int(shots.size()), ch);
        for (int f = 0; f < int(seconds * 33.3f); ++f) {
            Image im = blank(cw * int(shots.size()), ch);
            const float t = float(f) * 0.03f;
            for (size_t k = 0; k < shots.size(); ++k) {
                const float ph = t * shots[k].rate / shots[k].clip.duration;
                Draw(a, shots[k], std::min(ph - std::floor(ph), 0.9999f), t * shots[k].mps / kScale, { yaw, yaw == 0.f ? 18.f : 8.f }, im, int(k) * cw, 0, cw, ch, f ? 0.03f : 0.f);
            }
            g.Frame(im, 3);
        }
    } else return 2;
    return 0;
}
