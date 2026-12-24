#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/blizzard_keys.hpp"

namespace scit::core {

enum class WindowMode {
    Vanilla = 0,
    Exclusive = 1,
    Windowed = 2,
    Borderless = 3,
};

enum class VSyncMode {
    Vanilla = 0,
    On = 1,
    Off = 2,
};

enum class FramePacingMode {
    Hybrid = 0,
    Sleep = 1,
    None = 2,
};

struct ModConfig {
    bool combinedMenu=false, unifiedAudio=false, fpsShell=false;
    float hudSize=1, hudAlpha=1, barTime=1.8f, swayAmount=1;
    bool damageArrows=true, hitMarkers=true;
    // [General]
    int schema_version = 4;   // 3 (v74): creature_attacks belongs to the Adventurer preset; 4 (v90): the World look ([World], scit-shared.toml)
    bool enabled = true;

    // [Display]
    WindowMode window_mode = WindowMode::Vanilla;
    int monitor_index = 0;
    int width = 0;
    int height = 0;
    int refresh_rate = 0;
    VSyncMode vsync = VSyncMode::Vanilla;
    bool high_dpi_aware = false;

    // [Graphics]
    int msaa_samples = -1; // -1 = vanilla
    int anisotropy = -1;   // -1 = vanilla

    // [Performance]
    int fps_limit = 0; // 0 = disabled, [30..150] safe range
    FramePacingMode frame_pacing = FramePacingMode::Hybrid;
    bool show_fps_counter = false;
    int hud_corner = 2;            // mod HUD pills: 0 top left, 1 top right, 2 bottom left, 3 bottom right
    bool show_frametime_graph = false;

    // [Camera]
    bool camera_enabled = false;
    float fov_degrees = 100.0f; // Vanilla global.txt CameraFOV = 100
    bool ultrawide_aspect_fix = false;
    bool camera_recenter_enabled = false;
    std::string camera_recenter_key = "R";
    float camera_smoothing = 0.0f; // 0.0 = vanilla (rigid follow), up to 1.0 = strong smoothing
    float camera_distance = 1.0f;  // x the original (0, 3, -7) offset distance
    float camera_height = 1.0f;    // x the original 3 m camera height
    bool first_person = false;     // the original game through his own eyes (gameplay/first_person)
    bool camera_free = false;      // third person: the mouse or the right stick turns the camera all round him, whatever the controls (gameplay/free_camera.hpp)
    bool camera_look = false;      // the right stick / mouse also look up and down
    float camera_follow = 0.0f;    // 3D analog: how fast the camera comes back behind him (x 90 degrees a second; 0: it stays where it was turned)

    // [Controls]
    bool controls_enabled = false;
    float mouse_sensitivity = 1.0f;
    float left_stick_deadzone = 0.15f;
    float right_stick_deadzone = 0.15f;
    float right_stick_sensitivity = 1.0f;
    bool invert_camera_x = false;
    bool invert_camera_y = false;
    float rumble_scale = 1.0f;
    std::vector<std::pair<int, int>> key_remaps;
    std::vector<std::pair<uint16_t, uint16_t>> gamepad_button_remaps;

    // [Gameplay] (All configurable; gameplay-altering ones trigger leaderboard guard)
    bool gameplay_enabled = false;
    bool jump_buffering = false;
    int jump_buffer_ms = 120;
    bool coyote_time_override = false;
    int coyote_time_ms = 100; // Vanilla character.txt = 0.1s (100ms)
    float air_control_scale = 1.0f;
    float santa_speed = 1.0f;      // Santa-only turbo: run, turn, jump momentum (jump height unchanged)
    // v21: one choice a move, the same in every mode (the Santa page).
    int santa_dash = 0;            // RB / Left Shift: 0 off, 1 short + sprint while held, 2 long (as long as held)
    int santa_ledge = 0;           // 0 off, 1 grab + climb, 2 full (hang, along the edge, leap, low blocks)
    int santa_dash_style = 0;      // v23: from the ground 0 a hop (a jump as well), 1 along the ground
    int santa_sack = 0;            // X / F: 0 off, 1 swipes, 2 three wide swings; both with the spin in the air
    bool stomp_kills = false;      // landing on a creature defeats it and bounces Santa
    bool gift_finder = false;      // LB / Tab: arrow + distance to an uncollected present
    int gift_finder_mode = 0;      // 0 hidden first (lonely presents away from the trails), 1 nearest
    bool checkpoint_travel = false; // Y / E at a reached checkpoint (or the level start): travel between them
    // v20 creatures (Creatures page).
    int creature_fight = 1;        // v24: 0 calm, 1 normal, 2 fierce (charges, combos, parried with a swing)
    int creature_reach = 3;        // v26: Santa out of reach: 1 leap, 2 throw, 3 both, 0 wait
    int creature_where = 0;        // 0 in Adventure, 1 in every mode
    float creature_speed = 1.0f;   // 1 .. 1.75 x, every mode
    int creature_sight = 1;        // 0 near, 1 normal, 2 far
    int creature_attackers = 1;    // at once: 1, 2, 0 = all
    int creature_tough = 0;        // more hits to defeat one, 0 .. 2
    int creature_attacks = 0;      // v73: each kind's own attack on the ground (gameplay/hazards.hpp): 0 off, 1 on
    int creature_knock = 0;        // v37: their hits throw Santa back: 0 never off an edge, 1 off ledges too, 2 far
    int creature_quick = 0;        // v37: shorter warnings and rests, 0 .. 2
    int creature_damage = 1;       // v37: hearts a hit costs in Adventure, 1 .. 2
    int creature_rush = 0;         // v38: runs at Santa that throw him: 0 off, 1 sometimes, 2 often
    // v57 Blizzard, the first-person mode (native/shooter). Its own: no play style or preset of the platform game
    // touches these, and they change nothing outside that mode.
    int blizzard_balance = 0;   // 0 Current, 1 Experimental, applied on level entry
    int blizzard_level = 1;        // 0 easy, 1 normal, 2 hard: how the creatures fight and how hard they hit
    int blizzard_weapon = 0;       // the weapon in the picture: 0 right, 1 middle, 2 not shown
    bool blizzard_bob = true;      // it sways with his steps
    bool blizzard_returns = false; // v77: creatures shot come back after a while (and at a new start from a checkpoint)
    bool blizzard_cut = false;     // v112: the original chapters as made for this mode (more ground, cover, creatures); off: as they were (v113: the default)
    bool blizzard_paths = true;    // v113: creatures fight from their own paths, a hard hit throws them over an edge, a kill gives the dash back; off: they hunt him
    int blizzard_extra = 0;        // v77: creatures the mod adds ahead of him: 0 off, 1 some, 2 many
    bool blizzard_reload = true;   // v62: weapons have clips that are changed (R / X); off: one store, as before
    bool blizzard_dash = true;     // v83: the dodge dash (Left Shift; pad: B twice)
    bool blizzard_slide = true;    // v83: the slide (Left Ctrl while running; pad: D-pad down)
    bool blizzard_ledge = true;    // v83: a jump that just misses an edge is helped up onto it
    bool blizzard_hop = true;      // jump held: the next hop at once, and speed gained in the air is kept
    // v65: the weapon's own picture. Its lens in degrees from top to bottom (smaller: the weapon looks longer and nearer),
    // where it is held beside its usual place in centimetres (right, up, away), and the hand it is held in.
    float blizzard_gun_fov = 54.f;
    int blizzard_gun_light = 80;   // v83: how bright the weapons are drawn, per cent (100: as before v83)
    // v90 the World look (rendering/backdrop), one set for every mode, kept in scit-shared.toml [World] (before v90:
    // blizzard_* keys, Blizzard only). world_enabled: 0 nowhere, 1 in Blizzard only, 2 in every mode (Platform, Blizzard,
    // co-op, Long Night). The Original play styles have 1, the others 2.
    int world_enabled = 1;
    bool world_sky = true;         // the whole sky round the level and snow above and below him
    int world_mist = 1;            // the black below the level as mist: 0 off, 1 soft, 2 bright
    bool world_solid = true;       // platforms, houses and mushrooms drawn from both sides (no see-through undersides)
    int world_dark_corners = 1;    // v85: a floor for the baked light (black corners): 0 off, 1 some, 2 more
    bool world_bases = true;       // v85: floating houses, trees and mushrooms stand on bases into the mist
    bool world_feet = true;        // with world_bases: walls, hills and houses too go on down to the valley (Grounded scenery: Full)
    bool world_mist_surface = true;   // v85: soft drifting sheets where the mist begins
    bool world_hide_far = false;   // v85: floating props far from the route are hidden
    bool world_dark_mist = false;  // v88: the mist's tone: false Original, true Darker
    bool world_valley = true;      // v86: a snowy valley floor under the background houses and trees
    bool blizzard_in_world = true; // v83: effects and things lying in the level are hidden by walls and floors (the game's depth buffer)
    float blizzard_gun_x = 0.f, blizzard_gun_y = 0.f, blizzard_gun_z = 0.f;
    bool blizzard_left = false;
    // v66: the crosshair. style 0 cross, 1 cross with a point, 2 point, 3 circle, 4 none; size, thickness and gap in
    // pixels of a 1080-line picture; colour 0 cream, 1 white, 2 gold, 3 green, 4 red, 5 blue; alpha in percent.
    int blizzard_cross_style = 1;
    bool blizzard_cross_dynamic = true;   // opens with what the next shot may do; off: always the same
    float blizzard_cross_size = 7.f, blizzard_cross_thick = 1.5f, blizzard_cross_gap = 4.f;
    bool blizzard_cross_outline = true;
    int blizzard_cross_colour = 0;
    float blizzard_cross_alpha = 100.f;
    // v67: how much show there is around a shot and a hit (0 full, 1 soft, 2 minimal), and the mode's own sounds:
    // all of them, and its three groups on top (0 .. 1).
    int blizzard_effects = 0;
    int blizzard_hit_effects = 1; // 0 full, 1 reduced, 2 minimal, 3 off (enemy hit bursts & sparkles)
    int blizzard_creature_fx = 0; // v103: the loose snow, smoke, feathers and sparks of the creatures' attacks: 0 full, 1 calm, 2 minimal
    int blizzard_marks = 0;       // v103: the marks over a creature about to act: 0 normal, 1 small, 2 off
    int blizzard_parry_star = 0;  // v103: the gold star "parry now": 0 normal, 1 small, 2 off
    int blizzard_traces = 1;      // 0 off, 1 launcher only (3D trails), 2 all (includes 2D bullet tracers)
    bool blizzard_bullet_holes = false; // legacy 2D wall circles (no depth check)
    struct BlizzardKeys { int v[bkeys::kCount]; BlizzardKeys() { bkeys::SetDefaults(v); } };
    BlizzardKeys blizzard_keys;   // v80: a key or mouse button for every action of Blizzard (core/blizzard_keys.hpp)
    int blizzard_flourish = 0;    // v80: the knife drawn with a trick: 0 thrown or spun, 1 a short spin only, 2 none
    int blizzard_style = 2;       // the weapons' look: 2 Detailed, 3 Simple (v110: the Original ones with and without their decoration), 1 Minimal (real outlines, plain); 0 was Festive
    bool blizzard_slide_legs = true;   // v105: his own legs before him in a slide
    int blizzard_gloves = 0;      // v104: his gloves in every weapon style: 0 red, 1 brown, 2 green, 3 blue, 4 black, 5 white
    bool blizzard_travel = true;  // v127: at a checkpoint he has reached (or the level start), the way to the others
    int blizzard_finder = 1;      // v80: the present finder in Blizzard: 0 off, 1 hidden presents first, 2 the nearest
    int blizzard_parry_key = 0;   // v68: 0 E, 1 Q, 2 V, 3 middle mouse, 4 mouse 4, 5 mouse 5 (the pad: B)
    float blizzard_snd_all = 1.f, blizzard_snd_weapons = 1.f, blizzard_snd_hits = 0.8f, blizzard_snd_pickups = 0.9f;
    float blizzard_fov = 140.f;    // the view, as the game counts it (twice the angle from top to bottom)
    int nightmare_hit = 0;         // v38 Nightmare: a hit costs 0 one heart, 1 two, 2 everything (True Nightmare)
    bool ranks = false;            // v37: S to D at the exit, as a goal in Time Attack and under the levels
    bool key_strafe = false;       // v45: A and D step sideways instead of turning (free_move goes first)
    bool free_move = false;        // 3D analog movement: the stick points where Santa runs, relative to the camera
    // Extra moves.
    int exp_bunny_hop = 0;         // 0 off, 1 keep speed, 2 build speed
    bool exp_wall_jump = false;    // wall jump + wall slide
    bool exp_ground_pound = false; // B / Left Ctrl in the air
    bool exp_super_bounce = false; // bounce kills: a timed jump bounces higher
    bool exp_glide = false;        // hold jump while falling after the double jump
    int exp_low_gravity = 0;       // 0 off, 1 moon (0.6x), 2 floaty (0.8x)
    bool exp_slide = false;        // B / Left Ctrl on the ground: belly slide, faster down slopes, long jump
    bool exp_wall_run = false;     // run along a wall in the air for a moment
    bool pit_rescue = false;       // v17.1: back on the last safe ground instead of dying in a pit
    bool plusSuit=false;
    // The Definitive edition (kDefinitive): who one plays as and how they look. The rest of what it lets one set is above.
    int hero = 0;                  // 0 each game's own hero, 1 Santa everywhere, 2 Rosso everywhere
    int santa_look = 2;            // 0 Classic (2002), 1 HD, 2 Enhanced
    int last_set = 0, last_chapter = -1, last_level = 0;   // Continue: the game (as chapter_levels), the chapter and the level played last, from 0
    bool hd_levels = true;         // Graphics: every level in HD, or as its game came (gameplay/looks.hpp)
    int rosso_look = 1;            // 0 Original (2004), 1 Enhanced
    bool rosso_sky = true;         // Rosso's levels under a day sky, without the snowfall
    bool santa_sky = false;        // v98: and Santa's
    int santa_anims = 0;           // Santa's own run, jump, idle...: 0 the game's, 1 Smooth, 3 Expressive (2: Smooth as in v20, no longer offered)
    bool feet_ground = false;      // v22.1: his boots fit slopes and steps (looks only)
    int suit_colour = 0;           // v17.1 Fun: 0 original, 1 green, 2 blue, 3 gold, 4 rainbow, 5 purple, 6 pink, 7 white, 8 black
    bool present_combo = false;    // v17.1 Fun: presents in quick succession count up, with sparkles and jingles
    // Game mode (Quick setup): 0 Original Game, 1 Creature Hunt, 2 Full Hunt, 3 Time Attack,
    // 4 Adventure (v17.1).
    int game_mode = 0;
    // The four choices before a level (core/choices.hpp). bells: 0 none, 1 some to find, 2 one at the start as well.
    int bells = 0;
    bool choices_made = false;     // the settings have been put into the four choices (once, see choices::Translate)
    bool classic_row = false;      // Classic Mode all in a row, as the game has it; false: any of its levels
    bool extra_levels = true;      // the mod's own levels are installed (the installer asks): false: they are neither shown nor made
    // v64: which of the two mods is installed. 0 the platform mod and Blizzard, 1 the platform mod alone, 2 Blizzard alone: the
    // original game with the fixes, and none of the platform mod's changes or menus. v65: not in the file: each mod has
    // its own installer, and the game sees which is there by their lists (core/plugin_main.cpp).
    int edition = 0;
    float ta_target_factor = 1.0f; // Time Attack: x the computed target times
    // v9 Random chapter: what "Random" in the chapter select plays (false: a new chapter, true: the last one again).
    bool random_replay = false;
    int  chapter_levels = 0;       // which levels the chapters are: 0 original, 4 The Long Way Home, 6 Rosso Rabbit, 8 the Advent calendar; 1, 2, 3 and 5 are no more (the Definitive edition: 7 Classic, 8 the second game)
    bool chapter_tone = true;      // v29: The Long Way Home has its own light, sky, fog and snowfall (false: the original level's)
    bool coop_loopback = false;    // v11: co-op with your own echo (developer test, not in the menu)
    bool menu_tour = false;        // v16: photograph every Mod Options screen once (developer check)
    bool coop_open = true;         // v16: friends may join me through Steam while I play alone
    // v18 the co-op style (the leader's count for both) and the Team rules, each with its own switch.
    int coop_style = 0;            // 0 Standard, 1 Team
    int coop_bubble = 1;           // a fall puts Santa in a bubble: 0 off, 1 limited, 2 unlimited
    int coop_bubble_limit = 3;     // limited: per level, both together (file only)
    bool coop_bounce = true, coop_twins = true, coop_exit = true, coop_combo = true, coop_rank = true;
    void ResetTeamRules() { coop_bubble = 1; coop_bubble_limit = 3; coop_bounce = coop_twins = coop_exit = coop_combo = coop_rank = true; }
    // v125 Blizzard for two (the leader's count for both): out of health he freezes until the friend thaws him, in so long (0 quick, 1, 2 slow);
    // the creatures take more; a weapon one finds is both's.
    bool coop_ice = true, coop_tough = true, coop_share = true;
    int coop_thaw = 1;
    bool coop_local = false;       // v15: co-op between two copies of the game on this PC (developer test)
    float coop_partner_hue = 120.f; // v14: the partner Santa's suit, degrees from red (120 green, 240 blue)
    bool ta_ghost = true;          // v10: Time Attack shows the level's best run as a ghost marker
    std::string preset = "Classic"; // v21: the preset picked last; the menu shows what differs from it
    bool AnyExtraMove() const {
        return exp_bunny_hop || exp_wall_jump || exp_ground_pound || exp_super_bounce || exp_glide || exp_low_gravity ||
               exp_slide || exp_wall_run;
    }
    bool AnyMove() const { return santa_dash || santa_ledge || santa_sack || AnyExtraMove(); }
    bool present_tracker = false;
    bool lock_cues = true;         // v19.1 Adventure: the marker, ring and warning of the lock-on
    bool quick_restart_enabled = false;
    std::string quick_restart_key = "F5";
    bool practice_mode = false;
    bool infinite_lives = false;

    // [Audio]
    float fx_volume = -1.0f;
    float music_volume = -1.0f;
    float interface_volume = -1.0f;
    float ambient_volume = -1.0f;
    float voices_volume = -1.0f;
    int sound_source = 0;          // the Definitive edition's sound effects: 0 each game's own, 1 the HD game, 2 Rosso's, 3 the game of 2002
    int collectibles = 0;          // what lies about in its levels: 0 each level's own, 1 presents, 2 vegetables, 3 Easter eggs
    int music_source = 0;          // 0 Original OST, 1 Classic 2002, 2 Classic+Original, 3 MIDI, 4 Everything, 5 Custom, 6 Starlight, 7 Nocturne, 8 Fireside
                                   // the Definitive edition: 0 each game's own, 1 Santa 2002, 5 Custom, 9 Rosso, 10 Santa HD everywhere
    bool music_shuffle = true;     // random order (never the same track twice in a row)
    bool music_mute = false;       // quick mute without losing music_volume
    float music_midi_boost = 1.0f; // extra loudness multiplier on top of per-pack MIDI normalization (0.5..2.0)

    // [Interface]
    std::string overlay_hotkey = "F10";
    bool overlay_start_open = false;
    bool show_f10_hint = true;

    // [Compatibility]
    std::string dxvk_chain_dll;
    bool pause_on_focus_loss = false;
    bool confine_cursor = false;
    bool block_background_cpu_spin = false;

    // [Diagnostics]
    std::string log_level = "info";
    uint32_t max_log_bytes = 1048576;
    bool crash_diagnostics = true;

    // [Experimental]
    bool allow_unverified_fps = false;
};

// The moves in force (none while the gameplay features are off).
struct ActiveMoves {
    int dash = 0, ledge = 0, sack = 0;
    bool experimental = false;           // any move that needs the extra-move code
    int exp_bunny_hop = 0, exp_low_gravity = 0;
    bool exp_wall_jump = false, exp_ground_pound = false, exp_super_bounce = false, exp_glide = false;
    bool exp_slide = false, exp_wall_run = false;
};
inline ActiveMoves ResolveMoves(const ModConfig& c) {
    if (!c.gameplay_enabled) return {};
    return { c.santa_dash, c.santa_ledge, c.santa_sack, c.santa_ledge || c.santa_sack || c.AnyExtraMove(), c.exp_bunny_hop, c.exp_low_gravity,
             c.exp_wall_jump, c.exp_ground_pound, c.exp_super_bounce, c.exp_glide, c.exp_slide, c.exp_wall_run };
}

// v17.1 Adventure and v38 Nightmare: hearts, lock-on, pieces, creatures that fight.
inline bool AdventureLike(int mode) { return mode == 4 || mode == 5; }
inline bool Nightmare(const ModConfig& c) { return c.game_mode == 5; }
// v90: the World look's details (world_enabled is a part of the play styles: see CopySharedFile).
inline void CopyWorldLook(ModConfig& to, const ModConfig& from) {
    to.world_sky = from.world_sky; to.world_mist = from.world_mist; to.world_solid = from.world_solid; to.world_dark_corners = from.world_dark_corners;
    to.world_bases = from.world_bases; to.world_feet = from.world_feet; to.world_mist_surface = from.world_mist_surface; to.world_hide_far = from.world_hide_far;
    to.world_dark_mist = from.world_dark_mist; to.world_valley = from.world_valley;
}
// v90: aim and sticks, the same in every mode and menu.
inline void CopyControls(ModConfig& to, const ModConfig& from) {
    to.mouse_sensitivity = from.mouse_sensitivity; to.right_stick_sensitivity = from.right_stick_sensitivity;
    to.left_stick_deadzone = from.left_stick_deadzone; to.right_stick_deadzone = from.right_stick_deadzone;
    to.invert_camera_x = from.invert_camera_x; to.invert_camera_y = from.invert_camera_y;
    to.rumble_scale = from.rumble_scale; to.confine_cursor = from.confine_cursor;
}
inline void CopyShared(ModConfig& to,const ModConfig& from){
    to.window_mode=from.window_mode;
    to.monitor_index=from.monitor_index;
    to.width=from.width;
    to.height=from.height;
    to.refresh_rate=from.refresh_rate;
    to.vsync=from.vsync;
    to.high_dpi_aware=from.high_dpi_aware;
    to.msaa_samples=from.msaa_samples;
    to.anisotropy=from.anisotropy;
    to.fps_limit=from.fps_limit;
    to.frame_pacing=from.frame_pacing;
    to.show_fps_counter=from.show_fps_counter;
    to.hud_corner=from.hud_corner;
    to.show_frametime_graph=from.show_frametime_graph;
    to.fx_volume=from.fx_volume;
    to.music_volume=from.music_volume;
    to.interface_volume=from.interface_volume;
    to.ambient_volume=from.ambient_volume;
    to.voices_volume=from.voices_volume;
    to.music_source=from.music_source;
    to.music_shuffle=from.music_shuffle;
    to.music_mute=from.music_mute;
    to.music_midi_boost=from.music_midi_boost;
    to.combinedMenu=from.combinedMenu;
    to.unifiedAudio=from.unifiedAudio;
    CopyWorldLook(to, from);    // v90
    CopyControls(to, from);     // v90
}
#ifdef SCIT_DEFINITIVE_BUILD
inline constexpr bool kDefinitive = true;
#else
inline constexpr bool kDefinitive = false;
#endif
// A developer check of the Definitive edition is running (tools/gamerun.ps1): with its own save, records and settings.
inline bool CheckRun() { static const bool on = kDefinitive && GetEnvironmentVariableA("SCIT_CHECK", nullptr, 0) > 0; return on; }
inline bool BlizzardOnly(const ModConfig& c) { return c.edition == 2; }
inline bool HasBlizzard(const ModConfig& c) { return c.edition != 1; }
// v65: Blizzard's own settings, which it keeps in a file of its own.
inline void CopyBlizzard(ModConfig& to, const ModConfig& from) {
    to.coop_ice = from.coop_ice; to.coop_tough = from.coop_tough; to.coop_share = from.coop_share; to.coop_thaw = from.coop_thaw;
    to.hudSize=from.hudSize; to.hudAlpha=from.hudAlpha; to.barTime=from.barTime;
    to.swayAmount=from.swayAmount; to.damageArrows=from.damageArrows; to.hitMarkers=from.hitMarkers;
    to.blizzard_balance = from.blizzard_balance;
    to.blizzard_level = from.blizzard_level; to.blizzard_weapon = from.blizzard_weapon; to.blizzard_bob = from.blizzard_bob;
    to.blizzard_cut = from.blizzard_cut; to.blizzard_paths = from.blizzard_paths; to.blizzard_returns = from.blizzard_returns; to.blizzard_extra = from.blizzard_extra;
    to.blizzard_reload = from.blizzard_reload; to.blizzard_hop = from.blizzard_hop; to.blizzard_dash = from.blizzard_dash; to.blizzard_slide = from.blizzard_slide; to.blizzard_ledge = from.blizzard_ledge; to.blizzard_fov = from.blizzard_fov;
    to.blizzard_gun_fov = from.blizzard_gun_fov; to.blizzard_gun_light = from.blizzard_gun_light; to.blizzard_in_world = from.blizzard_in_world; to.blizzard_gun_x = from.blizzard_gun_x; to.blizzard_gun_y = from.blizzard_gun_y;
    to.blizzard_gun_z = from.blizzard_gun_z; to.blizzard_left = from.blizzard_left;
    to.blizzard_cross_style = from.blizzard_cross_style; to.blizzard_cross_dynamic = from.blizzard_cross_dynamic;
    to.blizzard_cross_size = from.blizzard_cross_size; to.blizzard_cross_thick = from.blizzard_cross_thick; to.blizzard_cross_gap = from.blizzard_cross_gap;
    to.blizzard_parry_key = from.blizzard_parry_key; to.blizzard_keys = from.blizzard_keys; to.blizzard_finder = from.blizzard_finder; to.blizzard_travel = from.blizzard_travel; to.blizzard_flourish = from.blizzard_flourish; to.blizzard_style = from.blizzard_style; to.blizzard_gloves = from.blizzard_gloves; to.blizzard_slide_legs = from.blizzard_slide_legs;
    to.blizzard_effects = from.blizzard_effects; to.blizzard_hit_effects = from.blizzard_hit_effects; to.blizzard_creature_fx = from.blizzard_creature_fx; to.blizzard_marks = from.blizzard_marks; to.blizzard_parry_star = from.blizzard_parry_star; to.blizzard_traces = from.blizzard_traces; to.blizzard_bullet_holes = from.blizzard_bullet_holes;
    to.blizzard_snd_all = from.blizzard_snd_all; to.blizzard_snd_weapons = from.blizzard_snd_weapons;
    to.blizzard_snd_hits = from.blizzard_snd_hits; to.blizzard_snd_pickups = from.blizzard_snd_pickups;
    to.blizzard_cross_outline = from.blizzard_cross_outline; to.blizzard_cross_colour = from.blizzard_cross_colour; to.blizzard_cross_alpha = from.blizzard_cross_alpha;
}
// v38: what holds for the creatures right now: the settings, or Nightmare's own, or (playing together) the original game's.
struct CreatureSet {
    bool fights = false, fierce = false, nightmare = false;
    int reach = 0, sight = 1, attackers = 1, tough = 0, knock = 0, quick = 0, damage = 1, rush = 0;   // rush 3: Nightmare
    float speed = 1.f;
};
constexpr int kEveryHeart = 99;
inline CreatureSet ResolveCreatures(const ModConfig& c, bool together) {
    if (together) return {};
    if (Nightmare(c)) return { true, true, true, 3, 2, 3, 0, 1, 3, c.nightmare_hit >= 2 ? kEveryHeart : c.nightmare_hit + 1, 3, 1.6f };
    return { c.creature_fight != 0 && (c.creature_where == 1 || c.game_mode == 4), c.creature_fight == 2, false, c.creature_reach, c.creature_sight,
             c.creature_attackers, c.creature_tough, c.creature_knock, c.creature_quick, c.creature_damage, c.creature_rush, c.creature_speed };
}

// v123: playing together: the leader's settings for both. Without the old Adventure modes and Nightmare: those are for one.
inline CreatureSet CreaturesForTwo(const ModConfig& c) {
    return { c.creature_fight != 0 && c.creature_where == 1, c.creature_fight == 2, false, c.creature_reach, c.creature_sight,
             c.creature_attackers, c.creature_tough, c.creature_knock, c.creature_quick, 1, c.creature_rush, c.creature_speed };
}

struct ConfigLoadResult {
    ModConfig config;
    bool loaded_from_file = false;
    bool world_seen = false;      // v90: the file has the [World] section (the shared file before v90 has none)
    bool camera_free_seen = false;
    bool controls_seen = false;   // v90: ... and the [Controls] one (shared since v90)
    bool had_parse_errors = false;
    std::vector<std::string> warnings;
};

// v90: what scit-shared.toml holds, from that file: the World look and the controls only if the file has them (a file
// from before v90 does not: the ones the mods' own files had are kept, and written to the shared file next time).
inline void CopySharedFile(ModConfig& to, const ConfigLoadResult& file) {
    ModConfig keep = to;
    CopyShared(to, file.config);
    if (file.world_seen) to.world_enabled = file.config.world_enabled;
    else CopyWorldLook(to, keep);
    if (!file.controls_seen) CopyControls(to, keep);
}

ConfigLoadResult ParseConfigToml(const std::string& text);
ConfigLoadResult LoadConfigFile(const std::wstring& path);
bool SaveConfigFileAtomic(const std::wstring& path, const ModConfig& cfg);
std::string SerializeConfigToml(const ModConfig& cfg);

const char* WindowModeToString(WindowMode m);
WindowMode ParseWindowMode(const std::string& s, bool* ok = nullptr);
const char* VSyncModeToString(VSyncMode v);
VSyncMode ParseVSyncMode(const std::string& s, bool* ok = nullptr);
const char* FramePacingToString(FramePacingMode p);
FramePacingMode ParseFramePacing(const std::string& s, bool* ok = nullptr);

} // namespace scit::core
