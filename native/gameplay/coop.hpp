#pragma once
// v11 online co-op, first batch (docs/COOP.md steps 2-3): two Steam friends play the same level, each with
// their own Santa, and see each other; presents and checkpoints are shared.
//
//  - Session: Mod Options -> Co-op lists the Steam friends playing the game. "Invite" sets our rich presence
//    to "invite:<their id>" and sends Hellos; on their side the row says "Join". Joining sends a Hello back;
//    both check the game build and the Hard levels' version. The inviter leads.
//  - Level sync: when the leader is in a level and the partner is in the game's menus, the partner's game
//    starts the same level (desk command 0xE; a Hard chapter is put in the episode-6 slot first).
//  - Presence (20 Hz, unreliable): the partner drawn at their place through the world camera.
//  - Shared progress (reliable): a present one picks up is collected and counted for both (the game's own
//    counter and HUD); a checkpoint one reaches is reached for both, and moves the other's respawn point
//    there if it is further along the level.
//  - v122: both start a level again together, wait for each other in menus, tell each other what is taken already when one
//    comes later, and keep the platforms in step (gameplay/moving.*, crates/coop/src/together.rs).
//  - v123: the creatures are both's: each belongs to the player it is after, the other game shows it (gameplay/herd.*,
//    crates/coop/src/herd.rs), and how they behave is the leader's choice.
//  - v125: Blizzard for two (shooter/duo.inc): the same, with rules of its own; out of health is frozen until the friend thaws him.
//  - Story mode only while connected (no ranks or records).
//
// coop_loopback = true (scit-enhanced.toml) plays with yourself: what you send comes back a second later,
// 2 m to the side, as a partner (tests everything but Steam). Game thread only (the frame).
#include <cstdint>
#include <string>

#include "game/game_api.hpp"
#include "net/scit_coop.h"

namespace scit::core { struct ModConfig; }

namespace scit::gameplay::coop {
// The Definitive edition: a level of 2002 travels as chapter 1-3, level 1-4 and 200 + its number in the place of the extra chapter.
constexpr int kOldMark = 200;

void Frame(const core::ModConfig& at, double now);

bool Available();        // Steam co-op works here (or loopback)
bool Active();           // playing with someone now
bool Together();         // v122: and the partner is in this run of this level
bool Waiting();          // v122: they are in a menu there, so this game waits (game::Held)
bool AskRestart();       // v122: Restart was chosen: true = the leader's game was asked for it, and this one follows

// The Co-op page.
std::wstring StatusText();
int FriendCount();
std::wstring FriendName(int i);
std::wstring FriendAction(int i);   // "Invite", "Join", "Invited", ...
void PickFriend(int i);
bool FriendInGame(int i);        // v16: playing this game now (else only online on Steam)
bool FriendInvitesMe(int i);
bool CanSteamInvite();           // v16: Steam's friend picker (overlay) can open
void SteamInvite();              // opens it; whoever accepts may join for the next ten minutes, also with "Friends can join" off
std::string MyName();            // for the lobby, in letters the game's font has
bool PartnerHasRosso();          // the same: his old game was added there (true until it is known)
int PartnerCast();               // the Definitive edition: who the partner plays as (rendering/portraits.hpp), -1 not known yet
int PartnerSuit(const core::ModConfig& c);   // the colour the partner's suit is shown in: their own, or another one when it is mine as well
bool PartnerInLevel();
bool Local();                    // v15: two copies on this PC (no Steam)
int SessionState();              // 0 alone, 1 inviting, 2 joining, 3 together
bool CanLeave();
void Leave();
bool CanGoToPartner();   // in the same level
void GoToPartner();
void WatchPartner(void* controller);   // from inside Santa's own move: remembers solid ground beside the partner, to be put there

// For the overlay: the partner, where to draw them.
struct View {
    bool show = false;
    bool model = false;   // v14: drawn as a Santa (then no arrow over them, only the name)
    float x = 0, y = 0, z = 0;
    std::string name;
    float distance = 0;
    float yaw = 0;        // v125: which way they look
    bool holds = false;   // both hands on a weapon, and where that is
    float grip[3] = {};
};
View Get();
// v18 the Team style (gameplay/team.*).
void TellPartner(const ScTell& t);                 // v123: herd.cpp
const ScTeam& TeamNow();                    // the rules in force and where things stand
bool Leading();                             // my settings count (alone, or leading)
ScRules MyRules(const core::ModConfig& own); // v125: how two play as my settings have it, in this edition
bool Fell(const game::Vec3& safe);          // true: a bubble takes Santa
void Bounced();
uint8_t* ElementAt(uint32_t index);         // a shared element of this level (null: none)
bool ElementPlace(uint32_t index, game::Vec3& at);
std::string PartnerName();
std::string RideText();                     // for the developer check: the piece they are on, and how far from their place on it they are drawn
std::string Notice(double now);   // a short notice ("Bob joined", ...), empty when none

} // namespace scit::gameplay::coop
