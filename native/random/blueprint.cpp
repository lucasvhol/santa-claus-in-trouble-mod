#include "random/blueprint.hpp"
#include "random/hard_version.hpp"
#include "random/own_pieces.hpp"
#include "random/levelwalk.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <locale>
#include <cctype>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <tuple>

namespace scit::random {
namespace {
using level::Level;
using level::LightEntry;
using level::Lightmap;
using level::Record;
using level::Vec3;
using levelwalk::Elements;
using levelwalk::Rect;

constexpr float kCell = 3.f;
// World sides: 0 +x (east), 1 +z (north), 2 -x, 3 -z. One quarter turn takes +z to +x.
int SideOf(const std::string& s) { return s == "e" ? 0 : s == "n" ? 1 : s == "w" ? 2 : 3; }
constexpr int kNx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, kNz[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

// A tile's neighbours as 8 bits: +x, +x+z, +z, ... A diagonal only counts between two neighbours.
uint8_t Normal(uint8_t m) {
    for (int i = 1; i < 8; i += 2)
        if (!(m >> (i - 1) & 1) || !(m >> ((i + 1) % 8) & 1)) m = uint8_t(m & ~(1u << i));
    return m;
}
uint8_t TurnMask(uint8_t m, int k) {
    uint8_t w = 0;
    for (int i = 0; i < 8; ++i) if (m >> i & 1) w = uint8_t(w | 1u << ((i - 2 * k + 8) % 8));
    return w;
}

struct Source {
    Level lv;
    Lightmap lm;
    std::string txt;
    std::vector<std::vector<int>> light;   // per record
};

// The original levels: which tile the designers put where, and a lit example of every element.
struct Stock {
    Elements el;
    std::map<int, Source> src;
    std::map<std::string, uint32_t> byName;
    std::map<uint32_t, std::pair<int, int>> donor;
    struct Small { std::string name; float x, z; int turn; bool solid; };
    std::map<int, std::vector<std::vector<Small>>> clusters;   // v30: what lies on one tile: (0 grass, 1 the rest) * 16 + its edges, turned to Shape's first
    std::map<std::pair<int, uint8_t>, std::map<std::pair<uint32_t, int>, int>> votes;   // family, neighbours -> (element, turns)

    static int Family(const std::string& n) {
        if (n.rfind("Snow_", 0) == 0 && n.find("Platform") == std::string::npos) return 2;
        if (n.rfind("Grass_to_Snow", 0) == 0 || n.rfind("Ice_Full", 0) == 0 || n.rfind("Ice_Wall", 0) == 0) return 3;   // only as neighbours of snow
        if (n.rfind("Pavement_", 0) != 0 || n.find("Ground") != std::string::npos) return -1;
        return n.find("_Ice") != std::string::npos ? 1 : 0;
    }
    uint32_t Find(const std::string& n, bool* known = nullptr) const {
        auto it = byName.find(n);
        if (known) *known = it != byName.end();
        return it == byName.end() ? 0u : it->second;
    }
    bool Load(const levelgen::ReadFn& read, int chapter, std::string& err) {
        std::string et, pt;
        if (!read("settings/elements.txt", et) || !read("settings/physics.txt", pt)) { err = "settings missing"; return false; }
        el = levelwalk::LoadElements(own::With(et, own::kElements), own::With(pt, own::kPhysics), read);
        for (auto& [id, e] : el.info) {
            auto [it, fresh] = byName.insert({ e.name, id });
            if (!fresh) it->second = std::min(it->second, id);
        }
        levelwalk::PlanShapes(el);
        std::map<uint32_t, float> best;
        for (int n = 101; n <= 504; n = n % 100 == 4 ? n + 97 : n + 1) {
            const std::string base = "levels/" + std::to_string(n);
            std::string dat, lmd, raw;
            Source s;
            if (!read(base + ".dat", dat) || !read(base + ".lmd", lmd) || !level::Unpack(dat, raw, &s.lv, err) || !level::ParseLightmap(lmd, s.lm, err)) {
                err = base + ": " + err;
                return false;
            }
            read(base + ".txt", s.txt);
            const auto& R = s.lv.records;
            s.light.resize(R.size());
            for (size_t i = 0; i < s.lm.entries.size(); ++i)
                if (s.lm.entries[i].record < R.size()) s.light[s.lm.entries[i].record].push_back(int(i));
            // A piece's light comes from the one standing freest in the originals, the chapter's own levels first.
            std::map<std::pair<int, int>, std::vector<int>> grid;
            for (size_t i = 0; i < R.size(); ++i)
                if (R[i].kind == 1) grid[{ int(std::floor(R[i].a.x / 8.f)), int(std::floor(R[i].a.z / 8.f)) }].push_back(int(i));
            for (size_t i = 0; i < R.size(); ++i) {
                if (R[i].kind != 1) continue;
                float cost = (s.light[i].empty() ? 1000.f : 0.f) + 12.f * std::fabs(float(n / 100 - chapter));
                const int gx = int(std::floor(R[i].a.x / 8.f)), gz = int(std::floor(R[i].a.z / 8.f));
                for (int x = gx - 1; x <= gx + 1; ++x)
                    for (int z = gz - 1; z <= gz + 1; ++z) {
                        auto it = grid.find({ x, z });
                        if (it == grid.end()) continue;
                        for (int j : it->second) if (R[size_t(j)].a.y > R[i].a.y + 0.5f && el.Get(R[size_t(j)].element).Phys()) cost += 1.f;
                    }
                auto b = best.find(R[i].element);
                if (b == best.end() || cost < b->second) { best[R[i].element] = cost; donor[R[i].element] = { n, int(i) }; }
            }
            const auto key = [](float x, float y, float z) { return std::make_tuple(int(std::lround(x * 2)), int(std::lround(y * 2)), int(std::lround(z * 2))); };
            std::set<std::tuple<int, int, int>> paved, snowy;
            for (const Record& r : R) if (const int f = r.kind == 1 ? Family(el.Get(r.element).name) : -1; f >= 0) (f < 2 ? paved : snowy).insert(key(r.a.x, r.a.y, r.a.z));
            for (const Record& r : R) {
                const int f = r.kind == 1 ? Family(el.Get(r.element).name) : -1;
                if (f < 0) continue;
                const auto& at = f < 2 ? paved : snowy;
                uint8_t m = 0;
                for (int i = 0; i < 8; ++i)
                    if (at.count(key(r.a.x + kCell * float(kNx[i]), r.a.y, r.a.z + kCell * float(kNz[i])))) m = uint8_t(m | 1u << i);
                m = Normal(m);
                for (int k = 0; k < 4; ++k) ++votes[{ f, TurnMask(m, k) }][{ r.element, (r.rotation + k) & 3 }];
            }
            Learn(R);
            src[n] = std::move(s);
        }
        return true;
    }
    void Learn(const std::vector<Record>& R);
    std::pair<uint32_t, int> Tile(int family, uint8_t mask, uint32_t dice) const {
        auto it = votes.find({ family, mask });
        if (it == votes.end()) it = votes.find({ family, uint8_t(mask & 0x55) });
        if (it == votes.end() && family == 1) return Tile(0, mask, dice);
        if (it == votes.end()) return { Find("Pavement_Full"), 0 };
        int top = 0;
        for (auto& [e, n] : it->second) top = std::max(top, n);
        std::vector<std::pair<uint32_t, int>> good;
        for (auto& [e, n] : it->second) if (n * 10 >= top * 6) good.push_back(e);
        return good[dice % good.size()];
    }
};

// Floors besides the paved ones: which tile (and turn) goes with the neighbours +x, +z, -x, -z, up to rotation.
// 0 alone, 1 one side, 3 a corner, 5 both ends, 7 an edge, 15 inside. From how the originals use them.
enum Family { kStone = 0, kStoneIce = 1, kSnow = 2, kIce = 3, kIron = 4, kGrass = 5 };
struct Made { const char* name; int turn; };
Made TileOf(int family, int shape, bool thin, bool walled = false) {
    switch (family) {
    case kGrass:
        if (walled)
            return shape == 0 ? Made{ "Grass_Wall_Single", 0 } : shape == 1 ? Made{ "Grass_Wall_End", 2 } : shape == 3 ? Made{ thin ? "Grass_Wall_Corner" : "Grass_Wall_Full_Corner", 3 }
                 : shape == 5 ? Made{ "Grass_Wall_Length", 1 } : shape == 7 ? Made{ "Grass_Wall_Full_T", 3 } : Made{ "Grass_Full", 0 };
        return shape == 0 ? Made{ "Grass_Single", 0 } : shape == 1 ? Made{ "Grass_End", 3 } : shape == 3 ? Made{ thin ? "Grass_Corner" : "Grass_Full_Corner_A", 3 }
             : shape == 5 ? Made{ "Grass_Length", 1 } : shape == 7 ? Made{ "Grass_Full_T", 3 } : Made{ "Grass_Full", 0 };
    case kSnow:
        return shape == 0 ? Made{ "Snow_single", 0 } : shape == 1 ? Made{ "Snow_End", 2 } : shape == 3 ? Made{ thin ? "Snow_Corner" : "Snow_Full_Corner_A", 3 }
             : shape == 5 ? Made{ "Snow_Length_A", 1 } : shape == 7 ? Made{ "Snow_Full_T", 3 } : Made{ "Snow_Full_A", 0 };
    case kIce:
        return shape == 0 ? Made{ "Ice_Wall_single", 0 } : shape == 1 ? Made{ "Ice_Wall_End", 2 } : shape == 3 ? Made{ "Ice_Full_Corner_A", 1 }
             : shape == 5 ? Made{ "Ice_Length", 0 } : shape == 7 ? Made{ "Ice_Full_T", 2 } : Made{ "Ice_Full", 0 };
    default:
        return shape == 0 ? Made{ "IronWay_Single", 0 } : shape == 1 || shape == 3 ? Made{ "IronWay_End", 2 } : shape == 5 ? Made{ "IronWay_Length_A", 1 }
             : shape == 7 ? Made{ "IronWay_T", 3 } : Made{ "IronWay_Cross", 0 };
    }
}
// The smallest of the four turned masks, and how far it was turned.
std::pair<int, int> Shape(int m) {
    std::pair<int, int> best{ 99, 0 };
    for (int k = 0; k < 4; ++k) {
        int w = 0;
        for (int i = 0; i < 4; ++i) w |= (m >> ((i + k) % 4) & 1) << i;
        best = std::min(best, { w, k });
    }
    return best;
}

// What a tile had lying on it, for every tile of the originals that had something.
void Stock::Learn(const std::vector<Record>& R) {
    const auto key = [](float x, float y, float z) { return std::make_tuple(int(std::lround(x * 2)), int(std::lround(y * 2)), int(std::lround(z * 2))); };
    const auto floor = [](const std::string& n) {
        if (n.find("Platform") != std::string::npos) return -1;
        return n.rfind("Grass_", 0) == 0 && n.rfind("Grass_to", 0) != 0 ? 0 : n.rfind("Grass_to", 0) == 0 || n.rfind("Snow_", 0) == 0 || n.rfind("Pavement_", 0) == 0 ? 1 : -1;
    };
    std::map<std::tuple<int, int, int>, int> at;
    for (const Record& r : R) if (r.kind == 1) if (const int f = floor(el.Get(r.element).name); f >= 0) at[key(r.a.x, r.a.y, r.a.z)] = f;
    std::map<std::tuple<int, int, int>, std::vector<Small>> on;
    for (const Record& r : R) {
        if (r.kind != 1) continue;
        const std::string& n = el.Get(r.element).name;
        if (n.rfind("SnowHeap", 0) != 0 && n.rfind("Mushroom_A", 0) != 0 && n.rfind("Mushroom_B", 0) != 0 && n != "Mushroom_C" && n.rfind("Stone_", 0) != 0) continue;
        const auto k = key(r.a.x, r.a.y, r.a.z);
        std::tuple<int, int, int> best;
        float near = 1.6f;
        for (int dx = -3; dx <= 3; ++dx)
            for (int dz = -3; dz <= 3; ++dz) {
                const auto q = std::make_tuple(std::get<0>(k) + dx, std::get<1>(k), std::get<2>(k) + dz);
                if (!at.count(q)) continue;
                const float d = std::max(std::fabs(r.a.x - float(std::get<0>(q)) / 2.f), std::fabs(r.a.z - float(std::get<2>(q)) / 2.f));
                if (d < near) { near = d; best = q; }
            }
        if (near < 1.6f) on[best].push_back({ n, r.a.x - float(std::get<0>(best)) / 2.f, r.a.z - float(std::get<2>(best)) / 2.f, r.rotation & 3, el.Get(r.element).Phys() });
    }
    for (auto& [k, set] : on) {
        int m = 0;
        for (int s = 0; s < 4; ++s) if (at.count({ std::get<0>(k) + 6 * kNx[s * 2], std::get<1>(k), std::get<2>(k) + 6 * kNz[s * 2] })) m |= 1 << s;
        const auto [shape, turn] = Shape(m);
        for (Small& d : set) {
            for (int t = 0; t < turn; ++t) { const float x = d.x; d.x = d.z; d.z = -x; }
            d.turn = (d.turn + turn) & 3;
        }
        clusters[at[k] * 16 + shape].push_back(std::move(set));
    }
}

// side: 0 the way itself, 1 a branch within the original game's longest jumps, 2 one that needs the new moves (`dash`).
struct Cell { float x, z, y; int family; float deep; int side; int look = 0; };
struct Item { Record r; int side = 0; bool front = false, dress = false; int look = 0; bool prop = false; };   // prop: laid by "prop" (no place for "fill"); front: bricks below a floor, nowhere to stand
struct Draft {
    std::vector<Item> items;
    std::vector<level::Path> paths;
    std::vector<Cell> cells;
    std::vector<Vec3> clear;   // lifts' ways: no scenery there
    int number = 0, like = 101, time = 420;
    float face = 0.f;
    std::string name;
    uint32_t woodSeed = 0;
    float lamps = -1.f;        // v51: how often a lantern stands at an open side (0..1), for every look; -1: as the look has it
    float fences = -1.f;       // v93: the same for fences (tiny pads read cramped with a fence on every side)
    bool mixed = false;        // v50: narrow ways and wide places
    bool open = false;         // full look dressing without corridor-width checks (Towers)
    bool looks = false;        // v30: the plan asks for a look along the way
    int trees = 0, houses = 0, hills = 0, vulcan = 0, giants = 0;
    float ground = -4.f;
};

struct Reader {
    std::vector<std::string> t;
    size_t i = 1;
    explicit Reader(std::vector<std::string> words) : t(std::move(words)) {}
    static bool IsNumber(const std::string& s) {
        char* e = nullptr;
        std::strtof(s.c_str(), &e);
        return !s.empty() && e && !*e;
    }
    std::string Line() const { std::string s; for (auto& w : t) s += w + " "; return s; }
    bool More() const { return i < t.size(); }
    bool Num() const { return More() && IsNumber(t[i]); }
    float F() { if (!Num()) throw std::string("a number is missing in: " + Line()); return std::strtof(t[i++].c_str(), nullptr); }
    std::string W() { if (!More()) throw std::string("a word is missing in: " + Line()); return t[i++]; }
    bool Has(const char* w) const { return std::find(t.begin() + 1, t.end(), w) != t.end(); }
    float Deep() const {
        for (size_t k = 1; k < t.size(); ++k) if (t[k].size() > 1 && t[k][0] == 'd' && IsNumber(t[k].substr(1))) return std::strtof(t[k].c_str() + 1, nullptr);
        return 0.f;
    }
    Vec3 At() { const float x = F(), z = F(), y = F(); return { x * kCell, y, z * kCell }; }
};

class Builder {
public:
    Builder(const Stock& s, Draft& d) : S(s), D(d) {}

    void Command(Reader r) {
        const std::string c = r.t[0];
        if (c == "side") side_ = 1;
        else if (c == "dash") side_ = 2;
        else if (c == "lamps") D.lamps = r.F();
        else if (c == "fences") D.fences = r.F();
        else if (c == "mixed") D.mixed = true;
        else if (c == "open") D.open = true;
        else if (c == "look") {
            static const char* const kLooks[] = { "bare", "forest", "clearing", "street", "roofs", "yard", "cave", "ridge", "works", "home" };
            const std::string m = r.W();
            for (look_ = 0; look_ < 10 && m != kLooks[look_];) ++look_;
            if (look_ == 10) throw std::string("unknown look " + m);
            D.looks = true;
        } else if (c == "plat") {   // snowy slabs, 2.5 m each, towards +x or +z
            const float y = r.F(), x = r.F(), z = r.F();
            const int n = std::max(2, int(r.F()));
            const bool alongX = r.More() && r.W() == "e";
            for (int i = 0; i < n; ++i) {
                const bool first = i == 0, end = first || i == n - 1;
                Record q;
                q.element = Need(end ? "SnowPlat_End" : i % 2 ? "SnowPlat_Straight_a" : "SnowPlat_Straight_b");
                q.a = q.b = { x * kCell + (alongX ? 2.5f * float(i) : 0.f), y, z * kCell + (alongX ? 0.f : 2.5f * float(i)) };
                q.rotation = uint8_t(alongX ? (end && !first ? 2 : 0) : (end && first ? 3 : 1));
                Add(q);
            }
        }
        else if (c == "clear") {   // v93: no scenery around these tiles (a dash to a side pad: the dressing knows only the jumps it can see)
            while (r.Num()) { const float x = r.F(), z = r.F(); D.clear.push_back({ x * kCell, 0.f, z * kCell }); }
        }
        else if (c == "base") {
            const std::string m = r.W();
            base_ = m == "snow" ? kSnow : m == "grass" ? kGrass : m == "iron" ? kIron : m == "stone" ? kStone : throw std::string("unknown ground " + m);
        } else if (c == "log") {
            const float y = r.F();
            const float x = r.F(), z = r.F(), tx = r.F(), tz = r.F();
            const bool alongX = std::fabs(tx - x) > 0.01f;
            const int n = int(std::lround(std::max(std::fabs(tx - x), std::fabs(tz - z))));
            const float s = (alongX ? tx - x : tz - z) > 0 ? 1.f : -1.f;
            for (int i = 0; i <= n; ++i) {
                // An end is open towards +x at turn 1; a turn takes +x to -z.
                const bool first = i == 0, end = first || i == n;
                const float out = first ? s : -s;   // where the rest of the trunk lies
                static const char* const kMid[3] = { "Stump_B", "Stump_C", "Stump_A" };
                Record q;
                q.element = Need(end ? "Stump_End" : kMid[i % 3]);
                q.a = q.b = { (x + (alongX ? s * float(i) : 0.f)) * kCell, y, (z + (alongX ? 0.f : s * float(i))) * kCell };
                q.rotation = uint8_t(end ? (alongX ? (out > 0 ? 1 : 3) : (out > 0 ? 0 : 2)) : (alongX ? 1 : 0));
                Add(q);
            }
        } else if (c == "spin") {
            const std::string k = r.W();
            Single(k == "S" ? "Tree_Small_Rotating" : k == "G" ? "Tree_Giant_Rotating" : "Tree_Rotating", r, 0.f);
        } else if (c == "fan") Single("Propeller_3_Horz", r, 0.f);
        else if (c == "mill") {
            const bool north = r.W() == "n";
            Single(north ? "Propeller_2_Vert_eineBox" : "Propeller_3_Vert_X", r, north ? 6.f : 7.f);
            D.items.back().front = true;
            if (r.Has("clear")) for (int k = -2; k <= 2; ++k) {
                const Vec3 p = D.items.back().r.a;
                D.clear.push_back({ p.x + (north ? 3.f * k : 0.f), 0, p.z + (north ? 0.f : 3.f * k) });
            }
        } else if (c == "mill3") {
            const bool north = r.W() == "n";
            Single(north ? "Propeller_3_Vert_X" : "Propeller_3_Vert", r, 7.f);
            D.items.back().front = true;
        } else if (c == "roof") {
            // The real house/tower has slippery rounded collision. Embed a small snow platform
            // in its crown. Only the visible cap counts for reachability, never the full roof box.
            const bool tower = r.W() == "tower";
            const Vec3 landing = r.At();
            Record building;
            building.element = Need(tower ? "House_05" : "House_02");
            building.rotation = uint8_t(int(r.F()) & 3);
            // v93: `bare`: the building alone, 0.75 m lower, under a run of snowy slabs (`plat` at y): they lie in its crown
            // as the cap does, and the walkway no longer floats over the town.
            const bool bare = r.Has("bare");
            building.a = building.b = { landing.x, landing.y - (tower ? 14.9f : 6.25f) - (bare ? 0.75f : 0.f), landing.z };
            Add(building);
            D.items.back().front = true;
            D.clear.push_back(landing);
            if (bare) return;
            Record cap;
            cap.element = Need("Snow_Platform_Small");
            cap.a = cap.b = landing;
            Add(cap);
        } else if (c == "cog") {   // vertical rotating cogwheel on the route (y = hub center, matching level 504)
            const bool north = r.W() == "n";
            const bool large = r.W() == "L";
            const bool left = r.W() == "L";
            const std::string name = std::string(large ? "Cogwheel_Vertical_" : "Cogwheel_Little_Vertical_") + (left ? "Left" : "Right") + (large && north ? "_X" : "");
            Record q;
            q.element = Need(name);
            q.a = q.b = r.At();
            Add(q);
            const float rad = large ? 8.f : 4.2f;
            for (int k = -1; k <= 1; ++k) D.clear.push_back({ q.a.x + (north ? 0.f : float(k) * rad * 0.5f), 0.f, q.a.z + (north ? float(k) * rad * 0.5f : 0.f) });
        } else if (c == "swing") {   // pendulum ride-on platform (y = platform top; pivot sits 23 m above, matching level 503)
            const bool north = r.W() == "n";
            const bool one = r.W() == "1";
            Record q;
            q.element = Need(north ? (one ? "Swing_B1" : "Swing_B2") : (one ? "Swing_A1" : "Swing_A2"));
            q.a = q.b = r.At();
            q.a.y = q.b.y = q.a.y + 23.f;
            Add(q);
            // A 23 m pendulum at 30 degrees moves 11.5 m each way, plus 6 m of deck.
            const int reach = r.Has("clear") ? 7 : 2;
            for (int k = -reach; k <= reach; ++k) D.clear.push_back({ q.a.x + (north ? 0.f : 2.5f * float(k)), 0.f, q.a.z + (north ? 2.5f * float(k) : 0.f) });
        } else if (c == "ramp") {   // tilting seesaw bridge (y = flat top)
            const bool north = r.W() == "n";
            Single(north ? "Ramp_A" : "Ramp_B", r, -1.f);
            D.clear.push_back(D.items.back().r.a);
        } else if (c == "drum_tree") {   // giant rotating barrel bridge (y = top)
            const bool north = r.W() == "n";
            Record q;
            q.element = Need(north ? "Capsule_Tree_A" : "Capsule_Tree_B");
            q.a = q.b = r.At();
            q.a.y = q.b.y = q.a.y - 3.05f;
            Add(q);
            D.clear.push_back(q.a);
        } else if (c == "jumper") {
            const std::string k = r.W();
            const char* name = k == "S" ? "Jumper_Small" : k == "B" ? "Jumper_Big" : k == "H" ? "Jumper_High_Small" : k == "SS" ? "Jumper_Super_Small" : "Jumper_Medium_Legacy";
            Single(name, r, 0.f);
        } else if (c == "spike") {
            const std::string k = r.W();
            Record q;
            q.element = Need(k == "stump" ? "Stump_Pricks_Death" : "Pricks_Death");
            q.a = q.b = r.At();
            const int s = r.More() ? SideOf(r.W()) : 3;
            q.rotation = uint8_t(s == 0 ? 3 : s == 1 ? 2 : s == 2 ? 1 : 0);
            Add(q);
        } else if (c == "cane") {   // stakes of candy cane in the snow, like the game's spikes; "up": they come up out of it and go down again
            const std::string k = r.W();
            const float down = 4.5f;   // their reach goes with them: below the floor they harm nobody
            const bool late = r.Has("late");
            while (r.Num()) {
                Record q;
                q.element = Need(k == "up" ? "Candy_Prick_Rising" : k == "B" ? "Candy_Prick_B" : "Candy_Prick_A");
                q.a = q.b = r.At();
                if (k == "up") (late ? q.b : q.a).y -= down;
                q.rotation = uint8_t(turns_++ & 3);
                Add(q);
            }
        } else if (c == "drip") {   // an icicle that comes down to the floor and goes up again (late: the other way round)
            const bool late = r.Has("late");
            while (r.Num()) {
                Record q;
                q.element = Need("Icicle_Falling");
                q.a = q.b = r.At();
                (late ? q.b : q.a).y += 7.5f;
                Add(q);
            }
        } else if (c == "rise") {   // a cut trunk that goes up and down between two heights
            Record q;
            const std::string k = r.W();
            q.element = Need(k == "L" ? "Rising_Trunk_Big" : k == "S" ? "Rising_Trunk" : k);
            q.a = q.b = r.At();
            q.b.y = r.F();
            Add(q);
            D.clear.push_back(q.a);
        } else if (c == "ride") {   // a piece that carries him from one place to another and back
            Record q;
            q.element = Need(r.W());
            q.a = r.At();
            q.b = r.At();
            Add(q);
            for (int k = 0; k <= 10; ++k) D.clear.push_back({ q.a.x + (q.b.x - q.a.x) * 0.1f * float(k), 0.f, q.a.z + (q.b.z - q.a.z) * 0.1f * float(k) });
        } else if (c == "pad" || c == "on") {   // pad: something that throws him up; on: something that stands still to stand on
            const std::string k = r.W();
            while (r.Num()) {
                Record q;
                q.element = Need(k);
                q.a = q.b = r.At();
                q.rotation = c == "on" ? uint8_t(turns_++ & 3) : uint8_t(0);
                Add(q);
            }
        } else if (c == "garland") {   // a hanging bridge between two garlands, straight from one cell to the other
            const float y = r.F(), x = r.F(), z = r.F(), X = r.F(), Z = r.F();
            const bool along = std::fabs(X - x) >= std::fabs(Z - z);
            const int n = int(std::lround(std::max(std::fabs(X - x), std::fabs(Z - z)))) + 1;
            for (int i = 0; i < n; ++i) {
                const float f = n > 1 ? float(i) / float(n - 1) : 0.f;
                Record q;
                q.element = Need("Garland_Way");
                q.a = q.b = { (x + (X - x) * f) * kCell, y, (z + (Z - z) * f) * kCell };
                q.rotation = along ? 0 : 1;
                Add(q);
            }
        } else if (c == "wall") {   // a parapet of n tiles along that side
            const int s = SideOf(r.W());
            const float x = r.F(), z = r.F();
            const int n = int(r.F());
            const float y = r.F();
            for (int i = 0; i < n; ++i) {
                Record q;
                q.element = Need("Castle_Parapet");
                q.a = q.b = { (x + (s & 1 ? float(i) : 0.f)) * kCell, y, (z + (s & 1 ? 0.f : float(i))) * kCell };
                q.rotation = uint8_t((3 - s) & 3);
                Add(q);
            }
        } else if (c == "push") {
            const bool east = r.W() == "e";
            Record q;
            q.element = Need(east ? "Pusher_A" : "Pusher_B");
            q.a = r.At();
            if (r.Has("clear")) for (int k = -3; k <= 1; ++k)
                D.clear.push_back({ q.a.x + (east ? 3.f * k : 0.f), 0, q.a.z + (east ? 0.f : 3.f * k) });
            (east ? q.a.x : q.a.z) -= 6.f;
            q.a.y += 2.f;
            q.b = q.a;
            Add(q);
            D.items.back().front = true;
        }
        else if (c == "cap") {   // an ice mushroom on a tile of its own (D: on four), its top at y
            const std::string k = r.W();
            const float top = k == "A" ? 3.1f : k == "B" ? 4.7f : k == "C" ? 6.4f : 10.4f;
            while (r.Num()) {
                const float x = r.F(), z = r.F(), y = r.F() - top;
                if (k == "D") { for (int i = 0; i < 4; ++i) Tile(x + (i & 1 ? 0.5f : -0.5f), z + (i & 2 ? 0.5f : -0.5f), y, false, std::max(4.f, r.Deep())); }
                else Tile(x, z, y, false, std::max(4.f, r.Deep()));
                Record q;
                q.element = Need("Mushroom_Ice_" + k);
                q.a = q.b = { x * kCell, y, z * kCell };
                q.rotation = uint8_t(turns_++ & 3);
                Add(q);
            }
        } else if (c == "tube") {   // a frozen pipe, straight from one cell to the other
            const float y = r.F(), x = r.F(), z = r.F(), tx = r.F(), tz = r.F();
            const bool alongX = std::fabs(tx - x) > 0.01f;
            const float from = alongX ? std::min(x, tx) : std::min(z, tz);
            const int n = int(std::lround(std::fabs(alongX ? tx - x : tz - z)));
            for (int i = 0; i <= n; ++i) {
                Record q;
                q.element = Need(i == 0 || i == n ? "Capsule_End" : i % 2 ? "Capsule_Length_A" : "Capsule_Length_B");
                q.a = q.b = { (alongX ? from + float(i) : x) * kCell, y, (alongX ? z : from + float(i)) * kCell };
                q.rotation = uint8_t((alongX ? 1 : 0) + (i == n ? 2 : 0));   // its round end lies to -z at turn 0, to -x at 1
                Add(q);
            }
        } else if (c == "drum") {   // rolls under Santa's feet; lies north-south or east-west
            const std::string way = r.W(), k = r.W();
            const bool large = k == "L" || k == "XL", left = turns_++ % 2 == 0;
            Record q;
            q.element = Need(std::string("Capsule_") + (large ? "Large_" : "") + (k == "S" || k == "L" ? "A" : "B") + "_Rotating_" + (left ? large ? "L" : "Left" : large ? "R" : "Right") + (way == "e" ? "_X" : ""));
            q.a = r.At();
            q.a.y -= large ? 3.05f : 1.55f;   // y = its top
            q.b = q.a;
            Add(q);
        } else if (c == "hammer") {   // hangs 18 m above the way and swings across it, as in the originals
            const bool north = r.W() == "n";
            Record q;
            const bool one = turns_++ % 2 == 0;
            q.element = Need(north ? one ? "Hammer_A1" : "Hammer_A2" : one ? "Hammer_B1" : "Hammer_B2");
            q.a = r.At();
            q.a.y += 18.f;
            q.b = q.a;
            Add(q);
            D.items.back().front = true;
            for (int k = -4; k <= 4; ++k) D.clear.push_back({ q.a.x + (north ? 2.5f * float(k) : 0.f), 0.f, q.a.z + (north ? 0.f : 2.5f * float(k)) });
        } else if (c == "buffer" || c == "stamp" || c == "jack") {   // a piston in a gap of the way | a block that stamps on a tile | the piston as a jack-in-the-box
            const bool piston = c != "stamp";
            Record q;
            q.element = Need(c == "jack" ? "Jack_Box" : piston ? "Buffer" : "Pusher_C");
            const Vec3 at = r.At();
            q.a = q.b = { at.x, at.y + (piston ? 8.f : 9.f), at.z };
            Add(q);
            D.items.back().front = true;
            if (piston) {
                q.element = Need(c == "jack" ? "Jack_Case" : "Buffer_Socket");
                q.a = q.b = at;
                Add(q);
                D.items.back().front = true;
            }
            D.clear.push_back(at);
        }
        else if (c == "endside") side_ = 0;
        else if (c == "floor") {
            const float x = r.F(), z = r.F();
            const int nx = int(r.F()), nz = int(r.F());
            const float y = r.F();
            for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) Tile(x + float(i), z + float(j), y, r.Has("ice"), r.Deep());
        } else if (c == "road") {
            const float y = r.F();
            float x = r.F(), z = r.F();
            Tile(x, z, y, r.Has("ice"), r.Deep());
            while (r.Num()) {
                const float tx = r.F(), tz = r.F();
                for (int guard = 0; guard < 200 && (std::fabs(tx - x) > 0.01f || std::fabs(tz - z) > 0.01f); ++guard) {
                    if (std::fabs(tx - x) > 0.01f) x += tx > x ? 1.f : -1.f; else z += tz > z ? 1.f : -1.f;
                    Tile(x, z, y, r.Has("ice"), r.Deep());
                }
            }
        } else if (c == "hop") {
            const std::string kind = r.W();
            while (r.More()) {
                if (!r.Num()) { ++r.i; continue; }
                const float x = r.F(), z = r.F(), y = r.F();
                Place(kind, x, z, y, r.Deep());
            }
        } else if (c == "ring") {
            const float x = r.F(), z = r.F();
            const int nx = int(r.F()), nz = int(r.F());
            const std::string kind = r.W();
            const int from = int(r.F()), count = int(r.F()), stride = int(r.F());
            const float y = r.F(), rise = r.F();
            // v93: "gap": a tile of air between the stones and the block's wall (a tall wall right beside a climb crowds Santa
            // and the camera); the first stone stays where it was, moved out.
            const auto ringAt = [&](int g) {
                std::vector<std::pair<float, float>> around;   // up the west side, east along the north one, and back
                for (int j = -g; j <= nz - 1 + g; ++j) around.push_back({ x - float(g), z + float(j) });
                for (int i = 1 - g; i <= nx - 1 + g; ++i) around.push_back({ x + float(i), z + float(nz - 1 + g) });
                for (int j = nz - 2 + g; j >= -g; --j) around.push_back({ x + float(nx - 1 + g), z + float(j) });
                for (int i = nx - 2 + g; i >= 1 - g; --i) around.push_back({ x + float(i), z - float(g) });
                return around;
            };
            const int g = 1 + (r.Has("gap") ? 1 : 0);
            const auto inner = ringAt(1), around = ringAt(g);
            const int dir = r.Has("ccw") ? -1 : 1;
            int start = ((from % int(inner.size())) + int(inner.size())) % int(inner.size());
            if (g > 1) {
                const auto& p0 = inner[size_t(start)];
                const float cx = x + float(nx - 1) / 2, cz = z + float(nz - 1) / 2;   // out from the middle of the block
                float best = 1e9f;
                for (size_t i = 0; i < around.size(); ++i) {
                    const float ax = around[i].first - cx, az = around[i].second - cz, px = p0.first - cx, pz = p0.second - cz;
                    const float d = std::fabs(std::atan2(az, ax) - std::atan2(pz, px));
                    if (const float a = std::min(d, 6.2831853f - d); a < best) { best = a; start = int(i); }
                }
            }
            const int n = int(around.size());
            for (int k = 0; k < count; ++k) {
                const auto& p = around[size_t((((start + dir * k * stride) % n) + n) % n)];
                Place(kind, p.first, p.second, y + rise * float(k), r.Deep());
            }
        } else if (c == "lift") {
            Record q;
            q.element = Need(std::string(r.W() == "L" ? "Mover_Large" : "Mover") + (r.Has("once") ? "_Auto" : ""));
            q.a = r.At();
            q.b = r.At();
            Add(q);
            for (int k = 0; k <= 10; ++k) D.clear.push_back({ q.a.x + (q.b.x - q.a.x) * 0.1f * float(k), 0.f, q.a.z + (q.b.z - q.a.z) * 0.1f * float(k) });
        } else if (c == "jump") Single("Jumper_Medium_Legacy", r, 0.f);
        else if (c == "trap") { const std::string k = r.W(); Single("Trap_" + k + "_left", r, -0.4f); }
        else if (c == "exit") Single("Platform_Exit", r, 0.f);
        else if (c == "save") Later("Collect_Waypoint", r, 0.f, true);
        else if (c == "life") Later("Collect_Extralife", r, 1.f, true);
        else if (c == "a" || c == "b" || c == "c") {
            float cap = 1e9f;
            while (r.More()) {
                if (r.t[r.i][0] == '@') { cap = std::strtof(r.t[r.i].c_str() + 1, nullptr) + 0.1f; ++r.i; continue; }
                Later(Present(c), r, 1.f, false);
                later_.back().cap = cap;
            }
        }
        else if (c == "fill") fill_ = true;
        else if (c == "row") {
            const std::string k = r.W();
            const Vec3 a = r.At(), b = r.At();
            const int n = std::max(1, int(r.F()));
            for (int i = 0; i < n; ++i) {
                const float f = n > 1 ? float(i) / float(n - 1) : 0.f;
                Record q;
                q.element = Need(Present(k));
                q.a = q.b = { a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f + 1.f, a.z + (b.z - a.z) * f };
                Add(q);
            }
        } else if (c == "walk") {
            Record q;
            q.element = Need(r.W());
            level::Path p;
            p.id = int32_t(D.paths.size());
            while (r.Num()) p.points.push_back(r.At());
            if (p.points.size() < 2) throw std::string("two points at least: " + r.Line());
            q.a = q.b = p.points[0];
            q.rotation = 2;
            q.path = p.id;
            D.paths.push_back(p);
            Add(q);
        } else if (c == "foe") {
            Record q;
            q.element = Need(r.W());
            q.a = q.b = r.At();
            const int s = r.More() ? SideOf(r.W()) : 3;
            q.rotation = uint8_t(s == 0 ? 3 : s == 1 ? 2 : s == 2 ? 1 : 0);
            Add(q);
        } else if (c == "line") {
            Record q;
            q.element = Need(r.W());
            q.a = r.At();
            q.b = r.At();
            const float dx = q.b.x - q.a.x, dz = q.b.z - q.a.z;
            q.rotation = uint8_t(std::fabs(dx) >= std::fabs(dz) ? (dx > 0 ? 3 : 1) : (dz > 0 ? 2 : 0));
            Add(q);
        } else if (c == "prop") {
            Record q;
            q.element = Need(r.W());
            q.a = q.b = r.At();
            if (r.Num()) q.rotation = uint8_t(int(r.F()) & 3);
            Add(q);
            D.items.back().prop = true;
        } else if (c == "turn") {   // something that turns or swings by itself (sails, a bell, a great wheel): nowhere to stand; `clear`: no scenery in its way
            Record q;
            const std::string k = r.W();
            q.element = Need(k);
            q.a = q.b = r.At();
            Add(q);
            D.items.back().front = true;
            if (r.Has("clear")) {
                const bool x = k.size() > 2 && k.compare(k.size() - 2, 2, "_X") == 0;
                for (int i = -3; i <= 3; ++i) D.clear.push_back({ q.a.x + (x ? 0.f : 2.5f * float(i)), 0.f, q.a.z + (x ? 2.5f * float(i) : 0.f) });
            }
        } else if (c == "rail") {
            const int s = SideOf(r.W());
            const float x = r.F(), z = r.F();
            const int n = int(r.F());
            const float y = r.F();
            const bool alongX = s == 1 || s == 3;
            for (int i = 0; i < n; ++i) {
                Record q;
                q.element = Need(base_ == kIron ? "DECO_IronFence" : "DECO_Fence");   // stands on its own -z side (the iron one +x)
                q.a = q.b = { (x + (alongX ? float(i) : 0.f)) * kCell, y, (z + (alongX ? 0.f : float(i))) * kCell };
                q.rotation = uint8_t(((base_ == kIron ? 0 : 3) - s) & 3);
                Add(q);
            }
        } else if (c == "sign") {
            const int s = SideOf(r.W());
            Record q;
            q.element = Need("Sign");
            q.a = q.b = r.At();
            q.a.y = q.b.y = q.a.y + 1.f;
            q.rotation = uint8_t((kSignEast - s) & 3);
            Add(q);
        } else if (c == "woods") {
            D.woodSeed = uint32_t(r.F());
            D.trees = int(r.F());
            D.houses = int(r.F());
            D.ground = r.F();
            while (r.More()) {
                const std::string k = r.W();
                (k == "hills" ? D.hills : k == "vulcan" ? D.vulcan : D.giants) = int(r.F());
            }
        } else throw std::string("unknown command: " + r.Line());
    }

    // Cells -> tiles with the right edges, and the brick fronts below them.
    void Tiles(BlueprintReport& rep) {
        const auto key = [](float x, float z, float y) { return std::make_tuple(int(std::lround(x * 20)), int(std::lround(z * 20)), int(std::lround(y * 10))); };
        std::set<std::tuple<int, int, int>> at, snow;
        for (Cell& c : D.cells) if (!at.insert(key(c.x, c.z, c.y)).second) c.family = -1;   // laid twice
        for (const Cell& c : D.cells) if (c.family == kSnow) snow.insert(key(c.x, c.z, c.y));
        for (const Cell& c : D.cells) {
            if (c.family < 0) continue;
            uint8_t m = 0;
            for (int i = 0; i < 8; ++i) if (at.count(key(c.x + float(kNx[i]), c.z + float(kNz[i]), c.y))) m = uint8_t(m | 1u << i);
            m = Normal(m);
            const uint32_t dice = (uint32_t(std::lround(c.x * 7 + c.z * 13 + c.y * 3 + 4000.f)) * 2654435761u) >> 16;
            std::pair<uint32_t, int> tile;
            if (c.family <= kStoneIce) tile = S.Tile(c.family, m, dice);
            else {
                const int edges = (m & 1) | (m >> 1 & 2) | (m >> 2 & 4) | (m >> 3 & 8);
                const auto [shape, k] = Shape(edges);
                const Made t = TileOf(c.family, shape, shape == 3 && !(m & 0xAA), c.deep > 2.5f);
                tile = { S.Find(t.name), shape == 15 || shape == 0 ? int(dice & 3) : (t.turn - k) & 3 };
                if (c.family == kGrass) {
                    int s = -1, meets = 0;
                    for (int i = 0; i < 4; ++i) if (snow.count(key(c.x + float(kNx[i * 2]), c.z + float(kNz[i * 2]), c.y))) { s = i; ++meets; }
                    if (meets > 1) rep.problems.push_back("grass meets snow around a corner at " + std::to_string(c.x) + " " + std::to_string(c.z));
                    if (meets == 1) {   // grass that turns to snow on side s; open on the left looking there: T_A, on the right: T_B
                        const bool left = !(edges >> ((s + 1) & 3) & 1), right = !(edges >> ((s + 3) & 3) & 1);
                        tile = { S.Find(left && right ? "Grass_to_Snow_Length" : left ? "Grass_to_Snow_Full_T_A" : right ? "Grass_to_Snow_Full_T_B" : "Grass_to_Snow_Full"), (1 - s) & 3 };
                    } else if (shape == 15) {
                        const int gone = ~m & 0xAA;   // one missing diagonal: an inner corner
                        const int turn = gone == 2 ? 1 : gone == 8 ? 0 : gone == 32 ? 3 : gone == 128 ? 2 : -1;
                        if (turn >= 0) tile = { S.Find("Grass_Full_Corner_B"), turn };
                    }
                }
                if (c.family == kIce && shape == 15) {   // the same for ice: without it a hole in a pond has torn corners
                    const int gone = ~m & 0xAA, turn = gone == 2 ? 1 : gone == 8 ? 0 : gone == 32 ? 3 : gone == 128 ? 2 : -1;
                    if (turn >= 0) tile = { S.Find("Ice_Full_Corner_B"), turn };
                }
                if (c.family == kSnow && shape == 15) {   // a missing diagonal has a tile of its own
                    const auto v = S.votes.find({ kSnow, m });
                    if (m != 0xFF && v != S.votes.end()) tile = S.Tile(kSnow, m, 0);
                }
            }
            const auto [e, k] = tile;
            Record q;
            q.element = e;
            q.rotation = uint8_t(k);
            q.a = q.b = { c.x * kCell, c.y, c.z * kCell };
            D.items.push_back({ q, c.side });
            ++rep.tiles;
            if (c.deep < 0.6f) continue;
            bool open[4];
            int n = 0;
            for (int s = 0; s < 4; ++s) { open[s] = (m >> (2 * s) & 1) != 0; n += open[s]; }
            if (n == 4) continue;
            // In its own frame an end is open to -x, a length to both x, a corner to +z and -x, a T closed to -z.
            const char* shape = "Single";
            int turn = 0;
            if (n == 1) { shape = "End"; for (int s = 0; s < 4; ++s) if (open[s]) turn = (2 - s) & 3; }
            else if (n == 2 && open[0] == open[2]) { shape = "Length"; turn = open[0] ? 0 : 1; }
            else if (n == 2) { shape = "Corner"; for (int t = 0; t < 4; ++t) if (open[(1 - t) & 3] && open[(2 - t) & 3]) turn = t; }
            else if (n == 3) { shape = "T"; for (int s = 0; s < 4; ++s) if (!open[s]) turn = (3 - s) & 3; }
            if (c.family == kSnow || c.family == kIce || c.family == kGrass) {   // rock, from 2 m below the top
                const std::string s = shape;
                float y = c.y - 2.f;
                for (float left = c.deep - 2.f; left > 0.5f;) {
                    const bool big = left >= 6.f, last = left < 3.f;
                    Record w;
                    w.element = Need(big ? (s == "Corner" ? "Wall_Big_Corner" : s == "Length" || s == "T" ? "Wall_" + s + "_Big_A" : "Wall_" + s + "_Big")
                                         : "Wall_" + s + (last || s == "Length" ? "_End" : "_A"));   // Wall_Length_A has only one face
                    w.rotation = uint8_t(turn);
                    w.a = w.b = { q.a.x, y, q.a.z };
                    D.items.push_back({ w, c.side, true });
                    ++rep.walls;
                    y -= big ? 4.f : 2.f;
                    left -= big ? 4.f : 2.f;
                }
                continue;
            }
            const std::string base = std::string("BuildWall_") + shape;
            float y = c.y - 1.f;
            for (float left = c.deep; left > 0.5f;) {
                const bool low = left < 1.5f, last = !low && left < 2.6f, big = D.like >= 200 && left >= 6.f;   // chapter 1 stays as it was
                Record w;
                w.element = Need(base + (low ? "_A" : last ? "_End" : !big ? "" : n == 3 || (n == 2 && open[0] == open[2]) ? "_Big_A" : "_Big"));
                w.rotation = uint8_t(turn);
                w.a = w.b = { q.a.x, y, q.a.z };
                D.items.push_back({ w, c.side, true });
                ++rep.walls;
                y -= low ? 1.f : big ? 4.f : 2.f;
                left -= low ? 1.f : big ? 4.f : 2.f;
            }
        }
    }

    // Presents and checkpoints without a height stand on the highest floor there.
    void Settle() {
        std::vector<Rect> tops, tmp;
        for (const Item& i : D.items) {
            const auto& e = S.el.Get(i.r.element);
            if (!e.Standable()) continue;
            tmp.clear();
            levelwalk::BoxesAt(e, i.r, i.r.a, false, tmp);
            tops.insert(tops.end(), tmp.begin(), tmp.end());
        }
        // v51: the game ends a level only when Santa stands on the exit itself (0x453F2E), so it rises 1 m out of what it stands in, as in the originals.
        for (Item& i : D.items) {
            if (S.el.Get(i.r.element).name != "Platform_Exit") continue;
            float top = -1e9f;
            for (const Item& o : D.items) {
                const auto& e = S.el.Get(o.r.element);
                if (&o == &i || !e.Standable() || e.name == "Santa_House") continue;   // (on his chimney: as high as the plan says, the roof beside it is steep)
                tmp.clear();
                levelwalk::BoxesAt(e, o.r, o.r.a, false, tmp);
                for (const Rect& b : tmp)
                    if (b.x0 < i.r.a.x + 1.6f && b.x1 > i.r.a.x - 1.6f && b.z0 < i.r.a.z + 1.6f && b.z1 > i.r.a.z - 1.6f && b.y1 > i.r.a.y - 0.7f && b.y1 < i.r.a.y + 0.9f) top = std::max(top, b.y1);
            }
            if (top > -1e8f && !getenv("SCIT_FLUSH_EXIT")) i.r.a.y = i.r.b.y = top + 1.f;   // the variable: the old way, to try the check
        }
        for (Late& l : later_) {
            if (!l.known) {
                float y = -1e9f;
                for (const Rect& b : tops)
                    if (l.r.a.x > b.x0 - 0.1f && l.r.a.x < b.x1 + 0.1f && l.r.a.z > b.z0 - 0.1f && l.r.a.z < b.z1 + 0.1f && b.y1 < l.cap) y = std::max(y, b.y1);
                if (y < -1e8f) {
                    char s[96];
                    snprintf(s, sizeof s, "nothing to stand on at %.1f %.1f", double(l.r.a.x / kCell), double(l.r.a.z / kCell));
                    throw std::string(s);
                }
                l.r.a.y = y;
            }
            l.r.a.y += l.lift;
            l.r.b = l.r.a;
            D.items.push_back({ l.r, l.side });
        }
        if (fill_) Fill();
    }

private:
    // The missing presents, each where the others are farthest away: first the green ones, then gold, then purple.
    void Fill() {
        std::vector<Vec3> spots, taken, hurts, signs;
        std::vector<Rect> solid, tmp;
        for (const Item& i : D.items) {
            const auto& e = S.el.Get(i.r.element);
            const std::string& n = e.name;
            if (n.rfind("Collect_", 0) == 0) { taken.push_back(i.r.a); continue; }
            if (n == "Sign") { signs.push_back(i.r.a); continue; }   // v93: a sign stands beside the way, only not in it (it had 2.6 m, as the things that hurt; its mesh box is no wall)
            if (n == "Campfire" || n.find("Prick") != std::string::npos || n.find("FirePlace") != std::string::npos || n == "Platform_Exit" ||
                e.cls == "Jumper" || (e.kind == levelwalk::kEnemy && !own::IsGuest(i.r.element))) hurts.push_back(i.r.a);
            if (e.kind == levelwalk::kEnemy || i.front || !e.Phys()) continue;
            tmp.clear();
            levelwalk::BoxesAt(e, i.r, i.r.a, false, tmp);
            solid.insert(solid.end(), tmp.begin(), tmp.end());
            const bool still = n.rfind("Platform_", 0) == 0 || n.rfind("SnowPlat", 0) == 0 || n.rfind("Capsule_Length", 0) == 0 || n.rfind("Tree_Top", 0) == 0 || (n.rfind("Stump", 0) == 0 && n != "Stump_End") ||
                               n.rfind("Toy_Block", 0) == 0 || n == "Gift_Big" || n == "Wreath" || n == "Garland_Way";
            if (still && n != "Platform_Exit" && !i.side && !i.prop) spots.push_back(i.r.a);
            if (n.rfind("Mushroom_Ice", 0) == 0 && !i.side && n.find("_Deco") == std::string::npos) spots.push_back({ i.r.a.x, i.r.a.y + e.boxes[0].y1, i.r.a.z });
        }
        for (const Cell& c : D.cells) if (c.family >= 0 && !c.side) spots.push_back({ c.x * kCell, c.family == kIce ? c.y - 0.2f : c.y, c.z * kCell });
        taken.push_back({ 0.f, spots.empty() ? 0.f : spots[0].y + 1.f, 0.f });
        const auto apart = [](Vec3 a, Vec3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + 2.f * (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); };
        std::vector<Vec3> free;
        for (Vec3 s : spots) {
            bool ok = true;
            for (Vec3 h : hurts) ok = ok && !(std::hypot(h.x - s.x, h.z - s.z) < 2.6f && std::fabs(h.y - s.y) < 3.f);
            for (Vec3 h : signs) ok = ok && !(std::hypot(h.x - s.x, h.z - s.z) < 0.6f && std::fabs(h.y - 1.f - s.y) < 3.f);   // (0.9-1 m beside a tile's middle: the tile stays free)
            for (const Rect& b : solid) ok = ok && !(s.x > b.x0 && s.x < b.x1 && s.z > b.z0 && s.z < b.z1 && b.y1 > s.y + 0.4f && b.y0 < s.y + 1.7f);
            if (ok) free.push_back({ s.x, s.y + 1.f, s.z });
        }
        for (int k = 2; k >= 0; --k) {
            const uint32_t id = Need(Present(std::string(1, char('a' + k))));
            int have = 0;
            for (const Item& i : D.items) have += i.r.element == id;
            for (const int want = k == 2 ? 10 : k == 1 ? 30 : 60; have < want && !free.empty(); ++have) {
                size_t best = 0;
                float far = -1.f;
                for (size_t i = 0; i < free.size(); ++i) {
                    float d = 1e9f;
                    for (Vec3 t : taken) d = std::min(d, apart(free[i], t));
                    if (d > far) { far = d; best = i; }
                }
                if (far < 1.4f) break;   // nowhere left
                Record q;
                q.element = id;
                q.a = q.b = free[best];
                D.items.push_back({ q, false });
                taken.push_back(free[best]);
                free.erase(free.begin() + std::ptrdiff_t(best));
            }
        }
    }

    struct Late { Record r; float lift = 0, cap = 1e9f; bool known = false; int side = 0; };
    static constexpr int kSignEast = 0;   // the turn at which the sign's arrow points east
    const Stock& S;
    Draft& D;
    int side_ = 0;
    bool fill_ = false;
    int look_ = 0, turns_ = 0;
    int base_ = kStone;
    std::vector<Late> later_;

    uint32_t Need(const std::string& n) const {
        bool known = false;
        const uint32_t id = S.Find(n, &known);
        if (!known) throw std::string("no element " + n);
        return id;
    }
    static std::string Present(const std::string& c) { return std::string("Collect_Present_") + char(std::toupper(c[0])); }
    void Add(const Record& q) { D.items.push_back({ q, side_, false, false, S.el.Get(q.element).Standable() ? look_ : 0 }); }
    void Tile(float x, float z, float y, bool ice, float deep) { D.cells.push_back({ x, z, y, !ice ? base_ : base_ == kStone ? kStoneIce : kIce, deep, side_, look_ }); }
    void Single(const std::string& n, Reader& r, float lift) {
        Record q;
        q.element = Need(n);
        q.a = r.At();
        q.a.y += lift;
        q.b = q.a;
        Add(q);
    }
    void Later(const std::string& n, Reader& r, float lift, bool mayHeight) {
        Late l;
        l.r.element = Need(n);
        l.r.a.x = r.F() * kCell;
        l.r.a.z = r.F() * kCell;
        l.lift = lift;
        l.side = side_;
        if (mayHeight && r.Num()) { l.r.a.y = r.F(); l.known = true; }
        later_.push_back(l);
    }
    void Place(const std::string& kind, float x, float z, float y, float deep) {
        if (kind == "stone" || kind == "ice" || kind == "pillar") { Tile(x, z, y, kind == "ice", kind == "pillar" ? std::max(6.f, deep) : deep); return; }
        Record q;
        q.a = { x * kCell, y, z * kCell };
        static const std::map<std::string, const char*> names = {
            { "snow", "Platform_Snow_Large" }, { "snowS", "Platform_Snow_Small" }, { "iceL", "Platform_Ice_Large" },
            { "iceS", "Platform_Ice_Small" }, { "treeS", "Tree_Small" }, { "tree", "Tree" }, { "treeB", "Tree_Big" }, { "ground", "Platform_Ground_Large" }, { "groundS", "Platform_Ground_Small" } };
        auto it = names.find(kind);
        if (it == names.end()) throw std::string("unknown platform " + kind);
        q.element = Need(it->second);
        q.b = q.a;
        Add(q);
        if (kind.rfind("tree", 0) == 0) {   // a cut trunk is open: its top is a piece of its own
            q.element = Need(kind == "treeS" ? "Tree_Top_Small" : kind == "tree" ? "Tree_Top" : "Tree_Top_Big");
            Add(q);
        }
    }
};

float GapTo(const std::vector<Rect>& rects, float x, float z) {
    float best = 1e9f;
    for (const Rect& b : rects) {
        const float dx = std::max({ b.x0 - x, 0.f, x - b.x1 }), dz = std::max({ b.z0 - z, 0.f, z - b.z1 });
        best = std::min(best, dx * dx + dz * dz);
    }
    return std::sqrt(best);
}

#include "random/blueprint_dress.inc"

// Firs and houses around the level, never over or under a way.
void Woods(const Stock& S, Draft& D) {
    std::vector<Rect> rects, tmp;
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (const Item& i : D.items) {
        tmp.clear();
        const auto& e = S.el.Get(i.r.element);
        if (e.Phys()) levelwalk::BoxesAt(e, i.r, i.r.a, false, tmp);
        if (tmp.empty()) tmp.push_back({ i.r.a.x, i.r.a.x, i.r.a.z, i.r.a.z, 0, 0 });
        for (const Rect& b : tmp) {
            rects.push_back(b);
            x0 = std::min(x0, b.x0); x1 = std::max(x1, b.x1); z0 = std::min(z0, b.z0); z1 = std::max(z1, b.z1);
        }
    }
    for (const Vec3& p : D.clear) rects.push_back({ p.x - 3.f, p.x + 3.f, p.z - 3.f, p.z + 3.f, 0, 0 });
    std::mt19937 rng(D.woodSeed * 7919u + 17u);
    const auto unit = [&] { return float(rng() % 100000u) / 100000.f; };
    struct Put { float x, z, r; };
    std::vector<Put> put;
    const auto scatter = [&](int want, const std::vector<std::pair<const char*, float>>& kinds, float close, float wide, bool turned) {
        for (int tries = 0, n = 0; n < want && tries < want * 60; ++tries) {
            const auto& [name, rad] = kinds[rng() % kinds.size()];
            const float x = x0 - wide + unit() * (x1 - x0 + 2 * wide), z = z0 - wide + unit() * (z1 - z0 + 2 * wide);
            const uint8_t turn = turned ? uint8_t(rng() & 3u) : uint8_t(0);
            const float g = GapTo(rects, x, z);
            if (g < close + rad || g > wide) continue;
            bool hit = false;
            for (const Put& p : put) hit |= std::hypot(p.x - x, p.z - z) < (p.r + rad) * 1.05f;
            if (hit) continue;
            put.push_back({ x, z, rad });
            Record q;
            q.element = S.Find(name);
            q.a = q.b = { std::round(x), D.ground - (g > 20.f ? 1.5f : 0.f), std::round(z) };
            q.rotation = turn;
            D.items.push_back({ q, false });
            ++n;
        }
    };
    scatter(D.hills, { { "Hill_01_Large", 13.f }, { "Hill_01_Small", 8.5f } }, 4.f, 60.f, true);
    scatter(D.vulcan, { { "Hill_Vulcan_01_Large", 14.f }, { "Hill_Vulcan_01_Small", 9.f } }, 4.f, 60.f, true);
    scatter(D.giants, { { "DECO_Fir_Tree_Giant", 8.f } }, 4.f, 60.f, false);
    scatter(D.houses, { { "House_01", 5.f }, { "House_02", 6.f }, { "House_04", 10.f }, { "House_05", 5.f }, { "House_03", 6.5f } }, 3.f, 34.f, true);
    scatter(D.trees, { { "DECO_Fir_Tree", 3.f }, { "DECO_Fir_Tree_Big", 4.5f }, { "DECO_Fir_Tree_Small", 2.3f } }, 1.5f, 46.f, false);
}

std::string Cells(float x, float z, float y) {
    char b[64];
    snprintf(b, sizeof b, "%.1f %.1f %.1f", double(x / kCell), double(z / kCell), double(y));
    return b;
}
std::string Cells(Vec3 p) { return Cells(p.x, p.z, p.y); }

// Door 25: everybody is a guest there and nobody fights.
bool IsGuestLevel(const Level& lv) {
    int guests = 0, others = 0;
    for (const Record& r : lv.records) if (own::IsGuest(r.element)) ++guests; else if (r.element == 1 || r.element == 2 || r.element == 20) ++others;
    return guests > 6 && !others;
}
#include "random/blueprint_crowd.inc"

void Check(const Stock& S, const Draft& D, const Level& lv, const std::vector<char>& side, const std::vector<char>& front, BlueprintReport& rep, float& lowest) {
    const auto& el = S.el;
    const auto say = [&](const std::string& s) { if (rep.problems.size() < 40) rep.problems.push_back(s); };
    levelwalk::Limits plain = levelwalk::DefaultLimits(), moves = plain;
    plain.jumperUp = moves.jumperUp = 6.5f;   // well inside what the originals ask of a jump pad (16)
    plain.jumperGap = moves.jumperGap = 8.f;
    const float harder = float(std::clamp(D.like / 100 - 1, 0, 4));
    plain.up = 2.7f + 0.08f * harder;         // the way itself: comfortable jumps, longer ones later (the originals ask for up to 3.5 and 7)
    plain.gap = 4.8f + 0.25f * harder;
    levelwalk::Graph g, gm, gp, gd;
    std::vector<char> skip(side.size()), planned(side.size()), old(side.size());
    for (size_t i = 0; i < skip.size(); ++i) { skip[i] = side[i] || front[i]; old[i] = side[i] == 2 || front[i]; }
    // v93: the longest jumps over the plan's own pieces only. Dressing comes from a random stream that any change of the
    // plan stirs, so a checkpoint check on it came and went with lines far away; the fast way is the plan's.
    for (size_t i = 0; i < planned.size(); ++i) planned[i] = old[i] || (i < D.items.size() && D.items[i].dress);
    g.Build(lv.records, el, plain, &skip);
    gm.Build(lv.records, el, moves, &old);
    // Branches of a `dash` block: the air dash carries him 3 m farther. Whoever plays with the original moves misses a life there, never a
    // present, a checkpoint or the exit.
    const bool dashes = std::find(side.begin(), side.end(), char(2)) != side.end();
    std::vector<float> distD;
    if (dashes) {
        levelwalk::Limits far = moves;
        far.gap = moves.gap + 3.f;
        gd.Build(lv.records, el, far, &front);
        if (const int s = levelwalk::StartNode(gd, lv); s >= 0) distD = gd.Distances(s);
    }
    gp.Build(lv.records, el, moves, &planned);
    const int start = levelwalk::StartNode(g, lv), startM = levelwalk::StartNode(gm, lv), startP = levelwalk::StartNode(gp, lv);
    if (start < 0 || startM < 0 || startP < 0) { say("no floor under the start"); return; }
    const auto dist = g.Distances(start), distM = gm.Distances(startM);
    lowest = 1e9f;
    for (size_t i = 0; i < gm.Nodes().size(); ++i) if (distM[i] >= 0) lowest = std::min(lowest, gm.Nodes()[i].r.y1);
    const auto picked = [](const levelwalk::Graph& gr, const std::vector<float>& d, Vec3 p) {
        for (size_t n = 0; n < gr.Nodes().size(); ++n) {
            const Rect& b = gr.Nodes()[n].r;
            if (d[n] < 0) continue;
            const float away = levelwalk::GapXZ(b, Rect{ p.x, p.x, p.z, p.z, 0, 0 }), up = p.y - b.y1;
            if (gr.Nodes()[n].jumper && away < 4.f && up > 0.f && up < 8.f) return true;
            if (away < 1.f && up > -0.5f && up < 3.6f) return true;
            if (away < 2.6f && up > -2.f && up < 3.f) return true;   // in a jump's way
        }
        return false;
    };
    // For the designer: where the way breaks off. The easiest jump from the places reached to the rest is told, then
    // taken as possible, until every checkpoint and the exit are joined.
    bool broken = false;
    {
        std::vector<int> targets;
        for (size_t i = 0; i < lv.records.size(); ++i)
            if (const auto k = el.Of(lv.records[i].element); k == levelwalk::kSave || k == levelwalk::kExit) targets.push_back(levelwalk::TargetNode(g, lv, el, int(i)));
        std::vector<char> in(g.Nodes().size());
        for (size_t i = 0; i < in.size(); ++i) in[i] = dist[i] >= 0;
        const auto cost = [&](const levelwalk::Graph::Node& a, const levelwalk::Graph::Node& b) {
            const float gap = levelwalk::GapXZ(a.r, b.r), up = b.r.y1 - a.r.y1;
            if (a.jumper) return std::max(0.f, up - plain.jumperUp) * 3.f + std::max(0.f, gap - plain.jumperGap);
            if (up > plain.up) return (up - plain.up) * 3.f + std::max(0.f, gap - plain.gap * 0.65f);
            return std::max(0.f, gap - (up > 0 ? plain.gap * (1.f - 0.35f * up / plain.up) : plain.gap + std::min(4.f, 0.8f * std::sqrt(-up))));
        };
        for (int guard = 0; guard < 30; ++guard) {
            bool done = true;
            for (int n : targets) done = done && n >= 0 && in[size_t(n)];
            if (done) break;
            broken = true;
            float best = 1e9f;
            size_t from = 0, to = 0;
            for (size_t i = 0; i < in.size(); ++i) {
                if (!in[i]) continue;
                for (size_t j = 0; j < in.size(); ++j)
                    if (!in[j]) if (const float c = cost(g.Nodes()[i], g.Nodes()[j]); c < best) { best = c; from = i; to = j; }
            }
            if (best > 1e8f) break;
            const Rect &a = g.Nodes()[from].r, &b = g.Nodes()[to].r;
            char t[96];
            snprintf(t, sizeof t, ": %.1f m across, %.1f m up, %.1f too much", double(levelwalk::GapXZ(a, b)), double(b.y1 - a.y1), double(best));
            say("too far: " + Cells((a.x0 + a.x1) / 2, (a.z0 + a.z1) / 2, a.y1) + " -> " + Cells((b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2, b.y1) + t);
            const auto more = g.Distances(int(to));
            for (size_t i = 0; i < in.size(); ++i) if (more[i] >= 0) in[i] = 1;
        }
    }
    float last = -1.f;
    int exits = 0;
    std::vector<Vec3> landings;
    std::vector<std::pair<float, Vec3>> savesOnWay;   // v93: each checkpoint by how far along the way it is
    std::vector<int> exitWay;                         // v93: the shortest way's nodes to the exit
    std::vector<int> island(g.Nodes().size(), -1);   // floor you can walk on without a jump (steps are 1 m): cutting its corners is no landing
    for (size_t i = 0; i < island.size() && D.looks; ++i) {
        if (island[i] >= 0) continue;
        std::vector<size_t> todo{ i };
        for (island[i] = int(i); !todo.empty();) {
            const Rect& a = g.Nodes()[todo.back()].r;
            todo.pop_back();
            for (size_t j = 0; j < island.size(); ++j)
                if (const Rect& b = g.Nodes()[j].r; island[j] < 0 && levelwalk::GapXZ(a, b) < 0.5f && std::fabs(a.y1 - b.y1) < 1.35f) { island[j] = int(i); todo.push_back(j); }
        }
    }
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        const auto k = el.Of(r.element);
        const bool present = k >= levelwalk::kPresentA && k <= levelwalk::kPresentC;
        if (present) ++rep.presents[k - levelwalk::kPresentA];
        if (k == levelwalk::kEnemy && !own::IsGuest(r.element)) ++rep.creatures;
        if (side[i] == 2 && (present || k == levelwalk::kSave || k == levelwalk::kExit)) say("only the new moves reach what is at " + Cells(r.a) + ": nothing but lives there");
        if (side[i] == 2 && k == levelwalk::kLife && !picked(gd, distD, r.a)) say("life out of reach at " + Cells(r.a));
        if (side[i] == 2) continue;
        if (!broken && (present || k == levelwalk::kLife) && !(side[i] ? picked(gm, distM, r.a) : picked(g, dist, r.a))) say("present out of reach at " + Cells(r.a));
        if (k != levelwalk::kSave && k != levelwalk::kExit) continue;
        const int n = levelwalk::TargetNode(g, lv, el, int(i));
        if (n < 0 || dist[size_t(n)] < 0) { say(std::string(k == levelwalk::kSave ? "checkpoint" : "exit") + " out of reach at " + Cells(r.a)); continue; }
        if (k == levelwalk::kSave) {
            ++rep.saves;
            if (dist[size_t(n)] <= last) say("checkpoint nearer than the one before it at " + Cells(r.a));
            last = dist[size_t(n)];
            savesOnWay.push_back({ dist[size_t(n)], r.a });
            continue;
        }
        ++exits;
        rep.length = dist[size_t(n)];
        int prev = -1, from = -1;
        exitWay = g.Route(start, n);
        for (int q : exitWay) {
            const auto& node = g.Nodes()[size_t(q)];
            if (node.record == prev) continue;
            prev = node.record;
            if (from >= 0) {   // v30: where the jumps of the way come down
                const Rect &a = g.Nodes()[size_t(from)].r, &b = node.r;
                const float x = std::clamp((a.x0 + a.x1) / 2, b.x0, b.x1), z = std::clamp((a.z0 + a.z1) / 2, b.z0, b.z1);
                if (D.looks && island[size_t(from)] != island[size_t(q)]) landings.push_back({ x, b.y1, z });
            }
            from = q;
            rep.route += "(" + Cells((node.r.x0 + node.r.x1) * 0.5f, (node.r.z0 + node.r.z1) * 0.5f, node.r.y1) + ") ";
        }
    }
    // v93: the habits of the Machinations chapters, for every plan with a look. Each problem says what would fix it.
    if (D.looks && !broken && exits == 1 && !exitWay.empty()) {
        const auto nodeAt = [&](int q) { const Rect& b = g.Nodes()[size_t(q)].r; return Vec3{ (b.x0 + b.x1) / 2, b.y1, (b.z0 + b.z1) / 2 }; };
        const auto line = [](const char* cmd, Vec3 p) {
            char b[80];
            snprintf(b, sizeof b, "%s %.1f %.1f %.1f", cmd, double(p.x / kCell), double(p.z / kCell), double(p.y));
            return std::string(b);
        };
        // A checkpoint at least every 70 m of the way; the fix names a whole tile near the middle of the gap.
        constexpr float kSaveGap = 70.f;
        std::vector<int> fastWay;   // the way with the longest jumps: a checkpoint off it can be passed by (see below)
        for (size_t i = 0; i < lv.records.size() && fastWay.empty(); ++i)
            if (el.Of(lv.records[i].element) == levelwalk::kExit)
                if (const int to = levelwalk::TargetNode(gp, lv, el, int(i)); to >= 0) fastWay = gp.Route(startP, to);
        const auto onFastWay = [&](Vec3 p) {
            for (int n : fastWay)
                if (levelwalk::GapXZ(gp.Nodes()[size_t(n)].r, Rect{ p.x, p.x, p.z, p.z, 0, 0 }) + 2.f * std::fabs(gp.Nodes()[size_t(n)].r.y1 - p.y) < 4.f) return true;
            return false;
        };
        // Where no checkpoint goes: by a creature's beat (the checks below ask 5.5 m) or under a machine (4 m).
        std::vector<std::pair<Vec3, float>> keepOff;
        for (const Record& r : lv.records) {
            const std::string& n = el.Get(r.element).name;
            if (n.rfind("Hammer", 0) == 0 || n == "Buffer" || n == "Pusher_C") {
                keepOff.push_back({ { r.a.x, r.a.y - (n == "Buffer" ? 8.f : n == "Pusher_C" ? 9.f : 18.f), r.a.z }, 4.5f });
                continue;
            }
            if (el.Of(r.element) != levelwalk::kEnemy || n.find("Raven") != std::string::npos || own::IsGuest(r.element)) continue;
            std::vector<Vec3> pts = { r.a, r.b };
            if (r.path >= 0) pts = D.paths[size_t(r.path)].points;
            for (size_t i = 0; i + 1 < pts.size(); ++i)
                for (int f = 0; f <= 10; ++f) {
                    const float t = 0.1f * float(f);
                    keepOff.push_back({ { pts[i].x + (pts[i + 1].x - pts[i].x) * t, pts[i].y + (pts[i + 1].y - pts[i].y) * t, pts[i].z + (pts[i + 1].z - pts[i].z) * t }, 6.f });
                }
            if (pts.size() == 1) keepOff.push_back({ pts[0], 6.f });
        }
        const auto clearOf = [&](Vec3 p) {
            for (const auto& [k, reach] : keepOff)
                if (std::hypot(k.x - p.x, k.z - p.z) < reach && std::fabs(k.y - p.y) < 3.f) return false;
            return true;
        };
        const auto middle = [&](float from, float to) {
            const float want = (from + to) / 2;
            int best = -1;
            float score = 1e9f;
            for (int q : exitWay) {
                if (!clearOf(nodeAt(q))) continue;
                const auto& nd = g.Nodes()[size_t(q)];
                const Rect& b = nd.r;
                if (nd.jumper || b.x1 - b.x0 < 2.5f || b.z1 - b.z0 < 2.5f || !onFastWay(nodeAt(q))) continue;
                if (nd.record >= 0 && (el.Get(lv.records[size_t(nd.record)].element).Moves() || el.Of(lv.records[size_t(nd.record)].element) == levelwalk::kEnemy)) continue;
                if (nd.record >= 0) {   // no checkpoint on a trunk, on ice (one comes back sliding) or on a pad in the air
                    const std::string& on = el.Get(lv.records[size_t(nd.record)].element).name;
                    if (on.rfind("Tree", 0) == 0 || on.find("Ice") != std::string::npos || on.rfind("Platform_", 0) == 0 || on.rfind("Trap_", 0) == 0 || on.rfind("Propeller", 0) == 0 || on.find("Rotating") != std::string::npos) continue;
                }
                if (dist[size_t(q)] < from + 15.f || dist[size_t(q)] > to - 15.f) continue;   // not by either end
                if (const float s = std::fabs(dist[size_t(q)] - want); s < score) { score = s; best = q; }
            }
            return best < 0 ? std::string("(no whole tile on the way there)") : line("save", nodeAt(best));
        };
        std::sort(savesOnWay.begin(), savesOnWay.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        float before = 0.f;
        std::string from = "the start";
        for (const auto& [d, p] : savesOnWay) {
            if (d - before > kSaveGap) say(std::to_string(int(d - before)) + " m from " + from + " to the checkpoint at " + Cells(p) + " (add: " + middle(before, d) + ")");
            before = d;
            from = "the checkpoint at " + Cells(p);
        }
        if (rep.length - before > kSaveGap) say(std::to_string(int(rep.length - before)) + " m from " + from + " to the exit (add: " + middle(before, rep.length) + ")");
        if (rep.length > 200.f && savesOnWay.size() < 4) {   // and no long level with fewer than four, unless they are spread evenly: the fix splits the longest stretch
            float gapFrom = 0.f, gapTo = 0.f, prev = 0.f;
            std::string gapEnd;
            for (const auto& sv : savesOnWay) {
                if (sv.first - prev > gapTo - gapFrom) { gapFrom = prev; gapTo = sv.first; gapEnd = "the checkpoint at " + Cells(sv.second); }
                prev = sv.first;
            }
            if (rep.length - prev > gapTo - gapFrom) { gapFrom = prev; gapTo = rep.length; gapEnd = "the exit"; }
            // (not on a fork, where no tile is on every way: a checkpoint there could be passed by)
            if (const std::string fix = middle(gapFrom, gapTo); gapTo - gapFrom > 65.f && fix[0] != '(')
                say("only " + std::to_string(savesOnWay.size()) + " checkpoints in " + std::to_string(int(rep.length)) + " m, the longest stretch is " +
                    std::to_string(int(gapTo - gapFrom)) + " m up to " + gapEnd + " (add: " + fix + ")");
        }

        // A sign at every turn: where the way's heading over 15 m before and after a point differs by 55 degrees or more,
        // not inside a climb (a ring of stairs turns at every corner) and not in the first or last 12 m.
        std::vector<Vec3> pts;
        std::vector<char> whole;   // a whole tile to stand on (a sign there stands on floor, not on a pillar)
        for (int q : exitWay)
            if (pts.empty() || std::hypot(nodeAt(q).x - pts.back().x, nodeAt(q).z - pts.back().z) > 0.5f) {
                const Rect& b = g.Nodes()[size_t(q)].r;
                pts.push_back(nodeAt(q));
                whole.push_back(!g.Nodes()[size_t(q)].jumper && b.x1 - b.x0 >= 2.5f && b.z1 - b.z0 >= 2.5f);
            }
        std::vector<float> s(pts.size(), 0.f);
        for (size_t i = 1; i < pts.size(); ++i) s[i] = s[i - 1] + std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z);
        const auto along = [&](float at) {   // the point at `at` m of the way
            if (at <= 0.f) return pts.front();
            for (size_t i = 1; i < pts.size(); ++i)
                if (s[i] >= at) { const float f = (at - s[i - 1]) / std::max(1e-3f, s[i] - s[i - 1]); return Vec3{ pts[i - 1].x + (pts[i].x - pts[i - 1].x) * f, pts[i - 1].y + (pts[i].y - pts[i - 1].y) * f, pts[i - 1].z + (pts[i].z - pts[i - 1].z) * f }; }
            return pts.back();
        };
        constexpr float kLook = 15.f;
        struct Turn { float at, angle; Vec3 p; float hx, hz; };
        std::vector<Turn> turns;
        const float total = s.empty() ? 0.f : s.back();
        for (size_t i = 1; i + 1 < pts.size(); ++i) {
            if (s[i] < 12.f || s[i] > total - 12.f) continue;
            const Vec3 a = along(s[i] - kLook), m = pts[i], b = along(s[i] + kLook);
            const float ax = m.x - a.x, az = m.z - a.z, bx = b.x - m.x, bz = b.z - m.z;
            const float la = std::hypot(ax, az), lb = std::hypot(bx, bz);
            if (la < 6.f || lb < 6.f) continue;
            if (std::fabs(m.y - a.y) >= 1.5f && std::fabs(b.y - m.y) >= 1.5f) continue;   // inside a climb or a descent (a ring's corners)
            const float angle = std::acos(std::clamp((ax * bx + az * bz) / (la * lb), -1.f, 1.f)) * 57.2958f;
            if (angle < 55.f) continue;
            Vec3 stand = m;   // the whole tile nearest the turn, within 8 m of the way
            float near = 1e9f;
            for (size_t j = 0; j < pts.size(); ++j)
                if (whole[j] && std::fabs(s[j] - s[i]) < 8.f && std::fabs(s[j] - s[i]) < near) { near = std::fabs(s[j] - s[i]); stand = pts[j]; }
            if (!turns.empty() && s[i] - turns.back().at < kLook) {
                if (angle > turns.back().angle) turns.back() = { s[i], angle, stand, bx / lb, bz / lb };
                continue;
            }
            turns.push_back({ s[i], angle, stand, bx / lb, bz / lb });
        }
        for (const Turn& t : turns) {
            bool signed_ = false;
            const Vec3 turnAt = along(t.at);
            for (const Record& r : lv.records)
                for (const Vec3& q : { t.p, turnAt })
                    signed_ = signed_ || (el.Get(r.element).name == "Sign" && std::hypot(r.a.x - q.x, r.a.z - q.z) < 10.f && std::fabs(r.a.y - 1.f - q.y) < 5.f);
            if (signed_) continue;
            const bool ew = std::fabs(t.hx) >= std::fabs(t.hz);
            const char* dir = ew ? (t.hx > 0 ? "e" : "w") : (t.hz > 0 ? "n" : "s");
            const Vec3 at{ t.p.x - (ew ? 0.f : t.hz > 0 ? 1.f : -1.f), t.p.y, t.p.z + (ew ? (t.hx > 0 ? 1.f : -1.f) : 0.f) };   // a metre to the left
            say("no sign at the turn at " + Cells(t.p) + " (add: " + line((std::string("sign ") + dir).c_str(), at) + ")");
        }

        // Pale ice spikes vanish on snow; the dark ones read at a glance (see the spike command).
        for (const Record& r : lv.records) {
            if (el.Get(r.element).name.rfind("Ice_Prick", 0) != 0) continue;
            bool snow = false;
            for (const Cell& c : D.cells)
                snow = snow || (c.family == kSnow && std::fabs(c.x * kCell - r.a.x) <= 1.6f && std::fabs(c.z * kCell - r.a.z) <= 1.6f && std::fabs(c.y - r.a.y) < 1.5f);
            if (snow) say("pale ice spike on snow at " + Cells(r.a) + " (a dark spike reads better)");
        }
    }
    // Even with the longest jumps nobody passes a checkpoint by: the shortest way goes near each.
    for (size_t i = 0; i < lv.records.size() && !broken; ++i) {
        if (el.Of(lv.records[i].element) != levelwalk::kExit) continue;
        const int to = levelwalk::TargetNode(gp, lv, el, int(i));
        if (to < 0) break;
        const auto way = gp.Route(startP, to);
        for (const Record& r : lv.records) {
            if (el.Of(r.element) != levelwalk::kSave) continue;
            float best = 1e9f;
            for (int n : way) best = std::min(best, levelwalk::GapXZ(gp.Nodes()[size_t(n)].r, Rect{ r.a.x, r.a.x, r.a.z, r.a.z, 0, 0 }) + 2.f * std::fabs(gp.Nodes()[size_t(n)].r.y1 - r.a.y));
            if (best > 9.f) {
                say("the checkpoint at " + Cells(r.a) + " can be passed by (" + std::to_string(int(best)) + " m)");
                if (getenv("ROUTE")) { std::string s; for (int n : way) s += "(" + Cells((gp.Nodes()[size_t(n)].r.x0 + gp.Nodes()[size_t(n)].r.x1) / 2, (gp.Nodes()[size_t(n)].r.z0 + gp.Nodes()[size_t(n)].r.z1) / 2, gp.Nodes()[size_t(n)].r.y1) + ") "; say("   " + s); }
            }
        }
    }
    // v51: the exit ends the level only when the game takes it for the piece under Santa (0x4302C0, 0x453F1D): of the pieces
    // whose footprint he is in, the one with the smallest height difference, where one above him or level with him can win
    // over the exit. So its top is the highest thing where he can stand on it, as in the original levels (1 m over the floor).
    for (const Record& r : lv.records) {
        if (el.Of(r.element) != levelwalk::kExit) continue;
        for (const Record& o : lv.records) {
            const auto& e = el.Get(o.element);
            const auto k = el.Of(o.element);
            if (&o == &r || k == levelwalk::kEnemy || k == levelwalk::kLife || (k >= levelwalk::kPresentA && k <= levelwalk::kPresentC)) continue;
            float half = 0.5f;
            for (const levelwalk::Box& bx : e.boxes) half = std::max({ half, std::fabs(bx.ox) + bx.hx, std::fabs(bx.oz) + bx.hz });
            if (!e.Phys() && e.hasVisual) half = std::max({ half, std::fabs(e.visual.ox) + e.visual.hx, std::fabs(e.visual.oz) + e.visual.hz });
            const float reach = half + 2.6f;   // the exit's top is 4.2 m wide, Santa 0.5 m
            for (const Vec3& at : { o.a, e.Moves() ? o.b : o.a })
                if (std::fabs(at.x - r.a.x) < reach && std::fabs(at.z - r.a.z) < reach && at.y > r.a.y - 0.05f && at.y < r.a.y + 10.f) {
                    say("the exit at " + Cells(r.a) + " would not end the level: the game takes " + e.name + " at " + Cells(at) + " for the piece under Santa");
                    break;
                }
        }
    }
    if (exits != 1) say(std::to_string(exits) + " exits reachable");
    const int want[3] = { 60, 30, 10 };
    for (int k = 0; k < 3; ++k)
        if (rep.presents[k] != want[k]) say(std::string(1, char('a' + k)) + " presents: " + std::to_string(rep.presents[k]) + " of " + std::to_string(want[k]));

    // Solid pieces inside each other.
    std::vector<std::pair<Rect, int>> solid;
    std::vector<Rect> tmp;
    const auto between = [](Vec3 a, Vec3 b, float f) { return Vec3{ a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f }; };
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        const auto& e = el.Get(r.element);
        if (!e.Phys() || e.name.rfind("DECO_", 0) == 0 || e.name == "Tree_Giant_Rotating" || (e.kind == levelwalk::kEnemy && e.name.find("FirePlace") == std::string::npos) ||
            e.name.rfind("Propeller", 0) == 0 || e.name.rfind("Pusher", 0) == 0 || e.name.rfind("Hammer", 0) == 0 || e.name.rfind("Buffer", 0) == 0 || e.name.rfind("Cogwheel", 0) == 0 ||
            e.name.rfind("Swing", 0) == 0 || e.name.rfind("Ramp_", 0) == 0 || e.name.rfind("Mill_Sails", 0) == 0 || e.name.rfind("Bell", 0) == 0 || e.name == "Tower_Light" || e.name == "Tower_Belfry" || e.name.rfind("Ferris_", 0) == 0 || e.name.rfind("Carousel", 0) == 0 ||
            e.name.rfind("Vane", 0) == 0) continue;
        tmp.clear();
        for (int f = 0; f <= (e.Moves() ? 10 : 0); ++f) levelwalk::BoxesAt(e, r, between(r.a, r.b, 0.1f * float(f)), false, tmp);
        for (const Rect& b : tmp) solid.push_back({ b, int(i) });
    }
    std::set<std::pair<int, int>> told;
    for (size_t a = 0; a < solid.size(); ++a)
        for (size_t b = a + 1; b < solid.size(); ++b) {
            const Rect &p = solid[a].first, &q = solid[b].first;
            const int i = solid[a].second, j = solid[b].second;
            constexpr float m = 0.16f;
            if (i == j || !(p.x0 + m < q.x1 && q.x0 + m < p.x1 && p.z0 + m < q.z1 && q.z0 + m < p.z1 && p.y0 + m < q.y1 && q.y0 + m < p.y1)) continue;
            if (el.Of(lv.records[size_t(i)].element) == levelwalk::kExit || el.Of(lv.records[size_t(j)].element) == levelwalk::kExit) continue;   // stands in the floor, as in the game
            const Record &ri = lv.records[size_t(i)], &rj = lv.records[size_t(j)];
            const bool column = std::fabs(ri.a.x - rj.a.x) < 0.1f && std::fabs(ri.a.z - rj.a.z) < 0.1f;
            if (column && (front[size_t(i)] || front[size_t(j)] || std::fabs(ri.a.y - rj.a.y) < 0.1f)) continue;   // a floor on its own wall, a trunk and its top
            const std::string &ni = el.Get(ri.element).name, &nj = el.Get(rj.element).name;
            if (column && ni.rfind("Tree", 0) == 0 && nj.rfind("Tree", 0) == 0) continue;   // a stacked trunk
            if (ni.rfind("Stone_", 0) == 0 || nj.rfind("Stone_", 0) == 0 || ni.rfind("Mushroom_", 0) == 0 || nj.rfind("Mushroom_", 0) == 0) continue;   // half in the ground
            if ((ni == "Tower_Viaduct" && nj.rfind("Platform_Ground", 0) == 0) || (nj == "Tower_Viaduct" && ni.rfind("Platform_Ground", 0) == 0)) continue;   // a drift on the rails
            if (ni.rfind("Gift_Deco", 0) == 0 || nj.rfind("Gift_Deco", 0) == 0) continue;   // a heap of presents may lean against a wall
            if (column && (ni.rfind("Mushroom_Ice", 0) == 0 || nj.rfind("Mushroom_Ice", 0) == 0)) continue;   // stands on it
            if (ni.rfind("Capsule_", 0) == 0 && nj.rfind("Capsule_", 0) == 0) continue;
            if (ni.rfind("SnowPlat", 0) == 0 && nj.rfind("SnowPlat", 0) == 0) continue;       // slabs overlap, as in the game
            if ((ni.rfind("House_", 0) == 0 && nj.rfind("SnowPlat", 0) == 0) || (nj.rfind("House_", 0) == 0 && ni.rfind("SnowPlat", 0) == 0)) continue;   // v93: a walkway laid over a roof
            if (!told.insert({ i, j }).second) continue;
            say(el.Get(lv.records[size_t(i)].element).name + " at " + Cells(lv.records[size_t(i)].a) + " cuts into " + el.Get(lv.records[size_t(j)].element).name + " at " +
                Cells(lv.records[size_t(j)].a));
        }
    // v32: a moment to get past each machine: floor to wait on before and after it, out of reach of the next one.
    {
        std::vector<std::pair<Vec3, std::string>> machines;
        for (const Record& r : lv.records) {
            const std::string& n = el.Get(r.element).name;
            const float down = n.rfind("Hammer", 0) == 0 ? 18.f : n == "Buffer" ? 8.f : n == "Pusher_C" ? 9.f : 0.f;
            if (down <= 0.f) continue;
            const Vec3 m{ r.a.x, r.a.y - down, r.a.z };
            bool near = n != "Buffer";   // a piston well beside the way is only there to look at
            for (const Cell& c : D.cells) near = near || (c.family >= 0 && std::fabs(c.y - m.y) < 3.f && std::max(std::fabs(c.x * kCell - m.x), std::fabs(c.z * kCell - m.z)) < 4.4f);
            if (near) machines.push_back({ m, n });
        }
        for (size_t i = 0; i < machines.size(); ++i) {
            const Vec3 m = machines[i].first;
            int sides = 0;
            for (int s = 0; s < 4; ++s)
                for (const auto& [b, k] : solid) {
                    const Vec3 p{ m.x + 3.f * float(kNx[s * 2]), m.y, m.z + 3.f * float(kNz[s * 2]) };
                    if (p.x > b.x0 - 0.1f && p.x < b.x1 + 0.1f && p.z > b.z0 - 0.1f && p.z < b.z1 + 0.1f && std::fabs(p.y - b.y1) < 0.6f) { ++sides; break; }
                }
            if (sides < 2) say(machines[i].second + " at " + Cells(m) + " has no floor on both sides");
            for (size_t j = i + 1; j < machines.size(); ++j)
                if (std::hypot(machines[j].first.x - m.x, machines[j].first.z - m.z) < 5.5f && std::fabs(machines[j].first.y - m.y) < 6.f) say(machines[i].second + " at " + Cells(m) + " is too near the next machine");
            for (const Record& s : lv.records)
                if (el.Of(s.element) == levelwalk::kSave && std::hypot(s.a.x - m.x, s.a.z - m.z) < 4.f && std::fabs(s.a.y - m.y) < 6.f) say(machines[i].second + " at " + Cells(m) + " is on a checkpoint");
        }
    }
    // Creatures have a floor all along their way.
    const auto floorAt = [&](Vec3 p) {
        for (const auto& [b, i] : solid)
            if (p.x > b.x0 - 0.1f && p.x < b.x1 + 0.1f && p.z > b.z0 - 0.1f && p.z < b.z1 + 0.1f && std::fabs(p.y - b.y1) < 0.35f) return true;
        return false;
    };
    for (const Record& r : lv.records) {
        const std::string& n = el.Get(r.element).name;
        if (el.Of(r.element) != levelwalk::kEnemy || n.find("Raven") != std::string::npos || n == "Icicle_Falling" || own::IsGuest(r.element) || n.find("Prick") != std::string::npos || n.find("FirePlace") != std::string::npos) continue;
        std::vector<Vec3> pts = { r.a, r.b };
        if (r.path >= 0) pts = D.paths[size_t(r.path)].points;
        bool ok = true;
        for (size_t i = 0; i + 1 < pts.size(); ++i) for (int f = 0; f <= 10; ++f) ok = ok && floorAt(between(pts[i], pts[i + 1], 0.1f * float(f)));
        if (!ok) say(n + " walks on air at " + Cells(r.a));
        if (!D.looks) continue;   // v30: room to get up again at a checkpoint, and to land (v93: open plans too, Towers had patrols through checkpoints)
        const auto away = [&](Vec3 p) {
            float best = 1e9f;
            for (size_t i = 0; i + 1 < pts.size(); ++i)
                for (int f = 0; f <= 20; ++f)
                    if (const Vec3 q = between(pts[i], pts[i + 1], 0.05f * float(f)); std::fabs(q.y - p.y) < 3.f) best = std::min(best, std::hypot(q.x - p.x, q.z - p.z));
            return best;
        };
        bool stands = true;
        for (const Vec3& p : pts) stands = stands && std::hypot(p.x - pts[0].x, p.z - pts[0].z) < 0.5f;
        for (const Record& s : lv.records)
            if (el.Of(s.element) == levelwalk::kSave && away(s.a) < (stands ? 4.f : 5.5f)) say(n + " at " + Cells(r.a) + " is " + std::to_string(int(away(s.a))) + " m from the checkpoint at " + Cells(s.a));
        for (const Vec3& p : landings)
            if (away(p) < 2.5f) say(n + " at " + Cells(r.a) + " is where a jump lands, at " + Cells(p));
    }
    // v93: no checkpoint on a trap, which tips Santa off as he comes back, nor on a fan or a turning trunk.
    for (const Record& s : lv.records)
        if (D.looks && el.Of(s.element) == levelwalk::kSave)
            for (const Record& t : lv.records)
                if (const std::string& n = el.Get(t.element).name; (n.rfind("Trap_", 0) == 0 || n.rfind("Propeller", 0) == 0 || n.find("Rotating") != std::string::npos) &&
                    std::hypot(t.a.x - s.a.x, t.a.z - s.a.z) < 2.5f && std::fabs(t.a.y - s.a.y) < 2.f) say("the checkpoint at " + Cells(s.a) + " is on a trap or a turning piece");
    // v93: spikes hurt within their radius (elements.txt): never where a jump comes down or by a checkpoint.
    for (const Record& r : lv.records) {
        const std::string& n = el.Get(r.element).name;
        if (!D.looks || el.Of(r.element) != levelwalk::kEnemy || n.find("Prick") == std::string::npos) continue;
        const float reach = n.rfind("Ice_Prick", 0) == 0 ? 0.8f : n == "Pricks_Death" || n.rfind("Candy_Prick", 0) == 0 ? 1.6f : n == "Icicle_Falling" ? 1.3f : 2.1f;
        for (const Vec3& p : landings)
            if (std::hypot(p.x - r.a.x, p.z - r.a.z) < reach + 1.f && std::fabs(p.y - r.a.y) < 2.f) { say(n + " at " + Cells(r.a) + " is where a jump lands, at " + Cells(p)); break; }
        for (const Record& s : lv.records)
            if (el.Of(s.element) == levelwalk::kSave && std::hypot(s.a.x - r.a.x, s.a.z - r.a.z) < reach + 2.f && std::fabs(s.a.y - r.a.y) < 3.f)
                say(n + " at " + Cells(r.a) + " is by the checkpoint at " + Cells(s.a));
    }
    if (D.looks && !IsGuestLevel(lv)) rep.crowd = Crowd(S, lv, g, dist, landings, { 0.f, g.Nodes()[size_t(start)].r.y1, 0.f }, rep.length);
}
#include "random/blueprint_cut.inc"
} // namespace

bool BuildBlueprints(const levelgen::ReadFn& read, const std::string& plans, levelgen::Chapter& out, std::vector<BlueprintReport>& reports,
                     std::string& err) {
    reports.clear();
    using Words = std::vector<std::string>;
    std::vector<std::vector<Words>> levels;
    std::istringstream in(plans);
    for (std::string line; std::getline(in, line);) {
        if (const size_t h = line.find('#'); h != std::string::npos) line.resize(h);
        std::istringstream ws(line);
        Words w;
        for (std::string s; ws >> s;) w.push_back(s);
        if (w.empty()) continue;
        if (w[0] == "level") levels.emplace_back();
        if (levels.empty()) { err = "a plan starts with level"; return false; }
        levels.back().push_back(std::move(w));
    }
    if (levels.empty()) { err = "no plan"; return false; }
    int like = 101;
    for (size_t i = 1; i + 1 < levels[0][0].size(); ++i) if (levels[0][0][i] == "like") like = std::atoi(levels[0][0][i + 1].c_str());
    Stock S;
    if (!S.Load(read, like / 100, err)) return false;
    out = {};
    out.seed = 0x4E000000u + uint32_t(like / 100);
    for (const auto& lines : levels) {
        Draft D;
        BlueprintReport rep;
        Builder b(S, D);
        const Words& head = lines[0];
        D.number = head.size() > 1 ? std::atoi(head[1].c_str()) : 0;
        for (size_t i = 2; i + 1 < head.size(); ++i) {
            if (head[i] == "like") D.like = std::atoi(head[i + 1].c_str());
            else if (head[i] == "time") D.time = std::atoi(head[i + 1].c_str());
            else if (head[i] == "face") D.face = float(std::atof(head[i + 1].c_str()));
            else if (head[i] == "name") { for (size_t k = i + 1; k < head.size(); ++k) D.name += (D.name.empty() ? "" : " ") + head[k]; break; }
        }
        if (!S.src.count(D.like)) { err = "plan " + std::to_string(D.number) + ": no such level to take after"; return false; }
        try {
            for (size_t i = 1; i < lines.size(); ++i) b.Command(Reader(lines[i]));
            b.Tiles(rep);
            b.Settle();
        } catch (const std::string& s) { err = "plan " + std::to_string(D.number) + ": " + s; return false; }
        if (D.looks) {
            Dresser(S, D).Run();
            Backdrop(S, D);
            Style(S, D, rep);
            if (!D.open && rep.narrow < (D.mixed ? 30 : 60)) rep.problems.push_back("only " + std::to_string(rep.narrow) + "% of the floor is narrow");
            if (!D.open && D.mixed && rep.wide < 20) rep.problems.push_back("only " + std::to_string(rep.wide) + "% of the floor is wide");
            if (rep.nearby < 50) rep.problems.push_back("bare: " + std::to_string(rep.nearby) + " trees and houses near the way");
        } else Woods(S, D);
        const Source& base = S.src.at(D.like);
        Level lv;
        lv.version = 3;
        std::memcpy(lv.trailer, base.lv.trailer, 24);
        float top = 1.f;
        for (const Cell& c : D.cells) if (std::fabs(c.x) < 0.6f && std::fabs(c.z) < 0.6f) top = c.y;
        const uint32_t time = uint32_t(D.time);
        const Vec3 spawn{ 0.f, top + 4.f, 0.f };
        std::memcpy(lv.trailer + 4, &time, 4);
        std::memcpy(lv.trailer + 8, &spawn, 12);
        std::memcpy(lv.trailer + 20, &D.face, 4);
        lv.paths = D.paths;
        levelgen::LevelReport lr;
        Lightmap lm;
        std::map<std::string, uint32_t> pageIndex;
        std::vector<char> side, front;
        for (const Item& it : D.items) {
            Record r = it.r;
            r.kind = 1;
            r.index = -1;
            const size_t at = lv.records.size();
            std::pair<int, int> origin{ 0, -1 };
            if (auto d = S.donor.find(r.element); d != S.donor.end()) {
                origin = d->second;
                const Source& s = S.src.at(origin.first);
                for (int e : s.light[size_t(origin.second)]) {
                    LightEntry le = s.lm.entries[size_t(e)];
                    const std::string& page = s.lm.pages[le.page];
                    auto [p, fresh] = pageIndex.insert({ page, uint32_t(lm.pages.size()) });
                    if (fresh) lm.pages.push_back(page);
                    le.record = uint32_t(at);
                    le.page = p->second;
                    lm.entries.push_back(le);
                    r.index = int32_t(at);   // the game finds a piece's light by this
                }
            }
            lv.records.push_back(r);
            lr.origin.push_back(origin);
            lr.slotOf.push_back(0);
            side.push_back(char(it.side));
            front.push_back(it.front ? 1 : 0);
        }
        float lowest = 0.f;
        rep.number = D.number;
        rep.name = D.name;
        rep.records = int(lv.records.size());
        Check(S, D, lv, side, front, rep, lowest);
        std::string txt = base.txt;
        char buf[96];
        snprintf(buf, sizeof buf, "LevelDeadZoneHeightStart %.1f", double(lowest - 5.f));
        static const std::regex dz(R"(LevelDeadZoneHeightStart\s+(-?[0-9.]+))");
        std::smatch m;
        if (std::regex_search(txt, m, dz)) { const std::string t = m.prefix().str() + buf + m.suffix().str(); txt = t; }
        else txt += std::string("\r\n") + buf + "\r\n";
        lr.number = D.number;
        lr.crowd = rep.crowd;
        lr.sections = { D.name };
        lr.presents = rep.presents[0] + rep.presents[1] + rep.presents[2];
        lr.checkpoints = rep.saves;
        lr.enemies = rep.creatures;
        lr.records = rep.records;
        lr.routeOk = rep.problems.empty();
        lr.walked = lr.length = rep.length;
        lr.deadZone = lowest - 5.f;
        lr.time = D.time;
        lr.chapters = { like / 100 };
        lr.sourceLevels = { D.like };
        for (size_t i = 0; i < lm.pages.size(); ++i) {
            snprintf(buf, sizeof buf, "lmaps_%03d_%02zu", D.number, i);
            out.textures.push_back({ "textures/" + std::string(buf) + ".dds", "textures/" + lm.pages[i] + ".dds" });
            lm.pages[i] = buf;
        }
        lr.lightPages = int(lm.pages.size());
        snprintf(buf, sizeof buf, "levels/%03d", D.number);
        const std::string file = buf;
        out.files[file + ".dat"] = level::Pack(lv);
        out.files[file + ".lmd"] = level::WriteLightmap(lm);
        out.files[file + ".txt"] = txt;
        out.levels.push_back(std::move(lr));
        reports.push_back(std::move(rep));
    }
    return true;
}

bool BuildCuts(const levelgen::ReadFn& read, const std::string& plans, levelgen::Chapter& out, std::vector<CutReport>& reports, std::string& err) {
    reports.clear();
    std::vector<CutLevel> cuts;
    if (!ReadCuts(plans, cuts, err)) return false;
    Stock S;
    if (!S.Load(read, cuts[0].from / 100, err)) return false;
    out = {};
    out.seed = 0x42000000u + uint32_t(cuts[0].from / 100);
    for (const CutLevel& cut : cuts) {
        if (!S.src.count(cut.from) || cut.number < 601 || cut.number > 604) { err = "cut " + std::to_string(cut.number) + ": no such level"; return false; }
        const Source& base = S.src.at(cut.from);
        Cutter C{ S, base.lv };
        for (size_t i = 0; i < C.lv.records.size(); ++i) {
            C.origin.push_back(C.lv.records[i].kind == 1 ? std::make_pair(cut.from, int(i)) : std::make_pair(0, -1));
            C.fresh.push_back(0);
        }
        try {
            for (const auto& w : cut.lines) C.Command(Reader(w));
            C.Retile();
        } catch (const std::string& s) { err = "cut " + std::to_string(cut.number) + ": " + s; return false; }
        // The light: a piece of the original keeps its own, a new one has that of its best example, and what changed around
        // either is worked out by the relighter.
        Lightmap lm;
        std::map<std::string, uint32_t> pageIndex;
        for (size_t i = 0; i < C.lv.records.size(); ++i) {
            Record& r = C.lv.records[i];
            if (r.kind != 1) continue;
            if (C.fresh[i]) { auto d = S.donor.find(r.element); C.origin[i] = d != S.donor.end() ? d->second : std::make_pair(0, -1); }
            const auto [n, k] = C.origin[i];
            const bool lit = k >= 0 && !S.src.at(n).light[size_t(k)].empty();
            if (C.fresh[i]) r.index = lit ? int32_t(i) : -1;   // the game finds a piece's light by this
            if (!lit) continue;
            const Source& s = S.src.at(n);
            for (int e : s.light[size_t(k)]) {
                LightEntry le = s.lm.entries[size_t(e)];
                const std::string& page = s.lm.pages[le.page];
                auto [p, first] = pageIndex.insert({ page, uint32_t(lm.pages.size()) });
                if (first) lm.pages.push_back(page);
                le.record = uint32_t(i);
                le.page = p->second;
                lm.entries.push_back(le);
            }
        }
        if (cut.time) { const uint32_t t = uint32_t(cut.time); std::memcpy(C.lv.trailer + 4, &t, 4); }
        CutReport rep;
        rep.number = cut.number; rep.from = cut.from; rep.name = cut.name;
        rep.tiles = C.tiles; rep.retiled = C.retiled; rep.dropped = C.dropped; rep.moved = C.moved; rep.put = C.put; rep.foes = C.foes;
        rep.problems = C.problems;
        levelgen::LevelReport lr;
        for (const Record& r : C.lv.records) {
            const auto& e = S.el.Get(r.element);
            if (r.kind != 1) continue;
            ++lr.records;
            if (e.kind >= levelwalk::kPresentA && e.kind <= levelwalk::kPresentC) ++lr.presents;
            if (e.kind == levelwalk::kSave) ++lr.checkpoints;
            if (e.kind == levelwalk::kEnemy && e.name.find("Fire") == std::string::npos && e.name.find("Prick") == std::string::npos) ++lr.enemies;
        }
        rep.creatures = lr.enemies;
        if (lr.presents != 100) rep.problems.push_back(std::to_string(lr.presents) + " presents");
        uint32_t time = 0;
        std::memcpy(&time, C.lv.trailer + 4, 4);
        lr.number = cut.number;
        lr.sections = { std::to_string(cut.from) + (cut.lines.empty() ? "" : " cut") };
        lr.origin = C.origin;
        lr.slotOf.assign(C.lv.records.size(), 0);
        lr.routeOk = rep.problems.empty();
        lr.time = int(time);
        lr.chapters = { cut.from / 100 };
        lr.sourceLevels = { cut.from };
        char buf[96];
        for (size_t i = 0; i < lm.pages.size(); ++i) {
            snprintf(buf, sizeof buf, "lmaps_%03d_%02zu", cut.number, i);
            out.textures.push_back({ "textures/" + std::string(buf) + ".dds", "textures/" + lm.pages[i] + ".dds" });
            lm.pages[i] = buf;
        }
        lr.lightPages = int(lm.pages.size());
        snprintf(buf, sizeof buf, "levels/%03d", cut.number);
        const std::string file = buf;
        out.files[file + ".dat"] = level::Pack(C.lv);
        out.files[file + ".lmd"] = level::WriteLightmap(lm);
        out.files[file + ".txt"] = base.txt;
        out.levels.push_back(std::move(lr));
        reports.push_back(std::move(rep));
    }
    return true;
}

std::string BlueprintOf(int id) {
    if (IsCut(id)) {
        static const std::vector<const char*> cuts[1] = {
            {
#include "random/blueprints/cut1.inc"
            },
        };
        std::string s;
        if (id - kCut <= 1) for (const char* p : cuts[id - kCut - 1]) s += p;
        return s;
    }
    if (IsAdvent(id)) {
        static const std::vector<const char*> doors[7] = {
        {
#include "random/blueprints/advent1.inc"
        },
        {
#include "random/blueprints/advent2.inc"
        },
        {
#include "random/blueprints/advent3.inc"
        },
        {
#include "random/blueprints/advent4.inc"
        },
        {
#include "random/blueprints/advent5.inc"
        },
        {
#include "random/blueprints/advent6.inc"
        },
        {
#include "random/blueprints/advent7.inc"
        },
        };
        std::string all;
        for (const char* p : doors[id - kAdvent - 1]) all += p;
        return all;
    }
    static const std::vector<const char*> plans[6] = {
        {
#include "random/blueprints/home1.inc"
        },
        {
#include "random/blueprints/home2.inc"
        },
        {
#include "random/blueprints/home3.inc"
        },
        {
#include "random/blueprints/home4.inc"
        },
        {
#include "random/blueprints/home5.inc"
        },
        {
#include "random/blueprints/night.inc"
        },
    };
    std::string s;
    const int c = HardChapterOf(id), at = IsNight(id) ? (c == 1 ? 5 : 99) : IsHome(id) ? c - 1 : 99;
    if (at < 6) for (const char* p : plans[at]) s += p;
    return s;
}

bool HardExists(int id) { return id > 0 && id < kHardIds && HardVersionOf(id) != 0; }

int HardVersionOf(int id) {
    if (IsRosso(id)) return kRossoVersion;
    static const std::array<int, kHardIds> versions = [] {
        std::array<int, kHardIds> v{};
        for (int i = kNewHard + 1; i < kHardIds; ++i) {
            const std::string plan = BlueprintOf(i);
            if (plan.empty()) continue;
            uint32_t h = 2166136261u ^ uint32_t(IsCut(i) ? 77000 + kCutBuilder : IsAdvent(i) ? 1000 * kPlanBuilder + 200 + kPlanBuilderAdvent : IsHome(i) ? 1000 * kPlanBuilder + 100 + kPlanBuilder2 + kPlanBuilderHome : IsHard2(i) ? 1000 * kPlanBuilder + kPlanBuilder2 : kPlanBuilder);
            for (unsigned char ch : plan) if (ch != '\r') h = (h ^ ch) * 16777619u;
            v[size_t(i)] = int(h & 0x7FFFFFFFu) | 1;
        }
        return v;
    }();
    return id > kNewHard && id < kHardIds ? versions[size_t(id)] : 0;
}

unsigned HardFingerprint() {
    uint32_t h = 7;
    for (int base : { kHome, kAdvent })
        for (int c = 1; c <= (base == kAdvent ? 7 : 5); ++c) h = h * 16777619u ^ uint32_t(HardVersionOf(base + c));
    return h;
}

std::string HardChapterTitle(int id) {
    static const char* const home[5] = { "Sunset Town", "Midnight Lake", "Stormy Ridge", "Northern Lights", "Christmas Morning" };
    static const char* const advent[7] = { "Village Eve", "Whispering Woods", "Frozen Peaks", "Toy Works", "Snowbound Castle", "Christmas Eve", "Christmas Day" };
    static const char* const rosso[6] = { "Carrot Meadows", "Misty Pines", "Giant Woods", "Old Walls", "Beanstalk Heights", "Easter Garden" };   // ours: his game had none
    if (IsRosso(id)) return rosso[std::clamp(id - kRosso - 1, 0, 5)];
    if (IsNight(id)) return HardExists(id) ? "Long Night" : "";
    if (IsCut(id)) return HardExists(id) ? "Chapter " + std::to_string(HardChapterOf(id)) : "";   // (the menus have the game's own name for it)
    if (IsAdvent(id)) return advent[id - kAdvent - 1];
    return IsHome(id) ? home[HardChapterOf(id) - 1] : "";
}

std::string HardLevelNames(int id) {
    std::string names;
    if (IsAdvent(id) && HardExists(id)) for (int i = 1; i < FirstLevelOf(id); ++i) names += i > 1 ? ", -" : "-";
    if (IsRosso(id)) {   // by the four places of a chapter; "-": none there (FirstLevelOf)
        static const char* const rosso[6] = { "First Carrots, The Spiky Path, Fallen Logs, Hedgehog Hill", "Into the Pines, The Stake Field, The Giant Carrots, Timber Trail",
                                              "Between Giants, Up the Trunk, The Forest Wall, Toadstool Hill", "Crumbling Steps, Under the Wall, The Snowy Pass, First Vines",
                                              "-, -, Climbing Vines, Flower Crowns", "-, Egg Hunt, Egg Bridges, Mushroom Meadow" };
        return rosso[std::clamp(id - kRosso - 1, 0, 5)];
    }
    std::istringstream in(IsNewHard(id) ? BlueprintOf(id) : std::string());
    int n = 0;
    for (std::string line; std::getline(in, line);) {
        if (IsCut(id)) {   // a level that was changed has a name, the others go by their number
            if (line.rfind("cut ", 0) != 0) continue;
            const size_t name = line.find(" name ");
            std::string own = name != std::string::npos ? line.substr(name + 6) : "Level " + std::to_string(HardChapterOf(id)) + "-" + std::to_string(n + 1);
            while (!own.empty() && (own.back() == '\r' || own.back() == ' ')) own.pop_back();
            names += (n++ ? ", " : "") + own;
            continue;
        }
        if (line.rfind("level ", 0) != 0) continue;
        const size_t at = line.find(" name ");
        if (at != std::string::npos) names += (names.empty() ? "" : ", ") + line.substr(at + 6);
    }
    while (!names.empty() && (names.back() == '\r' || names.back() == ' ')) names.pop_back();
    return names;
}

} // namespace scit::random
