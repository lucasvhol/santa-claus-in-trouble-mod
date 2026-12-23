#include "importer/importer.hpp"
#include "importer/fur.hpp"
#include "importer/model.hpp"
#include "importer/texture.hpp"
#include <algorithm>

namespace scit::importer {
namespace {
struct Hero { const char *model, *picture, *name; bool refine; int bigger; };

bool One(const random::GameData& hd, const Xpk& x, const Hero& h, Files& out, const LogFn& log) {
    std::string mesh, ani, pic, err;
    if (!x.Read(std::string("gfx/") + h.model + ".x", mesh) || !x.Read(std::string("gfx/") + h.model + ".ani", ani) || !x.Read(std::string("maps/") + h.picture + ".dds", pic)) {
        log(std::string(h.name) + ": files missing"); return false;
    }
    XNode root;
    std::vector<AniClip> clips;
    Model m;
    std::vector<santa_anim::Clip> caf;
    if (!ParseX(mesh, root, err) || !ParseAni(ani, clips, err) || !BuildModel(root, 0.01f, m, err) || !BuildClips(root, clips, 0.01f, m, caf, err)) {
        log(std::string(h.name) + ": " + err); return false;
    }
    Picture p;
    if (!DecodePicture(pic, p, err)) { log(std::string(h.name) + ": " + err); return false; }
    Picture shine;
    if (h.bigger) p = Enhance(p, h.bigger);
    if (h.refine) {
        Smooth(m, 80.f);
        Refine(m);
        SoftenJoints(m, 7);
        if (!PaintCoat(m, p, shine)) shine = Shine(p, 0.35f);
        Refine(m);
        AddLids(m);
    } else shine = Shine(p, 0.12f);
    const std::string n = h.name;
    WriteOptions w;
    w.hero = true;
    if (h.refine) w.rim[0] = 0.07f, w.rim[1] = 0.075f, w.rim[2] = 0.09f;   // the game's strong rim of light made his fur look like glazed china
    w.colour = [&](const std::string&) { return n + "_c"; };
    w.shine = [&](const std::string&) { return n + "_x"; };
    out["textures/" + n + "_c.dds"] = EncodeDds(p);
    out["textures/" + n + "_x.dds"] = EncodeDds(shine);
    out["assets/" + n + "_01.crf"] = WriteCrf(m, w);
    // Both games keep their clips in the same order, and the HD Santa's are the same ones again: his step and voice marks fit.
    static const char* const role[] = { "walk_loop_01", "idle_loop_01", "jump_loop_01", "falling_loop_01", "landing_01", "idle_loop_03", nullptr, "idle_loop_02", "dying_loop_01" };
    for (size_t i = 0; i < caf.size() && i < 9; ++i) {
        if (!role[i]) continue;
        std::string shipped;
        santa_anim::Clip c;
        if (hd.Read(std::string("assets/santa_claus_") + role[i] + ".caf", shipped) && santa_anim::Decode(shipped, c, err)) { caf[i].events = c.events; caf[i].loop = c.loop; }
        out["assets/" + n + "_" + role[i] + ".caf"] = santa_anim::Encode(caf[i]);
    }
    size_t t = 0, v = 0;
    for (auto& q : m.parts) { t += q.index.size() / 3; v += q.v.size(); }
    log(n + ": " + std::to_string(m.bones.size()) + " bones, " + std::to_string(v) + " vertices, " + std::to_string(t) + " triangles");
    return true;
}
} // namespace

bool ImportHeroes(const Sources& s, Files& out, const LogFn& log) {
    bool ok = true;
    if (s.rosso) {
        ok &= One(*s.hd, *s.rosso, { "hase_000", "hase", "rosso", false, 0 }, out, log);
        ok &= One(*s.hd, *s.rosso, { "hase_000", "hase", "rossoplus", true, 2 }, out, log);
    }
    if (s.classic) ok &= One(*s.hd, *s.classic, { "weihnachtsman_000", "nicolaus", "classicsanta", false, 0 }, out, log);
    return ok;
}
} // namespace scit::importer
