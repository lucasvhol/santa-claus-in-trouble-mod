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

constexpr int kDrawn = kSize * 2;      // drawn at twice the size, so his outline is smooth
constexpr float kRate = 72.f;          // pictures a second of his run

struct Actor {
    Assets a;
    Shot stand, run;
    int key = -1;        // the animations it is made for
    float middle = 0.f;  // how bright the red cloth is at its middle
    bool ok = false;
};
struct Frame {           // only the part of the picture he is in
    int x = 0, y = 0, w = 0, h = 0;
    std::vector<uint32_t> px;
    std::vector<uint8_t> suit;         // how much of it is the cloth of his suit (none: his colour never changes)
    float middle = 0.f;                // that cloth at its middle brightness
};
// One round of his run, every picture of it made before he is let go: showing it costs nothing, so two heroes run as evenly as one.
struct Loop { float seconds = 1.f; std::vector<Frame> frame; };
struct Making {
    std::unique_ptr<Loop> loop;
    std::vector<scit::anim::life::State> life;   // what moves on him, at each picture
    size_t done = 0;
    double ms = 0;
};
struct Wish { bool moving = false; int anims = 0; ULONGLONG asked = 0; };

std::mutex g_lock;
Wish g_wish[kWho];
std::shared_ptr<const Frame> g_still[kWho];
std::shared_ptr<const Loop> g_loop[kWho];
std::atomic<bool> g_started{ false };
IDirect3DTexture9* g_texs[2][kWho]{};     // [1]: the friend beside him
struct Shown { std::shared_ptr<const Frame> still; std::shared_ptr<const Loop> loop; int n = -1, dye = 0; } g_showns[2][kWho];

double Clock() {
    static const double tick = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1.0 / double(f.QuadPart); }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) * tick;
}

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
bool Dress(Actor& x, int who, int anims) {
    x = Actor{};
    x.key = anims;
    if (who == kSantaHD || who == kSantaPlus) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const std::wstring d = exe;
        if (!Load(d.substr(0, d.find_last_of(L"\\/")), x.a)) return false;
        x.a.tailored = who == kSantaPlus;
        if (x.a.tailored) { FinishSuit(x.a.tex, x.a.tw, x.a.th); Enliven(x.a); }
        const auto cloth = anim::skin::FindCloth(x.a.tex, x.a.tw, x.a.th);
        x.a.suit = cloth.k;
        x.a.suit.resize(size_t(x.a.tw) * x.a.th);
        x.middle = cloth.middle;
    } else {
        const auto& h = gameplay::heroes::At(who == kSanta2002 ? gameplay::heroes::kClassicSanta : who == kRossoPlus ? gameplay::heroes::kRossoPlus : gameplay::heroes::kRosso);
        if (!LoadHero(Folder() + ";" + h.model + ".crf;" + h.prefix + ";" + h.picture, x.a)) return false;
    }
    const bool plus = anims == 3;
    x.ok = MakeShot(x.a, plus ? "plusstand:0" : "stand:0", x.stand) && MakeShot(x.a, plus ? "plus:6" : anims ? "step:6" : "run", x.run);
    return x.ok;
}

Frame Paint(const Actor& x, const Shot& s, float phase, float yaw, float dt, Image& im) {
    std::fill(im.z.begin(), im.z.end(), 1e9f);
    im.floor = false;
    im.suit.assign(x.a.suit.empty() ? 0 : im.z.size(), 0);
    Draw(x.a, s, phase, 0.f, { yaw, 6.f }, im, 0, 0, kDrawn, kDrawn, dt);
    int left = kSize, right = -1, top = kSize, bottom = -1;
    for (int y = 0; y < kDrawn; ++y) for (int px = 0; px < kDrawn; ++px) if (im.z[size_t(y) * kDrawn + size_t(px)] < 1e8f) {
        left = std::min(left, px / 2); right = std::max(right, px / 2); top = std::min(top, y / 2); bottom = std::max(bottom, y / 2);
    }
    Frame f;
    if (right < left) return f;
    f.middle = x.middle;
    f.x = left; f.y = top; f.w = right - left + 1; f.h = bottom - top + 1;
    f.px.resize(size_t(f.w) * size_t(f.h));
    if (!im.suit.empty()) f.suit.resize(f.px.size());
    for (int y = 0; y < f.h; ++y)
        for (int px = 0; px < f.w; ++px) {
            int sum[3]{}, n = 0, red = 0;
            for (int k = 0; k < 4; ++k) {
                const size_t at = size_t((f.y + y) * 2 + (k >> 1)) * kDrawn + size_t((f.x + px) * 2 + (k & 1));
                if (im.z[at] > 1e8f) continue;
                ++n;
                for (int c = 0; c < 3; ++c) sum[c] += im.rgb[at * 3 + size_t(c)];
                if (!im.suit.empty()) red += im.suit[at];
            }
            const size_t to = size_t(y) * size_t(f.w) + size_t(px);
            f.px[to] = n ? uint32_t(n * 255 / 4) << 24 | uint32_t(sum[0] / n) << 16 | uint32_t(sum[1] / n) << 8 | uint32_t(sum[2] / n) : 0u;
            if (!f.suit.empty()) f.suit[to] = n ? uint8_t(red / n) : uint8_t(0);
        }
    return f;
}

// His run once round, as he is after some rounds of it: what hangs on him comes back to where it was, so the round has no seam.
Making Begin(const Actor& x) {
    Making m;
    m.loop = std::make_unique<Loop>();
    m.loop->seconds = std::max(.1f, x.run.clip.duration / x.run.rate);
    const int n = std::clamp(int(std::lround(m.loop->seconds * kRate)), 12, 96);
    m.loop->frame.resize(size_t(n));
    m.life.resize(size_t(n));
    const float dt = m.loop->seconds / float(n), pace = x.run.mps / kScale;
    x.run.life = {};
    const int before = std::max(2, int(std::ceil(1.6f / m.loop->seconds))) * n;
    for (int i = 0; i < before + n; ++i) {
        auto& l = x.run.life;
        l.untilBlink = l.untilGlance = l.untilSniff = 1e9f;   // (these come at times of their own)
        l.blink = l.glance = l.glanceUp = l.sniff = 0.f;
        Follow(x.a, x.run, float(i % n) / float(n), float(i) * dt * pace, dt);
        if (i >= before) m.life[size_t(i - before)] = l;
    }
    return m;
}
// The next picture of it. True: that was the last one.
bool Go(const Actor& x, Making& m, Image& im) {
    const double t0 = Clock();
    x.run.life = m.life[m.done];
    m.loop->frame[m.done] = Paint(x, x.run, float(m.done) / float(m.life.size()), 150.f, -1.f, im);
    m.ms += (Clock() - t0) * 1000.0;
    return ++m.done == m.life.size();
}

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    auto actors = std::make_unique<std::array<Actor, kWho>>();
    auto making = std::make_unique<std::array<Making, kWho>>();
    auto im = std::make_unique<Image>(Image{ kDrawn, kDrawn, std::vector<uint8_t>(size_t(kDrawn) * kDrawn * 3), std::vector<float>(size_t(kDrawn) * kDrawn, 1e9f) });
    int made[kWho];                     // the animations his pictures are made for
    std::fill(std::begin(made), std::end(made), -1);
    for (;;) {
        bool busy = false;
        for (int i = 0; i < kWho; ++i) {
            const ULONGLONG now = GetTickCount64();
            Wish w;
            bool still, loop;
            { std::lock_guard<std::mutex> l(g_lock); w = g_wish[i]; still = g_still[i] != nullptr; loop = g_loop[i] != nullptr; }
            Actor& x = (*actors)[size_t(i)];
            Making& m = (*making)[size_t(i)];
            if (!w.asked) continue;
            const ULONGLONG ago = now > w.asked ? now - w.asked : 0;
            if (ago > 5000) {           // the game needs the memory more: first what he is made from, then his pictures
                if (x.key != -1) { x = Actor{}; m = Making{}; }
                if (ago > 60000 && made[i] != -1) {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_still[i].reset(); g_loop[i].reset();
                    for (auto& seat : g_showns) { seat[i].still.reset(); seat[i].loop.reset(); seat[i].n = -1; }
                    made[i] = -1;
                }
                continue;
            }
            const bool other = made[i] != w.anims;
            if (!other && still && (loop || !w.moving)) continue;
            if (x.key != w.anims) {
                bool ok = false;
                try { m = Making{}; ok = Dress(x, i, w.anims); } catch (...) { x.ok = false; }
                if (!ok) diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "menu", "no picture of hero %d for the menu", i);
            }
            if (!x.ok) continue;
            busy = true;
            if (other || !still) {
                auto one = std::make_shared<Frame>(Paint(x, x.stand, 0.f, 158.f, 0.f, *im));
                std::lock_guard<std::mutex> l(g_lock);
                g_still[i] = std::move(one);
                g_loop[i].reset();
                made[i] = w.anims;
                continue;
            }
            if (!m.loop) m = Begin(x);
            if (Go(x, m, *im)) {
                diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "menu", "hero %d runs in the menu: %zu pictures, %.2f s, %.0f ms to make", i, m.life.size(), double(m.loop->seconds), m.ms);
                std::lock_guard<std::mutex> l(g_lock);
                g_loop[i] = std::shared_ptr<const Loop>(std::move(m.loop));
                m = Making{};
            }
        }
        Sleep(busy ? 0 : 30);
    }
}

// The cloth in another colour, as DyeCloth does it to his picture (his light goes with the red: it is in it already).
struct Dye { uint8_t by[256][3]; };
Dye DyeOf(int dye, float middle) {
    uint8_t rgb[3];
    anim::skin::DyeColour(dye, rgb);
    Dye d{};
    for (int i = 0; i < 256; ++i) {
        const float s = float(i) / std::max(1.f, middle), lit = s <= 1.f ? s : 1.f + (s - 1.f) * 0.75f;
        for (int c = 0; c < 3; ++c) d.by[i][c] = uint8_t(std::lround(std::min(float(rgb[c]) * lit, 235.f)));
    }
    return d;
}
uint32_t Coloured(uint32_t c, uint8_t suit, const Dye& d) {
    const uint32_t k = suit;
    const uint8_t* to = d.by[c >> 16 & 255];
    uint32_t out = c >> 24;
    for (int i = 0; i < 3; ++i) out = out << 8 | ((c >> (16 - 8 * i) & 255) * (255 - k) + to[i] * k + 127) / 255;
    return out;
}
void Fill(const Frame& f, int dye, uint8_t* bits, int pitch) {
    const Dye d = dye && !f.suit.empty() ? DyeOf(dye, f.middle) : Dye{};
    for (int y = 0; y < kSize; ++y) {
        auto* row = reinterpret_cast<uint32_t*>(bits + y * pitch);
        memset(row, 0, kSize * 4);
        if (y < f.y || y >= f.y + f.h) continue;
        const size_t at = size_t(y - f.y) * size_t(f.w);
        memcpy(row + f.x, &f.px[at], size_t(f.w) * 4);
        if (dye && !f.suit.empty()) for (int x = 0; x < f.w; ++x) if (const uint8_t k = f.suit[at + size_t(x)]) row[f.x + x] = Coloured(row[f.x + x], k, d);
    }
}

} // namespace

void Warm() { if (!g_started.exchange(true)) std::thread(Work).detach(); }

void Expect(int who, const core::ModConfig& c) {
    if (who < 0 || who >= kWho) return;
    Warm();
    std::lock_guard<std::mutex> l(g_lock);
    g_wish[who] = { true, c.santa_anims, GetTickCount64() };
}

IDirect3DTexture9* Get(IDirect3DDevice9* dev, int who, bool moving, const core::ModConfig& c, int other) {
    if (who < 0 || who >= kWho) return nullptr;
    const bool second = other >= 0;
    auto& g_tex = g_texs[second];
    auto& g_shown = g_showns[second];
    Warm();
    const ULONGLONG now = GetTickCount64();
    const int dye = who != kSantaHD && who != kSantaPlus ? 0 : anim::skin::DyeNow(second ? other : c.suit_colour, now);
    Shown next;
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_wish[who] = { moving, c.santa_anims, now };
        next = { g_still[who], moving ? g_loop[who] : nullptr, -1, dye };
        if (!next.still) return g_shown[who].still ? g_tex[who] : nullptr;
    }
    if (next.loop) {
        const double n = double(next.loop->frame.size()), t = Clock() / double(next.loop->seconds) + (second ? 0.5 : 0.0);
        next.n = std::min(int((t - std::floor(t)) * n), int(n) - 1);
    }
    if (!g_tex[who] && FAILED(dev->CreateTexture(kSize, kSize, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_tex[who], nullptr))) return nullptr;
    Shown& s = g_shown[who];
    if (s.still != next.still || s.loop != next.loop || s.n != next.n || s.dye != dye) {
        D3DLOCKED_RECT r{};
        if (FAILED(g_tex[who]->LockRect(0, &r, nullptr, 0))) return nullptr;
        Fill(next.loop ? next.loop->frame[size_t(next.n)] : *next.still, dye, static_cast<uint8_t*>(r.pBits), r.Pitch);
        g_tex[who]->UnlockRect(0);
        std::lock_guard<std::mutex> l(g_lock);
        s = next;
    }
    return g_tex[who];
}

void Release() {
    std::lock_guard<std::mutex> l(g_lock);
    for (int s = 0; s < 2; ++s) for (int i = 0; i < kWho; ++i) if (g_texs[s][i]) { g_texs[s][i]->Release(); g_texs[s][i] = nullptr; g_showns[s][i] = {}; }
}

} // namespace scit::rendering::portraits
