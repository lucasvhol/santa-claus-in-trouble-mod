#pragma once
// Whole fights without the game: the creatures' own brain (gameplay/creature_brain.hpp) and the rules of shooter/guard.hpp
// against a player made of numbers. Used by TestFights, and by tools/fight_lab.cpp, which compiles in seconds, for tuning.
#include "gameplay/creature_brain.hpp"
#include "shooter/enemy_brain.hpp"
#include "shooter/guard.hpp"
#include "shooter/shooter_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

// v20: a creature in a made-up level, moved the way the game does it (0x42F910 and the waypoint picker at 0x433C3D).
struct SimFoe {
    scit::gameplay::brain::Body b;
    scit::gameplay::brain::V pos, prev, target, way[2];
    float speed = 0.f, walk = 1.9f;
    int warns = 0, lunges = 0, signs = 0, charges = 0, walls = 0;
    float warnedAt = -1.f, signAt = -1.f, own = 0.f;
    scit::gameplay::brain::St last = scit::gameplay::brain::St::Patrol;
    void GameStep(float dt) {
        namespace br = scit::gameplay::brain;
        const float dx = target.x - prev.x, dy = target.y - prev.y, dz = target.z - prev.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
        const float ex = target.x - pos.x, ey = target.y - pos.y, ez = target.z - pos.z, left = std::sqrt(ex * ex + ey * ey + ez * ez);
        if (l > 0.f) {
            if (speed * dt > left) pos = target;
            else pos = { pos.x + dx / l * speed * dt, pos.y + dy / l * speed * dt, pos.z + dz / l * speed * dt };
        }
        if (pos.x == target.x && pos.y == target.y && pos.z == target.z) {   // found by its exact place, as in the game
            const int at = pos.x == way[0].x && pos.z == way[0].z ? 0 : pos.x == way[1].x && pos.z == way[1].z ? 1 : -1;
            prev = pos;
            target = way[(at + 1) % 2];
            speed = walk;
        }
    }
};
// v115: whole fights, three trolls against one who plays as the log of 2026-12-23 shows him: he hops, backs off and goes
// from side to side, hits with 7 of 10 shots, nearly half of those in the head, and dashes now and then. What is counted is
// what counts: how often he is hit. SCIT_DUEL=1 prints the table.
struct Fight3 { double touches = 0, balls = 0, damage = 0, seconds = 0, deaths = 0, strikes = 0, charges = 0, chargeTouches = 0, windups = 0;
    float soonRun = 99.f, soonHit = 99.f, fastest = 0.f, heard = 99.f;   // v118: s from the first sign to the moment it is there, the shortest there was; m/s; s from the last sound
    int there = 0, together = 0; };                                     // how often one was there, and how often with another
// `before`: 0 as it is, 1 without the landing (v115), 2 as v114, 3 as v117 (none of "the raven's measure").
// `style`: 0 he backs off, 1 he stands his ground, 2 (v118) as 0, and he answers every sign that leaves him the time: he sees
// one `kSees` s after it began, and dashes aside when it is nearly there. That is what "fair" means here: he who looks, lives.
struct Kind3 { scit::shooter::enemy::Role role; uint32_t id; float reach, walk; const char* name = ""; };
// v119: with the sizes and speeds they have in the game (elements.txt; the touch as the log of the played levels has it).
static const Kind3 kReal[6] = {
    { scit::shooter::enemy::Role::Rusher, 366, 1.9f, 1.9f, "troll" }, { scit::shooter::enemy::Role::Leaper, 20, 1.6f, 1.2f, "little yeti" }, { scit::shooter::enemy::Role::Leaper, 11, 1.9f, 1.9f, "penguin" },
    { scit::shooter::enemy::Role::Brute, 400, 1.9f, 6.0f, "bear" }, { scit::shooter::enemy::Role::Roller, 1, 1.6f, 1.2f, "hedgehog" }, { scit::shooter::enemy::Role::Thrower, 368, 1.9f, 2.5f, "snowman" } };
static Fight3 FightThree(int level, int style, int before, int fights, Kind3 kind = { scit::shooter::enemy::Role::Rusher, 366, 1.9f, 1.9f }, scit::shooter::math::Gun gun = scit::shooter::math::Gun::Pistol, int count = 3, int chapter = 1, float tough = 1.f) {
    namespace br = scit::gameplay::brain;
    namespace gd = scit::shooter::guard;
    namespace en = scit::shooter::enemy;
    namespace sm = scit::shooter::math;
    static constexpr int kQuick[4] = { 0, 1, 2, 2 };
    static constexpr float kFast[4] = { 0.85f, 1.f, 1.15f, 1.3f }, kLead[4] = { 0.f, 0.5f, 0.85f, 1.f };
    const float dt = 1.f / 60.f, reach = kind.reach, run = 6.f;
    const auto& def = sm::Def(gun);
    const auto role = kind.role;
    const auto way = [](br::V p, br::V d, float len, float& dist) { dist = p.y; return d.y < -0.9f && std::fabs(p.z) <= 1.5f && p.x > -20.f && p.x < 60.f && dist >= 0.f && dist <= len ? 1 : 0; };
    sm::Rng rng{ 77u };
    const auto roll = [&] { return std::clamp(float(rng.Next()), 0.f, 1.f); };
    Fight3 all;
    constexpr float kSees = 0.36f;
    struct Foe : SimFoe { gd::Temper temper; int hp = 0; float pushed = -9.f, second = -1.f; bool down = false; float signAt = -9.f; bool tried = false; float soundAt = -9.f; bool been = false; br::V was{}; };
    struct Ball { sm::V3 pos, vel; float age = 0.f; int cost = 16; bool red = false, tried = false; };
    unsigned thrown = 0;                 // v120
    for (int n = 0; n < fights; ++n) {
        Foe foe[3];
        for (int i = 0; i < 3; ++i) {
            Foe& f = foe[i];
            f.way[0] = { -4.f - 5.f * float(i), 0.f, 0.f }; f.way[1] = { -5.f * float(i), 0.f, 0.f };
            f.pos = { f.way[0].x + 4.f * roll(), 0.f, 0.f }; f.prev = f.way[0]; f.target = f.way[1]; f.walk = f.speed = kind.walk * (1.f + 0.125f * float(kQuick[level]));
            f.b.combo = br::ComboOf(kind.id); f.b.side = i % 2 ? 1.f : -1.f;
            f.hp = int(float(en::HealthAt(role, chapter, level)) * tough + 0.5f);   // v125 tough: for two (duo_math.hpp)
            f.down = i >= count;
        }
        std::vector<Ball> balls;
        br::V me{ 20.f, 0.f, 0.f };
        br::V vel{}, smooth{};
        float air = roll() * 1.37f, shot = 0.5f, dash = -1.f, dashRest = 0.f, safe = 0.f, protect = 0.f, health = 100.f, t = 0.f, back = 0.f, gap = 0.f;
        br::V dashWay{};
        int active = 0;
        gd::Arrivals arrive;
        const Foe* lastFoe = nullptr;
        float lastThere = -9.f;
        gd::Turns turns;
        for (; t < 40.f; t += dt) {
            arrive.Step(dt); turns.Step(dt);
            Foe* nearest = nullptr;
            float d = 1e9f;
            for (Foe& f : foe) if (!f.down && br::HDist(f.pos, me) < d) { d = br::HDist(f.pos, me); nearest = &f; }
            if (!nearest) break;
            // His way: nearer until 9 m, away from 6 m on (style 1: he stands his ground and only goes from side to side).
            const br::V was = me;
            const float fwd = style == 1 ? (d > 7.f ? -1.f : 0.f) : d > 9.f ? -1.f : d < 6.f ? 1.f : 0.f;
            const float side = std::sin(t * 2.6f + float(n));
            sm::V2 w{ fwd, side * 0.8f };
            if (const float l = sm::Len(w); l > 1.f) { w.x /= l; w.z /= l; }
            const bool ground = std::fmod(air, 1.5f) > 1.37f;
            const float speed = run * 1.35f * (ground && fwd > 0.f ? sm::kBack : 1.f);
            if (back > 0.f) { back -= dt; me.x += 7.2f * dt; }
            else if (dash >= 0.f) { me.x += dashWay.x * run * 3.1f * dt; me.z += dashWay.z * run * 3.1f * dt; if ((dash += dt) > 0.18f) dash = -1.f; }
            else { me.x += w.x * speed * dt; me.z += w.z * speed * dt; }
            me.x = std::clamp(me.x, -18.f, 32.f); me.z = std::clamp(me.z, -1.2f, 1.2f);
            vel = { (me.x - was.x) / dt, 0.f, (me.z - was.z) / dt };
            smooth.x += (vel.x - smooth.x) * dt * 8.f; smooth.z += (vel.z - smooth.z) * dt * 8.f;
            air += dt; dashRest -= dt; safe -= dt; protect -= dt; gap -= dt;
            const float u = std::fmod(air, 1.5f), high = u < 1.37f ? 6.3f * u - 4.6f * u * u : 0.f;
            int angry = 0;
            for (const Foe& f : foe) angry += !f.down && f.temper.Angry() && f.b.engaged;
            for (Foe& f : foe) {
                if (f.down) continue;
                f.b.pos = f.pos;
                const float at = br::HDist(f.pos, me);
                f.temper.Step(role, level, at, br::SegDist(me, f.way[0], f.way[1]), 0.f, f.b.los, dt);
                br::Rules r;
                r.fierce = true; r.toss = r.jump = true; r.rush = kQuick[level]; r.noise = 2; r.pace = br::PaceOf(kQuick[level]);
                en::Rules(r, run, level); en::Squad(r, level); en::RoleRules(role, r); en::Approach(role, r, f.b.stuck > 1.2f);
                r.tossFrom = 32.f;
                if (f.temper.fire > 0.f) { r.roused = true; r.sight += 70.f; r.roam += 45.f; r.tossFrom += 25.f; }
                gd::Apply(role, r, level, f.temper, f.b.stuck > 1.2f, before ? 0u : kind.id);
                if (!before && role == en::Role::Brute && !f.b.token) { int big = 0; for (const Foe& o : foe) big += &o != &f && !o.down && o.b.token; r.waits = big >= gd::kBigAtOnce[level]; }
                r.vel = smooth;
                r.air = high > 0.f ? 1.37f - u : 0.f; r.high = high; r.up = high > 0.f ? 6.3f - 9.2f * u : 0.f;
                if (before) {                    // as it was before v118
                    const br::Rules old;
                    r.windup = old.windup; r.follow = old.follow; r.chargeWarn = role == en::Role::Brute ? .84f : old.chargeWarn;
                    r.least = r.top = r.rushRest = r.extraToss = r.runUp = r.holds = 0.f; r.timed = gd::kTimed[level] && before == 3;
                    r.press = gd::kPress[level] * (role == en::Role::Brute ? 0.5f : 1.f); r.lead = gd::kLead[level] * (role == en::Role::Brute ? gd::kBigLead : 1.f); r.chargeMin = old.chargeMin;
                    if (role == en::Role::Rusher) r.rushFrom = 14.f;
                    r.stride = r.weave = 0.f;
                    if (role == en::Role::Leaper && f.temper.Angry()) { static constexpr float kWas[4] = { 0.f, 6.f, 8.5f, 11.f }; r.rushFrom = kWas[level]; r.rushTurn = 0.8f; }
                } else { arrive.Tell(&f, r, level); r.hush = !turns.May() || !arrive.Free(&f, gd::BallIn(at, level), gd::kApart[level]); }
                if (before == 2) { r.lead = r.press = 0.f; r.fix = br::kFixTime; }
                if (angry && !f.temper.Angry() && r.attackers > 1) --r.attackers;
                r.deferAttack = gap > 0.f;
                br::Probe(f.b, me, r, way);
                const br::St st = f.b.st;
                const br::Out o = br::Tick(f.b, r, me, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                const bool strikes = f.b.st == br::St::Lunge || f.b.st == br::St::Charge;
                if (st != f.b.st && (f.b.st == br::St::Windup || f.b.st == br::St::Throw)) gap = level >= 2 ? 0.15f : 0.21f;
                if (st != f.b.st && f.b.st == br::St::Throw && !before) turns.Take(level);
                if (st != f.b.st && f.b.st == br::St::Windup) { f.signAt = t; f.tried = f.been = false; f.soundAt = -9.f; }
                if (o.cue == br::Cue::Strike) f.soundAt = t;
                if (strikes && !before) {                // v118: what the player has to go by, as it really comes out
                    const bool run_ = f.b.st == br::St::Charge;
                    if (run_ && st == br::St::Charge) all.fastest = std::max(all.fastest, br::HDist(f.b.pos, f.was) / dt);
                    if (!f.been && br::HDist(f.b.pos, me) < reach + 0.05f) {
                        f.been = true;
                        ++all.there;
                        (run_ ? all.soonRun : all.soonHit) = std::min(run_ ? all.soonRun : all.soonHit, t - f.signAt);
                        if (run_ && f.soundAt > 0.f) all.heard = std::min(all.heard, t - f.soundAt);
                        if (lastFoe && lastFoe != &f && t - lastThere < 0.6f * gd::kApart[level]) ++all.together;
                        lastFoe = &f; lastThere = t;
                    }
                }
                f.was = f.b.pos;
                if (f.b.st == br::St::Windup) arrive.Add(&f, gd::ThereIn(f.b, r, at, reach, f.walk));
                else if (st != f.b.st && f.b.st != br::St::Lunge && f.b.st != br::St::Charge) arrive.Drop(&f);
                if (o.place) f.pos = o.at;
                if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                else if (o.drive) { f.prev = f.b.pos; f.target = o.target; f.speed = o.speed; }
                all.strikes += strikes && st != f.b.st; all.charges += f.b.st == br::St::Charge && st != f.b.st; all.windups += f.b.st == br::St::Windup && st != f.b.st;
                if (o.toss && role == en::Role::Rusher && before < 2 && roll() < gd::kSecondBall[level]) f.second = gd::kSecondAfter;
                const bool again = f.second > 0.f && (f.second -= dt) <= 0.f;
                if (o.toss || again) {
                    const bool fan = !before && role == en::Role::Thrower && at < gd::NearOf(role, level) + 1.f;
                    const float flat = std::max(0.5f, at), v = before ? 1.f * gd::BallSpeed((fan ? 13.f : 15.f) * kFast[level], flat, level) : gd::FlySpeed(gd::BallSpeed((fan ? 13.f : 15.f) * kFast[level], flat, level), flat, level), t0 = flat / v;
                    const sm::V3 from{ f.pos.x, 1.1f, f.pos.z }, to{ me.x + vel.x * t0 * kLead[level], high + 0.9f, me.z + vel.z * t0 * kLead[level] };
                    const float dx = to.x - from.x, dz = to.z - from.z, l = std::max(0.5f, std::hypot(dx, dz)), tt = l / v;
                    for (int k = fan ? -1 : 0; k <= (fan ? 1 : 0); ++k) {
                        const float c = std::cos(float(k) * 0.227f), sn = std::sin(float(k) * 0.227f);
                        balls.push_back({ from, { (dx * c - dz * sn) / l * v, (to.y - from.y) / tt + 1.5f * tt, (dx * sn + dz * c) / l * v }, 0.f,
                            before ? (fan ? 12 : role == en::Role::Brute ? 30 : role == en::Role::Leaper ? 14 : 16)
                                   : fan ? gd::kBallFan : role == en::Role::Brute ? gd::kBallBig : role == en::Role::Leaper ? gd::kBallSmall : gd::kBall });
                        if (!before && k <= (fan ? -1 : 0)) {
                            balls.back().red = role == en::Role::Brute || (!fan && gd::RedBall(level, ++thrown));
                            if (!again) arrive.Add(reinterpret_cast<const void*>(uintptr_t(1 + (thrown & 63u))), tt);
                        }
                    }
                }
                f.GameStep(dt);
                // He sees a strike coming and dashes out of it, one time in three.
                if (style == 2 && (f.b.st == br::St::Windup || strikes) && dash < 0.f && t - f.signAt > kSees && !f.tried) {
                    const float run_ = f.b.charging || f.b.st == br::St::Charge ? std::max(0.f, br::HDist(f.pos, me) - reach) / (f.b.rushing ? r.Rush(f.walk) : r.Charge(f.walk)) : 0.05f;
                    const float left = run_ + (f.b.st == br::St::Windup ? std::max(0.f, (f.b.warn > 0.f ? f.b.warn : r.StrikeTime(f.b.charging, f.b.strikes)) - f.b.t) / r.pace : 0.f);
                    if (left < 0.14f && dashRest > 0.f) {     // his dash is not back yet: a parry, two of three
                        f.tried = true;
                        if (at < reach + 2.2f && roll() < 0.65f) { br::Stagger(f.b, me, br::kParryStagger, 0.8f, active); arrive.Drop(&f); f.GameStep(dt); continue; }
                    } else if (left < 0.14f) { f.tried = true; dash = 0.f; dashRest = 0.9f; safe = 0.2f; dashWay = { 0.8f, 0.f, me.z > 0.f ? -0.6f : 0.6f }; }
                } else if (style != 2 && (f.b.st == br::St::Windup || strikes) && st != f.b.st && at < 5.f && dashRest <= 0.f && roll() < 0.35f) { dash = 0.f; dashRest = 1.f; safe = 0.2f; dashWay = { 0.8f, 0.f, me.z > 0.f ? -0.6f : 0.6f }; }
                if (strikes && protect <= 0.f && safe <= 0.f && std::hypot(br::HDist(f.pos, me), high) < reach) {
                    ++all.touches; all.chargeTouches += f.b.st == br::St::Charge;
                    const int cost = en::TouchAt((before ? en::Of(role).touch : gd::kTouch[int(role)]) + (f.b.st == br::St::Charge ? gd::kRunDown : 0), level);
                    all.damage += cost; health -= float(cost); protect = sm::kProtect; back = 0.3f;
                    br::Set(f.b, br::St::Recover, active); f.b.t = -0.5f;
                }
            }
            for (size_t i = 0; i < balls.size();) {
                Ball& b = balls[i];
                b.vel.y -= 3.f * dt; b.age += dt;
                b.pos = sm::Add(b.pos, sm::Mul(b.vel, dt));
                bool gone = b.age > 5.f || b.pos.y < 0.f;
                if (style == 2 && !before && !b.tried) {   // v120: heard half a second before it is there: he parries a blue one, two of three, and dashes out of a red one's way
                    const gd::Pass on = gd::Passing({ b.pos.x - me.x, 0.f, b.pos.z - me.z }, { b.vel.x - vel.x, 0.f, b.vel.z - vel.z });
                    if (on.miss < gd::kBallNear && on.in < gd::kBallHeard - 0.3f) {
                        b.tried = true;
                        if (!b.red) gone = roll() < 0.65f;
                        else if (dash < 0.f && dashRest <= 0.f) { dash = 0.f; dashRest = 0.9f; safe = 0.2f; dashWay = { 0.f, 0.f, me.z > 0.f ? -1.f : 1.f }; }
                    }
                }
                for (float h : { 0.45f, 1.2f }) if (!gone && sm::Len(sm::Sub(b.pos, { me.x, high + h, me.z })) < 0.64f + 0.12f) {
                    gone = true;
                    if (protect <= 0.f && safe <= 0.f) { ++all.balls; const int cost = en::TouchAt(b.cost, level); all.damage += cost; health -= float(cost); protect = sm::kProtect; }
                }
                if (gone) { b = balls.back(); balls.pop_back(); } else ++i;
            }
            if ((shot -= dt) <= 0.f) {
                shot = gun == sm::Gun::Pistol ? 0.38f : def.interval * 1.15f;
                const float at = br::HDist(nearest->pos, me);
                if (nearest->temper.ShotAt(role, level, at)) nearest->b.tossWait = std::min(nearest->b.engaged ? nearest->b.tossWait : 99.f, gd::kReact[level] * br::PaceOf(kQuick[level]));
                if (roll() < 0.7f) {
                    const bool head = roll() < 0.45f;
                    const bool rolled = role == en::Role::Roller && (nearest->b.st == br::St::Charge || (!before && nearest->b.st == br::St::Windup && nearest->b.charging));
                    const int hurt = en::Dealt(sm::AtRange(def, at), { gun, false, false }, { role, head, role == en::Role::Thrower && nearest->speed > 0.05f, rolled, false, false, at }) * (def.pellets > 1 ? std::max(1, int(float(def.pellets) * std::clamp(1.2f - at / 14.f, 0.1f, 0.9f))) : 1);
                    nearest->hp -= hurt;
                    if (nearest->hp <= 0) { nearest->down = true; if (nearest->b.token) --active; health = std::min(100.f, health + float(en::RecoveryFor(role, level, int(health), at))); }
                    else if (br::Engage(nearest->b, nearest->prev, nearest->target, nearest->speed)) {
                        nearest->b.pos = nearest->pos;
                        if (head && gun == sm::Gun::Pistol && (before == 2 ? t - nearest->pushed > 1.f : gd::HeadStuns(level, br::Danger(nearest->b), double(t - nearest->pushed)))) { nearest->pushed = t; br::Stagger(nearest->b, me, before == 2 ? 0.6f : gd::kStun[level], 1.8f, active); }
                        else if (roll() < en::Of(role).pain * float(hurt) / 25.f && !(br::Danger(nearest->b))) br::TakeHit(nearest->b, true, me, active);
                    }
                }
            }
            if (health <= 0.f) { ++all.deaths; break; }
        }
        all.seconds += t;
    }
    const double k = 1.0 / double(fights);
    all.touches *= k; all.balls *= k; all.damage *= k; all.seconds *= k; all.deaths *= k; all.strikes *= k; all.charges *= k; all.chargeTouches *= k; all.windups *= k;
    return all;
}
static void FightTable(int fights) {   // each kind and level on a thread of its own: they share nothing
    namespace en = scit::shooter::enemy;
    namespace sm = scit::shooter::math;
    const auto& kKinds = kReal;
    std::string line[6][4];
    std::vector<std::thread> work;
    for (int i = 0; i < 6; ++i)
        for (int half = 0; half < 2; ++half)
            work.emplace_back([&, i, half] {
                const Kind3& k = kKinds[i];
                const bool big = k.role == en::Role::Brute;
                const sm::Gun gun = big ? sm::Gun::Rifle : k.role == en::Role::Roller || k.role == en::Role::Thrower ? sm::Gun::Smg : sm::Gun::Pistol;
                for (int level = half * 2; level < half * 2 + 2; ++level) {
                    Fight3 f[2][3];
                    for (int old = 0; old < 2; ++old) for (int style = 0; style < 3; ++style) f[old][style] = FightThree(level, style, old ? 3 : 0, fights, k, gun, big ? 2 : 3, big ? 3 : 1);
                    char b[300];
                    std::snprintf(b, sizeof b, "  %d %-11s level %d | backs off %3.0f -> %3.0f damage, dies %2.0f -> %2.0f %%, touched %.2f -> %.2f, balls %.2f -> %.2f | stands %3.0f -> %3.0f, dies %2.0f -> %2.0f %% | WATCHES %3.0f -> %3.0f, dies %2.0f -> %2.0f %%, touched %.2f -> %.2f | %.1f -> %.1f s",
                        big ? 2 : 3, k.name, level, f[1][0].damage, f[0][0].damage, f[1][0].deaths * 100, f[0][0].deaths * 100, f[1][0].touches, f[0][0].touches, f[1][0].balls, f[0][0].balls,
                        f[1][1].damage, f[0][1].damage, f[1][1].deaths * 100, f[0][1].deaths * 100, f[1][2].damage, f[0][2].damage, f[1][2].deaths * 100, f[0][2].deaths * 100, f[1][2].touches, f[0][2].touches, f[1][0].seconds, f[0][0].seconds);
                    line[i][level] = b;
                }
            });
    for (auto& w : work) w.join();
    if (std::getenv("SCIT_WHY"))
        for (const Kind3& k : kKinds)
            for (int level = 0; level < 4; ++level) {
                const Fight3 f = FightThree(level, 1, 0, fights, k, k.role == en::Role::Brute ? sm::Gun::Rifle : sm::Gun::Pistol, 3, 1);
                std::printf("  the measure, %-11s level %d: from its first sign %.2f s for a run, %.2f s for a strike; at most %.1f m/s; heard %.2f s before; %d were there, %d together\n", k.name, level, f.soonRun, f.soonHit, f.fastest, f.heard, f.there, f.together);
            }
    if (std::getenv("SCIT_WHY"))
        for (int level = 1; level < 4; ++level)
            for (const int old : { 3, 0 }) { const Fight3 f = FightThree(level, 0, old, fights, kKinds[0], sm::Gun::Pistol); std::printf("  why, trolls level %d %s: %.2f wound up, %.2f charges (%.2f met him), %.2f strikes from close by (%.2f met him)\n", level, old ? "v117" : "now ", f.windups, f.charges, f.chargeTouches, f.strikes - f.charges, f.touches - f.chargeTouches); }
    for (const auto& kind : line) for (const auto& l : kind) std::puts(l.c_str());
}
// v125: a fight for two against the same one alone. The creatures divide themselves, so each of the two has half of them on him, and those can take more.
// How long it lasts, how much each is hurt (over the two ways to play that show it: he backs off, he stands), as a share of alone.
struct Duo2 { double time = 0, hurt = 0; };
static Duo2 FightForTwo(int level, float tough, int fights) {
    namespace en = scit::shooter::enemy;
    namespace sm = scit::shooter::math;
    double t1 = 0, t2 = 0, d1 = 0, d2 = 0;
    for (const Kind3& k : kReal) for (int style = 0; style < 2; ++style) {
        const bool big = k.role == en::Role::Brute;
        const sm::Gun gun = big ? sm::Gun::Rifle : k.role == en::Role::Roller || k.role == en::Role::Thrower ? sm::Gun::Smg : sm::Gun::Pistol;
        const Fight3 one = FightThree(level, style, 0, fights, k, gun, 2, big ? 3 : 1), two = FightThree(level, style, 0, fights, k, gun, 1, big ? 3 : 1, tough);
        t1 += one.seconds; t2 += two.seconds; d1 += one.damage; d2 += two.damage;
    }
    return { t2 / t1, d1 > 0.0 ? d2 / d1 : 1.0 };
}
