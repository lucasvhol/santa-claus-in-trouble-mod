#pragma once
// v108 Blizzard: several of the mode's sounds at once can be more than the output can carry. This turns all of them down
// together for the moment in which they would be (never up), 2 ms ahead so that nothing is bent, and slowly back.
#include <algorithm>
#include <cmath>
#include <vector>

namespace scit::shooter::sfx {

class Ceiling {
public:
    static constexpr float kMost = .97f;
    void Reset(int channels, int rate) {
        ways_ = std::max(1, channels); ahead_ = std::max(16, rate / 500);
        line_.assign(size_t(ahead_) * size_t(ways_), 0.f); need_.assign(size_t(ahead_), 1.f); held_.assign(size_t(ahead_), 1.f);
        back_ = 1.f - std::exp(-1.f / (.080f * float(rate)));
        at_ = 0; calm_ = ahead_ * 2; now_ = 1.f;
    }
    int Late() const { return ahead_ - 1; }            // frames it comes out later
    void Run(const float* in, float* out, int frames) {   // in may be out; in == nullptr: silence
        for (int f = 0; f < frames; ++f) {
            float p = 0.f;
            float* const slot = &line_[size_t(at_) * size_t(ways_)];
            for (int c = 0; c < ways_; ++c) {
                const float v = in ? in[f * ways_ + c] : 0.f;
                slot[c] = std::isfinite(v) ? v : 0.f;
                p = std::max(p, std::fabs(slot[c]));
            }
            need_[size_t(at_)] = p > kMost ? kMost / p : 1.f;
            calm_ = p > kMost ? 0 : calm_ + 1;
            float by = 1.f;
            if (calm_ >= ahead_ && now_ > .9999f) { now_ = 1.f; held_[size_t(at_)] = 1.f; if (rest_ < ahead_) ++rest_; }
            else {
                const float m = calm_ >= ahead_ ? 1.f : *std::min_element(need_.begin(), need_.end());
                now_ = m < now_ ? m : now_ + (m - now_) * back_;
                held_[size_t(at_)] = now_;
                rest_ = 0;
            }
            if (rest_ < ahead_) { float sum = 0.f; for (float h : held_) sum += h; by = std::min(1.f, sum / float(ahead_)); }
            const int old = at_ + 1 == ahead_ ? 0 : at_ + 1;
            for (int c = 0; c < ways_; ++c) out[f * ways_ + c] = line_[size_t(old) * size_t(ways_) + size_t(c)] * by;
            at_ = old;
        }
        calm_ = std::min(calm_, 1 << 20);
    }
private:
    std::vector<float> line_, need_, held_;
    int ways_ = 2, ahead_ = 96, at_ = 0, calm_ = 0, rest_ = 0;
    float now_ = 1.f, back_ = .0003f;
};

} // namespace scit::shooter::sfx
