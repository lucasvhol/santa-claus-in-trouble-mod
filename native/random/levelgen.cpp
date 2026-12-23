// Ported from the author's earlier santa-patcher project (patcher/levelgen.cpp), v9 Random chapter.
// Random chapter generator. Every source level is cut at its checkpoints into sections
// (start -> checkpoint 1 -> ... -> exit). A Random level is a start section, a few middle sections
// and an end section. Each one after the start may be turned by quarter turns, is brought to the
// previous section's exit and pushed out from it until nothing of it shares space with the level so
// far; the floors of the two then meet edge to edge or (mostly) a short hop apart (Joins). At most two
// sections of one source level go into a level, and a source level into at most two levels of a chapter.
//
// The route of a source level comes from its walk graph (levelwalk.h): checkpoints are ordered by
// walking distance from the start, and every piece goes to the section whose stretch of the route it
// lies on. Moves the jump rules can't explain (swings, jumpers, rotating trunks) are learned per source
// level as links and kept while both of their pieces are placed together.
//
// Overlaps between sections use the pieces' collision boxes and their full mesh bounds: nothing that
// shows (floors, walls, decoration with or without collision) may share space with a piece of another
// placement, so no mesh cuts into another and nothing is cut away to make room. Only creatures (with
// their walking paths) and pickups give way. Platforms of one kind, and scenery standing on a
// section's ground, stay whole at the section's edges (CutSections).
// After every placement the level so far must still be walkable from the start to the new section's
// exit; a finished level is checked once more from start to exit through every checkpoint.
//
// Pieces keep their baked lighting: the source lightmap pages are copied under the new level number.
// The baked lightmaps hold brightness only (the colour comes from the game's single environment), so
// a level only mixes source levels of similar baked brightness.
#include "random/levelgen.hpp"
#include "random/level.hpp"
#include "random/levelwalk.hpp"
#include "random/tiles.hpp"
#include <algorithm>
#include <numeric>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace levelgen {
namespace {
using namespace level;
using levelwalk::Elements;
using levelwalk::ElementInfo;
using levelwalk::Kind;
using levelwalk::Rect;
using levelwalk::kDeco;
using levelwalk::kEnemy;
using levelwalk::kExit;
using levelwalk::kFloor;
using levelwalk::kLife;
using levelwalk::kPresentA;
using levelwalk::kPresentC;
using levelwalk::kSave;
using levelwalk::kSolid;

// ---- small helpers -------------------------------------------------------------------------------
struct Rng {
    uint64_t s;
    explicit Rng(uint32_t seed) : s(0x9E3779B97F4A7C15ull ^ seed) { Next(); Next(); }
    uint64_t Next() { s += 0x9E3779B97F4A7C15ull; uint64_t z = s; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
                      z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return z ^ (z >> 31); }
    int Int(int n) { return n <= 0 ? 0 : int(Next() % uint64_t(n)); }
    float Unit() { return float(Next() >> 40) / float(1ull << 24); }
};

Vec3 Add(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 Sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 Lerp(Vec3 a, Vec3 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
float Dist(Vec3 a, Vec3 b) { const Vec3 d = Sub(a, b); return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z); }
float DistXZ(Vec3 a, Vec3 b) { return hypotf(a.x - b.x, a.z - b.z); }

// Average baked lightmap brightness of each chapter level (SantaLevelTool tones; 0..255 green channel).
// The game has one environment (settings/environment_01.txt) and the lightmaps are grey, so this is the
// only lighting difference between levels: mixing a dark and a bright level shows as a seam.
int Brightness(int level) {
    static const std::unordered_map<int, int> table = {
        {101, 61}, {102, 63}, {103, 58}, {104, 59}, {201, 51}, {202, 51}, {203, 61}, {204, 69},
        {301, 44}, {302, 55}, {303, 55}, {304, 53}, {401, 62}, {402, 58}, {403, 56}, {404, 58},
        {501, 50}, {502, 58}, {503, 62}, {504, 59}};
    auto it = table.find(level);
    return it == table.end() ? 58 : it->second;
}

// ---- sources and sections ------------------------------------------------------------------------
struct Source {
    int number = 0;
    Level lv;
    Lightmap lm;
    std::string txt;
    std::vector<Vec3> nodes;          // start (on the ground), checkpoints in route order, exit
    std::vector<int> nodeRecord;      // record of each node (-1 for the start)
    std::vector<float> nodeDist;      // walking distance of each node from the start
    std::vector<float> recDist;       // walking distance of every standable record (-1: not reached / not standable)
    std::vector<std::pair<int, int>> links;   // learned moves (record -> record)
    std::vector<std::vector<int>> light;      // lightmap entries per record
    std::vector<int8_t> bakedRotation;        // RandomRotation pieces: the rotation the game gave them (-1 = other)
    std::vector<Rect> bounds;                 // every piece that shows: its box (mesh bounds or collision); y0 > y1 = none
    std::unordered_map<int64_t, std::vector<int>> boundsGrid;   // 8 m cells -> records
    std::unordered_map<int32_t, const Path*> paths;
    std::vector<std::vector<int>> routeRecords;   // per section: the records of the walk from its entry to its exit
    float length = 0;
    uint32_t time = 0;
};

struct Section {
    const Source* src = nullptr;
    int index = 0;
    bool start = false, end = false;
    bool usable = true;                       // walkable on its own from entry to exit (else never placed)
    std::vector<int> records;
    std::set<int> route;                      // records Santa walks over from entry to exit: never dropped
    int completed = 0;                        // platform pieces added so platforms are not cut at the edge
    std::vector<std::pair<int, int>> links;   // learned links between records of this section
    Vec3 entry, exit;
    float length = 0;                         // walking distance
};

// Arrow signs (Sign, Signpost, ...): the direction (quarter turn 0..3, see RouteDirection) a sign points
// at for rotation r is (offset + sign * r) & 3, learned from the original levels (Library::Load).
struct SignAim { int sign = 1, offset = 0, agree = 0, total = 0; };

bool IsArrowSign(const std::string& name) { return name.rfind("Sign", 0) == 0; }

// Which way the route goes at p: 0 = +z, 1 = +x, 2 = -z, 3 = -x; -1 if unclear. From the pieces Santa
// can reach within 12 m (bounds per record, y0 > y1 = none; walking distance per record, < 0 = not
// reached): from the one least far along to the one furthest along.
int RouteDirection(Vec3 p, const std::vector<Rect>& bounds, const std::vector<float>& dist) {
    int lo = -1, hi = -1;
    for (size_t i = 0; i < bounds.size() && i < dist.size(); ++i) {
        const Rect& b = bounds[i];
        if (dist[i] < 0 || b.y0 > b.y1) continue;
        const float cx = (b.x0 + b.x1) * 0.5f, cz = (b.z0 + b.z1) * 0.5f;
        if (hypotf(cx - p.x, cz - p.z) > 12.f || fabsf(b.y1 - p.y) > 6.f) continue;
        if (lo < 0 || dist[i] < dist[lo]) lo = int(i);
        if (hi < 0 || dist[i] > dist[hi]) hi = int(i);
    }
    if (lo < 0 || dist[hi] - dist[lo] < 4.f) return -1;
    const float vx = (bounds[hi].x0 + bounds[hi].x1 - bounds[lo].x0 - bounds[lo].x1) * 0.5f;
    const float vz = (bounds[hi].z0 + bounds[hi].z1 - bounds[lo].z0 - bounds[lo].z1) * 0.5f;
    if (hypotf(vx, vz) < 3.f) return -1;
    return int(lroundf(atan2f(vx, vz) / 1.5707963f)) & 3;
}

// Moves between pieces of different sections (or different placements of one level): only easy jumps.
// The jump limits of the walk graph are the hardest moves the original levels ask for anywhere, which
// their designers placed with care; a join is placed by the generator and may only ask for a plain hop.
levelwalk::Limits CrossLimits() {
    levelwalk::Limits l;
    l.up = 1.8f;
    l.gap = 3.5f;
    return l;
}

constexpr float kLowestMove = -6.f;    // a section is never placed more than this far below its source height

bool LoadSource(const ReadFn& read, const Elements& el, const levelwalk::Limits& lim, int number, Source& s, std::string& err) {
    char base[32];
    snprintf(base, sizeof base, "levels/%03d", number);
    std::string dat, lmd, raw;
    if (!read(std::string(base) + ".dat", dat) || !read(std::string(base) + ".lmd", lmd)) { err = std::string(base) + " missing"; return false; }
    read(std::string(base) + ".txt", s.txt);
    if (!Unpack(dat, raw, &s.lv, err) || !ParseLightmap(lmd, s.lm, err)) { err = std::string(base) + ": " + err; return false; }
    s.number = number;
    s.light.assign(s.lv.records.size(), {});
    // .lmd entries name a record by its lightmap id (the record's id field), not by its position: in
    // all levels but 102 the two are equal; in 102 they drift apart after record 499 (by 1 to 3), and
    // going by position gave pieces a neighbour's lighting or none (rendered black).
    std::unordered_map<int32_t, size_t> byId;
    for (size_t i = 0; i < s.lv.records.size(); ++i)
        if (s.lv.records[i].kind == 1 && s.lv.records[i].index >= 0) byId[s.lv.records[i].index] = i;
    for (size_t i = 0; i < s.lm.entries.size(); ++i)
        if (auto it = byId.find(int32_t(s.lm.entries[i].record)); it != byId.end()) s.light[it->second].push_back(int(i));
    for (auto& p : s.lv.paths) s.paths[p.id] = &p;
    // Pieces of RandomRotation types ignore the file's rotation: while loading, the game rolls one for
    // each of them, in record order, from an MT19937 seeded with 0xDEADBEAF (0x432030, 0x431AC1). The
    // lighting was baked with those rolls.
    {
        std::mt19937 mt(0xDEADBEAFu);
        s.bakedRotation.assign(s.lv.records.size(), -1);
        for (size_t i = 0; i < s.lv.records.size(); ++i)
            if (s.lv.records[i].kind == 1 && el.Get(s.lv.records[i].element).randomRotation) s.bakedRotation[i] = int8_t(mt() & 3);
    }
    memcpy(&s.time, s.lv.trailer + 4, 4);
    // Boxes of what shows, for finding shadow casters that a generated level leaves out.
    s.bounds.assign(s.lv.records.size(), Rect{0, 0, 0, 0, 1, -1});
    {
        std::vector<Rect> rects;
        for (size_t i = 0; i < s.lv.records.size(); ++i) {
            const Record& r = s.lv.records[i];
            if (r.kind != 1) continue;
            const ElementInfo& e = el.Get(r.element);
            if (e.kind != kFloor && e.kind != kSolid && e.kind != kDeco && e.kind != kExit) continue;
            if (!e.Phys() && !e.hasVisual) continue;
            rects.clear();
            levelwalk::BoxesAt(e, r, r.a, true, rects);
            if (e.hasVisual) { levelwalk::ElementInfo v = e; v.boxes.clear(); levelwalk::BoxesAt(v, r, r.a, true, rects); }
            if (rects.empty()) continue;
            Rect u = rects[0];
            for (const Rect& q : rects) { u.x0 = std::min(u.x0, q.x0); u.x1 = std::max(u.x1, q.x1); u.z0 = std::min(u.z0, q.z0); u.z1 = std::max(u.z1, q.z1); u.y0 = std::min(u.y0, q.y0); u.y1 = std::max(u.y1, q.y1); }
            s.bounds[i] = u;
            for (int cx = int(floorf(u.x0 / 8.f)); cx <= int(floorf(u.x1 / 8.f)); ++cx)
                for (int cz = int(floorf(u.z0 / 8.f)); cz <= int(floorf(u.z1 / 8.f)); ++cz) s.boundsGrid[(int64_t(cx) << 32) ^ uint32_t(cz)].push_back(int(i));
        }
    }

    // The route: walking distance from the start over the walk graph plus the learned links.
    int unresolved = 0;
    s.links = levelwalk::LearnLinks(s.lv, el, lim, unresolved);
    levelwalk::Graph g;
    g.Build(s.lv.records, el, lim);
    for (auto& [a, b] : s.links) g.AddLink(a, b);
    const int start = levelwalk::StartNode(g, s.lv);
    if (start < 0) { err = std::string(base) + ": no ground under the start"; return false; }
    const auto dist = g.Distances(start);
    s.recDist.assign(s.lv.records.size(), -1.f);
    for (size_t n = 0; n < g.Nodes().size(); ++n) {
        const int r = g.Nodes()[n].record;
        if (dist[n] >= 0 && (s.recDist[r] < 0 || dist[n] < s.recDist[r])) s.recDist[r] = dist[n];
    }
    std::vector<std::pair<float, int>> saves;
    int exitRec = -1;
    float exitDist = -1;
    for (size_t i = 0; i < s.lv.records.size(); ++i) {
        const Record& r = s.lv.records[i];
        if (r.kind != 1) continue;
        const Kind k = el.Of(r.element);
        if (k != kSave && k != kExit) continue;
        const int t = levelwalk::TargetNode(g, s.lv, el, int(i));
        const float d = t >= 0 ? dist[t] : -1.f;
        if (k == kSave && d >= 0) saves.push_back({d, int(i)});
        else if (k == kExit && exitRec < 0) { exitRec = int(i); exitDist = d; }
    }
    if (exitRec < 0 || exitDist < 0) { err = std::string(base) + ": exit not reachable"; return false; }
    std::sort(saves.begin(), saves.end());
    const Vec3 spawn = levelwalk::Spawn(s.lv);
    s.nodes = {{spawn.x, g.Nodes()[start].r.y1, spawn.z}};
    s.nodeRecord = {-1};
    s.nodeDist = {0.f};
    for (auto& [d, rec] : saves) {
        if (d >= exitDist || d - s.nodeDist.back() < 15.f) continue;   // past the exit, or too close to the last one
        s.nodes.push_back(s.lv.records[rec].a);
        s.nodeRecord.push_back(rec);
        s.nodeDist.push_back(d);
    }
    s.nodes.push_back(s.lv.records[exitRec].a);
    s.nodeRecord.push_back(exitRec);
    s.nodeDist.push_back(exitDist);
    s.length = exitDist;
    // The walk from each node to the next: its pieces must stay in that section, whatever walking
    // distance from the start says (a piece first touched early can be needed again later).
    std::vector<int> nodeIds = {start};
    for (size_t i = 1; i < s.nodeRecord.size(); ++i) nodeIds.push_back(levelwalk::TargetNode(g, s.lv, el, s.nodeRecord[i]));
    s.routeRecords.assign(s.nodes.size() - 1, {});
    for (size_t i = 0; i + 1 < nodeIds.size(); ++i) {
        std::set<int> recs;
        for (int node : g.Route(nodeIds[i], nodeIds[i + 1])) recs.insert(g.Nodes()[node].record);
        s.routeRecords[i].assign(recs.begin(), recs.end());
    }
    return true;
}

// A section on its own (its pieces at their source positions, its learned links): can Santa walk from
// its entry checkpoint to its exit?
bool SectionWalkable(const Section& sec, const Elements& el, const levelwalk::Limits& lim) {
    const Source& s = *sec.src;
    std::vector<Record> recs;
    std::unordered_map<int, int> idx;
    for (int r : sec.records) { idx[r] = int(recs.size()); recs.push_back(s.lv.records[r]); }
    recs.push_back(s.lv.records[s.nodeRecord[sec.index + 1]]);
    levelwalk::Graph g;
    g.Build(recs, el, lim);
    for (auto& [a, b] : sec.links) g.AddLink(idx[a], idx[b]);
    Level lv;
    lv.records = recs;
    memcpy(lv.trailer, s.lv.trailer, 24);
    const int from = sec.start ? levelwalk::StartNode(g, lv) : g.Support(sec.entry);
    const int to = levelwalk::TargetNode(g, lv, el, int(recs.size()) - 1);
    if (from < 0 || to < 0) return false;
    return g.Distances(from)[to] >= 0;
}

void CutSections(const Source& s, const Elements& el, const levelwalk::Limits& lim, std::vector<Section>& out) {
    const int n = int(s.nodes.size()) - 1;   // sections
    std::vector<Section> secs(n);
    for (int i = 0; i < n; ++i) {
        secs[i].src = &s;
        secs[i].index = i;
        secs[i].start = i == 0;
        secs[i].end = i == n - 1;
        secs[i].entry = s.nodes[i];
        secs[i].exit = s.nodes[i + 1];
        secs[i].length = s.nodeDist[i + 1] - s.nodeDist[i];
    }
    auto sectionOf = [&](float d) {
        int i = 0;
        while (i + 1 < n && d >= s.nodeDist[i + 1]) ++i;
        return i;
    };
    // Pieces on the route go by walking distance; everything else goes with the nearest of them.
    std::vector<int> sec(s.lv.records.size(), -1);
    std::vector<int> anchored;
    for (size_t r = 0; r < s.lv.records.size(); ++r)
        if (s.lv.records[r].kind == 1 && s.recDist[r] >= 0) { sec[r] = sectionOf(s.recDist[r]); anchored.push_back(int(r)); }
    for (size_t r = 0; r < s.lv.records.size(); ++r) {
        const Record& rec = s.lv.records[r];
        if (rec.kind != 1 || sec[r] >= 0) continue;
        float bd = 1e30f;
        int best = 0;
        for (int a : anchored) {
            const float d = Dist(rec.a, s.lv.records[a].a);
            if (d < bd) { bd = d; best = sec[a]; }
        }
        sec[r] = best;
    }
    for (size_t r = 0; r < s.lv.records.size(); ++r) {
        const Record& rec = s.lv.records[r];
        if (rec.kind != 1) continue;
        const Kind k = el.Of(rec.element);
        if (k == kSave || k == kExit) continue;   // placed by the stitcher
        secs[sec[r]].records.push_back(int(r));
    }
    for (auto& sc : secs) {
        // (The ground under each checkpoint is on both neighbouring sections' routes, so both keep it.)
        std::unordered_set<int> mine(sc.records.begin(), sc.records.end());
        // The walk from entry to exit stays whole: its pieces join the section (shared with the one
        // walking distance gave them to) and are never dropped for an overlap.
        for (int r : s.routeRecords[sc.index]) {
            const Kind k = el.Of(s.lv.records[r].element);
            if (k == kSave || k == kExit) continue;
            if (mine.insert(r).second) sc.records.push_back(r);
            sc.route.insert(r);
        }
        // Platforms built from several pieces (snow platforms, iron walkways, ...) are not cut in half at
        // the section's edge: floor pieces of the same kind (name up to its first '_') that touch one of
        // the section's floors at the same height join it, up to two pieces deep.
        auto family = [&](int r) { const std::string& nm = el.Get(s.lv.records[r].element).name; return nm.substr(0, nm.find('_')); };
        std::vector<int> frontier;
        for (int r : sc.records) if (el.Of(s.lv.records[r].element) == kFloor && s.bounds[r].y0 <= s.bounds[r].y1) frontier.push_back(r);
        for (int depth = 0; depth < 2 && !frontier.empty(); ++depth) {
            std::vector<int> next;
            for (int r : frontier) {
                const Rect& b = s.bounds[r];
                const std::string fam = family(r);
                for (int cx = int(floorf((b.x0 - 1.f) / 8.f)); cx <= int(floorf((b.x1 + 1.f) / 8.f)); ++cx)
                    for (int cz = int(floorf((b.z0 - 1.f) / 8.f)); cz <= int(floorf((b.z1 + 1.f) / 8.f)); ++cz) {
                        auto it = s.boundsGrid.find((int64_t(cx) << 32) ^ uint32_t(cz));
                        if (it == s.boundsGrid.end()) continue;
                        for (int o : it->second) {
                            if (mine.count(o) || el.Of(s.lv.records[o].element) != kFloor || family(o) != fam) continue;
                            const Rect& c = s.bounds[o];
                            if (levelwalk::GapXZ(b, c) > 0.3f || fabsf(b.y1 - c.y1) > 0.6f) continue;
                            mine.insert(o);
                            sc.records.push_back(o);
                            next.push_back(o);
                            ++sc.completed;
                        }
                    }
            }
            frontier.swap(next);
        }
        // Scenery is not cut at the edge either: walls, hills, snow heaps, houses and other decoration that
        // touch or stand on one of the section's pieces come along (two steps out, so a wall running on
        // from a wall comes too). Moving and spinning pieces, jumpers and anything over 20 m stay where
        // walking distance put them: they are gameplay, not scenery.
        {
            auto scenery = [&](int o) {
                const Record& rec = s.lv.records[o];
                if (rec.kind != 1) return false;
                const ElementInfo& e = el.Get(rec.element);
                if (e.kind != kDeco && e.kind != kSolid) return false;
                if (e.Moves() || e.cls == "Jumper" || e.cls == "SelfRotating" || e.cls == "Dynamic") return false;
                const Rect& c = s.bounds[o];
                return c.y0 <= c.y1 && c.x1 - c.x0 <= 20.f && c.z1 - c.z0 <= 20.f;
            };
            std::vector<int> front(sc.records.begin(), sc.records.end());
            for (int depth = 0; depth < 2 && !front.empty(); ++depth) {
                std::vector<int> next;
                for (int r : front) {
                    const Rect& b = s.bounds[r];
                    if (b.y0 > b.y1) continue;
                    for (int cx = int(floorf((b.x0 - 0.5f) / 8.f)); cx <= int(floorf((b.x1 + 0.5f) / 8.f)); ++cx)
                        for (int cz = int(floorf((b.z0 - 0.5f) / 8.f)); cz <= int(floorf((b.z1 + 0.5f) / 8.f)); ++cz) {
                            auto it = s.boundsGrid.find((int64_t(cx) << 32) ^ uint32_t(cz));
                            if (it == s.boundsGrid.end()) continue;
                            for (int o : it->second) {
                                if (mine.count(o) || !scenery(o)) continue;
                                const Rect& c = s.bounds[o];
                                if (levelwalk::GapXZ(b, c) > 0.1f || std::min(b.y1, c.y1) - std::max(b.y0, c.y0) < -0.1f) continue;
                                // Only what stands on the section's own ground (its middle over a floor of
                                // the section, its foot near that floor's top): never a wall left hanging.
                                const Vec3 mid{(c.x0 + c.x1) * 0.5f, c.y0, (c.z0 + c.z1) * 0.5f};
                                bool stands = false;
                                for (int g : sc.records) {
                                    const Kind gk = el.Of(s.lv.records[g].element);
                                    if (gk != kFloor && gk != kSolid) continue;
                                    const Rect& f = s.bounds[g];
                                    if (f.y0 > f.y1 || mid.x < f.x0 || mid.x > f.x1 || mid.z < f.z0 || mid.z > f.z1) continue;
                                    if (mid.y > f.y1 - 1.5f && mid.y < f.y1 + 1.0f) { stands = true; break; }
                                }
                                if (!stands) continue;
                                mine.insert(o);
                                sc.records.push_back(o);
                                next.push_back(o);
                                ++sc.completed;
                            }
                        }
                }
                front.swap(next);
            }
        }
        for (auto& l : s.links) if (mine.count(l.first) && mine.count(l.second)) sc.links.push_back(l);
        sc.usable = SectionWalkable(sc, el, lim);
        out.push_back(std::move(sc));
    }
}

// ---- stitching -----------------------------------------------------------------------------------
// A quarter turn about y takes +z to +x, like the game turns a piece by one rotation step (BoxesAt;
// SantaLevelTool sections checks it against the original levels).
Vec3 Turn(Vec3 v, int k) {
    for (int t = 0; t < (k & 3); ++t) { const float x = v.x; v.x = v.z; v.z = -x; }
    return v;
}

struct Placed {
    const Section* sec;
    Vec3 offset;
    std::set<int> drop;   // records of the section left out (creatures and pickups in the way)
    int turn = 0;         // quarter turns about the section's entry, before the offset
    bool hop = false;     // reached from the previous section by a jump over a gap (not edge to edge)
};

// Where a point of section s lands when its source level is turned k times about its origin and moved by
// off (one pivot per source level, so sections placed alike stay one piece of that level).
Vec3 PlaceAt(const Section&, int k, Vec3 off, Vec3 v) { return Add(Turn(v, k), off); }
Record PlaceRecord(const Section& s, int k, Vec3 off, Record r) {
    r.a = PlaceAt(s, k, off, r.a);
    r.b = PlaceAt(s, k, off, r.b);
    r.rotation = uint8_t((r.rotation + k) & 3);
    return r;
}

// One box of a placed piece. Hard pieces are everything that shows (floors, walls, movers, decoration,
// the exit), by their collision boxes and their full mesh bounds; soft ones are creatures (with the
// paths they walk) and pickups, and only they give way. Pieces of one group (one placement of a source
// level) never clash with each other: that is the original layout.
struct Piece { Rect r; int slot, record; Kind kind; bool hard; bool removed = false; bool visual = false; bool route = false; int group = 0; };

// Sections of one source level placed with the same turn and offset are one piece of the original level.
int GroupOf(const std::vector<Placed>& placed, size_t slot, const Section* sec = nullptr, Vec3 off = {}, int turn = 0) {
    const Section* s = slot < placed.size() ? placed[slot].sec : sec;
    const Vec3 o = slot < placed.size() ? placed[slot].offset : off;
    const int k = slot < placed.size() ? placed[slot].turn : turn;
    for (size_t i = 0; i < placed.size() && i < slot; ++i)
        if (placed[i].sec->src == s->src && placed[i].turn == k && Dist(placed[i].offset, o) < 0.01f) return int(i);
    return int(slot);
}

constexpr float kCell = 4.f;
int64_t CellKey(int cx, int cz) { return (int64_t(cx) << 32) ^ uint32_t(cz); }

struct World {
    std::vector<Piece> pieces;
    std::unordered_map<int64_t, std::vector<int>> grid;
    void Insert(const Piece& p) {
        const int id = int(pieces.size());
        pieces.push_back(p);
        for (int cx = int(floorf(p.r.x0 / kCell)); cx <= int(floorf(p.r.x1 / kCell)); ++cx)
            for (int cz = int(floorf(p.r.z0 / kCell)); cz <= int(floorf(p.r.z1 / kCell)); ++cz)
                grid[CellKey(cx, cz)].push_back(id);
    }
    template <class F> void Near(const Rect& r, F&& f) const {
        std::vector<int> seen;
        for (int cx = int(floorf(r.x0 / kCell)); cx <= int(floorf(r.x1 / kCell)); ++cx)
            for (int cz = int(floorf(r.z0 / kCell)); cz <= int(floorf(r.z1 / kCell)); ++cz) {
                auto it = grid.find(CellKey(cx, cz));
                if (it != grid.end()) seen.insert(seen.end(), it->second.begin(), it->second.end());
            }
        std::sort(seen.begin(), seen.end());
        seen.erase(std::unique(seen.begin(), seen.end()), seen.end());
        for (int id : seen) f(id);
    }
    template <class F> void Near(const Piece& p, F&& f) const { Near(p.r, f); }
};

// Boxes that share space. Touching is fine (tiles sit edge to edge on the grid); anything deeper than
// a few centimetres is a mesh going into another one.
constexpr float kTouch = 0.03f;
bool Overlap(const Rect& a, const Rect& b) {
    return std::min(a.x1, b.x1) - std::max(a.x0, b.x0) > kTouch && std::min(a.z1, b.z1) - std::max(a.z0, b.z0) > kTouch &&
           std::min(a.y1, b.y1) - std::max(a.y0, b.y0) > kTouch;
}
bool Overlap(const Piece& a, const Piece& b) { return Overlap(a.r, b.r); }

std::vector<Piece> PiecesOf(const Section& s, int turn, Vec3 off, int slot, int group, const Elements& el) {
    std::vector<Piece> out;
    std::vector<Rect> rects;
    std::vector<int> recs = s.records;
    if (s.end) recs.push_back(s.src->nodeRecord.back());   // the exit platform
    for (int r : recs) {
        const Record rec = PlaceRecord(s, turn, off, s.src->lv.records[r]);
        const ElementInfo& e = el.Get(rec.element);
        const Kind k = e.kind;
        const Vec3 a = rec.a, b = rec.b;
        if (k == kFloor || k == kSolid || k == kDeco || k == kExit) {
            const bool route = s.route.count(r) > 0 || k == kExit;
            const int steps = e.Moves() && Dist(a, b) > 0.5f ? 1 + int(ceilf(Dist(a, b) / 3.f)) : 1;
            for (int i = 0; i < steps; ++i) {
                const Vec3 at = steps > 1 ? Lerp(a, b, float(i) / float(steps - 1)) : a;
                rects.clear();
                levelwalk::BoxesAt(e, rec, at, true, rects);
                for (const Rect& rc : rects) out.push_back({rc, slot, r, k, true, false, false, route, group});
                if (e.Phys() && e.hasVisual && !e.meshCollision) {   // the mesh may reach past its collision
                    levelwalk::ElementInfo vis = e;
                    vis.boxes.clear();
                    rects.clear();
                    levelwalk::BoxesAt(vis, rec, at, true, rects);
                    for (const Rect& rc : rects) out.push_back({rc, slot, r, k, true, false, true, route, group});
                }
            }
        } else if ((k >= kPresentA && k <= kPresentC) || k == kLife) {
            // Pickups give way to anything solid of another section (the level is topped up to 100 later).
            out.push_back({{a.x - 0.5f, a.x + 0.5f, a.z - 0.5f, a.z + 0.5f, a.y - 0.5f, a.y + 0.5f}, slot, r, k, false, false, false, false, group});
        } else if (k == kEnemy) {
            // The body, then where it walks: its waypoint path, or its run between a and b (elevators).
            std::vector<Vec3> at = {a};
            auto it = rec.path >= 0 ? s.src->paths.find(rec.path) : s.src->paths.end();
            if (it != s.src->paths.end()) {
                const auto& pts = it->second->points;
                for (size_t i = 0; i < pts.size(); ++i) {
                    const Vec3 p0 = PlaceAt(s, turn, off, pts[i]), p1 = PlaceAt(s, turn, off, pts[(i + 1) % pts.size()]);
                    const int steps = 1 + int(Dist(p0, p1) / 2.f);
                    for (int j = 0; j < steps; ++j) at.push_back(Lerp(p0, p1, float(j) / float(steps)));
                }
            } else if (Dist(a, b) > 0.5f) {
                const int steps = 1 + int(Dist(a, b) / 2.f);
                for (int j = 1; j <= steps; ++j) at.push_back(Lerp(a, b, float(j) / float(steps)));
            }
            for (const Vec3& p : at) out.push_back({{p.x - 0.8f, p.x + 0.8f, p.z - 0.8f, p.z + 0.8f, p.y, p.y + 1.8f}, slot, r, k, false, false, false, false, group});
        }
    }
    return out;
}

// Pieces of a section per turn at offset 0, made once per chapter: a placement only moves them.
struct PieceCache {
    const Elements& el;
    explicit PieceCache(const Elements& e) : el(e) {}
    std::unordered_map<const Section*, std::array<std::pair<bool, std::vector<Piece>>, 4>> m;
    const std::vector<Piece>& Base(const Section& s, int turn) {
        auto& e = m[&s][turn & 3];
        if (!e.first) { e.second = PiecesOf(s, turn, {}, 0, 0, el); e.first = true; }
        return e.second;
    }
    std::vector<Piece> At(const Section& s, int turn, Vec3 off, int slot, int group) {
        std::vector<Piece> out = Base(s, turn);
        for (Piece& p : out) { p.r = {p.r.x0 + off.x, p.r.x1 + off.x, p.r.z0 + off.z, p.r.z1 + off.z, p.r.y0 + off.y, p.r.y1 + off.y}; p.slot = slot; p.group = group; }
        return out;
    }
};

// ---- assembling a level from placed sections (also used to check the route) -----------------------
struct Assembled {
    std::vector<Record> records;
    std::vector<std::pair<int, int>> links;            // indices into records
    std::vector<int> targets;                          // checkpoints and the exit (indices)
    std::vector<std::pair<int, int>> origin;           // (slot, source record) of every record
    std::vector<int> group;                            // GroupOf its slot, per record
};

// Emits the placed sections: each one's entry checkpoint (not the first), its pieces, the exit of the
// last section if it is an end section, and (withNextCheckpoint) the checkpoint where an unfinished
// last section ends, so the route to it can be checked.
Assembled Assemble(const std::vector<Placed>& placed, bool withNextCheckpoint) {
    Assembled a;
    std::set<std::pair<int, int>> taken;   // (group, record): pieces two sections of one placement share
    std::vector<std::unordered_map<int, int>> index(placed.size());
    auto emit = [&](size_t slot, int r) -> int {
        const Placed& p = placed[slot];
        const Source& s = *p.sec->src;
        const int group = GroupOf(placed, slot);
        const auto key = std::make_pair(group, r);
        if (!taken.insert(key).second) return -1;
        a.records.push_back(PlaceRecord(*p.sec, p.turn, p.offset, s.lv.records[r]));
        a.origin.push_back({int(slot), r});
        a.group.push_back(group);
        index[slot][r] = int(a.records.size()) - 1;
        return int(a.records.size()) - 1;
    };
    for (size_t slot = 0; slot < placed.size(); ++slot) {
        const Placed& p = placed[slot];
        const Section& sec = *p.sec;
        if (slot > 0) { const int i = emit(slot, sec.src->nodeRecord[sec.index]); if (i >= 0) a.targets.push_back(i); }
        for (int r : sec.records) if (!p.drop.count(r)) emit(slot, r);
        if (sec.end) { const int i = emit(slot, sec.src->nodeRecord.back()); if (i >= 0) a.targets.push_back(i); }
        else if (withNextCheckpoint && slot + 1 == placed.size()) {
            const int i = emit(slot, sec.src->nodeRecord[sec.index + 1]);
            if (i >= 0) a.targets.push_back(i);
        }
        for (auto& [x, y] : sec.links) {
            auto ix = index[slot].find(x), iy = index[slot].find(y);
            if (ix != index[slot].end() && iy != index[slot].end()) a.links.push_back({ix->second, iy->second});
        }
    }
    return a;
}

struct RouteCheck {
    bool ok = false;
    float walked = 0;             // walking distance to the last target
    float lowest = 1e30f;         // lowest top Santa can reach
    std::vector<Vec3> standOn;    // reachable tops wide enough for a present
    std::vector<float> recDist;   // walking distance per record (-1: not reached / not standable)
    std::vector<Rect> bounds;     // per record: union of its standable boxes (y0 > y1 = none)
};

RouteCheck CheckRoute(const Assembled& a, const uint8_t* trailer, const Elements& el, const levelwalk::Limits& lim) {
    RouteCheck rc;
    Level lv;
    lv.records = a.records;
    memcpy(lv.trailer, trailer, 24);
    levelwalk::Graph g;
    const levelwalk::Limits cross = CrossLimits();
    g.Build(lv.records, el, lim, nullptr, &a.group, &cross);
    for (auto& [x, y] : a.links) g.AddLink(x, y);
    const int start = levelwalk::StartNode(g, lv);
    if (start < 0) return rc;
    const auto dist = g.Distances(start);
    rc.recDist.assign(lv.records.size(), -1.f);
    rc.bounds.assign(lv.records.size(), Rect{0, 0, 0, 0, 1, -1});
    for (int t : a.targets) {
        const int n = levelwalk::TargetNode(g, lv, el, t);
        if (n < 0 || dist[n] < 0) return rc;
        rc.walked = std::max(rc.walked, dist[n]);
    }
    for (size_t n = 0; n < g.Nodes().size(); ++n) {
        if (dist[n] < 0) continue;
        const Rect& r = g.Nodes()[n].r;
        rc.lowest = std::min(rc.lowest, r.y1);
        const int rec = g.Nodes()[n].record;
        if (rc.recDist[rec] < 0 || dist[n] < rc.recDist[rec]) rc.recDist[rec] = dist[n];
        Rect& u = rc.bounds[rec];
        if (u.y0 > u.y1) u = r;
        else { u.x0 = std::min(u.x0, r.x0); u.x1 = std::max(u.x1, r.x1); u.z0 = std::min(u.z0, r.z0); u.z1 = std::max(u.z1, r.z1); u.y0 = std::min(u.y0, r.y0); u.y1 = std::max(u.y1, r.y1); }
        const ElementInfo& e = el.Get(lv.records[g.Nodes()[n].record].element);
        if (e.kind == kFloor && !e.Moves() && r.x1 - r.x0 >= 1.5f && r.z1 - r.z0 >= 1.5f)
            rc.standOn.push_back({(r.x0 + r.x1) * 0.5f, r.y1, (r.z0 + r.z1) * 0.5f});
    }
    rc.ok = true;
    return rc;
}

// Tries to place section `c` (turned `turn` times, moved by `off`) at `slot`. Nothing that shows may
// share space with what is already placed: any such overlap rejects the placement. Only creatures (with
// their paths) and pickups give way. On success (apply) the world and the drop lists are updated.
bool TryPlace(World& w, std::vector<Placed>& placed, const Section& c, int turn, Vec3 off, int slot, PieceCache& cache, bool apply = true,
              bool hop = false) {
    const int group = GroupOf(placed, size_t(slot), &c, off, turn);
    const std::vector<Piece> mine = cache.At(c, turn, off, slot, group);
    std::set<int> dropMine;
    std::set<int> dropOld;   // piece ids in the world
    for (const Piece& p : mine) {
        if (dropMine.count(p.record)) continue;
        bool rejected = false;
        w.Near(p, [&](int id) {
            const Piece& q = w.pieces[id];
            if (rejected || dropMine.count(p.record) || q.removed || q.group == group || dropOld.count(id) || !Overlap(p, q)) return;
            const bool pickP = (p.kind >= kPresentA && p.kind <= kPresentC) || p.kind == kLife;
            const bool pickQ = (q.kind >= kPresentA && q.kind <= kPresentC) || q.kind == kLife;
            if ((pickP && !q.hard) || (pickQ && !p.hard)) return;   // pickups only mind solid things
            if (!p.hard) { dropMine.insert(p.record); return; }     // creatures and pickups give way
            if (!q.hard) { dropOld.insert(id); return; }
            rejected = true;                                        // two things that show: no placement
        });
        if (rejected) return false;
    }
    std::set<std::pair<int, int>> oldRecords;   // (slot, record)
    for (int id : dropOld) oldRecords.insert({w.pieces[id].slot, w.pieces[id].record});
    for (auto& [s, r] : oldRecords) placed[s].drop.insert(r);
    placed.push_back({&c, off, dropMine, turn, hop});
    if (!apply) return true;
    for (const Piece& p : mine) if (!dropMine.count(p.record)) w.Insert(p);
    for (auto& pc : w.pieces) if (!pc.removed && pc.slot < slot && placed[pc.slot].drop.count(pc.record)) pc.removed = true;
    return true;
}

// Stricter than Overlap, so a shift found free stays free after rounding.
constexpr float kSweepTouch = kTouch * 0.5f;

// The smallest shift >= from along dir (0 = +z, 1 = +x, 2 = -z, 3 = -x) at which no hard piece of
// `mine` shares space with a hard piece of the world (other groups), or -1 if none up to maxS. Checks
// the pieces where they would be and jumps past the furthest-reaching thing in the way each round
// (every shift before that end is blocked by it).
float FreeShift(const World& w, const std::vector<Piece>& mine, int group, int dir, float from, float maxS) {
    const bool alongX = dir & 1;
    const float sg = dir >= 2 ? -1.f : 1.f;
    float t = from;
    for (int round = 0; round < 200; ++round) {
        if (t > maxS) return -1.f;
        float next = t;
        for (const Piece& p : mine) {
            if (!p.hard) continue;
            Rect r = p.r;
            if (alongX) { r.x0 += sg * t; r.x1 += sg * t; } else { r.z0 += sg * t; r.z1 += sg * t; }
            for (int cx = int(floorf(r.x0 / kCell)); cx <= int(floorf(r.x1 / kCell)); ++cx)
                for (int cz = int(floorf(r.z0 / kCell)); cz <= int(floorf(r.z1 / kCell)); ++cz) {
                    auto it = w.grid.find(CellKey(cx, cz));
                    if (it == w.grid.end()) continue;
                    for (int id : it->second) {
                        const Piece& q = w.pieces[id];
                        if (!q.hard || q.removed || q.group == group) continue;
                        if (std::min(r.y1, q.r.y1) - std::max(r.y0, q.r.y0) <= kSweepTouch) continue;
                        if (std::min(r.x1, q.r.x1) - std::max(r.x0, q.r.x0) <= kSweepTouch) continue;
                        if (std::min(r.z1, q.r.z1) - std::max(r.z0, q.r.z0) <= kSweepTouch) continue;
                        // Blocked by q until the piece has passed it.
                        const float plo = alongX ? p.r.x0 : p.r.z0, phi = alongX ? p.r.x1 : p.r.z1;
                        const float qlo = alongX ? q.r.x0 : q.r.z0, qhi = alongX ? q.r.x1 : q.r.z1;
                        const float end = sg > 0 ? qhi - plo - kSweepTouch : phi - qlo - kSweepTouch;
                        next = std::max(next, end + 0.01f);
                    }
                }
        }
        if (next <= t) return t;
        t = next;
    }
    return -1.f;
}

Vec3 DirVec(int dir) { return dir == 0 ? Vec3{0, 0, 1} : dir == 1 ? Vec3{1, 0, 0} : dir == 2 ? Vec3{0, 0, -1} : Vec3{-1, 0, 0}; }

// The top of the ground a checkpoint at p stands on, among standable boxes (collision, not mesh bounds).
bool GroundUnder(const std::vector<Piece>& ps, Vec3 p, const Elements& el, const std::vector<const Section*>* secOfSlot, Rect& out) {
    bool found = false;
    for (const Piece& q : ps) {
        if (!q.hard || q.visual || q.removed || (q.kind != kFloor && q.kind != kSolid && q.kind != kExit)) continue;
        if (p.x < q.r.x0 - 0.3f || p.x > q.r.x1 + 0.3f || p.z < q.r.z0 - 0.3f || p.z > q.r.z1 + 0.3f) continue;
        if (q.r.y1 > p.y + 0.6f || q.r.y1 < p.y - 3.f) continue;
        if (secOfSlot && !el.Get((*secOfSlot)[q.slot]->src->lv.records[q.record].element).Standable()) continue;
        if (!found || q.r.y1 > out.y1) { out = q.r; found = true; }
    }
    return found;
}

Rect Shifted(Rect r, Vec3 d) { r.x0 += d.x; r.x1 += d.x; r.z0 += d.z; r.z1 += d.z; r.y0 += d.y; r.y1 += d.y; return r; }

constexpr float kMaxShift = 40.f;   // how far a section may be pushed away from the previous exit to fit
constexpr float kHopMax = 3.f;      // widest gap left at a join (CrossLimits allows 3.5 m)

struct Join { float score; int turn; Vec3 off; bool hop; };

// Ways to join section c at `cursor` (the previous section's exit): every turn and every direction it
// can be pushed out from the exit until it shares no space with the level so far. Its entry ground is
// brought to the height of the exit ground, and the two grounds end up either edge to edge or a short
// hop apart (most joins get a hop: two grounds of different kits never meet in one floor).
std::vector<Join> Joins(const World& w, const std::vector<Placed>& placed, const Section& c, int slot, Vec3 cursor, const Elements& el, Rng& rng,
                        PieceCache& cache, const Rect* oldGroundIn) {
    std::vector<Join> out;
    const bool haveOld = oldGroundIn != nullptr;
    const Rect oldGround = haveOld ? *oldGroundIn : Rect{};
    // The previous section continued as in its own level (same turn and offset): one piece of that level.
    const Placed& prev = placed.back();
    if (prev.sec->src == c.src && prev.sec->index + 1 == c.index) out.push_back({-1.f, prev.turn, prev.offset, false});
    const float hop = 1.0f + rng.Unit() * 1.2f;   // the gap this join aims for when it hops
    const bool flush = rng.Int(4) == 0;
    for (int turn = 0; turn < 4; ++turn) {
        Vec3 off = Sub(cursor, Turn(c.entry, turn));
        std::vector<Piece> mine = cache.At(c, turn, off, slot, slot);
        std::vector<const Section*> mineSec(size_t(slot) + 1, &c);
        Rect newGround{};
        const bool haveNew = GroundUnder(mine, cursor, el, &mineSec, newGround);
        if (haveOld && haveNew && fabsf(oldGround.y1 - newGround.y1) > 0.01f) {
            const float dy = oldGround.y1 - newGround.y1;
            off.y += dy;
            for (Piece& p : mine) { p.r.y0 += dy; p.r.y1 += dy; }
            newGround.y0 += dy; newGround.y1 += dy;
        }
        if (off.y < kLowestMove) continue;
        // Floors of this section (collision boxes), for how close they come to the level's floors.
        std::vector<Rect> floors;
        for (const Piece& p : mine)
            if (p.hard && !p.visual && (p.kind == kFloor || p.kind == kSolid || p.kind == kExit)) floors.push_back(p.r);
        // The narrowest gap between one of them, moved by d, and a floor already placed at about the same
        // height (1e9 if none within reach): where Santa crosses from the level so far to this section.
        auto contact = [&](Vec3 d) {
            float best = 1e9f;
            for (Rect r : floors) {
                r = Shifted(r, d);
                Rect reach{r.x0 - kHopMax, r.x1 + kHopMax, r.z0 - kHopMax, r.z1 + kHopMax, r.y0, r.y1};
                w.Near(reach, [&](int id) {
                    const Piece& q = w.pieces[id];
                    if (!q.hard || q.visual || q.removed || q.group == slot || (q.kind != kFloor && q.kind != kSolid && q.kind != kExit)) return;
                    if (fabsf(q.r.y1 - r.y1) > 1.2f) return;
                    best = std::min(best, levelwalk::GapXZ(q.r, r));
                });
            }
            return best;
        };
        for (int dir = 0; dir < 4; ++dir) {
            const float s0 = FreeShift(w, mine, slot, dir, 0.f, kMaxShift);
            if (s0 < 0) continue;
            const Vec3 u = DirVec(dir);
            // Pushed out until free; then, for a hop, a little further so the floors part by about `hop`.
            float s = s0;
            float gap = contact({u.x * s, 0, u.z * s});
            if (!flush && gap < hop - 0.05f) {
                const float s2 = FreeShift(w, mine, slot, dir, s + (hop - gap), kMaxShift);
                if (s2 >= 0) {
                    const float g2 = contact({u.x * s2, 0, u.z * s2});
                    if (g2 <= kHopMax) { s = s2; gap = g2; }
                }
            }
            if (gap > kHopMax) continue;
            out.push_back({s * 0.25f + rng.Unit() * 3.f, turn, Add(off, {u.x * s, 0, u.z * s}), gap > 0.3f});
        }
    }
    std::sort(out.begin(), out.end(), [](const Join& a, const Join& b) { return a.score < b.score; });
    return out;
}

bool Stitch(const std::vector<const Section*>& pool, int startLevel, Rng& rng, const Elements& el, const levelwalk::Limits& lim,
            const std::set<const Section*>& banned, const std::set<int>& bannedSources, int perSource, std::vector<Placed>& out,
            LevelReport& rep, PieceCache& cache) {
    std::vector<const Section*> starts, middles, ends;
    float avgLen = 0;
    int levels = 0;
    for (const Section* sp : pool) {
        const Section& s = *sp;
        if (s.start) {
            avgLen += s.src->length; ++levels;
            if (s.src->number == startLevel) starts.push_back(&s);
        } else (s.end ? ends : middles).push_back(&s);
    }
    if (starts.empty() || ends.empty() || !levels) return false;
    avgLen /= float(levels);
    for (int attempt = 1; attempt <= 40; ++attempt) {
        rep.attempts = attempt;
        const int count = 3 + rng.Int(3);   // 3..5 sections, like the game's levels
        out.clear();
        World w;
        Vec3 cursor;
        std::vector<std::set<const Section*>> failed(static_cast<size_t>(count));   // per slot: tried there and led nowhere
        int backtracks = 0;
        bool ok = true;
        for (int slot = 0; slot < count;) {
            const auto& choices = slot == 0 ? starts : slot == count - 1 ? ends : middles;
            // The ground the previous section ends on (its exit checkpoint stands there).
            Rect oldGround{};
            bool haveOld = false;
            if (slot > 0) {
                std::vector<const Section*> secs;
                for (auto& p : out) secs.push_back(p.sec);
                std::vector<Piece> prevPieces;
                for (const Piece& p : w.pieces) if (p.slot == slot - 1 && !p.removed) prevPieces.push_back(p);
                haveOld = GroundUnder(prevPieces, cursor, el, &secs, oldGround);
            }
            // The choices in a random order; up to 12 that pass the rules are tried.
            std::vector<const Section*> order(choices.begin(), choices.end());
            for (size_t i = order.size(); i > 1; --i) std::swap(order[i - 1], order[rng.Int(int(i))]);
            ok = false;
            int considered = 0;
            for (const Section* c : order) {
                if (ok || considered >= 12) break;
                bool used = false;
                int fromSource = 0;
                for (auto& p : out) { used |= p.sec == c; fromSource += p.sec->src == c->src; }
                if (used || banned.count(c) || failed[size_t(slot)].count(c)) continue;   // banned: used elsewhere in this chapter or the last runs
                if (slot > 0 && (fromSource >= perSource || bannedSources.count(c->src->number))) continue;   // a mix, not one level reshuffled
                if (!out.empty() && out.back().sec->src == c->src && out.back().sec->index + 1 == c->index && rng.Int(4)) continue;  // mostly new combinations
                ++considered;
                if (slot == 0) {
                    TryPlace(w, out, *c, 0, {}, 0, cache, true);
                    ok = true;
                    break;
                }
                // The first few ways to join it whose route works.
                int checks = 0;
                for (const Join& j : Joins(w, out, *c, slot, cursor, el, rng, cache, haveOld ? &oldGround : nullptr)) {
                    if (checks >= 3) break;
                    std::vector<Placed> out2 = out;
                    if (!TryPlace(w, out2, *c, j.turn, j.off, slot, cache, false, j.hop)) continue;
                    ++checks;
                    ++rep.routeChecks;
                    const RouteCheck rc = CheckRoute(Assemble(out2, true), out2.front().sec->src->lv.trailer, el, lim);
                    if (!rc.ok) { ++rep.routeRejects; continue; }
                    TryPlace(w, out, *c, j.turn, j.off, slot, cache, true, j.hop);   // the same decision, now applied
                    ok = true;
                    break;
                }
            }
            if (ok) {
                const Placed& p = out.back();
                cursor = PlaceAt(*p.sec, p.turn, p.offset, p.sec->exit);
                ++slot;
                continue;
            }
            // Nothing fits after the last section: take that one back and try another in its place (a few
            // times per attempt), instead of starting the whole level again.
            if (slot < 2 || backtracks >= 4) break;
            ++backtracks;
            failed[size_t(slot - 1)].insert(out.back().sec);
            failed[size_t(slot)].clear();
            out.pop_back();
            --slot;
            // The rest placed again the same way (creatures and pickups that gave way to the section taken
            // back come back).
            std::vector<Placed> again;
            World w2;
            for (size_t i = 0; i < out.size(); ++i) TryPlace(w2, again, *out[i].sec, out[i].turn, out[i].offset, int(i), cache, true, out[i].hop);
            out.swap(again);
            w = std::move(w2);
            const Placed& p = out.back();
            cursor = PlaceAt(*p.sec, p.turn, p.offset, p.sec->exit);
        }
        float length = 0;
        for (auto& p : out) length += p.sec->length;
        if (ok && int(out.size()) == count && length > avgLen * 0.7f && length < avgLen * 1.5f) return true;
    }
    return false;
}

// ---- building the level --------------------------------------------------------------------------
bool Build(const std::vector<Placed>& placed, const Elements& el, const levelwalk::Limits& lim, Rng& rng, int number,
           const std::unordered_map<uint32_t, SignAim>& signs, const tiles::Kits& kits, const std::map<int, Source>& all,
           Chapter& ch, LevelReport& rep) {
    const Source& first = *placed.front().sec->src;
    Assembled a = Assemble(placed, false);
    const RouteCheck route = CheckRoute(a, first.lv.trailer, el, lim);
    rep.routeOk = route.ok;
    if (!route.ok) return false;
    rep.walked = route.walked;

    Level lv;
    lv.version = 3;
    memcpy(lv.trailer, first.lv.trailer, 24);
    Lightmap lm;
    std::map<std::string, uint32_t> pageIndex;
    int32_t nextPath = 0;
    float timeSum = 0;
    std::vector<size_t> presents[3];
    std::vector<size_t> lives;
    std::vector<Vec3> joins;   // checkpoints and exit: where one section's route meets another's
    for (int t : a.targets) joins.push_back(a.records[t].a);

    for (size_t i = 0; i < a.records.size(); ++i) {
        const auto [slot, r] = a.origin[i];
        const Placed& p = placed[slot];
        const Source& s = *p.sec->src;
        Record rec = a.records[i];
        // Arrow signs point where the route went in their own level. Where the sign's arrow matched that
        // route (so its meaning is known), it is turned to where the route goes here; a sign of unknown
        // meaning near a join, where the next stretch is from another level, is left out.
        if (IsArrowSign(el.Get(rec.element).name)) {
            auto sa = signs.find(rec.element);
            const bool known = sa != signs.end() && sa->second.total > 0 && sa->second.agree * 10 >= sa->second.total * 6;
            const int designed = known ? (sa->second.offset + sa->second.sign * s.lv.records[r].rotation) & 3 : -1;
            const bool trusted = known && RouteDirection(s.lv.records[r].a, s.bounds, s.recDist) == designed;
            bool nearJoin = false;
            for (const Vec3& j : joins) nearJoin |= DistXZ(j, rec.a) < 15.f && fabsf(j.y - rec.a.y) < 8.f;
            if (trusted) {
                const int here = RouteDirection(rec.a, route.bounds, route.recDist);
                const int designedHere = (designed + p.turn) & 3;   // the whole section turned with it
                if (here >= 0 && here != designedHere) {
                    rec.rotation = uint8_t(((here - sa->second.offset) * sa->second.sign) & 3);
                    ++rep.signsTurned;
                } else if (here < 0 && nearJoin) { ++rep.signsDropped; continue; }
            } else if (nearJoin) { ++rep.signsDropped; continue; }
        }
        if (rec.path >= 0) {
            auto it = s.paths.find(rec.path);
            if (it == s.paths.end()) { rec.path = -1; }
            else {
                Path w;
                w.id = nextPath++;
                for (auto& v : it->second->points) w.points.push_back(PlaceAt(*p.sec, p.turn, p.offset, v));
                lv.paths.push_back(std::move(w));
                rec.path = lv.paths.back().id;
            }
        }
        const Kind k = el.Of(rec.element);
        const size_t at = lv.records.size();
        if (k >= kPresentA && k <= kPresentC) presents[k - kPresentA].push_back(at);
        if (k == kLife) lives.push_back(at);
        if (k == kEnemy) ++rep.enemies;
        for (int e : s.light[r]) {
            LightEntry le = s.lm.entries[e];
            le.record = uint32_t(at);
            const std::string& page = s.lm.pages[le.page];
            auto [pit, fresh] = pageIndex.insert({page, uint32_t(lm.pages.size())});
            if (fresh) lm.pages.push_back(page);
            le.page = pit->second;
            lm.entries.push_back(le);
        }
        lv.records.push_back(rec);
        rep.slotOf.push_back(uint8_t(slot));
        rep.origin.push_back({s.number, r});
    }
    // Cut ground (v9): a floor tile that lost a neighbour it had in its own level, on one of its open
    // sides, becomes the member of its kit that is closed there (tiles.hpp). It takes a donor's lighting:
    // the same element as placed in an original level, which the relighter then bakes into this level.
    if (!kits.tile.empty()) {
        tiles::Occupancy occ;
        occ.Build(lv, el);
        for (size_t i = 0; i < lv.records.size(); ++i) {
            Record& rec = lv.records[i];
            const auto [n, r] = rep.origin[i];
            auto t = kits.tile.find(rec.element);
            auto had = kits.localNeighbours.find(n);
            static const bool dbg = getenv("SCIT_TILES_LOG") != nullptr;
            if (dbg && r >= 0 && rec.kind == 1 && t == kits.tile.end() && el.Get(rec.element).cls == "Rectform")
                fprintf(stderr, "tiles %d #%zu %s: not a kit tile\n", number, i, el.Get(rec.element).name.c_str());
            if (r < 0 || rec.kind != 1 || t == kits.tile.end() || had == kits.localNeighbours.end() || size_t(r) >= had->second.size()) continue;
            const uint8_t now = tiles::ToLocal(occ.WorldNeighbours(lv, i), rec.rotation);
            const uint8_t lost = uint8_t(t->second.mask & had->second[size_t(r)] & ~now);
            if (!lost) continue;
            const uint8_t want = tiles::ToWorld(uint8_t(t->second.mask & ~lost), rec.rotation);
            uint32_t to = 0;
            int turns = 0;
            if (dbg) fprintf(stderr, "tiles %d #%zu %s mask %x had %x now %x lost %x\n", number, i, el.Get(rec.element).name.c_str(), t->second.mask, had->second[size_t(r)], now, lost);
            if (!kits.Replacement(rec.element, want, el, to, turns)) { ++rep.edgesOpen; continue; }
            const auto [dn, dr] = kits.donor.at(to);
            const Source& d = all.at(dn);
            rec.element = to;
            rec.rotation = uint8_t(turns);
            lm.entries.erase(std::remove_if(lm.entries.begin(), lm.entries.end(), [&](const LightEntry& e) { return e.record == i; }),
                             lm.entries.end());
            for (int e : d.light[size_t(dr)]) {
                LightEntry le = d.lm.entries[size_t(e)];
                le.record = uint32_t(i);
                const std::string& page = d.lm.pages[le.page];
                auto [pit, fresh] = pageIndex.insert({page, uint32_t(lm.pages.size())});
                if (fresh) lm.pages.push_back(page);
                le.page = pit->second;
                lm.entries.push_back(le);
            }
            if (dbg) fprintf(stderr, "tiles %d #%zu swapped to %s r%d at %.1f %.1f %.1f (donor %d #%d)\n", number, i, el.Get(to).name.c_str(), turns,
                             double(rec.a.x), double(rec.a.y), double(rec.a.z), dn, dr);
            rep.origin[i] = {dn, dr};
            ++rep.tilesSwapped;
        }
    }
    for (size_t slot = 0; slot < placed.size(); ++slot) {
        const Placed& p = placed[slot];
        const Section& sec = *p.sec;
        rep.dropped += int(p.drop.size());
        for (int r : p.drop) {
            const ElementInfo& e = el.Get(sec.src->lv.records[r].element);
            if (e.kind == kEnemy) ++rep.droppedCreatures;
            else if (e.Phys()) ++rep.droppedSolid;
        }
        timeSum += sec.src->length > 0 ? float(sec.src->time) * sec.length / sec.src->length : 0;
        char name[32];
        snprintf(name, sizeof name, "%03d s%d", sec.src->number, sec.index);
        rep.sections.push_back(name);
        rep.offsetY.push_back(p.offset.y);
        rep.turns.push_back(p.turn);
        rep.hops += p.hop;
        rep.length += sec.length;
    }
    // Audit: nothing that shows shares space with a piece of another placement (TryPlace's rule, checked
    // again on the finished level).
    {
        World w;
        for (size_t slot = 0; slot < placed.size(); ++slot) {
            const Placed& p = placed[slot];
            for (const Piece& pc : PiecesOf(*p.sec, p.turn, p.offset, int(slot), GroupOf(placed, slot), el)) {
                if (!pc.hard || p.drop.count(pc.record)) continue;
                w.Near(pc, [&](int id) {
                    const Piece& q = w.pieces[id];
                    if (q.group != pc.group && Overlap(pc, q)) ++rep.overlaps;
                });
                w.Insert(pc);
            }
        }
    }

    // 60 purple, 30 yellow, 10 colored (the extra-life sets): surplus moves down to the commoner kind.
    const size_t target[3] = {60, 30, 10};
    std::vector<size_t> drop;
    for (int t = 0; t < 3; ++t) for (size_t i = presents[t].size(); i > 1; --i) std::swap(presents[t][i - 1], presents[t][rng.Int(int(i))]);
    for (int t = 2; t >= 0; --t) {
        while (presents[t].size() > target[t]) {
            const size_t r = presents[t].back();
            presents[t].pop_back();
            int to = -1;
            for (int u = t - 1; u >= 0 && to < 0; --u) if (presents[u].size() < target[u]) to = u;
            if (to < 0) { drop.push_back(r); continue; }
            lv.records[r].element = el.presentId[to];
            presents[to].push_back(r);
        }
    }
    // Short of 100: new presents 1 m above floors Santa can reach that have none near them (rarest first).
    for (int t = 2; t >= 0; --t) {
        int guard = 0;
        while (presents[t].size() < target[t] && !route.standOn.empty() && guard++ < 4000) {
            const Vec3 f = route.standOn[rng.Int(int(route.standOn.size()))];
            const Vec3 at = {f.x, f.y + 1.f, f.z};
            bool crowded = false;
            for (int u = 0; u < 3 && !crowded; ++u)
                for (size_t r : presents[u]) if (Dist(lv.records[r].a, at) < 3.f) { crowded = true; break; }
            if (crowded) continue;
            Record p;
            p.element = el.presentId[t];
            p.a = p.b = at;
            presents[t].push_back(lv.records.size());
            lv.records.push_back(p);
            rep.slotOf.push_back(rep.slotOf.empty() ? 0 : rep.slotOf.back());
            rep.origin.push_back({0, -1});
            ++rep.added;
        }
    }
    for (size_t i = lives.size(); i > 1; --i) std::swap(lives[i - 1], lives[rng.Int(int(i))]);
    for (size_t i = 2; i < lives.size(); ++i) drop.push_back(lives[i]);

    // Record order: everything else first, then the RandomRotation pieces in the order of the game's
    // rolls (see LoadSource), so each meets the roll its lighting was baked with. A roll nobody wants
    // goes to a hidden filler piece far below the level (no lighting, never seen).
    std::map<int, const Source*> byNumber;
    for (auto& p : placed) byNumber[p.sec->src->number] = p.sec->src;
    std::sort(drop.begin(), drop.end());
    std::vector<int> order;            // old index per new position, -1 = filler
    std::vector<size_t> rolled;
    std::vector<int> want;
    for (size_t i = 0, d = 0; i < lv.records.size(); ++i) {
        if (d < drop.size() && drop[d] == i) { ++d; continue; }
        if (el.Get(lv.records[i].element).randomRotation) {
            rolled.push_back(i);
            const auto [n, r] = rep.origin[i];
            auto it = byNumber.find(n);
            // A turned section turns its rolled pieces too: they need the baked roll plus the turn.
            const int baked = r >= 0 && it != byNumber.end() ? it->second->bakedRotation[r] : -1;
            want.push_back(baked < 0 ? -1 : (baked + placed[rep.slotOf[i]].turn) & 3);
        } else order.push_back(int(i));
    }
    uint32_t fillerId = 0;
    for (auto& [id, e] : el.info) if (e.randomRotation && e.kind == kDeco && !e.Phys()) { fillerId = id; break; }
    {
        std::mt19937 mt(0xDEADBEAFu);
        std::vector<char> used(rolled.size(), 0);
        size_t left = rolled.size();
        for (int guard = 0; left > 0 && guard < 4000; ++guard) {
            const int roll = int(mt() & 3);
            size_t pick = SIZE_MAX;
            for (size_t j = 0; j < rolled.size() && pick == SIZE_MAX; ++j) if (!used[j] && want[j] == roll) pick = j;
            for (size_t j = 0; j < rolled.size() && pick == SIZE_MAX; ++j) if (!used[j] && want[j] < 0) pick = j;
            if (pick == SIZE_MAX && !fillerId) for (size_t j = 0; j < rolled.size(); ++j) if (!used[j]) { pick = j; ++rep.rotationMisses; break; }
            if (pick == SIZE_MAX) { order.push_back(-1); ++rep.fillers; continue; }
            used[pick] = 1;
            --left;
            order.push_back(int(rolled[pick]));
        }
        for (size_t j = 0; j < rolled.size(); ++j) if (!used[j]) { order.push_back(int(rolled[j])); ++rep.rotationMisses; }
        rep.rotationPieces = int(rolled.size());
    }
    {
        std::vector<int> newIndex(lv.records.size(), -1);
        std::vector<Record> recs;
        std::vector<uint8_t> slots;
        std::vector<std::pair<int, int>> origins;
        for (int o : order) {
            if (o < 0) {
                Record f;
                f.element = fillerId;
                f.a = f.b = {0.f, -2000.f, 0.f};
                recs.push_back(f);
                slots.push_back(0);
                origins.push_back({0, -1});
                continue;
            }
            newIndex[o] = int(recs.size());
            recs.push_back(lv.records[o]);
            slots.push_back(rep.slotOf[o]);
            origins.push_back(rep.origin[o]);
        }
        lv.records.swap(recs);
        rep.slotOf.swap(slots);
        rep.origin.swap(origins);
        std::vector<LightEntry> le;
        for (auto e : lm.entries) if (newIndex[e.record] >= 0) { e.record = uint32_t(newIndex[e.record]); le.push_back(e); }
        std::stable_sort(le.begin(), le.end(), [](const LightEntry& x, const LightEntry& y) { return x.record < y.record; });
        lm.entries.swap(le);
    }
    // The record's id field is its lightmap id: the game keeps it in the piece (+0x78, where the .lmd
    // loader also writes) and the original levels hold the record's own position for every lit piece
    // and -1 for the rest. Anything else makes pieces read another piece's lighting.
    std::vector<char> lit(lv.records.size(), 0);
    for (auto& e : lm.entries) if (e.record < lit.size()) lit[e.record] = 1;
    for (size_t i = 0; i < lv.records.size(); ++i) lv.records[i].index = lit[i] ? int32_t(i) : -1;
    for (auto& r : lv.records) {
        const Kind k = el.Of(r.element);
        rep.presents += k >= kPresentA && k <= kPresentC;
        rep.checkpoints += k == kSave;
    }
    rep.records = int(lv.records.size());

    // Time: the sources' times in proportion to the walked stretch of each, with 15% to spare.
    uint32_t time = uint32_t(ceilf(timeSum * 1.15f / 30.f) * 30.f);
    time = std::clamp<uint32_t>(time, 300, 900);
    memcpy(lv.trailer + 4, &time, 4);
    rep.time = int(time);

    // Level settings from the first source. The fall-death height always sits 5 m below the lowest
    // ground Santa can reach (the key is added when the source has none: its default may be higher
    // than a section placed lower than the start).
    std::string txt = first.txt;
    static const std::regex dz(R"(LevelDeadZoneHeightStart\s+(-?[0-9.]+))");
    std::smatch m;
    float deadZone = route.lowest - 5.f;
    char buf[64];
    if (std::regex_search(txt, m, dz)) {
        deadZone = std::min(std::stof(m[1]), deadZone);
        snprintf(buf, sizeof buf, "LevelDeadZoneHeightStart %.1f", deadZone);
        txt = m.prefix().str() + buf + m.suffix().str();
    } else {
        snprintf(buf, sizeof buf, "\r\nLevelDeadZoneHeightStart %.1f\r\n", deadZone);
        txt += buf;
    }
    rep.deadZone = deadZone;

    // Height fog (environment_01.txt: FogHeightRanges -15 18, black): every section was lit and fogged
    // for the height it has in its own level. The band moves down with the section moved down the most,
    // so none is darker than designed (sections moved up only lose some fog). The snow field follows.
    float lowestMove = 0.f;
    for (auto& p : placed) lowestMove = std::min(lowestMove, p.offset.y);
    rep.fogShift = lowestMove;
    if (lowestMove < -0.25f) {
        auto setKey = [&](const char* key, const std::string& value) {
            const std::regex re(std::string(key) + R"([ \t]+[^\r\n]*)");
            const std::string line = std::string(key) + "\t" + value;
            if (std::regex_search(txt, m, re)) txt = m.prefix().str() + line + m.suffix().str();
            else txt += "\r\n" + line + "\r\n";
        };
        float snow = 0.f;
        static const std::regex snowRe(R"(SnowFieldLowerYLimit\s+(-?[0-9.]+))");
        if (std::regex_search(txt, m, snowRe)) snow = std::stof(m[1]);
        snprintf(buf, sizeof buf, "%.1f  %.1f", -15.f + lowestMove, 18.f + lowestMove);
        setKey("FogHeightRanges", buf);
        snprintf(buf, sizeof buf, "%.1f", snow + lowestMove);
        setKey("SnowFieldLowerYLimit", buf);
    }

    rep.lightPages = int(lm.pages.size());
    // (v9: no page limit here - scit::random::Relighter repacks every level onto pages of its own.)
    // Lightmap pages under this level's own number (that is what the game loads).
    for (size_t i = 0; i < lm.pages.size(); ++i) {
        char name[32];
        snprintf(name, sizeof name, "lmaps_%03d_%02zu", number, i);
        ch.textures.push_back({"textures/" + std::string(name) + ".dds", "textures/" + lm.pages[i] + ".dds"});
        lm.pages[i] = name;
    }

    // Orphan shadows: a lit piece keeps the shadows baked in its source level. Where something that
    // stood above it there (a wall, house, tree, a higher floor) is not in this level - cut off with
    // another section or left out for an overlap - that shadow has nothing to come from: those pieces'
    // lightmaps get their dark parts lifted to their lit level (LiftShadows).
    {
        std::map<int, const Source*> srcOf;
        for (auto& p : placed) srcOf[p.sec->src->number] = p.sec->src;
        auto key = [&](int n, int r, int group) {   // a piece of one placement (group) of source level n
            return std::make_tuple(n, r, group, 0, 0);
        };
        std::set<std::tuple<int, int, int, int, int>> present;
        for (size_t i = 0; i < lv.records.size(); ++i)
            if (rep.origin[i].second >= 0) present.insert(key(rep.origin[i].first, rep.origin[i].second, GroupOf(placed, rep.slotOf[i])));
        std::vector<char> lift(lv.records.size(), 0);
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const auto [n, r] = rep.origin[i];
            if (r < 0 || !srcOf.count(n)) continue;   // (swapped tiles' donors come from other levels)
            const Source& s = *srcOf[n];
            const Kind k = el.Of(s.lv.records[r].element);
            if (s.light[r].empty() || (k != kFloor && k != kSolid && k != kDeco && k != kExit)) continue;
            const Rect& me = s.bounds[r];
            if (me.y0 > me.y1) continue;
            const int off = GroupOf(placed, rep.slotOf[i]);
            constexpr float kReach = 10.f;   // longest baked shadow looked for
            std::set<int> seen;
            for (int cx = int(floorf((me.x0 - kReach) / 8.f)); cx <= int(floorf((me.x1 + kReach) / 8.f)) && !lift[i]; ++cx)
                for (int cz = int(floorf((me.z0 - kReach) / 8.f)); cz <= int(floorf((me.z1 + kReach) / 8.f)) && !lift[i]; ++cz) {
                    auto it = s.boundsGrid.find((int64_t(cx) << 32) ^ uint32_t(cz));
                    if (it == s.boundsGrid.end()) continue;
                    for (int c : it->second) {
                        if (c == r || !seen.insert(c).second) continue;
                        const Rect& o = s.bounds[c];
                        const float above = o.y1 - me.y1;
                        if (above < 0.3f) continue;   // only what reaches above the piece casts onto it
                        if (levelwalk::GapXZ(me, o) > std::min(kReach, 0.5f + above * 1.2f)) continue;
                        if (present.count(key(n, c, off))) continue;
                        lift[i] = 1;
                        break;
                    }
                }
        }
        for (auto& e : lm.entries) {
            if (e.record >= lift.size() || !lift[e.record]) continue;
            Lift l;
            l.x = e.x; l.y = e.y; l.w = e.w; l.h = e.h;
            l.floor = uint8_t(std::min(255, Brightness(rep.origin[e.record].first) * 3 * 9 / 10));
            ch.lifts["textures/" + lm.pages[e.page] + ".dds"].push_back(l);
        }
        for (char c : lift) rep.lifted += c;
    }

    char base[32];
    snprintf(base, sizeof base, "levels/%03d", number);
    ch.files[std::string(base) + ".dat"] = Pack(lv);
    ch.files[std::string(base) + ".lmd"] = WriteLightmap(lm);
    ch.files[std::string(base) + ".txt"] = txt;
    rep.number = number;
    return true;
}

}  // namespace

struct Library::Impl {
    Elements el;
    levelwalk::Limits lim;
    std::map<int, Source> sources;   // 101..504; std::map keeps them in place (sections point at them)
    std::map<int, std::vector<Section>> sections;   // per source level
    std::unordered_map<uint32_t, SignAim> signs;    // arrow signs: how their rotation maps to a direction
    tiles::Kits kits;                               // floor tile kits (v9 cut-edge closing)
    std::string signReport;
};

bool Library::Load(const ReadFn& read, std::string& err) {
    const auto t0 = std::chrono::steady_clock::now();
    auto impl = std::make_shared<Impl>();
    std::string elementsText, physicsText;
    if (!read("settings/elements.txt", elementsText)) { err = "settings/elements.txt missing"; return false; }
    read("settings/physics.txt", physicsText);
    impl->el = levelwalk::LoadElements(elementsText, physicsText, read);
    impl->lim = levelwalk::DefaultLimits();
    for (int c = 1; c <= 5; ++c)
        for (int i = 1; i <= 4; ++i)
            if (!LoadSource(read, impl->el, impl->lim, c * 100 + i, impl->sources[c * 100 + i], err)) return false;
    for (auto& [n, s] : impl->sources) CutSections(s, impl->el, impl->lim, impl->sections[n]);
    {
        std::map<int, const Level*> levels;
        for (auto& [n, s] : impl->sources) levels[n] = &s.lv;
        auto lit = [&](int n, int r) { const Source& s = impl->sources.at(n); return size_t(r) < s.light.size() && !s.light[size_t(r)].empty(); };
        impl->kits.Learn(levels, impl->el, lit);
    }
    // Arrow signs: which rotation points which way. For every sign in the originals, the route's
    // direction at it against its rotation, under both turning senses; the best fit per sign type.
    {
        std::unordered_map<uint32_t, std::array<std::array<int, 4>, 2>> votes;   // value-initialised to 0
        for (auto& [n, s] : impl->sources)
            for (size_t i = 0; i < s.lv.records.size(); ++i) {
                const Record& r = s.lv.records[i];
                if (r.kind != 1 || !IsArrowSign(impl->el.Get(r.element).name)) continue;
                const int d = RouteDirection(r.a, s.bounds, s.recDist);
                if (d < 0) continue;
                auto& v = votes[r.element];
                ++v[0][(d - r.rotation) & 3];   // d = offset + r
                ++v[1][(d + r.rotation) & 3];   // d = offset - r
            }
        char buf[160];
        for (auto& [id, v] : votes) {
            SignAim a;
            for (int sg = 0; sg < 2; ++sg)
                for (int o = 0; o < 4; ++o)
                    if (v[sg][o] > a.agree) { a.agree = v[sg][o]; a.sign = sg ? -1 : 1; a.offset = o; }
            for (int o = 0; o < 4; ++o) a.total += v[0][o];
            impl->signs[id] = a;
            snprintf(buf, sizeof buf, "%s: direction = %d %c rotation, %d of %d signs agree\n", impl->el.Get(id).name.c_str(), a.offset,
                     a.sign > 0 ? '+' : '-', a.agree, a.total);
            impl->signReport += buf;
        }
    }
    impl_ = std::move(impl);
    loadMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

bool BuildChapter(const ReadFn& read, uint32_t seed, Chapter& out, std::string& err) {
    Library lib;
    return lib.Load(read, err) && BuildChapter(lib, seed, out, err);
}

bool BuildChapter(const Library& lib, uint32_t seed, Chapter& out, std::string& err, const std::set<std::string>* avoid) {
    if (!lib.Loaded()) { err = "source levels not loaded"; return false; }
    const Elements& el = lib.impl_->el;
    const levelwalk::Limits lim = lib.impl_->lim;
    const auto t0 = std::chrono::steady_clock::now();
    Rng rng(seed);
    out = {};
    out.seed = seed;
    out.sourceMs = lib.loadMs;
    auto chapterSources = [&](int c) {
        std::vector<const Source*> v;
        for (int i = 1; i <= 4; ++i) v.push_back(&lib.impl_->sources.at(c * 100 + i));
        return v;
    };
    // Variety: a section is used once per chapter, and sections of the last runs (`avoid`, "102 s2")
    // wait their turn; both rules give way when no level can be made without them.
    std::set<const Section*> usedHere, recent;
    std::map<int, int> levelsWith;   // source level -> how many levels of this chapter use it
    PieceCache cache(el);
    if (avoid)
        for (auto& [n, secs] : lib.impl_->sections)
            for (const Section& sec : secs) {
                char name[32];
                snprintf(name, sizeof name, "%03d s%d", n, sec.index);
                if (avoid->count(name)) recent.insert(&sec);
            }

    for (int lvl = 1; lvl <= 4; ++lvl) {
        // A new mix of styles every run: two or three chapters per level, centred on a chapter that
        // rises with the level (1, 2.3, 3.7, 5), so the difficulty still climbs.
        const float centre = 1.f + (lvl - 1) * 4.f / 3.f;
        LevelReport rep;
        bool done = false;
        for (int round = 0; round < 12 && !done; ++round) {
            std::set<const Section*> banned;
            if (round < 6) banned = usedHere;
            if (round < 3) banned.insert(recent.begin(), recent.end());
            // A level is a mix: at most two sections of one source level, and a source level shows up in
            // at most two of the four levels (both rules ease off when nothing fits).
            std::set<int> bannedSources;
            if (round < 8) for (auto& [n, c] : levelsWith) if (c >= 2) bannedSources.insert(n);
            const int perSource = round < 9 ? 2 : 3;
            std::vector<int> pick;
            const int want = 2 + rng.Int(2);
            for (int guard = 0; int(pick.size()) < want && guard < 200; ++guard) {
                const int c = std::clamp(int(lroundf(centre + (rng.Unit() - 0.5f) * 3.2f)), 1, 5);
                if (std::find(pick.begin(), pick.end(), c) == pick.end()) pick.push_back(c);
            }
            // The start sets the sky and the level settings: a level of the chapter nearest the centre.
            int lead = pick.front();
            for (int c : pick) if (fabsf(c - centre) < fabsf(lead - centre)) lead = c;
            const int startLevel = lead * 100 + 1 + rng.Int(4);
            // Any levels of the picked chapters mix (v9): every level gets lighting of its own (relight.hpp),
            // and the game's bake is the same strength in all 20 levels (scit_level_tool bakegate: fully open
            // texels 0.92-0.94 everywhere), so the old rule (only levels of similar brightness) is gone.
            std::vector<const Section*> pool;
            std::vector<int> used;
            for (int c : pick)
                for (const Source* s : chapterSources(c)) {
                    for (const Section& sec : lib.impl_->sections.at(s->number)) if (sec.usable) pool.push_back(&sec);
                    used.push_back(s->number);
                }
            rep = {};
            for (int c : pick) rep.chapters.push_back(c);
            rep.sourceLevels = used;
            std::vector<Placed> placed;
            if (!Stitch(pool, startLevel, rng, el, lim, banned, bannedSources, perSource, placed, rep, cache)) continue;
            if (Build(placed, el, lim, rng, 600 + lvl, lib.impl_->signs, lib.impl_->kits, lib.impl_->sources, out, rep)) {
                done = true;
                std::set<int> srcs;
                for (auto& p : placed) { usedHere.insert(p.sec); srcs.insert(p.sec->src->number); }
                for (int n : srcs) ++levelsWith[n];
            }
        }
        if (!done) { err = "no level that passes the route check for level " + std::to_string(lvl); return false; }
        out.levels.push_back(rep);
    }
    out.buildMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

bool ExitStand(const Library& lib, const std::string& dat, float out[3]) {
    if (!lib.Loaded()) return false;
    Level lv;
    std::string raw, err;
    if (!Unpack(dat, raw, &lv, err)) return false;
    const Elements& el = lib.impl_->el;
    for (const Record& r : lv.records) {
        if (r.kind != 1 || el.Of(r.element) != kExit) continue;
        std::vector<Rect> rects;
        levelwalk::BoxesAt(el.Get(r.element), r, r.a, false, rects);
        float top = rects.empty() ? r.a.y : rects.front().y1;
        for (const Rect& rc : rects) top = std::max(top, rc.y1);
        out[0] = r.a.x; out[1] = top; out[2] = r.a.z;
        return true;
    }
    return false;
}

std::string Describe(const Chapter& c) {
    std::string s;
    char buf[1024];
    snprintf(buf, sizeof buf, "seed %08X (built in %.0f ms; source levels analysed in %.0f ms)\n", c.seed, c.buildMs, c.sourceMs);
    s += buf;
    for (auto& l : c.levels) {
        std::string secs, chs, srcs;
        for (size_t i = 0; i < l.sections.size(); ++i) {
            char h[24] = "";
            const int t = i < l.turns.size() ? l.turns[i] : 0;
            if (i < l.offsetY.size() && fabsf(l.offsetY[i]) >= 0.5f) snprintf(h, sizeof h, "%s (%+.0f m)", t ? (t == 1 ? " r90" : t == 2 ? " r180" : " r270") : "", l.offsetY[i]);
            else if (t) snprintf(h, sizeof h, " r%d", t * 90);
            secs += (secs.empty() ? "" : " + ") + l.sections[i] + h;
        }
        for (int x : l.chapters) chs += (chs.empty() ? "" : "/") + std::to_string(x);
        for (int x : l.sourceLevels) srcs += (srcs.empty() ? "" : ",") + std::to_string(x);
        snprintf(buf, sizeof buf,
                 "%d: chapters %s (levels %s): %s | %d hops, %d overlaps | route ok, %.0f m walked, time %d s, fall below %.1f, fog %+.0f m | %d presents (%d added), "
                 "%d checkpoints, %d creatures, %d pieces (%d left out), %d light pages (%d pieces with orphan shadows lifted), signs %d turned / %d left out, %d/%d rolled rotations unmatched (%d fillers), %d cut-edge tiles swapped (%d edges open) | "
                 "%d tries, %d route checks (%d failed)\n",
                 l.number, chs.c_str(), srcs.c_str(), secs.c_str(), l.hops, l.overlaps, l.walked, l.time, l.deadZone, l.fogShift, l.presents, l.added, l.checkpoints,
                 l.enemies, l.records, l.dropped, l.lightPages, l.lifted, l.signsTurned, l.signsDropped, l.rotationMisses, l.rotationPieces, l.fillers, l.tilesSwapped, l.edgesOpen, l.attempts, l.routeChecks,
                 l.routeRejects);
        s += buf;
    }
    return s;
}

}  // namespace levelgen

namespace levelgen {
// Every section on its own (its pieces at their source positions, its learned links): can Santa walk
// from its entry checkpoint to its exit? One line per section that cannot; SantaLevelTool sections.
std::string CheckSections(const Library& lib, int* bad) {
    std::string out;
    int fails = 0;
    if (!lib.Loaded()) return "not loaded\n";
    for (auto& [n, secs] : lib.impl_->sections) {
        for (const Section& sec : secs) {
            char buf[200];
            snprintf(buf, sizeof buf, "%d s%d: %zu pieces (%zu on the route), %zu links, %.0f m: %s\n", n, sec.index, sec.records.size(),
                     sec.route.size(), sec.links.size(), sec.length, sec.usable ? "ok" : "NOT WALKABLE (never used)");
            out += buf;
            fails += !sec.usable;
        }
    }
    if (bad) *bad = fails;
    return out;
}

// Facts about the source levels the generator relies on (SantaLevelTool sections):
//  - which way a quarter turn turns a piece: pieces of one original level hardly ever cut into each
//    other, so the turning sense that makes the fewest such overlaps between off-centre boxes is right;
//  - pieces bigger than 40 m (backdrops), and how many show-pieces touch a section without being in it.
std::string AuditSources(const Library& lib) {
    if (!lib.Loaded()) return "not loaded\n";
    const Elements& el = lib.impl_->el;
    std::string out;
    char buf[256];
    long long overlapA = 0, overlapB = 0, tested = 0;
    for (auto& [n, s] : lib.impl_->sources) {
        struct B { Rect r; size_t rec; bool odd; };
        std::vector<B> boxes;
        for (size_t i = 0; i < s.lv.records.size(); ++i) {
            const Record& r = s.lv.records[i];
            if (r.kind != 1) continue;
            const ElementInfo& e = el.Get(r.element);
            if (e.kind != kFloor && e.kind != kSolid) continue;
            for (const levelwalk::Box& b : e.boxes) {
                if (fabsf(b.ox) < 0.2f && fabsf(b.oz) < 0.2f) continue;   // centred: same either way
                for (int sense = 0; sense < 2; ++sense) {
                    float ox = b.ox, oz = b.oz, hx = b.hx, hz = b.hz;
                    for (int t = 0; t < (r.rotation & 3); ++t) {
                        const float x = ox;
                        if (sense == 0) { ox = oz; oz = -x; } else { ox = -oz; oz = x; }
                        std::swap(hx, hz);
                    }
                    boxes.push_back({{r.a.x + ox - hx, r.a.x + ox + hx, r.a.z + oz - hz, r.a.z + oz + hz, r.a.y + b.y0, r.a.y + b.y1},
                                     i * 2 + size_t(sense), (r.rotation & 1) != 0});
                }
            }
        }
        // Against every other piece's boxes (centred ones count too).
        for (size_t i = 0; i < s.lv.records.size(); ++i) {
            const Record& r = s.lv.records[i];
            if (r.kind != 1) continue;
            const ElementInfo& e = el.Get(r.element);
            if (e.kind != kFloor && e.kind != kSolid) continue;
            std::vector<Rect> mine;
            levelwalk::BoxesAt(e, r, r.a, false, mine);
            for (const Rect& q : mine)
                for (const B& b : boxes) {
                    if (b.rec / 2 == i || !b.odd) continue;
                    const float dx = std::min(b.r.x1, q.x1) - std::max(b.r.x0, q.x0);
                    const float dz = std::min(b.r.z1, q.z1) - std::max(b.r.z0, q.z0);
                    const float dy = std::min(b.r.y1, q.y1) - std::max(b.r.y0, q.y0);
                    const bool hit = dx > 0.3f && dz > 0.3f && dy > 0.3f;
                    ++tested;
                    (b.rec & 1 ? overlapB : overlapA) += hit;
                }
        }
    }
    snprintf(buf, sizeof buf, "turning sense: +z -> +x (current) %lld overlaps, +z -> -x %lld overlaps (%lld tests)\n", overlapA, overlapB, tested);
    out += buf;
    for (auto& [n, s] : lib.impl_->sources) {
        int big = 0;
        for (size_t i = 0; i < s.bounds.size(); ++i) {
            const Rect& b = s.bounds[i];
            if (b.y0 > b.y1) continue;
            if (b.x1 - b.x0 > 40.f || b.z1 - b.z0 > 40.f) {
                ++big;
                snprintf(buf, sizeof buf, "  %d: big piece %s (%.0f x %.0f x %.0f m)\n", n, el.Get(s.lv.records[i].element).name.c_str(), b.x1 - b.x0,
                         b.y1 - b.y0, b.z1 - b.z0);
                out += buf;
            }
        }
        for (const Section& sec : lib.impl_->sections.at(n)) {
            std::unordered_set<int> mine(sec.records.begin(), sec.records.end());
            std::map<std::string, int> cut;
            std::set<int> seen;
            for (int r : sec.records) {
                const Rect& b = s.bounds[r];
                if (b.y0 > b.y1) continue;
                for (int cx = int(floorf((b.x0 - 0.5f) / 8.f)); cx <= int(floorf((b.x1 + 0.5f) / 8.f)); ++cx)
                    for (int cz = int(floorf((b.z0 - 0.5f) / 8.f)); cz <= int(floorf((b.z1 + 0.5f) / 8.f)); ++cz) {
                        auto it = s.boundsGrid.find((int64_t(cx) << 32) ^ uint32_t(cz));
                        if (it == s.boundsGrid.end()) continue;
                        for (int o : it->second) {
                            if (mine.count(o) || !seen.insert(o).second) continue;
                            const Rect& c = s.bounds[o];
                            if (levelwalk::GapXZ(b, c) > 0.1f || std::min(b.y1, c.y1) - std::max(b.y0, c.y0) < -0.1f) { seen.erase(o); continue; }
                            const std::string& nm = el.Get(s.lv.records[o].element).name;
                            ++cut[nm.substr(0, nm.find('_'))];
                        }
                    }
            }
            int total = 0;
            std::string list;
            for (auto& [f, c] : cut) { total += c; list += " " + f + "x" + std::to_string(c); }
            snprintf(buf, sizeof buf, "  %d s%d: %zu pieces, %d touching pieces left in other sections:", n, sec.index, sec.records.size(), total);
            out += buf + list + "\n";
        }
        (void)big;
    }
    return out;
}
}  // namespace levelgen

namespace levelgen {
namespace {
// DXT1 colours: 5:6:5 <-> 8-bit channels.
void Unpack565(uint16_t c, int out[3]) {
    out[0] = ((c >> 11) & 31) * 255 / 31;
    out[1] = ((c >> 5) & 63) * 255 / 63;
    out[2] = (c & 31) * 255 / 31;
}
uint16_t Pack565(const int c[3]) {
    auto q = [](int v, int bits) { const int m = (1 << bits) - 1; return std::clamp((v * m + 127) / 255, 0, m); };
    return uint16_t(q(c[0], 5) << 11 | q(c[1], 6) << 5 | q(c[2], 5));
}
void DecodeBlock(const uint8_t* b, int px[16][3]) {
    const uint16_t c0 = uint16_t(b[0] | b[1] << 8), c1 = uint16_t(b[2] | b[3] << 8);
    int pal[4][3];
    Unpack565(c0, pal[0]);
    Unpack565(c1, pal[1]);
    for (int k = 0; k < 3; ++k) {
        if (c0 > c1) { pal[2][k] = (2 * pal[0][k] + pal[1][k]) / 3; pal[3][k] = (pal[0][k] + 2 * pal[1][k]) / 3; }
        else { pal[2][k] = (pal[0][k] + pal[1][k]) / 2; pal[3][k] = 0; }
    }
    uint32_t bits;
    memcpy(&bits, b + 4, 4);
    for (int i = 0; i < 16; ++i) memcpy(px[i], pal[(bits >> (2 * i)) & 3], sizeof px[i]);
}
// Four-colour block from the two extremes along the brightest channel's spread (the pages are grey or
// green-only, so one axis carries all of it).
void EncodeBlock(const int px[16][3], uint8_t* b) {
    int lo = 0, hi = 0;
    auto lum = [&](int i) { return px[i][0] + 2 * px[i][1] + px[i][2]; };
    for (int i = 1; i < 16; ++i) { if (lum(i) < lum(lo)) lo = i; if (lum(i) > lum(hi)) hi = i; }
    uint16_t c0 = Pack565(px[hi]), c1 = Pack565(px[lo]);
    if (c0 == c1) {   // flat block: all texels index 0
        b[0] = uint8_t(c0); b[1] = uint8_t(c0 >> 8); b[2] = uint8_t(c1); b[3] = uint8_t(c1 >> 8);
        memset(b + 4, 0, 4);
        return;
    }
    if (c0 < c1) std::swap(c0, c1);
    int pal[4][3];
    Unpack565(c0, pal[0]);
    Unpack565(c1, pal[1]);
    for (int k = 0; k < 3; ++k) { pal[2][k] = (2 * pal[0][k] + pal[1][k]) / 3; pal[3][k] = (pal[0][k] + 2 * pal[1][k]) / 3; }
    uint32_t bits = 0;
    for (int i = 0; i < 16; ++i) {
        int best = 0, bd = INT32_MAX;
        for (int j = 0; j < 4; ++j) {
            int d = 0;
            for (int k = 0; k < 3; ++k) d += (px[i][k] - pal[j][k]) * (px[i][k] - pal[j][k]);
            if (d < bd) { bd = d; best = j; }
        }
        bits |= uint32_t(best) << (2 * i);
    }
    b[0] = uint8_t(c0); b[1] = uint8_t(c0 >> 8); b[2] = uint8_t(c1); b[3] = uint8_t(c1 >> 8);
    memcpy(b + 4, &bits, 4);
}
}  // namespace

bool LiftShadows(std::string& dds, const std::vector<Lift>& lifts) {
    if (dds.size() < 128 || memcmp(dds.data(), "DDS ", 4) != 0 || memcmp(dds.data() + 84, "DXT1", 4) != 0) return false;
    uint32_t h = 0, w = 0;
    memcpy(&h, dds.data() + 12, 4);
    memcpy(&w, dds.data() + 16, 4);
    if (w < 4 || h < 4 || dds.size() < 128 + size_t(w / 4) * (h / 4) * 8) return false;
    uint8_t* top = reinterpret_cast<uint8_t*>(&dds[128]);   // level 0 (the pages have no mipmaps)
    const int bw = int(w / 4), bh = int(h / 4);
    for (const Lift& l : lifts) {
        const int x0 = std::clamp(int(floorf(l.x * w)), 0, int(w)), x1 = std::clamp(int(ceilf((l.x + l.w) * w)), 0, int(w));
        const int y0 = std::clamp(int(floorf(l.y * h)), 0, int(h)), y1 = std::clamp(int(ceilf((l.y + l.h) * h)), 0, int(h));
        if (x1 - x0 < 2 || y1 - y0 < 2) continue;
        const int bx0 = x0 / 4, bx1 = std::min(bw - 1, (x1 - 1) / 4), by0 = y0 / 4, by1 = std::min(bh - 1, (y1 - 1) / 4);
        // The rectangle's lit level: per channel, the 85th percentile of its texels (its unshadowed
        // part), at least `floor` in green.
        std::vector<int> hist[3];
        for (int by = by0; by <= by1; ++by)
            for (int bx = bx0; bx <= bx1; ++bx) {
                int px[16][3];
                DecodeBlock(top + (size_t(by) * bw + bx) * 8, px);
                for (int i = 0; i < 16; ++i) {
                    const int x = bx * 4 + i % 4, y = by * 4 + i / 4;
                    if (x < x0 || x >= x1 || y < y0 || y >= y1) continue;
                    for (int k = 0; k < 3; ++k) hist[k].push_back(px[i][k]);
                }
            }
        if (hist[1].empty()) continue;
        int lit[3];
        for (int k = 0; k < 3; ++k) {
            auto nth = hist[k].begin() + ptrdiff_t(hist[k].size() * 85 / 100);
            std::nth_element(hist[k].begin(), nth, hist[k].end());
            lit[k] = *nth;
        }
        // Green carries the light; red and blue follow it in proportion where the page has them.
        const int floorG = std::max(lit[1], int(l.floor));
        const float scale = lit[1] > 0 ? float(floorG) / float(lit[1]) : 1.f;
        for (int k = 0; k < 3; ++k) lit[k] = k == 1 ? floorG : std::min(255, int(lit[k] * scale));
        for (int by = by0; by <= by1; ++by)
            for (int bx = bx0; bx <= bx1; ++bx) {
                uint8_t* b = top + (size_t(by) * bw + bx) * 8;
                int px[16][3];
                DecodeBlock(b, px);
                bool changed = false;
                for (int i = 0; i < 16; ++i) {
                    const int x = bx * 4 + i % 4, y = by * 4 + i / 4;
                    if (x < x0 || x >= x1 || y < y0 || y >= y1) continue;
                    for (int k = 0; k < 3; ++k) if (px[i][k] < lit[k]) { px[i][k] = lit[k]; changed = true; }
                }
                if (changed) EncodeBlock(px, b);
            }
    }
    return true;
}
}  // namespace levelgen

namespace levelgen {
std::string SignReport(const Library& lib) { return lib.Loaded() ? lib.impl_->signReport : std::string(); }

// v12 survey: how the original levels place their hazards and moving pieces (class, offset above the
// floor below, the b - a run, rotation, path), so the Hard hazard pass copies setups the game uses.
std::string HazardSurvey(const Library& lib) {
    if (!lib.Loaded()) return {};
    const Elements& el = lib.impl_->el;
    std::string s;
    char buf[400];
    for (auto& [n, src] : lib.impl_->sources) {
        {   // the trailer: u32, u32 time, vec3 spawn, f32 (facing?); and the route's way out of the start
            uint32_t u0, t;
            float f[4];
            memcpy(&u0, src.lv.trailer, 4);
            memcpy(&t, src.lv.trailer + 4, 4);
            memcpy(f, src.lv.trailer + 8, 16);
            const Vec3 sp{f[0], f[1], f[2]};
            snprintf(buf, sizeof buf, "%d\ttrailer\t%u\ttime %u\tspawn %.1f %.1f %.1f\tlast %.4f (0x%08X)\troute dir %d\n", n, u0, t, f[0], f[1], f[2], f[3],
                     *reinterpret_cast<const uint32_t*>(&f[3]), RouteDirection(Vec3{sp.x, sp.y - 4.f, sp.z}, src.bounds, src.recDist));
            s += buf;
        }
        for (size_t i = 0; i < src.lv.records.size(); ++i) {
            const Record& r = src.lv.records[i];
            if (r.kind != 1) continue;
            const ElementInfo& e = el.Get(r.element);
            if (e.cls != "SelfRotating" && e.cls != "SelfMoving" && e.cls != "Mover" && e.cls != "EnemyElevator" && e.cls != "EnemyShooting" &&
                e.cls != "Jumper" && e.cls != "Platform" && e.cls != "Exit")
                continue;
            // The top of the highest standable piece under it (not itself), within 12 m.
            float top = -1e9f, width = 0;
            for (size_t o = 0; o < src.lv.records.size(); ++o) {
                if (o == i || src.bounds[o].y0 > src.bounds[o].y1) continue;
                const Record& q = src.lv.records[o];
                const ElementInfo& qe = el.Get(q.element);
                if (q.kind != 1 || qe.kind != kFloor || qe.Moves()) continue;
                const Rect& b = src.bounds[o];
                if (r.a.x < b.x0 || r.a.x > b.x1 || r.a.z < b.z0 || r.a.z > b.z1 || b.y1 > r.a.y + 0.5f || b.y1 < r.a.y - 12.f) continue;
                if (b.y1 > top) { top = b.y1; width = std::min(b.x1 - b.x0, b.z1 - b.z0); }
            }
            std::vector<Rect> rects;
            levelwalk::BoxesAt(e, r, r.a, false, rects);
            float bx = 0, bz = 0, by0 = 0, by1 = 0;
            if (!rects.empty()) { bx = rects[0].x1 - rects[0].x0; bz = rects[0].z1 - rects[0].z0; by0 = rects[0].y0 - r.a.y; by1 = rects[0].y1 - r.a.y; }
            snprintf(buf, sizeof buf, "%d\t%s\t%s\tlit %zu\trot %d\tpath %d\tabove %.2f\tfloorw %.1f\trun %.1f %.1f %.1f\tbox %.1fx%.1f y %.1f..%.1f\trouteDist %.0f\n", n,
                     e.name.c_str(), e.cls.c_str(), src.light[i].size(), r.rotation, r.path, top > -1e8f ? r.a.y - top : 99.f, width, r.b.x - r.a.x, r.b.y - r.a.y,
                     r.b.z - r.a.z, bx, bz, by0, by1, src.recDist[i]);
            s += buf;
        }
    }
    return s;
}
}  // namespace levelgen
