#include "rendering/world_camera.hpp"
#include "gameplay/first_person.hpp"
#include "rendering/partner_santa.hpp"
#include "rendering/foot_fit.hpp"
#include "rendering/creature_skin.hpp"
#include "rendering/suit.hpp"
#include "rendering/backdrop.hpp"
#include "menu/menu_tour.hpp"
#include "rendering/hud_icons.hpp"
#include "rendering/banners.hpp"
#include "rendering/logos.hpp"
#include "gameplay/collectibles.hpp"
#include "gameplay/heroes.hpp"
#include "proxy/d3d9_wrappers.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/coop.hpp"
#include "core/score_guard.hpp"
#include "gameplay/random_chapter.hpp"
#include "input/input_manager.hpp"
#include "menu/native_menu.hpp"
#include "overlay/overlay_renderer.hpp"
#include "performance/frame_limiter.hpp"
#include "performance/hitches.hpp"
#include "performance/watchdog.hpp"
#include "rendering/render_manager.hpp"
#include "rendering/shader_ahead.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "shooter/viewmodel.hpp"

#include <algorithm>

namespace scit::proxy {

namespace {

double NowMs() {
    static const double s_toMs = [] { LARGE_INTEGER f{}; QueryPerformanceFrequency(&f); return 1000.0 / double(f.QuadPart); }();
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) * s_toMs;
}

// v43: the refresh rate of the screen the game is on, for the limiter.
void NoteScreen(HWND window, UINT interval) {
    MONITORINFOEXW mi{};
    mi.cbSize = sizeof(mi);
    DEVMODEW dm{};
    dm.dmSize = sizeof(dm);
    const HMONITOR mon = MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY);
    const bool ok = GetMonitorInfoW(mon, &mi) && EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm);
    performance::hitches::ScreenSet(ok ? int(dm.dmDisplayFrequency) : 0, interval != D3DPRESENT_INTERVAL_IMMEDIATE);
}

} // namespace

WrappedD3D9::WrappedD3D9(IDirect3D9* real) : real_(real) {}

WrappedD3D9::~WrappedD3D9() {
    if (real_) {
        real_->Release();
        real_ = nullptr;
    }
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_IUnknown || riid == __uuidof(IDirect3D9)) {
        *ppvObj = this;
        AddRef();
        return S_OK;
    }
    return real_->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedD3D9::AddRef() {
    return ++ref_count_;
}

ULONG STDMETHODCALLTYPE WrappedD3D9::Release() {
    const ULONG c = --ref_count_;
    if (c == 0) delete this;
    return c;
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::RegisterSoftwareDevice(void* pInitializeFunction) {
    return real_->RegisterSoftwareDevice(pInitializeFunction);
}
UINT STDMETHODCALLTYPE WrappedD3D9::GetAdapterCount() { return real_->GetAdapterCount(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9::GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER9* pIdentifier) {
    return real_->GetAdapterIdentifier(Adapter, Flags, pIdentifier);
}
UINT STDMETHODCALLTYPE WrappedD3D9::GetAdapterModeCount(UINT Adapter, D3DFORMAT Format) {
    return real_->GetAdapterModeCount(Adapter, Format);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::EnumAdapterModes(UINT Adapter, D3DFORMAT Format, UINT Mode, D3DDISPLAYMODE* pMode) {
    return real_->EnumAdapterModes(Adapter, Format, Mode, pMode);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE* pMode) {
    return real_->GetAdapterDisplayMode(Adapter, pMode);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT BackBufferFormat, BOOL bWindowed) {
    return real_->CheckDeviceType(Adapter, DevType, AdapterFormat, BackBufferFormat, bWindowed);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat) {
    return real_->CheckDeviceFormat(Adapter, DevType, AdapterFormat, Usage, RType, CheckFormat);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT SurfaceFormat, BOOL Windowed, D3DMULTISAMPLE_TYPE MultiSampleType, DWORD* pQualityLevels) {
    return real_->CheckDeviceMultiSampleType(Adapter, DevType, SurfaceFormat, Windowed, MultiSampleType, pQualityLevels);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT RenderTargetFormat, D3DFORMAT DepthStencilFormat) {
    return real_->CheckDepthStencilMatch(Adapter, DevType, AdapterFormat, RenderTargetFormat, DepthStencilFormat);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::CheckDeviceFormatConversion(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT SourceFormat, D3DFORMAT TargetFormat) {
    return real_->CheckDeviceFormatConversion(Adapter, DevType, SourceFormat, TargetFormat);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9::GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS9* pCaps) {
    return real_->GetDeviceCaps(Adapter, DeviceType, pCaps);
}
HMONITOR STDMETHODCALLTYPE WrappedD3D9::GetAdapterMonitor(UINT Adapter) {
    return real_->GetAdapterMonitor(Adapter);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9::CreateDevice(
    UINT Adapter,
    D3DDEVTYPE DeviceType,
    HWND hFocusWindow,
    DWORD BehaviorFlags,
    D3DPRESENT_PARAMETERS* pPresentationParameters,
    IDirect3DDevice9** ppReturnedDeviceInterface) {
    if (!ppReturnedDeviceInterface) return E_POINTER;

    auto& plugin = core::PluginMain::Instance();
    auto& cfg = plugin.GetConfig();

    D3DPRESENT_PARAMETERS localPP{};
    if (pPresentationParameters) {
        localPP = *pPresentationParameters;
        rendering::RenderManager::Instance().ProbeCapabilities(
            real_, Adapter, DeviceType, localPP.BackBufferFormat, localPP.Windowed);
        if (plugin.IsOverlayAllowed()) {
            display::DisplayManager::Instance().ApplyPresentParameters(&localPP, hFocusWindow, real_, Adapter, cfg);
            rendering::RenderManager::Instance().ApplyGraphicsPresentParams(&localPP, cfg);
        }
    }

    IDirect3DDevice9* realDevice = nullptr;
    const HRESULT hr = real_->CreateDevice(
        Adapter,
        DeviceType,
        hFocusWindow,
        BehaviorFlags,
        pPresentationParameters ? &localPP : nullptr,
        &realDevice);

    diagnostics::Logger::Instance().Log(
        SUCCEEDED(hr) ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Error,
        "d3d9",
        "CreateDevice hr=0x%08X %ux%u windowed=%d vsync=%u",
        static_cast<unsigned>(hr),
        localPP.BackBufferWidth,
        localPP.BackBufferHeight,
        localPP.Windowed ? 1 : 0,
        localPP.PresentationInterval);

    if (FAILED(hr) || !realDevice) {
        *ppReturnedDeviceInterface = nullptr;
        return hr;
    }

    performance::watchdog::Leaving(false);
    HWND targetHwnd = localPP.hDeviceWindow ? localPP.hDeviceWindow : hFocusWindow;
    NoteScreen(targetHwnd, localPP.PresentationInterval);
    if (plugin.IsOverlayAllowed() && targetHwnd) {
        input::InputManager::Instance().AttachWindow(targetHwnd, cfg.overlay_hotkey, cfg.overlay_start_open);
    }

    if (plugin.IsOverlayAllowed()) rendering::shader_ahead::Load(realDevice, plugin.GetBaseDirectory());   // v45
    *ppReturnedDeviceInterface = new WrappedD3D9Device(realDevice, this, targetHwnd);
    return hr;
}

// ============================================================================
// WrappedD3D9Device
// ============================================================================

WrappedD3D9Device::WrappedD3D9Device(IDirect3DDevice9* real, WrappedD3D9* parent_d3d9, HWND focus_hwnd)
    : real_(real), parent_d3d9_(parent_d3d9), focus_hwnd_(focus_hwnd) {
    if (parent_d3d9_) parent_d3d9_->AddRef();
}

// v98: the game takes its graphics down first and its window after that. In between a window as large as the screen, with nothing
// behind it any more, lay over the desktop: the last picture could stay there. So the window goes first. Its messages go to
// Windows alone meanwhile: the game would answer the lost focus with parts of itself that are being taken down.
static void LeaveScreen(HWND w) {
    if (!w || !IsWindow(w) || !IsWindowVisible(w)) return;
    if (GetWindowThreadProcessId(w, nullptr) != GetCurrentThreadId()) { ShowWindowAsync(w, SW_HIDE); return; }
    const ULONGLONG from = GetTickCount64();
    const LONG_PTR own = SetWindowLongPtrA(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&DefWindowProcA));
    if (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) SetWindowPos(w, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    ShowWindow(w, SW_HIDE);
    if (own) SetWindowLongPtrA(w, GWLP_WNDPROC, own);
    const bool gone = !IsWindowVisible(w);
    Sleep(50);   // a few pictures of the desktop without it
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "d3d9", "the window %s the screen (%d ms)", gone ? "left" : "did NOT leave", int(GetTickCount64() - from));
}

WrappedD3D9Device::~WrappedD3D9Device() {
    // v98: everything the mod made is let go here. One picture left over kept the real device, and with it the screen, alive.
    auto& log = diagnostics::Logger::Instance();
    log.Log(diagnostics::LogLevel::Info, "d3d9", "the game lets go of the screen");
    performance::watchdog::Leaving(true);
    performance::watchdog::Mark("letting go of the mod's pictures");
    ClipCursor(nullptr);
    overlay::OverlayRenderer::Instance().Shutdown();
    input::InputManager::Instance().DetachWindow();
    LeaveScreen(focus_hwnd_);
    rendering::hud_icons::Release();
    rendering::banners::Release();
    rendering::logos::Release();
    rendering::suit::OnDeviceGone();
    rendering::partner_santa::OnDeviceGone();
    rendering::foot_fit::OnDeviceGone();
    gameplay::first_person::OnDeviceGone();
    shooter::view::OnDeviceGone();
    rendering::backdrop::OnDeviceGone();
    rendering::shader_ahead::Release();
    performance::watchdog::Mark("letting go of the screen device");
    if (real_) {
        const ULONG left = real_->Release();
        real_ = nullptr;
        log.Log(left ? diagnostics::LogLevel::Warn : diagnostics::LogLevel::Info, "d3d9", "the screen device is gone (%lu held on to it)", left);
    }
    if (parent_d3d9_) {
        parent_d3d9_->Release();
        parent_d3d9_ = nullptr;
    }
    performance::watchdog::Mark("after the screen device");
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::QueryInterface(REFIID riid, void** ppvObj) {
    if (!ppvObj) return E_POINTER;
    if (riid == IID_IUnknown || riid == __uuidof(IDirect3DDevice9)) {
        *ppvObj = this;
        AddRef();
        return S_OK;
    }
    return real_->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE WrappedD3D9Device::AddRef() { return ++ref_count_; }

ULONG STDMETHODCALLTYPE WrappedD3D9Device::Release() {
    const ULONG c = --ref_count_;
    if (c == 0) delete this;
    return c;
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::TestCooperativeLevel() {
    performance::watchdog::Beat();
    if (fake_not_reset_) {
        fake_not_reset_ = false;
        const HRESULT real = real_->TestCooperativeLevel();
        if (real == D3D_OK) return D3DERR_DEVICENOTRESET;   // the game now runs its own Reset path
        return real;
    }
    return real_->TestCooperativeLevel();
}
UINT STDMETHODCALLTYPE WrappedD3D9Device::GetAvailableTextureMem() { return real_->GetAvailableTextureMem(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::EvictManagedResources() { return real_->EvictManagedResources(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetDirect3D(IDirect3D9** ppD3D9) {
    if (!ppD3D9) return E_POINTER;
    if (parent_d3d9_) {
        *ppD3D9 = parent_d3d9_;
        parent_d3d9_->AddRef();
        return S_OK;
    }
    return real_->GetDirect3D(ppD3D9);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetDeviceCaps(D3DCAPS9* pCaps) { return real_->GetDeviceCaps(pCaps); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetDisplayMode(UINT iSwapChain, D3DDISPLAYMODE* pMode) { return real_->GetDisplayMode(iSwapChain, pMode); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* pParameters) { return real_->GetCreationParameters(pParameters); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface9* pCursorBitmap) { return real_->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap); }
void STDMETHODCALLTYPE WrappedD3D9Device::SetCursorPosition(int X, int Y, DWORD Flags) { real_->SetCursorPosition(X, Y, Flags); }
BOOL STDMETHODCALLTYPE WrappedD3D9Device::ShowCursor(BOOL bShow) { return real_->ShowCursor(bShow); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* pPresentationParameters, IDirect3DSwapChain9** pSwapChain) { return real_->CreateAdditionalSwapChain(pPresentationParameters, pSwapChain); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetSwapChain(UINT iSwapChain, IDirect3DSwapChain9** pSwapChain) { return real_->GetSwapChain(iSwapChain, pSwapChain); }
UINT STDMETHODCALLTYPE WrappedD3D9Device::GetNumberOfSwapChains() { return real_->GetNumberOfSwapChains(); }

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::Reset(D3DPRESENT_PARAMETERS* pPresentationParameters) {
    auto& plugin = core::PluginMain::Instance();
    auto& cfg = plugin.GetConfig();
    performance::watchdog::Mark("changing the screen");
    overlay::OverlayRenderer::Instance().OnDeviceLost();
    shooter::view::OnDeviceLost();   // v54
    rendering::backdrop::OnReset();  // v85
    rendering::hud_icons::Release();
    rendering::banners::Release();
    rendering::logos::Release();

    D3DPRESENT_PARAMETERS localPP{};
    if (pPresentationParameters) {
        localPP = *pPresentationParameters;
        if (plugin.IsOverlayAllowed()) {
            display::DisplayManager::Instance().ApplyPresentParameters(&localPP, focus_hwnd_, parent_d3d9_, 0, cfg);
            rendering::RenderManager::Instance().ApplyGraphicsPresentParams(&localPP, cfg);
        }
    }

    const HRESULT hr = real_->Reset(pPresentationParameters ? &localPP : nullptr);
    diagnostics::Logger::Instance().Log(
        SUCCEEDED(hr) ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn,
        "d3d9",
        "Reset hr=0x%08X %ux%u windowed=%d",
        static_cast<unsigned>(hr),
        localPP.BackBufferWidth,
        localPP.BackBufferHeight, int(localPP.Windowed));

    if (SUCCEEDED(hr)) {
        NoteScreen(focus_hwnd_, localPP.PresentationInterval);
        overlay::OverlayRenderer::Instance().OnDeviceReset(real_);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::Present(CONST RECT* pSourceRect, CONST RECT* pDestRect, HWND hDestWindowOverride, CONST RGNDATA* pDirtyRegion) {
    static bool s_logged_present = false;
    if (!s_logged_present) {
        s_logged_present = true;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "d3d9", "First Present() reached");
    }
    static const bool s_watched = (performance::watchdog::Start(focus_hwnd_, core::PluginMain::Instance().GetBaseDirectory()), true);
    (void)s_watched;
    performance::watchdog::Beat();
    performance::watchdog::Mark("the mod's part of the picture");
    const double t0 = NowMs();   // v43: where the time of this picture goes (the stutter record)
    static double s_end = t0;
    auto& plugin = core::PluginMain::Instance();
    if (plugin.IsOverlayAllowed()) {
        input::InputManager::Instance().PollHotkeyAsync();
        auto& cfg = plugin.GetConfig();
        const bool open = input::InputManager::Instance().IsOverlayOpen();
        rendering::world_camera::OnFrameEnd();   // v10: the camera of the frame just drawn (ghost marker)
        rendering::partner_santa::OnFrameEnd(cfg);  // v14: my pose of this frame, for co-op
        rendering::foot_fit::OnFrameEnd();
        auto& overlayR = overlay::OverlayRenderer::Instance();
        if (real_->TestCooperativeLevel() == D3D_OK) {
            overlayR.Preload(real_);   // v17: the art before it is needed
            rendering::suit::OnFrame(real_, cfg);
            if (core::kDefinitive) { gameplay::heroes::Frame(); gameplay::collectibles::Frame(); }
            rendering::hud_icons::OnFrame();
        }
        const bool inPage = menu::WeaponInPage();   // Blizzard's Settings show it on their page: after the page
        if (!inPage && real_->TestCooperativeLevel() == D3D_OK) shooter::view::Draw(real_);   // v54 Blizzard: the weapon, under the HUD
        if (overlayR.WantsToDraw(cfg, open) && real_->TestCooperativeLevel() == D3D_OK) {
            overlayR.Render(real_, cfg, open);
        }
        if (inPage && real_->TestCooperativeLevel() == D3D_OK) shooter::view::Draw(real_);
        menu::tour::Capture(real_);   // v16: a requested menu screenshot (menu_tour)
    }

    rendering::backdrop::OnPresent();   // v85
    const double t1 = NowMs();
    performance::watchdog::Mark("showing the picture");
    const HRESULT hr = real_->Present(pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
    const double t2 = NowMs();
    performance::watchdog::Mark("the mod's part after the picture");

    if (plugin.IsOverlayAllowed()) {
        const auto& cfg = plugin.GetConfig();
        performance::FrameLimiter::Instance().OnFrameEnd(cfg);
        const double t3 = NowMs();
        const double dtSec = performance::FrameLimiter::Instance().GetTelemetry().last_frame_ms / 1000.0;
        performance::hitches::Step("settings");
        gameplay::GameplayQol::Instance().UpdateFrame(cfg, dtSec);
        performance::hitches::Step("game modes");
        gameplay::modes::Frame(cfg, dtSec);
        performance::hitches::Step("co-op");
        gameplay::coop::Frame(cfg, GetTickCount64() / 1000.0);
        performance::hitches::Step("blizzard");
        shooter::Frame(dtSec);           // v54
        night::Frame(dtSec);             // v60
        performance::hitches::Step("score guard");
        core::score_guard::Frame(cfg);   // v34
        performance::hitches::Step("chapters");
        gameplay::random_chapter::Frame(GetTickCount64() / 1000.0);
        performance::hitches::Step("camera");
        gameplay::CameraControl::Instance().UpdateFrame(cfg);
        performance::hitches::Step("menu");
        menu::OnFrame();
        performance::hitches::Step("checkpoint list");
        gameplay::travel::OnFrame();
        performance::hitches::Step("mouse lock");
        display::DisplayManager::Instance().UpdateCursorConfinement(
            focus_hwnd_, cfg.confine_cursor, input::InputManager::Instance().IsOverlayOpen());
        performance::hitches::Step(nullptr);
        const double t4 = NowMs();
        static const double firstFrame=t0;
        if(t0-firstFrame<30000 && t4-s_end>120)
            diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info,"startup",
                "Slow frame (ms): game %.1f overlay %.1f wait %.1f present %.1f tail %.1f",
                t0-s_end,t1-t0,t2-t1,t3-t2,t4-t3);
        performance::hitches::Frame(t0 - s_end, t1 - t0, t4 - t3, t2 - t1, t3 - t2);
        s_end = t4;
        if (hr == D3D_OK && display::DisplayManager::Instance().TakeResetRequest()) {
            // Live screen change: pretend the device was lost. The game answers with TestCooperativeLevel
            // (-> "not reset") and its own release / Reset / recreate, and Reset applies the new settings.
            fake_not_reset_ = true;
            diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "d3d9", "Live display change: asking the game to reset the device");
            return D3DERR_DEVICELOST;
        }
    }
    performance::watchdog::Mark("the game's own part");
    return hr;
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetBackBuffer(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface9** ppBackBuffer) { return real_->GetBackBuffer(iSwapChain, iBackBuffer, Type, ppBackBuffer); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetRasterStatus(UINT iSwapChain, D3DRASTER_STATUS* pRasterStatus) { return real_->GetRasterStatus(iSwapChain, pRasterStatus); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetDialogBoxMode(BOOL bEnableDialogs) { return real_->SetDialogBoxMode(bEnableDialogs); }
void STDMETHODCALLTYPE WrappedD3D9Device::SetGammaRamp(UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP* pRamp) { real_->SetGammaRamp(iSwapChain, Flags, pRamp); }
void STDMETHODCALLTYPE WrappedD3D9Device::GetGammaRamp(UINT iSwapChain, D3DGAMMARAMP* pRamp) { real_->GetGammaRamp(iSwapChain, pRamp); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9** ppTexture, HANDLE* pSharedHandle) { performance::hitches::Created(performance::hitches::Made::Texture); return real_->CreateTexture(Width, Height, Levels, Usage, Format, Pool, ppTexture, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DVolumeTexture9** ppVolumeTexture, HANDLE* pSharedHandle) { return real_->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture9** ppCubeTexture, HANDLE* pSharedHandle) { return real_->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer9** ppVertexBuffer, HANDLE* pSharedHandle) { performance::hitches::Created(performance::hitches::Made::Buffer); return real_->CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer9** ppIndexBuffer, HANDLE* pSharedHandle) { performance::hitches::Created(performance::hitches::Made::Buffer); return real_->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Lockable, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle) { return real_->CreateRenderTarget(Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality, BOOL Discard, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle) { return real_->CreateDepthStencilSurface(Width, Height, Format, MultiSample, MultisampleQuality, Discard, ppSurface, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::UpdateSurface(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestinationSurface, CONST POINT* pDestPoint) { return real_->UpdateSurface(pSourceSurface, pSourceRect, pDestinationSurface, pDestPoint); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::UpdateTexture(IDirect3DBaseTexture9* pSourceTexture, IDirect3DBaseTexture9* pDestinationTexture) { return real_->UpdateTexture(pSourceTexture, pDestinationTexture); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetRenderTargetData(IDirect3DSurface9* pRenderTarget, IDirect3DSurface9* pDestSurface) { return real_->GetRenderTargetData(pRenderTarget, pDestSurface); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetFrontBufferData(UINT iSwapChain, IDirect3DSurface9* pDestSurface) { return real_->GetFrontBufferData(iSwapChain, pDestSurface); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::StretchRect(IDirect3DSurface9* pSourceSurface, CONST RECT* pSourceRect, IDirect3DSurface9* pDestSurface, CONST RECT* pDestRect, D3DTEXTUREFILTERTYPE Filter) {
    rendering::backdrop::BeforeCopy(real_, pSourceSurface);
    return real_->StretchRect(pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::ColorFill(IDirect3DSurface9* pSurface, CONST RECT* pRect, D3DCOLOR color) { return real_->ColorFill(pSurface, pRect, color); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateOffscreenPlainSurface(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, IDirect3DSurface9** ppSurface, HANDLE* pSharedHandle) { return real_->CreateOffscreenPlainSurface(Width, Height, Format, Pool, ppSurface, pSharedHandle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9* pRenderTarget) {
    if (RenderTargetIndex == 0) rendering::backdrop::BeforeTargetChange(real_, pRenderTarget, false);
    return real_->SetRenderTarget(RenderTargetIndex, pRenderTarget);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetRenderTarget(DWORD RenderTargetIndex, IDirect3DSurface9** ppRenderTarget) { return real_->GetRenderTarget(RenderTargetIndex, ppRenderTarget); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetDepthStencilSurface(IDirect3DSurface9* pNewZStencil) {
    rendering::backdrop::BeforeTargetChange(real_, pNewZStencil, true);
    return real_->SetDepthStencilSurface(pNewZStencil);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetDepthStencilSurface(IDirect3DSurface9** ppZStencilSurface) { return real_->GetDepthStencilSurface(ppZStencilSurface); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::BeginScene() { return real_->BeginScene(); }

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::EndScene() {
    rendering::backdrop::FinishWorld(real_);
    return real_->EndScene();
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::Clear(DWORD Count, CONST D3DRECT* pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil) { return real_->Clear(Count, pRects, Flags, Color, Z, Stencil); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX* pMatrix) {
    if (State == D3DTS_PROJECTION && pMatrix) {
        static bool s_logged_proj = false;
        if (!s_logged_proj) {
            s_logged_proj = true;
            diagnostics::Logger::Instance().Log(
                diagnostics::LogLevel::Info,
                "d3d9",
                "First D3DTS_PROJECTION observed: m11=%.3f m22=%.3f m34=%.3f m44=%.3f",
                pMatrix->_11, pMatrix->_22, pMatrix->_34, pMatrix->_44);
        }
        // The game draws with shaders and never sends a fixed-function projection, so the field of view is
        // set in the camera's own settings instead (gameplay/camera_control.cpp).
    }
    return real_->SetTransform(State, pMatrix);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX* pMatrix) { return real_->GetTransform(State, pMatrix); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::MultiplyTransform(D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX* pMatrix) { return real_->MultiplyTransform(State, pMatrix); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetViewport(CONST D3DVIEWPORT9* pViewport) { return real_->SetViewport(pViewport); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetViewport(D3DVIEWPORT9* pViewport) { return real_->GetViewport(pViewport); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetMaterial(CONST D3DMATERIAL9* pMaterial) { return real_->SetMaterial(pMaterial); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetMaterial(D3DMATERIAL9* pMaterial) { return real_->GetMaterial(pMaterial); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetLight(DWORD Index, CONST D3DLIGHT9* pLight) { return real_->SetLight(Index, pLight); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetLight(DWORD Index, D3DLIGHT9* pLight) { return real_->GetLight(Index, pLight); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::LightEnable(DWORD Index, BOOL Enable) { return real_->LightEnable(Index, Enable); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetLightEnable(DWORD Index, BOOL* pEnable) { return real_->GetLightEnable(Index, pEnable); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetClipPlane(DWORD Index, CONST float* pPlane) { return real_->SetClipPlane(Index, pPlane); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetClipPlane(DWORD Index, float* pPlane) { return real_->GetClipPlane(Index, pPlane); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value) { rendering::backdrop::OnRenderState(State, Value); return real_->SetRenderState(State, Value); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetRenderState(D3DRENDERSTATETYPE State, DWORD* pValue) { return real_->GetRenderState(State, pValue); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateStateBlock(D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9** ppSB) { return real_->CreateStateBlock(Type, ppSB); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::BeginStateBlock() { return real_->BeginStateBlock(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::EndStateBlock(IDirect3DStateBlock9** ppSB) { return real_->EndStateBlock(ppSB); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetClipStatus(CONST D3DCLIPSTATUS9* pClipStatus) { return real_->SetClipStatus(pClipStatus); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetClipStatus(D3DCLIPSTATUS9* pClipStatus) { return real_->GetClipStatus(pClipStatus); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetTexture(DWORD Stage, IDirect3DBaseTexture9** ppTexture) { return real_->GetTexture(Stage, ppTexture); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture) { pTexture = rendering::hud_icons::For(real_, pTexture); return real_->SetTexture(Stage, pTexture); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD* pValue) { return real_->GetTextureStageState(Stage, Type, pValue); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) { return real_->SetTextureStageState(Stage, Type, Value); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD* pValue) { return real_->GetSamplerState(Sampler, Type, pValue); }

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value) {
    auto& plugin = core::PluginMain::Instance();
    if (plugin.IsOverlayAllowed()) {
        const auto& cfg = plugin.GetConfig();
        if (rendering::RenderManager::Instance().ShouldOverrideSamplerAnisotropy(cfg, Type)) {
            const DWORD maxAniso = rendering::RenderManager::Instance().GetCapabilities().max_anisotropy;
            Value = std::min<DWORD>(static_cast<DWORD>(cfg.anisotropy), maxAniso);
        }
    }
    return real_->SetSamplerState(Sampler, Type, Value);
}

HRESULT STDMETHODCALLTYPE WrappedD3D9Device::ValidateDevice(DWORD* pNumPasses) { return real_->ValidateDevice(pNumPasses); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetPaletteEntries(UINT PaletteNumber, CONST PALETTEENTRY* pEntries) { return real_->SetPaletteEntries(PaletteNumber, pEntries); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY* pEntries) { return real_->GetPaletteEntries(PaletteNumber, pEntries); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetCurrentTexturePalette(UINT PaletteNumber) { return real_->SetCurrentTexturePalette(PaletteNumber); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetCurrentTexturePalette(UINT* PaletteNumber) { return real_->GetCurrentTexturePalette(PaletteNumber); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetScissorRect(CONST RECT* pRect) { return real_->SetScissorRect(pRect); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetScissorRect(RECT* pRect) { return real_->GetScissorRect(pRect); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetSoftwareVertexProcessing(BOOL bSoftware) { return real_->SetSoftwareVertexProcessing(bSoftware); }
BOOL STDMETHODCALLTYPE WrappedD3D9Device::GetSoftwareVertexProcessing() { return real_->GetSoftwareVertexProcessing(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetNPatchMode(float nSegments) { return real_->SetNPatchMode(nSegments); }
float STDMETHODCALLTYPE WrappedD3D9Device::GetNPatchMode() { return real_->GetNPatchMode(); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount) { rendering::backdrop::BeforeAnyDraw(real_); return real_->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount) {
    if (shooter::view::HideDraw(real_, NumVertices, primCount)) {   // v54 Blizzard: first person, no body of his own
        rendering::partner_santa::AfterDraw(real_, PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);   // v125: but the friend's
        return D3D_OK;
    }
    if (gameplay::first_person::Hides(real_, NumVertices, primCount)) {   // the original game through his eyes: his hands in place of his body
        rendering::suit::BeforeDraw(real_, NumVertices, primCount);
        gameplay::first_person::Hands(real_, BaseVertexIndex, MinVertexIndex, NumVertices, primCount);
        rendering::suit::AfterDraw(real_);
        rendering::partner_santa::AfterDraw(real_, PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
        return D3D_OK;
    }
    rendering::backdrop::BeforeAnyDraw(real_);   // v85: bases and mist sheets, before the interface
    if (rendering::backdrop::DrawSky(real_)) return D3D_OK;   // the whole sky in place of the game's ring
    if (rendering::backdrop::SkipDraw()) return D3D_OK;      // v85: a far floating prop, hidden
    rendering::backdrop::NoteDraw(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);   // v94
    const bool bothSides = rendering::backdrop::BeforeDraw(real_);
    rendering::suit::BeforeDraw(real_, NumVertices, primCount);   // v17.1: your own suit colour
    rendering::foot_fit::BeforeDraw(real_, BaseVertexIndex, NumVertices, primCount);   // v22.1
    rendering::creature_skin::BeforeDraw(real_, NumVertices, primCount);   // v117
    const HRESULT hr = real_->DrawIndexedPrimitive(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
    rendering::creature_skin::AfterDraw(real_);
    rendering::foot_fit::AfterDraw(real_);
    rendering::suit::AfterDraw(real_);
    if (bothSides) rendering::backdrop::AfterDraw(real_);
    if (SUCCEEDED(hr)) rendering::partner_santa::AfterDraw(real_, PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);   // v14
    return hr;
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride) { rendering::backdrop::BeforeAnyDraw(real_); return real_->DrawPrimitiveUP(PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertices, UINT PrimitiveCount, CONST void* pIndexData, D3DFORMAT IndexDataFormat, CONST void* pVertexStreamZeroData, UINT VertexStreamZeroStride) { rendering::backdrop::BeforeAnyDraw(real_); return real_->DrawIndexedPrimitiveUP(PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData, IndexDataFormat, pVertexStreamZeroData, VertexStreamZeroStride); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::ProcessVertices(UINT SrcStartIndex, UINT DestStartIndex, UINT VertexCount, IDirect3DVertexBuffer9* pDestBuffer, IDirect3DVertexDeclaration9* pVertexDecl, DWORD Flags) { return real_->ProcessVertices(SrcStartIndex, DestStartIndex, VertexCount, pDestBuffer, pVertexDecl, Flags); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateVertexDeclaration(CONST D3DVERTEXELEMENT9* pVertexElements, IDirect3DVertexDeclaration9** ppDecl) { return real_->CreateVertexDeclaration(pVertexElements, ppDecl); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetVertexDeclaration(IDirect3DVertexDeclaration9* pDecl) { return real_->SetVertexDeclaration(pDecl); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetVertexDeclaration(IDirect3DVertexDeclaration9** ppDecl) { return real_->GetVertexDeclaration(ppDecl); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetFVF(DWORD FVF) { return real_->SetFVF(FVF); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetFVF(DWORD* pFVF) { return real_->GetFVF(pFVF); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateVertexShader(CONST DWORD* pFunction, IDirect3DVertexShader9** ppShader) {
    performance::hitches::Created(performance::hitches::Made::Shader);
    const HRESULT hr = rendering::shader_ahead::Vertex(real_, pFunction, ppShader);
    if (SUCCEEDED(hr) && ppShader) rendering::backdrop::OnVertexShader(pFunction, *ppShader);
    return hr;
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetVertexShader(IDirect3DVertexShader9* pShader) { rendering::backdrop::OnSetVertexShader(pShader); return real_->SetVertexShader(pShader); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetVertexShader(IDirect3DVertexShader9** ppShader) { return real_->GetVertexShader(ppShader); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetVertexShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount) {
    rendering::partner_santa::OnSetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);   // v14
    rendering::backdrop::OnVertexConstants(StartRegister, pConstantData, Vector4fCount);                  // v85
    return real_->SetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetVertexShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount) { return real_->GetVertexShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetVertexShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount) { return real_->SetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetVertexShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount) { return real_->GetVertexShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetVertexShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount) { return real_->SetVertexShaderConstantB(StartRegister, pConstantData, BoolCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetVertexShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount) { return real_->GetVertexShaderConstantB(StartRegister, pConstantData, BoolCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9* pStreamData, UINT OffsetInBytes, UINT Stride) { return real_->SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer9** ppStreamData, UINT* pOffsetInBytes, UINT* pStride) { return real_->GetStreamSource(StreamNumber, ppStreamData, pOffsetInBytes, pStride); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetStreamSourceFreq(UINT StreamNumber, UINT Setting) { return real_->SetStreamSourceFreq(StreamNumber, Setting); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetStreamSourceFreq(UINT StreamNumber, UINT* pSetting) { return real_->GetStreamSourceFreq(StreamNumber, pSetting); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetIndices(IDirect3DIndexBuffer9* pIndexData) { return real_->SetIndices(pIndexData); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetIndices(IDirect3DIndexBuffer9** ppIndexData) { return real_->GetIndices(ppIndexData); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreatePixelShader(CONST DWORD* pFunction, IDirect3DPixelShader9** ppShader) {
    performance::hitches::Created(performance::hitches::Made::Shader);
    std::vector<DWORD> patched;   // v85: the lit pieces' programs get a floor for their baked light
    if (rendering::backdrop::PatchPixel(pFunction, patched)) {
        const HRESULT hr = rendering::shader_ahead::Pixel(real_, patched.data(), ppShader);
        if (SUCCEEDED(hr)) return hr;
    }
    return rendering::shader_ahead::Pixel(real_, pFunction, ppShader);
}
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetPixelShader(IDirect3DPixelShader9* pShader) { return real_->SetPixelShader(pShader); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetPixelShader(IDirect3DPixelShader9** ppShader) { return real_->GetPixelShader(ppShader); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetPixelShaderConstantF(UINT StartRegister, CONST float* pConstantData, UINT Vector4fCount) { return real_->SetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetPixelShaderConstantF(UINT StartRegister, float* pConstantData, UINT Vector4fCount) { return real_->GetPixelShaderConstantF(StartRegister, pConstantData, Vector4fCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetPixelShaderConstantI(UINT StartRegister, CONST int* pConstantData, UINT Vector4iCount) { return real_->SetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetPixelShaderConstantI(UINT StartRegister, int* pConstantData, UINT Vector4iCount) { return real_->GetPixelShaderConstantI(StartRegister, pConstantData, Vector4iCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::SetPixelShaderConstantB(UINT StartRegister, CONST BOOL* pConstantData, UINT BoolCount) { return real_->SetPixelShaderConstantB(StartRegister, pConstantData, BoolCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::GetPixelShaderConstantB(UINT StartRegister, BOOL* pConstantData, UINT BoolCount) { return real_->GetPixelShaderConstantB(StartRegister, pConstantData, BoolCount); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawRectPatch(UINT Handle, CONST float* pNumSegs, CONST D3DRECTPATCH_INFO* pRectPatchInfo) { return real_->DrawRectPatch(Handle, pNumSegs, pRectPatchInfo); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DrawTriPatch(UINT Handle, CONST float* pNumSegs, CONST D3DTRIPATCH_INFO* pTriPatchInfo) { return real_->DrawTriPatch(Handle, pNumSegs, pTriPatchInfo); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::DeletePatch(UINT Handle) { return real_->DeletePatch(Handle); }
HRESULT STDMETHODCALLTYPE WrappedD3D9Device::CreateQuery(D3DQUERYTYPE Type, IDirect3DQuery9** ppQuery) { return real_->CreateQuery(Type, ppQuery); }

} // namespace scit::proxy
