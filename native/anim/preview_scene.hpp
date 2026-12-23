#pragma once
#include "rendering/tailoring.hpp"
#include "anim/anim_data.hpp"
#include "anim/foot_fit_math.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using namespace santa_anim;
namespace {
constexpr float kPi = 3.14159265f, kScale = 1.5f;   // character.txt VisualScaling
constexpr float kSole = -0.007f;                   // the boots' soles in the idle pose

struct Vert { float p[3], n[3], u, v; float w[4]; uint8_t b[4]; };
struct Model { std::vector<Vert> v; std::vector<uint32_t> ix; std::vector<std::array<float, 16>> inv; size_t first = 0; };   // first: indexes of its first part
struct Assets {
    std::vector<Bone> bones;
    Clip idle, walk, jump, fall;
    Model model;
    bool tailored=false;
    std::vector<uint8_t> tex, eyes;   // eyes: the HD Santa's are his model's first part, with a picture of their own
    uint32_t tw = 0, th = 0, ew = 0, eh = 0;
};
template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) memcpy(&v, d.data() + p, sizeof v); return v; }

bool LoadModel(const std::string& d, Model& m) {
    static const uint8_t tail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
    size_t p = 0x34;
    for (uint32_t k = 0; k < At<uint32_t>(d, 0x18); ++k) {
        bool found = false;
        for (size_t q = p; q < p + 512; ++q) {
            const uint32_t nv = At<uint32_t>(d, q), nt = At<uint32_t>(d, q + 4);
            if (!nv || nv > 60000 || !nt || nt > 60000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || memcmp(d.data() + f + 1, tail, 8) != 0) continue;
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
            if (!k) m.first = m.ix.size();
            found = true;
            break;
        }
        if (!found) return false;
    }
    const uint32_t dir = At<uint32_t>(d, 8), n = At<uint32_t>(d, 16);
    for (uint32_t i = 0; i < n; ++i) {
        if (At<uint32_t>(d, dir + i * 32) != 0xB8FA7643) continue;
        const uint32_t sk = At<uint32_t>(d, dir + i * 32 + 8), nb = At<uint32_t>(d, sk + 4);
        for (uint32_t b = 0; b < nb; ++b) m.inv.push_back(At<std::array<float, 16>>(d, sk + 8 + size_t(b) * 64));
    }
    return !m.inv.empty();
}
// HERO=<folder with assets and textures>;<model>;<clip prefix>;<texture>: another character than the shipped Santa.
bool LoadHero(const std::string& spec, Assets& a) {
    std::vector<std::string> f(1);
    for (char c : spec) if (c == ';') f.emplace_back(); else f.back() += c;
    if (f.size() < 4) return false;
    const auto file = [&](const std::string& n) { std::ifstream in(f[0] + "/" + n, std::ios::binary); return std::string(std::istreambuf_iterator<char>(in), {}); };
    std::string err, d = file("assets/" + f[1]);
    if (!ReadSkeleton(d, a.bones, err) || !LoadModel(d, a.model)) { printf("hero: %s\n", err.c_str()); return false; }
    const struct { const char* n; Clip* c; } clips[] = { { "idle_loop_01", &a.idle }, { "walk_loop_01", &a.walk }, { "jump_loop_01", &a.jump }, { "falling_loop_01", &a.fall } };
    for (auto& k : clips) if (!Decode(file("assets/" + f[2] + k.n + ".caf"), *k.c, err)) { printf("hero clip %s: %s\n", k.n, err.c_str()); return false; }
    scit::overlay::skin::DecodeDds(file("textures/" + f[3] + ".dds"), a.tex, a.tw, a.th);
    printf("hero: %zu bones, %zu vertices, %zu triangles\n", a.bones.size(), a.model.v.size(), a.model.ix.size() / 3);
    return true;
}
bool Load(const std::wstring& dir, Assets& a) {
    if (const char* hero = getenv("HERO")) return LoadHero(hero, a);
    std::string d, err;
    const std::wstring pak = dir + L"\\data_assets_win32.pak", tpak = dir + L"\\data_textures_win32.pak";
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_01.crf", d) || !ReadSkeleton(d, a.bones, err) || !LoadModel(d, a.model)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_idle_loop_01.caf", d) || !Decode(d, a.idle, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_walk_loop_01.caf", d) || !Decode(d, a.walk, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_jump_loop_01.caf", d) || !Decode(d, a.jump, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_falling_loop_01.caf", d) || !Decode(d, a.fall, err)) return false;
    if (scit::menu::PakReadFile(tpak, "textures/santa_claus_01_c.dds", d)) scit::overlay::skin::DecodeDds(d, a.tex, a.tw, a.th);
    if (scit::menu::PakReadFile(tpak, "textures/eyes_01_c.dds", d)) scit::overlay::skin::DecodeDds(d, a.eyes, a.ew, a.eh);
    if(getenv("SCIT_PLUS_VIEW")){
        a.tailored=true;
        scit::rendering::FinishSuit(a.tex,a.tw,a.th);
    }
    if (getenv("BOOTS") && scit::menu::PakReadFile(pak, "assets/santa_claus_01.crf", d))   // v22.2: BOOTS=1, the polished boots
        printf("boots: %zu pixels polished\n", scit::anim::skin::PolishBoots(a.tex, a.tw, a.th, d));
    float lo = 1e9f, hi = -1e9f;
    for (const Vert& v : a.model.v) { lo = std::min({ lo, v.u, v.v }); hi = std::max({ hi, v.u, v.v }); }
    printf("model: %zu vertices, %zu triangles, uv %.0f..%.0f, texture %ux%u\n", a.model.v.size(), a.model.ix.size() / 3, lo, hi, a.tw, a.th);
    return true;
}

struct Shot { std::vector<Clip> parts; int jump = 0; Clip clip; std::string name; float angle = 0.f, mps = 4.5f, rate = 1.f; bool still = false; };   // travel
bool MakeShot(const Assets& a, const std::string& spec, Shot& s) {
    s.name = spec;
    const size_t c = spec.find(':');
    const std::string kind = spec.substr(0, c), rest = c == std::string::npos ? "" : spec.substr(c + 1);
    if (kind == "old") {
        s.angle = rest == "l" ? -90.f : 90.f;
        s.clip = MakeSidestep(a.walk, rest == "l" ? -1 : 1, a.idle, a.bones);
        s.rate = s.mps / (StanceSpeed(s.clip, a.bones) * kScale);
    } else if (kind == "side") {
        s.angle = float(atof(rest.c_str()));
        const size_t c2 = rest.find(':');
        if (c2 != std::string::npos) s.mps = float(atof(rest.c_str() + c2 + 1));
        const SideGait g = s.mps < 2.2f ? WalkSideGait() : RunSideGait();
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, s.angle, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "go" || kind == "back") {   // v19: go:<m/s>, back:<m/s>
        s.mps = float(atof(rest.c_str()));
        s.angle = kind == "go" ? 0.f : 180.f;
        const SideGait g = kind == "back" ? (s.mps < 2.6f ? BackWalk() : BackRun()) : s.mps < 2.6f ? AheadWalk() : s.mps < 4.7f ? AheadJog() : s.mps < 8.f ? AheadRun() : AheadSprint();
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, s.angle, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "step" || kind=="plus") {                   // v22: step:<m/s>, the new footwork
        s.mps = float(atof(rest.c_str()));
        SideGait g = s.mps < 2.6f ? StepWalk() : s.mps < 4.7f ? StepJog() : s.mps < 8.f ? StepRun() : StepSprint();
        if(kind=="plus")g=PlusGait(g,s.mps<2.6f?0:s.mps<4.7f?1:s.mps<8?2:3);
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, 0.f, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "turn") {                   // turn:l / turn:r
        s.clip = MakeTurnSteps(a.idle, a.bones, rest != "l");
        s.mps = 0.f;
    } else if (kind == "stop") {                   // stop:l / stop:r, the boot ahead
        s.clip = MakeStop(a.idle, a.bones, rest == "l");
        s.mps = 0.f;
    } else if (kind == "stand" || kind=="plusstand") {                  // stand:<StandClip>
        s.clip = MakeStand(a.idle, a.bones, atoi(rest.c_str()),kind=="plusstand");
        s.mps = 0.f;
    } else if (kind == "stunt") {                  // stunt:<MoveClip>: v97's own version of it
        s.clip = MakeStunt(std::atoi(rest.c_str()), a.idle, a.bones);
        s.mps = 0.f;
    } else if (kind == "move") {                   // move:<MoveClip>
        const int mv = atoi(rest.c_str());
        s.clip = NeedsWalk(mv) ? MakeFromWalk(mv, a.walk, a.idle, a.bones) : MakeMove(mv, a.idle, a.bones);
        s.mps = 0.f;
    } else if (kind == "dash") {                   // v23: the run, the dash along the ground, the sprint
        s.jump = 3;
        s.parts = { MakeSideGait(a.walk, a.idle, a.bones, 0.f, StepRun()), MakeGlide(a.idle, a.bones, 0.f), MakeSideGait(a.walk, a.idle, a.bones, 0.f, StepSprint()) };
        s.clip = s.parts[0];
        s.clip.duration = 1.6f;
        s.mps = 8.f;
    } else if (kind.rfind("ledge", 0) == 0) {   // ledge0 .. ledge5: LedgeClip
        s.clip = MakeLedge(a.walk, a.idle, a.bones, atoi(kind.c_str() + 5));
        s.mps = 0.f;
    } else if (kind == "somersault" || kind=="plussomersault") {
        s.clip = MakeSomersault(a.walk, a.idle, a.bones,kind=="plussomersault");
    } else if (kind == "arc" || kind=="plusarc") {
        s.clip = MakeJump(a.walk, a.idle, a.bones,kind=="plusarc");
        s.mps = 0.f;
    } else if (kind == "jump" || kind == "oldjump") {   // a whole jump: stands, jumps, lands (2 s; gif or sheet)
        s.jump = kind == "jump" ? 1 : 2;
        if (s.jump == 1) s.parts = { MakeStand(a.idle, a.bones, kStBreathe), MakeJump(a.walk, a.idle, a.bones), MakeStand(a.idle, a.bones, kStLand) };
        else s.parts = { a.idle, a.jump, a.fall };
        s.clip.duration = 2.f;
        s.mps = 0.f;
    } else if (kind == "run") {
        s.mps = 6.f;
        s.clip = a.walk;
    } else if (kind == "ready") {
        s.clip = MakeMove(rest == "guard" ? kMvGuard : kMvReady, a.idle, a.bones);
        s.still = true;
        s.mps = 0.f;
    } else if (kind == "clip") {   // clip:<file.caf>
        std::ifstream in(rest, std::ios::binary);
        std::string e;
        if (!Decode(std::string(std::istreambuf_iterator<char>(in), {}), s.clip, e)) return false;
        s.mps = 0.f;
    } else if (kind == "idle") {
        s.clip = a.idle;
        s.mps = 0.f;
    } else return false;
    return true;
}

// v22.1: GROUND=slope:<degrees>:<direction, 0 ahead, 90 to his right> or GROUND=step:<left cm>:<right cm> fits his feet to it.
// NOFIT=1 draws the ground and leaves the feet alone.
struct Floor { bool on = false, steps = false; float n[3] = { 0, 1, 0 }, up[2] = {}; };
const Floor& TheFloor() {
    static const Floor f = [] {
        Floor o;
        const char* e = getenv("GROUND");
        float a = 0, b = 0;
        if (e && sscanf_s(e, "slope:%f:%f", &a, &b) == 2) {
            o.on = true;
            const float s = std::sin(a * kPi / 180), r = b * kPi / 180;
            o.n[0] = s * std::sin(r); o.n[1] = std::cos(a * kPi / 180); o.n[2] = s * std::cos(r);
        } else if (e && sscanf_s(e, "step:%f:%f", &a, &b) == 2) { o.on = o.steps = true; o.up[0] = a / 150.f; o.up[1] = b / 150.f; }
        return o;
    }();
    return f;
}
namespace ff = scit::anim::footfit;
// The pose as the shader gets it, fitted to the floor.
std::vector<scit::anim::skin::Bone34> Fitted(const Model& mo, const std::vector<Vec4>& pos, const std::vector<Vec4>& rot) {
    std::vector<scit::anim::skin::Bone34> m(mo.inv.size());
    std::vector<std::array<float, 16>> inv = mo.inv;
    for (size_t i = 0; i < m.size(); ++i) {
        const Vec4& q = rot[i];
        for (int j = 0; j < 4; ++j) {
            const float* r = &inv[i][size_t(j) * 4];
            const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
            m[i].r[0][j] = r[0] + 2 * (q[1] * cz - q[2] * cy) + (j == 3 ? pos[i][0] : 0.f);
            m[i].r[1][j] = r[1] + 2 * (q[2] * cx - q[0] * cz) + (j == 3 ? pos[i][1] : 0.f);
            m[i].r[2][j] = r[2] + 2 * (q[0] * cy - q[1] * cx) + (j == 3 ? pos[i][2] : 0.f);
        }
    }
    const Floor& f = TheFloor();
    if (!f.on || getenv("NOFIT")) return m;
    const ff::Bind bind = ff::BindPositions(inv);
    ff::Ground g[2];
    for (int s = 0; s < 2; ++s) {
        const ff::Leg leg = ff::LegOf(m, bind, s);
        if (f.steps) g[s].up = f.up[s];
        else { g[s].n = { f.n[0], f.n[1], f.n[2] }; g[s].up = -(f.n[0] * leg.ankle[0] + f.n[2] * leg.ankle[2]) / f.n[1]; }
    }
    ff::Fit(m, bind, g);
    return m;
}

struct Image { int w, h; std::vector<uint8_t> rgb; std::vector<float> z; };
struct View { float yaw, pitch; };

// One picture of the clip at `phase`; `moved` = how far he has travelled (model units).
void Draw(const Assets& a, const Shot& s, float phase, float moved, View view, Image& im, int ox, int oy, int W, int H) {
    std::vector<Vec4> pos, rot;
    if (s.jump == 3) {
        const float t = phase * s.clip.duration, at = 0.62f, len = 0.28f;
        const auto loop = [&](const Clip& c, float from) { const float q = from / c.duration; return q - std::floor(q); };
        const float left = PlantPhase(a.walk, a.bones, false);
        const auto go = [&](float time, std::vector<Vec4>& p, std::vector<Vec4>& r) {
            if (time < at) JointPose(s.parts[0], a.bones, loop(s.parts[0], time), p, r);
            else if (time < at + len) JointPose(s.parts[1], a.bones, std::min(0.999f, (time - at) / len), p, r);
            else JointPose(s.parts[2], a.bones, loop(s.parts[2], time - at - len + left * s.parts[2].duration), p, r);
        };
        go(t, pos, rot);
    } else if (s.jump) {
        const float t = phase * 2.f - 0.3f, v0 = 5.5f, g = 9.2f, air = 2.f * v0 / g;
        if (t < 0.f) JointPose(s.parts[0], a.bones, 0.f, pos, rot);
        else if (t < air) {
            const float k = (v0 - g * t) / v0;   // 1 .. -1
            if (s.jump == 1) JointPose(s.parts[1], a.bones, std::clamp(0.5f - 0.5f * k, 0.f, 0.999f), pos, rot);
            else { const Clip& c = s.parts[k > 0.f ? 1 : 2]; const float q = t / c.duration; JointPose(c, a.bones, q - std::floor(q), pos, rot); }
            for (Vec4& p : pos) p[1] += (v0 * t - 0.5f * g * t * t) / kScale * 0.2f;   // (drawn lower to stay in the picture)
        } else if (s.jump == 1 && t < air + 0.26f) JointPose(s.parts[2], a.bones, (t - air) / 0.26f, pos, rot);
        else JointPose(s.parts[0], a.bones, 0.f, pos, rot);
    } else
    JointPose(s.clip, a.bones, s.still ? 0.999f : phase, pos, rot);
    const float cy = std::cos(view.yaw * kPi / 180), sy = std::sin(view.yaw * kPi / 180), cp = std::cos(view.pitch * kPi / 180), sp = std::sin(view.pitch * kPi / 180);
    static const bool legs = getenv("LEGS") != nullptr;   // only the legs, closer
    const float dist = 4.6f, focal = float(H) * (legs ? 4.6f : 2.35f), eye = legs ? 0.30f : 0.68f;
    auto cam = [&](const float* p, float* o) {   // camera behind (+Z) at yaw 0, looking at the middle of the body
        const float x = p[0] * cy - p[2] * sy, z = p[0] * sy + p[2] * cy, y = p[1] - eye;
        const float zz = z * cp + y * sp, yy = y * cp - z * sp, d = dist - zz;
        o[0] = float(ox) + float(W) * 0.5f - x / d * focal;   // (left-handed: his right, -X, is on the right from behind)
        o[1] = float(oy) + float(H) * 0.5f - yy / d * focal;
        o[2] = d;
    };
    // Floor: checks fixed to the world, so they pass under him as he travels.
    const float ta = s.angle * kPi / 180, tx = -std::sin(ta), tz = -std::cos(ta);   // his right is -X, ahead is -Z
    for (int py = 0; py < H; ++py)
        for (int px = 0; px < W; ++px) {
            uint8_t* o = &im.rgb[(size_t(oy + py) * im.w + ox + px) * 3];
            o[0] = 120; o[1] = 138; o[2] = 160;
            const float rx = -(float(px) - W * 0.5f) / focal, ry = -(float(py) - H * 0.5f) / focal;
            // The ray in model space.
            const float yy = ry, zz = -1.f, y = yy * cp + zz * sp, z = -yy * sp + zz * cp;
            const float dx = rx * cy + z * sy, dz = -rx * sy + z * cy, ey = dist * sp + eye, ez = dist * cp;
            if (y > -1e-4f && !TheFloor().on) continue;
            if (TheFloor().on) {
                const Floor& fl = TheFloor();
                for (int half = 0; half < 2; ++half) {
                    const float den = fl.n[0] * dx + fl.n[1] * y + fl.n[2] * dz, d0 = fl.n[0] * ez * sy + fl.n[1] * (ey - fl.up[half]) + fl.n[2] * ez * cy;
                    const float t = -d0 / den, X = ez * sy + dx * t, Z = ez * cy + dz * t;
                    if (t <= 0.f || t > 14.f || (fl.steps && (half == 0) != (X > 0.f))) { if (!fl.steps) break; continue; }
                    const bool dark = (int(std::floor((X + tx * moved) * 4)) + int(std::floor((Z + tz * moved) * 4))) & 1;
                    o[0] = dark ? 200 : 226; o[1] = dark ? 208 : 232; o[2] = dark ? 222 : 240;
                    const size_t at = size_t(oy + py) * im.w + ox + px;
                    if (t * 1.f < im.z[at]) im.z[at] = t;
                    if (!fl.steps) break;
                }
                continue;
            }
            const float t = ey / -y, x = ez * sy + dx * t + tx * moved, zw = ez * cy + dz * t + tz * moved;
            if (t > 14.f) continue;
            const bool dark = (int(std::floor(x * 4)) + int(std::floor(zw * 4))) & 1;
            const bool mark = int(std::floor(x * 4)) % 8 == 0;
            o[0] = dark ? 200 : 226; o[1] = dark ? 208 : 232; o[2] = mark ? 170 : dark ? 222 : 240;
        }
    std::vector<std::array<float, 8>> out(a.model.v.size());
    auto bone = Fitted(a.model, pos, rot);
    if(a.tailored)ff::Tailor(bone,ff::BindPositions(a.model.inv));
    for (size_t i = 0; i < a.model.v.size(); ++i) {
        const Vert& v = a.model.v[i];
        float p[3] = {}, n[3] = {};
        for (int k = 0; k < 4; ++k) {
            if (v.w[k] <= 0.f || v.b[k] >= a.bones.size()) continue;
            const auto& m = bone[v.b[k]];
            for (int c = 0; c < 3; ++c) {
                p[c] += v.w[k] * (m.r[c][0] * v.p[0] + m.r[c][1] * v.p[1] + m.r[c][2] * v.p[2] + m.r[c][3]);
                n[c] += v.w[k] * (m.r[c][0] * v.n[0] + m.r[c][1] * v.n[1] + m.r[c][2] * v.n[2]);
            }
        }
        float o[3];
        cam(p, o);
        const float light = std::clamp(0.62f + 0.38f * (n[0] * 0.35f + n[1] * 0.75f + n[2] * 0.45f), 0.25f, 1.1f);
        out[i] = { o[0], o[1], o[2], v.u, v.v, light, p[1], 0.f };
    }
    for (size_t t = 0; t + 2 < a.model.ix.size(); t += 3) {
        const auto &A = out[a.model.ix[t]], &B = out[a.model.ix[t + 1]], &C = out[a.model.ix[t + 2]];
        const float area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(ox, int(std::floor(std::min({ A[0], B[0], C[0] })))), x1 = std::min(ox + W - 1, int(std::ceil(std::max({ A[0], B[0], C[0] }))));
        const int y0 = std::max(oy, int(std::floor(std::min({ A[1], B[1], C[1] })))), y1 = std::min(oy + H - 1, int(std::ceil(std::max({ A[1], B[1], C[1] }))));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
                const float wb = ((fx - A[0]) * (C[1] - A[1]) - (fy - A[1]) * (C[0] - A[0])) / area;
                const float wc = ((B[0] - A[0]) * (fy - A[1]) - (B[1] - A[1]) * (fx - A[0])) / area, wa = 1 - wb - wc;
                if (wa < 0 || wb < 0 || wc < 0) continue;
                const float z = wa * A[2] + wb * B[2] + wc * C[2];
                float& zb = im.z[size_t(y) * im.w + x];
                if (z >= zb) continue;
                zb = z;
                uint8_t* o = &im.rgb[(size_t(y) * im.w + x) * 3];
                const float light = wa * A[5] + wb * B[5] + wc * C[5];
                float rgb[3] = { 200, 60, 50 };
                const bool isEye = a.ew && t < a.model.first;
                const std::vector<uint8_t>& tex = isEye ? a.eyes : a.tex;
                const uint32_t tw = isEye ? a.ew : a.tw, th = isEye ? a.eh : a.th;
                if (tw) {
                    const float u = (wa * A[3] + wb * B[3] + wc * C[3]) / 65534.f + 0.5f, v = (wa * A[4] + wb * B[4] + wc * C[4]) / 65534.f + 0.5f;
                    const int tx2 = int((u - std::floor(u)) * float(tw)) % int(tw), ty2 = int((v - std::floor(v)) * float(th)) % int(th);
                    const uint8_t* q = &tex[(size_t(ty2) * tw + size_t(tx2)) * 4];
                    for (int k = 0; k < 3; ++k) rgb[k] = q[k];
                }
                for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(rgb[k] * light * 1.15f, 0.f, 255.f));
            }
    }
}

}
