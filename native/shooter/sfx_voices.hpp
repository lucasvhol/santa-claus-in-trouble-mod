#pragma once
// v107, v108 Blizzard: every weapon sounds like what it is made of. (The first set built all seven shots from the same burst of
// noise and the same falling tone, and all eight weapons shared seven reload sounds; the user chose these over it, and it is
// gone.) Each has its own material, room and rhythm:
//   the cane          a whistle of air through its crook, hard candy
//   Cracker Pistol    a paper cracker: a double snap in a cardboard tube, and the paper coming down
//   Tinsel SMG        clockwork: felt puffs, a tin tick at every shot, a ratchet and a spring
//   Candy Cane Rifle  a punch, and candy that breaks in it; iron and wood
//   Chimney Shotgun   a boom inside a flue, rubble after it; a stove's iron, brick and fire
//   Icicle Rifle      a frozen lake: a crack that runs away under the ice and comes back; ice and brass
//   Bauble Launcher   a cork out of a tube, a glass ball singing in it
//   Star Cannon       deep, a star flying off, a warm chord
//   a hit             snow and wood; in the head, two notes of glass; the last one, wood falling back into the snow
// Made from nothing; warm (little above 4 kHz), and as loud as an ear finds them (Loud). Two channels.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace scit::shooter::voice {

constexpr int kRate = 44100, kGuns = 8, kMarks = 8, kSets = 9;   // kMarks: what he hears of a hit, beside the eight weapons
constexpr int kStored = kRate / 2;                     // what Make gives, per second: there is nothing above 4 kHz in them, and half of it is half the file
constexpr float kPi2 = 6.2831853f;

// What one weapon can be heard doing.
enum Slot { Shot0, Shot1, Shot2, Shot3, Draw, Dry, Out, In, Back, Home, Round, Latch, Wind, Lift, Lock, Stab, Blast, kSlots };
constexpr int kShots = 4;                    // a shot (and a hit) is never twice the same: one of four
enum Mark { Hit = Shot0, Head = Draw, Kill = Dry };   // the slots of kMarks
constexpr int Number(int gun, int slot) { return gun * kSlots + slot; }
// s from the start of a sound to the moment it is about: a slide is heard before the stop it runs into.
constexpr float Lead(int gun, int slot) {
    switch (Number(gun, slot)) {
    case Number(1, In): return .080f; case Number(1, Back): return .044f;
    case Number(2, In): return .075f; case Number(2, Back): return .036f;
    case Number(3, In): return .078f; case Number(3, Back): return .050f;
    case Number(4, Out): return .115f; case Number(4, Round): return .060f; case Number(4, Back): return .108f; case Number(4, Home): return .088f;
    case Number(5, In): return .095f; case Number(5, Back): return .108f; case Number(5, Home): return .098f;
    case Number(6, Round): return .075f; case Number(7, In): return .085f;
    default: return 0.f;
    }
}
constexpr int kCount = kSets * kSlots;

struct Rng {
    uint32_t x;
    explicit Rng(uint32_t seed) : x(seed * 2654435761u + 977u) { for (int i = 0; i < 4; ++i) (*this)(); }
    float operator()() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return float(x >> 8) / 8388608.f - 1.f; }   // -1 .. 1
    float In(float a, float b) { return a + (b - a) * (.5f + .5f * (*this)()); }
};
struct Wave {
    std::vector<float> s;
    explicit Wave(float seconds) : s(size_t(seconds * float(kRate)), 0.f) {}
    int n() const { return int(s.size()); }
    float Len() const { return float(s.size()) / float(kRate); }
};
// A filter that may move while it works: the part below, around and above f.
struct Filter {
    float a = 0.f, b = 0.f;
    struct Parts { float low, band, high; };
    Parts Step(float x, float f, float q) {
        const float g = std::tan(kPi2 * .5f * std::min(f, 18000.f) / float(kRate)), k = 1.f / q, h = 1.f / (1.f + g * (g + k));
        const float v3 = x - b, v1 = h * a + g * h * v3, v2 = b + g * h * a + g * g * h * v3;
        a = 2.f * v1 - a; b = 2.f * v2 - b;
        return { v2, v1 * k, x - k * v1 - v2 };
    }
};

// ---- what a sound is put together from ----
// The pressure wave of something that goes off: up at once, under after `T` s, and back. Short: a snap; long: a boom.
inline void Pop(Wave& w, float at, float gain, float T, float soft = 6000.f) {
    const float k = 1.f - std::exp(-kPi2 * soft / float(kRate));
    float y = 0.f, y2 = 0.f;
    for (int i = int(at * kRate), n = 0; i < w.n() && float(n) < 9.f * T * kRate; ++i, ++n) {
        const float t = float(n) / float(kRate) / T;
        y += k * ((1.f - t) * std::exp(-1.4f * t) - y); y2 += k * (y - y2);
        w.s[size_t(i)] += y2 * gain;
    }
}
// Air: noise around a pitch that goes from f0 to f1 in the first `move` s.
inline void Air(Wave& w, float at, float gain, float f0, float f1, float q, float attack, float decay, float move, uint32_t seed) {
    Rng r(seed);
    Filter one, two;
    const float even = std::sqrt(q * 1200.f / std::max(60.f, std::min(f0, f1)));   // as loud narrow or low as wide
    for (int i = int(at * kRate), n = 0; i < w.n() && float(n) < (attack + decay * 7.f) * kRate; ++i, ++n) {
        const float t = float(n) / float(kRate), k = std::min(1.f, t / std::max(1e-4f, move)), f = f0 * std::pow(f1 / f0, k);
        const float env = (1.f - std::exp(-3.f * t / attack)) * std::exp(-std::max(0.f, t - attack) / decay);
        w.s[size_t(i)] += two.Step(one.Step(r(), f, q).band, f, .6f).low * even * env * gain;
    }
}
// A tone that falls (or rises) from f0 to f1, most of the way in `fall` s. `drive` makes it rounder and fuller, so that
// small speakers have something of it too.
inline void Boom(Wave& w, float at, float gain, float f0, float f1, float fall, float decay, float attack = .002f, float drive = 0.f) {
    float ph = 0.f;
    for (int i = int(at * kRate), n = 0; i < w.n() && float(n) < (attack + decay * 7.f) * kRate; ++i, ++n) {
        const float t = float(n) / float(kRate), f = f1 + (f0 - f1) * std::exp(-t / fall);
        ph += kPi2 * f / float(kRate);
        const float env = std::min(1.f, t / attack) * std::exp(-std::max(0.f, t - attack) / decay);
        float v = std::sin(ph) * env;
        if (drive > 0.f) v = std::tanh(v * (1.f + drive) + .18f * drive * env) / std::tanh(1.f + drive);
        w.s[size_t(i)] += v * gain;
    }
}
// Things that are struck. Which tones they have over their lowest, how strong, how fast each is gone.
struct Mat { float ratio[6], amp[6], fade[6]; float grit; };   // grit: how much of the blow itself is heard
constexpr Mat kWood{ { 1.f, 2.57f, 4.10f, 5.9f, 0, 0 }, { 1.f, .45f, .20f, .08f, 0, 0 }, { 1.f, .55f, .35f, .25f, 0, 0 }, .55f };
constexpr Mat kCard{ { 1.f, 1.72f, 2.90f, 0, 0, 0 }, { 1.f, .55f, .25f, 0, 0, 0 }, { 1.f, .7f, .4f, 0, 0, 0 }, .95f };
constexpr Mat kTin{ { 1.f, 1.52f, 2.31f, 3.43f, 4.62f, 0 }, { 1.f, .70f, .50f, .30f, .14f, 0 }, { 1.f, .85f, .60f, .45f, .3f, 0 }, .35f };
constexpr Mat kIron{ { 1.f, 1.47f, 2.09f, 2.96f, 4.31f, 5.8f }, { 1.f, .65f, .60f, .35f, .18f, .07f }, { 1.f, .9f, .65f, .5f, .35f, .25f }, .45f };
constexpr Mat kBrick{ { 1.f, 1.63f, 2.36f, 3.7f, 0, 0 }, { 1.f, .6f, .35f, .2f, 0, 0 }, { 1.f, .7f, .5f, .3f, 0, 0 }, 1.1f };
constexpr Mat kGlass{ { 1.f, 2.32f, 4.25f, 0, 0, 0 }, { 1.f, .34f, .10f, 0, 0, 0 }, { 1.f, .55f, .3f, 0, 0, 0 }, .12f };
constexpr Mat kIce{ { 1.f, 1.83f, 2.90f, 4.05f, 0, 0 }, { 1.f, .60f, .34f, .14f, 0, 0 }, { 1.f, .7f, .45f, .3f, 0, 0 }, .60f };
constexpr Mat kCandy{ { 1.f, 1.34f, 2.18f, 3.1f, 0, 0 }, { .8f, 1.f, .45f, .2f, 0, 0 }, { 1.f, .8f, .5f, .35f, 0, 0 }, .75f };

inline void Knock(Wave& w, float at, float gain, const Mat& m, float f, float decay, uint32_t seed) {
    Rng r(seed);
    const int from = int(at * kRate);
    for (int p = 0; p < 6 && m.ratio[p] > 0.f; ++p) {
        const float fp = f * m.ratio[p] * r.In(.985f, 1.015f), d = decay * m.fade[p], hit = .0009f + .10f / fp;   // the higher, the sooner it speaks
        if (fp > 9000.f) break;
        const float step = kPi2 * fp / float(kRate);
        for (int i = from, n = 0; i < w.n() && float(n) < d * 7.f * kRate; ++i, ++n) {
            const float t = float(n) / float(kRate);
            w.s[size_t(i)] += std::sin(step * float(n)) * (1.f - std::exp(-t / hit * 2.f)) * std::exp(-t / d) * m.amp[p] * gain * .5f;
        }
    }
    if (m.grit > 0.f) {
        Filter k;
        const float fc = std::clamp(f * 3.2f, 400.f, 3200.f);
        for (int i = from, n = 0; i < w.n() && n < kRate / 40; ++i, ++n) w.s[size_t(i)] += k.Step(r(), fc, .7f).low * std::exp(-float(n) / (.0032f * kRate)) * m.grit * gain;
    }
}
// Many small ones: what breaks, falls, comes down. `early`: 1 spread evenly, more: most of them at once.
inline void Bits(Wave& w, float at, float len, float gain, int n, const Mat& m, float f0, float f1, float decay, uint32_t seed, float early = 2.f) {
    Rng r(seed);
    for (int i = 0; i < n; ++i) {
        const float u = std::pow(r.In(0.f, 1.f), early);
        Knock(w, at + len * u, gain * r.In(.45f, 1.f) * (1.f - .6f * u), m, f0 * std::pow(f1 / f0, r.In(0.f, 1.f)), decay * r.In(.7f, 1.3f), seed * 31u + uint32_t(i));
    }
}
// Paper: crumbs of noise, each in its own colour.
inline void Paper(Wave& w, float at, float len, float gain, int n, float f0, float f1, uint32_t seed, float early = 1.6f) {
    Rng r(seed);
    for (int i = 0; i < n; ++i) {
        const float u = std::pow(r.In(0.f, 1.f), early);
        Air(w, at + len * u, gain * r.In(.35f, 1.f) * (1.f - .65f * u), f0 * std::pow(f1 / f0, r.In(0.f, 1.f)), f0, 1.8f, .0012f, r.In(.003f, .009f), .03f, seed * 17u + uint32_t(i));
    }
}
// One thing drawn along another: rough or smooth, faster in the middle. f0 -> f1: longer or shorter becomes what sounds.
inline void Rub(Wave& w, float at, float len, float gain, float f0, float f1, float rough, uint32_t seed) {
    Rng r(seed);
    Filter a, b, slow;
    for (int i = int(at * kRate), n = 0; i < w.n() && float(n) < len * kRate; ++i, ++n) {
        const float u = float(n) / (len * kRate), f = f0 + (f1 - f0) * u, x = r();
        const float grain = 1.f + rough * 5.f * slow.Step(r(), 38.f + 60.f * u, .8f).low;
        const float env = std::sin(3.14159f * std::pow(u, .8f));
        w.s[size_t(i)] += (a.Step(x, f, 1.3f).band + .45f * b.Step(x, f * 2.4f, 1.6f).band) * std::clamp(grain, 0.f, 2.6f) * env * env * gain * std::sqrt(700.f / f);
    }
}
// A tube, open at one end: what was put in goes up and down in it, `f` its lowest tone. The whole of the wave goes through.
inline void Tube(Wave& w, float f, float hold, float dull, float mix) {
    const float d = float(kRate) / (2.f * f);
    std::vector<float> line(size_t(d) + 2, 0.f);
    const float k = 1.f - std::exp(-kPi2 * dull / float(kRate)), part = d - std::floor(d);
    float lp = 0.f;
    size_t at = 0;
    for (float& v : w.s) {
        const size_t n = line.size();
        const float back = line[(at + 1) % n] * part + line[(at + 2) % n] * (1.f - part);   // (as long ago as the line is)
        lp += k * (back - lp);
        const float y = v - hold * lp;
        line[at] = y;
        at = (at + 1) % n;
        v = v * (1.f - mix) + y * mix;
    }
}
// A crack that runs away under ice: its high part comes first, the low part later. Real frozen lakes do this.
inline void Lake(Wave& w, float at, float gain, float f0, float f1, float fall, float decay, uint32_t seed) {
    Rng r(seed);
    for (int c = 0; c < 3; ++c) {                      // three ways it can take, a breath apart
        const float up = r.In(.94f, 1.06f), late = .0021f * float(c);
        float ph = r.In(0.f, 6.f), slow = 0.f;
        for (int i = int((at + late) * kRate), n = 0; i < w.n() && float(n) < decay * 7.f * kRate; ++i, ++n) {
            const float t = float(n) / float(kRate), f = (f1 + (f0 - f1) / (1.f + t / fall) / (1.f + t / fall)) * up;
            slow += .02f * (r() - slow);
            ph += kPi2 * f * (1.f + .25f * slow) / float(kRate);
            w.s[size_t(i)] += std::sin(ph) * std::min(1.f, t / .003f) * std::exp(-t / decay) * gain * .4f;
        }
    }
}
// Teeth of a ratchet.
inline void Teeth(Wave& w, float at, float gap, int n, float gain, const Mat& m, float f0, float f1, float decay, uint32_t seed) {
    for (int i = 0; i < n; ++i) {
        const float u = n > 1 ? float(i) / float(n - 1) : 0.f;
        Knock(w, at + gap * float(i), gain * (.7f + .3f * u), m, f0 + (f1 - f0) * u, decay, seed + uint32_t(i));
    }
}
// A soft voice: a tone with a slow start and two breaths of itself beside it.
inline void Hum(Wave& w, float at, float gain, float f0, float f1, float attack, float decay, float len) {
    for (float by : { .997f, 1.003f, 2.f }) {
        float ph = 0.f;
        const float g = by == 2.f ? .16f : .5f;
        for (int i = int(at * kRate), n = 0; i < w.n() && float(n) < len * kRate; ++i, ++n) {
            const float t = float(n) / float(kRate), k = std::min(1.f, t / len);
            ph += kPi2 * f0 * std::pow(f1 / f0, k) * by / float(kRate);
            w.s[size_t(i)] += std::sin(ph) * (1.f - std::exp(-2.5f * t / attack)) * std::exp(-t / decay) * std::min(1.f, (1.f - k) * 12.f) * g * gain;
        }
    }
}

// ---- where it is heard, and finished ----
struct Room { float time = .3f, wet = .1f, dull = 2500.f; float slap[3] = {}, back[3] = {}; };   // s until it is gone; how much; what comes back from far (s, how loud)
// v108: how loud it is, dB: half of it by the measure of studios (K weighting, a fifth of a second), which counts the bass in
// full, half as an ear hears it at an ordinary level (A weighting, an eighth), which hardly does. By the first alone these
// warm sounds came out 5 to 9 dB below everything else the mode plays.
inline float Level(const std::vector<float>& x, int ways, bool ear) {
    const int n = int(x.size()) / ways, win = ear ? kRate / 8 : kRate / 5;
    std::vector<double> sum(size_t(n) + 1, 0.0);
    for (int c = 0; c < ways; ++c) {
        // K: a shelf of 4 dB for the head and a high pass (BS.1770), as biquads; A: four high passes and two low passes of the first order
        double s1[2] = {}, s2[2] = {}, hp[4] = {}, before[4] = {}, lp[2] = {};
        static constexpr double kHigh[4] = { 20.6, 20.6, 107.7, 737.9 };
        const double dull = 1.0 - std::exp(-6.283185307 * 12194.0 / kRate);
        for (int i = 0; i < n; ++i) {
            double v = double(x[size_t(i) * size_t(ways) + size_t(c)]);
            if (ear) {
                for (int k = 0; k < 4; ++k) {
                    const double a = 1.0 / (1.0 + 6.283185307 * kHigh[k] / kRate), y = a * (hp[k] + v - before[k]);
                    before[k] = v; hp[k] = y; v = y;
                }
                for (double& l : lp) { l += dull * (v - l); v = l; }
                v *= 1.2589;
            } else {
                const double w1 = v + 1.6636551132 * s1[0] - .7125954280 * s1[1], y1 = 1.5308412300 * w1 - 2.6509799951 * s1[0] + 1.1690790799 * s1[1];
                s1[1] = s1[0]; s1[0] = w1;
                const double w2 = y1 + 1.9891696736 * s2[0] - .9891990357 * s2[1], y2 = w2 - 2.0 * s2[0] + s2[1];
                s2[1] = s2[0]; s2[0] = w2;
                v = y2;
            }
            sum[size_t(i) + 1] += v * v * (ways == 1 ? 2.0 : 1.0);
        }
    }
    double most = 1e-12;
    for (int i = 1; i <= n; ++i) sum[size_t(i)] += sum[size_t(i) - 1];
    for (int i = 0; i < std::max(1, n - win); i += kRate / 200) most = std::max(most, (sum[size_t(std::min(n, i + win))] - sum[size_t(i)]) / double(win));
    return float(-.691 + 10.0 * std::log10(most));
}
inline float Loud(const std::vector<float>& x, int ways) { return .5f * (Level(x, ways, false) + Level(x, ways, true)); }
// Turned up without changing what it is: where a peak would not fit, everything is turned down for that moment, soon enough
// before it and slowly after it, so nothing is bent.
inline void Fit(std::vector<float>& x, float most) {
    const int n = int(x.size()) / 2;
    const float rise = std::exp(-1.f / (.0012f * kRate)), fall = std::exp(-1.f / (.045f * kRate));
    std::vector<float> down(size_t(n), 0.f);           // dB
    for (int i = 0; i < n; ++i) {
        const float p = std::max(std::fabs(x[size_t(i) * 2]), std::fabs(x[size_t(i) * 2 + 1]));
        down[size_t(i)] = p > most ? 20.f * std::log10(p / most) : 0.f;
    }
    for (int i = 1; i < n; ++i) down[size_t(i)] = std::max(down[size_t(i)], down[size_t(i) - 1] * fall);
    for (int i = n - 2; i >= 0; --i) down[size_t(i)] = std::max(down[size_t(i)], down[size_t(i) + 1] * rise);
    for (int i = 0; i < n; ++i) if (down[size_t(i)] > 0.f) { const float g = std::pow(10.f, -down[size_t(i)] / 20.f); x[size_t(i) * 2] *= g; x[size_t(i) * 2 + 1] *= g; }
}
// Eight lines that feed each other: a tail without a rhythm of its own, other to the left ear than to the right.
inline std::vector<int16_t> Finish(const Wave& w, float loud, float cut, const Room& room) {
    const int n = w.n();
    std::vector<float> out(size_t(n) * 2, 0.f), in(w.s);
    {
        Filter low;                                    // nothing below what a speaker can do
        for (float& v : in) v = low.Step(v, 34.f, .7f).high;
    }
    for (int i = 0; i < n; ++i) out[size_t(i) * 2] = out[size_t(i) * 2 + 1] = in[size_t(i)];
    const float kd = 1.f - std::exp(-kPi2 * room.dull / float(kRate));
    std::vector<float> send(in);
    for (int s = 0; s < 3; ++s) {
        if (room.back[s] <= 0.f) continue;
        float lp = 0.f, lp2 = 0.f;
        const int late = int(room.slap[s] * kRate), side = int((.0011f + .0007f * float(s)) * kRate);
        const float left = s % 2 ? .55f : 1.f, right = s % 2 ? 1.f : .55f;
        for (int i = 0; i + late + side < n; ++i) {
            lp += kd * (in[size_t(i)] - lp); lp2 += kd * (lp - lp2);
            out[size_t(i + late + (s % 2 ? side : 0)) * 2] += lp2 * room.back[s] * left;
            out[size_t(i + late + (s % 2 ? 0 : side)) * 2 + 1] += lp2 * room.back[s] * right;
            send[size_t(i + late)] += lp2 * room.back[s] * .6f;
        }
    }
    if (room.wet > 0.f) {
        static constexpr int kLen[8] = { 1103, 1361, 1597, 1873, 2203, 2539, 2927, 3331 };
        std::array<std::vector<float>, 8> line;
        std::array<float, 8> lp{}, hold{};
        for (int k = 0; k < 8; ++k) { line[size_t(k)].assign(size_t(kLen[k]), 0.f); hold[size_t(k)] = std::pow(.001f, float(kLen[k]) / float(kRate) / room.time); }
        for (int i = 0; i < n; ++i) {
            float v[8], sum = 0.f;
            for (int k = 0; k < 8; ++k) { v[k] = line[size_t(k)][size_t(i % kLen[k])]; lp[size_t(k)] += kd * (v[k] - lp[size_t(k)]); v[k] = lp[size_t(k)]; sum += v[k] * hold[size_t(k)]; }
            for (int k = 0; k < 8; ++k) line[size_t(k)][size_t(i % kLen[k])] = v[k] * hold[size_t(k)] - .25f * sum + send[size_t(i)] * (k % 2 ? -.5f : .5f);
            out[size_t(i) * 2] += (v[0] + v[2] - v[4] - v[6]) * room.wet;
            out[size_t(i) * 2 + 1] += (v[1] - v[3] + v[5] - v[7]) * room.wet;
        }
    }
    for (int c = 0; c < 2; ++c) {
        Filter one, two;
        for (int i = 0; i < n; ++i) { float& v = out[size_t(i) * 2 + size_t(c)]; v = two.Step(one.Step(v, cut, .54f).low, cut, 1.3f).low; }
    }
    for (int go = 0; go < 3; ++go) {                   // (what Fit takes is given back, once or twice)
        const float gain = std::pow(10.f, (loud - Loud(out, 2)) / 20.f);
        for (float& v : out) v *= gain;
        Fit(out, .93f);
    }
    int end = n;                                       // what can no longer be heard is left off
    while (end > kRate / 10 && std::fabs(out[size_t(end - 1) * 2]) < .0020f && std::fabs(out[size_t(end - 1) * 2 + 1]) < .0020f) --end;
    end = std::min(n, end + kRate / 50);
    std::vector<int16_t> pcm(size_t(end / 2) * 2);
    const int fade = std::min(end, kRate / 12), start = kRate / 2000;
    for (int i = 0; i < end; ++i)
        for (int c = 0; c < 2; ++c) {
            float v = out[size_t(i) * 2 + size_t(c)];
            if (i >= end - fade) { const float k = float(end - 1 - i) / float(fade); v *= k * k; }
            if (i < start) v *= float(i) / float(start);
            out[size_t(i) * 2 + size_t(c)] = std::clamp(v, -1.f, 1.f) * 32000.f;
        }
    // Every other one, after what the half could not hold (above 11 kHz) is taken off.
    static const std::array<float, 24> kHalf = [] {
        std::array<float, 24> f{};
        float sum = 0.f;
        for (int k = 0; k < 24; ++k) {
            const float x = float(k) * .46f * kPi2 * .5f, win = .5f + .5f * std::cos(kPi2 * .5f * float(k) / 24.f);
            f[size_t(k)] = (k ? std::sin(x) / x : 1.f) * win;
            sum += (k ? 2.f : 1.f) * f[size_t(k)];
        }
        for (float& v : f) v /= sum;
        return f;
    }();
    for (int i = 0; i < end / 2; ++i)
        for (int c = 0; c < 2; ++c) {
            const auto at = [&](int k) { return k < 0 || k >= end ? 0.f : out[size_t(k) * 2 + size_t(c)]; };
            float v = at(i * 2) * kHalf[0];
            for (int k = 1; k < 24; ++k) v += (at(i * 2 - k) + at(i * 2 + k)) * kHalf[size_t(k)];
            pcm[size_t(i) * 2 + size_t(c)] = int16_t(std::clamp(v, -32000.f, 32000.f));
        }
    return pcm;
}

// ---- the weapons ----
constexpr float kSmall = -22.f;                        // how loud the small things are (dB, Loud); the shots have their own

inline std::vector<int16_t> Cane(int slot) {
    const uint32_t s = 100u + uint32_t(slot);
    const Room dry{ .22f, .10f, 2600.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {  // swung: air, and the crook whistles low in it
        Wave w(.55f);
        const float up = std::array{ 1.f, .88f, 1.10f, .95f }[size_t(slot)];
        Air(w, 0.f, .9f, 260.f * up, 620.f * up, .8f, .075f, .055f, .11f, s);
        Air(w, .015f, .55f, 420.f * up, 780.f * up, 7.f, .070f, .050f, .10f, s + 40u);
        Air(w, .10f, .30f, 700.f * up, 300.f * up, .9f, .020f, .070f, .12f, s + 60u);
        return Finish(w, -21.f, 3600.f, dry);
    }
    case Stab: {                                       // a thrust: shorter, and candy at the end of it
        Wave w(.45f);
        Air(w, 0.f, .9f, 380.f, 900.f, 1.f, .035f, .030f, .05f, s);
        Knock(w, .062f, .35f, kCandy, 620.f, .020f, s);
        Boom(w, .060f, .35f, 190.f, 120.f, .02f, .028f);
        return Finish(w, -20.5f, 3600.f, dry);
    }
    case Draw: {                                       // out of its wrapper
        Wave w(.55f);
        Paper(w, 0.f, .22f, .35f, 16, 900.f, 1900.f, s, 1.f);
        Knock(w, .19f, .40f, kCandy, 560.f, .026f, s);
        Knock(w, .25f, .28f, kCandy, 700.f, .022f, s + 1u);
        return Finish(w, kSmall, 3600.f, dry);
    }
    default: return {};
    }
}
inline std::vector<int16_t> Cracker(int slot) {
    const uint32_t s = 200u + uint32_t(slot);
    const Room dry{ .20f, .09f, 2800.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(.80f);
        Rng r(s);
        const float up = r.In(.95f, 1.05f), second = r.In(.0060f, .0095f);
        Pop(w, 0.f, .95f, .0010f, 4200.f);             // the strip of paper in it tears: twice
        Pop(w, second, .75f, .0014f, 3600.f);
        Air(w, 0.f, 2.1f, 1250.f * up, 540.f * up, .7f, .0006f, .018f, .03f, s);
        Boom(w, .001f, .46f, 330.f * up, 175.f * up, .012f, .026f, .0015f, .4f);
        Tube(w, 395.f * up, .66f, 2600.f, .45f);       // out of a cardboard tube
        Paper(w, .030f, .34f, .42f, 22, 700.f, 1900.f, s + 9u, 1.5f);   // and its paper comes down
        return Finish(w, -16.f, 4300.f, { .28f, .10f, 2400.f, { .083f, .0f, .0f }, { .10f, 0.f, 0.f } });
    }
    case Draw: {
        Wave w(.50f);
        Paper(w, 0.f, .20f, .40f, 18, 700.f, 1700.f, s, 1.f);
        Knock(w, .17f, .45f, kCard, 330.f, .022f, s);
        return Finish(w, kSmall - .5f, 3600.f, dry);
    }
    case Dry: { Wave w(.25f); Knock(w, 0.f, .8f, kCard, 520.f, .012f, s); Knock(w, .020f, .35f, kTin, 880.f, .010f, s + 1u); return Finish(w, kSmall + .5f, 4000.f, dry); }
    case Out: {                                        // the spent charge out of the grip: card along card, and a soft pop
        Wave w(.42f);
        Rub(w, 0.f, .11f, .55f, 520.f, 760.f, .5f, s);
        Boom(w, .105f, .55f, 300.f, 210.f, .02f, .022f);
        Paper(w, .11f, .10f, .16f, 6, 800.f, 1500.f, s);
        return Finish(w, kSmall, 3600.f, dry);
    }
    case In: {
        Wave w(.42f);
        Rub(w, 0.f, .085f, .50f, 740.f, 480.f, .5f, s);
        Knock(w, .080f, .85f, kCard, 235.f, .030f, s);
        Boom(w, .080f, .40f, 170.f, 125.f, .02f, .030f);
        return Finish(w, kSmall + .5f, 3600.f, dry);
    }
    case Back: { Wave w(.30f); Rub(w, 0.f, .050f, .50f, 900.f, 700.f, .7f, s); Knock(w, .044f, .50f, kTin, 610.f, .016f, s); return Finish(w, kSmall, 4000.f, dry); }
    case Home: { Wave w(.32f); Knock(w, 0.f, .75f, kCard, 390.f, .018f, s); Knock(w, .002f, .40f, kTin, 760.f, .022f, s + 1u); return Finish(w, kSmall + .5f, 4000.f, dry); }
    default: return {};
    }
}
inline std::vector<int16_t> Clockwork(int slot) {
    const uint32_t s = 300u + uint32_t(slot);
    const Room dry{ .18f, .08f, 2600.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {  // a felt puff and the tick of the works; four of them, so that a burst rattles
        Wave w(.34f);
        const float up = std::array{ 1.f, .90f, 1.08f, .955f }[size_t(slot)];
        Pop(w, 0.f, .55f, .0019f, 2600.f);
        Air(w, 0.f, 1.7f, 620.f * up, 280.f * up, .7f, .0012f, .019f, .02f, s);
        Boom(w, 0.f, .42f, 215.f * up, 150.f * up, .012f, .024f, .002f, .5f);
        Knock(w, .004f, .50f, kTin, 545.f * up, .017f, s);
        Knock(w, .030f, .26f, kTin, 730.f * up, .012f, s + 7u);   // and back for the next
        Air(w, .004f, .30f, 1900.f, 1500.f, 1.4f, .006f, .030f, .05f, s + 20u);   // tinsel
        return Finish(w, -16.f, 3900.f, dry);
    }
    case Draw: {                                       // tinsel, and the works turn over once
        Wave w(.60f);
        for (int i = 0; i < 9; ++i) Air(w, .022f * float(i), .30f, 1500.f + 90.f * float(i % 4), 1300.f, 1.6f, .006f, .012f, .03f, s + uint32_t(i));
        Teeth(w, .17f, .034f, 4, .38f, kTin, 520.f, 610.f, .012f, s);
        return Finish(w, kSmall - .5f, 3600.f, dry);
    }
    case Dry: { Wave w(.30f); Knock(w, 0.f, .6f, kTin, 640.f, .014f, s); Knock(w, .046f, .4f, kTin, 560.f, .012f, s + 1u); return Finish(w, kSmall + .5f, 3800.f, dry); }
    case Out: {                                        // the catch, and the wheel rolls out
        Wave w(.50f);
        Knock(w, 0.f, .75f, kTin, 700.f, .020f, s);
        Rng r(s);
        for (int i = 0; i < 9; ++i) Knock(w, .045f + .017f * float(i), .28f * (1.f - .06f * float(i)), kTin, r.In(430.f, 560.f), .013f, s + 3u + uint32_t(i));
        return Finish(w, kSmall, 3600.f, dry);
    }
    case In: {
        Wave w(.45f);
        Rub(w, 0.f, .080f, .30f, 600.f, 420.f, .6f, s);
        Knock(w, .075f, .90f, kTin, 350.f, .040f, s);
        Teeth(w, .115f, .026f, 2, .30f, kTin, 620.f, 660.f, .010f, s + 5u);
        return Finish(w, kSmall + .5f, 3600.f, dry);
    }
    case Wind: {                                       // half a turn of the key: teeth, and the spring takes it
        Wave w(.42f);
        Teeth(w, 0.f, .021f, 7, .50f, kTin, 500.f, 640.f, .011f, s);
        Hum(w, .01f, .26f, 150.f, 205.f, .05f, .10f, .20f);
        Knock(w, .155f, .55f, kWood, 260.f, .020f, s + 20u);
        return Finish(w, kSmall + .5f, 3600.f, dry);
    }
    case Back: { Wave w(.28f); Rub(w, 0.f, .045f, .35f, 800.f, 640.f, .6f, s); Knock(w, .036f, .55f, kTin, 560.f, .018f, s); return Finish(w, kSmall, 3800.f, dry); }
    case Home: { Wave w(.30f); Knock(w, 0.f, .75f, kTin, 430.f, .026f, s); Knock(w, .003f, .35f, kWood, 280.f, .020f, s + 1u); return Finish(w, kSmall + .5f, 3800.f, dry); }
    default: return {};
    }
}
inline std::vector<int16_t> CandyRifle(int slot) {
    const uint32_t s = 400u + uint32_t(slot);
    const Room yard{ .26f, .09f, 2300.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(1.25f);
        Rng r(s);
        const float up = r.In(.96f, 1.04f);
        Pop(w, 0.f, 1.00f, .0024f, 4200.f);
        Air(w, 0.f, 2.3f, 1200.f * up, 340.f * up, .6f, .0008f, .036f, .05f, s);
        Air(w, .004f, .90f, 520.f * up, 260.f * up, .6f, .004f, .100f, .15f, s + 30u);
        Boom(w, 0.f, .80f, 190.f * up, 82.f * up, .024f, .066f, .002f, 1.9f);
        Bits(w, .004f, .034f, .55f, 9, kCandy, 640.f, 1150.f, .013f, s, 1.2f);   // it breaks
        Bits(w, .12f, .30f, .070f, 8, kCandy, 700.f, 1250.f, .012f, s + 50u, 1.2f);   // and falls
        return Finish(w, -14.6f, 4200.f, { .60f, .12f, 1700.f, { .128f, .213f, .335f }, { .30f, .19f, .10f } });
    }
    case Draw: {                                       // wood in the hand, a strap
        Wave w(.55f);
        Rub(w, 0.f, .16f, .30f, 330.f, 420.f, .9f, s);
        Knock(w, .15f, .80f, kWood, 190.f, .034f, s);
        Knock(w, .22f, .34f, kIron, 420.f, .030f, s + 1u);
        return Finish(w, kSmall, 3400.f, yard);
    }
    case Dry: { Wave w(.28f); Knock(w, 0.f, .8f, kIron, 520.f, .020f, s); Knock(w, .003f, .3f, kWood, 300.f, .015f, s + 1u); return Finish(w, kSmall + .5f, 3800.f, yard); }
    case Out: { Wave w(.42f); Knock(w, 0.f, .70f, kIron, 455.f, .034f, s); Rub(w, .020f, .12f, .40f, 430.f, 560.f, .7f, s); Knock(w, .13f, .30f, kWood, 260.f, .022f, s + 1u); return Finish(w, kSmall, 3600.f, yard); }
    case In: { Wave w(.46f); Rub(w, 0.f, .080f, .35f, 540.f, 380.f, .7f, s); Knock(w, .078f, .95f, kWood, 172.f, .042f, s); Knock(w, .082f, .50f, kIron, 390.f, .045f, s + 1u); return Finish(w, kSmall + 1.f, 3600.f, yard); }
    case Back: { Wave w(.36f); Rub(w, 0.f, .060f, .40f, 760.f, 540.f, .35f, s); Knock(w, .050f, .70f, kIron, 370.f, .040f, s); return Finish(w, kSmall + .5f, 3800.f, yard); }
    case Home: { Wave w(.42f); Knock(w, 0.f, .90f, kIron, 310.f, .052f, s); Boom(w, 0.f, .45f, 160.f, 108.f, .02f, .035f); return Finish(w, kSmall + 1.f, 3800.f, yard); }
    default: return {};
    }
}
inline std::vector<int16_t> Chimney(int slot) {
    const uint32_t s = 500u + uint32_t(slot);
    const Room flue{ .38f, .14f, 1500.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(1.90f);
        Rng r(s);
        const float up = r.In(.96f, 1.04f);
        Pop(w, 0.f, 1.10f, .0062f, 2600.f);
        Air(w, 0.f, 3.4f, 600.f * up, 180.f * up, .5f, .0020f, .095f, .10f, s);
        Air(w, .010f, 1.3f, 360.f * up, 190.f * up, .6f, .010f, .200f, .30f, s + 40u);
        Boom(w, 0.f, .80f, 122.f * up, 54.f * up, .045f, .140f, .003f, 2.2f);
        Tube(w, 92.f * up, .80f, 850.f, .60f);         // up the flue
        Air(w, .030f, .42f, 170.f, 260.f, .8f, .060f, .260f, .50f, s + 30u);   // it draws
        Bits(w, .16f, .75f, .24f, 20, kBrick, 210.f, 560.f, .016f, s + 60u, 1.3f);   // rubble
        return Finish(w, -14.f, 3000.f, { .95f, .17f, 1100.f, { .175f, .290f, .430f }, { .26f, .16f, .09f } });
    }
    case Draw: {                                       // brick on brick
        Wave w(.60f);
        Rub(w, 0.f, .20f, .55f, 260.f, 200.f, 1.1f, s);
        Knock(w, .19f, .90f, kBrick, 135.f, .034f, s);
        Knock(w, .25f, .30f, kIron, 330.f, .060f, s + 1u);
        return Finish(w, kSmall + 1.f, 2800.f, flue);
    }
    case Dry: { Wave w(.32f); Knock(w, 0.f, .8f, kIron, 330.f, .036f, s); Knock(w, .003f, .4f, kBrick, 230.f, .014f, s + 1u); return Finish(w, kSmall + .5f, 3200.f, flue); }
    case Out: {                                        // the grate: it creaks, falls open and swings
        Wave w(.75f);
        for (int i = 0; i < 7; ++i) Knock(w, .0115f * float(i) + .0009f * float(i * i), .20f, kIron, 455.f - 14.f * float(i), .016f, s + uint32_t(i));
        Knock(w, .115f, .95f, kIron, 245.f, .120f, s + 20u);
        Knock(w, .205f, .30f, kIron, 262.f, .080f, s + 21u);
        return Finish(w, kSmall + 1.5f, 3000.f, flue);
    }
    case In: {                                         // and shut
        Wave w(.65f);
        Knock(w, 0.f, 1.00f, kIron, 285.f, .095f, s);
        Knock(w, .020f, .55f, kBrick, 170.f, .022f, s + 1u);
        Knock(w, .058f, .32f, kIron, 390.f, .050f, s + 2u);
        return Finish(w, kSmall + 1.5f, 3000.f, flue);
    }
    case Round: {                                      // a shell over the brick, and the fire takes it
        Wave w(.80f);
        Rub(w, 0.f, .070f, .55f, 340.f, 260.f, 1.0f, s);
        Knock(w, .060f, .80f, kBrick, 150.f, .028f, s);
        Air(w, .070f, .60f, 170.f, 420.f, .8f, .050f, .110f, .14f, s + 3u);
        Bits(w, .12f, .36f, .16f, 11, kCandy, 420.f, 900.f, .006f, s + 9u, 1.1f);
        return Finish(w, kSmall + 1.f, 3000.f, flue);
    }
    case Back: {                                       // the pump: stone along stone, and a stop
        Wave w(.50f);
        Rub(w, 0.f, .120f, .75f, 300.f, 220.f, 1.0f, s);
        Knock(w, .108f, .90f, kBrick, 145.f, .030f, s);
        Knock(w, .112f, .50f, kIron, 275.f, .055f, s + 1u);
        return Finish(w, kSmall + 1.5f, 3000.f, flue);
    }
    case Home: {
        Wave w(.55f);
        Rub(w, 0.f, .095f, .60f, 215.f, 300.f, 1.0f, s);
        Knock(w, .088f, 1.0f, kBrick, 118.f, .038f, s);
        Boom(w, .088f, .60f, 120.f, 74.f, .03f, .050f);
        Knock(w, .094f, .40f, kIron, 220.f, .060f, s + 1u);
        return Finish(w, kSmall + 2.f, 3000.f, flue);
    }
    default: return {};
    }
}
inline std::vector<int16_t> Ice(int slot) {
    const uint32_t s = 600u + uint32_t(slot);
    const Room cold{ .55f, .13f, 2700.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(2.40f);
        Rng r(s);
        const float up = r.In(.95f, 1.05f);
        Pop(w, 0.f, .95f, .0015f, 4600.f);
        Air(w, 0.f, 2.7f, 1900.f * up, 520.f * up, .6f, .0006f, .021f, .035f, s);
        Air(w, .006f, .75f, 900.f * up, 480.f * up, .7f, .006f, .120f, .20f, s + 30u);
        Boom(w, 0.f, .60f, 150.f * up, 62.f * up, .025f, .060f, .002f, .8f);
        Bits(w, .004f, .10f, .34f, 9, kIce, 620.f, 1350.f, .018f, s, 1.8f);
        Lake(w, .010f, .32f, 1750.f * up, 205.f * up, .030f, .150f, s);          // away under the ice
        Lake(w, .215f, .19f, 1150.f * up, 180.f * up, .042f, .170f, s + 1u);     // and back from the shore
        Lake(w, .430f, .10f, 820.f * up, 165.f * up, .050f, .190f, s + 2u);
        return Finish(w, -14.f, 3900.f, { 1.70f, .22f, 1900.f, { .160f, .345f, 0.f }, { .16f, .10f, 0.f } });
    }
    case Draw: {                                       // ice against brass
        Wave w(.80f);
        Air(w, 0.f, .20f, 700.f, 1100.f, 1.f, .05f, .05f, .1f, s);
        Knock(w, .10f, .55f, kIce, 520.f, .060f, s);
        Knock(w, .165f, .36f, kGlass, 690.f, .080f, s + 1u);
        return Finish(w, kSmall - .5f, 3600.f, cold);
    }
    case Dry: { Wave w(.36f); Knock(w, 0.f, .8f, kIce, 720.f, .016f, s); Knock(w, .004f, .3f, kIron, 480.f, .022f, s + 1u); return Finish(w, kSmall + .5f, 3800.f, cold); }
    case Out: {                                        // the stump of ice is broken off
        Wave w(.60f);
        Bits(w, 0.f, .055f, .60f, 5, kIce, 560.f, 1050.f, .024f, s, 1.f);
        Rub(w, .040f, .13f, .24f, 1000.f, 760.f, .9f, s);
        Bits(w, .15f, .16f, .16f, 4, kIce, 700.f, 1150.f, .020f, s + 9u, 1.f);
        return Finish(w, kSmall + .5f, 3700.f, cold);
    }
    case In: {                                         // a fresh stick squeaks in and is held
        Wave w(.65f);
        Rub(w, 0.f, .100f, .42f, 640.f, 980.f, 1.2f, s);
        Knock(w, .095f, .85f, kIce, 440.f, .055f, s);
        Knock(w, .108f, .40f, kIron, 330.f, .050f, s + 1u);
        return Finish(w, kSmall + 1.f, 3600.f, cold);
    }
    case Lift: { Wave w(.36f); Knock(w, 0.f, .8f, kIron, 500.f, .022f, s); Knock(w, .016f, .35f, kIce, 760.f, .014f, s + 1u); return Finish(w, kSmall - .5f, 3700.f, cold); }
    case Back: {                                       // the bolt drawn: smooth, a stop, and splinters of the last one fall
        Wave w(.70f);
        Rub(w, 0.f, .115f, .55f, 620.f, 430.f, .25f, s);
        Knock(w, .108f, .90f, kIron, 335.f, .050f, s);
        Bits(w, .15f, .26f, .15f, 6, kIce, 640.f, 1150.f, .022f, s + 9u, 1.2f);
        return Finish(w, kSmall + .5f, 3700.f, cold);
    }
    case Home: { Wave w(.55f); Rub(w, 0.f, .105f, .50f, 440.f, 660.f, .25f, s); Knock(w, .098f, .90f, kIron, 385.f, .044f, s); Boom(w, .098f, .35f, 170.f, 120.f, .02f, .03f); return Finish(w, kSmall + .5f, 3700.f, cold); }
    case Lock: { Wave w(.50f); Knock(w, 0.f, .85f, kIron, 445.f, .030f, s); Knock(w, .004f, .50f, kWood, 205.f, .030f, s + 1u); Knock(w, .012f, .20f, kGlass, 890.f, .060f, s + 2u); return Finish(w, kSmall + .5f, 3700.f, cold); }
    default: return {};
    }
}
inline std::vector<int16_t> Glassball(int slot) {
    const uint32_t s = 700u + uint32_t(slot);
    const Room hall{ .42f, .14f, 2200.f };
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(1.20f);
        Rng r(s);
        const float up = r.In(.95f, 1.05f);
        Pop(w, 0.f, .70f, .0034f, 2400.f);
        Boom(w, 0.f, 1.00f, 430.f * up, 118.f * up, .020f, .085f, .0025f, .5f);   // the cork
        Air(w, 0.f, 1.9f, 620.f * up, 260.f * up, .7f, .0016f, .040f, .06f, s);
        Tube(w, 138.f * up, .74f, 1100.f, .55f);
        Knock(w, .026f, .26f, kGlass, 640.f * up, .130f, s);                      // the ball sings
        Knock(w, .085f, .15f, kGlass, 805.f * up, .120f, s + 1u);
        return Finish(w, -15.5f, 3000.f, { .60f, .15f, 1500.f, { .150f, .260f, 0.f }, { .17f, .10f, 0.f } });
    }
    case Draw: { Wave w(.75f); Bits(w, .02f, .20f, .60f, 5, kGlass, 520.f, 900.f, .070f, s, 1.f); Knock(w, .20f, .55f, kWood, 170.f, .034f, s); return Finish(w, kSmall, 3200.f, hall); }
    case Dry: { Wave w(.40f); Boom(w, 0.f, .7f, 260.f, 205.f, .02f, .026f); Knock(w, 0.f, .5f, kWood, 310.f, .016f, s); Tube(w, 138.f, .6f, 1100.f, .5f); return Finish(w, kSmall + .5f, 3000.f, hall); }
    case Round: {                                      // a glass ball into the drum
        Wave w(.75f);
        Knock(w, 0.f, .50f, kGlass, 610.f, .100f, s);
        Rub(w, .010f, .070f, .24f, 420.f, 330.f, .5f, s);
        Knock(w, .075f, .70f, kGlass, 455.f, .130f, s + 1u);
        Knock(w, .077f, .70f, kWood, 190.f, .030f, s + 2u);
        return Finish(w, kSmall + .5f, 3200.f, hall);
    }
    case Latch: { Wave w(.50f); Teeth(w, 0.f, .027f, 4, .50f, kWood, 330.f, 380.f, .012f, s); Knock(w, .112f, .95f, kWood, 165.f, .042f, s + 9u); return Finish(w, kSmall + .5f, 3000.f, hall); }
    case Blast: {                                      // the ball bursts: a thump and a lot of thin glass
        Wave w(1.60f);
        Pop(w, 0.f, .90f, .0045f, 2600.f);
        Boom(w, 0.f, .85f, 165.f, 58.f, .030f, .110f, .002f, .8f);
        Air(w, 0.f, .75f, 700.f, 220.f, .7f, .0015f, .070f, .08f, s);
        Bits(w, .006f, .22f, .34f, 26, kGlass, 640.f, 1900.f, .035f, s, 2.2f);
        Bits(w, .22f, .50f, .10f, 12, kGlass, 700.f, 1700.f, .030f, s + 90u, 1.2f);
        return Finish(w, -14.6f, 3900.f, { .80f, .16f, 1700.f, { .150f, .270f, 0.f }, { .20f, .12f, 0.f } });
    }
    default: return {};
    }
}
inline std::vector<int16_t> Starlight(int slot) {
    const uint32_t s = 800u + uint32_t(slot);
    const Room night{ 1.1f, .20f, 2000.f };
    static constexpr float kChord[5] = { 293.66f, 440.f, 587.33f, 369.99f, 220.f };   // D, warm and low
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {
        Wave w(2.90f);
        Rng r(s);
        const float up = r.In(.97f, 1.03f);
        Pop(w, 0.f, 1.00f, .0085f, 2000.f);
        Boom(w, 0.f, .75f, 98.f * up, 44.f * up, .060f, .210f, .004f, 1.8f);
        Air(w, 0.f, 3.2f, 560.f * up, 150.f * up, .5f, .0020f, .120f, .14f, s);
        Air(w, .05f, .90f, 240.f, 1000.f, 1.6f, .170f, .200f, .55f, s + 5u);      // the star flies off
        for (int i = 0; i < 5; ++i) Hum(w, .035f + .045f * float((i + slot) % 5), .13f, kChord[i], kChord[i], .060f, .42f, 1.9f);
        return Finish(w, -14.4f, 3000.f, { 2.0f, .24f, 1500.f, { .210f, .380f, 0.f }, { .18f, .11f, 0.f } });
    }
    case Draw: { Wave w(1.10f); Hum(w, 0.f, .55f, 110.f, 146.8f, .14f, .30f, .70f); Hum(w, .10f, .26f, 293.66f, 293.66f, .08f, .22f, .60f); Knock(w, .16f, .45f, kIron, 210.f, .070f, s); return Finish(w, kSmall, 2800.f, night); }
    case Dry: { Wave w(.60f); Hum(w, 0.f, .8f, 165.f, 82.f, .012f, .10f, .30f); Knock(w, 0.f, .5f, kIron, 300.f, .030f, s); return Finish(w, kSmall + .5f, 2800.f, night); }
    case In: {                                         // a star is pressed in, and it takes hold by itself
        Wave w(1.00f);
        Rub(w, 0.f, .090f, .28f, 400.f, 300.f, .5f, s);
        Knock(w, .085f, .90f, kWood, 175.f, .044f, s);
        Hum(w, .050f, .50f, 110.f, 220.f, .10f, .22f, .55f);
        return Finish(w, kSmall + 1.f, 2800.f, night);
    }
    case Latch: {                                      // the breech, and it runs up
        Wave w(1.30f);
        Knock(w, 0.f, .95f, kIron, 215.f, .085f, s);
        Knock(w, .012f, .45f, kWood, 150.f, .040f, s + 1u);
        Hum(w, .050f, .42f, 146.8f, 293.7f, .20f, .40f, .80f);
        Air(w, .050f, .16f, 260.f, 640.f, 2.f, .250f, .16f, .55f, s + 3u);
        return Finish(w, kSmall + 1.f, 2800.f, night);
    }
    case Blast: {                                      // it opens like a firework far off: a deep push, then the light comes down in pieces
        Wave w(3.00f);
        Pop(w, 0.f, .80f, .014f, 1300.f);
        Boom(w, 0.f, 1.35f, 74.f, 32.f, .090f, .340f, .006f, 1.0f);
        Air(w, 0.f, 3.8f, 330.f, 95.f, .5f, .0060f, .240f, .26f, s);
        for (int k = 0; k < 9; ++k) Hum(w, .20f + .085f * float(k), .10f * std::pow(.86f, float(k)), kChord[(k * 2 + 2) % 5], kChord[(k * 2 + 2) % 5] * .985f, .012f, .16f, .60f);
        Bits(w, .16f, 1.00f, .10f, 22, kGlass, 520.f, 1050.f, .060f, s, 1.1f);
        return Finish(w, -14.4f, 3000.f, { 2.1f, .26f, 1300.f, { .200f, .360f, .520f }, { .24f, .15f, .09f } });
    }
    default: return {};
    }
}

// Interleaved, two channels. Empty: this weapon does not do that.
// What he hears of a hit (v108). In the key of the star's chord (D), wood and glass as the weapons are, above their boom and
// below what is shrill: heard through a spray, and never in its way.
inline std::vector<int16_t> Marks(int slot) {
    const uint32_t s = 900u + uint32_t(slot);
    switch (slot) {
    case Shot0: case Shot1: case Shot2: case Shot3: {  // a snowball on wood
        Wave w(.34f);
        Rng r(s);
        const float up = r.In(.980f, 1.020f);
        Pop(w, 0.f, .28f, .0018f, 3400.f);
        Air(w, 0.f, 1.3f, 1300.f * up, 620.f * up, .7f, .0006f, .013f, .020f, s);
        Knock(w, .001f, 1.0f, kWood, 587.33f * up, .034f, s);
        Knock(w, .001f, .30f, kCandy, 830.f * up, .014f, s + 1u);
        Boom(w, 0.f, .40f, 220.f * up, 146.8f * up, .020f, .030f);
        return Finish(w, -17.f, 3800.f, { .22f, .06f, 2400.f });
    }
    case Head: {                                       // ice cracks, and two notes of glass rise out of it
        Wave w(1.00f);
        Pop(w, 0.f, .50f, .0014f, 3800.f);
        Bits(w, 0.f, .030f, .34f, 4, kIce, 620.f, 1000.f, .016f, s, 1.4f);
        Knock(w, 0.f, .55f, kWood, 440.f, .030f, s + 1u);
        Knock(w, .002f, .85f, kGlass, 587.33f, .085f, s + 2u);
        Knock(w, .058f, 1.0f, kGlass, 880.f, .130f, s + 3u);
        return Finish(w, -15.8f, 3900.f, { .55f, .12f, 2600.f });
    }
    case Kill: {                                       // it is over: two notes of wood fall, and it falls into the snow
        Wave w(1.20f);
        Pop(w, 0.f, .45f, .0022f, 3000.f);
        Knock(w, 0.f, .90f, kWood, 440.f, .052f, s);
        Knock(w, .088f, 1.15f, kWood, 293.66f, .090f, s + 1u);
        Hum(w, .088f, .42f, 293.66f, 293.66f, .010f, .130f, .50f);
        Boom(w, .088f, .75f, 110.f, 73.4f, .030f, .090f, .003f, 1.2f);
        Air(w, .085f, 1.0f, 620.f, 240.f, .8f, .012f, .110f, .20f, s + 2u);
        Bits(w, .16f, .30f, .10f, 9, kCandy, 420.f, 880.f, .010f, s + 5u, 1.2f);
        return Finish(w, -15.4f, 3500.f, { .60f, .13f, 1900.f });
    }
    default: return {};
    }
}
inline std::vector<int16_t> Make(int gun, int slot) {
    switch (gun) {
    case 0: return Cane(slot);
    case 1: return Cracker(slot);
    case 2: return Clockwork(slot);
    case 3: return CandyRifle(slot);
    case 4: return Chimney(slot);
    case 5: return Ice(slot);
    case 6: return Glassball(slot);
    case 7: return Starlight(slot);
    case kMarks: return Marks(slot);
    default: return {};
    }
}

} // namespace scit::shooter::voice
