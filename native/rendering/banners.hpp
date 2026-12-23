#pragma once
// The Definitive edition's menu shows its games and levels as painted banners: a sky, and the chapter's country in layers before it.
// Each is painted once, at the size it has on the screen; nothing is read from the game or kept on the disk.
#include <cstdint>
#include <d3d9.h>
#include <vector>
namespace scit::rendering::banners {
enum Scene { kVillage, kWoods, kPeaks, kRoofs, kCity, kYard, kStumps, kMeadow, kPines, kGiants, kRuins, kBeans, kEggs, kScenes };
// A8R8G8B8, w * h. seed: where things stand; the left is darker, for the words, unless it is below zero. day: the time of day the game's levels have now.
void Paint(int scene, int seed, bool day, int w, int h, float radius, std::vector<uint32_t>& out);
IDirect3DTexture9* Get(IDirect3DDevice9* dev, int scene, int seed, bool day, int w, int h, float radius);   // null: not made yet (one is made a frame)
void Release();
}
