#pragma once
// v117: the ravens' and snowmen's own movements (shooter/creature_pose.hpp), put on a copy of their bones just before each
// draw; the game's values are put back right after. A draw is known by its model's size, the creature by its place.
#include <d3d9.h>

namespace scit::rendering::creature_skin {
void BeforeDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount);
void AfterDraw(IDirect3DDevice9* dev);
}
