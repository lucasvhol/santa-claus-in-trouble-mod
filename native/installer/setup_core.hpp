#pragma once
// v34 the installer's logic, without its window (setup_window.cpp) so tests/native_tests can run it on throwaway
// folders. It only ever touches the files listed in setup_core.cpp: the mod's own.
#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace scit::setup {

namespace fs = std::filesystem;

// ---- finding the game ----
// The library folders in Steam's libraryfolders.vdf (its "path" entries).
std::vector<fs::path> ParseLibraryFolders(const std::string& vdf);
// The game in these Steam libraries: by its app manifest, else by the usual folder name. Only folders with its exe.
std::vector<fs::path> FindGameIn(const std::vector<fs::path>& libraries);
std::vector<fs::path> FindGame();   // the same, starting from Steam's registry entries

// ---- what is in a folder ----
enum class Proxy { None, Ours, Other };   // whose d3d9.dll
// v65: two mods in one set of files. Each has its own installer, its own list of what is installed (which is also how
// the game knows that it is there) and its own settings; either can be installed and removed without the other.
enum class Part { Platform, Blizzard };
struct Look {
    bool game = false;          // SantaClausInTrouble.exe is here
    bool knownVersion = false;  // and it is the version the mod is made for
    Proxy proxy = Proxy::None;
    std::string version;        // the installed mod's version ("" if unknown or not installed)
    bool leftovers = false;     // the mod isn't installed, but files of it are here
    bool settings = false;      // scit-enhanced.toml
    bool platform = false, blizzard = false;   // v65: which of the two mods is installed
    bool blizzardSettings = false;             // scit-blizzard.toml
    bool running = false;       // the game, from this folder
    bool writable = false;
    int chaptersReady = 0, chapters = 0;
    bool extraLevels = true;    // the settings say that the mod's own levels are wanted
    bool blizzardLevels = false;   // Blizzard's settings say so
    bool rosso = false;         // Rosso Rabbit's levels are here
};
Look Inspect(const fs::path& dir, Part part = Part::Platform);
bool IsOurProxy(const fs::path& dll);
void AcceptExeForTests(const std::string& sha256);   // the tests have no game: a stand-in exe
std::string FileProductVersion(const fs::path& file);

// ---- install and uninstall ----
// The mod's own soundtracks (assets/carols; resources 110.. of the installer, in this order): all pieces of the first, the second and the third.
std::vector<std::wstring> Music();
// The arrangements that came with it before. They go when the new ones arrive, unless an older Blizzard in the same folder still plays them.
std::vector<std::wstring> OldMusic();
struct File { std::wstring name; const void* data = nullptr; size_t size = 0; };
struct InstallOptions {
    std::string preset = "Recommended";   // for a new settings file only
    bool setAside = false;                // another mod's d3d9.dll may be moved out of the way
    Part part = Part::Platform;           // v65
    int start = -1;                       // for a new settings file, Rewrapped's own choices: 0 all original, 1 all original with the new graphics, 2 its own way; -1: preset
    int extraLevels = -1;                 // 1 / 0: with or without the mod's own levels, written into the settings there are too; -1: as it was
};
// All or nothing: on an error every file is as it was, and `error` says why in plain words.
bool Install(const fs::path& dir, const std::vector<File>& files, const InstallOptions& o, std::wstring& error);
// Removes all the mod made. `mine`: also the settings, records and ghosts. The game's saves and scit-music stay.
// v65: while the other mod is installed, only this one's list (and with `mine` its settings and records) goes.
bool Uninstall(const fs::path& dir, bool mine, std::wstring& error, Part part = Part::Platform);

// ---- the player's own music (v35) ----
struct MusicFound { std::vector<fs::path> files; unsigned long long bytes = 0; bool menu = false; };   // menu: one is named "...menu..."
MusicFound FindMusic(const fs::path& from);   // the mp3, ogg, wav, flac and mid files right in this folder
struct MusicAdded { int added = 0, there = 0; };   // there: a file of that name was there already and stays
// Copies them to scit-music\classic or scit-music\custom.
bool AddMusic(const fs::path& dir, const MusicFound& found, bool classic, MusicAdded& result, std::wstring& error);

// ---- the extra chapters ----
// Blizzard wants the files with its own creatures with them (random/blueprint_crowd.inc); the platform mod does not mind them.
bool ChapterReady(const fs::path& dir, int id, Part part = Part::Platform);
std::vector<int> MissingChapters(const fs::path& dir, Part part = Part::Platform);
constexpr unsigned long long kChapterBytes = 64ull << 20;   // on average
enum class Build { Done, Cancelled, Failed, NoSpace };
// Runs the installed scit-levels.exe for every missing chapter, a few at a time. `progress`: 0..1, chapters done, total.
Build BuildChapters(const fs::path& dir, const std::atomic<bool>& cancel, const std::function<void(double, int, int)>& progress, std::wstring& error, Part part = Part::Platform);

// Takes the mod's own levels out again (not Rosso's). While the other mod is installed their files stay: it can play them too.
bool RemoveLevels(const fs::path& dir, std::wstring& error, Part part = Part::Platform);

// ---- Rosso Rabbit's levels, made from the player's own copy of his game ----
bool HasRosso(const fs::path& folder);   // his game is somewhere in this folder
Build AddRosso(const fs::path& dir, const fs::path& from, const std::atomic<bool>& cancel, std::wstring& error);   // runs the installed scit-rosso.exe
bool RemoveRosso(const fs::path& dir, std::wstring& error);

} // namespace scit::setup
