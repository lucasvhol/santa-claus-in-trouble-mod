#pragma once
// v20 creatures that fight back: the decisions (unit-tested; no game access). Ported from the author's santa-patcher.
// A creature that leaves its path walks from one checked point to the next (floor below, no wall between, near its own
// path), remembers the way and goes back along it. Ground plane x / z, metres, seconds.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::gameplay::brain {

struct V { float x = 0.f, y = 0.f, z = 0.f; };
inline V Add(V a, V d, float k) { return { a.x + d.x * k, a.y + d.y * k, a.z + d.z * k }; }
inline float HDist(V a, V b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
inline V HDir(V from, V to) {
    const float l = HDist(from, to);
    return l > 1e-4f ? V{ (to.x - from.x) / l, 0.f, (to.z - from.z) / l } : V{ 0.f, 0.f, 1.f };
}
// Ground distance from p to the segment a-b.
inline float SegDist(V p, V a, V b) {
    const float bx = b.x - a.x, bz = b.z - a.z, l2 = bx * bx + bz * bz;
    const float t = l2 > 1e-6f ? std::clamp(((p.x - a.x) * bx + (p.z - a.z) * bz) / l2, 0.f, 1.f) : 0.f;
    return HDist(p, { a.x + bx * t, 0.f, a.z + bz * t });
}
// The game's yaw for walking along d.
inline float Yaw(V d) {
    const float y = 180.f - std::atan2(d.x, d.z) * 57.29578f;
    return y < 0.f ? y + 360.f : y >= 360.f ? y - 360.f : y;
}

constexpr float kAlert = 0.4f, kWindup = 0.5f, kAim = 0.3f, kLunge = 0.4f, kRecover = 0.7f;
constexpr float kLungeLen = 1.5f;
constexpr float kHitStagger = 0.9f, kParryStagger = 1.2f;
// v24 Fierce. All its numbers are here.
constexpr float kChargeFrom = 7.5f, kChargeMin = 2.2f;         // m: from there down to this far out of reach
constexpr float kChargeWarn = 0.6f, kChargeAim = 0.4f;         // s of warning, of them still turning
constexpr float kChargeRest = 4.f, kChargePast = 1.5f;         // s between two; m it runs on past where he stood
// v38 the rush: a charge from further away that follows him until it is close.
constexpr float kRushFrom = 10.f, kRushFix = 2.5f;             // m: from there; this far out of reach its direction is fixed
constexpr float kRushTurn = 2.6f, kRushFaster = 1.15f;         // radians a second; x a charge's speed
constexpr float kFixTime = 0.18f;            // s before the touch, in the hunt
constexpr float kRushOpen = 0.4f, kRushLeash = 3.f;            // s longer open after one; m further off its path
inline float RushRest(int rush) { return rush >= 3 ? 4.f : rush == 2 ? 6.f : 10.f; }   // s between two
constexpr float kNextWindup = 0.42f;                           // the second and third strike of a combo
constexpr float kOpen = 1.1f;                                  // after the last one
constexpr float kSign = 0.15f;                                 // s before a strike starts: the sign to swing, from here it can be parried
constexpr float kChargeSign = 0.35f;                           // ... before a charge arrives
constexpr float kSwingStagger = 1.5f, kDizzy = 1.f, kFlinch = 0.4f, kFlinchRest = 2.f;
constexpr float kParryWindow = 0.3f, kParryGap = 0.6f;         // s a swing parries for; s since the last press
// v26: what they do when Santa stands where they can't walk to.
constexpr float kLeapUp = 2.5f, kLeapDown = 4.f, kLeapFar = 4.75f;   // m
constexpr float kLeapAfter = 0.35f, kCrouch = 0.45f, kLanded = 0.3f, kLeapRest = 1.5f;   // s out of reach first; warning; after landing; until it looks for a place again
constexpr float kTossAfter = 0.8f, kTossWarn = 0.6f, kTossEnd = 1.1f;                    // s out of reach first; warning; back to chasing
constexpr float kTossFrom = 13.f, kBallSpeed = 9.f;
inline float TossRest(bool fierce) { return fierce ? 2.5f : 4.f; }
constexpr float kStep = 0.7f;                // m up or down between two points
// v49: no safe high ground.
constexpr float kUneven = 0.6f;              // m higher or lower: from here a strike first looks for a way there
constexpr float kKeepOff = 4.5f;             // m it stays away from a Santa it can't get to: out of the sack's reach
constexpr float kNoWay = 12.f;               // s it remembers that, or until he moves
constexpr float kPerch = 6.f;                // s up there until a snowball pushes him off (creature_ai)
constexpr float kRest = 3.f;                 // s on its own path before it looks again

// 1.4x its walk; the slow ones at least a threat, the fast ones no faster than they are.
inline float ChaseSpeed(float walk) { return std::max(std::clamp(walk * 1.4f, 2.5f, 5.f), walk); }
inline float LungeSpeed(float walk) { return std::clamp(ChaseSpeed(walk), 4.8f, 8.f); }
inline float ChargeSpeed(float walk) { return std::clamp(ChaseSpeed(walk) * 1.9f, 6.5f, 9.5f); }
inline float RushSpeed(float walk) { return ChargeSpeed(walk) * kRushFaster; }
// v24: how far Santa is heard, on every side, for how loud he is: 0 stands, 1 walks, 2 runs, 3 dashes, lands or swings.
inline float HearAt(float sight, int noise, float reach) {
    return std::max(reach + 1.f, noise <= 0 ? 0.f : noise == 1 ? reach + 1.2f : sight * (noise == 2 ? 0.6f : 0.8f));
}
// A press of the sack button parries only when the one before it is long enough ago.
constexpr float kParryTight = 0.2f;          // v38 Nightmare
inline bool Parries(double now, double press, double before, float window = kParryWindow) { return press >= 0.0 && now - press <= window && (before < 0.0 || press - before >= kParryGap); }
// Rosso's creatures (elements 501-516 and 762-766, native/importer/rosso.cpp) fight as the game's creature they are most like:
// every table here and in shooter/enemy_brain.hpp goes by the game's numbers, so an element's number passes through this first.
constexpr uint32_t KindOf(uint32_t id) {
    if (id < 8192) id &= 2047;   // the other looks of a level have the same creatures under higher numbers (importer/looks.cpp)
    switch (id) {
    case 501: case 502: case 503: return 3;      // chicks: stand and shoot (the standing snowman)
    case 506: case 507: return 2;                // eggs on foot: trolls
    case 508: case 509: case 510: return 11;     // carrots: small, quick, leap at him
    case 511: return 8;                          // the carrot that goes up and down
    case 513: return 9;                          // ravens
    case 512: case 862: return 10;
    case 514: case 516: case 762: return 1;      // hedgehogs, and what rolls along
    case 515: case 763: return 12;               // those that roll at him (the sliding penguin)
    case 764: case 765: case 766: return 367;    // the giants
    case 472: return 367;                        // our own giant hedgehog (random/own_pieces.hpp)
    default: return id;
    }
}
constexpr const char* VoiceOf(uint32_t id) {     // what one calls out with
    return id == 506 || id == 507 || id == 762 || id == 763 ? "RR_Egg" : id >= 508 && id <= 511 ? "RR_Carrot" : id >= 501 && id <= 503 ? "RR_Chick" : "Goblin_Idle";
}
inline int ComboOf(uint32_t id) { return id == 367 || id == 13 || id == 14 || id == 15 || id == 400 ? 3 : 2; }
inline float PaceOf(int quick) { return quick <= 0 ? 1.f : quick == 1 ? 1.25f : quick == 2 ? 1.6f : 2.f; }   // 3: Nightmare
inline float SightOf(int setting) { return setting == 0 ? 6.f : setting == 2 ? 13.f : 9.f; }

// Hits a creature takes in Adventure, by its id in elements.txt; everywhere else 1. `extra` = the Toughness setting.
inline int Hits(uint32_t id, bool adventure, int extra) {
    int n = 1;
    if (adventure) {
        switch (id) {
        case 367: n = 6; break;                                        // the big troll
        case 13: case 14: case 15: case 400: n = 4; break;             // polar bears
        case 2: case 366: case 397: case 399: case 20: n = 3; break;   // trolls, little yeti
        default: n = 2;
        }
    }
    return n + std::clamp(extra, 0, 2);
}
// The ones that can leave their path: on foot, on the ground.
inline bool Walker(uint32_t id) {
    switch (id) {
    case 1: case 2: case 366: case 367: case 20: case 11: case 13: case 14: case 15: case 400: return true;
    case 6: case 7: case 368: return true;   // v70: the snowmen that walk (one that will not go where it is sent keeps its path)
    default: return false;
    }
}

struct Rules {
    bool deferAttack=false;
    float extraRecovery=0.f, extraLanding=0.f, extraToss=0.f;
    bool on = true;
    bool wait = false;                       // v40: nobody notices him yet
    bool roused = false;                     // v66: it was shot from afar: it knows where he is without seeing him, and weaves on its way
    float sight = 9.f;
    int attackers = 1;                       // at once; 0 = all
    int noise = -1;                          // HearAt; -1 = deaf
    bool fierce = false;                     // v24: charges, combos, only a parry stops a strike
    bool jump = false, toss = false;         // v26: leaps to another floor, throws snowballs
    float pace = 1.f;                        // v37: how fast warnings and rests pass
    int rush = 0;                            // v38: 0 off, 1 sometimes, 2 often, 3 Nightmare
    bool adventureTiming = false;
    bool platformCombat = false;
    float windup = kWindup, follow = kNextWindup, chargeWarn = kChargeWarn;
    int chainLimit = 0;
    float StrikeTime(bool charge, int strikes) const {
        const float duration = charge ? chargeWarn : strikes ? follow : windup;
        // A faster reaction setting must still leave time to see the tell and sidestep.
        return platformCombat ? std::max(duration, pace * (charge ? .42f : strikes ? .32f : .37f)) : duration;
    }
    float Sign() const {
        // Windup runs on the paced clock. Keep a real response window even on fast enemies.
        if (adventureTiming) return .25f * pace;
        return pace > 1.5f ? 0.2f * pace : kSign;
    }   // v38: the flash before a strike never gets shorter
    // v39 the hunt (Nightmare): as fast as Santa really is, and no high ground is safe. Everywhere else the numbers above.
    float run = 0.f;                         // Santa's own running speed; 0 = no hunt
    float leapUp = kLeapUp, leapDown = kLeapDown, leapFar = kLeapFar, leapAfter = kLeapAfter, leapRest = kLeapRest;
    float tossAfter = kTossAfter, tossFrom = kTossFrom, tossRest = 0.f, ball = kBallSpeed;
    float lungeLen = kLungeLen, rushFrom = kRushFrom, rushTurn = kRushTurn, chargeSign = kChargeSign;
    float noticeUp = 5.f;                    // m above or below it, for those that leap or throw
    float roam = 0.f, patience = 1.f;        // m further from its path; x the time until it gives up
    float tossNear = 0.f;                    // v58 Blizzard: from this far it throws on its way to him too; 0 = only when it can't get to him
    // v62 Blizzard
    float commit = 0.f;                      // s after it left its path in which it doesn't give him up
    float flank = 0.f;                       // m to his side that one waiting for its turn makes for, so they come from two sides
    float guard = 0.f;                       // v113: it holds its own path and attacks along it; m it goes from it at most. 0: it hunts
    float alert = kAlert;                    // v114: s from noticing him to doing something about it
    V vel;                                   // v115: his speed over the ground, and how much of it its strikes reckon with
    float lead = 0.f, press = 0.f, fix = kFixTime;   // x its run while it winds up a strike; s before the touch from which a rush goes straight
    float air = 0.f, high = 0.f, up = 0.f;   // v116: s until he lands, m above the floor, m/s upwards
    bool timed = false;                      // ... and a strike that would pass under him waits
    bool waits = false;                      // v116: another big one is at him: it comes near, but its turn is later
    // v118 (guard.hpp "the raven's measure"), all off as they stand:
    float top = 0.f;                         // m/s: no charge is faster
    float least = 0.f;                       // s from the first sign of a charge until it is there, at least: one from near shows it longer
    float chargeMin = kChargeMin;            // m out of reach from which it charges
    float holds = 0.f;                       // s a charge that is ready waits while he is in the air, to meet him as he comes down
    float runUp = 0.f;                       // x its run while it winds up a charge: it comes on meanwhile
    float rushRest = 0.f;                    // s between two; 0: RushRest
    float apart = 0.f, due[6] = {};          // s between two arrivals; and in how many s others are at him already
    int dues = 0;
    bool hush = false;                       // it is not its turn to throw
    // v119 (guard.hpp "the others"), off as they stand:
    float stride = 0.f;                      // m/s: it goes no faster than this on foot (the sleds have 12 of their own)
    float past = kChargePast;                // m a charge runs on past where he stood
    bool askFloor = false;                   // one that had no floor under it when it was asked is asked again
    float weave = 0.f;                       // radians it goes to and fro on its way to him
    float clear = 0.f;                       // v120: m out of reach it leaves free (he comes off a moving platform there)
    float crouch = kCrouch, landOff = 1.f;   // v121: s before a leap; m from him at which it comes down at least
    bool Clash(float in) const { for (int i = 0; i < dues; ++i) if (std::fabs(due[i] - in) < apart) return true; return false; }
    bool Behind(float in) const { for (int i = 0; i < dues; ++i) if (due[i] <= in && in - due[i] < apart * 0.8f) return true; return false; }   // somebody is there just before
    bool again = false;                      // v114: he shoots at it, or is near: no rest at home, and no way home while it sees him
    float Chase(float walk) const { const float v = std::max(ChaseSpeed(walk), run * 1.1f); return stride > 0.f ? std::min(v, stride) : v; }      // he outruns it only by sprinting
    float Lunge(float walk) const { return std::max(LungeSpeed(walk), run * 1.4f); }
    float Capped(float v) const { return top > 0.f ? std::min(v, top) : v; }
    float Charge(float walk) const { return Capped(std::max(ChargeSpeed(walk), run * 1.6f)); }
    float Rush(float walk) const { return Capped(std::max(RushSpeed(walk), run * 2.f)); }         // about as fast as his dash
    float TossPause() const { return tossRest > 0.f ? tossRest : TossRest(fierce); }
    float Leash() const { return guard > 0.f ? guard : std::max(6.f, sight - 4.f) + (fierce ? 2.f : 0.f) + roam; }   // m around its own path
};

// Keep the selected moves and difficulty. Distinguish a running cut, a
// two-beat troll combo and a slower, committed heavy swing.
inline void PlatformPattern(Rules& r, uint32_t id) {
    r.flank = 2.4f;
    if (ComboOf(id) == 3) {
        r.windup = .74f;
        r.follow = .56f;
        r.chargeWarn = .84f;
        r.lungeLen += .35f;
        r.rushTurn *= .60f;
        r.extraRecovery = .36f;
        r.chainLimit = 2;
    } else if (id == 1 || id == 11 || id == 20) {
        r.windup = .44f;
        r.lungeLen += .60f;
        r.extraLanding = .14f;
        r.chainLimit = 1;
    } else if (id == 6 || id == 7 || id == 368) {
        r.tossNear = 6.f;
        r.extraToss = .16f;
        r.chainLimit = 1;
        r.rush = 0;
    } else {
        r.follow = .49f;
        r.extraRecovery = .12f;
    }
}

// v49: how high they get, with how hard they are (the Reactions setting): 2.5, 3.5 or 4.5 m.
inline void Climb(Rules& r, int quick) {
    const int l = std::clamp(quick, 0, 2);
    r.leapUp = kLeapUp + float(l);
    r.leapDown = kLeapDown + 2.f * float(l);
    r.leapFar = kLeapFar + 0.75f * float(l);
}

inline void Hunt(Rules& r, float santaRun) {
    r.run = std::clamp(santaRun, 3.f, 12.f);
    r.sight = 18.f;
    r.leapUp = 4.5f; r.leapDown = 8.f; r.leapFar = 7.f; r.leapAfter = 0.1f; r.leapRest = 0.6f;
    r.tossAfter = 0.4f; r.tossFrom = 18.f; r.tossRest = 2.8f; r.ball = 15.f;   // the pause runs at `pace`: 1.4 s
    r.lungeLen = 2.4f; r.rushFrom = 14.f; r.rushTurn = 3.5f; r.chargeSign = 0.4f;
    r.noticeUp = 12.f; r.roam = 12.f; r.patience = 2.5f;
}

enum class St : uint8_t { Patrol, Alert, Chase, Windup, Lunge, Recover, Stagger, Return, Charge, Leap, Throw };
enum class Cue : uint8_t { None, Notice, Warn, GaveUp, Home, Charge, Strike, Wall, Crouch, Aim };

struct Body {
    St st = St::Patrol;
    float t = 0.f;
    V pos;
    bool engaged = false;                    // off its own walk, which is kept here
    V prev, target;
    float speed = 0.f;
    static constexpr int kCrumbs = 24;
    V crumbs[kCrumbs];
    bool hops[kCrumbs] = {};                 // v26: this one was reached by a leap from the one before
    int nCrumbs = 0;
    bool floorKnown = false, noFloor = false;
    float floorOff = 0.f;                    // its height above the floor
    bool hasWant = false, probed = false, wantOk = false;   // the next point, and what the rays said
    V want;
    bool going = false;
    V go;
    bool los = false;
    float unseen = 0.f, blocked = 0.f, rest = 0.f;
    bool token = false;                      // one of the attackers
    V lungeTo;
    float staggerLen = 0.f, push = 0.f, knockT = 0.f;
    bool knocking = false;
    int combo = 2, strikes = 0;              // v24: strikes in a row, and how many it has done
    bool charging = false, signalled = false, open = false, wantWall = false;   // open: the next hit counts double
    bool rushing = false, fixed = false;     // v38: this charge is a rush; its direction stands
    float rushWait = 0.f, lastGap = 0.f;
    float chargeWait = 0.f, left = 0.f;      // s until it may charge again; m to go
    float flinchWait = 0.f;                  // s until a hit makes it flinch again
    V dir;
    V knockFrom, knockTo, away;
    float cant = 0.f, leapWait = 0.f, tossWait = 0.f;   // v26: s out of its reach, until the next try
    float hunt = 0.f;                        // v62: s since it left its path
    float warn = 0.f;                        // v118: how long this charge is wound up (as `t` counts); 0: as the rules say
    float floorAsk = 0.f;                    // v119: s until it is asked again; how often there was a floor, one after the other; it does not go where it is sent
    int floorYes = 0;
    bool rooted = false;
    float steady = 0.f;                      // v119: s it goes straight, after a step aside that found no floor
    float shut = 0.f;                        // v118: s until it asks again whether it could run at him from where it is
    float special = 0.f;                     // hold position while announcing a ground attack
    float side = 1.f;                        // v62: which side of him it makes for while it waits (1 or -1)
    // v70: round what is in its way. A step that was refused (a fence, a block, an edge) is tried again turned further
    // and further to one side, then to the other; a turn that worked is kept for a moment and then the straight way is
    // tried again, and if that is still shut it goes on along the thing the same way round.
    float turn = 0.f, turnKeep = 0.f, turnHold = 0.f, turnSide = 0.f;
    int turnFlips = 0, rounds = 0;
    float rounding = 0.f;                    // s it is still on its way round (it does not give up then)
    bool leapAsk = false, leapOk = false;    // looks for a place to land, one a frame; found `leapTo`
    int leapTry = 0;
    V leapTo, flyFrom;
    bool flying = false, tossed = false;
    float fly = 0.f, flyTime = 0.f, landStagger = 0.f;
    bool runAsk = false;                     // v118: `want` asks whether it could run at him
    bool strikeWay = false, shorter = false; // v49: `want` is the strike's way, not its next step; the lunge was cut short
    float wayAge = 0.f;                      // s the answer still counts
    bool wayOk = false;
    float noWay = 0.f;                       // s it still knows that it can't get to him from here
    // v67: s it has been after him without getting nearer (no way, no landing, something in the way, out of sight);
    // and a warp: the "flight" is no arc, it stays where it is and then is at the other place.
    float stuck = 0.f, nearest = 1e9f;       // (v68) the nearest it has been to him on this try
    bool warp = false;
    int warps = 0;
    bool noLanding = false;                  // ... and found no place to leap to either
    V noWayAt;                               // where he stood then
};

// What the game is told this frame. Drive: previous point = where it stands, so it walks straight at the target.
struct Out {
    bool drive = false;
    V target;
    float speed = 0.f, yaw = 0.f;
    float rate = 1.f;                        // x its walking animation
    bool place = false;                      // put it at `at`
    V at;
    bool restore = false;                    // give it its own walk back (Body::prev, target, speed)
    bool toss = false;                       // v26: a snowball leaves its hand now
    Cue cue = Cue::None;
};

inline bool Harmless(const Body& b) { return b.st == St::Stagger || b.st == St::Recover; }
// The collision sphere overlaps Santa before the actual blow. Keep the
// parry check live during that overlap, but don't deal passive damage.
inline bool Preparing(const Body& b) {
    return b.engaged && (b.st == St::Alert || b.st == St::Chase || b.st == St::Windup ||
                         b.st == St::Throw || (b.st == St::Leap && !b.flying));
}
inline bool Danger(const Body& b) { return b.st == St::Windup || b.st == St::Lunge || b.st == St::Charge; }
// v24: the moment a swing turns its strike away.
inline bool Parryable(const Body& b) { return b.st == St::Lunge || ((b.st == St::Windup || b.st == St::Charge) && b.signalled); }

inline void Set(Body& b, St st, int& active) {
    const bool fights = st == St::Chase || st == St::Windup || st == St::Lunge || st == St::Charge || st == St::Throw;
    if (!fights) b.strikes = 0;
    if (st != St::Windup && st != St::Charge) b.charging = b.rushing = false;
    b.fixed = false;
    b.lastGap = 0.f;
    if (st != St::Stagger) b.open = false;
    b.signalled = false;
    if (b.token && !fights) { b.token = false; --active; }
    b.st = st;
    b.special = 0.f;
    b.warn = 0.f;
    b.t = 0.f;
    b.strikeWay = b.shorter = b.runAsk = false;
    b.wayAge = 0.f;
    b.hasWant = b.going = b.knocking = b.leapAsk = b.leapOk = b.tossed = false;
    b.leapTry = 0;
    b.blocked = 0.f;
}
// v38: a direction turned towards another by at most `by` radians.
inline V Turn(V from, V to, float by) {
    const float a = std::atan2(from.x, from.z), b = std::atan2(to.x, to.z);
    const float way = std::remainder(b - a, 6.2831853f), t = a + std::clamp(way, -by, by);
    return { std::sin(t), 0.f, std::cos(t) };
}
// v49: no way to him from here.
inline void CantReach(Body& b, V santa) {
    if (b.noWay <= 0.f) b.noLanding = false;
    b.noWay = kNoWay;
    b.noWayAt = santa;
    b.cant = std::max(b.cant, 0.31f);        // it starts looking for another way at once
}
inline void Want(Body& b, V p) { b.want = p; b.hasWant = true; b.probed = b.strikeWay = b.runAsk = false; }
inline void Crumb(Body& b) {
    if (b.nCrumbs > 0 && HDist(b.crumbs[b.nCrumbs - 1], b.pos) < 1.f && std::fabs(b.crumbs[b.nCrumbs - 1].y - b.pos.y) < kStep) return;
    if (b.nCrumbs == Body::kCrumbs) {        // thin out, the first one stays
        int k = 1;
        for (int i = 1; i < Body::kCrumbs; ++i) {
            if (i % 2 && !b.hops[i] && !(i + 1 < Body::kCrumbs && b.hops[i + 1])) continue;   // both ends of a leap stay
            b.hops[k] = b.hops[i];
            b.crumbs[k++] = b.crumbs[i];
        }
        b.nCrumbs = k;
        if (k == Body::kCrumbs) return;
    }
    b.hops[b.nCrumbs] = false;
    b.crumbs[b.nCrumbs++] = b.pos;
}
// Leaves its walk (`prev`, `target` and `speed` as the game has them now).
inline bool Engage(Body& b, V prev, V target, float speed) {
    if (b.engaged) return true;
    if (!b.floorKnown || b.noFloor) return false;
    b.prev = prev;
    b.target = target;
    b.speed = speed;
    b.engaged = true;
    b.hunt = 0.f;
    b.nCrumbs = 0;
    Crumb(b);
    return true;
}
// At once back where it left its path (Santa died).
inline Out Home(Body& b, int& active) {
    Out o;
    if (b.engaged) {
        o.place = o.restore = true;
        o.at = b.crumbs[0];
        b.pos = o.at;
        b.engaged = false;
    }
    Set(b, St::Patrol, active);
    b.flying = false;
    b.landStagger = b.cant = b.noWay = 0.f;
    b.rest = kRest;
    return o;
}
// A hit it survived (or a parry). The caller has engaged it.
inline void Stagger(Body& b, V santa, float seconds, float push, int& active) {
    if (b.flying) { b.landStagger = std::max(b.landStagger, seconds); return; }   // v26: once it is down
    Set(b, St::Stagger, active);
    b.away = HDir(santa, b.pos);
    b.staggerLen = seconds;
    b.push = push;
}

// A hit it survived. Fierce: its strikes go on, and it flinches only now and then, so quick swings alone can't hold it.
inline void TakeHit(Body& b, bool fierce, V santa, int& active) {
    if (!b.flying && std::fabs(santa.y - b.pos.y) >= kUneven && (b.noWay > 0.f || b.cant > 0.f || std::fabs(santa.y - b.pos.y) >= 1.5f)) CantReach(b, santa);   // v49: from up there
    if (!fierce || b.st == St::Recover) { Stagger(b, santa, kHitStagger, 1.2f, active); return; }
    if (Danger(b) || b.st == St::Stagger || b.flinchWait > 0.f) return;
    b.flinchWait = kFlinchRest;
    Stagger(b, santa, kFlinch, 0.6f, active);
}

inline void Fly(Body& b, V to) {
    b.flying = true;
    b.fly = 0.f;
    b.flyFrom = b.pos;
    b.leapTo = to;
    b.flyTime = 0.42f + 0.05f * HDist(b.pos, to) + 0.06f * std::fabs(to.y - b.pos.y);
}
// v67: it cannot get to him: it goes into the snow here and comes out of it there, `seconds` later (most of that it
// is still here, to be seen and shot). The way back is the same, like a leap's.
constexpr float kWarpAt = 0.82f;             // of the time: until then it is still at the old place
inline void Warp(Body& b, V to, float seconds) {
    if (b.nCrumbs + 2 <= Body::kCrumbs) {
        b.hops[b.nCrumbs] = false;
        b.crumbs[b.nCrumbs++] = b.pos;
        b.hops[b.nCrumbs] = true;
        b.crumbs[b.nCrumbs++] = to;
    }
    Fly(b, to);
    b.flyTime = std::max(0.2f, seconds);
    b.warp = true;
    ++b.warps;
    b.stuck = b.cant = b.noWay = b.blocked = 0.f;
    b.nearest = 1e9f;
    b.noLanding = b.leapAsk = b.hasWant = b.going = false;
}
inline V Arc(V a, V c, float u) {
    const float h = 0.7f + 0.55f * std::max(0.f, c.y - a.y);
    return { a.x + (c.x - a.x) * u, a.y + (c.y - a.y) * u + 4.f * h * u * (1.f - u), a.z + (c.z - a.z) * u };
}

// v49: how long Santa has stood where none of them gets to. A jump on the spot or a short lull doesn't start it again.
struct Perch {
    float t = 0.f, lull = 0.f;
    int throws = 0, leaps = 0;
    bool On() const { return t >= kPerch; }
    void Tick(bool outOfReach, bool struckAt, float dt) {
        if (outOfReach && !struckAt) { t += dt; lull = 0.f; return; }
        lull += dt;
        if (struckAt || lull > 1.5f) *this = {};
    }
};
inline bool OutOfReach(const Body& b, V santa) {
    return b.engaged && std::fabs(santa.y - b.pos.y) >= kUneven && (b.st == St::Throw || b.st == St::Leap || (b.st == St::Chase && b.cant > 0.3f));
}

// One frame. `reach` = the distance at which touching it hurts; `walk` = its own walking speed; prev / target / speed =
// the game's values now (used when it leaves its path); `active` = how many attack at the moment.
inline Out Tick(Body& b, const Rules& r, V santa, float reach, float walk, V prev, V target, float speed, int& active, float dt) {
    Out o;
    const bool paced = b.st == St::Alert || b.st == St::Windup || b.st == St::Recover || b.st == St::Throw || b.st == St::Leap;
    b.t += paced ? dt * r.pace : dt;
    b.rest = std::max(0.f, b.rest - dt);
    b.chargeWait = std::max(0.f, b.chargeWait - dt * r.pace);
    b.rushWait = std::max(0.f, b.rushWait - dt);
    b.flinchWait = std::max(0.f, b.flinchWait - dt);
    b.leapWait = std::max(0.f, b.leapWait - dt);
    b.shut = std::max(0.f, b.shut - dt);
    b.steady = std::max(0.f, b.steady - dt);
    b.floorAsk = std::max(0.f, b.floorAsk - dt);
    b.tossWait = std::max(0.f, b.tossWait - dt * r.pace);
    b.unseen = b.los ? 0.f : b.unseen + dt;
    if (b.engaged) b.hunt += dt;
    b.wayAge = std::max(0.f, b.wayAge - dt);
    b.noWay = std::max(0.f, b.noWay - dt);
    if (b.noWay > 0.f && (HDist(santa, b.noWayAt) > 1.f || std::fabs(santa.y - b.noWayAt.y) > 0.5f)) b.noWay = 0.f;
    const V to = HDir(b.pos, santa);
    const float d = HDist(b.pos, santa), dy = std::fabs(santa.y - b.pos.y);
    const auto ahead = [&](float s) { return V{ santa.x + r.vel.x * r.lead * s, santa.y, santa.z + r.vel.z * r.lead * s }; };   // v115: where he will be
    // v116: he is in the air and a strike that takes `takes` s would pass under him: not yet.
    const auto tooSoon = [&](float takes) { return r.Clash(takes) || (r.timed && takes < r.air && r.high + r.up * takes - 4.6f * takes * takes > reach * 0.62f); };
    // v118: how long a charge from here is wound up: the nearer, the longer, so that it is never there before `least`.
    const float onWay = r.runUp * r.Chase(walk);
    const auto windUp = [&](float v) { return std::max(r.StrikeTime(true, 0), (r.least - std::max(0.f, d - reach) / v) / std::max(0.3f, 1.f - onWay / v) * r.pace); };
    const auto rushTime = [&](float v) { const float w = windUp(v) / std::max(0.5f, r.pace); return w + std::max(0.f, d - reach - w * onWay) / v; };
    const float strikeTime = r.StrikeTime(false, 0) / std::max(0.5f, r.pace) + 0.12f;
    const auto hold = [&](V dir, float rate) {   // stands, with the target ahead so it never "arrives"
        o.drive = true;
        o.target = Add(b.pos, dir, 0.6f);
        o.speed = 0.f;
        o.yaw = Yaw(dir);
        o.rate = rate;
    };
    const auto walkTo = [&](V p, float v) {
        if (HDist(b.pos, p) < 0.05f) { hold(to, 0.5f); return; }
        o.drive = true;
        o.target = p;
        o.speed = v;
        o.yaw = Yaw(HDir(b.pos, p));
        o.rate = std::min(2.f, v / std::max(walk, 0.5f));
    };
    // v67: how long it has been after him and got nowhere.
    // v68: by progress, whatever it is doing. The first count only ran in the chase and fell again in every other
    // state: a hedgehog that noticed him, rushed, was stopped by an edge, went back and noticed him again never got
    // there. Now: it knows of him and is not near him; each metre nearer than it has yet been takes time off, all
    // other time counts.
    if (!r.on || b.flying || b.st == St::Stagger) {
    } else if (d <= reach + 2.5f) { b.stuck = 0.f; b.nearest = d; }
    else if (b.engaged || b.st != St::Patrol) {
        if (d > b.nearest + 3.f) b.nearest = d;                      // he went away: from here
        if (d < b.nearest - 1.f) { b.nearest = d; b.stuck = std::max(0.f, b.stuck - 1.5f); }
        else b.stuck += dt * (b.turn > 0.f && b.going ? 0.4f : b.blocked > 0.3f || b.noWay > 0.f || b.unseen > 1.f ? 1.6f : 1.f);   // v69: sooner where the scenery is in its way; v70: later while it is walking round it
    } else { b.stuck = std::max(0.f, b.stuck - 0.5f * dt); b.nearest = d; }
    const auto onLeash = [&](V p) { return SegDist(p, b.prev, b.target) <= r.Leash() + (b.rushing ? kRushLeash : 0.f); };

    const bool tries = r.jump || r.toss;     // v26
    if (b.flying) {
        const V way = HDir(b.flyFrom, b.leapTo);
        b.fly = std::min(1.f, b.fly + dt / b.flyTime);
        o.place = true;
        o.at = b.warp ? (b.fly < kWarpAt ? b.flyFrom : b.leapTo) : b.fly < 1.f ? Arc(b.flyFrom, b.leapTo, b.fly) : b.leapTo;
        b.pos = o.at;
        hold(way, 1.6f);
        if (b.fly < 1.f) return o;
        b.flying = false;
        if (b.warp) { b.warp = false; b.landStagger = std::max(b.landStagger, 0.7f); }   // it cannot strike at once
        if (b.st == St::Return) return o;
        Set(b, St::Leap, active);
        b.tossed = true;                     // = landed
        if (b.landStagger > 0.f) { const float s = b.landStagger; b.landStagger = 0.f; Stagger(b, santa, s, 0.f, active); }
        return o;
    }
    if (!r.on && b.engaged && b.st != St::Return) Set(b, St::Return, active);
    switch (b.st) {
    case St::Patrol: {
        if (!r.on || r.wait || (b.rest > 0.f && !r.again) || !b.floorKnown || b.noFloor || (!b.los && (!r.roused || r.guard > 0.f)) || d > r.sight || dy > (tries ? r.noticeUp : 2.5f)) break;
        const V facing = HDir(prev, target);
        const bool sees = r.roused || HDist(prev, target) < 0.05f || facing.x * to.x + facing.z * to.z > 0.5f || d < reach + 1.f ||
                          (r.noise >= 0 && d < HearAt(r.sight, r.noise, reach));   // v24
        if (!sees || (r.guard <= 0.f && SegDist(santa, prev, target) > r.Leash() + (r.toss ? 6.f : 2.f)) || !Engage(b, prev, target, speed)) break;
        Set(b, St::Alert, active);
        b.unseen = 0.f;                      // v114: (one that only heard him gave up again at once)
        hold(to, 0.5f);
        o.cue = Cue::Notice;
        break;
    }
    case St::Alert:
        hold(to, 0.5f);
        if (b.t >= r.alert) Set(b, St::Chase, active);
        break;
    case St::Chase: {
        if (b.special > 0.f) {
            b.special = std::max(0.f, b.special - dt);
            hold(to, .25f);
            break;
        }
        Crumb(b);
        if (r.guard > 0.f) {                 // v113: from its own path, along it
            if (b.token) { b.token = false; --active; }
            if (b.unseen > 3.f * r.patience || d > r.sight + 8.f || b.blocked > 2.5f) {
                Set(b, St::Return, active);
                hold(to, 0.5f);
                o.cue = Cue::GaveUp;
                break;
            }
            const bool level = dy < kUneven;
            const auto begin = [&](St st, float rate, Cue cue) { b.token = true; ++active; Set(b, st, active); hold(to, rate); o.cue = cue; };
            if (!r.deferAttack && !r.waits && b.los && (r.attackers <= 0 || active < r.attackers)) {
                const bool strikes = SegDist(Add(b.pos, to, r.lungeLen), b.prev, b.target) <= r.guard;   // v114: (at the end of its leash it only warned, for ever)
                if (level && d < reach + 0.9f && strikes && !tooSoon(strikeTime)) { begin(St::Windup, 2.2f, Cue::Warn); break; }
                // A charge only where it may get to him, and only when the rays have found the floor there; else it throws.
                const bool inside = level && b.wayAge <= 0.f && SegDist(santa, b.prev, b.target) <= r.guard + kRushLeash + 0.5f;
                const bool rushes = r.rush > 0 && b.rushWait <= 0.f && d < r.rushFrom;
                if (inside && (rushes || (r.fierce && b.chargeWait <= 0.f && d < kChargeFrom)) && d > reach + r.chargeMin && !tooSoon(rushTime(rushes ? r.Rush(walk) : r.Charge(walk)))) {
                    if (!(b.hasWant && b.strikeWay)) { Want(b, Add(b.pos, to, std::min(4.f, d - reach))); b.strikeWay = true; b.going = false; }
                    if (!b.probed) { hold(to, 0.5f); break; }       // a frame or two
                    b.hasWant = b.strikeWay = false;
                    if (b.wantOk) {
                        begin(St::Windup, 2.6f, Cue::Charge);
                        b.charging = true;
                        b.rushing = rushes;
                        b.chargeWait = kChargeRest;
                        b.warn = windUp(rushes ? r.Rush(walk) : r.Charge(walk));
                        if (rushes) b.rushWait = r.rushRest > 0.f ? r.rushRest : RushRest(r.rush);
                        break;
                    }
                    b.wayAge = 1.5f;                                 // a gap or a wall: it asks again later
                }
                if (r.toss && !r.hush && b.tossWait <= 0.f && d > (inside && b.wayAge <= 0.f && (strikes || d > reach + 0.9f) ? r.tossNear : 1.f) && d < r.tossFrom) {
                    begin(St::Throw, 0.4f, Cue::Aim);
                    b.tossWait = r.TossPause();
                    break;
                }
            }
            if (b.strikeWay) b.hasWant = b.strikeWay = false;
            // Where it stands: the place on its path nearest to him, and a few steps up and down there while he is far.
            const float ax = b.target.x - b.prev.x, az = b.target.z - b.prev.z, long2 = ax * ax + az * az, length = std::sqrt(long2);
            float u = long2 > 0.01f ? std::clamp(((santa.x - b.prev.x) * ax + (santa.z - b.prev.z) * az) / long2, 0.f, 1.f) : 0.f;
            if (length > 1.5f && d > 6.f) {
                const float steps = std::min(1.8f, length * 0.35f) / length;
                u = std::clamp(u, steps, 1.f - steps) + (std::sin(b.hunt * 1.3f + b.side) > 0.f ? steps : -steps);
            }
            const V post{ b.prev.x + ax * u, b.prev.y + (b.target.y - b.prev.y) * u, b.prev.z + az * u };
            const float pace = std::clamp(walk * 1.6f, 1.8f, 3.6f), off = HDist(b.pos, post);
            if (off < 0.35f) { b.hasWant = b.going = false; b.blocked = 0.f; hold(to, 0.5f); break; }
            if (SegDist(b.pos, b.prev, b.target) < 0.3f) { b.hasWant = b.going = false; b.blocked = 0.f; walkTo(post, pace); o.yaw = Yaw(to); break; }   // the game walks it here itself: there is floor
            if (b.hasWant && b.probed) { b.hasWant = false; b.going = b.wantOk; if (b.wantOk) b.go = b.want; }   // thrown or run off it: back, where there is floor
            if (!b.hasWant) Want(b, Add(b.pos, HDir(b.pos, post), std::min(1.5f, off)));
            if (b.going && HDist(b.pos, b.go) > 0.05f) { b.blocked = 0.f; walkTo(b.go, pace); }
            else { b.blocked += dt; hold(to, 0.5f); }
            break;
        }
        const float from = SegDist(santa, b.prev, b.target);
        const bool stays = tries && b.los && d < r.tossFrom + 1.f && from < r.Leash() + 8.f && (r.toss || b.cant < 6.f * r.patience);   // v26: it has other ways
        b.rounding = std::max(0.f, b.rounding - dt);
        if (b.hunt >= r.commit && b.rounding <= 0.f && (b.unseen > 3.f * r.patience || (!stays && (from > r.Leash() + 3.f || b.blocked > 2.5f * r.patience)))) {   // v62: not before it has tried for a while
            Set(b, St::Return, active);
            hold(to, 0.5f);
            o.cue = Cue::GaveUp;
            break;
        }
        bool back = false;
        // v49: up or down to him, a strike first asks the rays for its way. Without one it looks for another way, instead of
        // warning and resting below him for ever.
        const bool close = d < reach + 0.9f && dy < 1.5f, uneven = dy >= kUneven;
        if (dy < kUneven) b.noWay = 0.f;
        if (close && uneven && b.noWay <= 0.f) {
            if (b.hasWant && b.strikeWay && b.probed) {
                b.hasWant = b.strikeWay = false;
                b.wayOk = b.wantOk;
                b.wayAge = 0.5f;
                if (!b.wayOk) CantReach(b, santa);
            } else if (b.wayAge <= 0.f && !(b.hasWant && b.strikeWay)) { Want(b, Add(b.pos, to, std::max(0.3f, d - 0.1f))); b.strikeWay = true; b.going = false; }
        } else if (b.strikeWay) b.hasWant = b.strikeWay = false;
        if (tries) {
            const bool stuck = b.noWay > 0.f || (b.los || (dy >= 1.5f && b.unseen < 1.5f)) && (dy >= 1.5f || b.blocked > 0.1f || from > r.Leash() + 3.f);
            b.cant = stuck ? b.cant + dt : std::max(0.f, b.cant - 2.f * dt);
            if (stuck && b.token && b.cant > 0.3f) { b.token = false; --active; }
            if (b.leapOk && r.deferAttack) { hold(to,.3f); break; }
            if (b.leapOk) {
                const V landing = b.leapTo;
                Set(b, St::Leap, active);
                b.leapTo = landing;
                hold(HDir(b.pos, landing), 0.2f);
                o.cue = Cue::Crouch;
                break;
            }
            if (r.jump && stuck && !b.leapAsk && b.cant > r.leapAfter && b.leapWait <= 0.f && b.nCrumbs + 2 <= Body::kCrumbs) { b.leapAsk = true; b.leapTry = 0; }
            const bool onTheWay = r.tossNear > 0.f && d > r.tossNear;   // v58
            if (!r.deferAttack && !r.hush && r.toss && ((stuck && b.cant > r.tossAfter) || onTheWay) && b.los && b.tossWait <= 0.f && !b.leapAsk && d > 1.f && d < r.tossFrom && (b.token || r.attackers <= 0 || active < r.attackers)) {
                if (!b.token) { b.token = true; ++active; }
                Set(b, St::Throw, active);
                b.tossWait = r.TossPause();
                hold(to, 0.4f);
                o.cue = Cue::Aim;
                break;
            }
            // Too high or too low to leap: it keeps the distance from which it can throw.
            const float up = santa.y - b.pos.y;
            const bool climb = r.jump && !(b.noWay > 0.f && b.noLanding) && up < r.leapUp + 0.6f && up > -r.leapDown - 0.6f;
            const bool below = uneven && !climb && stuck && b.cant > 0.3f;   // v49: nothing to do here but to be hit
            if (r.toss && b.los && below && d >= kKeepOff && d < r.tossFrom) { b.hasWant = b.going = false; hold(to, 0.5f); break; }
            back = (below && d < kKeepOff) || (r.toss && !b.los && b.unseen > 0.4f && dy >= 1.5f);   // under the ledge it can't see him: back until it does
            if (stuck && (b.leapAsk || from > r.Leash() + 3.f)) { hold(to, 0.5f); b.blocked += dt; break; }
        }
        // A turn is taken from further out than where the others wait, or a lone one would wait for ever.
        const bool rush = r.rush > 0 && b.rushWait <= 0.f;   // v38
        const float turnFrom = std::max(reach + 2.6f, rush ? r.rushFrom : r.fierce ? kChargeFrom : 0.f);
        if (!b.token && !r.waits && (!tries || b.cant <= 0.3f) && d < turnFrom && (r.attackers <= 0 || active < r.attackers)) { b.token = true; ++active; }
        else if (b.token && d > std::max(reach + 4.f, rush ? r.rushFrom + 2.f : r.fierce ? kChargeFrom + 2.f : 0.f)) { b.token = false; --active; }
        if (r.clear > 0.f && d < reach + r.clear) back = true;   // v120
        if (r.deferAttack && b.token && close && !back) { hold(to,.3f); break; }
        if (b.token && close && !(r.deferAttack && back) && !tooSoon(strikeTime) && (!uneven || (b.wayOk && b.wayAge > 0.f && b.noWay <= 0.f))) {
            Set(b, St::Windup, active);
            hold(to, 2.2f);
            o.cue = Cue::Warn;
            break;
        }
        const bool runs = !r.deferAttack && rush && b.token && b.los && d > reach + r.chargeMin && d < r.rushFrom && dy < 1.f && !tooSoon(rushTime(r.Rush(walk)));
        const bool charges = !r.deferAttack && r.fierce && b.token && b.chargeWait <= 0.f && b.los && d > reach + r.chargeMin && d < kChargeFrom && dy < 1.f && !tooSoon(rushTime(r.Charge(walk)));
        bool free = r.least <= 0.f || b.shut <= 0.f;
        if (r.least > 0.f && free && (runs || charges)) {    // v118: a sign never lies: whether it can run at all is asked first
            if (!(b.hasWant && b.runAsk)) { Want(b, Add(b.pos, to, std::min(4.f, d - reach))); b.runAsk = true; b.going = false; }
            if (!b.probed) { hold(to, 0.5f); break; }        // a frame or two
            b.hasWant = b.runAsk = false;
            free = b.wantOk;
            if (!free) b.shut = 1.2f;                        // an edge or a wall: it goes on, leaps, throws
        } else if (b.runAsk) b.hasWant = b.runAsk = false;
        if (runs && free) {
            Set(b, St::Windup, active);
            b.charging = b.rushing = true;
            b.rushWait = r.rushRest > 0.f ? r.rushRest : RushRest(r.rush);
            b.chargeWait = kChargeRest;
            b.warn = windUp(r.Rush(walk));
            hold(to, 2.6f);
            o.cue = Cue::Charge;
            break;
        }
        if (charges && free) {
            Set(b, St::Windup, active);
            b.charging = true;
            b.chargeWait = kChargeRest;
            b.warn = windUp(r.Charge(walk));
            hold(to, 2.6f);
            o.cue = Cue::Charge;
            break;
        }
        if (b.strikeWay && b.hasWant) { hold(to, 0.5f); break; }   // a frame or two
        if (b.hasWant && b.probed) {
            b.hasWant = false;
            b.going = b.wantOk;
            if (b.wantOk) {
                b.go = b.want; b.blocked = 0.f;
                if (b.turn > 0.f) { b.rounding = 3.f; if (b.turnHold <= 0.f) { b.turnHold = 0.7f; ++b.rounds; } b.turnKeep = b.turn; b.turnFlips = 0; }
                else b.turnKeep = 0.f;
            } else if (r.weave > 0.f && b.steady <= 0.f && !back && d > reach + 2.f) b.steady = 0.7f;   // v119: it was the step aside that had no floor
            else if (!back && dy < kUneven && (b.wantWall || !r.jump)) {   // on his floor, and a thing in the way (or an edge and it cannot leap): a climb or a leap is another matter
                if (b.turnSide == 0.f) b.turnSide = b.side;
                if (b.turn <= 0.f && b.turnKeep > 0.f) b.turn = b.turnKeep;        // the straight way is still shut: on along it
                else b.turn += 0.70f;                                               // 40 degrees further round
                if (b.turn > 2.5f) {                                                // nothing on this side: the other
                    b.turn = 0.70f; b.turnKeep = 0.f; b.turnSide = -b.turnSide;
                    if (++b.turnFlips >= 2) { b.turn = 0.f; b.turnFlips = 0; }       // shut in: wait (and the warp is its way out)
                }
                b.turnHold = 0.f;
            }
        }
        if (b.turn > 0.f && b.going && b.turnHold > 0.f && (b.turnHold -= dt) <= 0.f) b.turn = 0.f;   // look straight again
        if (dy >= kUneven) b.turn = b.turnKeep = 0.f;
        const V lands = r.timed && r.air > 0.15f ? ahead(r.air) : santa;   // v116: that is where it runs
        const float gap = r.timed && r.air > 0.15f ? HDist(b.pos, lands) : d;
        const float step = back ? 1.2f : std::min(1.5f, gap - (b.token || b.cant > 0.f ? reach + 0.5f : reach + 2.f));   // out of reach: keep trying the way
        if (step < 0.25f) { b.hasWant = b.going = false; b.blocked = 0.f; hold(to, 0.5f); break; }
        // v62: while another has the turn it doesn't queue up behind it: it makes for a place to his side.
        V aim = back ? to : HDir(b.pos, lands);
        if (!back && !b.token && r.flank > 0.f && d > reach + 3.f) {
            const V beside{ santa.x + to.z * b.side * r.flank, santa.y, santa.z - to.x * b.side * r.flank };
            aim = HDir(b.pos, beside);
        }
        // v66: roused from afar it does not run down a straight line into the next shot: it weaves, less as it nears.
        if (r.roused && !back && d > 12.f) {
            const float a = std::sin(b.hunt * 2.3f + b.side) * 0.65f * std::min(1.f, (d - 12.f) / 8.f) * b.side;
            const float cs = std::cos(a), sn = std::sin(a);
            aim = V{ aim.x * cs - aim.z * sn, 0.f, aim.x * sn + aim.z * cs };
        }
        // v119: the small ones hop to and fro as they come: a moving mark.
        if (r.weave > 0.f && b.steady <= 0.f && !back && d > reach + 2.f && b.turn <= 0.f) {
            const float a = std::sin(b.hunt * 5.2f + b.side) * r.weave, cs = std::cos(a), sn = std::sin(a);
            aim = V{ aim.x * cs - aim.z * sn, 0.f, aim.x * sn + aim.z * cs };
        }
        if (b.turn > 0.f && !back) {
            const float a = b.turn * b.turnSide, cs = std::cos(a), sn = std::sin(a);
            aim = V{ aim.x * cs - aim.z * sn, 0.f, aim.x * sn + aim.z * cs };
        }
        const V p = Add(b.pos, aim, back ? -step : step);
        if (!onLeash(p)) b.going = false;
        else if (!b.hasWant) Want(b, p);
        if (b.going) walkTo(b.go, r.Chase(walk));
        else { b.blocked += dt; hold(to, 0.5f); }
        break;
    }
    case St::Windup: {
        const float length = b.warn > 0.f ? b.warn : r.StrikeTime(b.charging, b.strikes);
        const float commit = r.platformCombat ? length - std::min(length * .65f, .22f * r.pace) : length - (kWindup - kAim);
        // v118: when it would be there if it ran now, and what keeps it: it was not seen for long enough (he came nearer), he
        // is in the air, or somebody else is there just before. It waits, bowed and ready, at most `holds` s.
        const float way = b.charging && r.least > 0.f ? std::max(0.f, d - reach) / (b.rushing ? r.Rush(walk) : r.Charge(walk)) : 0.f, since = b.t / std::max(0.5f, r.pace);
        const bool early = since + way < r.least, up = r.air > 0.f && std::max(0.f, d - reach * 0.5f) / (b.rushing ? r.Rush(walk) : r.Charge(walk)) < r.air - 0.04f;
        const bool waits = b.charging && r.least > 0.f && (early || (b.t < length + r.holds * r.pace && (up || r.Behind(way))));
        if (b.charging && r.least > 0.f) {
            const float left = std::max({ (length - b.t) / std::max(0.5f, r.pace) + way, r.least - since, up && b.t > length - 0.2f ? r.air : 0.f });
            if (!b.signalled && left <= r.chargeSign) { b.signalled = true; o.cue = Cue::Strike; }
        }
        if (b.charging) {
            if (b.t < (r.platformCombat ? commit : std::max(kChargeAim, commit))) {
                if (r.runUp <= 0.f || dy >= kUneven || d < reach + 1.5f) { hold(to, 2.6f); break; }
                if (b.hasWant && b.probed) { b.going = b.wantOk && onLeash(b.want); if (b.going) b.go = b.want; b.hasWant = b.strikeWay = false; }   // v118: it comes on, from one checked point to the next
                if (!b.hasWant) { Want(b, Add(b.pos, to, 1.f)); b.strikeWay = true; }
                if (b.going && HDist(b.pos, b.go) > 0.05f) { walkTo(b.go, onWay); o.yaw = Yaw(to); o.rate = 2.f; } else hold(to, 2.6f);
                break;
            }
            if (b.strikeWay) b.hasWant = b.strikeWay = b.going = false;
            if (!b.hasWant) {
                b.dir = HDir(b.pos, ahead(std::min(0.6f, std::max(0.f, d - reach) / (b.rushing ? r.Rush(walk) : r.Charge(walk)))));
                b.left = d + r.past;
                Want(b, Add(b.pos, b.dir, 2.f));
            }
            hold(b.dir, 2.6f);
            if (b.t < length) break;
            if (waits) {                     // like the raven with its wings up
                b.dir = to;
                b.left = d + r.past;
                if (b.probed) Want(b, Add(b.pos, b.dir, 2.f));
                break;
            }
            const bool ok = b.probed && b.wantOk && onLeash(b.want);
            const V go = b.want;
            const bool heard = b.signalled && r.least > 0.f;
            Set(b, ok ? St::Charge : St::Chase, active);
            b.signalled = ok && heard;               // v118: once is enough
            if (!ok) b.shut = 1.2f;
            if (!ok && dy >= kUneven) CantReach(b, santa);
            if (ok) { b.go = go; walkTo(b.go, b.rushing ? r.Rush(walk) : r.Charge(walk)); }
            break;
        }
        if (r.fierce && !b.signalled && b.t >= length - r.Sign()) { b.signalled = true; o.cue = Cue::Strike; }
        if (b.t < commit) {
            if (r.press <= 0.f || dy >= kUneven || d < reach * 0.7f) { hold(to, 2.2f); break; }
            // v115: it comes on while it winds up, from one checked point to the next.
            if (b.hasWant && b.probed) { b.going = b.wantOk && onLeash(b.want); if (b.going) b.go = b.want; b.hasWant = b.strikeWay = false; }
            if (!b.hasWant) { Want(b, Add(b.pos, to, std::min(1.f, d - reach * 0.5f))); b.strikeWay = true; }
            if (b.going && HDist(b.pos, b.go) > 0.05f) { walkTo(b.go, r.Chase(walk) * r.press); o.yaw = Yaw(to); o.rate = 2.2f; } else hold(to, 2.2f);
            break;
        }
        if (b.strikeWay) b.hasWant = b.strikeWay = b.going = false;
        if (!b.hasWant) {                    // from here the direction is fixed: step aside
            const float far_ = r.lungeLen + r.lead * std::min(1.2f, 0.2f * HDist({}, r.vel));
            b.dir = HDir(b.pos, ahead((length - b.t) / std::max(0.5f, r.pace) + std::max(0.f, d - reach) / r.Lunge(walk)));
            b.lungeTo = Add(b.pos, b.dir, far_);
            Want(b, b.lungeTo);
        } else if (b.probed && !b.wantOk && !b.shorter && dy < kUneven) {   // v49: an edge or a wall right behind him: the same way, not as far
            b.shorter = true;
            b.lungeTo = Add(b.pos, HDir(b.pos, b.lungeTo), HDist(b.pos, b.lungeTo) * 0.45f);
            Want(b, b.lungeTo);
        }
        hold(HDir(b.pos, b.lungeTo), 2.2f);
        if (b.t < length) break;
        const bool ok = b.probed && b.wantOk && onLeash(b.want);
        const V go = b.want;
        Set(b, ok ? St::Lunge : St::Recover, active);
        if (ok) { b.go = go; walkTo(b.go, r.Lunge(walk)); }
        else if (dy >= kUneven) { Set(b, St::Chase, active); CantReach(b, santa); }
        break;
    }
    case St::Lunge:
        walkTo(b.go, r.Lunge(walk));
        if (b.t >= kLunge || HDist(b.pos, b.go) < 0.1f) {
            const int done = b.strikes + 1;
            const int limit = r.chainLimit > 0 ? std::min(b.combo, r.chainLimit) : b.combo;
            const bool follow = !r.platformCombat || (b.los && b.dir.x*to.x + b.dir.z*to.z > .25f && d < reach + 1.2f);
            if (r.fierce && follow && !r.deferAttack && done < limit && d < reach + 2.2f && dy < 1.5f) {
                Set(b, St::Windup, active);
                b.strikes = done;
                hold(to, 2.2f);
                o.cue = Cue::Warn;
            } else { Set(b, St::Recover, active); hold(to, 0.3f); }
        }
        break;
    case St::Charge: {   // v24: straight on, from one checked point to the next
        const float v = b.rushing ? r.Rush(walk) : r.Charge(walk);
        b.left -= v * dt;
        if (b.rushing && !b.fixed) {         // v38: after him, until it is close
            // v39 in the hunt it goes by time: from a Santa who runs away it doesn't turn its eyes too early.
            const float closing = b.lastGap > 0.f ? std::max(0.5f, (b.lastGap - d) / std::max(dt, 1e-4f)) : v;
            b.lastGap = d;
            if ((r.run > 0.f ? d - reach < closing * r.fix : d - reach < kRushFix) || dy > 1.5f) b.fixed = true;
            else { b.dir = Turn(b.dir, r.lead > 0.f ? HDir(b.pos, ahead(std::min(0.6f, std::max(0.f, d - reach) / v))) : to, r.rushTurn * dt); b.left = d + r.past; }
        }
        const float ahead = (santa.x - b.pos.x) * b.dir.x + (santa.z - b.pos.z) * b.dir.z;
        if (!b.signalled && ahead > 0.f && ahead - reach < (r.least > 0.f ? std::max(v, v + (r.vel.x * -b.dir.x + r.vel.z * -b.dir.z)) : v) * r.chargeSign) { b.signalled = true; o.cue = Cue::Strike; }
        if (b.hasWant && b.probed) {
            b.hasWant = false;
            if (b.wantOk && onLeash(b.want)) b.go = b.want;
            else if (HDist(b.pos, b.go) < 0.3f) {
                const bool hitWall = b.wantWall;
                if (hitWall) { Set(b, St::Stagger, active); b.away = { -b.dir.x, 0.f, -b.dir.z }; b.staggerLen = kDizzy; b.push = 0.f; o.cue = Cue::Wall; }
                else if (dy >= kUneven) { Set(b, St::Chase, active); CantReach(b, santa); }   // v49: a ledge, not a rest below it
                else Set(b, St::Recover, active);
                hold(b.dir, 0.3f);
                break;
            }
        }
        if (b.left <= 0.f || b.t > (b.rushing ? (r.run > 0.f ? 4.f : 3.f) : 2.f)) { const bool rushed = b.rushing; Set(b, St::Recover, active); if (rushed) b.t = -kRushOpen; hold(b.dir, 0.3f); break; }
        if (!b.hasWant && (HDist(b.pos, b.go) < 1.6f || (b.rushing && !b.fixed))) Want(b, Add(b.pos, b.dir, 2.6f));
        if (HDist(b.pos, b.go) < 0.05f) hold(b.dir, 2.f);
        else walkTo(b.go, v);
        break;
    }
    case St::Leap:                           // v26: crouches, leaps, catches its breath
        if (b.tossed) {
            hold(to, 0.3f);
            if (b.t >= kLanded + r.extraLanding) Set(b, St::Chase, active);
            break;
        }
        hold(HDir(b.pos, b.leapTo), 0.2f);
        if (b.t < r.crouch) break;
        b.hops[b.nCrumbs] = false;           // the way back: here, then the landing place
        b.crumbs[b.nCrumbs++] = b.pos;
        b.hops[b.nCrumbs] = true;
        b.crumbs[b.nCrumbs++] = b.leapTo;
        b.cant = 0.f;
        Fly(b, b.leapTo);
        break;
    case St::Throw:
        hold(to, b.tossed ? 0.5f : 1.8f);
        if (!b.tossed && b.t >= kTossWarn + r.extraToss) { b.tossed = true; o.toss = b.los; }
        if (b.t >= kTossEnd + r.extraToss) {
            if (b.token) { b.token = false; --active; }
            Set(b, St::Chase, active);
        }
        break;
    case St::Recover:
        hold(to, 0.3f);
        if (b.t >= (r.fierce ? kOpen : kRecover) + r.extraRecovery) Set(b, St::Chase, active);
        break;
    case St::Stagger:
        if (b.push > 0.f) {
            const V p = Add(b.pos, b.away, b.push);
            b.push = 0.f;
            if (onLeash(p)) Want(b, p);
        } else if (b.hasWant && b.probed) {
            b.hasWant = false;
            if (b.wantOk) { b.knocking = true; b.knockT = 0.f; b.knockFrom = b.pos; b.knockTo = b.want; }
        }
        if (b.knocking) {
            b.knockT = std::min(1.f, b.knockT + dt / 0.15f);
            o.place = true;
            o.at = { b.knockFrom.x + (b.knockTo.x - b.knockFrom.x) * b.knockT, b.knockFrom.y + (b.knockTo.y - b.knockFrom.y) * b.knockT,
                     b.knockFrom.z + (b.knockTo.z - b.knockFrom.z) * b.knockT };
            b.pos = o.at;
            b.knocking = b.knockT < 1.f;
        }
        hold({ -b.away.x, 0.f, -b.away.z }, 0.02f);
        if (b.t >= b.staggerLen) Set(b, r.on ? St::Chase : St::Return, active);
        break;
    case St::Return: {
        if (r.again && b.los && b.t > 0.5f && !r.wait && SegDist(santa, b.prev, b.target) <= (r.guard > 0.f ? r.tossFrom : r.Leash() + 2.f)) {   // v114
            Set(b, St::Chase, active);
            b.hunt = b.unseen = 0.f;
            hold(to, 0.5f);
            break;
        }
        while (b.nCrumbs > 1 && HDist(b.pos, b.crumbs[b.nCrumbs - 1]) < 0.35f) {
            const bool hop = b.hops[--b.nCrumbs];
            if (hop) { Fly(b, b.crumbs[b.nCrumbs - 1]); hold(HDir(b.pos, b.leapTo), 0.2f); return o; }
        }
        const V c = b.crumbs[b.nCrumbs - 1];
        if ((b.nCrumbs == 1 && HDist(b.pos, c) < walk * dt + 0.05f) || b.t > 20.f) {
            o = Home(b, active);
            o.cue = Cue::Home;
            break;
        }
        walkTo(b.nCrumbs == 1 ? c : Add(c, HDir(b.pos, c), 0.5f), walk);
        break;
    }
    }
    return o;
}

// v26: one place to land: is there room, from where it stands now, to leap to? Further each time; v49: in five directions.
template <class Ray> void TryLanding(Body& b, V santa, const Rules& rules, float d, Ray&& ray) {
    float hit = 0.f;
    const V down{ 0.f, -1.f, 0.f };
    // v49: straight at him first, then a little and further to either side.
    static constexpr float turn[] = { 0.f, 0.35f, -0.35f, 0.7f, -0.7f };
    const int steps = int((rules.leapFar - 1.25f) / 0.5f) + 1, way = b.leapTry / steps;
    const float ground = b.pos.y - b.floorOff, len = 1.25f + 0.5f * float(b.leapTry % steps);
    const V ahead = HDir(b.pos, santa);
    const float c = std::cos(turn[way]), n = std::sin(turn[way]);
    const V dir{ ahead.x * c - ahead.z * n, 0.f, ahead.z * c + ahead.x * n }, at = Add(b.pos, dir, len);
    const bool last = ++b.leapTry >= steps * 5;
    if (last) {
        b.leapAsk = false;
        b.leapWait = rules.leapRest;
        if (d + 1.f <= rules.leapFar) { b.noLanding = true; b.noWay = kNoWay; b.noWayAt = santa; }   // looked all around him: a place like that has none
    }
    float top = rules.leapUp + 1.3f;          // above its ground: as high as the ceiling lets it
    const int up = ray(V{ b.pos.x, ground + 0.9f, b.pos.z }, V{ 0.f, 1.f, 0.f }, top - 0.9f, hit);
    if (up < 0) return;
    if (up == 1) top = 0.9f + hit - 0.3f;
    if (top < 1.6f) return;
    if (ray(V{ b.pos.x, ground + top, b.pos.z }, dir, len + 0.6f, hit) != 0) return;   // something in the way
    float y0 = 0.f;
    const float side[5][2] = { { 0.f, 0.f }, { 0.6f, 0.f }, { -0.6f, 0.f }, { 0.f, 0.6f }, { 0.f, -0.6f } };
    for (int i = 0; i < 5; ++i) {        // solid and even, with room to stand
        if (ray(V{ at.x + side[i][0], ground + top, at.z + side[i][1] }, down, top + rules.leapDown, hit) != 1) return;
        const float y = ground + top - hit;
        if (i == 0) y0 = y;
        else if (std::fabs(y - y0) > 0.3f) return;
    }
    const float rise = y0 - ground;
    if (std::fabs(rise) < 0.6f) {        // level: only over a gap
        bool gap = false;
        for (float k = 0.4f; k < len && !gap; k += 0.4f)
            gap = ray(V{ b.pos.x + dir.x * k, ground + 1.2f, b.pos.z + dir.z * k }, down, 1.2f + kStep + 0.3f, hit) == 0;
        if (!gap) return;
    }
    if (rise > rules.leapUp || rise < -rules.leapDown || rise > top - 1.f) return;
    const V landing{ at.x, y0 + b.floorOff, at.z };
    if (std::fabs(rise) < kUneven && std::fabs(santa.y - landing.y) >= kUneven && HDist(landing, santa) < 3.f) return;   // v49: only past him, still below
    const float was = d + 2.f * std::fabs(santa.y - b.pos.y), now = HDist(landing, santa) + 2.f * std::fabs(santa.y - landing.y);
    if (now > was - 0.5f || HDist(landing, santa) < rules.landOff) return;                       // no closer, or right on top of him
    b.leapTo = landing;
    b.leapOk = true;
    b.noLanding = b.leapAsk = false;
}

// The rays it needs now. ray(from, unit direction, length, distance) = 1 hit, 0 nothing, -1 can't ask. True = it used some.
template <class Ray> bool Probe(Body& b, V santa, const Rules& rules, Ray&& ray) {
    const float sight = rules.sight;
    const float d = HDist(b.pos, santa);
    bool used = false;
    float hit = 0.f;
    const V down{ 0.f, -1.f, 0.f };
    if (!b.floorKnown && !b.noFloor && d < sight + 5.f) {
        used = true;
        const int r = ray(V{ b.pos.x, b.pos.y + 1.f, b.pos.z }, down, 2.5f, hit);
        if (r == 1) { b.floorOff = hit - 1.f; b.floorKnown = true; }
        if (r == 0 || (r == 1 && std::fabs(b.floorOff) > 0.6f)) b.noFloor = true;   // in the air, or on something that moves
    }
    // v119: it was asked just once, wherever it was at that moment: over a gap or a step, and it never left its path again.
    if (b.noFloor && !b.rooted && rules.askFloor && b.st == St::Patrol && b.floorAsk <= 0.f && d < sight + 5.f) {
        const int r = ray(V{ b.pos.x, b.pos.y + 1.f, b.pos.z }, down, 2.5f, hit);
        const bool yes = r == 1 && std::fabs(hit - 1.f) <= 0.6f;
        b.floorYes = yes ? b.floorYes + 1 : 0;
        b.floorAsk = yes ? 0.35f : 0.9f;
        if (b.floorYes >= 3) { b.floorOff = hit - 1.f; b.floorKnown = true; b.noFloor = false; b.floorYes = 0; }
        return true;
    }
    if (b.noFloor || !b.floorKnown) return used;
    if (b.flying) return used;
    if (b.leapAsk) {                         // a few a call, so it isn't left standing for long
        for (int i = 0; i < 3 && b.leapAsk; ++i) TryLanding(b, santa, rules, d, ray);
        return true;
    }
    if (b.st != St::Patrol || d < sight + 1.f) {
        used = true;
        const V from{ b.pos.x, b.pos.y + 1.f, b.pos.z };
        const float dx = santa.x - from.x, dy = santa.y + 0.9f - from.y, dz = santa.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
        const int r = l > 0.1f ? ray(from, V{ dx / l, dy / l, dz / l }, l, hit) : 0;
        b.los = r == 0 || (r == 1 && hit >= l - 0.3f);
    } else b.los = false;
    if (b.hasWant && !b.probed) {
        used = true;
        b.probed = true;
        b.wantOk = b.wantWall = false;
        const V dir = HDir(b.pos, b.want);
        const float l = HDist(b.pos, b.want);
        float ground = b.pos.y - b.floorOff;
        const float start = ground;
        for (float part : { 0.34f, 0.67f, 1.f }) {   // the floor along the way too: no gaps
            const V at = Add(b.pos, dir, l * part);
            if (ray(V{ at.x, ground + 1.2f, at.z }, down, 1.2f + kStep + 0.3f, hit) != 1) return true;
            const float y = ground + 1.2f - hit;
            if (std::fabs(y - ground) > kStep) return true;
            ground = y;
        }
        if (l > 0.05f && ray(V{ b.pos.x, start + 0.9f, b.pos.z }, dir, l + 0.4f, hit) != 0) { b.wantWall = true; return true; }   // a wall
        b.wantOk = true;
        b.want.y = ground + b.floorOff;
    }
    return used;
}

} // namespace scit::gameplay::brain
