#pragma once
// The four choices before a level (they take the place of the play styles and the game modes): Controls, Moves, Creatures and Bells.
// Each one sets a group of settings of its own and no other; a detail changed in Settings makes that one choice "Own".
#include "core/config.hpp"

namespace scit::core::choices {

enum Which { kControls, kMoves, kCreatures, kBells, kCount };
constexpr int kOwn = -1;
struct Option { const wchar_t* name; const wchar_t* line; const wchar_t* about; };   // its name, what it does in a few words, and in a sentence
struct Choice { const wchar_t* label; int options; Option option[3]; };

const Choice& At(int which);
int Get(const ModConfig& c, int which);              // the option that is on, or kOwn
void Set(ModConfig& c, int which, int option);
void SetAll(ModConfig& c, int controls, int moves, int creatures, int bells);
bool AllOriginal(const ModConfig& c);                // the game as it was released, for as far as it changes how it plays
void SetAllOriginal(ModConfig& c);                   // ... and nothing that only changes how it looks or sounds
void SetDefaults(ModConfig& c);                      // the very first start
void Translate(ModConfig& c);                        // from the styles and modes there were before: the nearest option of each

} // namespace scit::core::choices
