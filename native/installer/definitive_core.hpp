#pragma once
// The Definitive edition's installer without its window (definitive_window.cpp), so tests/native_tests can run it on throwaway
// folders. It installs into the game's folder, or into a copy of the game that it makes: the way to keep another mod, or the
// Steam game as it is. Rosso's levels, the old heroes and the music are converted here from the player's own old games.
// What it writes is listed in santa-rosso-manifest.txt; uninstalling removes what is listed and what the mod itself makes.
#include "installer/setup_core.hpp"

namespace scit::setup::definitive {

struct Look {
    bool game = false, knownVersion = false, running = false, writable = false;
    bool installed = false;        // the Definitive edition is here
    std::string version;
    bool copy = false;             // this folder is a copy that the installer made
    bool otherMod = false;         // another mod's files are here: only a copy will do
    bool rosso = false, classic = false, again = false;   // imported earlier
    bool settings = false;
};
Look Inspect(const fs::path& dir);
std::vector<std::pair<int, std::wstring>> Music();   // the pieces in this installer: their places in setup::Music() (resource 110 on), and their files
unsigned long long CopyBytes(const fs::path& game);   // what a copy of the game takes

struct Job {
    fs::path game;
    fs::path copy;                 // where the copy goes ("" = into `game` itself)
    fs::path old;                  // the folder with the old games ("" = none: what was imported before stays)
    const void* dll = nullptr;
    size_t dllSize = 0;
    const void* import = nullptr;  // definitive-import.exe, for the game's own Add Your Old Games
    size_t importSize = 0;
    struct Piece { std::wstring name; const void* data = nullptr; size_t size = 0; };
    std::vector<Piece> music;      // the soundtracks composed for these levels: scit-music\carols\...
};
using Progress = std::function<void(double, const std::wstring&)>;   // 0..1 and what is being done
enum class Result { Done, Cancelled, Failed };
// A first installation that fails or is stopped leaves nothing behind; an update that does can be run again.
Result Install(const Job& job, const std::atomic<bool>& cancel, const Progress& progress, std::wstring& error);
// `mine`: also the settings, the best times and the saved game of the mod. A copy made by the installer goes as a whole
// (what the player put there himself stays).
bool Uninstall(const fs::path& dir, bool mine, std::wstring& error);

} // namespace scit::setup::definitive
