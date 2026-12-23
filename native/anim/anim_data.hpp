// Ported from the author's earlier santa-patcher project (proxy/animation_data.h): Santa's CAF clips and
// the in-memory clip generator. Pure code (no game access), unit-tested against the installed paks.
#pragma once
// Santa's own CAF format, decoded from CAnimation::Read (game RVA 0x69E00).
// Kept independent of the injected DLL so the asset tools can validate it offline.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace santa_anim {
using Vec4 = std::array<float, 4>;
struct Track { uint32_t first, count, kind, bone; }; // kind 0 position, 1 quaternion
struct alignas(16) Value { Vec4 pose, tangent; };
struct Clip {
    std::vector<Track> tracks;
    std::vector<float> times; // normalized cycle position, independently sorted within each track
    std::vector<Value> values;
    float duration = 0;
    uint32_t loop = 1;
    std::string events; // original serialized event list, preserved for exact round trips
};
struct Bone { uint32_t hash = 0; int parent = -1; std::string name; };
bool Decode(const std::string& bytes, Clip& out, std::string& error);
std::string Encode(const Clip& clip);
bool Validate(const Clip& clip, std::string& error);
bool ReadSkeleton(const std::string& crf, std::vector<Bone>& out, std::string& error);
Vec4 Sample(const Clip& clip, const Track& track, float phase);
const Track* Find(const Clip& clip, uint32_t bone, uint32_t kind);
std::vector<Vec4> JointPositions(const Clip& clip, const std::vector<Bone>& bones, float phase);
// v5.37: positions and world rotations (forward kinematics) at a phase.
void JointPose(const Clip& clip, const std::vector<Bone>& bones, float phase, std::vector<Vec4>& positions, std::vector<Vec4>& rotations);
// v5.37 pose checks (SantaAnimationTool): problems found in a generated clip (empty = fine). armUpFrom >= 0: from that
// phase on the free (left) hand must be raised above the shoulder within 40 degrees of straight up.
std::vector<std::string> PoseProblems(const Clip& clip, const Clip& idle, const std::vector<Bone>& bones, float armUpFrom = -1.f, float armUpTo = 1.f);
// New clips are baked from the player's installed assets, preserving facial/prop tracks.
struct DashStyle {
    float lean = 22.f;             // degrees the body tips into a ground dash
    float side = 0.f, forward = 1.f;   // direction relative to Santa (side > 0: to his right)
    int   lead = 1;                // +1 the right leg is tucked, -1 the left (alternates along a dash combo, and so does the spin)
    bool  air = false;             // no floor contact
    bool  flip = false;            // a somersault in the travel direction instead of the spin
};
// v5.8: the stock run below the waist, untouched (the user found the longer-stride, 45-degree version
// "weird, fast and janky"): the hips turn only a little toward the travel direction, the chest and head
// stay square to the camera. (v5.4 62 deg / v5.6 45 deg with 1.4x strides; both read as odd.)
struct StrafeStyle {
    float hipTurn = 15.f;          // degrees the hips and legs turn toward the travel direction
    float chestBack = 1.f;         // share of that turn the chest takes back (1 = chest square to where Santa faces)
    float headBack = 0.f;          // ... and the head, on top of the chest
    float lean = 3.f;              // degrees the body tips into the movement
    float sway = 0.f;              // degrees the chest swings with the steps
    float stride = 1.f;            // thigh swing x the stock run (calves 60% of that)
};
inline StrafeStyle DiagonalStyle() { StrafeStyle s; s.hipTurn = 25.f; s.lean = 4.f; return s; }   // forward and sideways at once
Clip MakeDash(const Clip& idle, const std::vector<Bone>& bones, const DashStyle& style);
// direction > 0: Santa moves to his right. The stock run cycle with the hips turned into the movement.
Clip MakeStrafe(const Clip& walk, int direction, const StrafeStyle& style = {}, const Clip* idle = nullptr, const std::vector<Bone>* bones = nullptr);
// Live: rewrites the root / Spine1 / Head rotation keys of a MakeStrafe clip (in place, with tangents)
// for `amount` (0..1) of the style's turn. At 0 the clip is the stock run, so a strafe can start from
// standing with a plain run blend and turn its hips in, and turn them back out while it fades away.
void SetStrafeTurn(Clip& clip, const Clip& walk, int direction, const StrafeStyle& style, float amount);
// How fast a planted boot moves backward under the body at playback rate 1 (skeleton units / s): the
// ground speed at which the clip's feet don't slide. Compare clips by ratio.
float StanceSpeed(const Clip& clip, const std::vector<Bone>& bones);
// The stock run livened up: the free arm, the sack arm, the chest and the bounce swing further around
// their average pose, the head stays steadier, the body tips forward a little. Legs untouched (no sliding).
struct RunStyle {
    float armSwing = 1.6f;         // free (left) arm and forearm: x the stock swing
    float sackSwing = 1.15f;       // right arm (carries the sack)
    float chestSwing = 1.25f;      // spine1 counter-rotation
    float headSwing = 0.7f;        // < 1: a steadier head
    float bounce = 1.45f;          // root up/down travel
    float lean = 3.f;              // degrees forward
    float hipTwist = 5.f;          // degrees the hips twist with the leading leg (the shoulders 1.6x that the other way)
    float stride = 1.4f;           // thigh swing x the stock run (calves 60% of that), for longer steps
    // v5.26 (0 = as before): forearms held bent (pumping arms; the sack arm 60%),
    // and the calves' own swing factor (< 0: follow the stride as before, 1 + (stride - 1) x 0.6; more = higher knees).
    float elbow = 0.f;
    float knee = -1.f;
    // v5.37 follow-through (0 = as before): the hat chain, the sack bones and the forearms trail the body by this share
    // of a cycle (sampled that much earlier), with x hatSwing their swing; feet roll heel -> toe through the step (degrees).
    float lag = 0.07f;
    float hatSwing = 1.25f;
    float footRoll = 14.f;
};
Clip MakeRun(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, const RunStyle& style = {});
// v5.9: the sidestep's base, "a bit" of the lively run: its legs exactly (stride 1.4, the legs of slow analog
// running), the arms, chest and bounce part of the way, no forward lean (a sidestep leans sideways instead).
inline RunStyle StrafeRunStyle() {
    RunStyle s; s.armSwing = 1.35f; s.sackSwing = 1.1f; s.chestSwing = 1.15f; s.headSwing = 0.8f;
    s.bounce = 1.25f; s.lean = 0.f; s.hipTwist = 3.f;
    s.lag = 0.f; s.hatSwing = 1.f; s.footRoll = 0.f;   // (v5.37: the sidesteps stay as they were)
    return s;
}
// v5.0-v5.3's sidestep ("Classic jig"): the legs open outward with a knee lift on the stock walk's timing.
struct JigStyle {
    float stride = 30.f;           // degrees a leg opens sideways
    float kneeLift = 46.f;         // degrees the knee bends on the lifted leg
    float lean = 5.f;              // degrees the body tips into the movement
    float upperBody = 0.55f;       // how much of the walk's arm / head swing is kept (0..1)
};
Clip MakeJigStep(const Clip& idle, const Clip& walk, const std::vector<Bone>& bones, int direction, const JigStyle& style = {});
// The sidestep loop by [Animations] Sidestep: 0 MakeStrafe (15-degree hip turn) over the lively run's legs,
// 1 over the stock run (v5.8), 2 the Classic jig (MakeJigStep).
Clip MakeSidestep(const Clip& walk, int direction, const Clip& idle, const std::vector<Bone>& bones, int style = 0);
// v18.1: the sidestep while locked on, in any direction, built from where the boots go (see the .cpp).
struct SideGait {
    float speed = 4.5f;            // m/s at playback rate 1
    float cycle = 0.43f;           // s for two steps
    float duty = 0.29f;            // share of the cycle each boot is planted
    float hips = 38.f, toes = 20.f;   // degrees the hips turn into the movement, and the boots further
    float chest = 8.f;             // ... and the chest
    float cross = 0.4f;           // how far the boots are drawn together along the way (1 = one behind the other)
    float lead = 0.f;            // the steps' middle, ahead of the body (x reach)
    float lift = 0.06f;            // units a boot lifts
    float land = 8.f, push = 38.f, tuck = 12.f;   // degrees the heel is up: landing, pushing off, in the air
    float crouch = 0.045f, bob = 0.022f;
    float lean = 6.f, twist = 7.f, roll = 3.f;
    float upper = 0.8f;            // the run's upper body: x its swing
    float trail = 14.f, flop = 5.f;   // the hat
    float stretch = 1.12f;         // the most a leg may lengthen to keep a boot planted
    float over = 0.f, kick = 0.f;  // a run: how much wider than its planted reach a boot swings, and the heel's kick behind
    float arms = 1.f, elbow = 0.f; // the free arm: x the upper body's swing, and degrees both elbows bend (the sack arm 40%)
    // v22 (rolls on): the boot comes down on its heel, rolls over the ball and leaves from its toes.
    bool rolls = false;
    float tip = 0.f;               // degrees the toes stand up before they leave the floor
    float knee = 0.f;              // units a boot comes higher as it swings to the front
    float flat = 0.25f, rise = 0.45f;   // shares of the planting: the sole is down, the heel comes up
    float hop = 0.f;               // the rabbit's: how much his ears beat with it
    float transfer = 0.f; // lateral weight shift over the planted foot
};
inline SideGait RunSideGait() { return {}; }
inline SideGait WalkSideGait() {
    SideGait g; g.speed = 1.6f; g.cycle = 0.86f; g.duty = 0.58f; g.hips = 26.f; g.toes = 14.f; g.lift = 0.05f; g.land = 3.f; g.push = 24.f;
    g.tuck = 8.f; g.crouch = 0.03f; g.bob = 0.008f; g.lean = 3.f; g.twist = 5.f; g.roll = 2.f; g.upper = 0.35f; g.trail = 5.f; g.flop = 2.f; return g;
}
// v19: straight ahead and straight back (angle 0 / 180), for the Enhanced animations.
inline SideGait AheadWalk() {
    SideGait g = WalkSideGait(); g.speed = 1.7f; g.cycle = 0.84f; g.hips = 0.f; g.toes = 0.f; g.chest = 0.f; g.lean = 2.f; g.land = -10.f; g.push = 30.f;
    g.lift = 0.045f; g.twist = 6.f; g.roll = 2.5f; g.upper = 0.5f; g.trail = 0.f; g.arms = 1.3f; g.elbow = 6.f; return g;
}
inline SideGait AheadJog() {
    SideGait g; g.speed = 3.6f; g.cycle = 0.54f; g.duty = 0.36f; g.hips = 0.f; g.toes = 0.f; g.chest = 0.f; g.lean = 5.f; g.land = -8.f; g.push = 44.f; g.tuck = 16.f;
    g.lift = 0.06f; g.crouch = 0.035f; g.bob = 0.028f; g.twist = 8.f; g.upper = 0.8f; g.trail = 0.f; g.flop = 4.f; g.arms = 1.2f; g.elbow = 6.f;
    g.over = 0.35f; g.kick = 0.02f; return g;
}
inline SideGait AheadRun() {
    SideGait g; g.speed = 6.f; g.cycle = 0.42f; g.duty = 0.25f; g.hips = 0.f; g.toes = 0.f; g.chest = 0.f; g.lean = 8.f; g.land = -12.f; g.push = 50.f; g.tuck = 10.f;
    g.lift = 0.07f; g.crouch = 0.028f; g.bob = 0.052f; g.twist = 11.f; g.roll = 3.f; g.upper = 1.f; g.trail = 0.f; g.flop = 4.f; g.arms = 1.1f; g.elbow = 4.f;
    g.over = 0.75f; g.kick = 0.03f; return g;
}
inline SideGait AheadSprint() {
    SideGait g = AheadRun(); g.speed = 9.f; g.cycle = 0.38f; g.duty = 0.19f; g.lean = 17.f; g.push = 56.f; g.lift = 0.075f; g.bob = 0.056f;
    g.upper = 1.05f; g.arms = 1.2f; g.elbow = 8.f; g.over = 0.85f; g.kick = 0.035f; return g;
}
// v22: the same four with new footwork (the ones above stay as "Enhanced v20").
inline SideGait StepWalk() {
    SideGait g = AheadWalk(); g.rolls = true; g.duty = 0.6f; g.land = -20.f; g.push = 40.f; g.tip = 24.f; g.flat = 0.22f; g.rise = 0.48f; g.knee = 0.035f; g.tuck = 4.f; g.lift = 0.05f;
    g.crouch = 0.026f; g.bob = 0.012f; g.twist = 8.f; g.roll = 3.f; return g;
}
inline SideGait StepJog() {
    SideGait g = AheadJog(); g.rolls = true; g.land = -16.f; g.push = 54.f; g.tip = 28.f; g.flat = 0.25f; g.knee = 0.035f; g.tuck = 6.f; g.kick = 0.035f; return g;
}
inline SideGait StepRun() {
    SideGait g = AheadRun(); g.rolls = true; g.land = -16.f; g.land = -20.f; g.push = 64.f; g.tip = 32.f; g.flat = 0.28f; g.knee = 0.035f; g.tuck = 2.f; g.kick = 0.05f; return g;
}
inline SideGait StepSprint() {
    SideGait g = AheadSprint(); g.rolls = true; g.land = -14.f; g.land = -18.f; g.push = 70.f; g.tip = 34.f; g.flat = 0.28f; g.knee = 0.035f; g.tuck = 2.f; g.kick = 0.055f; return g;
}
// v22: turning on the spot in small steps, and the steps that bring the boots together after a stop.
constexpr float kTurnSpeed = 150.f;        // degrees a second at playback rate 1
Clip MakeTurnSteps(const Clip& idle, const std::vector<Bone>& bones, bool right);
Clip MakeStop(const Clip& idle, const std::vector<Bone>& bones, bool leftAhead, const Clip* walk = nullptr);
// v23: one long gliding step (way: degrees from where he faces, + to his right). Starts and ends low, so it blends with the run.
Clip MakeGlide(const Clip& idle, const std::vector<Bone>& bones, float way);
inline SideGait PlusGait(SideGait gait,int i){
    const float pace=i/3.f;
    gait.transfer=.021f-.012f*pace;
    gait.lean+=1.f+3.5f*pace;
    gait.twist=9.f+5.f*pace; gait.roll=4.6f-1.6f*pace;
    gait.bob*=1.06f+.08f*pace;
    gait.knee+=.008f+.019f*pace;
    gait.arms*=1.17f; gait.elbow+=3.f+9.f*pace;
    gait.trail+=5.f*pace; gait.flop+=2.f+pace;
    gait.kick+=.026f*pace; gait.push+=3.f;
    gait.lift+=.007f*pace;
    gait.tuck+=5.f*pace;
    return gait;
}
// The rabbit's own: he bounds. As fast and with as many steps, but less time on the floor and more between, the paws tucked high.
inline SideGait HopGait(SideGait g,int i) {
    const float pace=i/3.f;
    g.hop=0.8f+1.4f*pace; g.trail=0.f; g.flop=0.f;
    g.duty*=0.93f-0.10f*pace;
    g.bob=g.bob*1.35f+.010f+.014f*pace; g.crouch+=.006f+.010f*pace;
    g.lift+=.010f+.022f*pace; g.knee+=.010f+.026f*pace; g.kick+=.028f*pace;
    g.over+=.05f*pace; g.lean-=1.5f*pace; g.twist+=3.f; g.roll+=1.2f;
    g.arms*=1.12f; g.elbow+=8.f; g.stretch+=.03f*pace;
    return g;
}
inline SideGait BackWalk() {
    SideGait g = WalkSideGait(); g.hips = 0.f; g.toes = 0.f; g.chest = 0.f; g.lean = -1.f; g.land = 20.f; g.push = 6.f; g.tuck = 14.f; g.upper = 0.4f; g.trail = 0.f; return g;
}
inline SideGait BackRun() {
    SideGait g; g.hips = 0.f; g.toes = 0.f; g.chest = 0.f; g.lean = 3.f; g.land = 24.f; g.push = 10.f; g.tuck = 18.f; g.upper = 0.7f; g.trail = 0.f; g.elbow = 12.f; return g;
}
// v19: standing over planted boots: breathing (a loop), coming to a stop, landing softly and from high up.
enum StandClip { kStBreathe, kStSettle, kStLand, kStLandHard, kStCount };
Clip MakeStand(const Clip& idle, const std::vector<Bone>& bones, int id,bool plus=false,const Clip* walk=nullptr);   // walk: he looks ahead as he lands and stops, and the fall's pose runs out
constexpr float kSoarTurn = 0.72f, kFallTurn = 0.46f;   // seconds a round
// Deluxe, on the spot: he lands on something that moves and finds his balance; everything here is found; and what he does when
// he has to wait (in the cold he hugs himself and shakes; or he stamps his boots).
enum ExtraClip { kExWobble, kExCheer, kExShiver, kExStamp, kExCount };
constexpr float kExtraTime[kExCount] = { 0.95f, 1.5f, 2.6f, 1.7f };
Clip MakeExtra(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, int id);
Clip MakeAir(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, bool falling);   // Deluxe: thrown up by a jump pad / a long fall (loops)
Clip MakeJump(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones,bool plus=false);   // phase = vertical speed (see the .cpp)
// The Definitive edition's rabbit. Still: one moment of a clip, held (to build on a hero whose idle never stands still).
Clip Still(const Clip& c, float phase);
Clip MakeRest(const Clip& idle, const std::vector<Bone>& bones);   // he stands: the pose his Deluxe clips are built on
bool HasEars(const std::vector<Bone>& bones);   // two chains on the head, where Santa has the one of his hat
Clip MakeSomersault(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, bool plus=false);
// v19.1 ledges: hanging, along the edge (one cycle = kShimmyCycle metres to his right), up, up a low block, turning
// around to catch the edge, leaping off it.
enum LedgeClip { kLeHang = 0, kLeShimmy, kLeClimb, kLeLow, kLeCatch, kLeLeap, kLeCount };
constexpr float kShimmyCycle = 0.48f;
Clip MakeLedge(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, int id);
Clip MakeSideGait(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, float angle, const SideGait& gait);
// Walking backward: the stock run played backwards (as the game does) with a shorter stride, quieter
// arms held a little out from the body, and the chest upright. Play it at (speed / run speed) / stride.
struct BackStyle {
    float stride = 0.8f;           // x the stock leg swing
    float armSwing = 0.55f;
    float armsOut = 10.f;          // degrees the free arm is held out sideways
    float chestBack = 3.f;         // degrees the chest leans back
    float headSwing = 0.6f;
};
Clip MakeBackpedal(const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, const BackStyle& style = {});
// Lean into a turn, applied live to a playing clip: the root's rotation keys are rewritten in place
// (the arrays never move, the game only borrows them). rightDegrees > 0 leans to Santa's right.
struct LeanTrack { uint32_t first = 0, count = 0; std::vector<Vec4> base; };
LeanTrack PrepareLean(const Clip& clip);
void ApplyLean(Clip& clip, const LeanTrack& track, float rightDegrees);
// Cycle position (0..1) at which a leg's boot comes down in a looping clip, for timing its step sound.
float PlantPhase(const Clip& clip, const std::vector<Bone>& bones, bool rightLeg);
Clip MakeProbe(const Clip& idle, int set); // dev: one test rotation per frame
// v5.24 movement-set moves (proxy/moveset.cpp says which one plays). Flips reuse MakeDash's tucked
// somersault; the rest are built from the idle pose. Ball loops (one forward roll per cycle, the same
// values at both ends); the others are one-shots driven by the move's own timer.
enum MoveClip { kMvNone = -1, kMvCrouch = 0, kMvJump2, kMvJump3, kMvLong, kMvBack, kMvSideL, kMvSideR, kMvKick,
                kMvPoundSpin, kMvPoundDrop, kMvPoundLand, kMvSkid, kMvBall,
                kMvJumpUp, kMvLand,   // v5.25 "Jump animations: Acrobat": the springy jump and the landing crouch
                // v5.30 Adventurer: ledge hang + climb, roll, side hops, guard, the sack swings, the jump attack, knockback
                kMvHang, kMvClimb, kMvRoll, kMvSideHopL, kMvSideHopR, kMvGuard, kMvSwipe1, kMvSwipe2, kMvSlam, kMvSpinAtk,
                kMvJumpAtk, kMvJumpAtkLand, kMvKnock,
                kMvReady,   // v5.33: the combat stance (locked on, standing)
                kMvWhirl, kMvSlide, kMvFlop, kMvFlopLand,   // v5.36 Whirlwind: the spin, the slide, the belly flop drop + landing
                kMvJumpArc,  // v5.37 the Lively jump: take-off (0) -> rise -> top (0.5) -> fall (1); jumpanim drives the phase from vy
                kMvSettle,   // v5.37 coming to a stop from a run: the weight rocks forward and back, arms and sack swing on
                kMvFinish,   // v19.3 the third swing: a full turn on the ground with the sack at arm's length
                kMvGlide, kMvGlideR, kMvGlideL, kMvGlideB,   // v23 the dash on the ground: ahead, to his right, left, back
                kMvDive, kMvDiveR, kMvDiveL, kMvDiveB,       // v44 the dash in the air, the same four ways
                kMvWall,     // v120 down along a wall, his face to it: a hand and both boots on it, the sack and the hat blown up behind him
                kMvCount };
const char* MoveClipName(int id);
bool MoveClipLoops(int id);
Clip MakeMove(int id, const Clip& idle, const std::vector<Bone>& bones);
// v19.3: the sack swings (kMvSwipe1, kMvSwipe2, kMvFinish, kMvSpinAtk): the sack flies out from his hand, a boot steps
// in and stays planted. 0 ahead of him the hit passes at about a third of the clip.
bool IsSwing(int id);
Clip MakeSwing(int id, const Clip& walk, const Clip& idle, const std::vector<Bone>& bones);
// v44: the dash in the air. The dash plays 0 .. kDiveHold, the way out of it the rest in kDiveOut seconds.
inline bool IsDive(int id) { return id >= kMvDive && id <= kMvDiveB; }
constexpr float kDiveHold = 0.55f, kDiveOut = 0.2f;
Clip MakeDive(int id, const Clip& walk, const Clip& idle, const std::vector<Bone>& bones, bool plus=false);   // plus: also kMvGlide..: the dash along the ground
// v97: the other moves again, with planted boots, a sack with weight and a hat that follows (Enhanced and Enhanced Plus). The
// stances (guard, ready) come up until kStanceIn and then go round from there to the end.
constexpr bool IsStunt(int id) {
    return id == kMvJumpAtk || id == kMvJumpAtkLand || id == kMvPoundDrop || id == kMvPoundLand || id == kMvKnock || id == kMvKick || id == kMvGuard ||
           id == kMvReady || id == kMvSlide || id == kMvSideHopL || id == kMvSideHopR || id == kMvWall;
}
constexpr float kStanceIn = 6.f / 64.f, kStanceTurn = 1.8f;   // part of the clip; seconds for one breath
Clip MakeStunt(int id, const Clip& idle, const std::vector<Bone>& bones);
// The moves made from the run as well as the idle pose.
inline bool NeedsWalk(int id) { return IsSwing(id) || IsDive(id); }
inline Clip MakeFromWalk(int id, const Clip& walk, const Clip& idle, const std::vector<Bone>& bones) {
    return IsDive(id) ? MakeDive(id, walk, idle, bones) : MakeSwing(id, walk, idle, bones);
}
// The Speed set's high-speed run: the lively run leaning hard into the speed, quieter arms.
inline RunStyle SpeedRunStyle() {
    // v5.26: the sprint: a strong lean, the arms quiet and low, the elbows a little bent.
    RunStyle s; s.lean = 14.f; s.armSwing = 0.35f; s.sackSwing = 0.6f; s.chestSwing = 1.1f; s.headSwing = 0.6f; s.elbow = 20.f;
    s.bounce = 1.2f; s.hipTwist = 4.f; s.stride = 1.5f; return s;
}
// v5.26 "Running: Acrobat / Speed": a bouncy run with high knees and pumping bent arms, and a leaning
// long-striding run; each with a calmer walk for a slow stick. All from the stock run's legs and timing.
inline RunStyle AcrobatRunStyle() {
    RunStyle s; s.bounce = 1.8f; s.stride = 1.45f; s.knee = 1.7f; s.armSwing = 2.0f; s.sackSwing = 1.2f; s.elbow = 50.f;
    s.chestSwing = 1.3f; s.headSwing = 0.6f; s.lean = 6.f; return s;
}
inline RunStyle AcrobatWalkStyle() {
    // v5.27: long, calm steps (v5.26 used short ones, 0.8: at walking speed the legs then cycled faster than in the run).
    RunStyle s; s.stride = 1.45f; s.bounce = 0.45f; s.knee = 1.1f; s.armSwing = 1.25f; s.sackSwing = 1.f; s.elbow = 25.f;
    s.chestSwing = 1.1f; s.headSwing = 0.8f; s.lean = 2.f; s.hipTwist = 3.f; return s;
}
inline RunStyle SpeedRunStyle2() {
    RunStyle s; s.lean = 10.f; s.stride = 1.6f; s.knee = 1.5f; s.armSwing = 1.4f; s.sackSwing = 1.f; s.elbow = 60.f;
    s.bounce = 1.0f; s.headSwing = 0.6f; return s;
}
inline RunStyle SpeedWalkStyle() {
    RunStyle s; s.stride = 1.5f; s.bounce = 0.4f; s.armSwing = 1.0f; s.sackSwing = 1.f; s.elbow = 15.f; s.lean = 3.f;
    s.hipTwist = 3.f; s.knee = 1.05f; return s;
}
// v5.27: the Lively style's walk (a slow stick): long relaxed steps, little bounce, an easy arm swing.
inline RunStyle LivelyWalkStyle() {
    RunStyle s; s.stride = 1.4f; s.bounce = 0.45f; s.knee = 1.05f; s.armSwing = 1.1f; s.sackSwing = 1.f; s.chestSwing = 1.f;
    s.headSwing = 0.8f; s.lean = 1.f; s.hipTwist = 3.f; return s;
}

// Binary layout of ani::CAnimation on this 32-bit game. The engine only borrows these
// buffers during playback; it must never destroy a mod-owned NativeClip.
struct NativeArray { void* allocation; void* data; uint32_t size, capacity; };
struct NativeClip {
    uint32_t loop = 1, trackCount = 0;
    float duration = 0;
    NativeArray tracks{}, times{}, values{};
    void *eventsBegin = nullptr, *eventsEnd = nullptr, *eventsCapacity = nullptr;
    char name[16] = {};
    uint32_t nameLength = 0, nameCapacity = 15;
};
struct RuntimeClip {
    Clip clip;
    NativeClip native;
    void Bind(const char* name); // call only after the backing Clip has reached its final address
};
}
