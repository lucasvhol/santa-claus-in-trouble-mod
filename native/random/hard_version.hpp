#pragma once
// v10 Hard chapters: the design's version. scit-levels.exe writes it into each Hard chapter's chapter.txt;
// the mod rebuilds a chapter whose version differs.
//
// v27: a Hard chapter goes by an id. 1-5 = Remix (the original levels made longer, BuildHardChapter),
// 11-15 = New (levels of their own, blueprint.hpp), v30: 21-25 = Hard 2 (narrow ones in the originals' style). Folder, records and the co-op message all use the id.
#include <string>

namespace scit::random {
constexpr int kHardVersion = 6;   // Remix: bump whenever BuildHardChapter's output changes (v12). 3 (v77): one-way movers of a level played backwards; 4 (v93): checkpoints at the ends of a spliced-in stretch stay; 5: strict reachability for moved/stranded presents (floors + climbable houses only); 6 (v97): and a way back from there
constexpr int kPlanBuilder = 5;   // New: bump when BuildBlueprints or its light changes; 4: movement commands + dressed Towers; 5 (v93): presents may lie by signs, clear, fences, roof ... bare, ring ... gap

constexpr int kPlanBuilder2 = 3;  // the same for Hard 2: its look is made by blueprint_dress.inc

constexpr int kPlanBuilderHome = 5;  // and for Homeward (v50): 5: final chapter order, gray storm finale sky, expanded combat/houses/towers/gears, grand Santa courtyard

constexpr int kNewHard = 10, kHard2 = 20, kHome = 30, kNight = 40, kMachinations = 50, kRosso = 70, kCut = 80, kHardIds = 86;   // ids are below kHardIds
constexpr int HardChapterOf(int id) { return id % 10; }
constexpr bool IsNewHard(int id) { return id > kNewHard; }   // drawn as a plan: Towers, Journeys, Homeward
constexpr bool IsHard2(int id) { return id > kHard2 && id <= kHard2 + 5; }
constexpr bool IsHome(int id) { return id > kHome && id <= kHome + 5; }   // v50: 31-35, the way home
constexpr bool IsNight(int id) { return id == kNight + 1; }   // v60: 41, the Long Night mode's own levels (never in the chapter lists)

// The Definitive edition: 71-76, the levels of Rosso Rabbit in Trouble as definitive-import.exe writes them. Four a chapter;
// 75 has the last two of the main game and 76 the three Easter ones, at the end of the slot so their last one ends the chapter.
constexpr int kRossoVersion = 1;
constexpr bool IsRosso(int id) { return id > kRosso && id <= kRosso + 6; }
constexpr int FirstLevelOf(int id) { return id == kRosso + 5 ? 3 : id == kRosso + 6 ? 2 : 1; }

constexpr bool IsMachinations(int id) { return id > kMachinations && id <= kMachinations + 5; }

// v112: 81-85, the original chapters as the first-person mode has them: the same levels with more ground, cover and creatures
// (blueprint_cut.inc). They take the place of the originals there, by a setting; never in the platform game's lists.
constexpr int kCutBuilder = 1;   // bump when BuildCuts or its light changes
constexpr bool IsCut(int id) { return id > kCut && id <= kCut + 5; }

bool HardExists(int id);               // 1-5, and 11-15, 21-25, 31-35, 41, 51-55 where there is a plan
int HardVersionOf(int id);             // what chapter.txt must say (0: no such chapter)
unsigned HardFingerprint();            // all of them in one number: both sides of a co-op game must have the same
std::string HardChapterTitle(int id);  // "Moonlit Towers", "Frozen Wilds", ... (New only, else empty)
std::string HardLevelNames(int id);    // "Twin Towers, The High Wall, ..." (New only)
}
