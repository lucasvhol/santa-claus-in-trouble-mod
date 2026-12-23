#pragma once
// The titles of the games of 2002 and 2005 on their banners in New Game: pictures the importer cut from the player's own copies.
// And the three pictures on the Graphics page, taken from the player's own levels (tools/look_cards.ps1); without them it has painted banners.
// (The HD game's own title and Rosso's are in the menu's atlas, see overlay/game_skin.hpp.)
#include <d3d9.h>
namespace scit::rendering::logos {
enum Title { kClassic, kAgain, kLook0, kLook1, kLook2, kRewrapped, kGraphicsOriginal, kGraphicsRewrapped, kBlizzard, kTitles };   // from kRewrapped on: the mods' own, inside the DLL
IDirect3DTexture9* Get(IDirect3DDevice9* dev, int title, float& aspect);   // null: not imported. Read once, at the first look.
void Release();
}
