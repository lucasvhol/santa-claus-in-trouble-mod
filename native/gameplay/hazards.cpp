#include "audio/music_player.hpp"
#include "gameplay/snow_fx.hpp"
#include <windows.h>
#include "gameplay/hazards.hpp"
#include "gameplay/measure.hpp"

#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "net/scit_coop.h"
#include "shooter/enemy_brain.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <vector>

namespace scit::gameplay::hazards {
namespace {

using game::Vec3;
using shooter::enemy::Role;

// kind as shooter::ZoneView: 0 icicles about to fall, 1 a patch that burns (after its warning, drawn as 7), 2 a ring running out,
// 3 spines, 4 a raven's icicle. v74: 6 is a rolling snowball (Roll below).
struct Zone { Vec3 at; float radius, age, warn, life; int kind; bool hit; float grow; float ground[24]{}, here[24]{}; int probe = 0;   // ground, here: as in shooter.cpp
              measure::RingPart part[measure::kParts]{}; uint8_t* from = nullptr; float core = 0.f; bool theirs = false; };   // theirs: v123, of the partner's creatures. v121: from: who makes this ring; until it starts it stays with them. core: measure::kStandBody or 0
struct Act { uint8_t* elem; float wait; Vec3 last; bool air, here, other; float mark = 0.f; Vec3 at{}; bool gold = false; float head = 1.6f; float near_ = 0.f; };   // mark: s a sign stands over it: it is about to do something
struct Roll { Vec3 at; float dx, dz, left, spin; shooter::math::V3 path[12]{}; int paths = 0; float wait = 0.f; bool theirs = false; };                 // v74: a yeti's snowball on the ground: jump it, dash or swing through it
struct Volley { uint8_t* elem; Vec3 from; int left; float wait; };  // v74: a walking snowman's three in a row
// Raven swoop-dive state in Platform mode: shares the smooth SwoopAt path and dual-yaw fix with Blizzard.
struct BirdAct {
    uint8_t* elem = nullptr;
    Vec3 home{}, real{}, to{}, origPrev{}, origTarget{}, upFrom{}, lastPos{};
    float origSpeed = 0.f, origYaw = 0.f, yaw = 0.f, side = 1.f, groundY = 0.f;
    int phase = 0;   // 0 warn hover, 1 swoop dive, 2 climb return
    float t = 0.f, len = 1.5f;
    bool hit = false, hasGround = false, fixed = false;
};
struct BirdCue { Vec3 at; float left = 0.f; };   // brief overhead tell when a raven drops an icicle
std::vector<Zone> g_zones;
std::vector<Act> g_acts;
std::vector<Roll> g_rolls;
std::vector<Volley> g_volleys;
std::vector<BirdAct> g_birdActs;
std::vector<BirdCue> g_birdCues;
constexpr float kRollSpeed = 6.f, kRollRadius = 0.8f, kBall = measure::kThrowSpeed;
constexpr float kBirdWarnSec = 0.78f, kBirdReturnSec = 0.9f, kBirdAimStop = measure::kDiveAim;
std::mutex g_mu;
std::atomic<bool> visible{}, pictured{};
std::vector<shooter::ZoneView> g_views;
struct Seen { shooter::afx::Shot shot; bool shape = false; float ground[24]{}, here[24]{}; std::vector<shooter::math::V3> path; };
std::vector<Seen> g_seen;
float g_clock = 0.f, g_away[2]{};   // s these have been going on; where he is (x, z)
unsigned g_seed = 0x2468ACE1u, g_logs = 0;

bool ReadV3(const uint8_t* p, Vec3& out) { return game::ReadF(p, out.x) && game::ReadF(p + 4, out.y) && game::ReadF(p + 8, out.z); }
void WriteV3(uint8_t* p, const Vec3& v) { game::WriteF(p, v.x); game::WriteF(p + 4, v.y); game::WriteF(p + 8, v.z); }
bool Still(const uint8_t* elem) {   // v121: it has no way to go
    Vec3 from{}, to{};
    return ReadV3(elem + game::kElemPrev, from) && ReadV3(elem + game::kElemTarget, to) && std::fabs(from.x - to.x) + std::fabs(from.y - to.y) + std::fabs(from.z - to.z) < 0.05f;
}
void SetBirdPose(uint8_t* elem, const Vec3& pos, float yaw) {
    WriteV3(elem + game::kElemPos, pos);
    const float rad = (180.f - yaw) * shooter::math::kDeg;
    const Vec3 fwd{ std::sin(rad), 0.f, std::cos(rad) };
    WriteV3(elem + game::kElemPrev, pos);
    WriteV3(elem + game::kElemTarget, { pos.x + fwd.x, pos.y, pos.z + fwd.z });
    game::WriteF(elem + game::kElemYaw, yaw);
    game::WriteF(elem + game::kElemYawTo, yaw);
}
void RestoreBirdAct(const BirdAct& b) {
    uint32_t flags = 0;
    if (!b.elem || !game::ReadU32(b.elem + game::kElemFlags, flags)) return;
    WriteV3(b.elem + game::kElemPos, b.real);
    WriteV3(b.elem + game::kElemPrev, b.origPrev);
    WriteV3(b.elem + game::kElemTarget, b.origTarget);
    game::WriteF(b.elem + game::kElemSpeed, b.origSpeed);
    game::WriteF(b.elem + game::kElemYaw, b.origYaw);
    game::WriteF(b.elem + game::kElemYawTo, b.origYaw);
}
void RestoreAllBirds() {
    for (const BirdAct& b : g_birdActs) RestoreBirdAct(b);
    g_birdActs.clear();
    g_birdCues.clear();
}

float Chance() { g_seed = g_seed * 1664525u + 1013904223u; return float(g_seed >> 8) / 16777216.f; }
void Log(const char* fmt, ...) {
    char b[200];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "hazard", "%s", b);
}
bool GroundY(Vec3 p, float& y) {
    void* c = game::SantaController();
    game::ray::Hit hit;
    if (!c || !game::ray::Usable() || game::ray::Cast(c, p.x, p.y + 0.8f, p.z, 0.f, -1.f, 0.f, 10.f, hit) != 1) return false;
    y = p.y + 0.8f - hit.dist;
    return true;
}
void Add(Vec3 at, float radius, float warn, float life, int kind, float grow = 0.f) {
    float y = at.y;
    if (GroundY(at, y)) at.y = y;
    if (g_zones.size() >= 24) return;
    g_zones.push_back({ at, radius, 0.f, warn, life, kind, false, grow });
    Zone& z = g_zones.back();
    if (kind == 2) { for (float& h : z.here) h = 1.f; return; }
    for (int j = 0; j < 24; ++j) {   // the ground round it, so its marks lie on it and end at an edge
        const float a = float(j) * 6.2831853f / 24.f;
        float h = 0.f;
        z.ground[j] = GroundY({ at.x + radius * std::cos(a), at.y, at.z + radius * std::sin(a) }, h) && std::fabs(h - at.y) < .55f ? (h - at.y) / radius : 99.f;
    }
}
// v121: nothing of the level between two places. True when that can't be told.
bool Open(const Vec3& from, const Vec3& to) {
    void* c = game::SantaController();
    const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
    game::ray::Hit hit;
    return !c || !game::ray::Usable() || l < 0.02f || game::ray::Cast(c, from.x, from.y, from.z, dx / l, dy / l, dz / l, l, hit) != 1;
}
// The wave is snow on the ground: a few places of its ring are looked at each picture. Where the ground ends it ends too.
void WaveGround(Zone& z, float r, float dt) {
    for (int n = 0; n < 4; ++n) {
        const int j = z.probe++ % 24;
        const float a = float(j) * 6.2831853f / 24.f, out = r + 0.4f;
        float y = 0.f;
        measure::RingPart& p = z.part[j];
        if (out < z.core) { p.ground = p.looked = out; continue; }
        bool there = !p.over && GroundY({ z.at.x + out * std::cos(a), z.at.y + 0.4f, z.at.z + out * std::sin(a) }, y) && std::fabs(y - z.at.y) < 1.1f;
        if (!p.over) {                       // v121: not through a wall, and not over a gap
            const float high = z.at.y + 0.9f + std::max(0.f, z.ground[j]);
            there = p.Step(there, !Open({ z.at.x + p.looked * std::cos(a), high, z.at.z + p.looked * std::sin(a) }, { z.at.x + out * std::cos(a), high, z.at.z + out * std::sin(a) }), out) && there;
        }
        if (there && z.here[j] < 0.05f) z.ground[j] = y - z.at.y;
        if (there) z.ground[j] += (y - z.at.y - z.ground[j]) * 0.6f;
        z.here[j] = std::clamp(z.here[j] + (there ? 1.f : -1.f) * std::max(0.35f, 24.f * dt), 0.f, 1.f);
    }
}
// What Blizzard's pictures make of all this. Blue over a creature or a ball: a swing or a dash stops it at any time.
// Gold: get away, or meet it in the moment the star shines.
void See() {
    using shooter::afx::Is;
    namespace math = shooter::math;
    g_seen.clear();
    const auto add = [&](Is is, math::V3 at, float size, float age) -> shooter::afx::Shot& {
        g_seen.push_back({});
        auto& s = g_seen.back().shot;
        s.is = is; s.at = at; s.size = size; s.age = age;
        return s;
    };
    const auto v = [](const Vec3& p) { return math::V3{ p.x, p.y, p.z }; };
    for (const Zone& z : g_zones) {
        shooter::afx::Shot s;
        if (!PictureOf({ v(z.at), z.kind, z.radius, z.age, z.warn, z.life, z.grow, z.hit, std::hypot(g_away[0] - z.at.x, g_away[1] - z.at.z) }, s)) continue;
        g_seen.push_back({ s, true });
        std::copy_n(z.ground, 24, g_seen.back().ground);
        std::copy_n(z.here, 24, g_seen.back().here);
    }
    for (const Roll& r : g_rolls) {
        auto& s = add(Is::Roll, { r.at.x, r.at.y + kRollRadius, r.at.z }, kRollRadius, r.spin);
        s.dir = { r.dx * kRollSpeed, 0.f, r.dz * kRollSpeed };
        s.floor = true; s.floorY = r.at.y;
        s.cued = std::hypot(g_away[0] - r.at.x, g_away[1] - r.at.z) < 3.2f;
        g_seen.back().path.assign(r.path, r.path + r.paths);
    }
    for (const BirdAct& b : g_birdActs) {
        if (b.phase == 2 || (b.phase == 1 && b.t >= 0.62f)) continue;
        const float gy = b.hasGround ? b.groundY : b.to.y - 0.9f;
        const math::V3 way{ b.to.x - b.lastPos.x, b.to.y - b.lastPos.y, b.to.z - b.lastPos.z };
        if (b.phase == 0) {
            const float k = std::clamp(b.t, 0.f, 1.f);
            add(Is::MarkBlue, { b.lastPos.x, b.lastPos.y + 1.05f, b.lastPos.z }, 0.42f * (1.f + 0.42f * std::sin(std::clamp((k - 0.65f) / 0.35f, 0.f, 1.f) * 3.14159265f)), g_clock);
            add(Is::Rime, { b.to.x, gy, b.to.z }, 0.95f + 0.35f * (1.f - k), g_clock).k = k;
            add(Is::RavenShade, { b.to.x, gy, b.to.z }, 0.50f + 0.65f * k, g_clock).dir = way;
            continue;
        }
        const float k = std::clamp(b.t / 0.5f, 0.f, 1.f);
        if (b.t < 0.48f) { auto& s = add(Is::Rime, { b.to.x, gy, b.to.z }, 1.05f - 0.25f * k, g_clock); s.k = k; s.minor = true; }
        add(Is::RavenShade, { b.lastPos.x, gy, b.lastPos.z }, 0.65f + 0.95f * k, g_clock).dir = way;
        if (b.t > 0.1f && std::hypot(g_away[0] - b.lastPos.x, g_away[1] - b.lastPos.z) < 6.5f) {
            auto& s = add(Is::Beak, v(b.lastPos), 1.f, g_clock);
            s.dir = way; s.cued = true;
        }
    }
    for (const BirdCue& c : g_birdCues) add(Is::MarkGold, { c.at.x, c.at.y + 1.05f, c.at.z }, 0.36f, g_clock);
    int marks = 0;
    for (const Act& a : g_acts) if (a.mark > 0.f && marks < 3) {
        ++marks;
        add(a.gold ? Is::MarkGold : Is::MarkBlue, { a.at.x, a.at.y + a.head, a.at.z }, (a.gold ? 0.36f : 0.42f) * std::min(1.f, 6.f * a.mark), g_clock);
    }
    // v121: and over those that strike, run, leap or throw. Theirs is there without "Own attacks" too.
    static std::vector<creature_ai::Sign> signs;
    creature_ai::Signs(signs);
    for (const creature_ai::Sign& s : signs) {
        bool twice = marks >= 6;
        for (const Act& a : g_acts) twice = twice || (a.mark > 0.f && std::hypot(a.at.x - s.at[0], a.at.z - s.at[2]) < 0.6f);
        if (twice) continue;
        ++marks;
        add(s.gold ? Is::MarkGold : Is::MarkBlue, { s.at[0], s.at[1], s.at[2] }, (s.gold ? 0.36f : 0.42f) * s.size, g_clock);
    }
}
bool On() { return !shooter::Active() && herd::OwnAttacks() && game::InLevel(); }
void Mark(Act& a, float seconds, bool gold, float head) {
    a.mark = seconds; a.gold = gold; a.head = head;
    herd::Tell(herd::kMark, a.elem, &a.at.x, seconds, gold ? 1.f : 0.f, head);
}
// v123: what one of this player's creatures has just laid on the ground (the last zone, if there is one more than before) lies in the partner's level too.
void Share(size_t before, const uint8_t* elem) {
    if (g_zones.size() <= before) return;
    const Zone& z = g_zones.back();
    herd::Tell(herd::kZone, elem, &z.at.x, float(z.kind), z.radius, z.warn, z.life, z.grow, z.core);
}
// v74: nothing starts while he rides a moving platform or stands on something narrow: there is no room to answer it there.
bool Fair(const Vec3& feet, float dt) {
    static float wait = 0.f;
    static bool fair = true;
    wait -= dt;
    if (wait > 0.f) return fair;
    wait = 0.25f;
    if (ride::Active() || !creature_ai::Fair()) return fair = false;   // v120: nor in the first moment after it
    if (!moves::GetMotion().grounded) return fair;   // in the air: as it was where he left the ground
    int missing = 0;
    for (int k = 0; k < 4; ++k) {
        float y = 0.f;
        const Vec3 p{ feet.x + (k == 0 ? 0.9f : k == 1 ? -0.9f : 0.f), feet.y, feet.z + (k == 2 ? 0.9f : k == 3 ? -0.9f : 0.f) };
        if (!GroundY(p, y) || y < feet.y - 1.2f) ++missing;
    }
    return fair = missing < 2;
}
bool Sees(const Vec3& from, const Vec3& to) {
    void* c = game::SantaController();
    const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
    game::ray::Hit hit;
    return c && game::ray::Usable() && l > 0.5f && game::ray::Cast(c, from.x, from.y, from.z, dx / l, dy / l, dz / l, l - 0.4f, hit) == 0;
}
void Burst(const Vec3& at) {
    snow::Emit(at, snow::Event::Hit, GetTickCount64());
    for (int k = 0; k < 4; ++k) game::SpawnPresentSparkle({ at.x + std::cos(1.57f * float(k)) * 0.5f, at.y + 0.6f, at.z + std::sin(1.57f * float(k)) * 0.5f }, 0);
    game::PlaySound("Shoot_01", &at, 0.7f);
}
void Publish() {
    std::lock_guard<std::mutex> lk(g_mu);
    See();
    g_views.clear();
    for (const Zone& z : g_zones) {
        const bool falls = z.kind == 0 || z.kind == 4;
        if (falls && z.hit) continue;
        const bool warns = (z.kind == 1 || z.kind == 2) && z.age < z.warn;
        const float radius = z.kind != 2 ? z.radius : warns ? 1.25f : z.grow * (z.age - z.warn);
        g_views.push_back({ { z.at.x, z.at.y, z.at.z }, radius, warns ? 7 : z.kind,
                            falls || warns ? std::clamp(z.age / z.warn, 0.f, 1.f) : std::clamp((z.age - z.warn) / std::max(0.1f, z.life - z.warn), 0.f, 1.f) });
    }
    for (const Roll& r : g_rolls) g_views.push_back({ { r.at.x, r.at.y, r.at.z }, kRollRadius, 6, r.spin });
    for (const BirdAct& b : g_birdActs) {
        if (b.phase == 0 && g_views.size() < 24) {
            g_views.push_back({ { b.lastPos.x, b.lastPos.y + 1.05f, b.lastPos.z }, 0.46f, 8, std::clamp(b.t, 0.f, 0.99f) });
            if (g_views.size() < 24) {
                const float gy = b.hasGround ? b.groundY : b.to.y - 0.9f;
                g_views.push_back({ { b.to.x, gy, b.to.z }, 1.1f, 9, std::clamp(b.t, 0.f, 1.f) });
            }
        } else if (b.phase == 1 && b.t < 0.65f && g_views.size() < 24) {
            g_views.push_back({ { b.lastPos.x, b.lastPos.y + (b.t >= 0.14f ? 0.f : 0.95f), b.lastPos.z },
                                b.t >= 0.14f ? 0.55f : 0.42f, 8, b.t >= 0.14f ? 1.4f : 0.95f });
            if (g_views.size() < 24) {
                const float gy = b.hasGround ? b.groundY : b.to.y - 0.9f;
                g_views.push_back({ { b.to.x, gy, b.to.z }, 1.05f, 9, std::clamp(b.t / 0.5f, 0.f, 1.f) });
            }
            if (g_views.size() < 24) {
                const Vec3 trail{ b.lastPos.x, b.lastPos.y + 0.1f, b.lastPos.z };
                g_views.push_back({ { trail.x, trail.y, trail.z }, 0.18f, 10, b.t });
            }
        }
    }
    for (const BirdCue& c : g_birdCues) {
        if (g_views.size() < 24) g_views.push_back({ { c.at.x, c.at.y + 1.05f, c.at.z }, 0.44f, 8, 2.0f });
    }
    visible.store(!g_views.empty() || !g_seen.empty());
    pictured.store(!g_seen.empty());
}

} // namespace

bool HasViews() { return visible.load(); }
bool HasPictures() { return pictured.load(); }
bool Wanted() { return On() || creature_ai::Measured(); }
bool PictureOf(const Lying& z, shooter::afx::Shot& s) {
    using shooter::afx::Is;
    s = {};
    s.at = z.at; s.size = z.radius; s.age = z.age;
    s.seed = int(std::fabs(z.at.x * 13.f + z.at.z * 7.f));
    if (z.kind == 0 || z.kind == 4) {
        s.minor = z.kind == 4;
        const float since = z.age - z.warn;
        if (since >= 0.f && z.hit) {
            if (since > kLanded) return false;
            s.is = Is::Shatter; s.age = since; s.k = since / kLanded;
            return true;
        }
        s.is = Is::Icicles;
        s.k = std::clamp(z.age / std::max(0.01f, z.warn), 0.f, 1.f);
        s.cued = !z.hit && since > -0.35f && z.away < z.radius + 0.3f;   // out of there
        return true;
    }
    if (z.kind == 1) {
        if (z.age < z.warn) { s.is = Is::Heat; s.k = z.age / z.warn; return true; }
        s.is = Is::Fire; s.age = z.age - z.warn; s.k = std::max(0.f, z.life - z.age);
        return s.k > 0.f;
    }
    if (z.kind == 2) {
        if (z.age < z.warn) { s.is = Is::Snow; s.size = 0.f; return false; }   // (the creature itself shows it: its mark, and how it rears up)
        const float r = z.grow * (z.age - z.warn);
        s.is = Is::Wave; s.size = r; s.age = z.age - z.warn; s.k = r / std::max(0.1f, z.radius); s.minor = z.radius < 8.f;
        s.cued = !z.hit && z.away > r && z.away - r < z.grow * 0.32f;
        return r > 0.05f && r <= z.radius;
    }
    s.is = Is::Patch; s.k = std::max(0.f, z.life - z.age);
    return s.k > 0.f;
}
void Pictures(std::vector<shooter::afx::Shot>& out) {
    static std::vector<Seen> mine;   // (what the pictures point to must stay until they are drawn)
    out.clear();
    std::lock_guard<std::mutex> lk(g_mu);
    if (!game::InLevel() || shooter::Active()) return;
    mine = g_seen;
    for (Seen& s : mine) {
        if (s.shape) s.shot.ground = s.ground;
        if (s.shape && s.shot.is == shooter::afx::Is::Wave) s.shot.here = s.here;
        if (!s.path.empty()) { s.shot.path = s.path.data(); s.shot.paths = int(s.path.size()); }
        out.push_back(s.shot);
    }
}

void Leave() {
    RestoreAllBirds();
    g_zones.clear();
    g_acts.clear();
    g_rolls.clear();
    g_volleys.clear();
    g_clock = 0.f;
    Publish();
}

void Mine(std::vector<ScBeast>& out) {
    for (const BirdAct& b : g_birdActs) {
        const uint32_t index = herd::IndexOf(b.elem);
        if (index == kScNone || !herd::Lives(b.elem)) continue;
        const bool strikes = b.phase == 1 && !b.hit && b.t > 0.14f && b.t < 0.64f;
        out.push_back({ index, { b.lastPos.x, b.lastPos.y, b.lastPos.z }, b.yaw,
                        uint32_t(herd::kFlies | (strikes ? herd::kStrikes : herd::kHarmless) | (b.phase == 0 ? herd::kSign : 0u)), uint32_t(herd::kRateOne) });
    }
}
bool LetGo(uint8_t* elem, herd::Path& p) {
    for (size_t i = 0; i < g_birdActs.size(); ++i) {
        const BirdAct b = g_birdActs[i];
        if (b.elem != elem) continue;
        p = { { b.real.x, b.real.y, b.real.z }, { b.origPrev.x, b.origPrev.y, b.origPrev.z }, { b.origTarget.x, b.origTarget.y, b.origTarget.z }, b.origSpeed, b.origYaw };
        g_birdActs[i] = g_birdActs.back();
        g_birdActs.pop_back();
        return true;
    }
    return false;
}
void Hear(const ScTell& t, uint8_t* elem) {
    if (!On()) return;
    const Vec3 at{ t.pos.x, t.pos.y, t.pos.z };
    Vec3 me{};
    const bool near_ = game::GetPos(me) && std::hypot(me.x - at.x, me.z - at.z) < 12.f && std::fabs(me.y - at.y) < 6.f;
    Act* a = nullptr;
    for (Act& q : g_acts) if (elem && q.elem == elem) a = &q;
    if (!a && elem && g_acts.size() < 96) { g_acts.push_back({ elem, 3.f + 5.f * Chance(), at, false, true, Chance() < 0.5f }); a = &g_acts.back(); }
    if (t.kind == herd::kMark) {
        if (a) { a->at = at; a->mark = std::clamp(t.a[0], 0.f, 3.f); a->gold = t.a[1] != 0.f; a->head = std::clamp(t.a[2], 0.5f, 6.f); }
        return;
    }
    if (a) a->wait = std::max(a->wait, 5.f);   // one creature doesn't do it for each of them at once
    if (t.kind == herd::kRoll) {
        const float l = std::hypot(t.a[0], t.a[1]);
        if (l < 0.5f || g_rolls.size() >= 8) return;
        g_rolls.push_back({ at, t.a[0] / l, t.a[1] / l, std::clamp(t.a[2], 1.f, 40.f), 0.f });
        g_rolls.back().wait = std::clamp(t.a[3], 0.f, 3.f);
        g_rolls.back().theirs = true;
        game::PlaySound("Shoot_01", &at, 1.0f);
        if (near_) creature_ai::OthersTurn(g_rolls.back().wait + 1.5f);
        return;
    }
    const int kind = int(t.a[0]);
    if (kind < 0 || kind > 4) return;
    const size_t before = g_zones.size();
    Add(at, std::clamp(t.a[1], 0.2f, 12.f), std::clamp(t.a[2], 0.f, 4.f), std::clamp(t.a[3], 0.1f, 10.f), kind, std::clamp(t.a[4], 0.f, 20.f));
    if (g_zones.size() <= before) return;
    Zone& z = g_zones.back();
    z.theirs = true;
    if (kind == 2) { z.from = elem; z.core = std::clamp(t.a[5], 0.f, 3.f); if (z.core > 0.f) z.at.y = at.y; }
    if (kind != 3) {
        game::PlaySound(kind == 2 ? "Jumper_Action" : "Shoot_01", &at, 0.8f);
        if (near_) creature_ai::OthersTurn(z.warn + (kind == 2 ? 1.f : 0.4f));
    }
}

bool Diving(const uint8_t* elem) {
    for (const BirdAct& b : g_birdActs) if (b.elem == elem) return true;
    return false;
}
int Views(shooter::ZoneView* out, int most) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (!game::InLevel() || shooter::Active()) return 0;   // nothing of a level that is over
    const int n = std::min(most, int(g_views.size()));
    for (int i = 0; i < n; ++i) out[i] = g_views[i];
    return n;
}

void Frame(bool newLevel, bool paused, double dtReal) {
    if (newLevel) { RestoreAllBirds(); g_zones.clear(); g_acts.clear(); g_rolls.clear(); g_volleys.clear(); g_logs = 0; }
    if (!On()) {
        static bool signs = false;
        if (!g_zones.empty() || !g_acts.empty() || !g_rolls.empty() || !g_volleys.empty() || !g_birdActs.empty() || !g_birdCues.empty()) Leave();
        const bool want = creature_ai::Measured() && game::InLevel();   // v121: only the marks over them
        if (want && !paused && dtReal > 0.0 && dtReal <= 0.25) g_clock += float(dtReal);
        if (want || signs) Publish();
        signs = want;
        return;
    }
    Vec3 feet{};
    if (paused || dtReal <= 0.0 || dtReal > 0.25 || !game::GetPos(feet)) return;
    const float dt = float(dtReal);
    const moves::SwingView swing = moves::Swing();
    const bool fair = Fair(feet, dt);
    g_clock += dt;
    g_away[0] = feet.x; g_away[1] = feet.z;

    // What lies and runs.
    for (size_t i = 0; i < g_zones.size();) {
        Zone& z = g_zones[i];
        z.age += dt;
        const float hd = std::sqrt((feet.x - z.at.x) * (feet.x - z.at.x) + (feet.z - z.at.z) * (feet.z - z.at.z)), up = feet.y - z.at.y;
        bool gone = z.age > z.life;
        switch (z.kind) {
        case 0: case 4:
            if (!z.hit && z.age >= z.warn) {
                z.hit = true;
                snow::Emit(z.at, snow::Event::Hit, GetTickCount64());
                for (int k = 0; k < 3; ++k) game::SpawnPresentSparkle({ z.at.x + std::cos(2.1f * float(k)) * 0.4f, z.at.y + 0.3f, z.at.z + std::sin(2.1f * float(k)) * 0.4f }, k);
                game::PlaySound("Jumper_Action", &z.at, 0.9f);
                if (hd < z.radius && up > -2.f && up < 3.f && moves::HazardHit(z.at.x, z.at.y + 3.f, z.at.z)) Log("falling icicles hit him");
            }
            break;
        case 2: {
            if (z.age < z.warn) {
                uint32_t flags = 0;
                Vec3 now{};
                if (z.from && game::ReadU32(z.from + game::kElemFlags, flags) && (flags & 3u)) gone = true;   // v121: beaten before it came down
                else if (z.from && ReadV3(z.from + game::kElemPos, now) && std::fabs(now.y - z.at.y) < 2.f) {
                    float y = now.y;
                    z.at = { now.x, z.core > 0.f ? now.y : GroundY({ now.x, now.y + 0.6f, now.z }, y) ? y : z.at.y, now.z };
                }
                break;
            }
            const float r = z.grow * (z.age - z.warn);
            WaveGround(z, r, dt);
            if (!z.hit && std::fabs(hd - r) < 0.7f && up > -1.5f && up < 0.55f && !z.part[measure::PartAt(feet.x - z.at.x, feet.z - z.at.z)].over) {
                z.hit = true;
                if (swing.open) { moves::HazardReward(feet.x, feet.y, feet.z); Log("he cuts through a ring of snow"); }
                else if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("a ring of snow hits him");
            }
            if (r > z.radius) gone = true;
            break;
        }
        case 1:
            if (z.age >= z.warn && !z.hit) { z.hit = true; game::PlaySound("Jumper_Action", &z.at, 0.8f); }
            if (z.age >= z.warn && hd < z.radius && std::fabs(up) < 0.7f && moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("the burning patch hits him");
            break;
        default:
            if (hd < z.radius && std::fabs(up) < 0.5f) { if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("he steps on spines"); gone = true; }
            break;
        }
        if (gone) { g_zones[i] = g_zones.back(); g_zones.pop_back(); } else ++i;
    }

    // v74: what rolls. It follows the ground, ends at a wall, an edge or its length; a dash or a swing breaks it.
    for (size_t i = 0; i < g_rolls.size();) {
        Roll& r = g_rolls[i];
        if (r.wait > 0.f) { r.wait -= dt; r.spin += dt; ++i; continue; }   // v120: it lies there first
        r.at.x += r.dx * kRollSpeed * dt;
        r.at.z += r.dz * kRollSpeed * dt;
        r.left -= kRollSpeed * dt;
        r.spin += dt;
        if (!r.paths || std::hypot(r.at.x - r.path[r.paths - 1].x, r.at.z - r.path[r.paths - 1].z) > 0.35f) {   // its track in the snow
            if (r.paths == 12) { std::copy(r.path + 1, r.path + 12, r.path); --r.paths; }
            r.path[r.paths++] = { r.at.x, r.at.y, r.at.z };
        }
        float y = r.at.y;
        bool gone = r.left <= 0.f || !GroundY(r.at, y) || y < r.at.y - 1.5f || y > r.at.y + 0.6f ||
                    !Sees({ r.at.x, r.at.y + 0.6f, r.at.z }, { r.at.x + r.dx * 1.4f, r.at.y + 0.6f, r.at.z + r.dz * 1.4f });   // a wall before it
        if (!gone) {
            r.at.y = y;
            const float hd = std::sqrt((feet.x - r.at.x) * (feet.x - r.at.x) + (feet.z - r.at.z) * (feet.z - r.at.z)), up = feet.y - r.at.y;
            if (up > -1.5f && up < 2.f * kRollRadius + 0.3f) {
                if (swing.open && hd < swing.reach + kRollRadius) { gone = true; moves::HazardReward(r.at.x, r.at.y, r.at.z); Log("his swing breaks a rolling snowball"); }
                else if (moves::Dash().dashing && hd < kRollRadius + 0.6f) { gone = true; moves::HazardReward(r.at.x, r.at.y, r.at.z); Log("he dashes through a rolling snowball"); }
                else if (hd < kRollRadius + 0.3f && up < 0.9f) { gone = true; if (moves::HazardHit(r.at.x - r.dx, r.at.y, r.at.z - r.dz)) Log("a rolling snowball hits him"); }
            }
        }
        if (gone) { Burst(r.at); g_rolls[i] = g_rolls.back(); g_rolls.pop_back(); } else ++i;
    }
    // v74: three snowballs one after the other, each at where he is then. The swing sends back what is in its reach.
    for (size_t i = 0; i < g_volleys.size();) {
        Volley& v = g_volleys[i];
        v.wait -= dt;
        if (v.wait <= 0.f) {
            uint8_t* ball = game::CanThrowSnowball() ? game::ThrowSnowball(v.from, { feet.x, feet.y + 0.9f, feet.z }, kBall) : nullptr;
            if (ball) { moves::BallFrom(ball, v.elem); game::PlaySound("Shoot_01", &v.from, 1.0f); }
            --v.left;
            v.wait = measure::kThrowGap;
        }
        if (v.left <= 0) { g_volleys[i] = g_volleys.back(); g_volleys.pop_back(); } else ++i;
    }

    // Ravens swoop-diving in Platform mode: warn hover -> smooth forward SwoopAt -> climb return.
    for (size_t i = 0; i < g_birdCues.size();) {
        g_birdCues[i].left -= dt;
        if (g_birdCues[i].left <= 0.f) { g_birdCues[i] = g_birdCues.back(); g_birdCues.pop_back(); } else ++i;
    }
    for (size_t i = 0; i < g_birdActs.size();) {
        BirdAct& b = g_birdActs[i];
        uint32_t flags = 0;
        if (!game::ReadU32(b.elem + game::kElemFlags, flags) || (flags & 3u)) {
            RestoreBirdAct(b);               // v121: beaten in its dive: it comes back (at a checkpoint) on its own path
            g_birdActs[i] = g_birdActs.back();
            g_birdActs.pop_back();
            continue;
        }
        const auto turnTo = [&](Vec3 dir, float rate) {
            if (std::hypot(dir.x, dir.z) > 0.005f)
                b.yaw = shooter::enemy::TurnYaw(b.yaw, shooter::enemy::RavenYaw({ dir.x, 0.f, dir.z }), rate * dt);
        };
        if (b.phase == 0) {
            b.t += dt / kBirdWarnSec;
            b.to = { feet.x, feet.y + 0.9f, feet.z };
            b.groundY = feet.y;
            b.hasGround = true;
            const float k = std::min(1.f, b.t);
            const Vec3 at{ b.real.x, b.real.y + 0.65f * std::sin(k * 1.5707963f), b.real.z };
            turnTo({ b.to.x - at.x, 0.f, b.to.z - at.z }, 540.f);
            b.lastPos = at;
            SetBirdPose(b.elem, at, b.yaw);
            if (b.t >= 1.f) {
                b.phase = 1;
                b.home = at;
                b.t = 0.f;
                const float d = std::sqrt((b.to.x - at.x) * (b.to.x - at.x) + (b.to.y - at.y) * (b.to.y - at.y) + (b.to.z - at.z) * (b.to.z - at.z));
                b.len = std::clamp(shooter::enemy::DiveTime(d), measure::kDiveLeast, 2.5f);
                audio::music::ArmPitch(1.85f);
                game::PlaySound("Goblin_Idle", &at, 0.85f);
                audio::music::DisarmPitch();
                game::SpawnPresentSparkle(at, 1);
            }
            ++i;
        } else if (b.phase == 1) {
            b.t += dt / b.len;
            if (b.t < kBirdAimStop) {
                b.to = { feet.x, feet.y + 0.9f, feet.z };
                b.groundY = feet.y;
                b.hasGround = true;
            } else if (!b.fixed) {   // v120: from here it flies where it aimed: the sign to step aside or swing
                b.fixed = true;
                audio::music::ArmPitch(1.6f);
                game::PlaySound("Jumper_Action", &b.lastPos, 0.9f);
                audio::music::DisarmPitch();
                game::SpawnPresentSparkle(b.lastPos, 0);
            }
            const auto pos3 = shooter::enemy::SwoopAt({ b.home.x, b.home.y, b.home.z }, { b.to.x, b.to.y, b.to.z }, b.t, b.side);
            const Vec3 at{ pos3.x, pos3.y, pos3.z };
            turnTo({ at.x - b.lastPos.x, 0.f, at.z - b.lastPos.z }, 600.f);
            b.lastPos = at;
            SetBirdPose(b.elem, at, b.yaw);
            const float dist = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.y + 0.9f - at.y) * (feet.y + 0.9f - at.y) + (feet.z - at.z) * (feet.z - at.z));
            bool knocked = false;
            if (b.t > 0.1f && b.t < 0.72f) {
                if (swing.open && dist < swing.reach + 1.15f) {
                    knocked = true;
                    moves::HazardReward(at.x, at.y, at.z);
                    Log("he swats a diving raven out of the air");
                } else if (moves::Dash().dashing && dist < 1.5f) {
                    knocked = true;
                    moves::HazardReward(at.x, at.y, at.z);
                    Log("he dashes through a diving raven");
                } else if (!b.hit && b.t > 0.14f && b.t < 0.64f && dist < 1.05f) {
                    b.hit = true;
                    if (moves::HazardHit(at.x, at.y, at.z)) Log("a diving raven strikes him");
                }
            }
            if (knocked) {
                Burst(at);
                b.phase = 2;
                b.upFrom = at;
                b.t = 0.f;
            } else if (b.t >= 1.f) {
                RestoreBirdAct(b);
                g_birdActs[i] = g_birdActs.back();
                g_birdActs.pop_back();
                continue;
            }
            ++i;
        } else {
            b.t += dt / kBirdReturnSec;
            const float k = std::min(1.f, b.t), s = k * k * (3.f - 2.f * k);
            if (k >= 1.f) {
                RestoreBirdAct(b);
                g_birdActs[i] = g_birdActs.back();
                g_birdActs.pop_back();
                continue;
            }
            const Vec3 at{ b.upFrom.x + (b.real.x - b.upFrom.x) * s,
                         b.upFrom.y + (b.real.y - b.upFrom.y) * s + 1.0f * std::sin(k * 3.14159265f),
                         b.upFrom.z + (b.real.z - b.upFrom.z) * s };
            turnTo({ at.x - b.lastPos.x, 0.f, at.z - b.lastPos.z }, 540.f);
            b.lastPos = at;
            SetBirdPose(b.elem, at, b.yaw);
            ++i;
        }
    }

    // What each kind does by itself. Slower and with longer warnings than in Blizzard: he has no gun here.
    // v74: no more of the large ones at once than creatures may attack at once (Creatures > Attackers).
    const int attackers = herd::Rules().attackers;
    const auto far_ = [&](const Vec3& p) { return std::hypot(p.x - feet.x, p.z - feet.z) > 14.f; };   // v123: what is over there with the partner is no turn at him
    int large = int(g_volleys.size() + g_birdActs.size());
    for (const Roll& r : g_rolls) large += !(r.theirs && far_(r.at));
    for (const Zone& z : g_zones) if (!(z.theirs && far_(z.at))) large += z.kind == 0 || z.kind == 1 || z.kind == 4 || (z.kind == 2 && z.radius > 5.f);
    if (!creature_ai::Quiet()) {
        for (Act& a : g_acts) a.here = false;
        game::ForEachElement([&](const game::Element& e) {
            uint32_t id = 0;
            if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
            if (!game::IsCreatureType(e.type)) return true;
            game::ReadU32(e.type + game::kTypeId, id);
            const uint32_t own = id;
            id = brain::KindOf(id);   // Rosso's creatures as the game's own
            const Role role = shooter::enemy::RoleOf(id, e.behaviour == 12);
            const Vec3 at{ e.pos.x, e.pos.y + 0.6f, e.pos.z };
            Act* a = nullptr;
            for (Act& q : g_acts) if (q.elem == e.elem) a = &q;
            if (!a) {
                if (g_acts.size() < 96) g_acts.push_back({ e.elem, 3.f + 5.f * Chance(), at, false, true, Chance() < 0.5f });
                return true;
            }
            a->at = e.pos;
            a->mark = std::max(0.f, a->mark - dt);
            a->wait = std::max(0.f, a->wait - dt);
            if (herd::Puppet(e.elem)) { a->here = true; a->near_ = 0.f; a->air = false; a->last = at; return true; }   // v123: what it does its own game knows
            const size_t lie = g_zones.size();
            const float hd = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.z - at.z) * (feet.z - at.z)), up = at.y - feet.y;
            a->here = true;
            a->near_ = hd < 18.f && fair && creature_ai::HasHim(e.elem) ? a->near_ + dt : 0.f;   // v120: it has him for a moment first
            const bool room = a->near_ >= measure::kLook && Room(fair, large, attackers) && creature_ai::CanSpecial(e.elem);
            if (e.elem == watched) {
                static float told = 0.f;
                if (told > g_clock) told = 0.f;
                if (g_clock - told >= 1.f) {
                    told = g_clock;
                    float y = -99.f;
                    GroundY(e.pos, y);
                    const auto from = [&](float h) { game::ray::Hit r; const float l = std::max(.1f, hd); return game::ray::Cast(game::SantaController(), feet.x, feet.y + h, feet.z, (at.x - feet.x) / l, 0.f, (at.z - feet.z) / l, l, r) == 1 ? r.dist : -1.f; };
                    Log("he is at %.1f %.1f %.1f; towards it a ray at 0.5 m meets something after %.2f m, at 0.9 %.2f, at 1.3 %.2f, at 2 %.2f, at 3 %.2f", double(feet.x), double(feet.y), double(feet.z), double(from(.5f)), double(from(.9f)), double(from(1.3f)), double(from(2.f)), double(from(3.f)));
                    Log("%u: %.1f m, up %.1f, has him %.1f s, wait %.1f, fair %d, large %d of %d, may %d, sees %d, floor %.1f of %.1f", own, double(hd), double(up), double(a->near_), double(a->wait), int(fair), large, attackers,
                        int(creature_ai::CanSpecial(e.elem)), int(Sees({ at.x + (feet.x - at.x) / std::max(.1f, hd) * .5f, e.pos.y + 1.1f, at.z + (feet.z - at.z) / std::max(.1f, hd) * .5f }, { feet.x, feet.y + .9f, feet.z })), double(y), double(e.pos.y));
                }
            }
            const bool yeti = id >= 16 && id <= 19, walker = id == 6 || id == 7 || id == 368;
            // v121: what comes at him from afar only starts where he can see the one that does it. Not seen: it looks again in a second.
            const auto seen = [&](float high) {
                if (hd > 0.9f && Sees({ at.x + (feet.x - at.x) / hd * 0.5f, e.pos.y + high, at.z + (feet.z - at.z) / hd * 0.5f }, { feet.x, feet.y + 0.9f, feet.z })) return true;
                a->wait = 1.f;
                return false;
            };
            if (role == Role::Brute && !yeti) {   // v74: the big troll and the bears set the ground under him alight
                if (room && a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 4.f && hd < 12.f && std::fabs(up) < 3.f && seen(1.4f)) {
                    a->wait = 10.f + 4.f * Chance();
                    Add(feet, 1.8f, 1.2f, 5.2f, 1);
                    Share(lie, e.elem);
                    Mark(*a, 1.2f, true, measure::MarkHigh(own, id));
                    creature_ai::StartSpecial(e.elem, .42f, 1.5f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 1);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a large one sets the ground alight where he stands (%.0f m)", double(hd));
                }
            } else if (role == Role::Rusher) {
                // v121: those that keep their place or glide along a line (12) did nothing at all, however near he came. They turn to him, and slam too.
                const bool stands = e.behaviour == 12;
                float floor = 0.f, speed = 1.f, yaw = 0.f;
                if (stands && a->near_ > 0.f && hd > 0.3f && hd < 9.f && std::fabs(up) < 3.f && game::ReadF(e.elem + game::kElemSpeed, speed) && (speed < 0.05f || Still(e.elem)) && game::ReadF(e.elem + game::kElemYaw, yaw)) {
                    yaw = shooter::enemy::TurnYaw(yaw, shooter::enemy::RavenYaw({ feet.x - at.x, 0.f, feet.z - at.z }), 300.f * dt);
                    game::WriteF(e.elem + game::kElemYaw, yaw);
                    game::WriteF(e.elem + game::kElemYawTo, yaw);
                }
                const bool may = stands ? hd > measure::kStandNear && hd < measure::kStandFar && GroundY(e.pos, floor) && floor > e.pos.y - 1.2f
                                        : creature_ai::Managed(e.elem) && hd > 3.f && hd < 9.f;
                const auto toHim = [&] {     // from him to where its body begins
                    const float k = std::max(0.f, 1.f - (measure::kStandBody - 0.4f) / std::max(0.1f, hd));
                    if (Sees({ feet.x, feet.y + 0.9f, feet.z }, { feet.x + (at.x - feet.x) * k, feet.y + 0.9f + (e.pos.y + 1.1f - feet.y - 0.9f) * k, feet.z + (at.z - feet.z) * k })) return true;
                    a->wait = 1.f;
                    return false;
                };
                if (room && a->wait <= 0.f && may && std::fabs(up) < 2.f && (stands ? toHim() : seen(1.1f))) {
                    a->wait = 9.f + 4.f * Chance();
                    const size_t before = g_zones.size();
                    Add(at, measure::kSlamReach, measure::kSlamWarn, 3.f, 2, measure::kSlamSpeed);
                    if (g_zones.size() > before) {
                        g_zones.back().from = e.elem;
                        if (stands) { g_zones.back().core = measure::kStandBody; g_zones.back().at.y = e.pos.y; }
                    }
                    Share(before, e.elem);
                    Mark(*a, measure::kSlamWarn, true, measure::MarkHigh(own, id));
                    creature_ai::StartSpecial(e.elem, measure::kSlamWarn, measure::kSlamWarn + hd / measure::kSlamSpeed + .3f);
                    ++large;
                    game::SpawnPresentSparkle(at, 1);
                    game::PlaySound("Jumper_Action", &at, 1.0f);
                    if (++g_logs <= 20) Log("a troll slams the ground %.0f m away", double(hd));
                }
            } else if (role == Role::Roller) {
                const float moved = std::sqrt((at.x - a->last.x) * (at.x - a->last.x) + (at.z - a->last.z) * (at.z - a->last.z));
                if (moved > 30.f) a->last = at;
                else if (moved > 2.6f && creature_ai::Managed(e.elem) && !creature_ai::Harmless(e.elem)) {
                    a->last = at;
                    int lying = 0;
                    for (const Zone& z : g_zones) lying += z.kind == 3 && !z.theirs;
                    if (fair && lying < measure::kSpines) { Add(at, 0.75f, 0.f, measure::kSpineLife, 3); Share(lie, e.elem); }
                }
            } else if (role == Role::Flyer) {
                bool diving = false;
                for (const BirdAct& b : g_birdActs) diving = diving || b.elem == e.elem;
                if (diving) return true;
                if (room && a->wait <= 0.f && hd < 6.f && up > 2.5f && up < 18.f && (Sees(at, { feet.x, feet.y + 1.0f, feet.z }) || (a->wait = 1.f, false))) {
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 1.4f, 1.3f, 1.3f + kLanded, 4);
                    Share(lie, e.elem);
                    creature_ai::StartSpecial(e.elem, 0.f, 1.6f);
                    // Turn the raven to face its drop point and show a matching overhead tell mark.
                    const float y = shooter::enemy::RavenYaw({ feet.x - at.x, 0.f, feet.z - at.z });
                    game::WriteF(e.elem + game::kElemYaw, y);
                    game::WriteF(e.elem + game::kElemYawTo, y);
                    if (g_birdCues.size() < 8) g_birdCues.push_back({ at, 1.1f });
                    ++large;
                    game::PlaySound("Shoot_01", &at, 0.6f);
                    if (++g_logs <= 20) Log("a raven lets an icicle fall from %.0f m above", double(up));
                } else if (room && a->wait <= 0.f && hd >= 4.f && hd <= 15.f && std::fabs(up) < 12.f && g_birdActs.size() < 2 &&
                           Sees(at, { feet.x, feet.y + 1.0f, feet.z })) {
                    BirdAct b;
                    b.elem = e.elem;
                    if (ReadV3(e.elem + game::kElemPos, b.real) && game::ReadF(e.elem + game::kElemSpeed, b.origSpeed)) {
                        ReadV3(e.elem + game::kElemPrev, b.origPrev);
                        ReadV3(e.elem + game::kElemTarget, b.origTarget);
                        if (!game::ReadF(e.elem + game::kElemYaw, b.origYaw))
                            b.origYaw = shooter::enemy::RavenYaw({ b.origTarget.x - b.origPrev.x, 0.f, b.origTarget.z - b.origPrev.z });
                        b.yaw = b.origYaw;
                        b.home = b.lastPos = b.real;
                        b.to = { feet.x, feet.y + 0.9f, feet.z };
                        b.groundY = feet.y;
                        b.hasGround = true;
                        b.side = Chance() < 0.5f ? -1.f : 1.f;
                        game::WriteF(e.elem + game::kElemSpeed, 0.f);
                        g_birdActs.push_back(b);
                        a->wait = 9.f + 4.f * Chance();
                        creature_ai::StartSpecial(e.elem, 0.f, kBirdWarnSec + .5f * std::clamp(shooter::enemy::DiveTime(hd), measure::kDiveLeast, 2.5f) + .4f);
                        ++large;
                        audio::music::ArmPitch(1.65f);
                        game::PlaySound("Goblin_Idle", &at, 0.85f);
                        audio::music::DisarmPitch();
                        if (++g_logs <= 20) Log("a raven prepares a swoop dive (%.0f m)", double(hd));
                    }
                }
            } else if (yeti && a->other) {   // v74: a yeti's turns: a snowball along the ground, then icicles
                if (room && a->wait <= 0.f && hd > 5.f && hd < 18.f && std::fabs(up) < 1.5f && seen(1.1f)) {
                    a->wait = 8.f + 4.f * Chance();
                    a->other = false;
                    const float dx = (feet.x - at.x) / hd, dz = (feet.z - at.z) / hd;
                    creature_ai::StartSpecial(e.elem, 0.f, measure::kRollWarn + hd / kRollSpeed + .3f);
                    Mark(*a, .7f, false, 2.4f);
                    g_rolls.push_back({ { e.pos.x + dx * 1.2f, e.pos.y, e.pos.z + dz * 1.2f }, dx, dz, 24.f, 0.f });
                    g_rolls.back().wait = measure::kRollWarn;
                    herd::Tell(herd::kRoll, e.elem, &g_rolls.back().at.x, dx, dz, 24.f, measure::kRollWarn);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 0);
                    game::PlaySound("Shoot_01", &at, 1.0f);
                    if (++g_logs <= 20) Log("a yeti rolls a snowball at him (%.0f m)", double(hd));
                } else if (a->wait <= 0.f && std::fabs(up) >= 1.5f) a->other = false;   // not on his floor: the icicles instead
            } else if (walker) {                // v74: a walking snowman throws three in a row
                if (room && a->wait <= 0.f && hd > 5.f && hd < 15.f && std::fabs(up) < 4.f && game::CanThrowSnowball()) {
                    a->wait = 1.f;              // looks again soon when he is out of sight
                    const Vec3 from{ at.x + (feet.x - at.x) / hd * 0.5f, e.pos.y + 1.1f, at.z + (feet.z - at.z) / hd * 0.5f };
                    if (Sees(from, { feet.x, feet.y + 0.9f, feet.z })) {
                        a->wait = 9.f + 4.f * Chance();
                        g_volleys.push_back({ e.elem, from, 3, measure::kThrowWarn });
                        Mark(*a, measure::kThrowWarn, false, 2.2f);
                        creature_ai::StartSpecial(e.elem, measure::kThrowWarn + 2.f * measure::kThrowGap, measure::kThrowWarn + 2.f * measure::kThrowGap + hd / kBall + .2f);
                        ++large;
                        game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                        if (++g_logs <= 20) Log("a walking snowman throws three in a row (%.0f m)", double(hd));
                    }
                }
            } else if (role == Role::Thrower || yeti) {
                if (room && a->wait <= 0.f && hd > 4.f && hd < 16.f && std::fabs(up) < 5.f && seen(yeti ? 1.6f : 1.1f)) {
                    a->other = true;
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 2.3f, 1.4f, 1.4f + kLanded, 0);
                    Share(lie, e.elem);
                    Mark(*a, 1.1f, true, yeti ? 2.4f : 2.2f);
                    creature_ai::StartSpecial(e.elem, 0.f, 1.7f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a %s calls icicles down where he stands (%.0f m)", yeti ? "yeti" : "snowman", double(hd));
                }
            } else if (role == Role::Leaper) {
                const bool air = creature_ai::Airborne(e.elem);
                if (fair && a->air && !air && hd < 8.f && creature_ai::Free()) {
                    creature_ai::StartSpecial(e.elem, 0.f, measure::kLandWarn + measure::kLandReach / measure::kSlamSpeed);   // v121: a turn as any other: it strikes when the ring is out
                    Add(at, measure::kLandReach, measure::kLandWarn, 1.5f, 2, measure::kSlamSpeed); Share(lie, e.elem); game::PlaySound("Jumper_Action", &at, 0.6f); }
                a->air = air;
            }
            return true;
        });
        for (size_t i = 0; i < g_acts.size();) if (!g_acts[i].here) { g_acts[i] = g_acts.back(); g_acts.pop_back(); } else ++i;
    }
    Publish();
}

} // namespace scit::gameplay::hazards
