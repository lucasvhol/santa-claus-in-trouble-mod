#pragma once
// Gameplay styles: each preset sets every gameplay setting (Santa's animations, movement and moves, assists, camera,
// creatures), so picking one is a reset to that style. Changing something afterwards keeps its name and shows what
// differs. The game mode is not part of a preset; v48: play_styles.hpp puts the two together. Only Classic, the
// original game in every way, goes back to the Original Game mode.
#include <string>
#include <vector>

#include "core/config.hpp"

namespace scit::core::presets {

// v33: Classic, Classic + looks (the animations only), Classic + 3D, Recommended, Speedrunner, Adventurer.
constexpr int kClassicAnims = 1, kClassicPlus = 2, kSpeedrunner = 4, kAdventure = 5;   // up to kClassicPlus: the original game in everything else

// v37: the creatures' numbers at once: 0 as they come, 1 hard, 2 brutal; -1 = an own mix.
void SetCreatureLevel(ModConfig& c, int level);
int CreatureLevel(const ModConfig& c);
// v40: the first page's Difficulty for the mode being played: 0 calm (their original paths), 1 normal, 2 hard, 3 brutal; -1 = an own mix.
void SetDifficulty(ModConfig& c, int d);
int Difficulty(const ModConfig& c);
int Fight(int i);                   // how the creatures of preset i fight (creature_fight)
int Attacks(int i);                 // v74: and whether they have their own attacks (creature_attacks)
int Count();
const wchar_t* Name(int i);
const wchar_t* Blurb(int i);        // one short line for the menu; i < 0 = custom
std::string FileName(int i);        // the name in the settings file
int Find(const std::string& fileName);
void Apply(ModConfig& c, int i);
std::vector<const wchar_t*> Differences(const ModConfig& c, int i);   // what is set differently, by its menu name
int Detect(const ModConfig& c);     // the preset the settings match, or -1
int Nearest(const ModConfig& c);    // the one with the fewest differences
int Base(const ModConfig& c);       // the matching one, else the one picked last
bool Changed(const ModConfig& c);   // a mix of the player's own
void Definitive(ModConfig& c);
// Its setting Graphics, one choice for everything one sees (each thing can be changed on its own afterwards): 0 Classic, as each game looked when
// it was new; 1 HD, as the HD game came, with nothing of the mod's; 2 Deluxe, the mod's heroes, animations and scenery on top. The time of day is no part of it.
void SetGraphics(ModConfig& c, int i);
int GraphicsNow(const ModConfig& c);      // the Definitive edition: everything about how the game plays as the original, but the speed; looks, screen, sound and controls stay
// Its camera's distance (with the height that suits it): 0 Near, 1 Default, 2 Far; and its one smooth follow.
constexpr float kSmooth = 0.33f;
void SetCameraDistance(ModConfig& c, int i);
int CameraDistance(const ModConfig& c);
void BlizzardAlone(ModConfig& c);                         // what the first-person mod alone makes of the settings when it starts
void AtStart(ModConfig& c);                               // what each mod does to the settings it read, at every start: no choice of the menus may be lost there
void NormalizeMasters(ModConfig& c);   // gameplay / camera / controls on or off as a whole, from what is set. Needed before saving or using a preset
void CopyStyle(ModConfig& to, const ModConfig& from);   // all a preset sets, and what Classic resets besides

} // namespace scit::core::presets
