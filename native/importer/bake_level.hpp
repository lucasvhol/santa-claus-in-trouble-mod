#pragma once
// Light pages for a level made of converted pieces: ambient occlusion, as the game's own lightmaps hold it.
#include "random/bake.hpp"
#include "random/level.hpp"
#include <map>
#include <string>
#include <vector>

namespace scit::importer {
struct LitPiece {
    const random::Mesh* mesh = nullptr;
    std::vector<float> side;       // metres one side of each part's lightmap square stands for (0: not lit)
    random::bake::Placement at;
    uint32_t record = 0;           // in the level file
    bool casts = true;
    bool airy = false;             // needles, leaves, petals: light comes through, so their own layers darken them less
};
// number: 601-604 (the pages' names). pages: "textures/lmaps_601_00.dds" -> bytes.
level::Lightmap BakeLevel(const std::vector<LitPiece>& pieces, int number, std::map<std::string, std::string>& pages);
} // namespace scit::importer
