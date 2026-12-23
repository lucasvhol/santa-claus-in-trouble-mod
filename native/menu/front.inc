// The way into a level (front.hpp), included in native_menu.cpp: what the three screens say, and their keys, pad and mouse. The platform mod
// started alone has them (FrontMode); Blizzard, both mods together and the Definitive edition keep their own.
namespace fr = front;
namespace ch = core::choices;
namespace md = gameplay::modes;

fr::View g_view3;                        // what the overlay draws
int g_front = fr::kNone;
int g_fSet = 0, g_fChapter = 0, g_fLevel = 0;
int g_fShown[7] = { -1, -1, -1, -1, -1, -1, -1 };   // by set: the chapter looked at last
void FillSettings(fr::View& p);          // front_settings.inc
void LeaveSettings();
void ChangeSetting(int focus, int dir, int part);
void ChooseCategory(int i, bool rows);
double g_frontAt = 0, g_frontLive = 0;
bool g_frontHold = false;               // the key or button that closed it is still down
constexpr int kFrontSets[fr::kSetCount] = { 0, 2, 1, 3, 5, 4, 6 };

const wchar_t* FrontSetName(int set) {
    static const wchar_t* const n[7] = { L"Original", L"Towers", L"Remixes", L"Journeys", L"Homeward", L"Machinations", L"Rosso Rabbit" };
    return n[std::clamp(set, 0, 6)];
}
const wchar_t* FrontSetLine(int set) {
    static const wchar_t* const n[7] = { L"The 20 levels of the game, as you know them.", L"Tall, hard climbs.", L"The original levels, longer and harder.", L"Long, narrow roads.",
                                         L"The long way home, from sunset to morning.", L"Clockwork, hammers and gears.", L"The rabbit's own levels, in the sun." };
    return n[std::clamp(set, 0, 6)];
}
int FrontId(int set, int c) {           // the chapter's number among the mod's own (c from 0); 0: one of the game's
    static constexpr int base[7] = { 0, scit::random::kNewHard, 0, scit::random::kHard2, scit::random::kHome, scit::random::kMachinations, scit::random::kRosso };
    return set ? base[set] + c + 1 : 0;
}
int FrontPlace(int set, int c, int l) { return set == 6 ? scit::random::FirstLevelOf(FrontId(set, c)) + l : l + 1; }   // its number in the chapter's files
bool FrontReady(int set, int c) { return !set || gameplay::random_chapter::HardStatus(FrontId(set, c)) == L"Ready"; }
std::wstring FrontWait(int set, int c) {
    const std::wstring s = gameplay::random_chapter::HardStatus(FrontId(set, c));
    return s == L"Waiting" ? L"Being made, this takes a moment" : s.rfind(L"Preparing", 0) == 0 ? L"Being made now" + s.substr(9) : s == L"Not imported" ? L"Needs your copy of Rosso Rabbit in Trouble" : s;
}
std::wstring FrontChapter(int set, int c) {
    static const wchar_t* const plain[] = { L"Prologue", L"Nasty Woods", L"Frosty Heights", L"Snowy Roofs", L"Modern Times" };
    if (set && set != 2) return gameplay::random_chapter::HardChapterName(FrontId(set, c));
    const std::wstring* s = GameString(kStrChapter1 + uint32_t(c));
    return s && !s->empty() ? *s : std::wstring(plain[std::clamp(c, 0, 4)]);
}
std::wstring FrontLevel(int set, int c, int l) {
    if (set && set != 2) return gameplay::random_chapter::HardStageName(FrontId(set, c), FrontPlace(set, c, l));
    return stories::kHd[std::clamp(c * 4 + l, 0, 19)].name;
}
std::wstring FrontStory(int set, int c, int l) {
    if (!set) return stories::kHd[std::clamp(c * 4 + l, 0, 19)].story;
    if (set == 6) return stories::kRosso[std::clamp(c, 0, 5)][std::clamp(FrontPlace(set, c, l) - 1, 0, 3)];
    static const wchar_t* const n[7] = { L"", L"A level built upwards. Look for the next ledge above you, and do not look down.",
                                         L"You know this place, but the way through it is longer now, and harder.",
                                         L"One narrow road after another, high above the ground. Take your time on the corners.",
                                         L"The presents are found, and home is still far. Santa walks on through the evening and the night.",
                                         L"Everything here moves: watch a machine once before you step on it.", L"" };
    return n[set];
}
int FrontScene(int set, int c) {
    namespace b = rendering::banners;
    static constexpr int scenes[7][6] = { { b::kVillage, b::kWoods, b::kPeaks, b::kRoofs, b::kCity, b::kCity }, { b::kPeaks, b::kPines, b::kStumps, b::kRuins, b::kCity, b::kCity },
                                          { b::kYard, b::kWoods, b::kPeaks, b::kRoofs, b::kCity, b::kCity }, { b::kPines, b::kVillage, b::kGiants, b::kPeaks, b::kCity, b::kCity },
                                          { b::kRoofs, b::kPines, b::kPeaks, b::kYard, b::kVillage, b::kVillage }, { b::kCity, b::kRoofs, b::kVillage, b::kYard, b::kCity, b::kCity },
                                          { b::kMeadow, b::kPines, b::kGiants, b::kRuins, b::kBeans, b::kEggs } };
    return scenes[std::clamp(set, 0, 6)][std::clamp(c, 0, 5)];
}
md::Medals FrontMedals(int set, int c, int l) {
    md::Medals m = md::MedalsOf(FrontId(set, c), c + 1, FrontPlace(set, c, l));
    if (!set) if (const int s = BestSeconds(0, c, l)) {   // the game's own save knows it too
        m.won |= md::kFinished;
        if (m.best <= 0 || s < m.best) m.best = s;
    }
    return m;
}
int FrontLevels(int set, int c) { return LevelsIn(FrontId(set, c)); }
int FrontDone(int set, int c) { int n = 0; for (int l = 0; l < FrontLevels(set, c); ++l) n += FrontMedals(set, c, l).won & md::kFinished ? 1 : 0; return n; }

void FillFrontLevel(fr::View::Level& k, int set, int c, int l) {
    const md::Medals m = FrontMedals(set, c, l);
    k = {};
    k.name = Utf8(FrontLevel(set, c, l));
    k.here = FrontReady(set, c);
    k.medals = m.won;
    k.line = Utf8(!k.here ? FrontWait(set, c) : m.best > 0 ? L"Best " + Clock(int(m.best + 0.5)) : m.won ? L"Finished" : L"Not finished yet");
    k.scene = FrontScene(set, c);
    k.seed = set * 23 + c * 4 + l + 7;
    k.day = set == 6;
    k.number = l + 1;
    for (int i = 0; i < c; ++i) k.number += FrontLevels(set, i);
}
std::wstring StillToWin(const md::Medals& m) {
    std::vector<std::wstring> v;
    if (!(m.won & md::kFinished)) return L"";
    if (!(m.won & md::kPresents)) v.push_back(L"all presents");
    if (!(m.won & md::kCreatures)) v.push_back(L"all creatures");
    if (!(m.won & md::kInTime)) v.push_back(m.target > 0 ? L"under " + Clock(int(m.target)) : std::wstring(L"the fast time"));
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
    g_view3.limit = m.target > 0 ? "Under " + Utf8(Clock(int(m.target))) : "Under the time";
}
// Makes the words of the screen that shows. Not every frame: when something changed, and twice a second for what is still being made.
void FillFront() {
    fr::View& p = g_view3;
    p.screen = g_front;
    p.about.clear();
    p.more.clear();
    if (g_front == fr::kSets) {
        p.title = "Which levels?";
        static constexpr int scene[fr::kSetCount][2] = { { rendering::banners::kVillage, 3 }, { rendering::banners::kYard, 8 }, { rendering::banners::kPeaks, 5 }, { rendering::banners::kPines, 4 },
                                                         { rendering::banners::kCity, 6 }, { rendering::banners::kRoofs, 7 }, { rendering::banners::kMeadow, 2 } };
        for (int i = 0; i < fr::kSetCount; ++i) {
            const int set = kFrontSets[i];
            auto& k = p.set[i];
            k = {};
            k.name = Utf8(FrontSetName(set));
            k.line = Utf8(FrontSetLine(set));
            k.scene = scene[i][0];
            k.seed = scene[i][1];
            k.day = set == 4 || set == 6;
            for (int c = 0; c < ChaptersIn(set); ++c) { k.done += FrontDone(set, c); k.total += FrontLevels(set, c); }
            if (set == 6 && !FrontReady(set, 0)) k.wait = Utf8(FrontWait(set, 0));
        }
        return;
    }
    if (g_front == fr::kLevels) {
        p.title = Utf8(FrontSetName(g_fSet));
        p.chapters = ChaptersIn(g_fSet);
        p.levels = FrontLevels(g_fSet, g_fChapter);
        p.chosen = g_fChapter;
        for (int c = 0; c < p.chapters; ++c) p.chapter[c] = { Utf8(FrontChapter(g_fSet, c)), FrontDone(g_fSet, c), FrontLevels(g_fSet, c) };
        for (int l = 0; l < p.levels; ++l) FillFrontLevel(p.level[l], g_fSet, g_fChapter, l);
        FillBox(p.focus >= fr::kLevel0 && p.focus < fr::kLevel0 + p.levels ? p.focus - fr::kLevel0 : std::clamp(g_fLevel, 0, p.levels - 1));
        if (p.focus >= fr::kChapter0 && p.focus < fr::kChapter0 + p.chapters) {   // a chapter is looked at: its own words
            const int c = p.focus - fr::kChapter0;
            p.boxTitle = p.chapter[c].name;
            p.box = Utf8(g_fSet == 6 ? stories::kRossoChapters[c] : g_fSet == 0 ? stories::kHdChapters[c] : FrontSetLine(g_fSet));
            p.more.clear();
        }
        return;
    }
    if (g_front == fr::kSettings) { FillSettings(p); return; }
    if (g_front != fr::kGo) return;
    auto& c = Cfg();
    p.title = "Before you go";
    const bool together = gameplay::coop::Active();
    for (int i = 0; i < fr::kChoiceRows; ++i) {
        const auto& from = ch::At(i);
        auto& k = p.choice[i];
        k = {};
        k.label = Utf8(from.label);
        k.now = ch::Get(c, i);
        for (int o = 0; o < from.options; ++o) { k.name.push_back(Utf8(from.option[o].name)); k.line.push_back(Utf8(from.option[o].line)); }
        if (p.focus != fr::kChoice0 + i) continue;
        p.boxTitle = k.label;
        for (int o = 0; o < from.options; ++o) p.about.push_back({ Utf8(std::wstring(from.option[o].name) + L": " + from.option[o].about), o == k.now });
        if (together && i == ch::kCreatures) p.about = { { "Playing together, creatures keep to their path.", true } };
        else if (k.now == ch::kOwn) p.about.push_back({ "Own: you changed a detail of this in Settings.", true });
    }
    if (p.focus == fr::kLook) {
        p.boxTitle = "Model";
        p.about = { { "HD: Santa as the game has him.", !c.plusSuit }, { "Rewrapped: finer cloth, fur and leather, and a smoother shape. Only the looks change.", c.plusSuit } };
    } else if (p.focus == fr::kAnim) {
        p.boxTitle = "Animation";
        for (int i = 0; i < 3; ++i) p.about.push_back({ Utf8(std::wstring(kAnimNames[i]) + L": " + kAnimAbout[i]), i == AnimsNow() });
    } else if (p.focus == fr::kCam) {
        p.boxTitle = "Camera";
        for (int i = 0; i < 3; ++i) p.about.push_back({ Utf8(std::wstring(kCameraNames[i]) + L": " + kCameraAbout[i]), i == CameraNow3() });
    } else if (p.focus == fr::kOriginal) {
        p.boxTitle = "All original";
        p.about = { { "Sets all four choices to Original, and switches off the assists: the game plays as it was released. The camera and Santa's looks stay as you set them.", true } };
    } else if (p.about.empty()) FillBox(g_fLevel);
    p.look = c.plusSuit ? 1 : 0;
    p.anims = AnimsNow();
    p.cam = CameraNow3();
    p.who = c.plusSuit ? rendering::portraits::kSantaPlus : rendering::portraits::kSantaHD;
    FillFrontLevel(p.card, g_fSet, g_fChapter, g_fLevel);
    p.cardLine = Utf8(std::wstring(FrontSetName(g_fSet)) + L" \u00B7 " + FrontChapter(g_fSet, g_fChapter));
    p.start = "Start";
    p.startOff = !p.card.here;
    p.board[0] = "Your own best times and medals are kept.";
    p.board[1] = together ? "Leaderboards do not count together." : g_fSet ? "Leaderboards are for the Original levels." : !ch::AllOriginal(c) ? "Leaderboards count with All original only."
               : core::score_guard::Tainted() ? "Leaderboards count after a new start of the game." : "This run counts for the leaderboards.";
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
    if (c < 0 || c >= ChaptersIn(g_fSet) || c == g_fChapter) return;
    g_fChapter = g_fShown[g_fSet] = c;
    g_fLevel = 0;
    FillFront();
}
void ChooseFrontSet(int set) {
    g_fSet = set;
    int c = g_fShown[set];
    if (c < 0 && Cfg().last_chapter >= 0 && Cfg().last_set == set) { c = Cfg().last_chapter; g_fLevel = Cfg().last_level; }
    else g_fLevel = 0;
    if (c < 0) { c = 0; for (int i = ChaptersIn(set) - 1; i >= 0; --i) if (FrontDone(set, i) < FrontLevels(set, i)) c = i; }   // the first with something left
    g_fChapter = std::clamp(c, 0, ChaptersIn(set) - 1);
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
    UseLevels(set);
    if (id && !rc::StartHard(id)) { PlayMenuSound(4); return false; }
    Log("Play: %s", Narrow(std::wstring(FrontSetName(set)) + L", " + FrontChapter(set, c) + L", " + FrontLevel(set, c, l)).c_str());
    std::string how;
    for (int i = 0; i < ch::kCount; ++i) { const int o = ch::Get(Cfg(), i); how += (i ? ", " : "") + Narrow(ch::At(i).label) + " " + (o < 0 ? std::string("Own") : Narrow(ch::At(i).option[o].name)); }
    Log("Play: %s", how.c_str());
    CloseFront(true);
    NormalizeMasters(Cfg());
    g_frontHold = true;
    PlayMenuSound(0);
    if (StartLevel(id ? rc::kEpisode : c + 1, FrontPlace(set, c, l))) return true;
    Log("Play: %s", "the level could not be started");
    return false;
}
void FrontChange(int f, int dir, int to = -1) {   // a choice: the next option, or the one clicked on
    auto& c = Cfg();
    if (f == fr::kLook) {
        c.plusSuit = to >= 0 ? to == 1 : !c.plusSuit;
    } else if (f == fr::kAnim) {
        SetAnims(to >= 0 ? to : Wrap(AnimsNow() + dir, 3));
    } else if (f == fr::kCam) {
        const int next = to >= 0 ? to : Wrap(CameraNow3() + dir, 3);
        c.first_person = next == 2;
        if (next < 2) c.camera_free = next == 1;
    } else {
        const int i = f - fr::kChoice0, n = ch::At(i).options, now = ch::Get(c, i);
        const int next = to >= 0 ? to : now < 0 ? (dir > 0 ? 0 : n - 1) : (now + dir + n) % n;
        ch::Set(c, i, next);
    }
    NormalizeMasters(c);
    PlayMenuSound(0);
    FillFront();
}
void FrontBack() {
    PlayMenuSound(0);
    if (g_front == fr::kGo) ShowFront(fr::kLevels, fr::kLevel0 + g_fLevel);
    else if (g_front == fr::kLevels) { int at = 0; for (int i = 0; i < fr::kSetCount; ++i) if (kFrontSets[i] == g_fSet) at = i; ShowFront(fr::kSets, fr::kSet0 + at); }
    else CloseFront(true);
}
void FrontPress(int f, int part = -1) {
    if (f >= fr::kSet0 && f < fr::kSet0 + fr::kSetCount) {
        PlayMenuSound(0);
        ChooseFrontSet(kFrontSets[f - fr::kSet0]);
    } else if (f >= fr::kChapter0 && f < fr::kChapter0 + g_view3.chapters) {
        PlayMenuSound(0);
        ChooseFrontChapter(f - fr::kChapter0);
        FrontFocus(fr::kLevel0, false);
    } else if (f >= fr::kLevel0 && f < fr::kLevel0 + g_view3.levels) {
        if (!FrontReady(g_fSet, g_fChapter)) { gameplay::random_chapter::StartHard(FrontId(g_fSet, g_fChapter)); PlayMenuSound(4); FillFront(); return; }   // it is made next
        g_fLevel = f - fr::kLevel0;
        g_fShown[g_fSet] = g_fChapter;
        PlayMenuSound(0);
        ShowFront(fr::kGo, fr::kStart);
    } else if (f == fr::kLook || f == fr::kAnim || f == fr::kCam || f >= fr::kChoice0 && f < fr::kChoice0 + fr::kChoiceRows) FrontChange(f, 1, part);
    else if (f == fr::kOriginal) { ch::SetAllOriginal(Cfg()); NormalizeMasters(Cfg()); PlayMenuSound(0); FillFront(); }
    else if (f == fr::kStart) FrontLaunch(g_fSet, g_fChapter, g_fLevel);
    else if (f == fr::kBack || f == fr::kFootBack) FrontBack();
    else if (f >= fr::kRow0) { ChangeSetting(f, 1, -1); fr::Reveal(g_view3, g_view3.focus - fr::kRow0); }
    else if (f >= fr::kCat0) { PlayMenuSound(0); ChooseCategory(f - fr::kCat0, true); }
}

// The last level played, for Continue. A new save: the first level that is not finished.
void LastLevel(int& set, int& c, int& l) {
    const auto& k = Cfg();
    set = k.last_set; c = k.last_chapter; l = k.last_level;
    if (c >= 0 && c < ChaptersIn(set) && l < FrontLevels(set, c) && FrontReady(set, c)) return;
    set = c = l = 0;
    for (int i = 0; i < 20; ++i) if (!(FrontMedals(0, i / 4, i % 4).won & md::kFinished)) { c = i / 4; l = i % 4; return; }
}
void NoteLevel() {   // a level began: that one is the last
    static int was = -1;
    int e = 0, n = 0;
    if (!game::InLevel() || shooter::Active() || night::Active() || !game::SessionLevel(e, n)) { was = -1; return; }
    namespace rnd = scit::random;
    const int id = e == gameplay::random_chapter::kEpisode ? gameplay::random_chapter::CurrentHard() : 0;
    if ((e == gameplay::random_chapter::kEpisode && !id) || (!id && (e < 1 || e > 5)) || was == e * 100000 + id * 100 + n) return;
    was = e * 100000 + id * 100 + n;
    auto& c = Cfg();
    const int set = !id ? 0 : rnd::IsRosso(id) ? 6 : rnd::IsMachinations(id) ? 5 : rnd::IsHome(id) ? 4 : rnd::IsHard2(id) ? 3 : rnd::IsNewHard(id) ? 1 : 2;
    const int chapter = !id ? e - 1 : set == 6 ? id - rnd::kRosso - 1 : rnd::HardChapterOf(id) - 1, level = n - (set == 6 ? rnd::FirstLevelOf(id) : 1);
    if (chapter < 0 || level < 0 || level > 3 || (c.last_set == set && c.last_chapter == chapter && c.last_level == level)) return;
    c.last_set = set; c.last_chapter = chapter; c.last_level = level;
    core::PluginMain::Instance().SaveConfig();
}

// The main menu: its buttons in the order they stand in, and the last level's name under Continue.
void DressMain() {
    void* w = nullptr;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    if (!desk || !game::WindowVisible(game::kDeskMainMenu) || !game::ReadPtr(desk + game::kDeskMainMenu, w) || !w || g_mainNames.empty()) return;
    static void* dressed = nullptr;
    static double next = 0;
    auto* p = static_cast<uint8_t*>(w);
    const auto at = [](const char* name) { for (size_t i = 0; i < g_mainNames.size(); ++i) if (!strcmp(g_mainNames[i], name)) return int(i); return -1; };
    if (dressed != w) {
        dressed = w;
        next = 0;
        std::vector<int> order;
        for (const char* n : { "GoOn", "NewGame", "Coop", "Options", "Leaderboards", "Help", "Credits", "QuitGame" }) if (at(n) >= 0) order.push_back(at(n));
        WinGrid(p, order, true);
    }
    if (Now() < next || at("GoOnInfo") < 0) return;
    next = Now() + 0.5;
    int set = 0, c = 0, l = 0;
    LastLevel(set, c, l);
    WinText(p, at("GoOnInfo"), std::to_wstring(c + 1) + L"-" + std::to_wstring(l + 1) + L"  " + FrontLevel(set, c, l));
}

bool OpenFront(int screen) {
    if (g_front) return true;
    if (!g_available || g_open || !game::Desk() || game::InLevel()) return false;
    SetGameMenusEnabled(false);
    g_frontAt = Now();
    rendering::portraits::Warm();
    if (screen == fr::kSets) {
        int at = 0;
        for (int i = 0; i < fr::kSetCount; ++i) if (Cfg().last_chapter >= 0 && kFrontSets[i] == Cfg().last_set) at = i;
        ShowFront(fr::kSets, fr::kSet0 + at);
    }
    return true;
}

#include "menu/front_settings.inc"

// Every frame: the pointer, the keys and the pad.
void FrontFrame() {
    if (g_frontHold && !g_front && !FrontKeysDown()) g_frontHold = false;
    if (!g_front) return;
    const bool settings = g_front == fr::kSettings;
    if (settings ? game::InLevel() != g_setPause || (g_setPause && !game::WindowVisible(game::kDeskPauseMenu)) : game::InLevel()) { CloseFront(settings); return; }   // a co-op partner started one, or went on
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
        if (to == f && x && (f == fr::kLook || f == fr::kAnim || f == fr::kCam || f >= fr::kChoice0 && f < fr::kChoice0 + fr::kChoiceRows)) FrontChange(f, x);
        else if (to != f) {
            if (g_front == fr::kLevels && to >= fr::kChapter0 && to < fr::kChapter0 + fr::kChapterMost) ChooseFrontChapter(to - fr::kChapter0);
            FrontFocus(to, true);
        }
    }
    if (g_front == fr::kLevels && (hit[kPrev] || hit[kNext])) {
        const int n = ChaptersIn(g_fSet);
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
    if (cmd == 0x44) return OpenSettings(kSetControls);   // Controls in the pause menu
    if (cmd == kCmdNewGame) return OpenFront(fr::kSets);
    if (cmd == kCmdGoOn) {
        int set = 0, c = 0, l = 0;
        LastLevel(set, c, l);
        FrontLaunch(set, c, l);
        return true;
    }
    return false;
}

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=front<screen>-<focus>, "front3-301".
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
    c.plusSuit = GetEnvironmentVariableA("SCIT_UI_LOOK", nullptr, 0) > 0;
    char suit[4]{};
    c.suit_colour = GetEnvironmentVariableA("SCIT_UI_SUIT", suit, sizeof suit) ? std::clamp(atoi(suit), 0, 8) : 0;
    char set[4]{};
    g_fSet = GetEnvironmentVariableA("SCIT_UI_SET", set, sizeof set) ? std::clamp(atoi(set), 0, 6) : 0;
    g_fChapter = 1;
    g_fLevel = 1;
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
    if (g_front == fr::kSets) for (int i = 0; i < fr::kSetCount; ++i) { static constexpr int done[] = { 9, 4, 2, 5, 0, 3, 1 }; g_view3.set[i].done = done[i]; }
    static constexpr int medals[4] = { 15, 3, 1, 0 };
    static const char* const best[4] = { "Best 1:12", "Best 2:07", "Best 2:41", "Not finished yet" };
    if (g_front == fr::kLevels) for (int i = 0; i < g_view3.levels; ++i) if (g_view3.level[i].here) { g_view3.level[i].medals = medals[i]; g_view3.level[i].line = best[i]; }
    if (g_front == fr::kGo && g_view3.about.empty()) g_view3.more = "Still to win: all creatures and under 1:45.";
    return true;
}
