// Developer tool: records a piece of music (MIDI, mp3, ...) to a WAV file with the game's own fmod.dll, faster than it plays
// and without a sound: what comes out is what the game plays. Never starts the game.
//   render_music <fmod.dll> <in.mid> <out.wav> [gain] [hall 0..1] [seconds]
// Prints the length, the loudest sample and the loudness (RMS over the whole piece, and the loudest three seconds).
#include "../native/audio/hall.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
HMODULE g_fmod = nullptr;
template <class R, class... A> R(__stdcall* Fn(const char* n))(A...) { return reinterpret_cast<R(__stdcall*)(A...)>(GetProcAddress(g_fmod, n)); }
#define CHECK(x) if (const int r_ = (x)) { std::printf("FMOD %d at %s\n", r_, #x); return 1; }
} // namespace

int main(int argc, char** argv) {
    if (argc < 4) { std::printf("render_music <fmod.dll> <in.mid> <out.wav> [gain] [hall 0..1] [seconds]\n"); return 1; }
    const float gain = argc > 4 ? float(std::atof(argv[4])) : 1.f, hall = argc > 5 ? float(std::atof(argv[5])) : 0.f;
    const double most = argc > 6 ? std::atof(argv[6]) : 900;
    g_fmod = LoadLibraryA(argv[1]);
    if (!g_fmod) { std::printf("could not load %s\n", argv[1]); return 1; }
    auto create = Fn<int, void**>("FMOD_System_Create");
    auto output = Fn<int, void*, int>("FMOD_System_SetOutput");
    auto format = Fn<int, void*, int, int, int>("FMOD_System_SetSoftwareFormat");
    auto init = Fn<int, void*, int, unsigned, void*>("FMOD_System_Init");
    auto sound = Fn<int, void*, const char*, unsigned, void*, void**>("FMOD_System_CreateStream");
    auto play = Fn<int, void*, void*, void*, int, void**>("FMOD_System_PlaySound");
    auto update = Fn<int, void*>("FMOD_System_Update");
    auto alive = Fn<int, void*, int*>("FMOD_Channel_IsPlaying");
    auto volume = Fn<int, void*, float>("FMOD_Channel_SetVolume");
    auto pause = Fn<int, void*, int>("FMOD_Channel_SetPaused");
    auto makeDsp = Fn<int, void*, int, void**>("FMOD_System_CreateDSPByType");
    auto setDsp = Fn<int, void*, int, float>("FMOD_DSP_SetParameterFloat");
    auto addDsp = Fn<int, void*, int, void*>("FMOD_Channel_AddDSP");
    auto length = Fn<int, void*, unsigned*, unsigned>("FMOD_Sound_GetLength");
    auto close = Fn<int, void*>("FMOD_System_Release");
    if (!create || !output || !format || !init || !sound || !play || !update || !alive || !volume || !pause || !makeDsp || !setDsp || !addDsp || !length || !close) { std::printf("missing exports\n"); return 1; }
    void *sys = nullptr, *snd = nullptr, *ch = nullptr;
    CHECK(create(&sys));
    CHECK(output(sys, 5));   // FMOD_OUTPUTTYPE_WAVWRITER_NRT: as fast as it is asked to
    CHECK(format(sys, 48000, 3, 0));   // stereo
    CHECK(init(sys, 32, 0x1, argv[3]));   // STREAM_FROM_UPDATE: in step with the recording, not with the clock
    uint8_t ex[148]{};
    *reinterpret_cast<int*>(ex) = 148;
    *reinterpret_cast<int*>(ex + 128) = 1;
    CHECK(sound(sys, argv[2], 0x1 | 0x8, ex, &snd));
    unsigned ms = 0;
    length(snd, &ms, 1);
    CHECK(play(sys, snd, nullptr, 1, &ch));
    CHECK(volume(ch, gain));
    if (hall > 0) {
        void* dsp = nullptr;
        CHECK(makeDsp(sys, scit::audio::hall::kDspType, &dsp));
        for (const auto& p : scit::audio::hall::Params(hall)) CHECK(setDsp(dsp, p.index, p.value));
        CHECK(addDsp(ch, 0, dsp));   // 0: the end of the chain, so the limiter comes after the hall
        CHECK(makeDsp(sys, scit::audio::hall::kLimiterType, &dsp));
        for (const auto& p : scit::audio::hall::kLimiter) CHECK(setDsp(dsp, p.index, p.value));
        CHECK(addDsp(ch, 0, dsp));
    }
    CHECK(pause(ch, 0));
    const double frame = 1024.0 / 48000;
    double at = 0;
    for (int on = 1; at < most; at += frame) { update(sys); if (alive(ch, &on) || !on) break; }
    if (at < most) for (double t = 0; t < 1; t += frame) update(sys);
    close(sys);

    FILE* f = nullptr;
    if (fopen_s(&f, argv[3], "rb") || !f) { std::printf("no file written\n"); return 1; }
    std::vector<uint8_t> b;
    std::fseek(f, 0, SEEK_END); b.resize(size_t(std::ftell(f))); std::fseek(f, 0, SEEK_SET);
    std::fread(b.data(), 1, b.size(), f); std::fclose(f);
    size_t i = 12, data = 0, bytes = 0; int tag = 1, bits = 16, chans = 2, rate = 48000;
    while (i + 8 <= b.size()) {
        uint32_t n; std::memcpy(&n, &b[i + 4], 4);
        if (!std::memcmp(&b[i], "fmt ", 4)) { tag = b[i + 8]; chans = b[i + 10]; std::memcpy(&rate, &b[i + 12], 4); bits = b[i + 22]; }
        if (!std::memcmp(&b[i], "data", 4)) { data = i + 8; bytes = (std::min)(size_t(n), b.size() - data); break; }
        i += 8 + n + (n & 1);
    }
    const size_t n = bytes / (bits / 8);
    double sum = 0, peak = 0, loud = 0, part = 0;
    const size_t win = size_t(rate) * chans * 3;
    for (size_t k = 0; k < n; ++k) {
        float v;
        if (bits == 32) std::memcpy(&v, &b[data + k * 4], 4); else { int16_t s; std::memcpy(&s, &b[data + k * 2], 2); v = s / 32768.f; }
        sum += double(v) * v; part += double(v) * v; peak = (std::max)(peak, double(std::fabs(v)));
        if ((k + 1) % win == 0) { loud = (std::max)(loud, part / win); part = 0; }
    }
    auto db = [](double x) { return 10 * std::log10((std::max)(x, 1e-12)); };
    std::printf("%s: %.1f s (FMOD says %.1f), fmt %d/%d bit, peak %.3f, rms %.1f dB, loudest 3 s %.1f dB\n", argv[2], n / double(chans) / rate, ms / 1000.0, tag, bits, peak, db(sum / (std::max)(n, size_t(1))), db(loud));
}
