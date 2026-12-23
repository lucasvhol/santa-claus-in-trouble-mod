#pragma once
// v67 Blizzard: the mode's own sounds, made here from nothing (noise, sine tones and small bells), 44.1 kHz, one channel.
// Until now every shot and reload was the game's "Shoot_01" at another pitch, and the game only loads that sound in
// levels that have a thrower: in most levels the weapons were silent.
//
// Each sound is built from a few layers: a burst of filtered noise (the crack), a falling sine (the thump), short
// ringing tones (metal, glass, bells: this is Santa's workshop, so a little sparkle rides on everything).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace scit::shooter::sfx {

enum class Id {                              // (v108: the weapons and the hits are in sfx_voices.hpp)
    Break, Ammo, Weapon, Blast, WarpOut, WarpIn, Spine, Hurt, Parry,
    Count
};
// Which volume row of Mod Options a sound follows.
enum class Group { Weapons, Hits, Pickups };
inline Group GroupOf(Id id) {
    switch (id) {
    case Id::Ammo: case Id::Weapon: return Group::Pickups;
    default: return Group::Hits;
    }
}

constexpr int kRate = 44100;
constexpr float kTau = 6.2831853f;
constexpr float kTail = 0.40f;               // v68: s of room after every sound for its echo
// v68: the user found the first set too high and wanted it more ethereal: bells and clicks are an octave lower, every
// sound loses its harsh top and most get a soft echo. What must be noticed at once (a warp's warning, a throw, a hit
// taken, the dry click) stays bright and dry.
constexpr float kBellPitch = 0.5f, kClickPitch = 0.6f;

struct Buf {
    std::vector<float> s;
    explicit Buf(float seconds) : s(size_t((seconds + kTail) * float(kRate)), 0.f) {}   // v68: and room for what rings on
    int n() const { return int(s.size()); }
};
struct Rng {
    uint32_t x;
    float Next() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return float(x & 0xFFFFFF) / 8388608.f - 1.f; }   // -1 .. 1
};

// Noise through a filter that keeps what is between `lo` and `hi` Hz (both may move to `lo2`, `hi2` over the sound),
// dying away in `decay` s after `attack` s of rising.
inline void Noise(Buf& b, float at, float len, float gain, float lo, float hi, float decay, float attack = 0.001f, float lo2 = -1.f, float hi2 = -1.f, uint32_t seed = 1) {
    Rng r{ seed * 2654435761u + 12345u };
    float lp = 0.f, hp = 0.f;
    const int from = int(at * kRate), to = std::min(b.n(), from + int(len * kRate));
    for (int i = from; i < to; ++i) {
        const float t = float(i - from) / float(kRate), k = len > 0.f ? t / len : 0.f;
        const float l = lo2 < 0.f ? lo : lo + (lo2 - lo) * k, h = hi2 < 0.f ? hi : hi + (hi2 - hi) * k;
        const float a = 1.f - std::exp(-kTau * h / float(kRate)), c = 1.f - std::exp(-kTau * l / float(kRate));
        lp += a * (r.Next() - lp);
        hp += c * (lp - hp);
        const float env = std::min(1.f, t / attack) * std::exp(-t / decay);
        b.s[size_t(i)] += (lp - hp) * env * gain;
    }
}
// A sine from f0 falling (or rising) to f1 Hz, dying away in `decay` s.
inline void Tone(Buf& b, float at, float len, float gain, float f0, float f1, float decay, float attack = 0.002f) {
    const int from = int(at * kRate), to = std::min(b.n(), from + int(len * kRate));
    float ph = 0.f;
    for (int i = from; i < to; ++i) {
        const float t = float(i - from) / float(kRate), k = len > 0.f ? t / len : 0.f;
        const float f = f0 * std::pow(f1 / f0, k);
        ph += kTau * f / float(kRate);
        b.s[size_t(i)] += std::sin(ph) * std::min(1.f, t / attack) * std::exp(-t / decay) * gain;
    }
}
// A small bell or struck piece of metal: a tone with a few overtones that are not in tune, each dying at its own rate.
inline void Bell(Buf& b, float at, float gain, float f, float decay, float bright = 1.f) {
    static constexpr float kPart[5] = { 1.f, 2.76f, 5.40f, 8.93f, 11.34f }, kAmp[5] = { 1.f, 0.42f, 0.20f, 0.09f, 0.04f };
    f *= kBellPitch;
    decay *= 1.5f;
    for (int p = 0; p < 5; ++p) {
        const float fp = f * kPart[p];
        if (fp > 16000.f) break;
        Tone(b, at, decay * 6.f / (1.f + 0.6f * float(p)), gain * kAmp[p] * (p ? bright : 1.f), fp, fp, decay / (1.f + 0.7f * float(p)), 0.0006f);
    }
}
// v77: a soft glass voice: two sines a breath apart (they drift against each other), a faint octave, a slow start.
constexpr float kHitLoud = 2800.f;
inline void Glass(Buf& b, float at, float gain, float f, float decay) {
    const float len = decay * 7.f;
    Tone(b, at, len, gain * 0.55f, f * 0.997f, f * 0.997f, decay, 0.008f);
    Tone(b, at, len, gain * 0.55f, f * 1.003f, f * 1.003f, decay, 0.008f);
    Tone(b, at, len * 0.7f, gain * 0.16f, f * 2.f, f * 2.f, decay * 0.6f, 0.006f);
    Tone(b, at, len * 0.5f, gain * 0.04f, f * 3.f, f * 3.f, decay * 0.4f, 0.004f);
}
// A click: a few thousandths of a second of noise and a tick of metal.
inline void Click(Buf& b, float at, float gain, float f, uint32_t seed = 3) {
    f *= kClickPitch / kBellPitch;           // (Bell halves it again)
    Noise(b, at, 0.016f, gain * 0.9f, 500.f, 5000.f, 0.0050f, 0.0004f, -1.f, -1.f, seed);
    Bell(b, at, gain * 0.30f, f, 0.020f, 0.8f);
    Tone(b, at, 0.03f, gain * 0.35f, f * 0.22f, f * 0.16f, 0.010f, 0.0005f);
}
// v68: finished. `loud`: how loud its loudest fifth of a second is, in 16-bit units, measured the same way as the
// game's own sounds (their middle is about 1500, their loudest tenth above 5300): ours sit among them. `air`: how much
// soft echo; `cut`: what is kept below, in Hz.
inline float Loudest(const std::vector<float>& x) {
    const int w = kRate / 5, n = int(x.size());
    double best = 0.0;
    for (int from = 0; from < n; from += w / 4) {
        const int to = std::min(n, from + w);
        double sum = 0.0;
        for (int i = from; i < to; ++i) sum += double(x[size_t(i)]) * x[size_t(i)];
        best = std::max(best, sum / double(std::max(1, to - from)));
    }
    return float(std::sqrt(best));
}
inline std::vector<int16_t> Finish(const Buf& b, float loud, float air = 0.25f, float cut = 6000.f) {
    const int n = b.n();
    std::vector<float> x(b.s);
    const float k = 1.f - std::exp(-kTau * cut / float(kRate));
    float lp = 0.f, lp2 = 0.f;
    for (float& v : x) { lp += k * (v - lp); lp2 += k * (lp - lp2); v = lp2; }
    if (air > 0.f) {                         // a few soft, dull returns, and returns of those
        std::vector<float> wet(x.size(), 0.f);
        const float kd = 1.f - std::exp(-kTau * 2200.f / float(kRate));
        float d = 0.f;
        for (int i = 0; i < n; ++i) { d += kd * (x[size_t(i)] - d); wet[size_t(i)] = d; }
        static constexpr float kAt[4] = { 0.071f, 0.113f, 0.167f, 0.229f }, kGain[4] = { 0.55f, 0.42f, 0.30f, 0.20f };
        for (int pass = 0; pass < 2; ++pass) {
            std::vector<float> next(x.size(), 0.f);
            for (int t = 0; t < 4; ++t) {
                const int off = int(kAt[t] * float(kRate));
                for (int i = off; i < n; ++i) next[size_t(i)] += wet[size_t(i - off)] * kGain[t];
            }
            for (int i = 0; i < n; ++i) x[size_t(i)] += next[size_t(i)] * air * (pass ? 0.5f : 1.f);
            wet.swap(next);
        }
    }
    const float now = std::max(1e-6f, Loudest(x)), gain = loud / 32768.f / now;
    std::vector<int16_t> out(x.size());
    const int fade = std::min(n, kRate / 50);                            // the last 20 ms to nothing: no tick at the end
    for (int i = 0; i < n; ++i) {
        float v = x[size_t(i)] * gain;
        v = std::tanh(v * 1.1f) / 1.1f;                                  // (only the tips of the loudest are rounded)
        if (i >= n - fade) v *= float(n - 1 - i) / float(fade);
        out[size_t(i)] = int16_t(std::clamp(v, -1.f, 1.f) * 32000.f);
    }
    return out;
}

// A short reflection and two parallel low-pass paths soften the transient.
inline std::vector<int16_t> Softened(std::vector<int16_t> x) {
    float low = 0.f, body = 0.f;
    constexpr size_t delay = 910;
    for (size_t i = 0; i < x.size(); ++i) {
        low += .44f * (float(x[i]) - low);
        body += .065f * (low - body);
        const float echo = i >= delay ? float(x[i - delay]) * .065f : 0.f;
        x[i] = int16_t(std::clamp(low * .95f + body * .11f + echo, -32500.f, 32500.f));
    }
    return x;
}
inline std::vector<int16_t> Make(Id id) {
    switch (id) {
    case Id::Break: {                    // a launcher broken open or shut
        Buf b(0.30f);
        Click(b, 0.f, 1.0f, 800.f, 151);
        Tone(b, 0.f, 0.12f, 0.7f, 180.f, 90.f, 0.04f, 0.001f);
        Click(b, 0.09f, 0.5f, 1700.f, 152);
        return Softened(Finish(b, 1500.f, 0.10f, 4500.f));
    }
    // Crisp, distinct confirmation cues that cut through gunfire without long ringing tails.
    case Id::Parry: {                    // sent back: two notes rising out of a low breath
        Buf b(0.46f);
        Tone(b, 0.f, 0.20f, 0.5f, 140.f, 233.f, 0.09f, 0.02f);
        Glass(b, 0.02f, 0.9f, 349.f, 0.12f);
        Glass(b, 0.09f, 1.0f, 523.f, 0.18f);
        return Finish(b, kHitLoud, 0.65f, 2800.f);
    }
    case Id::Ammo: {                     // a box picked up: two quick small bells
        Buf b(0.34f);
        Click(b, 0.f, 0.5f, 1400.f, 191);
        Bell(b, 0.02f, 0.6f, 1760.f, 0.10f);
        Bell(b, 0.09f, 0.6f, 2217.f, 0.12f);
        return Finish(b, 1600.f, 0.40f, 5500.f);
    }
    case Id::Weapon: {                   // a new weapon: a rising run
        Buf b(0.80f);
        static constexpr float kNotes[4] = { 1047.f, 1319.f, 1568.f, 2093.f };
        for (int i = 0; i < 4; ++i) Bell(b, 0.09f * float(i), 0.6f, kNotes[i], 0.20f + 0.05f * float(i));
        Click(b, 0.f, 0.5f, 1100.f, 201);
        return Finish(b, 2000.f, 0.45f, 5500.f);
    }
    case Id::Blast: {                    // a bauble or a star bursts
        Buf b(0.90f);
        Noise(b, 0.f, 0.60f, 1.0f, 100.f, 3000.f, 0.11f, 0.0006f, 50.f, 500.f, 211);
        Tone(b, 0.f, 0.30f, 1.0f, 110.f, 34.f, 0.10f);
        Noise(b, 0.02f, 0.50f, 0.25f, 4000.f, 12000.f, 0.12f, 0.004f, -1.f, -1.f, 212);  // glass
        Bell(b, 0.03f, 0.10f, 2637.f, 0.16f, 1.3f);
        return Finish(b, 5200.f, 0.25f, 4200.f);
    }
    case Id::WarpOut: {                  // a swirl of snow gathering: it is about to move (the warning)
        Buf b(1.00f);
        Noise(b, 0.f, 0.95f, 1.0f, 300.f, 900.f, 0.9f, 0.5f, 1800.f, 6500.f, 221);
        Tone(b, 0.f, 0.95f, 0.25f, 220.f, 880.f, 0.9f, 0.4f);
        Bell(b, 0.55f, 0.06f, 2093.f, 0.10f);
        Bell(b, 0.75f, 0.07f, 2794.f, 0.10f);
        return Finish(b, 2800.f, 0.10f, 9000.f);
    }
    case Id::WarpIn: {                   // and it is there: the swirl falls apart
        Buf b(0.60f);
        Noise(b, 0.f, 0.50f, 1.0f, 2500.f, 8000.f, 0.14f, 0.004f, 300.f, 900.f, 231);
        Tone(b, 0.f, 0.30f, 0.4f, 700.f, 180.f, 0.10f, 0.003f);
        Bell(b, 0.f, 0.14f, 1319.f, 0.16f);
        return Finish(b, 2400.f, 0.35f, 6000.f);
    }
    case Id::Spine: {                    // something thrown: a short whip of air
        Buf b(0.24f);
        Noise(b, 0.f, 0.20f, 1.0f, 1500.f, 4000.f, 0.07f, 0.02f, 3500.f, 9000.f, 241);
        Tone(b, 0.f, 0.08f, 0.3f, 900.f, 500.f, 0.03f, 0.002f);
        return Finish(b, 2600.f, 0.00f, 9000.f);
    }
    case Id::Hurt: {                     // a dull knock
        Buf b(0.22f);
        Tone(b, 0.f, 0.14f, 1.0f, 150.f, 70.f, 0.05f, 0.001f);
        Noise(b, 0.f, 0.08f, 0.5f, 200.f, 1800.f, 0.025f, 0.0006f, -1.f, -1.f, 251);
        return Finish(b, 3000.f, 0.00f, 7000.f);
    }
    default: break;
    }
    return std::vector<int16_t>(size_t(kRate / 20), 0);
}

} // namespace scit::shooter::sfx
