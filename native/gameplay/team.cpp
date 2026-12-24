// See team.hpp.
#include "gameplay/team.hpp"

#include "diagnostics/logger.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/team_math.hpp"

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace scit::gameplay::team {
namespace {

int g_logs = 0;
void Log(const char* fmt, ...) {
    if (++g_logs > 80) return;
    char b[200];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "team", "%s", b);
}
double Now() { return double(GetTickCount64()) / 1000.0; }

double g_protectUntil = 0.0, g_bounceAt = -10.0, g_farSince = -1.0, g_sparkleAt = 0.0, g_twinTouchAt = -10.0, g_backAt = -10.0;

float Dist(const game::Vec3& a, const game::Vec3& b) {
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return std::sqrt(x * x + y * y + z * z);
}
void Protect(double s) { g_protectUntil = std::fmax(g_protectUntil, Now() + s); }

void PlaceAt(const game::Vec3& at, float yaw) {
    game::Teleport(at);
    if (uint8_t* pl = game::Player()) {
        game::WriteF(pl + game::kPlayerYaw, yaw);
        game::WriteF(pl + game::kPlayerYawVel, 0.f);
    }
    analog::ResetCamera();
}

// The closed exit: where Santa has to stop.
bool ClosedExit(const game::Vec3& feet, game::Vec3& at, float& r) {
    if (!coop::TeamNow().exit_closed || !modes::NearestExit(feet, at, r)) return false;
    r += teamm::kGateMargin;
    return std::fabs(feet.y - at.y) < r + 3.f;
}

} // namespace

bool On() { return coop::Active() && coop::TeamNow().rules.team; }
bool Down() { return coop::TeamNow().me_down != 0; }
bool Protected() { return Now() < g_protectUntil; }
bool BubbleAllowed() { return On() && coop::TeamNow().rules.bubble != 0; }

bool Fell(const game::Vec3& safe, bool jump, const char* why) {
    if (!BubbleAllowed()) return false;
    const bool was = Down();
    if (!coop::Fell(safe)) return false;
    if (was) return true;
    g_farSince = -1.0;
    if (jump) game::Teleport({ safe.x, safe.y + 0.5f, safe.z });
    const game::Vec3 at{ safe.x, safe.y + 1.f, safe.z };
    game::PlaySound("Player_Hurt", &at, 0.8f);
    game::SpawnPresentSparkle(at, 1);
    Log(coop::TeamNow().rules.ice ? "%s: frozen at (%.1f %.1f %.1f)" : "%s: into a bubble at (%.1f %.1f %.1f)", why, double(safe.x), double(safe.y), double(safe.z));
    return true;
}

bool Frame(bool airborne) {
    if (!On()) return false;
    const ScTeam& t = coop::TeamNow();
    const double now = Now();
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return Down();

    // The twins glitter (one-shot effects, so only close by and not often).
    if (now - g_sparkleAt > 2.0) {
        g_sparkleAt = now;
        for (int i = 0; i < 3; ++i) {
            game::Vec3 at{};
            if ((t.twin_state[i] == 1 || t.twin_state[i] == 2) && coop::ElementPlace(t.twin[i], at) && Dist(at, feet) < 25.f)
                game::SpawnPresentSparkle({ at.x, at.y + 0.5f, at.z }, 2);
        }
    }

    if (Down()) {
        // Something solid in between, or far behind: straight there.
        const game::Vec3 to{ t.bubble.x, t.bubble.y, t.bubble.z };
        const float off = Dist(feet, to);
        if (off < 1.5f) g_farSince = -1.0;
        else if (g_farSince < 0.0) g_farSince = now;
        else if (now - g_farSince > 1.0 || off > 12.f) { game::Teleport(to); g_farSince = -1.0; }
        return true;
    }

    // Off the partner's head.
    game::Vec3 v{};
    const coop::View p = coop::Get();
    if (t.bounce && airborne && p.show && now - g_bounceAt > 0.3 && game::GetVelocity(v) &&
        teamm::OnHead(feet.x - p.x, feet.y - p.y, feet.z - p.z, v.y)) {
        g_bounceAt = now;
        const bool held = moves::JumpHeld();
        moves::EndForBounce();
        v.y = game::JumpForce() * (held ? teamm::kBounceHeld : teamm::kBounce);
        game::SetVelocity(v);
        game::AllowDoubleJumpAgain();
        game::PlaySound("Jumper_Action", &feet, 1.0f);
        game::SpawnPresentSparkle(feet, 1);
        coop::Bounced();
        Log("bounced off the partner's head%s", held ? " (held)" : "");
    }

    // Into the closed exit from above: back to the last solid ground. (From the side GateStep stops him at r;
    // well inside it, so a jump while waiting there does nothing.)
    game::Vec3 exit{}, safe{};
    float r = 0.f, yaw = 0.f;
    if (airborne && now - g_backAt > 1.0 && ClosedExit(feet, exit, r)) {
        const float ex = exit.x - feet.x, ez = exit.z - feet.z, l = std::sqrt(ex * ex + ez * ez);
        if (l < r - 0.4f && pit::LastSafe(safe, yaw)) {
            const float sx = exit.x - safe.x, sz = exit.z - safe.z;
            if (std::sqrt(sx * sx + sz * sz) > r) {
                g_backAt = now;
                PlaceAt({ safe.x, safe.y + 0.15f, safe.z }, yaw);
                pit::StartFade();
                Log("the exit waits for both: back to solid ground");
            }
        }
    }
    return false;
}

void BubbleStep(const game::Vec3& feet, float dt, float& dx, float& dy, float& dz) {
    const ScVec3 b = coop::TeamNow().bubble;
    teamm::Toward(b.x - feet.x, b.y - feet.y, b.z - feet.z, 20.f, dt, dx, dy, dz);
}

void GateStep(const game::Vec3& feet, float& dx, float& dz) {
    game::Vec3 at{};
    float r = 0.f;
    if (On() && ClosedExit(feet, at, r)) teamm::Gate(at.x - feet.x, at.z - feet.z, r, dx, dz);
}

bool HoldPickup(uint8_t* elem) {
    if (!On()) return false;
    const ScTeam& t = coop::TeamNow();
    if (t.me_down) return true;
    for (int i = 0; i < 3; ++i) {
        if (t.twin_state[i] != 1 || coop::ElementAt(t.twin[i]) != elem) continue;
        g_twinTouchAt = Now();
        return true;
    }
    return false;
}

void OnUnbubble(const game::Vec3& at, float yaw) {
    PlaceAt({ at.x, at.y + 0.2f, at.z }, yaw);
    Protect(1.5);
    game::PlaySound("Player_Respawn", &at, 0.8f);
    game::SpawnPresentSparkle(at, 2);
    Log("out of the bubble at (%.1f %.1f %.1f)", double(at.x), double(at.y), double(at.z));
}

void OnDie() {
    // As the game's pit does it (0x426ACA): the death timer starts, the rest (a life, the checkpoint) is its own.
    uint8_t* pl = game::Player();
    float death = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerDeath, death) || death >= 0.f) return;
    game::Vec3 feet{};
    if (game::GetPos(feet)) game::PlaySound("Player_Dying", &feet, 1.0f);
    const bool ok = game::WriteU32(pl + game::kPlayerDeath, 0x34000000u);
    Log("the game's own death started%s", ok ? "" : " (failed)");
}

void OnRespawn() {
    uint8_t* pl = game::Player();
    game::Vec3 at{};
    float yaw = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerRespawn, at.x) || !game::ReadF(pl + game::kPlayerRespawn + 4, at.y) ||
        !game::ReadF(pl + game::kPlayerRespawn + 8, at.z)) return;
    game::ReadF(pl + game::kPlayerRespawnYaw, yaw);
    PlaceAt(at, yaw);   // 4 m up, as the game's own respawn
    Protect(2.0);
    pit::StartFade();
    game::PlaySound("Player_Respawn", &at, 1.0f);
    Log("back to the checkpoint");
}

void OnBounced() {
    game::Vec3 feet{};
    if (game::GetPos(feet)) game::PlaySound("Jumper_Action", &feet, 0.7f);
}

View Get() {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=team / teamdown.
    static const int preview = [] {
        char buf[32]{};
        if (!GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf)) return 0;
        return strstr(buf, "teamdown") ? 2 : strstr(buf, "team") ? 1 : 0;
    }();
    View v;
    if (preview) {
        v.show = v.preview = true;
        v.partner = "Bob";
        v.left = 2;
        v.down = preview == 2;
        v.hold = preview == 2 ? 0.6f : 0.f;
        v.partner_down = preview == 1;
        v.exit_waits = v.twin_waits = preview == 1;
        v.twin[0].show = preview == 1;
        return v;
    }
    if (!On() || !game::InLevel() || game::Paused()) return v;
    const ScTeam& t = coop::TeamNow();
    if (!t.partner_here && !t.me_down) return v;
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return v;
    const coop::View p = coop::Get();
    const double now = Now();
    v.show = true;
    v.partner = p.name.empty() ? coop::PartnerName() : p.name;
    v.down = t.me_down != 0;
    v.partner_down = t.partner_down && p.show;
    v.me = feet;
    v.other = { p.x, p.y, p.z };
    v.left = t.rules.bubble == 1 ? t.left : 255;
    v.hold = t.hold;
    game::Vec3 at{};
    float r = 0.f;
    v.exit_waits = !v.down && t.exit_closed && modes::NearestExit(feet, at, r) && Dist(at, feet) < 14.f;
    for (int i = 0; i < 3; ++i) {
        if ((t.twin_state[i] != 1 && t.twin_state[i] != 2) || !coop::ElementPlace(t.twin[i], at) || Dist(at, feet) > 12.f) continue;
        v.twin[i] = { true, t.twin_state[i] == 2, at };
    }
    v.twin_waits = now - g_twinTouchAt < 1.5;
    return v;
}

} // namespace scit::gameplay::team
