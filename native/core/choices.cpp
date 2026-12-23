// See choices.hpp.
#include "core/choices.hpp"
#include "core/presets.hpp"

#include <algorithm>
#include <cmath>

namespace scit::core::choices {
namespace {

const Choice kChoices[kCount] = {
    { L"Controls", 2, { { L"Original", L"tank controls", L"Tank controls. Left and right turn Santa, up makes him run." },
                        { L"Modern", L"full analog", L"Santa runs where you point the stick, a little faster, the camera glides along, and slightly mistimed jumps still work." } } },
    { L"Moves", 3, { { L"Original", L"run, double jump", L"Santa runs, jumps, and jumps once more in the air." },
                     { L"Elf", L"+ dash, sack, stomp", L"Adds a short dash, a swing of the sack, and jumping on creatures' heads." },
                     { L"Reindeer", L"+ walls, ledges, slides", L"Adds walls to run along and jump from, ledges to climb, slides and bunny hops." } } },
    { L"Creatures", 3, { { L"Original", L"keep to their path", L"They walk their path and ignore you." },
                         { L"Nosy", L"some notice you", L"They keep to their path until you come close." },
                         { L"Naughty", L"they hunt you", L"They are faster, see you from afar, and each kind has an attack of its own." } } },
    { L"Bells", 3, { { L"Silent Night", L"one hit, one life", L"One hit, and a life is gone." },
                     { L"Jingle Bells", L"a few to find", L"A few presents in each level hide a bell. A bell takes one hit for you." },
                     { L"All the Way", L"start with one", L"You start with a bell, and there are more to find." } } },
};

bool Eq(float a, float b) { return std::fabs(a - b) < 0.005f; }

// The creatures' numbers of each option.
struct Beasts { int fight, where, sight, attackers, quick, attacks, reach; float speed; };
constexpr Beasts kBeasts[3] = {
    { 1, 0, 1, 1, 0, 0, 3, 1.f },      // their own paths: where = 0 leaves them alone
    { 1, 1, 0, 1, 0, 0, 0, 1.f },
    { 2, 1, 1, 1, 1, 1, 1, 1.25f },
};

} // namespace

const Choice& At(int which) { return kChoices[std::clamp(which, 0, kCount - 1)]; }

int Get(const ModConfig& c, int which) {
    switch (which) {
    case kControls:
        if (c.key_strafe) return kOwn;
        if (!c.free_move && Eq(c.camera_smoothing, 0.f) && !c.jump_buffering && !c.coyote_time_override && Eq(c.air_control_scale, 1.f) && Eq(c.santa_speed, 1.f)) return 0;
        if (c.free_move && Eq(c.camera_smoothing, 0.33f) && c.jump_buffering && c.jump_buffer_ms == 120 && c.coyote_time_override && c.coyote_time_ms == 150 &&
            Eq(c.air_control_scale, 1.25f) && Eq(c.santa_speed, 1.15f)) return 1;
        return kOwn;
    case kMoves: {
        if (c.exp_ground_pound || c.exp_super_bounce || c.exp_glide || c.exp_low_gravity) return kOwn;
        const bool acrobat = c.santa_ledge == 2 && c.exp_wall_jump && c.exp_wall_run && c.exp_slide && c.exp_bunny_hop == 2;
        const bool plain = !c.santa_ledge && !c.exp_wall_jump && !c.exp_wall_run && !c.exp_slide && !c.exp_bunny_hop;
        const bool elf = c.santa_dash == 1 && c.santa_dash_style == 0 && c.santa_sack == 2 && c.stomp_kills;
        if (plain && !c.santa_dash && !c.santa_sack && !c.stomp_kills) return 0;
        return elf && plain ? 1 : elf && acrobat ? 2 : kOwn;
    }
    case kCreatures:
        if (c.game_mode != 0 || c.creature_tough || c.creature_knock || c.creature_rush || c.creature_damage != 1) return kOwn;
        for (int i = 0; i < 3; ++i) {
            const Beasts& b = kBeasts[i];
            if (i == 0 && c.creature_where == 0 && Eq(c.creature_speed, 1.f)) return 0;   // the rest does nothing then
            if (c.creature_fight == b.fight && c.creature_where == b.where && c.creature_sight == b.sight && c.creature_attackers == b.attackers &&
                c.creature_quick == b.quick && c.creature_attacks == b.attacks && c.creature_reach == b.reach && Eq(c.creature_speed, b.speed)) return i;
        }
        return kOwn;
    case kBells: return c.infinite_lives ? kOwn : std::clamp(c.bells, 0, 2);
    default: return kOwn;
    }
}

void Set(ModConfig& c, int which, int i) {
    i = std::clamp(i, 0, At(which).options - 1);
    switch (which) {
    case kControls:
        c.free_move = i == 1;
        c.key_strafe = false;
        c.camera_smoothing = i ? 0.33f : 0.f;
        c.jump_buffering = c.coyote_time_override = i == 1;
        if (i) { c.jump_buffer_ms = 120; c.coyote_time_ms = 150; }
        c.air_control_scale = i ? 1.25f : 1.f;
        c.santa_speed = i ? 1.15f : 1.f;
        break;
    case kMoves:
        c.santa_dash = i ? 1 : 0;
        c.santa_dash_style = 0;
        c.santa_sack = i ? 2 : 0;
        c.stomp_kills = i > 0;
        c.santa_ledge = i == 2 ? 2 : 0;
        c.exp_wall_jump = c.exp_wall_run = c.exp_slide = i == 2;
        c.exp_bunny_hop = i == 2 ? 2 : 0;
        c.exp_ground_pound = c.exp_super_bounce = c.exp_glide = false;
        c.exp_low_gravity = 0;
        break;
    case kCreatures: {
        const Beasts& b = kBeasts[i];
        c.game_mode = 0;   // there are no modes any more: the goal is always the game's own
        c.creature_fight = b.fight;
        c.creature_where = b.where;
        c.creature_sight = b.sight;
        c.creature_attackers = b.attackers;
        c.creature_quick = b.quick;
        c.creature_attacks = b.attacks;
        c.creature_reach = b.reach;
        c.creature_speed = b.speed;
        c.creature_tough = c.creature_knock = c.creature_rush = 0;   // a hit never throws Santa
        c.creature_damage = 1;
        break;
    }
    case kBells:
        c.bells = i;
        c.infinite_lives = false;
        break;
    default: break;
    }
}

void SetAll(ModConfig& c, int controls, int moves, int creatures, int bells) {
    Set(c, kControls, controls);
    Set(c, kMoves, moves);
    Set(c, kCreatures, creatures);
    Set(c, kBells, bells);
}

bool AllOriginal(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) if (Get(c, i) != 0) return false;
    return !c.gift_finder && !c.checkpoint_travel && !c.pit_rescue && !c.practice_mode && !c.present_combo;
}
void SetAllOriginal(ModConfig& c) {
    SetAll(c, 0, 0, 0, 0);
    c.gift_finder = c.checkpoint_travel = c.pit_rescue = c.practice_mode = c.present_combo = false;
}
int GetGraphics(const ModConfig& c) {
    if (c.world_enabled == 2 && c.plusSuit && c.santa_anims == 3) return 1;
    return c.world_enabled != 2 && !c.plusSuit && c.santa_anims == 0 ? 0 : kOwn;
}
void SetGraphics(ModConfig& c, int option) {
    c.world_enabled = option ? 2 : 1;   // 1: only in Blizzard, which has a place for it of its own
    c.plusSuit = option != 0;
    c.santa_anims = option ? 3 : 0;
    c.feet_ground = option != 0;
}
void KeepFixes(ModConfig& c) {
    c.world_sky = c.world_solid = c.world_bases = c.world_mist_surface = c.world_valley = true;
    c.world_dark_mist = false;
    c.chapter_tone = true;
    if (c.fps_limit <= 0) c.fps_limit = 144;   // there is no "off" any more
}
std::string NotOriginal(const ModConfig& c) {
    static const char* const kNames[kCount] = { "Controls", "Moves", "Creatures", "Bells" };
    std::string s;
    const auto add = [&s](const char* what) { s += (s.empty() ? "" : ", ") + std::string(what); };
    for (int i = 0; i < kCount; ++i) if (Get(c, i) != 0) add(kNames[i]);
    if (c.gift_finder || c.checkpoint_travel || c.pit_rescue || c.practice_mode || c.present_combo) add("Assists");
    return s;
}
void SetDefaults(ModConfig& c) {
    SetAll(c, 1, 1, 1, 1);
    c.gift_finder = c.checkpoint_travel = true;
    c.gift_finder_mode = 0;
    c.santa_anims = 3;
    c.plusSuit = c.feet_ground = true;
    c.world_enabled = 2;
    c.camera_free = true;
    c.choices_made = true;
}
void Translate(ModConfig& c) {
    const bool acrobat = c.santa_ledge || c.exp_wall_jump || c.exp_wall_run || c.exp_slide || c.exp_bunny_hop;
    const bool nimble = c.santa_dash || c.santa_sack || c.stomp_kills;
    const bool hearts = AdventureLike(c.game_mode);
    const bool fights = c.creature_fight != 0 && (c.creature_where == 1 || hearts);
    const bool hunts = fights && (c.game_mode == 5 || c.creature_fight == 2 && presets::CreatureLevel(c) != 0);
    SetAll(c, c.free_move ? 1 : 0, acrobat ? 2 : nimble ? 1 : 0, hunts ? 2 : fights ? 1 : 0, hearts ? 1 : 0);
    c.choices_made = true;
}

namespace fps {
const Choice kChoices[kCount] = {
    { L"Difficulty", 4, { { L"Easy", L"two at a time", L"Two attack at a time. They warn longer, and their hits cost less." },
                          { L"Normal", L"three at a time", L"Three attack at once. At low health every kill gives some back." },
                          { L"Hard", L"fast, hits hurt", L"Faster, with hardly a warning. They rush from afar, and hits cost half as much again." },
                          { L"Nightmare", L"six at a time", L"Six at once, mostly red attacks, and a hit costs double. Health only for a parry or a kill from close by." } } },
    { L"Creatures", 2, { { L"On Their Path", L"they shoot back from afar", L"They fight from where they walk. A hard hit throws them over an edge, and every kill gives your dash back." },
                         { L"Hunting", L"they come after you", L"They leave their path and hunt you through the whole level." } } },
    { L"Extra Creatures", 3, { { L"None", L"each comes once", L"Only the creatures the level has." },
                               { L"Some", L"a few come back", L"Some that you shot come back ahead of you, out of sight." },
                               { L"Many", L"more, and sooner", L"More of them come back, and sooner." } } },
    { L"Moves", 2, { { L"Original", L"run and double jump", L"You run and jump as in the original game." },
                     { L"Quick", L"+ dash, slide, hops", L"Adds a dash, a slide, hops that keep your speed, and help at ledges." } } },
};
const Choice& At(int which) { return kChoices[std::clamp(which, 0, kCount - 1)]; }
int Get(const ModConfig& c, int which) {
    switch (which) {
    case kDifficulty: return std::clamp(c.blizzard_level, 0, 3);
    case kFight: return c.blizzard_paths ? 0 : 1;
    case kExtra: return std::clamp(c.blizzard_extra, 0, 2);
    case kQuick: {
        const int on = int(c.blizzard_dash) + int(c.blizzard_slide) + int(c.blizzard_hop) + int(c.blizzard_ledge);
        return on == 4 ? 1 : on == 0 ? 0 : kOwn;
    }
    default: return kOwn;
    }
}
void Set(ModConfig& c, int which, int i) {
    i = std::clamp(i, 0, At(which).options - 1);
    switch (which) {
    case kDifficulty: c.blizzard_level = i; break;
    case kFight: c.blizzard_paths = i == 0; break;
    case kExtra: c.blizzard_extra = i; break;
    case kQuick: c.blizzard_dash = c.blizzard_slide = c.blizzard_hop = c.blizzard_ledge = i == 1; break;
    default: break;
    }
}
void SetStandard(ModConfig& c) {
    Set(c, kDifficulty, 1);
    Set(c, kFight, 0);
    Set(c, kExtra, 0);
    Set(c, kQuick, 1);
}
int GetGraphics(const ModConfig& c) { return c.world_enabled > 0 ? 1 : 0; }
void SetGraphics(ModConfig& c, int option) { c.world_enabled = option ? std::max(1, c.world_enabled) : 0; }   // (2: in the platform mod beside it too)
int GetWeapons(const ModConfig& c) { return c.blizzard_style == 1 ? 2 : c.blizzard_style == 3 ? 1 : 0; }
void SetWeapons(ModConfig& c, int option) { c.blizzard_style = option == 2 ? 1 : option == 1 ? 3 : 2; }
} // namespace fps

} // namespace scit::core::choices
