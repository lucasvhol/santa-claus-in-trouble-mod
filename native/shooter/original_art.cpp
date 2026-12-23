#include "shooter/original_art.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>

#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"

namespace scit::shooter::art {
namespace {

struct Surface { char name[16]; char picture[32]; float rect[4]; uint32_t own; };   // own: 1 painted here, 2 the game's with what is see-through in it (v109)
static_assert(sizeof(Surface) == 68);
struct Index { std::vector<Surface> list; std::vector<const unsigned char*> px; baked::Reader models{ nullptr, 0 }; };
constexpr size_t kOwnBytes = size_t(paint::kSize) * paint::kSize * 4;

const Index& Get() {
    static const Index index = [] {
        Index ix;
        auto r = baked::resource(kResource);
        char magic[4];
        uint32_t count = 0;
        if (!r.p || !r.read(magic, 4) || std::memcmp(magic, "SCW1", 4) || !r.read(&count) || count > uint32_t(paint::kArtCount)) return Index{};
        for (uint32_t i = 0; i < count; ++i) {
            Surface s{};
            if (!r.read(&s)) return Index{};
            s.name[15] = s.picture[31] = 0;
            ix.list.push_back(s);
            ix.px.push_back(s.own == 1 ? r.p : nullptr);
            if (s.own != 1) continue;
            if (r.left < kOwnBytes) return Index{};
            r.p += kOwnBytes; r.left -= kOwnBytes;
        }
        if (!r.read(&count) || count != uint32_t(kModels)) return Index{};
        ix.models = r;
        return ix;
    }();
    return index;
}

} // namespace
std::wstring GameDir() {   // beside the game, or a tool in the mod's build folder
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring p(exe);
    for (int up = 0; up < 4; ++up) {
        const size_t cut = p.find_last_of(L"\\/");
        if (cut == std::wstring::npos) break;
        p = p.substr(0, cut);
        if (GetFileAttributesW((p + L"\\data_textures_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    wchar_t here[MAX_PATH] = {};
    GetCurrentDirectoryW(MAX_PATH, here);
    return GetFileAttributesW((std::wstring(here) + L"\\data_textures_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES ? std::wstring(here) : std::wstring();
}

namespace {
// The panel is never seen larger than about 500 pixels: pictures over 1024 are read from their first smaller copy, which
// takes a quarter of the time and memory.
void Smaller(std::string& dds) {
    uint32_t h = 0, w = 0, mips = 0;
    if (dds.size() < 128) return;
    std::memcpy(&h, dds.data() + 12, 4); std::memcpy(&w, dds.data() + 16, 4); std::memcpy(&mips, dds.data() + 28, 4);
    if (w <= 1024 || h <= 1024 || mips < 2 || std::memcmp(dds.data() + 84, "DXT", 3)) return;
    const size_t top = size_t((w + 3) / 4) * ((h + 3) / 4) * (dds[87] == '1' ? 8 : 16);
    if (dds.size() < 128 + top + top / 4) return;
    dds.erase(128, top);
    w /= 2; h /= 2; --mips;
    std::memcpy(dds.data() + 12, &h, 4); std::memcpy(dds.data() + 16, &w, 4); std::memcpy(dds.data() + 28, &mips, 4);
}

struct Cut { std::vector<uint32_t> px; uint32_t w = 0, h = 0; };
std::mutex g_lock;
std::map<int, Cut> g_cuts;      // read, not yet given away
std::vector<bool> g_done;       // tried

// All the panels of one picture at once: it is unpacked only once.
void Read(const Index& ix, const char* picture) {
    std::string dds;
    std::vector<uint8_t> rgba;
    uint32_t w = 0, h = 0;
    const std::wstring dir = GameDir();
    const bool ok = !dir.empty() && menu::PakReadFile(dir + L"\\data_textures_win32.pak", std::string("textures/") + picture + ".dds", dds) &&
                    (Smaller(dds), overlay::skin::DecodeDds(dds, rgba, w, h)) && w && h;
    for (size_t i = 0; i < ix.list.size(); ++i) {
        const Surface& s = ix.list[i];
        if (s.own == 1 || std::strcmp(s.picture, picture)) continue;
        g_done[i] = true;
        if (!ok) continue;
        const float x0 = s.rect[0] * float(w), y0 = s.rect[1] * float(h), rw = (s.rect[2] - s.rect[0]) * float(w), rh = (s.rect[3] - s.rect[1]) * float(h);
        const auto side = [](float v) { uint32_t n = 32; while (n < 512 && float(n) * 1.3f < v) n *= 2; return n; };
        Cut c;
        c.w = side(rw); c.h = side(rh);
        c.px.resize(size_t(c.w) * c.h);
        for (uint32_t y = 0; y < c.h; ++y)
            for (uint32_t x = 0; x < c.w; ++x) {
                // The mean of the picture's pixels under this one.
                const int xa = int(x0 + rw * float(x) / float(c.w)), xb = std::max(xa + 1, int(x0 + rw * float(x + 1) / float(c.w)));
                const int ya = int(y0 + rh * float(y) / float(c.h)), yb = std::max(ya + 1, int(y0 + rh * float(y + 1) / float(c.h)));
                uint32_t sum[3] = {}, seen = 0, all = 0;
                for (int yy = ya; yy < yb; ++yy)
                    for (int xx = xa; xx < xb; ++xx) {
                        const uint8_t* p = &rgba[(size_t(std::clamp(yy, 0, int(h) - 1)) * w + size_t(std::clamp(xx, 0, int(w) - 1))) * 4];
                        const uint32_t w1 = s.own == 2 ? p[3] : 1u;   // what is not seen has no colour to give
                        for (int k = 0; k < 3; ++k) sum[k] += p[k] * w1;
                        seen += w1; ++all;
                    }
                const uint32_t n = std::max(1u, seen), alpha = s.own == 2 ? seen / all : 255u;
                c.px[size_t(y) * c.w + x] = alpha << 24 | (sum[0] / n) << 16 | (sum[1] / n) << 8 | (sum[2] / n);
            }
        g_cuts[int(i)] = std::move(c);
    }
}

} // namespace

int Count() { return int(Get().list.size()); }
int Find(const char* name) {
    const auto& list = Get().list;
    for (size_t i = 0; i < list.size(); ++i) if (!std::strcmp(list[i].name, name)) return paint::kArt + int(i);
    return -1;
}

namespace {
bool Cut(int mat, std::vector<uint32_t>& px, uint32_t& w, uint32_t& h) {
    const Index& ix = Get();
    const int i = mat - paint::kArt;
    if (i < 0 || i >= int(ix.list.size())) return false;
    if (ix.list[size_t(i)].own == 1) {
        w = h = paint::kSize;
        px.resize(kOwnBytes / 4);
        std::memcpy(px.data(), ix.px[size_t(i)], kOwnBytes);
        return true;
    }
    const std::lock_guard<std::mutex> hold(g_lock);
    g_done.resize(ix.list.size(), false);
    auto it = g_cuts.find(i);
    if (it == g_cuts.end()) {   // not read yet, or given away before (the device was made anew)
        Read(ix, ix.list[size_t(i)].picture);
        it = g_cuts.find(i);
        if (it == g_cuts.end()) return false;
    }
    w = it->second.w; h = it->second.h;
    px = std::move(it->second.px);
    g_cuts.erase(it);
    return true;
}
}
bool Pixels(int mat, std::vector<uint32_t>& px, uint32_t& w, uint32_t& h) {
    if (!Cut(mat, px, w, h)) return false;
    if (mat != kFelt || px.empty()) return true;
    // v104: his gloves: only the cloth's light and dark is kept, at kFeltMean on the whole; the colour comes with the
    // corners (view_mesh.cpp), so that it can be chosen.
    const auto light = [](uint32_t c) { return 0.30f * float((c >> 16) & 255) + 0.59f * float((c >> 8) & 255) + 0.11f * float(c & 255); };
    double sum = 0.0;
    for (uint32_t c : px) sum += light(c);
    const float scale = kFeltMean * 255.f / std::max(1.f, float(sum / double(px.size())));
    for (uint32_t& c : px) { const uint32_t v = uint32_t(std::clamp(light(c) * scale, 0.f, 255.f)); c = (c & 0xFF000000u) | v << 16 | v << 8 | v; }
    return true;
}

void Prepare() {
    const Index& ix = Get();
    for (size_t i = 0; i < ix.list.size(); ++i) {
        if (ix.list[i].own == 1) continue;
        const std::lock_guard<std::mutex> hold(g_lock);   // let go between pictures: who draws waits for one at the most
        g_done.resize(ix.list.size(), false);
        if (!g_done[i]) Read(ix, ix.list[i].picture);
    }
}

bool ModelAt(int i, baked::Reader& out) {
    baked::Reader r = Get().models;
    if (!r.p || i < 0 || i >= kModels) return false;
    for (int m = 0; m < i; ++m) {
        uint32_t parts = 0;
        if (!r.read(&parts) || parts > 128) return false;
        for (uint32_t p = 0; p < parts; ++p) {
            int32_t head[2];
            if (!r.read(head, 2)) return false;
            for (const size_t each : { size_t(36), size_t(2) }) {
                uint32_t n = 0;
                if (!r.read(&n) || n > r.left / each) return false;
                r.p += n * each; r.left -= n * each;
            }
        }
    }
    out = r;
    return true;
}

} // namespace scit::shooter::art
