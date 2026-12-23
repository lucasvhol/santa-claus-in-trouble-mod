#pragma once
// The mod's own soundtracks: Starlight, Nocturne and Fireside. Each has a piece composed for every level, for the menu, the results, Long Night
// and the end of each of the four sets. No game or FMOD in here, so tests/native_tests can check every place directly.
// The pieces are written by tools/make_music.py from tools/scores -> assets/carols -> scit-music\carols. A file is called
// "<soundtrack> <place> - <name>.mid": "Nocturne Door 09 - Icicle Cave.mid". The names are the same in all three.
#include "random/hard_version.hpp"

#include <iterator>
#include <string>
#include <vector>

namespace scit::audio::music {

enum class LevelSet { Santa, Home, Advent, Rosso, Night };   // the game's own levels, The Long Way Home, the Advent calendar, Rosso's, Long Night

struct CarolPlace {
    bool inLevel = false;    // else the menus
    bool complete = false;   // the exit is reached: the results, or the end of the set
    LevelSet set = LevelSet::Santa;
    int number = 0;          // the level's place in its set, from 1 (0: unknown)
};
inline bool operator==(const CarolPlace& a, const CarolPlace& b) { return a.inLevel == b.inLevel && a.complete == b.complete && a.set == b.set && a.number == b.number; }

// A level of one of the mod's own chapters (random/hard_version.hpp), which share one place in the game.
inline CarolPlace PlaceInChapter(int id, int level) {
    const int c = random::HardChapterOf(id), n = (c - 1) * 4 + level;
    if (random::IsHome(id)) return { true, false, LevelSet::Home, n };
    if (random::IsAdvent(id)) return { true, false, LevelSet::Advent, random::AdventDoor(id, level) };
    if (random::IsRosso(id)) return { true, false, LevelSet::Rosso, c <= 4 ? n : c == 5 ? n - 2 : n - 3 };   // chapter 5 has the places 3 and 4, chapter 6 those from 2
    if (random::IsNight(id)) return { true, false, LevelSet::Night, level };
    return { true, false, LevelSet::Santa, c ? n : 0 };
}

// Which soundtrack (Source 6, 7, 8 in music_player.hpp).
inline constexpr int kStyleStarlight = 0, kStyleNocturne = 1, kStyleFireside = 2;
inline constexpr const wchar_t* kStyleNames[3] = { L"Starlight", L"Nocturne", L"Fireside" };

inline constexpr const wchar_t* kSantaPieces[20] = {
    L"Frozen Courtyards", L"The Troll Village", L"The Mountain Road", L"Ice Bridges", L"Into the Woods",
    L"Snowman Hill", L"The Rope Swings", L"The Giant Trees", L"The Stone Wall", L"Log Bridges",
    L"The Frozen Garden", L"Hammer Pass", L"The Ice Maze", L"Chimneys and Ravens", L"The Long Climb",
    L"Fire and Ice", L"Lantern Square", L"Trapdoor Tower", L"Airship Harbour", L"The Great Clockwork" };
inline constexpr const wchar_t* kHomePieces[20] = {
    L"Clock Tower Square", L"Old Windmill", L"Turning Tree", L"Beacon Hill", L"Lighthouse Bay",
    L"Mushroom Hall", L"Crystal Tower", L"Ladder to the Moon", L"Howling Wind", L"Snowed-In Train",
    L"Swinging Bells", L"Above the Clouds", L"Nutcracker Gate", L"Sleeping Cogwheels", L"Ferris Wheel",
    L"Night Shift", L"Memory Lane", L"Sunrise Peak", L"Lantern Valley", L"Home at Last" };
inline constexpr const wchar_t* kDoorPieces[25] = {
    L"Candle Lane", L"Snowball Yard", L"Rooftop Run", L"Skating Pond", L"Toadstool Bounce",
    L"Candy Cane Thicket", L"Rising Trunks", L"Campfire Hollow", L"Icicle Cave", L"Runaway Logs",
    L"Yeti Pass", L"Drifting Ice", L"Clockwork Street", L"Hammer Time", L"Airship Ride",
    L"Jack-in-the-Box", L"Broken Drawbridge", L"Raven Gallery", L"Great Hall", L"Snowman Siege",
    L"Garland Climb", L"Bauble Drift", L"Sleigh Run", L"The Great Fir", L"Christmas Day" };
inline constexpr const wchar_t* kRossoPieces[21] = {
    L"First Carrots", L"The Spiky Path", L"Fallen Logs", L"Hedgehog Hill", L"Into the Pines",
    L"The Stake Field", L"The Giant Carrots", L"Timber Trail", L"Between Giants", L"Up the Trunk",
    L"The Forest Wall", L"Toadstool Hill", L"Crumbling Steps", L"Under the Wall", L"The Snowy Pass",
    L"First Vines", L"Climbing Vines", L"Flower Crowns", L"Egg Hunt", L"Egg Bridges",
    L"Mushroom Meadow" };
inline constexpr const wchar_t* kMenuPiece = L"Menu - First Star";
inline constexpr const wchar_t* kResultsPiece = L"Results - A Short Rest";
inline constexpr const wchar_t* kNightPiece = L"Night - Long Night";
inline constexpr const wchar_t* kEndPieces[4] = { L"Santa Ending - Every Present Delivered", L"Home Ending - The Door Opens",
                                                 L"Door Ending - The Last Candle", L"Rosso Ending - Every Egg Found" };
inline constexpr int kPieces = 93;   // in each soundtrack

struct SetPieces { const wchar_t* prefix; const wchar_t* const* names; int count; int endFrom; };   // endFrom: from this level on, reaching the exit is the end
inline constexpr SetPieces kSetPieces[4] = { { L"", kSantaPieces, 20, 20 }, { L"Home ", kHomePieces, 20, 20 }, { L"Door ", kDoorPieces, 25, 24 }, { L"Rosso ", kRossoPieces, 21, 21 } };

namespace detail {
inline std::wstring File(int style, const std::wstring& rest) { return std::wstring(kStyleNames[style >= 0 && style < 3 ? style : 0]) + L" " + rest + L".mid"; }
inline std::wstring LevelPiece(int set, int number) {
    const SetPieces& s = kSetPieces[set];
    return std::wstring(s.prefix) + (number < 10 ? L"0" : L"") + std::to_wstring(number) + L" - " + s.names[number - 1];
}
} // namespace detail

// The piece for a place. A level nobody knows gets the first of its set.
inline std::wstring CarolFile(const CarolPlace& p, int style) {
    if (!p.inLevel) return detail::File(style, kMenuPiece);
    if (p.set == LevelSet::Night) return detail::File(style, p.complete ? kResultsPiece : kNightPiece);
    const int set = int(p.set);
    const SetPieces& s = kSetPieces[set];
    const bool known = p.number >= 1 && p.number <= s.count;
    if (p.complete) return detail::File(style, known && p.number >= s.endFrom ? kEndPieces[set] : kResultsPiece);
    return detail::File(style, detail::LevelPiece(set, known ? p.number : 1));
}

// Every piece of a soundtrack, in order, to browse through in the menu.
inline std::vector<std::wstring> CarolCatalog(int style) {
    std::vector<std::wstring> out{ detail::File(style, kMenuPiece) };
    for (int set = 0; set < 4; ++set) {
        for (int n = 1; n <= kSetPieces[set].count; ++n) out.push_back(detail::File(style, detail::LevelPiece(set, n)));
        out.push_back(detail::File(style, kEndPieces[set]));
    }
    out.push_back(detail::File(style, kNightPiece));
    out.push_back(detail::File(style, kResultsPiece));
    return out;
}

// The Definitive edition has the levels of the old games only: Santa's, those of 2002 and Rosso's. The pieces it can play, by their file names.
inline bool ForTheOldGames(const std::wstring& file) {
    const size_t s = file.find(L' ');
    if (s == std::wstring::npos) return false;
    for (const wchar_t* p : { L"Home ", L"Door ", L"Night " }) if (file.compare(s + 1, std::wstring(p).size(), p) == 0) return false;
    return true;
}

inline bool OwnPiece(const std::wstring& path) {   // one of these files: it plays in the hall, at their loudness
    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos || slash < 7 || path.compare(slash - 7, 7, L"\\carols") != 0) return false;
    for (const wchar_t* s : kStyleNames) if (path.compare(slash + 1, std::wstring(s).size() + 1, std::wstring(s) + L" ") == 0) return true;
    return false;
}

// A file as the menu shows it: no folder, no ending, and of the mod's own pieces only the name.
inline std::wstring CleanTrackName(const std::wstring& filename) {
    std::wstring s = filename;
    const size_t slash = s.find_last_of(L"\\/");
    if (slash != std::wstring::npos) s = s.substr(slash + 1);
    const size_t dot = s.find_last_of(L'.');
    if (dot != std::wstring::npos) s = s.substr(0, dot);
    const size_t dash = s.find(L" - ");
    for (const wchar_t* n : kStyleNames) if (dash != std::wstring::npos && s.rfind(std::wstring(n) + L" ", 0) == 0) return s.substr(dash + 3);
    return s;
}

} // namespace scit::audio::music
