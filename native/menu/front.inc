// The way into a level (front.hpp), included in native_menu.cpp: what the three screens say, and their keys, pad and mouse. The platform mod
// and Blizzard have them, each started alone (FrontMode); both mods together and the Definitive edition keep their own.
namespace fr = front;
namespace ch = core::choices;
namespace md = gameplay::modes;

bool Fps() { return Cfg().fpsShell; }    // Blizzard: the same screens with its own four choices, medals and settings
const ch::Choice& ChoiceAt(int i) { return Fps() ? ch::fps::At(i) : ch::At(i); }
int ChoiceNow(int i) { return Fps() ? ch::fps::Get(Cfg(), i) : ch::Get(Cfg(), i); }
void ChoiceSet(int i, int option) { if (Fps()) ch::fps::Set(Cfg(), i, option); else ch::Set(Cfg(), i, option); }
static_assert(int(ch::kCount) == fr::kChoiceRows && int(ch::fps::kCount) == fr::kChoiceRows);

fr::View g_view3;                        // what the overlay draws
int g_front = fr::kNone;
int g_fSet = 0, g_fChapter = 0, g_fLevel = 0;
int g_fShown[9] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 };   // by set: the chapter looked at last
void FillSettings(fr::View& p);          // front_settings.inc
void FillPause(fr::View& p);             // front_pause.inc
bool g_teamPause = false;                // Play Together was opened over a paused level
std::string g_shotMate;                  // the developer's picture: somebody is there
bool FrontPreview();
void LeaveSettings();
void ChangeSetting(int focus, int dir, int part);
void ChooseCategory(int i, bool rows);
double g_frontAt = 0, g_frontLive = 0;
bool g_frontHold = false;               // the key or button that closed it is still down
constexpr int kAdventSet = 8;           // the Advent calendar
constexpr int kClassic = 7;             // the ten levels of 2002: any of them, or all in a row from the first as the Steam game has them (classic_row)
std::vector<int> g_fSets;               // the sets that are installed, as their cards stand
std::vector<std::pair<int, int>> g_wanted;   // the game's commands that wait for the desktop (StartWanted)
void Command(int cmd, int param) { if (game::CommandsCount()) GameCommand(cmd, param); else g_wanted.push_back({ cmd, param }); }

const wchar_t* FrontSetName(int set) {
    static const wchar_t* const n[9] = { L"Original", L"", L"", L"", L"The Long Way Home", L"", L"Rosso Rabbit", L"Classic Mode", L"Advent Calendar" };   // 1, 2, 3 and 5 are no more
    return n[std::clamp(set, 0, 8)];
}
const wchar_t* FrontSetLine(int set) {
    static const wchar_t* const n[9] = { L"The 20 levels of the game, as you know them.", L"", L"", L"",
                                         L"Santa's way home, from sunset to morning.", L"", L"The rabbit's own levels, in the sun.", L"The ten levels of 2002.", L"A new idea behind every door." };
    return n[std::clamp(set, 0, 8)];
}
int FrontId(int set, int c) {           // the chapter's number among the mod's own (c from 0); 0: one of the game's
    static constexpr int base[9] = { 0, 0, 0, 0, scit::random::kHome, 0, scit::random::kRosso, 0, scit::random::kAdvent };
    return set && set != kClassic ? base[set] + c + 1 : 0;
}
int FrontPlace(int set, int c, int l) { return scit::random::FirstLevelOf(FrontId(set, c)) + l; }   // its number in the chapter's files
bool FrontOwn(int set) { return set != 0 && set != kClassic; }   // not one of the game's: made for Rewrapped, or Rosso's
bool FrontReady(int set, int c) { return !FrontOwn(set) || gameplay::random_chapter::HardStatus(FrontId(set, c)) == L"Ready"; }
std::wstring FrontWait(int set, int c) {
    const std::wstring s = gameplay::random_chapter::HardStatus(FrontId(set, c));
    return s == L"Waiting" ? L"Being made, this takes a moment" : s.rfind(L"Preparing", 0) == 0 ? L"Being made now" + s.substr(9) : s == L"Not imported" ? L"Needs your copy of Rosso Rabbit in Trouble" : s;
}
std::wstring FrontChapter(int set, int c) {
    static const wchar_t* const plain[] = { L"Prologue", L"Nasty Woods", L"Frosty Heights", L"Snowy Roofs", L"Modern Times" };
    if (set == kClassic) return stories::kOldChapters[std::clamp(c, 0, 2)].name;
    if (set) return gameplay::random_chapter::HardChapterName(FrontId(set, c));
    const std::wstring* s = GameString(kStrChapter1 + uint32_t(c));
    return s && !s->empty() ? *s : std::wstring(plain[std::clamp(c, 0, 4)]);
}
std::wstring FrontLevel(int set, int c, int l) {
    if (set == kClassic) return stories::kOld[std::clamp(c * 4 + l, 0, 9)].name;
    if (set) return gameplay::random_chapter::HardStageName(FrontId(set, c), FrontPlace(set, c, l));
    return stories::kHd[std::clamp(c * 4 + l, 0, 19)].name;
}
std::wstring FrontStory(int set, int c, int l) {
    if (!set) return stories::kHd[std::clamp(c * 4 + l, 0, 19)].story;
    if (set == kClassic) return stories::kOld[std::clamp(c * 4 + l, 0, 9)].story;
    if (set == 6) return stories::kRosso[std::clamp(c, 0, 5)][std::clamp(FrontPlace(set, c, l) - 1, 0, 3)];
    if (set == kAdventSet) return stories::kAdvent[std::clamp(scit::random::AdventDoor(FrontId(set, c), FrontPlace(set, c, l)) - 1, 0, 24)];
    return stories::kHome[std::clamp(c * 4 + l, 0, 19)];
}
int FrontScene(int set, int c) {
    namespace b = rendering::banners;
    if (set == kClassic) return c == 0 ? b::kStumps : c == 1 ? b::kPeaks : b::kWoods;
    static constexpr int advent[7] = { b::kVillage, b::kWoods, b::kPeaks, b::kCity, b::kRuins, b::kPines, b::kYard };
    if (set == kAdventSet) return advent[std::clamp(c, 0, 6)];
    static constexpr int home[5] = { b::kRoofs, b::kPines, b::kPeaks, b::kCity, b::kVillage };
    if (set == 4) return home[std::clamp(c, 0, 4)];
    static constexpr int scenes[2][6] = { { b::kVillage, b::kWoods, b::kPeaks, b::kRoofs, b::kCity, b::kCity }, { b::kMeadow, b::kPines, b::kGiants, b::kRuins, b::kBeans, b::kEggs } };
    return scenes[set == 6][std::clamp(c, 0, 5)];
}
md::Medals FrontMedals(int set, int c, int l) {
    if (Fps()) {   // Blizzard's own: the fourth is for Hard or Nightmare
        const int id = set ? FrontId(set, c) : CutId(c + 1);
        const auto b = shooter::BestsOf(id ? 100 + id : c + 1, set ? FrontPlace(set, c, l) : l + 1);
        md::Medals m;
        m.won = (b.finished ? md::kFinished : 0) | (b.presents ? md::kPresents : 0) | (b.creatures ? md::kCreatures : 0) | (b.hard ? md::kInTime : 0);
        m.best = b.best;
        return m;
    }
    md::Medals m = set == kClassic ? md::MedalsOf(0, 0, c * 4 + l + 1) : md::MedalsOf(FrontId(set, c), c + 1, FrontPlace(set, c, l));
    if (!set || set == kClassic) if (const int s = BestSeconds(set, c, l)) {   // the game's own save knows it too
        m.won |= md::kFinished;
        if (m.best <= 0 || s < m.best) m.best = s;
    }
    return m;
}
int FrontChapters(int set) { return set == kClassic ? 3 : ChaptersIn(set); }
int FrontLevels(int set, int c) { return set == kClassic ? (c == 2 ? 2 : 4) : LevelsIn(FrontId(set, c)); }
bool InARow(int set) { return set == kClassic && Cfg().classic_row; }
int FrontDone(int set, int c) {
    int n = 0;
    for (int l = 0; l < FrontLevels(set, c); ++l) n += FrontMedals(set, c, l).won & md::kFinished ? 1 : 0;
    return n;
}
bool g_shotRosso = false;               // the developer's picture: as if his levels were here
// The sets that are here: the game's own, the mod's (when they were installed), and Rosso's once they were imported.
void ListFrontSets() {
    g_fSets = { 0 };
    if (!Fps()) g_fSets.push_back(kClassic);
    if (Cfg().extra_levels) g_fSets.insert(g_fSets.end(), { kAdventSet, 4 });
    if (!Fps() || g_shotRosso || FrontReady(6, 0)) g_fSets.push_back(6);   // Rewrapped: his card is always there, and brings them in
}
int FrontGroup(int set) { return !FrontOwn(set) ? 0 : set == 6 ? 2 : 1; }
int CardOfSet(int set) { for (int i = 0; i < int(g_fSets.size()); ++i) if (g_fSets[size_t(i)] == set) return i; return 0; }

#include "menu/front_rosso.inc"

// The leaderboards in one line: whether scores count, and what is in the way. set: the levels it is about; -1: not known.
void FillBoard(fr::View& p, int set) {
    const auto& c = Cfg();
    p.boardOk = true;
    if (Fps()) { p.board.clear(); p.boardWhy.clear(); return; }   // (its times are its own)
    const std::string changed = ch::NotOriginal(c);
    p.boardWhy = gameplay::coop::Active() ? "They do not count when you play together" : set >= 0 && FrontOwn(set) ? "They are for the game's own levels" : !changed.empty() ? "Not original: " + changed
               : core::score_guard::Tainted() ? "They count again after a new start of the game" : !core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible ? "Not original: a detail in Settings" : "";
    p.boardOk = p.boardWhy.empty();
    p.board = p.boardOk ? "Counts for the leaderboards" : "No leaderboard scores";
}

void FillFrontLevel(fr::View::Level& k, int set, int c, int l) {
    const md::Medals m = FrontMedals(set, c, l);
    k = {};
    k.name = Utf8(FrontLevel(set, c, l));
    k.here = FrontReady(set, c);
    k.medals = m.won;
    k.line = Utf8(!k.here ? FrontWait(set, c) : m.best > 0 ? L"Best " + Clock(int(m.best + 0.5)) : m.won ? L"Finished" : L"Not finished yet");
    k.scene = FrontScene(set, c);
    k.seed = set * 23 + c * 4 + l + 7;
    k.day = set == 6 || (set == 4 && c == 4);   // (Christmas morning)
    if (InARow(set) && c * 4 + l) { k.here = false; k.line = "On the way, after the levels before it"; }
    k.number = l + 1;
    for (int i = 0; i < c; ++i) k.number += FrontLevels(set, i);
    if (set == kAdventSet) k.number = scit::random::AdventDoor(FrontId(set, c), FrontPlace(set, c, l));
}
std::wstring StillToWin(const md::Medals& m) {
    std::vector<std::wstring> v;
    if (!(m.won & md::kFinished)) return L"";
    if (!(m.won & md::kPresents)) v.push_back(L"all presents");
    if (!(m.won & md::kCreatures)) v.push_back(L"all creatures");
    if (!(m.won & md::kInTime)) v.push_back(Fps() ? std::wstring(L"Hard or Nightmare") : m.target > 0 ? L"under " + Clock(int(m.target)) : std::wstring(L"the fast time"));
    if (v.empty()) return L"All four medals won.";
    std::wstring s = L"Still to win: ";
    for (size_t i = 0; i < v.size(); ++i) s += (i == 0 ? L"" : i + 1 == v.size() ? L" and " : L", ") + v[i];
    return s + L".";
}
void FillBox(int l) {   // the level's story, and what is left to do there
    const auto m = FrontMedals(g_fSet, g_fChapter, l);
    g_view3.boxTitle = Utf8(FrontLevel(g_fSet, g_fChapter, l));
    g_view3.box = Utf8(FrontStory(g_fSet, g_fChapter, l));
    g_view3.more = Utf8(StillToWin(m));
    g_view3.limit = Fps() ? "On Hard or Nightmare" : m.target > 0 ? "Under " + Utf8(Clock(int(m.target))) : "Under the time";
}
// Makes the words of the screen that shows. Not every frame: when something changed, and twice a second for what is still being made.
void FillFront() {
    fr::View& p = g_view3;
    p.screen = g_front;
    p.fps = Fps();
    p.beside = fr::kNothing;
    p.about.clear();
    p.more.clear();
    p.mate = !g_shotMate.empty() ? g_shotMate : gameplay::coop::Active() ? Capital(gameplay::coop::PartnerName().empty() ? std::string("your friend") : gameplay::coop::PartnerName()) : std::string();
    p.mateDye = g_shotMate.empty() ? gameplay::coop::PartnerSuit(Cfg()) : 1;
    if (g_front == fr::kSets) {
        p.title = !p.mate.empty() && gameplay::coop::Leading() ? "Which Levels for Both of You?" : "Which Levels?";
        static constexpr int scene[9][2] = { { rendering::banners::kVillage, 3 }, { rendering::banners::kPeaks, 5 }, { rendering::banners::kYard, 8 }, { rendering::banners::kPines, 4 },
                                             { rendering::banners::kRoofs, 7 }, { rendering::banners::kCity, 6 }, { rendering::banners::kMeadow, 2 }, { rendering::banners::kStumps, 9 }, { rendering::banners::kPines, 15 } };
        ListFrontSets();
        p.group[0] = "The Game";
        p.group[1] = Fps() ? "Extra Levels" : "Made for Rewrapped";
        p.group[2] = "Rosso Rabbit";
        p.sets = int(g_fSets.size());
        for (int i = 0; i < p.sets; ++i) {
            const int set = g_fSets[size_t(i)];
            auto& k = p.set[i];
            k = {};
            k.name = Utf8(set == 6 ? L"His Own Levels" : FrontSetName(set));
            k.line = Utf8(FrontSetLine(set));
            k.scene = scene[set][0];
            k.seed = scene[set][1];
            k.day = set == 4 || set == 6;
            k.group = FrontGroup(set);
            for (int c = 0; c < FrontChapters(set); ++c) { k.done += FrontDone(set, c); k.total += FrontLevels(set, c); }
            if (set == 6 && !g_shotRosso && !FrontReady(6, 0)) { k.wait = rosso::Says(); k.done = std::max(0, rosso::g_add.percent); k.total = rosso::g_add.percent < 0 ? 0 : 100; }
        }
        return;
    }
    if (g_front == fr::kLevels) {
        p.title = Utf8(FrontSetName(g_fSet));
        p.chapters = FrontChapters(g_fSet);
        p.order = g_fSet == kClassic ? int(Cfg().classic_row) : -1;
        p.levels = FrontLevels(g_fSet, g_fChapter);
        p.chosen = g_fChapter;
        for (int c = 0; c < p.chapters; ++c) p.chapter[c] = { Utf8(FrontChapter(g_fSet, c)), FrontDone(g_fSet, c), FrontLevels(g_fSet, c) };
        for (int l = 0; l < p.levels; ++l) FillFrontLevel(p.level[l], g_fSet, g_fChapter, l);
        FillBox(p.focus >= fr::kLevel0 && p.focus < fr::kLevel0 + p.levels ? p.focus - fr::kLevel0 : std::clamp(g_fLevel, 0, p.levels - 1));
        if (p.focus >= fr::kChapter0 && p.focus < fr::kChapter0 + p.chapters) {   // a chapter is looked at: its own words
            const int c = p.focus - fr::kChapter0;
            p.boxTitle = p.chapter[c].name;
            p.box = Utf8(g_fSet == 6 ? stories::kRossoChapters[c] : g_fSet == 0 ? stories::kHdChapters[c] : g_fSet == kClassic ? stories::kOldChapters[c].story : g_fSet == 4 ? stories::kHomeChapters[c] : FrontSetLine(g_fSet));
            p.more.clear();
        }
        if (p.focus == fr::kOrder) {
            p.boxTitle = p.order ? "All in a Row" : "One by One";
            p.box = p.order ? "As in the original: all ten in one go, from the first level, with the same lives. Leaving ends the run."
                            : "Start any level you like. Each one leads to the next, and Continue in the main menu takes you back to where you were.";
            p.more.clear();
        }
        return;
    }
    if (g_front == fr::kSettings) { FillSettings(p); return; }
    if (g_front == fr::kPause) { FillPause(p); return; }
    if (g_front == fr::kTogether) {
        p.title = "Play Together";
        p.inLevel = g_teamPause;
        FillTogether(p.team, p.focus, FrontPreview() ? TogetherShot() : TogetherNow());
        if (!tg::Has(p.team, p.focus)) { p.focus = tg::First(p.team); FillTogether(p.team, p.focus, FrontPreview() ? TogetherShot() : TogetherNow()); }   // it is not there any more
        return;
    }
    if (g_front != fr::kGo) return;
    auto& c = Cfg();
    p.title = "Before You Go";
    const bool together = gameplay::coop::Active();
    for (int i = 0; i < fr::kChoiceRows; ++i) {
        const auto& from = ChoiceAt(i);
        auto& k = p.choice[i];
        k = {};
        k.label = Utf8(from.label);
        k.now = ChoiceNow(i);
        for (int o = 0; o < from.options; ++o) { k.name.push_back(Utf8(from.option[o].name)); k.line.push_back(Utf8(from.option[o].line)); }
        if (p.focus != fr::kChoice0 + i) continue;
        p.boxTitle = k.label;
        for (int o = 0; o < from.options; ++o) p.about.push_back({ Utf8(std::wstring(from.option[o].name) + L": " + from.option[o].about), o == k.now });
        if (together && !Fps() && i == ch::kCreatures && !gameplay::coop::Leading()) p.about = { { "Your partner leads: their choice counts for both.", true } };   // v123
        else if (together && Fps() && i == ch::fps::kExtra) p.about = { { "Extra creatures stay away while you play together.", true } };   // v125
        else if (together && Fps() && i != ch::fps::kQuick) p.about.push_back({ gameplay::coop::Leading() ? "You lead: this counts for both of you." : "Your partner leads: their choice counts for both.", true });
        else if (k.now == ch::kOwn) p.about.push_back({ "Own: you changed a detail of this in Settings.", true });
        else if (together && !Fps() && i == ch::kCreatures) p.about.push_back({ "You lead: this counts for both of you.", true });
    }
    if (Fps()) {
        p.side[0] = { "Graphics", { "Original", "Blizzard" }, ch::fps::GetGraphics(c) };
        p.side[1] = { "Weapons", { "Detailed", "Simple", "Minimal" }, ch::fps::GetWeapons(c) };
        p.all = "Standard";
    } else {
        p.side[0] = { "Graphics", { "Original", "Rewrapped" }, ch::GetGraphics(c) };
        p.side[1] = { "Camera", { "Original", "Free", "First Person" }, CameraNow3() };
    }
    if (Fps() && p.focus == fr::kGraphics) {
        p.boxTitle = "Graphics";
        p.about = { { "Original: the levels hang in the dark, as in the game.", p.side[0].now == 0 }, { "Blizzard: villages, a valley and mist round the levels, and a sky all the way round. Only the looks change.", p.side[0].now == 1 } };
    } else if (Fps() && p.focus == fr::kCam) {
        p.boxTitle = "Weapons";
        p.about = { { "Detailed: painted panels, gold edges, fir and stars.", p.side[1].now == 0 }, { "Simple: the same weapons in plain wood and iron.", p.side[1].now == 1 }, { "Minimal: slim, with the shapes of real ones.", p.side[1].now == 2 } };
    } else if (Fps() && p.focus == fr::kOriginal) {
        p.boxTitle = "Standard";
        p.about = { { "Sets the four choices as Blizzard comes: Normal, creatures on their path, no extra ones, and quick moves. Graphics and weapons stay as you set them.", true } };
    } else if (p.focus == fr::kGraphics) {
        const int now = ch::GetGraphics(c);
        p.boxTitle = "Graphics";
        p.about = { { "Original: the game as it was released.", now == 0 }, { "Rewrapped: villages and mist round the levels, a finer Santa, and smoother movements. Only the looks change.", now == 1 } };
        if (now == ch::kOwn) p.about.push_back({ "Own: you changed a detail of this in Settings.", true });
    } else if (p.focus == fr::kCam) {
        p.boxTitle = "Camera";
        for (int i = 0; i < 3; ++i) p.about.push_back({ Utf8(std::wstring(kCameraNames[i]) + L": " + kCameraAbout[i]), i == CameraNow3() });
    } else if (p.focus == fr::kOriginal) {
        p.boxTitle = "All Original";
        p.about = { { "Sets all four choices to Original, and switches off the assists: the game plays as it was released. Graphics and the camera stay as you set them.", true } };
    } else if (p.about.empty()) FillBox(g_fLevel);
    if (Fps() && p.focus == fr::kCam) { p.beside = fr::kWeaponBeside; p.hero = shooter::math::Def(shooter::math::Gun(previewWeapon)).name; } else p.hero = p.mate.empty() ? "Santa" : "You and " + p.mate;
    p.who = c.plusSuit ? rendering::portraits::kSantaPlus : rendering::portraits::kSantaHD;
    FillFrontLevel(p.card, g_fSet, g_fChapter, g_fLevel);
    p.cardLine = InARow(g_fSet) ? "Classic Mode \xC2\xB7 All ten in a row" : Utf8(std::wstring(FrontSetName(g_fSet)) + L" \u00B7 " + FrontChapter(g_fSet, g_fChapter));
    p.start = "Start";
    p.startOff = !p.card.here;
    if (together && !gameplay::coop::Leading()) { p.start = "Your Friend Picks"; p.startOff = true; }
    FillBoard(p, g_fSet);
    if (Fps()) {
        const float best = FrontMedals(g_fSet, g_fChapter, g_fLevel).best;
        const std::string on = Utf8(ch::fps::At(ch::fps::kDifficulty).option[ChoiceNow(ch::fps::kDifficulty)].name);
        p.board = best > 0 ? "Best on " + on + ": " + Utf8(Clock(int(best + 0.5f))) : "Not finished on " + on + " yet";
        if (g_fChapter + g_fLevel) p.boardWhy = "You start with the weapons of the levels before it";
    }
}
void FrontFocus(int f, bool sound) {
    if (g_view3.focus == f) return;
    g_view3.focus = f;
    if (sound) PlayMenuSound(3);
    FillFront();
}
void ShowFront(int screen, int focus) {
    g_front = screen;
    g_view3.focus = focus;
    g_view3.part = -1;
    FillFront();
}
void ChooseFrontChapter(int c) {
    if (c < 0 || c >= FrontChapters(g_fSet) || c == g_fChapter) return;
    g_fChapter = g_fShown[g_fSet] = c;
    g_fLevel = 0;
    FillFront();
}
void ChooseFrontSet(int set) {
    g_fSet = set;
    if (InARow(set)) { g_fChapter = g_fLevel = 0; ShowFront(fr::kLevels, fr::kLevel0); return; }   // always from its first level
    int c = g_fShown[set];
    if (c < 0 && Cfg().last_chapter >= 0 && Cfg().last_set == set) { c = Cfg().last_chapter; g_fLevel = Cfg().last_level; }
    else g_fLevel = 0;
    if (c < 0) { c = 0; for (int i = FrontChapters(set) - 1; i >= 0; --i) if (FrontDone(set, i) < FrontLevels(set, i)) c = i; }   // the first with something left
    g_fChapter = std::clamp(c, 0, FrontChapters(set) - 1);
    g_fLevel = std::clamp(g_fLevel, 0, FrontLevels(set, g_fChapter) - 1);
    // The first level there that is not finished, unless one was played last.
    if (!(Cfg().last_set == set && Cfg().last_chapter == g_fChapter)) for (int l = FrontLevels(set, g_fChapter) - 1; l >= 0; --l) if (!(FrontMedals(set, g_fChapter, l).won & md::kFinished)) g_fLevel = l;
    ShowFront(fr::kLevels, fr::kLevel0 + g_fLevel);
}
bool FrontKeysDown() {
    for (int vk : { VK_RETURN, VK_SPACE, VK_ESCAPE, VK_BACK, VK_LBUTTON, VK_RBUTTON }) if (GetAsyncKeyState(vk) & 0x8000) return true;
    return (g_pad.load() & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0;
}
void CloseFront(bool save) {
    if (!g_front) return;
    if (g_front == fr::kSettings) LeaveSettings();
    g_front = g_view3.screen = fr::kNone;
    SetGameMenusEnabled(true);
    NormalizeMasters(Cfg());
    if (save) core::PluginMain::Instance().SaveConfig();
    g_frontHold = true;
    g_holdKeys.Begin(Now());
    g_holdPad.Begin(Now());
}
// Starts a level of any set. False: it is not ready (the notice on the screen says why).
bool FrontLaunch(int set, int c, int l) {
    namespace rc = gameplay::random_chapter;
    const int id = FrontId(set, c);
    UseLevels(set == kClassic ? 0 : set);
    if (id && !rc::StartHard(id)) { PlayMenuSound(4); return false; }
    Log("Play: %s", Narrow(std::wstring(FrontSetName(set)) + L", " + FrontChapter(set, c) + L", " + FrontLevel(set, c, l)).c_str());
    std::string how;
    for (int i = 0; i < fr::kChoiceRows; ++i) { const int o = ChoiceNow(i); how += (i ? ", " : "") + Narrow(ChoiceAt(i).label) + " " + (o < 0 ? std::string("Own") : Narrow(ChoiceAt(i).option[o].name)); }
    Log("Play: %s", how.c_str());
    CloseFront(true);
    NormalizeMasters(Cfg());
    g_frontHold = true;
    PlayMenuSound(0);
    if (Fps()) { g_playSet = set; g_playChapter = c; g_playLevel = l; LaunchBlizzard(); return true; }
    if (set == kClassic) {
        gameplay::heroes::Asked(1);
        if (InARow(set)) Command(kCmdClassic, 0);
        else g_oldWanted = c * 4 + l + 1;   // at the desktop's next update
        return true;
    }
    if (StartLevel(id ? rc::kEpisode : c + 1, FrontPlace(set, c, l))) return true;
    Log("Play: %s", "the level could not be started");
    return false;
}
void FrontChange(int f, int dir, int to = -1) {   // a choice: the next option, or the one clicked on
    auto& c = Cfg();
    if (Fps() && (f == fr::kGraphics || f == fr::kCam)) {
        const bool weapons = f == fr::kCam;
        const int n = weapons ? 3 : 2, now = weapons ? ch::fps::GetWeapons(c) : ch::fps::GetGraphics(c), next = to >= 0 ? to : Wrap(now + dir, n);
        if (weapons) ch::fps::SetWeapons(c, next); else ch::fps::SetGraphics(c, next);
    } else if (f == fr::kGraphics) {
        const int now = ch::GetGraphics(c);
        ch::SetGraphics(c, to >= 0 ? to : now < 0 ? (dir > 0 ? 1 : 0) : 1 - now);
    } else if (f == fr::kCam) {
        const int next = to >= 0 ? to : Wrap(CameraNow3() + dir, 3);
        c.first_person = next == 2;
        if (next < 2) c.camera_free = next == 1;
    } else {
        const int i = f - fr::kChoice0, n = ChoiceAt(i).options, now = ChoiceNow(i);
        const int next = to >= 0 ? to : now < 0 ? (dir > 0 ? 0 : n - 1) : (now + dir + n) % n;
        ChoiceSet(i, next);
    }
    NormalizeMasters(c);
    PlayMenuSound(0);
    FillFront();
}
void ChangeOrder(int to) {               // Classic Mode: one by one, or all in a row
    if (to == int(Cfg().classic_row)) return;
    Cfg().classic_row = to != 0;
    if (to) g_fChapter = g_fLevel = 0;
    core::PluginMain::Instance().SaveConfig();
    PlayMenuSound(0);
    FillFront();
}
// ---- Play Together ----
void ResumeGame();                       // front_pause.inc
void ShowTogether() { ShowFront(fr::kTogether, tg::First({})); FrontFocus(tg::First(g_view3.team), false); }
void BackFromTogether() {
    if (!g_teamPause) { CloseFront(true); return; }
    core::PluginMain::Instance().SaveConfig();
    g_frontAt = Now();
    ShowFront(fr::kPause, fr::kHow);
}
void PressTogetherAt(int f, int part) {
    if (f == tg::kBack) { PlayMenuSound(0); BackFromTogether(); }
    else if (f == tg::kLeave) { PlayMenuSound(0); gameplay::coop::Leave(); if (g_teamPause) BackFromTogether(); else FillFront(); }
    else if (f == tg::kGo) switch (PressTogether()) {
        case TogetherGo::Choose: ListFrontSets(); if (g_fSets.size() < 2) ChooseFrontSet(g_fSets[0]); else ShowFront(fr::kSets, fr::kSet0 + (Cfg().last_chapter >= 0 ? CardOfSet(Cfg().last_set) : 0)); break;
        case TogetherGo::Partner: case TogetherGo::Resume: if (g_teamPause) { BackFromTogether(); ResumeGame(); } else CloseFront(true); break;
        default: FillFront();
        }
    else if (ChangeTogether(g_view3.team, f, 1, part)) { NormalizeMasters(Cfg()); FillFront(); }
}
void BackToPause();
void PressPause(int f);
extern bool g_setPause;
void FrontBack() {
    PlayMenuSound(0);
    if (g_front == fr::kGo) ShowFront(fr::kLevels, fr::kLevel0 + g_fLevel);
    else if (g_front == fr::kTogether) BackFromTogether();
    else if (gameplay::coop::Active() && (g_front == fr::kSets || (g_front == fr::kLevels && g_fSets.size() < 2))) ShowTogether();   // back to the friend
    else if (g_front == fr::kLevels && g_fSets.size() < 2) CloseFront(true);   // there was nothing to choose from
    else if (g_front == fr::kLevels) { ListFrontSets(); ShowFront(fr::kSets, fr::kSet0 + CardOfSet(g_fSet)); }
    else if (g_front == fr::kPause) ResumeGame();
    else if (g_front == fr::kSettings && g_setPause) BackToPause();
    else CloseFront(true);
}
void FrontPress(int f, int part = -1) {
    if (g_front == fr::kPause) { PressPause(f); return; }
    if (g_front == fr::kTogether) { PressTogetherAt(f, part); return; }
    if (f >= fr::kSet0 && f < fr::kSet0 + int(g_fSets.size())) {
        const int set = g_fSets[size_t(f - fr::kSet0)];
        if (set == 6 && !FrontReady(6, 0)) { rosso::Press(); FillFront(); return; }
        PlayMenuSound(0);
        ChooseFrontSet(set);
    } else if (f >= fr::kChapter0 && f < fr::kChapter0 + g_view3.chapters) {
        PlayMenuSound(0);
        ChooseFrontChapter(f - fr::kChapter0);
        FrontFocus(fr::kLevel0, false);
    } else if (f >= fr::kLevel0 && f < fr::kLevel0 + g_view3.levels) {
        if (!FrontReady(g_fSet, g_fChapter)) { gameplay::random_chapter::StartHard(FrontId(g_fSet, g_fChapter)); PlayMenuSound(4); FillFront(); return; }   // it is made next
        if (InARow(g_fSet) && g_fChapter * 4 + f - fr::kLevel0) { PlayMenuSound(4); return; }
        g_fLevel = f - fr::kLevel0;
        g_fShown[g_fSet] = g_fChapter;
        PlayMenuSound(0);
        ShowFront(fr::kGo, fr::kStart);
    } else if (f == fr::kGraphics || f == fr::kCam || f >= fr::kChoice0 && f < fr::kChoice0 + fr::kChoiceRows) FrontChange(f, 1, part);
    else if (f == fr::kOriginal) { if (Fps()) ch::fps::SetStandard(Cfg()); else ch::SetAllOriginal(Cfg()); NormalizeMasters(Cfg()); PlayMenuSound(0); FillFront(); }
    else if (f == fr::kOrder) ChangeOrder(part >= 0 ? part : 1 - int(Cfg().classic_row));
    else if (f == fr::kStart && gameplay::coop::Active() && !gameplay::coop::Leading()) { PlayMenuSound(4); ShowTogether(); }   // the friend picks the levels
    else if (f == fr::kStart) FrontLaunch(g_fSet, g_fChapter, g_fLevel);
    else if (f == fr::kBack || f == fr::kFootBack) FrontBack();
    else if (f >= fr::kRow0) { ChangeSetting(f, 1, -1); fr::Reveal(g_view3, g_view3.focus - fr::kRow0); }
    else if (f >= fr::kCat0) { PlayMenuSound(0); ChooseCategory(f - fr::kCat0, true); }
}

// The last level played, for Continue. A new save: the first level that is not finished.
void LastLevel(int& set, int& c, int& l) {
    const auto& k = Cfg();
    set = k.last_set; c = k.last_chapter; l = k.last_level;
    if (c >= 0 && !(Fps() && set == kClassic) && !InARow(set) && c < FrontChapters(set) && l < FrontLevels(set, c) && FrontReady(set, c) && (FrontGroup(set) != 1 || k.extra_levels)) return;
    set = c = l = 0;
    for (int i = 0; i < 20; ++i) if (!(FrontMedals(0, i / 4, i % 4).won & md::kFinished)) { c = i / 4; l = i % 4; return; }
}
// The level that is played: its set, chapter and number there (from 0). False: none, or one that has no card.
bool LevelHere(int& set, int& chapter, int& level) {
    namespace rnd = scit::random;
    int e = 0, n = 0;
    if (!game::InLevel() || !game::SessionLevel(e, n)) return false;
    if (e == 0) { set = kClassic; chapter = (n - 1) / 4; level = (n - 1) % 4; return true; }
    const int id = e == gameplay::random_chapter::kEpisode ? gameplay::random_chapter::CurrentHard() : 0;
    if ((e == gameplay::random_chapter::kEpisode && !id) || (!id && (e < 1 || e > 5))) return false;
    if (rnd::IsCut(id)) { set = 0; chapter = id - rnd::kCut - 1; level = n - 1; return chapter >= 0 && chapter < 5 && level >= 0 && level <= 3; }
    set = !id ? 0 : rnd::IsAdvent(id) ? kAdventSet : rnd::IsRosso(id) ? 6 : 4;
    chapter = !id ? e - 1 : set == 6 ? id - rnd::kRosso - 1 : rnd::HardChapterOf(id) - 1;
    level = n - rnd::FirstLevelOf(id);
    return chapter >= 0 && level >= 0 && level <= 3;
}
void NoteLevel() {   // a level began: that one is the last
    static int doors = -1;       // the calendar's last door: he is told when it opens
    static double looked = -9.0;
    if (const double now = Now(); now - looked > 1.0) {
        looked = now;
        const int open = LastDoorOpen();
        if (doors == 0 && open) { gameplay::random_chapter::Tell("One more door has opened in the Advent Calendar", 10.0); Log("the calendar's last door is open"); }
        doors = open;
    }
    static int was = -1;
    int set = 0, chapter = 0, level = 0;
    if ((shooter::Active() && !Fps()) || night::Active() || !LevelHere(set, chapter, level) || InARow(set)) { was = -1; return; }   // a run can't be gone on with
    const int now = set * 100 + chapter * 10 + level;
    if (now == was) return;
    was = now;
    auto& c = Cfg();
    if (c.last_set == set && c.last_chapter == chapter && c.last_level == level) return;
    c.last_set = set; c.last_chapter = chapter; c.last_level = level;
    core::PluginMain::Instance().SaveConfig();
}

// The main menu: its buttons in the order they stand in, the last level's name under Continue, and Extras: Leaderboards, Help and
// Credits have a page of their own in the same place. The mod's own title takes the place of the game's (OwnTitle).
bool g_extras = false, g_ownTitle = false;
double g_mainNext = 0;
void* g_mainDressed = nullptr;
void ShowExtras(bool on) { g_extras = on; g_mainDressed = nullptr; }
void DressMain() {
    void* w = nullptr;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    if (game::InLevel()) g_extras = false;
    if (!desk || !game::WindowVisible(game::kDeskMainMenu) || !game::ReadPtr(desk + game::kDeskMainMenu, w) || !w || g_mainNames.empty()) return;
    auto* p = static_cast<uint8_t*>(w);
    const auto at = [](const char* name) { for (size_t i = 0; i < g_mainNames.size(); ++i) if (!strcmp(g_mainNames[i], name)) return int(i); return -1; };
    static const std::vector<const char*> first = { "GoOn", "NewGame", "Coop", "Options", "Extras", "QuitGame" }, second = { "Leaderboards", "Help", "Credits", "ExtrasBack" };
    if (at("Extras") < 0 || at("GoOnInfo") < 0) return;   // the menu's files are not the mod's
    static bool was = false;   // B and Esc: back from Extras
    const bool back = (g_pad.load() & XINPUT_GAMEPAD_B) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000), fresh = back && !was;
    was = back;
    if (g_extras && fresh && !g_front && !g_open && Submenu() == 6) { PlayMenuSound(0); ShowExtras(false); }
    const bool turned = g_mainDressed != w;
    if (!turned && Now() < g_mainNext) return;
    g_mainNext = Now() + 0.5;
    g_mainDressed = w;
    for (const char* n : first) WinElem(p, at(n), !g_extras, !g_extras);
    for (const char* n : second) WinElem(p, at(n), g_extras, g_extras);
    WinElem(p, at("GoOnInfo"), !g_extras, -1);
    WinElem(p, at("TitleLogo"), 0, -1);
    g_ownTitle = true;
    if (turned) {
        std::vector<int> order;
        for (const char* n : g_extras ? second : first) order.push_back(at(n));
        WinGrid(p, order, true);
        if (Submenu() == 6 && !g_front) *reinterpret_cast<uint32_t*>(desk + 0x70) = grid::Pos(0);
    }
    int set = 0, c = 0, l = 0;
    LastLevel(set, c, l);
    WinText(p, at("GoOnInfo"), (set == kClassic ? L"Classic " + std::to_wstring(c * 4 + l + 1) : std::to_wstring(c + 1) + L"-" + std::to_wstring(l + 1)) + L"  " + FrontLevel(set, c, l));
}

bool OpenFront(int screen) {
    if (g_front) return true;
    if (!g_available || g_open || !game::Desk() || game::InLevel()) return false;
    SetGameMenusEnabled(false);
    g_frontAt = Now();
    rendering::portraits::Warm();
    if (screen == fr::kSets) {
        ListFrontSets();
        if (g_fSets.size() < 2) ChooseFrontSet(g_fSets[0]);
        else ShowFront(fr::kSets, fr::kSet0 + (Cfg().last_chapter >= 0 ? CardOfSet(Cfg().last_set) : 0));
    } else if (screen == fr::kTogether) { g_teamPause = false; ShowTogether(); }
    return true;
}

bool OpenTogether() { if (g_front == fr::kTogether) { FillFront(); return true; } if (g_front) CloseFront(true); return OpenFront(fr::kTogether); }

#include "menu/front_settings.inc"
#include "menu/front_pause.inc"

// Every frame: the pointer, the keys and the pad.
void FrontFrame() {
    if (g_frontHold && !g_front && !FrontKeysDown()) g_frontHold = false;
    if (!g_front) OpenPause();
    if (!g_front) return;
    const bool settings = g_front == fr::kSettings;
    if (g_front == fr::kPause && !PauseShows()) { CloseFront(false); return; }
    if (g_front == fr::kTogether && (game::InLevel() != g_teamPause || (g_teamPause && !game::WindowVisible(game::kDeskPauseMenu)))) { CloseFront(true); return; }   // a level began or ended, or the friend went on
    if (settings ? game::InLevel() != g_setPause || (g_setPause && !game::WindowVisible(game::kDeskPauseMenu)) : g_front != fr::kPause && g_front != fr::kTogether && game::InLevel()) { CloseFront(settings); return; }   // a co-op partner started one, or went on
    if (Now() - g_frontLive > 0.5) { g_frontLive = Now(); FillFront(); }
    TrackInput();
    g_view3.pad = g_usingPad;

    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool ours = pid == GetCurrentProcessId();
    const auto key = [&](int vk) { return ours && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const WORD pad = g_pad.load();
    enum { kPress, kGoBack, kPrev, kNext, kClick, kClick2, kButtons };
    const bool now[kButtons] = { (pad & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_START)) || key(VK_RETURN) || key(VK_SPACE), (pad & XINPUT_GAMEPAD_B) || key(VK_ESCAPE) || key(VK_BACK),
                                 (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || key('Q') || key(VK_PRIOR), (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || key('E') || key(VK_NEXT), key(VK_LBUTTON), key(VK_RBUTTON) };
    static bool was[kButtons]{};
    static double openedAt = -1;
    static POINT last{ -1, -1 };
    if (openedAt != g_frontAt) { openedAt = g_frontAt; for (int i = 0; i < kButtons; ++i) was[i] = true; GetCursorPos(&last); }   // what opened it is still down
    bool hit[kButtons];
    for (int i = 0; i < kButtons; ++i) { hit[i] = now[i] && !was[i]; was[i] = now[i]; }
    if (g_bindAction >= 0 || Now() - g_bindDone < 0.3) return;   // Settings waits for a key of Blizzard's (BindTick)

    // The pointer: what it moves over gets the focus.
    POINT pt{};
    RECT area{};
    int over = fr::kNobody, part = -1;
    float px = -1.f, py = -1.f;
    if (ours && GetCursorPos(&pt)) {
        const bool moved = pt.x != last.x || pt.y != last.y;
        last = pt;
        if (ScreenToClient(fg, &pt) && GetClientRect(fg, &area) && area.right > 0 && area.bottom > 0) {
            const fr::Fit f = fr::FitTo(float(area.right), float(area.bottom));
            px = (float(pt.x) - f.x) / f.scale;
            py = (float(pt.y) - f.y) / f.scale;
            over = fr::At(g_view3, px, py, part);
        }
        if (moved) { g_setMouse = true; g_view3.part = part; if (over != fr::kNobody && !(settings && now[kClick])) FrontFocus(over, true); }   // (a slider that is dragged keeps the focus)
    }
    if (settings) {
        g_view3.peek = g_setPause && (key(VK_TAB) || (pad & XINPUT_GAMEPAD_Y));
        if (g_view3.peek) return;
        const bool back = hit[kGoBack] || hit[kClick2];
        if (SettingsFrame(px, py, over, part, hit[kClick], now[kClick], hit[kGoBack], hit[kNext] ? 1 : hit[kPrev] ? -1 : 0)) return;
        if (back) { FrontBack(); return; }
    }
    if (hit[kClick] && over != fr::kNobody) { FrontPress(over, part); return; }
    if (hit[kGoBack] || hit[kClick2]) { FrontBack(); return; }

    const SHORT lx = g_stickX.load(), ly = g_stickY.load();
    const auto dir = [](bool less, bool more) { return less == more ? 0 : more ? 1 : -1; };
    int x = dir((pad & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -16000 || key(VK_LEFT) || key('A'), (pad & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 16000 || key(VK_RIGHT) || key('D'));
    const int y = dir((pad & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || key(VK_UP) || key('W'), (pad & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || key(VK_DOWN) || key('S'));
    if (y) x = 0;
    static int heldX = 0, heldY = 0;
    static double repeatAt = 0;
    bool step = false;
    if (x != heldX || y != heldY) { heldX = x; heldY = y; step = x || y; repeatAt = Now() + 0.42; }
    else if ((x || y) && Now() >= repeatAt) {
        const int r = g_view3.focus - fr::kRow0;
        step = true;
        repeatAt = Now() + (x && settings && r >= 0 && r < int(g_view3.rows.size()) && g_view3.rows[size_t(r)].kind == fr::View::Row::Rail ? 0.05 : 0.14);
    }
    if (step && settings) {
        g_setMouse = false;
        g_view3.part = -1;
        const int f = g_view3.focus, to = fr::Step(g_view3, f, x, y);
        if (to >= fr::kCat0 && to < fr::kCat0 + fr::kCatMost) { if (to != f) { PlayMenuSound(3); ChooseCategory(to - fr::kCat0, false); } }
        else if (to != f) { fr::Reveal(g_view3, to - fr::kRow0); FrontFocus(to, true); }
        else if (x && f >= fr::kRow0) {
            if (g_view3.rows[size_t(f - fr::kRow0)].kind != fr::View::Row::Press) { ChangeSetting(f, x, -1); fr::Reveal(g_view3, g_view3.focus - fr::kRow0); }   // a button only when it is pressed
        }
    } else if (step) {
        g_view3.part = -1;
        const int f = g_view3.focus, to = fr::Step(g_view3, f, x, y);
        if (to == f && x && (f == fr::kGraphics || f == fr::kCam || f >= fr::kChoice0 && f < fr::kChoice0 + fr::kChoiceRows)) FrontChange(f, x);
        else if (to == f && x && f == fr::kOrder) ChangeOrder(x > 0 ? 1 : 0);
        else if (to == f && x && g_front == fr::kTogether) { if (ChangeTogether(g_view3.team, f, x, -1)) { NormalizeMasters(Cfg()); FillFront(); } }
        else if (to != f) {
            if (g_front == fr::kLevels && to >= fr::kChapter0 && to < fr::kChapter0 + fr::kChapterMost) ChooseFrontChapter(to - fr::kChapter0);
            FrontFocus(to, true);
        }
    }
    if (g_front == fr::kLevels && (hit[kPrev] || hit[kNext])) {
        const int n = FrontChapters(g_fSet);
        ChooseFrontChapter((g_fChapter + (hit[kNext] ? 1 : n - 1)) % n);
        g_view3.focus = g_view3.levels ? int(fr::kLevel0) : fr::kChapter0 + g_fChapter;
        PlayMenuSound(3);
        FillFront();
    }
    if (hit[kPress]) FrontPress(g_view3.focus);
}

// The front's commands of the main menu. True: it was one.
bool FrontCommand(int cmd) {
    if (!FrontMode()) return false;
    // The menu behind it does nothing meanwhile, nor at the press that closed it (a level still starts: a partner's, or its own).
    if (g_front || g_frontHold) return cmd != kCmdPlayLevel && (game::WindowVisible(game::kDeskMainMenu) || (game::InLevel() && game::WindowVisible(game::kDeskPauseMenu)));
    if (cmd == kCmdModOptionsMain || cmd == kCmdModOptionsPause) return OpenSettings();
    if (cmd == 0x44) return OpenSettings(SetControls());   // Controls in the pause menu
    if (cmd == kCmdNewGame) return OpenFront(fr::kSets);
    if (cmd == kCmdCoopMain) return OpenFront(fr::kTogether);
    if (cmd == kCmdExtras || cmd == kCmdExtrasBack) { ShowExtras(cmd == kCmdExtras); return true; }
    if (cmd == kCmdGoOn && gameplay::coop::Active() && !gameplay::coop::Leading()) return OpenFront(fr::kTogether);   // the friend picks the levels
    if (cmd == kCmdGoOn) {
        int set = 0, c = 0, l = 0;
        LastLevel(set, c, l);
        FrontLaunch(set, c, l);
        return true;
    }
    return false;
}

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=front<screen>-<focus>, "front3-301"; front6-<focus>: Play Together (SCIT_UI_TOGETHER).
// SCIT_UI_MATE: as if a friend were there.
bool FrontPreview() {
    static const std::string which = [] { char b[32]{}; GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b); return std::string(b); }();
    static bool listed = false;
    if (which == "settings-list" && !listed) {   // every setting there is, into the log
        listed = true;
        for (const Page& p : Pages()) for (const Row& r : p.rows) {
            std::string names;
            for (const auto& n : r.names) names += Narrow(n) + "|";
            Log("ROW %s", (Narrow(p.name) + " # " + std::to_string(p.group) + (p.live ? "L" : "") + " # " + Narrow(LabelOf(r)) + " # " + Narrow(r.value ? r.value() : L"") + " # " + names + (r.header ? "H" : "") + (r.action ? "A" : "") + (r.button ? "B" : "") + (r.open ? "O" : "") + (r.sliderValue ? "S" : "") + (r.readRail ? "R" : "") + (r.display ? "D" : "") + (r.visible && !r.visible() ? " hidden" : "") + " # " + Narrow(r.help ? r.help() : L"")).c_str());
        }
    }
    if (which.rfind("front", 0) || which.size() < 8) return false;
    static bool made = false;
    if (made) return true;
    made = true;
    auto& c = Cfg();
    ch::SetDefaults(c);
    ch::SetGraphics(c, GetEnvironmentVariableA("SCIT_UI_LOOK", nullptr, 0) > 0);
    c.extra_levels = !GetEnvironmentVariableA("SCIT_UI_STEAM", nullptr, 0);   // only the game's own levels installed
    g_shotRosso = GetEnvironmentVariableA("SCIT_UI_ROSSO", nullptr, 0) > 0;
    if (char add[8]{}; GetEnvironmentVariableA("SCIT_UI_ADD", add, sizeof add)) { rosso::g_add.percent = std::atoi(add); rosso::g_add.said = rosso::kWork; }
    if (GetEnvironmentVariableA("SCIT_UI_ORIGINAL", nullptr, 0)) ch::SetAllOriginal(c);
    char suit[4]{};
    c.suit_colour = GetEnvironmentVariableA("SCIT_UI_SUIT", suit, sizeof suit) ? std::clamp(atoi(suit), 0, 8) : 0;
    char set[4]{};
    g_fSet = GetEnvironmentVariableA("SCIT_UI_SET", set, sizeof set) ? std::clamp(atoi(set), 0, 8) : 0;
    c.classic_row = GetEnvironmentVariableA("SCIT_UI_ROW", nullptr, 0) > 0;
    char at[4]{};
    g_shotDoors = GetEnvironmentVariableA("SCIT_UI_DOORS", nullptr, 0) > 0;   // as if all doors were done
    g_fLevel = InARow(g_fSet) ? 0 : 1;
    g_fChapter = GetEnvironmentVariableA("SCIT_UI_CHAPTER", at, sizeof at) ? std::clamp(atoi(at), 0, 6) : g_fLevel;
    g_fChapter = std::min(g_fChapter, FrontChapters(g_fSet) - 1);
    g_fLevel = std::min(g_fLevel, FrontLevels(g_fSet, g_fChapter) - 1);
    g_front = which[5] - '0';
    g_view3.focus = atoi(which.c_str() + 7);
    if (g_front == fr::kSettings) {   // front4-<category><row, two digits; 99: the category itself>
        const int n = g_view3.focus;
        opt::g_shot = opt::g_loaded = true;
        CheckSettings();
        g_setCat = n / 100;
        g_view3.focus = fr::kCat0 + g_setCat;
        FillFront();
        if (n % 100 != 99) { g_view3.focus = fr::kRow0 + n % 100; fr::Reveal(g_view3, n % 100); }
    }
    FillFront();
    if (g_front == fr::kSets) for (int i = 0; i < g_view3.sets; ++i) { static constexpr int done[] = { 9, 3, 1, 4, 2, 5, 0, 3, 1 }; g_view3.set[i].done = done[i]; }
    static constexpr int medals[4] = { 15, 3, 1, 0 };
    static const char* const best[4] = { "Best 1:12", "Best 2:07", "Best 2:41", "Not finished yet" };
    if (g_front == fr::kLevels) for (int i = 0; i < g_view3.levels; ++i) if (g_view3.level[i].here) { g_view3.level[i].medals = medals[i]; g_view3.level[i].line = best[i]; }
    if (g_front == fr::kPause) ShotPause();
    if (GetEnvironmentVariableA("SCIT_UI_MATE", nullptr, 0)) { g_shotMate = ShotFriend(); FillFront(); if (g_front == fr::kPause) ShotPause(); }
    if (g_front == fr::kGo && g_view3.about.empty()) g_view3.more = Fps() ? "Still to win: all creatures and Hard or Nightmare." : "Still to win: all creatures and under 1:45.";
    return true;
}
