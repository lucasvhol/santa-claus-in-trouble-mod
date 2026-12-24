#pragma once
// v54 Blizzard: what the player sees of himself in first person: Santa's sleeve and mitten holding a weapon made like a
// Christmas toy (painted wood, candy stripes, gold trim). Pure geometry, no device and no game: the models are built from
// simple solids in code and coloured per corner, so there is nothing to load and nothing to lose on a device reset.
// tools/shooter_view.cpp draws the same triangles to a picture.
//
// View space: x to the right, y up, z ahead, in metres, the eye at the origin. A weapon is modelled around its grip
// (z along the barrel) and put in front of the eye by `Rig`; parts that move on their own (a hammer, a slide) carry an id.
#include <cstdint>
#include <span>
#include <vector>

#include "shooter/santa_arms.hpp"
#include "shooter/shooter_math.hpp"

namespace scit::shooter::vm {

struct Vtx { float p[3]; float n[3]; uint32_t c; float u, v; };   // colour as D3DCOLOR (ARGB); u, v in the part's material
struct M34 {                                          // p' = R p + t
    float r[3][4] = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } };
};
M34 Mul(const M34& a, const M34& b);                  // b first, then a
M34 Move(float x, float y, float z);
M34 RotX(float deg);
M34 RotY(float deg);
M34 RotZ(float deg);
M34 Scale(float x, float y, float z);

enum PartId : int { kFixed = 0, kHammer = 1, kSlide = 2, kFlash = 3, kClip = 4, kTrim = 5, kDetail = 6, kParts = 7, kFeed = 16 };   // v64 kClip: what is changed in a reload
struct Part {
    int id = kFixed;
    bool glow = false;                                // drawn at its own colour, without light (the flash)
    int mat = 0;                                      // paint::Mat: the surface
    bool arm = false;                                 // v64: his arm or his glove, not the weapon
    int hand = 0;                                     // v64: 1: his left, which also moves on its own (LeftHand)
    std::vector<Vtx> v;
    std::vector<uint16_t> ix;
};
struct RigData {
    float muzzle[3] = { 0.f, 0.f, 0.3f };             // where the shot leaves, in the weapon's own space
    float hold[3] = { 0.f, 0.f, 0.f };                // where it is held, from the pistol's place (m, before the size)
    float turn = 0.f;                                 // degrees its front is turned in toward the middle
    float flash = 1.f;                                // the flash's size
    float lift = 6.f;                                 // degrees the front rises at the top of a kick
    float back = 0.035f;                              // m it comes back
    float port[3] = { 0.f, 0.f, 0.f };                // where the empty cases leave it (all 0: none do)
    float clip[3] = { 0.f, -0.060f, 0.080f };         // v64: where his left hand works when it is loaded
    float left[3] = { 0.f, 0.f, 0.f };                // ... and where that hand is otherwise (set with his arm)
    bool hasLeft = false;
    // v65: his arms are built every frame from his shoulders to the gloves on the weapon (view_mesh_arms.inc). For each
    // hand (0 right, 1 left): the piece its glove rides on (-1: no such hand), where the glove ends and the sleeve
    // begins, the way the hand points back along its arm, and how thick it is there.
    int armPart[2] = { -1, -1 };
    float wrist[2][3] = {}, armBack[2][3] = {}, wristR[2] = {};
    float fist[3] = { -0.041f, -0.056f, -0.010f };    // v64: his right fist on it, and the way his forearm goes from there
    float fore[3] = { 0.4495f, -0.4196f, -0.7892f };
    float slim[2] = { 0.74f, 1.10f };                 // v64: across and up, and along: what it is scaled by once built (v63's slimming)
    bool ink = false;                                 // v81 Festive: a dark rim where its surface turns away from the eye (a drawn outline)
    bool plain = false;                               // v100 Original: moves as the Festive ones do (ink), but has no drawn rim
    bool made = false;                                // v101: comes from the file with its shading and its final width
    bool own = false;                                 // v64: its moving parts are built where they rest, and move by the next three
    float slideBack = 0.04f;                          // m the slide, bolt handle or pump comes back
    float slideTurn = 0.f;                            // degrees a bolt handle is lifted first, about the line through ...
    float slideAxis[2] = { 0.f, 0.f };                // ... (x, y)
    M34 leftAt{};                                     // v106: of his left hand's own frame, where it rests, and what it holds there in that frame:
    bool hasGloves = false;                            // v107: ... and it has the steps from there to another grip (kFeed and on)
    float knob[3] = {};                               // the bolt's ball, to take hold of
    float leftRod[3] = {};                            // only set where the hand is another one while it loads (view_mesh_load.inc)
};
struct Model : RigData { std::vector<Part> parts; };
const Model& Weapon(math::Gun g);                     // built once
// Which set of models: 0 the first ones (kept for comparing), 1 Minimal, 2 Festive, 3 Original (v100: as the game's own things are made).
void SetLook(int look);
void Prepare();   // v82: makes the current look's weapons ahead, on a second thread; call it every picture
int LookNow();

// What moves it.
struct Anim {
    float time = 0.f;         // s, for the idle breathing
    float shot = 10.f;        // s since the last shot
    float raise = 1.f;        // 0 put away .. 1 up
    float bob = 0.f;          // radians, grows with the way walked
    float bobAmount = 0.f;    // 0 standing .. 1 at full run on the ground
    float swayX = 0.f;        // -1 .. 1: he turns right (the weapon lags to the left)
    float swayY = 0.f;        // -1 .. 1: he looks up
    float fall = 0.f;         // -1 falling fast .. 1 rising fast
    float land = 0.f;         // 1 right after a landing .. 0
    float dash = 0.f, slide = 0.f, strafe = 0.f;
    float interval = 0.f;     // s between this weapon's shots as it is played (0: the table's)
    bool quick = false;       // v107: the last shot was through the scope: the bolt is worked in the half second it is down
    unsigned shots = 0;       // how many shots so far: each kicks a little differently
    // v61
    float idle = 0.f;         // s since he last did anything (shot, turned, walked): after a while he looks his weapon over
    float hurt = 0.f;         // 1 right after a hit taken .. 0: it is knocked down and aside
    float dry = 10.f;         // s since he asked for a weapon that has nothing left: a small shake of the one in his hand
    bool struck = false;      // the sack's swing met something: it stops there for a moment
    // v62
    float reload = -1.f;      // 0 .. 1 through a change of the clip; -1: none
    // v64
    float inspect = -1.f;     // 0 .. 1 through a look at the weapon he asked for; -1: none
    bool stab = false;        // the knife: the last attack was the hard one
    float flourish = -1.f;    // v80: 0 .. 1 through the cane's trick as it is drawn; -1: none
    int trick = 0;            // ... which: 1 thrown up and caught, 2 spun round his finger by its crook
    float parry = -1.f;       // v68, v105: 0 .. 1 through a parry (kGuardTime); -1: none
    float met = -1.f;         // v105: s since it met something: it gives, and throws that off; -1: it met nothing
    bool twirl = false;       // ... and the cane goes once round his finger on its way back
    // v104: where he dashes to, seen from where he looks (1 ahead, 1 to the right); how far he looks up (degrees) and which
    // way he slides from where he looks (degrees, to the right), for his legs in front of him.
    float dashAhead = 1.f, dashSide = 0.f, pitch = 0.f, slideWay = 0.f;
};
// v61: how long each takes to come up (s); put away in a little over half of that. The heavy ones are slow to change to.
float DrawTime(math::Gun g);
float InspectTime(math::Gun g);   // v64: s
constexpr float kGuardTime = 0.46f;   // v105: s a parry is seen (what it answers is math::kParryWindow)
// v104, v107: what is heard with a move and when, from the tables the hands move by: the moment something stops, clicks or goes
// in (`what`: voice::Slot). A reload and coming up: 0 .. 1; after a shot (the pump, the bolt): s.
struct LoadSound { float t; int what; };
std::span<const LoadSound> LoadCues(math::Gun g);
std::span<const LoadSound> DrawCues(math::Gun g);
std::span<const LoadSound> WorkCues(math::Gun g, bool quick);
constexpr int kGloves = 6;
float FlourishTime(int trick);                        // v80: s the cane's trick takes
// v80: how the cane is out of his hand in a trick: how far up (m), how far it has turned (degrees, whole turns when it
// is back) and round which point (0 its middle, 1 the middle of its crook), and how much it has slid so that point is
// at his fist (0 .. 1).
struct CaneAir { float up = 0.f, turn = 0.f, slide = 0.f; int about = 0; float roll = 0.f; };   // roll (v81): round its own length
CaneAir CaneTrick(const Anim& a);
struct Look {
    bool centre = false;      // the weapon in the middle of the picture instead of the right
    float bobScale = 1.f;
    // v65, the player's own settings: the weapon's lens (degrees top to bottom), where it is held beside its usual place
    // (metres: right, up, away), and held in the left hand (the whole picture mirrored).
    float fovY = 54.f;
    float ofs[3] = {};
    bool left = false;
    float flash = 1.f;        // v67: the muzzle flash's size; 0: none
    bool worldFlash = false;  // v104: the flash is drawn in the level instead (afx::Is::Flash); here it only lights the weapon
    bool noInk = false;       // v81: the Festive weapons without their dark rim
    bool legs = true;         // v105: his legs before him in a slide
    int gloves = 0;           // v104: his gloves' colour: 0 red, 1 brown, 2 green, 3 blue, 4 black, 5 white
    int noArms = 0;           // v65, for the picture tool: 1 the weapon alone, 2 with the gloves but no sleeves
};
// Where the weapon as a whole is, and where each moving part is within it.
M34 Rig(math::Gun g, const Anim& a, const Look& look);
void Palm(math::Gun g, const Anim& a, const Look& look, float out[3]);   // v104: where his left palm is, view space
M34 PartMove(math::Gun g, int part, const Anim& a);
M34 LeftHand(math::Gun g, const Anim& a);   // v64: his left hand's own way, on top of the part it holds
bool FlashOn(math::Gun g, const Anim& a);

// Everything in view space, ready to draw: lit triangles first, then `glowFrom` .. end without light.
struct Drawn {
    std::vector<Vtx> v;
    std::vector<uint16_t> ix;
    size_t glowFrom = 0;      // index into ix
    struct Batch { int mat; bool glow; size_t first, count; bool powder = false; };   // v58: runs of ix with one surface
    std::vector<Batch> batches;
};
// v58: Santa's own arms, cut from the game's model (santa_arms.hpp). Until they are given, and where the game's files
// can't be read, the arms are the plain ones built in code. Game thread; the weapons are built again.
void UseArms(const arms::Arm* right, const arms::Arm* left, const arms::Arm* under = nullptr);
void UseBoots(const arms::Arm* right, const arms::Arm* left);   // v105: his own, for a slide; without them no legs are drawn
bool RealArms();
// How each arm is held when it is cut from his model.
arms::Pose RightPose();
void Try(int i, float v);   // v63, for the picture tool: see view_mesh.cpp
arms::Pose LeftPose();
arms::Pose UnderPose();   // v64
void Build(math::Gun g, const Anim& a, const Look& look, Drawn& out);
// v62: things lying in the world, in view space like everything here. A weapon without his arms, or a box of ammo, with
// its middle at `at` (which also turns and sizes it); added to `out` (cleared by the caller), with a soft glow behind it.
void BuildLoose(math::Gun g, const M34& at, Drawn& out, bool held = false);   // v125 held: round its grip, not its middle
void BuildBox(math::Ammo kind, const M34& at, Drawn& out);
// v72: a thing of a fight (shooter.hpp Item::fx), 1 m large before `at` sizes it; `t` s it has been there.
constexpr int kFxKinds = 23;   // v78: 17 the glint of a weak spot, 18 coals; v79: 19 a star sparkle
void BuildFx(int kind, const M34& at, float t, Drawn& out, float turn = 0.f, const float* ground=nullptr);   // turn: degrees about the upright, for those that lie along something
// A zero reach is a flying round. A positive reach is its impact radius.
constexpr float kLauncherBlastTime=.35f;
struct LauncherFx {
    math::Gun gun=math::Gun::Count;
    math::V3 velocity{}, offset{};
    float gravity=0.f, reach=0.f;
    bool showTrails=true;
};
void BuildLauncherFx(const LauncherFx& shot,const M34& at,float age,float amount,Drawn& out);
// v102, for attack_fx.cpp: a piece of the Original style's file (original_art.hpp, 21 and on), its colour times r, g, b; and
// one made by the caller, corner by corner.
void BuildPiece(int piece, const M34& at, float r, float g, float b, Drawn& out);
void BuildPart(const Part& p, const M34& at, Drawn& out);
void BuildGlow(const float centre[3], float radius, uint32_t colour, Drawn& out);
void BuildBeam(const float foot[3], const float up[3], float height, float width, uint32_t colour, Drawn& out);   // v63
// Closes `out` after several of the above: the batches by surface, what glows last.
void Finish(Drawn& out);
// The muzzle in view space (for the tracer's start).
void Muzzle(math::Gun g, const Anim& a, const Look& look, float out[3]);

constexpr float kFovY = 54.f;                         // degrees, the weapon's own lens (it must not stretch with the view's)
constexpr float kNear = 0.03f, kFar = 6.f;

} // namespace scit::shooter::vm
