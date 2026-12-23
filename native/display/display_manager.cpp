#include "core/instance.hpp"
#include "display/display_manager.hpp"
#include "diagnostics/logger.hpp"

#include <algorithm>
#include <set>
#include <mutex>

namespace scit::display {

namespace {

std::string WideToUtf8(const wchar_t* w) {
    if (!w || !*w) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(static_cast<size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), len - 1, nullptr, nullptr);
    return out;
}

BOOL CALLBACK EnumMonitorProc(HMONITOR hMon, HDC, LPRECT, LPARAM lParam) {
    auto* list = reinterpret_cast<std::vector<MonitorInfo>*>(lParam);
    MONITORINFOEXW mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(hMon, &mi)) return TRUE;

    MonitorInfo info;
    info.index = static_cast<int>(list->size());
    info.device_name = WideToUtf8(mi.szDevice);
    info.bounds = mi.rcMonitor;
    info.work_area = mi.rcWork;
    info.is_primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;

    DEVMODEW cur{};
    cur.dmSize = sizeof(cur);
    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &cur)) {
        info.current_width = static_cast<int>(cur.dmPelsWidth);
        info.current_height = static_cast<int>(cur.dmPelsHeight);
        info.current_refresh_hz = static_cast<int>(cur.dmDisplayFrequency);
    }

    std::set<int> rates;
    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsW(mi.szDevice, i, &dm); ++i) {
        if (dm.dmDisplayFrequency > 1) {
            rates.insert(static_cast<int>(dm.dmDisplayFrequency));
        }
    }
    info.supported_refresh_rates.assign(rates.begin(), rates.end());
    list->push_back(std::move(info));
    return TRUE;
}

} // namespace

DisplayManager& DisplayManager::Instance() {
    static DisplayManager inst;
    return inst;
}

void DisplayManager::RefreshMonitors() {
    monitors_.clear();
    EnumDisplayMonitors(nullptr, nullptr, EnumMonitorProc, reinterpret_cast<LPARAM>(&monitors_));
}

void DisplayManager::ApplyDpiAwareness(const core::ModConfig& cfg) {
    if (!cfg.high_dpi_aware) return;
    using SetDpiCtxFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (!u32) return;
    auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(u32, "SetProcessDpiAwarenessContext"));
    if (fn) {
        fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
}

int DisplayManager::SelectCompatibleRefreshRate(int monitor_idx, int /*width*/, int /*height*/, int requested_hz) const {
    if (monitors_.empty()) return requested_hz > 0 ? requested_hz : 60;
    const int idx = std::clamp(monitor_idx, 0, static_cast<int>(monitors_.size()) - 1);
    const auto& mon = monitors_[static_cast<size_t>(idx)];
    if (requested_hz <= 0) {
        return mon.current_refresh_hz > 0 ? mon.current_refresh_hz : 60;
    }
    if (std::find(mon.supported_refresh_rates.begin(), mon.supported_refresh_rates.end(), requested_hz) !=
        mon.supported_refresh_rates.end()) {
        return requested_hz;
    }
    return mon.current_refresh_hz > 0 ? mon.current_refresh_hz : 60;
}

void DisplayManager::ApplyPresentParameters(
    D3DPRESENT_PARAMETERS* pp,
    HWND focus_hwnd,
    IDirect3D9*,
    UINT,
    const core::ModConfig& cfg) {
    if (!pp) return;
    if (monitors_.empty()) RefreshMonitors();

    if (cfg.vsync == core::VSyncMode::On) {
        pp->PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    } else if (cfg.vsync == core::VSyncMode::Off) {
        pp->PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    }

    if (cfg.window_mode == core::WindowMode::Vanilla) {
        // Back to the game's own mode after a live change: undo our window style first.
        RestoreWindowStyle();
        return;
    }

    const int monIdx = monitors_.empty() ? 0 : std::clamp(cfg.monitor_index, 0, static_cast<int>(monitors_.size()) - 1);
    const RECT monRect = monitors_.empty()
        ? RECT{0, 0, static_cast<LONG>(pp->BackBufferWidth), static_cast<LONG>(pp->BackBufferHeight)}
        : monitors_[static_cast<size_t>(monIdx)].bounds;
    const int monW = monRect.right - monRect.left;
    const int monH = monRect.bottom - monRect.top;
    // The Definitive edition's menu sets a size for a window only: Borderless is always as sharp as the screen.
    const bool sized = !core::kDefinitive || cfg.window_mode == core::WindowMode::Windowed;
    const int wantW = sized ? cfg.width : 0, wantH = sized ? cfg.height : 0;

    if (cfg.window_mode == core::WindowMode::Borderless) {
        pp->Windowed = TRUE;
        pp->FullScreen_RefreshRateInHz = 0;
        pp->BackBufferWidth = wantW > 0 ? static_cast<UINT>(wantW) : static_cast<UINT>(monW);
        pp->BackBufferHeight = wantH > 0 ? static_cast<UINT>(wantH) : static_cast<UINT>(monH);
    } else if (cfg.window_mode == core::WindowMode::Windowed) {
        pp->Windowed = TRUE;
        pp->FullScreen_RefreshRateInHz = 0;
        if (cfg.width > 0) pp->BackBufferWidth = static_cast<UINT>(cfg.width);
        if (cfg.height > 0) pp->BackBufferHeight = static_cast<UINT>(cfg.height);
    } else if (cfg.window_mode == core::WindowMode::Exclusive) {
        pp->Windowed = FALSE;
        if (wantW > 0) pp->BackBufferWidth = static_cast<UINT>(wantW);
        if (wantH > 0) pp->BackBufferHeight = static_cast<UINT>(wantH);
        pp->FullScreen_RefreshRateInHz = static_cast<UINT>(
            SelectCompatibleRefreshRate(monIdx, static_cast<int>(pp->BackBufferWidth), static_cast<int>(pp->BackBufferHeight), cfg.refresh_rate));
    }

    HWND target = pp->hDeviceWindow ? pp->hDeviceWindow : focus_hwnd;
    if (target) {
        ApplyWindowStyleForMode(target, cfg);
    }
}

void DisplayManager::ApplyWindowStyleForMode(HWND hwnd, const core::ModConfig& cfg) {
    if (!hwnd || cfg.window_mode == core::WindowMode::Vanilla) return;
    if (monitors_.empty()) RefreshMonitors();

    // The game waits for activation before presenting its title. Only the initial
    // window setup may activate it. Resets must leave the foreground app alone.
    const bool firstWindow = !saved_.valid || saved_.hwnd != hwnd;
    if (firstWindow) {
        saved_.valid = true;
        saved_.hwnd = hwnd;
        saved_.style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        saved_.ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        GetWindowRect(hwnd, &saved_.rect);
    }

    const int monIdx = monitors_.empty() ? 0 : std::clamp(cfg.monitor_index, 0, static_cast<int>(monitors_.size()) - 1);
    const RECT monRect = monitors_.empty() ? RECT{0, 0, 1920, 1080} : monitors_[static_cast<size_t>(monIdx)].bounds;
    const int monW = monRect.right - monRect.left;
    const int monH = monRect.bottom - monRect.top;

    // A window that was fullscreen until now lies over every other program's, and HWND_TOP leaves it so. (HWND_NOTOPMOST alone would
    // not bring a new window to the front.)
    if (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (cfg.window_mode == core::WindowMode::Borderless) {
        LONG_PTR style = saved_.style;
        style &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
        style |= WS_POPUP;
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);

        LONG_PTR ex = saved_.ex_style;
        ex &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);

        SetWindowPos(
            hwnd,
            firstWindow ? HWND_TOP : HWND_NOTOPMOST,
            monRect.left,
            monRect.top,
            monW,
            monH,
            SWP_FRAMECHANGED | SWP_NOOWNERZORDER | (firstWindow ? 0 : SWP_NOACTIVATE) | (IsIconic(hwnd) ? 0 : SWP_SHOWWINDOW));
    } else if (cfg.window_mode == core::WindowMode::Windowed) {
        LONG_PTR style = (saved_.style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW;
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        int w = cfg.width > 0 ? cfg.width : 1280;
        int h = cfg.height > 0 ? cfg.height : 720;
        if (cfg.coop_local) {   // v15: two copies side by side, each half the screen wide, 16:9
            w = monW / 2 - 16;
            h = w * 9 / 16;
        }
        RECT r{0, 0, w, h};
        AdjustWindowRectEx(&r, static_cast<DWORD>(style), FALSE, static_cast<DWORD>(saved_.ex_style));
        int x = monRect.left + (monW - (r.right - r.left)) / 2;
        int y = monRect.top + (monH - (r.bottom - r.top)) / 2;
        if (cfg.coop_local) x = monRect.left + (core::instance::Index() ? monW / 2 : 0) + (monW / 2 - (r.right - r.left)) / 2;
        SetWindowPos(
            hwnd,
            HWND_TOP,
            x,
            y,
            r.right - r.left,
            r.bottom - r.top,
            SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
    }
}

void DisplayManager::RestoreWindowStyle() {
    if (!saved_.valid || !IsWindow(saved_.hwnd)) return;
    SetWindowLongPtrW(saved_.hwnd, GWL_STYLE, saved_.style);
    SetWindowLongPtrW(saved_.hwnd, GWL_EXSTYLE, saved_.ex_style);
    SetWindowPos(
        saved_.hwnd,
        nullptr,
        saved_.rect.left,
        saved_.rect.top,
        saved_.rect.right - saved_.rect.left,
        saved_.rect.bottom - saved_.rect.top,
        SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
    saved_.valid = false;
}

// v46: Windows is only asked when something changed. ClipCursor waits for every other program that is busy with windows or the
// mouse; asked for every picture, it could hold the game up.
void DisplayManager::UpdateCursorConfinement(HWND hwnd, bool confine, bool overlay_open) {
    static std::recursive_mutex cursorMutex;
    std::lock_guard<std::recursive_mutex> lock(cursorMutex);
    static bool s_held = false;
    static RECT s_want{}, s_got{};
    static ULONGLONG s_checked = 0;
    if (!confine || overlay_open || !hwnd || IsIconic(hwnd) || GetForegroundWindow() != hwnd) {
        if (s_held) ClipCursor(nullptr);
        s_held = false;
        return;
    }
    RECT r{};
    if (!GetClientRect(hwnd, &r)) return;
    ClientToScreen(hwnd, reinterpret_cast<POINT*>(&r.left));
    ClientToScreen(hwnd, reinterpret_cast<POINT*>(&r.right));
    bool set = !s_held || !EqualRect(&r, &s_want);
    const ULONGLONG now = GetTickCount64();
    if (!set && now - s_checked >= 500) {   // another program can have let it go
        s_checked = now;
        RECT is{};
        set = GetClipCursor(&is) && !EqualRect(&is, &s_got);
    }
    if (!set) return;
    s_held = ClipCursor(&r) != 0;
    s_want = r;
    s_checked = now;
    if (!GetClipCursor(&s_got)) s_got = r;   // Windows cuts it to the screens
}

} // namespace scit::display
