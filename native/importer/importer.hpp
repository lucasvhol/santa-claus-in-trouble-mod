#pragma once
// What the importer makes: paths inside the game's bin_win32 folder -> bytes. The caller writes them.
#include "importer/old_formats.hpp"
#include "importer/texture.hpp"
#include "random/pak_index.hpp"
#include <functional>
#include <map>
#include <string>

namespace scit::importer {
using Files = std::map<std::string, std::string>;
using LogFn = std::function<void(const std::string&)>;
struct Sources {
    const random::GameData* hd = nullptr;
    const Xpk* classic = nullptr;   // Santa Claus in Trouble (2002)
    const Xpk* rosso = nullptr;     // Rosso Rabbit in Trouble (2003)
    const Xpk* again = nullptr;     // Santa Claus in Trouble... Again (2005): only its title
    int onlyLevel = -1;             // for trying things out: just this level of Rosso's (0-22), -1 = all
};
// The playable characters of the old games: rosso_01.crf, rossoplus_01.crf, classicsanta_01.crf, ... with their clips and pictures.
bool ImportHeroes(const Sources& s, Files& out, const LogFn& log);
// Rosso's levels (chapters of the slot the mod plays its own levels in: hard/<id>/), every piece, creature and pickup they
// use, their sounds, and the game's element, collision and sound lists with those added.
constexpr int kRossoChapters = 71;   // 71-74: levels 1-16, 75: 17 and 18, 76: the three Easter levels
constexpr int kRossoVersion = 1;
bool ImportRosso(const Sources& s, Files& out, const LogFn& log);
// The other look of levels: remake = Rosso's with the HD game's pieces, else a Santa level with the old games' (of2002: those of 2002 first).
// from / to: a level's files without their ending ("levels/201", "hard/91/levels/201").
struct LookJob { bool remake = false, of2002 = false; std::string from, to; };
// every: all the levels of the four games (looks/201.*, looks/71601.*, textures/look_201_00.dds), for Graphics: Original / HD.
// A piece in its other look has the number of the piece it stands for plus 2048 (2005), 4096 (2002) or 6144 (HD in spring).
constexpr uint32_t kLookStep = 2048;
constexpr const char* kLookMark = "// The other look of the levels (Graphics: Original / HD)";
bool ImportLooks(const Sources& s, Files& out, const LogFn& log, const std::vector<LookJob>& jobs, bool every = false);
bool EggIcons(const Sources& s, Picture out[3], const LogFn& log);   // his Easter eggs as pictures: blue, yellow, red
// Rosso's counters, the old games' sound effects under the HD game's names (scit-sounds) and their music (the two files may be missing: ""). The music goes to scit-music beside bin_win32.
bool ImportExtras(const Sources& s, const std::wstring& classicMusic, const std::wstring& rossoMusic, Files& out, const LogFn& log);
// The old games' files anywhere below a folder ("" for what isn't there).
struct OldGames { std::wstring rosso, classic, rossoMusic, classicMusic, again; };
OldGames FindOldGames(const std::wstring& folder);
// Where they were found is remembered in the HD game's folder, so that another one can be added later.
constexpr const wchar_t* kOldGamesNote = L"santa-rosso-old-games.txt";
OldGames ReadOldGames(const std::wstring& gameFolder);   // only what is still there
bool NoteOldGames(const std::wstring& gameFolder, const OldGames& g);
void MergeOldGames(OldGames& into, const OldGames& more);   // what more has comes first
// The game's own "Add Your Old Games": 0 Rosso, 1 the game of 2002, 2 Again, from a folder of the player's.
enum class Added { Done, Failed, NoFolder, NotThere, NeedsOthers };   // definitive-import's exit codes
Added AddOldGame(const std::wstring& gameFolder, int which, const std::wstring& chosen, const LogFn& log);
bool ImportAll(const std::wstring& hdFolder, const OldGames& old, int onlyLevel, Files& out, const LogFn& log, const std::vector<LookJob>& looks = {}, bool everyLook = false);
// For the platform mod and Blizzard: Rosso's levels, creatures, sounds and music, without the characters and the main menu's scene.
constexpr const char* kImportList = "scit-rosso.txt";   // in bin_win32: every file the import wrote, for taking it out again
void OnlyLevels(Files& files);
bool PlainWav(const std::string& in, std::string& out);
} // namespace scit::importer
