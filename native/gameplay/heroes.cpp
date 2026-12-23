// See heroes.hpp.
#include "gameplay/heroes.hpp"
#include "gameplay/coop.hpp"

#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/random_chapter.hpp"
#include "menu/menu_files.hpp"
#include "random/hard_version.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>

namespace scit::gameplay::heroes {
namespace {

template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "hero", f, a...); }

constexpr Hero kAll[kHeroes] = {
    { "Santa (HD)", "santa_claus_01", "santa_claus_", "santa_claus_01_c" },
    { "Santa (2002)", "classicsanta_01", "classicsanta_", "classicsanta_c" },
    { "Rosso (2004)", "rosso_01", "rosso_", "rosso_c" },
    { "Rosso (enhanced)", "rossoplus_01", "rossoplus_", "rossoplus_c" },
};

constexpr uint32_t kRvaAssign = 0x1AE70;   // std::string::assign(const char*, size)
constexpr uint32_t kRvaLoad = 0x25D50;     // thiscall character->Load(bool complain) ret 4
constexpr uint32_t kRvaProcess = 0x1C4F0;  // thiscall resources->LoadQueued(reporter, every) ret 8
constexpr uint32_t kRvaReadBest = 0x3DF2F, kRvaWriteBestCall = 0x3E132, kRvaWriteBest = 0x4CF30;
constexpr uint32_t kSessionResources = 0x50, kSessionSettings = 0x38, kSettingsModel = 0xC4;
constexpr uint32_t kCharPrefix = 0x9DC, kCharClips = 0x13B8, kCharModel = 0x158C, kCharInstance = 0x1590;   // the clips: 0x9D8 + 0x9E0

using LoadFn = bool(__fastcall*)(void*, void*, int);
using ProcessFn = void(__fastcall*)(void*, void*, void*, int);
using AssignFn = void*(__fastcall*)(void*, void*, const char*, size_t);
int g_playing = kSanta;
bool g_menu = false;      // the main menu shows: Santa stands there, and Rosso beside him (importer: MenuScene)
int g_asked = 0;          // the chapter asked for last; 0: go by the session
bool g_ready = false, g_failed[kHeroes]{};

// What the game keeps of a hero in its one character: the model, its instance and eight clips. Its own loader (0x425D50) fills
// what is empty, so another hero is: these put aside, the names changed, the loader called. They stay loaded for the way back.
struct Parts { void* model = nullptr; void* instance = nullptr; void* clips[8]{}; };
Parts g_parts[kHeroes];

std::wstring GameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/"));
}
std::wstring LoosePath(const std::string& name) {
    std::wstring p = GameDir() + L"\\bin_win32\\" + std::wstring(name.begin(), name.end());
    std::replace(p.begin(), p.end(), L'/', L'\\');
    return p;
}

Parts Take(uint8_t* c) {
    Parts p;
    p.model = *reinterpret_cast<void**>(c + kCharModel);
    p.instance = *reinterpret_cast<void**>(c + kCharInstance);
    memcpy(p.clips, c + kCharClips, sizeof p.clips);
    return p;
}
void Put(uint8_t* c, const Parts& p) {
    *reinterpret_cast<void**>(c + kCharModel) = p.model;
    *reinterpret_cast<void**>(c + kCharInstance) = p.instance;
    memcpy(c + kCharClips, p.clips, sizeof p.clips);
}
bool NameOk(const uint8_t* s) {   // a std::string of a likely length
    const uint32_t n = *reinterpret_cast<const uint32_t*>(s + 0x10), room = *reinterpret_cast<const uint32_t*>(s + 0x14);
    return n >= 2 && n <= 64 && room >= 15 && room >= n && room < 4096;
}

// 1 done, 0 the files did not load (the hero before is back), -1 not what is expected there (nothing written).
int Change(uint8_t* c, const char* model, size_t modelSize, const Hero& to, const Hero& from, const char* fromModel, size_t fromSize, Parts& have, Parts& old) {
    static const uint8_t kSig[] = { 0x55, 0x8B, 0xEC };
    __try {
        if (memcmp(game::Rva<uint8_t>(kRvaAssign), kSig, sizeof kSig) || memcmp(game::Rva<uint8_t>(kRvaLoad), kSig, sizeof kSig)) return -1;
        auto* session = *reinterpret_cast<uint8_t**>(c + 0x0C);
        auto* settings = *reinterpret_cast<uint8_t**>(session + kSessionSettings);
        uint8_t *nameM = settings + kSettingsModel, *nameP = c + kCharPrefix;
        if (!NameOk(nameM) || !NameOk(nameP)) return -1;
        const auto assign = reinterpret_cast<AssignFn>(game::Rva(kRvaAssign));
        const auto load = reinterpret_cast<LoadFn>(game::Rva(kRvaLoad));
        const auto process = reinterpret_cast<ProcessFn>(game::Rva(kRvaProcess));
        old = Take(c);
        assign(nameM, nullptr, model, modelSize);
        assign(nameP, nullptr, to.prefix, strlen(to.prefix));
        Put(c, have);
        // The first call only puts the files in the resource manager's queue, the second one takes them from it. (0: a file
        // that is missing is not a fatal message.) The progress reporter has nothing to tell.
        static uint8_t quiet[0x40]{};
        void* reporter[2] = { nullptr, quiet };
        load(c, nullptr, 0);
        process(*reinterpret_cast<void**>(session + kSessionResources), nullptr, reporter, 1000);
        load(c, nullptr, 0);
        have = Take(c);
        bool all = have.model && have.instance;
        for (void* clip : have.clips) all &= clip != nullptr;
        if (all) return 1;
        assign(nameM, nullptr, fromModel, fromSize);
        assign(nameP, nullptr, from.prefix, strlen(from.prefix));
        Put(c, old);
        load(c, nullptr, 0);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}

// ---- the best times in the game's save: one for each chapter and level (chapter << 8 | level), and all Rosso's chapters are
// played in chapter 6. Their own numbers (71-76) keep them apart there. ----
uint32_t __fastcall RecordKey(const uint32_t* session) {
    uint32_t v = session[game::kSessLevel / 4];
    if ((v & 0xFFFF) == uint32_t(random_chapter::kEpisode) && scit::random::IsRosso(random_chapter::CurrentHard())) v = (v & 0xFFFF0000) | uint32_t(random_chapter::CurrentHard());
    return v;
}
// In the window after a level, in place of: mov ecx, [ecx + 14h] / mov eax, ecx. (edx is in use there.)
__declspec(naked) void ReadKeyThunk() {
    __asm {
        push edx
        call RecordKey
        pop edx
        mov ecx, eax
        ret
    }
}
using WriteBestFn = bool(__fastcall*)(void*, void*, uint32_t, int, int);
bool __fastcall WriteBest(void* profile, void*, uint32_t level, int points, int seconds) {
    if (coop::Active()) return false;   // a level played together isn't your own best (the game doesn't look at the answer)
    if (const uint8_t* session = game::Session()) level = RecordKey(reinterpret_cast<const uint32_t*>(session));
    return reinterpret_cast<WriteBestFn>(game::Rva(kRvaWriteBest))(profile, nullptr, level, points, seconds);
}
bool KeepRecordsApart() {
    static const uint8_t kRead[] = { 0x8B, 0x49, 0x14, 0x8B, 0xC1 };
    uint8_t* at = game::Rva<uint8_t>(kRvaReadBest);
    if (memcmp(at, kRead, sizeof kRead) || !game::PatchCall(kRvaWriteBestCall, kRvaWriteBest, reinterpret_cast<void*>(&WriteBest))) return false;
    uint8_t call[5] = { 0xE8 };
    const int32_t rel = int32_t(reinterpret_cast<uint8_t*>(&ReadKeyThunk) - (at + 5));
    memcpy(call + 1, &rel, 4);
    DWORD old = 0;
    if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(at, call, 5);
    VirtualProtect(at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 5);
    return true;
}

void Switch() {
    const int want = Wanted();
    uint8_t* c = game::Player();
    if (!g_ready || !c || want == g_playing || g_failed[want]) return;
    const std::string model = std::string(kAll[want].model) + ".crf", was = std::string(kAll[g_playing].model) + ".crf";
    Parts old;
    const int r = Change(c, model.c_str(), model.size(), kAll[want], kAll[g_playing], was.c_str(), was.size(), g_parts[want], old);
    if (r > 0) {
        g_parts[g_playing] = old;
        g_playing = want;
        Log("playing as %s", kAll[want].name);
        return;
    }
    g_failed[want] = true;
    if (r < 0) g_ready = false;
    Log(r < 0 ? "the character looks different from what is expected: %s can't come" : "%s did not load: the hero before stays", kAll[want].name);
}

} // namespace

const Hero& At(int i) { return kAll[std::clamp(i, 0, kHeroes - 1)]; }

bool Here(int i) {
    if (i == kSanta) return true;
    if (i < 0 || i >= kHeroes) return false;
    static int known[kHeroes]{};   // looked up once: asked for every frame
    if (known[i]) return known[i] > 0;
    known[i] = -1;
    for (const std::string& n : { std::string("assets/") + kAll[i].model + ".crf", std::string("assets/") + kAll[i].prefix + "walk_loop_01.caf",
                                  std::string("textures/") + kAll[i].picture + ".dds" })
        if (GetFileAttributesW(LoosePath(n).c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    known[i] = 1;
    return true;
}

bool RossoLevel() {
    int e = 0, l = 0;
    return game::SessionLevel(e, l) && e == random_chapter::kEpisode && scit::random::IsRosso(random_chapter::CurrentHard());
}

int Wanted() {
    if (!core::kDefinitive) return kSanta;
    const auto& c = core::PluginMain::Instance().GetConfig();
    const bool there = g_asked ? g_asked == random_chapter::kEpisode && scit::random::IsRosso(random_chapter::CurrentHard()) : RossoLevel();
    const bool rosso = !g_menu && (c.hero == 2 || (c.hero == 0 && there));
    const int want = rosso ? (c.rosso_look ? kRossoPlus : kRosso) : c.santa_look == 0 ? kClassicSanta : kSanta;
    if (Here(want)) return want;
    return rosso && Here(kRosso) ? kRosso : kSanta;
}

void Asked(int episode) {
    if (!core::kDefinitive) return;
    g_asked = episode;
    Switch();
    g_asked = 0;
}
void Frame() {
    if (!core::kDefinitive) return;
    if (game::InLevel()) { Switch(); return; }
    static int shown = 0;
    shown = game::WindowVisible(game::kDeskMainMenu) ? shown + 1 : 0;
    if (shown < 3) return;
    g_menu = true;
    Switch();
    g_menu = false;
}
int Playing() { return g_playing; }

bool ReadAsset(const std::string& name, std::string& out) {
    std::ifstream f(LoosePath(name), std::ios::binary);
    if (f) {
        std::ostringstream ss;
        ss << f.rdbuf();
        out = ss.str();
        return !out.empty();
    }
    return menu::PakReadFile(GameDir() + (name.rfind("textures/", 0) == 0 ? L"\\data_textures_win32.pak" : L"\\data_assets_win32.pak"), name, out);
}

void Install() {
    if (!core::kDefinitive || !game::CallsReady()) return;
    g_ready = true;
    Log("heroes: Santa 2002 %s, Rosso %s, Rosso enhanced %s",
        Here(kClassicSanta) ? "here" : "missing", Here(kRosso) ? "here" : "missing", Here(kRossoPlus) ? "here" : "missing");
    if (!KeepRecordsApart()) Log("%s", "the best times are kept elsewhere than expected: Rosso's chapters share them");
}

} // namespace scit::gameplay::heroes
