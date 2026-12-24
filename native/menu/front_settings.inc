// Settings in the look of the way into a level (front.inc includes this). Every setting is one of the rows there are already (BuildPages), found by
// its page and its name, with a plainer name and in one place only. What the four choices set shows there as "Own" once it is changed here.
namespace opt {   // the game's own options window (desktop + 0x2CC), used without showing it: read, step, apply. For what only it has.
constexpr uint32_t kVtbl = 0x292884, kShow = 0x49CE0, kCommand = 0x4A120, kWin = 0x2CC;
enum { kApply = 0x12, kSizeDown = 0x17, kSizeUp = 0x18, kPad = 0x1B, kShadowDown = 0x1E, kShadowUp = 0x1F, kLanguage = 0x21 };
bool g_loaded = false, g_apply = false;
uint8_t* Win() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    void *w = nullptr, *vt = nullptr, *of = nullptr;
    if (!desk || !game::ReadPtr(desk + kWin, w) || !w || !game::ReadPtr(w, vt) || vt != game::Rva<void>(kVtbl)) return nullptr;
    return game::ReadPtr(static_cast<uint8_t*>(w) + 0x4C, of) && of == desk ? static_cast<uint8_t*>(w) : nullptr;
}
void Load() {
    uint8_t* w = Win();
    g_loaded = false;
    if (!w || g_apply) return;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    __try {
        const uint32_t focus = *reinterpret_cast<uint32_t*>(desk + 0x70);   // showing it takes the desktop's focus along
        Fn<void(__fastcall*)(void*, void*, int)>(kShow)(w, nullptr, 1);
        *reinterpret_cast<uint32_t*>(desk + 0x70) = focus;
        g_loaded = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void Send(int cmd) {
    uint8_t* w = Win();
    if (!w) return;
    g_optQuiet = true;
    __try { Fn<bool(__fastcall*)(void*, void*, int, int, int)>(kCommand)(w, nullptr, 0, cmd, 0); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_optQuiet = false;
}
bool g_shot = false;   // the developer's picture, where there is no game
uint32_t Get(uint32_t at) {
    if (g_shot) return at == 0xA8 ? 1920 : at == 0xAC ? 1080 : at == 0xB8 ? 2 : 0;
    uint32_t v = 0; uint8_t* w = Win(); if (w) game::ReadU32(w + at, v);
    return v;
}
bool Here() { return g_loaded && !game::InLevel(); }   // the game changes these in its main menu only (the language anywhere)
uint32_t Language() { return Get(0xC0) & 0xFF; }
bool Changed() { return g_loaded && Win() && (Get(0xA8) != Get(0x7C) || Get(0xAC) != Get(0x80) || Get(0xB8) != Get(0x8C) || Get(0xBC) != Get(0x90) || Language() != (Get(0x94) & 0xFF)); }
std::wstring Words(uint32_t id, const wchar_t* otherwise) { const std::wstring* s = g_loaded ? GameString(id) : nullptr; return s && !s->empty() ? *s : std::wstring(otherwise); }
void NextLanguage(int dir) {   // it only goes on: once round but one is one back
    const uint32_t from = Language();
    Send(kLanguage);
    if (dir > 0) return;
    uint32_t now = Language();
    int round = 1;
    for (; now != from && round < 20; ++round) { Send(kLanguage); now = Language(); }
    for (int i = 0; i < round - 1; ++i) Send(kLanguage);
}
} // namespace opt

struct SetItem {
    Row row;
    int choice = -1;     // a section's name: the choice whose option stands beside it
    const wchar_t* part = nullptr;   // which option of a choice brings it
    bool info = false, press = false, cards = false;
};
struct SetCategory { const wchar_t* name; const wchar_t* about; std::vector<SetItem> items; bool hero = false; int beside = 0; };   // beside: fr::Beside
std::vector<SetItem*> g_setShown;
int g_setCat = 0;
std::set<std::wstring> g_setTaken;   // the old pages' rows that are here

// Menu names have capitals: "Late jump window" -> "Late Jump Window".
std::wstring Titled(std::wstring s) {
    static const std::set<std::wstring> little = { L"a", L"an", L"and", L"at", L"by", L"for", L"in", L"of", L"on", L"or", L"the", L"to", L"up", L"with", L"fps", L"ms" };
    for (size_t at = 0; at < s.size();) {
        const size_t end = std::min(s.find(L' ', at), s.size());
        if (at == 0 || !little.count(s.substr(at, end - at))) s[at] = wchar_t(towupper(s[at]));
        at = end + 1;
    }
    return s;
}
int HowTheyAct() { const auto& c = Cfg(); return c.creature_where == 0 || c.creature_fight == 0 ? 0 : std::clamp(c.creature_fight, 1, 2); }

std::vector<SetCategory>& SetCategories() {
    static std::vector<SetCategory> all = [] {
        auto& c = Cfg();
        std::vector<SetCategory> v;
        const auto category = [&](const wchar_t* name, const wchar_t* about) { v.push_back({ name, about, {} }); };
        const auto put = [&](Row r) -> SetItem& { v.back().items.push_back({}); v.back().items.back().row = std::move(r); return v.back().items.back(); };
        const auto head = [&](const wchar_t* text, int choice = -1) { put(Header(text)).choice = choice; };
        using Names = std::vector<std::wstring>;
        // One of the rows there are, by another name; names: other words for its options, in the same order.
        const auto take = [&](const wchar_t* page, const wchar_t* row, const wchar_t* label, Names names = {}, const wchar_t* help = nullptr) -> SetItem& {
            for (const Page& p : Pages()) if (!wcscmp(p.name, page)) for (const Row& r : p.rows) if (r.label == row) {
                g_setTaken.insert(std::wstring(page) + L"/" + row);
                Row k = r;
                k.label = label;
                k.dynLabel = nullptr;
                if (!names.empty() && k.pick) {
                    k.names = names;
                    k.value = [names, pick = k.pick, old = r.value] { const int i = pick(); return i >= 0 && i < int(names.size()) ? names[size_t(i)] : old(); };
                }
                if (help) k = Help(std::move(k), help);
                if (Fps() && (r.sliderValue || r.readRail)) k.value = [old = r.value] { const std::wstring s = old(); const size_t at = s.find_first_of(L"+-0123456789"); if (at == std::wstring::npos) return s;
                    std::wstring n = s.substr(at);
                    if (n.find(L'.') != std::wstring::npos && n.find_first_not_of(L"+-0123456789.") == std::wstring::npos) { while (n.back() == L'0') n.pop_back(); if (n.back() == L'.') n.pop_back(); }   // 7.00 -> 7
                    return n; };
                if (r.full) k.value = [full = r.full, skip = r.label.size()] { const std::wstring s = full(); return s.size() > skip + 2 ? s.substr(skip + 2) : s; };   // the number without its name
                return put(std::move(k));
            }
            Log("Settings: there is no row %s", Narrow(std::wstring(page) + L" / " + row).c_str());
            return put(Header(label));
        };
        const auto shownWhen = [](SetItem& i, std::function<bool()> when) { i.row.visible = [when, was = i.row.visible] { return when() && (!was || was()); }; };
        const auto part = [](SetItem& i, const wchar_t* of) { i.part = of; };
        // v126: Rosso's levels have a light of their own, where they are installed.
        const auto rossoLight = [&] {
            const auto now = [&c] { return c.rosso_sky ? 1 : 0; };
            SetItem& i = put(HelpEach(Choice(L"Rosso's levels", { L"Night", L"Day" }, now, [&c](int n) { c.rosso_sky = n == 1; }), now,
                                      { L"Santa's night over Rosso's levels: dark meadows under the stars.", L"A blue sky with clouds and green hills, as fits his spring levels." }));
            shownWhen(i, [] { return FrontReady(6, 0); });
        };
        const auto counters = [&](const wchar_t* page) {
            take(page, L"Presents left", L"Presents left");
            take(page, L"Level timer", L"Level timer");
        };
        const auto info = [&](const wchar_t* label, const wchar_t* value, const wchar_t* help) { std::wstring s = value; put(Help(Row{ label, [s] { return s; }, [](int) {} }, help)).info = true; };

        // Display and Sound are the same for both mods, but for a few rows.
        const auto display = [&] {
        category(L"Display", L"The picture, and what the mod shows on it.");
        head(L"Picture");
        take(L"Display", L"Window", L"Window mode");
        Row size{ L"Resolution", [] { return std::to_wstring(opt::Get(0xA8)) + L" x " + std::to_wstring(opt::Get(0xAC)); }, [](int dir) { opt::Send(dir > 0 ? opt::kSizeUp : opt::kSizeDown); } };
        // Borderless has the screen's own size, and a window may have one of its own, below.
        size.visible = [&c] { return opt::Here() && c.window_mode != core::WindowMode::Borderless && !(c.window_mode == core::WindowMode::Windowed && c.width > 0); };
        put(Help(std::move(size), L"Takes effect the next time the game starts."));
        take(L"Display", L"Window size", L"Window size");
        take(L"Display", L"Monitor", L"Monitor");
        take(L"Display", L"Vertical sync", L"Vertical sync");
        Row keep{ L"Keep these settings", [] { return Fmt(L"Keep (%.0f s)", std::max(0., displayUntil - Now())); }, [](int) { displayUntil = 0; }, [] { return displayUntil > 0; } };
        put(Help(std::move(keep), L"Press this to keep it. Otherwise it goes back to how it was.")).press = true;
        static const std::vector<int> fps = { 30, 60, 75, 90, 120, 144 };   // always one: without it the game heats the computer for nothing
        put(Help(Choice(L"Frame rate limit", { L"30 fps", L"60 fps", L"75 fps", L"90 fps", L"120 fps", L"144 fps" }, [&c] { return IndexOf(fps, c.fps_limit); }, [&c](int i) { c.fps_limit = fps[size_t(i)]; }),
                 L"The most frames per second the game draws."));
        g_setTaken.insert(L"Display/Frame rate limit");
        take(L"Display", L"Texture filtering", L"Texture filtering");
        Row shadows{ L"Shadows", [] { return std::to_wstring(opt::Get(0xB8)); }, [](int dir) { opt::Send(dir > 0 ? opt::kShadowUp : opt::kShadowDown); } };
        shadows.names = { L"Low", L"Good", L"Best" };
        shadows.pick = [] { return int(opt::Get(0xB8)); };
        shadows.value = [n = shadows.names] { const uint32_t i = opt::Get(0xB8); return i < 3 ? n[i] : std::wstring(); };
        shadows.step = [](int dir) { const uint32_t i = opt::Get(0xB8); if (dir > 0 && i >= 2) { opt::Send(opt::kShadowDown); opt::Send(opt::kShadowDown); } else opt::Send(dir > 0 ? opt::kShadowUp : opt::kShadowDown); };
        shadows.visible = opt::Here;
        put(Help(std::move(shadows), L"How fine Santa's and the creatures' shadows are. Takes effect when you leave Settings."));
        head(L"On-screen display");
        if (Fps()) {
            take(L"Interface", L"Scale", L"Size", {}, L"How large health, ammunition and the rest are drawn.");
            take(L"Interface", L"Opacity", L"Opacity", {}, L"How solid they are drawn.");
            take(L"Interface", L"Bar", L"Weapon list", {}, L"How long the list of weapons stays up after a change. 0: never shown.");
            take(L"Interface", L"Damage direction", L"Damage direction", {}, L"Red marks round the middle show where a hit came from and which creature is about to attack.");
            take(L"Interface", L"Hit markers", L"Hit markers", {}, L"A short mark in the middle when a shot hits.");
            counters(L"Interface");
            take(L"Interface", L"FPS counter", L"FPS counter");
            take(L"Interface", L"Frame time graph", L"Frame time graph");
            take(L"Interface", L"Mod info position", L"Display position");
        } else {
        counters(L"On-screen info");
        take(L"On-screen info", L"Ranks", L"Rank at the exit", {}, L"S to D when a level is finished. Your best times and medals are kept either way.");
        take(L"On-screen info", L"FPS counter", L"FPS counter");
        take(L"On-screen info", L"Frame time graph", L"Frame time graph");
        take(L"On-screen info", L"Mod info position", L"Display position");
        }
        head(L"Language");
        Row language{ L"Game language", [] { return opt::Words(0x80 + opt::Language(), L"English"); }, [](int dir) { opt::NextLanguage(dir); } };
        language.visible = [] { return opt::g_loaded; };
        put(Help(std::move(language), L"The game's own texts. What the mod adds is in English. Takes effect when you leave Settings."));
        };
        const auto sound = [&] {
        category(L"Sound", L"How loud everything is, and which music plays.");
        head(L"Volume");
        for (const auto& [row, label] : { std::pair{ L"Music", L"Music" }, { L"Effects", L"Effects" }, { L"Ambience", L"Ambience" }, { L"Voices", L"Voices" }, { L"Menu", L"Menu sounds" } }) {
            SetItem& k = take(L"Volume", row, label, {}, L"Left and right for small steps, or drag it. A double click sets it back.");
            k.row.value = [was = k.row.value] { const std::wstring s = was(); return s.empty() || s[0] != L'-' ? s : std::wstring(L"100%"); };   // -1: never touched
        }
        take(L"Volume", L"Mute music", L"Mute music", {}, L"Silences the music and keeps its volume for later.");
        if (Fps()) {
            head(L"Fighting");
            take(L"Combat", L"Weapons", L"Weapons", {}, L"How loud your weapons are.");
            take(L"Combat", L"Hits", L"Hits", {}, L"How loud it is when a shot hits.");
            take(L"Combat", L"Pickups", L"Presents and boxes", {}, L"How loud it is when you take something.");
            take(L"Combat", L"Sample", L"Listen to", {}, L"Pick a weapon or a hit, then press Play It to hear it.");
            SetItem& play = take(L"Combat", L"Play sample", L"Play it");
            play.press = true;
        }
        head(L"Music");
        take(L"Soundtrack", L"Soundtrack", L"Soundtrack");
        take(L"Soundtrack", L"Shuffle music", L"Shuffle");
        take(L"Soundtrack", L"MIDI loudness", L"MIDI volume");
        take(L"Soundtrack", L"Preview track", L"Preview track");
        for (const auto& [row, label, word] : { std::tuple{ L"Stop preview", L"Stop preview", L"Stop" }, { L"Restart track", L"Restart track", L"Restart" } }) {
            SetItem& k = take(L"Soundtrack", row, label);
            k.press = true;
            k.row.value = [w = std::wstring(word)] { return w; };
        }
        SetItem& playing = take(L"Soundtrack", L"Playing", L"Playing now");
        playing.info = true;
        playing.row.value = [] { return audio::music::TrackTitle(); };
        };
        if (Fps()) {
#include "menu/front_settings_fps.inc"
            return v;
        }

        category(L"Play Style", L"The four choices, the same as before a level, and assists.");
        head(L"How you play");
        for (int w = 0; w < ch::kCount; ++w) {
            Names names;
            std::vector<std::wstring> about;
            for (int o = 0; o < ch::At(w).options; ++o) { names.push_back(ch::At(w).option[o].name); about.push_back(ch::At(w).option[o].about); }
            Row r = Choice(ch::At(w).label, names, [&c, w] { return ch::Get(c, w); }, [&c, w](int i) { ch::Set(c, w, i); }, L"Own");
            r.help = [&c, w, about] { const int i = ch::Get(c, w); return i < 0 ? std::wstring(L"Own: you changed a detail yourself. Choose one of these to set them all again.") : about[size_t(i)]; };
            put(std::move(r));
        }
        Row orig{ L"Set everything to original", [&c] { return std::wstring(ch::AllOriginal(c) ? L"It is" : L"Set"); }, [&c](int) { ch::SetAllOriginal(c); } };
        put(Help(std::move(orig), L"Sets the four choices and the assists as the game was released. Scores count for the leaderboards then. Graphics and the camera stay.")).press = true;
        head(L"Assists");
        take(L"Helpers", L"Gift finder (LB/Tab)", L"Present finder", { L"Off", L"Hidden", L"Nearest" });
        take(L"Helpers", L"Checkpoint travel", L"Checkpoint travel");
        take(L"Helpers", L"Pit rescue", L"Pit rescue", {}, L"Falling into a pit puts Santa back on the last safe ground, without losing a life.");
        take(L"Helpers", L"Infinite lives", L"Infinite lives");

        category(L"Moves", L"What Santa can do. The choices Controls and Moves set these for you; here you can change each one.");
        head(L"Movement", ch::kControls);
        SetItem& steer = take(L"Moves", L"Movement", L"Steering", { L"Tank", L"Sidestep", L"Full analog" });
        steer.row = HelpEach(std::move(steer.row), [pick = steer.row.pick] { return pick(); },
                             { L"Tank controls, as in the original game: left and right turn Santa, up makes him run.",
                               L"For mouse and keyboard: A and D step sideways. The mouse or the left and right arrow keys turn Santa.", L"Santa runs where the stick points, at any angle and speed." });
        part(steer, L"Modern");
        part(take(L"Moves", L"Speed", L"Running speed"), L"Modern");
        part(take(L"Helpers", L"Air control", L"Air control"), L"Modern");
        part(take(L"Helpers", L"Jump buffer", L"Early jump window", {}, L"A jump pressed this long before landing still happens."), L"Modern");
        part(take(L"Helpers", L"Ledge jump time", L"Late jump window", {}, L"How long after running off an edge Santa can still jump."), L"Modern");
        head(L"Elf moves", ch::kMoves);
        part(take(L"Moves", L"Dash (RB/Shift)", L"Dash", { L"Off", L"Short", L"Long" }), L"Elf");
        SetItem& hop = take(L"Moves", L"Dash style", L"Dash start", { L"Hop", L"Glide" });
        shownWhen(hop, [&c] { return c.santa_dash != 0; }); part(hop, L"Elf");
        SetItem& sack = take(L"Moves", L"Sack (X/F)", L"Sack attack");
        sack.row.names = { L"Off", L"Two swings", L"Three + spin" };
        sack.row.pick = [&c] { return SackNow(c); };
        sack.row.value = [&c, n = sack.row.names] { return n[size_t(SackNow(c))]; };
        part(sack, L"Elf");
        part(take(L"Behaviour", L"Bounce kills", L"Stomp attack"), L"Elf");
        head(L"Reindeer moves", ch::kMoves);
        part(take(L"Moves", L"Ledges", L"Ledge climbing", { L"Off", L"Basic", L"Full" }), L"Reindeer");
        part(take(L"Extra moves", L"Wall run", L"Wall run"), L"Reindeer");
        part(take(L"Extra moves", L"Wall jump + slide", L"Wall jump"), L"Reindeer");
        part(take(L"Extra moves", L"Belly slide (B/Ctrl)", L"Belly slide"), L"Reindeer");
        part(take(L"Extra moves", L"Bunny hop", L"Bunny hop", { L"Off", L"Keep speed", L"Gain speed" }), L"Reindeer");
        head(L"Extra moves");
        take(L"Extra moves", L"Ground pound (B/Ctrl)", L"Ground pound");
        take(L"Extra moves", L"Glide (hold jump)", L"Glide");
        take(L"Extra moves", L"Super bounce", L"Super bounce");
        take(L"Extra moves", L"Low gravity", L"Gravity", { L"Original", L"Moon", L"Floaty" });

        category(L"Creatures", L"How they behave and how strong they are. The choice Creatures sets these for you.");
        head(L"Behaviour", ch::kCreatures);
        put(HelpEach(Choice(L"When they see Santa", { L"Ignore", L"Chase", L"Hunt" }, [] { return HowTheyAct(); },
                            [&c](int i) { c.creature_where = i ? 1 : 0; c.creature_fight = i == 2 ? 2 : 1; }),
                     [] { return HowTheyAct(); },
                     { L"They walk their path, as in the original game.", L"The ones on foot come after you and strike once, after a warning.", L"They come after you, strike more often, and do not give up soon." }));
        const auto awake = [] { return HowTheyAct() != 0; };
        shownWhen(take(L"Behaviour", L"Sight", L"Sight range", { L"Near", L"Normal", L"Far" }), awake);
        shownWhen(take(L"Strength", L"Attackers at once", L"Attackers at once"), awake);
        shownWhen(take(L"Behaviour", L"Out of reach", L"When out of reach"), awake);
        shownWhen(take(L"Strength", L"Reactions", L"Reaction speed"), awake);
        shownWhen(take(L"Strength", L"Own attacks", L"Special attacks"), awake);
        shownWhen(take(L"Strength", L"Rush", L"Charge attacks"), awake);
        head(L"Strength");
        take(L"Strength", L"Creature speed", L"Movement speed");
        take(L"Strength", L"Toughness", L"Health", { L"Original", L"+1 hit", L"+2 hits" });

        category(L"Santa", L"How he looks and moves. This never changes how the game plays.");
        v.back().hero = true;
        head(L"Look");
        take(L"Look", L"Suit finish", L"Model", { L"Original", L"Rewrapped" });
        put(SuitRow(L"Suit"));
        g_setTaken.insert(L"Look/Suit colour");
        head(L"Animation");
        take(L"Look", L"Animations", L"Style");
        take(L"Look", L"Feet on the ground", L"Foot placement");
        head(L"Extra");
        take(L"Look", L"Present combo", L"Present streak effects");

        category(L"Graphics", L"How the levels and Santa look. It only changes the looks.");
        Row looks = Choice(L"Graphics", { L"Original", L"Rewrapped" }, [&c] { return ch::GetGraphics(c); }, [&c](int i) { ch::SetGraphics(c, i); }, L"Own");
        looks.help = [&c] { return std::wstring(L"Sets scenery, Santa's model and his animations together. It only changes the looks."); };
        put(std::move(looks)).cards = true;
        const auto lit = [&c] { return c.world_enabled == 2; };
        head(L"Rewrapped scenery");
        shownWhen(put(HelpEach(Choice(L"Time of day", { L"Night", L"Day" }, [&c] { return c.santa_sky ? 1 : 0; }, [&c](int i) { c.santa_sky = i == 1; }), [&c] { return c.santa_sky ? 1 : 0; },
                               { L"Santa's levels at night, as in the original game.", L"Santa's levels on a clear winter day. The Long Way Home keeps its own light." })), lit);
        rossoLight();
        shownWhen(v.back().items.back(), lit);
        const wchar_t* scenery = L"Visuals & World";
        shownWhen(take(scenery, L"Mist below", L"Mist"), lit);
        shownWhen(take(scenery, L"Far props", L"Distant props", { L"Show", L"Hide" }), lit);
        shownWhen(take(scenery, L"Dark corners", L"Dark areas", { L"Original", L"Lighter", L"Lightest" }), lit);

        category(L"Camera", L"First or Third Person, who turns the camera, and where it stands.");
        head(L"View");
        take(L"Camera", L"View", L"View", { L"Third Person", L"First Person" });
        take(L"Camera", L"Camera control", L"Third Person camera");
        take(L"Camera", L"Return behind Santa", L"Return behind Santa");
        head(L"Position");
        take(L"Camera", L"Field of view", L"Field of view");
        take(L"Camera", L"Distance", L"Distance");
        take(L"Camera", L"Height", L"Height");
        part(take(L"Camera", L"Smooth follow", L"Camera smoothing"), L"Modern");

        category(L"Controls", L"Mouse, controller, and what every button does.");
        head(L"Mouse and keyboard");
        take(L"Controls", L"Mouse speed", L"Mouse sensitivity");
        take(L"Controls", L"Restart key", L"Quick restart key");
        head(L"Controller");
        take(L"Controls", L"Camera stick speed", L"Right stick sensitivity");
        take(L"Controls", L"Move deadzone", L"Left stick dead zone");
        take(L"Controls", L"Camera deadzone", L"Right stick dead zone");
        take(L"Controls", L"Vibration", L"Vibration");
        Row pad{ L"Input device", [] { return opt::Words(0x3B + opt::Get(0xBC), L"All"); }, [](int dir) { for (int i = 0; i < (dir < 0 ? 3 : 1); ++i) opt::Send(opt::kPad); } };
        pad.visible = opt::Here;
        put(Help(std::move(pad), L"Which of keyboard, mouse and controller the game listens to. Takes effect when you leave Settings."));
        head(L"Camera direction");
        take(L"Controls", L"Invert camera X", L"Invert horizontal");
        take(L"Controls", L"Invert camera Y", L"Invert vertical");
        head(L"Button list");
        info(L"Turn the camera", L"Mouse  /  right stick", L"With the Free camera, First Person or Modern controls.");
        info(L"Camera behind Santa", L"Middle mouse  /  R3", L"With the Free camera or Modern controls.");
        info(L"Jump / double jump", L"Space  /  A", L"Always there.");
        info(L"Dash / hold to sprint", L"Shift  /  RB", L"With Elf or Reindeer moves.");
        info(L"Sack attack", L"F  /  X", L"With Elf or Reindeer moves.");
        info(L"Belly slide", L"Ctrl  /  B", L"With Reindeer moves, while running.");
        info(L"Present finder", L"Tab  /  LB", L"With Present Finder, under Play Style.");
        info(L"Checkpoint travel", L"E  /  Y", L"With Checkpoint Travel, under Play Style.");

        display();
        sound();
        return v;
    }();
    return all;
}

void FillSettings(fr::View& p) {
    using R = fr::View::Row;
    auto& cats = SetCategories();
    g_setCat = std::clamp(g_setCat, 0, int(cats.size()) - 1);
    SetCategory& k = cats[size_t(g_setCat)];
    const SetItem* on = p.focus >= fr::kRow0 && p.focus - fr::kRow0 < int(g_setShown.size()) ? g_setShown[size_t(p.focus - fr::kRow0)] : nullptr;
    p.title = "Settings";
    p.cat = g_setCat;
    p.heroBeside = k.hero;
    p.beside = k.beside;
    p.besideName = p.beside == fr::kWeaponBeside ? shooter::math::Def(shooter::math::Gun(previewWeapon)).name : "";
    p.inLevel = game::InLevel();
    p.who = Cfg().plusSuit ? rendering::portraits::kSantaPlus : rendering::portraits::kSantaHD;
    p.cats.clear();
    for (const auto& c : cats) p.cats.push_back(Utf8(c.name));
    p.rows.clear();
    g_setShown.clear();
    for (SetItem& it : k.items) {
        const Row& r = it.row;
        if (r.visible && !r.visible()) continue;
        if (r.header && !g_setShown.empty() && g_setShown.back()->row.header) { g_setShown.pop_back(); p.rows.pop_back(); }   // a section with nothing in it
        R d;
        d.label = Utf8(Titled(LabelOf(r)));
        d.value = r.value ? Utf8(r.pick ? Titled(r.value()) : r.value()) : "";
        for (const auto& n : r.names) d.names.push_back(Utf8(Titled(n)));
        d.now = r.pick ? r.pick() : -1;
        if (r.header) {
            d.kind = R::Head;
            if (it.choice >= 0) { const int o = ChoiceNow(it.choice); d.value = o < 0 ? "Own" : Utf8(ChoiceAt(it.choice).option[o].name); }
        } else if (it.info) d.kind = R::Info;
        else if (it.cards) d.kind = R::Cards;
        else if (it.press || r.action || r.open) d.kind = R::Press;
        else if (r.sliderValue || r.readRail) {
            d.kind = R::Rail;
            float now = r.readRail ? r.readRail() : *r.sliderValue;
            if (now < 0.f && r.range.low >= 0.f) now = r.resetValue;
            d.at = r.range.Fraction(now);
            d.normal = r.range.Fraction(r.resetValue);
        } else if (d.now >= 0 && d.names.size() == 2 && r.names[0] == L"Off" && r.names[1] == L"On") d.kind = R::Switch;
        else d.kind = d.names.size() >= 2 && d.names.size() <= 4 ? R::Pills : R::Step;
        if (r.label == L"Suit" && d.names.size() == size_t(anim::skin::kSuitColours)) {
            d.kind = R::Swatches;
            for (const int i : anim::skin::kSuitOrder) { const uint8_t* q = anim::skin::SuitColourOf(i).rgb; const auto lit = [](int v) { return unsigned(std::min(255, v * 5 / 4)); }; d.colours.push_back(i == anim::skin::kRainbow ? 0u : lit(q[0]) << 16 | lit(q[1]) << 8 | lit(q[2])); }
        }
        p.rows.push_back(std::move(d));
        g_setShown.push_back(&it);
    }
    // What had the focus keeps it, though rows above it came or went.
    if (on) {
        int at = -1;
        for (int i = 0; i < int(g_setShown.size()); ++i) if (g_setShown[size_t(i)] == on) at = i;
        p.focus = at >= 0 ? fr::kRow0 + at : fr::kRow0 + std::max(0, fr::FirstRow(p));
    } else if (p.focus >= fr::kRow0) p.focus = fr::kRow0 + std::max(0, fr::FirstRow(p));
    p.top = std::clamp(p.top, 0, fr::LastTop(p));

    p.boxTag.clear();
    p.more.clear();
    int set = -1, chapter = 0, level = 0;
    if (!LevelHere(set, chapter, level)) set = game::InLevel() ? kClassic : -1;
    FillBoard(p, set);
    if (displayUntil > 0) {
        p.boxTitle = "Keep the new picture?";
        p.box = "It goes back to how it was in " + std::to_string(int(std::max(0., displayUntil - Now()) + 0.5)) + " seconds. To keep it, choose \"Keep These Settings\" in the list.";
        return;
    }
    if (p.focus >= fr::kRow0 && p.focus - fr::kRow0 < int(g_setShown.size())) {
        const SetItem& it = *g_setShown[size_t(p.focus - fr::kRow0)];
        p.boxTitle = Utf8(Titled(LabelOf(it.row)));
        if (it.cards) p.boxTitle = Utf8(it.row.value());
        p.box = it.row.help ? Utf8(it.row.help()) : "";
        if (it.part) p.boxTag = "part of " + Utf8(it.part);
    } else {
        const auto& looked = p.focus >= fr::kCat0 && p.focus < fr::kCat0 + int(cats.size()) ? cats[size_t(p.focus - fr::kCat0)] : k;
        p.boxTitle = Utf8(looked.name);
        p.box = Utf8(looked.about);
    }
}

// After any change: what follows from it, as the pages of the old window did.
void SettingChanged(const SetItem& it, bool sound) {
    NormalizeMasters(Cfg());
    if (it.row.display) { g_displayDirty = true; g_displayChangedAt = Now(); }
    audio::AudioMixer::Instance().Apply(Cfg());
    if (sound) PlayMenuSound(3);
}
SetItem* SettingAt(int focus) { return focus >= fr::kRow0 && focus - fr::kRow0 < int(g_setShown.size()) ? g_setShown[size_t(focus - fr::kRow0)] : nullptr; }
// part: the option clicked on, or half of a value (0 back, 1 on); -1: the keys, dir.
void ChangeSetting(int focus, int dir, int part) {
    using R = fr::View::Row;
    SetItem* it = SettingAt(focus);
    if (!it) return;
    const auto kind = g_view3.rows[size_t(focus - fr::kRow0)].kind;
    if (kind == R::Head || kind == R::Info) return;
    Row& r = it->row;
    if (r.display) { if (!displayUntil) oldDisplay = Cfg(); displayUntil = Now() + 15.; }
    if ((kind == R::Pills || kind == R::Swatches || kind == R::Cards) && part >= 0) { for (size_t n = 0; n < r.names.size() && r.pick() != part; ++n) r.step(1); }
    else if (r.open) r.open();
    else r.step(kind == R::Step && part >= 0 ? (part ? 1 : -1) : dir);
    SettingChanged(*it, true);
    if (kind != R::Rail) Log("%s -> %s", Narrow(LabelOf(r)).c_str(), Narrow(r.value ? r.value() : L"").c_str());
    if (g_front) FillFront();
}
void SlideSetting(int focus, float along, bool back) {   // the mouse on a slider; back: a double click
    SetItem* it = SettingAt(focus);
    if (!it || !(it->row.sliderValue || it->row.readRail)) return;
    Row& r = it->row;
    const float value = back ? r.resetValue : r.range.At(along), now = r.readRail ? r.readRail() : *r.sliderValue;
    if (now == value) return;
    if (r.writeRail) r.writeRail(value); else *r.sliderValue = value;
    SettingChanged(*it, false);
    FillFront();
}
void ChooseCategory(int i, bool rows) {
    const int n = int(SetCategories().size());
    i = Wrap(i, n);
    if (i != g_setCat) { audio::music::EndPreview(); g_setCat = i; g_view3.top = 0; g_setShown.clear(); }
    g_view3.focus = fr::kCat0 + i;
    FillFront();
    if (rows && fr::FirstRow(g_view3) >= 0) { g_view3.focus = fr::kRow0 + fr::FirstRow(g_view3); FillFront(); }
}
void LeaveSettings() {
    audio::music::EndPreview();
    if (displayUntil) { UndoDisplay(); ApplyDisplayNow(); }
    if (opt::Changed()) opt::g_apply = true;   // at the desktop's next update (AfterDesk)
}
bool g_setPause = false, g_setMouse = false;   // opened over a paused level; the pointer was used last
bool OpenSettings(int category = -1) {
    if (g_front && g_front != fr::kPause) return true;
    if (!g_available || g_open || !game::Desk()) return false;
    g_setPause = game::InLevel();
    SetGameMenusEnabled(false);
    g_frontAt = Now();
    if (!Fps()) PresetsBegin();
    OneMixer();
    rendering::portraits::Warm();
    opt::Load();
    if (category >= 0) g_setCat = category;
    g_setShown.clear();
    g_view3.top = 0;
    g_view3.peek = false;
    wheel = 0;
    ShowFront(fr::kSettings, fr::kCat0 + g_setCat);
    Log("Settings opened (%s)", g_setPause ? "over a level" : "main menu");
    return true;
}
int SetControls() { return Fps() ? 5 : 6; }   // the Controls category
// The keys and the pointer in Settings; at: the pointer on the page. True: the frame is done.
bool SettingsFrame(float px, float py, int over, int part, bool click, bool held, bool back, int turn) {
    static int drag = -1;
    static bool bar = false;
    static float grab = 0;
    static int last = -1;
    static double lastAt = -1;
    fr::View& v = g_view3;
    if (!held) { drag = -1; bar = false; }
    const int room = fr::LastTop(v);
    if (room > 0) {
        const fr::Box b = fr::kScrollBar;
        const float thumb = std::max(40.f, b.h * (1.f - float(room) / float(v.rows.size()))), at = b.y + (b.h - thumb) * float(v.top) / float(room);
        if (click && px >= b.x - 10.f && px < b.x + b.w + 14.f && py >= b.y && py < b.y + b.h) { bar = true; grab = py >= at && py < at + thumb ? py - at : thumb * 0.5f; }
        if (bar) { v.top = std::clamp(int(std::lround((py - grab - b.y) / (b.h - thumb) * float(room))), 0, room); return true; }
    }
    if (const int notches = wheel.exchange(0); notches && room > 0) {
        v.top = std::clamp(v.top - 2 * notches, 0, room);
        int p = -1;
        if (const int now = fr::At(v, px, py, p); now >= fr::kRow0) { v.part = p; FrontFocus(now, false); }
        return true;
    }
    if (click && over >= fr::kRow0 && part == 0 && v.rows[size_t(over - fr::kRow0)].kind == fr::View::Row::Rail) {
        const bool twice = last == over && Now() - lastAt < GetDoubleClickTime() * 0.001;
        last = over;
        lastAt = twice ? -1 : Now();
        PlayMenuSound(3);
        if (twice) { SlideSetting(over, 0.f, true); return true; }
        drag = over;
    }
    if (drag >= 0) {
        if (fr::RowBox(v, drag - fr::kRow0).w > 0.f) { const fr::Box r = fr::RailBox(v, drag - fr::kRow0); SlideSetting(drag, (px - r.x) / r.w, false); }
        return true;
    }
    if (click && over >= fr::kCat0 && over < fr::kCat0 + int(v.cats.size())) { PlayMenuSound(0); ChooseCategory(over - fr::kCat0, false); return true; }
    if (click && over >= fr::kRow0) {
        const auto kind = v.rows[size_t(over - fr::kRow0)].kind;
        if (kind != fr::View::Row::Rail && ((kind != fr::View::Row::Swatches && kind != fr::View::Row::Cards) || part >= 0)) ChangeSetting(over, 1, part);   // a slider only by its own line
        return true;
    }
    if (back && v.focus >= fr::kRow0 && !g_setMouse) { PlayMenuSound(0); FrontFocus(fr::kCat0 + g_setCat, false); return true; }   // first back to the categories
    if (turn) { PlayMenuSound(3); ChooseCategory(g_setCat + turn, v.focus >= fr::kRow0); return true; }
    return false;
}
// Developer check: every row the old pages have must be somewhere here, or be left out on purpose.
void CheckSettings() {
    const std::vector<std::wstring> out = { L"Play", L"Mod Options", L"Game mode", L"Play Blizzard", L"Keys", L"More keys", L"Weapon keys", L"Key settings", L"Co-op", L"Co-op style", L"Together", L"Preview", L"Sound",
        L"Behaviour/Fighting", L"Behaviour/Where", L"Strength/Knockback", L"Strength/Damage", L"Helpers/Race your best run", L"Display/World look", L"On-screen info/Lock-on cues", L"Visuals & World/World look",
        L"Visuals & World/Effects", L"Visuals & World/Hit effects", L"Visuals & World/Shot trails", L"Visuals & World/Bullet holes", L"Visuals & World/Walls & items", L"Display/Keep changes",
        L"Visuals & World/Whole sky", L"Visuals & World/Mist tone", L"Visuals & World/Mist surface", L"Visuals & World/Valley floor", L"Visuals & World/Solid undersides", L"Visuals & World/Floating props", L"On-screen info/Chapter colours" };   // the last ones: always on (choices::KeepFixes)
    const auto& taken = g_setTaken;
    const std::vector<std::wstring> own = { L"Scenery/World look", L"Scenery/Whole sky", L"Scenery/Mist tone", L"Scenery/Solid undersides", L"Scenery/Mist surface", L"Scenery/Valley floor", L"Scenery/Floating props",   // always as they should be
                                            L"General/Original options", L"General/Startup menu", L"Combat/Creatures", L"Combat/Creatures fight", L"Combat/Extra creatures", L"Volume/Mute music" };
    int rows = 0;
    for (const auto& k : SetCategories()) for (const auto& i : k.items) rows += !i.row.header;
    for (const Page& p : Pages()) for (const Row& r : p.rows) {
        if (r.header) continue;
        const std::wstring at = std::wstring(p.name) + L"/" + r.label;
        if (std::find(out.begin(), out.end(), p.name) != out.end() || std::find(out.begin(), out.end(), at) != out.end() || (Fps() && std::find(own.begin(), own.end(), at) != own.end())) continue;
        bool found = false;
        for (const auto& k : SetCategories()) for (const auto& i : k.items) found = found || (r.help && i.row.pick && r.pick && i.row.sliderValue == r.sliderValue && i.row.help && i.row.help() == r.help() && i.row.pick() == r.pick()) || (r.sliderValue && i.row.sliderValue == r.sliderValue);
        if (!found && !taken.count(at)) Log("Settings: not surely here: %s", Narrow(at).c_str());
    }
    Log("Settings: %s", (std::to_string(SetCategories().size()) + " categories, " + std::to_string(rows) + " rows").c_str());
}
