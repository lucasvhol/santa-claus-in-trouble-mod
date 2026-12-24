#pragma once
// The Definitive edition's Characters screen: every look of Santa and Rosso as a moving picture on its card, drawn from the
// player's own files on a thread of its own (preview_scene.hpp draws them): his run is made once, then only shown.
#include "core/config.hpp"
#include <d3d9.h>
namespace scit::rendering::portraits {
constexpr int kSize = 352;                       // pixels of a picture's side; around him it is transparent
enum Who { kSanta2002, kSantaHD, kSantaPlus, kRosso, kRossoPlus, kWho };   // santa_look, then 3 + rosso_look
void Warm();                                     // starts reading the files
void Expect(int who, const core::ModConfig& cfg);   // he is shown running soon: his run is made now
// His picture as it is now (null while it is being made, or when his files are not there). `moving`: he runs; else he stands still.
// dye: a colour of the suit (anim::skin::SuitColourOf) for a second hero beside him, half a step behind; -1: the first, in his own colour.
IDirect3DTexture9* Get(IDirect3DDevice9* dev, int who, bool moving, const core::ModConfig& cfg, int dye = -1);
void Release();
}
