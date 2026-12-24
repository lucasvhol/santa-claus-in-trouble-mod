// See foot_fit.hpp.
#include "rendering/foot_fit.hpp"

#include "anim/anim_data.hpp"
#include "anim/foot_fit_math.hpp"
#include "anim/hold_math.hpp"
#include "anim/life.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/scene_ray.hpp"
#include "anim/anim_player.hpp"
#include "gameplay/first_person.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/moves.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "rendering/partner_santa.hpp"

#include <windows.h>

#include <cmath>
#include <string>
#include <vector>

namespace scit::rendering::foot_fit {
namespace {

namespace ff = anim::footfit;
namespace sk = anim::skin;
using diagnostics::LogLevel;
constexpr float kScale = 1.5f;             // character.txt VisualScaling
constexpr float kRad = 0.01745329f;

template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(LogLevel::Info, "feet", f, a...); }

namespace li = anim::life;
namespace he = gameplay::heroes;

ff::Bind g_bind;
int g_bindState = 0;                       // 0 not read, 1 ready, -1 unreadable
bool g_logged = false, g_loggedOdd = false, g_loggedTip = false;   // once for each hero
int g_bindFor = -1;                        // the hero it is (the Definitive edition's Rosso has a skeleton of his own)
const ff::Skeleton* g_bones = &ff::kSantaBones;
struct Part { UINT vertices = 0, triangles = 0; };
std::vector<Part> g_parts;                 // his draws
li::Body g_body;                           // what hangs on a Deluxe hero, his eyes
li::State g_life;
scit::anim::hold::Arms g_arms;              // v125
std::string g_beard;                       // Santa's weights and bones (8 bytes a point) with the beard on its own
std::string g_beardWas;                    // the first of the game's, to be sure they are these
IDirect3DVertexBuffer9* g_beardBuffer = nullptr;
std::vector<uint8_t> g_eye;                // the small picture of his eyes
uint32_t g_eyeW = 0, g_eyeH = 0;
IDirect3DTexture9* g_eyeTex = nullptr;

void ReadLife(const std::string& crf, const std::vector<std::array<float, 16>>& inverse) {
    g_body = {};
    g_life = {};
    g_beard.clear();
    std::vector<santa_anim::Bone> bones;
    std::string err;
    if (!santa_anim::ReadSkeleton(crf, bones, err)) return;
    std::vector<std::string> names;
    std::vector<int> parents;
    for (const auto& b : bones) { names.push_back(b.name); parents.push_back(b.parent); }
    g_arms = scit::anim::hold::Know(names, parents);
    g_body = li::Know(names, parents, inverse);
    if (!g_body || g_body.rabbit) return;
    std::vector<sk::SkinPart> parts;
    if (!sk::ParseSkinnedCrf(crf, parts, err) || parts.size() != 2) return;
    const sk::SkinPart& p = parts[1];
    g_beard = crf.substr(p.skinAt, size_t(p.vertices) * 8);
    if (g_beard.size() != size_t(p.vertices) * 8) { g_beard.clear(); return; }
    g_beardWas = g_beard.substr(0, 512);
    for (size_t i = 0; i < p.vertices; ++i) {
        auto* v = reinterpret_cast<uint8_t*>(&g_beard[i * 8]);
        for (size_t k = 0; k < 4; ++k) if (v[4 + k] == g_body.head && v[k] > 230) {
            const auto share = uint8_t(std::lround(li::BeardShare({ p.pos[i][0], p.pos[i][1], p.pos[i][2] }) * float(v[k])));
            const size_t o = (k + 1) % 4;
            if (v[o]) break;
            v[k] = uint8_t(v[k] - share);
            v[o] = share;
            v[4 + o] = uint8_t(li::kSantaBeard);
            break;
        }
    }
    if (g_eye.empty()) {
        std::string dds;
        if (!he::ReadAsset("textures/eyes_01_c.dds", dds) || !overlay::skin::DecodeDds(dds, g_eye, g_eyeW, g_eyeH)) g_eye.clear();
    }
}
bool Ready() {
    const int who = core::kDefinitive ? he::Playing() : he::kSanta;
    if (g_bindState && who == g_bindFor) return g_bindState > 0;
    g_bindState = -1;
    g_bindFor = who;
    g_logged = g_loggedOdd = false;
    g_parts.clear();
    g_body = {};
    if (who != he::kSanta && who != he::kRossoPlus) return false;   // the old games' models stay as they are
    g_bones = who == he::kRossoPlus ? &ff::kRabbitBones : &ff::kSantaBones;
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    std::string crf, why;
    std::vector<std::array<float, 16>> inverse;
    const bool read = core::kDefinitive ? he::ReadAsset(std::string("assets/") + he::At(who).model + ".crf", crf) : menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", crf);
    if (!read || !sk::ReadBindMatrices(crf, inverse, why) || inverse.size() < 48) {
        Log("the hero's skeleton is unreadable: his feet stay as the game has them");
        return false;
    }
    g_bind = ff::BindPositions(inverse);
    std::vector<sk::SkinPart> parts;
    if (who == he::kRossoPlus) {
        if (!sk::ParseSkinnedCrf(crf, parts, why)) return false;
        for (const auto& p : parts) g_parts.push_back({ p.vertices, p.triangles });
    } else g_parts = { { 8426, 14796 }, { 202, 360 } };
    ReadLife(crf, inverse);
    if (who == he::kRossoPlus && g_body) g_bind = g_body.bind;      // his bones carry a scale
    g_bindState = 1;
    return true;
}
bool MyDraw(UINT vertices, UINT triangles) {
    for (const Part& p : g_parts) if (p.vertices == vertices && p.triangles == triangles) return true;
    return false;
}

// Where the boots were in the last picture, as drawn by the game (model units, from his feet).
struct Boot { ff::V ankle, ball; };
Boot g_boot[2] = { { { 0.136f, 0.111f, 0.037f }, { 0.151f, 0.007f, -0.052f } }, { { -0.133f, 0.111f, 0.037f }, { -0.185f, 0.007f, -0.037f } } };
ff::Follow g_follow;
float g_weight = 0.f;
float g_rest = 0.f;                        // how high the rays find a flat floor under him (the controller's skin)
double g_stepAt = -10.0;
float g_facing = 180.f;                    // degrees from his yaw to the model's
bool g_loggedFit = false;

double Now() { return double(GetTickCount64()) / 1000.0; }
// Model axes -> the level's, for his yaw now.
ff::V ToLevel(ff::V p, float yaw) {
    const float a = (yaw + g_facing) * kRad, c = std::cos(a), s = std::sin(a);
    return { c * p[0] + s * p[2], p[1], -s * p[0] + c * p[2] };
}
ff::V ToModel(ff::V p, float yaw) {
    const float a = (yaw + g_facing) * kRad, c = std::cos(a), s = std::sin(a);
    return { c * p[0] - s * p[2], p[1], s * p[0] + c * p[2] };
}

// ---- one draw ----
std::vector<float> g_regs;
const float* g_old = nullptr;
bool g_picture = false;                    // a new picture: what hangs on him moves on
double g_pictureAt = 0.0;
bool g_onFloor = true, g_atEdge = false, g_lookAt = false;
float g_look[3] = {};
double g_lookNext = 0.0;
IDirect3DVertexBuffer9* g_ownWeights = nullptr;   // put aside while mine is there
UINT g_ownOffset = 0, g_ownStride = 0;
IDirect3DBaseTexture9* g_ownEye = nullptr;
DWORD g_ownEyeStage = 0;

double Exactly() {
    static LARGE_INTEGER f{};
    LARGE_INTEGER t{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

// What hangs on a Deluxe hero, once a picture. `sway`: with the Deluxe animations; else he only blinks.
void Live(const std::vector<sk::Bone34>& m, float scale, bool sway) {
    const double now = Exactly();
    li::Motion x;
    x.dt = float(std::min(1.0, now - g_pictureAt));
    g_pictureAt = now;
    if (game::Paused()) x.dt = 0.f;
    x.ground = g_onFloor;
    x.edge = sway && g_atEdge;
    x.sway = sway;
    x.cheer = sway && anim::Cheering();
    x.size = kScale;
    game::Vec3 at{};
    float yaw = 0.f;
    if (!game::GetPos(at)) return;
    if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
    x.feet = { at.x, at.y, at.z };
    x.turn = yaw + g_facing;
    sk::Bone34 w{};
    if (partner_santa::World(w)) {   // where he is really drawn: evenly from picture to picture
        const float big = ff::ScaleOf(w), off = std::hypot(w.r[0][3] - at.x, w.r[2][3] - at.z);
        if (big > 0.2f && big < 5.f && off < 1.5f && std::fabs(w.r[0][0] - w.r[2][2]) < 0.05f && std::fabs(w.r[0][2] + w.r[2][0]) < 0.05f) {
            x.feet = { w.r[0][3], w.r[1][3], w.r[2][3] };
            x.turn = std::atan2(w.r[0][2], w.r[0][0]) / kRad;
            x.size = big * scale;
        }
    }
    if (sway && now > g_lookNext) {
        g_lookNext = now + 0.2;
        g_lookAt = gameplay::moves::NearThing(x.feet.v, 5.f, g_look);
    }
    x.look = sway && g_lookAt;
    x.at = { g_look[0], g_look[1] + 0.3f, g_look[2] };
    li::Step(g_body, g_life, m, x);
}
template <class T> void Drop(T*& t) { if (t) { t->Release(); t = nullptr; } }

// Santa Deluxe: his body's weights with the beard on a bone of its own.
void LendBeard(IDirect3DDevice9* dev, INT base) {
    if (g_beard.empty() || base != 0 || g_ownWeights) return;
    IDirect3DVertexBuffer9* own = nullptr;
    UINT offset = 0, stride = 0;
    if (FAILED(dev->GetStreamSource(2, &own, &offset, &stride)) || !own) return;
    bool good = stride == 8 && offset == 0;
    if (good && !g_beardBuffer) {
        void* p = nullptr;
        good = SUCCEEDED(own->Lock(0, UINT(g_beardWas.size()), &p, D3DLOCK_READONLY));
        if (good) { good = !std::memcmp(p, g_beardWas.data(), g_beardWas.size()); own->Unlock(); }
        good = good && SUCCEEDED(dev->CreateVertexBuffer(UINT(g_beard.size()), D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &g_beardBuffer, nullptr));
        if (good) {
            good = SUCCEEDED(g_beardBuffer->Lock(0, 0, &p, 0));
            if (good) { std::memcpy(p, g_beard.data(), g_beard.size()); g_beardBuffer->Unlock(); }
        }
        Log(good ? "Santa's beard moves on its own" : "Santa's weights are not the file's: his beard stays with his head");
    }
    if (!good) { g_beard.clear(); own->Release(); return; }
    if (FAILED(dev->SetStreamSource(2, g_beardBuffer, 0, 8))) { own->Release(); return; }
    g_ownWeights = own; g_ownOffset = offset; g_ownStride = stride;
}
// ... and his eyes with a picture that looks aside and blinks.
void LendEyes(IDirect3DDevice9* dev, bool fresh) {
    if (g_eye.empty() || g_ownEye) return;
    if (!g_eyeTex) {
        if (FAILED(dev->CreateTexture(g_eyeW, g_eyeH, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_eyeTex, nullptr))) { g_eye.clear(); return; }
        fresh = true;
    }
    if (fresh) {
        static std::vector<uint8_t> px;
        li::EyePicture(g_eye, g_eyeW, g_eyeH, g_life, px);
        D3DLOCKED_RECT r{};
        if (FAILED(g_eyeTex->LockRect(0, &r, nullptr, 0))) return;
        for (uint32_t y = 0; y < g_eyeH; ++y) {
            auto* to = static_cast<uint8_t*>(r.pBits) + size_t(y) * size_t(r.Pitch);
            const uint8_t* from = &px[size_t(y) * g_eyeW * 4];
            for (uint32_t x = 0; x < g_eyeW; ++x) { to[x * 4] = from[x * 4 + 2]; to[x * 4 + 1] = from[x * 4 + 1]; to[x * 4 + 2] = from[x * 4]; to[x * 4 + 3] = from[x * 4 + 3]; }
        }
        g_eyeTex->UnlockRect(0);
    }
    for (DWORD s = 0; s < 8; ++s) {   // the first picture of that size is the colour (its surface picture comes after it, as for his suit)
        IDirect3DBaseTexture9* b = nullptr;
        if (FAILED(dev->GetTexture(s, &b)) || !b) continue;
        IDirect3DTexture9* t = nullptr;
        bool eye = false;
        if (SUCCEEDED(b->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t))) && t) {
            D3DSURFACE_DESC d{};
            eye = SUCCEEDED(t->GetLevelDesc(0, &d)) && d.Width == g_eyeW && d.Height == g_eyeH;
            t->Release();
        }
        if (eye && SUCCEEDED(dev->SetTexture(s, g_eyeTex))) { g_ownEye = b; g_ownEyeStage = s; return; }
        b->Release();
    }
}
UINT g_start = 0, g_count = 0;

} // namespace

void Step(void* controller, const game::Vec3& feet, float speed, bool on, bool level, float dt) {
    const bool want = core::PluginMain::Instance().GetConfig().feet_ground && on && game::ray::Usable() && Ready();
    g_weight = std::clamp(g_weight + (want ? dt / 0.12f : -dt / 0.08f), 0.f, 1.f);
    g_stepAt = Now();
    g_onFloor = on;
    g_atEdge = false;
    if (g_weight <= 0.f) { g_follow = {}; return; }
    float yaw = 0.f;
    uint8_t* pl = game::Player();
    if (!pl || !game::ReadF(pl + game::kPlayerYaw, yaw)) return;
    ff::Ground to[2];
    if (want && !level) {
        ff::Probe probe[2][2];
        ff::V at[2][3];
        for (int s = 0; s < 2; ++s) {
            const ff::V ankle = ToLevel(g_boot[s].ankle * kScale, yaw), ball = ToLevel(g_boot[s].ball * kScale, yaw);
            ff::V toe = ball - ankle;
            toe[1] = 0.f;
            at[s][0] = ankle - ff::Norm(toe) * 0.06f;   // the heel
            at[s][1] = ball;
            at[s][2] = ankle;
            for (int k = 0; k < 2; ++k) {
                game::ray::Hit h;
                const int r = game::ray::Cast(controller, feet.x + at[s][k][0], feet.y + 0.45f, feet.z + at[s][k][2], 0.f, -1.f, 0.f, 0.85f, h);
                if (r < 0) return;
                ff::Probe& p = probe[s][k];
                p.hit = r > 0;
                p.up = 0.45f - h.dist - g_rest;
                p.n = { h.nx, h.ny, h.nz };
            }
        }
        g_atEdge = speed < 0.25f && !probe[0][1].hit && !probe[1][1].hit;   // his toes are over nothing
        // On an even floor the rays say how high he floats over it: that counts as no difference.
        const bool flat = ff::Even(probe);
        if (flat && std::fabs(probe[0][0].up + g_rest) < 0.06f) g_rest += (probe[0][0].up) * (1.f - std::exp(-dt / 0.1f));
        for (int s = 0; s < 2; ++s) {
            to[s] = flat ? ff::Ground{} : ff::Choose(probe[s][0], probe[s][1], at[s][0], at[s][1], at[s][2]);
            if (to[s].n[1] > 0.9985f) to[s].up *= 1.f - 0.65f * ff::Ease(3.5f, 8.f, speed);   // running over steps: calmer
            to[s].n = ToModel(to[s].n, yaw);
        }
        if (!g_loggedFit && !flat && speed < 0.5f) {
            g_loggedFit = true;
            Log("standing on uneven ground: left %+.2f m, right %+.2f m, floor at %+.3f m", double(to[0].up), double(to[1].up), double(g_rest));
        }
    }
    g_follow.Step(to, dt);
}

void OnFrameEnd() { g_picture = true; }
bool HoldWeapon(std::vector<sk::Bone34>& pose, float grip[3]) {
    if (core::kDefinitive || !Ready() || !g_arms.ok || pose.size() < ff::kBones) return false;
    const float turn = -g_facing / 57.29578f;
    const ff::V at = scit::anim::hold::Hold(pose, g_bind, g_arms, { std::sin(turn), 0.f, std::cos(turn) });
    for (size_t i = 0; i < 3; ++i) grip[i] = at[i];
    return true;
}
void OnDeviceGone() { Drop(g_beardBuffer); Drop(g_eyeTex); }

void BeforeDraw(IDirect3DDevice9* dev, INT base, UINT numVertices, UINT primCount) {
    g_old = nullptr;
    const auto& cfg=core::PluginMain::Instance().GetConfig();
    if (!core::kDefinitive ? !partner_santa::IsSantaDraw(numVertices, primCount) : g_bindFor == he::Playing() && !MyDraw(numVertices, primCount)) return;
    if (!Ready() || !MyDraw(numVertices, primCount)) return;
    const bool level = game::InLevel(), tip = g_bones == &ff::kSantaBones;   // tip: the game leaves out a bone of his (ff::ToeTip), everywhere and in every look
    if (!level && !tip) return;
    const bool rabbit = g_body.rabbit, plus = level && !rabbit && cfg.plusSuit && !cfg.fpsShell;
    const bool deluxe = g_body && (rabbit || plus), sway = g_body && cfg.santa_anims == 3;
    const bool alive = level && (deluxe || sway) && !gameplay::first_person::Active();
    if (!cfg.feet_ground && !plus && !alive && !tip) return;
    partner_santa::BoneBlock b;
    if (!partner_santa::Bones(b)) return;
    const int per = sk::RegsPerBone(b.layout);
    const UINT n = b.count / UINT(per);
    std::vector<sk::Bone34> m(n);
    for (UINT i = 0; i < n; ++i) sk::ReadBone(b.layout, b.regs + size_t(i) * size_t(per) * 4, m[i]);
    const bool ok = ff::IsSkeleton(m, g_bind, *g_bones);
    if (!ok) {
        if (!g_loggedOdd) { g_loggedOdd = true; Log("a draw of the hero with other bones (%u at c%u, scale %.2f): left as it is", n, b.start, n > g_bones->pelvis ? double(ff::ScaleOf(m[g_bones->pelvis])) : 0.0); }
        return;
    }
    const float s = ff::ScaleOf(m[g_bones->pelvis]);
    for (int k = 0; k < 2; ++k) {
        const ff::Leg leg = ff::LegOf(m, g_bind, k, *g_bones);
        g_boot[k] = { leg.ankle * (1.f / s), leg.ball * (1.f / s) };
    }
    if (b.facingKnown) g_facing = b.facing;
    if (!g_logged && level) {
        g_logged = true;
        Log("bones understood (%u at c%u, scale %.2f); the model faces %.0f degrees from his yaw%s; what hangs on him %s", n, b.start, double(s), double(g_facing), b.facingKnown ? "" : " (assumed)", alive ? "moves" : "stays still");
    }
    const float w = g_weight * g_weight * (3.f - 2.f * g_weight);
    const bool fit=level && cfg.feet_ground && w>.001f && (Now()-g_stepAt<=.5 || game::Paused()) && !g_follow.Flat();
    if(!fit && !plus && !alive && !(tip && n == ff::kBones))return;
    ff::Ground g[2];
    for (int k = 0; k < 2; ++k) {
        const ff::Ground& f = g_follow.now[k];
        g[k] = { f.up / kScale * s * w, ff::Norm(ff::V{ f.n[0] * w, f.n[1], f.n[2] * w }) };
    }
    if(fit)ff::Fit(m, g_bind, g, *g_bones);
    if (alive) {
        const bool fresh = g_picture;
        if (g_picture) { g_picture = false; Live(m, s, sway); }
        li::Apply(g_body, g_life, m);
        if (deluxe && !rabbit) { if (numVertices > 1000) LendBeard(dev, base); else LendEyes(dev, fresh); }
    }
    if(plus)ff::Tailor(m,g_bind);
    UINT count = b.count, bones = n;
    if (tip && b.start + b.count + UINT(per) <= 239 && ff::ToeTip(m)) {
        ++bones; count = bones * UINT(per);
        if (!g_loggedTip) { g_loggedTip = true; Log("the tip of Santa's right boot is given its place (c%u)", b.start + b.count); }
    }   // (the shader's lights begin at c239)
    g_regs.assign(b.regs, b.regs + size_t(count) * 4);
    for (UINT i = 0; i < bones; ++i) sk::WriteBone(b.layout, m[i], g_regs.data() + size_t(i) * size_t(per) * 4);
    if (FAILED(dev->SetVertexShaderConstantF(b.start, g_regs.data(), count))) return;
    g_old = b.regs;
    g_start = b.start;
    g_count = count;
}

void AfterDraw(IDirect3DDevice9* dev) {
    if (g_old) dev->SetVertexShaderConstantF(g_start, g_old, g_count);
    g_old = nullptr;
    if (g_ownWeights) { dev->SetStreamSource(2, g_ownWeights, g_ownOffset, g_ownStride); Drop(g_ownWeights); }
    if (g_ownEye) { dev->SetTexture(g_ownEyeStage, g_ownEye); Drop(g_ownEye); }
}

} // namespace scit::rendering::foot_fit
