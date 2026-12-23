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

#include <map>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace scit::rendering::backdrop::plan {

using levelwalk::Rect;
using V3 = level::Vec3;

// v89 Trunk: a cut tree trunk the route stands on (Tree_Top, Tree, Tree_End in a stack), open at its lowest end.
// v98 Flower: Rosso's tall flowers, their stems cut off below. Block: his stone walls that nothing stands under.
enum class Kind { House, Tree, Mushroom, Trunk, Flower, Block, Wall, Pole, Stand, Hill };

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
    // A wall, a pillar or a house: the edges it ends on below, in the world, and the picture its stones have (kSquared ...).
    std::vector<levelwalk::Edge> foot;
    int picture = 0;
    float band = 0.35f;           // how high over its feet a house's foundation comes
    float scale = 0.f;
    bool lowEnd = false, capped = false, crown = false;
    std::vector<V3> stack;
    uint32_t record = 0;          // a wall: its place in the level file (LightFeet)
};

struct Glow { float x, y, z, size; uint32_t colour = 0; int times = 1; };   // colour: 0 the warm yellow of a window
// One of the game's columns of 6 x 6 m, with a box round the pieces in it that are larger than the box the game gives it.
struct Column { int x = 0, z = 0; Rect box{}; };
inline constexpr float kColumn = 6.f, kColumnReach = 12.f;
inline int ColumnOf(float v) { return int(v / kColumn); }   // cut towards 0, as the game does
// box: the game's own, min x y z and max x y z. False: it was large enough.
inline bool Widen(const Column& c, float box[6]) {
    const float lo[3] = { c.box.x0, c.box.y0, c.box.z0 }, hi[3] = { c.box.x1, c.box.y1, c.box.z1 };
    bool changed = false;
    for (int i = 0; i < 3; ++i) {
        if (lo[i] < box[i]) { box[i] = lo[i]; changed = true; }
        if (hi[i] > box[3 + i]) { box[3 + i] = hi[i]; changed = true; }
    }
    return changed;
}
// The game fades the lower half of its houses and the lowest pieces of its walls into black (a black patch of a second picture lies
// over them), so that they end unseen before a black sky. Over a lit valley they were black boxes cut off in the air: their
// draws take a copy of that picture without the black (SoftenFade). Its hills end black in their own picture: theirs turns to snow
// there (SnowyFoot). `overlay`: 0 overlays_01_c, 1 overlays_03_c, 2 hills_01_c, 3 a house's overlays_01_c.
struct Faded { V3 at; int overlay = 0; };
// What the lower parts are made of: buildwalls_01_c, rockwall_01_c, wall_01_c, a candy cane's stripes, a candle's red, a toadstool's
// cream, snow, the snow round a hill.
constexpr int kSquared = 0, kRock = 1, kBrick = 2, kStripes = 3, kRed = 4, kCream = 5, kSnow = 6, kFootSnow = 7;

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
    std::vector<Column> columns;  // rendering/draw_reach.hpp
    std::vector<V3> markers;      // where a model nobody should see stands (a smoke's or an invisible wall's: a face or two that look down)
    std::vector<Faded> faded;
    bool home = false;            // Santa's own house is here (door 25), at `homeAt`
    V3 homeAt{};
    std::vector<Glow> lights;     // the lights and the star on a Christmas tree (own_pieces.hpp): they shine at night
    bool feet = false;            // Grounded scenery on Full: walls, hills and houses go on down (Santa's levels; Rosso's have `earth`)
    bool earth = false;           // the same for Rosso's: the columns under his ground in its own stones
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
// kIsland or more over its lowest floor. There a small prop that would need more than kIsland of support stands on a
// floating rock island instead of a column, and the valley no longer falls away under pieces far overhead.
constexpr float kTallClimb = 15.f, kIsland = 12.f;
constexpr float kTreeStem = 75.f;        // a tree on its trunk and a house on its walls go down this much (28 m before: over deep valleys whole woods hung in the air)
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
// Santa's levels only, with Grounded scenery on Full: what else stood on nothing. The game's hills are cut off below.
inline bool MoreOf(const std::string& name, Kind& k, int& picture) {
    if (StartsWith(name, "Candy_Cane_Tall")) { k = Kind::Pole; picture = kStripes; return true; }
    if (StartsWith(name, "Candle_Tall")) { k = Kind::Pole; picture = kRed; return true; }
    if (StartsWith(name, "Toadstool") && name != "Toadstools") { k = Kind::Pole; picture = kCream; return true; }
    if (StartsWith(name, "Castle_Wall") || StartsWith(name, "Castle_Tower") || StartsWith(name, "Castle_Keep") || StartsWith(name, "Tower_")) { k = Kind::Wall; picture = kBrick; return true; }
    for (const char* toy : { "Gift_Deco", "Toy_Block", "Toy_Drum", "Nutcracker", "Jack_Case" }) if (StartsWith(name, toy)) { k = Kind::Stand; picture = kSquared; return true; }
    if (StartsWith(name, "Hill_")) { k = Kind::Hill; picture = kSnow; return true; }
    if (name == "Crystals" || name == "Crystals_Small") { k = Kind::Hill; picture = kFootSnow; return true; }   // (kFootSnow: a slim drift, see Bases)
    if (StartsWith(name, "Mushroom_Ice_Deco")) { k = Kind::Tree; return true; }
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

// The columns whose pieces stick out of the game's box. Turning pieces can point anywhere; the other look of a level has models
// of a slightly other size.
inline void Columns(const level::Level& lv, const levelwalk::Elements& el, std::vector<Column>& out) {
    constexpr float kSpare = 2.f;
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const levelwalk::ElementInfo& e = el.Get(r.element);
        if (!e.hasVisual || e.Moves()) continue;   // what moves is in a list of its own, which is always drawn
        Rect b = VisualAt(e, r);
        if (e.randomRotation || e.cls == "SelfRotating") {
            const float x = std::fabs(e.visual.ox) + e.visual.hx, z = std::fabs(e.visual.oz) + e.visual.hz;
            const float y = std::max(std::fabs(e.visual.y0), std::fabs(e.visual.y1));
            const float turn = std::sqrt(x * x + z * z), all = std::sqrt(x * x + y * y + z * z);
            const float flat = e.randomRotation ? turn : all;
            b = { r.a.x - flat, r.a.x + flat, r.a.z - flat, r.a.z + flat, e.randomRotation ? b.y0 : r.a.y - all, e.randomRotation ? b.y1 : r.a.y + all };
        }
        b = { b.x0 - kSpare, b.x1 + kSpare, b.z0 - kSpare, b.z1 + kSpare, b.y0 - kSpare, b.y1 + kSpare };
        const int cx = ColumnOf(r.a.x), cz = ColumnOf(r.a.z);
        const float mx = float(cx) * kColumn, mz = float(cz) * kColumn;
        if (b.x0 >= mx - kColumnReach && b.x1 <= mx + kColumnReach && b.z0 >= mz - kColumnReach && b.z1 <= mz + kColumnReach &&
            b.y0 >= r.a.y - kColumnReach && b.y1 <= r.a.y + kColumnReach) continue;
        const auto had = std::find_if(out.begin(), out.end(), [&](const Column& c) { return c.x == cx && c.z == cz; });
        if (had == out.end()) { out.push_back({ cx, cz, b }); continue; }
        Rect& h = had->box;
        h = { std::min(h.x0, b.x0), std::max(h.x1, b.x1), std::min(h.z0, b.z0), std::max(h.z1, b.z1), std::min(h.y0, b.y0), std::max(h.y1, b.y1) };
    }
}
inline bool Marker(const std::string& resource) { return resource.find("dummy") != std::string::npos || resource.find("blockade") != std::string::npos; }
// Takes the black patch (its corners in parts of the picture) out of a DXT5 picture, all its sizes: `left` of it stays.
inline void SoftenFade(std::string& dds, float u0, float v0, float u1, float v1, float left) {
    const auto u32 = [&](size_t at) { uint32_t v = 0; if (at + 4 <= dds.size()) std::memcpy(&v, dds.data() + at, 4); return v; };
    if (dds.size() < 128 || std::memcmp(dds.data() + 84, "DXT5", 4) != 0) return;
    const uint32_t h = u32(12), w = u32(16), sizes = std::max(1u, u32(28));
    size_t at = 128;
    for (uint32_t i = 0; i < sizes; ++i) {
        const uint32_t pw = std::max(1u, w >> i), ph = std::max(1u, h >> i), bw = (pw + 3) / 4, bh = (ph + 3) / 4;
        for (uint32_t y = 0; y < bh; ++y) for (uint32_t x = 0; x < bw; ++x, at += 16) {
            if (at + 16 > dds.size()) return;
            const float u = (float(x) * 4.f + 2.f) / float(pw), v = (float(y) * 4.f + 2.f) / float(ph);
            if (u < u0 || u > u1 || v < v0 || v > v1) continue;
            auto* b = reinterpret_cast<uint8_t*>(&dds[at]);
            int level[8] = { b[0], b[1] };
            if (b[0] > b[1]) for (int k = 1; k < 7; ++k) level[k + 1] = ((7 - k) * b[0] + k * b[1]) / 7;
            else { for (int k = 1; k < 5; ++k) level[k + 1] = ((5 - k) * b[0] + k * b[1]) / 5; level[6] = 0; level[7] = 255; }
            uint64_t bits = 0;
            std::memcpy(&bits, b + 2, 6);
            int alpha[16], most = 0, least = 255;
            for (int k = 0; k < 16; ++k) {
                alpha[k] = int(float(level[bits >> (3 * k) & 7]) * left + 0.5f);
                most = std::max(most, alpha[k]); least = std::min(least, alpha[k]);
            }
            b[0] = uint8_t(most); b[1] = uint8_t(least);
            uint64_t again = 0;
            if (most > least) for (int k = 0; k < 16; ++k) {
                const int step = ((most - alpha[k]) * 7 + (most - least) / 2) / (most - least);   // 0 the most .. 7 the least
                again |= uint64_t(step == 0 ? 0 : step == 7 ? 1 : step + 1) << (3 * k);
            }
            std::memcpy(b + 2, &again, 6);
        }
    }
}
// How much of a hill is snow at `v` of its picture (0 its top, 1 its foot, where the game's is black from 0.66 on).
inline float FootSnow(float v) { const float t = std::clamp((v - 0.66f) / 0.24f, 0.f, 1.f); return t * t * (3.f - 2.f * t); }
inline void SnowyFoot(std::string& dds, const float snow[3]) {
    const auto u32 = [&](size_t at) { uint32_t v = 0; if (at + 4 <= dds.size()) std::memcpy(&v, dds.data() + at, 4); return v; };
    if (dds.size() < 128 || std::memcmp(dds.data() + 84, "DXT1", 4) != 0) return;
    const uint32_t h = u32(12), w = u32(16), sizes = std::max(1u, u32(28));
    size_t at = 128;
    for (uint32_t i = 0; i < sizes; ++i) {
        const uint32_t ph = std::max(1u, h >> i), bw = (std::max(1u, w >> i) + 3) / 4, bh = (ph + 3) / 4;
        for (uint32_t y = 0; y < bh; ++y) for (uint32_t x = 0; x < bw; ++x, at += 8) {
            if (at + 8 > dds.size()) return;
            const float t = FootSnow((float(y) * 4.f + 2.f) / float(ph));
            if (t <= 0.f) continue;
            uint16_t end[2];
            std::memcpy(end, &dds[at], 4);
            const bool four = end[0] > end[1];   // four colours, or three and nothing: that has to stay so
            for (uint16_t& e : end) {
                const float was[3] = { float(e >> 11) / 31.f, float(e >> 5 & 63) / 63.f, float(e & 31) / 31.f }, most[3] = { 31.f, 63.f, 31.f };
                int now[3];
                for (int k = 0; k < 3; ++k) now[k] = int((was[k] * (1.f - t) + snow[k] * t) * most[k] + 0.5f);
                e = uint16_t(now[0] << 11 | now[1] << 5 | now[2]);
            }
            uint32_t bits = u32(at + 4);
            if (four && end[0] < end[1]) { std::swap(end[0], end[1]); bits ^= 0x55555555u; }
            if (four && end[0] == end[1]) bits = 0;
            std::memcpy(&dds[at], end, 4);
            std::memcpy(&dds[at + 4], &bits, 4);
        }
    }
}
// The two pictures with such a patch, and how much of it stays: a little shade, a wall goes on in the light.
struct Fade { const char* picture; float u0, v0, u1, v1, left; };
// (The houses keep most of theirs, see HouseFade: the dark belongs to the game's look, and it lets their lit windows and the way stand out.)
constexpr Fade kFades[2] = { { "overlays_01_c", 0.887f, 0.f, 1.f, 0.172f, 0.08f }, { "overlays_03_c", 0.f, 0.25f, 0.115f, 0.385f, 0.08f } };
constexpr int kHillFade = 2, kHouseFade = 3;
// How light a house is at its feet, and what stands under it; and how light a wall is where it has gone far down.
// (The stones under a house are a little darker than its own black planks need: they are lighter in themselves.)
constexpr float kUnderHouse = 0.835f;
constexpr float HouseFoot(bool day) { return day ? 0.30f : 0.15f; }
constexpr float WallDeep(bool day) { return day ? 0.45f : 0.22f; }
constexpr Fade HouseFade(bool day) { Fade f = kFades[0]; f.left = 1.f - HouseFoot(day); return f; }
constexpr const char* kHillPicture = "hills_01_c";

// Where our own pieces (random/own_pieces.hpp) shine at night: candle flames, the windows of a castle tower, the lights of a garland.
inline void OwnLights(const std::string& n, const level::Record& r, std::vector<Glow>& out) {
    const auto put = [&](float x, float y, float z, float size) {
        for (int t = 0; t < (r.rotation & 3); ++t) { const float k = x; x = z; z = -k; }
        out.push_back({ r.a.x + x, r.a.y + y, r.a.z + z, size });
    };
    if (n == "Fir_Light") put(0, 0, 0, 1.7f);
    else if (n == "Fir_Star") put(0, 0, 0, 7.f);
    else if (n == "Candle") put(0, 3.3f, 0, 1.7f);
    else if (n == "Candle_Tall") put(0, 6.7f, 0, 3.f);
    else if (n == "Garland_Bow") for (float x : { -3.6f, -1.8f, 0.f, 1.8f, 3.6f }) put(x, -1.5f * (1.f - x * x / 20.25f), 0, 0.8f);
    else if (n == "Santa_House") {   // its windows, the door, the star over the gable and the garland below the roof's edge
        for (float x : { -1.f, 1.f }) {
            put(3.05f * x, 2.3f, -4.4f, 1.9f);
            for (float z : { -1.75f, 1.75f }) put(5.8f * x, 2.3f, z, 1.6f);
            put(2.4f * x, 2.3f, 4.4f, 1.9f);
            for (int i = 1; i < 6; ++i) put(6.4f * x * float(i) / 6, 10.1f - 7.5f * float(i) / 6, -5.2f, 0.8f);
        }
        put(0, 6.2f, -4.4f, 1.6f);
        put(0, 12.2f, -5.f, 4.5f);
    }
    else if (n == "Tower_Clock") for (int k = 0; k < 4; ++k) {
        const float a = 1.5708f * float(k), c = std::cos(a), s = std::sin(a);
        put(3.4f * s, 3.1f, 3.4f * c, 3.6f);
        for (float y : { -4.8f, -11.8f }) put(3.1f * s, y, 3.1f * c, 1.5f);
    }
    else if (n == "Tower_Mill") for (int k = 0; k < 3; ++k) {
        const float a = 1.5708f * float(k + 1), b = a + 0.7854f;
        put(3.2f * std::sin(a), 5.8f, 3.2f * std::cos(a), 1.4f);
        put(3.6f * std::sin(b), 2.4f, 3.6f * std::cos(b), 1.4f);
    }
    else if (n == "Tower_Light") {
        put(0, 19.6f, 0, 11.f);
        for (int k = 0; k < 4; ++k) { const float a = 3.1416f + 1.5708f * float(k), y = 4.7f + 3.f * float(k), r = 2.6f - 0.055f * y + 0.2f; put(r * std::sin(a), y, r * std::cos(a), 1.3f); }
    }
    else if (n == "Beacon") { put(0, 3.6f, 0, 9.f); put(0, 4.8f, 0, 4.f); }
    else if (n == "Star_Float") put(0, -0.3f, 0, 3.4f);
    else if (n == "Sky_Lantern") put(0, -1.8f, 0, 4.2f);
    else if (n.rfind("Wagon_", 0) == 0) for (float x : { -1.55f, 1.55f }) for (float z : { -3.2f, 0.f, 3.2f }) put(x, -1.35f, z, 1.5f);
    else if (n == "Engine") { put(0, -0.55f, 5.1f, 3.2f); put(0, -0.9f, -1.3f, 1.6f); }
    else if (n == "Carousel_Pole") for (int k = 0; k < 8; ++k) put(2.95f * std::cos(0.7854f * float(k)), 5.f, 2.95f * std::sin(0.7854f * float(k)), 1.1f);
    else if (n == "Carousel") for (int k = 0; k < 8; ++k) put(5.9f * std::cos(0.7854f * float(k)), -0.42f, 5.9f * std::sin(0.7854f * float(k)), 1.f);   // (round it: they turn with it unseen)
    else if (n == "Ferris_Wheel" || n == "Ferris_Wheel_X") for (int k = 0; k < 24; ++k) {
        const float a = 0.2618f * float(k), c = 13.1f * std::cos(a), s = 13.1f * std::sin(a);
        if (n == "Ferris_Wheel") put(c, s, 0, 1.6f); else put(0, s, c, 1.6f);
    }
    else if (n == "Tower_Works") for (float x : { -7.2f, -3.6f, 0.f, 3.6f, 7.2f }) for (float z : { -5.7f, 5.7f }) { put(x, 3.1f, z, 2.2f); put(x, -2.5f, z, 2.f); }
    else if (n == "Castle_Wall") for (float x : { -2.7f, 0.f, 2.7f }) for (float z : { -1.1f, 1.1f }) put(x, -5.2f, z, 1.5f);
    else if (n == "Castle_Tower" || n == "Castle_Keep") for (int k = 0; k < 4; ++k) {
        const float a = 1.5708f * float(k), b = a + 0.7854f;
        put(3.5f * std::sin(a), -5.6f, 3.5f * std::cos(a), 1.7f);
        put(3.5f * std::sin(b), -13.6f, 3.5f * std::cos(b), 1.7f);
        if (n == "Castle_Tower") put(2.6f * std::sin(b), 2.8f, 2.6f * std::cos(b), 1.4f);
    }
}

// The outline of a house's lower walls as one ring a hand's breadth outside them: what its foundation follows.
inline std::vector<levelwalk::Edge> Plinth(const std::vector<levelwalk::Edge>& foot, float wider = 0.12f) {
    std::vector<std::pair<float, float>> at, ring;
    for (const levelwalk::Edge& f : foot) { at.emplace_back(f.ax, f.az); at.emplace_back(f.bx, f.bz); }
    std::sort(at.begin(), at.end());
    const auto side = [](const std::pair<float, float>& a, const std::pair<float, float>& b, const std::pair<float, float>& c) {
        return (b.first - a.first) * (c.second - a.second) - (b.second - a.second) * (c.first - a.first);
    };
    for (int way = 0; way < 2; ++way) {   // the hull, its lower and its upper half
        const size_t from = ring.size();
        for (const auto& q : at) {
            while (ring.size() >= from + 2 && side(ring[ring.size() - 2], ring.back(), q) <= 0.01f) ring.pop_back();
            ring.push_back(q);
        }
        ring.pop_back();
        std::reverse(at.begin(), at.end());
    }
    std::vector<levelwalk::Edge> out;
    if (ring.size() < 3) return out;
    float cx = 0.f, cz = 0.f;
    for (const auto& q : ring) { cx += q.first / float(ring.size()); cz += q.second / float(ring.size()); }
    for (auto& q : ring) {
        const float dx = q.first - cx, dz = q.second - cz;
        q = { q.first + (dx > 0.1f ? wider : dx < -0.1f ? -wider : 0.f), q.second + (dz > 0.1f ? wider : dz < -0.1f ? -wider : 0.f) };
    }
    for (size_t i = ring.size(); i-- > 0;) {   // the other way round: the outside on the left
        const auto &a = ring[(i + 1) % ring.size()], &b = ring[i];
        out.push_back({ a.first, a.second, b.first, b.second });
    }
    return out;
}

// The snow round a hill's foot, as rings: how high, how wide (it comes out of the hill just under its rock, wider and wider down).
inline float HillRadius(const Rect& b) { return 0.49f * std::max(b.x1 - b.x0, b.z1 - b.z0); }
// slim: crystals, a drift they grow out of, not a mountain's foot.
inline std::vector<std::pair<float, float>> HillRings(const Rect& b, float bottom, bool slim = false) {
    const float r = (slim ? 0.6f : 1.f) * HillRadius(b), feet = b.y0, high = b.y1 - b.y0;
    std::vector<std::pair<float, float>> ring;
    for (const auto& [up, wide] : { std::pair{ 0.57f, 0.45f }, { 0.49f, 0.82f }, { 0.37f, 1.01f }, { 0.20f, 1.16f }, { 0.05f, 1.28f } }) {
        if (feet + up * high < bottom && ring.size() > 2) break;
        ring.emplace_back(feet + up * high, wide * r);
    }
    for (int k = 1; k < 24 && ring.back().first > bottom; ++k) ring.emplace_back(ring.back().first - 3.5f, ring.back().second + (slim ? 0.4f + 0.08f * float(k) : 1.1f + 0.35f * float(k)));
    return ring;
}
// Where he runs and where he could jump, as lines at the height of his body: across every floor, and from each floor to those he can reach
// from it. What goes on down must leave them free: a hall between pillars stays open.
struct Way { V3 a, b; };
inline std::vector<Way> Ways(const std::vector<Rect>& floors) {
    constexpr float kJump = 5.5f, kStep = 3.5f, kBody = 0.9f, kCell = 12.f;
    std::vector<Way> out;
    std::unordered_map<int64_t, std::vector<uint32_t>> cells;
    const auto key = [](int x, int z) { return int64_t(x) << 32 ^ uint32_t(z); };
    const auto cell = [](float v) { return int(std::floor(v / kCell)); };
    for (uint32_t i = 0; i < floors.size(); ++i) {
        const Rect& f = floors[i];
        const float cx = 0.5f * (f.x0 + f.x1), cz = 0.5f * (f.z0 + f.z1), y = f.y1 + kBody;
        out.push_back({ { 0.8f * f.x0 + 0.2f * cx, y, cz }, { 0.8f * f.x1 + 0.2f * cx, y, cz } });
        out.push_back({ { cx, y, 0.8f * f.z0 + 0.2f * cz }, { cx, y, 0.8f * f.z1 + 0.2f * cz } });
        for (int x = cell(f.x0 - kJump); x <= cell(f.x1 + kJump); ++x) for (int z = cell(f.z0 - kJump); z <= cell(f.z1 + kJump); ++z) cells[key(x, z)].push_back(i);
    }
    for (uint32_t i = 0; i < floors.size(); ++i) {
        const Rect& f = floors[i];
        std::vector<uint32_t> close;
        for (int x = cell(f.x0); x <= cell(f.x1); ++x) for (int z = cell(f.z0); z <= cell(f.z1); ++z) {
            const auto c = cells.find(key(x, z));
            if (c != cells.end()) close.insert(close.end(), c->second.begin(), c->second.end());
        }
        std::sort(close.begin(), close.end());
        close.erase(std::unique(close.begin(), close.end()), close.end());
        for (const uint32_t j : close) {
            const Rect& g = floors[j];
            if (j <= i || std::fabs(f.y1 - g.y1) > kStep) continue;
            const float gx = std::max(f.x0, g.x0) - std::min(f.x1, g.x1), gz = std::max(f.z0, g.z0) - std::min(f.z1, g.z1);
            if (std::max(gx, 0.f) * std::max(gx, 0.f) + std::max(gz, 0.f) * std::max(gz, 0.f) > kJump * kJump) continue;
            // From a step inside the one to a step inside the other, straight over the gap where they face each other.
            const auto across = [](float a0, float a1, float b0, float b1, float& a, float& b) {
                const float lo = std::max(a0, b0), hi = std::min(a1, b1);
                if (lo <= hi) { a = b = 0.5f * (lo + hi); return; }
                const float ia = std::min(0.6f, 0.5f * (a1 - a0)), ib = std::min(0.6f, 0.5f * (b1 - b0));
                if (a1 < b0) { a = a1 - ia; b = b0 + ib; } else { a = a0 + ia; b = b1 - ib; }
            };
            Way w{};
            across(f.x0, f.x1, g.x0, g.x1, w.a.x, w.b.x);
            across(f.z0, f.z1, g.z0, g.z1, w.a.z, w.b.z);
            w.a.y = w.b.y = std::max(f.y1, g.y1) + kBody;
            // (side by side without a gap: over the seam)
            if (gx <= 0.f && gx > -0.2f) { const float m = 0.5f * (std::max(f.x0, g.x0) + std::min(f.x1, g.x1)); w.a.x = m - 0.6f; w.b.x = m + 0.6f; }
            if (gz <= 0.f && gz > -0.2f) { const float m = 0.5f * (std::max(f.z0, g.z0) + std::min(f.z1, g.z1)); w.a.z = m - 0.6f; w.b.z = m + 0.6f; }
            out.push_back(w);
        }
    }
    return out;
}
// Whether an edge that goes on down from `top` cuts one of them.
inline bool Cuts(const std::vector<Way>& ways, const levelwalk::Edge& f, float top) {
    const auto side = [](float ax, float az, float bx, float bz, float px, float pz) { return (bx - ax) * (pz - az) - (bz - az) * (px - ax); };
    for (const Way& w : ways) {
        if (w.a.y > top - 0.3f) continue;
        if (std::max(w.a.x, w.b.x) < std::min(f.ax, f.bx) - 0.01f || std::min(w.a.x, w.b.x) > std::max(f.ax, f.bx) + 0.01f ||
            std::max(w.a.z, w.b.z) < std::min(f.az, f.bz) - 0.01f || std::min(w.a.z, w.b.z) > std::max(f.az, f.bz) + 0.01f) continue;
        if (side(f.ax, f.az, f.bx, f.bz, w.a.x, w.a.z) * side(f.ax, f.az, f.bx, f.bz, w.b.x, w.b.z) < 0.f &&
            side(w.a.x, w.a.z, w.b.x, w.b.z, f.ax, f.az) * side(w.a.x, w.a.z, w.b.x, w.b.z, f.bx, f.bz) <= 0.f) return true;
    }
    return false;
}
// A wall over a way through does not go on down, nor do those beside it in the same straight row: an opening stays open from pillar to pillar.
inline void OpenRuns(std::vector<Prop>& props, std::vector<char>& hangs) {
    hangs.resize(props.size(), 0);
    std::vector<size_t> next;
    for (size_t i = 0; i < props.size(); ++i) if (hangs[i]) next.push_back(i);
    if (next.empty()) return;
    const auto row = [](const levelwalk::Edge& a, const levelwalk::Edge& b) {
        const float dx = a.bx - a.ax, dz = a.bz - a.az, ex = b.bx - b.ax, ez = b.bz - b.az;
        if (std::fabs(dx * ez - dz * ex) > 0.1f * std::hypot(dx, dz) * std::hypot(ex, ez)) return false;
        return std::hypot(a.ax - b.ax, a.az - b.az) < 0.25f || std::hypot(a.ax - b.bx, a.az - b.bz) < 0.25f || std::hypot(a.bx - b.ax, a.bz - b.az) < 0.25f || std::hypot(a.bx - b.bx, a.bz - b.bz) < 0.25f;
    };
    while (!next.empty()) {
        const size_t i = next.back();
        next.pop_back();
        for (size_t k = 0; k < props.size(); ++k) {
            if (hangs[k] || props[k].kind != Kind::Wall || std::fabs(props[k].box.y0 - props[i].box.y0) > 0.1f || std::hypot(props[k].pos.x - props[i].pos.x, props[k].pos.z - props[i].pos.z) > 12.f) continue;
            bool same = false;
            for (const levelwalk::Edge& a : props[i].foot) for (const levelwalk::Edge& b : props[k].foot) same = same || row(a, b);
            if (same) { hangs[k] = 1; next.push_back(k); }
        }
    }
    // What is left of such a hall (a piece or two between open ones, one end of it) would stand there like a screen: it opens as well,
    // when it is less than half as long as what is open of the walls it belongs to.
    const auto meet = [](const levelwalk::Edge& a, const levelwalk::Edge& b) {   // they touch or cross
        const auto off = [](float x, float z, const levelwalk::Edge& e) {
            const float dx = e.bx - e.ax, dz = e.bz - e.az, l = dx * dx + dz * dz, t = l > 1e-6f ? std::clamp(((x - e.ax) * dx + (z - e.az) * dz) / l, 0.f, 1.f) : 0.f;
            return std::hypot(x - e.ax - t * dx, z - e.az - t * dz);
        };
        if (std::min({ off(a.ax, a.az, b), off(a.bx, a.bz, b), off(b.ax, b.az, a), off(b.bx, b.bz, a) }) < 0.25f) return true;
        const auto side = [](const levelwalk::Edge& e, float x, float z) { return (e.bx - e.ax) * (z - e.az) - (e.bz - e.az) * (x - e.ax); };
        return side(a, b.ax, b.az) * side(a, b.bx, b.bz) < 0.f && side(b, a.ax, a.az) * side(b, a.bx, a.bz) < 0.f;
    };
    const auto joined = [&](size_t a, size_t b) {
        if (props[b].kind != Kind::Wall || std::fabs(props[a].box.y0 - props[b].box.y0) > 0.1f || std::hypot(props[a].pos.x - props[b].pos.x, props[a].pos.z - props[b].pos.z) > 14.f) return false;
        for (const levelwalk::Edge& x : props[a].foot) for (const levelwalk::Edge& y : props[b].foot) if (meet(x, y)) return true;
        return false;
    };
    // All that hang together with `from`, of those that are open or of those that are not; and how long they are.
    const auto gather = [&](std::vector<size_t> from, char open, std::vector<char>& seen) {
        float length = 0.f;
        for (size_t q = 0; q < from.size(); ++q) {
            for (const levelwalk::Edge& a : props[from[q]].foot) length += std::hypot(a.bx - a.ax, a.bz - a.az);
            for (size_t k = 0; k < props.size(); ++k) if (!seen[k] && hangs[k] == open && joined(from[q], k)) { seen[k] = 1; from.push_back(k); }
        }
        return std::pair{ std::move(from), length };
    };
    const std::vector<char> first(hangs);
    std::vector<char> seen(props.size(), 0), opens(props.size(), 0);
    for (size_t i = 0; i < props.size(); ++i) {
        if (first[i] || seen[i] || props[i].kind != Kind::Wall) continue;
        seen[i] = 1;
        const auto [strip, length] = gather({ i }, 0, seen);
        std::vector<char> met(props.size(), 0);
        std::vector<size_t> beside;
        for (const size_t s : strip) for (size_t k = 0; k < props.size(); ++k) if (first[k] && !met[k] && joined(s, k)) { met[k] = 1; beside.push_back(k); }
        if (!beside.empty() && gather(beside, 1, met).second > 2.f * length) for (const size_t s : strip) opens[s] = 1;
    }
    for (size_t i = 0; i < props.size(); ++i) if (opens[i]) hangs[i] = 1;
    size_t to = 0;
    for (size_t i = 0; i < props.size(); ++i) if (!hangs[i]) { if (to != i) props[to] = std::move(props[i]); ++to; }
    props.resize(to);
}
// A bridge or a gateway: a straight row of walls between two that go at least 3 m deeper. It was made to be seen through and stays open.
struct Sill { levelwalk::Edge at; float y = 0.f; };
inline void OpenArches(std::vector<Prop>& props, const std::vector<Sill>& sills, const std::vector<Rect>& uprights) {
    std::map<int, std::vector<const Sill*>> level;
    for (const Sill& s : sills) level[int(std::lround(s.y * 4.f))].push_back(&s);
    const auto arch = [&](const levelwalk::Edge& f, float y) {
        const auto row = level.find(int(std::lround(y * 4.f)));
        const float l = std::hypot(f.bx - f.ax, f.bz - f.az);
        if (row == level.end() || l < 0.5f) return false;
        const float dx = (f.bx - f.ax) / l, dz = (f.bz - f.az) / l;
        float from = 0.f, to = l;   // along the edge
        for (bool grew = true; grew;) {
            grew = false;
            for (const Sill* s : row->second) {
                const levelwalk::Edge& e = s->at;
                const float a = (e.ax - f.ax) * dx + (e.az - f.az) * dz, b = (e.bx - f.ax) * dx + (e.bz - f.az) * dz;
                if (std::fabs((e.ax - f.ax) * dz - (e.az - f.az) * dx) > 0.15f || std::fabs((e.bx - f.ax) * dz - (e.bz - f.az) * dx) > 0.15f) continue;
                const float lo = std::min(a, b), hi = std::max(a, b);
                if (lo > to + 0.3f || hi < from - 0.3f || (lo >= from - 0.01f && hi <= to + 0.01f)) continue;
                from = std::min(from, lo); to = std::max(to, hi);
                grew = true;
            }
        }
        // (Its pillars may stand a little inwards from its ends, not both be the same one.)
        const auto stands = [&](float t) {
            const float x = f.ax + dx * t, z = f.az + dz * t;
            for (const Rect& u : uprights) if (u.y0 < y - 3.f && u.y1 > y - 3.f && x > u.x0 - 0.9f && x < u.x1 + 0.9f && z > u.z0 - 0.9f && z < u.z1 + 0.9f) return true;
            return false;
        };
        const float in = std::min(2.f, 0.3f * (to - from));
        return (stands(from) || stands(from + in)) && (stands(to) || stands(to - in));
    };
    std::erase_if(props, [&](Prop& pr) {
        if (pr.kind != Kind::Wall) return false;
        std::erase_if(pr.foot, [&](const levelwalk::Edge& f) { return arch(f, pr.box.y0); });
        return pr.foot.empty();
    });
}
// Whether a hill's snow buries one of them.
inline bool Buries(const std::vector<Way>& ways, const Rect& hill) {
    const float cx = 0.5f * (hill.x0 + hill.x1), cz = 0.5f * (hill.z0 + hill.z1), r = HillRadius(hill);
    if (r < 1.f) return false;
    const float sx = 0.49f * (hill.x1 - hill.x0) / r, sz = 0.49f * (hill.z1 - hill.z0) / r;
    const auto ring = HillRings(hill, hill.y0 - 60.f);
    for (const Way& w : ways) {
        if (w.a.y > ring.front().first) continue;
        float wide = ring.back().second;
        for (size_t k = 1; k < ring.size(); ++k) if (w.a.y >= ring[k].first) {
            const float t = (ring[k - 1].first - w.a.y) / (ring[k - 1].first - ring[k].first);
            wide = ring[k - 1].second + t * (ring[k].second - ring[k - 1].second);
            break;
        }
        const float ax = (w.a.x - cx) / sx, az = (w.a.z - cz) / sz, dx = (w.b.x - w.a.x) / sx, dz = (w.b.z - w.a.z) / sz, l = dx * dx + dz * dz;
        const float t = l > 1e-6f ? std::clamp(-(ax * dx + az * dz) / l, 0.f, 1.f) : 0.f;
        if (std::hypot(ax + t * dx, az + t * dz) < wide) return true;
    }
    return false;
}

// `full`: Grounded scenery on Full. Without it the plan is what it was before there were such feet.
inline Plan Make(const level::Level& lv, const levelwalk::Elements& el, bool full = true) {
    Plan p;
    Columns(lv, el, p.columns);
    for (const level::Record& r : lv.records) if (r.kind == 1 && Marker(el.Get(r.element).resource)) p.markers.push_back(r.a);
    // Everything that can hold something up, as boxes in the world.
    std::vector<Rect> solid;
    std::vector<int> owner;
    std::vector<Rect> one;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const level::Record& r = lv.records[i];
        if (r.kind != 1) continue;
        const levelwalk::ElementInfo& e = el.Get(r.element);
        OwnLights(e.name, r, p.lights);
        if (e.name == "Santa_House") { p.home = true; p.homeAt = r.a; }
        if (e.name == "Fir_Light" || e.name == "Fir_Star") continue;
        if (StartsWith(e.name, "Fir_Bauble") || StartsWith(e.name, "Fir_Tier")) continue;   // a Christmas tree of several firs, and what hangs on it: nothing holds them up from below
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
    p.feet = full && !p.rosso;
    p.earth = full && p.rosso;
    addPoint(levelwalk::Spawn(lv));
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const levelwalk::Kind k = el.Of(r.element);
        if (k == levelwalk::kSave || k == levelwalk::kExit || k == levelwalk::kPresentA || k == levelwalk::kPresentB || k == levelwalk::kPresentC || k == levelwalk::kLife)
            addPoint(r.a);
    }
    // The props, and whether anything holds them up: a top in the lower part of the prop, under its middle.
    // `skip`: records that are part of the prop itself (a trunk's stack).
    // Only what one can stand on, or a hill: a fir, a house, a candle beside it carried houses and trees that hung over the valley (a
    // chimney does stand on its house). Rosso's levels keep what they had.
    std::vector<char> carries(solid.size(), 1), house(solid.size(), 0);
    for (size_t s = 0; s < solid.size(); ++s) {
        const levelwalk::ElementInfo& e = el.Get(lv.records[size_t(owner[s])].element);
        Kind k;
        house[s] = KindOf(e.name, k) && k == Kind::House;
        if (!p.feet) continue;
        for (const char* turns : { "Rotating", "Propeller", "Cogwheel", "Swing", "Airship", "Hammer", "Sails", "Carousel", "Bell", "Ferris", "Vane" }) if (e.Moves() || e.name.find(turns) != std::string::npos) carries[s] = 0;
        if (e.kind != levelwalk::kDeco) continue;
        carries[s] = !KindOf(e.name, k);
        for (const char* no : { "Candle", "Candy", "Garland", "Fir_", "Smoke", "Torch", "DECO_Lantern", "Sign" }) if (StartsWith(e.name, no)) carries[s] = 0;
    }
    std::vector<int> skip;
    const auto heldUp = [&](const Rect& box, int self, bool chimney = false) {
        const float h = box.y1 - box.y0;
        const float cx = 0.5f * (box.x0 + box.x1), cz = 0.5f * (box.z0 + box.z1);
        const float ix = 0.3f * (box.x1 - box.x0) * 0.5f, iz = 0.3f * (box.z1 - box.z0) * 0.5f;
        for (size_t s = 0; s < solid.size(); ++s) {
            if (owner[s] == self || !(carries[s] || (chimney && house[s])) || std::find(skip.begin(), skip.end(), owner[s]) != skip.end()) continue;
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
        pr.floating = pr.kind == Kind::Block ? clearBelow(pr.box) : !heldUp(pr.box, self, el.Get(pr.element).name == "Kamin");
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
    const auto footOf = [&](const levelwalk::ElementInfo& e, const level::Record& r, Prop& pr) {
        pr.foot = e.foot;
        for (levelwalk::Edge& f : pr.foot) {
            for (int t = 0; t < (r.rotation & 3); ++t) { std::swap(f.ax, f.az); f.az = -f.az; std::swap(f.bx, f.bz); f.bz = -f.bz; }
            f.ax += r.a.x; f.bx += r.a.x; f.az += r.a.z; f.bz += r.a.z;
        }
        return !pr.foot.empty();
    };
    // What moves, as the boxes it passes through: no wall goes down through a way.
    std::vector<Rect> passing;
    if (p.feet) {
        for (const level::Record& r : lv.records) {
            const levelwalk::ElementInfo& e = el.Get(r.element);
            if (r.kind != 1 || !e.Moves() || !e.hasVisual) continue;
            const Rect b = VisualAt(e, r);
            for (int k = 0; k <= 8; ++k) {
                const float t = float(k) / 8.f, x = (r.b.x - r.a.x) * t, y = (r.b.y - r.a.y) * t, z = (r.b.z - r.a.z) * t;
                passing.push_back({ b.x0 + x, b.x1 + x, b.z0 + z, b.z1 + z, b.y0 + y, b.y1 + y });
            }
        }
        for (const level::Path& w : lv.paths) for (const V3& q : w.points) passing.push_back({ q.x - 1.5f, q.x + 1.5f, q.z - 1.5f, q.z + 1.5f, q.y - 1.f, q.y + 1.f });
    }
    std::vector<char> hangs;   // for each prop: a wall over a way through (see OpenRuns)
    std::vector<Way> ways;
    std::vector<Rect> floors;
    if (p.feet) {
        for (size_t s = 0; s < solid.size(); ++s) {
            const levelwalk::ElementInfo& e = el.Get(lv.records[size_t(owner[s])].element);
            if (e.kind != levelwalk::kDeco && e.Phys()) floors.push_back(solid[s]);
        }
        ways = Ways(floors);
    }
    // A wall with a floor on both sides stands in it (a tower on a roof): its feet are out of sight, and under the roof is a hall.
    const auto standsIn = [&](const levelwalk::Edge& f, float feet, float top) {
        const float mx = 0.5f * (f.ax + f.bx), mz = 0.5f * (f.az + f.bz), l = std::max(0.01f, std::hypot(f.bx - f.ax, f.bz - f.az));
        const float nx = -(f.bz - f.az) / l * 0.6f, nz = (f.bx - f.ax) / l * 0.6f;
        bool one = false, other = false;
        for (const Rect& b : floors) {
            if (b.y1 < feet - 0.05f || b.y1 > top + 1.1f) continue;   // (its own cap of paving is 1 m)
            const auto over = [&](float x, float z) { return x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1; };   // (its middle is often the seam of two)
            one = one || over(mx + nx, mz + nz);
            other = other || over(mx - nx, mz - nz);
        }
        return one && other;
    };
    // Whether a wall may go on down: nothing of the route below it or below the floor it borders, and no lower piece of the same wall.
    const auto clearUnder = [&](const Prop& pr, const V3& middle, int self) {
        Rect in{ middle.x, middle.x, middle.z, middle.z, 0.f, 0.f };
        for (const levelwalk::Edge& f : pr.foot) {
            in.x0 = std::min({ in.x0, f.ax, f.bx }); in.x1 = std::max({ in.x1, f.ax, f.bx });
            in.z0 = std::min({ in.z0, f.az, f.bz }); in.z1 = std::max({ in.z1, f.az, f.bz });
        }
        const float feet = VisualAt(el.Get(lv.records[size_t(self)].element), lv.records[size_t(self)]).y0;
        const auto under = [&](const Rect& b, float room) {
            return b.x1 > in.x0 + 0.1f - room && b.x0 < in.x1 - 0.1f + room && b.z1 > in.z0 + 0.1f - room && b.z0 < in.z1 - 0.1f + room && b.y0 < feet - 0.05f;
        };
        for (size_t s = 0; s < solid.size(); ++s)
            if (owner[s] != self && (house[s] || el.Get(lv.records[size_t(owner[s])].element).kind != levelwalk::kDeco) && under(solid[s], 0.f)) return false;
        for (const Rect& b : passing) if (under(b, 0.3f)) return false;
        for (const V3& q : p.points) if (under({ q.x, q.x, q.z, q.z, q.y, q.y }, 0.5f)) return false;
        return true;
    };
    // v94: the draws to copy (see Echoes).
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const std::string n = PlainName(el.Get(r.element).name);
        if (n == "Tree" || n == "Tree_Small" || n == "Tree_Big") p.trunkMids.push_back(r.a);
        else if (n == "DECO_Fir_Tree_Giant" || n == "DECO_Fir_Tree_Big") p.firs.push_back(r.a);
    }
    std::vector<Sill> sills;       // every wall's lowest edges, and the walls themselves (see OpenArches)
    std::vector<Rect> uprights;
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
        const bool brick = p.feet && (StartsWith(e.name, "BuildWall_") || StartsWith(e.name, "Wall_"));
        if (brick) {
            const bool rock = StartsWith(e.name, "Wall_");
            p.faded.push_back({ r.a, rock ? 1 : 0 });
            Prop pr;
            if (e.foot.empty() || !footOf(e, r, pr)) continue;
            const Rect whole = VisualAt(e, r);
            uprights.push_back(whole);
            for (const levelwalk::Edge& f : pr.foot) sills.push_back({ f, whole.y0 });
            if (!clearUnder(pr, r.a, int(i))) continue;
            pr.box = VisualAt(e, r);
            const bool over = std::any_of(pr.foot.begin(), pr.foot.end(), [&](const levelwalk::Edge& f) { return Cuts(ways, f, pr.box.y0); });
            if (!over) std::erase_if(pr.foot, [&](const levelwalk::Edge& f) { return standsIn(f, pr.box.y0, pr.box.y1); });
            if (pr.foot.empty()) continue;
            pr.kind = Kind::Wall;
            pr.element = r.element;
            pr.record = uint32_t(i);
            pr.pos = r.a;
            pr.piece = pr.floating = true;
            pr.picture = rock ? kRock : kSquared;
            hangs.resize(p.props.size() + 1, 0);
            hangs.back() = over;   // (OpenRuns takes it out again, with those beside it)
            p.props.push_back(pr);   // (not counted in `floating`: whether a level is tall goes by its houses and trees)
            continue;
        }
        Kind kind;
        int picture = 0;
        if (p.feet && MoreOf(e.name, kind, picture)) {
            Prop pr;
            pr.kind = kind;
            pr.element = r.element;
            pr.pos = r.a;
            pr.box = VisualAt(e, r);
            pr.piece = true;
            pr.picture = picture;
            if (kind == Kind::Hill && picture == kSnow) p.faded.push_back({ r.a, kHillFade });
            const bool foot = kind != Kind::Hill && footOf(e, r, pr);   // (a hill's lowest edge is ragged: its box tells more)
            if (!foot && kind != Kind::Stand && kind != Kind::Tree && kind != Kind::Hill) continue;
            if (e.Moves() || heldUp(pr.box, int(i))) continue;
            if (!foot) {   // the ground it stands over, for clearUnder
                const float hx = 0.35f * (pr.box.x1 - pr.box.x0), hz = 0.35f * (pr.box.z1 - pr.box.z0);
                pr.foot = { { r.a.x - hx, r.a.z - hz, r.a.x + hx, r.a.z + hz } };
            }
            if (!clearUnder(pr, r.a, int(i)) || (kind == Kind::Hill && Buries(ways, pr.box))) continue;
            if (!foot) pr.foot.clear();
            if (kind == Kind::Wall) { pr.foot = Plinth(pr.foot, 0.f); if (pr.foot.empty()) continue; }
            pr.floating = true;
            p.props.push_back(pr);
            continue;
        }
        if (!KindOf(e.name, kind)) continue;
        if (p.earth && kind == Kind::Block && e.name.ends_with("_End")) p.faded.push_back({ r.a, 1 });   // in HD they are Santa's pieces
        if (kind == Kind::House && p.feet) p.faded.push_back({ r.a, kHouseFade });
        // v89: houses that are pieces of the level (rooftop routes stand on them) hang in the air as well.
        if (e.kind != levelwalk::kDeco && kind != Kind::House && !StartsWith(e.name, "RR_")) continue;
        Prop pr;
        pr.kind = kind;
        pr.element = r.element;
        pr.pos = r.a;
        pr.box = VisualAt(e, r);
        pr.piece = e.kind != levelwalk::kDeco;
        if (kind == Kind::House && p.feet && footOf(e, r, pr)) {
            pr.foot = Plinth(pr.foot);
            pr.picture = e.name == "Kamin" ? kBrick : kSquared;
            // The three wooden houses are painted plain black from the lowest planks up to 0.227 of their height.
            const char last = e.name.back();
            // (02 and 03 have scraps of other pictures on their long sides up to the eaves, which the black hid.)
            if (e.name != "Kamin" && last >= '1' && last <= '3') pr.band = (last == '1' ? 0.23f : 0.425f) * (pr.box.y1 - pr.box.y0);
        }
        keep(pr, int(i));
    }
    OpenRuns(p.props, hangs);
    if (p.feet) OpenArches(p.props, sills, uprights);
    // v89: a tall level (see kTallClimb).
    int high = 0;
    for (const Prop& pr : p.props) high += pr.floating && pr.kind < Kind::Wall && !(pr.piece && pr.kind == Kind::Tree && p.feet) && pr.box.y0 >= p.routeLow + kIsland ? 1 : 0;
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

// What the pixel programs lay on a face (scenery.hlsl), told by its corners' alpha: nothing, stones, bark or a lit window (kLit).
constexpr uint32_t kStones = 0x7FFFFFFFu, kBark = 0xBFFFFFFFu;

// One ring after another, each `sides` corners round (cx, cz); ring k at heights[k] with radii[k] (jitter per corner).
// v89 `sx`, `sz`: the rings stretched along x and z (an island under a long house).
inline void Spire(std::vector<Corner>& out, float cx, float cz, int sides, const std::vector<float>& heights, const std::vector<float>& radii,
                  const std::vector<const float*>& colours, float jitter, float sx = 1.f, float sz = 1.f, float twist = 0.4f, size_t barkFrom = ~size_t(0)) {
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
            const uint32_t cover = k >= barkFrom ? kBark : 0xFFFFFFFFu, top = Shade(colours[k], l) & cover, low = Shade(colours[k + 1], l) & cover;   // `barkFrom`: the first ring of bark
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
    bool day = false;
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
    { 0.40f, 0.36f, 0.30f }, { 0.36f, 0.34f, 0.32f }, { 0.84f, 0.89f, 0.97f }, true };
inline const Palette kMeadowDay = {
    { 0.34f, 0.54f, 0.14f }, { 0.24f, 0.36f, 0.10f }, { 0.42f, 0.32f, 0.19f }, { 0.34f, 0.28f, 0.20f },
    { 0.36f, 0.32f, 0.25f }, { 0.32f, 0.29f, 0.25f }, { 0.38f, 0.34f, 0.27f },
    { 0.40f, 0.56f, 0.15f }, { 0.31f, 0.44f, 0.17f }, { 0.47f, 0.32f, 0.14f }, { 0.36f, 0.26f, 0.15f },
    { 0.33f, 0.29f, 0.20f }, { 0.30f, 0.28f, 0.23f }, { 0.36f, 0.54f, 0.20f }, true };
inline const Palette kMeadowNight = {
    { 0.12f, 0.20f, 0.12f }, { 0.08f, 0.13f, 0.09f }, { 0.13f, 0.11f, 0.11f }, { 0.085f, 0.075f, 0.09f },
    { 0.11f, 0.10f, 0.11f }, { 0.07f, 0.065f, 0.08f }, { 0.12f, 0.11f, 0.12f },
    { 0.14f, 0.21f, 0.12f }, { 0.09f, 0.13f, 0.10f }, { 0.115f, 0.115f, 0.125f }, { 0.065f, 0.070f, 0.090f },
    { 0.085f, 0.095f, 0.125f }, { 0.055f, 0.062f, 0.090f }, { 0.052f, 0.135f, 0.135f } };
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

// The game's own walls going on down from an edge: the same stones, in the same rows (scenery.hlsl draws the game's picture, in the
// game's light). The corners' colour says how: red how light, green how far the picture is moved up, blue which picture.
constexpr uint32_t kOwnWall = 0x5F000000u;
inline uint32_t OwnColour(int picture, float light, float move = 0.f) { return kOwnWall | uint32_t(200.f * light + 0.5f) << 16 | uint32_t(move * 255.f + 0.5f) << 8 | uint32_t(picture * 36); }
// The deeper the darker, `down` metres under its start: half of it in the first 4 m.
inline float Darker(float start, float deep, float down) { return deep + (start - deep) * std::exp2(-std::max(down, 0.f) / 4.f); }
// Rings of `sides` corners one under the other, all of one make.
inline void Rings(std::vector<Corner>& out, float cx, float cz, int sides, const std::vector<std::pair<float, float>>& heightRadius, int picture, float move, float sx = 1.f, float sz = 1.f, float rough = 0.f, float deep = 0.f) {
    const auto at = [&](size_t k, int j) {
        const float a = 6.2831853f * (float(j % sides) + 0.5f) / float(sides), r = heightRadius[k].second * (1.f + rough * (Hash(cx, cz, int(k) * 31 + j % sides) - 0.5f));
        const float light = deep > 0.f ? Darker(0.9f, deep, heightRadius[0].first - heightRadius[k].first) : 1.f - 0.25f * float(k) / float(heightRadius.size());
        return Corner{ cx + sx * r * std::cos(a), heightRadius[k].first, cz + sz * r * std::sin(a), OwnColour(picture, light, move) };
    };
    for (size_t k = 0; k + 1 < heightRadius.size(); ++k) for (int j = 0; j < sides; ++j) {
        const Corner a = at(k, j), b = at(k, j + 1), c = at(k + 1, j), d = at(k + 1, j + 1);
        out.push_back(a); out.push_back(c); out.push_back(b);
        out.push_back(b); out.push_back(c); out.push_back(d);
    }
}
// v120: how far the ends of a wall's edge go in (x, z of a, x, z of b): a wall that goes on down past a lower floor's wall in the same
// line lay in the very same plane, and the two flickered through each other (1-4, 3-2 and most of the new levels: 2250 m2 in all).
constexpr float kWallIn = 0.03f, kWallInBy = 0.25f;   // m; reached this far under the piece it goes on from, which it meets exactly
struct Inward { float ax = 0.f, az = 0.f, bx = 0.f, bz = 0.f; };
inline Inward InwardOf(const std::vector<levelwalk::Edge>& foot, size_t i) {
    const auto in = [&](size_t k, float& x, float& z) {   // the outside lies at (-dz, dx)
        const float dx = foot[k].bx - foot[k].ax, dz = foot[k].bz - foot[k].az, l = std::hypot(dx, dz);
        x = l > 1e-4f ? dz / l : 0.f; z = l > 1e-4f ? -dx / l : 0.f;
    };
    float x = 0.f, z = 0.f;
    in(i, x, z);
    const auto end = [&](float px, float pz, float& ox, float& oz) {   // round a corner of its own piece both go in
        ox = x; oz = z;
        for (size_t k = 0; k < foot.size(); ++k) {
            if (k == i || std::min(std::hypot(foot[k].ax - px, foot[k].az - pz), std::hypot(foot[k].bx - px, foot[k].bz - pz)) > 0.02f) continue;
            float kx = 0.f, kz = 0.f;
            in(k, kx, kz);
            const float same = kx * x + kz * z;
            if (same > 0.95f || same < -0.5f) continue;
            ox = (x + kx) / (1.f + same); oz = (z + kz) / (1.f + same);
            return;
        }
    };
    Inward r;
    end(foot[i].ax, foot[i].az, r.ax, r.az);
    end(foot[i].bx, foot[i].bz, r.bx, r.bz);
    return { kWallIn * r.ax, kWallIn * r.az, kWallIn * r.bx, kWallIn * r.bz };
}
// `start`: how light it begins (0: as light as the piece above ends, at each of the edge's ends), `deep`: what it comes to.
inline void WallDown(std::vector<Corner>& out, const levelwalk::Edge& f, float top, float bottom, int picture, float start, float deep, const Inward* in = nullptr) {
    const float high = picture == kRock ? 2.f : 3.f, move = top / high - std::floor(top / high), length = top - bottom;
    // (A few pieces, for the fog: it is reckoned in the corners.)
    const int steps = std::clamp(int(std::ceil(length / 3.f)), 1, 24);
    const auto colour = [&](float t, float end) {
        const float from = start > 0.f ? start : end;
        return OwnColour(picture, Darker(from, std::min(deep, 0.8f * from), length * t), move);
    };
    const auto row = [&](float t0, float t1, float in0, float in1) {
        const Inward by = in ? *in : Inward{};
        const float y0 = top - length * t0, y1 = top - length * t1;
        const uint32_t a0 = colour(t0, f.la), a1 = colour(t1, f.la), b0 = colour(t0, f.lb), b1 = colour(t1, f.lb);
        const Corner a{ f.ax + in0 * by.ax, y0, f.az + in0 * by.az, a0 }, b{ f.bx + in0 * by.bx, y0, f.bz + in0 * by.bz, b0 };
        const Corner c{ f.ax + in1 * by.ax, y1, f.az + in1 * by.az, a1 }, d{ f.bx + in1 * by.bx, y1, f.bz + in1 * by.bz, b1 };
        out.push_back(a); out.push_back(b); out.push_back(c);
        out.push_back(b); out.push_back(d); out.push_back(c);
    };
    const float first = in && length > 2.f * kWallInBy ? kWallInBy / length : 0.f;
    if (first > 0.f) row(0.f, first, 0.f, 1.f);
    for (int k = 0; k < steps; ++k) row(k ? float(k) / float(steps) : first, float(k + 1) / float(steps), first > 0.f ? 1.f : 0.f, first > 0.f ? 1.f : 0.f);
}

// How light the game's own walls are where they end (their lightmap: 0.3 in a corner, 1 in the open), for the wall that goes on from there.
// `light(page, x, y)`: the lightmap at a place in it (0..1), under 0 where it cannot be read. Returns how many ends were read.
template <class Light> int LightFeet(Plan& p, const level::Lightmap& lm, const Light& light) {
    std::map<std::pair<uint32_t, uint32_t>, const level::LightEntry*> of;
    for (const level::LightEntry& e : lm.entries) of[{ e.record, e.part }] = &e;
    int read = 0;
    for (Prop& pr : p.props) if (pr.kind == Kind::Wall) for (levelwalk::Edge& f : pr.foot) {
        const auto it = f.part < 0 ? of.end() : of.find({ pr.record, uint32_t(f.part) });
        if (it == of.end()) continue;
        const level::LightEntry& e = *it->second;
        const float a = light(e.page, e.x + e.w * f.au, e.y + e.h * f.av), b = light(e.page, e.x + e.w * f.bu, e.y + e.h * f.bv);
        if (a >= 0.f) { f.la = std::clamp(a, 0.32f, 1.f); ++read; }   // (0.32: the dark corners' light, backdrop.cpp)
        if (b >= 0.f) { f.lb = std::clamp(b, 0.32f, 1.f); ++read; }
    }
    return read;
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
    const float *const snow = colours.cap;
    const float *const stem = colours.stem, *const stemLow = colours.stemLow, *const bark = colours.bark, *const barkLow = colours.barkLow;
    const float house = kUnderHouse * HouseFoot(colours.day), deep = WallDeep(colours.day);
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
            if (pr.kind == Kind::Hill) ground = GroundUnder(*valley, cx, cz, hx, hz);
            if (pr.kind == Kind::Wall) {   // along its edges, and a little outside them
                ground = 1e9f;
                for (const levelwalk::Edge& f : pr.foot) ground = std::min(ground, GroundUnder(*valley, 0.5f * (f.ax + f.bx), 0.5f * (f.az + f.bz), 0.5f * std::fabs(f.ax - f.bx) + 0.6f, 0.5f * std::fabs(f.az - f.bz) + 0.6f));
            }
            if (ground >= feet + (pr.kind == Kind::House && !pr.foot.empty() ? pr.band - 0.2f : 0.f)) continue;
            if (ground > mistBottom) bottom = std::min(ground, feet) - 1.f;
        }
        Base got = Base::None;
        if (pr.kind == Kind::Wall) {
            for (size_t i = 0; i < pr.foot.size(); ++i) { const Inward in = InwardOf(pr.foot, i); WallDown(out, pr.foot[i], feet, bottom, pr.picture, 0.f, deep, &in); }
            if (kinds) (*kinds)[index] = Base::Column;
            if (ranges) ranges->push_back({ uint32_t(index), uint32_t(first), uint32_t(out.size() - first), Base::Column });
            continue;
        }
        if (pr.kind == Kind::Pole || pr.kind == Kind::Stand || pr.kind == Kind::Hill) {
            float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
            for (const levelwalk::Edge& f : pr.foot) {
                x0 = std::min({ x0, f.ax, f.bx }); x1 = std::max({ x1, f.ax, f.bx }); z0 = std::min({ z0, f.az, f.bz }); z1 = std::max({ z1, f.az, f.bz });
            }
            std::vector<std::pair<float, float>> h;
            const auto down = [&](float from, float r, float grow, float each) {   // `grow`: how much wider for every metre
                const int steps = std::clamp(int(std::ceil((from - bottom) / each)), 1, 24);
                for (int k = 0; k <= steps; ++k) { const float d = (from - bottom) * float(k) / float(steps); h.emplace_back(from - d, r + grow * d); }
            };
            if (pr.kind == Kind::Pole) {
                down(feet + 0.05f, 0.25f * (x1 - x0 + z1 - z0), 0.f, 4.f);
                Rings(out, 0.5f * (x0 + x1), 0.5f * (z0 + z1), 10, h, pr.picture, 0.f, 1.f, 1.f, 0.f, deep);
            } else if (pr.kind == Kind::Stand) {   // a round pillar like the game's own, with snow on top
                const float r = std::clamp(0.8f * std::min(hx, hz), 1.f, 1.8f), high = 3.f, move = feet / high - std::floor(feet / high);
                Rings(out, cx, cz, 8, { { feet + 0.12f, 0.02f }, { feet + 0.1f, 0.9f * r }, { feet - 0.06f, 1.2f * r }, { feet - 0.35f, 1.2f * r }, { feet - 0.5f, r } }, kSnow, 0.f);
                down(feet - 0.4f, r, 0.f, 4.f);
                Rings(out, cx, cz, 8, h, pr.picture, move, 1.f, 1.f, 0.f, deep);
            } else {   // a drift of snow round the hill's foot: it comes out of the hill just under its rock, wider and wider down into the ground
                const float hw = 0.49f * (pr.box.x1 - pr.box.x0), hd = 0.49f * (pr.box.z1 - pr.box.z0), r = std::max(hw, hd);
                if (r < 1.f) continue;
                const std::vector<std::pair<float, float>> ring = HillRings(pr.box, bottom, pr.picture == kFootSnow);
                Rings(out, cx, cz, 24, ring, kFootSnow, 0.f, hw / r, hd / r, 0.05f);
            }
            if (kinds) (*kinds)[index] = pr.kind == Kind::Hill ? Base::Foundation : Base::Column;
            if (ranges) ranges->push_back({ uint32_t(index), uint32_t(first), uint32_t(out.size() - first), Base::Column });
            continue;
        }
        if (pr.kind == Kind::Flower || pr.kind == Kind::Block) {   // v98
            if (pr.kind == Kind::Flower) {
                Stalk(out, pr.pos.x, pr.pos.z, feet + 0.05f, bottom, std::clamp(0.018f * (pr.box.y1 - pr.box.y0), 0.10f, 0.26f), colours);
                got = Base::Stem;
            } else if (p.earth) {   // the wall itself going on: the same rock, in the same light
                const float x0 = pr.box.x0, x1 = pr.box.x1, z0 = pr.box.z0, z1 = pr.box.z1;
                for (const levelwalk::Edge& f : { levelwalk::Edge{ x1, z0, x0, z0 }, { x1, z1, x1, z0 }, { x0, z1, x1, z1 }, { x0, z0, x0, z1 } }) WallDown(out, f, feet, bottom, kRock, 0.78f, deep);
                got = Base::Column;
            } else {
                const float x0 = pr.box.x0, x1 = pr.box.x1, z0 = pr.box.z0, z1 = pr.box.z1;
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
        const bool founded = pr.kind == Kind::House && !pr.foot.empty();
        if (!trunk && p.tall && feet - std::max(ground, p.routeLow - 2.5f) > ((p.feet && tree) || founded ? kTreeStem : kIsland)) {
            // v89: high over a tall level: a floating island rather than a column 20 or 40 m tall.
            const float px = tree ? pr.pos.x : cx, pz = tree ? pr.pos.z : cz;
            if (founded) for (const levelwalk::Edge& f : pr.foot) WallDown(out, f, feet + pr.band, feet - 0.05f, pr.picture, house, 0.8f * house);
            if (pr.kind == Kind::House) Island(out, cx, cz, feet + (founded ? 0.1f : 0.4f), (founded ? 1.22f : 1.08f) * hx, (founded ? 1.22f : 1.08f) * hz, colours);
            else if (tree) Island(out, px, pz, feet + 0.25f, std::max(1.4f, 0.6f * std::min(hx, hz)), std::max(1.4f, 0.6f * std::min(hx, hz)), colours);
            else Island(out, px, pz, feet + 0.1f, std::max(0.8f, 0.5f * std::min(hx, hz)), std::max(0.8f, 0.5f * std::min(hx, hz)), colours);
            got = Base::Island;
        } else if (founded) {
            // Its own outline in stone, up to its planks, with a ledge on top.
            const float y0 = feet + pr.band;
            float mx = 0.f, mz = 0.f;
            for (const levelwalk::Edge& f : pr.foot) { mx += f.ax / float(pr.foot.size()); mz += f.az / float(pr.foot.size()); }
            const uint32_t ledge = OwnColour(pr.picture, house);
            for (const levelwalk::Edge& f : pr.foot) {
                WallDown(out, f, y0, bottom, pr.picture, house, 0.8f * house);
                out.push_back({ f.ax, y0, f.az, ledge }); out.push_back({ mx, y0, mz, ledge }); out.push_back({ f.bx, y0, f.bz, ledge });
            }
            got = Base::Foundation;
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
            Spire(out, cx, cz, 12, h, rad, col, 0.06f, 1.f, 1.f, 0.f, 1);
            got = pr.scale > 0.f ? Base::Trunk : Base::Column;   // v98: one that no copy of the game's trunk takes over
        } else {
            const float top = feet + (tree ? 0.25f : 0.1f);
            const float px = tree ? pr.pos.x : cx, pz = tree ? pr.pos.z : cz;   // a tree's trunk stands at its place
            std::vector<float> h, rad;
            std::vector<const float*> col;
            if (tree) {   // a snow cap, its edge, then rock
                h = { top + 0.2f * r, top, top - 0.35f * r }; rad = { 0.05f, r, 0.86f * r }; col = { snow, snow, bark };
            } else {
                h = { top }; rad = { r }; col = { stem };
            }
            const float from = h.back(), length = from - bottom;
            const int steps = std::clamp(int(length / 2.5f), 1, 14);
            for (int k = 1; k <= steps; ++k) {
                const float t = float(k) / float(steps);
                h.push_back(from - length * t);
                // v94: a tree's rock spreads as it goes down, a mound into the ground (it narrowed: a flower pot).
                rad.push_back(tree ? r * (0.86f + 0.35f * t * std::sqrt(t)) : r * (1.f - 0.2f * t));
                col.push_back(tree ? (t < 0.5f ? bark : barkLow) : (t < 0.5f ? stem : stemLow));
            }
            // v99: a tree stands on a trunk of its own bark, straight, with its cap of snow or grass (before: a plain brown cone).
            if (tree) Spire(out, px, pz, 11, h, rad, col, 0.12f, 1.f, 1.f, 0.f, 2);
            else Spire(out, px, pz, 7, h, rad, col, 0.f);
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
inline bool ShapesValley(const Plan& p, const Prop& pr) { return pr.floating && !pr.piece && pr.kind != Kind::Flower && pr.kind != Kind::Block && pr.kind < Kind::Wall && !(p.tall && pr.box.y0 >= p.routeLow + kIsland); }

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
// `moon` (v99, a night): how much brighter the slopes towards it are than the ones that face away.
inline void Ground(const Valley& v, const float snow[3], std::vector<Corner>& out, float moon = 0.f) {
    out.clear();
    if (!v.Valid()) return;
    const auto H = [&](int a, int b) { return v.h[size_t(std::clamp(b, 0, v.nz - 1)) * v.nx + std::clamp(a, 0, v.nx - 1)]; };
    const auto corner = [&](int i, int k) {
        const float sx = (H(i + 1, k) - H(i - 1, k)) / (2.f * v.cell), sz = (H(i, k + 1) - H(i, k - 1)) / (2.f * v.cell);
        const float up = 1.f / std::sqrt(1.f + sx * sx + sz * sz);
        const float slope = std::clamp(-sx * 0.6f + sz * 0.8f, -1.f, 1.f) * up;
        const float light = std::max(0.3f, 0.55f + 0.45f * up + (0.12f + moon) * slope);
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

// ---- v99: a winter night ------------------------------------------------------------------------------------------
// The snow far below in the mist's own blue, a good deal darker than the path; the bases' snow goes with it.
struct NightSnow { float c[3]; };
inline NightSnow SnowAtNight(const float mist[3]) { return { { 0.020f + 2.3f * mist[0], 0.042f + 2.8f * mist[1], 0.060f + 2.5f * mist[2] } }; }
inline Palette NightColours(const float mist[3]) {
    Palette p = kSnowNight;
    const NightSnow s = SnowAtNight(mist);
    for (int i = 0; i < 3; ++i) { p.cap[i] = 1.15f * s.c[i]; p.capEdge[i] = 0.8f * s.c[i]; }
    const float rock[3] = { 0.062f, 0.064f, 0.098f }, low[3] = { 0.036f, 0.040f, 0.070f };
    const float bark[3] = { 0.115f, 0.095f, 0.110f }, barkLow[3] = { 0.055f, 0.052f, 0.080f };
    for (int i = 0; i < 3; ++i) { p.rock[i] = rock[i]; p.rockLow[i] = low[i]; p.bark[i] = bark[i]; p.barkLow[i] = barkLow[i]; }
    return p;
}

// The way to the sun for the game's DirectionalLightAngles (radians), as the game reckons it (0x489070): the light goes along
// (cos yaw cos pitch, sin pitch, sin yaw cos pitch). Not as the camera's yaw, which has sine and cosine the other way round.
inline void ToSun(float yaw, float pitch, float out[3]) {
    out[0] = -std::cos(yaw) * std::cos(pitch); out[1] = -std::sin(pitch); out[2] = -std::sin(yaw) * std::cos(pitch);
}
// The snow on a hill's foot (SnowyFoot): what the valley's is once the light on the level's own pieces is on it. `light`: scenery.hlsl's
// around, sunlight, toSun and below, one after the other.
inline void HillSnow(const Palette& p, const float light[16], float out[3]) {
    float most = 0.76f;   // as light as the game's own snow
    for (int i = 0; i < 3; ++i) {
        out[i] = 0.72f * p.cap[i] / std::max(0.05f, 0.4f * light[12 + i] + 0.6f * light[i] + 0.22f * light[4 + i]);
        most = std::max(most, out[i]);
    }
    for (int i = 0; i < 3; ++i) out[i] *= 0.76f / most;
}

// Small cottages with lit windows, two or three together on low hills of their own, down in the valley and well away from the
// route. Corners with an alpha under a quarter are light (scenery.hlsl, solid).
struct Cottage { float x, y, z, turn, size; };
constexpr uint32_t kLit = 0x1FFFFFFFu;
inline const float kWarm[3] = { 1.f, 0.66f, 0.26f };

inline void Hut(std::vector<Corner>& out, std::vector<Glow>& glows, const Cottage& h, const float snow[3]) {
    const float cs = std::cos(h.turn), sn = std::sin(h.turn), w = 1.7f * h.size, d = 2.3f * h.size, wall = 1.9f * h.size, ridge = 3.7f * h.size;
    const auto at = [&](float x, float y, float z, uint32_t c) { return Corner{ h.x + x * cs + z * sn, h.y + y, h.z - x * sn + z * cs, c }; };
    const auto quad = [&](const float (&q)[4][3], uint32_t a, uint32_t b) {   // a: the first two corners' colour, b: the others'
        const Corner k[4] = { at(q[0][0], q[0][1], q[0][2], a), at(q[1][0], q[1][1], q[1][2], a), at(q[2][0], q[2][1], q[2][2], b), at(q[3][0], q[3][1], q[3][2], b) };
        for (int i : { 0, 1, 2, 2, 1, 3 }) out.push_back(k[i]);
    };
    const float wood[3] = { 0.105f, 0.072f, 0.070f }, dark[3] = { 0.050f, 0.040f, 0.052f }, bright[3] = { 1.25f * snow[0], 1.25f * snow[1], 1.25f * snow[2] };
    const uint32_t under = Shade(dark, 1.f);
    for (float s : { -1.f, 1.f }) {
        const float light = 0.8f + 0.2f * s;
        quad({ { s * w, wall, -d }, { s * w, wall, d }, { s * w, -2.f, -d }, { s * w, -2.f, d } }, Shade(wood, light), under);
        quad({ { -w, wall, s * d }, { w, wall, s * d }, { -w, -2.f, s * d }, { w, -2.f, s * d } }, Shade(wood, light), under);
        out.push_back(at(-w, wall, s * d, Shade(wood, light))); out.push_back(at(w, wall, s * d, Shade(wood, light))); out.push_back(at(0, ridge, s * d, Shade(wood, light)));
        // The roof: thick snow, over the walls on every side, its edge in shadow.
        const float ex = 1.28f * w, ez = 1.18f * d, ey = wall - 0.5f * h.size, t = 0.38f * h.size;
        quad({ { 0, ridge + t, -ez }, { 0, ridge + t, ez }, { s * ex, ey + t, -ez }, { s * ex, ey + t, ez } }, Shade(bright, s > 0 ? 1.15f : 0.8f), Shade(bright, s > 0 ? 0.95f : 0.62f));
        quad({ { s * ex, ey + t, -ez }, { s * ex, ey + t, ez }, { s * ex, ey - 0.05f, -ez }, { s * ex, ey - 0.05f, ez } }, Shade(bright, 0.6f), Shade(bright, 0.45f));
        for (float e : { -1.f, 1.f }) quad({ { 0, ridge + t, e * ez }, { s * ex, ey + t, e * ez }, { 0, ridge - 0.1f, e * ez }, { s * ex, ey - 0.05f, e * ez } }, Shade(bright, 0.75f), Shade(bright, 0.5f));
        // Windows: one in each gable, two along each side.
        const uint32_t glass = Shade(kWarm, 1.f) & kLit, low = Shade(kWarm, 0.72f) & kLit;
        const float a = 0.36f * h.size, y0 = 0.75f * h.size, y1 = 1.5f * h.size, off = 0.04f;
        quad({ { -a, y1, s * (d + off) }, { a, y1, s * (d + off) }, { -a, y0, s * (d + off) }, { a, y0, s * (d + off) } }, glass, low);
        for (float e : { -1.f, 1.f }) quad({ { s * (w + off), y1, e * 0.5f * d - a }, { s * (w + off), y1, e * 0.5f * d + a }, { s * (w + off), y0, e * 0.5f * d - a }, { s * (w + off), y0, e * 0.5f * d + a } }, glass, low);
    }
    const float cx = 0.5f * w, cz = -0.45f * d, cw = 0.26f * h.size, top = ridge + 0.55f * h.size;   // the chimney
    for (float s : { -1.f, 1.f }) {
        quad({ { cx + s * cw, top, cz - cw }, { cx + s * cw, top, cz + cw }, { cx + s * cw, wall, cz - cw }, { cx + s * cw, wall, cz + cw } }, Shade(wood, 0.9f), under);
        quad({ { cx - cw, top, cz + s * cw }, { cx + cw, top, cz + s * cw }, { cx - cw, wall, cz + s * cw }, { cx + cw, wall, cz + s * cw } }, Shade(wood, 0.7f), under);
    }
    quad({ { cx - 1.2f * cw, top, cz - 1.2f * cw }, { cx + 1.2f * cw, top, cz - 1.2f * cw }, { cx - 1.2f * cw, top, cz + 1.2f * cw }, { cx + 1.2f * cw, top, cz + 1.2f * cw } }, Shade(bright, 1.1f), Shade(bright, 1.1f));
    // At each gable's window and beside each long wall: the house itself hides the ones behind it.
    for (float s : { -1.f, 1.f }) {
        const Corner a = at(0, 1.05f * h.size, s * (d + 0.5f), 0), b = at(s * (w + 0.5f), 1.05f * h.size, 0, 0);
        glows.push_back({ a.x, a.y, a.z, 3.4f * h.size });
        glows.push_back({ b.x, b.y, b.z, 3.8f * h.size });
    }
}
inline void Fir(std::vector<Corner>& out, float x, float y, float z, float s, const float snow[3]) {
    static const float green[3] = { 0.030f, 0.062f, 0.070f }, deep[3] = { 0.016f, 0.032f, 0.044f };
    const float* w = snow;
    Spire(out, x, z, 8, { y + 5.4f * s, y + 3.7f * s, y + 3.75f * s, y + 2.2f * s, y + 2.25f * s, y + 0.8f * s, y + 0.8f * s, y - 1.f }, { 0.02f, 1.05f * s, 0.55f * s, 1.55f * s, 0.8f * s, 1.95f * s, 0.25f * s, 0.25f * s },
          { w, green, w, green, w, green, deep, deep }, 0.22f);
}
// Finds their places, raises the ground under them (`v`) and gives their houses and lights.
inline std::vector<Cottage> Villages(const Field& f, Valley& v, float routeLow) {
    std::vector<Cottage> out;
    if (!v.Valid() || f.level.size() != v.h.size()) return out;
    constexpr float kSpot = 34.f;
    const float wide = float(v.nx - 1) * v.cell, deepZ = float(v.nz - 1) * v.cell;
    for (int b = 0; float(b) * kSpot < deepZ; ++b) for (int a = 0; float(a) * kSpot < wide; ++a) {
        const float wx = v.x0 + float(a) * kSpot, wz = v.z0 + float(b) * kSpot;   // the spot's own number
        if (Hash(wx, wz, 11) > 0.72f) continue;
        const float x = wx + (0.25f + 0.5f * Hash(wx, wz, 12)) * kSpot, z = wz + (0.25f + 0.5f * Hash(wx, wz, 13)) * kSpot;
        const int i = int(std::lround((x - v.x0) / v.cell)), k = int(std::lround((z - v.z0) / v.cell));
        if (i < 3 || k < 3 || i >= v.nx - 3 || k >= v.nz - 3) continue;
        const size_t at = size_t(k) * v.nx + i;
        if (f.level[at] < 17.f || f.level[at] > 75.f || f.nearAll[at] < 9.f) continue;
        const float hill = std::max(v.deep + 1.f, routeLow - 7.5f - 3.5f * Hash(wx, wz, 14));
        for (int n = std::max(0, k - 6); n <= std::min(v.nz - 1, k + 6); ++n) for (int m = std::max(0, i - 6); m <= std::min(v.nx - 1, i + 6); ++m) {
            const size_t c = size_t(n) * v.nx + m;
            const float px = v.x0 + float(m) * v.cell - x, pz = v.z0 + float(n) * v.cell - z;
            const float up = Smooth(23.f, 8.f, std::sqrt(px * px + pz * pz)) * Smooth(5.f, 14.f, f.level[c]);
            v.h[c] = std::max(v.h[c], v.deep + (hill - v.deep) * up);
        }
        const int count = 1 + int(Hash(wx, wz, 15) * 2.4f);
        const float turn = 6.2831853f * Hash(wx, wz, 16);
        for (int n = 0; n < count; ++n) {
            const float t = turn + 2.2f * float(n), r = count == 1 ? 0.f : 4.6f;
            out.push_back({ x + r * std::cos(t), 0.f, z + r * std::sin(t), t + 0.8f * Hash(wx, wz, 20 + n), 0.85f + 0.3f * Hash(wx, wz, 30 + n) });
        }
    }
    for (Cottage& c : out) c.y = GroundUnder(v, c.x, c.z, 1.6f * c.size, 1.6f * c.size);
    return out;
}
// The villages' houses, firs and lights, and their light on the snow round them (`ground`, made before).
inline void BuildVillages(const std::vector<Cottage>& all, const Valley& v, const float snow[3], std::vector<Corner>& ground, std::vector<Corner>& out, std::vector<Glow>& glows) {
    for (const Cottage& c : all) {
        Hut(out, glows, c, snow);
        for (int n = 0; n < 3; ++n) {
            const float a = 6.2831853f * Hash(c.x, c.z, 40 + n), r = 5.5f + 3.5f * Hash(c.x, c.z, 50 + n), x = c.x + r * std::cos(a), z = c.z + r * std::sin(a);
            bool free = true;
            for (const Cottage& o : all) free = free && std::hypot(o.x - x, o.z - z) > 3.6f * o.size;
            if (free) Fir(out, x, GroundAt(v, x, z), z, 0.7f + 0.5f * Hash(c.x, c.z, 60 + n), snow);
        }
    }
    for (Corner& g : ground) {
        float warm = 0.f;
        for (const Cottage& c : all) { const float dx = c.x - g.x, dz = c.z - g.z, d = dx * dx + dz * dz; if (d < 81.f) warm = std::max(warm, 1.f - std::sqrt(d) / 9.f); }
        if (warm <= 0.f) continue;
        uint32_t o = g.colour & 0xFF000000u;
        for (int i = 0; i < 3; ++i) o |= uint32_t(std::min(255.f, float(g.colour >> (16 - 8 * i) & 255) + 95.f * warm * kWarm[i])) << (16 - 8 * i);
        g.colour = o;
    }
}
// The lights' soft shine: a round fan each, facing the eye, bright in the middle.
inline std::vector<Corner> Shine(const std::vector<Glow>& glows, const float* eye) {
    std::vector<Corner> out;
    const uint32_t mid = Shade(kWarm, 1.f), rim = mid & 0x00FFFFFFu;
    for (const Glow& g : glows) {
        const uint32_t mid = g.colour ? g.colour : Shade(kWarm, 1.f), rim = mid & 0x00FFFFFFu;
        float d[3] = { eye[0] - g.x, eye[1] - g.y, eye[2] - g.z };
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), flat = std::sqrt(d[0] * d[0] + d[2] * d[2]);
        if (l < 6.f || l > 170.f || flat < 0.1f) continue;
        for (float& a : d) a /= l;
        const float r[3] = { d[2] * l / flat, 0.f, -d[0] * l / flat }, u[3] = { d[1] * r[2] - d[2] * r[1], d[2] * r[0] - d[0] * r[2], d[0] * r[1] - d[1] * r[0] };
        const float p[3] = { g.x + 0.32f * d[0], g.y + 0.32f * d[1], g.z + 0.32f * d[2] };   // in front of the bulb, which would hide its brightest part
        const int sides = g.times > 1 ? 8 : 12;   // a spark: small, and as bright as several
        const auto at = [&](int k) { const float a = 6.2831853f * float(k % sides) / float(sides), c = g.size * std::cos(a), s = g.size * std::sin(a); return Corner{ p[0] + r[0] * c + u[0] * s, p[1] + u[1] * s, p[2] + r[2] * c + u[2] * s, rim }; };
        for (int t = 0; t < g.times; ++t) for (int k = 0; k < sides; ++k) { out.push_back({ p[0], p[1], p[2], mid }); out.push_back(at(k)); out.push_back(at(k + 1)); }
    }
    return out;
}

} // namespace scit::rendering::backdrop::plan

namespace scit::rendering::backdrop {

// Soft, tiling noise for the mist and the ground (n x n): a few octaves of smooth value noise.
inline std::vector<uint8_t> CloudPixels(int& n) {
    n = 128;
    std::vector<float> v(size_t(n) * n, 0.f);
    float amp = 0.55f, total = 0.f;
    for (int cells = 4; cells <= 32; cells *= 2) {
        std::vector<float> grid(size_t(cells) * cells);
        for (int i = 0; i < cells * cells; ++i) grid[i] = plan::Hash(float(i % cells) + 0.37f * cells, float(i / cells), cells);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x) {
                const float fx = float(x) * cells / n, fy = float(y) * cells / n;
                const int x0 = int(fx), y0 = int(fy);
                float tx = fx - x0, ty = fy - y0;
                tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
                const auto g = [&](int a, int b) { return grid[(b % cells) * cells + (a % cells)]; };
                const float top = g(x0, y0) + (g(x0 + 1, y0) - g(x0, y0)) * tx, low = g(x0, y0 + 1) + (g(x0 + 1, y0 + 1) - g(x0, y0 + 1)) * tx;
                v[size_t(y) * n + x] += amp * (top + (low - top) * ty);
            }
        total += amp;
        amp *= 0.5f;
    }
    std::vector<uint8_t> out(v.size());
    for (size_t i = 0; i < v.size(); ++i) out[i] = uint8_t(std::clamp(v[i] / total, 0.f, 1.f) * 255.f + 0.5f);
    return out;
}

// v99: three drifting sheets low in a night's mist, where the ground has all but gone into it: they never cut a hill with a
// hard line (before: five at its top). The farthest from the eye first.
inline std::vector<plan::Corner> Sheets(const float* eye, float mistFrom) {
    const float r = 160.f, cx = std::floor(eye[0]), cz = std::floor(eye[2]);
    std::vector<plan::Corner> out;
    for (int i = 0; i < 3; ++i) {
        const float y = mistFrom + 0.4f + 1.5f * float(eye[1] > mistFrom ? i : 2 - i);
        for (const auto& [x, z] : { std::pair{ cx - r, cz - r }, { cx + r, cz - r }, { cx - r, cz + r }, { cx + r, cz - r }, { cx + r, cz + r }, { cx - r, cz + r } }) out.push_back({ x, y, z, 0xC0FFFFFFu });
    }
    return out;
}

} // namespace scit::rendering::backdrop
