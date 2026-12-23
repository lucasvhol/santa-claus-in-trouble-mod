// The mod's own levels in the first-person mode. They were made for running and jumping, and some have half the creatures
// of an original level of the same length. So the builder writes each thin one twice: as it is, and with a few more patrols
// (levels/fps601.dat), which only the first-person mode loads. The way, the presents and everything else stay the same.
//
// A new patrol is of a kind the level has already, walks 4 to 8 m on fixed floor the way leads over, with 1 m of floor on
// both sides and nothing in its way, and keeps off the start, the checkpoints, the exit, landings, hazards and the others.
// Included by blueprint.cpp.

constexpr float kCrowdPer100 = 4.5f;   // creatures for each 100 m from the start to the exit (the originals: about 5)
constexpr int kCrowdMost = 8;

bool WalksAbout(const std::string& n) {
    for (const char* k : { "Hedgehog", "Wintertroll", "Yeti_Little", "Penguin_Walk_Only" }) if (n == k) return true;   // (the heavy ones stay where the plan has them)
    return false;
}

std::vector<std::pair<Record, level::Path>> Crowd(const Stock& S, const Level& lv, const levelwalk::Graph& g, const std::vector<float>& dist, const std::vector<Vec3>& landings,
                          Vec3 start, float length) {
    const auto& el = S.el;
    std::vector<std::pair<Record, level::Path>> more;
    using Cell3 = std::tuple<int, int, int>;                        // a square metre by its middle (the tiles are 3 m and stand on multiples of 3), and its height in half metres
    std::map<std::pair<int, int>, std::vector<float>> tops;
    std::map<std::pair<int, int>, std::vector<std::pair<float, float>>> full;
    std::vector<Rect> tmp;
    struct Way { Vec3 a, b; };
    std::vector<Way> others, hazards;
    std::vector<Vec3> alone;                                        // where each creature starts: how many there are
    std::vector<Vec3> keep;                                         // checkpoints and the exit
    std::vector<Record> walkers;
    for (const Record& r : lv.records) {
        const auto& e = el.Get(r.element);
        const std::string& n = e.name;
        if (e.kind == levelwalk::kSave || e.kind == levelwalk::kExit) keep.push_back(r.a);
        if (e.kind == levelwalk::kEnemy) {
            const bool alive = !own::IsThing(r.element) && n.find("Prick") == std::string::npos && n.find("Fire") == std::string::npos && n.find("fire") == std::string::npos;
            const bool walks = r.path >= 0 && size_t(r.path) < lv.paths.size() && lv.paths[size_t(r.path)].points.size() > 1;
            const std::vector<Vec3> way = walks ? lv.paths[size_t(r.path)].points : std::vector<Vec3>{ r.a, r.b };
            if (alive) alone.push_back(way[0]);
            for (size_t i = 0; i + 1 < way.size(); ++i) (alive ? others : hazards).push_back({ way[i], way[i + 1] });
            if (alive && walks && WalksAbout(n)) walkers.push_back(r);
            continue;
        }
        if (!e.Phys()) continue;
        const bool still = !e.Moves() && e.cls != "Jumper" && e.cls != "Dynamic" && e.cls != "SelfRotating" && n.rfind("Trap_", 0) != 0;
        if (!still) hazards.push_back({ r.a, e.Moves() ? r.b : r.a });
        tmp.clear();
        levelwalk::BoxesAt(e, r, r.a, false, tmp);
        for (const Rect& b : tmp)
            for (int x = int(std::floor(b.x0 + .51f)); float(x) - .5f < b.x1 - .01f; ++x) for (int z = int(std::floor(b.z0 + .51f)); float(z) - .5f < b.z1 - .01f; ++z) {
                full[{ x, z }].push_back({ b.y0, b.y1 });
                if (still && float(x) > b.x0 && float(x) < b.x1 && float(z) > b.z0 && float(z) < b.z1) tops[{ x, z }].push_back(b.y1);
            }
    }
    const int need = std::min(kCrowdMost, int(std::ceil(length * kCrowdPer100 / 100.f)) - int(alone.size()));
    if (need <= 0 || walkers.empty()) return more;
    bool known = false;
    const uint32_t snowman = S.Find("Snowman_Standing", &known);
    if (!known) return more;
    std::set<Cell3> floor, room;
    std::map<Cell3, float> height;
    for (const auto& [c, ys] : tops)
        for (float y : ys) {
            const float x = float(c.first), z = float(c.second);
            bool reached = false, clear = true;
            for (size_t i = 0; i < g.Nodes().size() && !reached; ++i) {
                const Rect& r = g.Nodes()[i].r;
                reached = dist[i] >= 0 && std::fabs(r.y1 - y) < .3f && x > r.x0 - .1f && x < r.x1 + .1f && z > r.z0 - .1f && z < r.z1 + .1f;
            }
            if (!reached) continue;
            for (const auto& [y0, y1] : full[c]) clear = clear && !(y1 > y + .4f && y0 < y + 2.2f);
            const Cell3 k{ c.first, c.second, int(std::lround(y * 2)) };
            if (clear && floor.insert(k).second) height[k] = y;
        }
    for (const Cell3& k : floor) {
        const auto [x, z, y] = k;
        bool all = true;
        for (int dx = -1; dx <= 1 && all; ++dx) for (int dz = -1; dz <= 1 && all; ++dz) all = floor.count({ x + dx, z + dz, y }) != 0;
        if (all) room.insert(k);
    }
    const auto off = [](Vec3 p, Vec3 a, Vec3 b, float r) {          // p at least r from the way a-b (on about the same floor)
        const float dx = b.x - a.x, dz = b.z - a.z, l = dx * dx + dz * dz;
        const float t = l > 0.f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l, 0.f, 1.f) : 0.f;
        return std::fabs(p.y - (a.y + (b.y - a.y) * t)) > 4.f || std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t) >= r;
    };
    // Three rounds: with room to spare; as near to the rest as the plans may be (Check's own limits); and where nobody can walk, a snowman stands.
    struct Rule { int least, most; float save, landing, hazard, other; };
    static constexpr Rule kRules[3] = { { 4, 8, 6.f, 3.f, 3.5f, 5.f }, { 3, 6, 5.6f, 2.6f, 1.7f, 4.f }, { 0, 0, 5.6f, 2.6f, 1.7f, 5.f } };
    const auto places = [&](const Rule& rule) {
        std::vector<Way> out;
        for (const Cell3& k : room) for (int d = 0; d < (rule.most ? 2 : 1); ++d) {
            const auto [x, z, y] = k;
            int len = 0;
            while (len < rule.most && room.count({ x + (d ? 0 : len + 1), z + (d ? len + 1 : 0), y })) ++len;
            const float h = height[k];
            for (bool ok = false; len >= rule.least && !ok; --len) {   // the longest that fits from here
                ok = true;
                for (int i = 0; i <= len && ok; ++i) {
                    const Vec3 p{ float(x + (d ? 0 : i)), h, float(z + (d ? i : 0)) };
                    ok = off(p, start, start, 14.f);
                    for (const Vec3& q : keep) ok = ok && off(p, q, q, rule.save);
                    for (const Vec3& q : landings) ok = ok && off(p, q, q, rule.landing);
                    for (const Way& q : hazards) ok = ok && off(p, q.a, q.b, rule.hazard);
                    for (const Way& q : others) ok = ok && off(p, q.a, q.b, rule.other);
                }
                if (ok) out.push_back({ { float(x), h, float(z) }, { float(x + (d ? 0 : len)), h, float(z + (d ? len : 0)) } });
            }
        }
        return out;
    };
    const auto mid = [](const Way& w) { return Vec3{ .5f * (w.a.x + w.b.x), .5f * (w.a.y + w.b.y), .5f * (w.a.z + w.b.z) }; };
    std::map<uint32_t, int> used;
    for (const Record& r : walkers) ++used[r.element];
    int standing = 0;
    for (int round = 0; round < 3 && int(more.size()) < need;) {
        const auto cands = places(kRules[round]);
        size_t best = 0;                                            // the emptiest place first
        float far = -1.f;
        for (size_t i = 0; i < cands.size(); ++i) {
            const Vec3 m = mid(cands[i]);
            float near = 1e9f;
            for (const Way& o : others) { const Vec3 q = mid(o); near = std::min(near, std::hypot(q.x - m.x, q.z - m.z) + 2.f * std::fabs(q.y - m.y)); }
            if (near > far + .01f) { far = near; best = i; }
        }
        if (far < (round ? 5.f : 7.f) || (round == 2 && standing == 3)) { ++round; continue; }
        const Way w = cands[best];
        if (round == 2) {
            Record q;                                               // as `foe` makes one, looking at where he comes from: the start's side
            q.element = snowman;
            q.a = q.b = { w.a.x, w.a.y + .02f, w.a.z };
            const float dx = start.x - w.a.x, dz = start.z - w.a.z;
            q.rotation = uint8_t(std::fabs(dx) > std::fabs(dz) ? (dx > 0 ? 3 : 1) : (dz > 0 ? 2 : 0));
            q.index = -1;
            ++standing;
            others.push_back({ q.a, q.a });
            more.push_back({ q, {} });
            continue;
        }
        const Record* like = &walkers[0];                           // the kind there are fewest of
        for (const Record& r : walkers) if (used[r.element] < used[like->element] || (used[r.element] == used[like->element] && r.element < like->element)) like = &r;
        float lift = 0.02f;                                         // as high over its floor as the plan's own
        if (const auto t = tops.find({ int(std::lround(like->a.x)), int(std::lround(like->a.z)) }); t != tops.end())
            for (float y : t->second) if (like->a.y - y > -.3f && like->a.y - y < .6f) lift = like->a.y - y;
        Record q = *like;                                           // as `walk` makes one
        level::Path p;
        p.id = int32_t(lv.paths.size() + more.size());   // (the walkers come first)
        p.points = { { w.a.x, w.a.y + lift, w.a.z }, { w.b.x, w.b.y + lift, w.b.z } };
        q.a = q.b = p.points[0];
        q.path = p.id;
        q.index = -1;
        ++used[q.element];
        others.push_back({ p.points[0], p.points[1] });
        more.push_back({ q, p });
    }
    return more;
}
