#pragma once
// v102 Blizzard: how the creatures' attacks look: made of the game's own effect pictures (attack_art.hpp) and of hand-cut
// models in its own painted surfaces (tools/original_weapons/attacks.py). shooter.cpp says what there is (Attacks), this
// turns it into triangles in view space, viewmodel.cpp draws them. Only looks: nothing here decides a hit, but every
// mark on the ground is as large as what it warns of.
#include <cstdint>
#include <vector>

#include "shooter/shooter_math.hpp"
#include "shooter/view_mesh.hpp"

namespace scit::shooter::afx {

using math::V3;

enum class Is : int {
    Wave,                                             // a ring of snow that runs out over the ground
    Icicles,                                          // ice coming down, and where
    Fire,                                             // a burning patch
    Coal,                                             // the heavy burning lump
    Quills, Patch,                                    // the hedgehog's, in flight and standing in the snow
    Ball, Roll,                                       // a snowball (red: a hot one; back: sent back), and one that rolls
    Portal,                                           // where something leaves or arrives
    Rime, RavenShade, Beak,                           // where the raven comes down, its shadow, "now" at its beak
    MarkBlue, MarkGold,                               // over one about to act
    Spark, Snow, Crystal, Feather,                    // small pieces of something that burst
    Shatter, Splat,                                   // v103: the icicles as they land; a snowball where it meets something (dir: away from that)
    Flash, Trail, Dent, Met, Bits,                    // v104, his own (shot_fx.inc): the muzzle, a shot's line, its mark, what it breaks off the level, off a creature
    Skid, Speed,                                      // the snow of a slide, the streaks of a dash
    Clash,                                            // v105: a parry that met something: size, k: 0 .. 1, what: 0 pushed off, 1 parried, 2 perfect, 3 thrown down
    Heat,                                             // the ground is about to burn (the platform game): k: 0 .. 1 until it does
    Ice,                                              // v125: someone frozen: at: their feet; k: 0 .. 1 how far they are thawed
    Count
};
struct Shot {
    Is is = Is::Snow;
    V3 at{}, dir{};                                   // where it is; which way it goes (its speed)
    float size = 1.f;                                 // m, its radius
    float age = 0.f;                                  // s it has been there
    float k = 0.f;                                    // 0 .. 1: how far along it is
    float floorY = 0.f;                               // the ground under it
    float fall = 0.f;                                 // m/s2 it falls with: so where it was a moment ago is known
    float star = 1.f;                                 // how large its gold "now" is (0: none)
    bool floor = false, cued = false, red = false, back = false, minor = false;   // minor: the smaller kind of it
    int seed = 0;
    float spin = 0.f;
    const float* ground = nullptr;                    // 24 heights round it (Zone::ground); of a wave: m, and ...
    const float* here = nullptr;                      // ... 0 .. 1: whether there is any
    const V3* path = nullptr;                         // where a rolling one has been, the newest last
    int paths = 0;
    int what = 0;                                     // v104: the weapon (Flash, Trail), the surface (Dent, Met, Skid), the creature (Bits)
    float tint[3] = { .62f, .72f, .98f };             // the surface's colour
    float much = -1.f;                                // how many pieces of its own (0 .. 1); below 0: as the creatures' attacks
};

// Soft pictures, mixed in by "one, and what the picture leaves": alpha 0 adds light, alpha 1 covers.
struct SoftVtx { float p[3]; uint32_t c; float u, v; };
struct Soft {
    std::vector<SoftVtx> v;
    std::vector<uint16_t> ix;                         // what lies on the ground first, then the rest from far to near
    struct Card { float z; uint32_t first; };
    std::vector<Card> cards;                          // four corners each
    void Clear() { v.clear(); ix.clear(); cards.clear(); }
    void Finish();
};
struct View {
    vm::M34 at;                                       // the world into view space (x right, y up, z ahead, metres)
    float tanX = 1.5f, tanY = 1.f;                    // how wide it sees
};
View ViewFrom(const V3& eye, float yaw, float pitch); // the mode's own count, when the game's camera is not known

// Adds it to both lists. density: 1 all of it, less: fewer soft pieces (the marks and the things themselves stay).
void Build(const Shot& s, const View& view, float density, vm::Drawn& solid, Soft& soft);

} // namespace scit::shooter::afx
