#pragma once
// v14: the co-op partner as a second Santa. Every time the game draws its Santa (DrawIndexedPrimitive of the
// body, 8426 vertices / 14796 triangles, or the small part, 202 / 360, in every pass: main and shadow),
// the same draw is issued once more with the partner's bones written over the bone registers and a
// recoloured suit at the colour texture stage. Afterwards the registers and the texture are put back from
// a mirror of the vertex shader constants, so the game's own state is untouched.
//
// The bone block is the frame's last large SetVertexShaderConstantF upload (native/anim/santa_skin
// DetectLayout). If the bones are in world space (they sit at Santa's feet) the partner's are placed by a
// rigid move; if they are in model space a world matrix next to them carries the place, and that is moved
// instead. Santa's own pose is packed every frame (relative to his feet and facing) for co-op to send.
// Everything is logged once (layout, space, texture stage), so one run in game says what the shader does.
// Render thread = game thread.
#include <d3d9.h>

#include <string>
#include <vector>

#include "anim/santa_skin.hpp"

namespace scit::core { struct ModConfig; }

namespace scit::rendering::partner_santa {

void OnSetVertexShaderConstantF(UINT start, const float* data, UINT count);
const float* Constants();             // v117: all 256 registers as the game set them last, 4 floats each
// Called right after the game's DrawIndexedPrimitive (real device).
void AfterDraw(IDirect3DDevice9* dev, D3DPRIMITIVETYPE type, INT base, UINT minIndex, UINT numVertices, UINT startIndex, UINT primCount);
// Once per frame, before Present.
void OnFrameEnd(const core::ModConfig& cfg);
void OnDeviceGone();

// My Santa's pose in the frame just drawn (santa_skin EncodePose; empty when he wasn't drawn).
const std::string& MyPose();

// What co-op wants drawn next frame: the partner's feet, facing (degrees) and pose relative to the feet.
// show = false hides it.
// hero: which (gameplay/heroes; the Definitive edition), -1 = the same as mine.
void SetPartner(bool show, const float pos[3], float yaw, const std::vector<anim::skin::Bone34>& local, int hero = -1);
// The colour of their suit (anim::skin::SuitColourOf). They keep the one before until it is made.
void SetSuit(int dye);
// The partner model was drawn in the last frame (the overlay then leaves out the arrow).
float Facing();         // v125: degrees from a yaw of the game to the model's
float Size();           // metres to one unit of the model
bool DrewPartner();

// v22.1: for the feet (foot_fit.cpp): is this a draw of Santa, and the bones the game just uploaded for it.
struct BoneBlock {
    anim::skin::Layout layout = anim::skin::Layout::None;
    unsigned start = 0, count = 0;       // registers
    const float* regs = nullptr;         // the game's own values
    bool facingKnown = false;
    float facing = 180.f;                // degrees from his yaw to the model's turn, read from the world matrix
};
bool IsSantaDraw(UINT numVertices, UINT primCount);
bool World(anim::skin::Bone34& out);     // the matrix that puts his model in the world, of this draw
bool Bones(BoneBlock& out);              // false: none this frame, or not understood

} // namespace scit::rendering::partner_santa
