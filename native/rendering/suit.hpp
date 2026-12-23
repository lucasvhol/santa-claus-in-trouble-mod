#pragma once
// v17.1 your own Santa's suit colour: a recoloured copy of the game's suit texture (made in memory from the
// player's own files, as for the co-op partner) is put at the colour stage for Santa's draws only, and the
// game's texture is put back right after. Rainbow = 18 smaller copies (512 x 512), one after the other.
#include <d3d9.h>

namespace scit::core { struct ModConfig; }

namespace scit::rendering::suit {

constexpr int kColours = 9;                  // anim::skin::kSuitColours: 0 original, 1 green, 2 blue, 3 gold, 4 rainbow, 5 purple, 6 pink, 7 white, 8 black
void OnFrame(IDirect3DDevice9* dev, const core::ModConfig& cfg);   // once per frame: loads and uploads
void BeforeDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount);
void AfterDraw(IDirect3DDevice9* dev);       // puts the game's texture back
void OnDeviceGone();

} // namespace scit::rendering::suit
