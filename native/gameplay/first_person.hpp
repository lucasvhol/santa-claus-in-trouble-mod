#pragma once
// The original game seen through the hero's own eyes: the same levels, moves and rules, no weapons. Only the camera differs and what
// is drawn of him: his body is left out, and his hands swing before the eye as he runs (anim/first_hands.hpp). They are drawn in place
// of his body, with the shader, light and pictures the game has set for it. His shadow stays, whole: it shows where he will land.
// (Blizzard, the first-person mode with weapons, is native/shooter.)
#include <d3d9.h>

namespace scit::gameplay::first_person {

bool Active();                                  // the view is on and a level shows
void Camera(unsigned char* cam);                // after the game's own camera update
float Fov(float base);                          // the game's measure (100 = 50 degrees up and down), a wider one here
// A draw the game is about to make: true = it is his body in the picture itself, leave it out and call Hands instead.
bool Hides(IDirect3DDevice9* dev, UINT vertices, UINT triangles);
void Hands(IDirect3DDevice9* dev, INT base, UINT minIndex, UINT vertices, UINT triangles);
void OnDeviceGone();

} // namespace scit::gameplay::first_person
