#include "overlay/game_skin.hpp"
#include "overlay/game_font.hpp"
#include "overlay/hud_art.hpp"

#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "menu/menu_files.hpp"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>

namespace scit::overlay::skin {
namespace {

struct Rect16 { short x0, y0, x1, y1; };   // atlas pixels; x0 > x1 / y0 > y1 = mirrored
// interface.cui sprite table (id -> rect), texture ui_main_dm_01 (2048x2048).
const Rect16 kSprites[] = {
    {0, 0, 0, 0},
    {966, 210, 1166, 488},  {902, 554, 1076, 734},  {888, 746, 1078, 884},  {886, 894, 1100, 1062},
    {204, 417, 244, 457},   {204, 220, 384, 374},   {0, 0, 2048, 200},      {0, 1200, 2048, 1400},
    {0, 200, 188, 1200},    {1860, 200, 2048, 1200}, {384, 220, 200, 374},  {446, 212, 954, 532},
    {0, 0, 640, 200},       {1408, 0, 2048, 200},   {0, 1200, 640, 1400},   {1408, 1200, 2048, 1400},
    {1408, 200, 1502, 374}, {1408, 374, 1474, 534}, {194, 478, 424, 584},   {864, 1188, 438, 556},
    {438, 1188, 864, 556},  {884, 1056, 1022, 1192}, {0, 200, 188, 466},    {1860, 200, 2048, 466},
    {1860, 934, 2048, 1200}, {0, 934, 188, 1200},   {194, 587, 350, 701},   {1206, 202, 1396, 412},
    {1116, 588, 1582, 926}, {0, 1538, 1392, 2048},  {438, 1188, 864, 888},  {1728, 1091, 1856, 1195},
    {1529, 1112, 1722, 1183}, {189, 714, 307, 854}, {864, 1188, 438, 888},  {864, 888, 438, 1188},
    {1400, 18, 1682, 38},
    {1380, 1420, 1554, 1600}, {1580, 1420, 1770, 1558}, {1796, 1420, 2010, 1588},
    {1404, 1700, 2044, 1940},
    {1404, 1946, 1500, 2042}, {1510, 1946, 1606, 2042}, {1616, 1946, 1712, 2042},
};
constexpr int kNumSprites = int(sizeof kSprites / sizeof kSprites[0]);

std::atomic<bool> g_vegetables{ false }, g_title{ false }, g_eggs{ false };
std::atomic<int> g_state{ 0 };   // 0 idle, 1 loading, 2 loaded, 3 failed
Image g_image;

void Rgb565(uint16_t c, uint8_t o[4]) {
    o[0] = uint8_t(((c >> 11) & 31) * 255 / 31);
    o[1] = uint8_t(((c >> 5) & 63) * 255 / 63);
    o[2] = uint8_t((c & 31) * 255 / 31);
    o[3] = 255;
}

// The importer's copy of the atlas has them where the presents are; they move to where this one is empty.
void AddVegetables(const std::wstring& dir, std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    std::ifstream f(dir + L"\\bin_win32\\textures\\ui\\rr_ui_main_2.dds", std::ios::binary);
    const std::string dds{ std::istreambuf_iterator<char>(f), {} };
    std::vector<uint8_t> from;
    uint32_t fw = 0, fh = 0;
    if (w != 2048 || h != 2048 || !DecodeDds(dds, from, fw, fh) || fw != w || fh != h) return;
    for (int i = 0; i < 3; ++i) {
        const Rect16 &a = kSprites[kPresentPurple + i], &b = kSprites[kCarrot + i];
        for (int y = 0; y < a.y1 - a.y0; ++y) memcpy(&rgba[(size_t(b.y0 + y) * w + b.x0) * 4], &from[(size_t(a.y0 + y) * w + a.x0) * 4], size_t(a.x1 - a.x0) * 4);
    }
    g_vegetables = true;
}

// A part of one picture into a place of another, by the mean of what each pixel covers.
void Shrink(const std::vector<uint8_t>& from, uint32_t fw, uint32_t ax, uint32_t ay, uint32_t aw, uint32_t ah, std::vector<uint8_t>& rgba, uint32_t w, const Rect16& r) {
    const int tw = r.x1 - r.x0, th = r.y1 - r.y0;
    for (int y = 0; y < th; ++y) for (int x = 0; x < tw; ++x) {
        const uint32_t x0 = ax + uint32_t(x) * aw / uint32_t(tw), x1 = std::max(x0 + 1, ax + uint32_t(x + 1) * aw / uint32_t(tw)), y0 = ay + uint32_t(y) * ah / uint32_t(th), y1 = std::max(y0 + 1, ay + uint32_t(y + 1) * ah / uint32_t(th));
        uint32_t sum[4]{}, n = 0;
        for (uint32_t v = y0; v < y1; ++v) for (uint32_t u = x0; u < x1; ++u, ++n) {
            const uint8_t* p = &from[(size_t(v) * fw + u) * 4];
            for (int c = 0; c < 3; ++c) sum[c] += uint32_t(p[c]) * p[3];
            sum[3] += p[3];
        }
        uint8_t* o = &rgba[(size_t(r.y0 + y) * w + size_t(r.x0 + x)) * 4];
        for (int c = 0; c < 3; ++c) o[c] = uint8_t(sum[3] ? sum[c] / sum[3] : 0);
        o[3] = uint8_t(sum[3] / n);
    }
}

// His Easter eggs, from their copy of the atlas: smaller, in the last free corner.
void AddEggs(const std::wstring& dir, std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    std::ifstream f(dir + L"\\bin_win32\\textures\\ui\\rr_ui_main_4.dds", std::ios::binary);
    const std::string dds{ std::istreambuf_iterator<char>(f), {} };
    std::vector<uint8_t> from;
    uint32_t fw = 0, fh = 0;
    if (w != 2048 || h != 2048 || !DecodeDds(dds, from, fw, fh) || fw != w || fh != h) return;
    for (int i = 0; i < 3; ++i) {   // a square round the middle of the present's place
        const Rect16& a = kSprites[kPresentPurple + i];
        const uint32_t side = uint32_t(std::min(a.x1 - a.x0, a.y1 - a.y0));
        Shrink(from, fw, uint32_t(a.x0 + a.x1) / 2 - side / 2, uint32_t(a.y0 + a.y1) / 2 - side / 2, side, side, rgba, w, kSprites[kEggs + i]);
    }
    g_eggs = true;
}

// The title of Rosso's own game (the importer's too) goes beside the HD game's title at the bottom of the atlas, empty there.
void AddTitle(const std::wstring& dir, std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    std::ifstream f(dir + L"\\bin_win32\\textures\\ui\\rr_title.dds", std::ios::binary);
    const std::string dds{ std::istreambuf_iterator<char>(f), {} };
    std::vector<uint8_t> from;
    uint32_t fw = 0, fh = 0;
    if (w != 2048 || h != 2048 || !DecodeDds(dds, from, fw, fh) || fw < 64 || fh < 24) return;
    Shrink(from, fw, 0, 0, fw, fh, rgba, w, kSprites[kRossoTitle]);
    g_title = true;
}

void LoadThread(std::wstring gameDir) {
    auto& log = diagnostics::Logger::Instance();
    const double t0 = double(GetTickCount64());
    std::string dds;
    std::vector<uint8_t> rgba;
    uint32_t w = 0, h = 0;
    // The game folder holds the pak; the developer harness runs a few folders below it.
    std::wstring pak = gameDir + L"\\data_textures_win32.pak";
    for (std::wstring dir = gameDir; GetFileAttributesW(pak.c_str()) == INVALID_FILE_ATTRIBUTES;) {
        const size_t sl = dir.find_last_of(L"\\/");
        if (sl == std::wstring::npos) break;
        dir.resize(sl);
        pak = dir + L"\\data_textures_win32.pak";
    }
    // The game's menu font first: the renderer takes it together with the atlas once the atlas is ready.
    gamefont::Load(pak.substr(0, pak.find_last_of(L"\\/")) + L"\\data_win32.pak", pak);
    if (!menu::PakReadFile(pak, "textures/ui/ui_main_dm_01.dds", dds)) {
        log.Log(diagnostics::LogLevel::Warn, "skin", "ui_main_dm_01.dds not found in data_textures_win32.pak; plain style");
        g_state = 3;
        return;
    }
    if (!DecodeDds(dds, rgba, w, h)) {
        log.Log(diagnostics::LogLevel::Warn, "skin", "ui_main_dm_01.dds has an unsupported format; plain style");
        g_state = 3;
        return;
    }
    if (!hudart::Build(rgba, w, h)) log.Log(diagnostics::LogLevel::Warn, "skin", "no art for the counters; the plain ones stay");
    if (core::kDefinitive) { AddVegetables(pak.substr(0, pak.find_last_of(L"\\/")), rgba, w, h); AddEggs(pak.substr(0, pak.find_last_of(L"\\/")), rgba, w, h); AddTitle(pak.substr(0, pak.find_last_of(L"\\/")), rgba, w, h); }
    g_image = BuildMips(rgba, w, h);
    log.Log(diagnostics::LogLevel::Info, "skin", "game menu atlas decoded (%ux%u, %zu levels, %.0f ms)", w, h,
            g_image.levels.size(), double(GetTickCount64()) - t0);
    g_state = 2;
}

} // namespace

bool HaveVegetables() { return g_vegetables; }
bool HaveEggs() { return g_eggs; }
bool HaveRossoTitle() { return g_title; }

bool SpriteUv(int id, UvRect& out) {
    if (id <= 0 || id >= kNumSprites) return false;
    const Rect16& r = kSprites[id];
    out = AtlasUv(r.x0, r.y0, r.x1, r.y1);
    return true;
}

UvRect AtlasUv(float x0, float y0, float x1, float y1) {
    return { x0 / kAtlasSize, y0 / kAtlasSize, x1 / kAtlasSize, y1 / kAtlasSize, std::fabs(x1 - x0), std::fabs(y1 - y0) };
}

bool DecodeDds(const std::string& d, std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h) {
    if (d.size() < 128 || memcmp(d.data(), "DDS ", 4) != 0) return false;
    uint32_t hd[31];
    memcpy(hd, d.data() + 4, sizeof hd);
    h = hd[2];
    w = hd[3];
    const uint32_t pfFlags = hd[19], fourcc = hd[20], bpp = hd[21];
    if (!w || !h || w > 4096 || h > 4096) return false;
    rgba.assign(size_t(w) * h * 4, 0);
    const uint8_t* s = reinterpret_cast<const uint8_t*>(d.data()) + 128;
    const uint8_t* end = reinterpret_cast<const uint8_t*>(d.data()) + d.size();
    if (pfFlags & 4) {
        const int kind = !memcmp(&fourcc, "DXT1", 4) ? 1 : !memcmp(&fourcc, "DXT3", 4) ? 3 : !memcmp(&fourcc, "DXT5", 4) ? 5 : 0;
        if (!kind) return false;
        const size_t blockBytes = kind == 1 ? 8 : 16;
        if (size_t(end - s) < size_t((w + 3) / 4) * ((h + 3) / 4) * blockBytes) return false;
        for (uint32_t by = 0; by < (h + 3) / 4; ++by) {
            for (uint32_t bx = 0; bx < (w + 3) / 4; ++bx, s += blockBytes) {
                const uint8_t* cb = kind == 1 ? s : s + 8;
                uint8_t p[4][4];
                const uint16_t c0 = uint16_t(cb[0] | cb[1] << 8), c1 = uint16_t(cb[2] | cb[3] << 8);
                Rgb565(c0, p[0]);
                Rgb565(c1, p[1]);
                const bool four = c0 > c1 || kind != 1;
                for (int i = 0; i < 3; ++i) {
                    p[2][i] = four ? uint8_t((2 * p[0][i] + p[1][i]) / 3) : uint8_t((p[0][i] + p[1][i]) / 2);
                    p[3][i] = four ? uint8_t((p[0][i] + 2 * p[1][i]) / 3) : 0;
                }
                p[2][3] = 255;
                p[3][3] = four ? 255 : 0;
                const uint32_t idx = uint32_t(cb[4]) | uint32_t(cb[5]) << 8 | uint32_t(cb[6]) << 16 | uint32_t(cb[7]) << 24;
                uint8_t a[8] = {};
                uint64_t abits = 0;
                if (kind == 5) {
                    a[0] = s[0];
                    a[1] = s[1];
                    if (a[0] > a[1]) {
                        for (int i = 1; i < 7; ++i) a[i + 1] = uint8_t(((7 - i) * a[0] + i * a[1]) / 7);
                    } else {
                        for (int i = 1; i < 5; ++i) a[i + 1] = uint8_t(((5 - i) * a[0] + i * a[1]) / 5);
                        a[6] = 0;
                        a[7] = 255;
                    }
                    for (int i = 0; i < 6; ++i) abits |= uint64_t(s[2 + i]) << (8 * i);
                }
                for (int i = 0; i < 16; ++i) {
                    const uint32_t x = bx * 4 + i % 4, y = by * 4 + i / 4;
                    if (x >= w || y >= h) continue;
                    uint8_t* o = &rgba[(size_t(y) * w + x) * 4];
                    memcpy(o, p[(idx >> (2 * i)) & 3], 4);
                    if (kind == 3) o[3] = uint8_t(((s[i / 2] >> (4 * (i & 1))) & 15) * 17);
                    if (kind == 5) o[3] = a[(abits >> (3 * i)) & 7];
                }
            }
        }
        return true;
    }
    if (bpp != 32 || size_t(end - s) < size_t(w) * h * 4) return false;
    const uint32_t mr = hd[22], mg = hd[23], mb = hd[24], ma = hd[25];
    auto ch = [](uint32_t v, uint32_t m) -> uint8_t {
        if (!m) return 255;
        int sh = 0;
        while (!((m >> sh) & 1)) ++sh;
        return uint8_t(((v & m) >> sh) * 255 / (m >> sh));
    };
    for (size_t i = 0; i < size_t(w) * h; ++i) {
        uint32_t v;
        memcpy(&v, s + i * 4, 4);
        rgba[i * 4] = ch(v, mr);
        rgba[i * 4 + 1] = ch(v, mg);
        rgba[i * 4 + 2] = ch(v, mb);
        rgba[i * 4 + 3] = (pfFlags & 1) ? ch(v, ma) : 255;
    }
    return true;
}

Image BuildMips(const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    Image img;
    img.w = w;
    img.h = h;
    std::vector<uint8_t> cur = rgba, next;
    while (true) {
        std::vector<uint8_t> bgra(cur.size());
        for (size_t i = 0; i < cur.size(); i += 4) {
            bgra[i] = cur[i + 2];
            bgra[i + 1] = cur[i + 1];
            bgra[i + 2] = cur[i];
            bgra[i + 3] = cur[i + 3];
        }
        img.levels.push_back(std::move(bgra));
        if (w == 1 && h == 1) break;
        const uint32_t nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
        next.assign(size_t(nw) * nh * 4, 0);
        for (uint32_t y = 0; y < nh; ++y) {
            for (uint32_t x = 0; x < nw; ++x) {
                uint32_t sum[4] = {}, aw = 0;
                for (uint32_t dy = 0; dy < 2; ++dy) {
                    for (uint32_t dx = 0; dx < 2; ++dx) {
                        const uint32_t sx = x * 2 + dx < w ? x * 2 + dx : w - 1, sy = y * 2 + dy < h ? y * 2 + dy : h - 1;
                        const uint8_t* p = &cur[(size_t(sy) * w + sx) * 4];
                        for (int c = 0; c < 3; ++c) sum[c] += p[c] * (p[3] + 1u);
                        aw += p[3] + 1u;
                        sum[3] += p[3];
                    }
                }
                uint8_t* o = &next[(size_t(y) * nw + x) * 4];
                for (int c = 0; c < 3; ++c) o[c] = uint8_t(sum[c] / aw);
                o[3] = uint8_t(sum[3] / 4);
            }
        }
        cur.swap(next);
        w = nw;
        h = nh;
    }
    return img;
}

void StartLoad(const std::wstring& game_dir) {
    int expected = 0;
    if (!g_state.compare_exchange_strong(expected, 1)) return;
    std::thread(LoadThread, game_dir).detach();
}

const Image* Loaded() { return g_state.load() == 2 && !g_image.levels.empty() ? &g_image : nullptr; }
bool Failed() { return g_state.load() == 3; }
void ReleaseCpuCopy() {
    if (g_state.load() != 2) return;
    g_image.levels.clear();
    g_image.levels.shrink_to_fit();
}

} // namespace scit::overlay::skin
