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

// One load at a time: the thread owns g_images while g_state is 1; the render thread when it is 2.
std::atomic<int> g_state{ 0 };               // 0 idle, 1 loading, 2 decoded, -1 failed (no more tries)
int g_loading = 0;                           // the colour being loaded
std::vector<overlay::skin::Image> g_images;
std::vector<IDirect3DTexture9*> g_tex, g_next;   // the colour in use (rainbow: its steps); g_next: the next one, filled a piece a frame, so that no frame waits for it
size_t g_rows = 0;                           // rows of g_next's last texture that are in
int g_have = 0;                              // the colour g_tex holds
int g_want = 0;
IDirect3DBaseTexture9* g_saved = nullptr;    // the game's texture while ours is set
DWORD g_stage = 0;

void Log(const char* what, int colour) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "suit", what, colour);
}

// Kept by the worker, so that another colour needs no file and no search for the cloth.
struct Wardrobe {
    bool tried = false, ok = false;
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> suit[2];      // as the game has it, and Enhanced
    anim::skin::Cloth cloth[2];
};
Wardrobe g_wardrobe;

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

void LoadThread(int want) {
    namespace sk = anim::skin;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    auto& k = g_wardrobe;
    if (!k.tried) {
        k.tried = true;
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir = exe;
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        std::string dds;
        if (menu::PakReadFile(dir + L"\\data_textures_win32.pak", "textures/santa_claus_01_c.dds", dds) && overlay::skin::DecodeDds(dds, k.suit[0], k.w, k.h)) {
            k.suit[1] = k.suit[0];
            FinishSuit(k.suit[1], k.w, k.h);
            for (int i = 0; i < 2; ++i) k.cloth[i] = sk::FindCloth(k.suit[i], k.w, k.h);
            k.ok = true;
        }
    }
    if (!k.ok) {
        Log("the suit texture is unreadable: colour %d not available", want);
        g_state = -1;
        return;
    }
    const int plus = want >= kColours ? 1 : 0, colour = want % kColours;
    uint8_t rgb[3];
    if (colour != sk::kRainbow) {
        std::vector<uint8_t> rgba = k.suit[plus];
        if (colour) { sk::DyeColour(colour, rgb); sk::DyeCloth(rgba, k.cloth[plus], rgb, rgba); }
        g_images.push_back(overlay::skin::BuildMips(rgba, k.w, k.h));
    } else {   // at 512 x 512: 18 full-size textures would be 400 MB
        std::vector<uint8_t> shrunk = k.suit[plus], one;
        uint32_t w = k.w, h = k.h;
        DownscaleTo512(shrunk, w, h);
        const auto cloth = sk::FindCloth(shrunk, w, h);
        for (int i = 0; i < sk::kRainbowSteps; ++i) {
            sk::DyeColour(sk::kRainbowDye + i, rgb);
            sk::DyeCloth(shrunk, cloth, rgb, one);
            g_images.push_back(overlay::skin::BuildMips(one, w, h));
        }
    }
    g_state = 2;
}

// The next piece (2 MB at most) of the textures. 0: more to come, 1: all of them are in, -1: no texture.
int UploadPiece(IDirect3DDevice9* dev) {
    if (g_next.empty() || g_rows == SIZE_MAX) {
        if (g_next.size() == g_images.size()) return 1;
        const auto& img = g_images[g_next.size()];
        IDirect3DTexture9* t = nullptr;
        if (FAILED(dev->CreateTexture(img.w, img.h, UINT(img.levels.size()), 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) return -1;
        g_next.push_back(t);
        g_rows = 0;
    }
    const auto& img = g_images[g_next.size() - 1];
    IDirect3DTexture9* t = g_next.back();
    const auto put = [&](UINT l, UINT from, UINT to) {
        const UINT lw = std::max<UINT>(1u, img.w >> l);
        const RECT area{ 0, LONG(from), LONG(lw), LONG(to) };
        D3DLOCKED_RECT lr{};
        if (FAILED(t->LockRect(l, &lr, &area, 0))) return;
        for (UINT y = from; y < to; ++y)
            std::memcpy(static_cast<uint8_t*>(lr.pBits) + size_t(y - from) * size_t(lr.Pitch), img.levels[l].data() + size_t(y) * lw * 4, size_t(lw) * 4);
        t->UnlockRect(l);
    };
    if (g_rows < img.h) {
        const UINT to = std::min<UINT>(img.h, UINT(g_rows) + 256);
        put(0, UINT(g_rows), to);
        g_rows = to;
        if (img.h > 512) return 0;
    }
    for (UINT l = 1; l < img.levels.size(); ++l) put(l, 0, std::max<UINT>(1u, img.h >> l));
    g_rows = img.h > 512 || g_rows >= img.h ? SIZE_MAX : g_rows;
    return g_next.size() == g_images.size() && g_rows == SIZE_MAX ? 1 : 0;
}
void DropNext() {
    for (auto* t : g_next) if (t) t->Release();
    g_next.clear();
    g_rows = 0;
}

void Release() {
    for (auto* t : g_tex) if (t) t->Release();
    g_tex.clear();
    g_have = 0;
}

} // namespace

void OnDeviceGone() { Release(); DropNext(); }

void OnFrame(IDirect3DDevice9* dev, const core::ModConfig& cfg) {
    g_want = std::clamp(cfg.suit_colour, 0, kColours - 1) + (cfg.plusSuit && !cfg.fpsShell ? kColours : 0);
    if (g_state == 2) {
        const int in = g_loading != g_want ? 2 : UploadPiece(dev);
        if (in) {
            if (in == 1) {
                Release();
                g_tex.swap(g_next);
                g_have = g_loading;
                Log("colour %d ready", g_loading);
            } else if (in < 0) Log("couldn't create the textures of colour %d", g_loading);
            DropNext();
            g_images.clear();
            g_images.shrink_to_fit();
            g_state = in < 0 ? -1 : 0;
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
    if (g_want == 0 || g_tex.empty()) return;   // (until a new colour is ready he keeps the one he has)
    // Santa: the body and the small part (partner_santa.cpp).
    if (!((numVertices == 8426 && primCount == 14796) || (numVertices == 202 && primCount == 360))) return;
    const size_t step = g_tex.size() > 1 ? size_t(anim::skin::DyeNow(anim::skin::kRainbow, GetTickCount64()) - anim::skin::kRainbowDye) % g_tex.size() : 0;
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
