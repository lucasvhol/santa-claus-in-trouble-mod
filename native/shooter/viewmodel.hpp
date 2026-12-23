#pragma once
// v54 Blizzard: the weapon in the player's hand, drawn over the finished picture of the world with the device's
// fixed pipeline (its own lens, its own depth buffer, one light). The triangles come from view_mesh.hpp.
// Also keeps Santa's own body out of the picture: in first person it would be all around the eye.
#include <d3d9.h>

#include <cstdint>
#include <vector>

namespace scit::shooter::view {

// Before the mod's HUD, every picture.
void Draw(IDirect3DDevice9* device);
// A draw the game is about to make: true = leave it out (Santa's own model in the main pass; his shadow stays).
bool HideDraw(IDirect3DDevice9* device, UINT numVertices, UINT primCount);
// Santa's arms from the game's own model, once (also for the offline viewer). True: the weapons have them now.
bool LoadArms();
// His picture (RGBA) while it is still held: until the device has taken it.
const std::vector<uint8_t>& SantaPicture(uint32_t& w, uint32_t& h);
// The device is about to be reset: everything made on it goes.
void OnDeviceLost();
void OnDeviceGone();
// The weapon's muzzle on the screen (pixels), for the HUD's tracers. False when nothing is drawn.
bool MuzzleOnScreen(float W, float H, float& x, float& y);

// v67: the panel beside the settings window in which the weapon is shown while Blizzard's pages are open: its place on
// a picture of W x H pixels. The settings window is in the middle (its right edge 0.472 H from the middle), so the
// panel has the strip to its right. False: no such page is open.
struct Panel { float x, y, w, h; };
bool PanelRect(float W, float H, Panel& p);

} // namespace scit::shooter::view
