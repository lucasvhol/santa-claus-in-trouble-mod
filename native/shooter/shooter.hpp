#pragma once
// v54 Blizzard: a first-person shooter played in the game's levels, as a mode of its own. It starts from its own button in
// the main menu and ends when the player is back there; nothing here runs outside it, and while it runs the platform
// game's own extras are switched off (PluginMain hands out a plain copy of the settings).
//
// What it takes over, and where the calls come from:
//  - the view: yaw and pitch from the mouse or the right stick; Santa turns with it (moves.cpp OnSchemeInput);
//  - the camera: the eye at his head (camera_control.cpp, right after the game's own camera update);
//  - his speed over the ground: shooter_math.hpp's rules in every physics step (moves.cpp HookMove); jumps and
//    gravity stay the game's;
//  - shots: lines against the level (PhysX rays, only possible inside his controller move) and the creatures' balls;
//  - a touch of a creature, trap or snowball costs health instead of a life (moves.cpp ScitStompDecide);
//  - his own body is not drawn (d3d9 wrapper), the weapon is (viewmodel.cpp).
// Everything on the game thread, which is also the render thread.
#include <cstdint>
#include <vector>

#include "shooter/attack_fx.hpp"
#include "shooter/shooter_math.hpp"
#include "shooter/view_mesh.hpp"

struct ScBeast;
struct ScTell;
namespace scit::game { struct Vec3; }
namespace scit::gameplay::herd { struct Path; }

namespace scit::shooter {

bool On();                    // the mode was started and not left yet (also while a level loads)
bool Experimental();
bool WarningBusy();
// v117, v118: the movement of a creature of this kind (pose::Beast) drawn at `at` (its model's place), `clip` the game's own clip
// that goes with it; false: as the game has it.
namespace pose { struct Ask; struct Moves; }
bool PoseOf(int beast, const float at[3], const pose::Moves& clip, pose::Ask& out);
// Those that throw take turns: is it too early for the next one? And: one has begun, and throws in `in` s (`heaves`: a snowman).
bool ThrowsBusy();
bool ThrowFits(const uint8_t* elem, float dist);   // v120: what it throws from so far off would be there with nobody else
void ThrowTurn(uint8_t* elem, float in, bool heaves);
// v118: who is on his way to him and when he is there (guard.hpp); the last sound before one is.
namespace guard { struct Arrivals; }
guard::Arrivals& Coming();
void LastSound();
void StartWarning();
bool Active();                // ... and a level is being played right now
bool Playing();               // ... and nothing is over it: not paused, alive
void Begin(int episode = 1, int level = 1, int countsAs = 0);
// v77 (developer check, SCIT_CHECK): 0 writes what stands near him into the log; 1 shows a warp before him; 2 one of
// every attack on the ground and both marks (they do no harm); 3 and 4: Extra creatures (see Demo).
void CheckView(float yaw, float pitch);
// v125: two copies on this PC. State: how things stand between the two, in one line. Do: 0 he has no health left, 1 the nearest creature is aimed at and shot
// (2: and all the others after it), 3 shots at nothing, straight on, 4 the trigger is let go, 5 he looks at the friend (and goes on doing so), 6 no more.
std::string CheckDuo();
void CheckDuoDo(int what);
bool CheckPick(game::Vec3& at);                       // where the level's weapon lies
void Demo(int what);   // v68: in any level. v75: countsAs = the chapter (1..5) a chapter of the mod stands for
//                // the main menu's button: starts the first level in this mode
void Frame(double dt);        // once a picture, after Present

// Input. The keyboard scheme reads the mouse itself; Before / After hide it from that one call.
void BeforeKeyboard(uint8_t* manager);
void AfterKeyboard(uint8_t* manager);
void Input(uint32_t* out);    // what the game is told (both schemes), and everything read from the player
uint16_t HiddenPadButtons();  // the game jumps on B, LB and RB as well
bool HidesTriggers();
int Noise();                  // how loud he is right now, 0 .. 3, for the creatures' hearing

// Physics, inside Santa's controller move. `d` is the step's displacement, changed in place.
void StepBefore(void* controller, float* d, float dt, bool grounded);
// `blocked`: something stood in his way sideways. `onBoard`: he stood on something that moves, which carries him itself.
void StepAfter(float doneX, float doneY, float doneZ, float dt, bool blocked, bool onBoard);

void Camera(uint8_t* camera); // after the game's camera update
// The game's hit test said something that hurts touches him. 1: he lives (health paid), 0: the game takes a life.
int Touch(uint8_t* type, const float* pos);

// v125: two players (duo.inc; co-op itself is gameplay/coop.*). Alone all of these say nothing.
bool JumpHeld();
void Travelled();                                     // v127: put at another checkpoint: he stands there, and is left alone for a moment
bool Frozen();                                        // out of health: in ice until the friend has thawed him
void Freed(const game::Vec3& at, bool checkpoint);    // thawed at `at`, or both were down and are back at the checkpoint
bool Theirs(const uint8_t* elem, const float* at);    // nearer to the partner: it begins nothing against this player
bool Dives(const uint8_t* elem);                      // a raven off its path, after this player
bool GoesDown(const uint8_t* elem);                   // beaten, on its way to the ground
void Mine(std::vector<ScBeast>& out);
bool LetGo(uint8_t* elem, gameplay::herd::Path& path);
void Hear(const ScTell& t, uint8_t* elem);
void TellPush(const uint8_t* elem, float seconds, float metres);   // one of the partner's was pushed here (0: it only flinched)
bool PuppetActs(const uint8_t* elem, uint32_t what, int& act, float& t, float& len, bool& goes);
// The friend's weapon, to be drawn in their hands, and the ice round whoever is frozen.
struct Friend { bool show = false, frozen = false, holds = false; math::V3 at{}, grip{}; float yaw = 0.f; math::Gun gun = math::Gun::Pistol; };
Friend GetFriend();

// For the pictures.
struct Tracer { math::V3 from, to; float age = 0.f; math::Gun gun = math::Gun::Count; int seed = 0; };
struct Flying { math::V3 at; math::Gun gun = math::Gun::Bauble; float age = 0.f; };
struct Blast {
    math::V3 at;
    float reach = 0.f, age = 10.f;
    math::Gun gun = math::Gun::Count; // Enemy blasts retain the HUD effect.
    bool seen = true;
};
// v68: what creatures throw. kind 0 blue-white (a parry sends it back), 1 red (a spine: step aside), 2 red and heavy
// (bursts), 3 / 4: the game's own snowball of a snowman, blue / red (only its glow is drawn: the ball is the game's).
struct ThrownView { math::V3 at, vel; int kind = 0; bool back = false; float size = 0.2f; };
// v71: what lies or runs on the ground. kind 0 icicles about to fall here (k: how soon), 1 a burning patch, 2 a ring
// of snow running outward (radius: where it is now), 3 spines left lying, 4 a raven's icicle (as 0, smaller).
struct ZoneView { math::V3 at; float radius = 1.f; int kind = 0; float k = 0.f; };
struct Hud {
    bool flat = false;        // v72: draw what flies and lies flat (the models can't be drawn)
    ZoneView zone[28];        // v71
    int nZones = 0;
    bool show = false;
    bool menu = false;        // v66: a menu is open: only the weapon is drawn
    float fx = 1.f;           // v67: how much show (1 full .. 0.25 minimal)
    ThrownView thrown[32];    // v68
    int nThrown = 0;
    float parry = -1.f;       // 0 .. 1 through a swat; -1: none
    float parryRest = 0.f;    // 1 just used .. 0 ready again
    int health = 0, armour = 0;
    math::Gun gun = math::Gun::Pistol;
    int ammo = -1;            // -1: endless
    float hurt = 0.f;         // 1 right after a hit .. 0
    float hit = 0.f;          // 1 right after one of his shots hit .. 0
    bool kill = false;        // that hit was the last one
    int tracers = 0;
    Tracer tracer[16];
    int flying = 0;
    Flying fly[12];
    int blasts = 0;
    Blast blast[6];
    uint32_t have = 0;        // bit per weapon he owns
    uint32_t ready = 0;       // ... and can shoot right now
    float bar = 10.f;         // s since the weapon was changed (the row of weapons shows for a moment)
    // v61
    struct Threat { float angle, dist; bool striking; };   // a creature about to strike: degrees from ahead (right is +), m
    int threats = 0;
    Threat threat[4];
    float hurtFrom = 0.f;     // where the last hit came from, the same way
    int weaponIn = 0;         // (v61; unused since v63)
    // v63: the weapon lying in this level, until it is taken
    bool pick = false, pickSeen = false;
    math::V3 pickAt{};
    math::Gun pickGun = math::Gun::Count;
    float pickDist = 0.f;
    // v62
    struct Mark {             // where a shot met snow or a wall
        math::V3 at; float age = 100.f;
        math::V3 n{ 0, 1, 0 }; int what = 0, seed = 0; float size = .1f, tint[3] = { 1, 1, 1 };   // v104: which way it faces, what it is in (surface.hpp)
    };
    int marks = 0;
    Mark mark[24];            // v104: only when the marks in the level (afx::Is::Dent) cannot be drawn
    int clip = -1;            // shots in the clip; -1: this weapon has none (then `ammo` is all there is)
    float reload = -1.f;      // 0 .. 1 through a change of the clip; -1: none
    float spread = 0.f;       // degrees, half the cone the next shot falls in: the crosshair opens with it
    float dash = -1.f;        // v113: 0 just used .. 1 ready; -1: nothing to show
    float dashBack = 0.f;     // 1 a kill has just given it back .. 0
    float fov = 70.f;         // degrees from top to bottom right now
    float scope = 0.f;        // 0 .. 1: the scope's picture
    bool head = false;        // the last hit was in the head
    char note[48] = {};       // what was just found
    float noteAge = 10.f;
    bool noteBig = false;     // a new weapon
    // v125: two players
    bool two = false;         // the friend is in this level
    char mate[24] = {};
    int mateHealth = 0, mateArmour = 0;
    bool frozen = false, mateFrozen = false;
    float thaw = 0.f;         // how far whoever is frozen is thawed
    float giveUp = 0.f;       // the jump key held while frozen: 1 gives up
    float mateDist = 0.f;
    bool exitWaits = false;
};
Hud GetHud();
// The end of a level: shown while the game's own summary is up.
struct Summary {
    bool show = false;
    int creatures = 0, down = 0;     // in the level at its start; shot
    int accuracy = 0;                // % of the shots that hit
    int presents = 0, presentsAll = 0;
    float time = 0.f, best = 0.f;    // s played; the best before this one (0: none)
    bool record = false;
    bool two = false;                // v125: played with a friend: `down` is what both shot
    char name[24] = {};
    int mine = 0, theirs = 0, theirAccuracy = 0;
};
Summary GetSummary();
// What is known of a level (scit-blizzard.ini). key: the game's chapter (1-5), or 100 + the number of one of the mod's.
struct Bests { bool finished = false, hard = false, presents = false, creatures = false; float best = 0.f; };   // hard: on Hard or Nightmare; best: on the difficulty that is set
Bests BestsOf(int key, int level);
float LevelTime(int& down, int& creatures);   // of the level being played: s, creatures shot, and how many there were
// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=blizzard<weapon 0..7> shows a sample HUD and the weapon,
// blizzardend the summary. 0: no preview.
int Preview();
// v62: the view's angle with the scope up (`base` and the result as the game counts it).
float Fov(float base);
// v62: what lies in the world and can be seen: the level's weapon and boxes of ammo, in view space (x right, y up, z ahead).
// v72 fx: not a weapon or a box but a thing of a fight, a model of its own `size` m large (view_mesh.hpp BuildFx):
// 1 a snowball, 2 an ember, 3 the heavy red ball, 4 the rolling snowball, 5 an icicle falling, 6 spines in the snow,
// 7 a flame, 8 a lump of the snow ring, 9 a red stud of a mark on the ground, 10 a ball on its way back.
struct Item {
    math::V3 at;
    math::Gun gun;
    math::Ammo kind;
    float age, yaw, pitch;
    math::V3 world;
    int fx = 0;
    float size = 1.f, turn = 0.f;
    const float* ground = nullptr;
    vm::LauncherFx launcher{};
    bool held = false;        // v125: in the friend's hands, pointing where they look
    float face = 0.f;
};
void WorldFailed();   // the world's things can't be drawn on this device: the flat signs are drawn instead
int Items(Item* out, int most);
void Attacks(std::vector<afx::Shot>& out);           // v102: what the creatures do, to be drawn by attack_fx.cpp (while afx::Ready())
afx::View OwnView();
float FxAmount();                                     // the player's choice of Effects: 1 all of it
vm::Anim WeaponAnim();
// v107: a weapon heard as it is played, for the menu: drawn, fired (with its pump or bolt), reloaded, each at its own time.
struct Sounded { double t = 0.0; int slot = 0; float volume = 1.f; };   // s from the start; voice::Slot
std::vector<Sounded> Rehearsal(math::Gun g);
void Rehearse(int gun);                                // -1: be quiet
void StepRehearsal();
vm::Look WeaponLook();
bool WeaponShown();
math::Gun CurrentGun();

} // namespace scit::shooter
