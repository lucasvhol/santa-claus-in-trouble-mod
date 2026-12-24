#include "input/controller_hooks.hpp"
#include "core/instance.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "hooks/hook_manager.hpp"
#include "input/input_manager.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/adventure.hpp"
#include "menu/native_menu.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace scit::input {

namespace {

using PFN_XInputGetState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
using PFN_XInputSetState = DWORD(WINAPI*)(DWORD, XINPUT_VIBRATION*);

uintptr_t g_orig_xinput_get_state = 0;
uintptr_t g_orig_xinput_set_state = 0;

void ApplyRadialDeadzone(SHORT& sx, SHORT& sy, float deadzone, float sensitivity, bool invX, bool invY) {
    float x = static_cast<float>(sx) / 32767.0f;
    float y = static_cast<float>(sy) / 32767.0f;
    const float mag = std::sqrt(x * x + y * y);
    if (mag < deadzone || mag < 1e-5f) {
        sx = 0;
        sy = 0;
        return;
    }
    const float norm = std::min(1.0f, (mag - deadzone) / std::max(0.01f, 1.0f - deadzone));
    const float scale = (norm / mag) * sensitivity;
    x = std::clamp(x * scale * (invX ? -1.0f : 1.0f), -1.0f, 1.0f);
    y = std::clamp(y * scale * (invY ? -1.0f : 1.0f), -1.0f, 1.0f);
    sx = static_cast<SHORT>(x * 32767.0f);
    sy = static_cast<SHORT>(y * 32767.0f);
}

// v15 local co-op: each copy plays with its own controller (the first copy pad 1, the second pad 2); the
// other pads look unplugged to it. -1 = none.
int PadFor(DWORD index) {
    if (!core::PluginMain::Instance().GetConfig().coop_local) return int(index);
    return index == 0 ? core::instance::Index() : -1;
}

// v43: asking for a controller that isn't there makes Windows look for one, which now and then takes milliseconds, and the game asks
// for all four every picture. An empty place is asked again once a second.
DWORD ReadPad(PFN_XInputGetState orig, int real, XINPUT_STATE* st) {
    static ULONGLONG s_again[XUSER_MAX_COUNT] = {};
    if (real < 0 || real >= int(XUSER_MAX_COUNT)) return orig(DWORD(real), st);
    const ULONGLONG now = GetTickCount64();
    if (now < s_again[real]) return ERROR_DEVICE_NOT_CONNECTED;
    const DWORD res = orig(DWORD(real), st);
    s_again[real] = res == ERROR_DEVICE_NOT_CONNECTED ? now + 1000 + 130 * ULONGLONG(real) : 0;
    return res;
}

DWORD WINAPI Hooked_XInputGetState(DWORD dwUserIndex, XINPUT_STATE* pState) {
    auto orig = reinterpret_cast<PFN_XInputGetState>(g_orig_xinput_get_state);
    if (!orig) return ERROR_DEVICE_NOT_CONNECTED;
    const int real = PadFor(dwUserIndex);
    DWORD res = ERROR_DEVICE_NOT_CONNECTED;
    WORD test = 0;
    if (real < 0) {
        // v77: the developer checks press buttons without a pad plugged in too, through everything a real one goes through.
        if (dwUserIndex != 0 || !pState || !menu::TestPad(test)) return ERROR_DEVICE_NOT_CONNECTED;
        static DWORD packet = 0;
        static WORD was = 0;
        if (test != was || menu::TestStick()) { was = test; ++packet; }
        *pState = {};
        pState->dwPacketNumber = packet;
        pState->Gamepad.wButtons = test; pState->Gamepad.sThumbLY = menu::TestStick();
        res = ERROR_SUCCESS;
    } else {
        res = ReadPad(orig, real, pState);
        if (dwUserIndex == 0 && pState && menu::TestPad(test)) {   // v17: the menu tour's controller check
            const DWORD packet = pState->dwPacketNumber;
            *pState = {};
            pState->dwPacketNumber = packet + 1 + test + (menu::TestStick() ? GetTickCount() : 0);
            pState->Gamepad.wButtons = test; pState->Gamepad.sThumbLY = menu::TestStick();
            res = ERROR_SUCCESS;
        }
    }
    if (res == ERROR_SUCCESS && pState) {
        const auto& cfg = core::PluginMain::Instance().GetConfig();
        auto& im = InputManager::Instance();
        im.FeedGamepad(dwUserIndex, pState->Gamepad.wButtons);
        if (dwUserIndex == 0) menu::FeedPad(pState->Gamepad.wButtons);
        if (dwUserIndex == 0) menu::FeedStick(pState->Gamepad.sThumbLY, pState->Gamepad.sThumbLX);
        if (dwUserIndex == 0) gameplay::travel::FeedPad(pState->Gamepad.wButtons);
        if (dwUserIndex == 0) gameplay::moves::OnPad(pState->Gamepad);
        const bool blocked = im.ShouldBlockGamepad();
        ControllerHooks::ProcessXInputState(*pState, cfg, blocked);
        if (!blocked) {
            if (dwUserIndex == 0) gameplay::GameplayQol::Instance().FilterPad(pState->Gamepad.wButtons);
            // B that opened / closed the Mod Options window never reaches the game's own menus.
            if (menu::SwallowPad()) pState->Gamepad.wButtons &= ~(XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START);
            if (dwUserIndex == 0) pState->Gamepad.wButtons &= ~(gameplay::travel::HiddenPadButtons() | gameplay::moves::HiddenPadButtons());
            // v17.2 Adventure: LT is lock-on and RT guard; the game would walk back / run forward with them.
            if (dwUserIndex == 0 && (gameplay::adventure::On() || shooter::HidesTriggers() || night::HidesTriggers())) pState->Gamepad.bLeftTrigger = pState->Gamepad.bRightTrigger = 0;
        }
        if (dwUserIndex == 0 && menu::OwnsInput()) pState->Gamepad = {};   // the way into a level has it all
    }
    return res;
}

} // namespace

bool ControllerHooks::PollRawPad(XINPUT_STATE& st) {
    if (WORD test = 0; menu::TestPad(test)) { st = {}; st.Gamepad.wButtons = test; st.Gamepad.sThumbLY = menu::TestStick(); return true; }   // (only in a developer check)
    auto orig = reinterpret_cast<PFN_XInputGetState>(g_orig_xinput_get_state);
    const int real = PadFor(0);
    return orig && real >= 0 && ReadPad(orig, real, &st) == ERROR_SUCCESS;
}

namespace {

DWORD WINAPI Hooked_XInputSetState(DWORD dwUserIndex, XINPUT_VIBRATION* pVibration) {
    auto orig = reinterpret_cast<PFN_XInputSetState>(g_orig_xinput_set_state);
    if (!orig) return ERROR_DEVICE_NOT_CONNECTED;
    if (pVibration) {
        XINPUT_VIBRATION copy = *pVibration;
        ControllerHooks::ProcessXInputVibration(copy, core::PluginMain::Instance().GetConfig());
        const int real = PadFor(dwUserIndex);
        return real < 0 ? ERROR_DEVICE_NOT_CONNECTED : orig(DWORD(real), &copy);
    }
    const int realPad = PadFor(dwUserIndex);
    return realPad < 0 ? ERROR_DEVICE_NOT_CONNECTED : orig(DWORD(realPad), pVibration);
}

// DirectInput8 vtable wrapper (IDirectInput8A::CreateDevice at vtable[3], IDirectInputDevice8A::GetDeviceState at vtable[9])
using PFN_DirectInput8Create = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
using PFN_DI8_CreateDevice = HRESULT(STDMETHODCALLTYPE*)(void* self, REFGUID, void** ppDev, LPUNKNOWN);
using PFN_DIDev_GetDeviceState = HRESULT(STDMETHODCALLTYPE*)(void* self, DWORD cbData, LPVOID lpvData);
using PFN_DIDev_GetDeviceData = HRESULT(STDMETHODCALLTYPE*)(void* self, DWORD cbObj, void* rgdod, DWORD* inOut, DWORD flags);

// GUID_SysKeyboard {6F1D2B61-D5A0-11CF-BFC7-444553540000}
constexpr GUID kSysKeyboard = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
constexpr DWORD kDikEscape = 0x01, kDikPause = 0xC5;
void* volatile g_kb_device = nullptr;
uintptr_t g_orig_didev_get_data = 0;

// Buffered keyboard reads: drop Esc while the Mod Options window owns it.
HRESULT STDMETHODCALLTYPE Hooked_DIDev_GetDeviceData(void* self, DWORD cbObj, void* rgdod, DWORD* inOut, DWORD flags) {
    auto orig = reinterpret_cast<PFN_DIDev_GetDeviceData>(g_orig_didev_get_data);
    const HRESULT hr = orig(self, cbObj, rgdod, inOut, flags);
    if (FAILED(hr) || !rgdod || !inOut || self != g_kb_device || cbObj < 8) return hr;
    auto* base = static_cast<uint8_t*>(rgdod);
    DWORD w = 0;
    for (DWORD r = 0; r < *inOut; ++r) {
        uint8_t* e = base + size_t(r) * cbObj;
        DWORD ofs = 0;
        std::memcpy(&ofs, e, 4);
        if ((ofs == kDikEscape || ofs == kDikPause) && menu::SwallowKeys()) continue;
        if (menu::OwnsInput()) continue;
        if (ofs < 256 && gameplay::travel::KeyHidden(static_cast<uint8_t>(ofs))) continue;
        if (w != r) std::memmove(base + size_t(w) * cbObj, e, cbObj);
        ++w;
    }
    *inOut = w;
    return hr;
}

uintptr_t g_orig_di8_create = 0;
uintptr_t g_orig_di8_create_device = 0;
uintptr_t g_orig_didev_get_state = 0;

bool g_deviceSeen = false;   // v37: the game's keyboard reads come through here
HRESULT STDMETHODCALLTYPE Hooked_DIDev_GetDeviceState(void* self, DWORD cbData, LPVOID lpvData) {
    auto orig = reinterpret_cast<PFN_DIDev_GetDeviceState>(g_orig_didev_get_state);
    const HRESULT hr = orig(self, cbData, lpvData);
    if (SUCCEEDED(hr) && lpvData) {
        const auto& cfg = core::PluginMain::Instance().GetConfig();
        const bool overlayOpen = InputManager::Instance().IsOverlayOpen();
        if (cbData == 256) {
            g_deviceSeen = true;
            menu::FeedKeys(static_cast<uint8_t*>(lpvData));   // v36: as the game would see it
            gameplay::travel::FeedKeys(static_cast<uint8_t*>(lpvData));
            ControllerHooks::ProcessKeyboardState(static_cast<uint8_t*>(lpvData), cfg, overlayOpen);
            if (menu::SwallowKeys()) static_cast<uint8_t*>(lpvData)[kDikEscape] = static_cast<uint8_t*>(lpvData)[kDikPause] = 0;
            if (menu::OwnsInput()) std::memset(lpvData, 0, cbData);
            for (int k = 1; k < 256; ++k)
                if (gameplay::travel::KeyHidden(static_cast<uint8_t>(k))) static_cast<uint8_t*>(lpvData)[k] = 0;
        } else if (cbData == 16 || cbData == 20) {
            // DIMOUSESTATE / DIMOUSESTATE2 begin with LONG lX, lY, lZ
            auto* axes = static_cast<LONG*>(lpvData);
            if (overlayOpen) {
                std::memset(lpvData, 0, cbData);
            } else if (cfg.controls_enabled && !shooter::Active() && !gameplay::CameraHasMouse() && std::fabs(cfg.mouse_sensitivity - 1.0f) > 0.01f) {
                axes[0] = static_cast<LONG>(static_cast<float>(axes[0]) * cfg.mouse_sensitivity);
                axes[1] = static_cast<LONG>(static_cast<float>(axes[1]) * cfg.mouse_sensitivity);
            }
        }
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE Hooked_DI8_CreateDevice(void* self, REFGUID rguid, void** ppDev, LPUNKNOWN pUnk) {
    auto orig = reinterpret_cast<PFN_DI8_CreateDevice>(g_orig_di8_create_device);
    const HRESULT hr = orig(self, rguid, ppDev, pUnk);
    if (SUCCEEDED(hr) && ppDev && *ppDev && IsEqualGUID(rguid, kSysKeyboard)) g_kb_device = *ppDev;
    if (SUCCEEDED(hr) && ppDev && *ppDev && g_orig_didev_get_data == 0) {
        void** vtbl = *reinterpret_cast<void***>(*ppDev);
        hooks::HookManager::Instance().InstallVtableHook(
            "dinput_get_device_data",
            "controls",
            vtbl,
            10,
            reinterpret_cast<uintptr_t>(&Hooked_DIDev_GetDeviceData),
            &g_orig_didev_get_data);
    }
    if (SUCCEEDED(hr) && ppDev && *ppDev && g_orig_didev_get_state == 0) {
        void** vtbl = *reinterpret_cast<void***>(*ppDev);
        hooks::HookManager::Instance().InstallVtableHook(
            "dinput_get_device_state",
            "controls",
            vtbl,
            9,
            reinterpret_cast<uintptr_t>(&Hooked_DIDev_GetDeviceState),
            &g_orig_didev_get_state);
    }
    return hr;
}

HRESULT WINAPI Hooked_DirectInput8Create(HINSTANCE hinst, DWORD dwVersion, REFIID riidltf, LPVOID* ppvOut, LPUNKNOWN punkOuter) {
    auto orig = reinterpret_cast<PFN_DirectInput8Create>(g_orig_di8_create);
    const HRESULT hr = orig(hinst, dwVersion, riidltf, ppvOut, punkOuter);
    if (SUCCEEDED(hr) && ppvOut && *ppvOut && g_orig_di8_create_device == 0) {
        void** vtbl = *reinterpret_cast<void***>(*ppvOut);
        hooks::HookManager::Instance().InstallVtableHook(
            "dinput_create_device",
            "controls",
            vtbl,
            3,
            reinterpret_cast<uintptr_t>(&Hooked_DI8_CreateDevice),
            &g_orig_di8_create_device);
    }
    return hr;
}

} // namespace

bool DeviceHookLive() { return g_deviceSeen; }

void ControllerHooks::ProcessXInputState(XINPUT_STATE& state, const core::ModConfig& cfg, bool overlay_open) {
    if (overlay_open) {
        state.Gamepad = XINPUT_GAMEPAD{};
        return;
    }
    if (!cfg.controls_enabled) return;

    ApplyRadialDeadzone(
        state.Gamepad.sThumbLX, state.Gamepad.sThumbLY,
        cfg.left_stick_deadzone, 1.0f, false, false);
    ApplyRadialDeadzone(
        state.Gamepad.sThumbRX, state.Gamepad.sThumbRY,
        cfg.right_stick_deadzone, cfg.right_stick_sensitivity,
        cfg.invert_camera_x, cfg.invert_camera_y);

    if (!cfg.gamepad_button_remaps.empty()) {
        const WORD origBtns = state.Gamepad.wButtons;
        WORD newBtns = origBtns;
        for (const auto& [src, dst] : cfg.gamepad_button_remaps) {
            if (origBtns & src) newBtns |= dst;
            else newBtns &= ~dst;
        }
        state.Gamepad.wButtons = newBtns;
    }
}

void ControllerHooks::ProcessXInputVibration(XINPUT_VIBRATION& vib, const core::ModConfig& cfg) {
    if (!cfg.controls_enabled) return;
    const float scale = std::clamp(cfg.rumble_scale, 0.0f, 1.0f);
    vib.wLeftMotorSpeed = static_cast<WORD>(static_cast<float>(vib.wLeftMotorSpeed) * scale);
    vib.wRightMotorSpeed = static_cast<WORD>(static_cast<float>(vib.wRightMotorSpeed) * scale);
}

void ControllerHooks::ProcessKeyboardState(uint8_t keys[256], const core::ModConfig& cfg, bool overlay_open) {
    if (overlay_open) {
        std::memset(keys, 0, 256);
        return;
    }
    if (!cfg.controls_enabled || cfg.key_remaps.empty()) return;

    uint8_t copy[256];
    std::memcpy(copy, keys, 256);
    for (const auto& [src, dst] : cfg.key_remaps) {
        if (src >= 0 && src < 256 && dst >= 0 && dst < 256) {
            keys[dst] = copy[src];
        }
    }
}

bool ControllerHooks::Install(uintptr_t game_module_base) {
    auto& hm = hooks::HookManager::Instance();
    bool ok1 = hm.InstallIatOrdinalHook(
        "xinput_get_state",
        "controls",
        game_module_base,
        "XINPUT1_3.dll",
        2,
        reinterpret_cast<uintptr_t>(&Hooked_XInputGetState),
        &g_orig_xinput_get_state);

    bool ok2 = hm.InstallIatOrdinalHook(
        "xinput_set_state",
        "controls",
        game_module_base,
        "XINPUT1_3.dll",
        3,
        reinterpret_cast<uintptr_t>(&Hooked_XInputSetState),
        &g_orig_xinput_set_state);

    bool ok3 = hm.InstallIatHook(
        "dinput8_create",
        "controls",
        game_module_base,
        "DINPUT8.dll",
        "DirectInput8Create",
        reinterpret_cast<uintptr_t>(&Hooked_DirectInput8Create),
        &g_orig_di8_create);

    diagnostics::Logger::Instance().Log(
        diagnostics::LogLevel::Info,
        "controls",
        "Input IAT hooks: XInputGetState=%d XInputSetState=%d DirectInput8Create=%d",
        ok1 ? 1 : 0, ok2 ? 1 : 0, ok3 ? 1 : 0);
    return ok1 || ok2 || ok3;
}

} // namespace scit::input
