// Offline pictures of an imported level, from the files the game reads. Never starts the game.
//
// Chapter "-": one of the game's own levels. GAME=<game folder>: what isn't loose comes from its packed files. LOOK=2002: that game's sky
// (textures/ct_himmel_c.dds) and its fog into black; LOOK=hd: the HD game's night.
// SCENERY=day or night: with the bases, the valley and the mist of rendering/backdrop.cpp.
// FLICKER=<m>: with SCENERY: where an added surface lies in the same plane as one of the game's, that close (they would flicker).
// REAL=night, day or plain: through (chapters 31-35 have their own hour by "night")  Direct3D with the mod's own programs (scene_draw.inc); DARK=1: the darker mist.
//   scit_level_view <bin_win32 folder> <chapter id> <601-604> <out.bmp> [w h] [x,y,z,yaw,pitch ...]      (no view: the start, along the way, from above)
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include "random/bake.hpp"
#include "random/level.hpp"
#include "random/mesh.hpp"
#include "random/levelwalk.hpp"
#include "random/pak_index.hpp"
#include "random/own_pieces.hpp"
#include "random/hard_themes.hpp"
#include "rendering/backdrop_plan.hpp"
#include "rendering/home_party.hpp"
#include "rendering/backdrop_math.hpp"
#include "backdrop_ps.h"
#include "backdrop_vs.h"
#include "scenery_vs.h"
#include "scenery_solid_ps.h"
#include "scenery_mist_ps.h"
#include "scenery_ground_ps.h"
#include "scenery_glow_ps.h"
#include <algorithm>
#include <array>
#include <tuple>
#include <unordered_map>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace scit::random;
namespace {
std::string g_root;
GameData* g_game = nullptr;
std::string Read(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    if (f) return std::string(std::istreambuf_iterator<char>(f), {});
    std::string o;
    if (g_game && p.rfind(g_root + "/", 0) == 0) { std::string n = p.substr(g_root.size() + 1); if (!g_game->Read(n, o)) { for (char& c : n) c = char(tolower(uint8_t(c))); g_game->Read(n, o); } }
    return o;
}
template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) memcpy(&v, d.data() + p, sizeof v); return v; }

struct Tex { int w = 1, h = 1; std::vector<uint32_t> px{ 0xFFC0C0C0 }; };
Tex Dds(const std::string& d) {
    Tex t;
    if (d.size() < 128) return t;
    t.h = int(At<uint32_t>(d, 12)); t.w = int(At<uint32_t>(d, 16));
    const bool five = d.compare(84, 4, "DXT5") == 0;
    t.px.assign(size_t(t.w) * t.h, 0);
    size_t o = 128;
    for (int by = 0; by < t.h; by += 4) for (int bx = 0; bx < t.w; bx += 4, o += five ? 16 : 8) {
        uint8_t al[8] = { 255 };
        uint64_t ab = 0;
        if (five) {
            al[0] = uint8_t(d[o]); al[1] = uint8_t(d[o + 1]);
            for (int i = 2; i < 8; ++i) al[i] = uint8_t(al[0] > al[1] ? ((8 - i) * al[0] + (i - 1) * al[1]) / 7 : i < 6 ? ((6 - i) * al[0] + (i - 1) * al[1]) / 5 : i == 6 ? 0 : 255);
            for (int i = 0; i < 6; ++i) ab |= uint64_t(uint8_t(d[o + 2 + size_t(i)])) << (8 * i);
        }
        const size_t c = o + (five ? 8 : 0);
        const uint16_t c0 = At<uint16_t>(d, c), c1 = At<uint16_t>(d, c + 2);
        int p[4][3] = { { (c0 >> 11) * 255 / 31, (c0 >> 5 & 63) * 255 / 63, (c0 & 31) * 255 / 31 }, { (c1 >> 11) * 255 / 31, (c1 >> 5 & 63) * 255 / 63, (c1 & 31) * 255 / 31 } };
        for (int k = 0; k < 3; ++k) { p[2][k] = (2 * p[0][k] + p[1][k]) / 3; p[3][k] = (p[0][k] + 2 * p[1][k]) / 3; }
        const uint32_t ix = At<uint32_t>(d, c + 4);
        for (int i = 0; i < 16; ++i) {
            const int x = bx + i % 4, y = by + i / 4;
            if (x >= t.w || y >= t.h) continue;
            const int* q = p[ix >> (2 * i) & 3];
            t.px[size_t(y) * t.w + x] = uint32_t(five ? al[ab >> (3 * i) & 7] : 255) << 24 | uint32_t(q[0]) << 16 | uint32_t(q[1]) << 8 | uint32_t(q[2]);
        }
    }
    return t;
}
struct Part { std::vector<V3> p, n; std::vector<float> uv, luv, uv2; std::vector<uint16_t> ix; const Tex *tex = nullptr, *over = nullptr; };
// GROUND=partial: Grounded scenery on Partial, no walls and hills down to the valley.
bool Partial() { const char* g = getenv("GROUND"); return g && !strcmp(g, "partial"); }
bool g_soft = true;   // the houses and walls without the black at their feet (not in the plain look)
struct World {
    std::string root;
    std::map<std::string, Tex> tex;
    std::map<std::string, std::vector<Part>> model;
    const std::vector<Part>& Model(const std::string& name) {
        auto [it, fresh] = model.emplace(name, std::vector<Part>{});
        if (!fresh) return it->second;
        std::string d = Read(root + "/assets/" + name);
        if (d.empty()) {   // the packed files have every name in small letters
            std::string low = name;
            std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return char(tolower(c)); });
            d = Read(root + "/assets/" + low);
        }
        std::vector<std::string> pics;
        std::map<size_t, std::string> overs;   // the second picture of a part, laid over the first
        for (const char* pre : { "rr_", "ct_", "ag_" }) for (size_t i = 0; pics.empty() || i; ++i) {
            if ((i = d.find(pre, i)) == std::string::npos) break;
            if (i && isalnum(uint8_t(d[i - 1]))) continue;
             size_t e = i; while (e < d.size() && (isalnum(uint8_t(d[e])) || d[e] == '_')) ++e; if (d[e - 1] == 'c' && d[e - 2] == '_') pics.push_back(d.substr(i, e - i)); }
        if (pics.empty())   // the HD game's own models: "pavement_01_c", with a second picture over it that is left out here
            for (size_t i = 0; (i = d.find("_c", i)) != std::string::npos; i += 2) {
                size_t b = i;
                while (b && (isalnum(uint8_t(d[b - 1])) || d[b - 1] == '_')) --b;
                const std::string pic = d.substr(b, i + 2 - b);
                if (!pics.empty() && (pic.rfind("overlays", 0) == 0 || pic.rfind("sp_rlays", 0) == 0)) overs[pics.size() - 1] = pic;
                if (i - b > 3 && pic.rfind("overlays", 0) != 0 && pic.rfind("sp_rlays", 0) != 0 && !Read(root + "/textures/" + pic + ".dds").empty()) pics.push_back(pic);
            }
        size_t p = 0x34;
        for (uint32_t k = 0; k < At<uint32_t>(d, 0x18); ++k) for (size_t q = p; q < p + 600; ++q) {
            const uint32_t nv = At<uint32_t>(d, q), nt = At<uint32_t>(d, q + 4);
            static const uint8_t tail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
            if (!nv || nv > 65000 || !nt || nt > 65000 || q + 17 + size_t(nt) * 6 > d.size() || memcmp(d.data() + q + 9 + size_t(nt) * 6, tail, 8) != 0) continue;
            Part a;
            for (uint32_t i = 0; i < nt * 3; ++i) a.ix.push_back(At<uint16_t>(d, q + 8 + i * 2));
            const size_t v = q + 17 + size_t(nt) * 6;
            for (uint32_t i = 0; i < nv; ++i) {
                a.p.push_back(At<V3>(d, v + i * 32));
                a.n.push_back({ (uint8_t(d[v + i * 32 + 12]) - 128) / 127.f, (uint8_t(d[v + i * 32 + 13]) - 128) / 127.f, (uint8_t(d[v + i * 32 + 14]) - 128) / 127.f });
                for (size_t j : { size_t(20), size_t(22) }) a.uv.push_back(At<int16_t>(d, v + i * 32 + j) / 65534.f + 0.5f);
                for (size_t j : { size_t(24), size_t(26) }) a.uv2.push_back(At<int16_t>(d, v + i * 32 + j) / 65534.f + 0.5f);
                for (size_t j : { size_t(0), size_t(4) }) a.luv.push_back(At<float>(d, v + size_t(nv) * 32 + 8 + i * 8 + j));
            }
            // Which walls and houses lose the black at their feet (backdrop_plan.hpp SoftenFade), and pictures that repeat every 3 m.
            std::string lower = name;
            for (char& ch : lower) ch = char(tolower(uint8_t(ch)));
            const bool own = g_soft && (lower.rfind("house", 0) == 0 || lower.rfind("kamin", 0) == 0 || lower.rfind("wall_", 0) == 0 || lower.rfind("buildwall_", 0) == 0);
            const bool house = lower.rfind("house", 0) == 0 || lower.rfind("kamin", 0) == 0;
            const std::string pic = k < pics.size() ? pics[k] : pics.empty() ? "" : pics.back();
            auto [t, f2] = tex.emplace(pic, Tex{});
            if (f2) { t->second = Dds(Read(root + "/textures/" + pic + ".dds")); if (t->second.w < 2) printf("picture missing: '%s' for %s\n", pic.c_str(), name.c_str()); }
            a.tex = &t->second;
            // The number after the pictures' names: with 2 in it, the picture repeats (what is stored runs from -3 to 3).
            if (size_t m = d.find(std::string("sm\1\0\0\0", 6), v + size_t(nv) * 32); m != std::string::npos) {
                m += 6;
                const uint32_t names = At<uint32_t>(d, m);
                m += 4;
                for (uint32_t j = 0; j < names && m + 8 < d.size(); ++j) m += 8 + At<uint32_t>(d, m + 4) + 4;
                if (m + 16 < d.size() && (At<uint32_t>(d, m + 12) & 2)) for (float& q : a.uv) q = (q - 0.5f) * 6.f;
                else if (pic == "hills_01_c") for (float& q : a.uv) q = std::min(q, 0.985f);   // it ends at its edge
            }
            if (const auto o = overs.find(k); o != overs.end()) {
                auto [t2, f3] = tex.emplace(o->second + (!own ? "" : house ? "~house" : "~"), Tex{});
                if (f3) {
                    std::string dds = Read(root + "/textures/" + o->second + ".dds");
                    if (own) for (const auto& fade : scit::rendering::backdrop::plan::kFades) if (o->second == fade.picture) {
                        const char* real = getenv("REAL");
                        scit::rendering::backdrop::plan::SoftenFade(dds, fade.u0, fade.v0, fade.u1, fade.v1, house ? scit::rendering::backdrop::plan::HouseFade(real && !strcmp(real, "day")).left : fade.left);
                    }
                    t2->second = Dds(dds);
                }
                a.over = &t2->second;
            }
            it->second.push_back(std::move(a));
            p = v + size_t(nv) * 40 + (d[q + 8 + size_t(nt) * 6] == 3 ? 8 + size_t(nv) * 8 : 0);   // (a creature has its bones after that)
            break;
        }
        if (it->second.empty()) printf("model unreadable: %s\n", name.c_str());
        return it->second;
    }
};
struct Tri { V3 p[3], n[3]; float uv[6], luv[6]; float lit; const Tex* t; const bake::Page* page; uint32_t plain = 0; float uv2[6] = {}; const Tex* over = nullptr; };
float g_mistFrom = -1e9f, g_mistSpan = 18.f;
bool g_night = false;
int g_look = 0;   // 1: HD night, 2: 2002
Tex g_sky;
struct View { float x, y, z, yaw, pitch; bool above = false; float span = 0; };

void Draw(const std::vector<Tri>& tris, const View& v, int W, int H, uint8_t* out) {
    std::vector<float> zb(size_t(W) * H, 1e9f);
    const float cy = std::cos(v.yaw * 0.0174533f), sy = std::sin(v.yaw * 0.0174533f), cp = std::cos(v.pitch * 0.0174533f), sp = std::sin(v.pitch * 0.0174533f);
    const V3 f{ sy * cp, sp, cy * cp }, r{ cy, 0, -sy }, u{ -sy * sp, cp, -cy * sp };
    const float foc = float(H) * 0.9f;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { uint8_t* o = out + (size_t(y) * W + x) * 3; const float t = float(y) / H; o[0] = uint8_t(118 + 70 * t); o[1] = uint8_t(182 + 30 * t); o[2] = uint8_t(208 + 10 * t); if (g_mistFrom > -1e8f) { o[0] = g_night ? 14 : 153; o[1] = g_night ? 14 : 191; o[2] = g_night ? 30 : 209; } }
    if (g_look && !v.above) for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const float dx = (float(x) - W * 0.5f) / foc, dy = (H * 0.5f - float(y)) / foc;
        const V3 d{ f.x + r.x * dx + u.x * dy, f.y + r.y * dx + u.y * dy, f.z + r.z * dx + u.z * dy };
        const float up = std::atan2(d.y, std::sqrt(d.x * d.x + d.z * d.z)) / 1.5708f, round = std::atan2(d.x, d.z) / 6.28319f + 0.5f;
        uint8_t* o = out + (size_t(y) * W + x) * 3;
        if (g_look == 2) { const float q = round * 2 - std::floor(round * 2), t = std::clamp(0.70f - up * 0.95f, 0.f, 0.999f); const uint32_t c = g_sky.px[size_t(t * g_sky.h) * g_sky.w + size_t(q * g_sky.w) % size_t(g_sky.w)]; for (int j = 0; j < 3; ++j) o[j] = uint8_t(c >> (16 - 8 * j)); }
        else { const float t = std::clamp(1 - up * 2.5f, 0.f, 1.f) * (up > -0.02f); o[0] = uint8_t(8 + 28 * t); o[1] = uint8_t(8 + 28 * t); o[2] = uint8_t(26 + 110 * t); if (up <= -0.02f) o[0] = o[1] = o[2] = 0; }
    }
    for (auto& t : tris) {
        struct P { float x, y, z, a[7]; } c[3];
        for (int k = 0; k < 3; ++k) {
            const V3 d{ t.p[k].x - v.x, t.p[k].y - v.y, t.p[k].z - v.z };
            c[k] = { d.x * r.x + d.y * r.y + d.z * r.z, d.x * u.x + d.y * u.y + d.z * u.z, d.x * f.x + d.y * f.y + d.z * f.z, { t.uv[k * 2], t.uv[k * 2 + 1], t.luv[k * 2], t.luv[k * 2 + 1], t.p[k].y, t.uv2[k * 2], t.uv2[k * 2 + 1] } };
        }
        P poly[4]; int n = 0;
        for (int k = 0; k < 3; ++k) {   // the near plane
            const P &a = c[k], &b = c[(k + 1) % 3];
            if (a.z > 0.2f) poly[n++] = a;
            if ((a.z > 0.2f) != (b.z > 0.2f)) { const float s = (0.2f - a.z) / (b.z - a.z); P q{ a.x + (b.x - a.x) * s, a.y + (b.y - a.y) * s, 0.2f, {} }; for (int j = 0; j < 7; ++j) q.a[j] = a.a[j] + (b.a[j] - a.a[j]) * s; poly[n++] = q; }
        }
        for (int k = 1; k + 1 < n; ++k) {
            const P* q[3] = { &poly[0], &poly[k], &poly[k + 1] };
            float X[3], Y[3], iz[3];
            for (int j = 0; j < 3; ++j) { iz[j] = v.above ? 1.f : 1.f / q[j]->z; const float m = v.above ? float(H) / v.span : foc * iz[j]; X[j] = W * 0.5f + q[j]->x * m; Y[j] = H * 0.5f - q[j]->y * m; }
            const float den = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2]);
            if (std::fabs(den) < 1e-6f) continue;
            const int x0 = std::max(0, int(std::min({ X[0], X[1], X[2] }))), x1 = std::min(W - 1, int(std::max({ X[0], X[1], X[2] })) + 1), y0 = std::max(0, int(std::min({ Y[0], Y[1], Y[2] }))), y1 = std::min(H - 1, int(std::max({ Y[0], Y[1], Y[2] })) + 1);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                const float px = x + 0.5f, py = y + 0.5f, a = ((Y[1] - Y[2]) * (px - X[2]) + (X[2] - X[1]) * (py - Y[2])) / den, b = ((Y[2] - Y[0]) * (px - X[2]) + (X[0] - X[2]) * (py - Y[2])) / den, g = 1 - a - b;
                if (a < 0 || b < 0 || g < 0) continue;
                const float w = a * iz[0] + b * iz[1] + g * iz[2], z = v.above ? a * q[0]->z + b * q[1]->z + g * q[2]->z : 1 / w;
                float& zz = zb[size_t(y) * W + x];
                if (z >= zz) continue;
                float at[7];
                for (int j = 0; j < 7; ++j) at[j] = (a * iz[0] * q[0]->a[j] + b * iz[1] * q[1]->a[j] + g * iz[2] * q[2]->a[j]) / w;
                static const Tex none;
                const Tex& T = t.t ? *t.t : none;
                uint32_t col = t.plain ? t.plain : T.px[size_t(std::clamp(int(at[1] * T.h), 0, T.h - 1)) * T.w + std::clamp(int(at[0] * T.w), 0, T.w - 1)];
                if (col >> 24 < 110) continue;
                if (t.over && t.over->w > 1) {
                    const uint32_t c2 = t.over->px[size_t(std::clamp(int(at[6] * t.over->h), 0, t.over->h - 1)) * t.over->w + std::clamp(int(at[5] * t.over->w), 0, t.over->w - 1)], al = c2 >> 24;
                    uint32_t mix = 0xFF000000u;
                    for (int s = 0; s < 24; s += 8) mix |= ((col >> s & 255) * (255 - al) + (c2 >> s & 255) * al) / 255 << s;
                    col = mix;
                }
                zz = z;
                const float light = t.lit * (t.page ? t.page->At(std::clamp(int(at[2] * 2048), 0, 2047), std::clamp(int(at[3] * 2048), 0, 2047)) / 235.f : 1.f), fog = v.above ? 0 : std::max(std::clamp((z - 90) / 60, 0.f, 0.9f), g_mistFrom > -1e8f ? 1.f - std::clamp((at[4] - g_mistFrom) / g_mistSpan, 0.f, 1.f) : 0.f);
                uint8_t* o = out + (size_t(y) * W + x) * 3;
                const float sky[3] = { g_night ? 14.f : g_mistFrom > -1e8f ? 153.f : 160.f, g_night ? 14.f : g_mistFrom > -1e8f ? 191.f : 200.f, g_night ? 30.f : g_mistFrom > -1e8f ? 209.f : 212.f };
                const float gain[3] = { g_night && !t.plain ? .30f : 1.f, g_night && !t.plain ? .36f : 1.f, g_night && !t.plain ? .62f : 1.f };
                if (g_look) {   // black in the distance; the 2002 game's light: blue from everywhere, white from above
                    const float black = v.above ? 0 : g_look == 2 ? std::clamp((z - 60) / 20, 0.f, 1.f) : std::max(std::clamp((z - 80) / 39, 0.f, 1.f), 0.f), page = t.page ? light / t.lit : 1.f, sun = std::max(0.f, t.lit - 0.55f) / 0.6f;
                    const float amb[2][3] = { { .30f, .36f, .62f }, { .25f, .25f, .90f } };
                    for (int j = 0; j < 3; ++j) o[j] = uint8_t(std::clamp(float(col >> (16 - 8 * j) & 255) * page * (amb[g_look - 1][j] + (g_look == 2 ? 0.95f : 0.62f) * sun) * (1 - black), 0.f, 255.f));
                    continue;
                }
                for (int j = 0; j < 3; ++j) o[j] = uint8_t(std::clamp(float(col >> (16 - 8 * j) & 255) * light * gain[j] * (1 - fog) + sky[j] * fog, 0.f, 255.f));
            }
        }
    }
}
const level::Lightmap* g_lightmap = nullptr;   // the level's, for LightFeet
#include "scene_draw.inc"
} // namespace
int main(int argc, char** argv) {
    if (argc < 5) { printf("scit_level_view <bin_win32> <chapter> <601-604> <out.bmp> [w h] [x,y,z,yaw,pitch ...]\n"); return 2; }
    World w;
    w.root = argv[1];
    g_root = w.root;
    GameData game;
    if (const char* g = getenv("GAME")) { std::string e; if (game.Open(std::wstring(g, g + strlen(g)), e)) g_game = &game; else printf("%s\n", e.c_str()); }
    if (const char* l = getenv("LOOK")) { g_look = strcmp(l, "2002") ? 1 : 2; if (g_look == 2) g_sky = Dds(Read(w.root + "/textures/ct_himmel_c.dds")); }
    const std::string dir = strcmp(argv[2], "-") && strcmp(argv[2], "looks") ? w.root + "/hard/" + argv[2] : w.root, base = dir + (strcmp(argv[2], "looks") ? "/levels/" : "/looks/") + argv[3];
    struct El { std::string res; float scale = 1; };
    std::map<uint32_t, El> els;
    {
        std::istringstream in(own::With(Read(w.root + "/settings/elements.txt"), own::kElements));
        uint32_t id = 0;
        for (std::string l; std::getline(in, l);) {
            std::istringstream s(l);
            std::string k;
            s >> k;
            if (k == "Element") id = uint32_t(atoi(l.c_str() + l.find('(') + 1));
            else if (k == "Resource" && els[id].res.empty()) { const auto a = l.find('"'); els[id].res = l.substr(a + 1, l.find('"', a + 1) - a - 1); }
            else if (k == "Scaling") s >> els[id].scale;
        }
    }
    level::Level lv; level::Lightmap lm; std::string raw, err;
    if (!level::Unpack(Read(base + ".dat"), raw, &lv, err) || !level::ParseLightmap(Read(base + ".lmd"), lm, err)) { printf("%s\n", err.c_str()); return 1; }
    std::vector<bake::Page> pages(lm.pages.size());
    if (strcmp(argv[2], "looks")) g_lightmap = &lm;
    for (size_t i = 0; i < pages.size(); ++i) if (!bake::DecodePage(Read(dir + "/textures/" + lm.pages[i] + ".dds"), pages[i])) printf("page %s unreadable\n", lm.pages[i].c_str());
    std::map<std::pair<uint32_t, uint32_t>, const level::LightEntry*> light;
    for (auto& e : lm.entries) light[{ e.record, e.part }] = &e;
    if (const char* look = getenv("REAL"); (look && !strcmp(look, "plain")) || getenv("BLACKFEET") || Partial()) g_soft = false;
    std::vector<Tri> tris;
    std::vector<std::string> names;
    std::vector<int> from;
    V3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f };
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const auto& r = lv.records[i];
        const auto e = els.find(r.element);
        if (!r.kind || e == els.end()) { if (r.kind) printf("unknown element %u\n", r.element); continue; }
        bake::Placement pl;
        pl.turns = r.rotation; pl.scale = e->second.scale; pl.at = { r.a.x, r.a.y, r.a.z };
        lo = { std::min(lo.x, r.a.x), std::min(lo.y, r.a.y), std::min(lo.z, r.a.z) }; hi = { std::max(hi.x, r.a.x), std::max(hi.y, r.a.y), std::max(hi.z, r.a.z) };
        const auto& m = w.Model(e->second.res);
        names.push_back(e->second.res);
        if (const char* near_ = getenv("LIST")) {   // LIST="x,z,metres": what stands there
            float x = 0, z = 0, far_ = 0;
            if (sscanf(near_, "%f,%f,%f", &x, &z, &far_) == 3 && std::hypot(r.a.x - x, r.a.z - z) < far_) printf("LIST %u %s at %.1f %.1f %.1f turned %d\n", r.element, e->second.res.c_str(), double(r.a.x), double(r.a.y), double(r.a.z), r.rotation & 3);
        }
        for (size_t k = 0; k < m.size(); ++k) {
            const auto li = light.find({ uint32_t(i), uint32_t(k) });
            const level::LightEntry* le = li == light.end() ? nullptr : li->second;
            for (size_t t = 0; t + 2 < m[k].ix.size(); t += 3) {
                Tri q;
                V3 n{ 0, 0, 0 };
                for (size_t j = 0; j < 3; ++j) {
                    const size_t v = m[k].ix[t + j];
                    q.p[j] = bake::Place(pl, m[k].p[v]);
                    const V3 a = bake::PlaceDir(pl, m[k].n[v]);
                    n = { n.x + a.x, n.y + a.y, n.z + a.z };
                    q.n[j] = a;
                    q.uv[j * 2] = m[k].uv[v * 2]; q.uv[j * 2 + 1] = m[k].uv[v * 2 + 1];
                    q.uv2[j * 2] = m[k].uv2[v * 2]; q.uv2[j * 2 + 1] = m[k].uv2[v * 2 + 1];
                    q.luv[j * 2] = le ? le->x + le->w * m[k].luv[v * 2] : 0; q.luv[j * 2 + 1] = le ? le->y + le->h * m[k].luv[v * 2 + 1] : 0;
                }
                const float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z) + 1e-6f;
                q.lit = 0.55f + 0.6f * std::max(0.f, (n.x * 0.35f + n.y * 0.8f + n.z * 0.45f) / len);
                q.t = m[k].tex; q.over = m[k].over; q.page = le ? &pages[le->page] : nullptr;
                tris.push_back(q);
                from.push_back(int(names.size()) - 1);
            }
        }
    }
    if (const char* scene = getenv("SCENERY")) {
        namespace bp = scit::rendering::backdrop::plan;
        const auto read = [&](const std::string& n, std::string& out) { out = Read(w.root + "/" + n); return !out.empty(); };
        std::string et, pt;
        read("settings/elements.txt", et); read("settings/physics.txt", pt);
        et = own::With(et, own::kElements); pt = own::With(pt, own::kPhysics);
        const bp::Plan p = bp::Make(lv, levelwalk::LoadElements(et, pt, read), !Partial());
        const bp::Field f = bp::MakeField(p, p.rosso ? 2.f : 4.f);
        g_night = !strcmp(scene, "night");
        g_mistFrom = p.routeLow - 19.5f;
        const bp::Valley v = bp::MakeValley(f, p.routeLow, g_mistFrom, false);
        const bp::Palette& pal = bp::Colours(p.rosso, !g_night);
        std::vector<bp::Corner> ground, bases;
        std::vector<bp::Base> kinds;
        std::vector<bp::Range> ranges;
        bp::Ground(v, pal.ground, ground);
        bp::Bases(p, g_mistFrom, false, bases, v.Valid() ? &v : nullptr, &ranges, &kinds, pal);
        int n[7]{};
        for (auto k : kinds) ++n[int(k)];
        printf("rosso %d tall %d route %.1f..%.1f; %zu props, %d floating: %d foundations, %d mounds, %d stems, %d islands, %d trunks, %d columns; ground %zu, bases %zu triangles\n", p.rosso, p.tall, double(p.routeLow), double(p.routeHigh),
               p.props.size(), p.floating, n[1], n[2], n[3], n[4], n[5], n[6], ground.size() / 3, bases.size() / 3);
        if (const char* close = getenv("FLICKER")) {
            const float gap = float(atof(close));
            const auto cross = [](V3 a, V3 b) { return V3{ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; };
            const auto minus = [](V3 a, V3 b) { return V3{ a.x - b.x, a.y - b.y, a.z - b.z }; };
            const auto dot = [](V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
            struct Flat { V3 p[3], n; float d; };
            const auto flat = [&](V3 a, V3 b, V3 c, Flat& f) {
                V3 n = cross(minus(b, a), minus(c, a));
                const float l = std::sqrt(dot(n, n));
                if (l < 1e-4f) return false;
                n = { n.x / l, n.y / l, n.z / l };
                f = { { a, b, c }, n, dot(n, a) };
                return true;
            };
            constexpr float kCell = 3.f;
            const auto cell = [&](float v) { return int(std::floor(v / kCell)); };
            struct Hash { size_t operator()(const std::tuple<int, int, int>& c) const { return size_t(std::get<0>(c)) * 73856093u ^ size_t(std::get<1>(c)) * 19349663u ^ size_t(std::get<2>(c)) * 83492791u; } };
            std::unordered_map<std::tuple<int, int, int>, std::vector<int>, Hash> grid;
            std::vector<Flat> own;
            const auto cells = [&](const Flat& f, auto&& go) {
                V3 a = f.p[0], b = a;
                for (const V3& q : f.p) { a = { std::min(a.x, q.x), std::min(a.y, q.y), std::min(a.z, q.z) }; b = { std::max(b.x, q.x), std::max(b.y, q.y), std::max(b.z, q.z) }; }
                for (int x = cell(a.x - gap); x <= cell(b.x + gap); ++x) for (int y = cell(a.y - gap); y <= cell(b.y + gap); ++y) for (int z = cell(a.z - gap); z <= cell(b.z + gap); ++z) go(std::make_tuple(x, y, z));
            };
            std::vector<int> of;
            for (size_t ti = 0; ti < tris.size(); ++ti) { const Tri& t = tris[ti]; Flat f; if (flat(t.p[0], t.p[1], t.p[2], f)) { own.push_back(f); of.push_back(ti < from.size() ? from[ti] : 0); cells(f, [&](auto c) { grid[c].push_back(int(own.size()) - 1); }); } }
            std::map<std::tuple<int, int, int>, float> where;
            std::map<std::string, float> what;   // added to what, over what
            float sum[2]{}, facing = 0.f;   // facing: of these, the upright ones
            int pairs = 0, kind = 0;
            // FLICKER_OWN: the level's pieces against each other instead (each pair twice).
            std::vector<bp::Corner> pieces;
            std::vector<int> whose;
            if (getenv("FLICKER_OWN")) {
                for (size_t o = 0; o < own.size(); ++o) { for (const V3& q : own[o].p) pieces.push_back({ q.x, q.y, q.z, 0 }); whose.push_back(of[o]); }
                ground.clear(); bases.clear(); kind = 1;
            }
            for (const auto* list : { &ground, &bases, &pieces }) {
                for (size_t i = 0; i + 2 < list->size(); i += 3) {
                    Flat f;
                    const auto at = [&](size_t j) { const auto& a = (*list)[i + j]; return V3{ a.x, a.y, a.z }; };
                    if (!flat(at(0), at(1), at(2), f)) continue;
                    std::vector<int> near_;
                    cells(f, [&](auto c) { const auto g = grid.find(c); if (g != grid.end()) near_.insert(near_.end(), g->second.begin(), g->second.end()); });
                    std::sort(near_.begin(), near_.end()); near_.erase(std::unique(near_.begin(), near_.end()), near_.end());
                    for (int o : near_) {
                        const Flat& g = own[size_t(o)];
                        if (list == &pieces && whose[i / 3] >= of[size_t(o)]) continue;
                        const float same = dot(f.n, g.n);
                        if (same < 0.9995f) continue;   // (back to back they hide each other)
                        float off = 0.f;
                        for (const V3& q : g.p) off = std::max(off, std::fabs(dot(f.n, q) - f.d));
                        if (off > gap) continue;
                        // how much of it lies on the other: clipped in their plane
                        const V3 u0 = minus(f.p[1], f.p[0]); const float ul = std::sqrt(dot(u0, u0));
                        const V3 u{ u0.x / ul, u0.y / ul, u0.z / ul }, v2 = cross(f.n, u);
                        std::vector<std::pair<float, float>> poly, clip;
                        for (const V3& q : g.p) poly.push_back({ dot(q, u), dot(q, v2) });
                        for (const V3& q : f.p) clip.push_back({ dot(q, u), dot(q, v2) });
                        for (size_t k = 0; k < 3 && !poly.empty(); ++k) {
                            const auto a = clip[k], b = clip[(k + 1) % 3];
                            const auto side = [&](std::pair<float, float> q) { return (b.first - a.first) * (q.second - a.second) - (b.second - a.second) * (q.first - a.first); };
                            std::vector<std::pair<float, float>> next;
                            for (size_t m2 = 0; m2 < poly.size(); ++m2) {
                                const auto p1 = poly[m2], p2 = poly[(m2 + 1) % poly.size()];
                                const float s1 = side(p1), s2 = side(p2);
                                if (s1 >= 0) next.push_back(p1);
                                if ((s1 >= 0) != (s2 >= 0)) { const float w2 = s1 / (s1 - s2); next.push_back({ p1.first + w2 * (p2.first - p1.first), p1.second + w2 * (p2.second - p1.second) }); }
                            }
                            poly.swap(next);
                        }
                        float area = 0.f;
                        for (size_t m2 = 0; m2 < poly.size(); ++m2) { const auto p1 = poly[m2], p2 = poly[(m2 + 1) % poly.size()]; area += p1.first * p2.second - p2.first * p1.second; }
                        area = std::fabs(area) / 2;
                        if (area < 0.01f) continue;
                        ++pairs; sum[kind] += area; if (std::fabs(f.n.y) < 0.3f) facing += area;
                        const V3 c{ (f.p[0].x + f.p[1].x + f.p[2].x) / 3, (f.p[0].y + f.p[1].y + f.p[2].y) / 3, (f.p[0].z + f.p[1].z + f.p[2].z) / 3 };
                        if (list == &pieces && getenv("FLICKER_WHAT")) what[names[size_t(whose[i / 3])] + (f.n.y > 0.7f ? " (up)" : f.n.y < -0.7f ? " (down)" : "") + " with " + names[size_t(of[size_t(o)])]] += area;
                        else if (kind == 1 && getenv("FLICKER_WHAT")) for (const bp::Range& r : ranges) if (i >= r.first && i < r.first + r.count) {
                            const bp::Prop& pr = p.props[r.prop];
                            char s[160];
                            snprintf(s, sizeof s, "%s (kind %d) feet %+.1f from its place, over %s", els[lv.records[pr.record].element].res.c_str(), int(pr.kind), double(pr.box.y0 - pr.pos.y), names[size_t(of[size_t(o)])].c_str());
                            what[s] += area;
                        }
                        where[{ int(std::lround(c.x)), int(std::lround(c.y)), int(std::lround(c.z)) }] += area;
                    }
                }
                if (list == &ground) kind = 1;
            }
            printf("FLICKER %s %s: %d pairs, valley %.1f m2, bases %.1f m2 (%.1f upright)", argv[2], argv[3], pairs, double(sum[0]), double(sum[1]), double(facing));
            std::vector<std::pair<float, std::tuple<int, int, int>>> most;
            for (const auto& [c, a] : where) most.push_back({ a, c });
            std::sort(most.rbegin(), most.rend());
            for (size_t i = 0; i < 4 && i < most.size(); ++i) printf("; %.1f at %d %d %d", double(most[i].first), std::get<0>(most[i].second), std::get<1>(most[i].second), std::get<2>(most[i].second));
            printf("\n");
            for (const auto& [s, a] : what) printf("WHAT %.1f m2: %s\n", double(a), s.c_str());
            return 0;
        }
        for (const auto* list : { &ground, &bases }) for (size_t i = 0; i + 2 < list->size(); i += 3) {
            Tri q{};
            int c[3]{};
            for (size_t j = 0; j < 3; ++j) { const auto& a = (*list)[i + j]; q.p[j] = { a.x, a.y, a.z }; for (int k = 0; k < 3; ++k) c[k] += int(a.colour >> (16 - 8 * k) & 255); }
            q.lit = 1.f;
            q.plain = 0xFF000000u | uint32_t(c[0] / 3) << 16 | uint32_t(c[1] / 3) << 8 | uint32_t(c[2] / 3);
            tris.push_back(q);
        }
    }
    printf("%zu records, %zu triangles, x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f\n", lv.records.size(), tris.size(), double(lo.x), double(hi.x), double(lo.y), double(hi.y), double(lo.z), double(hi.z));
    // Rosso's levels in HD ("looks" 71601): their scenery, and the views, come from the level as it is, as in the game.
    const bool hd = !strcmp(argv[2], "looks") && atoi(argv[3]) > 1000;
    if (hd) {
        const std::string n = argv[3];
        level::Level own; std::string r2;
        if (level::Unpack(Read(w.root + "/hard/" + n.substr(0, 2) + "/levels/" + n.substr(2) + ".dat"), r2, &own, err)) lv = std::move(own);
    }
    const int W = argc > 6 ? atoi(argv[5]) : 640, H = argc > 6 ? atoi(argv[6]) : 400;
    std::vector<View> views;
    for (int i = 7; i < argc; ++i) { View v{}; if (sscanf_s(argv[i], "%f,%f,%f,%f,%f", &v.x, &v.y, &v.z, &v.yaw, &v.pitch) == 5) views.push_back(v); }
    if (views.empty()) {
        views.push_back({ -8, 21, 0, 90, -14 });
        for (int k : { 1, 2, 3 }) {   // beside the checkpoints, else presents, looking at them
            std::vector<level::Vec3> at;
            for (auto& r : lv.records) if (r.element == 739 || (r.element >= 731 && r.element <= 733) || r.element == 728) at.push_back(r.a);
            if (at.empty()) break;
            const auto p = at[at.size() * size_t(k) / 4];
            const float a = float(k) * 100.f;
            views.push_back({ p.x - 12 * std::sin(a * 0.0174533f), p.y + 5, p.z - 12 * std::cos(a * 0.0174533f), a, -18 });
        }
        if (views.size() == 1) {   // an HD level: along its presents
            std::vector<level::Vec3> at;
            for (auto& r : lv.records) if (r.element >= 343 && r.element <= 345) at.push_back(r.a);
            views.clear();
            for (size_t k = 0; k < 7 && at.size() > 8; ++k) {
                const auto p = at[at.size() * k / 7], q = at[std::min(at.size() * k / 7 + 5, at.size() - 1)];
                const float a = std::atan2(q.x - p.x, q.z - p.z);
                views.push_back({ p.x - 13 * std::sin(a), p.y + 7, p.z - 13 * std::cos(a), a * 57.29578f, -17 });
            }
        }
        for (auto& r : lv.records) if (r.element == 642 || r.element == 643) views.push_back({ r.a.x - 14, r.a.y + 7, r.a.z, 90, -22 });
        View top{ (lo.x + hi.x) / 2, hi.y + 50, (lo.z + hi.z) / 2, 0, -89.9f, true, std::max((hi.z - lo.z), (hi.x - lo.x) * H / W) + 10 };
        views.push_back(top);
    }
    if (getenv("SHOW_VIEWS")) for (const auto& v : views) printf("view %.2f,%.2f,%.2f,%.2f,%.2f\n", v.x, v.y, v.z, v.yaw, v.pitch);   // to give the same ones to another level
    const int cols = views.size() > 1 ? 2 : 1, rows = (int(views.size()) + cols - 1) / cols, FW = W * cols, FH = H * rows;
    std::vector<uint8_t> img(size_t(FW) * FH * 3, 0);
    std::vector<std::vector<uint8_t>> pic(views.size(), std::vector<uint8_t>(size_t(W) * H * 3));
    const char* real = getenv("REAL");   // night, day or plain (the HD game as it came)
    if (real) {
        std::string et, pt;
        et = own::With(Read(w.root + "/settings/elements.txt"), own::kElements); pt = own::With(Read(w.root + "/settings/physics.txt"), own::kPhysics);
        if (!real::Draw(w, tris, pages, views, W, H, pic, lv, et, pt, !strcmp(real, "day"), !strcmp(real, "plain"), hd, atoi(argv[2]), atoi(argv[3]) % 100)) return 1;
    }
    std::vector<std::thread> pool;
    if (!real)
    for (size_t i = 0; i < views.size(); ++i) pool.emplace_back([&, i] { Draw(tris, views[i], W, H, pic[i].data()); });
    for (auto& t : pool) t.join();
    for (size_t i = 0; i < views.size(); ++i) for (int y = 0; y < H; ++y) memcpy(&img[(size_t(int(i) / cols * H + y) * FW + size_t(int(i) % cols) * W) * 3], &pic[i][size_t(y) * W * 3], size_t(W) * 3);
    const int row = (FW * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * FH, '\0');
    auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M'; put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(FW)); put(22, uint32_t(FH)); d[26] = 1; d[28] = 24;
    for (int y = 0; y < FH; ++y) for (int x = 0; x < FW; ++x) for (int k = 0; k < 3; ++k) d[54 + size_t(FH - 1 - y) * row + size_t(x) * 3 + size_t(k)] = char(img[(size_t(y) * FW + x) * 3 + 2 - k]);
    std::ofstream(argv[4], std::ios::binary).write(d.data(), std::streamsize(d.size()));
    return 0;
}
