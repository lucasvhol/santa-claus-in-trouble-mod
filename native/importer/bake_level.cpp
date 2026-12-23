#include "importer/bake_level.hpp"
#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdio>
#include <thread>

namespace scit::importer {
namespace {
namespace bk = random::bake;
constexpr int kPage = 2048, kStep = 2;
constexpr float kTexels = 6.f;                       // per metre: occlusion is soft, and the pieces are 3 m
constexpr float kDark = 0.22f, kSlope = 0.70f;       // the game's own scale is 0.08 + 0.84: lighter here, Rosso's cellars have few torches
constexpr float kReach = 12.f;
constexpr int kRays = 16;

struct Rect { size_t piece; uint32_t part; int size, x = 0, y = 0, page = 0; };

void Paint(const LitPiece& p, const Rect& r, const bk::Scene& scene, bk::Page& page) {
    std::vector<bk::Sample> samples;
    bk::SampleRect(p.mesh->parts[r.part], p.at, float(r.x), float(r.y), float(r.size), float(r.size), kStep, samples);
    const int n = r.size / kStep + 1;
    std::vector<float> g(size_t(n) * n, -1.f);
    for (auto& s : samples) {
        const int gx = (s.tx - r.x) / kStep, gy = (s.ty - r.y) / kStep;
        if (gx < 0 || gy < 0 || gx >= n || gy >= n) continue;
        const uint32_t seed = uint32_t(gx * 73856093) ^ uint32_t(gy * 19349663) ^ (r.part * 83492791u);
        const float ao = scene.AoTurned(s.pos, s.ln, p.at.turns, kReach, kRays, seed);
        g[size_t(gy) * n + gx] = p.airy ? 0.45f + 0.55f * ao : ao;
    }
    // The noise of few rays, smoothed over the piece's own samples; then outwards, so no dark edge bleeds in.
    for (int pass = 0; pass < 6; ++pass) {
        std::vector<float> o = g;
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
            const float own = g[size_t(y) * n + x];
            if (pass >= 2 && own >= 0) continue;
            if (pass < 2 && own < 0) continue;
            float sum = 0, w = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const int cx = x + dx, cy = y + dy;
                if (cx < 0 || cy < 0 || cx >= n || cy >= n) continue;
                const float v = g[size_t(cy) * n + cx], k = float((2 - std::abs(dx)) * (2 - std::abs(dy)));
                if (v >= 0) { sum += v * k; w += k; }
            }
            if (w > 0) o[size_t(y) * n + x] = sum / w;
        }
        g.swap(o);
    }
    for (int y = 0; y < r.size; ++y) for (int x = 0; x < r.size; ++x) {
        const float fx = float(x) / kStep, fy = float(y) / kStep;
        const int gx = std::min(int(fx), n - 2), gy = std::min(int(fy), n - 2);
        float sum = 0, w = 0;
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
            const float v = g[size_t(gy + j) * n + gx + i];
            const float k = (i ? fx - float(gx) : 1 - fx + float(gx)) * (j ? fy - float(gy) : 1 - fy + float(gy)) + 1e-4f;
            if (v >= 0) { sum += v * k; w += k; }
        }
        page.g[size_t(r.y + y) * kPage + r.x + x] = uint8_t(std::lround(255 * (w > 0 ? kDark + kSlope * std::clamp(sum / w, 0.f, 1.f) : kDark + kSlope)));
    }
}
} // namespace

level::Lightmap BakeLevel(const std::vector<LitPiece>& pieces, int number, std::map<std::string, std::string>& pages) {
    bk::Scene scene;
    for (auto& p : pieces) if (p.casts) scene.Add(*p.mesh, p.at);
    scene.Build();
    std::vector<Rect> rects;
    for (size_t i = 0; i < pieces.size(); ++i)
        for (uint32_t k = 0; k < pieces[i].side.size() && k < pieces[i].mesh->parts.size(); ++k)
            if (pieces[i].side[k] > 0) rects.push_back({ i, k, std::clamp(int(std::lround(pieces[i].side[k] * kTexels / 4)) * 4, 16, 512) });
    // Shelves of falling height: the squares have few different sizes, so little is lost.
    std::vector<size_t> order(rects.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return rects[a].size > rects[b].size; });
    int x = 0, y = 0, row = 0, page = 0;
    for (size_t i : order) {
        Rect& r = rects[i];
        if (x + r.size > kPage) { x = 0; y += row; row = 0; }
        if (y + r.size > kPage) { x = y = row = 0; ++page; }
        r.x = x; r.y = y; r.page = page;
        x += r.size;
        row = std::max(row, r.size);
    }
    std::vector<bk::Page> px(rects.empty() ? 0 : size_t(page) + 1);
    for (auto& p : px) { p.w = p.h = kPage; p.g.assign(size_t(kPage) * kPage, uint8_t(255 * (kDark + kSlope))); }
    std::atomic<size_t> next{ 0 };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::clamp(std::thread::hardware_concurrency() * 3 / 4, 1u, 16u); ++t)
        pool.emplace_back([&] { for (size_t i; (i = next.fetch_add(16)) < rects.size();) for (size_t k = i; k < std::min(i + 16, rects.size()); ++k) Paint(pieces[rects[k].piece], rects[k], scene, px[size_t(rects[k].page)]); });
    for (auto& t : pool) t.join();
    level::Lightmap lm;
    for (auto& r : rects) lm.entries.push_back({ pieces[r.piece].record, r.part, float(r.x) / kPage, float(r.y) / kPage, float(r.size) / kPage, float(r.size) / kPage, uint32_t(r.page) });
    for (size_t i = 0; i < px.size(); ++i) {
        char name[32];
        std::snprintf(name, sizeof name, "lmaps_%03d_%02d", number, int(i));
        lm.pages.push_back(name);
        pages["textures/" + std::string(name) + ".dds"] = bk::EncodePage(px[i]);
    }
    return lm;
}
} // namespace scit::importer
