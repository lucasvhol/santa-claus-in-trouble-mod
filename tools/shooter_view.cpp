#include "gameplay/hazard_models.hpp"
#include "gameplay/snow_fx.hpp"
// Offline pictures of the Blizzard mode's first-person weapons: the same triangles the game draws, through the same lens,
// in a few moments of their motion. Never starts the game.
//
//   scit_shooter_view <out.bmp> [gun 0..7] [centre]
#include <windows.h>
#include "menu/menu_files.hpp"
#include "shooter/original_art.hpp"
#include "shooter/paint.hpp"
#include "shooter/santa_arms.hpp"
#include "shooter/sfx.hpp"
#include "shooter/viewmodel.hpp"
#include "shooter/view_mesh.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using namespace scit::shooter;

namespace {
struct Image { int w, h; std::vector<uint8_t> rgb; std::vector<float> z; };

void WriteBmp(const char* out, const Image& im) {
    const int row = (im.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * im.h, '\0');
    auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(im.w)); put(22, uint32_t(im.h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < im.h; ++y)
        for (int x = 0; x < im.w; ++x)
            for (int k = 0; k < 3; ++k) d[54 + size_t(im.h - 1 - y) * row + size_t(x) * 3 + k] = char(im.rgb[(size_t(y) * im.w + x) * 3 + 2 - k]);
    std::ofstream(out, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}

bool g_orbit = false;
// v100: SCIT_BACK=<24-bit .bmp>: what is behind the weapon; its colours also light the Original style, as in the game (toy.hlsl).
std::vector<uint8_t> g_back;
int g_backW = 0, g_backH = 0;
void LoadBack(const char* path) {
    std::ifstream in(path, std::ios::binary);
    const std::string d((std::istreambuf_iterator<char>(in)), {});
    if (d.size() < 54 || d[0] != 'B' || d[28] != 24) { std::printf("no 24-bit picture: %s\n", path); return; }
    int32_t at = 0, w = 0, h = 0;
    memcpy(&at, d.data() + 10, 4); memcpy(&w, d.data() + 18, 4); memcpy(&h, d.data() + 22, 4);
    const int H = std::abs(h), row = (w * 3 + 3) & ~3;
    if (d.size() < size_t(at) + size_t(row) * H) return;
    g_backW = w; g_backH = H; g_back.resize(size_t(w) * H * 3);
    for (int y = 0; y < H; ++y) for (int x = 0; x < w; ++x) for (int k = 0; k < 3; ++k)
        g_back[(size_t(y) * w + x) * 3 + k] = uint8_t(d[size_t(at) + size_t(h > 0 ? H - 1 - y : y) * row + size_t(x) * 3 + 2 - k]);
}
void Room(float u, float v, float out[3]) {   // the level's colour round a place of the picture
    for (int k = 0; k < 3; ++k) out[k] = 0.62f;
    if (g_back.empty()) return;
    float sum[3] = {};
    for (int j = 0; j < 6; ++j) for (int i = 0; i < 6; ++i) {
        const int x = std::clamp(int((u + (float(i) - 2.5f) * 0.035f) * float(g_backW)), 0, g_backW - 1), y = std::clamp(int((v + (float(j) - 2.5f) * 0.035f) * float(g_backH)), 0, g_backH - 1);
        for (int k = 0; k < 3; ++k) sum[k] += float(g_back[(size_t(y) * g_backW + x) * 3 + k]) / 255.f;
    }
    for (int k = 0; k < 3; ++k) out[k] = sum[k] / 36.f;
}
float g_yaw = 0.f, g_pitch = 0.f, g_far = 0.6f;

// One pixel of the Original style. False: seen through.
bool Painted(const vm::Vtx& A, const vm::Vtx& B, const vm::Vtx& C, float qa, float qb, float qc, const std::vector<uint32_t>& tex, uint32_t tw, uint32_t th, float px, float py, uint8_t* o) {
    const float q = qa + qb + qc;
    qa /= q; qb /= q; qc /= q;
    const float u = qa * A.u + qb * B.u + qc * C.u, v = qa * A.v + qb * B.v + qc * C.v;
    const float fx = (u - std::floor(u)) * float(tw) - 0.5f + float(tw), fy = (v - std::floor(v)) * float(th) - 0.5f + float(th);
    const float tx = fx - std::floor(fx), ty = fy - std::floor(fy);
    float map[4] = {};
    for (int k = 0; k < 4; ++k) {
        const uint32_t t = tex[size_t((uint32_t(fy) + uint32_t(k >> 1)) % th) * tw + (uint32_t(fx) + uint32_t(k & 1)) % tw];
        const float w = ((k & 1) ? tx : 1 - tx) * ((k >> 1) ? ty : 1 - ty);
        map[0] += w * float((t >> 16) & 255) / 255.f; map[1] += w * float((t >> 8) & 255) / 255.f; map[2] += w * float(t & 255) / 255.f; map[3] += w * float(t >> 24) / 255.f;
    }
    if (map[3] < 0.4f) return false;
    float n[3], p[3], c[4];
    for (int k = 0; k < 3; ++k) { n[k] = qa * A.n[k] + qb * B.n[k] + qc * C.n[k]; p[k] = -(qa * A.p[k] + qb * B.p[k] + qc * C.p[k]); }
    for (int k = 0; k < 4; ++k) { const int s = k < 3 ? 16 - 8 * k : 24; c[k] = (qa * float((A.c >> s) & 255) + qb * float((B.c >> s) & 255) + qc * float((C.c >> s) & 255)) / 255.f; }
    const auto unit = [](float* a) { const float l = std::max(1e-6f, std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])); for (int k = 0; k < 3; ++k) a[k] /= l; };
    unit(n); unit(p);
    float sun[3] = { -.33f, .72f, -.61f }, hv[3];
    unit(sun);
    for (int k = 0; k < 3; ++k) hv[k] = p[k] + sun[k];
    unit(hv);
    const auto dot = [](const float* a, const float* b) { return std::max(0.f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2]); };
    const float up = n[1] * .5f + .5f, d = dot(n, sun), sp = 0.10f * std::pow(dot(n, hv), 14.f);
    float local[3], bounce[3], key[3];
    Room(px, py, local); Room(px, .84f, bounce); Room(.5f, .42f, key);
    constexpr float lo[3] = { .40f, .41f, .52f }, hi[3] = { .70f, .76f, .90f }, warm[3] = { .60f, .57f, .50f };
    float rgb[3];
    for (int k = 0; k < 3; ++k) {
        const float tint = .48f * local[k] + .32f * bounce[k] + .20f * key[k], light = std::clamp(.56f + tint * .86f, .58f, 1.22f), al = map[k] * 2.f * c[k];
        const float lit = al * (lo[k] + (hi[k] - lo[k]) * up + d * warm[k]) * light + sp * .42f * (.4f + .6f * tint);
        rgb[k] = lit * c[3] + al * 1.15f * (1.f - c[3]);
    }
    const float peak = std::max({ rgb[0], rgb[1], rgb[2] });
    for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(rgb[k] / (1.f + std::max(0.f, peak - .8f) * .82f), 0.f, 1.f) * 255.f + .5f);
    return true;
}

void Cell(Image& im, int ox, int oy, int W, int H, math::Gun gun, const vm::Anim& a, const vm::Look& look) {
    // A winter picture behind it: sky above, snow below, a crosshair in the middle.
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            uint8_t* o = &im.rgb[(size_t(oy + y) * im.w + ox + x) * 3];
            const float t = float(y) / float(H);
            if (!g_back.empty()) {   // v100: a level's picture behind it
                const uint8_t* b = &g_back[(size_t(y * g_backH / H) * g_backW + x * g_backW / W) * 3];
                for (int k = 0; k < 3; ++k) o[k] = b[k];
                continue;
            }
            static const bool allGround = std::getenv("SCIT_FX") && std::atoi(std::getenv("SCIT_FX")) == 3;   // v78: looking down
            if (t < (allGround ? 0.06f : 0.52f)) { o[0] = uint8_t(96 + 90 * t); o[1] = uint8_t(140 + 90 * t); o[2] = uint8_t(200 + 60 * t); }
            else if (std::getenv("SCIT_FLOOR")) { const float g = std::max(0.f, t - 0.52f); o[0] = uint8_t(58 - 20 * g); o[1] = uint8_t(52 - 18 * g); o[2] = uint8_t(50 - 16 * g); }   // v78: a dark floor (planks, rock)
            else { const float g = std::max(0.f, t - 0.52f); o[0] = uint8_t(236 - 40 * g); o[1] = uint8_t(240 - 36 * g); o[2] = uint8_t(248 - 20 * g); }
            if ((std::abs(x - W / 2) < 8 && y == H / 2) || (std::abs(y - H / 2) < 8 && x == W / 2)) { o[0] = o[1] = o[2] = 255; }
            if (x == 0 || y == 0) { o[0] = o[1] = o[2] = 40; }
        }
    vm::Drawn d;
    vm::Look lk = look;
    if (const char* e = std::getenv("SCIT_NOARMS")) lk.noArms = std::atoi(e) == 2 ? 2 : 1;
    vm::Build(gun, a, lk, d);
    if (const char* combo=std::getenv("SCIT_SWING")) {
        d={};
        const int step=std::clamp(std::atoi(combo),1,4);
        const auto camera=vm::Mul(vm::RotX(24.f),vm::Move(0,-3.2f,6.f));
        const float radius=step==4 ? 3.2f : 2.6f;
        vm::BuildFx(23+step,vm::Mul(camera,vm::Scale(radius,radius,radius)),.78f,d,0);
        vm::BuildFx(14,vm::Mul(vm::Move(-1.f,1.f,6.f),vm::Scale(.29f,.29f,.29f)),.15f,d);
        vm::BuildFx(19,vm::Mul(vm::Move(1.f,1.f,6.f),vm::Scale(.39f,.39f,.39f)),.35f,d);
        vm::Finish(d);
    } else if (const char* ms = std::getenv("SCIT_POUND_MS")) {
        d = {};
        const vm::M34 camera = vm::Mul(vm::RotX(25.f),vm::Move(0.f,-3.4f,0.f));
        const auto put = [&](math::V3 p,int mesh,float size,float age,float spin) {
            vm::BuildFx(mesh,vm::Mul(camera,vm::Mul(vm::Move(p.x,p.y,p.z),vm::Scale(size,size,size))),age,d,spin);
        };
        const int time = std::clamp(std::atoi(ms),0,1600);
        scit::gameplay::hazards::Models({{0.f,0.f,7.f},.006f*time,2,0.f},put);
        namespace snow = scit::gameplay::snow;
        snow::Pool pool;
        pool.Emit({0,0,7},snow::Event::Pound,0);
        pool.Emit({2.f,.55f,6.f},snow::Event::Defeat,0);
        pool.Visit(time,[&](scit::game::Vec3 p,int mesh,float size,float age,float spin){
            put({p.x,p.y,p.z},mesh,size,age,spin);
        });
        vm::Finish(d);
    } else if (std::getenv("SCIT_FX")) {   // v72: the things of a fight instead, in two rows (shooter.hpp Item::fx 1 .. 10)
        d.v.clear(); d.ix.clear(); d.batches.clear();
        static constexpr float kS[18] = { 0.15f, 0.12f, 0.16f, 0.17f, 0.17f, 0.26f, 0.20f, 0.20f, 0.26f, 0.13f, 0.20f, 0.16f, 0.17f, 0.17f, 0.20f, 0.20f, 0.14f, 0.20f };
        const bool more = std::atoi(std::getenv("SCIT_FX")) == 2;   // v77: 2 = the new ones (8, 11 .. 16), tilted so that what lies is seen
        static constexpr int kNew[8] = { 16, 15, 18, 8, 11, 13, 14, 17 };   // v78: the ground first, then what stands
        if (std::atoi(std::getenv("SCIT_FX")) != 3) for (int i = 0; i < (more ? 8 : 10); ++i) {
            const int kind = std::atoi(std::getenv("SCIT_FX")) == 4 ? 14+i : more ? kNew[i] : i + 1;
            const float x = more ? -0.9f + 0.6f * float(i % 4) : -0.92f + 0.46f * float(i % 5), y = more ? (i < 4 ? 0.28f : -0.32f) : i < 5 ? 0.24f : -0.26f;
            const float s = kind > 18 ? .12f : kS[kind - 1] * (more ? 1.25f : 1.f);
            const vm::M34 tilt = more ? vm::RotX(-24.f) : vm::M34{};
            vm::BuildFx(kind, vm::Mul(vm::Move(x, y, 2.4f), vm::Mul(tilt, vm::Scale(s, s, s))), a.time + 0.37f * float(i), d, 35.f);
        }
        if (std::atoi(std::getenv("SCIT_FX")) == 3) {   // v78: the marks of a fight as they lie and stand in a level, at their real sizes, seen from his eye
            d.v.clear(); d.ix.clear(); d.batches.clear();
            const vm::M34 cam = vm::Mul(vm::RotX(30.f), vm::Move(0.f, -3.4f, -1.5f));   // from above his head, the view 30 degrees down: what lies is seen
            const auto put = [&](int kind, float x, float y, float z, float size, float t, float turn = 0.f) {
                vm::BuildFx(kind, vm::Mul(cam, vm::Mul(vm::Move(x, y, z), vm::Scale(size, size, size))), t, d, turn);
            };
            const float t = a.time + 0.4f;
            // 1: where an icicle will fall: the rope, the shadow growing in it, the icicle on its way
            put(16, -4.2f, 0.04f, 7.5f, 1.6f, t, .7f); put(15, -4.2f, 0.06f, 7.5f, 1.6f * 0.6f, t);
            // 2: a burning patch
            put(18, -0.9f, 0.04f, 7.0f, 1.7f, t);
            for (int k = 0; k < 5; ++k) put(7, -0.9f + std::cos(1.26f * float(k)) * 1.2f, 0.f, 7.0f + std::sin(1.26f * float(k)) * 1.2f, 0.55f, t + float(k));
            for (int k = 0; k < 3; ++k) put(7, -0.9f + std::cos(2.1f * float(k) + 0.5f) * 0.5f, 0.f, 7.0f + std::sin(2.1f * float(k) + 0.5f) * 0.5f, 0.75f, t + 2.f * float(k));
            // 3: where a creature will come out of a warp, with the column of snow
            put(11, 2.6f, 0.05f, 7.0f, 1.6f, t); put(12, 2.6f, 0.5f, 7.0f, 0.8f, t);
            // 4: a small trap ring, as round what lies on the ground
            put(23, 5.0f, 0.04f, 7.5f, 0.75f, t); put(6, 5.0f, 0.f, 7.5f, 0.75f, 0.f);
            // 5: the wave of a slam, a part of its ring, coming at him
            for (int k = 0; k < 9; ++k) {
                const float ang = (-40.f + 10.f * float(k)) * math::kDeg, r = 5.f;
                put(8, 0.5f + std::sin(ang) * r, 0.05f, 9.5f - std::cos(ang) * r, 0.5f, t, 90.f - (-40.f + 10.f * float(k)) );
            }
            // 6: over creatures (grey balls stand in for them): parry it, get away, and the weak spot through the scope
            static constexpr float kX[3] = { -3.2f, 0.2f, 3.4f };
            for (int k = 0; k < 3; ++k) put(4, kX[k], 0.7f, 10.8f, 0.7f, 0.f);
            put(13, kX[0], 2.1f, 10.8f, 0.46f, t); put(14, kX[1], 2.1f, 10.8f, 0.42f, t); put(17, kX[2], 1.1f, 10.1f, 0.16f, t);
            vm::Finish(d);
        }
    }
    if (g_orbit) {   // for looking at a weapon from elsewhere: turned about its own middle and set in front of the eye
        float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
        for (const auto& b : d.batches)
            if (b.mat != scit::shooter::paint::kSanta && b.mat != scit::shooter::paint::kGlove && !b.glow)
                for (size_t i = b.first; i < b.first + b.count; ++i)
                    for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], d.v[d.ix[i]].p[k]); hi[k] = std::max(hi[k], d.v[d.ix[i]].p[k]); }
        const float cy = std::cos(g_yaw * math::kDeg), sy = std::sin(g_yaw * math::kDeg), cp = std::cos(g_pitch * math::kDeg), sp = std::sin(g_pitch * math::kDeg);
        const auto turn = [&](float* p) {
            const float x = p[0] * cy + p[2] * sy, z = -p[0] * sy + p[2] * cy;
            p[0] = x; const float y = p[1] * cp - z * sp; p[2] = p[1] * sp + z * cp; p[1] = y;
        };
        for (auto& v : d.v) {
            for (int k = 0; k < 3; ++k) v.p[k] -= (lo[k] + hi[k]) * 0.5f;
            turn(v.p); turn(v.n);
            v.p[2] += g_far;
        }
    }
    // The surfaces as the game's device gets them (paint.hpp), and Santa's own picture.
    static std::vector<uint32_t> tex[scit::shooter::paint::kMats];
    static uint32_t tw[scit::shooter::paint::kMats], th[scit::shooter::paint::kMats];
    if (tex[0].empty())
        for (int m = 0; m < scit::shooter::paint::kMats; ++m) {
            tw[m] = th[m] = scit::shooter::paint::kSize;
            if (m == scit::shooter::paint::kSanta) {
                uint32_t w = 0, h = 0;
                const std::vector<uint8_t>& px = scit::shooter::view::SantaPicture(w, h);
                tex[m].assign(size_t(std::max(1u, w)) * std::max(1u, h), 0xFF808080u);
                for (size_t i = 0; i < size_t(w) * h; ++i) tex[m][i] = 0xFF000000u | uint32_t(px[i * 4]) << 16 | uint32_t(px[i * 4 + 1]) << 8 | px[i * 4 + 2];
                tw[m] = std::max(1u, w); th[m] = std::max(1u, h);
            } else if (scit::shooter::art::Is(m)) {
                if (!scit::shooter::art::Pixels(m, tex[m], tw[m], th[m])) { tex[m].assign(1, 0xFF808080u); tw[m] = th[m] = 1; }
            } else scit::shooter::paint::Make(scit::shooter::paint::Mat(m), tex[m]);
        }
    std::vector<int> matOf(d.ix.size() / 3, 0);
    for (const auto& b : d.batches) for (size_t t = b.first / 3; t < (b.first + b.count) / 3; ++t) matOf[t] = b.mat;
    const float f = 1.f / std::tan(look.fovY * 0.5f * math::kDeg);
    const float L[3] = { -0.33f, 0.72f, -0.61f };   // toward the light: above, a little left, behind the eye
    std::vector<float> sx(d.v.size()), sy(d.v.size()), sz(d.v.size());
    for (size_t i = 0; i < d.v.size(); ++i) {
        const float* p = d.v[i].p;
        const float z = std::max(p[2], 0.001f);
        sx[i] = float(ox) + (0.5f + 0.5f * p[0] * f / z * float(H) / float(W)) * float(W);
        sy[i] = float(oy) + (0.5f - 0.5f * p[1] * f / z) * float(H);
        sz[i] = p[2];
    }
    static const bool noArms = std::getenv("SCIT_NOARMS") != nullptr;   // v64: the weapon alone, for a sheet of them
    for (size_t t = 0; t + 2 < d.ix.size(); t += 3) {
        const bool glow = t >= d.glowFrom;
        (void)noArms;
        const uint16_t ia = d.ix[t], ib = d.ix[t + 1], ic = d.ix[t + 2];
        if (sz[ia] < vm::kNear || sz[ib] < vm::kNear || sz[ic] < vm::kNear) continue;
        const float area = (sx[ib] - sx[ia]) * (sy[ic] - sy[ia]) - (sy[ib] - sy[ia]) * (sx[ic] - sx[ia]);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(ox, int(std::floor(std::min({ sx[ia], sx[ib], sx[ic] })))), x1 = std::min(ox + W - 1, int(std::ceil(std::max({ sx[ia], sx[ib], sx[ic] }))));
        const int y0 = std::max(oy, int(std::floor(std::min({ sy[ia], sy[ib], sy[ic] })))), y1 = std::min(oy + H - 1, int(std::ceil(std::max({ sy[ia], sy[ib], sy[ic] }))));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
                const float wb = ((fx - sx[ia]) * (sy[ic] - sy[ia]) - (fy - sy[ia]) * (sx[ic] - sx[ia])) / area;
                const float wc = ((sx[ib] - sx[ia]) * (fy - sy[ia]) - (sy[ib] - sy[ia]) * (fx - sx[ia])) / area, wa = 1 - wb - wc;
                if (wa < 0 || wb < 0 || wc < 0) continue;
                // Perspective-correct depth. Linear eye distance let the shaft
                // show through the long barrel even when the game hid it.
                const float z = 1.f / (wa / sz[ia] + wb / sz[ib] + wc / sz[ic]);
                float& zb = im.z[size_t(y) * im.w + x];
                if (z >= zb) continue;
                if (!glow && scit::shooter::art::Is(matOf[t/3])) {   // v100: as toy.hlsl does it
                    if (Painted(d.v[ia], d.v[ib], d.v[ic], wa / sz[ia], wb / sz[ib], wc / sz[ic], tex[matOf[t/3]], tw[matOf[t/3]], th[matOf[t/3]],
                                float(x - ox) / float(W), float(y - oy) / float(H), &im.rgb[(size_t(y) * im.w + x) * 3])) zb = z;
                    continue;
                }
                if (!glow && matOf[t/3]<scit::shooter::paint::kFrostMark) zb = z;   // what glows is added to the picture and hides nothing
                float n[3], c[3];
                for (int k = 0; k < 3; ++k) n[k] = wa * d.v[ia].n[k] + wb * d.v[ib].n[k] + wc * d.v[ic].n[k];
                const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                float lit = (n[0] * L[0] + n[1] * L[1] + n[2] * L[2]) / std::max(nl, 1e-6f);
                // Both sides of a triangle are drawn in the game too (the depth buffer sorts it out).
                lit = glow ? 1.f : 0.31f + 0.78f * std::max(0.f, lit);
                const uint32_t ca = d.v[ia].c, cb = d.v[ib].c, cc = d.v[ic].c;
                c[0] = wa * float((ca >> 16) & 255) + wb * float((cb >> 16) & 255) + wc * float((cc >> 16) & 255);
                c[1] = wa * float((ca >> 8) & 255) + wb * float((cb >> 8) & 255) + wc * float((cc >> 8) & 255);
                c[2] = wa * float(ca & 255) + wb * float(cb & 255) + wc * float(cc & 255);
                uint8_t* o = &im.rgb[(size_t(y) * im.w + x) * 3];
                float spec = 0.f;
                if (!glow) {
                    const int mat = matOf[t / 3];
                    // Right in depth: by 1/z.
                    const float qa = wa / sz[ia], qb = wb / sz[ib], qc = wc / sz[ic], q = qa + qb + qc;
                    const float u = (qa * d.v[ia].u + qb * d.v[ib].u + qc * d.v[ic].u) / q, v = (qa * d.v[ia].v + qb * d.v[ib].v + qc * d.v[ic].v) / q;
                    const uint32_t texel = tex[mat][size_t(int((v - std::floor(v)) * float(th[mat])) % int(th[mat])) * tw[mat] + size_t(int((u - std::floor(u)) * float(tw[mat])) % int(tw[mat]))];
                    if (mat>=scit::shooter::paint::kFrostMark) {
                        const float alpha=float(texel>>24)*float(ca>>24)/65025.f;
                        for(int j=0;j<3;++j) o[j]=uint8_t((1-alpha)*o[j]+alpha*float((texel>>(16-8*j))&255));
                        continue;
                    }
                    c[0] *= float((texel >> 16) & 255) / 127.5f; c[1] *= float((texel >> 8) & 255) / 127.5f; c[2] *= float(texel & 255) / 127.5f;
                    // The highlight: light and eye halfway.
                    const float px3[3] = { (fx - float(ox) - W * 0.5f) / (0.5f * f * float(H)) * z, -(fy - float(oy) - H * 0.5f) / (0.5f * f * float(H)) * z, z };
                    const float pl = std::sqrt(px3[0] * px3[0] + px3[1] * px3[1] + px3[2] * px3[2]);
                    float hv[3] = { L[0] - px3[0] / pl, L[1] - px3[1] / pl, L[2] - px3[2] / pl };
                    const float hl = std::sqrt(hv[0] * hv[0] + hv[1] * hv[1] + hv[2] * hv[2]);
                    const float nh = std::max(0.f, (n[0] * hv[0] + n[1] * hv[1] + n[2] * hv[2]) / (hl * std::max(nl, 1e-6f)));
                    const auto g = scit::shooter::paint::GlossOf(mat);
                    spec = g.strength > 0.f ? g.strength * std::pow(nh, g.power) * 255.f : 0.f;
                    // The cold light from behind on the left.
                    const float R[3] = { -0.75f, -0.25f, 0.6f };
                    const float rim = std::max(0.f, (n[0] * R[0] + n[1] * R[1] + n[2] * R[2]) / std::max(nl, 1e-6f));
                    c[0] *= 1.f + 0.16f * rim / lit; c[1] *= 1.f + 0.20f * rim / lit; c[2] *= 1.f + 0.28f * rim / lit;
                }
                for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(c[k] * lit + spec + (glow ? float(o[k]) : 0.f), 0.f, 255.f));
            }
    }
}
} // namespace

// scit_shooter_view bones <game dir>: Santa's skeleton as the arms are cut from it.
int Bones(const char* dirA) {
    namespace arms = scit::shooter::arms;
    std::wstring dir;
    for (const char* c = dirA; *c; ++c) dir += wchar_t(*c);
    std::string d, err;
    arms::Model m;
    if (!scit::menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", d) || !arms::Read(d, m, err)) { std::printf("can't read the model: %s\n", err.c_str()); return 1; }
    float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
    for (const auto& v : m.v) for (int a = 0; a < 3; ++a) { lo[a] = std::min(lo[a], v.p[a]); hi[a] = std::max(hi[a], v.p[a]); }
    std::printf("%zu vertices, %zu triangles, box (%.2f %.2f %.2f) .. (%.2f %.2f %.2f)\n", m.v.size(), m.ix.size() / 3, lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]);
    std::vector<int> own(m.bones.size());
    for (const auto& v : m.v) { int best = 0; for (int a = 1; a < 4; ++a) if (v.w[a] > v.w[best]) best = a; if (v.b[best] < own.size()) ++own[v.b[best]]; }
    for (size_t b = 0; b < m.bones.size(); ++b)
        std::printf("%3zu  parent %3d  (%6.3f %6.3f %6.3f)  %5d  %s\n", b, m.bones[b].parent, m.bones[b].at[0], m.bones[b].at[1], m.bones[b].at[2], own[b], m.bones[b].name.c_str());
    return 0;
}

// scit_shooter_view arm <out.bmp> [curl] [thumb] [ex ey ez]: the cut arms as the weapons get them, each from three sides
// (from behind: x right, y up; from its left: z right, y up; from above: x right, z up), on a grid of 2.5 cm, the palm's
// point marked. Top row the right arm, bottom row the left.
int ArmSheet(int argc, char** argv) {
    namespace arms = scit::shooter::arms;
    if (!scit::shooter::view::LoadArms()) { std::printf("no arms\n"); return 1; }
    uint32_t tw = 0, th = 0;
    const std::vector<uint8_t>& tex = scit::shooter::view::SantaPicture(tw, th);
    // The model again, to cut with other numbers.
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    std::string crf, err;
    arms::Model model;
    if (!scit::menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", crf) || !arms::Read(crf, model, err)) return 1;
    const int C = 420;
    Image im{ C * 3, C * 2, std::vector<uint8_t>(size_t(C) * 3 * C * 2 * 3, 235), std::vector<float>(size_t(C) * 3 * C * 2, 1e9f) };
    for (int side = 0; side < 2; ++side) {
        arms::Pose pose = side ? vm::LeftPose() : vm::RightPose();
        if (argc > 3) pose.curl = float(atof(argv[3]));
        if (argc > 4) pose.thumb = float(atof(argv[4]));
        if (argc > 7) for (int k = 0; k < 3; ++k) pose.elbow[k] = float(atof(argv[5 + k]));
        arms::Arm arm;
        std::string note;
        arms::Cut(model, side, pose, tex, tw, th, arm, note);
        std::printf("%s\n", note.c_str());
        for (int view = 0; view < 3; ++view) {
            const int ox = view * C, oy = side * C;
            const float scale = float(C) / 0.42f;   // 42 cm across
            const auto sx = [&](const float* p) { return float(ox) + C * 0.5f + (view == 1 ? p[2] : p[0]) * scale; };
            const auto sy = [&](const float* p) { return float(oy) + C * 0.5f - (view == 2 ? p[2] : p[1]) * scale; };
            const auto depth = [&](const float* p) { return view == 0 ? p[2] : view == 1 ? p[0] : -p[1]; };   // smaller = nearer the viewer
            for (int y = 0; y < C; ++y)
                for (int x = 0; x < C; ++x) {
                    const float mx = (float(x) - C * 0.5f) / scale, my = (float(y) - C * 0.5f) / scale;
                    const bool line = std::fabs(mx / 0.025f - std::round(mx / 0.025f)) < 0.02f || std::fabs(my / 0.025f - std::round(my / 0.025f)) < 0.02f;
                    const bool axis = std::fabs(mx) < 0.0006f || std::fabs(my) < 0.0006f;
                    uint8_t* o = &im.rgb[(size_t(oy + y) * im.w + ox + x) * 3];
                    o[0] = o[1] = o[2] = axis ? 90 : line ? 205 : 235;
                    if (x == 0 || y == 0) o[0] = o[1] = o[2] = 0;
                }
            for (size_t t = 0; t + 2 < arm.ix.size(); t += 3) {
                const arms::ArmVert &A = arm.v[arm.ix[t]], &B = arm.v[arm.ix[t + 1]], &Cc = arm.v[arm.ix[t + 2]];
                const float ax = sx(A.p), ay = sy(A.p), bx = sx(B.p), by = sy(B.p), cx = sx(Cc.p), cy = sy(Cc.p);
                const float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
                if (std::fabs(area) < 1e-6f) continue;
                for (int y = std::max(oy, int(std::min({ ay, by, cy }))); y <= std::min(oy + C - 1, int(std::max({ ay, by, cy })) + 1); ++y)
                    for (int x = std::max(ox, int(std::min({ ax, bx, cx }))); x <= std::min(ox + C - 1, int(std::max({ ax, bx, cx })) + 1); ++x) {
                        const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
                        const float wb = ((fx - ax) * (cy - ay) - (fy - ay) * (cx - ax)) / area, wc = ((bx - ax) * (fy - ay) - (by - ay) * (fx - ax)) / area, wa = 1 - wb - wc;
                        if (wa < 0 || wb < 0 || wc < 0) continue;
                        const float z = wa * depth(A.p) + wb * depth(B.p) + wc * depth(Cc.p);
                        float& zb = im.z[size_t(y) * im.w + x];
                        if (z >= zb) continue;
                        zb = z;
                        const float u = wa * A.u + wb * B.u + wc * Cc.u, v = wa * A.v + wb * B.v + wc * Cc.v;
                        const uint8_t* q = &tex[(size_t(int((v - std::floor(v)) * float(th)) % int(th)) * tw + size_t(int((u - std::floor(u)) * float(tw)) % int(tw))) * 4];
                        const float ny = wa * A.n[1] + wb * B.n[1] + wc * Cc.n[1], lit = 0.75f + 0.25f * ny;
                        uint8_t* o = &im.rgb[(size_t(y) * im.w + x) * 3];
                        for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(float(q[k]) * lit, 0.f, 255.f));
                    }
            }
            for (int k = -3; k <= 3; ++k) {   // the palm's point
                uint8_t* o = &im.rgb[(size_t(oy + C / 2 + k) * im.w + ox + C / 2) * 3];
                o[0] = 255; o[1] = 0; o[2] = 255;
                o = &im.rgb[(size_t(oy + C / 2) * im.w + ox + C / 2 + k) * 3];
                o[0] = 255; o[1] = 0; o[2] = 255;
            }
        }
    }
    WriteBmp(argv[2], im);
    return 0;
}

// v67: every sound of the mode as a .wav in a folder (to listen to), and whether this PC's sound device takes them.
// Nothing is played here.
static int Sounds(const char* dir) {
    namespace sfx = scit::shooter::sfx;
    namespace voice = scit::shooter::voice;
    const auto save = [&](const std::string& name, const std::vector<int16_t>& pcm, uint16_t ways, uint32_t rate) {
        int peak = 0; double sum = 0;
        for (int16_t v : pcm) { peak = std::max(peak, std::abs(int(v))); sum += double(v) * v; }
        std::ofstream f(std::string(dir) + "/" + name + ".wav", std::ios::binary);
        const uint32_t bytes = uint32_t(pcm.size() * 2);
        const auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
        const auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char*>(&v), 2); };
        f.write("RIFF", 4); u32(36 + bytes); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(ways); u32(rate); u32(rate * ways * 2); u16(uint16_t(ways * 2)); u16(16); f.write("data", 4); u32(bytes);
        f.write(reinterpret_cast<const char*>(pcm.data()), bytes);
        std::printf("%-16s %.2f s  peak %5d  rms %5.0f\n", name.c_str(), double(pcm.size()) / ways / rate, peak, std::sqrt(sum / std::max<size_t>(1, pcm.size())));
    };
    static const char* kName[int(sfx::Id::Count)] = { "break", "ammo", "weapon", "blast", "warp_out", "warp_in", "spine", "hurt", "parry" };
    for (int i = 0; i < int(sfx::Id::Count); ++i) save(kName[i], sfx::Make(sfx::Id(i)), 1, sfx::kRate);
    static const char* kSet[voice::kSets] = { "knife", "pistol", "smg", "rifle", "shotgun", "icicle", "bauble", "star", "hit" };
    for (int g = 0; g < voice::kSets; ++g)
        for (int s = 0; s < voice::kSlots; ++s)
            if (const auto pcm = voice::Make(g, s); !pcm.empty()) save(std::string(kSet[g]) + "_" + std::to_string(s), pcm, 2, voice::kStored);
    sfx::Prepare();
    std::printf("sound device: %s\n", sfx::Ready() ? "ready" : "NOT there");
    sfx::Shutdown();
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 2 && !strcmp(argv[1], "bones")) return Bones(argv[2]);
    if (argc > 2 && !strcmp(argv[1], "sounds")) return Sounds(argv[2]);
    if (argc > 2 && !strcmp(argv[1], "arm")) return ArmSheet(argc, argv);
    if (argc < 2) { std::printf("usage: scit_shooter_view <out.bmp> [gun 0..7] [centre|draw|acts]\n"); return 2; }
    if (const char* t = std::getenv("SCIT_TRY")) {   // "x,y,z,yaw,pitch,1,rx,ry,rz,lx,ly,lz"
        int i = 0;
        for (const char* p = t; *p && i < 32; ++i) { vm::Try(i, float(atof(p))); while (*p && *p != ',') ++p; if (*p) ++p; }
    }
    std::printf("Santa's own arms: %s\n", scit::shooter::view::LoadArms() ? "yes" : "no (the plain ones)");
    const math::Gun gun = math::Gun(argc > 2 ? std::clamp(atoi(argv[2]), 0, int(math::Gun::Count) - 1) : 1);
    vm::Look look;
    if (const char* lk = std::getenv("SCIT_LOOK")) vm::SetLook(atoi(lk));   // v64: 1: the second look
    if (const char* e = std::getenv("SCIT_BACK")) LoadBack(e);
    look.centre = argc > 3 && !strcmp(argv[3], "centre");
    if (const char* e = std::getenv("SCIT_VIEW")) {   // v65: the player's weapon view: lens, right, up, away (cm), left hand
        float v[5] = { 54.f, 0.f, 0.f, 0.f, 0.f };
        sscanf(e, "%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4]);
        look.fovY = v[0]; look.ofs[0] = v[1] * 0.01f; look.ofs[1] = v[2] * 0.01f; look.ofs[2] = v[3] * 0.01f; look.left = v[4] != 0.f;
    }
    vm::Anim a[6];
    a[1].shot = 0.02f;                                    // the flash
    a[2].shot = 0.06f; a[2].shots = 3;                    // the kick at its top
    a[3].bob = 1.2f; a[3].bobAmount = 1.f; a[3].swayX = 0.8f;   // running, turning right
    a[4].raise = 0.5f;                                    // coming up
    a[5].shot = 0.45f; a[5].shots = 5;                    // after a shot: smoke, the pump or the bolt being worked
    if (argc > 3 && !strcmp(argv[3], "draw")) {           // v61: coming up, in five steps, and looked over
        const float r[6] = { 0.15f, 0.35f, 0.55f, 0.75f, 0.92f, 1.f };
        for (int i = 0; i < 6; ++i) { a[i] = vm::Anim{}; a[i].raise = r[i]; }
    } else if (argc > 3 && !strcmp(argv[3], "inspect")) { // v64: looked over, in six steps
        const float r[6] = { 0.08f, 0.26f, 0.45f, 0.50f, 0.70f, 0.92f };
        for (int i = 0; i < 6; ++i) { a[i] = vm::Anim{}; a[i].inspect = r[i]; }
    } else if (argc > 3 && !strcmp(argv[3], "knife")) {   // v64: the knife's attacks
        for (int i = 0; i < 6; ++i) a[i] = vm::Anim{};
        a[0].shot = 0.05f; a[1].shot = 0.17f; a[2].shot = 0.10f; a[2].shots = 1; a[3].shot = 0.22f; a[3].shots = 1;
        a[4].shot = 0.14f; a[4].stab = true; a[5].shot = 0.30f; a[5].stab = true;
    } else if (argc > 3 && !strcmp(argv[3], "acts")) {    // v61: a hit taken, an empty click, the sack's three swings (met)
        for (int i = 0; i < 6; ++i) a[i] = vm::Anim{};
        a[0].hurt = 1.f; a[1].hurt = 0.5f; a[2].dry = 0.03f;
        for (int i = 3; i < 6; ++i) { a[i].shot = 0.20f; a[i].shots = unsigned(i - 3); a[i].struck = true; }
    }
    if (argc > 4 && !strcmp(argv[3], "strip")) {          // v65: one action in six steps: slash, back, stab, inspect, draw, reload, shot
        const char* w = argv[4];
        for (int i = 0; i < 6; ++i) {
            a[i] = vm::Anim{};
            float k = (float(i) + 0.5f) / 6.f;
            if (const char* rg = std::getenv("SCIT_RANGE")) { float r0 = 0.f, r1 = 1.f; if (sscanf(rg, "%f,%f", &r0, &r1) == 2) k = r0 + (r1 - r0) * float(i) / 5.f; }   // v67: a part of it
            if (!strcmp(w, "slash")) a[i].shot = 0.42f * k;
            else if (!strcmp(w, "back")) { a[i].shot = 0.42f * k; a[i].shots = 1; }
            else if (!strcmp(w, "stab")) { a[i].shot = 0.78f * k; a[i].stab = true; }
            else if (!strcmp(w, "inspect")) a[i].inspect = k;
            else if (!strcmp(w, "toss")) { a[i].flourish = 0.10f + 0.85f * k; a[i].trick = 1; }
            else if (!strcmp(w, "spin")) { a[i].flourish = 0.05f + 0.90f * k; a[i].trick = 2; }
            else if (!strcmp(w, "inspect2")) a[i].inspect = 0.5f + 0.45f * k;
            else if (!strcmp(w, "draw")) a[i].raise = k;
            else if (!strcmp(w, "reload")) a[i].reload = k;
            else if (!strcmp(w, "bolt")) a[i].shot = .30f + .60f*k;
            else if (!strcmp(w, "parry")) a[i].parry = k;
            else a[i].shot = 0.30f * k;
        }
    }
    if (argc > 3 && !strcmp(argv[3], "reload")) {         // v62: the clip being changed, in six steps
        const float r[6] = { 0.10f, 0.25f, 0.36f, 0.55f, 0.66f, 0.86f };
        for (int i = 0; i < 6; ++i) { a[i] = vm::Anim{}; a[i].reload = r[i]; }
    }
    if (argc > 6) { g_orbit = true; g_yaw = float(atof(argv[5])); g_pitch = float(atof(argv[6])); if (argc > 7) g_far = float(atof(argv[7])); }
    if (argc > 4 && !strcmp(argv[3], "big")) {            // one pose alone, at 1280 x 720; then: yaw pitch [distance]
        Image one{ 1280, 720, std::vector<uint8_t>(size_t(1280) * 720 * 3), std::vector<float>(size_t(1280) * 720, 1e9f) };
        Cell(one, 0, 0, 1280, 720, gun, a[std::clamp(atoi(argv[4]), 0, 5)], look);
        WriteBmp(argv[1], one);
        return 0;
    }
    const int W = 640, H = 360, cols = 3, rows = 2;
    Image im{ W * cols, H * rows, std::vector<uint8_t>(size_t(W * cols) * H * rows * 3), std::vector<float>(size_t(W * cols) * H * rows, 1e9f) };
    for (int i = 0; i < 6; ++i) Cell(im, (i % cols) * W, (i / cols) * H, W, H, gun, a[i], look);
    WriteBmp(argv[1], im);
    vm::Drawn d;
    vm::Build(gun, a[1], look, d);
    std::printf("%s: %zu corners, %zu triangles\n", math::Def(gun).name, d.v.size(), d.ix.size() / 3);
    return 0;
}
