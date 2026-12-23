// See suit.hpp.
#include "rendering/suit.hpp"
#include "rendering/tailoring.hpp"

#include "anim/santa_skin.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace scit::rendering::suit {
namespace {

constexpr int kRainbowSteps = 18;
constexpr double kRainbowStepSec = 0.9;      // a full turn in about 16 s
constexpr float kHue[kColours] = { 0.f, 120.f, 222.f, 44.f, 0.f };

// One load at a time: the thread owns g_images while g_state is 1; the render thread when it is 2.
std::atomic<int> g_state{ 0 };               // 0 idle, 1 loading, 2 decoded, -1 failed (no more tries)
int g_loading = 0;                           // the colour being loaded
std::vector<overlay::skin::Image> g_images;
std::vector<IDirect3DTexture9*> g_tex;       // the colour in use (rainbow: its steps)
int g_have = 0;                              // the colour g_tex holds
int g_want = 0;
IDirect3DBaseTexture9* g_saved = nullptr;    // the game's texture while ours is set
DWORD g_stage = 0;

void Log(const char* what, int colour) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "suit", what, colour);
}

// Cached on the worker thread so subsequent colour switches skip disk I/O, DDS decoding, and flood-fill masking.
struct SuitCache {
    bool tried = false, ok = false;
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> source, finished;
    anim::skin::SuitMask sourceMask, finishedMask;
    std::vector<uint8_t> source512, finished512;
    uint32_t w512 = 0, h512 = 0;
    anim::skin::SuitMask sourceMask512, finishedMask512;
};
SuitCache g_cache;

void DownscaleTo512(std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h) {
    while (w > 512 && h > 512) {
        std::vector<uint8_t> half(size_t(w / 2) * (h / 2) * 4);
        for (uint32_t y = 0; y < h / 2; ++y)
            for (uint32_t x = 0; x < w / 2; ++x)
                for (int c = 0; c < 4; ++c) {
                    const size_t p = (size_t(y) * 2 * w + size_t(x) * 2) * 4 + size_t(c);
                    half[(size_t(y) * (w / 2) + x) * 4 + size_t(c)] =
                        uint8_t((rgba[p] + rgba[p + 4] + rgba[p + size_t(w) * 4] + rgba[p + size_t(w) * 4 + 4] + 2) / 4);
                }
        rgba.swap(half);
        w /= 2;
        h /= 2;
    }
}

void LoadThread(int colour) {
    if (!g_cache.tried) {
        g_cache.tried = true;
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir = exe;
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        std::string dds;
        if (menu::PakReadFile(dir + L"\\data_textures_win32.pak", "textures/santa_claus_01_c.dds", dds) &&
            overlay::skin::DecodeDds(dds, g_cache.source, g_cache.w, g_cache.h)) {
            g_cache.finished = g_cache.source;
            FinishSuit(g_cache.finished, g_cache.w, g_cache.h);
            g_cache.sourceMask = anim::skin::BuildSuitMask(g_cache.source, g_cache.w, g_cache.h);
            g_cache.finishedMask = anim::skin::BuildSuitMask(g_cache.finished, g_cache.w, g_cache.h);
            g_cache.source512 = g_cache.source;
            g_cache.w512 = g_cache.w;
            g_cache.h512 = g_cache.h;
            DownscaleTo512(g_cache.source512, g_cache.w512, g_cache.h512);
            g_cache.finished512 = g_cache.finished;
            uint32_t fw = g_cache.w, fh = g_cache.h;
            DownscaleTo512(g_cache.finished512, fw, fh);
            g_cache.sourceMask512 = anim::skin::BuildSuitMask(g_cache.source512, g_cache.w512, g_cache.h512);
            g_cache.finishedMask512 = anim::skin::BuildSuitMask(g_cache.finished512, fw, fh);
            g_cache.ok = true;
        }
    }
    if (!g_cache.ok) {
        Log("the suit texture is unreadable: colour %d not available", colour);
        g_state = -1;
        return;
    }
    const bool plus = colour >= 5;
    const int base = plus ? colour - 5 : colour;
    if (base != 4) {
        std::vector<uint8_t> rgba = plus ? g_cache.finished : g_cache.source;
        if (base) anim::skin::RecolourWithMask(rgba, plus ? g_cache.finishedMask : g_cache.sourceMask, kHue[base]);
        g_images.push_back(overlay::skin::BuildMips(rgba, g_cache.w, g_cache.h));
    } else {
        // Already averaged down to 512 x 512: 18 full-size textures would be 400 MB.
        const auto& src = plus ? g_cache.finished512 : g_cache.source512;
        const auto& mask = plus ? g_cache.finishedMask512 : g_cache.sourceMask512;
        for (int i = 0; i < kRainbowSteps; ++i) {
            std::vector<uint8_t> copy = src;
            anim::skin::RecolourWithMask(copy, mask, 360.f * float(i) / float(kRainbowSteps));
            g_images.push_back(overlay::skin::BuildMips(copy, g_cache.w512, g_cache.h512));
        }
    }
    g_state = 2;
}

IDirect3DTexture9* Upload(IDirect3DDevice9* dev, const overlay::skin::Image& img) {
    IDirect3DTexture9* t = nullptr;
    if (FAILED(dev->CreateTexture(img.w, img.h, UINT(img.levels.size()), 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) return nullptr;
    for (UINT l = 0; l < img.levels.size(); ++l) {
        D3DLOCKED_RECT lr{};
        if (FAILED(t->LockRect(l, &lr, nullptr, 0))) continue;
        const UINT lw = std::max<UINT>(1u, img.w >> l), lh = std::max<UINT>(1u, img.h >> l);
        for (UINT y = 0; y < lh; ++y)
            std::memcpy(static_cast<uint8_t*>(lr.pBits) + size_t(y) * size_t(lr.Pitch), img.levels[l].data() + size_t(y) * lw * 4, size_t(lw) * 4);
        t->UnlockRect(l);
    }
    return t;
}

void Release() {
    for (auto* t : g_tex) if (t) t->Release();
    g_tex.clear();
    g_have = 0;
}

} // namespace

void OnDeviceGone() { Release(); }

void OnFrame(IDirect3DDevice9* dev, const core::ModConfig& cfg) {
    g_want = std::clamp(cfg.suit_colour, 0, kColours - 1)+(cfg.plusSuit && !cfg.fpsShell?5:0);
    if (g_state == 2) {
        if (g_loading != g_want) {
            g_images.clear();
            g_images.shrink_to_fit();
            g_state = 0;
        } else {
            Release();
            for (const auto& img : g_images)
                if (IDirect3DTexture9* t = Upload(dev, img)) g_tex.push_back(t);
            g_images.clear();
            g_images.shrink_to_fit();
            g_have = g_tex.empty() ? 0 : g_loading;
            g_state = g_tex.empty() ? -1 : 0;
            Log(g_tex.empty() ? "couldn't create the textures of colour %d" : "colour %d ready", g_loading);
        }
    }
    if (g_want == 0) { if (!g_tex.empty()) Release(); return; }
    if (g_want != g_have && g_state == 0) {
        g_state = 1;
        g_loading = g_want;
        std::thread(LoadThread, g_want).detach();
    }
}

void BeforeDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount) {
    if (g_want == 0 || g_have != g_want || g_tex.empty()) return;
    // Santa: the body and the small part (partner_santa.cpp).
    if (!((numVertices == 8426 && primCount == 14796) || (numVertices == 202 && primCount == 360))) return;
    const size_t step = g_tex.size() > 1 ? size_t(double(GetTickCount64()) / (kRainbowStepSec * 1000.0)) % g_tex.size() : 0;
    for (DWORD s = 0; s < 8; ++s) {   // the stage with his 2048 x 2048 colour texture (the shadow pass may have none)
        IDirect3DBaseTexture9* b = nullptr;
        if (FAILED(dev->GetTexture(s, &b)) || !b) continue;
        IDirect3DTexture9* t = nullptr;
        bool suit = false;
        if (SUCCEEDED(b->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t))) && t) {
            D3DSURFACE_DESC d{};
            suit = SUCCEEDED(t->GetLevelDesc(0, &d)) && d.Width == 2048 && d.Height == 2048;
            t->Release();
        }
        if (suit && SUCCEEDED(dev->SetTexture(s, g_tex[step]))) {
            g_saved = b;   // its reference is kept until AfterDraw
            g_stage = s;
            return;
        }
        b->Release();
    }
}

void AfterDraw(IDirect3DDevice9* dev) {
    if (!g_saved) return;
    dev->SetTexture(g_stage, g_saved);
    g_saved->Release();
    g_saved = nullptr;
}

} // namespace scit::rendering::suit
