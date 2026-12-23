// v112 the Blizzard cut: one of the original levels with changes on top, for the first-person mode. The route, the look and
// the presents stay the original's; ground is added around it, creatures stand in groups, blocks give cover. It is written
// as a list of changes and applied to the player's own file, so nothing of the game's levels is in the mod.
//
// Units: metres, in the original level's own places (scit_level_tool dump). One command a line, # starts a comment.
//   cut <601..604> from <NNN> [time <s>] [name <text>]   a level without a command below it is the original as it is
//   floor x z nx nz y [ice]             tiles of 3 m, x z = the middle of the first one; where there is one already it stays
//   drop <name|*> x0 z0 x1 z1 [y0 y1]   pieces whose name starts so, inside these corners, are taken out
//   move <name> x y z  x y z            the nearest piece of that name goes from here to there
//   put <element> x y z [turns]         a piece
//   foe <element> x y z <n|e|s|w>       a creature, looking that way
// The tiles beside new or dropped ground are chosen again by their neighbours, the way the designers used them.
// Included by blueprint.cpp.

struct CutLevel { int number = 0, from = 0, time = 0; std::string name; std::vector<std::vector<std::string>> lines; };

bool ReadCuts(const std::string& plans, std::vector<CutLevel>& out, std::string& err) {
    std::istringstream in(plans);
    for (std::string line; std::getline(in, line);) {
        if (const size_t h = line.find('#'); h != std::string::npos) line.resize(h);
        std::istringstream ws(line);
        std::vector<std::string> w;
        for (std::string s; ws >> s;) w.push_back(s);
        if (w.empty()) continue;
        if (w[0] == "cut") {
            CutLevel c;
            c.number = w.size() > 1 ? std::atoi(w[1].c_str()) : 0;
            for (size_t i = 2; i + 1 < w.size(); ++i) {
                if (w[i] == "from") c.from = std::atoi(w[++i].c_str());
                else if (w[i] == "time") c.time = std::atoi(w[++i].c_str());
                else if (w[i] == "name") { for (size_t k = i + 1; k < w.size(); ++k) c.name += (c.name.empty() ? "" : " ") + w[k]; break; }
            }
            out.push_back(std::move(c));
        } else if (out.empty()) { err = "a list of changes starts with cut"; return false; }
        else out.back().lines.push_back(std::move(w));
    }
    if (out.empty()) err = "no list of changes";
    return !out.empty();
}

struct Cutter {
    const Stock& S;
    Level lv;                                  // the original's records keep their numbers (a piece taken out leaves an empty one)
    std::vector<std::pair<int, int>> origin;   // where each one's light comes from
    std::vector<char> fresh;                   // put there, or changed
    std::vector<Vec3> touched;                 // ground laid or taken out here
    std::vector<std::string> problems;
    int tiles = 0, retiled = 0, dropped = 0, moved = 0, foes = 0, put = 0;

    static std::tuple<int, int, int> Key(float x, float y, float z) { return { int(std::lround(x * 2)), int(std::lround(y * 2)), int(std::lround(z * 2)) }; }
    bool Paved(const Record& r) const { const int f = r.kind == 1 ? Stock::Family(S.el.Get(r.element).name) : -1; return f == 0 || f == 1; }
    uint32_t Need(const std::string& n) const {
        bool known = false;
        const uint32_t id = S.Find(n, &known);
        if (!known) throw "no such piece: " + n;
        return id;
    }
    void Add(const std::string& name, Vec3 at, int turns) {
        Record r;
        r.element = Need(name);
        r.a = r.b = at;
        r.rotation = uint8_t(turns & 3);
        r.index = -1;
        lv.records.push_back(r);
        origin.push_back({ 0, -1 });
        fresh.push_back(1);
    }
    void Command(Reader r) {
        const std::string c = r.t[0];
        if (c == "floor") {
            const float x = r.F(), z = r.F();
            const int nx = int(r.F()), nz = int(r.F());
            const float y = r.F();
            const bool ice = r.Has("ice");
            std::set<std::tuple<int, int, int>> at;
            for (const Record& q : lv.records) if (Paved(q)) at.insert(Key(q.a.x, q.a.y, q.a.z));
            for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) {
                const Vec3 p{ x + kCell * float(i), y, z + kCell * float(j) };
                if (!at.insert(Key(p.x, p.y, p.z)).second) continue;
                Add(ice ? "Pavement_Full_Ice" : "Pavement_Full", p, 0);
                touched.push_back(p);
                ++tiles;
            }
        } else if (c == "drop") {
            const std::string n = r.W();
            const float x0 = r.F(), z0 = r.F(), x1 = r.F(), z1 = r.F(), y0 = r.Num() ? r.F() : -1e9f, y1 = r.Num() ? r.F() : 1e9f;
            int gone = 0;
            for (size_t i = 0; i < lv.records.size(); ++i) {
                Record& q = lv.records[i];
                if (q.kind != 1 || (n != "*" && S.el.Get(q.element).name.rfind(n, 0) != 0)) continue;
                if (q.a.x < std::min(x0, x1) || q.a.x > std::max(x0, x1) || q.a.z < std::min(z0, z1) || q.a.z > std::max(z0, z1) || q.a.y < y0 || q.a.y > y1) continue;
                if (Paved(q)) touched.push_back(q.a);
                q = Record{};
                q.kind = 0;
                origin[i] = { 0, -1 };
                ++gone;
            }
            if (!gone) problems.push_back("nothing to take out: " + r.Line());
            dropped += gone;
        } else if (c == "move") {
            const std::string n = r.W();
            const float x = r.F(), y = r.F(), z = r.F(), tx = r.F(), ty = r.F(), tz = r.F();
            int best = -1;
            float near = 2.f;
            for (size_t i = 0; i < lv.records.size(); ++i) {
                const Record& q = lv.records[i];
                if (q.kind != 1 || S.el.Get(q.element).name.rfind(n, 0) != 0) continue;
                const float d = std::sqrt((q.a.x - x) * (q.a.x - x) + (q.a.y - y) * (q.a.y - y) + (q.a.z - z) * (q.a.z - z));
                if (d < near) { near = d; best = int(i); }
            }
            if (best < 0) { problems.push_back("nothing to move: " + r.Line()); return; }
            Record& q = lv.records[size_t(best)];
            const Vec3 by{ tx - q.a.x, ty - q.a.y, tz - q.a.z };
            q.a = { tx, ty, tz };
            q.b = { q.b.x + by.x, q.b.y + by.y, q.b.z + by.z };
            ++moved;
        } else if (c == "put") {
            const std::string n = r.W();
            const float x = r.F(), y = r.F(), z = r.F();
            Add(n, { x, y, z }, r.Num() ? int(r.F()) : 0);
            ++put;
        } else if (c == "foe") {
            const std::string n = r.W();
            const float x = r.F(), y = r.F(), z = r.F();
            const int s = SideOf(r.W());
            Add(n, { x, y, z }, s == 0 ? 3 : s == 1 ? 2 : s == 2 ? 1 : 0);   // (as a plan's foe: turn 0 looks to -z)
            ++foes;
        } else throw "unknown change: " + r.Line();
    }
    // The tiles beside new or missing ground, and the new ones, by who their neighbours are now.
    void Retile() {
        std::map<std::tuple<int, int, int>, size_t> at;
        for (size_t i = 0; i < lv.records.size(); ++i) if (Paved(lv.records[i])) at[Key(lv.records[i].a.x, lv.records[i].a.y, lv.records[i].a.z)] = i;
        std::set<size_t> again;
        for (const Vec3& p : touched)
            for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
                if (auto it = at.find(Key(p.x + kCell * float(dx), p.y, p.z + kCell * float(dz))); it != at.end()) again.insert(it->second);
        for (const size_t i : again) {
            Record& q = lv.records[i];
            uint8_t m = 0;
            for (int k = 0; k < 8; ++k) if (at.count(Key(q.a.x + kCell * float(kNx[k]), q.a.y, q.a.z + kCell * float(kNz[k])))) m = uint8_t(m | 1u << k);
            m = Normal(m);
            const int family = Stock::Family(S.el.Get(q.element).name);
            const uint32_t dice = (uint32_t(std::lround(q.a.x * 7 + q.a.z * 13 + q.a.y * 3 + 4000.f)) * 2654435761u) >> 16;
            // An open field's inner tiles: the plain one. (The votes know the paths' crossings as well.)
            const auto t = m == 0xFF ? std::pair<uint32_t, int>{ Need(family == 1 ? "Pavement_Full_Ice" : "Pavement_Full"), int(dice & 3) } : S.Tile(family, m, dice);
            if (t.first == q.element && t.second == (q.rotation & 3)) continue;
            q.element = t.first;
            q.rotation = uint8_t(t.second & 3);
            if (!fresh[i]) ++retiled;
            fresh[i] = 1;
        }
    }
};
