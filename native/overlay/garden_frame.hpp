#pragma once
// The frame round the Definitive edition's screens when Rosso's game is the one chosen: the game's own painted holly frame in spring colours,
// made from the player's atlas when it is first needed, and carrots, eggs and flowers of our own to lay over its berries.
#include <cstdint>
#include <d3d9.h>

namespace scit::overlay::garden {

// The part of the atlas the frame's upper left quarter is in (overlay_front_definitive.inc mirrors it).
constexpr int kX = 13, kY = 17, kWide = 1560, kHigh = 960, kBand = 164;
uint32_t Recolour(uint32_t argb);                       // one pixel: candy red to carrot orange, brown to a warm basket, holly green to young leaves
IDirect3DTexture9* Frame(IDirect3DDevice9* dev, IDirect3DTexture9* atlas);   // kWide x kHigh; only its two bands are filled

// Where the frame's berries are, from its upper left corner, in units of the page: along the top's left half, then down the left side's upper half.
struct Spot { float x, y; };
constexpr Spot kAlong[] = { { 26, 25 }, { 144, 19 }, { 258, 20 }, { 368, 22 }, { 491, 25 }, { 599, 19 }, { 762, 25 } }, kDown[] = { { 19, 179 }, { 20, 342 } };

// Our own pictures, all on one texture. A cell is kCell units of the page wide and high, the thing in its middle.
enum Thing { kCarrotFlat, kCarrotUp, kEgg0, kEgg1, kEgg2, kEgg3, kEggUp0, kEggUp1, kEggUp2, kEggUp3, kDaisy, kLilac, kThings };
constexpr float kCell = 64.f, kCornerW = 150.f, kCornerH = 130.f;
struct Uv { float u0, v0, u1, v1; };
Uv At(int thing);
Uv Corner();                                            // leaves, a carrot and an egg, for the upper left corner inside the frame
IDirect3DTexture9* Things(IDirect3DDevice9* dev);
void Release();

} // namespace scit::overlay::garden
