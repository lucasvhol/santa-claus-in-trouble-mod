#pragma once
// The game's own menu art for the mod's in-game panels (checkpoint travel, gift finder).
//
// Read at runtime from the player's data_textures_win32.pak (nothing is redistributed):
// textures/ui/ui_main_dm_01.dds, the 2048x2048 DXT5 menu atlas (parchment with holly, candy-cane cursor,
// presents, arrow, holly sprig...). Sprite rectangles are the game's own (ui/interface.cui), as mapped
// in the old santa-patcher. Loading (pak read + DXT decode + mip chain) runs on a background thread at
// startup; the renderer uploads the result once (managed pool, survives device resets).
#include <cstdint>
#include <string>
#include <vector>

namespace scit::overlay::skin {

// interface.cui sprite ids in ui_main_dm_01.
enum Sprite : int {
    kSantaIcon = 1, kPresentPurple = 2, kPresentYellow = 3, kPresentRainbow = 4, kWhiteDot = 5,
    kHolly = 6, kCandyCane = 19, kCheck = 22, kArrow = 27, kDangerSign = 28, kSantaWalk = 29,
    kLogo = 30, kLock = 34,
    kCarrot = 38, kTurnip = 39, kCabbage = 40,   // the Definitive edition: Rosso's vegetables, put into an empty corner of the atlas
    kRossoTitle = 41,                            // and the title of his game
    kEggs = 42,                                  // to 44: his Easter eggs
};

struct UvRect { float u0, v0, u1, v1; float w, h; };   // texture coordinates (0..1) and size in atlas px
bool SpriteUv(int id, UvRect& out);
// An arbitrary atlas pixel rectangle (x0 > x1 mirrors).
UvRect AtlasUv(float x0, float y0, float x1, float y1);
constexpr float kAtlasSize = 2048.f;

// Parchment quarter in the atlas (bottom-left quarter, holly on its left and bottom edges).
constexpr float kParchL = 438, kParchR = 864, kParchT = 556, kParchB = 1188, kParchEdge = 110;

// Decoded image: BGRA8 levels (level 0 = full size), ready for D3DFMT_A8R8G8B8.
struct Image {
    uint32_t w = 0, h = 0;
    std::vector<std::vector<uint8_t>> levels;
};

// DXT1/3/5 or uncompressed 32-bit DDS -> RGBA8 (straight alpha). Pure; unit-tested.
bool DecodeDds(const std::string& dds, std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h);
// RGBA8 -> BGRA8 levels with an alpha-weighted box-filtered mip chain (edges don't go dark).
Image BuildMips(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);

// Starts loading the atlas from <game_dir>\data_textures_win32.pak on a background thread (once).
void StartLoad(const std::wstring& game_dir);
// The decoded atlas once loading has finished successfully; null while loading or after a failure.
const Image* Loaded();
bool Failed();
bool HaveRossoTitle();
bool HaveVegetables();
bool HaveEggs();   // Rosso's icons were there
// Frees the CPU copy after the renderer has uploaded it.
void ReleaseCpuCopy();

} // namespace scit::overlay::skin
