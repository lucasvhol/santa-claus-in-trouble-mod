// See partner_santa.hpp.
#include "rendering/partner_santa.hpp"

#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "rendering/partner_hero.hpp"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>

namespace scit::rendering::partner_santa {
namespace {

namespace sk = anim::skin;
using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char b[400];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "partner", "%s", b);
}

constexpr UINT kRegs = 256;
float g_vs[kRegs * 4] = {};
struct Upload { UINT start = 0, count = 0; uint64_t frame = ~0ull; };
Upload g_big;            // the last bone block: one large upload, or (v14.1, what the game does) a run of
uint64_t g_frame = 0;    // 3-register uploads one bone after the other (c80, c83, ... for Santa's 48 bones)
struct Run { UINT start = 0, end = 0, per = 0; uint64_t frame = ~0ull; };
Run g_run;
// v14.1 diagnostics: the last uploads (start, count, frame) and how many Santa draws were described.
struct Recent { UINT start, count; uint64_t frame; };
Recent g_recent[24] = {};
int g_recentAt = 0;
int g_described = 0;

// What the game set up for this Santa draw (first few in a level): uploads, vertex format, buffer.
void Describe(IDirect3DDevice9* dev, UINT numVertices, UINT primCount) {
    if (g_described >= 4 || !game::InLevel()) return;
    ++g_described;
    char ups[700] = "";
    for (int k = 0; k < 24; ++k) {
        const Recent& r = g_recent[(g_recentAt + k) % 24];
        if (!r.count) continue;
        char e[40];
        std::snprintf(e, sizeof e, " c%u+%u%s", r.start, r.count, r.frame == g_frame ? "" : "(old)");
        strncat_s(ups, e, _TRUNCATE);
    }
    Log("draw %d (%u verts, %u tris), last uploads:%s", g_described, numVertices, primCount, ups[0] ? ups : " none");
    char decl[400] = "";
    IDirect3DVertexDeclaration9* vd = nullptr;
    if (SUCCEEDED(dev->GetVertexDeclaration(&vd)) && vd) {
        D3DVERTEXELEMENT9 el[MAXD3DDECLLENGTH + 1] = {};
        UINT n = MAXD3DDECLLENGTH + 1;
        if (SUCCEEDED(vd->GetDeclaration(el, &n)))
            for (UINT i = 0; i < n && el[i].Stream != 0xFF; ++i) {
                char e[40];
                std::snprintf(e, sizeof e, " s%u+%u:u%u/t%u", el[i].Stream, el[i].Offset, el[i].Usage, el[i].Type);
                strncat_s(decl, e, _TRUNCATE);
            }
        vd->Release();
    }
    DWORD fvf = 0;
    dev->GetFVF(&fvf);
    Log("  vertex format:%s (usage 1 = blend weights, 2 = blend indices) fvf %08lx", decl[0] ? decl : " none", fvf);
    for (UINT st = 0; st < 3; ++st) {
        IDirect3DVertexBuffer9* vb = nullptr;
        UINT off = 0, stride = 0;
        if (FAILED(dev->GetStreamSource(st, &vb, &off, &stride)) || !vb) continue;
        D3DVERTEXBUFFER_DESC d{};
        vb->GetDesc(&d);
        vb->Release();
        Log("  stream %u: %u bytes, stride %u, usage %08lx (%s), pool %d", st, d.Size, stride, d.Usage,
            (d.Usage & D3DUSAGE_DYNAMIC) ? "dynamic: rewritten by the CPU" : "static", int(d.Pool));
    }
    IDirect3DVertexShader9* vs = nullptr;
    const bool shader = SUCCEEDED(dev->GetVertexShader(&vs)) && vs;
    if (vs) vs->Release();
    Log("  vertex shader: %s", shader ? "yes" : "none (fixed function)");
}

bool IsSanta(UINT numVertices, UINT primCount) {
    return (numVertices == 8426 && primCount == 14796) || (numVertices == 202 && primCount == 360);
}

// ---- my Santa ----
bool g_haveMe = false, g_facingKnown = false;
float g_facing = 180.f, g_size = 1.5f;
float g_feet[3] = {}, g_yaw = 0.f;
bool g_captured = false;
std::string g_myPose, g_myPoseNext;

// ---- the partner ----
bool g_show = false;
float g_ppos[3] = {}, g_pyaw = 0.f;
int g_phero = -1;
std::vector<sk::Bone34> g_plocal;
bool g_drew = false, g_drewNext = false;

// ---- the partner's suit ----
constexpr int kOwnHue = -2;        // the settings file asks for a hue of its own
struct Tex {
    std::atomic<int> state{ 0 };   // 0 not started, 1 loading, 2 decoded, 3 uploaded, -1 failed
    std::vector<overlay::skin::Image> img;   // one, or the rainbow's steps
    int dye = -1;                  // the colour in it
};
Tex g_tex;
int g_wantDye = 1;                 // green, until it is known what they wear
std::vector<IDirect3DTexture9*> g_suits, g_nextSuits;   // the colour they are shown in; the next one, a texture a frame
uint64_t g_suitFrame = ~0ull;
IDirect3DTexture9* Suit() { return g_suits.empty() ? nullptr : g_suits[g_suits.size() > 1 ? size_t(sk::DyeNow(sk::kRainbow, GetTickCount64()) - sk::kRainbowDye) % g_suits.size() : 0]; }
void DropSuits(std::vector<IDirect3DTexture9*>& v) { for (auto* t : v) if (t) t->Release(); v.clear(); }

std::wstring GameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/"));
}

void LoadThread(int dye, float hue) {
    std::string dds;
    std::vector<uint8_t> rgba;
    uint32_t w = 0, h = 0;
    if (!menu::PakReadFile(GameDir() + L"\\data_textures_win32.pak", "textures/santa_claus_01_c.dds", dds) ||
        !overlay::skin::DecodeDds(dds, rgba, w, h)) {
        Log("santa_claus_01_c.dds unreadable: the partner keeps the red suit");
        g_tex.state = -1;
        return;
    }
    const auto cloth = sk::FindCloth(rgba, w, h);
    uint8_t rgb[3];
    if (dye == sk::kRainbow) {     // a quarter of the size: there are 18 of them
        std::vector<uint8_t> one;
        while (w > 512 && h > 512) {
            one.resize(size_t(w / 2) * (h / 2) * 4);
            for (uint32_t y = 0; y < h / 2; ++y) for (uint32_t x = 0; x < w / 2; ++x) for (size_t c = 0; c < 4; ++c) {
                const size_t p = (size_t(y) * 2 * w + size_t(x) * 2) * 4 + c;
                one[(size_t(y) * (w / 2) + x) * 4 + c] = uint8_t((rgba[p] + rgba[p + 4] + rgba[p + size_t(w) * 4] + rgba[p + size_t(w) * 4 + 4] + 2) / 4);
            }
            rgba.swap(one);
            w /= 2;
            h /= 2;
        }
        const auto shrunk = sk::FindCloth(rgba, w, h);
        for (int i = 0; i < sk::kRainbowSteps; ++i) {
            sk::DyeColour(sk::kRainbowDye + i, rgb);
            sk::DyeCloth(rgba, shrunk, rgb, one);
            g_tex.img.push_back(overlay::skin::BuildMips(one, w, h));
        }
    } else {
        if (dye == kOwnHue) sk::HueColour(hue, rgb); else sk::DyeColour(dye, rgb);
        if (dye) sk::DyeCloth(rgba, cloth, rgb, rgba);
        g_tex.img.push_back(overlay::skin::BuildMips(rgba, w, h));
    }
    Log("partner suit ready: colour %d, %ux%u, %zu pixels of cloth", dye, w, h, cloth.pixels);
    g_tex.state = 2;
}

void UploadTexture(IDirect3DDevice9* dev) {
    if (g_tex.state != 2 || g_suitFrame == g_frame) return;
    g_suitFrame = g_frame;
    const auto& img = g_tex.img[g_nextSuits.size()];
    IDirect3DTexture9* made = nullptr;
    if (FAILED(dev->CreateTexture(img.w, img.h, UINT(img.levels.size()), 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &made, nullptr))) {
        Log("couldn't create the partner's texture");
        DropSuits(g_nextSuits);
        g_tex.img.clear();
        g_tex.state = -1;
        return;
    }
    for (UINT l = 0; l < img.levels.size(); ++l) {
        D3DLOCKED_RECT lr{};
        if (FAILED(made->LockRect(l, &lr, nullptr, 0))) continue;
        const UINT lw = std::max(1u, img.w >> l), lh = std::max(1u, img.h >> l);
        for (UINT y = 0; y < lh; ++y)
            std::memcpy(static_cast<uint8_t*>(lr.pBits) + size_t(y) * lr.Pitch, img.levels[l].data() + size_t(y) * lw * 4, size_t(lw) * 4);
        made->UnlockRect(l);
    }
    g_nextSuits.push_back(made);
    if (g_nextSuits.size() < g_tex.img.size()) return;
    DropSuits(g_suits);                // (until then they keep the colour they have)
    g_suits.swap(g_nextSuits);
    g_tex.img = {};
    g_tex.state = 3;
}

// ---- once-only notes ----
bool g_loggedStages = false, g_loggedNoBlock = false, g_loggedLayout = false, g_loggedSpace = false, g_loggedNoWorld = false;

// The stage holding Santa's colour texture in this draw (2048 x 2048; the shadow pass may have none): -1 = none.
int SuitStage(IDirect3DDevice9* dev) {
    int found = -1;
    char list[256] = "";
    for (DWORD s = 0; s < 8; ++s) {
        IDirect3DBaseTexture9* t = nullptr;
        if (FAILED(dev->GetTexture(s, &t)) || !t) continue;
        IDirect3DTexture9* t2 = nullptr;
        if (SUCCEEDED(t->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t2))) && t2) {
            D3DSURFACE_DESC d{};
            t2->GetLevelDesc(0, &d);
            t2->Release();
            if (found < 0 && d.Width == 2048 && d.Height == 2048) found = int(s);
            if (!g_loggedStages) {
                char e[48];
                std::snprintf(e, sizeof e, "%s%lu:%ux%u/%d", list[0] ? " " : "", s, d.Width, d.Height, int(d.Format));
                strncat_s(list, e, _TRUNCATE);
            }
        }
        t->Release();
    }
    if (!g_loggedStages) {
        g_loggedStages = true;
        Log("Santa's draw: textures %s -> the suit at stage %d", list[0] ? list : "(none)", found);
    }
    return found;
}

// A world matrix for model-space bones: three or four registers outside the bone block whose translation is
// Santa's feet (within 1.5 m). Register index and layout, or -1.
struct WorldReg { int reg = -1; sk::Layout layout = sk::Layout::None; };
// `only`: the one found before; sized: not one of size 1 (near the level's zero point any matrix that does nothing would do).
WorldReg FindWorld(UINT blockStart, UINT blockCount, WorldReg only = {}, bool sized = false) {
    WorldReg best;
    float bestD = 1.5f;
    for (UINT r = 0; r + 4 <= kRegs; ++r) {
        if (r + 4 > blockStart && r < blockStart + blockCount) continue;
        if (only.reg >= 0 && r != UINT(only.reg)) continue;
        const float* v = g_vs + size_t(r) * 4;
        for (sk::Layout l : { sk::Layout::R34, sk::Layout::R44 }) {
            sk::Bone34 b{};
            sk::ReadBone(l, v, b);
            float n0 = 0, n1 = 0;
            for (int i = 0; i < 3; ++i) { n0 += b.r[i][0] * b.r[i][0]; n1 += b.r[i][1] * b.r[i][1]; }
            if (n0 < 0.25f || n0 > 16.f || std::fabs(n0 - n1) > 0.05f * n0) continue;   // not a rotation x scale
            if (sized && std::fabs(n0 - 1.f) < 0.1f) continue;
            if (l == sk::Layout::R44 && std::fabs(v[15] - 1.f) > 1e-3f) continue;
            const float d = std::sqrt((b.r[0][3] - g_feet[0]) * (b.r[0][3] - g_feet[0]) + (b.r[1][3] - g_feet[1]) * (b.r[1][3] - g_feet[1]) +
                                      (b.r[2][3] - g_feet[2]) * (b.r[2][3] - g_feet[2]));
            if (d < bestD) { bestD = d; best = { int(r), l }; }
        }
    }
    return best;
}

} // namespace

void OnSetVertexShaderConstantF(UINT start, const float* data, UINT count) {
    if (!data || start >= kRegs) return;
    const UINT n = std::min(count, kRegs - start);
    __try { std::memcpy(g_vs + size_t(start) * 4, data, size_t(n) * 16); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    if (n >= 120) g_big = { start, n, g_frame };
    if (n == 3 || n == 4) {
        if (g_run.frame == g_frame && g_run.per == n && start == g_run.end) g_run.end += n;
        else g_run = { start, start + n, n, g_frame };
        if ((g_run.end - g_run.start) / g_run.per >= 40) g_big = { g_run.start, g_run.end - g_run.start, g_frame };
    }
    g_recent[g_recentAt] = { start, n, g_frame };
    g_recentAt = (g_recentAt + 1) % 24;
}

void AfterDraw(IDirect3DDevice9* dev, D3DPRIMITIVETYPE type, INT base, UINT minIndex, UINT numVertices, UINT startIndex, UINT primCount) {
    // The Definitive edition: mine may be any of the four heroes, and the partner's another one.
    const int mine = core::kDefinitive ? gameplay::heroes::Playing() : 0;
    const bool other = core::kDefinitive && g_show && g_phero >= 0 && g_phero != mine;
    const partner_hero::Part part = core::kDefinitive && dev ? partner_hero::PartOf(mine, numVertices, primCount) : partner_hero::Part::None;
    if (!dev || (core::kDefinitive ? part == partner_hero::Part::None : !IsSanta(numVertices, primCount))) return;
    Describe(dev, numVertices, primCount);
    if (g_big.frame != g_frame) {
        if (!g_loggedNoBlock && game::InLevel()) { g_loggedNoBlock = true; Log("Santa drawn without a bone upload this frame (skinned on the CPU?): no partner model"); }
        return;
    }
    const float* block = g_vs + size_t(g_big.start) * 4;
    const sk::Layout layout = sk::DetectLayout(block, g_big.count);
    const int per = sk::RegsPerBone(layout);
    if (layout == sk::Layout::None || per == 0) {
        if (!g_loggedLayout) { g_loggedLayout = true; Log("bone block c%u x %u: layout not recognised", g_big.start, g_big.count); }
        return;
    }
    const UINT nb = g_big.count / UINT(per);
    if (!g_loggedLayout) { g_loggedLayout = true; Log("bone block c%u x %u: %u bones, %s", g_big.start, g_big.count, nb, sk::LayoutName(layout)); }

    if (!g_haveMe) {
        game::Vec3 f{};
        g_haveMe = game::GetPos(f);
        g_feet[0] = f.x; g_feet[1] = f.y; g_feet[2] = f.z;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_yaw);
    }
    if (!g_haveMe) return;
    std::vector<sk::Bone34> bones(nb);
    float c[3] = {};
    for (UINT i = 0; i < nb; ++i) {
        sk::ReadBone(layout, block + size_t(i) * per * 4, bones[i]);
        for (int k = 0; k < 3; ++k) c[k] += bones[i].r[k][3] / float(nb);
    }
    const float dFeet = std::sqrt((c[0] - g_feet[0]) * (c[0] - g_feet[0]) + (c[1] - g_feet[1]) * (c[1] - g_feet[1]) + (c[2] - g_feet[2]) * (c[2] - g_feet[2]));
    const float dOrigin = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
    static WorldReg known;
    WorldReg wr;
    if (dOrigin < 2.5f) wr = dFeet >= 3.f ? FindWorld(g_big.start, g_big.count) : FindWorld(g_big.start, g_big.count, known, true);
    if (dFeet >= 3.f && wr.reg >= 0) known = wr;
    const sk::Space space = sk::SpaceOf(dFeet, dOrigin, wr.reg >= 0);
    const bool worldSpace = space == sk::Space::World, modelSpace = space == sk::Space::Model;
    if (wr.reg >= 0) {   // v22.1
        sk::Bone34 w{};
        sk::ReadBone(wr.layout, g_vs + size_t(wr.reg) * 4, w);
        const float turn = std::atan2(w.r[0][2], w.r[2][2]) * 57.29578f - g_yaw;
        if (const float size = std::sqrt(w.r[0][0] * w.r[0][0] + w.r[1][0] * w.r[1][0] + w.r[2][0] * w.r[2][0]); size > 0.2f && size < 6.f) g_size = size;
        if (std::fabs(w.r[0][0] - w.r[2][2]) < 0.05f) { g_facing = turn - 360.f * std::floor(turn / 360.f); g_facingKnown = true; }
    }
    if (!g_loggedSpace) {
        g_loggedSpace = true;
        Log("bones in %s (centre %.2f m from the feet, %.2f m from the origin)%s", worldSpace ? "world space" : modelSpace ? "model space" : "an unknown space",
            double(dFeet), double(dOrigin), modelSpace ? (wr.reg >= 0 ? ", world matrix found" : ", no world matrix found") : "");
        if (modelSpace && wr.reg >= 0) Log("world matrix at c%d (%s)", wr.reg, sk::LayoutName(wr.layout));
    }
    if (!worldSpace && !(modelSpace && wr.reg >= 0)) {
        if (modelSpace && !g_loggedNoWorld) { g_loggedNoWorld = true; Log("no partner model: model-space bones without a world matrix"); }
        return;
    }

    // My pose, relative to my feet and facing (from the first full block of the frame).
    const float origin[3] = { 0, 0, 0 };
    if (!g_captured && nb >= 47) {
        g_captured = true;
        std::vector<sk::Bone34> local(nb);
        if (worldSpace) {
            const sk::Rigid toLocal = sk::Inverse(sk::YawMove(origin, 0.f, g_feet, g_yaw));
            for (UINT i = 0; i < nb; ++i) local[i] = sk::Apply(toLocal, bones[i]);
        } else {
            local = bones;
        }
        g_myPoseNext = sk::EncodePose(local);
    }

    if (!g_show || (!other && g_plocal.size() < nb)) return;
    if (other && (part != partner_hero::Part::Body || !partner_hero::Ready(dev, g_phero) || int(g_plocal.size()) != partner_hero::Bones(g_phero))) return;
    const UINT pb = other ? UINT(g_plocal.size()) : nb;           // his bones may be more or fewer than mine
    const UINT count = std::max(g_big.count, (pb + (pb == 47 ? 1u : 0u)) * UINT(per));   // (47: Santa without the tip of his right boot, see below)
    if (g_big.start + count > 239) return;                       // the shader's lights begin there
    UploadTexture(dev);
    const int stage = other || (core::kDefinitive && mine != gameplay::heroes::kSanta) ? -1 : SuitStage(dev);
    std::vector<float> regs(block, block + size_t(count) * 4);
    float worldRegs[16] = {};
    if (worldSpace) {
        const sk::Rigid place = sk::YawMove(origin, 0.f, g_ppos, g_pyaw);
        for (UINT i = 0; i < pb; ++i) sk::WriteBone(layout, sk::Apply(place, g_plocal[i]), regs.data() + size_t(i) * per * 4);
    } else {
        for (UINT i = 0; i < pb; ++i) sk::WriteBone(layout, g_plocal[i], regs.data() + size_t(i) * per * 4);
        sk::Bone34 w{};
        const float* wv = g_vs + size_t(wr.reg) * 4;
        std::memcpy(worldRegs, wv, sizeof worldRegs);
        sk::ReadBone(wr.layout, wv, w);
        sk::WriteBone(wr.layout, sk::Apply(sk::YawMove(g_feet, g_yaw, g_ppos, g_pyaw), w), worldRegs);
    }
    // The HD Santa's file asks for one bone more than he has (322 points of the right boot's tip), so there the shader reads what lies after
    // his: one of my bones, or something left there long ago. The toe's own neighbour is in place of it (for my own Santa: ff::ToeTip).
    {
        const float* last = regs.data() + size_t(pb - 1) * per * 4;
        for (UINT i = pb; i < count / UINT(per); ++i) std::memcpy(regs.data() + size_t(i) * per * 4, last, size_t(per) * 16);
    }
    const UINT worldCount = wr.layout == sk::Layout::R34 ? 3u : 4u;
    IDirect3DBaseTexture9* old = nullptr;
    IDirect3DTexture9* suit = Suit();
    const bool swap = suit && stage >= 0 && SUCCEEDED(dev->GetTexture(DWORD(stage), &old));
    dev->SetVertexShaderConstantF(g_big.start, regs.data(), count);
    if (!worldSpace) dev->SetVertexShaderConstantF(UINT(wr.reg), worldRegs, worldCount);
    if (swap) dev->SetTexture(DWORD(stage), suit);
    bool drew = true;
    if (other) drew = partner_hero::Draw(dev, g_phero, mine);
    else dev->DrawIndexedPrimitive(type, base, minIndex, numVertices, startIndex, primCount);
    // Back as the game left it.
    if (swap) {
        dev->SetTexture(DWORD(stage), old);
        if (old) old->Release();
    }
    dev->SetVertexShaderConstantF(g_big.start, block, count);
    if (!worldSpace) dev->SetVertexShaderConstantF(UINT(wr.reg), g_vs + size_t(wr.reg) * 4, worldCount);
    g_drewNext |= drew;
}

const float* Constants() { return g_vs; }
bool IsSantaDraw(UINT numVertices, UINT primCount) { return IsSanta(numVertices, primCount); }
bool World(sk::Bone34& out) {
    if (g_big.frame != g_frame) return false;
    game::Vec3 f{};
    if (!g_haveMe) {
        if (!game::GetPos(f)) return false;
        g_haveMe = true;
        g_feet[0] = f.x; g_feet[1] = f.y; g_feet[2] = f.z;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_yaw);
    }
    // Near the middle of the level (every first level starts there) other matrices lie as near to him as his own: the register found
    // away from it is remembered, and until then it is the one the game's shader has had in every log, c0.
    static WorldReg known{ 0, sk::Layout::R34 };
    WorldReg w = known;
    if (g_feet[0] * g_feet[0] + g_feet[1] * g_feet[1] + g_feet[2] * g_feet[2] > 9.f) {
        w = FindWorld(g_big.start, g_big.count);
        if (w.reg >= 0) known = w;
    }
    if (w.reg < 0) return false;
    sk::ReadBone(w.layout, g_vs + size_t(w.reg) * 4, out);
    return true;
}
bool Bones(BoneBlock& out) {
    if (g_big.frame != g_frame) return false;
    const float* regs = g_vs + size_t(g_big.start) * 4;
    out = { sk::DetectLayout(regs, g_big.count), g_big.start, g_big.count, regs, g_facingKnown, g_facing };
    return sk::RegsPerBone(out.layout) > 0;
}

void OnDeviceGone() {
    DropSuits(g_suits);
    DropSuits(g_nextSuits);
    if (g_tex.state == 3) g_tex.state = 0;   // made again
    partner_hero::OnDeviceGone();
}

void OnFrameEnd(const core::ModConfig& cfg) {
    const int want = cfg.coop_partner_hue != 120.f ? kOwnHue : g_wantDye;
    if (g_tex.state == 0 || (g_tex.state == 3 && g_tex.dye != want)) {
        g_tex.state = 1;
        g_tex.dye = want;
        std::thread(LoadThread, want, cfg.coop_partner_hue).detach();
    }
    g_myPose = g_captured ? g_myPoseNext : std::string();
    g_drew = g_drewNext;
    g_drewNext = false;
    g_captured = false;
    g_haveMe = false;
    ++g_frame;
}

const std::string& MyPose() { return g_myPose; }

void SetPartner(bool show, const float pos[3], float yaw, const std::vector<anim::skin::Bone34>& local, int hero) {
    g_phero = hero;
    g_show = show && !local.empty();
    if (!g_show) return;
    std::memcpy(g_ppos, pos, sizeof g_ppos);
    g_pyaw = yaw;
    g_plocal = local;
}

float Facing() { return g_facing; }
float Size() { return g_size; }
bool DrewPartner() { return g_drew; }
void SetSuit(int dye) { g_wantDye = dye; }

} // namespace scit::rendering::partner_santa
