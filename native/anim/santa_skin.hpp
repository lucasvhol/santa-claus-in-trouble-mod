#pragma once
// v14: the partner drawn as a second Santa. Pure code (no game or device access), unit-tested:
//  - the skinned Santa mesh (assets/santa_claus_01.crf) as far as checks need it;
//  - bone matrices as the shader gets them, moved rigidly (my place and facing -> the partner's);
//  - a pose packed for the network (48 bones: scale, quaternion, offset from the feet; 16 bytes each),
//    blended between two received poses;
//  - the suit recoloured in a copy of Santa's texture.
//
// Skinned .crf layout (v14): like static meshes (native/random/mesh.hpp) with vertex format 03; after the
// 32-byte vertices a stream "0c 00 00 00 08 00 00 00" with 8 bytes per vertex: u8 weight[4] (sum 255) and
// u8 bone[4]. Santa: part 0 = 202 vertices / 360 triangles, part 1 (the body) = 8426 / 14796. Chunk
// bd9d53a3 = each part's bone palette (identity for Santa); chunk b8fa7643 = the skeleton (48 x 64 bytes:
// a row-major 4x4 matrix with the parent index in [0][3]).
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace scit::anim::skin {

// One bone as three shader registers: world = (dot(r0, p), dot(r1, p), dot(r2, p)) for p = (x, y, z, 1).
// r[i][3] is the translation's component i.
struct Bone34 { float r[3][4]; };

// A rigid move p' = R p + t (column vectors), R a rotation about the up axis (y).
struct Rigid { float R[3][3]; float t[3]; };
Rigid Identity();
// Santa's facing: yaw in degrees, forward = (sin yaw, 0, cos yaw). The move that takes Santa standing at
// `from` facing fromYaw to `to` facing toYaw.
Rigid YawMove(const float from[3], float fromYaw, const float to[3], float toYaw);
Rigid Inverse(const Rigid& m);
Rigid Compose(const Rigid& second, const Rigid& first);   // first, then second
void ApplyPoint(const Rigid& m, const float p[3], float out[3]);
Bone34 Apply(const Rigid& m, const Bone34& b);

// ---- the network pose ----
constexpr int kMaxPoseBones = 64;
// Bones (already relative to the sender's feet and facing) -> bytes; at most kMaxPoseBones.
std::string EncodePose(const std::vector<Bone34>& local);
bool DecodePose(const std::string& blob, std::vector<Bone34>& local);
// Between two poses with the same bone count: rotations slerped, offsets and scales mixed. f in 0..1.
bool BlendPoses(const std::vector<Bone34>& a, const std::vector<Bone34>& b, float f, std::vector<Bone34>& out);

// ---- the shader's register layouts ----
// v125: where a figure's bones are. `feet`, `origin`: how far their middle is from his feet and from the level's zero point, m; matrix: a world matrix with
// his size stands at his feet. Levels begin at that very point: there both are near, and only the matrix can tell. (Before v125 it was taken for the
// world there, and the friend was drawn in pieces, in the place of the one who looks.)
enum class Space { None, World, Model };
inline Space SpaceOf(float feet, float origin, bool matrix) {
    if (origin < 2.5f && (matrix || feet >= 3.f)) return Space::Model;
    return feet < 3.f ? Space::World : Space::None;
}
enum class Layout { None, R34, R44T, R44 };   // 3 regs (columns), 4 regs (columns + 0001), 4 regs (rows)
int RegsPerBone(Layout l);
const char* LayoutName(Layout l);
// What a block of `count` registers is (Santa has 48 bones; 47 for the body's palette). `regs` = the
// block's values (4 floats per register) to tell the two 4-register layouts apart.
Layout DetectLayout(const float* regs, uint32_t count);
bool ReadBone(Layout l, const float* regs, Bone34& out);
void WriteBone(Layout l, const Bone34& b, float* regs);

// ---- the suit ----
// The colours of his clothes, by suit_colour. A dye is what the clothes have at a moment: 0 none, a colour's number, or kRainbowDye + a step.
constexpr int kSuitColours = 9, kRainbow = 4, kRainbowSteps = 18, kRainbowDye = 100;
struct SuitColour { const wchar_t* name; uint8_t rgb[3]; };   // rgb: the cloth at its middle brightness
const SuitColour& SuitColourOf(int i);
constexpr int kSuitOrder[kSuitColours] = { 0, 1, 2, 3, 5, 6, 7, 8, kRainbow };   // as the menus show them
int DyeNow(int colour, uint64_t ms);             // rainbow: a step every 0.9 s
void DyeColour(int dye, uint8_t rgb[3]);
void HueColour(float degrees, uint8_t rgb[3]);   // a cloth colour of that hue
// The clothes in Santa's texture: coat, trousers, hat and the insides of the sleeves, by where they are on it, so that his face, belt, buckle,
// gloves and boots never change.
struct Cloth { std::vector<uint8_t> k; float middle = 0.f; size_t pixels = 0; };   // k: how much of each pixel is cloth, 0..255
Cloth FindCloth(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);
// `from` in another colour. Folds, shading and the weave stay. `to` may be `from`.
void DyeCloth(const std::vector<uint8_t>& from, const Cloth& cloth, const uint8_t rgb[3], std::vector<uint8_t>& to);

// v22.2: polished boots: crisper leather, a soft shine on the toes, a dark sole with a clean edge. The mesh says which part
// of the texture is boot and where on it. Returns how many pixels changed (0: the mesh is unreadable).
size_t PolishBoots(std::vector<uint8_t>& rgba, uint32_t w, uint32_t h, const std::string& crf);

// ---- the mesh (checks) ----
struct SkinPart {
    uint32_t vertices = 0, triangles = 0;
    size_t vertexAt = 0, skinAt = 0;           // where the file has its 32-byte vertices and its 8-byte weights and bones
    std::vector<std::array<float, 3>> pos;
    std::vector<std::array<uint8_t, 4>> weight, bone;
    std::vector<std::array<float, 3>> nrm;
    std::vector<std::array<float, 2>> uv;      // 0..1
    std::vector<uint16_t> index;
};
bool ParseSkinnedCrf(const std::string& crf, std::vector<SkinPart>& parts, std::string& why);
// The skeleton chunk's 48 matrices (row-major 4x4, the parent slot [0][3] cleared to 0).
bool ReadBindMatrices(const std::string& crf, std::vector<std::array<float, 16>>& out, std::string& why);

} // namespace scit::anim::skin
