#pragma once
// The old games' models (.x) and animations (.ani) in the HD game's own formats (.crf, .caf).
#include "anim/anim_data.hpp"
#include "importer/old_formats.hpp"
#include "random/mesh.hpp"
#include <functional>
#include <string>
#include <vector>

namespace scit::importer {
using random::V3;
using Mat = std::array<float, 16>;   // rows, row vectors (v * M), as Direct3D

struct ModelVertex {
    V3 p, n;
    float u = 0, v = 0, lu = 0, lv = 0;
    int bone[4] = { 0, 0, 0, 0 };
    float w[4] = { 0, 0, 0, 0 };
};
struct ModelPart {
    std::string texture;          // the old file's name without folder, '#' and ending: "bodenarten"
    std::vector<ModelVertex> v;
    std::vector<uint32_t> index;
    float lightSide = 0;          // Unwrap: the model units one side of the part's lightmap square stands for
};
struct ModelBone { std::string name; int parent = -1; Mat bind{}; int frame = -1; };   // bind: model -> bone
struct Model {
    std::vector<ModelPart> parts;
    std::vector<ModelBone> bones;   // empty: a static model
};

struct Frame { std::string name; int parent = -1; Mat local{}; };
std::vector<Frame> Frames(const XNode& root);

// scale: old units to HD units (0.01). Skinned models keep the bones their skin uses and those above them.
bool BuildModel(const XNode& x, float scale, Model& out, std::string& err);
void Smooth(Model& m, float creaseDegrees);          // normals shared across the texture's seams
void Refine(Model& m);                               // each triangle in four, rounded to the normals (PN triangles)
void Unwrap(Model& m);                               // a lightmap place for every triangle of each part

struct WriteOptions {
    std::function<std::string(const std::string&)> colour, shine;   // texture names in the HD folder
    uint32_t surface = 0x14;                                        // material flag (0x14 for scenery, 0 for creatures)
    float rim[3] = { 0.2f, 0.23f, 0.3f };
    bool hero = false;                                              // its box also covers where he stands once his bones move him (see WriteCrf)
};
std::string WriteCrf(const Model& m, const WriteOptions& o);
constexpr size_t kTreeNode = 72;                     // a node of a .crf's search tree: turn and size (9 floats), middle (3), six numbers
void Lift(std::string& crf, float dy);               // a static model up or down, in all its parts (looks.cpp)
bool TreeOk(const std::string& crf);                 // the game follows a wrong number in the tree out of its memory while it starts

// One clip per block of the .ani. The scales some old bones carry move into the model's bind matrices (call it before WriteCrf).
bool BuildClips(const XNode& x, const std::vector<AniClip>& ani, float scale, Model& m, std::vector<santa_anim::Clip>& out, std::string& err);
// A thing that rolls along its way: one bone at `pivot` for all of m, and a clip of one turn (the way creatures look is -z).
void Rolling(Model& m, V3 pivot, int keys, float seconds, santa_anim::Clip& out);
uint32_t BoneHash(const std::string& name);          // CRC-32 from 0
std::string BoneName(const std::string& old);        // "Bip01_R_Hand" -> "Bip01RHand"
} // namespace scit::importer
