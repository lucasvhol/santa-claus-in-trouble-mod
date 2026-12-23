#pragma once
// v58 Blizzard: the surfaces of the weapons, painted in code once at start (no file of anyone's is used): wood with
// its grain, brick and mortar, knitted wool, fur, brushed metal, lacquer with a little wear, ice.
// Each is a square picture that repeats without a seam, in shades around a middle grey: the colour comes from the
// model (its corners' colours), the picture adds what the material looks like. Drawn "times two", so the middle grey
// (128) changes nothing, darker darkens and lighter lightens.
#include <cstdint>
#include <vector>

namespace scit::shooter::paint {

constexpr int kArtCount = 40;                     // v100: room for the Original style's surfaces (original_art.hpp), kArt .. kArt + kArtCount - 1
enum Mat : int { kPlain, kWood, kBrick, kWool, kFur, kMetal, kLacquer, kIce, kSack, kSanta, kGlove, kCloth, kArt, kFrostMark = kArt + kArtCount, kThorns, kScorch, kPortal, kShadow, kMats };
constexpr int kSize = 256;                        // pixels a side; kSanta is the game's own picture and not made here

struct Gloss { float strength; float power; };    // the highlight: how bright (0 none) and how small
constexpr Gloss kGloss[kMats] = {
    { 0.f, 1.f }, { 0.13f, 18.f }, { 0.f, 1.f }, { 0.f, 1.f }, { 0.f, 1.f }, { 0.73f, 38.f }, { 0.43f, 47.f }, { 0.94f, 54.f }, { 0.f, 1.f }, { 0.04f, 8.f }, { 0.05f, 9.f }, { 0.035f, 6.f },
};
// Repeats per metre of a model's surface.
constexpr float kPerMetre[kMats] = { 1.f, 9.f, 11.f, 26.f, 18.f, 12.f, 8.f, 7.f, 6.f, 1.f, 1.f, 1.f };

constexpr Gloss GlossOf(int mat) { return mat >= kArt && mat < kArt + kArtCount ? Gloss{ 0.10f, 14.f } : kGloss[mat]; }

// BGRA, kSize x kSize, top row first. kPlain is all middle grey.
void Make(Mat m, std::vector<uint32_t>& out);

} // namespace scit::shooter::paint
