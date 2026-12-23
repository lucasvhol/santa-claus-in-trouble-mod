#include "importer/importer.hpp"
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
    if (h.refine) { Smooth(m, 80.f); Refine(m); }
    if (h.bigger) p = Enhance(p, h.bigger);
    // The rabbit's fur is a bluish grey (182 183 203): in a night level he turned blue all over. The enhanced one has white fur,
    // as bright as the trim of Santa's coat; what has a colour of its own (the bow, the basket, the eyes) stays.
    if (h.bigger) for (size_t i = 0; i + 3 < p.px.size(); i += 4) {
        const int hi = std::max({ p.px[i], p.px[i + 1], p.px[i + 2] }), lo = std::min({ p.px[i], p.px[i + 1], p.px[i + 2] });
        const float fur = std::clamp((70.f - float(hi - lo)) / 30.f, 0.f, 1.f) * std::clamp((float(lo) - 40.f) / 60.f, 0.f, 1.f);
        const float to[3] = { 1.27f, 1.22f, 1.02f };
        for (int k = 0; k < 3; ++k) p.px[i + k] = uint8_t(std::min(255.f, float(p.px[i + k]) * (1.f + (to[k] - 1.f) * fur)));
    }
    const std::string n = h.name;
    WriteOptions w;
    w.hero = true;
    w.colour = [&](const std::string&) { return n + "_c"; };
    w.shine = [&](const std::string&) { return n + "_x"; };
    out["textures/" + n + "_c.dds"] = EncodeDds(p);
    out["textures/" + n + "_x.dds"] = EncodeDds(Shine(p, h.refine ? 0.35f : 0.12f));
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
