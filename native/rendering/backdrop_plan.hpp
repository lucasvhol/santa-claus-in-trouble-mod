#pragma once
// v85: what rendering/backdrop needs to know about a level, from its own file (levels/NNN.dat) and elements.txt.
// No game and no device here: tested in tests/native_tests.
//  - the route's lowest floor: under the spawn, every checkpoint, the exit and the presents, the highest standable
//    top below each. The mist is laid just under it, so that what the route stands on stays clear and what hangs
//    below the route sinks into it;
//  - the props that hang in the air (houses, trees, mushrooms with nothing under their feet): the game's levels were
//    made for a camera that never saw below them. They get a base down into the mist;
//  - which of those are far from the route (the setting "Far floating props" hides them).
#include "random/level.hpp"
#include "random/levelwalk.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace scit::rendering::backdrop::plan {

using levelwalk::Rect;
using V3 = level::Vec3;

// v89 Trunk: a cut tree trunk the route stands on (Tree_Top, Tree, Tree_End in a stack), open at its lowest end.
// v98 Flower: Rosso's tall flowers, their stems cut off below. Block: his stone walls that nothing stands under.
enum class Kind { House, Tree, Mushroom, Trunk, Flower, Block };

struct Prop {
    Kind kind = Kind::House;
    uint32_t element = 0;
    V3 pos;                       // where the level places it (the draw's translation)
    Rect box{};                   // its mesh's bounds in the world (a trunk: its whole stack's)
    bool floating = false;        // nothing under its feet
    bool stray = false;           // ... and far from every place on the route
    bool piece = false;           // v89: one of the level's own pieces (a house on the route, a trunk): never hidden
    // v94, a trunk: the scale its pieces are drawn at (the game's one trunk mesh: 4.2 small, 6.3, 8.4 big), whether its
    // lowest piece is an end (its fringe hangs 0.905 x scale under its place) and the places of all its pieces;
    // `capped`: a Tree_Top lies on it (a platform); `crown`: the route never comes near its top, which gets a fir.
    float scale = 0.f;
    bool lowEnd = false, capped = false, crown = false;
    std::vector<V3> stack;
};

struct Plan {
    bool route = false;           // routeLow is known
    float routeLow = 0.f;         // the lowest floor the route stands on
    float routeHigh = 0.f;        // v89: the highest floor it stands on
    bool tall = false;            // v89: a climb (towers, the way home): see Make
    std::vector<V3> points;       // spawn, checkpoints, exit, presents
    std::vector<Prop> props;
    int floating = 0, strays = 0;
    std::vector<Rect> solid;      // v86: the level's own pieces, not its decoration (the valley keeps away from them)
    // v94: where the game draws a trunk's middle piece and a big or giant fir: their draws are copied (see Echoes).
    std::vector<V3> trunkMids, firs;
    bool rosso = false;           // v98: one of Rosso's levels (importer/rosso.cpp): meadows, not snow
};

// v94: the game's trunk mesh is 1.905 m tall per unit of its scale (12 m at 6.3), its end piece 0.905; its fir mesh
// spans -0.28 .. 0.54 of its scale in height and 0.81 across (the giant fir is drawn at 22.1).
constexpr float kTrunkUnit = 1.905f, kTrunkEnd = 0.905f, kFirLow = 0.28f, kFirHigh = 0.54f, kFirWide = 0.81f;
// A crown: the fir at 3.5 times its trunk's scale (the giant fir on a 6.3 trunk), on tops kCrownClear over every
// place on the route within kCrownNear.
constexpr float kCrownScale = 3.5f, kCrownClear = 4.f, kCrownNear = 25.f;
inline float TrunkScale(const std::string& name) {
    if (name.find("Giant") != std::string::npos) return 0.f;   // v98: Rosso's thickest has a mesh of its own: never copied
    return name.find("Small") != std::string::npos ? 4.2f : name.find("Big") != std::string::npos ? 8.4f : 6.3f;
}

constexpr float kStrayDistance = 45.f;   // metres from the nearest place on the route
// v89: a level is tall when its route climbs more than kTallClimb, or when a quarter of its floating props hang
// kIsland or more over its lowest floor. There a prop that would need more than kIsland of support stands on a
// floating rock island instead of a column, and the valley no longer falls away under pieces far overhead.
constexpr float kTallClimb = 15.f, kIsland = 12.f;
constexpr float kGroundPiece = 6.f;      // v89: a piece whose bottom is this close over the lowest floor reads as ground

inline bool StartsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

// Which props get a base. Hills, giant half trees, signs, torches and the like do not.
inline std::string PlainName(const std::string& name) { return StartsWith(name, "RR_") ? name.substr(3) : name; }   // Rosso's pieces (importer/rosso.cpp) under the names both games use
inline bool KindOf(const std::string& given, Kind& k) {
    const std::string name = PlainName(given);
    if (StartsWith(given, "RR_")) {
        if (name == "Mushroom_Tree") return false;   // it grows out of a trunk's side
        if (StartsWith(name, "DECO_Blume")) { k = Kind::Flower; return true; }
        if (StartsWith(name, "Wall_")) { k = Kind::Block; return true; }
        if (StartsWith(name, "Fir_Tree")) { k = Kind::Tree; return true; }
    }
    if (StartsWith(name, "House_") || name == "Kamin") { k = Kind::House; return true; }
    if (StartsWith(name, "DECO_Fir_Tree") || StartsWith(name, "Deco_DeadTree")) { k = Kind::Tree; return true; }
    if (StartsWith(name, "Mushroom_")) { k = Kind::Mushroom; return true; }
    return false;
}
// v89: the cut trunk pieces (blueprint_dress.inc Column, the forest chapters): Tree_Top*, Tree, Tree_Small, Tree_Big, Tree_End*.
// v95: and the short pieces (Tree_Short, _Small, _Big): stumps standing on the floor under a cut top (2-2, 3-1).
// Left out, the top alone looked like a trunk hanging over the floor, and a base or the game's trunk went on down
// through the stump: brown logs lying on the floor.
inline bool TrunkPiece(const std::string& given) {
    const std::string name = PlainName(given);
    return StartsWith(name, "Tree_Top") || StartsWith(name, "Tree_End") || StartsWith(name, "Tree_Short") || name == "Tree" || name == "Tree_Small" ||
           name == "Tree_Big" || (name == "Tree_Giant" && StartsWith(given, "RR_"));
}

// The mesh box of an element at a record, turned by its quarter turns (as levelwalk::BoxesAt turns collision boxes).
inline Rect VisualAt(const levelwalk::ElementInfo& e, const level::Record& r) {
    float ox = e.visual.ox, oz = e.visual.oz, hx = e.visual.hx, hz = e.visual.hz;
    for (int t = 0; t < (r.rotation & 3); ++t) { const float x = ox; ox = oz; oz = -x; std::swap(hx, hz); }
    return { r.a.x + ox - hx, r.a.x + ox + hx, r.a.z + oz - hz, r.a.z + oz + hz, r.a.y + e.visual.y0, r.a.y + e.visual.y1 };
}

inline bool Pickup(levelwalk::Kind k) {
    return k == levelwalk::kPresentA || k == levelwalk::kPresentB || k == levelwalk::kPresentC || k == levelwalk::kLife || k == levelwalk::kEnemy;
}

inline Plan Make(const level::Level& lv, const levelwalk::Elements& el) {
    Plan p;
    // Everything that can hold something up, as boxes in the world.
    std::vector<Rect> solid;
    std::vector<int> owner;
    std::vector<Rect> one;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const level::Record& r = lv.records[i];
        if (r.kind != 1) continue;
        const levelwalk::ElementInfo& e = el.Get(r.element);
        if (Pickup(e.kind) || e.Moves()) continue;
        one.clear();
        if (e.Phys()) levelwalk::BoxesAt(e, r, r.a, false, one);
        else if (e.hasVisual) one.push_back(VisualAt(e, r));
        for (const Rect& b : one) {
            solid.push_back(b);
            owner.push_back(int(i));
            if (e.kind != levelwalk::kDeco) p.solid.push_back(b);   // the props themselves are not what the valley keeps from
        }
    }
    // The floor under a place: the highest top within 6 m below it (1 m around in x/z).
    const auto floorUnder = [&](const V3& at, float& top) {
        bool found = false;
        for (const Rect& b : solid) {
            if (at.x < b.x0 - 1.f || at.x > b.x1 + 1.f || at.z < b.z0 - 1.f || at.z > b.z1 + 1.f) continue;
            if (b.y1 > at.y + 0.6f || b.y1 < at.y - 6.f) continue;
            if (!found || b.y1 > top) top = b.y1;
            found = true;
        }
        return found;
    };
    const auto addPoint = [&](const V3& at) {
        p.points.push_back(at);
        float top = 0.f;
        const float floor = floorUnder(at, top) ? top : at.y - 1.5f;
        if (!p.route || floor < p.routeLow) p.routeLow = floor;
        if (!p.route || floor > p.routeHigh) p.routeHigh = floor;
        p.route = true;
    };
    for (const level::Record& r : lv.records) if (r.kind == 1 && StartsWith(el.Get(r.element).name, "RR_")) { p.rosso = true; break; }
    addPoint(levelwalk::Spawn(lv));
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const levelwalk::Kind k = el.Of(r.element);
        if (k == levelwalk::kSave || k == levelwalk::kExit || k == levelwalk::kPresentA || k == levelwalk::kPresentB || k == levelwalk::kPresentC || k == levelwalk::kLife)
            addPoint(r.a);
    }
    // The props, and whether anything holds them up: a top in the lower part of the prop, under its middle.
    // `skip`: records that are part of the prop itself (a trunk's stack).
    std::vector<int> skip;
    const auto heldUp = [&](const Rect& box, int self) {
        const float h = box.y1 - box.y0;
        const float cx = 0.5f * (box.x0 + box.x1), cz = 0.5f * (box.z0 + box.z1);
        const float ix = 0.3f * (box.x1 - box.x0) * 0.5f, iz = 0.3f * (box.z1 - box.z0) * 0.5f;
        for (size_t s = 0; s < solid.size(); ++s) {
            if (owner[s] == self || std::find(skip.begin(), skip.end(), owner[s]) != skip.end()) continue;
            const Rect& b = solid[s];
            if (b.x1 < cx - ix || b.x0 > cx + ix || b.z1 < cz - iz || b.z0 > cz + iz) continue;
            if (b.y1 >= box.y0 - 1.2f && b.y1 <= box.y0 + 0.6f * h) return true;
        }
        return false;
    };
    std::vector<Rect> seen;   // the meshes' own bounds: a wall's collision can lie behind what one sees of it
    if (p.rosso) for (const level::Record& r : lv.records) if (r.kind == 1 && el.Get(r.element).hasVisual && !Pickup(el.Get(r.element).kind)) seen.push_back(VisualAt(el.Get(r.element), r));
    // v98: anything at all below a box, or a way that something moves on: no column may stand there.
    const auto clearBelow = [&](const Rect& box) {
        // (a thin wall's lower half can stand a little before or behind it)
        const float mx = box.x1 - box.x0 > 0.8f ? -0.1f : 0.5f, mz = box.z1 - box.z0 > 0.8f ? -0.1f : 0.5f;
        const Rect in{ box.x0 - mx, box.x1 + mx, box.z0 - mz, box.z1 + mz, 0.f, 0.f };
        const auto under = [&](const Rect& b) { return b.x1 > in.x0 && b.x0 < in.x1 && b.z1 > in.z0 && b.z0 < in.z1 && b.y0 < box.y0 - 0.05f; };
        for (const Rect& b : solid) if (under(b)) return false;
        for (const Rect& b : seen) if (under(b)) return false;
        const auto beside = [&](const V3& q, float room) { return q.x > in.x0 - room && q.x < in.x1 + room && q.z > in.z0 - room && q.z < in.z1 + room && q.y < box.y0 + 1.f; };
        for (const V3& q : p.points) if (beside(q, 1.5f)) return false;
        for (const level::Record& r : lv.records) {
            if (r.kind != 1) continue;
            const levelwalk::ElementInfo& e = el.Get(r.element);
            if (!e.Moves() && !Pickup(e.kind)) continue;
            for (int k = 0; k <= 8; ++k) {
                const float t = float(k) / 8.f;
                if (beside({ r.a.x + (r.b.x - r.a.x) * t, r.a.y + (r.b.y - r.a.y) * t, r.a.z + (r.b.z - r.a.z) * t }, 2.f)) return false;
            }
        }
        for (const level::Path& w : lv.paths) for (const V3& q : w.points) if (beside(q, 2.f)) return false;
        return true;
    };
    const auto keep = [&](Prop& pr, int self) {
        if (pr.box.y1 - pr.box.y0 < 0.2f) return;
        pr.floating = pr.kind == Kind::Block ? clearBelow(pr.box) : !heldUp(pr.box, self);
        if (pr.kind == Kind::Block && !pr.floating) return;   // (hundreds of them, and none is of use)
        if (pr.floating) {
            ++p.floating;
            const float cx = 0.5f * (pr.box.x0 + pr.box.x1), cz = 0.5f * (pr.box.z0 + pr.box.z1);
            float nearest = 1e9f;
            for (const V3& q : p.points) nearest = std::min(nearest, std::hypot(q.x - cx, q.z - cz));
            pr.stray = !pr.piece && nearest > kStrayDistance;   // a piece of the level is never hidden
            p.strays += pr.stray ? 1 : 0;
        }
        p.props.push_back(pr);
    };
    // v94: the draws to copy (see Echoes).
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const std::string n = PlainName(el.Get(r.element).name);
        if (n == "Tree" || n == "Tree_Small" || n == "Tree_Big") p.trunkMids.push_back(r.a);
        else if (n == "DECO_Fir_Tree_Giant" || n == "DECO_Fir_Tree_Big") p.firs.push_back(r.a);
    }
    std::vector<char> inStack(lv.records.size(), 0);
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const level::Record& r = lv.records[i];
        if (r.kind != 1 || inStack[i]) continue;
        const levelwalk::ElementInfo& e = el.Get(r.element);
        if (!e.hasVisual) continue;
        if (TrunkPiece(e.name)) {
            // v89: a trunk is the stack of pieces at its place; it needs a base only at the stack's lowest end.
            skip.clear();
            Prop pr;
            pr.kind = Kind::Trunk;
            pr.piece = true;
            pr.box = VisualAt(e, r);
            size_t lowest = i;
            for (size_t j = i; j < lv.records.size(); ++j) {
                const level::Record& q = lv.records[j];
                if (q.kind != 1 || std::fabs(q.a.x - r.a.x) > 0.3f || std::fabs(q.a.z - r.a.z) > 0.3f) continue;
                const levelwalk::ElementInfo& qe = el.Get(q.element);
                if (!qe.hasVisual || !TrunkPiece(qe.name)) continue;
                inStack[j] = 1;
                skip.push_back(int(j));
                pr.stack.push_back(q.a);
                pr.capped = pr.capped || StartsWith(PlainName(qe.name), "Tree_Top");
                const Rect b = VisualAt(qe, q);
                if (b.y0 < pr.box.y0) lowest = j;
                pr.box = { std::min(pr.box.x0, b.x0), std::max(pr.box.x1, b.x1), std::min(pr.box.z0, b.z0), std::max(pr.box.z1, b.z1),
                           std::min(pr.box.y0, b.y0), std::max(pr.box.y1, b.y1) };
            }
            pr.element = lv.records[lowest].element;
            pr.pos = lv.records[lowest].a;   // its lowest piece's draw
            const std::string& lowName = el.Get(pr.element).name;
            pr.scale = TrunkScale(lowName);
            pr.lowEnd = StartsWith(PlainName(lowName), "Tree_End");
            // Only the lowest 4 m count as its feet (a stack can be 40 m tall).
            Rect feet = pr.box;
            feet.y1 = std::min(feet.y1, feet.y0 + 4.f);
            pr.floating = !heldUp(feet, int(lowest));
            if (pr.floating) ++p.floating;
            // v94: an open top the route never reaches (the originals' giant trunks rise out of the old camera's
            // view) gets a fir: where nothing else of the level is in the way and no place on the route is near.
            if (!pr.capped && p.route) {
                const float cx = pr.pos.x, cz = pr.pos.z, top = pr.box.y1;
                const float s = kCrownScale * pr.scale, reach = 0.5f * kFirWide * s, high = top + kFirHigh * s;
                bool clear = true;
                for (const V3& q : p.points)
                    if (std::hypot(q.x - cx, q.z - cz) < std::max(kCrownNear, reach + 3.f) && q.y > top - kCrownClear) clear = false;
                for (size_t s2 = 0; s2 < solid.size() && clear; ++s2) {
                    if (std::find(skip.begin(), skip.end(), owner[s2]) != skip.end()) continue;
                    const Rect& b = solid[s2];
                    if (el.Get(lv.records[size_t(owner[s2])].element).kind == levelwalk::kDeco) continue;
                    if (b.x1 < cx - reach || b.x0 > cx + reach || b.z1 < cz - reach || b.z0 > cz + reach) continue;
                    if (b.y1 > top + 0.5f && b.y0 < high) clear = false;
                }
                pr.crown = clear;
            }
            p.props.push_back(pr);
            skip.clear();
            continue;
        }
        Kind kind;
        if (!KindOf(e.name, kind)) continue;
        // v89: houses that are pieces of the level (rooftop routes stand on them) hang in the air as well.
        if (e.kind != levelwalk::kDeco && kind != Kind::House && !StartsWith(e.name, "RR_")) continue;
        Prop pr;
        pr.kind = kind;
        pr.element = r.element;
        pr.pos = r.a;
        pr.box = VisualAt(e, r);
        pr.piece = e.kind != levelwalk::kDeco;
        keep(pr, int(i));
    }
    // v89: a tall level (see kTallClimb).
    int high = 0;
    for (const Prop& pr : p.props) high += pr.floating && pr.box.y0 >= p.routeLow + kIsland ? 1 : 0;
    p.tall = p.route && (p.routeHigh - p.routeLow > kTallClimb || (high >= 4 && high * 4 >= p.floating));
    return p;
}

// v89: where a prop's ground is for the valley: a tree's trunk stands at its place, a house shows some wall
// (some house pivots sit up at the eaves: the wall is exposed, its foot kept in the snow).
inline float GroundOf(const Prop& pr) {
    if (pr.kind == Kind::House) return pr.pos.y - std::clamp(pr.pos.y - pr.box.y0 - 0.6f, 0.f, 2.2f);
    if (pr.kind == Kind::Trunk) return pr.box.y0;
    return pr.pos.y;
}


// ---- the bases --------------------------------------------------------------------------------------------------
// Triangles (three corners each) under every floating prop that is not hidden, from its feet down to `mistBottom`
// (where the mist is thick), drawn with the game's fog: they fade into the mist as they go down.
//  - a house stands on a stone foundation, inside the walls (its mesh box has the roof's overhang);
//  - a tree on a rock pillar with snow on top, narrowing as it goes down;
//  - a mushroom on its own stem, made long.
struct Corner { float x, y, z; uint32_t colour; };   // colour: A8R8G8B8

inline float Hash(float x, float z, int i) {
    const float h = std::sin(x * 12.9898f + z * 78.233f + float(i) * 37.719f) * 43758.5453f;
    return h - std::floor(h);
}
inline uint32_t Shade(const float rgb[3], float light) {
    const auto b = [&](float c) { return uint32_t(std::clamp(c * light, 0.f, 1.f) * 255.f + 0.5f); };
    return 0xFF000000u | (b(rgb[0]) << 16) | (b(rgb[1]) << 8) | b(rgb[2]);
}
// How much light a face gets that faces (nx, nz) sideways, or up when up: from above and a little from one side.
inline float Light(float nx, float nz, bool up) { return up ? 1.f : 0.62f + 0.3f * std::max(0.f, 0.55f * nx - 0.83f * nz); }

// One ring after another, each `sides` corners round (cx, cz); ring k at heights[k] with radii[k] (jitter per corner).
// v89 `sx`, `sz`: the rings stretched along x and z (an island under a long house).
inline void Spire(std::vector<Corner>& out, float cx, float cz, int sides, const std::vector<float>& heights, const std::vector<float>& radii,
                  const std::vector<const float*>& colours, float jitter, float sx = 1.f, float sz = 1.f, float twist = 0.4f) {
    const auto at = [&](size_t k, int j, float& x, float& z) {
        const float a = 6.2831853f * float(j % sides) / float(sides) + twist * float(k);
        const float r = radii[k] * (1.f + jitter * (Hash(cx, cz, int(k) * 31 + j % sides) - 0.5f));
        x = cx + sx * r * std::cos(a);
        z = cz + sz * r * std::sin(a);
    };
    for (size_t k = 0; k + 1 < heights.size(); ++k)
        for (int j = 0; j < sides; ++j) {
            float x0, z0, x1, z1, x2, z2, x3, z3;
            at(k, j, x0, z0); at(k, j + 1, x1, z1); at(k + 1, j, x2, z2); at(k + 1, j + 1, x3, z3);
            const float a = 6.2831853f * (float(j) + 0.5f) / float(sides) + twist * float(k);
            // A ring that is wider than the next one faces up as much as out (an island's snowy top).
            const bool up = radii[k + 1] > radii[k] && heights[k] - heights[k + 1] < 0.6f * (radii[k + 1] - radii[k]);
            const float l = up ? 0.92f : Light(std::cos(a), std::sin(a), false);
            const uint32_t top = Shade(colours[k], l), low = Shade(colours[k + 1], l);
            out.push_back({ x0, heights[k], z0, top }); out.push_back({ x2, heights[k + 1], z2, low }); out.push_back({ x1, heights[k], z1, top });
            out.push_back({ x1, heights[k], z1, top }); out.push_back({ x2, heights[k + 1], z2, low }); out.push_back({ x3, heights[k + 1], z3, low });
        }
}

// v94: the bases are dark (the user's wish): night rock and stone that sink into the mist, under a dusk-blue snow
// that never outshines the level's own.
inline const float kDuskSnow[3] = { 0.34f, 0.36f, 0.44f }, kDuskSnowEdge[3] = { 0.25f, 0.26f, 0.32f };
inline const float kNightRock[3] = { 0.13f, 0.12f, 0.14f }, kNightRockLow[3] = { 0.075f, 0.07f, 0.085f };

// v98: what the bases and the valley are made of, by the level's world (snow, or Rosso's meadows) and its light.
struct Palette {
    float cap[3], capEdge[3], rock[3], rockLow[3];       // a tree's mound, an island
    float stone[3], stoneLow[3], stoneTop[3];            // under a house
    float stem[3], stemLow[3], bark[3], barkLow[3];
    float wall[3], wallLow[3];                           // under Rosso's walls
    float ground[3];                                     // the valley (a winter night takes it from the mist instead)
};
inline const Palette kSnowNight = {
    { 0.34f, 0.36f, 0.44f }, { 0.25f, 0.26f, 0.32f }, { 0.13f, 0.12f, 0.14f }, { 0.075f, 0.07f, 0.085f },
    // Dark night-shadowed foundations so house extensions blend cleanly under black lower walls and into the mist.
    { 0.028f, 0.026f, 0.034f }, { 0.014f, 0.013f, 0.022f }, { 0.030f, 0.028f, 0.036f },
    { 0.62f, 0.58f, 0.52f }, { 0.40f, 0.37f, 0.35f }, { 0.20f, 0.15f, 0.12f }, { 0.10f, 0.075f, 0.065f },
    { 0.13f, 0.12f, 0.12f }, { 0.08f, 0.07f, 0.08f }, { 0.36f, 0.38f, 0.44f } };
inline const Palette kSnowDay = {
    { 0.86f, 0.90f, 0.97f }, { 0.66f, 0.71f, 0.80f }, { 0.45f, 0.43f, 0.44f }, { 0.38f, 0.38f, 0.42f },
    { 0.33f, 0.30f, 0.29f }, { 0.30f, 0.29f, 0.31f }, { 0.36f, 0.33f, 0.32f },
    { 0.80f, 0.75f, 0.66f }, { 0.64f, 0.60f, 0.55f }, { 0.42f, 0.31f, 0.22f }, { 0.34f, 0.27f, 0.22f },
    { 0.40f, 0.36f, 0.30f }, { 0.36f, 0.34f, 0.32f }, { 0.84f, 0.89f, 0.97f } };
inline const Palette kMeadowDay = {
    { 0.34f, 0.54f, 0.14f }, { 0.24f, 0.36f, 0.10f }, { 0.42f, 0.32f, 0.19f }, { 0.34f, 0.28f, 0.20f },
    { 0.36f, 0.32f, 0.25f }, { 0.32f, 0.29f, 0.25f }, { 0.38f, 0.34f, 0.27f },
    { 0.40f, 0.56f, 0.15f }, { 0.31f, 0.44f, 0.17f }, { 0.47f, 0.32f, 0.14f }, { 0.36f, 0.26f, 0.15f },
    { 0.33f, 0.29f, 0.20f }, { 0.30f, 0.28f, 0.23f }, { 0.36f, 0.54f, 0.20f } };
inline const Palette kMeadowNight = {
    { 0.12f, 0.20f, 0.12f }, { 0.08f, 0.13f, 0.09f }, { 0.13f, 0.11f, 0.11f }, { 0.085f, 0.075f, 0.09f },
    { 0.11f, 0.10f, 0.11f }, { 0.07f, 0.065f, 0.08f }, { 0.12f, 0.11f, 0.12f },
    { 0.14f, 0.21f, 0.12f }, { 0.09f, 0.13f, 0.10f }, { 0.17f, 0.125f, 0.095f }, { 0.10f, 0.08f, 0.075f },
    { 0.11f, 0.10f, 0.10f }, { 0.075f, 0.07f, 0.08f }, { 0.12f, 0.19f, 0.14f } };
inline const Palette& Colours(bool rosso, bool day) { return rosso ? (day ? kMeadowDay : kMeadowNight) : day ? kSnowDay : kSnowNight; }

// v89: a floating rock island under a prop high over a tall level's valley: a snowy top at `top` (`rx` x `rz` round
// (cx, cz)), a short rocky collar, then rock that narrows to a point `depth` below (4 to 7 m, more for bigger props).
// v94: dark, and rough: more rings, each one's corners further in or out, so it no longer reads as a grey cone.
inline void Island(std::vector<Corner>& out, float cx, float cz, float top, float rx, float rz, const Palette& c = kSnowNight) {
    const float r = std::max(rx, rz), depth = std::clamp(2.4f + 1.f * r, 4.f, 7.f);
    const float sx = rx / r, sz = rz / r;
    const std::vector<float> h = { top + 0.12f * std::min(r, 3.f), top, top - 0.3f, top - 0.85f, top - 0.3f * depth, top - 0.48f * depth,
                                   top - 0.64f * depth, top - 0.8f * depth, top - 0.92f * depth, top - depth };
    const std::vector<float> rad = { 0.04f * r, r, 1.04f * r, 0.97f * r, 0.84f * r, 0.66f * r, 0.47f * r, 0.28f * r, 0.13f * r, 0.03f * r };
    const std::vector<const float*> col = { c.cap, c.cap, c.capEdge, c.rock, c.rock, c.rock, c.rockLow, c.rockLow, c.rockLow, c.rockLow };
    Spire(out, cx, cz, 13, h, rad, col, 0.34f, sx, sz, 0.21f);
}

// v98: a flower's stem from its cut end down: a round stalk that swings a little aside and back as it goes, a little
// thicker lower down.
inline void Stalk(std::vector<Corner>& out, float x, float z, float top, float bottom, float r, const Palette& c) {
    constexpr int kSides = 7;
    const float length = top - bottom, lean = std::min(0.9f, 0.05f * length), turn = 6.2831853f * Hash(x, z, 11), wave = 5.f + 3.f * Hash(x, z, 12);
    const int steps = std::clamp(int(length / 0.9f), 2, 40);
    const auto ring = [&](int k, int j, bool bright) {
        const float t = float(k) / float(steps), d = length * t, a = 6.2831853f * float(j % kSides) / float(kSides);
        const float aside = lean * std::sin(6.2831853f * d / wave) * std::min(1.f, d / 2.f), rr = r * (1.f + 0.5f * t);
        const float light = 0.62f + 0.5f * std::max(0.f, 0.55f * std::cos(a) - 0.83f * std::sin(a));
        return Corner{ x + aside * std::cos(turn) + rr * std::cos(a), top - d, z + aside * std::sin(turn) + rr * std::sin(a), Shade(bright ? c.stem : c.stemLow, light) };
    };
    for (int k = 0; k < steps; ++k)
        for (int j = 0; j < kSides; ++j) {
            const bool a = k * 2 < steps, b = (k + 1) * 2 < steps;
            const Corner p = ring(k, j, a), q = ring(k, j + 1, a), s = ring(k + 1, j, b), t = ring(k + 1, j + 1, b);
            out.push_back(p); out.push_back(s); out.push_back(q);
            out.push_back(q); out.push_back(s); out.push_back(t);
        }
}

struct Valley;
inline float GroundUnder(const Valley& v, float cx, float cz, float hx, float hz);
// What a prop stands on, for the log and the tests.
enum class Base { None, Foundation, Pillar, Stem, Island, Trunk, Column };
// v89: which corners of Bases' output belong to which prop, so that a base is drawn only with its prop.
// v94 `kind`: a trunk's own is left out where the game's trunk is copied down instead (Echoes).
struct Range { uint32_t prop = 0, first = 0, count = 0; Base kind = Base::None; };
// `valley` (v86, may be null): where there is ground under a prop, its base goes down to it (and none is needed
// when the ground is at its feet); elsewhere into the mist.
// v89: on a tall level (Plan::tall), a prop that would need more than kIsland of support gets an Island; a cut trunk
// goes on down as a trunk; house foundations have a top (they never look like empty boxes); `ranges` (may be null)
// gets one entry per prop with a base, `kinds` (may be null) what each prop got.
inline void Bases(const Plan& p, float mistBottom, bool hideStrays, std::vector<Corner>& out, const Valley* valley = nullptr,
                  std::vector<Range>* ranges = nullptr, std::vector<Base>* kinds = nullptr, const Palette& colours = kSnowNight) {
    out.clear();
    if (ranges) ranges->clear();
    if (kinds) kinds->assign(p.props.size(), Base::None);
    const float *const stone = colours.stone, *const stoneLow = colours.stoneLow, *const stoneTop = colours.stoneTop;
    const float *const snow = colours.cap, *const rock = colours.rock, *const rockLow = colours.rockLow;
    const float *const stem = colours.stem, *const stemLow = colours.stemLow, *const bark = colours.bark, *const barkLow = colours.barkLow;
    for (size_t index = 0; index < p.props.size(); ++index) {
        const Prop& pr = p.props[index];
        if (!pr.floating || (pr.stray && hideStrays)) continue;
        const float feet = pr.box.y0;
        if (feet < mistBottom + 0.5f) continue;   // already deep in the mist
        const size_t first = out.size();
        const float cx = 0.5f * (pr.box.x0 + pr.box.x1), cz = 0.5f * (pr.box.z0 + pr.box.z1);
        float bottom = std::max(mistBottom - 4.f, feet - 80.f);
        const float hx = 0.5f * (pr.box.x1 - pr.box.x0), hz = 0.5f * (pr.box.z1 - pr.box.z0);
        const bool tree = pr.kind == Kind::Tree, trunk = pr.kind == Kind::Trunk;
        // v94: a trunk's base is as wide as the trunk (it was 0.42 of it: a thin pole under a giant log).
        const float r = trunk ? std::clamp(0.97f * std::min(hx, hz), 0.4f, 4.5f)
                      : tree ? std::clamp(0.32f * std::min(hx, hz), 0.7f, 2.6f) : std::clamp(0.18f * std::min(hx, hz), 0.08f, 0.6f);
        float ground = -1e9f;
        if (valley) {
            // A house may straddle the bank. Its downhill wall needs support even if the centre is buried.
            ground = pr.kind == Kind::House ? GroundUnder(*valley, cx, cz, 0.78f * hx, 0.78f * hz)
                : GroundUnder(*valley, tree ? pr.pos.x : cx, tree ? pr.pos.z : cz, 1.25f * r, 1.25f * r);
            if (ground >= feet) continue;
            if (ground > mistBottom) bottom = ground - 1.f;
        }
        Base got = Base::None;
        if (pr.kind == Kind::Flower || pr.kind == Kind::Block) {   // v98
            if (pr.kind == Kind::Flower) {
                Stalk(out, pr.pos.x, pr.pos.z, feet + 0.05f, bottom, std::clamp(0.018f * (pr.box.y1 - pr.box.y0), 0.10f, 0.26f), colours);
                got = Base::Stem;
            } else {
                const float x0 = pr.box.x0, x1 = pr.box.x1, z0 = pr.box.z0, z1 = pr.box.z1;
                constexpr uint32_t kStones = 0x7FFFFFFFu;   // half its alpha: the pixel program lays stones on it (scenery.hlsl)
                const float side[4][6] = { { x0, z0, x1, z0, 0, -1 }, { x1, z0, x1, z1, 1, 0 }, { x1, z1, x0, z1, 0, 1 }, { x0, z1, x0, z0, -1, 0 } };
                for (const auto& f : side) {
                    const float l = 0.45f + 0.6f * Light(f[4], f[5], false);
                    const uint32_t a = Shade(colours.wall, l) & kStones, b = Shade(colours.wallLow, l) & kStones;
                    out.push_back({ f[0], feet, f[1], a }); out.push_back({ f[2], feet, f[3], a }); out.push_back({ f[0], bottom, f[1], b });
                    out.push_back({ f[2], feet, f[3], a }); out.push_back({ f[2], bottom, f[3], b }); out.push_back({ f[0], bottom, f[1], b });
                }
                got = Base::Column;
            }
            if (kinds) (*kinds)[index] = got;
            if (ranges) ranges->push_back({ uint32_t(index), uint32_t(first), uint32_t(out.size() - first), got });
            continue;
        }
        // How high it hangs over the ground (the valley's, which never comes nearer than 2.5 m under the lowest floor):
        // a prop low on the level keeps its column down into the mist.
        if (!trunk && p.tall && feet - std::max(ground, p.routeLow - 2.5f) > kIsland) {
            // v89: high over a tall level: a floating island rather than a column 20 or 40 m tall.
            const float px = tree ? pr.pos.x : cx, pz = tree ? pr.pos.z : cz;
            if (pr.kind == Kind::House) Island(out, cx, cz, feet + 0.4f, 1.08f * hx, 1.08f * hz, colours);
            else if (tree) Island(out, px, pz, feet + 0.25f, std::max(1.4f, 0.6f * std::min(hx, hz)), std::max(1.4f, 0.6f * std::min(hx, hz)), colours);
            else Island(out, px, pz, feet + 0.1f, std::max(0.8f, 0.5f * std::min(hx, hz)), std::max(0.8f, 0.5f * std::min(hx, hz)), colours);
            got = Base::Island;
        } else if (pr.kind == Kind::House) {
            const float x0 = cx - 0.78f * hx, x1 = cx + 0.78f * hx, z0 = cz - 0.78f * hz, z1 = cz + 0.78f * hz, y0 = feet + 0.4f;
            const float side[4][6] = { { x0, z0, x1, z0, 0, -1 }, { x1, z0, x1, z1, 1, 0 }, { x1, z1, x0, z1, 0, 1 }, { x0, z1, x0, z0, -1, 0 } };
            for (const auto& f : side) {
                const float l = 0.72f + 0.28f * Light(f[4], f[5], false);
                const uint32_t a = Shade(stone, l), b = Shade(stoneLow, l);
                out.push_back({ f[0], y0, f[1], a }); out.push_back({ f[2], y0, f[3], a }); out.push_back({ f[0], bottom, f[1], b });
                out.push_back({ f[2], y0, f[3], a }); out.push_back({ f[2], bottom, f[3], b }); out.push_back({ f[0], bottom, f[1], b });
            }
            // v89: its top, so that it is a stone block where the game leaves the house out, never an open box.
            const uint32_t t = Shade(stoneTop, 1.f);
            out.push_back({ x0, y0, z0, t }); out.push_back({ x0, y0, z1, t }); out.push_back({ x1, y0, z0, t });
            out.push_back({ x1, y0, z0, t }); out.push_back({ x0, y0, z1, t }); out.push_back({ x1, y0, z1, t });
            got = Base::Foundation;
        } else if (trunk) {
            // v89: a cut trunk goes on down as a trunk, from just inside its open end (which it closes).
            const float top = feet + 0.6f;
            std::vector<float> h = { top + 0.3f, top };
            std::vector<float> rad = { 0.02f, 0.97f * r };
            std::vector<const float*> col = { barkLow, bark };
            const float length = top - bottom;
            const int steps = std::clamp(int(length / 3.f), 1, 16);
            for (int k = 1; k <= steps; ++k) {
                const float t = float(k) / float(steps);
                h.push_back(top - length * t);
                rad.push_back(0.97f * r * (1.f + 0.08f * t));
                col.push_back(t < 0.4f ? bark : barkLow);
            }
            Spire(out, cx, cz, 12, h, rad, col, 0.06f, 1.f, 1.f, 0.f);
            got = pr.scale > 0.f ? Base::Trunk : Base::Column;   // v98: one that no copy of the game's trunk takes over
        } else {
            const float top = feet + (tree ? 0.25f : 0.1f);
            const float px = tree ? pr.pos.x : cx, pz = tree ? pr.pos.z : cz;   // a tree's trunk stands at its place
            std::vector<float> h, rad;
            std::vector<const float*> col;
            if (tree) {   // a snow cap, its edge, then rock
                h = { top + 0.2f * r, top, top - 0.35f * r }; rad = { 0.05f, r, 1.05f * r }; col = { snow, snow, rock };
            } else {
                h = { top }; rad = { r }; col = { stem };
            }
            const float from = h.back(), length = from - bottom;
            const int steps = std::clamp(int(length / 2.5f), 1, 14);
            for (int k = 1; k <= steps; ++k) {
                const float t = float(k) / float(steps);
                h.push_back(from - length * t);
                // v94: a tree's rock spreads as it goes down, a mound into the ground (it narrowed: a flower pot).
                rad.push_back(tree ? r * (1.05f + 0.6f * t * std::sqrt(t)) : r * (1.f - 0.2f * t));
                col.push_back(tree ? (t < 0.5f ? rock : rockLow) : (t < 0.5f ? stem : stemLow));
            }
            Spire(out, px, pz, tree ? 9 : 7, h, rad, col, tree ? 0.35f : 0.f);
            got = tree ? Base::Pillar : Base::Stem;
        }
        if (kinds) (*kinds)[index] = got;
        if (ranges && out.size() > first) ranges->push_back({ uint32_t(index), uint32_t(first), uint32_t(out.size() - first), got });
    }
}

// ---- v94: copies of the game's own trunk and fir ----------------------------------------------------------------
// The originals' giant trunks were cut off where the old camera stopped looking: the top in mid-air, the bottom a
// fringe over nothing. Here the game's own meshes are drawn again (rendering/backdrop.cpp copies the draw of a trunk's
// middle piece and of a big fir, with its textures and light) at these world matrices (rows of c0..c2, as the game's):
//  - mesh 0: the trunk going on down from its lowest piece into the mist, a little narrower so its surface stays
//    inside the end piece's fringe;
//  - mesh 1: a fir on a top the route never reaches (Prop::crown), so the trunk is a giant tree.
struct Echo { int mesh = 0; uint32_t prop = 0; float rows[3][4]{}; };

inline void EchoRows(Echo& e, float sxz, float sy, float turn, float x, float y, float z) {
    const float c = std::cos(turn), s = std::sin(turn);
    const float rows[3][4] = { { sxz * c, 0.f, sxz * s, x }, { 0.f, sy, 0.f, y }, { -sxz * s, 0.f, sxz * c, z } };
    std::memcpy(e.rows, rows, sizeof rows);
}

// `valley` (may be null) as for Bases: where the ground is, the trunk stops in it. `crowns`: firs on the tops too.
inline void Echoes(const Plan& p, float mistBottom, const Valley* valley, bool crowns, std::vector<Echo>& out) {
    out.clear();
    for (size_t index = 0; index < p.props.size(); ++index) {
        const Prop& pr = p.props[index];
        if (pr.kind != Kind::Trunk || pr.scale <= 0.f) continue;
        const float x = pr.pos.x, z = pr.pos.z, turn = 6.2831853f * Hash(x, z, 5);
        if (crowns && pr.crown) {
            Echo e;
            e.mesh = 1;
            e.prop = uint32_t(index);
            const float s = kCrownScale * pr.scale;
            EchoRows(e, s, s, turn, x, pr.box.y1 + 0.02f * s, z);
            out.push_back(e);
        }
        const float feet = pr.box.y0;
        if (!pr.floating || feet < mistBottom + 0.5f) continue;
        float bottom = std::max(mistBottom - 4.f, feet - 80.f);
        if (valley) {
            const float r = 0.5f * std::min(pr.box.x1 - pr.box.x0, pr.box.z1 - pr.box.z0);
            const float ground = GroundUnder(*valley, x, z, 1.2f * r, 1.2f * r);
            if (ground >= feet) continue;
            if (ground > mistBottom) bottom = ground - 1.f;
        }
        const float height = kTrunkUnit * pr.scale;
        // The first piece's top inside the lowest one: an end piece's lower half (its fringe shows the copy through
        // its gaps), or a middle piece's last 15 cm.
        float at = pr.lowEnd ? pr.pos.y - 0.45f * kTrunkEnd * pr.scale : pr.pos.y - height + 0.15f;
        for (int k = 0; k < 8 && at > bottom; ++k, at -= height - 0.1f) {
            Echo e;
            e.mesh = 0;
            e.prop = uint32_t(index);
            EchoRows(e, 0.985f * pr.scale, pr.scale, 1.5707963f * float(k & 3), x, at, z);
            out.push_back(e);
        }
    }
}

// ---- v86: the valley floor ----------------------------------------------------------------------------------------
// The levels leave their background houses and trees standing on nothing. Here a snowy ground is laid under them, at
// the height of the trunks and lower walls, rolling softly between them. It
// keeps away from the level's own pieces (within a few metres of them it falls away into the mist, so nothing looks
// walkable that is not) and from the route's height, and where no props stand it sinks into the mist too.
// Field: what does not change with the mist (made once a level, on the worker). Valley: the ground for one mist.
struct Field {
    float x0 = 0.f, z0 = 0.f, cell = 4.f;
    int nx = 0, nz = 0;                  // corners
    bool smooth = false;                 // v98: a meadow: long soft waves (the snow has short ones)
    std::vector<float> level;            // metres to the nearest piece of the level (its footprint) that reads as ground (v89: see MakeField)
    std::vector<float> heightAll, nearAll, heightKept, nearKept;   // props' ground height there and the nearest prop's distance (all / far ones left out)
    bool Valid() const { return nx > 1 && nz > 1; }
};

// The valley is shaped by the background props only: the level's own pieces (rooftop houses, trunks) are the route.
// v89: on a tall level the props high over its lowest floor stand on islands: the valley is not drawn up to them.
inline bool ShapesValley(const Plan& p, const Prop& pr) { return pr.floating && !pr.piece && pr.kind != Kind::Flower && pr.kind != Kind::Block && !(p.tall && pr.box.y0 >= p.routeLow + kIsland); }

// `everyPiece`: as before v89, every piece digs (for the level tool's before / after).
inline Field MakeField(const Plan& p, float cell = 4.f, bool everyPiece = false) {
    Field f;
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (const Prop& pr : p.props) if (ShapesValley(p, pr)) { x0 = std::min(x0, pr.pos.x); x1 = std::max(x1, pr.pos.x); z0 = std::min(z0, pr.pos.z); z1 = std::max(z1, pr.pos.z); }
    if (x0 > x1) return f;
    constexpr float kMargin = 40.f, kMost = 520.f;
    const float cx = 0.5f * (x0 + x1), cz = 0.5f * (z0 + z1);
    const float hx = std::min(0.5f * (x1 - x0) + kMargin, 0.5f * kMost), hz = std::min(0.5f * (z1 - z0) + kMargin, 0.5f * kMost);
    f.cell = cell;
    f.smooth = p.rosso;
    f.x0 = std::floor((cx - hx) / cell) * cell;
    f.z0 = std::floor((cz - hz) / cell) * cell;
    f.nx = int(2.f * hx / cell) + 2;
    f.nz = int(2.f * hz / cell) + 2;
    const size_t n = size_t(f.nx) * size_t(f.nz);
    // Distance to the level's pieces: their footprints marked on the corners, then a two-pass chamfer.
    // v89: only pieces whose bottom is near the lowest floor: one 20 m up never digs a hole in the snow below it.
    const float lowCut = p.routeLow + kGroundPiece;
    f.level.assign(n, 1e9f);
    for (const Rect& b : p.solid) {
        if (p.route && !everyPiece && b.y0 > lowCut) continue;
        const int i0 = std::max(0, int(std::ceil((b.x0 - f.x0) / cell))), i1 = std::min(f.nx - 1, int(std::floor((b.x1 - f.x0) / cell)));
        const int k0 = std::max(0, int(std::ceil((b.z0 - f.z0) / cell))), k1 = std::min(f.nz - 1, int(std::floor((b.z1 - f.z0) / cell)));
        for (int k = k0; k <= k1; ++k) for (int i = i0; i <= i1; ++i) f.level[size_t(k) * f.nx + i] = 0.f;
        // a piece narrower than a cell still counts at its nearest corner
        const int ci = int(std::lround((0.5f * (b.x0 + b.x1) - f.x0) / cell)), ck = int(std::lround((0.5f * (b.z0 + b.z1) - f.z0) / cell));
        if (ci >= 0 && ci < f.nx && ck >= 0 && ck < f.nz) f.level[size_t(ck) * f.nx + ci] = std::min(f.level[size_t(ck) * f.nx + ci], 0.5f * cell);
    }
    const float d1 = cell, d2 = cell * 1.4142f;
    for (int k = 0; k < f.nz; ++k) for (int i = 0; i < f.nx; ++i) {
        float& v = f.level[size_t(k) * f.nx + i];
        if (i > 0) v = std::min(v, f.level[size_t(k) * f.nx + i - 1] + d1);
        if (k > 0) {
            v = std::min(v, f.level[size_t(k - 1) * f.nx + i] + d1);
            if (i > 0) v = std::min(v, f.level[size_t(k - 1) * f.nx + i - 1] + d2);
            if (i + 1 < f.nx) v = std::min(v, f.level[size_t(k - 1) * f.nx + i + 1] + d2);
        }
    }
    for (int k = f.nz - 1; k >= 0; --k) for (int i = f.nx - 1; i >= 0; --i) {
        float& v = f.level[size_t(k) * f.nx + i];
        if (i + 1 < f.nx) v = std::min(v, f.level[size_t(k) * f.nx + i + 1] + d1);
        if (k + 1 < f.nz) {
            v = std::min(v, f.level[size_t(k + 1) * f.nx + i] + d1);
            if (i + 1 < f.nx) v = std::min(v, f.level[size_t(k + 1) * f.nx + i + 1] + d2);
            if (i > 0) v = std::min(v, f.level[size_t(k + 1) * f.nx + i - 1] + d2);
        }
    }
    // The props' heights, weighted by nearness (within 36 m).
    f.heightAll.assign(n, 0.f); f.nearAll.assign(n, 1e9f); f.heightKept.assign(n, 0.f); f.nearKept.assign(n, 1e9f);
    for (int k = 0; k < f.nz; ++k) for (int i = 0; i < f.nx; ++i) {
        const float x = f.x0 + float(i) * cell, z = f.z0 + float(k) * cell;
        double wa = 0, ha = 0, wk = 0, hk = 0;
        float na = 1e9f, nk = 1e9f;
        for (const Prop& pr : p.props) {
            if (!ShapesValley(p, pr)) continue;
            const float dx = pr.pos.x - x, dz = pr.pos.z - z;
            if (std::fabs(dx) > 36.f || std::fabs(dz) > 36.f) continue;
            const float d2p = dx * dx + dz * dz;
            const double w = 1.0 / (double(d2p) + 30.0);
            const float d = std::sqrt(d2p);
            const float ground = GroundOf(pr);
            wa += w; ha += w * ground; na = std::min(na, d);
            if (!pr.stray) { wk += w; hk += w * ground; nk = std::min(nk, d); }
        }
        const size_t at = size_t(k) * f.nx + i;
        if (wa > 0) { f.heightAll[at] = float(ha / wa); f.nearAll[at] = na; }
        if (wk > 0) { f.heightKept[at] = float(hk / wk); f.nearKept[at] = nk; }
    }
    return f;
}

struct Valley {
    float x0 = 0.f, z0 = 0.f, cell = 4.f, deep = 0.f;
    int nx = 0, nz = 0;
    std::vector<float> h;                // the ground's height at each corner
    std::vector<float> shade;            // soft shadow near visible trunks and walls
    bool Valid() const { return nx > 1 && nz > 1; }
};

inline float Smooth(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// The ground for a mist from `mistBottom` (thick) up, under a route whose lowest floor is `routeLow`.
inline float Waves(float x, float z) {   // -1 .. 1, soft, some 20 to 50 m long
    return 0.5f * std::sin(x * 0.131f + 1.7f * std::sin(z * 0.047f)) + 0.32f * std::sin(z * 0.173f + 1.3f * std::sin(x * 0.061f) + 2.1f) + 0.18f * std::sin((x + z) * 0.29f + 0.7f);
}
inline Valley MakeValley(const Field& f, float routeLow, float mistBottom, bool hideStrays) {
    Valley v;
    if (!f.Valid()) return v;
    v.x0 = f.x0; v.z0 = f.z0; v.cell = f.cell; v.nx = f.nx; v.nz = f.nz;
    v.deep = mistBottom - 3.f;
    const float cap = routeLow - 2.5f;           // never near the route's height
    const std::vector<float>& height = hideStrays ? f.heightKept : f.heightAll;
    const std::vector<float>& nearest = hideStrays ? f.nearKept : f.nearAll;
    v.h.resize(f.level.size());
    v.shade.resize(f.level.size());
    for (int k = 0; k < f.nz; ++k) for (int i = 0; i < f.nx; ++i) {
        const size_t at = size_t(k) * f.nx + i;
        const float x = f.x0 + float(i) * f.cell, z = f.z0 + float(k) * f.cell;
        const float cover = Smooth(32.f, 12.f, nearest[at]);              // 1 among props, 0 far from them
        const float roll = f.smooth ? 0.8f * Waves(x, z) : 0.9f * (Hash(std::floor(x / 16.f), std::floor(z / 16.f), 7) - 0.5f) + 0.35f * (Hash(x, z, 3) - 0.5f);
        // v98: away from the route a meadow may rise to its trees' feet.
        float g = std::min(height[at] + roll * cover, f.smooth ? cap + 9.f * Smooth(7.f, 20.f, f.level[at]) : cap);
        g = v.deep + (g - v.deep) * cover;
        g = v.deep + (g - v.deep) * Smooth(3.f, 12.f, f.level[at]);       // falls away by the level's pieces
        v.h[at] = std::max(g, v.deep);
        v.shade[at] = 1.f - 0.32f * Smooth(9.f, 1.f, nearest[at]);
    }
    return v;
}

inline float GroundAt(const Valley& v, float x, float z) {
    if (!v.Valid()) return -1e9f;
    const float fx = (x - v.x0) / v.cell, fz = (z - v.z0) / v.cell;
    if (fx < 0.f || fz < 0.f || fx > float(v.nx - 1) || fz > float(v.nz - 1)) return v.deep;
    const int i = std::min(int(fx), v.nx - 2), k = std::min(int(fz), v.nz - 2);
    const float tx = fx - float(i), tz = fz - float(k);
    const auto H = [&](int a, int b) { return v.h[size_t(b) * v.nx + a]; };
    // Match the b-c diagonal emitted by Ground. Bilinear interpolation can miss a steep bank by metres.
    const float a = H(i, k), b = H(i + 1, k), c = H(i, k + 1), d = H(i + 1, k + 1);
    if (tx + tz <= 1.f) return a + tx * (b - a) + tz * (c - a);
    return d + (1.f - tx) * (c - d) + (1.f - tz) * (b - d);
}

// The minimum of a triangular height field clipped to a rectangle is at a vertex, a corner,
// or a point where a grid line (including the diagonal) meets a side.
inline float GroundUnder(const Valley& v, float cx, float cz, float hx, float hz) {
    if (!v.Valid()) return -1e9f;
    const float left = cx - hx, right = cx + hx, back = cz - hz, front = cz + hz;
    float low = GroundAt(v, cx, cz);
    const auto sample = [&](float x, float z) {
        if (x >= left && x <= right && z >= back && z <= front) low = std::min(low, GroundAt(v, x, z));
    };
    for (float x : { left, right }) for (float z : { back, front }) sample(x, z);
    const int i0 = int(std::floor((left - v.x0) / v.cell)), i1 = int(std::ceil((right - v.x0) / v.cell));
    const int k0 = int(std::floor((back - v.z0) / v.cell)), k1 = int(std::ceil((front - v.z0) / v.cell));
    for (int i = i0; i <= i1; ++i) for (int k = k0; k <= k1; ++k) {
        const float x = v.x0 + i * v.cell, z = v.z0 + k * v.cell;
        sample(x, z);
        for (float sx : { left, right }) { sample(sx, z); sample(sx, z + (x - sx)); }
        for (float sz : { back, front }) { sample(x, sz); sample(x + (z - sz), sz); }
    }
    return low;
}

// The ground's triangles, lit from above (snow in the colour of `snow`). Squares wholly in the deep mist are left out.
inline void Ground(const Valley& v, const float snow[3], std::vector<Corner>& out) {
    out.clear();
    if (!v.Valid()) return;
    const auto H = [&](int a, int b) { return v.h[size_t(std::clamp(b, 0, v.nz - 1)) * v.nx + std::clamp(a, 0, v.nx - 1)]; };
    const auto corner = [&](int i, int k) {
        const float sx = (H(i + 1, k) - H(i - 1, k)) / (2.f * v.cell), sz = (H(i, k + 1) - H(i, k - 1)) / (2.f * v.cell);
        const float up = 1.f / std::sqrt(1.f + sx * sx + sz * sz);
        const float light = 0.55f + 0.45f * up + 0.12f * std::clamp(-sx * 0.6f + sz * 0.8f, -1.f, 1.f) * up;
        const float shade = v.shade.empty() ? 1.f : v.shade[size_t(k) * v.nx + i];
        return Corner{ v.x0 + float(i) * v.cell, H(i, k), v.z0 + float(k) * v.cell, Shade(snow, light * shade) };
    };
    for (int k = 0; k + 1 < v.nz; ++k)
        for (int i = 0; i + 1 < v.nx; ++i) {
            if (std::max({ H(i, k), H(i + 1, k), H(i, k + 1), H(i + 1, k + 1) }) <= v.deep + 0.01f) continue;
            const Corner a = corner(i, k), b = corner(i + 1, k), c = corner(i, k + 1), d = corner(i + 1, k + 1);
            out.push_back(a); out.push_back(c); out.push_back(b);
            out.push_back(b); out.push_back(c); out.push_back(d);
        }
}

} // namespace scit::rendering::backdrop::plan
