#pragma once
// The Definitive edition: Rosso's head on the lives counter when he plays, and his vegetables on the counters in his levels.
// The game draws those from one interface picture (textures/ui/ui_main_dm_01.dds); the importer makes copies of it with
// Rosso's own icons, and in a level the fitting copy is handed to the device in its place.
#include <d3d9.h>

namespace scit::rendering::hud_icons {
IDirect3DBaseTexture9* For(IDirect3DDevice9* dev, IDirect3DBaseTexture9* asked);   // the texture to set
void OnFrame();      // which copy is wanted now
void Release();      // before the device goes or is reset
}
