#include "audio/music_player.hpp"
#include "gameplay/snow_fx.hpp"
#include <windows.h>
#include "gameplay/hazards.hpp"

#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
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
struct Zone { Vec3 at; float radius, age, warn, life; int kind; bool hit; float grow; };
struct Act { uint8_t* elem; float wait; Vec3 last; bool air, here, other; };
struct Roll { Vec3 at; float dx, dz, left, spin; };                 // v74: a yeti's snowball on the ground: jump it, dash or swing through it
struct Volley { uint8_t* elem; Vec3 from; int left; float wait; };  // v74: a walking snowman's three in a row
// Raven swoop-dive state in Platform mode: shares the smooth SwoopAt path and dual-yaw fix with Blizzard.
struct BirdAct {
    uint8_t* elem = nullptr;
    Vec3 home{}, real{}, to{}, origPrev{}, origTarget{}, upFrom{}, lastPos{};
    float origSpeed = 0.f, origYaw = 0.f, yaw = 0.f, side = 1.f, groundY = 0.f;
    int phase = 0;   // 0 warn hover, 1 swoop dive, 2 climb return
    float t = 0.f, len = 1.5f;
    bool hit = false, hasGround = false;
};
struct BirdCue { Vec3 at; float left = 0.f; };   // brief overhead tell when a raven drops an icicle
std::vector<Zone> g_zones;
std::vector<Act> g_acts;
std::vector<Roll> g_rolls;
std::vector<Volley> g_volleys;
std::vector<BirdAct> g_birdActs;
std::vector<BirdCue> g_birdCues;
constexpr float kRollSpeed = 6.f, kRollRadius = 0.8f, kBall = 15.f;
constexpr float kBirdWarnSec = 0.78f, kBirdReturnSec = 0.9f, kBirdAimStop = 0.32f;
std::mutex g_mu;
std::atomic<bool> visible{};
std::vector<shooter::ZoneView> g_views;
unsigned g_seed = 0x2468ACE1u, g_logs = 0;

bool ReadV3(const uint8_t* p, Vec3& out) { return game::ReadF(p, out.x) && game::ReadF(p + 4, out.y) && game::ReadF(p + 8, out.z); }
void WriteV3(uint8_t* p, const Vec3& v) { game::WriteF(p, v.x); game::WriteF(p + 4, v.y); game::WriteF(p + 8, v.z); }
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
    if (g_zones.size() < 24) g_zones.push_back({ at, radius, 0.f, warn, life, kind, false, grow });
}
bool On() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    return c.creature_attacks != 0 && !shooter::Active() && !coop::Active() && core::ResolveCreatures(c, false).fights && game::InLevel();
}
// v74: nothing starts while he rides a moving platform or stands on something narrow: there is no room to answer it there.
bool Fair(const Vec3& feet, float dt) {
    static float wait = 0.f;
    static bool fair = true;
    wait -= dt;
    if (wait > 0.f) return fair;
    wait = 0.25f;
    if (ride::Active()) return fair = false;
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
    visible.store(!g_views.empty());
}

} // namespace

bool HasViews() { return visible.load(); }

void Leave() {
    RestoreAllBirds();
    g_zones.clear();
    g_acts.clear();
    g_rolls.clear();
    g_volleys.clear();
    Publish();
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
        if (!g_zones.empty() || !g_acts.empty() || !g_rolls.empty() || !g_volleys.empty() || !g_birdActs.empty() || !g_birdCues.empty()) Leave();
        return;
    }
    Vec3 feet{};
    if (paused || dtReal <= 0.0 || dtReal > 0.25 || !game::GetPos(feet)) return;
    const float dt = float(dtReal);
    const moves::SwingView swing = moves::Swing();
    const bool fair = Fair(feet, dt);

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
            if (z.age < z.warn) break;
            const float r = z.grow * (z.age - z.warn);
            if (!z.hit && std::fabs(hd - r) < 0.7f && up > -1.5f && up < 0.55f) {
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
        r.at.x += r.dx * kRollSpeed * dt;
        r.at.z += r.dz * kRollSpeed * dt;
        r.left -= kRollSpeed * dt;
        r.spin += dt;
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
            v.wait = 0.10f;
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
                b.len = std::clamp(shooter::enemy::DiveTime(d), 1.45f, 2.3f);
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
    const int attackers = core::ResolveCreatures(core::PluginMain::Instance().GetConfig(), false).attackers;
    int large = int(g_rolls.size() + g_volleys.size() + g_birdActs.size());
    for (const Zone& z : g_zones) large += z.kind == 0 || z.kind == 1 || z.kind == 4 || (z.kind == 2 && z.radius > 5.f);
    if (!creature_ai::Quiet()) {
        for (Act& a : g_acts) a.here = false;
        game::ForEachElement([&](const game::Element& e) {
            uint32_t tf = 0, id = 0;
            if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
            if (!game::ReadU32(e.type + game::kTypeFlags, tf) || !(tf & (1u << 28))) return true;
            game::ReadU32(e.type + game::kTypeId, id);
            id = brain::KindOf(id);   // Rosso's creatures as the game's own
            const Role role = shooter::enemy::RoleOf(id, e.behaviour == 12);
            const Vec3 at{ e.pos.x, e.pos.y + 0.6f, e.pos.z };
            Act* a = nullptr;
            for (Act& q : g_acts) if (q.elem == e.elem) a = &q;
            if (!a) {
                if (g_acts.size() < 96) g_acts.push_back({ e.elem, 3.f + 5.f * Chance(), at, false, true, Chance() < 0.5f });
                return true;
            }
            const bool room = Room(fair, large, attackers) && creature_ai::CanSpecial(e.elem);
            a->here = true;
            a->wait = std::max(0.f, a->wait - dt);
            const float hd = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.z - at.z) * (feet.z - at.z)), up = at.y - feet.y;
            const bool yeti = id >= 16 && id <= 19, walker = id == 6 || id == 7 || id == 368;
            if (role == Role::Brute && !yeti) {   // v74: the big troll and the bears set the ground under him alight
                if (room && a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 4.f && hd < 12.f && std::fabs(up) < 3.f) {
                    a->wait = 10.f + 4.f * Chance();
                    Add(feet, 1.8f, 1.2f, 5.2f, 1);
                    creature_ai::StartSpecial(e.elem, .42f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 1);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a large one sets the ground alight where he stands (%.0f m)", double(hd));
                }
            } else if (role == Role::Rusher) {
                if (room && a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 3.f && hd < 9.f && std::fabs(up) < 2.f) {
                    a->wait = 9.f + 4.f * Chance();
                    Add(at, 10.f, .42f, 3.f, 2, 6.f);
                    creature_ai::StartSpecial(e.elem, .52f);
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
                    for (const Zone& z : g_zones) lying += z.kind == 3;
                    if (lying < 8) Add(at, 0.75f, 0.f, 5.f, 3);
                }
            } else if (role == Role::Flyer) {
                bool diving = false;
                for (const BirdAct& b : g_birdActs) diving = diving || b.elem == e.elem;
                if (diving) return true;
                if (room && a->wait <= 0.f && hd < 6.f && up > 2.5f && up < 18.f) {
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 1.4f, 1.3f, 1.8f, 4);
                    creature_ai::StartSpecial(e.elem, 0.f);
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
                        creature_ai::StartSpecial(e.elem, 0.f);
                        ++large;
                        audio::music::ArmPitch(1.65f);
                        game::PlaySound("Goblin_Idle", &at, 0.85f);
                        audio::music::DisarmPitch();
                        if (++g_logs <= 20) Log("a raven prepares a swoop dive (%.0f m)", double(hd));
                    }
                }
            } else if (yeti && a->other) {   // v74: a yeti's turns: a snowball along the ground, then icicles
                if (room && a->wait <= 0.f && hd > 5.f && hd < 18.f && std::fabs(up) < 1.5f) {
                    a->wait = 8.f + 4.f * Chance();
                    a->other = false;
                    const float dx = (feet.x - at.x) / hd, dz = (feet.z - at.z) / hd;
                    creature_ai::StartSpecial(e.elem, 0.f);
                    g_rolls.push_back({ { e.pos.x + dx * 1.2f, e.pos.y, e.pos.z + dz * 1.2f }, dx, dz, 24.f, 0.f });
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
                        g_volleys.push_back({ e.elem, from, 3, 0.45f });
                        creature_ai::StartSpecial(e.elem, .75f);
                        ++large;
                        game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                        if (++g_logs <= 20) Log("a walking snowman throws three in a row (%.0f m)", double(hd));
                    }
                }
            } else if (role == Role::Thrower || yeti) {
                if (room && a->wait <= 0.f && hd > 4.f && hd < 16.f && std::fabs(up) < 5.f) {
                    a->other = true;
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 2.3f, 1.4f, 1.9f, 0);
                    creature_ai::StartSpecial(e.elem, 0.f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a %s calls icicles down where he stands (%.0f m)", yeti ? "yeti" : "snowman", double(hd));
                }
            } else if (role == Role::Leaper) {
                const bool air = creature_ai::Airborne(e.elem);
                if (fair && a->air && !air && hd < 8.f) { Add(at, 4.f, 0.f, 1.5f, 2, 6.f); game::PlaySound("Jumper_Action", &at, 0.6f); }
                a->air = air;
            }
            return true;
        });
        for (size_t i = 0; i < g_acts.size();) if (!g_acts[i].here) { g_acts[i] = g_acts.back(); g_acts.pop_back(); } else ++i;
    }
    Publish();
}

} // namespace scit::gameplay::hazards
