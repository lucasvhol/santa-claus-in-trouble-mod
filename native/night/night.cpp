// See night.hpp.
#include "night/night.hpp"

#include "anim/anim_data.hpp"
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "core/score_guard.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/random_chapter.hpp"
#include "menu/native_menu.hpp"
#include "random/hard_version.hpp"
#include "rendering/world_camera.hpp"
#include "shooter/enemy_brain.hpp"

#include <windows.h>
#include <Xinput.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace scit::night {
namespace {

using diagnostics::LogLevel;
using rules::Skill;
using rules::V2;
using rules::V3;
namespace sm = shooter::math;
namespace enemy = shooter::enemy;

void Log(const char* fmt, ...) {
    char b[400];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "night", "%s", b);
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

// The game's input manager and the camera's look-at: see shooter.cpp, where they were found.
constexpr uint32_t kMgrLeft = 0x1A4, kMgrRight = 0x1A8, kMgrMouseX = 0x1E8, kMgrMouseY = 0x1EC, kMgrWheel = 0x1D4, kMgrMouseScale = 0x4BC;
constexpr uint32_t kRvaLookAt = 0x765E0;
constexpr uint8_t kLookAtSig[12] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x8B, 0x55, 0x0C, 0x56, 0x8B, 0xF1 };
constexpr float kStep = 1.f / 60.f;
constexpr int kChapter = scit::random::kNight + 1;

// ---- state ----
bool g_on = false, g_armed = false;
double g_beganAt = 0.0;
rules::Hero g_hero;
rules::Stats g_stats;
float g_health = 100.f, g_spirit = 100.f;
int g_flasks = rules::kFlasks, g_flaskKills = 0;
V2 g_vel, g_wish, g_meant;
bool g_grounded = true;
float g_vy = 0.f;
float g_face = 0.f, g_aim = 0.f;                 // degrees: where he looks, where the pointer or the stick points
bool g_pad = false;                              // the last input came from the controller
float g_w = 1920.f, g_h = 1080.f;                // the picture
float g_px = 960.f, g_py = 400.f;                // the pointer, in the picture's pixels
long g_mouseX = 0, g_mouseY = 0;
int g_wheel = 0;
int32_t g_savedLeft = 0, g_savedRight = 0, g_savedX = 0, g_savedJump = 0, g_savedJumpAlt = 0;
bool g_hid = false, g_left = false, g_right = false;
uint8_t* g_scaleAt = nullptr;
float g_scaleWas = 1.f;
double g_lastInput = 0.0;
float g_dist = rules::kCamDist;
// What he is doing.
struct Act { Skill skill = Skill::Count; double at = 0.0; float yaw = 0.f; bool landed = true; int serial = 0; };
Act g_act;
double g_ready[int(Skill::Count)] = {}, g_used[int(Skill::Count)] = {}, g_busyUntil = 0.0, g_dashUntil = 0.0;
V2 g_dashDir;
int g_swings = 0;
double g_protectUntil = 0.0, g_hurtAt = -10.0, g_levelUpAt = -10.0, g_noiseAt = -10.0;
uint32_t g_keysPrev = 0;
WORD g_padPrev = 0;
// The creatures.
struct Foe { int health = 0, most = 0; bool big = false; double hitAt = -10.0; V3 at; };
std::unordered_map<uint8_t*, Foe> g_foes;
std::unordered_set<uint8_t*> g_dead;             // down for good: the game brings them back with every life he loses
int g_foesAll = 0, g_downHere = 0;
struct Ball { V3 pos, vel; float age = 0.f; };
std::vector<Ball> g_balls;
std::vector<Number> g_numbers;
struct Lying { V3 at; rules::Item item; double since = 0.0; };
std::vector<Lying> g_drops;
Arc g_arcs[4];
int g_arcAt = 0;
char g_note[72] = {};
double g_noteAt = -10.0, g_fullAt = -10.0;
uint8_t g_noteRarity = 0;
bool g_bag = false;
int g_pick = 0;
sm::Rng g_rng;
void* g_level = nullptr;
int g_levelNo = 1, g_place = 1, g_presentsSeen = -1, g_presents = 0;
bool g_dying = false, g_done = false, g_dirty = false;
char g_placeName[48] = {};
// The camera between physics steps.
float g_ahead = 0.f, g_camY = 0.f;
bool g_camSet = false;
uint32_t g_lastSteps = 0;
double g_cameraAt = 0.0;
// What the log says once a level: how the game carried the crowd.
double g_fpsFrom = 0.0;
int g_fpsFrames = 0;
float g_worstFrame = 0.f;
bool g_fpsSaid = false;

bool Finished() {
    auto* world = static_cast<uint8_t*>(game::World());
    uint32_t v = 0;
    return world && game::ReadU32(world + 0x1C4, v) && (v & 0xFF) != 0;
}
bool Alive() {
    uint8_t* pl = game::Player();
    float death = -1.f;
    return pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
}
// The mouse and the buttons are the mode's: a level runs and no menu of the game or the mod is over it.
bool Mine() { return On() && g_armed && game::InLevel() && !game::Paused() && !menu::IsOpen(); }

void MouseScale(uint8_t* manager, bool plain) {
    if (plain && manager && !g_scaleAt) {
        float v = 0.f;
        if (!game::ReadF(manager + kMgrMouseScale, v) || !(v > 0.01f && v < 100.f)) return;
        g_scaleAt = manager + kMgrMouseScale;
        g_scaleWas = v;
        game::WriteF(g_scaleAt, 1.f);
    } else if (!plain && g_scaleAt) {
        game::WriteF(g_scaleAt, g_scaleWas);
        g_scaleAt = nullptr;
    }
}

void Note(uint8_t rarity, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(g_note, sizeof g_note, fmt, ap);
    va_end(ap);
    g_noteRarity = rarity;
    g_noteAt = Now();
}

V3 Feet() {
    game::Vec3 f{};
    game::GetPos(f);
    return { f.x, f.y, f.z };
}

// ---- he is kept in scit-night.ini beside the game ----
std::wstring HeroPath() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring p(exe);
    const size_t cut = p.find_last_of(L"\\/");
    return (cut == std::wstring::npos ? std::wstring() : p.substr(0, cut + 1)) + L"scit-night.ini";
}
void PutInt(const wchar_t* key, int v, const std::wstring& path) {
    wchar_t b[32];
    swprintf_s(b, L"%d", v);
    WritePrivateProfileStringW(L"santa", key, b, path.c_str());
}
void PutItem(const wchar_t* section, int i, const rules::Item& it, const std::wstring& path) {
    wchar_t key[16];
    swprintf_s(key, L"%d", i);
    const std::string s = it.Is() ? rules::Pack(it) : std::string();
    const std::wstring w(s.begin(), s.end());
    WritePrivateProfileStringW(section, key, w.empty() ? nullptr : w.c_str(), path.c_str());
}
void Save() {
    g_dirty = false;
    if (Preview()) return;
    const std::wstring path = HeroPath();
    PutInt(L"level", g_hero.level, path);
    PutInt(L"xp", g_hero.xp, path);
    PutInt(L"kills", g_hero.kills, path);
    PutInt(L"deaths", g_hero.deaths, path);
    PutInt(L"found", g_hero.found, path);
    for (int i = 0; i < int(rules::Slot::Count); ++i) PutItem(L"worn", i, g_hero.worn[i], path);
    for (int i = 0; i < rules::kBag; ++i) PutItem(L"bag", i, g_hero.bag[i], path);
}
rules::Item GetItem(const wchar_t* section, int i, const std::wstring& path) {
    wchar_t key[16], val[160] = {};
    swprintf_s(key, L"%d", i);
    GetPrivateProfileStringW(section, key, L"", val, 160, path.c_str());
    char narrow[160] = {};
    for (int k = 0; k < 159 && val[k]; ++k) narrow[k] = char(val[k]);
    rules::Item it;
    return rules::Unpack(narrow, it) ? it : rules::Item{};
}
void Load() {
    const std::wstring path = HeroPath();
    g_hero = {};
    g_hero.level = std::clamp(int(GetPrivateProfileIntW(L"santa", L"level", 1, path.c_str())), 1, rules::kLevelMost);
    g_hero.xp = std::clamp(int(GetPrivateProfileIntW(L"santa", L"xp", 0, path.c_str())), 0, rules::XpToNext(g_hero.level) - 1);
    g_hero.kills = std::max(0, int(GetPrivateProfileIntW(L"santa", L"kills", 0, path.c_str())));
    g_hero.deaths = std::max(0, int(GetPrivateProfileIntW(L"santa", L"deaths", 0, path.c_str())));
    g_hero.found = std::max(0, int(GetPrivateProfileIntW(L"santa", L"found", 0, path.c_str())));
    for (int i = 0; i < int(rules::Slot::Count); ++i) {
        const rules::Item it = GetItem(L"worn", i, path);
        if (it.Is() && it.slot == i) g_hero.worn[i] = it;
    }
    for (int i = 0; i < rules::kBag; ++i) g_hero.bag[i] = GetItem(L"bag", i, path);
    if (!g_hero.worn[0].Is()) {   // never without a sack
        rules::Item sack;
        sack.slot = uint8_t(rules::Slot::Sack);
        sack.level = 1;
        sack.power = 26;
        g_hero.worn[0] = sack;
    }
    g_stats = rules::StatsOf(g_hero);
}
void Changed() {
    g_stats = rules::StatsOf(g_hero);
    g_health = std::min(g_health, float(g_stats.health));
    g_spirit = std::min(g_spirit, float(g_stats.spirit));
    g_dirty = true;
}

// ---- creatures as targets ----
struct Target { uint8_t* elem; uint32_t flags; V3 at; float radius; enemy::Role role; };
void Targets(std::vector<Target>& out) {
    out.clear();
    game::ForEachElement([&](const game::Element& e) {
        uint32_t tf = 0;
        if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
        if (!game::ReadU32(e.type + game::kTypeFlags, tf) || !(tf & (1u << 28))) return true;
        float r = 0.f, y = 0.f;
        game::ReadF(e.type + game::kTypeSphereRadius, r);
        game::ReadF(e.type + game::kTypeSphereYOff, y);
        if (!(r > 0.05f && r < 10.f)) r = 0.6f;
        uint32_t id = 0;
        game::ReadU32(e.type + game::kTypeId, id);
        out.push_back({ e.elem, e.flags, { e.pos.x, e.pos.y + y, e.pos.z }, r, enemy::RoleOf(gameplay::brain::KindOf(id), e.behaviour == 12) });
        return true;
    });
}

void Sparks(V3 at, int n, int variant) {
    for (int i = 0; i < n; ++i) {
        const float a = float(i) * 2.0944f, r = i ? 0.4f : 0.f;
        game::SpawnPresentSparkle({ at.x + std::cos(a) * r, at.y + 0.15f * float(i % 2), at.z + std::sin(a) * r }, variant >= 0 ? variant : i % 3);
    }
}

void AddNumber(V3 at, int amount, bool hard, bool his) {
    if (g_numbers.size() >= 24) g_numbers.erase(g_numbers.begin());
    Number n;
    n.at = at;
    n.amount = amount;
    n.hard = hard;
    n.his = his;
    g_numbers.push_back(n);
}

// It is down: experience, perhaps a level, perhaps something left behind.
void Down(const Target& t, const Foe& f) {
    game::WriteU32(t.elem + game::kElemFlags, t.flags | 1u);
    g_dead.insert(t.elem);
    ++g_hero.kills;
    ++g_downHere;
    g_spirit = std::min(float(g_stats.spirit), g_spirit + float(rules::kSpiritAKill));
    if (g_flasks < rules::kFlasks && ++g_flaskKills >= rules::kKillsAFlask) { g_flaskKills = 0; ++g_flasks; }
    const game::Vec3 gat{ t.at.x, t.at.y, t.at.z };
    Sparks(t.at, f.big ? 6 : 4, -1);
    audio::music::ArmPitch(f.big ? 0.6f : 0.85f);
    game::PlaySound("Jumper_Action", &gat, 1.0f);
    audio::music::DisarmPitch();
    const int base = enemy::Of(t.role).health;
    if (const int ups = rules::Gain(g_hero, rules::FoeXp(base, g_place)); ups > 0) {
        Changed();
        g_health = float(g_stats.health);
        g_spirit = float(g_stats.spirit);
        g_levelUpAt = Now();
        Note(2, "Level %d", g_hero.level);
        const game::Vec3 feet{ Feet().x, Feet().y, Feet().z };
        game::PlaySound("Player_Extralife", &feet, 1.0f);
        Log("level %d reached (%d health, %.0f damage a swing)", g_hero.level, g_stats.health, double(g_stats.damage));
    }
    if (rules::Drops(g_rng.Next(), g_stats.luck, f.big) && g_drops.size() < 16) {
        Lying l;
        l.at = { t.at.x, Feet().y, t.at.z };
        l.item = rules::MakeItem(g_rng, g_place + (f.big ? 1 : 0), g_stats.luck, f.big);
        l.since = Now();
        g_drops.push_back(l);
        if (g_hero.found + int(g_drops.size()) <= 12) Log("left behind: %s (%s, level %d)", rules::NameOf(l.item).c_str(), rules::kRarityName[l.item.rarity], l.item.level);
    }
    g_dirty = true;
}

// A creature takes one of his hits. True: that was its last.
bool Damage(Target& t, Skill with) {
    auto it = g_foes.find(t.elem);
    if (it == g_foes.end()) {
        Foe f;
        f.big = t.role == enemy::Role::Brute;
        f.health = f.most = rules::FoeHealth(enemy::Of(t.role).health, g_place);
        it = g_foes.emplace(t.elem, f).first;
    }
    Foe& f = it->second;
    const rules::Blow b = rules::Strike(g_stats, with, g_rng);
    f.health -= b.damage;
    f.hitAt = Now();
    f.at = t.at;
    AddNumber({ t.at.x, t.at.y + t.radius + 0.4f, t.at.z }, b.damage, b.hard, false);
    if (f.health <= 0) {
        const Foe gone = f;
        g_foes.erase(it);
        Down(t, gone);
        t.elem = nullptr;
        return true;
    }
    Sparks(t.at, 1, 0);
    const game::Vec3 gat{ t.at.x, t.at.y, t.at.z };
    audio::music::ArmPitch(b.hard ? 1.1f : 1.5f);
    game::PlaySound("Jumper_Action", &gat, b.hard ? 0.8f : 0.45f);
    audio::music::DisarmPitch();
    // A hard hit, the ring, or now and then any hit: it stops what it was doing and staggers.
    if (b.hard || with == Skill::Ring || enemy::Pain(t.role, b.damage * 25 / std::max(1, f.most / 4), g_rng)) gameplay::creature_ai::Hit(t.elem);
    return false;
}

void AddArc(V3 at, float yaw, float reach, float half, bool ring) {
    g_arcs[g_arcAt] = { at, yaw, reach, half, 0.f, ring };
    g_arcAt = (g_arcAt + 1) % 4;
}

// The moment a swing, a throw or the ring takes effect (in a physics step: only there are rays allowed).
void Land(const Act& a) {
    const rules::SkillDef& def = rules::Def(a.skill);
    const V3 feet = Feet();
    const game::Vec3 at{ feet.x, feet.y + 0.9f, feet.z };
    if (a.skill == Skill::Throw) {
        const V2 d = rules::DirOf(a.yaw);
        if (g_balls.size() < 12) g_balls.push_back({ { feet.x + d.x * 0.6f, feet.y + 0.95f, feet.z + d.z * 0.6f }, { d.x * rules::kBallSpeed, 0.f, d.z * rules::kBallSpeed }, 0.f });
        audio::music::ArmPitch(1.6f);
        game::PlaySound("Shoot_01", &at, 0.55f);
        audio::music::DisarmPitch();
        return;
    }
    std::vector<Target> targets;
    Targets(targets);
    int hit = 0;
    for (Target& t : targets) {
        if (std::fabs(t.at.y - (feet.y + 0.9f)) > 2.6f) continue;
        if (!rules::InArc({ feet.x, feet.z }, a.yaw, { t.at.x, t.at.z }, def.reach, def.half, t.radius)) continue;
        Damage(t, a.skill);
        ++hit;
    }
    const bool ring = a.skill == Skill::Ring;
    AddArc({ feet.x, feet.y + 0.15f, feet.z }, a.yaw, def.reach, def.half, ring);
    audio::music::ArmPitch(ring ? 0.5f : 0.7f + 0.08f * float(a.serial % 3));
    if (ring) game::PlaySound("Shoot_01", &at, 0.9f);
    else game::PlaySound("Player_Jump_2nd", &at, hit ? 0.9f : 0.5f);
    audio::music::DisarmPitch();
    if (ring) for (int i = 0; i < 8; ++i) game::SpawnPresentSparkle({ feet.x + std::cos(float(i) * 0.785f) * def.reach * 0.7f, feet.y + 0.4f, feet.z + std::sin(float(i) * 0.785f) * def.reach * 0.7f }, 2);
    g_noiseAt = Now();
}

void StepBalls(void* controller, float dt) {
    if (g_balls.empty()) return;
    std::vector<Target> targets;
    Targets(targets);
    for (size_t i = 0; i < g_balls.size();) {
        Ball& b = g_balls[i];
        const float len = sm::Len(b.vel) * dt;
        const V3 dir = sm::Unit(b.vel);
        float stop = len + 1.f;
        game::ray::Hit hit;
        if (game::ray::Usable() && game::ray::Cast(controller, b.pos.x, b.pos.y, b.pos.z, dir.x, dir.y, dir.z, len + 0.1f, hit) == 1) stop = hit.dist;
        Target* best = nullptr;
        float bestAt = std::min(len, stop);
        for (Target& t : targets) {
            if (!t.elem) continue;
            const float d = sm::HitBall(b.pos, dir, t.at, t.radius + rules::kBallSize);
            if (d >= 0.f && d <= bestAt) { bestAt = d; best = &t; }
        }
        b.age += dt;
        if (best) Damage(*best, Skill::Throw);
        if (best || stop <= len || b.age * rules::kBallSpeed > rules::Def(Skill::Throw).reach) {
            Sparks(sm::Add(b.pos, sm::Mul(dir, std::max(0.f, bestAt - 0.05f))), best ? 0 : 1, 0);
            g_balls.erase(g_balls.begin() + i);
            continue;
        }
        b.pos = sm::Add(b.pos, sm::Mul(b.vel, dt));
        ++i;
    }
}

void ResetForLevel() {
    g_vel = g_wish = g_meant = {};
    g_foes.clear();
    g_dead.clear();
    g_balls.clear();
    g_numbers.clear();
    g_drops.clear();
    for (auto& a : g_arcs) a.age = 10.f;
    g_act = {};
    g_busyUntil = g_dashUntil = 0.0;
    for (double& r : g_ready) r = 0.0;
    g_health = float(g_stats.health);
    g_spirit = float(g_stats.spirit);
    g_flasks = rules::kFlasks;
    g_flaskKills = 0;
    g_protectUntil = Now() + 1.5;
    g_presentsSeen = -1;
    g_foesAll = g_downHere = 0;
    g_done = false;
    g_bag = false;
    g_camSet = false;
    g_fpsFrom = 0.0;
    g_fpsFrames = 0;
    g_worstFrame = 0.f;
    g_fpsSaid = false;
    if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, g_face);
    g_aim = g_face;
    g_px = g_w * 0.5f;
    g_py = g_h * 0.35f;
}

void Leave(const char* why) {
    if (!g_on) return;
    g_on = g_armed = false;
    MouseScale(nullptr, false);
    core::PluginMain::Instance().SetNightMode(false);
    Save();
    Log("left (%s): level %d, %d creatures down in all, %d things found", why, g_hero.level, g_hero.kills, g_hero.found);
}

// The point of the floor (at height y) under the pointer: the camera's own numbers, turned round by steps.
bool FloorUnder(float px, float py, float y, V3 guess, V3& out) {
    namespace wc = rendering::world_camera;
    V3 g = guess;
    for (int i = 0; i < 6; ++i) {
        float x0, y0, x1, y1, x2, y2;
        if (!wc::Project({ g.x, y, g.z }, g_w, g_h, x0, y0) || !wc::Project({ g.x + 1.f, y, g.z }, g_w, g_h, x1, y1) ||
            !wc::Project({ g.x, y, g.z + 1.f }, g_w, g_h, x2, y2)) return false;
        const float a = x1 - x0, b = x2 - x0, c = y1 - y0, d = y2 - y0, det = a * d - b * c;
        if (std::fabs(det) < 1e-4f) return false;
        const float ex = px - x0, ey = py - y0;
        g.x += std::clamp((ex * d - b * ey) / det, -25.f, 25.f);
        g.z += std::clamp((a * ey - ex * c) / det, -25.f, 25.f);
    }
    out = { g.x, y, g.z };
    return true;
}

// The nearest creature ahead of where the stick points: the controller's aim.
bool NearestAhead(V3 feet, float yaw, float reach, float half, float& outYaw) {
    std::vector<Target> targets;
    Targets(targets);
    float best = 1e9f;
    for (const Target& t : targets) {
        const V2 to{ t.at.x - feet.x, t.at.z - feet.z };
        const float d = sm::Len(to);
        if (d > reach || d < 0.2f || std::fabs(t.at.y - feet.y) > 3.f) continue;
        const float off = std::fabs(rules::Wrap(rules::YawOf(to) - yaw));
        if (off > half) continue;
        const float score = d + off * 0.08f;
        if (score < best) { best = score; outYaw = rules::YawOf(to); }
    }
    return best < 1e8f;
}

bool Start(Skill s, float yaw) {
    const double now = Now();
    const rules::SkillDef& def = rules::Def(s);
    if (now < g_ready[int(s)] || g_spirit < float(def.cost)) return false;
    if (s != Skill::Dash && s != Skill::Flask && now < g_busyUntil) return false;
    if (s == Skill::Flask) {
        if (g_flasks <= 0 || g_health >= float(g_stats.health)) return false;
        --g_flasks;
        g_health = std::min(float(g_stats.health), g_health + rules::kFlaskHeals * float(g_stats.health));
        const game::Vec3 feet{ Feet().x, Feet().y, Feet().z };
        game::PlaySound("Player_Extralife", &feet, 0.7f);
        Sparks({ feet.x, feet.y + 1.f, feet.z }, 3, 1);
    } else if (s == Skill::Dash) {
        g_dashDir = sm::Len(g_wish) > 0.2f ? V2{ g_wish.x / sm::Len(g_wish), g_wish.z / sm::Len(g_wish) } : rules::DirOf(g_face);
        g_dashUntil = now + double(rules::kDashTime);
        g_protectUntil = std::max(g_protectUntil, g_dashUntil + 0.1);
        g_face = rules::YawOf(g_dashDir);
        g_act = { s, now, g_face, true, ++g_swings };
        g_busyUntil = now + double(def.busy);
        const game::Vec3 feet{ Feet().x, Feet().y, Feet().z };
        audio::music::ArmPitch(1.3f);
        game::PlaySound("Player_Jump_2nd", &feet, 0.6f);
        audio::music::DisarmPitch();
    } else {
        g_act = { s, now, yaw, false, ++g_swings };
        g_face = yaw;
        g_busyUntil = now + double(def.busy / g_stats.haste);
        gameplay::creature_ai::EndShelter();
    }
    g_spirit -= float(def.cost);
    g_used[int(s)] = now;
    g_ready[int(s)] = now + double(def.cooldown / (s == Skill::Flask ? 1.f : g_stats.haste));
    return true;
}

void BagInput(uint32_t pressed, WORD padPressed) {
    enum : uint32_t { kUp = 1, kDown = 2, kUse = 4, kDrop = 8 };
    const int rows = int(rules::Slot::Count) + rules::kBag;
    if ((pressed & kUp) || (padPressed & XINPUT_GAMEPAD_DPAD_UP)) g_pick = (g_pick + rows - 1) % rows;
    if ((pressed & kDown) || (padPressed & XINPUT_GAMEPAD_DPAD_DOWN)) g_pick = (g_pick + 1) % rows;
    const int bag = g_pick - int(rules::Slot::Count);
    if ((pressed & kUse) || (padPressed & XINPUT_GAMEPAD_A)) {
        bool did = false;
        if (bag >= 0) did = rules::Wear(g_hero, bag);
        else if (g_pick != int(rules::Slot::Sack) && g_hero.worn[g_pick].Is() && rules::Stow(g_hero, g_hero.worn[g_pick]) >= 0) { g_hero.worn[g_pick] = {}; did = true; }
        if (did) { Changed(); menu::MenuSound(1); }
    }
    if (((pressed & kDrop) || (padPressed & XINPUT_GAMEPAD_X)) && bag >= 0 && g_hero.bag[bag].Is()) {
        g_hero.bag[bag] = {};
        Changed();
        menu::MenuSound(4);
    }
}

} // namespace

static void CallLookAt(uint8_t* self, const float* eye, const float* target) {
    using LookAtFn = void(__fastcall*)(uint8_t* self, void* edx, const float* eye, const float* target);
    __try { reinterpret_cast<LookAtFn>(game::Rva<void>(kRvaLookAt))(self, nullptr, eye, target); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

bool On() { return g_on; }
bool Active() { return g_on && g_armed && game::InLevel(); }
bool Playing() { return Active() && !game::Paused() && !menu::IsOpen() && Alive() && !Finished(); }
void SetScreen(float w, float h) { if (w > 16.f && h > 16.f) { g_w = w; g_h = h; } }

void Begin() {
    if (g_on || !game::CallsReady()) return;
    namespace rc = gameplay::random_chapter;
    if (!rc::StartHard(kChapter)) { Log("the levels are not ready yet (%ls)", rc::HardStatus(kChapter).c_str()); return; }
    g_on = true;
    g_armed = false;
    g_beganAt = Now();
    g_level = nullptr;
    g_rng.s = uint32_t(GetTickCount()) | 1u;
    Load();
    g_health = float(g_stats.health);
    g_spirit = float(g_stats.spirit);
    core::score_guard::Note(true);   // nothing made here goes to the public leaderboards
    Log("Long Night starts: level %d, sack %d, %d health", g_hero.level, int(g_hero.worn[0].power), g_stats.health);
    if (!menu::StartLevel(rc::kEpisode, 1)) { g_on = false; Log("the first level could not be started"); }
}

void Frame(double dtIn) {
    if (!g_on) return;
    const float dt = float(std::clamp(dtIn, 0.0, 0.1));
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0;
    if (desk) game::ReadU32(desk + game::kDeskMode, mode);
    if (game::InLevel()) g_armed = true;
    else if (g_armed && mode == 1) { Leave("back in the main menu"); return; }
    else if (!g_armed && Now() - g_beganAt > 30.0) { Leave("no level came"); return; }
    core::PluginMain::Instance().SetNightMode(g_armed && !menu::IsOpen());
    if (!Active()) return;
    const double now = Now();

    if (void* lvl = game::Level(); lvl != g_level) {
        g_level = lvl;
        int e = 0, l = 1;
        game::SessionLevel(e, l);
        g_levelNo = std::clamp(l, 1, 4);
        g_place = 1 + (g_levelNo - 1) * 3;
        const std::wstring name = gameplay::random_chapter::HardStageName(kChapter, g_levelNo);
        size_t k = 0;
        for (; k < name.size() && k + 1 < sizeof g_placeName; ++k) g_placeName[k] = char(name[k]);
        g_placeName[k] = 0;
        g_stats = rules::StatsOf(g_hero);
        ResetForLevel();
        Log("level %d (%s): things found here are level %d", g_levelNo, g_placeName, g_place);
    }
    const bool alive = Alive();
    if (!alive) {
        if (!g_dying) { g_dying = true; ++g_hero.deaths; g_dirty = true; }
        g_bag = false;
    } else if (g_dying) {   // back after a lost life
        g_dying = false;
        g_health = float(g_stats.health);
        g_spirit = float(g_stats.spirit);
        g_flasks = rules::kFlasks;
        g_vel = {};
        g_act = {};
        g_protectUntil = now + 1.5;
        g_camSet = false;
    }
    // Those he put down stay down, whatever the game does when he loses a life.
    for (uint8_t* e : g_dead) {
        uint32_t flags = 0;
        if (game::ReadU32(e + game::kElemFlags, flags) && !(flags & 1u)) game::WriteU32(e + game::kElemFlags, flags | 1u);
    }
    const bool playing = Playing();
    if (playing) {
        g_health = std::min(float(g_stats.health), g_health + g_stats.warmth * dt);
        g_spirit = std::min(float(g_stats.spirit), g_spirit + rules::kSpiritASecond * dt);
        // How the game carries the crowd: the pictures a second over the first half minute, and the longest one.
        if (g_fpsFrom == 0.0) g_fpsFrom = now;
        ++g_fpsFrames;
        g_worstFrame = std::max(g_worstFrame, dt);
        if (!g_fpsSaid && now - g_fpsFrom > 30.0) {
            g_fpsSaid = true;
            Log("crowd check, level %d: %d creatures, %.0f pictures a second over 30 s, the longest took %.0f ms", g_levelNo, g_foesAll,
                double(g_fpsFrames) / (now - g_fpsFrom), double(g_worstFrame) * 1000.0);
        }
    }
    if (!g_foesAll && alive) {
        std::vector<Target> all;
        Targets(all);
        g_foesAll = int(all.size()) + g_downHere;
        if (g_foesAll) Log("%d creatures here", g_foesAll);
    }
    // The presents: a little spirit each, and every twentieth holds something.
    if (int total = 0, got = 0; game::CountPresents(total, got)) {
        if (g_presentsSeen >= 0 && alive)
            for (int i = g_presentsSeen; i < got && i < g_presentsSeen + 4; ++i) {
                g_spirit = std::min(float(g_stats.spirit), g_spirit + 6.f);
                if (++g_presents % 20 == 0 && g_drops.size() < 16) {
                    Lying l;
                    l.at = Feet();
                    l.at.z += 1.8f;
                    l.item = rules::MakeItem(g_rng, g_place, g_stats.luck, true);
                    l.since = now;
                    g_drops.push_back(l);
                }
            }
        g_presentsSeen = got;
    }
    // What lies about: his when he walks over it.
    if (playing) {
        const V3 feet = Feet();
        for (size_t i = 0; i < g_drops.size(); ++i) {
            const Lying& l = g_drops[i];
            if (now - l.since < 0.5 || sm::Len(V2{ l.at.x - feet.x, l.at.z - feet.z }) > 1.5f || std::fabs(l.at.y - feet.y) > 2.5f) continue;
            const int s = l.item.slot;
            const std::string name = rules::NameOf(l.item);
            if (!g_hero.worn[s].Is()) g_hero.worn[s] = l.item;
            else if (rules::Stow(g_hero, l.item) < 0) {
                if (now - g_fullAt > 3.0) { g_fullAt = now; Note(0, "The bag is full"); }
                continue;
            }
            ++g_hero.found;
            Note(l.item.rarity, "%s", name.c_str());
            const game::Vec3 at{ feet.x, feet.y, feet.z };
            audio::music::ArmPitch(1.f + 0.15f * float(l.item.rarity));
            game::PlaySound("Present_Collected", &at, 0.9f);
            audio::music::DisarmPitch();
            Changed();
            g_drops.erase(g_drops.begin() + i);
            break;
        }
    }
    for (auto& n : g_numbers) n.age += dt;
    g_numbers.erase(std::remove_if(g_numbers.begin(), g_numbers.end(), [](const Number& n) { return n.age > 0.9f; }), g_numbers.end());
    for (auto& a : g_arcs) a.age += dt;
    if (Finished() && !g_done) {
        g_done = true;
        Save();
        Log("level %d done: %d of %d creatures down, he is level %d", g_levelNo, g_downHere, g_foesAll, g_hero.level);
    }
    if (g_dirty && now - g_noteAt > 1.0 && !g_bag) Save();
}

void BeforeKeyboard(uint8_t* m) {
    g_hid = false;
    if (!m || !Active()) return;
    int32_t x = 0, y = 0;
    const bool mine = Mine();
    if (!game::ReadI32(m + kMgrMouseX, x) || !game::ReadI32(m + kMgrMouseY, y) || !game::ReadI32(m + kMgrLeft, g_savedLeft) ||
        !game::ReadI32(m + kMgrRight, g_savedRight)) return;
    MouseScale(m, mine);
    g_savedX = x;
    g_left = mine && g_savedLeft > 0;
    g_right = mine && g_savedRight > 0;
    if (!mine) return;   // in a menu the mouse is the game's
    int32_t wheel = 0;
    if (game::ReadI32(m + kMgrWheel, wheel) && wheel > -50 && wheel < 50) g_wheel += wheel;
    g_mouseX += x;
    g_mouseY += y;
    // No jump in this mode: the game's jump keys read as not pressed for this one call (gameplay_qol.cpp KbInputInner).
    game::ReadI32(m + game::kMgrJump, g_savedJump);
    game::ReadI32(m + game::kMgrJumpAlt, g_savedJumpAlt);
    game::WriteI32(m + game::kMgrJump, 0);
    game::WriteI32(m + game::kMgrJumpAlt, 0);
    game::WriteI32(m + kMgrMouseX, 0);
    game::WriteI32(m + kMgrLeft, 0);
    game::WriteI32(m + kMgrRight, 0);
    g_hid = true;
}

void AfterKeyboard(uint8_t* m) {
    if (!g_hid || !m) return;
    g_hid = false;
    game::WriteI32(m + kMgrMouseX, g_savedX);
    game::WriteI32(m + kMgrLeft, g_savedLeft);
    game::WriteI32(m + kMgrRight, g_savedRight);
    game::WriteI32(m + game::kMgrJump, g_savedJump);
    game::WriteI32(m + game::kMgrJumpAlt, g_savedJumpAlt);
}

void Input(uint32_t* out) {
    if (!out) return;
    if (!Mine() || !Alive() || Finished()) { g_wish = {}; return; }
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
        stick(pad.sThumbLX, pad.sThumbLY, std::max(0.15f, cfg.left_stick_deadzone), lx, ly);
        stick(pad.sThumbRX, pad.sThumbRY, std::max(0.25f, cfg.right_stick_deadzone), rx, ry);
        const bool focused = Focused(), padUsed = pad.wButtons || pad.bRightTrigger > 60 || lx != 0.f || ly != 0.f || rx != 0.f || ry != 0.f;
        uint32_t keys = 0;
        enum : uint32_t { kUp = 1, kDown = 2, kUse = 4, kDrop = 8, kBagKey = 16, kRing = 32, kDash = 64, kFlask = 128 };
        if (focused) {
            float kx = 0.f, ky = 0.f;
            if (Key('W') || Key(VK_UP)) { ky += 1.f; keys |= kUp; }
            if (Key('S') || Key(VK_DOWN)) { ky -= 1.f; keys |= kDown; }
            if (Key('D') || Key(VK_RIGHT)) kx += 1.f;
            if (Key('A') || Key(VK_LEFT)) kx -= 1.f;
            if (kx != 0.f || ky != 0.f) { lx = kx; ly = ky; g_pad = false; }
            if (Key(VK_RETURN) || Key('E')) keys |= kUse;
            if (Key(VK_DELETE) || Key('X')) keys |= kDrop;
            if (Key(VK_TAB) || Key('I')) keys |= kBagKey;
            if (Key('Q')) keys |= kRing;
            if (Key(VK_SPACE) || Key(VK_LSHIFT)) keys |= kDash;
            if (Key('F')) keys |= kFlask;
        }
        const uint32_t pressed = keys & ~g_keysPrev;
        const WORD padPressed = WORD(pad.wButtons & ~g_padPrev);
        g_keysPrev = keys;
        g_padPrev = pad.wButtons;
        if (padUsed) g_pad = true;
        if (g_mouseX || g_mouseY || g_left || g_right) g_pad = false;
        // The pointer.
        const float sens = (cfg.controls_enabled ? cfg.mouse_sensitivity : 1.f) * g_h / 1080.f * 1.2f;
        g_px = std::clamp(g_px + float(g_mouseX) * sens, 0.f, g_w - 1.f);
        g_py = std::clamp(g_py + float(g_mouseY) * sens, 0.f, g_h - 1.f);
        g_mouseX = g_mouseY = 0;
        if (g_wheel) { g_dist = std::clamp(g_dist - float(g_wheel > 0 ? 2 : -2), rules::kCamNear, rules::kCamFar); g_wheel = 0; }
        if (padPressed & XINPUT_GAMEPAD_DPAD_LEFT) g_dist = std::clamp(g_dist - 2.f, rules::kCamNear, rules::kCamFar);
        if (padPressed & XINPUT_GAMEPAD_DPAD_RIGHT) g_dist = std::clamp(g_dist + 2.f, rules::kCamNear, rules::kCamFar);

        if ((pressed & kBagKey) || (padPressed & XINPUT_GAMEPAD_BACK) || (g_bag && (padPressed & XINPUT_GAMEPAD_B))) {
            g_bag = !g_bag;
            menu::MenuSound(g_bag ? 1 : 4);
            if (!g_bag && g_dirty) Save();
        }
        if (g_bag) {
            BagInput(pressed, padPressed);
            g_wish = {};
        } else {
            const V3 feet = Feet();
            g_wish = sm::Wish(0.f, ly, lx);
            // Where he aims: the pointer's place on the floor, the right stick, or (controller) the nearest creature ahead.
            if (!g_pad) {
                V3 floor;
                if (FloorUnder(g_px, g_py, feet.y, feet, floor) && sm::Len(V2{ floor.x - feet.x, floor.z - feet.z }) > 0.3f) g_aim = rules::YawOf({ floor.x - feet.x, floor.z - feet.z });
            } else {
                float want = rx != 0.f || ry != 0.f ? rules::YawOf({ rx, ry }) : sm::Len(g_wish) > 0.2f ? rules::YawOf(g_wish) : g_face;
                float found = want;
                if (NearestAhead(feet, want, 9.f, rx != 0.f || ry != 0.f ? 35.f : 70.f, found)) want = found;
                g_aim = want;
            }
            const bool swing = g_left || (pad.wButtons & XINPUT_GAMEPAD_X), toss = g_right || pad.bRightTrigger > 60 || (pad.wButtons & XINPUT_GAMEPAD_B);
            if ((pressed & kDash) || (padPressed & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_RIGHT_SHOULDER))) Start(Skill::Dash, g_aim);
            if ((pressed & kFlask) || (padPressed & XINPUT_GAMEPAD_LEFT_SHOULDER)) Start(Skill::Flask, g_aim);
            if ((keys & kRing) || (pad.wButtons & XINPUT_GAMEPAD_Y)) Start(Skill::Ring, g_aim);
            if (swing) Start(Skill::Swing, g_aim);
            else if (toss) Start(Skill::Throw, g_aim);
            // He looks where he strikes while he strikes, and where he goes otherwise.
            if (now >= g_busyUntil && sm::Len(g_wish) > 0.2f) g_face = rules::TurnTo(g_face, rules::YawOf(g_wish), 900.f * dt);
        }
        if (uint8_t* pl = game::Player()) {
            game::WriteF(pl + game::kPlayerYaw, g_face);
            game::WriteF(pl + game::kPlayerYawVel, 0.f);
        }
    }
    // Never the game's own turning or walking back; "forward" keeps his run and his steps going.
    out[0] &= ~(2u | 4u | 8u | 0x10u);
    if (sm::Len(g_wish) > 0.2f && Now() >= g_dashUntil) out[0] |= 2u;
    out[1] = 0;
    out[3] = 0;
}

uint16_t HiddenPadButtons() {
    return Mine() ? uint16_t(XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_LEFT_SHOULDER |
                             XINPUT_GAMEPAD_RIGHT_SHOULDER | XINPUT_GAMEPAD_BACK) : uint16_t(0);
}
bool HidesTriggers() { return Mine(); }
int Noise() {
    if (Now() - g_noiseAt < 0.6) return 3;
    const float speed = sm::Len(g_vel);
    return speed < 0.3f ? 0 : 2;
}

void StepBefore(void* controller, float* d, float dt, bool grounded) {
    g_grounded = grounded;
    const bool alive = Alive(), playing = Playing();
    const double now = Now();
    if (!alive) g_vel = {};
    const float run = std::max(1.f, game::MoveSpeed());
    const sm::Tune tune = rules::MoveTune(g_stats.speed);
    V2 wish = alive && playing && !g_bag ? g_wish : V2{};
    // A swing roots him for a moment, a throw slows him.
    if (now < g_busyUntil && g_act.skill != Skill::Dash) {
        const float k = g_act.skill == Skill::Throw ? 0.55f : g_act.skill == Skill::Ring ? 0.f : 0.3f;
        wish.x *= k;
        wish.z *= k;
    }
    if (now < g_dashUntil && alive) {
        const float speed = rules::Def(Skill::Dash).reach / rules::kDashTime;
        g_vel = { g_dashDir.x * speed, g_dashDir.z * speed };
    } else {
        if (sm::Len(g_vel) > tune.run * run * 1.05f) { const float k = tune.run * run / sm::Len(g_vel); g_vel.x *= k; g_vel.z *= k; }   // out of a dash
        sm::Step(g_vel, wish, true, false, run, tune, dt);
    }
    d[0] = g_vel.x * dt;
    d[2] = g_vel.z * dt;
    g_meant = { d[0], d[2] };
    game::Vec3 feet{};
    if (game::GetPos(feet) && !game::ray::Usable()) game::ray::Confirm(controller, feet.x, feet.y, feet.z, grounded);
    if (alive && !g_act.landed && g_act.skill != Skill::Count && now >= g_act.at + double(rules::Def(g_act.skill).lands / g_stats.haste)) {
        g_act.landed = true;
        Land(g_act);
    }
    if (!alive) g_act.landed = true;
    StepBalls(controller, dt);
}

void StepAfter(float doneX, float doneY, float doneZ, float dt, bool blocked) {
    sm::Clip(g_vel, g_meant, { doneX, doneZ }, dt, blocked);
    g_vy = dt > 0.f ? doneY / dt : 0.f;
}

void Camera(uint8_t* cam) {
    if (!cam || !Active()) return;
    static const bool known = !std::memcmp(game::Rva<uint8_t>(kRvaLookAt), kLookAtSig, sizeof kLookAtSig);
    if (!known) return;
    const double now = Now();
    const float dt = float(std::clamp(now - g_cameraAt, 0.0, 0.1));
    g_cameraAt = now;
    const uint32_t steps = gameplay::moves::PhysicsSteps(), fresh = steps - g_lastSteps;
    g_lastSteps = steps;
    g_ahead += dt - float(fresh) * kStep;
    if (!(g_ahead >= -kStep && g_ahead <= 2.f * kStep)) g_ahead = 0.f;
    const float ahead = Playing() ? std::clamp(g_ahead, 0.f, kStep) : 0.f;
    V3 feet = Feet();
    feet.x += g_vel.x * ahead;
    feet.z += g_vel.z * ahead;
    // The height follows him softly: a step or a fall doesn't shake the picture.
    if (!g_camSet || std::fabs(feet.y - g_camY) > 12.f) { g_camY = feet.y; g_camSet = true; }
    g_camY += (feet.y - g_camY) * std::min(1.f, dt * 5.f);
    feet.y = g_camY;
    const V3 eye = rules::EyeOf(feet, g_dist);
    const float e[3] = { eye.x, eye.y, eye.z }, t[3] = { feet.x, feet.y + 1.f, feet.z };
    CallLookAt(cam + 0x20, e, t);
}

int Touch(uint8_t* type, const float* pos) {
    if (!Active()) return 0;
    const double now = Now();
    if (now < g_protectUntil) return 1;
    uint32_t tf = 0, how = 0;
    game::ReadU32(type + game::kTypeFlags, tf);
    game::ReadU32(type + game::kTypeBehaviour, how);
    uint8_t* elem = reinterpret_cast<uint8_t*>(const_cast<float*>(pos)) - game::kElemPos;
    const bool creature = (tf & (1u << 28)) != 0;
    if ((creature || how == game::kBehaviourBullet) && gameplay::creature_ai::Sheltered()) return 1;
    if (creature && gameplay::creature_ai::Harmless(elem)) return 1;
    int damage = how == game::kBehaviourBullet ? sm::kBallDamage : sm::kTrapDamage;
    if (creature) {
        uint32_t id = 0;
        game::ReadU32(type + game::kTypeId, id);
        damage = enemy::Of(enemy::RoleOf(gameplay::brain::KindOf(id), how == 12)).touch;
        if (gameplay::creature_ai::Charging(elem) || gameplay::creature_ai::Rushing(elem)) damage += 8;
        gameplay::creature_ai::HurtSanta(elem);
    }
    damage = rules::Taken(rules::FoeTouch(damage, g_place), g_stats.armour, g_place);
    g_health -= float(damage);
    g_protectUntil = now + double(rules::kProtect);
    g_hurtAt = now;
    const V3 feet = Feet();
    AddNumber({ feet.x, feet.y + 1.9f, feet.z }, damage, false, true);
    if (g_health <= 0.f) {
        g_health = 0.f;
        Log("out of health (%s) in level %d", creature ? "a creature" : how == game::kBehaviourBullet ? "a snowball" : "a trap", g_levelNo);
        return 0;   // the game takes the life and brings him back at the last checkpoint
    }
    const game::Vec3 gf{ feet.x, feet.y, feet.z };
    game::PlaySound("Player_Hurt", &gf, 1.0f);
    // Pushed back from what hit him, a little.
    float ax = feet.x - pos[0], az = feet.z - pos[2];
    const float l = std::sqrt(ax * ax + az * az);
    if (l > 0.05f && now >= g_dashUntil) {
        const float run = std::max(1.f, game::MoveSpeed());
        g_vel = { ax / l * run * 0.9f, az / l * run * 0.9f };
    }
    return 1;
}

gameplay::moves::AnimRequest Anim() {
    gameplay::moves::AnimRequest r;
    if (!Playing() || g_act.skill == Skill::Count) return r;
    namespace sa = santa_anim;
    int clip = -1;
    float length = 0.3f;
    switch (g_act.skill) {
    case Skill::Swing: clip = g_act.serial % 2 ? sa::kMvSwipe1 : sa::kMvSwipe2; length = 0.40f / g_stats.haste; break;
    case Skill::Throw: clip = sa::kMvSwipe2; length = 0.30f / g_stats.haste; break;
    case Skill::Ring: clip = sa::kMvFinish; length = 0.50f / g_stats.haste; break;
    case Skill::Dash: clip = sa::kMvGlide; length = rules::kDashTime + 0.08f; break;
    default: return r;
    }
    const float ph = float((Now() - g_act.at) / std::max(0.01f, length));
    if (ph >= 1.f) return r;
    r.clip = clip;
    r.serial = uint32_t(g_act.at * 1000.0) ^ uint32_t(clip << 24);
    r.phase = std::min(ph, 0.999f);
    r.length = length;
    return r;
}

gameplay::moves::Motion Motion() {
    gameplay::moves::Motion m;
    m.ground = sm::Len(g_vel);
    m.vy = g_vy;
    m.grounded = g_grounded;
    m.live = true;
    return m;
}

int Preview() {
    static const int which = [] {
        char b[40]{};
        if (!GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b)) return 0;
        const char* at = std::strstr(b, "night");
        return !at ? 0 : !std::strncmp(at + 5, "bag", 3) ? 2 : 1;
    }();
    return which;
}

Hud GetHud() {
    Hud h;
    if (const int pv = Preview()) {   // a sample, for the pictures made without the game
        sm::Rng rng;
        rng.s = 0x1234567u;
        h.show = true;
        h.level = 7;
        for (int i = 0; i < int(rules::Slot::Count); ++i) h.hero.worn[i] = rules::MakeItem(rng, 5 + i % 3, 60, i == 0, i);
        for (int i = 0; i < 9; ++i) h.hero.bag[i] = rules::MakeItem(rng, 4 + i % 5, 80, i % 4 == 0);
        h.hero.level = 7;
        h.hero.xp = 230;
        h.stats = rules::StatsOf(h.hero);
        h.health = h.stats.health * 62 / 100; h.healthMost = h.stats.health;
        h.spirit = 48; h.spiritMost = h.stats.spirit;
        h.flasks = 2;
        h.xp = 0.4f;
        h.wait[int(Skill::Ring)] = 0.55f;
        for (bool& c : h.can) c = true;
        h.pointer = true; h.px = g_w * 0.62f; h.py = g_h * 0.36f;
        h.foes = 31; h.foesAll = 47;
        std::snprintf(h.place, sizeof h.place, "The Drift");
        std::snprintf(h.note, sizeof h.note, "%s", rules::NameOf(h.hero.bag[0]).c_str());
        h.noteRarity = h.hero.bag[0].rarity;
        h.noteAge = 0.5f;
        h.bag = pv == 2;
        h.pick = int(rules::Slot::Count) + 2;
        // Things in the world, on the preview's flat stand-in for the camera.
        h.bars = 2;
        h.bar[0] = { { -3.f, 0.f, 3.f }, 0.6f, false };
        h.bar[1] = { { 4.f, 0.f, 5.f }, 0.35f, true };
        h.numbers = 2;
        h.number[0].at = { -3.f, 1.6f, 3.f }; h.number[0].amount = 37; h.number[0].age = 0.2f;
        h.number[1].at = { 4.f, 2.2f, 5.f }; h.number[1].amount = 96; h.number[1].hard = true; h.number[1].age = 0.1f;
        h.drops = 2;
        h.drop[0].at = { 6.f, 0.f, -1.f }; h.drop[0].rarity = 2; std::snprintf(h.drop[0].name, sizeof h.drop[0].name, "%s", "Keen Coal Sack of Embers"); h.drop[0].age = 2.f;
        h.drop[1].at = { -7.f, 0.f, 0.f }; h.drop[1].rarity = 1; std::snprintf(h.drop[1].name, sizeof h.drop[1].name, "%s", "Swift Snow Boots"); h.drop[1].age = 2.f;
        h.arcs = 2;
        h.arc[0] = { { 0.f, 0.f, 0.f }, 20.f, 3.1f, 75.f, 0.07f, false };
        h.arc[1] = { { 0.f, 0.f, 0.f }, 0.f, 6.f, 180.f, 0.12f, true };
        h.balls = 1;
        h.ball[0] = { 2.f, 0.9f, -3.f };
        return h;
    }
    h.show = Active() && !menu::IsOpen() && !Finished();
    if (!h.show) return h;
    const double now = Now();
    h.hero = g_hero;
    h.stats = g_stats;
    h.health = int(std::ceil(g_health)); h.healthMost = g_stats.health;
    h.spirit = int(g_spirit); h.spiritMost = g_stats.spirit;
    h.level = g_hero.level;
    h.flasks = g_flasks;
    h.xp = float(g_hero.xp) / float(std::max(1, rules::XpToNext(g_hero.level)));
    for (int s = 0; s < int(Skill::Count); ++s) {
        const double whole = g_ready[s] - g_used[s];
        h.wait[s] = whole > 0.05 ? float(std::clamp((g_ready[s] - now) / whole, 0.0, 1.0)) : 0.f;
        h.can[s] = g_spirit >= float(rules::Def(Skill(s)).cost) && (s != int(Skill::Flask) || g_flasks > 0);
    }
    h.hurt = float(std::clamp(1.0 - (now - g_hurtAt) / 0.5, 0.0, 1.0));
    h.levelUp = float(std::min(10.0, now - g_levelUpAt));
    h.pointer = !g_pad && !g_bag && Alive();
    h.px = g_px; h.py = g_py;
    h.pad = g_pad;
    h.foesAll = g_foesAll;
    h.foes = std::max(0, g_foesAll - g_downHere);
    std::memcpy(h.place, g_placeName, sizeof h.place);
    for (const auto& [elem, f] : g_foes)
        if (h.bars < 24 && now - f.hitAt < 4.0) {
            game::Element e{};
            void* next = nullptr;
            V3 at = f.at;
            if (game::ReadElement(elem, e, next)) at = { e.pos.x, f.at.y, e.pos.z };
            h.bar[h.bars++] = { at, float(f.health) / float(std::max(1, f.most)), f.big };
        }
    for (const Number& n : g_numbers) if (h.numbers < 24) h.number[h.numbers++] = n;
    for (const Lying& l : g_drops)
        if (h.drops < 16) {
            Drop& d = h.drop[h.drops++];
            d.at = l.at;
            d.rarity = l.item.rarity;
            std::snprintf(d.name, sizeof d.name, "%s", rules::NameOf(l.item).c_str());
            d.age = float(now - l.since);
        }
    for (const Ball& b : g_balls) if (h.balls < 12) h.ball[h.balls++] = b.pos;
    for (const Arc& a : g_arcs) if (a.age < 0.25f) h.arc[h.arcs++] = a;
    std::memcpy(h.note, g_note, sizeof h.note);
    h.noteAge = float(std::min(10.0, now - g_noteAt));
    h.noteRarity = g_noteRarity;
    h.bag = g_bag;
    h.pick = g_pick;
    return h;
}

} // namespace scit::night
