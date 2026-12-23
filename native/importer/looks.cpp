// The other look of a level. The Santa levels with the pieces of the games they come from (2002 and 2005), and Rosso's
// levels with the HD game's pieces in spring colours. A level keeps its records: places, turns, paths, order. Only the
// number of a piece changes, to a new element that has everything of the old one (class, collision, radius, sounds,
// behaviour) but another model.
#include "importer/bake_level.hpp"
#include "importer/element_list.hpp"
#include "importer/importer.hpp"
#include "importer/model.hpp"
#include "importer/texture.hpp"
#include "random/level.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <set>
#include <thread>

namespace scit::importer {
namespace {
constexpr float kUnit = 0.01f;

std::string F(float v) { char b[32]; std::snprintf(b, sizeof b, "%.4g", double(v)); return b; }
std::string Low(std::string s) { for (char& c : s) c = char(tolower(uint8_t(c))); return s; }
std::string Quoted(const std::string& l) { const auto a = l.find('"'), b = l.find('"', a + 1); return a == std::string::npos || b == std::string::npos ? "" : l.substr(a + 1, b - a - 1); }

// ---- colours -----------------------------------------------------------------------------------------
float Step(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
void ToRgb(float h, float s, float v, float o[3]) {
    for (int k = 0; k < 3; ++k) {
        const float n = std::fmod((k == 0 ? 5.f : k == 1 ? 3.f : 1.f) + h / 60.f, 6.f);
        o[k] = v * (1 - s * std::clamp(std::min(n, 4 - n), 0.f, 1.f));
    }
}
// Winter to spring: the blue-green grass turns to the yellow-green of Rosso's meadows, snow to moss. Stone, bark and brick stay.
void Spring(Picture& p, const std::string& name) {
    const bool snowy = Starts(name, "tree") || Starts(name, "fir") || Starts(name, "ground") || Starts(name, "overlays") || Starts(name, "hills") || Starts(name, "wood") ||
                       Starts(name, "mushrooms_02") || Starts(name, "stump") || Starts(name, "objects");
    for (size_t i = 0; i + 3 < p.px.size(); i += 4) {
        const float c[3] = { p.px[i] / 255.f, p.px[i + 1] / 255.f, p.px[i + 2] / 255.f };
        const float hi = std::max({ c[0], c[1], c[2] }), lo = std::min({ c[0], c[1], c[2] }), d = hi - lo, s = hi > 0 ? d / hi : 0;
        float h = 0;
        if (d > 1e-4f) h = hi == c[0] ? 60 * (c[1] - c[2]) / d : hi == c[1] ? 120 + 60 * (c[2] - c[0]) / d : 240 + 60 * (c[0] - c[1]) / d;
        if (h < 0) h += 360;
        float o[3] = { c[0], c[1], c[2] };
        if (const float w = Step(66, 90, h) * (1 - Step(185, 200, h)) * Step(0.10f, 0.25f, s); w > 0) {
            float g[3];
            ToRgb(80 + (std::clamp(h, 85.f, 175.f) - 85) * 0.36f, std::min(1.f, 0.32f + s * 0.95f), std::min(1.f, hi * 1.02f), g);
            for (int k = 0; k < 3; ++k) o[k] += (g[k] - o[k]) * w;
        }
        if (Starts(name, "fir")) {   // needles under snow: all of it green, light where the snow lay
            if (h > 60 || s < 0.25f) ToRgb(96 + 16 * (1 - hi), 0.80f - 0.12f * hi, 0.10f + 0.50f * hi, o);
        } else if (snowy) if (const float w = Step(0.50f, 0.68f, hi) * (1 - Step(0.20f, 0.34f, s)) * (c[2] >= c[0] - 0.03f ? 1.f : 0.f); w > 0) {
            float g[3];
            ToRgb(82 - 14 * hi, 0.74f - 0.12f * hi, 0.18f + 0.52f * hi, g);
            for (int k = 0; k < 3; ++k) o[k] += (g[k] - o[k]) * w;
        }
        for (int k = 0; k < 3; ++k) p.px[i + size_t(k)] = uint8_t(std::clamp(o[k] * 255 + 0.5f, 0.f, 255.f));
    }
}

struct Shape {
    std::string resource, base;   // base: the HD game's model it is or was
    random::Mesh mesh;
    std::vector<float> side;   // per part, model units
    int clips = 0;             // a creature: how many animations it brings ("<resource without .crf>_0.caf"); it has no mesh here
    bool creature = false;
    V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
    bool ok = false;
    void Measure() { for (auto& p : mesh.parts) for (auto& v : p.pos) { lo = { std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z) }; hi = { std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z) }; } }
};

class Looks {
public:
    Looks(const Sources& s, Files& o, const LogFn& l) : src(s), out(o), log(l) {}
    // Every level of the four games in its other look: looks/201.* (Santa's), looks/71601.* (Rosso's, chapter and level).
    std::vector<LookJob> Every() const {
        std::vector<LookJob> v;
        if (src.classic || src.again) {
            const auto santa = [&](int n, bool of2002) { char b[16]; std::snprintf(b, sizeof b, "%03d", n); v.push_back({ false, of2002, std::string("levels/") + b, std::string("looks/") + b }); };
            for (int n = 1; n <= 10; ++n) santa(n, true);
            for (int c = 1; c <= 5; ++c) for (int l = 1; l <= 4; ++l) santa(c * 100 + l, c == 1 || c == 4);
        }
        for (auto& [n, d] : out) if (Starts(n, "hard/7") && n.size() == 22 && n.compare(18, 4, ".dat") == 0) v.push_back({ true, false, n.substr(0, 18), "looks/" + n.substr(5, 2) + n.substr(15, 3) });
        return v;
    }
    bool Run(std::vector<LookJob> jobs, bool every) {
        if (every) { auto v = Every(); jobs.insert(jobs.end(), v.begin(), v.end()); }
        if (jobs.empty()) return true;
        const auto it = out.find("settings/elements.txt");
        std::string text;
        if (it != out.end()) text = it->second; else if (!src.hd->Read("settings/elements.txt", text)) return false;
        hd = ParseHd(text);
        if (!hd.byId.empty() && hd.byId.rbegin()->first >= kLookStep) { log("looks: the game's pieces have higher numbers than expected"); return false; }
        if (std::any_of(jobs.begin(), jobs.end(), [](const LookJob& j) { return !j.remake; })) Pairs();
        bool ok = true;
        for (auto& j : jobs) ok &= Level(j);
        if (src.classic || src.again) pictures.emplace("ct_himmel", Pic{ src.classic ? src.classic : src.again, "himmel", false });
        if (src.rosso) pictures.emplace("rr_himmel", Pic{ src.rosso, "himmel", false });
        Pictures();
        for (auto it = out.begin(); it != out.end();) it = Starts(it->first, "assets/rh_") && added.find("\"" + it->first.substr(7) + "\"") == std::string::npos ? out.erase(it) : std::next(it);
        out["settings/elements.txt"] = text + std::string("\n\n") + kLookMark + "\n" + added;
        return ok;
    }

private:
    const Sources& src;
    Files& out;
    const LogFn& log;
    HdList hd;
    std::string added;
    std::map<std::string, Shape> shapes;
    struct Pic { const Xpk* from; std::string name; bool spring; };
    std::map<std::string, Pic> pictures;       // new name (without _c) -> where it comes from
    // An old game's piece for one of the HD game's.
    struct Old { const Xpk* from = nullptr; const char* tag = ""; const OldElement* e = nullptr; int turn = 0; int votes = 0, of = 0; float lift = 0, scale = 1; };   // lift: how much higher (m) it stood than the HD game's, scale: for one of another size
    std::map<uint32_t, Old> pairs[2];          // 0: with the 2005 game's pieces first, 1: with those of 2002
    std::vector<OldElement> listA, listC;
    std::map<std::pair<uint32_t, int>, uint32_t> made;   // element, look -> its new number

    bool ReadAny(const std::string& n, std::string& o) const { const auto it = out.find(n); if (it != out.end()) { o = it->second; return true; } return src.hd->Read(n, o); }

    // Which old piece stands where an HD piece stands: counted over all the levels both games have.
    void Pairs() {
        struct Game { const Xpk* x; const char* tag; std::vector<OldElement>* list; std::vector<std::pair<std::string, std::vector<int>>> levels; };
        Game games[2] = { { src.again, "ag", &listA, {} }, { src.classic, "ct", &listC, {} } };
        for (int i = 0; i < 12; ++i) { char n[32]; std::snprintf(n, sizeof n, "levels/%03d.lvl", i); games[0].levels.push_back({ n, { (i < 4 ? 201 : i < 8 ? 301 - 4 : 501 - 8) + i } }); }
        for (int i = 1; i <= 10; ++i) { char n[32]; std::snprintf(n, sizeof n, "levels/%03d.dat", i); games[1].levels.push_back({ n, { i, i + 1, i - 1 } }); }   // the HD game kept them, one number on
        std::map<uint32_t, Old> found[2];
        for (int g = 0; g < 2; ++g) {
            std::string f, err;
            if (!games[g].x || !games[g].x->Read("data/elements.txt", f)) continue;
            *games[g].list = ParseOldElements(f);
            auto& list = *games[g].list;
            std::map<std::string, int> byName;
            for (size_t i = 0; i < list.size(); ++i) byName[Key(list[i].name)] = int(i);
            std::map<uint32_t, std::map<std::pair<int, int>, int>> votes, near;
            std::map<std::pair<uint32_t, int>, std::vector<float>> higher;
            for (auto& [n, slots] : games[g].levels) {
                OldLevel o;
                if (!games[g].x->Read(n, f) || !(g ? ParseOldDat(f, o, err) : ParseOldLvl(f, o, err))) { log("looks: " + n + ": " + err); continue; }
                const auto key = [](float x, float y, float z) { return std::array<int, 3>{ int(std::lround(x * 2)), int(std::lround(y * 2)), int(std::lround(z * 2)) }; };
                std::map<std::array<int, 3>, std::vector<std::pair<int, int>>> at;
                std::map<std::array<int, 3>, std::vector<std::pair<const OldRecord*, int>>> over;   // the same without the height
                for (auto& r : o.records) {
                    int e = r.element;
                    if (e < 0) { const auto q = byName.find(Key(r.name)); e = q == byName.end() ? -1 : q->second; }
                    if (e >= 0 && size_t(e) < list.size()) { at[key(r.a[0], r.a[1], r.a[2])].push_back({ e, int(r.rot & 3) }); over[key(r.a[0], 0, r.a[2])].push_back({ &r, e }); }
                }
                std::vector<std::pair<uint32_t, std::pair<int, int>>> best;
                std::vector<level::Record> chosen;
                size_t of = 0;
                for (int slot : slots) {
                    level::Level lv;
                    std::string raw, hdFile;
                    char m[32];
                    std::snprintf(m, sizeof m, "levels/%03d.dat", slot);
                    if (!src.hd->Read(m, hdFile) || !level::Unpack(hdFile, raw, &lv, err)) continue;
                    std::vector<std::pair<uint32_t, std::pair<int, int>>> v;
                    for (auto& r : lv.records) if (r.kind) if (const auto q = at.find(key(r.a.x, r.a.y, r.a.z)); q != at.end())
                        for (auto& [e, rot] : q->second) v.push_back({ r.element, { e, (int(r.rotation) - rot) & 3 } });
                    if (v.size() > best.size()) { best.swap(v); of = lv.records.size(); chosen = lv.records; }
                }
                log("looks: " + n + ": " + std::to_string(best.size()) + " meetings, " + std::to_string(of) + " pieces");
                for (auto& [id, k] : best) ++votes[id][k];
                for (auto& r : chosen) if (r.kind) if (const auto q = over.find(key(r.a.x, 0, r.a.z)); q != over.end()) for (auto& [o2, e] : q->second)
                    if (std::fabs(o2->a[1] - r.a.y) < 2.6f && Fits(hd.byId[r.element].cls, list[size_t(e)].type)) { ++near[r.element][{ e, (int(r.rotation) - int(o2->rot & 3)) & 3 }]; higher[{ r.element, e }].push_back(o2->a[1] - r.a.y); }
            }
            for (auto& [id, v] : votes) {
                int all = 0;
                Old best;
                std::map<int, int> of;   // however it was turned: some were turned at random
                for (auto& [k, c] : v) of[k.first] += c;
                for (auto& [k, c] : v) { all += c; if (c > best.votes) { best.votes = c; best.e = &list[size_t(k.first)]; best.turn = k.second; } }
                best.of = all; best.from = games[g].x; best.tag = games[g].tag;
                const HdElement& h = hd.byId[id];
                if (!Fits(h.cls, best.e->type) || of[int(best.e - list.data())] * 5 < all * 2) continue;
                found[g][id] = best;
            }
            for (auto& [id, v] : near) if (!found[g].count(id)) {   // those the HD game moved up or down a little
                Old best;
                int e = 0;
                for (auto& [k, c] : v) { best.of += c; if (c > best.votes) { best.votes = c; e = k.first; best.e = &list[size_t(e)]; best.turn = k.second; } }
                const std::string &cls = hd.byId[id].cls, &type = best.e->type;
                if (!(Starts(cls, "Enemy") && (Starts(type, "ENEMY") || type == "ELEVATORENEMY")) || best.votes * 5 < best.of * 3) continue;
                auto& y = higher[{ id, e }];
                std::nth_element(y.begin(), y.begin() + ptrdiff_t(y.size() / 2), y.end());
                best.lift = y[y.size() / 2]; best.from = games[g].x; best.tag = games[g].tag;
                found[g][id] = best;
                log("looks: " + hd.byId[id].name + " is " + best.e->name + ", " + F(best.lift) + " m higher (" + std::to_string(best.votes) + " of " + std::to_string(best.of) + ")");
            }
            // By name, for those that never stand in a level both have.
            std::map<std::string, const OldElement*> names;
            for (auto& e : list) names[Norm(e.name)] = &e;
            for (auto& [id, h] : hd.byId) if (!found[g].count(id)) if (const auto q = names.find(Norm(h.name)); q != names.end() && Fits(h.cls, q->second->type)) found[g][id] = { games[g].x, games[g].tag, q->second, 0, 0, 0 };
        }
        for (int k = 0; k < 2; ++k) { pairs[k] = found[k]; for (auto& [id, o] : found[1 - k]) pairs[k].emplace(id, o); }
        // Others with the same model as one that was found (a raven that sits, a troll that goes up and down).
        const auto model = [&](const HdElement& h, float& k) { std::string r; k = 1; for (auto& l : h.lines) { if (r.empty() && Starts(l, "Resource")) r = Low(Quoted(l)); if (Starts(l, "Scaling")) k = float(atof(l.c_str() + 7)); } return r; };
        for (auto& p : pairs) {
            std::map<std::string, std::pair<uint32_t, float>> by;
            float k = 1;
            for (auto& [id, o] : p) { const std::string r = model(hd.byId[id], k); if (!r.empty()) by.emplace(r, std::make_pair(id, k)); }
            for (auto& [id, h] : hd.byId) if (id < 500 && !p.count(id)) if (const auto q = by.find(model(h, k)); q != by.end() && (Starts(h.cls, "Enemy") == Starts(hd.byId[q->second.first].cls, "Enemy"))) {
                Old o = p[q->second.first];
                o.scale *= k / q->second.second;
                p[id] = o;
            }
        }
        log("looks: " + std::to_string(found[0].size()) + " pieces of 2005, " + std::to_string(found[1].size()) + " of 2002");
    }
    static bool Fits(const std::string& cls, const std::string& old) {
        const auto family = [](const std::string& c) {
            if (c == "Decoration" || c == "DECO") return 1;
            if (c == "Rectform" || c == "RECTFORM" || c == "Wall" || c == "WALL" || c == "Pillar" || c == "PILLAR" || c == "Platform" || c == "PLATTFORM" || c == "Exit" || c == "EXIT") return 2;
            if (c == "Mover" || c == "MOVER" || c == "ELEVATOR" || c == "PILLAR_ELEVATOR") return 3;
            if (c == "Jumper" || c == "JUMPER") return 4;
            if (Starts(c, "Enemy") || Starts(c, "ENEMY") || c == "ELEVATORENEMY") return 5;
            return 6;
        };
        const int a = family(cls), b = family(old);
        return a == b || (a <= 2 && b <= 2);
    }

    static V3 Turn(V3 v, int t) { for (; t > 0; --t) v = { v.z, v.y, -v.x }; return v; }

    const Shape* OldShape(const Old& o) {
        std::string stem = o.e->file.substr(o.e->file.find_last_of('/') + 1);
        stem = Low(stem.substr(0, stem.find_last_of('.')));
        for (char& c : stem) if (!isalnum(uint8_t(c))) c = '_';
        const bool walks = Starts(o.e->type, "ENEMY") || o.e->type == "ELEVATORENEMY";
        const int back = walks && o.e->file.find(".ani") != std::string::npos ? 0 : (4 - o.turn) & 3;   // creatures face where they go
        const std::string name = std::string(o.tag) + "_" + stem + (back ? "_t" + std::to_string(back) : "") + (o.lift != 0 && !walks ? "_h" + std::to_string(int(std::lround(o.lift * 1000)) & 0xFFFF) : "");
        auto [it, fresh] = shapes.emplace(name, Shape{});
        Shape& s = it->second;
        if (!fresh) return s.ok ? &s : nullptr;
        std::string f, err;
        XNode root;
        Model m;
        if (!o.from->Read(o.e->file.substr(0, o.e->file.find_last_of('.')) + ".x", f) || !ParseX(f, root, err) || !BuildModel(root, kUnit, m, err)) { log("looks: " + o.e->file + ": " + (err.empty() ? "missing" : err)); return nullptr; }
        const std::string& file = o.e->file;
        if (!m.bones.empty() && file.size() > 4 && file.compare(file.size() - 4, 4, ".ani") == 0) {
            std::string a;
            std::vector<AniClip> clips;
            std::vector<santa_anim::Clip> caf;
            if (!o.from->Read(file, a) || !ParseAni(a, clips, err) || !BuildClips(root, clips, kUnit, m, caf, err)) { log("looks: " + file + ": " + err); return nullptr; }
            for (size_t i = 0; i < caf.size(); ++i) out["assets/" + name + "_" + std::to_string(i) + ".caf"] = santa_anim::Encode(caf[i]);
            s.clips = int(caf.size());
            s.creature = true;
        }
        if (!s.creature) m.bones.clear();
        if (!s.creature) for (auto& p : m.parts) for (auto& v : p.v) { v.p = Turn(v.p, back); v.n = Turn(v.n, back); if (!walks) v.p.y += o.lift / o.e->scaling; }
        if (!s.creature) Unwrap(m);
        for (auto& p : m.parts) s.side.push_back(p.lightSide);
        WriteOptions w;
        w.colour = [&](const std::string& t) { return OldPicture(o, t) + "_c"; };
        w.shine = [&](const std::string& t) { return OldPicture(o, t) + "_x"; };
        w.surface = s.creature ? 0 : 0x14;
        const std::string crf = WriteCrf(m, w);
        if (!s.creature && !random::ParseMesh(crf, s.mesh, err)) { log("looks: " + stem + ": " + err); return nullptr; }
        s.resource = name + ".crf";
        out["assets/" + s.resource] = crf;
        s.Measure();
        s.ok = true;
        return &s;
    }
    std::string OldPicture(const Old& o, const std::string& t) {
        std::string n = std::string(o.tag) + "_" + (t.empty() ? "plain" : t);
        for (char& c : n) if (!isalnum(uint8_t(c))) c = '_';
        pictures.emplace(n, Pic{ o.from, t, false });
        return n;
    }

    // One of the HD game's own models; spring: a copy that points at pictures in spring colours ("grass_01_c" -> "sp_ss_01_c").
    const Shape* HdShape(const std::string& resource, bool spring, float lift = 0) {
        const std::string name = !spring && lift == 0 ? Low(resource) : (spring ? "sp" : "hl") + (lift != 0 ? std::to_string(int(std::lround(lift * 1000))) : std::string()) + "_" + Low(resource);
        auto [it, fresh] = shapes.emplace(name, Shape{});
        Shape& s = it->second;
        if (!fresh) return s.ok ? &s : nullptr;
        std::string f, err;
        if (!ReadAny("assets/" + resource, f) && !ReadAny("assets/" + Low(resource), f)) { log("looks: " + resource + " missing"); return nullptr; }
        if (lift != 0) Lift(f, lift);
        if (!random::ParseMesh(f, s.mesh, err)) return nullptr;
        for (auto& p : s.mesh.parts) {
            float world = 0, flat = 0;
            for (size_t i = 0; i + 2 < p.index.size(); i += 3) {
                const auto &a = p.pos[p.index[i]], &b = p.pos[p.index[i + 1]], &c = p.pos[p.index[i + 2]];
                const V3 u{ b.x - a.x, b.y - a.y, b.z - a.z }, v{ c.x - a.x, c.y - a.y, c.z - a.z }, n{ u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x };
                world += std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
                const float x0 = p.lu[p.index[i]], y0 = p.lv[p.index[i]];
                flat += std::fabs((p.lu[p.index[i + 1]] - x0) * (p.lv[p.index[i + 2]] - y0) - (p.lu[p.index[i + 2]] - x0) * (p.lv[p.index[i + 1]] - y0));
            }
            s.side.push_back(flat > 1e-6f ? std::sqrt(world / flat) : 0);
        }
        s.resource = resource;
        s.base = Low(resource);
        if (!spring && lift != 0) { s.resource = name; out["assets/" + name] = f; }
        if (spring) {
            for (size_t i = 0; (i = f.find("_c", i)) != std::string::npos; ++i) {
                size_t b = i;
                while (b && (islower(uint8_t(f[b - 1])) || isdigit(uint8_t(f[b - 1])) || f[b - 1] == '_')) --b;
                const std::string n = f.substr(b, i - b);
                if (n.size() < 5 || Starts(n, "sp_")) continue;
                std::string probe;
                if (!src.hd->Read("textures/" + n + "_c.dds", probe)) continue;
                std::string to = "sp_" + n.substr(3);
                pictures.emplace(to, Pic{ nullptr, n, true });
                memcpy(&f[b], to.data(), 3);
            }
            s.resource = name;
            out["assets/" + name] = f;
        }
        s.Measure();
        s.ok = true;
        return &s;
    }

    void Pictures() {
        std::vector<std::pair<const std::string, Pic>*> all;
        for (auto& p : pictures) { all.push_back(&p); out["textures/" + p.first + "_c.dds"]; if (!p.second.spring) out["textures/" + p.first + "_x.dds"]; }
        std::atomic<size_t> next{ 0 };
        std::mutex say;
        std::vector<std::thread> pool;
        for (int t = 0; t < 6; ++t) pool.emplace_back([&] {
            for (size_t i; (i = next++) < all.size();) {
                const Pic& p = all[i]->second;
                Picture pic;
                std::string f, err;
                bool ok = false;
                if (p.spring) ok = src.hd->Read("textures/" + p.name + "_c.dds", f) && DecodePicture(f, pic, err);
                else for (const char* pre : { "maps/", "maps/#" }) for (const char* end : { ".dds", ".tga", ".jpg" }) if (!ok && p.from->Read(pre + p.name + end, f)) ok = DecodePicture(f, pic, err);
                if (!ok) { std::lock_guard<std::mutex> hold(say); log("looks: picture " + p.name + " " + (err.empty() ? "missing" : err)); pic = {}; pic.w = pic.h = 16; pic.px.assign(16 * 16 * 4, 200); }
                if (p.spring) Spring(pic, p.name);
                out.at("textures/" + all[i]->first + "_c.dds") = EncodeDds(pic);
                if (!p.spring) out.at("textures/" + all[i]->first + "_x.dds") = EncodeDds(Shine(pic, 0.08f));
            }
        });
        for (auto& t : pool) t.join();
        log("looks: " + std::to_string(all.size()) + " pictures");
    }

    // Rosso's own creatures, vegetables and flowers: rounder (rosso.cpp makes these models). What feet stand on keeps its shape.
    const Shape* Rounder(const HdElement& h) {
        std::string r;
        for (auto& l : h.lines) if (r.empty() && Starts(l, "Resource")) r = Quoted(l);
        if (!Starts(r, "rr_")) return nullptr;
        r[1] = 'h';
        if (!out.count("assets/" + r)) return nullptr;
        if (!Starts(h.cls, "Enemy")) return HdShape(r, false);
        Shape& s = shapes[r];
        s.resource = r; s.creature = true; s.ok = true; s.clips = -1;   // its animations as they are
        return &s;
    }
    const Shape* Other(const HdElement& h, bool remake, bool of2002, float& scale) {
        if (!remake) return Old2(h, of2002, scale);
        if (const Shape* s = InHd(h, scale)) return s;
        for (auto& l : h.lines) if (Starts(l, "Scaling")) scale = float(atof(l.c_str() + 7));
        return Rounder(h);
    }
    // The shape a piece has in the other look (null: as it is), and the scale it is drawn with.
    const Shape* InHd(const HdElement& h, float& scale) {
            if (h.cls == "Savepoint") {
                const auto t = hd.byId.find(354);
                std::string resource, now;
                float own = 1;
                if (t == hd.byId.end()) return nullptr;
                for (auto& l : t->second.lines) { if (resource.empty() && Starts(l, "Resource")) resource = Quoted(l); if (Starts(l, "Scaling")) scale = float(atof(l.c_str() + 7)); }
                for (auto& l : h.lines) { if (now.empty() && Starts(l, "Resource")) now = Quoted(l); if (Starts(l, "Scaling")) own = float(atof(l.c_str() + 7)); }
                const Shape *s = HdShape(resource, false), *a = HdShape(now, false);
                return s && a ? HdShape(resource, false, (a->lo.y * own - s->lo.y * scale) / scale) : nullptr;
            }
            if (h.cls == "Bonus" || h.cls == "Extralife" || h.cls == "Bullet") return nullptr;   // his own: there is nothing of the kind
            const auto it = hd.byName.find(Starts(h.name, "RR_") ? Norm(h.name.substr(3)) : Norm(h.name));
            if (it == hd.byName.end() || it->second.id >= 500) return nullptr;
            if (!Same(h.cls, it->second.cls)) return nullptr;
            std::string resource, now;
            float own = 1, lift = 0;
            for (auto& l : it->second.lines) {
                if (resource.empty() && Starts(l, "Resource")) resource = Quoted(l);
                if (Starts(l, "Scaling")) scale = float(atof(l.c_str() + 7));
                if (Starts(l, "VerticalOffset")) lift = float(atof(l.c_str() + 14));
            }
            for (auto& l : h.lines) { if (now.empty() && Starts(l, "Resource")) now = Quoted(l); if (Starts(l, "Scaling")) own = float(atof(l.c_str() + 7)); }
            const bool snow = Starts(Norm(it->second.name), "snow");
            const Shape *s = HdShape(resource, false), *a = HdShape(now, false);
            if (!s || !a) return nullptr;
            // Feet stand on the tops: these stay where they are. What nobody stands on keeps its foot.
            const bool tree = Norm(h.name).find("fir_tree") != std::string::npos, foot = h.cls == "Decoration" || tree;
            const float top = a->hi.y * own - s->hi.y * scale - lift, low = a->lo.y * own - s->lo.y * scale - lift;
            const float move = std::fabs(top) < 0.12f ? 0 : tree ? top : foot && std::fabs(low) < std::fabs(top) ? low : top;
            return HdShape(resource, !snow, (lift + move) / scale);
    }
    const Shape* Old2(const HdElement& h, bool of2002, float& scale) {
        const auto it = pairs[of2002].find(h.id);
        if (it == pairs[of2002].end()) return nullptr;
        const Old& o = it->second;
        const Shape* s = OldShape(o);
        scale = o.e->scaling * o.scale * (o.e->file.size() > 4 && o.e->file.compare(o.e->file.size() - 4, 4, ".ani") == 0 ? 100.f : 1.f);   // animated ones are in another unit
        return s;
    }
    static bool Same(const std::string& a, const std::string& b) {
        const auto still = [](const std::string& c) { return c == "Rectform" || c == "Wall" || c == "Pillar" || c == "Platform" || c == "Exit" || c == "Decoration"; };
        return a == b || (still(a) && still(b));
    }

    // Which of an old creature's animations plays for one of the HD game's.
    static int ClipFor(const std::string& hdClip, const Shape& s) {
        const auto has = [&](const char* w) { return hdClip.find(w) != std::string::npos; };
        const bool troll = s.resource.find("troll") != std::string::npos, snowman = s.resource.find("schneemann") != std::string::npos;
        const int i = has("idle") ? (troll ? 2 : snowman && s.clips > 2 ? 1 : 0) : has("jump") ? (snowman && s.clips > 2 ? 2 : 0) : has("throw") || has("slide") ? 1 : 0;
        return i < s.clips ? i : 0;
    }
    // Rosso's hedgehogs and ravens as the HD game's: its model and animations, his size, speed and ways.
    uint32_t HdCreature(const HdElement& h) {
        const std::string n = Norm(h.name.substr(3));
        const bool hog = Starts(n, "hedgehog"), raven = Starts(n, "rabe");
        const auto t = hd.byId.find(hog ? 1u : h.cls == "EnemyElevator" ? 10u : 9u);
        if (!(hog || raven) || t == hd.byId.end()) return 0;
        const auto [it, fresh] = made.emplace(std::make_pair(h.id, 2), h.id + 3 * kLookStep);
        if (!fresh) return it->second;
        std::string b;
        for (auto& l : t->second.lines) {
            if (Starts(l, "Resource") || Starts(l, "DetailRange") || Starts(l, "RimLight")) b += "\t" + l + "\n";
            else if (Starts(l, "Scaling")) b += "\tScaling " + F(float(atof(l.c_str() + 7)) * (n.find("giant") != std::string::npos ? 3.f : 1.f)) + "\n";
            else if (raven && Starts(l, "Animation")) b += "\t" + l + "\n";
        }
        if (hog) {
            b += n.find("rolling") != std::string::npos ? "\tAnimation Walk \"hedgehog_roll_loop_01.caf\" 1.0\n" : "\tAnimation Walk \"hedgehog_walk_loop_01.caf\" 0.55\n";
            b += "\tAnimation Attack \"hedgehog_roll_loop_01.caf\" 1.0\n";
        }
        for (auto& l : h.lines) if (!Starts(l, "Resource") && !Starts(l, "DetailRange") && !Starts(l, "RimLight") && !Starts(l, "Scaling") && !Starts(l, "Animation")) b += "\t" + l + "\n";
        added += "Element (" + std::to_string(it->second) + ", \"SP_" + h.name + "\", " + h.cls + ")\n{\n" + b + "}\n";
        return it->second;
    }

    uint32_t Clone(const HdElement& h, const Shape& s, float scale, int look) {
        auto [it, fresh] = made.emplace(std::make_pair(h.id, look), h.id + uint32_t(look + 1) * kLookStep);
        if (!fresh) return it->second;
        const char* const tag = look == 2 ? "SP_" : look ? "CT_" : "AG_";
        std::string b = "\tResource \"" + s.resource + "\"\n\tScaling " + F(scale) + "\n";
        for (auto& l : h.lines) {
            if (Starts(l, "Resource") || Starts(l, "Scaling") || Starts(l, "DetailRange") || Starts(l, "AlignTextureUV") || (Starts(l, "VerticalOffset") && !s.creature)) continue;
            if (Starts(l, "Animation") && s.clips >= 0) {
                if (!s.clips) continue;
                const auto q = l.find('"'), z = l.find('"', q + 1);
                if (q == std::string::npos || z == std::string::npos) continue;
                b += "\t" + l.substr(0, q + 1) + s.resource.substr(0, s.resource.size() - 4) + "_" + std::to_string(ClipFor(l.substr(q, z - q), s)) + ".caf" + l.substr(z) + "\n";
                continue;
            }
            if (Starts(l, "Child") && look != 2) {   // what it throws has the old look too
                const auto c = hd.byName.find(Norm(Quoted(l)));
                float k = 1;
                if (const Shape* t = c == hd.byName.end() ? nullptr : Other(c->second, false, look == 1, k)) { Clone(c->second, *t, k, look); b += std::string("\tChild \"") + tag + c->second.name + "\"\n"; continue; }
            }
            b += "\t" + l + "\n";
        }
        if (look == 2) if (const auto t = hd.byName.find(Norm(h.name.substr(3))); t != hd.byName.end()) for (auto& l : t->second.lines) if (Starts(l, "AlignTextureUV")) b += "\t" + l + "\n";
        added += "Element (" + std::to_string(it->second) + ", \"" + tag + h.name + "\", " + h.cls + ")\n{\n" + b + "}\n";
        return it->second;
    }

    bool Level(const LookJob& j) {
        std::string f, raw, err, lights, sky;
        level::Level lv;
        level::Lightmap was;
        if (!ReadAny(j.from + ".dat", f) || !level::Unpack(f, raw, &lv, err) || !ReadAny(j.from + ".lmd", lights) || !level::ParseLightmap(lights, was, err)) { log("looks: " + j.from + ": " + err); return false; }
        ReadAny(j.from + ".txt", sky);
        std::set<uint32_t> lit;
        for (auto& e : was.entries) lit.insert(e.record);
        std::vector<LitPiece> pieces;
        int other = 0, all = 0;
        std::map<std::string, int> kept;
        std::map<uint32_t, bool> told;
        std::map<uint32_t, std::string> hdModel;   // record -> the HD game's model it has
        for (size_t i = 0; i < lv.records.size(); ++i) {
            auto& r = lv.records[i];
            const auto it = hd.byId.find(r.element);
            if (!r.kind || it == hd.byId.end()) continue;
            const HdElement& h = it->second;
            float own = 1, scale = 1;
            std::string resource;
            bool casts = true;
            for (auto& l : h.lines) { if (resource.empty() && Starts(l, "Resource")) resource = Quoted(l); if (Starts(l, "Scaling")) own = float(atof(l.c_str() + 7)); casts &= !Starts(l, "IgnoreAOCasting"); }
            const bool pickup = h.cls == "Bonus" || h.cls == "Savepoint" || h.cls == "Extralife" || h.cls == "Bullet";
            ++all;
            if (j.remake && Starts(h.cls, "Enemy")) if (const uint32_t c = HdCreature(h)) { r.element = c; ++other; continue; }
            const Shape* s = Other(h, j.remake, j.of2002, scale);
            const Shape* is = s;
            if (s) {
                ++other;
                if (!told[h.id] && !s->creature) {   // how both stand in the world: for the eye
                    told[h.id] = true;
                    if (const Shape* a = HdShape(resource, false)) {
                        const auto box = [](const Shape& q, float k) { return F((q.hi.x - q.lo.x) * k) + " x " + F((q.hi.z - q.lo.z) * k) + ", " + F(q.lo.y * k) + ".." + F(q.hi.y * k); };
                        const auto far = [&](float x, float y) { return std::fabs(x * own - y * scale) > 0.35f; };
                        if (far(a->hi.x, s->hi.x) || far(a->hi.z, s->hi.z) || far(a->hi.y, s->hi.y) || far(a->lo.x, s->lo.x) || far(a->lo.z, s->lo.z))
                            log("  " + h.name + " (" + h.cls + "): " + box(*a, own) + "  ->  " + s->resource + " " + box(*s, scale));
                    }
                }
                r.element = Clone(h, *s, scale, j.remake ? 2 : j.of2002 ? 1 : 0);
            } else { ++kept[h.name]; is = HdShape(resource, false); scale = own; }
            if (!is || is->creature || pickup || !lit.count(uint32_t(i))) continue;
            LitPiece l;
            l.mesh = &is->mesh;
            l.at.turns = r.rotation;
            l.at.scale = scale;
            l.at.at = { r.a.x, r.a.y, r.a.z };
            for (auto& q : h.lines) if (Starts(q, "VerticalOffset") && !s) l.at.yOffset = float(atof(q.c_str() + 14));
            l.record = uint32_t(i);
            l.casts = casts;
            const std::string n = Norm(h.name);
            for (const char* a : { "fir_tree", "leaf", "flower", "creeper", "blade", "blume" }) l.airy |= n.find(a) != std::string::npos;
            for (float x : is->side) l.side.push_back(x * scale);
            pieces.push_back(std::move(l));
            if (!is->base.empty()) hdModel[uint32_t(i)] = is->base;
        }
        std::map<std::string, std::string> pages;
        const int number = atoi(j.to.c_str() + j.to.find_last_of('/') + 1);
        level::Lightmap lm = BakeLevel(pieces, number, pages);
        for (auto& e : lm.entries) if (const auto m = hdModel.find(e.record); m != hdModel.end())   // five models whose light places are in another order than their parts
            for (int k = 0; k < 3; ++k) if (random::MeshPartForLightmapPart(m->second, k) == int(e.part)) { e.part = uint32_t(k); break; }
        const size_t in = j.to.find("levels/");
        if (in == std::string::npos) {   // looks/201: its pages among the game's own, under a name of theirs (gameplay/looks.cpp)
            char was2[16], now2[16];
            std::snprintf(was2, sizeof was2, "lmaps_%03d_", number);
            std::snprintf(now2, sizeof now2, "look_%03d_", number);
            for (auto& p : lm.pages) p.replace(0, strlen(was2), now2);
            for (auto& [n, d] : pages) out["textures/" + (now2 + n.substr(9 + strlen(was2)))] = std::move(d);
        } else for (auto& [n, d] : pages) out[j.to.substr(0, in) + n] = std::move(d);
        out[j.to + ".dat"] = level::Pack(lv);
        out[j.to + ".lmd"] = level::WriteLightmap(lm);
        if (!j.remake) sky += "\nAmbientLightColor 0\t0.25 0.25 1.00\t1.0\nFogColor\t0 0 0\nFogDepthRanges\t60  20\n";   // as the game of 2002 sets them
        if (!j.remake || in != std::string::npos) out[j.to + ".txt"] = sky;   // Rosso's keep their own (the time of day is written there)
        std::string rest;
        std::vector<std::pair<int, std::string>> k;
        for (auto& [n, c] : kept) k.push_back({ c, n });
        std::sort(k.rbegin(), k.rend());
        for (auto& [c, n] : k) rest += " " + n + " x" + std::to_string(c);
        log("looks: " + j.to + ": " + std::to_string(other) + " of " + std::to_string(all) + " pieces, " + std::to_string(lm.pages.size()) + " light pages; as they were:" + rest);
        return true;
    }
};
} // namespace

// Moves a static model up or down, in all its parts: pictures, shadows, ray tests. The game's own lift (VerticalOffset) may take the collision along.
void Lift(std::string& f, float dy) {
    const auto u = [&](size_t p) { uint32_t v = 0; if (p + 4 <= f.size()) memcpy(&v, &f[p], 4); return v; };
    const auto up = [&](size_t p) { float y = 0; if (p + 8 <= f.size()) { memcpy(&y, &f[p + 4], 4); y += dy; memcpy(&f[p + 4], &y, 4); } };
    const auto box = [&](size_t p) { up(p); up(p + 12); };
    if (f.size() < 0x40) return;
    size_t mesh = 0x14, geo = 0, obb = 0;
    for (size_t t = u(8) + 32, i = 0; i < 8 && t + 16 <= f.size(); ++i, t += 32) { if (u(t) == 0x1B4F7CC7u) mesh = u(t + 8); else if (u(t) == 0xCD61E954u) geo = u(t + 8); else if (u(t) == 0x4D4A37B0u) obb = u(t + 8); }
    box(mesh + 8);
    static const uint8_t pic[9] = { 2, 0x21, 0x80, 1, 0x0C, 0x20, 0, 0, 0 }, shade[9] = { 1, 1, 8, 0, 0, 24, 0, 0, 0 };
    const uint32_t parts = u(mesh + 4);
    size_t p = mesh + 32;
    for (uint32_t k = 0; k <= parts; ++k) {   // the last one is the shape for shadows
        const bool last = k == parts;
        for (size_t q = p; q < p + 640 && q + 17 < f.size(); ++q) {
            const uint32_t nv = u(q), nt = u(q + 4);
            const size_t at = q + 8 + size_t(nt) * 6;
            if (!nv || nv > 200000 || !nt || nt > 400000 || at + 9 > f.size() || memcmp(&f[at], last ? shade : pic, 9) != 0) continue;
            const size_t step = last ? 24 : 32;
            for (size_t i = 0; i < nv; ++i) up(at + 9 + i * step);
            p = at + 9 + nv * step + (last ? 0 : 8 + size_t(nv) * 8);
            box(p);
            break;
        }
    }
    if (geo) { box(geo + 1); const size_t v = geo + 29 + size_t(u(geo + 25)) * 4; for (size_t i = 0; i < u(v); ++i) up(v + 4 + i * 16); }
    if (obb && f.compare(obb, 4, "bbog") == 0) for (size_t i = 0; i < u(obb + 5); ++i) up(obb + 9 + i * kTreeNode + 36);
}

bool ImportLooks(const Sources& s, Files& out, const LogFn& log, const std::vector<LookJob>& jobs, bool every) { return Looks(s, out, log).Run(jobs, every); }
} // namespace scit::importer
