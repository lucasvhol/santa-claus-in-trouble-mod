#include "core/weapon_view.hpp"
// See shooter.hpp.
#include "shooter/shooter.hpp"
#include "gameplay/random_chapter.hpp"
#include "random/hard_version.hpp"

#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "core/score_guard.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/team.hpp"
#include "gameplay/travel.hpp"
#include "menu/native_menu.hpp"
#include "shooter/attack_art.hpp"
#include "shooter/sfx.hpp"
#include "shooter/surface.hpp"
#include "shooter/enemy_brain.hpp"
#include "shooter/fights.hpp"
#include "shooter/duo_math.hpp"
#include "shooter/creature_pose.hpp"
#include "shooter/guard.hpp"

#include <windows.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <functional>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace scit::shooter {
namespace {

using diagnostics::LogLevel;
using math::V2;
using math::V3;

void Log(const char* fmt, ...) {
    char b[400];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "blizzard", "%s", b);
}
double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
bool Focused() {
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}
bool Key(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
// v80: the key the player gave an action (Blizzard > Keys).
namespace bk = core::bkeys;
int KeyOf(int action) { return core::PluginMain::Instance().GetConfig().blizzard_keys.v[action]; }
bool Bound(int action) { const int vk = KeyOf(action); return vk != 0 && Key(vk); }
// The arrow keys walk as well, unless the player gave that arrow to something.
bool Arrow(int vk) { return bk::Clash(core::PluginMain::Instance().GetConfig().blizzard_keys.v, -1, vk) < 0 && Key(vk); }
bk::Swap g_swap;
double g_flourishAt = -1.0;           // v80: the cane's trick as it is drawn began then (-1: none)
int g_inspectStyle = 0;
int g_trick = 0;                      // the weapon before this one
int32_t g_savedJump = 0, g_savedJumpAlt = 0;
bool g_hidJump = false;

// The game's input manager ([scheme + 4]): one counter per mouse button from +0x1A4 (left, right, middle; > 0 = held),
// the mouse's way since the last read at +0x1E8 (x) and +0x1EC (y), already times the game's own factor at +0x4BC, and
// the wheel's steps at +0x1D4 (0x611D63 .. 0x611F41). The keyboard scheme (0x42BA60) jumps on a left click, runs on
// the right button and turns by x.
constexpr uint32_t kMgrLeft = 0x1A4, kMgrRight = 0x1A8, kMgrMouseX = 0x1E8, kMgrMouseY = 0x1EC, kMgrWheel = 0x1D4, kMgrMouseScale = 0x4BC;
// The camera's look-at (0x4765E0, thiscall on camera + 0x20, eye and target, ret 8): it works out yaw, pitch and
// distance, and everything drawn afterwards takes the camera from there.
constexpr uint32_t kRvaLookAt = 0x765E0;
constexpr uint8_t kLookAtSig[12] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x8B, 0x55, 0x0C, 0x56, 0x8B, 0xF1 };
constexpr uint32_t kSetJumpRepeat = 0x88;        // JumpRepeatMinDelay (0.5 s in character.txt)
constexpr float kStep = 1.f / 60.f;

// ---- state ----
bool g_on = false, g_armed = false;
int g_startEpisode = 1, g_startLevel = 1, g_startTries = 0;   // v68
double g_beganAt = 0.0;
math::Tune g_tune;
math::View g_view;
V2 g_vel, g_wish, g_meant;
bool g_jumpHeld = false, g_jumpPad = false, g_fireHeld = false, g_firePrev = false;
bool g_grounded = false, g_wasGrounded = false;
math::Moves g_moves;                       // v83: the dodge dash and the slide
bool g_dashAsk = false, g_slideAsk = false, g_ledgeUsed = false;
unsigned g_moveLogs = 0;
float g_groundTime = 0.f;
float g_vy = 0.f;
V2 g_carry;                                      // v58: what the platform under him adds (m/s)
float g_carryAge = 10.f;
bool g_onBoard = false;
int g_boardLogs = 0;
long g_mouseX = 0, g_mouseY = 0;                 // counts not used yet
int32_t g_savedLeft = 0, g_savedRight = 0, g_savedX = 0;
bool g_hid = false;
float g_mouseScale = 1.f;
double g_lastInput = 0.0;
int g_health = math::kHealth, g_armour = 0;
unsigned g_kicks = 0;      // v58: counts the shots; each kicks a little differently
double g_protectUntil = 0.0, g_hurtAt = -10.0, g_hitAt = -10.0, g_shotAt = -10.0, g_nextShot = 0.0, g_landAt = -10.0;
bool g_lastHitKilled = false;
math::Gun g_gun = math::Gun::Pistol, g_wantGun = math::Gun::Pistol;
math::Gun g_previewGun = math::Gun::Count;   // v67: the one shown in the settings' panel (Count: none)
math::Kit g_kit;
constexpr int kLastGun = int(math::Gun::Star);
uint32_t g_met[int(enemy::Role::Count)] = {}, g_flinches = 0, g_blastJumps = 0, g_returns = 0;
struct Downed { uint8_t* elem; V3 at; double when; };
int g_extraMade = 0;                             // v77 Extra creatures: set down in this level so far
float g_extraWait = 10.f;                        // s until the next look for one
struct Extra { uint8_t* elem; double since; V3 home; };
std::vector<Extra> g_extraAlive;                 // those of them still about
std::vector<uint8_t*> g_shades;                  // v69 Nightmare: those that came back once
std::vector<Downed> g_downed;                    // v58: shot, and when: they come back
struct Shot { V3 pos, vel; math::Gun gun; float age; std::vector<uint8_t*> done; V3 offset{}; bool seen=true; bool theirs=false; };   // v125 theirs: the partner's, only to be seen
std::vector<Shot> g_flying;
// v68: what creatures throw (see StepThrown)
struct Thrown { V3 pos, vel; float age, life, grav, radius; int kind, damage; uint8_t* from; bool back, seen; float burst; int volley = 0; bool roll = false; int hp = 0; float floorY = 0.f; bool floor = false, cued = false, heard = false; bool quill = false; std::array<V3, 10> path{}; int paths = 0; uint32_t id = 0; bool theirs = false; };   // v125: its number, and whether the partner's game threw it   // v102 quill: the hedgehog's; path: where a rolling one was on the ground   // v83: the ground under it (its shadow), and whether its moment was rung   // v71: one of three; a snowball that rolls and can be shot apart
std::vector<Thrown> g_thrown;
struct GameBall { uint8_t* elem; uint8_t* thrower; bool red; V3 pos, vel; bool here; };
std::vector<GameBall> g_gameBalls;
V2 g_backWay{};             // v114: which way what touched him throws him
bool g_backAsk = false;
unsigned g_heldLogs = 0;
struct Post { uint8_t* elem; float wait; bool here; guard::Temper temper; float aim = -1.f, aimLen = 1.f; pose::Heave what = pose::Heave::Throw; bool near_ = false; };   // aim, v116: s until its attack; v117: what it winds up for
// v71: every kind has an attack of its own beside the snowball, and each asks for one thing: the parry or his feet.
struct Zone { V3 at; float radius, age, warn, life; int kind, damage; bool hit; float grow, tick; bool seen = true; bool cued = false; float ground[24]{}; float here[24]{}; int probe = 0; };   // v102: of a wave: how high the ground is round it (m), and whether there is any
bool g_flat = false;
std::vector<Zone> g_zones;
struct Act { uint8_t* elem; float wait; V3 last; bool air, here; float tell = 0.f; int told = 0; };   // v77 tell: s until what it began happens
struct Tell { V3 at; bool red; float in = 1.f; };   // v78 in: s until it happens (the mark swells just before)               // v77: over a creature about to act: blue = parry it, red = get away
std::vector<Tell> g_tells;
std::vector<Act> g_acts;
struct Later { float in; gameplay::creature_ai::TossEvent e; int volley; };
std::vector<Later> g_later;
int g_volleyId = 0, g_volleyOf = 0, g_volleyN = 0, g_arrivedVolley = 0, g_heardVolley = 0;
unsigned g_alt = 0, g_actLogs = 0;
void* g_ctl = nullptr;
bool GroundY(V3 p, float& y) {
    game::ray::Hit hit;
    if (!g_ctl || !game::ray::Usable() || game::ray::Cast(g_ctl, p.x, p.y + 0.8f, p.z, 0.f, -1.f, 0.f, 10.f, hit) != 1) return false;
    y = p.y + 0.8f - hit.dist;
    return true;
}
void AddZone(V3 at, float radius, float warn, float life, int kind, int damage, float grow = 0.f) {
    float y = at.y;
    if (GroundY(at, y)) at.y = y;
    else if ((kind == 1 || kind == 3) && g_ctl && game::ray::Usable()) return;
    if (g_zones.size() >= 28) return;
    g_zones.push_back({ at, radius, 0.f, warn, life, kind, damage, false, grow, 0.f });
    if (kind == 2) for (float& h : g_zones.back().here) h = 1.f;
    if (kind==2 || !g_ctl || !game::ray::Usable()) return;
    // Probe once per stationary zone. A gap or a step to another platform cuts the marking.
    for (int j=0;j<24;++j) {
        const float a=float(j)*6.2831853f/24;
        const V3 edge{at.x+radius*std::cos(a),at.y,at.z+radius*std::sin(a)};
        float height=0;
        g_zones.back().ground[j]=GroundY(edge,height) && std::fabs(height-at.y)<.55f ?
            (height-at.y)/radius : 99.f;
    }
}
// v102: the wave is snow on the ground: four places of its ring are looked at each picture, all round in a tenth of a
// second. Where the ground ends the wave ends too (what it does to him is as it was).
void WaveGround(Zone& z, float r, float dt) {
    if (!g_ctl || !game::ray::Usable()) return;
    for (int n = 0; n < 4; ++n) {
        const int j = z.probe++ % 24;
        const float a = float(j) * 6.2831853f / 24.f, out = r + 0.4f;
        float y = 0.f;
        const bool there = GroundY({ z.at.x + out * std::cos(a), z.at.y + 0.4f, z.at.z + out * std::sin(a) }, y) && std::fabs(y - z.at.y) < 1.1f;
        if (there && z.here[j] < 0.05f) z.ground[j] = y - z.at.y;
        if (there) z.ground[j] += (y - z.at.y - z.ground[j]) * 0.6f;
        z.here[j] = std::clamp(z.here[j] + (there ? 1.f : -1.f) * std::max(0.35f, 24.f * dt), 0.f, 1.f);
    }
}
std::vector<Post> g_posts;
double g_parryAt = -10.0, g_metAt = -20.0, g_deathAskAt = -1.0;   // v105 g_metAt: when the last parry met something
uint8_t* g_openElem = nullptr;   // v72: parried: the next hit on it counts double, until g_openUntil
double g_openUntil = 0.0;
float g_killHeightWas = 0.f;
unsigned g_throwLogs = 0, g_parries = 0;
constexpr float kParryWindow = math::kParryWindow, kParryRest = 0.80f, kParryReach = 3.2f;
// v83: "now": rung once when a gold thing is as far from him as the tight parry is long.
void Cue() { sfx::Play(sfx::Id::Ammo, 0.55f, 1.9f); }
// v108: a hit is heard: 1 a hit, 2 in the head, 3 the last one (voice::Mark).
void HitSound(int cue) {
    if (cue > 0) sfx::Voice(voice::kMarks, cue == 3 ? voice::Kill : cue == 2 ? voice::Head : voice::Hit);
}
Blast g_blasts[6];
int g_blastAt = 0;
int g_presentsSeen = -1;
double g_barAt = -10.0, g_noteAt = -10.0;
char g_note[48] = {};
bool g_noteBig = false;
int g_wheel = 0;
bool g_padPrev = false, g_padNext = false;
uint32_t g_keysPrev = 0;
math::Rng g_rng;
int g_shotsQueued = 0;
// v61: a creature shot goes down before it is gone: thrown back from him and sinking into the snow.
struct Falling { uint8_t* elem; V3 from, ball; V2 dir; float t, back, sink, speed; bool pop; enemy::Role role; bool over = false; guard::Edge edge{}; float yaw = 0.f; };   // v113 over: off an edge
std::vector<Falling> g_fall;
struct Flake { V3 origin, velocity; float born, life, size, gravity; int kind; float curl; };
Flake g_flakes[64]{};
unsigned g_nextFlake = 0;
struct Splatter { V3 at, off; float size, born; bool minor; int seed; };   // v103: snowballs where they met something
constexpr float kSplatTime = 1.1f, kShatterTime = 0.95f;
Splatter g_splats[12]{};
unsigned g_nextSplat = 0;
// v104: his own shots, seen: where they left the muzzle, where they met the level or a creature, and the snow of a slide
// (drawn by shot_fx.inc).
struct Fired { V3 at, way, along; float born = -100.f; math::Gun gun = math::Gun::Count; int seed = 0; };
Fired g_fired[6]{};
unsigned g_nextFired = 0;
struct Impact { V3 at, n; float born = -100.f, size = 1.f, floorY = -1e9f, much = 1.f; int what = 0, seed = 0; float tint[3] = { 1, 1, 1 }; bool creature = false, head = false, minor = false; void* elem = nullptr; };
Impact g_impacts[24]{};
unsigned g_nextImpact = 0;
struct Furrow { V3 at, way; float born = -100.f; int what = 0, seed = 0; float tint[3] = { 1, 1, 1 }; };
Furrow g_furrows[16]{};
unsigned g_nextFurrow = 0;
constexpr float kMetTime = 0.60f, kBitsTime = 0.95f, kFurrowTime = 0.70f, kFlashTime = 0.52f;
double g_dashAt = -10.0;
V2 g_dashWay{ 0.f, 1.f };
constexpr float kFallTime = 0.5f;
// What one shot did to those that survived it, so that a whole load of the shotgun counts as one hard hit.
struct ShotHit { uint8_t* elem; enemy::Role role; int damage; bool head = false; };
std::vector<ShotHit> g_shotHits;
float g_knock = 0.7f;                            // m the one that goes down now is thrown back
// Those about to strike, for the marks around the crosshair (gathered a few times a second).
struct Threat { V3 at; bool striking; float top = 1.f, in = 9.f; };
Threat g_threats[8];
int g_threatCount = 0;
float g_threatWait = 0.f;
float g_hurtYaw = 0.f;                           // where the last hit came from (a yaw, degrees)
double g_dryAt = -10.0, g_activeAt = 0.0, g_deadAt = -10.0;
bool g_struck = false;                           // the sack's last swing met something
// v62: how the weapons handle (shooter_math.hpp Feel).
int g_spray = 0;                                 // shots in the spray that is going
float g_punchUp = 0.f, g_punchSide = 0.f;        // degrees the view is off by the shots; comes back by itself
float g_shotSpread = 0.f;                        // the cone of the shot that is queued
double g_reloadAt = -1.0;                        // when the change of the clip began; < 0: none
// v64
double g_inspectAt = -1.0;                       // when he began to look his weapon over (F / Y); < 0: he is not
double g_meleeDue = -1.0;                        // when the knife's attack arrives; < 0: none on its way
bool g_stab = false;                             // ... and that it is the hard one
float g_swayVX = 0.f, g_swayVY = 0.f;            // the weapon's lag behind his turning is a spring: how fast it moves
int g_zoomWant = 0;                              // the scope: 0 down, 1 near, 2 far
float g_zoomK = 1.f;                             // the share of the view's angle right now (1: no scope)
double g_scopeAt = 0.0, g_scopeDownUntil = 0.0;  // since when it is up; down while the bolt is worked
bool g_aimPrev = false;
bool g_lastHitHead = false;
uint32_t g_heads = 0;
// The weapon this level holds, lying in the world, and the boxes the creatures leave.
struct Pick { bool on = false, taken = false, tried = false, seen = false; V3 at; math::Gun gun = math::Gun::Count; };
Pick g_pick;
Hud::Mark g_marks[48];                           // where shots met the level; they fade
int g_markAt = 0;
constexpr float kMarkLife = 8.f;
struct Box { V3 at; math::Ammo kind; int count; float age; bool seen; };
std::vector<Box> g_boxes;
size_t g_boxLook = 0;
constexpr float kBoxLife = 45.f, kTakeFrom = 2.3f;
// The eye and the view the last picture was drawn with (the camera's), for what lies in the world.
V3 g_camEye;
math::View g_camView;
void* g_level = nullptr;
bool g_dying = false;
std::unordered_map<uint8_t*, int> g_hp;
Tracer g_tracers[24];
int g_tracerAt = 0;
int g_deferHitCue = -1;                          // -1: play hit cue at once; 0..3: deferred highest cue for the active shot
uint32_t g_shots = 0, g_hits = 0, g_kills = 0;
// v78: the same per weapon (shots, shots that met a creature, creatures down), for the log: which weapon misses.
uint32_t g_gunShots[int(math::Gun::Count)] = {}, g_gunMet[int(math::Gun::Count)] = {}, g_gunKills[int(math::Gun::Count)] = {};
// v78: what the shot being fired added to the view. The shot itself goes where the view was before it: its own kick
// was already in the aim (the icicle flew 1.7 degrees over what the scope was on, 60 cm at 20 m).
float g_shotPunchUp = 0.f, g_shotPunchSide = 0.f;
// v78: openings. A hedgehog that has just uncurled, a brute that has just run past: for a moment a hit counts more.
struct Opening { V3 last; V2 dir; bool busy = false; double until = 0.0; bool here = true; };
std::unordered_map<uint8_t*, Opening> g_openings;
double g_weakNoteAt = -10.0;
std::vector<V3> g_glints;                        // v78: weak spots, shown through the scope only
// The weapon's motion.
float g_bob = 0.f, g_bobAmount = 0.f, g_swayX = 0.f, g_swayY = 0.f, g_time = 0.f, g_raise = 0.f;
float g_turnX = 0.f, g_turnY = 0.f;              // degrees turned since the last picture
// The eye between physics steps.
float g_ahead = 0.f;                             // s the picture is ahead of the last step
uint32_t g_lastSteps = 0;
double g_cameraAt = 0.0;
// JumpRepeatMinDelay as the game had it.
uint8_t* g_settings = nullptr;
float g_jumpRepeat = 0.5f;

// The exit was reached (the byte the game's own update reads, world + 0x1C4): the level's summary is coming.
bool Finished() {
    auto* world = static_cast<uint8_t*>(game::World());
    uint32_t v = 0;
    return world && game::ReadU32(world + 0x1C4, v) && (v & 0xFF) != 0;
}

// The mouse's counts as they come: the game multiplies them by its own factor and cuts off the rest, which loses the
// slow, exact moves an aim needs. While the mode is played the factor is 1.
uint8_t* g_scaleAt = nullptr;
float g_scaleWas = 1.f;
void MouseScale(uint8_t* manager, bool plain) {
    if (plain && manager && !g_scaleAt) {
        float v = 0.f;
        if (!game::ReadF(manager + kMgrMouseScale, v) || !(v > 0.01f && v < 100.f)) return;
        g_scaleAt = manager + kMgrMouseScale;
        g_scaleWas = v;
        game::WriteF(g_scaleAt, 1.f);
        static bool logged = false;
        if (!logged) { logged = true; Log("the game's mouse factor is %.3f; 1 while aiming", double(v)); }
    } else if (!plain && g_scaleAt) {
        game::WriteF(g_scaleAt, g_scaleWas);
        g_scaleAt = nullptr;
    }
}

// ---- a level's own count, and the bests (scit-blizzard.ini beside the game) ----
struct LevelCount { bool counted = false; int creatures = 0; uint32_t shots = 0, hits = 0, kills = 0; float time = 0.f; bool done = false; };
LevelCount g_lvl;
Summary g_summary;
bool g_trial=false;
enemy::WarningGap g_gap;
int g_episode = 0, g_levelNo = 0;
fights::Level g_fights;       // v112: creatures that stand together; the last one down pays
int g_countsAs = 0;   // v75: a chapter of the mod (episode 6) stands for this chapter: its weapons, its creatures' health
int Chapter() { return g_episode > 5 && g_countsAs ? g_countsAs : g_episode; }
std::wstring RecordsPath() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring p(exe);
    const size_t cut = p.find_last_of(L"\\/");
    return (cut == std::wstring::npos ? std::wstring() : p.substr(0, cut + 1)) + L"scit-blizzard.ini";
}

int g_recordsTurn = 0;        // goes up when something was written there

bool Alive() {
    uint8_t* pl = game::Player();
    float death = -1.f;
    return pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
}

void Note(bool big, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(g_note, sizeof g_note, fmt, ap);
    va_end(ap);
    g_noteBig = big;
    g_noteAt = Now();
}

void Select(math::Gun g) {
    if (g != g_wantGun && g_kit.have[int(g)] && !math::Ready(g_kit, g)) {   // v61: his, and empty: a click, and he is told
        Note(false, "%s: empty", math::Def(g).name);
        g_dryAt = Now();
        game::Vec3 at{};
        game::GetPos(at);
        (void)at;
        sfx::Voice(int(g), voice::Dry);
        return;
    }
    if (g == g_wantGun || !math::Ready(g_kit, g)) return;
    g_wantGun = g;
    g_reloadAt = -1.0;   // v62: a change of weapon breaks off a change of clip, and the scope comes down
    g_inspectAt = g_meleeDue = g_flourishAt = -1.0;
    g_zoomWant = 0;
    g_barAt = Now();
}

// A present was found: the mode's pickup.
void Found() {
    const math::Found f = math::FindPresent(g_kit, g_armour);
    if (f.armour) Note(false, "Armour %d", f.armour);
}

// v64: `clear`: nothing stands between it and him right now (asked in his own move, where the rays are); `up` >= 0: it
// has broken off and climbs back from `upFrom`.
// v69: `over` 0 .. 1: on its way from its path (`real`) to a place above him with a free line (`home`); 2: there.
// `warn` 0 .. 1: hovers facing him before stooping; `yaw` tracks flight velocity cleanly with both kElemYaw and kElemYawTo.
struct Bird {
    uint8_t* elem = nullptr;
    V3 home{}, to{}, real{}, origPrev{}, origTarget{}, upFrom{}, lastPos{};
    float speed = 0.f, origYaw = 0.f, yaw = 0.f, side = 1.f, groundY = 0.f;
    float t = 0.f, len = 1.8f, over = -1.f, warn = -1.f, up = -1.f, trailWait = 0.f;
    bool clear = true, hasGround = false;
    float warnLen = enemy::kRavenWarn, climb = 0.f, lean = 0.f;   // v117: s it rears up; how steeply it goes and how far it leans into the curve, for its pose
    bool heard = false;
    float There() const { return (warn >= 0.f && warn < 1.f ? (1.f - warn) * warnLen : 0.f) + (0.5f - t) * len; }   // s until it is at him
};
// v117: a snowman winding up, or settling again after it
struct Heaving { uint8_t* elem; pose::Heave what; float t, len; bool mate = false; };   // v125 mate: at the partner
std::vector<Heaving> g_heaves;
// v118: everyone else in the middle of a movement of our own (creature_pose.hpp): what it shows now, and where its clip is.
struct Moving { uint8_t* elem; pose::Beast beast; pose::Walker now{}; float clip = 0.f; pose::Act act = pose::Act::None, last = pose::Act::None; float after = 9.f, left = 0.f; bool here = true; };
std::vector<Moving> g_moving;
guard::Arrivals g_arrivals;
unsigned g_soundLogs = 0;
guard::Turns g_turns;
struct NoLine { uint8_t* elem; int count; };
std::vector<NoLine> g_birdNoLine;
unsigned g_birdLifts = 0;
std::vector<Bird> g_birds;
float g_birdRest = 0.f, g_birdLook = 0.f;
uint8_t* g_birdShot = nullptr;   // v116: the one he shot at and did not hit
uint32_t g_dives = 0, g_divesOff = 0, g_divesNot = 0;
uint32_t g_walled = 0;
// The one that would dive next: its line to him is looked at first. state: 0 none, 1 asked, 2 free, 3 not free.
struct BirdAsk { uint8_t* elem = nullptr; V3 home; int state = 0; bool lifted = false; };
BirdAsk g_birdAsk;
struct Shy { uint8_t* elem; float left; };   // found walled in: not asked again for a while
std::vector<Shy> g_birdShy;

// v113 (guard.hpp)
unsigned g_over = 0;                              // thrown over an edge
double g_dashBackAt = -10.0, g_kickUntil = -10.0;
std::vector<uint8_t*> g_kicked;                   // in this slide
struct Pushed { uint8_t* elem; double at, stunned; };
std::vector<Pushed> g_pushed;                     // by the pistol, and when

void DuoReset();
void ResetForLevel() {
    DuoReset();
    g_vel = g_wish = g_meant = {};

    g_flourishAt = -1.0;
    g_presentsSeen = -1;
    g_hp.clear();
    g_downed.clear();
    g_extraMade = 0; g_extraWait = 10.f; g_extraAlive.clear();
    g_shades.clear();
    gameplay::creature_ai::ClearShades();
    g_fall.clear();
    for (auto& f : g_flakes) f.life = 0.f;
    for (auto& s : g_splats) s.born = 0.f;
    for (auto& f : g_fired) f.born = -100.f;
    for (auto& i : g_impacts) i.born = -100.f;
    for (auto& w : g_furrows) w.born = -100.f;
    g_dashAt = g_dashBackAt = g_kickUntil = -10.0;
    g_pushed.clear(); g_kicked.clear();
    g_nextFlake = 0;
    g_boxes.clear();
    g_birds.clear();   // (another level: its things are gone with it)
    g_birdAsk = {};
    g_birdShy.clear();
    g_birdRest = 3.f;
    g_birdShot = nullptr;
    g_heaves.clear();
    g_moving.clear();
    g_arrivals = {};
    g_turns = {};
    g_pick = {};
    g_spray = 0;
    g_punchUp = g_punchSide = 0.f;
    g_reloadAt = -1.0;
    g_zoomWant = 0;
    g_shotHits.clear();
    g_threatCount = 0;
    g_lvl = {};
    g_fights = {};
    g_lvl.shots = g_shots; g_lvl.hits = g_hits; g_lvl.kills = g_kills;   // where the mode's counts stood
    g_summary = {};
    g_flying.clear();
    g_thrown.clear();
    g_posts.clear();
    g_zones.clear(); g_acts.clear(); g_later.clear();
    g_gameBalls.clear();
    g_parryAt = -10.0; g_metAt = -20.0;
    for (auto& b : g_blasts) b.age = 10.f;
    g_shotsQueued = 0;
    g_health = std::max(g_health, math::kHealth);
    g_protectUntil = Now() + 1.5;
    g_view.pitch = 0.f;
    g_raise = 0.f;
    for (auto& t : g_tracers) t.age = 10.f;
    for (auto& m : g_marks) m.age = 100.f;
    if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_view.yaw);
}

void RestoreSettings() {
    if (g_settings && g_settings == game::CharSettings()) game::WriteF(g_settings + kSetJumpRepeat, g_jumpRepeat);
    g_settings = nullptr;
}

void Leave(const char* why) {
    if (!g_on) return;
    g_on = g_armed = false;
    RestoreSettings();
    MouseScale(nullptr, false);
    core::PluginMain::Instance().SetShooterMode(false);
    surface::Stop();
    Log("left (%s): %u shots, %u hits, %u creatures down, %u flinches, %u blast jumps", why, g_shots, g_hits, g_kills, g_flinches, g_blastJumps);
    for (int g = 0; g < int(math::Gun::Count); ++g)   // v78: which weapon misses, which one kills
        if (g_gunShots[g]) Log("  %s: %u shots, %u met a creature, %u down", math::Def(math::Gun(g)).name, g_gunShots[g], g_gunMet[g], g_gunKills[g]);
}

void AddTracer(V3 from, V3 to) {
    static int seed = 0;
    g_tracers[g_tracerAt] = { from, to, 0.f, g_gun, ++seed };
    g_tracerAt = (g_tracerAt + 1) % 24;
}

V3 Eye() {
    game::Vec3 f{};
    game::GetPos(f);
    return { f.x, f.y + math::kEyeHeight - math::kSlideDuck * math::Duck(g_moves), f.z };   // v83: low in a slide
}

// v62: where the weapon really points: the view, lifted and turned by the shots, and wandering a little behind a scope.
int ZoomNow() { return g_gun == math::Gun::Icicle && g_wantGun == g_gun && g_reloadAt < 0.0 && Now() >= g_scopeDownUntil ? g_zoomWant : 0; }
float MoveShare() {
    const float run = std::max(1.f, game::MoveSpeed()) * g_tune.run;
    return std::min(1.f, math::Len(g_vel) / run);
}
math::View Aim() {
    math::View v = g_view;
    v.pitch += g_punchUp;
    v.yaw += g_punchSide;
    if (ZoomNow() > 0) {
        const V2 sway = math::Sway(float(Now() - g_scopeAt), g_grounded ? MoveShare() : 1.f, g_time);
        v.yaw += sway.x * math::kZoom[ZoomNow()] * 2.5f;
        v.pitch += sway.z * math::kZoom[ZoomNow()] * 2.5f;
    }
    v.pitch = std::clamp(v.pitch, -math::kPitchLimit, math::kPitchLimit);
    v.yaw = math::WrapDeg(v.yaw);
    return v;
}
void StartReload() {
    if (g_reloadAt >= 0.0 || !math::CanReload(g_kit, g_gun) || g_wantGun != g_gun || g_raise < 0.9f) return;
    g_reloadAt = Now();
    g_inspectAt = -1.0;
    g_zoomWant = 0;
    game::Vec3 at{};
    game::GetPos(at);
    (void)at;   // v67: its sounds come step by step (ReloadSounds)
}

// ---- creatures as targets ----
bool ReadPos(const uint8_t* at, V3& out) { return game::ReadF(at, out.x) && game::ReadF(at + 4, out.y) && game::ReadF(at + 8, out.z); }
void WritePos(uint8_t* at, V3 v) { game::WriteF(at, v.x); game::WriteF(at + 4, v.y); game::WriteF(at + 8, v.z); }
bool IsFalling(const uint8_t* elem) {
    for (const Falling& f : g_fall) if (f.elem == elem) return true;
    return false;
}
struct Target { uint8_t* elem; uint32_t flags; V3 ball[2]; float radius[2]; enemy::Role role; };
void Targets(std::vector<Target>& out) {
    out.clear();
    game::ForEachElement([&](const game::Element& e) {
        if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
        if (!game::IsCreatureType(e.type)) return true;
        if (IsFalling(e.elem)) return true;
        Target t{ e.elem, e.flags, {}, {}, enemy::Role::Rusher };
        float r0 = 0.f, r1 = 0.f, y0 = 0.f, y1 = 0.f;
        game::ReadF(e.type + 0xF4, r0); game::ReadF(e.type + 0xF8, r1);
        game::ReadF(e.type + 0xFC, y0); game::ReadF(e.type + 0x100, y1);
        if (!(r0 > 0.05f && r0 < 10.f)) r0 = 0.6f;
        uint32_t id = 0;
        game::ReadU32(e.type + game::kTypeId, id);
        t.role = enemy::RoleOf(gameplay::brain::KindOf(id), e.behaviour == 12);
        t.ball[0] = { e.pos.x, e.pos.y + y0, e.pos.z };
        t.radius[0] = r0 + 0.12f;                          // a little kind
        t.ball[1] = { e.pos.x, e.pos.y + y1, e.pos.z };
        t.radius[1] = r1 > 0.05f && r1 < 10.f ? r1 + 0.12f : 0.f;
        out.push_back(t);
        return true;
    });
}

// v67: how much show the player wants (Mod Options > Blizzard > Effects): 1 full, less for soft and minimal.
#include "shooter/duo.inc"   // v125: two players
float Fx() {
    const int e = core::PluginMain::Instance().GetConfig().blizzard_effects;
    return e <= 0 ? 1.f : e == 1 ? 0.55f : 0.25f;
}
// v103: the creatures' attacks have settings of their own: how much loose snow, smoke, feathers and sparks; how large the
// marks over them are; how large the gold "now" is. What hurts and where it lands is always drawn whole.
float CreatureFx() {
    const int e = core::PluginMain::Instance().GetConfig().blizzard_creature_fx;
    return e <= 0 ? 1.f : e == 1 ? 0.5f : 0.2f;
}
float MarkSize() { const int e = core::PluginMain::Instance().GetConfig().blizzard_marks; return e <= 0 ? 1.f : e == 1 ? 0.62f : 0.f; }
float StarSize() { const int e = core::PluginMain::Instance().GetConfig().blizzard_parry_star; return e <= 0 ? 1.f : e == 1 ? 0.6f : 0.f; }
void AddSplat(V3 at, V3 off, float size, bool minor) {
    g_splats[g_nextSplat % 12] = { at, off, size, g_time + 1.f, minor, int(g_nextSplat) };   // (born 0: none)
    ++g_nextSplat;
}
float HitFxScale() {
    const int e = core::PluginMain::Instance().GetConfig().blizzard_hit_effects;
    return e <= 0 ? 1.f : e == 1 ? 0.5f : e == 2 ? 0.25f : 0.f;
}
void Burst(V3 at, int n, enemy::Role role = enemy::Role::Count, bool special = false, bool shotImpact = false) {
    const float base = shotImpact ? Fx() : CreatureFx();
    const float hitScale = shotImpact ? HitFxScale() : 1.f;
    const float amount = base * hitScale;
    if (amount <= 0.001f) return;
    const int count = int(float(n*3+2)*amount);
    const bool flying = role == enemy::Role::Flyer;
    const float spread = role == enemy::Role::Brute ? 4.f : role == enemy::Role::Roller ? 3.3f : 2.2f;
    const float sizeScale = shotImpact ? (0.55f + 0.45f * hitScale) : 1.f;
    for (int i=0; i<count; ++i) {
        const float a = 2.4f*float(g_nextFlake%97);
        const float h = float((g_nextFlake*7)%11)*.1f;
        const bool ring=role==enemy::Role::Brute && i%2==0;
        const bool spray=role==enemy::Role::Thrower;
        const float speed = ring?4.7f:spread*(1.f-.65f*h);
        const float lift = role == enemy::Role::Leaper ? 5.f : role == enemy::Role::Roller ? 1.4f : 3.f;
        const int kind = (special && (!shotImpact || hitScale > 0.5f) && i%3 == 0) ? 19 : flying ? 22 :
                         role == enemy::Role::Thrower || i%4 == 1 ? 21 : 20;
        const float vertical=ring?.45f:flying?1.4f+h:.6f+lift*h;
        const float size=(kind==19?.15f:ring?.13f:.088f)*(.7f+h)*sizeScale;
        const float curl=flying?.19f:spray?.035f:0.f;
        g_flakes[g_nextFlake++%64] = {at,{speed*std::cos(a),vertical,speed*std::sin(a)},
            g_time,ring?.24f:.31f+.22f*h+(flying?.25f:0.f),size,ring?4.f:flying?6.f:15.f,kind,curl};
    }
    // SpawnPresentSparkle creates the bright pink/white fog burst. Never force it on Minimal/Reduced/Off.
    // v103: what a creature's attack throws up is snow; the pink fog of a present is left to the presents.
    const int sparkles = !shotImpact && afx::Ready() ? 0 : shotImpact
        ? (hitScale >= 0.99f && base >= 0.99f ? std::max(1, int(std::lround(float(n) * amount))) : hitScale >= 0.5f ? int(std::floor(float(n) * amount * 0.5f)) : 0)
        : (base >= 0.5f ? std::max(1, int(std::lround(float(n) * base))) : 0);
    for (int i = 0; i < sparkles; ++i) {
        const float a = float(i) * 2.0944f;
        const float r = i ? 0.35f : 0.f;
        game::SpawnPresentSparkle({ at.x + std::cos(a) * r, at.y + 0.15f * float(i % 2), at.z + std::sin(a) * r }, i % 3);
    }
}

// v104: what a shot breaks off, as much of it as he wants to see (Hit effects, and Effects for the whole of it).
// v105: a parry met something: where the two touched (right behind his weapon, before anything as wide as a troll), and how well.
struct Struck { V3 at{}; float born = -9.f; int grade = 0; } g_clash;
constexpr float kClashTime = .34f;
void Clash(V3 what, int grade) {
    const V3 eye = Eye(), d = math::Sub(what, eye);
    const float l = std::max(.01f, math::Len(d));
    V3 way = math::Mul(d, 1.f / l);
    const V3 f = math::Ahead(g_view);
    way = math::Unit(math::Add(math::Add(way, math::Mul(f, .6f)), { 0.f, .10f, 0.f }));            // (something at his feet is met before him all the same)
    g_clash = { math::Add(eye, math::Mul(way, std::clamp(l * .34f, .50f, .68f))), g_time, grade };
    g_metAt = Now();
}
float HitMuch() { const float h = HitFxScale(); return h <= 0.f ? 0.f : h * (Fx() >= 1.f ? 1.f : Fx() > .5f ? .8f : .6f); }
void AddImpact(V3 at, V3 n, float size, const surface::Ground& g, float much = 1.f) {
    Impact& i = g_impacts[g_nextImpact % 24];
    i = {};
    i.at = at; i.n = n; i.born = g_time; i.size = size; i.much = much; i.seed = int(g_nextImpact);
    i.what = g.what == surface::kSoft ? int(surface::kSnow) : g.what;   // (needles and grass: the snow off them)
    std::copy_n(g.rgb, 3, i.tint);
    ++g_nextImpact;
}
void Snow(V3 at, V3 n, float size, float much = 1.f) { AddImpact(at, n, size, surface::Ground{}, much); }
// A creature that is hit. A load of the shotgun is one hit, not nine.
void AddBits(const Target& t, V3 at, bool head, bool minor) {
    for (Impact& i : g_impacts)
        if (i.creature && i.elem == t.elem && g_time - i.born < .02f) { i.head = i.head || head; if (!minor || i.minor) i.much = std::min(1.f, i.much + .2f); i.minor = i.minor && minor; return; }
    Impact& i = g_impacts[g_nextImpact % 24];
    i = {};
    V3 feet{};
    i.n = math::Unit(math::Sub(Eye(), at)); i.born = g_time;
    i.at = math::Len(math::Sub(at, t.ball[0])) < .4f * t.radius[0] ? math::Add(at, math::Mul(i.n, .8f * t.radius[0])) : at;   // (a burst counts from its middle)
    i.seed = int(g_nextImpact); i.creature = true; i.elem = t.elem;
    i.what = int(t.role); i.head = head; i.minor = minor; i.much = minor ? .6f : 1.f;
    i.size = std::clamp((t.radius[0] - 0.12f) * 1.5f, .75f, 1.6f);
    if (ReadPos(t.elem + game::kElemPos, feet)) i.floorY = feet.y + .02f;
    ++g_nextImpact;
}
// Where the muzzle seems to be, seen through the level's own lens (the weapon has another).
V3 MuzzlePlace(const V3& eye, const math::View& view, const float (&mz)[3], float gunFov) {
    const float fov = Fov(core::PluginMain::Instance().GetConfig().blizzard_fov) * .5f;
    const float ratio = std::tan(fov * .5f * math::kDeg) / std::tan(gunFov * .5f * math::kDeg);
    return math::Add(eye, math::Add(math::Mul(math::Right(view), mz[0] * ratio), math::Add(math::Mul(math::Up(view), mz[1] * ratio), math::Mul(math::Ahead(view), mz[2]))));
}

// v63: the ravens' dives (enemy_brain.hpp). One that dives is taken off its path (its speed 0) and set along the dive
// picture by picture; at the end it is back where it left, with its speed.
void SetBirdPose(uint8_t* elem, V3 pos, float yaw) {
    WritePos(elem + game::kElemPos, pos);
    const float rad = (180.f - yaw) * math::kDeg;
    const V3 fwd{ std::sin(rad), 0.f, std::cos(rad) };
    WritePos(elem + game::kElemPrev, pos);
    WritePos(elem + game::kElemTarget, { pos.x + fwd.x, pos.y, pos.z + fwd.z });
    game::WriteF(elem + game::kElemYaw, yaw);
    game::WriteF(elem + game::kElemYawTo, yaw);
}
void RestoreBird(const Bird& b) {
    WritePos(b.elem + game::kElemPos, b.over >= 0.f ? b.real : b.home);
    WritePos(b.elem + game::kElemPrev, b.origPrev);
    WritePos(b.elem + game::kElemTarget, b.origTarget);
    game::WriteF(b.elem + game::kElemSpeed, b.speed);
    game::WriteF(b.elem + game::kElemYaw, b.origYaw);
    game::WriteF(b.elem + game::kElemYawTo, b.origYaw);
}
bool BirdTaken(uint8_t* elem, float& speed) {   // it was shot on its dive: restore its patrol state
    for (size_t i = 0; i < g_birds.size(); ++i)
        if (g_birds[i].elem == elem) {
            const Bird& b = g_birds[i];
            speed = b.speed;
            WritePos(b.elem + game::kElemPrev, b.origPrev);
            WritePos(b.elem + game::kElemTarget, b.origTarget);
            game::WriteF(b.elem + game::kElemYaw, b.origYaw);
            game::WriteF(b.elem + game::kElemYawTo, b.origYaw);
            g_birds.erase(g_birds.begin() + i);
            return true;
        }
    return false;
}
void EndDives() {
    for (const Bird& b : g_birds) {
        uint32_t flags = 0;
        if (!game::ReadU32(b.elem + game::kElemFlags, flags)) continue;
        RestoreBird(b);
    }
    g_birds.clear();
}

// ---- v113: creatures fight from their own paths (guard.hpp) ----
bool Paths() { return core::PluginMain::Instance().GetConfig().blizzard_paths; }
int LevelRay(V3 from, V3 dir, float len, float& dist) {
    if (!g_ctl || !game::ray::Usable()) return -1;
    game::ray::Hit h;
    const int r = game::ray::Cast(g_ctl, from.x, from.y, from.z, dir.x, dir.y, dir.z, len, h);
    dist = h.dist;
    return r;
}
bool PistolPushes(uint8_t* elem) {
    std::erase_if(g_pushed, [](const Pushed& p) { return Now() - p.at > 8.0; });
    for (Pushed& p : g_pushed) if (p.elem == elem) { if (Now() - p.at <= double(guard::kPistolRest)) return false; p.at = Now(); return true; }
    g_pushed.push_back({ elem, Now(), -100.0 });
    return true;
}
// v115: ... and whether it stuns it as well, by the difficulty and what it is doing.
bool PistolStuns(uint8_t* elem) {
    for (Pushed& p : g_pushed)
        if (p.elem == elem && guard::HeadStuns(core::PluginMain::Instance().GetConfig().blizzard_level, gameplay::creature_ai::Danger(elem), Now() - p.stunned)) { p.stunned = Now(); return true; }
    return false;
}
// A slide kicks what can be kicked: not the big ones, not a hedgehog that is all spines.
bool Kickable(uint8_t* elem, enemy::Role role) {
    return role != enemy::Role::Flyer && role != enemy::Role::Brute &&
           !(role == enemy::Role::Roller && (gameplay::creature_ai::Charging(elem) || gameplay::creature_ai::Rushing(elem)));
}

// It goes down: shot, or (`edge`) thrown over an edge alive.
void GoDown(const Target& t, V3 at, float dist, bool head, const enemy::HitBy& by, const guard::Edge* edge);

// A creature takes `damage` at `at`. True: that was its last.
uint32_t IdAt(uint8_t* elem) {
    void* type = nullptr;
    uint32_t id = 0;
    return game::ReadPtr(elem + game::kElemType, type) && type && game::ReadU32(static_cast<uint8_t*>(type) + game::kTypeId, id) ? id : 0;
}
int FullHealth(uint8_t* elem, enemy::Role role) {
    const int all = enemy::HealthAt(role, Chapter(), core::PluginMain::Instance().GetConfig().blizzard_level, g_trial);
    const int one = Paths() && role == enemy::Role::Brute && guard::Races(IdAt(elem)) ? all * guard::kRacerHealth / 100 : all;   // v119
    return g_mate.here ? duo::Health(one, core::PluginMain::Instance().GetConfig().blizzard_level, g_rules2.tough) : one;   // v125
}
bool Damage(Target& t, int damage, V3 at, float dist, bool head = false, enemy::HitBy by = {}) {
    if (head) ++g_heads;
    const bool inHead = head;
    if (t.elem == g_openElem && Now() < g_openUntil) { damage *= 2; g_openElem = nullptr; }   // v72
    // v68: a snowman is packed snow. One that stands shrugs off half of what comes from beyond 10 m (go in, or aim
    // for its head); one that walks shrugs off a third while it walks, and nothing while it stands to throw.
    // v63: a hedgehog rolling at him is all spines.
    // v78: and what each weapon is the answer to, and the openings (enemy::Dealt has all of it, and is tested).
    enemy::HitOn on{ t.role, head, false, false, false, false, dist };
    if (t.role == enemy::Role::Thrower) {
        float sp = 0.f;
        game::ReadF(t.elem + game::kElemSpeed, sp);
        on.walks = sp > 0.05f;                          // (a walker that has stopped reads as standing: near it, all of it counts)
    }
    if (t.role == enemy::Role::Roller) on.rolled = gameplay::creature_ai::Charging(t.elem) || gameplay::creature_ai::Rushing(t.elem);
    if (const auto o = g_openings.find(t.elem); o != g_openings.end() && Now() < o->second.until) {
        on.opening = true;
        const V3 eye = Eye();
        on.back = o->second.dir.x * (t.ball[0].x - eye.x) + o->second.dir.z * (t.ball[0].z - eye.z) > 0.f;   // he is behind it
    }
    bool weak = false;
    damage = enemy::Dealt(damage, by, on, &weak, g_trial);
    if (weak && Now() - g_weakNoteAt > 1.2) { g_weakNoteAt = Now(); Note(false, on.opening && t.role == enemy::Role::Brute && on.back ? "In the back" : "Weak to it"); }
    head = head || weak;                                // it sounds and shows as a hit that counted
    g_lastHitHead = head;
    auto it = g_hp.find(t.elem);
    if (it == g_hp.end()) {
        it = g_hp.emplace(t.elem, FullHealth(t.elem, t.role)).first;
        if (++g_met[int(t.role)] <= 3) Log("a %s (ball %.2f m, %d health)", enemy::kRoleName[int(t.role)], double(t.radius[0] - 0.12f), it->second);
    }
    it->second -= damage;
    Wounded(t.elem, damage, head, at);                  // v125
    ++g_hits;
    g_hitAt = Now();
    g_lastHitKilled = it->second <= 0;
    if (it->second <= 0) {
        GoDown(t, at, dist, head, by, nullptr);
        return true;
    }
    if (afx::Ready()) AddBits(t, at, head, damage < 60);
    else Burst(at, damage >= 60 ? 3 : 1, t.role, head, true);
    const int cue = head ? 2 : 1;
    if (g_deferHitCue >= 0) g_deferHitCue = std::max(g_deferHitCue, cue);
    else HitSound(cue);
    // What it does to one that lives is decided once the whole shot is known (React).
    for (ShotHit& h : g_shotHits) if (h.elem == t.elem) { h.damage += damage; h.head = h.head || inHead; return false; }
    g_shotHits.push_back({ t.elem, t.role, damage, inHead });
    return false;
}

void GoDown(const Target& t, V3 at, float dist, bool head, const enemy::HitBy& by, const guard::Edge* edge) {
    {
        g_hp.erase(t.elem);
        // v61: it goes down where it stands, thrown back from him, and sinks into the snow; then it is gone.
        Falling f{};
        f.elem = t.elem;
        f.ball = t.ball[0];
        game::Vec3 feet{};
        float sp = 0.f;
        if (!ReadPos(t.elem + game::kElemPos, f.from)) f.from = t.ball[0];
        game::GetPos(feet);
        V2 away{ f.from.x - feet.x, f.from.z - feet.z };
        const float l = math::Len(away);
        f.dir = l > 0.05f ? V2{ away.x / l, away.z / l } : V2{ std::sin(g_view.yaw * math::kDeg), std::cos(g_view.yaw * math::kDeg) };
        f.back = g_knock * (head ? 1.5f : 1.f);
        f.role = t.role;
        f.pop = head;   // v62: a hit in the head lifts it off its feet first
        f.sink = std::clamp((t.radius[0] - 0.12f) * 2.f + 0.5f, 1.0f, 4.f);
        game::ReadF(t.elem + game::kElemSpeed, sp);
        BirdTaken(t.elem, sp);   // v63: shot on its dive
        f.speed = sp;
        // v113: over an edge, pushed there or because it stood near one.
        if (g_heard) { f.dir = g_heard->dir; f.back = g_heard->back; f.over = g_heard->over; f.edge = g_heard->edge; }   // v125: as the partner's game has it
        else if (edge) { f.edge = *edge; f.over = true; }
        else if (Paths() && t.role != enemy::Role::Flyer) f.over = guard::FindEdge(f.from, f.dir, { f.back + 0.9f, 0.4f }, LevelRay, f.edge);
        if (f.over) {
            f.dir = f.edge.dir;
            game::ReadF(t.elem + game::kElemYaw, f.yaw);
            const game::Vec3 cry{ f.from.x, f.from.y + 0.8f, f.from.z };
            audio::music::ArmPitch(0.7f);
            game::PlaySound("Goblin_Idle", &cry, 1.f);
            audio::music::DisarmPitch();
        }
        game::WriteF(t.elem + game::kElemSpeed, 0.f);
        gameplay::creature_ai::Hold(t.elem);
        g_fall.push_back(f);
        const bool his = !g_heard;                      // v125: what a kill gives is for who did it; what lies there afterwards is for both
        g_hurtByMe.erase(t.elem);
        if (his) { ++g_kills; TellDown(f, head); }
        if (his && Paths() && guard::GiveDash(g_moves)) { g_dashBackAt = Now(); sfx::Play(sfx::Id::Ammo, 0.45f, 1.7f); }   // v113
        if (his) ++g_gunKills[std::clamp(int(by.blast ? by.gun : g_gun), 0, int(math::Gun::Count) - 1)];
        if (const fights::Fight* won = fights::Down(g_fights, t.elem)) {   // v112: the last of those that stood together
            const bool half = core::PluginMain::Instance().GetConfig().blizzard_level >= 3;
            const fights::Pay pay = fights::PayFor(*won, g_kit, g_armour, half);
            V3 at = f.from;
            float gy = 0.f;
            if (GroundY({ at.x, at.y + 0.3f, at.z }, gy) && at.y - gy < 4.f) at.y = gy; else at = { feet.x, feet.y, feet.z };   // over nothing: at his feet
            for (int k = 0; k < 2; ++k) {
                if (pay.box[k].kind == math::Ammo::None) continue;
                const float side = k ? 0.55f : -0.55f;
                g_boxes.push_back({ { at.x + f.dir.z * side, at.y + 0.45f, at.z - f.dir.x * side }, pay.box[k].kind, pay.box[k].count, 0.f, false });
            }
            g_armour += pay.armour;
            // (v115: no "Fight won" and no jingle: they broke the flow. What it pays lies there, and the armour shows on its bar.)
            Log("fight won: %d creatures at %.1f %.1f %.1f, armour +%d, %d and %d ammo (%d of %d fights here)", won->all, double(won->at.x), double(won->at.y), double(won->at.z),
                pay.armour, pay.box[0].count, pay.box[1].count, g_fights.won, int(g_fights.list.size()));
        }
        if (his) g_health = std::max(g_health, std::min(math::kHealth, g_health + enemy::RecoveryFor(t.role,core::PluginMain::Instance().GetConfig().blizzard_level,g_health,dist)));   // v69 Nightmare: only a parry gives any back
        if (afx::Ready()) AddBits(t, at, head, false);
        else Burst(at, 4, t.role, true, true);
        if (his && g_deferHitCue >= 0) g_deferHitCue = std::max(g_deferHitCue, 3);
        else if (his) HitSound(3);
        if (his && g_kills <= 30) Log("%s down at %.1f m (%u so far), thrown %.1f m%s", enemy::kRoleName[int(t.role)], double(dist), g_kills, double(f.back), head ? ", in the head" : "");
        // v62: what it leaves: a box of what he is shortest of.
        if (const math::Dropped d = math::Drop(g_kit, g_gun == math::Gun::Sack ? 0.f : g_rng.Next(), g_rng.Next(), t.role == enemy::Role::Brute); d.kind   /* v72: the knife always gets something */ != math::Ammo::None && g_boxes.size() < 24)
            g_boxes.push_back({ { f.from.x, f.from.y + 0.45f, f.from.z }, d.kind, core::PluginMain::Instance().GetConfig().blizzard_level >= 3 ? std::max(1, d.count / 2) : d.count, 0.f, false });
    }
}

// v113: a push that finds an edge throws a living one over it: that is a kill. `away`: which way it is pushed.
bool Overboard(uint8_t* elem, int damage, guard::Push p, V2 away, const char* how) {
    V3 at;
    if (!Paths() || !ReadPos(elem + game::kElemPos, at)) return false;
    std::vector<Target> all;
    Targets(all);
    const auto t = std::find_if(all.begin(), all.end(), [&](const Target& q) { return q.elem == elem; });
    if (t == all.end()) return false;
    const int full = FullHealth(elem, t->role);
    const auto hp = g_hp.find(elem);
    guard::Edge edge;
    if (!guard::GoesOver(t->role, damage, hp == g_hp.end() ? full : hp->second, full) || !guard::FindEdge(at, away, p, LevelRay, edge)) return false;
    ++g_over;
    g_hitAt = Now();
    g_lastHitKilled = true;
    if (g_over <= 40) Log("over the edge: a %s, by %s, %.1f m to the edge, %.0f m down (%u so far)", enemy::kRoleName[int(t->role)], how, double(edge.at), double(edge.drop), g_over);
    Note(false, "Over the edge");
    GoDown(*t, t->ball[0], math::Len(math::Sub(t->ball[0], Eye())), false, { g_gun, false, false }, &edge);
    return true;
}

// v67: a creature that could not get to him warps. It is seen and heard before it happens: snow whirls up where it
// stands and where it will come out, over the whole of the warning, and a rising sound; then a burst at both ends.
struct WarpSeen { V3 from, to; float t, len, next; bool landed; bool seenFrom = true, seenTo = true; };
std::vector<WarpSeen> g_warpsSeen;
void WarpShow(float dt) {
    gameplay::creature_ai::WarpEvent e{};
    game::Vec3 feet{};
    game::GetPos(feet);
    const auto loud = [&](V3 at) { return std::clamp(1.15f - math::Len(math::Sub(at, V3{ feet.x, feet.y, feet.z })) / 45.f, 0.2f, 1.f); };
    while (gameplay::creature_ai::TakeWarp(e)) {
        if (g_warpsSeen.size() >= 8) continue;
        const WarpSeen w{ { e.from[0], e.from[1], e.from[2] }, { e.to[0], e.to[1], e.to[2] }, 0.f, std::max(0.2f, e.seconds), 0.f, false };
        g_warpsSeen.push_back(w);
        sfx::Play(sfx::Id::WarpOut, std::max(loud(w.from), loud(w.to)), 1.f / std::max(0.7f, w.len));
    }
    for (size_t i = 0; i < g_warpsSeen.size();) {
        WarpSeen& w = g_warpsSeen[i];
        w.t += dt;
        w.next -= dt;
        if (w.next <= 0.f) {                  // v77: its signs are models now (Items); here only whether each end is in sight
            w.next = 0.16f;
            const V3 eye = Eye();
            const auto seen = [&](V3 p) {
                const V3 d = math::Sub({ p.x, p.y + 0.8f, p.z }, eye);
                const float l = math::Len(d);
                game::ray::Hit hit;
                return l < 1.5f || !g_ctl || !game::ray::Usable() || game::ray::Cast(g_ctl, eye.x, eye.y, eye.z, d.x / l, d.y / l, d.z / l, l - 0.6f, hit) != 1;
            };
            w.seenFrom = seen(w.from);
            w.seenTo = seen(w.to);
        }
        if (!w.landed && w.t >= w.len * 0.82f) {
            w.landed = true;
            Burst({ w.to.x, w.to.y + 0.6f, w.to.z }, 2);
            sfx::Play(sfx::Id::WarpIn, loud(w.to));
        }
        if (w.t >= w.len + 0.35f) { g_warpsSeen[i] = g_warpsSeen.back(); g_warpsSeen.pop_back(); } else ++i;
    }
}

// v107: what is heard with a move. `now`: s since it began; `whole`: how long the cues' 1 is.
void Heard(std::span<const vm::LoadSound> cues, math::Gun g, float now, float whole, float volume, float& before) {
    if (now < before) before = -1.f;
    for (const vm::LoadSound& c : cues) {
        const float at = std::max(0.f, c.t * whole - voice::Lead(int(g), c.what));
        if (before < at && now >= at && now < at + .25f) sfx::Voice(int(g), c.what, volume);
    }
    before = now;
}
// The pump and the bolt after a shot; the slide, the pump or the bolt checked as it comes up.
void WorkSounds(bool rising) {
    static float shot = -1.f, draw = -1.f;
    static double shotAt = -10.0;
    if (shotAt != g_shotAt) { shotAt = g_shotAt; shot = -1.f; }
    const float since = float(std::min(10.0, Now() - g_shotAt));
    const bool quick = g_scopeDownUntil > g_shotAt && g_scopeDownUntil - g_shotAt < 1.0;
    if (g_kicks && !(g_gun == math::Gun::Icicle && g_reloadAt >= 0.0)) Heard(vm::WorkCues(g_gun, quick), g_gun, since, 1.f, .8f, shot);
    if (rising && g_raise < 1.f) Heard(vm::DrawCues(g_gun), g_gun, g_raise * vm::DrawTime(g_gun), vm::DrawTime(g_gun), .6f, draw);
    else if (!rising || g_raise <= 0.f) draw = -1.f;
}

// v67: a change of the clip is heard step by step, as it is seen: what leaves, what goes in, what is pulled.
void ReloadSounds() {
    static float before = -1.f;
    static math::Gun gunBefore = math::Gun::Count;
    const float now = g_reloadAt >= 0.0 ? float((Now() - g_reloadAt) / double(std::max(0.1f, math::FeelOf(g_gun).reload))) : -1.f;
    if (gunBefore != g_gun || now < before) before = -1.f;
    gunBefore = g_gun;
    static float own = -1.f;
    const float whole = std::max(0.1f, math::FeelOf(g_gun).reload);
    if (before < 0.f) own = -1.f;
    if (now >= 0.f) Heard(vm::LoadCues(g_gun), g_gun, now * whole, whole, 1.f, own);
    before = now;
}

// v61: after a shot, for every creature that took some of it and lives. A hard hit (most of a shotgun's load, an
// icicle, a burst, the sack) staggers it and throws it back, also out of its own attack; a lighter one makes it flinch
// now and then, as before.
V2 Away(V3 at) {                              // from him, along the ground
    game::Vec3 feet{};
    game::GetPos(feet);
    const V2 d{ at.x - feet.x, at.z - feet.z };
    const float l = math::Len(d);
    return l > 0.01f ? V2{ d.x / l, d.z / l } : V2{ 0.f, 1.f };
}
// v113: with `p` it may go over an edge, away from `origin` (none: from him). The pistol pushes with a hit in the head.
void React(float hardFrom, float seconds, float metres, guard::Push p = {}, const char* how = "", const V3* origin = nullptr) {
    const std::vector<ShotHit> hits = std::move(g_shotHits);
    g_shotHits.clear();
    const bool pushes = p.metres > 0.f && Paths();
    if (pushes) { seconds = p.seconds; metres = p.metres; }
    game::Vec3 feet{};
    game::GetPos(feet);
    for (const ShotHit& h : hits) {
        const bool heavy = float(h.damage) >= hardFrom, pistol = !heavy && pushes && h.head && hardFrom > 1e8f && PistolPushes(h.elem);
        bool hard = heavy || pistol;
        if (hard && pushes) {
            V3 at{};
            ReadPos(h.elem + game::kElemPos, at);
            V2 away{ at.x - feet.x, at.z - feet.z };
            if (origin && std::hypot(at.x - origin->x, at.z - origin->z) > 0.4f) away = { at.x - origin->x, at.z - origin->z };
            const float l = std::max(0.01f, math::Len(away));
            if (Overboard(h.elem, h.damage, p, { away.x / l, away.z / l }, how)) continue;
            if (pistol) {
                hard = PistolStuns(h.elem);
                seconds = guard::kStun[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)];
            }
        }
        if (hard) { if (gameplay::creature_ai::Shove(h.elem, seconds, metres)) ++g_flinches; }
        else if (enemy::Pain(h.role, h.damage, g_rng) && gameplay::creature_ai::Hit(h.elem)) ++g_flinches;
    }
}

// v113: a slide into a creature kicks it: it staggers, or goes over an edge that is near. He stops there.
void StepKick(std::vector<Target>& targets) {
    static float was = -1.f;
    if (g_moves.slide < 0.f || g_moves.slide < was) g_kicked.clear();
    was = g_moves.slide;
    if (!Paths() || !math::Sliding(g_moves) || g_moves.halt || !Alive()) return;
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    const V2 way = g_moves.slideDir;
    for (Target& t : targets) {
        V3 at;
        if (!t.elem || !Kickable(t.elem, t.role) || std::find(g_kicked.begin(), g_kicked.end(), t.elem) != g_kicked.end() || !ReadPos(t.elem + game::kElemPos, at)) continue;
        const float dx = at.x - feet.x, dz = at.z - feet.z, l = std::hypot(dx, dz);
        if (l > t.radius[0] - 0.12f + 1.15f || std::fabs(at.y - feet.y) > 1.1f || (l > 0.3f && (dx * way.x + dz * way.z) / l < 0.35f)) continue;
        g_kicked.push_back(t.elem);
        g_kickUntil = Now() + 0.5;
        g_knock = 1.6f;
        math::HaltSlide(g_moves);
        sfx::Play(sfx::Id::Blast, 0.55f, 1.7f);
        if (Damage(t, guard::kKickDamage, t.ball[0], l, false, { math::Gun::Sack, false, false })) t.elem = nullptr;
        const V3 behind{ at.x - way.x * 2.f, at.y, at.z - way.z * 2.f };   // it goes the way he slides
        React(1.f, 0.9f, 2.f, guard::kKick, "a kick", &behind);
        if (++g_moveLogs <= 24) Log("slide kick from %.1f m", double(l));
        break;
    }
}

// The ones going down, once a picture.
void StepFalling(float dt) {
    for (size_t i = 0; i < g_fall.size();) {
        Falling& f = g_fall[i];
        uint32_t flags = 0;
        if (!game::ReadU32(f.elem + game::kElemFlags, flags)) { g_fall.erase(g_fall.begin() + i); continue; }
        f.t += dt / kFallTime;
        if (f.over) {                             // v113: out over the edge, turning, and down
            const guard::Fall at = guard::FallAt(f.t * kFallTime, f.edge.at, f.edge.drop);
            const V3 p{ f.from.x + f.dir.x * at.along, f.from.y + at.up, f.from.z + f.dir.z * at.along };
            if (!at.gone) {
                WritePos(f.elem + game::kElemPos, p);
                const float yaw = std::fmod(f.yaw + f.t * kFallTime * 400.f, 360.f);
                game::WriteF(f.elem + game::kElemYaw, yaw);
                game::WriteF(f.elem + game::kElemYawTo, yaw);
                ++i;
                continue;
            }
            WritePos(f.elem + game::kElemPos, f.from);
            game::WriteF(f.elem + game::kElemYaw, f.yaw);
            game::WriteF(f.elem + game::kElemYawTo, f.yaw);
            game::WriteF(f.elem + game::kElemSpeed, f.speed);
            game::WriteU32(f.elem + game::kElemFlags, flags | 1u);
            if (f.edge.drop < guard::kDeep) {     // it met another floor down there
                if (afx::Ready()) Snow({ p.x, f.from.y - f.edge.drop + 0.05f, p.z }, { 0, 1, 0 }, .55f);
                else Burst({ p.x, f.from.y - f.edge.drop + 0.2f, p.z }, 5, f.role, false, true);
            }
            g_downed.push_back({ f.elem, f.ball, Now() });
            g_fall.erase(g_fall.begin() + i);
            continue;
        }
        const float k = std::min(1.f, f.t), out = 1.f - (1.f - k) * (1.f - k);
        if (k < 1.f) {
            constexpr float bounce[] = {.28f,.19f,.48f,.09f,.14f,.38f};
            const float peak = bounce[int(f.role)] + (f.pop ? .55f : 0.f);
            const float lift = peak*std::sin(std::min(1.f,k*1.85f)*3.14159f);
            WritePos(f.elem + game::kElemPos, { f.from.x + f.dir.x * f.back * out, f.from.y + lift - f.sink * k * k, f.from.z + f.dir.z * f.back * out });
            ++i;
            continue;
        }
        // Gone: back where it stood (for the day it returns), marked defeated, and the snow closes over it.
        WritePos(f.elem + game::kElemPos, f.from);
        game::WriteF(f.elem + game::kElemSpeed, f.speed);
        game::WriteU32(f.elem + game::kElemFlags, flags | 1u);
        const V3 gone{ f.from.x + f.dir.x * f.back, f.from.y + 0.05f, f.from.z + f.dir.z * f.back };
        if (afx::Ready()) Snow(gone, { 0, 1, 0 }, .42f);
        else Burst({ gone.x, f.from.y + 0.2f, gone.z }, 5, f.role, f.pop, true);
        g_downed.push_back({ f.elem, f.ball, Now() });
        g_fall.erase(g_fall.begin() + i);
    }
}

// v63: the ravens, once a picture. Smooth forward swoop path, continuous velocity-aligned yaw (kElemYaw + kElemYawTo),
// and clear telegraph hover before stooping.
void StepBirds(float dt, bool alive, V3 head) {
    if (!alive) { EndDives(); return; }
    const int birdLevel = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    game::Vec3 feet{};
    const bool haveFeet = game::GetPos(feet);
    const auto faceToward = [&](Bird& b, V3 dir, float rate) {
        if (std::hypot(dir.x, dir.z) > 0.005f) b.yaw = enemy::TurnYaw(b.yaw, enemy::RavenYaw(dir), rate * dt);
    };
    // v103: what it loses hangs in the air where it was lost: two or three feathers as it tips over, one now and then on
    // the way, and thin snow off its tail. (Before: 36 pieces a second round it, whatever the settings said, and since
    // v102 as many again that flew along with it.)
    const auto lose = [&](V3 at, V3 vel, bool feather) {
        const auto some = [&](float w) { return (float(g_rng.Next()) - 0.5f) * w; };
        g_flakes[g_nextFlake++ % 64] = feather
            ? Flake{ { at.x + some(0.5f), at.y + some(0.2f), at.z + some(0.5f) }, { vel.x * 0.12f + some(0.9f), 0.25f + some(0.4f), vel.z * 0.12f + some(0.9f) },
                     g_time, 1.15f + some(0.4f), 0.085f, 0.8f, 22, 0.35f }
            : Flake{ { at.x + some(0.3f), at.y + some(0.2f), at.z + some(0.3f) }, { some(0.5f), 0.1f, some(0.5f) }, g_time, 0.42f, 0.050f, 0.5f, 20, 0.f };
    };
    for (size_t i = 0; i < g_birds.size();) {
        Bird& b = g_birds[i];
        uint32_t flags = 0;
        if (!game::ReadU32(b.elem + game::kElemFlags, flags) || (flags & 3u)) { g_birds.erase(g_birds.begin() + i); continue; }
        if (b.up >= 0.f) {   // broken off or returning from vantage: smooth climb facing along velocity
            b.up += dt / 0.9f;
            const float k = std::min(1.f, b.up), s = k * k * (3.f - 2.f * k);
            if (k >= 1.f) {
                RestoreBird(b);
                g_birds.erase(g_birds.begin() + i);
            } else {
                const V3 dest = b.over >= 0.f ? b.real : b.home;
                const V3 at{ b.upFrom.x + (dest.x - b.upFrom.x) * s,
                             b.upFrom.y + (dest.y - b.upFrom.y) * s + 1.1f * std::sin(k * 3.14159265f),
                             b.upFrom.z + (dest.z - b.upFrom.z) * s };
                faceToward(b, math::Sub(at, b.lastPos), 540.f);
                b.lastPos = at;
                SetBirdPose(b.elem, at, b.yaw);
                ++i;
            }
            continue;
        }
        if (b.over >= 0.f && b.over < 1.f) {   // flying over to vantage above him, facing along its flight path
            b.over += dt / 1.1f;
            const float k = std::min(1.f, b.over), s = k * k * (3.f - 2.f * k);
            const V3 at{ b.real.x + (b.home.x - b.real.x) * s,
                         b.real.y + (b.home.y - b.real.y) * s + 2.f * std::sin(k * 3.14159265f),
                         b.real.z + (b.home.z - b.real.z) * s };
            faceToward(b, math::Sub(at, b.lastPos), 500.f);
            b.lastPos = at;
            SetBirdPose(b.elem, at, b.yaw);
            if (k >= 1.f) {
                b.over = 2.f;
                b.warn = 0.f;
                b.to = head;
                if (haveFeet) { b.groundY = feet.y; b.hasGround = true; }
            }
            ++i;
            continue;
        }
        if (b.warn >= 0.f && b.warn < 1.f) {   // telegraph hover: rises slightly, locks gaze on Santa before stooping
            if (!b.clear) {
                b.up = 0.f;
                b.upFrom = b.lastPos;
                if (++g_divesOff <= 8) Log("a raven breaks off its warning: no free line (%u so far)", g_divesOff);
                continue;
            }
            b.warn += dt / b.warnLen;
            b.to = head;
            if (haveFeet) { b.groundY = feet.y; b.hasGround = true; }
            const float k = std::min(1.f, b.warn);
            const V3 at{ b.home.x, b.home.y + 0.72f * std::sin(k * 1.5707963f), b.home.z };
            faceToward(b, math::Sub(b.to, at), 620.f);
            b.lastPos = at;
            SetBirdPose(b.elem, at, b.yaw);
            if (b.warn >= 1.f) {
                b.warn = -1.f;
                b.home = at;
                b.t = 0.f;
                b.trailWait = 0.f;
                const game::Vec3 from{ at.x, at.y, at.z };
                audio::music::ArmPitch(1.9f);
                game::PlaySound("Goblin_Idle", &from, 0.9f);
                audio::music::DisarmPitch();
                for (int k = 0, n = 1 + int(2.f * CreatureFx() + 0.5f); k < n; ++k) lose(at, {}, true);
            }
            ++i;
            continue;
        }
        if (!b.clear && b.t < 0.5f) {   // something has come between them on the way down
            b.up = 0.f;
            b.upFrom = b.lastPos;
            if (++g_divesOff <= 8) Log("a raven breaks its dive off: something in the way (%u so far)", g_divesOff);
            continue;
        }
        b.t += dt / b.len;
        if (b.t < enemy::kDiveAim) {
            b.to = head;   // still tracks him early in the dive
            if (Paths()) {   // v116: and reckons with his speed
                const float s = (0.5f - b.t) * b.len * guard::kLead[birdLevel] * 0.8f;
                b.to.x += g_vel.x * s; b.to.z += g_vel.z * s;
            }
            if (haveFeet) { b.groundY = feet.y; b.hasGround = true; }
        }
        if (b.t >= 1.f && b.over >= 0.f) {     // from above him back to its own path
            b.up = 0.f;
            b.upFrom = b.lastPos;
            continue;
        }
        if (b.t >= 1.f) {
            RestoreBird(b);
            g_birds.erase(g_birds.begin() + i);
            continue;
        }
        const V3 at = enemy::SwoopAt(b.home, b.to, b.t, b.side);
        const V3 vel = math::Sub(at, b.lastPos);
        const float yawWas = b.yaw;
        faceToward(b, vel, 620.f);
        if (dt > 0.f) {                          // v117
            const float k = std::min(1.f, dt * 9.f), l = math::Len(vel);
            if (l > 0.001f) b.climb += (vel.y / l - b.climb) * k;
            b.lean += (std::clamp(-std::remainder(b.yaw - yawWas, 360.f) / dt * 0.22f, -48.f, 48.f) - b.lean) * k;
        }
        if (!b.heard && b.t < 0.5f && b.There() < guard::kDiveHeard) {   // the last moment to do something: heard, wherever he looks
            b.heard = true;
            sfx::Play(sfx::Id::WarpOut, 0.8f, 2.1f);
        }
        b.lastPos = at;
        SetBirdPose(b.elem, at, b.yaw);
        b.trailWait -= dt;
        if (b.trailWait <= 0.f && b.t > 0.06f && b.t < 0.80f && dt > 0.f) {
            const float amount = CreatureFx();
            b.trailWait = 0.09f / std::max(0.35f, amount);
            const bool feather = float(g_rng.Next()) < 0.20f;
            const V3 speed = math::Mul(vel, 1.f / dt), tail = math::Sub(at, math::Mul(math::Unit(speed), 0.75f));
            if (feather || amount > 0.3f) lose(tail, speed, feather);
        }
        ++i;
    }
    g_birdRest -= dt;
    g_birdLook -= dt;
    const int most = guard::kDivesAtOnce[birdLevel];
    for (size_t i = 0; i < g_birdShy.size();) { g_birdShy[i].left -= dt; if (g_birdShy[i].left <= 0.f) g_birdShy.erase(g_birdShy.begin() + i); else ++i; }
    if (g_birdRest > 0.f || int(g_birds.size()) >= most || gameplay::creature_ai::Sheltered()) { g_birdAsk = {}; return; }
    // v64: only with a free line to him, all the way. The one asked about last time: free, and it goes; not, and it is
    // left alone for a while.
    if (g_birdAsk.state == 1) {         // still waiting for his move to look (without the rays: nobody dives)
        if (!game::ray::Usable()) g_birdAsk = {};
        return;
    }
    if (g_birdAsk.state == 3) {
        // v69: no free line from its path (a wall, a roof, a fence). The first time it waits; after that it looks for
        // a place above him that has one, a new one each time, and goes there to dive.
        NoLine* n = nullptr;
        for (NoLine& k : g_birdNoLine) if (k.elem == g_birdAsk.elem) n = &k;
        if (!n && g_birdNoLine.size() < 32) { g_birdNoLine.push_back({ g_birdAsk.elem, 0 }); n = &g_birdNoLine.back(); }
        const int tries = n ? ++n->count : 1;
        if (tries >= 2 && tries % 2 == 0 && !g_birdAsk.lifted) {
            const float a = float(tries) * 1.3f;
            g_birdAsk.home = { head.x + std::cos(a) * 5.f, head.y + 6.5f, head.z + std::sin(a) * 5.f };
            g_birdAsk.lifted = true;
            g_birdAsk.state = 1;
            return;
        }
        g_birdShy.push_back({ g_birdAsk.elem, g_birdAsk.lifted ? 1.2f : 2.5f });
        if (++g_divesNot <= 8) Log("a raven stays on its path: no free line to him (%u so far)", g_divesNot);
        g_birdAsk = {};
    }
    if (g_birdAsk.state == 2) {
        if (WarningBusy()) { g_birdAsk={}; return; }
        const float d = math::Len(math::Sub(g_birdAsk.home, head));
        Bird b{};
        b.elem = g_birdAsk.elem;
        b.to = head;
        b.len = guard::DiveFor(birdLevel, d);
        b.warnLen = guard::kDiveWarn[birdLevel];
        b.side = (g_dives & 1u) ? -1.f : 1.f;
        if (haveFeet) { b.groundY = feet.y; b.hasGround = true; }
        const bool lifted = g_birdAsk.lifted;
        const V3 above = g_birdAsk.home;
        for (const Bird& o : g_birds)            // v117: two never arrive together
            if (o.up < 0.f && o.t < 0.5f && std::fabs(b.warnLen + b.len * 0.5f + (lifted ? 1.1f : 0.f) - o.There()) < guard::kDiveApart) { g_birdAsk = {}; g_birdLook = 0.25f; return; }
        if (Paths() && !g_arrivals.Free(b.elem, b.warnLen + b.len * 0.5f + (lifted ? 1.1f : 0.f), guard::kApart[birdLevel])) { g_birdAsk = {}; g_birdLook = 0.25f; return; }   // v118: nor one with somebody else
        g_birdAsk = {};
        uint32_t flags = 0;
        if (!game::ReadU32(b.elem + game::kElemFlags, flags) || (flags & 3u) || IsFalling(b.elem)) return;
        if (!ReadPos(b.elem + game::kElemPos, b.home) || !game::ReadF(b.elem + game::kElemSpeed, b.speed)) return;
        ReadPos(b.elem + game::kElemPrev, b.origPrev);
        ReadPos(b.elem + game::kElemTarget, b.origTarget);
        if (!game::ReadF(b.elem + game::kElemYaw, b.origYaw)) b.origYaw = enemy::RavenYaw(math::Sub(b.origTarget, b.origPrev));
        b.yaw = b.origYaw;
        b.lastPos = b.home;
        game::WriteF(b.elem + game::kElemSpeed, 0.f);
        if (lifted) {                             // fly over to vantage first, then warn & dive
            b.real = b.home;
            b.home = above;
            b.over = 0.f;
            b.warn = -1.f;
            b.len = guard::DiveFor(birdLevel, 8.f);
            if (++g_birdLifts <= 10) Log("a raven has no line from its path: it goes over to above him and dives from there (%u so far)", g_birdLifts);
        } else {                                  // telegraph hover right on its vantage point before diving
            b.warn = 0.f;
        }
        StartWarning();
        g_birds.push_back(b);
        g_birdRest = guard::kDiveRest[birdLevel];
        if (g_birdShot == g_birds.back().elem) g_birdShot = nullptr;
        const game::Vec3 from{ b.lastPos.x, b.lastPos.y, b.lastPos.z };
        audio::music::ArmPitch(1.6f);
        game::PlaySound("Goblin_Idle", &from, 0.85f);   // initial warning cry as it locks on
        audio::music::DisarmPitch();
        if (++g_dives <= 12) Log("a raven rears up %.0f m away: it is there in %.1f s (%u so far)", double(d), double(b.warnLen + b.len * 0.5f), g_dives);
        return;
    }
    if (g_birdLook > 0.f) return;
    g_birdLook = 0.25f;
    std::vector<Target> all;
    Targets(all);
    const Target* best = nullptr;
    float bestD = Paths() ? guard::kDiveFar[birdLevel] : enemy::kDiveFrom;
    for (const Target& t : all) {
        if (t.role != enemy::Role::Flyer || (t.elem != g_birdShot && TheirsAt(t.elem, t.ball[0]))) continue;
        bool busy = herd::Puppet(t.elem);
        for (const Bird& b : g_birds) busy = busy || b.elem == t.elem;
        for (const Shy& s : g_birdShy) busy = busy || s.elem == t.elem;
        const float d = math::Len(math::Sub(t.ball[0], head));
        if (!busy && t.elem == g_birdShot && d < guard::kDiveShot && d > 2.5f) { best = &t; break; }   // v116: he shot at it
        if (!busy && d < bestD && d > 2.5f) { best = &t; bestD = d; }
    }
    if (!best) return;
    g_birdAsk = { best->elem, {}, 1 };
    if (!ReadPos(best->elem + game::kElemPos, g_birdAsk.home)) g_birdAsk = {};
}

constexpr float kRouseFrom = 15.f;   // m
// One line of a shot. True: it hit a creature.
bool FireLine(void* controller, const math::GunDef& def, V3 from, V3 dir, std::vector<Target>& targets, V3 tracerFrom) {
    float wall = def.range;
    game::ray::Hit hit;
    if (game::ray::Usable() && game::ray::Cast(controller, from.x, from.y, from.z, dir.x, dir.y, dir.z, def.range, hit) == 1) wall = hit.dist;
    const float level = wall;
    for (size_t i = 0; i < g_thrown.size(); ++i) {   // v71: a rolling snowball is shot apart
        Thrown& p = g_thrown[i];
        if (!p.roll) continue;
        const float d = math::HitBall(from, dir, p.pos, p.radius);
        if (d < 0.f || d >= wall) continue;
        p.hp -= math::AtRange(def, d);
        if (afx::Ready()) Snow(math::Add(from, math::Mul(dir, d)), math::Mul(dir, -1.f), .24f);
        else Burst(math::Add(from, math::Mul(dir, d)), 2, enemy::Role::Count, false, true);
        if (!def.through) wall = d;
        if (p.hp <= 0) { SayGone(p); if (afx::Ready()) Snow(p.pos, { 0, 1, 0 }, .60f); else Burst(p.pos, 6, enemy::Role::Count, false, true); sfx::Play(sfx::Id::Break, 0.8f, 0.7f); g_thrown.erase(g_thrown.begin() + i); Note(false, "Shot apart"); }
        break;
    }
    bool any = false;
    float last = wall;
    int through = 0;
    for (int pass = 0; pass < (def.through ? 8 : 1); ++pass) {
        Target* best = nullptr;
        float bestAt = wall;
        int bestBall = 0;
        for (Target& t : targets) {
            if (!t.elem) continue;
            for (int k = 0; k < 2; ++k) {
                if (t.radius[k] <= 0.f) continue;
                const float d = math::HitBall(from, dir, t.ball[k], t.radius[k]);
                if (d >= 0.f && d < bestAt) { bestAt = d; best = &t; bestBall = k; }
            }
        }
        if (!best) break;
        any = true;
        last = bestAt;
        // v62: the head is its upper ball; of one with a single ball, the top of that.
        const V3 where = math::Add(from, math::Mul(dir, bestAt));
        const bool two = best->radius[1] > 0.f && best->ball[1].y > best->ball[0].y + 0.1f;
        const bool head = def.range > 5.f && (two ? bestBall == 1 : where.y > best->ball[0].y + 0.45f * best->radius[0]);
        // v66: hit from far off, it and those around it know where he is and come, however far that is.
        if (bestAt > kRouseFrom) gameplay::creature_ai::Rouse(best->elem, 14.f, 12.f);
        Damage(*best, math::AtRange(def, bestAt), where, bestAt, head, { g_gun, false, g_gun == math::Gun::Sack && g_stab });
        best->elem = nullptr;   // one line hits a creature once
        ++through;
    }
    // v78: an icicle through two or more of them comes back: lining them up is what it is for.
    if (through >= 2 && g_gun == math::Gun::Icicle) {
        math::AddAmmo(g_kit, math::Ammo::Icicles, 1);
        Note(false, "Lined up  +1");
    }
    if (!def.through && any) wall = last;
    if (!any && wall < def.range) {
        const V3 met = math::Add(from, math::Mul(dir, std::max(0.f, wall - 0.05f)));
        if (!afx::Ready()) Burst(met, 1, enemy::Role::Count, false, true);   // snow off the wall or floor
        Hud::Mark mark;
        mark.at = met; mark.age = 0.f;
        bool holds = def.range > 5.f && wall >= level;   // (a rolling snowball in the way keeps no hole)
        if (afx::Ready() && wall >= level) {   // v104: what is it that it met?
            V3 n = math::Unit({ hit.nx, hit.ny, hit.nz });
            if (math::Dot(n, dir) > 0.f) n = math::Mul(n, -1.f);
            const surface::Ground g = surface::Shot(from, dir, wall, n);
            struct Size { float dust, hole; };
            static constexpr Size kSize[int(math::Gun::Count)] = { { .13f, 0 }, { .15f, .075f }, { .12f, .062f }, { .19f, .090f }, { .13f, .055f }, { .30f, .150f }, { .2f, .1f }, { .2f, .1f } };
            const Size z = kSize[std::clamp(int(g_gun), 0, int(math::Gun::Count) - 1)];
            const bool snow = g.what == surface::kSnow || g.what == surface::kSoft;
            AddImpact(g.at, g.n, z.dust * (snow ? 1.15f : 1.f), g, def.pellets > 1 ? .45f : 1.f);
            holds = holds && g.what != surface::kSoft && !g.loose;   // (no hole in needles, and none left hanging where a platform was)
            mark.at = g.at; mark.n = g.n; mark.what = g_gun == math::Gun::Icicle && !snow ? int(surface::kIce) : g.what; mark.size = z.hole * (snow ? 1.7f : 1.3f) * (.9f + .2f * float(g_nextImpact % 5) * .25f);
            mark.seed = int(g_nextImpact);
            std::copy_n(g.rgb, 3, mark.tint);
        }
        if (holds && core::PluginMain::Instance().GetConfig().blizzard_bullet_holes) { g_marks[g_markAt] = mark; g_markAt = (g_markAt + 1) % int(std::size(g_marks)); }   // v62: and a mark where it went in
    }
    AddTracer(tracerFrom, math::Add(from, math::Mul(dir, def.through ? wall : last)));
    return any;
}

// ---- things that fly: the bauble and the star ----

// It bursts at `at`: every creature in reach, and he himself is thrown away from it (the blast jump).
void BlastAt(V3 at, math::Gun gun, std::vector<Target>& targets, bool theirs = false) {   // v125 theirs: only seen and heard, their own game does the rest
    const auto& def=math::Def(gun);
    for (Target& t : targets) {
        if (!t.elem || theirs) continue;
        const float d = std::max(0.f, math::Len(math::Sub(t.ball[0], at)) - (t.radius[0] - 0.12f));
        if (const int dmg = enemy::BlastDamage(def.damage, d, def.blast)) Damage(t, dmg, t.ball[0], d, false, { gun, true, false });
    }
    if (!theirs) React(1.f, 0.8f, 2.5f, guard::PushOf(gun, false), "a burst", &at);   // whatever lives through a burst is thrown
    game::Vec3 feet{};
    if (game::GetPos(feet) && Alive() && !theirs) {
        const V3 body{ feet.x, feet.y + 0.7f, feet.z };
        const V3 away = math::Sub(body, at);
        const float d = math::Len(away);
        const enemy::Push push = enemy::BlastPush(def.damage, d, def.blast);
        if (push.up > 0.f) {
            const float flat = std::sqrt(away.x * away.x + away.z * away.z);
            if (flat > 0.05f) { g_vel.x += away.x / flat * push.along * std::min(1.f, flat / 0.8f); g_vel.z += away.z / flat * push.along * std::min(1.f, flat / 0.8f); }
            game::Vec3 v{};
            if (game::GetVelocity(v)) { v.y = std::max(v.y, 0.f) + push.up; game::SetVelocity(v); }
            if (Now() >= g_protectUntil) {
                math::Hurt(g_health, g_armour, push.damage);
                g_health = std::max(1, g_health);   // his own burst never takes the last of it
                g_hurtAt = Now();
            }
            ++g_blastJumps;
            if (g_blastJumps <= 5) Log("his own burst %.1f m away throws him: %.1f m/s up, %.1f along, %d damage", double(d), double(push.up), double(push.along), push.damage);
        }
    }
    if (afx::Ready()) Snow(at, { 0, 1, 0 }, .55f);
    else Burst(at, 6, enemy::Role::Count, false, true);
    g_blasts[g_blastAt] = { at, def.blast, 0.f, gun };
    g_blastAt = (g_blastAt + 1) % 6;
    const game::Vec3 gat{ at.x, at.y, at.z };
    (void)gat;
    const float near_ = std::clamp(1.2f - math::Len(math::Sub(at, V3{ feet.x, feet.y, feet.z })) / 40.f, 0.25f, 1.f);
    if (!sfx::Voice(int(gun), voice::Blast, near_)) sfx::Play(sfx::Id::Blast, near_);
}


// ---- v68: what creatures throw, and the swat that sends it back ----
// Blue-white can be sent back with the parry key, red cannot and has to be stepped out of. The mode's own (drawn by
// the HUD where they are in the world, hidden behind walls by a ray): trolls and their like throw blue snowballs, a
// yeti lobs one, a hedgehog shoots a fan of three red spines, a big one a red ball that bursts. A snowman's snowball
// is the game's own: blue from one that walks, red from one that stands.

// What is not the game's own touch hurts him here. At nothing left the game takes the life in its own way: for a
// moment everything counts as "fallen out of the world".
// v112: where he is hit and where he is lost, for tuning the levels ("grep hit:" in the log).
void HurtLog(int damage, const char* what) {
    game::Vec3 p{};
    game::GetPos(p);
    Log("hit: %d by %s at %.1f %.1f %.1f, %d health and %d armour left", damage, what, double(p.x), double(p.y), double(p.z), std::max(0, g_health), g_armour);
}
bool HurtBy(int damage, V3 from, const char* what) {
    const double now = Now();
    if (!Alive() || g_frozen || now < g_protectUntil || gameplay::creature_ai::Sheltered()) return false;
    if (g_moves.safe > 0.f) {   // v83: the first moment of a dodge dash: it goes through him
        if (++g_moveLogs <= 12) Log("dodged %s in a dash", what);
        return false;
    }
    damage = enemy::TouchAt(damage, core::PluginMain::Instance().GetConfig().blizzard_level);
    math::Hurt(g_health, g_armour, damage);
    g_protectUntil = now + math::kProtect;
    g_hurtAt = now;
    sfx::Play(sfx::Id::Hurt);
    game::Vec3 feet{};
    game::GetPos(feet);
    g_hurtYaw = std::atan2(from.x - feet.x, from.z - feet.z) / math::kDeg;
    HurtLog(damage, what);
    if (g_health <= 0) {
        g_health = 0;
        Log("out of health (%s)", what);
        if (Freeze(what)) return true;                  // v125
        auto* w = static_cast<uint8_t*>(game::World());
        if (w && g_deathAskAt < 0.0 && game::ReadF(w + game::kWorldKillHeight, g_killHeightWas)) {
            game::WriteF(w + game::kWorldKillHeight, feet.y + 500.f);
            g_deathAskAt = now;
        }
        return true;
    }
    game::PlaySound("Player_Hurt", &feet, 1.0f);
    return true;
}
void DeathAskFrame() {
    if (g_deathAskAt < 0.0) return;
    if (Now() - g_deathAskAt < 0.35 && Alive() && g_health <= 0) return;
    if (auto* w = static_cast<uint8_t*>(game::World())) game::WriteF(w + game::kWorldKillHeight, g_killHeightWas);
    g_deathAskAt = -1.0;
}

// `icicles`, v117: -1 turn about, 0 a snowball, 1 the icicles (one that wound up for it has already shown which).
void Throw(const gameplay::creature_ai::TossEvent& e, const std::vector<Target>& targets, int volley = 0, int icicles = -1) {
    enemy::Role role = enemy::Role::Rusher;
    for (const Target& t : targets) if (t.elem == e.elem) role = t.role;
    if (role == enemy::Role::Flyer) return;
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    static constexpr float kLead[4] = { 0.f, 0.5f, 0.85f, 1.f };
    constexpr const auto& kFast = guard::kBallFast;
    static unsigned thrown = 0;
    const bool own = role == enemy::Role::Roller || role == enemy::Role::Brute;   // (red as they are)
    const V3 from{ e.from[0], e.from[1], e.from[2] };
    game::Vec3 feet{}, sv{};
    game::GetPos(feet);
    game::GetVelocity(sv);
    // v116: a snowman with him right before it: three at once, side by side. One parry sends them all back.
    const bool fan = role == enemy::Role::Thrower && Paths() && std::hypot(feet.x - from.x, feet.z - from.z) < guard::NearOf(role, level) + 1.f;
    if (fan && volley == 0) volley = ++g_volleyId;
    if (volley == 0) {
        // v71: its own attack, turn about with the plain throw.
        float sp = 0.f;
        game::ReadF(e.elem + game::kElemSpeed, sp);
        const bool brained = gameplay::creature_ai::Has(e.elem), walking = brained || sp >= 0.05f;
        if (role == enemy::Role::Thrower && !walking && (icicles < 0 ? (++g_alt & 1u) != 0 : icicles == 1)) {            // the snowman that stands: icicles fall where he is
            Ground({ feet.x + sv.x * 0.4f, feet.y, feet.z + sv.z * 0.4f }, 2.3f, level >= 2 ? 0.95f : 1.2f, 1.7f, 0, 22);
            sfx::Play(sfx::Id::WarpOut, 0.7f, 1.3f);
            Burst({ from.x, from.y + 0.8f, from.z }, 2);   // v72: the one that calls them shows it
            if (++g_actLogs <= 24) Log("a snowman calls icicles down where he stands");
            return;
        }
        if (role == enemy::Role::Brute && !brained && (++g_alt & 1u)) {             // the yeti: a snowball rolled along the ground, growing
            V3 at = from;
            float gy = from.y;
            if (GroundY({ from.x, from.y - 0.5f, from.z }, gy)) at.y = gy + 0.45f;
            const float dx = feet.x - at.x, dz = feet.z - at.z, l = std::max(0.5f, std::sqrt(dx * dx + dz * dz)), v = 6.5f * kFast[level];
            Thrown r{ at, { dx / l * v, 0.f, dz / l * v }, 0.f, 6.f, 0.f, 0.45f, 6, Paths() ? 20 : 26, e.elem, false, true, 0.f };
            r.roll = true;
            r.hp = 60;
            Fling(r);
            sfx::Play(sfx::Id::Spine, 0.8f, 0.5f);
            if (++g_actLogs <= 24) Log("a yeti rolls a snowball from %.0f m", double(l));
            return;
        }
        // v115: and on Hard and Nightmare a second one behind the first, aimed anew: one step aside is not enough.
        if (role == enemy::Role::Rusher && Paths() && std::clamp(float(g_rng.Next()), 0.f, 1.f) < guard::kSecondBall[level]) { volley = ++g_volleyId; g_later.push_back({ guard::kSecondAfter, e, volley }); }
        if (role == enemy::Role::Thrower && walking) {                               // the snowman that walks: three in a row; one parry in time sends all back
            volley = ++g_volleyId;
            g_later.push_back({ 0.13f, e, volley });
            g_later.push_back({ 0.26f, e, volley });
        }
    }
    // v69 Nightmare: some are red. v120: every second one, and never those that come three at a time.
    const bool three = fan || (role == enemy::Role::Thrower && volley != 0);
    const bool ember = !own && !(three && Paths()) && (Paths() ? guard::RedBall(level, ++thrown) : level >= 3 && ++thrown % 3 != 0);
    struct Kind { float speed, grav, radius; int kind, damage, count; float burst; };
    const bool even = Paths();
    const Kind k = role == enemy::Role::Roller ? Kind{ 17.f, 1.5f, 0.14f, 1, even ? guard::kBallSpine : 12, 3, 0.f }
                 : role == enemy::Role::Brute ? Kind{ 11.f, 7.f, 0.36f, 2, even ? guard::kBallBig : 30, 1, 2.4f }   // (v119: 60 of his 100 on Nightmare for one ball)
                
                 : role == enemy::Role::Leaper ? Kind{ 11.f, 9.f, 0.20f, 0, even ? guard::kBallSmall : 14, 1, 0.f }
                 : fan ? Kind{ 13.f, 2.f, 0.20f, 0, guard::kBallFan, 3, 0.f }
                 : Kind{ 15.f, 3.f, 0.22f, 0, even ? guard::kBall : 16, 1, 0.f };
    const int kind = ember ? 1 : k.kind;
    V3 to{ feet.x, feet.y + 0.9f, feet.z };
    const float flat0 = std::sqrt((to.x - from.x) * (to.x - from.x) + (to.z - from.z) * (to.z - from.z));
    const float speed = Paths() ? guard::FlySpeed(guard::BallSpeed(k.speed * kFast[level], flat0, level), flat0, level) : k.speed * kFast[level];   // v114: from far off, faster
    const float t0 = flat0 / speed;
    to.x += sv.x * t0 * kLead[level];
    to.z += sv.z * t0 * kLead[level];
    const float dx = to.x - from.x, dz = to.z - from.z, flat = std::max(0.5f, std::sqrt(dx * dx + dz * dz)), t = flat / speed;
    for (int i = 0; i < k.count; ++i) {
        const float turn = k.count > 1 ? (float(i) - float(k.count - 1) * 0.5f) * (fan ? 13.f : 9.f) * math::kDeg : 0.f;
        const float c = std::cos(turn), sn = std::sin(turn), ux = (dx * c - dz * sn) / flat, uz = (dx * sn + dz * c) / flat;
        Thrown p{ from, { ux * speed, (to.y - from.y) / t + 0.5f * k.grav * t, uz * speed }, 0.f, 5.f, k.grav, k.radius, kind, k.damage, e.elem, false, true, k.burst };
        p.volley = volley;
        p.quill = role == enemy::Role::Roller;
        Fling(p);
    }
    if (Paths() && (volley == 0 || g_arrivedVolley != volley)) {   // v120: nobody else is there at that moment
        static uintptr_t balls = 0;
        g_arrivedVolley = volley;
        g_arrivals.Add(reinterpret_cast<const void*>(1 + (++balls & 63u)), t);
    }
    const float loud = std::clamp(1.2f - flat0 / 36.f, 0.3f, 1.f);
    sfx::Play(sfx::Id::Spine, loud, kind == 0 ? 0.72f : kind == 2 ? 0.55f : 1.f);   // each its own voice: the red ones are heard as such
    if (++g_throwLogs <= 16) Log("a %s throws %s from %.1f m (%.1f s away)", enemy::kRoleName[int(role)], k.kind == 0 ? "a blue snowball" : k.kind == 1 ? "three red spines" : "a red ball that bursts", double(flat0), double(t));
}

void SendBack(V3 from, const uint8_t* thrower, const std::vector<Target>& targets, bool big = false) {
    V3 dir = math::Ahead(g_view);
    for (const Target& t : targets) if (t.elem == thrower) dir = math::Unit(math::Sub(t.ball[0], from));
    Thrown p{ from, math::Mul(dir, 28.f), 0.f, 2.5f, 0.f, big ? 0.55f : 0.24f, 0, big ? 400 : 90, nullptr, true, true, 0.f };
    Fling(p, 28);
}

// v70: the ones without a brain of their own (the snowmen that stand or ride, the yetis, the sliding penguins, the
// trolls on lifts) did nothing but walk their paths. Each of them that has a free line to him within 34 m now throws
// from where it is, at its own pace. A few lines are tried a frame, in turn.
size_t g_postTurn = 0;
void Winds(uint8_t* elem, pose::Heave what, float in, bool told = false) {
    if (!told) Say(duo::kWinds, elem, {}, 0.f, float(what), in);
    for (Heaving& h : g_heaves) if (h.elem == elem) { h = { elem, what, 0.f, in, told }; return; }
    if (g_heaves.size() < 24) g_heaves.push_back({ elem, what, 0.f, in, told });
}
// One that stands turns to him while it winds up.
void TurnToHim(uint8_t* elem, V3 at, V3 feet, float dt) {
    float sp = 1.f, yaw = 0.f;
    if (gameplay::creature_ai::Has(elem) || !game::ReadF(elem + game::kElemSpeed, sp) || sp >= 0.05f || !game::ReadF(elem + game::kElemYaw, yaw)) return;
    const V3 to{ feet.x - at.x, 0.f, feet.z - at.z };
    if (std::hypot(to.x, to.z) <= 0.3f) return;
    yaw = enemy::TurnYaw(yaw, enemy::RavenYaw(to), 300.f * dt);
    game::WriteF(elem + game::kElemYaw, yaw);
    game::WriteF(elem + game::kElemYawTo, yaw);
}
void StepHeaves(float dt, const std::vector<Target>& targets) {
    g_turns.Step(dt);
    game::Vec3 feet{};
    const bool have = game::GetPos(feet);
    for (size_t i = 0; i < g_heaves.size();) {
        Heaving& h = g_heaves[i];
        h.t += dt;
        const Target* t = nullptr;
        for (const Target& q : targets) if (q.elem == h.elem) t = &q;
        if (!t || h.t > h.len + pose::kSettle) { h = g_heaves.back(); g_heaves.pop_back(); continue; }
        if (have && h.t < h.len) TurnToHim(h.elem, t->ball[0], h.mate ? g_mate.at : V3{ feet.x, feet.y, feet.z }, dt);
        ++i;
    }
}
pose::Beast BeastAt(uint8_t* elem) { return pose::BeastOf(IdAt(elem)); }
// v118: what every other creature is at, and its movement a little further towards that. Once a picture.
void StepBeasts(float dt, bool alive) {
    if (dt <= 0.f) return;
    if (!alive || !Paths()) { g_moving.clear(); return; }
    std::vector<Target> all;
    Targets(all);
    for (Moving& m : g_moving) m.here = false;
    for (const Target& t : all) {
        if (t.role == enemy::Role::Flyer) continue;
        Moving* m = nullptr;
        for (Moving& q : g_moving) if (q.elem == t.elem) m = &q;
        pose::Doing d;
        int act = 0;
        if (gameplay::creature_ai::Acting(t.elem, act, d.t, d.len, d.goes)) d.act = pose::Act(act);
        for (const Post& p : g_posts) if (p.elem == t.elem && p.aim >= 0.f) d = { p.near_ ? pose::Act::Slam : pose::Act::Toss, p.aimLen - p.aim, p.aimLen, false };
        if (t.role == enemy::Role::Rusher)
            for (const Act& a : g_acts) if (a.elem == t.elem && a.tell > 0.f) d = { pose::Act::Slam, guard::kSlamTell[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)] - a.tell, guard::kSlamTell[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)], false };
        for (const ToldAct& a : g_toldActs) if (a.elem == t.elem) d = { a.act, a.t, a.len, false };   // v125
        if (!m) {
            if (d.act == pose::Act::None || g_moving.size() >= 32) continue;
            const pose::Beast b = BeastAt(t.elem);
            if (b == pose::Beast::Count) continue;
            g_moving.push_back({ t.elem, b });
            m = &g_moving.back();
        }
        m->here = true;
        // A slam or a throw from where it stands has nobody who says that it goes: it goes when its sign is over.
        if (d.act != pose::Act::None) { m->act = d.goes ? pose::Act::None : d.act; m->left = d.len - d.t; m->after = 9.f; }
        else {
            if ((m->act == pose::Act::Slam || m->act == pose::Act::Toss) && m->left < 0.1f) { m->last = m->act; m->after = 0.f; }   // (not one that was shot out of it)
            m->act = pose::Act::None;
            if (m->after < 0.7f) { d = { m->last, m->after, 1.f, true }; m->after += dt; }
        }
        pose::Follow(m->beast, m->now, m->clip, pose::Shows(m->beast, d), d.goes, dt);
        if (d.act == pose::Act::None && pose::Still(m->now)) m->here = false;
    }
    // One that goes down keeps what it was showing, and lets go of it as it falls; out over an edge it flails.
    for (const Falling& f : g_fall) {
        Moving* m = nullptr;
        for (Moving& q : g_moving) if (q.elem == f.elem) m = &q;
        if (!m && f.over && f.role != enemy::Role::Flyer && g_moving.size() < 32) if (const pose::Beast b = BeastAt(f.elem); b != pose::Beast::Count) { g_moving.push_back({ f.elem, b }); m = &g_moving.back(); }
        if (!m) continue;
        m->here = true;
        m->act = pose::Act::None;
        m->after = 9.f;
        pose::Doing d;
        if (f.over) d = { pose::Act::Flail, f.t * kFallTime, 1.f, true };
        pose::Follow(m->beast, m->now, m->clip, pose::Shows(m->beast, d), false, dt);
    }
    std::erase_if(g_moving, [](const Moving& m) { return !m.here; });
}
// v119: what goes its own way and is about to run him over (the sleds on their track, a snowman at full speed): the arrow at
// the crosshair, the last sound half a second before, and nobody else at that moment.
struct Goer { uint8_t* elem; V3 last, vel; float told; bool here, due; float in; };
std::vector<Goer> g_goers;
unsigned g_goerLogs = 0;
void StepPassing(float dt, bool alive) {
    if (dt <= 0.f) return;
    game::Vec3 feet{}, sv{};
    if (!alive || !Paths() || !game::GetPos(feet)) { g_goers.clear(); return; }
    game::GetVelocity(sv);
    std::vector<Target> all;
    Targets(all);
    for (Goer& g : g_goers) g.here = false;
    for (const Target& t : all) {
        if (t.role == enemy::Role::Flyer || gameplay::creature_ai::Managed(t.elem)) continue;
        V3 at;
        if (!ReadPos(t.elem + game::kElemPos, at) || std::hypot(at.x - feet.x, at.z - feet.z) > 40.f) continue;
        Goer* g = nullptr;
        for (Goer& q : g_goers) if (q.elem == t.elem) g = &q;
        if (!g) { if (g_goers.size() < 48) g_goers.push_back({ t.elem, at, {}, 0.f, true, false, 9.f }); continue; }
        const V3 step = math::Sub(at, g->last);
        g->here = true;
        g->last = at;
        g->told = std::max(0.f, g->told - dt);
        g->vel = math::Len(step) < 40.f * dt + 0.2f ? math::Mul(step, 1.f / dt) : V3{};
        g->due = false;
        if (math::Len(g->vel) < 4.5f) continue;
        const V3 rel{ at.x - feet.x, at.y - feet.y, at.z - feet.z };
        const guard::Pass still = guard::Passing(rel, g->vel), on = guard::Passing(rel, math::Sub(g->vel, V3{ sv.x, 0.f, sv.z }));
        const float wide = t.radius[0] + 0.45f;
        for (const guard::Pass& p : { still, on }) if (p.miss < wide && p.in < 1.1f && (!g->due || p.in < g->in)) { g->due = true; g->in = p.in; }
        if (!g->due) continue;
        g_arrivals.Add(t.elem, g->in);
        if (g->in < guard::kRunHeard && g->told <= 0.f) {
            g->told = 1.2f;
            LastSound();
            if (++g_goerLogs <= 12) Log("a %s goes by: there in %.2f s at %.0f m/s", enemy::kRoleName[int(t.role)], double(g->in), double(math::Len(g->vel)));
        }
    }
    std::erase_if(g_goers, [](const Goer& g) { return !g.here; });
}
bool GoesBy(const uint8_t* elem) { for (const Goer& g : g_goers) if (g.elem == elem) return g.due; return false; }
unsigned g_postLogs = 0;
void StepPosts(void* controller, const std::vector<Target>& targets, float dt) {
    if (dt <= 0.f || !Alive() || !game::ray::Usable()) return;
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    static constexpr float kRest[4] = { 4.2f, 3.2f, 2.4f, 1.8f };
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    const V3 chest{ feet.x, feet.y + 0.9f, feet.z };
    for (Post& p : g_posts) p.here = false;
    for (const Target& t : targets) {
        if (t.role == enemy::Role::Flyer || gameplay::creature_ai::Has(t.elem) || herd::Puppet(t.elem)) continue;
        Post* p = nullptr;
        for (Post& q : g_posts) if (q.elem == t.elem) p = &q;
        if (!p) {
            if (g_posts.size() >= 96) continue;
            g_posts.push_back({ t.elem, 1.0f + 2.0f * std::clamp(float(g_rng.Next()), 0.f, 1.f), true, {} });
            continue;
        }
        p->here = true;
        p->wait = std::max(0.f, p->wait - dt);
        // v119: the game lets a yeti throw by itself, every 3.7 s when he is within 10 m, whoever's turn it is. Here it
        // throws when it has the turn, and shows it.
        if (t.role == enemy::Role::Brute && Paths()) if (float own = 0.f; game::ReadF(t.elem + game::kElemLife, own) && own < 0.5f) game::WriteF(t.elem + game::kElemLife, 1.f);
        p->temper.Step(t.role, level, 1e9f, 0.f, 0.f, false, dt);   // v114: only what he shoots at it counts; near, it throws faster anyway (below)
    }
    for (size_t i = 0; i < g_posts.size();) if (!g_posts[i].here) { g_posts[i] = g_posts.back(); g_posts.pop_back(); } else ++i;
    // v116: those that began their attack from close by: now it comes.
    for (Post& p : g_posts) {
        if (p.aim >= 0.f)
            for (const Target& q : targets) if (q.elem == p.elem && q.role != enemy::Role::Thrower) TurnToHim(p.elem, q.ball[0], { feet.x, feet.y, feet.z }, dt);   // v118: the big ones too
        if (p.aim < 0.f || (p.aim -= dt) > 0.f) continue;
        p.aim = -1.f;
        const bool beside = p.near_;
        const Target* t = nullptr;
        for (const Target& q : targets) if (q.elem == p.elem) t = &q;
        if (!t || gameplay::creature_ai::Quiet()) continue;
        if (beside) p.wait = guard::kNearRest[level];
        const V3 at = t->ball[0];
        if (!beside) {                           // v117: from where it stands, wound up: to where he is now
            const V3 from{ at.x, at.y + t->radius[0] * 0.6f, at.z }, start = math::Add(from, math::Mul(math::Unit(math::Sub(chest, from)), t->radius[0] + 0.3f));
            Throw({ p.elem, { start.x, start.y, start.z }, { chest.x, chest.y, chest.z } }, targets, 0, t->role == enemy::Role::Thrower ? int(p.what == pose::Heave::Call) : -1);
            continue;
        }
        if (t->role == enemy::Role::Thrower) {
            const V3 d = math::Unit(math::Sub(chest, at)), start = math::Add(V3{ at.x, at.y + t->radius[0] * 0.5f, at.z }, math::Mul(d, t->radius[0] + 0.2f));
            Throw({ p.elem, { start.x, start.y, start.z }, { chest.x, chest.y, chest.z } }, targets, 0, 0);
        } else {
            const bool big = t->role == enemy::Role::Brute;
            Ground(at, guard::kNear[level] * guard::kPostNear + (big ? 5.f : 3.f), 0.f, 3.f, 2, big ? 20 : 14, big ? 9.f : 7.5f);
            Burst(at, big ? 6 : 4);
            sfx::Play(sfx::Id::Blast, big ? 0.9f : 0.7f, big ? 0.55f : 0.7f);
        }
        if (++g_actLogs <= 24) Log("a %s that stands: its attack from close by", enemy::kRoleName[int(t->role)]);
    }
    if (gameplay::creature_ai::Quiet() || g_posts.empty() || !g_turns.May()) return;   // v117: they take turns
    if (Paths()) {   // v114: enough on their way to him already
        int coming = 0;
        for (const Thrown& p : g_thrown) coming += !p.back && !p.roll;
        if (coming >= guard::kComing[level]) return;
    }
    for (int tries = 0, cast = 0; tries < int(g_posts.size()) && cast < 3 && g_turns.May(); ++tries) {
        Post& p = g_posts[g_postTurn++ % g_posts.size()];
        if (p.wait > 0.f) continue;
        const Target* t = nullptr;
        for (const Target& q : targets) if (q.elem == p.elem) t = &q;
        if (!t || (p.temper.fire <= 0.f && TheirsAt(p.elem, t->ball[0]))) continue;   // v125: nearer to the partner, unless he shot at it
        const V3 from{ t->ball[0].x, t->ball[0].y + t->radius[0] * 0.6f, t->ball[0].z };
        const V3 d = math::Sub(chest, from);
        const float len = math::Len(d);
        const bool under = Paths() && (p.temper.fire > 0.f || len < guard::NearOf(t->role, level));   // v114
        if (len < (under ? 2.f : 3.f) || len > (under ? 55.f : 34.f) || std::fabs(d.y) > 16.f) { p.wait = 0.4f; continue; }
        if (p.aim >= 0.f) continue;
        ++cast;
        const V3 dir = math::Mul(d, 1.f / len);
        const V3 start = math::Add(from, math::Mul(dir, t->radius[0] + 0.3f));
        game::ray::Hit hit;
        if (game::ray::Cast(controller, start.x, start.y, start.z, dir.x, dir.y, dir.z, len - t->radius[0] - 0.8f, hit) == 1) { p.wait = 0.5f; continue; }
        if (Paths() && len < guard::kNear[level] * guard::kPostNear && std::fabs(d.y) < 2.6f && t->role != enemy::Role::Leaper && t->role != enemy::Role::Roller && !WarningBusy() && g_arrivals.Free(p.elem, guard::kNearTell[level] + len / 9.f, guard::kApart[level])) {   // v116
            p.aim = guard::kNearTell[level];
            p.wait = p.aim + 0.2f;
            p.near_ = true;
            g_turns.Take(level);
            p.aimLen = p.aim;
            g_arrivals.Add(p.elem, p.aim + len / 9.f);   // v118
            if (t->role == enemy::Role::Thrower) Winds(p.elem, pose::Heave::Fan, p.aim); else SayActs(p.elem, pose::Act::Slam, p.aim);
            StartWarning();
            sfx::Play(sfx::Id::WarpOut, std::clamp(1.1f - len / 20.f, 0.4f, 0.8f), t->role == enemy::Role::Thrower ? 2.3f : 1.6f);
            continue;
        }
        p.wait = (under ? guard::kTossFire[level] : Paths() ? guard::kTossCalm[level] : kRest[level]) * (0.85f + 0.3f * std::clamp(float(g_rng.Next()), 0.f, 1.f)) * (t->role == enemy::Role::Brute ? 1.5f : 1.f);
        if (Paths() && !g_arrivals.Free(p.elem, guard::BallIn(len, level), guard::kApart[level])) { p.wait = 0.2f; continue; }   // v120
        // v117: it is seen to wind up first. A ring of icicles only while no other one is about to come down.
        float sp = 0.f;
        game::ReadF(p.elem + game::kElemSpeed, sp);
        bool ring = false;
        for (const Zone& z : g_zones) ring = ring || (z.kind == 0 && z.age < z.warn);
        p.near_ = false;
        p.aim = p.aimLen = guard::kHeave[level];
        p.wait += p.aim;
        p.what = t->role == enemy::Role::Thrower && sp < 0.05f && !ring && (++g_alt & 1u) ? pose::Heave::Call : pose::Heave::Throw;
        if (t->role == enemy::Role::Thrower) Winds(p.elem, p.what, p.aim); else SayActs(p.elem, pose::Act::Toss, p.aim);
        g_turns.Take(level);
        if (++g_postLogs <= 12) Log("a %s without a brain throws from where it is (%.0f m)", enemy::kRoleName[int(t->role)], double(len));
    }
}

// v114: he fired along this line: whoever it meets or goes close by answers, those without a brain too.
void AnsweredFrom(V3 eye, V3 dir, float wide) {
    if (!Paths()) return;
    const float from[3] = { eye.x, eye.y, eye.z }, way[3] = { dir.x, dir.y, dir.z };
    gameplay::creature_ai::ShotAt(from, way, 90.f, wide);
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    int late = 0;
    std::vector<Target> all;
    Targets(all);
    if (level > 0)                           // v116: a raven he shoots at comes next, and soon
        for (const Target& t : all)
            if (t.role == enemy::Role::Flyer && guard::Miss(eye, dir, guard::kDiveShot, t.ball[0]) < wide * 0.6f + t.radius[0]) { g_birdShot = t.elem; g_birdRest = std::min(g_birdRest, guard::kReact[level]); break; }
    for (const Target& t : all)
        for (Post& p : g_posts)
            if (p.elem == t.elem && guard::Miss(eye, dir, 90.f, t.ball[0]) < wide + t.radius[0] && p.temper.ShotAt(t.role, level, 1e9f))
                p.wait = std::min(p.wait, guard::kReact[level] * (1.f + 0.6f * float(late++)) + 0.4f);
}

// v72: a parry feeds the weapon in his hand. grade 1 a parry, 2 a perfect one (the key just before it met him), 3 a
// feat (all three sent back, a red ball, a creature knocked down). The knife has nothing to load: health instead.
int Refill(int grade) {
    static constexpr int kParryAmmo[int(math::Ammo::Count)] = { 0, 6, 2, 1, 1, 1 };
    const math::Ammo a = math::Def(g_gun).ammo;
    if (a == math::Ammo::None) { g_health = std::min(math::kHealth, g_health + 4 * grade); return 0; }
    const int before = g_kit.ammo[int(a)];
    math::AddAmmo(g_kit, a, kParryAmmo[int(a)] * grade);
    const int got = g_kit.ammo[int(a)] - before;
    if (got > 0) sfx::Play(sfx::Id::Ammo, 0.7f, 1.25f);
    return got;
}

// v83: sinceParry: s since the parry key (large: not parrying); met(where, what): a parry met something here.
void StepZones(float dt, float sinceParry, const std::function<void(V3, const char*)>& met) {
    game::Vec3 feet{};
    const bool have = game::GetPos(feet) && Alive();
    const bool tight = math::ParryGrade(sinceParry, true) > 0 && Alive(), any = math::ParryGrade(sinceParry, false) > 0 && Alive();
    bool swept = false;
    for (size_t i = 0; i < g_zones.size();) {
        Zone& z = g_zones[i];
        z.age += dt;
        {   // v72: seen, or behind something: one in four a frame
            static unsigned look = 0;
            if ((look++ & 3u) == (unsigned(i) & 3u) && g_ctl && game::ray::Usable()) {
                const V3 eye = Eye(), d = math::Sub(V3{ z.at.x, z.at.y + 0.5f, z.at.z }, eye);
                const float l = math::Len(d);
                game::ray::Hit hit;
                z.seen = l < 1.5f || z.kind == 2 || game::ray::Cast(g_ctl, eye.x, eye.y, eye.z, d.x / l, d.y / l, d.z / l, l - 0.6f, hit) != 1;
            }
        }
        const float hd = std::sqrt((feet.x - z.at.x) * (feet.x - z.at.x) + (feet.z - z.at.z) * (feet.z - z.at.z)), up = feet.y - z.at.y;
        bool gone = z.age > z.life;
        switch (z.kind) {
        case 0: case 4:
            if (!z.hit && z.age >= z.warn) {
                z.hit = true;
                z.life = z.warn + kShatterTime;       // v103: they are seen flying to pieces
                if (!afx::Ready()) Burst({ z.at.x, z.at.y + 0.3f, z.at.z }, 4);
                sfx::Play(sfx::Id::Break, std::clamp(1.1f - hd / 25.f, 0.2f, 1.f), 0.8f);
                if (have && hd < z.radius && up > -2.f && up < 3.f) {
                    if (tight) { z.tick = 1.9f; met(V3{ feet.x, feet.y + 1.8f, feet.z }, "Icicle shattered"); }   // v83: struck out of the air over his head
                    else HurtBy(z.damage, { z.at.x, z.at.y + 3.f, z.at.z }, "falling icicles");
                }
            } else if (!z.hit && !z.cued && z.warn - z.age < math::kParryTight && have && hd < z.radius) { z.cued = true; Cue(); }
            break;
        case 1:
            z.tick -= dt;
            if (have && hd < z.radius && up > -0.8f && up < 1.2f && z.tick <= 0.f) { z.tick = 0.6f; HurtBy(z.damage, z.at, "a burning patch"); }
            break;
        case 2: {
            const float r = z.grow * z.age;
            WaveGround(z, r, dt);
            const bool level = up > -1.5f && up < 0.55f;
            // v83: a parry just before it reaches him breaks the wave (all of it: it falls apart where it runs).
            if (have && !z.hit && tight && level && hd - r > -0.7f && hd - r < z.grow * math::kParryTight + 0.9f) {
                const float l = std::max(0.1f, hd);
                const V3 front{ z.at.x + (feet.x - z.at.x) / l * r, z.at.y + 0.4f, z.at.z + (feet.z - z.at.z) / l * r };
                for (int k = 0; k < 6; ++k) Burst({ z.at.x + std::cos(float(k) * 1.047f) * r, z.at.y + 0.3f, z.at.z + std::sin(float(k) * 1.047f) * r }, 1);
                met(front, "Wave broken");
                gone = true;
                break;
            }
            if (have && !z.hit && !z.cued && level && hd > r && hd - r < z.grow * math::kParryTight + 0.3f) { z.cued = true; Cue(); }
            if (have && !z.hit && std::fabs(hd - r) < 0.7f && level && !math::Sliding(g_moves)) { z.hit = true;   // v83: a slide goes under it
                HurtBy(z.damage, z.at, "a ring of snow"); }
            if (r > z.radius) gone = true;
            break;
        }
        default:
            // v83: a parry sweeps away the spines lying before him (all within reach, one answer for them all).
            if (have && any && hd < 2.6f && std::fabs(up) < 1.2f) {
                const V3 a = math::Ahead(g_view);
                if (hd < 0.9f || ((z.at.x - feet.x) * a.x + (z.at.z - feet.z) * a.z) / hd > 0.1f) {
                    Burst({ z.at.x, z.at.y + 0.2f, z.at.z }, 1);
                    if (!swept) { swept = true; met(V3{ z.at.x, z.at.y + 0.3f, z.at.z }, "Spines swept away"); }
                    gone = true;
                    break;
                }
            }
            if (have && hd < z.radius && std::fabs(up) < 0.5f) { HurtBy(z.damage, z.at, "spines on the ground"); gone = true; }
            break;
        }
        if (gone) { g_zones[i] = g_zones.back(); g_zones.pop_back(); } else ++i;
    }
}

// v71: what each kind does by itself, at its own pace: the troll's slam, the hedgehog's trail, the raven's icicle, the
// little yeti's landing.
void StepActs(const std::vector<Target>& targets, float dt) {
    g_tells.clear();
    if (dt <= 0.f || !Alive()) return;
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    static constexpr float kWait[4] = { 11.f, 8.5f, 7.f, 5.5f };
    const bool paths = Paths();   // v113: along the path it stands on, more often and from further off
    const float waveFar = paths ? guard::kWaveFar : 11.f;
    static constexpr float kOldTell[4] = { 0.8f, 0.6f, 0.45f, 0.35f };   // v77: the slam is announced: a red mark over the troll
    const float tellFor = paths ? guard::kSlamTell[level] : kOldTell[level];   // v118
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    const auto chance = [] { return std::clamp(float(g_rng.Next()), 0.f, 1.f); };
    for (Act& a : g_acts) a.here = false;
    for (const Post& p : g_posts)            // v116: the mark over one that stands and is about to strike
        if (p.aim > 0.f && g_tells.size() < 8)
            for (const Target& t : targets) if (t.elem == p.elem && (p.near_ || t.role != enemy::Role::Thrower)) {   // (a snowman far off shows it with its whole body)
                g_tells.push_back({ { t.ball[0].x, t.ball[0].y + t.radius[0] + 0.65f, t.ball[0].z }, true, p.aim }); break; }
    for (const Target& t : targets) {
        if (t.role == enemy::Role::Thrower || t.role == enemy::Role::Brute) continue;
        Act* a = nullptr;
        for (Act& q : g_acts) if (q.elem == t.elem) a = &q;
        if (!a) {
            if (g_acts.size() < 96) g_acts.push_back({ t.elem, 2.f + 4.f * chance(), t.ball[0], false, true });
            continue;
        }
        a->here = true;
        a->wait = std::max(0.f, a->wait - dt);
        const V3 at = t.ball[0];
        const float hd = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.z - at.z) * (feet.z - at.z)), up = at.y - feet.y;
        if (a->tell <= 0.f && !gameplay::creature_ai::Off(t.elem) && TheirsAt(t.elem, at)) { a->last = at; a->air = false; continue; }   // v125
        const bool due = a->tell > 0.f && (a->tell -= dt) <= 0.f;
        if (a->tell > 0.f && g_tells.size() < 8) g_tells.push_back({ { at.x, at.y + t.radius[0] + 0.65f, at.z }, true, a->tell });
        const float angry = paths ? gameplay::creature_ai::AngryFor(t.elem) : 0.f;   // v114: the same mark as it starts to come for him
        if (angry > 0.f && angry < 0.5f && a->tell <= 0.f && g_tells.size() < 8) g_tells.push_back({ { at.x, at.y + t.radius[0] + 0.65f, at.z }, true, 0.5f - angry });
        switch (t.role) {
        case enemy::Role::Rusher:                       // off its path and near: it slams the ground, a ring runs out, he jumps it
            if (a->wait <= 0.f && a->tell <= 0.f && !due && (gameplay::creature_ai::Managed(t.elem) || (paths && hd < guard::kNear[level] && gameplay::creature_ai::Planted(t.elem))) &&
                hd > (angry > 0.f ? 6.5f : 3.f) && hd < waveFar && std::fabs(up) < 2.f && gameplay::creature_ai::CanSpecial(t.elem) &&
                !gameplay::creature_ai::Walled(t.elem)) {
                V3 from;
                if (paths && (!ReadPos(t.elem + game::kElemPos, from) || !guard::Joined(from, { feet.x, feet.y, feet.z }, LevelRay))) { a->wait = 0.8f; break; }   // no way for a wave: it throws
                if (paths && !g_arrivals.Free(t.elem, tellFor + hd / 7.5f, guard::kApart[level])) { a->wait = 0.3f; break; }   // v118: not together with somebody else
                if (paths) g_arrivals.Add(t.elem, tellFor + hd / 7.5f);
                a->tell = tellFor;
                gameplay::creature_ai::StartSpecial(t.elem, a->tell + .12f);
                SayActs(t.elem, pose::Act::Slam, a->tell);
                sfx::Play(sfx::Id::WarpOut, std::clamp(1.0f - hd / 20.f, 0.3f, 0.7f), 1.9f);
            }
            if (due && (gameplay::creature_ai::Harmless(t.elem) || gameplay::creature_ai::Walled(t.elem))) {
                a->wait = 2.f;
                break;
            }
            if (due) {
                a->wait = (paths ? guard::kWaveRest[level] : kWait[level]) * (0.8f + 0.4f * chance());
                Ground(at, paths ? guard::kWaveEnd : 12.f, 0.f, 3.f, 2, 14, 7.5f);
                Burst(at, 4);
                sfx::Play(sfx::Id::Blast, std::clamp(1.1f - hd / 20.f, 0.3f, 0.9f), 0.7f);
                if (++g_actLogs <= 24) Log("a troll slams the ground %.0f m away", double(hd));
            }
            break;
        case enemy::Role::Roller: {                     // where it rolls it leaves spines lying
            const float moved = math::Len(math::Sub(at, a->last));
            if (moved > 30.f) a->last = at;
            else if (moved > 2.2f && gameplay::creature_ai::Charging(t.elem)) {
                a->last = at;
                int lying = 0;
                for (const Zone& z : g_zones) lying += z.kind == 3;
                if (lying < 12) Ground(at, 0.75f, 0.f, 7.f, 3, 6);
            }
            break;
        }
        case enemy::Role::Flyer:                        // above him: an icicle let fall, its mark on the ground first
            if (a->tell > 0.f) {
                const V3 look{ feet.x - at.x, 0.f, feet.z - at.z };
                if (std::hypot(look.x, look.z) > 0.1f) {
                    float curYaw = 0.f;
                    if (!game::ReadF(t.elem + game::kElemYaw, curYaw)) curYaw = enemy::RavenYaw(look);
                    const float nextYaw = enemy::TurnYaw(curYaw, enemy::RavenYaw(look), 420.f * dt);
                    game::WriteF(t.elem + game::kElemYaw, nextYaw);
                    game::WriteF(t.elem + game::kElemYawTo, nextYaw);
                }
            }
            if (a->wait <= 0.f && hd < 6.f && up > 2.5f && up < 18.f && gameplay::creature_ai::CanSpecial(t.elem)) {
                gameplay::creature_ai::StartSpecial(t.elem, 0.f);
                a->wait = kWait[level] * (0.6f + 0.3f * chance());
                Ground({ feet.x, feet.y, feet.z }, 1.4f, 1.0f, 1.5f, 4, 16);
                a->tell = 1.0f;                         // (only the mark: the icicle is on its way)
                sfx::Play(sfx::Id::WarpOut, 0.5f, 1.6f);
                if (++g_actLogs <= 24) Log("a raven lets an icicle fall from %.0f m above", double(up));
            }
            break;
        case enemy::Role::Leaper: {                     // where it lands a small ring runs out
            const bool air = gameplay::creature_ai::Airborne(t.elem);
            if (a->air && !air && hd < 9.f) {
                Ground(at, 5.f, 0.f, 1.5f, 2, 10, 7.f);
                sfx::Play(sfx::Id::Blast, 0.4f, 1.1f);
            }
            a->air = air;
            break;
        }
        default: break;
        }
    }
    for (size_t i = 0; i < g_acts.size();) if (!g_acts[i].here) { g_acts[i] = g_acts.back(); g_acts.pop_back(); } else ++i;
}

// v78: who is open. While a hedgehog rolls or a brute charges, the way it goes is kept; when it stops, it is open for
// a moment: the hedgehog anywhere (it has uncurled), the brute in its back (it has run past and must turn).
void StepOpenings(const std::vector<Target>& targets) {
    for (auto& o : g_openings) o.second.here = false;
    for (const Target& t : targets) {
        if (t.role != enemy::Role::Roller && t.role != enemy::Role::Brute && !(t.role == enemy::Role::Leaper && Paths() && guard::Slides(IdAt(t.elem)))) continue;   // v119: and the penguins
        const bool busy = gameplay::creature_ai::Charging(t.elem) || gameplay::creature_ai::Rushing(t.elem);
        auto it = g_openings.find(t.elem);
        if (it == g_openings.end()) {
            if (!busy || g_openings.size() >= 64) continue;
            it = g_openings.emplace(t.elem, Opening{ t.ball[0], {}, false, 0.0, true }).first;
        }
        Opening& o = it->second;
        o.here = true;
        if (busy) {
            const V2 d{ t.ball[0].x - o.last.x, t.ball[0].z - o.last.z };
            const float l = math::Len(d);
            if (l > 0.02f) { o.dir = { d.x / l, d.z / l }; o.last = t.ball[0]; }
        } else if (o.busy) o.until = Now() + double(t.role == enemy::Role::Brute ? enemy::kOpenFor : enemy::kUncurlFor) + (g_trial ? .25 : 0.);
        o.busy = busy;
    }
    // Through the scope the weak spots glint: a head, a hedgehog just uncurled, the back of a brute that ran past.
    g_glints.clear();
    if (ZoomNow() > 0) {
        const V3 eye = Eye();
        for (const Target& t : targets) {
            if (g_glints.size() >= 24) break;
            const auto o = g_openings.find(t.elem);
            const bool open = o != g_openings.end() && !o->second.busy && Now() < o->second.until;
            const bool two = t.radius[1] > 0.f && t.ball[1].y > t.ball[0].y + 0.1f;
            if (t.role == enemy::Role::Roller) { if (open) g_glints.push_back(t.ball[0]); continue; }
            if (t.role == enemy::Role::Flyer) continue;
            if (two) g_glints.push_back(t.ball[1]);
            else g_glints.push_back({ t.ball[0].x, t.ball[0].y + 0.72f * (t.radius[0] - 0.12f), t.ball[0].z });
            if (t.role == enemy::Role::Brute && open && o->second.dir.x * (t.ball[0].x - eye.x) + o->second.dir.z * (t.ball[0].z - eye.z) > 0.f)
                g_glints.push_back({ t.ball[0].x - o->second.dir.x * t.radius[0] * 0.8f, t.ball[0].y, t.ball[0].z - o->second.dir.z * t.radius[0] * 0.8f });
        }
    }
    for (auto it = g_openings.begin(); it != g_openings.end();) it = !it->second.here || (!it->second.busy && Now() > it->second.until) ? g_openings.erase(it) : std::next(it);
}

void StepThrown(void* controller, float dt) {
    DeathAskFrame();
    std::vector<Target> targets;
    Targets(targets);
    StepOpenings(targets);
    g_ctl = controller;
    HearAll(true);                            // v125
    StepKick(targets);
    StepHeaves(dt, targets);
    StepPosts(controller, targets, dt);
    for (size_t i = 0; i < g_later.size();) {
        if ((g_later[i].in -= dt) > 0.f) { ++i; continue; }
        const Later l = g_later[i];
        g_later.erase(g_later.begin() + i);
        Throw(l.e, targets, l.volley);
    }
    gameplay::creature_ai::TossEvent e{};
    while (gameplay::creature_ai::TakeToss(e)) Throw(e, targets);
    game::Vec3 feet{};
    const bool have = game::GetPos(feet);
    const V3 eye = Eye(), ahead = math::Ahead(g_view);
    const float sinceParry = float(Now() - g_parryAt);
    const bool parrying = sinceParry >= 0.f && sinceParry < kParryWindow && Alive();
    const auto inReach = [&](V3 p) {
        const V3 d = math::Sub(p, eye);
        const float l = math::Len(d);
        return l < kParryReach && (l < 0.8f || (d.x * ahead.x + d.y * ahead.y + d.z * ahead.z) / l > 0.1f);
    };
    const bool perfect = math::ParryGrade(sinceParry, false) == 2;   // v72: the key just before it met him
    const bool tight = parrying && math::ParryGrade(sinceParry, true) > 0;   // v83: what the gold things ask for
    const auto parried = [&](V3 at, int grade, const char* what) {
        ++g_parries;
        g_protectUntil = std::max(g_protectUntil, Now() + 0.3);   // v119: nothing else gets through in the same moment
        Clash(at, grade);
        g_health = std::min(math::kHealth, g_health + 6);
        Burst(at, 3);
        sfx::Play(sfx::Id::Parry);
        const int got = Refill(grade);
        if (got > 0) Note(false, "%s  +%d", what, got); else Note(false, "%s", what);
        if (g_parries <= 30) Log("%s (parry %u, grade %d, %d rounds)", what, g_parries, grade, got);
    };
    {
        static double metAt = -1.0;   // one answer for one press, however much it met on the ground
        StepZones(dt, Alive() ? sinceParry : 99.f, [&](V3 at, const char* what) {
            if (metAt == g_parryAt) { Burst(at, 3, enemy::Role::Count, true); return; }
            metAt = g_parryAt;
            parried(at, 2, what);
        });
    }
    if (!gameplay::creature_ai::Quiet()) StepActs(targets, dt); else g_tells.clear();
    // v71: a parry that meets a penguin or a little yeti before him (on its slide, in its leap) throws it on its back.
    {
        static double flipped = -1.0, struck = -1.0;
        if (parrying && flipped != g_parryAt && struck != g_parryAt)
            for (Target& t : targets) {
                if (!t.elem || t.role != enemy::Role::Leaper) continue;
                const V3 d = math::Sub(t.ball[0], eye);
                const float l = math::Len(d);
                if (l > 2.9f || (l > 0.8f && (d.x * ahead.x + d.y * ahead.y + d.z * ahead.z) / l < 0.2f)) continue;
                const bool over = Overboard(t.elem, 45, guard::kParried, Away(t.ball[0]), "a parry");   // v113
                if (!over && !gameplay::creature_ai::Shove(t.elem, 2.6f, 1.4f)) continue;
                flipped = g_parryAt;
                if (!over) { g_openElem = t.elem; g_openUntil = Now() + 2.6; }
                parried(t.ball[0], 3, "Knocked down");
                break;
            }
        // v72: and one that meets a creature's own strike (a troll's swing, a charge, a hedgehog rolling in, a raven's
        // dive) stops it: it staggers, the next hit on it counts double, and it lets something fall.

        if (parrying && struck != g_parryAt && flipped != g_parryAt)
            for (Target& t : targets) {
                if (!t.elem) continue;
                const V3 d = math::Sub(t.ball[0], eye);
                const float l = math::Len(d);
                if (l > 3.0f + t.radius[0] || (l > 0.8f && (d.x * ahead.x + d.y * ahead.y + d.z * ahead.z) / l < 0.2f)) continue;
                bool ok = false;
                const V3 at = t.ball[0];
                const uint8_t* who = t.elem;
                if (t.role == enemy::Role::Flyer) {
                    for (const Bird& b : g_birds) ok = ok || b.elem == t.elem;      // on its dive
                    // v119: down it goes. 45 was less than one has from chapter 4 of Nightmare on: it came through the parry and hit him.
                    if (ok && Damage(t, 90, at, l)) t.elem = nullptr;
                } else ok = gameplay::creature_ai::Parry(t.elem);
                if (!ok && t.role == enemy::Role::Rusher)   // v83: a troll winding up for its slam: the slam does not come
                    for (Act& a : g_acts)
                        if (a.elem == t.elem && a.tell > 0.f) {
                            a.tell = 0.f;
                            a.wait = 6.f;
                            gameplay::creature_ai::Shove(t.elem, 1.5f, 0.8f);
                            ok = true;
                        }
                if (!ok) continue;
                if (t.elem && t.role != enemy::Role::Flyer && Overboard(t.elem, 45, guard::kParried, Away(at), "a parry")) t.elem = nullptr;   // v113
                struck = g_parryAt;
                if (t.elem) { g_openElem = t.elem; g_openUntil = Now() + 2.5; }
                if (const math::Dropped dr = math::Drop(g_kit, 0.f, g_rng.Next(), false); dr.kind != math::Ammo::None && g_boxes.size() < 24 && who)
                    g_boxes.push_back({ { at.x, at.y + 0.3f, at.z }, dr.kind, std::max(1, dr.count / 2), 0.f, false });
                parried(at, perfect ? 2 : 1, perfect ? "Perfect parry" : "Parried");
                break;
            }
        // Give attack counters priority. An ordinary swat creates a short opening without ammo or drops.
        if (parrying && flipped != g_parryAt && struck != g_parryAt) {
            Target* nearest = nullptr;
            float reach = 2.1f;
            for (Target& t : targets) {
                if (!t.elem) continue;
                const V3 d = math::Sub(t.ball[0], eye);
                const float l = math::Len(d);
                if (l - t.radius[0] >= reach || (l > .8f && d.x*ahead.x + d.y*ahead.y + d.z*ahead.z < .5f*l)) continue;
                nearest = &t;
                reach = l - t.radius[0];
            }
            if (nearest) {
                Target& t = *nearest;
                struck = g_parryAt;
                const V3 at = t.ball[0];
                if (!gameplay::creature_ai::Shove(t.elem, .75f, .85f) && Damage(t, 15, at, math::Len(math::Sub(at, eye)))) t.elem = nullptr;
                if (t.elem) { g_openElem = t.elem; g_openUntil = Now() + .85; }
                Burst(at, 3, enemy::Role::Count, true);
                sfx::Play(sfx::Id::Parry);
                Clash(at, 0);
            }
        }
    }
    // The game's own snowballs: a snowman's. Which is whose is seen once, by who stands where it came from.
    for (GameBall& b : g_gameBalls) b.here = false;
    game::ForEachElement([&](const game::Element& el) {
        if (el.behaviour != game::kBehaviourBullet || (el.flags & 3u)) return true;
        GameBall* b = nullptr;
        for (GameBall& g : g_gameBalls) if (g.elem == el.elem) b = &g;
        const V3 at{ el.pos.x, el.pos.y, el.pos.z };
        if (!b) {
            if (g_gameBalls.size() >= 24) return true;
            GameBall n{ el.elem, nullptr, false, at, {}, true };
            float best = 7.f * 7.f;
            for (const Target& t : targets) {
                if (t.role != enemy::Role::Thrower) continue;
                const V3 d = math::Sub(t.ball[0], at);
                const float dd = d.x * d.x + d.y * d.y + d.z * d.z;
                float sp = 0.f;
                if (dd < best) { best = dd; n.thrower = t.elem; game::ReadF(t.elem + game::kElemSpeed, sp); n.red = sp < 0.05f; }   // one that stands: red
            }
            g_gameBalls.push_back(n);
            b = &g_gameBalls.back();
        }
        if (dt > 0.f) b->vel = math::Mul(math::Sub(at, b->pos), 1.f / dt);
        b->pos = at;
        b->here = true;
        if ((b->red ? tight : parrying) && inReach(at)) {   // v83: the red one too, by a parry just before it
            game::WriteF(el.elem + game::kElemLife, 0.01f);      // the game's ball is over; ours flies back
            SendBack(at, b->thrower, targets);
            parried(at, perfect ? 2 : 1, perfect ? "Perfect" : "Sent back");
            b->here = false;
        }
        return true;
    });
    for (size_t i = 0; i < g_gameBalls.size();) if (!g_gameBalls[i].here) { g_gameBalls[i] = g_gameBalls.back(); g_gameBalls.pop_back(); } else ++i;

    static unsigned look = 0;
    for (size_t i = 0; i < g_thrown.size();) {
        Thrown& p = g_thrown[i];
        p.vel.y -= p.grav * dt;
        p.age += dt;
        if (p.roll) {                             // v71: it stays on the ground and grows; over an edge it is gone
            p.radius = std::min(1.5f, 0.45f + 0.30f * p.age);
            float gy = 0.f;
            if (GroundY({ p.pos.x, p.pos.y - p.radius + 0.3f, p.pos.z }, gy) && std::fabs(gy + p.radius - p.pos.y) < 1.6f) {
                p.pos.y = gy + p.radius;
                const V3 foot{ p.pos.x, gy, p.pos.z };   // v102: its track
                if (!p.paths || math::Len(math::Sub(foot, p.path[size_t(p.paths - 1)])) > 0.44f) {
                    if (p.paths == int(p.path.size())) { std::move(p.path.begin() + 1, p.path.end(), p.path.begin()); --p.paths; }
                    p.path[size_t(p.paths++)] = foot;
                }
            }
            else p.life = 0.f;
        }
        const float len = math::Len(p.vel) * dt;
        const V3 dir = math::Unit(p.vel);
        bool gone = p.age > p.life, burst = false;
        V3 off{};                                 // v103: straight away from what it meets
        game::ray::Hit hit;
        if (!gone && game::ray::Usable() && game::ray::Cast(controller, p.pos.x, p.pos.y, p.pos.z, dir.x, dir.y, dir.z, len + 0.1f, hit) == 1 && hit.dist <= len + 0.05f) {
            gone = burst = true;
            off = math::Unit({ hit.nx, hit.ny, hit.nz });
            p.pos = math::Add(p.pos, math::Mul(dir, std::max(0.f, hit.dist - 0.03f)));
        }
        if (!gone && p.back) {                    // on its way back: the first of them it meets
            for (Target& t : targets) {
                if (!t.elem) continue;
                const float d = math::HitBall(p.pos, dir, t.ball[0], t.radius[0] + 0.35f);
                if (d < 0.f || d > len + 0.1f) continue;
                if (!p.theirs) {
                    if (Damage(t, p.damage, t.ball[0], 3.f)) t.elem = nullptr;
                    React(1.f, 0.6f, 2.f, guard::kSentBack, "its own snowball");
                }
                gone = burst = true;
                off = math::Mul(dir, -1.f);
                break;
            }
        } else if (!gone && have && Alive()) {
            const V3 chestNow{ feet.x, feet.y + 0.9f, feet.z };
            if (p.kind != 0 && !p.cued) {   // v83: a gold one: "now" when it is one tight parry away
                const V3 d = math::Sub(chestNow, p.pos);
                const float l = math::Len(d), closing = l > 0.01f ? math::Dot(p.vel, d) / l : 0.f;
                if (closing > 1.f && (l - p.radius - 0.4f) / closing < math::kParryTight) { p.cued = true; Cue(); }
            }
            if (Paths() && !p.heard && p.kind != 6) {   // v120: heard half a second before it is there: high = blue, parry it; low = red, step aside
                game::Vec3 own{};
                game::GetVelocity(own);
                const guard::Pass on = guard::Passing({ p.pos.x - feet.x, 0.f, p.pos.z - feet.z }, { p.vel.x - own.x, 0.f, p.vel.z - own.z });
                if (on.miss < guard::kBallNear && on.in < guard::kBallHeard) {
                    p.heard = true;
                    if (!p.volley || g_heardVolley != p.volley) { g_heardVolley = p.volley; sfx::Play(sfx::Id::WarpOut, 0.55f, p.kind == 0 ? 2.6f : 1.5f); }
                }
            }
            if (p.kind == 6 && tight && math::Len(math::Sub(p.pos, eye)) < kParryReach + p.radius) {   // v83: the rolling snowball: struck apart
                const V3 at = p.pos;
                SayGone(p);
                g_thrown.erase(g_thrown.begin() + i);
                Burst(at, 5);
                parried(at, 3, "Snowball broken");
                continue;
            }
            if ((p.kind == 0 ? parrying : (p.kind == 1 || p.kind == 2) && tight) && inReach(p.pos)) {   // v72: the red ball too; v83: and the spines, all by a parry just before
                const V3 at = p.pos;
                const uint8_t* who = p.from;
                const int vol = p.volley;
                const bool redBall = p.kind == 2, spine = p.kind == 1;
                SayGone(p);
                g_thrown.erase(g_thrown.begin() + i);
                bool big = false;
                if (vol) { if (g_volleyOf != vol) { g_volleyOf = vol; g_volleyN = 0; } big = ++g_volleyN == 3; }
                SendBack(at, who, targets, big || redBall);
                parried(at, big || redBall ? 3 : perfect ? 2 : 1, redBall ? "Red ball sent back" : spine ? "Spine sent back" : big ? "All three sent back" : perfect ? "Perfect" : "Sent back");
                continue;
            }
            for (float h : { 0.45f, 1.2f }) {     // his body: two balls
                if (math::Sliding(g_moves) && (h > 1.f || p.pos.y > feet.y + 0.85f)) continue;   // v83: in a slide he is low: what flies goes over him
                const float d = math::HitBall(p.pos, dir, V3{ feet.x, feet.y + h, feet.z }, 0.42f + p.radius);
                if (d < 0.f || d > len + 0.05f) continue;
                SayGone(p);
                HurtBy(p.damage, p.pos, p.kind == 0 ? "a snowball" : p.kind == 1 ? "a spine" : p.kind == 6 ? "a rolling snowball" : "a ball that burst");
                gone = burst = true;
                break;
            }
        }
        if (!gone && p.theirs && !p.back && MateMeets(p.pos, dir, len, p.radius)) gone = burst = true;   // v125: it has reached the partner
        if (gone) {
            const V3 at = p.pos;
            if (burst && (p.kind == 2 || !afx::Ready())) Burst(at, p.kind == 2 || p.kind == 6 ? 5 : 1);
            else if (burst) AddSplat(at, off, p.kind == 6 ? p.radius : p.quill ? 0.20f : p.radius * 1.7f, p.quill);
            if (burst && p.burst > 0.f) AddZone(at, 2.4f, 0.f, 4.5f, 1, 8);   // v71: where the heavy one lands it burns for a while
            if (burst && p.burst > 0.f && have) {   // the heavy one: whoever stands near where it lands
                const float d = math::Len(math::Sub(V3{ feet.x, feet.y + 0.8f, feet.z }, at));
                if (d < p.burst) HurtBy(p.damage * 6 / 10, at, "a ball that burst");
                g_blasts[g_blastAt] = { at, p.burst, 0.f };
                g_blastAt = (g_blastAt + 1) % int(std::size(g_blasts));
                sfx::Play(sfx::Id::Blast, std::clamp(1.f - d / 30.f, 0.2f, 0.8f), 1.25f);
            }
            g_thrown.erase(g_thrown.begin() + i);
            continue;
        }
        p.pos = math::Add(p.pos, math::Mul(p.vel, dt));
        if ((look++ & 3u) == (unsigned(i) & 3u) && game::ray::Usable()) {   // seen, or behind something: one in four a frame
            const V3 d = math::Sub(p.pos, eye);
            const float l = math::Len(d);
            p.seen = l < 0.7f || game::ray::Cast(controller, eye.x, eye.y, eye.z, d.x / l, d.y / l, d.z / l, l - 0.3f, hit) != 1;
            // v83: and the ground under it, for its shadow (as far as 10 m down)
            p.floor = !p.roll && game::ray::Cast(controller, p.pos.x, p.pos.y, p.pos.z, 0.f, -1.f, 0.f, 10.f, hit) == 1;
            if (p.floor) p.floorY = p.pos.y - hit.dist;
        }
        ++i;
    }
}

void StepFlying(void* controller, float dt) {
    if (g_flying.empty()) return;
    g_knock = 2.6f;
    std::vector<Target> targets;
    Targets(targets);
    for (size_t i = 0; i < g_flying.size();) {
        Shot& s = g_flying[i];
        const math::GunDef& def = math::Def(s.gun);
        const enemy::Flight fl = enemy::FlightOf(s.gun);
        s.vel.y -= fl.gravity * dt;
        const float len = math::Len(s.vel) * dt;
        const V3 dir = math::Unit(s.vel);
        float stop = len + 1.f;   // beyond this step: nothing in the way
        game::ray::Hit hit;
        if (game::ray::Usable() && game::ray::Cast(controller, s.pos.x, s.pos.y, s.pos.z, dir.x, dir.y, dir.z, len + 0.1f, hit) == 1) stop = hit.dist;
        bool burst = stop <= len;
        for (Target& t : targets) {
            if (!t.elem || std::find(s.done.begin(), s.done.end(), t.elem) != s.done.end()) continue;
            const float d = math::HitBall(s.pos, dir, t.ball[0], t.radius[0] + 0.2f);
            if (d < 0.f || d > std::min(len, stop)) continue;
            if (def.through) {   // the star goes on through it
                s.done.push_back(t.elem);
                if (!s.theirs && Damage(t, def.damage, t.ball[0], d, false, { s.gun, true, false })) t.elem = nullptr;
            } else { stop = d; burst = true; }
        }
        s.age += dt;
        if (burst || s.age > fl.life) {
            BlastAt(math::Add(s.pos, math::Mul(dir, std::max(0.f, std::min(stop, len) - 0.05f))), s.gun, targets, s.theirs);
            g_flying.erase(g_flying.begin() + i);
            continue;
        }
        s.pos = math::Add(s.pos, math::Mul(s.vel, dt));
        ++i;
    }
    React(1.f, 0.8f, 2.0f, guard::PushOf(math::Gun::Star, false), "a star");   // the star went through one that lives
}

void FireQueued(void* controller) {
    if (g_shotsQueued <= 0) return;
    g_shotsQueued = 0;
    math::GunDef def = math::Def(g_gun);
    if (g_gun == math::Gun::Sack && g_stab) def.damage = def.damage * 5 / 2;   // v64: the knife's hard attack
    std::vector<Target> targets;
    Targets(targets);
    const V3 eye = Eye();
    math::View aim = Aim();   // v62: where the shots have left it pointing
    aim.pitch = std::clamp(aim.pitch - g_shotPunchUp, -math::kPitchLimit, math::kPitchLimit);   // v78: ... before this one
    aim.yaw = math::WrapDeg(aim.yaw - g_shotPunchSide);
    g_shotPunchUp = g_shotPunchSide = 0.f;
    ++g_gunShots[std::clamp(int(g_gun), 0, int(math::Gun::Count) - 1)];
    float mz[3];
    const auto weaponLook=WeaponLook();
    vm::Muzzle(g_gun, WeaponAnim(), weaponLook, mz);
    const V3 muzzle = math::Add(eye, math::Add(math::Mul(math::Right(aim), mz[0]), math::Add(math::Mul(math::Up(aim), mz[1]), math::Mul(math::Ahead(aim), mz[2]))));
    const V3 mouth = MuzzlePlace(eye, aim, mz, weaponLook.fovY);
    if (g_gun != math::Gun::Sack) {
        g_fired[g_nextFired % 6] = { mouth, math::Ahead(aim), { g_vel.x, 0.f, g_vel.z }, g_time, g_gun, int(g_nextFired) };
        ++g_nextFired;
    }
    if (def.flies) {   // it leaves the muzzle and goes its own way from here
        AnsweredFrom(eye, math::Ahead(aim), guard::kNearMiss + 1.5f);
        const enemy::Flight fl = enemy::FlightOf(g_gun);
        V3 v = math::Mul(math::Ahead(aim), fl.speed);
        v.y += fl.speed * fl.lift;
        if (g_flying.size() < 12) {
            const V3 origin=math::Add(eye,math::Mul(math::Ahead(aim),.5f));
            Shot shot{origin,v,g_gun,0.f,{}};
            if(WeaponShown()) {
                // Match the muzzle's apparent position through the world's lens.
                const float fov=Fov(core::PluginMain::Instance().GetConfig().blizzard_fov)*.5f;
                const float ratio=std::tan(fov*.5f*math::kDeg)/std::tan(weaponLook.fovY*.5f*math::kDeg);
                const auto side=math::Add(math::Mul(math::Right(aim),mz[0]),math::Mul(math::Up(aim),mz[1]));
                shot.offset=math::Add(math::Sub(muzzle,origin),math::Mul(side,ratio-1.f));
            }
            g_flying.push_back(shot);
        }
        Say(duo::kFired, nullptr, mouth, v.x, v.y, v.z, float(g_gun), 1.f);
        ++g_shots;
        sfx::Voice(int(g_gun), voice::Shot0);
        return;
    }
    const bool melee = g_gun == math::Gun::Sack;
    if (!melee) AnsweredFrom(eye, math::Ahead(aim), guard::kNearMiss);   // v114
    g_knock = melee || g_gun == math::Gun::Shotgun ? 1.8f : g_gun == math::Gun::Icicle ? 1.4f : 0.7f;
    if (melee)   // a swing takes whatever is in front of him, not only what the middle of the picture is on
        for (Target& t : targets) { t.radius[0] += 0.6f; if (t.radius[1] > 0.f) t.radius[1] += 0.6f; }
    bool any = false;
    g_deferHitCue = 0;
    for (int i = 0; i < def.pellets; ++i) {
        std::vector<Target> left = targets;
        any = FireLine(controller, def, eye, math::Line(aim, g_shotSpread, g_rng), left, mouth) || any;
    }
    const int hitCue = g_deferHitCue;
    g_deferHitCue = -1;
    {   // v125
        const V3 to = melee ? V3{} : math::Sub(g_tracers[(g_tracerAt + 23) % 24].to, mouth);
        Say(duo::kFired, nullptr, mouth, to.x, to.y, to.z, float(g_gun));
    }
    ++g_shots;
    if (any) ++g_gunMet[std::clamp(int(g_gun), 0, int(math::Gun::Count) - 1)];
    // v61: the sack and the icicle always hit hard; the shotgun when half its load or more went into one of them.
    const guard::Push push = guard::PushOf(g_gun, g_stab);   // v113
    if (melee) React(1.f, 0.6f, 1.6f, push, def.name);
    else if (g_gun == math::Gun::Icicle) React(1.f, 0.7f, 1.2f, push, def.name);
    else if (g_gun == math::Gun::Shotgun) React(float(def.damage * def.pellets) * 0.5f, 0.6f, 1.5f, push, def.name);
    else React(1e9f, 0.f, 0.f, push, "a hit in the head");
    if (melee) g_struck = any;
    const game::Vec3 at{ eye.x, eye.y, eye.z };
    // v67, v107: each has its own sound, made by the mode itself (shooter/sfx_voices.hpp); a shot is never quite the same twice.
    (void)at;
    sfx::Voice(int(g_gun), melee && g_stab ? int(voice::Stab) : int(voice::Shot0), 1.f, .98f + .04f * std::clamp(float(g_rng.Next()), 0.f, 1.f));
    HitSound(hitCue);                         // the most important of what it met, once
    if (!melee) {                             // v69: a shot is heard: those within 28 m know where he is, wall or fence between or not
        static double heardAt = -10.0;
        if (Now() - heardAt > 0.4) { heardAt = Now(); const float p[3] = { eye.x, eye.y - 1.2f, eye.z }; gameplay::creature_ai::RouseAround(p, 28.f, 10.f); }
    }
    if (melee) g_tracers[(g_tracerAt + 23) % 24].age = 10.f;   // no line for a swing
}

} // namespace

static void CallLookAt(uint8_t* self, const float* eye, const float* target) {
    using LookAtFn = void(__fastcall*)(uint8_t* self, void* edx, const float* eye, const float* target);
    __try { reinterpret_cast<LookAtFn>(game::Rva<void>(kRvaLookAt))(self, nullptr, eye, target); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

bool On() { return g_on; }

// ---- v125: two players (duo.inc) ----
bool JumpHeld() { return g_jumpHeld; }
bool Frozen() { return g_on && g_frozen; }
void Travelled() {   // v127
    g_vel = {};
    g_carry = {};
    g_onBoard = false;
    g_moves = math::Moves{};
    g_dashAsk = g_slideAsk = g_ledgeUsed = false;
    g_shotsQueued = 0;
    g_meleeDue = -1.0;
    g_zoomWant = 0;
    g_protectUntil = std::max(g_protectUntil, Now() + 1.5);
}
void Freed(const game::Vec3& at, bool checkpoint) {
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    if (checkpoint) {
        g_health = math::kHealth;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_view.yaw);
        g_view.pitch = 0.f;
    } else {
        game::Teleport({ at.x, at.y + 0.2f, at.z });
        g_health = std::max(g_health, duo::kThawed[level]);
        Burst({ at.x, at.y + 0.9f, at.z }, 8, enemy::Role::Count, false, false);
        sfx::Play(sfx::Id::Break, 0.9f, 1.15f);
        game::PlaySound("Player_Respawn", &at, 0.8f);
    }
    g_frozen = false;
    g_vel = {};
    g_protectUntil = Now() + duo::kThawSafe;
    Log(checkpoint ? "both were frozen: back at the checkpoint" : "thawed after %.1f s, %d health", Now() - g_frozenAt, g_health);
}
bool Theirs(const uint8_t* elem, const float* at) { return Active() && g_mate.here && TheirsAt(elem, { at[0], at[1], at[2] }); }
bool Dives(const uint8_t* elem) {
    if (!g_on) return false;
    for (const Bird& b : g_birds) if (b.elem == elem) return true;
    return false;
}
bool GoesDown(const uint8_t* elem) { return g_on && IsFalling(elem); }
void Mine(std::vector<ScBeast>& out) {
    if (!Active()) return;
    for (const Bird& b : g_birds) {
        const uint32_t index = herd::IndexOf(b.elem);
        if (index == kScNone || !herd::Lives(b.elem)) continue;
        const bool warns = b.up < 0.f && b.warn >= 0.f && b.warn < 1.f, dives = b.up < 0.f && !warns && !(b.over >= 0.f && b.over < 1.f) && b.t < 0.62f;
        out.push_back({ index, { b.lastPos.x, b.lastPos.y, b.lastPos.z }, b.yaw, uint32_t(herd::kFlies) | (warns ? uint32_t(herd::kSign) : 0u) | (dives ? uint32_t(herd::kStrikes) : 0u) | (!warns && !dives ? uint32_t(herd::kHarmless) : 0u),
                        uint32_t(herd::kRateOne) });
    }
}
bool LetGo(uint8_t* elem, herd::Path& p) {
    if (!g_on) return false;
    for (size_t i = 0; i < g_birds.size(); ++i) {
        const Bird& b = g_birds[i];
        if (b.elem != elem) continue;
        const V3 at = b.over >= 0.f ? b.real : b.home;
        p = { { at.x, at.y, at.z }, { b.origPrev.x, b.origPrev.y, b.origPrev.z }, { b.origTarget.x, b.origTarget.y, b.origTarget.z }, b.speed, b.origYaw };
        g_birds.erase(g_birds.begin() + i);
        return true;
    }
    return false;
}
void Hear(const ScTell& t, uint8_t* elem) {
    if (!Active()) return;
    if (t.kind == duo::kMate) { HearOne(t, elem, false); return; }
    if (g_told.size() < 400) g_told.push_back({ t, elem });
}
void TellPush(const uint8_t* elem, float seconds, float metres) { if (Active()) Say(duo::kPushed, elem, MyFeet(), seconds, metres); }
bool PuppetActs(const uint8_t* elem, uint32_t w, int& act, float& t, float& len, bool& goes) {
    if (!Active()) return false;
    const auto what = w & herd::kRuns ? pose::Act::Run : w & herd::kAir ? pose::Act::Leap : w & herd::kStrikes ? pose::Act::Hit : w & herd::kSign ? pose::Act::Toss :
                      w & herd::kOpen ? pose::Act::Spent : pose::Act::None;
    Doing2* d = nullptr;
    for (Doing2& q : g_puppetActs) if (q.elem == elem) d = &q;
    if (!d) {
        if (what == pose::Act::None || g_puppetActs.size() >= 64) return false;
        g_puppetActs.push_back({ elem, int(what), Now() });
        d = &g_puppetActs.back();
    }
    if (d->act != int(what)) { d->act = int(what); d->since = Now(); }
    if (what == pose::Act::None) return false;
    act = d->act;
    t = float(Now() - d->since);
    len = 0.8f;                                      // (about what a sign is long; when it is over it happens)
    goes = what == pose::Act::Run || what == pose::Act::Leap || (what != pose::Act::Spent && t >= len);
    if (goes && what != pose::Act::Run && what != pose::Act::Leap) t -= len;
    return true;
}
Friend GetFriend() {
    if (Preview() && std::getenv("SCIT_FRIEND")) return { true, std::getenv("SCIT_FRIEND")[0] == '2', true, { -1.5f, -1.5f, 4.f }, { -1.4f, -.5f, 3.9f }, 150.f, math::Gun::Smg };
    if (!Active() || !g_mate.here) return {};
    return { true, g_mate.frozen, g_mate.holds, g_mate.at, g_mate.grip, g_mate.yaw, g_mate.gun };
}
bool Experimental() { return g_trial && Active(); }
bool WarningBusy() { return Active() && g_gap.Busy(Now()); }
bool ThrowsBusy() { return !g_turns.May(); }
bool ThrowFits(const uint8_t* elem, float dist) {
    const int level = std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3);
    return g_arrivals.Free(elem, guard::BallIn(dist, level), guard::kApart[level]);
}
void ThrowTurn(uint8_t* elem, float in, bool heaves) {
    g_turns.Take(core::PluginMain::Instance().GetConfig().blizzard_level);
    if (heaves) Winds(elem, pose::Heave::Throw, in);
}
guard::Arrivals& Coming() { return g_arrivals; }
void LastSound() { sfx::Play(sfx::Id::WarpOut, 0.8f, 2.1f); }
bool PoseOf(int beast, const float at[3], const pose::Moves& clip, pose::Ask& out) {
    const bool bird = beast == int(pose::Beast::Raven);
    const auto away = [&](const uint8_t* elem) {     // m from the model to the creature, or far
        V3 p{};
        if (!ReadPos(elem + game::kElemPos, p) || std::fabs(p.y - at[1]) > 1.6f) return 99.f;
        return std::hypot(p.x - at[0], p.z - at[2]);
    };
    float best = bird ? 1.f : 0.6f;
    bool found = false;
    if (bird) {
        const Bird* b = nullptr;
        for (const Bird& q : g_birds) if (const float d = away(q.elem); d < best) { best = d; b = &q; }
        if (!b)                                      // v125: one that dives at the partner
            for (const TheirBird& q : g_theirBirds)
                if (away(q.elem) < best) {
                    const float since = float(Now() - q.since), rears = guard::kDiveWarn[std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3)];
                    out = pose::AskOf(q.dives ? pose::Stoops(std::min(0.6f, since / 1.8f), q.climb, 0.f) : pose::Rears(std::min(1.f, since / rears), rears));
                    return true;
                }
        if (!b || b->up >= 0.f || (b->over >= 0.f && b->over < 1.f)) return false;
        out = pose::AskOf(b->warn >= 0.f && b->warn < 1.f ? pose::Rears(b->warn, b->warnLen) : pose::Stoops(b->t, b->climb, b->lean));
        return true;
    }
    if (beast != int(pose::Beast::Snowman)) {        // v118
        const Moving* m = nullptr;
        for (const Moving& q : g_moving) if (int(q.beast) == beast) if (const float d = away(q.elem); d < best) { best = d; m = &q; }
        if (!m) return false;
        out = pose::AskOf(m->beast, m->now, clip, m->clip);
        return true;
    }
    for (const Heaving& h : g_heaves) if (const float d = away(h.elem); d < best && !IsFalling(h.elem)) { best = d; out = pose::AskOf(pose::Heaves(h.what, h.t, h.len)); found = true; }
    return found;
}
void StartWarning() {
    const int level = core::PluginMain::Instance().GetConfig().blizzard_level;
    g_gap.Start(Now(), Experimental() ? .24 : level >= 2 ? .15 : .21);
}
bool Active() { return g_on && g_armed && game::InLevel(); }
bool Playing() { return Active() && !game::Paused() && !menu::IsOpen() && !gameplay::travel::ListOpen() && Alive() && !Finished(); }
math::Gun CurrentGun() {
    if (menu::WeaponPanel()) return math::Gun(menu::PreviewWeapon());
    return Preview() && Preview() < 100 ? math::Gun(Preview() - 1) : g_previewGun != math::Gun::Count ? g_previewGun : g_gun; }

// v77 "Extra creatures": one of those shot is set down again ahead of him: where presents still lie (that is where he has
// not been), 15 to 45 m away, on ground, and not where he can see it. The further he is in the level the more there
// have been and the stronger the one chosen. They are the level's own creatures: they count and drop as before.
bool g_demoExtra = false;                        // the developer check: as if "Many" were chosen
void StepExtra(float dt, bool playing) {
    core::ModConfig c = core::PluginMain::Instance().GetConfig();
    if (g_demoExtra) c.blizzard_extra = 2;
    if (c.blizzard_extra <= 0 || !playing || !g_ctl || !game::ray::Usable()) return;
    if ((g_extraWait -= dt) > 0.f) return;
    g_extraWait = 2.5f;                                   // nothing to do now: looked at again soon
    game::Vec3 f{};
    if (!game::GetPos(f)) return;
    const int level = std::clamp(c.blizzard_level, 0, 3);
    for (size_t i = 0; i < g_extraAlive.size();) {
        const Extra x = g_extraAlive[i];
        uint32_t flags = 0;
        bool gone = !game::ReadU32(x.elem + game::kElemFlags, flags) || (flags & 3u);
        if (!gone && Now() - x.since > 5.0 && !gameplay::creature_ai::Managed(x.elem)) {
            // It lost him and is back on its own path: taken out again as it was, to come back somewhere else later.
            game::WriteU32(x.elem + game::kElemFlags, flags | 1u);
            g_downed.push_back({ x.elem, x.home, Now() });
            --g_extraMade;
            if (++g_returns <= 10) Log("an extra creature lost him: taken out again (%u so far)", g_returns);
            gone = true;
        }
        if (gone) { g_extraAlive[i] = g_extraAlive.back(); g_extraAlive.pop_back(); } else ++i;
    }
    if (g_downed.empty() || int(g_extraAlive.size()) >= enemy::ExtraAtOnce(c.blizzard_extra, level)) return;
    const V3 feet{ f.x, f.y, f.z }, eye = Eye(), look = math::Ahead(g_view);
    std::vector<Target> alive;
    Targets(alive);
    int nearby = 0;
    for (const auto& t : alive)
        if (math::Len(math::Sub(t.ball[0], feet)) < 19.f) ++nearby;
    if (nearby >= enemy::ExtraAtOnce(c.blizzard_extra, level) + 1) return;
    int all = 0, taken = 0;
    struct Spot { V3 at; float d; };
    std::vector<Spot> spots;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != game::kBehaviourPresent) return true;
        ++all;
        if (e.flags & 1u) { ++taken; return true; }
        const float d = std::hypot(e.pos.x - feet.x, e.pos.z - feet.z);
        if (d >= enemy::kExtraNear && d <= enemy::kExtraFar && std::fabs(e.pos.y - feet.y) < 12.f && spots.size() < 200) spots.push_back({ { e.pos.x, e.pos.y, e.pos.z }, d });
        return true;
    });
    const float progress = all > 0 ? float(taken) / float(all) : 0.f;
    if (g_extraMade >= enemy::ExtraByNow(c.blizzard_extra, Chapter(), level, progress) || spots.empty()) return;
    const auto hidden = [&](V3 p) {                       // behind him, or something stands between
        const V3 d = math::Sub({ p.x, p.y + 1.f, p.z }, eye);
        const float l = math::Len(d);
        if (l < 1.f) return false;
        if ((d.x * look.x + d.y * look.y + d.z * look.z) / l < 0.25f) return true;
        game::ray::Hit hit;
        return game::ray::Cast(g_ctl, eye.x, eye.y, eye.z, d.x / l, d.y / l, d.z / l, l - 0.6f, hit) == 1;
    };
    // Prefer a screened approach in the direction of travel. Spread the
    // search over the full route when the nearest gifts are in plain sight.
    const auto score = [&](const Spot& s) {
        const V3 dir = math::Sub(s.at, feet);
        const float forward = dir.x*look.x + dir.z*look.z;
        return std::fabs(s.d-23.f) - 9.f*forward/s.d;
    };
    std::sort(spots.begin(), spots.end(), [&](const Spot& a, const Spot& b) { return score(a) < score(b); });
    V3 to{};
    bool found = false;
    int tried = 0;
    for (const Spot& s : spots) {
        if (++tried > 16) break;
        float y = 0.f;
        if (!GroundY(s.at, y) || s.at.y - y > 3.5f) continue;
        const V3 p{ s.at.x, y, s.at.z };
        if (std::any_of(alive.begin(), alive.end(), [&](const Target& t) {
            return math::Len(math::Sub(t.ball[0], p)) < 4.5f;
        })) continue;
        if (!hidden(p)) continue;
        to = p;
        found = true;
        break;
    }
    if (!found) return;
    // Which: those shot far from him and out of his sight, from weak to strong.
    struct Cand { size_t at; int health; };
    std::vector<Cand> cands;
    for (size_t i = 0; i < g_downed.size(); ++i) {
        const Downed& d = g_downed[i];
        game::Element e{};
        void* next = nullptr;
        uint32_t id = 0;
        if (math::Len(math::Sub(d.at, feet)) < enemy::kExtraNear || !hidden(d.at) || !game::ReadElement(d.elem, e, next) || !game::ReadU32(e.type + game::kTypeId, id)) continue;
        if (e.behaviour != 9 && e.behaviour != 13) continue;
        cands.push_back({ i, enemy::HealthAt(enemy::RoleOf(gameplay::brain::KindOf(id), false), Chapter(), level, g_trial) });
    }
    if (cands.empty()) return;
    std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.health < b.health; });
    const Cand pick = cands[size_t(enemy::ExtraPick(int(cands.size()), progress, std::clamp(float(g_rng.Next()), 0.f, 1.f)))];
    const Downed d = g_downed[pick.at];
    uint32_t flags = 0;
    const float at[3] = { to.x, to.y, to.z };
    if (!game::ReadU32(d.elem + game::kElemFlags, flags) || !(flags & 1u)) { g_downed.erase(g_downed.begin() + pick.at); return; }
    game::WriteU32(d.elem + game::kElemFlags, flags & ~1u);
    float off = 0.f, groundY = 0.f;
    V3 stands{};
    if (ReadPos(d.elem + game::kElemPos, stands) && GroundY(stands, groundY)) off = stands.y - groundY;
    if (!gameplay::creature_ai::SetDown(d.elem, at, 1.2f, off)) {   // not one that can leave its path: it stays down
        game::WriteU32(d.elem + game::kElemFlags, flags);
        g_downed.erase(g_downed.begin() + pick.at);
        return;
    }
    g_hp.erase(d.elem);
    g_downed.erase(g_downed.begin() + pick.at);
    g_extraAlive.push_back({ d.elem, Now(), d.at });
    ++g_extraMade;
    g_extraWait = enemy::ExtraGap(c.blizzard_extra, level, nearby);
    if (g_extraMade <= 12) Log("an extra creature (%d so far, health %d, %.0f %% of the presents taken): %.0f m ahead, out of sight", g_extraMade, pick.health, double(progress * 100.f), double(math::Len(math::Sub(to, feet))));
}

std::vector<Tell> g_demoTells;
float g_demoTellsLeft = 0.f;
void CheckView(float yaw, float pitch) {
    g_view.yaw = math::WrapDeg(yaw);
    g_view.pitch = std::clamp(pitch, -math::kPitchLimit, math::kPitchLimit);
}

int g_checkAim = 0;                                // CheckDuoDo: 1 the nearest creature, 5 the friend
bool g_checkFire = false;
uint8_t* g_checkAt = nullptr;
void CheckAimFrame() {
    if (!g_checkAim || !Alive()) return;
    const V3 eye = Eye();
    V3 to{};
    if (g_checkAim == 5) to = { g_mate.at.x, g_mate.at.y + 1.0f, g_mate.at.z };
    else {
        std::vector<Target> all;
        Targets(all);
        const Target* best = nullptr;
        for (const Target& t : all) {
            if (IsFalling(t.elem) || (g_checkAt && g_checkAim == 1 && t.elem != g_checkAt)) continue;
            if (!best || math::Len(math::Sub(t.ball[0], eye)) < math::Len(math::Sub(best->ball[0], eye))) best = &t;
        }
        if (!best) { if (g_checkFire && g_checkAt) Log("check: the one he shot at is gone"); g_checkFire = false; g_checkAt = nullptr; g_checkAim = 0; return; }
        g_checkAt = best->elem;
        to = best->ball[0];
    }
    const V3 d = math::Sub(to, eye);
    CheckView(std::atan2(d.x, d.z) / math::kDeg, std::atan2(d.y, std::hypot(d.x, d.z)) / math::kDeg);
}
std::string CheckDuo() {
    char b[260];
    std::vector<Target> all;
    Targets(all);
    int sum = 0;
    std::string hurt;
    for (const Target& t : all) {
        if (IsFalling(t.elem)) continue;
        const auto hp = g_hp.find(t.elem);
        sum += hp == g_hp.end() ? FullHealth(t.elem, t.role) : hp->second;
        if (hp != g_hp.end() && hp->second < FullHealth(t.elem, t.role)) hurt += " #" + std::to_string(herd::IndexOf(t.elem)) + "=" + std::to_string(hp->second);
    }
    int theirs = 0;
    for (const Thrown& p : g_thrown) theirs += p.theirs;
    int lives = 0;
    if (uint8_t* s = game::Session()) game::ReadI32(s + game::kSessLives, lives);
    std::snprintf(b, sizeof b, "me %d+%d%s, friend %d+%d%s at %.1f m, lives %d, shot %u and %d, creatures %d with %d health, thrown %d (theirs %d), zones %d, gun %s%s;", g_health, g_armour, g_frozen ? " FROZEN" : "",
                  g_mate.health, g_mate.armour, g_mate.frozen ? " FROZEN" : "", double(g_mate.dist), lives, unsigned(g_kills - g_lvl.kills), g_mate.kills, int(all.size()), sum, int(g_thrown.size()), theirs, int(g_zones.size()),
                  math::Def(g_gun).name, g_mate.holds ? ", they hold theirs" : "");
    if (Finished()) hurt += std::string(" over: summary ") + (GetSummary().show ? "shown" : "NOT SHOWN") + (Active() ? " active" : " NOT ACTIVE") + (menu::IsOpen() ? " A MENU IS OPEN" : "") + (g_on ? "" : " off") + (g_armed ? "" : " not armed");
    return b + hurt;
}
void CheckDuoDo(int what) {
    if (what == 0) { g_health = 0; g_armour = 0; g_checkFire = false; if (!g_frozen && !Freeze("the check")) Log("check: NOT FROZEN"); }
    else if (what == 1 || what == 2) { g_checkAt = nullptr; g_checkAim = what; g_checkFire = true; }
    else if (what == 3) g_checkFire = true;
    else if (what == 4) g_checkFire = false;
    else g_checkAim = what == 5 ? 5 : 0;
}
bool CheckPick(game::Vec3& at) { at = { g_pick.at.x, g_pick.at.y, g_pick.at.z }; return g_pick.on && !g_pick.taken; }

void Demo(int what) {
    game::Vec3 f{};
    if (!Active() || !game::GetPos(f)) return;
    // Optional rifle sequence for the built-in SCIT_CHECK screenshots.
    if (std::getenv("SCIT_RIFLE_CHECK")) {
        if (what==0) {
            math::Give(g_kit,math::Gun::Icicle);
            Select(math::Gun::Icicle);
        } else if (what==2) {
            g_zoomWant=1;
            g_scopeAt=Now();
        } else if (what==3) {
            g_zoomWant=0;
        } else if (what==4) {
            g_inspectAt=Now();
        }
        return;
    }
    math::View flat = g_view;
    flat.pitch = 0.f;
    const V3 a = math::Ahead(flat), r = math::Right(flat), feet{ f.x, f.y, f.z };
    const auto at = [&](float ahead, float right) { V3 p{ feet.x + a.x * ahead + r.x * right, feet.y, feet.z + a.z * ahead + r.z * right }; float y = p.y; if (GroundY(p, y)) p.y = y; return p; };
    if (what == 0) {
        Log("check: he stands at %.1f %.1f %.1f, looking %.0f degrees", double(f.x), double(f.y), double(f.z), double(g_view.yaw));
        int n = 0;
        game::ForEachElement([&](const game::Element& e) {
            const float d = std::hypot(e.pos.x - f.x, e.pos.z - f.z);
            if (d < 14.f && d > 1.5f && e.behaviour != 0 && n < 14) { ++n; Log("check: behaviour %u at %.1f %.1f %.1f, %.1f m away", unsigned(e.behaviour), double(e.pos.x), double(e.pos.y), double(e.pos.z), double(d)); }
            return true;
        });
    } else if (what == 3) {   // Extra creatures: three walkers far off are taken as shot, he looks the other way, one is to come back ahead
        int n = 0;
        game::ForEachElement([&](const game::Element& e) {
            const float d = std::hypot(e.pos.x - f.x, e.pos.z - f.z);
            if (n >= 3 || (e.flags & 3u) || (e.behaviour != 9 && e.behaviour != 13) || d < 18.f) return true;
            game::WriteU32(e.elem + game::kElemFlags, e.flags | 1u);
            g_downed.push_back({ e.elem, { e.pos.x, e.pos.y, e.pos.z }, Now() });
            Log("check: a creature %.0f m away is taken as shot", double(d));
            ++n;
            return true;
        });
        g_view.yaw += 180.f;
        g_demoExtra = true;
        g_extraWait = 0.f;
    } else if (what == 4) {
        g_view.yaw -= 180.f;
        Log("check: %d extra creatures set down, %d of them about", g_extraMade, int(g_extraAlive.size()));
        for (const Extra& x : g_extraAlive) {
            V3 p{};
            if (ReadPos(x.elem + game::kElemPos, p)) Log("check: one of them is at %.1f %.1f %.1f, %.0f m from him", double(p.x), double(p.y), double(p.z), double(std::hypot(p.x - f.x, p.z - f.z)));
        }
    } else if (what == 1) {
        if (g_warpsSeen.size() < 8) g_warpsSeen.push_back({ at(9.f, 3.f), at(5.f, -0.5f), 0.f, 1.6f, 0.f, false });
        sfx::Play(sfx::Id::WarpOut, 0.8f, 1.f / 1.6f);
    } else {
        AddZone(at(6.f, -3.f), 1.6f, 2.5f, 3.f, 0, 0);
        AddZone(at(9.f, 0.f), 6.f, 0.f, 3.f, 2, 0, 1.6f);
        AddZone(at(5.f, 1.2f), 1.8f, 0.f, 4.f, 1, 0);
        AddZone(at(3.5f, 0.5f), 0.75f, 0.f, 4.f, 3, 0);
        g_demoTells.clear();
        V3 p = at(7.f, -1.2f); p.y += 1.7f; g_demoTells.push_back({ p, true });
        p = at(7.f, 1.2f); p.y += 1.7f; g_demoTells.push_back({ p, false });
        g_demoTellsLeft = 4.f;
    }
}

void Begin(int episode, int level, int countsAs) {
    g_countsAs = std::clamp(countsAs, 0, 5);
    episode = std::clamp(episode, 1, 6);   // v75: 6 is a chapter of the mod, put in place before this is called
    level = std::clamp(level, 1, 4);
    if ((g_on && g_armed) || !game::CallsReady()) return;   // (v68: asked again while no level has come yet: once more)
    g_on = true;
    g_startEpisode = episode;
    g_startLevel = level;
    g_startTries = 0;
    g_armed = false;
    g_beganAt = Now();
    g_health = math::kHealth;
    g_armour = 0;
    g_gun = g_wantGun = math::Gun::Pistol;
    g_kit = {};
    g_swap = {};
    g_noteAt = g_barAt = -10.0;
    g_level = nullptr;
    g_shots = g_hits = g_kills = g_flinches = g_blastJumps = 0;
    for (int g = 0; g < int(math::Gun::Count); ++g) g_gunShots[g] = g_gunMet[g] = g_gunKills[g] = 0;
    g_openings.clear();
    std::memset(g_met, 0, sizeof g_met);
    core::score_guard::Note(true);   // nothing made here goes to the public leaderboards
    const bool lookAt = !std::memcmp(game::Rva<uint8_t>(kRvaLookAt), kLookAtSig, sizeof kLookAtSig);
    Log("Blizzard starts%s", lookAt ? "" : " (the camera's look-at differs: the view stays the game's)");
    if (!menu::StartLevel(episode, level)) { g_on = false; Log("level %d-%d could not be started", episode, level); }
}

void Frame(double dtIn) {
    if (!g_on) return;
    const float dt = float(std::clamp(dtIn, 0.0, 0.1));
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0;
    if (desk) game::ReadU32(desk + game::kDeskMode, mode);
    if (game::InLevel()) g_armed = true;
    else if (g_armed && mode == 1) { Leave("back in the main menu"); return; }
    else if (!g_armed && g_startTries < 2 && Now() - g_beganAt > 1.5 + 1.5 * double(g_startTries)) {
        // v68: the level has not come: asked for once more, and what the game's menus are doing goes to the log.
        ++g_startTries;
        Log("no level after %.1f s (the game's mode %u): level %d-%d asked for again", Now() - g_beganAt, mode, g_startEpisode, g_startLevel);
        menu::StartLevel(g_startEpisode, g_startLevel);
    }
    else if (!g_armed && Now() - g_beganAt > 8.0) { Leave("no level came"); return; }
    // Its own plain settings while it is played; the player's own while a menu of the mod is open over it.
    const int page = menu::BlizzardPage();
    core::PluginMain::Instance().SetShooterMode(g_armed && (!menu::IsOpen() || page > 0));
    if (page > 0) {
        // v67: its own pages are open: the mode stays, every change shows at once, and a number shows that weapon in the panel.
        core::PluginMain::Instance().SyncBlizzard();
        const HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        if (fg) GetWindowThreadProcessId(fg, &pid);
        if (g_previewGun == math::Gun::Count) g_previewGun = g_gun;
        if (pid == GetCurrentProcessId())
            for (int g = 0; g < int(math::Gun::Count); ++g) if (Key('1' + g)) g_previewGun = math::Gun(g);
    } else g_previewGun = math::Gun::Count;
    if (!Active()) return;

    // v63: a new level is another number, not only another level object: the game keeps the object from level to
    // level (v61 and v62 never saw the second level begin, so nothing was ever handed over or laid out after the first).
    // The same level begun again: the game put it back (v122: before he found a present too), or its presents are all back.
    int e = 0, l = 0, presentsAll = 0, presentsGot = 0;
    game::SessionLevel(e, l);
    static uint32_t s_run = 0;
    const bool again = (game::CountPresents(presentsAll, presentsGot) && g_presentsSeen > 0 && presentsGot == 0) || s_run != game::LevelRuns();
    s_run = game::LevelRuns();
    if (void* lvl = game::Level(); lvl != g_level || e != g_episode || l != g_levelNo || again) {
        g_level = lvl;
        ResetForLevel();
        g_trial=core::PluginMain::Instance().GetConfig().blizzard_balance==1;
        g_gap={};
        Log("balance profile: %s; creatures fight %s",g_trial?"Experimental":"Balanced",Paths()?"from their paths":"by hunting him");
        g_episode = e;
        g_levelNo = l;
        // v61: the weapons come with the levels. What the levels before held is his; this one may hide the next.
        if (const int own = gameplay::random_chapter::CurrentHard(); e > 5 && (scit::random::IsRosso(own) || scit::random::IsHome(own) || scit::random::IsAdvent(own)))
            g_countsAs = std::min(scit::random::HardChapterOf(own), 5);   // the next chapter comes by Continue; the calendar has seven
        const int cut = e > 5 && scit::random::IsCut(gameplay::random_chapter::CurrentHard()) ? scit::random::HardChapterOf(gameplay::random_chapter::CurrentHard()) : 0;
        if (cut) g_countsAs = cut;   // v112: an original level all the same, with that level's weapons
        g_kit.clips = core::PluginMain::Instance().GetConfig().blizzard_reload;   // v62
        const int given = math::EnterLevel(g_kit, cut ? math::LevelIndex(cut, l) : e > 5 && g_countsAs ? math::OwnLevelIndex(g_countsAs, l) : math::LevelIndex(e, l), kLastGun);   // v76
        for (int g = 0; g < int(math::Gun::Count); ++g) if (g_kit.have[g]) math::Load(g_kit, math::Gun(g));   // every level begins with full clips
        const math::Gun hidden = math::Hidden(g_kit, kLastGun);
        Log("level %d-%d (%d of %d): the mode is on (health %d); %d weapons handed over, %s; reloads %s", e, l, g_kit.level, math::kLevels, g_health, given,
            hidden != math::Gun::Count ? math::Def(hidden).name : "no weapon here", g_kit.clips ? "on" : "off");
    }
    if (uint8_t* s = game::CharSettings(); s && s != g_settings) {
        float v = 0.5f;
        if (game::ReadF(s + kSetJumpRepeat, v) && v > 0.f && v < 5.f) { g_settings = s; g_jumpRepeat = v; }
    }
    if (g_settings) game::WriteF(g_settings + kSetJumpRepeat, 0.05f);   // hops follow each other at once

    const bool alive = Alive();
    if (!alive && !g_dying) {
        g_deadAt = Now();
        game::Vec3 p{};
        game::GetPos(p);
        Log("a life lost: %s at %.1f %.1f %.1f, %.0f s into the level", g_health > 0 ? "fell" : "out of health", double(p.x), double(p.y), double(p.z), double(g_lvl.time));
    }
    if (!alive) g_dying = true;
    else if (g_dying) {   // back after a lost life
        g_dying = false;
        g_health = math::kHealth;
        g_armour = 0;
        g_vel = {};
        g_view.pitch = 0.f;
        g_protectUntil = Now() + 1.5;
        g_reloadAt = -1.0;
        g_zoomWant = 0;
        g_punchUp = g_punchSide = 0.f;
        for (int a = 1; a < int(math::Ammo::Count); ++a)   // never back with nothing for what he owns
            for (int g = 0; g < int(math::Gun::Count); ++g)
                if (g_kit.have[g] && int(math::Def(math::Gun(g)).ammo) == a) g_kit.ammo[a] = std::max(g_kit.ammo[a], math::kAmmoWith[a] / 2);
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_view.yaw);
    }

    // The weapon's motion, once a picture.
    g_time += dt;
    DuoFrame(dt);                             // v125
    const bool playing = Playing();
    if (playing) g_lvl.time += dt;
    if (!g_lvl.counted && g_lvl.time > 0.2f) {   // how many there are to begin with
        std::vector<Target> all;
        Targets(all);
        g_lvl.counted = true;
        g_lvl.creatures = int(all.size()) + int(g_kills - g_lvl.kills);   // (none on Christmas Day: the guests are no prey)
        std::vector<fights::Foe> foes;
        for (const Target& t : all) if (t.role != enemy::Role::Flyer) foes.push_back({ t.elem, t.ball[0] });
        g_fights = fights::Make(foes);
        std::string sizes;
        for (const auto& f : g_fights.list) sizes += (sizes.empty() ? "" : ", ") + std::to_string(f.all);
        Log("fights here: %d (creatures in each: %s)", int(g_fights.list.size()), sizes.empty() ? "-" : sizes.c_str());
    }
    if (Finished() && !g_lvl.done) {   // the exit: what this level was, and whether it is a best
        g_lvl.done = true;
        Summary s;
        s.show = true;
        s.down = int(g_kills - g_lvl.kills);
        s.two = co::Active();                   // v125: what they did together, and each
        if (s.two) {
            snprintf(s.name, sizeof s.name, "%s", co::PartnerName().c_str());
            s.mine = s.down;
            s.theirs = g_mate.kills;
            s.theirAccuracy = g_mate.accuracy;
            s.down = std::min(s.down + g_mate.kills, std::max(g_lvl.creatures, s.down));
        }
        s.creatures = std::max(g_lvl.creatures, s.down);
        const uint32_t shots = g_shots - g_lvl.shots, hits = g_hits - g_lvl.hits;
        s.accuracy = shots ? int(std::min(100u, hits * 100u / shots)) : 0;
        game::CountPresents(s.presentsAll, s.presents);
        s.time = g_lvl.time;
        wchar_t key[32], val[64];
        swprintf_s(key, L"%d-%d-%d", g_episode > 5 ? 100 + gameplay::random_chapter::CurrentHard() : g_episode, g_levelNo, std::clamp(core::PluginMain::Instance().GetConfig().blizzard_level, 0, 3));
        const std::wstring path = RecordsPath();
        const wchar_t* section=g_trial ? L"experimental_ms" : L"best_ms";
        s.best = float(GetPrivateProfileIntW(section, key, 0, path.c_str())) / 1000.f;
        s.record = !s.two && (s.best <= 0.f || s.time < s.best);   // (a best time is one player's)
        if (s.record) {
            swprintf_s(val, L"%d", int(s.time * 1000.f));
            WritePrivateProfileStringW(section, key, val, path.c_str());
        }
        // The medals: all presents and all creatures of the level, whatever the difficulty (that it was finished is in its best times).
        const int won = (s.presentsAll > 0 && s.presents >= s.presentsAll ? 1 : 0) | (s.down >= s.creatures ? 2 : 0);
        swprintf_s(key, L"%d-%d", g_episode > 5 ? 100 + gameplay::random_chapter::CurrentHard() : g_episode, g_levelNo);
        if (const int was = int(GetPrivateProfileIntW(L"won", key, 0, path.c_str())); (was | won) != was) {
            swprintf_s(val, L"%d", was | won);
            WritePrivateProfileStringW(L"won", key, val, path.c_str());
        }
        ++g_recordsTurn;
        g_summary = s;
        Log("level %d-%d done in %.1f s (best before %.1f): %d of %d creatures, %d%% of %u shots hit, %d of %d presents", g_episode, g_levelNo, double(s.time),
            double(s.best), s.down, s.creatures, s.accuracy, shots, s.presents, s.presentsAll);
    }
    // The presents are the pickups: each one found since the last picture.
    if (int total = 0, got = 0; game::CountPresents(total, got)) {
        if (g_presentsSeen >= 0 && alive)
            for (int i = g_presentsSeen; i < got && i < g_presentsSeen + 4; ++i) Found();
        g_presentsSeen = got;
    }
    // Another weapon: this one down, that one up.
    if (!math::Ready(g_kit, g_wantGun)) g_wantGun = math::BestGun(g_kit);
    const bool up = (playing || menu::BlizzardPage() > 0) && g_wantGun == g_gun && !g_frozen;   // v66: up behind Blizzard's own settings
    const float drawTime = vm::DrawTime(g_gun);   // v61: each its own
    g_raise = std::clamp(g_raise + (up ? dt / drawTime : -dt / (drawTime * 0.6f)), 0.f, 1.f);
    ReloadSounds();
    WorkSounds(up);
    WarpShow(dt);
    g_demoTellsLeft = std::max(0.f, g_demoTellsLeft - dt);
    if (g_raise <= 0.f && g_wantGun != g_gun) {
        g_gun = g_wantGun;
        sfx::Voice(int(g_gun), voice::Draw);
        g_flourishAt = -1.0;
        if (g_gun == math::Gun::Sack && playing) {   // v80: the cane comes up with a trick: thrown, or spun by its crook
            static unsigned draws = 0;
            const int how = core::PluginMain::Instance().GetConfig().blizzard_flourish;
            g_trick = how == 0 ? (1 + draws++ % 4) : how == 1 ? 2 : 0;
            if (g_trick) { g_flourishAt = Now() + 0.10; sfx::Voice(0, voice::Shot0, .45f, 1.15f); }
        }
        g_shotAt = -10.0;
        g_nextShot = std::max(g_nextShot, Now() + 0.12);
    }
    const float run = std::max(1.f, game::MoveSpeed()) * g_tune.run, speed = math::Len(g_vel);
    const float want = g_grounded ? std::min(1.f, speed / run) : 0.f;
    g_bobAmount += (want - g_bobAmount) * std::min(1.f, dt * 10.f);
    if (g_grounded && playing) g_bob += speed * dt * 1.35f;
    // v64: a spring instead of a plain catching up: the weapon lags behind a fast turn, and when he stops it swings a
    // little past its place and settles.
    {
        const float sdt = std::min(dt, 1.f / 30.f);
        const float wx = std::clamp(g_turnX / std::max(dt, 1e-3f) / 220.f, -1.f, 1.f), wy = std::clamp(g_turnY / std::max(dt, 1e-3f) / 220.f, -1.f, 1.f);
        g_swayVX += ((wx - g_swayX) * 150.f - g_swayVX * 13.5f) * sdt;
        g_swayVY += ((wy - g_swayY) * 150.f - g_swayVY * 13.5f) * sdt;
        g_swayX = std::clamp(g_swayX + g_swayVX * sdt, -1.3f, 1.3f);
        g_swayY = std::clamp(g_swayY + g_swayVY * sdt, -1.3f, 1.3f);
    }
    g_turnX = g_turnY = 0.f;
    surface::Watch();
    for (auto& t : g_tracers) t.age += dt;
    for (auto& b : g_blasts) b.age += dt;
    for (auto& m : g_marks) m.age += dt;
    StepFalling(dt);
    g_arrivals.Step(dt);
    StepBirds(dt, alive, Eye());
    for (const Bird& b : g_birds) if (b.up < 0.f && b.t < 0.5f && !(b.over >= 0.f && b.over < 1.f)) g_arrivals.Add(b.elem, b.There()); else g_arrivals.Drop(b.elem);   // v118
    StepBeasts(dt, alive);
    StepPassing(dt, alive);
    // v62: the view comes back from the shots by itself; the scope comes up and down smoothly.
    {
        const float back = std::exp(-math::kPunchBack * dt);
        g_punchUp *= back;
        g_punchSide *= back;
        if (!alive) { g_zoomWant = 0; g_reloadAt = -1.0; }
        const float want = math::kZoom[ZoomNow()];
        g_zoomK += (want - g_zoomK) * std::min(1.f, dt * 16.f);
        if (std::fabs(g_zoomK - want) < 0.002f) g_zoomK = want;
        g_kit.clips = core::PluginMain::Instance().GetConfig().blizzard_reload;
    }
    // v62: the weapon this level holds lies in the world: at one of its checkpoints, the best guarded one that isn't
    // the first. Looked for once, when the level's things are there.
    if (!g_pick.tried && g_lvl.time > 0.3f) {
        g_pick.tried = true;
        if (const math::Gun hidden = math::Hidden(g_kit, kLastGun); hidden != math::Gun::Count) {
            // v63: on the way to the first checkpoint, between the presents that lead there.
            std::vector<V3> cps, presents;
            game::ForEachElement([&](const game::Element& el) {
                if (el.flags & 2u) return true;
                if (el.behaviour == game::kBehaviourSavepoint && cps.size() < 32) cps.push_back({ el.pos.x, el.pos.y, el.pos.z });
                else if (el.behaviour == game::kBehaviourPresent && presents.size() < 400) presents.push_back({ el.pos.x, el.pos.y, el.pos.z });
                return true;
            });
            game::Vec3 feet{};
            game::GetPos(feet);
            const math::Placed place = math::PlaceWeapon({ feet.x, feet.y, feet.z }, cps.data(), int(cps.size()), presents.data(), int(presents.size()));
            if (place.ok) {
                g_pick.on = true;
                g_pick.gun = hidden;
                g_pick.at = { place.at.x, place.at.y + 0.25f, place.at.z };
                Log("the %s lies at (%.0f %.0f %.0f), %.0f m from the start (%s; %d checkpoints, %d presents)", math::Def(hidden).name, double(g_pick.at.x),
                    double(g_pick.at.y), double(g_pick.at.z), double(math::Len(math::Sub(g_pick.at, { feet.x, feet.y, feet.z }))),
                    place.how == 1 ? "between presents before the first checkpoint" : place.how == 2 ? "at the first checkpoint" : "among the presents",
                    int(cps.size()), int(presents.size()));
            } else {   // nowhere to lay it: it is his
                math::Give(g_kit, hidden);
                Note(true, "%s", math::Def(hidden).name);
                Select(hidden);
                Log("no place for the %s in this level: handed over", math::Def(hidden).name);
            }
        }
    }
    if (alive) {
        game::Vec3 feet{};
        game::GetPos(feet);
        const auto close = [&](V3 at, float reach) { return std::fabs(at.y - (feet.y + 0.9f)) < 2.6f && std::hypot(at.x - feet.x, at.z - feet.z) < reach; };
        if (g_pick.on && !g_pick.taken && close(g_pick.at, kTakeFrom)) {
            g_pick.taken = true;
            math::Give(g_kit, g_pick.gun);
            Note(true, "%s", math::Def(g_pick.gun).name);
            Select(g_pick.gun);
            game::PlaySound("Player_Extralife", &feet, 1.0f);
            sfx::Play(sfx::Id::Weapon);
            Say(duo::kFoundGun, nullptr, g_pick.at, float(g_pick.gun));   // v125
            Log("picked up the %s after %.0f s", math::Def(g_pick.gun).name, double(g_lvl.time));
        }
        static constexpr const char* kKind[int(math::Ammo::Count)] = { "", "Pellets", "Shells", "Icicles", "Baubles", "Stars" };
        for (size_t i = 0; i < g_boxes.size();) {
            Box& b = g_boxes[i];
            b.age += dt;
            const bool take = close(b.at, kTakeFrom) && g_kit.ammo[int(b.kind)] < math::kAmmoMost[int(b.kind)];
            if (take) {
                math::AddAmmo(g_kit, b.kind, b.count);
                Note(false, "%s +%d", kKind[int(b.kind)], b.count);
                sfx::Play(sfx::Id::Ammo);
                audio::music::ArmPitch(2.0f);
                game::PlaySound("Jumper_Action", &feet, 0.6f);
                audio::music::DisarmPitch();
            }
            if (take || b.age > kBoxLife) g_boxes.erase(g_boxes.begin() + i);
            else ++i;
        }
    }
    // v61: nothing done for a while, and he looks his weapon over.
    if (!playing || speed > 0.5f || std::fabs(g_swayX) > 0.05f || std::fabs(g_swayY) > 0.05f || Now() - g_shotAt < 1.0 || g_raise < 1.f) g_activeAt = Now();
    // Those about to strike, wherever they are: marked around the crosshair, since in first person half of them are behind him.
    g_threatWait -= dt;
    if (playing && g_threatWait <= 0.f) {
        g_threatWait = 0.08f;
        g_threatCount = 0;
        std::vector<Target> all;
        Targets(all);
        for (const Target& t : all) {
            if (g_threatCount >= int(std::size(g_threats))) break;
            if (!gameplay::creature_ai::Danger(t.elem) && !GoesBy(t.elem)) continue;
            float in = 9.f;
            for (const auto& o : g_arrivals.list) if (o.who == t.elem) in = std::max(0.f, o.in);
            g_threats[g_threatCount++] = { t.ball[0], gameplay::creature_ai::Charging(t.elem) || gameplay::creature_ai::Rushing(t.elem), t.radius[0] + 0.55f, in };
        }
        std::sort(g_threats, g_threats + g_threatCount, [](const Threat& a, const Threat& b) { return a.in < b.in; });   // v118: the next one to be there first
    } else if (!playing) g_threatCount = 0;
    // v58: the level doesn't stay empty behind him. A creature shot is back on its path after a while, when he is far.
    StepExtra(dt, playing);
    // v77: only with "Creatures return" (off as it comes). Without it a creature shot stays down, also when the game
    // brings its creatures back at a new start from a checkpoint.
    if (!core::PluginMain::Instance().GetConfig().blizzard_returns) {
        static double looked = 0.0;
        if (playing && Now() - looked > 0.4) {
            looked = Now();
            for (const Downed& d : g_downed) {
                uint32_t flags = 0;
                if (game::ReadU32(d.elem + game::kElemFlags, flags) && !(flags & 1u)) {
                    game::WriteU32(d.elem + game::kElemFlags, flags | 1u);
                    if (++g_returns <= 10) Log("a creature the game brought back is taken out again (%u so far)", g_returns);
                }
            }
        }
    } else
    if (const float after = enemy::BackAfter(core::PluginMain::Instance().GetConfig().blizzard_level); after > 0.f && playing && !g_downed.empty()) {
        const V3 eye = Eye();
        const double now = Now();
        for (size_t i = 0; i < g_downed.size(); ++i) {
            const Downed& d = g_downed[i];
            if (now - d.when < double(after) || math::Len(math::Sub(d.at, eye)) < (after < 20.f ? 10.f : enemy::kBackFrom)) continue;
            uint32_t flags = 0;
            const bool nightmare = core::PluginMain::Instance().GetConfig().blizzard_level >= 3;
            const bool wasShade = std::find(g_shades.begin(), g_shades.end(), d.elem) != g_shades.end();
            if (nightmare && wasShade) { g_downed.erase(g_downed.begin() + i); break; }   // a shade comes back once only
            if (game::ReadU32(d.elem + game::kElemFlags, flags) && (flags & 1u)) {
                game::WriteU32(d.elem + game::kElemFlags, flags & ~1u);
                if (nightmare) {              // v69: as a frost shade: one hit ends it, it is faster and knows where he is
                    g_shades.push_back(d.elem);
                    g_hp[d.elem] = 1;
                    gameplay::creature_ai::SetShade(d.elem);
                    sfx::Play(sfx::Id::WarpIn, 0.6f, 0.7f);
                    if (g_warpsSeen.size() < 8) g_warpsSeen.push_back({ d.at, d.at, 0.f, 0.5f, 0.f, false });   // v77: it comes as a warp does
                    if (g_shades.size() <= 10) Log("a creature is back as a frost shade (%u so far)", unsigned(g_shades.size()));
                } else if (++g_returns <= 10) Log("a creature is back on its path (%u so far)", g_returns);
            }
            g_downed.erase(g_downed.begin() + i);
            break;   // one a picture
        }
    }
}

void BeforeKeyboard(uint8_t* m) {
    g_hid = false;
    if (!m || !Active()) return;
    int32_t x = 0, y = 0;
    float scale = 1.f;
    const bool playing = Playing() && Focused();
    if (!game::ReadI32(m + kMgrMouseX, x) || !game::ReadI32(m + kMgrMouseY, y) || !game::ReadI32(m + kMgrLeft, g_savedLeft) ||
        !game::ReadI32(m + kMgrRight, g_savedRight)) return;
    if (game::ReadF(m + kMgrMouseScale, scale) && scale > 0.01f && scale < 100.f) g_mouseScale = scale;   // what these counts were made with
    MouseScale(m, playing);
    g_savedX = x;
    if (playing) {
        int32_t wheel = 0;
        if (game::ReadI32(m + kMgrWheel, wheel) && wheel > -50 && wheel < 50) g_wheel += wheel;
        g_mouseX += x;
        g_mouseY += y;
        g_fireHeld = g_savedLeft > 0;
    } else {
        g_fireHeld = false;
    }
    if (!playing) return;   // in a menu the mouse is the game's
    game::WriteI32(m + kMgrMouseX, 0);
    game::WriteI32(m + kMgrLeft, 0);
    game::WriteI32(m + kMgrRight, 0);
    g_hid = true;
    // v80: the jump has another key: the game's own jump keys do nothing, the new one presses it (Input).
    g_hidJump = false;
    if (KeyOf(bk::kJump) != VK_SPACE && game::ReadI32(m + game::kMgrJump, g_savedJump) && game::ReadI32(m + game::kMgrJumpAlt, g_savedJumpAlt)) {
        game::WriteI32(m + game::kMgrJump, 0);
        game::WriteI32(m + game::kMgrJumpAlt, 0);
        g_hidJump = true;
    }
}

void AfterKeyboard(uint8_t* m) {
    if (!g_hid || !m) return;
    g_hid = false;
    game::WriteI32(m + kMgrMouseX, g_savedX);
    game::WriteI32(m + kMgrLeft, g_savedLeft);
    game::WriteI32(m + kMgrRight, g_savedRight);
    if (g_hidJump) {
        g_hidJump = false;
        game::WriteI32(m + game::kMgrJump, g_savedJump);
        game::WriteI32(m + game::kMgrJumpAlt, g_savedJumpAlt);
    }
}

void Input(uint32_t* out) {
    if (!out || !Playing()) { g_wish = {}; return; }
    const double now = Now();
    float dt = float(now - g_lastInput);
    if (!(dt >= 0.f && dt < 0.003f)) {   // both schemes come here; once an update
        g_lastInput = now;
        if (!(dt > 0.f && dt < 0.1f)) dt = kStep;
        const auto& cfg = core::PluginMain::Instance().GetConfig();
        const XINPUT_GAMEPAD pad = gameplay::moves::PadRaw();
        auto stick = [](short sx, short sy, float dead, float& x, float& y) {
            x = float(sx) / 32767.f;
            y = float(sy) / 32767.f;
            const float m = std::sqrt(x * x + y * y);
            if (m <= dead || m < 1e-4f) { x = y = 0.f; return; }
            const float kk = std::min(1.f, (m - dead) / (1.f - dead)) / m;
            x *= kk;
            y *= kk;
        };
        float lx = 0.f, ly = 0.f, rx = 0.f, ry = 0.f;
        stick(pad.sThumbLX, pad.sThumbLY, std::max(cfg.fpsShell ? 0.f : 0.1f, cfg.left_stick_deadzone), lx, ly);
        stick(pad.sThumbRX, pad.sThumbRY, std::max(cfg.fpsShell ? 0.f : 0.1f, cfg.right_stick_deadzone), rx, ry);
        const bool focused = Focused();
        if (!focused) {
            g_mouseX = g_mouseY = 0;
            g_fireHeld = false;
            g_wheel = 0;
        }
        if (focused) {
            float kx = 0.f, ky = 0.f;
            if (Bound(bk::kForward) || Arrow(VK_UP)) ky += 1.f;
            if (Bound(bk::kBack) || Arrow(VK_DOWN)) ky -= 1.f;
            if (Bound(bk::kRight) || Arrow(VK_RIGHT)) kx += 1.f;
            if (Bound(bk::kLeft) || Arrow(VK_LEFT)) kx -= 1.f;
            if (kx != 0.f || ky != 0.f) { lx = kx; ly = ky; }
        }
        // The view.
        const float sens = cfg.controls_enabled ? cfg.mouse_sensitivity : 1.f, stickSens = cfg.controls_enabled ? cfg.right_stick_sensitivity : 1.f;
        const float invY = cfg.controls_enabled && cfg.invert_camera_y ? -1.f : 1.f;
        const float perCount = math::kMouseDegrees * sens / g_mouseScale * g_zoomK;   // v62: slower behind the scope, by as much as it shows less
        const float dx = float(g_mouseX) * perCount + rx * math::kStickDegrees * stickSens * g_zoomK * dt;
        const float dy = float(g_mouseY) * perCount * invY - ry * math::kStickDegrees * 0.6f * stickSens * invY * g_zoomK * dt;
        g_mouseX = g_mouseY = 0;
        const math::View before = g_view;
        math::Turn(g_view, cfg.controls_enabled && cfg.invert_camera_x ? -dx : dx, dy);   // v90: in every menu (before: the Blizzard one only)
        g_turnX += math::WrapDeg(g_view.yaw - before.yaw);
        g_turnY += g_view.pitch - before.pitch;
        if (uint8_t* pl = game::Player()) {
            game::WriteF(pl + game::kPlayerYaw, g_view.yaw);
            game::WriteF(pl + game::kPlayerYawVel, 0.f);
        }
        g_wish = math::Wish(g_view.yaw, ly, lx);
        g_jumpPad = (pad.wButtons & XINPUT_GAMEPAD_A) != 0;
        const bool closing = gameplay::travel::BlocksPause();   // v127: just come from the list of checkpoints: its keys are not his moves
        if (g_frozen || closing) {                       // v125: in ice he can look round, and give up (jump, held)
            g_wish = {};
            g_jumpHeld = !closing && (g_jumpPad || (focused && (Bound(bk::kJump) || Key(VK_SPACE))));
            g_firePrev = true;
            g_wheel = 0;
            out[0] = out[1] = out[3] = 0;
            return;
        }
        {
            static bool prev = false;
            const bool key = focused && Bound(bk::kJump);
            if (key && !prev && KeyOf(bk::kJump) != VK_SPACE) gameplay::GameplayQol::Instance().PressJump(false);   // v80: space is the game's own
            prev = key;
            g_jumpHeld = g_jumpPad || key;
            // v83: the dodge dash (its key; pad: B twice quickly) and the slide (its key; pad: D-pad down).
            static bool prevDash = false, prevSlide = false, prevB = false;
            static double lastB = -1.0;
            const bool padB = (pad.wButtons & XINPUT_GAMEPAD_B) != 0, dashKey = focused && Bound(bk::kDash);
            bool dashAsk = dashKey && !prevDash;
            if (padB && !prevB) { if (now - lastB < 0.30) dashAsk = true; lastB = now; }
            prevDash = dashKey; prevB = padB;
            const bool slideKey = (focused && Bound(bk::kSlide)) || (pad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0;
            if (dashAsk && cfg.blizzard_dash) g_dashAsk = true;
            if (slideKey && !prevSlide && cfg.blizzard_slide) g_slideAsk = true;
            prevSlide = slideKey;
        }
        const bool padY = (pad.wButtons & XINPUT_GAMEPAD_Y) != 0 && !gameplay::travel::Get().prompt;   // v127: at a checkpoint it is the way to the others
        // Another weapon: its number, the wheel, or the shoulder buttons.
        {
            uint32_t keys = 0;
            if (focused) for (int g = 0; g < int(math::Gun::Count); ++g) if (Bound(bk::kGun1 + g)) keys |= 1u << g;
            for (int g = 0; g < int(math::Gun::Count); ++g) if ((keys & ~g_keysPrev) & (1u << g)) Select(math::Gun(g));
            g_keysPrev = keys;
            const bool prev = (pad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0, next = (pad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
            int step = (next && !g_padNext ? 1 : 0) - (prev && !g_padPrev ? 1 : 0);
            g_padPrev = prev;
            g_padNext = next;
            if (g_wheel) { step += g_wheel > 0 ? -1 : 1; g_wheel = 0; }   // up: the one before
            {   // v80: keys for the next one and the one before
                static bool nextWas = false, prevWas = false;
                const bool nk = focused && Bound(bk::kNext), pk = focused && Bound(bk::kPrev);
                step += (nk && !nextWas ? 1 : 0) - (pk && !prevWas ? 1 : 0);
                nextWas = nk;
                prevWas = pk;
            }
            if (step) Select(math::NextGun(g_kit, g_wantGun, step > 0 ? 1 : -1));
            // v80: the weapon he held before: its key (Q), the right stick pressed, or Y twice quickly.
            {
                static bool was = false, yWas = false;
                static double yAt = -10.0;
                const bool y = padY;
                bool ask = (focused && Bound(bk::kSwap)) || (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
                bool twice = false;
                if (y && !yWas) { twice = now - yAt < 0.35; yAt = twice ? -10.0 : now; }
                yWas = y;
                if ((ask && !was) || twice) {
                    const int last = g_swap.last;
                    if (last >= 0 && last < int(math::Gun::Count) && g_kit.have[last] && math::Gun(last) != g_wantGun) Select(math::Gun(last));
                }
                was = ask;
            }
            bk::Took(g_swap, int(g_wantGun));
        }
        // v80: the present finder (Tab, the left stick pressed).
        {
            static bool was = false;
            const int mode = core::PluginMain::Instance().GetConfig().blizzard_finder;
            const bool ask = (focused && !Key(VK_MENU) && Bound(bk::kFinder)) || (pad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) != 0;
            if (ask && !was && mode > 0) gameplay::moves::FinderAsk(mode == 1);
            was = ask;
        }
        // v62: the scope (the icicle rifle's): the right mouse button or the left trigger, near, far, down.
        {
            const bool aimNow = (focused && (KeyOf(bk::kAim) == VK_RBUTTON ? g_savedRight > 0 : Bound(bk::kAim))) || pad.bLeftTrigger > 60;
            if (aimNow && !g_aimPrev && g_gun == math::Gun::Icicle && g_wantGun == g_gun && g_reloadAt < 0.0) {
                const int was = g_zoomWant;
                g_zoomWant = (g_zoomWant + 1) % math::kZooms;
                if (was == 0) g_scopeAt = now;
            }
            // v64: the knife's hard attack is on the same button: drawn back and driven forward, slower, two and a half
            // times the damage.
            if (aimNow && !g_aimPrev && g_gun == math::Gun::Sack && g_wantGun == g_gun && now >= g_nextShot && g_raise > 0.9f) {
                g_stab = true;
                g_nextShot = now + 0.85;
                g_shotAt = now;
                ++g_kicks;
                g_meleeDue = now + 0.27;
                g_inspectAt = g_flourishAt = -1.0;
            }
            g_aimPrev = aimNow;
            if (g_gun != math::Gun::Icicle) g_zoomWant = 0;
        }
        // v68: the parry key (pad: B): a swat with whatever he holds. Short, and not again at once.
        {
            static bool prev = false;
            const bool ask = (focused && Bound(bk::kParry)) || (pad.wButtons & XINPUT_GAMEPAD_B) != 0;
            if (ask && !prev && now - g_parryAt >= double(kParryRest) && g_raise >= 0.5f) {
                g_parryAt = now;
                g_inspectAt = g_flourishAt = -1.0;
                sfx::Voice(0, voice::Shot0, .9f, 1.1f);
            }
            prev = ask;
        }
        // v64: F or Y: he looks his weapon over. Anything else he does ends it.
        {
            static bool prev = false;
            const bool ask = (focused && Bound(bk::kInspect)) || padY;
            if (ask && !prev && g_inspectAt < 0.0 && g_wantGun == g_gun && g_raise >= 1.f && g_reloadAt < 0.0 && g_zoomWant == 0 && now >= g_nextShot) {
                g_inspectAt = now;
                if(g_gun==math::Gun::Sack){
                    static unsigned inspections=0;
                    const int how=core::PluginMain::Instance().GetConfig().blizzard_flourish;
                    g_inspectStyle=how==2?-2:how==1?-1:((++inspections%2)?0:-1);
                }
            }
            prev = ask;
            {   // v105: the cane's little bell, when his finger is at it
                static double rung = -1.0;
                if (g_inspectAt >= 0.0 && rung != g_inspectAt && g_gun == math::Gun::Sack && g_inspectStyle < 0 && core::PluginMain::Instance().GetConfig().blizzard_style != 1 &&
                    now - g_inspectAt >= .725 * double(vm::InspectTime(g_gun))) {
                    rung = g_inspectAt;
                    sfx::Play(sfx::Id::Ammo, 0.22f, 1.5f);
                }
            }
            if (g_inspectAt >= 0.0 && (now - g_inspectAt >= double(vm::InspectTime(g_gun)) || g_zoomWant != 0 || g_wantGun != g_gun)) g_inspectAt = g_flourishAt = -1.0;
        }
        if (g_meleeDue >= 0.0 && now >= g_meleeDue) {   // the knife arrives
            g_meleeDue = -1.0;
            if (g_gun == math::Gun::Sack) ++g_shotsQueued;
        }
        // The clip: R or X changes it; the change is done when its time is up.
        {
            static bool prev = false;
            const bool ask = (focused && Bound(bk::kReload)) || (pad.wButtons & XINPUT_GAMEPAD_X) != 0;
            if (ask && !prev) StartReload();
            prev = ask;
            if (g_reloadAt >= 0.0 && now - g_reloadAt >= double(math::FeelOf(g_gun).reload)) {
                math::Load(g_kit, g_gun);
                g_reloadAt = -1.0;
                g_nextShot = std::max(g_nextShot, now + 0.08);
            }
        }
        // The trigger.
        CheckAimFrame();
        const bool fire = (KeyOf(bk::kFire) == VK_LBUTTON ? g_fireHeld : focused && Bound(bk::kFire)) || pad.bRightTrigger > 60 || (g_checkFire && std::fmod(Now(), 0.45) < 0.15);
        const math::GunDef& def = math::Def(g_gun);
        if (fire && (def.automatic || !g_firePrev) && now >= g_nextShot && g_wantGun == g_gun && g_raise > 0.9f && g_reloadAt < 0.0) {
            const bool scoped = ZoomNow() > 0;
            if (math::Spend(g_kit, g_gun)) {
                // The spray: how many shots it already has says how wide this one falls and where it throws the view.
                const int spray = math::SprayAfter(g_spray, float(now - g_shotAt));
                g_shotSpread = math::Spread(g_gun, MoveShare(), !g_grounded, spray, scoped);
                const math::Punch punch = math::Recoil(g_gun, spray);
                const float upWas = g_punchUp, sideWas = g_punchSide;
                g_punchUp = std::min(math::kPunchMost, g_punchUp + punch.up);
                g_punchSide = std::clamp(g_punchSide + punch.side, -math::kPunchMost * 0.5f, math::kPunchMost * 0.5f);
                g_shotPunchUp = g_punchUp - upWas;      // v78: the shot goes where the view was (FireQueued)
                g_shotPunchSide = g_punchSide - sideWas;
                g_spray = spray + 1;
                g_nextShot = now + def.interval;
                g_shotAt = now;
                ++g_kicks;
                g_inspectAt = g_flourishAt = -1.0;
                if (g_gun == math::Gun::Sack) { g_stab = false; g_meleeDue = now + 0.14; }   // v64: the slash arrives when it is across
                else ++g_shotsQueued;
                if (scoped) g_scopeDownUntil = now + double(math::kScopeBack);   // the bolt is worked: the scope comes down for it
                if (!math::CanFire(g_kit, g_gun)) {
                    if (math::CanReload(g_kit, g_gun)) { if (!scoped) StartReload(); }   // empty: changed by itself
                    else if (!math::Ready(g_kit, g_gun)) Select(math::BestGun(g_kit));   // that was the last one
                }
            } else if (math::CanReload(g_kit, g_gun)) StartReload();
        }
        g_firePrev = fire;
    }
    // He turns with the view and never by the game's own keys; "forward" keeps his run and his steps going.
    out[0] &= ~(2u | 4u | 8u | 0x10u);
    if (math::Len(g_wish) > 0.2f) out[0] |= 2u;
    out[1] = 0;
    out[3] = 0;
}

uint16_t HiddenPadButtons() {
    return Playing() ? uint16_t(XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER | XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB | XINPUT_GAMEPAD_DPAD_DOWN) : uint16_t(0);
}
bool HidesTriggers() { return Playing(); }
int Noise() {
    const double now = Now();
    if (now - g_shotAt < 0.6 && g_gun != math::Gun::Sack) return 3;   // a shot
    if (now - g_landAt < 0.3 || now - g_shotAt < 0.4) return 3;
    if (!g_grounded) return 2;
    const float speed = math::Len(g_vel), run = std::max(1.f, game::MoveSpeed());
    return speed < 0.3f ? 0 : speed < 0.42f * run ? 1 : 2;
}

// v114: he is thrown back by what touched him. On Easy and Normal never off the path he stands on.
void StepBack(void* controller) {
    if (!g_backAsk) return;
    g_backAsk = false;
    game::Vec3 feet{}, v{};
    if (!Alive() || !game::GetPos(feet)) return;
    g_ctl = controller;
    const float much = core::PluginMain::Instance().GetConfig().blizzard_level <= 1 && g_grounded ? guard::ThrowBack({ feet.x, feet.y, feet.z }, g_backWay, LevelRay) : 1.f;
    const float by = std::max(1.f, game::MoveSpeed()) * 1.2f * much;
    g_vel = { g_backWay.x * by, g_backWay.z * by };
    if (much > 0.f && game::GetVelocity(v)) { v.y = std::max(v.y, 3.f * std::sqrt(much)); game::SetVelocity(v); }
    if (much < 1.f && ++g_heldLogs <= 12) Log("a hit would have thrown him off the path: %.0f %% of it", double(much * 100.f));
}

void StepBefore(void* controller, float* d, float dt, bool grounded) {
    g_wasGrounded = g_grounded;
    g_grounded = grounded;
    g_groundTime = grounded ? g_groundTime + dt : 0.f;
    if (grounded && !g_wasGrounded) {
        g_landAt = Now();
        if (g_jumpHeld && Playing() && core::PluginMain::Instance().GetConfig().blizzard_hop) gameplay::GameplayQol::Instance().PressJump(g_jumpPad);   // held: the next hop at once
    }
    const bool alive = Alive();
    if (g_frozen) { g_wish = {}; g_dashAsk = g_slideAsk = g_backAsk = false; g_shotsQueued = 0; }   // v125
    if (!alive || g_frozen) g_vel = {};
    StepBack(controller);
    const float run = std::max(1.f, game::MoveSpeed());
    // A hop kept going costs no speed on landing; standing on the ground with the jump held does.
    const bool hops = core::PluginMain::Instance().GetConfig().blizzard_hop;
    const bool hop = hops && g_jumpHeld && g_groundTime < 0.1f;
    math::Tune tune = g_tune;
    tune.run *= math::FeelOf(g_gun).weight * (ZoomNow() > 0 ? 0.6f : 1.f);   // v62: a touch slower with the heavy ones; a walk behind the scope
    if (!hops) tune.most = tune.run;   // no more than a run, however he turns in the air
    math::Step(g_vel, !alive ? V2{} : grounded ? math::Backing(g_wish, g_view.yaw) : g_wish, grounded, hop, run, tune, dt);   // v114
    // v83: the dodge dash and the slide have the say over his speed while they last.
    if (alive && Playing()) {
        if (g_dashAsk && math::StartDash(g_moves, g_wish, math::Wish(g_view.yaw, 1.f, 0.f), grounded)) {
            sfx::Play(sfx::Id::Spine, 0.6f, 1.5f);
            g_dashAt = Now();
            g_dashWay = g_moves.dashDir;
            game::Vec3 v{};
            if (!grounded && game::GetVelocity(v)) { v.y = std::max(v.y, 1.5f); game::SetVelocity(v); }   // in the air it carries him level for its moment
            if (++g_moveLogs <= 12) Log("dodge dash %s", grounded ? "on the ground" : "in the air");
        }
        if (g_slideAsk && math::StartSlide(g_moves, g_vel, grounded, run)) {
            sfx::Play(sfx::Id::Spine, 0.45f, 0.8f);
            if (++g_moveLogs <= 12) Log("slide");
        }
    } else g_moves = math::Moves{};
    g_dashAsk = g_slideAsk = false;
    math::StepMoves(g_moves, g_vel, grounded, run, dt);
    if (math::Sliding(g_moves) && grounded && afx::Ready()) {   // v104: the snow his boots throw up, every so far
        game::Vec3 f{};
        if (game::GetPos(f)) {
            const Furrow& last = g_furrows[(g_nextFurrow + std::size(g_furrows) - 1) % std::size(g_furrows)];
            const V3 at{ f.x + g_moves.slideDir.x * 1.55f, f.y, f.z + g_moves.slideDir.z * 1.55f };   // (his boots are ahead of him)
            if (g_time - last.born > .5f || math::Len(math::Sub(at, last.at)) > .26f) {
                const surface::Ground g = surface::Shot({ at.x, at.y + 1.f, at.z }, { 0, -1, 0 }, 1.f, { 0, 1, 0 });
                Furrow& w = g_furrows[g_nextFurrow % std::size(g_furrows)];
                w.at = at; w.way = { g_vel.x, 0.f, g_vel.z }; w.born = g_time; w.seed = int(g_nextFurrow);
                w.what = g.what == surface::kSoft ? int(surface::kSnow) : g.what;
                std::copy_n(g.rgb, 3, w.tint);
                ++g_nextFurrow;
            }
        }
    }
    // v83: the ledge help. In the air, going at a wall whose top is within reach: once a jump he is carried onto it.
    if (grounded) g_ledgeUsed = false;
    else if (alive && Playing() && !g_ledgeUsed && core::PluginMain::Instance().GetConfig().blizzard_ledge && game::ray::Usable() && (g_wish.x != 0.f || g_wish.z != 0.f)) {
        game::Vec3 f{}, v{};
        const float wl = std::sqrt(g_wish.x * g_wish.x + g_wish.z * g_wish.z);
        if (game::GetPos(f) && game::GetVelocity(v) && v.y < 2.5f && wl > 0.1f) {
            const float dx = g_wish.x / wl, dz = g_wish.z / wl;
            constexpr float kBody = 0.35f;
            game::ray::Hit wall, over, top;
            if (game::ray::Cast(controller, f.x, f.y + 0.9f, f.z, dx, 0.f, dz, math::kLedgeReach + kBody, wall) == 1) {
                const float high = f.y + math::kLedgeHigh + 0.1f;
                const bool freeAbove = game::ray::Cast(controller, f.x, high, f.z, dx, 0.f, dz, wall.dist + 0.55f, over) != 1;
                const float px = f.x + dx * (wall.dist + 0.30f), pz = f.z + dz * (wall.dist + 0.30f);
                if (freeAbove && game::ray::Cast(controller, px, high, pz, 0.f, -1.f, 0.f, math::kLedgeHigh + 0.1f - math::kLedgeLow, top) == 1) {
                    const float topAbove = high - top.dist - f.y;
                    if (math::LedgeFits(wall.dist - kBody, freeAbove, topAbove)) {
                        v.y = std::max(v.y, math::LedgeLift(topAbove, 9.2f));
                        game::SetVelocity(v);
                        g_ledgeUsed = true;
                        if (++g_moveLogs <= 12) Log("ledge help: carried onto an edge %.2f m over his feet", double(topAbove));
                    }
                }
            }
        }
    }
    d[0] = g_vel.x * dt;
    d[2] = g_vel.z * dt;
    g_meant = { d[0], d[2] };
    game::Vec3 feet{};
    if (game::GetPos(feet) && !game::ray::Usable()) game::ray::Confirm(controller, feet.x, feet.y, feet.z, grounded);
    if (alive) FireQueued(controller);
    else g_shotsQueued = 0;
    // v62: can he see what lies in the world? (Drawn over the picture, so it must not show through walls.)
    if (game::ray::Usable()) {
        const V3 eye = Eye();
        const auto sees = [&](V3 at) {
            const V3 to = math::Sub(at, eye);
            const float len = math::Len(to);
            if (len > 90.f) return false;
            if (len < 1.f) return true;
            const V3 dir = math::Mul(to, 1.f / len);
            game::ray::Hit hit;
            return game::ray::Cast(controller, eye.x, eye.y, eye.z, dir.x, dir.y, dir.z, len - 0.4f, hit) != 1;
        };
        if (g_pick.on && !g_pick.taken) g_pick.seen = sees(g_pick.at);
        for(auto& s:g_flying) s.seen=sees(s.pos);
        for(auto& b:g_blasts)
            if(b.gun!=math::Gun::Count && b.age<vm::kLauncherBlastTime) b.seen=sees(b.at);
        // v64: the ravens: is the way free? For the one that would dive next, from its place; for those on their way
        // down, from where they are now.
        const auto freeFrom = [&](V3 from) {
            const V3 to = math::Sub(eye, from);
            const float len = math::Len(to);
            if (len < 1.2f) return true;
            const V3 dir = math::Mul(to, 1.f / len);
            game::ray::Hit hit;
            return game::ray::Cast(controller, from.x, from.y, from.z, dir.x, dir.y, dir.z, len - 0.6f, hit) != 1;
        };
        if (g_birdAsk.state == 1) g_birdAsk.state = freeFrom(g_birdAsk.home) && sees(g_birdAsk.home) ? 2 : 3;
        for (Bird& b : g_birds)
            if (b.up < 0.f && b.t < 0.5f) {
                const V3 from = (b.warn >= 0.f && b.warn < 1.f) ? b.lastPos
                              : (b.over >= 0.f && b.over < 1.f) ? b.lastPos
                              : enemy::SwoopAt(b.home, b.to, b.t, b.side);
                b.clear = freeFrom(from);
            }
        if (!g_boxes.empty()) { Box& b = g_boxes[g_boxLook++ % g_boxes.size()]; b.seen = sees(b.at); }
    }
    StepFlying(controller, dt);
    StepThrown(controller, dt);
    TellWounds();                             // v125
}

void StepAfter(float doneX, float doneY, float doneZ, float dt, bool blocked, bool onBoard) {
    if (onBoard) {
        // Carried: his own speed stays his own, and what the board adds is remembered for the moment he jumps off.
        if (!blocked) g_carry = math::Carry(g_meant, { doneX, doneZ }, dt);
        else math::Clip(g_vel, g_meant, { doneX, doneZ }, dt, true);
        g_carryAge = 0.f;
        if (!g_onBoard && ++g_boardLogs <= 6) Log("on a moving platform (it carries him at %.2f m/s)", double(math::Len(g_carry)));
    } else {
        if (g_onBoard && !g_grounded && g_carryAge < 0.1f && math::Len(g_carry) > 0.05f) {   // off it, into the air: its speed goes with him
            g_vel.x += g_carry.x;
            g_vel.z += g_carry.z;
            if (g_boardLogs <= 12) { ++g_boardLogs; Log("jumped off a moving platform: its %.2f m/s go with him", double(math::Len(g_carry))); }
        }
        if (!g_onBoard) g_carry = {};
        math::Clip(g_vel, g_meant, { doneX, doneZ }, dt, blocked);
    }
    g_carryAge += dt;
    g_onBoard = onBoard;
    g_vy = dt > 0.f ? doneY / dt : 0.f;
}

void Camera(uint8_t* cam) {
    if (!cam || !Active()) return;
    static const bool known = !std::memcmp(game::Rva<uint8_t>(kRvaLookAt), kLookAtSig, sizeof kLookAtSig);
    if (!known) return;
    // He moves in steps of 1/60 s and the picture comes more often: the eye goes on by his speed for the part of a
    // step the picture is ahead, or the whole world would judder.
    const double now = Now();
    const float dt = float(std::clamp(now - g_cameraAt, 0.0, 0.1));
    g_cameraAt = now;
    const uint32_t steps = gameplay::moves::PhysicsSteps(), fresh = steps - g_lastSteps;
    g_lastSteps = steps;
    g_ahead += dt - float(fresh) * kStep;
    if (!(g_ahead >= -kStep && g_ahead <= 2.f * kStep)) g_ahead = 0.f;
    const float ahead = Playing() ? std::clamp(g_ahead, 0.f, kStep) : 0.f;
    V3 eye = Eye();
    eye.x += g_vel.x * ahead;
    eye.z += g_vel.z * ahead;
    if (!g_grounded) eye.y += g_vy * ahead;
    const float sinceLand = float(now - g_landAt);
    if (sinceLand >= 0.f && sinceLand < 0.25f) eye.y -= 0.06f * std::sin(sinceLand / 0.25f * 3.14159f);   // the knees give
    eye.y -= math::kSlideDuck * math::Duck(g_moves);   // v83: low in a slide
    // v61: a hit taken throws the view (down, and away from where it came from); the sack meeting something jolts it; and
    // without health he goes down on his back: the eye sinks to the snow and the view tips up to the sky.
    math::View look = Aim();   // v62: the shots lift it, the scope lets it wander
    if (const float since = float(now - g_hurtAt); since >= 0.f && since < 0.32f) {
        const float k = std::sin(since / 0.32f * 3.14159f) * (1.f - since / 0.32f);
        const float side = math::WrapDeg(g_hurtYaw - g_view.yaw) >= 0.f ? -1.f : 1.f;
        look.pitch -= 7.f * k;
        look.yaw += side * 5.f * k;
    }
    if (const float since = float(now - g_shotAt); g_gun == math::Gun::Sack && g_struck && since > 0.16f && since < 0.30f)
        look.pitch -= 1.6f * std::sin((since - 0.16f) / 0.14f * 3.14159f);
    if (!Alive()) {
        const float k = std::clamp(float(now - g_deadAt) / 0.7f, 0.f, 1.f), ease = k * k * (3.f - 2.f * k);
        eye.y -= (math::kEyeHeight - 0.25f) * ease;
        look.pitch += (55.f - look.pitch) * ease;
        look.yaw += 12.f * ease;
    }
    look.pitch = std::clamp(look.pitch, -math::kPitchLimit, math::kPitchLimit);
    const V3 at = math::Add(eye, math::Mul(math::Ahead(look), 10.f));
    g_camEye = eye;
    g_camView = look;
    const float e[3] = { eye.x, eye.y, eye.z }, t[3] = { at.x, at.y, at.z };
    CallLookAt(cam + 0x20, e, t);
}

int Touch(uint8_t* type, const float* pos) {
    if (!Active()) return 0;
    const double now = Now();
    if (now < g_protectUntil || g_frozen) return 1;
    uint32_t tf = 0, how = 0;
    game::ReadU32(type + game::kTypeFlags, tf);
    game::ReadU32(type + game::kTypeBehaviour, how);
    uint8_t* elem = reinterpret_cast<uint8_t*>(const_cast<float*>(pos)) - game::kElemPos;
    const bool creature = game::IsCreatureType(type);
    if (creature && IsFalling(elem)) return 1;   // v61: going down
    if (creature && Paths() && (math::Sliding(g_moves) || now < g_kickUntil)) {   // v113: it is he who runs into it, feet first
        uint32_t id = 0;
        game::ReadU32(type + game::kTypeId, id);
        if (Kickable(elem, enemy::RoleOf(gameplay::brain::KindOf(id), how == 12))) return 1;
    }
    // The creature brain's own rules first: nothing of theirs right after a start, and a staggered one is harmless.
    if ((creature || how == game::kBehaviourBullet) && gameplay::creature_ai::Sheltered()) return 1;
    if (creature && (gameplay::creature_ai::Harmless(elem) || gameplay::creature_ai::Preparing(elem))) return 1;
    // v64: nothing hits him through a wall: not one that has run round a house and reached through it, not a raven
    // that lost its line or is on its way back up.
    if (creature && gameplay::creature_ai::Walled(elem)) { if (++g_walled <= 8) Log("a touch through a wall is not counted (%u so far)", g_walled); return 1; }
    if (creature)
        for (const Bird& b : g_birds)
            if (b.elem == elem && (!b.clear || b.up >= 0.f || (b.over >= 0.f && b.over < 1.f) || (b.warn >= 0.f && b.warn < 1.f) || b.t > 0.72f)) return 1;
    int damage = how == game::kBehaviourBullet ? math::kBallDamage : math::kTrapDamage;
    uint32_t touched = 0;
    const char* touchKind = nullptr;
    if (creature) {
        uint32_t id = 0;
        game::ReadU32(type + game::kTypeId, id);
        const enemy::Role by = enemy::RoleOf(gameplay::brain::KindOf(id), how == 12);
        damage = by == enemy::Role::Flyer ? guard::kDiveTouch : !Paths() ? enemy::Of(by).touch : guard::Races(id) && !gameplay::creature_ai::Managed(elem) ? guard::kBump : guard::kTouch[int(by)];   // v118: their own table (the raven's measure)
        if (gameplay::creature_ai::Charging(elem) || gameplay::creature_ai::Rushing(elem)) damage += guard::kRunDown;
        int act = 0;
        float actT = 0.f, actLen = 0.f;
        bool goes = false;
        const bool attacks = by == enemy::Role::Flyer || gameplay::creature_ai::Danger(elem) || gameplay::creature_ai::Acting(elem, act, actT, actLen, goes);
        if (Paths() && !attacks) damage = guard::Brush(damage);   // v120: he only ran into it
        touched = id;
        touchKind = attacks ? "in its attack" : "he ran into it";
        gameplay::creature_ai::HurtSanta(elem);   // it backs off for a moment
    }
    damage = enemy::TouchAt(damage, core::PluginMain::Instance().GetConfig().blizzard_level);
    math::Hurt(g_health, g_armour, damage);
    g_protectUntil = now + math::kProtect;
    g_hurtAt = now;
    sfx::Play(sfx::Id::Hurt);
    game::Vec3 feet{};
    game::GetPos(feet);
    g_hurtYaw = std::atan2(pos[0] - feet.x, pos[2] - feet.z) / math::kDeg;
    char what[64];
    snprintf(what, sizeof what, "a creature's touch (%u, %s)", unsigned(touched), touchKind ? touchKind : "");
    HurtLog(damage, touchKind ? what : (tf & (1u << 28)) ? "a creature's touch" : how == game::kBehaviourBullet ? "a snowball" : "a trap");
    if (g_health <= 0) {
        Log("out of health (%s)", (tf & (1u << 28)) ? "a creature" : how == game::kBehaviourBullet ? "a snowball" : "a trap");
        return Freeze(touchKind ? what : "a hit") ? 1 : 0;   // the game takes the life and brings him back
    }
    game::PlaySound("Player_Hurt", &feet, 1.0f);
    // Thrown back from what hit him.
    float ax = feet.x - pos[0], az = feet.z - pos[2];
    const float l = std::sqrt(ax * ax + az * az);
    if (l > 0.05f) { ax /= l; az /= l; } else { ax = -std::sin(g_view.yaw * math::kDeg); az = -std::cos(g_view.yaw * math::kDeg); }
    g_backWay = { ax, az };   // at his next step: there the level can be asked for its edges
    g_backAsk = true;
    return 1;
}

int Preview() {
    static const int which = [] {
        char b[40]{};
        if (!GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b)) return 0;
        const char* at = std::strstr(b, "blizzard");
        if (!at) return 0;
        if (!std::strncmp(at + 8, "end", 3)) return 100;
        return 1 + std::clamp(at[8] >= '0' && at[8] <= '7' ? at[8] - '0' : 1, 0, 7);
    }();
    return which;
}

Hud GetHud() {
    Hud h;
    if (const int pv = Preview(); pv && pv < 100) {
        h.show = true;
        h.health = 64; h.armour = 30;
        h.gun = math::Gun(pv - 1);
        h.ammo = math::Def(h.gun).ammo == math::Ammo::None ? -1 : 48;
        h.hit = 0.6f;
        h.have = 0xFF; h.ready = 0xEF;
        h.bar = 0.2f;
        std::snprintf(h.note, sizeof h.note, "%s", math::Def(h.gun).name);
        h.noteAge = 0.6f; h.noteBig = true;
        h.threats = 2;
        h.threat[0] = { 70.f, 3.f, false };
        h.threat[1] = { -150.f, 6.f, true };
        if (const char* d = std::getenv("SCIT_DASH")) { h.dash = float(std::atof(d)); h.dashBack = h.dash >= 1.f ? 0.8f : 0.f; }
        h.clip = 21; h.ammo = 96; h.spread = 1.8f; h.fov = 70.f; h.head = true;
        if (std::getenv("SCIT_SCOPE")) { h.scope = 1.f; h.spread = 0.f; h.fov = 30.f; }
        if (const char* f = std::getenv("SCIT_FRIEND")) {   // v125: 1 beside him, 2 frozen, 3 he is
            h.two = true;
            std::snprintf(h.mate, sizeof h.mate, "Bob");
            h.mateHealth = 82; h.mateArmour = 15; h.mateDist = 4.f;
            h.mateFrozen = *f == '2'; h.frozen = *f == '3';
            h.thaw = *f == '2' ? 0.45f : 0.f;
            h.giveUp = *f == '3' ? 0.3f : 0.f;
            h.exitWaits = *f == '1';
            if (h.frozen) h.health = 0;
            if (*f != '1') h.note[0] = 0;
        }
        return h;
    }
    h.fx = Fx();
    h.nThrown = 0;
    for (const Thrown& p : g_thrown) if (p.seen && h.nThrown < 32) h.thrown[h.nThrown++] = { p.pos, p.vel, p.kind, p.back, p.radius };
    if (!g_shades.empty()) {
        std::vector<Target> all;
        Targets(all);
        for (const Target& t : all)
            if (h.nThrown < 32 && std::find(g_shades.begin(), g_shades.end(), t.elem) != g_shades.end()) h.thrown[h.nThrown++] = { t.ball[0], {}, 5, false, t.radius[0] * 0.8f };
    }
    h.flat = g_flat;
    for (const Zone& z : g_zones) {
        if (h.nZones >= 28) break;
        if (!z.seen) continue;
        const bool falls = z.kind == 0 || z.kind == 4;
        if (falls && z.hit) continue;
        h.zone[h.nZones++] = { z.at, z.kind == 2 ? z.grow * z.age : z.radius, z.kind, falls ? std::clamp(z.age / z.warn, 0.f, 1.f) : std::clamp(z.age / z.life, 0.f, 1.f) };
    }
    for (const GameBall& b : g_gameBalls) if (h.nThrown < 32) h.thrown[h.nThrown++] = { b.pos, b.vel, b.red ? 4 : 3, false, 0.24f };
    { const float k = float((Now() - g_parryAt) / double(kParryRest)); h.parry = k >= 0.f && k < kParryWindow / kParryRest ? k : -1.f; h.parryRest = k >= 0.f && k < 1.f ? 1.f - k : 0.f; }
    h.menu = game::Paused() || menu::IsOpen() || gameplay::travel::ListOpen();   // v66: nothing of the mode over a menu, but the weapon behind its own settings
    h.show = Active() && (!menu::IsOpen() || menu::BlizzardPage() > 0) && !Finished();
    if (!h.show) return h;
    const double now = Now();
    if (g_mate.here) {   // v125
        h.two = true;
        std::snprintf(h.mate, sizeof h.mate, "%s", g_mate.name.c_str());
        h.mateHealth = g_mate.health; h.mateArmour = g_mate.armour; h.mateDist = g_mate.dist;
        h.mateFrozen = g_mate.frozen;
        h.thaw = co::TeamNow().thaw;
        h.giveUp = co::TeamNow().hold;
        h.exitWaits = gameplay::team::Get().exit_waits;
    }
    h.frozen = g_frozen;
    h.health = g_health;
    h.armour = g_armour;
    h.gun = g_gun;
    const math::Ammo kind = math::Def(g_gun).ammo;
    h.ammo = kind == math::Ammo::None ? -1 : g_kit.ammo[int(kind)];
    for (int g = 0; g < int(math::Gun::Count); ++g) {
        if (g_kit.have[g]) h.have |= 1u << g;
        if (math::Ready(g_kit, math::Gun(g))) h.ready |= 1u << g;
    }
    h.bar = float(std::min(10.0, now - g_barAt));
    h.noteAge = float(std::min(10.0, now - g_noteAt));
    std::memcpy(h.note, g_note, sizeof h.note);
    h.noteBig = g_noteBig;
    if (Paths() && core::PluginMain::Instance().GetConfig().blizzard_dash) {   // v113: how ready the dash is, while it is not, and when a kill gave it back
        h.dashBack = float(std::clamp(1.0 - (now - g_dashBackAt) / 0.5, 0.0, 1.0));
        const float ready = g_moves.airUsed && !g_grounded ? 0.f : 1.f - std::clamp(g_moves.dashRest / math::kDashRest, 0.f, 1.f);
        if (ready < 1.f || h.dashBack > 0.f) h.dash = ready;
    }
    h.hurt = float(std::clamp(1.0 - (now - g_hurtAt) / 0.5, 0.0, 1.0));
    h.hit = float(std::clamp(1.0 - (now - g_hitAt) / 0.18, 0.0, 1.0));
    h.kill = g_lastHitKilled;
    if (core::PluginMain::Instance().GetConfig().blizzard_traces >= 2 && !afx::Ready())
        for (const Tracer& t : g_tracers)
            if (t.age < 0.07f && h.tracers < 16) h.tracer[h.tracers++] = t;
    for (const Shot& s : g_flying)
        if (h.flat && s.seen && h.flying < 12) h.fly[h.flying++] = { s.pos, s.gun, s.age };
    for (const Blast& b : g_blasts)
        if (b.age<vm::kLauncherBlastTime && b.seen && (h.flat || b.gun==math::Gun::Count)) h.blast[h.blasts++] = b;
    // v61: where the danger is, as angles from the way he looks (0 ahead, 90 to his right).
    if (Alive()) {
        const V3 eye = Eye();
        for (const Bird& b : g_birds) {          // v117: a raven too, from the moment it rears up; it blinks as it comes
            const bool warns = b.warn >= 0.f && b.warn < 1.f;
            if (h.threats >= 2 || b.up >= 0.f || (b.over >= 0.f && b.over < 1.f) || (!warns && b.t >= 0.5f)) continue;
            const V3 to = math::Sub(b.lastPos, eye);
            h.threat[h.threats++] = { math::WrapDeg(std::atan2(to.x, to.z) / math::kDeg - g_view.yaw), std::sqrt(to.x * to.x + to.z * to.z) * 0.5f, !warns };
        }
        for (int i = 0; i < g_threatCount && h.threats < 4; ++i) {
            const V3 to = math::Sub(g_threats[i].at, eye);
            h.threat[h.threats++] = { math::WrapDeg(std::atan2(to.x, to.z) / math::kDeg - g_view.yaw), std::sqrt(to.x * to.x + to.z * to.z), g_threats[i].striking };
        }
        // v118: and what is thrown at him from where he does not look: the one that is there first.
        const Thrown* first = nullptr;
        float soon = 1.1f, aside = 0.f;
        game::Vec3 feetNow{}, wayNow{};
        game::GetPos(feetNow);
        game::GetVelocity(wayNow);
        for (const Thrown& p : g_thrown) {
            if (p.back) continue;
            const V3 to = math::Sub(p.pos, eye);
            const float away = std::hypot(to.x, to.z), nearing = away > 0.1f ? -(to.x * p.vel.x + to.z * p.vel.z) / away : 0.f, side = math::WrapDeg(std::atan2(to.x, to.z) / math::kDeg - g_view.yaw);
            const guard::Pass on = guard::Passing({ p.pos.x - feetNow.x, 0.f, p.pos.z - feetNow.z }, { p.vel.x - wayNow.x, 0.f, p.vel.z - wayNow.z });   // v120: from ahead too, if it will meet him
            const bool meets = on.miss < guard::kBallNear && on.in < guard::kBallShown && std::fabs(side) > 6.f;
            if (nearing > 3.f && away / nearing < soon && (std::fabs(side) > 48.f || meets)) { soon = away / nearing; aside = side; first = &p; }
        }
        if (first && h.threats < 4 && Paths()) h.threat[h.threats++] = { aside, soon * 6.f, true };
        h.hurtFrom = math::WrapDeg(g_hurtYaw - g_view.yaw);
    }
    const math::Gun hidden = math::Hidden(g_kit, kLastGun);
    (void)hidden;
    if (g_pick.on && !g_pick.taken) {   // v63: where the level's weapon lies, for the mark on the picture
        h.pick = true;
        h.pickAt = g_pick.at;
        h.pickGun = g_pick.gun;
        h.pickSeen = g_pick.seen;
        game::Vec3 feet{};
        game::GetPos(feet);
        h.pickDist = math::Len(math::Sub(g_pick.at, { feet.x, feet.y + 0.9f, feet.z }));
    }
    // v62
    if (core::PluginMain::Instance().GetConfig().blizzard_bullet_holes && !afx::Ready())
        for (const Hud::Mark& m : g_marks)
            if (h.marks < 24 && m.age < kMarkLife && math::Len(math::Sub(m.at, g_camEye)) < 45.f) h.mark[h.marks++] = m;
    if (math::Clipped(g_kit, g_gun)) { h.clip = g_kit.clip[int(g_gun)]; h.ammo = math::Stored(g_kit, g_gun); }
    h.reload = g_reloadAt >= 0.0 ? std::clamp(float((now - g_reloadAt) / double(std::max(0.1f, math::FeelOf(g_gun).reload))), 0.f, 1.f) : -1.f;
    h.spread = g_gun == math::Gun::Sack || math::Def(g_gun).flies ? 0.f
               : math::Spread(g_gun, MoveShare(), !g_grounded, math::SprayAfter(g_spray, float(now - g_shotAt)), ZoomNow() > 0);
    h.fov = Fov(core::PluginMain::Instance().GetConfig().blizzard_fov) * 0.5f;
    h.scope = std::clamp((0.75f - g_zoomK) / 0.25f, 0.f, 1.f);
    h.head = g_lastHitHead;
    return h;
}

float LevelTime(int& down, int& creatures) {
    down = int(g_kills - g_lvl.kills) + (co::Active() ? g_mate.kills : 0);
    creatures = std::max(g_lvl.creatures, down);
    return g_lvl.time;
}
Bests BestsOf(int key, int level) {
    // Read whole and kept: a menu asks for twenty levels at a time.
    static std::unordered_map<std::wstring, int> all[3];
    static int turn = -1;
    static const wchar_t* const sections[3] = { L"best_ms", L"experimental_ms", L"won" };
    if (turn != g_recordsTurn) {
        turn = g_recordsTurn;
        const std::wstring path = RecordsPath();
        std::vector<wchar_t> text(32768);
        for (int i = 0; i < 3; ++i) {
            all[i].clear();
            const DWORD n = GetPrivateProfileSectionW(sections[i], text.data(), DWORD(text.size()), path.c_str());
            for (const wchar_t* p = text.data(); p < text.data() + n && *p; p += wcslen(p) + 1)
                if (const wchar_t* eq = wcschr(p, L'=')) all[i][std::wstring(p, eq)] = _wtoi(eq + 1);
        }
    }
    const auto& c = core::PluginMain::Instance().UserConfig();
    const std::wstring at = std::to_wstring(key) + L"-" + std::to_wstring(level);
    const auto of = [&](int section, const std::wstring& name) { const auto i = all[section].find(name); return i == all[section].end() ? 0 : i->second; };
    Bests b;
    for (int d = 0; d < 4; ++d) for (int s = 0; s < 2; ++s) {
        const int ms = of(s, at + L"-" + std::to_wstring(d));
        if (ms <= 0) continue;
        b.finished = true;
        b.hard = b.hard || d >= 2;
        if (d == std::clamp(c.blizzard_level, 0, 3) && s == int(c.blizzard_balance == 1)) b.best = float(ms) / 1000.f;
    }
    const int won = of(2, at);
    b.presents = won & 1;
    b.creatures = won & 2;
    return b;
}

Summary GetSummary() {
    if (Preview() == 100) {
        Summary s{ true, 15, 12, 43, 71, 100, 201.4f, 182.1f, false };
        if (std::getenv("SCIT_FRIEND")) { s.two = true; std::snprintf(s.name, sizeof s.name, "Bob"); s.mine = 7; s.theirs = 5; s.theirAccuracy = 51; }
        return s;
    }
    Summary s = g_summary;
    s.show = s.show && g_on && g_armed && game::LevelShown() && Finished() && !menu::IsOpen();   // (v125: LevelShown: with the window after the level, too)
    return s;
}

std::vector<Sounded> Rehearsal(math::Gun g) {
    std::vector<Sounded> out;
    const auto& def = math::Def(g);
    const int i = int(g);
    const auto cues = [&](std::span<const vm::LoadSound> list, double from, float whole, float volume) {
        for (const vm::LoadSound& c : list) out.push_back({ from + std::max(0.f, c.t * whole - voice::Lead(i, c.what)), c.what, volume });
    };
    const float draw = vm::DrawTime(g), load = math::FeelOf(g).reload;
    out.push_back({ .05, voice::Draw, 1.f });
    cues(vm::DrawCues(g), .05, draw, .6f);
    double t = .05 + draw + .30;
    const bool launcher = g == math::Gun::Bauble || g == math::Gun::Star;
    const int shots = def.automatic && def.ammo != math::Ammo::None ? 6 : 2;
    for (int n = 0; n < shots; ++n, t += std::max(def.interval, shots > 2 ? 0.f : launcher ? 1.6f : .55f)) {
        out.push_back({ t, int(voice::Shot0) + n % voice::kShots, 1.f });
        cues(vm::WorkCues(g, false), t, 1.f, .8f);
        if (launcher) out.push_back({ t + .60, voice::Blast, .85f });   // and where it lands
    }
    if (g == math::Gun::Sack) out.push_back({ t + .1, voice::Stab, 1.f });
    else cues(vm::LoadCues(g), t + .35, load, 1.f);
    std::stable_sort(out.begin(), out.end(), [](const Sounded& a, const Sounded& b) { return a.t < b.t; });
    return out;
}
namespace { std::vector<Sounded> g_rehearsal; size_t g_rehearsed = 0; double g_rehearsalAt = 0.0; int g_rehearsalGun = 0; }
void Rehearse(int gun) {
    g_rehearsal.clear(); g_rehearsed = 0;
    if (gun < 0 || gun >= int(math::Gun::Count)) return;
    g_rehearsal = Rehearsal(math::Gun(gun));
    g_rehearsalAt = Now(); g_rehearsalGun = gun;
}
void StepRehearsal() {
    for (; g_rehearsed < g_rehearsal.size() && Now() - g_rehearsalAt >= g_rehearsal[g_rehearsed].t; ++g_rehearsed)
        sfx::Voice(g_rehearsalGun, g_rehearsal[g_rehearsed].slot, g_rehearsal[g_rehearsed].volume);
}

vm::Anim WeaponAnim() {
    vm::Anim a;
    if (Preview()) {
        a.shot=.02f;
        if(const char* ms=std::getenv("SCIT_LAUNCH_MS"))
            a.shot=.001f*std::clamp(std::atoi(ms),0,1000);
        return a;
    }
    a.time = g_time;
    a.shot = float(std::min(10.0, Now() - g_shotAt));
    a.quick = g_scopeDownUntil > g_shotAt && g_scopeDownUntil - g_shotAt < 1.0;   // v107
    a.shots = g_kicks;
    a.raise = g_raise;
    a.bob = g_bob;
    a.bobAmount = g_bobAmount;
    const V2 right = math::Wish(g_view.yaw, 0.f, 1.f);
    a.strafe = std::clamp((g_vel.x*right.x + g_vel.z*right.z) / std::max(1.f, game::MoveSpeed()*g_tune.run), -1.f, 1.f);
    a.slide = math::Duck(g_moves);
    if (const float d = float(Now() - g_dashAt); d >= 0.f && d < .40f) {   // v104: it is over in a fifth of a second; his arms take a little longer
        const auto sm = [](float t, float x0, float x1) { const float k = std::clamp((t - x0) / (x1 - x0), 0.f, 1.f); return k * k * (3.f - 2.f * k); };
        const V2 ahead = math::Wish(g_view.yaw, 1.f, 0.f);
        a.dash = sm(d, 0.f, .06f) * (1.f - sm(d, .15f, .40f));
        a.dashAhead = g_dashWay.x * ahead.x + g_dashWay.z * ahead.z;
        a.dashSide = g_dashWay.x * right.x + g_dashWay.z * right.z;
    }
    a.pitch = g_camView.pitch;
    a.slideWay = math::WrapDeg(std::atan2(g_moves.slideDir.x, g_moves.slideDir.z) / math::kDeg - g_camView.yaw);
    a.swayX = g_swayX;
    a.swayY = g_swayY;
    a.fall = g_grounded ? 0.f : std::clamp(g_vy / 9.f, -1.f, 1.f);
    const float sinceLand = float(Now() - g_landAt);
    a.land = sinceLand >= 0.f && sinceLand < 0.3f ? std::sin(sinceLand / 0.3f * 3.14159f) : 0.f;
    a.idle = float(std::min(1000.0, Now() - g_activeAt));
    a.hurt = std::clamp(1.f - float(Now() - g_hurtAt) / 0.35f, 0.f, 1.f);
    a.dry = float(std::min(10.0, Now() - g_dryAt));
    a.struck = g_struck;
    a.stab = g_stab;
    if (g_flourishAt >= 0.0 && g_gun == math::Gun::Sack) {   // v80
        const float k = float((Now() - g_flourishAt) / double(vm::FlourishTime(g_trick)));
        if (k >= 1.f) g_flourishAt = -1.0;
        else if (k >= 0.f) { a.flourish = k; a.trick = g_trick; }
    }
    {   // v68, v105
        const float k = float((Now() - g_parryAt) / double(vm::kGuardTime)), met = float(Now() - g_metAt);
        a.parry = k >= 0.f && k < 1.f ? k : -1.f;
        a.met = g_metAt >= g_parryAt && met >= 0.f && met < .6f ? met : -1.f;
        a.twirl = a.met >= 0.f && core::PluginMain::Instance().GetConfig().blizzard_flourish == 0;
    }
    if(g_inspectAt>=0 && g_gun==math::Gun::Sack) a.trick=g_inspectStyle;
    a.inspect = g_inspectAt >= 0.0 ? std::clamp(float((Now() - g_inspectAt) / double(vm::InspectTime(g_gun))), 0.f, 0.999f) : -1.f;
    a.reload = g_reloadAt >= 0.0 ? std::clamp(float((Now() - g_reloadAt) / double(std::max(0.1f, math::FeelOf(g_gun).reload))), 0.f, 0.999f) : -1.f;
    return a;
}
vm::Look WeaponLook() {
    auto& plugin = core::PluginMain::Instance();
    const auto& cfg = menu::WeaponPanel() ? plugin.UserConfig() : plugin.GetConfig();
    vm::Look l;
    l.centre = cfg.blizzard_weapon == 1;
    l.bobScale = cfg.blizzard_bob ? cfg.swayAmount : 0.f;
    l.fovY = core::weapon_view::lens.Clamp(cfg.blizzard_gun_fov);   // v65
    l.ofs[0] = core::weapon_view::side.Clamp(cfg.blizzard_gun_x) * 0.01f;
    l.ofs[1] = core::weapon_view::height.Clamp(cfg.blizzard_gun_y) * 0.01f;
    l.ofs[2] = core::weapon_view::distance.Clamp(cfg.blizzard_gun_z) * 0.01f;
    l.left = cfg.blizzard_left;
    vm::SetLook(cfg.blizzard_style == 1 ? 1 : cfg.blizzard_style == 3 ? 4 : 3);   // v110: Minimal, Simple, Detailed (2, the Festive ones, is not offered any more)
    l.gloves = cfg.blizzard_gloves;
    l.legs = cfg.blizzard_slide_legs;
    l.flash = cfg.blizzard_effects <= 0 ? 1.f : cfg.blizzard_effects == 1 ? 0.55f : 0.f;   // v67
    l.worldFlash = !Preview() && Active() && afx::Ready() && WeaponShown();
    return l;
}
bool WeaponShown() { return core::PluginMain::Instance().GetConfig().blizzard_weapon != 2 && g_zoomK > 0.75f; }   // v62: not behind the scope
float Fov(float base) {
    if (!Active() || g_zoomK >= 0.999f) return base;
    return 4.f * std::atan(std::tan(base * 0.25f * math::kDeg) * g_zoomK) / math::kDeg;
}
void WorldFailed() { g_flat = true; }
namespace {
// v78: a mark swells once in the last quarter second before what it stands for happens.
float Swell(float in) { const float k = std::clamp(1.f - in / 0.25f, 0.f, 1.f); return 1.f + 0.45f * std::sin(k * 3.14159f); }
struct MarkAt { V3 at; int kind; float size, far_; };
// v103: in the moment its gold star says "now", the raven's mark steps aside: one sign at a time.
bool BirdCued(const Bird& b) { return b.up < 0.f && b.warn < 0.f && b.t >= 0.12f && b.t <= 0.56f && math::Len(math::Sub(b.lastPos, g_camEye)) < 6.5f; }
// v83: no more than the three nearest marks at once, so the one that matters is seen.
int MarksNow(MarkAt (&out)[3]) {
    MarkAt marks[16];
    int count = 0;
    const float scale = MarkSize();
    if (scale <= 0.f) return 0;
    const auto mark = [&](V3 at, int kind, float size) {
        const float away = math::Len(math::Sub(at, g_camEye));
        if (count < 16) marks[count++] = { at, kind, scale * std::min(size, 0.07f + 0.085f * away), away };   // v103: close by not over half the picture
    };
    for (const Tell& m : g_tells) mark(m.at, 14, 0.38f * Swell(m.in));
    for (const Bird& b : g_birds) {
        if (b.up >= 0.f) continue;
        if (b.warn >= 0.f && b.warn < 1.f) {
            const float left = (1.f - b.warn) * b.warnLen;
            mark({ b.lastPos.x, b.lastPos.y + 1.05f, b.lastPos.z }, 13, 0.42f * Swell(left));
        } else if (b.over >= 0.f && b.over < 1.f) {
            continue;                                  // v103: it only takes its place: nothing to answer yet
        } else if (b.t < 0.50f && !(BirdCued(b) && StarSize() > 0.f)) {
            mark({ b.lastPos.x, b.lastPos.y + 0.95f, b.lastPos.z }, 13, 0.36f);
        }
    }
    for (int i = 0; i < g_threatCount; ++i) {
        bool red = false;
        for (const Tell& m : g_tells) red = red || (std::fabs(m.at.x - g_threats[i].at.x) < 0.5f && std::fabs(m.at.z - g_threats[i].at.z) < 0.5f);
        if (!red) mark({ g_threats[i].at.x, g_threats[i].at.y + g_threats[i].top + 0.1f, g_threats[i].at.z }, 13, 0.40f);
    }
    std::sort(marks, marks + count, [](const MarkAt& a, const MarkAt& b) { return a.far_ < b.far_; });
    const int most = std::min(count, 3);
    std::copy_n(marks, most, out);
    return most;
}
}

// v102: the same things as in Items below, for the pictures and models of attack_fx.cpp: a whole attack each, not its pieces.
bool FromAbove() { static const bool is = [] { const char* e = std::getenv("SCIT_ATTACKS"); return e && *e == '2'; }(); return is && Preview(); }   // for the pictures
afx::View OwnView() { return FromAbove() ? afx::ViewFrom({ 0.f, 5.2f, 0.f }, 0.f, -27.f) : afx::ViewFrom(g_camEye, g_camView.yaw, g_camView.pitch); }
float FxAmount() { return CreatureFx(); }
void Attacks(std::vector<afx::Shot>& out) {
    out.clear();
    if (FromAbove()) {                                     // what the creatures of the platform game do, early and late, on the ground before him
        struct One { float x, z; int kind; float radius, age, warn, life, grow; bool hit; };
        static constexpr One kOnes[] = { { -6.5f, 13.f, 1, 1.8f, .35f, 1.2f, 5.2f, 0.f, false }, { -2.2f, 13.f, 1, 1.8f, 1.05f, 1.2f, 5.2f, 0.f, false }, { 2.2f, 13.f, 1, 1.8f, 2.6f, 1.2f, 5.2f, 0.f, false },
                                         { 7.f, 14.f, 2, 10.f, .92f, .42f, 3.f, 6.f, false }, { -5.4f, 8.f, 0, 2.3f, .95f, 1.4f, 2.35f, 0.f, false }, { -1.4f, 7.f, 4, 1.4f, 1.2f, 1.3f, 2.25f, 0.f, false },
                                         { 1.6f, 7.f, 4, 1.4f, 1.45f, 1.3f, 2.25f, 0.f, true }, { 4.2f, 8.f, 3, .75f, 1.f, 0.f, 5.f, 0.f, false } };
        for (const One& o : kOnes) if (afx::Shot s; gameplay::hazards::PictureOf({ { o.x, 0.f, o.z }, o.kind, o.radius, o.age, o.warn, o.life, o.grow, o.hit, o.kind == 2 ? 3.6f : 0.f }, s)) out.push_back(s);
        return;
    }
    if (const char* f = Preview() ? std::getenv("SCIT_FRIEND") : nullptr; f && *f == '2') {   // v125: the friend, frozen
        out.push_back({});
        out.back().is = afx::Is::Ice; out.back().at = { -1.5f, -1.5f, 4.f }; out.back().age = 2.f; out.back().k = .25f;
        return;
    }
    if (Preview() && std::getenv("SCIT_ATTACKS")) {        // for the pictures: one of every kind, in rows ahead of him
        for (int i = 0; i < int(afx::Is::Count); ++i) {
            out.push_back({});
            afx::Shot& s = out.back();
            s.is = afx::Is(i);
            s.at = { -5.5f + 2.2f * float(i % 6), i < 6 ? -1.6f : i < 12 ? .2f : 1.7f, 9.f };
            s.dir = { 3.f, -1.f, -2.f };
            s.size = s.is == afx::Is::Wave ? 1.f : s.is == afx::Is::Quills || s.is == afx::Is::Spark ? .14f : .5f;
            s.age = .6f; s.k = .6f;
        }
        return;
    }
    if (!Active() || Finished()) return;
    using afx::Is;
    const auto add = [&](Is is, V3 at, float size, float age) -> afx::Shot& {
        out.push_back({});
        afx::Shot& s = out.back();
        s.is = is; s.at = at; s.size = size; s.age = age;
        return s;
    };
    if (g_mate.here && g_mate.frozen) { afx::Shot& ice = add(Is::Ice, g_mate.at, 1.f, float(Now() - g_mateFrozenAt)); ice.k = co::TeamNow().thaw; }   // v125
    for (const WarpSeen& w : g_warpsSeen) {           // it shrinks where one leaves, grows where it arrives and shuts behind it
        const float k = std::clamp(w.t / (w.len * 0.82f), 0.f, 1.f), since = w.t - w.len * 0.82f;
        if (w.seenFrom && !w.landed && math::Len(math::Sub(w.from, w.to)) > 0.5f) add(Is::Portal, w.from, 1.25f * (1.f - 0.45f * k), w.t).k = std::min(1.f, w.t / 0.12f);
        if (!w.seenTo) continue;
        const float shut = w.landed ? std::clamp(since / 0.45f, 0.f, 1.f) : 0.f;
        add(Is::Portal, w.to, w.landed ? 1.9f * (1.f - 0.8f * shut * shut) : 0.4f + 1.5f * k, w.t).k = w.landed ? 1.f - shut : std::min(1.f, w.t / 0.12f);
    }
    const auto marked = [&](V3 at, bool gold, float size) { add(gold ? Is::MarkGold : Is::MarkBlue, at, size * (gold ? 0.86f : 0.92f), g_time); };
    MarkAt marks[3];
    for (int i = 0, m = MarksNow(marks); i < m; ++i) marked(marks[i].at, marks[i].kind == 14, marks[i].size);
    if (g_demoTellsLeft > 0.f) for (const Tell& m : g_demoTells) marked(m.at, m.red, (m.red ? 0.42f : 0.46f) * Swell(g_demoTellsLeft - 1.f));
    for (const Bird& b : g_birds) {
        if (b.up >= 0.f || (b.over >= 0.f && b.over < 1.f)) continue;
        const float gy = b.hasGround ? b.groundY : b.to.y - 1.5f;
        const V3 way = math::Sub(b.to, b.lastPos);
        if (b.warn >= 0.f && b.warn < 1.f) {
            add(Is::Rime, { b.to.x, gy, b.to.z }, 0.95f + 0.35f * (1.f - b.warn), g_time).k = b.warn;
            add(Is::RavenShade, { b.to.x, gy, b.to.z }, 0.50f + 0.65f * b.warn, g_time).dir = way;
        } else if (b.t < 0.62f) {
            const float k = std::clamp(b.t / 0.5f, 0.f, 1.f);
            if (b.t < 0.48f) {
                afx::Shot& s = add(Is::Rime, { b.to.x, gy, b.to.z }, 1.05f - 0.25f * k, g_time);
                s.k = k; s.minor = true;              // (its ring has grown: it is on its way down)
            }
            add(Is::RavenShade, { b.lastPos.x, gy, b.lastPos.z }, 0.65f + 0.95f * k, g_time).dir = way;
            if (BirdCued(b)) {
                afx::Shot& s = add(Is::Beak, b.lastPos, 1.f, g_time);
                s.dir = math::Len(way) > 0.3f ? way : math::Ahead(g_camView);
                s.cued = true;
            }
        }
    }
    for (const Thrown& p : g_thrown) {
        if (!p.seen) continue;
        afx::Shot& s = add(p.back ? Is::Ball : p.quill ? Is::Quills : p.kind == 2 ? Is::Coal : p.kind == 6 ? Is::Roll : Is::Ball, p.pos, p.radius, p.age);
        s.dir = p.vel;
        s.back = p.back;
        s.red = p.kind == 1;
        s.cued = p.cued && !p.back;
        s.floor = p.floor && !p.back && p.pos.y - p.floorY < 10.f;
        s.floorY = p.floorY;
        s.fall = p.grav;
        s.seed = p.volley * 3 + int(std::fabs(p.vel.x) * 7.f);
        s.path = p.path.data();
        s.paths = p.paths;
    }
    for (const Zone& z : g_zones) {
        if (!z.seen) continue;
        const bool ice = z.kind == 0 || z.kind == 4;
        if (ice && z.hit) {                           // v103: they have landed
            const float since = z.age - z.warn;
            if (since < 0.f || since > kShatterTime) continue;
            afx::Shot& s = add(Is::Shatter, z.at, z.radius, since);
            s.k = since / kShatterTime;
            s.minor = z.kind == 4;
            s.spin = z.tick;                          // how high up he struck them apart
            s.ground = z.ground;
            continue;
        }
        afx::Shot& s = add(ice ? Is::Icicles : z.kind == 1 ? Is::Fire : z.kind == 2 ? Is::Wave : Is::Patch, z.at, z.kind == 2 ? z.grow * z.age : z.radius, z.age);
        s.ground = z.ground;
        s.cued = z.cued && !z.hit;
        if (ice) { s.k = std::clamp(z.age / z.warn, 0.f, 1.f); s.minor = z.kind == 4; }
        else if (z.kind == 2) { s.k = s.size / std::max(0.1f, z.radius); s.here = z.here; s.minor = z.radius < 8.f; }
        else s.k = std::max(0.f, z.life - z.age);     // how long it still is there
        s.seed = int(std::fabs(z.at.x * 13.f + z.at.z * 7.f));
    }
    for (const Splatter& p : g_splats) {
        const float t = g_time + 1.f - p.born;
        if (p.born <= 0.f || t < 0.f || t >= kSplatTime) continue;
        afx::Shot& s = add(Is::Splat, p.at, p.size, t);
        s.dir = p.off; s.k = t / kSplatTime; s.minor = p.minor; s.seed = p.seed;
    }
    // v104: his own shots and moves.
    const auto& cfg = core::PluginMain::Instance().GetConfig();
    if (cfg.blizzard_bullet_holes) for (const Hud::Mark& m : g_marks) {
        if (m.age >= kMarkLife || math::Len(math::Sub(m.at, g_camEye)) > 45.f) continue;
        afx::Shot& s = add(Is::Dent, m.at, m.size, m.age);
        s.dir = m.n; s.what = m.what; s.seed = m.seed; s.k = std::clamp((kMarkLife - m.age) / 3.f, 0.f, 1.f);
        std::copy_n(m.tint, 3, s.tint);
    }
    if (const float hits = HitMuch(); hits > 0.f) for (const Impact& p : g_impacts) {
        const float t = g_time - p.born, life = p.creature ? kBitsTime : kMetTime;
        if (t < 0.f || t >= life) continue;
        afx::Shot& s = add(p.creature ? Is::Bits : Is::Met, p.at, p.size * (hits > .6f ? 1.f : hits > .3f ? .92f : .84f), t);
        s.dir = p.n; s.k = t / life; s.what = p.what; s.seed = p.seed; s.back = p.head; s.minor = p.minor; s.floorY = p.floorY; s.much = hits * p.much;
        std::copy_n(p.tint, 3, s.tint);
    }
    if (cfg.blizzard_traces >= 2) for (const Tracer& t : g_tracers) {
        if (t.age > .8f) continue;
        afx::Shot& s = add(Is::Trail, t.from, 1.f, t.age);
        s.dir = t.to; s.what = int(t.gun); s.seed = t.seed; s.much = Fx();
    }
    if (const vm::Look look = WeaponLook(); look.worldFlash && look.flash > 0.f) {
        for (const Fired& f : g_fired) {               // what hangs in the air after a shot: it goes a little with him
            const float t = g_time - f.born;
            if (t < 0.f || t >= kFlashTime) continue;
            afx::Shot& s = add(Is::Flash, math::Add(f.at, math::Mul(f.along, .85f * t)), 1.f, t);
            s.dir = f.way; s.what = int(f.gun); s.k = look.flash; s.seed = f.seed; s.minor = true; s.spin = float(f.seed % 9) * 41.f;
        }
        const Fired& f = g_fired[(g_nextFired + 5) % 6];
        if (const float t = g_time - f.born; t >= 0.f && t < .12f && f.gun == g_gun) {   // the fire itself stays at the muzzle
            float mz[3];
            vm::Muzzle(g_gun, WeaponAnim(), look, mz);
            afx::Shot& s = add(Is::Flash, MuzzlePlace(g_camEye, g_camView, mz, look.fovY), 1.f, t);
            s.dir = math::Ahead(g_camView); s.what = int(f.gun); s.k = look.flash; s.seed = f.seed; s.spin = float(f.seed % 9) * 41.f;
        }
    }
    for (const Furrow& w : g_furrows) {
        const float t = g_time - w.born;
        if (t < 0.f || t >= kFurrowTime) continue;
        afx::Shot& s = add(Is::Skid, w.at, 1.f, t);
        s.dir = w.way; s.k = t / kFurrowTime; s.what = w.what; s.seed = w.seed; s.much = Fx();
        std::copy_n(w.tint, 3, s.tint);
    }
    if (const float t = g_time - g_clash.born; t >= 0.f && t < kClashTime && HitFxScale() > 0.f) {
        afx::Shot& s = add(Is::Clash, g_clash.at, g_clash.grade ? .30f : .20f, t);
        s.k = t / kClashTime; s.what = g_clash.grade; s.seed = int(g_parries) & 63; s.much = HitMuch();
    }
    {
        const vm::Anim a = WeaponAnim();
        const bool dash = a.dash > .02f, slide = math::Sliding(g_moves);
        if (dash || slide) {
            const V2 way = dash ? g_dashWay : g_moves.slideDir;
            afx::Shot& s = add(Is::Speed, g_camEye, 1.f, g_time);
            s.dir = { way.x, 0.f, way.z }; s.k = (dash ? a.dash : .45f * a.slide) * (Fx() >= 1.f ? 1.f : .8f); s.much = Fx(); s.seed = int(g_dashAt * 7.0) & 63;
        }
    }
    if (const float star = StarSize(); star != 1.f) for (afx::Shot& s : out) s.star = star;
    for (int i = 0; i < int(std::size(g_flakes)); ++i) {
        const Flake& f = g_flakes[i];
        const float t = g_time - f.born;
        if (t < 0.f || t >= f.life) continue;
        V3 pos = math::Add(f.origin, math::Mul(f.velocity, t));
        pos.y -= 0.5f * f.gravity * t * t;
        const float k = t / f.life, flutter = f.curl * std::sin(k * 9.f) * k;
        pos.x -= f.velocity.z * flutter;
        pos.z += f.velocity.x * flutter;
        afx::Shot& s = add(f.kind == 19 ? Is::Spark : f.kind == 21 ? Is::Crystal : f.kind == 22 ? Is::Feather : Is::Snow, pos, f.size, t);
        s.k = k;
        s.seed = i;
        s.spin = f.velocity.x * 70.f + flutter * 240.f;
    }
}
int Items(Item* out, int most) {
    int n = 0;
    // Synthetic D3D scene. Follow a shot for 230 ms, then show the burst.
    if(Preview() && most>0 && std::getenv("SCIT_LAUNCH_MS") && math::Def(CurrentGun()).flies) {
        const auto gun=CurrentGun();
        const auto flight=enemy::FlightOf(gun);
        const float age=WeaponAnim().shot, t=std::min(.23f,age);
        if(age>=.23f+vm::kLauncherBlastTime) return 0;
        const float vy=flight.lift*flight.speed;
        const V3 pos{0,vy*t-.5f*flight.gravity*t*t,.5f+flight.speed*t};
        out[0]={pos,math::Gun::Count,math::Ammo::None,age<.23f?t:age-.23f,0,0,{}};
        const auto look=WeaponLook();
        float mz[3];
        vm::Muzzle(gun,{},look,mz);
        const float lens=std::tan(35.f*math::kDeg)/std::tan(.5f*look.fovY*math::kDeg);
        out[0].launcher={gun,{0,vy-flight.gravity*t,flight.speed},{mz[0]*lens,mz[1]*lens,mz[2]-.5f},
                         flight.gravity,age<.23f?0.f:math::Def(gun).blast};
        return 1;
    }
    if (Preview() && std::getenv("SCIT_FX") && most >= 10) {    // for the pictures: every thing of a fight in two rows
        static constexpr float kSizes[10] = { 0.22f, 0.14f, 0.36f, 1.0f, 1.0f, 0.75f, 0.55f, 0.4f, 1.f, 0.4f };
        for (int i = 0; i < 10; ++i) {
            out[i] = { { -3.2f + 1.6f * float(i % 5), i < 5 ? 0.4f : -1.3f, 6.f }, math::Gun::Count, math::Ammo::None, 0.7f, 0.f, 0.f, {} };
            out[i].fx = i + 1;
            out[i].size = kSizes[i];
        }
        return 10;
    }
    if (Preview() && std::getenv("SCIT_ITEMS") && most >= 3) {   // for the pictures: a weapon and two boxes lying ahead
        out[0] = { { -1.6f, -0.9f, 9.f }, math::Gun::Smg, math::Ammo::None, 1.3f, 0.f, 0.f, {} };
        out[1] = { { 0.9f, -1.0f, 5.f }, math::Gun::Count, math::Ammo::Pellets, 0.4f, 0.f, 0.f, {} };
        out[2] = { { 4.f, -1.2f, 22.f }, math::Gun::Rifle, math::Ammo::None, 2.2f, 0.f, 0.f, {} };
        return 3;
    }
    if (const Friend f = Preview() ? GetFriend() : Friend{}; f.show && !f.frozen && most > 0) {
        out[0] = { f.grip, f.gun, math::Ammo::None, 0.f, 0.f, 0.f, {} };
        out[0].held = true; out[0].face = f.yaw;
        return 1;
    }
    if (!Active() || Finished()) return 0;
    const V3 r = math::Right(g_camView), u = math::Up(g_camView), a = math::Ahead(g_camView);
    const auto put = [&](V3 at, math::Gun gun, math::Ammo kind, float age) {
        if (n >= most) return;
        const V3 d = math::Sub(at, g_camEye);
        const float z = math::Dot(d, a);
        if (z < 0.3f || z > 90.f) return;
        out[n++] = { { math::Dot(d, r), math::Dot(d, u), z }, gun, kind, age, g_camView.yaw, g_camView.pitch, at };
    };
    // Reserve room for live rounds before optional scenery and sparks.
    const auto launch=[&](V3 pos,float age,const vm::LauncherFx& shot) {
        const int was=n;
        put(pos,math::Gun::Count,math::Ammo::None,age);
        if(n>was) out[was].launcher=shot;
    };
    if(!g_flat) {
        const bool trails = core::PluginMain::Instance().GetConfig().blizzard_traces >= 1;
        for(const Shot& s:g_flying)
            if(s.seen) launch(s.pos,s.age,{s.gun,s.vel,s.offset,enemy::FlightOf(s.gun).gravity,0.f,trails});
        for(const Blast& b:g_blasts)
            if(b.gun!=math::Gun::Count && b.age<vm::kLauncherBlastTime && b.seen)
                launch(b.at,b.age,{b.gun,{},{},0,b.reach,false});
    }
    if (const Friend f = GetFriend(); f.show && f.holds && f.gun != math::Gun::Count && n < most) {   // v125: what the friend holds
        const int was = n;
        put(f.grip, f.gun, math::Ammo::None, g_time);
        if (n > was) { out[was].held = true; out[was].face = f.yaw; }
    }
    if (g_pick.on && !g_pick.taken && g_pick.seen) put(g_pick.at, g_pick.gun, math::Ammo::None, g_time);
    for (const Box& b : g_boxes)
        if (b.seen && (b.age < kBoxLife - 5.f || std::fmod(b.age, 0.4f) < 0.25f)) put(b.at, math::Gun::Count, b.kind, b.age);   // it blinks before it goes
    // v72: what flies and what lies or runs on the ground, as things in the world.
    const auto fx = [&](V3 at, int kind, float size, float age, float turn = 0.f, const float* ground=nullptr) {
        const int was = n;
        put(at, math::Gun::Count, math::Ammo::None, age);
        if (n > was) { out[was].fx = kind; out[was].size = size; out[was].turn = turn; out[was].ground=ground; }
    };
    // v78: the weak spots, through the scope: a small gold glint that grows a little with the distance.
    if (ZoomNow() > 0)
        for (const V3& g : g_glints) fx(g, 17, std::clamp(0.07f + 0.004f * math::Len(math::Sub(g, g_camEye)), 0.07f, 0.3f), g_time);
    if (afx::Ready()) return n;   // v102: what follows is drawn anew (Attacks); these are for when the game's pictures can't be read
    // v77: a warp. Where it leaves: the column of snow thins and lifts over the warning. Where it comes out: a ring on
    // the ground closes first, then the column rises out of it.
    for (const WarpSeen& w : g_warpsSeen) {
        const float k = std::clamp(w.t / (w.len * 0.82f), 0.f, 1.f), since = w.t - w.len * 0.82f;
        if (w.seenFrom && !w.landed && math::Len(math::Sub(w.from, w.to)) > 0.5f) {
            fx({ w.from.x, w.from.y + 0.05f, w.from.z }, 11, 0.9f * (1.f - 0.5f * k), w.t);
            fx({ w.from.x, w.from.y + 1.3f * k, w.from.z }, 12, 0.9f * (1.f - 0.65f * k), w.t);
        }
        if (w.seenTo) {
            if (!w.landed) fx({ w.to.x, w.to.y + 0.05f, w.to.z }, 11, 0.4f + 1.5f * k, w.t);   // v78: the frost star grows
            else {
                const float s = std::clamp(since / 0.45f, 0.f, 1.f);
                fx({ w.to.x, w.to.y + 0.05f, w.to.z }, 11, 1.9f * (1.f - .98f*s), w.t);
                if (s < 1.f) fx({ w.to.x, w.to.y + 0.9f * s, w.to.z }, 12, 0.5f + 0.9f * std::sin(s * 3.14159f), w.t);
            }
        }
    }
    // v77: over those about to act. Blue: what they do can be met with the parry. Red: get out of its way.
    // v78: a third larger, and each swells once in the last quarter second before it happens.
    MarkAt marks[3];
    for (int i = 0, m = MarksNow(marks); i < m; ++i) fx(marks[i].at, marks[i].kind, marks[i].size, g_time);
    // Ground target rings, shadows, and parry glint stars for diving ravens.
    for (const Bird& b : g_birds) {
        if (b.up >= 0.f || (b.over >= 0.f && b.over < 1.f)) continue;
        const float gy = b.hasGround ? b.groundY : b.to.y - 1.5f;
        if (b.warn >= 0.f && b.warn < 1.f) {
            fx({ b.to.x, gy + 0.05f, b.to.z }, 16, 0.95f + 0.35f * (1.f - b.warn), g_time, b.warn);
            fx({ b.to.x, gy + 0.06f, b.to.z }, 15, 0.45f + 0.55f * b.warn, g_time);
        } else if (b.t < 0.62f) {
            const float k = std::clamp(b.t / 0.5f, 0.f, 1.f);
            fx({ b.lastPos.x, gy + 0.05f, b.lastPos.z }, 15, 0.55f + 0.95f * k, g_time);
            if (b.t < 0.48f) fx({ b.to.x, gy + 0.04f, b.to.z }, 16, 1.05f - 0.25f * k, g_time, k);
            if (b.t >= 0.12f && b.t <= 0.56f && math::Len(math::Sub(b.lastPos, g_camEye)) < 6.5f)
                fx(b.lastPos, 19, 0.85f, g_time * 3.f);
        }
    }
    if (g_demoTellsLeft > 0.f) for (const Tell& m : g_demoTells) fx(m.at, m.red ? 14 : 13, (m.red ? 0.42f : 0.46f) * Swell(g_demoTellsLeft - 1.f), g_time);
    for (const Thrown& p : g_thrown) {
        if (!p.seen) continue;
        fx(p.pos, p.back ? 10 : p.kind == 1 ? 2 : p.kind == 2 ? 3 : p.kind == 6 ? 4 : 1, p.radius, p.age);
        // v83: its shadow on the ground under it, larger as it comes down; and while its moment lasts (the sound was
        // rung) a gold star on it: now.
        if (!p.back && p.floor && p.pos.y - p.floorY < 10.f) fx({ p.pos.x, p.floorY + 0.05f, p.pos.z }, 15, p.radius * (1.2f + 1.6f * std::clamp(1.f - (p.pos.y - p.floorY) / 6.f, 0.f, 1.f)), p.age);
        if (!p.back && p.cued) fx(p.pos, 19, p.radius * 2.2f + 0.25f, p.age * 3.f);
    }
    for (const Zone& z : g_zones) {
        if (!z.seen) continue;
        const auto around = [&](float radius, int count, float turn, int kind, float size, float lift) {
            for (int k = 0; k < count; ++k) {
                const float a = turn + float(k) * 6.2832f / float(count);
                float slope = 0.f;
                if (kind == 7 && !math::FloorOffset(z.ground, a, radius, slope)) continue;
                fx({ z.at.x + std::cos(a) * radius, z.at.y + lift + slope, z.at.z + std::sin(a) * radius }, kind, size, z.age + float(k));
            }
        };
        switch (z.kind) {
        case 0: case 4: {
            if (z.hit) break;
            const float k = std::clamp(z.age / z.warn, 0.f, 1.f);
            fx({ z.at.x, z.at.y + 0.04f, z.at.z }, 16, z.radius, z.age, k, z.ground);
            fx({ z.at.x, z.at.y + 0.06f, z.at.z }, 15, z.radius * (0.15f + 0.8f * k), z.age);   // and its shadow, growing as it falls
            fx({ z.at.x, z.at.y + 16.f * (1.f - k) * (1.f - k) + 0.9f, z.at.z }, 5, z.kind == 0 ? 1.f : 0.7f, z.age);
            if (z.cued) fx({ z.at.x, z.at.y + 16.f * (1.f - k) * (1.f - k) + 1.0f, z.at.z }, 19, 0.7f, z.age * 3.f);   // v83: now
            if (z.kind == 0) around(z.radius * 0.5f, 3, 1.f, 5, 0.7f, 16.f * (1.f - k) * (1.f - k) + 0.7f);
            break;
        }
        case 1:
            fx({ z.at.x, z.at.y + 0.04f, z.at.z }, 18, z.radius, z.age, 0, z.ground);                       // v78: coals round a scorched middle
            if (Fx()>.3f) around(z.radius * .68f, 5, .2f, 7, .42f*std::clamp((z.life-z.age)/.8f,0.f,1.f), 0.f);
            around(z.radius * .3f, 3, 1.f, 7, .58f*std::clamp((z.life-z.age)/.8f,0.f,1.f), 0.f);
            fx(z.at,7,.50f*std::clamp((z.life-z.age)/.8f,0.f,1.f),z.age);
            break;
        case 2: {                                    // v77: a low wave: ridges side by side, each along the ring
            const float r = z.grow * z.age;
            const int count = std::clamp(int(r * 6.2832f / 1.5f) + 1, 6, 40);
            const float piece = std::clamp(r * 6.2832f / float(count) / 2.0f, 0.35f, 1.0f);   // v79: it thins as it runs out
            for (int k = 0; k < count; ++k) {
                const float a = float(k) * 6.2832f / float(count);
                fx({ z.at.x + std::cos(a) * r, z.at.y + 0.05f, z.at.z + std::sin(a) * r }, 8, piece, z.age, -a / math::kDeg);
            }
            if (z.cued && !z.hit) {   // v83: now: a gold star on the wave where it comes at him
                const V3 d{ g_camEye.x - z.at.x, 0.f, g_camEye.z - z.at.z };
                const float l = std::max(0.1f, std::sqrt(d.x * d.x + d.z * d.z));
                fx({ z.at.x + d.x / l * r, z.at.y + 0.75f, z.at.z + d.z / l * r }, 19, 0.6f, z.age * 3.f);
            }
            break;
        }
        default:
            fx(z.at, 6, z.radius, z.age);
            fx({ z.at.x, z.at.y + 0.04f, z.at.z }, 23, z.radius, z.age, 0, z.ground);                       // v77: and how near is too near
            break;
        }
    }
    // Cosmetic pieces use only slots left over after warnings and gameplay objects.
    const float density = Fx();
    // Wisps at the boundary of a hazard never displace a gameplay cue.
    if (density > .3f) for (const Zone& z : g_zones) {
        if (!z.seen || n>=most || z.kind>4 || z.kind==3) continue;
        const bool falling = z.kind==0 || z.kind==4;
        if (falling && z.hit) continue;
        const float radius = z.kind==2 ? z.grow*z.age : z.radius;
        const int count = density>.8f ? 8 : 4;
        for (int j=0; j<count; ++j) {
            const float phase = std::fmod(z.age*1.65f+.382f*float(j),1.f);
            const float angle = float(j)*6.283185f/float(count)+z.age*.7f;
            const float y = falling ? 1.f-phase : phase;
            const float size = .105f*std::sin(phase*3.14159f);
            float slope=0.f;
            if (z.kind!=2 && !math::FloorOffset(z.ground,angle,radius,slope)) continue;
            if (size>.01f) fx({z.at.x+radius*std::cos(angle),z.at.y+slope+.1f+y*.65f,z.at.z+radius*std::sin(angle)},
                              falling ? 21 : z.kind==1 ? 19 : 20,size,z.age,angle*57.f);
        }
    }
    for (const auto& f : g_flakes) {
        const float t = g_time-f.born;
        if (t<0 || t>=f.life || n>=most) continue;
        V3 pos = math::Add(f.origin,math::Mul(f.velocity,t));
        pos.y -= .5f*f.gravity*t*t;
        const float k = t/f.life;
        const float flutter=f.curl*std::sin(k*9.f)*k;
        pos.x-=f.velocity.z*flutter;
        pos.z+=f.velocity.x*flutter;
        const float spin=f.velocity.x*70.f+flutter*240.f;
        fx(pos,f.kind,f.size*(1.f-k*k),t,spin);
        if(f.kind==19 && k<.38f && density>.8f && n<most){
            const V3 tail=math::Sub(pos,math::Mul(f.velocity,.045f*k/.38f));
            fx(tail,20,f.size*.48f*(1.f-k/.38f),t,spin);
        }
    }
    for (const Thrown& p : g_thrown) {
        if (!p.seen || density < .3f || n>=most) continue;
        for (int i=1; i<=int(6.f*density); ++i) {
            const float lag = float(i)*.018f;
            if (lag>p.age) break;
            V3 pos = math::Sub(p.pos,math::Mul(p.vel,lag));
            pos.y -= .5f*p.grav*lag*lag;
            fx(pos,p.back || p.kind==1 || p.kind==2 ? 19 : 20,p.radius*.48f/(1.f+.55f*float(i)),p.age-lag);
        }
    }
    return n;
}

} // namespace scit::shooter
