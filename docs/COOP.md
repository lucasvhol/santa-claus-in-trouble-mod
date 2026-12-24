# Online co-op: design

Goal: two players (Steam friends) play the same level together, each with their own Santa, sharing presents,
checkpoints, creatures, lives and the level's end. Status (v13): steps 1-4 are in, not yet tested with two
players. Step 1 is the marker (the Time Attack ghost, `gameplay/ghost` + `rendering/world_camera`).

## v13 architecture: a Rust core, a thin C++ shell

The original game stays the engine. The co-op rules are a "sans-IO" Rust library, `crates/coop`
(`scit_coop.lib`, i686, static CRT, linked into `d3d9.dll`). It never touches game memory or Steam:

- **Into the core, each frame** (`gameplay/coop.cpp`): the level and where Santa is, whether he's in the
  menus, his position, yaw, air time and lives (session +0x50), whether he stands in an exit
  (`modes::AtExitNow`), and bit 0 of every shared element's flags. The shared elements are presents (6),
  checkpoints (10), creatures (9/13/16/18, animated 12) and extra lives (11), keyed by element index. The game's
  packets go in too.
- **Out of the core: commands.** Send bytes (reliable on channel 1, presence unreliable on 0), set the rich
  presence, accept or close a session, collect a present, mark an element, move the respawn point, start a
  level, teleport, set lives, play a sound, show a notice, log.
- **Steam stays in C++** (`net/steam_link`, the game's own steam_api.dll, polled). The Rust side only sees bytes,
  so `crates/coop-sim` can put a fake network in its place.
- **`coop_loopback = true`** is handled in the core: your own messages come back a second later, 2 m to the side.
- **The ABI** is in `native/net/scit_coop.h` (mirrors `src/ffi.rs`). `scit_coop_abi` checks the struct sizes
  at start, and every entry point catches panics. After a panic co-op stops and the game goes on.

### Rules (crates/coop/src/core.rs)
- **Session**: invites go through rich presence (`invite:<id>`, `joining:<id>`, `with:<id>`). Each side sends a
  Hello every second until it gets one. The Hellos compare the game build, the Hard version and the rules
  version. Either side can refuse with a Bye. A join gives up after 30 s; a connection is lost after 12 s of
  silence. The inviter leads.
- **Follow**: from the menus, the partner's game starts the leader's level, retrying every 6 s. Hard chapters
  are put in the slot first. A Random level can't be followed.
- **Elements**: an element is sent when its bit 0 turns on (a rising edge only, so the game's respawn
  restores aren't sent). The receiver matches it by index, then checks the place (present 1.5 m,
  checkpoint 12 m, creature 60 m). If the index doesn't match, it takes the nearest element of that kind.
  A present is collected and counted. A creature or extra life is marked. A checkpoint is marked, and moves
  the respawn point only if it is further along the route than my own furthest.
- **Lives**: one pool. The partner sends `LifeDelta`; the leader applies it and sends `LifeCount`. Whenever
  the partner enters a level, the leader sends the count again. The pool never sets anyone below 1, and never
  raises a game that is already over.
- **Level end**: reaching an exit sends `LevelEnd`. The other player is teleported 0.3 m above that exit, so
  their own game finishes the level. It is sent once per level, and a level end that came in isn't sent back.

### Team style (v18, crates/coop/src/team.rs, gameplay/team.*)
- **Protocol 4, rules version 2**: older versions can't connect. Presence also carries "in a bubble", "dying" and
  the bubbles used. New reliable messages: Rules (leader to partner), Free, BothDown, Bounce.
- **Bubble**: before Santa dies the proxy calls `scit_coop_fell`; 1 means a bubble took him. The core moves the
  bubble (up for 1 s, then after the partner, 2.5 m short). The rescuer's game decides the rescue: on the ground,
  within 1.3 m of the bubble as it sees it, after 1.2 s. It sends Free with its own place.
- **Both down**: the one who really dies runs the game's own death and sends BothDown; the other goes to the
  checkpoint without paying. If both are in bubbles (the same moment), the leader's game dies.
- **Limit**: each side counts its own bubbles in the level; the partner's count comes with Presence.
- **Twins**: both sides pick them from the same level list (a present with another within 6 m, at least 15 m from
  the start and each other, farthest first). The log lists them per level ("twin presents: ...").
- **Exit**: the proxy stops Santa 1 m outside the trigger, so up to 7 m from its centre; it opens with both
  within 10 m. Coming from above puts him back on the last safe ground.
- "Partner here" = same level and heard within 4 s. Otherwise everything is open.

### In step (v122, crates/coop/src/together.rs, gameplay/moving.*)
Tried with two copies on one PC (`SCIT_CHECK="coop <chapter> <level>"`, `native/menu/coop_check.inc`), not yet between two PCs.
- **Protocol 6, rules version 3**: older versions can't connect.
- **Runs**: every start of a level is a run with its own number, given by the leader; `Where` carries it, so messages of the run before count for
  nothing. A follower in the same level takes the leader's number. When it changes, the leader has started again and the follower does too
  (`Restart`), unless their own start is less than 6 s old (a game over sends both back). Restart at the follower's asks the leader (`AskRestart`), whose
  game does it. The proxy knows by `game::LevelRuns` that a level was put back: neither its place in memory nor its number changes.
- **Catching up**: when two players meet in a run, both send what is taken there (`Taken`, answered once) and the last checkpoint with where they stood.
  Before, a present found while the other one still loaded was lost to them.
- **Pause**: Presence says "in a menu". The other game is held then (`game::Held`): it goes on with next to no time (1e-5 s a picture), so its own pause
  menu still opens, and it takes no input. A game that is only held never says so itself, or both would wait for ever. It ends when they are not heard
  for 4 s.
- **Moving pieces**: both games move them by state + time, so they stay in step once they are. Every second the leader sends how all stand (`Moving`: place
  or timer, speed, direction; up to 200 in a message, 15 bytes each), and the one who rides a piece sends that one, which is theirs then. Mine is put right
  when it is 0.6 s off, or 0.15 s twice the same way (`moving_math.hpp`). Measured: 0.05 to 0.3 m apart on platforms, 0.08 s for hammers and pushers.
- **On a piece**: Presence carries the piece they stand on and where on it. They are drawn there, on the piece as it stands in this game: 0.2 m off at
  most, for a moment, against 0.8 m. A platform that only goes under a player (`Mover_*_Auto`) goes here too while they are on it (+0x90).
- **A fall** puts all pieces back to their start in the game of who fell (0x453EC1). Playing together that is left out for the moving ones.
- **Blizzard** has no co-op yet and runs nothing of this. Before v122 it offered "Join Game" in Steam all the same.

### Creatures (v123)
`crates/coop/src/herd.rs`, `native/gameplay/herd.*`. Protocol 7, rules version 4.
- **Whose it is.** A creature that is after a player (off its path, a raven in its dive, a penguin that slides at them) belongs to that player's game: only
  there it thinks, and only there it meets the one it is after. That game tells 20 times a second where it is and what it is at (`Herd`: place, turn, a few
  bits, the pace of its animation; unreliable, at most 32). The other game shows a **puppet**, 0.12 s in the past like the partner. When both games let it
  notice their player at the same moment the leader's word counts: the follower's lets go of it.
- **Given back** when it is on its path again (`Walks` with `freed`: how it goes on). Messages older than that count for nothing. Not a word for 1.5 s: its owner is gone,
  it goes on along its path as it was here.
- **On their paths** all creatures walk by state + time in both games. Once a second the leader sends how (`Walks`, 53 bytes each, 80 in a message). The follower's come in
  step by their speed until the next point of the path (0.12 s off or more, twice the same way), or are put there (0.7 s off).
- **Its touch** (v126, `herd::OnlyPasses`): one that is after the partner hurts here while it charges or strikes, not while it runs or gets ready: its sign was for them.
  Measured with simulated players past three creatures (hits for each, watching the signs): Nosy 0.03 alone, 0.05 for two (it was 0.09, and 0.15 with one behind the
  other); Naughty about half of what one player gets.
- **The leader's rules** (`Rules`, 16 bytes more: `herd::Pack`): how they act, speed, health, own attacks, all for both. `herd::Rules()` is what the rest of the mod asks;
  alone it is the player's own settings. Nightmare and the old Adventure modes stay for one.
- **What is seen counts.** A puppet touches, warns, can be parried and be hit like any other (`creature_ai` answers for puppets by their bits). A hit is counted in both games
  and told (`Tell`), so a creature with more health has the same left in both; its owner makes it stagger. After a hit a puppet is harmless for half a second, until its own
  game has heard.
- **Attacks.** What one player's creatures do to the ground (rings of snow, icicles, fire, quills, rolling snowballs) and every snowball they throw is told once and made in the other
  game too, where it hits whom it meets. A snowball that one of them hits back flies back in both. The creature waits before it does the same in the other game, and near the
  partner the other creatures wait their turn.
- **A fall** no longer sends creatures home at once, in either game: those after the one who fell walk back.
- Elements are now named by their place in the level's own array (the level file's order), not by the order in which this game lists them.
- **Measured** with two copies on one PC (1-4, 2-2, 3-2, 3-4, 4-3, 5-1): on their paths half of the time under 0.03 m apart; one that is after somebody 0.1 to 0.3 m (0.12 s of
  its way), a diving raven or a sliding penguin 1 to 2 m. Never tried between two PCs.
- The check: `SCIT_CHECK="coop <chapter> <level> herd [nosy|naughty] [restart|fight [throw]]"`: they go before three creatures, alone and together; `restart`: the leader starts the
  level again meanwhile; `fight`: both stay with the same creature, 17 s each, and lose nothing; `throw`: three that throw.

### Still open
- Both start a level on the very same spot, one inside the other.
- A creature that gives up on one player walks home before it notices the other.
- Yetis turn to the player of the game they are drawn in; only what they throw is the same.
- Not yet seen in game: whether writing lives at session +0x50 updates the HUD, whether a creature marked with
  bit 0 really stops, and level end in vanilla levels with no exit element (`modes` reads exits from the
  level file there).
- v14: the partner is drawn as a second Santa (`rendering/partner_santa`), not built through the game's
  character code. Every Santa draw (`DrawIndexedPrimitive` of 8426 vertices / 14796 triangles or 202 / 360,
  in every pass) is issued once more with the partner's bones over the bone register block (the frame's last
  upload of 120 or more registers; layout from `santa_skin::DetectLayout`) and a suit of another colour at the stage
  holding the 2048 x 2048 colour texture. Afterwards the registers and the texture are put back from a mirror
  of the vertex shader constants. World-space bones are placed by a rigid move (feet + yaw). For
  model-space bones, the world matrix beside them is moved instead. (The colour: see *Play Together, the page*.) Presence carries the pose
  (`santa_skin::EncodePose`, 770 bytes); the core's trail keeps it with yaw, and the two samples around
  the draw time are blended.

v10 puppet research: the game has a static Santa decoration (element 356 `DECO_Santa_Claus`,
`santa_claus_deco_01.crf`, scaling 7.5: a large statue), not a second player model. The player's model is
named only in the player settings (`Resource "santa_claus_01.crf"`, `AnimationPrefix "santa_claus_"`), so a
second animated Santa needs the game's character construction located in the exe (not done). The marker is
what a partner looks like until then.

## What the game gives us

- **Transport**: the game ships Valve's `steam_api.dll` (it already uses Steam for leaderboards). That DLL exports
  `SteamAPI_SteamNetworkingMessages_SteamAPI_v002` (connectionless, reliable or unreliable messages to a Steam
  ID, NAT traversal and relay included), `SteamAPI_SteamMatchmaking_v009` (lobbies) and `SteamAPI_SteamFriends_v017`
  (invites, the overlay's "Join game"). No servers, no port forwarding, no extra DLLs.
- **A single-player engine**: one player object `[world+0x1B0]`, one PhysX character controller, one camera.
  Enemies, presents and checkpoints are level elements the mod can already read and change (flags bit 0 =
  collected / reached).
- **Hooks already in place**: the physics move (CCT), the camera update, the controller input, Game::Update
  (pause), teleport, effects and sounds.

## Approach: "partner Santa" (each game runs its own simulation)

Lock-step or full state sync of a PhysX game we don't own is not realistic. Instead each player runs their own
game normally; the mod sends what matters and shows the other player.

### Phase A: see each other, share progress
1. **Session**: host creates a Steam lobby (friends-only), the friend joins from the Steam overlay or the mod's
   menu. Both must be in the same level: the host picks the level, the guest's mod loads it (the game's
   level-select command still has to be located).
2. **Presence**, 20 Hz unreliable: position, yaw, velocity, air time, animation state id + time, dash / stomp
   flags. ~40 bytes per message, ~1 KB/s.
3. **Partner Santa**: drawn with interpolation (100 ms buffer). **Key research item**: spawning a second Santa
   model as a puppet: instantiate the player's mesh / animation set without a controller (the element spawn path
   the level loader uses), drive its transform and animation each frame. **Fallback** if that proves too fragile:
   the partner as an overlay marker in the game's art (name plate + arrow at the screen edge); that needs the
   view-projection capture the old santa-patcher had (to be ported).
4. **Shared progress**, reliable events: present collected (element index), checkpoint reached, enemy killed. The
   receiver applies them with the same element-flag writes the mod already uses (and plays the pickup effect).
   The host is authoritative on conflicts.
5. **Checkpoint travel to the partner**: "Travel to partner" in the travel list (teleport to their position).

### Phase B: play together
6. **Enemies**: host-authoritative. The host sends the positions of enemies within 40 m of the guest at 10 Hz;
   the guest's mod overrides its enemies' transforms (their AI stays idle via the element flags). Kills are events.
7. **Lives and failure**: a fallen player respawns at the partner's last checkpoint; the level ends when either
   reaches the exit (both get the result screen).
8. **Camera**: unchanged per player (each sees their own Santa); optional "keep partner in view" widening.

### Risks
- The puppet spawn (item 3) is the unknown that decides how good it looks; budget a research spike first.
- Timing: the game steps physics at a fixed 60 Hz without interpolation; remote motion must be interpolated in
  render time.
- Leaderboards must be off in co-op (the mod's leaderboard guard already marks gameplay changes).
- Both players need the same game build (TimeDateStamp check) and mod version (sent in the lobby data).

## Plan and effort
| Step | Content | Effort |
|------|---------|--------|
| 1 | Ghost replay, local only (record / replay a run as a marker, then as a puppet) | M–L: proves the puppet without networking |
| 2 | Steam lobby + messages wrapper (load the flat API from steam_api.dll at runtime) | M |
| 3 | Phase A (presence, partner Santa, shared presents / checkpoints) | L |
| 4 | Phase B (enemies, lives, level end) | L |

Start with step 1 (the ghost replay in `docs/ROADMAP.md`): it is useful on its own and answers the key risk.

## Local co-op for testing (v15)
`coop_local = true` swaps Steam for `net/local_link`: UDP on 127.0.0.1, the first free port of 27450-27453,
a beacon a second (id, name, "scit_coop" presence) to the other ports, so the same invite/join flow works.
`gameplay/coop.cpp` calls through a small `wire` table (Steam or local). `core/instance` tells the copies
apart (mutex): the second one redirects save files to `*.p2` (CreateFileA/W IAT hooks), logs to
`scit-enhanced.2.log` and never saves the toml. The local link has no resend: on one PC nothing is lost
unless the 1 MB receive buffer overflows.

## Steam invites (v16)
- While co-op is available and I play alone with "Friends can join" on, rich presence `connect` is
  `+scit_join <my id>`: Steam shows "Join Game" on me and its invites carry that string.
- `steam_link` registers two callback objects (laid out as the SDK's CCallbackBase) with
  `SteamAPI_RegisterCallback`; the game's own `SteamAPI_RunCallbacks` dispatches them:
  GameRichPresenceJoinRequested_t (337) and NewUrlLaunchParameters_t (1014). A game started by an
  invite finds `+scit_join` on its command line or in `GetLaunchCommandLine`.
- v34: a joiner's first message only arrives once the host accepts the connection, so `steam_link` also answers
  SteamNetworkingMessagesSessionRequest_t (1251), for friends only. Every packet goes to the core with the sender
  Steam names (`SteamNetworkingMessage_t::m_identityPeer`); one whose own header says otherwise is dropped, and a
  join from someone who isn't a friend is ignored. Protocol 5: Hello carries the mod version, `Refuse` the reason.
- The joiner calls the core's `join(host)`. The host's core, idle and open, takes a Hello from someone it
  didn't choose as a join: it leads, asks the proxy for the name (`Cmd::WhoIs`) and greets "<name>
  joined you". Busy or closed: it answers Bye, and the joiner is told.

## The lobby (2026-12-22)
- No friend list any more (it stays only for two copies on one PC, `coop_local`): Steam's invite dialog, or *Join Game* in Steam.
- `SteamInvite()` lets friends in for ten minutes whatever `coop_open` says (it used to refuse the friend one had just invited).
- `InMenus()` is true while the mod's own menu is open too, and `StartLevel` / `StartShared` close it: a partner waiting on the Co-op page follows.
- The pose travels outside levels as well; in the Definitive edition it is then one byte, 100 + the hero as `portraits::Who` counts, which
  the core hands back as `partner_tag`. The packets are the same as before (protocol 5).
- `CoopTick()` (native_menu.cpp) opens the lobby in the main menu when a connection is made.

## Play Together, the page (2026-12-24, v124)
The lobby is a page of its own now, in the frame of the other screens of Rewrapped and of Deluxe (the lists Co-op / Co-op style / Together are only
left for the joined edition).
- `menu/together.hpp`: places, focus ids from 600 on, `At` and `Step`; plain data, tested by `TestTogether`. `menu/together.inc`: `TogetherNow()` (where things
  stand), `FillTogether`, `ChangeTogether`, `PressTogether`. `overlay/overlay_together.inc` draws it.
- The screens: `front::kTogether` (Rewrapped) and `book::kTogether` (Deluxe). Both hand `At` / `Step` on to together.hpp. It is opened from the main menu's
  Co-op button, by `CoopTick()`, and by the box *Playing Together* of the pause menu; Back leads to where it was opened.
- The leader's button is *Choose a Level*: the level screens as always, with the friend on Before You Go. The follower waits there; their own Start and
  Continue lead back to the page. While together the pause menu has *Go to <friend>* in the place of *Back to Checkpoint*.
- **Where the friend's figure is** (v125, all editions): `skin::SpaceOf`. The bones are the model's own, placed by the matrix at c0; near the level's zero point,
  where every level begins, they had been taken for places in the world, and the friend was drawn in pieces in the place of the one who looks.
- **The suit's colour travels** in the pose's last byte: 10 x the colour, in Deluxe plus the hero, and 100 more in the menus.
  `PartnerSuit()` gives another colour when both wear the same one. `partner_santa.cpp` paints the partner in it (`SetSuit`).
- `GoToPartner()`: `WatchPartner()` looks from inside Santa's own move (rays) for solid ground beside the partner (or under their bubble) and keeps
  the last twelve places; he is put at the newest with nothing dangerous near it (`pit::Quiet`). On a moving piece it is still where they are, and with
  their bubble over a pit he stays: it comes to him. (`game::Teleport` itself put him through a floor when the place was less than 0.3 m above it:
  `SCIT_CHECK="near"` measures that and the rescue from a pit.)
- Pictures without the game: `SCIT_UI_PREVIEW=front6-612` (Deluxe `flow7-612`) with `SCIT_UI_TOGETHER=<0 alone, 1 invited, 2 leading, 3 following, 4 in a
  level, 5 no Steam>[t for Team]`; `SCIT_UI_MATE=1` puts the friend on the other screens. In the game with two copies: `SCIT_CHECK="coop 1 3 menu"`.

## Blizzard for two (2026-12-24, v125)
The shooter with a friend. The level, the presents, the checkpoints, the lives, the moving pieces and the creatures are shared as in the platform game;
the rest is in `shooter/duo_math.hpp` (the numbers and the messages, tested by `TestDuo`), `shooter/duo.inc` (included by shooter.cpp) and `team.rs`.
- **Each game plays its own player**: what he shoots, what hits him, his weapons, his health. The partner is told: `ScTell` kinds 32 to 41 (`duo::Told`).
  Both games count what a creature loses; whoever shoots it down tells it, and it goes down in both. What a creature throws at one of them, what it lays
  on the ground and what a shot looks like is seen by both. The friend cannot be hurt. A kill refills the one who made it; what a fight or a box pays is paid in both.
- **Whom a creature fights** (`duo::Theirs`): the nearer one; about as near to both (2 m): every second one is the leader's, so both games say the same.
  Nobody attacks one who is in ice. Once it is after somebody it belongs to that game (herd.*), until it lets go.
- **Ice** (`Rules.ice`, tenths of a second; 0: the bubbles of the platform game): out of health he is frozen on the last ground that held still, looks round and
  can hold jump to give up. The friend within 2.6 m thaws him (it freezes again at half that pace); then he has 75 / 60 / 50 / 40 health by difficulty and nothing
  hurts him for 2 s. Both frozen: the checkpoint, and a life. A fall into a pit freezes him at its edge (`pit::Step`, as it gives a bubble in Rewrapped).
- **The leader's choices** travel in the 16 bytes that are the creatures' in the platform game (`duo::Pack`, the first byte says whose they are): difficulty,
  creatures on their path, tougher creatures, weapons for both. They are laid over the player's own settings while the two are together (`PluginMain::SetDuo`).
  Extra creatures and creatures that come back are off. No best times. An edition that is not the same one is told by the fingerprint (`0x0B1122A2`).
- **Tougher creatures** (`kToughFor`): measured with whole fights (`scit_fight_lab two`: two creatures against one player, against one creature each for two).
  As they are, a fight would last 54 to 57 % as long and each would be hurt 25 to 44 % as much; with twice the health 93 to 96 % and 102 to 120 %.
  With 150 % on Easy and 160 % on the others: 74 to 83 % as long, 73 to 89 % as much hurt. Being thawed comes on top of that.
- **What is seen of the friend**: the second Santa (`partner_santa`, also when his own body is not drawn), both arms on the weapon they have
  (`anim/hold_math.hpp`: two bones each, whatever the pose they sent does; the sack hangs over their shoulder), its shots and their name; over his own health
  theirs. He looks out of his own eyes: a friend who stands in the same place is not drawn, and where both begin or come back on one spot the one who
  follows is put beside the other (`StepAside`). In ice: crystals round them (`afx::Is::Ice`), "Thaw <friend>" over them, a bar that fills. For him: a frosted picture.
- The page: `FillTogether` with `ruleCount = 4`; *Free* is `coop_ice = false` (a life, as alone), *Team* the ice. Main menu, Before You Go and the pause menu as in Rewrapped.
- Pictures without the game: `SCIT_UI_PREVIEW=blizzard2 SCIT_FRIEND=<1 beside him, 2 in ice, 3 he is>`, `blizzardend` for the count of the level; `HOLD=1 scit_anim_view .. sheet`
  for the arms. With two copies on this PC: `SCIT_CHECK="coop <chapter> <level> blizzard"` (shots at the friend, a creature each, ice, thawing, both, the
  level's weapon, the exit that waits, the count). Seen there on 2026-12-24; never tried between two PCs.
