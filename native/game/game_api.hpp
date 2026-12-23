#pragma once
// Live engine access for SantaClausInTrouble.exe "Steam HD (2023-07-06)" (TimeDateStamp 0x64A72F36).
// Every address here was found by static analysis of that build (see docs/ENGINE_NOTES.md); they are
// only used when version detection reports that exact build, and every read goes through SEH guards.
#include <cstdint>

namespace scit::game {

// ---- functions / data (RVA = VA - 0x400000) -------------------------------------------------------
constexpr uint32_t kRvaDeskCmdSlot   = 0x290374;  // CDesktop vtable slot: OnCommand
constexpr uint32_t kRvaDeskUpdate = 0x2D690, kRvaDeskUpdateCall = 0x22C87;   // v37: CDesktop::Update, called from Game::Update
constexpr uint32_t kRvaDeskCmd       = 0x2DB40;   // thiscall OnCommand(u8, int cmd, int param) ret 0Ch
constexpr uint32_t kRvaGamepadVtbl   = 0x29020C;  // CControlSchemeGamepad vtable (slot 1 = GetInput)
constexpr uint32_t kRvaKeyboardVtbl  = 0x290220;  // CControlSchemeKeyboard vtable
constexpr uint32_t kRvaGamepadInput  = 0x2B740;
constexpr uint32_t kRvaKeyboardInput = 0x2BA60;
constexpr uint32_t kRvaSetVelocity   = 0x8DDD0;   // thiscall CCharacterControllerNX::SetVelocity(const vec3*, int) ret 8
constexpr uint32_t kRvaPlaySound     = 0x50BB0;   // thiscall SoundMgr::Play(std::string*, const vec3*, int, float vol) ret 0x10
constexpr uint32_t kRvaStrCtor       = 0x1DBE0;   // thiscall std::string::string(const char*) ret 4
constexpr uint32_t kRvaStrDtor       = 0x1B120;   // thiscall std::string::~string()
constexpr uint32_t kRvaSetCamera     = 0xB7D90;   // v19.2: thiscall Renderer::SetCamera(const float place[12], float fov) ret 8; projection then at this+0x34
constexpr uint32_t kRvaSetCameraCall = 0x22F7F;   // its only call
constexpr uint32_t kRvaHitTestCall   = 0x27272;   // E8 rel32 -> HitTest, in the character's enemy loop
constexpr uint32_t kRvaPickupTestCall = 0x26E60;  // v18: E8 rel32 -> HitTest, in the character's pickup loop
constexpr uint32_t kRvaHitTest       = 0x38130;   // thiscall ElementType::HitTest(const vec3* santa, const vec3* pos), radius in xmm3, ret 8
constexpr uint32_t kRvaSetMoveTarget = 0x8DCE0;   // thiscall NX::SetMoveTarget(const vec3* vel, float grip, bool instant) ret 0xC
constexpr uint32_t kRvaAddPresent    = 0x4DED0;   // v11: thiscall Session::AddPresent(int variant) ret 4 (counts +0x3C+v*4, +0x54, [[s]+0x3C])
constexpr uint32_t kRvaHudEvent      = 0x457D0;   // v11: thiscall Hud::OnPresent(variant, found, total) ret 0xC, on [[world+0x1C]+0x24]
constexpr uint32_t kRvaSpawnFxById   = 0x8B6F0;   // thiscall FxMgr::SpawnOneShot(u16 id, const float xform[12], float, int, int, int) ret 0x18 (20 s pool life)
constexpr uint32_t kRvaGameUpdateSlot = 0x28E6F8; // vtable slot -> Game::Update(float dt, int) 0x4228F0, ret 8
constexpr uint32_t kRvaGameUpdate    = 0x228F0;
constexpr uint32_t kRvaSpawnTypeFx   = 0x39B30;   // thiscall TypeEffects::Spawn(fxMgr, int, const float xform[12], float) ret 0x10

// ---- object layouts --------------------------------------------------------------------------------
// desktop (XMas::CDesktop)
constexpr uint32_t kDeskApp       = 0x26C;   // -> +0x20 session
constexpr uint32_t kDeskUiMgr     = 0x290;
constexpr uint32_t kDeskMode      = 0x29C;   // 1 front end, 2 level
constexpr uint32_t kDeskMainMenu  = 0x2A4;
constexpr uint32_t kDeskPauseMenu = 0x2A8;
constexpr uint32_t kDeskGameOver  = 0x2AC;
constexpr uint32_t kDeskSubScreen = 0x2E4;   // 6 = none
// session (0x44DE60 starts one): +0x08 classic mode, +0x14 u16 episode, u16 level (from 1),
// +0x1C lives at start, +0x50 lives now (0x44DF00 takes one, 0x44DEF0 adds one)
constexpr uint32_t kSessClassic   = 0x08;
constexpr uint32_t kSessLevel     = 0x14;
constexpr uint32_t kSessStartLives = 0x1C;
constexpr uint32_t kSessLives     = 0x50;
// keyboard control scheme -> input manager key table (ints, >0 held, ==1 on the press frame)
constexpr uint32_t kSchemeMgr     = 0x04;
constexpr uint32_t kMgrJump       = 0xD4;
constexpr uint32_t kMgrJumpAlt    = 0x58;
// world (ctx of ControlScheme::GetInput)
constexpr uint32_t kWorldPlayer   = 0x1B0;
constexpr uint32_t kWorldCamera   = 0x1B4;
constexpr uint32_t kWorldLevel    = 0x1B8;
constexpr uint32_t kWorldKillHeight = 0x170; // Santa dies below it (0x426AA7)
constexpr float    kFirstKillHeight = -1.f;  // what the game itself starts with (0x454601): once, with its world, not once a level
constexpr uint32_t kRvaLevelSettings = 0x53200, kRvaLevelSettingsCall = 0x531C2;   // reads environment_01.txt and the level's own .txt; ecx = world
// player (XMas::CCharacter)
constexpr uint32_t kPlayerFlags   = 0x008;   // bit 2: double jump spent
constexpr uint32_t kPlayerGame    = 0x00C;   // -> +0x38 character settings, +0x48 effects, +0x58 sounds
constexpr uint32_t kPlayerNX      = 0x14C8;  // CCharacterControllerNX*: +0x34 velocity, +0xC8 PxController*
constexpr uint32_t kNXVelocity    = 0x34;
constexpr uint32_t kNXController  = 0xC8;
constexpr uint32_t kGameEffects   = 0x48;
constexpr uint32_t kGameSoundMgr  = 0x58;
constexpr uint32_t kPlayerPos     = 0x1518;
constexpr uint32_t kPlayerYaw     = 0x1544;  // degrees; forward = (sin yaw, cos yaw), turning right raises it
constexpr uint32_t kPlayerYawVel  = 0x1548;
constexpr uint32_t kPlayerRespawnYaw = 0x1568;
constexpr uint32_t kPlayerRespawn = 0x155C;  // vec3: where the game respawns Santa (position + 4 m lift)
constexpr uint32_t kPlayerDeath   = 0x1554;  // -1 alive
constexpr uint32_t kPlayerAirTime = 0x1574;  // s since leaving the ground, 0 on the ground
constexpr uint32_t kGameSettings  = 0x38;
// character settings (character.txt)
constexpr uint32_t kSetCoyoteTime = 0x58;    // JumpGroundContactReleaseTime
constexpr uint32_t kSetAirForce   = 0x94;    // AirMovementForce
constexpr uint32_t kSetMoveSpeed  = 0x28;    // MoveSpeed (forward, m/s)
constexpr uint32_t kSetJumpForce  = 0x74;    // JumpForce
// camera: [cam+0x1C] settings; the camera follows Santa's yaw
constexpr uint32_t kCamYaw        = 0x04;
// level -> element list
constexpr uint32_t kLevelElements = 0x1CC3BC;
constexpr uint32_t kElemType      = 0x04;
constexpr uint32_t kElemObject    = 0x0C;    // its animated object: +0xB0 animator (+0x08 rate), +0xB4 current clip
constexpr uint32_t kElemPos       = 0x18;    // vec3
constexpr uint32_t kElemPrev      = 0x24;    // vec3, the waypoint a creature comes from
constexpr uint32_t kElemTarget    = 0x30;    // vec3, the one it walks to
constexpr uint32_t kElemSpeed     = 0x58;    // m/s along previous -> target
constexpr uint32_t kElemYaw       = 0x5C;    // current facing degrees: 180 - atan2(dx, dz)
constexpr uint32_t kElemYawTo     = 0x64;    // degrees it turns to: 180 - atan2(dx, dz)
constexpr uint32_t kElemFlags     = 0x54;    // bit 0 collected / defeated (reset on respawn), bit 1 inactive
constexpr uint32_t kTypeFlags     = 0x00;    // bit 28: has animations (creatures only)
constexpr uint32_t kTypeId        = 0x38;    // the number in elements.txt; its name follows (std::string)
constexpr uint32_t kTypeJump      = 0x80;    // jump height (the hopping snowmen)
constexpr uint32_t kTypeAnims     = 0xE4;    // vector, 0x24 each: +0 clip id, +0x1C rate
constexpr uint32_t kTypeSpeed     = 0x10C;   // copied into the creature at every waypoint
constexpr uint32_t kTypeEffects   = 0x58;    // pickup effect list
constexpr uint32_t kTypeSphereRadius = 0xF4; // collision sphere radius
constexpr uint32_t kTypeSphereYOff = 0xFC;   // collision sphere height offset
constexpr uint32_t kTypeRange     = 0x11C;   // m from which a yeti throws, a rolling penguin looks for him
constexpr uint32_t kTypeMisc      = 0x120;   // presents: variant 0/1/2; rolling penguins: speed while rolling
constexpr uint32_t kElemNext      = 0x6C;
constexpr uint32_t kTypeBehaviour = 0x54;    // 6 present, 8 exit, 10 savepoint, 11 extra life
constexpr uint32_t kBehaviourPresent = 6;
constexpr uint32_t kBehaviourSavepoint = 10;
constexpr uint32_t kBehaviourExit = 8;
constexpr uint32_t kBehaviourBullet = 17;
constexpr uint32_t kElemAim       = 0x74;    // s until a yeti's own ball leaves its hand, while its throwing clip runs
constexpr uint32_t kElemLife      = 0x70;    // s a snowball still has; s until a yeti's next own throw
// Animated, so a creature; not our own pieces that roll or wait (random/own_pieces.hpp).
bool IsCreatureType(const uint8_t* type);
// Creatures (the exe's behaviour table at 0x2892F0): Enemy 9, EnemyWaylist 13, EnemyShooting 16, EnemyRollOver 18.
inline bool IsCreatureBehaviour(uint32_t b) { return b == 9 || b == 13 || b == 16 || b == 18; }

bool Init(uintptr_t module_base, bool known_build);
bool Ready();
uintptr_t Base();
template <class T = void> inline T* Rva(uint32_t rva) { return reinterpret_cast<T*>(Base() + rva); }

// SEH-guarded memory access.
bool ReadPtr(const void* p, void*& out);
bool ReadF(const void* p, float& out);
bool ReadU32(const void* p, uint32_t& out);
bool ReadI32(const void* p, int32_t& out);
bool WriteF(void* p, float v);
bool WriteU32(void* p, uint32_t v);
bool WriteI32(void* p, int32_t v);
bool PatchPointer(void** slot, void* value);   // VirtualProtect + write
bool PatchCall(uint32_t callRva, uint32_t targetRva, void* thunk);   // an E8 call to targetRva goes to thunk; false if it differs

// Captured by hooks.
bool LevelOver();                // v120: before a command that starts a level from within one, which does nothing otherwise
bool CommandsCount();                 // a command that starts a level is heard now; if not, it has to wait for ...
void AfterDeskUpdate(void (*f)());    // ... f, called at the end of every update of the desktop
bool WatchDesk();   // v37: knows the desktop from the first frame
void  SetDesk(void* desk);       // CDesktop::OnCommand hook
void* Desk();
float HudScale(float backbuffer_height);   // v25: pixels per unit of the game's interface (it never scales it: 1 in practice)
void  SetWorld(void* world);     // ControlScheme::GetInput hooks
void* World();

// Derived state (nullptr / false when not available).
uint8_t* Session();
uint8_t* Player();               // also non-null behind the main menu (the front end runs a level)
uint8_t* CharSettings();
void*    Level();
bool InLevel();                  // a level is being played (desk mode 2)
bool LevelShown();   // InLevel, and still in the window after a level (the desk is back in its first mode there)
bool WindowVisible(uint32_t desk_offset);   // a desk window (main / pause / game over) is shown
bool PauseWindow();              // pause menu or game over on screen
bool Paused();                   // that, or the game is held
void SetHeld(bool held);         // v122: the partner is in a menu, so this game waits as well (gameplay/coop.cpp)
bool Held();
bool WatchLevels();              // v122
uint32_t LevelRuns();            // goes up each time the level was put back to its start (Restart, playing on after a game over)
bool SessionLevel(int& episode, int& level);
void CountClassicLevels(bool on);   // Classic Mode's ten (episode 0) are levels like any other then: Rewrapped, the Definitive edition

// Presents in the current level: total and collected (false outside a level).
bool CountPresents(int& total, int& collected);

// ---- game calls (all false unless CallsReady(): the exact build and verified function prologues) ----
struct Vec3 { float x, y, z; };
bool CallsReady();
uint8_t* NX();                                  // Santa's character controller wrapper
void* SantaController();                        // its PxController*
bool GetPos(Vec3& feet);
bool GetVelocity(Vec3& v);
bool SetVelocity(const Vec3& v);
float MoveSpeed();                              // live MoveSpeed (fallback 6)
float JumpForce();                              // live JumpForce (fallback 6.3)
// v26: a snowball as the yetis throw it (0x4339D5). Null if it can't.
bool CanThrowSnowball();
// v121: another clip for a creature (0 walk, 1 idle, 2 attack), as the game does it for a sliding penguin (0x433FE3). False: it has none such.
bool SetClip(uint8_t* elem, uint32_t clip, float blend);
uint8_t* ThrowSnowball(const Vec3& from, const Vec3& at, float speed);
bool PlaySound(const char* name, const Vec3* pos, float volume);
bool SpawnPresentSparkle(const Vec3& pos, int variant);   // a present's pickup effect (variant 0/1/2)
void AllowDoubleJumpAgain();
bool Teleport(const Vec3& feet);                // like the game's respawn: position, controller, motion cleared
bool SpawnSteadyGlow(uint8_t* type, const Vec3& pos);
// v11 co-op. A present the partner picked up: marked collected and counted like the game's own pickup
// (0x4270AD: Session::AddPresent on [world+0x20], then the HUD's present event); false if it was taken already.
bool CollectPresentForPartner(uint8_t* elem);
// The respawn point as a checkpoint sets it (0x427060): where Santa stood + 4 m, his yaw at +0x1568.
bool SetRespawn(const Vec3& feet, float yaw);   // the type's steady effect (checkpoint glow), lives ~20 s

// Level elements. Calls fn(elem, type, behaviour, flags, pos) for each; stops when fn returns false.
struct Element { uint8_t* elem; uint8_t* type; uint32_t behaviour; uint32_t flags; Vec3 pos; };
template <class F> void ForEachElement(F&& fn);
bool FirstElement(void*& first);
bool ReadElement(void* el, Element& out, void*& next);

template <class F> void ForEachElement(F&& fn) {
    void* el = nullptr;
    if (!FirstElement(el)) return;
    for (int guard = 0; el && guard < 20000; ++guard) {
        Element e{};
        void* next = nullptr;
        if (!ReadElement(el, e, next)) return;
        if (e.type && !fn(e)) return;
        el = next;
    }
}

} // namespace scit::game
