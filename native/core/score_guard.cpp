// See score_guard.hpp. The game sends scores from one place (0x62A682: ISteamUserStats v012, vtable +0x7C) and ignores
// the result, so one that isn't sent changes nothing else. ENGINE_NOTES has the details.
#include "core/score_guard.hpp"
#include "core/leaderboard_guard.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "hooks/hook_manager.hpp"

#include <windows.h>

#include <cstring>

namespace scit::core::score_guard {
namespace {

using diagnostics::LogLevel;
constexpr int kModEpisode = 6;   // the mod's own levels play as episode 6

bool g_tainted = false, g_tried = false;
double g_nextTry = 0;
uintptr_t g_orig = 0;

// __thiscall with the arguments on the stack = __fastcall with an unused edx. SteamAPICall_t (64 bits) in edx:eax.
using UploadFn = uint64_t(__fastcall*)(void* self, void* edx, uint64_t board, int method, int32_t score, const int32_t* details, int count);
uint64_t __fastcall Upload(void* self, void* edx, uint64_t board, int method, int32_t score, const int32_t* details, int count) {
    if (g_tainted) {
        diagnostics::Logger::Instance().Log(LogLevel::Info, "leaderboard", "score %d not sent: the mod changed the gameplay since the game was started", int(score));
        return 0;   // k_uAPICallInvalid
    }
    return reinterpret_cast<UploadFn>(g_orig)(self, edx, board, method, score, details, count);
}

// The game's steam_api.dll has a plain function that calls the same slot: only if it says +0x7C is this the right one.
bool SlotIsRight(const uint8_t* flat) {
    __try {
        for (int i = 0; i < 48; ++i) if (flat[i] == 0x8B && flat[i + 1] == 0x40 && flat[i + 2] == kUploadSlot * 4) return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
void** Vtable(void*(__cdecl* stats)()) {
    __try {
        void* s = stats();
        return s ? *static_cast<void***>(s) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

void Install() {
    const double now = double(GetTickCount64()) / 1000.0;
    if (g_orig || g_tried || now < g_nextTry) return;
    g_nextTry = now + 1.0;   // Steam may not be ready yet
    HMODULE m = GetModuleHandleW(L"steam_api.dll");
    if (!m) return;
    auto* stats = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(m, "SteamAPI_SteamUserStats_v012"));
    const auto* flat = reinterpret_cast<const uint8_t*>(GetProcAddress(m, "SteamAPI_ISteamUserStats_UploadLeaderboardScore"));
    if (!stats || !flat || !SlotIsRight(flat)) {
        g_tried = true;
        diagnostics::Logger::Instance().Log(LogLevel::Warn, "leaderboard", "this steam_api.dll isn't the known one: scores can't be held back");
        return;
    }
    void** vt = Vtable(stats);
    if (!vt) return;
    g_tried = true;
    const bool ok = Hook(vt);
    diagnostics::Logger::Instance().Log(ok ? LogLevel::Info : LogLevel::Warn, "leaderboard", ok ? "score guard ready" : "score guard could not be installed");
}

} // namespace

bool Hook(void** vtable) {
    return hooks::HookManager::Instance().InstallVtableHook("steam_upload_score", "leaderboard", vtable, kUploadSlot, reinterpret_cast<uintptr_t>(&Upload), &g_orig);
}

bool Spoils(bool inLevel, int episode, bool settingsClean) { return inLevel && (episode == kModEpisode || !settingsClean); }
void Note(bool spoils) {
    if (!spoils || g_tainted) return;
    g_tainted = true;
    diagnostics::Logger::Instance().Log(LogLevel::Info, "leaderboard", "the mod changes the gameplay here: no scores are sent until the game is started again");
}
bool Tainted() { return g_tainted; }

void Frame(const ModConfig& c) {
    if (!game::CallsReady()) return;
    Install();
    if (g_tainted || !game::InLevel()) return;
    int episode = 0, level = 0;
    game::SessionLevel(episode, level);
    Note(Spoils(true, episode, EvaluateLeaderboardCompatibility(c).leaderboard_compatible));
}

} // namespace scit::core::score_guard
