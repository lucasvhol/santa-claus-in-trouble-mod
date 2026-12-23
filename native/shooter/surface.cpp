#include "shooter/surface.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "overlay/game_skin.hpp"
#include "random/bake.hpp"
#include "random/level.hpp"
#include "random/levelwalk.hpp"
#include "random/pak_index.hpp"

namespace scit::shooter::surface {
namespace {

using math::V3;
void Log(const char* fmt, ...) {
    char b[300];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "%s", b);
}
constexpr int kSmall = 128;                           // a picture's side here
struct Picture { std::string name; std::vector<uint32_t> px; };   // rgba, kSmall x kSmall; empty: unreadable
struct Part {
    std::vector<V3> p;
    std::vector<float> uv, uv2;
    std::vector<uint16_t> ix;
    const Picture *pic = nullptr, *over = nullptr;    // over: a second picture on it (snow on stone), by uv2
};
struct Model { std::vector<Part> parts; V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f }; };
struct Piece { const Model* m = nullptr; V3 at, x, y, z; float scale2 = 1.f, reach = 0.f; V3 mid; };   // x, y, z: where the model's own ways point

template <class T> T At_(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) std::memcpy(&v, d.data() + p, sizeof v); return v; }
bool Loose(const std::wstring& dir, const std::string& name, std::string& out) {
    std::wstring path = dir + L"\\bin_win32\\" + std::wstring(name.begin(), name.end());
    std::replace(path.begin(), path.end(), L'/', L'\\');
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}
float Len2(V3 a) { return a.x * a.x + a.y * a.y + a.z * a.z; }

} // namespace

struct Map {
    std::map<std::string, Picture> pictures;
    std::map<std::string, Model> models;
    std::vector<Piece> pieces;
};

namespace {

using Reader = std::function<bool(const std::string&, std::string&)>;
const Picture* Pictures(Map& m, const std::string& name, const Reader& read) {
    auto [it, fresh] = m.pictures.emplace(name, Picture{});
    Picture& p = it->second;
    if (!fresh) return &p;
    p.name = name;
    std::string dds;
    std::vector<uint8_t> px;
    uint32_t w = 0, h = 0;
    if (!read("textures/" + name + ".dds", dds) || !overlay::skin::DecodeDds(dds, px, w, h) || w < 4 || h < 4) return &p;
    p.px.resize(size_t(kSmall) * kSmall);
    for (int y = 0; y < kSmall; ++y) for (int x = 0; x < kSmall; ++x) {
        const uint32_t x0 = uint32_t(x) * w / kSmall, x1 = std::max(x0 + 1, uint32_t(x + 1) * w / kSmall), y0 = uint32_t(y) * h / kSmall, y1 = std::max(y0 + 1, uint32_t(y + 1) * h / kSmall);
        uint32_t sum[4] = {}, n = 0;
        for (uint32_t j = y0; j < y1; j += std::max(1u, (y1 - y0) / 4)) for (uint32_t i = x0; i < x1; i += std::max(1u, (x1 - x0) / 4), ++n) for (int k = 0; k < 4; ++k) sum[k] += px[(size_t(j) * w + i) * 4 + size_t(k)];
        n = std::max(1u, n);
        p.px[size_t(y) * kSmall + size_t(x)] = sum[0] / n | sum[1] / n << 8 | sum[2] / n << 16 | (sum[3] / n) << 24;
    }
    return &p;
}

// A model (.crf): its parts, where they are on their pictures, and which pictures those are (random/mesh.hpp has the layout).
const Model* Models(Map& m, const std::string& name, const Reader& read) {
    auto [it, fresh] = m.models.emplace(name, Model{});
    Model& o = it->second;
    if (!fresh) return &o;
    std::string d;
    if (!read("assets/" + name, d) || d.size() < 0x40) return &o;
    std::vector<std::string> pics;
    std::map<size_t, std::string> overs;
    const auto word = [](char c) { return std::isalnum(uint8_t(c)) || c == '_'; };
    for (size_t i = 0; (i = d.find("_c", i)) != std::string::npos; i += 2) {
        size_t b = i;
        if (i + 2 < d.size() && word(d[i + 2])) continue;
        while (b && word(d[b - 1])) --b;
        if (i - b < 4) continue;
        const std::string pic = d.substr(b, i + 2 - b);
        if (pic.rfind("overlays", 0) == 0 || pic.rfind("sp_rlays", 0) == 0) { if (!pics.empty()) overs[pics.size() - 1] = pic; continue; }
        if (!Pictures(m, pic, read)->px.empty()) pics.push_back(pic);
    }
    size_t p = 0x34;
    for (uint32_t k = 0, parts = std::min(64u, At_<uint32_t>(d, 0x18)); k < parts; ++k)
        for (size_t q = p; q < p + 600; ++q) {
            static constexpr uint8_t kTail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
            const uint32_t nv = At_<uint32_t>(d, q), nt = At_<uint32_t>(d, q + 4);
            if (!nv || nv > 65000 || !nt || nt > 65000 || q + 17 + size_t(nt) * 6 + size_t(nv) * 40 > d.size() || std::memcmp(d.data() + q + 9 + size_t(nt) * 6, kTail, 8) != 0) continue;
            Part a;
            const size_t v = q + 17 + size_t(nt) * 6;
            for (uint32_t i = 0; i < nt * 3; ++i) { const uint16_t ix = At_<uint16_t>(d, q + 8 + size_t(i) * 2); a.ix.push_back(ix < nv ? ix : 0); }
            for (uint32_t i = 0; i < nv; ++i) {
                const V3 c = At_<V3>(d, v + size_t(i) * 32);
                a.p.push_back(c);
                o.lo = { std::min(o.lo.x, c.x), std::min(o.lo.y, c.y), std::min(o.lo.z, c.z) };
                o.hi = { std::max(o.hi.x, c.x), std::max(o.hi.y, c.y), std::max(o.hi.z, c.z) };
                for (size_t j : { size_t(20), size_t(22) }) a.uv.push_back(float(At_<int16_t>(d, v + size_t(i) * 32 + j)) / 65534.f + .5f);
                for (size_t j : { size_t(24), size_t(26) }) a.uv2.push_back(float(At_<int16_t>(d, v + size_t(i) * 32 + j)) / 65534.f + .5f);
            }
            if (!pics.empty()) a.pic = Pictures(m, k < pics.size() ? pics[k] : pics.back(), read);
            if (const auto over = overs.find(k); over != overs.end()) a.over = Pictures(m, over->second, read);
            o.parts.push_back(std::move(a));
            p = v + size_t(nv) * 40;
            break;
        }
    return &o;
}

// The picture's mean round a place, and how much of it there is there.
bool Colour(const Picture* p, float u, float v, float (&rgba)[4]) {
    if (!p || p->px.empty()) return false;
    const int x = int(std::floor((u - std::floor(u)) * kSmall)), y = int(std::floor((v - std::floor(v)) * kSmall));
    float sum[4] = {};
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        const uint32_t c = p->px[size_t(std::clamp(y + j, 0, kSmall - 1)) * kSmall + size_t(std::clamp(x + i, 0, kSmall - 1))];
        for (int k = 0; k < 4; ++k) sum[k] += float(c >> (8 * k) & 255);
    }
    for (int k = 0; k < 4; ++k) rgba[k] = sum[k] / (9.f * 255.f);
    return true;
}
// By its picture's name where that says it, and by the colour there: one picture of the game has snow, planks and stone on it.
int Kind(const std::string& pic, const float (&c)[4]) {
    const auto has = [&](const char* s) { return pic.find(s) != std::string::npos; };
    const float most = std::max({ c[0], c[1], c[2] }), least = std::min({ c[0], c[1], c[2] }), light = .30f * c[0] + .59f * c[1] + .11f * c[2], grey = most > .01f ? (most - least) / most : 0.f;
    if (has("ice") && !has("rice")) return light > .80f && grey < .16f ? kSnow : kIce;
    if ((light > .58f && grey < .30f && c[2] >= c[0] * .97f) || (light > .74f && grey < .14f)) return kSnow;
    if (c[1] > c[0] * 1.12f && c[1] > c[2] * 1.12f) return kSoft;   // green
    if (has("wood") || has("plank") || has("fence") || has("trunk") || has("bark") || has("tree")) return kWood;
    if (c[0] > c[2] * 1.45f && c[0] > c[1] * 1.12f && !has("wall") && !has("stone") && !has("brick") && !has("metal") && !has("iron")) return kWood;
    return kStone;
}

} // namespace

Ground Guess(const V3& n) {
    Ground g;
    if (n.y < .55f) { g.what = kStone; g.rgb[0] = .46f; g.rgb[1] = .49f; g.rgb[2] = .56f; }
    return g;
}

std::shared_ptr<Map> Load(const std::wstring& dir, int episode, int levelNo, std::string& why) {
    static std::mutex mu;
    static std::unique_ptr<random::GameData> data;
    static std::unique_ptr<levelwalk::Elements> elements;
    static std::wstring from;
    std::lock_guard<std::mutex> lock(mu);
    if (from != dir) { data.reset(); elements.reset(); from = dir; }
    if (!data) { data = std::make_unique<random::GameData>(); if (!data->Open(dir, why)) { data.reset(); return nullptr; } }
    const Reader read = [&](const std::string& n, std::string& out) { return Loose(dir, n, out) || data->Read(n, out); };
    if (!elements) {
        std::string et, pt;
        if (!read("settings/elements.txt", et) || !read("settings/physics.txt", pt)) { why = "settings missing"; return nullptr; }
        elements = std::make_unique<levelwalk::Elements>(levelwalk::LoadElements(et, pt));
    }
    char name[32];
    std::snprintf(name, sizeof name, "levels/%03d.dat", episode * 100 + levelNo);
    std::string dat, raw;
    level::Level lv;
    if (!read(name, dat) || !level::Unpack(dat, raw, &lv, why)) { why = std::string(name) + " unreadable"; return nullptr; }
    auto m = std::make_shared<Map>();
    for (const level::Record& r : lv.records) {
        if (r.kind != 1) continue;
        const levelwalk::ElementInfo& e = elements->Get(r.element);
        if (e.resource.empty() || e.Moves() || e.kind == levelwalk::kEnemy || e.kind == levelwalk::kLife || (e.kind >= levelwalk::kPresentA && e.kind <= levelwalk::kPresentC)) continue;
        std::string file = e.resource;                // (written with capitals here and there, stored without)
        std::transform(file.begin(), file.end(), file.begin(), [](char c) { return char(std::tolower(uint8_t(c))); });
        const Model* o = Models(*m, file, read);
        if (o->parts.empty()) continue;
        random::bake::Placement pl;
        pl.turns = r.rotation; pl.scale = e.scaling; pl.at = { r.a.x, r.a.y, r.a.z };
        const auto to = [&](float x, float y, float z) { const auto v = random::bake::Place(pl, { x, y, z }); return V3{ v.x, v.y, v.z }; };
        Piece p;
        p.m = o;
        p.at = to(0, 0, 0);
        p.x = math::Sub(to(1, 0, 0), p.at); p.y = math::Sub(to(0, 1, 0), p.at); p.z = math::Sub(to(0, 0, 1), p.at);
        p.scale2 = std::max(1e-6f, Len2(p.x));
        p.mid = to((o->lo.x + o->hi.x) * .5f, (o->lo.y + o->hi.y) * .5f, (o->lo.z + o->hi.z) * .5f);
        p.reach = .5f * std::sqrt(Len2(math::Sub(o->hi, o->lo)) * p.scale2) + .2f;
        m->pieces.push_back(p);
    }
    return m;
}

Ground Cast(const Map& m, const V3& from, const V3& dir, float t0, float t1, std::string* picture) {
    Ground g;
    float best = t1;
    for (const Piece& p : m.pieces) {
        const V3 to = math::Sub(p.mid, from);
        const float along = std::clamp(math::Dot(to, dir), t0, best);
        if (Len2(math::Sub(to, math::Mul(dir, along))) > p.reach * p.reach) continue;
        const auto in = [&](V3 d) { return V3{ math::Dot(d, p.x) / p.scale2, math::Dot(d, p.y) / p.scale2, math::Dot(d, p.z) / p.scale2 }; };
        const V3 o = in(math::Sub(from, p.at)), w = in(dir);   // (so a way along it stays in the level's metres)
        for (const Part& a : p.m->parts)
            for (size_t i = 0; i + 2 < a.ix.size(); i += 3) {
                const V3 &A = a.p[a.ix[i]], &B = a.p[a.ix[i + 1]], &C = a.p[a.ix[i + 2]];
                const V3 e = math::Sub(B, A), f = math::Sub(C, A), h = math::Cross(w, f);
                const float det = math::Dot(e, h);
                if (std::fabs(det) < 1e-9f) continue;
                const V3 s = math::Sub(o, A), q = math::Cross(s, e);
                const float v = math::Dot(s, h) / det, t = math::Dot(w, q) / det, far_ = math::Dot(f, q) / det;
                if (v < -.001f || t < -.001f || v + t > 1.001f || far_ < t0 || far_ >= best) continue;
                const auto uv = [&](const std::vector<float>& c, int k) { return c[size_t(a.ix[i]) * 2 + size_t(k)] * (1 - v - t) + c[size_t(a.ix[i + 1]) * 2 + size_t(k)] * v + c[size_t(a.ix[i + 2]) * 2 + size_t(k)] * t; };
                float rgba[4], top[4];
                if (!Colour(a.pic, uv(a.uv, 0), uv(a.uv, 1), rgba) || rgba[3] < .3f) continue;   // (a hole in a picture of leaves)
                const std::string* name = &a.pic->name;
                if (Colour(a.over, uv(a.uv2, 0), uv(a.uv2, 1), top)) {
                    for (int k = 0; k < 3; ++k) rgba[k] += (top[k] - rgba[k]) * top[3];
                    if (top[3] > .6f) name = &a.over->name;
                }
                const V3 c = math::Cross(e, f);
                V3 n = math::Unit(math::Add(math::Mul(p.x, c.x), math::Add(math::Mul(p.y, c.y), math::Mul(p.z, c.z))));
                if (math::Dot(n, dir) > 0.f) n = math::Mul(n, -1.f);
                best = far_;
                g.known = true;
                g.at = math::Add(from, math::Mul(dir, far_));
                g.n = n;
                g.what = Kind(*name, rgba);
                std::copy_n(rgba, 3, g.rgb);
                if (picture) *picture = *name;
            }
    }
    return g;
}

namespace {
// What the second thread hands over. It is not waited for: a game that is closed meanwhile closes at once.
struct Reading { int episode = 0, level = 0; std::shared_ptr<Map> map; std::string why; double seconds = 0; std::atomic<bool> done{ false }; };
std::shared_ptr<Reading> g_reading;
std::shared_ptr<Map> g_map;
int g_episode = 0, g_level = 0;
}
void Watch() {
    int episode = 0, levelNo = 0;
    if (!game::SessionLevel(episode, levelNo)) return;
    if (g_reading) {
        if (!g_reading->done.load(std::memory_order_acquire)) return;
        const std::shared_ptr<Reading> r = std::move(g_reading);
        g_reading.reset();
        if (r->episode == episode && r->level == levelNo) {
            g_map = r->map;
            if (r->map) Log("surfaces of level %d-%d: %zu pieces, %zu models, %zu pictures (%.2f s)", episode, levelNo, r->map->pieces.size(), r->map->models.size(), r->map->pictures.size(), r->seconds);
            else Log("surfaces of level %d-%d: %s", episode, levelNo, r->why.c_str());
        }
    }
    if (episode == g_episode && levelNo == g_level) return;
    g_episode = episode; g_level = levelNo;
    g_map.reset();
    g_reading = std::make_shared<Reading>();
    g_reading->episode = episode; g_reading->level = levelNo;
    try {
        std::thread([r = g_reading] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            const auto t0 = std::chrono::steady_clock::now();
            try {
                wchar_t exe[MAX_PATH]{};
                GetModuleFileNameW(nullptr, exe, MAX_PATH);
                std::wstring dir = exe;
                r->map = Load(dir.substr(0, dir.find_last_of(L"\\/")), r->episode, r->level, r->why);
            } catch (...) { r->map.reset(); r->why = "its files could not be read"; }
            r->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            r->done.store(true, std::memory_order_release);
        }).detach();
    } catch (...) { g_reading.reset(); }
}
Ground Shot(const V3& from, const V3& dir, float dist, const V3& n) {
    Ground g;
    if (g_map) g = Cast(*g_map, from, dir, std::max(0.f, dist - .6f), dist + 1.2f);
    if (g.known) return g;
    g = Guess(n);
    g.at = math::Add(from, math::Mul(dir, dist));
    g.n = n;
    g.loose = g_map != nullptr;
    return g;
}
void Stop() { g_map.reset(); g_episode = g_level = 0; }

} // namespace scit::shooter::surface
