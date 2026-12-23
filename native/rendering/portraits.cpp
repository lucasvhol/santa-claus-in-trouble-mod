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
    anim::skin::Cloth cloth;
    int dye = -1, anims = -1;   // what it is dressed in and how it moves; -1: nothing is read yet
    int key() const { return dye < 0 ? -1 : anims * 1000 + dye; }
    bool ok = false;
};
struct Wish { bool moving = false; int dye = 0, anims = 0; ULONGLONG asked = 0; };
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
    const bool santa = who == kSantaHD || who == kSantaPlus;
    if (x.key() == w.anims * 1000 + w.dye) return x.ok;
    if (x.dye >= 0 && !x.ok) return false;   // his files are not there
    // Only what changed: another colour paints the cloth again, other animations make their two clips. The files are read once.
    const bool fresh = x.dye < 0, moves = fresh || x.anims != w.anims, paint = santa && (fresh ? w.dye != 0 : x.dye != w.dye);
    x.dye = w.dye;
    x.anims = w.anims;
    if (paint && !fresh) {
        uint8_t rgb[3];
        if (w.dye) { anim::skin::DyeColour(w.dye, rgb); anim::skin::DyeCloth(x.plain, x.cloth, rgb, x.a.tex); } else x.a.tex = x.plain;
    }
    if (!moves) return x.ok;
    x.ok = false;
    if (!fresh) {}
    else if (santa) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const std::wstring d = exe;
        if (!Load(d.substr(0, d.find_last_of(L"\\/")), x.a)) return false;
        x.a.tailored = who == kSantaPlus;
        if (x.a.tailored) FinishSuit(x.a.tex, x.a.tw, x.a.th);
        // Half the texture's size is more than these pictures show, and quick to paint.
        if (x.a.tw >= 1024 && x.a.th >= 1024) {
            const uint32_t nw = x.a.tw / 2, nh = x.a.th / 2;
            std::vector<uint8_t> half(size_t(nw) * nh * 4);
            for (uint32_t y = 0; y < nh; ++y) for (uint32_t px = 0; px < nw; ++px) for (int c = 0; c < 4; ++c) {
                const size_t p = (size_t(y) * 2 * x.a.tw + size_t(px) * 2) * 4 + size_t(c);
                half[(size_t(y) * nw + px) * 4 + size_t(c)] = uint8_t((x.a.tex[p] + x.a.tex[p + 4] + x.a.tex[p + size_t(x.a.tw) * 4] + x.a.tex[p + size_t(x.a.tw) * 4 + 4] + 2) / 4);
            }
            x.a.tex.swap(half);
            x.a.tw = nw;
            x.a.th = nh;
        }
        x.plain = x.a.tex;
        x.cloth = anim::skin::FindCloth(x.plain, x.a.tw, x.a.th);
        if (w.dye) { uint8_t rgb[3]; anim::skin::DyeColour(w.dye, rgb); anim::skin::DyeCloth(x.plain, x.cloth, rgb, x.a.tex); }
    } else {
        const auto& h = gameplay::heroes::At(who == kSanta2002 ? gameplay::heroes::kClassicSanta : who == kRossoPlus ? gameplay::heroes::kRossoPlus : gameplay::heroes::kRosso);
        if (!LoadHero(Folder() + ";" + h.model + ".crf;" + h.prefix + ";" + h.picture, x.a)) return false;
    }
    const bool plus = w.anims == 3;
    x.stand = Shot{};
    x.run = Shot{};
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
                if (x.key() != -1 && now - w.asked > 20000) { x = Actor{}; drawn[i] = -1; }   // the game needs the memory more; his last picture stays
                continue;
            }
            const int before = x.key();
            bool ok = false;
            try { ok = Dress(x, i, w); } catch (...) { x.ok = false; }
            if (before != x.key()) drawn[i] = -1;
            if (!ok || (!w.moving && drawn[i] == x.key())) continue;
            Paint(x, w.moving, w.moving ? float(double(now % 3600000) * .001) : 0.f, *im, px);
            drawn[i] = w.moving ? -1 : x.key();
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

void Warm() { if (!g_started.exchange(true)) std::thread(Work).detach(); }

IDirect3DTexture9* Get(IDirect3DDevice9* dev, int who, bool moving, const core::ModConfig& c) {
    if (who < 0 || who >= kWho) return nullptr;
    Warm();
    const ULONGLONG now = GetTickCount64();
    std::lock_guard<std::mutex> l(g_lock);
    Wish& w = g_wish[who];
    w = { moving, who != kSantaHD && who != kSantaPlus ? 0 : anim::skin::DyeNow(c.suit_colour, now), c.santa_anims, now };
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
