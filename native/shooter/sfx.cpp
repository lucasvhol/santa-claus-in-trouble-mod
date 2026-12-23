#include "shooter/baked.hpp"
#include "shooter/sfx.hpp"
#include "shooter/sfx_ceiling.hpp"

#include "audio/audio_config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>
#include <xaudio2.h>
#include <xapo.h>

#include <array>
#include <cstdio>
#include <cstring>

namespace scit::shooter::sfx {
namespace {

constexpr int kVoices = 14, kWide = 12;
IXAudio2* g_engine = nullptr;
IXAudio2MasteringVoice* g_master = nullptr;
std::array<IXAudio2SourceVoice*, kVoices> g_voice{};
std::array<IXAudio2SourceVoice*, kWide> g_wide{};    // v107: with two channels
std::array<std::vector<int16_t>, size_t(voice::kCount)> g_own;
int g_nextWide = 0;
std::array<std::vector<int16_t>, size_t(Id::Count)> g_pcm;
int g_state = 0;        // 0 not tried, 1 there, -1 not to be had
int g_next = 0, g_started = 0;

void Log(const char* text, long code = 0) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "sound: %s (0x%08lX)", text, static_cast<unsigned long>(code));
}

// v108: the ceiling (sfx_ceiling.hpp) as an effect of XAudio2, on the output of the mode's own sounds.
// (By hand: the SDK's xapobase.lib does not go with the static C library.)
class __declspec(uuid("6E0F2B0B-5E0C-4C0B-9C6E-7B1B0D5A1085")) CeilingEffect final : public IXAPO {
public:
    STDMETHOD(QueryInterface)(REFIID id, void** out) override {
        if (!out) return E_POINTER;
        if (id != __uuidof(IUnknown) && id != __uuidof(IXAPO)) { *out = nullptr; return E_NOINTERFACE; }
        *out = static_cast<IXAPO*>(this);
        AddRef();
        return S_OK;
    }
    STDMETHOD_(ULONG, AddRef)() override { return ULONG(InterlockedIncrement(&refs_)); }
    STDMETHOD_(ULONG, Release)() override { const LONG n = InterlockedDecrement(&refs_); if (!n) delete this; return ULONG(n); }
    STDMETHOD(GetRegistrationProperties)(XAPO_REGISTRATION_PROPERTIES** out) override {
        if (!out) return E_POINTER;
        auto* p = static_cast<XAPO_REGISTRATION_PROPERTIES*>(CoTaskMemAlloc(sizeof(XAPO_REGISTRATION_PROPERTIES)));
        *out = p;
        if (!p) return E_OUTOFMEMORY;
        *p = {};
        p->clsid = __uuidof(CeilingEffect);
        wcscpy_s(p->FriendlyName, L"Ceiling");
        p->MajorVersion = 1;
        p->Flags = XAPO_FLAG_CHANNELS_MUST_MATCH | XAPO_FLAG_FRAMERATE_MUST_MATCH | XAPO_FLAG_BITSPERSAMPLE_MUST_MATCH | XAPO_FLAG_BUFFERCOUNT_MUST_MATCH | XAPO_FLAG_INPLACE_SUPPORTED;
        p->MinInputBufferCount = p->MaxInputBufferCount = p->MinOutputBufferCount = p->MaxOutputBufferCount = 1;
        return S_OK;
    }
    STDMETHOD(IsInputFormatSupported)(const WAVEFORMATEX*, const WAVEFORMATEX* asked, WAVEFORMATEX** other) override { if (other) *other = nullptr; return Fits(asked) ? S_OK : XAPO_E_FORMAT_UNSUPPORTED; }
    STDMETHOD(IsOutputFormatSupported)(const WAVEFORMATEX*, const WAVEFORMATEX* asked, WAVEFORMATEX** other) override { if (other) *other = nullptr; return Fits(asked) ? S_OK : XAPO_E_FORMAT_UNSUPPORTED; }
    STDMETHOD(Initialize)(const void*, UINT32) override { return S_OK; }
    STDMETHOD_(void, Reset)() override {}
    STDMETHOD(LockForProcess)(UINT32 nIn, const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS* in, UINT32 nOut, const XAPO_LOCKFORPROCESS_BUFFER_PARAMETERS* out) override {
        if (nIn != 1 || nOut != 1 || !in || !out || !Fits(in->pFormat) || !Fits(out->pFormat) || in->pFormat->nChannels != out->pFormat->nChannels) return XAPO_E_FORMAT_UNSUPPORTED;
        ways_ = in->pFormat->nChannels;
        ceiling_.Reset(ways_, int(in->pFormat->nSamplesPerSec));
        return S_OK;
    }
    STDMETHOD_(void, UnlockForProcess)() override {}
    STDMETHOD_(void, Process)(UINT32, const XAPO_PROCESS_BUFFER_PARAMETERS* in, UINT32, XAPO_PROCESS_BUFFER_PARAMETERS* out, BOOL on) override {
        const bool silent = in->BufferFlags == XAPO_BUFFER_SILENT;
        const auto* from = static_cast<const float*>(in->pBuffer);
        auto* to = static_cast<float*>(out->pBuffer);
        const int n = int(in->ValidFrameCount);
        if (on) ceiling_.Run(silent ? nullptr : from, to, n);
        else if (silent) std::memset(to, 0, size_t(n) * size_t(ways_) * sizeof(float));
        else if (to != from) std::memcpy(to, from, size_t(n) * size_t(ways_) * sizeof(float));
        out->ValidFrameCount = in->ValidFrameCount;
        out->BufferFlags = XAPO_BUFFER_VALID;
    }
    STDMETHOD_(UINT32, CalcInputFrames)(UINT32 n) override { return n; }
    STDMETHOD_(UINT32, CalcOutputFrames)(UINT32 n) override { return n; }
private:
    static bool Fits(const WAVEFORMATEX* f) {          // XAudio2 works in 32 bit floats inside
        return f && f->wBitsPerSample == 32 && f->nChannels > 0 && f->nChannels <= 64 &&
               (f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || f->wFormatTag == WAVE_FORMAT_EXTENSIBLE);
    }
    LONG refs_ = 1;
    Ceiling ceiling_;
    int ways_ = 2;
};
void AddCeiling() {                                    // without it the sounds are there all the same
    XAUDIO2_VOICE_DETAILS d{};
    g_master->GetVoiceDetails(&d);
    auto* fx = new CeilingEffect();
    XAUDIO2_EFFECT_DESCRIPTOR one{ static_cast<IUnknown*>(fx), TRUE, d.InputChannels };
    const XAUDIO2_EFFECT_CHAIN chain{ 1, &one };
    const HRESULT hr = g_master->SetEffectChain(&chain);
    fx->Release();                                     // (the voice has its own hold on it)
    if (FAILED(hr)) Log("no ceiling", hr);
}

bool InitDevice() {   // (by itself: no objects that would need unwinding beside the __try)
    __try {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);   // may already be, in either manner: both are fine
        (void)co;
        HRESULT hr = XAudio2Create(&g_engine, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr) || !g_engine) { Log("no XAudio2", hr); return false; }
        hr = g_engine->CreateMasteringVoice(&g_master);
        if (FAILED(hr) || !g_master) { Log("no output device", hr); g_engine->Release(); g_engine = nullptr; return false; }
        AddCeiling();
        WAVEFORMATEX wf{};
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 1;
        wf.nSamplesPerSec = kRate;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = 2;
        wf.nAvgBytesPerSec = kRate * 2;
        int made = 0;
        for (IXAudio2SourceVoice*& v : g_voice) {
            hr = g_engine->CreateSourceVoice(&v, &wf, 0, 4.f);
            if (SUCCEEDED(hr) && v) ++made; else v = nullptr;
        }
        wf.nChannels = 2; wf.nBlockAlign = 4; wf.nSamplesPerSec = voice::kStored; wf.nAvgBytesPerSec = voice::kStored * 4;
        for (IXAudio2SourceVoice*& v : g_wide) {
            hr = g_engine->CreateSourceVoice(&v, &wf, 0, 4.f);
            if (FAILED(hr)) v = nullptr;
        }
        if (!made) { Log("no voices", hr); return false; }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("XAudio2 failed with an exception"); return false; }
}
bool Init() {
    if (g_state) return g_state > 0;
    g_state = -1;
    if (!InitDevice()) return false;
    for (int i = 0; i < int(Id::Count); ++i)
        if (!baked::resource(700+i).array(g_pcm[size_t(i)])) g_pcm[size_t(i)] = Make(Id(i));
    for (int g = 0; g < voice::kSets; ++g)
        for (int s = 0; s < voice::kSlots; ++s) {
            const int i = voice::Number(g, s);
            if (!baked::resource(900 + i).array(g_own[size_t(i)])) g_own[size_t(i)] = voice::Make(g, s);
        }
    g_state = 1;
    Log("the mode's own sounds are ready");
    {
        const auto& m = audio::AudioMixer::Instance();
        char b[160];
        std::snprintf(b, sizeof b, "sound: the game's volumes now: effects %.2f, music %.2f (x the mod's: %.2f, %.2f)", double(m.GameVolume(1)), double(m.GameVolume(3)),
                      double(m.Effective(1)), double(m.Effective(3)));
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "%s", b);
    }
    return true;
}
bool Free(IXAudio2SourceVoice* v) {
    XAUDIO2_VOICE_STATE st{};
    __try { v->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return st.BuffersQueued == 0;
}

float GroupVolume(Group group) {
    const core::ModConfig& c = core::PluginMain::Instance().GetConfig();
    // v68: under the game's own Sound volume (and the mod's FX volume on top of it), like every other effect.
    const float all = std::clamp(c.blizzard_snd_all, 0.f, 1.f) * std::clamp(audio::AudioMixer::Instance().Effective(1), 0.f, 1.f);
    switch (group) {
    case Group::Hits: return all * std::clamp(c.blizzard_snd_hits, 0.f, 1.f);
    case Group::Pickups: return all * std::clamp(c.blizzard_snd_pickups, 0.f, 1.f);
    default: return all * std::clamp(c.blizzard_snd_weapons, 0.f, 1.f);
    }
}

bool Start(IXAudio2SourceVoice* v, const std::vector<int16_t>& pcm, float volume, float pitch) {
    __try {
        v->Stop(0);
        v->FlushSourceBuffers();
        XAUDIO2_BUFFER b{};
        b.Flags = XAUDIO2_END_OF_STREAM;
        b.AudioBytes = UINT32(pcm.size() * sizeof(int16_t));
        b.pAudioData = reinterpret_cast<const BYTE*>(pcm.data());
        if (FAILED(v->SubmitSourceBuffer(&b))) return false;
        v->SetVolume(volume);
        v->SetFrequencyRatio(pitch);
        return SUCCEEDED(v->Start(0));
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The next voice in turn that is free; all busy: the next in turn anyway (the oldest sound is cut).
template <size_t N> IXAudio2SourceVoice* Turn(const std::array<IXAudio2SourceVoice*, N>& all, int& next) {
    for (size_t k = 0; k < N; ++k) {
        IXAudio2SourceVoice* v = all[(size_t(next) + k) % N];
        if (v && Free(v)) { next = int((size_t(next) + k + 1) % N); return v; }
    }
    for (size_t k = 0; k < N; ++k)
        if (IXAudio2SourceVoice* v = all[(size_t(next) + k) % N]) { next = int((size_t(next) + k + 1) % N); return v; }
    return nullptr;
}

} // namespace

bool Voice(int gun, int slot, float volume, float pitch) {
    if (gun < 0 || gun >= voice::kSets || slot < 0 || slot >= voice::kSlots || !Init()) return false;
    if (slot == voice::Shot0) {                        // one of four, never the one before
        static unsigned last[voice::kSets] = {}, seed = 1;
        seed = seed * 1103515245u + 12345u;
        last[gun] = (last[gun] + 1u + (seed >> 16) % 3u) % unsigned(voice::kShots);
        slot = int(last[gun]);
    }
    const std::vector<int16_t>& pcm = g_own[size_t(voice::Number(gun, slot))];
    if (pcm.empty()) return false;
    const float vol = std::clamp(volume, 0.f, 1.5f) * GroupVolume(slot == voice::Blast || gun == voice::kMarks ? Group::Hits : Group::Weapons);
    if (vol <= 0.004f) return true;
    IXAudio2SourceVoice* use = Turn(g_wide, g_nextWide);
    if (use && Start(use, pcm, vol, std::clamp(pitch, 0.5f, 2.f))) ++g_started;
    return true;
}
void Prepare() { Init(); }
bool Ready() { return g_state > 0; }
int Started() { return g_started; }

void Play(Id id, float volume, float pitch) {
    if (int(id) < 0 || id >= Id::Count || !Init()) return;
    const float vol = std::clamp(volume, 0.f, 1.5f) * GroupVolume(GroupOf(id));
    if (vol <= 0.004f) return;
    const std::vector<int16_t>& pcm = g_pcm[size_t(id)];
    if (pcm.empty()) return;
    IXAudio2SourceVoice* use = Turn(g_voice, g_next);
    if (use && Start(use, pcm, vol, std::clamp(pitch, 0.5f, 2.f))) ++g_started;
}

void Shutdown() {
    if (g_state <= 0) return;
    __try {
        for (IXAudio2SourceVoice*& v : g_voice) if (v) { v->DestroyVoice(); v = nullptr; }
        for (IXAudio2SourceVoice*& v : g_wide) if (v) { v->DestroyVoice(); v = nullptr; }
        if (g_master) { g_master->DestroyVoice(); g_master = nullptr; }
        if (g_engine) { g_engine->Release(); g_engine = nullptr; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_state = 0;
}

} // namespace scit::shooter::sfx
