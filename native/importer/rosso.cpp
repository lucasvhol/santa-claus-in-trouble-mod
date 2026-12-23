// Rosso Rabbit in Trouble in the HD game: its levels, and every piece, creature and pickup they use, from its own files.
//
// Both games come from one engine line, so the rules carry over: a piece's top is at its record's height, its footprint is
// its RADIUS (a square for RECTFORM and WALL, round for the others), its depth the mesh's. DECO never blocks: where it
// should, the levels have invisible pieces beside it. Each used element of Rosso's list becomes a new element (500 + its
// place in Rosso's list) of the HD class that behaves the same.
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
#include <set>
#include <sstream>
#include <thread>

namespace scit::importer {
namespace {
constexpr uint32_t kFirstId = 500, kStillId = 850;   // kStillId: movers whose two ends are the same place
constexpr uint32_t kMenuRosso = 499;   // he himself, beside Santa in the menu
constexpr float kUnit = 0.01f;

std::string F(float v) { char b[32]; std::snprintf(b, sizeof b, "%.4g", double(v)); return b; }
std::string Stem(const std::string& path) {   // "gfx/creeper_big.x" -> "creeper_big"
    std::string s = path.substr(path.find_last_of('/') + 1);
    s = s.substr(0, s.find_last_of('.'));
    if (s.size() > 4 && s.compare(s.size() - 4, 4, "_000") == 0) s.resize(s.size() - 4);
    for (char& c : s) if (!isalnum(uint8_t(c))) c = '_';
    return s;
}
// What a new element takes over from the HD game's own of its kind: effects, sounds, glow, behaviour, not size or model.
bool Inherits(const std::string& line) {
    static const char* const own[] = { "Resource", "DetailRange", "Scaling", "Physic", "Radius", "AlignTextureUV", "AOQualityShift", "Animation", "Speed", "VerticalOffset",
                                       "RandomRotation", "CCTBehaviour", "Child", "Range", "Misc", "JumpHeight" };
    for (const char* o : own) {
        const size_t n = strlen(o);
        if (line.compare(0, n, o) == 0 && (line.size() == n || !isalpha(uint8_t(line[n])))) return false;
    }
    return !Starts(line, "RadiusYOffset");
}

size_t Corners(const Model& m) { size_t n = 0; for (auto& p : m.parts) n += p.index.size(); return n; }
struct Piece {
    std::string resource;
    random::Mesh mesh;             // as the game will read it (static ones)
    std::vector<float> side;       // per part, model units
    float lo = 0, hi = 0;          // model units, y
    int clips = 0;
    bool ok = false;
};

class Importer {
public:
    Importer(const Sources& s, Files& o, const LogFn& l) : src(s), out(o), log(l) {}
    bool Run() {
        std::string text, elements, physics, sounds;
        if (!src.rosso->Read("data/elements.txt", text) || !src.hd->Read("settings/elements.txt", elements) || !src.hd->Read("settings/physics.txt", physics) ||
            !src.hd->Read("audio/sound_sets.txt", sounds)) { log("rosso: element lists missing"); return false; }
        old = ParseOldElements(text);
        hd = ParseHd(elements);
        for (int i = 0; i < 23; ++i) {
            if (i == 18 || i == 19) continue;   // 18 is the picture behind the ending, 19 does not exist
            char n[32];
            std::snprintf(n, sizeof n, "levels/%03d.lvl", i);
            std::string f, err;
            OldLevel lv;
            if (!src.rosso->Read(n, f) || !ParseOldLvl(f, lv, err)) { log(std::string(n) + ": " + (err.empty() ? "missing" : err)); return false; }
            levels.push_back(std::move(lv));
        }
        for (auto& lv : levels) for (auto& r : lv.records) if (r.element >= 0 && size_t(r.element) < old.size()) Use(r);
        if (still.empty() && used.empty()) return false;
        for (int e : used) if (!Element(e, false)) return false;
        for (int e : still) if (!Element(e, true)) return false;
        MenuScene();
        Pictures();
        out["settings/elements.txt"] = elements + "\n\n// Rosso Rabbit in Trouble (made by definitive-import from the player's own copy)\n" + newElements;
        out["settings/physics.txt"] = physics + "\n\n" + newPhysics;
        out["audio/sound_sets.txt"] = sounds + "\n\n" + Sounds();
        log("rosso: " + std::to_string(used.size()) + " kinds of pieces, " + std::to_string(pieces.size()) + " models, " + std::to_string(textures.size()) + " pictures");
        for (size_t i = 0; i < levels.size(); ++i) if ((src.onlyLevel < 0 || src.onlyLevel == int(i < 18 ? i : i + 2)) && !Level(int(i))) return false;
        return true;
    }

private:
    const Sources& src;
    Files& out;
    const LogFn& log;
    std::vector<OldElement> old;
    HdList hd;
    std::vector<OldLevel> levels;
    std::set<int> used, still;
    std::map<std::string, Piece> pieces;
    std::map<std::string, Picture> textures;
    std::string newElements, newPhysics;
    std::set<std::string> bodies;

    static bool Same(const OldRecord& r) { return r.a[0] == r.b[0] && r.a[1] == r.b[1] && r.a[2] == r.b[2]; }
    static bool Travels(const OldElement& e) { return e.type == "MOVER" || e.type == "ELEVATOR" || e.type == "PILLAR_ELEVATOR" || e.type == "ELEVATORENEMY"; }
    // Rosso's giants had an invisible twin that made them wider: here their own reach is what counts.
    static bool Dropped(const OldElement& e) { return Starts(e.name, "Enemy_Dummy"); }
    void Use(const OldRecord& r) {
        const OldElement& e = old[size_t(r.element)];
        if (Dropped(e)) return;
        if (Travels(e) && Same(r)) still.insert(r.element); else used.insert(r.element);
        if (e.type == "ENEMY_SHOOT") used.insert(0);   // Chick_Shoot
    }

    std::string Texture(const std::string& name) {
        const std::string n = name.empty() ? "plain" : name;
        if (textures.count(n)) return "rr_" + n + "_c";
        Picture p;
        std::string f, err;
        bool ok = false;
        for (const char* pre : { "maps/", "maps/#" }) for (const char* end : { ".dds", ".tga" })
            if (!ok && src.rosso->Read(pre + n + end, f)) ok = DecodePicture(f, p, err);
        if (!ok) {
            if (n != "plain") log("rosso: picture " + n + " not found");
            p = {}; p.w = p.h = 16; p.px.assign(16 * 16 * 4, 200);
            for (size_t i = 3; i < p.px.size(); i += 4) p.px[i] = 255;
        }
        out["textures/rr_" + n + "_c.dds"]; out["textures/rr_" + n + "_x.dds"];   // made side by side in Pictures()
        textures[n] = std::move(p);
        return "rr_" + n + "_c";
    }

    void Pictures() {
        std::vector<std::thread> pool;
        std::vector<std::pair<const std::string, Picture>*> all;
        for (auto& t : textures) all.push_back(&t);
        std::atomic<size_t> next{ 0 };
        for (int t = 0; t < 4; ++t) pool.emplace_back([&] {
            for (size_t i; (i = next++) < all.size();) {
                Picture& p = all[i]->second;
                const int big = std::max(p.w, p.h), times = big <= 16 ? 0 : big <= 512 ? 2 : big <= 1024 ? 1 : 0;
                if (times) p = Enhance(p, times);
                out.at("textures/rr_" + all[i]->first + "_c.dds") = EncodeDds(p);
                out.at("textures/rr_" + all[i]->first + "_x.dds") = EncodeDds(Shine(p, 0.12f));
                p = {};
            }
        });
        for (auto& t : pool) t.join();
    }

    const Piece* Model3d(const OldElement& e) {
        const std::string stem = Stem(e.file);
        auto [it, fresh] = pieces.emplace(stem, Piece{});
        Piece& p = it->second;
        if (!fresh) return p.ok ? &p : nullptr;
        const bool animated = e.file.size() > 4 && e.file.compare(e.file.size() - 4, 4, ".ani") == 0;
        std::string file, err;
        XNode root;
        Model m;
        const std::string path = e.file.substr(0, e.file.find_last_of('.')) + ".x";
        if (!src.rosso->Read(path, file) || !ParseX(file, root, err) || !BuildModel(root, kUnit, m, err)) { log("rosso: " + path + ": " + (err.empty() ? "missing" : err)); return nullptr; }
        const bool creature = animated && !m.bones.empty();
        const bool round = e.type == "DECO" || Starts(e.type, "ENEMY") || e.type == "ELEVATORENEMY" || e.type == "BONUS" || e.type == "EXTRALIFE" || e.type == "BULLET";
        Model m2;
        if (creature) {
            std::string a;
            std::vector<AniClip> clips;
            std::vector<santa_anim::Clip> caf;
            if (!src.rosso->Read(e.file, a) || !ParseAni(a, clips, err) || !BuildClips(root, clips, kUnit, m, caf, err)) { log("rosso: " + e.file + ": " + err); return nullptr; }
            for (size_t i = 0; i < caf.size(); ++i) out["assets/rr_" + stem + "_" + std::to_string(i) + ".caf"] = santa_anim::Encode(caf[i]);
            p.clips = int(caf.size());
        } else {
            m.bones.clear();
            // Garden beds lay 28 cm under their own edge and under the feet: nearly up to both now.
            if (stem.find("earth") != std::string::npos || stem.find("earht") != std::string::npos)
                for (auto& q : m.parts) for (auto& v : q.v) if (v.p.y < 0 && v.p.y > -0.045f && stem.find("platform") == std::string::npos && stem.find("stone") == std::string::npos) v.p.y *= 0.15f;
            Unwrap(m);
        }
        p.lo = 1e9f; p.hi = -1e9f;
        for (auto& q : m.parts) { p.side.push_back(q.lightSide); for (auto& v : q.v) { p.lo = std::min(p.lo, v.p.y); p.hi = std::max(p.hi, v.p.y); } }
        WriteOptions w;
        w.colour = [&](const std::string& t) { return Texture(t); };
        w.shine = [&](const std::string& t) { std::string n = Texture(t); n.back() = 'x'; return n; };
        w.surface = creature ? 0 : 0x14;
        p.resource = "rr_" + stem + ".crf";
        const std::string crf = WriteCrf(m, w);
        if (round && Corners(m) < 20000) {   // the same with rounder forms, for Graphics: HD (looks.cpp)
            if (creature) m2 = m; else BuildModel(root, kUnit, m2, err), m2.bones.clear();
            Smooth(m2, 60.f);
            Refine(m2);
            if (!creature) Unwrap(m2);
            out["assets/rh_" + stem + ".crf"] = WriteCrf(m2, w);
        }
        if (!creature && !random::ParseMesh(crf, p.mesh, err)) { log("rosso: " + stem + ": " + err); return nullptr; }
        out["assets/" + p.resource] = crf;
        p.ok = true;
        return &p;
    }

    // The HD element to learn from, for those without one of the same name.
    const HdElement* Teacher(const OldElement& e) const {
        const auto id = [&](uint32_t i) { const auto it = hd.byId.find(i); return it == hd.byId.end() ? nullptr : &it->second; };
        const auto misc = [&] { return e.misc.empty() || e.misc[0].size() < 3 ? 0 : atoi(e.misc[0].c_str() + 2); };
        const std::string n = Norm(e.name), &t = e.type;
        if (t == "BONUS") return id(343u + uint32_t(misc()));
        if (t == "SAVEPOINT") return id(354);
        if (t == "EXTRALIFE") return id(355);
        if (t == "EXIT") return id(107);
        if (t == "BULLET") return id(0);
        if (t == "ENEMY_SHOOT") return id(16);
        if (t == "ENEMY_HEDGEHOG") return id(12);
        if (Starts(n, "rabe")) return id(t == "ELEVATORENEMY" ? 10 : 9);
        if (Starts(n, "carrot")) return id(t == "ELEVATORENEMY" ? 8 : 5);
        if (Starts(n, "hedgehog")) return id(1);
        if (n == "egg" || Starts(n, "easter_egg")) return id(2);
        if (n == "tree_pricks_death_below") return id(213);
        if (t == "MOVER" || t == "ELEVATOR" || t == "PILLAR_ELEVATOR") return id(232);
        const auto it = hd.byName.find(n);
        return it == hd.byName.end() ? nullptr : &it->second;
    }

    std::string Body(const OldElement& e, const Piece& p) {
        const std::string n = Norm(e.name);
        const bool square = e.type == "RECTFORM" || e.type == "WALL" || Starts(n, "board") || n == "exit_grass" || (e.type == "PILLAR" && Starts(n, "wall"));
        float r = e.radius, depth = std::max(-p.lo * e.scaling, 0.f);
        const bool mover = Travels(e);
        const char* mat = mover ? (r > 2 ? "MoverLight" : "Mover") : Starts(n, "snow") ? "Snow" : Starts(n, "wall") || Starts(n, "stone") ? "Pavement"
                        : Starts(n, "board") || Starts(n, "tree") || Starts(n, "stump") ? "Wood" : "Grass";
        if (square && r > 1.4f && r < 1.7f) r = 1.5f;       // the 3 m grid: neighbours meet
        if (square && r > 4.5f) r = 4.5f;
        if (r > 0.7f) depth = std::max(depth, 0.8f);
        if (!square && e.noCameraCollision && r > 0.7f && e.type == "PLATTFORM") depth = 0.8f;   // leaves, flowers, creepers: nothing below them to bump into
        const float h = std::max(depth, 0.2f) / 2;
        const bool stump = square && e.radius > 1.2f && e.radius < 1.4f;
        std::string name = std::string("RR_") + (stump ? "S" : square ? "B" : "R") + "_" + mat + "_" + F(r) + "_" + F(h);
        for (char& c : name) if (c == '.') c = 'p';
        if (!bodies.insert(name).second) return name;
        const auto box = [&](float x, float z, int turn) {
            newPhysics += std::string("\tShape Box \"") + mat + "\" " + F(x) + " " + F(h) + " " + F(z) + "\tPos 0 " + F(-h) + " 0" + (turn ? "\tRot 0 " + std::to_string(turn) + ".0 0" : "") + "\n";
        };
        newPhysics += "PhysicBody (\"" + name + "\")\n{\n";
        if (stump) box(1.2f, 1.5f, 0);                      // as the game's own Stump_1x1
        else if (square) box(r, r, 0);
        else if (r < 0.5f) box(r * 0.9f, r * 0.9f, 0);
        else { box(r / 2, r, 0); box(r, r / 2, 0); box(r * 0.3535f, r * 1.0605f, 45); box(r * 0.3535f, r * 1.0605f, -45); }   // as Large_Grass_Platform
        newPhysics += "}\n";
        return name;
    }

    bool Element(int index, bool stands) {
        const OldElement& e = old[size_t(index)];
        const Piece* p = Model3d(e);
        if (!p) return false;
        const HdElement* t = Teacher(e);
        const std::string n = Norm(e.name), &ty = e.type;
        static const std::map<std::string, const char*> cls = {
            { "RECTFORM", "Rectform" }, { "WALL", "Wall" }, { "PILLAR", "Pillar" }, { "PLATTFORM", "Platform" }, { "DECO", "Decoration" }, { "MOVER", "Mover" }, { "ELEVATOR", "Mover" },
            { "PILLAR_ELEVATOR", "Mover" }, { "JUMPER", "Jumper" }, { "ELEVATORENEMY", "EnemyElevator" }, { "ENEMY", "Enemy" }, { "ENEMY_WL", "EnemyWaylist" }, { "ENEMY_SHOOT", "EnemyShooting" },
            { "ENEMY_HEDGEHOG", "EnemyRollOver" }, { "BULLET", "Bullet" }, { "EXIT", "Exit" }, { "BONUS", "Bonus" }, { "SAVEPOINT", "Savepoint" }, { "EXTRALIFE", "Extralife" } };
        const auto c = cls.find(ty);
        if (c == cls.end()) { log("rosso: " + e.name + ": unknown type " + ty); return false; }
        std::string k = c->second;
        if (stands) k = ty == "ELEVATORENEMY" ? "Enemy" : "Platform";
        const bool creature = p->clips > 0, solid = k == "Rectform" || k == "Wall" || k == "Pillar" || k == "Platform" || k == "Mover" || k == "Jumper" || k == "Exit";
        std::string b;
        const auto line = [&](const std::string& s) { b += "\t" + s + "\n"; };
        line("Resource \"" + p->resource + "\"");
        const bool ani = e.file.size() > 4 && e.file.compare(e.file.size() - 4, 4, ".ani") == 0;
        line("Scaling " + F(e.scaling * (ani ? 100.f : 1.f)));
        if (k == "Exit") line("Radius 1.35 0");
        else if (k == "Bonus" || k == "Savepoint" || k == "Extralife") { for (auto& l : t->lines) if (Starts(l, "Radius ")) line(l); }
        else if (k != "Decoration" && k != "Rectform" && k != "Wall") line("Radius " + F(e.radius) + " 0");
        if (solid) line("Physic \"" + Body(e, *p) + "\"");
        if (e.type == "PLATTFORM" && e.radius < 0.7f) line("CCTBehaviour Slide");
        if (e.speed > 0 && !stands) line("Speed " + F(e.speed));
        if (creature) {
            const std::string clip = "rr_" + Stem(e.file) + "_";
            const auto play = [&](const char* what, int i, const char* rate) { if (i < p->clips) line(std::string("Animation ") + what + " \"" + clip + std::to_string(i) + ".caf\" " + rate); };
            if (ty == "ENEMY_SHOOT") { play("Idle", 0, "0.6"); play("Attack", 1, "0.6"); }
            else if (Starts(n, "carrot")) play("Jump", 0, "0.6");
            else { play("Walk", 0, n.find("rolling") != std::string::npos ? "1.0" : Starts(n, "hedgehog") ? "0.55" : Starts(n, "rabe") ? "1.0" : "0.7"); if (ty == "ENEMY_HEDGEHOG") play("Attack", 1, "0.7"); }
        }
        if (ty == "ENEMY_SHOOT") line("Child \"RR_Chick_Shoot\"");
        // Numbers a class reads: Rosso's own, or those of the game's piece of the same kind.
        bool misc = false;
        if (ty == "BONUS") { const int i = atoi(e.misc.empty() || e.misc[0].size() < 3 ? "0" : e.misc[0].c_str() + 2); line("Misc 0 " + std::to_string(i)); misc = true; }
        else for (auto& m : e.misc) { line("Misc " + m); misc = true; }
        if (e.range > 0) line("Range " + F(e.range));
        if (e.jumpHeight > 0) line("JumpHeight " + F(e.jumpHeight));
        static const std::map<std::string, const char*> voice = { { "egg", "RR_Egg" }, { "easter_egg", "RR_Egg" }, { "carrot", "RR_Carrot" }, { "chick", "RR_Chick" } };
        const char* own = nullptr;
        for (auto& [who, set] : voice) if (Starts(n, who.c_str()) && ty != "BONUS" && ty != "BULLET") own = set;
        if (t) for (auto& l : t->lines) {
            if (!misc && Starts(l, "Misc")) { line(l); continue; }
            if (!Inherits(l)) continue;
            if (own && Starts(l, "Sound")) {
                if (Starts(l, "Sound Footsteps")) continue;
                const auto q = l.find('"'), z = l.find('"', q + 1);
                if (q == std::string::npos || z == std::string::npos) continue;
                if (Starts(l, "Sound Jump") && ty == "ENEMY_SHOOT") continue;
                line(l.substr(0, q + 1) + own + l.substr(z));
                continue;
            }
            line(l);
        }
        const auto flag = [&](bool on, const char* f) { if (on && b.find(std::string("\t") + f) == std::string::npos) line(f); };
        flag(e.noCameraCollision, "NoCameraCollision");
        flag(e.noShadow, "NoShadow");
        flag(e.noRotation, "NoRotation");
        const bool lit = !creature && (k == "Rectform" || k == "Wall" || k == "Pillar" || k == "Platform" || k == "Exit" || k == "Decoration");
        if (n == "flowers" && lit) { flag(true, "IgnoreAOReceive"); flag(true, "IgnoreAOCasting"); }
        std::string name = "RR_" + e.name;
        for (char& ch : name) if (ch == ' ' || ch == '.') ch = '_';
        newElements += "Element (" + std::to_string((stands ? kStillId : kFirstId) + uint32_t(index)) + ", \"" + name + (stands ? "_Still" : "") + "\", " + k + ")\n{\n" + b + "}\n";
        return true;
    }

    std::string Sounds() {
        std::string t;
        const auto set = [&](const char* name, const char* numbers, std::initializer_list<const char*> files) {
            int i = 0;
            std::string pre = std::string(name);
            for (char& c : pre) c = char(tolower(uint8_t(c)));
            for (const char* f : files) {
                std::string wav;
                char n[8];
                std::snprintf(n, sizeof n, "_%02d", ++i);
                if (src.rosso->Read(std::string("sfx/") + f + ".wav", wav)) out["audio/sounds/" + pre + n + ".wav"] = wav;
            }
            t += std::string("Set3D (\"") + name + "\", " + numbers + ")\n{\n\tFiles \"" + pre + "_\"\n}\n\n";
        };
        set("RR_Egg", "0.9, 20,\t\t3, 15", { "egg01", "egg02" });
        set("RR_Carrot", "0.8, 10,\t\t6, 22", { "carrot" });
        set("RR_Chick", "1.2, 6,\t\t6, 25", { "bird" });
        return t;
    }

    // The village behind the main menu is a level of the game's, and Santa stands in it as the player's character. Beside him now
    // stands Rosso with the vegetables of his game, and one of his carrots and an egg go about there.
    void MenuScene() {
        std::string file, raw, err;
        level::Level lv;
        if (!src.hd->Read("levels/main_menu.dat", file) || !level::Unpack(file, raw, &lv, err) || lv.records.size() < 60) { log("menu scene: " + (err.empty() ? std::string("not as expected") : err)); return; }
        const auto id = [this](const char* name) -> uint32_t { for (size_t i = 0; i < old.size(); ++i) if (used.count(int(i)) && Norm(old[i].name) == name) return kFirstId + uint32_t(i); return 0; };
        newElements += "Element (" + std::to_string(kMenuRosso) + ", \"RR_Rosso_Menu\", EnemyElevator)\n{\n\tResource \"rossoplus_01.crf\"\n\tRadius 0.1 0\n\tScaling 1.5\n\tSpeed 1\n"
                       "\tAnimation Walk \"rossoplus_idle_loop_01.caf\" 0.5\n\tRimLight 0.5 1.0\t\t0.2 0.23 0.30\n}\n";
        const auto add = [&](uint32_t element, level::Vec3 a, int turns, int32_t path = -1) {
            if (!element) return;
            level::Record r;
            r.element = element;
            r.a = r.b = a;
            r.rotation = uint8_t(turns);
            r.path = path;
            lv.records.push_back(r);
        };
        const auto walk = [&](int32_t no, std::initializer_list<level::Vec3> way) { level::Path p; p.id = no; p.points = way; lv.paths.push_back(std::move(p)); return no; };
        add(kMenuRosso, { 0.15f, 15.0f, 1.25f }, 3);
        // Two of the presents on Rosso's side become vegetables (nothing in the level's light map belongs to a present).
        int veg = 0;
        for (auto& r : lv.records) if ((r.element == 343 || r.element == 344) && r.a.z > 1.f && veg < 2) { if (const uint32_t v = id(veg ? "present_b" : "present_a")) r.element = v; if (!veg) r.a.z += 0.35f; ++veg; }
        if (const uint32_t v = id("carrot")) add(v, { -6.5f, 14.0f, -4.6f }, 0, walk(40, { { -6.5f, 14.0f, -4.6f }, { -4.2f, 14.0f, -4.6f }, { -1.9f, 14.0f, -4.6f }, { -4.2f, 14.0f, -4.6f } }));
        if (const uint32_t v = id("egg")) add(v, { -4.3f, 14.0f, 10.0f }, 2, walk(41, { { -4.3f, 14.0f, 10.0f }, { -4.3f, 14.0f, 2.0f } }));
        out["levels/main_menu.dat"] = level::Pack(lv);
        log("menu scene: " + std::to_string(lv.records.size()) + " pieces");
    }

    static std::string Sky(float floor, int i) {
        // A spring day: clear in the morning of each chapter, warmer towards its end. The fog keeps to the depths.
        static const char* const sun[4] = { "1.00 0.93 0.76\t0.62", "1.00 0.90 0.68\t0.64", "1.00 0.86 0.60\t0.66", "1.00 0.78 0.50\t0.68" };
        static const char* const angles[4] = { "100.0\t-52.0", "110.0\t-46.0", "120.0\t-40.0", "130.0\t-32.0" };
        const size_t k = size_t(i % 4);
        return std::string("AmbientLightColor 0\t0.33 0.38 0.45\t0.90\nAmbientLightColor 1\t0.20 0.23 0.17\t0.90\nDirectionalLightColor\t") + sun[k] + "\nDirectionalLightAngles\t" + angles[k] +
               "\nFogColor\t0.60 0.75 0.82\nFogDepthRanges\t90  60\nFogHeightRanges\t" + F(floor - 14.f) + "  14\nSkyColors\t2.2 3.6 4.4\t2.6 3.4 3.4\nSkySunColors\t2.4 2.2 1.6\t0.8 0.7 0.5\n" +
               "SnowFieldLowerYLimit\t" + std::to_string(int(std::floor(floor / 14.f))) + "\n";
    }

    bool Level(int i) {
        const int file = i < 18 ? i : i + 2;                                  // 0-17, 20-22
        const int chapter = kRossoChapters + (i < 16 ? i / 4 : i < 18 ? 4 : 5);
        const int slot = i < 16 ? 601 + i % 4 : i < 18 ? 603 + (i - 16) : 602 + (i - 18);   // a short chapter ends the slot, so its last level ends it
        level::Level lv;
        std::vector<LitPiece> lit;
        float floor = 1e9f, exit[3] = { 0, 0, 0 };
        bool haveExit = false;
        int presents = 0;
        for (auto& r : levels[size_t(i)].records) {
            if (r.element < 0 || size_t(r.element) >= old.size()) continue;
            const OldElement& e = old[size_t(r.element)];
            if (Dropped(e)) continue;
            const bool stands = Travels(e) && Same(r);
            level::Record q;
            q.element = (stands ? kStillId : kFirstId) + uint32_t(r.element);
            q.index = int32_t(lv.records.size());
            q.a = { r.a[0], r.a[1], r.a[2] };
            q.b = { r.b[0], r.b[1], r.b[2] };
            q.rotation = uint8_t(r.rot & 3);
            q.path = r.path;
            const std::string& ty = e.type;
            if (ty == "EXIT") { std::copy(r.a, r.a + 3, exit); haveExit = true; }
            presents += ty == "BONUS";
            if (ty == "RECTFORM" || ty == "PLATTFORM") floor = std::min(floor, r.a[1]);
            const Piece& p = pieces.at(Stem(e.file));
            const bool isLit = (ty == "RECTFORM" || ty == "WALL" || ty == "PILLAR" || ty == "PLATTFORM" || ty == "DECO" || ty == "EXIT") && p.clips == 0 && p.hi - p.lo > 0.05f;
            const bool sheet = Norm(e.name) == "flowers";
            if (isLit || (sheet && !p.mesh.parts.empty())) {
                LitPiece l;
                l.mesh = &p.mesh;
                l.at.turns = q.rotation;
                l.at.scale = e.scaling;
                l.at.at = { r.a[0], r.a[1], r.a[2] };
                l.record = uint32_t(lv.records.size());
                l.casts = !sheet;
                const std::string name = Norm(e.name);
                for (const char* a : { "fir_tree", "leaf", "flower", "creeper", "blade", "blume" }) l.airy |= name.find(a) != std::string::npos;
                if (!sheet) for (float s : p.side) l.side.push_back(s * e.scaling);
                lit.push_back(std::move(l));
            } else if (ty == "RECTFORM" && p.hi - p.lo <= 0.05f && p.clips == 0) {   // flat floors
                LitPiece l;
                l.mesh = &p.mesh;
                l.at.turns = q.rotation;
                l.at.scale = e.scaling;
                l.at.at = { r.a[0], r.a[1], r.a[2] };
                l.record = uint32_t(lv.records.size());
                for (float s : p.side) l.side.push_back(s * e.scaling);
                lit.push_back(std::move(l));
            }
            lv.records.push_back(q);
        }
        for (auto& w : levels[size_t(i)].paths) {
            level::Path p;
            p.id = w.id;
            for (auto& x : w.points) p.points.push_back({ x[0], x[1], x[2] });
            lv.paths.push_back(std::move(p));
        }
        const uint32_t head[2] = { 1, i < 16 ? 600u : 720u };
        const float start[4] = { 0, 18, 0, 90 };
        memcpy(lv.trailer, head, 8);
        memcpy(lv.trailer + 8, start, 16);
        const std::string dir = "hard/" + std::to_string(chapter) + "/", base = dir + "levels/" + std::to_string(slot);
        std::map<std::string, std::string> pages;
        const level::Lightmap lm = BakeLevel(lit, slot, pages);
        for (auto& [n, d] : pages) out[dir + n] = std::move(d);
        out[base + ".dat"] = level::Pack(lv);
        out[base + ".lmd"] = level::WriteLightmap(lm);
        out[base + ".txt"] = Sky(floor, i);
        std::string& info = out[dir + "chapter.txt"];
        if (info.empty()) info = "seed 1\nhard " + std::to_string(chapter) + "\nversion " + std::to_string(kRossoVersion) + "\n";
        if (haveExit) info += "exit " + std::to_string(slot) + " " + F(exit[0]) + " " + F(exit[1]) + " " + F(exit[2]) + "\n";
        log("rosso level " + std::to_string(file) + ": " + std::to_string(lv.records.size()) + " pieces, " + std::to_string(presents) + " presents, " + std::to_string(lm.pages.size()) + " light pages" + (haveExit ? "" : ", NO EXIT"));
        return true;
    }
};
} // namespace

bool ImportRosso(const Sources& s, Files& out, const LogFn& log) { return s.rosso && Importer(s, out, log).Run(); }

// The interface of his game has no picture of the eggs (its counters showed vegetables), so they are drawn from their models: seen a little
// from above, with the light over the left shoulder. There is one triangle after another and a depth for each point.
bool EggIcons(const Sources& s, Picture out[3], const LogFn& log) {
    static const char* const kEgg[3] = { "easter_egg_a", "easter_egg_c", "easter_egg_b" };
    constexpr int kSide = 200, kFine = 3, kBig = kSide * kFine;
    for (int e = 0; e < 3; ++e) {
        std::string file, err;
        XNode root;
        Model m;
        if (!s.rosso->Read(std::string("gfx/") + kEgg[e] + ".x", file) || !ParseX(file, root, err) || !BuildModel(root, 0.01f, m, err)) { log(std::string("counters: ") + kEgg[e] + ": " + (err.empty() ? "missing" : err)); return false; }
        Smooth(m, 80.f);
        Refine(m);
        Refine(m);
        V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
        const float cy = std::cos(0.5f), sy = std::sin(0.5f), cx = std::cos(0.3f), sx = std::sin(0.3f);
        const auto turn = [&](const V3& p) { const float x = p.x * cy + p.z * sy, z = -p.x * sy + p.z * cy; return V3{ x, p.y * cx - z * sx, p.y * sx + z * cx }; };
        for (auto& q : m.parts) for (auto& v : q.v) {
            v.p = turn(v.p); v.n = turn(v.n);
            lo = { std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z) }; hi = { std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z) };
        }
        const float scale = (kBig - 12.f) / std::max({ hi.x - lo.x, hi.y - lo.y, 1e-6f }), ox = kBig * .5f - (lo.x + hi.x) * .5f * scale, oy = kBig * .5f + (lo.y + hi.y) * .5f * scale;
        std::vector<float> depth(size_t(kBig) * kBig, 1e9f), rgb(size_t(kBig) * kBig * 3, 0.f);
        for (auto& q : m.parts) {
            Picture t;
            bool ok = false;
            for (const char* pre : { "maps/", "maps/#" }) for (const char* end : { ".dds", ".tga" }) if (!ok && s.rosso->Read(pre + q.texture + end, file)) ok = DecodePicture(file, t, err);
            for (size_t i = 0; i + 2 < q.index.size(); i += 3) {
                const ModelVertex* v[3] = { &q.v[q.index[i]], &q.v[q.index[i + 1]], &q.v[q.index[i + 2]] };
                float x[3], y[3];
                for (int k = 0; k < 3; ++k) { x[k] = v[k]->p.x * scale + ox; y[k] = oy - v[k]->p.y * scale; }
                const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
                if (std::fabs(area) < 1e-6f) continue;
                const int x0 = std::max(0, int(std::min({ x[0], x[1], x[2] }))), x1 = std::min(kBig - 1, int(std::max({ x[0], x[1], x[2] })) + 1), y0 = std::max(0, int(std::min({ y[0], y[1], y[2] }))), y1 = std::min(kBig - 1, int(std::max({ y[0], y[1], y[2] })) + 1);
                for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
                    const float fx = float(px) + .5f, fy = float(py) + .5f;
                    const float b = ((fx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (fy - y[0])) / area, c = ((x[1] - x[0]) * (fy - y[0]) - (fx - x[0]) * (y[1] - y[0])) / area, a = 1.f - b - c;
                    if (a < -1e-4f || b < -1e-4f || c < -1e-4f) continue;
                    const float z = a * v[0]->p.z + b * v[1]->p.z + c * v[2]->p.z;
                    const size_t at = size_t(py) * kBig + size_t(px);
                    if (z >= depth[at]) continue;
                    depth[at] = z;
                    float n[3] = { a * v[0]->n.x + b * v[1]->n.x + c * v[2]->n.x, a * v[0]->n.y + b * v[1]->n.y + c * v[2]->n.y, a * v[0]->n.z + b * v[1]->n.z + c * v[2]->n.z };
                    const float l = std::max(1e-6f, std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])), way = n[2] > 0.f ? -1.f : 1.f;
                    const float light = std::max(0.f, (-.42f * n[0] + .68f * n[1] - .60f * n[2]) / l * way), shine = std::pow(light, 24.f) * 70.f;
                    float u = a * v[0]->u + b * v[1]->u + c * v[2]->u, w = a * v[0]->v + b * v[1]->v + c * v[2]->v;
                    u -= std::floor(u); w -= std::floor(w);
                    static const uint8_t plain[4] = { 200, 200, 200, 255 };
                    const uint8_t* p = ok && t.w ? t.At(std::min(t.w - 1, int(u * float(t.w))), std::min(t.h - 1, int(w * float(t.h)))) : plain;
                    for (int k = 0; k < 3; ++k) rgb[at * 3 + size_t(k)] = std::min(255.f, float(p[k]) * (.55f + .75f * light) + shine);
                }
            }
        }
        Picture& o = out[e];
        o.w = o.h = kSide; o.alpha = true;
        o.px.assign(size_t(kSide) * kSide * 4, 0);
        for (int y = 0; y < kSide; ++y) for (int x = 0; x < kSide; ++x) {
            float sum[3]{};
            int n = 0;
            for (int j = 0; j < kFine; ++j) for (int i = 0; i < kFine; ++i) {
                const size_t at = size_t(y * kFine + j) * kBig + size_t(x * kFine + i);
                if (depth[at] > 1e8f) continue;
                ++n;
                for (int k = 0; k < 3; ++k) sum[k] += rgb[at * 3 + size_t(k)];
            }
            if (!n) continue;
            uint8_t* p = o.At(x, y);
            for (int k = 0; k < 3; ++k) p[k] = uint8_t(sum[k] / float(n));
            p[3] = uint8_t(n * 255 / (kFine * kFine));
        }
    }
    return true;
}
} // namespace scit::importer
