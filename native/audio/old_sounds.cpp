// See old_sounds.hpp.
#include "audio/old_sounds.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/heroes.hpp"
#include "menu/native_menu.hpp"
#include <windows.h>
#include <array>
#include <cstdlib>
#include <mutex>
#include <string>
#include <unordered_map>

namespace scit::audio::old_sounds {
namespace {
std::mutex g_lock;
struct Twins { std::array<void*, kPacks> of{}; std::string name; };
std::unordered_map<void*, Twins> g_twins;   // the game's sound -> the old games' of that name
int g_count[kPacks]{};

const std::string& Dir() {
    static const std::string dir = [] {
        char exe[MAX_PATH]{};
        GetModuleFileNameA(nullptr, exe, MAX_PATH);
        const std::string d = exe;
        return d.substr(0, d.find_last_of("\\/")) + "\\scit-sounds\\";
    }();
    return dir;
}
const char* const kFolder[kPacks] = { "", "rosso", "classic" };
bool Exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
}  // namespace

bool Here(int pack) {
    static int known[kPacks] = { 1, 0, 0 };   // looked up once
    if (pack < 0 || pack >= kPacks) return false;
    if (!known[pack]) known[pack] = Exists(Dir() + kFolder[pack] + "\\santa_jump_01.wav") ? 1 : -1;
    return known[pack] > 0;
}

void OnCreate(void* system, const char* name, unsigned mode, void* sound, CreateFn create) {
    constexpr unsigned kInMemory = 0x800u | 0x10000000u;   // OPENMEMORY, OPENMEMORY_POINT: the name is no name
    if (!name || !sound || !create || (mode & kInMemory)) return;
    const std::string n = name;
    const size_t cut = n.find_last_of("\\/");
    const std::string file = cut == std::string::npos ? n : n.substr(cut + 1);
    Twins twins;
    twins.name = file;
    bool any = false;
    for (int p = kRosso; p < kPacks; ++p) {
        const std::string path = Dir() + kFolder[p] + "\\" + file;
        if (!Here(p) || !Exists(path)) continue;
        alignas(8) char ex[148]{};                       // FMOD_CREATESOUNDEXINFO: its size, and "not through the game's own file system"
        *reinterpret_cast<int*>(ex) = int(sizeof ex);
        *reinterpret_cast<int*>(ex + 128) = 1;
        if (create(system, path.c_str(), mode, ex, &twins.of[size_t(p)]) != 0) twins.of[size_t(p)] = nullptr;
        else { any = true; ++g_count[p]; }
    }
    if (!any) return;
    std::lock_guard<std::mutex> l(g_lock);
    g_twins[sound] = twins;
}

int PackNow() {
    // (The choice is the Definitive edition's; the other mods have each game's own.)
    const int want = core::kDefinitive ? core::PluginMain::Instance().GetConfig().sound_source : 0;
    const int pack = want == 1 ? kHd : want == 2 ? kRosso : want == 3 ? kClassic : gameplay::heroes::RossoLevel() ? kRosso : menu::OldPlaying() ? kClassic : kHd;
    return Here(pack) ? pack : kHd;
}

void* For(void* sound) {
    const int pack = PackNow();
    static int said = -1;
    if (pack != said) {
        said = pack;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "sound", "effects: %s (%d of them)", pack == kRosso ? "Rosso's game" : pack == kClassic ? "the game of 2002" : "the HD game", g_count[pack]);
    }
    if (pack == kHd) return sound;
    std::lock_guard<std::mutex> l(g_lock);
    const auto it = g_twins.find(sound);
    void* mine = it == g_twins.end() ? nullptr : it->second.of[size_t(pack)];
    static const bool check = std::getenv("SCIT_CHECK") != nullptr;
    if (mine && check) diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "sound", "%s of %s", it->second.name.c_str(), kFolder[pack]);
    return mine ? mine : sound;
}
}  // namespace scit::audio::old_sounds
