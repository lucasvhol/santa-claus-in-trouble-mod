#include "gameplay/ride.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/moves.hpp"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace scit::gameplay::ride {
namespace {

using diagnostics::LogLevel;

constexpr uint32_t kRvaPlayerUpdateCall = 0x53E6E, kRvaPlayerUpdate = 0x26680;   // each frame after the platforms moved, dt in xmm1
constexpr uint32_t kRvaModelPlaceCall = 0x27907, kRvaModelPlace = 0x90300;       // thiscall(matrix: 3 x 3 + place, update)
constexpr uint32_t kRvaShapeGlobalPose = 0x16DED0;                               // cdecl PxTransform*(out, shape, actor)
constexpr int kSlotGlobalPose = 0x48 / 4;       // PxRigidActor::getGlobalPose
constexpr int kSlotFootPosition = 0x18 / 4;     // PxController::getFootPosition
constexpr int kSlotTimestamp = 0x1C / 4;        // PxScene, as the ride function asks it
constexpr uint32_t kCctInner = 8;               // PhysX's own Controller inside the capsule controller (0x56DAB4)
// The game's body object, which a PhysX actor's userData points to.
constexpr uint32_t kBodyAxes = 0x1C, kBodyPlace = 0x40, kBodyKind = 0x10, kBodyRide = 0x4C, kBodyDynamic = 0x58;

struct PxTransform { float q[4], p[3]; };

Follow g_follow;
float g_dt = 0.f;
uint32_t g_placed = 0;        // his model got its place in this update (not in the one that respawns him)
uint32_t g_lastSteps = 0;
// one ride, for the log
struct Ride { double time = 0, worst = 0, worstReal = 0; bool have = false; V3 last, lastReal; int logged = 0; } g_ride;

void Log(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "ride", "%s", buf);
}

uint8_t* BodyOf(void* actor) {
    void *body = nullptr, *back = nullptr;
    uint32_t other = 1;
    if (!actor || !game::ReadPtr(static_cast<uint8_t*>(actor) + 8, body) || !body) return nullptr;
    auto* b = static_cast<uint8_t*>(body);
    if (!game::ReadU32(b + 4, other) || other != 0 || !game::ReadPtr(b + kBodyDynamic, back) || back != actor) return nullptr;
    return b;
}
// The platform as the game draws it: the pose it gave the body this frame. The physics reaches it in the next step.
bool FrameOf(uint8_t* b, Frame& out) {
    uint32_t kind = 0;
    float m[12];
    if (!b || !game::ReadU32(b + kBodyKind, kind) || kind != 2) return false;
    for (int i = 0; i < 9; ++i) if (!game::ReadF(b + kBodyAxes + 4 * i, m[i])) return false;
    for (int i = 0; i < 3; ++i) if (!game::ReadF(b + kBodyPlace + 4 * i, m[9 + i])) return false;
    out = { { m[0], m[1], m[2] }, { m[3], m[4], m[5] }, { m[6], m[7], m[8] }, { m[9], m[10], m[11] } };
    return out.Sane();
}
bool DrawnFrame(void* actor, Frame& out) { return FrameOf(BodyOf(actor), out); }
bool FootPosition(void* controller, V3& out) {
    __try {
        double p[3];
        void** vt = *reinterpret_cast<void***>(controller);
        reinterpret_cast<double*(__fastcall*)(const void*, void*, double*)>(vt[kSlotFootPosition])(controller, nullptr, p);
        out = { p[0], p[1], p[2] };
        return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SceneTime(void* scene, uint32_t& out) {
    __try {
        void** vt = *reinterpret_cast<void***>(scene);
        out = reinterpret_cast<uint32_t(__fastcall*)(const void*, void*)>(vt[kSlotTimestamp])(scene, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ShapeFrame(void* shape, void* actor, Frame& out) {
    __try {
        PxTransform t{};
        reinterpret_cast<PxTransform*(__cdecl*)(PxTransform*, void*, void*)>(game::Base() + kRvaShapeGlobalPose)(&t, shape, actor);
        out = FromQuat(t.q[0], t.q[1], t.q[2], t.q[3], { t.p[0], t.p[1], t.p[2] });
        return out.Sane();
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ReadV(const uint8_t* p, V3& out) {
    float f[3];
    for (int i = 0; i < 3; ++i) if (!game::ReadF(p + 4 * i, f[i]) || !std::isfinite(f[i])) return false;
    out = { f[0], f[1], f[2] };
    return true;
}

void EndRide() {
    if (g_ride.time > 0.5 && g_ride.logged < 60) {
        ++g_ride.logged;
        Log("%.1f s on a moving platform: standing still he shifted %.1f cm at most from one picture to the next (%.1f without the fix)",
            g_ride.time, g_ride.worst * 100, g_ride.worstReal * 100);
    }
    const int n = g_ride.logged;
    g_ride = {};
    g_ride.logged = n;
}
void Measure(const Frame* drawn, V3 feet, V3 offset) {
    if (!drawn) { if (g_ride.time > 0) EndRide(); return; }
    g_ride.time += g_dt;
    const V3 now = drawn->Local(feet + offset), real = drawn->Local(feet);
    const bool still = g_follow.Still();
    if (still && g_ride.have) {
        g_ride.worst = std::max(g_ride.worst, Len(now - g_ride.last));
        g_ride.worstReal = std::max(g_ride.worstReal, Len(real - g_ride.lastReal));
    }
    g_ride.have = still;
    g_ride.last = now;
    g_ride.lastReal = real;
}

void* g_realPlayerUpdate = nullptr;
__declspec(naked) void PlayerUpdateThunk() {
    __asm {
        movss dword ptr [g_dt], xmm1
        mov dword ptr [g_placed], 0
        jmp dword ptr [g_realPlayerUpdate]
    }
}

using PlaceFn = void(__fastcall*)(void* self, void* edx, const float* matrix, int update);
PlaceFn g_realPlace = nullptr;
void __fastcall HookPlace(void* self, void* edx, const float* matrix, int update) {
    game::Vec3 p{};
    g_placed = 1;
    const uint32_t steps = moves::PhysicsSteps(), fresh = steps - g_lastSteps;
    g_lastSteps = steps;
    if (!game::GetPos(p)) { g_follow.Reset(); g_realPlace(self, edx, matrix, update); return; }
    const V3 feet{ p.x, p.y, p.z };
    Frame drawn;
    const bool have = g_follow.Board() && DrawnFrame(const_cast<void*>(g_follow.Board()), drawn);
    const V3 o = g_follow.Picture(g_dt, int(std::min(fresh, 6u)), have ? &drawn : nullptr, feet);
    Measure(have ? &drawn : nullptr, feet, o);
    if (!g_follow.Active()) { g_realPlace(self, edx, matrix, update); return; }
    float m[12];
    memcpy(m, matrix, sizeof m);
    m[9] += float(o.x);
    m[10] += float(o.y);
    m[11] += float(o.z);
    g_realPlace(self, edx, m, update);
}

} // namespace

bool ActorFrame(void* actor, Frame& out) {
    __try {
        PxTransform t{};
        void** vt = *reinterpret_cast<void***>(actor);
        reinterpret_cast<PxTransform*(__fastcall*)(const void*, void*, PxTransform*)>(vt[kSlotGlobalPose])(actor, nullptr, &t);
        out = FromQuat(t.q[0], t.q[1], t.q[2], t.q[3], { t.p[0], t.p[1], t.p[2] });
        return out.Sane();
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

Carry NextCarry(void* controller, void* shape, void* actor) {
    Carry c;
    const auto* in = static_cast<uint8_t*>(controller) + kCctInner;
    void *s = nullptr, *a = nullptr, *scene = nullptr, *callback = nullptr;
    uint32_t stored = 0, now = 0, ride = 0;
    V3 local, world;
    Frame f;
    uint8_t* body = BodyOf(actor);
    if (!body || !game::ReadPtr(in + 0xF0, s) || s != shape || !game::ReadPtr(in + 0xFC, a) || a != actor) return c;
    if (!game::ReadPtr(in + 0x1E0, scene) || !scene || !game::ReadU32(in + 0x1E4, stored) || !SceneTime(scene, now)) return c;
    if (!ReadV(in + 0x118, local) || !ReadV(in + 0x124, world) || !ShapeFrame(shape, actor, f)) return c;
    if (!game::ReadPtr(in + 0x50, callback) || !game::ReadU32(body + kBodyRide, ride)) return c;
    ride &= 0xFF;                            // 0 none, 1 ride, 2 slide, 3 both, 4 left to the game
    if (ride > 4) return c;
    c.known = true;
    if (now == stored || ride == 4) return c;
    c.delta = f.World(local) - world;
    c.sideways = callback && (ride & 1);
    return c;
}

const void* Body(void* actor) { return BodyOf(actor); }
bool BodyFrame(uint8_t* body, Frame& out) { return FrameOf(body, out); }
bool Riding(void*& actor, V3& local) {
    actor = const_cast<void*>(g_follow.Board());
    local = g_follow.Place();
    return actor != nullptr;
}

void AfterStep(void* controller, void* actor) {
    Frame f;
    V3 feet;
    if (actor && ActorFrame(actor, f) && FootPosition(controller, feet)) g_follow.Step(actor, f, feet);
    else g_follow.Step(nullptr, {}, {});
}

bool Active() { return g_placed && g_follow.Active(); }
V3 Offset() { return g_follow.Offset(); }

void Install() {
    if (!game::CallsReady()) return;
    g_realPlayerUpdate = game::Rva<void>(kRvaPlayerUpdate);
    g_realPlace = reinterpret_cast<PlaceFn>(game::Rva<void>(kRvaModelPlace));
    if (game::PatchCall(kRvaPlayerUpdateCall, kRvaPlayerUpdate, reinterpret_cast<void*>(&PlayerUpdateThunk)) &&
        game::PatchCall(kRvaModelPlaceCall, kRvaModelPlace, reinterpret_cast<void*>(&HookPlace)))
        Log("Santa is drawn where the platform under him is drawn");
    else
        Log("Santa's drawing calls differ: on fast platforms he shifts as in the original");
}

} // namespace scit::gameplay::ride
