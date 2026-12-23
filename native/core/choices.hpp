#pragma once
// The four choices before a level (they take the place of the play styles and the game modes): Controls, Moves, Creatures and Bells.
// Each one sets a group of settings of its own and no other; a detail changed in Settings makes that one choice "Own".
#include "core/config.hpp"
#include <string>

namespace scit::core::choices {

enum Which { kControls, kMoves, kCreatures, kBells, kCount };
constexpr int kOwn = -1;
struct Option { const wchar_t* name; const wchar_t* line; const wchar_t* about; };   // its name, what it does in a few words, and in a sentence
struct Choice { const wchar_t* label; int options; Option option[4]; };

const Choice& At(int which);
int Get(const ModConfig& c, int which);              // the option that is on, or kOwn
void Set(ModConfig& c, int which, int option);
void SetAll(ModConfig& c, int controls, int moves, int creatures, int bells);
bool AllOriginal(const ModConfig& c);                // the game as it was released, for as far as it changes how it plays
void SetAllOriginal(ModConfig& c);                   // ... and nothing that only changes how it looks or sounds
void SetDefaults(ModConfig& c);                      // the very first start
// Graphics, one choice for all that only changes the looks: the scenery round the levels, Santa's model and his animations.
int GetGraphics(const ModConfig& c);                 // 0 Original, 1 Rewrapped, or kOwn
void SetGraphics(ModConfig& c, int option);
void KeepFixes(ModConfig& c);                        // the scenery's repairs: always on, they have no rows
std::string NotOriginal(const ModConfig& c);         // what keeps scores from the leaderboards: "Controls, Moves"; empty: nothing
void Translate(ModConfig& c);                        // from the styles and modes there were before: the nearest option of each

// Blizzard has four of its own in the same places: Difficulty, Creatures, Extra Creatures and Moves.
namespace fps {
enum Which { kDifficulty, kFight, kExtra, kQuick, kCount };
const Choice& At(int which);
int Get(const ModConfig& c, int which);
void Set(ModConfig& c, int which, int option);
void SetStandard(ModConfig& c);                      // as the mode comes
int GetGraphics(const ModConfig& c);                 // 0 Original, 1 Blizzard (the scenery round the levels)
void SetGraphics(ModConfig& c, int option);
int GetWeapons(const ModConfig& c);                  // 0 Detailed, 1 Simple, 2 Minimal
void SetWeapons(ModConfig& c, int option);
}

} // namespace scit::core::choices
