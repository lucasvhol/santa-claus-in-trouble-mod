#pragma once
// v104 Blizzard: what a shot hits: snow, stone, wood, ice or something soft, and its colour. The game's own ray says only
// where it met a collision shape, and those are plain boxes: thicker than a fence, wider than a house. So the level's file
// is read once more on a second thread (its pieces, their models and their pictures, made small), and the shot's line is
// followed to the surface that is seen there. Only looks: when it is not known (yet), or the piece moves, a guess from
// the angle is given: floors are snow, walls are stone.
#include <memory>
#include <string>

#include "shooter/shooter_math.hpp"

namespace scit::shooter::surface {

enum What : int { kSnow, kStone, kWood, kIce, kSoft };   // kSoft: needles, grass, cloth
struct Ground {
    int what = kSnow;
    float rgb[3] = { .80f, .86f, .96f };              // 0 .. 1, as painted, without the level's light
    math::V3 at, n;                                   // on what is seen, and away from it
    bool known = false, loose = false;                // loose: the level is read and nothing of it is here: it moves
};
Ground Guess(const math::V3& n);

struct Map;
std::shared_ptr<Map> Load(const std::wstring& gameDir, int episode, int level, std::string& why);   // takes a moment
Ground Cast(const Map& m, const math::V3& from, const math::V3& dir, float t0, float t1, std::string* picture = nullptr);   // known: a surface between t0 and t1 m

void Watch();                                         // once a picture: reads the level being played when it is another one
Ground Shot(const math::V3& from, const math::V3& dir, float dist, const math::V3& n);   // dist, n: where the game says it met something
void Stop();                                          // the mode is left

} // namespace scit::shooter::surface
