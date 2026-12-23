// See first_person.hpp.
#include "gameplay/first_person.hpp"

#include "anim/first_hands.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "menu/native_menu.hpp"
#include "night/night.hpp"
#include "rendering/partner_hero.hpp"
#include "rendering/partner_santa.hpp"
#include "shooter/shooter.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace scit::gameplay::first_person {
namespace {

namespace fh = anim::hands;
namespace sk = anim::skin;
namespace ps = rendering::partner_santa;
template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "eyes", f, a...); }

constexpr float kDeg = 0.017453292f, kStep = 1.f / 60.f;
constexpr float kEye = 1.52f;            // over his feet (the character's own eye height)
constexpr float kHandScale = 0.5f;       // metres to a unit of first_hands.hpp: near enough that no wall comes between
constexpr float kWide = 1.3f;
constexpr uint32_t kRvaLookAt = 0x765E0;
constexpr uint8_t kLookAtSig[12] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x8B, 0x55, 0x0C, 0x56, 0x8B, 0xF1 };

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

// ---- the eye ----
struct V3 { float x = 0, y = 0, z = 0; };
V3 g_eye, g_pos, g_vel;                  // vel: metres a step
float g_yaw = 0.f, g_pitch = 0.f;        // pitch: + looks down
double g_at = 0.0, g_deadAt = -1.0, g_landAt = -10.0;
float g_ahead = 0.f, g_behind = 1.f;     // how far the picture is past his last step (s); 1: drawn one step late, so that it glides
uint32_t g_steps = 0;
bool g_have = false, g_air = false, g_fellDead = false;
float g_airFor = 0.f, g_lean = 0.f;

// ---- the hands ----
fh::Mix g_mix;
float g_speed = 0.f;                     // m/s over the ground
struct Hero {
    int state = 0;                       // 0 not read, 1 there, -1 can't
    fh::Rig rig;
    std::vector<uint16_t> index;         // the arm's triangles in his body's part
    IDirect3DIndexBuffer9* ib = nullptr;
};
std::unique_ptr<Hero> g_hero[heroes::kHeroes];
bool g_noted = false, g_noWorld = false;

bool ReadRig(const std::string& crf, fh::Rig& r) {
    std::string err;
    if (!santa_anim::ReadSkeleton(crf, r.bones, err)) return false;
    const auto u32 = [&](size_t p) { uint32_t v = 0; if (p + 4 <= crf.size()) std::memcpy(&v, crf.data() + p, 4); return v; };
    const size_t dir = u32(8), n = u32(16);
    for (size_t i = 0; i < n && i < 4096; ++i) {
        if (u32(dir + i * 32) != 0xB8FA7643) continue;
        const size_t at = u32(dir + i * 32 + 8), count = u32(at + 4);
        if (count > 256 || at + 8 + count * 64 > crf.size()) return false;
        r.inverse.resize(count);
        std::memcpy(r.inverse.data(), crf.data() + at + 8, count * 64);
        return fh::Prepare(r);
    }
    return false;
}
Hero& TheHero(int i) {
    auto& p = g_hero[size_t(i)];
    if (!p) p = std::make_unique<Hero>();
    Hero& h = *p;
    if (h.state) return h;
    h.state = -1;
    const heroes::Hero& who = heroes::At(i);
    std::string crf, d, err;
    std::vector<sk::SkinPart> parts;
    if (!heroes::ReadAsset(std::string("assets/") + who.model + ".crf", crf) || !ReadRig(crf, h.rig) || !sk::ParseSkinnedCrf(crf, parts, err)) {
        Log("%s's hands can't be read: none are shown", who.name);
        return h;
    }
    const struct { const char* name; santa_anim::Clip* to; } clips[] = {
        { "idle_loop_01", &h.rig.idle }, { "walk_loop_01", &h.rig.run }, { "jump_loop_01", &h.rig.jump }, { "falling_loop_01", &h.rig.fall } };
    for (const auto& c : clips)
        if (!heroes::ReadAsset(std::string("assets/") + who.prefix + c.name + ".caf", d) || !santa_anim::Decode(d, *c.to, err)) {
            Log("%s's clip %s can't be read (%s): no hands are shown", who.name, c.name, err.c_str());
            return h;
        }
    fh::Settle(h.rig);
    size_t body = 0;
    for (size_t k = 0; k < parts.size(); ++k) if (parts[k].triangles > parts[body].triangles) body = k;
    if (!parts.empty()) h.index = fh::Triangles(h.rig, parts[body]);
    if (h.index.empty()) { Log("%s has no left arm: no hands are shown", who.name); return h; }
    h.state = 1;
    Log("%s's hands: %d triangles of the arm, standing %.0f degrees up", who.name, int(h.index.size() / 3), double(h.rig.idleLift));
    return h;
}

float Ease(float from, float to, float x) { const float k = std::clamp((x - from) / (to - from), 0.f, 1.f); return k * k * (3.f - 2.f * k); }

void StepHands(float dt, bool still) {
    if (still) return;
    const float run = std::max(1.f, game::MoveSpeed());
    const auto toward = [&](float& v, float to, float rate) { v += (to - v) * (1.f - std::exp(-rate * dt)); };
    const float go = Ease(0.05f, 0.5f, g_speed / run), up = g_air && g_vel.y > 0.f ? 1.f : 0.f;
    // A step down or a kerb is no fall: the hands only leave the run after a moment in the air, or when he jumps.
    const float air = g_air && (up > 0.f || g_airFor > 0.12f) ? 1.f : 0.f;
    toward(g_mix.jump, air * up, 14.f);
    toward(g_mix.fall, air * (1.f - up), 7.f);
    const float ground = std::max(0.f, 1.f - g_mix.jump - g_mix.fall);
    static float goNow = 0.f;
    toward(goNow, go, 10.f);
    g_mix.run = ground * goNow;
    g_mix.idle = ground * (1.f - goNow);
    const Hero& h = TheHero(heroes::Playing());
    const auto on = [&](float& at, const santa_anim::Clip& c, float rate) { at += dt * rate / std::max(0.05f, c.duration); at -= std::floor(at); };
    on(g_mix.runAt, h.rig.run, std::clamp(g_speed / run, 0.45f, 1.5f));   // the game plays it once in its own length at full speed
    on(g_mix.idleAt, h.rig.idle, 1.f);
    on(g_mix.jumpAt, h.rig.jump, 1.f);
    on(g_mix.fallAt, h.rig.fall, 1.f);
}

// ---- 3 x 4 matrices (the last row is 0 0 0 1) ----
sk::Bone34 Mul(const sk::Bone34& a, const sk::Bone34& b) {
    sk::Bone34 o{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j) o.r[i][j] = a.r[i][0] * b.r[0][j] + a.r[i][1] * b.r[1][j] + a.r[i][2] * b.r[2][j] + (j == 3 ? a.r[i][3] : 0.f);
    return o;
}
bool Inverse(const sk::Bone34& a, sk::Bone34& o) {
    const auto& m = a.r;
    const float c[3] = { m[1][1] * m[2][2] - m[1][2] * m[2][1], m[1][2] * m[2][0] - m[1][0] * m[2][2], m[1][0] * m[2][1] - m[1][1] * m[2][0] };
    const float det = m[0][0] * c[0] + m[0][1] * c[1] + m[0][2] * c[2];
    if (std::fabs(det) < 1e-6f) return false;
    const float k = 1.f / det;
    o.r[0][0] = c[0] * k; o.r[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * k; o.r[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * k;
    o.r[1][0] = c[1] * k; o.r[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * k; o.r[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * k;
    o.r[2][0] = c[2] * k; o.r[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * k; o.r[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * k;
    for (int i = 0; i < 3; ++i) o.r[i][3] = -(o.r[i][0] * m[0][3] + o.r[i][1] * m[1][3] + o.r[i][2] * m[2][3]);
    return true;
}
// From the hands' own space (first_hands.hpp) to the world.
sk::Bone34 EyeFrame() {
    const float sy = std::sin(g_yaw * kDeg), cy = std::cos(g_yaw * kDeg), sp = std::sin(g_pitch * kDeg), cp = std::cos(g_pitch * kDeg);
    const V3 ahead{ sy * cp, -sp, cy * cp }, right{ cy, 0.f, -sy }, up{ sy * sp, cp, cy * sp };
    const float s = kHandScale;
    return { { { -right.x * s, up.x * s, -ahead.x * s, g_eye.x }, { -right.y * s, up.y * s, -ahead.y * s, g_eye.y }, { -right.z * s, up.z * s, -ahead.z * s, g_eye.z } } };
}

void LookAt(uint8_t* self, const float* eye, const float* target) {
    using Fn = void(__fastcall*)(uint8_t*, void*, const float*, const float*);
    __try { reinterpret_cast<Fn>(game::Rva<void>(kRvaLookAt))(self, nullptr, eye, target); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

} // namespace

bool Active() {
    static const bool known = game::Ready() && !std::memcmp(game::Rva<uint8_t>(kRvaLookAt), kLookAtSig, sizeof kLookAtSig);
    return known && core::PluginMain::Instance().GetConfig().first_person && game::InLevel() && !shooter::Active() && !night::Active();
}
float Fov(float base) { return Active() ? std::min(150.f, base * kWide) : base; }

void Camera(unsigned char* cam) {
    uint8_t* pl = game::Player();
    game::Vec3 p{};
    float yaw = 0.f, air = 0.f, death = -1.f;
    if (!cam || !Active() || !pl || !game::GetPos(p) || !game::ReadF(pl + game::kPlayerYaw, yaw)) { g_have = false; return; }
    game::ReadF(pl + game::kPlayerAirTime, air);
    game::ReadF(pl + game::kPlayerDeath, death);
    const double now = Now();
    const float dt = float(std::clamp(now - g_at, 0.0, 0.1));
    g_at = now;
    const bool still = game::Paused() || menu::IsOpen();
    const uint32_t steps = moves::PhysicsSteps(), fresh = steps - g_steps;
    g_steps = steps;
    const V3 at{ p.x, p.y, p.z }, by{ at.x - g_pos.x, at.y - g_pos.y, at.z - g_pos.z };
    const float far2 = by.x * by.x + by.y * by.y + by.z * by.z;
    if (!g_have || far2 > 9.f) {                      // a start, a checkpoint, a warp
        g_vel = {};
        g_ahead = 0.f;
        g_speed = 0.f;
        g_have = true;
    } else if (fresh > 0 && !still) {
        const float n = float(std::min(fresh, 6u));
        g_vel = { by.x / n, by.y / n, by.z / n };
    } else if (!moves::StepCounterLive() && dt > 0.f) g_vel = { by.x / dt * kStep, by.y / dt * kStep, by.z / dt * kStep };
    g_pos = at;
    g_ahead += dt - float(std::min(fresh, 60u)) * kStep;
    if (!(g_ahead >= 0.f && g_ahead <= kStep)) g_ahead = std::clamp(g_ahead, 0.f, kStep);
    if (still) g_vel = {};
    // He moves in steps of 1/60 s and the picture comes more often: it shows the way between his last two places. On a moving
    // platform he is drawn at the platform's own place, which already glides.
    const bool riding = ride::Active(), live = moves::StepCounterLive();
    g_behind += ((riding || !live ? 0.f : 1.f) - g_behind) * (1.f - std::exp(-18.f * dt));
    const float back = (g_ahead / kStep - 1.f) * g_behind;
    V3 eye{ at.x + g_vel.x * back, at.y + g_vel.y * back + kEye, at.z + g_vel.z * back };
    if (riding) { const ride::V3 o = ride::Offset(); eye.x += float(o.x); eye.y += float(o.y); eye.z += float(o.z); }

    const bool wasAir = g_air;
    g_air = air > 0.f;
    g_airFor = g_air ? g_airFor + dt : 0.f;
    if (wasAir && !g_air && !still) g_landAt = now;
    const float over = std::sqrt(g_vel.x * g_vel.x + g_vel.z * g_vel.z) / kStep;
    g_speed += (std::min(over, 30.f) - g_speed) * (1.f - std::exp(-12.f * dt));
    if (const float s = float(now - g_landAt); s >= 0.f && s < 0.22f) eye.y -= 0.05f * std::sin(s / 0.22f * 3.14159f);   // the knees give
    // Coming down from a jump the view leans to where he will land.
    const float lean = g_air && g_vel.y < 0.f && death < 0.f ? 13.f * Ease(0.f, 0.12f, -g_vel.y) : 0.f;
    if (!still) g_lean += (lean - g_lean) * (1.f - std::exp(-(lean > g_lean ? 5.f : 9.f) * dt));

    analog::CameraYaw(yaw);                           // 3D analog movement: where the player looks, not where he runs
    g_yaw = yaw;
    g_pitch = LookNow() + 5.f + g_lean;
    if (death >= 0.f) {
        if (g_deadAt < 0.0) { g_deadAt = now; g_fellDead = g_air && g_vel.y * 60.f < -6.f; }
        const float k = Ease(0.f, 0.8f, float(now - g_deadAt));
        if (g_fellDead) g_pitch += (55.f - g_pitch) * k * 0.6f;
        else { eye.y -= (kEye - 0.3f) * k; g_pitch += (-30.f - g_pitch) * k; }
    } else if (g_deadAt >= 0.0) {                     // back at the start or a checkpoint: he looks ahead, not where he looked when he fell
        g_deadAt = -1.0;
        LookLevel();
        g_lean = 0.f;
        g_pitch = 5.f;
    }
    g_pitch = std::clamp(g_pitch, -80.f, 80.f);
    g_eye = eye;
    StepHands(dt, still);
    if (static const bool dev = std::getenv("SCIT_CHECK") != nullptr; dev) {
        static double said = 0;
        if (now - said > 0.4) { said = now; Log("at %.2f %.2f %.2f, air %.2f, speed %.1f, hands: stand %.2f run %.2f jump %.2f fall %.2f", at.x, at.y, at.z, air, g_speed, g_mix.idle, g_mix.run, g_mix.jump, g_mix.fall); }
    }

    const float sy = std::sin(g_yaw * kDeg), cy = std::cos(g_yaw * kDeg), sp = std::sin(g_pitch * kDeg), cp = std::cos(g_pitch * kDeg);
    const float e[3] = { eye.x, eye.y, eye.z }, t[3] = { eye.x + sy * cp * 10.f, eye.y - sp * 10.f, eye.z + cy * cp * 10.f };
    LookAt(cam + 0x20, e, t);
}

bool Hides(IDirect3DDevice9* dev, UINT vertices, UINT triangles) {
    if (!Active() || !g_have) return false;
    const int mine = heroes::Playing();
    if (mine == heroes::kSanta ? !ps::IsSantaDraw(vertices, triangles) : rendering::partner_hero::PartOf(mine, vertices, triangles) == rendering::partner_hero::Part::None) return false;
    // The shadow pass draws him with places only; the picture's own pass needs where his colours are.
    bool colour = false;
    IDirect3DVertexDeclaration9* decl = nullptr;
    if (SUCCEEDED(dev->GetVertexDeclaration(&decl)) && decl) {
        D3DVERTEXELEMENT9 e[MAXD3DDECLLENGTH + 1]{};
        UINT n = MAXD3DDECLLENGTH + 1;
        if (SUCCEEDED(decl->GetDeclaration(e, &n)))
            for (UINT i = 0; i < n && e[i].Stream != 0xFF; ++i) colour = colour || e[i].Usage == D3DDECLUSAGE_TEXCOORD;
        decl->Release();
    }
    return colour;
}

void Hands(IDirect3DDevice9* dev, INT base, UINT minIndex, UINT vertices, UINT triangles) {
    const int mine = heroes::Playing();
    if (mine == heroes::kSanta ? vertices < 1000 : rendering::partner_hero::PartOf(mine, vertices, triangles) != rendering::partner_hero::Part::Body) return;
    if (g_deadAt >= 0.0) return;
    Hero& h = TheHero(mine);
    if (h.state != 1) return;
    if (!h.ib) {
        const UINT bytes = UINT(h.index.size() * 2);
        void* to = nullptr;
        if (FAILED(dev->CreateIndexBuffer(bytes, 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &h.ib, nullptr)) || FAILED(h.ib->Lock(0, bytes, &to, 0))) {
            if (h.ib) h.ib->Release();
            h.ib = nullptr;
            h.state = -1;
            return;
        }
        std::memcpy(to, h.index.data(), bytes);
        h.ib->Unlock();
    }
    ps::BoneBlock block;
    sk::Bone34 world{}, inv{};
    if (!ps::Bones(block) || !ps::World(world) || !Inverse(world, inv)) {
        if (!g_noWorld) { g_noWorld = true; Log("his place in the picture isn't understood: no hands are shown"); }
        return;
    }
    if (static const bool dev = std::getenv("SCIT_CHECK") != nullptr; dev) {
        static double said = 0;
        if (Now() - said > 0.4) { said = Now(); Log("draw: %.2f %.2f %.2f, turn %.2f %.2f %.2f, block c%u+%u layout %d, eye %.2f %.2f %.2f", world.r[0][3], world.r[1][3], world.r[2][3], world.r[0][0], world.r[1][1], world.r[2][2], block.start, block.count, int(block.layout), g_eye.x, g_eye.y, g_eye.z); }
    }
    const UINT per = UINT(sk::RegsPerBone(block.layout)), count = block.count / per;
    const std::vector<float> was(block.regs, block.regs + size_t(block.count) * 4);
    const sk::Bone34 toModel = Mul(inv, EyeFrame());
    IDirect3DIndexBuffer9* oldIndex = nullptr;
    DWORD cull = D3DCULL_CCW;
    dev->GetIndices(&oldIndex);
    dev->GetRenderState(D3DRS_CULLMODE, &cull);
    dev->SetIndices(h.ib);
    std::vector<float> regs = was;
    HRESULT hr = D3D_OK;
    for (int right = 0; right < 2; ++right) {
        const auto pose = fh::Pose(h.rig, g_mix, fh::Place{}, right != 0);
        for (UINT i = 0; i < count; ++i) sk::WriteBone(block.layout, Mul(toModel, pose[std::min(size_t(i), pose.size() - 1)]), regs.data() + size_t(i) * per * 4);
        dev->SetVertexShaderConstantF(block.start, regs.data(), block.count);
        if (right) dev->SetRenderState(D3DRS_CULLMODE, cull == D3DCULL_CCW ? D3DCULL_CW : cull == D3DCULL_CW ? D3DCULL_CCW : cull);   // a mirror turns its triangles round
        hr = dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, base, minIndex, vertices, 0, UINT(h.index.size() / 3));
    }
    dev->SetRenderState(D3DRS_CULLMODE, cull);
    dev->SetVertexShaderConstantF(block.start, was.data(), block.count);
    dev->SetIndices(oldIndex);
    if (oldIndex) oldIndex->Release();
    if (!g_noted) { g_noted = true; Log("%s's hands are drawn (%s, cull %lu)", heroes::At(mine).name, SUCCEEDED(hr) ? "fine" : "refused", cull); }
}

void OnDeviceGone() {
    for (auto& h : g_hero) if (h && h->ib) { h->ib->Release(); h->ib = nullptr; }
}

} // namespace scit::gameplay::first_person
