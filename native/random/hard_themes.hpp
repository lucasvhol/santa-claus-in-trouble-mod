#pragma once
// v12 Hard chapters: an atmosphere of its own for each Hard chapter.
//
// A level's .txt (levels/NNN.txt) is read by the same parser as settings/environment_01.txt
// (xmas_world_environment.cpp, 0x454640): every key writes fixed fields of the environment, so a key in the
// level file replaces the environment's value (AmbientLightColor is indexed: "AmbientLightColor <i> r g b
// scale"; DirectionalLightColor is a single light, the last line wins). The theme is merged into the
// level's .txt when the chapter is put in place, so tuning a colour needs no rebuild of the levels.
#include <string>
#include <vector>

namespace scit::random {

struct HardTheme {
    std::wstring name;          // "Moonlit Night"
    std::wstring blurb;         // one plain sentence for the menu's help panel
    // Environment lines, "Key  values" (keys from environment_01.txt). Indexed keys keep their index in the
    // key ("AmbientLightColor 0").
    std::vector<std::pair<std::string, std::string>> lines;
};

// Chapter 1..5; the built-in look, then <game>\scit-hard-themes.ini on top (read on every call, so an edit
// shows on the next start of a Hard chapter). ini: [1]..[5], name=..., blurb=..., Key=values.
// v50: 31..35 is The Long Way Home (Homeward before), where the level (1..4) counts too: the sky goes from sunset to Christmas morning.
HardTheme Theme(int chapter, const std::wstring& game_dir = L"", int level = 1);

// The sky rendering/backdrop.hlsl draws over a level of The Long Way Home: one for each hour of the walk (0: the night as in every other level).
enum Sky { kSunset = 5, kMidnight = 6, kStorm = 7, kAurora = 8, kMorning = 9, kOverClouds = 10 };
int SkyOf(int chapter, int level);

// The level's own .txt with the theme merged in: theme keys replace the level's lines of the same key
// (all of them); every other line (dead zone, fog height band, snow lower limit, sky offset) stays.
std::string ApplyTheme(const std::string& level_txt, const HardTheme& t);

} // namespace scit::random
