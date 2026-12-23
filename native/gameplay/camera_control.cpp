#include "gameplay/camera_control.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/first_person.hpp"
#include "gameplay/free_camera.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "menu/native_menu.hpp"

#include <windows.h>
#include <Xinput.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace scit::gameplay {
namespace {

using diagnostics::LogLevel;

constexpr uint32_t kRvaCameraCall = 0x53B2E;     // E8 rel32 -> Camera::Update, its only caller
constexpr uint32_t kRvaCameraUpdate = 0x241A0;   // thiscall Camera::Update(player, ?, world) ret 0xC, dt in xmm1
constexpr uint32_t kCamFovRadians = 0x24;

bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

// ---- smooth follow ----------------------------------------------------------------------------------
float g_smooth[4] = {};      // x, y, z, yaw the camera is given
bool g_haveSmooth = false;
double g_lastTime = 0.0;
uint8_t* g_swapPlayer = nullptr;
float g_real[5] = {};        // x, y, z, yaw, air time put back after the update

// ---- looking up and down (option): degrees on top of the game's own angle, + looks down ----
constexpr float kLookUp = -24.f, kLookDown = 26.f, kLookStick = 80.f, kLookMouse = 0.14f, kLookBack = 80.f;
constexpr uint32_t kCamPitch = 0x08, kPlayerLook = 0x154C;   // the camera's angle now; the player's share of the wanted one
constexpr float kTurnStick = 150.f, kTurnMouse = 0.2f, kFreeStick = 110.f;   // the free camera (sideways as in analog_move.cpp)
constexpr uint32_t kCamState = 0x00, kCamEye = 0x28, kCamTarget = 0x34, kRvaLookAt = 0x765E0;   // state 0: the end of a level, 3: its start
float g_look = 0.f, g_realLook = 0.f, g_santaYaw = 0.f;
bool BehindHeld(const XINPUT_GAMEPAD& pad) { return (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) != 0 || (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0; }
float g_mouseX = 0.f, g_mouseY = 0.f;        // counts since the last picture
float g_round = 0.f, g_tilt = 0.f;           // g_look, shared out: the camera round him, and the rest on the spot
freecam::Orbit g_orbit;                      // free camera with tank controls: how far it is turned from behind him
float g_orbitWas = 0.f;
bool g_lookSwapped = false;
uint8_t* g_lookPlayer = nullptr;

// The free camera (free_camera.hpp): Santa seen from outside, in the platform game.
bool Free(const core::ModConfig& cfg) { return cfg.camera_free && !cfg.first_person && !shooter::Active() && !night::Active() && game::InLevel(); }
bool Playing() { return game::InLevel() && !game::Paused() && !menu::IsOpen(); }
// With tank controls it needs the mouse and the right stick, which turn Santa himself there. (Sidestep: he turns with the view, as before.)
bool TakesTurning(const core::ModConfig& cfg) { return Free(cfg) && !analog::Active() && !cfg.key_strafe && Playing(); }
uint8_t* Camera() {
    void* cam = nullptr;
    auto* world = static_cast<uint8_t*>(game::World());
    return world && game::ReadPtr(world + game::kWorldCamera, cam) ? static_cast<uint8_t*>(cam) : nullptr;
}

void Look(const core::ModConfig& cfg, uint8_t* pl, const float* at, float yawNow) {
    static double last = 0, input = -10;
    static float yawWas = 0.f;
    const double now = [] { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return double(t.QuadPart) / double(f.QuadPart); }();
    float dt = float(now - last);
    last = now;
    if (!(dt > 0.f && dt < 0.1f)) dt = 1.f / 60.f;
    static float wasX = 0.f, wasZ = 0.f, speed = 0.f;
    const float moved = std::hypot(at[0] - wasX, at[2] - wasZ);
    wasX = at[0]; wasZ = at[2];
    speed += ((moved > 1.5f ? 0.f : moved / dt) - speed) * (1.f - std::exp(-8.f * dt));
    const float mouse = g_mouseY, mouseX = g_mouseX, was = g_round;
    g_mouseX = g_mouseY = 0.f;
    const bool free = Free(cfg);
    const auto reach = freecam::ReachOf(cfg.camera_distance, cfg.camera_height);
    if (free && !Playing()) {}                                      // paused: it stays as it is
    else if (!TakesTurning(cfg)) {
        if (!free || !analog::Active() || cfg.free_move) g_orbit = {};
        else g_orbit.off = freecam::Wrap(yawNow - g_santaYaw);      // on a ledge: analog_move.cpp has it for as long
    } else {
        if (moved > 1.5f) { g_orbit = {}; g_orbitWas = 0.f; g_look = 0.f; }   // a start, a checkpoint, a warp
        const XINPUT_GAMEPAD pad = moves::PadRaw();
        const float rx = float(pad.sThumbRX) / 32767.f, ry = float(pad.sThumbRY) / 32767.f, dead = std::fmax(0.12f, cfg.right_stick_deadzone), away = std::hypot(rx, ry);
        const float stick = away > dead ? rx / away * std::fmin(1.f, (away - dead) / (1.f - dead)) : 0.f;
        const bool own = cfg.controls_enabled;
        const float turn = (own && cfg.invert_camera_x ? -1.f : 1.f) * stick * kTurnStick * (own ? cfg.right_stick_sensitivity : 1.f) * dt + mouseX * kTurnMouse * (own ? cfg.mouse_sensitivity : 1.f);
        g_orbit.Step(turn, BehindHeld(pad), std::fmin(1.f, speed / game::MoveSpeed()), cfg.camera_follow, dt);
    }
    const bool eyes = first_person::Active();   // through his own eyes: further up and down, and it stays where it was put
    if ((!cfg.camera_look && !eyes && !free) || shooter::Active() || night::Active() || !game::InLevel()) g_look = 0.f;
    else if (!menu::IsOpen() && !game::Paused()) {
        const XINPUT_GAMEPAD pad = moves::PadRaw();
        const float rx = float(pad.sThumbRX) / 32767.f, ry = float(pad.sThumbRY) / 32767.f, dead = std::fmax(0.12f, cfg.right_stick_deadzone);
        // A stick pushed sideways with a little up or down in it only turns.
        const float push = std::fabs(ry) > dead && std::fabs(ry) > (free ? 0.25f : 0.45f) * std::fabs(rx) ? std::copysign((std::fabs(ry) - dead) / (1.f - dead), ry) : 0.f;
        const float inv = cfg.controls_enabled && cfg.invert_camera_y ? -1.f : 1.f;
        if (push != 0.f || mouse) {
            g_look += inv * (-push * (free ? kFreeStick : kLookStick) * (cfg.controls_enabled ? cfg.right_stick_sensitivity : 1.f) * dt + mouse * kLookMouse * (cfg.controls_enabled ? cfg.mouse_sensitivity : 1.f));
            g_look = std::fmin(eyes ? 70.f : free ? reach.down : kLookDown, std::fmax(eyes ? -60.f : free ? reach.up : kLookUp, g_look));
            input = now;
        } else if (std::fabs(rx) > 0.3f || std::fabs(yawNow - yawWas) > 0.2f) input = std::fmax(input, now - 0.3);   // still looking about
        const bool behind = BehindHeld(pad);
        const float run = std::fmin(1.f, speed / game::MoveSpeed());
        const float back = behind ? 240.f : !eyes && now - input > 0.6 && run > 0.3f ? kLookBack * cfg.camera_follow * run : 0.f;   // level again while he runs on
        if (back > 0.f && !push && !mouse) g_look = std::copysign(std::fmax(0.f, std::fabs(g_look) - back * dt * std::fmin(1.f, 0.25f + std::fabs(g_look) / 12.f)), g_look);
    }
    yawWas = yawNow;
    g_lookSwapped = false;
    const auto share = free ? freecam::Split(g_look, reach) : freecam::Pitch{ g_look, 0.f };
    g_round = eyes ? 0.f : share.round;
    g_tilt = eyes ? 0.f : share.tilt;
    if (eyes || (g_round == 0.f && was == 0.f)) return;
    // The camera only goes after a new angle at 30 degrees a second, so the step is given to it at once; the game's own (in long falls) stays slow.
    void* cam = nullptr;
    float pitch = 0.f;
    auto* world = static_cast<uint8_t*>(game::World());
    if (!world || !game::ReadPtr(world + game::kWorldCamera, cam) || !cam || !game::ReadF(static_cast<uint8_t*>(cam) + kCamPitch, pitch) || !game::ReadF(pl + kPlayerLook, g_realLook)) return;
    game::WriteF(static_cast<uint8_t*>(cam) + kCamPitch, pitch + g_round - was);
    game::WriteF(pl + kPlayerLook, g_realLook + g_round);
    g_lookSwapped = true;
}

float WrapDeg(float a) {
    while (a > 180.f) a -= 360.f;
    while (a < -180.f) a += 360.f;
    return a;
}

} // namespace

void LookMouse(float dy) { g_mouseY += dy; }
void LookLevel() { g_look = 0.f; }
float CameraTurn() { return g_orbit.off; }

// The game has read the mouse into its input manager (+0x1E8, +0x1EC, times its own factor at +0x4BC); its keyboard scheme turns Santa by the x.
namespace {
constexpr uint32_t kMgrMouseX = 0x1E8, kMgrMouseY = 0x1EC, kMgrMouseScale = 0x4BC;
int32_t g_hidX = 0;
bool g_hidden = false;
bool CameraNeedsMouse(const core::ModConfig& cfg) { return !shooter::Active() && !night::Active() && Playing() && (Free(cfg) || cfg.camera_look || analog::Active() || first_person::Active()); }
}
bool CameraHasMouse() { return CameraNeedsMouse(core::PluginMain::Instance().GetConfig()); }
void CameraBeforeKeyboard(uint8_t* m) {
    g_hidden = false;
    const auto& cfg = core::PluginMain::Instance().GetConfig();
    int32_t x = 0, y = 0;
    float scale = 1.f;
    if (!m || !CameraNeedsMouse(cfg) || !game::ReadI32(m + kMgrMouseX, x) || !game::ReadI32(m + kMgrMouseY, y)) return;
    if (!game::ReadF(m + kMgrMouseScale, scale) || !(scale > 0.01f && scale < 100.f)) scale = 1.f;
    analog::AddMouse(float(x) / scale);
    LookMouse(float(y) / scale);
    g_hidX = x;
    if (TakesTurning(cfg)) {
        g_mouseX += float(x) / scale;
        g_hidden = game::WriteI32(m + kMgrMouseX, 0);
    } else if (cfg.controls_enabled && x && std::fabs(cfg.mouse_sensitivity - 1.f) > 0.01f) {   // Santa turns by it: at the speed that was set
        static float rest = 0.f;
        const float want = float(x) * cfg.mouse_sensitivity + rest;
        const int32_t whole = int32_t(want);
        rest = want - float(whole);
        g_hidden = game::WriteI32(m + kMgrMouseX, whole);
    }
}
void CameraAfterKeyboard(uint8_t* m) {
    if (g_hidden && m) game::WriteI32(m + kMgrMouseX, g_hidX);
    g_hidden = false;
}
void CameraFixOutput(uint32_t* out) {   // +8 and +12: the right stick's own turning (0x428741)
    if (out && TakesTurning(core::PluginMain::Instance().GetConfig())) out[2] = out[3] = 0;
}
float LookNow() { return g_look; }

namespace {
constexpr uint8_t kLookAtSig[12] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x8B, 0x55, 0x0C, 0x56, 0x8B, 0xF1 };
void LookAt(uint8_t* self, const float* eye, const float* target) {
    using Fn = void(__fastcall*)(void*, void*, const float*, const float*);
    __try { reinterpret_cast<Fn>(game::Rva<void>(kRvaLookAt))(self, nullptr, eye, target); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
}

extern "C" void* g_scitCameraUpdate = nullptr;

extern "C" void __cdecl ScitCameraBefore() {
    g_swapPlayer = nullptr;
    const auto& cfg = core::PluginMain::Instance().GetConfig();
    uint8_t* pl = game::Player();
    float p[4] = {}, air = 0.f, death = -1.f;
    if (!pl || !game::ReadF(pl + game::kPlayerPos, p[0]) || !game::ReadF(pl + game::kPlayerPos + 4, p[1]) ||
        !game::ReadF(pl + game::kPlayerPos + 8, p[2]) || !game::ReadF(pl + game::kPlayerYaw, p[3]) ||
        !game::ReadF(pl + game::kPlayerAirTime, air)) {
        g_haveSmooth = false;
        return;
    }
    // 3D analog movement: the camera looks along the mod's camera yaw, not Santa's facing.
    float camYaw = p[3];
    const bool analogCam = analog::CameraYaw(camYaw);
    g_lookPlayer = pl;
    g_santaYaw = p[3];
    Look(cfg, pl, p, camYaw);
    const bool smoothing = cfg.camera_smoothing > 0.01f;
    memcpy(g_real, p, sizeof p);
    const bool riding = ride::Active();          // v42: on a moving platform it follows him where he is drawn
    if (riding) {
        const ride::V3 o = ride::Offset();
        p[0] += float(o.x);
        p[1] += float(o.y);
        p[2] += float(o.z);
    }
    float out[4] = { p[0], p[1], p[2], camYaw };
    float outAir = air;

    if (smoothing) {
        game::ReadF(pl + game::kPlayerDeath, death);
        // Santa moves only in the game's fixed physics steps (60 Hz), but the camera updates every drawn frame.
        // A camera that glided between steps made Santa jitter on screen at 144 fps, so the smoothing advances
        // exactly with his steps: no step this frame, no camera movement.
        const double now = Now();
        float dt = float(now - g_lastTime);
        g_lastTime = now;
        if (!(dt > 0.f && dt < 0.1f)) dt = 1.f / 60.f;
        static uint32_t lastSteps = 0;
        const uint32_t steps = moves::PhysicsSteps();
        const uint32_t newSteps = steps - lastSteps;
        lastSteps = steps;
        if (moves::StepCounterLive() && !riding) dt = float(newSteps > 6 ? 6 : newSteps) / 60.f;

        const float dx = p[0] - g_smooth[0], dy = p[1] - g_smooth[1], dz = p[2] - g_smooth[2];
        // Respawn, teleport, level start or dying: snap instead of gliding across the level.
        if (!g_haveSmooth || dx * dx + dy * dy + dz * dz > 9.f || death >= 0.f || menu::IsOpen()) {
            memcpy(g_smooth, out, sizeof g_smooth);
            g_haveSmooth = true;
        } else {
            // Light 0.33 -> 12/s, Medium 0.66 -> 7/s, Strong 1.0 -> 4/s.
            const float rate = 15.f - 11.f * std::fmin(1.f, cfg.camera_smoothing);
            const float k = dt > 0.f ? 1.f - std::exp(-rate * dt) : 0.f;
            const float ky = dt > 0.f ? 1.f - std::exp(-rate * 0.6f * dt) : 0.f;   // a little softer vertically (jumps)
            g_smooth[0] += dx * k;
            g_smooth[1] += dy * ky;
            g_smooth[2] += dz * k;
            // The analog camera yaw is already smooth (the player turns it); Santa's own yaw gets smoothed.
            g_smooth[3] = analogCam ? camYaw : WrapDeg(g_smooth[3] + WrapDeg(camYaw - g_smooth[3]) * k);
            memcpy(out, g_smooth, sizeof out);
            outAir = 0.f;   // no pitch swing in long jumps
        }
    } else {
        g_haveSmooth = false;
        if (!analogCam && !riding && g_orbit.off == 0.f && g_orbitWas == 0.f) return;
    }
    // The free camera is where the hand puts it, at once: the game's own only goes after a new angle, at five times the way a second.
    if (Free(cfg)) {
        uint8_t* cam = Camera();
        float now = 0.f;
        if (analogCam) { if (cam) game::WriteF(cam + game::kCamYaw, out[3]); }
        else {
            if (cam && g_orbit.off != g_orbitWas && game::ReadF(cam + game::kCamYaw, now)) game::WriteF(cam + game::kCamYaw, now + freecam::Wrap(g_orbit.off - g_orbitWas));
            out[3] += g_orbit.off;
        }
    }
    g_orbitWas = g_orbit.off;

    g_real[4] = air;
    g_swapPlayer = pl;
    game::WriteF(pl + game::kPlayerPos, out[0]);
    game::WriteF(pl + game::kPlayerPos + 4, out[1]);
    game::WriteF(pl + game::kPlayerPos + 8, out[2]);
    game::WriteF(pl + game::kPlayerYaw, out[3]);
    game::WriteF(pl + game::kPlayerAirTime, outAir);
}

extern "C" void __cdecl ScitCameraAfter() {
    if (g_lookSwapped && g_lookPlayer) game::WriteF(g_lookPlayer + kPlayerLook, g_realLook);
    g_lookSwapped = false;
    uint8_t* pl = g_swapPlayer;
    if (pl) {
        g_swapPlayer = nullptr;
        game::WriteF(pl + game::kPlayerPos, g_real[0]);
        game::WriteF(pl + game::kPlayerPos + 4, g_real[1]);
        game::WriteF(pl + game::kPlayerPos + 8, g_real[2]);
        game::WriteF(pl + game::kPlayerYaw, g_real[3]);
        game::WriteF(pl + game::kPlayerAirTime, g_real[4]);
    }
    if (g_tilt < -0.01f && Free(core::PluginMain::Instance().GetConfig())) {   // looking up further than the camera can sink
        uint8_t* cam = Camera();
        uint32_t state = 0;
        float eye[3], at[3], to[3];
        bool ok = cam && game::ReadU32(cam + kCamState, state) && state != 0 && state != 3 && !std::memcmp(game::Rva<uint8_t>(kRvaLookAt), kLookAtSig, sizeof kLookAtSig);
        for (int i = 0; i < 3 && ok; ++i) ok = game::ReadF(cam + kCamEye + 4 * i, eye[i]) && game::ReadF(cam + kCamTarget + 4 * i, at[i]);
        if (ok) { freecam::TiltUp(eye, at, g_tilt, to); LookAt(cam + 0x20, eye, to); }
    }
    if (shooter::Active()) {   // v54 Blizzard: the eye at his head
        auto* world = static_cast<uint8_t*>(game::World());
        void* cam = nullptr;
        if (world && game::ReadPtr(world + game::kWorldCamera, cam) && cam) shooter::Camera(static_cast<uint8_t*>(cam));
    }
    if (first_person::Active()) {
        auto* world = static_cast<uint8_t*>(game::World());
        void* cam = nullptr;
        if (world && game::ReadPtr(world + game::kWorldCamera, cam) && cam) first_person::Camera(static_cast<uint8_t*>(cam));
    }
    if (night::Active()) {   // v60 Long Night: high above him
        auto* world = static_cast<uint8_t*>(game::World());
        void* cam = nullptr;
        if (world && game::ReadPtr(world + game::kWorldCamera, cam) && cam) night::Camera(static_cast<uint8_t*>(cam));
    }
}

extern "C" __declspec(naked) void ScitCameraThunk() {
    __asm {
        // ECX is the camera, XMM1 is dt, three stack arguments (callee pops them).
        push ecx
        sub esp, 16
        movdqu xmmword ptr [esp], xmm1
        call ScitCameraBefore
        movdqu xmm1, xmmword ptr [esp]
        add esp, 16
        pop ecx
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        call dword ptr [g_scitCameraUpdate]
        push eax
        call ScitCameraAfter
        pop eax
        ret 12
    }
}

CameraControl& CameraControl::Instance() {
    static CameraControl inst;
    return inst;
}

void CameraControl::InstallHook() {
    auto& log = diagnostics::Logger::Instance();
    if (!game::Ready()) return;
    uint8_t* call = game::Rva<uint8_t>(kRvaCameraCall);
    int32_t rel = 0;
    memcpy(&rel, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + rel != game::Rva<uint8_t>(kRvaCameraUpdate)) {
        log.Log(LogLevel::Warn, "camera", "Camera call site differs: smooth follow unavailable");
        return;
    }
    g_scitCameraUpdate = game::Rva(kRvaCameraUpdate);
    const int32_t newRel = int32_t(reinterpret_cast<uint8_t*>(&ScitCameraThunk) - (call + 5));
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return;
    memcpy(call + 1, &newRel, 4);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    log.Log(LogLevel::Info, "camera", "Camera update hooked (smooth follow)");
}

// Finds CameraFOV and CameraPositionOffset in a settings object: at their known offsets, else by value.
bool CameraControl::Locate(unsigned char* s) {
    float v[0x80];
    for (int i = 0; i < 0x80; ++i) if (!game::ReadF(s + i * 4, v[i])) return false;
    fov_at_ = offset_at_ = -1;
    auto offsetLooksRight = [&](int i) { return Near(v[i], 0.f) && v[i + 1] > 0.5f && v[i + 1] < 20.f && v[i + 2] < -0.5f && v[i + 2] > -40.f; };
    if (v[0xF8 / 4] > 20.f && v[0xF8 / 4] < 170.f) fov_at_ = 0xF8;
    if (offsetLooksRight(0x9C / 4)) offset_at_ = 0x9C;
    for (int i = 0; i < 0x80 - 2; ++i) {
        if (fov_at_ < 0 && Near(v[i], 100.f)) fov_at_ = i * 4;
        if (offset_at_ < 0 && Near(v[i], 0.f) && Near(v[i + 1], 3.f) && Near(v[i + 2], -7.f)) offset_at_ = i * 4;
    }
    auto& log = diagnostics::Logger::Instance();
    if (fov_at_ < 0 || offset_at_ < 0) {
        log.Log(LogLevel::Warn, "camera", "Camera settings %p not recognised; dump:", static_cast<void*>(s));
        for (int r = 0; r < 0x80; r += 8) {
            char line[160];
            int n = snprintf(line, sizeof line, "  +%03X:", r * 4);
            for (int k = 0; k < 8; ++k) n += snprintf(line + n, sizeof line - size_t(n), " %8.3f", v[r + k]);
            log.Log(LogLevel::Warn, "camera", "%s", line);
        }
        return false;
    }
    vanilla_fov_ = v[fov_at_ / 4];
    for (int k = 0; k < 3; ++k) vanilla_offset_[k] = v[offset_at_ / 4 + k];
    log.Log(LogLevel::Info, "camera", "Camera settings found (FOV %.1f at +0x%X, offset %.2f %.2f %.2f at +0x%X): live camera on",
            vanilla_fov_, fov_at_, vanilla_offset_[0], vanilla_offset_[1], vanilla_offset_[2], offset_at_);
    return true;
}

void CameraControl::UpdateFrame(const core::ModConfig& cfg) {
    if (!game::Ready()) return;
    auto* world = static_cast<uint8_t*>(game::World());
    void *camV = nullptr, *sV = nullptr;
    if (!world || !game::ReadPtr(world + game::kWorldCamera, camV) || !camV ||
        !game::ReadPtr(static_cast<uint8_t*>(camV) + 0x1C, sV) || !sV) return;
    auto* cam = static_cast<uint8_t*>(camV);
    auto* s = static_cast<uint8_t*>(sV);
    if (s != settings_) {
        if (s == rejected_) return;
        written_ = false;
        settings_ = nullptr;
        if (!Locate(s)) { rejected_ = s; return; }
        settings_ = s;
    }
    const bool changed = std::fabs(cfg.fov_degrees - 100.f) > 0.1f || std::fabs(cfg.camera_distance - 1.f) > 0.01f ||
                         std::fabs(cfg.camera_height - 1.f) > 0.01f || first_person::Active();
    if (!changed && !written_ && !shooter::Active()) return;
    // The menu's "100" is the game's own value, whatever global.txt says.
    const float fov = first_person::Fov(shooter::Fov(std::fabs(cfg.fov_degrees - 100.f) > 0.1f ? cfg.fov_degrees : vanilla_fov_));   // v62: the scope
    const float off[3] = { vanilla_offset_[0], vanilla_offset_[1] * cfg.camera_height, vanilla_offset_[2] * cfg.camera_distance };
    float cur = 0.f;
    if (game::ReadF(s + fov_at_, cur) && std::fabs(cur - fov) > 0.01f) game::WriteF(s + fov_at_, fov);
    if (game::ReadF(cam + kCamFovRadians, cur) && std::fabs(cur - fov * 0.017453292f) > 0.0001f)
        game::WriteF(cam + kCamFovRadians, fov * 0.017453292f);
    for (int k = 0; k < 3; ++k) {
        if (game::ReadF(s + offset_at_ + 4 * k, cur) && std::fabs(cur - off[k]) > 0.001f) game::WriteF(s + offset_at_ + 4 * k, off[k]);
    }
    written_ = changed;
}

} // namespace scit::gameplay
