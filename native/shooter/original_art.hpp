#pragma once
// v100 Blizzard: the surfaces and models of the "Original" weapon style (native/resources/original_weapons.bin, made by
// tools/original_weapons). A surface is a panel of one of the game's own pictures, cut out of the player's files when it
// is first wanted (none of the game's art is in the mod), or one painted by us. They are drawn as the game's level pieces
// are: soft light, hardly any shine (toy.hlsl, finish.w).
#include <cstdint>
#include <string>
#include <vector>

#include "shooter/baked.hpp"
#include "shooter/paint.hpp"

namespace scit::shooter::art {

constexpr int kResource = 560;
constexpr int kFelt = paint::kArt, kFur = paint::kArt + 1, kRedCloth = paint::kArt + 2;   // his mittens, cuffs and sleeves
constexpr float kFeltMean = 0.40f;   // v104: how bright the mittens' cloth is on the whole, without its colour
constexpr bool Is(int mat) { return mat >= paint::kArt && mat < paint::kArt + paint::kArtCount; }

// How many surfaces there are; 0: the file is not in this module.
int Count();
int Find(const char* name);                           // the surface of that name; -1: there is none
std::wstring GameDir();                               // where the game's files are; empty: not found
// BGRA, w x h, top row first. False: not there, or the game's picture can't be read. Any thread; read once, given away.
bool Pixels(int mat, std::vector<uint32_t>& px, uint32_t& w, uint32_t& h);
// Reads the game's pictures ahead (they take a moment). Any thread.
void Prepare();
// Set to the start of model `i` (0 .. 7 the weapons, 8 the shell, 9 the bauble, 10 the star; v101, 11 and on: pieces of
// the two older styles, see view_mesh_look4.inc; v102, 21 and on: what the creatures throw, see attack_fx.cpp), at its
// number of parts.
bool ModelAt(int i, baked::Reader& out);
constexpr int kModels = 46;

} // namespace scit::shooter::art
