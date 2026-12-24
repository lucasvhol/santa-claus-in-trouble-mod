#include "game/game_api.hpp"
#include "random/own_pieces.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>

#include <cstring>

namespace scit::game {
namespace {
uintptr_t g_base = 0;
bool g_ready = false;
void* volatile g_desk = nullptr;
void* volatile g_world = nullptr;
} // namespace

bool g_callsReady = false;

struct Sig { uint32_t rva; uint8_t len; uint8_t bytes[10]; };
// First bytes of every function the mod calls (bytes the loader relocates are left out via len).
const Sig kSigs[] = {
    { kRvaSetVelocity, 10, { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0x89, 0x4D, 0xFC, 0x8B } },
    { kRvaPlaySound,   10, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8, 0x83, 0xEC, 0x14, 0xA1 } },
    { kRvaStrCtor,     10, { 0x55, 0x8B, 0xEC, 0x8B, 0x55, 0x08, 0x8B, 0xC2, 0x56, 0x8B } },
    { kRvaStrDtor,      6, { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68 } },
    { kRvaHitTest,     10, { 0x55, 0x8B, 0xEC, 0x8B, 0x55, 0x08, 0x33, 0xC0, 0x56, 0x8B } },
    { kRvaSpawnTypeFx, 10, { 0x55, 0x8B, 0xEC, 0x51, 0x53, 0x57, 0x8B, 0xF9, 0x8B, 0x87 } },
    { kRvaSetMoveTarget, 10, { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x20, 0x89, 0x4D, 0xFC, 0x8B } },
    { kRvaSpawnFxById, 10, { 0x55, 0x8B, 0xEC, 0x56, 0x57, 0x6A, 0x00, 0xFF, 0x75, 0x08 } },
    { kRvaAddPresent,  10, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0xFF, 0x44, 0x81, 0x3C } },
    { kRvaHudEvent,    10, { 0x55, 0x8B, 0xEC, 0x8B, 0x41, 0x08, 0x83, 0x78, 0x08, 0x00 } },
};

bool Init(uintptr_t module_base, bool known_build) {
    g_base = module_base;
    g_ready = known_build && module_base != 0;
    g_callsReady = g_ready;
    if (g_ready) {
        for (const Sig& s : kSigs) {
            if (memcmp(reinterpret_cast<const void*>(g_base + s.rva), s.bytes, s.len) != 0) { g_callsReady = false; break; }
        }
    }
    return g_ready;
}
bool CallsReady() { return g_callsReady; }
bool Ready() { return g_ready; }
uintptr_t Base() { return g_base; }

bool IsCreatureType(const uint8_t* type) {
    uint32_t f = 0, id = 0;
    return ReadU32(type + kTypeFlags, f) && (f & (1u << 28)) && ReadU32(type + kTypeId, id) && !random::own::IsThing(id);
}
bool ReadPtr(const void* p, void*& out) {
    __try { out = *static_cast<void* const*>(p); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { out = nullptr; return false; }
}
bool ReadF(const void* p, float& out) {
    __try { out = *static_cast<const float*>(p); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ReadU32(const void* p, uint32_t& out) {
    __try { out = *static_cast<const uint32_t*>(p); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ReadI32(const void* p, int32_t& out) {
    __try { out = *static_cast<const int32_t*>(p); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool WriteF(void* p, float v) {
    __try { *static_cast<float*>(p) = v; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool WriteU32(void* p, uint32_t v) {
    __try { *static_cast<uint32_t*>(p) = v; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool WriteI32(void* p, int32_t v) {
    __try { *static_cast<int32_t*>(p) = v; return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool PatchPointer(void** slot, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_EXECUTE_READWRITE, &old)) return false;
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), slot, sizeof(void*));
    return true;
}

bool PatchCall(uint32_t callRva, uint32_t targetRva, void* thunk) {
    uint8_t* call = Rva<uint8_t>(callRva);
    int32_t rel = 0;
    memcpy(&rel, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + rel != Rva<uint8_t>(targetRva)) return false;
    const int32_t newRel = int32_t(static_cast<uint8_t*>(thunk) - (call + 5));
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(call + 1, &newRel, 4);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
}

void SetDesk(void* desk) { g_desk = desk; }
// v37: the desktop's own update, every frame and from the first one. Until now the mod met the desktop only at the first
// click in a menu, so nothing of it showed on the title screen before. Plain jump: its arguments come in xmm1 too.
static void* g_realDeskUpdate = nullptr;
// Its start puts the desktop back to what the game is doing (0x42D82F), and right after it the game looks whether a command has changed that
// (0x422CB8). So a command that starts a level counts only while the update runs, or just behind it: from anywhere else the next update undoes
// it, and the title screen comes back. What the mod starts of its own accord therefore waits for DeskUpdated.
static void* g_deskBack = nullptr;
static bool g_deskWatched = false, g_inDeskUpdate = false;
static uint8_t* g_game = nullptr;   // v120: Game::Update holds it in ebx when it calls the desktop's (0x422C7A)
static void (*g_afterDesk)() = nullptr;
static void __cdecl DeskUpdated() {
    if (g_afterDesk) g_afterDesk();
    g_inDeskUpdate = false;
}
static __declspec(naked) void DeskAfterThunk() {
    __asm {
        pushad
        call DeskUpdated
        popad
        jmp dword ptr [g_deskBack]
    }
}
static __declspec(naked) void DeskUpdateThunk() {
    __asm {
        mov dword ptr [g_desk], ecx
        mov dword ptr [g_game], ebx
        mov byte ptr [g_inDeskUpdate], 1
        mov eax, dword ptr [esp]
        mov dword ptr [g_deskBack], eax
        mov dword ptr [esp], offset DeskAfterThunk
        jmp dword ptr [g_realDeskUpdate]
    }
}
bool CommandsCount() { return g_inDeskUpdate || !g_deskWatched; }
void AfterDeskUpdate(void (*f)()) { g_afterDesk = f; }
// v120: a level is started by a change of what the game does (1 main menu, 2 plays, 3 level finished, 4 game over, 5 credits): asked for from
// within a level, "plays" is no change and nothing happens (0x422536, 0x42DDDE). So for that moment the level counts as finished, as it does
// before the next one; the loader (0x422840) then finds the same name and puts the level back as it was (0x453410), as after a game over.
bool LevelOver() {
    uint32_t game = 0, desk = 0;
    if (!g_game || !g_desk || !CommandsCount() || !ReadU32(g_game + 0x230, game) || !ReadU32(static_cast<uint8_t*>(g_desk) + 0x29C, desk) || game != 2 || desk != 2) return false;
    return WriteU32(g_game + 0x230, 3) && WriteU32(static_cast<uint8_t*>(g_desk) + 0x29C, 3);
}
bool WatchDesk() {
    g_realDeskUpdate = Rva<void>(kRvaDeskUpdate);
    return g_deskWatched = PatchCall(kRvaDeskUpdateCall, kRvaDeskUpdate, reinterpret_cast<void*>(&DeskUpdateThunk));
}
void* Desk() { return g_desk; }
float HudScale(float backbufferHeight) {
    auto* desk = static_cast<uint8_t*>(Desk());
    if (!desk) return 1.f;
    short r[4] = {};   // left, top, right, bottom
    __try { memcpy(r, desk + 0x0C, sizeof r); } __except (EXCEPTION_EXECUTE_HANDLER) { return 1.f; }
    const int h = r[3] - r[1];
    const float k = h > 0 ? backbufferHeight / float(h) : 1.f;
    static int logged = 0;
    if (h != logged) {
        logged = h;
        scit::diagnostics::Logger::Instance().Log(scit::diagnostics::LogLevel::Info, "hud", "interface %d x %d on a picture %.0f high: scale %.2f", int(r[2] - r[0]), h, double(backbufferHeight), double(k));
    }
    return k > 0.25f && k < 4.f ? k : 1.f;
}
void SetWorld(void* world) { g_world = world; }
void* World() { return g_world; }

uint8_t* Session() {
    auto* desk = static_cast<uint8_t*>(Desk());
    void *app = nullptr, *sess = nullptr;
    if (!g_ready || !desk) return nullptr;
    if (!ReadPtr(desk + kDeskApp, app) || !app) return nullptr;
    if (!ReadPtr(static_cast<uint8_t*>(app) + 0x20, sess)) return nullptr;
    return static_cast<uint8_t*>(sess);
}

uint8_t* Player() {
    auto* w = static_cast<uint8_t*>(World());
    void* p = nullptr;
    if (!g_ready || !w) return nullptr;
    ReadPtr(w + kWorldPlayer, p);
    return static_cast<uint8_t*>(p);
}

uint8_t* CharSettings() {
    uint8_t* pl = Player();
    void *g = nullptr, *s = nullptr;
    if (pl && ReadPtr(pl + kPlayerGame, g) && g) ReadPtr(static_cast<uint8_t*>(g) + kGameSettings, s);
    return static_cast<uint8_t*>(s);
}

void* Level() {
    auto* w = static_cast<uint8_t*>(World());
    void* l = nullptr;
    if (!g_ready || !w) return nullptr;
    ReadPtr(w + kWorldLevel, l);
    return l;
}

bool InLevel() {
    auto* desk = static_cast<uint8_t*>(Desk());
    uint32_t mode = 0;
    return g_ready && desk && ReadU32(desk + kDeskMode, mode) && mode == 2 && Player();
}

bool LevelShown() {
    static bool shown = false;
    if (InLevel()) return shown = true;
    auto* desk = static_cast<uint8_t*>(Desk());
    uint32_t mode = 0, sub = 6;
    if (shown && desk && ReadU32(desk + kDeskMode, mode) && mode == 1) {
        ReadU32(desk + kDeskSubScreen, sub);
        if (sub != 6 || WindowVisible(kDeskMainMenu)) shown = false;
    }
    return shown;
}

bool WindowVisible(uint32_t desk_offset) {
    auto* desk = static_cast<uint8_t*>(Desk());
    void* win = nullptr;
    uint32_t flags = 0;
    if (!desk || !ReadPtr(desk + desk_offset, win) || !win) return false;
    if (!ReadU32(static_cast<uint8_t*>(win) + 4, flags)) return false;
    return (flags & 1) == 0;   // bit 0 = hidden
}

bool PauseWindow() { return WindowVisible(kDeskPauseMenu) || WindowVisible(kDeskGameOver); }
static bool g_held = false;
void SetHeld(bool held) { g_held = held; }
bool Held() { return g_held; }
bool Paused() { return g_held || PauseWindow(); }

// v122: the same level begun again keeps its place in memory and its number, so nothing in the mod noticed: its level time, the checkpoints to
// travel to and the co-op's elements went on from the run before. The game puts a level back in two places (the third call is the loader's).
static uint32_t g_levelRuns = 0;
static void* g_realPutBack = nullptr;
static void __fastcall HookPutBack(void* level) {
    reinterpret_cast<void(__fastcall*)(void*)>(g_realPutBack)(level);
    ++g_levelRuns;
}
bool WatchLevels() {
    constexpr uint32_t kRvaPutBack = 0x53410, kRvaAfterGameOver = 0x2257F, kRvaSameLevel = 0x2289F;
    g_realPutBack = Rva<void>(kRvaPutBack);
    const bool over = PatchCall(kRvaAfterGameOver, kRvaPutBack, reinterpret_cast<void*>(&HookPutBack));
    return PatchCall(kRvaSameLevel, kRvaPutBack, reinterpret_cast<void*>(&HookPutBack)) && over;
}
uint32_t LevelRuns() { return g_levelRuns; }

static bool g_classicLevels = false;
void CountClassicLevels(bool on) { g_classicLevels = on; }
bool SessionLevel(int& episode, int& level) {
    uint8_t* s = Session();
    uint32_t v = 0;
    if (!s || !ReadU32(s + kSessLevel, v)) return false;
    episode = static_cast<int>(v & 0xFFFF);
    level = static_cast<int>(v >> 16);
    if (episode == 0) return g_classicLevels && level >= 1 && level <= 10;
    return episode >= 1 && episode <= 8 && level >= 1 && level <= 8;
}

bool CountPresents(int& total, int& collected) {
    total = collected = 0;
    void* lvl = Level();
    void *list = nullptr, *el = nullptr;
    if (!lvl || !ReadPtr(static_cast<uint8_t*>(lvl) + kLevelElements, list) || !list) return false;
    if (!ReadPtr(static_cast<uint8_t*>(list) + 4, el)) return false;
    for (int guard = 0; el && guard < 20000; ++guard) {
        auto* p = static_cast<uint8_t*>(el);
        void *type = nullptr, *next = nullptr;
        uint32_t beh = 0, flags = 0;
        if (!ReadPtr(p + kElemNext, next)) break;
        if (ReadPtr(p + kElemType, type) && type && ReadU32(static_cast<uint8_t*>(type) + kTypeBehaviour, beh) &&
            beh == kBehaviourPresent && ReadU32(p + kElemFlags, flags) && !(flags & 2)) {
            ++total;
            if (flags & 1) ++collected;
        }
        el = next;
    }
    return total > 0;
}

// ---- game calls --------------------------------------------------------------------------------------
namespace {
struct alignas(8) GameString { uint8_t storage[32]; };   // MSVC x86 std::string (24 bytes) with room
using SetVelocityFn = void(__fastcall*)(void* nx, void* edx, const Vec3* v, int flag);
using PlaySoundFn = void(__fastcall*)(void* mgr, void* edx, GameString* name, const Vec3* pos, int a, float vol);
using StrCtorFn = void(__fastcall*)(GameString* s, void* edx, const char* text);
using StrDtorFn = void(__fastcall*)(GameString* s, void* edx);
using SpawnTypeFxFn = void(__fastcall*)(void* fxList, void* edx, void* fxMgr, int one, const float* xform, float scale);

void* GameObj() {
    uint8_t* pl = Player();
    void* g = nullptr;
    if (pl) ReadPtr(pl + kPlayerGame, g);
    return g;
}
} // namespace

uint8_t* NX() {
    uint8_t* pl = Player();
    void* nx = nullptr;
    if (pl) ReadPtr(pl + kPlayerNX, nx);
    return static_cast<uint8_t*>(nx);
}
void* SantaController() {
    uint8_t* nx = NX();
    void* c = nullptr;
    if (nx) ReadPtr(nx + kNXController, c);
    return c;
}
bool GetPos(Vec3& p) {
    uint8_t* pl = Player();
    return pl && ReadF(pl + kPlayerPos, p.x) && ReadF(pl + kPlayerPos + 4, p.y) && ReadF(pl + kPlayerPos + 8, p.z);
}
bool GetVelocity(Vec3& v) {
    uint8_t* nx = NX();
    return nx && ReadF(nx + kNXVelocity, v.x) && ReadF(nx + kNXVelocity + 4, v.y) && ReadF(nx + kNXVelocity + 8, v.z);
}
static bool CallSetVelocity(uint8_t* nx, const Vec3* v) {
    __try { reinterpret_cast<SetVelocityFn>(g_base + kRvaSetVelocity)(nx, nullptr, v, 0); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SetVelocity(const Vec3& v) {
    uint8_t* nx = NX();
    return g_callsReady && nx && CallSetVelocity(nx, &v);
}
float MoveSpeed() {
    float v = 0.f;
    uint8_t* s = CharSettings();
    return s && ReadF(s + kSetMoveSpeed, v) && v > 0.1f && v < 50.f ? v : 6.f;
}
float JumpForce() {
    float v = 0.f;
    uint8_t* s = CharSettings();
    return s && ReadF(s + kSetJumpForce, v) && v > 0.1f && v < 50.f ? v : 6.3f;
}

static bool CallPlaySound(void* mgr, const char* name, const Vec3* pos, float vol) {
    GameString s{};
    __try {
        reinterpret_cast<StrCtorFn>(g_base + kRvaStrCtor)(&s, nullptr, name);
        reinterpret_cast<PlaySoundFn>(g_base + kRvaPlaySound)(mgr, nullptr, &s, pos, -1, vol);
        reinterpret_cast<StrDtorFn>(g_base + kRvaStrDtor)(&s, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool PlaySound(const char* name, const Vec3* pos, float volume) {
    void* g = GameObj();
    void* mgr = nullptr;
    if (!g_callsReady || !name || !*name || !g || !ReadPtr(static_cast<uint8_t*>(g) + kGameSoundMgr, mgr) || !mgr) return false;
    return CallPlaySound(mgr, name, pos, volume);
}

// The yetis' throw (0x4339D5): a free place in the level's element array (0xBC bytes each from +0x13BC), the element's
// constructor 0x42E620 (index, type, world, position, rotation), then the end of the list at +0x1CC3BC.
namespace {
using ElemCtorFn = void(__fastcall*)(void* elem, void* edx, int index, void* type, void* world, const Vec3* pos, uint32_t rotation);
constexpr uint32_t kRvaElemCtor = 0x2E620, kLevelTypes = 0x13A8, kLevelArray = 0x13BC, kLevelCount = 0x1CC37C, kLevelFree = 0x1CC380;
constexpr uint8_t kElemCtorSig[6] = { 0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68 };
bool g_throwBroken = false;
uint8_t* SnowballType(uint8_t* lvl) {
    static uint8_t* type = nullptr;
    static void* of = nullptr;
    void *first = nullptr, *last = nullptr;
    if (!ReadPtr(lvl + kLevelTypes, first) || !ReadPtr(lvl + kLevelTypes + 4, last) || !first || last <= first) return nullptr;
    if (type && of == first) return type;
    const auto** a = static_cast<const uint8_t**>(first);
    const size_t n = std::min<size_t>(size_t(static_cast<const uint8_t**>(last) - a), 4096);
    for (size_t i = 0; i < n; ++i) {
        void* t = nullptr;
        uint32_t id = 1, beh = 0;
        if (!ReadPtr(a + i, t) || !t) continue;
        if (ReadU32(static_cast<uint8_t*>(t) + kTypeId, id) && id == 0 && ReadU32(static_cast<uint8_t*>(t) + kTypeBehaviour, beh) && beh == kBehaviourBullet) {
            type = static_cast<uint8_t*>(t);
            of = first;
            return type;
        }
    }
    return nullptr;
}
uint8_t* CallThrow(uint8_t* lvl, uint8_t* type, const Vec3& from, const Vec3& at, float speed) {
    __try {
        auto& count = *reinterpret_cast<int*>(lvl + kLevelCount);
        auto** free = reinterpret_cast<int**>(lvl + kLevelFree);   // begin, end of the free places
        int index = -1;
        if (free[0] != free[1]) index = *--free[1];
        if (index < 0) {
            if (count < 0 || count > 9000) return nullptr;         // the array holds 10000
            index = count++;
        }
        uint8_t* e = lvl + kLevelArray + size_t(index) * 0xBC;
        reinterpret_cast<ElemCtorFn>(g_base + kRvaElemCtor)(e, nullptr, index, type, *reinterpret_cast<void**>(lvl), &from, 0);
        *reinterpret_cast<void**>(e + kElemNext) = nullptr;
        auto* p = *reinterpret_cast<uint8_t**>(lvl + kLevelElements) + 4;
        while (*reinterpret_cast<uint8_t**>(p)) p = *reinterpret_cast<uint8_t**>(p) + kElemNext;
        *reinterpret_cast<uint8_t**>(p) = e;
        // Far along the line, as the game does it, so it flies on past him.
        const float dx = at.x - from.x, dy = at.y - from.y, dz = at.z - from.z, l = std::max(0.01f, std::sqrt(dx * dx + dy * dy + dz * dz));
        *reinterpret_cast<Vec3*>(e + kElemTarget) = { from.x + dx / l * 100.f, from.y + dy / l * 100.f, from.z + dz / l * 100.f };
        *reinterpret_cast<float*>(e + kElemSpeed) = speed;
        return e;
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_throwBroken = true; return nullptr; }
}
} // namespace
bool CanThrowSnowball() { return g_callsReady && !g_throwBroken && memcmp(Rva<uint8_t>(kRvaElemCtor), kElemCtorSig, sizeof kElemCtorSig) == 0; }
uint8_t* ThrowSnowball(const Vec3& from, const Vec3& at, float speed) {
    auto* lvl = static_cast<uint8_t*>(Level());
    uint8_t* type = lvl && CanThrowSnowball() ? SnowballType(lvl) : nullptr;
    return type ? CallThrow(lvl, type, from, at, speed) : nullptr;
}

// 0x436C70: thiscall on the animated object (clip, loop, rate), the blend time in xmm3 (the compiler's own way), ret 12.
static bool CallSetClip(void* object, uint32_t clip, float blend) {
    void* fn = Rva<void>(0x36C70);
    __try {
        __asm {
            movss xmm3, blend
            push 0x3F800000
            push 1
            push clip
            mov ecx, object
            call fn
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SetClip(uint8_t* elem, uint32_t clip, float blend) {
    static constexpr uint8_t kSig[12] = { 0x55, 0x8B, 0xEC, 0x51, 0x53, 0x56, 0x57, 0x8B, 0xF9, 0x8B, 0x9F, 0xB0 };
    static const bool known = g_callsReady && memcmp(Rva<uint8_t>(0x36C70), kSig, sizeof kSig) == 0;
    void* object = nullptr;
    uint32_t now = 0;
    if (!known || !elem || !ReadPtr(elem + kElemObject, object) || !object || !ReadU32(static_cast<uint8_t*>(object) + 0xB4, now)) return false;
    return now == clip || (CallSetClip(object, clip, blend) && ReadU32(static_cast<uint8_t*>(object) + 0xB4, now) && now == clip);
}

bool FirstElement(void*& first) {
    first = nullptr;
    void* lvl = Level();
    void* list = nullptr;
    return lvl && ReadPtr(static_cast<uint8_t*>(lvl) + kLevelElements, list) && list &&
           ReadPtr(static_cast<uint8_t*>(list) + 4, first) && first;
}
bool ReadElement(void* el, Element& e, void*& next) {
    auto* p = static_cast<uint8_t*>(el);
    void* type = nullptr;
    e = Element{};
    e.elem = p;
    if (!ReadPtr(p + kElemNext, next)) return false;
    if (!ReadPtr(p + kElemType, type) || !type) return true;
    e.type = static_cast<uint8_t*>(type);
    if (!ReadU32(e.type + kTypeBehaviour, e.behaviour)) { e.type = nullptr; return true; }
    ReadU32(p + kElemFlags, e.flags);
    ReadF(p + kElemPos, e.pos.x); ReadF(p + kElemPos + 4, e.pos.y); ReadF(p + kElemPos + 8, e.pos.z);
    return true;
}

static bool CallSpawnTypeFx(uint8_t* type, void* fxMgr, const float* xform) {
    __try {
        reinterpret_cast<SpawnTypeFxFn>(g_base + kRvaSpawnTypeFx)(type + kTypeEffects, nullptr, fxMgr, 1, xform, -1.0f);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SpawnPresentSparkle(const Vec3& pos, int variant) {
    // The level's own present types carry the pickup burst (cached per level).
    static void* cachedFirst = nullptr;
    static uint8_t* types[3] = {};
    static uint8_t* any = nullptr;
    void* first = nullptr;
    if (!g_callsReady || !FirstElement(first)) return false;
    if (first != cachedFirst) {
        cachedFirst = first;
        types[0] = types[1] = types[2] = any = nullptr;
        ForEachElement([](const Element& e) {
            if (e.behaviour != kBehaviourPresent) return true;
            void *b = nullptr, *en = nullptr;
            if (!ReadPtr(e.type + kTypeEffects + 0x80, b) || !ReadPtr(e.type + kTypeEffects + 0x84, en) || !b || b == en) return true;
            float misc = -1.f;
            const int v = ReadF(e.type + kTypeMisc, misc) && misc >= 0.f && misc < 3.f ? int(misc) : -1;
            if (!any) any = e.type;
            if (v >= 0 && !types[v]) types[v] = e.type;
            return true;
        });
    }
    uint8_t* type = variant >= 0 && variant < 3 && types[variant] ? types[variant] : any;
    void* g = GameObj();
    void* fxMgr = nullptr;
    if (!type || !g || !ReadPtr(static_cast<uint8_t*>(g) + kGameEffects, fxMgr) || !fxMgr) return false;
    const float xform[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, pos.x, pos.y, pos.z };   // the layout the pickup code builds
    return CallSpawnTypeFx(type, fxMgr, xform);
}

// The game's respawn (0x426BBE): pos -> player+0x1518, NX->vtbl[2](&pos) (controller position),
// SetMoveTarget(0, 1, instant); the velocity is cleared too.
namespace {
using NxSetPosFn = void(__fastcall*)(void* nx, void* edx, const Vec3* pos);
using SetMoveTargetFn = void(__fastcall*)(void* nx, void* edx, const Vec3* vel, float grip, int instant);
using SpawnFxByIdFn = void(__fastcall*)(void* fxMgr, void* edx, uint32_t id, const float* xform, float scale, int a, int one, int b);
bool CallTeleport(uint8_t* pl, uint8_t* nx, const Vec3& feet) {
    __try {
        Vec3* pos = reinterpret_cast<Vec3*>(pl + kPlayerPos);
        *pos = feet;
        void** vtbl = *reinterpret_cast<void***>(nx);
        reinterpret_cast<NxSetPosFn>(vtbl[2])(nx, nullptr, pos);
        const Vec3 zero{ 0, 0, 0 };
        reinterpret_cast<SetMoveTargetFn>(g_base + kRvaSetMoveTarget)(nx, nullptr, &zero, 1.0f, 1);
        reinterpret_cast<SetVelocityFn>(g_base + kRvaSetVelocity)(nx, nullptr, &zero, 0);
        *reinterpret_cast<float*>(pl + kPlayerYawVel) = 0.f;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool CallSpawnFxById(void* fxMgr, uint32_t id, const float* xform) {
    __try {
        reinterpret_cast<SpawnFxByIdFn>(g_base + kRvaSpawnFxById)(fxMgr, nullptr, id, xform, -1.0f, 0, 1, 0);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
} // namespace

using AddPresentFn = void(__fastcall*)(void* session, void* edx, int variant);
using HudEventFn = void(__fastcall*)(void* hud, void* edx, int variant, int found, int total);
static bool CallAddPresent(void* session, void* hud, int variant) {
    __try {
        reinterpret_cast<AddPresentFn>(g_base + kRvaAddPresent)(session, nullptr, variant);
        if (hud) {
            const auto* s = static_cast<const int32_t*>(session);
            reinterpret_cast<HudEventFn>(g_base + kRvaHudEvent)(hud, nullptr, variant, s[(0x3C >> 2) + variant], s[(0x30 >> 2) + variant]);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool CollectPresentForPartner(uint8_t* elem) {
    auto* world = static_cast<uint8_t*>(World());
    void *type = nullptr, *session = nullptr, *hudOwner = nullptr, *hud = nullptr;
    uint32_t flags = 0, beh = 0;
    float misc = 0.f;
    if (!g_callsReady || !world || !elem || !ReadPtr(elem + kElemType, type) || !type ||
        !ReadU32(static_cast<uint8_t*>(type) + kTypeBehaviour, beh) || beh != kBehaviourPresent || !ReadU32(elem + kElemFlags, flags) ||
        (flags & 3) || !ReadPtr(world + 0x20, session) || !session)
        return false;
    if (session != Session()) return false;   // [world+0x20] is the session the game counts presents in
    if (ReadPtr(world + 0x1C, hudOwner) && hudOwner) ReadPtr(static_cast<uint8_t*>(hudOwner) + 0x24, hud);
    const int variant = ReadF(static_cast<uint8_t*>(type) + kTypeMisc, misc) && misc >= 0.f && misc < 3.f ? int(misc) : 0;
    if (!WriteU32(elem + kElemFlags, flags | 1u)) return false;
    return CallAddPresent(session, hud, variant);
}
bool SetRespawn(const Vec3& feet, float yaw) {
    uint8_t* pl = Player();
    return pl && WriteF(pl + kPlayerRespawn, feet.x) && WriteF(pl + kPlayerRespawn + 4, feet.y + 4.0f) &&
           WriteF(pl + kPlayerRespawn + 8, feet.z) && WriteF(pl + kPlayerRespawnYaw, yaw);
}

// v124: what the game's call takes for his feet is a little under them: put less than 0.3 m over a floor he sank into it and fell through (measured
// 2026-12-24, SCIT_CHECK="near": 0.30 m holds, 0.25 m does not). The rescue from a pit did that three times, and then he died.
constexpr float kFeetUnder = 0.35f;
bool Teleport(const Vec3& feet) {
    uint8_t* pl = Player();
    uint8_t* nx = NX();
    return g_callsReady && pl && nx && CallTeleport(pl, nx, Vec3{ feet.x, feet.y + kFeetUnder, feet.z });
}

bool SpawnSteadyGlow(uint8_t* type, const Vec3& pos) {
    // TypeEffects (type+0x58): steady list at +0x74/+0x78, 28-byte entries, effect id (u16) at +0x18.
    void *b = nullptr, *e = nullptr, *g = GameObj(), *fxMgr = nullptr;
    uint32_t id = 0xFFFF;
    if (!g_callsReady || !type || !ReadPtr(type + kTypeEffects + 0x74, b) || !ReadPtr(type + kTypeEffects + 0x78, e) || !b || b == e) return false;
    if (!ReadU32(static_cast<uint8_t*>(b) + 0x18, id)) return false;
    id &= 0xFFFF;
    if (id == 0xFFFF || !g || !ReadPtr(static_cast<uint8_t*>(g) + kGameEffects, fxMgr) || !fxMgr) return false;
    const float xform[12] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, pos.x, pos.y, pos.z };
    return CallSpawnFxById(fxMgr, id, xform);
}

void AllowDoubleJumpAgain() {
    uint8_t* pl = Player();
    uint32_t f = 0;
    if (pl && ReadU32(pl + kPlayerFlags, f)) WriteU32(pl + kPlayerFlags, f & ~4u);
}

} // namespace scit::game
