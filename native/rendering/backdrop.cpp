// See backdrop.hpp.
#include "rendering/backdrop.hpp"
#include "rendering/backdrop_math.hpp"
#include "rendering/backdrop_plan.hpp"
#include "random/pak_index.hpp"
#include "rendering/shader_ahead.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "shooter/shooter.hpp"
#include "night/night.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <future>
#include <memory>
#include <mutex>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef SCIT_BACKDROP_SKY
#include "backdrop_vs.h"
#include "backdrop_ps.h"
#include "scenery_vs.h"
#include "scenery_solid_ps.h"
#include "scenery_mist_ps.h"
#include "scenery_ground_ps.h"
#endif

namespace scit::rendering::backdrop {
namespace {

template <class... A> void Log(const char* fmt, A... a) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "backdrop", fmt, a...);
}

// ---- the game's side -------------------------------------------------------------------------------------------
// The world keeps the environment's settings at +0x5C (read from settings/environment_01.txt and the level's .txt
// by 0x454640) and the snow field's at [+0x58]. Environment::Apply (0x4552B0, thiscall, one argument, called after
// a level is loaded from 0x422898 and from 0x42193B) hands fog, sky and light on to the renderer.
constexpr uint32_t kRvaApply = 0x552B0, kRvaApplyCallA = 0x2193B, kRvaApplyCallB = 0x22898;
constexpr uint32_t kWorldSettings = 0x5C, kWorldSnow = 0x58;
constexpr uint32_t kFogOn = 0x44, kFogColour = 0x48, kFogHeight = 0x5C, kSkyColours = 0x7C;
// v98: ambient light 0 and 1, the sun's light and its angles (radians), the sky's two colours, its sun's two.
constexpr uint32_t kAmbient0 = 0x00, kAmbient1 = 0x0C, kSunLight = 0x30, kSunAngles = 0x3C, kSkySun = 0xA0;
constexpr uint32_t kSnowMinY = 0x0C, kSnowMaxY = 0x18, kSnowLowest = 0x20;

using ApplyFn = void(__thiscall*)(uint8_t* env, uint8_t* settings);
ApplyFn g_apply = nullptr;
uint8_t* g_env = nullptr;

struct Wish { bool sky = false, solid = false, bases = false, layers = false, strays = false, valley = false, dark = false, night = false, crowns = false, drift = false; int mist = 0; float light = 0.f; };
// The Definitive edition: Rosso's levels are a spring day and Santa's a winter night, or the other way round (World,
// Time of day), whatever the World look is set to.
bool Day() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    return gameplay::heroes::RossoLevel() ? c.rosso_sky : core::kDefinitive && c.santa_sky && game::LevelShown();
}
// 0 night, 1 a day over meadows, 2 a day over snow (backdrop.hlsl).
int DayKind() { return !Day() ? 0 : gameplay::heroes::RossoLevel() ? 1 : 2; }

// v90: the World look in every mode (world_enabled 2) or in Blizzard only (1), never on the menu's background level.
Wish Wanted() {
    Wish w;
    const bool blizzard = shooter::On();
    if (!blizzard && !game::InLevel()) return w;
    const auto& c = core::PluginMain::Instance().GetConfig();
    if (c.world_enabled <= 0 || (c.world_enabled == 1 && !blizzard)) return w;
    w.night = night::On();   // Long Night: its camera is high above Santa (see GameFrame)
    w.sky = c.world_sky;
    w.mist = c.world_mist;
    w.dark = c.world_dark_mist;
    w.solid = c.world_solid;
    w.light = c.world_dark_corners <= 0 ? 0.f : c.world_dark_corners == 1 ? 0.18f : 0.32f;   // v85
    w.bases = c.world_bases;
    w.layers = c.world_mist_surface && w.mist > 0;
    w.strays = c.world_hide_far;
    w.valley = c.world_valley && w.mist > 0;   // v86: its edges go into the mist
    // v94: firs on the giant trunks' tops, in first person only: the platform and Long Night cameras look down from
    // high up, where a crown could stand between them and Santa.
    // v98: no flat sheets by day or over meadows: against bright ground they were straight lines. The mist there drifts in
    // the ground's own picture (scenery.hlsl).
    w.drift = w.layers && (Day() || gameplay::heroes::RossoLevel());
    if (w.drift) w.layers = false;
    w.crowns = w.bases && blizzard;
    return w;
}

// ---- v85: the level's plan (rendering/backdrop_plan.hpp), read from its file on a worker ----------------------
struct Loaded {
    int episode = 0, level = 0;
    bool ok = false;
    std::string why;
    plan::Plan plan;
    plan::Field field;              // v86: for the valley floor
    int saves = 0;                  // the checkpoints among them
    std::vector<plan::V3> checks;   // checkpoints and exits in the file: to see that it is the level being played
    std::vector<std::string> names; // v89: the props' element names, for SCIT_BACKDROP_LOG
};

// v89: SCIT_BACKDROP_LOG=1: a line for every prop (where it is, what it stands on, whether its draw was found).
bool PropLog() {
    static const bool on = [] { char v[8]{}; return GetEnvironmentVariableA("SCIT_BACKDROP_LOG", v, sizeof v) > 0 && v[0] == '1'; }();
    return on;
}
bool DrawLog();
std::wstring GameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    return dir.substr(0, dir.find_last_of(L"\\/"));
}
bool Loose(const std::wstring& dir, const std::string& name, std::string& out) {
    std::wstring path = dir + L"\\bin_win32\\" + std::wstring(name.begin(), name.end());
    std::replace(path.begin(), path.end(), L'/', L'\\');
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}
std::shared_ptr<Loaded> LoadPlan(int episode, int levelNo) {
    auto r = std::make_shared<Loaded>();
    r->episode = episode;
    r->level = levelNo;
    static std::mutex mu;
    static std::unique_ptr<scit::random::GameData> data;
    static std::unique_ptr<levelwalk::Elements> elements;
    static bool failed = false;
    std::lock_guard<std::mutex> lock(mu);
    const std::wstring dir = GameDir();
    if (!elements && !failed) {
        data = std::make_unique<scit::random::GameData>();
        std::string err, et, pt;
        if (!data->Open(dir, err)) { failed = true; r->why = err; return r; }
        const auto read = [&](const std::string& n, std::string& out) { return Loose(dir, n, out) || data->Read(n, out); };
        if (!read("settings/elements.txt", et) || !read("settings/physics.txt", pt)) { failed = true; r->why = "settings missing"; return r; }
        elements = std::make_unique<levelwalk::Elements>(levelwalk::LoadElements(et, pt, read));
    }
    if (!elements) { r->why = "no elements"; return r; }
    char name[32];
    std::snprintf(name, sizeof name, "levels/%03d.dat", episode * 100 + levelNo);
    std::string dat, raw, err;
    level::Level lv;
    if (!(Loose(dir, name, dat) || data->Read(name, dat)) || !level::Unpack(dat, raw, &lv, err)) { r->why = std::string(name) + " unreadable"; return r; }
    r->plan = plan::Make(lv, *elements);
    r->field = plan::MakeField(r->plan, r->plan.rosso ? 2.f : 4.f);
    if (PropLog() || DrawLog()) for (const plan::Prop& p : r->plan.props) r->names.push_back(elements->Get(p.element).name);
    for (const level::Record& rec : lv.records) {
        const levelwalk::Kind k = rec.kind == 1 ? elements->Of(rec.element) : levelwalk::kOther;
        if (k == levelwalk::kSave || k == levelwalk::kExit) { r->checks.push_back(rec.a); r->saves += k == levelwalk::kSave; }
    }
    r->ok = true;
    return r;
}

std::future<std::shared_ptr<Loaded>> g_loading;
std::shared_ptr<Loaded> g_plan;      // the level's, once it is known to be the one being played
void* g_planWorld = nullptr;
int g_planEpisode = 0, g_planLevel = 0;
bool g_planWaiting = false;
float g_routeLow = 0.f;              // the plan's, lowered where Santa was seen standing
bool g_routeKnown = false;
uint64_t g_planVersion = 0;          // changes when the plan or the hiding does: the bases are made again

bool ReadFog(const uint8_t* s, mist::Fog& f) {
    for (int i = 0; i < 3; ++i) if (!game::ReadF(s + kFogColour + i * 4, f.colour[i])) return false;
    return game::ReadF(s + kFogHeight, f.heightFrom) && game::ReadF(s + kFogHeight + 4, f.heightSpan);
}
void WriteFog(uint8_t* s, const mist::Fog& f) {
    for (int i = 0; i < 3; ++i) game::WriteF(s + kFogColour + i * 4, f.colour[i]);
    game::WriteF(s + kFogHeight, f.heightFrom);
    game::WriteF(s + kFogHeight + 4, f.heightSpan);
}

// v98: a level's light, for the other time of day: Santa's by day has what the importer gave Rosso's (importer/rosso.cpp,
// Sky), Rosso's by night what settings/environment_01.txt has.
struct Tone { float v[23]; };   // ambient 0, ambient 1, sun, its angles, sky (2), sky's sun (2)
constexpr uint32_t ToneAt(int i) { return i < 6 ? kAmbient0 + uint32_t(i) * 4 : i < 9 ? kSunLight + uint32_t(i - 6) * 4 : i < 11 ? kSunAngles + uint32_t(i - 9) * 4
                                        : i < 17 ? kSkyColours + uint32_t(i - 11) * 4 : kSkySun + uint32_t(i - 17) * 4; }
constexpr float kTurn = 0.017453293f;
constexpr Tone kDayTone{ { .33f * .9f, .38f * .9f, .45f * .9f, .20f * .9f, .23f * .9f, .17f * .9f, 1.f * .64f, .90f * .64f, .68f * .64f, 110.f * kTurn, -46.f * kTurn,
                           2.2f, 3.6f, 4.4f, 2.6f, 3.4f, 3.4f, 2.4f, 2.2f, 1.6f, .8f, .7f, .5f } };
constexpr Tone kNightTone{ { .10f * 1.55f, .20f * 1.55f, .42f * 1.55f, .05f * 1.45f, .05f * 1.45f, .30f * 1.45f, .42f * .92f, .42f * .92f, .10f * .92f, 100.f * kTurn, -40.f * kTurn,
                             .6f, .6f, 3.f, 0.f, 0.f, .1f, 2.6f, 2.5f, 4.2f, .6f, .5f, 2.3f } };
Tone g_toneOriginal{}, g_toneWritten{};
bool g_toneOurs = false;
bool ReadTone(const uint8_t* s, Tone& t) { for (int i = 0; i < 23; ++i) if (!game::ReadF(s + ToneAt(i), t.v[i])) return false; return true; }
bool SameTone(const Tone& a, const Tone& b) { for (int i = 0; i < 23; ++i) if (std::fabs(a.v[i] - b.v[i]) > 1e-4f) return false; return true; }
// True: the light was changed.
bool PrepareTone(uint8_t* s) {
    if (!core::kDefinitive && !g_toneOurs && !gameplay::heroes::RossoLevel()) return false;
    Tone now{};
    if (!ReadTone(s, now)) return false;
    if (!(g_toneOurs && SameTone(now, g_toneWritten))) { g_toneOriginal = now; g_toneOurs = false; }
    const bool rosso = gameplay::heroes::RossoLevel(), day = Day(), swap = rosso != day && game::LevelShown();
    const Tone& wish = !swap ? g_toneOriginal : day ? kDayTone : kNightTone;
    g_toneOurs = swap;
    g_toneWritten = wish;
    if (SameTone(now, wish)) return false;
    for (int i = 0; i < 23; ++i) game::WriteF(s + ToneAt(i), wish.v[i]);
    Log("the level's light: %s", !swap ? "its own" : day ? "a day" : "a night");
    return true;
}

mist::Fog g_fogOriginal{}, g_fogWritten{};
mist::Fog g_fogNow{};   // v85: the fog as it is written now (the bases and the sheets go by its heights)
bool g_fogMist = false;
bool g_fogOurs = false;
// For the sky: the mist's colour as it stands in the game's fog right now, and whether there is any.
D3DCOLOR g_mistColour = 0;
int g_fogLines = 0;

// Puts the mist into the settings, or takes it out again. True: they changed and have to be applied.
bool Prepare(uint8_t* s) {
    mist::Fog now{};
    uint32_t on = 0;
    if (!s || !ReadFog(s, now) || !game::ReadU32(s + kFogOn, on)) return false;
    const Wish settings = Wanted();
    const int want = (on & 0xFF) ? settings.mist : 0;
    if (!(g_fogOurs && mist::Same(now, g_fogWritten))) {   // fresh from the level's files
        g_fogOriginal = now;
        g_fogOurs = false;
    }
    const bool tone = PrepareTone(s);
    float sky[6]{};
    for (int i = 0; i < 6; ++i) game::ReadF(s + kSkyColours + i * 4, sky[i]);
    mist::Fog level = g_fogOriginal;
    const bool day = Day();
    if (day) { level.colour[0] = 0.60f; level.colour[1] = 0.75f; level.colour[2] = 0.82f; }   // a spring haze
    const bool rossoNight = !day && gameplay::heroes::RossoLevel();
    if (rossoNight) level.colour[0] = level.colour[1] = level.colour[2] = 0.f;   // the mist takes the night sky's colour
    const mist::Fog wish = want ? mist::Make(level, sky, want, g_routeKnown, g_routeLow, settings.dark && !day) : level;
    const bool change = !mist::Same(now, wish);
    if (change) {
        WriteFog(s, wish);
        if (g_fogLines < 12) {
            ++g_fogLines;
            if (want) Log("mist: the fog is %.3f %.3f %.3f from %.1f m up to %.1f m (the level's: %.3f %.3f %.3f from %.1f m)",
                          double(wish.colour[0]), double(wish.colour[1]), double(wish.colour[2]), double(wish.heightFrom), double(wish.heightFrom + wish.heightSpan),
                          double(g_fogOriginal.colour[0]), double(g_fogOriginal.colour[1]), double(g_fogOriginal.colour[2]), double(g_fogOriginal.heightFrom));
            else Log("mist: the level's own fog is back");
        }
    }
    g_fogOurs = want != 0 || day || rossoNight;
    g_fogWritten = wish;
    g_fogNow = wish;
    g_fogMist = want != 0;
    g_mistColour = want ? D3DCOLOR_ARGB(255, mist::Byte(wish.colour[0]), mist::Byte(wish.colour[1]), mist::Byte(wish.colour[2])) : 0;
    return change || tone;
}

void __fastcall HookApply(uint8_t* env, void*, uint8_t* settings) {
    g_env = env;
    Prepare(settings);
    g_apply(env, settings);
}

// The snow field's layers: the game's are (camera's layer - 2) .. (camera's layer), never below `lowest`.
int g_snowOriginal[3]{}, g_snowWritten[3]{};
bool g_snowOurs = false, g_snowSaid = false;
void Snow(uint8_t* world, bool want) {
    void* pv = nullptr;
    if (!game::ReadPtr(world + kWorldSnow, pv) || !pv) return;
    auto* p = static_cast<uint8_t*>(pv);
    int32_t now[3]{};
    if (!game::ReadI32(p + kSnowMinY, now[0]) || !game::ReadI32(p + kSnowMaxY, now[1]) || !game::ReadI32(p + kSnowLowest, now[2])) return;
    if (!(g_snowOurs && !memcmp(now, g_snowWritten, sizeof now))) {
        memcpy(g_snowOriginal, now, sizeof now);
        g_snowOurs = false;
    }
    int32_t wish[3] = { g_snowOriginal[0], g_snowOriginal[1], g_snowOriginal[2] };
    // The same number of layers, moved up by one: the pool of snow pieces was made for that many.
    const bool fits = g_snowOriginal[1] - g_snowOriginal[0] >= 1 && g_snowOriginal[1] - g_snowOriginal[0] <= 4 && std::abs(g_snowOriginal[0]) < 8;
    if (want && fits) { wish[0] += 1; wish[1] += 1; wish[2] -= 1; }
    const bool none = Day();   // v98: a clear day: no flakes below this layer, so none at all
    if (none) wish[2] = 100000;
    if (memcmp(now, wish, sizeof now)) {
        game::WriteI32(p + kSnowMinY, wish[0]);
        game::WriteI32(p + kSnowMaxY, wish[1]);
        game::WriteI32(p + kSnowLowest, wish[2]);
        if (want && !g_snowSaid) {
            g_snowSaid = true;
            Log("snow: layers %d..%d round the camera's (the game's: %d..%d), down to layer %d", wish[0], wish[1], g_snowOriginal[0], g_snowOriginal[1], wish[2]);
        }
    }
    g_snowOurs = (want && fits) || none;
    memcpy(g_snowWritten, wish, sizeof wish);
}

// ---- the picture's side ----------------------------------------------------------------------------------------
std::unordered_set<IDirect3DVertexShader9*> g_skyShaders, g_levelShaders;
IDirect3DVertexShader9* g_shader = nullptr;   // the one the game has set
bool g_isSky = false, g_isLevel = false;
DWORD g_cull = D3DCULL_CCW;

struct Corner { float x, y, z, u, v; D3DCOLOR mist; };
constexpr int kAround = 64, kRings = 24;
constexpr int kCorners = (kAround + 1) * (kRings + 1), kTriangles = kAround * kRings * 2;
IDirect3DVertexBuffer9* g_corners = nullptr;
IDirect3DIndexBuffer9* g_order = nullptr;
IDirect3DVertexDeclaration9* g_layout = nullptr;
IDirect3DVertexShader9* g_skyVertex = nullptr;
IDirect3DPixelShader9* g_skyPixel = nullptr;
bool g_tried = false, g_made = false, g_skySaid = false, g_solidSaid = false;
D3DCOLOR g_painted = 1;   // the mist colour in the corners (1: none yet)
int g_paintedDay = 0;

bool Paint(D3DCOLOR mistColour, int day = 0) {
    Corner* c = nullptr;
    if (FAILED(g_corners->Lock(0, 0, reinterpret_cast<void**>(&c), 0)) || !c) return false;
    for (int r = 0; r <= kRings; ++r) {
        const float up = 1.5707963f - 3.1415927f * float(r) / float(kRings);
        for (int a = 0; a <= kAround; ++a) {
            const float turn = 6.2831853f * float(a) / float(kAround);
            // As the game's ring: 0.5 where it faces -z, four times the picture all the way round.
            *c++ = { std::cos(up) * std::sin(turn), std::sin(up), -std::cos(up) * std::cos(turn), 0.5f + 4.f * float(a) / float(kAround), float(day), mistColour };
        }
    }
    g_corners->Unlock();
    g_painted = mistColour;
    g_paintedDay = day;
    return true;
}

void DropSky() {
    if (g_corners) { g_corners->Release(); g_corners = nullptr; }
    if (g_order) { g_order->Release(); g_order = nullptr; }
    if (g_layout) { g_layout->Release(); g_layout = nullptr; }
    if (g_skyVertex) { g_skyVertex->Release(); g_skyVertex = nullptr; }
    if (g_skyPixel) { g_skyPixel->Release(); g_skyPixel = nullptr; }
    g_tried = g_made = false;
    g_painted = 1;
}

bool Make(IDirect3DDevice9* dev) {
    if (g_tried) return g_made;
    g_tried = true;
#ifdef SCIT_BACKDROP_SKY
    static const D3DVERTEXELEMENT9 kLayout[] = {
        { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
        { 0, 20, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END() };
    uint16_t* i = nullptr;
    if (FAILED(dev->CreateVertexDeclaration(kLayout, &g_layout)) ||
        FAILED(dev->CreateVertexBuffer(kCorners * sizeof(Corner), D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &g_corners, nullptr)) ||
        FAILED(dev->CreateIndexBuffer(kTriangles * 3 * sizeof(uint16_t), D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &g_order, nullptr)) ||
        FAILED(dev->CreateVertexShader(reinterpret_cast<const DWORD*>(backdropVertexBytecode), &g_skyVertex)) ||
        FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(backdropPixelBytecode), &g_skyPixel)) ||
        FAILED(g_order->Lock(0, 0, reinterpret_cast<void**>(&i), 0)) || !i) {
        Log("the whole sky could not be made on this device: the game's own sky stays");
        DropSky();
        g_tried = true;
        return false;
    }
    for (int r = 0; r < kRings; ++r)
        for (int a = 0; a < kAround; ++a) {
            const int p = r * (kAround + 1) + a, q = p + kAround + 1;
            const uint16_t six[6] = { uint16_t(p), uint16_t(q), uint16_t(p + 1), uint16_t(p + 1), uint16_t(q), uint16_t(q + 1) };
            memcpy(i, six, sizeof six);
            i += 6;
        }
    g_order->Unlock();
    g_made = Paint(0);
#else
    (void)dev;
#endif
    return g_made;
}


// ---- v85: the game's vertex constants, its camera and fog this picture -------------------------------------------
float g_vc[256][4]{};                // a copy of what the game set
std::unordered_set<IDirect3DVertexShader9*> g_instancedShaders, g_screenShaders;
bool g_isInstanced = false, g_isScreen = false;
struct Camera { float rows[7][4]; bool have = false; };   // c3..c9: projection rows, eye, fog terms, fog colour
Camera g_camera;
bool g_levelDrawn = false, g_sceneryDone = false;
IDirect3DSurface9 *g_levelTarget = nullptr, *g_levelDepth = nullptr;   // held (AddRef) until the picture is shown
D3DVIEWPORT9 g_levelViewport{};
float g_floorSet = -1.f;             // c223 as the device has it (-1: not known)

void ForgetTargets() {
    if (g_levelTarget) { g_levelTarget->Release(); g_levelTarget = nullptr; }
    if (g_levelDepth) { g_levelDepth->Release(); g_levelDepth = nullptr; }
}

// ---- v85: hiding far floating props -----------------------------------------------------------------------------
std::vector<plan::V3> g_hide;        // where they stand (their draws' translation)
bool g_hideOn = false;
int g_hiddenDraws = 0, g_hiddenInstances = 0;
bool g_hideSaid = false;
bool Hidden(float x, float y, float z) {
    for (const plan::V3& h : g_hide)
        if (std::fabs(h.x - x) < 0.05f && std::fabs(h.y - y) < 0.05f && std::fabs(h.z - z) < 0.05f) return true;
    return false;
}
// The instance rows zeroed for this draw, to put back after it.
std::vector<int> g_zeroed;

// ---- v89: which props the game drew, so that a base is drawn only with its prop ----------------------------------
// The game leaves props out by itself (by distance, by the view). A prop whose draw has been found at least once in
// the level gets its base only in pictures where it was drawn (this one or the one before); a prop whose draw was
// never found keeps its base always, as before v89.
uint64_t PlaceKey(float x, float y, float z) {
    const auto q = [](float v) { return uint64_t(uint32_t(int32_t(std::lround(v * 64.f))) & 0x1FFFFFu); };
    return q(x) | q(y) << 21 | q(z) << 42;
}
std::unordered_map<uint64_t, std::vector<uint32_t>> g_propAt;   // a draw's translation -> the props there
std::vector<uint32_t> g_propSeen;    // the picture each prop was last drawn in
std::vector<uint8_t> g_propFound;    // 1: drawn alone, 2: in a batch
uint32_t g_picture = 1;
UINT g_rowsTop = 0;                  // the highest instance row written since the last lit draw
int g_seenSingles = 0, g_seenBatched = 0;
uint32_t g_seenSaidAt = 0;

void PropDrawnAt(float x, float y, float z, uint8_t how) {
    const auto it = g_propAt.find(PlaceKey(x, y, z));
    if (it == g_propAt.end()) return;
    for (uint32_t i : it->second) {
        if (i >= g_propSeen.size()) continue;
        g_propSeen[i] = g_picture;
        if (!g_propFound[i]) { g_propFound[i] = how; ++(how == 1 ? g_seenSingles : g_seenBatched); }
    }
}
bool PropShown(uint32_t i) { return i >= g_propFound.size() || !g_propFound[i] || g_propSeen[i] + 1 >= g_picture; }

// ---- v94 developer switch SCIT_BACKDROP_DRAWS=1: every lit draw of one picture, ten seconds into a level, with the
// prop nearest each translation it carries (how the game draws its trees, trunks and houses).
bool DrawLog() {
    static const bool on = [] { char v[8]{}; return GetEnvironmentVariableA("SCIT_BACKDROP_DRAWS", v, sizeof v) > 0 && v[0] == '1'; }();
    return on;
}
struct DrawNote { D3DPRIMITIVETYPE type = D3DPT_TRIANGLELIST; INT base = 0; UINT minIndex = 0, vertices = 0, start = 0, primitives = 0; };
DrawNote g_note;
uint32_t g_dumpPicture = 0;
int g_dumpLines = 0;

// ---- v94: copies of the game's own trunk and fir (plan::Echoes) ---------------------------------------------------
// The first draw in a level of a trunk's middle piece and of a big or giant fir (found by their places, as the props
// are) is kept with all the device's state as the game had set it (a state block: shaders, textures, the lightmap,
// buffers); after the world, it is drawn again at each echo's matrix, with this picture's camera and fog.
// Every trunk mesh and every fir is one mesh at its own scale (seen in the draws: 2-4, SCIT_BACKDROP_DRAWS).
struct Template { IDirect3DStateBlock9* block = nullptr; DrawNote draw; };
Template g_template[2];                                          // 0: the trunk's middle piece, 1: the fir
std::unordered_map<uint64_t, int> g_sourceAt;                    // a draw's translation -> the mesh it shows
std::unordered_map<uint64_t, std::vector<uint32_t>> g_stackAt;   // a trunk piece's place -> its prop
std::vector<uint32_t> g_stackSeen;                               // the picture a piece of each trunk was last drawn in
float g_stackReach = 0.f;                                        // the farthest from the eye a trunk piece was drawn
std::vector<plan::Echo> g_echoes;
bool g_echoSaid = false;

void DropTemplates() {
    for (Template& t : g_template) {
        if (t.block) t.block->Release();
        t = Template{};
    }
}
// A piece is drawn in parts (a trunk: its bark, and the ring disc of its cut end, 21 corners and 20 triangles; 2-2 draws
// the disc first), so the largest part drawn at its place is kept, not the first: copies of the disc lay flat brown
// rings under the trunks. kLeast: below it a part is never the whole piece.
constexpr UINT kLeast[2] = { 40, 100 };
void Keep(IDirect3DDevice9* dev, int mesh) {
    Template& t = g_template[mesh];
    if (g_note.primitives < kLeast[mesh] || (t.block && g_note.primitives <= t.draw.primitives)) return;
    IDirect3DStateBlock9* block = nullptr;
    if (FAILED(dev->CreateStateBlock(D3DSBT_ALL, &block)) || !block) return;   // made with the state as it is
    const UINT before = t.block ? t.draw.primitives : 0;
    if (t.block) t.block->Release();
    t.block = block;
    t.draw = g_note;
    if (before) Log("the game's %s is kept to be drawn again (%u corners, %u triangles; a part of %u triangles before)", mesh ? "fir" : "trunk", g_note.vertices, g_note.primitives, before);
    else Log("the game's %s is kept to be drawn again (%u corners, %u triangles)", mesh ? "fir" : "trunk", g_note.vertices, g_note.primitives);
}

// ---- v85: the bases and the mist sheets --------------------------------------------------------------------------
struct SceneCorner { float x, y, z; D3DCOLOR c; };
IDirect3DVertexDeclaration9* g_sceneLayout = nullptr;
IDirect3DVertexShader9* g_sceneVertex = nullptr;
IDirect3DPixelShader9 *g_solidPixel = nullptr, *g_mistPixel = nullptr, *g_groundPixel = nullptr;
IDirect3DTexture9* g_cloud = nullptr;
IDirect3DVertexBuffer9* g_bases = nullptr;
UINT g_baseCount = 0, g_groundCount = 0;   // triangles: the ground's first in g_bases, then the bases'
std::vector<plan::Range> g_ranges;         // v89: each prop's corners among the bases' (from the bases' first)
std::vector<plan::Base> g_baseKinds;       // v89: SCIT_BACKDROP_LOG: what each prop stands on
std::vector<float> g_propGround;           // ... and the valley's height under it
float g_basesColour[3] = { -1.f, -1.f, -1.f };
uint64_t g_basesMadeFor = ~0ull;
IDirect3DStateBlock9* g_sceneState = nullptr;
bool g_sceneTried = false, g_sceneMade = false, g_sceneSaid = false, g_targetSaid = false;
float g_basesBottom = 0.f;

void DropScene() {
    for (IUnknown** u : { reinterpret_cast<IUnknown**>(&g_sceneLayout), reinterpret_cast<IUnknown**>(&g_sceneVertex), reinterpret_cast<IUnknown**>(&g_solidPixel),
                          reinterpret_cast<IUnknown**>(&g_mistPixel), reinterpret_cast<IUnknown**>(&g_groundPixel), reinterpret_cast<IUnknown**>(&g_cloud), reinterpret_cast<IUnknown**>(&g_bases),
                          reinterpret_cast<IUnknown**>(&g_sceneState) })
        if (*u) { (*u)->Release(); *u = nullptr; }
    g_baseCount = g_groundCount = 0;
    g_basesMadeFor = ~0ull;
    g_sceneTried = g_sceneMade = false;
}

// Soft, tiling noise for the sheets: a few octaves of smooth value noise on a 128 grid, with its smaller copies.
bool MakeCloud(IDirect3DDevice9* dev) {
    constexpr int n = 128;
    if (FAILED(dev->CreateTexture(n, n, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_cloud, nullptr)) || !g_cloud) return false;
    std::vector<float> v(n * n, 0.f);
    float amp = 0.55f, total = 0.f;
    for (int cells = 4; cells <= 32; cells *= 2) {
        std::vector<float> grid(cells * cells);
        for (int i = 0; i < cells * cells; ++i) grid[i] = plan::Hash(float(i % cells) + 0.37f * cells, float(i / cells), cells);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x) {
                const float fx = float(x) * cells / n, fy = float(y) * cells / n;
                const int x0 = int(fx), y0 = int(fy);
                float tx = fx - x0, ty = fy - y0;
                tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
                const auto g = [&](int a, int b) { return grid[(b % cells) * cells + (a % cells)]; };
                const float top = g(x0, y0) + (g(x0 + 1, y0) - g(x0, y0)) * tx, low = g(x0, y0 + 1) + (g(x0 + 1, y0 + 1) - g(x0, y0 + 1)) * tx;
                v[y * n + x] += amp * (top + (low - top) * ty);
            }
        total += amp;
        amp *= 0.5f;
    }
    for (float& f : v) f /= total;
    const DWORD levels = g_cloud->GetLevelCount();
    int size = n;
    for (DWORD l = 0; l < levels; ++l) {
        D3DLOCKED_RECT lr{};
        if (FAILED(g_cloud->LockRect(l, &lr, nullptr, 0))) return false;
        for (int y = 0; y < size; ++y) {
            auto* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(lr.pBits) + y * lr.Pitch);
            for (int x = 0; x < size; ++x) {
                const uint32_t b = uint32_t(std::clamp(v[y * size + x], 0.f, 1.f) * 255.f + 0.5f);
                row[x] = 0xFF000000u | (b << 16) | (b << 8) | b;
            }
        }
        g_cloud->UnlockRect(l);
        if (size == 1) break;
        const int half = size / 2;   // the next, smaller copy: each texel the mean of four
        std::vector<float> next(half * half);
        for (int y = 0; y < half; ++y)
            for (int x = 0; x < half; ++x)
                next[y * half + x] = 0.25f * (v[(2 * y) * size + 2 * x] + v[(2 * y) * size + 2 * x + 1] + v[(2 * y + 1) * size + 2 * x] + v[(2 * y + 1) * size + 2 * x + 1]);
        v.swap(next);
        size = half;
    }
    return true;
}

bool MakeScene(IDirect3DDevice9* dev) {
    if (g_sceneTried) return g_sceneMade;
    g_sceneTried = true;
#ifdef SCIT_BACKDROP_SKY
    static const D3DVERTEXELEMENT9 kLayout[] = {
        { 0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END() };
    if (FAILED(dev->CreateVertexDeclaration(kLayout, &g_sceneLayout)) ||
        FAILED(dev->CreateVertexShader(reinterpret_cast<const DWORD*>(sceneryVertexBytecode), &g_sceneVertex)) ||
        FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(scenerySolidBytecode), &g_solidPixel)) ||
        FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(sceneryMistBytecode), &g_mistPixel)) ||
        FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(sceneryGroundBytecode), &g_groundPixel)) ||
        FAILED(dev->CreateStateBlock(D3DSBT_ALL, &g_sceneState)) || !MakeCloud(dev)) {
        Log("the bases and the mist sheets could not be made on this device");
        DropScene();
        g_sceneTried = true;
        return false;
    }
    g_sceneMade = true;
#else
    (void)dev;
#endif
    return g_sceneMade;
}

// The valley's ground and the bases' corners, again when the plan, the hiding, the settings or the mist changed.
void MakeBases(IDirect3DDevice9* dev, const Wish& w) {
    const float bottom = g_fogNow.heightFrom;
    const uint64_t key = g_planVersion * 16 + (w.strays ? 1 : 0) + (w.bases ? 2 : 0) + (w.valley ? 4 : 0) + (w.crowns ? 8 : 0) + (Day() ? 1ull << 62 : 0);
    const bool sameColour = std::fabs(g_fogNow.colour[0] - g_basesColour[0]) < 0.002f && std::fabs(g_fogNow.colour[1] - g_basesColour[1]) < 0.002f &&
                            std::fabs(g_fogNow.colour[2] - g_basesColour[2]) < 0.002f;
    if (key == g_basesMadeFor && std::fabs(bottom - g_basesBottom) < 0.05f && sameColour) return;
    g_basesMadeFor = key;
    g_basesBottom = bottom;
    for (int i = 0; i < 3; ++i) g_basesColour[i] = g_fogNow.colour[i];
    if (g_bases) { g_bases->Release(); g_bases = nullptr; }
    g_baseCount = g_groundCount = 0;
    g_ranges.clear();
    g_echoes.clear();
    if (!(w.bases || w.valley) || !g_plan) return;
    std::vector<plan::Corner> ground, bases;
    plan::Valley valley;
    const plan::Palette& colours = plan::Colours(g_plan->plan.rosso, Day());
    if (w.valley && g_plan->field.Valid()) {
        valley = plan::MakeValley(g_plan->field, g_routeLow, bottom, w.strays);
        // Night snow: a cool grey lifted by the mist's own colour, so it sits in the same light as the level.
        const float snow[3] = { 0.36f + 0.9f * g_fogNow.colour[0], 0.38f + 0.9f * g_fogNow.colour[1], 0.44f + 0.9f * g_fogNow.colour[2] };
        plan::Ground(valley, g_plan->plan.rosso || Day() ? colours.ground : snow, ground);
    }
    std::vector<plan::Base> kinds;
    if (w.bases) plan::Bases(g_plan->plan, bottom, w.strays, bases, valley.Valid() ? &valley : nullptr, &g_ranges, &kinds, colours);
    if (w.bases) {
        int count[7]{};
        for (plan::Base b : kinds) ++count[int(b)];
        Log("bases%s: %d foundations, %d pillars, %d stems, %d rock islands, %d trunks, %d columns", g_plan->plan.tall ? " (a tall level)" : "",
            count[1], count[2], count[3], count[4], count[5], count[6]);
        // v94: the game's trunk going on down, and firs on the giant trunks' tops.
        plan::Echoes(g_plan->plan, bottom, valley.Valid() ? &valley : nullptr, w.crowns, g_echoes);
        int crowns = 0;
        for (const plan::Echo& e : g_echoes) crowns += e.mesh;
        if (!g_echoes.empty()) Log("the game's trunk drawn %d more times under trunks, its fir on %d tops", int(g_echoes.size()) - crowns, crowns);
    }
    // v89: for SCIT_BACKDROP_LOG, written after ten seconds of the level (OnPresent), when the draws are known.
    if (PropLog() && w.bases) {
        g_baseKinds = kinds;
        g_propGround.assign(g_plan->plan.props.size(), -1e9f);
        for (size_t i = 0; i < g_plan->plan.props.size() && valley.Valid(); ++i) {
            const plan::Prop& p = g_plan->plan.props[i];
            g_propGround[i] = plan::GroundAt(valley, 0.5f * (p.box.x0 + p.box.x1), 0.5f * (p.box.z0 + p.box.z1));
        }
    }
    const size_t all = ground.size() + bases.size();
    if (!all) return;
    void* to = nullptr;
    if (FAILED(dev->CreateVertexBuffer(UINT(all * sizeof(SceneCorner)), D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &g_bases, nullptr)) ||
        FAILED(g_bases->Lock(0, 0, &to, 0)) || !to) {
        if (g_bases) { g_bases->Release(); g_bases = nullptr; }
        return;
    }
    static_assert(sizeof(SceneCorner) == sizeof(plan::Corner), "the same corners");
    if (!ground.empty()) memcpy(to, ground.data(), ground.size() * sizeof(SceneCorner));
    if (!bases.empty()) memcpy(static_cast<char*>(to) + ground.size() * sizeof(SceneCorner), bases.data(), bases.size() * sizeof(SceneCorner));
    g_bases->Unlock();
    g_groundCount = UINT(ground.size() / 3);
    g_baseCount = UINT(bases.size() / 3);
    Log("valley floor: %u triangles; bases: %u triangles; the mist thick from %.1f m", g_groundCount, g_baseCount, double(bottom));
}

// v94: a trunk is copied where a piece of it was drawn in this picture or the one before, or where it is nearer the
// eye than any trunk piece the game has drawn in this level (looking up at a crown, the pieces under it can be out of
// view): so the copies come and go with the game's own pieces.
bool EchoShown(const plan::Echo& e, const float* eye) {
    if (e.prop < g_stackSeen.size() && g_stackSeen[e.prop] && g_stackSeen[e.prop] + 1 >= g_picture) return true;
    return g_stackReach > 0.f && std::hypot(e.rows[0][3] - eye[0], e.rows[2][3] - eye[2]) < g_stackReach;
}

UINT DrawEchoes(IDirect3DDevice9* dev, const Wish& w) {
    UINT drawn = 0;
    const float* eye = g_camera.rows[4];
    for (int mesh = 0; mesh < 2; ++mesh) {
        const Template& t = g_template[mesh];
        if (!t.block) continue;
        bool ready = false;
        for (const plan::Echo& e : g_echoes) {
            if (e.mesh != mesh || !EchoShown(e, eye)) continue;
            if (!ready) {
                ready = true;
                t.block->Apply();                                          // the game's state for that piece
                dev->SetViewport(&g_levelViewport);
                dev->SetVertexShaderConstantF(3, &g_camera.rows[0][0], 7);   // this picture's camera, eye and fog (c3..c9)
                const float floorLight[4] = { w.light, 0.f, 0.f, 0.f };
                dev->SetPixelShaderConstantF(shaders::kFloorRegister, floorLight, 1);
                if (w.solid) dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            }
            dev->SetVertexShaderConstantF(0, &e.rows[0][0], 3);
            if (SUCCEEDED(dev->DrawIndexedPrimitive(t.draw.type, t.draw.base, t.draw.minIndex, t.draw.vertices, t.draw.start, t.draw.primitives))) ++drawn;
        }
    }
    return drawn;
}

void DrawScenery(IDirect3DDevice9* dev) {
    const Wish w = Wanted();
    if (!(w.bases || w.layers || w.valley) || !g_camera.have || !g_levelTarget || !g_levelDepth || !MakeScene(dev)) return;
    MakeBases(dev, w);
    const bool sheets = w.layers && g_fogMist;
    const bool echoes = !g_echoes.empty() && (g_template[0].block || g_template[1].block);
    if (!g_baseCount && !g_groundCount && !sheets && !echoes) return;

    g_sceneState->Capture();
    IDirect3DSurface9 *target = nullptr, *depth = nullptr;
    dev->GetRenderTarget(0, &target);
    dev->GetDepthStencilSurface(&depth);
    if (target != g_levelTarget || depth != g_levelDepth) {
        if (!g_targetSaid) { g_targetSaid = true; Log("the world's picture was left before the interface: the bases and sheets go back into it"); }
        dev->SetRenderTarget(0, g_levelTarget);
        dev->SetDepthStencilSurface(g_levelDepth);
    }
    dev->SetViewport(&g_levelViewport);
    // v94: the copies of the game's trunk and fir first, with its own state (everything below is set again after).
    if (echoes) {
        const UINT drawn = DrawEchoes(dev, w);
        if (!g_echoSaid && drawn) {
            g_echoSaid = true;
            Log("drawn into the level: %u copies of the game's trunk and fir", drawn);
        }
    }
    // The camera and fog the game's lit pieces had: rows c3..c6, eye c7, fog c8; the fog's colour c9.
    dev->SetVertexShaderConstantF(249, &g_camera.rows[0][0], 6);
    const float* fogColour = g_camera.rows[6];
    dev->SetPixelShaderConstantF(218, fogColour, 1);
    const float* eye = g_camera.rows[4];
    const float seconds = float(GetTickCount64() % 3600000ull) / 1000.f;
    const float sheet[4] = { seconds, w.mist >= 2 ? 0.8f : 0.6f, 160.f, eye[1] };
    dev->SetPixelShaderConstantF(219, sheet, 1);
    dev->SetPixelShaderConstantF(220, eye, 1);
    const float drift[4] = { w.drift ? 1.f : 0.f, g_plan && g_plan->plan.rosso ? 1.f : 0.f, 0.f, 0.f };   // v98: see ground()
    dev->SetPixelShaderConstantF(221, drift, 1);
    dev->SetVertexShader(g_sceneVertex);
    dev->SetVertexDeclaration(g_sceneLayout);
    dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x07);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
    dev->SetRenderState(D3DRS_DEPTHBIAS, 0);
    dev->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, 0);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    HRESULT groundResult = S_OK, baseResult = S_OK, mistResult = S_OK;
    dev->SetStreamSourceFreq(0, 1);
    if (g_baseCount || g_groundCount) {
        dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        dev->SetStreamSource(0, g_bases, 0, sizeof(SceneCorner));
        dev->SetTexture(0, g_cloud);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
        if (g_groundCount) {
            dev->SetPixelShader(g_groundPixel);
            groundResult = dev->DrawPrimitive(D3DPT_TRIANGLELIST, 0, g_groundCount);
        }
        if (g_baseCount) {
            // v89: only the bases of props the game drew (PropShown), neighbours in one draw.
            dev->SetPixelShader(g_solidPixel);
            UINT from = 0, count = 0;
            const auto flush = [&] {
                if (count && SUCCEEDED(baseResult)) baseResult = dev->DrawPrimitive(D3DPT_TRIANGLELIST, g_groundCount * 3 + from, count / 3);
                count = 0;
            };
            for (const plan::Range& r : g_ranges) {
                if (!PropShown(r.prop)) continue;
                // v94: the game's own trunk goes on down. v95: a level with a middle piece waits for its first draw:
                // till then the plain bark columns stood under the trunks as brown logs.
                if (r.kind == plan::Base::Trunk && (g_template[0].block || (g_plan && !g_plan->plan.trunkMids.empty()))) continue;
                if (count && from + count != r.first) flush();
                if (!count) from = r.first;
                count += r.count;
            }
            flush();
        }
    }
    if (sheets) {
        // Five sheets in the top part of the mist, far from the eye first.
        const float top = g_fogNow.heightFrom + g_fogNow.heightSpan, span = std::min(g_fogNow.heightSpan, 6.f);
        dev->SetPixelShader(g_mistPixel);
        dev->SetTexture(0, g_cloud);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        const float r = 160.f, cx = std::floor(eye[0]), cz = std::floor(eye[2]);
        SceneCorner quads[5 * 6];
        int n = 0;
        for (int k = 0; k < 5; ++k) {
            const int i = eye[1] > top ? 4 - k : k;   // from the eye's far side
            const float y = top - 0.25f - span * float(i) / 5.f;
            const uint32_t a = uint32_t((0.5f + 0.1f * float(i)) * 255.f);
            const D3DCOLOR c = (a << 24) | 0xFFFFFFu;
            const SceneCorner q[6] = { { cx - r, y, cz - r, c }, { cx + r, y, cz - r, c }, { cx - r, y, cz + r, c },
                                       { cx + r, y, cz - r, c }, { cx + r, y, cz + r, c }, { cx - r, y, cz + r, c } };
            for (const SceneCorner& one : q) quads[n++] = one;
        }
        mistResult = dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 10, quads, sizeof(SceneCorner));
    }
    // A state block keeps no surfaces: the game's are put back by hand, before the rest (which sets the viewport).
    dev->SetRenderTarget(0, target);
    dev->SetDepthStencilSurface(depth);
    g_sceneState->Apply();
    if (target) target->Release();
    if (depth) depth->Release();
    static bool failed = false;
    if (!failed && (FAILED(groundResult) || FAILED(baseResult) || FAILED(mistResult))) {
        failed = true;
        Log("scenery draw failed: ground %08lx, bases %08lx, mist %08lx", groundResult, baseResult, mistResult);
    }
    if (!g_sceneSaid && g_plan && !failed) {
        g_sceneSaid = true;
        Log("drawn into the level: %u triangles of valley floor, %u of bases%s", g_groundCount, g_baseCount, sheets ? ", and the mist's sheets" : "");
    }
}

// ---- v85: the plan for the level being played ----------------------------------------------------------------
// The file's checkpoints and exits against the running level's: a level made by the mod in another place (or a
// file changed since) must not be planned from the wrong file.
bool SameLevel(const Loaded& l) {
    std::vector<plan::V3> live;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourSavepoint || e.behaviour == game::kBehaviourExit) live.push_back({ e.pos.x, e.pos.y, e.pos.z });
        return true;
    });
    // The game does not list its exits among the live pieces: a level without checkpoints (Easter) has nothing to compare.
    if (live.empty() && !l.saves) return true;
    if (live.empty() || l.checks.empty()) {
        Log("level %d-%d: %zu exits and checkpoints here, %zu in the file", l.episode, l.level, live.size(), l.checks.size());
        return false;
    }
    for (const plan::V3& a : live) {
        bool found = false;
        for (const plan::V3& b : l.checks) found = found || (std::fabs(a.x - b.x) < 0.6f && std::fabs(a.y - b.y) < 0.6f && std::fabs(a.z - b.z) < 0.6f);
        if (!found) {
            Log("level %d-%d: %.1f %.1f %.1f is not in the file (its first: %.1f %.1f %.1f)", l.episode, l.level, double(a.x), double(a.y), double(a.z), double(l.checks[0].x), double(l.checks[0].y), double(l.checks[0].z));
            return false;
        }
    }
    return true;
}

void ForgetProps() {
    g_propAt.clear();
    g_propSeen.clear();
    g_propFound.clear();
    g_seenSingles = g_seenBatched = 0;
    g_seenSaidAt = 0;
    // v94: the kept draws hold the level's buffers and textures: let them go with the level.
    g_sourceAt.clear();
    g_stackAt.clear();
    g_stackSeen.clear();
    g_stackReach = 0.f;
    g_echoes.clear();
    g_echoSaid = false;
    DropTemplates();
}

void UsePlan(std::shared_ptr<Loaded> l, const Wish& w) {
    g_plan.reset();
    g_hide.clear();
    ForgetProps();
    if (l && l->ok && SameLevel(*l)) {
        g_plan = std::move(l);
        g_routeKnown = g_plan->plan.route;
        g_routeLow = g_plan->plan.routeLow;
        const auto& props = g_plan->plan.props;
        g_propSeen.assign(props.size(), 0);
        g_propFound.assign(props.size(), 0);
        for (uint32_t i = 0; i < props.size(); ++i) g_propAt[PlaceKey(props[i].pos.x, props[i].pos.y, props[i].pos.z)].push_back(i);
        // v94: the draws to keep, and every trunk piece's place.
        for (const plan::V3& v : g_plan->plan.trunkMids) g_sourceAt.emplace(PlaceKey(v.x, v.y, v.z), 0);
        for (const plan::V3& v : g_plan->plan.firs) g_sourceAt.emplace(PlaceKey(v.x, v.y, v.z), 1);
        g_stackSeen.assign(props.size(), 0);
        for (uint32_t i = 0; i < props.size(); ++i)
            for (const plan::V3& v : props[i].stack) g_stackAt[PlaceKey(v.x, v.y, v.z)].push_back(i);
        g_seenSaidAt = g_picture;
        Log("level %d-%d: the route's floors %.1f to %.1f m%s; %zu props, %d floating (%d far from the route)", g_plan->episode, g_plan->level,
            double(g_routeLow), double(g_plan->plan.routeHigh), g_plan->plan.tall ? " (a tall level)" : "", props.size(), g_plan->plan.floating, g_plan->plan.strays);
    } else {
        // Only the running level's places: the floor taken 1 m under each.
        float low = 0.f;
        bool any = false;
        game::ForEachElement([&](const game::Element& e) {
            if (e.behaviour == game::kBehaviourSavepoint || e.behaviour == game::kBehaviourExit || e.behaviour == 6) {
                low = any ? std::min(low, e.pos.y - 1.f) : e.pos.y - 1.f;
                any = true;
            }
            return true;
        });
        g_routeKnown = any;
        g_routeLow = low;
        Log("level %d-%d: %s; the route's lowest place %.1f m, no bases", l ? l->episode : 0, l ? l->level : 0,
            !l ? "no plan" : !l->ok ? l->why.c_str() : "its file is not the level being played", double(low));
    }
    (void)w;
    ++g_planVersion;
}

uint64_t g_hideKey = ~0ull;
void Hiding(const Wish& w) {
    const bool on = w.strays && g_plan;
    const uint64_t key = g_planVersion * 2 + (on ? 1 : 0);
    if (key == g_hideKey) return;
    g_hideKey = key;
    g_hideOn = on;
    g_hide.clear();
    if (on) for (const plan::Prop& p : g_plan->plan.props) if (p.floating && p.stray) g_hide.push_back(p.pos);
    g_hideSaid = false;
    g_hiddenDraws = g_hiddenInstances = 0;
}

void PlanFrame(const Wish& w) {
    int episode = 0, levelNo = 0;
    void* world = game::World();
    if (!game::SessionLevel(episode, levelNo) || !world) return;
    if (world != g_planWorld || episode != g_planEpisode || levelNo != g_planLevel) {
        g_planWorld = world;
        g_planEpisode = episode;
        g_planLevel = levelNo;
        g_plan.reset();
        g_hide.clear();
        ForgetProps();
        g_hideOn = false;
        g_routeKnown = false;
        ++g_planVersion;
        if (!g_planWaiting) {
            g_loading = std::async(std::launch::async, LoadPlan, episode, levelNo);
            g_planWaiting = true;
        }
    }
    if (g_planWaiting && g_loading.valid() && g_loading.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        g_planWaiting = false;
        std::shared_ptr<Loaded> l = g_loading.get();
        if (l && (l->episode != g_planEpisode || l->level != g_planLevel)) {   // a level that was left while it was read
            g_loading = std::async(std::launch::async, LoadPlan, g_planEpisode, g_planLevel);
            g_planWaiting = true;
        } else {
            UsePlan(std::move(l), w);
        }
    }
    // Where Santa stands, lower than the plan knew (a pit's floor, a lower path): the mist goes down with him.
    if (g_routeKnown) {
        uint8_t* p = game::Player();
        float y = 0.f, air = 1.f;
        if (p && game::ReadF(p + game::kPlayerPos + 4, y) && game::ReadF(p + game::kPlayerAirTime, air) && air == 0.f && y < g_routeLow - 0.5f && y > g_routeLow - 60.f) {
            g_routeLow = y;
            Log("Santa stands at %.1f m, under the route: the mist goes lower", double(y));
        }
    }
    Hiding(w);
}

} // namespace

void Install() {
    if (!game::Ready()) return;
    g_apply = game::Rva<std::remove_pointer_t<ApplyFn>>(kRvaApply);
    const bool a = game::PatchCall(kRvaApplyCallA, kRvaApply, reinterpret_cast<void*>(&HookApply));
    const bool b = game::PatchCall(kRvaApplyCallB, kRvaApply, reinterpret_cast<void*>(&HookApply));
    if (a && b) Log("the level's fog and sky settings are met where the game applies them");
    else diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "backdrop", "the game applies its fog elsewhere than expected: no mist");
}

void GameFrame() {
    auto* world = static_cast<uint8_t*>(game::World());
    if (!world || !game::InLevel()) return;
    const Wish w = Wanted();
    Snow(world, w.sky && !w.night);   // v90: Long Night's high camera would lift the snow above Santa's floor: its own layers stay
    if (w.mist || w.bases || w.strays || w.valley) PlanFrame(w);
    // A setting changed in the middle of a level (or the mode was left), or the route's height became known: the game
    // is asked to apply its settings again.
    if (g_apply && g_env && Prepare(world + kWorldSettings)) g_apply(g_env, world + kWorldSettings);
}

void OnVertexShader(const DWORD* code, IDirect3DVertexShader9* made) {
    if (!code || !made) return;
    const size_t n = shader_ahead::CodeLength(code, 64 * 1024);
    if (!n) return;
    switch (shaders::Kind(code, n)) {
    case shaders::What::Sky: g_skyShaders.insert(made); break;
    case shaders::What::Level: g_levelShaders.insert(made); break;
    case shaders::What::LevelInstanced: g_levelShaders.insert(made); g_instancedShaders.insert(made); break;
    case shaders::What::Screen: g_screenShaders.insert(made); break;
    default: break;
    }
}

bool PatchPixel(const DWORD* code, std::vector<DWORD>& out) {
    if (!code) return false;
    const size_t n = shader_ahead::CodeLength(code, 64 * 1024);
    std::vector<uint32_t> patched;
    if (!n || !shaders::PatchLightmapFloor(reinterpret_cast<const uint32_t*>(code), n, patched)) return false;
    out.assign(patched.begin(), patched.end());
    static int said = 0;
    if (said++ < 12) Log("a lit pixel program takes the light floor (c223), %zu words", n);
    return true;
}

void OnSetVertexShader(IDirect3DVertexShader9* shader) {
    if (shader == g_shader) return;
    g_shader = shader;
    g_isSky = shader && g_skyShaders.count(shader);
    g_isLevel = shader && !g_isSky && g_levelShaders.count(shader);
    g_isInstanced = g_isLevel && g_instancedShaders.count(shader);
    g_isScreen = !shader || g_screenShaders.count(shader);   // none: the fixed pipeline, the interface
}

void OnVertexConstants(UINT start, const float* data, UINT count) {
    if (!data || start >= 256) return;
    count = std::min<UINT>(count, 256 - start);
    memcpy(g_vc[start], data, count * 16);
    if (count && start + count > 11) g_rowsTop = std::max<UINT>(g_rowsTop, start + count - 1);   // v89: the instance rows of the next draw
}

void OnRenderState(D3DRENDERSTATETYPE state, DWORD value) {
    if (state == D3DRS_CULLMODE) g_cull = value;
}

bool DrawSky(IDirect3DDevice9* dev) {
    if (!g_isSky) return false;
    const int day = DayKind();
    if (!(day ? game::LevelShown() : game::InLevel())) return false;   // a day stays one behind the window after the level
    if (!(day || Wanted().sky) || !Make(dev)) return false;
    // A day has its haze below also without the mist: the fog's own colour.
    const D3DCOLOR haze = !day || g_mistColour ? g_mistColour
                        : D3DCOLOR_ARGB(255, mist::Byte(g_fogNow.colour[0]), mist::Byte(g_fogNow.colour[1]), mist::Byte(g_fogNow.colour[2]));
    if ((g_painted != haze || g_paintedDay != day) && !Paint(haze, day)) return false;
    IDirect3DVertexShader9* vs = nullptr;
    IDirect3DPixelShader9* ps = nullptr;
    IDirect3DVertexDeclaration9* layout = nullptr;
    IDirect3DVertexBuffer9* stream = nullptr;
    IDirect3DIndexBuffer9* order = nullptr;
    UINT offset = 0, stride = 0;
    dev->GetVertexShader(&vs);
    dev->GetPixelShader(&ps);
    dev->GetVertexDeclaration(&layout);
    dev->GetStreamSource(0, &stream, &offset, &stride);
    dev->GetIndices(&order);

    dev->SetVertexShader(g_skyVertex);
    dev->SetPixelShader(g_skyPixel);
    dev->SetVertexDeclaration(g_layout);
    dev->SetStreamSource(0, g_corners, 0, sizeof(Corner));
    dev->SetIndices(g_order);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    const HRESULT hr = dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, kCorners, 0, kTriangles);
    dev->SetRenderState(D3DRS_CULLMODE, g_cull);
    dev->SetIndices(order);
    dev->SetStreamSource(0, stream, offset, stride);
    dev->SetVertexDeclaration(layout);
    dev->SetPixelShader(ps);
    dev->SetVertexShader(vs);
    if (vs) vs->Release();
    if (ps) ps->Release();
    if (layout) layout->Release();
    if (stream) stream->Release();
    if (order) order->Release();
    if (!g_skySaid) {
        g_skySaid = true;
        Log("the whole sky is drawn in place of the game's ring%s", FAILED(hr) ? " (the device refused the draw)" : "");
    }
    return true;
}

void FinishWorld(IDirect3DDevice9* dev) {
    if (!g_levelDrawn || g_sceneryDone) return;
    g_sceneryDone = true;
    if (game::InLevel()) DrawScenery(dev);
}

void BeforeTargetChange(IDirect3DDevice9* dev, IDirect3DSurface9* next, bool depth) {
    if (next != (depth ? g_levelDepth : g_levelTarget)) FinishWorld(dev);
}

void BeforeCopy(IDirect3DDevice9* dev, IDirect3DSurface9* source) {
    if (source == g_levelTarget) FinishWorld(dev);
}

void BeforeAnyDraw(IDirect3DDevice9* dev) {
    if (g_isScreen) FinishWorld(dev);
}

void NoteDraw(D3DPRIMITIVETYPE type, INT base, UINT minIndex, UINT vertices, UINT startIndex, UINT primitives) {
    g_note = { type, base, minIndex, vertices, startIndex, primitives };
}

bool SkipDraw() {
    if (!g_isLevel || g_isInstanced || !g_hideOn || g_hide.empty()) return false;
    if (!Hidden(g_vc[0][3], g_vc[1][3], g_vc[2][3])) return false;
    ++g_hiddenDraws;
    return true;
}

bool BeforeDraw(IDirect3DDevice9* dev) {
    if (!g_isLevel) return false;
    // v89: the light floor first: outside a level it goes back to 0, or the menu's level kept Blizzard's dark corners.
    const bool inLevel = game::InLevel();
    const Wish w = inLevel ? Wanted() : Wish{};
    if (w.light != g_floorSet) {
        const float f[4] = { w.light, 0.f, 0.f, 0.f };
        dev->SetPixelShaderConstantF(shaders::kFloorRegister, f, 1);
        g_floorSet = w.light;
    }
    if (!inLevel) return false;
    if (g_dumpPicture && g_picture == g_dumpPicture && g_plan && g_dumpLines < 900) {
        const auto nearest = [](float x, float y, float z, float& d) {
            d = 1e9f;
            size_t best = SIZE_MAX;
            const auto& props = g_plan->plan.props;
            for (size_t i = 0; i < props.size(); ++i) {
                const float e = std::sqrt((props[i].pos.x - x) * (props[i].pos.x - x) + (props[i].pos.y - y) * (props[i].pos.y - y) + (props[i].pos.z - z) * (props[i].pos.z - z));
                if (e < d) { d = e; best = i; }
            }
            return best < g_plan->names.size() ? g_plan->names[best].c_str() : "-";
        };
        float d = 0.f;
        const char* n = nearest(g_vc[0][3], g_vc[1][3], g_vc[2][3], d);
        ++g_dumpLines;
        Log("draw%s v%u p%u base %d min %u start %u; c0 %.3f %.3f %.3f %.2f c1 %.3f %.3f %.3f %.2f c2 %.3f %.3f %.3f %.2f; nearest prop %s %.2f m; rows to c%u",
            g_isInstanced ? " (instanced)" : "", g_note.vertices, g_note.primitives, g_note.base, g_note.minIndex, g_note.start,
            double(g_vc[0][0]), double(g_vc[0][1]), double(g_vc[0][2]), double(g_vc[0][3]), double(g_vc[1][0]), double(g_vc[1][1]), double(g_vc[1][2]), double(g_vc[1][3]),
            double(g_vc[2][0]), double(g_vc[2][1]), double(g_vc[2][2]), double(g_vc[2][3]), n, double(d), g_rowsTop);
        if (g_isInstanced)
            for (UINT r = 11, k = 0; r + 2 <= g_rowsTop && r + 2 < 256 && k < 8; r += 3, ++k) {
                n = nearest(g_vc[r][3], g_vc[r + 1][3], g_vc[r + 2][3], d);
                ++g_dumpLines;
                Log("  instance %u: %.3f %.3f %.3f %.2f | %.3f %.3f %.3f %.2f | %.3f %.3f %.3f %.2f; nearest prop %s %.2f m", k,
                    double(g_vc[r][0]), double(g_vc[r][1]), double(g_vc[r][2]), double(g_vc[r][3]), double(g_vc[r + 1][0]), double(g_vc[r + 1][1]), double(g_vc[r + 1][2]),
                    double(g_vc[r + 1][3]), double(g_vc[r + 2][0]), double(g_vc[r + 2][1]), double(g_vc[r + 2][2]), double(g_vc[r + 2][3]), n, double(d));
            }
    }
    // v94: a trunk piece or a fir: kept to be drawn again (the first of each in the level), and when trunks are drawn.
    if (!g_isInstanced && (!g_sourceAt.empty() || !g_stackAt.empty())) {
        const uint64_t at = PlaceKey(g_vc[0][3], g_vc[1][3], g_vc[2][3]);
        const auto source = g_sourceAt.find(at);
        if (source != g_sourceAt.end()) Keep(dev, source->second);
        const auto stack = g_stackAt.find(at);
        if (stack != g_stackAt.end()) {
            g_stackReach = std::max(g_stackReach, std::hypot(g_vc[0][3] - g_vc[7][0], g_vc[2][3] - g_vc[7][2]));
            for (uint32_t i : stack->second) if (i < g_stackSeen.size()) g_stackSeen[i] = g_picture;
        }
    }
    // v89: which props this is (their bases are drawn with them).
    if (!g_propAt.empty()) {
        if (!g_isInstanced) PropDrawnAt(g_vc[0][3], g_vc[1][3], g_vc[2][3], 1);
        else for (UINT r = 11; r + 2 <= g_rowsTop && r + 2 < 256; r += 3) PropDrawnAt(g_vc[r][3], g_vc[r + 1][3], g_vc[r + 2][3], 2);
    }
    g_rowsTop = 0;
    // What the scenery needs from the level's own draws: its camera and fog, its picture and depth.
    if (!g_isInstanced) {
        memcpy(g_camera.rows, g_vc[3], sizeof g_camera.rows);
        g_camera.have = true;
        if (!g_levelDrawn) {
            ForgetTargets();
            dev->GetRenderTarget(0, &g_levelTarget);
            dev->GetDepthStencilSurface(&g_levelDepth);
            dev->GetViewport(&g_levelViewport);
        }
        g_levelDrawn = true;
    }
    bool after = false;
    if (g_isInstanced && g_hideOn && !g_hide.empty()) {
        g_zeroed.clear();
        for (int i = 0; 13 + 3 * i < 256; ++i) {
            const int r = 11 + 3 * i;
            if (!Hidden(g_vc[r][3], g_vc[r + 1][3], g_vc[r + 2][3])) continue;
            static const float zero[12] = {};
            dev->SetVertexShaderConstantF(UINT(r), zero, 3);
            g_zeroed.push_back(r);
        }
        if (!g_zeroed.empty()) { after = true; g_hiddenInstances += int(g_zeroed.size()); }
    }
    if (g_cull != D3DCULL_NONE && w.solid) {
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        after = true;
        if (!g_solidSaid) {
            g_solidSaid = true;
            Log("the level's lit pieces are drawn from both sides (undersides)");
        }
    }
    return after;
}
void AfterDraw(IDirect3DDevice9* dev) {
    dev->SetRenderState(D3DRS_CULLMODE, g_cull);
    for (int r : g_zeroed) dev->SetVertexShaderConstantF(UINT(r), g_vc[r], 3);
    g_zeroed.clear();
}

void OnPresent() {
    g_levelDrawn = g_sceneryDone = false;
    g_camera.have = false;
    ForgetTargets();
    // v89: after ten seconds of a level, how many props' draws were found (the rest keep their bases always).
    if (g_seenSaidAt && g_picture - g_seenSaidAt > 600 && g_plan) {
        g_seenSaidAt = 0;
        if (DrawLog()) { g_dumpPicture = g_picture + 1; g_dumpLines = 0; Log("the lit draws of the next picture:"); }
        int floating = 0;
        for (const plan::Prop& p : g_plan->plan.props) floating += p.floating ? 1 : 0;
        Log("props whose draw was found: %d alone and %d in batches, of %zu (%d floating); bases follow those, the others keep theirs",
            g_seenSingles, g_seenBatched, g_plan->plan.props.size(), floating);
        if (PropLog() && !g_plan->names.empty()) {
            static const char* const kBase[] = { "none", "foundation", "pillar", "stem", "island", "trunk", "column" };
            const auto& props = g_plan->plan.props;
            for (size_t i = 0; i < props.size() && i < g_plan->names.size(); ++i) {
                const plan::Prop& p = props[i];
                const int b = i < g_baseKinds.size() ? int(g_baseKinds[i]) : 0;
                Log("prop %zu %s at %.2f %.2f %.2f: feet %.1f, ground %.1f, %s%s%s, base %s, draw %s, last drawn %u pictures ago", i, g_plan->names[i].c_str(),
                    double(p.pos.x), double(p.pos.y), double(p.pos.z), double(p.box.y0), double(i < g_propGround.size() ? g_propGround[i] : -1e9f),
                    p.floating ? "floating" : "held", p.piece ? ", a piece of the level" : "", p.stray ? ", far" : "", kBase[b],
                    g_propFound[i] == 1 ? "found alone" : g_propFound[i] == 2 ? "found in a batch" : "never found", g_propFound[i] ? g_picture - g_propSeen[i] : 0u);
            }
        }
    }
    ++g_picture;
    if (g_hideOn && !g_hideSaid && (g_hiddenDraws || g_hiddenInstances)) {
        g_hideSaid = true;
        Log("far floating props hidden: %d draws and %d of their instances in the first picture", g_hiddenDraws, g_hiddenInstances);
    }
    g_hiddenDraws = g_hiddenInstances = 0;
}

void OnReset() {
    ForgetTargets();
    g_levelDrawn = g_sceneryDone = false;
    g_floorSet = -1.f;
    DropScene();   // the state block may not outlive a reset; the rest is made again with it
    DropTemplates();   // v94: nor the kept draws (they hold the game's buffers); kept again at their next draw
}

void OnDeviceGone() {
    DropSky();
    DropScene();
    DropTemplates();
    ForgetTargets();
    g_skyShaders.clear();
    g_levelShaders.clear();
    g_instancedShaders.clear();
    g_screenShaders.clear();
    g_shader = nullptr;
    g_isSky = g_isLevel = g_isInstanced = g_isScreen = false;
    g_cull = D3DCULL_CCW;
    g_floorSet = -1.f;
}

} // namespace scit::rendering::backdrop
