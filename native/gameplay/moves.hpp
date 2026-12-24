#pragma once
// New moves, all live and switchable:
//  - Dash (Mega Man X style): RB / Left Shift. A burst at a fixed speed (2.2x the live run speed, so Santa
//    speed scales it too) along Santa's facing for as long as the button is held (0.12..0.5 s). Jumping or
//    running off a ledge during a dash keeps the dash speed in the air until landing while forward is held
//    (dash-jump). One air dash per jump: level, no gravity, 0.32 s. Walls stop it (PhysX sweep).
//  - Bounce kills: landing on a creature from above defeats it (the game's own "consumed" bit, so it comes
//    back on respawn like pickups) and bounces Santa with his double jump back.
//  - Gift finder: LB / Tab. An uncollected present (hidden ones first, or the nearest): HUD arrow + distance.
//
// Engine hooks:
//  - PhysX capsule controller move() (vtable found by shape, as in the old santa-patcher): the dash
//    displacement, and a count of Santa's physics steps (the camera's smooth follow advances with it).
//  - The enemy hit test call (E8 at 0x427272): a hit from above on a creature becomes a stomp.
#include <windows.h>
#include <Xinput.h>

#include <cstdint>
#include <vector>

namespace scit::gameplay::moves {

WORD HiddenPadButtons();                     // v19.4: jump buttons of the game that carry a move of the mod
void Install();                              // startup, known build only
void OnPad(const XINPUT_GAMEPAD& raw);       // XInput hook, raw state (game thread)
XINPUT_GAMEPAD PadRaw();
void OnSchemeInput(uint32_t* out);
bool CanStrafe();                    // v45: nothing else moves Santa (lock-on, a ledge, a hit, a bubble)           // after each of the game's control schemes (game thread)
// Experimental moves: called on a jump press (pad A / keyboard) before the game sees it. True = the press was
// used (hanging -> climb, wall run / wall contact -> kick off) and must not reach the game or the jump buffer.
bool OnJumpPress();

// The clip a move wants this frame (anim_player.cpp asks every animation update). clip -1 = none;
// stock_state >= 0 = play the game's own clip for that locomotion state instead (1 = the run).
struct AnimRequest { int clip = -1; uint32_t serial = 0; float phase = 0.f; float length = 0.3f; int stock_state = -1;
                     int ledge = -1;            // v19.1: a santa_anim::LedgeClip (clip is the older one, should it be missing)
                     float ledge_phase = 0.f;
                     bool side = false; float ground = 0.f, angle = 0.f;
                     int wall_run = 0;          // v120: along a wall on his left (-1) or right (1), at `ground` m/s
                     bool fine = false; };      // v97: the newer clip of this move, if it has one; side: v18.1: the sidestep, `ground` m/s at `angle` from the facing (+ right)
AnimRequest GetAnimRequest();
// v19: how Santa really moves now (the mod's own moves included), for the Enhanced animations.
struct Motion { float ground = 0.f, vy = 0.f; bool grounded = true, jump_pressed = false, live = false; float sprint = 1.f; bool riding = false; bool climbed = false, ahead = false; };   // sprint: x the run speed; climbed: up on a ledge right now (that is no landing), ahead: he goes on
Motion GetMotion();
bool HazardHit(float fromX, float fromY, float fromZ);      // v73: hit by a creature's attack on the ground: a heart, or a throw back. False: nothing happened
struct SwingView { bool open = false; float reach = 0.f; };
bool ParryReady(); // A new press can parry, or an eligible swing is already underway.
SwingView Swing();                           // v74: the sack swing's hit window is open now, and how far it reaches
void HazardReward(float x, float y, float z);   // v74: he stopped a creature's attack there: a second without harm, the air dash back
bool BallBack(uint8_t* ball);                     // v123: it was hit back
uint8_t* ThrowerOf(uint8_t* ball);                // whoever threw it, or the yeti it most likely came from
void BallTurned(uint8_t* ball);                   // the partner hit it back: here it flies back too, but the hit is told
void BallFrom(uint8_t* ball, uint8_t* thrower);   // v26: who threw this snowball
int Noise();                                // v24: 0 stands, 1 walks slowly, 2 runs, 3 dashes, sprints, lands or swings
bool FaceHeld(float& x, float& z);           // v120: a wall has his facing (a slide down it, a run along it, a kick off it): the stick doesn't turn him. x, z: the way "forward" means
bool LedgeWall(float& x, float& z);          // v19.1 Adventure: on a ledge, the direction of its wall
bool JumpHeld();
void EndForBounce();                         // v18: a bounce off the partner ends a dash, a pound, a swing
uint32_t PhysicsSteps();                     // Santa's controller moves so far (0 if the hook is missing)
bool StepCounterLive();

struct FinderView {
    bool visible = false;
    bool none_left = false;   // the key was pressed with every present found
    float fade = 0.f;         // 0..1
    float angle_deg = 0.f;    // target relative to Santa's facing, clockwise (0 = ahead)
    float distance = 0.f;     // metres, horizontal
    float height = 0.f;       // metres, + above Santa
    bool hidden = false;      // the target sits off the present trails
    int left = 0;             // presents left in the level
    int variant = 0;          // the target present's kind (0 common .. 2 rare)
    int  garden = 0;          // what lies about here: 1 carrots, turnips and cabbages, 2 Easter eggs
};
FinderView Finder();
bool NearThing(const float from[3], float reach, float at[3]);   // the nearest present or creature a hero would look at
void FinderAsk(bool hiddenFirst);   // v80 Blizzard: its own key asks; shown as long as the platform mod's

// v17.1 Adventure: the presents off the trails (its heart pieces); with fewer than four, the rare kind too.
void OffTrailPresents(std::vector<uint8_t*>& out);

struct DashView { bool dashing = false; bool air_dash_ready = true; };
DashView Dash();

} // namespace scit::gameplay::moves
