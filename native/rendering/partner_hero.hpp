#pragma once
// The Definitive edition's co-op partner when he plays another hero than I do: his model, read from the player's own files and
// drawn with the shaders, lights and passes the game has set up for mine. All heroes' models are of one format (streams 0 and 2
// of the game's vertex buffers are the file's bytes, a colour picture "_c" and a surface picture "_x"), so only the buffers, the
// two pictures and the bones differ. partner_santa.cpp calls this from the draw of my own hero. Render thread.
#include <d3d9.h>
#include <string>

namespace scit::rendering::partner_hero {
enum class Part { None, Some, Body };              // Body: the largest part, drawn once a pass
Part PartOf(int hero, UINT numVertices, UINT primCount);   // is this draw one of that hero's (None too while his file isn't read)
bool Ready(IDirect3DDevice9* dev, int hero);       // his model can be drawn; the first question starts the reading
int Bones(int hero);                               // how many his shader block has (0 unknown)
// Draws all his parts; the caller has set the bones and puts them back. `mine`: whose pictures are set now. False: nothing drawn.
bool Draw(IDirect3DDevice9* dev, int hero, int mine);
void OnDeviceGone();
}
