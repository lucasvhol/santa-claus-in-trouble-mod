#include "gameplay/gameplay_qol.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/strafe.hpp"
#include "gameplay/travel.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "input/controller_hooks.hpp"
#include "input/input_manager.hpp"
#include "menu/native_menu.hpp"

#include <Xinput.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

namespace scit::gameplay {
namespace {

using diagnostics::LogLevel;

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }

// ---- jump buffer --------------------------------------------------------------------------------------
// The game's jump is edge-triggered (keyboard key table value == 1 on the press frame; pad A down after
// up). A press in the air with the double jump already spent does nothing, so it is remembered, and on
// the frame Santa lands it is handed to the game again as a fresh press on the device it came from.
std::atomic<double> g_bufferedAt{ -1.0 };
std::atomic<bool> g_bufferedFromPad{ false };
std::atomic<bool> g_injectKb{ false }, g_pressKb{ false };
std::atomic<int> g_padPhase{ 0 };          // 1 = report A up, 2/3 = report A down
std::atomic<uint32_t> g_jumpsBuffered{ 0 };
bool g_wasAirborne = false;
bool g_padADown = false;

bool JumpBufferOn() {
    const auto& c = Cfg();
    return c.gameplay_enabled && c.jump_buffering && !menu::IsOpen() && game::InLevel() && !game::Paused();
}

// Airborne with the double jump spent: a jump press now would be lost.
bool PressWouldBeLost() {
    uint8_t* pl = game::Player();
    float air = 0.f;
    uint32_t flags = 0;
    return pl && game::ReadF(pl + game::kPlayerAirTime, air) && air > 0.f &&
           game::ReadU32(pl + game::kPlayerFlags, flags) && (flags & 4);
}

void RememberPress(bool fromPad) {
    if (!JumpBufferOn() || !PressWouldBeLost()) return;
    g_bufferedAt = Now();
    g_bufferedFromPad = fromPad;
}

// Called from both control-scheme hooks (game thread); a transition is only seen once.
void StepLanding() {
    uint8_t* pl = game::Player();
    float air = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerAirTime, air)) { g_wasAirborne = false; return; }
    const bool airborne = air > 0.f;
    if (g_wasAirborne && !airborne) {
        const double at = g_bufferedAt.load();
        if (at >= 0.0 && JumpBufferOn() && Now() - at <= Cfg().jump_buffer_ms / 1000.0) {
            if (g_bufferedFromPad) g_padPhase = 1;
            else g_injectKb = true;
            ++g_jumpsBuffered;
        }
    }
    if (!airborne) g_bufferedAt = -1.0;
    g_wasAirborne = airborne;
}

// ---- control-scheme hooks ------------------------------------------------------------------------------
using PFN_SchemeInput = char(__fastcall*)(void* self, void* edx, void* ctx, float dt, uint32_t* out);
PFN_SchemeInput g_realPad = nullptr, g_realKb = nullptr;

char __fastcall HookPadInput(void* self, void* edx, void* ctx, float dt, uint32_t* out) {
    game::SetWorld(ctx);
    StepLanding();
    const char r = g_realPad(self, edx, ctx, dt, out);
    moves::OnSchemeInput(out);
    return r;
}

char KbInputInner(void* self, void* edx, void* ctx, float dt, uint32_t* out);
char __fastcall HookKbInput(void* self, void* edx, void* ctx, float dt, uint32_t* out) {
    void* keys = nullptr;
    game::ReadPtr(static_cast<uint8_t*>(self) + game::kSchemeMgr, keys);
    game::SetWorld(ctx);
    shooter::BeforeKeyboard(static_cast<uint8_t*>(keys));   // v54: the mouse is the mode's
    night::BeforeKeyboard(static_cast<uint8_t*>(keys));     // v60
    CameraBeforeKeyboard(static_cast<uint8_t*>(keys));
    strafe::Before(static_cast<uint8_t*>(keys));   // v45
    const char r = KbInputInner(self, edx, ctx, dt, out);
    strafe::After(static_cast<uint8_t*>(keys));
    CameraAfterKeyboard(static_cast<uint8_t*>(keys));
    night::AfterKeyboard(static_cast<uint8_t*>(keys));
    shooter::AfterKeyboard(static_cast<uint8_t*>(keys));
    moves::OnSchemeInput(out);
    strafe::Finish(out, moves::CanStrafe());
    return r;
}
char KbInputInner(void* self, void* edx, void* ctx, float dt, uint32_t* out) {
    game::SetWorld(ctx);
    StepLanding();
    void* mgrV = nullptr;
    game::ReadPtr(static_cast<uint8_t*>(self) + game::kSchemeMgr, mgrV);
    auto* mgr = static_cast<uint8_t*>(mgrV);
    if (!mgr) return g_realKb(self, edx, ctx, dt, out);

    int32_t j1 = 0, j2 = 0;
    game::ReadI32(mgr + game::kMgrJump, j1);
    game::ReadI32(mgr + game::kMgrJumpAlt, j2);
    if (j1 == 1 || j2 == 1) {
        if (moves::OnJumpPress()) {
            // The press was a wall jump: the game must not see it (it would spend the double jump).
            game::WriteI32(mgr + game::kMgrJump, 0);
            game::WriteI32(mgr + game::kMgrJumpAlt, 0);
            const char r = g_realKb(self, edx, ctx, dt, out);
            game::WriteI32(mgr + game::kMgrJump, j1);
            game::WriteI32(mgr + game::kMgrJumpAlt, j2);
            return r;
        }
        RememberPress(false);
    }

    const bool buffered = g_injectKb.exchange(false) && JumpBufferOn();
    if (g_pressKb.exchange(false) || buffered) {
        // A fresh press for this one call, then the real key state again.
        game::WriteI32(mgr + game::kMgrJump, 1);
        const char r = g_realKb(self, edx, ctx, dt, out);
        game::WriteI32(mgr + game::kMgrJump, j1);
        return r;
    }
    return g_realKb(self, edx, ctx, dt, out);
}

// v36: slot 3, "was pause pressed" (Esc / Pause, Start): the only thing that pauses or resumes by key (0x422C35).
using PFN_PausePressed = bool(__fastcall*)(void* self, void* edx);
PFN_PausePressed g_realPadPause = nullptr, g_realKbPause = nullptr;
bool PauseAllowed(const char* what) {
    if (!menu::SwallowKeys() && !menu::SwallowPad() && !travel::BlocksPause()) return true;
    diagnostics::Logger::Instance().Log(LogLevel::Info, "gameplay", "Pause by %s ignored: it belongs to the mod's menu or travel list", what);
    return false;
}
bool __fastcall HookPadPause(void* self, void* edx) { return g_realPadPause(self, edx) && PauseAllowed("the controller"); }
// v37: the state the game has just read, whoever handed it over. The device hook doesn't see the game's reads on every PC,
// and then the hold went on for half a second after the release: a quick second Esc was lost.
std::atomic<bool> g_askPause{ false };   // v66: the mod asks for the pause menu ("Try it" is over)
bool __fastcall HookKbPause(void* self, void* edx) {
    bool pressed = g_realKbPause(self, edx);
    if (g_askPause.exchange(false) && !game::PauseWindow()) {
        diagnostics::Logger::Instance().Log(LogLevel::Info, "gameplay", "Pause asked for by Mod Options");
        return true;
    }
    void* mgr = nullptr;
    const bool allowed = !pressed || PauseAllowed("the keyboard");
    if (!input::DeviceHookLive() && game::ReadPtr(static_cast<uint8_t*>(self) + game::kSchemeMgr, mgr) && mgr) {
        const auto* raw = static_cast<uint8_t*>(mgr) + 0x4C0;
        menu::FeedKeys(raw);
        travel::FeedKeys(raw);
    }
    return pressed && allowed;
}

} // namespace

GameplayQol& GameplayQol::Instance() {
    static GameplayQol inst;
    return inst;
}

void GameplayQol::InstallHooks() {
    auto& log = diagnostics::Logger::Instance();
    if (!game::Ready()) return;
    void** pad = game::Rva<void*>(game::kRvaGamepadVtbl);
    void** kb = game::Rva<void*>(game::kRvaKeyboardVtbl);
    if (pad[1] != game::Rva(game::kRvaGamepadInput) || kb[1] != game::Rva(game::kRvaKeyboardInput)) {
        log.Log(LogLevel::Warn, "gameplay", "Control schemes differ: jump buffer and level features disabled");
        return;
    }
    g_realPad = reinterpret_cast<PFN_SchemeInput>(pad[1]);
    g_realKb = reinterpret_cast<PFN_SchemeInput>(kb[1]);
    game::PatchPointer(&pad[1], reinterpret_cast<void*>(&HookPadInput));
    game::PatchPointer(&kb[1], reinterpret_cast<void*>(&HookKbInput));
    if (pad[3] == game::Rva(0x2B6D0) && kb[3] == game::Rva(0x2B8E0)) {
        g_realPadPause = reinterpret_cast<PFN_PausePressed>(pad[3]);
        g_realKbPause = reinterpret_cast<PFN_PausePressed>(kb[3]);
        game::PatchPointer(&pad[3], reinterpret_cast<void*>(&HookPadPause));
        game::PatchPointer(&kb[3], reinterpret_cast<void*>(&HookKbPause));
    }
    state_.engine_character_hooks_bound = true;
    log.Log(LogLevel::Info, "gameplay", "Control schemes hooked (jump buffer, level state)");
}

void GameplayQol::PressJump(bool pad) {
    if (pad) g_padPhase = g_padADown ? 1 : 2;
    else g_pressKb = true;
}

void GameplayQol::FilterPad(WORD& buttons) {
    const bool a = (buttons & XINPUT_GAMEPAD_A) != 0;
    static bool swallowA = false;   // a wall jump took this press: hide A from the game until it is released
    if (a && !g_padADown) {
        if (moves::OnJumpPress()) swallowA = true;
        else RememberPress(true);
    }
    g_padADown = a;
    if (swallowA) {
        if (a) buttons &= ~XINPUT_GAMEPAD_A;
        else swallowA = false;
    }
    switch (g_padPhase.load()) {
    case 1: buttons &= ~XINPUT_GAMEPAD_A; g_padPhase = 2; break;
    case 2: buttons |= XINPUT_GAMEPAD_A; g_padPhase = 3; break;
    case 3: buttons |= XINPUT_GAMEPAD_A; g_padPhase = 0; break;
    default: break;
    }
}

void GameplayQol::ResetPracticeTimer() { state_.practice_elapsed_sec = 0.0; }
void GameplayQol::TogglePracticeTimer() { state_.practice_timer_running = !state_.practice_timer_running; }

void GameplayQol::OnLevelRestart() {
    ++state_.quick_restarts_triggered;
    ResetPracticeTimer();
    g_bufferedAt = -1.0;
    g_padPhase = 0;
    g_injectKb = false;
    g_pressKb = false;
}

// Character settings (character.txt, parsed): floats at (id+16)*4, vectors at (id*3+7)*4.
// kind: 0 = coyote time, 1 = x speed, 2 = x sqrt(speed), 3 = x 1/speed, 4 = x speed x air control.
namespace {
struct CharField { uint32_t off; int kind; const char* name; };
constexpr CharField kCharFields[] = {
    { game::kSetCoyoteTime, 0, "JumpGroundContactReleaseTime" },
    { 0x28, 1, "MoveSpeed" },
    { 0x80, 1, "JumpMoveForce" },
    { game::kSetAirForce, 4, "AirMovementForce" },
    { 0x34, 2, "RotateSpeed.x" }, { 0x38, 2, "RotateSpeed.y" }, { 0x3C, 2, "RotateSpeed.z" },
    { 0xB4, 3, "SoundFootstepCooldownTime" },
};
constexpr int kNumCharFields = int(sizeof kCharFields / sizeof kCharFields[0]);
float g_charVanilla[kNumCharFields] = {};
} // namespace

float GameplayQol::VanillaRunSpeed() const { return settings_ ? g_charVanilla[1] : 0.f; }

void GameplayQol::ApplyCharacterSettings(const core::ModConfig& cfg) {
    uint8_t* s = game::CharSettings();
    auto& log = diagnostics::Logger::Instance();
    if (s != settings_) {
        // A new settings object holds the game's own values.
        settings_ = nullptr;
        written_ = false;
        if (!s) return;
        float v[kNumCharFields];
        for (int i = 0; i < kNumCharFields; ++i) if (!game::ReadF(s + kCharFields[i].off, v[i])) return;
        if (!(v[0] >= 0.f && v[0] < 2.f) || !(v[1] > 0.5f && v[1] < 50.f) || !(v[3] > 0.f && v[3] < 1000.f)) {
            log.Log(LogLevel::Warn, "gameplay", "Character settings look unexpected (ledge %.3f, run %.3f, air %.3f): not changed", v[0], v[1], v[3]);
            return;
        }
        memcpy(g_charVanilla, v, sizeof v);
        settings_ = s;
        log.Log(LogLevel::Info, "gameplay", "Character settings found: run %.2f m/s, ledge time %.3f s, air force %.2f, turn %.1f",
                v[1], v[0], v[3], v[4]);
    }
    if (!settings_) return;
    const bool on = cfg.gameplay_enabled;
    const float k = on ? std::clamp(cfg.santa_speed, 1.f, 2.f) : 1.f;
    const float airScale = on ? cfg.air_control_scale : 1.f;
    const bool coyoteOn = on && cfg.coyote_time_override;
    const bool any = coyoteOn || std::fabs(k - 1.f) > 0.001f || std::fabs(airScale - 1.f) > 0.001f;
    if (!any && !written_) return;
    for (int i = 0; i < kNumCharFields; ++i) {
        const float van = g_charVanilla[i];
        float want = van;
        switch (kCharFields[i].kind) {
        case 0: want = coyoteOn ? cfg.coyote_time_ms / 1000.f : van; break;
        case 1: want = van * k; break;
        case 2: want = van * std::sqrt(k); break;
        case 3: want = van / k; break;
        case 4: want = van * k * airScale; break;
        default: break;
        }
        float cur = 0.f;
        if (game::ReadF(settings_ + kCharFields[i].off, cur) && std::fabs(cur - want) > 1e-5f) game::WriteF(settings_ + kCharFields[i].off, want);
    }
    if (std::fabs(k - last_speed_logged_) > 0.001f) {
        last_speed_logged_ = k;
        log.Log(LogLevel::Info, "gameplay", "Santa speed %.2fx: run %.2f m/s (original %.2f m/s)", k, g_charVanilla[1] * k, g_charVanilla[1]);
    }
    written_ = any;
}

void GameplayQol::UpdateFrame(const core::ModConfig& cfg, double dt_sec) {
    if (!game::Ready()) {
        // Harness / unknown build: only the timer can run.
        if (cfg.gameplay_enabled && cfg.practice_mode && state_.practice_timer_running && dt_sec > 0.0 && dt_sec < 1.0)
            state_.practice_elapsed_sec += dt_sec;
        return;
    }
    const bool inLevel = game::InLevel();
    const bool paused = inLevel && (game::Paused() || menu::IsOpen());
    state_.in_level = inLevel;

    ApplyCharacterSettings(cfg);

    // A new level (or the same one started again) resets the timer.
    int e = 0, l = 0;
    void* lvl = game::Level();
    static uint32_t s_run = 0;
    if (inLevel && game::SessionLevel(e, l) && (e != last_episode_ || l != last_level_ || lvl != last_level_ptr_ || s_run != game::LevelRuns())) {
        s_run = game::LevelRuns();
        last_episode_ = e;
        last_level_ = l;
        last_level_ptr_ = lvl;
        ResetPracticeTimer();
    }
    if (!inLevel) { last_episode_ = last_level_ = -1; last_level_ptr_ = nullptr; }

    // Level timer: runs while playing, stops in menus.
    state_.practice_timer_running = cfg.gameplay_enabled && cfg.practice_mode && inLevel && !paused;
    if (state_.practice_timer_running && dt_sec > 0.0 && dt_sec < 1.0) state_.practice_elapsed_sec += dt_sec;

    // Infinite lives: keep the counter at its starting value (never below 2, so a death never ends the game).
    if (cfg.gameplay_enabled && cfg.infinite_lives && inLevel) {
        uint8_t* s = game::Session();
        int32_t start = 0, now = 0;
        if (s && game::ReadI32(s + game::kSessStartLives, start) && game::ReadI32(s + game::kSessLives, now) && start >= 0 && start < 100) {
            const int32_t target = std::max<int32_t>(start, 2);
            if (now < target) game::WriteI32(s + game::kSessLives, target);
        }
    }

    // Restart key.
    if (cfg.gameplay_enabled && cfg.quick_restart_enabled) {
        const UINT vk = input::InputManager::ParseHotkeyName(cfg.quick_restart_key);
        const HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        if (fg) GetWindowThreadProcessId(fg, &pid);
        const bool down = vk && pid == GetCurrentProcessId() && (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0;
        if (down && !prev_restart_down_ && inLevel && !paused) {
            if (menu::RequestRestartLevel())
                diagnostics::Logger::Instance().Log(LogLevel::Info, "gameplay", "Restart key pressed");
        }
        prev_restart_down_ = down;
    }

    // Presents left (HUD), a few times a second.
    if (cfg.gameplay_enabled && cfg.present_tracker && inLevel) {
        const double t = Now();
        if (t >= next_present_count_) {
            next_present_count_ = t + 0.25;
            int total = 0, got = 0;
            state_.presents_valid = game::CountPresents(total, got);
            state_.presents_total = total;
            state_.presents_collected = got;
        }
    } else {
        state_.presents_valid = false;
    }

    state_.jump_buffer_active = g_bufferedAt.load() >= 0.0;
    state_.jumps_buffered = g_jumpsBuffered.load();
}

void RequestPause() { g_askPause.store(true); }

} // namespace scit::gameplay
