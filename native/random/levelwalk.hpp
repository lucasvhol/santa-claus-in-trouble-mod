#pragma once
// Ported from the author's earlier santa-patcher project (patcher/levelwalk.h), v9 Random chapter.
// Level pieces as boxes, and a "walk graph" of everything Santa can stand on: which piece he can jump,
// fall or get launched to from which. Used by the Random chapter generator to find the real route of a
// level (checkpoint order, where to cut it) and to reject generated levels that cannot be finished.
// Rules and calibration: docs/levels.md ("Walk graph").
#include "random/level.hpp"
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace levelwalk {
using level::Record;
using level::Vec3;

enum Kind { kOther, kFloor, kSolid, kDeco, kPresentA, kPresentB, kPresentC, kLife, kEnemy, kSave, kExit };

// One collision shape of an element, in the element's own frame (before the record's rotation).
struct Box { float ox = 0, oz = 0, hx = 0, hz = 0, y0 = 0, y1 = 0; };

// An edge at a mesh's lowest end, in metres in the element's own frame; seen from above, the outside lies to its left (-dz, dx).
// (Of a mesh, MeshFoot: `part`, and where in the part's square of the lightmap its ends lie, a little above them. `la`, `lb`: how light
// the game's own piece is there, once rendering/backdrop_plan.hpp LightFeet has read it.)
struct Edge { float ax = 0, az = 0, bx = 0, bz = 0; int part = -1; float au = 0, av = 0, bu = 0, bv = 0, la = 0.78f, lb = 0.78f; };

struct ElementInfo {
    Kind kind = kOther;
    std::string name, cls, resource;
    std::string physic;          // physics.txt body name ("Snow_1x1"): tiles of one kit share it
    float scaling = 1.f;
    std::vector<Box> boxes;      // physics.txt shapes (empty: no collision)
    Box visual;                  // mesh bounds (resource .crf x scaling); valid if hasVisual
    bool hasVisual = false;
    std::vector<Edge> foot;      // walls, houses and chimneys: where they end below (rendering/backdrop_plan.hpp goes on from there)
    bool randomRotation = false;
    bool oneWay = false;         // v77: DisableLooping: a mover that waits at its first end and travels once to the other
    bool meshCollision = false;  // no physics body: boxes come from Radius / the mesh bounds
    bool Phys() const { return !boxes.empty(); }
    // Pieces that travel between the record's two positions (for spinning ones b means something else).
    bool Moves() const { return cls == "Mover" || cls == "SelfMoving"; }
    // Something Santa can stand on: floors, walls, movers, jumpers and decoration with collision (roofs).
    bool Standable() const { return Phys() && (kind == kFloor || kind == kSolid || kind == kDeco || kind == kExit); }
};

using ReadFn = std::function<bool(const std::string& path, std::string& out)>;

struct Elements {
    std::unordered_map<uint32_t, ElementInfo> info;
    uint32_t presentId[3] = {343, 344, 345};
    const ElementInfo& Get(uint32_t id) const;
    Kind Of(uint32_t id) const { return Get(id).kind; }
};
// elements.txt + physics.txt; readMesh (optional) reads assets/<name>.crf for the mesh bounds.
Elements LoadElements(const std::string& elementsText, const std::string& physicsText, const ReadFn& readMesh = {});

// The shapes plans are checked with: rolling drums, gears, pipes and ice mushrooms as Santa can stand on them.
void PlanShapes(Elements& el);

// World-space axis-aligned box.
struct Rect { float x0, x1, z0, z1, y0, y1; };
// The record's collision boxes (or its mesh bounds when visual and it has no collision) at position p.
void BoxesAt(const ElementInfo& e, const Record& r, Vec3 p, bool visual, std::vector<Rect>& out);
float GapXZ(const Rect& a, const Rect& b);   // 0 when they overlap in x/z

// Jump reach. Calibrated on the game's own levels (SantaLevelTool calibrate): the smallest values for
// which every original level's checkpoints and exit can be reached from its start, so a generated level
// never asks for more than the originals. Mod helpers (dash, air dash) are not counted.
struct Limits {
    float up = 2.5f;          // highest step up (top to top), metres
    float gap = 4.0f;         // longest jump between pieces at the same height
    float jumperUp = 16.f;    // a Jumper's launch: height and distance
    float jumperGap = 16.f;
};
Limits DefaultLimits();

class Graph {
public:
    struct Node { Rect r; int record; bool jumper; int group = 0; };   // movers: one node per 1.5 m of their run
    // Builds nodes for the standable records (skip[i] != 0 leaves record i out).
    // group (optional, per record): pieces of different groups (sections of different source levels)
    // only connect by `cross` limits, the easy jumps any join can ask for.
    void Build(const std::vector<Record>& recs, const Elements& el, const Limits& lim, const std::vector<char>* skip = nullptr,
               const std::vector<int>* group = nullptr, const Limits* cross = nullptr);
    // Node Santa lands on when dropped at p (highest top below p within `below` metres, x/z inside
    // `slack`), or -1.
    int Under(Vec3 p, float below, float slack = 1.0f) const;
    // Node a checkpoint / exit at p belongs to: one under it, else the nearest within 2.5 m.
    int Support(Vec3 p) const;
    // Walking distance (metres between node centres) from `from` to every node; < 0 = unreachable.
    std::vector<float> Distances(int from) const;
    // The shortest walk from `from` to `to` (node ids, both ends included); empty if there is none.
    std::vector<int> Route(int from, int to) const;
    const std::vector<Node>& Nodes() const { return nodes_; }
    // v97: every node Santa can get to from `node` in one move.
    void EachNext(int node, const std::function<void(int)>& f) const;
    int NodeOfRecord(int record) const;   // first node of a record, or -1
    // A move the jump rules cannot explain but the level is built around (swings, rotating trunks,
    // ice slides, enemy bounces): Santa gets from record a to record b.
    void AddLink(int recordA, int recordB);
    // The route from `from` to `to` whose hardest move is easiest, and that move's "need" (gap limit
    // it takes; a step higher than `up` counts 2 m per metre over). Searches 20 m around each piece.
    // Empty if there is none.
    std::vector<int> Bottleneck(int from, int to, float& worst) const;
    float Need(const Node& a, const Node& b) const;   // as above; 1e9 = out of the question
    // The easiest-route tree from `from` (stops early at stopAt >= 0): prev node and that route's hardest
    // move per node (-1 = not reached).
    void MinimaxTree(int from, int stopAt, std::vector<int>& prev, std::vector<float>& best) const;

private:
    bool CanReach(const Node& a, const Node& b) const;
    template <class F> void Candidates(const Node& a, float range, F&& f) const;
    template <class F> void Linked(int node, F&& f) const;
    std::vector<Node> nodes_;
    template <class F> void ForCells(float x0, float x1, float z0, float z1, F&& f) const;
    int gx0_ = 0, gz0_ = 0, gnx_ = 0, gnz_ = 0;     // flat grid: first cell and size
    std::vector<int> cellStart_, cellIds_;          // cell c holds cellIds_[cellStart_[c] .. cellStart_[c+1])
    std::unordered_map<int, std::vector<int>> recordNodes_;
    std::unordered_map<int, std::vector<int>> links_;   // record -> records
    Limits lim_;
    Limits cross_;
    bool hasCross_ = false;
    mutable std::vector<uint32_t> mark_;   // Candidates: nodes already handed out in this call
    mutable uint32_t markGen_ = 0;
};

// The links (source records a -> b) a level needs so that every checkpoint and its exit can be reached
// from its start; `unresolved` counts targets that still cannot be reached.
std::vector<std::pair<int, int>> LearnLinks(const level::Level& lv, const Elements& el, const Limits& lim, int& unresolved);
// Start node of a level (the piece under the spawn) and the nodes of its checkpoints and exit
// (records listed in `targets`, -1 where no piece holds them).
int StartNode(const Graph& g, const level::Level& lv);
int TargetNode(const Graph& g, const level::Level& lv, const Elements& el, int record);

// Where Santa spawns (trailer +8; he appears 4 m above the ground).
Vec3 Spawn(const level::Level& lv);

}  // namespace levelwalk
