// See portraits.hpp.
#include "rendering/portraits.hpp"
#include "anim/preview_scene.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/heroes.hpp"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

namespace scit::rendering::portraits {
namespace {

constexpr int kDrawn = kSize * 2;   // drawn at twice the size, so his outline is smooth

struct Actor {
    Assets a;
    std::vector<uint8_t> plain;
    Shot stand, run;
    int key = -1;        // the look and the colour it is dressed in
    bool ok = false;
};
struct Wish { bool moving = false; int hue = 0, anims = 0; ULONGLONG asked = 0; };
struct Picture { std::vector<uint32_t> px; unsigned serial = 0; };

std::mutex g_lock;
Wish g_wish[kWho];
Picture g_made[kWho];
std::atomic<bool> g_started{ false };
IDirect3DTexture9* g_tex[kWho]{};
unsigned g_shown[kWho]{};

std::string Folder() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    d = d.substr(0, d.find_last_of(L"\\/")) + L"\\bin_win32";
    std::string s(size_t(WideCharToMultiByte(CP_ACP, 0, d.c_str(), int(d.size()), nullptr, 0, nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_ACP, 0, d.c_str(), int(d.size()), s.data(), int(s.size()), nullptr, nullptr);
    return s;
}

// Reads and dresses him.
bool Dress(Actor& x, int who, const Wish& w) {
    const int key = w.anims * 1000 + w.hue;
    if (x.key == key) return x.ok;
    x.key = key;
    x.ok = false;
    x.a = Assets{};
    if (who == kSantaHD || who == kSantaPlus) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const std::wstring d = exe;
        if (!Load(d.substr(0, d.find_last_of(L"\\/")), x.a)) return false;
        x.a.tailored = who == kSantaPlus;
        if (x.a.tailored) FinishSuit(x.a.tex, x.a.tw, x.a.th);
        if (w.hue) anim::skin::RecolourWithMask(x.a.tex, anim::skin::BuildSuitMask(x.a.tex, x.a.tw, x.a.th), float(w.hue));
    } else {
        const auto& h = gameplay::heroes::At(who == kSanta2002 ? gameplay::heroes::kClassicSanta : who == kRossoPlus ? gameplay::heroes::kRossoPlus : gameplay::heroes::kRosso);
        if (!LoadHero(Folder() + ";" + h.model + ".crf;" + h.prefix + ";" + h.picture, x.a)) return false;
    }
    const bool plus = w.anims == 3;
    x.ok = MakeShot(x.a, plus ? "plusstand:0" : "stand:0", x.stand) && MakeShot(x.a, plus ? "plus:6" : w.anims ? "step:6" : "run", x.run);
    return x.ok;
}

void Paint(const Actor& x, bool moving, float time, Image& im, std::vector<uint32_t>& out) {
    std::fill(im.z.begin(), im.z.end(), 1e9f);
    const Shot& s = moving ? x.run : x.stand;
    const float phase = std::fmod(time * s.rate / std::max(.01f, s.clip.duration), 1.f);
    Draw(x.a, s, phase, 0.f, { moving ? 150.f + 14.f * std::sin(time * 0.9f) : 158.f, 6.f }, im, 0, 0, kDrawn, kDrawn);
    out.resize(size_t(kSize) * kSize);
    for (int y = 0; y < kSize; ++y)
        for (int px = 0; px < kSize; ++px) {
            int sum[3]{}, n = 0;
            for (int k = 0; k < 4; ++k) {
                const size_t at = size_t(y * 2 + (k >> 1)) * kDrawn + size_t(px * 2 + (k & 1));
                if (im.z[at] > 1e8f) continue;
                ++n;
                for (int c = 0; c < 3; ++c) sum[c] += im.rgb[at * 3 + size_t(c)];
            }
            out[size_t(y) * kSize + size_t(px)] = n ? uint32_t(n * 255 / 4) << 24 | uint32_t(sum[0] / n) << 16 | uint32_t(sum[1] / n) << 8 | uint32_t(sum[2] / n) : 0u;
        }
}

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    auto actors = std::make_unique<std::array<Actor, kWho>>();
    auto im = std::make_unique<Image>(Image{ kDrawn, kDrawn, std::vector<uint8_t>(size_t(kDrawn) * kDrawn * 3), std::vector<float>(size_t(kDrawn) * kDrawn, 1e9f) });
    int drawn[kWho];                    // the still picture there is, by its look
    std::fill(std::begin(drawn), std::end(drawn), -1);
    std::vector<uint32_t> px;
    for (;;) {
        const ULONGLONG now = GetTickCount64();
        bool busy = false;
        for (int i = 0; i < kWho; ++i) {
            Wish w;
            { std::lock_guard<std::mutex> l(g_lock); w = g_wish[i]; }
            Actor& x = (*actors)[size_t(i)];
            if (!w.asked || now - w.asked > 400) {
                if (x.key != -1 && now - w.asked > 20000) { x = Actor{}; drawn[i] = -1; }   // the game needs the memory more; his last picture stays
                continue;
            }
            const int before = x.key;
            bool ok = false;
            try { ok = Dress(x, i, w); } catch (...) { x.ok = false; }
            if (before != x.key) drawn[i] = -1;
            if (!ok || (!w.moving && drawn[i] == x.key)) continue;
            Paint(x, w.moving, w.moving ? float(double(now % 3600000) * .001) : 0.f, *im, px);
            drawn[i] = w.moving ? -1 : x.key;
            busy = true;
            std::lock_guard<std::mutex> l(g_lock);
            g_made[i].px = px;
            ++g_made[i].serial;
        }
        const ULONGLONG took = GetTickCount64() - now;
        Sleep(DWORD(!busy ? 40 : took < 25 ? 30 - took : 5));
    }
}

} // namespace

void Warm() { if (core::kDefinitive && !g_started.exchange(true)) std::thread(Work).detach(); }

IDirect3DTexture9* Get(IDirect3DDevice9* dev, int who, bool moving, const core::ModConfig& c) {
    if (who < 0 || who >= kWho) return nullptr;
    Warm();
    static const int hues[4] = { 0, 120, 222, 44 };
    const ULONGLONG now = GetTickCount64();
    std::lock_guard<std::mutex> l(g_lock);
    Wish& w = g_wish[who];
    w = { moving, who != kSantaHD && who != kSantaPlus ? 0 : c.suit_colour == 4 ? int(now / 900 % 18) * 20 : hues[std::clamp(c.suit_colour, 0, 3)], c.santa_anims, now };
    const Picture& p = g_made[who];
    if (p.px.empty()) return nullptr;
    if (!g_tex[who] && FAILED(dev->CreateTexture(kSize, kSize, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_tex[who], nullptr))) return nullptr;
    if (g_shown[who] != p.serial) {
        D3DLOCKED_RECT r{};
        if (FAILED(g_tex[who]->LockRect(0, &r, nullptr, 0))) return nullptr;
        for (int y = 0; y < kSize; ++y) memcpy(static_cast<char*>(r.pBits) + y * r.Pitch, &p.px[size_t(y) * kSize], kSize * 4);
        g_tex[who]->UnlockRect(0);
        g_shown[who] = p.serial;
    }
    return g_tex[who];
}

void Release() {
    for (int i = 0; i < kWho; ++i) if (g_tex[i]) { g_tex[i]->Release(); g_tex[i] = nullptr; g_shown[i] = 0; }
}

} // namespace scit::rendering::portraits
