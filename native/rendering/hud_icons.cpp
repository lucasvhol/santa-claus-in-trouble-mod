// See hud_icons.hpp.
#include "rendering/hud_icons.hpp"

#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/collectibles.hpp"
#include "gameplay/heroes.hpp"

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_set>

namespace scit::rendering::hud_icons {
namespace {

template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "icons", f, a...); }

IDirect3DBaseTexture9* g_sheet = nullptr;            // the game's (not held: only compared)
std::unordered_set<IDirect3DBaseTexture9*> g_other;  // looked at, not it
IDirect3DTexture9* g_copy[6]{};
bool g_tried[6]{};
int g_want = 0;                                      // 1 his head; 2 his vegetables or 4 his eggs; 3 and 5: with his head
std::string g_sample;                                // 16 blocks of the picture's row at y = 300, to know it by
D3DFORMAT g_format = D3DFMT_UNKNOWN;
bool g_sampleTried = false;
constexpr int kSampleX = 1024, kSampleY = 300, kSampleW = 64;

template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) memcpy(&v, d.data() + p, sizeof v); return v; }
size_t BlockBytes(D3DFORMAT f) { return f == D3DFMT_DXT1 ? 8 : 16; }

void Sample() {
    g_sampleTried = true;
    std::string d;
    if (!gameplay::heroes::ReadAsset("textures/ui/ui_main_dm_01.dds", d) || d.size() < 128 || At<uint32_t>(d, 16) != 2048) return;
    const auto f = D3DFORMAT(At<uint32_t>(d, 84));
    if (f != D3DFMT_DXT1 && f != D3DFMT_DXT3 && f != D3DFMT_DXT5) return;
    const size_t b = BlockBytes(f), at = 128 + (size_t(kSampleY / 4) * 512 + kSampleX / 4) * b;
    if (at + kSampleW / 4 * b > d.size()) return;
    g_format = f;
    g_sample = d.substr(at, kSampleW / 4 * b);
}

bool IsSheet(IDirect3DBaseTexture9* t) {
    if (t->GetType() != D3DRTYPE_TEXTURE) return false;
    auto* tex = static_cast<IDirect3DTexture9*>(t);
    D3DSURFACE_DESC s{};
    if (FAILED(tex->GetLevelDesc(0, &s)) || s.Width != 2048 || s.Height != 2048) return false;
    if (!g_sampleTried) Sample();
    if (g_sample.empty() || s.Format != g_format) return false;
    const RECT r{ kSampleX, kSampleY, kSampleX + kSampleW, kSampleY + 4 };
    D3DLOCKED_RECT l{};
    if (FAILED(tex->LockRect(0, &l, &r, D3DLOCK_READONLY | D3DLOCK_NO_DIRTY_UPDATE))) return false;
    const bool same = !memcmp(l.pBits, g_sample.data(), g_sample.size());
    tex->UnlockRect(0);
    return same;
}

IDirect3DTexture9* Load(IDirect3DDevice9* dev, int kind) {
    std::string d;
    if (!gameplay::heroes::ReadAsset("textures/ui/rr_ui_main_" + std::to_string(kind) + ".dds", d) || d.size() < 128) return nullptr;
    const UINT h = At<uint32_t>(d, 12), w = At<uint32_t>(d, 16), levels = std::max<UINT>(1, At<uint32_t>(d, 28));
    const auto f = D3DFORMAT(At<uint32_t>(d, 84));
    IDirect3DTexture9* t = nullptr;
    if ((f != D3DFMT_DXT1 && f != D3DFMT_DXT5) || FAILED(dev->CreateTexture(w, h, levels, 0, f, D3DPOOL_MANAGED, &t, nullptr))) return nullptr;
    size_t at = 128;
    for (UINT i = 0; i < levels; ++i) {
        const UINT bw = (std::max(1u, w >> i) + 3) / 4, bh = (std::max(1u, h >> i) + 3) / 4;
        const size_t row = bw * BlockBytes(f);
        D3DLOCKED_RECT l{};
        if (at + row * bh > d.size() || FAILED(t->LockRect(i, &l, nullptr, 0))) { t->Release(); return nullptr; }
        for (UINT y = 0; y < bh; ++y, at += row) memcpy(static_cast<uint8_t*>(l.pBits) + size_t(y) * l.Pitch, d.data() + at, row);
        t->UnlockRect(i);
    }
    return t;
}

} // namespace

void OnFrame() {
    using namespace gameplay;
    g_want = !game::LevelShown() ? 0 : (heroes::Playing() >= heroes::kRosso ? 1 : 0) | (collectibles::Now() == collectibles::kVegetables ? 2 : collectibles::Now() == collectibles::kEggs ? 4 : 0);
}

IDirect3DBaseTexture9* For(IDirect3DDevice9* dev, IDirect3DBaseTexture9* asked) {
    if (!asked) return asked;
    if (asked != g_sheet) {
        if (g_sheet || g_other.count(asked)) return asked;
        if (!IsSheet(asked)) { g_other.insert(asked); return asked; }
        g_sheet = asked;
        g_other.clear();
        Log("the game's interface picture is known");
    }
    if (!g_want) return asked;
    if (!g_tried[g_want]) {
        g_tried[g_want] = true;
        g_copy[g_want] = Load(dev, g_want);
        Log(g_copy[g_want] ? "Rosso's icons are on the counters (%d)" : "Rosso's icons are missing (%d): the game's stay", g_want);
    }
    if (!g_copy[g_want] && g_want > 3) {   // imported before there were eggs: the vegetables, as then
        g_want -= 2;
        return For(dev, asked);
    }
    return g_copy[g_want] ? g_copy[g_want] : asked;
}

void Release() {
    for (auto*& t : g_copy) if (t) { t->Release(); t = nullptr; }
    for (bool& b : g_tried) b = false;
    g_sheet = nullptr;
    g_other.clear();
}

} // namespace scit::rendering::hud_icons
