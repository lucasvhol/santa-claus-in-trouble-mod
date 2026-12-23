#pragma once
#include "importer/model.hpp"
#include "importer/texture.hpp"

namespace scit::importer {
constexpr float kLash[2] = { 0.881f, 0.042f };       // a dark place of his picture (his pupil)
V3 JointOf(const ModelBone& b);
void SoftenJoints(Model& m, int rounds);             // each point shares its bones with its neighbours on the skin
void AddLids(Model& m);
bool PaintCoat(const Model& m, Picture& picture, Picture& shine);
} // namespace scit::importer
