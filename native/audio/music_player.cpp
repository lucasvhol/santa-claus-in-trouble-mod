#include "audio/music_player.hpp"
#include "audio/old_sounds.hpp"

#include "audio/audio_config.hpp"
#include "audio/hall.hpp"
#include "audio/playlist.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/random_chapter.hpp"
#include "hooks/hook_manager.hpp"
#include "random/hard_version.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <unordered_set>
#include <vector>

namespace scit::audio::music {
namespace {

using diagnostics::LogLevel;

constexpr const char* kFmodDll = "fmod.dll";
constexpr const char* kStudioDll = "fmodstudio.dll";
constexpr const char* kPlaySound =
    "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z";
constexpr const char* kStop = "?stop@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@XZ";
constexpr const char* kStudioUpdate = "?update@System@Studio@FMOD@@QAG?AW4FMOD_RESULT@@XZ";
// Called directly from fmod.dll (exports), not hooked.
constexpr const char* kCreateStream =
    "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z";
constexpr const char* kCreateSound =
    "?createSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z";
constexpr const char* kIsPlaying = "?isPlaying@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z";
constexpr const char* kSetMode = "?setMode@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@I@Z";
constexpr const char* kSetPitch = "?setPitch@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z";
constexpr const char* kSetPaused = "?setPaused@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z";
constexpr const char* kGetVolume = "?getVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PAM@Z";
constexpr const char* kSetVolume = "?setVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z";
constexpr const char* kGetPosition = "?getPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z";
constexpr const char* kSetPosition = "?setPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@II@Z";
constexpr const char* kGetLength = "?getLength@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z";
constexpr const char* kOpenState = "?getOpenState@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAW4FMOD_OPENSTATE@@PAIPA_N2@Z";
constexpr const char* kSoundRelease = "?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ";

using PFN_PlaySound = int(__stdcall*)(void* system, void* sound, void* group, int paused, void** channel);
using PFN_Stop = int(__stdcall*)(void* control);
using PFN_Update = int(__stdcall*)(void* studio);
using PFN_CreateStream = int(__stdcall*)(void* system, const char* name, unsigned mode, void* exinfo, void** sound);
using PFN_IsPlaying = int(__stdcall*)(void* control, bool* playing);
using PFN_SetMode = int(__stdcall*)(void* control, unsigned mode);
using PFN_Release = int(__stdcall*)(void* sound);
using PFN_SetPitch = int(__stdcall*)(void* control, float pitch);
using PFN_SetPaused = int(__stdcall*)(void* control, int paused);
using PFN_GetVolume = int(__stdcall*)(void* control, float* volume);
using PFN_SetVolume = int(__stdcall*)(void* control, float volume);
using PFN_GetTime = int(__stdcall*)(void* p, unsigned* v, unsigned unit);
using PFN_SetPosition = int(__stdcall*)(void* channel, unsigned v, unsigned unit);
using PFN_OpenState = int(__stdcall*)(void* sound, int* state, unsigned* percent, bool* starving, bool* busy);
constexpr unsigned kMs = 1;   // FMOD_TIMEUNIT_MS
// The hall (hall.hpp), through FMOD's C functions.
using PFN_MakeDsp = int(__stdcall*)(void* system, int type, void** dsp);
using PFN_SetDsp = int(__stdcall*)(void* dsp, int index, float value);
using PFN_AddDsp = int(__stdcall*)(void* channel, int index, void* dsp);
using PFN_RemoveDsp = int(__stdcall*)(void* channel, void* dsp);
using PFN_ReleaseDsp = int(__stdcall*)(void* dsp);

constexpr unsigned kLoopOff = 0x1, kLoopNormal = 0x2, k2D = 0x8, kCreateStreamFlag = 0x80, kAccurateTime = 0x4000, kNonBlocking = 0x10000;

// FMOD 1.10 FMOD_CREATESOUNDEXINFO: 148 bytes (fmod.dll 0x100C4496 accepts cbsize 4..0x94);
// ignoresetfilesystem at +128 (after channelorder, channelmask, initialsoundgroup, seek position / type).
struct ExInfo {
    uint8_t bytes[148];
};
static_assert(sizeof(ExInfo) == 148);
constexpr size_t kExIgnoreSetFileSystem = 128;

uintptr_t g_origPlay = 0, g_origStop = 0, g_origUpdate = 0, g_origCreateStream = 0, g_origCreateSound = 0;
PFN_CreateStream g_createStream = nullptr, g_createSound = nullptr;
PFN_IsPlaying g_isPlaying = nullptr;
PFN_SetMode g_setMode = nullptr;
PFN_Release g_release = nullptr;
PFN_SetPitch g_setPitch = nullptr;   // optional
PFN_SetPaused g_setPaused = nullptr;
PFN_GetVolume g_getVolume = nullptr;
PFN_SetVolume g_setVolume = nullptr;
PFN_GetTime g_getPosition = nullptr, g_getLength = nullptr;
PFN_SetPosition g_setPosition = nullptr;
PFN_OpenState g_openState = nullptr;
PFN_MakeDsp g_makeDsp = nullptr;   // all five, or none
PFN_SetDsp g_setDsp = nullptr;
PFN_AddDsp g_addDsp = nullptr;
PFN_RemoveDsp g_removeDsp = nullptr;
PFN_ReleaseDsp g_releaseDsp = nullptr;
float g_armedPitch = 0.f;
bool g_pitched = false;
bool g_installed = false;

// State, all touched on the game's thread (playSound / stop / update hooks).
void* g_system = nullptr;
std::unordered_set<void*> g_musicStreams;   // the game's own music streams (created from audio/music/)
void* g_group = nullptr;          // the group the game plays its music into (music category or "playlist")
int g_logPlays = 0;
void* g_gameSound = nullptr;     // the game's own music stream (last one it played into the playlist)
void* g_channel = nullptr;       // what plays in the playlist now
void* g_ourSound = nullptr;      // our stream on g_channel (released when replaced)
int previewSource=-1;
std::wstring previewPath;
std::wstring g_current;          // path of the current track ("" = game's)
Deck g_deck;                     // v35: what plays next, and where an interrupted track goes on
unsigned g_lastMs = 0, g_lengthMs = 0;   // how far the current track is, and its length (0 unknown)
unsigned g_diedAt = ~0u;         // where the current track stopped without the game or us asking
float g_volume = 1.f;            // the volume the game gave its music channel: our next one gets the same
// Loudness of FMOD's MIDI player (Windows' gm.dls plays far quieter than an mp3), times the player's own setting (music_midi_boost, 0.5-2).
// The mod's own pieces are all written to one loudness (tools/make_music.py: -14 LUFS at a gain of 4, the hall included); a limiter comes after it.
constexpr float kMidiGainExternal = 3.0f;
constexpr float kMidiGainOwn = 5.6f;
float g_given = -1.f;            // what the mod last gave the channel, to tell its own volume from one the game set
bool g_restartNow = false;
float GainOf(const std::wstring& path) {
    const size_t n = path.size();
    auto ends = [&](const wchar_t* e) { const size_t k = wcslen(e); return n > k && _wcsicmp(path.c_str() + n - k, e) == 0; };
    if (!ends(L".mid") && !ends(L".midi")) return 1.f;
    return (OwnPiece(path) ? kMidiGainOwn : kMidiGainExternal) * std::clamp(core::PluginMain::Instance().GetConfig().music_midi_boost, 0.5f, 2.0f);
}
enum class Fade { None, Out, In } g_fade = Fade::None;
double g_fadeSince = 0;
bool g_endSeen = false;          // the current track's end was told to the deck
bool g_soon = false;             // the next track is being prepared for the current one's end
constexpr unsigned kSoonMs = 4000;

// v36: the next track, opened and moved to its place by FMOD in the background. Done at once that took 60 to 100 ms on the
// game's thread: the stutter at every change.
struct Prep {
    bool on = false;
    Deck::Cue cue;
    void* sound = nullptr;
    void* channel = nullptr;
    enum Stage { Opening, Seeking, Ready, Failed } stage = Opening;
    int seeks = 0;
    double since = 0;
} g_prep;
// v36: a track that has to make room is only paused: going on needs no opening and no seek, and nothing is closed. Closing a
// stream (and a seek in the game's own one) keeps FMOD locked for 15 to 60 ms, on whatever thread it happens.
struct Parked { std::wstring path; void* sound; void* channel; };   // the game's own track: no path, no sound
std::vector<Parked> g_parked;
std::vector<void*> g_closing;
constexpr size_t kKeepParked = 6, kMostParked = 24;
double g_lastTick = 0;
constexpr double kFadeOut = 0.5, kFadeIn = 0.4;
bool g_gameStopped = true;       // the game stopped its playlist (between levels, quitting)
bool g_inPlayHook = false;
int g_activeSource = -1;
bool g_activeLevel = false;
bool g_loopFix = false;          // set LOOP_OFF on the next update (the game sets the mode after playSound)
double g_endedAt = -1.0;
const TestHooks* g_test = nullptr;

double Now() {
    if (g_test) return g_test->now();
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return double(c.QuadPart) / double(f.QuadPart);
}

std::wstring GameDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring d = buf;
    const size_t s = d.find_last_of(L"\\/");
    return s == std::wstring::npos ? L"." : d.substr(0, s);
}

std::wstring Lower(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(std::towlower(ch));
    return s;
}

bool MusicExt(const std::wstring& name) {
    const std::wstring l = Lower(name);
    for (const wchar_t* e : { L".mp3", L".ogg", L".wav", L".flac", L".mid", L".midi" }) {
        const size_t n = wcslen(e);
        if (l.size() > n && l.compare(l.size() - n, n, e) == 0) return true;
    }
    return false;
}

std::vector<Track> Scan(const wchar_t* sub) {
    std::vector<Track> out;
    const std::wstring dir = MusicFolder() + L"\\" + sub;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!MusicExt(fd.cFileName)) continue;
        Track t;
        t.path = dir + L"\\" + fd.cFileName;
        t.menu = Lower(fd.cFileName).find(L"menu") != std::wstring::npos;
        out.push_back(std::move(t));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const Track& a, const Track& b) { return a.path < b.path; });
    return out;
}

struct Library {
    std::vector<Track> classic, midi, custom, rosso;
    double scanned = -100.0;
};
Library& Lib() {
    static Library lib;
    if (g_test) { lib.classic = g_test->classic; lib.midi = g_test->midi; return lib; }
    // Rescan now and then so files dropped in while the game runs are picked up.
    if (Now() - lib.scanned > 20.0 && (lib.scanned < 0 || !game::InLevel())) {   // not while playing: the disk may be slow
        lib.classic = Scan(L"classic");
        lib.midi = Scan(L"midi");
        if (lib.midi.empty()) lib.midi = Scan(L"carols");   // v35: the mod's own, for players without MIDI files
        lib.custom = Scan(L"custom");
        lib.rosso = Scan(L"rosso");
        lib.scanned = Now();
    }
    return lib;
}

// The soundtrack that plays: the setting. In the Definitive edition kGame goes by the level's own game.
int SourceNow() {
    const int s = core::PluginMain::Instance().GetConfig().music_source;
    if (!core::kDefinitive) return s == kGame && gameplay::heroes::RossoLevel() && !Lib().rosso.empty() ? int(kRosso) : std::clamp(s, 0, kSourceCount - 1);   // the game's own music: Rosso's in his levels
    if (s == kHdGame) return kGame;
    if (s != kGame || !game::LevelShown()) return std::clamp(s, 0, int(kRosso));
    if (gameplay::heroes::RossoLevel()) return Lib().rosso.empty() ? kGame : kRosso;
    uint32_t old = 0;
    const uint8_t* session = game::Session();
    const bool of2002 = session && game::ReadU32(session + game::kSessClassic, old) && (old & 0xFF) == 1;
    return of2002 && !Lib().classic.empty() ? kClassic : kGame;
}

// The tracks for a source in the front end (menus) or in a level. Classic "Menu" tracks play only in menus;
// when a source has nothing for the context the game's track is used.
// Where the game is, for the mod's own soundtracks: the menus, a level, or the end of one.
CarolPlace PlaceNow(bool inLevel) {
    if (g_test) { CarolPlace p = g_test->place ? g_test->place() : CarolPlace{}; p.inLevel = inLevel; return p; }
    CarolPlace p;
    p.inLevel = inLevel;
    int e = 0, l = 0;
    if (!inLevel || !game::SessionLevel(e, l)) return p;
    p.number = e ? (e - 1) * 4 + l : l;   // chapter 0: Classic Mode, its levels in one row
    if (e == gameplay::random_chapter::kEpisode) p = PlaceInChapter(gameplay::random_chapter::CurrentHard(), l);
    uint32_t done = 0;
    if (auto* w = static_cast<uint8_t*>(game::World())) p.complete = game::InLevel() && game::ReadU32(w + 0x1C4, done) && (done & 0xFF);   // the game's own flag (modes.cpp)
    return p;
}

std::vector<Track> TracksFor(int source, bool inLevel) {
    if(source==previewSource && !previewPath.empty()) return {{previewPath,false}};
    auto& lib = Lib();
    std::vector<Track> out;
    auto addClassic = [&] {
        bool anyMenu = false;
        for (const auto& t : lib.classic) anyMenu |= t.menu;
        for (const auto& t : lib.classic) {
            if (inLevel ? !t.menu : (t.menu || !anyMenu)) out.push_back(t);
        }
        // v35: the long "Main" first, then the others by name.
        std::stable_partition(out.begin(), out.end(), [](const Track& t) { return Lower(t.path.substr(t.path.find_last_of(L"\\/") + 1)).find(L"main") != std::wstring::npos; });
    };
    auto addGame = [&] { out.push_back(Track{}); };
    switch (source) {
    case kClassic: addClassic(); break;
    case kClassicAndGame: addClassic(); if (inLevel || out.empty()) addGame(); break;
    case kMidi: out = lib.midi; break;
    case kEverything:
        addClassic();
        if (inLevel || out.empty()) { addGame(); for (const auto& t : lib.midi) out.push_back(t); }
        break;
    case kCustom: out = lib.custom; break;
    case kRosso: out = lib.rosso; break;
    case kCarols:
    case kWinter:
    case kFireside: {   // one piece: it goes round until Santa is somewhere else
        Track t;
        const int style = source == kWinter ? kStyleNocturne : source == kFireside ? kStyleFireside : kStyleStarlight;
        t.path = MusicFolder() + L"\\carols\\" + CarolFile(PlaceNow(inLevel), style);
        t.menu = !inLevel;
        if (g_test || GetFileAttributesW(t.path.c_str()) != INVALID_FILE_ATTRIBUTES) out.push_back(std::move(t));
        break;
    }
    default: break;
    }
    if (out.empty()) addGame();
    return out;
}

const char* SourceName(int s) {
    static const char* n[] = { "Original OST", "Classic 2002 OST", "Classic + Original", "Christmas MIDI", "Everything", "Custom folder", "Starlight", "Nocturne", "Fireside" };
    return s >= 0 && s < kSourceCount ? n[s] : s == kRosso ? "Rosso Rabbit" : "?";
}

std::string Narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(std::max(n, 1)) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

void CloseSound(void* snd) {
    if (!snd || !g_release) return;
    if ((g_test && !g_test->threads) || !QueueUserWorkItem([](void* p) -> DWORD { __try { g_release(p); } __except (EXCEPTION_EXECUTE_HANDLER) {} return 0; }, snd, WT_EXECUTELONGFUNCTION)) g_release(snd);
}

bool Alive(void* ch) {
    bool on = false;
    return ch && g_isPlaying && g_isPlaying(ch, &on) == 0 && on;   // a paused channel counts
}
// The mod's own pieces sound in a hall: an echo and then a limiter on their channel, each channel its own pair for as long as it lives.
struct Room { void* channel; void* parts[2]; };
std::vector<Room> g_rooms;
void CloseRooms() {
    std::erase_if(g_rooms, [](const Room& r) {
        if (Alive(r.channel)) return false;
        for (void* d : r.parts) if (d) { g_removeDsp(r.channel, d); g_releaseDsp(d); }
        return true;
    });
}
void GiveRoom(void* ch, const std::wstring& path) {
    if (!ch || !g_makeDsp || !OwnPiece(path)) return;
    CloseRooms();
    Room r{ ch, {} };
    const auto add = [&](void*& d, int type, const auto& values) {
        if (g_makeDsp(g_system, type, &d) != 0 || !d) { d = nullptr; return; }
        for (const auto& v : values) g_setDsp(d, v.index, v.value);
        g_addDsp(ch, 0, d);   // 0: after everything that is there, the volume too
    };
    add(r.parts[0], hall::kDspType, hall::Params(hall::kAmount));
    add(r.parts[1], hall::kLimiterType, hall::kLimiter);
    g_rooms.push_back(r);
}
void Park(const std::wstring& path, void* sound, void* ch) {
    if (Alive(ch)) { if (g_setPaused) g_setPaused(ch, 1); else reinterpret_cast<PFN_Stop>(g_origStop)(ch); }
    else ch = nullptr;
    for (size_t i = 0; i < g_parked.size(); ++i) {   // one of each
        if (g_parked[i].path != path) continue;
        if (g_parked[i].channel && g_parked[i].channel != ch) reinterpret_cast<PFN_Stop>(g_origStop)(g_parked[i].channel);
        if (g_parked[i].sound != sound) g_closing.push_back(g_parked[i].sound);
        g_parked.erase(g_parked.begin() + ptrdiff_t(i));
        break;
    }
    if (sound || ch) g_parked.push_back({ path, sound, ch });
}
// Closes what isn't needed any more, right after a load: that frame was a long one anyway.
void CloseOld(bool afterLoad) {
    while (g_parked.size() > (afterLoad ? kKeepParked : kMostParked)) {
        if (g_parked.front().channel) reinterpret_cast<PFN_Stop>(g_origStop)(g_parked.front().channel);
        g_closing.push_back(g_parked.front().sound);
        g_parked.erase(g_parked.begin());
    }
    if (!afterLoad && g_closing.size() <= kMostParked) return;
    for (void* snd : g_closing) CloseSound(snd);
    g_closing.clear();
}

void* OpenTrackSoon(const std::wstring& path) {   // returns at once; g_openState says when it is ready
    ExInfo ex{};
    *reinterpret_cast<int*>(ex.bytes) = static_cast<int>(sizeof ex);
    *reinterpret_cast<int*>(ex.bytes + kExIgnoreSetFileSystem) = 1;
    void* snd = nullptr;
    return g_createStream(g_system, Narrow(path).c_str(), k2D | kCreateStreamFlag | kAccurateTime | kLoopOff | kNonBlocking, &ex, &snd) == 0 ? snd : nullptr;
}

void* OpenTrack(const std::wstring& path) {
    if (!g_system || !g_createStream) return nullptr;
    ExInfo ex{};
    *reinterpret_cast<int*>(ex.bytes) = static_cast<int>(sizeof ex);
    *reinterpret_cast<int*>(ex.bytes + kExIgnoreSetFileSystem) = 1;
    const std::string p = Narrow(path);
    void* snd = nullptr;
    int r = g_createStream(g_system, p.c_str(), k2D | kCreateStreamFlag | kAccurateTime | kLoopOff, &ex, &snd);
    if (r != 0 || !snd) {
        // Some codecs (MIDI) may refuse to stream: load it whole instead (MIDI files are small).
        snd = nullptr;
        r = g_createSound ? g_createSound(g_system, p.c_str(), k2D | kAccurateTime | kLoopOff, &ex, &snd) : -1;
    }
    if (r != 0 || !snd) {
        diagnostics::Logger::Instance().Log(LogLevel::Warn, "music", "could not open %s (FMOD error %d)", p.c_str(), r);
        return nullptr;
    }
    return snd;
}

// In a level, or in the front end? Between the two (loading, the results) the answer stays as it was: the menu music
// is for the menus. v35; before, every screen that wasn't a running level counted as a menu.
bool g_inLevel = false;
bool InLevel() {
    if (g_test) return g_test->level();
    if (game::InLevel()) return g_inLevel = true;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0, sub = 6;
    if (desk && game::ReadU32(desk + game::kDeskMode, mode) && mode == 1) {
        game::ReadU32(desk + game::kDeskSubScreen, sub);
        if (sub != 6 || game::WindowVisible(game::kDeskMainMenu)) g_inLevel = false;
    }
    return g_inLevel;
}

Deck::Cue Pick(int source, bool inLevel) {
    const bool shuffle = source != kClassic && core::PluginMain::Instance().GetConfig().music_shuffle;
    return g_deck.Start(TracksFor(source, inLevel), source, inLevel, shuffle);
}

bool Playing() {
    bool playing = false;
    return g_channel && g_isPlaying && g_isPlaying(g_channel, &playing) == 0 && playing;
}
void ReadPosition() {
    unsigned ms = 0;
    if (g_channel && g_getPosition && g_getPosition(g_channel, &ms, kMs) == 0) g_lastMs = ms;
}
// The current track is about to be cut off: it goes on here next time.
void Remember() {
    if (!Playing()) return;
    ReadPosition();
    g_deck.Interrupted(g_activeSource, g_activeLevel, g_current, g_lastMs);
}

// The bookkeeping of a track that starts now.
void Began(const Track& t, void* ourSound, void* ch, void* snd, int source, bool inLevel, unsigned from) {
    if (g_channel != ch) Park(g_current, g_ourSound, g_channel);
    g_ourSound = ourSound;
    g_channel = ch;
    g_current = ourSound ? t.path : std::wstring();
    g_activeSource = source;
    g_activeLevel = inLevel;
    g_endedAt = -1.0;
    g_lastMs = from;
    g_lengthMs = 0;
    if (g_getLength) g_getLength(snd, &g_lengthMs, kMs);
    g_fade = Fade::None;
    g_endSeen = g_soon = false;
}
void LogPlaying(unsigned from, const char* why) {
    const std::string name = g_current.empty() ? std::string("game track") : Narrow(g_current.substr(g_current.find_last_of(L"\\/") + 1));
    diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "playing %s from %u:%02u (%s, %s; %s)", name.c_str(), from / 60000, from / 1000 % 60,
                                        SourceName(g_activeSource), g_activeLevel ? "level" : "menus", why);
}

// Plays the cue into the music's group (paused = the game's choice when called from its playSound).
int PlayInto(const Deck::Cue& cue, void* group, int paused, void** outChannel, int source, bool inLevel, const char* why) {
    const Track& t = cue.track;
    void* snd = t.path.empty() ? g_gameSound : OpenTrack(t.path);
    bool ours = !t.path.empty() && snd;
    if (!snd) { snd = g_gameSound; ours = false; }
    if (!snd) return -1;
    void* ch = nullptr;
    const unsigned from = ours == !t.path.empty() && g_setPosition ? cue.ms : 0;
    const bool hold = from > 0 && g_setPaused;   // silent until it is at its place
    const int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(g_system, snd, group, hold ? 1 : paused, &ch);
    if (r != 0) {
        if (ours) CloseSound(snd);
        return r;
    }
    if (ours) GiveRoom(ch, t.path);
    Began(t, ours ? snd : nullptr, ch, snd, source, inLevel, from);
    // More than one track: let this one end so the next can start. One track: loop it, like the game.
    const size_t n = TracksFor(source, inLevel).size();
    if (g_setMode && ch) g_setMode(ch, n > 1 ? kLoopOff : kLoopNormal);
    g_loopFix = n > 1;   // the game sets its own loop mode right after its playSound
    if (from > 0 && ch) g_setPosition(ch, from, kMs);
    if (!outChannel && ch && g_setVolume) {   // started by us: the game won't set its volume
        if (from > 0) { g_fade = Fade::In; g_fadeSince = Now(); }
        g_setVolume(ch, g_given = from > 0 ? 0.f : g_volume * GainOf(cue.track.path));
    }
    if (hold && ch && !paused) g_setPaused(ch, 0);
    if (outChannel) *outChannel = ch;
    LogPlaying(from, why);
    return 0;
}

// ---- the next track, in the background (v36) ----
void DropPrep() {
    if (g_prep.on) Park(g_prep.cue.track.path, g_prep.cue.track.path.empty() ? nullptr : g_prep.sound, g_prep.channel);
    g_prep = {};
}
void Prepare(const Deck::Cue& cue) {
    if (g_prep.on && g_prep.cue.track.path == cue.track.path && g_prep.cue.ms == cue.ms) return;
    DropPrep();
    g_prep.on = true;
    g_prep.cue = cue;
    g_prep.since = Now();
    const bool game = cue.track.path.empty();
    for (size_t i = 0; i < g_parked.size(); ++i) {
        if (g_parked[i].path != cue.track.path) continue;
        g_prep.sound = g_parked[i].sound;
        if (Alive(g_parked[i].channel)) { g_prep.channel = g_parked[i].channel; g_prep.stage = Prep::Seeking; }
        g_parked.erase(g_parked.begin() + ptrdiff_t(i));
        break;
    }
    if (game) g_prep.sound = g_gameSound;
    else if (!g_prep.sound) g_prep.sound = OpenTrackSoon(cue.track.path);
    if (!g_prep.sound || !g_openState || !g_setPaused || !g_setPosition || !g_getPosition) g_prep.stage = Prep::Failed;
}
// One step further, once a frame. True when it can start (or never will: then it is played the old way).
bool PrepDone() {
    auto& p = g_prep;
    int state = 0;
    const bool game = p.cue.track.path.empty();
    if (p.stage == Prep::Opening) {
        const int r = g_openState(p.sound, &state, nullptr, nullptr, nullptr);
        if (r != 0 || state == 2 || Now() - p.since > 5.0) { p.stage = Prep::Failed; return true; }
        if (state != 0 && state != 6) return false;   // ready, or playing (the game's own track)
        if (reinterpret_cast<PFN_PlaySound>(g_origPlay)(g_system, p.sound, g_group, 1, &p.channel) != 0 || !p.channel) { p.channel = nullptr; p.stage = Prep::Failed; return true; }
        if (!game) GiveRoom(p.channel, p.cue.track.path);
        if (game) p.cue.ms = 0;   // it was stopped, and a seek would hold up everything: from its beginning
        p.stage = Prep::Seeking;
    }
    if (p.stage == Prep::Seeking) {
        unsigned at = 0;
        if (Now() - p.since < 5.0) {
            if (!game && g_openState(p.sound, &state, nullptr, nullptr, nullptr) == 0 && (state == 4 || state == 5 || state == 7)) return false;
            if (!game && p.seeks < 4 && g_getPosition(p.channel, &at, kMs) == 0 && (at + 1500 < p.cue.ms || at > p.cue.ms + 1500)) {
                ++p.seeks;
                g_setPosition(p.channel, p.cue.ms, kMs);   // returns at once for a track opened in the background
                return false;
            }
        }
        p.stage = Prep::Ready;
    }
    return true;
}
// The prepared track takes over: nothing here waits for anything.
void StartPrepared(int source, bool inLevel, const char* why) {
    Prep p = g_prep;
    if (p.stage != Prep::Ready) {
        DropPrep();
        PlayInto(p.cue, g_group, 0, nullptr, source, inLevel, why);
        return;
    }
    g_prep = {};
    const bool ours = !p.cue.track.path.empty();
    Began(p.cue.track, ours ? p.sound : nullptr, p.channel, p.sound, source, inLevel, p.cue.ms);
    g_setMode(p.channel, TracksFor(source, inLevel).size() > 1 ? kLoopOff : kLoopNormal);
    g_loopFix = false;
    if (g_setVolume) g_setVolume(p.channel, g_given = p.cue.ms > 0 ? 0.f : g_volume * GainOf(p.cue.track.path));
    if (p.cue.ms > 0) { g_fade = Fade::In; g_fadeSince = Now(); }
    g_setPaused(p.channel, 0);
    LogPlaying(p.cue.ms, why);
}

bool TrackFits(int source, bool inLevel) {
    for (const auto& t : TracksFor(source, inLevel)) {
        if (t.path == g_current) return true;
    }
    return false;
}
void SetFade(double level) { if (g_channel && g_setVolume) g_setVolume(g_channel, g_given = g_volume * GainOf(g_current) * float(std::clamp(level, 0.0, 1.0))); }
// The track that plays belongs to this soundtrack / place too: it just goes on.
void Adopt(int source, bool inLevel) {
    if (g_fade != Fade::None) { SetFade(1.0); g_fade = Fade::None; }
    if (source == g_activeSource && inLevel == g_activeLevel) return;
    ReadPosition();
    g_deck.Interrupted(source, inLevel, g_current, g_lastMs);
    g_activeSource = source;
    g_activeLevel = inLevel;
    g_endSeen = g_soon = false;
    DropPrep();
    if (g_setMode) g_setMode(g_channel, TracksFor(source, inLevel).size() > 1 ? kLoopOff : kLoopNormal);
}

bool IsMusicName(const char* name) {
    if (!name) return false;
    std::string l(name);
    for (auto& ch : l) ch = static_cast<char>(ch == '\\' ? '/' : std::tolower(static_cast<unsigned char>(ch)));
    return l.find("audio/music/") != std::string::npos || l.find("/music/") != std::string::npos;
}

// The game creates each music stream once (0x513DF0: createStream(name, 0x4288) through its pak file system).
int __stdcall HookCreateStream(void* system, const char* name, unsigned mode, void* exinfo, void** sound) {
    const int r = reinterpret_cast<PFN_CreateStream>(g_origCreateStream)(system, name, mode, exinfo, sound);
    if (r == 0 && sound && *sound && IsMusicName(name)) {
        g_musicStreams.insert(*sound);
        g_system = system;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "game stream %s", name);
    }
    return r;
}

// The sound effects are made here, a file each, in the background.
int __stdcall HookCreateSound(void* system, const char* name, unsigned mode, void* exinfo, void** sound) {
    const auto create = reinterpret_cast<PFN_CreateStream>(g_origCreateSound);
    const int r = create(system, name, mode, exinfo, sound);
    if (r == 0 && sound && *sound && !exinfo) old_sounds::OnCreate(system, name, mode, *sound, create);
    return r;
}

int __stdcall HookPlaySound(void* system, void* sound, void* group, int paused, void** channel) {
    void* playlist = AudioMixer::Instance().PlaylistGroup();
    // Music: one of the game's music streams (in-level music, 0x514170: played straight into the music category
    // group), or anything played into the playlist group (0x514A90).
    const bool music = sound && !g_inPlayHook && sound != g_ourSound &&
                       (g_musicStreams.count(sound) || (playlist && group == playlist));
    if (!music) {
        void* mine = sound ? old_sounds::For(sound) : sound;
        int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, mine, group, paused, channel);
        if (r != 0 && mine != sound) r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);   // still being read
        if (g_armedPitch > 0.f && r == 0 && channel && *channel && g_setPitch) g_pitched |= g_setPitch(*channel, g_armedPitch) == 0;
        return r;
    }
    g_system = system;
    const bool sameGroup = g_group == group;
    g_group = group;
    if (g_logPlays < 6) {
        ++g_logPlays;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "the game plays its music (%s, %s)",
            SourceName(SourceNow()),
            InLevel() ? "level" : "menus");
    }
    if (sound != g_ourSound) g_gameSound = sound;
    g_gameStopped = false;
    const int source = SourceNow();
    const bool inLevel = InLevel();
    // v36: ours plays already and belongs here: the game gets that channel, and nothing is opened again.
    if (source != kGame && sameGroup && channel && g_ourSound && Playing() && TrackFits(source, inLevel)) {
        Adopt(source, inLevel);
        g_loopFix = TracksFor(source, inLevel).size() > 1;
        *channel = g_channel;
        return 0;
    }
    DropPrep();
    if (g_activeSource != kGame) Remember();   // v35: the game starts its music again: ours goes on instead of from 0:00
    if (source == kGame) {
        const int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);
        if (r == 0 && channel) {
            if (g_channel != *channel) Park(g_current, g_ourSound, g_channel);
            g_ourSound = nullptr;
            g_channel = *channel;
            g_current.clear();
            g_activeSource = source;
            g_activeLevel = inLevel;
            g_loopFix = false;
            g_fade = Fade::None;
            g_endSeen = g_soon = false;
        }
        return r;
    }
    if (g_channel && Playing()) reinterpret_cast<PFN_Stop>(g_origStop)(g_channel);   // never two at once
    g_inPlayHook = true;
    const int r = PlayInto(Pick(source, inLevel), group, paused, channel, source, inLevel, "the game starts its music");
    g_inPlayHook = false;
    return r == 0 ? 0 : reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);
}

int __stdcall HookStop(void* control) {
    if (control && (control == AudioMixer::Instance().PlaylistGroup() || control == g_group || control == g_channel)) {
        if (g_activeSource != kGame) Remember();
        DropPrep();
        g_gameStopped = true;
    }
    return reinterpret_cast<PFN_Stop>(g_origStop)(control);
}

void Tick() {
    const double now = Now();
    CloseOld(g_lastTick > 0 && now - g_lastTick > 0.25);
    g_lastTick = now;
    void* group = g_group;
    if (!group || !g_system || g_gameStopped || !g_gameSound) return;
    const int source = SourceNow();
    const bool inLevel = InLevel();
    if (g_loopFix && g_channel && g_setMode) { g_setMode(g_channel, kLoopOff); g_loopFix = false; }
    if (g_restartNow) {
        g_restartNow = false;
        if (g_channel && g_setPosition) { g_setPosition(g_channel, 0, kMs); g_lastMs = 0; }
    }

    const bool playing = Playing();
    if (playing) {
        ReadPosition();
        if (g_fade == Fade::None && g_getVolume && g_activeSource >= 0) {
            float v = g_volume;
            const float gain = GainOf(g_current);
            if (g_getVolume(g_channel, &v) == 0) {
                if (gain == 1.f || std::fabs(v - g_given) > 1e-4f) g_volume = v;
                const float want = g_volume * gain;
                if (g_setVolume && std::fabs(want - g_given) > 1e-4f && gain != 1.f) g_setVolume(g_channel, g_given = want);
            }
        }
        // Another soundtrack, or the front end / level changed.
        // Curated carol sets also switch when moving to another level or results screen.
        const bool moved = previewSource >= 0 || source != g_activeSource || inLevel != g_activeLevel || (IsCuratedCarol(source) && !TrackFits(source, inLevel));
        if (moved && !TrackFits(source, inLevel)) {
            if (g_fade != Fade::Out) { g_fade = Fade::Out; g_fadeSince = Now(); }
            g_soon = false;
            Prepare(Pick(source, inLevel));   // the same one again while nothing changes
            const bool ready = PrepDone();
            const double t = (Now() - g_fadeSince) / kFadeOut;
            SetFade(1.0 - t);
            if (t < 1.0 || !ready) return;
            const bool other = source != g_activeSource;
            g_deck.Interrupted(g_activeSource, g_activeLevel, g_current, g_lastMs);   // it is paused here
            StartPrepared(source, inLevel, other ? "soundtrack changed" : inLevel != g_activeLevel ? (inLevel ? "into a level" : "back in the menus") : "another place");
            return;
        }
        if (moved) Adopt(source, inLevel);
        if (g_fade == Fade::Out) { SetFade(1.0); g_fade = Fade::None; }   // it may stay after all
        if (g_fade == Fade::In) {
            const double t = (Now() - g_fadeSince) / kFadeIn;
            SetFade(t);
            if (t >= 1.0) g_fade = Fade::None;
        }
        g_endedAt = -1.0;
        // Close to the end: the next one gets ready.
        if (source != kGame && g_lengthMs > 0 && g_lastMs + kSoonMs > g_lengthMs && TracksFor(source, inLevel).size() > 1) {
            if (!g_soon) { g_soon = true; g_deck.Ended(source, inLevel, g_current); g_endSeen = true; Prepare(Pick(source, inLevel)); }
            PrepDone();
        } else if (!g_soon) {
            DropPrep();   // of a change that didn't happen
        }
        return;
    }
    // Ended on its own: the next one, at once if it is ready (else after a short grace in case the game restarts its playlist itself).
    if (g_endedAt < 0.0) g_endedAt = Now();
    if (!g_prep.on && Now() - g_endedAt < 0.25) return;
    static bool early = false;
    if (!g_endSeen) {
        // Cut off long before its end by something else: it goes on from there, unless that just happened at this place.
        early = g_lengthMs > 0 && g_lastMs + 3000 < g_lengthMs && g_lastMs != g_diedAt;
        g_diedAt = early ? g_lastMs : ~0u;
        if (early) g_deck.Interrupted(g_activeSource, g_activeLevel, g_current, g_lastMs);
        else g_deck.Ended(g_activeSource, g_activeLevel, g_current);
        g_endSeen = true;
    } else if (g_soon) early = false;
    Prepare(Pick(source, inLevel));
    if (PrepDone()) StartPrepared(source, inLevel, early ? "it was cut off" : "the one before ended");
}

// Once: a level has run for 30 s and the game never created or played a music stream the mod recognised.
void WarnIfNoMusic() {
    static double since = -1.0;
    static bool warned = false;
    if (warned || g_group) return;
    if (!InLevel()) { since = -1.0; return; }
    if (since < 0.0) since = Now();
    if (Now() - since < 30.0) return;
    warned = true;
    diagnostics::Logger::Instance().Log(LogLevel::Warn, "music", "no game music recognised after 30 s in a level (%zu streams seen)",
                                        g_musicStreams.size());
}

int __stdcall HookUpdate(void* studio) {
    const int r = reinterpret_cast<PFN_Update>(g_origUpdate)(studio);
    __try { WarnIfNoMusic(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    __try { Tick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}

void FindDsp(uintptr_t make, uintptr_t set, uintptr_t add, uintptr_t remove, uintptr_t release) {
    if (!make || !set || !add || !remove || !release) return;
    g_makeDsp = reinterpret_cast<PFN_MakeDsp>(make);
    g_setDsp = reinterpret_cast<PFN_SetDsp>(set);
    g_addDsp = reinterpret_cast<PFN_AddDsp>(add);
    g_removeDsp = reinterpret_cast<PFN_RemoveDsp>(remove);
    g_releaseDsp = reinterpret_cast<PFN_ReleaseDsp>(release);
}

// The exe's import slot for `func` from `dll` is already bound into that module.
bool ImportBound(const char* dll, const char* func) {
    const auto exe = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    const HMODULE mod = GetModuleHandleA(dll);
    if (!exe || !mod) return false;
    const auto* mdos = reinterpret_cast<const IMAGE_DOS_HEADER*>(mod);
    const auto* mnt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(reinterpret_cast<const uint8_t*>(mod) + mdos->e_lfanew);
    const uintptr_t lo = reinterpret_cast<uintptr_t>(mod), hi = lo + mnt->OptionalHeader.SizeOfImage;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(exe);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(exe + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(exe + dir.VirtualAddress); d->Name; ++d) {
        if (_stricmp(reinterpret_cast<const char*>(exe + d->Name), dll) != 0 || !d->OriginalFirstThunk) continue;
        auto* oft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(exe + d->OriginalFirstThunk);
        auto* ft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(exe + d->FirstThunk);
        for (; oft->u1.AddressOfData; ++oft, ++ft) {
            if (IMAGE_SNAP_BY_ORDINAL32(oft->u1.Ordinal)) continue;
            const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(exe + oft->u1.AddressOfData);
            if (strcmp(reinterpret_cast<const char*>(ibn->Name), func) != 0) continue;
            return ft->u1.Function >= lo && ft->u1.Function < hi;
        }
    }
    return false;
}

} // namespace

void ArmPitch(float pitch) { g_armedPitch = pitch; g_pitched = false; }
bool DisarmPitch() { g_armedPitch = 0.f; return g_pitched; }

std::wstring MusicFolder() { return GameDir() + L"\\scit-music"; }

void EndPreview() { previewSource = -1; previewPath.clear(); }
bool IsPreviewing() { return previewSource >= 0 && !previewPath.empty(); }
void RestartTrack() { g_restartNow = true; }

std::vector<Track> BrowseList(int source) {
    if (IsCuratedCarol(source)) {
        const int style = source == kWinter ? kStyleNocturne : source == kFireside ? kStyleFireside : kStyleStarlight;
        std::vector<Track> out;
        for (const std::wstring& name : CarolCatalog(style)) {
            auto path = MusicFolder() + L"\\carols\\" + name;
            if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) out.push_back({ std::move(path), false });
        }
        return out;
    }
    auto list = TracksFor(source, InLevel());
    std::erase_if(list, [](const Track& t) { return t.path.empty(); });
    return list;
}

std::wstring TrackTitle() {
    if (g_current.empty()) return L"Original OST";
    return CleanTrackName(g_current);
}

std::wstring TrackContext() {
    if (IsPreviewing()) {
        int at = 0, total = 0;
        if (PreviewIndex(at, total)) return L"Preview " + std::to_wstring(at + 1) + L"/" + std::to_wstring(total);
        return L"Preview";
    }
    const int source = SourceNow();
    if (!IsCuratedCarol(source)) return InLevel() ? L"In level" : L"Menu";
    const CarolPlace p = PlaceNow(InLevel());
    if (!p.inLevel) return L"Menu";
    if (p.set == LevelSet::Night) return p.complete ? L"Results" : L"Long Night";
    const SetPieces& s = kSetPieces[int(p.set)];
    if (p.complete) return p.number >= s.endFrom ? L"The end" : L"Results";
    if (p.number < 1 || p.number > s.count) return L"In level";
    static const wchar_t* const names[4] = { L"Level ", L"The Long Way Home ", L"Door ", L"Rosso Rabbit " };
    return names[int(p.set)] + (p.set == LevelSet::Advent || p.set == LevelSet::Rosso ? std::to_wstring(p.number)
                                                                                    : std::to_wstring((p.number + 3) / 4) + L"-" + std::to_wstring((p.number + 3) % 4 + 1));
}

bool PreviewIndex(int& at, int& total) {
    const int source = SourceNow();
    if (source == kGame) return false;
    const auto list = BrowseList(source);
    if (list.empty()) return false;
    total = int(list.size());
    const auto& cur = previewPath.empty() ? g_current : previewPath;
    at = 0;
    for (int i = 0; i < total; ++i) {
        if (list[i].path == cur) { at = i; break; }
    }
    return true;
}

void Browse(int direction) {
    const int source = SourceNow();
    const auto was = previewPath.empty() ? g_current : previewPath;
    EndPreview();
    if (source == kGame) return;
    auto list = BrowseList(source);
    if (list.empty()) return;
    int n = int(list.size()), at = 0;
    for (int i = 0; i < n; ++i) if (list[i].path == was) at = i;
    previewSource = source;
    previewPath = list[(at + direction + n) % n].path;
}

int TrackCount(int source) {
    if (IsCuratedCarol(source)) return int(BrowseList(source).size());
    int n = 0;
    for (const auto& t : TracksFor(source, true)) n += t.path.empty() ? 0 : 1;
    for (const auto& t : TracksFor(source, false)) n += (t.path.empty() || !t.menu) ? 0 : 1;
    return n;
}

void UseForTests(const TestHooks& t) {
    g_test = &t;
    g_origPlay = t.play; g_origStop = t.stop; g_origCreateStream = t.create;
    g_createStream = reinterpret_cast<PFN_CreateStream>(t.create);
    g_isPlaying = reinterpret_cast<PFN_IsPlaying>(t.isPlaying);
    g_setMode = reinterpret_cast<PFN_SetMode>(t.setMode);
    g_release = reinterpret_cast<PFN_Release>(t.release);
    g_setPaused = reinterpret_cast<PFN_SetPaused>(t.setPaused);
    g_getVolume = reinterpret_cast<PFN_GetVolume>(t.getVolume);
    g_setVolume = reinterpret_cast<PFN_SetVolume>(t.setVolume);
    g_getPosition = reinterpret_cast<PFN_GetTime>(t.getPosition);
    g_setPosition = reinterpret_cast<PFN_SetPosition>(t.setPosition);
    g_getLength = reinterpret_cast<PFN_GetTime>(t.getLength);
    g_openState = reinterpret_cast<PFN_OpenState>(t.openState);
    FindDsp(t.makeDsp, t.setDsp, t.addDsp, t.removeDsp, t.releaseDsp);
}
int TestCreate(void* system, const char* name, void** sound) { return HookCreateStream(system, name, 0, nullptr, sound); }
int TestPlay(void* system, void* sound, void* group, void** channel) { return HookPlaySound(system, sound, group, 1, channel); }
int TestStop(void* control) { return HookStop(control); }
void TestTick() { Tick(); }

void InstallEarly() {
    if (g_installed || !ImportBound(kFmodDll, kPlaySound) || !ImportBound(kFmodDll, kCreateStream) || !ImportBound(kFmodDll, kStop) ||
        !ImportBound(kStudioDll, kStudioUpdate)) return;
    const HMODULE fmod = GetModuleHandleA(kFmodDll);
    g_createStream = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod, kCreateStream));
    g_createSound = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod, kCreateSound));
    g_isPlaying = reinterpret_cast<PFN_IsPlaying>(GetProcAddress(fmod, kIsPlaying));
    g_setMode = reinterpret_cast<PFN_SetMode>(GetProcAddress(fmod, kSetMode));
    g_release = reinterpret_cast<PFN_Release>(GetProcAddress(fmod, kSoundRelease));
    g_setPitch = reinterpret_cast<PFN_SetPitch>(GetProcAddress(fmod, kSetPitch));
    g_setPaused = reinterpret_cast<PFN_SetPaused>(GetProcAddress(fmod, kSetPaused));
    g_getVolume = reinterpret_cast<PFN_GetVolume>(GetProcAddress(fmod, kGetVolume));
    g_setVolume = reinterpret_cast<PFN_SetVolume>(GetProcAddress(fmod, kSetVolume));
    g_getPosition = reinterpret_cast<PFN_GetTime>(GetProcAddress(fmod, kGetPosition));
    g_setPosition = reinterpret_cast<PFN_SetPosition>(GetProcAddress(fmod, kSetPosition));
    g_getLength = reinterpret_cast<PFN_GetTime>(GetProcAddress(fmod, kGetLength));
    g_openState = reinterpret_cast<PFN_OpenState>(GetProcAddress(fmod, kOpenState));
    const auto c = [fmod](const char* name) { return reinterpret_cast<uintptr_t>(GetProcAddress(fmod, name)); };
    FindDsp(c("FMOD_System_CreateDSPByType"), c("FMOD_DSP_SetParameterFloat"), c("FMOD_Channel_AddDSP"), c("FMOD_Channel_RemoveDSP"), c("FMOD_DSP_Release"));
    if (!g_createStream || !g_isPlaying || !g_setMode || !g_release) return;
    auto& hm = hooks::HookManager::Instance();
    const uintptr_t exe = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (!hm.InstallIatHook("fmod_create_stream", "music", exe, kFmodDll, kCreateStream,
                           reinterpret_cast<uintptr_t>(&HookCreateStream), &g_origCreateStream)) return;
    if (!hm.InstallIatHook("fmod_stop", "music", exe, kFmodDll, kStop, reinterpret_cast<uintptr_t>(&HookStop), &g_origStop)) return;
    if (!hm.InstallIatHook("fmod_play_sound", "music", exe, kFmodDll, kPlaySound,
                           reinterpret_cast<uintptr_t>(&HookPlaySound), &g_origPlay)) return;
    if (!hm.InstallIatHook("fmod_studio_update", "music", exe, kStudioDll, kStudioUpdate,
                           reinterpret_cast<uintptr_t>(&HookUpdate), &g_origUpdate)) return;
    if ((core::kDefinitive || old_sounds::Here(old_sounds::kRosso)) && ImportBound(kFmodDll, kCreateSound))
        hm.InstallIatHook("fmod_create_sound", "music", exe, kFmodDll, kCreateSound, reinterpret_cast<uintptr_t>(&HookCreateSound), &g_origCreateSound);
    g_installed = true;
}

void InstallLate() {
    const bool early = g_installed;
    InstallEarly();
    auto& lib = Lib();
    diagnostics::Logger::Instance().Log(g_installed ? LogLevel::Info : LogLevel::Warn, "music",
        "soundtrack hooks: %s (%s); %s: %zu classic, %zu MIDI, %zu custom tracks",
        g_installed ? "installed" : "NOT installed", early ? "before the game started" : "late",
        Narrow(MusicFolder()).c_str(), lib.classic.size(), lib.midi.size(), lib.custom.size());
}

} // namespace scit::audio::music
