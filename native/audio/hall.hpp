#pragma once
// The room the mod's own soundtracks play in. The game's MIDI player knows no echo, so FMOD's own reverb (SFXREVERB) goes on their channel.
#include <array>

namespace scit::audio::hall {
struct Param { int index; float value; };
inline constexpr float kAmount = 0.7f;   // as tools/make_music.py measures the pieces
inline constexpr int kDspType = 19;   // FMOD_DSP_TYPE_SFXREVERB (FMOD 1.10)
inline std::array<Param, 8> Params(float amount) {   // 0-1
    return { { { 0, 4200.f }, { 1, 28.f }, { 2, 60.f }, { 4, 42.f }, { 7, 220.f }, { 8, -4.f }, { 9, 5200.f }, { 11, -26.f + 20.f * amount } } };
}
// After it a limiter, so that a loud place never distorts. The softer rest is left alone.
inline constexpr int kLimiterType = 11;   // FMOD_DSP_TYPE_LIMITER
inline constexpr std::array<Param, 3> kLimiter{ { { 0, 180.f }, { 1, -1.f }, { 2, 0.f } } };   // release (ms), ceiling (dB), extra gain
} // namespace scit::audio::hall
