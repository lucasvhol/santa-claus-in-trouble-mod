#include <d3d9.h>
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <cstdlib>

namespace {

LRESULT CALLBACK HarnessWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}


// SCIT_UI_BACK=<file.bmp>: that picture behind the drawing instead of the made-up scene.
bool DrawBack(IDirect3DDevice9* dev, UINT w, UINT h) {
    char file[MAX_PATH]{};
    if (!GetEnvironmentVariableA("SCIT_UI_BACK", file, sizeof file)) return false;
    static IDirect3DSurface9* s = nullptr;
    if (!s) {
        HBITMAP b = static_cast<HBITMAP>(LoadImageA(nullptr, file, IMAGE_BITMAP, int(w), int(h), LR_LOADFROMFILE | LR_CREATEDIBSECTION));
        HDC to = nullptr;
        if (!b || FAILED(dev->CreateOffscreenPlainSurface(w, h, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &s, nullptr)) || FAILED(s->GetDC(&to))) return false;
        HDC from = CreateCompatibleDC(to);
        const HGDIOBJ was = SelectObject(from, b);
        BitBlt(to, 0, 0, int(w), int(h), from, 0, 0, SRCCOPY);
        SelectObject(from, was);
        DeleteDC(from);
        s->ReleaseDC(to);
        DeleteObject(b);
    }
    IDirect3DSurface9* back = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back))) return false;
    const bool ok = SUCCEEDED(dev->StretchRect(s, nullptr, back, nullptr, D3DTEXF_NONE));
    back->Release();
    return ok;
}
void DrawFakeScene(IDirect3DDevice9* dev, UINT w, UINT h) {
    if (DrawBack(dev, w, h)) return;
    // Sky gradient, snowy ground and a few coloured blocks, so overlay
    // translucency can be judged against something game-like.
    dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(40, 70, 120), 1.0f, 0);
    const int bands = 24;
    for (int i = 0; i < bands; ++i) {
        const float t = static_cast<float>(i) / (bands - 1);
        D3DRECT r{0, static_cast<LONG>(h * 0.66f * i / bands), static_cast<LONG>(w),
                  static_cast<LONG>(h * 0.66f * (i + 1) / bands) + 1};
        dev->Clear(1, &r, D3DCLEAR_TARGET,
                   D3DCOLOR_XRGB(static_cast<int>(40 + 110 * t), static_cast<int>(70 + 110 * t), static_cast<int>(120 + 100 * t)),
                   1.0f, 0);
    }
    D3DRECT ground{0, static_cast<LONG>(h * 0.66f), static_cast<LONG>(w), static_cast<LONG>(h)};
    dev->Clear(1, &ground, D3DCLEAR_TARGET, D3DCOLOR_XRGB(228, 234, 244), 1.0f, 0);
    for (int i = 0; i < 6; ++i) {
        const LONG x = static_cast<LONG>(w * (0.08f + 0.16f * i));
        D3DRECT tree{x, static_cast<LONG>(h * 0.42f), x + static_cast<LONG>(w * 0.05f), static_cast<LONG>(h * 0.66f)};
        dev->Clear(1, &tree, D3DCLEAR_TARGET, D3DCOLOR_XRGB(30, 110, 60), 1.0f, 0);
    }
    D3DRECT santa{static_cast<LONG>(w * 0.46f), static_cast<LONG>(h * 0.52f), static_cast<LONG>(w * 0.52f), static_cast<LONG>(h * 0.66f)};
    dev->Clear(1, &santa, D3DCLEAR_TARGET, D3DCOLOR_XRGB(200, 30, 36), 1.0f, 0);
}

bool SaveBackBufferBmp(IDirect3DDevice9* dev, const std::string& path) {
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return false;
    D3DSURFACE_DESC d{};
    bb->GetDesc(&d);
    IDirect3DSurface9* sys = nullptr;
    bool ok = false;
    if (SUCCEEDED(dev->CreateOffscreenPlainSurface(d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr)) && sys) {
        D3DLOCKED_RECT lr{};
        if (SUCCEEDED(dev->GetRenderTargetData(bb, sys)) && SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
            FILE* f = std::fopen(path.c_str(), "wb");
            if (f) {
                BITMAPFILEHEADER fh{};
                BITMAPINFOHEADER ih{};
                ih.biSize = sizeof(ih);
                ih.biWidth = static_cast<LONG>(d.Width);
                ih.biHeight = -static_cast<LONG>(d.Height);
                ih.biPlanes = 1;
                ih.biBitCount = 32;
                ih.biCompression = BI_RGB;
                const DWORD rowBytes = d.Width * 4;
                fh.bfType = 0x4D42;
                fh.bfOffBits = sizeof(fh) + sizeof(ih);
                fh.bfSize = fh.bfOffBits + rowBytes * d.Height;
                std::fwrite(&fh, sizeof(fh), 1, f);
                std::fwrite(&ih, sizeof(ih), 1, f);
                for (UINT y = 0; y < d.Height; ++y) {
                    std::fwrite(static_cast<const char*>(lr.pBits) + y * lr.Pitch, rowBytes, 1, f);
                }
                std::fclose(f);
                ok = true;
            }
            sys->UnlockRect();
        }
        sys->Release();
    }
    bb->Release();
    return ok;
}

// --shots <dir> [--size WxH]: drives the overlay through every page and
// writes one BMP per state. Needs overlay_start_open = true in the config
// next to the proxy DLL.
int RunScreenshots(IDirect3DDevice9* dev, HWND hwnd, const std::string& dir, UINT w, UINT h) {
    auto frame = [&](int n) {
        for (int i = 0; i < n; ++i) {
            DrawFakeScene(dev, w, h);
            if (SUCCEEDED(dev->BeginScene())) dev->EndScene();
            dev->Present(nullptr, nullptr, nullptr, nullptr);
            Sleep(16);
        }
    };
    auto key = [&](WPARAM vk) {
        SendMessageW(hwnd, WM_KEYDOWN, vk, 0);
        frame(1);
    };
    auto shot = [&](const char* name) {
        frame(1);
        SaveBackBufferBmp(dev, dir + "\\" + name + ".bmp");
    };
    RECT rc{};
    GetClientRect(hwnd, &rc);
    auto mouse = [&](float fx, float fy) {
        const LPARAM lp = MAKELPARAM(static_cast<int>(fx * rc.right), static_cast<int>(fy * rc.bottom));
        SendMessageW(hwnd, WM_MOUSEMOVE, 0, lp);
    };

    frame(20); // let the open animation finish
    shot("00-start");
    const char* names[] = {"01-overview", "02-display", "03-graphics", "04-performance", "05-camera",
                           "06-controls", "07-gameplay", "08-audio", "09-diagnostics"};
    for (int i = 0; i < 9; ++i) {
        frame(3);
        shot(names[i]);
        key(VK_TAB);
    }
    // Back to Performance (tab 3): change the FPS cap -> "unsaved changes"
    key(VK_TAB); key(VK_TAB); key(VK_TAB); // 9 tabs total: wrap 0 -> 3
    frame(2);
    key(VK_RIGHT);
    key(VK_DOWN);
    key(VK_DOWN);
    key(VK_RETURN); // toggle FPS counter on
    frame(3);
    shot("10-performance-edited");
    // Gameplay page scrolled to the end with the keyboard
    key(VK_TAB); key(VK_TAB); key(VK_TAB);
    for (int i = 0; i < 20; ++i) key(VK_DOWN);
    frame(3);
    shot("11-gameplay-scrolled");
    // Mouse hover over the sidebar
    mouse(0.25f, 0.45f);
    frame(3);
    shot("12-mouse-hover");
    // Close with Esc -> HUD only
    key(VK_ESCAPE);
    frame(10);
    shot("13-hud");
    return 0;
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int nCmdShow) {
    const bool headless = (lpCmdLine && std::strstr(lpCmdLine, "--headless") != nullptr);
    std::string shotsDir;
    UINT bbW = 800, bbH = 600;
    if (lpCmdLine) {
        if (const char* p = std::strstr(lpCmdLine, "--shots ")) {
            shotsDir = p + 8;
            const size_t sp = shotsDir.find(" --");
            if (sp != std::string::npos) shotsDir.resize(sp);
        }
        if (const char* p = std::strstr(lpCmdLine, "--size ")) {
            bbW = static_cast<UINT>(std::atoi(p + 7));
            if (const char* x = std::strchr(p + 7, 'x')) bbH = static_cast<UINT>(std::atoi(x + 1));
        }
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = HarnessWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"SCIT_D3D9_Harness";
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"SCIT HD Enhanced - Synthetic D3D9 Harness",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) return 2;

    if (!headless) {
        ShowWindow(hwnd, nCmdShow);
    }

    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) {
        DestroyWindow(hwnd);
        return 3;
    }

    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_UNKNOWN;
    pp.BackBufferWidth = bbW;
    pp.BackBufferHeight = bbH;
    if (!shotsDir.empty() || (lpCmdLine && std::strstr(lpCmdLine, "--ui-shot "))) pp.SwapEffect = D3DSWAPEFFECT_COPY; // keep the back buffer readable after Present
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    IDirect3DDevice9* dev = nullptr;
    HRESULT hr = d3d->CreateDevice(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        hwnd,
        D3DCREATE_HARDWARE_VERTEXPROCESSING,
        &pp,
        &dev);
    if (FAILED(hr) || !dev) {
        hr = d3d->CreateDevice(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            hwnd,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING,
            &pp,
            &dev);
    }
    if (FAILED(hr) || !dev) {
        d3d->Release();
        DestroyWindow(hwnd);
        return 4;
    }

    // Optional integration check with the combined installation's two manifests.
    const bool borderless = lpCmdLine && std::strstr(lpCmdLine,"--check-borderless");
    const auto checkWindow = [&]() {
        IDirect3DSwapChain9* chain = nullptr;
        if (FAILED(dev->GetSwapChain(0,&chain))) return false;
        D3DPRESENT_PARAMETERS actual{};
        const HRESULT hr = chain->GetPresentParameters(&actual);
        chain->Release();
        MONITORINFO mon{sizeof(MONITORINFO)};
        RECT client{};
        if (!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mon) ||
            !GetClientRect(hwnd,&client)) return false;
        MapWindowPoints(hwnd,nullptr,reinterpret_cast<POINT*>(&client),2);
        return SUCCEEDED(hr) && actual.Windowed && !actual.FullScreen_RefreshRateInHz &&
            EqualRect(&client,&mon.rcMonitor) && !(GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_CAPTION) &&
            !(GetWindowLongPtrW(hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST);
    };
    if (borderless && !checkWindow()) return 21;
    // Test D3DPERF forwarding
    D3DPERF_BeginEvent(0xFFFFFFFF, L"HarnessFrame");
    D3DPERF_EndEvent();

    // --leave: a window that shows (outside the screen, without the focus) is off the screen once the device is gone (0; else 31).
    if (lpCmdLine && std::strstr(lpCmdLine, "--leave")) {
        SetWindowPos(hwnd, HWND_BOTTOM, -4000, -4000, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        for (int i = 0; i < 30; ++i) {
            if (SUCCEEDED(dev->BeginScene())) dev->EndScene();
            dev->Present(nullptr, nullptr, nullptr, nullptr);
            Sleep(16);
        }
        const bool shown = IsWindowVisible(hwnd) != FALSE;
        dev->Release();
        const bool hidden = !IsWindowVisible(hwnd);
        d3d->Release();
        const bool alive = IsWindow(hwnd) != FALSE;
        DestroyWindow(hwnd);
        return !shown ? 32 : hidden && alive ? 0 : 31;
    }

    // --hang draw | quit: stops for good while it draws, or after the device is gone. The watchdog has to end it (its exit code is
    // the watchdog's; 30 = it was still there after a minute).
    if (const char* hang = lpCmdLine ? std::strstr(lpCmdLine, "--hang ") : nullptr) {
        for (int i = 0; i < 60; ++i) {
            if (SUCCEEDED(dev->BeginScene())) dev->EndScene();
            dev->Present(nullptr, nullptr, nullptr, nullptr);
            Sleep(16);
        }
        if (!std::strncmp(hang + 7, "quit", 4)) { dev->Release(); d3d->Release(); }
        Sleep(60000);
        TerminateProcess(GetCurrentProcess(), 30);
    }

    // --ui-shot <file.bmp>: 60 frames of the fake scene with the HUD (set SCIT_UI_PREVIEW), then one shot.
    if (lpCmdLine && std::strstr(lpCmdLine, "--ui-shot ")) {
        std::string file = std::strstr(lpCmdLine, "--ui-shot ") + 10;
        const size_t sp = file.find(" --");
        if (sp != std::string::npos) file.resize(sp);
        // --warmup N: frames before the shot (0 = the very first frame the game would show).
        int warmup = 60;
        if (const char* wp = std::strstr(lpCmdLine, "--warmup ")) warmup = std::atoi(wp + 9);
        for (int i = 0; i < warmup; ++i) {
            DrawFakeScene(dev, bbW, bbH);
            if (SUCCEEDED(dev->BeginScene())) dev->EndScene();
            dev->Present(nullptr, nullptr, nullptr, nullptr);
            Sleep(16);
        }
        // The overlay draws inside Present; SwapEffect COPY keeps the back buffer readable afterwards.
        DrawFakeScene(dev, bbW, bbH);
        if (SUCCEEDED(dev->BeginScene())) dev->EndScene();
        dev->Present(nullptr, nullptr, nullptr, nullptr);
        const bool ok = SaveBackBufferBmp(dev, file);
        dev->Release();
        d3d->Release();
        DestroyWindow(hwnd);
        return ok ? 0 : 6;
    }
    if (!shotsDir.empty()) {
        const int rc = RunScreenshots(dev, hwnd, shotsDir, bbW, bbH);
        dev->Release();
        d3d->Release();
        DestroyWindow(hwnd);
        return rc;
    }

    // Test overlay activation via F10 + rendering + Reset
    if (headless) {
        SendMessageW(hwnd, WM_KEYDOWN, VK_F10, 0);
        for (int i = 0; i < 5; ++i) {
            dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(20, 30, 48), 1.0f, 0);
            if (SUCCEEDED(dev->BeginScene())) {
                dev->EndScene();
            }
            dev->Present(nullptr, nullptr, nullptr, nullptr);
        }
        if (borderless) {
            for(int i=0;i<5;++i) {
                SendMessageW(hwnd,WM_ACTIVATEAPP,FALSE,0);
                SendMessageW(hwnd,WM_KILLFOCUS,0,0);
                if (!checkWindow()) return 22;
                SendMessageW(hwnd,WM_ACTIVATEAPP,TRUE,0);
                SendMessageW(hwnd,WM_SETFOCUS,0,0);
            }
        }
        // Test device Reset
        pp.BackBufferWidth = 1024;
        pp.BackBufferHeight = 768;
        if (FAILED(dev->Reset(&pp))) {
            dev->Release();
            d3d->Release();
            DestroyWindow(hwnd);
            return 5;
        }
        if (borderless && !checkWindow()) return 23;
        for (int i = 0; i < 3; ++i) {
            dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(20, 30, 48), 1.0f, 0);
            if (SUCCEEDED(dev->BeginScene())) {
                dev->EndScene();
            }
            dev->Present(nullptr, nullptr, nullptr, nullptr);
        }
    } else {
        MSG msg{};
        while (msg.message != WM_QUIT) {
            if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            } else {
                dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(20, 30, 48), 1.0f, 0);
                if (SUCCEEDED(dev->BeginScene())) {
                    dev->EndScene();
                }
                dev->Present(nullptr, nullptr, nullptr, nullptr);
            }
        }
    }

    dev->Release();
    d3d->Release();
    DestroyWindow(hwnd);
    return 0;
}
