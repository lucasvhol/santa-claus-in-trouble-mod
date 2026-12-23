#include "audio/audio_config.hpp"
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "proxy/d3d9_wrappers.hpp"

#include <d3d9.h>
#include <windows.h>

#include <mutex>
#include <string>

namespace {

HMODULE g_self_module = nullptr;
HMODULE g_real_d3d9 = nullptr;
std::once_flag g_init_once;

using PFN_Direct3DCreate9 = IDirect3D9*(WINAPI*)(UINT);
using PFN_Direct3DCreate9Ex = HRESULT(WINAPI*)(UINT, IDirect3D9Ex**);
using PFN_D3DPERF_BeginEvent = int(WINAPI*)(D3DCOLOR, LPCWSTR);
using PFN_D3DPERF_EndEvent = int(WINAPI*)();
using PFN_D3DPERF_SetMarker = void(WINAPI*)(D3DCOLOR, LPCWSTR);
using PFN_D3DPERF_SetRegion = void(WINAPI*)(D3DCOLOR, LPCWSTR);
using PFN_D3DPERF_QueryRepeatFrame = BOOL(WINAPI*)();
using PFN_D3DPERF_SetOptions = void(WINAPI*)(DWORD);
using PFN_D3DPERF_GetStatus = DWORD(WINAPI*)();

PFN_Direct3DCreate9 g_Direct3DCreate9 = nullptr;
PFN_Direct3DCreate9Ex g_Direct3DCreate9Ex = nullptr;
PFN_D3DPERF_BeginEvent g_D3DPERF_BeginEvent = nullptr;
PFN_D3DPERF_EndEvent g_D3DPERF_EndEvent = nullptr;
PFN_D3DPERF_SetMarker g_D3DPERF_SetMarker = nullptr;
PFN_D3DPERF_SetRegion g_D3DPERF_SetRegion = nullptr;
PFN_D3DPERF_QueryRepeatFrame g_D3DPERF_QueryRepeatFrame = nullptr;
PFN_D3DPERF_SetOptions g_D3DPERF_SetOptions = nullptr;
PFN_D3DPERF_GetStatus g_D3DPERF_GetStatus = nullptr;

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) return {};
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

void EnsureBackendLoaded() {
    std::call_once(g_init_once, []() {
        auto& plugin = scit::core::PluginMain::Instance();
        plugin.EnsureInitialized(g_self_module);

        // Optional explicit DXVK chain-load (never recursively load self)
        const auto& chainDll = plugin.GetConfig().dxvk_chain_dll;
        if (!chainDll.empty()) {
            std::wstring candidate = plugin.GetBaseDirectory() + L"\\" + Utf8ToWide(chainDll);
            HMODULE loaded = LoadLibraryW(candidate.c_str());
            if (loaded && loaded != g_self_module) {
                g_real_d3d9 = loaded;
                scit::diagnostics::Logger::Instance().Log(
                    scit::diagnostics::LogLevel::Info, "proxy", "Chain-loaded DXVK backend: %s", chainDll.c_str());
            } else if (loaded == g_self_module) {
                FreeLibrary(loaded);
            }
        }

        // Load genuine Windows d3d9.dll from System32 using explicit trusted path
        if (!g_real_d3d9) {
            wchar_t sysDir[MAX_PATH] = {};
            UINT len = GetSystemDirectoryW(sysDir, MAX_PATH);
            if (len > 0 && len < MAX_PATH - 10) {
                std::wstring sysD3d9 = std::wstring(sysDir, len) + L"\\d3d9.dll";
                g_real_d3d9 = LoadLibraryW(sysD3d9.c_str());
            }
        }

        if (g_real_d3d9) {
            g_Direct3DCreate9 = reinterpret_cast<PFN_Direct3DCreate9>(GetProcAddress(g_real_d3d9, "Direct3DCreate9"));
            g_Direct3DCreate9Ex = reinterpret_cast<PFN_Direct3DCreate9Ex>(GetProcAddress(g_real_d3d9, "Direct3DCreate9Ex"));
            g_D3DPERF_BeginEvent = reinterpret_cast<PFN_D3DPERF_BeginEvent>(GetProcAddress(g_real_d3d9, "D3DPERF_BeginEvent"));
            g_D3DPERF_EndEvent = reinterpret_cast<PFN_D3DPERF_EndEvent>(GetProcAddress(g_real_d3d9, "D3DPERF_EndEvent"));
            g_D3DPERF_SetMarker = reinterpret_cast<PFN_D3DPERF_SetMarker>(GetProcAddress(g_real_d3d9, "D3DPERF_SetMarker"));
            g_D3DPERF_SetRegion = reinterpret_cast<PFN_D3DPERF_SetRegion>(GetProcAddress(g_real_d3d9, "D3DPERF_SetRegion"));
            g_D3DPERF_QueryRepeatFrame = reinterpret_cast<PFN_D3DPERF_QueryRepeatFrame>(GetProcAddress(g_real_d3d9, "D3DPERF_QueryRepeatFrame"));
            g_D3DPERF_SetOptions = reinterpret_cast<PFN_D3DPERF_SetOptions>(GetProcAddress(g_real_d3d9, "D3DPERF_SetOptions"));
            g_D3DPERF_GetStatus = reinterpret_cast<PFN_D3DPERF_GetStatus>(GetProcAddress(g_real_d3d9, "D3DPERF_GetStatus"));
        }
    });
}

} // namespace

extern "C" {

IDirect3D9* WINAPI Direct3DCreate9(UINT SDKVersion) {
    EnsureBackendLoaded();
    if (!g_Direct3DCreate9) return nullptr;
    IDirect3D9* real = g_Direct3DCreate9(SDKVersion);
    if (!real) return nullptr;
    return new scit::proxy::WrappedD3D9(real);
}

HRESULT WINAPI Direct3DCreate9Ex(UINT SDKVersion, IDirect3D9Ex** ppD3D) {
    EnsureBackendLoaded();
    if (!g_Direct3DCreate9Ex) return E_FAIL;
    return g_Direct3DCreate9Ex(SDKVersion, ppD3D);
}

int WINAPI D3DPERF_BeginEvent(D3DCOLOR col, LPCWSTR wszName) {
    EnsureBackendLoaded();
    return g_D3DPERF_BeginEvent ? g_D3DPERF_BeginEvent(col, wszName) : 0;
}

int WINAPI D3DPERF_EndEvent() {
    EnsureBackendLoaded();
    return g_D3DPERF_EndEvent ? g_D3DPERF_EndEvent() : 0;
}

void WINAPI D3DPERF_SetMarker(D3DCOLOR col, LPCWSTR wszName) {
    EnsureBackendLoaded();
    if (g_D3DPERF_SetMarker) g_D3DPERF_SetMarker(col, wszName);
}

void WINAPI D3DPERF_SetRegion(D3DCOLOR col, LPCWSTR wszName) {
    EnsureBackendLoaded();
    if (g_D3DPERF_SetRegion) g_D3DPERF_SetRegion(col, wszName);
}

BOOL WINAPI D3DPERF_QueryRepeatFrame() {
    EnsureBackendLoaded();
    return g_D3DPERF_QueryRepeatFrame ? g_D3DPERF_QueryRepeatFrame() : FALSE;
}

void WINAPI D3DPERF_SetOptions(DWORD dwOptions) {
    EnsureBackendLoaded();
    if (g_D3DPERF_SetOptions) g_D3DPERF_SetOptions(dwOptions);
}

DWORD WINAPI D3DPERF_GetStatus() {
    EnsureBackendLoaded();
    return g_D3DPERF_GetStatus ? g_D3DPERF_GetStatus() : 0;
}

} // extern "C"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID reserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_self_module = hModule;
        DisableThreadLibraryCalls(hModule);
        // Before the game creates its sound channel groups (only patches the exe's FMOD import slots).
        scit::audio::AudioMixer::Instance().InstallEarly();
        scit::audio::music::InstallEarly();
    } else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        if (reserved) {
            // v98: the whole process ends. Its other threads are gone already, so nothing here may wait for one of them:
            // not the graphics driver, not the window, not a lock. The game has saved; Windows takes back the rest.
            scit::diagnostics::Logger::Instance().LastWords("the game has ended");
            TerminateProcess(GetCurrentProcess(), 0);
            return TRUE;
        }
        scit::core::PluginMain::Instance().Shutdown();
        if (g_real_d3d9) {
            FreeLibrary(g_real_d3d9);
            g_real_d3d9 = nullptr;
        }
    }
    return TRUE;
}
