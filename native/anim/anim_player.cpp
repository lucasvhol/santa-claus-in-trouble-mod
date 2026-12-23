#include "anim/anim_player.hpp"

#include "anim/anim_data.hpp"
#include "anim/loco_state.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/lock_math.hpp"
#include "gameplay/moves.hpp"
#include "menu/menu_files.hpp"
#include "menu/native_menu.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace scit::anim {
namespace {

using diagnostics::LogLevel;

constexpr uint32_t kRvaChooser = 0x2A4F0;       // PlayerAnim::Update(int locoState), dt in xmm1, ret 4
constexpr uint32_t kRvaChooserCall = 0x275E8;   // E8 rel32 -> kRvaChooser, in CCharacter::Update
constexpr uint32_t kRvaStartClip = 0x897C0;     // thiscall Animator::Start(clip, mode, ?, blend, ?)
constexpr uint32_t kPlayerAnim = 0x9D8;         // CCharacter -> PlayerAnim
constexpr uint32_t kPlayerTable = 0x9E0;        // PlayerAnim -> stock clip table (5 = idle)
constexpr uint32_t kAnimator = 0xA00, kCurrentIndex = 0xA94, kIdleTimer = 0xA98;
constexpr int kLocoKeep = 3;

void* g_origChooser = nullptr;
char g_status[96] = "not installed";
bool g_safe = false, g_tried = false, g_loaded = false;
santa_anim::Clip g_idle;
std::vector<santa_anim::Bone> g_bones;
santa_anim::RuntimeClip g_move[santa_anim::kMvCount], g_stunt[santa_anim::kMvCount];   // g_stunt: v97, the same moves for Enhanced and Enhanced Plus
bool g_stuntBuilt[santa_anim::kMvCount] = {};
bool g_built[santa_anim::kMvCount] = {};
uint32_t g_lastSerial = 0;
int g_lastClip = -1;
void* g_lastObject = nullptr;
bool g_wasCustom = false;
uint32_t g_logs = 0;

void Log(LogLevel lv, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(lv, "anim", "%s", buf);
}

void CallOriginal(void* object, int state, float dt) {
    __asm {
        mov ecx, object
        movss xmm1, dt
        push state
        call dword ptr [g_origChooser]
    }
}

bool LiveChannelsMatch(void* object) {
    __try {
        auto** table = reinterpret_cast<santa_anim::NativeClip**>(static_cast<uint8_t*>(object) + kPlayerTable);
        const auto* idle = table[5];
        if (!idle || !table[0] || idle->trackCount != g_idle.tracks.size() || idle->tracks.size != g_idle.tracks.size() ||
            !idle->tracks.data) return false;
        const auto* channels = static_cast<const santa_anim::Track*>(idle->tracks.data);
        for (size_t i = 0; i < g_idle.tracks.size(); ++i) {
            if (channels[i].bone != g_idle.tracks[i].bone || channels[i].kind != g_idle.tracks[i].kind) return false;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The clips the moves use (see moves::AnimRequest).
const int kUsed[] = { santa_anim::kMvKick, santa_anim::kMvWall, santa_anim::kMvPoundSpin, santa_anim::kMvPoundDrop, santa_anim::kMvPoundLand,
                      santa_anim::kMvHang, santa_anim::kMvClimb, santa_anim::kMvSlide, santa_anim::kMvLong, santa_anim::kMvLand,
                      santa_anim::kMvReady, santa_anim::kMvSideHopL, santa_anim::kMvSideHopR, santa_anim::kMvBack, santa_anim::kMvGuard,
                      santa_anim::kMvJumpAtk, santa_anim::kMvJumpAtkLand, santa_anim::kMvKnock,
                      santa_anim::kMvGlide, santa_anim::kMvGlideR, santa_anim::kMvGlideL, santa_anim::kMvGlideB };   // v17.2
// v18.1 lock-on: the sidestep, walking and running, in five directions a side (lockm::SideClip). All of them, and the
// game's run, put the left boot down at the same phase, so one can take over from another in mid-step.
namespace lockm = gameplay::lockm;
santa_anim::RuntimeClip g_side[2][10];
bool g_sideBuilt = false, g_sideRun = false;
int g_sideClip = -1;
float g_sideSpeed[2] = { 1.6f, 4.5f }, g_sideRate = 1.f, g_leftPlant = 0.2f;
// v19 Enhanced animations: the game's own walking, jumping and standing (loco_state.hpp picks one).
santa_anim::RuntimeClip g_back[2], g_stand[santa_anim::kStCount], g_jump, g_flip, g_plusFlip;
// v22: the gaits ahead twice: 0 with the new footwork, 1 as they were in v20 (santa_anims 1 and 2).
struct AheadSet { santa_anim::RuntimeClip clip[4]; santa_anim::LeanTrack lean[4]; float leaned[4] = {}; };
AheadSet g_ahead[3];
bool plusMotion=false;
santa_anim::RuntimeClip plusJump,plusStand[santa_anim::kStCount];
santa_anim::RuntimeClip g_turnStep[2], g_stop[2];   // left, right; the right boot ahead, the left
santa_anim::RuntimeClip plusTurn[2], plusStop[2];
santa_anim::RuntimeClip plusSoar, plusFall, plusDash[8];   // Deluxe: thrown up, a long fall; the dash on the ground and in the air, each four ways
bool g_plusDashBuilt = false;
santa_anim::RuntimeClip plusExtra[santa_anim::kExCount];
bool g_steps = false;                               // the new footwork is on
santa_anim::RuntimeClip g_ledge[santa_anim::kLeCount];   // v19.1
bool g_ledgeBuilt = false;
float g_aheadSpeed[4] = { 1.7f, 3.6f, 6.f, 9.f }, g_backSpeed[2] = { 1.6f, 4.5f };
bool g_enhBuilt = false, g_enhOn = false;
loco::Chooser g_loco;
float g_turn = 0.f, g_lastYaw = 0.f;
constexpr int kLedgeIds = 900;                   // g_lastClip for the ledge clips: kLedgeIds + LedgeClip
constexpr int kLocoIds = 1000;                   // g_lastClip for these: kLocoIds + pose * 10 + gait
constexpr uint32_t kPlayerInputFlags = 0x14FC;   // bit 1: the game plays footsteps for the clip

// The clips are made for one body. The Definitive edition can have another hero in the next level: made again for him.
int g_clipsFor = -1;
void ForgetClips() {
    g_tried = g_loaded = g_enhBuilt = g_ledgeBuilt = g_sideBuilt = g_wasCustom = false;
    for (bool& b : g_built) b = false;
    for (bool& b : g_stuntBuilt) b = false;
    for (AheadSet& s : g_ahead) for (float& l : s.leaned) l = 0.f;
    g_bones.clear();
    g_lastClip = g_sideClip = -1;
    g_lastObject = nullptr;
    g_loco.Reset();
}

bool EnsureClips(void* object) {
    if (g_tried) return g_loaded;
    g_tried = true;
    g_clipsFor = gameplay::heroes::Playing();
    const gameplay::heroes::Hero& hero = gameplay::heroes::At(g_clipsFor);
    const auto read = [&hero](const char* what, std::string& out) { return gameplay::heroes::ReadAsset(std::string("assets/") + hero.prefix + what, out); };
    const ULONGLONG t0 = GetTickCount64();
    try {
        std::string bytes, err;
        if (!gameplay::heroes::ReadAsset(std::string("assets/") + hero.model + ".crf", bytes) || !santa_anim::ReadSkeleton(bytes, g_bones, err) ||
            g_bones.size() < 48 || g_bones.size() > 64) {
            Log(LogLevel::Warn, "move clips off: the hero's skeleton is unreadable (%s)", err.c_str());
            return false;
        }
        if (!read("idle_loop_01.caf", bytes) || !santa_anim::Decode(bytes, g_idle, err)) {
            Log(LogLevel::Warn, "move clips off: idle clip unreadable (%s)", err.c_str());
            return false;
        }
        if (g_idle.tracks.size() != g_bones.size() * 2 || !LiveChannelsMatch(object)) {
            Log(LogLevel::Warn, "move clips off: the live clip layout differs");
            return false;
        }
        // The Definitive edition has the dash and the attack only. A clip that can't be made for a hero is left out: the rest goes on.
        // (The old long jump turns single joints of Santa's: on the rabbit's skeleton an arm flips over. He keeps his own jump there.)
        const bool ears = santa_anim::HasEars(g_bones);
        const auto wanted = [ears](int id) { return !core::kDefinitive || santa_anim::NeedsWalk(id) || (id == santa_anim::kMvLong && !ears) || (id >= santa_anim::kMvGlide && id <= santa_anim::kMvGlideB); };
        const auto make = [&](int id, auto how) {
            try { g_move[id].clip = how(); return true; }
            catch (const std::exception& e) { Log(LogLevel::Warn, "clip %s left out (%s)", santa_anim::MoveClipName(id), e.what()); return false; }
        };
        for (int id : kUsed) {
            if (!wanted(id) || !make(id, [&] { return santa_anim::MakeMove(id, g_idle, g_bones); })) continue;
            if (!santa_anim::Validate(g_move[id].clip, err)) {
                Log(LogLevel::Warn, "clip %s rejected (%s)", santa_anim::MoveClipName(id), err.c_str());
                continue;
            }
            g_move[id].Bind("mod_move");
            g_built[id] = true;
            if (!santa_anim::IsStunt(id) || core::kDefinitive) continue;
            g_stunt[id].clip = santa_anim::MakeStunt(id, g_idle, g_bones);
            g_stuntBuilt[id] = santa_anim::Validate(g_stunt[id].clip, err);
            if (g_stuntBuilt[id]) g_stunt[id].Bind("mod_move");
            else Log(LogLevel::Warn, "clip %s (new) rejected (%s)", santa_anim::MoveClipName(id), err.c_str());
        }
        santa_anim::Clip walk;
        if (read("walk_loop_01.caf", bytes) && santa_anim::Decode(bytes, walk, err)) {
            for (int id = 0; id < santa_anim::kMvCount; ++id) {   // v19.3
                if (!santa_anim::NeedsWalk(id) || !make(id, [&] { return santa_anim::MakeFromWalk(id, walk, g_idle, g_bones); })) continue;
                g_built[id] = santa_anim::Validate(g_move[id].clip, err);
                if (g_built[id]) g_move[id].Bind("mod_move");
                else Log(LogLevel::Warn, "clip %s rejected (%s)", santa_anim::MoveClipName(id), err.c_str());
            }
            g_leftPlant = santa_anim::PlantPhase(walk, g_bones, false);
            g_sideBuilt = true;
            for (int gait = 0; gait < 2; ++gait) {
                const santa_anim::SideGait g = gait ? santa_anim::RunSideGait() : santa_anim::WalkSideGait();
                g_sideSpeed[gait] = g.speed;
                for (int i = 0; i < 10; ++i) {
                    auto& rc = g_side[gait][i];
                    rc.clip = santa_anim::MakeSideGait(walk, g_idle, g_bones, i < 5 ? -lockm::kSideAngles[i] : lockm::kSideAngles[i - 5], g);
                    if (!santa_anim::Validate(rc.clip, err)) { Log(LogLevel::Warn, "sidestep rejected (%s)", err.c_str()); g_sideBuilt = false; break; }
                    rc.Bind("mod_strafe");
                }
            }
            auto ready = [&](santa_anim::RuntimeClip& rc, santa_anim::Clip&& c, const char* what) {
                rc.clip = std::move(c);
                if (!santa_anim::Validate(rc.clip, err)) { Log(LogLevel::Warn, "%s rejected (%s)", what, err.c_str()); return false; }
                rc.Bind("mod_loco");
                return true;
            };
            santa_anim::SideGait ahead[3][4] = { { santa_anim::StepWalk(), santa_anim::StepJog(), santa_anim::StepRun(), santa_anim::StepSprint() },
                                                       { santa_anim::AheadWalk(), santa_anim::AheadJog(), santa_anim::AheadRun(), santa_anim::AheadSprint() } };
            const santa_anim::SideGait back[2] = { santa_anim::BackWalk(), santa_anim::BackRun() };
            g_enhBuilt = true;
            const bool rabbit = santa_anim::HasEars(g_bones);   // his idle never stands still: his Deluxe clips have a pose of their own to build on
            const santa_anim::Clip stands = rabbit ? santa_anim::MakeRest(g_idle, g_bones) : g_idle;
            for(int i=0;i<4;++i){
                auto& gait=ahead[2][i]; gait=ahead[0][i];
                gait=santa_anim::PlusGait(gait,i);
                if(rabbit)gait=santa_anim::HopGait(gait,i);
            }
            for (int k = 0; k < 3; ++k)
                for (int i = 0; i < 4; ++i) {
                    g_aheadSpeed[i] = ahead[k][i].speed;   // the same in both
                    g_enhBuilt &= ready(g_ahead[k].clip[i], santa_anim::MakeSideGait(walk, k == 2 ? stands : g_idle, g_bones, 0.f, ahead[k][i]), "run");
                    g_ahead[k].lean[i] = santa_anim::PrepareLean(g_ahead[k].clip[i].clip);
                }
            for (int i = 0; i < 2; ++i) {
                g_enhBuilt &= ready(g_turnStep[i], santa_anim::MakeTurnSteps(g_idle, g_bones, i == 1), "turn");
                g_enhBuilt &= ready(g_stop[i], santa_anim::MakeStop(g_idle, g_bones, i == 1), "stop");
                g_enhBuilt &= ready(plusTurn[i], santa_anim::MakeTurnSteps(stands, g_bones, i == 1), "plus turn");
                g_enhBuilt &= ready(plusStop[i], santa_anim::MakeStop(stands, g_bones, i == 1, &walk), "plus stop");
            }
            for (int i = 0; i < 2; ++i) {
                g_backSpeed[i] = back[i].speed;
                g_enhBuilt &= ready(g_back[i], santa_anim::MakeSideGait(walk, g_idle, g_bones, 180.f, back[i]), "walk back");
            }
            for (int i = 0; i < santa_anim::kStCount; ++i) g_enhBuilt &= ready(g_stand[i], santa_anim::MakeStand(g_idle, g_bones, i), "stand");
            for(int i=0;i<santa_anim::kStCount;++i)
                g_enhBuilt &= ready(plusStand[i],santa_anim::MakeStand(stands,g_bones,i,true,&walk),"plus stand");
            g_enhBuilt &= ready(plusJump,santa_anim::MakeJump(walk,stands,g_bones,true),"plus jump");
            g_enhBuilt &= ready(g_jump, santa_anim::MakeJump(walk, g_idle, g_bones), "jump");
            // The rabbit's idle never stands still and his skeleton turns other ways: his flip is made from whole poses.
            g_enhBuilt &= ready(g_flip, rabbit ? santa_anim::MakeSomersault(walk, g_idle, g_bones) : santa_anim::MakeMove(santa_anim::kMvJump3, g_idle, g_bones), "double jump");
            g_enhBuilt &= ready(g_plusFlip, santa_anim::MakeSomersault(walk, stands, g_bones, true), "plus double jump");
            g_enhBuilt &= ready(plusSoar, santa_anim::MakeAir(walk, stands, g_bones, false), "thrown up");
            g_enhBuilt &= ready(plusFall, santa_anim::MakeAir(walk, stands, g_bones, true), "long fall");
            for (int i = 0; i < santa_anim::kExCount; ++i) g_enhBuilt &= ready(plusExtra[i], santa_anim::MakeExtra(walk, stands, g_bones, i), "extra");
            g_plusDashBuilt = true;
            for (int i = 0; i < 8 && g_plusDashBuilt; ++i)
                g_plusDashBuilt = ready(plusDash[i], santa_anim::MakeDive(santa_anim::kMvGlide + i, walk, stands, g_bones, true), "plus dash");
            g_ledgeBuilt = !core::kDefinitive;
            for (int i = 0; g_ledgeBuilt && i < santa_anim::kLeCount; ++i) g_ledgeBuilt &= ready(g_ledge[i], santa_anim::MakeLedge(walk, g_idle, g_bones, i), "ledge");
        }
    } catch (const std::exception& e) {
        Log(LogLevel::Warn, "move clips off: %s", e.what());
        return false;
    }
    g_loaded = true;
    Log(LogLevel::Info, "move clips ready for %s (%llu ms)", hero.name, GetTickCount64() - t0);
    return true;
}

using StartFn = void(__fastcall*)(void*, void*, santa_anim::NativeClip*, int, int, float, int);

// One-shot clips are driven by their phase (mode 0); loops play at `speed` (mode 1).
bool PlayCustom(void* object, santa_anim::NativeClip* clip, bool loops, bool restart, float speed, float phase, float blend = 0.08f) {
    __try {
        auto* obj = static_cast<uint8_t*>(object);
        auto* animator = obj + kAnimator;
        void* playing = *reinterpret_cast<void**>(animator + 0x80);
        if (playing != clip || restart) {
            *reinterpret_cast<uint16_t*>(animator + 4) &= ~uint16_t(8);   // clear "walk backwards"
            reinterpret_cast<StartFn>(game::Base() + kRvaStartClip)(animator, nullptr, clip, loops ? 1 : 0, 1, blend, 0);
            *reinterpret_cast<uint32_t*>(obj + kCurrentIndex) = loops ? 0u : 1u;
        }
        *reinterpret_cast<float*>(animator + 8) = speed;
        if (!loops) {
            *reinterpret_cast<float*>(animator + 0x0C) = phase;
            *reinterpret_cast<float*>(animator + 0x2C) = phase;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The phase of the loop playing now, if it is the game's run or a sidestep (-1 = something else).
float StepPhase(void* object) {
    __try {
        auto* obj = static_cast<uint8_t*>(object);
        void* playing = *reinterpret_cast<void**>(obj + kAnimator + 0x80);
        bool step = playing && playing == *reinterpret_cast<void**>(obj + kPlayerTable);
        for (auto& gait : g_side) for (auto& c : gait) step = step || playing == &c.native;
        for (auto& set : g_ahead) for (auto& c : set.clip) step = step || playing == &c.native;
        for (auto& c : g_back) step = step || playing == &c.native;
        const float p = *reinterpret_cast<float*>(obj + kAnimator + 0x0C);
        return step && p >= 0.f && p <= 1.f ? p : -1.f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1.f; }
}
void SetPhase(void* object, float phase) {
    __try {
        auto* animator = static_cast<uint8_t*>(object) + kAnimator;
        *reinterpret_cast<float*>(animator + 0x0C) = phase;
        *reinterpret_cast<float*>(animator + 0x2C) = phase;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// The sidestep makes the walk's step sounds: its events are lent by the same player's walk clip, every update.
void BorrowFootsteps(void* object, santa_anim::NativeClip& clip, uint8_t* player) {
    __try {
        auto* walk = *reinterpret_cast<santa_anim::NativeClip**>(static_cast<uint8_t*>(object) + kPlayerTable);
        clip.eventsBegin = walk->eventsBegin;
        clip.eventsEnd = walk->eventsEnd;
        clip.eventsCapacity = walk->eventsCapacity;
        *reinterpret_cast<uint32_t*>(player + kPlayerInputFlags) |= 2u;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        clip.eventsBegin = clip.eventsEnd = clip.eventsCapacity = nullptr;
    }
}

// Hands the animator back to the game's chooser (it picks its own clip again on this call).
void PrepareVanilla(void* object) {
    __try {
        auto* p = static_cast<uint8_t*>(object);
        *reinterpret_cast<uint32_t*>(p + kCurrentIndex) = 8;   // the constructor's "nothing selected"
        *reinterpret_cast<float*>(p + kIdleTimer) = -1.f;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// The game's chooser with the breathing idle lent in place of its still one (entry 5), only while it chooses: it starts
// clips by their number, so its two special idles come and go as ever.
void CallWithIdle(void* object, int state, float dt) {
    auto** table = reinterpret_cast<santa_anim::NativeClip**>(static_cast<uint8_t*>(object) + kPlayerTable);
    santa_anim::NativeClip* own = table[5];
    table[5] = &(plusMotion?plusStand:g_stand)[santa_anim::kStBreathe].native;
    CallOriginal(object, state, dt);
    table[5] = own;
}

const void* PlaysNow(void* object) {
    __try { return object ? *reinterpret_cast<void**>(static_cast<uint8_t*>(object) + kAnimator + 0x80) : nullptr; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
// The level's last present. Counted a few times a second; one that was found already as the level began is no news.
double g_foundAt = -100.0;
bool g_stoodCheering = false;
double Seconds() { return double(GetTickCount64()) / 1000.0; }
bool LastFound() {
    static double next = 0.0;
    static int left = -1, all = 0;
    const double now = Seconds();
    if (now >= next) {
        next = now + 0.2;
        int total = 0, got = 0;
        if (!game::CountPresents(total, got)) left = -1;
        else {
            if (left > 0 && got == total && total == all) { g_foundAt = now; g_stoodCheering = false; Log(LogLevel::Info, "all %d found here: he is glad", total); }
            left = total - got;
            all = total;
        }
    }
    return now - g_foundAt < 2.5;
}

// Every update, also while a move of the mod plays its own clip: the chooser has to know when he left the floor.
loco::Output FollowMotion(int state, float dt, const gameplay::moves::Motion& m) {
    loco::Input in;
    in.state = state;
    in.ground = m.ground;
    in.vy = m.vy;
    in.jump = std::max(1.f, game::JumpForce());
    in.run = std::max(1.f, game::MoveSpeed());
    in.grounded = m.grounded || m.climbed;   // v120: up on a ledge he goes on; it was a fall and a landing for a moment
    if (m.climbed && in.state >= 4) in.state = m.ahead ? 1 : 0;
    in.pressed = m.jump_pressed;
    in.sprint = m.sprint > 1.2f;
    in.dt = std::clamp(dt, 0.f, 0.1f);
    float yaw = g_lastYaw;
    if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
    const float turned = lockm::Wrap(yaw - g_lastYaw);
    g_lastYaw = yaw;
    if (in.dt > 0.f) g_turn += (std::clamp(turned / in.dt, -400.f, 400.f) - g_turn) * (1.f - std::exp(-in.dt / 0.12f));
    in.turn = g_turn;
    in.steps = g_steps;
    in.plus = plusMotion;
    if (plusMotion) {
        in.riding = m.riding;
        in.cheer = LastFound();
        in.cold = !gameplay::heroes::RossoLevel();
        in.rests = !g_wasCustom && PlaysNow(g_lastObject) == &plusStand[santa_anim::kStBreathe].native;
    }
    const loco::Output out = g_loco.Step(in);
    if (out.pose == loco::Pose::Cheer) g_stoodCheering = true;
    return out;
}

float g_wallLean = 0.f;   // v120: along a wall he leans off it
// v19: plays Santa's own movement with the enhanced clips. False = the game's chooser is wanted.
bool PlayEnhanced(void* object, int state, float dt, uint8_t* player, const gameplay::moves::Motion& m, const loco::Output& o) {
    dt = std::clamp(dt, 0.f, 0.1f);
    static bool leftAhead = false;
    if (o.pose == loco::Pose::Settle && (!g_wasCustom || g_lastClip < kLocoIds || g_lastClip / 10 != (kLocoIds + int(loco::Pose::Settle) * 10) / 10)) {
        const float p = StepPhase(object);   // which boot is in front as he stops
        leftAhead = p < 0.f || std::cos(6.2831853f * (p - g_leftPlant)) > 0.f;
    }
    const int id = kLocoIds + int(o.pose) * 10 + o.gait + (g_steps ? 0 : 5);   // the other set is another clip
    const bool fresh = !g_wasCustom || object != g_lastObject || g_lastClip != id;
    const bool afterJump = g_wasCustom && g_lastClip / 10 == (kLocoIds + int(loco::Pose::Jump) * 10) / 10;
    bool ok = false;
    switch (o.pose) {
    case loco::Pose::Ahead:
    case loco::Pose::Back: {
        const bool ahead = o.pose == loco::Pose::Ahead;
        AheadSet& set = g_ahead[plusMotion ? 2 : g_steps ? 0 : 1];
        santa_anim::RuntimeClip& rc = ahead ? set.clip[o.gait] : g_back[o.gait];
        const float want = std::clamp(m.ground / (ahead ? g_aheadSpeed : g_backSpeed)[o.gait], 0.45f, 1.7f);
        static float rate = 1.f;
        const float response=plusMotion?(want<rate?.046f:.063f):.08f;
        rate = fresh ? want : rate + (want - rate) * (1.f - std::exp(-dt / response));
        if (ahead) {
            const float lean = g_wallLean != 0.f ? g_wallLean : loco::TurnLean(g_turn, m.ground)*(plusMotion?1.32f:1.f);
            if (std::fabs(lean - set.leaned[o.gait]) > 0.05f) { santa_anim::ApplyLean(rc.clip, set.lean[o.gait], lean); set.leaned[o.gait] = lean; }
        }
        float phase = fresh ? StepPhase(object) : -1.f;
        if (phase < 0.f) {   // out of a jump the left boot is the one in front; from standing it reaches out first
            phase = g_leftPlant - (afterJump ? 0.f : 0.15f);
            phase -= std::floor(phase);
        }
        BorrowFootsteps(object, rc.native, player);
        ok = PlayCustom(object, &rc.native, true, fresh, rate, 0.f, plusMotion?.085f:.12f);
        if (ok && fresh) SetPhase(object, std::min(phase, 0.999f));
        break;
    }
    case loco::Pose::Turn: {   // v22
        santa_anim::RuntimeClip& rc = (plusMotion ? plusTurn : g_turnStep)[o.gait];
        ok = PlayCustom(object, &rc.native, true, fresh, std::clamp(std::fabs(g_turn) / santa_anim::kTurnSpeed, 0.45f, 1.8f), 0.f, 0.12f);
        break;
    }
    case loco::Pose::Soar:
    case loco::Pose::Fall:
        ok = PlayCustom(object, &(o.pose == loco::Pose::Soar ? plusSoar : plusFall).native, true, fresh, 1.f, 0.f, o.pose == loco::Pose::Soar ? 0.09f : 0.16f);
        break;
    case loco::Pose::Jump: {
        static float phase = 0.f;   // eased: a bounce throws the speed (and so the pose) right back to the take-off
        phase = fresh ? o.phase : phase + (o.phase - phase) * (1.f - std::exp(-dt / 0.035f));
        ok = PlayCustom(object, &(plusMotion?plusJump:g_jump).native, false, fresh, 1.f, phase, 0.1f);
        break;
    }
    case loco::Pose::Flip:
    case loco::Pose::Land:
    case loco::Pose::LandHard:
    case loco::Pose::Settle: {
        santa_anim::RuntimeClip& one = o.pose == loco::Pose::Flip ? (plusMotion ? g_plusFlip : g_flip) : (plusMotion?plusStand:g_stand)[o.pose == loco::Pose::Land ? santa_anim::kStLand
                                    : o.pose == loco::Pose::LandHard ? santa_anim::kStLandHard : santa_anim::kStSettle];
        santa_anim::RuntimeClip& rc = o.pose == loco::Pose::Settle && g_steps ? (plusMotion ? plusStop : g_stop)[leftAhead ? 1 : 0] : one;
        ok = PlayCustom(object, &rc.native, false, fresh || o.serial != g_lastSerial, rc.clip.duration / o.length, o.phase,
                        o.pose == loco::Pose::Settle ? 0.12f : plusMotion?.044f:.06f);
        break;
    }
    case loco::Pose::Wobble:
    case loco::Pose::Cheer:
    case loco::Pose::Shiver:
    case loco::Pose::Stamp: {
        santa_anim::RuntimeClip& rc = plusExtra[int(o.pose) - int(loco::Pose::Wobble)];
        ok = PlayCustom(object, &rc.native, false, fresh || o.serial != g_lastSerial, rc.clip.duration / o.length, o.phase, o.pose == loco::Pose::Wobble ? .044f : o.pose == loco::Pose::Cheer ? .08f : .18f);
        break;
    }
    case loco::Pose::Idle:
        if (g_wasCustom) { PrepareVanilla(object); g_wasCustom = false; g_lastClip = -1; }
        g_lastObject = object;
        CallWithIdle(object, state, dt);
        return true;
    default: return false;
    }
    if (!ok) {
        g_enhBuilt = false;
        Log(LogLevel::Warn, "enhanced playback failed; stock animations from now on");
        return false;
    }
    g_lastObject = object;
    g_lastSerial = o.serial;
    g_lastClip = id;
    g_wasCustom = true;
    return true;
}

} // namespace

extern "C" void __stdcall ScitAnimDispatch(void* object, int state, float dt) {
    uint8_t* player = game::Player();
    float death = -1.f;
    const bool alive = player && object == player + kPlayerAnim && game::ReadF(player + game::kPlayerDeath, death) && death < 0.f;
    const auto& c = core::PluginMain::Instance().GetConfig();
    gameplay::moves::AnimRequest req;
    const bool playing = g_safe && alive && game::InLevel() && !game::Paused() && !menu::IsOpen() && state != kLocoKeep;
    if (playing) {
        req = gameplay::moves::GetAnimRequest();
        // Build the clips once a level runs (not in the middle of a move; the log says how long it took).
        if (g_clipsFor >= 0 && g_clipsFor != gameplay::heroes::Playing()) ForgetClips();
        if (!g_tried) EnsureClips(object);
    }
    plusMotion=c.santa_anims==3; g_steps = c.santa_anims == 1 || plusMotion;
    gameplay::moves::Motion motion;
    loco::Output step;
    if (playing && c.santa_anims && g_enhBuilt) {
        if (object != g_lastObject) g_loco.Reset();
        motion = gameplay::moves::GetMotion();
        step = FollowMotion(state, dt, motion);
    }
    if (req.ledge >= 0 && req.ledge < santa_anim::kLeCount && g_loaded && g_ledgeBuilt) {   // v19.1
        const int id = kLedgeIds + req.ledge;
        const bool restart = object != g_lastObject || req.serial != g_lastSerial || id != g_lastClip;
        if (PlayCustom(object, &g_ledge[req.ledge].native, false, restart, 1.f, std::clamp(req.ledge_phase, 0.f, 0.999f), 0.1f)) {
            g_lastObject = object;
            g_lastSerial = req.serial;
            g_lastClip = id;
            g_wasCustom = true;
            return;
        }
        g_ledgeBuilt = false;
    }
    if (req.clip >= 0 && req.clip < santa_anim::kMvCount && g_loaded && !g_built[req.clip] && !core::kDefinitive) {
        static bool told[santa_anim::kMvCount] = {};
        if (!told[req.clip]) { told[req.clip] = true; Log(LogLevel::Warn, "clip %s was asked for and never made", santa_anim::MoveClipName(req.clip)); }   // v120
    }
    if (req.clip >= 0 && req.clip < santa_anim::kMvCount && g_loaded && g_built[req.clip]) {
        santa_anim::NativeClip* clip = &(req.fine && g_stuntBuilt[req.clip] ? g_stunt : g_move)[req.clip].native;
        if (plusMotion && g_plusDashBuilt && req.clip >= santa_anim::kMvGlide && req.clip <= santa_anim::kMvDiveB) clip = &plusDash[req.clip - santa_anim::kMvGlide].native;
        const bool loops = santa_anim::MoveClipLoops(req.clip);
        const bool restart = object != g_lastObject || req.serial != g_lastSerial || req.clip != g_lastClip;
        const float speed = loops ? 1.f : clip->duration / std::max(0.05f, req.length);
        if (PlayCustom(object, clip, loops, restart, speed, std::clamp(req.phase, 0.f, 0.999f))) {
            if (restart && ++g_logs <= 30) Log(LogLevel::Info, "move %s", santa_anim::MoveClipName(req.clip));
            g_lastObject = object;
            g_lastSerial = req.serial;
            g_lastClip = req.clip;
            g_wasCustom = true;
            return;
        }
        g_safe = false;
        strcpy_s(g_status, "custom playback failed; stock animations");
        Log(LogLevel::Warn, "custom playback failed; stock animations from now on");
    }
    const bool wasSide = object == g_lastObject && g_lastClip >= santa_anim::kMvCount && g_lastClip < kLedgeIds;
    int way = req.side && g_loaded && g_sideBuilt ? lockm::SideClip(req.angle, wasSide ? g_sideClip : -1) : -1;
    // Filter brief reversals in pose selection only. Movement follows the keys immediately.
    static float reverseTime = 0.f;
    if (wasSide && way >= 0 && (way < 5) != (g_sideClip < 5)) {
        reverseTime += std::max(dt, 0.f);
        if (reverseTime < 0.075f) way = g_sideClip;
    } else reverseTime = 0.f;
    if (way >= 0) {   // v18.1
        g_sideRun = req.ground > (wasSide ? (g_sideRun ? 2.1f : 2.7f) : 2.4f);
        const int gait = g_sideRun ? 1 : 0, id = santa_anim::kMvCount + gait * 10 + way;
        const bool restart = !wasSide || g_lastClip != id;
        const float want = std::clamp(req.ground / g_sideSpeed[gait], 0.3f, 2.2f);
        g_sideRate = restart ? want : g_sideRate + (want - g_sideRate) * (1.f - std::exp(-dt / 0.1f));
        float phase = restart ? StepPhase(object) : -1.f;
        if (phase < 0.f) {   // from standing: the boot on the side he goes to reaches out first
            phase = g_leftPlant + (way >= 5 ? 0.5f : 0.f) - 0.15f;
            phase -= std::floor(phase);
        }
        santa_anim::NativeClip* clip = &g_side[gait][way].native;
        BorrowFootsteps(object, *clip, player);
        if (PlayCustom(object, clip, true, restart, g_sideRate, 0.f, 0.14f)) {
            if (restart) SetPhase(object, std::min(phase, 0.999f));
            g_lastObject = object;
            g_lastSerial = 0;
            g_lastClip = id;
            g_sideClip = way;
            g_wasCustom = true;
            return;
        }
        g_safe = false;
        Log(LogLevel::Warn, "sidestep playback failed; stock animations from now on");
    }
    const bool enhanced = c.santa_anims && g_loaded && g_enhBuilt;
    if (enhanced != g_enhOn) {   // switched in the menu: the game picks its clip again
        g_enhOn = enhanced;
        g_loco.Reset();
        if (alive) PrepareVanilla(object);
    }
    if (enhanced && playing && motion.live && state >= 0 && state <= 5 && req.stock_state < 0 && PlayEnhanced(object, state, dt, player, motion, step)) return;
    if (enhanced && playing && req.wall_run) {   // v120: along a wall: his own run goes on, leaning off it (it was the game's plain run, for this one move)
        gameplay::moves::Motion along = motion;
        along.ground = req.ground;
        loco::Output run;
        run.pose = loco::Pose::Ahead;
        run.gait = req.ground > loco::kAheadEdges[2] ? 3 : 2;
        g_wallLean = req.wall_run > 0 ? -13.f : 13.f;
        const bool ok = PlayEnhanced(object, 1, dt, player, along, run);
        g_wallLean = 0.f;
        if (ok) return;
    }
    // Paused, or told to keep what plays: an enhanced clip stays as it is.
    if (enhanced && alive && g_wasCustom && object == g_lastObject && g_lastClip >= kLocoIds && (state == kLocoKeep || game::Paused())) return;
    if (g_wasCustom) {
        PrepareVanilla(object);
        g_wasCustom = false;
        g_lastClip = -1;
    }
    g_lastObject = object;
    if (enhanced && alive) { CallWithIdle(object, req.stock_state >= 0 ? req.stock_state : state, dt); return; }
    const int asked = req.stock_state >= 0 ? req.stock_state : state;
    CallOriginal(object, asked, asked == 1 && playing ? dt * gameplay::moves::GetMotion().sprint : dt);   // v19.1: a sprint runs faster
}

extern "C" __declspec(naked) void ScitAnimThunk() {
    __asm {
        // ECX = PlayerAnim, XMM1 = dt, [esp+4] = the locomotion state.
        push ecx
        sub esp, 128
        movdqu xmmword ptr [esp], xmm0
        movdqu xmmword ptr [esp + 16], xmm1
        movdqu xmmword ptr [esp + 32], xmm2
        movdqu xmmword ptr [esp + 48], xmm3
        movdqu xmmword ptr [esp + 64], xmm4
        movdqu xmmword ptr [esp + 80], xmm5
        movdqu xmmword ptr [esp + 96], xmm6
        movdqu xmmword ptr [esp + 112], xmm7
        mov eax, dword ptr [esp + 136]
        mov edx, dword ptr [esp + 128]
        push dword ptr [esp + 16]
        push eax
        push edx
        call ScitAnimDispatch
        movdqu xmm0, xmmword ptr [esp]
        movdqu xmm1, xmmword ptr [esp + 16]
        movdqu xmm2, xmmword ptr [esp + 32]
        movdqu xmm3, xmmword ptr [esp + 48]
        movdqu xmm4, xmmword ptr [esp + 64]
        movdqu xmm5, xmmword ptr [esp + 80]
        movdqu xmm6, xmmword ptr [esp + 96]
        movdqu xmm7, xmmword ptr [esp + 112]
        add esp, 128
        pop ecx
        ret 4
    }
}

void Install() {
    if (!game::Ready()) { strcpy_s(g_status, "off (unknown game build)"); return; }
    uint8_t* call = game::Rva<uint8_t>(kRvaChooserCall);
    int32_t rel = 0;
    memcpy(&rel, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + rel != game::Rva<uint8_t>(kRvaChooser)) {
        strcpy_s(g_status, "off (call site differs)");
        Log(LogLevel::Warn, "chooser call site differs: move animations off");
        return;
    }
    static const uint8_t kStartSig[] = { 0x55, 0x8B, 0xEC, 0x53, 0x56, 0x8B, 0xF1, 0x0F, 0x57, 0xC0 };
    g_safe = memcmp(game::Rva<uint8_t>(kRvaStartClip), kStartSig, sizeof kStartSig) == 0;
    g_origChooser = game::Rva(kRvaChooser);
    const int32_t newRel = int32_t(reinterpret_cast<uint8_t*>(&ScitAnimThunk) - (call + 5));
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) { strcpy_s(g_status, "off (protect failed)"); return; }
    memcpy(call + 1, &newRel, 4);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    strcpy_s(g_status, g_safe ? "ready" : "stock only (player signature differs)");
    Log(LogLevel::Info, "locomotion hook installed; move clips %s", g_safe ? "enabled" : "off (player signature differs)");
}

const char* Status() { return g_status; }
bool Cheering() { return plusMotion && !g_stoodCheering && Seconds() - g_foundAt < 1.3; }

} // namespace scit::anim
