// See creature_skin.hpp.
#include "rendering/creature_skin.hpp"

#include "anim/anim_data.hpp"
#include "anim/foot_fit_math.hpp"
#include "diagnostics/logger.hpp"
#include "menu/menu_files.hpp"
#include "rendering/partner_santa.hpp"
#include "shooter/creature_pose.hpp"
#include "shooter/shooter.hpp"

#include <string>
#include <vector>

namespace scit::rendering::creature_skin {
namespace {
namespace sk = anim::skin;
namespace ps = shooter::pose;
template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "pose", f, a...); }

struct Kind {
    const char* file;
    ps::Beast beast;
    ps::Rig rig;
    ps::Moves clip;                             // v118: the game's own clip that goes with it (creature_pose.hpp)
    std::vector<std::pair<UINT, UINT>> parts;   // vertices, triangles
    int start = -1;                             // the first register of its bones
    bool told = false, odd = false;
};
Kind g_kinds[] = { { "raven_01", ps::Beast::Raven, {}, {}, {} }, { "raven_02", ps::Beast::Raven, {}, {}, {} }, { "snowman_01", ps::Beast::Snowman, {}, {}, {} }, { "snowman_02", ps::Beast::Snowman, {}, {}, {} },
                   { "wintertroll_01", ps::Beast::Troll, {}, {}, {} }, { "wintertroll_02", ps::Beast::Troll, {}, {}, {} }, { "hedgehog_01", ps::Beast::Hedgehog, {}, {}, {} }, { "hedgehog_02", ps::Beast::Hedgehog, {}, {}, {} },
                   { "yeti_01", ps::Beast::Yeti, {}, {}, {} }, { "yeti_02", ps::Beast::Yeti, {}, {}, {} }, { "polarbear_01", ps::Beast::Bear, {}, {}, {} }, { "polarbear_02", ps::Beast::Bear, {}, {}, {} },
                   { "penguin_01", ps::Beast::Penguin, {}, {}, {} }, { "penguin_02", ps::Beast::Penguin, {}, {}, {} } };
int g_state = 0;                                // 0 not read, 1 ready, -1 unreadable
// The skin matrices of a pose: turns and places of the bones x the inverse of the unposed ones.
std::vector<ps::Mat> Skinned(const std::vector<std::array<float, 16>>& inverse, const std::vector<santa_anim::Vec4>& pos, const std::vector<santa_anim::Vec4>& rot) {
    std::vector<ps::Mat> m(inverse.size());
    for (size_t i = 0; i < m.size(); ++i) {
        const auto& q = rot[i];
        for (int j = 0; j < 4; ++j) {
            const float* r = &inverse[i][size_t(j) * 4];
            const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
            m[i].r[0][j] = r[0] + 2 * (q[1] * cz - q[2] * cy) + (j == 3 ? pos[i][0] : 0.f);
            m[i].r[1][j] = r[1] + 2 * (q[2] * cx - q[0] * cz) + (j == 3 ? pos[i][1] : 0.f);
            m[i].r[2][j] = r[2] + 2 * (q[0] * cy - q[1] * cx) + (j == 3 ? pos[i][2] : 0.f);
        }
    }
    return m;
}
bool Ready() {
    if (g_state) return g_state > 0;
    g_state = -1;
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    for (Kind& k : g_kinds) {
        std::string crf, why;
        std::vector<sk::SkinPart> parts;
        std::vector<santa_anim::Bone> bones;
        std::vector<std::array<float, 16>> inverse;
        if (!menu::PakReadFile(dir + L"\\data_assets_win32.pak", std::string("assets/") + k.file + ".crf", crf) || !sk::ParseSkinnedCrf(crf, parts, why) || !santa_anim::ReadSkeleton(crf, bones, why) ||
            !sk::ReadBindMatrices(crf, inverse, why) || inverse.size() != bones.size() || int(bones.size()) != ps::kBonesOf[int(k.beast)]) {
            Log("%s is unreadable (%s): it moves as the game has it", k.file, why.c_str());
            continue;                           // (no parts: it is never found)
        }
        const auto joints = anim::footfit::BindPositions(inverse);
        for (size_t i = 0; i < bones.size(); ++i) { k.rig.parent.push_back(bones[i].parent); k.rig.joint.push_back({ joints[i][0], joints[i][1], joints[i][2] }); }
        for (const auto& p : parts) k.parts.push_back({ p.vertices, p.triangles });
        const char* name = ps::kClipOf[int(k.beast)];
        std::string caf;
        santa_anim::Clip clip;
        if (!*name) continue;
        if (!menu::PakReadFile(dir + L"\\data_assets_win32.pak", std::string("assets/") + name + ".caf", caf) || !santa_anim::Decode(caf, clip, why)) { Log("%s is unreadable (%s): %s goes without it", name, why.c_str(), k.file); continue; }
        std::vector<santa_anim::Vec4> pos, rot;
        for (int i = 0; i < ps::kMoments; ++i) { santa_anim::JointPose(clip, bones, ps::MomentAt(k.beast, i), pos, rot); ps::AddMoment(k.clip, Skinned(inverse, pos, rot), k.rig); }
    }
    g_state = 1;
    return true;
}
bool Read(const float* c, int start, size_t n, std::vector<ps::Mat>& m) {
    m.resize(n);
    for (size_t i = 0; i < n; ++i) sk::ReadBone(sk::Layout::R34, c + (size_t(start) + i * 3) * 4, m[i]);
    return true;
}
UINT g_start = 0, g_count = 0;
bool g_put = false;
std::vector<float> g_regs;
std::vector<ps::Mat> g_m;
} // namespace

void BeforeDraw(IDirect3DDevice9* dev, UINT nv, UINT np) {
    g_put = false;
    if (g_state < 0 || !shooter::Active() || !Ready()) return;
    Kind* kind = nullptr;
    for (Kind& k : g_kinds) for (const auto& p : k.parts) if (p.first == nv && p.second == np) kind = &k;
    if (!kind) return;
    const float* c = partner_santa::Constants();
    const float at[3] = { c[3], c[7], c[11] };          // the world matrix, c0 to c2: its place
    ps::Ask ask;
    if (!shooter::PoseOf(int(kind->beast), at, kind->clip, ask)) return;
    const size_t n = kind->rig.parent.size();
    bool ok = kind->start >= 0 && Read(c, kind->start, n, g_m) && ps::Fits(g_m, kind->rig);
    for (int s = 3; !ok && s + int(n) * 3 <= 256; ++s)
        if (Read(c, s, n, g_m) && ps::Fits(g_m, kind->rig)) { ok = true; kind->start = s; }
    if (!ok) {
        if (!kind->odd) { kind->odd = true; Log("%s: its bones were not found in a draw at %.1f %.1f %.1f: left as it is", kind->file, double(at[0]), double(at[1]), double(at[2])); }
        return;
    }
    if (!kind->told) { kind->told = true; Log("%s: %u bones at c%d, moved for the first time", kind->file, unsigned(n), kind->start); }
    ps::Put(g_m, kind->rig, ask);
    g_regs.resize(n * 12);
    for (size_t i = 0; i < n; ++i) sk::WriteBone(sk::Layout::R34, g_m[i], g_regs.data() + i * 12);
    for (float f : g_regs) if (!std::isfinite(f)) return;
    g_start = UINT(kind->start);
    g_count = UINT(n * 3);
    g_put = SUCCEEDED(dev->SetVertexShaderConstantF(g_start, g_regs.data(), g_count));
}

void AfterDraw(IDirect3DDevice9* dev) {
    if (g_put) dev->SetVertexShaderConstantF(g_start, partner_santa::Constants() + size_t(g_start) * 4, g_count);
    g_put = false;
}
} // namespace scit::rendering::creature_skin
