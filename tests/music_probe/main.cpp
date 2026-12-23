// Developer check (not in ctest; needs the game folder): opens the player's soundtrack files with the game's own
// fmod.dll exactly as the mod's music player does (148-byte FMOD_CREATESOUNDEXINFO, ignoresetfilesystem = 1),
// on a silent output. Prints the FMOD result and length of each file.
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {
using PFN_Create = int(__stdcall*)(void** system);
using PFN_SetOutput = int(__stdcall*)(void* system, int output);
using PFN_Init = int(__stdcall*)(void* system, int maxch, unsigned flags, void* extra);
using PFN_CreateStream = int(__stdcall*)(void* system, const char* name, unsigned mode, void* exinfo, void** sound);
using PFN_GetLength = int(__stdcall*)(void* sound, unsigned* len, unsigned unit);
using PFN_Release = int(__stdcall*)(void* p);

std::wstring FindGameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    for (int up = 0; up < 6; ++up) {
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        if (GetFileAttributesW((dir + L"\\fmod.dll").c_str()) != INVALID_FILE_ATTRIBUTES) return dir;
    }
    return {};
}
// v36: `music_probe --switch`: the mod's own player on the real FMOD, through menus, levels and soundtracks. The slowest
// frame shows whether a change holds up the game. The "game track" is one of the player's files.
double Clock() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return double(c.QuadPart) / double(f.QuadPart);
}
const char* g_slowCall = "";   // the slowest call into FMOD since it was last set to 0
double g_slowest = 0;
template <class F> auto Timed(const char* what, F f) {
    const double t = Clock();
    const auto r = f();
    if (const double d = Clock() - t; d > g_slowest) { g_slowest = d; g_slowCall = what; }
    return r;
}
bool g_level = false;
std::string g_gameFile;
PFN_CreateStream g_create = nullptr;
int __stdcall CreateOrGame(void* sys, const char* name, unsigned mode, void* ex, void** out) {
    if (!std::strstr(name, "playlist01")) return Timed("open", [&] { return g_create(sys, name, mode, ex, out); });
    uint8_t own[148]{};
    *reinterpret_cast<int*>(own) = 148;
    *reinterpret_cast<int*>(own + 128) = 1;
    return g_create(sys, g_gameFile.c_str(), 0x8 | 0x80 | 0x2, own, out);
}
std::map<void*, bool> g_paused;   // every channel played, and whether it is paused now
int(__stdcall* g_realPlay)(void*, void*, void*, int, void**) = nullptr;
int(__stdcall* g_realPause)(void*, int) = nullptr;
int __stdcall PlayNote(void* sys, void* snd, void* group, int paused, void** ch) { const int r = Timed("play", [&] { return g_realPlay(sys, snd, group, paused & 0xFF, ch); }); if (!r) g_paused[*ch] = (paused & 0xFF) != 0; return r; }
int __stdcall PauseNote(void* ch, int paused) { g_paused[ch] = (paused & 0xFF) != 0; return Timed("pause", [&] { return g_realPause(ch, paused & 0xFF); }); }
int g_halls = 0, g_stuck = 0;   // effects that are there now, and those FMOD would not give back
int(__stdcall* g_realMake)(void*, int, void**) = nullptr;
int(__stdcall* g_realFree)(void*) = nullptr;
int __stdcall MakeNote(void* sys, int type, void** d) { const int r = Timed("make effect", [&] { return g_realMake(sys, type, d); }); g_halls += !r; return r; }
int g_added = 0;
int(__stdcall* g_realAdd)(void*, int, void*) = nullptr;
int __stdcall AddNote(void* ch, int at, void* d) { const int r = Timed("add effect", [&] { return g_realAdd(ch, at, d); }); if (r) ++g_stuck; else ++g_added; return r; }
int __stdcall FreeNote(void* d) { const int r = Timed("free effect", [&] { return g_realFree(d); }); if (r) ++g_stuck; else --g_halls; return r; }
int(__stdcall* g_realSet)(void*, int, float) = nullptr;
int __stdcall SetNote(void* d, int i, float v) { return Timed("set effect", [&] { return g_realSet(d, i, v); }); }
int(__stdcall* g_realRemove)(void*, void*) = nullptr;
int __stdcall RemoveNote(void* ch, void* d) { return Timed("remove effect", [&] { return g_realRemove(ch, d); }); }
int(__stdcall* g_realSeek)(void*, unsigned, unsigned) = nullptr;
int __stdcall SeekNote(void* ch, unsigned v, unsigned unit) { return Timed("seek", [&] { return g_realSeek(ch, v, unit); }); }
int(__stdcall* g_realState)(void*, int*, unsigned*, bool*, bool*) = nullptr;
int __stdcall StateNote(void* s, int* a, unsigned* b, bool* c, bool* d) { return Timed("state", [&] { return g_realState(s, a, b, c, d); }); }
int(__stdcall* g_realStop)(void*) = nullptr;
int __stdcall StopNote(void* ch) { return Timed("stop", [&] { return g_realStop(ch); }); }
int(__stdcall* g_realRelease)(void*) = nullptr;
DWORD g_mainThread = 0;
int __stdcall ReleaseNote(void* s) { return GetCurrentThreadId() == g_mainThread ? Timed("close", [&] { return g_realRelease(s); }) : g_realRelease(s); }
std::vector<scit::audio::music::Track> Files(const std::wstring& dir) {
    std::vector<scit::audio::music::Track> v;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return v;
    do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) v.push_back({ dir + L"\\" + fd.cFileName, std::wstring(fd.cFileName).find(L"Menu") != std::wstring::npos });
    while (FindNextFileW(h, &fd));
    FindClose(h);
    return v;
}
int Switches(HMODULE fmod, const std::wstring& game, void* sys, bool own) {   // own: a walk through the levels with the mod's own pieces, else the player's music
    namespace mu = scit::audio::music;
    auto at = [&](const char* n) { return reinterpret_cast<uintptr_t>(GetProcAddress(fmod, n)); };
    g_create = reinterpret_cast<PFN_CreateStream>(at("?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z"));
    // The C++ functions, as in the mod: their bools are one byte, the C ones' four.
    static mu::TestHooks h{ reinterpret_cast<uintptr_t>(&CreateOrGame), at("?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z"),
                            at("?stop@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@XZ"), at("?isPlaying@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z"), at("?setMode@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@I@Z"), at("?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ"), at("?setPaused@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z"),
                            at("?getVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PAM@Z"), at("?setVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z"), at("?getPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z"), at("?setPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@II@Z"), at("FMOD_Sound_GetLength"),
                            at("?getOpenState@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAW4FMOD_OPENSTATE@@PAIPA_N2@Z"), &Clock, [] { return g_level; }, Files(game + L"\\scit-music\\classic"),
                            Files(game + L"\\scit-music\\midi"), true, nullptr,
                            at("FMOD_System_CreateDSPByType"), at("FMOD_DSP_SetParameterFloat"), at("FMOD_Channel_AddDSP"), at("FMOD_Channel_RemoveDSP"), at("FMOD_DSP_Release") };
    for (uintptr_t f : { h.play, h.stop, h.isPlaying, h.setMode, h.release, h.setPaused, h.getVolume, h.setVolume, h.getPosition, h.setPosition, h.getLength, h.openState })
        if (!f) { std::printf("missing exports\n"); return 1; }
    if (h.classic.size() < 2 || h.midi.empty()) { std::printf("needs files in scit-music\\classic and midi\n"); return 1; }
    char utf8[1024]{};
    WideCharToMultiByte(CP_UTF8, 0, h.classic[0].path.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr);
    g_gameFile = utf8;
    g_realPlay = reinterpret_cast<decltype(g_realPlay)>(h.play);
    g_realPause = reinterpret_cast<decltype(g_realPause)>(h.setPaused);
    g_realMake = reinterpret_cast<decltype(g_realMake)>(h.makeDsp);
    g_realFree = reinterpret_cast<decltype(g_realFree)>(h.releaseDsp);
    g_realAdd = reinterpret_cast<decltype(g_realAdd)>(h.addDsp);
    h.addDsp = reinterpret_cast<uintptr_t>(&AddNote);
    g_realSet = reinterpret_cast<decltype(g_realSet)>(h.setDsp);
    g_realRemove = reinterpret_cast<decltype(g_realRemove)>(h.removeDsp);
    g_realSeek = reinterpret_cast<decltype(g_realSeek)>(h.setPosition);
    g_realState = reinterpret_cast<decltype(g_realState)>(h.openState);
    h.setDsp = reinterpret_cast<uintptr_t>(&SetNote);
    g_mainThread = GetCurrentThreadId();
    g_realStop = reinterpret_cast<decltype(g_realStop)>(h.stop);
    g_realRelease = reinterpret_cast<decltype(g_realRelease)>(h.release);
    h.stop = reinterpret_cast<uintptr_t>(&StopNote);
    h.release = reinterpret_cast<uintptr_t>(&ReleaseNote);
    h.removeDsp = reinterpret_cast<uintptr_t>(&RemoveNote);
    h.setPosition = reinterpret_cast<uintptr_t>(&SeekNote);
    h.openState = reinterpret_cast<uintptr_t>(&StateNote);
    h.makeDsp = reinterpret_cast<uintptr_t>(&MakeNote);
    h.releaseDsp = reinterpret_cast<uintptr_t>(&FreeNote);
    static mu::CarolPlace place;
    if (own) h.place = [] { return place; };
    h.play = reinterpret_cast<uintptr_t>(&PlayNote);
    h.setPaused = reinterpret_cast<uintptr_t>(&PauseNote);
    auto alive = reinterpret_cast<int(__stdcall*)(void*, bool*)>(h.isPlaying);
    auto where = reinterpret_cast<int(__stdcall*)(void*, unsigned*, unsigned)>(h.getPosition);
    mu::UseForTests(h);
    auto update = reinterpret_cast<int(__stdcall*)(void*)>(GetProcAddress(fmod, "FMOD_System_Update"));
    auto group = reinterpret_cast<int(__stdcall*)(void*, const char*, void**)>(GetProcAddress(fmod, "FMOD_System_CreateChannelGroup"));
    auto pause = reinterpret_cast<int(__stdcall*)(void*, int)>(h.setPaused);
    void *g = nullptr, *sound = nullptr, *ch = nullptr;
    group(sys, "music", &g);
    auto& cfg = scit::core::PluginMain::Instance().GetConfig();
    cfg.music_source = mu::kClassic;
    mu::TestCreate(sys, "x/audio/music/playlist01.mp3", &sound);
    mu::TestPlay(sys, sound, g, &ch);
    pause(ch, 0);
    double worst = 0;
    int bad = 0;
    auto run = [&](const char* what, double seconds, bool load = false) {
        if (load) {   // a level loads: one long frame, and right after it the player closes its old pieces (that holds FMOD up for some 15 ms)
            Sleep(300);
            for (const double end = Clock() + 0.1; Clock() < end; Sleep(5)) { mu::TestTick(); update(sys); }
        }
        double slow = 0;
        g_slowest = 0;
        g_slowCall = "";
        for (const double end = Clock() + seconds; Clock() < end; Sleep(5)) {
            const double t = Clock();
            mu::TestTick();
            Timed("update", [&] { return update(sys); });
            slow = (std::max)(slow, Clock() - t);
        }
        int on = 0;
        unsigned ms = 0;
        for (auto& [c, paused] : g_paused) { bool a = false; if (!paused && alive(c, &a) == 0 && a) { ++on; where(c, &ms, 1); } }
        const bool ok = on == 1 && slow < 0.004;
        bad += !ok;
        worst = (std::max)(worst, slow);
        std::printf("  %-34s slowest frame %6.2f ms, %d heard, at %5.1f s, longest call %.2f ms (%s)%s\n", what, slow * 1000, on, ms / 1000.0, g_slowest * 1000, g_slowCall, ok ? "" : "  WRONG");
    };
    if (own) {
        for (int source : { mu::kCarols, mu::kWinter, mu::kFireside }) {
            cfg.music_source = source;
            g_level = false;
            run("menu", 0.8);
            g_level = true;
            for (int set = 0; set < 4; ++set)
                for (int n : { 1, 2, mu::kSetPieces[set].count }) {
                    for (bool done : { false, true }) {
                        place = { true, done, mu::LevelSet(set), n };
                        run(mu::CleanTrackName(mu::CarolFile(place, source - mu::kCarols)).empty() ? "?" : (std::string(done ? "results, set " : "level, set ") + std::to_string(set + 1) + ", " + std::to_string(n)).c_str(), done ? 0.65 : 0.55, !done);
                    }
                }
        }
        cfg.music_source = mu::kClassic;
        run("soundtrack: Classic", 1.0);
        std::printf("slowest frame of all: %.2f ms, %d wrong; %d effects put on, %d still there, %d went wrong\n", worst * 1000, bad, g_added, g_halls, g_stuck);
        return bad || g_stuck || g_added < 90 || g_halls > 2 * 26 ? 2 : 0;
    }
    run("menu", 2);
    for (int i = 0; i < 3; ++i) {
        g_level = true;
        run("into a level", 2.5);
        g_level = false;
        run("back to the menu", 2.5);
    }
    g_level = true;
    for (int s : { mu::kMidi, mu::kGame, mu::kClassic, mu::kGame, mu::kMidi, mu::kClassic }) {
        cfg.music_source = s;
        run(s == mu::kMidi ? "soundtrack: MIDI" : s == mu::kGame ? "soundtrack: Game" : "soundtrack: Classic", 2.5);
    }
    std::printf("slowest frame of all: %.2f ms, %d wrong\n", worst * 1000, bad);
    return bad ? 2 : 0;
}
} // namespace

int main(int argc, char** argv) {
    const std::wstring game = FindGameDir();
    if (game.empty()) { std::printf("game folder (fmod.dll) not found\n"); return 1; }
    HMODULE fmod = LoadLibraryW((game + L"\\fmod.dll").c_str());
    if (!fmod) { std::printf("could not load fmod.dll\n"); return 1; }
    auto create = reinterpret_cast<PFN_Create>(GetProcAddress(fmod, "FMOD_System_Create"));
    auto setOutput = reinterpret_cast<PFN_SetOutput>(GetProcAddress(fmod, "FMOD_System_SetOutput"));
    auto init = reinterpret_cast<PFN_Init>(GetProcAddress(fmod, "FMOD_System_Init"));
    auto createStream = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod,
        "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z"));
    auto getLength = reinterpret_cast<PFN_GetLength>(GetProcAddress(fmod, "FMOD_Sound_GetLength"));
    auto release = reinterpret_cast<PFN_Release>(GetProcAddress(fmod, "FMOD_Sound_Release"));
    if (!create || !setOutput || !init || !createStream || !getLength || !release) { std::printf("missing exports\n"); return 1; }
    void* sys = nullptr;
    int r = create(&sys);
    if (r == 0) r = setOutput(sys, 2);   // FMOD_OUTPUTTYPE_NOSOUND
    if (r == 0) r = init(sys, 32, 0, nullptr);
    if (r != 0) { std::printf("FMOD init failed: %d\n", r); return 1; }

    if (argc > 1 && std::strcmp(argv[1], "--switch") == 0) return Switches(fmod, game, sys, false);
    if (argc > 1 && std::strcmp(argv[1], "--own") == 0) return Switches(fmod, game, sys, true);

    // v35: a track goes on from a remembered place, as the music player does it: paused, moved, then on.
    using PFN_Play = int(__stdcall*)(void* system, void* sound, void* group, int paused, void** channel);
    using PFN_Seek = int(__stdcall*)(void* channel, unsigned v, unsigned unit);
    using PFN_Pos = int(__stdcall*)(void* channel, unsigned* v, unsigned unit);
    using PFN_Pause = int(__stdcall*)(void* channel, int paused);
    using PFN_Update = int(__stdcall*)(void* system);
    auto play = reinterpret_cast<PFN_Play>(GetProcAddress(fmod, "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z"));
    auto seek = reinterpret_cast<PFN_Seek>(GetProcAddress(fmod, "?setPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@II@Z"));
    auto pos = reinterpret_cast<PFN_Pos>(GetProcAddress(fmod, "?getPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z"));
    auto pause = reinterpret_cast<PFN_Pause>(GetProcAddress(fmod, "?setPaused@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z"));
    auto update = reinterpret_cast<PFN_Update>(GetProcAddress(fmod, "FMOD_System_Update"));
    if (!play || !seek || !pos || !pause || !update) { std::printf("missing exports\n"); return 1; }

    int failures = 0, files = 0;
    for (const wchar_t* sub : { L"classic", L"midi", L"custom", L"carols" }) {
        const std::wstring dir = game + L"\\scit-music\\" + sub;
        WIN32_FIND_DATAW fd{};
        HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            const std::wstring path = dir + L"\\" + fd.cFileName;
            char utf8[1024]{};
            WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr);
            uint8_t ex[148]{};
            *reinterpret_cast<int*>(ex) = 148;
            *reinterpret_cast<int*>(ex + 128) = 1;   // ignoresetfilesystem
            void* snd = nullptr;
            r = createStream(sys, utf8, 0x8 | 0x80 | 0x4000 | 0x1, ex, &snd);
            unsigned ms = 0;
            if (r == 0 && snd) getLength(snd, &ms, 1);
            std::printf("%-8ls %-70ls result %2d  %u:%02u\n", sub, fd.cFileName, r, ms / 60000, (ms / 1000) % 60);
            if (r == 0 && snd) {
                void* ch = nullptr;
                const unsigned to = ms * 2 / 3;
                unsigned at = 0, later = 0;
                const DWORD t0 = GetTickCount();
                int e = play(sys, snd, nullptr, 1, &ch);
                if (!e) e = seek(ch, to, 1);
                if (!e) e = pause(ch, 0);
                const DWORD took = GetTickCount() - t0;
                if (!e) e = pos(ch, &at, 1);
                for (int i = 0; i < 25; ++i) { update(sys); Sleep(20); }
                if (!e) e = pos(ch, &later, 1);
                const bool ok = !e && at + 100 >= to && at <= to + 300 && later > at + 250 && later < at + 1200;
                std::printf("         from %u ms: at %u, half a second later %u (%lu ms to start)%s\n", to, at, later, took, ok ? "" : "  WRONG");
                if (!ok) ++failures;
            }
            if (r != 0) ++failures;
            ++files;
            if (snd) release(snd);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::printf("%d files, %d failed\n", files, failures);
    return failures ? 2 : 0;
}
