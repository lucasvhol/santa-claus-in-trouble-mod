# Engine notes (SantaClausInTrouble.exe, Steam HD 2023-07-06, TimeDateStamp 0x64A72F36)

Addresses are VAs with the default base 0x400000 (the code adds the live module base to the RVA).
Everything is only used when version detection reports this exact build, and game reads are SEH-guarded.

## Menus
| What | Where |
|---|---|
| `CDesktop::OnCommand(u8, cmd, param)` | 0x42DB40, vtable slot 0x690374; jump table 0x42E1B4 for commands 0..0x12 |
| Desktop fields | +0x26C app (+0x20 session), +0x290 UI manager, +0x29C mode (1 front end, 2 level), +0x2A4 main menu, +0x2A8 pause menu, +0x2AC game over, +0x2E4 open sub-screen (6 none) |
| Commands | 0 New game … 5 Quit, 6 Continue, 7 Options (pause), 8 Quit (pause), 0xA/0xB game over, 0xC episode (param 0..4), 0xD classic, 0xE level (param episode << 8 \| level), 0x12 back |
| Menu name lists (focus order) | main menu `push 0x78C6D0 / push 7` at 0x44255F; pause menu `push 0x78C5BC / push 9` at 0x42C6EF |
| Window building | see `native/menu/native_menu.cpp` (CWindow ctor 0x47DEC0, template loader 0x482AD0, SetText 0x480810, …) |
| Loose files | the file layer checks `GetFileAttributesA(<path on disk>)` before the pak lookup (0x467220 / 0x467190 → 0x468C40) |
| Focus (v12) | a menu window keeps the focused element's position (x, y words) at window +0x70; `FocusFirst` 0x481240 returns the top-left element's +0x14/+0x16. Writing an element's position there moves the focus |
| Widget styles (v12) | 1 big button, 2 frame / image (kind 0 frame box, kind 2 picture), 5 title, 8 row label, 9 value / chapter button, 10 Help-screen text (wraps), 11 small note |

### Focus and arrows (v17)
- Every element has a grid position (x, y words at +0x14 / +0x16). Keys / pad move the focus by exactly one
  step, only onto a visible, enabled element (direction mask 0x47E6F0). `FocusInit` 0x480FB0 runs once, in each
  window's constructor, and numbers every element of the name table from top to bottom. Negative positions
  are left out (min 0x481240, max 0x481310).
- The focus is at window +0x70 / +0x72; the desktop keeps the live copy at its +0x70 while `[desk+0x134]` == 1
  (pad / keys; 0 = mouse, 2 = touch). A change from mouse to pad starts from the window's copy (0x423FD3).
  Element +4 bit 2 = highlighted (also under the mouse).
- Text button (vtable 0x6950A0, draw 0x4560D0): command +0x108, arrow mode +0x164: 0 tight around the text,
  1 at the row's edges pointing inwards (New Game's factory 0x448EC0, only for commands 0xC / 0xD), 2 a
  left/right selector. New Game's window: vtable 0x692764.
- Selector: +0x168 the right half's command, +0x16C = 1 two sides, +0x16D the side under the mouse / last pressed. The button's
  draw (slot 3, 0x4C0310) always calls slot 19 (0x4560D0), which draws the arrows only with +4 bit 2. The mod's page arrows
  wrap that slot in a copy of the vtable (v36).

### Keys and pausing (v36)
- The keyboard is read in one place, `GetDeviceState(256)` at 0x611CF5. Each of 101 keys (DIK codes at 0x686CC0) has a counter at
  mgr+0xC+4*i: +1 per read while down, 1 = just pressed. Esc +0xCC, Pause +0xFC.
- "Pause pressed" = slot 3 of the control schemes (keyboard 0x42B8E0, pad 0x42B6D0), asked in Game::Update at 0x422C35; it flips bit
  0 of game+0x234, and 0x42D690 shows or hides the pause menu from that every frame.
- `GetAsyncKeyState` can say "up" before the game's DirectInput state does. Hiding a key must follow the game's own reads
  (`input/key_hold.hpp`).

### The pad in the menus (v97)
- 0x49C7B0 turns the pad into a mouse: A = left button, B = right, X = middle (bits of +0xE4). So B never closed a window of the
  game; the mod's `PadBack` (native_menu.cpp) sends Cancel's command 0x12 when a press of B changed nothing.

### FMOD timing (v36, measured with `music_probe --switch`)
- On the calling thread: opening an mp3 8 to 16 ms, a seek about 50 to 65 ms, closing 15 to 30 ms. Opened with FMOD_NONBLOCKING the open and
  the seek return at once (getOpenState 1, then 7, until done).
- Closing a stream, and a seek in a stream opened the normal way (the game's own), hold FMOD's lock: every other call waits too, so another
  thread doesn't help. Pausing a channel and going on later costs nothing.

## Session (`[[desk+0x26C]+0x20]`)
+0x08 classic mode, +0x14 u16 episode / u16 level (from 1), +0x1C lives at start, +0x50 lives now.
0x44DE60 starts a session (resets lives), 0x44DEF0 adds a life, 0x44DF00 takes one (game over at 1).

## Player / world
World = ctx of the control schemes' GetInput (pad 0x42B740 / keyboard 0x42BA60, vtables 0x69020C / 0x690220,
slot 1). Player `[world+0x1B0]`: flags +0x8 (bit 2 double jump spent), air time +0x1574 (0 on the ground).
Character settings `[[player+0xC]+0x38]`: JumpGroundContactReleaseTime +0x58, AirMovementForce +0x94.
Keyboard key table `[scheme+4]`: jump +0xD4 / +0x58 (== 1 on the press frame).
Level elements: `[[world+0x1B8]+0x1CC3BC]+4`, next +0x6C, type +0x4 (behaviour +0x54: 6 present), flags +0x54 (bit 0 collected, bit 1 inactive).

## Rendering
Lost-device recovery at 0x4D8B54: Present → D3DERR_DEVICELOST → TestCooperativeLevel → D3DERR_DEVICENOTRESET
→ 0x4D9F00 (release, Reset, recreate). The mod uses it for live display changes.
The game draws with vertex shaders and never sends a fixed-function view or projection. Camera::Update
(0x4241A0, ecx = camera) ends with the look-at 0x4765E0 on the sub-object at cam+0x20 (args: wanted eye,
target): target at cam+0x34, yaw +0x40, pitch +0x44, distance +0x48 (capped by +0x4C), eye at cam+0x28;
cam+0x24 is the FOV in radians. Each frame the level renderer hands the camera's place (right, up, ahead, position: 12
floats, from the sub-object's vtable +0) and that FOV to Renderer::SetCamera (0x4B7D90, thiscall, ret 8; only call
0x422F7F). It keeps width / height at +0x2C / +0x30 and the projection at +0x34, built by 0x50FF30: y scale =
1 / tan(FOV / 4) (so the value is twice the vertical angle), x scale = that / aspect, w = z. `rendering/world_camera`
(v19.2) hooks that call. v10 to v19.1 looked for the matrix among the shader uploads, which often found nothing.

## Audio
Sound categories (config `volume` table 0x6734D8): Interface 0, FX 1, Ambient 2, Music 3, Voices 4.
0x4C3DA0 creates one FMOD ChannelGroup per category, named "2D", "001", "ambient", "music", "voices";
0x513590 sets a category's volume as `ChannelControl::setVolume(group, v*v)`.
Music (FMOD 1.10.05, sndplaylistfmodex.cpp): the loader at ~0x4433E0 lists `audio/music/*.mp3` (0x467A10) and loads each through
the sound system's vtable +0x28 → 0x513DF0 → `System::createStream(name, 0x4288, no exinfo)` via the game's
pak file system (`setFileSystem`, 0x513470). The playlist (0x514A90) creates a ChannelGroup "playlist" once
(callback 0x514D30), stops it, then plays every stream into it paused, sets loop mode, schedules them back to back
with `setDelay` (from `getLength`) and unpauses. The game ships one file (`playlist01.mp3`), so one track loops.
In levels the music does not go through that playlist: a stream object plays its Sound itself (0x514170:
`playSound(system=[obj+24], sound=[obj+2C], group=[[obj+28]+74]+8 = the "music" category group, paused=1, &[obj+30])`,
then `setPaused` on [obj+30], reusing the channel while it exists). The mod therefore recognises music by the Sound
(created from `audio/music/` through `createStream`, import 0x642538), not by the group.
The menu font: `ui/FntInika.jff` (data_win32.pak, "ffdj") + `textures/ui/FntInika_dc_dm_00.dds` (1024², A8R8G8B8,
glyphs packed into the four byte planes as plain coverage). Layout in `native/overlay/game_font.hpp`.
FMOD_CREATESOUNDEXINFO is 148 bytes here (fmod.dll 0x100C4496 accepts cbsize 4..0x94), ignoresetfilesystem +128.
`Studio::System::update` (fmodstudio.dll import) runs once per game frame on the game thread.

## Gameplay addresses (v4)
Yaw: forward = (sin yaw, cos yaw) (0x42841E / 0x4885C0); turning right RAISES the yaw (0x427D47), so right =
(cos yaw, -sin yaw). Respawn point `player+0x155C`, yaw velocity `player+0x1548`. Savepoint behaviour id 10.
Teleport = the respawn sequence: position, `NX vtbl[2]`, SetMoveTarget 0x48DCE0 (0, 1, 1), SetVelocity 0x48DDD0.
Steady effects: `SpawnFxById` 0x48B6F0, id = u16 at entry+0x18 of the type's steady list (+0x74 / +0x78).
Game::Update vtable slot at 0x68E6F8 → 0x4228F0 (skipping it pauses the game).

## UI art
`textures/ui/ui_main_dm_01.dds` in data_textures_win32.pak: 2048x2048 DXT5 menu atlas (sprites per
ui/interface.cui: presents 2/3/4, holly 6, arrow 27 (points right), check 22, candy cane 19, parchment quarter
438,556-864,1188 with a 110 px holly edge). The game's menu text colours: 0x6D180C, focused 0x3A4F1C.

## Movement (character.txt)
Settings table in the exe at 0x28D790: 0x84-byte entries (name[0x80], id); value offset in
`[[player+0xC]+0x38]` = (id + 16) * 4. JumpStopTimer +0x50, JumpHorizontalForceFactor +0x54,
JumpGroundContactReleaseTime +0x58, SlipperyJumpPreserveStrength +0x5C, SlipperyJumpDirectionRandom +0x60,
MaxSlopeAngle +0x64, MaxStepSize +0x68, JumpForce +0x74 (6.3), JumpXYForcePreservation +0x78 (0.6),
Jump2ndForceFactor +0x7C, JumpMoveForce +0x80, Jump2ndMoveForceFactor +0x84, JumpRepeatMinDelay +0x88 (0.5),
Jump2ndMinDelay +0x8C, VelocityDampingFactor +0x90, AirMovementForce +0x94. Gravity -9.2 (global.txt).
The vertical velocity at NX+0x38 is integrated by the game each step: writing it changes the next displacement.

## Element behaviours (v8)
The exe's behaviour table (name[0x80] + id, at file offset 0x2892F0): Decoration 1, Platform 2, Rectform 3,
Mover 5, Bonus (present) 6, Jumper 7, Exit 8, Enemy 9, Savepoint 10, Extralife 11, EnemyElevator 12,
EnemyWaylist 13, Wall 14, Pillar 15, EnemyShooting 16, Bullet 17, EnemyRollOver 18, Dynamic 19,
SelfRotating 20, SelfMoving 21. Creatures = 9 / 13 / 16 / 18 with type flag bit 28 (animated). Element flag
bit 0 = consumed (picked up / defeated, restored by a respawn), bit 1 = inactive. The results screen is the
`LevelComplete` window of ui/interface.cui; the mod logs which desk window slots are visible after the exit.
v10: in the original levels no live element has behaviour 8 (2-1: 6x100 9x26 10x4 11x2 13x11), so the exit is
taken from the level file: records of class `Exit` in settings/elements.txt (`Platform_Exit`, id 107, Radius
1.35 at Scaling 2.8).

## Levels, meshes and lightmaps (v9)
- `levels/NNN.dat` holds a compressed body of element records (element id, position, quarter-turn
  rotation, parameters). A level loads loose from `bin_win32\levels` before the paks, so episode 6 (601-604)
  can be added without touching them. `NNN.lmd` lists, per lit piece and mesh part, a rectangle on one of
  the level's lightmap pages `textures/lmaps_NNN_PP.dds` (DXT1, 2048 x 2048, no mipmaps).
- The game loads a level's pages by its own level number (`lmaps_%s_%.2d` at 0x691E34, loader 0x43F255 ->
  0x4B03B0 -> renderer vtable 0x64EBEC slot +0x50 = 0x51E560), ignoring page names in the `.lmd`. The renderer
  **keeps textures by name**: 0x51E560 lowercases the file name and looks it up (0x51ED70); a live entry
  (0x5C-byte entries at renderer+0x1C8, +0x58 loaded, +0x3C count) is reused. 0x51C600 releases (frees at
  count 1, some through a deferred list, flag 0x4000). So a second Random chapter in one session drew its
  pieces on the first chapter's pages (black parts, stray shadows). v9.1 names each chapter's pages
  `lmaps_60N_PP_<tag>` and the mod's hook on slot +0x50 adds the tag to the game's request.
- The lightmaps are **baked ambient occlusion** in the green channel; sun shadows are real-time. Measured
  over all 20 chapter levels: green = 0.08 + 0.84 x (open share of the hemisphere within ~12 m); fully open
  texels sit at 0.92-0.94.
- What casts occlusion: static scenery. Not: pickups and creatures (Bonus, Extralife, Savepoint, Bullet,
  Enemy*), except creature-class pieces marked `SetStatic` (the fireplace); moving classes (SelfRotating,
  SelfMoving, Mover, Dynamic); elements with `IgnoreAOCasting`.
- `.crf` static meshes (326 of 342): "fknc", part count at 0x18, then per part vertex and triangle counts, u16
  indices, 32-byte vertices (position, packed normal, ...) and a separate stream of lightmap UVs (0..1 inside
  the piece's `.lmd` rectangle). `.lmd` part k is mesh part k except for five meshes: house04 and
  mushroom_ice {1,0}; grass_to_snow_full_t_a {0,2,1}, _t_b {2,1,0}, grass_to_snow_length {2,0,1}.
- Floor tiles are 3 m kits; per tile type, each side is either always or never continued by ground (the
  learned open-side mask), which is how the generator picks edge tiles.

## Co-op (v11)
Present pickup (in the element loop at 0x426E20, behaviour 6 at 0x4270AD): sound `Present_Collected` (variant =
type +0x120), flags |= 1, `Session::AddPresent(variant)` 0x44DED0 on `[world+0x20]` (found per variant +0x3C,
total +0x30, all +0x54), then the HUD's present event 0x4457D0 on `[[world+0x1C]+0x24]` (variant, found, total).
Checkpoint (behaviour 10 at 0x426F7D): flags |= 1, sound `Waypoint_Reached`, respawn = Santa's position + 4 m
(0x6951C4) at player +0x155C, yaw at +0x1568. Extra life (11): `Player_Extralife`, 0x44DEF0. Desk command 0xE
starts level (episode << 8 | level), both from 1, through the same session start as 0xC (0x44DE60).

## Hard chapters (v10)
`levelgen::BuildHardChapter`: per level, its own sections in order with one middle section of a sibling level
(same chapter) put in between two of them (`StitchSequence`: the first of each section's joins whose route
works; a section after its own predecessor keeps its place), built like a Random level, read back as a source
(`LoadSource`) and made harder by BuildHard's steps plus every other route checkpoint taken out (`Harden`);
the record origins are mapped through, then the relighter lights it. A level must fit 27 lightmap pages: the
estimate (`EstimatePages`, rectangle area at about 90 % packing) keeps detours under 25. Level 204 alone needs
27 (as in the game). Fixed seed per level (`HardSeed`); `kHardVersion` (random/hard_version.hpp) tells the mod
to rebuild. The mod copies a chapter from `bin_win32\hard\<c>` into the episode-6 slot with a fresh page tag.

## Hard levels from plans (v27)
A New Hard level is a text plan (`random/blueprints/chapterN.inc`; the commands are at the top of `random/blueprint.hpp`).
`BuildBlueprints` turns it into records: floor tiles by their neighbours (the choice is learned from the 20 originals), brick
fronts below them, and for every record a lit donor of the same element, whose light slot it takes. The relighter then runs
with `fresh`: it computes all the light anew, because donors from different places would show as patches of brightness.
The checks: checkpoints and the exit within 2.7 m up and 4.8 m across, presents reachable, 60 + 30 + 10 of them, no solids in
each other, creatures on floors, and no checkpoint that the longest jumps can pass by. The native tests build every plan.
Chapters go by an id (`random/hard_version.hpp`): 31-35 The Long Way Home, 41 Long Night, 61-67 the Advent calendar, 71-76 Rosso (no more: 1-5 Remix, 11-15 Towers,
21-25 Journeys, 51-55 Machinations: `Retired(id)`); the folder under `bin_win32\hard`, the records and
the co-op message carry it. A New chapter's version is a hash of its plan, so a changed plan is rebuilt by itself.
v28: what is plain reach grows with the chapter (up 2.7 + 0.08 m, across 4.8 + 0.25 m for each). "too far" names the easiest
missing jump, as if each one told were mended. Nothing to stand on above the start (0 0): the game may put Santa on top of it.
A New level's `chapter.txt` has `route <NNN> <m>`, its shortest way, for the Time Attack time.
v30: a plan with `look` lines is dressed by `blueprint_dress.inc`, from what stands on and beside each floor tile in the originals;
plans without one are built as before. Extra checks for these: 60% of the floor narrow, 50 trees or houses within 10 m of the way,
walking creatures 5.5 m and standing ones 4 m from a checkpoint, and 2.5 m from where a jump of the way comes down. A change to
the dressing needs `kPlanBuilder2` raised, a change to the rest of the builder `kPlanBuilder`, or ready chapters stay as they are.
Tools: `scit_level_tool plan <game> <chapter|file> <out|->`, `parts`, `dump`, and `view` with `CAM="yaw pitch"`.

v32, measured in the originals: a `Hammer_*` hangs 18 m above the way (A swings along x, B along z; 1 and 2 are half a period apart,
4.2 s). `Capsule_*_Rotating*` lies along z, `_X` along x; its physics capsule does too, while `levelwalk` reads it as upright, so the plans
use shapes of their own (`Stock::Load`). `Mushroom_Ice_A..D` are stood on at 3.1 / 4.7 / 6.4 / 10.4 m. `Buffer` is placed 8 m above the floor with
`Buffer_Socket` in it, `Pusher_C` 9 m above; how far these two travel is not confirmed.

## Texts and the chapter window (v28)
The text table: desk->0x46E710(id at desk+0x298) gives it; +0x38 count, +0x60 `std::wstring[]` by string id (6-10 the chapters,
11 our row, 89 "Level"). The pause menu (0x43BBE0) and the level-completed window (0x43DB90) set text 0 to string 5 + episode;
the calls at 0x43BCD3 and 0x43DC8F are redirected for the Hard chapters' names, 0x43BD65 ("Level N", pause) for the level's.
A chapter button (0xC) never reaches the desk: the chapter window's own OnCommand (vtable slot 1, 0x449100) locks itself and
opens the level window at +0x78 (0x42B010(episode); names 2 title, 3-6 levels, 7-10 locks). A level there comes back to it as
0xE (0-3), and it sends the desk 0xE with episode << 8 | level. The mod hooks that slot and opens the window as episode 6. The chapter window (vtable 0x692764) names its
elements in order: 0 title, 1 Cancel, 2 Classic Mode, 3-7 the chapters, 8-12 their locks, 13 the box around Classic Mode (v41, named by us);
0x448FA0 sets the locks from the savegame, each time the window shows or is enabled again.

v41: command 0 (Start Game) shows the mod's own window first ("Choose your levels", `View::Sets`), then goes on to the game. The chapter window
is made once and stays at desk+0x2D0; desk+0x2E4 says which of the main menu's windows is open (1 the chapters, 6 none); command 0x12 closes
it. Showing it copies its focus (+0x70) to the desk, so the rows are named and numbered before command 0 and again after it. An element's
flags: +4 bit 0 hidden, bit 6 disabled.

## Environment keys in level files (v12)
`xmas_world_environment.cpp` (parser 0x454640) reads `settings/environment_01.txt` and then the level's
`levels/NNN.txt` into the same fields (the originals' level files set `SkyPositionOffset`,
`SnowFieldLowerYLimit`, and the menu level sets the light and fog). Every key writes fixed fields, so a later
line replaces an earlier one: `DirectionalLightColor` is ONE light (environment_01.txt's second line, 0.42 0.42
0.10 x0.92, is the one in effect), `AmbientLightColor <i>` is indexed. Keys: AmbientLightColor,
DirectionalLightColor, DirectionalLightAngles, EnvironmentCubeMap, FogColor, FogDepthRanges, FogHeightRanges,
SkyColors, SkyPositionOffset, SkySunColors, SkySunAngles, SkySunExponents, SnowFieldEffect,
SnowFieldMinMaxOffsets, SnowFieldLowerYLimit, SnowFieldSampleDims. Hard chapter looks: random/hard_themes.cpp.

One more key: `LevelDeadZoneHeightStart`, the height below which Santa dies (world +0x170 = settings at world +0x5C, +0x114; compared at 0x426AA7).
Its start value -1 is set once, when the game makes its world (0x4541E0 from 0x45230D); each level load (0x453200, called only at 0x4531C2) reads
environment_01.txt and the level's file again but does not set it back. So a level without the key (2-x, 3-x, 5-x, Rosso's) kept the last level's. The
originals only name -3 and -4, so it never showed there; ours name up to 27. It is the only key of the levels that environment_01.txt lacks, so the only one that
stays. pit_rescue.cpp writes -1 before each load and logs the height; it also logs every death (`pit: Santa died at ...: fell below / touched ...`).

## Environment at run time (v84)
The settings the parser fills live in the world at +0x5C: +0x44 fog on (byte), +0x48 FogColor, +0x54 FogDepthRanges (start, length:
80 m to 119 m), +0x5C FogHeightRanges (start, length: nothing but fog below -15 m, none above 3 m), +0x7C / +0x88 SkyColors,
+0x94 SkyPositionOffset, +0xA0 / +0xAC SkySunColors, +0xB8 / +0xBC SkySunExponents, +0xC0 the sun's direction, +0xCC / +0xD8
SnowFieldMinMaxOffsets (ints, cells), +0xE4 SnowFieldLowerYLimit (int, a cell), +0xE8 SnowFieldSampleDims (a cell's size),
+0x10C EffectNearClipping, +0x114 the kill height. `Environment::Apply` (0x4552B0, thiscall(settings), on [game+0x190], called
after a load from 0x422898 and from 0x42193B) hands fog, light, cube map and sky on to the renderer; calling it again is how a
change shows. The snow field ([world+0x58]: +4 pieces, +8 min xyz, +0x14 max xyz, +0x20 lowest, +0x28 cell size, +0x34 pool of
0x14-byte pieces) is updated at 0x44F040 each frame: cells min..max round the camera's cell (floor(pos / size)), none below
`lowest`, each tested against the view. The sky (`sky_01.crf`) is a 20-sided ring of radius 1 from -0.2 to +0.2 with a flat lid at
+0.2 (one texel of the picture) and no floor; CShdVS_Skydome: pos * c11 + c12, c3 / c4 / c6 rows of view x projection, c7 the eye,
depth forced to the far plane; its pixel shader: picture * (lerp(c4, c3, v) + c1 * facing^c1.w + c2 * facing^c2.w), c0 to the sun.
`sky_01_dm.dds` (4096 x 1024): stars on grey 0.18, black mountains in the lowest fifth. The world's lit pieces fade to the fog
colour in their vertex shader (c8 depth and height terms, c9 the colour).

## Level pieces' programs, seen from the outside (v85)

- Lit level pieces: vertex programs 23 and 30 (c0..c2 world rows with the translation in .w, c3..c6 view-projection rows, c7 eye, c8 fog terms, c9 fog colour). 21 and 36 are the same with four bone matrices blended (blend indices x 3 from c11): many houses and trees are drawn with them.
- The fog: seen = min(1 - sat(y * c8.z + c8.w), sat(distance * c8.x + c8.y)). The vertex program passes it in texcoord5.w and c9.rgb in texcoord5.xyz; the pixel program mixes towards it.
- The ten lit pixel programs (22, 24, 25, 31, 34, 35, 40-43 in a scit-shaders.bin) read the lightmap from texcoord1 (s6, or s4 next to a cube map in s5). Only its green channel is used, as the light that reaches the spot (min with the real-time shadow). The highest constant they use is c36; c223 is free. ps_3_0 has 224 constant slots (c0..c223), so a mod's pixel constants stay at or below c223.
- Screen pictures (interface, flakes, after-effects) use vertex programs 0, 3, 29, 32 and 37, which have no dp4 at all. The mod's scenery goes in right before the first of them after the level's pieces.
- Many shipped levels place houses and trees with nothing under them (level 101: every background house stands at y = -4 with no floor anywhere near; The Last Chimney: a House_01 at 4.6 m with nothing within 7 m below). Out of 104 shipped and Hard/Homeward levels, all have such props.

## Level trailer and the exit (v12)
Trailer: u32 (theme?), u32 time, vec3 spawn (every original: x = z = 0), f32 start facing in degrees (+z 0,
+x 90, -z 180, -x 270). `Platform_Exit` (107) is a 4.2 m pillar platform with the `Large_Snow_Platform` body
(as `Platform_Snow_Large`, 102) and one lightmap entry. Traps, movers, propellers, pushers and creatures have
no lightmap entries (lit live); snow / ice platforms have one. `SantaLevelTool hazards` lists how the originals
place every hazard and moving piece.

## Moving pieces (v122)
- All elements of a level lie in one array, level +0x13BC, 0xBC bytes each, count +0x1CC37C, in the order of the level's file. The list at +0x1CC3BC has no
  platforms in it. `Level::Update` 0x433690 (dt in xmm1) goes through them (0x42F910) and adds to the level's clock +0x1CC3B0, by which what turns
  steadily is drawn. All of it is state + time; nothing is random.
- Fields: +0x18 place, +0x24 from, +0x30 to (+0x3C, +0x48 the originals), +0x58 speed, +0x60 a pusher's way out, +0x70 timer, +0x80 phase, +0x90 "somebody is on
  it" (counts down). Type: first word bit 6 = turns back at the ends, +0x54 behaviour, +0x10C speed.
- **Platforms (5)**, 0x42FD14: speed eases to +-type+0x10C (factor 10 x dt); phase 0 out, 1 back. With bit 6 to and fro by themselves. Without it
  (394 to 396, `Mover_*_Auto`) out while +0x90 >= 0 and back else; the contact code at 0x454167 sets +0x90.
- **Lifts, ravens, icicles (12)**, 0x42FAEB: steady speed, the same phases. **Turning (20)**, 0x4383F0: type+4 = 0 turns steadily by the timer, 2 hangs
  (sine with the period type+0x14), 1 flaps in four phases (0 and 2 last type+0x18, 1 and 3 type+0x14). **Pushers (21)**, 0x4387E0: two phases of
  type+0x2C each; at a turn the timer starts at 0, so the rest of a picture is lost and two games at different frame rates run apart (0.1 s in some 25 s).
- After a fall 0x453EC1 puts every element that isn't taken back to its start (0x42EC40). The whole level is put back by 0x453410, called at 0x42257F (after a
  game over) and 0x42289F (the same level again): `game::LevelRuns` counts those.

## Creatures on their paths (v123)
- Type +0x54: 9 goes from field to field (at each one to the neighbour within 4 m that its yaw +0x5C points at best), 13 along a list of points (+0x68), 16 stands and throws at
  the player in range (+0x11C; timers +0x70, +0x74), 18 is 13 but slides (speed type+0x120, clip 2) while the player is in line with it. 12 with animations: ravens, and the trolls and
  snowmen that stand or glide.
- They go by (to - from) x speed and snap onto the next point; only on the very same numbers do they take the one after it, and their speed from the type again. The rest of a picture
  is lost there: some 4 ms at each point, so two games run apart by 0.1 s in about a minute.
- After a fall 0x42EC40 puts each one that isn't beaten back to its start, with the yaw +0x94.

## Moving boards (v9.2, v42)
Swings (`CCTBehaviour RideOn`, kinematic pendulums), movers and rotating trunks are dynamic actors (concrete
type 5). PhysX's ride (Controller::move 0x56AE90 calls 0x56A8D0) carries a standing controller by the motion
of a contact point it stores in the controller (+0x118.., refreshed only when the touched object is found
again, once per scene timestamp), so a walking Santa was left behind. `PxControllerState::deltaXP` is that
stored offset, not the step's motion: v9.1 added it and over-carried.
v9.2 (moves.cpp) keeps Santa's place in the board's frame and puts him there each step, plus 0.15 m of downward reach to keep
contact. Blocked sideways or more than 0.3 m off: the place resets to where he is.

**Order of a frame** (0x4228F0): the physics wrapper 0x4FC0E0 takes the frame's dt and does 0 to 3 steps of 1/60 s, each Santa's move
(0x558AF0, `PxController::move` at 0x559A75) and then `simulate`. After that the world update 0x453A10: the elements move by the
*frame's* dt (0x433690), Santa's update 0x426680 (copies his place to player+0x1518, sets his model), the camera 0x4241A0. A kinematic
body's setters (0x552540 place, 0x552790 rotation) store the pose in the body at once (+0x1C three axes, +0x40 place; that is what is
drawn) and give it to PhysX as a target for the next step. So the drawn board is ahead of Santa by a varying part of a step: at 144 fps
up to 17 cm of shift from picture to picture on a swing (12 m/s), 5 cm on a mover (3.3 m/s). v9.2 doubled that, since it took the last
step's carry for the next one, and a step carries two or three frames' worth.

**v42**: ride.cpp hooks the call that places his model (0x427907 -> 0x490300, matrix = 9 floats + place; the model is player+0x1590, its
shadow comes from it too) and adds the way to his place on the board as drawn. Between steps his own walking on it is shown evenly
(ride_math.hpp `Follow`), and getting on and off blends over 0.1 s. The camera gets the same place. PhysX's next carry is worked out
(`ride::NextCarry`): Controller = capsule controller + 8, shape +0xF0, actor +0xFC, contact point in the shape's frame +0x118 and in
the world +0x124, scene +0x1E0, the time stamp of the last ride +0x1E4 (one carry per stamp, scene vtable slot 7). Actor `userData`
(+8) is the game's body: +0x58 the actor, +0x10 = 2 kinematic, +0x4C the ride behaviour (0 none, 1 ride, 2 slide, 3 both, 4 user).
Sideways carry only with bit 0. Log: `board: ...` for the first steps of a contact (PhysX's carry measured and worked out), and
`ride: ...` at the end of each ride with the largest shift, with and without the fix.

## Scene rays and animation (v7)
Rays: `PxController::getScene()` = Santa's controller vtable slot 19; `PxScene::raycast` = scene vtable slot 86
(87 is sweep, called by the controller at 0x572EA0). Both lie in PhysX_32.dll. The hit buffer uses the game's
`PxHitBuffer<PxRaycastHit>` vtable (RVA 0x24DA38); hits are 64 bytes with hasBlock at +0x44. Query static
geometry only (PxQueryFlag::eSTATIC), from inside the controller move.
Animation: CCharacter::Update calls PlayerAnim::Update(locoState) at 0x4275E8 (E8 -> 0x42A4F0, thiscall,
dt in xmm1, ret 4); PlayerAnim = player+0x9D8, stock clip table +0x9E0 (5 = idle), animator +0xA00 (current
clip +0x80, rate +8, phase +0xC / +0x2C), selected index +0xA94 (8 = none), idle timer +0xA98. The animator's
start function is 0x4897C0 (clip, loop, 1, blend, 0). Locomotion states: 0 idle, 1 walk, 2 walk back, 3 keep,
4 jump, 5 fall. Santa's rig: 48 bones in `assets/santa_claus_01.crf`; CAF clips alternate position / rotation
tracks per bone.

Feet on the ground (v22.1, `rendering/foot_fit.cpp`): Santa's draws take 47 skin matrices (model space, 3 registers each, from
c11) that the game uploads again for every pass; the world matrix is at c0. The legs are fitted on a copy just before each draw
and the game's values are put back. A joint is the bone's matrix times its place in the unposed model (chunk b8fa7643 holds the
inverse). Thigh 38 / 43, calf 39 / 44, foot 40 / 45, toes 41 / 46. The shin is only 0.07 units of the leg's 0.31, so the knees
alone make up for 0.2 m between the boots; the hips tilt for the rest.

## Camera
Camera `[world+0x1B4]`, settings `[cam+0x1C]` (parsed global.txt, read every frame by Camera::Update 0x4241A0):
CameraFOV +0xF8 (degrees), CameraTargetHeightOffset +0xFC, CameraPositionOffset +0x9C (vec3, 0 / 3 / -7).
The camera keeps the FOV in radians at cam+0x24. Camera::Update's only call is the E8 at 0x453B2E
(thiscall, ecx = camera, dt in XMM1, args player / ? / world, ret 0xC).

## Character settings (speed)
`[[player+0xC]+0x38]`: floats at (id+16)*4, vectors at (id*3+7)*4. MoveSpeed +0x28, RotateSpeed +0x34..0x3C,
JumpGroundContactReleaseTime +0x58, JumpMoveForce +0x80, AirMovementForce +0x94, SoundFootstepCooldownTime +0xB4.

## Santa's skinned mesh (v14)
`assets/santa_claus_01.crf`: 2 parts, both vertex format 03 (skinned): part 0 = 202 vertices / 360 triangles,
part 1 (the body) = 8426 / 14796. Per part: the 32-byte vertices as in static meshes, the lightmap UV stream
(`00 00 08 00 08 00 00 00` + 8 bytes per vertex, zeros here), then the skin stream `0c 00 00 00 08 00 00 00`
+ 8 bytes per vertex: u8 weight[4] (sum 255) and u8 bone[4], then bounds and material. Chunks: 1b4f7cc7
(meshes), bd9d53a3 (bone palette per part: identity, 47 entries each; 322 vertices of the left toe use index 47, one
past it, which the game never uploads: c152), b8fa7643 (skeleton: version 1,
48 records of 64 bytes = a row-major 4x4 matrix with the parent index in [0][3], then the bone names).
Textures: `textures/santa_claus_01_c.dds` (colour, 2048 x 2048), `textures/santa_claus_01_x.dds`,
`textures/santa_claus_02_c.dds` (not used by the levels).

## Pickups and the death timer (v18)
- The pickup loop (0x426E20) skips elements with flag bit 0 and tests presents (6), checkpoints (10) and extra
  lives (11) through one call at 0x426E60 to HitTest (0x438130), the function the enemy loop calls at 0x427272:
  thiscall, ecx = type, args (Santa centre*, element pos* = element + 0x18), radius in xmm3, al, ret 8. Returning 0
  there holds a pickup without changing the level.
- The pit code (0x426ACA) starts a death by writing 0x34000000 to player +0x1554 (negative = alive). The timer
  then counts, and the game takes the life and respawns by itself.

## Santa's proportions and clips (v18.1)
Model units (x 1.5 in the game): hip 0.417, knee 0.181, ankle 0.111 high, hips 0.27 apart, so a leg reaches only
0.31. -Z is ahead, -X his right. CRF skeleton matrices are inverse binds (row vectors); texture coordinates are
i16 at vertex +20, (v / 65534 + 0.5). `santa_claus_idle_loop_01` looks 40 degrees to his right; the walk clip (the
run, 0.4 s) looks ahead and swings the head 30 degrees either way. `MakeSideGait` plants the left boot at the run's
phase (`PlantPhase`), so step sounds fit and loops can take over from each other at the same phase (+0xC, +0x2C).

## Two control schemes a frame (v19.1)
The game asks its gamepad and its keyboard scheme every update, one after the other, and the idle one reports nothing
pushed. A rule like "forward was let go" must not look at a single report (exp::HangRule waits for three quiet ones).

## The clip chooser (v19)
0x42A4F0 works by number, not by clip: +0xA94 is the entry playing (0 walk, 1 jump, 2 fall, 3 landing, 5 idle, 6 and 7
special idles), +0xA98 counts down to idling, +0xA9C / +0xAA0 time the special idles. Entry 5 is a single still pose.
A clip lent to table entry 5 during the call is therefore started, blended and left again by the game itself; the entry
is put back right after the call. Start (0x4897C0) blends exactly two clips, so quick changes in a row would pop.

## Creature types and waypoints (v20)
- Type (ctor 0x436D50): id +0x38, name +0x3C (std::string), behaviour +0x54, jump height +0x80, animations vector +0xE4 (0x24
  each: clip id +0, rate +0x1C), touch radii +0xF4 / +0xF8 with heights +0xFC / +0x100, speed +0x10C, turning speed +0x110.
  Touching = distance to Santa's centre below radius + settings +0x9C.
- Element: animated object +0x0C (its animator +0xB0 with the rate at +0x08, current clip +0xB4).
- Direction is previous -> target, not where it stands -> target: steering means previous = its own position every frame.
- Waypoint lists (behaviour 13, 0x433C21): on an exact match with the target the next point is looked up by exact place, and
  speed +0x58 is copied from the type again. Grid walkers (9, 0x433781) take the waypoint within 4 m nearest to their yaw.
- Rolling penguins (18) compare +0x58 with type +0x10C / +0x120 every frame and restart the clip when it differs: scale the
  type, not only the creature.

## The counters in a level (v25)
- `ui/interface.cui`: IngameRightUpper (class CIngameOverlayRightUpperCorner, 213 x 316 at 0x68E35C, in the top right corner) and
  IngameLeftUpper. Rectangles are u16 x, y, w, h after the 12-byte name. Rows are 80 apart: number 56,24 72x42 (centred),
  present 116,12 88x90, check 98,30 69x68. Life count 84,26; clock 4,148 140x42. The game never scales them: 1 unit = 1 pixel of
  the desk rectangle (desk +0x0C: s16 left, top, right, bottom).
- `FntInika.jff` holds five fonts one after another (22, 30, 38, 50, 18 px); the counters use the 50 px one. The edge and the
  shine are effects of the interface style; `overlay/hud_art.cpp` rebuilds them.

## Snowballs (v26)
- EnemyShooting (16) throws at 0x4339D5: index = last of the free list (level +0x1CC380 begin, +0x1CC384 end) or the count
  (+0x1CC37C)++; element = level + 0x13BC + index * 0xBC (10000 places); constructor 0x42E620 thiscall (index, type, world
  = [level], position*, rotation), ret 0x14; next (+0x6C) = 0 and linked to the end of the list at [level +0x1CC3BC] + 4;
  target (+0x30) = 100 m along the line to Santa. The ball's life is +0x70, at 0 the game removes it (0x431940).
- EnemyShooting (16), 0x4338F1: within type +0x11C (`Range`) and with element +0x70 at 0, +0x70 = type +0x120 (`Misc 0`, s between
  two) and +0x74 = type +0x124 (`Misc 1`, s its throwing clip runs first); at +0x74 = 0 the ball leaves. Holding +0x70 above 0
  keeps it from throwing by itself (v119, `StepPosts`).
- EnemyRollOver (18), 0x433E04: within `Range` and when its way (target - place) and the line to Santa agree (dot > 0.8) its speed
  becomes type +0x120 and clip 2 runs, else type +0x10C and clip 0. At exactly +0x120 it is left alone until its next waypoint.
  The waypoints go by a type flag (bit 18), not by the behaviour: with 13 written at type +0x54 it walks on as number 11 does.
- v121, the platform game with creatures that come for him (`g_measured`): `OwnThrows` holds a yeti's +0x70 at 0.35 until `measure::Turns::MayThrow`;
  `Penguins` does for the converted number 12 what 0x433E04 did, and starts its clips with `game::SetClip` (0x436C70: this = [element +0x0C]; clip, loop,
  rate on the stack, blend time in xmm3; it does nothing when that clip runs already, and returns false when the creature has none such).
  Behaviour 12 (`EnemyElevator`) has no brain: hazards.cpp gives its trolls their slam. Rays only find what is static, so on a moving platform there is no
  floor for them and no ring.
- Types: vector at level +0x13A8, index = number in elements.txt, the snowball is 0 (behaviour 17). Every type and its model are
  loaded at start (0x4318B0), so it works in every level.
- `game::ThrowSnowball` does the same. Returned balls are steered in `moves.cpp` (BallsFrame).
- `creature_brain.hpp`: Leap looks for one landing place a frame (`Probe`, 1.25 to 4.75 m ahead, five rays for an even floor);
  the way there is kept as a "hop" so it can leap back.

## Creatures, Fierce style (v24)
- All numbers are at the top of `gameplay/creature_brain.hpp` (kCharge..., kNextWindup, kOpen, kSign, kParryWindow, kParryGap).
- A charge runs from one ray-checked point to the next (2.6 m steps), so it never crosses an edge or a wall.
- The swing is tested against the strike both in its own hit window and in the game's touch test, whichever comes first.

## Jump buttons (v19.4)
- v23: the hop dash starts the game's own jump by reporting a fresh press (`GameplayQol::PressJump`): the key table's jump = 1
  for one call of the keyboard scheme, or A down for two polls of the pad. RB itself stays hidden from the game.
- The pad scheme (0x42B740) jumps on any of four buttons, table at 0x6901F8: 0xC, 0xD, 0x10, 0x11. The game's numbering
  (table at 0x689180, pairs of number and XInput mask) makes those A, B, LB and RB.
- Keyboard: the manager keeps one counter per key from +0xC, in the order of the DirectInput codes at 0x686CC0. Jump reads
  Space (+0xD4) and one letter (+0x58); Shift, Ctrl and Tab aren't jump keys.

## Lock-on input and creatures (v17.2)
- The pad scheme (0x42B740) takes LT above 0x64 as "back" and RT as "forward"; the keyboard scheme (0x42BA60) takes
  the left mouse button as jump and the right one as forward. Adventure hides the triggers and overrides the mouse.
- Behaviour 12 (EnemyElevator) with type flag bit 28 = creatures standing still or on fixed lines, 161 in the
  original levels. Fireplaces, campfires and ice spikes are enemies without bit 28. Snowballs are behaviour 17.
- Creature movement: 0x42F910, called only from 0x43370C, moves along normalize(target +0x30 - previous point +0x24)
  x speed +0x58 and snaps onto the target; the next waypoint is picked on an exact match. Moving one by hand means
  writing both points and restoring both. Current yaw +0x5C, wanted yaw +0x64 (degrees, 180 - atan2(dx, dz)).
- Pushing a creature (v19.3) changes only its position (+0x18), along the line previous -> target and short of both ends:
  off that line it would never match its waypoint exactly again.
- Sounds are played by the set names in sound_sets.txt; the footstep files are no sets and can't be. The mod's FMOD hook
  can pitch the next one (`audio::music::ArmPitch`).
- Creature clips: 0x436C70 on [element +0x0C]; 0 Walk, 1 Idle, 2 Attack, 3 Hit, 4 Dying.

## Hurting and pits (v17.1)
- Everything that hurts by touch (creatures, traps, shots: type flag bit 14) goes through the one HitTest call at
  0x427272 in the character's update; it is skipped for collected elements, player flag bit 3 and while dying.
- Pits: 0x426AA7 compares Santa's y (+0x151C) with the world's kill height (world +0x170), starts the death timer
  (+0x1554) and plays `Player_Dying`; after the delay at settings +0xAC, 0x44DF00 takes a life and Santa is put at +0x155C.
- Sound names in the exe: Player_Hurt, Player_Extralife, Player_Respawn, Player_Dying, Player_LevelComplete,
  Present_Collected, Present_A / B / C, Jumper_*. Effects go through the exe's import of FMOD System::playSound.

## Leaderboard scores (v34)
Scores wait in a list; the function at 0x62A4B0 sends them with `call [esi+7Ch]` at 0x62A682 (ISteamUserStats v012, slot 31
UploadLeaderboardScore, method 1 = keep the best) and ignores the result. It is the only upload in the exe. `core/score_guard` hooks
the interface's slot, after checking the offset against the flat function in the game's `steam_api.dll`.

## Music that goes on (v35)
The game plays its music once per start and lets it run through menus and levels. Its stream object keeps the channel in
[obj+30] and clears it in an END callback (0x514390): when the mod stops that channel to play another track, the game plays its
music again at its next chance, so `HookPlaySound` continues the current track instead of starting one. The stream object sets
its volume on the channel itself (0x5134BE, squared); tracks the mod starts get the same. `audio/playlist.hpp` decides what plays.

## v37: the finish, the desktop, the keyboard's state

- **Level finish**: an exit element (behaviour 8) sets the byte `[world+0x1C4]` = 1 at 0x453F2E when Santa touches it and the
  height difference is below the constant at 0x69513C. `Game::Update` (0x4228F0) reads it at 0x422BC1 and changes the game's state
  (`game+0x230`) to 3. Cleared at 0x452344 / 0x4534EB when a level starts. The level can be gone by the next Present, so
  `modes::Frame` also looks at it right after leaving one.
- **Starting a level from within a level** (v120, Restart): what the game does is `game+0x230` (1 main menu, 2 plays, 3 level finished, 4 game over, 5 credits),
  the desktop's own copy is `desk+0x29C`. Desk command 0xE ends in a change of that to 2, and both 0x42DDDE and 0x422536 do nothing when it is 2 already.
  `game::LevelOver()` sets both to 3 for that moment, as before the next level; the loader 0x422840 then finds the name of the level that is there and resets
  it (0x453410), as the game does after a game over. The game object is in ebx when `Game::Update` calls the desktop's update.
- **The desktop from the first frame**: `Game::Update` calls `CDesktop::Update` (0x42D690, ecx = `[game+0x220]`, dt in **xmm1**) once, at
  0x422C87. `WatchDesk` puts a plain jump there. `OnCommand` runs only at the first click, too late for the title screen.
- **Keyboard state**: the input manager (`[scheme+4]`) reads 256 bytes into `mgr+0x4C0`. The mod's hook on the device's vtable was not
  reached in the user's game (reason unknown), so `KeyHold` is fed from that buffer in the scheme's slot 3 unless the hook has been seen.

## v38: rush and Nightmare

- `core::ResolveCreatures(config, together)` is the one place that says which creature rules hold: the settings, Nightmare's, or the
  original ones in co-op. Game code reads the creature settings through it.
- A rush is the Windup and Charge states with `Body::rushing`: it turns at most `kRushTurn` rad/s until it is `kRushFix` m out of reach. The
  flash comes `kChargeSign` s before the touch, so before the direction is fixed at its usual speeds. All numbers: top of `creature_brain.hpp`.
- v39 `brain::Hunt(rules, Santa's run speed)`: everything Nightmare's creatures do differently, in one function. Speeds are shares of
  `game::MoveSpeed()`: chase 1.1, lunge 1.4, charge 1.6, rush 2.0. In the hunt a rush fixes its direction by time (`kFixTime`), not distance.
- `modes::RecordMode`: True Nightmare's bests are stored as mode 6, which is no mode of its own.

## v40: level start
- `CDesktop` GetText 0x42ACE0 (thiscall, base id, plus; ret 8) is called with (5, episode) at 0x42D615 and 0x42DE29, only when level = 1, and its text
  goes to ShowCaption 0x42DAF0 (thiscall, `std::wstring*`, ret 4; xmm2 = s in all, 5.6; xmm3 = s before, 2.0). The caption window is at
  desk+0x2F0: +0x6C in all, +0x70 shown so far, +0x74 still to wait; it hides itself (flags +4 bit 0). Its update is 0x43C0F0.
- Camera state `[cam+0]`: 0 is the normal camera, 3 the demo camera. There is no state for the opening view: cam+4 (its yaw) eases to Santa's.
  So `SafeStart` compares the eye (cam+0x28, +0x30) with Santa's facing, and waits for him to land: he starts up to 18 m up.
- Mod Options: `Categories()` holds the list under All settings, then the first page, Co-op and the summary (`kMainGroup`, `kCoopGroup`, `kSummaryGroup`).
  `Row::open` opens a page. v48: the styles, the questions and "keep your changes?" are lists (`ListView`) on the hub's buttons; what they set is in
  `core/play_styles.cpp`. A page's button box has two places (`kButtonAfter`): below 2 or below 5 settings.

## Sidestep and shaders (v45)
- Santa's movement (0x427CB0) is "forward" (bit 2, or bit 4 x the slower speed at settings +0x2C) turned by RotY(-yaw), made by 0x4885C0
  (cdecl: matrix, axis, radians): 0x4285C8 on the ground, 0x428446 in the air. `strafe.cpp` shifts the angle in those two calls only.
- Keyboard table (`[scheme+4]`, counters from +0xC in the order of the DirectInput codes at 0x686CC0): A +0x34, D +0x40, S +0x7C, W +0x8C,
  arrows up +0x144, down +0x148, left +0x14C, right +0x150, Ctrl +0x130, Alt +0x138 (either one held: no movement keys).
  The scheme turns the mouse's x (+0x1E8 of the manager at 0x794500) into out[1].
- The game makes its shaders on first use. `shader_ahead.cpp` remembers the code and hands out one made at the start.

## High ground (v49)
- `creature_brain.hpp`: `noWay` = it can't get to him from here (the strike's way was probed, a charge ended at a step, a hit came from above, or the
  landing search found nothing); it lasts `kNoWay` s or until he moves 1 m. With `noLanding` it keeps `kKeepOff` m away and throws.
- `Perch` counts the time out of reach for all of them; `creature_ai::Perched()` lets a snowball push him off (moves.cpp). Log: "he stood out of reach for".
- The test "high ground" in `TestCreatures` lets one creature deal with Santa on 324 ledges and posts; 181 of them were safe before.
- Tests run in parts: `ctest -j 6`. `scit_native_tests` alone runs everything, with names only those groups.

## The Long Way Home (Homeward, v50; laid anew for Rewrapped)
- Ids 31-35 (`kHome`), plans `random/blueprints/home1.inc` .. `home5.inc`, `chapter_levels = 4`. The plans are written by a generator outside this repository.
- They use pieces of our own (`own_pieces.cpp`), so like the calendar they need those installed: `OfOwnPieces(id)`.
- `turn <element> x z y [clear]` in a plan: a big piece that turns or swings by itself.
- One string literal holds 16 KB at most: a long plan is two literals, one after the other.
- `mixed` in a plan: at least 30% narrow floor (trunks, platforms and drums count as one place each) and 20% in places of 4 x 4 tiles and more.
- `look home`: houses and firs close by, lanterns all along. New looks go at the end of the tables, or the older chapters change.
- `Theme(31..35, dir, level)`: the sky by level. `[31]`..`[35]` in scit-hard-themes.ini change all four levels of one.
- The level-completed window after 35/4 says "Merry Christmas, Santa!" (`CompletedThunk`, the second of `kRvaTitleCalls`).
- A change to the look or the rule needs `kPlanBuilderHome` raised; a changed plan shows by itself.

## The exit and the piece under Santa (v51)
- `0x4302C0` (called from the player's update near `0x453C7C`, once per grid cell of 6 m) walks the cell's elements (`+0x6C` next). Skipped:
  element flag bit 0, type flag bit 15. Footprint: type flag bit 7 = a square, else round, half size `type+0xF4`, grown by Santa's radius.
  It takes an element when `Santa.y - element.y` (signed) is smaller than the best so far, which starts at 10 and then holds the absolute
  value. So of two at the same height the first wins, and one above Santa wins over one he stands on.
- `0x453F06`: the taken element's behaviour 5 / 7 / 8. For 8 (exit) the level ends when `|element.y - Santa.y| < 0.2` (`0x69513C`), for a
  jump pad the limit is 0.3 (`0x695144`).
- An exit level with its floor tile ties with the tile: the level may never end. The originals put the exit's top 1 m over the pavement.
  `Settle()` in blueprint.cpp does the same for every plan, the scenery keeps 3.6 m away, and `Check()` reports any piece at or over the
  exit's height within reach of its top. `SCIT_FLUSH_EXIT=1` builds the old way, to see the check fire.
- `lamps <0..1>` in a plan: lanterns at open sides whatever the look. Lanterns can be
  stood on, so more of them can open a short cut past a checkpoint; the check for that shows it.
- The game stops its loop while its window is not in front, so nothing can be tried in the running game from a script in the background.

## The mod's own soundtracks
- `music_source` 6 Starlight, 7 Nocturne, 8 Fireside. `audio/carol_places.hpp` says which file plays where (pure, tested): 93 places, the same names in all three.
  `PlaceNow()` in music_player.cpp reads the session's level, the mod's chapter in the slot and the game's own "exit reached" flag (world +0x1C4). One piece goes round until the place changes.
- FMOD plays MIDI with Windows' gm.dls: velocity, CC7 and CC11 each count 40*log10(v/127) dB, and there is no reverb. So the music player puts FMOD's SFXREVERB
  and a limiter on the channel of every own piece (`audio/hall.hpp`, `GiveRoom`), both after the channel's volume. An effect has to be taken off before it can be released.
- **Making the music**: `tools/scores/<santa|home|advent|rosso|extra>_<starlight|nocturne|fireside>.txt` hold the pieces (chords, melodies in ABC, layers; the format is
  described at `load()` in tools/compose.py), samples.py the first nine. `tools/make_music.py` writes them, records each with the game's own fmod.dll through `render_music`
  (no sound, no game), levels all to -14 LUFS (`levels.json`) and reports what rubs, leaves an instrument's soft range or is shrill; `--similar` finds pieces that are too much
  alike; `--assets` takes them into assets/carols and setup.rc.in. Several `--part k/n` can run at once.
- `tools/carol_tunes.py` has the old tunes, note by note, for `{Name first-last}` in a score. They were typed from memory and
  checked for bar lengths only; nobody has compared them with a printed source yet.
- `music_probe --own` (in the game's folder) walks through the places on the real FMOD: slowest frame, one piece at a time, no effect left behind.

## Blizzard, the first-person mode (v54)

Found for `native/shooter/` (all for the exe with TimeDateStamp 0x64A72F36).

- **Camera look-at, 0x4765E0**: `thiscall`, `ecx = camera + 0x20`, arguments (eye*, target*), `ret 8`. It stores the
  target at +0x14, the yaw at +0x20, the pitch at +0x24, the distance at +0x28 (never under the float at +0x2C) and
  the eye at +8. `Camera::Update` ends with this call (0x424EAE); the mode calls it once more right after, with the
  eye at Santa's head and a target one metre along the view, so every later reader gets a first-person camera.
  First bytes: `55 8B EC 83 EC 10 8B 55 0C 56 8B F1`.
- **Input manager** (`[scheme + 4]`, also `[0x794500]`): mouse button counters at +0x1A4 + 4·i (left, right,
  middle, …; one more per read while held, so 1 = just pressed), mouse x at +0x1E8 and y at +0x1EC (ints: the raw
  counts times the float at +0x4BC, cut off), wheel steps at +0x1D4. The read itself is `GetDeviceState(0x14)` near
  0x611D95.
- **Keyboard scheme, 0x42BA60**: a left click is a jump, the right button held is "forward", mouse x turns. The
  mode hides the two buttons and the x count from the scheme for the length of its call and puts them back.
- **Main menu** (`MainMenu` in ui/interface.cui): buttons at x 90, 460 × 44, at y 164 / 228 / 292 / 356 / 420 and
  Quit at 540. There is no free row, so with the mode's button the eight rows are 56 apart from 164.
- **The level is over**: the byte at world + 0x1C4.
- Santa's own model in the main pass has a 2048 × 2048 texture at one of the first stages; his shadow pass has not.
  That is how the mode leaves his body out and keeps his shadow.

## The Original weapon style (v100, Blizzard)

`blizzard_style = 2` is look 3 of `view_mesh`: the weapons as the game itself would have made them. `tools/original_weapons`
(`python export.py`, needs numpy) makes `native/resources/original_weapons.bin`: eight weapons, a shell, a bauble and a star,
with their corner shading, and our own painted surfaces. It holds no game data: a surface taken from the game is only a picture's
name and a rectangle, cut from the player's own files by `original_art.cpp` when it is first wanted (about 50 ms for all).

- Measures, hands and animations are the Festive ones (`look4::Make` takes their `RigData`); `RigData::plain` leaves the drawn rim out.
- Corners carry their colour halved (pictures are drawn times two) and `255 - alpha` = how much they glow.
- `toy.hlsl`, `finish.w` = 1: soft sky light, hardly any shine, holes where a picture is clear (snow drops).
- What moves elsewhere than on the Festive weapon (the SMG's wheel, key and scarf, the rifle's bow): `look4::Move`.
- Test groups that need the game's levels say "All 0 checks passed" when the paks are not up to four folders above the test program.
- **v101**: the same file also holds what was made anew for the two other styles (21 models): 11-13 the Festive SMG, rifle and shotgun,
  14 / 15 the Minimal launcher and star cannon, 16-20 wooden stocks and the knife's bow for the other Minimal ones. `look4::Anew` puts a whole
  model from the file in the old one's place and keeps its measures; `look4::With` adds a part to one still built in the code.
  `RigData::made` marks a model that has its shading and final width already, so neither is worked out a second time.
- Surfaces 0 and up are the file's own; below 0 the model asks for one of the mod's painted ones.
- `export.py` works the shading out anew each time (slow). `SCIT_BAKE_KEEP=<folder>` keeps what it worked out and takes it from there.

## The creatures' attacks (v102)

- What they do is told by `shooter::Attacks` (one `afx::Shot` for each attack); `attack_fx.cpp` turns that into models and
  soft pictures in view space; `viewmodel.cpp` (`BuildAttacks`, `Draw`) draws them in the game's depth buffer. Only looks:
  damage, times, areas and parries are where they were. For every weapon style; there is no setting for it.
- The soft pictures are the game's own (`fx_fireshapes`, `fx_steam_02`, `fx_01_c`, `fx_fire_02`, `misc_01_c` from
  `data_textures_win32.pak`), read on a second thread (about half a second) and laid on one sheet of 2048 x 1024 with the
  painted ones (`attack_art.cpp`). Nothing of the game is in the mod. If they can't be read, `afx::Ready()` stays false and
  `Items` gives the older effects (`vm::BuildFx`), which the platform game's own attacks still use.
- The sheet's colours are times its alpha, and it is mixed in with ONE / INVSRCALPHA: a corner's alpha 0 adds light, 1
  covers. So flames, powder and shadows are one draw: first what lies on the ground, then the cards from far to near.
- The models are 21 to 32 in `original_weapons.bin` (`tools/original_weapons/attacks.py`), not shaded beforehand.
- A mark on the ground ends where the danger ends: the ring is at `afx::kRing` of its picture, which is drawn that much
  larger. Slices without ground are left out. The wave looks at four places of its ring each step (`WaveGround`), so it
  follows the ground and is cut where there is none.
- `vm::AddPart` gathers in one place until `vm::Finish`: finish a lot before anything is added to the next.
- Effects "Soft" and "Minimal" (`FxAmount` .55 and .25) thin out the soft pieces; the marks and the things themselves stay.
- To see them without the game: `SCIT_UI_PREVIEW=blizzard1` with `SCIT_ATTACKS=1` makes `Attacks` give one of each kind.

### Calmer (v103)

- **What is lost stays behind.** Everything that comes off a flying thing was placed from where that thing is now, so it
  flew along with it and seemed to hover round it. `Shed` places each piece from where the thing was when it lost it
  (`Was`: speed and fall, `Shot::fall`), without keeping any state. With fewer pieces a trail is shorter (`Stage::Trail`),
  not thinner: thinned out it is a row of dots.
- **The raven** still had the trail of v63 (36 pieces a second, whatever the settings said) under that of v102. Now it
  loses two or three feathers as it tips over, one now and then on the way, and thin snow (`StepBirds`, `lose`); they are
  `g_flakes`, so they hang where they were lost. While its star says "now", its blue mark is not shown (`BirdCued`); on
  its way to its place above him it has no mark at all.
- **Landings.** `Is::Shatter`: the big icicle sticks in the ground, the others fly to pieces (`Splinter`), the rime goes at
  once; the zone lives `kShatterTime` longer for it and hurts no more. `Is::Splat` (`g_splats`): a snowball where it meets
  something; `dir` is that thing's own direction (`ray::Hit`), none when it met him, and then nothing is drawn before his
  eyes. The pink fog of a present no longer comes with a creature's attack.
- **Settings**, apart from Effects: `blizzard_creature_fx` (loose snow, smoke, sparks, feathers: 1 / .5 / .2),
  `blizzard_marks`, `blizzard_parry_star` (normal, small, off). A file without the first takes it from
  `blizzard_effects`, which had a say over these effects before. What hurts and where it lands is never made less.
- Marks and stars have a largest size on the screen (by their distance), so close by they do not hide what they mark.

### His own hands, moves and shots (v104)

- **Reloads and the look at a weapon** (`shooter/view_mesh_moves.inc`): one table per weapon (`PlanOf`) says where his left
  hand is and when, what it holds, when the bolt or the slide is worked and how the weapon is held meanwhile. The sounds
  come from the same table (`vm::LoadSounds`). A key frame is given from a place on the weapon (`Rest`, `Seat`, `Work`,
  `Away`), so the three styles share it; only the Original machine pistol has its own (wheel out, wheel in, wind the key).
- **Gloves**: `blizzard_gloves`, six colours for all styles (`GloveTint`; the felt's picture is kept grey for it).
- **Slide**: model 33 (`art::kLeg`) twice, turned against his view so that they stay level (`Anim::pitch`, `slideWay`). They are
  drawn three times as large and as far off: the same picture, but always behind the weapon. Never over the crosshair (tested).
- **Dash**: it is over in .18 s; what is seen of it lasts .40 s (`g_dashAt`).
- **`shooter/shot_fx.inc`**, drawn in the level with the creatures' effects: `Flash` (the fire at the muzzle; with `minor` the
  smoke, sparks and paper it leaves), `Trail`, `Dent`, `Met`, `Bits` (by `enemy::Role`), `Skid`, `Speed`. `Shot::much` is their own
  share of pieces. With `afx::Ready()` false the flat ones of before are used, all of them.
  The weapon has another lens than the level: `MuzzlePlace` gives the place that looks to be at its mouth. `Look::worldFlash`
  keeps `look.flash` for the light on the weapon only.
- **Marks** keep the level's light: their pictures mostly take light away (alpha without colour) and add a little where
  something is thrown up (colour without alpha), so they fit in the dark and in the sun.
- **What was hit** (`shooter/surface.cpp`): the ray knows only the collision shapes, and those are boxes, up to 1 m off
  what is seen. The level's file is read again on a thread of its own (.1 to .4 s, 2 to 5 MB), and the shot's line is followed
  from .6 m before to 1.2 m behind the box to the first triangle: place, direction, colour, and by the picture's
  name and colour snow, stone, wood, ice or something soft (.02 ms a shot). Model names are written with capitals in
  `elements.txt`, stored without. What moves is left out: there is dust, but no mark that would hang in the air.
  Measured with 9000 lines on eleven levels: 63 to 91 % found; most of the rest go through a fence or past a round thing.

### A parry with weight, his own legs, the rifle (v105)

- **Legs in a slide** (`shooter/view_mesh_legs.inc`): the boots are the game's own, cut from `santa_claus_01.crf` by their bones and
  their place in his picture (`arms::Boot`: v above .703). His trousers in the model are only .2 m long, so between boot and
  hip a leg with a knee is built every frame and laid on the trousers' own piece of the picture: the front of the leg is
  u .396 to .652, its back .652 to .846, the seam outside behind. Without the file there are no legs. `blizzard_slide_legs`.
  The model of v104 (33) is gone; its number is the red snowball's now.
- **Parry** (`moves::kGuards`, `Guarded`): a pose for each weapon that is reached in .06 s, held to half of `kGuardTime` (.46 s) and left
  again; the window that counts (`math::kParryWindow`) is as it was. A shot taken after it brings the weapon back at once.
  `Anim::met`: s since it met something: the weapon gives, shakes and throws it off (`Gave`). The pistol's left fist: `GuardFist`.
  `Is::Clash` is drawn .5 to .7 m before his eyes, for a troll's head is nearer than its middle by more than a metre.
- **The cane looked at**: every other time (and always with Knife tricks short or off) he turns it between both hands and rings
  its bell; the left glove is the rifle's, set on the cane by its foot (`CaneHand`). In the tricks it is held high enough for the
  whole round to be seen.
- **Snowballs** (`attacks.py: ball`): a pressed one: flats, four finger dents, blue in the hollows. The red one (which only a
  parry just before it answers) has a shape of its own. `kDusk`: by night no whiter than the snowmen.
- **Candy Cane Rifle**: a stock, a body and a handguard of wood; the cane is its barrel. The magazine, the bolt's knob and the bow
  are where they were, so the reload and the look at it did not change.

### No danger is a flat picture any more, and the shotgun is fed through its hearth (v106)

- **On the ground** (`attack_fx.cpp`): `Bank` is a low ring of broken snow made every frame, lit from inside by whatever shines in
  the hole; `Crystals` is a ring of ice that grows out of the ground; both follow `Shot::ground` and leave out what has none.
  The hedgehog's quills (`Patch`) shoot up one by one out of such a hole and go down again; the falling icicles' mark is crystals
  and a snowflake of ice (`IceMark`), which breaks when they land; the raven's ring (`Rime`; `minor`: it is on its way down) and
  the portal have theirs. What stands on the ground ends where the danger ends (tested). The frost itself is still a picture and
  is there at once: the crystals need a moment, and he must be warned in time.
- **Over a head**: the blue snowflake is a solid one (`kFlake3`), made of bars with an edge along their middle.
- Shapes 34 to 38 in `attacks.py`: a quill, two groups of crystals, the snowflake, a star. Left as pictures: flames, powder, light
  and the raven's shadow.
- **The Chimney Shotgun's reload** (`view_mesh_load.inc`, Original only): the hearth's near grate is `kDetail`, hinged below. A second
  left hand holds a shell between thumb and mitten. The knit is one skin and cannot be bent, so six stages of it are made with
  the weapon and stored with it as parts `kFeed` and on, which are never drawn but there. A shell's corners stop at the wall.

### Every weapon has a voice of its own, and the bolt is held by its knob (v107)

- **Why**: all seven shots of `sfx_synth.hpp` are one recipe (a burst of noise and a falling thump), and `Refined` (Soft) takes the
  highs away where they differed: pistol and sniper were 91 % alike in what is loud, and all weapons shared seven reload sounds.
- **Weapon sound: Unique** (`blizzard_tone` 2; `sfx_voices.hpp`): each weapon is built of what it is made of (`Knock` by material,
  `Bits`, `Paper`, `Rub`, `Tube`, `Lake`, `Teeth`, `Hum`), four versions of every shot (never the same twice running). Nothing above
  4 kHz, no louder than Soft. Crisp and Soft are as they were. `Make` gives two channels at `kStored` (22050 per second); they are
  stored in the DLL as 900 + `Number(gun, slot)`. `sfx::Voice` says false if the set is not chosen or has no such sound: then `Play`.
- **When they are heard**: `vm::LoadCues`, `DrawCues`, `WorkCues` come from the same tables as the hands and give the moment something
  stops or clicks; `voice::Lead` is how long a sound runs before that. The pump and the bolt after a shot were silent before (and
  still are in Crisp and Soft).
- **Play sample** (`shooter::Rehearsal`): the whole weapon as in play, drawn, fired, reloaded, for all three sets.
- **The bolt** (`view_mesh_bolt.inc`, all three styles): one clock (`Times`) for the bolt, his hand, the jolt and the sounds. The hand opens
  on its way (six baked steps, `kFeed` and on, as the shotgun's), closes round the knob and keeps exactly its distance to it
  until the bolt is down (tested). A shot out of the scope has a quicker clock (`Anim::quick`), done in `kScopeBack`.
- **Tests**: a CHECK inside a helper only left the helper, and the group still passed; `g_failed` counts them all now.
- **Linking**: the DLL is linked incrementally and never gets smaller. Delete `build/rel/d3d9.ilk` and `d3d9.dll` before an install.

### One set of sounds, as loud as the rest, and hits that belong to it (v108)

- **Crisp and Soft are gone** at the user's wish, with the row *Weapon sound* and `blizzard_tone` (still read, and ignored).
  `sfx_synth.hpp` only holds what is no weapon and no hit: ice breaking, finds, bursts of creatures, warps, throws, being hurt, a parry.
- **Loudness**: v107 was levelled by K weighting, which counts bass in full; to an ear at an ordinary level the shots were 5 to 9 dB
  below the hits. `voice::Loud` is now half that and half A weighting: shots about -14 to -17, small things about -22, hits about -16. The
  tone is the same: `Fit` turns down what would not fit for a moment instead of bending it.
- **The ceiling** (`sfx_ceiling.hpp`, `CeilingEffect` in `sfx.cpp`): several sounds at once may be more than 1; an effect on the output
  turns them down together, 2 ms ahead. IXAPO is written out: `xapobase.lib` does not link with the static C library.
- **Hits** (`voice::Marks`, set `kMarks`): snow on wood (four of them), two rising notes of glass for the head, two falling notes of wood
  for the last one, in D as the star's chord. Every one is at least 10 dB above every shot in its best third of an octave.

### Every Original weapon its own colour, a richer launcher and star cannon (v109)

- The rifle, the Icicle Rifle, the shotgun's stock and the launcher all had the game's brown planks. Now: rifle cream with red bands, Icicle Rifle
  ice blue with silver, shotgun soot black, launcher honey wood, star cannon violet and gold; knife, pistol and SMG as they were. No setting.
- `toywood` (kit.py) is planks without a colour of their own: any tint can go on it. The game's planks can only be tinted within brown.
- **Launcher**: painted bands (`folk`), rivets, a painted great bauble (`dred`), a garland of the game's own snowy fir, two small baubles on a hook
  (`kDetail`, `look4::Move`). **Star cannon**: the night in a glass (`sky`), a star field of our own (`field`), blue stones, gold stars and rays, a
  moon, planets that go round a small sun and hurry after a shot (`kDetail`).
- `Surface::own` = 2: a piece of a game picture with what is see-through in it (`fir`); `Read` weighs its colours by how much is seen.
- All 40 places for surfaces (`paint::kArtCount`) are taken now; one more needs a higher number there.

### Detailed, Simple, Minimal (v110)

- `blizzard_style`: 2 Detailed (look 3, the default), 3 Simple (look 4), 1 Minimal (look 1). 0 was Festive: a file with it is read as Detailed.
  The Festive weapons (look 2) are out of the menu, with their "Dark rim"; the code stays, because the Original ones take their measures,
  hands and animations. To offer them again: a value for them in `WeaponLook` (`vm::SetLook(2)`), in `ParseConfigToml`, in the menu's row and in
  `bake_blizzard.cpp` (they are not packed ready-made any more, 12 MB; without that the first sight of each would hold a picture up).
- Simple is the Original style without the decoration, in the same colours: `tools/original_weapons/plain.py`, models 39 to 45 of the file
  (`look4::kPlainer`). Knife and shotgun are one model for both looks and are made only once.
- New on the Detailed ones: the pistol (gold edges, three stars in a purple panel, holly), the SMG (panels, a cog on the key's axle, `tinsel`),
  the rifle (panels, bands with gold lips, a peppermint in the stock, fir, holly), the Icicle Rifle (v111: silver instead of gold: snowflakes in
  dark blue panels, silver edges, blue stones, fir and small icicles). Pieces for more of it: `stud`, `inlay`, `gear`, `holly`, `snowflake`,
  `icicles` in guns.py.
- A model more or less in the file: `art::kModels` must say how many there are, or none is read and the Festive ones are shown.

## Sound effects and things to collect (Definitive edition)

- **Sound effects** are opened by `System::createSound` through the thunk at 0x513488 (one call, 0x4C4264): the name is a path like the music's,
  the mode `(0x20 + looped) << 4`, with 0x10000 (in the background) for most. No exinfo. `audio/old_sounds.cpp` opens the old games' file
  of the same name right after it, and `playSound` gets that one instead.
- **Things to collect**: an element's look comes from its type alone (`elem + 0x04`). Every type and model is loaded at the start, so another
  type of the same behaviour (6) and variant (+0x120: 0, 1, 2) can be put there at any time: `gameplay/collectibles.cpp`. Presents 343 to 345,
  vegetables 728, 730, 729, eggs 731, 733, 732 (by variant).
- *Santa Claus in Trouble... Again*: its twelve levels are the HD game's chapters 2, 3 and 5 (91 to 100 % of the pieces are the same).

## Level names and stories (2026-12-22)
- `native/menu/level_stories.hpp`; Rosso's names are in `random/blueprint.cpp` (both mods show them). Written from the level files:
  `scit_level_view` now also draws the HD game's levels (its own texture names, views along the presents), from a folder with the paks unpacked.
- Found on the way: levels 101-104 are 002-005 and 401-404 are 007-010 of the 2002 set (`001`-`010`), with more scenery and creatures.
- The game's own names pass through `NumberThunk` (pause, after a level) and `NameLevel` (the caption at the start).
- Play's rows are the page's rows 4-7 as in the lobby, so `RowCommand` serves both; the elements are `Opt0`-`Opt3`, and `Pick0` / `Pick1` for the
  hero and his version, all in the button's left / right mode (+0x164 = 2). The overlay draws over all of them.

## Old and new pieces under one name (2026-12-22, measured, nothing built yet)
- The three games' `data/elements.txt` and the HD game's `settings/elements.txt` name their pieces alike. Of the pieces placed in the HD game's 20
  levels 81% have a piece of the same name in the game of 2002 or in "Again"; most of the others only have another name there (houses, trolls,
  snow platforms). Of those in Rosso's 21 levels 67% have one in the HD game, nearly all with the same radius; what is missing is mostly his
  own plants, earth beds, leaves and flowers.

## What the game hides in black (own measurements, 2026-12-23)

- **Black feet.** Houses, chimneys and the lowest pieces of walls (`House_*`, `Kamin`, `BuildWall_*_End`, `Wall_*_End`) carry a second
  picture whose alpha fades them to black at the bottom: `overlays_01_c` (DXT5, 2048 x 2048; the black patch is u 0.887 to 1, v 0 to 0.172) and
  `overlays_03_c` (u 0 to 0.115, v 0.25 to 0.385). The hills (`hill_01`, `hill_01_b`, `hill_02`) end black in their own `hills_01_c` (v from 0.66
  on). Before a black sky that hides where they end; over a lit valley it is a black box in the air. `rendering/backdrop_plan.hpp`:
  `SoftenFade`, `SnowyFoot` make copies without it, `backdrop.cpp` `PutSoft` puts them in for those draws only.
- `House_02` and `House_03` have scraps of other pictures on their long sides up to the eaves (0.42 of the height): the black hid them.
- **Wall pictures** repeat: `buildwalls_01_c` 3 x 3 m, `rockwall_01_c` 3 x 2 m, `wall_01_c` 3 x 3 m. In a .crf the number after the names of
  the pictures has bit 2 set when a picture repeats; then the stored u and v run from -3 to 3 instead of 0 to 1.
- **Light.** A lit piece is picture x (light from above and below, by its normal, x lightmap + sun) with the numbers of
  `settings/environment_01.txt`, times 1.8 (measured on snow and walls in pictures of the game).
- In a pixel program, never multiply a direction taken from `ddx` / `ddy` with a world position: at 150 m from the middle of a level its small
  error moves a picture by half a metre and the stones turn to dots. Snap it (`scenery.hlsl`, `solid`).
## The Definitive edition's screens round a level (2026-12-23)

- `menu/definitive_flow.hpp`: places, pointer and key steps (TestFlow checks that nothing overlaps and that keys and pointer reach the same items);
  `definitive_flow.inc`: what they show and do; `overlay/overlay_flow_definitive.inc`: the drawing. `g_book.screen` 0 is Settings.
- A game command given from the mod's own frame is undone by the desktop's next update: `Later()` keeps it for BookAfterDesk; inside the game's own command
  (`game::CommandsCount()`) it goes at once.
- The pause menu: the game's own window stays open with its elements hidden, so everything that hangs on it goes on. Leave Level is command (8, 1).
- The ten levels of 2002 are episode 0, levels 1-10 of the session (`game::CountClassicLevels`).
- An old game was added when its title is in `bin_win32/textures/ui` (rr, ct, ag `_title.dds`): the importer writes those last. `definitive-import.exe --add
  <0 Rosso, 1 2002, 2 Again> [folder]` remembers the paths in `santa-rosso-old-games.txt`, because the piece lists are written whole and need every game again.
- The old windowed New Game screens (definitive_play.inc, overlay_play.inc) are not reachable any more; the co-op lobby still uses that window.
- Developer check: `SCIT_CHECK="menu; mouse; settings; 71 1 2 1 b"`. Pictures: `SCIT_UI_PREVIEW=flow<1-5>-<focus>` with SCIT_UI_SET, _CH, _PAD, _ADD.

### The guides in a level (overlay_guides.inc, Definitive only)
- `DrawCompass` (the finder), `DrawCheckpoints` (the tag at a checkpoint, the list, the black in between). The other editions keep `DrawGiftFinder` / `DrawTravel`.
- The list is `DrawBook` with `menu::book::kTravel`; its keys stay in gameplay/travel.cpp. `menu::UsingPad()` goes by what moved since it was asked last, so ask it
  every frame. `SmoothTri` is a triangle with smooth edges (the device draws without multisampling).
- Pictures over a real screenshot: `SCIT_UI_BACK=<1920x1080 .bmp>` with `d3d9_harness --ui-shot`; `SCIT_UI_PREVIEW=finder`, `prompt`, `travel`, `travel9`.

### The Deluxe heroes (anim/life.hpp, rendering/foot_fit.cpp, importer/fur.cpp)
- `life::Step` moves what hangs on a hero once a picture (ears, tail, bow, basket; hat, sack, beard), his eyes and his weight; `life::Apply` puts it on the bones in
  every pass, between `footfit::Fit` and `Tailor`. Definitive only. Swaying goes with `santa_anims = 3`, the eyes with the Deluxe look. No clip or speed changes.
- Santa's beard has no bone: his weights (stream 2) are lent a copy where the beard uses the free bone 36 (`BeardShare`). His eyes are the 202-vertex part with a
  128 x 128 picture. The game blinks and looks about for him (`CEyeDynamics`, made at 0x25780, player + 0x15E8) and its shader lays `eyes_lid_01` over
  them, half shut at rest: leave the lids alone. `EyePicture` only moves the iris towards what is near, in a copy. Both are put back in `AfterDraw`.
  `scit_anim_view` does not draw those lids.
- Rosso's "Toe0" is his heel, right under the ankle; the ball of his paw is the bone after it (Toe01). Gaits with `hop > 0` and `kRabbitBones` count on that.
- His Deluxe model and picture are made by the importer (`SoftenJoints`, `PaintCoat`, `AddLids`), so a change there needs the old games added again.
- Previews: `scit_anim_view <game> sheet|gif|feet`, with HERO="<folder>;rossoplus_01.crf;rossoplus_;rossoplus_c" or SCIT_PLUS_VIEW=1; LOOK, BLINK, EDGE, NOLIFE.

**Wobble, cheer, waiting** (`MakeExtra`, poses Wobble / Cheer / Shiver / Stamp of `loco::Chooser`, only with `in.plus`). *Wobble*: `Motion::riding`
(moves.cpp, `g_board.actor`) is known one step after the landing, so it takes over from Land in its first 0.1 s. *Cheer*: `LastFound` counts the presents five
times a second while Deluxe plays; one step from "some left" to "none left" counts, a level that begins complete does not. Standing it is a clip; running
or in the air `anim::Cheering()` raises the free arm in life.hpp, on top of whatever plays. *Waiting*: after 9 s, then every 13 s, only while the breathing
clip plays (`in.rests`: the game's own idle moves go first), shiver and stamp in turn; in Rosso's levels (`cold` false) only the stamp. Rosso stamps with
one paw. Viewer: `extra:0..3`, `CHEER=1`.

**Drawn from the front.** Santa's vertex program (21) is also that of many houses, so "solid undersides" (backdrop.cpp, BeforeDraw) switched culling off for
him too. `IsHero` leaves the heroes out. (This was not the grey patch on his leg, see next.)

**The tip of his right boot** (`ff::ToeTip`). The HD Santa has 48 bones and 322 points of his right boot hang partly on the last (47, `Bip01RToe01`), but the
game uploads 47 (c11 to c151). Those points followed whatever c152 to c154 last held: the front of the boot was pulled up into a sheet with only rim light on
it (flat grey-violet, 56 62 93), seen from the front. foot_fit.cpp gives the tip the toe's own matrix in every draw of him, in and outside levels, whatever
the settings; partner_santa.cpp does it for a partner. Rosso's 49 bones are all uploaded.

**In the menus** (rendering/portraits.cpp): one round of the run is made ahead (30 pictures for 0.42 s, about 0.4 s of work a hero on the low-priority
thread, 5-6 MB) and then only shown by the clock; he stands until it is ready. `life::State` is gone through first, some rounds, so the loop has no seam.
The suit's colour is put on as the picture is shown (`Frame::suit`), so a new colour makes nothing again.

**The suit's mask**: in his picture the nose touches the hat, so the nose is cut out by its place; for the finished picture `FinishedSuitMask` keeps only
what is suit in the plain one (the finish makes the cheeks as red).

**In the air** (loco_state.hpp): the jump's pose goes by the vertical speed and ends at the take-off's, so a jump pad (or a long fall) held one pose. Faster
than 1.12 x the take-off it is `Soar`, falling faster than 1.3 x `Fall` (MakeAir, loops). The dash on the ground is MakeDive over his boots (`plus`).

## What the game leaves out (draw_reach, 2026-12-23)
- Fixed pieces stand in columns of 6 x 6 m (`[level+0x1CC3C0..C4]`: pointers; column +0x04 first piece, +0x08 / +0x0C x and z as ints cut
  towards 0, +0x10 box min, +0x1C box max). `0x4330D0` makes the list again whenever a piece is added; its box is 12 m round the column's
  corner and round each piece's height. Creatures are in the list `+0x1CC3B8`, movers in `+0x1CC3BC`: both are always drawn.
- `0x4333C0` (called at 0x423050, after SetCamera) takes the columns whose box is in the view, then each piece whose middle is nearer than
  1.02 x the far plane (`DepthRanges 0.05 120`: 122 m). The fog is closed at 119 m. `Hill_01_Large` sticks out of its box by 8 m,
  `Hill_Vulcan_01_Large` by 17 m: 1482 of 32144 placed pieces do. They went while in view.
- The renderer then tests each mesh by its own box (0x494390) and by the far plane + 20 m.
- `0x436A20` draws the second model (`Resource ... 1`) beyond `DetailRange` (object +0x6C, distance +0xBC): creatures, 20 to 60 m.
- `rendering/draw_reach` widens the columns' boxes from the level's plan (`plan::Columns`), puts 1.5 for 1.02 and 60 m for 20 m (the operands
  at 0x42301D and 0x455DF8) and always takes the fine model (0x436A4E `jbe` -> `jmp`). In 12 levels, 36 views from each of about 12 places:
  931 pieces in view and left out before, none now.
- Bases and trunk copies no longer go with their prop's draw: the prop's box could be out of the view with its pillar still in it.
- `Smoke` (and Rosso's `*_dummy`, `wall_blockade`) are markers: a model of one or two faces that look down, never seen from above. Drawn from
  both sides they lay in the grass as a blue triangle beside every campfire. `IsMarker()` leaves them as the game draws them.

### Walls and hills down to the ground (`world_feet`, Grounded Scenery: Full)

- The game fades the feet of houses and walls (`overlays_01_c`, `overlays_03_c`) and of hills (`hills_01_c`) to black, for its black abyss. In front
  of a snowy valley that is a black box. For those draws only, `PutSoft` puts in copies without the black.
- `MeshFoot` (levelwalk) finds the lowest edges of each wall's mesh; `WallDown` goes on from them in the wall's own picture. The outside of an edge is
  known, so a wall seen from behind is lit from its real side, as the game does (`VFACE` in scenery.hlsl).
- `Ways` draws lines over every floor and across each jump. A wall that would cut one stays as it is, with its straight row (`OpenRuns`): without
  this the pillared hall of 5-1 was walled up. 26 of about 2,700 walls did; none now. A wall with a floor on both sides stands in it and stays too.
- The houses keep most of that dark (`HouseFade`: 85 % at night, 70 % by day), and the stone under them is as dark (`HouseFoot`). Walls get darker the
  deeper they go (`Darker`, `WallDeep`). The dark is the game's own look; only pure black with an edge looked like a box on the snow.
- `OpenArches`: a straight row of walls between two that go 3 m deeper is a gateway or a bridge and stays open (4-4, 1-3).
- `DirectionalLightAngles` (yaw, pitch): the light goes along (cos yaw cos pitch, sin pitch, sin yaw cos pitch) (0x489070, called from
  `Environment::Apply`), NOT with the camera's sine and cosine. With them swapped the added walls were lit a quarter turn off: grey under blue (`ToSun`).
- Light on a piece = picture x (ambient by normal.y x lightmap + sun x N.L x min(lightmap, shadow)), every light being TWICE its setting (0x4BA330, 0x4BA570).
  The lightmap where walls end runs from 0.2 to 1 (median 0.78): `MeshFoot` keeps where each foot edge lies in it, `LightFeet` reads it, and the wall
  goes on as light as it ended. With one fixed value there was a step under most walls.
- `world_feet = false` (Partial) gives the same plan and bases as before, corner for corner, in all 41 levels.
