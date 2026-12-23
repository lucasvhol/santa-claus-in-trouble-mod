#pragma once
// v19 "Santa animations: Enhanced": which clip plays for the game's own walking, jumping and standing (unit-tested; no
// game access). Asked once an animation update, only while no move of the mod plays its own clip.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::anim::loco {

enum class Pose { Stock, Idle, Ahead, Back, Jump, Flip, Land, LandHard, Settle, Turn, Soar, Fall, Wobble, Cheer, Shiver, Stamp };   // Soar, Fall: Deluxe, faster than a jump goes (a jump pad, a long fall)
constexpr float kWaitFirst = 9.f, kWaitNext = 13.f;   // s he stands before he shivers or stamps, and again
constexpr float kExtraLength[4] = { 0.95f, 1.5f, 2.6f, 1.7f };   // Wobble .. Stamp (santa_anim::kExtraTime)
constexpr float kSoarFrom = 1.12f, kSoarUntil = 0.80f, kFallFrom = 1.3f, kFallUntil = 1.0f;   // of the speed at a take-off
// The gaits: ahead 0 walk, 1 jog, 2 run, 3 sprint; back 0 walk, 1 run. Speeds in m/s.
constexpr float kAheadEdges[3] = { 2.6f, 4.7f, 8.1f }, kBackEdge = 2.8f, kEdgeHold = 0.3f;
constexpr float kGaitHold = 0.13f;       // s a gait plays before the next may take over (the player blends two clips)
constexpr float kTurnFrom = 55.f, kTurnUntil = 28.f;   // degrees a second he starts and stops stepping at
constexpr float kAirGrace = 0.12f;       // s off the ground that still count as running (bumps, steps)

struct Input {
    int state = 0;                       // the game's: 0 idle, 1 walk, 2 walk back, 4 jump, 5 fall
    float ground = 0.f;                  // m/s he is moved at
    float vy = 0.f, jump = 8.f;          // m/s now, and at a take-off
    float gravity = 9.2f, run = 6.f;
    bool grounded = true, pressed = false;   // pressed: jump went down a moment ago
    float turn = 0.f;                    // degrees a second, + = to his right
    bool steps = false;                  // v22: steps for turning on the spot and for every stop
    bool sprint = false;                 // the Adventure sprint: its own gait, however fast he runs
    float dt = 1.f / 60.f;
    bool plus = false;
    bool riding = false;                 // what he stands on moves
    bool cheer = false;                  // the last present here was found a moment ago
    bool cold = true, rests = true;      // rests: the game plays none of its own idle moves now
};
struct Output {
    Pose pose = Pose::Stock;
    int gait = 0;
    float phase = 0.f, length = 1.f;     // Jump / Flip / Land / Settle are driven by the phase
    uint32_t serial = 0;                 // a new number starts the clip over
};

inline int Gait(float speed, int now, const float* edges, int count) {
    int g = 0;
    for (int i = 0; i < count; ++i) {
        const float e = edges[i] + (now < 0 ? 0.f : now > i ? -kEdgeHold : kEdgeHold);
        if (speed > e) g = i + 1;
    }
    return g;
}

class Chooser {
public:
    void Reset() { *this = Chooser{}; }
    Output Step(const Input& in) {
        if (!in.grounded || in.state != 0) { still_ = 0.f; waits_ = 0; }
        const float up = in.vy - vy_;
        if (in.grounded) {
            if (!ground_) Landed(in);
            air_ = 0.f;
            jumped_ = soar_ = drop_ = false;
        } else {
            air_ += in.dt;
            if (in.pressed && in.vy > 0.5f * in.jump && (ground_ || up > 0.4f * in.jump)) {
                // Off the floor it is the jump; a second one in the air turns over.
                if (jumped_ || air_ > 0.2f) Start(Pose::Flip, std::clamp(in.vy / std::max(1.f, in.gravity), 0.4f, 0.75f));
                jumped_ = true;
            }
            if (in.vy < 0.f) fall_ = std::max(fall_, -in.vy);
        }
        ground_ = in.grounded;
        vy_ = in.vy;
        time_ += in.dt;
        // (what he landed on is only known a step later: the wobble begins as the landing does, so it takes over in the middle of it)
        if (in.plus && in.grounded && in.riding && (one_ == Pose::Land || one_ == Pose::LandHard) && time_ < 0.10f) { one_ = Pose::Wobble; length_ = kExtraLength[0]; ++serial_; }
        if (!in.cheer) cheered_ = false;
        if (one_ != Pose::Stock && time_ >= length_) one_ = Pose::Stock;

        Output out;
        out.serial = serial_;
        if (!in.grounded && (jumped_ || air_ > kAirGrace || in.state == 4)) {
            gait_ = back_ = -1;
            ran_ = went_ = 0.f;
            if (one_ == Pose::Flip) return Timed(out);
            one_ = Pose::Stock;
            const float fast = in.vy / std::max(1.f, in.jump);
            soar_ = in.plus && fast > (soar_ ? kSoarUntil : kSoarFrom);
            drop_ = in.plus && -fast > (drop_ ? kFallUntil : kFallFrom);
            if (soar_ || drop_) { out.pose = soar_ ? Pose::Soar : Pose::Fall; return out; }
            const float k = std::clamp(fast, -1.f, 1.f);
            out.pose = Pose::Jump;
            out.phase = std::min(0.5f - 0.5f * k, 0.999f);
            return out;
        }
        // Show only the compression while carrying momentum into the next stride.
        // A fresh jump always wins above. This never locks input or changes physics.
        if(in.plus && in.grounded && (in.state==1 || in.state==2) &&
           (((one_==Pose::Land || one_==Pose::Wobble) && time_<.073f) || (one_==Pose::LandHard && time_<.116f)))
            return Timed(out);
        held_ += in.dt;
        if (in.state == 1 || (in.state >= 4 && gait_ >= 0)) {
            one_ = Pose::Stock;
            ran_ = in.ground > 0.6f * in.run ? ran_ + in.dt : ran_;
            went_ += in.dt;
            const int g = in.sprint && in.ground > kAheadEdges[1] ? 3 : Gait(in.ground, gait_, kAheadEdges, 3);
            if (gait_ < 0 || (g != gait_ && held_ >= kGaitHold)) { gait_ = g; held_ = 0.f; }
            back_ = -1;
            out.pose = Pose::Ahead;
            out.gait = gait_;
            return out;
        }
        if (in.state == 2) {
            one_ = Pose::Stock;
            const int g = Gait(in.ground, back_, &kBackEdge, 1);
            if (back_ < 0 || (g != back_ && held_ >= kGaitHold)) { back_ = g; held_ = 0.f; }
            gait_ = -1;
            ran_ = 0.f;
            out.pose = Pose::Back;
            out.gait = back_;
            return out;
        }
        if (in.state >= 4) {   // the game's state lags a frame behind the take-off and the landing
            if (one_ == Pose::Land || one_ == Pose::LandHard) return Timed(out);
            out.pose = Pose::Jump;
            out.phase = std::min(0.5f - 0.5f * std::clamp(in.vy / std::max(1.f, in.jump), -1.f, 1.f), 0.999f);
            return out;
        }
        if (in.state != 0) { gait_ = back_ = -1; return out; }
        if (gait_ >= 0 && (ran_ > 0.4f || (in.steps && went_ > 0.25f)) && one_ == Pose::Stock) Start(Pose::Settle, in.steps && ran_ <= 0.4f ? 0.4f : 0.5f);
        gait_ = back_ = -1;
        ran_ = went_ = 0.f;
        if (in.plus && in.cheer && !cheered_ && one_ != Pose::Wobble) { cheered_ = true; still_ = 0.f; Start(Pose::Cheer, kExtraLength[1]); }
        const float turn = std::fabs(in.turn);
        turning_ = in.steps && turn > (turning_ ? kTurnUntil : kTurnFrom) && (one_ == Pose::Stock || one_ == Pose::Flip || one_ == Pose::Settle || one_ == Pose::Shiver || one_ == Pose::Stamp);
        if (turning_) {
            one_ = Pose::Stock;
            still_ = 0.f;
            out.pose = Pose::Turn;
            out.gait = in.turn > 0.f ? 1 : 0;
            return out;
        }
        out.serial = serial_;
        if (one_ != Pose::Stock && one_ != Pose::Flip) return Timed(out);
        still_ += in.dt;
        if (in.plus && in.rests && still_ > (waits_ ? kWaitNext : kWaitFirst)) {
            still_ = 0.f;
            const bool shiver = in.cold && waits_++ % 2 == 0;
            if (!in.cold) waits_ = std::max(waits_, 1);
            Start(shiver ? Pose::Shiver : Pose::Stamp, kExtraLength[shiver ? 2 : 3]);
            out.serial = serial_;
            return Timed(out);
        }
        out.pose = Pose::Idle;
        return out;
    }

private:
    Pose one_ = Pose::Stock;             // the one-shot playing
    float time_ = 0.f, length_ = 1.f, air_ = 0.f, vy_ = 0.f, fall_ = 0.f, ran_ = 0.f, held_ = 0.f, went_ = 0.f;
    bool turning_ = false, ground_ = true, jumped_ = false, soar_ = false, drop_ = false, cheered_ = false;
    float still_ = 0.f;                  // s he has stood there
    int waits_ = 0;
    int gait_ = -1, back_ = -1;
    uint32_t serial_ = 1;

    void Start(Pose p, float length) { one_ = p; length_ = length; time_ = 0.f; ++serial_; }
    void Landed(const Input& in) {
        one_ = Pose::Stock;
        if (air_ > 0.25f) {
            const bool hard = fall_ > 1.3f * in.jump;
            Start(hard ? Pose::LandHard : Pose::Land, hard ? 0.42f : 0.26f);
        }
        fall_ = 0.f;
    }
    Output Timed(Output out) const {
        out.pose = one_;
        out.length = length_;
        out.phase = std::min(time_ / length_, 0.999f);
        return out;
    }
};

// Degrees he leans to his right while turning (the turn in degrees a second, + = right).
inline float TurnLean(float turn, float ground) { return std::clamp(turn * 0.035f * std::min(1.f, ground / 6.f), -7.f, 7.f); }

} // namespace scit::anim::loco
