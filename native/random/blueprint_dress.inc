// v30: the look along the way, taken from the originals (included by blueprint.cpp, inside its namespace).
//
// The originals are ribbons: mushrooms, stones and snow heaps lie on the path, trees and houses stand right beside it with
// their feet below it, fences run where there is nothing to jump to. A plan asks for it with "look"; plans without it
// come out as they always did.

struct Dresser {
    const Stock& S;
    Draft& D;
    std::mt19937 rng;
    struct Foot { Rect r; float gap; int part; bool flat; };   // what scenery keeps away from; part: joined floor (-1 a single place); flat: only a spot to keep clear
    std::vector<Foot> ways;
    std::vector<Vec3> keep;         // nothing solid near these: creatures' ways, checkpoints, jump pads, the start
    std::vector<Vec3> lamps;
    std::vector<Rect> put;          // scenery placed
    std::map<std::tuple<int, int, int>, size_t> at;
    std::vector<int> part;          // per cell: which joined floor it belongs to

    Dresser(const Stock& s, Draft& d) : S(s), D(d), rng(d.woodSeed * 104729u + uint32_t(d.number)) {}

    float Unit() { return float(rng() % 100000u) / 100000.f; }
    float Between(float a, float b) { return a + (b - a) * Unit(); }
    static std::tuple<int, int, int> Key(float x, float z, float y) { return { int(std::lround(x * 20)), int(std::lround(z * 20)), int(std::lround(y * 10)) }; }
    static Vec3 Dir(int side) { return { float(kNx[side * 2]), 0.f, float(kNz[side * 2]) }; }
    static Rect Around(float x, float z, float half, float y0, float y1) { return { x - half, x + half, z - half, z + half, y0, y1 }; }

    void Add(const char* name, Vec3 p, int turn) {
        Record q;
        q.element = S.Find(name);
        q.a = q.b = p;
        q.rotation = uint8_t(turn & 3);
        D.items.push_back({ q, false, false, true });
    }

    void Parts() {
        part.assign(D.cells.size(), -1);
        int parts = 0;
        for (size_t s = 0; s < D.cells.size(); ++s) {
            if (part[s] >= 0 || D.cells[s].family < 0) continue;
            std::vector<size_t> todo{ s };
            part[s] = parts;
            while (!todo.empty()) {
                const Cell c = D.cells[todo.back()];
                todo.pop_back();
                for (size_t k = 0; k < D.cells.size(); ++k) {
                    const Cell& o = D.cells[k];
                    if (part[k] >= 0 || o.family < 0 || std::fabs(o.y - c.y) > 1.3f || std::fabs(o.x - c.x) + std::fabs(o.z - c.z) > 1.1f) continue;
                    part[k] = parts;
                    todo.push_back(k);
                }
            }
            ++parts;
        }
    }
    // Floors that aren't joined: the shortest way across between them is a jump, and stays clear.
    void Jumps() {
        std::map<std::pair<int, int>, std::tuple<float, size_t, size_t>> best;
        for (size_t i = 0; i < D.cells.size(); ++i)
            for (size_t k = i + 1; k < D.cells.size(); ++k) {
                if (part[i] < 0 || part[k] < 0 || part[i] == part[k]) continue;
                const Cell &a = D.cells[i], &b = D.cells[k];
                const float d = std::hypot(a.x - b.x, a.z - b.z);
                if (d > 3.8f || std::fabs(a.y - b.y) > 6.f) continue;
                auto [it, fresh] = best.insert({ { std::min(part[i], part[k]), std::max(part[i], part[k]) }, { d, i, k } });
                if (!fresh && d < std::get<0>(it->second)) it->second = { d, i, k };
            }
        for (const auto& [p, b] : best) {
            const Cell &a = D.cells[std::get<1>(b)], &c = D.cells[std::get<2>(b)];
            for (int f = 1; f < 8; ++f) {
                const float t = float(f) / 8.f, x = (a.x + (c.x - a.x) * t) * kCell, z = (a.z + (c.z - a.z) * t) * kCell, y = std::max(a.y, c.y);
                ways.push_back({ Around(x, z, 1.2f, y - 2, y + 4), 1.2f, -1, true });
            }
        }
    }

    void Gather() {
        Parts();
        std::vector<Rect> tmp;
        for (size_t i = 0; i < D.cells.size(); ++i) if (D.cells[i].family >= 0) at[Key(D.cells[i].x, D.cells[i].z, D.cells[i].y)] = i;
        for (const Item& i : D.items) {
            const auto& e = S.el.Get(i.r.element);
            const std::string& n = e.name;
            if (n == "Collect_Waypoint" || n == "Platform_Exit" || n == "Sign" || S.el.Get(i.r.element).cls == "Jumper") keep.push_back(i.r.a);
            if (n.rfind("Collect_", 0) == 0) { ways.push_back({ Around(i.r.a.x, i.r.a.z, 0.6f, i.r.a.y - 1.f, i.r.a.y + 1.f), 0.4f, -1, true }); continue; }
            if (e.kind == levelwalk::kEnemy) {
                std::vector<Vec3> pts = { i.r.a, i.r.b };
                if (i.r.path >= 0) pts = D.paths[size_t(i.r.path)].points;
                for (size_t k = 0; k + 1 < pts.size(); ++k)
                    for (int f = 0; f <= 12; ++f) {
                        const float t = float(f) / 12.f;
                        const Vec3 p{ pts[k].x + (pts[k + 1].x - pts[k].x) * t, pts[k].y + (pts[k + 1].y - pts[k].y) * t, pts[k].z + (pts[k + 1].z - pts[k].z) * t };
                        keep.push_back(p);
                        ways.push_back({ Around(p.x, p.z, 1.f, p.y - 1.f, p.y + 2.f), 0.5f, -1, true });
                    }
            }
            if (!e.Phys() || i.front) continue;
            tmp.clear();
            levelwalk::BoxesAt(e, i.r, i.r.a, false, tmp);
            const auto cell = at.find(Key(i.r.a.x / kCell, i.r.a.z / kCell, i.r.a.y));
            const bool own = cell != at.end(), deco = n.rfind("DECO_", 0) == 0;
            const bool sweeps = n.rfind("Propeller", 0) == 0 || n.rfind("Pusher", 0) == 0 || n.find("Rotating") != std::string::npos;
            for (const Rect& b : tmp) ways.push_back({ b, own || deco ? 0.f : sweeps ? 4.f : 3.2f, own ? part[cell->second] : -1, deco });
        }
        for (const Vec3& p : D.clear) ways.push_back({ Around(p.x, p.z, 2.f, -1e3f, 1e3f), 2.f, -1, true });
        keep.push_back({ 0, 0, 0 });
        Jumps();
    }

    int Edges(const Cell& c) const {
        int m = 0;
        for (int s = 0; s < 4; ++s) if (at.count(Key(c.x + float(kNx[s * 2]), c.z + float(kNz[s * 2]), c.y))) m |= 1 << s;
        return m;
    }
    // Something to jump or step to on that side: no fence, stone or lantern in the way.
    bool Leads(const Cell& c, int side) const {
        const float cx = c.x * kCell, cz = c.z * kCell;
        const Vec3 d = Dir(side);
        const int own = part[at.at(Key(c.x, c.z, c.y))];
        for (const Foot& f : ways) {
            if (f.flat || f.r.y1 > c.y + 8.f || f.r.y1 < c.y - 14.f) continue;
            const float x = std::clamp(cx + d.x * 3.f, f.r.x0, f.r.x1), z = std::clamp(cz + d.z * 3.f, f.r.z0, f.r.z1);
            const float out = (x - cx) * d.x + (z - cz) * d.z, off = std::fabs((x - cx) * d.z) + std::fabs((z - cz) * d.x);
            if (f.part == own ? out > 1.7f && out < 3.2f && off < 1.2f : out > 1.4f && out < 10.5f && off < 4.2f) return true;
        }
        return false;
    }
    bool Free(const Rect& r, float more = 0.f, float top = 1e9f) const {   // a footprint that stays off every way, at any height; what ends well below may come closer
        for (const Foot& f : ways) {
            const float g = (top < f.r.y1 - 1.f ? std::min(f.gap, 0.3f) : f.gap) + more;
            if (r.x0 < f.r.x1 + g && r.x1 > f.r.x0 - g && r.z0 < f.r.z1 + g && r.z1 > f.r.z0 - g) return false;
        }
        return true;
    }
    bool Alone(const Rect& r) const {
        for (const Rect& p : put) if (r.x0 < p.x1 && r.x1 > p.x0 && r.z0 < p.z1 && r.z1 > p.z0 && r.y0 < p.y1 && r.y1 > p.y0) return false;
        return true;
    }

    // What lay on a tile with the same edges in the originals, turned the same way.
    void OnTiles() {
        static const float kOften[] = { 0.f, 0.55f, 0.9f, 0.4f, 0.45f, 0.5f, 0.6f, 0.7f, 0.35f, 0.6f };
        for (const Cell& c : D.cells) {
            if (c.family < 0 || !c.look || c.family == kIce || c.family == kStoneIce || c.family == kIron) continue;
            const int group = c.family == kGrass ? 0 : 1, m = Edges(c);
            const auto [shape, k] = Shape(m);
            if (Unit() > kOften[c.look]) continue;
            auto it = S.clusters.find(group * 16 + shape);
            if (it == S.clusters.end() || it->second.empty()) it = S.clusters.find(group * 16 + 15);
            if (it == S.clusters.end()) continue;
            const int back = (4 - k) & 3;
            for (const auto& d : it->second[rng() % it->second.size()]) {
                if (c.family == kStone && d.name.rfind("SnowHeap", 0) != 0) continue;   // no mushrooms on a pavement
                float x = d.x, z = d.z;
                for (int t = 0; t < back; ++t) { const float n = x; x = z; z = -n; }
                if (std::fabs(x) > 1.35f || std::fabs(z) > 1.35f) continue;
                const Vec3 p{ c.x * kCell + x, c.y, c.z * kCell + z };
                bool atExit = false;   // v51: nothing on or against the exit
                for (const Item& i : D.items) atExit = atExit || (!i.dress && S.el.Get(i.r.element).name == "Platform_Exit" && std::hypot(i.r.a.x - p.x, i.r.a.z - p.z) < 3.6f && std::fabs(i.r.a.y - p.y) < 4.f);
                if (atExit) continue;
                if (d.solid) {
                    if (c.side || shape == 0 || shape == 1 || shape == 5 || (std::fabs(x) < 0.7f && std::fabs(z) < 0.7f)) continue;   // never on a narrow path
                    bool ok = true;
                    for (Vec3 q : keep) ok = ok && !(std::hypot(q.x - p.x, q.z - p.z) < 2.4f && std::fabs(q.y - p.y) < 5.f);
                    for (const Foot& f : ways)
                        ok = ok && !(f.flat && p.x > f.r.x0 - 0.9f && p.x < f.r.x1 + 0.9f && p.z > f.r.z0 - 0.9f && p.z < f.r.z1 + 0.9f && p.y < f.r.y1 && p.y + 2.f > f.r.y0);
                    for (int s = 0; s < 4 && ok; ++s) ok = (m >> s & 1) || !Leads(c, s);
                    if (!ok) continue;
                }
                Add(d.name.c_str(), p, d.turn + back);
            }
        }
    }

    // Fences in runs, and a lantern now and then, only along sides that lead nowhere.
    void Edging() {
        static const float kFence[] = { 0.f, 0.22f, 0.f, 0.55f, 0.3f, 0.85f, 0.12f, 0.2f, 0.6f, 0.45f }, kLamp[] = { 0.f, 0.f, 0.f, 0.2f, 0.1f, 0.13f, 0.f, 0.f, 0.2f, 0.7f };
        for (const Cell& c : D.cells) {
            if (c.family < 0 || !c.look || c.side || (c.family == kIron && c.look != 8)) continue;
            const int m = Edges(c);
            if (!m) continue;   // a single place to land on stays empty
            for (int s = 0; s < 4; ++s) {
                if ((m >> s & 1) || Leads(c, s)) continue;
                const bool alongX = s == 1 || s == 3;
                const float run = std::floor((alongX ? c.x : c.z) / 4.f), line = alongX ? c.z : c.x;
                const uint32_t h = ((uint32_t(int(run * 131) + int(line * 8) * 17 + s * 7 + int(c.y * 3) * 5 + 90000) + D.woodSeed * 97u) * 2654435761u) >> 12;
                if (float(h % 1000u) / 1000.f < (D.fences >= 0.f ? D.fences : kFence[c.look])) Add(c.family == kIron ? "DECO_IronFence" : "DECO_Fence", { c.x * kCell, c.y, c.z * kCell }, ((c.family == kIron ? 0 : 3) - s) & 3);
                if (Unit() >= (D.lamps >= 0.f ? D.lamps : kLamp[c.look])) continue;
                const Vec3 d = Dir(s);
                const Vec3 p{ c.x * kCell + d.x * 1.1f, c.y + 1.f, c.z * kCell + d.z * 1.1f };
                bool ok = true;
                for (Vec3 l : lamps) ok = ok && std::hypot(l.x - p.x, l.z - p.z) > 8.f;
                for (Vec3 q : keep) ok = ok && !(std::hypot(q.x - p.x, q.z - p.z) < 1.7f && std::fabs(q.y - p.y) < 5.f);
                if (!ok) continue;
                Add("DECO_Lantern", p, 0);
                lamps.push_back(p);
            }
        }
    }

    bool Tree(float x, float z, float y, int kind) {
        static const char* const kName[] = { "DECO_Fir_Tree_Small", "DECO_Fir_Tree", "DECO_Fir_Tree_Big" };
        static const float kRad[] = { 2.3f, 3.05f, 4.5f };
        const float r = kRad[kind];
        x = std::round(x * 2) / 2;
        z = std::round(z * 2) / 2;
        const Rect own = Around(x, z, r * 0.55f, y - 2.f, y + 4.f);
        if (!Free(Around(x, z, r * 0.5f, 0, 0)) || !Alone(own)) return false;
        put.push_back(own);
        Add(kName[kind], { x, y, z }, 0);
        return true;
    }
    // Deterministic roll that never perturbs rng() so existing chapters keep their exact house/tree layouts.
    float HashRoll(float x, float z, uint32_t salt) const {
        uint32_t h = uint32_t(int(std::lround(x * 13.f))) * 73856093u ^ uint32_t(int(std::lround(z * 13.f))) * 19349663u ^ (D.woodSeed * 83492791u) ^ salt;
        h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15;
        return float(h % 10000u) / 10000.f;
    }
    bool House(float x, float z, float y, int kind, int turn, bool solid) {   // solid ones can be stood on: only right beside the way
        static const char* const kReal[] = { "House_01", "House_02", "House_05", "House_03" };
        static const char* const kPaint[] = { "House_Deco_01", "House_Deco_02", "House_Deco_03", "House_Deco_04" };
        static const float kHalfReal[] = { 3.8f, 4.3f, 3.5f, 6.f }, kHalfPaint[] = { 3.8f, 4.3f, 4.3f, 6.8f };
        const float h = solid ? kHalfReal[kind] : kHalfPaint[kind];
        x = std::round(x);
        z = std::round(z);
        const Rect own = Around(x, z, h + 0.3f, y - 7.f, y + 12.f);
        if (!Free(Around(x, z, h, 0, 0), 0.15f, solid ? 1e9f : y + 6.f) || !Alone(own)) return false;
        put.push_back(own);
        Add(solid ? kReal[kind] : kPaint[kind], { x, y, z }, turn);
        if (solid && HashRoll(x, z, 0x111u) < 0.35f) Add("Smoke", { x, y + 7.5f, z }, 0);
        return true;
    }
    void Column(float x, float z, float top, int size) {   // a cut trunk, down into the dark
        static const char* const kMid[] = { "Tree_Small", "Tree", "Tree_Big" };
        static const char* const kEnd[] = { "Tree_End_Small", "Tree_End", "Tree_End_Big" };
        static const char* const kTop[] = { "Tree_Top_Small", "Tree_Top", "Tree_Top_Big" };
        static const float kLong[] = { 8.f, 12.f, 16.f }, kHalf[] = { 2.2f, 3.3f, 4.3f };
        x = std::round(x);
        z = std::round(z);
        const Rect own = Around(x, z, kHalf[size], -1e3f, 1e3f);
        if (!Free(Around(x, z, kHalf[size], 0, 0), 1.2f) || !Alone(own)) return;
        put.push_back(own);
        Add(kTop[size], { x, top, z }, 0);
        float y = top;
        for (int i = 0; i < 2; ++i, y -= kLong[size]) Add(kMid[size], { x, y, z }, 0);
        Add(kEnd[size], { x, y, z }, 0);
    }

    void Put(const char* name, float x, float z, float y, float half, float up, int turn) {   // v32: anything else that stands alone
        x = std::round(x * 2) / 2;
        z = std::round(z * 2) / 2;
        y = std::round(y * 2) / 2;
        const Rect own = Around(x, z, half, y - 3.f, y + up);
        if (!Free(Around(x, z, half, 0, 0), 0.2f, y + up) || !Alone(own)) return;
        put.push_back(own);
        Add(name, { x, y, z }, turn);
    }
    void IceMushroom(float x, float z, float top) {   // on a snowy boulder
        static const char* const kName[] = { "Mushroom_Ice_A", "Mushroom_Ice_B", "Mushroom_Ice_C" };
        static const float kTop[] = { 3.1f, 4.7f, 6.4f }, kHalf[] = { 2.9f, 4.4f, 5.8f };
        const int k = std::min(2, int(rng() % 6) / 2);
        x = std::round(x);
        z = std::round(z);
        for (int k2 = 0; k2 < 2; ++k2)   // never a step from one part of the way up to another
            for (const Cell& c : D.cells)
                if (c.family >= 0 && std::hypot(c.x * kCell - x, c.z * kCell - z) < 22.f && c.y > top + 1.f && c.y < top + 6.f) top = c.y - 6.f;
        const float y = std::round(top - kTop[k]);
        const Rect own = Around(x, z, kHalf[k], y - 4.f, top + 1.f);
        if (!Free(Around(x, z, kHalf[k], 0, 0), 0.4f) || !Alone(own)) return;
        put.push_back(own);
        Add(k ? "Platform_Snow_Large" : "Platform_Snow_Small", { x, y, z }, 0);
        Add(kName[k], { x, y, z }, int(rng() & 3));
    }

    void Beside(float px, float pz, float y, float out, int s, int look) {
        const Vec3 d = Dir(s);
        const auto place = [&](float far, float side) { return std::pair<float, float>{ px + d.x * far + d.z * side, pz + d.z * far + d.x * side }; };
        const auto tree = [&](float near, float wide, float low, float high, int kinds) {
            for (int t = 0; t < 5; ++t) {
                const int kind = std::min(kinds - 1, int(Unit() * float(kinds)));
                const auto [x, z] = place(out + near + float(kind) * 0.7f + wide * Unit(), Between(-2.2f, 2.2f));
                if (Tree(x, z, y - Between(low, high), kind)) return;
            }
        };
        const auto painted = [&](float near, float wide, float side, float low, float high) {
            const auto [x, z] = place(out + near + wide * Unit(), Between(-side, side));
            const float down = Between(low, high);
            const int kind = int(rng() % 4), turn = int(rng() & 3);
            House(x, z, y - down, kind, turn, false);
        };
        const auto accent = [&](const char* name, float x, float z, float ay, float half, float up, int turn) {
            x = std::round(x * 2) / 2;
            z = std::round(z * 2) / 2;
            ay = std::round(ay * 2) / 2;
            const Rect own = Around(x, z, half, ay - 3.f, ay + up);
            if (!Free(Around(x, z, half, 0, 0), 0.2f, ay + up) || !Alone(own)) return;
            Add(name, { x, ay, z }, turn);
        };
        const auto torchAt = [&](float far, float chance, uint32_t salt) {
            if (HashRoll(px, pz, salt) >= chance) return;
            const auto [x, z] = place(out + far, 0.f);
            accent("Torch", x, z, y + 0.1f, 0.5f, 2.5f, 0);
        };
        switch (look) {
        case 1:   // forest
            if (Unit() < 0.85f) tree(1.2f, 1.8f, 0.5f, 2.8f, 3);
            if (Unit() < 0.6f) tree(5.f, 5.f, 1.5f, 5.f, 3);
            if (Unit() < 0.06f) {
                const auto [x, z] = place(out + 6.f + 5.f * Unit(), Between(-2, 2));
                const float top = y + Between(-5.f, 7.f);
                Column(x, z, top, int(rng() % 3));
            }
            if (HashRoll(px, pz, 0x201u) < 0.08f) {
                const auto [x, z] = place(out + 6.5f, 0.f);
                accent("Mushroom_Tree", x, z, y - 2.f, 2.2f, 5.5f, int(HashRoll(x, z, 0x202u) * 4.f));
            }
            break;
        case 2:   // clearing: open, with the forest further back
            if (Unit() < 0.35f) tree(1.2f, 2.5f, 1.f, 3.f, 2);
            if (Unit() < 0.7f) tree(6.f, 7.f, 2.f, 6.f, 3);
            break;
        case 3:     // street
        case 5: {   // yard
            static const float kHalf[] = { 3.8f, 4.3f, 3.5f };
            const bool yard = look == 5;
            if (Unit() < (yard ? 0.22f : 0.6f))
                for (int t = 0; t < 4; ++t) {
                    const int dice = int(rng() % 12), kind = dice < 6 ? 0 : dice < 11 ? 1 : 2, turn = int(rng() & 3);   // few towers: they would stand in the camera's way
                    const auto [x, z] = place(out + kHalf[kind] + (kind == 2 ? 3.f : 1.2f) + 1.2f * Unit(), Between(-1.5f, 1.5f));
                    if (House(x, z, y - Between(0.5f, 2.5f), kind, turn, true)) break;
                }
            if (Unit() < (yard ? 0.6f : 0.25f)) tree(1.1f, 1.5f, 0.3f, 2.f, 2);
            if (Unit() < 0.4f) painted(12.f, 8.f, 4.f, 3.f, 7.f);
            torchAt(1.5f, yard ? 0.08f : 0.05f, 0x301u);
            break;
        }
        case 4:   // over the roofs: the town lies below
            for (int t = 0; t < 2; ++t) if (Unit() < 0.7f) painted(2.5f, 7.f, 4.f, 7.f, 9.5f);
            if (Unit() < 0.35f) painted(15.f, 9.f, 4.f, 8.f, 13.f);
            if (Unit() < 0.2f) {
                auto [x, z] = place(out + 1.6f + 1.2f * Unit(), Between(-1, 1));
                x = std::round(x * 2) / 2;
                z = std::round(z * 2) / 2;
                const Rect own = Around(x, z, 0.8f, y - 7.f, y + 1.f);
                if (Free(Around(x, z, 0.7f, 0, 0), 0.5f) && Alone(own)) {
                    put.push_back(own);
                    const float cy = y - Between(0.5f, 2.5f);
                    Add("Kamin", { x, cy, z }, 0);
                    if (HashRoll(x, z, 0x401u) < 0.65f) Add("Smoke", { x, cy + 2.4f, z }, 0);
                }
            }
            break;
        case 6:   // cave: ice mushrooms on boulders beside the way, giant ones deep below
            if (Unit() < 0.5f) { const auto [x, z] = place(out + 4.5f + 3.f * Unit(), Between(-2, 2)); IceMushroom(x, z, y - Between(0.f, 3.f)); }
            if (Unit() < 0.3f) tree(1.2f, 2.f, 1.5f, 4.f, 2);
            if (Unit() < 0.35f) { const auto [x, z] = place(out + 7.f + 5.f * Unit(), Between(-4, 4)); Put("Mushroom_Ice_Deco_Big", x, z, y - Between(10.f, 14.f), 4.8f, 6.8f, int(rng() & 3)); }
            if (Unit() < 0.25f) { const auto [x, z] = place(out + 13.f + 8.f * Unit(), Between(-5, 5)); Put("Mushroom_Ice_Deco_Giant", x, z, y - Between(14.f, 19.f), 7.6f, 11.1f, int(rng() & 3)); }
            torchAt(2.8f, 0.08f, 0x601u);
            break;
        case 7:   // ridge: bare trees, a few firs, boulders and hills far down
            if (Unit() < 0.65f) { const auto [x, z] = place(out + 1.8f + 3.f * Unit(), Between(-2, 2)); Put("Deco_DeadTree", x, z, y - Between(2.f, 6.f), 1.6f, 6.8f, int(rng() & 3)); }
            if (Unit() < 0.5f) { const auto [x, z] = place(out + 3.5f + 5.f * Unit(), Between(-3, 3)); Put("Deco_DeadTree_Big", x, z, y - Between(5.f, 10.f), 2.4f, 10.2f, int(rng() & 3)); }
            if (Unit() < 0.3f) tree(1.5f, 4.f, 2.f, 6.f, 3);
            if (Unit() < 0.12f) { const auto [x, z] = place(out + 11.f + 6.f * Unit(), Between(-4, 4)); Put("Hill_01_Small", x, z, y - Between(17.f, 24.f), 8.5f, 14.f, int(rng() & 3)); }
            torchAt(2.0f, 0.06f, 0x701u);
            break;
        case 8: {   // works: wheels that turn beside the way, chimneys, smoke, warning signs, the town's roofs below
            const bool alongX = s == 1 || s == 3;   // the way runs along x there, and so does the wheel
            if (Unit() < 0.22f) {
                const bool big = Unit() < 0.6f, left = Unit() < 0.5f;
                const float half = big ? 7.8f : 3.9f, thick = big ? 1.8f : 0.9f, mid = y - (big ? Between(4.f, 7.f) : Between(0.5f, 2.5f));
                const auto [wx, wz] = place(out + thick + 1.6f + 1.5f * Unit(), Between(-1.5f, 1.5f));
                const float x = std::round(wx * 2) / 2, z = std::round(wz * 2) / 2;
                const Rect own{ x - (alongX ? half : thick), x + (alongX ? half : thick), z - (alongX ? thick : half), z + (alongX ? thick : half), mid - half, mid + half };
                if ((big || alongX) && Free(own, 0.3f) && Alone(own)) {
                    put.push_back(own);
                    Add((std::string(big ? "Cogwheel_Vertical_" : "Cogwheel_Little_Vertical_") + (left ? "Left" : "Right") + (alongX ? "" : "_X")).c_str(), { x, mid, z }, 0);
                }
            }
            if (Unit() < 0.55f) painted(2.5f, 7.f, 4.f, 9.f, 12.f);
            if (Unit() < 0.3f) painted(13.f, 9.f, 4.f, 10.f, 14.f);
            if (Unit() < 0.2f) {
                const auto [x, z] = place(out + 1.8f + 1.5f * Unit(), Between(-1, 1));
                const float cy = y - Between(0.f, 2.f);
                Put("Kamin", x, z, cy, 0.8f, 2.f, 0);
                if (HashRoll(x, z, 0x801u) < 0.7f) Add("Smoke", { std::round(x * 2) / 2, std::round(cy * 2) / 2 + 2.4f, std::round(z * 2) / 2 }, 0);
            }
            break;
        }
        case 9: {   // v50, home: houses and firs close by, smoke, warm torches and lanterns all along (Edging)
            static const float kHalf[] = { 3.8f, 4.3f };
            if (Unit() < 0.4f)
                for (int t = 0; t < 4; ++t) {
                    const int kind = int(rng() % 2), turn = int(rng() & 3);
                    const auto [x, z] = place(out + kHalf[kind] + 1.4f + 1.5f * Unit(), Between(-1.5f, 1.5f));
                    if (House(x, z, y - Between(0.5f, 2.f), kind, turn, true)) break;
                }
            if (Unit() < 0.5f) tree(1.1f, 2.f, 0.3f, 2.f, 3);
            if (Unit() < 0.4f) painted(11.f, 9.f, 4.f, 2.f, 6.f);
            torchAt(1.4f, 0.07f, 0x901u);
            break;
        }
        default: break;
        }
    }
    void Hug() {
        for (const Cell& c : D.cells) {
            if (c.family < 0 || !c.look) continue;
            const int m = Edges(c);
            for (int s = 0; s < 4; ++s) if (!(m >> s & 1)) Beside(c.x * kCell, c.z * kCell, c.y, 1.5f, s, c.look);
        }
        const size_t n = D.items.size();
        for (size_t i = 0; i < n; ++i) {
            const Item it = D.items[i];
            if (it.look) for (int s = 0; s < 4; ++s) Beside(it.r.a.x, it.r.a.z, it.r.a.y, 4.6f, s, it.look);
        }
    }

    void Run() {
        Gather();
        OnTiles();
        Edging();
        Hug();
    }
};

// Hills, giant firs and far trees for levels with a look: on the height of the way they stand beside.
void Backdrop(const Stock& S, Draft& D) {
    struct Way { float x, z, y; };
    std::vector<Way> ways;
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    const auto way = [&](float x, float z, float y) {
        ways.push_back({ x, z, y });
        x0 = std::min(x0, x); x1 = std::max(x1, x); z0 = std::min(z0, z); z1 = std::max(z1, z);
    };
    for (const Cell& c : D.cells) if (c.family >= 0) way(c.x * kCell, c.z * kCell, c.y);
    for (const Item& i : D.items) if (!i.dress && !i.front && S.el.Get(i.r.element).Standable()) way(i.r.a.x, i.r.a.z, i.r.a.y);
    for (const Vec3& p : D.clear) way(p.x, p.z, 1e3f);
    std::mt19937 rng(D.woodSeed * 7919u + 23u);
    const auto unit = [&] { return float(rng() % 100000u) / 100000.f; };
    struct Put { float x, z, r; };
    std::vector<Put> put;
    for (const Item& i : D.items) if (const auto& e = S.el.Get(i.r.element); i.dress && e.hasVisual && e.visual.hx > 1.5f) put.push_back({ i.r.a.x, i.r.a.z, e.visual.hx * 0.7f });
    struct Kind { const char* name; float rad, down, vary; };
    const auto scatter = [&](int want, std::vector<Kind> kinds, float close, float wide, bool turned) {
        for (int tries = 0, n = 0; n < want && tries < want * 120; ++tries) {
            const Kind& k = kinds[rng() % kinds.size()];
            const float x = x0 - wide + unit() * (x1 - x0 + 2 * wide), z = z0 - wide + unit() * (z1 - z0 + 2 * wide);
            float g = 1e9f, y = 0.f, all = 1e9f;
            for (const Way& w : ways) {
                const float d = std::hypot(w.x - x, w.z - z);
                all = std::min(all, d);
                if (w.y < 900.f && d < g) { g = d; y = w.y; }
            }
            if (all < close + k.rad || g > wide) continue;
            bool hit = false;
            for (const Put& p : put) hit |= std::hypot(p.x - x, p.z - z) < (p.r + k.rad) * 0.9f;
            if (hit) continue;
            put.push_back({ x, z, k.rad });
            Record q;
            q.element = S.Find(k.name);
            q.a = q.b = { std::round(x), std::round(y - k.down - unit() * k.vary), std::round(z) };
            q.rotation = turned ? uint8_t(rng() & 3u) : uint8_t(0);
            D.items.push_back({ q, false, false, true });
            ++n;
        }
    };
    scatter(D.hills, { { "Hill_01_Large", 13.f, 7.f, 9.f }, { "Hill_01_Small", 8.5f, 5.f, 7.f } }, 4.f, 48.f, true);
    scatter(D.vulcan, { { "Hill_Vulcan_01_Large", 14.f, 7.f, 9.f }, { "Hill_Vulcan_01_Small", 9.f, 5.f, 7.f } }, 4.f, 48.f, true);
    scatter(D.giants, { { "DECO_Fir_Tree_Giant", 8.f, 8.f, 10.f } }, 3.5f, 44.f, false);
    scatter(D.houses, { { "House_Deco_01", 4.5f, 4.f, 6.f }, { "House_Deco_02", 5.f, 4.f, 6.f }, { "House_Deco_03", 5.f, 4.f, 6.f }, { "House_Deco_04", 8.f, 4.f, 6.f } }, 4.f, 36.f, true);
    scatter(D.trees, { { "DECO_Fir_Tree", 3.f, 3.f, 6.f }, { "DECO_Fir_Tree_Big", 4.5f, 3.f, 7.f }, { "DECO_Fir_Tree_Small", 2.3f, 3.f, 5.f } }, 3.f, 40.f, false);
}

// The two numbers the originals were measured by: floor only one or two tiles wide, and scenery within 10 m of the way.
void Style(const Stock& S, const Draft& D, BlueprintReport& rep) {
    std::set<std::tuple<int, int, int>> at;
    for (const Cell& c : D.cells) if (c.family >= 0) at.insert(Dresser::Key(c.x, c.z, c.y));
    int narrow = 0, n = 0;
    for (const Cell& c : D.cells) {
        if (c.family < 0) continue;
        const auto run = [&](float dx, float dz) {
            int k = 1;
            for (float s : { 1.f, -1.f }) for (float i = 1.f; at.count(Dresser::Key(c.x + s * i * dx, c.z + s * i * dz, c.y)); ++i) ++k;
            return k;
        };
        narrow += std::min(run(1, 0), run(0, 1)) <= 2;
        ++n;
    }
    if (D.mixed) for (const Item& i : D.items) if (i.look && !i.dress && !i.front) { ++narrow; ++n; }   // trunks, platforms, drums: one place each
    rep.narrow = n ? 100 * narrow / n : 0;
    if (D.mixed) {   // v50: how much of it is in places of 4 x 4 and more
        std::set<std::tuple<int, int, int>> wide;
        for (const Cell& c : D.cells) {
            if (c.family < 0) continue;
            bool all = true;
            for (int i = 0; i < 16 && all; ++i) all = at.count(Dresser::Key(c.x + float(i % 4), c.z + float(i / 4), c.y)) != 0;
            for (int i = 0; i < 16 && all; ++i) wide.insert(Dresser::Key(c.x + float(i % 4), c.z + float(i / 4), c.y));
        }
        rep.wide = n ? 100 * int(wide.size()) / n : 0;
    }
    for (const Item& i : D.items) {
        const std::string& e = S.el.Get(i.r.element).name;
        if (e.rfind("DECO_", 0) != 0 && e.rfind("House", 0) != 0 && e.rfind("Tree", 0) != 0 && e.rfind("Hill", 0) != 0 && e.rfind("Deco_", 0) != 0 && e.rfind("Mushroom_Ice", 0) != 0 && e.rfind("Cogwheel", 0) != 0) continue;
        bool near = false;
        for (const Cell& c : D.cells) if (c.family >= 0 && std::hypot(c.x * kCell - i.r.a.x, c.z * kCell - i.r.a.z) < 10.f) { near = true; break; }
        for (size_t k = 0; k < D.items.size() && !near; ++k) near = D.items[k].look && std::hypot(D.items[k].r.a.x - i.r.a.x, D.items[k].r.a.z - i.r.a.z) < 10.f;
        rep.nearby += near;
    }
}
