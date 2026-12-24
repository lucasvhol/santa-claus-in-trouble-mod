#include "core/presets.hpp"

#include <algorithm>
#include <cmath>

#include "core/choices.hpp"

namespace scit::core::presets {
namespace {

struct Style {
    const wchar_t* name;
    const wchar_t* blurb;
    // assists
    float speed; int bufferMs; int coyoteMs; float air; bool lives;
    // camera
    float fov, dist, height, smooth;
    // Santa (v21: the numbers of ModConfig::santa_dash / santa_ledge / santa_sack)
    bool anims, analog; int dash, ledge, sack;
    bool stomp; int finder; bool travel;   // finder: 0 off, 1 hidden first, 2 nearest
    // extra moves
    int hop; bool wall, pound, superBounce, glide; int lowGravity; bool slide, wallRun;
    bool pit;   // v17.1 pit rescue
};

const Style kStyles[] = {
    //  speed  buf  coy  air   lives  fov   dist  hgt  smooth  anims  3D    dash ledge sack  stomp fnd trav   hop wall  pound  super  glide lowg slide  wrun   pit
    { L"Classic", L"The original game, 1:1",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, false, false, 0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Classic + looks", L"Plays exactly like the original, with the new animations",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, true,  false, 0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Classic + 3D", L"The original game with the new animations and 3D movement",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, true,  true,  0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Recommended", L"Forgiving jumps, a long dash, bounce kills and the gift finder",
        1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  2, 0, 0,   true,  1, true,   0, false, false, false, false, 0, false, false, false },
    { L"Speedrunner", L"Bunny hops, wall runs, slides and a long dash",
        1.30f, 160, 200, 1.50f, false, 110.f, 1.1f, 1.f, 0.33f, true,  true,  2, 0, 0,   false, 0, true,   2, true,  false, false, false, 0, true,  true,  false },
    { L"Adventurer", L"Short dash + sprint, every ledge move, wide sack swings, pit rescue",
        1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  1, 2, 2,   true,  1, true,   0, false, true,  false, false, 0, false, false, true },
};
constexpr int kCount = int(sizeof kStyles / sizeof kStyles[0]);

bool Eq(float a, float b) { return std::fabs(a - b) < 0.005f; }

} // namespace

int Fight(int i) { return i == kAdventure ? 2 : 1; }   // v24: Fierce
int Attacks(int i) { return i == kAdventure ? 1 : 0; }   // v74: their own attacks on the ground (creature_attacks)

// v37: the creatures' numbers at once: 0 as they come, 1 hard, 2 brutal.
void SetCreatureLevel(ModConfig& c, int l) {
    static constexpr float speed[] = { 1.f, 1.25f, 1.5f };
    static constexpr int attackers[] = { 1, 2, 0 };   // 0 = all
    l = l < 0 ? 0 : l > 2 ? 2 : l;
    c.creature_fight = l ? 2 : Fight(Base(c));
    c.creature_speed = speed[l];
    c.creature_attackers = attackers[l];
    c.creature_tough = l == 2 ? 1 : 0;
    c.creature_knock = c.creature_quick = c.creature_rush = l;
    c.creature_attacks = l ? 1 : Attacks(Base(c));
    c.creature_damage = l == 2 ? 2 : 1;
}
int CreatureLevel(const ModConfig& c) {
    for (int l = 0; l < 3; ++l) {
        ModConfig x = c;
        SetCreatureLevel(x, l);
        if ((l == 0 || c.creature_fight == 2) && Eq(x.creature_speed, c.creature_speed) && x.creature_attackers == c.creature_attackers && x.creature_tough == c.creature_tough &&
            x.creature_knock == c.creature_knock && x.creature_quick == c.creature_quick && x.creature_rush == c.creature_rush && x.creature_damage == c.creature_damage && x.creature_attacks == c.creature_attacks) return l;
    }
    return -1;
}

static bool FightsHere(const ModConfig& c) { return c.creature_fight != 0 && (c.creature_where == 1 || c.game_mode == 4); }
void SetDifficulty(ModConfig& c, int d) {
    SetCreatureLevel(c, d - 1);
    if (d <= 0) {
        if (c.game_mode == 4) c.creature_fight = 0;
        else c.creature_where = 0;           // Adventure keeps its own
        return;
    }
    if (c.creature_fight == 0) c.creature_fight = 1;
    if (c.game_mode != 4) c.creature_where = 1;
}
int Difficulty(const ModConfig& c) {
    const int l = CreatureLevel(c);
    return FightsHere(c) ? (l < 0 ? -1 : l + 1) : l == 0 ? 0 : -1;
}

int Count() { return kCount; }
const wchar_t* Name(int i) { return i >= 0 && i < kCount ? kStyles[i].name : L"Custom"; }
const wchar_t* Blurb(int i) { return i >= 0 && i < kCount ? kStyles[i].blurb : L"Your own mix"; }

std::string FileName(int i) {
    std::string s;
    for (const wchar_t* p = Name(i); *p; ++p) s += char(*p);   // plain ASCII names
    return s;
}
int Find(const std::string& fileName) {
    for (int i = 0; i < kCount; ++i) if (FileName(i) == fileName) return i;
    return fileName == "Classic +" ? kClassicPlus : fileName == "Adventure" ? kAdventure : -1;   // their names before v33
}

void Apply(ModConfig& c, int i) {
    if (i < 0 || i >= kCount) return;
    const Style& s = kStyles[i];
    c.preset = FileName(i);
    c.santa_speed = s.speed;
    c.jump_buffering = s.bufferMs > 0;
    if (s.bufferMs > 0) c.jump_buffer_ms = s.bufferMs;
    c.coyote_time_override = s.coyoteMs > 0;
    if (s.coyoteMs > 0) c.coyote_time_ms = s.coyoteMs;
    c.air_control_scale = s.air;
    c.infinite_lives = s.lives;
    c.fov_degrees = s.fov;
    c.camera_distance = s.dist;
    c.camera_height = s.height;
    c.camera_smoothing = s.smooth;
    c.first_person = false;
    c.camera_look = false; c.camera_follow = 0.f; c.camera_free = s.analog;   // the first two play exactly like the original: the mouse turns Santa
    c.santa_anims = s.anims ? 3 : 0; c.plusSuit=s.anims;
    c.feet_ground = i != 0;   // v22.1
    c.free_move = s.analog;
    c.key_strafe = false;
    c.santa_dash = s.dash;
    c.santa_dash_style = 0;
    c.santa_ledge = s.ledge;
    c.santa_sack = s.sack;
    c.stomp_kills = s.stomp;
    c.gift_finder = s.finder > 0;
    c.gift_finder_mode = s.finder == 2 ? 1 : 0;
    c.checkpoint_travel = s.travel;
    c.pit_rescue = s.pit;
    c.exp_bunny_hop = s.hop;
    c.exp_wall_jump = s.wall;
    c.exp_ground_pound = s.pound;
    c.exp_super_bounce = s.superBounce;
    c.exp_glide = s.glide;
    c.exp_low_gravity = s.lowGravity;
    c.exp_slide = s.slide;
    c.exp_wall_run = s.wallRun;
    c.creature_fight = Fight(i);
    c.creature_reach = 3;
    c.creature_where = 0;   // v20: their own behaviour outside the Adventure mode
    c.creature_speed = 1.f;
    c.creature_sight = c.creature_attackers = 1;
    c.creature_tough = 0;
    c.creature_knock = c.creature_quick = c.creature_rush = 0;
    c.creature_attacks = Attacks(i);
    c.creature_damage = 1;
    c.ranks = i > kClassicPlus;   // v37: the original game has none
    c.world_enabled = i > kClassicPlus ? 2 : 1;   // v90: the World look in every mode; the Original styles keep the platform game's own
    if (i <= kClassicPlus) {   // the original game in everything else too
        c.music_source = 0;
        c.suit_colour = 0;
        if (i == 0) c.chapter_tone = false;   // v29: Classic is the original look too; the others leave it. Not a difference: older files and new ones start with Own
        c.present_combo = false;
        c.coop_style = 0;      // v18: Standard co-op
    }
    if (i == 0) c.game_mode = 0;   // Present Hunt: the game's own goal
}

std::vector<const wchar_t*> Differences(const ModConfig& c, int i) {
    std::vector<const wchar_t*> d;
    if (i < 0 || i >= kCount) return d;
    const Style& s = kStyles[i];
    const auto is = [&d](bool same, const wchar_t* what) { if (!same) d.push_back(what); };
    is(c.santa_anims == (s.anims ? 3 : 0) && c.plusSuit==s.anims, L"Animations");
    is(c.feet_ground == (i != 0), L"Feet on the ground");
    is(c.free_move == s.analog && (c.free_move || !c.key_strafe), L"Movement");
    is(Eq(c.santa_speed, s.speed), L"Speed");
    is(c.santa_dash == s.dash, L"Dash");
    is(c.santa_dash == 0 || c.santa_dash_style == 0, L"Dash style");
    is(c.santa_ledge == s.ledge, L"Ledges");
    is(c.santa_sack == s.sack, L"Sack");
    is(c.exp_bunny_hop == s.hop && c.exp_wall_jump == s.wall && c.exp_ground_pound == s.pound && c.exp_super_bounce == s.superBounce &&
       c.exp_glide == s.glide && c.exp_low_gravity == s.lowGravity && c.exp_slide == s.slide && c.exp_wall_run == s.wallRun, L"Extra moves");
    is(c.stomp_kills == s.stomp, L"Bounce kills");
    is(c.creature_fight == Fight(i) && c.creature_reach == 3 && c.creature_where == 0 && Eq(c.creature_speed, 1.f) && c.creature_sight == 1 && c.creature_attackers == 1 && c.creature_tough == 0 &&
       c.creature_knock == 0 && c.creature_quick == 0 && c.creature_rush == 0 && c.creature_damage == 1 && c.creature_attacks == Attacks(i), L"Creatures");
    is(c.ranks == (i > kClassicPlus), L"Ranks");
    is(c.world_enabled == (i > kClassicPlus ? 2 : 1), L"World look");   // v90
    is(c.gift_finder == (s.finder > 0) && (s.finder == 0 || c.gift_finder_mode == (s.finder == 2 ? 1 : 0)), L"Gift finder");
    is(c.checkpoint_travel == s.travel, L"Checkpoint travel");
    is(c.pit_rescue == s.pit, L"Pit rescue");
    is(c.jump_buffering == (s.bufferMs > 0) && (s.bufferMs == 0 || c.jump_buffer_ms == s.bufferMs), L"Jump buffer");
    is(c.coyote_time_override == (s.coyoteMs > 0) && (s.coyoteMs == 0 || c.coyote_time_ms == s.coyoteMs), L"Ledge jump time");
    is(Eq(c.air_control_scale, s.air), L"Air control");
    is(c.infinite_lives == s.lives, L"Infinite lives");
    is(Eq(c.fov_degrees, s.fov) && Eq(c.camera_distance, s.dist) && Eq(c.camera_height, s.height) && Eq(c.camera_smoothing, s.smooth), L"Camera");
    is(!c.first_person, L"View");
    if (i <= kClassicPlus) {
        is(c.suit_colour == 0, L"Suit colour");
        is(!c.present_combo, L"Present combo");
        is(c.coop_style == 0, L"Co-op style");
    }
    return d;
}

int Detect(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) if (Differences(c, i).empty()) return i;
    return -1;
}
int Nearest(const ModConfig& c) {
    int best = 0;
    size_t least = ~size_t(0);
    for (int i = 0; i < kCount; ++i) {
        const size_t n = Differences(c, i).size();
        if (n < least) { least = n; best = i; }
    }
    return best;
}
int Base(const ModConfig& c) {
    const int exact = Detect(c);
    if (exact >= 0) return exact;
    const int picked = Find(c.preset);
    return picked >= 0 ? picked : Nearest(c);
}


void CopyStyle(ModConfig& to, const ModConfig& from) {
    to.preset = from.preset;
    to.santa_speed = from.santa_speed;
    to.jump_buffering = from.jump_buffering; to.jump_buffer_ms = from.jump_buffer_ms;
    to.coyote_time_override = from.coyote_time_override; to.coyote_time_ms = from.coyote_time_ms;
    to.air_control_scale = from.air_control_scale;
    to.infinite_lives = from.infinite_lives;
    to.fov_degrees = from.fov_degrees;
    to.camera_distance = from.camera_distance; to.camera_height = from.camera_height; to.camera_smoothing = from.camera_smoothing;
    to.first_person = from.first_person;
    to.camera_look = from.camera_look; to.camera_free = from.camera_free; to.camera_follow = from.camera_follow;
    to.plusSuit=from.plusSuit; to.santa_anims = from.santa_anims; to.feet_ground = from.feet_ground;
    to.free_move = from.free_move;
    to.key_strafe = from.key_strafe;
    to.santa_dash = from.santa_dash; to.santa_dash_style = from.santa_dash_style;
    to.santa_ledge = from.santa_ledge; to.santa_sack = from.santa_sack;
    to.stomp_kills = from.stomp_kills;
    to.gift_finder = from.gift_finder; to.gift_finder_mode = from.gift_finder_mode;
    to.checkpoint_travel = from.checkpoint_travel; to.pit_rescue = from.pit_rescue;
    to.exp_bunny_hop = from.exp_bunny_hop; to.exp_wall_jump = from.exp_wall_jump; to.exp_ground_pound = from.exp_ground_pound;
    to.exp_super_bounce = from.exp_super_bounce; to.exp_glide = from.exp_glide; to.exp_low_gravity = from.exp_low_gravity;
    to.exp_slide = from.exp_slide; to.exp_wall_run = from.exp_wall_run;
    to.creature_fight = from.creature_fight; to.creature_reach = from.creature_reach; to.creature_where = from.creature_where;
    to.creature_speed = from.creature_speed; to.creature_sight = from.creature_sight; to.creature_attackers = from.creature_attackers;
    to.creature_tough = from.creature_tough;
    to.creature_knock = from.creature_knock; to.creature_quick = from.creature_quick; to.creature_damage = from.creature_damage;
    to.creature_rush = from.creature_rush;
    to.creature_attacks = from.creature_attacks;
    to.nightmare_hit = from.nightmare_hit;
    to.ranks = from.ranks;
    to.game_mode = from.game_mode;
    to.suit_colour = from.suit_colour; to.present_combo = from.present_combo;
    to.music_source = from.music_source; to.chapter_tone = from.chapter_tone; to.coop_style = from.coop_style;
    to.world_enabled = from.world_enabled;   // v90
}

bool Changed(const ModConfig& c) { return !Differences(c, Base(c)).empty(); }

void SetGraphics(ModConfig& c, int i) {
    c.hd_levels = i > 0;
    c.santa_look = std::clamp(i, 0, 2);
    c.plusSuit = c.santa_look == 2;
    c.rosso_look = i > 0 ? 1 : 0;   // (there never was an HD Rosso: the remade one goes with HD levels)
    c.santa_anims = i > 1 ? 3 : 0;
    c.feet_ground = i > 1;
    c.world_enabled = i > 1 ? 2 : 0;
    if (i < 2) c.suit_colour = 0;
}
int GraphicsNow(const ModConfig& c) { return !c.hd_levels ? 0 : c.world_enabled ? 2 : 1; }

namespace { constexpr float kDistances[3][2] = { { 0.8f, 0.85f }, { 1.f, 1.f }, { 1.3f, 1.2f } }; }   // distance, height: Near, Default, Far
void SetCameraDistance(ModConfig& c, int i) { const auto& k = kDistances[std::clamp(i, 0, 2)]; c.camera_distance = k[0]; c.camera_height = k[1]; }
int CameraDistance(const ModConfig& c) {
    int best = 1;
    const auto off = [&](int i) { return std::fabs(c.camera_distance - kDistances[i][0]) + 0.5f * std::fabs(c.camera_height - kDistances[i][1]); };
    for (int i = 0; i < 3; ++i) if (off(i) < off(best) - 0.001f) best = i;
    return best;
}

void Definitive(ModConfig& c) {
    const ModConfig was = c;
    Apply(c, 0);
    CopyShared(c, was);
    c.edition = 1;
    c.fpsShell = c.combinedMenu = false;
    c.world_enabled = was.world_enabled ? 2 : 0;   // on or off: there is no first-person mode here
    c.santa_anims = was.santa_anims ? 3 : 0; c.feet_ground = was.feet_ground; c.suit_colour = was.suit_colour;
    c.plusSuit = c.santa_look == 2;
    c.santa_speed = was.santa_speed;
    // The moves and the finder: extras to switch on, off until then. The levels and their creatures stay as they are.
    c.free_move = was.free_move; c.key_strafe = was.key_strafe && !was.free_move;
    c.santa_dash = was.santa_dash; c.santa_dash_style = was.santa_dash_style; c.santa_sack = was.santa_sack; c.stomp_kills = was.stomp_kills;
    c.gift_finder = was.gift_finder; c.gift_finder_mode = was.gift_finder_mode; c.checkpoint_travel = was.checkpoint_travel;
    c.hd_levels = was.hd_levels;
    // Never without a limit: left to the game's own pace, Windows' desktop at times all but stops being drawn, and the game's last picture
    // stays on the screen for a minute after it has closed (2026-12-22, twice; never seen with 144, nor in the big mod, which has it set).
    if (c.fps_limit <= 0) c.fps_limit = 144;
    if (c.frame_pacing == FramePacingMode::None) c.frame_pacing = FramePacingMode::Hybrid;
    c.sound_source = was.sound_source; c.collectibles = was.collectibles;
    const int m = was.music_source;
    c.music_source = m == 1 || (m >= 5 && m <= 10) ? m : 0;   // the old games', the three made for the mod, the player's own
    // The camera: three of them, three distances (each with its height), smooth or not. A file from before may say more: the nearest of what there is.
    c.fov_degrees = was.fov_degrees;
    SetCameraDistance(c, CameraDistance(was));
    c.camera_smoothing = was.camera_smoothing > 0.01f ? kSmooth : 0.f;
    c.first_person = was.first_person;
    c.camera_free = (was.camera_free || was.camera_look) && !was.first_person;
    c.camera_look = false; c.camera_follow = was.camera_follow;
    if (was.music_mute) { c.music_mute = false; c.music_volume = 0.f; }   // the slider says it now
    c.practice_mode = was.practice_mode; c.present_tracker = was.present_tracker;   // the level timer and what is left to find: off until switched on
    c.chapter_tone = c.ranks = c.present_combo = false;
    c.quick_restart_enabled = was.quick_restart_enabled; c.quick_restart_key = was.quick_restart_key;   // v126: as in the other two mods
    // Co-op: who may join, the style and its rules.
    c.coop_open = was.coop_open; c.coop_local = was.coop_local; c.coop_loopback = was.coop_loopback;
    c.coop_style = was.coop_style; c.coop_bubble = was.coop_bubble; c.coop_bubble_limit = was.coop_bubble_limit;
    c.coop_bounce = was.coop_bounce; c.coop_twins = was.coop_twins; c.coop_exit = was.coop_exit; c.coop_combo = was.coop_combo; c.coop_rank = was.coop_rank;
    c.coop_ice = was.coop_ice; c.coop_thaw = was.coop_thaw; c.coop_tough = was.coop_tough; c.coop_share = was.coop_share;
    if (c.window_mode == WindowMode::Vanilla) c.window_mode = WindowMode::Borderless;   // nothing chosen yet: the game's own fullscreen gave trouble
    if (c.chapter_levels < 6 || c.chapter_levels > 8) c.chapter_levels = 0;
    NormalizeMasters(c);
}

// v64: the platform game is the original one here, with the fixes and nothing else.
void BlizzardAlone(ModConfig& c) {
    const ModConfig before = c;
    Apply(c, 0);
    CopyShared(c, before);
    CopyBlizzard(c, before);
    c.world_enabled = before.world_enabled;   // v90: the World look is the player's choice here too
    c.fpsShell = before.fpsShell;
    c.edition = 2;
    c.mouse_sensitivity = before.mouse_sensitivity;
    c.right_stick_sensitivity = before.right_stick_sensitivity;
    c.left_stick_deadzone = before.left_stick_deadzone;
    c.right_stick_deadzone = before.right_stick_deadzone;
    c.invert_camera_y = before.invert_camera_y;
    c.invert_camera_x = before.invert_camera_x;
    c.music_source = before.music_source;
    c.game_mode = 0;
    c.chapter_levels = 0;
    c.chapter_tone = true;   // The Long Way Home in its own light
    c.ranks = false;
    c.practice_mode = before.practice_mode; c.present_tracker = before.present_tracker;   // v126: the same rows as in Rewrapped, off until switched on
    c.quick_restart_enabled = before.quick_restart_enabled; c.quick_restart_key = before.quick_restart_key;
    if (c.fps_limit <= 0) c.fps_limit = 144;   // as in the other mods: there is no "off" any more
    c.world_sky = c.world_solid = c.world_bases = c.world_mist_surface = c.world_valley = true;   // the scenery's repairs: no rows for them either
    c.world_dark_mist = false;
    NormalizeMasters(c);
}

void AtStart(ModConfig& c) {
    if (kDefinitive) Definitive(c);
    else if (BlizzardOnly(c)) BlizzardAlone(c);
    else if (c.edition == 1 && !c.fpsShell) choices::KeepFixes(c);   // its menus have no rows for them
}

void NormalizeMasters(ModConfig& c) {
    c.gameplay_enabled = c.jump_buffering || c.coyote_time_override || std::fabs(c.air_control_scale - 1.f) > 0.01f ||
                         std::fabs(c.santa_speed - 1.f) > 0.01f || c.present_tracker || c.quick_restart_enabled ||
                         c.stomp_kills || c.gift_finder || c.checkpoint_travel || c.free_move || c.key_strafe ||
                         c.pit_rescue || c.practice_mode || c.infinite_lives || c.AnyMove();
    c.camera_enabled = std::fabs(c.fov_degrees - 100.f) > 0.1f || std::fabs(c.camera_distance - 1.f) > 0.01f ||
                       std::fabs(c.camera_height - 1.f) > 0.01f || c.camera_smoothing > 0.01f || c.camera_look || c.camera_free || c.first_person;
    c.controls_enabled = std::fabs(c.left_stick_deadzone - 0.15f) > 0.001f || std::fabs(c.right_stick_deadzone - 0.15f) > 0.001f ||
                         std::fabs(c.right_stick_sensitivity - 1.f) > 0.01f || c.invert_camera_x || c.invert_camera_y ||
                         std::fabs(c.mouse_sensitivity - 1.f) > 0.01f || std::fabs(c.rumble_scale - 1.f) > 0.01f ||
                         !c.key_remaps.empty() || !c.gamepad_button_remaps.empty();
}

} // namespace scit::core::presets
