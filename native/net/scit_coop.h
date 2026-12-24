#pragma once
// v13: the Rust co-op core (crates/coop, src/ffi.rs). Keep these structs in step with ffi.rs;
// scit_coop_abi() checks their sizes at start and co-op stays off if they differ.
// All calls from the game thread. Strings in commands are UTF-8, not NUL-terminated (data/len).
#include <cstdint>

extern "C" {

struct ScVec3 { float x, y, z; };
struct ScWhere { int16_t episode, level; uint8_t hard; };

struct ScFrameIn {
    double now;
    uint64_t my_id;
    ScWhere at;
    uint8_t in_level, in_menus, airborne, at_exit, loopback;
    ScVec3 feet;
    float yaw;
    int32_t lives;          // -1: unknown
    ScVec3 exit_pos;
    ScVec3 gate;            // v18: the nearest exit (has_gate), the game's death running, jump held
    uint8_t has_gate, dying, jump_held;
    uint32_t game_stamp, hard_version;
    const uint8_t* pose;    // v14: my Santa's packed pose (null: none)
    uint32_t pose_len;
    uint8_t paused;         // v122: a menu is open over the level
    uint32_t board;         // the moving piece he stands on (its element index, kScNone: none) and where on it, in its own frame
    ScVec3 board_at;
};
// v122: how a moving piece stands (native/gameplay/moving_math.hpp says what the numbers are).
struct ScPiece { uint32_t index; float a, v, b; uint32_t phase; };
constexpr uint32_t kScNone = 0xFFFFFFFFu;
// v123: the creatures (crates/coop/src/herd.rs). One that is after its owner, as it is drawn there; what, rate: native/gameplay/herd_math.hpp.
struct ScBeast { uint32_t index; ScVec3 pos; float yaw; uint32_t what, rate; };
struct ScWalk { uint32_t index; ScVec3 pos, from, to; float speed, yaw; uint32_t phase; };   // how one goes along its path
struct ScTell { uint32_t kind, index; ScVec3 pos; float a[6]; };                             // a hit, an attack, a snowball
constexpr uint32_t kScMostBeasts = 32;

enum : uint8_t { kScPresent = 1, kScCheckpoint = 2, kScCreature = 3, kScExtraLife = 4 };
struct ScElem { uint32_t index; uint8_t kind, had; ScVec3 pos; };

enum : uint32_t {
    kScSend = 1, kScSetPresence = 2, kScAccept = 3, kScClose = 4, kScCollectPresent = 5, kScMarkElement = 6,
    kScSetRespawn = 7, kScStartLevel = 8, kScTeleport = 9, kScSetLives = 10, kScSound = 11, kScNotify = 12, kScLog = 13,
    kScWhoIs = 14,   // v16: peer joined through Steam: answer with scit_coop_set_name
    kScUnbubble = 15, kScDie = 16, kScRespawn = 17, kScBounced = 18,   // v18
    kScRestart = 19,        // v122: start this level again
    kScReadMoving = 20,     // answer with scit_coop_moving: every moving piece, or only `index`
    kScMoving = 21,         // `index` ScPieces in data: how they stand in the partner's game
    kScReadWalks = 22,      // v123: answer with scit_coop_walks: the creatures on their paths, or only `index` (it was let go: freed)
    kScWalks = 23,          // `index` ScWalks in data; bits 1: given back by its owner, it goes on from there
    kScTell = 24,           // one ScTell in data
};
struct ScCmd {
    uint32_t kind, index;
    uint64_t peer;
    ScWhere at;
    uint8_t reliable;
    uint32_t bits;
    int32_t value;
    ScVec3 pos;
    float yaw, secs;
    const uint8_t* data;
    uint32_t len;
};

struct ScStatus {
    uint32_t state;          // 0 idle, 1 inviting, 2 joining, 3 connected
    uint8_t leader, partner_known, partner_in_level, partner_tag;   // tag: the last byte of the pose they sent, 255 none
    ScWhere partner_at;
    uint64_t partner;
    ScVec3 partner_pos;
    uint8_t partner_here, partner_paused;   // v122: in my run of my level; in a menu there
    uint32_t partner_board;                 // the moving piece they stand on, kScNone
    char name[32];
};

// v14: the partner now (drawn a little in the past): place, facing (degrees), the two poses to blend
// (pose_a -> pose_b by f). Pointers valid until the next scit_coop_frame / scit_coop_partner call.
struct ScPartner {
    ScVec3 pos;
    float yaw, f;
    const uint8_t* pose_a;
    uint32_t pose_a_len;
    const uint8_t* pose_b;
    uint32_t pose_b_len;
    uint32_t board;         // v122: the moving piece they are on (kScNone) and where on it
    ScVec3 board_at;
};

// v18: the co-op style and its switches (crates/coop/src/team.rs). bubble: 0 off, 1 limited, 2 unlimited.
struct ScRules { uint8_t team, bubble, limit, bounce, twins, exit, combo, rank; uint8_t beasts[16]; uint8_t ice; };   // beasts: v123, herd_math.hpp. ice: v125 Blizzard: frozen, not in a bubble; tenths of a s to thaw
struct ScTeam {
    ScRules rules;          // in force: the leader's
    uint8_t partner_here, me_down, partner_down, exit_closed, bounce;
    uint8_t left;           // bubbles left (255: no limit)
    uint8_t falls;          // times both were down
    float hold;
    float thaw;             // ice: how far the frozen one is thawed, 0..1
    ScVec3 bubble;
    uint32_t twin[3];       // element indexes
    uint8_t twin_state[3];  // 0 none, 1 locked, 2 open, 3 taken
};

struct ScCoop;
int32_t scit_coop_abi(uint32_t frame, uint32_t elem, uint32_t cmd, uint32_t status, uint32_t partner, uint32_t team, uint32_t piece, uint32_t beast, uint32_t walk, uint32_t tell);
ScCoop* scit_coop_new();
void scit_coop_free(ScCoop*);
int32_t scit_coop_poisoned(ScCoop*);
void scit_coop_set_level(ScCoop*, ScWhere at, ScVec3 start, const ScElem* elems, uint32_t n);
void scit_coop_clear_level(ScCoop*);
void scit_coop_packet(ScCoop*, uint64_t from, uint8_t is_friend, const uint8_t* data, uint32_t len);   // from: as Steam says
void scit_coop_set_version(ScCoop*, const char* version);
void scit_coop_invite(ScCoop*, uint64_t id, const char* name);
void scit_coop_join(ScCoop*, uint64_t id, const char* name);
void scit_coop_leave(ScCoop*);
int32_t scit_coop_restart(ScCoop*);        // v122: 1 = the leader's game was asked, this one follows
void scit_coop_moving(ScCoop*, const ScPiece* list, uint32_t n);
void scit_coop_herd(ScCoop*, const ScBeast* mine, uint32_t n);              // v123: before every scit_coop_frame
uint32_t scit_coop_puppets(ScCoop*, ScBeast* out, uint32_t most);           // the partner's, to be shown now
void scit_coop_walks(ScCoop*, const ScWalk* list, uint32_t n, uint8_t freed);
void scit_coop_tell(ScCoop*, ScTell t);
void scit_coop_set_rules(ScCoop*, ScRules mine);
int32_t scit_coop_fell(ScCoop*, ScVec3 safe);
void scit_coop_bounced(ScCoop*);
int32_t scit_coop_team(ScCoop*, ScTeam* out);
void scit_coop_set_open(ScCoop*, uint8_t open);
void scit_coop_set_name(ScCoop*, uint64_t id, const char* name);
void scit_coop_frame(ScCoop*, const ScFrameIn* in, const uint8_t* flags, uint32_t n);
int32_t scit_coop_next(ScCoop*, ScCmd* out);
void scit_coop_status(ScCoop*, ScStatus* out);
int32_t scit_coop_view(ScCoop*, ScVec3* out);
int32_t scit_coop_partner(ScCoop*, ScPartner* out);

} // extern "C"
