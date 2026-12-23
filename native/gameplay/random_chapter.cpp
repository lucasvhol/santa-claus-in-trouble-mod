// v9 Random chapter, the game side. See random_chapter.hpp.
#include "gameplay/random_chapter.hpp"
#include "gameplay/looks.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/modes.hpp"
#include "menu/native_menu.hpp"
#include "random/hard_themes.hpp"
#include "random/hard_version.hpp"

#include <Windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace scit::gameplay::random_chapter {
namespace {

using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "random", "%s", buf);
}

std::wstring GameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/"));
}
std::wstring Bin() { return GameDir() + L"\\bin_win32"; }
std::wstring Staging() { return Bin() + L"\\random_next"; }
std::wstring LevelsDir() { return Bin() + L"\\levels"; }
std::wstring TexDir() { return Bin() + L"\\textures"; }
std::wstring CurrentInfoPath() { return LevelsDir() + L"\\random_chapter.txt"; }
std::wstring RecentPath() { return LevelsDir() + L"\\random_recent.txt"; }
std::wstring Builder() { return GameDir() + L"\\scit-levels.exe"; }
std::wstring HardDir(int c) { return Bin() + L"\\hard\\" + std::to_wstring(c); }
// v10: the Random chapter is set aside (the user's call); its code stays, switched off here.
constexpr bool kRandomEnabled = false;
bool Exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// chapter.txt, as scit-levels.exe writes it.
struct Info {
    uint32_t seed = 0;
    std::string sections;
    float exit[5][3] = {};
    bool exitKnown[5] = {};
    float route[5] = {};   // v28: m from the start to the exit (New Hard levels)
    std::string tag;   // the pages' name suffix (lmaps_601_00_<tag>), empty: plain names
    int hard = 0;      // v10: Hard chapter 1-5 (0 = a Random chapter)
    int version = 0;   // v10: Hard design version it was built with
    int crowd = 0;     // the first-person mode's own files are with it (random/blueprint_crowd.inc)
    bool fps = false;  // in bin_win32\\levels: those are the ones in place
};
bool ReadInfo(const std::wstring& path, Info& out) {
    std::ifstream in(path);
    if (!in) return false;
    out = Info{};
    for (std::string line; std::getline(in, line);) {
        std::istringstream ss(line);
        std::string key;
        ss >> key;
        if (key == "seed") ss >> std::hex >> out.seed;
        else if (key == "sections") ss >> out.sections;
        else if (key == "tag") ss >> out.tag;
        else if (key == "hard") ss >> out.hard;
        else if (key == "version") ss >> out.version;
        else if (key == "crowd") ss >> out.crowd;
        else if (key == "fps") out.fps = true;
        else if (key == "route") {
            int n = 0;
            float m = 0;
            if (ss >> n >> m && n >= 601 && n <= 604) out.route[n - 600] = m;
        }
        else if (key == "exit") {
            int n = 0;
            float x = 0, y = 0, z = 0;
            if (ss >> n >> x >> y >> z && n >= 601 && n <= 604) {
                out.exit[n - 600][0] = x; out.exit[n - 600][1] = y; out.exit[n - 600][2] = z;
                out.exitKnown[n - 600] = true;
            }
        }
    }
    return out.seed != 0;
}

bool g_init = false;
HANDLE g_proc = nullptr;
double g_procStart = 0.0, g_retryAt = 0.0, g_lastNow = 0.0;
int g_fails = 0;
bool g_ready = false;        // a chapter waits in random_next
bool g_noBuilder = false;
bool g_oldBuilder = false;   // v95: scit-levels.exe builds chapters of another version than this DLL's
Info g_current;              // the chapter in bin_win32\levels
std::string g_notice;
double g_noticeUntil = 0.0;
bool g_skipPending = false;
bool g_hardReady[scit::random::kHardIds] = {};   // v10: bin_win32\hard\<id> holds that chapter, current version
int g_building = 0;          // the Hard chapter being built (0: none / a Random chapter)
int g_want = 0;              // a Hard chapter the player picked before it was ready: built first
bool g_ownPieces = false;    // the pieces of our own are where the game reads them (importer/own_models.hpp): the Advent levels are made of them
// The first-person mode alone plays the mod's own levels with a few creatures more where there are few.
bool Crowded(int c) { return (scit::random::IsAdvent(c) || scit::random::IsHome(c)) && core::BlizzardOnly(core::PluginMain::Instance().GetConfig()); }
bool HardOk(int c) {
    Info i;
    if (scit::random::OfOwnPieces(c) && !g_ownPieces) return false;
    return ReadInfo(HardDir(c) + L"\\chapter.txt", i) && i.hard == c && i.version == scit::random::HardVersionOf(c) && (!Crowded(c) || i.crowd == scit::random::kCrowdBuilder) &&
           Exists(HardDir(c) + L"\\levels\\60" + std::to_wstring(scit::random::FirstLevelOf(c)) + L".dat");
}

// v27: every Hard chapter there is, in the order they are built: the new levels first.
const std::vector<int>& HardIds() {
    static const std::vector<int> ids = [] {
        std::vector<int> v;
        if (core::kDefinitive) {   // the importer's levels are all there is
            for (int id = scit::random::kRosso + 1; scit::random::IsRosso(id); ++id) v.push_back(id);
            return v;
        }
        for (int base : { scit::random::kCut, scit::random::kAdvent, scit::random::kNight, scit::random::kHome })
            for (int c = 1; c <= 7; ++c) if (scit::random::HardExists(base + c) && (!scit::random::OfOwnPieces(base + c) || g_ownPieces)) v.push_back(base + c);
        return v;
    }();
    return ids;
}
// Rosso's chapters come from the importer (scit-rosso.exe), never from scit-levels.exe: only looked for.
void LookForRosso() { for (int id = scit::random::kRosso + 1; scit::random::IsRosso(id); ++id) g_hardReady[id] = HardOk(id); }
std::string HardName(int id) {
    if (scit::random::IsRosso(id)) return scit::random::HardChapterTitle(id);
    return std::string(scit::random::IsCut(id) ? "Blizzard" : scit::random::IsAdvent(id) ? "Advent Calendar" : scit::random::IsNight(id) ? "Long Night" : "The Long Way Home") + " chapter " + std::to_string(scit::random::HardChapterOf(id));
}

void Notify(const std::string& text, double seconds) {
    g_notice = text;
    g_noticeUntil = g_lastNow + seconds;
}

// ---- the lightmap page names ----------------------------------------------------------------------
// Renderer vtable 0x64EBEC, slot +0x50 (0x51E560): create a texture by name (thiscall, 8 arguments, the
// first a std::string). The name is the bare page name the level loader builds ("lmaps_%s_%.2d", 0x691E34).
constexpr uint32_t kRvaRendererCreateSlot = 0x24EC3C;   // 0x64EC3C - 0x400000
constexpr uint32_t kRvaRendererCreate = 0x11E560;
struct MsvcString {                 // std::string, MSVC x86 release layout
    union { char buf[16]; char* ptr; };
    uint32_t size, cap;
    const char* c_str() const { return cap >= 16 ? ptr : buf; }
};
using CreateByNameFn = uint32_t(__fastcall*)(void*, void*, MsvcString*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
CreateByNameFn g_realCreate = nullptr;
char g_tag[4] = {};                 // the installed chapter's page tag (2 characters), read by the hook
bool g_hooked = false;

bool IsRandomPage(const char* n, uint32_t len) {
    // lmaps_60N_PP, N 1-4, PP two digits
    return len == 12 && strncmp(n, "lmaps_60", 8) == 0 && n[8] >= '1' && n[8] <= '4' && n[9] == '_' && n[10] >= '0' && n[10] <= '9' &&
           n[11] >= '0' && n[11] <= '9';
}

uint32_t __fastcall CreateByNameHook(void* self, void* edx, MsvcString* name, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                     uint32_t a6, uint32_t a7, uint32_t a8) {
    if (char other[16]; core::kDefinitive && name && looks::Page(name->c_str(), name->size, other)) {
        MsvcString page{};
        page.size = uint32_t(strlen(other));
        page.cap = 15;
        memcpy(page.buf, other, page.size + 1);
        return g_realCreate(self, edx, &page, a2, a3, a4, a5, a6, a7, a8);
    }
    if (name && g_tag[0] && name->size == 12 && IsRandomPage(name->c_str(), name->size)) {
        MsvcString tagged{};
        memcpy(tagged.buf, name->c_str(), 12);
        tagged.buf[12] = '_';
        tagged.buf[13] = g_tag[0];
        tagged.buf[14] = g_tag[1];
        tagged.buf[15] = 0;
        tagged.size = 15;
        tagged.cap = 15;
        return g_realCreate(self, edx, &tagged, a2, a3, a4, a5, a6, a7, a8);
    }
    return g_realCreate(self, edx, name, a2, a3, a4, a5, a6, a7, a8);
}

void SetTag(const std::string& t) {
    g_tag[0] = t.size() == 2 ? t[0] : 0;
    g_tag[1] = t.size() == 2 ? t[1] : 0;
}

// A tag no page of this game session has had: names the renderer may still hold are never reused.
std::vector<std::string> g_usedTags;
std::string NewTag(const std::string& avoid) {
    static uint32_t n = GetTickCount() * 2654435761u;
    static const char kDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    for (;;) {
        ++n;
        std::string t{ kDigits[(n >> 8) % 36], kDigits[n % 36] };
        if (t == avoid) continue;
        bool used = false;
        for (auto& u : g_usedTags) used |= u == t;
        if (!used) { g_usedTags.push_back(t); return t; }
    }
}

std::string LastLogLine() {
    std::ifstream in((g_building ? HardDir(g_building) : Staging()) + L"\\build.log");
    std::string line, last;
    while (std::getline(in, line)) if (!line.empty()) last = line;
    return last;
}

bool StartProcess(const std::wstring& cmdIn, double now) {
    std::wstring cmd = cmdIn;
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(Builder().c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | IDLE_PRIORITY_CLASS, nullptr,
                        GameDir().c_str(), &si, &pi)) {
        ++g_fails;
        g_retryAt = now + 30.0 * g_fails;
        Log("could not start scit-levels.exe (error %lu)", GetLastError());
        return false;
    }
    CloseHandle(pi.hThread);
    g_proc = pi.hProcess;
    g_procStart = now;
    return true;
}

// v10: the next Hard chapter not built yet (the one the player picked first).
// Which chapters are made without being asked for: Blizzard's own version of the originals in Blizzard, and the mod's own levels where the player
// chose to install them (the installer asks, in either mod).
bool Wanted(int id) {
    const auto& c = core::PluginMain::Instance().GetConfig();
    if (scit::random::IsCut(id)) return c.edition != 1;
    if (scit::random::IsNight(id) && core::BlizzardOnly(c)) return false;
    return c.edition == 0 || c.extra_levels;
}
void LaunchHard(double now) {
    int c = g_want && !g_hardReady[g_want] ? g_want : 0;
    for (int i : HardIds()) if (!c && !g_hardReady[i] && Wanted(i)) c = i;
    if (!c) return;
    CreateDirectoryW((Bin() + L"\\hard").c_str(), nullptr);
    const std::wstring cmd = L"\"" + Builder() + L"\" \"" + GameDir() + L"\" hard " + std::to_wstring(c) + L" \"" + HardDir(c) + L"\"";
    g_building = c;
    if (StartProcess(cmd, now)) Log("building Hard chapter %d in the background", c);
    else g_building = 0;
}

void Launch(double now) {
    if (core::kDefinitive) { g_noBuilder = true; return; }
    if (!Exists(Builder())) {
        if (!g_noBuilder) Log("scit-levels.exe is missing next to the game: Hard chapters can't be built");
        g_noBuilder = true;
        return;
    }
    if (!kRandomEnabled) { LaunchHard(now); return; }
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    const uint32_t seed = uint32_t(t.QuadPart ^ (t.QuadPart >> 32) ^ GetTickCount() ^ 0x5A17u) | 1u;
    CreateDirectoryW(Bin().c_str(), nullptr);
    CreateDirectoryW(Staging().c_str(), nullptr);
    wchar_t seedHex[16];
    swprintf_s(seedHex, L"%08X", seed);
    std::wstring cmd = L"\"" + Builder() + L"\" \"" + GameDir() + L"\" " + seedHex + L" \"" + Staging() + L"\" \"" + RecentPath() + L"\"";
    if (!StartProcess(cmd, now)) return;
    Log("building the next chapter in the background (seed %08X)", seed);
}

void Watch(double now) {
    if (!g_proc) return;
    if (WaitForSingleObject(g_proc, 0) != WAIT_OBJECT_0) return;
    DWORD code = 1;
    GetExitCodeProcess(g_proc, &code);
    CloseHandle(g_proc);
    g_proc = nullptr;
    if (g_building) {
        const int c = g_building;
        g_building = 0;
        g_hardReady[c] = code == 0 && HardOk(c);
        if (g_hardReady[c]) {
            g_fails = 0;
            Log("Hard chapter %d ready (%.0f s)", c, now - g_procStart);
            if (g_want == c) { g_want = 0; Notify(HardName(c) + " is ready", 5.0); }
        } else {
            ++g_fails;
            g_retryAt = now + 30.0 * g_fails;
            // v95: built, but not as this DLL builds it: scit-levels.exe is from another version (d3d9.dll alone was
            // copied in). Every start rebuilt every chapter and none became ready.
            Info built;
            if (code == 0 && ReadInfo(HardDir(c) + L"\\chapter.txt", built) && built.hard == c && built.version != scit::random::HardVersionOf(c)) {
                Log("Hard chapter %d was built as version %d, this d3d9.dll wants %d: scit-levels.exe is not from the same version "
                    "as d3d9.dll (install both, or run the installer)", c, built.version, scit::random::HardVersionOf(c));
                g_fails = 3;   // no use trying again with the same program
                g_oldBuilder = true;
                return;
            }
            g_building = c;   // for LastLogLine
            Log("building Hard chapter %d failed (exit %lu): %s", c, code, LastLogLine().c_str());
            g_building = 0;
        }
        return;
    }
    Info info;
    g_ready = code == 0 && ReadInfo(Staging() + L"\\chapter.txt", info);
    if (g_ready) {
        g_fails = 0;
        Log("next chapter ready (seed %08X, %.0f s)", info.seed, now - g_procStart);
    } else {
        ++g_fails;
        g_retryAt = now + 30.0 * g_fails;
        Log("building the chapter failed (exit %lu): %s", code, LastLogLine().c_str());
    }
}

int MoveAll(const std::wstring& fromDir, const std::wstring& toDir, const wchar_t* pattern) {
    CreateDirectoryW(toDir.c_str(), nullptr);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((fromDir + L"\\" + pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const std::wstring name = fd.cFileName;
        if (name.size() > 4 && name.compare(name.size() - 4, 4, L".tmp") == 0) continue;
        if (MoveFileExW((fromDir + L"\\" + name).c_str(), (toDir + L"\\" + name).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) ++n;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}
void DeleteAll(const std::wstring& dir, const wchar_t* pattern) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\" + pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do DeleteFileW((dir + L"\\" + fd.cFileName).c_str()); while (FindNextFileW(h, &fd));
    FindClose(h);
}

// The staged chapter into bin_win32 (the levels and their own lightmap pages).
bool InstallStaged() {
    Info info;
    if (!ReadInfo(Staging() + L"\\chapter.txt", info)) return false;
    DeleteAll(TexDir(), L"lmaps_60?_*.dds");   // pages of the last chapter (it may have had more)
    const int levels = MoveAll(Staging() + L"\\levels", LevelsDir(), L"60?.*");
    // Each chapter's pages get their own names (see CreateByNameHook): lmaps_601_00_<tag>.dds.
    if (g_hooked) info.tag = NewTag(g_current.tag);
    if (!info.tag.empty()) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((Staging() + L"\\textures\\lmaps_60?_??.dds").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            const std::wstring wt(info.tag.begin(), info.tag.end());
            do {
                std::wstring nm = fd.cFileName;   // lmaps_601_00.dds
                if (nm.size() != 16) continue;
                MoveFileExW((Staging() + L"\\textures\\" + nm).c_str(),
                            (Staging() + L"\\textures\\" + nm.substr(0, 12) + L"_" + wt + L".dds").c_str(), MOVEFILE_REPLACE_EXISTING);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        std::ofstream(Staging() + L"\\chapter.txt", std::ios::app) << "tag " << info.tag << "\n";
    }
    const int pages = MoveAll(Staging() + L"\\textures", TexDir(), L"lmaps_60?_*.dds");
    if (!MoveFileExW((Staging() + L"\\chapter.txt").c_str(), CurrentInfoPath().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) return false;
    g_ready = false;
    g_current = info;
    SetTag(info.tag);
    // Variety: this chapter's sections join the recent ones (the last two chapters), which the next
    // builds only use again when nothing else fits.
    std::vector<std::string> recent;
    {
        std::ifstream in(RecentPath());
        for (std::string l; std::getline(in, l);) if (!l.empty()) recent.push_back(l);
    }
    recent.push_back(info.sections);
    while (recent.size() > 2) recent.erase(recent.begin());
    {
        std::ofstream out(RecentPath(), std::ios::trunc);
        for (auto& l : recent) out << l << "\n";
    }
    Log("chapter %08X in place: %d level files, %d lightmap pages", info.seed, levels, pages);
    return levels >= 12;
}

// v12: the chapter's own look, merged into the four level .txt files in the slot (from the cache's copies,
// so a theme edit in scit-hard-themes.ini shows the next time the chapter starts).
// Rosso's levels keep the light, fog and snow the importer gave them. The day or night over them comes while they are played
// (rendering/backdrop.cpp).
void ApplyRossoLook(int c) {
    for (int l = 1; l <= 4; ++l) {
        const std::wstring name = L"\\60" + std::to_wstring(l) + L".txt";
        std::ifstream in(HardDir(c) + L"\\levels" + name, std::ios::binary);
        if (!in) continue;
        std::ofstream(LevelsDir() + name, std::ios::binary | std::ios::trunc) << in.rdbuf();
    }
}
int g_toneShown = -1;   // v29: what the files in the slot have: 1 the chapter's own look, 0 the original level's, -1 not known
void ApplyHardTheme(int c) {
    if (scit::random::IsRosso(c)) { ApplyRossoLook(c); return; }
    const bool tone = core::PluginMain::Instance().GetConfig().chapter_tone, own = (tone && !scit::random::IsAdvent(c) && !scit::random::IsCut(c)) || scit::random::IsNight(c);   // (chapter_tone: The Long Way Home without its own light)
    g_toneShown = tone;
    const auto look = [c](int level) { return scit::random::Theme(scit::random::IsHome(c) ? c : scit::random::HardChapterOf(c), GameDir(), level); };
    const scit::random::HardTheme t = look(1);
    int n = 0;
    for (int l = 1; l <= 4; ++l) {
        const std::wstring name = L"\\60" + std::to_wstring(l) + L".txt";
        std::ifstream in(HardDir(c) + L"\\levels" + name, std::ios::binary);
        std::stringstream ss;
        if (in) ss << in.rdbuf();
        std::ofstream out(LevelsDir() + name, std::ios::binary | std::ios::trunc);
        if (!out) continue;
        out << (own ? scit::random::ApplyTheme(ss.str(), look(l)) : ss.str());
        ++n;
    }
    char nm[96] = "";
    WideCharToMultiByte(CP_UTF8, 0, t.name.c_str(), -1, nm, sizeof nm, nullptr, nullptr);
    Log("Hard chapter %d look: %s (%d level files)", c, own ? nm : "original colours", n);
}

// v10: Hard chapter c from its cache (bin_win32\hard\<c>) into the episode-6 slot, by copy (the cache
// stays for next time), pages under a fresh tag.
bool InstallHard(int c) {
    Info info;
    const std::wstring dir = HardDir(c);
    if (!ReadInfo(dir + L"\\chapter.txt", info) || info.hard != c) return false;
    for (const auto& folder : { LevelsDir(), TexDir() })
        if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    DeleteAll(TexDir(), L"lmaps_60?_*.dds");
    DeleteAll(LevelsDir(), L"60?.*");
    int levels = 0, pages = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\levels\\60?.*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do levels += CopyFileW((dir + L"\\levels\\" + fd.cFileName).c_str(), (LevelsDir() + L"\\" + fd.cFileName).c_str(), FALSE) != 0;
        while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    info.fps = Crowded(c);
    int crowded = 0;
    for (int l = 1; info.fps && l <= 4; ++l) crowded += CopyFileW((dir + L"\\levels\\fps60" + std::to_wstring(l) + L".dat").c_str(), (LevelsDir() + L"\\60" + std::to_wstring(l) + L".dat").c_str(), FALSE) != 0;
    info.tag = g_hooked ? NewTag(g_current.tag) : std::string();
    const std::wstring wt(info.tag.begin(), info.tag.end());
    h = FindFirstFileW((dir + L"\\textures\\lmaps_60?_??.dds").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring nm = fd.cFileName;   // lmaps_601_00.dds
            if (nm.size() != 16) continue;
            const std::wstring to = info.tag.empty() ? nm : nm.substr(0, 12) + L"_" + wt + L".dds";
            pages += CopyFileW((dir + L"\\textures\\" + nm).c_str(), (TexDir() + L"\\" + to).c_str(), FALSE) != 0;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (!CopyFileW((dir + L"\\chapter.txt").c_str(), CurrentInfoPath().c_str(), FALSE)) return false;
    if (!info.tag.empty()) std::ofstream(CurrentInfoPath(), std::ios::app) << "tag " << info.tag << "\n";
    if (info.fps) std::ofstream(CurrentInfoPath(), std::ios::app) << "fps\n";
    g_current = info;
    SetTag(info.tag);
    ApplyHardTheme(c);
    Log("Hard chapter %d in place: %d level files (%d with more creatures), %d lightmap pages", c, levels, crowded, pages);
    return levels >= (scit::random::IsRosso(c) ? 6 : 12);
}

// v10: files a Random chapter left behind (Random is off): its staging folder, its recent list and, when the
// slot holds a Random chapter, the slot itself.
void RemoveRandomLeftovers() {
    DeleteAll(Staging() + L"\\levels", L"*");
    DeleteAll(Staging() + L"\\textures", L"*");
    DeleteAll(Staging(), L"*.*");
    RemoveDirectoryW((Staging() + L"\\levels").c_str());
    RemoveDirectoryW((Staging() + L"\\textures").c_str());
    const bool had = RemoveDirectoryW(Staging().c_str()) != 0;
    DeleteFileW(RecentPath().c_str());
    if (g_current.seed && !g_current.hard) {
        DeleteAll(LevelsDir(), L"60?.*");
        DeleteAll(TexDir(), L"lmaps_60?_*.dds");
        DeleteFileW(CurrentInfoPath().c_str());
        g_current = Info{};
        SetTag("");
        Log("Random chapter files removed (Random is off in this build)");
    } else if (had) Log("Random chapter staging folder removed");
}

} // namespace

void Install() {
    if (!game::CallsReady()) { Log("unknown game build: Random chapter pages keep plain names"); return; }
    void** slot = game::Rva<void*>(kRvaRendererCreateSlot);
    if (*slot != game::Rva<void>(kRvaRendererCreate)) { Log("renderer table differs: Random chapter pages keep plain names"); return; }
    g_realCreate = reinterpret_cast<CreateByNameFn>(*slot);
    g_hooked = game::PatchPointer(slot, reinterpret_cast<void*>(&CreateByNameHook));
    Log(g_hooked ? "lightmap page names hooked (renderer +0x50)" : "could not hook the renderer: Random chapter pages keep plain names");
}

void Frame(double now) {
    g_lastNow = now;
    if (!g_init) {
        g_init = true;
        ReadInfo(CurrentInfoPath(), g_current);
        SetTag(g_current.tag);
        if (!g_current.tag.empty()) g_usedTags.push_back(g_current.tag);
        if (kRandomEnabled) {
            Info staged;
            g_ready = ReadInfo(Staging() + L"\\chapter.txt", staged);
            if (g_current.seed) Log("chapter on disk: %08X; next chapter %s", g_current.seed, g_ready ? "ready" : "to be built");
        } else {
            RemoveRandomLeftovers();
            int ready = 0;
            const int all = int(HardIds().size());
            for (int c : HardIds()) ready += g_hardReady[c] = HardOk(c);
            if (!core::kDefinitive) LookForRosso();
            Log("Hard chapters ready: %d of %d%s", ready, all, ready < all ? " (the rest are built in the background)" : "");
        }
    }
    Watch(now);
    // v29: the setting changed while a Hard chapter is in place: its next level start shows it.
    if (g_current.hard && g_toneShown >= 0 && g_toneShown != int(core::PluginMain::Instance().GetConfig().chapter_tone)) ApplyHardTheme(g_current.hard);
    bool need = kRandomEnabled ? !g_ready : false;
    if (!kRandomEnabled) for (int c : HardIds()) need |= !g_hardReady[c] && (c == g_want || Wanted(c));   // v112: nothing to build: no look at the disk either
    if (!g_proc && need && !g_noBuilder && g_fails < 3 && now >= g_retryAt) Launch(now);
    // "Skip this Random level": once the menu has closed and the game runs again.
    if (g_skipPending && !menu::IsOpen() && game::InLevel() && game::Paused()) menu::ContinueGame();
    if (g_skipPending && !menu::IsOpen() && game::InLevel() && !game::Paused()) {
        g_skipPending = false;
        int level = 0;
        if (InRandomLevel(&level) && g_current.exitKnown[level]) {
            const game::Vec3 at{ g_current.exit[level][0], g_current.exit[level][1] + 1.0f, g_current.exit[level][2] };
            modes::VoidRun();
            const bool ok = game::Teleport(at);
            Log("level %d skipped: Santa put on the exit (%.1f %.1f %.1f)%s", 600 + level, double(at.x), double(at.y), double(at.z),
                ok ? "" : " - teleport failed");
        }
    }
}

bool Start() {
    const bool haveCurrent = g_current.seed != 0 && Exists(LevelsDir() + L"\\601.dat");
    if (core::PluginMain::Instance().GetConfig().random_replay && haveCurrent) {
        Log("replaying chapter %08X", g_current.seed);
        return true;
    }
    if (g_ready && InstallStaged()) {
        if (!g_proc) { g_fails = 0; Launch(g_lastNow); }   // the one after, while this one plays
        return true;
    }
    if (haveCurrent) {
        Log("the new chapter isn't ready yet: chapter %08X again", g_current.seed);
        Notify("The new Random chapter isn't ready yet - replaying the last one", 5.0);
        return true;
    }
    if (g_noBuilder) Notify("Random chapter: scit-levels.exe is missing (reinstall the mod)", 6.0);
    else if (g_proc) Notify("Preparing the Random chapter... about half a minute, then pick Random again", 6.0);
    else Notify("The Random chapter could not be built (see scit-enhanced.log)", 6.0);
    return false;
}

bool HaveChapters() {
    for (int c : HardIds()) if (g_hardReady[c]) return true;
    return !g_noBuilder;
}

bool StartHard(int c) {
    if (!scit::random::HardExists(c)) return false;
    if (g_hardReady[c]) {
        // The same chapter again: its files are in place already (same pages, same names).
        if (g_current.hard == c && g_current.version == scit::random::HardVersionOf(c) && g_current.fps == Crowded(c) && Exists(LevelsDir() + L"\\604.dat")) { ApplyHardTheme(c); Log("Hard chapter %d again", c); return true; }
        if (InstallHard(c)) return true;
        Notify(HardName(c) + " could not be put in place (see scit-enhanced.log)", 6.0);
        return false;
    }
    if (scit::random::IsRosso(c)) {
        LookForRosso();   // put there while the game runs?
        if (g_hardReady[c] && !core::kDefinitive) Notify(HardName(c) + " is there now: start the game again to play it", 8.0);   // (its pieces are read when the game starts)
        else Notify(HardName(c) + (core::kDefinitive ? " is not here yet: Extras, Add Your Old Games" : std::string(core::BlizzardOnly(core::PluginMain::Instance().GetConfig()) ? " is not here yet: run scit-rosso.exe with your copy of Rosso Rabbit in Trouble" : " is not here yet: New Game, His Own Levels brings it in from your copy")), 8.0);
        g_hardReady[c] = false;
        return false;
    }
    if (scit::random::OfOwnPieces(c) && !g_ownPieces) { Notify(HardName(c) + ": its pieces could not be written to the game folder (see scit-enhanced.log)", 8.0); return false; }
    g_want = c;
    if (g_noBuilder) Notify("The extra chapters: scit-levels.exe is missing (reinstall the mod)", 6.0);
    else if (g_fails >= 3) Notify(HardName(c) + " could not be built (see scit-enhanced.log)", 6.0);
    else if (g_building == c) Notify("Preparing " + HardName(c) + "... about a minute", 6.0);
    else Notify(HardName(c) + " is next to be prepared, then pick it again", 6.0);
    return false;
}

std::wstring HardStatus(int c) {
    if (!scit::random::HardExists(c)) return L"";
    if (g_hardReady[c]) return L"Ready";
    if (scit::random::IsRosso(c)) return L"Not imported";
    if (scit::random::OfOwnPieces(c) && !g_ownPieces) return L"The game folder can't be written to";
    if (g_noBuilder) return L"Builder missing";
    if (g_building == c && g_proc) {
        wchar_t b[48];
        swprintf_s(b, L"Preparing  %.0f s", g_lastNow - g_procStart);
        return b;
    }
    if (g_oldBuilder) return L"Builder out of date";   // v95
    if (g_fails >= 3) return L"Failed (see the log)";
    return L"Waiting";
}

std::wstring HardThemeName(int c) { return scit::random::Theme(c, GameDir()).name; }

void OwnPieces(bool there) { g_ownPieces = there; }

void Tell(const std::string& text, double seconds) { Notify(text, seconds); }

std::string IdText(int id) { return HardName(id); }

std::wstring HardChapterName(int id) {
    const std::string t = scit::random::HardChapterTitle(id);
    return t.empty() ? HardThemeName(id) : std::wstring(t.begin(), t.end());
}

std::wstring HardStageName(int id, int level) {
    const std::string all = scit::random::HardLevelNames(id);
    size_t at = 0;
    for (int i = 1; i < level && at != std::string::npos; ++i) {
        at = all.find(", ", at);
        if (at != std::string::npos) at += 2;
    }
    if (all.empty() || at == std::string::npos) return HardChapterName(id);
    const std::string n = all.substr(at, all.find(", ", at) - at);
    return std::wstring(n.begin(), n.end());
}

int HardId(int c) {
    if (core::PluginMain::Instance().GetConfig().chapter_levels == 6) return scit::random::IsRosso(scit::random::kRosso + c) ? scit::random::kRosso + c : 0;
    if (core::kDefinitive) return 0;
    if (core::PluginMain::Instance().GetConfig().chapter_levels == 8) return scit::random::HardExists(scit::random::kAdvent + c) ? scit::random::kAdvent + c : 0;
    if (core::PluginMain::Instance().GetConfig().chapter_levels == 4) return scit::random::HardExists(scit::random::kHome + c) ? scit::random::kHome + c : 0;
    return 0;
}

int CurrentHard() { return g_current.hard; }

bool InRandomLevel(int* level) {
    int e = 0, l = 0;
    if (!game::InLevel() || !game::SessionLevel(e, l) || e != kEpisode || l < 1 || l > 4) return false;
    if (level) *level = l;
    return true;
}

uint32_t Seed() { return g_current.seed; }

bool ExitOf(int level, float out[3]) {
    if (level < 1 || level > 4 || !g_current.exitKnown[level]) return false;
    for (int k = 0; k < 3; ++k) out[k] = g_current.exit[level][k];
    return true;
}

float RouteOf(int level) { return level < 1 || level > 4 ? 0.f : g_current.route[level]; }

std::wstring Status() {
    wchar_t b[96];
    if (g_noBuilder) return L"scit-levels.exe missing";
    if (g_ready) return L"Ready";
    if (g_proc) { swprintf_s(b, L"Preparing  %.0f s", g_lastNow - g_procStart); return b; }
    if (g_fails >= 3) return L"Failed (see the log)";
    return L"Waiting";
}

std::wstring CurrentText() {
    if (!g_current.seed) return L"None yet";
    wchar_t b[48];
    swprintf_s(b, L"Seed %08X", g_current.seed);
    return b;
}

bool CanSkip() {
    int level = 0;
    return InRandomLevel(&level) && g_current.exitKnown[level];
}
void RequestSkip() { g_skipPending = true; }

std::string Notice(double now) {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=randomnotice.
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "randomnotice");
    }();
    if (preview) return "Preparing the Random chapter... about half a minute, then pick Random again";
    return now < g_noticeUntil ? g_notice : std::string();
}

} // namespace scit::gameplay::random_chapter
