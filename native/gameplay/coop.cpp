// See coop.hpp. v13: the rules live in the Rust core (crates/coop, native/net/scit_coop.h); this file only
// reads the game for it, moves bytes between it and Steam, and carries out what it asks.
#include "gameplay/coop.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "core/version_detect.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "performance/hitches.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/random_chapter.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/moving.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/ride.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/team.hpp"
#include "menu/native_menu.hpp"
#include "net/scit_coop.h"
#include "net/local_link.hpp"
#include "net/steam_link.hpp"
#include "random/hard_version.hpp"
#include "rendering/foot_fit.hpp"
#include "rendering/partner_santa.hpp"
#include "shooter/duo_math.hpp"
#include "shooter/shooter.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

namespace scit::gameplay::coop {
namespace {

namespace steam = net::steam;
using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", "%s", b);
}

constexpr int kChanPresence = 0, kChanEvents = 1;
constexpr uint32_t kBehaviourExtraLife = 11;

ScCoop* g_core = nullptr;
bool g_coreTried = false;
ScStatus g_status{};
ScTeam g_team{};
double g_now = 0;
bool g_loopback = false;
bool g_available = false;
bool g_linkTried = false;
// v125 Blizzard: both begin on the very same spot, and come back on it. The one who follows is put beside the other, once, if there is ground.
double g_asideUntil = -1.0, g_sameSince = -1.0;
bool g_local = false;   // v15: two copies on this PC instead of Steam (coop_local)

// v15: where the bytes go: Steam, or the local link (the same calls).
namespace wire {
bool Init() { return g_local ? net::local::Init() : steam::Init(); }
uint64_t MyId() { return g_local ? net::local::MyId() : steam::MyId(); }
const std::vector<steam::Friend>& FriendsInGame(double now) { return g_local ? net::local::FriendsInGame(now) : steam::FriendsInGame(now); }
std::string NameOf(uint64_t id) { return g_local ? net::local::NameOf(id) : steam::NameOf(id); }
void SetRichPresence(const char* k, const char* v) { g_local ? net::local::SetRichPresence(k, v) : steam::SetRichPresence(k, v); }
bool Send(uint64_t to, const std::string& d, bool rel, int ch) { return g_local ? net::local::Send(to, d, rel, ch) : steam::Send(to, d, rel, ch); }
void Receive(int ch, std::vector<steam::Received>& out) { g_local ? net::local::Receive(ch, out) : steam::Receive(ch, out); }
void Accept(uint64_t id) { g_local ? net::local::Accept(id) : steam::Accept(id); }
void Close(uint64_t id) { g_local ? net::local::Close(id) : steam::Close(id); }
} // namespace wire

std::string g_notice;
double g_invitedUntil = 0;   // a Steam invite is out: who has it may join
// The pose's last byte: how they look. 10 for every colour of the suit (anim::skin::SuitColourOf), and in the Definitive edition who they are: a
// hero's number; kInMenus more outside levels, where it counts the heroes as the menu does, and 5 more: Rosso's game is there.
constexpr uint8_t kInMenus = 100, kColourStep = 10;
int TagWho(int tag) { return tag % kColourStep; }
int TagColour(int tag) { return tag % kInMenus / kColourStep; }
double g_noticeUntil = 0;

bool Core() {
    if (!g_coreTried) {
        g_coreTried = true;
        if (!scit_coop_abi(sizeof(ScFrameIn), sizeof(ScElem), sizeof(ScCmd), sizeof(ScStatus), sizeof(ScPartner), sizeof(ScTeam), sizeof(ScPiece), sizeof(ScBeast), sizeof(ScWalk), sizeof(ScTell))) {
            Log("the co-op library doesn't match this build (struct sizes): co-op off");
            return false;
        }
        g_core = scit_coop_new();
        if (g_core) scit_coop_set_version(g_core, SCIT_ENHANCED_VERSION);
        Log(g_core ? "co-op core ready (Rust)" : "co-op core couldn't start");
    }
    return g_core && !scit_coop_poisoned(g_core);
}

std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
std::string Text(const ScCmd& c) { return std::string(reinterpret_cast<const char*>(c.data), c.len); }

// ---- this game's state ----
ScWhere Here(bool& inLevel) {
    ScWhere w{};
    int e = 0, l = 0;
    inLevel = game::InLevel() && game::SessionLevel(e, l) && e > 0;   // Classic Mode is for one
    if (inLevel) {
        w.episode = int16_t(e);
        w.level = int16_t(l);
        w.hard = uint8_t(e == random_chapter::kEpisode ? random_chapter::CurrentHard() : 0);
        if (const int old = menu::OldPlaying()) w = { int16_t(1 + (old - 1) / 4), int16_t(1 + (old - 1) % 4), uint8_t(kOldMark + old) };
    }
    return w;
}
bool Same(const ScWhere& a, const ScWhere& b) { return a.episode == b.episode && a.level == b.level && a.hard == b.hard; }

bool InMenus() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0, sub = 6;
    if (!desk || !game::ReadU32(desk + game::kDeskMode, mode) || mode != 1) return false;
    game::ReadU32(desk + game::kDeskSubScreen, sub);
    return menu::IsOpen() || game::WindowVisible(game::kDeskMainMenu) || sub != 6;   // waiting in the lobby counts: the level closes our menu
}

// ---- the level: shared elements by element index (the same level file on both PCs) ----
struct Tracked { uint32_t index; uint8_t* elem; uint8_t* type; game::Vec3 pos; };
void* g_levelPtr = nullptr;
ScWhere g_levelWhere{};
bool g_haveLevel = false;
uint32_t g_levelRun = 0;       // game::LevelRuns at the last look
game::Vec3 g_levelStart{};
std::vector<Tracked> g_tracked;
std::vector<uint8_t> g_flags;

uint8_t KindOf(uint32_t behaviour, const uint8_t* type) {
    if (behaviour == game::kBehaviourPresent) return kScPresent;
    if (behaviour == game::kBehaviourSavepoint) return kScCheckpoint;
    if (game::IsCreatureBehaviour(behaviour) || (behaviour == 12 && game::IsCreatureType(type))) return kScCreature;   // v123: and those that hang, stand or glide (12)
    if (behaviour == kBehaviourExtraLife) return kScExtraLife;
    return 0;
}

void ScanLevel(const ScWhere& at, const game::Vec3& start) {
    g_tracked.clear();
    std::vector<ScElem> elems;
    // v123: by its place in the level's own list, which is the level file's; the order they are walked in here may differ (snowballs in the air).
    uint32_t odd = 0;
    game::ForEachElement([&](const game::Element& e) {
        if (const uint8_t kind = KindOf(e.behaviour, e.type)) {
            uint32_t i = herd::IndexOf(e.elem);
            if (i == kScNone) i = 20000 + odd++;
            g_tracked.push_back({ i, e.elem, e.type, e.pos });
            elems.push_back({ i, kind, uint8_t((e.flags & 1) != 0), { e.pos.x, e.pos.y, e.pos.z } });
        }
        return true;
    });
    if (odd) Log("%u elements are not in the level's list", odd);
    g_flags.assign(g_tracked.size(), 0);
    moving::Scan();
    herd::NewLevel();
    scit_coop_set_level(g_core, at, { start.x, start.y, start.z }, elems.data(), uint32_t(elems.size()));
}

Tracked* Find(uint32_t index) {
    for (Tracked& t : g_tracked)
        if (t.index == index) return &t;
    return nullptr;
}

void ReadFlags() {
    for (size_t k = 0; k < g_tracked.size(); ++k) {
        uint32_t f = 0;
        g_flags[k] = game::ReadU32(g_tracked[k].elem + game::kElemFlags, f) ? uint8_t(f & 1) : g_flags[k];
    }
}

void MarkElement(Tracked& t, uint32_t bits) {
    uint32_t f = 0;
    if (game::ReadU32(t.elem + game::kElemFlags, f)) game::WriteU32(t.elem + game::kElemFlags, f | bits);
}

// ---- what the core asks ----
void Execute(const ScCmd& c) {
    switch (c.kind) {
    case kScSend:
        wire::Send(c.peer, std::string(reinterpret_cast<const char*>(c.data), c.len), c.reliable != 0,
                    c.reliable ? kChanEvents : kChanPresence);
        break;
    case kScSetPresence: wire::SetRichPresence("scit_coop", Text(c).c_str()); break;
    case kScAccept: wire::Accept(c.peer); break;
    case kScClose: wire::Close(c.peer); break;
    case kScCollectPresent:
        if (Tracked* t = Find(c.index)) {
            const bool counted = game::CollectPresentForPartner(t->elem);
            if (!counted) MarkElement(*t, 1);   // the fallback: at least gone
            uint32_t variant = 0;
            game::ReadU32(t->type + game::kTypeMisc, variant);
            if (!c.bits) {   // (bits: one of many they had before I came)
                game::SpawnPresentSparkle(t->pos, int(std::min<uint32_t>(variant, 2)));
                game::PlaySound("Present_Collected", &t->pos, 0.6f);
            }
            if (!counted) Log("present #%u: the game's counter wasn't reachable (only hidden)", c.index);
        }
        break;
    case kScMarkElement:
        if (Tracked* t = Find(c.index)) MarkElement(*t, c.bits);
        break;
    case kScSetRespawn:
        if (!game::SetRespawn({ c.pos.x, c.pos.y, c.pos.z }, c.yaw)) Log("respawn point couldn't be moved");
        break;
    case kScStartLevel: {
        const ScWhere& at = c.at;
        if (core::kDefinitive) {
            const bool ok = menu::StartShared(at.episode, at.level, at.hard);
            Log("starting your partner's level %d-%d (%d): %s", at.episode, at.level, at.hard, ok ? "started" : "not possible here");
            break;
        }
        if (core::PluginMain::Instance().UserConfig().fpsShell) {   // v125
            const bool ok = menu::StartSharedBlizzard(at.episode, at.level, at.hard);
            Log("starting your partner's Blizzard level %d-%d (%d): %s", at.episode, at.level, at.hard, ok ? "started" : "not possible here");
            break;
        }
        if (at.episode == random_chapter::kEpisode && !random_chapter::StartHard(at.hard)) {
            Log("Hard chapter %d not ready here yet", at.hard);
            break;
        }
        const bool ok = menu::StartLevel(at.episode, at.level);
        Log("starting level %d-%d%s: %s", at.episode, at.level, at.hard ? " (Hard)" : "", ok ? "started" : "failed");
        break;
    }
    case kScTeleport:
        if (!game::Teleport({ c.pos.x, c.pos.y, c.pos.z })) Log("teleport failed");
        break;
    case kScSetLives:
        if (uint8_t* s = game::Session()) {
            const bool ok = game::WriteI32(s + game::kSessLives, c.value);
            Log("lives set to %d%s", c.value, ok ? "" : " (failed)");
        }
        break;
    case kScSound: game::PlaySound(Text(c).c_str(), &reinterpret_cast<const game::Vec3&>(c.pos), 0.5f); break;
    case kScNotify:
        g_notice = Text(c);
        g_noticeUntil = g_now + c.secs;
        Log("notice: %s", g_notice.c_str());
        break;
    case kScLog: Log("%s", Text(c).c_str()); break;
    case kScWhoIs: scit_coop_set_name(g_core, c.peer, wire::NameOf(c.peer).c_str()); break;   // v16: joined through Steam
    case kScUnbubble:                                       // v18
        if (shooter::On()) shooter::Freed({ c.pos.x, c.pos.y, c.pos.z }, false); else team::OnUnbubble({ c.pos.x, c.pos.y, c.pos.z }, c.yaw);
        break;
    case kScDie: team::OnDie(); break;
    case kScRespawn: team::OnRespawn(); if (shooter::On()) { shooter::Freed({}, true); g_asideUntil = g_now + 6.0; } break;
    case kScBounced: team::OnBounced(); break;
    case kScRestart: menu::RestartForPartner(); break;   // v122
    case kScReadMoving: {
        const auto& list = moving::Read(c.index);
        scit_coop_moving(g_core, list.data(), uint32_t(list.size()));
        break;
    }
    case kScMoving: moving::Apply(c.data, c.index); break;
    case kScReadWalks: {                                   // v123
        const auto& list = herd::Walks(c.index);
        scit_coop_walks(g_core, list.data(), uint32_t(list.size()), uint8_t(c.index != kScNone));
        break;
    }
    case kScWalks: herd::Put(c.data, c.index, c.bits != 0); break;
    case kScTell: { ScTell t; std::memcpy(&t, c.data, sizeof t); herd::Hear(t); break; }
    default: break;
    }
}

// v14: the partner's pose for the renderer (the two received poses blended; decoded once each).
struct PoseCache { std::string blob; std::vector<anim::skin::Bone34> bones; bool ok = false; int hero = -1; };
PoseCache g_poseA, g_poseB;
const PoseCache& Decoded(PoseCache& c, const uint8_t* data, uint32_t len) {
    const std::string blob(reinterpret_cast<const char*>(data), len);
    if (blob != c.blob) {
        c.blob = blob;
        c.hero = core::kDefinitive && !blob.empty() ? TagWho(uint8_t(blob.back())) : -1;
        c.ok = !blob.empty() && c.hero < heroes::kHeroes && anim::skin::DecodePose(blob.substr(0, blob.size() - 1), c.bones);
    }
    return c;
}
// v122: where the partner is drawn. On a moving piece they stand where that piece is in this game, so they never hang beside it, however
// little the two games differ; getting on and off goes over in a moment, not in a jump.
struct Shown { bool have = false; uint32_t board = kScNone; ride::V3 at, rest, sent, on; double t = 0; } g_shown;
void PlacePartner(ScVec3& pos, uint32_t board, const ScVec3& onIt) {
    ride::V3 at{ pos.x, pos.y, pos.z };
    ride::Frame f;
    if (board != kScNone && moving::Drawn(board, f)) {
        const ride::V3 w = f.World({ onIt.x, onIt.y, onIt.z });
        if (ride::Len(w - at) < 6.0) at = w; else board = kScNone;
    } else board = kScNone;
    const double dt = g_now - g_shown.t;
    if (!g_shown.have || dt > 0.5) g_shown = {};
    else if (board != g_shown.board) { g_shown.rest = g_shown.at - at; if (ride::Len(g_shown.rest) > 2.5) g_shown.rest = {}; }
    else g_shown.rest = g_shown.rest * std::exp(-std::max(0.0, dt) / 0.08);
    g_shown.have = true;
    g_shown.board = board;
    g_shown.t = g_now;
    g_shown.at = at + g_shown.rest;
    g_shown.sent = { pos.x, pos.y, pos.z };
    g_shown.on = { onIt.x, onIt.y, onIt.z };
    pos = { float(g_shown.at.x), float(g_shown.at.y), float(g_shown.at.z) };
}
bool g_holds = false;       // v125
void StepAside(float flat);
float g_grip[3] = {};
void UpdatePartnerModel() {
    ScPartner p{};
    if (!g_core || !scit_coop_partner(g_core, &p)) return;
    PlacePartner(p.pos, p.board, p.board_at);
    const PoseCache& a = Decoded(g_poseA, p.pose_a, p.pose_a_len);
    const PoseCache& b = Decoded(g_poseB, p.pose_b, p.pose_b_len);
    static std::vector<anim::skin::Bone34> mixed;
    int hero = b.ok ? b.hero : a.hero;
    if (a.ok && b.ok && a.hero == b.hero && anim::skin::BlendPoses(a.bones, b.bones, p.f, mixed)) {}
    else if (b.ok) mixed = b.bones;
    else if (a.ok) mixed = a.bones;
    else return;
    const float pos[3] = { p.pos.x, p.pos.y, p.pos.z };
    g_holds = false;
    // v125 Blizzard: he looks out of his own eyes, and where both stand in one place (at a start, at a checkpoint) he would see the friend from inside.
    static bool inside = false;
    game::Vec3 me{};
    const float flat = shooter::Active() && game::GetPos(me) && std::fabs(me.y - pos[1]) < 1.9f ? std::hypot(me.x - pos[0], me.z - pos[2]) : 99.f;
    inside = flat < (inside ? 1.05f : 0.95f);
    StepAside(flat);
    if (inside) return;                       // (not drawn: SetPartner(false) at the beginning of the picture)
    if (float at[3]; shooter::Active() && !g_team.partner_down && rendering::foot_fit::HoldWeapon(mixed, at)) {   // v125
        const float turn = (p.yaw + rendering::partner_santa::Facing()) / 57.29578f, m = rendering::partner_santa::Size(), s = m * std::sin(turn), k = m * std::cos(turn);
        g_holds = true;
        g_grip[0] = pos[0] + at[0] * k + at[2] * s;
        g_grip[1] = pos[1] + at[1] * m;
        g_grip[2] = pos[2] - at[0] * s + at[2] * k;
    }
    rendering::partner_santa::SetPartner(true, pos, p.yaw, mixed, hero);
}

void Drain() {
    ScCmd c{};
    while (scit_coop_next(g_core, &c)) Execute(c);
    scit_coop_status(g_core, &g_status);
    if (!scit_coop_team(g_core, &g_team)) g_team = ScTeam{};
}

// v125: the leader's rules in Blizzard. Frozen and thawed instead of the bubbles; the platform game's own ideas (twin presents, off the other's
// head, one combo and rank) have no place in it.
ScRules BlizzardRules(const core::ModConfig& c) {
    ScRules r{};
    r.team = uint8_t(c.coop_ice);
    r.bubble = 2;
    r.exit = uint8_t(c.coop_exit);
    r.ice = shooter::duo::kThawTenths[std::clamp(c.coop_thaw, 0, 2)];
    shooter::duo::Pack({ c.blizzard_level, c.blizzard_balance, c.blizzard_paths, c.coop_ice && c.coop_tough, c.coop_ice && c.coop_share }, r.beasts);
    return r;
}

} // namespace

ScRules MyRules(const core::ModConfig& c) {
    if (c.fpsShell) return BlizzardRules(c);
    return { uint8_t(c.coop_style == 1), uint8_t(c.coop_bubble), uint8_t(c.coop_bubble_limit), uint8_t(c.coop_bounce),
             uint8_t(c.coop_twins), uint8_t(c.coop_exit), uint8_t(c.coop_combo), uint8_t(c.coop_rank) };
}

void Frame(const core::ModConfig& at, double now) {
    // v125: Blizzard plays on a copy of the settings with the original game's rules; who may join and the rules for two are in the player's own.
    const core::ModConfig& own = core::PluginMain::Instance().UserConfig();
    const bool blizzard = own.fpsShell;
    const core::ModConfig& c = blizzard ? own : at;
    g_now = now;
    static const std::vector<anim::skin::Bone34> kNone;
    rendering::partner_santa::SetPartner(false, nullptr, 0.f, kNone);   // drawn again below while there is a partner
    if (Active()) rendering::partner_santa::SetSuit(PartnerSuit(c));
    if (!Together()) game::SetHeld(false);
    if (!game::CallsReady() || !Core()) return;
    g_loopback = c.coop_loopback;
    ScRules rules = MyRules(c);
    if (!blizzard) herd::Pack(core::CreaturesForTwo(c), c.creature_attacks != 0, rules.beasts);   // v123: the leader's creatures are both's
    scit_coop_set_rules(g_core, rules);
    if (!g_loopback && c.coop_local != g_local && g_status.state == 0) {   // switched between Steam and local
        g_local = c.coop_local;
        g_available = false;
        g_linkTried = false;
    }
    if (!g_loopback && !g_available) {
        if (!g_linkTried) { g_linkTried = true; g_available = wire::Init(); }
        if (!g_available) return;
    }
    // v16: Steam invites. "Join Game" / an accepted invite: join that friend. While I play alone (and let
    // friends in), Steam's "connect" presence makes "Join Game" show on me.
    if (!g_loopback && !g_local) {
        const bool open = c.coop_open || now < g_invitedUntil;
        scit_coop_set_open(g_core, uint8_t(open));
        uint64_t host = 0;
        while (steam::TakeJoinRequest(host)) {
            if (g_status.state == 3) { Log("a Steam join while playing together: ignored"); continue; }
            const std::string name = steam::NameOf(host);
            scit_coop_join(g_core, host, name.c_str());
            g_notice = "Joining " + (name.empty() ? std::string("your friend") : name) + "...";
            g_noticeUntil = now + 4.0;
            Drain();
        }
        static std::string s_connect = "?";
        const std::string want = (g_status.state == 0 && open) ? steam::ConnectString() : std::string();
        if (want != s_connect) {
            s_connect = want;
            steam::SetRichPresence("connect", want.c_str());
        }
    }
    // Received packets go to the core; it handles them in this frame.
    // v47: alone, Steam isn't asked at all: asking can wait for Steam's own work. A friend who joins shows up as a request to
    // connect (a callback), and from then on it is every picture. A connection stays open for a few minutes after playing
    // together, and a friend coming back over it makes no new request: so it goes on for that long.
    static double s_together = -1000.0;
    if (g_status.state != 0) s_together = now;
    if (!g_loopback && (g_local || now - s_together < 600.0 || steam::Wrote(600.0))) {
        performance::hitches::Step("Steam messages");
        std::vector<steam::Received> in;
        wire::Receive(kChanEvents, in);
        wire::Receive(kChanPresence, in);
        for (const auto& r : in) scit_coop_packet(g_core, r.from, uint8_t(r.is_friend), reinterpret_cast<const uint8_t*>(r.data.data()), uint32_t(r.data.size()));
        performance::hitches::Step("co-op");
    }

    bool inLevel = false;
    const ScWhere here = Here(inLevel);
    game::Vec3 feet{};
    const bool havePos = inLevel && game::GetPos(feet);
    // A new level (or the same one started again): read its shared elements.
    void* lvl = game::Level();
    if (!inLevel) {
        if (g_haveLevel) { scit_coop_clear_level(g_core); g_tracked.clear(); g_flags.clear(); moving::Forget(); herd::Forget(); }
        g_haveLevel = false;
        g_levelPtr = nullptr;
    } else if ((lvl != g_levelPtr || !Same(here, g_levelWhere) || !g_haveLevel || g_levelRun != game::LevelRuns()) && havePos) {
        if (lvl != g_levelPtr || !Same(here, g_levelWhere) || !g_haveLevel) g_levelStart = feet;   // put back, he may still stand where he was
        g_levelPtr = lvl;
        g_levelWhere = here;
        g_haveLevel = true;
        g_levelRun = game::LevelRuns();
        ScanLevel(here, g_levelStart);
    }
    if (g_haveLevel) ReadFlags();

    ScFrameIn in{};
    in.now = now;
    in.my_id = g_loopback ? 0 : wire::MyId();
    in.at = here;
    in.in_level = uint8_t(inLevel && g_haveLevel);
    in.in_menus = uint8_t(InMenus());
    in.feet = { feet.x, feet.y, feet.z };
    in.lives = -1;
    if (uint8_t* pl = game::Player()) {
        game::ReadF(pl + game::kPlayerYaw, in.yaw);
        float air = 0.f;
        in.airborne = uint8_t(game::ReadF(pl + game::kPlayerAirTime, air) && air > 0.f);
        float death = -1.f;
        in.dying = uint8_t(inLevel && game::ReadF(pl + game::kPlayerDeath, death) && death >= 0.f);
    }
    in.jump_held = uint8_t((shooter::On() ? shooter::JumpHeld() : moves::JumpHeld()) && !game::Held());
    in.paused = uint8_t(inLevel && (game::PauseWindow() || menu::IsOpen() || travel::ListOpen()));   // (never because this game waits: both would for ever)
    in.board = kScNone;
    void* actor = nullptr;
    if (ride::V3 on; inLevel && ride::Riding(actor, on)) {
        in.board = moving::Under(actor);
        in.board_at = { float(on.x), float(on.y), float(on.z) };
    }
    if (havePos) {
        game::Vec3 x{};
        float r = 0.f;
        if (modes::NearestExit(feet, x, r)) { in.has_gate = 1; in.gate = { x.x, x.y, x.z }; }
    }
    if (inLevel) {
        int32_t lives = -1;
        if (uint8_t* s = game::Session(); s && game::ReadI32(s + game::kSessLives, lives) && lives >= 0 && lives < 100) in.lives = lives;
        float f[3] = { feet.x, feet.y, feet.z }, ex[3] = {};
        if (havePos && modes::AtExitNow(f, ex)) { in.at_exit = 1; in.exit_pos = { ex[0], ex[1], ex[2] }; }
    }
    in.game_stamp = core::kKnownTimestamp_20230706;
    in.hard_version = scit::random::HardFingerprint() ^ (core::kDefinitive ? 0x5A17A055u : blizzard ? 0x0B1122A2u : 0u);   // the three mods don't play together
    in.loopback = uint8_t(g_loopback);
    std::string pose = rendering::partner_santa::MyPose();
    const int colour = kColourStep * std::clamp(c.suit_colour, 0, anim::skin::kSuitColours - 1);
    if (!inLevel) pose = std::string(1, char(kInMenus + colour + (core::kDefinitive ? menu::CastNow() + (heroes::Here(heroes::kRosso) ? 5 : 0) : 0)));
    else if (!pose.empty()) pose += char(colour + (core::kDefinitive ? heroes::Playing() : 0));
    in.pose = pose.empty() ? nullptr : reinterpret_cast<const uint8_t*>(pose.data());
    in.pose_len = uint32_t(pose.size());
    if (g_haveLevel) {
        const auto& mine = herd::Mine();                   // v123
        scit_coop_herd(g_core, mine.data(), uint32_t(mine.size()));
    }
    scit_coop_frame(g_core, &in, g_flags.data(), uint32_t(g_flags.size()));
    Drain();
    if (blizzard) {                                        // v125: how the creatures fight is the leader's
        shooter::duo::Rules r;
        const bool with = Active() && shooter::duo::Unpack(g_team.rules.beasts, r);
        core::PluginMain::Instance().SetDuo(with ? r.level : -1, r.balance, r.paths);
    }
    if (g_haveLevel) {
        ScBeast theirs[kScMostBeasts];
        herd::Show(theirs, Together() ? scit_coop_puppets(g_core, theirs, kScMostBeasts) : 0u);
    }
    if (Together() && g_status.partner_board != kScNone) moving::KeepUp(g_status.partner_board);
    const bool wait = Together() && g_status.partner_paused && !in.paused;
    if (wait != game::Held()) Log(wait ? "%s is in a menu: this game waits" : "the game goes on (%s)", g_status.name);
    game::SetHeld(wait);
    UpdatePartnerModel();
}

bool Available() { return g_core && (g_available || g_loopback); }
bool Active() { return g_core && g_status.state == 3; }
bool Together() { return Active() && g_haveLevel && g_status.partner_here; }
bool Waiting() { return game::Held(); }
bool AskRestart() {
    if (!Active() || !scit_coop_restart(g_core)) return false;
    Drain();
    return true;
}

void TellPartner(const ScTell& t) { if (Together()) scit_coop_tell(g_core, t); }
const ScTeam& TeamNow() { return g_team; }
bool Leading() { return !Active() || g_status.leader; }
bool Fell(const game::Vec3& safe) {
    if (!Active() || !scit_coop_fell(g_core, { safe.x, safe.y, safe.z })) return false;
    scit_coop_team(g_core, &g_team);   // in the bubble from this moment on
    return true;
}
void Bounced() { if (Active()) scit_coop_bounced(g_core); }
uint8_t* ElementAt(uint32_t index) {
    Tracked* t = Find(index);
    return t ? t->elem : nullptr;
}
bool ElementPlace(uint32_t index, game::Vec3& at) {
    Tracked* t = Find(index);
    if (t) at = t->pos;
    return t != nullptr;
}
std::string PartnerName() { return g_status.name; }
std::string RideText() {
    ride::Frame f;
    if (!g_shown.have || g_shown.board == kScNone || !moving::Drawn(g_shown.board, f)) return {};
    char b[160];
    const ride::V3 want = f.World(g_shown.on);
    std::snprintf(b, sizeof b, "piece %u: drawn %.3f m from their place on it, by their own word %.3f m (%.2f %.2f %.2f)", g_shown.board, ride::Len(g_shown.at - want), ride::Len(g_shown.sent - want),
                  g_shown.at.x, g_shown.at.y, g_shown.at.z);
    return b;
}

std::wstring StatusText() {
    if (!Available()) return g_local ? L"Local co-op: no free port" : L"Steam not available";
    const std::wstring name = Wide(g_status.name);
    switch (g_status.state) {
    case 1: return L"Inviting " + name + L"...";
    case 2: return L"Joining " + name + L"...";
    case 3: return L"Playing with " + name + (g_status.leader ? L" (you lead)" : L"");
    default: return g_local && !g_loopback ? L"Local co-op (this PC): " + Wide(net::local::MyName().c_str()) : L"Not playing together";
    }
}

namespace {
// v16: on Steam every online friend (those in this game first); locally the other copies.
const std::vector<steam::Friend>& Friends() {
    static const std::vector<steam::Friend> none;
    if (!g_available || g_loopback) return none;
    return g_local ? wire::FriendsInGame(g_now) : steam::OnlineFriends(g_now);
}
std::vector<std::pair<uint64_t, double>> g_steamInvited;   // Steam invites sent (id, when)
bool SteamInvitedRecently(uint64_t id) {
    for (const auto& [who, at] : g_steamInvited) if (who == id && g_now - at < 120.0) return true;
    return false;
}
bool InvitesMe(const steam::Friend& f) { return f.coop == "invite:" + std::to_string(wire::MyId()); }
} // namespace

// v16: four while an invite or join is pending (its Cancel row takes the eighth line).
int FriendCount() { return Active() ? 0 : std::min(g_status.state == 0 ? 5 : 4, int(Friends().size())); }
int SessionState() { return int(g_status.state); }
std::wstring FriendName(int i) {
    const auto& f = Friends();
    if (i < 0 || size_t(i) >= f.size()) return std::wstring();
    std::string plain;
    for (unsigned char ch : f[size_t(i)].name) {
        if (plain.size() >= 20) break;
        if (ch >= 0x20 && ch < 0x7F) plain += char(ch);
        else if (ch >= 0xC0) plain += '?';
    }
    return Wide(plain.empty() ? std::string("Friend") : plain);
}
std::wstring FriendAction(int i) {
    const auto& fs = Friends();
    if (i < 0 || size_t(i) >= fs.size()) return L"";
    const steam::Friend& f = fs[size_t(i)];
    if (g_status.partner == f.id && g_status.state == 1) return L"Invited - waiting";
    if (g_status.partner == f.id && g_status.state == 2) return L"Joining...";
    if (InvitesMe(f)) return L"Join";
    if (f.coop.rfind("with:", 0) == 0) return L"Busy";
    if (!f.in_game) return SteamInvitedRecently(f.id) ? L"Invite sent" : L"Invite";
    return L"Invite";
}
bool FriendInGame(int i) {
    const auto& fs = Friends();
    return i >= 0 && size_t(i) < fs.size() && fs[size_t(i)].in_game;
}
bool FriendInvitesMe(int i) {
    const auto& fs = Friends();
    return i >= 0 && size_t(i) < fs.size() && InvitesMe(fs[size_t(i)]);
}
bool CanSteamInvite() { return g_available && !g_loopback && !g_local && !Active() && steam::OverlayAvailable(); }
void SteamInvite() {
    if (!CanSteamInvite()) return;
    g_invitedUntil = g_now + 600.0;
    if (!steam::OpenInviteOverlay()) {
        g_notice = "The Steam overlay didn't open: your friend can pick Join Game on you in Steam";
        g_noticeUntil = g_now + 6.0;
    }
}
bool Local() { return g_local && !g_loopback; }
std::string MyName() {
    std::string out;
    for (unsigned char ch : wire::NameOf(wire::MyId())) {
        if (out.size() >= 20) break;
        if (ch >= 0x20 && ch < 0x7F) out += char(ch);
        else if (ch >= 0xC0) out += '?';
    }
    return out.empty() ? "You" : out;
}
bool PartnerInLevel() { return Active() && g_status.partner_known && g_status.partner_in_level; }
bool PartnerHasRosso() {
    static bool s_last = true;
    if (!Active()) return s_last = true;
    const int tag = g_status.partner_tag;
    if (tag >= kInMenus && tag < 2 * kInMenus) s_last = TagWho(tag) >= 5;
    return s_last;
}
int PartnerCast() {
    static int s_last = -1;
    if (!core::kDefinitive || !Active()) return s_last = -1;   // (the other editions have one hero, in the look each player chose for their own screen)
    const int tag = g_status.partner_tag;
    const int who = TagWho(tag);
    if (tag >= kInMenus && tag < 2 * kInMenus) s_last = who % 5;
    else if (g_status.partner_in_level && tag < kInMenus && who < heroes::kHeroes) s_last = who == heroes::kClassicSanta ? 0 : who == heroes::kRosso ? 3 : who == heroes::kRossoPlus ? 4 : s_last < 0 || s_last > 2 ? 1 : s_last;
    return s_last;
}
int PartnerSuit(const core::ModConfig& c) {
    static int s_last = 0;
    if (!Active()) s_last = 0;
    else if (g_status.partner_tag < 2 * kInMenus) s_last = std::min(TagColour(g_status.partner_tag), anim::skin::kSuitColours - 1);
    const int mine = core::kDefinitive && menu::CastNow() >= 3 ? -1 : c.suit_colour;   // (Rosso has no suit)
    return s_last != mine ? s_last : mine == 1 ? 2 : 1;
}
void PickFriend(int i) {
    const auto& fs = Friends();
    if (i < 0 || size_t(i) >= fs.size() || !Core()) return;
    const steam::Friend f = fs[size_t(i)];
    if (InvitesMe(f)) {
        scit_coop_join(g_core, f.id, f.name.c_str());
    } else {
        scit_coop_invite(g_core, f.id, f.name.c_str());
        // v16: also a real Steam invite: a message with "Join" that starts the game for them if needed.
        if (!g_local && steam::InviteToGame(f.id)) g_steamInvited.push_back({ f.id, g_now });
    }
    Drain();
}
bool CanLeave() { return g_status.state != 0 && !g_loopback; }
void Leave() {
    if (!Core()) return;
    scit_coop_leave(g_core);
    Drain();
}

bool CanGoToPartner() {
    bool inLevel = false;
    const ScWhere here = Here(inLevel);
    return Active() && inLevel && g_status.partner_known && g_status.partner_in_level && Same(g_status.partner_at, here);
}
// v124: the last solid ground the partner stood on, and a place beside them with a floor of the same height and no wall between. They may be in the
// middle of a jump, or in a bubble over a pit: whoever went there fell too.
// The last few of these are kept: where a creature stands now, an earlier one is taken.
struct Beside { std::vector<game::Vec3> at; uint32_t run = 0; ScWhere level{}; } g_beside;
bool BesideNow() { bool in = false; const ScWhere here = Here(in); return in && g_beside.run == game::LevelRuns() && Same(g_beside.level, here); }
void WatchPartner(void* controller) {
    static uint32_t step = 0;
    if (++step % 10 || !CanGoToPartner() || !game::ray::Usable() || g_status.partner_board != kScNone) return;
    game::Vec3 p{ g_status.partner_pos.x, g_status.partner_pos.y, g_status.partner_pos.z };
    game::ray::Hit h;
    const auto floor = [&](float x, float z, float& y) {   // solid, nearly flat, about as high as they stand
        if (game::ray::Cast(controller, x, p.y + 0.8f, z, 0.f, -1.f, 0.f, 1.3f, h) != 1 || h.ny < 0.9f) return false;
        y = p.y + 0.8f - h.dist;
        return true;
    };
    if (g_team.partner_down) {     // a bubble floats: what it is over
        if (game::ray::Cast(controller, p.x, p.y + 0.8f, p.z, 0.f, -1.f, 0.f, 9.f, h) != 1) return;
        p.y += 0.8f - h.dist;
    }
    game::Vec3 at = p;
    if (!floor(p.x, p.z, at.y)) return;
    float kill = 0.f;              // what lies below the level is no ground: he would die there
    if (auto* world = static_cast<uint8_t*>(game::World()); world && game::ReadF(world + game::kWorldKillHeight, kill) && at.y < kill + 1.5f) return;
    bool room = false;
    for (int k = 0; k < 8 && !room; ++k) {
        const float a = 0.785398f * float(k), dx = std::cos(a), dz = std::sin(a);
        float y = 0.f, edge = 0.f;
        if (game::ray::Cast(controller, p.x, p.y + 0.9f, p.z, dx, 0.f, dz, 1.9f, h) != 0) continue;
        if (!floor(p.x + 1.3f * dx, p.z + 1.3f * dz, y) || !floor(p.x + 1.8f * dx, p.z + 1.8f * dz, edge)) continue;
        at = { p.x + 1.3f * dx, y, p.z + 1.3f * dz };
        room = true;
    }
    if (!room && g_team.partner_down) return;   // (where they stand themselves he can stand too; under a bubble there may be a ledge as narrow as a branch)
    if (!BesideNow()) { bool in = false; g_beside = { {}, game::LevelRuns(), Here(in) }; }
    auto& all = g_beside.at;       // the newest last; one within two metres of it takes its place
    if (!all.empty() && std::hypot(all.back().x - at.x, all.back().y - at.y, all.back().z - at.z) < 2.f) all.back() = at;
    else all.push_back(at);
    if (all.size() > 12) all.erase(all.begin());
}
void GoToPartner() {
    if (!CanGoToPartner()) return;
    const auto& all = g_beside.at;
    const bool solid = g_status.partner_board == kScNone && BesideNow() && !all.empty();
    const auto quiet = std::find_if(all.rbegin(), all.rend(), pit::Quiet);
    const game::Vec3 place = !solid ? game::Vec3{} : quiet != all.rend() ? *quiet : all.back();
    if (!solid && g_team.partner_down) {   // over a pit, and never seen to stand: their bubble comes here by itself
        g_notice = std::string(g_status.name) + "'s bubble is on its way to you";
        g_noticeUntil = g_now + 4.0;
        Log("travel to %s: no ground known there", g_status.name);
        return;
    }
    const game::Vec3 to = solid ? game::Vec3{ place.x, place.y + 0.2f, place.z } : game::Vec3{ g_status.partner_pos.x, g_status.partner_pos.y + 1.0f, g_status.partner_pos.z };
    Log("travel to %s (%s, %.1f %.1f %.1f; they are at %.1f %.1f %.1f%s): %s", g_status.name, solid ? quiet != all.rend() ? "beside them, on solid ground" : "beside them, a creature is near" : "where they are",
        double(to.x), double(to.y), double(to.z), double(g_status.partner_pos.x), double(g_status.partner_pos.y), double(g_status.partner_pos.z), g_team.partner_down ? ", in a bubble" : "", game::Teleport(to) ? "done" : "failed");
}

namespace {
void StepAside(float flat) {
    static bool together = false;
    static uint32_t runs = 0;
    if (Together() && (!together || runs != game::LevelRuns())) g_asideUntil = g_now + 6.0;
    together = Together();
    runs = game::LevelRuns();
    if (!together || g_now > g_asideUntil || Leading() || flat > 0.5f || !shooter::Playing() || g_team.me_down || g_team.partner_down) { g_sameSince = -1.0; return; }
    if (g_sameSince < 0.0) g_sameSince = g_now;
    if (g_now - g_sameSince < 0.4 || !BesideNow() || g_beside.at.empty()) return;
    const game::Vec3& to = g_beside.at.back();
    if (std::hypot(to.x - g_status.partner_pos.x, to.z - g_status.partner_pos.z) < 1.f) return;   // no room there: he is not drawn to the other, that has to do
    g_asideUntil = -1.0;
    GoToPartner();
}
} // namespace

View Get() {
    View v;
    ScVec3 p{};
    if (!Active() || !scit_coop_view(g_core, &p)) return v;
    v.show = true;
    v.model = rendering::partner_santa::DrewPartner();
    if (g_shown.have && g_now - g_shown.t < 0.1) p = { float(g_shown.at.x), float(g_shown.at.y), float(g_shown.at.z) };   // v122: as drawn
    v.x = p.x; v.y = p.y; v.z = p.z;
    v.name = g_status.name;
    if (ScPartner full{}; scit_coop_partner(g_core, &full)) v.yaw = full.yaw;
    v.holds = g_holds && v.model;
    std::copy_n(g_grip, 3, v.grip);
    game::Vec3 me{};
    if (game::GetPos(me)) {
        const float dx = me.x - p.x, dy = me.y - p.y, dz = me.z - p.z;
        v.distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    return v;
}

std::string Notice(double now) {
    if (game::Held()) return std::string(g_status.name) + " paused the game";   // v122
    return now < g_noticeUntil ? g_notice : std::string();
}

} // namespace scit::gameplay::coop
