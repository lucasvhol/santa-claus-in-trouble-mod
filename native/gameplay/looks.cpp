// See looks.hpp.
#include "gameplay/looks.hpp"
#include "core/config.hpp"
#include "core/instance.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/random_chapter.hpp"
#include "random/hard_version.hpp"
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace scit::gameplay::looks {
namespace {
std::atomic<int> g_level{ 0 };        // the level whose files were opened last (201, 601)
std::atomic<int> g_file{ 0 };         // and the number of its other look (201, 71601), 0: as it is

bool Exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// "...\levels\201.dat" -> "...\looks\201.dat"
bool Switch(const std::wstring& path, std::wstring& out) {
    int level = 0;
    std::wstring above, end;
    if (!LevelFile(path, level, above, end)) return false;
    const bool rosso = level > 600 && level < 605 && scit::random::IsRosso(random_chapter::CurrentHard());
    const int id = rosso ? random_chapter::CurrentHard() * 1000 + level : level;
    const std::wstring folder = above + L"looks\\" + (id < 100 ? L"0" : L"") + (id < 10 ? L"0" : L"") + std::to_wstring(id);
    const bool other = core::PluginMain::Instance().GetConfig().hd_levels == rosso && Exists(folder + L".dat") && Exists(folder + L".lmd");
    if (g_level.exchange(level) != level || g_file.load() != (other ? id : 0))
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "looks", "level %03d: %s", level, other ? rosso ? "in HD" : "with the old games' pieces" : "as it is");
    g_file = other ? id : 0;
    if (!other) return false;
    out = folder + end;
    return Exists(out);
}
int Shown() {
    int e = 0, l = 0;
    return game::SessionLevel(e, l) && e * 100 + l == g_level.load() ? g_file.load() : 0;
}
} // namespace

void Install() { if (core::kDefinitive) core::instance::SetFileSwitch(&Switch); }
bool LevelFile(const std::wstring& path, int& level, std::wstring& above, std::wstring& ending) {
    const size_t n = path.size();
    if (n < 14 || path[n - 4] != L'.' || (path[n - 8] != L'\\' && path[n - 8] != L'/') || _wcsnicmp(path.c_str() + n - 14, L"levels", 6) != 0) return false;
    if (n > 14 && path[n - 15] != L'\\' && path[n - 15] != L'/') return false;
    int v = 0;
    for (size_t i = n - 7; i < n - 4; ++i) { if (path[i] < L'0' || path[i] > L'9') return false; v = v * 10 + int(path[i] - L'0'); }
    const wchar_t* end = path.c_str() + n - 4;
    if (_wcsicmp(end, L".dat") && _wcsicmp(end, L".lmd") && _wcsicmp(end, L".txt")) return false;
    level = v; above = path.substr(0, n - 14); ending = end;
    return true;
}
bool Here(bool rosso) {
    static int there[2] = { -1, -1 };
    int& t = there[rosso];
    if (t < 0) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring d = exe;
        t = Exists(d.substr(0, d.find_last_of(L"\\/")) + (rosso ? L"\\bin_win32\\looks\\71601.dat" : L"\\bin_win32\\looks\\201.dat"));
    }
    return t != 0;
}
bool Swapped() { return Shown() != 0; }
bool Old() { return core::kDefinitive && game::LevelShown() && Swapped() != heroes::RossoLevel(); }
int TypeStep() {   // as the importer numbers them: 2048 those of 2005 first, 4096 of 2002 first, 6144 in HD
    const int f = Shown(), c = f / 100;
    return !f ? 0 : f > 1000 ? 6144 : c == 0 || c == 1 || c == 4 ? 4096 : 2048;
}
bool Page(const char* name, uint32_t length, char out[16]) {
    const int f = g_file.load();
    if (!f || length != 12 || strncmp(name, "lmaps_", 6) != 0 || name[9] != '_') return false;
    if ((name[6] - '0') * 100 + (name[7] - '0') * 10 + name[8] - '0' != g_level.load()) return false;
    std::snprintf(out, 16, "look_%03d_%.2s", f, name + 10);
    return true;
}
}  // namespace scit::gameplay::looks
