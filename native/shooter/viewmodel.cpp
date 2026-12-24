#include "gameplay/hazard_models.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/snow_fx.hpp"
#include "shooter/baked.hpp"
// See viewmodel.hpp.
#include "menu/native_menu.hpp"
#include "shooter/sfx.hpp"
#include "shooter/viewmodel.hpp"

#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "rendering/partner_santa.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "shooter/attack_art.hpp"
#include "shooter/attack_fx.hpp"
#include "shooter/original_art.hpp"
#include "shooter/paint.hpp"
#include "shooter/santa_arms.hpp"
#include "rendering/world_camera.hpp"
#include "shooter/shooter.hpp"

#include <cmath>
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace scit::shooter::view {
namespace {

constexpr DWORD kFvf = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1;
static_assert(sizeof(vm::Vtx) == 36, "the weapon's corners are handed to the device as they are");

#ifdef SCIT_TOY_LIGHT
#include "toy_ps.h"
#include "toy_vs.h"
#endif
IDirect3DPixelShader9* g_toy = nullptr;
IDirect3DVertexShader9* g_toyVertex = nullptr;
IDirect3DStateBlock9* g_state = nullptr;
IDirect3DSurface9* g_depth = nullptr;
UINT g_depthW = 0, g_depthH = 0;
bool g_failed = false, g_logged = false;
vm::Drawn g_drawn;
int g_hidden = 0, g_kept = 0;
bool g_loggedHide = false;

IDirect3DTexture9* g_tex[paint::kMats] = {};
bool g_texTried[paint::kMats] = {};
bool g_prepared = false;
// Santa's model and picture, read once from the game's own files.
arms::Arm g_right, g_left, g_under, g_boots[2];
std::vector<uint8_t> g_santa;      // RGBA
uint32_t g_santaW = 0, g_santaH = 0;
int g_armsState = 0;               // 0 not tried, 1 there, -1 not to be had

void Log(const char* text);
std::wstring GameDir() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring p(exe);
    for (int up = 0; up < 4; ++up) {   // beside the game, or a tool in the mod's build folder
        const size_t cut = p.find_last_of(L"\\/");
        if (cut == std::wstring::npos) break;
        p = p.substr(0, cut);
        if (GetFileAttributesW((p + L"\\data_assets_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    return {};
}
void LoadArmsOnce() {
    if (g_armsState) return;
    g_armsState = -1;
    const std::wstring dir = GameDir();
    std::string crf, dds, err, noteR, noteL;
    arms::Model model;
    if (dir.empty() || !menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", crf) || !arms::Read(crf, model, err)) {
        Log(("Santa's model can't be read: the plain arms stay. " + err).c_str());
        return;
    }
    if (!menu::PakReadFile(dir + L"\\data_textures_win32.pak", "textures/santa_claus_01_c.dds", dds) || !overlay::skin::DecodeDds(dds, g_santa, g_santaW, g_santaH) || !g_santaW) {
        Log("Santa's picture can't be read: the plain arms stay");
        return;
    }
    if (!arms::Cut(model, 0, vm::RightPose(), g_santa, g_santaW, g_santaH, g_right, noteR) || !arms::Cut(model, 1, vm::LeftPose(), g_santa, g_santaW, g_santaH, g_left, noteL)) {
        Log(("Santa's arms can't be cut from his model: " + noteR + " " + noteL).c_str());
        return;
    }
    std::string noteU;
    const bool under = arms::Cut(model, 1, vm::UnderPose(), g_santa, g_santaW, g_santaH, g_under, noteU);
    vm::UseArms(&g_right, &g_left, under ? &g_under : nullptr);
    std::string boots[2];
    if (arms::Boot(model, 0, g_boots[0], boots[0]) && arms::Boot(model, 1, g_boots[1], boots[1])) vm::UseBoots(&g_boots[0], &g_boots[1]);
    Log((boots[0] + "; " + boots[1]).c_str());
    g_armsState = 1;
    Log(noteR.c_str());
    Log(noteL.c_str());
}

// A picture for a surface, with its smaller copies made here (a plain box filter).
IDirect3DTexture9* Texture(IDirect3DDevice9* dev, int mat) {
    if (g_tex[mat] || g_texTried[mat]) return g_tex[mat];
    g_texTried[mat] = true;
    std::vector<uint32_t> px;
    UINT w = paint::kSize, h = paint::kSize;
    if (mat == paint::kSanta) {
        if (g_santa.empty()) return nullptr;
        w = g_santaW; h = g_santaH;
        px.resize(size_t(w) * h);
        for (size_t i = 0; i < px.size(); ++i) px[i] = 0xFF000000u | uint32_t(g_santa[i * 4]) << 16 | uint32_t(g_santa[i * 4 + 1]) << 8 | g_santa[i * 4 + 2];
        std::vector<uint8_t>().swap(g_santa);
    } else if (art::Is(mat)) {   // v100: a panel of one of the game's pictures, or one painted by us
        uint32_t aw = 0, ah = 0;
        if (!art::Pixels(mat, px, aw, ah)) return nullptr;
        w = aw; h = ah;
    } else if (!baked::resource(600+mat).array(px) || px.size()!=size_t(w)*h) paint::Make(paint::Mat(mat), px);
    IDirect3DTexture9* t = nullptr;
    if (FAILED(dev->CreateTexture(w, h, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr)) || !t) return nullptr;
    const DWORD levels = t->GetLevelCount();
    for (DWORD l = 0; l < levels; ++l) {
        D3DLOCKED_RECT r{};
        if (SUCCEEDED(t->LockRect(l, &r, nullptr, 0))) {
            for (UINT y = 0; y < h; ++y) std::memcpy(static_cast<uint8_t*>(r.pBits) + size_t(y) * r.Pitch, px.data() + size_t(y) * w, size_t(w) * 4);
            t->UnlockRect(l);
        }
        if (w == 1 && h == 1) break;
        const UINT nw = std::max(1u, w / 2), nh = std::max(1u, h / 2);
        std::vector<uint32_t> half(size_t(nw) * nh);
        for (UINT y = 0; y < nh; ++y)
            for (UINT x = 0; x < nw; ++x) {
                uint32_t sum[4] = {};
                for (int k = 0; k < 4; ++k) {
                    const uint32_t c = px[size_t(std::min(h - 1, y * 2 + (k >> 1))) * w + std::min(w - 1, x * 2 + (k & 1))];
                    sum[0] += c >> 24; sum[1] += (c >> 16) & 255; sum[2] += (c >> 8) & 255; sum[3] += c & 255;
                }
                half[size_t(y) * nw + x] = (sum[0] / 4) << 24 | (sum[1] / 4) << 16 | (sum[2] / 4) << 8 | (sum[3] / 4);
            }
        px.swap(half);
        w = nw; h = nh;
    }
    return g_tex[mat] = t;
}

void Log(const char* text) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "%s", text); }

D3DMATRIX Projection(float aspect, float fovY = vm::kFovY, float zn = vm::kNear, float zf = vm::kFar) {
    D3DMATRIX m{};
    const float f = 1.f / std::tan(fovY * 0.5f * math::kDeg);
    m._11 = f / aspect;
    m._22 = f;
    m._33 = zf / (zf - zn);
    m._34 = 1.f;
    m._43 = -zn * zf / (zf - zn);
    return m;
}
// v83: the game's own picture, as it was when it drew Santa in its main pass: its depth buffer (so that what lies in
// the world is hidden by walls and floors), how it compares depths, its fog. Taken each picture, let go after use.
struct Scene {
    IDirect3DSurface9* depth = nullptr;
    DWORD zfunc = D3DCMP_LESSEQUAL;
    float minZ = 0.f, maxZ = 1.f;
    DWORD fog[8] = {};   // enable, colour, table mode, vertex mode, start, end, density, range
    bool have = false;
} g_scene;
constexpr D3DRENDERSTATETYPE kFogStates[8] = { D3DRS_FOGENABLE, D3DRS_FOGCOLOR, D3DRS_FOGTABLEMODE, D3DRS_FOGVERTEXMODE, D3DRS_FOGSTART, D3DRS_FOGEND, D3DRS_FOGDENSITY, D3DRS_RANGEFOGENABLE };
int g_inWorld = -1;   // for the log: 1 the game's depth buffer is used, 0 not (and why was said)
void DropScene() {
    if (g_scene.depth) g_scene.depth->Release();
    g_scene = Scene{};
}
void TakeScene(IDirect3DDevice9* dev) {
    DropScene();
    if (FAILED(dev->GetDepthStencilSurface(&g_scene.depth))) g_scene.depth = nullptr;
    if (!g_scene.depth) return;
    dev->GetRenderState(D3DRS_ZFUNC, &g_scene.zfunc);
    D3DVIEWPORT9 vp{};
    if (SUCCEEDED(dev->GetViewport(&vp))) { g_scene.minZ = vp.MinZ; g_scene.maxZ = vp.MaxZ; }
    for (int i = 0; i < 8; ++i) dev->GetRenderState(kFogStates[i], &g_scene.fog[i]);
    g_scene.have = true;
}

// v83: the tone of the picture. The game's finished picture is made small in four steps (64, 16, 4, 2 across) and
// its mean is mixed, a little each picture, into one dot; the weapons and the things in the world are drawn half in
// their own colour and half in theirs times that dot, so they are dark and blue at night and warm at sunset. All of
// it on the graphics card: nothing is read back.
IDirect3DTexture9* g_small[4] = {};
IDirect3DTexture9* g_tone = nullptr;
bool g_toneTried = false, g_toneOk = false;
void DropTone() {
    if (g_toyVertex) { g_toyVertex->Release(); g_toyVertex = nullptr; }
    if (g_toy) { g_toy->Release(); g_toy = nullptr; }
    for (auto& t : g_small) if (t) { t->Release(); t = nullptr; }
    if (g_tone) { g_tone->Release(); g_tone = nullptr; }
    g_toneTried = g_toneOk = false;
}
bool MakeTone(IDirect3DDevice9* dev) {
    if (g_toneTried) return g_toneOk;
    g_toneTried = true;
    D3DCAPS9 caps{};
    if (FAILED(dev->GetDeviceCaps(&caps)) || !(caps.TextureOpCaps & D3DTEXOPCAPS_LERP) || !(caps.PrimitiveMiscCaps & D3DPMISCCAPS_TSSARGTEMP) || caps.MaxTextureBlendStages < 3 || caps.MaxSimultaneousTextures < 2) {
        Log("the picture's tone is not put on the weapons: this device can't mix it");
        return false;
    }
    static constexpr UINT kAcross[4] = { 64, 16, 4, 2 };
    for (int i = 0; i < 4; ++i)
        if (FAILED(dev->CreateTexture(kAcross[i], kAcross[i], 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &g_small[i], nullptr)) || !g_small[i]) { DropTone(); g_toneTried = true; return false; }
    if (FAILED(dev->CreateTexture(4, 4, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &g_tone, nullptr)) || !g_tone) { DropTone(); g_toneTried = true; return false; }
    IDirect3DSurface9* s = nullptr;
    if (SUCCEEDED(g_tone->GetSurfaceLevel(0, &s)) && s) { dev->ColorFill(s, nullptr, D3DCOLOR_XRGB(200, 204, 214)); s->Release(); }
#ifdef SCIT_TOY_LIGHT
    if (SUCCEEDED(dev->CreateVertexShader(reinterpret_cast<const DWORD*>(toyVertexBytecode), &g_toyVertex)) &&
        SUCCEEDED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(toyBytecode), &g_toy)))
        Log("Spatial toy lighting active");
#endif
    return g_toneOk = true;
}
// The game's picture into the dot. Outside a scene; changes the target, which the caller sets again.
void UpdateTone(IDirect3DDevice9* dev, IDirect3DSurface9* back) {
    if (!MakeTone(dev)) return;
    IDirect3DSurface9* from = back;
    from->AddRef();
    bool ok = true;
    for (int i = 0; i < 4 && ok; ++i) {
        IDirect3DSurface9* to = nullptr;
        ok = SUCCEEDED(g_small[i]->GetSurfaceLevel(0, &to)) && to && SUCCEEDED(dev->StretchRect(from, nullptr, to, nullptr, D3DTEXF_LINEAR));
        from->Release();
        from = to;
        if (!to) break;
    }
    if (from) from->Release();
    if (!ok) {
        if (g_toneOk) Log("the picture's tone can't be taken on this device: the weapons keep their own colours");
        g_toneOk = false;
        return;
    }
    IDirect3DSurface9* dot = nullptr;
    if (FAILED(g_tone->GetSurfaceLevel(0, &dot)) || !dot) return;
    dev->SetRenderTarget(0, dot);
    dev->SetDepthStencilSurface(nullptr);
    const D3DVIEWPORT9 vp{ 0, 0, 4, 4, 0.f, 1.f };
    dev->SetViewport(&vp);
    dev->SetVertexShader(nullptr);
    dev->SetPixelShader(nullptr);
    dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetTexture(0, g_toy ? g_small[1] : g_small[3]);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    dev->SetTextureStageState(0, D3DTSS_RESULTARG, D3DTA_CURRENT);
    dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
    struct Q { float x, y, z, w; DWORD c; float u, v; };
    static ULONGLONG previous = 0;
    const ULONGLONG now = GetTickCount64();
    const float dt = float(std::min<ULONGLONG>(now-previous, 200));
    previous = now;
    const DWORD little = (DWORD(255.f*(1.f-std::exp(-dt*.006f))) << 24) | 0xffffff;
    const float lo = g_toy ? .12f : .5f, hi = g_toy ? .88f : .5f;
    const Q q[4] = { {-.5f,-.5f,0,1,little,lo,g_toy?.32f:.5f}, {3.5f,-.5f,0,1,little,hi,g_toy?.32f:.5f},
                     {-.5f,3.5f,0,1,little,lo,g_toy?.91f:.5f}, {3.5f,3.5f,0,1,little,hi,g_toy?.91f:.5f} };
    if (SUCCEEDED(dev->BeginScene())) {
        dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(Q));
        dev->EndScene();
    }
    dev->SetTexture(0, nullptr);
    dot->Release();
}
vm::Drawn g_world;   // v62: what lies in the world
vm::Drawn g_world2;  // v79: and a second lot when the first is full (a lot holds 60000 corners: a big fight needed more)
// v102: the creatures' attacks (attack_fx.hpp): their models, in as many lots as they need, their soft pictures, and the sheet.
constexpr int kLots = 4;
vm::Drawn g_fight[kLots];
afx::Soft g_soft;
IDirect3DTexture9* g_sheet = nullptr;
void AttackSheet(IDirect3DDevice9* dev) {
    if (g_sheet) return;
    afx::Prepare();
    std::vector<uint32_t> levels[afx::kSheetLevels];
    if (!afx::Take(levels)) return;
    bool ok = SUCCEEDED(dev->CreateTexture(afx::kSheetW, afx::kSheetH, afx::kSheetLevels, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_sheet, nullptr)) && g_sheet;
    for (int l = 0; ok && l < afx::kSheetLevels; ++l) {
        D3DLOCKED_RECT r{};
        ok = SUCCEEDED(g_sheet->LockRect(UINT(l), &r, nullptr, 0));
        if (!ok) break;
        const size_t w = size_t(afx::kSheetW >> l);
        for (size_t y = 0; y < size_t(afx::kSheetH >> l); ++y) std::memcpy(static_cast<uint8_t*>(r.pBits) + y * size_t(r.Pitch), &levels[l][y * w], w * 4);
        g_sheet->UnlockRect(UINT(l));
    }
    if (!ok && g_sheet) { g_sheet->Release(); g_sheet = nullptr; }
    afx::Placed(ok);
    Log(ok ? "the attacks are drawn with the game's own effect pictures" : "the attacks' pictures can't be put on the graphics card: the plain ones are used");
}
void BuildAttacks(bool terms, float aspect, float tanHalf, bool platform) {
    for (vm::Drawn& d : g_fight) { d.v.clear(); d.ix.clear(); d.batches.clear(); }
    g_soft.Clear();
    static std::vector<afx::Shot> shots;
    if (platform) gameplay::hazards::Pictures(shots); else shooter::Attacks(shots);
    if (shots.empty()) return;
    afx::View view = shooter::OwnView();
    float m[3][4];
    if (terms && rendering::world_camera::ViewSpace(aspect, tanHalf, m)) std::memcpy(view.at.r, m, sizeof m);
    view.tanX = aspect * tanHalf; view.tanY = tanHalf;
    int lot = 0;
    for (const afx::Shot& s : shots) {
        if (g_fight[lot].v.size() > 40000) {
            if (lot + 1 == kLots) break;
            vm::Finish(g_fight[lot++]);   // (before the next begins: what is added is gathered in one place until then)
        }
        afx::Build(s, view, s.much >= 0.f ? s.much : platform ? 1.f : shooter::FxAmount(), g_fight[lot], g_soft);
    }
    vm::Finish(g_fight[lot]);
    g_soft.Finish();
}
D3DMATRIX Identity() {
    D3DMATRIX m{};
    m._11 = m._22 = m._33 = m._44 = 1.f;
    return m;
}

// A depth buffer of our own, as large as the picture: the game's may be gone, smaller, or in use for something else.
bool Depth(IDirect3DDevice9* dev, const D3DSURFACE_DESC& back) {
    if (g_depth && (g_depthW != back.Width || g_depthH != back.Height)) { g_depth->Release(); g_depth = nullptr; }
    if (g_depth) return true;
    for (D3DFORMAT f : { D3DFMT_D24S8, D3DFMT_D24X8, D3DFMT_D16 })
        if (SUCCEEDED(dev->CreateDepthStencilSurface(back.Width, back.Height, f, back.MultiSampleType, back.MultiSampleQuality, TRUE, &g_depth, nullptr)) && g_depth) {
            g_depthW = back.Width;
            g_depthH = back.Height;
            return true;
        }
    g_depth = nullptr;
    return false;
}

} // namespace

bool LoadArms() { LoadArmsOnce(); return g_armsState == 1; }
const std::vector<uint8_t>& SantaPicture(uint32_t& w, uint32_t& h) { w = g_santaW; h = g_santaH; return g_santa; }

void OnDeviceLost() {
    if (g_state) { g_state->Release(); g_state = nullptr; }
    if (g_depth) { g_depth->Release(); g_depth = nullptr; }
    DropScene();   // v83: the game's depth buffer, and the small pictures for the tone
    DropTone();
    // The pictures are managed ones: they come through a reset by themselves.
}

void OnDeviceGone() {
    OnDeviceLost();
    for (auto*& t : g_tex) if (t) { t->Release(); t = nullptr; }
    if (g_sheet) { g_sheet->Release(); g_sheet = nullptr; afx::Forget(); }
    if (g_toy) { g_toy->Release(); g_toy = nullptr; }
    if (g_toyVertex) { g_toyVertex->Release(); g_toyVertex = nullptr; }
}

bool HideDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount) {
    if (!rendering::partner_santa::IsSantaDraw(numVertices, primCount)) return false;
    const bool fps = shooter::Active();
    if (!fps && !gameplay::hazards::HasViews() && gameplay::snow::expires.load() <= GetTickCount64()) return false;
    // The main pass has his colour texture (2048 x 2048) at one of the stages; the shadow pass draws him without it.
    bool colour = false;
    for (DWORD s = 0; s < 4 && !colour; ++s) {
        IDirect3DBaseTexture9* t = nullptr;
        if (FAILED(dev->GetTexture(s, &t)) || !t) continue;
        IDirect3DTexture9* t2 = nullptr;
        if (SUCCEEDED(t->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t2))) && t2) {
            D3DSURFACE_DESC d{};
            t2->GetLevelDesc(0, &d);
            t2->Release();
            colour = d.Width == 2048 && d.Height == 2048;
        }
        t->Release();
    }
    if (colour) TakeScene(dev);   // v83: this is the game's main pass
    if (!fps) return false; // Enhanced keeps Santa visible.
    // v86: his eyes (202 corners) have a small picture of their own, not the suit's: their main pass is told from
    // the shadow pass by its corners, which carry texture coordinates there (the shadow pass has only positions).
    if (!colour && numVertices == 202) {
        IDirect3DVertexDeclaration9* decl = nullptr;
        if (SUCCEEDED(dev->GetVertexDeclaration(&decl)) && decl) {
            D3DVERTEXELEMENT9 e[MAXD3DDECLLENGTH + 1]{};
            UINT n = MAXD3DDECLLENGTH + 1;
            if (SUCCEEDED(decl->GetDeclaration(e, &n)))
                for (UINT i = 0; i < n && e[i].Stream != 0xFF; ++i) colour = colour || e[i].Usage == D3DDECLUSAGE_TEXCOORD;
            decl->Release();
        }
    }
    ++(colour ? g_hidden : g_kept);
    if (!g_loggedHide && g_hidden + g_kept >= 600) {
        g_loggedHide = true;
        char b[160];
        std::snprintf(b, sizeof b, "Santa's own model: %d draws left out, %d kept (his shadow) in the first pictures", g_hidden, g_kept);
        Log(b);
    }
    return colour;
}

// The part of the picture the panel shows, in the picture's own measure (-1 .. 1): the lower right, where the weapon
// is held; the lower left for the left hand; the lower middle for a weapon held in the middle.
struct Crop { float x0, x1, y0, y1; };
Crop PanelCrop() {
    const vm::Look l = shooter::WeaponLook();
    if (l.centre) return { -0.62f, 0.62f, -1.f, 0.29f };
    return l.left ? Crop{ -1.f, 0.24f, -1.f, 0.29f } : Crop{ -0.24f, 1.f, -1.f, 0.29f };   // v97: as far as the muzzle (it was cut off at the middle)
}
bool PanelRect(float W, float H, Panel& p) {
    if (menu::WeaponBox(W, H, p.x, p.y, p.w, p.h)) {   // inside a page: as large as its place allows, with the picture's own proportions
        const Crop c = PanelCrop();
        const float ratio = ((c.x1 - c.x0) * W) / ((c.y1 - c.y0) * H), w = std::min(p.w, p.h * ratio), h = w / ratio;
        p = { std::floor(p.x + (p.w - w) * 0.5f), std::floor(p.y + (p.h - h) * 0.5f), std::floor(w), std::floor(h) };
        return true;
    }
    if (menu::FrontScreen()) return false;   // behind such a page it is in his hands, as in play
    if (H < 1.f || (!menu::WeaponPanel() && (menu::BlizzardPage() <= 0 || !shooter::Active()))) return false;
    const Crop c = PanelCrop();
    const float edge = W * 0.5f + 0.472f * H, margin = 0.022f * H;
    p.w = std::floor(std::clamp(W - edge - 2.f * margin, 0.30f * H, 0.52f * H));   // a narrow screen: it reaches over the window's edge
    p.h = std::floor(p.w * ((c.y1 - c.y0) * H) / ((c.x1 - c.x0) * W));
    p.x = std::floor(W - margin - p.w);
    p.y = std::floor(H * 0.60f - p.h * 0.5f);
    return true;
}

void Draw(IDirect3DDevice9* dev) {
    struct LetGo { ~LetGo() { DropScene(); } } letGo;   // v83: the game's depth buffer is ours for this picture only
    gameplay::hazards::rendered = false;
    const bool preview = menu::WeaponPanel();
    if (!dev || g_failed) return;
    const bool platform = !(preview || shooter::Active() || shooter::Preview());
    const auto now = GetTickCount64();
    if (platform && game::InLevel() && gameplay::hazards::Wanted()) AttackSheet(dev);   // read ahead, before the first of them attacks
    if (platform && ((!gameplay::hazards::HasViews() && gameplay::snow::expires.load() <= now) || !game::InLevel() || game::Paused())) return;
    const Hud hud = shooter::GetHud();
    if (!platform && !preview && !hud.show) return;
    const auto& cfg = preview ? core::PluginMain::Instance().UserConfig() : core::PluginMain::Instance().GetConfig();
    float depthA = 0.f, depthB = 0.f;
    const bool terms = rendering::world_camera::DepthTerms(depthA, depthB);
    if (platform && !terms) return;
    vm::Anim anim = (platform || preview) ? vm::Anim{} : shooter::WeaponAnim();
    if(preview){
        static int previous=-1;
        static ULONGLONG start=0;
        const auto gun=shooter::CurrentGun();
        const int action=menu::PreviewMotion(), key=int(gun)*10+action;
        if(previous!=key){start=now;previous=key;}
        anim.time=float(now-start)*.001f;
        const auto loop=[&](float seconds){
            return std::min(1.f,std::fmod(anim.time,seconds+.65f)/std::max(.01f,seconds));
        };
        switch(action){
        case 1:
            anim.raise=loop(vm::DrawTime(gun));
            if(gun==math::Gun::Sack && cfg.blizzard_flourish!=2){
                anim.trick=cfg.blizzard_flourish==1?2:1;
                anim.flourish=loop(vm::FlourishTime(anim.trick));
                anim.raise=std::min(1.f,anim.flourish*3.f);
            }
            break;
        case 2:{
            const auto& def=math::Def(gun);
            const float t=std::fmod(anim.time,def.interval*(def.automatic?4:1)+.85f);
            anim.shots=1+std::min(def.automatic?3:0,int(t/def.interval));
            anim.shot=t-float(anim.shots-1)*def.interval;
            break;
        }
        case 3:
            if(gun==math::Gun::Sack){anim.shot=std::fmod(anim.time,1.45f);anim.stab=true;}
            else anim.reload=loop(math::FeelOf(gun).reload);
            break;
        case 4:anim.inspect=loop(vm::InspectTime(gun));break;
        case 5:anim.parry=loop(.34f);break;
        case 6:anim.bobAmount=1;anim.bob=anim.time*11;break;
        }
    }
    // No first-frame sweep. Only the equipped model and visible materials are needed now.
    const auto prepStart=GetTickCount64();
    if (!platform) { LoadArmsOnce(); (void)shooter::WeaponLook(); }
    if (!platform && !g_prepared) {
        g_prepared=true;
        const auto armsDone=GetTickCount64();
        (void)vm::Weapon(shooter::CurrentGun());
        const auto gunDone=GetTickCount64();
        sfx::Prepare();
        char msg[180];
        std::snprintf(msg,sizeof msg,"First view: arms %llu ms, equipped weapon %llu ms, sound %llu ms, baked %d",
            armsDone-prepStart,gunDone-armsDone,GetTickCount64()-gunDone,int(baked::resource(521).left!=0));
        Log(msg);
    }
    // v62: first what lies in the world (the level's weapon, boxes of ammo), through the world's own lens; then the
    // weapon in his hand over it, through its own.
    if (!platform && !preview) AttackSheet(dev);
    static shooter::Item items[160];   // v72: with what flies and lies in a fight
    int count = (platform || preview || hud.menu) ? 0 : shooter::Items(items, 160);
    float verticalFov = hud.fov;
    bool complete = true;
    if (platform) {
        float yaw = 0.f, pitch = 0.f;
        if (!rendering::world_camera::Angles(yaw,pitch,verticalFov)) return;
        shooter::ZoneView zones[24];
        const bool pictured = afx::Ready() && gameplay::hazards::HasViews();
        const int n = pictured ? 0 : gameplay::hazards::Views(zones,24);
        for (int i=0; i<n; ++i) {
            gameplay::hazards::Models(zones[i], [&](math::V3 p,int mesh,float size,float age,float spin) {
                if (count >= 160) { complete = false; return; }
                items[count++] = {{}, math::Gun::Count, math::Ammo::None, age, yaw, pitch, p, mesh,size,spin};
            });
        }
        if (gameplay::snow::expires.load() > now) {
            gameplay::snow::Snapshot().Visit(now, [&](game::Vec3 p, int mesh, float size, float age, float spin) {
                if (count >= 160) return;
                items[count++] = {{}, math::Gun::Count, math::Ammo::None, age, yaw, pitch,
                                  {p.x,p.y,p.z}, mesh, size, spin};
            });
        }
        if (!count && !pictured) return;
    }   // v66: nothing of the world over a menu
    g_world.v.clear();
    g_world2.v.clear(); g_world2.ix.clear(); g_world2.batches.clear();
    bool second = false;
    const float worldFov = std::clamp(verticalFov, 5.f, 120.f), tanHalf = std::tan(worldFov * 0.5f * math::kDeg);
    D3DVIEWPORT9 seenVp{};
    dev->GetViewport(&seenVp);
    const float pw = float(seenVp.Width ? seenVp.Width : 1), ph = float(seenVp.Height ? seenVp.Height : 1);
    for (int i = 0; i < count; ++i) {
        shooter::Item it = items[i];
        if (terms) {   // v83: as far ahead as the game's own camera has it, so its depth is the game's
            float ahead = 0.f;
            if (!rendering::world_camera::Ahead({ it.world.x, it.world.y, it.world.z }, ahead) || ahead < 0.15f) continue;
            it.at.z = ahead;
        }
        if (!second && g_world.v.size() > 40000) { vm::Finish(g_world); second = true; }   // v79: the rest goes into the second lot
        vm::Drawn& world = second ? g_world2 : g_world;
        const bool gun = it.gun != math::Gun::Count;
        const float bob = 0.10f * std::sin(it.age * 2.2f);
        const bool launcher=it.launcher.gun!=math::Gun::Count;
        float size = (it.fx || launcher) ? it.size : gun ? 2.4f : 3.0f;
        // v63: where the game's own camera puts this place on the picture, and how large a metre is there: the item is
        // drawn exactly there, whatever the game's lens is. (Without the camera: by the mode's own count of the view.)
        float sx = 0.f, sy = 0.f, tx = 0.f, ty = 0.f;
        if (rendering::world_camera::Project({ it.world.x, it.world.y, it.world.z }, pw, ph, sx, sy) &&
            rendering::world_camera::Project({ it.world.x, it.world.y + 1.f, it.world.z }, pw, ph, tx, ty)) {
            it.at.x = (sx - pw * 0.5f) / (ph * 0.5f) * it.at.z * tanHalf;
            it.at.y = -(sy - ph * 0.5f) / (ph * 0.5f) * it.at.z * tanHalf;
            const float mine = ph * 0.5f / (it.at.z * tanHalf), theirs = std::hypot(tx - sx, ty - sy);
            if (!platform && theirs > 0.5f) size *= std::clamp(theirs / mine, 0.3f, 3.f);
        } else if (platform) continue;
        const vm::M34 upright = vm::Mul(vm::RotX(-it.pitch), vm::RotY(-it.yaw));          // the world's "up" in the picture
        if(launcher) {
            const auto frame=vm::Mul(vm::Move(it.at.x,it.at.y,it.at.z),vm::Mul(upright,vm::Scale(size,size,size)));
            const float amount=cfg.blizzard_effects<=0?1.f:cfg.blizzard_effects==1?.55f:.25f;
            vm::BuildLauncherFx(it.launcher,frame,it.age,amount,world);
            continue;
        }
        const vm::M34 at = vm::Mul(vm::Move(it.at.x, it.at.y, it.at.z), vm::Mul(upright, vm::Mul(vm::Move(0.f, bob, 0.f), vm::Mul(vm::RotY(it.age * 70.f), vm::Scale(size, size, size)))));
        if (it.fx) {   // v72: a thing of a fight: where it is, as large as it is, no bobbing and no light of its own
            vm::BuildFx(it.fx, vm::Mul(vm::Move(it.at.x, it.at.y, it.at.z), vm::Mul((it.fx==13 || it.fx==14) ? vm::M34{} : upright, vm::Scale(size, size, size))), it.age, world, it.turn, it.ground);
            continue;
        }
        if (it.held) {   // v125: the friend's weapon
            const float s = size / 2.4f;
            vm::BuildLoose(it.gun, vm::Mul(vm::Move(it.at.x, it.at.y, it.at.z), vm::Mul(upright, vm::Mul(vm::RotY(it.face), vm::Scale(s, s, s)))), world, true);
            continue;
        }
        const float pulse = 0.75f + 0.25f * std::sin(it.age * 3.f);
        const int g8 = int((gun ? 110.f : 70.f) * pulse);
        const float centre[3] = { it.at.x, it.at.y + bob * 0.5f, it.at.z + 0.3f };
        const uint32_t warm = 0xFF000000u | uint32_t(g8) << 16 | uint32_t(g8 * 4 / 5) << 8 | uint32_t(g8 / 3);
        vm::BuildGlow(centre, gun ? 1.3f : 0.45f, warm, world);
        if (gun) {   // a beam of light over it, seen from far
            const float up[3] = { upright.r[0][1], upright.r[1][1], upright.r[2][1] };
            const float foot[3] = { it.at.x - up[0] * 0.6f, it.at.y - up[1] * 0.6f, it.at.z - up[2] * 0.6f };
            vm::BuildBeam(foot, up, 16.f, 0.9f + 0.012f * it.at.z, warm, world);
            vm::BuildLoose(it.gun, at, world);
        } else vm::BuildBox(it.kind, at, world);
    }
    vm::Finish(second ? g_world2 : g_world);
    if (platform ? afx::Ready() && gameplay::hazards::HasViews() : !preview && !hud.menu && afx::Ready()) BuildAttacks(terms, pw / ph, tanHalf, platform);
    else { for (vm::Drawn& d : g_fight) d.ix.clear(); g_soft.Clear(); }
    const bool fight = !g_fight[0].ix.empty() || !g_soft.ix.empty();
    const bool weapon = preview ? cfg.blizzard_weapon != 2 : !platform && shooter::WeaponShown() && anim.raise > 0.001f;
    if (weapon) vm::Build(shooter::CurrentGun(), anim, shooter::WeaponLook(), g_drawn);
    else { g_drawn.v.clear(); g_drawn.ix.clear(); g_drawn.batches.clear(); }
    if (g_drawn.ix.empty() && g_world.ix.empty() && !fight) return;

    IDirect3DSurface9* back = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back) return;
    D3DSURFACE_DESC desc{};
    back->GetDesc(&desc);
    if (!g_state && FAILED(dev->CreateStateBlock(D3DSBT_ALL, &g_state))) g_state = nullptr;
    if (!g_state || !Depth(dev, desc)) {
        g_failed = true;
        shooter::WorldFailed();
        Log("the weapon can't be drawn on this device (no state block or depth buffer)");
        back->Release();
        return;
    }
    g_state->Capture();
    IDirect3DSurface9 *prevRt = nullptr, *prevDs = nullptr;
    dev->GetRenderTarget(0, &prevRt);
    dev->GetDepthStencilSurface(&prevDs);
    UpdateTone(dev, back);   // v83: before anything of ours is in the picture
    // v83: can the game's depth buffer be used for what lies in the world?
    bool inWorld = false;
    const char* whyNot = "";
    if (!platform && !cfg.blizzard_in_world) whyNot = "switched off";
    else if (g_world.ix.empty() && !fight) whyNot = nullptr;   // nothing to draw: nothing to say
    else if (!g_scene.have) whyNot = "the game's main pass was not seen";
    else if (!terms) whyNot = "the game's camera is not known";
    else {
        D3DSURFACE_DESC dd{};
        g_scene.depth->GetDesc(&dd);
        if (dd.Width != desc.Width || dd.Height != desc.Height) whyNot = "the game's depth buffer has another size than the picture";
        else if (dd.MultiSampleType != desc.MultiSampleType || dd.MultiSampleQuality != desc.MultiSampleQuality) whyNot = "the game's depth buffer is smoothed in another way than the picture";
        else inWorld = true;
    }
    dev->SetRenderTarget(0, back);
    dev->SetDepthStencilSurface(g_depth);
    dev->SetTexture(0, nullptr);
    D3DVIEWPORT9 vp{ 0, 0, desc.Width, desc.Height, 0.f, 1.f };
    Panel panel{};
    const bool inPanel = PanelRect(float(desc.Width), float(desc.Height), panel);   // v67: beside the settings window, not over it
    dev->SetViewport(&vp);
    dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.f, 0);
    if (inPanel) {
        // Cool backdrop keeps pale cuffs and dark outlines legible.
        const LONG px = LONG(panel.x), py = LONG(panel.y), pw = LONG(panel.w), ph = LONG(panel.h), sky = ph * 46 / 100;
        const D3DRECT top{ px, py, px + pw, py + sky }, low{ px, py + sky, px + pw, py + ph };
        if (!menu::WeaponInPage()) {   // (a page has drawn what is behind it)
            dev->Clear(1, &top, D3DCLEAR_TARGET, D3DCOLOR_XRGB(31, 49, 87), 1.f, 0);
            dev->Clear(1, &low, D3DCLEAR_TARGET, D3DCOLOR_XRGB(57, 86, 128), 1.f, 0);
        }
        vp = D3DVIEWPORT9{ DWORD(px), DWORD(py), DWORD(pw), DWORD(ph), 0.f, 1.f };
        dev->SetViewport(&vp);
    }

    dev->SetVertexShader(nullptr);
    dev->SetPixelShader(nullptr);
    dev->SetFVF(kFvf);
    const D3DMATRIX id = Identity();
    D3DMATRIX proj = Projection(float(desc.Width) / float(desc.Height ? desc.Height : 1), platform ? worldFov : shooter::WeaponLook().fovY);   // the weapon's own lens (v65: the player's)
    if (inPanel) {   // the same picture, of which the panel shows one part
        const Crop c = PanelCrop();
        proj._11 *= 2.f / (c.x1 - c.x0); proj._31 = -(c.x0 + c.x1) / (c.x1 - c.x0);
        proj._22 *= 2.f / (c.y1 - c.y0); proj._32 = -(c.y0 + c.y1) / (c.y1 - c.y0);
    }
    dev->SetTransform(D3DTS_WORLD, &id);
    dev->SetTransform(D3DTS_VIEW, &id);
    dev->SetTransform(D3DTS_PROJECTION, &proj);
    dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    dev->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_CLIPPING, TRUE);
    dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
    dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);
    dev->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
    dev->SetRenderState(D3DRS_DEPTHBIAS, 0);
    dev->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, 0);
    // One light from above and a little behind the eye, and enough light from everywhere that no side goes black.
    dev->SetRenderState(D3DRS_LIGHTING, TRUE);
    dev->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);
    dev->SetRenderState(D3DRS_SPECULARENABLE, TRUE);
    dev->SetRenderState(D3DRS_LOCALVIEWER, TRUE);
    dev->SetRenderState(D3DRS_COLORVERTEX, TRUE);
    dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
    dev->SetRenderState(D3DRS_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    const float bright = float(std::clamp(cfg.blizzard_gun_light, 50, 120)) / 100.f;   // v83
    const auto lightOf = [bright](float v) { return int(std::clamp(v * bright, 0.f, 255.f)); };
    dev->SetRenderState(D3DRS_AMBIENT, D3DCOLOR_XRGB(lightOf(74.f), lightOf(78.f), lightOf(88.f)));    // the snow's light from everywhere, a little cold
    D3DLIGHT9 light{};
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Diffuse = { 0.82f * bright, 0.78f * bright, 0.70f * bright, 1.f };   // the sun: warm
    light.Specular = { 1.f, 0.97f, 0.9f, 1.f };
    light.Direction = { 0.33f, -0.72f, 0.61f };                           // the way the light travels
    dev->SetLight(0, &light);
    dev->LightEnable(0, TRUE);
    D3DLIGHT9 rim{};                                                      // a cold edge of light from behind and the left
    rim.Type = D3DLIGHT_DIRECTIONAL;
    rim.Diffuse = { 0.16f * bright, 0.20f * bright, 0.28f * bright, 1.f };
    rim.Specular = { 0.25f, 0.3f, 0.4f, 1.f };
    rim.Direction = { 0.75f, 0.25f, -0.6f };
    dev->SetLight(1, &rim);
    dev->LightEnable(1, TRUE);
    for (DWORD i = 2; i < 8; ++i) dev->LightEnable(i, FALSE);
    for (DWORD st = 1; st < 8; ++st) dev->SetTexture(st, nullptr);
    // The surface's picture times the lit colour, times two (paint.hpp), and the highlight on top.
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    dev->SetRenderState(D3DRS_WRAP0, 0);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
    dev->SetSamplerState(0, D3DSAMP_MAXANISOTROPY, 8);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
    dev->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, 0);
    dev->SetSamplerState(0, D3DSAMP_MAXMIPLEVEL, 0);

    // The shader samples the filtered room map. Older devices retain the fixed-function tint.
    const bool toned = g_toneOk && g_tone;
    if (toned) {
        dev->SetTexture(1, g_tone);
        dev->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        dev->SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(1, D3DSAMP_SRGBTEXTURE, FALSE);
        dev->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 0);
        dev->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
        dev->SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
        dev->SetTextureStageState(2, D3DTSS_COLORARG0, D3DTA_TFACTOR);
        dev->SetTextureStageState(2, D3DTSS_COLORARG1, D3DTA_TEMP);
        dev->SetTextureStageState(2, D3DTSS_COLORARG2, D3DTA_CURRENT);
        dev->SetTextureStageState(2, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
        dev->SetTextureStageState(2, D3DTSS_RESULTARG, D3DTA_CURRENT);
        dev->SetTextureStageState(3, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetTextureStageState(3, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        dev->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFF8C8C8C);   // a little more than half
    }
    const auto tone = [&](bool on) {
        if (!toned) return;
        dev->SetTextureStageState(1, D3DTSS_COLOROP, on ? D3DTOP_MODULATE : D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, on ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_RESULTARG, on ? D3DTA_TEMP : D3DTA_CURRENT);
        dev->SetTextureStageState(2, D3DTSS_COLOROP, on ? D3DTOP_LERP : D3DTOP_DISABLE);
        dev->SetTextureStageState(2, D3DTSS_ALPHAOP, on ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE);
    };
    const bool scene = SUCCEEDED(dev->BeginScene());
    UINT nv = 0, lit = 0, glow = 0;
    HRESULT hr = D3D_OK;
    const auto pass = [&](const vm::Drawn& drawn, const D3DMATRIX& projection) {
        if (toned && g_toy) dev->SetVertexShaderConstantF(0,&projection._11,4);
        const bool flash=&drawn==&g_drawn && shooter::WeaponLook().flash>0 && vm::FlashOn(shooter::CurrentGun(),anim);
        nv = UINT(drawn.v.size());
        for (const vm::Drawn::Batch& b : drawn.batches) {
            dev->SetPixelShader(nullptr);
            dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2);
            if (!b.glow && b.mat>=paint::kFrostMark) {
                auto* map=Texture(dev,b.mat);
                if (!map) continue;
                tone(false);
                dev->SetRenderState(D3DRS_LIGHTING,FALSE);
                dev->SetRenderState(D3DRS_SPECULARENABLE,FALSE);
                dev->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
                dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
                dev->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);
                dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
                dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
                dev->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
                dev->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
                dev->SetTexture(0,map);
                dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);
                dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
                dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE);
            } else if (b.glow) {   // the flash: its own colour, added to the picture
                dev->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);
                dev->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_WRAP);
                dev->SetRenderState(D3DRS_LIGHTING, FALSE);
                dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
                dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
                dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
                dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
                dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
                dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
                dev->SetTexture(0, nullptr);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
                tone(false);
                glow += UINT(b.count / 3);
            } else {
                dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
                dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
                dev->SetRenderState(D3DRS_LIGHTING, TRUE);
                dev->SetRenderState(D3DRS_SPECULARENABLE, TRUE);
                dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
                dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
                const paint::Gloss g = paint::GlossOf(b.mat);
                D3DMATERIAL9 mat{};
                mat.Diffuse = mat.Ambient = { 1.f, 1.f, 1.f, 1.f };
                mat.Specular = { g.strength, g.strength, g.strength, 1.f };
                mat.Power = g.power;
                dev->SetMaterial(&mat);
                IDirect3DTexture9* t = Texture(dev, b.mat);
                dev->SetTexture(0, t);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, t ? D3DTOP_MODULATE2X : D3DTOP_SELECTARG2);
                if (t && art::Is(b.mat)) {   // v100: snow hanging in drops: seen through beside them
                    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                    dev->SetRenderState(D3DRS_ALPHAREF, 100);
                    dev->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
                    dev->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
                }
                tone(true);
                if (b.powder) {
                    dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
                    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
                    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_BLENDFACTOR);
                    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVBLENDFACTOR);
                    dev->SetRenderState(D3DRS_BLENDFACTOR, 0x68686868);
                    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
                } else if (toned && g_toy && (&drawn == &g_drawn || !g_scene.fog[0])) {
                    const float constants[4] = {1.f/float(desc.Width),1.f/float(desc.Height),t ? 1.f : 0.f,
                        b.mat == paint::kIce ? .54f : b.mat == paint::kMetal ? .72f : .42f};
                    const bool model=&drawn==&g_drawn;
                    const float finish[4]={model && b.mat==paint::kMetal?1.f:0.f,
                        model && b.mat==paint::kLacquer?1.f:0.f,
                        model && b.mat==paint::kIce?1.f:0.f,art::Is(b.mat)?1.f:0.f};
                    dev->SetPixelShaderConstantF(1,finish,1);
                    dev->SetPixelShaderConstantF(0,constants,1);
                    const float material[4]={bright,g.strength,std::max(1.f,g.power),
                        flash ? (shooter::CurrentGun()==math::Gun::Icicle ? -1.f : 1.f) : 0.f};
                    dev->SetPixelShaderConstantF(2,material,1);
                    dev->SetVertexShader(g_toyVertex);
                    dev->SetPixelShader(g_toy);
                }
                lit += UINT(b.count / 3);
            }
            const HRESULT r = dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, nv, UINT(b.count / 3), drawn.ix.data() + b.first, D3DFMT_INDEX16, drawn.v.data(), sizeof(vm::Vtx));
            if (FAILED(r)) hr = r;
            dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            dev->SetVertexShader(nullptr);
            dev->SetPixelShader(nullptr);
        }
    };
    const float aspect = float(desc.Width) / float(desc.Height ? desc.Height : 1);
    if (!g_world.ix.empty() || fight) {
        D3DMATRIX far_ = Projection(aspect, std::clamp(verticalFov, 5.f, 120.f), 0.2f, 120.f);
        // v83: in the game's own depth buffer, with the game's own depths, so that walls, floors and creatures hide
        // what is behind them; the game's fog over it; a hair nearer than the ground, for the marks that lie on it.
        if (inWorld && FAILED(dev->SetDepthStencilSurface(g_scene.depth))) {
            inWorld = false;
            whyNot = "the game's depth buffer can't be put under the picture";
            dev->SetDepthStencilSurface(g_depth);
        }
        if (inWorld) {
            far_._33 = depthA;
            far_._43 = depthB;
            D3DVIEWPORT9 wv = vp;
            wv.MinZ = g_scene.minZ; wv.MaxZ = g_scene.maxZ;
            dev->SetViewport(&wv);
            dev->SetRenderState(D3DRS_ZFUNC, g_scene.zfunc);
            const bool nearIsLess = g_scene.zfunc == D3DCMP_LESS || g_scene.zfunc == D3DCMP_LESSEQUAL;
            const float bias = nearIsLess ? -0.00003f : 0.00003f;
            DWORD biasBits = 0;
            std::memcpy(&biasBits, &bias, sizeof biasBits);
            dev->SetRenderState(D3DRS_DEPTHBIAS, biasBits);
            if (g_scene.fog[0]) for (int i = 0; i < 8; ++i) dev->SetRenderState(kFogStates[i], g_scene.fog[i]);
        }
        dev->SetTransform(D3DTS_PROJECTION, &far_);
        if (!g_world.ix.empty()) pass(g_world,far_);
        if (!g_world2.ix.empty()) pass(g_world2,far_);
        for (const vm::Drawn& d : g_fight) if (!d.ix.empty()) pass(d,far_);
        if (!g_soft.ix.empty() && g_sheet) {   // v102: all the soft ones at once: they don't hide each other, only what is solid hides them
            tone(false);
            dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            dev->SetRenderState(D3DRS_LIGHTING, FALSE);
            dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
            dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
            dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
            dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
            dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
            dev->SetTexture(0, g_sheet);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            const HRESULT r = dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, UINT(g_soft.v.size()), UINT(g_soft.ix.size() / 3), g_soft.ix.data(), D3DFMT_INDEX16, g_soft.v.data(), sizeof(afx::SoftVtx));
            if (FAILED(r)) hr = r;
            dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
            dev->SetFVF(kFvf);
        }
        if (inWorld) {
            dev->SetDepthStencilSurface(g_depth);
            dev->SetViewport(&vp);
            dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
            dev->SetRenderState(D3DRS_DEPTHBIAS, 0);
            dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
        }
        static int said = 0;
        if (whyNot && g_inWorld != (inWorld ? 1 : 0) && said < 8) {
            ++said;
            g_inWorld = inWorld ? 1 : 0;
            char b[240];
            if (inWorld) std::snprintf(b, sizeof b, "the world's things are drawn inside the game's picture: its depth buffer %ux%u, compare %lu, depth %.4f %+.4f / ahead, fog %s",
                                       desc.Width, desc.Height, static_cast<unsigned long>(g_scene.zfunc), double(depthA), double(depthB), g_scene.fog[0] ? "as the game's" : "none in the game");
            else std::snprintf(b, sizeof b, "the world's things are drawn over the game's picture, not inside it: %s", whyNot);
            Log(b);
        }
        dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.f, 0);
        dev->SetTransform(D3DTS_PROJECTION, &proj);
    }
    if (!g_drawn.ix.empty()) {
        // v62: the flash lights the weapon and his hands for the moment it lasts: warm, or cold for the icicle rifle.
        if (shooter::WeaponLook().flash > 0 && vm::FlashOn(shooter::CurrentGun(), anim))
            dev->SetRenderState(D3DRS_AMBIENT, shooter::CurrentGun() == math::Gun::Icicle ? D3DCOLOR_XRGB(lightOf(89), lightOf(109), lightOf(133)) : D3DCOLOR_XRGB(lightOf(120), lightOf(102), lightOf(91)));
        pass(g_drawn,proj);
    }
    if (scene) dev->EndScene();
    gameplay::hazards::rendered = platform && complete && SUCCEEDED(hr);
    if (!platform && !g_logged) {
        g_logged = true;
        char b[200];
        std::snprintf(b, sizeof b, "weapon drawn: %u corners, %u triangles, picture %ux%u, result %08lx%s", nv, lit + glow, desc.Width, desc.Height,
                      static_cast<unsigned long>(hr), scene ? "" : " (inside the game's scene)");
        Log(b);
    }

    dev->SetRenderTarget(0, prevRt);
    dev->SetDepthStencilSurface(prevDs);
    g_state->Apply();
    if (prevRt) prevRt->Release();
    if (prevDs) prevDs->Release();
    back->Release();
}

bool MuzzleOnScreen(float W, float H, float& x, float& y) {
    if (!(shooter::Active() || shooter::Preview()) || H <= 0.f) return false;
    float p[3];
    vm::Muzzle(shooter::CurrentGun(), shooter::WeaponAnim(), shooter::WeaponLook(), p);
    if (p[2] < vm::kNear) return false;
    const float f = 1.f / std::tan(shooter::WeaponLook().fovY * 0.5f * math::kDeg);
    x = (0.5f + 0.5f * p[0] * f / p[2] * H / W) * W;
    y = (0.5f - 0.5f * p[1] * f / p[2]) * H;
    return true;
}

} // namespace scit::shooter::view
