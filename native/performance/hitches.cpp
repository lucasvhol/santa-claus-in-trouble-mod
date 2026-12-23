#include "performance/hitches.hpp"

#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "menu/native_menu.hpp"
#include "performance/pacer.hpp"
#include "performance/watchdog.hpp"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <string>

namespace scit::performance::hitches {
namespace {

constexpr int kMaxLines = 60;

std::atomic<int> g_made[3];
int g_hz = 0;
bool g_vsync = false;
HitchMeter g_meter;
int g_lines = 0;
int g_skip = 0;              // pictures left to ignore after a load or a pause
void* g_level = nullptr;
double g_total = 0.0, g_worst = 0.0;
int g_frames = 0, g_by[4] = {};
uint64_t g_cycles = 0, g_tsc = 0, g_reads = 0, g_readBytes = 0;

// v46: the part of the mod's work that took longest.
const char* g_step = nullptr;
const char* g_slowStep = nullptr;
double g_stepAt = 0.0, g_slowMs = 0.0;

double Ms() {
    static const double k = [] { LARGE_INTEGER f{}; QueryPerformanceFrequency(&f); return 1000.0 / double(f.QuadPart); }();
    LARGE_INTEGER n{};
    QueryPerformanceCounter(&n);
    return double(n.QuadPart) * k;
}

// v46: a second thread that only wakes every few ms. Late together with the game = the whole PC (or the whole game) stood
// still; on time = the game's thread waited for something of its own.
std::atomic<double> g_beat{ 0.0 }, g_beatGap{ 0.0 };
// v98: and it looks where the game stands when a picture in a level takes much longer than the others (a few times only).
std::atomic<double> g_shown{ 0.0 }, g_slowAfter{ 0.0 };   // the last picture; 0: do not look
std::atomic<int> g_looks{ 10 };
std::mutex g_stoodLock;
std::string g_stood;
DWORD WINAPI Beat(void*) {
    double looked = 0.0;
    double last = Ms();
    for (;;) {
        Sleep(4);
        const double now = Ms();
        if (now - last > g_beatGap.load()) g_beatGap = now - last;
        g_beat = last = now;
        const double shown = g_shown.load(), after = g_slowAfter.load();
        if (after <= 0.0 || shown == looked || now - shown < after || g_looks.load() <= 0) continue;
        looked = shown;
        std::string at = watchdog::Where(watchdog::GameThread(), 14);
        std::lock_guard<std::mutex> l(g_stoodLock);
        g_stood = std::move(at);
    }
}

bool Foreground() {
    DWORD pid = 0;
    if (const HWND w = GetForegroundWindow()) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

} // namespace

void Step(const char* name) {
    const double now = Ms();
    if (g_step && now - g_stepAt > g_slowMs) { g_slowMs = now - g_stepAt; g_slowStep = g_step; }
    g_step = name;
    g_stepAt = now;
}

void Created(Made what) { ++g_made[int(what)]; }

void ScreenSet(int hz, bool vsync) {
    if (hz != g_hz || vsync != g_vsync)
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames", "screen %d Hz, vsync %s", hz, vsync ? "on" : "off");
    g_hz = hz;
    g_vsync = vsync;
}
int ScreenHz() { return g_hz; }
bool Vsync() { return g_vsync; }

void Summary() {
    if (g_frames > 600) {
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames",
            "%.0f s played at %.1f pictures a second, %d stutters (game %d, mod %d, screen %d, limiter %d), the longest %.0f ms",
            g_total / 1000.0, g_frames * 1000.0 / g_total, g_by[0] + g_by[1] + g_by[2] + g_by[3], g_by[0], g_by[1], g_by[2], g_by[3], g_worst);
    }
    g_total = g_worst = 0.0;
    g_frames = 0;
    for (int& n : g_by) n = 0;
}

int g_taken = 0;   // see Taken
double g_takenMs = 0.0, g_takenWait = 0.0;
int Taken(double& ms, double& waited) {
    const int n = g_taken;
    ms = n ? g_takenMs / n : 0.0;
    waited = n ? g_takenWait / n : 0.0;
    g_taken = 0; g_takenMs = g_takenWait = 0.0;
    return n;
}

void Frame(double game, double modBefore, double modAfter, double screen, double limiter) {
    const double mod = modBefore + modAfter;
    // What this thread and the disk did since the last picture.
    ULONG64 cycles = 0;
    QueryThreadCycleTime(GetCurrentThread(), &cycles);
    const uint64_t tsc = __rdtsc();
    IO_COUNTERS io{};
    GetProcessIoCounters(GetCurrentProcess(), &io);
    const double busy = g_tsc && tsc > g_tsc ? double(cycles - g_cycles) / double(tsc - g_tsc) : 0.0;
    const unsigned reads = unsigned(io.ReadOperationCount - g_reads), kb = unsigned((io.ReadTransferCount - g_readBytes) / 1024);
    g_cycles = cycles; g_tsc = tsc; g_reads = io.ReadOperationCount; g_readBytes = io.ReadTransferCount;
    int made[3];
    for (int i = 0; i < 3; ++i) made[i] = g_made[i].exchange(0);
    static const HANDLE s_beat = [] { g_beat = Ms(); return CreateThread(nullptr, 64 * 1024, Beat, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr); }();
    const double pause = s_beat ? std::max(g_beatGap.exchange(0.0), Ms() - g_beat.load()) : 0.0;
    const char* slow = g_slowStep ? g_slowStep : "-";
    const double slowMs = g_slowMs;
    g_slowStep = nullptr;
    g_slowMs = 0.0;
    const double logMs = diagnostics::Logger::Instance().TakeWriteMs();

    std::string stood;
    { std::lock_guard<std::mutex> l(g_stoodLock); stood.swap(g_stood); }
    g_slowAfter = 0.0;
    g_shown = Ms();
    const bool inLevel = game::Ready() && game::InLevel();
    void* level = inLevel ? game::Level() : nullptr;
    if (level != g_level) {
        Summary();
        g_level = level;
        g_meter.Reset();
        g_skip = 200;
    }
    if (!inLevel) return;
    if (game::Paused() || menu::IsOpen()) { g_skip = std::max(g_skip, 30); return; }
    const double parts[4] = { game, mod, screen, limiter };
    const double ms = game + mod + screen + limiter;
    if (g_skip > 0) { --g_skip; return; }
    const double usual = g_meter.Usual();
    const bool hitch = g_meter.Feed(ms);
    if (watchdog::GameThread() && usual > 0.0) g_slowAfter = usual + 3.0;
    ++g_frames;
    g_total += ms;
    ++g_taken; g_takenMs += ms; g_takenWait += limiter;
    if (!hitch || !Foreground()) return;
    g_worst = std::max(g_worst, ms);
    int most = 0;
    for (int i = 1; i < 4; ++i) if (parts[i] > parts[most]) most = i;
    ++g_by[most];
    if (++g_lines > kMaxLines) return;
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames",
        "stutter: %.1f ms (usually %.1f): game %.1f, mod %.1f + %.1f, screen %.1f, limiter %.1f; thread busy %.0f%%, log %.1f ms, %u reads (%u KB), new: %d textures, %d buffers, %d shaders; slowest part of the mod: %s %.1f ms; a second thread paused %.1f ms",
        ms, usual, game, modBefore, modAfter, screen, limiter, busy * 100.0, logMs, reads, kb, made[0], made[1], made[2], slow, slowMs, pause);
    if (!stood.empty() && most == 0) {
        --g_looks;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames", "it stood at %s", stood.c_str());
    }
}

} // namespace scit::performance::hitches
