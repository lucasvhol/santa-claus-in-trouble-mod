// What a level is made of, one line of numbers each, so ours can be held against the game's own (scit_level_tool survey).
int Survey(const Level& lv, const levelwalk::Elements& el, bool plan, const char* name, bool list) {
    using namespace levelwalk;
    Graph g;
    Limits lim = DefaultLimits();
    if (plan) { lim.jumperUp = 6.5f; lim.jumperGap = 8.f; }
    g.Build(lv.records, el, lim);
    int unresolved = 0;
    if (!plan) for (const auto& [a, b] : LearnLinks(lv, el, lim, unresolved)) g.AddLink(a, b);
    const int start = StartNode(g, lv);
    int exitNode = -1;
    std::map<std::string, int> names, foes, kits, hazards, movers, deco;
    std::map<std::pair<int, int>, std::vector<float>> tops;   // 1 m squares: every floor there
    std::vector<Vec3> foeAt, decoAt;
    std::vector<Rect> tmp;
    int presents = 0, saves = 0, walls = 0;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        if (r.kind != 1) continue;
        const auto& e = el.Get(r.element);
        const std::string& n = e.name;
        ++names[n];
        if (e.kind == kExit) exitNode = TargetNode(g, lv, el, int(i));
        else if (e.kind == kSave) ++saves;
        else if (e.kind == kPresentA || e.kind == kPresentB || e.kind == kPresentC) ++presents;
        else if (e.kind == kEnemy) {
            if (n.find("Prick") != std::string::npos || n.find("Fire") != std::string::npos) ++hazards[n];
            else { ++foes[n]; foeAt.push_back(r.a); }
        } else if (n.rfind("Hammer", 0) == 0 || n.rfind("Pusher", 0) == 0 || n == "Buffer" || n.rfind("Trap_", 0) == 0 || n.rfind("Propeller", 0) == 0) ++hazards[n];
        else if (e.Moves() || e.cls == "Jumper" || (e.cls == "SelfRotating" && e.Phys()) || e.cls == "Dynamic") ++movers[n];
        else if (e.kind == kDeco || !e.Phys()) { ++deco[n]; decoAt.push_back(r.a); }
        else {
            ++kits[n.substr(0, n.find('_'))];
            if (n.find("Wall") != std::string::npos) { ++walls; continue; }
            tmp.clear();
            BoxesAt(e, r, r.a, false, tmp);
            for (const Rect& b : tmp)
                for (int x = int(std::ceil(b.x0 - .5f)); x + .5f <= b.x1 + .001f; ++x) for (int z = int(std::ceil(b.z0 - .5f)); z + .5f <= b.z1 + .001f; ++z) tops[{ x, z }].push_back(b.y1);
        }
    }
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    std::vector<float> ys;
    int stacked = 0, wide = 0, squares = 0;
    const auto at = [&](int x, int z, float y) { const auto f = tops.find({ x, z }); if (f == tops.end()) return false; for (float t : f->second) if (std::fabs(t - y) < .8f) return true; return false; };
    for (auto& [c, v] : tops) {
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end(), [](float a, float b) { return b - a < .8f; }), v.end());
        x0 = std::min(x0, float(c.first)); x1 = std::max(x1, float(c.first)); z0 = std::min(z0, float(c.second)); z1 = std::max(z1, float(c.second));
        stacked += v.size() > 1 && v.back() - v.front() > 4.f;
        for (float y : v) {
            ys.push_back(y);
            ++squares;
            bool room = true;   // 9 m x 9 m of floor round it: a place to dash and fight in
            for (int dx = -4; dx <= 4 && room; dx += 4) for (int dz = -4; dz <= 4 && room; dz += 4) room = at(c.first + dx, c.second + dz, y);
            wide += room;
        }
    }
    std::sort(ys.begin(), ys.end());
    const auto q = [&](double f) { return ys.empty() ? 0.f : ys[size_t(f * double(ys.size() - 1))]; };
    const auto dist = start >= 0 ? g.Distances(start) : std::vector<float>{};
    const float len = exitNode >= 0 && start >= 0 ? dist[size_t(exitNode)] : -1.f;
    float up = 0, straight = 0;   // up: metres climbed on the way; straight: start to exit as the crow flies
    int close = 0;
    if (len > 0) {
        const auto way = g.Route(start, exitNode);
        const auto& nd = g.Nodes();
        const auto mid = [&](int k) { const Rect& r = nd[size_t(k)].r; return Vec3{ .5f * (r.x0 + r.x1), r.y1, .5f * (r.z0 + r.z1) }; };
        for (size_t i = 1; i < way.size(); ++i) up += std::max(0.f, mid(way[i]).y - mid(way[i - 1]).y);
        const Vec3 a = mid(way.front()), b = mid(way.back());
        straight = std::hypot(b.x - a.x, b.z - a.z);
        for (const Vec3& d : decoAt) for (int k : way) if (const Vec3 p = mid(k); std::hypot(p.x - d.x, p.z - d.z) < 14.f && std::fabs(p.y - d.y) < 12.f) { ++close; break; }
    }
    const int hz = [&] { int n = 0; for (auto& [k, v] : hazards) n += v; return n; }(), mv = [&] { int n = 0; for (auto& [k, v] : movers) n += v; return n; }();
    printf("%s,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%d,%.0f,%.0f,%zu,%d,%zu,%d,%zu,%d,%zu,%zu,%d,%d,%d,%d,%d\n", name, double(len), double(up), double(q(.95) - q(.05)), double(ys.empty() ? 0.f : ys.back() - ys.front()), double(x1 - x0), double(z1 - z0), double(straight),
           squares, tops.empty() ? 0. : 100. * stacked / double(tops.size()), squares ? 100. * wide / squares : 0., names.size(), int(foeAt.size()), foes.size(), hz, hazards.size(), mv, movers.size(), deco.size(), int(decoAt.size()), close, walls, saves, presents);
    if (list) {
        const auto say = [](const char* what, const std::map<std::string, int>& m) { printf("  %s:", what); for (const auto& [n, c] : m) printf(" %s %d,", n.c_str(), c); printf("\n"); };
        say("floors", kits); say("creatures", foes); say("hazards", hazards); say("moving", movers); say("scenery", deco);
    }
    return 0;
}
