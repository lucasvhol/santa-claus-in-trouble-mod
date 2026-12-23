// Offline Random chapter tool. Reads the game's archives, never starts the game, writes only to <outDir>.
//   scit_level_tool roundtrip <game dir>                  every level: decode -> write -> decode, byte-exact
//   scit_level_tool sections  <game dir>                  every section on its own: entry -> exit walkable?
//   scit_level_tool genmany   <game dir> <count>          many chapters: route / overlap / lightmap-id checks
//   scit_level_tool gen       <game dir> <seed> <outDir>  one chapter's files
//   scit_level_tool audit     <game dir> <NNN|.dat ...>  v97: finished files: all in reach, and how they are filled
//   scit_level_tool hazards   <game dir>                  v12: how the originals place hazards / movers, trailers
//   scit_level_tool bakegate  <game dir> <NNN|all> [dist rays step falloff turnsense]
//                                                         bake each original level's occlusion from its own
//                                                         layout and compare with the shipped lightmaps
#include "random/level.hpp"
#include "random/levelgen.hpp"
#include "random/blueprint.hpp"
#include "random/pak_index.hpp"
#include "random/bake.hpp"
#include "random/levelwalk.hpp"
#include "random/own_pieces.hpp"
#include "importer/own_models.hpp"
#include "random/mesh.hpp"
#include "random/relight.hpp"
#include "rendering/backdrop_plan.hpp"
#include "anim/santa_skin.hpp"
#include "overlay/game_skin.hpp"
#include <fcntl.h>
#include <io.h>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <Windows.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {
// The game's list of pieces with our own in it, as the mod writes it (random/own_pieces.hpp).
levelwalk::Elements LoadPieces(const std::string& et, const std::string& pt, const levelgen::ReadFn& read = {}) {
    namespace own = scit::random::own;
    return levelwalk::LoadElements(own::With(et, own::kElements), own::With(pt, own::kPhysics), read);
}
using namespace level;
using scit::random::GameData;

std::wstring W(const char* s) { return std::wstring(s, s + strlen(s)); }

bool OpenGame(const std::wstring& dir, GameData& g) {
    std::string err;
    if (!g.Open(dir, err)) { fprintf(stderr, "%s\n", err.c_str()); return false; }
    return true;
}
levelgen::ReadFn Reader(const GameData& g) {
    return [&g](const std::string& path, std::string& out) { return g.Read(path, out); };
}

int RoundTrip(const std::wstring& dir) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    int ok = 0, bad = 0;
    for (int ep = 0; ep <= 5; ++ep)
        for (int l = 1; l <= 11; ++l) {
            char path[32];
            snprintf(path, sizeof path, "levels/%03d.dat", ep * 100 + l);
            std::string file, raw, raw2, err;
            if (!g.Read(path, file)) continue;
            Level lv, again;
            if (!Unpack(file, raw, &lv, err)) { printf("%s skipped: %s\n", path, err.c_str()); continue; }
            const bool same = WriteBody(lv) == raw && Unpack(Pack(lv), raw2, &again, err) && raw2 == raw &&
                              memcmp(again.trailer, lv.trailer, 24) == 0 && again.version == lv.version;
            printf("%-18s %s (%zu records)\n", path, same ? "ok" : "MISMATCH", lv.records.size());
            same ? ++ok : ++bad;
        }
    printf("%d ok, %d mismatched\n", ok, bad);
    return bad ? 1 : 0;
}

int Sections(const std::wstring& dir) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    levelgen::Library lib;
    std::string err;
    if (!lib.Load(Reader(g), err)) { fprintf(stderr, "library: %s\n", err.c_str()); return 1; }
    int bad = 0;
    printf("%s", levelgen::CheckSections(lib, &bad).c_str());
    printf("%d sections fail on their own (library %.0f ms)\n", bad, lib.loadMs);
    return 0;
}

// Regression run, like the mod: chapters back to back, the last two runs' sections held back.
int GenerateMany(const std::wstring& dir, int count) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    levelgen::Library lib;
    std::string err;
    if (!lib.Load(Reader(g), err)) { fprintf(stderr, "library: %s\n", err.c_str()); return 1; }
    printf("library loaded in %.0f ms\n", lib.loadMs);
    int failed = 0, levels = 0, badIds = 0, noExit = 0, overlaps = 0, misses = 0, hops = 0, joins = 0;
    double buildMs = 0, maxBuild = 0, walked = 0;
    std::vector<std::set<std::string>> lastRuns;
    for (int i = 0; i < count; ++i) {
        const uint32_t seed = 0x51A7A000u + uint32_t(i) * 7919u;
        levelgen::Chapter ch;
        std::set<std::string> avoid;
        for (auto& r : lastRuns) avoid.insert(r.begin(), r.end());
        if (!levelgen::BuildChapter(lib, seed, ch, err, &avoid)) { ++failed; printf("seed %08X FAILED: %s\n", seed, err.c_str()); continue; }
        std::set<std::string> mine;
        for (auto& l : ch.levels) mine.insert(l.sections.begin(), l.sections.end());
        lastRuns.push_back(mine);
        if (lastRuns.size() > 2) lastRuns.erase(lastRuns.begin());
        buildMs += ch.buildMs;
        maxBuild = std::max(maxBuild, double(ch.buildMs));
        for (auto& l : ch.levels) {
            ++levels;
            failed += !l.routeOk;
            overlaps += l.overlaps;
            misses += l.rotationMisses;
            hops += l.hops;
            joins += int(l.sections.size()) - 1;
            walked += l.walked;
            char base[32];
            snprintf(base, sizeof base, "levels/%03d", l.number);
            Level lv; std::string raw; Lightmap lm;
            if (!Unpack(ch.files[std::string(base) + ".dat"], raw, &lv, err) || !ParseLightmap(ch.files[std::string(base) + ".lmd"], lm, err)) { ++badIds; continue; }
            std::vector<char> lit(lv.records.size(), 0);
            for (auto& e : lm.entries) { if (e.record >= lit.size()) { ++badIds; continue; } lit[e.record] = 1; }
            for (size_t k = 0; k < lv.records.size(); ++k) badIds += lv.records[k].index != (lit[k] ? int32_t(k) : -1);
            float ex[3];
            if (!levelgen::ExitStand(lib, ch.files[std::string(base) + ".dat"], ex)) ++noExit;
        }
        if (i < 3) printf("%s", levelgen::Describe(ch).c_str());
    }
    printf("%d chapters, %d levels: %d failed routes, %d overlaps, %d lightmap-id errors, %d without an exit, %d rolls unmatched\n",
           count, levels, failed, overlaps, badIds, noExit, misses);
    printf("build %.0f ms average, %.0f ms worst | walked %.0f m average | joins %d (%d hops)\n", count ? buildMs / count : 0, maxBuild,
           levels ? walked / levels : 0, joins, hops);
    return failed || badIds || noExit || overlaps ? 1 : 0;
}

int Generate(const std::wstring& dir, uint32_t seed, const std::wstring& out, bool relit = true, const char* plan = nullptr, bool cut = false) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    std::string err;
    levelgen::Chapter ch;
    const auto t0 = std::chrono::steady_clock::now();
    if (plan) {   // v27: a chapter's plans (1-5) or a plan file; its design report
        std::string text;
        if (strlen(plan) <= 2) text = scit::random::BlueprintOf(atoi(plan));
        else {
            std::ifstream f(plan, std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(f), {});
            for (const char* junk : { "R\"PLAN(", ")PLAN\"," }) for (size_t p; (p = text.find(junk)) != std::string::npos;) text.erase(p, strlen(junk));
            for (size_t p = 0; (p = text.find("//", p)) != std::string::npos;)   // v93: a blueprints/*.inc as it is (its C++ comment lines)
                if (p == 0 || text[p - 1] == '\n') text.erase(p, text.find('\n', p) - p); else p += 2;
        }
        if (cut) {   // v112: the Blizzard cut
            std::vector<scit::random::CutReport> cr;
            if (!scit::random::BuildCuts(Reader(g), text, ch, cr, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
            for (auto& r : cr) {
                printf("%d from %d \"%s\": %d tiles laid, %d changed beside them, %d pieces out, %d moved, %d put, %d creatures added, %d in all, %zu problems\n", r.number, r.from,
                       r.name.c_str(), r.tiles, r.retiled, r.dropped, r.moved, r.put, r.foes, r.creatures, r.problems.size());
                for (auto& p : r.problems) printf("   ! %s\n", p.c_str());
            }
        }
        std::vector<scit::random::BlueprintReport> br;
        if (!cut && !scit::random::BuildBlueprints(Reader(g), text, ch, br, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
        for (auto& r : br) {
            printf("%d \"%s\": %d records (%d tiles, %d wall blocks), %d + %d + %d presents, %d creatures, %d checkpoints, %.0f m to the exit, %zu problems\n", r.number, r.name.c_str(),
                   r.records, r.tiles, r.walls, r.presents[0], r.presents[1], r.presents[2], r.creatures, r.saves, double(r.length), r.problems.size());
            if (r.narrow >= 0) printf("   narrow floor %d%%, scenery near it %d\n", r.narrow, r.nearby);
            for (auto& p : r.problems) printf("   ! %s\n", p.c_str());
            for (auto& [q, p] : r.crowd) if (q.path < 0) printf("   + %u stands at %.1f %.1f %.1f\n", q.element, double(q.a.x), double(q.a.y), double(q.a.z)); else printf("   + %u at %.1f %.1f %.1f to %.1f %.1f %.1f\n", q.element, double(p.points[0].x), double(p.points[0].y), double(p.points[0].z), double(p.points[1].x), double(p.points[1].y), double(p.points[1].z));
            if (getenv("ROUTE")) printf("   route %s\n", r.route.c_str());
        }
        if (out == L"-") return 0;
    } else if (!levelgen::BuildChapter(Reader(g), seed, ch, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
    const auto t1 = std::chrono::steady_clock::now();
    scit::random::Relighter relight;
    // Experiments: SCIT_RELIGHT="rays step distance threads".
    if (const char* e = getenv("SCIT_RELIGHT")) sscanf(e, "%d %d %f %d", &relight.rays, &relight.step, &relight.distance, &relight.threads);
    relight.fresh = plan != nullptr && !cut;
    std::vector<scit::random::RelightReport> rr;
    if (relit && (!relight.Load(Reader(g), err) || !relight.Apply(ch, rr, err))) {
        fprintf(stderr, "relight: %s\n%s", err.c_str(), levelgen::Describe(ch).c_str());
        return 1;
    }
    if (!relit)   // the old way, for comparison: source pages copied under the level's names (no lifts)
        for (auto& [dest, src] : ch.textures) { std::string data; if (g.Read(src, data)) ch.pages[dest] = data; }
    const auto t2 = std::chrono::steady_clock::now();
    CreateDirectoryW(out.c_str(), nullptr);
    CreateDirectoryW((out + L"\\levels").c_str(), nullptr);
    CreateDirectoryW((out + L"\\textures").c_str(), nullptr);
    auto write = [&](const std::string& path, const std::string& data) {
        std::wstring name = out + L"\\" + W(path.c_str());
        std::replace(name.begin(), name.end(), L'/', L'\\');
        std::ofstream(name, std::ios::binary).write(data.data(), std::streamsize(data.size()));
    };
    for (auto& [path, data] : ch.files) write(path, data);
    for (auto& [path, data] : ch.pages) write(path, data);
    for (const auto& l : ch.levels) {   // analysis aid: source (level, record) of every record
        std::string o;
        for (auto& [n, r] : l.origin) o += std::to_string(n) + " " + std::to_string(r) + "\n";
        write("levels/" + std::to_string(l.number) + ".origin", o);
    }
    printf("%s", levelgen::Describe(ch).c_str());
    printf("build %.0f ms, relight %.0f ms\n", std::chrono::duration<double, std::milli>(t1 - t0).count(),
           std::chrono::duration<double, std::milli>(t2 - t1).count());
    for (size_t i = 0; i < rr.size(); ++i)
        printf("  level %d: %d lit pieces, %d relit (%.0f texels baked twice), %d rectangles on %d pages, %.0f ms\n",
               ch.levels[i].number, rr[i].pieces, rr[i].changed, rr[i].bakedTexels, rr[i].entries, rr[i].pages, rr[i].ms);
    return 0;
}

// ---- baker gate ------------------------------------------------------------------------------------
namespace bk = scit::random::bake;
using scit::random::Mesh;
using scit::random::V3;

struct Fit {
    double n = 0, sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
    void Add(double x, double y) { n += 1; sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y; }
    void Merge(const Fit& o) { n += o.n; sx += o.sx; sy += o.sy; sxx += o.sxx; syy += o.syy; sxy += o.sxy; }
    double Corr() const {
        const double vx = n * sxx - sx * sx, vy = n * syy - sy * sy;
        return vx > 0 && vy > 0 ? (n * sxy - sx * sy) / std::sqrt(vx * vy) : 0;
    }
    double Slope() const { const double vx = n * sxx - sx * sx; return vx > 0 ? (n * sxy - sx * sy) / vx : 0; }
    double Icept() const { return n ? (sy - Slope() * sx) / n : 0; }
    // RMS error of y after the linear fit
    double Rmse() const {
        if (n < 2) return 0;
        const double b = Slope(), a = Icept();
        const double e = syy - 2 * a * sy - 2 * b * sxy + n * a * a + 2 * a * b * sx + b * b * sxx;
        return std::sqrt(std::max(0.0, e / n));
    }
};

struct Kit {
    levelwalk::Elements el;
    std::unordered_map<uint32_t, bk::LightFlags> flags;
    std::unordered_map<std::string, std::unique_ptr<Mesh>> meshes;
    const Mesh* MeshOf(const GameData& g, const std::string& res) {
        auto it = meshes.find(res);
        if (it != meshes.end()) return it->second.get();
        std::string data, why;
        std::unique_ptr<Mesh> m(new Mesh);
        std::string name = res;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return char(tolower(c)); });
        if (!g.Read("assets/" + name, data) || !scit::random::ParseMesh(data, *m, why)) m.reset();
        return (meshes[res] = std::move(m)).get();
    }
};

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(tolower(c)); });
    return s;
}
// Experiments: SCIT_GATE_SKIP=",Pillar,Wall," leaves those classes out of the scene as well.
bool IsSoft(const std::string& cls) {
    static const std::string extra = [] { const char* e = getenv("SCIT_GATE_SKIP"); return e ? std::string(e) : std::string(); }();
    return !extra.empty() && extra.find("," + cls + ",") != std::string::npos;
}

int BakeGate(const std::wstring& dir, const std::string& which, float dist, int rays, int step, bool falloff, int sense) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    Kit kit;
    std::string et, pt;
    g.Read("settings/elements.txt", et);
    g.Read("settings/physics.txt", pt);
    kit.el = LoadPieces(et, pt);
    kit.flags = bk::ParseLightFlags(et);
    std::vector<int> levels;
    for (int c = 1; c <= 5; ++c)
        for (int l = 1; l <= 4; ++l)
            if (which == "all" || atoi(which.c_str()) == c * 100 + l) levels.push_back(c * 100 + l);
    Fit all;
    std::map<std::string, Fit> byClass;
    printf("dist %.1f, %d rays, every %d texels, %s, turn sense %d\n", dist, rays, step, falloff ? "falloff" : "binary", sense);
    printf("level  samples  corr   fit: game = a + b*ao   rmse | worst pieces (corr)\n");
    for (int n : levels) {
        const auto t0 = std::chrono::steady_clock::now();
        char base[32];
        snprintf(base, sizeof base, "levels/%03d", n);
        std::string dat, lmdFile, raw, err;
        Level lv; Lightmap lm;
        if (!g.Read(std::string(base) + ".dat", dat) || !g.Read(std::string(base) + ".lmd", lmdFile) ||
            !Unpack(dat, raw, &lv, err) || !ParseLightmap(lmdFile, lm, err)) { printf("%d: %s\n", n, err.c_str()); continue; }
        std::vector<bk::Page> pages(lm.pages.size());
        for (size_t p = 0; p < lm.pages.size(); ++p) {
            std::string dds;
            if (!g.Read("textures/" + lm.pages[p] + ".dds", dds) || !bk::DecodePage(dds, pages[p])) { printf("%d: page %s\n", n, lm.pages[p].c_str()); }
        }
        // Rolled rotations, as the game rolls them at load.
        std::vector<int> rot(lv.records.size());
        {
            std::mt19937 mt(0xDEADBEAFu);
            for (size_t i = 0; i < lv.records.size(); ++i) {
                rot[i] = lv.records[i].rotation;
                if (lv.records[i].kind == 1 && kit.el.Get(lv.records[i].element).randomRotation) rot[i] = int(mt() & 3);
            }
        }
        auto placement = [&](size_t i) {
            const Record& r = lv.records[i];
            const auto& e = kit.el.Get(r.element);
            bk::Placement p;
            p.turns = sense ? (4 - rot[i]) & 3 : rot[i];
            p.scale = e.scaling;
            p.at = { r.a.x, r.a.y, r.a.z };
            auto f = kit.flags.find(r.element);
            if (f != kit.flags.end()) p.yOffset = f->second.yOffset;
            return p;
        };
        bk::Scene scene;
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const Record& r = lv.records[i];
            if (r.kind != 1) continue;
            const auto& e = kit.el.Get(r.element);
            auto f = kit.flags.find(r.element);
            if (e.resource.empty() || !bk::Casts(e.cls, f != kit.flags.end() ? &f->second : nullptr) || IsSoft(e.cls)) continue;
            if (const Mesh* m = kit.MeshOf(g, e.resource)) scene.Add(*m, placement(i));
        }
        scene.Build();
        std::unordered_map<int32_t, size_t> byId;
        for (size_t i = 0; i < lv.records.size(); ++i) if (lv.records[i].kind == 1 && lv.records[i].index >= 0) byId[lv.records[i].index] = i;
        std::atomic<size_t> next{ 0 };
        std::mutex mu;
        Fit lvFit;
        std::vector<std::pair<double, std::string>> worst;
        auto work = [&] {
            std::vector<bk::Sample> samples;
            for (;;) {
                const size_t k = next++;
                if (k >= lm.entries.size()) break;
                const LightEntry& le = lm.entries[k];
                auto it = byId.find(int32_t(le.record));
                if (it == byId.end() || le.page >= pages.size() || pages[le.page].g.empty()) continue;
                const Record& r = lv.records[it->second];
                const auto& e = kit.el.Get(r.element);
                const Mesh* m = kit.MeshOf(g, e.resource);
                const int mp = scit::random::MeshPartForLightmapPart(Lower(e.resource), int(le.part));
                if (!m || mp >= int(m->parts.size())) continue;
                const bk::Page& pg = pages[le.page];
                samples.clear();
                bk::SampleRect(m->parts[size_t(mp)], placement(it->second), le.x * pg.w, le.y * pg.h, le.w * pg.w, le.h * pg.h, step, samples);
                Fit f;
                for (const auto& s : samples) {
                    const float ao = scene.Ao(s.pos, s.n, dist, rays, uint32_t(s.tx * 7919 + s.ty * 104729 + int(le.page)), falloff);
                    f.Add(ao, pg.At(s.tx, s.ty) / 255.0);
                }
                std::lock_guard<std::mutex> lock(mu);
                lvFit.Merge(f);
                byClass[e.cls].Merge(f);
                if (f.n >= 20 && (f.n * f.syy - f.sy * f.sy) / (f.n * f.n) > 0.002)
                    worst.push_back({ f.Corr(), e.name + "#" + std::to_string(it->second) });
            }
        };
        std::vector<std::thread> pool;
        const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
        for (unsigned t = 0; t < hw; ++t) pool.emplace_back(work);
        for (auto& t : pool) t.join();
        std::sort(worst.begin(), worst.end());
        all.Merge(lvFit);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        printf("%d %8.0f  %.3f  a %.3f b %.3f   %.3f | %zu tris, %.1f s |", n, lvFit.n, lvFit.Corr(), lvFit.Icept(), lvFit.Slope(),
               lvFit.Rmse(), scene.Triangles(), ms / 1000);
        for (size_t w = 0; w < worst.size() && w < 3; ++w) printf(" %s (%.2f)", worst[w].second.c_str(), worst[w].first);
        size_t below = 0;
        for (auto& w : worst) below += w.first < 0.7;
        printf(" | %zu of %zu varied pieces below 0.7\n", below, worst.size());
    }
    printf("all    %8.0f  %.3f  a %.3f b %.3f   %.3f\n", all.n, all.Corr(), all.Icept(), all.Slope(), all.Rmse());
    for (auto& [c, f] : byClass) printf("  %-14s %8.0f  corr %.3f  a %.3f b %.3f rmse %.3f\n", c.c_str(), f.n, f.Corr(), f.Icept(), f.Slope(), f.Rmse());
    return 0;
}

void WriteGreyBmp(const std::wstring& file, int w, int h, const std::vector<uint8_t>& px) {
    const int row = (w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * h, '\0');
    auto put32 = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put32(2, uint32_t(d.size())); put32(10, 54); put32(14, 40); put32(18, uint32_t(w)); put32(22, uint32_t(h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint8_t v = px[size_t(h - 1 - y) * w + x];
            const size_t o = 54 + size_t(y) * row + size_t(x) * 3;
            d[o] = d[o + 1] = d[o + 2] = char(v);
        }
    std::ofstream(file, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}

// One piece's lightmap rectangle, every texel: our bake (fitted with a, b) | the game's | difference.
int BakePiece(const std::wstring& dir, int n, int rec, float dist, int rays, float a, float b, const std::wstring& out) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    Kit kit;
    std::string et, pt;
    g.Read("settings/elements.txt", et);
    g.Read("settings/physics.txt", pt);
    kit.el = LoadPieces(et, pt);
    kit.flags = bk::ParseLightFlags(et);
    char base[32];
    snprintf(base, sizeof base, "levels/%03d", n);
    std::string dat, lmdFile, raw, err;
    Level lv; Lightmap lm;
    if (!g.Read(std::string(base) + ".dat", dat) || !g.Read(std::string(base) + ".lmd", lmdFile) || !Unpack(dat, raw, &lv, err) ||
        !ParseLightmap(lmdFile, lm, err)) return 1;
    std::vector<int> rot(lv.records.size());
    std::mt19937 mt(0xDEADBEAFu);
    for (size_t i = 0; i < lv.records.size(); ++i) {
        rot[i] = lv.records[i].rotation;
        if (lv.records[i].kind == 1 && kit.el.Get(lv.records[i].element).randomRotation) rot[i] = int(mt() & 3);
    }
    auto placement = [&](size_t i) {
        const Record& r = lv.records[i];
        bk::Placement p;
        p.turns = rot[i];
        p.scale = kit.el.Get(r.element).scaling;
        p.at = { r.a.x, r.a.y, r.a.z };
        auto f = kit.flags.find(r.element);
        if (f != kit.flags.end()) p.yOffset = f->second.yOffset;
        return p;
    };
    bk::Scene scene;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        if (r.kind != 1) continue;
        const auto& e = kit.el.Get(r.element);
        auto f = kit.flags.find(r.element);
        if (e.resource.empty() || !bk::Casts(e.cls, f != kit.flags.end() ? &f->second : nullptr) || IsSoft(e.cls)) continue;
        if (const Mesh* m = kit.MeshOf(g, e.resource)) scene.Add(*m, placement(i));
    }
    scene.Build();
    const Record& r = lv.records[size_t(rec)];
    const Mesh* m = kit.MeshOf(g, kit.el.Get(r.element).resource);
    if (!m) return 1;
    int written = 0;
    for (const LightEntry& le : lm.entries) {
        const int mpart = scit::random::MeshPartForLightmapPart(Lower(kit.el.Get(r.element).resource), int(le.part));
        if (int32_t(le.record) != r.index || mpart >= int(m->parts.size())) continue;
        std::string dds;
        bk::Page pg;
        if (!g.Read("textures/" + lm.pages[le.page] + ".dds", dds) || !bk::DecodePage(dds, pg)) continue;
        const float x0 = le.x * pg.w, y0 = le.y * pg.h, w = le.w * pg.w, h = le.h * pg.h;
        const int W = int(w + 0.5f), H = int(h + 0.5f);
        std::vector<bk::Sample> samples;
        bk::SampleRect(m->parts[size_t(mpart)], placement(size_t(rec)), x0, y0, w, h, 1, samples);
        std::vector<uint8_t> img(size_t(W * 3 + 8) * H, 128);
        const int ix0 = int(std::floor(x0)), iy0 = int(std::floor(y0));
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) img[size_t(y) * (W * 3 + 8) + W + 4 + x] = pg.At(ix0 + x, iy0 + y);
        Fit f;
        for (const auto& s : samples) {
            const float ao = scene.Ao(s.pos, s.n, dist, rays, uint32_t(s.tx * 7919 + s.ty * 104729 + int(le.page)), false);
            const int x = s.tx - ix0, y = s.ty - iy0;
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            const int v = std::clamp(int((a + b * ao) * 255.f + 0.5f), 0, 255), gv = pg.At(s.tx, s.ty);
            img[size_t(y) * (W * 3 + 8) + x] = uint8_t(v);
            img[size_t(y) * (W * 3 + 8) + 2 * W + 8 + x] = uint8_t(std::clamp(128 + (v - gv), 0, 255));
            f.Add(ao, gv / 255.0);
        }
        const std::wstring file = out + L"_part" + std::to_wstring(le.part) + L".bmp";
        WriteGreyBmp(file, W * 3 + 8, H, img);
        printf("part %u: %dx%d texels, %zu covered, corr %.3f, fit a %.3f b %.3f\n", le.part, W, H, samples.size(), f.Corr(), f.Icept(), f.Slope());
        ++written;
    }
    return written ? 0 : 1;
}

// For every multi-part mesh: which mesh part each .lmd part really is (correlation of our bake with the
// game's texels for every pairing, over all its pieces in the 20 levels).
int PartMap(const std::wstring& dir) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    Kit kit;
    std::string et, pt;
    g.Read("settings/elements.txt", et);
    g.Read("settings/physics.txt", pt);
    kit.el = LoadPieces(et, pt);
    kit.flags = bk::ParseLightFlags(et);
    std::map<std::string, std::map<std::pair<int, int>, Fit>> acc;   // resource -> (lmd part, mesh part) -> fit
    std::mutex mu;
    for (int c = 1; c <= 5; ++c)
        for (int l = 1; l <= 4; ++l) {
            const int n = c * 100 + l;
            char base[32];
            snprintf(base, sizeof base, "levels/%03d", n);
            std::string dat, lmdFile, raw, err;
            Level lv; Lightmap lm;
            if (!g.Read(std::string(base) + ".dat", dat) || !g.Read(std::string(base) + ".lmd", lmdFile) || !Unpack(dat, raw, &lv, err) ||
                !ParseLightmap(lmdFile, lm, err)) continue;
            std::vector<bk::Page> pages(lm.pages.size());
            for (size_t p = 0; p < lm.pages.size(); ++p) { std::string dds; if (g.Read("textures/" + lm.pages[p] + ".dds", dds)) bk::DecodePage(dds, pages[p]); }
            std::vector<int> rot(lv.records.size());
            std::mt19937 mt(0xDEADBEAFu);
            for (size_t i = 0; i < lv.records.size(); ++i) {
                rot[i] = lv.records[i].rotation;
                if (lv.records[i].kind == 1 && kit.el.Get(lv.records[i].element).randomRotation) rot[i] = int(mt() & 3);
            }
            auto placement = [&](size_t i) {
                const Record& r = lv.records[i];
                bk::Placement p;
                p.turns = rot[i];
                p.scale = kit.el.Get(r.element).scaling;
                p.at = { r.a.x, r.a.y, r.a.z };
                auto f = kit.flags.find(r.element);
                if (f != kit.flags.end()) p.yOffset = f->second.yOffset;
                return p;
            };
            bk::Scene scene;
            for (size_t i = 0; i < lv.records.size(); ++i) {
                const Record& r = lv.records[i];
                if (r.kind != 1) continue;
                const auto& e = kit.el.Get(r.element);
                auto f = kit.flags.find(r.element);
                if (e.resource.empty() || !bk::Casts(e.cls, f != kit.flags.end() ? &f->second : nullptr) || IsSoft(e.cls)) continue;
                if (const Mesh* m = kit.MeshOf(g, e.resource)) scene.Add(*m, placement(i));
            }
            scene.Build();
            std::unordered_map<int32_t, size_t> byId;
            for (size_t i = 0; i < lv.records.size(); ++i) if (lv.records[i].kind == 1 && lv.records[i].index >= 0) byId[lv.records[i].index] = i;
            std::atomic<size_t> next{ 0 };
            auto work = [&] {
                std::vector<bk::Sample> samples;
                for (;;) {
                    const size_t k = next++;
                    if (k >= lm.entries.size()) break;
                    const LightEntry& le = lm.entries[k];
                    auto it = byId.find(int32_t(le.record));
                    if (it == byId.end() || le.page >= pages.size() || pages[le.page].g.empty()) continue;
                    const auto& e = kit.el.Get(lv.records[it->second].element);
                    const Mesh* m = kit.MeshOf(g, e.resource);
                    if (!m || m->parts.size() < 2) continue;
                    const bk::Page& pg = pages[le.page];
                    for (size_t mp = 0; mp < m->parts.size(); ++mp) {
                        samples.clear();
                        bk::SampleRect(m->parts[mp], placement(it->second), le.x * pg.w, le.y * pg.h, le.w * pg.w, le.h * pg.h, 6, samples);
                        Fit f;
                        for (const auto& s : samples)
                            f.Add(scene.Ao(s.pos, s.n, 12.f, 16, uint32_t(s.tx * 7919 + s.ty * 104729), false), pg.At(s.tx, s.ty) / 255.0);
                        std::lock_guard<std::mutex> lock(mu);
                        acc[e.resource][{ int(le.part), int(mp) }].Merge(f);
                    }
                }
            };
            std::vector<std::thread> pool;
            for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) pool.emplace_back(work);
            for (auto& t : pool) t.join();
            fprintf(stderr, "%d ", n);
        }
    fprintf(stderr, "\n");
    for (auto& [res, m] : acc) {
        const Mesh* mesh = kit.MeshOf(g, res);
        printf("%-30s parts:", res.c_str());
        for (auto& p : mesh->parts) printf(" %zuv/%zut", p.pos.size(), p.index.size() / 3);
        printf(" | lmd part -> best mesh part (corr; identity corr):");
        const int np = int(mesh->parts.size());
        for (int lp = 0; lp < np; ++lp) {
            int best = -1; double bc = -2;
            for (int mp = 0; mp < np; ++mp) {
                auto it = m.find({ lp, mp });
                if (it != m.end() && it->second.n > 0 && it->second.Corr() > bc) { bc = it->second.Corr(); best = mp; }
            }
            auto id = m.find({ lp, lp });
            printf(" %d->%d (%.2f; %.2f)", lp, best, bc, id != m.end() ? id->second.Corr() : 0.0);
        }
        printf("\n");
    }
    return 0;
}

// ---- view ------------------------------------------------------------------------------------------
// Top-down picture of a level as lit: every lit piece's triangles drawn with its lightmap (green of the
// page texel at the interpolated lightmap UV), the highest surface wins; unlit pieces flat grey-blue.
// Level and pages from <levelsDir> (levels/NNN.*, textures/*.dds), else from the game.
struct Img { int w = 0, h = 0; float x0 = 0, z0 = 0, px = 1; std::vector<uint8_t> rgb; };
void WriteBmp(const std::wstring& out, const Img& im) {
    const int row = (im.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * im.h, '\0');
    auto put32 = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put32(2, uint32_t(d.size())); put32(10, 54); put32(14, 40); put32(18, uint32_t(im.w)); put32(22, uint32_t(im.h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < im.h; ++y) memcpy(d.data() + 54 + size_t(y) * row, im.rgb.data() + size_t(y) * im.w * 3, size_t(im.w) * 3);
    std::ofstream(out, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}
int View(const std::wstring& dir, const std::wstring& levelsDir, int n, const std::wstring& out, float pxPerM, Img* result = nullptr,
         const float* crop = nullptr) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    auto readAny = [&](const std::string& path, std::string& data) {
        if (!levelsDir.empty()) {
            std::wstring f = levelsDir + L"\\" + W(path.c_str());
            std::replace(f.begin(), f.end(), L'/', L'\\');
            std::ifstream in(f, std::ios::binary);
            if (in) { data.assign(std::istreambuf_iterator<char>(in), {}); return true; }
        }
        return g.Read(path, data);
    };
    Kit kit;
    std::string et, pt;
    g.Read("settings/elements.txt", et);
    g.Read("settings/physics.txt", pt);
    kit.el = LoadPieces(et, pt);
    kit.flags = bk::ParseLightFlags(et);
    char base[32];
    snprintf(base, sizeof base, "levels/%03d", n);
    std::string dat, lmdFile, raw, err;
    Level lv; Lightmap lm;
    if (!readAny(std::string(base) + ".dat", dat) || !readAny(std::string(base) + ".lmd", lmdFile) || !Unpack(dat, raw, &lv, err) ||
        !ParseLightmap(lmdFile, lm, err)) { fprintf(stderr, "level %d unreadable\n", n); return 1; }
    std::vector<bk::Page> pages(lm.pages.size());
    for (size_t p = 0; p < lm.pages.size(); ++p) {
        std::string dds;
        if (!readAny("textures/" + lm.pages[p] + ".dds", dds) || !bk::DecodePage(dds, pages[p])) fprintf(stderr, "page %s missing\n", lm.pages[p].c_str());
    }
    std::vector<int> rot(lv.records.size());
    std::mt19937 mt(0xDEADBEAFu);
    for (size_t i = 0; i < lv.records.size(); ++i) {
        rot[i] = lv.records[i].rotation;
        if (lv.records[i].kind == 1 && kit.el.Get(lv.records[i].element).randomRotation) rot[i] = int(mt() & 3);
    }
    auto placement = [&](size_t i) {
        const Record& r = lv.records[i];
        bk::Placement p;
        p.turns = rot[i];
        p.scale = kit.el.Get(r.element).scaling;
        p.at = { r.a.x, r.a.y, r.a.z };
        auto f = kit.flags.find(r.element);
        if (f != kit.flags.end()) p.yOffset = f->second.yOffset;
        return p;
    };
    std::unordered_map<int32_t, std::vector<const LightEntry*>> byId;
    for (const LightEntry& e : lm.entries) byId[int32_t(e.record)].push_back(&e);
    // CAM="yaw pitch" (degrees): seen from there instead of from above, with the pieces tinted by what they are.
    float yaw = 0.f, pitch = 90.f;
    const char* camEnv = getenv("CAM");
    if (camEnv) sscanf(camEnv, "%f %f", &yaw, &pitch);
    const float cy = std::cos(yaw * 0.0174533f), sy_ = std::sin(yaw * 0.0174533f), cp = std::cos(pitch * 0.0174533f), sp = std::sin(pitch * 0.0174533f);
    const auto cam = [&](V3 v) {   // x to the right, z down the picture, y towards the eye
        if (!camEnv) return v;
        const float x = -(v.x * cy - v.z * sy_), z = v.x * sy_ + v.z * cy;   // +z is away from the eye at yaw 0
        return V3{ -x, v.y * sp - z * cp, z * sp + v.y * cp };   // (pictures are written bottom row first)
    };
    float tint[3] = { 1.f, 1.f, 1.f };
    // Extents.
    float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        if (r.kind != 1 || !kit.MeshOf(g, kit.el.Get(r.element).resource)) continue;
        if (camEnv && kit.el.Get(r.element).name.rfind("DECO_Fir", 0) == 0) continue;
        const V3 q = cam({ r.a.x, r.a.y, r.a.z });
        x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z);
    }
    x0 -= 10; x1 += 10; z0 -= 10; z1 += 10;
    if (crop) { x0 = crop[0] - crop[2]; x1 = crop[0] + crop[2]; z0 = crop[1] - crop[2]; z1 = crop[1] + crop[2]; }
    const int Wd = int((x1 - x0) * pxPerM), Ht = int((z1 - z0) * pxPerM);
    if (Wd <= 0 || Ht <= 0 || size_t(Wd) * Ht > 400000000u) { fprintf(stderr, "bad size\n"); return 1; }
    std::vector<float> depth(size_t(Wd) * Ht, -1e30f);
    std::vector<uint8_t> img(size_t(Wd) * Ht * 3, 0);
    for (size_t k = 0; k < img.size(); k += 3) { img[k] = 40; img[k + 1] = 24; img[k + 2] = 16; }   // BGR: dark blue
    auto drawTri = [&](const V3 world[3], const float lu[3], const float lv_[3], const bk::Page* pg, const LightEntry* le, int grey) {
        const V3 w[3] = { cam(world[0]), cam(world[1]), cam(world[2]) };
        float sx[3], sy[3];
        for (int k = 0; k < 3; ++k) { sx[k] = (w[k].x - x0) * pxPerM; sy[k] = (w[k].z - z0) * pxPerM; }
        const float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
        if (std::fabs(area) < 1e-6f) return;
        // Facing up only (top-down view); use the face normal's y.
        const V3 e1{ w[1].x - w[0].x, w[1].y - w[0].y, w[1].z - w[0].z }, e2{ w[2].x - w[0].x, w[2].y - w[0].y, w[2].z - w[0].z };
        const float ny = (e1.z * e2.x - e1.x * e2.z);
        if (ny <= 0.f) return;
        const float nl = std::sqrt((e1.y * e2.z - e1.z * e2.y) * (e1.y * e2.z - e1.z * e2.y) + ny * ny + (e1.x * e2.y - e1.y * e2.x) * (e1.x * e2.y - e1.y * e2.x));
        const float shade = 0.55f + 0.45f * ny / std::max(nl, 1e-9f);
        const int bx0 = std::max(0, int(std::floor(std::min({ sx[0], sx[1], sx[2] })))), bx1 = std::min(Wd - 1, int(std::ceil(std::max({ sx[0], sx[1], sx[2] }))));
        const int by0 = std::max(0, int(std::floor(std::min({ sy[0], sy[1], sy[2] })))), by1 = std::min(Ht - 1, int(std::ceil(std::max({ sy[0], sy[1], sy[2] }))));
        for (int y = by0; y <= by1; ++y)
            for (int x = bx0; x <= bx1; ++x) {
                const float px = float(x) + 0.5f, py = float(y) + 0.5f;
                const float b0 = ((sx[1] - px) * (sy[2] - py) - (sx[2] - px) * (sy[1] - py)) / area;
                const float b1 = ((sx[2] - px) * (sy[0] - py) - (sx[0] - px) * (sy[2] - py)) / area;
                const float b2 = 1.f - b0 - b1;
                if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                const float d = b0 * w[0].y + b1 * w[1].y + b2 * w[2].y;
                float& dz = depth[size_t(y) * Wd + x];
                if (d < dz) continue;
                dz = d;
                uint8_t* o = &img[(size_t(y) * Wd + x) * 3];
                if (pg && le && !pg->g.empty()) {
                    const float u = b0 * lu[0] + b1 * lu[1] + b2 * lu[2], v = b0 * lv_[0] + b1 * lv_[1] + b2 * lv_[2];
                    const int tx = int((le->x + u * le->w) * pg->w), ty = int((le->y + v * le->h) * pg->h);
                    const float gv = float(pg->At(tx, ty)) * shade;
                    // snow-white tint: B G R
                    o[0] = uint8_t(std::min(255.f, gv * 1.0f * tint[2])); o[1] = uint8_t(std::min(255.f, gv * 0.97f * tint[1])); o[2] = uint8_t(std::min(255.f, gv * 0.93f * tint[0]));
                } else {
                    if (camEnv) { o[0] = uint8_t(std::min(255.f, 230.f * tint[2] * shade)); o[1] = uint8_t(std::min(255.f, 230.f * tint[1] * shade)); o[2] = uint8_t(std::min(255.f, 230.f * tint[0] * shade)); }
                    else { o[0] = uint8_t(grey * shade); o[1] = uint8_t(grey * 0.8f * shade); o[2] = uint8_t(grey * 0.6f * shade); }
                }
            }
    };
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        if (r.kind != 1) continue;
        const auto& e = kit.el.Get(r.element);
        const Mesh* m = kit.MeshOf(g, e.resource);
        if (!m) continue;
        if (camEnv) {
            static const struct { const char* part; float r, g, b; } kTints[] = {
                { "Mushroom_Ice", 0.6f, 0.75f, 1.f }, { "Capsule_End", 0.9f, 0.97f, 1.f }, { "Capsule_Length", 0.9f, 0.97f, 1.f }, { "Capsule_", 1.f, 0.55f, 0.2f }, { "Hammer", 1.f, 0.3f, 0.6f },
                { "Buffer", 1.f, 0.3f, 0.6f }, { "Pusher", 1.f, 0.3f, 0.6f }, { "Cogwheel", 0.75f, 0.6f, 0.3f }, { "DeadTree", 0.45f, 0.34f, 0.26f }, { "Hill_Vulcan", 0.6f, 0.4f, 0.38f }, { "IronWay", 0.6f, 0.62f, 0.7f },
                { "Fir_Tree", 0.28f, 0.5f, 0.34f }, { "Grass_to_Snow", 0.8f, 0.95f, 0.72f }, { "Grass_", 0.5f, 0.8f, 0.35f }, { "Stump", 0.62f, 0.45f, 0.3f }, { "Tree_", 0.62f, 0.45f, 0.3f }, { "Mushroom", 0.95f, 0.35f, 0.3f }, { "Kamin", 0.72f, 0.42f, 0.36f },
                { "Ice", 0.55f, 0.85f, 1.f }, { "BuildWall", 0.72f, 0.42f, 0.36f }, { "House", 0.8f, 0.62f, 0.45f }, { "Mover", 0.95f, 0.65f, 0.25f },
                { "Jumper", 1.f, 0.9f, 0.2f }, { "Trap", 0.95f, 0.4f, 0.9f }, { "Present_A", 0.75f, 0.35f, 1.f }, { "Present_B", 1.f, 0.85f, 0.1f }, { "Present_C", 0.2f, 1.f, 0.3f }, { "Exit", 0.2f, 1.f, 0.4f },
                { "Waypoint", 0.3f, 1.f, 1.f }, { "Extralife", 1.f, 0.4f, 0.7f }, { "Fence", 0.6f, 0.4f, 0.25f }, { "Sign", 1.f, 0.7f, 0.4f }, { "Wintertroll", 1.f, 0.15f, 0.1f }, { "Yeti", 1.f, 0.15f, 0.1f },
                { "Snowman", 1.f, 0.15f, 0.1f }, { "Raven", 1.f, 0.15f, 0.1f }, { "Fire", 1.f, 0.45f, 0.1f }, { "Ice_Prick", 0.4f, 0.6f, 1.f }, { "Lantern", 1.f, 0.9f, 0.5f } };
            tint[0] = tint[1] = tint[2] = 1.f;
            for (const auto& t : kTints) if (e.name.find(t.part) != std::string::npos) { tint[0] = t.r; tint[1] = t.g; tint[2] = t.b; break; }
        }
        const bk::Placement pl = placement(i);
        std::vector<const LightEntry*> forPart(m->parts.size(), nullptr);
        auto it = byId.find(r.index);
        if (r.index >= 0 && it != byId.end())
            for (const LightEntry* le : it->second) {
                const int mp = scit::random::MeshPartForLightmapPart(Lower(e.resource), int(le->part));
                if (mp >= 0 && mp < int(m->parts.size())) forPart[size_t(mp)] = le;
            }
        for (size_t p = 0; p < m->parts.size(); ++p) {
            const auto& part = m->parts[p];
            const LightEntry* le = forPart[p];
            const bk::Page* pg = le && le->page < pages.size() ? &pages[le->page] : nullptr;
            const bool lit = le && !part.lu.empty();
            for (size_t t = 0; t + 2 < part.index.size(); t += 3) {
                V3 w[3];
                float lu[3] = {}, lvv[3] = {};
                for (int k = 0; k < 3; ++k) {
                    const uint16_t vi = part.index[t + size_t(k)];
                    w[k] = bk::Place(pl, part.pos[vi]);
                    if (lit) { lu[k] = part.lu[vi]; lvv[k] = part.lv[vi]; }
                }
                drawTri(w, lu, lvv, lit ? pg : nullptr, lit ? le : nullptr, 150);
            }
        }
    }
    Img im;
    im.w = Wd; im.h = Ht; im.x0 = x0; im.z0 = z0; im.px = pxPerM; im.rgb.swap(img);
    if (result) { *result = std::move(im); return 0; }
    WriteBmp(out, im);
    printf("%dx%d px, x %.0f..%.0f z %.0f..%.0f\n", Wd, Ht, x0, x1, z0, z1);
    return 0;
}

// Old (copied pages) against relit: the windows where the two pictures differ most, each written as
// old | relit | difference (grey = same, darker = relit darker, brighter = relit brighter).
// Every .lmd entry's rectangle measured on its page: mean and darkest green, by element. Entries whose
// rectangle is mostly black (mean < 40 of 255) are listed one by one.
int LmAudit(const std::wstring& dir, const std::wstring& levelsDir, int n) {
    GameData g;
    if (!OpenGame(dir, g)) return 1;
    auto readAny = [&](const std::string& path, std::string& data) {
        if (!levelsDir.empty()) {
            std::wstring f = levelsDir + L"\\" + W(path.c_str());
            std::replace(f.begin(), f.end(), L'/', L'\\');
            std::ifstream in(f, std::ios::binary);
            if (in) { data.assign(std::istreambuf_iterator<char>(in), {}); return true; }
        }
        return g.Read(path, data);
    };
    std::string et, pt;
    g.Read("settings/elements.txt", et);
    g.Read("settings/physics.txt", pt);
    const auto el = LoadPieces(et, pt);
    char base[32];
    snprintf(base, sizeof base, "levels/%03d", n);
    std::string dat, lmdFile, raw, err;
    Level lv; Lightmap lm;
    if (!readAny(std::string(base) + ".dat", dat) || !readAny(std::string(base) + ".lmd", lmdFile) || !Unpack(dat, raw, &lv, err) ||
        !ParseLightmap(lmdFile, lm, err)) { fprintf(stderr, "level %d unreadable\n", n); return 1; }
    std::vector<bk::Page> pages(lm.pages.size());
    for (size_t p = 0; p < lm.pages.size(); ++p) {
        std::string dds;
        if (!readAny("textures/" + lm.pages[p] + ".dds", dds) || !bk::DecodePage(dds, pages[p])) fprintf(stderr, "page %s missing\n", lm.pages[p].c_str());
    }
    std::unordered_map<int32_t, size_t> recOf;
    for (size_t i = 0; i < lv.records.size(); ++i) if (lv.records[i].kind == 1 && lv.records[i].index >= 0) recOf[lv.records[i].index] = i;
    struct Agg { int entries = 0, dark = 0; double mean = 0; };
    std::map<std::string, Agg> by;
    int dark = 0, unknown = 0;
    for (const LightEntry& e : lm.entries) {
        auto it = recOf.find(int32_t(e.record));
        std::string name = "?";
        if (it == recOf.end()) ++unknown;
        else name = el.Get(lv.records[it->second].element).name;
        double sum = 0; int cnt = 0, lo = 255;
        if (e.page < pages.size() && pages[e.page].w) {
            const bk::Page& pg = pages[e.page];
            const int x0 = int(e.x * pg.w), y0 = int(e.y * pg.h), x1 = int((e.x + e.w) * pg.w), y1 = int((e.y + e.h) * pg.h);
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x) { const int v = pg.At(x, y); sum += v; ++cnt; lo = std::min(lo, v); }
        }
        const double mean = cnt ? sum / cnt : -1;
        Agg& a = by[name];
        ++a.entries; a.mean += mean;
        if (mean < 40) {
            ++a.dark; ++dark;
            printf("dark  rec %6u part %u page %u rect %.4f %.4f %.4f %.4f  mean %.0f min %d  %s\n", e.record, e.part, e.page, e.x, e.y, e.w, e.h,
                   mean, lo, name.c_str());
        }
    }
    // Pieces whose entries don't cover every part of their mesh (the game draws those parts black?).
    {
        Kit kit;
        kit.el = el;
        std::map<std::string, std::pair<int, int>> missing;   // element -> (pieces short, pieces with entries)
        std::unordered_map<int32_t, std::set<uint32_t>> parts;
        for (const LightEntry& e : lm.entries) parts[int32_t(e.record)].insert(e.part);
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const Record& r = lv.records[i];
            if (r.kind != 1) continue;
            const auto& info = el.Get(r.element);
            const Mesh* m = kit.MeshOf(g, info.resource);
            if (!m || m->skinned) continue;
            auto it = parts.find(r.index);
            const int have = it == parts.end() ? 0 : int(it->second.size());
            auto& mc = missing[info.name];
            if (have) ++mc.second;
            if (have != int(m->parts.size())) {
                ++mc.first;
                if (getenv("SCIT_AUDIT_ALL")) printf("parts rec %6d %-32s has %d of %zu\n", r.index, info.name.c_str(), have, m->parts.size());
            }
        }
        printf("\n%-40s %10s %10s\n", "element (parts not all lit)", "short", "with lmd");
        for (auto& [k, v] : missing) if (v.first) printf("%-40s %10d %10d\n", k.c_str(), v.first, v.second);
    }
    printf("\n%-40s %8s %6s %6s\n", "element", "entries", "dark", "mean");
    for (auto& [k, a] : by) printf("%-40s %8d %6d %6.0f\n", k.c_str(), a.entries, a.dark, a.mean / a.entries);
    printf("%d entries, %d dark, %d without a record\n", int(lm.entries.size()), dark, unknown);
    return 0;
}

int ViewPair(const std::wstring& dir, const std::wstring& a, const std::wstring& b, int n, const std::wstring& out, float px, int count) {
    Img A, B;
    if (View(dir, a, n, L"", px, &A) || View(dir, b, n, L"", px, &B) || A.w != B.w || A.h != B.h) { fprintf(stderr, "render failed\n"); return 1; }
    const int win = int(24 * px), hw = win / 2;   // 24 m windows
    const int cw = (A.w + hw - 1) / hw, chh = (A.h + hw - 1) / hw;
    std::vector<double> cell(size_t(cw) * chh, 0);
    for (int y = 0; y < A.h; ++y)
        for (int x = 0; x < A.w; ++x) {
            const size_t k = (size_t(y) * A.w + x) * 3 + 1;
            cell[size_t(y / hw) * cw + x / hw] += std::abs(int(A.rgb[k]) - int(B.rgb[k]));
        }
    std::vector<std::pair<double, int>> order;
    for (int cy = 0; cy + 1 < chh; ++cy)
        for (int cx = 0; cx + 1 < cw; ++cx) {
            const double v = cell[size_t(cy) * cw + cx] + cell[size_t(cy) * cw + cx + 1] + cell[size_t(cy + 1) * cw + cx] + cell[size_t(cy + 1) * cw + cx + 1];
            order.push_back({ v, cy * cw + cx });
        }
    std::sort(order.rbegin(), order.rend());
    std::vector<std::pair<int, int>> taken;
    int written = 0;
    for (auto& [v, id] : order) {
        if (written >= count || v <= 0) break;
        const int cx = id % cw, cy = id / cw;
        bool closeBy = false;
        for (auto& t : taken) closeBy |= std::abs(t.first - cx) < 2 && std::abs(t.second - cy) < 2;
        if (closeBy) continue;
        taken.push_back({ cx, cy });
        Img o;
        o.w = win * 3 + 8; o.h = win;
        o.rgb.assign(size_t(o.w) * o.h * 3, 255);
        for (int y = 0; y < win; ++y)
            for (int x = 0; x < win; ++x) {
                const int sx = cx * hw + x, sy = cy * hw + y;
                if (sx >= A.w || sy >= A.h) continue;
                const size_t k = (size_t(sy) * A.w + sx) * 3;
                uint8_t* p0 = &o.rgb[(size_t(y) * o.w + x) * 3];
                uint8_t* p1 = &o.rgb[(size_t(y) * o.w + x + win + 4) * 3];
                uint8_t* p2 = &o.rgb[(size_t(y) * o.w + x + 2 * win + 8) * 3];
                for (int c = 0; c < 3; ++c) { p0[c] = A.rgb[k + size_t(c)]; p1[c] = B.rgb[k + size_t(c)]; }
                const int d = std::clamp(128 + 2 * (int(B.rgb[k + 1]) - int(A.rgb[k + 1])), 0, 255);
                p2[0] = p2[1] = p2[2] = uint8_t(d);
            }
        const float wx = A.x0 + float(cx * hw) / px, wz = A.z0 + float(cy * hw) / px;
        WriteBmp(out + L"_" + std::to_wstring(written) + L".bmp", o);
        printf("window %d: x %.0f..%.0f z %.0f..%.0f, difference %.0f\n", written, wx, wx + 24, wz, wz + 24, v / (win * win));
        ++written;
    }
    return 0;
}
// v89: the scenery's view of a level: the route's heights, the props it calls floating and what the valley and the
// bases would be under the soft mist (as rendering/backdrop.cpp makes them). `all`: a line for every floating prop.
int BackdropReport(const Level& lv, const levelwalk::Elements& el, bool all) {
    namespace bp = scit::rendering::backdrop::plan;
    const bp::Plan p = bp::Make(lv, el);
    int pieces = 0, high = 0;
    for (const bp::Prop& pr : p.props) { pieces += pr.floating && pr.piece ? 1 : 0; high += pr.floating && pr.box.y0 >= p.routeLow + bp::kIsland ? 1 : 0; }
    printf("route: floors %.1f .. %.1f m (%zu places); %zu props, %d floating (%d of them the level's own pieces, %d far, %d 12 m or more up); tall: %s\n",
           double(p.routeLow), double(p.routeHigh), p.points.size(), p.props.size(), p.floating, pieces, p.strays, high, p.tall ? "yes" : "no");
    const float mistBottom = std::round((p.routeLow - 1.5f - 18.f) * 10.f) / 10.f;   // Soft (mist::Make with a route)
    const bp::Field f = bp::MakeField(p);
    const bp::Valley v = bp::MakeValley(f, p.routeLow, mistBottom, false);
    std::vector<bp::Corner> out;
    std::vector<bp::Range> ranges;
    std::vector<bp::Base> kinds;
    bp::Bases(p, mistBottom, false, out, v.Valid() ? &v : nullptr, &ranges, &kinds);
    static const char* const kBase[] = { "none", "foundation", "pillar", "stem", "island", "trunk", "column" };
    int count[7]{};
    float longest = 0.f;
    std::map<std::string, int> names;
    for (size_t i = 0; i < p.props.size(); ++i) {
        const bp::Prop& pr = p.props[i];
        if (!pr.floating) continue;
        ++count[int(kinds[i])];
        ++names[el.Get(pr.element).name + (pr.piece ? " (piece)" : "")];
        float lowest = pr.box.y0;
        for (const bp::Range& r : ranges) if (r.prop == i) for (uint32_t c = r.first; c < r.first + r.count; ++c) lowest = std::min(lowest, out[c].y);
        if (kinds[i] != bp::Base::Island && kinds[i] != bp::Base::None) longest = std::max(longest, pr.box.y0 - lowest);
        if (all)
            printf("  %-22s at %7.1f %6.1f %7.1f  box y %6.1f..%6.1f  %+5.1f over the lowest floor  %-10s down to %6.1f%s%s\n", el.Get(pr.element).name.c_str(),
                   double(pr.pos.x), double(pr.pos.y), double(pr.pos.z), double(pr.box.y0), double(pr.box.y1), double(pr.box.y0 - p.routeLow),
                   kBase[int(kinds[i])], double(lowest), pr.piece ? ", piece" : "", pr.stray ? ", far" : "");
    }
    printf("bases: %zu triangles; none %d, foundations %d, pillars %d, stems %d, islands %d, trunks %d, walls %d; the longest column %.1f m\n", out.size() / 3,
           count[0], count[1], count[2], count[3], count[4], count[5], count[6], double(longest));
    if (getenv("HANG")) {   // every piece that ends in the air and got no base: nothing at its feet, and the ground more than 1 m down
        std::set<std::tuple<int, int, int>> based;
        const auto key = [](const bp::V3& q) { return std::tuple<int, int, int>(int(std::lround(q.x * 20)), int(std::lround(q.y * 20)), int(std::lround(q.z * 20))); };
        for (size_t i = 0; i < p.props.size(); ++i) if (kinds[i] != bp::Base::None) { based.insert(key(p.props[i].pos)); for (const auto& q : p.props[i].stack) based.insert(key(q)); }
        std::vector<levelwalk::Rect> all2;
        std::vector<size_t> who;
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const auto& r = lv.records[i];
            if (r.kind != 1) continue;
            const auto& e = el.Get(r.element);
            if (e.hasVisual && !bp::Pickup(e.kind)) { all2.push_back(bp::VisualAt(e, r)); who.push_back(i); }
        }
        struct Sum { int n = 0; float gap = 0, most = 0; bp::Rect b{}; bp::V3 at{}; };
        std::map<std::string, Sum> sums;
        for (size_t i = 0; i < all2.size(); ++i) {
            const auto& r = lv.records[who[i]];
            const auto& e = el.Get(r.element);
            const levelwalk::Rect& b = all2[i];
            if (e.Moves() || based.count(key(r.a)) || e.kind == levelwalk::kExit) continue;
            if (e.kind == levelwalk::kFloor && b.y1 - b.y0 < 3.f) continue;   // a floor
            const float x = 0.5f * (b.x0 + b.x1), z = 0.5f * (b.z0 + b.z1), h = b.y1 - b.y0, ground = std::max(mistBottom, bp::GroundAt(v, x, z));
            if (b.y0 - ground < 1.f || h < 0.4f) continue;
            const float ix = 0.35f * (b.x1 - b.x0) + 0.1f, iz = 0.35f * (b.z1 - b.z0) + 0.1f;
            bool held = false;
            for (size_t k = 0; k < all2.size() && !held; ++k) {
                const auto& o = all2[k];
                held = k != i && o.x0 < x + ix && o.x1 > x - ix && o.z0 < z + iz && o.z1 > z - iz && o.y1 >= b.y0 - 1.2f && o.y1 <= b.y0 + 0.6f * h + 0.2f && o.y0 < b.y1 && !(el.Get(lv.records[who[k]].element).name == e.name && o.y0 >= b.y0 - 0.05f);
            }
            if (held) continue;
            Sum& q = sums[e.name];
            ++q.n; q.gap += b.y0 - ground;
            if (b.y0 - ground > q.most) { q.most = b.y0 - ground; q.b = b; q.at = r.a; }
        }
        for (const auto& [n, q] : sums) printf("HANG %-24s %4d  gap %5.1f most %5.1f  %4.1f x %4.1f x %4.1f at %.0f,%.0f,%.0f\n", n.c_str(), q.n, double(q.gap / float(q.n)), double(q.most), double(q.b.x1 - q.b.x0), double(q.b.z1 - q.b.z0), double(q.b.y1 - q.b.y0), double(q.at.x), double(q.at.y), double(q.at.z));
    }
    // v94: the game's own trunk copied on down, and its fir on the tops the route never reaches.
    std::vector<bp::Echo> echoes;
    bp::Echoes(p, mistBottom, v.Valid() ? &v : nullptr, true, echoes);
    int crowns = 0, open = 0, stacks = 0;
    for (const bp::Echo& e : echoes) crowns += e.mesh;
    for (const bp::Prop& pr : p.props) if (pr.kind == bp::Kind::Trunk) { ++stacks; open += pr.capped ? 0 : 1; }
    printf("trunks: %d stacks (%d open at the top); the game's trunk drawn %d more times under them, its fir on %d tops\n", stacks, open,
           int(echoes.size()) - crowns, crowns);
    if (all)
        for (const bp::Prop& pr : p.props)
            if (pr.kind == bp::Kind::Trunk)
                printf("  trunk at %7.1f %7.1f: %.1f .. %.1f m, scale %.1f%s%s%s\n", double(pr.pos.x), double(pr.pos.z), double(pr.box.y0), double(pr.box.y1),
                       double(pr.scale), pr.capped ? ", capped" : "", pr.lowEnd ? ", end piece at the bottom" : "", pr.crown ? ", a fir on top" : "");
    printf("floating:");
    for (const auto& n : names) printf(" %s x%d,", n.first.c_str(), n.second);
    printf("\n");
    int cells = 0, deep = 0;
    if (v.Valid())
        for (size_t at = 0; at < v.h.size(); ++at) {
            if (f.nearAll[at] > 32.f) continue;
            ++cells;
            deep += v.h[at] <= v.deep + 0.01f ? 1 : 0;
        }
    const bp::Field old = bp::MakeField(p, 4.f, true);
    const bp::Valley ov = bp::MakeValley(old, p.routeLow, mistBottom, false);
    int oldDeep = 0;
    if (ov.Valid()) for (size_t at = 0; at < ov.h.size(); ++at) oldDeep += old.nearAll[at] <= 32.f && ov.h[at] <= ov.deep + 0.01f ? 1 : 0;
    printf("valley: %d x %d corners, %d among props, %d of those down in the mist by the level's pieces (%d when every piece dug, before v89)\n", v.nx, v.nz, cells, deep, oldDeep);
    return 0;
}

// v97: an audit of finished level files, apart from the checks a plan is built with: can every present, life, checkpoint and
// the exit be reached with the jumps the original levels ask for, does every place he can get to lead on to the exit, is any
// present inside a wall, and how is the level filled (creatures, machines, jumps, the longest stretch without any of them).
#include "level_survey.inc"
int Audit(const Level& lv, const levelwalk::Elements& el, bool plan, const char* name, bool all) {
    using namespace levelwalk;
    Graph g, easy;
    Limits lim = DefaultLimits(), soft = lim;
    if (plan) { lim.jumperUp = 6.5f; lim.jumperGap = 8.f; }   // as the plans are checked
    soft = lim;
    soft.up = 3.f; soft.gap = 5.8f;
    // A block with another one on it is no place to stand (walls are stacks of blocks): only the top ones count.
    std::vector<char> covered(lv.records.size());
    if (plan) {
        std::vector<std::vector<Rect>> boxes(lv.records.size());
        for (size_t i = 0; i < boxes.size(); ++i)
            if (const auto& e = el.Get(lv.records[i].element); lv.records[i].kind == 1 && e.name.find("Wall") != std::string::npos && e.Phys() && !e.Moves() && e.cls != "SelfRotating" && e.cls != "Dynamic" && e.kind != kEnemy) BoxesAt(e, lv.records[i], lv.records[i].a, false, boxes[i]);
        for (size_t i = 0; i < boxes.size(); ++i) {
            if (const std::string& n = el.Get(lv.records[i].element).name; n == "DECO_Lantern" || n == "DECO_Fence" || n == "Sign") covered[i] = 1;   // too thin to use as a step
            if (boxes[i].empty()) continue;
            int under = 0;
            for (const Rect& a : boxes[i])
                for (int k = 0; k < 9; ++k) {
                    const float x = a.x0 + (a.x1 - a.x0) * (0.15f + 0.35f * float(k % 3)), z = a.z0 + (a.z1 - a.z0) * (0.15f + 0.35f * float(k / 3));
                    bool on = false;
                    for (size_t j = 0; j < boxes.size() && !on; ++j)
                        if (j != i) for (const Rect& b : boxes[j]) on = on || (x > b.x0 && x < b.x1 && z > b.z0 && z < b.z1 && b.y0 < a.y1 + 1.f && b.y1 > a.y1 + 0.5f);
                    under += on;
                }
            covered[i] = under == 9 * int(boxes[i].size());
        }
    }
    g.Build(lv.records, el, lim, &covered);
    easy.Build(lv.records, el, soft, &covered);
    int unresolved = 0;
    const auto links = plan ? std::vector<std::pair<int, int>>{} : LearnLinks(lv, el, lim, unresolved);   // a plan has to do without
    for (const auto& [a, b] : links) { g.AddLink(a, b); easy.AddLink(a, b); }
    const int start = StartNode(g, lv);
    if (start < 0) { printf("%s: no floor under the start\n", name); return 1; }
    const auto dist = g.Distances(start), distE = easy.Distances(start);
    const auto& nodes = g.Nodes();
    int exitNode = -1, saves = 0, badSaves = 0, enemies = 0, hazards = 0, movers = 0, presents = 0;
    std::vector<std::string> bad;
    const auto where = [](Vec3 p) { char b[64]; snprintf(b, sizeof b, "%.1f %.1f %.1f (tile %.1f %.1f)", double(p.x), double(p.y), double(p.z), double(p.x / 3), double(p.z / 3)); return std::string(b); };
    struct Event { Vec3 a, b; float reach; };
    std::vector<Event> events;
    std::vector<std::pair<Rect, int>> solid;
    std::vector<Rect> tmp;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Record& r = lv.records[i];
        const auto& e = el.Get(r.element);
        const std::string& n = e.name;
        const bool prick = n.find("Prick") != std::string::npos, fire = n.find("Fire") != std::string::npos;
        if (e.kind == kEnemy && !prick && !fire) { ++enemies; events.push_back({ r.a, r.path >= 0 ? r.a : r.b, 9.f }); }
        else if (e.kind == kEnemy || n.rfind("Hammer", 0) == 0 || n.rfind("Pusher", 0) == 0 || n == "Buffer" || n.rfind("Trap_", 0) == 0 || n.rfind("Propeller", 0) == 0) { ++hazards; events.push_back({ r.a, r.a, 6.f }); }
        else if (e.Moves() || e.cls == "Jumper" || (e.cls == "SelfRotating" && e.Phys())) { ++movers; events.push_back({ r.a, r.a, 7.f }); }
        if (e.kind == kExit) exitNode = TargetNode(g, lv, el, int(i));
        if (e.kind == kSave) { ++saves; const int q = TargetNode(g, lv, el, int(i)); if (q < 0 || dist[size_t(q)] < 0) { ++badSaves; bad.push_back("checkpoint out of reach at " + where(r.a)); } }
        if (r.kind == 1 && e.Phys() && !e.Moves() && e.cls != "SelfRotating" && e.cls != "Dynamic" && e.kind != kEnemy && !e.meshCollision && e.name.rfind("Capsule_", 0) != 0) {
            tmp.clear();
            BoxesAt(e, r, r.a, false, tmp);
            for (const Rect& b : tmp) solid.push_back({ b, int(i) });
        }
    }
    if (exitNode < 0 || dist[size_t(exitNode)] < 0) bad.push_back("the exit is out of reach");
    // Every place that leads on to the exit (the graph backwards, by growing the set until nothing joins).
    std::vector<char> leads(nodes.size());
    if (exitNode >= 0) {
        std::vector<std::vector<int>> back(nodes.size());
        for (size_t i = 0; i < nodes.size(); ++i) {
            if (dist[i] < 0) continue;
            g.EachNext(int(i), [&](int to) { back[size_t(to)].push_back(int(i)); });
        }
        std::vector<int> todo{ exitNode };
        leads[size_t(exitNode)] = 1;
        while (!todo.empty()) { const int q = todo.back(); todo.pop_back(); for (int b : back[size_t(q)]) if (!leads[size_t(b)]) { leads[size_t(b)] = 1; todo.push_back(b); } }
    }
    const auto taken = [&](const Graph& gr, const std::vector<float>& d, Vec3 p, bool on) {
        for (size_t n = 0; n < gr.Nodes().size(); ++n) {
            if (d[n] < 0 || (on && !leads[n])) continue;
            const Rect& b = gr.Nodes()[n].r;
            const float away = GapXZ(b, Rect{ p.x, p.x, p.z, p.z, 0, 0 }), up = p.y - b.y1;
            if ((gr.Nodes()[n].jumper && away < 4.f && up > 0.f && up < 10.f) || (away < 1.f && up > -0.5f && up < 3.8f) || (away < 2.6f && up > -2.f && up < 3.f)) return true;
        }
        return false;
    };
    int hard = 0;
    for (const Record& r : lv.records) {
        const auto& e = el.Get(r.element);
        const bool present = e.kind >= kPresentA && e.kind <= kPresentC;
        if (!present && e.kind != kLife) continue;
        presents += present;
        const char* what = e.kind == kLife ? "life" : e.kind == kPresentA ? "present a" : e.kind == kPresentB ? "present b" : "present c";
        if (!taken(g, dist, r.a, false)) { bad.push_back(std::string(what) + " out of reach at " + where(r.a)); continue; }
        if (!taken(g, dist, r.a, true)) bad.push_back(std::string(what) + " with no way on from it at " + where(r.a));
        if (!taken(easy, distE, r.a, false)) { ++hard; if (all) printf("   long jump for %s at %s\n", what, where(r.a).c_str()); }
        for (const auto& [b, i] : solid)
            if (r.a.x > b.x0 + 0.25f && r.a.x < b.x1 - 0.25f && r.a.z > b.z0 + 0.25f && r.a.z < b.z1 - 0.25f && r.a.y > b.y0 + 0.2f && r.a.y < b.y1 - 0.25f) {
                bad.push_back(std::string(what) + " inside " + el.Get(lv.records[size_t(i)].element).name + " at " + where(r.a));
                break;
            }
    }
    // Along the way: jumps, and the longest stretch with no jump, creature or machine.
    int jumps = 0;
    float quiet = 0, longest = 0, length = 0, high = 0, low = 0;
    Vec3 quietAt{};
    if (exitNode >= 0 && dist[size_t(exitNode)] >= 0) {
        const auto way = g.Route(start, exitNode);
        length = dist[size_t(exitNode)];
        for (size_t i = 0; i < way.size(); ++i) {
            const Rect& b = nodes[size_t(way[i])].r;
            const Vec3 c{ (b.x0 + b.x1) / 2, b.y1, (b.z0 + b.z1) / 2 };
            high = std::max(high, b.y1); low = std::min(low, b.y1);
            bool busy = false;
            if (i) {
                const Rect& a = nodes[size_t(way[i - 1])].r;
                if (GapXZ(a, b) > 1.2f || b.y1 - a.y1 > 1.5f) { ++jumps; busy = true; }
                quiet += std::hypot((a.x0 + a.x1) / 2 - c.x, (a.z0 + a.z1) / 2 - c.z);
            }
            for (const Event& e : events) {
                const float dx = e.b.x - e.a.x, dz = e.b.z - e.a.z, t = std::clamp(((c.x - e.a.x) * dx + (c.z - e.a.z) * dz) / std::max(0.01f, dx * dx + dz * dz), 0.f, 1.f);
                busy = busy || (std::hypot(e.a.x + dx * t - c.x, e.a.z + dz * t - c.z) < e.reach && std::fabs(e.a.y - c.y) < 9.f);
            }
            if (all) printf("   way %s %s\n", el.Get(lv.records[size_t(nodes[size_t(way[i])].record)].element).name.c_str(), where(c).c_str());
            if (busy) quiet = 0;
            else if (quiet > longest) { longest = quiet; quietAt = c; }
        }
    }
    int stuck = 0;
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (dist[i] < 0 || leads[i]) continue;
        const Rect& b = nodes[i].r;
        const auto& e = el.Get(lv.records[size_t(nodes[i].record)].element);
        if (e.kind != kFloor || b.x1 - b.x0 < 1.5f || b.z1 - b.z0 < 1.5f) continue;
        ++stuck;
        if (all && stuck <= 6) printf("   no way on from %s at %s\n", e.name.c_str(), where({ (b.x0 + b.x1) / 2, b.y1, (b.z0 + b.z1) / 2 }).c_str());
    }
    printf("%-14s %3d presents, %2d saves, %4.0f m, %+3.0f..%+3.0f m, creatures %2d (%4.1f/100 m), hazards %2d, movers %2d, jumps %2d, quiet %3.0f m at %s, long jumps %d, floor without a way on %d, links %zu, PROBLEMS %zu\n",
           name, presents, saves, double(length), double(low), double(high), enemies, double(length > 0 ? 100.f * float(enemies) / length : 0.f), hazards, movers, jumps, double(longest),
           where(quietAt).c_str(), hard, stuck, links.size(), bad.size());
    for (const auto& b : bad) printf("   ! %s\n", b.c_str());
    return bad.empty() ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: see the top of tools/level_tool.cpp\n"); return 2; }
    const std::string cmd = argv[1];
    const std::wstring dir = W(argv[2]);
    if (cmd == "roundtrip") return RoundTrip(dir);
    if (cmd == "sections") return Sections(dir);
    if (cmd == "genmany" && argc > 3) return GenerateMany(dir, atoi(argv[3]));
    if (cmd == "bakegate" && argc > 3)
        return BakeGate(dir, argv[3], argc > 4 ? float(atof(argv[4])) : 4.f, argc > 5 ? atoi(argv[5]) : 16, argc > 6 ? atoi(argv[6]) : 4,
                        argc > 7 && atoi(argv[7]) != 0, argc > 8 ? atoi(argv[8]) : 0);
    if (cmd == "bakepiece" && argc > 9)   // <NNN> <record> <dist> <rays> <a> <b> <out prefix>
        return BakePiece(dir, atoi(argv[3]), atoi(argv[4]), float(atof(argv[5])), atoi(argv[6]), float(atof(argv[7])),
                         float(atof(argv[8])), W(argv[9]));
    if (cmd == "partmap") return PartMap(dir);
    if (cmd == "hazards") {   // v12: how the originals place hazards and moving pieces
        GameData g;
        if (!OpenGame(dir, g)) return 1;
        levelgen::Library lib;
        std::string err;
        if (!lib.Load(Reader(g), err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
        fputs(levelgen::HazardSurvey(lib).c_str(), stdout);
        return 0;
    }
    if (cmd == "lmaudit" && argc > 4) return LmAudit(dir, W(argv[3]), atoi(argv[4]));   // <bin_win32 or -> <NNN>
    if (cmd == "viewpair" && argc > 6)   // <old dir> <relit dir> <NNN> <out prefix> [px per m] [windows]
        return ViewPair(dir, W(argv[3]), W(argv[4]), atoi(argv[5]), W(argv[6]), argc > 7 ? float(atof(argv[7])) : 10.f, argc > 8 ? atoi(argv[8]) : 6);
    if (cmd == "view" && argc > 5)   // <levelsDir or -> <NNN> <out.bmp> [px per m]
    {
        float crop[3] = { argc > 9 ? float(atof(argv[7])) : 0.f, argc > 9 ? float(atof(argv[8])) : 0.f, argc > 9 ? float(atof(argv[9])) : 0.f };
        return View(dir, strcmp(argv[3], "-") ? W(argv[3]) : std::wstring(), atoi(argv[4]), W(argv[5]), argc > 6 ? float(atof(argv[6])) : 4.f,
                    nullptr, argc > 9 ? crop : nullptr);   // [px per m] [centre x z, half size m]
    }
    if (cmd == "backdrop" && argc > 3) {   // v89: <NNN> or a .dat file [-v]: what the scenery (rendering/backdrop_plan.hpp) makes of it
        GameData g;
        std::string file, raw, err, et, pt;
        if (!OpenGame(dir, g)) return 1;
        // The files beside the paks first, as the game reads them (Rosso's pieces are only there).
        const auto read = [&](const std::string& n, std::string& out) {
            std::ifstream f(std::filesystem::path(dir) / "bin_win32" / n, std::ios::binary);
            if (!f) return g.Read(n, out);
            out.assign(std::istreambuf_iterator<char>(f), {});
            return true;
        };
        read("settings/elements.txt", et);
        read("settings/physics.txt", pt);
        const auto el = LoadPieces(et, pt, read);
        if (argc > 4 && !strcmp(argv[4], "-hang")) {   // every fixed piece with nothing within 1.2 m under it, by name
            std::map<std::string, std::pair<int, float>> hang;
            for (int i = 5; i <= argc; ++i) {
                std::ifstream f(argv[i == 5 ? 3 : i - 1], std::ios::binary);
                file.assign(std::istreambuf_iterator<char>(f), {});
                Level lv;
                if (!Unpack(file, raw, &lv, err)) continue;
                namespace bp = scit::rendering::backdrop::plan;
                std::vector<bp::Rect> all(lv.records.size());
                for (size_t k = 0; k < lv.records.size(); ++k) all[k] = bp::VisualAt(el.Get(lv.records[k].element), lv.records[k]);
                for (size_t k = 0; k < lv.records.size(); ++k) {
                    const auto& e = el.Get(lv.records[k].element);
                    if (lv.records[k].kind != 1 || !e.hasVisual || e.Moves() || bp::Pickup(e.kind)) continue;
                    const auto& b = all[k];
                    const float cx = .5f * (b.x0 + b.x1), cz = .5f * (b.z0 + b.z1);
                    bool held = false;
                    for (size_t j = 0; j < all.size() && !held; ++j)
                        held = j != k && lv.records[j].kind == 1 && el.Get(lv.records[j].element).hasVisual && cx > all[j].x0 && cx < all[j].x1 && cz > all[j].z0 && cz < all[j].z1 && all[j].y0 < b.y0 - .05f && all[j].y1 > b.y0 - 1.2f;
                    if (held) continue;
                    auto& h = hang[e.name + (e.kind == levelwalk::kDeco ? " (deco)" : "")];
                    ++h.first;
                    h.second += b.y1 - b.y0;
                }
            }
            for (const auto& [n, h] : hang) printf("%5d  %5.1f m tall  %s\n", h.first, double(h.second / float(h.first)), n.c_str());
            return 0;
        }
        if (strchr(argv[3], '.')) { std::ifstream f(argv[3], std::ios::binary); file.assign(std::istreambuf_iterator<char>(f), {}); }
        else g.Read(std::string("levels/") + argv[3] + ".dat", file);
        Level lv;
        if (!Unpack(file, raw, &lv, err)) { fprintf(stderr, "unreadable: %s\n", err.c_str()); return 1; }
        return BackdropReport(lv, el, argc > 4 && !strcmp(argv[4], "-v"));
    }
    if (cmd == "survey" && argc > 3) {   // <NNN> or .dat files ... [-v]: numbers to hold levels against each other
        GameData g;
        std::string et, pt;
        if (!OpenGame(dir, g)) return 1;
        const auto read = [&](const std::string& n, std::string& out) {   // the files beside the paks first (Rosso's pieces)
            std::ifstream f(std::filesystem::path(dir) / "bin_win32" / n, std::ios::binary);
            if (!f) return g.Read(n, out);
            out.assign(std::istreambuf_iterator<char>(f), {});
            return true;
        };
        read("settings/elements.txt", et);
        read("settings/physics.txt", pt);
        const auto plain = LoadPieces(et, pt, read);
        auto plans = plain;
        levelwalk::PlanShapes(plans);
        const bool list = !strcmp(argv[argc - 1], "-v");
        printf("level,way,climb,height90,height,sizeX,sizeZ,straight,floor,stacked%%,roomy%%,pieces,creatures,creatureKinds,hazards,hazardKinds,moving,movingKinds,sceneryKinds,scenery,sceneryNear,walls,saves,presents\n");
        for (int i = 3; i < argc - (list ? 1 : 0); ++i) {
            std::string file, raw, err;
            if (strchr(argv[i], '.')) { std::ifstream f(argv[i], std::ios::binary); file.assign(std::istreambuf_iterator<char>(f), {}); }
            else g.Read(std::string("levels/") + argv[i] + ".dat", file);
            Level lv;
            if (!Unpack(file, raw, &lv, err)) { fprintf(stderr, "%s unreadable: %s\n", argv[i], err.c_str()); continue; }
            const std::string full = argv[i];
            const size_t cut = full.find("hard/");
            const int id = cut == std::string::npos ? 0 : atoi(full.c_str() + cut + 5);
            const bool plan = id > 10 && id < 70;
            Survey(lv, plan ? plans : plain, plan, (cut == std::string::npos ? full : full.substr(cut + 5)).c_str(), list);
        }
        return 0;
    }
    if (cmd == "audit" && argc > 3) {   // v97: <NNN> or .dat files ... [-v]
        GameData g;
        std::string et, pt;
        if (!OpenGame(dir, g)) return 1;
        g.Read("settings/elements.txt", et);
        g.Read("settings/physics.txt", pt);
        const auto plain = LoadPieces(et, pt, Reader(g));
        auto plans = plain;
        levelwalk::PlanShapes(plans);
        int bad = 0;
        const bool all = !strcmp(argv[argc - 1], "-v");
        for (int i = 3; i < argc - (all ? 1 : 0); ++i) {
            std::string file, raw, err;
            if (strchr(argv[i], '.')) { std::ifstream f(argv[i], std::ios::binary); file.assign(std::istreambuf_iterator<char>(f), {}); }
            else g.Read(std::string("levels/") + argv[i] + ".dat", file);
            Level lv;
            if (!Unpack(file, raw, &lv, err)) { fprintf(stderr, "%s unreadable: %s\n", argv[i], err.c_str()); ++bad; continue; }
            const std::string full = argv[i];
            const size_t cut = full.find("hard/");
            const bool plan = cut != std::string::npos && atoi(full.c_str() + cut + 5) > 10;
            bad += Audit(lv, plan ? plans : plain, plan, (cut == std::string::npos ? full : full.substr(cut + 5)).c_str(), all);
        }
        return bad ? 1 : 0;
    }
    if (cmd == "dump" && argc > 3) {   // <NNN> or a .dat file: every record as a line
        GameData g;
        std::string file, raw, err, et, pt;
        if (!OpenGame(dir, g)) return 1;
        g.Read("settings/elements.txt", et);
        g.Read("settings/physics.txt", pt);
        const auto el = LoadPieces(et, pt);
        if (strchr(argv[3], '.')) { std::ifstream f(argv[3], std::ios::binary); file.assign(std::istreambuf_iterator<char>(f), {}); }
        else g.Read(std::string("levels/") + argv[3] + ".dat", file);
        Level lv;
        if (!Unpack(file, raw, &lv, err)) return 1;
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const auto& r = lv.records[i];
            printf("%zu %u %s %s k%d pos %.2f %.2f %.2f b %.2f %.2f %.2f rot %d path %d light %d\n", i, r.element, el.Get(r.element).name.c_str(), el.Get(r.element).cls.c_str(), r.kind,
                   double(r.a.x), double(r.a.y), double(r.a.z), double(r.b.x), double(r.b.y), double(r.b.z), r.rotation, r.path, r.index);
        }
        for (const auto& p : lv.paths) { printf("path %d:", p.id); for (auto& v : p.points) printf(" (%.1f %.1f %.1f)", double(v.x), double(v.y), double(v.z)); printf("\n"); }
        return 0;
    }
    if (cmd == "parts" && argc > 3) {   // <chapter>: the pieces its levels use: count per level, class, sizes
        GameData g;
        if (!OpenGame(dir, g)) return 1;
        std::string et, pt;
        g.Read("settings/elements.txt", et);
        g.Read("settings/physics.txt", pt);
        const auto el = LoadPieces(et, pt, Reader(g));
        std::map<uint32_t, std::array<int, 4>> use;
        for (int l = 1; l <= 4; ++l) {
            char path[32];
            snprintf(path, sizeof path, "levels/%03d.dat", atoi(argv[3]) * 100 + l);
            std::string file, raw, err;
            Level lv;
            if (!g.Read(path, file) || !Unpack(file, raw, &lv, err)) return 1;
            for (const auto& r : lv.records) if (r.kind == 1) ++use[r.element][size_t(l - 1)];
            const auto s = levelwalk::Spawn(lv);
            printf("%s: %zu records, %zu paths, spawn %.1f %.1f %.1f\n", path, lv.records.size(), lv.paths.size(), double(s.x), double(s.y), double(s.z));
        }
        for (const auto& [id, n] : use) {
            const auto& e = el.Get(id);
            printf("%4u %-28s %-14s k%d %3d %3d %3d %3d |", id, e.name.c_str(), e.cls.c_str(), int(e.kind), n[0], n[1], n[2], n[3]);
            for (size_t i = 0; i < e.boxes.size() && i < 3; ++i) {
                const auto& b = e.boxes[i];
                printf(" box %.1f,%.1f %.1fx%.1f y %.1f..%.1f", double(b.ox), double(b.oz), double(b.hx * 2), double(b.hz * 2), double(b.y0), double(b.y1));
            }
            if (e.hasVisual) printf(" | mesh %.1f,%.1f %.1fx%.1f y %.1f..%.1f", double(e.visual.ox), double(e.visual.oz), double(e.visual.hx * 2), double(e.visual.hz * 2), double(e.visual.y0), double(e.visual.y1));
            printf("%s\n", e.randomRotation ? " rnd" : "");
        }
        return 0;
    }
    if (cmd == "cat" && argc > 3) {   // <path in the game data>: the file to stdout
        GameData g;
        std::string data;
        if (!OpenGame(dir, g) || !g.Read(argv[3], data)) return 1;
        _setmode(_fileno(stdout), _O_BINARY);   // v14: bytes as they are (text mode turned 0A into 0D 0A)
        fwrite(data.data(), 1, data.size(), stdout);
        return 0;
    }
    if (cmd == "pieces") {   // <bin_win32>: the models and pictures of our own pieces, written there
        for (auto& [name, data] : scit::importer::OwnPieceFiles()) {
            const std::filesystem::path to = std::filesystem::path(argv[2]) / name;
            std::filesystem::create_directories(to.parent_path());
            std::ofstream(to, std::ios::binary).write(data.data(), std::streamsize(data.size()));
            scit::random::Mesh m;
            std::string why;
            if (name.find(".crf") != std::string::npos) {
                if (!scit::random::ParseMesh(data, m, why) && why == "skinned") { printf("%s: with a bone\n", name.c_str()); continue; }
                if (!m.parts.size()) { printf("%s: %s\n", name.c_str(), why.c_str()); return 1; }
                printf("%s: %zu corners, %zu triangles, %.2f..%.2f high\n", name.c_str(), m.parts[0].pos.size(), m.parts[0].index.size() / 3, double(m.bmin.y), double(m.bmax.y));
            } else printf("%s: %zu bytes\n", name.c_str(), data.size());
        }
        return 0;
    }
    if (cmd == "plan" && argc > 4)   // <chapter 1-5 or plan file> <out dir or -> [norelight]
        return Generate(dir, 0u, W(argv[4]), !(argc > 5), argv[3]);
    if (cmd == "cut" && argc > 4)    // v112: <chapter id 81-85 or a file> <out dir or -> [norelight]: the Blizzard cut
        return Generate(dir, 0u, W(argv[4]), !(argc > 5), argv[3], true);
    if (cmd == "signs") {
        GameData g;
        levelgen::Library lib;
        std::string err;
        if (!OpenGame(dir, g) || !lib.Load(Reader(g), err)) return 1;
        fputs(levelgen::SignReport(lib).c_str(), stdout);
        return 0;
    }
    if (cmd == "gen" && argc > 4)
        return Generate(dir, uint32_t(strtoul(argv[3], nullptr, 0)), W(argv[4]), !(argc > 5 && !strcmp(argv[5], "--norelight")));
    fprintf(stderr, "unknown command\n");
    return 2;
}
