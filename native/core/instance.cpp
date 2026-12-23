// See instance.hpp.
#include "core/instance.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "hooks/hook_manager.hpp"

#include <windows.h>

#include <cwchar>
#include <string>

namespace scit::core::instance {
namespace {

int g_index = 0;
bool g_detected = false;
uintptr_t g_origA = 0, g_origW = 0, g_origAttributes = 0;
FileSwitch g_switch = nullptr;
using CreateFileAFn = HANDLE(WINAPI*)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);

// "...\savegame0000.bin" -> "...\savegame0000.bin.p2" (copied from the original the first time).
bool Redirect(const std::wstring& path, std::wstring& out) {
    if (g_switch && g_switch(path, out)) return true;
    const size_t slash = path.find_last_of(L"\\/");
    const std::wstring base = slash == std::wstring::npos ? path : path.substr(slash + 1);
    std::wstring low = base;
    for (auto& ch : low) ch = wchar_t(towlower(ch));
    const bool save = low.rfind(L"savegame", 0) == 0 && low.size() > 4 && low.compare(low.size() - 4, 4, L".bin") == 0;
    if (!save && low != L"useroptions.bin") return false;
    out = path + (kDefinitive ? CheckRun() ? L".check" : g_index ? L".rosso2" : L".rosso" : L".p2");   // the Definitive edition's own, begun as a copy of the game's
    if (GetFileAttributesW(out.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        CopyFileW(path.c_str(), out.c_str(), TRUE);
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "instance", "second copy: %ls is kept apart as %ls.p2",
                                            base.c_str(), base.c_str());
    }
    return true;
}

HANDLE WINAPI HookCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl) {
    std::wstring alt;
    if (name && Redirect(name, alt)) name = alt.c_str();
    return reinterpret_cast<CreateFileWFn>(g_origW)(name, access, share, sa, disp, flags, tmpl);
}

HANDLE WINAPI HookCreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl) {
    if (name) {
        wchar_t wide[MAX_PATH * 2]{};
        if (MultiByteToWideChar(CP_ACP, 0, name, -1, wide, int(std::size(wide))) > 0) {
            std::wstring alt;
            if (Redirect(wide, alt))
                return reinterpret_cast<CreateFileWFn>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "CreateFileW"))(
                    alt.c_str(), access, share, sa, disp, flags, tmpl);
        }
    }
    return reinterpret_cast<CreateFileAFn>(g_origA)(name, access, share, sa, disp, flags, tmpl);
}

// The game looks whether a loose file is there before it opens it, and takes its own from the pack if not.
DWORD WINAPI HookGetFileAttributesA(LPCSTR name) {
    using Fn = DWORD(WINAPI*)(LPCSTR);
    if (name && g_switch) {
        wchar_t wide[MAX_PATH * 2]{};
        std::wstring alt;
        if (MultiByteToWideChar(CP_ACP, 0, name, -1, wide, int(std::size(wide))) > 0 && g_switch(wide, alt)) return GetFileAttributesW(alt.c_str());
    }
    return reinterpret_cast<Fn>(g_origAttributes)(name);
}

} // namespace

void SetFileSwitch(FileSwitch f) { g_switch = f; }

void Detect() {
    if (g_detected) return;
    g_detected = true;
    // Never closed: it lives as long as this copy runs.
#ifdef SCIT_BLIZZARD_BUILD   // Blizzard beside another edition is not a second player of it
    constexpr const wchar_t* kName = L"Local\\scit-blizzard-instance-1";
#else
    constexpr const wchar_t* kName = kDefinitive ? L"Local\\santa-rosso-definitive-1" : L"Local\\scit-hd-enhanced-instance-1";
#endif
    HANDLE m = CreateMutexW(nullptr, FALSE, kName);
    if (m && GetLastError() == ERROR_ALREADY_EXISTS) g_index = 1;
}

int Index() { return g_index; }

void InstallSaveRedirect(uintptr_t exeBase) {
    if ((g_index == 0 && !kDefinitive) || g_origA || g_origW) return;
    auto& hm = hooks::HookManager::Instance();
    const bool a = hm.InstallIatHook("save_redirect_a", "coop", exeBase, "KERNEL32.dll", "CreateFileA",
                                     reinterpret_cast<uintptr_t>(&HookCreateFileA), &g_origA);
    const bool w = hm.InstallIatHook("save_redirect_w", "coop", exeBase, "KERNEL32.dll", "CreateFileW",
                                     reinterpret_cast<uintptr_t>(&HookCreateFileW), &g_origW);
    if (kDefinitive) hm.InstallIatHook("level_files", "looks", exeBase, "KERNEL32.dll", "GetFileAttributesA", reinterpret_cast<uintptr_t>(&HookGetFileAttributesA), &g_origAttributes);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "instance", "save files kept apart from the game's own (%s%s)",
                                        a ? "CreateFileA" : "", w ? (a ? " + CreateFileW" : "CreateFileW") : (a ? "" : "no hook: saves NOT protected"));
}

} // namespace scit::core::instance
