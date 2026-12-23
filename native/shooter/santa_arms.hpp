#pragma once
// v58 Blizzard: Santa's own arms for the weapon picture, cut from the game's Santa model (assets/santa_claus_01.crf)
// and drawn with his own texture, so sleeve, cuff and mitten are the real ones.
// The model is read once. An arm is everything that hangs on its forearm, hand and finger bones, kept as it is in the
// bind pose and described in a frame of its own: the origin in the palm, +z along the forearm toward the hand,
// +y out of the back of the hand. A weapon places that frame at its grip.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace scit::shooter::arms {

struct Vert { float p[3], n[3], u, v; float w[4]; uint8_t b[4]; };
struct BoneInfo { std::string name; int parent = -1; float at[3] = {}; };   // bind position, model space
struct Model {
    std::vector<Vert> v;
    std::vector<uint32_t> ix;
    std::vector<BoneInfo> bones;
};
// From the bytes of the .crf. False: not the file this was made for.
bool Read(const std::string& crf, Model& out, std::string& err);

struct ArmVert { float p[3], n[3], u, v; uint8_t glove = 0; };   // u, v: 0 .. 1 in Santa's own picture; v64 glove: 1 the mitten, 2 its edge at the wrist
struct Arm {
    std::vector<ArmVert> v;
    std::vector<uint16_t> ix;
};
// How the arm is held. The frame it comes out in (metres of the model, which the game draws 1.5 times larger):
//   right hand, around a grip: the origin in the palm, +z where the fingers pointed, +y the thumb's side, the palm faces -x;
//   left hand, under a fore-end: the origin in the palm, +x where the fingers pointed, the palm faces +y, +z the thumb's side.
struct Pose {
    float curl = 80.f;                            // degrees the fingers close toward the palm, at the knuckles
    float curl2 = 70.f;                           // ... and again halfway along them
    float longer = 1.4f;                          // a mitten is short and thick: its fingers this much longer, to reach around
    float slim = 0.62f;                           // his sleeves and fur cuffs are as wide as his head: this much of that
    float thumb = 25.f;                           // ... and the thumb
    float elbow[3] = { 0.f, 0.f, -1.f };          // from the wrist toward the elbow, in that frame
    float back = 0.085f;                           // ... and the cuff sits this far up the arm from the wrist (his own metres)
    float size = 0.62f;                           // his mittens are a cartoon's, 25 cm long: this much of that beside a weapon
    float stretch = 1.f;                          // v63: the sleeve past the cuff this much longer, so that it leaves the picture
};
// side: 0 right, 1 left. False: the bones were not found.
// `picture`: his own (RGBA, w x h), to tell the grey fur of the cuff from the green of the mitten: both hang on the
// hand's bone, but the cuff is the sleeve's end and goes with the arm.
bool Cut(const Model& m, int side, const Pose& pose, const std::vector<uint8_t>& picture, uint32_t w, uint32_t h, Arm& out, std::string& note);

// v105: his boot up to its rolled edge, for a slide. The origin in his ankle, x right, y up, z where its toe points (metres of the model).
bool Boot(const Model& m, int side, Arm& out, std::string& note);

} // namespace scit::shooter::arms
