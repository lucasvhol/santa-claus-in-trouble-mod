#include "random/own_pieces.hpp"
#include "gameplay/snow_fx.hpp"
#include "gameplay/moves.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/camera_control.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/exp_math.hpp"
#include "game/scene_ray.hpp"
#include "anim/anim_data.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/bells.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/creature_brain.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/ride.hpp"
#include "gameplay/strafe.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/lock_math.hpp"
#include "gameplay/collectibles.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/lock_on.hpp"
#include "gameplay/ledge.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/team.hpp"
#include "menu/native_menu.hpp"
#include "rendering/foot_fit.hpp"

#include <Xinput.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cmath>
#include <cstring>
#include <vector>

namespace scit::gameplay::moves {
namespace {

using diagnostics::LogLevel;

constexpr float kDeg = 0.017453292f;
constexpr float kDashSpeedMul = 2.2f;     // x the live run speed (MMX: dash about 2.3x the walk)
constexpr float kDashMaxTime = 0.50f;     // held
constexpr float kDashMinTime = 0.12f;     // a tap
constexpr float kAirDashTime = 0.32f;
constexpr float kDashCooldown = 0.10f;
constexpr double kFinderShowSec = 6.0;
constexpr float kStompGrace = 0.5f;

const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

void Log(LogLevel lv, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(lv, "moves", "%s", buf);
}

bool GameFocused() {
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}
bool KeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

// Santa can act: a level is being played, nothing on top, alive.
bool Playing() {
    if (!game::InLevel() || game::Paused() || menu::IsOpen()) return false;
    uint8_t* pl = game::Player();
    float death = -1.f;
    return pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
}

float AirTime() {
    uint8_t* pl = game::Player();
    float a = 0.f;
    return pl && game::ReadF(pl + game::kPlayerAirTime, a) ? a : 0.f;
}

// Santa's forward on the ground plane: the game moves him along row 2 of RotY(-yaw) (0x42841E, 0x4885C0),
// which is (sin yaw, cos yaw) with yaw in degrees.
bool Facing(float& x, float& z) {
    uint8_t* pl = game::Player();
    float yaw = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerYaw, yaw) || !std::isfinite(yaw)) return false;
    x = std::sin(yaw * kDeg);
    z = std::cos(yaw * kDeg);
    return true;
}

// v45: the way he runs; the same as where he faces but for the sidestep.
bool Running(float& x, float& z) {
    float fx = 0.f, fz = 1.f;
    if (!Facing(fx, fz)) return false;
    const float a = strafe::Active() ? strafe::Travel() * kDeg : 0.f, s = std::sin(a), c = std::cos(a);
    x = fx * c + fz * s;   // his right is (cos yaw, -sin yaw)
    z = fz * c - fx * s;
    return true;
}

// ---- input (game thread) -------------------------------------------------------------------------------
std::atomic<WORD> g_pad{ 0 };
XINPUT_GAMEPAD g_padState{};

bool g_dashHeldPrev = false, g_finderHeldPrev = false;
bool g_jumpHeld = false;
bool g_forwardHeld = false;

// v21: the same in every mode. Adv...: the forms first made for the Adventure mode (short dash + sprint, all the ledge
// moves, the three wide swings).
core::ActiveMoves Active() {
    auto m = core::ResolveMoves(Cfg());
    if (core::Nightmare(Cfg()) && !coop::Active()) {   // v38: the mode brings the sack and the dash
        m.sack = std::max(m.sack, 1);
        if (!m.dash) m.dash = 1;
        m.experimental = true;
    }
    return m;
}
float ParryWindow() { return core::Nightmare(Cfg()) ? brain::kParryTight : brain::kParryWindow; }
bool AdvDash() { return Active().dash == 1; }
bool AdvLedge() { return Active().ledge == 2; }
bool AdvSack() { return Active().sack == 2; }

double g_jumpPressAt = -1.0;
// ---- dash state ----------------------------------------------------------------------------------------
enum class DashState { None, Ground, Air };
DashState g_dash = DashState::None;
adv::DashFloor g_dashFloor;
float g_dashTime = 0.f;          // s since the dash started (physics time)
float g_dashLimit = 0.f;
bool g_dashHop = false;          // v23: this dash started with a jump
int g_dashClip = -1;             // ... or glides: its clip
double g_dashAt = 0.0;
bool g_dashReleased = false;
bool g_dashJump = false;         // dash speed carried in the air until landing
bool g_airDashUsed = false;
float g_cooldown = 0.f;
bool g_wasAirborne = false;
bool g_forceForward = false;
adv::Sprint g_sprint;            // v19.1 Adventure: the dash button held
bool g_dashButton = false;
uint32_t g_dashes = 0;
double g_diveEnd = -1.0;         // v44: the dash in the air ended here; its clip plays on into the fall

void EndDash(const char* why) {
    if (g_dash == DashState::None) return;
    if (g_dashes <= 20) Log(LogLevel::Info, "dash end (%s) after %.2f s%s", why, double(g_dashTime), Now() - g_jumpPressAt < 0.3 && g_jumpPressAt >= 0.0 ? ", jump pressed" : "");
    // Cut short (a wall at once), the pose isn't built up yet: then the fall takes over by itself.
    g_diveEnd = g_dash == DashState::Air && g_dashTime > 0.6f * g_dashLimit ? Now() : -1.0;
    g_dash = DashState::None;
    g_cooldown = core::Nightmare(Cfg()) && !coop::Active() ? adv::kDashWaitNightmare : AdvDash() ? adv::kDashWait : kDashCooldown;
}

void ResetDash() {
    g_dash = DashState::None;
    g_diveEnd = -1.0;
    g_dashJump = false;
    g_airDashUsed = false;
    g_cooldown = 0.f;
    g_forceForward = false;
    g_sprint = {};
}

// ---- experimental moves (Experimental page) --------------------------------------------------------------
// One owner per physics step: Hang / Climb > Pound > Dash / air dash > wall kick > wall run > slide; then the soft
// effects (hop / long-jump carry, wall slide, glide, low gravity) only touch what no owner holds.
enum class Exp { None, WallKick, PoundHover, PoundSlam, Hang, Climb, WallRun, Slide, Catch };
Exp g_exp = Exp::None;
float g_expTime = 0.f;
double g_stateAt = 0.0;          // when the current state started (animation phase, serial)
// v7: ledge grab / climb
float g_ledgeTop = 0.f, g_hangY = 0.f, g_toWallX = 0.f, g_toWallZ = 1.f;
float g_climbUp = 0.45f, g_climbFwd = 0.2f, g_climbStartY = 0.f, g_lastClimbY = 0.f;
int g_climbStuck = 0;
double g_ledgeCooldownUntil = 0.0;
// v19.1: hanging that waits for the stick; Adventure: along the edge, up low blocks, catching an edge, leaping off.
exp::HangRule g_hang;
exp::Push g_push;
bool g_climbLow = false, g_hangRoom = true, g_sideBlocked = false;
int g_shimmyWay = 0;
float g_shimmy = 0.f;            // m along the edge (the clip's phase)
double g_leapAt = -1.0;
game::Vec3 g_catchFrom{}, g_catchTo{};
float g_catchYaw = 0.f;
uint32_t g_rayStep = 0;
// v7: wall run
float g_runNX = 0.f, g_runNZ = 0.f, g_runTX = 0.f, g_runTZ = 0.f, g_runSpeed = 0.f;
double g_wallRunCooldownUntil = 0.0;
float g_ranNX = 0.f, g_ranNZ = 0.f;   // v120: the wall he ran along since the ground
int g_runSide = 0;
exp::WallHold g_wallHold;             // v120
bool g_wallHigh = false;
double g_faceUntil = -1.0;            // he keeps turned away after a kick
float g_faceYaw = 0.f;
double g_climbedAt = -1.0;
// v7: belly slide and its long jump
float g_slideDirX = 0.f, g_slideDirZ = 1.f, g_slideSpeed = 0.f, g_slopeAccel = 0.f;
bool g_slideHeld = false;
double g_slideEndAt = -1.0;
bool g_longJump = false;
float g_longSpeed = 0.f;
double g_longAt = 0.0, g_kickAnimAt = -1.0;
float g_kickX = 0.f, g_kickZ = 0.f;
double g_wallAt = -1.0;          // last wall contact in the air
float g_wallNX = 0.f, g_wallNZ = 0.f;
int g_wallJumps = 0;
double g_landAt = -1.0;
float g_landSpeed = 0.f, g_lastAirSpeed = 0.f, g_hopSpeed = 0.f;
bool g_hopActive = false;
int g_hopChain = 0;
bool g_prevGround = true;
float g_groundSpeed = 0.f;      // v19: m/s Santa is moved at, boards not counted
double g_poundLandAt = -1.0;
bool g_jumpHeldPrev = false, g_poundHeldPrev = false;
uint32_t g_expLogs = 0;
constexpr float kKickOut = 5.0f;           // m/s away from the wall
constexpr float kKickTime = 0.30f;         // s the kick owns the horizontal motion
constexpr float kWallSlide = 2.5f;         // m/s max fall against a wall
constexpr float kGlideFall = 1.8f;
constexpr float kPoundHover = 0.15f, kPoundSpeed = 20.f;
constexpr float kGravity = 9.2f;           // global.txt
constexpr float kWallRunTime = 0.8f;
constexpr float kSlideTime = 0.5f;

void SetExp(Exp e) {
    g_exp = e;
    g_expTime = 0.f;
    g_stateAt = Now();
}

bool ExpOn() { return Active().experimental; }
// v8: Creature Slayer / Hunt + Slay make the sack attack and bounce kills rules of the mode.
bool SlayerMode() { const int m = Cfg().game_mode; return m == 1 || m == 2; }
bool SackOn() { return SlayerMode() || Active().sack; }
bool StompOn() { const auto& c = Cfg(); return SlayerMode() || adventure::On() || (c.gameplay_enabled && c.stomp_kills); }

// ---- v8 sack attack: X / F. Ground: swipe (a second one chains), air: a spin. ----
int g_atk = 0;                 // 0 none, 1 swipe, 2 second swipe, 3 spin, 4 (v17.1 Adventure) the combo's wide last swing
std::vector<uint8_t*> g_swingHit;   // v17.1: the creatures this swing has hit (they can take more than one)
// v17.1 Adventure: pushed back by a hit, and the step a swing takes toward its creature.
float g_knockLeft = 0.f, g_knockX = 0.f, g_knockZ = 0.f;
float g_lungeLeft = 0.f, g_lungeX = 0.f, g_lungeZ = 0.f;
adv::Knock g_knock = adv::KnockOf(0, false);   // v37
double g_knockSafeUntil = 0.0;                 // v37, outside Adventure
// v17.2 lock-on (Adventure): dodges (1 hop left, 2 hop right, 3 backflip), guard, walking around the creature.
int g_dodge = 0, g_dodgeReq = 0;
double g_dodgeAt = -1.0, g_knockAt = -1.0;
float g_dodgeT = 0.f, g_dodgeLen = 0.4f, g_dodgeVy = 0.f, g_dodgeVX = 0.f, g_dodgeVZ = 0.f;
bool g_guard = false;
float g_circle = 0.f, g_sideSpeed = 0.f, g_sideAngle = 0.f;
float g_dashX = 0.f, g_dashZ = 0.f;   // a dash while locked goes where the stick points ((0, 0): his facing)
// The jump attack (g_atk 5): a dive at the creature, the hit comes with the landing.
bool g_diveLanded = false;
double g_diveLandAt = 0.0;
constexpr float kDiveSpeed = 8.f, kDiveFall = 7.f, kDiveMax = 1.0f, kDiveLand = 0.25f;
double g_atkAt = -1.0;
float g_atkLen = 0.35f;
bool g_atkQueued = false, g_atkHeldPrev = false, g_spinUsed = false;
uint32_t g_atkLogs = 0;
constexpr float kSwipeLen = 0.35f, kSpinLen = 0.45f;
// v19.3: when this swing first hit something, the creature it is aimed at, and the one being pushed back.
double g_hitAt = -1.0;
uint8_t* g_aimElem = nullptr;
uint8_t* g_pushElem = nullptr;
float g_pushX = 0.f, g_pushZ = 0.f, g_pushLeft = 0.f;
double g_pushAt = 0.0;
double SwingTime() { return adv::SwingTime(Now(), g_atkAt, g_hitAt); }
bool HitStopped() { return g_atk >= 1 && g_atk <= 4 && g_hitAt >= 0.0 && Now() - g_hitAt < adv::kHitStop; }
bool Pounding() { return g_exp == Exp::PoundHover || g_exp == Exp::PoundSlam; }
bool OnLedge() { return g_exp == Exp::Hang || g_exp == Exp::Climb || g_exp == Exp::Catch; }

void ExpLog(const char* fmt, ...) {
    if (++g_expLogs > 40) return;
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "exp", "%s", buf);
}

void ResetExp() {
    g_exp = Exp::None;
    g_longJump = false;
    g_slideEndAt = -1.0;
    g_kickAnimAt = -1.0;
    g_leapAt = -1.0;
    g_push = {};
    g_shimmyWay = 0;
    g_wallAt = -1.0;
    g_wallJumps = 0;
    g_ranNX = g_ranNZ = 0.f;
    g_wallHold.Let();
    g_faceUntil = -1.0;
    g_hopActive = false;
    g_hopChain = 0;
    g_landAt = -1.0;
    g_poundLandAt = -1.0;
}

// v17.1 fix: the sack attack is not an extra move only (the Slayer modes and Adventure bring it), so it isn't
// part of ResetExp: that one runs every input frame while Extra moves is off, and ended each swing at once.
void ResetAttack() {
    g_atk = 0;
    g_atkQueued = false;
    g_knockLeft = g_lungeLeft = 0.f;
    g_dodge = g_dodgeReq = 0;
    g_guard = false;
    g_circle = g_sideSpeed = 0.f;
}

void ResetMoves() {
    ResetDash();
    ResetExp();
    ResetAttack();
}

// v120: he turns away from a wall in a moment and stays so: the stick still points at the wall (analog_move.cpp asks FaceHeld).
void KeepFacing(float yaw) { g_faceYaw = yaw; g_faceUntil = Now() + exp::kFaceKick; }
void SetVy(float vy) {
    if (uint8_t* nx = game::NX()) game::WriteF(nx + game::kNXVelocity + 4, vy);
}
float GetVy() {
    float vy = 0.f;
    if (uint8_t* nx = game::NX()) game::ReadF(nx + game::kNXVelocity + 4, vy);
    return vy;
}

void StartDash(bool ground, bool pad) {
    g_dash = ground ? DashState::Ground : DashState::Air;
    g_dashTime = 0.f;
    g_dashFloor = {};
    g_dashLimit = ground ? kDashMaxTime : kAirDashTime;
    if (AdvDash()) g_dashLimit = adv::DashTime(game::MoveSpeed() * kDashSpeedMul);   // v19.1: always the same short way
    // v23: from the ground a hop (the game's own jump, as RB did before v19.4) or a glide. Locked on it is a dodge and stays low.
    g_dashHop = ground && Cfg().santa_dash_style == 0 && !lock::Held();
    if (g_dashHop) GameplayQol::Instance().PressJump(pad);
    else if (ground && AdvDash()) g_dashLimit = adv::GlideTime(game::MoveSpeed() * kDashSpeedMul, adv::kSprint / kDashSpeedMul);
    g_dashAt = Now();
    g_dashClip = ground ? santa_anim::kMvGlide : santa_anim::kMvDive;
    g_diveEnd = -1.0;
    g_sprint.Stop();
    g_dashReleased = false;
    g_dashX = g_dashZ = 0.f;
    if (lock::Held()) {
        float sx = 0.f, sz = 0.f;
        analog::StickWorld(sx, sz);
        const float l = std::sqrt(sx * sx + sz * sz);
        float fx = 0.f, fz = 1.f;
        if (l > 0.3f) {
            g_dashX = sx / l;
            g_dashZ = sz / l;
            if (Facing(fx, fz)) {
                const float ahead = g_dashX * fx + g_dashZ * fz, right = g_dashZ * fx - g_dashX * fz;
                const int way = ahead > 0.7f ? 0 : ahead < -0.7f ? 3 : right > 0.f ? 1 : 2;   // ahead, right, left, back: the clips' order
                g_dashClip = (ground ? santa_anim::kMvGlide : santa_anim::kMvDive) + way;
            }
        }
    }
    if (strafe::Active() && !lock::Held() && Running(g_dashX, g_dashZ)) {   // v45: sideways too
        const float a = strafe::Travel(), off = std::fabs(a);
        const int way = off < 50.f ? 0 : off > 130.f ? 3 : a > 0.f ? 1 : 2;
        g_dashClip = (ground ? santa_anim::kMvGlide : santa_anim::kMvDive) + way;
    }
    if (!ground) { g_airDashUsed = true; g_dashJump = false; }
    ++g_dashes;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        game::SpawnPresentSparkle(feet, 1);
        game::PlaySound("Player_Jump_2nd", &feet, 0.7f);
    }
    if (g_dashes <= 20)
        Log(LogLevel::Info, "%s dash at %.1f m/s", !ground ? "air" : g_dashHop ? "hop" : "ground", double(game::MoveSpeed() * kDashSpeedMul));
}

// v19.1: turned to the wall of an edge, the start of a climb, the start of hanging.
void FaceWall(const ledge::Edge& e) {
    g_toWallX = e.toX;
    g_toWallZ = e.toZ;
    g_ledgeTop = e.top;
    if (uint8_t* pl = game::Player()) game::WriteF(pl + game::kPlayerYaw, exp::YawFacing(g_toWallX, g_toWallZ));
}
void StartClimb(float feet, bool low, float up, float fwd) {
    g_climbUp = up;
    g_climbFwd = fwd;
    g_climbLow = low;
    g_climbStartY = g_lastClimbY = feet;
    g_climbStuck = 0;
    SetExp(Exp::Climb);
}
void ClimbFromHang() {
    game::Vec3 feet{};
    ExpLog("ledge: climb after %.2f s", double(g_expTime));
    StartClimb(game::GetPos(feet) ? feet.y : g_hangY, false, 0.45f, 0.2f);
}
void StartHang(bool caught) {
    g_hangY = g_ledgeTop - exp::kHangBelow;
    g_hang.Start(caught);
    g_hangRoom = true;
    g_shimmyWay = 0;
    g_shimmy = 0.f;
    SetExp(Exp::Hang);
}

// ---- gift finder ---------------------------------------------------------------------------------------
double g_finderUntil = 0.0;
bool g_finderNone = false;
uint8_t* g_finderTarget = nullptr;
FinderView g_view;

bool PresentLive(const game::Element& e) { return e.behaviour == game::kBehaviourPresent && !(e.flags & 3); }

// "Hidden" presents: the ones off the trails. Presents mostly come in lines and groups; one with no other
// present within 6 m (collected ones count: they were part of a trail) sits somewhere on its own, and those are
// the ones players miss. Cached per level (presents don't move).
struct Lonely { uint8_t* elem; bool lonely; int variant; };
std::vector<Lonely> g_lonely;
void* g_lonelyLevel = nullptr;
int g_lonelyEp = -1, g_lonelyLvl = -1;

void BuildLonely() {
    void* first = nullptr;
    int ep = 0, lvl = 0;
    if (!game::FirstElement(first)) return;
    game::SessionLevel(ep, lvl);
    if (first == g_lonelyLevel && ep == g_lonelyEp && lvl == g_lonelyLvl) return;
    g_lonelyLevel = first;
    g_lonelyEp = ep;
    g_lonelyLvl = lvl;
    g_lonely.clear();
    std::vector<game::Element> all;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourPresent && !(e.flags & 2)) all.push_back(e);
        return true;
    });
    int n = 0;
    for (const auto& e : all) {
        bool lonely = true;
        for (const auto& o : all) {
            if (o.elem == e.elem) continue;
            const float dx = o.pos.x - e.pos.x, dy = o.pos.y - e.pos.y, dz = o.pos.z - e.pos.z;
            if (dx * dx + dy * dy + dz * dz < 36.f) { lonely = false; break; }
        }
        float misc = -1.f;
        const int v = game::ReadF(e.type + game::kTypeMisc, misc) && misc >= 0.f && misc < 3.f ? int(misc) : 0;
        g_lonely.push_back({ e.elem, lonely, v });
        if (lonely) ++n;
    }
    Log(LogLevel::Info, "gift finder: %d presents, %d off the trails", int(all.size()), n);
}
const Lonely* LonelyInfo(uint8_t* elem) {
    for (const auto& l : g_lonely) if (l.elem == elem) return &l;
    return nullptr;
}

// Hidden first: a lonely present counts as 25 m nearer, the rarer present kinds a little more; Nearest: plain
// distance (height counts double: climbing is the hard part).
uint8_t* PickPresent(const game::Vec3& from, bool hiddenFirst) {
    BuildLonely();
    uint8_t* best = nullptr;
    float bestScore = 1e30f;
    game::ForEachElement([&](const game::Element& e) {
        if (!PresentLive(e)) return true;
        const float dx = e.pos.x - from.x, dy = e.pos.y - from.y, dz = e.pos.z - from.z;
        float score = std::sqrt(dx * dx + dz * dz + dy * dy * 2.f);
        if (hiddenFirst) {
            if (const Lonely* l = LonelyInfo(e.elem)) score -= (l->lonely ? 25.f : 0.f) + (l->variant == 2 ? 15.f : l->variant == 1 ? 6.f : 0.f);
        }
        if (score < bestScore) { bestScore = score; best = e.elem; }
        return true;
    });
    return best;
}

bool g_finderForShooter = false, g_finderHiddenFirst = true;   // v80: asked by Blizzard, with its own setting
void FinderPress() {
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    if (!g_finderForShooter) g_finderHiddenFirst = Cfg().gift_finder_mode == 0;
    g_finderTarget = PickPresent(feet, g_finderHiddenFirst);
    g_finderNone = g_finderTarget == nullptr;
    g_finderUntil = Now() + (g_finderNone ? 2.0 : kFinderShowSec);
    if (!g_finderNone) game::PlaySound("Present_Collected", &feet, 0.35f);
}

void FinderUpdate() {
    FinderView v;
    const double now = Now();
    const auto& c = Cfg();
    game::Vec3 feet{};
    if (g_finderForShooter && !shooter::On()) { g_finderForShooter = false; g_finderUntil = 0.0; }
    if (!(g_finderForShooter || (c.gameplay_enabled && c.gift_finder)) || now >= g_finderUntil || !Playing() || !game::GetPos(feet)) {
        if (now >= g_finderUntil) g_finderTarget = nullptr;
        g_view = v;
        return;
    }
    v.fade = float(std::fmin(1.0, std::fmin((g_finderUntil - now) / 0.4, 1.0)));
    v.garden = collectibles::Now();
    if (g_finderNone) {
        v.visible = true;
        v.none_left = true;
        g_view = v;
        return;
    }
    // The target was collected: point at the next one.
    game::Element e{};
    void* next = nullptr;
    if (!g_finderTarget || !game::ReadElement(g_finderTarget, e, next) || !PresentLive(e)) {
        g_finderTarget = PickPresent(feet, g_finderHiddenFirst);
        if (!g_finderTarget) { g_finderNone = true; g_finderUntil = now + 2.0; g_view = v; return; }
        game::ReadElement(g_finderTarget, e, next);
    }
    // Relative to the camera's view in 3D analog movement, else to Santa's facing (the camera sits behind him).
    // Forward = (sin yaw, cos yaw); turning right raises the yaw, so right = (cos yaw, -sin yaw).
    float yaw = 0.f;
    uint8_t* pl = game::Player();
    if (!(!shooter::On() && analog::CameraYaw(yaw)) && !(pl && game::ReadF(pl + game::kPlayerYaw, yaw) && ((yaw += CameraTurn()), true))) yaw = 0.f;   // v80: in Blizzard he looks where he faces
    const float fx = std::sin(yaw * kDeg), fz = std::cos(yaw * kDeg);
    const float dx = e.pos.x - feet.x, dz = e.pos.z - feet.z;
    const float fwd = dx * fx + dz * fz;
    const float right = dx * fz - dz * fx;
    v.visible = true;
    v.angle_deg = std::atan2(right, fwd) / kDeg;
    v.distance = std::sqrt(dx * dx + dz * dz);
    v.height = e.pos.y - feet.y;
    const Lonely* l = LonelyInfo(e.elem);
    v.hidden = l && l->lonely;
    v.variant = l ? l->variant : 0;
    int left = 0, total = 0;
    game::CountPresents(total, left);
    v.left = total - left;
    g_view = v;
}

// ---- PhysX capsule controller move() -------------------------------------------------------------------
struct PxVec3 { float x, y, z; };
struct PxControllerState {
    PxVec3 deltaXP;
    void* touchedShape;
    void* touchedActor;
    uint32_t touchedObstacleHandle;
    uint32_t collisionFlags;
    bool standOnAnotherCCT, standOnObstacle, isMovingUp;
};
constexpr uint32_t eCOLLISION_SIDES = 1u << 0;
constexpr uint32_t eCOLLISION_DOWN = 1u << 2;
constexpr int kSlotMove = 2, kSlotGetState = 22;

struct CollisionFlags { uint8_t bits; };
using MoveFn = CollisionFlags*(__fastcall*)(void* self, void* edx, CollisionFlags* ret, const PxVec3* disp, float minDist,
                                            float elapsedTime, const void* filters, const void* obstacles);
using GetStateFn = void(__fastcall*)(const void* self, void* edx, PxControllerState* state);

struct Hooked { void** vtbl; MoveFn orig; GetStateFn getState; };
Hooked g_hooked[2];
int g_numHooked = 0;
std::atomic<uint32_t> g_steps{ 0 };

// v9.2, v42: riding moving boards (swings, movers, rotating trunks). PhysX carries a standing controller with the board by
// the motion of a contact point it stores (Controller::move 0x56AE90 -> ride 0x56A8D0), so walking on a swing left Santa
// behind. The mod holds Santa's place on the board itself: his position in the board's frame, moved by his own walking, and
// each step he is put where that point is now. What PhysX is about to carry comes off, so it is never doubled. v9.2 took the
// last step's carry for it, but the boards move by the frame and the steps are fixed: at 144 fps one step carries two
// frames' worth and the next three, so he was pushed to and fro. v42 works it out (ride::NextCarry).
constexpr uint16_t kPxRigidDynamic = 5;               // PxConcreteType::eRIGID_DYNAMIC (dynamic and kinematic actors)
constexpr float kRideSnap = 0.15f;                    // extra downward reach on a moving board (santa-patcher's swing fix)
struct Board {
    void* actor = nullptr;
    ride::V3 local;           // where Santa should be, in the board's frame
    int logLeft = 0;
} g_board;
int g_carryRight = 0, g_carryWrong = 0;    // PhysX's carry as worked out, against the measured one
bool CarryTrusted() { return g_carryWrong < 20 || g_carryWrong < g_carryRight; }
int g_posCheck = 0;                        // controller getPosition: 0 unchecked, 1 usable, -1 not
using GetPosFn = const double*(__fastcall*)(const void* self, void* edx);
bool ControllerPos(void* self, double out[3]) {
    __try {
        void** vt = *reinterpret_cast<void***>(self);
        const double* p = reinterpret_cast<GetPosFn>(vt[4])(self, nullptr);   // PxController::getPosition (PxExtendedVec3)
        if (!p) return false;
        out[0] = p[0]; out[1] = p[1]; out[2] = p[2];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

CollisionFlags* __fastcall HookMove(void* self, void* edx, CollisionFlags* ret, const PxVec3* disp, float minDist,
                                    float elapsedTime, const void* filters, const void* obstacles) {
    void** vtbl = *reinterpret_cast<void***>(self);
    Hooked* h = nullptr;
    for (int i = 0; i < g_numHooked; ++i) if (g_hooked[i].vtbl == vtbl) h = &g_hooked[i];
    if (!h) return ret;
    if (self != game::SantaController()) return h->orig(self, edx, ret, disp, minDist, elapsedTime, filters, obstacles);
    ++g_steps;
    if (shooter::Active()) {   // v54 Blizzard: his speed over the ground is the mode's own, the rest is the game's
        PxVec3 sd = *disp;
        PxControllerState st{};
        h->getState(self, nullptr, &st);
        double p0[3] = {}, p1[3] = {};
        const bool have = ControllerPos(self, p0);
        const float sdt = elapsedTime > 0.001f && elapsedTime < 0.1f ? elapsedTime : 1.f / 60.f;
        // v58: what he stands on moves (a lift, a swing, a turning trunk): PhysX carries him with it on its own.
        uint32_t actorType = 0;
        const bool onBoard = (st.collisionFlags & eCOLLISION_DOWN) && st.touchedActor && !st.standOnAnotherCCT &&
                             game::ReadU32(static_cast<uint8_t*>(st.touchedActor) + 4, actorType) && uint16_t(actorType) == kPxRigidDynamic;
        creature_ai::Probe(self);   // v58: the creatures' eyes and their ways; without it none ever leaves its path
        shooter::StepBefore(self, &sd.x, sdt, (st.collisionFlags & eCOLLISION_DOWN) != 0);
        if (game::Vec3 at{}; coop::Active() && game::GetPos(at)) {   // v125
            const bool ground = (st.collisionFlags & eCOLLISION_DOWN) != 0;
            coop::WatchPartner(self);
            if (ground && !onBoard) pit::GroundStep(self, at);
            if (team::Down()) team::BubbleStep(at, sdt, sd.x, sd.y, sd.z);   // frozen where he is
            else team::GateStep(at, sd.x, sd.z);
        }
        if (onBoard && !(st.isMovingUp || sd.y > 0.f)) sd.y -= kRideSnap;   // keeps contact with a board that goes down
        CollisionFlags* sr = h->orig(self, edx, ret, &sd, minDist, elapsedTime, filters, obstacles);
        const bool blocked = sr && (sr->bits & eCOLLISION_SIDES) != 0;
        if (have && ControllerPos(self, p1))
            shooter::StepAfter(float(p1[0] - p0[0]), float(p1[1] - p0[1]), float(p1[2] - p0[2]), sdt, blocked, onBoard);
        return sr;
    }

    if (night::Active()) {   // v60 Long Night: his speed over the ground is the mode's own
        PxVec3 sd = *disp;
        PxControllerState st{};
        h->getState(self, nullptr, &st);
        double p0[3] = {}, p1[3] = {};
        const bool have = ControllerPos(self, p0);
        const float sdt = elapsedTime > 0.001f && elapsedTime < 0.1f ? elapsedTime : 1.f / 60.f;
        creature_ai::Probe(self);
        night::StepBefore(self, &sd.x, sdt, (st.collisionFlags & eCOLLISION_DOWN) != 0);
        CollisionFlags* sr = h->orig(self, edx, ret, &sd, minDist, elapsedTime, filters, obstacles);
        const bool blocked = sr && (sr->bits & eCOLLISION_SIDES) != 0;
        if (have && ControllerPos(self, p1)) night::StepAfter(float(p1[0] - p0[0]), float(p1[1] - p0[1]), float(p1[2] - p0[2]), sdt, blocked);
        return sr;
    }

    PxVec3 d = *disp;
    const float dt = elapsedTime > 0.001f && elapsedTime < 0.1f ? elapsedTime : 1.f / 60.f;
    // v9.2 fix: moving boards (see Board).
    ride::Frame boardPose;
    ride::Carry boardPhysx;
    void* boardActor = nullptr;
    bool board = false, boardSnap = false;
    double boardP0[3] = {};
    {
        PxControllerState st{};
        h->getState(self, nullptr, &st);
        uint32_t type = 0;
        board = (st.collisionFlags & eCOLLISION_DOWN) && st.touchedShape && st.touchedActor && !st.standOnAnotherCCT &&
                game::ReadU32(static_cast<uint8_t*>(st.touchedActor) + 4, type) && uint16_t(type) == kPxRigidDynamic &&
                g_posCheck >= 0 && ride::ActorFrame(st.touchedActor, boardPose) && ControllerPos(self, boardP0);
        if (board) boardPhysx = ride::NextCarry(self, st.touchedShape, st.touchedActor);
        if (board) boardActor = st.touchedActor;
        if (board && boardActor != g_board.actor) {
            g_board = Board{};
            g_board.actor = boardActor;
            // He landed on it in the last step and it moved since: his place is where PhysX carries him now.
            const ride::V3 at{ boardP0[0], boardP0[1], boardP0[2] };
            g_board.local = boardPose.Local(boardPhysx.sideways ? at + boardPhysx.delta : at);
            g_board.logLeft = 4;
        }
        if (!board) g_board.actor = nullptr;
        boardSnap = board && !(st.isMovingUp || disp->y > 0.f);
    }
    const bool on = Active().dash != 0;
    float fx = 0.f, fz = 0.f;
    const bool haveFacing = Facing(fx, fz);
    const float speed = game::MoveSpeed() * kDashSpeedMul;
    if (!on || !haveFacing) { g_dash = DashState::None; g_dashJump = false; }

    const auto xc = Active();
    const bool xon = ExpOn() && haveFacing;
    if (!xon && g_exp != Exp::None) g_exp = Exp::None;
    const bool airborne = AirTime() > 0.f || !g_prevGround;
    const float vyBefore = GetVy();
    bool ownsY = false;
    game::Vec3 feet{};
    const bool haveFeet = game::GetPos(feet);
    if (haveFeet && !game::ray::Usable()) game::ray::Confirm(self, feet.x, feet.y, feet.z, !airborne);
    const bool rays = xon && haveFeet && game::ray::Usable();
    const float run = std::max(1.f, game::MoveSpeed());

    // v7: ledge grab (in the air, moving toward a wall, not rising fast). Rays on every 2nd step only.
    if (rays && xc.ledge && airborne && g_exp == Exp::None && g_dash == DashState::None && g_forwardHeld &&
        vyBefore < 3.f && AirTime() > 0.1f && g_knockLeft <= 0.f && Now() >= g_ledgeCooldownUntil && (++g_rayStep & 1) == 0) {
        ledge::Edge e;
        if (ledge::Find(self, feet.x, feet.y, feet.z, fx, fz, {}, e)) {
            const float ht = e.top - feet.y;
            const int kind = exp::LedgeKind(ht);
            if (kind && ledge::Room(self, e, 1.8f)) {
                FaceWall(e);
                game::SetVelocity(game::Vec3{ 0.f, 0.f, 0.f });
                g_hopActive = false;
                g_longJump = false;
                g_sprint.Stop();
                if (kind == 1) {
                    StartClimb(feet.y, true, 0.25f, 0.15f);
                    ExpLog("ledge: vault (%.2f m)", double(ht));
                } else {
                    StartHang(false);
                    ExpLog("ledge: grab at %.2f m", double(ht));
                }
            }
        }
    }
    const bool advOn = AdvDash(), advLedge = AdvLedge();
    if (!advOn) g_sprint = {};
    else if (g_dash == DashState::None) g_sprint.Step(g_dashButton, g_forwardHeld || strafe::Active(), airborne, dt);
    const float stickK = analog::SpeedScale() * (g_guard ? lockm::kGuardSpeed : 1.f);
    // v19.1 Adventure, on the ground: up a low block he pushes against, and turning around to catch an edge he walks off.
    if (advLedge && rays && !airborne && !board && g_exp == Exp::None && g_dash == DashState::None && g_sprint.k < 1.05f &&
        g_atk == 0 && !g_dodge && !g_dodgeReq && g_knockLeft <= 0.f && g_lungeLeft <= 0.f && !lock::Held() && !team::Down() &&
        Now() >= g_ledgeCooldownUntil) {
        float sx = 0.f, sz = 0.f;
        analog::StickWorld(sx, sz);
        if (!analog::Active()) { sx = fx; sz = fz; }   // v19.4: classic movement, "forward" is where he faces
        const bool ahead = g_forwardHeld && sx * fx + sz * fz > 0.2f;
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z);
        ledge::Edge e;
        if (g_push.Step(ahead && g_sideBlocked && !g_guard, dt)) {
            if (ledge::Find(self, feet.x, feet.y, feet.z, fx, fz, { 0.35f, 0.8f, 1.65f }, e) && exp::LowBlock(e.top - feet.y) && ledge::Room(self, e, 1.8f)) {
                const float ht = e.top - feet.y, up = 0.16f + 0.1f * ht;
                FaceWall(e);
                StartClimb(feet.y, true, up, up * 0.45f);
                g_push = {};
                ExpLog("ledge: up a block (%.2f m)", double(ht));
            }
        } else if (ahead && horiz > 1e-4f && exp::CatchSpeed(stickK * run, horiz / dt * stickK, run)) {
            const float ux = d.x / horiz, uz = d.z / horiz;
            if (ledge::Drop(self, feet.x + ux * 0.35f, feet.y + 0.3f, feet.z + uz * 0.35f, 0.3f + exp::kCatchDrop) &&
                !ledge::Drop(self, feet.x, feet.y + 0.3f, feet.z, 1.f)) {
                // Looking back at the edge from out there, at the height he will hang.
                const float ox = feet.x + ux, oz = feet.z + uz;
                if (ledge::Find(self, ox, feet.y - exp::kHangBelow, oz, -ux, -uz, { 1.f, 1.5f, 2.4f }, e) && std::fabs(e.top - feet.y) < 0.2f) {
                    const float wx = ox - ux * e.dist, wz = oz - uz * e.dist;
                    const game::Vec3 to{ wx - e.toX * exp::kHangGap, e.top - exp::kHangBelow, wz - e.toZ * exp::kHangGap };
                    if (ledge::Drop(self, to.x, feet.y + 0.5f, to.z, 0.5f + exp::kCatchDrop)) {
                        g_toWallX = e.toX;
                        g_toWallZ = e.toZ;
                        g_ledgeTop = e.top;
                        g_catchFrom = feet;
                        g_catchTo = to;
                        g_catchYaw = 0.f;
                        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_catchYaw);
                        game::SetVelocity(game::Vec3{ 0.f, 0.f, 0.f });
                        g_hopActive = false;
                        SetExp(Exp::Catch);
                        game::PlaySound("Player_Jump", &feet, 0.4f);
                        ExpLog("ledge: caught the edge");
                    }
                }
            }
        }
    } else {
        g_push = {};
    }
    // v7: wall run (in the air, fast, moving along a wall on Santa's left or right).
    if (rays && xc.exp_wall_run && airborne && g_exp == Exp::None && g_dash == DashState::None && g_forwardHeld &&
        AirTime() > 0.08f && Now() >= g_wallRunCooldownUntil && g_lastAirSpeed >= 0.8f * run && (++g_rayStep & 1) == 0) {
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z);
        const float mx = horiz > 1e-5f ? d.x / horiz : fx, mz = horiz > 1e-5f ? d.z / horiz : fz;
        for (int side : { 1, -1 }) {
            const float sx = fz * float(side), sz = -fx * float(side);   // Santa's right is (cos yaw, -sin yaw)
            game::ray::Hit w;
            if (game::ray::Cast(self, feet.x, feet.y + 0.9f, feet.z, sx, 0.f, sz, 0.7f, w) != 1 || std::fabs(w.ny) > 0.3f) continue;
            const float nl = std::sqrt(w.nx * w.nx + w.nz * w.nz);
            if (nl < 0.01f || !exp::WallRunOk(mx, mz, w.nx, w.nz) || exp::SameWall(w.nx / nl, w.nz / nl, g_ranNX, g_ranNZ)) continue;
            g_runNX = w.nx / nl;
            g_runNZ = w.nz / nl;
            const float dot = mx * g_runNX + mz * g_runNZ;
            float tx = mx - dot * g_runNX, tz = mz - dot * g_runNZ;
            const float tl = std::sqrt(tx * tx + tz * tz);
            if (tl < 0.1f) continue;
            g_runTX = tx / tl;
            g_runTZ = tz / tl;
            g_runSpeed = std::clamp(g_lastAirSpeed, run, 2.2f * run);
            g_hopActive = false;
            g_longJump = false;
            g_ranNX = g_runNX; g_ranNZ = g_runNZ;
            g_runSide = side;
            SetExp(Exp::WallRun);
            ExpLog("wall run (%s side, %.1f m/s)", side > 0 ? "right" : "left", double(g_runSpeed));
            break;
        }
    }

    // v17.1 Adventure: never pushed or stepped over an edge (moving boards count as one: nothing static there).
    auto floorAt = [&](float x, float z) {
        game::ray::Hit fl;
        return haveFeet && game::ray::Usable() && game::ray::Cast(self, x, feet.y + 0.6f, z, 0.f, -1.f, 0.f, 2.2f, fl) == 1;
    };
    // v17.2 lock-on: the target, and a dodge asked for by the jump button.
    if (haveFeet) lock::Step(self);
    creature_ai::Probe(self);   // v20
    g_sideSpeed = 0.f;
    float stickX = 0.f, stickZ = 0.f;
    analog::StickWorld(stickX, stickZ);
    if (g_dodgeReq && haveFeet) {
        const int kind = g_dodgeReq;
        g_dodgeReq = 0;
        float yaw = 0.f;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
        const float head = lock::Heading(yaw) * kDeg;
        const float hx = std::sin(head), hz = std::cos(head);
        const float ux = kind == 3 ? -hx : kind == 2 ? hz : -hz, uz = kind == 3 ? -hz : kind == 2 ? -hx : hx;
        const lockm::DodgeArc arc = lockm::ArcOf(kind);
        const bool solid = !board && floorAt(feet.x, feet.z);
        const float reach = solid ? lockm::SafeReach(arc.reach, [&](float m) { return floorAt(feet.x + ux * m, feet.z + uz * m); }) : 0.f;
        ResetAttack();
        g_dodge = kind;
        g_dodgeAt = Now();
        g_dodgeT = 0.f;
        g_dodgeLen = lockm::ArcTime(arc);
        g_dodgeVy = arc.up;
        g_dodgeVX = ux * reach / g_dodgeLen;
        g_dodgeVZ = uz * reach / g_dodgeLen;
        game::PlaySound("Player_Jump", &feet, 0.7f);
        ExpLog("%s, %.1f m%s", kind == 3 ? "backflip" : kind == 2 ? "side hop right" : "side hop left", double(reach),
               reach < arc.reach ? (solid ? " (an edge)" : " (no solid floor)") : "");
    }
    if (g_lungeLeft > 0.f && (airborne || g_dash != DashState::None || g_exp != Exp::None)) g_lungeLeft = 0.f;
    if (team::Down() && haveFeet) {   // v18: carried by the bubble
        team::BubbleStep(feet, dt, d.x, d.y, d.z);
        SetVy(0.f);
        ownsY = true;
    } else if (g_knockLeft > 0.f) {
        g_knockLeft -= dt;
        const bool go = g_knock.edges || floorAt(feet.x + g_knockX * 0.8f, feet.z + g_knockZ * 0.8f);
        d.x = go ? g_knockX * g_knock.speed * dt : 0.f;
        d.z = go ? g_knockZ * g_knock.speed * dt : 0.f;
    } else if (g_dodge) {
        g_dodgeT += dt;
        g_dash = DashState::None;
        g_dashJump = false;
        g_dodgeVy -= lockm::kDodgeGravity * dt;
        const bool moving = g_dodgeT <= g_dodgeLen;   // then straight down, should the floor be lower
        d.x = moving ? g_dodgeVX * dt : 0.f;
        d.z = moving ? g_dodgeVZ * dt : 0.f;
        d.y = std::max(g_dodgeVy, -12.f) * dt;
        SetVy(std::max(g_dodgeVy, -12.f));
        ownsY = true;
    } else if (g_atk == 5 && !g_diveLanded && airborne) {
        game::Vec3 at{};
        d.x = d.z = 0.f;
        if (haveFeet && lock::HasTarget(&at)) {
            const float tx = at.x - feet.x, tz = at.z - feet.z, l = std::sqrt(tx * tx + tz * tz);
            const float step = std::min(std::max(0.f, l - adv::kDiveStop), kDiveSpeed * dt);
            // Straight down where the way ahead has no floor, unless he is over a gap already (then it is the way out).
            game::ray::Hit below;
            auto deep = [&](float x, float z) {
                return !game::ray::Usable() || game::ray::Cast(self, x, feet.y + 0.6f, z, 0.f, -1.f, 0.f, 6.f, below) == 1;
            };
            if (l > 0.1f && (deep(feet.x + tx / l * (step + 0.4f), feet.z + tz / l * (step + 0.4f)) || !deep(feet.x, feet.z))) {
                d.x = tx / l * step;
                d.z = tz / l * step;
            }
        }
        d.y = -kDiveFall * dt;
        SetVy(-kDiveFall);
        ownsY = true;
    } else if (g_exp == Exp::Hang) {
        // Hanging from the ledge: held at the hanging height, still.
        g_expTime += dt;
        g_dash = DashState::None;
        g_dashJump = false;
        d.x = d.z = 0.f;
        g_shimmyWay = 0;
        if (advLedge && rays) {   // v19.1: close to the wall, and along the edge while it goes on
            ledge::Edge here, next;
            const float rightX = g_toWallZ, rightZ = -g_toWallX;
            const bool found = ledge::Find(self, feet.x, feet.y, feet.z, g_toWallX, g_toWallZ, { 1.f, 1.f, 2.4f }, here) &&
                               exp::EdgeGoesOn(g_ledgeTop, g_toWallX, g_toWallZ, here.top, here.toX, here.toZ);
            const int way = g_expTime >= exp::kHangMin && (!g_hang.caught || g_hang.released)
                                ? exp::ShimmyWay(stickX * g_toWallX + stickZ * g_toWallZ, stickX * rightX + stickZ * rightZ) : 0;
            if (found) {
                const float in = std::clamp(here.dist - exp::kHangGap, 0.f, 1.5f * dt);
                d.x = g_toWallX * in;
                d.z = g_toWallZ * in;
                FaceWall(here);
                g_hangY = here.top - exp::kHangBelow;
            }
            if (way) {
                const float ax = rightX * float(way), az = rightZ * float(way);
                game::ray::Hit side;
                if (game::ray::Cast(self, feet.x, feet.y + 0.9f, feet.z, ax, 0.f, az, 0.55f, side) == 0 &&
                    ledge::Find(self, feet.x + ax * 0.4f, feet.y, feet.z + az * 0.4f, g_toWallX, g_toWallZ, { 1.f, 1.f, 2.4f }, next) &&
                    exp::EdgeGoesOn(g_ledgeTop, g_toWallX, g_toWallZ, next.top, next.toX, next.toZ) && ledge::Room(self, next, 0.3f)) {
                    d.x += ax * exp::kShimmySpeed * dt;
                    d.z += az * exp::kShimmySpeed * dt;
                    g_shimmy += float(way) * exp::kShimmySpeed * dt;
                    g_shimmyWay = way;
                    g_hangRoom = !found || ledge::Room(self, here, 1.8f);   // a climb needs the whole height free
                }
            }
        }
        d.y = haveFeet ? std::clamp(g_hangY - feet.y, -4.f * dt, 4.f * dt) : 0.f;
        SetVy(0.f);
        ownsY = true;
    } else if (g_exp == Exp::Catch) {
        // v19.1: out over the edge, turning around, and down until his hands hold it.
        g_expTime += dt;
        const float t = std::min(1.f, g_expTime / exp::kCatchTime), lim = 9.f * dt;
        auto ease = [](float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3.f - 2.f * x); };
        const float out = ease(0.f, 0.55f, t), down = ease(0.3f, 1.f, t);
        d.x = haveFeet ? std::clamp(g_catchFrom.x + (g_catchTo.x - g_catchFrom.x) * out - feet.x, -lim, lim) : 0.f;
        d.z = haveFeet ? std::clamp(g_catchFrom.z + (g_catchTo.z - g_catchFrom.z) * out - feet.z, -lim, lim) : 0.f;
        d.y = haveFeet ? std::clamp(g_catchFrom.y + (g_catchTo.y - g_catchFrom.y) * down - feet.y, -lim, lim) : 0.f;
        if (uint8_t* pl = game::Player()) {
            const float by = lockm::Wrap(exp::YawFacing(g_toWallX, g_toWallZ) - g_catchYaw);
            game::WriteF(pl + game::kPlayerYaw, g_catchYaw + by * ease(0.f, 0.6f, t));
            game::WriteF(pl + game::kPlayerYawVel, 0.f);
        }
        SetVy(0.f);
        ownsY = true;
        if (g_expTime >= exp::kCatchTime + 0.05f) {
            const float off = haveFeet ? std::fabs(feet.x - g_catchTo.x) + std::fabs(feet.y - g_catchTo.y) + std::fabs(feet.z - g_catchTo.z) : 9.f;
            if (off < 0.6f) {
                StartHang(true);
                analog::SwingBehind();   // the camera comes around behind him
            } else {
                g_exp = Exp::None;
                g_ledgeCooldownUntil = Now() + 0.5;
                ExpLog("ledge: missed it by %.2f m", double(off));
            }
        }
    } else if (g_exp == Exp::Climb) {
        // Up to the top, then forward onto it.
        g_expTime += dt;
        const float t = g_expTime, up = g_climbUp, total = g_climbUp + g_climbFwd;
        d.x = d.z = 0.f;
        if (t < up) {
            d.y = (g_ledgeTop + 0.15f - g_climbStartY) / up * dt;
        } else {
            d.y = 0.f;
            d.x = g_toWallX * (0.5f / g_climbFwd) * dt;
            d.z = g_toWallZ * (0.5f / g_climbFwd) * dt;
        }
        SetVy(0.f);
        ownsY = true;
        if (haveFeet && t < up) {
            g_climbStuck = feet.y <= g_lastClimbY + 0.001f ? g_climbStuck + 1 : 0;
            g_lastClimbY = feet.y;
        }
        if (t >= total) { g_exp = Exp::None; g_climbedAt = Now(); ExpLog("ledge: up"); }
        else if (g_climbStuck > 6 && t > 0.1f) { g_exp = Exp::None; g_ledgeCooldownUntil = Now() + 0.5; ExpLog("ledge: climb blocked"); }
    } else if (Pounding()) {
        // Ground pound: a short hover, then straight down.
        g_expTime += dt;
        g_dash = DashState::None;
        g_dashJump = false;
        g_hopActive = false;
        d.x = d.z = 0.f;
        if (g_exp == Exp::PoundHover) {
            d.y = 0.f;
            SetVy(0.f);
            if (g_expTime >= kPoundHover) SetExp(Exp::PoundSlam);
        } else {
            d.y = -kPoundSpeed * dt;
            SetVy(-kPoundSpeed);
        }
        ownsY = true;
    } else if (g_dash != DashState::None) {
        g_dashTime += dt;
        const bool steered = g_dashX != 0.f || g_dashZ != 0.f;   // v17.2: locked on
        const float v = speed * (g_dash == DashState::Ground && !g_dashHop && advOn ? adv::GlideShare(g_dashTime / std::max(0.01f, g_dashLimit), adv::kSprint / kDashSpeedMul) : 1.f);
        d.x = (steered ? g_dashX : fx) * v * dt;
        d.z = (steered ? g_dashZ : fz) * v * dt;
        if (g_dash == DashState::Air) {
            // Level flight: no gravity build-up while it lasts.
            d.y = 0.f;
            if (uint8_t* nx = game::NX()) game::WriteF(nx + game::kNXVelocity + 4, 0.f);
            ownsY = true;
        }
    } else if (g_exp == Exp::WallKick) {
        // Off the wall: the kick owns the horizontal motion briefly so air control can't cancel it.
        g_expTime += dt;
        d.x = g_kickX * kKickOut * dt;
        d.z = g_kickZ * kKickOut * dt;
        if (g_expTime >= kKickTime) g_exp = Exp::None;
    } else if (g_exp == Exp::WallRun) {
        // Along the wall: a small rise then a sink, pressed lightly against it.
        g_expTime += dt;
        const float vy = 1.6f - 4.f * g_expTime;
        d.x = (g_runTX * g_runSpeed - g_runNX * 0.5f) * dt;
        d.z = (g_runTZ * g_runSpeed - g_runNZ * 0.5f) * dt;
        d.y = vy * dt;
        SetVy(vy);
        ownsY = true;
        bool keep = g_expTime < kWallRunTime && g_forwardHeld;
        if (keep && rays && (g_rayStep++ % 3) == 0) {
            game::ray::Hit w;
            keep = game::ray::Cast(self, feet.x, feet.y + 0.9f, feet.z, -g_runNX, 0.f, -g_runNZ, 1.0f, w) == 1;
        }
        if (!keep) {
            g_exp = Exp::None;
            g_wallRunCooldownUntil = Now() + 0.3;
        }
    } else if (g_exp == Exp::Slide) {
        // Belly slide: steer toward the facing; downhill it speeds up while held, on the flat it eases to the run.
        g_expTime += dt;
        g_slideDirX += (fx - g_slideDirX) * std::min(1.f, 4.f * dt);
        g_slideDirZ += (fz - g_slideDirZ) * std::min(1.f, 4.f * dt);
        const float l = std::sqrt(g_slideDirX * g_slideDirX + g_slideDirZ * g_slideDirZ);
        if (l > 1e-4f) { g_slideDirX /= l; g_slideDirZ /= l; }
        g_slopeAccel = 0.f;
        if (rays && (g_rayStep++ & 1) == 0) {
            game::ray::Hit gnd;
            if (game::ray::Cast(self, feet.x, feet.y + 0.3f, feet.z, 0.f, -1.f, 0.f, 1.0f, gnd) == 1)
                g_slopeAccel = exp::SlopeAccel(gnd.nx, gnd.ny, gnd.nz, g_slideDirX, g_slideDirZ, kGravity);
        }
        if (g_slopeAccel > 0.f && g_slideHeld) g_slideSpeed = std::min(g_slideSpeed + g_slopeAccel * dt, 2.f * run);
        else g_slideSpeed += (run - g_slideSpeed) * std::min(1.f, dt / 0.25f);
        d.x = g_slideDirX * g_slideSpeed * dt;
        d.z = g_slideDirZ * g_slideSpeed * dt;
        const bool onSlope = g_slopeAccel > 0.f && g_slideHeld;
        if (!onSlope && (g_expTime >= kSlideTime || (!g_slideHeld && g_expTime >= 0.25f))) {
            g_exp = Exp::None;
            g_slideEndAt = Now();
        }
    } else if (g_lungeLeft > 0.f) {
        const float step = std::min(g_lungeLeft, adv::kLungeSpeed * dt);
        g_lungeLeft -= step;
        if (floorAt(feet.x + g_lungeX * (step + 0.4f), feet.z + g_lungeZ * (step + 0.4f))) {
            d.x = g_lungeX * step;
            d.z = g_lungeZ * step;
        } else {
            g_lungeLeft = 0.f;
        }
    } else if (lock::Held() && !airborne && !g_dashJump && g_exp == Exp::None) {
        // v17.2: around the creature, facing it; the stick never walks him over an edge.
        float yaw = 0.f;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
        game::Vec3 at{};
        const bool target = haveFeet && lock::HasTarget(&at);
        const lockm::Local l = lockm::ToLocal(stickX, stickZ, lock::Heading(yaw));
        float vx = 0.f, vz = 0.f;
        lockm::Velocity(stickX, stickZ, l, run, target ? at.x - feet.x : 0.f, target ? at.z - feet.z : 0.f, g_circle, vx, vz);
        if (g_guard) { vx *= lockm::kGuardSpeed; vz *= lockm::kGuardSpeed; }
        const float v = std::sqrt(vx * vx + vz * vz);
        if (v > 0.01f && !board && floorAt(feet.x, feet.z) && !floorAt(feet.x + vx / v * 0.5f, feet.z + vz / v * 0.5f)) vx = vz = 0.f;
        d.x = vx * dt;
        d.z = vz * dt;
        g_sideSpeed = std::sqrt(vx * vx + vz * vz);
        if (g_sideSpeed > 0.01f) g_sideAngle = lockm::TravelAngle(lockm::ToLocal(vx, vz, yaw));   // seen from where he really faces
    } else if (lock::Held() && airborne && !g_dashJump && !g_longJump && g_exp == Exp::None) {
        // v17.2: a jump while locked can drift sideways (the game only knows forward and back).
        float yaw = 0.f;
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
        const float head = lock::Heading(yaw) * kDeg;
        const lockm::Local l = lockm::ToLocal(stickX, stickZ, head / kDeg);
        if (lockm::Walk(l) == 0) {
            d.x += std::cos(head) * l.x * 0.5f * run * dt;
            d.z -= std::sin(head) * l.x * 0.5f * run * dt;
        }
    } else if (!g_dashJump && AirTime() <= 0.f) {
        // 3D analog: a partly tilted stick walks. v19.1: the sprint.
        const float k = stickK * g_sprint.k;
        d.x *= k;
        d.z *= k;
    } else if (g_dashJump && (g_forwardHeld || strafe::Active()) && haveFacing) {
        Running(fx, fz);
        // Dash-jump: the dash speed carries through the air while forward is held (steer by turning).
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z);
        if (horiz < speed * dt) { d.x = fx * speed * dt; d.z = fz * speed * dt; }
    } else if (advOn && g_sprint.k > 1.01f && (g_forwardHeld || strafe::Active()) && haveFacing) {
        Running(fx, fz);
        // v19.1: a jump out of a sprint (or the Adventure dash) keeps its speed.
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z), want = run * g_sprint.k * dt;
        if (horiz < want) { d.x = fx * want; d.z = fz * want; }
    }

    // Soft effects: only what no owner holds.
    if (xon && airborne && !ownsY) {
        float vy = vyBefore;
        if (xc.exp_low_gravity && vy != 0.f) {
            vy += exp::LowGravityLift(xc.exp_low_gravity, kGravity, dt);
            SetVy(vy);
        }
        float cap = 0.f;
        if (xc.exp_wall_jump && g_wallAt >= 0.0 && Now() - g_wallAt < 0.1 && g_forwardHeld) cap = kWallSlide;
        uint32_t pflags = 0;
        uint8_t* pl = game::Player();
        if (xc.exp_glide && g_jumpHeld && pl && game::ReadU32(pl + game::kPlayerFlags, pflags) && (pflags & 4))
            cap = cap > 0.f ? std::min(cap, kGlideFall) : kGlideFall;
        if (cap > 0.f && vy < -cap) {
            SetVy(-cap);
            d.y = std::max(d.y, -cap * dt);
        }
    }
    const float carry = g_longJump ? g_longSpeed : (xc.exp_bunny_hop && g_hopActive ? g_hopSpeed : 0.f);
    if (xon && carry > 0.f && airborne && g_dash == DashState::None && g_exp == Exp::None && g_forwardHeld) {
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z), want = carry * dt;
        if (horiz < want) {
            const float ux = horiz > 1e-5f ? d.x / horiz : fx, uz = horiz > 1e-5f ? d.z / horiz : fz;
            d.x = ux * want;
            d.z = uz * want;
        }
    }

    if (!airborne && HitStopped()) d.x = d.z = 0.f;   // v19.3: the blow lands
    if (haveFeet && !team::Down()) team::GateStep(feet, d.x, d.z);   // v18: the exit that waits for both

    g_groundSpeed = std::sqrt(d.x * d.x + d.z * d.z) / dt;   // v19
    double walk[2] = { d.x, d.z }, boardCarry[2] = { 0, 0 };
    const ride::V3 physx = boardPhysx.sideways ? boardPhysx.delta : ride::V3{};
    const bool holdPlace = board && boardPhysx.known && CarryTrusted();
    if (board) {
        if (holdPlace) {
            const ride::V3 want = boardPose.World(g_board.local);
            boardCarry[0] = (want.x - boardP0[0]) - physx.x;
            boardCarry[1] = (want.z - boardP0[2]) - physx.z;
            const double c2 = boardCarry[0] * boardCarry[0] + boardCarry[1] * boardCarry[1];
            if (c2 > 0.6 * 0.6) boardCarry[0] = boardCarry[1] = 0;   // too far: a respawn or a push, start again below
        }
        d.x += float(boardCarry[0]);
        d.z += float(boardCarry[1]);
        if (boardSnap && d.y <= 0.f) d.y -= kRideSnap;   // keeps contact: the sweep stops at the board's top
    }
    CollisionFlags* r = h->orig(self, edx, ret, &d, minDist, elapsedTime, filters, obstacles);
    if (board && r) {
        double p1[3];
        if (ControllerPos(self, p1)) {
            if (g_posCheck == 0) {
                game::Vec3 pp{};
                const bool ok = std::isfinite(p1[1]) && game::GetPos(pp) && std::fabs(p1[0] - pp.x) < 3.0 && std::fabs(p1[2] - pp.z) < 3.0;
                g_posCheck = ok ? 1 : -1;
                Log(LogLevel::Info, "board: controller position %s", ok ? "readable" : "unreadable (boards left to the game)");
            }
            // PhysX's own carry this step: the move beyond what was asked.
            const double carried[2] = { (p1[0] - boardP0[0]) - double(d.x), (p1[2] - boardP0[2]) - double(d.z) };
            const bool blocked = (r->bits & eCOLLISION_SIDES) != 0;
            if (boardPhysx.known && !blocked) {
                const double ox = carried[0] - physx.x, oz = carried[1] - physx.z;
                const bool trusted = CarryTrusted();
                ++(ox * ox + oz * oz < 0.02 * 0.02 ? g_carryRight : g_carryWrong);
                if (trusted && !CarryTrusted())
                    Log(LogLevel::Warn, "board: PhysX carries differently than worked out (%d of %d steps): left to the game", g_carryWrong, g_carryWrong + g_carryRight);
            }
            const ride::V3 want = boardPose.World(g_board.local), target{ want.x + walk[0], p1[1], want.z + walk[1] };
            const double ex = p1[0] - target.x, ez = p1[2] - target.z;
            // Blocked (a wall, the board's edge) or pushed: Santa's place on the board is where he is now.
            const bool resync = !holdPlace || blocked || ex * ex + ez * ez > 0.3 * 0.3;
            g_board.local = boardPose.Local(resync ? ride::V3{ p1[0], p1[1], p1[2] } : target);
            if (g_board.logLeft > 0) {
                --g_board.logLeft;
                Log(LogLevel::Info, "board: carry (%.3f %.3f), PhysX (%.3f %.3f), worked out (%.3f %.3f)%s, walk (%.3f %.3f)%s", boardCarry[0], boardCarry[1],
                    carried[0], carried[1], physx.x, physx.z, boardPhysx.known ? "" : " unknown", walk[0], walk[1], resync ? ", place reset" : "");
            }
        }
    }
    ride::AfterStep(self, boardSnap ? boardActor : nullptr);
    const uint8_t bits = r ? r->bits : 0;
    g_sideBlocked = (bits & eCOLLISION_SIDES) != 0;

    if (g_dash != DashState::None) {
        const bool leftFloor = g_dashFloor.Left((bits & eCOLLISION_DOWN) || AirTime() <= 0.f, GetVy(), dt);
        const bool done = g_dashTime >= g_dashLimit || (!advOn && g_dash == DashState::Ground && g_dashReleased && g_dashTime >= kDashMinTime);
        if (bits & eCOLLISION_SIDES) EndDash("wall");
        else if (g_dash == DashState::Ground && leftFloor) {
            // Jumped or ran off a ledge mid-dash: the speed carries (dash-jump).
            if (advOn) g_sprint.Start();
            else g_dashJump = true;
            EndDash("jump");
        } else if (done) {
            // v19.1: the button still held goes on as a sprint (not while locked on: there it is a dodge).
            if (advOn && g_dash == DashState::Ground && !g_dashReleased && !lock::Held()) g_sprint.Start();
            EndDash(g_dashTime >= g_dashLimit ? "full" : "released");
        }
    } else if (g_dashJump && (bits & eCOLLISION_SIDES)) {
        g_dashJump = false;
    }

    // Experimental: wall contact, landing and take-off.
    const bool ground = (bits & eCOLLISION_DOWN) != 0;
    if (xon) {
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z) / dt;
        if (!ground && (bits & eCOLLISION_SIDES) && !OnLedge()) {
            g_hopActive = false;
            g_longJump = false;
            float nx = 0.f, nz = 0.f;
            if (xc.exp_wall_jump && exp::WallAway(d.x, d.z, fx, fz, nx, nz)) {
                // v7: the wall's real normal when a ray finds it (the blocked move is only an estimate).
                game::ray::Hit w;
                if (rays && game::ray::Cast(self, feet.x, feet.y + 0.9f, feet.z, -nx, 0.f, -nz, 1.2f, w) == 1 && std::fabs(w.ny) < 0.5f) {
                    const float nl = std::sqrt(w.nx * w.nx + w.nz * w.nz);
                    if (nl > 0.01f) { nx = w.nx / nl; nz = w.nz / nl; }
                }
                g_wallAt = Now();
                g_wallNX = nx;
                g_wallNZ = nz;
                g_wallHigh = !rays || game::ray::Cast(self, feet.x, feet.y + 1.3f, feet.z, -nx, 0.f, -nz, 0.9f, w) == 1;   // v120: not the side of a present or a step
            }
        }
        g_wallHold.Step(xc.exp_wall_jump && !ground && g_wallHigh && g_forwardHeld && g_exp == Exp::None && g_atk == 0 && g_dash == DashState::None && g_knockLeft <= 0.f &&
                            g_wallAt >= 0.0 && Now() - g_wallAt < 0.05 && vyBefore < -0.5f, dt);
        if (!ground) g_lastAirSpeed = horiz;
        if (ground && !g_prevGround) {
            g_landAt = Now();
            g_landSpeed = g_lastAirSpeed;
            g_hopActive = false;
            g_wallJumps = 0;
            g_wallAt = -1.0;
            g_ranNX = g_ranNZ = 0.f;
            g_wallHold.Let();
            g_faceUntil = -1.0;
            g_longJump = false;
            if (g_exp == Exp::WallKick || g_exp == Exp::WallRun || g_exp == Exp::Hang) g_exp = Exp::None;
            if (Pounding()) {
                g_exp = Exp::None;
                g_poundLandAt = Now();
                game::Vec3 at{};
                if (game::GetPos(at)) {
                    snow::Emit(at, snow::Event::Pound, GetTickCount64());
                    game::SpawnPresentSparkle(at, 2);
                    game::PlaySound("Jumper_Action", &at, 1.0f);
                }
                ExpLog("pound");
            }
        }
        if (!ground && g_prevGround && g_exp == Exp::Slide && vyBefore <= 0.5f) {
            g_exp = Exp::None;   // slid off an edge: the fall is the game's
            g_slideEndAt = Now();
        }
        if (!ground && g_prevGround && vyBefore > 0.5f &&
            (g_exp == Exp::Slide || (g_slideEndAt >= 0.0 && Now() - g_slideEndAt <= 0.15))) {
            // Jump out of a slide: a long jump, low and fast.
            g_longSpeed = std::max(g_slideSpeed, run) * 1.1f;
            g_longJump = true;
            g_longAt = Now();
            g_exp = Exp::None;
            g_slideEndAt = -1.0;
            SetVy(game::JumpForce() * 0.75f);
            ExpLog("long jump at %.1f m/s", double(g_longSpeed));
        } else if (!ground && g_prevGround && vyBefore > 0.5f) {
            // Took off with a jump.
            if (xc.exp_ground_pound && g_poundLandAt >= 0.0 && Now() - g_poundLandAt <= 0.25) {
                SetVy(game::JumpForce() * 1.4f);
                g_poundLandAt = -1.0;
                ExpLog("pound jump");
            }
            if (xc.exp_bunny_hop && g_landAt >= 0.0 && Now() - g_landAt <= exp::kHopWindow && g_landSpeed > 0.5f) {
                g_hopSpeed = exp::NextHopSpeed(xc.exp_bunny_hop, g_landSpeed, game::MoveSpeed());
                g_hopActive = g_hopSpeed > 0.f;
                ++g_hopChain;
                ExpLog("hop %d at %.1f m/s (x%.2f run)", g_hopChain, double(g_hopSpeed), double(g_hopSpeed / game::MoveSpeed()));
            } else {
                g_hopChain = 0;
            }
        }
    }
    g_prevGround = ground;
    if (g_dodge && ((ground && g_dodgeT > 0.08f) || g_dodgeT > 1.2f)) { g_dodge = 0; SetVy(-1.f); }
    coop::WatchPartner(self);   // v124
    if (ground && !board && haveFeet) pit::GroundStep(self, feet);   // v17.1
    {   // v22.1: the floor under each boot
        game::Vec3 at{};
        const bool still = ground && g_exp == Exp::None && g_dash == DashState::None && !g_dodge && g_atk != 5 && !team::Down();
        if (game::GetPos(at)) rendering::foot_fit::Step(self, at, g_groundSpeed, still, board, dt);
    }
    return r;
}

// PhysX is built without RTTI, so the controller vtables are found by the shape of their accessors
// (PxController.h declaration order; see the old santa-patcher swingfix.cpp).
struct Section { uint8_t* start; size_t size; };
bool GetSection(const char* name, Section& out) {
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!strncmp(reinterpret_cast<const char*>(sec->Name), name, 8)) {
            out = { base + sec->VirtualAddress, sec->Misc.VirtualSize };
            return true;
        }
    }
    return false;
}
bool IsGetter(const uint8_t* c, uint32_t* off = nullptr) {   // mov eax,[ecx+X]; ret
    if (c[0] == 0x8B && c[1] == 0x41 && c[3] == 0xC3) { if (off) *off = c[2]; return true; }
    if (c[0] == 0x8B && c[1] == 0x81 && c[6] == 0xC3) { if (off) memcpy(off, c + 2, 4); return true; }
    return false;
}
bool IsFloatGetter(const uint8_t* c) {                       // fld dword [ecx+X]; ret
    return (c[0] == 0xD9 && c[1] == 0x41 && c[3] == 0xC3) || (c[0] == 0xD9 && c[1] == 0x81 && c[6] == 0xC3);
}
bool IsSetter(const uint8_t* c, uint32_t off) {              // mov eax,[esp+4]; mov [ecx+X],eax; ret 4
    if (memcmp(c, "\x8B\x44\x24\x04", 4)) return false;
    if (c[4] == 0x89 && c[5] == 0x41) return c[6] == off && !memcmp(c + 7, "\xC2\x04\x00", 3);
    if (c[4] == 0x89 && c[5] == 0x81) { uint32_t o; memcpy(&o, c + 6, 4); return o == off && !memcmp(c + 10, "\xC2\x04\x00", 3); }
    return false;
}
bool IsThisAdjustJmp(const uint8_t* c) { return c[0] == 0x83 && c[1] == 0xC1 && c[3] == 0xE9; }

void** FindCctVtable(bool capsule, int& matches) {
    matches = 0;
    Section text{}, rdata{};
    if (!GetSection(".text", text) || !GetSection(".rdata", rdata)) return nullptr;
    auto inText = [&](const void* p) {
        const uintptr_t a = reinterpret_cast<uintptr_t>(p), s = reinterpret_cast<uintptr_t>(text.start);
        return a >= s && a - s < text.size && text.size - (a - s) >= 16;
    };
    void** found = nullptr;
    constexpr int kSlots = 32;
    for (size_t i = 0; i + kSlots * 4 <= rdata.size; i += 4) {
        void** v = reinterpret_cast<void**>(rdata.start + i);
        bool all = true;
        for (int s = 0; s < kSlots && all; ++s) all = inText(v[s]);
        if (!all) continue;
        auto C = [&](int s) { return static_cast<const uint8_t*>(v[s]); };
        uint32_t ud = 0;
        if (!IsGetter(C(0)) || !IsGetter(C(20), &ud) || !IsSetter(C(21), ud) || !IsThisAdjustJmp(C(22))) continue;
        const bool shape = capsule ? IsFloatGetter(C(26)) && !IsFloatGetter(C(27)) && IsFloatGetter(C(28)) && IsGetter(C(30))
                                   : IsFloatGetter(C(26)) && IsFloatGetter(C(27)) && IsFloatGetter(C(28));
        if (!shape) continue;
        ++matches;
        found = v;
    }
    return matches == 1 ? found : nullptr;
}

// ---- stomp (enemy hit test) ----------------------------------------------------------------------------
uint8_t* g_graceElem = nullptr;
double g_graceUntil = 0.0;
uint32_t g_stomps = 0;
std::vector<uint8_t*> g_headHits;   // v49: jumped on since he last stood on the ground

// A creature is hit: marked defeated, as the game marks a collected present. The ones that take more hits (Adventure,
// v20 Toughness) are only stunned until then. False = its memory couldn't be written.
bool HitCreature(uint8_t* elem, uint32_t flags, const game::Vec3& at, int damage) {
    const bool twice = creature_ai::TakeOpen(elem), stuns = !creature_ai::Fierce(elem);
    if (!adventure::Strike(elem, at, damage, twice, stuns)) {
        if (herd::Shared()) {   // v123: it counts in both games, and the one that thinks for it staggers it
            game::Vec3 feet = at;
            game::GetPos(feet);
            herd::Tell(herd::kHit, elem, &feet.x, float(adventure::Worth(damage, twice)), stuns ? 1.f : 0.f);
        }
        snow::Emit(at, damage>=2 && adventure::On() ? snow::Event::Finisher : snow::Event::Hit, GetTickCount64());
        creature_ai::Hit(elem);   // v20: a walker staggers back
        return true;
    }
    if (!game::WriteU32(elem + game::kElemFlags, flags | 1u)) return false;
    snow::Emit(at, snow::Event::Defeat, GetTickCount64());
    return true;
}

// v19.3: the blow of the sack: a burst of sparkles and, under the boing, a thump (the snowball cannon, slowed down).
void Impact(const game::Vec3& at, bool strong) {
    game::SpawnPresentSparkle(at, 0);
    const float r = strong ? 0.6f : 0.4f;
    game::SpawnPresentSparkle({ at.x + r, at.y + 0.25f, at.z }, 1);
    game::SpawnPresentSparkle({ at.x - r * 0.5f, at.y + 0.1f, at.z + r * 0.87f }, 2);
    game::SpawnPresentSparkle({ at.x - r * 0.5f, at.y + 0.4f, at.z - r * 0.87f }, 0);
    audio::music::ArmPitch(strong ? 0.5f : 0.6f);
    game::PlaySound("Shoot_01", &at, 1.0f);
    audio::music::DisarmPitch();
    audio::music::ArmPitch(strong ? 0.7f : 0.85f);
    game::PlaySound("Jumper_Action", &at, 0.8f);
    audio::music::DisarmPitch();
}

// v24 Fierce: a swing pressed just before the strike arrives turns it away.
double g_swingPress = -1.0, g_swingBefore = -1.0;
bool TrySwingParry(uint8_t* elem, float dx, float dz) {   // from Santa to the creature
    if (g_atk < 1 || g_atk > 4 || !brain::Parries(Now(), g_swingPress, g_swingBefore, ParryWindow())) return false;
    float fx = 0.f, fz = 1.f;
    const float l = std::sqrt(dx * dx + dz * dz);
    if (g_atk < 3 && l > 0.3f && Facing(fx, fz) && (dx * fx + dz * fz) / l < 0.3f) return false;   // from behind
    if (!creature_ai::SwingParry(elem)) return false;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        const float k = l > 0.05f ? std::min(1.f, l * 0.5f) / l : 0.f;
        const game::Vec3 at{ feet.x + dx * k, feet.y + 1.f, feet.z + dz * k };
        if (adventure::On()) snow::Emit(at,snow::Event::Parry,GetTickCount64());
        for (int i = 0; i < 6; ++i) {
            const float a = float(i) * 1.0472f;
            game::SpawnPresentSparkle({ at.x + std::cos(a) * 0.45f, at.y + 0.35f * std::sin(2.f * a), at.z + std::sin(a) * 0.45f }, i % 3);
        }
        audio::music::ArmPitch(1.9f);
        game::PlaySound("Jumper_Action", &at, 1.0f);
        audio::music::ArmPitch(1.3f);
        game::PlaySound("Shoot_01", &at, 0.8f);
        audio::music::DisarmPitch();
    }
    g_hitAt = Now();   // the hit stop
    g_lungeLeft = 0.f;
    return true;
}

// v26: snowballs, the creatures' and the yetis'. A well-timed swing sends one back to whoever threw it.
struct Ball { uint8_t* ball; uint8_t* thrower; bool back; double at; bool told = false; };   // told: v123, the partner hit it back
std::vector<Ball> g_balls;
bool IsBall(uint8_t* elem) {
    void* type = nullptr;
    uint32_t b = 0, f = 3;
    return game::ReadPtr(elem + game::kElemType, type) && type && game::ReadU32(static_cast<uint8_t*>(type) + game::kTypeBehaviour, b) && b == game::kBehaviourBullet &&
           game::ReadU32(elem + game::kElemFlags, f) && !(f & 3u);
}
Ball* FindBall(uint8_t* elem) {
    for (Ball& b : g_balls) if (b.ball == elem) return &b;
    return nullptr;
}
bool IsBack(uint8_t* elem) { const Ball* b = FindBall(elem); return b && b->back; }
// Who threw it, when nobody said so: a yeti, the nearest one that throws on the side it came from.
uint8_t* NearestThrower(uint8_t* ball) {
    game::Vec3 prev{};
    for (int i = 0; i < 3; ++i) game::ReadF(ball + game::kElemPrev + 4 * i, (&prev.x)[i]);
    uint8_t* who = nullptr;
    float best = 6.f * 6.f;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != 16 || (e.flags & 3)) return true;
        const float ex = e.pos.x - prev.x, ey = e.pos.y - prev.y, ez = e.pos.z - prev.z, d = ex * ex + ey * ey + ez * ez;
        if (d < best) { best = d; who = e.elem; }
        return true;
    });
    return who;
}
void SendBack(Ball& b, const game::Vec3& at, float cx, float cz) {   // from the one who hits it, at (cx, cz)
    b.back = true;
    b.at = Now();
    game::WriteF(b.ball + game::kElemLife, 3.f);
    game::WriteF(b.ball + game::kElemSpeed, 17.f);
    for (int i = 0; i < 3; ++i) {   // until BallsFrame steers it: back the way it came
        const float p = (&at.x)[i], c = i == 0 ? cx : i == 1 ? at.y : cz;
        game::WriteF(b.ball + game::kElemPrev + 4 * i, p);
        game::WriteF(b.ball + game::kElemTarget + 4 * i, p + (p - c) * 50.f);
    }
}
bool TryReturnBall(uint8_t* elem, const game::Vec3& at, const game::Vec3& feet) {
    if (g_atk < 1 || g_atk > 4 || IsBack(elem) || !brain::Parries(Now(), g_swingPress, g_swingBefore, ParryWindow())) return false;
    const float dx = at.x - feet.x, dz = at.z - feet.z, l = std::sqrt(dx * dx + dz * dz);
    float fx = 0.f, fz = 1.f;
    if (g_atk < 3 && l > 0.5f && Facing(fx, fz) && (dx * fx + dz * fz) / l < 0.2f) return false;
    Ball* b = FindBall(elem);
    if (!b) {   // a yeti's
        g_balls.push_back({ elem, NearestThrower(elem), false, Now() });
        b = &g_balls.back();
    }
    if (adventure::On()) snow::Emit(at,snow::Event::Parry,GetTickCount64());
    SendBack(*b, at, feet.x, feet.z);
    game::SpawnPresentSparkle(at, 0);
    game::SpawnPresentSparkle(at, 1);
    audio::music::ArmPitch(1.7f);
    game::PlaySound("Shoot_01", &at, 1.0f);
    audio::music::DisarmPitch();
    g_hitAt = Now();
    g_lungeLeft = 0.f;
    if (g_atkLogs < 40) { ++g_atkLogs; diagnostics::Logger::Instance().Log(LogLevel::Info, "exp", "snowball hit back%s", b->thrower ? "" : " (nobody to send it to)"); }
    return true;
}
void BallsFrame() {
    for (size_t i = 0; i < g_balls.size();) {
        Ball& b = g_balls[i];
        const auto drop = [&] { g_balls[i] = g_balls.back(); g_balls.pop_back(); };
        if (!IsBall(b.ball) || Now() - b.at > 6.0) { drop(); continue; }
        if (!b.back || !b.thrower) { ++i; continue; }
        game::Element e{};
        void* next = nullptr;
        if (!game::ReadElement(b.thrower, e, next) || !e.type || !game::IsCreatureBehaviour(e.behaviour) || (e.flags & 3)) { b.thrower = nullptr; ++i; continue; }
        game::Vec3 p{};
        for (int k = 0; k < 3; ++k) game::ReadF(b.ball + game::kElemPos + 4 * k, (&p.x)[k]);
        const game::Vec3 to{ e.pos.x, e.pos.y + 0.9f, e.pos.z };
        const float dx = to.x - p.x, dy = to.y - p.y, dz = to.z - p.z;
        if (dx * dx + dy * dy + dz * dz < 1.3f * 1.3f) {
            uint8_t* who = b.thrower;
            const bool told = b.told;
            game::WriteF(b.ball + game::kElemLife, 0.f);   // the game takes it away
            drop();
            if (told) { Impact(to, true); continue; }      // v123: what it does the partner's game says
            HitCreature(who, e.flags, to, 1);
            creature_ai::Dizzy(who, brain::kSwingStagger);
            Impact(to, true);
            continue;
        }
        for (int k = 0; k < 3; ++k) {
            game::WriteF(b.ball + game::kElemPrev + 4 * k, (&p.x)[k]);
            game::WriteF(b.ball + game::kElemTarget + 4 * k, (&to.x)[k]);
        }
        ++i;
    }
}

// v17.1 Adventure: a hit that cost a heart pushes Santa away from what hit him.
void StartKnock(const game::Vec3& feet, const game::Vec3& from, const adv::Knock& how) {
    float dx = feet.x - from.x, dz = feet.z - from.z;
    const float l = std::sqrt(dx * dx + dz * dz);
    if (l > 0.05f) { dx /= l; dz /= l; }
    else if (Facing(dx, dz)) { dx = -dx; dz = -dz; }
    else { dx = 0.f; dz = 0.f; }
    ResetMoves();
    g_knockX = dx;
    g_knockZ = dz;
    g_knock = how;
    g_knockLeft = how.time;
    g_knockAt = Now();
    game::SetVelocity(game::Vec3{ 0.f, how.up, 0.f });
}

} // namespace

extern "C" void* g_scitOrigHitTest = nullptr;

static int StompDecide(uint8_t* type, const float* enemyPos) {
    if (!StompOn() || !Playing()) return 0;
    if (!game::IsCreatureType(type)) return 0;   // hazards still hurt
    uint8_t* elem = reinterpret_cast<uint8_t*>(const_cast<float*>(enemyPos)) - game::kElemPos;
    if (elem == g_graceElem && Now() < g_graceUntil) return 1;   // just bounced off it
    if (g_dodge) return 0;                                        // v17.2: a dodge isn't a stomp (Adventure lets it through)
    if (g_atk == 5 && !g_diveLanded) {                            // v17.2: the jump attack strikes what it dives into
        uint32_t ef = 0;
        const game::Vec3 at{ enemyPos[0], enemyPos[1], enemyPos[2] };
        if (std::find(g_swingHit.begin(), g_swingHit.end(), elem) != g_swingHit.end()) return 1;
        if (!game::ReadU32(elem + game::kElemFlags, ef) || !HitCreature(elem, ef, at, 2)) return 0;
        g_swingHit.push_back(elem);
        g_graceElem = elem;
        g_graceUntil = Now() + kStompGrace;
        Impact(at, true);
        return 1;
    }

    // v7: a belly slide knocks creatures over (no bounce).
    if (g_exp == Exp::Slide) {
        uint32_t ef = 0;
        game::Vec3 at{ enemyPos[0], enemyPos[1], enemyPos[2] };
        if (!game::ReadU32(elem + game::kElemFlags, ef) || !HitCreature(elem, ef, at, 2)) return 0;
        g_graceElem = elem;
        g_graceUntil = Now() + kStompGrace;
        game::SpawnPresentSparkle(at, 0);
        game::PlaySound("Jumper_Action", &at, 0.9f);
        ExpLog("slide knocked a creature over");
        return 1;
    }
    // Falling, feet above the creature's collision sphere centre.
    game::Vec3 vel{}, feet{};
    float yoff = 0.f, ey = 0.f;
    if (AirTime() <= 0.f || !game::GetVelocity(vel) || vel.y > -0.5f || !game::GetPos(feet)) return 0;
    game::ReadF(type + game::kTypeSphereYOff, yoff);
    if (!game::ReadF(enemyPos + 1, ey) || feet.y < ey + yoff) return 0;

    uint32_t ef = 0;
    // v39: in Nightmare jumping on heads is no way round the parry. v49: elsewhere the second jump on the same head without landing counts less.
    const bool again = std::find(g_headHits.begin(), g_headHits.end(), elem) != g_headHits.end();
    if (!game::ReadU32(elem + game::kElemFlags, ef) ||
        !HitCreature(elem, ef, game::Vec3{ enemyPos[0], ey + yoff, enemyPos[2] }, adv::HeadDamage(Pounding(), again, core::Nightmare(Cfg())))) return 0;
    if (!again) g_headHits.push_back(elem);
    float mul = g_jumpHeld ? 1.25f : 1.0f;
    if (ExpOn() && Active().exp_super_bounce && g_jumpPressAt >= 0.0 && Now() - g_jumpPressAt <= 0.15) mul = 1.6f;
    if (Pounding()) {
        snow::Emit({enemyPos[0], ey + yoff, enemyPos[2]}, snow::Event::Pound, GetTickCount64());
        g_exp = Exp::None;
        mul = std::max(mul, 1.4f);
        ExpLog("pound landed on a creature");
    }
    if (mul >= 1.6f) ExpLog("super bounce");
    vel.y = game::JumpForce() * mul;
    game::SetVelocity(vel);
    game::AllowDoubleJumpAgain();
    g_airDashUsed = false;
    g_dashJump = false;
    g_graceElem = elem;
    g_graceUntil = Now() + kStompGrace;
    const game::Vec3 at{ enemyPos[0], ey + yoff, enemyPos[2] };
    game::SpawnPresentSparkle(at, 0);
    game::PlaySound("Jumper_Action", &feet, 1.0f);
    if (++g_stomps <= 20) Log(LogLevel::Info, "stomp: creature hit");
    return 1;
}

// After a real hit: 1 = nothing happened to Santa (a stomp, or v17.1 Adventure took a heart instead), 0 lets the
// game hurt him. Creatures, traps and shots all come through here.
static int TouchDecide(uint8_t* type, const float* enemyPos) {
    if (shooter::Active()) return shooter::Touch(type, enemyPos);   // v54
    if (uint32_t id = 0; game::ReadU32(type + game::kTypeId, id) && scit::random::own::IsGuest(id)) return 1;   // who waits at Santa's house hurts nobody
    if (night::Active()) return night::Touch(type, enemyPos);       // v60
    if (team::Down()) return 1;   // v18
    if (StompDecide(type, enemyPos)) return 1;
    if (team::Protected()) return 1;
    uint8_t* elem = reinterpret_cast<uint8_t*>(const_cast<float*>(enemyPos)) - game::kElemPos;
    if (creature_ai::Sheltered()) {   // v40: creatures and their snowballs (17), never fire, spikes or a pit
        uint32_t how = 0;
        game::ReadU32(type + game::kTypeBehaviour, how);
        if (game::IsCreatureType(type) || how == 17) return 1;
    }
    if (IsBall(elem)) {   // v26
        game::Vec3 me{};
        if (IsBack(elem) || (game::GetPos(me) && TryReturnBall(elem, { enemyPos[0], enemyPos[1], enemyPos[2] }, me))) return 1;
    }
    if (creature_ai::Harmless(elem) || hazards::Diving(elem) || (!adventure::On() && adventure::Stunned(elem))) return 1;   // v20: staggered, or open after its strike
    {   // v24
        game::Vec3 me{};
        if (game::GetPos(me) && TrySwingParry(elem, enemyPos[0] - me.x, enemyPos[2] - me.z)) return 1;
    }
    if (creature_ai::Preparing(elem) || (adventure::On() && creature_ai::Walled(elem))) return 1;
    // v19.3: he strikes first. The creature a swing is aimed at can't hurt him until the swing is through.
    if (g_aimElem && !creature_ai::Unmoved(elem) && (g_atk == 1 || g_atk == 2 || g_atk == 4) && SwingTime() <= adv::HitTo(g_atk) && elem == g_aimElem) return 1;
    // v120: the creature that cost him a bell and still stands in him doesn't take the next one for that: it goes back first (creature_ai::Breathe).
    static uint8_t* inside = nullptr;
    static double insideAt = 0.0, insideSince = 0.0;
    const double touchedAt = Now();
    if (elem == inside && touchedAt - insideAt < 0.25 && touchedAt - insideSince < 3.0) { insideAt = touchedAt; return 1; }
    static double saidAt = 0.0;
    if (creature_ai::Measured() && game::IsCreatureType(type) && touchedAt - saidAt > 0.5) { saidAt = touchedAt; Log(LogLevel::Info, "its touch counts: %s", creature_ai::Doing(elem).c_str()); }
    if (bells::Absorb()) {   // creatures, traps and shots alike: a bell for the hit, and he goes on as he was
        if (elem != inside || touchedAt - insideAt >= 0.25 || touchedAt - insideSince >= 3.0) insideSince = touchedAt;
        if (game::IsCreatureType(type)) { inside = elem; insideAt = touchedAt; }
        return 1;
    }
    game::Vec3 feet{};
    if (team::BubbleAllowed() && Playing() && game::GetPos(feet)) {
        game::Vec3 safe = feet;
        float yaw = 0.f;
        if (AirTime() > 0.f) pit::LastSafe(safe, yaw);   // hit in the air: come out on solid ground
        if (team::Fell(safe, false, "a hit")) return 1;
    }
    const core::CreatureSet rules = herd::Rules();
    float rushX = 0.f, rushZ = 0.f;
    const bool rushed = creature_ai::Rushing(elem, &rushX, &rushZ);   // v38: always thrown far, the way it ran
    const bool off = adventure::On() && !rushed && rules.knock == 0 && IsBall(elem) && creature_ai::Perched();   // v49: off his safe place
    const int thrown = rushed ? 2 : off ? 1 : rules.knock;   // v37
    if ((!adventure::On() && !thrown) || !Playing() || !game::GetPos(feet)) return 0;
    const game::Vec3 from{ enemyPos[0], enemyPos[1], enemyPos[2] };
    const game::Vec3 away = rushed ? game::Vec3{ feet.x - rushX, feet.y, feet.z - rushZ } : from;
    // v17.2 guard: the sack stops what comes from the front, a small push back.
    float gx = 0.f, gz = 1.f;
    uint32_t behaviour = 0;
    game::ReadU32(type + game::kTypeBehaviour, behaviour);
    const bool blockable = game::IsCreatureType(type) || behaviour == 17;   // creatures and their snowballs (17 Bullet), not fire or spikes
    const adv::Knock how = adv::KnockOf(blockable ? thrown : 0, creature_ai::Charging(elem));
    if (!adventure::On()) {   // v37: without hearts the throw takes the place of the lost life; the fall costs one
        if (!blockable) return 0;
        if (Now() < g_knockSafeUntil) return 1;
        g_knockSafeUntil = Now() + adv::kProtect;
        StartKnock(feet, away, how);
        creature_ai::HurtSanta(elem);
        game::PlaySound("Player_Hurt", &feet, 1.0f);
        ExpLog("thrown back %.1f m", double(how.Reach()));
        return 1;
    }
    if (g_guard && blockable && !(rushed && rules.nightmare) && Facing(gx, gz) && lockm::Blocks(gx, gz, from.x - feet.x, from.z - feet.z)) {
        if (adventure::Stunned(elem)) return 1;
        if (!creature_ai::Parry(elem)) adventure::Stun(elem, 0.8);
        g_knockX = -gx;
        g_knockZ = -gz;
        g_knock = adv::KnockOf(0, false);
        g_knockLeft = 0.08f;
        const game::Vec3 at{ feet.x + gx * 0.6f, feet.y + 0.9f, feet.z + gz * 0.6f };
        game::SpawnPresentSparkle(at, 0);
        game::PlaySound("Jumper_Action", &at, 0.7f);
        ExpLog("guard: blocked");
        return 1;
    }
    bool knock = false;
    if (!adventure::Absorb(elem, feet, from, (g_dash != DashState::None && adv::DashSafe(g_dashTime)) || g_dodge != 0, knock,
                           blockable ? rules.damage : 1)) return 0;
    if (knock) { StartKnock(feet, away, how); creature_ai::HurtSanta(elem); if (off) ExpLog("a snowball pushes him off his high place"); }
    return 1;
}

extern "C" int __stdcall ScitStompDecide(uint8_t* type, const float* enemyPos) {
    const int unhurt = TouchDecide(type, enemyPos);
    if (!unhurt) pit::Touched(type, enemyPos);
    return unhurt;
}

extern "C" __declspec(naked) void ScitStompThunk() {
    __asm {
        // [esp] ret, [esp+4] santaCenter*, [esp+8] enemyPos*; ecx = element type; xmm3 = radius
        push ecx
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        call dword ptr [g_scitOrigHitTest]   // thiscall, ret 8
        pop ecx
        test al, al
        jz done
        push eax
        // An LTCG caller may keep values in xmm6/7 (HitTest only clobbers xmm0-5): preserve them.
        sub esp, 32
        movdqu xmmword ptr [esp], xmm6
        movdqu xmmword ptr [esp + 16], xmm7
        push dword ptr [esp + 44]            // enemyPos
        push ecx                             // type
        call ScitStompDecide
        movdqu xmm6, xmmword ptr [esp]
        movdqu xmm7, xmmword ptr [esp + 16]
        add esp, 32
        test eax, eax
        pop eax
        jz done
        xor eax, eax                         // stomp: "no hit"
    done:
        ret 8
    }
}

// v18: the game's pickup test (0x426E60, the same function as the enemies'). 1: not picked up now.
extern "C" int __stdcall ScitPickupDecide(const float* pos) {
    return team::HoldPickup(reinterpret_cast<uint8_t*>(const_cast<float*>(pos)) - game::kElemPos) ? 1 : 0;
}
extern "C" __declspec(naked) void ScitPickupThunk() {
    __asm {
        // [esp] ret, [esp+4] santaCenter*, [esp+8] elementPos*; ecx = element type; xmm3 = radius
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        call dword ptr [g_scitOrigHitTest]   // thiscall, ret 8
        test al, al
        jz done
        push eax
        sub esp, 32
        movdqu xmmword ptr [esp], xmm6
        movdqu xmmword ptr [esp + 16], xmm7
        push dword ptr [esp + 44]            // elementPos
        call ScitPickupDecide
        movdqu xmm6, xmmword ptr [esp]
        movdqu xmm7, xmmword ptr [esp + 16]
        add esp, 32
        test eax, eax
        pop eax
        jz done
        xor eax, eax                         // "not touching"
    done:
        ret 8
    }
}


void Install() {
    if (!game::Ready()) return;
    if (!game::CallsReady()) {
        Log(LogLevel::Warn, "Game functions differ from the known build: dash, bounce kills and gift finder disabled");
        return;
    }
    for (bool capsule : { true, false }) {
        int matches = 0;
        void** vtbl = FindCctVtable(capsule, matches);
        const char* name = capsule ? "capsule" : "box";
        if (!vtbl) { Log(LogLevel::Warn, "%s controller vtable not identified (%d candidates)", name, matches); continue; }
        Hooked& h = g_hooked[g_numHooked];
        h.vtbl = vtbl;
        h.orig = reinterpret_cast<MoveFn>(vtbl[kSlotMove]);
        h.getState = reinterpret_cast<GetStateFn>(vtbl[kSlotGetState]);
        if (game::PatchPointer(&vtbl[kSlotMove], reinterpret_cast<void*>(&HookMove))) {
            ++g_numHooked;
            Log(LogLevel::Info, "%s controller move hooked (dash, physics steps)", name);
        }
    }
    g_scitOrigHitTest = game::Rva(game::kRvaHitTest);
    if (game::PatchCall(game::kRvaHitTestCall, game::kRvaHitTest, reinterpret_cast<void*>(&ScitStompThunk)))
        Log(LogLevel::Info, "Enemy hit test hooked (bounce kills)");
    else
        Log(LogLevel::Warn, "Enemy hit test call differs: bounce kills unavailable");
    if (game::PatchCall(game::kRvaPickupTestCall, game::kRvaHitTest, reinterpret_cast<void*>(&ScitPickupThunk)))
        Log(LogLevel::Info, "Pickup test hooked (twin presents)");
    else
        Log(LogLevel::Warn, "Pickup test call differs: twin presents open for one");
}

namespace {
// v17.1 Adventure, soft aim: the swing turns Santa to the nearest creature in front and steps him into reach.
void SoftAim() {
    game::Vec3 feet{};
    float fx = 0.f, fz = 1.f;
    uint8_t* pl = game::Player();
    if (!pl || !game::GetPos(feet) || !Facing(fx, fz)) return;
    std::vector<adv::Target> list;
    std::vector<uint8_t*> elems;
    game::Vec3 at{};
    uint8_t* lockedElem = nullptr;
    const bool locked = lock::HasTarget(&at, &lockedElem);   // v17.2: the creature locked onto is always the one meant
    if (locked) {
        list.push_back({ at.x - feet.x, at.y - (feet.y + 0.8f), at.z - feet.z });
        elems.push_back(lockedElem);
        if (std::fabs(list[0].dy) > 1.5f || std::hypot(list[0].dx, list[0].dz) > adv::kAimRange) return;
    } else {
        game::ForEachElement([&](const game::Element& e) {
            if (!lock::IsTarget(e)) return true;
            const game::Vec3 a = lock::AimPoint(e);
            list.push_back({ a.x - feet.x, a.y - (feet.y + 0.8f), a.z - feet.z,
                             adventure::On() && creature_ai::Danger(e.elem) });
            elems.push_back(e.elem);
            return true;
        });
    }
    const int i = locked ? 0 : adv::PickTarget(list, fx, fz);
    if (i < 0) return;
    g_aimElem = elems[size_t(i)];
    const float d = std::sqrt(list[size_t(i)].dx * list[size_t(i)].dx + list[size_t(i)].dz * list[size_t(i)].dz);
    if (d < 0.05f) return;
    g_lungeX = list[size_t(i)].dx / d;
    g_lungeZ = list[size_t(i)].dz / d;
    // Meet an incoming attack at sack range without stepping into its body.
    g_lungeLeft = adventure::On() && creature_ai::Danger(g_aimElem) ?
        std::max(0.f, d - adv::Reach(g_atk, true)) : adv::StepTo(d);
    game::WriteF(pl + game::kPlayerYaw, exp::YawFacing(g_lungeX, g_lungeZ));
    game::WriteF(pl + game::kPlayerYawVel, 0.f);
}

// v19.3: a creature that took a hit and stays up goes back a little, along its own path (adv::PushAlong).
void StartPush(const game::Element& e, float dx, float dz) {
    game::Vec3 a{}, b{};
    if (e.behaviour != 13 && e.behaviour != 18) return;
    for (int i = 0; i < 3; ++i)
        if (!game::ReadF(e.elem + game::kElemPrev + 4 * i, (&a.x)[i]) || !game::ReadF(e.elem + game::kElemTarget + 4 * i, (&b.x)[i])) return;
    const float by = adv::PushAlong(e.pos.x, e.pos.z, a.x, a.z, b.x, b.z, dx, dz, adv::kPush);
    if (by == 0.f || std::fabs(b.y - a.y) > 0.3f) return;   // level ground only
    const float l = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z));
    g_pushElem = e.elem;
    g_pushX = (b.x - a.x) / l * by;
    g_pushZ = (b.z - a.z) / l * by;
    g_pushLeft = 1.f;
    g_pushAt = Now();
}
void PushFrame() {
    if (!g_pushElem) return;
    const double now = Now();
    const float part = std::min(g_pushLeft, float(now - g_pushAt) / adv::kPushTime);
    g_pushAt = now;
    g_pushLeft -= part;
    bool found = false;
    game::ForEachElement([&](const game::Element& e) {   // it may be gone with its level
        if (e.elem != g_pushElem) return true;
        found = !(e.flags & 1u) && game::WriteF(e.elem + game::kElemPos, e.pos.x + g_pushX * part) &&
                game::WriteF(e.elem + game::kElemPos + 8, e.pos.z + g_pushZ * part);
        return false;
    });
    if (!found || g_pushLeft <= 0.f) g_pushElem = nullptr;
}

void StartAttack(int kind) {
    creature_ai::EndShelter();   // v40
    g_atk = kind;
    g_atkAt = Now();
    g_hitAt = -1.0;
    g_aimElem = nullptr;
    g_diveLanded = false;
    g_atkLen = kind == 5 ? kDiveMax : kind >= 3 ? kSpinLen : AdvSack() ? adv::kSwingLen : kSwipeLen;
    g_lungeLeft = 0.f;
    g_swingHit.clear();
    if (kind != 3 && kind != 5 && AdvSack()) SoftAim();
    g_atkQueued = false;
    if (kind == 3 || kind == 5) g_spinUsed = true;
    game::Vec3 feet{};
    if (game::GetPos(feet)) game::PlaySound("Player_Jump_2nd", &feet, 0.45f);
    if (++g_atkLogs <= 20) diagnostics::Logger::Instance().Log(LogLevel::Info, "exp", "sack %s", kind == 5 ? "jump attack" : kind == 4 ? "last swing" : kind == 3 ? "spin" : (kind == 2 ? "swipe 2" : "swipe"));
}

// The swing's hit window: creatures in reach are defeated (the same "consumed" bit the stomp sets, so the
// game brings them back with a respawn as it does presents).
void AttackHits() {
    const double t = SwingTime();
    const bool spin = g_atk == 3 || g_atk == 4;      // all around
    if (g_atk == 5 ? !g_diveLanded || Now() - g_diveLandAt > 0.15 : t < adv::HitFrom(g_atk) || t > adv::HitTo(g_atk)) return;
    game::Vec3 feet{};
    float fx = 0.f, fz = 1.f;
    if (!game::GetPos(feet)) return;
    const bool haveFacing = Facing(fx, fz);
    const float reach = adv::Reach(g_atk, AdvSack());
    if (adventure::On() && haveFacing && g_atk <= 4) {
        const float phase = float((t-adv::HitFrom(g_atk))/(adv::HitTo(g_atk)-adv::HitFrom(g_atk)));
        snow::Swing({{feet.x,feet.y+.83f,feet.z},23+g_atk,reach,phase,
                     std::atan2(fx,fz)*57.29578f},GetTickCount64());
    }
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourBullet && !(e.flags & 3)) {   // v26
            const float bx = e.pos.x - feet.x, bz = e.pos.z - feet.z;
            if (bx * bx + bz * bz < (reach + 1.2f) * (reach + 1.2f) && std::fabs(e.pos.y - feet.y - 0.8f) < 1.8f) TryReturnBall(e.elem, e.pos, feet);
            return true;
        }
        if (!lock::IsTarget(e)) return true;
        float yoff = 0.f, rad = 0.5f;
        game::ReadF(e.type + game::kTypeSphereYOff, yoff);
        game::ReadF(e.type + game::kTypeSphereRadius, rad);
        const float dx = e.pos.x - feet.x, dz = e.pos.z - feet.z;
        const float hd = std::sqrt(dx * dx + dz * dz);
        if (std::find(g_swingHit.begin(), g_swingHit.end(), e.elem) != g_swingHit.end()) return true;
        if (hd > reach + std::clamp(rad, 0.f, 1.5f) * 0.5f) return true;
        if (std::fabs(e.pos.y + yoff - (feet.y + 0.8f)) > 1.5f) return true;
        if (!spin && haveFacing && hd > 0.5f && (dx * fx + dz * fz) / hd < 0.5f) return true;   // 120 degrees in front
        const game::Vec3 at{ e.pos.x, e.pos.y + yoff, e.pos.z };
        if (TrySwingParry(e.elem, dx, dz)) { g_swingHit.push_back(e.elem); return true; }   // v24: this swing turned it away, the next one hits
        if (creature_ai::Rushing(e.elem)) return true;   // v38: only a parry stops a rush
        if (!HitCreature(e.elem, e.flags, at, g_atk >= 4 ? 2 : 1)) return true;
        g_swingHit.push_back(e.elem);
        g_graceElem = e.elem;
        g_graceUntil = Now() + kStompGrace;
        if (g_hitAt < 0.0) g_hitAt = Now();
        g_lungeLeft = 0.f;
        Impact(at, g_atk >= 4);
        uint32_t after = 1;
        if (game::ReadU32(e.elem + game::kElemFlags, after) && !(after & 1u) && hd > 0.05f && !creature_ai::Managed(e.elem)) StartPush(e, dx / hd, dz / hd);
        if (g_atkLogs < 40) { ++g_atkLogs; diagnostics::Logger::Instance().Log(LogLevel::Info, "exp", "sack hit a creature (%.1f m)", double(hd)); }
        return true;
    });
}

// Every input frame while playing.
void AttackFrame(bool held, bool airborne) {
    const bool press = held && !g_atkHeldPrev;
    g_atkHeldPrev = held;
    if (!airborne) g_spinUsed = false;
    if (!SackOn()) { g_atk = 0; g_lungeLeft = 0.f; return; }
    const bool blocked = g_dodge || g_knockLeft > 0.f || OnLedge() || Pounding() || g_dash != DashState::None || g_exp == Exp::Slide || g_exp == Exp::WallRun;
    if (g_atk != 0) {
        if (blocked) { g_atk = 0; g_lungeLeft = 0.f; return; }
        if (g_atk == 5) {   // v17.2: until the landing, then the blow
            if (!airborne && !g_diveLanded) {
                g_diveLanded = true;
                g_diveLandAt = Now();
                game::Vec3 feet{};
                if (adventure::On() && game::GetPos(feet))
                    snow::Emit(feet,snow::Event::Pound,GetTickCount64());
            }
            AttackHits();
            if (g_diveLanded ? Now() - g_diveLandAt >= kDiveLand : Now() - g_atkAt >= kDiveMax) g_atk = 0;
            return;
        }
        const double t = SwingTime();
        if (press && adv::QueueSwing(g_atk,AdvSack(),adventure::On(),t,g_atkLen)) g_atkQueued = true;
        AttackHits();
        // v19.3: the follow-through gives way to the next swing or a jump.
        const bool cut = AdvSack() && g_atk != 3 && t >= double(adv::kSwingCut * g_atkLen) && (airborne || g_atkQueued);
        if (t >= g_atkLen || cut) {
            const int next = !g_atkQueued || airborne ? 0 : g_atk == 1 ? 2 : 4;
            g_atk = 0;
            if (next) StartAttack(next);
        }
        return;
    }
    if (!press || blocked || (airborne && g_spinUsed)) return;
    // A buffered combo tap must not invalidate the opening swing's parry.
    g_swingBefore = g_swingPress;
    g_swingPress = Now();
    if (!airborne) StartAttack(1);
    else if (!g_spinUsed) StartAttack(lock::HasTarget() ? 5 : 3);
}
} // namespace

void OnPad(const XINPUT_GAMEPAD& raw) { g_pad = raw.wButtons; g_padState = raw; }
XINPUT_GAMEPAD PadRaw() { return g_padState; }
bool JumpHeld() { return g_jumpHeld; }
void EndForBounce() {
    ResetMoves();
    g_hopActive = false;
}

bool CanStrafe() {
    return Playing() && !lock::Held() && !analog::Active() && !OnLedge() && !team::Down() && !g_dodge && g_knockLeft <= 0.f &&
           (g_exp == Exp::None || g_exp == Exp::WallKick);
}

void OnSchemeInput(uint32_t* out) {
    if (!out) return;
    if (game::Held()) {   // v122: the partner is in a menu, and this game waits: no press may pile up for afterwards
        ResetMoves();
        out[0] = out[1] = 0;
        return;
    }
    if (shooter::On()) {   // v54 Blizzard: none of these moves, its own input
        ResetMoves();
        shooter::Input(out);
        FinderUpdate();   // v80: its finder
        travel::Update();   // v127
        if (coop::Active() && game::InLevel()) {   // v125
            pit::Watch();
            pit::Step();
            if (shooter::Playing()) {
                if (!team::Down()) pit::Frame(AirTime() > 0.f);   // over a pit: frozen on the last solid ground
                team::Frame(AirTime() > 0.f);
            }
        }
        return;
    }
    if (night::On()) {   // v60 Long Night: the same
        ResetMoves();
        night::Input(out);
        return;
    }
    const auto& c = Cfg();
    const bool focused = GameFocused();
    const WORD pad = g_pad.load();
    const bool dashHeld = (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || (focused && KeyDown(VK_LSHIFT));
    const bool finderHeld = (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || (focused && KeyDown(VK_TAB));
    g_jumpHeld = (pad & XINPUT_GAMEPAD_A) || (focused && KeyDown(VK_SPACE));
    if (g_jumpHeld && !g_jumpHeldPrev) g_jumpPressAt = Now();
    g_jumpHeldPrev = g_jumpHeld;
    g_dashButton = dashHeld;
    const bool poundHeld = (pad & XINPUT_GAMEPAD_B) || (focused && KeyDown(VK_LCONTROL));
    const bool attackHeld = (pad & XINPUT_GAMEPAD_X) || (focused && KeyDown('F'));
    // v17.2 Adventure: LT / right mouse locks on, RT / Q holds the sack up.
    static bool padLast = true;
    const XINPUT_GAMEPAD raw = PadRaw();
    if (raw.wButtons || raw.bLeftTrigger > 60 || raw.bRightTrigger > 60 || std::abs(int(raw.sThumbLX)) > 12000 || std::abs(int(raw.sThumbLY)) > 12000) padLast = true;
    else if (focused && (KeyDown('W') || KeyDown('A') || KeyDown('S') || KeyDown('D') || KeyDown(VK_UP) || KeyDown(VK_SPACE) || KeyDown(VK_RBUTTON))) padLast = false;
    const bool guardHeld = raw.bRightTrigger > 60 || (focused && KeyDown('Q'));
    lock::Input((raw.bLeftTrigger > 60 || (focused && KeyDown(VK_RBUTTON))) && !OnLedge(), Playing(), padLast);
    {   // v120: turned by a wall
        static double turnedAt = 0.0;
        const float past = float(std::clamp(Now() - turnedAt, 0.0, 0.05));
        turnedAt = Now();
        float x = 0.f, z = 0.f, yaw = 0.f;
        uint8_t* pl = game::Player();
        if (pl && FaceHeld(x, z)) {
            const bool kick = x == 0.f && z == 0.f;
            if ((kick || g_exp == Exp::WallRun || analog::Active()) && game::ReadF(pl + game::kPlayerYaw, yaw)) {
                game::WriteF(pl + game::kPlayerYaw, exp::FaceStep(yaw, kick ? g_faceYaw : exp::YawFacing(x, z), past, kick ? exp::kFaceTurn : 540.f));
                game::WriteF(pl + game::kPlayerYawVel, 0.f);
            }
        }
    }
    // 3D analog movement rewrites the game's tank input first (dash and dash-jump then read its "forward").
    analog::Frame();
    analog::FixOutput(out);
    CameraFixOutput(out);
    travel::Update();
    if (!g_forceForward) g_forwardHeld = (out[0] & 2) != 0;

    static double lastStep = 0.0;
    const double now = Now();
    const float dt = float(std::fmin(0.1, std::fmax(0.0, now - lastStep)));
    lastStep = now;

    if (game::InLevel()) { pit::Watch(); pit::Step(); }
    if (!Playing()) {
        ResetMoves();
        g_poundHeldPrev = poundHeld;
        g_dashHeldPrev = dashHeld;
        g_finderHeldPrev = finderHeld;
        g_atkHeldPrev = attackHeld;
        FinderUpdate();
        return;
    }

    // Gift finder
    if (c.gameplay_enabled && c.gift_finder && finderHeld && !g_finderHeldPrev) FinderPress();
    g_finderHeldPrev = finderHeld;
    FinderUpdate();

    if (!team::Down() && pit::Frame(AirTime() > 0.f)) ResetMoves();   // v17.1: caught above a pit
    if (team::Frame(AirTime() > 0.f)) {   // v18: in a bubble
        ResetMoves();
        out[0] &= ~(2u | 4u);
        g_poundHeldPrev = poundHeld;
        g_dashHeldPrev = dashHeld;
        g_atkHeldPrev = attackHeld;
        return;
    }

    // Dash
    const bool airborne = AirTime() > 0.f;
    if (!airborne) g_headHits.clear();
    if (!airborne && g_wasAirborne) {
        if (g_airDashUsed && dashHeld && AdvDash()) g_sprint.on = true;   // v19.1: held through the landing
        g_airDashUsed = false;
        g_dashJump = false;
    }
    g_wasAirborne = airborne;
    if (g_cooldown > 0.f) g_cooldown -= dt;
    const bool on = Active().dash != 0;
    if (!on) ResetDash();
    // Experimental. B / Left Ctrl: hanging = let go, in the air = ground pound, on the ground = belly slide.
    const bool poundPress = poundHeld && !g_poundHeldPrev;
    const bool backHeld = (out[0] & 4u) != 0;
    if (!ExpOn()) ResetExp();
    else if (g_exp == Exp::Hang) {
        float sx = 0.f, sz = 0.f;
        analog::StickWorld(sx, sz);
        const bool climb = g_hang.Climb(g_forwardHeld, sx * sx + sz * sz < 0.09f, g_expTime);
        if (poundPress || backHeld) {
            g_exp = Exp::None;
            g_ledgeCooldownUntil = Now() + 0.5;
            ExpLog("ledge: let go");
        } else if (climb && g_hangRoom) {
            ClimbFromHang();
        }
        out[0] &= ~(2u | 4u);   // the game must not walk or turn Santa off the ledge
    } else if (Active().exp_ground_pound && poundPress && airborne && AirTime() > 0.1f && !Pounding() && !OnLedge() && !g_dodge) {
        if (g_dash != DashState::None) EndDash("pound");
        g_dashJump = false;
        g_hopActive = false;
        g_longJump = false;
        SetExp(Exp::PoundHover);
        game::Vec3 feet{};
        if (game::GetPos(feet)) game::PlaySound("Player_Jump_2nd", &feet, 0.8f);
        ExpLog("pound start");
    } else if (Active().exp_slide && poundPress && !airborne && g_exp == Exp::None && g_dash == DashState::None && !g_dodge) {
        game::Vec3 v{};
        float fx = 0.f, fz = 0.f;
        const float run = std::max(1.f, game::MoveSpeed());
        const float speed = game::GetVelocity(v) ? std::sqrt(v.x * v.x + v.z * v.z) : 0.f;
        if (speed > 0.6f * run && Facing(fx, fz)) {
            g_slideDirX = fx;
            g_slideDirZ = fz;
            g_slideSpeed = std::max(speed, run) * 1.5f;
            SetExp(Exp::Slide);
            game::Vec3 feet{};
            if (game::GetPos(feet)) game::PlaySound("Player_Jump_2nd", &feet, 0.6f);
            ExpLog("slide at %.1f m/s", double(g_slideSpeed));
        }
    }
    g_slideHeld = poundHeld;
    PushFrame();
    AttackFrame(attackHeld, airborne);
    BallsFrame();
    g_guard = guardHeld && adventure::On() && !airborne && g_atk == 0 && !g_dodge && g_dash == DashState::None && g_exp == Exp::None;
    if (g_exp == Exp::Climb || g_exp == Exp::Catch) out[0] &= ~(2u | 4u);
    if (g_atk || g_guard || g_dodge || g_knockLeft > 0.f || lock::Held() || OnLedge() || Pounding() || g_exp == Exp::Slide) g_sprint.Stop();
    g_poundHeldPrev = poundHeld;
    if (on && dashHeld && !g_dashHeldPrev && g_dash == DashState::None && g_cooldown <= 0.f && !Pounding() && !OnLedge() && !g_dodge) {
        const bool byPad = (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
        if (!airborne) StartDash(true, byPad);
        else if (!g_airDashUsed) StartDash(false, byPad);
    }
    if (g_dash == DashState::Ground && !dashHeld) g_dashReleased = true;
    g_dashHeldPrev = dashHeld;

    // A ground dash runs Santa's own run (animation, footsteps): report "forward" to the game.
    g_forceForward = g_dash == DashState::Ground;
    if (g_forceForward) out[0] = (out[0] | 2u) & ~4u;
}

bool OnJumpPress() {
    if (team::Down()) return true;   // v18
    // v17.2: locked on, a jump sideways or back is a dodge.
    if (g_dodge || g_dodgeReq) return Playing();
    if (lock::Held() && Playing() && AirTime() <= 0.f && g_knockLeft <= 0.f && g_exp == Exp::None && g_dash == DashState::None) {
        float sx = 0.f, sz = 0.f, yaw = 0.f;
        analog::StickWorld(sx, sz);
        if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
        g_dodgeReq = lockm::Dodge(lockm::ToLocal(sx, sz, lock::Heading(yaw)));
        if (g_dodgeReq) return true;
    }
    if (!ExpOn() || !Playing() || Pounding()) return false;
    if (g_exp == Exp::Climb || g_exp == Exp::Catch) return true;   // already climbing: swallow it
    if (g_exp == Exp::Hang) {
        float sx = 0.f, sz = 0.f;
        analog::StickWorld(sx, sz);
        if (AdvLedge() && sx * g_toWallX + sz * g_toWallZ < -0.4f) {   // v19.1: away from the wall, a jump's height
            g_ledgeCooldownUntil = Now() + 0.5;
            g_kickX = -g_toWallX;
            g_kickZ = -g_toWallZ;
            game::SetVelocity(game::Vec3{ g_kickX * kKickOut, game::JumpForce(), g_kickZ * kKickOut });
            if (uint8_t* pl = game::Player()) {
                KeepFacing(exp::YawFacing(g_kickX, g_kickZ));
                game::WriteF(pl + game::kPlayerYawVel, 0.f);
            }
            game::AllowDoubleJumpAgain();
            SetExp(Exp::WallKick);
            g_leapAt = Now();
            g_kickAnimAt = -1.0;
            game::Vec3 feet{};
            if (game::GetPos(feet)) game::PlaySound("Player_Jump", &feet, 0.8f);
            ExpLog("ledge: leap off");
            return true;
        }
        if (g_hangRoom) ClimbFromHang();
        return true;
    }
    if (g_exp == Exp::WallRun) {
        // Kick away from the wall being run on.
        g_wallAt = Now();
        g_wallNX = g_runNX;
        g_wallNZ = g_runNZ;
        g_exp = Exp::None;
        g_wallRunCooldownUntil = Now() + 0.3;
    } else if (!Active().exp_wall_jump) {
        return false;
    }
    if (AirTime() <= 0.05f || g_wallAt < 0.0 || Now() - g_wallAt > 0.15 || g_wallJumps >= 3) return false;
    uint8_t* pl = game::Player();
    if (!pl) return false;
    if (g_dash != DashState::None) EndDash("wall jump");
    g_dashJump = false;
    g_hopActive = false;
    const game::Vec3 v{ g_wallNX * kKickOut, game::JumpForce() * 0.95f, g_wallNZ * kKickOut };
    if (!game::SetVelocity(v)) return false;
    KeepFacing(exp::YawFacing(g_wallNX, g_wallNZ));
    game::WriteF(pl + game::kPlayerYawVel, 0.f);
    g_ranNX = g_ranNZ = 0.f;
    g_wallHold.Let();
    game::AllowDoubleJumpAgain();
    SetExp(Exp::WallKick);
    g_kickAnimAt = Now();
    g_longJump = false;
    g_kickX = g_wallNX;
    g_kickZ = g_wallNZ;
    g_wallAt = -1.0;
    ++g_wallJumps;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        game::SpawnPresentSparkle(feet, 1);
        game::PlaySound("Player_Jump_2nd", &feet, 0.8f);
    }
    ExpLog("wall jump %d", g_wallJumps);
    return true;
}

AnimRequest GetAnimRequest() {
    if (night::On()) return night::Anim();   // v60: its swings and its dash
    if (!Playing()) return {};
    const double now = Now();
    auto make = [](int clip, double since, float length, bool held) {
        AnimRequest r;
        const float ph = float((Now() - since) / std::max(0.01f, length));
        if (ph >= 1.f && !held) return r;
        r.clip = clip;
        r.serial = uint32_t(since * 1000.0) ^ uint32_t(clip << 24);
        r.phase = std::min(ph, 0.999f);
        r.length = length;
        r.fine = Cfg().santa_anims == 1 || Cfg().santa_anims == 3;
        return r;
    };
    const bool fine = Cfg().santa_anims == 1 || Cfg().santa_anims == 3;   // v97: these moves have clips of their own there
    // The stances: up in a moment, then he breathes. (The older clips are a pose that holds.)
    auto stance = [&](int clip, uint32_t serial) {
        static double since = -1.0, seen = -1.0;
        static int was = -1;
        if (was != clip || now - seen > 0.15) since = now;
        was = clip;
        seen = now;
        AnimRequest r;
        r.clip = clip;
        r.serial = serial;
        r.fine = fine;
        r.length = 0.15f;
        r.phase = 0.999f;
        if (fine) {
            const float t = float(now - since), in = 0.15f;
            const float turn = (t - in) / santa_anim::kStanceTurn;
            r.phase = t < in ? santa_anim::kStanceIn * t / in : santa_anim::kStanceIn + (1.f - santa_anim::kStanceIn) * (turn - std::floor(turn));
            r.length = santa_anim::kStanceTurn;
        }
        return r;
    };
    // v17.2 Adventure
    if (g_knockAt >= 0.0 && now - g_knockAt < 0.35) return make(santa_anim::kMvKnock, g_knockAt, 0.35f, false);
    if (g_dodge) return make(g_dodge == 3 ? santa_anim::kMvBack : g_dodge == 2 ? santa_anim::kMvSideHopR : santa_anim::kMvSideHopL, g_dodgeAt, g_dodgeLen, true);
    if (g_atk == 5) return g_diveLanded ? make(santa_anim::kMvJumpAtkLand, g_diveLandAt, kDiveLand, true) : make(santa_anim::kMvJumpAtk, g_atkAt, fine ? 0.6f : 0.2f, true);
    // v23: the dash on the ground. A long one holds the glide; a hop that the game didn't take glides too.
    if (g_dash == DashState::Ground && g_dashClip >= 0 && (Cfg().santa_anims == 1 || Cfg().santa_anims == 3) && (!g_dashHop || g_dashTime > 0.08f)) {
        AnimRequest r = make(g_dashClip, g_dashAt, 0.28f, true);
        r.phase = AdvDash() ? std::clamp(g_dashTime / std::max(0.01f, g_dashLimit), 0.f, 0.999f) : std::min(g_dashTime / 0.28f, 0.6f);
        return r;
    }
    // v44: the dash in the air is a dive; after it the clip brings him back into the fall, unless he does something else.
    if (santa_anim::IsDive(g_dashClip) && (Cfg().santa_anims == 1 || Cfg().santa_anims == 3)) {
        const bool out = g_dash == DashState::None && g_diveEnd >= 0.0 && now - g_diveEnd < santa_anim::kDiveOut && AirTime() > 0.f &&
                         g_exp == Exp::None && g_atk == 0 && !g_guard && !g_wallHold.held && g_jumpPressAt < g_dashAt;
        if (g_dash == DashState::Air || out) {
            AnimRequest r = make(g_dashClip, g_dashAt, g_dashLimit / santa_anim::kDiveHold, true);
            r.phase = out ? santa_anim::kDiveHold + (1.f - santa_anim::kDiveHold) * float((now - g_diveEnd) / santa_anim::kDiveOut)
                          : std::min(float(now - g_dashAt) / std::max(0.01f, g_dashLimit), 1.f) * santa_anim::kDiveHold;
            r.phase = std::clamp(r.phase, 0.f, 0.999f);
            return r;
        }
    }
    if (g_guard) return stance(santa_anim::kMvGuard, 1);
    if (g_atk == 0 && lock::Held() && AirTime() <= 0.f && g_dash == DashState::None && g_exp == Exp::None) {
        AnimRequest r;
        if (g_sideSpeed > 0.4f) { r.side = true; r.ground = g_sideSpeed; r.angle = g_sideAngle; return r; }
        float sx = 0.f, sz = 0.f;
        analog::StickWorld(sx, sz);
        if (lock::HasTarget() && sx * sx + sz * sz < 0.04f) {   // standing: ready to fight
            return stance(santa_anim::kMvReady, 2);
        }
        return r;
    }
    // v45: A / D. The same steps as around a locked creature; they follow his real speed.
    if (strafe::Active() && g_atk == 0 && AirTime() <= 0.f && g_dash == DashState::None && g_exp == Exp::None) {
        AnimRequest r;
        r.side = true;
        r.ground = std::max(0.5f, g_groundSpeed);
        r.angle = strafe::Travel();
        return r;
    }
    if (g_atk != 0 && SackOn()) {
        const int clip = g_atk == 4 ? santa_anim::kMvFinish : g_atk == 3 ? santa_anim::kMvSpinAtk : g_atk == 2 ? santa_anim::kMvSwipe2 : santa_anim::kMvSwipe1;
        AnimRequest r = make(clip, g_atkAt, g_atkLen, true);
        r.phase = std::clamp(float(SwingTime() / std::max(0.01f, g_atkLen)), 0.f, 0.999f);
        return r;
    }
    if (!ExpOn()) return {};
    switch (g_exp) {
    case Exp::Hang: {
        AnimRequest r = make(santa_anim::kMvHang, g_stateAt, 0.15f, true);
        r.ledge = g_shimmyWay ? santa_anim::kLeShimmy : santa_anim::kLeHang;
        const float turns = g_shimmyWay ? g_shimmy / santa_anim::kShimmyCycle : float(now - g_stateAt) / 3.f;
        r.ledge_phase = turns - std::floor(turns);
        return r;
    }
    case Exp::Climb: {
        AnimRequest r = make(santa_anim::kMvClimb, g_stateAt, g_climbUp + g_climbFwd, true);
        r.ledge = g_climbLow ? santa_anim::kLeLow : santa_anim::kLeClimb;
        r.ledge_phase = r.phase;
        return r;
    }
    case Exp::Catch: {
        AnimRequest r = make(santa_anim::kMvHang, g_stateAt, exp::kCatchTime, true);
        r.ledge = santa_anim::kLeCatch;
        r.ledge_phase = r.phase;
        return r;
    }
    case Exp::PoundHover: return make(santa_anim::kMvPoundSpin, g_stateAt, kPoundHover, true);
    case Exp::PoundSlam: return make(santa_anim::kMvPoundDrop, g_stateAt, fine ? 0.5f : 0.1f, true);
    case Exp::Slide:
        if (fine) return stance(santa_anim::kMvSlide, uint32_t(g_stateAt * 1000.0));
        return make(santa_anim::kMvSlide, g_stateAt, 0.15f, true);
    case Exp::WallRun: { AnimRequest r; r.stock_state = 1; r.wall_run = g_runSide; r.ground = g_runSpeed; return r; }   // the game's own run, in the air (v120: Enhanced has a run of its own)
    default: break;
    }
    if (g_leapAt >= 0.0 && now - g_leapAt < 0.4) {
        AnimRequest r = make(santa_anim::kMvKick, g_leapAt, 0.4f, true);
        r.ledge = santa_anim::kLeLeap;
        r.ledge_phase = r.phase;
        return r;
    }
    if (g_kickAnimAt >= 0.0 && now - g_kickAnimAt < 0.4) return make(santa_anim::kMvKick, g_kickAnimAt, 0.4f, false);
    if (g_wallHold.held && g_exp == Exp::None) return stance(santa_anim::kMvWall, 3);   // v120
    if (g_poundLandAt >= 0.0 && now - g_poundLandAt < 0.3) return make(santa_anim::kMvPoundLand, g_poundLandAt, 0.3f, false);
    if (g_longJump && fine) {   // v97: the long jump is the air dash's dive, held while he flies
        AnimRequest r = make(santa_anim::kMvDive, g_longAt, 0.5f / santa_anim::kDiveHold, true);
        r.phase = std::min(r.phase, santa_anim::kDiveHold);
        return r;
    }
    if (g_longJump) return make(santa_anim::kMvLong, g_longAt, 0.2f, true);
    return {};
}

void BallFrom(uint8_t* ball, uint8_t* thrower) { if (g_balls.size() < 64) g_balls.push_back({ ball, thrower, false, Now() }); }
bool BallBack(uint8_t* ball) { return IsBack(ball); }
uint8_t* ThrowerOf(uint8_t* ball) { const Ball* b = FindBall(ball); return b && b->thrower ? b->thrower : NearestThrower(ball); }
void BallTurned(uint8_t* ball) {
    if (!IsBall(ball)) return;
    if (!FindBall(ball)) { if (g_balls.size() >= 64) return; g_balls.push_back({ ball, NearestThrower(ball), false, Now() }); }
    Ball& b = *FindBall(ball);
    game::Vec3 at{}, to{};
    for (int i = 0; i < 3; ++i) { game::ReadF(ball + game::kElemPos + 4 * i, (&at.x)[i]); game::ReadF(ball + game::kElemTarget + 4 * i, (&to.x)[i]); }
    const float dx = to.x - at.x, dz = to.z - at.z, l = std::max(0.01f, std::sqrt(dx * dx + dz * dz));
    b.told = true;
    SendBack(b, at, at.x + dx / l, at.z + dz / l);
}
int Noise() {
    if (shooter::Active()) return shooter::Noise();   // v56: a shot is heard far
    if (night::Active()) return night::Noise();
    const double now = Now();
    if (g_dash != DashState::None || g_atk != 0 || g_sprint.k > 1.2f || (g_landAt >= 0.0 && now - g_landAt < 0.3)) return 3;
    if (!g_prevGround) return 2;
    return g_groundSpeed < 0.3f ? 0 : g_groundSpeed < 0.42f * std::max(1.f, game::MoveSpeed()) ? 1 : 2;
}
Motion GetMotion() {
    if (night::Active()) return night::Motion();   // v60
    return { g_groundSpeed, GetVy(), g_prevGround, g_jumpPressAt >= 0.0 && Now() - g_jumpPressAt < 0.25, g_steps.load() > 0, g_sprint.k, g_board.actor != nullptr,
             g_exp == Exp::Climb || (g_climbedAt >= 0.0 && Now() - g_climbedAt < 0.12), g_forwardHeld };
}
bool FaceHeld(float& x, float& z) {
    if (!Playing() || !ExpOn() || g_atk || g_dodge || g_knockLeft > 0.f || lock::Held()) return false;
    if (g_faceUntil >= 0.0 && Now() < g_faceUntil && AirTime() > 0.f) { x = z = 0.f; return true; }
    if (g_exp == Exp::WallRun) { x = g_runTX; z = g_runTZ; return true; }
    if (g_wallHold.held && g_exp == Exp::None) { x = -g_wallNX; z = -g_wallNZ; return true; }
    return false;
}
bool LedgeWall(float& x, float& z) {
    if (!OnLedge() || !AdvLedge()) return false;
    x = g_toWallX;
    z = g_toWallZ;
    return true;
}

uint32_t PhysicsSteps() { return g_steps.load(); }
bool StepCounterLive() { return g_numHooked > 0; }
void FinderAsk(bool hiddenFirst) {
    g_finderForShooter = true;
    g_finderHiddenFirst = hiddenFirst;
    FinderPress();
}
bool NearThing(const float from[3], float reach, float at[3]) {
    float best = reach;
    game::ForEachElement([&](const game::Element& e) {
        const bool creature = game::IsCreatureBehaviour(e.behaviour);
        if (!creature && !PresentLive(e)) return true;
        const float dx = e.pos.x - from[0], dy = e.pos.y - from[1], dz = e.pos.z - from[2], d = std::sqrt(dx * dx + dy * dy + dz * dz) * (creature ? 0.7f : 1.f);
        if (std::fabs(dy) < 2.6f && d < best) { best = d; at[0] = e.pos.x; at[1] = e.pos.y; at[2] = e.pos.z; }
        return true;
    });
    return best < reach;
}
FinderView Finder() {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=finder shows a sample finder, finder0 .. finder2 one of Rosso's vegetables.
    static const int preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "finder") ? strstr(buf, "finder")[6] >= '0' ? 2 + strstr(buf, "finder")[6] - '0' : 1 : 0;
    }();
    if (preview) {
        FinderView v;
        v.visible = true;
        v.fade = 1.f;
        v.angle_deg = 35.f;
        v.distance = 27.f;
        v.height = 4.f;
        v.hidden = true;
        v.left = 9;
        v.variant = preview > 1 ? std::min(preview - 2, 2) : 2;
        v.garden = preview > 1 ? 1 : 0;
        return v;
    }
    return g_view;
}
void OffTrailPresents(std::vector<uint8_t*>& out) {
    out.clear();
    BuildLonely();
    for (const auto& l : g_lonely) if (l.lonely) out.push_back(l.elem);
    if (out.size() >= 4) return;
    for (const auto& l : g_lonely) if (!l.lonely && l.variant == 2) out.push_back(l.elem);
}
DashView Dash() { return { g_dash != DashState::None, !g_airDashUsed }; }

WORD HiddenPadButtons() {
    if (shooter::On()) return shooter::HiddenPadButtons();
    if (night::On()) return night::HiddenPadButtons();
    if (!Playing()) return 0;
    const auto m = Active();
    return adv::HiddenJumpButtons(m.dash != 0, m.exp_ground_pound || m.exp_slide || OnLedge(), Cfg().gameplay_enabled && Cfg().gift_finder);
}

// v73: what a creature's attack on the ground does to him (hazards.cpp): as its touch would, without the creature.
double g_hazardSafeUntil = -1.0;   // v74: after he stopped one
bool HazardHit(float fromX, float fromY, float fromZ) {
    const game::Vec3 from{ fromX, fromY, fromZ };
    game::Vec3 feet{};
    if (!Playing() || !game::GetPos(feet) || Now() < g_hazardSafeUntil) return false;
    const core::CreatureSet rules = herd::Rules();
    const adv::Knock how = adv::KnockOf(rules.knock, false);
    if (!adventure::On()) {
        if (team::Protected() || creature_ai::Sheltered()) return false;
        if (bells::Absorb()) return true;
        if (Now() < g_knockSafeUntil) return false;
        if (!rules.knock) {   // v120: as a creature's touch. It only threw him back, whatever the Bells said
            pit::Struck("an attack on the ground");
            team::OnDie();
            return true;
        }
        g_knockSafeUntil = Now() + adv::kProtect;
        StartKnock(feet, from, how);
        game::PlaySound("Player_Hurt", &feet, 1.0f);
        return true;
    }
    bool knock = false;
    const bool safe = (g_dash != DashState::None && adv::DashSafe(g_dashTime)) || g_dodge != 0;
    if (!adventure::Absorb(nullptr, feet, from, safe, knock, 1)) {
        // Hazards have no native collision handler to finish a lethal hit.
        team::OnDie();
        return true;
    }
    if (knock) StartKnock(feet, from, how);
    return knock;
}

bool ParryReady() {
    if (!SackOn() || g_dodge || g_knockLeft > 0.f || OnLedge() || Pounding() ||
        g_dash != DashState::None || g_exp == Exp::Slide || g_exp == Exp::WallRun) return false;
    if (g_atk == 0) return !g_atkHeldPrev && Now()-g_swingPress >= brain::kParryGap;
    return g_atk <= 4 && brain::Parries(Now(),g_swingPress,g_swingBefore,ParryWindow());
}

SwingView Swing() {
    if (g_atk < 1 || g_atk > 4) return {};
    const double t = SwingTime();
    return { t >= adv::HitFrom(g_atk) && t <= adv::HitTo(g_atk), adv::Reach(g_atk, AdvSack()) };
}
void HazardReward(float x, float y, float z) {
    if (adventure::On()) snow::Emit({x,y+.55f,z},snow::Event::Parry,GetTickCount64());
    g_hazardSafeUntil = Now() + 1.0;
    g_airDashUsed = false;
    const game::Vec3 at{ x, y, z };
    for (int i = 0; i < 4; ++i) game::SpawnPresentSparkle({ x + std::cos(1.57f * float(i)) * 0.5f, y + 0.5f, z + std::sin(1.57f * float(i)) * 0.5f }, i % 3);
    audio::music::ArmPitch(1.6f);
    game::PlaySound("Jumper_Action", &at, 0.9f);
    audio::music::DisarmPitch();
}

} // namespace scit::gameplay::moves
