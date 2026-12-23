#pragma once
// The mod's own chapters: the design's version. scit-levels.exe writes it into each chapter's chapter.txt; the mod rebuilds a chapter whose
// version differs. A chapter goes by an id: 31-35 The Long Way Home, 41 Long Night, 61-67 the Advent calendar, 71-76 Rosso Rabbit. Folder,
// records and the co-op message all use it. No longer there: 1-5 the Remixes (their best ideas are in The Long Way Home), 11-15 Towers,
// 21-25 Journeys, 51-55 Machinations.
#include <string>

namespace scit::random {
constexpr int kPlanBuilder = 5;   // New: bump when BuildBlueprints or its light changes; 4: movement commands + dressed Towers; 5 (v93): presents may lie by signs, clear, fences, roof ... bare, ring ... gap

constexpr int kPlanBuilder2 = 3;  // the same for Hard 2: its look is made by blueprint_dress.inc

constexpr int kPlanBuilderHome = 6;  // and for The Long Way Home (6: laid anew, with landmarks and a sky of its own for every chapter)

constexpr int kPlanBuilderAdvent = 3;  // and for the Advent calendar: its light, or the pieces of its own (own_pieces.hpp)

constexpr int kNewHard = 10, kHard2 = 20, kHome = 30, kNight = 40, kMachinations = 50, kAdvent = 60, kRosso = 70, kCut = 80, kHardIds = 86;   // ids are below kHardIds
constexpr int HardChapterOf(int id) { return id % 10; }
constexpr bool IsNewHard(int id) { return id > kNewHard; }   // drawn as a plan
constexpr bool IsHard2(int id) { return id > kHard2 && id <= kHard2 + 5; }
constexpr bool IsHome(int id) { return id > kHome && id <= kHome + 5; }   // v50: 31-35, the way home
constexpr bool IsNight(int id) { return id == kNight + 1; }   // v60: 41, the Long Night mode's own levels (never in the chapter lists)

// The Definitive edition: 71-76, the levels of Rosso Rabbit in Trouble as definitive-import.exe writes them. Four a chapter;
// 75 has the last two of the main game and 76 the three Easter ones, at the end of the slot so their last one ends the chapter.
constexpr int kRossoVersion = 1;
constexpr bool IsRosso(int id) { return id > kRosso && id <= kRosso + 6; }
constexpr int FirstLevelOf(int id) { return id == kRosso + 5 ? 3 : id == kRosso + 6 ? 2 : id == kAdvent + 7 ? 4 : 1; }

// The Advent calendar, 61-66: six chapters of four doors, and 67 with the twenty-fifth alone. It took the place of Towers (11-15), Journeys (21-25)
// and Machinations (51-55), whose numbers stay unused.
constexpr bool IsAdvent(int id) { return id > kAdvent && id <= kAdvent + 7; }
// How the records, medals and ghosts of a chapter are named. The Long Way Home has a name of its own: "hard_31_1" is what somebody did in Homeward.
constexpr const char* RecordName(int id) { return IsHome(id) ? "way" : "hard"; }
constexpr bool OfOwnPieces(int id) { return IsAdvent(id) || IsHome(id); }   // made of models of our own (own_pieces.hpp): not there, not playable
constexpr bool IsChristmasDay(int id) { return id == kAdvent + 7; }         // door 25: one level, at the end of its slot
constexpr bool KeepsNight(int id) { return IsHome(id) || IsChristmasDay(id); }   // no "day" for these: their light belongs to them
constexpr int AdventDoor(int id, int level) { return id == kAdvent + 7 ? 25 : 4 * (id - kAdvent - 1) + level; }   // the number on the door (1-25)

constexpr bool Retired(int id) { return (id > 0 && id <= 5) || (id > kNewHard && id <= kNewHard + 5) || (id > kHard2 && id <= kHard2 + 5) || (id > kMachinations && id <= kMachinations + 5); }   // chapters that are no more: their folders can go
constexpr bool IsMachinations(int id) { return id > kMachinations && id <= kMachinations + 5; }

// v112: 81-85, the original chapters as the first-person mode has them: the same levels with more ground, cover and creatures
// (blueprint_cut.inc). They take the place of the originals there, by a setting; never in the platform game's lists.
constexpr int kCrowdBuilder = 1;   // the first-person mode's own files of the levels with few creatures (blueprint_crowd.inc): a mark of its own in chapter.txt, so the platform mod need not build its levels again
constexpr int kCutBuilder = 1;   // bump when BuildCuts or its light changes
constexpr bool IsCut(int id) { return id > kCut && id <= kCut + 5; }

bool HardExists(int id);               // 31-35, 41, 61-67; 71-76 once imported
int HardVersionOf(int id);             // what chapter.txt must say (0: no such chapter)
unsigned HardFingerprint();            // all of them in one number: both sides of a co-op game must have the same
std::string HardChapterTitle(int id);  // "Moonlit Towers", "Frozen Wilds", ... (New only, else empty)
std::string HardLevelNames(int id);    // "Twin Towers, The High Wall, ..." (New only)
}
