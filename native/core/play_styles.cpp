// See play_styles.hpp.
#include "core/play_styles.hpp"
#include "core/presets.hpp"

#include <algorithm>
#include <cwchar>

namespace scit::core::styles {
namespace {

const Play kPlays[] = {
    { L"Original", L"The original game, 1:1. Nothing of the mod changes how it plays.", 0, 0 },
    { L"Original + look", L"Plays exactly like the original, with Santa's new animations.", presets::kClassicAnims, 0 },
    { L"Original + 3D", L"The original game with the new animations, and Santa runs where the stick points.", presets::kClassicPlus, 0 },
    { L"Recommended", L"The original goal, made smoother: easier jumps, a long dash and the gift finder.", 3, 0 },
    { L"Adventure", L"Hearts, lock-on and creatures that fight back. Every ledge move, the sack and pit rescue.", presets::kAdventure, 4 },
    { L"Time Attack", L"To the exit as fast as you can: bunny hops, wall runs, slides and a long dash.", presets::kSpeedrunner, 3 },
    { L"Nightmare", L"Experimental and very hard: fast creatures hunt Santa. Dodge and parry.", presets::kAdventure, 5 },
};
constexpr int kCount = int(sizeof kPlays / sizeof kPlays[0]);

// What differs from style i, by menu name; nothing = it is that style.
std::vector<const wchar_t*> Other(const ModConfig& c, int i) {
    const Play& p = kPlays[i];
    ModConfig x = c;
    if (i > 1 && presets::Difficulty(c) >= 0) {
        presets::SetCreatureLevel(x, 0);
        x.creature_fight = presets::Fight(p.preset);
        x.creature_where = 0;
    }
    auto d = presets::Differences(x, p.preset);
    if (i > 1) d.erase(std::remove_if(d.begin(), d.end(), [](const wchar_t* w) { return !std::wcscmp(w, L"Animations") || !std::wcscmp(w, L"View"); }), d.end());
    if (c.game_mode != p.mode) d.push_back(L"Game mode");
    return d;
}

} // namespace

int Count() { return kCount; }
const Play& At(int i) { return kPlays[std::clamp(i, 0, kCount - 1)]; }
int Now(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) if (Other(c, i).empty()) return i;
    return -1;
}
std::wstring NameNow(const ModConfig& c) { const int i = Now(c); return i < 0 ? L"My settings" : kPlays[i].name; }
std::wstring From(const ModConfig& c);
std::wstring About(const ModConfig& c) {
    const int now = Now(c);
    return now >= 0 ? std::wstring(kPlays[now].blurb) : L"Your own mix. " + From(c);
}

void Chooser::Begin(const ModConfig& c, const ModConfig* file) {
    before_ = c;
    if (file && Now(*file) < 0) { mine = *file; has = true; }
    Keep(c);
}
void Chooser::Keep(const ModConfig& c) { if (Now(c) < 0 && !(shelf && shelf->Find(c) >= 0)) { mine = c; has = true; } }
// The Original styles also reset the suit, the present combo and the co-op style, and the first one the chapter colours: those come back
// with the next style that has them. Sound, screen and controls are never touched.
void Chooser::Pick(ModConfig& c, int i) {
    Keep(c);
    const int was = presets::Base(c), music = c.music_source;
    if (was > presets::kClassicPlus) before_ = c;
    else {
        if (c.suit_colour) before_.suit_colour = c.suit_colour;
        if (was != 0 || c.chapter_tone) before_.chapter_tone = c.chapter_tone;
        if (c.present_combo) before_.present_combo = true;
        if (c.coop_style) before_.coop_style = c.coop_style;
    }
    if (i >= kCount) {
        if (has) presets::CopyStyle(c, mine);
    } else {
        const Play& p = At(i);
        presets::Apply(c, p.preset);
        c.game_mode = p.mode;
        if (p.preset > 0) c.chapter_tone = before_.chapter_tone;
        if (p.preset > presets::kClassicPlus) {
            c.suit_colour = before_.suit_colour;
            c.present_combo = before_.present_combo;
            c.coop_style = before_.coop_style;
        }
    }
    c.music_source = music;
}

// ---- v74: the player's own styles ----
bool SameStyle(const ModConfig& a, const ModConfig& b) {
    ModConfig x, y;
    presets::CopyStyle(x, a);
    presets::CopyStyle(y, b);
    x.music_source = y.music_source = 0;   // the soundtrack is no part of a style
    x.preset = y.preset = "";
    return SerializeConfigToml(x) == SerializeConfigToml(y);
}
int Shelf::Find(const ModConfig& c) const {
    for (int i = 0; i < kSlots; ++i) if (has[i] && SameStyle(slot[i], c)) return i;
    return -1;
}
int Shelf::Filled() const { int n = 0; for (bool h : has) n += h; return n; }

int Root(const ModConfig& c) {
    int best = 0;
    size_t least = ~size_t(0);
    for (int i = 0; i < kCount; ++i) {
        const size_t n = Other(c, i).size();
        if (n < least) { least = n; best = i; }
    }
    return best;
}
std::vector<const wchar_t*> Changes(const ModConfig& c) { return Other(c, Root(c)); }
std::wstring Built(const ModConfig& c) {
    const size_t n = Changes(c).size();
    return std::wstring(kPlays[Root(c)].name) + (n ? L" + " + std::to_wstring(n) + (n == 1 ? L" change" : L" changes") : L"");
}
std::wstring From(const ModConfig& c) {
    const auto d = Changes(c);
    std::wstring s = std::wstring(L"From ") + kPlays[Root(c)].name;
    for (size_t i = 0; i < d.size() && i < 3; ++i) s += (i ? L", " : L", with other ") + std::wstring(d[i]);
    if (d.size() > 3) s += L" and " + std::to_wstring(d.size() - 3) + L" more";
    return s + L".";
}

std::vector<Place> Places(const Shelf& s, const Chooser& ch, const ModConfig& c) {
    std::vector<Place> v;
    for (int i = 0; i < kCount; ++i) v.push_back({ 0, i });
    for (int i = 0; i < kSlots; ++i) if (s.has[i]) v.push_back({ 1, i });
    const bool mixNow = Now(c) < 0 && s.Find(c) < 0;
    if (mixNow || (ch.has && Now(ch.mine) < 0 && s.Find(ch.mine) < 0)) v.push_back({ 2, 0 });
    return v;
}
int PlaceNow(const std::vector<Place>& places, const Shelf& s, const ModConfig& c) {
    const int now = Now(c), slot = now < 0 ? s.Find(c) : -1;
    for (size_t i = 0; i < places.size(); ++i) {
        const Place& p = places[i];
        if (now >= 0 ? (p.kind == 0 && p.index == now) : slot >= 0 ? (p.kind == 1 && p.index == slot) : p.kind == 2) return int(i);
    }
    return 0;
}
void Go(ModConfig& c, Chooser& ch, const Shelf& s, Place p) {
    if (p.kind == 0) { ch.Pick(c, p.index); return; }
    if (p.kind == 2) { ch.Pick(c, kCount); return; }
    if (p.index < 0 || p.index >= kSlots || !s.has[p.index]) return;
    ch.Keep(c);
    const int music = c.music_source;
    presets::CopyStyle(c, s.slot[p.index]);
    c.music_source = music;
}
std::wstring PlaceName(Place p) {
    return p.kind == 0 ? std::wstring(At(p.index).name) : p.kind == 1 ? L"My style " + std::to_wstring(p.index + 1) : std::wstring(L"My settings");
}

} // namespace scit::core::styles
