#pragma once
// v54 Blizzard, the first-person shooter mode: its rules as plain functions (no game access, unit-tested).
//
// Directions as the game has them: y is up, a yaw in degrees with forward = (sin yaw, 0, cos yaw) and
// right = (cos yaw, 0, -sin yaw); turning right raises the yaw. A positive pitch looks up.
//
// Movement is the arena shooters' own: on the ground friction and a quick acceleration to the run speed; in the air
// only a small part of the wished speed counts, which is what lets a turning jump keep and build speed (strafe jumping).
// Speeds are shares of Santa's own run, so the game's levels keep their proportions.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::shooter::math {

constexpr float kDeg = 0.017453292f;

// Interpolate the same radial floor samples as the hazard decal. A missing
// endpoint means the wedge ends at a ledge and cannot carry an effect.
inline bool FloorOffset(const float (&ground)[24], float angle, float radius, float& height) {
    const float turn = angle / (360.f*kDeg);
    const float sector = (turn-std::floor(turn))*24.f;
    const int j = std::min(23,int(sector));
    const float a = ground[j], b = ground[(j+1)%24];
    if (a >= 90.f || b >= 90.f) return false;
    height = radius * (a + (b-a)*(sector-j));
    return true;
}

struct V2 { float x = 0.f, z = 0.f; };
struct V3 { float x = 0.f, y = 0.f, z = 0.f; };
inline float Len(V2 v) { return std::sqrt(v.x * v.x + v.z * v.z); }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Sub(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 Add(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 Mul(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
inline V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline float Len(V3 v) { return std::sqrt(Dot(v, v)); }
inline V3 Unit(V3 v) { const float l = Len(v); return l > 1e-6f ? Mul(v, 1.f / l) : V3{ 0.f, 0.f, 1.f }; }

// ---- the view -----------------------------------------------------------------------------------------
constexpr float kPitchLimit = 85.f;          // degrees up and down
constexpr float kMouseDegrees = 0.06f;       // per mouse count at sensitivity 1
constexpr float kStickDegrees = 200.f;       // per second at full tilt
constexpr float kEyeHeight = 1.42f;          // above his feet (he is about 1.65 m with the hat)
constexpr float kViewFov = 140.f;            // the game's camera number: twice the vertical angle, so 70 degrees up to down

struct View { float yaw = 0.f, pitch = 0.f; };
inline float WrapDeg(float a) {
    while (a > 180.f) a -= 360.f;
    while (a < -180.f) a += 360.f;
    return a;
}
// dx: to the right, dy: down (as the mouse reports it), in degrees already.
inline void Turn(View& v, float dx, float dy) {
    v.yaw = WrapDeg(v.yaw + dx);
    v.pitch = std::clamp(v.pitch - dy, -kPitchLimit, kPitchLimit);
}
inline V3 Ahead(const View& v) {
    const float cp = std::cos(v.pitch * kDeg);
    return { std::sin(v.yaw * kDeg) * cp, std::sin(v.pitch * kDeg), std::cos(v.yaw * kDeg) * cp };
}
inline V3 Right(const View& v) { return { std::cos(v.yaw * kDeg), 0.f, -std::sin(v.yaw * kDeg) }; }
inline V3 Up(const View& v) { return Cross(Ahead(v), Right(v)); }

// ---- movement -----------------------------------------------------------------------------------------
struct Tune {
    float run = 1.35f;        // x Santa's run: the speed on the ground
    float accel = 10.f;       // how fast it is reached (1 / s)
    float friction = 6.f;
    float stop = 0.31f;       // x run: below this the friction works as if he went this fast, so he stands at once
    float airWish = 0.094f;   // x run: the part of the wished speed that counts in the air
    float airAccel = 10.f;
    float airSteer = 3.f;     // v58: steering in the air (1 / s): up to a run's speed, and never a gain beyond what he has
    float most = 2.6f;        // x run: no faster than this, however long the hops
};

// The way he wants to go on the ground plane: fwd and side in -1 .. 1, at most 1 long.
inline V2 Wish(float yaw, float fwd, float side) {
    const float s = std::sin(yaw * kDeg), c = std::cos(yaw * kDeg);
    V2 w{ s * fwd + c * side, c * fwd - s * side };
    const float l = Len(w);
    if (l > 1.f) { w.x /= l; w.z /= l; }
    return w;
}

// v114: on the ground he backs away a little slower than he runs. Shooting while he backs off is still possible, but
// what comes at him gains on him; turning round and running, a dash or a jump gets him away.
constexpr float kBack = 0.85f;
inline V2 Backing(V2 wish, float yaw) {
    const float ahead = wish.x * std::sin(yaw * kDeg) + wish.z * std::cos(yaw * kDeg), l = Len(wish);
    if (ahead >= 0.f || l < 1e-4f) return wish;
    const float k = 1.f - (1.f - kBack) * (-ahead / l);
    return { wish.x * k, wish.z * k };
}

inline void Friction(V2& v, float run, const Tune& t, float dt) {
    const float speed = Len(v);
    if (speed < 0.02f) { v = {}; return; }
    const float control = std::max(speed, t.stop * run);
    const float left = std::max(0.f, speed - control * t.friction * dt);
    v.x *= left / speed;
    v.z *= left / speed;
}

// Adds speed along `wish` until `cap` is reached in that direction; what he has across it stays.
inline void Accelerate(V2& v, V2 wish, float wishSpeed, float cap, float accel, float dt) {
    const float wl = Len(wish);
    if (wl < 1e-4f) return;
    const float ux = wish.x / wl, uz = wish.z / wl;
    const float add = std::min(cap, wishSpeed) - (v.x * ux + v.z * uz);
    if (add <= 0.f) return;
    const float by = std::min(add, accel * wishSpeed * dt);
    v.x += ux * by;
    v.z += uz * by;
}

// One physics step of his speed over the ground. `hop`: the jump is held, so a landing costs no speed.
inline void Step(V2& v, V2 wish, bool grounded, bool hop, float run, const Tune& t, float dt) {
    const float top = t.run * run, wl = std::min(1.f, Len(wish));
    if (grounded && !hop) {
        Friction(v, top, t, dt);
        Accelerate(v, wish, top * wl, top * wl, t.accel, dt);
    } else {
        // Two things at once, as in the later arena shooters. The old rule: a small push that, with a turn, builds speed.
        // And steering: the levels are platforms over nothing, so a jump must be aimed and corrected in the air. It takes
        // him up to a run's speed from a standing jump, turns and brakes him, and never makes him faster than he is.
        const float had = Len(v);
        Accelerate(v, wish, top * wl, t.airWish * top, t.airAccel, dt);
        const float gained = Len(v);
        Accelerate(v, wish, top * wl, top * wl, t.airSteer, dt);
        const float now = Len(v), cap = std::max({ had, gained, std::min(top * wl, std::max(now, had)) });
        if (now > cap && now > 1e-5f) { v.x *= cap / now; v.z *= cap / now; }
    }
    const float speed = Len(v), most = t.most * run;
    if (speed > most) { v.x *= most / speed; v.z *= most / speed; }
}

// After the move: a wall took part of the way, so the speed is what he really did. Only when something did stand in
// the way (v58): a step, a slope or a platform that carries him also change the way made, and none of them is a wall.
inline void Clip(V2& v, V2 meant, V2 done, float dt, bool blocked = true) {
    const float m = Len(meant), d = Len(done);
    if (!blocked || dt <= 0.f || m < 1e-5f || d >= m - 1e-4f) return;
    v = { done.x / dt, done.z / dt };
}
// What a moving platform added to a step (m/s): the way made beyond the way meant. Nonsense (a respawn) is nothing.
inline V2 Carry(V2 meant, V2 done, float dt) {
    if (dt <= 0.f) return {};
    const V2 c{ (done.x - meant.x) / dt, (done.z - meant.z) / dt };
    return Len(c) > 30.f ? V2{} : c;
}

// ---- weapons ------------------------------------------------------------------------------------------
enum class Gun : int { Sack, Pistol, Smg, Rifle, Shotgun, Icicle, Bauble, Star, Count };
enum class Ammo : int { None, Pellets, Shells, Icicles, Baubles, Stars, Count };

struct GunDef {
    const char* name;
    Ammo ammo;
    int perShot;          // ammo a shot costs
    float interval;       // s between shots
    bool automatic;       // goes on while the button is held
    int pellets;          // lines per shot
    float spread;         // degrees, half the cone
    int damage;           // per line
    float range;          // m
    float kick;           // degrees the view jumps up
    bool flies;           // a thing that flies (a bauble, a star), not a line
    bool through;         // goes on through creatures
    float blast;          // m, where it bursts
    // v66: a line loses strength on its way: all of it up to `fullTo` m, then evenly less down to the share `least`
    // at the end of its range. (Shooting from where nothing can answer was the easy way through every level.)
    // v78: `least` above 1 is a line that gains on its way (the icicle); `endAt` is where the change is complete
    // (0: at the end of its range).
    float fullTo = 1e9f, least = 1.f, endAt = 0.f;
};
// v61: each has its own job. The pistol is exact and slow and never runs dry; the SMG sprays and is for close work; the
// rifle is the one for the middle distance and eats two pellets a shot; the shotgun is the strongest thing there is at
// arm's length and nothing beyond a room; the icicle is one line through everything in a row; the last two burst.
constexpr GunDef kGuns[int(Gun::Count)] = {
    { "Candy Knife",     Ammo::None,    0, 0.52f, true,  1, 0.f,  82,  2.6f, 0.f,  false, true,  0.f },
    // v76: the later creatures took too many shots: the SMG and the rifle hit harder and keep their strength further out.
    { "Cracker Pistol",  Ammo::None,    0, 0.38f, false, 1, 0.20f, 40, 60.f, 1.15f, false, false, 0.f, 14.f, 0.55f, 45.f },   // v114: whole to 14 m (it was 18)
    { "Tinsel SMG",      Ammo::Pellets, 1, 0.075f, true, 1, 1.15f, 16, 24.f,  0.5f, false, false, 0.f, 10.f, 0.50f },
    { "Candy Cane Rifle", Ammo::Pellets, 2, 0.16f, true, 1, 0.32f, 38, 70.f, 0.9f, false, false, 0.f, 20.f, 0.50f, 68.f },
    { "Chimney Shotgun", Ammo::Shells,  1, 0.95f, false, 8, 5.1f, 20, 14.f,  4.0f, false, false, 0.f, 7.f, 0.40f },
    { "Icicle Rifle",    Ammo::Icicles, 1, 1.30f, false, 1, 0.f, 350, 150.f, 3.0f, false, true,  0.f, 8.f, 450.f / 350.f, 30.f },
    { "Bauble Launcher", Ammo::Baubles, 1, 0.95f, false, 1, 0.f, 235, 60.f,  2.5f, true,  false, 3.8f },
    { "Star Cannon",     Ammo::Stars,   1, 1.50f, false, 1, 0.f, 500, 90.f,  3.5f, true,  true,  5.f },
};
inline const GunDef& Def(Gun g) { return kGuns[std::clamp(int(g), 0, int(Gun::Count) - 1)]; }
// v66: what a line of this weapon does at `dist` m.
// v78: the far distance is the icicle rifle's: the candy cane rifle is whole to 20 m and half at its end (it was 26 m
// and 70 %, and did the icicle's work with two hundred pellets), and the icicle hits harder the further it flies.
inline int AtRange(const GunDef& d, float dist) {
    const float end = d.endAt > 0.f ? d.endAt : d.range;
    if (d.least == 1.f || dist <= d.fullTo || end <= d.fullTo) return d.damage;
    const float k = std::clamp((dist - d.fullTo) / (end - d.fullTo), 0.f, 1.f);
    return std::max(1, int(std::lround(float(d.damage) * (1.f + (d.least - 1.f) * k))));
}
constexpr int kAmmoMost[int(Ammo::Count)] = { 0, 200, 24, 15, 8, 5 };   // v78: icicles 10 -> 15

constexpr int kHealth = 100, kArmourMost = 100;

// ---- v62: how a weapon handles -------------------------------------------------------------------------------
// In the manner of the tactical shooters: a clip that is emptied and changed, a first shot that goes where it is aimed,
// a spray that climbs and wanders the same way every time (so it can be learned and held down), and aim that is worse
// on the run and worst in the air. `spread` in the table above is the standing first shot.
struct Feel {
    int clip;             // shots in it (0: none, as the sack)
    float reload;         // s to change it
    float weight;         // x his run with it in hand
    float runSpread;      // degrees more at a full run
    float airSpread;      // degrees more in the air
    float sprayAdd;       // degrees more with every shot of a spray
    float sprayMost;      // ... up to this
    float up;             // degrees the view climbs a shot, once a spray is going
    float side;           // degrees it wanders to the sides
    float head;           // x damage for a hit in the head
};
constexpr Feel kFeel[int(Gun::Count)] = {
    { 0,  0.f,  1.00f,  0.f,  0.f,  0.f,   0.f,  0.f,  0.f,  1.f },    // sack
    // v76: sprays open less and running costs less aim: at fighting distance most of a held burst missed.
    { 12, 1.3f, 1.00f,  0.8f, 2.5f, 0.30f, 1.5f, 1.1f, 0.20f, 2.f },   // pistol: good on the move, little to hold down
    { 30, 1.9f, 0.99f,  0.5f, 2.0f, 0.09f, 1.7f, 0.50f, 0.40f, 2.f },  // SMG: the one that sprays well on the run
    { 25, 2.3f, 0.98f,  1.8f, 4.5f, 0.22f, 2.6f, 0.85f, 0.60f, 2.f },  // rifle: taps and bursts while standing
    { 6,  2.6f, 0.975f, 1.0f, 2.5f, 0.f,   0.f,  3.5f, 0.50f, 1.5f },  // shotgun
    // v78: a shot on the move was up to 5 degrees off even behind the scope (he walks there): 1.2 now, 4 in the air.
    { 5,  3.0f, 0.97f,  1.2f, 4.0f, 0.f,   0.f,  3.0f, 0.30f, 3.f },   // icicle rifle: see Spread (the scope); three times in the head
    { 4,  2.8f, 0.96f,  0.f,  0.f,  0.f,   0.f,  2.5f, 0.40f, 1.f },   // launcher
    { 1,  3.2f, 0.95f,  0.f,  0.f,  0.f,   0.f,  3.5f, 0.20f, 1.f },   // star cannon: only a touch slower (5 %)
};
inline const Feel& FeelOf(Gun g) { return kFeel[std::clamp(int(g), 0, int(Gun::Count) - 1)]; }
constexpr float kScopeBack = 0.5f;           // v78: s the scope is down while the bolt is worked (was 0.95)
constexpr float kHipSpread = 1.5f;           // the icicle rifle without its scope (v78: was 4, useless up close)
constexpr float kSprayHold = 0.28f, kSprayFade = 0.09f;   // s a spray is still the same spray; then one shot less every so long
// How many shots of the spray still count, `since` s after the last one.
inline int SprayAfter(int count, float since) {
    return since <= kSprayHold ? count : std::max(0, count - 1 - int((since - kSprayHold) / kSprayFade));
}
// Half the cone a shot falls in (degrees). `move`: 0 standing .. 1 at a full run; `spray`: shots already in this spray.
inline float Spread(Gun g, float move, bool air, int spray, bool scoped) {
    const GunDef& d = Def(g);
    const Feel& f = FeelOf(g);
    float s = d.spread + f.runSpread * std::clamp(move, 0.f, 1.f) + (air ? f.airSpread : 0.f) + std::min(f.sprayMost, f.sprayAdd * float(std::max(0, spray)));
    if (g == Gun::Icicle && !scoped) s += kHipSpread;
    return s;
}
// What shot number `spray` (0 the first) does to the view: up, and to the right (+) or left. The same every time: the
// first three climb little and go straight, then it climbs fully and sways, first to one side and then the other.
struct Punch { float up = 0.f, side = 0.f; };
inline Punch Recoil(Gun g, int spray) {
    const Feel& f = FeelOf(g);
    const int i = std::max(0, spray);
    const float ramp = i < 3 ? 0.55f + 0.15f * float(i) : 1.f;
    return { f.up * ramp, f.side * std::sin(float(i) * 0.9f) * std::min(1.f, float(i) / 4.f) * (i < 2 ? 0.f : 1.f) };
}
constexpr float kPunchMost = 9.f;            // degrees a spray lifts the view at most
constexpr float kPunchBack = 7.5f;           // 1 / s: how fast the view comes back down by itself
// The scope: nothing, near, far. The share of the view's angle (by its tangent), and of the mouse's speed.
constexpr int kZooms = 3;
constexpr float kZoom[kZooms] = { 1.f, 0.40f, 0.16f };
inline float ZoomFov(float fov, int zoom) {   // `fov` as the game counts it: twice the angle from top to bottom
    const float half = fov * 0.25f * kDeg;
    return 4.f * std::atan(std::tan(half) * kZoom[std::clamp(zoom, 0, kZooms - 1)]) / kDeg;
}
// Where a scoped aim wanders (degrees): wide when the scope has just come up, steady after a second, wider on the move.
inline V2 Sway(float sinceUp, float move, float time) {
    // v78: steady a third of a second after it comes up (it took a second), and a walk behind it costs little.
    const float amp = 0.08f + 1.0f * std::exp(-std::max(0.f, sinceUp) * 10.f) + 0.5f * std::clamp(move, 0.f, 1.f);
    return { amp * std::sin(time * 1.3f), amp * 0.7f * std::sin(time * 2.1f + 1.f) };
}

// ---- what he owns ----------------------------------------------------------------------------------------
// v61: the weapons come with the levels, not with a count of presents (the first play had five of the eight within a
// minute: a level holds a hundred presents). The game has twenty levels, four a chapter; a weapon is hidden in the level
// named here and comes with the twelfth present found there. Whoever starts later has what the levels before held.
constexpr int kLevels = 20;
inline int LevelIndex(int episode, int level) {      // 1 .. 20; anything else (a chapter of the mod's) counts as the last
    return episode >= 1 && episode <= 5 ? (episode - 1) * 4 + std::clamp(level, 1, 4) : kLevels;
}
// v76: a chapter of the mod (Towers, Remix, Journeys, Homeward) is long and is often the only one played: its first six
// levels each hold a weapon, in the same order. `n` is the level counted through that set, 1 .. 20; the answer is the
// level of the game's own twenty it counts as.
inline int OwnLevelIndex(int chapter, int level) {
    static constexpr int kAs[6] = { 2, 3, 4, 7, 11, 15 };
    const int n = (std::clamp(chapter, 1, 5) - 1) * 4 + std::clamp(level, 1, 4);
    return n <= 6 ? kAs[n - 1] : std::min(kLevels, 15 + (n - 6));
}
struct Unlock { int level; Gun gun; };
constexpr Unlock kUnlocks[] = { { 2, Gun::Smg }, { 3, Gun::Shotgun }, { 4, Gun::Rifle }, { 7, Gun::Icicle }, { 11, Gun::Bauble }, { 15, Gun::Star } };   // v63: one in each of the first levels
struct Kit {
    bool have[int(Gun::Count)] = { true, true };
    int ammo[int(Ammo::Count)] = {};
    int presents = 0;                              // found in this mode so far
    int level = 1;                                 // 1 .. 20: where he is
    int inLevel = 0;                               // presents found in this level
    // v62: with clips (the Reloads setting) a shot comes out of the weapon's clip, and the clip is filled from the store.
    bool clips = false;
    int clip[int(Gun::Count)] = {};
};
inline bool Clipped(const Kit& k, Gun g) { return k.clips && FeelOf(g).clip > 0; }
inline int Stored(const Kit& k, Gun g) {            // shots in the store; -1: endless
    const GunDef& d = Def(g);
    return d.ammo == Ammo::None ? -1 : k.ammo[int(d.ammo)] / std::max(1, d.perShot);
}
inline bool Ready(const Kit& k, Gun g) {            // owned, and something to shoot with it (in the clip or to put in it)
    const GunDef& d = Def(g);
    if (!k.have[int(g)]) return false;
    if (Clipped(k, g) && k.clip[int(g)] > 0) return true;
    return d.ammo == Ammo::None || k.ammo[int(d.ammo)] >= d.perShot;
}
inline bool CanFire(const Kit& k, Gun g) { return Clipped(k, g) ? k.have[int(g)] && k.clip[int(g)] > 0 : Ready(k, g); }
inline bool CanReload(const Kit& k, Gun g) {
    return Clipped(k, g) && k.have[int(g)] && k.clip[int(g)] < FeelOf(g).clip && Stored(k, g) != 0;
}
// A shot leaves: out of the clip, or straight out of the store. False: nothing to shoot.
inline bool Spend(Kit& k, Gun g) {
    if (!CanFire(k, g)) return false;
    const GunDef& d = Def(g);
    if (Clipped(k, g)) --k.clip[int(g)];
    else if (d.ammo != Ammo::None) k.ammo[int(d.ammo)] -= d.perShot;
    return true;
}
// The clip is changed: filled from the store as far as that goes. The shots put in.
inline int Load(Kit& k, Gun g) {
    if (!CanReload(k, g)) return 0;
    const GunDef& d = Def(g);
    const int room = FeelOf(g).clip - k.clip[int(g)], have = Stored(k, g), n = have < 0 ? room : std::min(room, have);
    k.clip[int(g)] += n;
    if (d.ammo != Ammo::None) k.ammo[int(d.ammo)] -= n * d.perShot;
    return n;
}
constexpr int kAmmoWith[int(Ammo::Count)] = { 0, 100, 8, 5, 4, 2 };    // what comes with a weapon
// Ammo from the presents: this much of a kind with every so-many-th present. A level's hundred presents hold less than
// its creatures take, so the strong weapons run dry and the pistol and the sack stay in use.
// v62: most of it comes from the creatures now (Drop below); the presents give a little on top.
constexpr int kAmmoFound[int(Ammo::Count)] = { 0, 1, 1, 1, 1, 1 };
constexpr int kAmmoEvery[int(Ammo::Count)] = { 0, 1, 8, 16, 20, 50 };
constexpr int kArmourEvery = 10, kArmourFound = 10;
inline void AddAmmo(Kit& k, Ammo a, int n) { k.ammo[int(a)] = std::min(kAmmoMost[int(a)], k.ammo[int(a)] + n); }
inline void Give(Kit& k, Gun g) {
    if (k.have[int(g)]) return;
    k.have[int(g)] = true;
    AddAmmo(k, Def(g).ammo, kAmmoWith[int(Def(g).ammo)]);
    if (Clipped(k, g)) Load(k, g);            // it comes loaded
}
// v62: what a creature shot leaves behind: a box of the kind he is shortest of, among those he has a weapon for.
// `roll` and `pick` 0 .. 1; `big`: a brute (always, and more). Nothing: None.
constexpr int kAmmoDrop[int(Ammo::Count)] = { 0, 18, 3, 3, 1, 1 };   // v76: pellets 14 -> 18; v78: icicles 2 -> 3
struct Dropped { Ammo kind = Ammo::None; int count = 0; };
inline Dropped Drop(const Kit& k, float roll, float pick, bool big) {
    if (!big && roll >= 0.5f) return {};
    Ammo best = Ammo::None;
    float least = 2.f;
    for (int g = 0; g < int(Gun::Count); ++g) {
        const Ammo a = Def(Gun(g)).ammo;
        if (!k.have[g] || a == Ammo::None) continue;
        // How full he is of it, and the rare kinds a little less likely than their emptiness alone would make them.
        const float full = float(k.ammo[int(a)]) / float(kAmmoMost[int(a)]) + (a == Ammo::Stars ? 0.35f : a == Ammo::Baubles ? 0.2f : 0.f) + 0.25f * pick * float((g * 7) % 3);
        if (full < least) { least = full; best = a; }
    }
    if (best == Ammo::None || k.ammo[int(best)] >= kAmmoMost[int(best)]) return {};
    return { best, kAmmoDrop[int(best)] * (big ? 2 : 1) };
}
// v63: where a level's weapon lies: on the way to the level's first checkpoint, between two of the presents that line
// the route there (so on ground he walks over), a few metres before it. Without such presents at the checkpoint itself;
// without a checkpoint among the presents some 35 m from the start. `ok` false: nowhere, it is handed to him.
struct Placed { bool ok = false; V3 at; int how = 0; };   // how: 1 between presents, 2 at the checkpoint, 3 no checkpoint
inline Placed PlaceWeapon(V3 start, const V3* cps, int nc, const V3* presents, int np) {
    Placed r;
    const auto flat = [](V3 a, V3 b) { return std::hypot(a.x - b.x, a.z - b.z); };
    const auto between = [&](int i) {             // the middle between a present and its nearest neighbour on the same floor
        int q = -1;
        for (int j = 0; j < np; ++j)
            if (j != i && std::fabs(presents[j].y - presents[i].y) < 1.f && flat(presents[j], presents[i]) < 5.f &&
                (q < 0 || flat(presents[j], presents[i]) < flat(presents[q], presents[i]))) q = j;
        return q < 0 ? presents[i] : Mul(Add(presents[i], presents[q]), 0.5f);
    };
    if (nc > 0) {
        int first = 0;
        for (int i = 1; i < nc; ++i) if (Len(Sub(cps[i], start)) < Len(Sub(cps[first], start))) first = i;
        const V3 cp = cps[first];
        int best = -1;
        for (int i = 0; i < np; ++i) {
            const float d = flat(presents[i], cp);
            if (d < 3.f || d > 12.f || std::fabs(presents[i].y - cp.y) > 2.f) continue;
            if (Len(Sub(presents[i], start)) >= Len(Sub(cp, start))) continue;       // before it, not behind it
            if (best < 0 || d < flat(presents[best], cp)) best = i;
        }
        r.ok = true;
        if (best >= 0) { r.at = between(best); r.how = 1; }
        else { r.at = cp; r.how = 2; }
        return r;
    }
    int best = -1;
    for (int i = 0; i < np; ++i)
        if (best < 0 || std::fabs(Len(Sub(presents[i], start)) - 35.f) < std::fabs(Len(Sub(presents[best], start)) - 35.f)) best = i;
    if (best >= 0) { r.ok = true; r.at = between(best); r.how = 3; }
    return r;
}
// The weapon hidden in the level he is in, while he hasn't got it; Count: none.
inline Gun Hidden(const Kit& k, int lastGun = int(Gun::Count) - 1) {
    for (const Unlock& u : kUnlocks)
        if (u.level == k.level && int(u.gun) <= lastGun && !k.have[int(u.gun)]) return u.gun;
    return Gun::Count;
}
// A level begins. He gets what the levels before it held and he hasn't got (a start further on, or a weapon left behind).
// The number of weapons handed over.
inline int EnterLevel(Kit& k, int index, int lastGun = int(Gun::Count) - 1) {
    k.level = std::clamp(index, 1, kLevels);
    k.inLevel = 0;
    int given = 0;
    for (const Unlock& u : kUnlocks)
        if (u.level < k.level && int(u.gun) <= lastGun && !k.have[int(u.gun)]) { Give(k, u.gun); ++given; }
    return given;
}
struct Found { Gun gun = Gun::Count; int armour = 0; bool ammo = false; };   // gun == Count: no new weapon
// v63: a present never holds a weapon: that lies in the world (or is handed over where there is no place for it).
inline Found FindPresent(Kit& k, int& armour) {
    Found f;
    ++k.presents;
    ++k.inLevel;
    {
        bool kinds[int(Ammo::Count)] = {};
        for (int g2 = 0; g2 < int(Gun::Count); ++g2) if (k.have[g2]) kinds[int(Def(Gun(g2)).ammo)] = true;
        for (int a = 1; a < int(Ammo::Count); ++a)
            if (kinds[a] && k.presents % kAmmoEvery[a] == 0 && k.ammo[a] < kAmmoMost[a]) { AddAmmo(k, Ammo(a), kAmmoFound[a]); f.ammo = true; }
    }
    if (k.presents % kArmourEvery == 0 && armour < kArmourMost) { f.armour = std::min(kArmourFound, kArmourMost - armour); armour += f.armour; }
    return f;
}
// The next weapon he can use, `step` places on (+1 / -1), around the ends. The same one if there is no other.
inline Gun NextGun(const Kit& k, Gun from, int step) {
    for (int i = 1; i < int(Gun::Count); ++i) {
        const Gun g = Gun(((int(from) + step * i) % int(Gun::Count) + int(Gun::Count)) % int(Gun::Count));
        if (Ready(k, g)) return g;
    }
    return from;
}
// When the one in his hand runs dry: the strongest that still has something, the pistol at the least.
inline Gun BestGun(const Kit& k) {
    for (Gun g : { Gun::Rifle, Gun::Shotgun, Gun::Smg, Gun::Bauble, Gun::Icicle, Gun::Star })
        if (Ready(k, g)) return g;
    return Gun::Pistol;
}

// A small fixed-step generator, so a shot's lines can be worked out again (tests, and later co-op).
struct Rng {
    uint32_t s = 0x9E3779B9u;
    float Next() {   // 0 .. 1
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return float(s & 0xFFFFFF) / float(0x1000000);
    }
};
// Line `i` of a shot: evenly inside a cone of `spread` degrees around the view.
inline V3 Line(const View& v, float spread, Rng& rng) {
    if (spread <= 0.f) return Ahead(v);
    const float r = std::sqrt(rng.Next()) * std::tan(spread * kDeg), a = rng.Next() * 6.2831853f;
    return Unit(Add(Ahead(v), Add(Mul(Right(v), std::cos(a) * r), Mul(Up(v), std::sin(a) * r))));
}

// Where a line from `from` along the unit `dir` enters a ball: the distance, or -1.
inline float HitBall(V3 from, V3 dir, V3 centre, float radius) {
    const V3 to = Sub(centre, from);
    const float along = Dot(to, dir);
    const float off2 = Dot(to, to) - along * along, r2 = radius * radius;
    if (off2 > r2) return -1.f;
    const float half = std::sqrt(r2 - off2);
    if (along + half < 0.f) return -1.f;          // behind him
    return std::max(0.f, along - half);
}

// ---- health -------------------------------------------------------------------------------------------
// v83: two quick moves. The dodge dash: a short fast step the way he wants to go (straight ahead if he wants none),
// on the ground and once in the air; nothing hurts him in its first fifth of a second; then a rest. The slide: from a
// run, low and fast, slowing; it goes under what is thrown and under a wave of snow. Times since each began, s; below
// 0: not going on.
constexpr float kDashTime = 0.18f, kDashSpeed = 3.1f /* x run */, kDashSafe = 0.20f, kDashRest = 1.0f;
constexpr float kSlideTime = 0.60f, kSlideSpeed = 1.55f /* x run */, kSlideRest = 0.8f, kSlideDuck = 0.62f /* m the eye goes down */;
struct Moves {
    float dash = -1.f, dashRest = 0.f, slide = -1.f, slideRest = 0.f, safe = 0.f;
    V2 dashDir{}, slideDir{};
    bool airUsed = false;
    bool halt = false;       // v113: the slide met something and ends there
};
inline bool StartDash(Moves& m, V2 wish, V2 ahead, bool grounded) {
    if (m.dash >= 0.f || m.dashRest > 0.f || (!grounded && m.airUsed)) return false;
    const float l = std::sqrt(wish.x * wish.x + wish.z * wish.z);
    m.dashDir = l > 0.1f ? V2{ wish.x / l, wish.z / l } : ahead;
    m.dash = 0.f;
    m.safe = kDashSafe;
    m.dashRest = kDashRest;
    m.slide = -1.f;
    if (!grounded) m.airUsed = true;
    return true;
}
inline bool StartSlide(Moves& m, V2 vel, bool grounded, float run) {
    const float l = std::sqrt(vel.x * vel.x + vel.z * vel.z);
    if (!grounded || m.slide >= 0.f || m.dash >= 0.f || m.slideRest > 0.f || l < 0.6f * run) return false;
    m.slideDir = { vel.x / l, vel.z / l };
    m.slide = 0.f;
    m.halt = false;
    m.slideRest = kSlideTime + kSlideRest;
    return true;
}
// Once an update, after the walk has been worked out: a move going on has the say over his speed along the ground.
inline void StepMoves(Moves& m, V2& vel, bool grounded, float run, float dt) {
    m.dashRest = std::max(0.f, m.dashRest - dt);
    m.slideRest = std::max(0.f, m.slideRest - dt);
    m.safe = std::max(0.f, m.safe - dt);
    if (grounded) m.airUsed = false;
    if (m.dash >= 0.f) {
        const float k = m.dash / kDashTime, speed = run * (kDashSpeed - (kDashSpeed - 1.f) * k * k);   // fast at once, a run at its end
        vel.x = m.dashDir.x * speed;
        vel.z = m.dashDir.z * speed;
        if ((m.dash += dt) >= kDashTime) m.dash = -1.f;
    } else if (m.slide >= 0.f) {
        const float k = m.slide / kSlideTime, speed = run * (m.halt ? 0.12f : kSlideSpeed - 0.75f * k);
        vel.x = m.slideDir.x * speed;
        vel.z = m.slideDir.z * speed;
        if ((m.slide += dt) >= kSlideTime || !grounded) m.slide = -1.f;
    }
}
inline bool Sliding(const Moves& m) { return m.slide >= 0.f; }
inline void HaltSlide(Moves& m) { if (m.slide >= 0.f) { m.halt = true; m.slide = std::max(m.slide, kSlideTime - 0.22f); } }   // v113: he stops, and is up again softly
// How far down he is (0 .. 1): down quickly, up at the end.
inline float Duck(const Moves& m) {
    if (m.slide < 0.f) return 0.f;
    const float in = std::min(1.f, m.slide / 0.10f), out = std::min(1.f, (kSlideTime - m.slide) / 0.16f);
    return std::max(0.f, std::min(in, out));
}
// The ledge help: he is in the air, the wall before his chest is within reach, the air over it is free and there is
// floor on top between his knees and a little over his head. The speed upward that carries him onto it (gravity g).
constexpr float kLedgeReach = 0.75f, kLedgeLow = 0.35f, kLedgeHigh = 1.75f;
inline bool LedgeFits(float wallAhead, bool freeAbove, float topAboveFeet) {
    return wallAhead >= 0.f && wallAhead < kLedgeReach && freeAbove && topAboveFeet > kLedgeLow && topAboveFeet < kLedgeHigh;
}
inline float LedgeLift(float topAboveFeet, float g) { return std::sqrt(2.f * std::max(1.f, g) * (topAboveFeet + 0.30f)); }

// v83: every attack can be answered with the parry. Blue things: any time in the window (a parry; in its first
// tenth of a second a perfect one). Gold things (they were red, and could only be stepped out of): only by a key
// pressed just before they meet him; that counts as a perfect one. 0 not parried, 1 parried, 2 perfect.
constexpr float kParryWindow = 0.30f, kParryPerfect = 0.10f, kParryTight = 0.16f;
constexpr int ParryGrade(float since, bool gold) {
    if (since < 0.f) return 0;
    if (gold) return since < kParryTight ? 2 : 0;
    return since < kParryPerfect ? 2 : since < kParryWindow ? 1 : 0;
}
constexpr float kProtect = 0.7f;              // s after a hit in which nothing else hurts
constexpr int kTrapDamage = 30, kBallDamage = 20;
// What a hit takes: half of it from the armour while there is some (v114: it was two thirds, and nothing hurt).
inline void Hurt(int& health, int& armour, int damage) {
    const int saved = std::min(armour, damage / 2);
    armour -= saved;
    health = std::max(0, health - (damage - saved));
}


} // namespace scit::shooter::math
