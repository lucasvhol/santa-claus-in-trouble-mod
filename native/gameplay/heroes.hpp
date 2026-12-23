#pragma once
// The Definitive edition: who the player's character is and how he looks.
//
// The game makes one character (CCharacter, world + 0x1B0) when it starts, and its loader fills in the model and the clips from
// two names. Another hero is put into that same character: see heroes.cpp. It shows at once, also in the middle of a level.
// The other heroes' files are the importer's, loose under bin_win32\assets; one that is missing falls back to the game's Santa.
#include <string>

namespace scit::gameplay::heroes {

struct Hero {
    const char* name;     // for the menu and the log
    const char* model;    // assets\<model>.crf
    const char* prefix;   // assets\<prefix>walk_loop_01.caf ...
    const char* picture;  // textures\<picture>.dds
};
enum : int { kSanta, kClassicSanta, kRosso, kRossoPlus, kHeroes };
const Hero& At(int i);

void Install();
void Asked(int episode);     // a level of this chapter was asked for: its hero is ready before it shows
void Frame();
int Wanted();             // for the level that starts now, from the settings (never one whose files are missing)
int Playing();            // the one in the level now (kSanta before the first)
bool Here(int i);         // its files are here
bool RossoLevel();        // the level being played is one of Rosso's
// A file of the game: loose under bin_win32 first (as the game itself looks), then from its paks.
bool ReadAsset(const std::string& name, std::string& out);

} // namespace scit::gameplay::heroes
