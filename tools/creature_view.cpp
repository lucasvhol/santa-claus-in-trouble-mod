// Offline viewer for the game's creatures (skinned, textured, read from the installed game). Never starts the game.
//   scit_creature_view <game dir> bones <model>                 its bones: number, parent, place in the unposed model
//   scit_creature_view <game dir> sheet <out.bmp> [yaw]         v117: every movement of shooter/creature_pose.hpp, a row each
//   scit_creature_view <game dir> look <out.bmp> <model> <clip> the game's own clip of any of them
//   scit_creature_view <game dir> beasts <out.bmp> [first row] [rows] [yaw]   v118: the movements of all the others
//   scit_creature_view <game dir> strip <out.bmp> <row> [yaw]   one of them, larger, 12 pictures
#include "anim/preview_scene.hpp"
#include "anim/santa_skin.hpp"
#include "shooter/creature_pose.hpp"
#include <functional>

struct Creature { std::vector<Bone> bones; Model model; Clip clip; std::vector<uint8_t> tex; uint32_t tw = 0, th = 0; std::string crf; };
static bool LoadCreature(const std::wstring& dir, const std::string& name, const std::string& clip, Creature& c) {
    std::string err, d;
    const std::wstring pak = dir + L"\\data_assets_win32.pak", tpak = dir + L"\\data_textures_win32.pak";
    if (!scit::menu::PakReadFile(pak, "assets/" + name + ".crf", c.crf)) { printf("no %s\n", name.c_str()); return false; }
    if (!ReadSkeleton(c.crf, c.bones, err)) { printf("skeleton: %s\n", err.c_str()); return false; }
    if (!LoadModel(c.crf, c.model)) { printf("model unreadable\n"); return false; }
    if (!clip.empty() && (!scit::menu::PakReadFile(pak, "assets/" + clip + ".caf", d) || !Decode(d, c.clip, err))) { printf("clip: %s\n", err.c_str()); return false; }
    std::string skin = name;
    for (const auto& [from, to] : { std::pair<std::string, std::string>{ "wintertroll", "winter_troll" }, { "polarbear", "polar_bear" } }) if (const size_t at = skin.find(from); at != skin.npos) skin.replace(at, from.size(), to);
    if (scit::menu::PakReadFile(tpak, "textures/" + skin + "_c.dds", d)) scit::overlay::skin::DecodeDds(d, c.tex, c.tw, c.th);
    return true;
}
namespace ps = scit::shooter::pose;
static ps::Rig RigOf(const Creature& c) {
    ps::Rig r;
    const auto bind = ff::BindPositions(c.model.inv);
    for (size_t i = 0; i < c.bones.size(); ++i) { r.parent.push_back(c.bones[i].parent); r.joint.push_back({ bind[i][0], bind[i][1], bind[i][2] }); }
    return r;
}
struct Pic { int w, h; std::vector<uint8_t> rgb; std::vector<float> z; };
static void DrawAt(const Creature& c, const std::vector<ps::Mat>& bone, float size, float yaw, float pitch, float mid, Pic& im, int ox, int oy, int W, int H, float floorY) {
    const float cy = std::cos(yaw * kPi / 180), sy = std::sin(yaw * kPi / 180), cp = std::cos(pitch * kPi / 180), sp = std::sin(pitch * kPi / 180), dist = 4.f * size, focal = float(H) * 3.6f;
    const auto cam = [&](const float* p, float* o) {
        const float x = p[0] * cy - p[2] * sy, z = p[0] * sy + p[2] * cy, y = p[1] - mid, zz = z * cp + y * sp, yy = y * cp - z * sp, d = dist - zz;
        o[0] = float(ox) + W * 0.5f - x / d * focal * -1.f; o[1] = float(oy) + H * 0.5f - yy / d * focal; o[2] = d;
    };
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { uint8_t* o = &im.rgb[(size_t(oy + y) * im.w + ox + x) * 3]; const bool edge = x == 0 || y == 0; o[0] = edge ? 90 : 128; o[1] = edge ? 100 : 146; o[2] = edge ? 120 : 172; }
    if (floorY > -1e8f) for (int i = -12; i <= 12; ++i) for (int k = 0; k < 240; ++k) for (int way = 0; way < 2; ++way) {   // a grid on the floor
        const float a = float(i) * size * 0.1f, b = (float(k) / 120.f - 1.f) * size * 1.2f, p[3] = { way ? a : b, floorY, way ? b : a };
        float o[3]; cam(p, o);
        const int x = int(o[0]), y = int(o[1]);
        if (x > ox && x < ox + W && y > oy && y < oy + H) { uint8_t* q = &im.rgb[(size_t(y) * im.w + x) * 3]; q[0] = 205; q[1] = 214; q[2] = 228; }
    }
    std::vector<std::array<float, 6>> out(c.model.v.size());
    for (size_t i = 0; i < c.model.v.size(); ++i) {
        const Vert& v = c.model.v[i];
        float p[3] = {}, n[3] = {}, o[3];
        for (int k = 0; k < 4; ++k) if (v.w[k] > 0.f && v.b[k] < bone.size()) { const auto& m = bone[v.b[k]]; for (int a = 0; a < 3; ++a) { p[a] += v.w[k] * (m.r[a][0] * v.p[0] + m.r[a][1] * v.p[1] + m.r[a][2] * v.p[2] + m.r[a][3]); n[a] += v.w[k] * (m.r[a][0] * v.n[0] + m.r[a][1] * v.n[1] + m.r[a][2] * v.n[2]); } }
        cam(p, o);
        out[i] = { o[0], o[1], o[2], v.u, v.v, std::clamp(0.66f + 0.4f * (n[0] * 0.35f + n[1] * 0.75f - n[2] * 0.45f), 0.3f, 1.15f) };
    }
    for (size_t t = 0; t + 2 < c.model.ix.size(); t += 3) {
        const auto &A = out[c.model.ix[t]], &B = out[c.model.ix[t + 1]], &C = out[c.model.ix[t + 2]];
        const float area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(ox, int(std::floor(std::min({ A[0], B[0], C[0] })))), x1 = std::min(ox + W - 1, int(std::ceil(std::max({ A[0], B[0], C[0] }))));
        const int y0 = std::max(oy, int(std::floor(std::min({ A[1], B[1], C[1] })))), y1 = std::min(oy + H - 1, int(std::ceil(std::max({ A[1], B[1], C[1] }))));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float fx = float(x) + 0.5f, fy = float(y) + 0.5f, wb = ((fx - A[0]) * (C[1] - A[1]) - (fy - A[1]) * (C[0] - A[0])) / area, wc = ((B[0] - A[0]) * (fy - A[1]) - (B[1] - A[1]) * (fx - A[0])) / area, wa = 1 - wb - wc;
            if (wa < 0 || wb < 0 || wc < 0) continue;
            const float z = wa * A[2] + wb * B[2] + wc * C[2];
            float& zb = im.z[size_t(y) * im.w + x];
            if (z >= zb) continue;
            zb = z;
            float rgb[3] = { 180, 180, 180 };
            if (c.tw) { const float u = (wa * A[3] + wb * B[3] + wc * C[3]) / 65534.f + 0.5f, v = (wa * A[4] + wb * B[4] + wc * C[4]) / 65534.f + 0.5f; const uint8_t* q = &c.tex[(size_t(int((v - std::floor(v)) * float(c.th)) % int(c.th)) * c.tw + size_t(int((u - std::floor(u)) * float(c.tw)) % int(c.tw))) * 4]; for (int k = 0; k < 3; ++k) rgb[k] = q[k]; }
            for (int k = 0; k < 3; ++k) im.rgb[(size_t(y) * im.w + x) * 3 + k] = uint8_t(std::clamp(rgb[k] * (wa * A[5] + wb * B[5] + wc * C[5]) * 1.2f, 0.f, 255.f));
        }
    }
}
static void Save(const std::string& out, const Pic& im) {
    const int row = (im.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * im.h, '\0');
    const auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M'; put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(im.w)); put(22, uint32_t(im.h)); d[26] = 1; d[28] = 24;
    for (int y = 0; y < im.h; ++y) for (int x = 0; x < im.w; ++x) for (int k = 0; k < 3; ++k) d[54 + size_t(im.h - 1 - y) * row + size_t(x) * 3 + k] = char(im.rgb[(size_t(y) * im.w + x) * 3 + 2 - k]);
    std::ofstream(out, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}
static int Sheet(const std::wstring& dir, const std::string& out, int only, float yaw) {
    Creature raven, snow;
    if (!LoadCreature(dir, "raven_01", "raven_walk_loop_01", raven) || !LoadCreature(dir, "snowman_01", "snowman_idle_loop_01", snow)) return 1;
    const ps::Rig rr = RigOf(raven), sr = RigOf(snow);
    constexpr float kWarn = 0.9f;
    struct Row { bool bird; float from, to; std::function<ps::Ask(float)> ask; };
    const std::vector<Row> rows = {
        { true, 0.f, kWarn, [](float t) { return ps::AskOf(ps::Rears(t / kWarn, kWarn)); } },
        { true, 0.f, 1.f, [](float t) { return ps::AskOf(ps::Stoops(t, t < 0.5f ? -0.62f * std::sin(t * 6.283f) : 0.55f * std::sin((t - 0.5f) * 6.283f), t < 0.5f ? 8.f : 38.f * std::sin((t - 0.5f) * 6.283f))); } },
        { false, 0.f, 1.25f, [](float t) { return ps::AskOf(ps::Heaves(ps::Heave::Throw, t, 0.6f)); } },
        { false, 0.f, 1.25f, [](float t) { return ps::AskOf(ps::Heaves(ps::Heave::Fan, t, 0.6f)); } },
        { false, 0.f, 1.25f, [](float t) { return ps::AskOf(ps::Heaves(ps::Heave::Call, t, 0.6f)); } },
    };
    const int cols = only < 0 ? 11 : 6, W = only < 0 ? 170 : 300, H = W, n = only < 0 ? int(rows.size()) : 2;
    Pic im{ cols * W, n * H, std::vector<uint8_t>(size_t(cols) * W * n * H * 3), std::vector<float>(size_t(cols) * W * n * H, 1e9f) };
    for (int k = 0; k < cols * n; ++k) {
        const Row& r = rows[size_t(only < 0 ? k / cols : only)];
        const float u = only < 0 ? float(k % cols) / float(cols - 1) : float(k) / float(cols * n - 1), t = r.from + (r.to - r.from) * u;
        const Creature& c = r.bird ? raven : snow;
        std::vector<Vec4> pos, rot;
        const float phase = t / std::max(0.1f, c.clip.duration);
        JointPose(c.clip, c.bones, phase - std::floor(phase), pos, rot);
        std::vector<ps::Mat> m = Fitted(c.model, pos, rot);
        if (!k) printf("the bones read as %s: %s\n", r.bird ? "a raven" : "a snowman", ps::Fits(m, r.bird ? rr : sr) ? "yes" : "NO");
        ps::Put(m, r.bird ? rr : sr, r.ask(t));
        DrawAt(c, m, r.bird ? 0.34f : 1.75f, yaw, r.bird ? -14.f : 6.f, r.bird ? 0.f : 0.78f, im, k % cols * W, k / cols * H, W, H, r.bird ? -1e9f : 0.f);
    }
    Save(out, im);
    return 0;
}
// v118: the movements of everyone else, a row each, as the game shows them: the sign, what follows it, and its rest.
struct Play { const char* name; const char* clip; ps::Beast beast; ps::Act act; float len, after, size, mid, spent; };
static const Play kPlays[] = {
    { "wintertroll_01", "wintertroll_walk_loop_01", ps::Beast::Troll, ps::Act::Run, 0.7f, 0.35f, 2.75f, 1.12f, 0.5f },
    { "wintertroll_01", "wintertroll_walk_loop_01", ps::Beast::Troll, ps::Act::Hit, 0.55f, 0.45f, 2.75f, 1.12f, 0.f },
    { "wintertroll_01", "wintertroll_walk_loop_01", ps::Beast::Troll, ps::Act::Toss, 0.6f, 0.45f, 2.75f, 1.12f, 0.f },
    { "wintertroll_01", "wintertroll_walk_loop_01", ps::Beast::Troll, ps::Act::Slam, 0.65f, 0.45f, 2.75f, 1.12f, 0.f },
    { "hedgehog_01", "hedgehog_walk_loop_01", ps::Beast::Hedgehog, ps::Act::Run, 0.7f, 0.5f, 5.f, 1.8f, 0.5f },
    { "hedgehog_01", "hedgehog_walk_loop_01", ps::Beast::Hedgehog, ps::Act::Toss, 0.6f, 0.45f, 5.f, 1.8f, 0.f },
    { "yeti_01", "yeti_walk_loop_01", ps::Beast::Yeti, ps::Act::Leap, 0.45f, 0.45f, 1.6f, 0.6f, 0.f },
    { "yeti_01", "yeti_walk_loop_01", ps::Beast::Yeti, ps::Act::Run, 0.55f, 0.35f, 1.6f, 0.6f, 0.5f },
    { "yeti_01", "yeti_idle_loop_01", ps::Beast::Yeti, ps::Act::Slam, 0.65f, 0.6f, 1.6f, 0.6f, 0.f },
    { "polarbear_01", "polarbear_walk_loop_01", ps::Beast::Bear, ps::Act::Run, 0.8f, 0.4f, 5.6f, 2.1f, 0.6f },
    { "polarbear_01", "polarbear_walk_loop_01", ps::Beast::Bear, ps::Act::Toss, 0.6f, 0.45f, 5.6f, 2.1f, 0.f },
    { "penguin_01", "penguin_walk_loop_01", ps::Beast::Penguin, ps::Act::Hit, 0.55f, 0.5f, 6.2f, 2.4f, 0.5f },
    { "penguin_01", "penguin_walk_loop_01", ps::Beast::Penguin, ps::Act::Toss, 0.6f, 0.45f, 6.2f, 2.4f, 0.f },
};
static ps::Moves ClipOf(const std::wstring& dir, const Creature& c, ps::Beast b, const ps::Rig& rig) {
    ps::Moves m;
    std::string d, err;
    Clip clip;
    if (!*ps::kClipOf[int(b)] || !scit::menu::PakReadFile(dir + L"\\data_assets_win32.pak", std::string("assets/") + ps::kClipOf[int(b)] + ".caf", d) || !Decode(d, clip, err)) return m;
    if (getenv("SCIT_CLIP")) for (int i = 0; i <= 64; ++i) { std::vector<Vec4> pos, rot; JointPose(clip, c.bones, float(i) / 64.f, pos, rot); const auto f = Fitted(c.model, pos, rot); const auto h = ps::Apply(f[6], rig.joint[6]); printf("%d/64 (%.2f s): head at %.2f %.2f %.2f\n", i, clip.duration, h[0], h[1], h[2]); }
    for (int i = 0; i < ps::kMoments; ++i) { std::vector<Vec4> pos, rot; JointPose(clip, c.bones, ps::MomentAt(b, i), pos, rot); ps::AddMoment(m, Fitted(c.model, pos, rot), rig); }
    return m;
}
static int Beasts(const std::wstring& dir, const std::string& out, int first, int rows, float yaw) {
    const int all = int(std::size(kPlays)), n = std::min(rows, all - first), cols = 12, W = 150;
    if (n <= 0) return 1;
    Pic im{ cols * W, n * W, std::vector<uint8_t>(size_t(cols) * W * n * W * 3), std::vector<float>(size_t(cols) * W * n * W, 1e9f) };
    for (int row = 0; row < n; ++row) {
        const Play& p = kPlays[first + row];
        Creature c;
        if (!LoadCreature(dir, p.name, p.clip, c)) return 1;
        const ps::Rig rig = RigOf(c);
        const ps::Moves moves = ClipOf(dir, c, p.beast, rig);
        ps::Walker now{};
        float phase = 0.f, most = 0.f, clock = 0.f, when = 0.f, where = 0.f, weigh = 0.f;
        int which = 0;
        const float lead = 0.08f, whole = lead + p.len + p.after + p.spent + 0.3f, dt = 1.f / 120.f;
        int k = 0;
        std::vector<ps::P3> was;
        for (; clock <= whole + dt && k < cols; clock += dt) {
            ps::Doing d;
            const float t = clock - lead;
            if (t >= 0.f && t < p.len) d = { p.act, t, p.len, false };
            else if (t >= p.len && t < p.len + p.after) d = { p.act, t - p.len, p.after, true };
            else if (t >= p.len + p.after && t < p.len + p.after + p.spent) d = { ps::Act::Spent, t - p.len - p.after, p.spent, true };
            ps::Follow(p.beast, now, phase, ps::Shows(p.beast, d), d.goes, dt);
            std::vector<Vec4> pos, rot;
            const float f = clock / std::max(0.1f, c.clip.duration);
            JointPose(c.clip, c.bones, f - std::floor(f), pos, rot);
            std::vector<ps::Mat> m = Fitted(c.model, pos, rot);
            if (!ps::Fits(m, rig)) { printf("%s: its bones do not fit\n", p.name); return 1; }
            ps::Put(m, rig, ps::AskOf(p.beast, now, moves, phase));
            std::vector<ps::P3> joint;
            for (size_t i = 0; i < m.size(); ++i) joint.push_back(ps::Apply(m[i], rig.joint[i]));
            if (!was.empty()) for (size_t i = 0; i < m.size(); ++i) if (const float v = std::hypot(joint[i][0] - was[i][0], joint[i][1] - was[i][1], joint[i][2] - was[i][2]) / dt / p.size; v > most) { most = v; when = t; which = int(i); where = phase; weigh = now[ps::Clip]; }
            was = joint;
            if (clock >= whole * float(k) / float(cols - 1) - dt * 0.5f) { DrawAt(c, m, p.size, yaw, 8.f, p.mid, im, k * W, row * W, W, W, 0.f); ++k; }
        }
        printf("row %d: %s, fastest joint %.1f body lengths a second (bone %d at %.2f s, clip at %.2f by %.2f)\n", first + row, p.name, most, which, when, where, weigh);
    }
    Save(out, im);
    return 0;
}
// v118: the game's own clip of one model, 6 pictures seen from ahead and 6 from the side.
static int Look(const std::wstring& dir, const std::string& out, const std::string& name, const std::string& clip) {
    Creature c;
    if (!LoadCreature(dir, name, clip, c)) return 1;
    float lo = 1e9f, hi = -1e9f, wide = 0.f;
    for (auto& v : c.model.v) { lo = std::min(lo, v.p[1]); hi = std::max(hi, v.p[1]); wide = std::max({ wide, std::fabs(v.p[0]), std::fabs(v.p[2]) }); }
    const int W = 220;
    Pic im{ 6 * W, 2 * W, std::vector<uint8_t>(size_t(12) * W * W * 3), std::vector<float>(size_t(12) * W * W, 1e9f) };
    for (int k = 0; k < 12; ++k) {
        std::vector<Vec4> pos, rot;
        JointPose(c.clip, c.bones, float(k % 6) / 6.f, pos, rot);
        DrawAt(c, Fitted(c.model, pos, rot), std::max(hi - lo, wide * 1.5f), k < 6 ? 195.f : 270.f, 8.f, (lo + hi) * 0.5f, im, k % 6 * W, k / 6 * W, W, W, 0.f);
    }
    Save(out, im);
    return 0;
}
int main(int argc, char** argv) {
    if (argc < 4) return 1;
    if (std::string(argv[2]) == "look" && argc > 5) { const std::string g = argv[1]; return Look(std::wstring(g.begin(), g.end()), argv[3], argv[4], argv[5]); }
    if (std::string(argv[2]) == "beasts") { const std::string g = argv[1]; return Beasts(std::wstring(g.begin(), g.end()), argv[3], argc > 4 ? atoi(argv[4]) : 0, argc > 5 ? atoi(argv[5]) : 99, argc > 6 ? float(atof(argv[6])) : 225.f); }
    if (std::string(argv[2]) == "sheet") { const std::string g = argv[1]; return Sheet(std::wstring(g.begin(), g.end()), argv[3], -1, argc > 4 ? float(atof(argv[4])) : 205.f); }
    if (std::string(argv[2]) == "strip" && argc > 4) { const std::string g = argv[1]; return Sheet(std::wstring(g.begin(), g.end()), argv[3], atoi(argv[4]), argc > 5 ? float(atof(argv[5])) : 205.f); }
    const std::string g = argv[1], what = argv[2], name = argv[3];
    Creature c;
    if (!LoadCreature(std::wstring(g.begin(), g.end()), name, "", c)) return 1;
    std::vector<scit::anim::skin::SkinPart> parts;
    std::string why;
    printf("%s: %zu bones, %zu matrices, %zu vertices, %zu triangles; parts read: %d %s\n", name.c_str(), c.bones.size(), c.model.inv.size(), c.model.v.size(), c.model.ix.size() / 3, int(scit::anim::skin::ParseSkinnedCrf(c.crf, parts, why)), why.c_str());
    for (auto& p : parts) printf("  part: %u vertices, %u triangles\n", p.vertices, p.triangles);
    float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
    std::vector<float> weight(c.bones.size());
    for (auto& v : c.model.v) { for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], v.p[k]); hi[k] = std::max(hi[k], v.p[k]); } for (int k = 0; k < 4; ++k) if (v.b[k] < weight.size()) weight[v.b[k]] += v.w[k]; }
    printf("  from %.3f %.3f %.3f to %.3f %.3f %.3f\n", lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]);
    const auto bind = ff::BindPositions(c.model.inv);
    for (size_t i = 0; i < c.bones.size(); ++i) printf("  %2zu parent %2d at %7.3f %7.3f %7.3f, weight %6.1f  %08x %s\n", i, c.bones[i].parent, bind[i][0], bind[i][1], bind[i][2], weight[i], c.bones[i].hash, c.bones[i].name.c_str());
    const uint32_t dirAt = At<uint32_t>(c.crf, 8), n = At<uint32_t>(c.crf, 16);
    for (uint32_t i = 0; i < n; ++i) if (At<uint32_t>(c.crf, dirAt + i * 32) == 0xBD9D53A3) {
        const uint32_t at = At<uint32_t>(c.crf, dirAt + i * 32 + 8);
        printf("  palette chunk:"); for (int k = 0; k < 40; ++k) printf(" %u", At<uint32_t>(c.crf, at + k * 4)); printf("\n");
    }
    return 0;
}
