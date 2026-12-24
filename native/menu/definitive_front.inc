// The Definitive edition's Settings in the full frame (definitive_front.hpp), included in native_menu.cpp: seven sections made of the rows
// definitive_pages.inc has, each in one place, and their keys, pad and mouse. The overlay draws what g_book says.
namespace bo = book;

namespace gopt {   // the game's own options window (desktop + 0x2CC), used without showing it: read, step, apply. For what only it has.
constexpr uint32_t kVtbl = 0x292884, kShow = 0x49CE0, kCommand = 0x4A120, kWin = 0x2CC;
enum { kApply = 0x12, kSizeDown = 0x17, kSizeUp = 0x18, kPad = 0x1B, kShadowDown = 0x1E, kShadowUp = 0x1F, kLanguage = 0x21 };
bool g_loaded = false, g_apply = false;
bool g_shot = false;   // the developer's picture, where there is no game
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
    g_bookQuiet = true;
    __try { Fn<bool(__fastcall*)(void*, void*, int, int, int)>(kCommand)(w, nullptr, 0, cmd, 0); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_bookQuiet = false;
}
uint32_t Get(uint32_t at) {
    if (g_shot) return at == 0xA8 ? 1920 : at == 0xAC ? 1080 : at == 0xB8 ? 2 : 0;
    uint32_t v = 0;
    if (uint8_t* w = Win()) game::ReadU32(w + at, v);
    return v;
}
bool Here() { return g_loaded && !game::InLevel(); }   // the game changes these in its main menu only (the language anywhere)
uint32_t Language() { return Get(0xC0) & 0xFF; }
bool Changed() { return g_loaded && Win() && (Get(0xA8) != Get(0x7C) || Get(0xAC) != Get(0x80) || Get(0xB8) != Get(0x8C) || Get(0xBC) != Get(0x90) || Language() != (Get(0x94) & 0xFF)); }
std::wstring Words(uint32_t id, const wchar_t* otherwise) { const std::wstring* s = g_loaded && !g_shot ? GameString(id) : nullptr; return s && !s->empty() ? *s : std::wstring(otherwise); }
void NextLanguage(int dir) {   // it only goes on: once round but one is one back
    const uint32_t from = Language();
    Send(kLanguage);
    if (dir > 0) return;
    uint32_t now = Language();
    int round = 1;
    for (; now != from && round < 20; ++round) { Send(kLanguage); now = Language(); }
    for (int i = 0; i < round - 1; ++i) Send(kLanguage);
}
} // namespace gopt

struct BookItem {
    Row row;
    std::wstring keys;                 // the button and the key that do it, beside its name in the box of words
    bool info = false, press = false, dots = false;
};
struct BookSection { const wchar_t* name; const wchar_t* about; std::vector<BookItem> items; int page = bo::kList; };
bo::View g_book;                       // what the overlay draws
std::vector<BookItem*> g_bookShown;
std::set<std::wstring> g_bookTaken;    // the old pages' rows that have their place here
int g_bookCat = 0;                     // the section
bool g_bookPause = false, g_bookMouse = false, g_bookHold = false;   // over a paused level; the pointer was used last; the key that closed it is still down
double g_bookAt = 0, g_bookLive = 0;
enum { kSecGameplay, kSecCharacters, kSecGraphics, kSecCamera, kSecControls, kSecDisplay, kSecSound };

// The line below says it for all of them: the words "no leaderboard scores" go from every description.
std::wstring WithoutScores(std::wstring s) {
    for (const wchar_t* w : { L" No leaderboard scores.", L" The only one that counts for the leaderboards.", L": no leaderboard scores" })
        for (size_t at; (at = s.find(w)) != std::wstring::npos;) s.erase(at, wcslen(w));
    return s;
}
// What keeps the scores off the leaderboards now, by the names the settings have.
std::vector<std::wstring> NoScoreReasons(const core::ModConfig& c) {
    std::vector<std::wstring> v;
    if (gameplay::coop::Active()) v.push_back(L"Co-op");
    if (std::fabs(c.santa_speed - 1.f) > 0.01f) v.push_back(L"Speed");
    if (c.free_move || c.key_strafe) v.push_back(L"Movement");
    if (c.santa_dash) v.push_back(L"Dash");
    if (c.santa_sack) v.push_back(L"Attack");
    if (c.stomp_kills) v.push_back(L"Bounce");
    if (c.gift_finder) v.push_back(L"Finder");
    if (c.checkpoint_travel) v.push_back(L"Checkpoint Travel");
    return v;
}
std::wstring BoardWords(const core::ModConfig& c, bool& counts) {
    counts = core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible;
    const auto why = NoScoreReasons(c);
    if (counts && why.empty()) {
        if (!core::score_guard::Tainted()) return L"Counts for the leaderboards";
        counts = false;
        return L"Leaderboards count after a new start of the game";
    }
    counts = false;
    if (why.empty()) return L"No leaderboard scores";
    if (why.size() == 1) return L"No leaderboard scores: " + why[0] + (why[0] == L"Speed" || why[0] == L"Movement" ? L" is changed" : L" is on");
    std::wstring s = L"No leaderboard scores: ";
    for (size_t i = 0; i < why.size() && i < 3; ++i) s += (i ? L", " : L"") + why[i];
    return why.size() > 3 ? s + L"\u2026" : s;
}
bool AllDefault(const core::ModConfig& c) { return NoScoreReasons(c).empty() && !c.collectibles; }
void SetAllDefault(core::ModConfig& c) {   // how the games play; the camera and all that is only seen or heard stays
    c.santa_speed = 1.f;
    c.free_move = c.key_strafe = c.stomp_kills = c.gift_finder = c.checkpoint_travel = false;
    c.santa_dash = c.santa_sack = c.collectibles = 0;
}
// Which of the player's old games are here. Each one brings its own things, and what is not there is not shown.
bool HasRosso() { return gameplay::heroes::Here(gameplay::heroes::kRosso); }
bool HasClassicLooks() { return gameplay::looks::Here(false) || HasRosso(); }   // Graphics: Classic
int HeroShown() { return HasRosso() ? std::clamp(Cfg().hero, 0, 2) : 1; }       // Characters: 0 both, each in his own levels
// The colours of his suit in the menus' order; 0: the rainbow. A little lighter than the cloth: they are small.
std::vector<unsigned> SuitDots() {
    std::vector<unsigned> out;
    for (const int i : anim::skin::kSuitOrder) {
        const uint8_t* q = anim::skin::SuitColourOf(i).rgb;
        const auto lit = [](int v) { return unsigned(std::min(255, v * 5 / 4)); };
        out.push_back(i == anim::skin::kRainbow ? 0u : lit(q[0]) << 16 | lit(q[1]) << 8 | lit(q[2]));
    }
    return out;
}

std::vector<BookSection>& BookSections() {
    static std::vector<BookSection> all = [] {
        auto& c = Cfg();
        std::vector<BookSection> v;
        const auto section = [&](const wchar_t* name, const wchar_t* about, int page = bo::kList) { v.push_back({ name, about, {}, page }); };
        const auto put = [&](Row r) -> BookItem& { v.back().items.push_back({}); v.back().items.back().row = std::move(r); return v.back().items.back(); };
        const auto head = [&](const wchar_t* text) -> BookItem& { return put(Header(text)); };
        // One of the rows there are, by another name if one is given.
        const auto take = [&](const wchar_t* page, const wchar_t* row, const wchar_t* label = nullptr, const wchar_t* help = nullptr) -> BookItem& {
            for (const Page& p : Pages()) if (!wcscmp(p.name, page)) for (const Row& r : p.rows) if (r.label == row && !r.header) {
                g_bookTaken.insert(std::wstring(page) + L"/" + row);
                Row k = r;
                if (label) k.label = label;
                k.dynLabel = nullptr;
                if (help) k = Help(std::move(k), help);
                if (r.full) k.value = [full = r.full, skip = r.label.size()] { const std::wstring s = full(); return s.size() > skip + 2 ? s.substr(skip + 2) : s; };   // the number without its name
                return put(std::move(k));
            }
            Log("Settings: there is no row %s", Narrow(std::wstring(page) + L" / " + row).c_str());
            g_bookTaken.insert(L"?");   // (the tests look for it)
            return put(Header(row));
        };
        const auto when = [](BookItem& i, std::function<bool()> f) { i.row.visible = [f, was = i.row.visible] { return f() && (!was || was()); }; };
        const auto info = [&](const wchar_t* label, const wchar_t* value, const wchar_t* help) { put(Help(Row{ label, [s = std::wstring(value)] { return s; }, [](int) {} }, help)).info = true; };
        const auto press = [&](const wchar_t* label, std::function<std::wstring()> word, std::function<void()> go, const wchar_t* help) -> BookItem& {
            BookItem& k = put(Help(Row{ label, std::move(word), [go](int) { go(); } }, help));
            k.press = true;
            return k;
        };
        const auto word = [](const wchar_t* w) { return [s = std::wstring(w)] { return s; }; };

        section(L"Gameplay", L"How the games play: the speed, the moves, and what lies along the way.");
        head(L"Moves");
        take(L"General", L"Speed");
        take(L"Moves", L"Movement");
        take(L"Moves", L"Dash (RB/Shift)", L"Dash").keys = L"RB / Shift";
        BookItem& hop = take(L"Moves", L"Dash Style");
        when(hop, [&c] { return c.santa_dash != 0; });
        take(L"Moves", L"Attack (X/F)", L"Attack").keys = L"X / F";
        take(L"Moves", L"Bounce on Creatures");
        head(L"Along the Way");
        take(L"Moves", L"Finder (LB/Tab)", L"Finder").keys = L"LB / Tab";
        take(L"Moves", L"Travel (Y/E)", L"Checkpoint Travel").keys = L"Y / E";
        when(take(L"General", L"Collectibles"), HasRosso);
        press(L"Reset Gameplay", word(L"Reset"), [&c] { SetAllDefault(c); },
              L"The speed, the moves and what lies along the way as the games came, so that every score counts. Everything else stays.");
        {   // playing together has its own screen; over a level this is the way to it
            const auto together = [] { return gameplay::coop::Active() || gameplay::coop::SessionState() != 0; };
            when(head(L"Playing Together"), together);
            when(press(L"Co-op", word(L"Open"), [] { OpenTogether(); }, L"Your friend, going to where they are, and how you play together."), together);
        }

        section(L"Characters", L"Who you play as, and how Santa and Rosso look and move.", bo::kHeroPage);
        const auto santa = [] { return HeroShown() != 2; };
        when(head(L"Santa"), santa);
        BookItem& suit = take(L"Characters", L"Suit Colour");
        suit.dots = true;
        when(suit, santa);
        suit.row = Needs(HelpEach(std::move(suit.row), [pick = suit.row.pick] { return pick(); },
                                  { L"Red, as he has always worn it. Looks only: he plays exactly the same.", L"Green, for a change. Looks only: he plays exactly the same.",
                                    L"Blue, like the winter sky. Looks only: he plays exactly the same.", L"Gold, for the holidays. Looks only: he plays exactly the same.",
                                    L"Purple, like a winter evening. Looks only: he plays exactly the same.", L"Pink, like sugar icing. Looks only: he plays exactly the same.",
                                    L"White, like fresh snow. Looks only: he plays exactly the same.", L"Black, like the soot in a chimney. Looks only: he plays exactly the same.",
                                    L"Every colour, slowly one after the other. Looks only: he plays exactly the same." }), [&c] { return c.santa_look != 0; }, L"For the HD and Deluxe Santa.");
        when(take(L"Characters", L"Animations"), [] { return HeroShown() == 1; });
        when(take(L"Characters", L"Natural Footing"), santa);
        when(head(L"Rosso"), [] { return HeroShown() != 1; });
        v.back().items.back().row.dynLabel = [] { return std::wstring(HeroShown() ? L"Rosso" : L"Both"); };
        when(take(L"Characters", L"Animations"), [] { return HeroShown() != 1; });

        section(L"Graphics", L"How the levels look. The heroes' own versions are under Characters.", bo::kCardPage);
        head(L"Time of Day");
        take(L"World", L"Santa's Levels").row.dynLabel = [] { return std::wstring(HasRosso() ? L"Santa's Levels" : L"Levels"); };
        when(take(L"World", L"Rosso's Levels"), HasRosso);
        const auto deluxe = [&c] { return c.world_enabled != 0; };
        when(head(L"Deluxe Scenery"), deluxe);
        for (const wchar_t* r : { L"Valley Mist", L"Mist Colour", L"Drifting Mist", L"Snowy Valley", L"Full Sky", L"Grounded Scenery", L"Solid Platforms", L"Distant Scenery", L"Corner Light" }) when(take(L"World", r), deluxe);

        section(L"Camera", L"How you see the hero, and how the camera follows.");
        const auto behind = [&c] { return !c.first_person; };
        head(L"View");
        take(L"Camera & Controls", L"Camera");
        when(take(L"Camera & Controls", L"Distance"), behind);
        when(take(L"Camera & Controls", L"Smooth"), behind);
        when(take(L"Camera & Controls", L"Return"), [&c, behind] { return behind() && (c.camera_free || c.free_move); });   // (Analog turns the Classic one sideways)
        take(L"Camera & Controls", L"Field of View", nullptr, L"How wide the camera sees. A higher number shows more at the sides.");

        section(L"Controls", L"The mouse, the controller, and what every button does.");
        head(L"Mouse and Keyboard");
        take(L"Camera & Controls", L"Mouse Speed", L"Mouse Sensitivity");   // v126: the names Rewrapped and Blizzard have
        take(L"Camera & Controls", L"Restart Key", L"Quick Restart Key");
        head(L"Controller");
        take(L"Camera & Controls", L"Camera Stick Speed", L"Right Stick Sensitivity");
        take(L"Camera & Controls", L"Move Deadzone", L"Left Stick Dead Zone", L"How far the left stick moves before the hero does. Higher if he walks on his own.");
        take(L"Camera & Controls", L"Camera Deadzone", L"Right Stick Dead Zone", L"How far the right stick moves before the camera does. Higher if it turns on its own.");
        take(L"Camera & Controls", L"Vibration", nullptr, L"How strongly the controller shakes.");
        Row pad{ L"Input Device", [] { return gopt::Words(0x3B + gopt::Get(0xBC), L"All"); }, [](int dir) { for (int i = 0; i < (dir < 0 ? 3 : 1); ++i) gopt::Send(gopt::kPad); } };
        pad.visible = gopt::Here;
        put(Help(std::move(pad), L"Which of keyboard, mouse and controller the game listens to. Changes when you leave Settings."));
        head(L"Camera Direction");
        take(L"Camera & Controls", L"Invert Left / Right", L"Invert Horizontal");
        take(L"Camera & Controls", L"Invert Up / Down", L"Invert Vertical");
        head(L"All Buttons");
        info(L"Run and Turn", L"Arrows or W A S D  /  Left Stick", L"With Movement on Sidestep, A and D step sideways.");
        info(L"Jump, Double Jump", L"Space  /  A", L"Press it again in the air for the second jump.");
        info(L"Turn the Camera", L"Mouse  /  Right Stick", L"With the Free or First Person camera, or with Analog movement.");
        info(L"Camera Behind the Hero", L"Middle Mouse  /  R3", L"Puts the camera back behind the hero.");
        info(L"Dash", L"Shift  /  RB", L"When Dash is on, under Gameplay.");
        info(L"Attack", L"F  /  X", L"When Attack is on, under Gameplay.");
        info(L"Finder", L"Tab  /  LB", L"When Finder is on, under Gameplay.");
        info(L"Checkpoint Travel", L"E  /  Y", L"On a checkpoint you have reached, when Checkpoint Travel is on, under Gameplay.");
        info(L"Pause", L"Esc  /  Start", L"Settings can be changed there too.");

        section(L"Display", L"The screen, the frame rate and the picture's quality.");
        head(L"Screen");
        take(L"Display", L"Screen Mode", L"Window Mode");
        Row size{ L"Resolution", [] { return std::to_wstring(gopt::Get(0xA8)) + L" x " + std::to_wstring(gopt::Get(0xAC)); }, [](int dir) { gopt::Send(dir > 0 ? gopt::kSizeUp : gopt::kSizeDown); } };
        // Borderless has the screen's own size, and a window may have one of its own, below.
        size.visible = [&c] { return gopt::Here() && c.window_mode != core::WindowMode::Borderless && !(c.window_mode == core::WindowMode::Windowed && c.width > 0); };
        put(Help(std::move(size), L"The picture's size on a full screen. Changes the next time the game starts."));
        take(L"Display", L"Window Size");
        take(L"Display", L"Monitor");
        take(L"Display", L"Vertical Sync", nullptr, L"Waits for the screen: no torn picture, but the buttons answer a little later.");
        head(L"Quality");
        Row shadows{ L"Shadows", {}, [](int dir) {
            const uint32_t i = gopt::Get(0xB8);
            if (dir > 0 && i >= 2) { gopt::Send(gopt::kShadowDown); gopt::Send(gopt::kShadowDown); } else gopt::Send(dir > 0 ? gopt::kShadowUp : gopt::kShadowDown);
        } };
        shadows.names = { L"Low", L"Good", L"Best" };
        shadows.pick = [] { return int(std::min<uint32_t>(2, gopt::Get(0xB8))); };
        shadows.value = [n = shadows.names] { return n[std::min<uint32_t>(2, gopt::Get(0xB8))]; };
        shadows.visible = gopt::Here;
        put(Help(std::move(shadows), L"How fine the shadows of the heroes and the creatures are. Changes when you leave Settings."));
        take(L"Display", L"Texture Sharpness", L"Texture Filtering", L"Sharper ground and walls further away.").row.names[0] = L"Default";
        head(L"Frame Rate");
        take(L"Display", L"Frame Rate Limit");
        head(L"On-Screen Info");
        take(L"Display", L"Left to Find");
        take(L"Display", L"Level Timer");
        take(L"Display", L"Show Frame Rate", L"FPS Counter", L"Frames per second, in a corner of the screen.");
        take(L"Display", L"Frame Time Graph");
        when(take(L"Display", L"Corner", L"Display Position", L"Which corner of the screen these stand in."), [&c] { return c.show_fps_counter || c.show_frametime_graph || c.practice_mode || c.present_tracker; });
        when(head(L"Language"), [] { return gopt::g_loaded; });
        Row language{ L"Language", [] { return gopt::Words(0x80 + gopt::Language(), L"English"); }, [](int dir) { gopt::NextLanguage(dir); } };
        language.visible = [] { return gopt::g_loaded; };
        put(Help(std::move(language), L"The game's own texts. What this edition adds is in English. Changes when you leave Settings."));

        section(L"Sound", L"How loud everything is, whose sound effects you hear, and which music plays.");
        head(L"Volume");
        const wchar_t* rail = L"Left and right for small steps, or drag it. A double click sets it back to full.";
        for (const auto& [row, label] : { std::pair{ L"Music", L"Music" }, { L"Effects", L"Effects" }, { L"Ambience", L"Ambience" }, { L"Voices", L"Voices" }, { L"Menu", L"Menu Sounds" } }) {
            BookItem& k = take(L"Sound", row, label, rail);
            k.row.value = [was = k.row.value] { const std::wstring s = was(); return s.empty() || s[0] != L'-' ? s : std::wstring(L"100%"); };   // -1: never touched
        }
        head(L"Music and Effects").row.dynLabel = [] { return std::wstring(HasRosso() || CastHere(0) ? L"Music and Effects" : L"Music"); };
        {
            BookItem& k = take(L"Sound", L"Soundtrack");
            k.row.help = [was = k.row.help] { const std::wstring s = was(); return HasRosso() || s.rfind(L"Each game with its own music", 0) ? s : std::wstring(L"The game's own music."); };
        }
        take(L"Sound", L"Shuffle Music", L"Shuffle", L"Your own songs in another order every time.");
        take(L"Sound", L"Sound Effects");
        return v;
    }();
    return all;
}
// Every row of the old pages must have its place here, or be left out on purpose. For the tests and the developer's log.
std::vector<std::wstring> BookMissing() {
    static const wchar_t* const out[] = { L"World/Scenery",              // the Graphics cards say it
                                          L"General/Graphics", L"General/Camera", L"General/Play As",   // the square with the hero says this one
                                          L"Sound/Mute Music", L"Sound/MIDI Loudness", L"Sound/Preview Track", L"Sound/Stop Preview", L"Sound/Restart Track", L"Sound/Playing",   // a choice plays at once, and the slider at 0 is silent
                                          L"Display/Keep Changes" };   // (what was chosen stays, in this edition)
    std::vector<std::wstring> v;
    BookSections();
    if (g_bookTaken.count(L"?")) v.push_back(L"a row was asked for that is not there");
    for (const Page& p : Pages()) {
        if (!wcscmp(p.name, L"Play") || !wcscmp(p.name, L"Co-op") || !wcscmp(p.name, L"Co-op style") || !wcscmp(p.name, L"Together")) continue;
        for (const Row& r : p.rows) {
            const std::wstring at = std::wstring(p.name) + L"/" + r.label;
            if (r.header || r.button || g_bookTaken.count(at) || std::any_of(std::begin(out), std::end(out), [&](const wchar_t* o) { return at == o; })) continue;
            v.push_back(at);
        }
    }
    return v;
}

const wchar_t* const kLookWords[3] = {
    L"As the games looked when they were new: simple models, the old skies, black depths. Plays exactly the same.",
    L"The HD game exactly as it was released, and Rosso's levels to match. Plays exactly the same.",
    L"HD with more: finer heroes, the whole sky, mist and villages below. Plays exactly the same." };
const wchar_t* const kLookNames[3] = { L"Classic", L"HD", L"Deluxe" };
// What stands in the way of a look, if anything.
const wchar_t* LookMissing(int i) {
    namespace lo = gameplay::looks;
    if (i == 0 && !lo::Here(false)) return L"Rosso and his levels as they were. Santa's Classic levels come with your old Santa games: Extras, Add Your Old Games.";
    if (i > 0 && HasRosso() && !lo::Here(true)) return L"Rosso's levels in HD are not made yet: Extras, Add Your Old Games.";
    return nullptr;
}
// The versions of Santa (1) or Rosso (2) there are, as portraits::Who counts them, and what they are called.
std::vector<int> VersionList(int hero) { return hero == 2 ? std::vector<int>{ 3, 4 } : CastHere(0) ? std::vector<int>{ 0, 1, 2 } : std::vector<int>{ 1, 2 }; }
const wchar_t* VersionName(int who) { static const wchar_t* const n[kCast] = { L"Classic", L"HD", L"Deluxe", L"Classic", L"Deluxe" }; return n[std::clamp(who, 0, kCast - 1)]; }
const wchar_t* const kVersionWords[kCast] = { L"The Santa of the first game (2002), from your own copy of it.", L"Santa as in the HD game.", L"The HD Santa with finer cloth, fur and leather, and a smoother shape.",
                                              L"Rosso as in his own game (2004).", L"Rosso with four times the detail: round where he was angular, and a sharper picture on him." };

bool GardenNow() {   // Rosso's frame: in his levels, and while his game is the one chosen
    if (!game::InLevel()) return Cfg().chapter_levels == 6;
    int e = 0, l = 0;
    return game::SessionLevel(e, l) && e == gameplay::random_chapter::kEpisode && scit::random::IsRosso(gameplay::random_chapter::CurrentHard());
}

void FillFlow();   // the screens round a level (definitive_flow.inc)
void FillBook() {
    using R = bo::View::Row;
    bo::View& p = g_book;
    if (p.screen) { FillFlow(); return; }
    auto& c = Cfg();
    auto& cats = BookSections();
    g_bookCat = std::clamp(g_bookCat, 0, int(cats.size()) - 1);
    BookSection& k = cats[size_t(g_bookCat)];
    const BookItem* on = p.focus >= bo::kRow0 && p.focus - bo::kRow0 < int(g_bookShown.size()) ? g_bookShown[size_t(p.focus - bo::kRow0)] : nullptr;
    p.title = "Settings";
    p.cat = g_bookCat;
    p.page = k.page;
    p.inLevel = game::InLevel();
    p.garden = GardenNow();
    p.cats.clear();
    for (const auto& s : cats) p.cats.push_back(Utf8(s.name));
    p.rows.clear();
    g_bookShown.clear();
    for (BookItem& it : k.items) {
        const Row& r = it.row;
        if (r.visible && !r.visible()) continue;
        if (r.header && !g_bookShown.empty() && g_bookShown.back()->row.header) { g_bookShown.pop_back(); p.rows.pop_back(); }   // a name with nothing below it
        R d;
        d.label = Utf8(LabelOf(r));
        d.value = r.value ? Utf8(r.value()) : "";
        for (const auto& n : r.names) d.names.push_back(Utf8(n));
        d.now = r.pick ? r.pick() : -1;
        if (r.header) d.kind = R::Head;
        else if (it.info) d.kind = R::Info;
        else if (it.press || r.action || r.open) d.kind = R::Press;
        else if (it.dots) { d.kind = R::Dots; d.colours = SuitDots(); }
        else if (r.sliderValue || r.readRail) {
            d.kind = R::Rail;
            float now = r.readRail ? r.readRail() : *r.sliderValue;
            if (now < 0.f && r.range.low >= 0.f) now = r.resetValue;
            d.at = r.range.Fraction(now);
            d.normal = r.range.Fraction(r.resetValue);
        } else if (d.now >= 0 && d.names.size() == 2 && r.names[0] == L"Off" && r.names[1] == L"On") d.kind = R::Switch;
        else d.kind = d.names.size() >= 2 && d.names.size() <= (k.page == bo::kHeroPage ? 3u : 5u) ? R::Pills : R::Step;
        p.rows.push_back(std::move(d));
        g_bookShown.push_back(&it);
    }
    if (!g_bookShown.empty() && g_bookShown.back()->row.header) { g_bookShown.pop_back(); p.rows.pop_back(); }
    if (on) {   // what had the focus keeps it, though rows above it came or went
        int at = -1;
        for (int i = 0; i < int(g_bookShown.size()); ++i) if (g_bookShown[size_t(i)] == on) at = i;
        p.focus = bo::kRow0 + (at >= 0 ? at : std::max(0, bo::FirstRow(p)));
    } else if (p.focus >= bo::kRow0) p.focus = bo::kRow0 + std::max(0, bo::FirstRow(p));
    p.top = std::clamp(p.top, 0, bo::LastTop(p));

    if (k.page == bo::kCardPage) {
        p.cards.clear();
        p.cardLook.clear();
        p.card = 0;
        for (int i = HasClassicLooks() ? 0 : 1; i < 3; ++i) {
            if (core::presets::GraphicsNow(c) == i) p.card = int(p.cards.size());
            p.cards.push_back(Utf8(kLookNames[i]));
            p.cardLook.push_back(i);
        }
    }
    if (k.page == bo::kHeroPage) {
        const int who = HeroShown();
        p.heroes = HasRosso();
        p.hero = who == 0 ? "Default" : who == 1 ? "Santa" : "Rosso";
        p.version.clear();
        for (int h = 1; h <= 2; ++h) {
            if (who && who != h) continue;
            bo::View::Versions n;
            n.name = h == 1 ? "Santa" : "Rosso";
            const auto all = VersionList(h);
            const int now = h == 1 ? std::clamp(c.santa_look, 0, 2) : 3 + std::clamp(c.rosso_look, 0, 1);
            n.who = all[0];
            for (int i = 0; i < int(all.size()); ++i) {
                if (all[size_t(i)] == now) { n.now = i; n.who = now; }
                n.names.push_back(Utf8(VersionName(all[size_t(i)])));
            }
            p.version.push_back(std::move(n));
        }
    }

    p.boxTag.clear();
    if (p.focus >= bo::kRow0 && p.focus - bo::kRow0 < int(g_bookShown.size())) {
        const BookItem& it = *g_bookShown[size_t(p.focus - bo::kRow0)];
        p.boxTitle = Utf8(LabelOf(it.row));
        p.boxTag = Utf8(it.keys);
        p.box = it.row.help ? Utf8(WithoutScores(it.row.help())) : "";
    } else if (p.focus == bo::kCards) {
        const int look = p.cardLook[size_t(p.card)];
        const wchar_t* m = LookMissing(look);
        p.boxTitle = p.cards[size_t(p.card)];
        p.box = Utf8(m ? m : look == 1 && !HasRosso() ? L"The game exactly as it was released." : look == 2 && !HasRosso() ? L"HD with more: a finer Santa, the whole sky, mist and villages below. Plays exactly the same." : kLookWords[look]);
        if (p.inLevel) p.box += " Levels change from the next one on.";
    } else if (p.focus == bo::kHero) {
        p.boxTitle = p.hero;
        static const wchar_t* const t[3] = { L"Each game with its own hero: Santa in his levels, Rosso in his.", L"Santa runs through every level, Rosso's meadows too.", L"Rosso hops through every level, Santa's snow too." };
        p.box = Utf8(t[HeroShown()]);
    } else if (p.focus == bo::kVersion || p.focus == bo::kVersion2) {
        const int who = p.version[std::min(size_t(p.focus - bo::kVersion), p.version.size() - 1)].who;
        p.boxTitle = Utf8(kCastNames[who]);
        p.box = Utf8(kVersionWords[who]);
    } else if (p.focus == bo::kBack) {
        p.boxTitle = "Back";
        p.box = p.inLevel ? "To the pause menu. Everything is kept." : "To the main menu. Everything is kept.";
    } else {
        const auto& looked = p.focus >= bo::kCat0 && p.focus < bo::kCat0 + int(cats.size()) ? cats[size_t(p.focus - bo::kCat0)] : k;
        p.boxTitle = Utf8(looked.name);
        p.box = Utf8(looked.about);
    }
    p.board = Utf8(BoardWords(c, p.counts));
}

void BookFocus(int f, bool sound) {
    if (g_book.focus == f) return;
    g_book.focus = f;
    if (sound) PlayMenuSound(3);
    FillBook();
}
BookItem* BookAt(int focus) { return focus >= bo::kRow0 && focus - bo::kRow0 < int(g_bookShown.size()) ? g_bookShown[size_t(focus - bo::kRow0)] : nullptr; }
void BookChanged(bool sound) {   // after any change: what follows from it
    NormalizeMasters(Cfg());
    audio::AudioMixer::Instance().Apply(Cfg());
    if (sound) PlayMenuSound(3);
    if (g_bookOpen) FillBook();
}
void SetLook(int look) {
    core::presets::SetGraphics(Cfg(), look);
    if (!CastHere(0) && Cfg().santa_look == 0) Cfg().santa_look = 1;   // his first model is not here
    Log("Graphics -> %s", Narrow(kLookNames[look]).c_str());
}
// part: the option clicked on, or half of a value (0 back, 1 on); -1: the keys, dir.
void ChangeBook(int focus, int dir, int part) {
    using R = bo::View::Row;
    auto& c = Cfg();
    if (focus == bo::kCards) {
        const int was = g_book.card, to = part >= 0 ? part : Wrap(was + dir, int(g_book.cards.size()));
        SetLook(g_book.cardLook[size_t(to)]);
        BookChanged(true);
        return;
    }
    if (focus == bo::kHero) {
        if (!g_book.heroes) return;
        c.hero = Wrap(HeroShown() + (part >= 0 ? (part ? 1 : -1) : dir), 3);
        Log("Play as -> %s", c.hero == 0 ? "each game's own" : c.hero == 1 ? "Santa" : "Rosso");
        BookChanged(true);
        return;
    }
    if (focus == bo::kVersion || focus == bo::kVersion2) {
        const auto& l = g_book.version[std::min(size_t(focus - bo::kVersion), g_book.version.size() - 1)];
        const auto all = VersionList(l.who < 3 ? 1 : 2);
        const int to = all[size_t(part >= 0 ? part : Wrap(l.now + dir, int(all.size())))];
        if (to < 3) { c.santa_look = to; c.plusSuit = to == 2; } else c.rosso_look = to - 3;
        Log("Version -> %s", Narrow(kCastNames[to]).c_str());
        BookChanged(true);
        return;
    }
    BookItem* it = BookAt(focus);
    if (!it) return;
    const auto kind = g_book.rows[size_t(focus - bo::kRow0)].kind;
    if (kind == R::Head || kind == R::Info) return;
    Row& r = it->row;
    if ((kind == R::Pills || kind == R::Dots) && part >= 0) { for (size_t n = 0; n < r.names.size() && r.pick() != part; ++n) r.step(1); }
    else r.step(kind == R::Step && part >= 0 ? (part ? 1 : -1) : dir);
    if (r.display) { g_displayDirty = true; g_displayChangedAt = Now(); }
    if (kind != R::Rail) Log("%s -> %s", Narrow(LabelOf(r)).c_str(), Narrow(r.value ? r.value() : L"").c_str());
    BookChanged(true);
}
void SlideBook(int focus, float along, bool back) {   // the mouse on a slider; back: a double click
    BookItem* it = BookAt(focus);
    if (!it || !(it->row.sliderValue || it->row.readRail)) return;
    Row& r = it->row;
    const float value = back ? r.resetValue : r.range.At(along), now = r.readRail ? r.readRail() : *r.sliderValue;
    if (now == value) return;
    if (r.writeRail) r.writeRail(value); else *r.sliderValue = value;
    BookChanged(false);
}
void ChooseSection(int i, bool inside) {
    i = Wrap(i, int(BookSections().size()));
    if (i != g_bookCat) { audio::music::EndPreview(); g_bookCat = i; g_book.top = 0; g_bookShown.clear(); }
    g_book.focus = bo::kCat0 + i;
    FillBook();
    if (inside && bo::FirstItem(g_book) >= 0) { g_book.focus = bo::FirstItem(g_book); FillBook(); }
}
bool BookKeysDown() {
    for (int vk : { VK_RETURN, VK_SPACE, VK_ESCAPE, VK_BACK, VK_LBUTTON, VK_RBUTTON }) if (GetAsyncKeyState(vk) & 0x8000) return true;
    return (g_pad.load() & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
}
void MixOnce() {   // the game's own volumes and the mod's become one set, once
    auto& c = Cfg();
    if (c.unifiedAudio) return;
    int i = 0;
    for (float* v : { &c.interface_volume, &c.fx_volume, &c.ambient_volume, &c.music_volume, &c.voices_volume }) *v = std::sqrt(std::clamp(audio::AudioMixer::Instance().Effective(i++), 0.f, 1.f));
    c.unifiedAudio = true;
}
void CloseBook(bool save) {
    if (!g_bookOpen) return;
    audio::music::EndPreview();
    if (gopt::Changed()) gopt::g_apply = true;   // at the desktop's next update (BookAfterDesk)
    g_bookOpen = g_book.open = false;
    const bool settings = g_book.screen == bo::kSettings;
    ApplyDisplayNow();
    SetGameMenusEnabled(true);
    NormalizeMasters(Cfg());
    if (save) core::PluginMain::Instance().SaveConfig();
    g_bookHold = true;
    g_holdKeys.Begin(Now());
    g_holdPad.Begin(Now());
    if (settings) Log("%s", "Settings closed, saved");
}
bool OpenFrame() {   // the frame itself; what is in it follows
    if (g_bookOpen) return true;
    if (!g_available || g_open || !game::Desk()) return false;
    g_bookPause = game::InLevel();
    SetGameMenusEnabled(false);
    MixOnce();
    rendering::portraits::Warm();
    if (!g_bookPause) for (int who : { std::clamp(Cfg().santa_look, 0, 2), 3 + std::clamp(Cfg().rosso_look, 0, 1) }) rendering::portraits::Expect(who, Cfg());   // they run on the screen before a level
    g_book.part = -1;
    g_book.peek = false;
    wheel = 0;
    g_bookOpen = g_book.open = true;
    return true;
}
void ShowScreen(int screen, int focus) {
    g_book.screen = screen;
    g_book.focus = focus;
    g_book.part = -1;
    g_book.pad = g_usingPad;
    g_bookAt = Now();
    FillBook();
}
bool OpenBook(int section = -1) {
    if (g_bookOpen && g_book.screen == bo::kSettings) return true;
    if (!OpenFrame()) return false;
    g_book.screen = bo::kSettings;
    g_bookAt = Now();
    gopt::Load();
    if (section >= 0) g_bookCat = section;
    g_bookShown.clear();
    g_book.top = 0;
    g_book.part = -1;
    g_book.focus = bo::kCat0 + g_bookCat;
    FillBook();
    if (section > 0 && bo::FirstItem(g_book) >= 0) { g_book.focus = bo::FirstItem(g_book); FillBook(); }
    Log("Settings opened (%s)", g_bookPause ? "over a level" : "main menu");
    return true;
}
// At the end of the desktop's update: from anywhere else a command to the game's own windows is undone (game_api.cpp).
extern std::vector<std::pair<int, int>> g_later;
void BookAfterDesk() {
    if (gopt::g_apply) {
        gopt::g_apply = false;
        gopt::Send(gopt::kApply);
        Log("Resolution, shadows, controller or language: set through the game's own options");
    }
    if (g_oldWanted) { const int n = g_oldWanted; g_oldWanted = 0; if (!StartOld(n)) Log("Classic level %s could not be started", std::to_string(n).c_str()); }
    if (!g_later.empty()) { const auto all = std::move(g_later); g_later.clear(); for (const auto& [cmd, param] : all) GameCommand(cmd, param); }
}
// The arrows, the d-pad and the stick, with their repeats. True: a step now. fast: a slider has the focus.
bool BookSteps(WORD pad, bool ours, bool fast, int& x, int& y) {
    const auto key = [&](int vk) { return ours && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const SHORT lx = g_stickX.load(), ly = g_stickY.load();
    const auto dir = [](bool less, bool more) { return less == more ? 0 : more ? 1 : -1; };
    x = dir((pad & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -16000 || key(VK_LEFT) || key('A'), (pad & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 16000 || key(VK_RIGHT) || key('D'));
    y = dir((pad & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || key(VK_UP) || key('W'), (pad & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || key(VK_DOWN) || key('S'));
    if (y) x = 0;
    static int heldX = 0, heldY = 0;
    static double repeatAt = 0;
    if (x != heldX || y != heldY) { heldX = x; heldY = y; repeatAt = Now() + 0.42; return x || y; }
    if ((!x && !y) || Now() < repeatAt) return false;
    repeatAt = Now() + (x && fast ? 0.05 : 0.14);
    return true;
}
void FlowBack();
void FlowPress(int f, int part);
bool FlowChange(int f, int dir, int part);
void TakeChapter(int c);
void ResumeGame();
void LeaveSettings();

// Every frame: the pointer, the keys and the pad.
void BookFrame() {
    if (g_bookHold && !g_bookOpen && !BookKeysDown()) g_bookHold = false;
    if (!g_bookOpen) return;
    if (game::InLevel() != g_bookPause || (g_bookPause && !game::WindowVisible(game::kDeskPauseMenu))) { CloseBook(true); return; }   // a co-op partner started a level, or went on
    if (Now() - g_bookLive > 0.5) { g_bookLive = Now(); FillBook(); }
    TrackInput();
    bo::View& v = g_book;
    v.pad = g_usingPad;
    if (v.pad && v.focus == bo::kBack && v.screen != bo::kGo) BookFocus(v.screen ? bo::FlowStep(v, bo::kNobody, 0, 0) : bo::kCat0 + g_bookCat, false);

    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool ours = pid == GetCurrentProcessId();
    const auto key = [&](int vk) { return ours && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const WORD pad = g_pad.load();
    enum { kPress, kGoBack, kPrev, kNext, kClick, kClick2, kStartButton, kButtons };
    const bool now[kButtons] = { (pad & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_START)) || key(VK_RETURN) || key(VK_SPACE), (pad & XINPUT_GAMEPAD_B) || key(VK_ESCAPE) || key(VK_BACK),
                                 (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || key('Q') || key(VK_PRIOR), (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || key('E') || key(VK_NEXT), key(VK_LBUTTON), key(VK_RBUTTON), (pad & XINPUT_GAMEPAD_START) != 0 };
    static bool was[kButtons]{};
    static double openedAt = -1;
    static POINT last{ -1, -1 };
    if (openedAt != g_bookAt) { openedAt = g_bookAt; for (bool& b : was) b = true; GetCursorPos(&last); }   // what opened it is still down
    bool hit[kButtons];
    for (int i = 0; i < kButtons; ++i) { hit[i] = now[i] && !was[i]; was[i] = now[i]; }

    v.peek = g_bookPause && (key(VK_TAB) || (pad & XINPUT_GAMEPAD_Y));
    if (v.peek) return;

    // The pointer: what it moves over gets the focus (a slider that is dragged keeps it).
    POINT pt{};
    RECT area{};
    int over = bo::kNobody, part = -1;
    float px = -1.f, py = -1.f;
    if (ours && GetCursorPos(&pt)) {
        const bool moved = pt.x != last.x || pt.y != last.y;
        last = pt;
        if (ScreenToClient(fg, &pt) && GetClientRect(fg, &area) && area.right > 0 && area.bottom > 0) {
            const bo::Fit f = bo::FitTo(float(area.right), float(area.bottom));
            px = (float(pt.x) - f.x) / f.scale;
            py = (float(pt.y) - f.y) / f.scale;
            over = v.screen ? bo::FlowAt(v, px, py, part) : bo::At(v, px, py, part);
        }
        if (moved) { g_bookMouse = true; v.part = part; if (over != bo::kNobody && !now[kClick]) BookFocus(over, true); }
    }
    if (v.screen) {
        wheel = 0;
        if (hit[kClick]) { if (over != bo::kNobody) { g_bookMouse = true; BookFocus(over, false); FlowPress(over, part); } return; }
        if (hit[kStartButton] && v.screen == bo::kPaused) { PlayMenuSound(0); ResumeGame(); return; }
        if (hit[kGoBack] || hit[kClick2]) { FlowBack(); return; }
        if (v.screen == bo::kLevels && (hit[kPrev] || hit[kNext])) {
            const int n = int(v.flow.chapter.size());
            TakeChapter((g_chosen + (hit[kNext] ? 1 : n - 1)) % n);
            v.focus = v.focus >= bo::kLevel0 ? int(bo::kLevel0) : bo::kChapter0 + g_chosen;
            PlayMenuSound(3);
            FillBook();
            return;
        }
        int x = 0, y = 0;
        if (BookSteps(pad, ours, false, x, y)) {
            g_bookMouse = false;
            v.part = -1;
            const int to = bo::FlowStep(v, v.focus, x, y);
            if (to == v.focus) { if (x) FlowChange(v.focus, x, -1); }
            else {
                if (to >= bo::kChapter0 && to < bo::kChapter0 + int(v.flow.chapter.size()) && v.screen == bo::kLevels) TakeChapter(to - bo::kChapter0);
                BookFocus(to, true);
            }
        }
        if (hit[kPress]) { g_bookMouse = false; FlowPress(v.focus, -1); }
        return;
    }
    static int drag = -1, clicked = -1;
    static bool bar = false;
    static float grab = 0;
    static double clickedAt = -1;
    if (!now[kClick]) { drag = -1; bar = false; }
    const int room = bo::LastTop(v);
    if (room > 0) {
        const bo::Box b = bo::ScrollBox(v.page);
        const float thumb = std::max(40.f, b.h * (1.f - float(room) / float(v.rows.size()))), at = b.y + (b.h - thumb) * float(v.top) / float(room);
        if (hit[kClick] && px >= b.x - 10.f && px < b.x + b.w + 14.f && py >= b.y && py < b.y + b.h) { bar = true; grab = py >= at && py < at + thumb ? py - at : thumb * 0.5f; }
        if (bar) { v.top = std::clamp(int(std::lround((py - grab - b.y) / (b.h - thumb) * float(room))), 0, room); return; }
    }
    if (const int notches = wheel.exchange(0); notches && room > 0) {
        v.top = std::clamp(v.top - 2 * notches, 0, room);
        int p = -1;
        if (const int f = bo::At(v, px, py, p); f >= bo::kRow0) { v.part = p; BookFocus(f, false); }
        return;
    }
    if (hit[kClick] && over >= bo::kRow0 && part == 0 && v.rows[size_t(over - bo::kRow0)].kind == bo::View::Row::Rail) {
        const bool twice = clicked == over && Now() - clickedAt < GetDoubleClickTime() * 0.001;
        clicked = over;
        clickedAt = twice ? -1 : Now();
        PlayMenuSound(3);
        if (twice) { SlideBook(over, 0.f, true); return; }
        drag = over;
    }
    if (drag >= 0) {
        if (bo::RowBox(v, drag - bo::kRow0).w > 0.f) { const bo::Box r = bo::RailBox(v, drag - bo::kRow0); SlideBook(drag, (px - r.x) / r.w, false); }
        return;
    }
    if (hit[kClick] && over != bo::kNobody) {
        BookFocus(over, false);
        if (over == bo::kBack) { PlayMenuSound(0); LeaveSettings(); return; }
        if (over < bo::kBack) { PlayMenuSound(0); ChooseSection(over - bo::kCat0, false); return; }
        const bool row = over >= bo::kRow0;
        const auto kind = row ? v.rows[size_t(over - bo::kRow0)].kind : bo::View::Row::Pills;
        if (kind != bo::View::Row::Rail && ((kind != bo::View::Row::Dots && over != bo::kVersion && over != bo::kVersion2) || part >= 0)) ChangeBook(over, 1, part);   // a slider only by its own line, a colour only by its dot
        return;
    }
    if (hit[kGoBack] || hit[kClick2]) {
        PlayMenuSound(0);
        if (hit[kGoBack] && v.focus >= bo::kCards && !g_bookMouse) BookFocus(bo::kCat0 + g_bookCat, false);   // first back to the sections
        else LeaveSettings();
        return;
    }
    if (hit[kPrev] || hit[kNext]) { PlayMenuSound(3); ChooseSection(g_bookCat + (hit[kNext] ? 1 : -1), v.focus >= bo::kCards); return; }

    const int slider = v.focus - bo::kRow0;
    int x = 0, y = 0;
    const bool step = BookSteps(pad, ours, slider >= 0 && slider < int(v.rows.size()) && v.rows[size_t(slider)].kind == bo::View::Row::Rail, x, y);
    if (step) {
        g_bookMouse = false;
        v.part = -1;
        const int f = v.focus, to = bo::Step(v, f, x, y);
        if (to >= bo::kCat0 && to < bo::kBack) { if (to != f) { PlayMenuSound(3); ChooseSection(to - bo::kCat0, false); } }
        else if (to != f) { bo::Reveal(v, to - bo::kRow0); BookFocus(to, true); }
        else if (x && f >= bo::kCards && (f < bo::kRow0 || v.rows[size_t(f - bo::kRow0)].kind != bo::View::Row::Press)) {   // a button only when it is pressed
            ChangeBook(f, x, -1);
            bo::Reveal(v, v.focus - bo::kRow0);
        }
    }
    if (!hit[kPress]) return;
    g_bookMouse = g_bookMouse && !hit[kPress];
    if (v.focus == bo::kBack) { PlayMenuSound(0); LeaveSettings(); }
    else if (v.focus >= bo::kCat0 && v.focus < bo::kBack) { PlayMenuSound(0); ChooseSection(v.focus - bo::kCat0, true); }
    else { ChangeBook(v.focus, 1, -1); if (g_bookOpen) bo::Reveal(v, v.focus - bo::kRow0); }
}

// The commands of the main menu and the pause menu that open it. True: it was one, or the menu behind it is not to hear this one.
bool FlowCommand(int cmd);
bool FlowPreview(const std::string& which);
bool BookCommand(int cmd) {
    if (!core::kDefinitive) return false;
    if (g_bookQuiet) return true;
    if (g_bookOpen || g_bookHold) return cmd != kCmdPlayLevel && (game::WindowVisible(game::kDeskMainMenu) || (game::InLevel() && game::WindowVisible(game::kDeskPauseMenu)));
    if (!g_available || g_open) return false;
    if (cmd == kCmdModOptionsMain || cmd == kCmdModOptionsPause) return OpenBook();
    if (cmd == 0x44) return OpenBook(kSecControls);
    if (cmd == 0x45) return OpenBook(kSecCharacters);
    return FlowCommand(cmd);
}

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=settings<section>-<nn>: a row's number, 90 the cards or the hero, 91 his version, 99 the section
// itself. SCIT_UI_GARDEN: Rosso's frame (and Rosso himself). "settings-list": every row there is, into the log.
bool BookPreview() {
    static const std::string which = [] { char b[32]{}; GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b); return std::string(b); }();
    static bool made = false;
    if (!core::kDefinitive || (which.rfind("settings", 0) && which.rfind("flow", 0)) || which.size() < 7) return false;
    if (made) return true;
    made = true;
    if (which[0] == 'f') return FlowPreview(which);
    if (which == "settings-list") {
        for (const Page& p : Pages()) for (const Row& r : p.rows) {
            std::string names;
            for (const auto& n : r.names) names += Narrow(n) + "|";
            Log("ROW %s", (Narrow(p.name) + " # " + Narrow(LabelOf(r)) + " # " + Narrow(r.value ? r.value() : L"") + " # " + names + (r.header ? "H" : "") + (r.button ? "B" : "") + (r.sliderValue ? "S" : "")).c_str());
        }
        for (const auto& m : BookMissing()) Log("Settings: no place for %s", Narrow(m).c_str());
    }
    const int n = atoi(which.c_str() + 10);
    const bool garden = GetEnvironmentVariableA("SCIT_UI_GARDEN", nullptr, 0) > 0;
    gopt::g_shot = gopt::g_loaded = true;
    g_bookCat = std::clamp(which[8] - '0', 0, 6);
    if (garden) { Cfg().chapter_levels = 6; Cfg().hero = 2; }
    if (GetEnvironmentVariableA("SCIT_UI_HERO", nullptr, 0) > 0) { char h[4]{}; GetEnvironmentVariableA("SCIT_UI_HERO", h, sizeof h); Cfg().hero = std::clamp(atoi(h), 0, 2); }
    g_book.open = true;
    g_book.focus = bo::kCat0 + g_bookCat;
    FillBook();
    if (n == 90) g_book.focus = g_book.page == bo::kCardPage ? bo::kCards : bo::kHero;
    else if (n == 91) g_book.focus = bo::kVersion;
    else if (n < 90) { g_book.focus = bo::kRow0 + n; bo::Reveal(g_book, n); }
    FillBook();
    return true;
}
