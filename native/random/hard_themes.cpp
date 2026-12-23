#include "random/hard_themes.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

// Values are relative to the game's own environment_01.txt (the last line of a key is the one in effect):
//   AmbientLightColor 0  0.10 0.20 0.42  1.55      AmbientLightColor 1  0.05 0.05 0.30  1.45
//   DirectionalLightColor  0.42 0.42 0.10  0.92    DirectionalLightAngles  100 -40
//   FogColor 0 0 0   FogDepthRanges 80 39          SkyColors 0.6 0.6 3.0  0.0 0.0 0.1
//   SkySunColors 2.6 2.5 4.2  0.6 0.5 2.3          SnowFieldSampleDims 10 14 10
// The levels' baked lightmaps carry the shapes; these change the colour of the light, the sky, the fog and
// the snow, so each Hard chapter reads as a different night.
namespace scit::random {
namespace {

HardTheme BuiltIn(int c) {
    HardTheme t;
    switch (c) {
    case 1:
        t.name = L"Moonlit Night";
        t.blurb = L"A cold blue night under a bright moon.";
        t.lines = {
            { "AmbientLightColor 0", "0.08 0.15 0.44\t1.5" },
            { "AmbientLightColor 1", "0.04 0.06 0.30\t1.4" },
            { "DirectionalLightColor", "0.58 0.66 0.86\t1.1" },
            { "DirectionalLightAngles", "140.0\t-35.0" },
            { "FogColor", "0.02 0.03 0.10" },
            { "FogDepthRanges", "75  32" },
            { "SkyColors", "0.30 0.40 1.80\t0.0 0.0 0.06" },
            { "SkySunColors", "1.8 2.0 3.4\t0.4 0.5 1.6" },
        };
        break;
    case 2:
        t.name = L"Blizzard";
        t.blurb = L"Driving snow under a muted gray sky, with clear contrast on spikes and ledges.";
        t.lines = {
            { "AmbientLightColor 0", "0.16 0.19 0.26\t1.40" },
            { "AmbientLightColor 1", "0.10 0.12 0.19\t1.25" },
            { "DirectionalLightColor", "0.52 0.54 0.58\t1.05" },
            { "FogColor", "0.19 0.21 0.25" },
            { "FogDepthRanges", "70  24" },
            { "SkyColors", "0.95 1.00 1.12\t0.32 0.34 0.40" },
            { "SkySunColors", "1.05 1.08 1.18\t0.42 0.44 0.52" },
            { "SnowFieldSampleDims", "6.0  9.0  6.0" },
        };
        break;
    case 3:
        t.name = L"Northern Lights";
        t.blurb = L"Green and violet light from the aurora over the forest.";
        t.lines = {
            { "AmbientLightColor 0", "0.06 0.26 0.30\t1.55" },
            { "AmbientLightColor 1", "0.18 0.06 0.30\t1.4" },
            { "DirectionalLightColor", "0.40 0.58 0.48\t1.1" },
            { "FogColor", "0.0 0.05 0.06" },
            { "FogDepthRanges", "85  40" },
            { "SkyColors", "0.20 1.60 1.10\t0.08 0.0 0.18" },
            { "SkySunColors", "1.0 3.0 2.0\t0.8 0.2 1.8" },
        };
        break;
    case 4:
        t.name = L"Frozen Dusk";
        t.blurb = L"A low sun sets the snow pink and orange.";
        t.lines = {
            { "AmbientLightColor 0", "0.24 0.16 0.30\t1.5" },
            { "AmbientLightColor 1", "0.10 0.06 0.22\t1.4" },
            { "DirectionalLightColor", "0.72 0.48 0.30\t1.2" },
            { "DirectionalLightAngles", "60.0\t-18.0" },
            { "FogColor", "0.20 0.08 0.12" },
            { "FogDepthRanges", "80  35" },
            { "SkyColors", "1.80 0.80 1.20\t0.15 0.05 0.20" },
            { "SkySunColors", "4.0 2.2 1.2\t1.2 0.5 0.6" },
        };
        break;
    default:
        t.name = L"Ember Night";
        t.blurb = L"Red fog and fire light near the volcano.";
        t.lines = {
            { "AmbientLightColor 0", "0.24 0.10 0.10\t1.5" },
            { "AmbientLightColor 1", "0.10 0.04 0.12\t1.4" },
            { "DirectionalLightColor", "0.72 0.40 0.20\t1.2" },
            { "FogColor", "0.16 0.03 0.02" },
            { "FogDepthRanges", "70  30" },
            { "SkyColors", "1.20 0.30 0.15\t0.08 0.0 0.0" },
            { "SkySunColors", "3.5 1.4 0.5\t1.0 0.3 0.1" },
        };
        break;
    }
    return t;
}

// The Long Way Home: one evening, one night and one morning. The colours go with the skies of rendering/backdrop.hlsl (SkyOf), whose sun and moon
// stand 62 degrees round: the light comes from there (242 = 62 + 180).
HardTheme LongWay(int c, int level) {
    HardTheme t;
    const auto set = [&t](const char* a0, const char* a1, const char* sun, const char* angles, const char* fog, const char* range, const char* sky, const char* glow) {
        t.lines = { { "AmbientLightColor 0", a0 }, { "AmbientLightColor 1", a1 }, { "DirectionalLightColor", sun }, { "DirectionalLightAngles", angles },
                    { "FogColor", fog }, { "FogDepthRanges", range }, { "SkyColors", sky }, { "SkySunColors", glow } };
    };
    switch (c) {
    case 31:
        t.name = L"Sunset Town";
        t.blurb = L"The last present is delivered, and the sun goes down behind the roofs.";
        if (level < 3) set("0.36 0.25 0.40\t1.0", "0.22 0.13 0.20\t1.0", "0.96 0.52 0.24\t1.0", "242.0\t-17.0", "0.190 0.118 0.185", "92  100", "1.65 0.75 0.72\t0.16 0.06 0.12", "3.6 2.0 0.9\t1.3 0.6 0.45");
        else set("0.29 0.22 0.45\t1.0", "0.15 0.10 0.26\t1.0", "0.78 0.38 0.24\t1.0", "242.0\t-12.0", "0.140 0.092 0.178", "92  100", "1.30 0.55 1.30\t0.14 0.04 0.16", "3.6 1.6 1.4\t1.0 0.4 0.8");
        break;
    case 32:
        t.name = L"Midnight Lake";
        t.blurb = L"Midnight on the ice, with a full moon to walk by.";
        set("0.125 0.235 0.62\t1.0", "0.055 0.085 0.38\t1.0", "0.52 0.62 0.86\t1.0", "242.0\t-30.0", "0.022 0.040 0.125", "92  100", "0.30 0.40 1.95\t0.0 0.0 0.08", "2.0 2.2 3.8\t0.45 0.55 1.8");
        break;
    case 33:
        t.name = L"Stormy Ridge";
        t.blurb = L"A snowstorm on the ridges, and the stars above it.";
        if (level < 4) {
            set("0.30 0.34 0.42\t1.0", "0.20 0.22 0.28\t1.0", "0.36 0.38 0.42\t1.0", "242.0\t-40.0", "0.225 0.222 0.262", "66  64", "0.95 1.00 1.12\t0.32 0.34 0.40", "1.05 1.08 1.18\t0.42 0.44 0.52");
            t.lines.push_back({ "SnowFieldSampleDims", "6.5  9.5  6.5" });
        } else set("0.19 0.27 0.58\t1.0", "0.22 0.24 0.42\t1.0", "0.56 0.61 0.80\t1.0", "242.0\t-30.0", "0.165 0.175 0.285", "100  110", "0.30 0.40 1.95\t0.0 0.0 0.08", "2.0 2.2 3.8\t0.45 0.55 1.8");
        break;
    case 34:
        t.name = L"Northern Lights";
        t.blurb = L"Green lights in the sky, over the works where the toys come from.";
        set("0.10 0.42 0.40\t1.0", "0.17 0.08 0.38\t1.0", "0.40 0.58 0.52\t1.0", "242.0\t-40.0", "0.018 0.056 0.078", "92  100", "0.20 0.62 1.10\t0.02 0.0 0.10", "1.0 3.0 2.0\t0.8 0.2 1.8");
        break;
    default:
        t.name = L"Christmas Morning";
        t.blurb = L"The sun comes up, and home is not far any more.";
        if (level == 1) set("0.38 0.36 0.50\t1.0", "0.25 0.21 0.25\t1.0", "0.78 0.52 0.36\t1.0", "242.0\t-16.0", "0.66 0.60 0.69", "95  110", "2.0 1.6 1.7\t2.2 1.4 1.2", "2.4 2.0 1.4\t0.8 0.6 0.4");
        else if (level < 4) set("0.36 0.38 0.48\t1.0", "0.23 0.22 0.24\t1.0", "0.88 0.66 0.44\t1.0", "242.0\t-20.0", "0.70 0.68 0.75", "95  110", "2.0 2.0 2.2\t2.4 1.9 1.6", "2.4 2.1 1.5\t0.8 0.65 0.45");
        else set("0.35 0.39 0.47\t1.0", "0.22 0.23 0.22\t1.0", "0.94 0.76 0.52\t1.0", "242.0\t-24.0", "0.70 0.72 0.78", "95  110", "2.1 2.4 2.8\t2.6 2.3 2.0", "2.4 2.2 1.6\t0.8 0.7 0.5");
        break;
    }
    return t;
}

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::wstring Wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

// The key of a level-file line, normalised ("AmbientLightColor 0"; "" for comments and blank lines).
std::string LineKey(const std::string& line) {
    std::istringstream in(line);
    std::string key;
    if (!(in >> key) || key.rfind("//", 0) == 0) return {};
    if (key == "AmbientLightColor") {
        std::string idx;
        in >> idx;
        return key + " " + idx;
    }
    return key;
}

} // namespace

int SkyOf(int chapter, int level) { return chapter < 31 || chapter > 35 ? 0 : chapter == 33 && level == 4 ? kOverClouds : kSunset + chapter - 31; }

HardTheme Theme(int chapter, const std::wstring& game_dir, int level) {
    HardTheme t = chapter > 30 ? LongWay(chapter, level) : BuiltIn(chapter);
    if (game_dir.empty()) return t;
    std::ifstream in(game_dir + L"\\scit-hard-themes.ini");
    if (!in) return t;
    std::string line;
    bool mine = false;
    while (std::getline(in, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[') {
            mine = line.size() > 2 && std::atoi(line.c_str() + 1) == chapter;
            continue;
        }
        const size_t eq = line.find('=');
        if (!mine || eq == std::string::npos) continue;
        const std::string key = Trim(line.substr(0, eq)), value = Trim(line.substr(eq + 1));
        if (key == "name") { t.name = Wide(value); continue; }
        if (key == "blurb") { t.blurb = Wide(value); continue; }
        auto it = std::find_if(t.lines.begin(), t.lines.end(), [&](const auto& l) { return l.first == key; });
        if (it != t.lines.end()) it->second = value;
        else t.lines.push_back({ key, value });
    }
    return t;
}

std::string ApplyTheme(const std::string& level_txt, const HardTheme& t) {
    std::string out;
    std::istringstream in(level_txt);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string key = LineKey(line);
        const bool replaced = !key.empty() && std::any_of(t.lines.begin(), t.lines.end(), [&](const auto& l) { return l.first == key; });
        if (!replaced) out += line + "\r\n";
    }
    out += "\r\n// scit-hd-enhanced Hard chapter look\r\n";
    for (const auto& [key, value] : t.lines) out += key + "\t" + value + "\r\n";
    return out;
}

} // namespace scit::random
