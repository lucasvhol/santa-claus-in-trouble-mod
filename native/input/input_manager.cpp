#include "display/display_manager.hpp"
#include "input/input_manager.hpp"
#include "core/plugin_main.hpp"
#include "menu/native_menu.hpp"
#include "gameplay/travel.hpp"
#include "diagnostics/logger.hpp"

#include <windowsx.h>
#include <xinput.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace scit::input {

namespace {

constexpr ULONGLONG kPadRepeatDelayMs = 380;
constexpr ULONGLONG kPadRepeatRateMs = 95;
constexpr WORD kPadNavMask = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN |
                             XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT;
constexpr WORD kPadChord = XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START;

} // namespace

InputManager& InputManager::Instance() {
    static InputManager inst;
    return inst;
}

UINT InputManager::ParseHotkeyName(const std::string& name) {
    std::string up = name;
    std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    if (up.size() >= 2 && up[0] == 'F') {
        const int n = std::atoi(up.c_str() + 1);
        if (n >= 1 && n <= 12) return static_cast<UINT>(VK_F1 + n - 1);
    }
    if (up == "INSERT") return VK_INSERT;
    if (up == "HOME") return VK_HOME;
    if (up == "END") return VK_END;
    if (up == "PAUSE") return VK_PAUSE;
    if (up == "BACKSPACE") return VK_BACK;
    if (up.size() == 1 && std::isalnum(static_cast<unsigned char>(up[0]))) return static_cast<UINT>(up[0]);
    return VK_F10;
}

const char* InputManager::HotkeyDisplayName(UINT vk) {
    static const char* kF[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
    if (vk >= VK_F1 && vk <= VK_F12) return kF[vk - VK_F1];
    switch (vk) {
    case VK_INSERT: return "Insert";
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PAUSE: return "Pause";
    case VK_BACK: return "Backspace";
    default: break;
    }
    static char single[2]{};
    single[0] = static_cast<char>(vk);
    return single;
}

void InputManager::AttachWindow(HWND hwnd, const std::string& hotkey_name, bool start_open) {
    if (!hwnd) return;
    if (hwnd_ == hwnd && orig_wndproc_) return;
    DetachWindow();

    hwnd_ = hwnd;
    hotkey_vk_ = ParseHotkeyName(hotkey_name);
    overlay_open_ = start_open;
    orig_wndproc_ = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProcHook)));
}

void InputManager::DetachWindow() {
    if (hwnd_ && orig_wndproc_ && IsWindow(hwnd_)) {
        SetWindowLongPtrW(hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(orig_wndproc_));
    }
    hwnd_ = nullptr;
    orig_wndproc_ = nullptr;
}

void InputManager::SetOverlayOpen(bool open) {
    if (overlay_open_ == open) return;
    overlay_open_ = open;
    diagnostics::Logger::Instance().Log(
        diagnostics::LogLevel::Info, "input", "Overlay toggled -> %s", overlay_open_ ? "OPEN" : "CLOSED");
    {
        std::lock_guard<std::mutex> lock(mutex_);
        // Drop anything queued so a stale click/keypress doesn't fire on reopen.
        const InputState keep = state_;
        state_ = InputState{};
        state_.mouse_x = keep.mouse_x;
        state_.mouse_y = keep.mouse_y;
        state_.client_w = keep.client_w;
        state_.client_h = keep.client_h;
        state_.app_focused = keep.app_focused;
        // Buttons that were used in the menu must not leak into the game.
        pad_block_until_release_ = true;
    }
    if (hwnd_ && orig_wndproc_) {
        // Send synthetic key-up for common movement keys to prevent stuck movement
        static constexpr WPARAM kMoveKeys[] = {
            VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT,
            static_cast<WPARAM>('W'), static_cast<WPARAM>('A'),
            static_cast<WPARAM>('S'), static_cast<WPARAM>('D'),
            VK_SPACE
        };
        for (WPARAM vk : kMoveKeys) {
            CallWindowProcW(orig_wndproc_, hwnd_, WM_KEYUP, vk, 0);
        }
        // The overlay draws its own cursor (works in exclusive fullscreen too);
        // ask Windows to re-evaluate the OS cursor now.
        POINT pt{};
        if (GetCursorPos(&pt)) SetCursorPos(pt.x, pt.y);
    }
}

void InputManager::ToggleOverlay() {
    SetOverlayOpen(!overlay_open_);
}

bool InputManager::IsGameForeground() const {
    if (!hwnd_) return true; // harness / unknown: don't block
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    return fg == hwnd_ || GetAncestor(fg, GA_ROOTOWNER) == GetAncestor(hwnd_, GA_ROOTOWNER);
}

void InputManager::PollHotkeyAsync() {
    // The native "Mod Options" window replaces the settings overlay when it is available.
    if (menu::Available() && !overlay_open_) return;
    static bool was_down = false;
    const bool is_down = (GetAsyncKeyState(static_cast<int>(hotkey_vk_)) & 0x8000) != 0;
    // Only react while the game is the active window, so pressing F10 in
    // another app doesn't open the menu behind your back.
    if (is_down && !was_down && IsGameForeground()) {
        ToggleOverlay();
    }
    was_down = is_down;
}

void InputManager::FeedGamepad(DWORD user_index, WORD buttons) {
    if (user_index >= 4) return;
    bool toggle = false;
    bool close = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const WORD prev = pad_prev_[user_index];
        const WORD pressed = static_cast<WORD>(buttons & ~prev);
        pad_prev_[user_index] = buttons;

        if (buttons == 0) pad_block_until_release_ = false;

        // Back + Start together toggles the menu from any pad.
        if ((buttons & kPadChord) == kPadChord && (pressed & kPadChord) != 0 && (!menu::Available() || overlay_open_)) {
            toggle = true;
        } else if (overlay_open_) {
            const ULONGLONG now = GetTickCount64();
            WORD nav = static_cast<WORD>(pressed & kPadNavMask);
            if (nav) {
                pad_repeat_at_[user_index] = now + kPadRepeatDelayMs;
            } else if ((buttons & kPadNavMask) && now >= pad_repeat_at_[user_index]) {
                nav = static_cast<WORD>(buttons & kPadNavMask);
                pad_repeat_at_[user_index] = now + kPadRepeatRateMs;
            }
            bool any = false;
            if (nav & XINPUT_GAMEPAD_DPAD_UP) { ++state_.key_up; any = true; }
            if (nav & XINPUT_GAMEPAD_DPAD_DOWN) { ++state_.key_down; any = true; }
            if (nav & XINPUT_GAMEPAD_DPAD_LEFT) { ++state_.key_left; any = true; }
            if (nav & XINPUT_GAMEPAD_DPAD_RIGHT) { ++state_.key_right; any = true; }
            if (pressed & XINPUT_GAMEPAD_A) { ++state_.key_enter; any = true; }
            if (pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) { ++state_.key_tab_next; any = true; }
            if (pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) { ++state_.key_tab_prev; any = true; }
            if (pressed & XINPUT_GAMEPAD_B) close = true;
            if (any) state_.from_gamepad = true;
        }
    }
    if (toggle) ToggleOverlay();
    else if (close) SetOverlayOpen(false);
}

InputState InputManager::ConsumeFrameInput() {
    std::lock_guard<std::mutex> lock(mutex_);
    InputState copy = state_;
    state_.mouse_clicked = false;
    state_.mouse_moved = false;
    state_.wheel_steps = 0;
    state_.key_up = 0;
    state_.key_down = 0;
    state_.key_left = 0;
    state_.key_right = 0;
    state_.key_enter = 0;
    state_.key_tab_next = 0;
    state_.key_tab_prev = 0;
    return copy;
}

LRESULT CALLBACK InputManager::WndProcHook(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if(msg==WM_MOUSEWHEEL && menu::IsOpen())menu::SliderWheel(GET_WHEEL_DELTA_WPARAM(wParam)/WHEEL_DELTA);
    auto& self = Instance();

    if (msg == WM_ACTIVATEAPP || msg == WM_KILLFOCUS || msg == WM_SETFOCUS) {
        std::lock_guard<std::mutex> lock(self.mutex_);
        if (msg == WM_ACTIVATEAPP) self.state_.app_focused = (wParam != FALSE);
        else self.state_.app_focused = (msg == WM_SETFOCUS);
    }
    // Present may stop entirely while the app is inactive.
    if (msg == WM_KILLFOCUS || (msg == WM_ACTIVATEAPP && !wParam) ||
        (msg == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE) ||
        (msg == WM_SIZE && wParam == SIZE_MINIMIZED)) {
        display::DisplayManager::Instance().UpdateCursorConfinement(hwnd, false, true);
        if (GetCapture() == hwnd) ReleaseCapture();
    }
    // v15 local co-op: two copies side by side; the one you aren't playing must not pause, so it never
    // hears that it lost focus (its partner Santa keeps moving, its network keeps up).
    if (core::PluginMain::Instance().GetConfig().coop_local &&
        ((msg == WM_ACTIVATEAPP && wParam == FALSE) || msg == WM_KILLFOCUS || (msg == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE))) {
        return 0;
    }

    if ((msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR) && wParam == VK_ESCAPE && (menu::SwallowKeys() || gameplay::travel::KeyHidden(0x01))) {
        return 0;   // Esc belongs to the Mod Options window (or closed it and is still held)
    }
    if ((msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR) && menu::OwnsInput() && wParam != self.hotkey_vk_) return 0;   // every key is the way into a level's

    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYUP) && wParam == self.hotkey_vk_ && !menu::Available()) {
        // Swallow hotkey messages so Windows doesn't activate the system menu on F10;
        // actual toggle is handled once per press by PollHotkeyAsync().
        return 0;
    }

    if (self.overlay_open_) {
        bool close = false;
        bool handled = true;
        {
            std::lock_guard<std::mutex> lock(self.mutex_);
            auto& s = self.state_;
            auto updateMouse = [&]() {
                s.mouse_x = GET_X_LPARAM(lParam);
                s.mouse_y = GET_Y_LPARAM(lParam);
                RECT rc{};
                if (GetClientRect(hwnd, &rc)) {
                    s.client_w = rc.right - rc.left;
                    s.client_h = rc.bottom - rc.top;
                }
            };
            switch (msg) {
            case WM_SETCURSOR:
                if (LOWORD(lParam) == HTCLIENT) {
                    SetCursor(nullptr); // overlay renders its own cursor
                    return TRUE;
                }
                handled = false;
                break;
            case WM_MOUSEMOVE:
                updateMouse();
                s.mouse_moved = true;
                break;
            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                updateMouse();
                s.mouse_down = true;
                s.mouse_clicked = true;
                s.mouse_moved = true;
                break;
            case WM_LBUTTONUP:
                s.mouse_down = false;
                break;
            case WM_MOUSEWHEEL:
                s.wheel_steps += GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
                break;
            case WM_KEYDOWN:
                s.from_gamepad = false;
                switch (wParam) {
                case VK_UP: ++s.key_up; break;
                case VK_DOWN: ++s.key_down; break;
                case VK_LEFT: ++s.key_left; break;
                case VK_RIGHT: ++s.key_right; break;
                case VK_RETURN:
                case VK_SPACE: ++s.key_enter; break;
                case VK_TAB:
                    if (GetKeyState(VK_SHIFT) & 0x8000) ++s.key_tab_prev;
                    else ++s.key_tab_next;
                    break;
                case VK_NEXT: ++s.key_tab_next; break;
                case VK_PRIOR: ++s.key_tab_prev; break;
                case VK_ESCAPE: close = true; break;
                default: break;
                }
                break;
            case WM_KEYUP:
            case WM_CHAR:
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP:
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP:
            case WM_MOUSEHWHEEL:
                break;
            default:
                handled = false;
                break;
            }
        }
        if (close) self.SetOverlayOpen(false);
        if (handled) return 0;
    }

    return CallWindowProcW(self.orig_wndproc_, hwnd, msg, wParam, lParam);
}

} // namespace scit::input
