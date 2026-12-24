// See moving.hpp; the numbers are explained in moving_math.hpp and docs/ENGINE_NOTES.md "Moving pieces".
#include "gameplay/moving.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/moving_math.hpp"
#include "gameplay/ride.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace scit::gameplay::moving {
namespace {

void Log(const char* fmt, ...) {
    char b[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "moving", "%s", b);
}

constexpr uint32_t kMover = 5, kElevator = 12, kRotating = 20, kPushing = 21;
constexpr uint32_t kElemBody = 0x10, kElemPlace = 0x18, kElemFrom = 0x24, kElemTo = 0x30, kElemSpeed = 0x58, kElemOut = 0x60, kElemTimer = 0x70,
                   kElemPhase = 0x80, kElemSomebody = 0x90;
constexpr uint32_t kTypeSpeed = 0x10C, kTypeKind = 0x04, kTypeOdd = 0x14, kTypeEven = 0x18, kTypePush = 0x2C;
constexpr uint32_t kByItself = 1u << 6;                 // the type's first word: it turns back at the ends
constexpr uint32_t kLevelClock = 0x1CC3B0, kLevelArray = 0x13BC, kLevelCount = 0x1CC37C, kElemSize = 0xBC, kMost = 10000;
constexpr uint32_t kElemType = 0x04, kTypeBehaviour = 0x54;
constexpr uint32_t kClockIndex = 0xFFFF;                // the level's clock in the list of pieces
constexpr uint32_t kRvaResetCall = 0x53EC1, kRvaReset = 0x2EC40;   // after a fall: every piece back to its start (thiscall, one argument)

struct Piece { uint32_t index; uint8_t* elem; Track track; ride::V3 from, way; Judge judge; };
std::vector<Piece> g_pieces;
Judge g_clock;
uint32_t g_told = 0, g_kept = 0;

bool ReadV(const uint8_t* p, ride::V3& out) {
    float f[3];
    for (int i = 0; i < 3; ++i) if (!game::ReadF(p + 4 * i, f[i]) || !std::isfinite(f[i])) return false;
    out = { f[0], f[1], f[2] };
    return true;
}
float Of(const uint8_t* p) { float f = 0.f; return game::ReadF(p, f) && std::isfinite(f) ? f : 0.f; }
double Dot(ride::V3 a, ride::V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

bool Know(uint32_t behaviour, uint8_t* elem, uint8_t* type, Piece& p) {
    uint32_t bits = 0, kind = 0;
    if (!elem || !type || !game::ReadU32(type, bits)) return false;
    Track& k = p.track;
    if (behaviour == kMover || behaviour == kElevator) {
        ride::V3 to;
        if (!ReadV(elem + kElemFrom, p.from) || !ReadV(elem + kElemTo, to)) return false;
        const double length = ride::Len(to - p.from);
        if (length < 0.05) return false;
        p.way = (to - p.from) * (1.0 / length);
        k.length = float(length);
        k.speed = std::fabs(Of(type + kTypeSpeed));
        k.kind = behaviour == kElevator ? (bits & kByItself ? Kind::Shuttle : Kind::None) : bits & kByItself ? Kind::Swing : Kind::Contact;
        return k.kind != Kind::None && k.speed > 0.05f;
    }
    if (behaviour == kRotating) {
        if (!game::ReadU32(type + kTypeKind, kind)) return false;
        k.kind = kind == 1 ? Kind::Flipper : Kind::Turner;
        k.even = Of(type + kTypeEven);
        k.odd = Of(type + kTypeOdd);
        return kind == 1 ? k.even > 0.05f && k.odd > 0.05f : kind == 0 || kind == 2;
    }
    if (behaviour == kPushing) {
        k.kind = Kind::Pusher;
        k.even = Of(type + kTypePush);
        return k.even > 0.05f;
    }
    return false;
}
bool Get(const Piece& p, State& s) {
    const uint8_t* e = p.elem;
    if (!game::ReadU32(e + kElemPhase, s.phase)) return false;
    ride::V3 at;
    switch (p.track.kind) {
    case Kind::Swing:
    case Kind::Contact:
    case Kind::Shuttle:
        if (!ReadV(e + kElemPlace, at)) return false;
        s.a = float(Dot(at - p.from, p.way));
        s.v = Of(e + kElemSpeed);
        s.b = p.track.kind == Kind::Contact ? std::max(-1.f, Of(e + kElemSomebody)) : 0.f;
        break;
    case Kind::Pusher:
        s.a = Of(e + kElemTimer);
        s.v = Of(e + kElemSpeed);
        s.b = Of(e + kElemOut);
        break;
    default: s.a = Of(e + kElemTimer); break;
    }
    return true;
}
void Set(const Piece& p, const State& s) {
    uint8_t* e = p.elem;
    game::WriteU32(e + kElemPhase, s.phase);
    switch (p.track.kind) {
    case Kind::Swing:
    case Kind::Contact:
    case Kind::Shuttle: {
        const ride::V3 at = p.from + p.way * double(std::clamp(s.a, 0.f, p.track.length));
        const float f[3] = { float(at.x), float(at.y), float(at.z) };
        for (int i = 0; i < 3; ++i) game::WriteF(e + kElemPlace + 4 * i, f[i]);
        game::WriteF(e + kElemSpeed, s.v);
        if (p.track.kind == Kind::Contact) game::WriteF(e + kElemSomebody, std::clamp(s.b, -1.f, 0.5f));
        break;
    }
    case Kind::Pusher:
        game::WriteF(e + kElemOut, s.b);
        game::WriteF(e + kElemSpeed, s.v);
        [[fallthrough]];
    default: game::WriteF(e + kElemTimer, s.a); break;
    }
}
Piece* Find(uint32_t index) {
    const auto it = std::lower_bound(g_pieces.begin(), g_pieces.end(), index, [](const Piece& p, uint32_t i) { return p.index < i; });
    return it != g_pieces.end() && it->index == index ? &*it : nullptr;
}

// Alone, a fall puts everything back to its start. Playing together the other one goes on, perhaps on one of these: what moves stays as it is.
// v123: the creatures too: the other one may be in the middle of them.
bool Creature(const uint8_t* elem) {
    void* type = nullptr;
    uint32_t behaviour = 0;
    return game::ReadPtr(elem + kElemType, type) && type && game::ReadU32(static_cast<uint8_t*>(type) + kTypeBehaviour, behaviour) &&
           (game::IsCreatureBehaviour(behaviour) || behaviour == kElevator) && game::IsCreatureType(static_cast<uint8_t*>(type));
}
using ResetFn = void(__fastcall*)(uint8_t* elem, void* edx, void* random);
ResetFn g_reset = nullptr;
void __fastcall HookReset(uint8_t* elem, void* edx, void* random) {
    if (coop::Together() && (Creature(elem) || std::any_of(g_pieces.begin(), g_pieces.end(), [&](const Piece& p) { return p.elem == elem; }))) {
        ++g_kept;
        return;
    }
    g_reset(elem, edx, random);
}

} // namespace

void Install() {
    if (!game::CallsReady()) return;
    g_reset = reinterpret_cast<ResetFn>(game::Rva<void>(kRvaReset));
    if (!game::PatchCall(kRvaResetCall, kRvaReset, reinterpret_cast<void*>(&HookReset))) Log("the way back after a fall differs: in co-op a fall moves platforms back");
}

void Forget() { g_pieces.clear(); }

void Scan() {
    g_pieces.clear();
    g_clock = {};
    g_told = g_kept = 0;
    int kinds[8] = {};
    // All elements of the level in the order of its file, the same in both games. (The list the rest of the mod walks has no platforms in it.)
    auto* level = static_cast<uint8_t*>(game::Level());
    uint32_t count = 0;
    if (!level || !game::ReadU32(level + kLevelCount, count)) return;
    for (uint32_t i = 0; i < std::min(count, kMost); ++i) {
        Piece p;
        p.index = i;
        p.elem = level + kLevelArray + kElemSize * i;
        void* type = nullptr;
        uint32_t behaviour = 0;
        if (!game::ReadPtr(p.elem + kElemType, type) || !type || !game::ReadU32(static_cast<uint8_t*>(type) + kTypeBehaviour, behaviour)) continue;
        if (Know(behaviour, p.elem, static_cast<uint8_t*>(type), p)) { g_pieces.push_back(p); ++kinds[int(p.track.kind)]; }
    }
    Log("%d moving pieces: %d platforms, %d that go under a player, %d lifts, %d turn, %d flap, %d push", int(g_pieces.size()), kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], kinds[6]);
}

const std::vector<ScPiece>& Read(uint32_t only) {
    static std::vector<ScPiece> out;
    out.clear();
    for (const Piece& p : g_pieces) {
        State s;
        if ((only == kScNone || only == p.index) && !(p.track.kind == Kind::Shuttle && herd::Busy(p.elem)) && Get(p, s)) out.push_back({ p.index, s.a, s.v, s.b, s.phase });
    }
    if (const auto* level = static_cast<uint8_t*>(game::Level()); level && only == kScNone) out.push_back({ kClockIndex, Of(level + kLevelClock), 0.f, 0.f, 0 });
    return out;
}

void Apply(const uint8_t* pieces, uint32_t count) {
    int moved = 0;
    float worst = 0.f;
    uint32_t which = 0;
    for (uint32_t i = 0; i < count; ++i) {
        ScPiece in;
        memcpy(&in, pieces + i * sizeof in, sizeof in);
        const State theirs{ in.a, in.v, in.b, in.phase };
        if (in.index == kClockIndex) {
            auto* level = static_cast<uint8_t*>(game::Level());
            const Track k{ Kind::Clock };
            if (!level || !Sane(k, theirs)) continue;
            State mine;
            mine.a = Of(level + kLevelClock);
            if (g_clock.Due(Behind(k, mine, theirs))) game::WriteF(level + kLevelClock, theirs.a);
            continue;
        }
        Piece* p = Find(in.index);
        State mine;
        if (!p || !Sane(p->track, theirs) || (p->track.kind == Kind::Shuttle && herd::Busy(p->elem)) || !Get(*p, mine)) continue;   // v123: not a raven in its dive
        const float behind = Behind(p->track, mine, theirs);
        if (!p->judge.Due(behind)) continue;
        Set(*p, theirs);
        ++moved;
        if (std::fabs(behind) > std::fabs(worst)) { worst = behind; which = p->index; }
    }
    if (moved && g_told < 40) {
        ++g_told;
        Log("%d of %u pieces put in step with the partner's game (at most %.2f s: piece %u)", moved, count, double(worst), which);
    }
}

void KeepUp(uint32_t index) {
    Piece* p = Find(index);
    if (!p || p->track.kind != Kind::Contact) return;
    if (Of(p->elem + kElemSomebody) < 0.25f) game::WriteF(p->elem + kElemSomebody, 0.25f);
}

uint32_t Under(void* actor) {
    const void* body = ride::Body(actor);
    if (!body) return kScNone;
    for (const Piece& p : g_pieces) {
        void* b = nullptr;
        if (game::ReadPtr(p.elem + kElemBody, b) && b == body) return p.index;
    }
    return kScNone;
}

bool Drawn(uint32_t index, ride::Frame& out) {
    const Piece* p = Find(index);
    void* body = nullptr;
    return p && game::ReadPtr(p->elem + kElemBody, body) && body && ride::BodyFrame(static_cast<uint8_t*>(body), out);
}

std::string Sample() {
    int seen[8] = {};
    std::string out;
    for (const Piece& p : g_pieces) {
        State s;
        if (++seen[int(p.track.kind)] > 3 || !Get(p, s)) continue;
        char b[80];
        std::snprintf(b, sizeof b, "%s%u:%d:%.3f:%.2f:%.2f:%u:%.2f", out.empty() ? "" : " ", p.index, int(p.track.kind), double(s.a), double(s.v), double(s.b), s.phase, double(Along(p.track, s)));
        out += b;
    }
    return out;
}
uint32_t Nearest(bool contact) {
    game::Vec3 me{};
    uint32_t best = kScNone;
    double near_ = 1e9;
    if (!game::GetPos(me)) return best;
    for (const Piece& p : g_pieces) {
        ride::Frame f;
        if (p.track.kind != (contact ? Kind::Contact : Kind::Swing) || !Drawn(p.index, f)) continue;
        const double d = ride::Len(f.at - ride::V3{ me.x, me.y, me.z });
        if (d < near_) { near_ = d; best = p.index; }
    }
    return best;
}

} // namespace scit::gameplay::moving
