#include "random/relight.hpp"
#include "random/own_pieces.hpp"
#include "random/bake.hpp"
#include "random/level.hpp"
#include "random/levelwalk.hpp"
#include "random/mesh.hpp"
#include <algorithm>
#include <climits>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace scit::random {
namespace {
namespace bk = bake;
using level::Level;
using level::LightEntry;
using level::Lightmap;
using level::Record;

constexpr int kPageBlocks = 512;   // 2048 texels: the game's page size
constexpr int kMaxPages = 27;
constexpr int kCoarseMin = 160;     // texels: rectangles at least this big are sampled at the full step      // the most any original level uses (204)
constexpr float kCell = 8.f;       // neighbour grid

struct Box { V3 lo, hi; };
bool Overlap(const Box& a, const Box& b, float pad) {
    return a.lo.x - pad <= b.hi.x && b.lo.x <= a.hi.x + pad && a.lo.y - pad <= b.hi.y && b.lo.y <= a.hi.y + pad &&
           a.lo.z - pad <= b.hi.z && b.lo.z <= a.hi.z + pad;
}
int64_t CellKey(int cx, int cz) { return (int64_t(cx) << 32) ^ uint32_t(cz); }

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(tolower(c)); });
    return s;
}

// A placed level: rotations as the game rolls them, boxes, which pieces cast occlusion, a grid of those.
struct Placed {
    const Level* lv = nullptr;
    std::vector<int> rot;
    std::vector<Box> box;
    std::vector<char> caster;
    std::unordered_map<int64_t, std::vector<int>> grid;
    std::unique_ptr<bk::Scene> scene;
    template <class F> void Near(const Box& b, float pad, F&& fn) const {
        std::unordered_set<int> seen;
        for (int cx = int(std::floor((b.lo.x - pad) / kCell)); cx <= int(std::floor((b.hi.x + pad) / kCell)); ++cx)
            for (int cz = int(std::floor((b.lo.z - pad) / kCell)); cz <= int(std::floor((b.hi.z + pad) / kCell)); ++cz) {
                auto it = grid.find(CellKey(cx, cz));
                if (it == grid.end()) continue;
                for (int j : it->second)
                    if (seen.insert(j).second && Overlap(b, box[size_t(j)], pad)) fn(j);
            }
    }
};

// One source page's DXT1 blocks (the game's pages: DXT1, no mipmaps).
struct BlockPage {
    int bw = 0, bh = 0;
    std::vector<uint64_t> blocks;
    bool Load(const std::string& dds) {
        if (dds.size() < 128 || memcmp(dds.data(), "DDS ", 4) != 0 || memcmp(dds.data() + 84, "DXT1", 4) != 0) return false;
        uint32_t h = 0, w = 0;
        memcpy(&h, dds.data() + 12, 4);
        memcpy(&w, dds.data() + 16, 4);
        bw = int(w / 4);
        bh = int(h / 4);
        if (bw <= 0 || bh <= 0 || dds.size() < 128 + size_t(bw) * bh * 8) return false;
        blocks.resize(size_t(bw) * bh);
        memcpy(blocks.data(), dds.data() + 128, blocks.size() * 8);
        return true;
    }
};
std::string BlocksToDds(const std::vector<uint64_t>& blocks, int bw, int bh) {
    bk::Page empty;
    empty.w = bw * 4;
    empty.h = bh * 4;
    empty.g.assign(size_t(empty.w) * empty.h, 255);
    std::string dds = bk::EncodePage(empty);   // header (and a white page), then the real blocks
    memcpy(dds.data() + 128, blocks.data(), blocks.size() * 8);
    return dds;
}
// Decode / encode one block's 16 greens (the same rules as bake.cpp's page codec).
void DecodeBlock(uint64_t b, int out[16]) {
    uint16_t c0, c1;
    uint32_t bits;
    memcpy(&c0, &b, 2);
    memcpy(&c1, reinterpret_cast<const char*>(&b) + 2, 2);
    memcpy(&bits, reinterpret_cast<const char*>(&b) + 4, 4);
    auto ex = [](int g) { return (g << 2) | (g >> 4); };
    const int g0 = ex((c0 >> 5) & 63), g1 = ex((c1 >> 5) & 63);
    int pal[4];
    if (c0 > c1) pal[0] = g0, pal[1] = g1, pal[2] = (2 * g0 + g1) / 3, pal[3] = (g0 + 2 * g1) / 3;
    else pal[0] = g0, pal[1] = g1, pal[2] = (g0 + g1) / 2, pal[3] = 0;
    for (int k = 0; k < 16; ++k) out[k] = pal[(bits >> (2 * k)) & 3];
}
uint64_t EncodeBlock(const int v[16]) {
    bk::Page p;
    p.w = p.h = 4;
    p.g.resize(16);
    for (int k = 0; k < 16; ++k) p.g[size_t(k)] = uint8_t(std::clamp(v[k], 0, 255));
    const std::string dds = bk::EncodePage(p);
    uint64_t b = 0;
    memcpy(&b, dds.data() + 128, 8);
    return b;
}

// Shelf packing of block rectangles into pages.
// Skyline packer (v10; the shelf packer before it filled pages to about 60 %): every page keeps its
// skyline as segments (x, top, width); a rectangle goes where it sits lowest on any open page (then
// leftmost), a new page only when it fits on none.
struct Packer {
    struct Spot { int page = -1, bx = 0, by = 0; };
    struct Seg { int x, y, w; };
    int pages = 0;
    std::vector<std::vector<Seg>> sky;
    // Where a w x h rectangle would sit on page p: its top-left y (-1 if it does not fit) and segment index.
    static int Fit(const std::vector<Seg>& segs, size_t i, int w, int h) {
        const int x = segs[i].x;
        if (x + w > kPageBlocks) return -1;
        int y = 0, left = w;
        for (size_t j = i; left > 0 && j < segs.size(); ++j) {
            y = std::max(y, segs[j].y);
            if (y + h > kPageBlocks) return -1;
            left -= segs[j].w;
        }
        return left > 0 ? -1 : y;
    }
    Spot Place(int w, int h) {
        if (w > kPageBlocks || h > kPageBlocks) return {};
        int bestP = -1, bestY = INT_MAX, bestX = INT_MAX;
        size_t bestI = 0;
        for (int p = 0; p < pages; ++p) {
            const auto& segs = sky[size_t(p)];
            for (size_t i = 0; i < segs.size(); ++i) {
                const int y = Fit(segs, i, w, h);
                if (y >= 0 && (y < bestY || (y == bestY && segs[i].x < bestX))) { bestP = p; bestY = y; bestX = segs[i].x; bestI = i; }
            }
            if (bestP >= 0 && bestY == 0) break;
        }
        if (bestP < 0) {
            sky.push_back({ Seg{ 0, 0, kPageBlocks } });
            bestP = pages++;
            bestY = 0; bestX = 0; bestI = 0;
        }
        // The new segment, then the ones it covers shortened or removed, and equal neighbours merged.
        auto& segs = sky[size_t(bestP)];
        segs.insert(segs.begin() + long(bestI), Seg{ bestX, bestY + h, w });
        for (size_t j = bestI + 1; j < segs.size();) {
            const int end = segs[bestI].x + segs[bestI].w;
            if (segs[j].x >= end) break;
            const int cut = end - segs[j].x;
            if (cut >= segs[j].w) { segs.erase(segs.begin() + long(j)); continue; }
            segs[j].x += cut; segs[j].w -= cut;
            break;
        }
        for (size_t j = 0; j + 1 < segs.size();) {
            if (segs[j].y == segs[j + 1].y) { segs[j].w += segs[j + 1].w; segs.erase(segs.begin() + long(j) + 1); }
            else ++j;
        }
        return Spot{ bestP, bestX, bestY };
    }
};

uint32_t Mix(uint32_t a, uint32_t b) { a ^= b + 0x9E3779B9u + (a << 6) + (a >> 2); return a * 0x85EBCA6Bu; }
} // namespace

struct Relighter::Impl {
    levelgen::ReadFn read;
    levelwalk::Elements el;
    std::unordered_map<uint32_t, bk::LightFlags> flags;
    std::mutex meshMu;
    std::unordered_map<std::string, std::unique_ptr<Mesh>> meshes;
    struct Src { Level lv; Lightmap lm; Placed placed; std::unordered_map<int32_t, int> byId; };
    std::map<int, std::unique_ptr<Src>> srcs;

    const Mesh* MeshOf(const std::string& res) {
        if (res.empty()) return nullptr;
        const std::string key = Lower(res);
        std::lock_guard<std::mutex> lock(meshMu);
        auto it = meshes.find(key);
        if (it != meshes.end()) return it->second.get();
        std::string data, why;
        std::unique_ptr<Mesh> m(new Mesh);
        if (!read("assets/" + key, data) || !ParseMesh(data, *m, why)) m.reset();
        return (meshes[key] = std::move(m)).get();
    }
    bk::Placement PlacementOf(const Record& r, int rot) const {
        bk::Placement p;
        p.turns = rot;
        p.scale = el.Get(r.element).scaling;
        p.at = { r.a.x, r.a.y, r.a.z };
        auto f = flags.find(r.element);
        if (f != flags.end()) p.yOffset = f->second.yOffset;
        return p;
    }
    bool Caster(const Record& r) const {
        if (r.kind != 1) return false;
        const auto& e = el.Get(r.element);
        auto f = flags.find(r.element);
        return !e.resource.empty() && bk::Casts(e.cls, f != flags.end() ? &f->second : nullptr);
    }
    void Place(const Level& lv, Placed& out) {
        out.lv = &lv;
        const size_t n = lv.records.size();
        out.rot.assign(n, 0);
        out.box.assign(n, Box{ { 1e30f, 1e30f, 1e30f }, { -1e30f, -1e30f, -1e30f } });
        out.caster.assign(n, 0);
        out.grid.clear();
        out.scene.reset(new bk::Scene);
        std::mt19937 mt(0xDEADBEAFu);   // the game's rolls for RandomRotation pieces, in record order
        for (size_t i = 0; i < n; ++i) {
            const Record& r = lv.records[i];
            out.rot[i] = r.rotation & 3;
            if (r.kind == 1 && el.Get(r.element).randomRotation) out.rot[i] = int(mt() & 3);
            if (r.kind != 1) continue;
            const Mesh* m = MeshOf(el.Get(r.element).resource);
            if (!m) continue;
            const bk::Placement pl = PlacementOf(r, out.rot[i]);
            Box b{ { 1e30f, 1e30f, 1e30f }, { -1e30f, -1e30f, -1e30f } };
            for (int c = 0; c < 8; ++c) {
                const V3 v{ c & 1 ? m->bmax.x : m->bmin.x, c & 2 ? m->bmax.y : m->bmin.y, c & 4 ? m->bmax.z : m->bmin.z };
                const V3 w = bk::Place(pl, v);
                b.lo = { std::min(b.lo.x, w.x), std::min(b.lo.y, w.y), std::min(b.lo.z, w.z) };
                b.hi = { std::max(b.hi.x, w.x), std::max(b.hi.y, w.y), std::max(b.hi.z, w.z) };
            }
            out.box[i] = b;
            if (!Caster(r)) continue;
            out.caster[i] = 1;
            out.scene->Add(*m, pl);
            for (int cx = int(std::floor(b.lo.x / kCell)); cx <= int(std::floor(b.hi.x / kCell)); ++cx)
                for (int cz = int(std::floor(b.lo.z / kCell)); cz <= int(std::floor(b.hi.z / kCell)); ++cz)
                    out.grid[CellKey(cx, cz)].push_back(int(i));
        }
        out.scene->Build();
    }
    Src* Source(int number) {
        auto it = srcs.find(number);
        if (it != srcs.end()) return it->second.get();
        std::unique_ptr<Src> s(new Src);
        char base[32];
        snprintf(base, sizeof base, "levels/%03d", number);
        std::string dat, lmd, raw, err;
        if (!read(std::string(base) + ".dat", dat) || !read(std::string(base) + ".lmd", lmd) || !level::Unpack(dat, raw, &s->lv, err) ||
            !level::ParseLightmap(lmd, s->lm, err))
            return nullptr;
        for (size_t i = 0; i < s->lv.records.size(); ++i)
            if (s->lv.records[i].kind == 1 && s->lv.records[i].index >= 0) s->byId[s->lv.records[i].index] = int(i);
        Place(s->lv, s->placed);
        return (srcs[number] = std::move(s)).get();
    }
};

Relighter::Relighter() : impl_(new Impl) {}
Relighter::~Relighter() = default;

bool Relighter::Load(const levelgen::ReadFn& read, std::string& err) {
    impl_->read = read;
    std::string et, pt;
    if (!read("settings/elements.txt", et)) { err = "settings/elements.txt missing"; return false; }
    read("settings/physics.txt", pt);
    et = own::With(et, own::kElements);
    impl_->el = levelwalk::LoadElements(et, own::With(pt, own::kPhysics));
    impl_->flags = bk::ParseLightFlags(et);
    return true;
}

bool Relighter::Apply(levelgen::Chapter& ch, std::vector<RelightReport>& reports, std::string& err) {
    Impl& I = *impl_;
    reports.clear();
    std::map<std::string, std::string> pagesOut, lmdOut;
    for (const levelgen::LevelReport& rep : ch.levels) {
        const auto t0 = std::chrono::steady_clock::now();
        RelightReport rr;
        char base[32];
        snprintf(base, sizeof base, "levels/%03d", rep.number);
        Level lv;
        Lightmap lm;
        std::string raw;
        if (!level::Unpack(ch.files[std::string(base) + ".dat"], raw, &lv, err) || !level::ParseLightmap(ch.files[std::string(base) + ".lmd"], lm, err)) {
            err = std::string(base) + ": " + err;
            return false;
        }
        if (rep.origin.size() != lv.records.size()) { err = "level report out of step"; return false; }
        // Source page of each .lmd page: the generator lists (new name, source page) per level.
        std::vector<std::string> srcPage(lm.pages.size());
        for (size_t p = 0; p < lm.pages.size(); ++p) {
            const std::string dest = "textures/" + lm.pages[p] + ".dds";
            for (auto& [d, s] : ch.textures) if (d == dest) srcPage[p] = s;
            if (srcPage[p].empty()) { err = "no source page for " + dest; return false; }
        }
        Placed now;
        I.Place(lv, now);
        // Each record's move from its source level: turns k, then translation t (new = R_k(src) + t).
        struct Move { int n = 0, r = -1, k = 0; V3 t; };
        std::vector<Move> mv(lv.records.size());
        // Every placement of each source piece in this level (a source piece can be placed more than once).
        std::unordered_map<int64_t, std::vector<size_t>> placedAs;
        auto srcKey = [](int n, int r) { return (int64_t(n) << 32) | uint32_t(r); };
        auto sameMove = [](const Move& a, int k, V3 t) {
            return a.k == k && std::fabs(a.t.x - t.x) < 0.05f && std::fabs(a.t.y - t.y) < 0.05f && std::fabs(a.t.z - t.z) < 0.05f;
        };
        for (size_t i = 0; i < lv.records.size(); ++i) {
            const auto [n, r] = rep.origin[i];
            if (r < 0 || lv.records[i].kind != 1) continue;
            Impl::Src* s = I.Source(n);
            if (!s || size_t(r) >= s->lv.records.size()) { err = "source level " + std::to_string(n) + " unreadable"; return false; }
            Move m;
            m.n = n; m.r = r;
            // The piece's own turn from its source placement (section turn; a swapped tile's from its donor).
            // Rolled rotations are replayed in both levels, and the generator matches them.
            m.k = (now.rot[i] - s->placed.rot[size_t(r)]) & 3;
            bk::Placement turn;
            turn.turns = m.k;
            const auto& sa = s->lv.records[size_t(r)].a;
            const V3 rs = bk::PlaceDir(turn, V3{ sa.x, sa.y, sa.z });
            m.t = { lv.records[i].a.x - rs.x, lv.records[i].a.y - rs.y, lv.records[i].a.z - rs.z };
            mv[i] = m;
            placedAs[srcKey(n, r)].push_back(i);
        }
        // Changed: within reach of the piece, its source level had a caster that is not here at the same
        // place, or this level has a caster that did not come along with it.
        std::vector<char> changed(lv.records.size(), 0);
        std::vector<char> lit(lv.records.size(), 0);
        for (const LightEntry& e : lm.entries) if (e.record < lit.size()) lit[e.record] = 1;
        for (size_t i = 0; i < lv.records.size(); ++i) {
            if (!lit[i]) continue;
            ++rr.pieces;
            const Move& m = mv[i];
            if (m.r < 0) { changed[i] = 1; continue; }
            const Impl::Src* s = I.srcs[m.n].get();
            bool c = false;
            static const bool log = getenv("SCIT_RELIGHT_LOG") != nullptr;
            s->placed.Near(s->placed.box[size_t(m.r)], distance, [&](int j) {
                bool here = false;
                auto pa = placedAs.find(srcKey(m.n, j));
                if (pa != placedAs.end())
                    for (size_t q : pa->second) here |= sameMove(mv[q], m.k, m.t);
                if (!c && !here) {
                    c = true;
                    if (log)
                        fprintf(stderr, "relight %d #%zu %s at %.1f %.1f %.1f: source %d #%d lost %s #%d\n", rep.number, i,
                                I.el.Get(lv.records[i].element).name.c_str(), double(lv.records[i].a.x), double(lv.records[i].a.y),
                                double(lv.records[i].a.z), m.n, m.r, I.el.Get(s->lv.records[size_t(j)].element).name.c_str(), j);
                }
            });
            if (!c)
                now.Near(now.box[i], distance, [&](int j) {
                    const Move& o = mv[size_t(j)];
                    if (!c && (o.n != m.n || o.k != m.k || std::fabs(o.t.x - m.t.x) > 0.05f || std::fabs(o.t.y - m.t.y) > 0.05f ||
                               std::fabs(o.t.z - m.t.z) > 0.05f))
                        c = true;
                });
            changed[i] = c;
            rr.changed += c;
        }
        // Pack every entry's block rectangle (with a 2-texel border, as the originals have) into new pages.
        struct Item {
            size_t entry = 0;
            int srcPage = 0, sbx = 0, sby = 0, bw = 0, bh = 0;
            Packer::Spot dst;
        };
        std::vector<Item> items(lm.entries.size());
        std::map<std::string, std::pair<int, int>> pageSize;   // source page -> blocks
        for (size_t k = 0; k < lm.entries.size(); ++k) {
            const LightEntry& e = lm.entries[k];
            auto& ps = pageSize[srcPage[e.page]];
            if (ps.first == 0) {
                std::string dds;
                BlockPage bp;
                if (!I.read(srcPage[e.page], dds) || dds.size() < 20) { err = "page " + srcPage[e.page] + " unreadable"; return false; }
                uint32_t h = 0, w = 0;
                memcpy(&h, dds.data() + 12, 4);
                memcpy(&w, dds.data() + 16, 4);
                ps = { int(w / 4), int(h / 4) };
            }
            const float W = float(ps.first * 4), H = float(ps.second * 4);
            const int x0 = std::max(0, (int(std::floor(e.x * W)) - 2) / 4), y0 = std::max(0, (int(std::floor(e.y * H)) - 2) / 4);
            const int x1 = std::min(ps.first, (int(std::ceil((e.x + e.w) * W)) + 2 + 3) / 4), y1 = std::min(ps.second, (int(std::ceil((e.y + e.h) * H)) + 2 + 3) / 4);
            Item& it = items[k];
            it.entry = k;
            it.srcPage = int(e.page);
            it.sbx = x0; it.sby = y0; it.bw = std::max(1, x1 - x0); it.bh = std::max(1, y1 - y0);
        }
        std::vector<size_t> order(items.size());
        for (size_t k = 0; k < order.size(); ++k) order[k] = k;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
            return items[a].bh != items[b].bh ? items[a].bh > items[b].bh : items[a].bw > items[b].bw;
        });
        Packer packer;
        for (size_t k : order) {
            items[k].dst = packer.Place(items[k].bw, items[k].bh);
            if (items[k].dst.page < 0) { err = "lightmap rectangle larger than a page"; return false; }
        }
        if (packer.pages > kMaxPages) { err = "level " + std::to_string(rep.number) + ": " + std::to_string(packer.pages) + " lightmap pages, more than " + std::to_string(kMaxPages); return false; }
        rr.pages = packer.pages;
        rr.entries = int(items.size());
        std::vector<std::vector<uint64_t>> dst(size_t(packer.pages), std::vector<uint64_t>(size_t(kPageBlocks) * kPageBlocks, 0));
        // Copy the blocks, one source page at a time.
        std::map<int, std::vector<size_t>> bySrc;
        for (size_t k = 0; k < items.size(); ++k) bySrc[items[k].srcPage].push_back(k);
        for (auto& [p, list] : bySrc) {
            std::string dds;
            BlockPage bp;
            if (!I.read(srcPage[size_t(p)], dds) || !bp.Load(dds)) { err = "page " + srcPage[size_t(p)] + " unreadable"; return false; }
            for (size_t k : list) {
                const Item& it = items[k];
                for (int y = 0; y < it.bh; ++y)
                    for (int x = 0; x < it.bw; ++x) {
                        const int sx = std::min(bp.bw - 1, it.sbx + x), sy = std::min(bp.bh - 1, it.sby + y);
                        dst[size_t(it.dst.page)][size_t(it.dst.by + y) * kPageBlocks + size_t(it.dst.bx + x)] = bp.blocks[size_t(sy) * bp.bw + size_t(sx)];
                    }
            }
        }
        // Relight the changed pieces: original + slope x (after - before), both baked with the same rays.
        // game green = kIcept + kSlope x our AO (bakegate fits over the 20 levels with the measured caster rule)
        constexpr float kSlope = 0.84f, kIcept = 0.08f;
        std::atomic<size_t> next{ 0 };
        std::atomic<long long> baked{ 0 };
        auto work = [&] {
            std::vector<bk::Sample> before, after;
            for (;;) {
                const size_t k = next++;
                if (k >= items.size()) break;
                const Item& it = items[k];
                const LightEntry& e = lm.entries[it.entry];
                const size_t i = e.record;
                if (i >= lv.records.size() || !changed[i] || mv[i].r < 0) continue;
                const Record& rn = lv.records[i];
                const auto& info = I.el.Get(rn.element);
                auto fl = I.flags.find(rn.element);
                if (fl != I.flags.end() && !fl->second.receivesAo) continue;
                const Mesh* mesh = I.MeshOf(info.resource);
                const int mp = MeshPartForLightmapPart(Lower(info.resource), int(e.part));
                if (!mesh || mp >= int(mesh->parts.size())) continue;
                const Impl::Src* s = I.srcs[mv[i].n].get();
                const Record& rs = s->lv.records[size_t(mv[i].r)];
                const auto& ps = pageSize[srcPage[e.page]];
                const float W = float(ps.first * 4), H = float(ps.second * 4);
                const float x0 = e.x * W, y0 = e.y * H, w = e.w * W, h = e.h * H;
                // Sample spacing: `step` texels on large rectangles (floors, walls: most of the work); half that on
                // small ones (tree crowns, mushrooms), whose narrow lightmap islands a coarse grid would miss.
                const int step = std::min(w, h) >= float(kCoarseMin) ? this->step : std::max(2, this->step / 2);
                before.clear();
                after.clear();
                bk::SampleRect(mesh->parts[size_t(mp)], I.PlacementOf(rs, s->placed.rot[size_t(mv[i].r)]), x0, y0, w, h, step, before);
                bk::SampleRect(mesh->parts[size_t(mp)], I.PlacementOf(rn, now.rot[i]), x0, y0, w, h, step, after);
                if (before.size() != after.size() || before.empty()) continue;
                // On the sample grid (texels of the source rectangle, every `step`): the difference and our
                // bake of the new surroundings.
                const int ox = int(std::floor(x0)), oy = int(std::floor(y0));
                const int gw = int(w) / step + 2, gh = int(h) / step + 2;
                const size_t gn = size_t(gw) * size_t(gh);
                std::vector<float> d(gn, 0.f), af(gn, 0.f);
                std::vector<char> has(gn, 0);
                for (size_t q = 0; q < before.size(); ++q) {
                    const uint32_t seed = Mix(Mix(uint32_t(before[q].tx - ox), uint32_t(before[q].ty - oy)), e.part);
                    const float a = s->placed.scene->AoTurned(before[q].pos, before[q].ln, s->placed.rot[size_t(mv[i].r)], distance, rays, seed);
                    const float b = now.scene->AoTurned(after[q].pos, after[q].ln, now.rot[i], distance, rays, seed);
                    const int gx = (before[q].tx - ox) / step, gy = (before[q].ty - oy) / step;
                    if (gx < 0 || gy < 0 || gx >= gw || gy >= gh) continue;
                    d[size_t(gy) * gw + gx] = b - a;
                    af[size_t(gy) * gw + gx] = b;
                    has[size_t(gy) * gw + gx] = 1;
                }
                baked += static_cast<long long>(before.size());
                // Smooth both (5 taps each way, over the piece's own samples only): sampling noise.
                auto smooth = [&](std::vector<float>& g, int radius) {
                    static const float k5[5] = { 1.f, 4.f, 6.f, 4.f, 1.f }, k3[3] = { 1.f, 2.f, 1.f };
                    const float* k = radius == 2 ? k5 : k3;
                    for (int pass = 0; pass < 2; ++pass) {
                        std::vector<float> o(gn, 0.f);
                        for (int gy = 0; gy < gh; ++gy)
                            for (int gx = 0; gx < gw; ++gx) {
                                if (!has[size_t(gy) * gw + gx]) continue;
                                float acc = 0.f, ws = 0.f;
                                for (int t = -radius; t <= radius; ++t) {
                                    const int cx = pass == 0 ? gx + t : gx, cy = pass == 0 ? gy : gy + t;
                                    if (cx < 0 || cy < 0 || cx >= gw || cy >= gh || !has[size_t(cy) * gw + cx]) continue;
                                    acc += k[t + radius] * g[size_t(cy) * gw + cx];
                                    ws += k[t + radius];
                                }
                                o[size_t(gy) * gw + gx] = acc / ws;
                            }
                        g.swap(o);
                    }
                };
                smooth(d, 2);
                smooth(af, 2);
                // Where the change is large (and around it, so the edge of a removed shadow is covered too) our
                // own bake of the new surroundings replaces original + difference: the game's sharp baked
                // shadows are not reproduced exactly by ours, and their difference would leave a ring.
                std::vector<float> wgt(gn, 0.f);
                for (int gy = 0; gy < gh; ++gy)
                    for (int gx = 0; gx < gw; ++gx) {
                        float m = 0.f;
                        for (int dy = -2; dy <= 2; ++dy)
                            for (int dx = -2; dx <= 2; ++dx) {
                                const int cx = gx + dx, cy = gy + dy;
                                if (cx >= 0 && cy >= 0 && cx < gw && cy < gh && has[size_t(cy) * gw + cx]) m = std::max(m, std::fabs(d[size_t(cy) * gw + cx]));
                            }
                        wgt[size_t(gy) * gw + gx] = std::clamp((m - 0.04f) / 0.12f, 0.f, 1.f);
                    }
                smooth(wgt, 1);
                if (fresh) std::fill(wgt.begin(), wgt.end(), 1.f);
                // Bilinear lookup on the grid (nearest sample within 2 cells outside the piece's texels).
                auto at = [&](const std::vector<float>& g, float sx, float sy, float& out) {
                    const int gx = int(std::floor(sx)), gy = int(std::floor(sy));
                    float acc = 0.f, wsum = 0.f;
                    for (int jy = 0; jy < 2; ++jy)
                        for (int jx = 0; jx < 2; ++jx) {
                            const int cx = gx + jx, cy = gy + jy;
                            if (cx < 0 || cy < 0 || cx >= gw || cy >= gh || !has[size_t(cy) * gw + cx]) continue;
                            const float wt = (jx ? sx - float(gx) : 1.f - (sx - float(gx))) * (jy ? sy - float(gy) : 1.f - (sy - float(gy))) + 1e-4f;
                            acc += wt * g[size_t(cy) * gw + cx];
                            wsum += wt;
                        }
                    if (wsum <= 0.f) {
                        float bd = 1e9f;
                        for (int cy = std::max(0, gy - 2); cy <= std::min(gh - 1, gy + 2); ++cy)
                            for (int cx = std::max(0, gx - 2); cx <= std::min(gw - 1, gx + 2); ++cx)
                                if (has[size_t(cy) * gw + cx]) {
                                    const float dd = (float(cx) - sx) * (float(cx) - sx) + (float(cy) - sy) * (float(cy) - sy);
                                    if (dd < bd) { bd = dd; acc = g[size_t(cy) * gw + cx]; wsum = 1.f; }
                                }
                    }
                    if (wsum <= 0.f) return false;
                    out = acc / wsum;
                    return true;
                };
                // Every block of the item: decode, relight, encode.
                auto& page = dst[size_t(it.dst.page)];
                for (int by = 0; by < it.bh; ++by)
                    for (int bx = 0; bx < it.bw; ++bx) {
                        uint64_t& blk = page[size_t(it.dst.by + by) * kPageBlocks + size_t(it.dst.bx + bx)];
                        int v[16];
                        DecodeBlock(blk, v);
                        bool touched = false;
                        for (int py = 0; py < 4; ++py)
                            for (int px = 0; px < 4; ++px) {
                                const float sx = float((it.sbx + bx) * 4 + px - ox) / float(step);
                                const float sy = float((it.sby + by) * 4 + py - oy) / float(step);
                                float dv = 0.f, av = 0.f, wv = 0.f;
                                if (!at(d, sx, sy, dv) || !at(af, sx, sy, av) || !at(wgt, sx, sy, wv)) continue;
                                const float kept = float(v[py * 4 + px]) + kSlope * 255.f * dv;
                                const float ours = 255.f * (kIcept + kSlope * av);
                                const int nv = std::clamp(int(std::lround(kept + wv * (ours - kept))), 0, 255);
                                if (nv != v[py * 4 + px]) { v[py * 4 + px] = nv; touched = true; }
                            }
                        if (touched) blk = EncodeBlock(v);
                    }
            }
        };
        std::vector<std::thread> pool;
        const unsigned hw = threads > 0 ? unsigned(threads) : std::max(1u, std::min(8u, std::thread::hardware_concurrency()));
        for (unsigned t = 0; t < hw; ++t) pool.emplace_back(work);
        for (auto& t : pool) t.join();
        rr.bakedTexels = double(baked.load());
        // The new .lmd: same rectangles (same texel sizes), at their new places, on this level's own pages.
        Lightmap out;
        out.entries = lm.entries;
        for (size_t k = 0; k < items.size(); ++k) {
            const Item& it = items[k];
            LightEntry& e = out.entries[it.entry];
            const auto& ps = pageSize[srcPage[size_t(it.srcPage)]];
            const float W = float(ps.first * 4), H = float(ps.second * 4);
            e.x = (float(it.dst.bx * 4) + (e.x * W - float(it.sbx * 4))) / 2048.f;
            e.y = (float(it.dst.by * 4) + (e.y * H - float(it.sby * 4))) / 2048.f;
            e.w = e.w * W / 2048.f;
            e.h = e.h * H / 2048.f;
            e.page = uint32_t(it.dst.page);
        }
        for (int p = 0; p < packer.pages; ++p) {
            char name[32];
            snprintf(name, sizeof name, "lmaps_%03d_%02d", rep.number, p);
            out.pages.push_back(name);
            pagesOut["textures/" + std::string(name) + ".dds"] = BlocksToDds(dst[size_t(p)], kPageBlocks, kPageBlocks);
        }
        lmdOut[std::string(base) + ".lmd"] = level::WriteLightmap(out);
        rr.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        reports.push_back(rr);
    }
    for (auto& [path, data] : lmdOut) ch.files[path] = data;
    ch.pages = std::move(pagesOut);
    ch.textures.clear();
    ch.lifts.clear();
    for (auto& [n, s] : I.srcs) s->placed.scene.reset();   // the scenes are rebuilt per chapter (memory)
    I.srcs.clear();
    return true;
}

} // namespace scit::random
