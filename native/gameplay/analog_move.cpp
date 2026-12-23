#include "gameplay/analog_move.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/lock_math.hpp"
#include "gameplay/lock_on.hpp"
#include "gameplay/adventure.hpp"
#include "menu/native_menu.hpp"

#include <windows.h>
#include <Xinput.h>

#include <atomic>
#include <cmath>

namespace scit::gameplay::analog {
namespace {

constexpr float kDeg = 0.017453292f;
constexpr float kTurnSpeed = 900.f;      // deg/s on the ground (40% in the air)
constexpr float kCamStickSpeed = 150.f;  // deg/s at full tilt
constexpr float kCamFollow = 90.f;       // deg/s behind a running Santa

const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }
double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
float Wrap(float a) { while (a > 180.f) a -= 360.f; while (a < -180.f) a += 360.f; return a; }
bool Focused() {
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}
bool Key(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

// Radial dead zone, rescaled so the edge of the dead zone is 0.
void Stick(short sx, short sy, float dead, float& x, float& y) {
    x = float(sx) / 32767.f;
    y = float(sy) / 32767.f;
    const float m = std::sqrt(x * x + y * y);
    if (m <= dead || m < 1e-4f) { x = y = 0.f; return; }
    const float k = std::fmin(1.f, (m - dead) / (1.f - dead)) / m;
    x *= k;
    y *= k;
}

bool g_active = false, g_haveCam = false, g_logged = false, g_reset = false;
float g_camYaw = 0.f;
float g_mx = 0.f, g_my = 0.f;
bool g_forward = false;
double g_last = 0.0, g_lastCamInput = -10.0;
game::Vec3 g_lastPos{};
float g_run = 0.f;               // m/s along the ground, from where he is
float g_mouse = 0.f;
bool g_r3Was = false;
float g_sx = 0.f, g_sz = 0.f;   // v17.2: the stick in the world
int g_lockWalk = 0;              // while locked: 1 forward, -1 back (the game plays its walk for these)
bool g_swing = false;

} // namespace

bool Active() { return g_active; }
void AddMouse(float dx) { if (g_active) g_mouse += dx; }
void ResetCamera() { g_reset = true; }
void SwingBehind() { g_swing = true; }
void StickWorld(float& x, float& z) { x = g_sx; z = g_sz; }

float SpeedScale() {
    if (!g_active) return 1.f;
    const float m = std::fmin(1.f, std::sqrt(g_mx * g_mx + g_my * g_my));
    if (m >= 0.85f) return 1.f;
    return std::fmax(0.35f, 0.35f + (m - 0.25f) / 0.6f * 0.65f);
}

void Frame() {
    const double now = Now();
    float dt = float(now - g_last);
    if (dt >= 0.f && dt < 0.003f) return;   // both control schemes call this; once per update
    g_last = now;
    if (!(dt > 0.f && dt < 0.1f)) dt = 1.f / 60.f;

    const auto& c = Cfg();
    uint8_t* pl = game::Player();
    float yaw = 0.f, death = -1.f, air = 0.f;
    game::Vec3 p{};
    const bool locked = lock::Held();
    float ledgeX = 0.f, ledgeZ = 0.f;   // v19.4: on a ledge as well, its moves need to know where the stick points
    const bool can = ((c.gameplay_enabled && c.free_move) || locked || moves::LedgeWall(ledgeX, ledgeZ)) && game::InLevel() && !game::Paused() && !menu::IsOpen() && pl &&
                     game::ReadF(pl + game::kPlayerYaw, yaw) && game::GetPos(p) && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
    g_forward = false;
    if (!can) {
        g_active = false;
        g_haveCam = false;
        g_lockWalk = 0;
        g_mx = g_my = g_sx = g_sz = 0.f;
        g_mouse = 0.f;
        return;
    }
    g_active = true;
    game::ReadF(pl + game::kPlayerAirTime, air);
    const bool grounded = air <= 0.f;
    const float jx = p.x - g_lastPos.x, jz = p.z - g_lastPos.z;
    const bool jumped = jx * jx + jz * jz > 1.5f * 1.5f;   // level start, respawn, travel
    g_lastPos = p;
    g_run += ((jumped ? 0.f : std::sqrt(jx * jx + jz * jz) / dt) - g_run) * (1.f - std::exp(-8.f * dt));
    if (!g_haveCam || jumped || g_reset) { g_camYaw = yaw + (jumped || g_reset ? 0.f : CameraTurn()); g_haveCam = true; g_reset = false; }   // (on a ledge: from where the free camera is)
    if (!g_logged) {
        g_logged = true;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "analog", "3D analog movement on");
    }

    // ---- input ----
    const XINPUT_GAMEPAD pad = moves::PadRaw();
    float lx = 0.f, ly = 0.f, rx = 0.f, ry = 0.f;
    Stick(pad.sThumbLX, pad.sThumbLY, std::fmax(0.1f, c.left_stick_deadzone), lx, ly);
    Stick(pad.sThumbRX, pad.sThumbRY, std::fmax(0.1f, c.right_stick_deadzone), rx, ry);
    if (Focused()) {
        float kx = 0.f, ky = 0.f;
        if (Key('W') || Key(VK_UP)) ky += 1.f;
        if (Key('S') || Key(VK_DOWN)) ky -= 1.f;
        if (Key('D') || Key(VK_RIGHT)) kx += 1.f;
        if (Key('A') || Key(VK_LEFT)) kx -= 1.f;
        if (kx != 0.f || ky != 0.f) {
            const float m = std::sqrt(kx * kx + ky * ky);
            lx = kx / m;
            ly = ky / m;
        }
    }
    g_mx = lx;
    g_my = ly;

    // ---- camera: right stick / mouse; turning right raises the yaw ----
    const float invX = c.controls_enabled && c.invert_camera_x ? -1.f : 1.f;
    const float sens = c.controls_enabled ? c.right_stick_sensitivity : 1.f;
    const float mouse = g_mouse;
    g_mouse = 0.f;
    const bool onTarget = lock::HasTarget();
    if (onTarget) {   // v17.2: the right stick picks the creature, the camera eases in behind Santa
        lock::Flick(rx);
        g_camYaw += Wrap(lock::Heading(g_camYaw) - g_camYaw) * (1.f - std::exp(-5.f * dt));
        g_lastCamInput = now;
    } else if (std::fabs(rx) > 0.01f || mouse != 0.f) {
        g_camYaw += invX * (rx * kCamStickSpeed * sens * dt) + mouse * 0.2f * (c.controls_enabled ? c.mouse_sensitivity : 1.f);
        g_lastCamInput = now;
    }
    // R3 / middle mouse: camera behind Santa.
    const bool r3 = (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) || (Focused() && Key(VK_MBUTTON));
    static float resetLeft = 0.f;
    if ((r3 && !g_r3Was && !onTarget) || g_swing) resetLeft = 0.2f;
    g_swing = false;
    g_r3Was = r3;
    if (resetLeft > 0.f) {
        const float k = dt >= resetLeft ? 1.f : dt / resetLeft;
        g_camYaw += Wrap(yaw - g_camYaw) * k;
        resetLeft -= dt;
        g_lastCamInput = now;
    }
    g_camYaw = g_camYaw > 720.f ? g_camYaw - 360.f : g_camYaw < -720.f ? g_camYaw + 360.f : g_camYaw;

    // ---- Santa: turn toward the stick direction, run while it is pushed ----
    const float m = std::fmin(1.f, std::sqrt(lx * lx + ly * ly));
    {
        const float h = (g_camYaw + std::atan2(lx, ly) / kDeg) * kDeg;
        g_sx = m > 0.01f ? std::sin(h) * m : 0.f;
        g_sz = m > 0.01f ? std::cos(h) * m : 0.f;
    }
    g_lockWalk = 0;
    if (locked) {
        const float heading = onTarget ? lock::Heading(yaw) : resetLeft > 0.f || lock::Picking() ? yaw : g_camYaw;
        game::WriteF(pl + game::kPlayerYaw, yaw + Wrap(heading - yaw) * (1.f - std::exp(-16.f * dt)));
        game::WriteF(pl + game::kPlayerYawVel, 0.f);
        g_lockWalk = lockm::Walk(lockm::ToLocal(g_sx, g_sz, heading));
        return;
    }
    // v19.1 Adventure, on a ledge: he stays turned to the wall, "forward" is toward it whatever way the camera looks.
    float wallX = 0.f, wallZ = 0.f;
    if (moves::LedgeWall(wallX, wallZ)) {
        g_forward = g_sx * wallX + g_sz * wallZ > 0.5f;
        return;
    }
    // v120: a wall has his facing (moves.cpp turns him): the stick only says whether he goes on. The camera waits.
    float faceX = 0.f, faceZ = 0.f;
    if (moves::FaceHeld(faceX, faceZ)) {
        g_forward = m > 0.2f && ((faceX == 0.f && faceZ == 0.f) || g_sx * faceX + g_sz * faceZ > 0.15f);
        return;
    }
    if (m > 0.2f) {
        const float target = g_camYaw + std::atan2(lx, ly) / kDeg;
        const float diff = Wrap(target - yaw);
        const float step = kTurnSpeed * (grounded ? 1.f : 0.4f) * dt;
        const float by = diff > step ? step : diff < -step ? -step : diff;
        game::WriteF(pl + game::kPlayerYaw, yaw + by);
        game::WriteF(pl + game::kPlayerYawVel, 0.f);
        yaw += by;
        // A sharp reversal on the ground turns on the spot first instead of a wide arc.
        g_forward = !(grounded && std::fabs(diff) > 100.f);
    }

    // ---- camera swings back behind a running Santa after a moment without camera input ----
    if (now - g_lastCamInput > 0.4 && m > 0.3f) {
        const float diff = Wrap(yaw - g_camYaw);
        const float sp = std::fmin(1.f, g_run / game::MoveSpeed());   // (the body's own velocity in the game stays 0 while he runs)
        if (std::fabs(diff) < 120.f) {
            const float step = kCamFollow * c.camera_follow * sp * dt * (std::fabs(diff) < 30.f ? std::fabs(diff) / 30.f : 1.f);
            g_camYaw += diff > step ? step : diff < -step ? -step : diff;
        }
    }
}

void FixOutput(uint32_t* out) {
    if (!g_active || !out) return;
    out[0] &= ~(2u | 4u | 8u | 0x10u);
    if (g_forward || g_lockWalk > 0) out[0] |= 2u;
    if (g_lockWalk < 0) out[0] |= 4u;
    out[1] = 0;
    out[3] = 0;
}

bool CameraYaw(float& yaw) {
    if (!g_active || !g_haveCam) return false;
    yaw = g_camYaw;
    return true;
}

} // namespace scit::gameplay::analog
