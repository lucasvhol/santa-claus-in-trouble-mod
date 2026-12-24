#include "gameplay/creature_ai.hpp"
#include "gameplay/travel.hpp"
#include "input/key_hold.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/moves.hpp"
#include "input/controller_hooks.hpp"
#include "menu/native_menu.hpp"
#include "gameplay/team.hpp"
#include "shooter/shooter.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace scit::gameplay::travel {
namespace {

using diagnostics::LogLevel;

constexpr double kGlowRefresh = 4.0;     // one steady effect plays one cycle; re-lit before it ends
constexpr float kGlowRange = 60.f;
constexpr float kFadeOut = 0.18f, kFadeIn = 0.35f;

// DirectInput scan codes of the keys the list uses.
constexpr uint8_t kDikEsc = 0x01, kDikE = 0x12, kDikEnter = 0x1C, kDikSpace = 0x39, kDikBack = 0x0E,
                  kDikUp = 0xC8, kDikDown = 0xD0, kDikW = 0x11, kDikS = 0x1F, kDikNumEnter = 0x9C;
constexpr WORD kMenuPad = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_START |
                          XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN;

const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }
double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
void Log(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "travel", "%s", buf);
}
bool Focused() {
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}
bool Key(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
// v127: Blizzard has a setting and a key of its own for it.
bool Fps() { return shooter::On(); }
int TravelKey() { return Fps() ? Cfg().blizzard_keys.v[core::bkeys::kTravel] : 'E'; }
bool Wanted(const core::ModConfig& c) { return Fps() ? c.blizzard_travel : c.gameplay_enabled && c.checkpoint_travel && c.game_mode != 3; }   // v8: off in Time Attack (it would skip the route)
float Dist2(const game::Vec3& a, const game::Vec3& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}
bool ReadVec(const uint8_t* p, game::Vec3& v) { return game::ReadF(p, v.x) && game::ReadF(p + 4, v.y) && game::ReadF(p + 8, v.z); }

// ---- level state -------------------------------------------------------------------------------------
struct Point {
    uint8_t* elem = nullptr;     // nullptr = level start
    game::Vec3 at{};             // where it glows / where the prompt triggers
    game::Vec3 stand{};          // where Santa is put (a little above: the game drops him like a respawn)
    float radius = 1.5f;
    bool settled = false;        // level start: moved down to where Santa first landed
    int still = 0;               // v127: updates in a row he stood there: the first ones of a level say "on the ground" while he still falls
    float lastY = 0.f;
    double nextGlow = 0.0;
};
struct Cp { uint8_t* elem; game::Vec3 pos; float radius; bool reached; };

void* g_levelKey = nullptr;
std::vector<Point> g_points;     // level start + checkpoints in the order they were reached
std::vector<Cp> g_cps;           // every checkpoint of the level
uint8_t* g_cpType = nullptr;     // a checkpoint type (its glow)
int g_here = -1;
bool g_glowFailed = false, g_wasDying = false;
double g_lastScan = 0.0;
View g_view;

// ---- list state ----------------------------------------------------------------------------------------
enum class Phase { Closed, Open, FadeOut, FadeIn };
Phase g_phase = Phase::Closed;
double g_phaseAt = 0.0, g_openedAt = 0.0;
int g_sel = 0;
bool g_needRelease = false;
input::KeyHold g_holdKeys, g_holdPad;       // keys of the list not released yet after it closed
bool Holding() { return g_holdKeys.On() || g_holdPad.On(); }
std::atomic<bool> g_promptShown{ false };
bool g_travelHeldPrev = false;
double g_navRepeatAt = 0.0;
int g_navDirPrev = 0;

bool Paused() { return g_phase == Phase::Open || g_phase == Phase::FadeOut; }

void NewLevel(void* key) {
    g_levelKey = key;
    g_points.clear();
    g_cps.clear();
    g_cpType = nullptr;
    g_here = -1;
    Point start;
    uint8_t* pl = game::Player();
    game::Vec3 me{}, rp{};
    game::GetPos(me);
    start.at = start.stand = me;
    // The game's own spawn point (Santa's position + 4 m) is the safe place to put him.
    if (pl && ReadVec(pl + game::kPlayerRespawn, rp) && (rp.x != 0.f || rp.y != 0.f || rp.z != 0.f) && Dist2(rp, me) < 100.f)
        start.stand = start.at = rp;
    start.radius = 2.0f;
    g_points.push_back(start);
    Log("new level: level start at (%.1f %.1f %.1f)", double(start.stand.x), double(start.stand.y), double(start.stand.z));
}

void Scan() {
    // Checkpoints: reached = collected bit; a newly reached one is added with the respawn point the game
    // just stored there.
    uint8_t* pl = game::Player();
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != game::kBehaviourSavepoint) return true;
        if (!g_cpType) g_cpType = e.type;
        const bool reached = (e.flags & 1) != 0;
        auto it = std::find_if(g_cps.begin(), g_cps.end(), [&](const Cp& c) { return c.elem == e.elem; });
        float r = 1.5f;
        if (!(game::ReadF(e.type + game::kTypeSphereRadius, r) && r > 0.2f && r < 10.f)) r = 1.5f;
        if (it == g_cps.end()) { g_cps.push_back({ e.elem, e.pos, r, false }); it = g_cps.end() - 1; }
        if (reached && !it->reached) {
            Point p;
            p.elem = e.elem;
            p.at = e.pos;
            p.stand = { e.pos.x, e.pos.y + 1.0f, e.pos.z };
            game::Vec3 rp{};
            if (pl && ReadVec(pl + game::kPlayerRespawn, rp) && Dist2(rp, e.pos) < 49.f) p.stand = rp;
            p.radius = r;
            g_points.push_back(p);
            Log("checkpoint %d reached (%.1f %.1f %.1f)", int(g_points.size()) - 1, double(p.stand.x), double(p.stand.y), double(p.stand.z));
        }
        it->reached = reached;
        return true;
    });
}

// Presents left nearest to each point (all checkpoints count, so presents near unreached ones show as "ahead").
void CountPresents(View& v) {
    for (auto& r : v.rows) r.presents = 0;
    v.ahead = v.left = 0;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != game::kBehaviourPresent || (e.flags & 3)) return true;
        ++v.left;
        int best = -1;           // index into g_points, or -2 = an unreached checkpoint
        float bd = 1e30f;
        for (size_t i = 0; i < g_points.size(); ++i) {
            const float d = Dist2(e.pos, g_points[i].at);
            if (d < bd) { bd = d; best = int(i); }
        }
        for (const Cp& c : g_cps) {
            if (c.reached) continue;
            const float d = Dist2(e.pos, c.pos);
            if (d < bd) { bd = d; best = -2; }
        }
        if (best >= 0 && size_t(best) < v.rows.size()) ++v.rows[size_t(best)].presents;
        else ++v.ahead;
        return true;
    });
}

void BuildRows() {
    g_view.rows.clear();
    for (size_t i = 0; i < g_points.size(); ++i) {
        Row r;
        char b[48];
        if (i == 0) snprintf(b, sizeof b, core::kDefinitive ? "Level Start" : "Level start");
        else snprintf(b, sizeof b, "Checkpoint %d", int(i));
        r.name = b;
        r.here = int(i) == g_here;
        g_view.rows.push_back(r);
    }
    CountPresents(g_view);
}

void Glow(double now) {
    if (!g_cpType || g_glowFailed) return;
    game::Vec3 me{};
    if (!game::GetPos(me)) return;
    for (size_t i = 0; i < g_points.size(); ++i) {
        Point& p = g_points[i];
        if (Dist2(me, p.at) > kGlowRange * kGlowRange || now < p.nextGlow) continue;
        p.nextGlow = now + kGlowRefresh;
        // The level start glows where Santa first stood on the ground (the spawn point hangs in the air).
        const game::Vec3 at = i == 0 && p.settled ? game::Vec3{ p.at.x, p.at.y + 0.8f, p.at.z } : p.at;
        if (i == 0 && !p.settled) continue;
        if (!game::SpawnSteadyGlow(g_cpType, at)) {
            g_glowFailed = true;
            Log("checkpoint type has no steady effect: no glow");
            return;
        }
    }
}

void Teleport(int idx) {
    if (idx < 0 || size_t(idx) >= g_points.size()) return;
    const game::Vec3 to = g_points[size_t(idx)].stand;
    if (game::Teleport(to)) {
        Log("travelled to %s (%.1f %.1f %.1f)", idx == 0 ? "the level start" : "a checkpoint", double(to.x), double(to.y), double(to.z));
        creature_ai::Shelter();   // v40
        analog::ResetCamera();
        if (Fps()) shooter::Travelled();
        for (auto& p : g_points) p.nextGlow = 0.0;
    } else {
        Log("travel failed");
    }
}

// ---- list input (works while the game update is paused) ------------------------------------------------
struct MenuInput { bool up, down, ok, back, any; };
MenuInput ReadMenuInput() {
    MenuInput in{};
    XINPUT_STATE st{};
    WORD b = 0;
    short ly = 0;
    if (input::ControllerHooks::PollRawPad(st)) { b = st.Gamepad.wButtons; ly = st.Gamepad.sThumbLY; }
    const bool f = Focused();
    in.up = (b & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || (f && (Key(VK_UP) || Key('W')));
    in.down = (b & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || (f && (Key(VK_DOWN) || Key('S')));
    const int own = TravelKey();
    in.ok = (b & XINPUT_GAMEPAD_A) || (f && (Key(VK_RETURN) || Key(VK_SPACE) || (own != 'W' && own != 'S' && own != VK_UP && own != VK_DOWN && Key(own))));
    in.back = (b & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START)) ||
              (f && (Key(VK_ESCAPE) || Key(VK_BACK)));
    in.any = in.up || in.down || in.ok || in.back || (b & kMenuPad);
    return in;
}

void Close(bool travelled) {
    g_phase = travelled ? Phase::FadeIn : Phase::Closed;
    g_phaseAt = Now();
    g_holdKeys.Begin(Now());
    if (XINPUT_STATE st{}; input::ControllerHooks::PollRawPad(st)) g_holdPad.Begin(Now());   // v127: with none plugged in nothing would end it for half a second
    menu::UiSound(0);
}

} // namespace

// ---- Game::Update hook -----------------------------------------------------------------------------------
namespace {
using PFN_GameUpdate = void(__fastcall*)(void* self, void* edx, float dt, int arg);
PFN_GameUpdate g_realUpdate = nullptr;
void __fastcall HookUpdate(void* self, void* edx, float dt, int arg) {
    if (Paused()) return;   // the list is open: enemies, timers and physics wait
    // v122: the partner is in a menu: next to no time goes by, but the pause menu still opens.
    g_realUpdate(self, edx, game::Held() ? std::min(dt, 1e-5f) : dt, arg);
}
} // namespace

void Install() {
    if (!game::Ready() || !game::CallsReady()) return;
    void** slot = game::Rva<void*>(game::kRvaGameUpdateSlot);
    if (*slot != game::Rva(game::kRvaGameUpdate)) {
        Log("game update slot differs: checkpoint travel can't pause the game, travel disabled");
        return;
    }
    g_realUpdate = reinterpret_cast<PFN_GameUpdate>(*slot);
    game::PatchPointer(slot, reinterpret_cast<void*>(&HookUpdate));
    Log("game update hooked (travel list pause)");
}

bool ListOpen() { return Paused(); }
std::string KeyName() {
    std::string s;
    if (const int k = TravelKey()) for (wchar_t ch : core::bkeys::Name(k)) s += char(ch);   // (plain letters, all of them)
    return s;
}

void Update() {
    const double now = Now();
    if (now - g_lastScan < 0.004) return;   // both control schemes call this
    g_lastScan = now;
    const auto& c = Cfg();
    g_view.prompt = false;
    g_promptShown = false;
    if (!g_realUpdate || !Wanted(c) || !game::InLevel()) {
        if (!game::InLevel()) g_levelKey = nullptr;
        return;
    }
    void* key = nullptr;
    if (!game::FirstElement(key) || !key) return;
    static uint32_t s_run = 0;
    if (key != g_levelKey || s_run != game::LevelRuns()) { s_run = game::LevelRuns(); NewLevel(key); }
    uint8_t* pl = game::Player();
    float death = -1.f, air = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerDeath, death)) return;
    const bool dying = death >= 0.f;
    if (g_wasDying && !dying) for (auto& p : g_points) p.nextGlow = 0.0;   // effects are cleared on respawn
    g_wasDying = dying;
    if (dying) return;
    Scan();
    game::ReadF(pl + game::kPlayerAirTime, air);
    game::Vec3 me{};
    if (!game::GetPos(me)) return;

    // Level start: the spawn point is in the air; the glow and prompt move to where Santa first lands near it.
    Point& start = g_points.front();
    if (!start.settled) {
        start.still = air <= 0.f && std::fabs(me.y - start.lastY) < 0.01f ? start.still + 1 : 0;
        start.lastY = me.y;
    }
    if (!start.settled && start.still >= 8) {
        const float dx = me.x - start.stand.x, dz = me.z - start.stand.z;
        if (dx * dx + dz * dz < 9.f && me.y <= start.stand.y + 0.5f) {
            start.at = me;
            start.settled = true;
            start.nextGlow = 0.0;
            Log("level start glow placed on the ground (%.1f %.1f %.1f)", double(me.x), double(me.y), double(me.z));
        }
    }

    Glow(now);

    // At a point (on the ground, not dashing): the prompt.
    g_here = -1;
    if (air <= 0.f && !moves::Dash().dashing && !game::Paused() && !menu::IsOpen() && !(Fps() && (!shooter::Playing() || shooter::Frozen() || team::Down()))) {
        for (size_t i = 0; i < g_points.size(); ++i) {
            const Point& p = g_points[i];
            if (i == 0 && !p.settled) continue;
            const float dx = me.x - p.at.x, dz = me.z - p.at.z, dy = me.y - p.at.y;
            const float r = p.radius + 1.2f;
            if (dx * dx + dz * dz <= r * r && std::fabs(dy) < 3.f) { g_here = int(i); break; }
        }
    }
    const bool canTravel = g_here >= 0 && g_points.size() >= 2;
    g_view.prompt = canTravel && g_phase == Phase::Closed;
    g_promptShown = g_view.prompt;

    const WORD pad = moves::PadRaw().wButtons;
    const bool held = (pad & XINPUT_GAMEPAD_Y) || (Focused() && Key(TravelKey()));
    if (g_view.prompt && held && !g_travelHeldPrev && !Holding()) {
        BuildRows();
        g_sel = g_here;
        g_view.sel = g_sel;
        g_phase = Phase::Open;
        g_openedAt = g_phaseAt = now;
        g_needRelease = true;
        menu::UiSound(0);
        Log("list opened at %s (%d points, %d presents left)", g_here == 0 ? "the level start" : "a checkpoint", int(g_points.size()), g_view.left);
    }
    g_travelHeldPrev = held;
}

void OnFrame() {
    const double now = Now();
    // Release hold: keys of the list never reach the game.
    if (Holding()) {
        const bool any = ReadMenuInput().any;
        g_holdKeys.Frame(any, now);
        g_holdPad.Frame(any, now);
    }
    switch (g_phase) {
    case Phase::Closed:
        g_view.fade = 0.f;
        g_view.open = false;
        return;
    case Phase::FadeOut: {
        const float t = float((now - g_phaseAt) / kFadeOut);
        g_view.fade = std::fmin(1.f, t);
        if (t >= 1.f) {
            Teleport(g_sel);
            Close(true);
            g_view.open = false;
        }
        return;
    }
    case Phase::FadeIn: {
        const float t = float((now - g_phaseAt) / kFadeIn);
        g_view.fade = std::fmax(0.f, 1.f - t);
        g_view.open = false;
        if (t >= 1.f) { g_phase = Phase::Closed; g_view.fade = 0.f; }
        return;
    }
    case Phase::Open:
        break;
    }
    g_view.open = true;
    g_view.open_anim = float(std::fmin(1.0, (now - g_openedAt) / 0.18));
    if (!game::InLevel() || menu::IsOpen()) { Close(false); return; }
    const MenuInput in = ReadMenuInput();
    if (g_needRelease) {
        if (!in.any) g_needRelease = false;
        return;
    }
    const int dir = in.up ? -1 : in.down ? 1 : 0;
    if (dir != 0 && (dir != g_navDirPrev || now >= g_navRepeatAt)) {
        g_navRepeatAt = now + (dir != g_navDirPrev ? 0.35 : 0.12);
        const int n = int(g_view.rows.size());
        g_sel = ((g_sel + dir) % n + n) % n;
        g_view.sel = g_sel;
        menu::UiSound(3);
    }
    g_navDirPrev = dir;
    if (in.back) { Close(false); return; }
    if (in.ok) {
        if (g_sel == g_here) { Close(false); return; }
        g_phase = Phase::FadeOut;
        g_phaseAt = now;
        menu::UiSound(0);
    }
}

WORD HiddenPadButtons() {
    WORD m = 0;
    if (g_promptShown) m |= XINPUT_GAMEPAD_Y;
    if (g_phase != Phase::Closed || g_holdPad.On()) m |= kMenuPad;
    return m;
}

static bool ListKey(uint8_t dik) {
    switch (dik) {
    case kDikEsc: case kDikE: case kDikEnter: case kDikNumEnter: case kDikSpace: case kDikBack:
    case kDikUp: case kDikDown: case kDikW: case kDikS: case 0xC5:   // Pause
        return true;
    default:
        return false;
    }
}
bool KeyHidden(uint8_t dik) {
    if (g_promptShown && dik == kDikE && !Fps()) return true;
    return (g_phase != Phase::Closed || g_holdKeys.On()) && ListKey(dik);
}
void FeedKeys(const uint8_t* raw) {
    bool down = false;
    for (int k = 0; k < 256; ++k) down |= (raw[k] & 0x80) && ListKey(uint8_t(k));
    g_holdKeys.Read(down, Now());
}
void FeedPad(WORD raw) { g_holdPad.Read((raw & kMenuPad) != 0, Now()); }
bool BlocksPause() { return g_phase != Phase::Closed || Holding(); }

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=travel / prompt shows sample views.
const View* PreviewView() {
    static const View* pv = [] () -> const View* {
        char buf[32]{};
        if (!GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf)) return nullptr;
        static View v;
        if (strstr(buf, "travel")) {
            v.open = true;
            v.open_anim = 1.f;
            v.rows = { { core::kDefinitive ? "Level Start" : "Level start", 2, false }, { "Checkpoint 1", 0, false }, { "Checkpoint 2", 3, true }, { "Checkpoint 3", 1, false } };
            if (strstr(buf, "travel9")) for (int i = 4; i < 11; ++i) v.rows.push_back({ "Checkpoint " + std::to_string(i), i % 3, false });
            v.sel = strstr(buf, "travel9") ? 9 : 1;
            v.left = 9;
            v.ahead = 3;
            return &v;
        }
        if (strstr(buf, "prompt")) { v.prompt = true; return &v; }
        return nullptr;
    }();
    return pv;
}

const View& Get() {
    if (const View* pv = PreviewView()) return *pv;
    return g_view;
}

} // namespace scit::gameplay::travel
