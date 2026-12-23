#pragma once
// v42: standing on something that moves. The game moves Santa in steps of 1/60 s, but moves and draws the platforms once a
// frame, so between two steps a fast board slid on under him. Here: where he is drawn in each picture. No game code.
#include <algorithm>
#include <cmath>

namespace scit::gameplay::ride {

struct V3 { double x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 operator*(V3 a, double k) { return { a.x * k, a.y * k, a.z * k }; }
inline double Len(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

// A place and a rotation, as the images of the three axes.
struct Frame {
    V3 ax{ 1, 0, 0 }, ay{ 0, 1, 0 }, az{ 0, 0, 1 }, at;
    V3 World(V3 l) const { return ax * l.x + ay * l.y + az * l.z + at; }
    V3 Local(V3 w) const {
        const V3 d = w - at;
        return { ax.x * d.x + ax.y * d.y + ax.z * d.z, ay.x * d.x + ay.y * d.y + ay.z * d.z, az.x * d.x + az.y * d.y + az.z * d.z };
    }
    bool Sane() const {
        for (const V3& a : { ax, ay, az }) if (!(std::fabs(Len(a) - 1.0) < 0.02)) return false;
        return std::isfinite(at.x) && std::isfinite(at.y) && std::isfinite(at.z);
    }
};
inline Frame FromQuat(double x, double y, double z, double w, V3 at) {
    return { { 1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y) },
             { 2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x) },
             { 2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y) }, at };
}

constexpr double kStep = 1.0 / 60.0;
constexpr double kBlend = 0.1;      // s to take over or let go
constexpr double kTooFar = 1.5;     // m: a respawn or a wrong reading, not a ride

// The drawn Santa = his real place + Offset().
class Follow {
public:
    // After each physics step. board: what he stands on (null = nothing that moves), physics: its pose in that step.
    void Step(const void* board, const Frame& physics, V3 feet) {
        if (!board) { board_ = nullptr; return; }
        const V3 l = physics.Local(feet);
        prev_ = board == board_ ? cur_ : l;
        cur_ = l;
        if (Len(cur_ - prev_) > 1.0) prev_ = cur_;
        board_ = board;
    }
    const void* Board() const { return board_; }
    V3 Place() const { return cur_; }          // on it, in its own frame
    // Once a picture, after the steps. drawn: the board as it is drawn now (null = unknown), feet: his real place.
    V3 Picture(double dt, int steps, const Frame* drawn, V3 feet) {
        dt = std::clamp(dt, 0.0, 1.0 / 30.0);
        left_ = std::clamp(left_ + dt - steps * kStep, 0.0, kStep);
        const void* source = drawn && board_ ? board_ : nullptr;
        V3 raw;
        // His own walking comes in steps too: shown evenly, up to one step late.
        if (source) raw = drawn->World(prev_ + (cur_ - prev_) * (left_ / kStep)) - feet;
        if (Len(raw) > kTooFar) { raw = {}; source = nullptr; }
        if (source != source_) {                  // on, off or over to another one: from where he was drawn, not in a jump
            rest_ = offset_ - raw;
            if (Len(rest_) > kTooFar) rest_ = {};
            restLeft_ = kBlend;
            source_ = source;
        }
        restLeft_ = std::max(0.0, restLeft_ - dt);
        offset_ = raw + rest_ * (restLeft_ / kBlend);
        return offset_;
    }
    V3 Offset() const { return offset_; }
    bool Active() const { return source_ || restLeft_ > 0.0; }
    bool Still() const { return source_ && restLeft_ <= 0.0 && Len(cur_ - prev_) < 0.005; }   // stands, taken over completely
    void Reset() { *this = Follow{}; }

private:
    const void* board_ = nullptr;
    const void* source_ = nullptr;
    V3 prev_, cur_, offset_, rest_;
    double left_ = 0.0, restLeft_ = 0.0;
};

} // namespace scit::gameplay::ride
