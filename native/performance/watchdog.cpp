#include "performance/watchdog.hpp"

#include <windows.h>
#include <psapi.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>

namespace scit::performance::watchdog {
namespace {

HANDLE g_thread = nullptr;          // the game's
DWORD g_threadId = 0;
std::atomic<HWND> g_window{ nullptr };
std::wstring g_file;
std::atomic<unsigned> g_beats{ 0 };
std::atomic<bool> g_leaving{ false };
std::atomic<const char*> g_mark{ "" };

// Written past the game's own log: a thread that hangs may hold that one's lock.
void Write(const std::string& text) {
    SYSTEMTIME t{};
    GetLocalTime(&t);
    char head[64];
    snprintf(head, sizeof head, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    const std::string all = head + text + "\r\n";
    const HANDLE f = CreateFileW(g_file.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD n = 0;
    WriteFile(f, all.data(), DWORD(all.size()), &n, nullptr);
    FlushFileBuffers(f);            // the PC may be switched off next
    CloseHandle(f);
}

struct Sample { DWORD eip = 0, esp = 0, size = 0; DWORD at[4096]; };

// Only plain copies while the thread is held: it may own any lock there is.
bool Take(HANDLE thread, Sample& s) {
    if (SuspendThread(thread) == DWORD(-1)) return false;
    CONTEXT c{};
    c.ContextFlags = CONTEXT_CONTROL;
    const bool ok = GetThreadContext(thread, &c) != 0;
    if (ok) {
        s.eip = c.Eip;
        s.esp = c.Esp;
        MEMORY_BASIC_INFORMATION m{};
        if (VirtualQuery(reinterpret_cast<void*>(c.Esp), &m, sizeof m) && m.State == MEM_COMMIT) {
            const DWORD end = DWORD(reinterpret_cast<uintptr_t>(m.BaseAddress)) + DWORD(m.RegionSize);
            s.size = std::min<DWORD>((end - c.Esp) / 4, 4096);
            memcpy(s.at, reinterpret_cast<void*>(c.Esp), size_t(s.size) * 4);
        }
    }
    ResumeThread(thread);
    return ok;
}

// "module+offset" of an address in code, else "". Asks for the mapped file: the list of modules needs the loader's lock.
std::string Name(DWORD a) {
    MEMORY_BASIC_INFORMATION m{};
    if (!VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m) || m.State != MEM_COMMIT || m.Type != MEM_IMAGE ||
        !(m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return {};
    char path[MAX_PATH]{};
    if (!GetMappedFileNameA(GetCurrentProcess(), m.AllocationBase, path, MAX_PATH - 1)) return {};
    const char* cut = strrchr(path, '\\');
    char out[MAX_PATH + 16];
    snprintf(out, sizeof out, "%s+0x%X", cut ? cut + 1 : path, unsigned(a - DWORD(reinterpret_cast<uintptr_t>(m.AllocationBase))));
    return out;
}

bool AfterCall(DWORD a) {           // the bytes before a return address are a call
    BYTE b[7]{};
    SIZE_T got = 0;
    if (a < 0x10007 || !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a - 7), b, 7, &got) || got != 7) return false;
    if (b[2] == 0xE8) return true;
    for (int n = 2; n <= 7; ++n) if (b[7 - n] == 0xFF && (b[8 - n] >> 3 & 7) == 2) return true;
    return false;
}

void LetGo() {
    ClipCursor(nullptr);
    if (const HWND w = g_window.load(); w && IsWindow(w)) {
        SetWindowPos(w, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
        ShowWindowAsync(w, SW_FORCEMINIMIZE);
    }
}

DWORD WINAPI Run(void*) {
    constexpr DWORD kStep = 250;
    unsigned seen = g_beats.load();
    double still = 0;
    Act done = Act::None;
    ULONGLONG read = 0;
    bool wasLeaving = false;
    for (;;) {
        Sleep(kStep);               // counted in steps, not by the clock: a PC that slept is not a game that hangs
        IO_COUNTERS io{};
        GetProcessIoCounters(GetCurrentProcess(), &io);
        const ULONGLONG fresh = io.ReadTransferCount - read;
        read = io.ReadTransferCount;
        const unsigned beats = g_beats.load();
        const bool leaving = g_leaving.load();
        if (IsDebuggerPresent()) { still = 0; continue; }
        if (beats != seen || leaving != wasLeaving) {
            if (done != Act::None) Write("the game goes on");
            seen = beats; wasLeaving = leaving; still = 0; done = Act::None;
            continue;
        }
        if (!leaving) {
            // A window that answers is no hang: a message box, a window being dragged, a game left in the background.
            const HWND w = g_window.load();
            if (!w || !IsWindow(w)) { still = 0; continue; }
            if (fresh > 512 * 1024) continue;                      // it is loading
            if (still >= kNote - 0.5 && !IsHungAppWindow(w)) continue;
        }
        still += kStep / 1000.0;
        const Act act = Next(still, leaving, done);
        if (act == Act::None) continue;
        done = act;
        char line[160];
        snprintf(line, sizeof line, "%s for %.0f s; last: %s; ", leaving ? "quitting" : "no picture", still, g_mark.load());
        const std::string where = Where(g_thread, 40);
        Write(line + (where.empty() ? std::string("the game's thread is gone") : where));
        if (act == Act::LetGo) { LetGo(); Write("mouse and screen given back"); }
        if (act == Act::End) {
            LetGo();
            Write("ending the game");
            TerminateProcess(GetCurrentProcess(), 0);
        }
    }
}

} // namespace

std::string Where(void* thread, int most) {
    static std::atomic_flag s_busy = ATOMIC_FLAG_INIT;
    static Sample s;
    if (!thread || GetThreadId(thread) == GetCurrentThreadId() || s_busy.test_and_set()) return {};   // (its own would stop for good)
    std::string out;
    s = {};
    if (Take(thread, s)) {
        out = Name(s.eip);
        if (out.empty()) out = "?";
        int n = 0;
        for (DWORD i = 0; i < s.size && n < most; ++i) {
            const DWORD a = s.at[i];
            if (a < 0x10000 || !AfterCall(a)) continue;
            const std::string name = Name(a);
            if (name.empty()) continue;
            out += " < " + name;
            ++n;
        }
    }
    s_busy.clear();
    return out;
}

void* GameThread() { return g_thread; }

void Start(void* window, const std::wstring& dir) {
    g_window = static_cast<HWND>(window);
    if (g_thread) return;
#ifdef SCIT_BLIZZARD_BUILD
    g_file = dir + L"\\scit-blizzard.freeze.txt";
#elif defined(SCIT_DEFINITIVE_BUILD)
    g_file = dir + L"\\santa-rosso.freeze.txt";
#else
    g_file = dir + L"\\scit-enhanced.freeze.txt";
#endif
    g_threadId = GetCurrentThreadId();
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_thread, 0, FALSE, DUPLICATE_SAME_ACCESS)) { g_thread = nullptr; return; }
    if (const HANDLE t = CreateThread(nullptr, 256 * 1024, Run, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr)) CloseHandle(t);
}

void Beat() { g_beats.fetch_add(1, std::memory_order_relaxed); }
void Mark(const char* where) { g_mark = where; }
void Leaving(bool yes) { g_leaving = yes; }
void Ended() { g_mark = "the game's own end"; }

} // namespace scit::performance::watchdog
