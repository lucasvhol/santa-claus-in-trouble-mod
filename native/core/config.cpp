#include "core/weapon_view.hpp"
#include "core/config.hpp"
#include "core/presets.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace scit::core {

namespace {

std::string Trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

std::string StripInlineComment(const std::string& s) {
    bool inQuotes = false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '"' && (i == 0 || s[i - 1] != '\\')) {
            inQuotes = !inQuotes;
        } else if (s[i] == '#' && !inQuotes) {
            return Trim(s.substr(0, i));
        }
    }
    return Trim(s);
}

std::string Unquote(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

bool ParseBool(const std::string& s, bool* ok) {
    if (s == "true") { *ok = true; return true; }
    if (s == "false") { *ok = true; return false; }
    *ok = false;
    return false;
}

int ParseInt(const std::string& s, bool* ok) {
    try {
        size_t idx = 0;
        int v = std::stoi(s, &idx, 10);
        *ok = (idx == s.size());
        return v;
    } catch (...) {
        *ok = false;
        return 0;
    }
}

float ParseFloat(const std::string& s, bool* ok) {
    try {
        size_t idx = 0;
        float v = std::stof(s, &idx);
        *ok = (idx == s.size());
        return v;
    } catch (...) {
        *ok = false;
        return 0.0f;
    }
}

std::vector<std::pair<int, int>> ParseIntPairs(const std::string& s) {
    std::vector<std::pair<int, int>> out;
    std::istringstream iss(s);
    std::string item;
    while (std::getline(iss, item, ',')) {
        item = Trim(item);
        auto colon = item.find(':');
        if (colon == std::string::npos) continue;
        bool ok1 = false, ok2 = false;
        int a = ParseInt(Trim(item.substr(0, colon)), &ok1);
        int b = ParseInt(Trim(item.substr(colon + 1)), &ok2);
        if (ok1 && ok2) out.emplace_back(a, b);
    }
    return out;
}

std::vector<std::pair<uint16_t, uint16_t>> ParseU16Pairs(const std::string& s) {
    std::vector<std::pair<uint16_t, uint16_t>> out;
    for (const auto& [a, b] : ParseIntPairs(s)) {
        if (a > 0 && b > 0) {
            out.emplace_back(static_cast<uint16_t>(a), static_cast<uint16_t>(b));
        }
    }
    return out;
}

std::string SerializeIntPairs(const std::vector<std::pair<int, int>>& pairs) {
    std::ostringstream oss;
    for (size_t i = 0; i < pairs.size(); ++i) {
        if (i > 0) oss << ",";
        oss << pairs[i].first << ":" << pairs[i].second;
    }
    return oss.str();
}

std::string SerializeU16Pairs(const std::vector<std::pair<uint16_t, uint16_t>>& pairs) {
    std::ostringstream oss;
    for (size_t i = 0; i < pairs.size(); ++i) {
        if (i > 0) oss << ",";
        oss << pairs[i].first << ":" << pairs[i].second;
    }
    return oss.str();
}

} // namespace

const char* WindowModeToString(WindowMode m) {
    switch (m) {
    case WindowMode::Vanilla: return "vanilla";
    case WindowMode::Exclusive: return "exclusive";
    case WindowMode::Windowed: return "windowed";
    case WindowMode::Borderless: return "borderless";
    }
    return "vanilla";
}

WindowMode ParseWindowMode(const std::string& s, bool* ok) {
    if (ok) *ok = true;
    if (s == "vanilla") return WindowMode::Vanilla;
    if (s == "exclusive") return WindowMode::Exclusive;
    if (s == "windowed") return WindowMode::Windowed;
    if (s == "borderless") return WindowMode::Borderless;
    if (ok) *ok = false;
    return WindowMode::Vanilla;
}

const char* VSyncModeToString(VSyncMode v) {
    switch (v) {
    case VSyncMode::Vanilla: return "vanilla";
    case VSyncMode::On: return "on";
    case VSyncMode::Off: return "off";
    }
    return "vanilla";
}

VSyncMode ParseVSyncMode(const std::string& s, bool* ok) {
    if (ok) *ok = true;
    if (s == "vanilla") return VSyncMode::Vanilla;
    if (s == "on") return VSyncMode::On;
    if (s == "off") return VSyncMode::Off;
    if (ok) *ok = false;
    return VSyncMode::Vanilla;
}

const char* FramePacingToString(FramePacingMode p) {
    switch (p) {
    case FramePacingMode::Hybrid: return "hybrid";
    case FramePacingMode::Sleep: return "sleep";
    case FramePacingMode::None: return "none";
    }
    return "hybrid";
}

FramePacingMode ParseFramePacing(const std::string& s, bool* ok) {
    if (ok) *ok = true;
    if (s == "hybrid") return FramePacingMode::Hybrid;
    if (s == "sleep") return FramePacingMode::Sleep;
    if (s == "none") return FramePacingMode::None;
    if (ok) *ok = false;
    return FramePacingMode::Hybrid;
}

namespace {
// v21: files from before had a main switch for the Adventure moves with parts, and the player's own dash, ledge grab and sack.
struct OldMoves {
    bool seen = false, dash_enabled = false, adventure_moves = false, exp_ledge_grab = false, exp_sack_attack = false, experimental = true;
    bool adv_analog = true, adv_dash = true, adv_ledge = true, adv_sack = true;
};
void ConvertOldMoves(const OldMoves& o, ModConfig& c) {
    const bool mode = c.game_mode == 4, set = mode || o.adventure_moves;   // the Adventure mode had every part
    const auto part = [&](bool on) { return set && (mode || on); };
    c.santa_dash = part(o.adv_dash) ? 1 : o.dash_enabled ? 2 : 0;
    c.santa_ledge = part(o.adv_ledge) ? 2 : o.experimental && o.exp_ledge_grab ? 1 : 0;
    c.santa_sack = part(o.adv_sack) ? 2 : o.experimental && o.exp_sack_attack ? 1 : 0;
    if (part(o.adv_analog)) c.free_move = true;
    if (!o.experimental) {   // their main switch was off
        c.exp_bunny_hop = c.exp_low_gravity = 0;
        c.exp_wall_jump = c.exp_ground_pound = c.exp_super_bounce = c.exp_glide = c.exp_slide = c.exp_wall_run = false;
    }
    if (set) c.gameplay_enabled = true;
}

// v83: the newest [Gameplay] keys are read here: the long chain below is as deep as the compiler takes.
bool LaterKey(const std::string& key, const std::string& val, ModConfig& cfg, bool* ok) {
    if (key == "blizzard_gun_light") cfg.blizzard_gun_light = std::clamp(ParseInt(val, ok), 50, 120);
    else if (key == "blizzard_in_world") cfg.blizzard_in_world = ParseBool(val, ok);
    // v90: the World look's keys before it was shared (read once, then written under [World]).
    else if (key == "blizzard_sky") cfg.world_sky = ParseBool(val, ok);
    else if (key == "blizzard_mist") cfg.world_mist = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_solid") cfg.world_solid = ParseBool(val, ok);
    else if (key == "blizzard_light") cfg.world_dark_corners = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_bases") cfg.world_bases = ParseBool(val, ok);
    else if (key == "blizzard_mist_layers") cfg.world_mist_surface = ParseBool(val, ok);
    else if (key == "blizzard_strays") cfg.world_hide_far = ParseBool(val, ok);
    else if (key == "blizzard_dark_mist") cfg.world_dark_mist = ParseBool(val, ok);
    else if (key == "blizzard_valley") cfg.world_valley = ParseBool(val, ok);
    else if (key == "blizzard_dash") cfg.blizzard_dash = ParseBool(val, ok);
    else if (key == "blizzard_slide") cfg.blizzard_slide = ParseBool(val, ok);
    else if (key == "blizzard_ledge") cfg.blizzard_ledge = ParseBool(val, ok);
    else if (key == "blizzard_style") { const int s = ParseInt(val, ok); cfg.blizzard_style = s == 1 || s == 3 ? s : 2; }   // v110: 0 was Festive
    else if (key == "blizzard_slide_legs") cfg.blizzard_slide_legs = ParseBool(val, ok);
    else if (key == "blizzard_gloves") cfg.blizzard_gloves = std::clamp(ParseInt(val, ok), 0, 5);
    else if (key == "blizzard_hit_effects") cfg.blizzard_hit_effects = std::clamp(ParseInt(val, ok), 0, 3);
    else if (key == "blizzard_creature_fx") cfg.blizzard_creature_fx = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_marks") cfg.blizzard_marks = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_parry_star") cfg.blizzard_parry_star = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_traces") cfg.blizzard_traces = std::clamp(ParseInt(val, ok), 0, 2);
    else if (key == "blizzard_bullet_holes") cfg.blizzard_bullet_holes = ParseBool(val, ok);
    else if (key == "blizzard_cut") cfg.blizzard_cut = ParseBool(val, ok);
    else if (key == "blizzard_paths") cfg.blizzard_paths = ParseBool(val, ok);
    else return false;
    return true;
}


} // namespace

// The four choices and Continue. Of its own: the list of keys below is as long as the compiler lets it be.
static bool ReadDuo(ModConfig& c, const std::string& key, const std::string& val, bool& ok) {   // v125
    if (key == "coop_ice") c.coop_ice = ParseBool(val, &ok);
    else if (key == "coop_thaw") c.coop_thaw = std::clamp(ParseInt(val, &ok), 0, 2);
    else if (key == "coop_tough") c.coop_tough = ParseBool(val, &ok);
    else if (key == "coop_share") c.coop_share = ParseBool(val, &ok);
    else return false;
    return true;
}
static bool ReadChoice(ModConfig& c, const std::string& key, const std::string& val, bool& ok) {
    if (key == "bells") c.bells = std::clamp(ParseInt(val, &ok), 0, 2);
    else if (key == "choices_made") c.choices_made = ParseBool(val, &ok);
    else if (key == "classic_row") c.classic_row = ParseBool(val, &ok);
    else if (key == "extra_levels") c.extra_levels = ParseBool(val, &ok);
    else if (key == "last_set") c.last_set = std::clamp(ParseInt(val, &ok), 0, 8);
    else if (key == "last_chapter") c.last_chapter = std::clamp(ParseInt(val, &ok), -1, 6);
    else if (key == "last_level") c.last_level = std::clamp(ParseInt(val, &ok), 0, 3);
    else if (key == "pit_rescue") c.pit_rescue = ParseBool(val, &ok);
    else return false;
    return true;
}

ConfigLoadResult ParseConfigToml(const std::string& text) {
    ConfigLoadResult res;
    std::istringstream iss(text);
    std::string line;
    std::string section;
    int lineNo = 0;
    bool sawFeet = false, sawAnims = false, sawPreset = false, sawMoves = false, sawRanks = false, travelKeySeen = false;
    OldMoves old;
    res.config.blizzard_creature_fx = -1;             // not in the file: as Effects, which had a say over them before v103

    while (std::getline(iss, line)) {
        ++lineNo;
        std::string clean = StripInlineComment(line);
        if (clean.empty()) continue;

        if (clean.front() == '[' && clean.back() == ']') {
            section = Trim(clean.substr(1, clean.size() - 2));
            continue;
        }

        auto eq = clean.find('=');
        if (eq == std::string::npos) {
            res.had_parse_errors = true;
            res.warnings.push_back("Malformed line " + std::to_string(lineNo) + ": missing '='");
            continue;
        }

        std::string key = Trim(clean.substr(0, eq));
        std::string val = Trim(clean.substr(eq + 1));
        std::string uval = Unquote(val);
        bool ok = true;

        if (section == "General") {
            if(key=="plus_suit") res.config.plusSuit=ParseBool(val,&ok);
            else if (key == "hero") res.config.hero = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "santa_look") res.config.santa_look = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "last_set") res.config.last_set = std::clamp(ParseInt(val, &ok), 0, 8);
            else if (key == "last_chapter") res.config.last_chapter = std::clamp(ParseInt(val, &ok), -1, 6);
            else if (key == "last_level") res.config.last_level = std::clamp(ParseInt(val, &ok), 0, 3);
            else if (key == "hd_levels") res.config.hd_levels = ParseBool(val, &ok);
            else if (key == "rosso_look") res.config.rosso_look = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "rosso_sky") res.config.rosso_sky = ParseBool(val, &ok);
            else if (key == "santa_sky") res.config.santa_sky = ParseBool(val, &ok);
            else if(key=="combined_menu") res.config.combinedMenu=ParseBool(val,&ok);
            else if(key=="unified_audio") res.config.unifiedAudio=ParseBool(val,&ok);
            else if(key=="hud_size") res.config.hudSize=std::clamp(ParseFloat(val,&ok),.7f,1.4f);
            else if(key=="hud_alpha") res.config.hudAlpha=std::clamp(ParseFloat(val,&ok),.3f,1.f);
            else if(key=="bar_time") res.config.barTime=std::clamp(ParseFloat(val,&ok),0.f,5.f);
            else if(key=="weapon_sway") res.config.swayAmount=std::clamp(ParseFloat(val,&ok),0.f,1.5f);
            else if(key=="damage_arrows") res.config.damageArrows=ParseBool(val,&ok);
            else if(key=="hit_markers") res.config.hitMarkers=ParseBool(val,&ok);
            else if (key == "schema_version") res.config.schema_version = ParseInt(val, &ok);
            else if (key == "enabled") res.config.enabled = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [General]." + key);
        } else if (section == "Display") {
            if (key == "window_mode") res.config.window_mode = ParseWindowMode(uval, &ok);
            else if (key == "monitor_index") res.config.monitor_index = std::max(0, ParseInt(val, &ok));
            else if (key == "width") res.config.width = std::max(0, ParseInt(val, &ok));
            else if (key == "height") res.config.height = std::max(0, ParseInt(val, &ok));
            else if (key == "refresh_rate") res.config.refresh_rate = std::max(0, ParseInt(val, &ok));
            else if (key == "vsync") res.config.vsync = ParseVSyncMode(uval, &ok);
            else if (key == "high_dpi_aware") res.config.high_dpi_aware = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Display]." + key);
        } else if (section == "Graphics") {
            if (key == "msaa_samples") res.config.msaa_samples = std::clamp(ParseInt(val, &ok), -1, 16);
            else if (key == "anisotropy") res.config.anisotropy = std::clamp(ParseInt(val, &ok), -1, 16);
            else res.warnings.push_back("Unknown key [Graphics]." + key);
        } else if (section == "Performance") {
            if (key == "fps_limit") {
                int fps = ParseInt(val, &ok);
                if (ok) res.config.fps_limit = (fps == 0) ? 0 : std::clamp(fps, 30, 150);
            } else if (key == "frame_pacing") res.config.frame_pacing = ParseFramePacing(uval, &ok);
            else if (key == "show_fps_counter") res.config.show_fps_counter = ParseBool(val, &ok);
            else if (key == "hud_corner") res.config.hud_corner = std::clamp(ParseInt(val, &ok), 0, 3);
            else if (key == "show_frametime_graph") res.config.show_frametime_graph = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Performance]." + key);
        } else if (section == "Camera") {
            if (key == "enabled") res.config.camera_enabled = ParseBool(val, &ok);
            else if (key == "fov_degrees") res.config.fov_degrees = std::clamp(ParseFloat(val, &ok), 60.0f, 140.0f);
            else if (key == "ultrawide_aspect_fix") res.config.ultrawide_aspect_fix = ParseBool(val, &ok);
            else if (key == "camera_recenter_enabled") res.config.camera_recenter_enabled = ParseBool(val, &ok);
            else if (key == "camera_recenter_key") res.config.camera_recenter_key = uval;
            else if (key == "camera_smoothing") res.config.camera_smoothing = std::clamp(ParseFloat(val, &ok), 0.0f, 1.0f);
            else if (key == "camera_distance") res.config.camera_distance = std::clamp(ParseFloat(val, &ok), 0.5f, 2.0f);
            else if (key == "first_person") res.config.first_person = ParseBool(val, &ok);
            else if (key == "camera_free") { res.config.camera_free = ParseBool(val, &ok); res.camera_free_seen = true; }
            else if (key == "camera_look") res.config.camera_look = ParseBool(val, &ok);
            else if (key == "camera_follow") res.config.camera_follow = std::clamp(ParseFloat(val, &ok), 0.0f, 3.0f);
            else if (key == "camera_height") res.config.camera_height = std::clamp(ParseFloat(val, &ok), 0.5f, 2.0f);
            else res.warnings.push_back("Unknown key [Camera]." + key);
        } else if (section == "Controls") {
            res.controls_seen = true;   // v90: shared
            if (key == "enabled") res.config.controls_enabled = ParseBool(val, &ok);
            else if (key == "mouse_sensitivity") res.config.mouse_sensitivity = std::clamp(ParseFloat(val, &ok), 0.1f, 5.0f);
            else if (key == "left_stick_deadzone") res.config.left_stick_deadzone = std::clamp(ParseFloat(val, &ok), 0.0f, 0.5f);
            else if (key == "right_stick_deadzone") res.config.right_stick_deadzone = std::clamp(ParseFloat(val, &ok), 0.0f, 0.5f);
            else if (key == "right_stick_sensitivity") res.config.right_stick_sensitivity = std::clamp(ParseFloat(val, &ok), 0.2f, 4.0f);
            else if (key == "invert_camera_x") res.config.invert_camera_x = ParseBool(val, &ok);
            else if (key == "invert_camera_y") res.config.invert_camera_y = ParseBool(val, &ok);
            else if (key == "rumble_scale") res.config.rumble_scale = std::clamp(ParseFloat(val, &ok), 0.0f, 1.0f);
            else if (key == "key_remaps") res.config.key_remaps = ParseIntPairs(uval);
            else if (key == "gamepad_button_remaps") res.config.gamepad_button_remaps = ParseU16Pairs(uval);
            else res.warnings.push_back("Unknown key [Controls]." + key);
        } else if (section == "Gameplay") {
            if (LaterKey(key, val, res.config, &ok)) {}
            else if (key == "enabled") res.config.gameplay_enabled = ParseBool(val, &ok);
            else if (key == "jump_buffering") res.config.jump_buffering = ParseBool(val, &ok);
            else if (key == "jump_buffer_ms") res.config.jump_buffer_ms = std::clamp(ParseInt(val, &ok), 0, 300);
            else if (key == "coyote_time_override") res.config.coyote_time_override = ParseBool(val, &ok);
            else if (key == "coyote_time_ms") res.config.coyote_time_ms = std::clamp(ParseInt(val, &ok), 0, 400);
            else if (key == "air_control_scale") res.config.air_control_scale = std::clamp(ParseFloat(val, &ok), 0.5f, 2.5f);
            else if (key == "santa_speed") res.config.santa_speed = std::clamp(ParseFloat(val, &ok), 1.0f, 2.0f);
            else if (key == "santa_dash") { res.config.santa_dash = std::clamp(ParseInt(val, &ok), 0, 2); sawMoves = true; }
            else if (key == "santa_ledge") { res.config.santa_ledge = std::clamp(ParseInt(val, &ok), 0, 2); sawMoves = true; }
            else if (key == "santa_dash_style") res.config.santa_dash_style = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "santa_sack") { res.config.santa_sack = std::clamp(ParseInt(val, &ok), 0, 2); sawMoves = true; }
            else if (key == "preset") { res.config.preset = uval; sawPreset = true; }
            else if (key == "dash_enabled") { old.dash_enabled = ParseBool(val, &ok); old.seen = true; }
            else if (key == "stomp_kills") res.config.stomp_kills = ParseBool(val, &ok);
            else if (key == "gift_finder") res.config.gift_finder = ParseBool(val, &ok);
            else if (key == "gift_finder_mode") res.config.gift_finder_mode = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "checkpoint_travel") res.config.checkpoint_travel = ParseBool(val, &ok);
            else if (key == "adventure_moves") { old.adventure_moves = ParseBool(val, &ok); old.seen = true; }
            else if (key == "adv_analog") { old.adv_analog = ParseBool(val, &ok); old.seen = true; }
            else if (key == "adv_dash") { old.adv_dash = ParseBool(val, &ok); old.seen = true; }
            else if (key == "adv_ledge") { old.adv_ledge = ParseBool(val, &ok); old.seen = true; }
            else if (key == "adv_sack") { old.adv_sack = ParseBool(val, &ok); old.seen = true; }
            else if (key == "creature_ai") {   // before v24: 0 off, 1 in Adventure, 2 in every mode
                const int was = std::clamp(ParseInt(val, &ok), 0, 2);
                res.config.creature_fight = was ? 1 : 0;
                res.config.creature_where = was == 2 ? 1 : 0;
            }
            else if (key == "creature_fight") res.config.creature_fight = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_reach") res.config.creature_reach = std::clamp(ParseInt(val, &ok), 0, 3);
            else if (key == "creature_where") res.config.creature_where = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "creature_speed") res.config.creature_speed = std::clamp(ParseFloat(val, &ok), 1.0f, 1.75f);
            else if (key == "creature_sight") res.config.creature_sight = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_attackers") res.config.creature_attackers = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_tough") res.config.creature_tough = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_attacks") res.config.creature_attacks = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "creature_knock") res.config.creature_knock = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_quick") res.config.creature_quick = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "creature_damage") res.config.creature_damage = std::clamp(ParseInt(val, &ok), 1, 2);
            else if (key == "creature_rush") res.config.creature_rush = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "nightmare_hit") res.config.nightmare_hit = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "blizzard_balance" || key == "blizzard_level") {
                const int value = ParseInt(val, &ok);
                if (key == "blizzard_balance") res.config.blizzard_balance = value == 1 ? 1 : 0;
                else res.config.blizzard_level = std::clamp(value, 0, 3);
            }
            else if (key == "blizzard_weapon") res.config.blizzard_weapon = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "blizzard_bob") res.config.blizzard_bob = ParseBool(val, &ok);
            else if (key == "blizzard_returns") res.config.blizzard_returns = ParseBool(val, &ok);
            else if (key == "blizzard_extra") res.config.blizzard_extra = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "blizzard_hop") res.config.blizzard_hop = ParseBool(val, &ok);
            else if (key == "blizzard_reload") res.config.blizzard_reload = ParseBool(val, &ok);
            else if (key == "blizzard_fov") res.config.blizzard_fov = std::clamp(ParseFloat(val, &ok), 100.f, 190.f);
            else if (key == "blizzard_gun_fov") res.config.blizzard_gun_fov = weapon_view::lens.Clamp(ParseFloat(val, &ok));
            else if (key == "blizzard_gun_x") res.config.blizzard_gun_x = weapon_view::side.Clamp(ParseFloat(val, &ok));
            else if (key == "blizzard_gun_y") res.config.blizzard_gun_y = weapon_view::height.Clamp(ParseFloat(val, &ok));
            else if (key == "blizzard_gun_z") res.config.blizzard_gun_z = weapon_view::distance.Clamp(ParseFloat(val, &ok));
            else if (key == "blizzard_left") res.config.blizzard_left = ParseBool(val, &ok);
            else if (key == "blizzard_parry_key") {   // v80: before the keys page; the key lines below it in the file win
                res.config.blizzard_parry_key = std::clamp(ParseInt(val, &ok), 0, 5);
                res.config.blizzard_keys.v[bkeys::kParry] = bkeys::FromOldParry(res.config.blizzard_parry_key);
            }
            else if (key == "blizzard_tone" || key == "blizzard_rim") {}   // gone: v108, the weapons have one set of sounds; v110, the Festive ones are not offered
            else if (key == "blizzard_flourish") res.config.blizzard_flourish = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "blizzard_travel") res.config.blizzard_travel = ParseBool(val, &ok);
            else if (key == "blizzard_finder") res.config.blizzard_finder = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key.rfind("blizzard_key_", 0) == 0) {
                const std::string name = key.substr(13);
                for (int i = 0; i < bkeys::kCount; ++i)
                    if (name == bkeys::kFile[i]) { const int vk = bkeys::Valid(ParseInt(val, &ok)); if (vk >= 0) res.config.blizzard_keys.v[i] = vk; if (i == bkeys::kTravel) travelKeySeen = true; }
            }
            else if (key == "blizzard_effects") res.config.blizzard_effects = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "blizzard_snd_all") res.config.blizzard_snd_all = std::clamp(ParseFloat(val, &ok), 0.f, 1.f);
            else if (key == "blizzard_snd_weapons") res.config.blizzard_snd_weapons = std::clamp(ParseFloat(val, &ok), 0.f, 1.f);
            else if (key == "blizzard_snd_hits") res.config.blizzard_snd_hits = std::clamp(ParseFloat(val, &ok), 0.f, 1.f);
            else if (key == "blizzard_snd_pickups") res.config.blizzard_snd_pickups = std::clamp(ParseFloat(val, &ok), 0.f, 1.f);
            else if (key == "blizzard_cross_style") res.config.blizzard_cross_style = std::clamp(ParseInt(val, &ok), 0, 4);
            else if (key == "blizzard_cross_dynamic") res.config.blizzard_cross_dynamic = ParseBool(val, &ok);
            else if (key == "blizzard_cross_size") res.config.blizzard_cross_size = std::clamp(ParseFloat(val, &ok), 2.f, 24.f);
            else if (key == "blizzard_cross_thick") res.config.blizzard_cross_thick = std::clamp(ParseFloat(val, &ok), 1.f, 6.f);
            else if (key == "blizzard_cross_gap") res.config.blizzard_cross_gap = std::clamp(ParseFloat(val, &ok), 0.f, 20.f);
            else if (key == "blizzard_cross_outline") res.config.blizzard_cross_outline = ParseBool(val, &ok);
            else if (key == "blizzard_cross_colour") res.config.blizzard_cross_colour = std::clamp(ParseInt(val, &ok), 0, 5);
            else if (key == "blizzard_cross_alpha") res.config.blizzard_cross_alpha = std::clamp(ParseFloat(val, &ok), 20.f, 100.f);
            else if (key == "ranks") { res.config.ranks = ParseBool(val, &ok); sawRanks = true; }
            else if (key == "key_strafe") res.config.key_strafe = ParseBool(val, &ok);
            else if (key == "free_move") res.config.free_move = ParseBool(val, &ok);
            else if (key == "experimental") { old.experimental = ParseBool(val, &ok); old.seen = true; }
            else if (key == "exp_bunny_hop") res.config.exp_bunny_hop = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "exp_wall_jump") res.config.exp_wall_jump = ParseBool(val, &ok);
            else if (key == "exp_ground_pound") res.config.exp_ground_pound = ParseBool(val, &ok);
            else if (key == "exp_super_bounce") res.config.exp_super_bounce = ParseBool(val, &ok);
            else if (key == "exp_glide") res.config.exp_glide = ParseBool(val, &ok);
            else if (key == "exp_low_gravity") res.config.exp_low_gravity = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "exp_ledge_grab") { old.exp_ledge_grab = ParseBool(val, &ok); old.seen = true; }
            else if (key == "exp_slide") res.config.exp_slide = ParseBool(val, &ok);
            else if (key == "exp_wall_run") res.config.exp_wall_run = ParseBool(val, &ok);
            else if (key == "move_anims") ParseBool(val, &ok);   // gone in v21: the moves always have their animations
            else if (key == "exp_sack_attack") { old.exp_sack_attack = ParseBool(val, &ok); old.seen = true; }
            else if (key == "game_mode") res.config.game_mode = std::clamp(ParseInt(val, &ok), 0, 5);
            else if (ReadChoice(res.config, key, val, ok) || ReadDuo(res.config, key, val, ok)) {}
            else if (key == "santa_anims") { res.config.santa_anims = uval == "true" ? 1 : uval == "false" ? 0 : std::clamp(ParseInt(val, &ok), 0, 3); if (res.config.santa_anims == 2) res.config.santa_anims = 1; sawAnims = true; }   // 2: the earlier Enhanced, gone from the menus
            else if (key == "feet_ground") { res.config.feet_ground = ParseBool(val, &ok); sawFeet = true; }
            else if (key == "suit_colour") res.config.suit_colour = std::clamp(ParseInt(val, &ok), 0, 8);
            else if (key == "present_combo") res.config.present_combo = ParseBool(val, &ok);
            else if (key == "ta_target_factor") res.config.ta_target_factor = std::clamp(ParseFloat(val, &ok), 0.5f, 2.0f);
            else if (key == "random_replay") res.config.random_replay = ParseBool(val, &ok);
            else if (key == "chapter_levels") { res.config.chapter_levels = std::clamp(ParseInt(val, &ok), 0, 8); if (!kDefinitive && res.config.chapter_levels == 7) res.config.chapter_levels = 0; if (!kDefinitive && (res.config.chapter_levels == 1 || res.config.chapter_levels == 3 || res.config.chapter_levels == 5)) res.config.chapter_levels = 8; if (!kDefinitive && res.config.chapter_levels == 2) res.config.chapter_levels = 4; }   // Towers, Journeys and Machinations gave way to the calendar, the Remixes to The Long Way Home
            else if (key == "chapter_tone") res.config.chapter_tone = ParseBool(val, &ok);
            else if (key == "ta_ghost") res.config.ta_ghost = ParseBool(val, &ok);
            else if (key == "coop_loopback") res.config.coop_loopback = ParseBool(val, &ok);
            else if (key == "menu_tour") res.config.menu_tour = ParseBool(val, &ok);
            else if (key == "coop_open") res.config.coop_open = ParseBool(val, &ok);
            else if (key == "coop_style") res.config.coop_style = std::clamp(ParseInt(val, &ok), 0, 1);
            else if (key == "coop_bubble") res.config.coop_bubble = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "coop_bubble_limit") res.config.coop_bubble_limit = std::clamp(ParseInt(val, &ok), 1, 20);
            else if (key == "coop_bounce") res.config.coop_bounce = ParseBool(val, &ok);
            else if (key == "coop_twins") res.config.coop_twins = ParseBool(val, &ok);
            else if (key == "coop_exit") res.config.coop_exit = ParseBool(val, &ok);
            else if (key == "coop_combo") res.config.coop_combo = ParseBool(val, &ok);
            else if (key == "coop_rank") res.config.coop_rank = ParseBool(val, &ok);
            else if (key == "coop_local") res.config.coop_local = ParseBool(val, &ok);
            else if (key == "coop_partner_hue") res.config.coop_partner_hue = std::clamp(ParseFloat(val, &ok), 0.f, 360.f);
            else if (key == "lock_cues") res.config.lock_cues = ParseBool(val, &ok);
            else if (key == "present_tracker") res.config.present_tracker = ParseBool(val, &ok);
            else if (key == "quick_restart_enabled") res.config.quick_restart_enabled = ParseBool(val, &ok);
            else if (key == "quick_restart_key") res.config.quick_restart_key = uval;
            else if (key == "practice_mode") res.config.practice_mode = ParseBool(val, &ok);
            else if (key == "infinite_lives") res.config.infinite_lives = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Gameplay]." + key);
        } else if (section == "Audio") {
            if (key == "fx_volume") res.config.fx_volume = ParseFloat(val, &ok);
            else if (key == "music_volume") res.config.music_volume = ParseFloat(val, &ok);
            else if (key == "interface_volume") res.config.interface_volume = ParseFloat(val, &ok);
            else if (key == "ambient_volume") res.config.ambient_volume = ParseFloat(val, &ok);
            else if (key == "voices_volume") res.config.voices_volume = ParseFloat(val, &ok);
            else if (key == "sound_source") res.config.sound_source = std::clamp(ParseInt(val, &ok), 0, 3);
            else if (key == "collectibles") res.config.collectibles = std::clamp(ParseInt(val, &ok), 0, 3);
            else if (key == "music_source") res.config.music_source = std::clamp(ParseInt(val, &ok), 0, kDefinitive ? 10 : 8);
            else if (key == "music_shuffle") res.config.music_shuffle = ParseBool(val, &ok);
            else if (key == "music_mute") res.config.music_mute = ParseBool(val, &ok);
            else if (key == "music_midi_boost") res.config.music_midi_boost = std::clamp(ParseFloat(val, &ok), 0.5f, 2.0f);
            else res.warnings.push_back("Unknown key [Audio]." + key);
        } else if (section == "World") {   // v90
            res.world_seen = true;
            if (key == "world_enabled") res.config.world_enabled = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "world_sky") res.config.world_sky = ParseBool(val, &ok);
            else if (key == "world_mist") res.config.world_mist = std::clamp(ParseInt(val, &ok), 0, 2);
            else if (key == "world_mist_tone") res.config.world_dark_mist = ParseInt(val, &ok) == 1;
            else if (key == "world_mist_surface") res.config.world_mist_surface = ParseBool(val, &ok);
            else if (key == "world_valley") res.config.world_valley = ParseBool(val, &ok);
            else if (key == "world_bases") res.config.world_bases = ParseBool(val, &ok);
            else if (key == "world_feet") res.config.world_feet = ParseBool(val, &ok);
            else if (key == "world_far_props") res.config.world_hide_far = ParseInt(val, &ok) == 1;
            else if (key == "world_solid") res.config.world_solid = ParseBool(val, &ok);
            else if (key == "world_dark_corners") res.config.world_dark_corners = std::clamp(ParseInt(val, &ok), 0, 2);
            else res.warnings.push_back("Unknown key [World]." + key);
        } else if (section == "Interface") {
            if (key == "overlay_hotkey") res.config.overlay_hotkey = uval;
            else if (key == "overlay_start_open") res.config.overlay_start_open = ParseBool(val, &ok);
            else if (key == "show_f10_hint") res.config.show_f10_hint = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Interface]." + key);
        } else if (section == "Compatibility") {
            if (key == "dxvk_chain_dll") res.config.dxvk_chain_dll = uval;
            else if (key == "pause_on_focus_loss") res.config.pause_on_focus_loss = ParseBool(val, &ok);
            else if (key == "confine_cursor") res.config.confine_cursor = ParseBool(val, &ok);
            else if (key == "block_background_cpu_spin") res.config.block_background_cpu_spin = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Compatibility]." + key);
        } else if (section == "Diagnostics") {
            if (key == "log_level") res.config.log_level = uval;
            else if (key == "max_log_bytes") res.config.max_log_bytes = static_cast<uint32_t>(std::max(4096, ParseInt(val, &ok)));
            else if (key == "crash_diagnostics") res.config.crash_diagnostics = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Diagnostics]." + key);
        } else if (section == "Experimental") {
            if (key == "allow_unverified_fps") res.config.allow_unverified_fps = ParseBool(val, &ok);
            else res.warnings.push_back("Unknown key [Experimental]." + key);
        } else {
            res.warnings.push_back("Unknown section [" + section + "]");
        }

        if (!ok) {
            res.had_parse_errors = true;
            res.warnings.push_back("Invalid value for [" + section + "]." + key + " at line " + std::to_string(lineNo));
        }
    }
    // v19: a file from before the setting: Enhanced in every style but Classic.
    if (old.seen && !sawMoves) ConvertOldMoves(old, res.config);
    if (!sawAnims) res.config.santa_anims = presets::Detect(res.config) != 0 ? 1 : 0;
    if (!sawFeet) res.config.feet_ground = res.config.santa_anims != 0;   // v22.1: a file from before: with the animations
    if (!sawRanks) {   // v37: a file from before: as its preset has it, so it stays that preset
        const int plain = presets::Detect(res.config);
        res.config.ranks = plain < 0 || plain > presets::kClassicPlus;
    }
    const int preset = sawPreset ? presets::Find(res.config.preset) : -1;   // v33: an older name becomes today's
    res.config.preset = presets::FileName(preset >= 0 ? preset : presets::Nearest(res.config));

    if (res.config.schema_version < 3) {   // v74: what the preset gained since the file was written
        if (res.config.preset == "Adventurer" || res.config.preset == "Adventure") res.config.creature_attacks = 1;
        res.config.schema_version = 3;
    }
    if (!res.world_seen) {   // v90: a file from before the World look was shared: as its play style has it
        const int base = presets::Find(res.config.preset);
        res.config.world_enabled = base > presets::kClassicPlus ? 2 : 1;
    }
    if (!travelKeySeen) res.config.blizzard_keys.v[bkeys::kTravel] = bkeys::FreeFor(res.config.blizzard_keys.v, bkeys::kTravel);   // v127
    if (res.config.blizzard_creature_fx < 0) res.config.blizzard_creature_fx = res.config.blizzard_effects;
    res.config.schema_version = std::max(res.config.schema_version, 4);
    return res;
}

ConfigLoadResult LoadConfigFile(const std::wstring& path) {
    std::ifstream in(path, std::ios::in);
    if (!in.is_open()) {
        ConfigLoadResult res;
        res.loaded_from_file = false;
        return res;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    auto res = ParseConfigToml(ss.str());
    res.loaded_from_file = true;
    return res;
}

std::string SerializeConfigToml(const ModConfig& cfg) {
    std::ostringstream out;
    out << "# Santa Claus in Trouble: Rewrapped (SCIT HD Enhanced), settings\n\n";
    out << "[General]\n";
    out << "plus_suit = " << (cfg.plusSuit?"true":"false") << "\n";
    if (kDefinitive) out << "hero = " << cfg.hero << "\nsanta_look = " << cfg.santa_look << "\nrosso_look = " << cfg.rosso_look << "\nlast_set = " << cfg.last_set << "\nlast_chapter = " << cfg.last_chapter << "\nlast_level = " << cfg.last_level << "\nhd_levels = " << (cfg.hd_levels ? "true" : "false")
                         << "\n";
    out << "rosso_sky = " << (cfg.rosso_sky ? "true" : "false") << "\nsanta_sky = " << (cfg.santa_sky ? "true" : "false") << "\n";
    out << "combined_menu = " << (cfg.combinedMenu?"true":"false") << "\nunified_audio = " << (cfg.unifiedAudio?"true":"false") << "\n";
    out << "hud_size = " << cfg.hudSize << "\nhud_alpha = " << cfg.hudAlpha << "\nbar_time = " << cfg.barTime
        << "\nweapon_sway = " << cfg.swayAmount << "\ndamage_arrows = " << (cfg.damageArrows?"true":"false")
        << "\nhit_markers = " << (cfg.hitMarkers?"true":"false") << "\n";
    out << "schema_version = " << cfg.schema_version << "\n";
    out << "enabled = " << (cfg.enabled ? "true" : "false") << "\n\n";

    out << "[Display]\n";
    out << "window_mode = \"" << WindowModeToString(cfg.window_mode) << "\"\n";
    out << "monitor_index = " << cfg.monitor_index << "\n";
    out << "width = " << cfg.width << "\n";
    out << "height = " << cfg.height << "\n";
    out << "refresh_rate = " << cfg.refresh_rate << "\n";
    out << "vsync = \"" << VSyncModeToString(cfg.vsync) << "\"\n";
    out << "high_dpi_aware = " << (cfg.high_dpi_aware ? "true" : "false") << "\n\n";

    out << "[Graphics]\n";
    out << "msaa_samples = " << cfg.msaa_samples << "\n";
    out << "anisotropy = " << cfg.anisotropy << "\n\n";

    out << "[Performance]\n";
    out << "fps_limit = " << cfg.fps_limit << "\n";
    out << "frame_pacing = \"" << FramePacingToString(cfg.frame_pacing) << "\"\n";
    out << "show_fps_counter = " << (cfg.show_fps_counter ? "true" : "false") << "\n";
    out << "hud_corner = " << cfg.hud_corner << "\n";
    out << "show_frametime_graph = " << (cfg.show_frametime_graph ? "true" : "false") << "\n\n";

    out << "[Camera]\n";
    out << "enabled = " << (cfg.camera_enabled ? "true" : "false") << "\n";
    out << "fov_degrees = " << cfg.fov_degrees << "\n";
    out << "ultrawide_aspect_fix = " << (cfg.ultrawide_aspect_fix ? "true" : "false") << "\n";
    out << "camera_recenter_enabled = " << (cfg.camera_recenter_enabled ? "true" : "false") << "\n";
    out << "camera_recenter_key = \"" << cfg.camera_recenter_key << "\"\n";
    out << "camera_smoothing = " << cfg.camera_smoothing << "\n";
    out << "camera_distance = " << cfg.camera_distance << "\n";
    out << "camera_height = " << cfg.camera_height << "\n";
    out << "first_person = " << (cfg.first_person ? "true" : "false") << "\n";
    out << "camera_free = " << (cfg.camera_free ? "true" : "false") << "\n";
    out << "camera_look = " << (cfg.camera_look ? "true" : "false") << "\n";
    out << "camera_follow = " << cfg.camera_follow << "\n\n";

    out << "[Controls]\n";
    out << "enabled = " << (cfg.controls_enabled ? "true" : "false") << "\n";
    out << "mouse_sensitivity = " << cfg.mouse_sensitivity << "\n";
    out << "left_stick_deadzone = " << cfg.left_stick_deadzone << "\n";
    out << "right_stick_deadzone = " << cfg.right_stick_deadzone << "\n";
    out << "right_stick_sensitivity = " << cfg.right_stick_sensitivity << "\n";
    out << "invert_camera_x = " << (cfg.invert_camera_x ? "true" : "false") << "\n";
    out << "invert_camera_y = " << (cfg.invert_camera_y ? "true" : "false") << "\n";
    out << "rumble_scale = " << cfg.rumble_scale << "\n";
    out << "key_remaps = \"" << SerializeIntPairs(cfg.key_remaps) << "\"\n";
    out << "gamepad_button_remaps = \"" << SerializeU16Pairs(cfg.gamepad_button_remaps) << "\"\n\n";

    out << "[Gameplay]\n";
    out << "enabled = " << (cfg.gameplay_enabled ? "true" : "false") << "\n";
    out << "jump_buffering = " << (cfg.jump_buffering ? "true" : "false") << "\n";
    out << "jump_buffer_ms = " << cfg.jump_buffer_ms << "\n";
    out << "coyote_time_override = " << (cfg.coyote_time_override ? "true" : "false") << "\n";
    out << "coyote_time_ms = " << cfg.coyote_time_ms << "\n";
    out << "air_control_scale = " << cfg.air_control_scale << "\n";
    out << "santa_speed = " << cfg.santa_speed << "\n";
    out << "preset = \"" << cfg.preset << "\"\n";
    out << "santa_dash = " << cfg.santa_dash << "\n";
    out << "santa_ledge = " << cfg.santa_ledge << "\n";
    out << "santa_dash_style = " << cfg.santa_dash_style << "\n";
    out << "santa_sack = " << cfg.santa_sack << "\n";
    out << "stomp_kills = " << (cfg.stomp_kills ? "true" : "false") << "\n";
    out << "gift_finder = " << (cfg.gift_finder ? "true" : "false") << "\n";
    out << "gift_finder_mode = " << cfg.gift_finder_mode << "\n";
    out << "checkpoint_travel = " << (cfg.checkpoint_travel ? "true" : "false") << "\n";
    out << "creature_fight = " << cfg.creature_fight << "\n";
    out << "creature_reach = " << cfg.creature_reach << "\n";
    out << "creature_where = " << cfg.creature_where << "\n";
    out << "creature_speed = " << cfg.creature_speed << "\n";
    out << "creature_sight = " << cfg.creature_sight << "\n";
    out << "creature_attackers = " << cfg.creature_attackers << "\n";
    out << "creature_tough = " << cfg.creature_tough << "\n";
    out << "creature_knock = " << cfg.creature_knock << "\n";
    out << "creature_attacks = " << cfg.creature_attacks << "\n";
    out << "creature_quick = " << cfg.creature_quick << "\n";
    out << "creature_damage = " << cfg.creature_damage << "\n";
    out << "creature_rush = " << cfg.creature_rush << "\n";
    out << "nightmare_hit = " << cfg.nightmare_hit << "\n";
    out << "blizzard_balance = " << cfg.blizzard_balance << "\n";
    out << "blizzard_level = " << cfg.blizzard_level << "\n";
    out << "blizzard_weapon = " << cfg.blizzard_weapon << "\n";
    out << "blizzard_bob = " << (cfg.blizzard_bob ? "true" : "false") << "\n";
    out << "blizzard_returns = " << (cfg.blizzard_returns ? "true" : "false") << "\n";
    out << "blizzard_cut = " << (cfg.blizzard_cut ? "true" : "false") << "\n";
    out << "blizzard_paths = " << (cfg.blizzard_paths ? "true" : "false") << "\n";
    out << "blizzard_extra = " << cfg.blizzard_extra << "\n";
    out << "blizzard_hop = " << (cfg.blizzard_hop ? "true" : "false") << "\n";
    out << "blizzard_reload = " << (cfg.blizzard_reload ? "true" : "false") << "\n";
    out << "blizzard_fov = " << cfg.blizzard_fov << "\n";
    out << "blizzard_gun_fov = " << cfg.blizzard_gun_fov << "\n";
    out << "blizzard_gun_light = " << cfg.blizzard_gun_light << "\n";
    out << "blizzard_dash = " << (cfg.blizzard_dash ? "true" : "false") << "\n";
    out << "blizzard_slide = " << (cfg.blizzard_slide ? "true" : "false") << "\n";
    out << "blizzard_ledge = " << (cfg.blizzard_ledge ? "true" : "false") << "\n";
    out << "blizzard_in_world = " << (cfg.blizzard_in_world ? "true" : "false") << "\n";

    out << "blizzard_gun_x = " << cfg.blizzard_gun_x << "\n";
    out << "blizzard_gun_y = " << cfg.blizzard_gun_y << "\n";
    out << "blizzard_gun_z = " << cfg.blizzard_gun_z << "\n";
    out << "blizzard_left = " << (cfg.blizzard_left ? "true" : "false") << "\n";
    out << "blizzard_effects = " << cfg.blizzard_effects << "\n";
    out << "blizzard_hit_effects = " << cfg.blizzard_hit_effects << "\n";
    out << "blizzard_creature_fx = " << cfg.blizzard_creature_fx << "\n";
    out << "blizzard_marks = " << cfg.blizzard_marks << "\n";
    out << "blizzard_parry_star = " << cfg.blizzard_parry_star << "\n";
    out << "blizzard_traces = " << cfg.blizzard_traces << "\n";
    out << "blizzard_bullet_holes = " << (cfg.blizzard_bullet_holes ? "true" : "false") << "\n";
    out << "blizzard_parry_key = " << cfg.blizzard_parry_key << "\n";
    out << "blizzard_finder = " << cfg.blizzard_finder << "\n";
    out << "blizzard_travel = " << (cfg.blizzard_travel ? "true" : "false") << "\n";
    out << "blizzard_style = " << cfg.blizzard_style << "\n";
    out << "blizzard_gloves = " << cfg.blizzard_gloves << "\n";
    out << "blizzard_slide_legs = " << (cfg.blizzard_slide_legs ? "true" : "false") << "\n";
    out << "blizzard_flourish = " << cfg.blizzard_flourish << "\n";
    for (int i = 0; i < bkeys::kCount; ++i) out << "blizzard_key_" << bkeys::kFile[i] << " = " << cfg.blizzard_keys.v[i] << "\n";   // Windows key codes, 0 = none
    out << "blizzard_snd_all = " << cfg.blizzard_snd_all << "\n";
    out << "blizzard_snd_weapons = " << cfg.blizzard_snd_weapons << "\n";
    out << "blizzard_snd_hits = " << cfg.blizzard_snd_hits << "\n";
    out << "blizzard_snd_pickups = " << cfg.blizzard_snd_pickups << "\n";
    out << "blizzard_cross_style = " << cfg.blizzard_cross_style << "\n";
    out << "blizzard_cross_dynamic = " << (cfg.blizzard_cross_dynamic ? "true" : "false") << "\n";
    out << "blizzard_cross_size = " << cfg.blizzard_cross_size << "\n";
    out << "blizzard_cross_thick = " << cfg.blizzard_cross_thick << "\n";
    out << "blizzard_cross_gap = " << cfg.blizzard_cross_gap << "\n";
    out << "blizzard_cross_outline = " << (cfg.blizzard_cross_outline ? "true" : "false") << "\n";
    out << "blizzard_cross_colour = " << cfg.blizzard_cross_colour << "\n";
    out << "blizzard_cross_alpha = " << cfg.blizzard_cross_alpha << "\n";
    out << "ranks = " << (cfg.ranks ? "true" : "false") << "\n";
    out << "key_strafe = " << (cfg.key_strafe ? "true" : "false") << "\n";
    out << "free_move = " << (cfg.free_move ? "true" : "false") << "\n";
    out << "exp_bunny_hop = " << cfg.exp_bunny_hop << "\n";
    out << "exp_wall_jump = " << (cfg.exp_wall_jump ? "true" : "false") << "\n";
    out << "exp_ground_pound = " << (cfg.exp_ground_pound ? "true" : "false") << "\n";
    out << "exp_super_bounce = " << (cfg.exp_super_bounce ? "true" : "false") << "\n";
    out << "exp_glide = " << (cfg.exp_glide ? "true" : "false") << "\n";
    out << "exp_low_gravity = " << cfg.exp_low_gravity << "\n";
    out << "exp_slide = " << (cfg.exp_slide ? "true" : "false") << "\n";
    out << "exp_wall_run = " << (cfg.exp_wall_run ? "true" : "false") << "\n";
    out << "game_mode = " << cfg.game_mode << "\n";
    if (!kDefinitive) {
        out << "bells = " << cfg.bells << "\n";
        out << "choices_made = " << (cfg.choices_made ? "true" : "false") << "\n";
        out << "classic_row = " << (cfg.classic_row ? "true" : "false") << "\n";
        out << "extra_levels = " << (cfg.extra_levels ? "true" : "false") << "\n";
        out << "last_set = " << cfg.last_set << "\n";
        out << "last_chapter = " << cfg.last_chapter << "\n";
        out << "last_level = " << cfg.last_level << "\n";
    }
    out << "pit_rescue = " << (cfg.pit_rescue ? "true" : "false") << "\n";
    out << "santa_anims = " << cfg.santa_anims << "\n";
    out << "feet_ground = " << (cfg.feet_ground ? "true" : "false") << "\n";
    out << "suit_colour = " << cfg.suit_colour << "\n";
    out << "present_combo = " << (cfg.present_combo ? "true" : "false") << "\n";
    out << "ta_target_factor = " << cfg.ta_target_factor << "\n";
    out << "random_replay = " << (cfg.random_replay ? "true" : "false") << "\n";
    out << "chapter_levels = " << cfg.chapter_levels << "\n";
    out << "chapter_tone = " << (cfg.chapter_tone ? "true" : "false") << "\n";
    out << "ta_ghost = " << (cfg.ta_ghost ? "true" : "false") << "\n";
    if (cfg.coop_loopback) out << "coop_loopback = true\n";
    out << "coop_open = " << (cfg.coop_open ? "true" : "false") << "\n";
    out << "coop_style = " << cfg.coop_style << "\n";
    out << "coop_bubble = " << cfg.coop_bubble << "\n";
    out << "coop_bubble_limit = " << cfg.coop_bubble_limit << "\n";
    out << "coop_bounce = " << (cfg.coop_bounce ? "true" : "false") << "\n";
    out << "coop_twins = " << (cfg.coop_twins ? "true" : "false") << "\n";
    out << "coop_exit = " << (cfg.coop_exit ? "true" : "false") << "\n";
    out << "coop_combo = " << (cfg.coop_combo ? "true" : "false") << "\n";
    out << "coop_rank = " << (cfg.coop_rank ? "true" : "false") << "\n";
    if (HasBlizzard(cfg)) out << "coop_ice = " << (cfg.coop_ice ? "true" : "false") << "\ncoop_thaw = " << cfg.coop_thaw << "\ncoop_tough = " << (cfg.coop_tough ? "true" : "false")
                              << "\ncoop_share = " << (cfg.coop_share ? "true" : "false") << "\n";
    if (cfg.coop_local) out << "coop_local = true\n";
    if (cfg.menu_tour) out << "menu_tour = true\n";
    if (cfg.coop_partner_hue != 120.f) out << "coop_partner_hue = " << cfg.coop_partner_hue << "\n";
    out << "lock_cues = " << (cfg.lock_cues ? "true" : "false") << "\n";
    out << "present_tracker = " << (cfg.present_tracker ? "true" : "false") << "\n";
    out << "quick_restart_enabled = " << (cfg.quick_restart_enabled ? "true" : "false") << "\n";
    out << "quick_restart_key = \"" << cfg.quick_restart_key << "\"\n";
    out << "practice_mode = " << (cfg.practice_mode ? "true" : "false") << "\n";
    out << "infinite_lives = " << (cfg.infinite_lives ? "true" : "false") << "\n\n";

    out << "[Audio]\n";
    out << "fx_volume = " << cfg.fx_volume << "\n";
    out << "music_volume = " << cfg.music_volume << "\n";
    out << "interface_volume = " << cfg.interface_volume << "\n";
    out << "ambient_volume = " << cfg.ambient_volume << "\n";
    out << "voices_volume = " << cfg.voices_volume << "\n";
    if (kDefinitive) out << "sound_source = " << cfg.sound_source << "\ncollectibles = " << cfg.collectibles << "\n";
    out << "music_source = " << cfg.music_source << "\n";
    out << "music_shuffle = " << (cfg.music_shuffle ? "true" : "false") << "\n";
    out << "music_mute = " << (cfg.music_mute ? "true" : "false") << "\n";
    out << "music_midi_boost = " << cfg.music_midi_boost << "\n\n";

    out << "[World]\n";   // v90: the World look, for every mode (rendering/backdrop)
    out << "world_enabled = " << cfg.world_enabled << "\n";
    out << "world_sky = " << (cfg.world_sky ? "true" : "false") << "\n";
    out << "world_mist = " << cfg.world_mist << "\n";
    out << "world_mist_tone = " << (cfg.world_dark_mist ? 1 : 0) << "\n";
    out << "world_mist_surface = " << (cfg.world_mist_surface ? "true" : "false") << "\n";
    out << "world_valley = " << (cfg.world_valley ? "true" : "false") << "\n";
    out << "world_bases = " << (cfg.world_bases ? "true" : "false") << "\n";
    out << "world_feet = " << (cfg.world_feet ? "true" : "false") << "\n";
    out << "world_far_props = " << (cfg.world_hide_far ? 1 : 0) << "\n";
    out << "world_solid = " << (cfg.world_solid ? "true" : "false") << "\n";
    out << "world_dark_corners = " << cfg.world_dark_corners << "\n\n";

    out << "[Interface]\n";
    out << "overlay_hotkey = \"" << cfg.overlay_hotkey << "\"\n";
    out << "overlay_start_open = " << (cfg.overlay_start_open ? "true" : "false") << "\n";
    out << "show_f10_hint = " << (cfg.show_f10_hint ? "true" : "false") << "\n\n";

    out << "[Compatibility]\n";
    out << "dxvk_chain_dll = \"" << cfg.dxvk_chain_dll << "\"\n";
    out << "pause_on_focus_loss = " << (cfg.pause_on_focus_loss ? "true" : "false") << "\n";
    out << "confine_cursor = " << (cfg.confine_cursor ? "true" : "false") << "\n";
    out << "block_background_cpu_spin = " << (cfg.block_background_cpu_spin ? "true" : "false") << "\n\n";

    out << "[Diagnostics]\n";
    out << "log_level = \"" << cfg.log_level << "\"\n";
    out << "max_log_bytes = " << cfg.max_log_bytes << "\n";
    out << "crash_diagnostics = " << (cfg.crash_diagnostics ? "true" : "false") << "\n\n";

    out << "[Experimental]\n";
    out << "allow_unverified_fps = " << (cfg.allow_unverified_fps ? "true" : "false") << "\n";
    return out.str();
}

bool SaveConfigFileAtomic(const std::wstring& path, const ModConfig& cfg) {
    const std::wstring tmpPath = path + L".tmp";
    {
        std::ofstream out(tmpPath, std::ios::out | std::ios::trunc);
        if (!out.is_open()) return false;
        const auto text=SerializeConfigToml(cfg);
        if(path.find(L"scit-shared.toml")==std::wstring::npos) out<<text;
        else {
            std::istringstream in(text);
            bool keep=false;
            for(std::string line;std::getline(in,line);){
                if(!line.empty() && line[0]=='[') keep=line=="[Display]" || line=="[Performance]" || line=="[Graphics]" || line=="[Audio]" || line=="[World]" || line=="[Controls]";   // v90: World, Controls
                if(keep || line=="[General]" || line.rfind("combined_menu ",0)==0 || line.rfind("unified_audio ",0)==0 || line.rfind("schema_version ",0)==0) out<<line<<"\n";
            }
        }
        out.flush();
        if (!out.good()) return false;
    }
    if (!MoveFileExW(tmpPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmpPath.c_str());
        return false;
    }
    return true;
}

} // namespace scit::core
