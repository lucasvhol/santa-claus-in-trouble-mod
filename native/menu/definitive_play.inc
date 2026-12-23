// The Definitive edition's way into a level (included in native_menu.cpp). New Game: four games on banners. A banner opens Levels: the
// game's chapters on the left, the chosen one's levels as banners beside them. A level opens Play: the hero in one large square,
// standing in that level's country, his versions below it, four settings beside him, and Start. The buttons are the game's own elements with nothing written on them; the overlay draws
// the banners over them (PlayScreen, OverlayRenderer::DrawPlay, rendering/banners.hpp).
// Characters is made the same way: the five heroes move on cards of their own, and one look is chosen for each of the two.

// The games by their chapter_levels number, as the banners stand. 8, Santa Claus in Trouble... Again, needs no files of its own: its twelve
// levels are the HD game's second, third and fifth chapter (compared piece by piece with the older game), so its records are theirs.
constexpr int kGameSets[kCards] = { 0, 7, 8, 6 };
int CardOf(int set) { for (int i = 0; i < kCards; ++i) if (kGameSets[i] == set) return i; return 0; }
int HdChapter(int set, int ch) { static constexpr int again[3] = { 1, 2, 4 }; return set == 8 ? again[std::clamp(ch, 0, 2)] : ch; }

std::wstring OldName(int n) { return stories::kOld[std::clamp(n - 1, 0, 9)].name; }

int ChaptersOf(int set) { return set == 6 ? 6 : set == 7 || set == 8 ? 3 : 5; }
int LevelsOf(int set, int ch) {
    if (set == 7) return ch == 2 ? 2 : 4;
    return set == 6 ? 5 - scit::random::FirstLevelOf(scit::random::kRosso + 1 + ch) : 4;
}
int LevelCount(int set) { int n = 0; for (int c = 0; c < ChaptersOf(set); ++c) n += LevelsOf(set, c); return n; }
int SlotOf(int set, int ch, int l) { return set == 6 ? scit::random::FirstLevelOf(scit::random::kRosso + 1 + ch) + l : l + 1; }
std::wstring ChapterName(int set, int ch) {
    if (set == 6) return gameplay::random_chapter::HardChapterName(scit::random::kRosso + 1 + ch);
    if (set == 7) return stories::kOldChapters[std::clamp(ch, 0, 2)].name;
    const std::wstring* s = GameString(kStrChapter1 + uint32_t(HdChapter(set, ch)));
    static const wchar_t* const plain[] = { L"Prologue", L"Nasty Woods", L"Frosty Heights", L"Snowy Roofs", L"Modern Times" };
    return s ? *s : std::wstring(plain[std::clamp(HdChapter(set, ch), 0, 4)]);
}
std::wstring LevelName(int set, int ch, int l) {
    if (set == 6) return gameplay::random_chapter::HardStageName(scit::random::kRosso + 1 + ch, SlotOf(set, ch, l));
    if (set == 7) return OldName(ch * 4 + l + 1);
    return stories::kHd[std::clamp(HdChapter(set, ch) * 4 + l, 0, 19)].name;
}
std::wstring LevelStory(int set, int ch, int l) {
    if (set == 6) return stories::kRosso[std::clamp(ch, 0, 5)][std::clamp(SlotOf(set, ch, l) - 1, 0, 3)];
    return set == 7 ? stories::kOld[std::clamp(ch * 4 + l, 0, 9)].story : stories::kHd[std::clamp(HdChapter(set, ch) * 4 + l, 0, 19)].story;
}
std::wstring ChapterStory(int set, int ch) {
    return set == 6 ? stories::kRossoChapters[std::clamp(ch, 0, 5)] : set == 7 ? stories::kOldChapters[std::clamp(ch, 0, 2)].story : stories::kHdChapters[std::clamp(HdChapter(set, ch), 0, 4)];
}
// What its banner is painted with, and where things stand on it.
int SceneOf(int set, int ch) {
    namespace b = rendering::banners;
    static constexpr int hd[5] = { b::kVillage, b::kWoods, b::kPeaks, b::kRoofs, b::kCity }, old[3] = { b::kYard, b::kStumps, b::kVillage },
                         rosso[6] = { b::kMeadow, b::kPines, b::kGiants, b::kRuins, b::kBeans, b::kEggs };
    return set == 6 ? rosso[std::clamp(ch, 0, 5)] : set == 7 ? old[std::clamp(ch, 0, 2)] : hd[std::clamp(HdChapter(set, ch), 0, 4)];
}
int SeedOf(int set, int ch, int l) { return (set == 7 ? 40 : 0) + HdChapter(set, ch) * 4 + l + 1; }
bool DayIn(int set) { return set == 6 ? Cfg().rosso_sky : Cfg().santa_sky; }
bool GameHere(int set) { return set != 6 || gameplay::random_chapter::HardStatus(scit::random::kRosso + 1) == L"Ready"; }

// The game's own save knows every level that was finished: a tree of chapter << 8 | level (Rosso's chapters by their numbers, see
// heroes.cpp) with the most points and the best time. Seconds, 0 = never finished.
int BestSeconds(int set, int ch, int l) {
    const int level = set == 7 ? ch * 4 + l + 1 : SlotOf(set, ch, l), chapter = set == 7 ? 0 : set == 6 ? scit::random::kRosso + 1 + ch : HdChapter(set, ch) + 1;
    const uint16_t key = uint16_t(chapter << 8 | level);
    const uint8_t* session = game::Session();
    if (!session) return 0;
    __try {
        const auto* profile = *reinterpret_cast<const uint8_t* const*>(session);
        if (!profile) return 0;
        const auto* head = *reinterpret_cast<const uint8_t* const*>(profile + 0x78);
        const auto* n = head ? *reinterpret_cast<const uint8_t* const*>(head + 4) : nullptr;
        for (int guard = 0; n && !n[0x0D] && guard < 64; ++guard) {
            const uint16_t k = *reinterpret_cast<const uint16_t*>(n + 0x10);
            if (k == key) return std::max(1, *reinterpret_cast<const int*>(n + 0x18));
            n = *reinterpret_cast<const uint8_t* const*>(n + (k < key ? 8 : 0));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}
int FinishedOf(int set, int ch) { int n = 0; for (int l = 0; l < LevelsOf(set, ch); ++l) n += BestSeconds(set, ch, l) > 0 ? 1 : 0; return n; }
std::wstring Clock(int s) { wchar_t b[24]; swprintf_s(b, L"%d:%02d", s / 60, s % 60); return b; }

int g_chosen = 0, g_level = 0;             // the chapter whose levels show, and the level Play is about
int g_lastChapter[kCards] = { -1, -1, -1, -1 };
PlayDraw g_play;                           // what the overlay draws; the words are made once a Refresh

bool PlayPage() { return core::kDefinitive && g_view == View::Page && g_cat == kNewGameGroup; }   // the last step: who, how, Start
bool CastPage() { return core::kDefinitive && g_view == View::Page && g_cat == 0; }
bool g_lobbyFromMain = false;              // Back closes it (else: the list of Settings)
constexpr int kLobbyGroup = 5;
bool LobbyPage() { return core::kDefinitive && g_view == View::Page && g_cat == kLobbyGroup && !wcscmp(Pages()[size_t(g_page)].name, L"Co-op"); }
bool PlayViews() { return PlayPage() || CastPage() || LobbyPage() || g_view == View::Levels || g_view == View::Games; }

void FillGames() {
    g_play = PlayDraw{};
    g_play.screen = 1;
    static constexpr int seed[kCards] = { 3, 47, 11, 2 };
    for (int i = 0; i < kCards; ++i) {
        const int set = kGameSets[i];
        auto& k = g_play.card[i];
        k.name = Utf8(SetName(set));
        k.here = GameHere(set);
        k.scene = i == 2 ? int(rendering::banners::kPeaks) : SceneOf(set, 0);
        k.seed = seed[i];
        k.day = DayIn(set);
        k.total = LevelCount(set);
        for (int c = 0; c < ChaptersOf(set); ++c) k.done += FinishedOf(set, c);
        k.line = Utf8(!k.here ? std::wstring(L"Not imported yet") : k.done ? std::to_wstring(k.done) + L" of " + std::to_wstring(k.total) + L" levels finished"
                                                                        : std::to_wstring(k.total) + L" levels");
    }
}
// Characters: Santa's three looks and Rosso's two, by santa_look (0-2) and rosso_look (3-4).
const wchar_t* const kCastNames[kCast] = { L"Santa 2002", L"Santa HD", L"Santa Remake", L"Rosso 2004", L"Rosso Remake" };
bool CastHere(int i) {
    namespace he = gameplay::heroes;
    return i == 0 ? he::Here(he::kClassicSanta) : i < 3 || he::Here(he::kRosso);
}
bool CastChosen(int i) { return i < 3 ? Cfg().santa_look == i : Cfg().rosso_look == i - 3; }
int CastAt() { return Cfg().hero == 2 && CastHere(3) ? 3 + std::clamp(Cfg().rosso_look, 0, 1) : std::clamp(Cfg().santa_look, 0, 2); }
// Play: the hero who will go. "Original" (hero 0) is each game's own, so choosing him leaves the other game's hero alone.
int OwnHero() { return Cfg().chapter_levels == 6 ? 2 : 1; }
int PickNow() {
    const int who = Cfg().hero ? Cfg().hero : OwnHero();
    return who == 2 && CastHere(3) ? 3 + std::clamp(Cfg().rosso_look, 0, 1) : std::clamp(Cfg().santa_look, 0, 2);
}
void FillLevel(PlayDraw::Level& k, int set, int ch, int l) {
    const int best = BestSeconds(set, ch, l);
    k.name = Utf8(LevelName(set, ch, l));
    k.done = best > 0;
    k.line = best > 0 ? Utf8(Clock(best)) : std::string();
    k.scene = SceneOf(set, ch);
    k.seed = SeedOf(set, ch, l);
    k.day = DayIn(set);
    k.number = l + 1;
    for (int c = 0; c < ch; ++c) k.number += LevelsOf(set, c);
}
// Play's hero: Santa or Rosso, and which of his versions (santa_look, rosso_look).
int WhoNow() { return PickNow() < 3 ? 1 : 2; }
int VersionsOf(int who) { return who == 1 ? 3 : 2; }
void FillPick() {
    static const wchar_t* const kVersions[2][3] = { { L"2002", L"HD", L"Remake" }, { L"2004", L"Remake", L"" } };
    const int set = Cfg().chapter_levels, who = WhoNow(), first = who == 1 ? 0 : 3;
    g_play = PlayDraw{};
    g_play.screen = 4;
    g_play.game = CardOf(set);
    FillLevel(g_play.level[0], set, g_chosen, g_level);
    auto& h = g_play.hero;
    h.name = who == 1 ? "Santa" : "Rosso";
    h.who = PickNow();
    h.version = h.who - first;
    for (int i = 0; i < VersionsOf(who); ++i) { h.versions.push_back(Utf8(kVersions[who - 1][i])); h.have.push_back(CastHere(first + i)); }
    auto& rows = Pages()[size_t(g_page)].rows;
    for (int i = 0; i < kPlayRows && i < int(rows.size()); ++i) { g_play.option[i].label = Utf8(rows[size_t(i)].label); g_play.option[i].value = Utf8(rows[size_t(i)].value()); }
}
// The box beside the hero: what the thing looked at does; on Start (and on nothing at all) the level's own story.
void PickStory(PlayDraw& d, int f) {
    static const wchar_t* const kSays[kCast] = { L"The Santa of the first game, from your own copy of it.", L"Santa as in the HD game.",
                                                 L"The HD Santa with finer cloth, fur and leather, and a smoother shape.", L"Rosso as in his own game.",
                                                 L"Rosso with four times the detail: round where he was angular, and a sharper picture on him." };
    const auto& rows = Pages()[size_t(g_page)].rows;
    const int who = PickNow();
    if (f == kPick0) {
        d.storyTitle = d.hero.name;
        d.story = Utf8(!CastHere(3) ? L"Rosso is not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble."
                                    : who < 3 ? L"He came for the presents, and he runs for the vegetables too. Left or right: Rosso goes instead."
                                              : L"A rabbit in a hurry, in the snow as well. Left or right: Santa goes instead.");
    } else if (f == kPick0 + 1) {
        d.storyTitle = Utf8(kCastNames[who]);
        d.story = Utf8(who < 3 && !CastHere(0) ? std::wstring(kSays[who]) + L" 2002 is not imported yet: run definitive-import.exe with your copy of that game." : std::wstring(kSays[who]));
    } else if (f >= kOpt0 && f < kOpt0 + kPlayRows && f - kOpt0 < int(rows.size())) {
        const Row& r = rows[size_t(f - kOpt0)];
        d.storyTitle = Utf8(r.label);
        d.story = r.help ? Utf8(r.help()) : std::string();
    } else {
        d.storyTitle = d.level[0].name;
        d.story = Utf8(LevelStory(Cfg().chapter_levels, g_chosen, g_level));
    }
}
void OpenPreviewPlay() { for (size_t i = 0; i < Pages().size(); ++i) if (!wcscmp(Pages()[i].name, L"Play")) g_page = int(i); }   // for the developer pictures
// With the mouse, a click goes on, and only one on the left arrow goes back. dir: what the game made of a key or the pad.
int PlayDir(int dir) {
    Place p;
    float x = 0, y = 0;
    return FocusDesk() || !WindowPlace(p) || !MouseIn(p, x, y) ? dir : x >= kOptValue - 10.f && x < kOptValue + 40.f ? -1 : 1;
}
void SetHero(int i) {   // as portraits::Who counts
    auto& c = Cfg();
    if (i < 3) { c.santa_look = i; c.plusSuit = i == 2; }
    else c.rosso_look = i - 3;
    const int who = i < 3 ? 1 : 2;
    c.hero = who == OwnHero() ? 0 : who;
    PlayMenuSound(3);
    Refresh();
}
void PressPick(int cmd) {   // 0, 1: the hero, back or on; 2, 3: his version
    if (!PlayPage() || cmd < 0 || cmd >= 2 * kPicks) return;
    const int who = WhoNow(), first = who == 1 ? 0 : 3, n = VersionsOf(who), now = PickNow() - first;
    if (cmd < 2) {   // there are two of them: either way is the other one
        const int other = who == 1 ? 3 + std::clamp(Cfg().rosso_look, 0, 1) : std::clamp(Cfg().santa_look, 0, 2);
        if (CastHere(other)) SetHero(other); else PlayMenuSound(4);
        return;
    }
    int to = now;
    Place p;
    float x = 0, y = 0;
    const UnitBox b = PickBox(1);
    if (!FocusDesk() && WindowPlace(p) && MouseIn(p, x, y)) for (to = 0; to + 1 < n && x >= b.x + b.w * VersionEdge(n, to + 1);) ++to;   // the one clicked
    else do to = (to + (cmd & 1 ? 1 : n - 1)) % n; while (!CastHere(first + to) && to != now);
    if (!CastHere(first + to)) { PlayMenuSound(4); return; }
    SetHero(first + to);
}
void RefreshCast() {
    g_play = PlayDraw{};
    g_play.screen = 3;
    for (int i = 0; i < kCast; ++i) {
        auto& k = g_play.cast[i];
        k.name = Utf8(kCastNames[i]);
        k.here = CastHere(i);
        k.chosen = k.here && CastChosen(i);
        k.line = Utf8(!k.here ? L"Not imported yet" : k.chosen ? (i < 3 ? L"Your Santa" : L"Your Rosso") : L"");
    }
}
void PressCast(int i) {
    if (!CastPage() || i < 0 || i >= kCast) return;
    if (!CastHere(i)) { PlayMenuSound(4); return; }
    auto& c = Cfg();
    if (i < 3) { c.santa_look = i; c.plusSuit = i == 2; }
    else c.rosso_look = i - 3;
    PlayMenuSound(0);
    Refresh();
}
// Co-op's lobby: who is here, and one button that says what comes next.
enum class LobbyGo { Invite, Cancel, Choose, Wait, Partner, Resume, Nothing };
LobbyGo LobbyNow() {
    namespace co = gameplay::coop;
    if (!co::Available()) return LobbyGo::Nothing;
    if (co::Active()) return game::InLevel() ? co::CanGoToPartner() ? LobbyGo::Partner : LobbyGo::Resume : co::Leading() ? LobbyGo::Choose : LobbyGo::Wait;
    return co::SessionState() ? LobbyGo::Cancel : co::CanSteamInvite() ? LobbyGo::Invite : LobbyGo::Nothing;
}
void FillLobby() {
    namespace co = gameplay::coop;
    g_play = PlayDraw{};
    g_play.screen = 5;
    const int state = co::SessionState();
    const bool on = co::Active(), lead = on && co::Leading();
    const std::string them = co::PartnerName().empty() ? std::string("your friend") : co::PartnerName();
    auto& me = g_play.seat[0];
    auto& you = g_play.seat[1];
    me.name = co::MyName();
    me.who = PickNow();
    me.lead = lead;
    me.line = lead ? "You lead: you pick the level" : "Ready";
    if (on) {
        you.name = them;
        you.who = std::max(0, co::PartnerCast() < 0 ? 1 : co::PartnerCast());
        you.lead = !lead;
        you.line = co::PartnerInLevel() ? "In a level" : lead ? "Ready" : "Leads: picks the level";
    } else {
        you.name = state ? them : "Nobody yet";
        you.line = state == 1 ? "Connecting..." : state == 2 ? "Joining their game..." : !co::Available() ? "Steam is not available" : "Invite a friend, or let one join you";
    }
    switch (LobbyNow()) {
    case LobbyGo::Invite: g_play.goText = "Invite a Friend"; break;
    case LobbyGo::Cancel: g_play.goText = "Cancel"; break;
    case LobbyGo::Choose: g_play.goText = "Choose a Level"; break;
    case LobbyGo::Wait: g_play.goText = "Waiting for " + them; g_play.goOff = true; break;
    case LobbyGo::Partner: g_play.goText = "Go to " + them; break;
    case LobbyGo::Resume: g_play.goText = "Back to the Game"; break;
    default: g_play.goText = "Invite a Friend"; g_play.goOff = true;
    }
}
void PressLobby() {
    namespace co = gameplay::coop;
    const LobbyGo what = LobbyNow();
    PlayMenuSound(what == LobbyGo::Wait || what == LobbyGo::Nothing ? 4 : 0);
    switch (what) {
    case LobbyGo::Invite: co::SteamInvite(); break;
    case LobbyGo::Cancel: co::Leave(); Refresh(); break;
    case LobbyGo::Choose: CoopChoose(); break;
    case LobbyGo::Partner: co::GoToPartner(); Close(true); break;
    case LobbyGo::Resume: Close(true); break;
    default: break;
    }
}
void FocusOn(int elem);
void OpenLobby() {
    g_lobbyFromMain = true;
    OpenGroup(kLobbyGroup);
    FocusOn(kGo);
}
// What both screens of banners show round them.
void OwnScreen(std::vector<int>& order, const std::wstring& title) {
    order.push_back(kBack);
    ShowElem(kBack, true);
    SetText(kBack, L"Back");
    ShowElem(kTitle, true);
    SetText(kTitle, title);
    ShowElem(kNote, true);
    SetNote();
    WriteGrid(order);
    g_helpFor = -2;
}
void RefreshGames() {
    for (int i = 0; i < kElems; ++i) ShowElem(i, false);
    FillGames();
    std::vector<int> order;
    for (int i = 0; i < kCards; ++i) { ShowElem(kCard0 + i, true); order.push_back(kCard0 + i); }
    const std::wstring* s = GameString(kStrNewGame);
    OwnScreen(order, CanChooseForBoth() ? std::wstring(L"Which game, for both of you?") : s ? *s : std::wstring(L"New Game"));
}
void FillLevels(int set) {
    g_play = PlayDraw{};
    g_play.screen = 2;
    g_play.game = CardOf(set);
    g_play.chapters = ChaptersOf(set);
    for (int c = 0; c < g_play.chapters; ++c) {
        auto& k = g_play.chapter[c];
        k.name = Utf8(ChapterName(set, c));
        k.total = LevelsOf(set, c);
        k.done = FinishedOf(set, c);
        k.chosen = c == g_chosen;
        k.extra = set == 6 && c == 5;
    }
    g_play.levels = LevelsOf(set, g_chosen);
    for (int l = 0; l < g_play.levels; ++l) FillLevel(g_play.level[l], set, g_chosen, l);
}
void RefreshLevels() {
    const int set = Cfg().chapter_levels;
    g_chosen = std::clamp(g_chosen, 0, ChaptersOf(set) - 1);
    for (int i = 0; i < kElems; ++i) ShowElem(i, false);
    FillLevels(set);
    std::vector<int> order;
    for (int c = 0; c < g_play.chapters; ++c) { ShowElem(kChap0 + c, true); order.push_back(kChap0 + c); }
    for (int l = 0; l < g_play.levels; ++l) { ShowElem(kLvl0 + l, true); order.push_back(kLvl0 + l); }
    OwnScreen(order, SetName(set));
}
void FocusOn(int elem) { g_lastFocus = elem; FocusElem(elem); }
void OpenPlay() {   // New Game: the four games
    g_view = View::Games;
    RefreshGames();
    FocusOn(kCard0 + CardOf(Cfg().chapter_levels));
}
// The levels of the game that is set: on the chapter played last, else the first with something left to finish.
void OpenLevels(int chapter = -1) {
    const int set = Cfg().chapter_levels, card = CardOf(set);
    if (chapter < 0) chapter = g_lastChapter[card];
    if (chapter < 0) {
        chapter = 0;
        for (int c = ChaptersOf(set) - 1; c >= 0; --c) if (FinishedOf(set, c) < LevelsOf(set, c)) chapter = c;
    }
    g_chosen = chapter;
    g_view = View::Levels;
    RefreshLevels();
    FocusOn(kChap0 + g_chosen);
}
void PickChapter(int c) {
    if (c == g_chosen || c < 0 || c >= ChaptersOf(Cfg().chapter_levels)) return;
    g_chosen = c;
    g_lastChapter[CardOf(Cfg().chapter_levels)] = c;
    RefreshLevels();
}
void PressCard(int i) {
    if (g_view != View::Games || i < 0 || i >= kCards) return;
    if (g_checkStart) { g_checkStart = 0; Close(true); GameCommand(8, 1); return; }   // the developer check: the pause menu's Quit
    if (!GameHere(kGameSets[i])) { PlayMenuSound(4); return; }
    UseLevels(kGameSets[i]);
    PlayMenuSound(0);
    OpenLevels();
}
// A level was chosen: who goes, and how. The focus is on Start, so a second press is enough.
void PressLevel(int l) {
    const int set = Cfg().chapter_levels;
    if (g_view != View::Levels || l < 0 || l >= LevelsOf(set, g_chosen)) return;
    g_level = l;
    g_lastChapter[CardOf(set)] = g_chosen;
    PlayMenuSound(0);
    OpenGroup(kNewGameGroup);
    FocusOn(kGo);
}
// Back from Play: the levels again, on the one it was about.
void BackToLevels() { const int l = g_level; OpenLevels(g_chosen); FocusOn(kLvl0 + l); }
// One of the ten levels of 2002. The game's Classic Mode command starts its session (chapter 0) at the first; the level is only
// read after this, so the session can still say another one.
bool StartOld(int n) {
    uint8_t* s = nullptr;
    if (!g_realCmd || !game::Desk() || n < 1 || n > 10) return false;
    g_fromSets = false;
    gameplay::heroes::Asked(1);
    __try {
        g_realCmd(game::Desk(), nullptr, 0, kCmdClassic, 0);
        s = game::Session();
        if (!s || *reinterpret_cast<uint32_t*>(s + game::kSessLevel) != 0x10000u) return false;
        for (uint32_t at : { 0x0Cu, 0x10u, game::kSessLevel }) *reinterpret_cast<uint32_t*>(s + at) = uint32_t(n) << 16;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void PressGo() {
    namespace rc = gameplay::random_chapter;
    if (LobbyPage()) { PressLobby(); return; }
    const int set = Cfg().chapter_levels, l = g_level;
    if (!PlayPage() || l < 0 || l >= LevelsOf(set, g_chosen)) return;
    const int id = scit::random::kRosso + 1 + g_chosen;
    if (set == 6 && !rc::StartHard(id)) { PlayMenuSound(4); return; }   // (it says why on the screen)
    Log("Play: %s", Narrow(std::wstring(SetName(set)) + L", " + ChapterName(set, g_chosen) + L", " + LevelName(set, g_chosen, l)).c_str());
    Close(true);
    const bool ok = set == 7 ? StartOld(g_chosen * 4 + l + 1) : StartLevel(set == 6 ? rc::kEpisode : HdChapter(set, g_chosen) + 1, SlotOf(set, g_chosen, l));
    if (!ok) Log("Play: %s", "the level could not be started");
}
bool PlayCommand(int cmd) {
    if (cmd >= kCmdCard && cmd < kCmdCard + kCards) PressCard(cmd - kCmdCard);
    else if (cmd >= kCmdCast && cmd < kCmdCast + kCast) PressCast(cmd - kCmdCast);
    else if (cmd >= kCmdPick && cmd < kCmdPick + 2 * kPicks) PressPick(cmd - kCmdPick);
    else if (cmd == kCmdGo) PressGo();
    else if (cmd >= kCmdLevel && cmd < kCmdLevel + kLevelCards) PressLevel(cmd - kCmdLevel);
    else if (cmd >= kCmdChapterRow && cmd < kCmdChapterRow + kChapterRows) {
        if (g_view != View::Levels) return true;
        const int c = cmd - kCmdChapterRow;
        const bool keys = FocusDesk() != nullptr;
        PickChapter(c);
        if (keys) FocusOn(kLvl0);   // on to its levels
        PlayMenuSound(0);
    } else return false;
    return true;
}

// Keys and pad: every step is made here (the elements stand too far apart in the game's focus grid for its own).
int PlayStep(int f, int dx, int dy) {
    if (g_view == View::Games) {
        const int card = kCard0 + CardOf(Cfg().chapter_levels);
        if (f >= kCard0 && f < kCard0 + kCards) return dy > 0 && f == kCard0 + kCards - 1 ? kBack : std::clamp(f + dy, kCard0, kCard0 + kCards - 1);
        return f == kBack && dy < 0 ? kCard0 + kCards - 1 : f == kBack ? f : card;
    }
    if (PlayPage()) {   // one line down: the hero, his version, the settings, then Back and Start. Left and right change what one is on.
        if (f == kGo || f == kBack) return dy < 0 ? kGo - 1 : dx < 0 ? kBack : dx > 0 ? kGo : f;
        return f < kPick0 || f > kGo ? kGo : dx ? f : std::max(f + dy, kPick0);
    }
    if (LobbyPage()) {   // the rows that show (not always the same), then Back and the button
        const int r0 = kValue0 + kPlayRow, last = r0 + std::max(1, int(g_shown.size())) - 1;
        if (f == kGo || f == kBack) return dy < 0 ? last : dx < 0 ? kBack : dx > 0 ? kGo : f;
        if (dx) return f;
        if (f >= r0 && f < kValue0 + kNativeRows) return dy > 0 ? (f >= last ? kGo : f + 1) : std::max(r0, f - 1);
        return kGo;
    }
    if (CastPage()) {
        const int r0 = kValue0 + kCastRow, last = r0 + kCastRows - 1;
        if (f >= kCast0 && f < kCast0 + kCast) return dx ? std::clamp(f + dx, kCast0, kCast0 + kCast - 1) : dy > 0 ? r0 : f;
        if (dx) return f;
        if (f >= r0 && f <= last) return dy > 0 ? (f == last ? kBack : f + 1) : f == r0 ? kCast0 + CastAt() : f - 1;
        return f == kBack && dy < 0 ? last : f;
    }
    const int set = Cfg().chapter_levels, chapters = ChaptersOf(set), n = LevelsOf(set, g_chosen);
    if (f >= kChap0 && f < kChap0 + kChapterRows) {
        if (dx) return dx > 0 ? kLvl0 + std::min(n - 1, (f - kChap0) * 2 / 3) : f;   // the banner beside it
        const int c = f - kChap0 + dy;
        return c < 0 ? f : c >= chapters ? kBack : kChap0 + c;
    }
    if (f >= kLvl0 && f < kLvl0 + kLevelCards) {
        if (dx) return dx < 0 ? kChap0 + g_chosen : f;
        const int l = f - kLvl0 + dy;
        return l < 0 ? f : l >= n ? kBack : kLvl0 + l;
    }
    return f == kBack && dy < 0 ? kChap0 + g_chosen : f;
}
void PlayKeys() {
    static int heldX = 0, heldY = 0;
    static double repeatAt = 0;
    const WORD pad = g_pad.load();
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool keys = pid == GetCurrentProcessId();
    const SHORT lx = g_stickX.load(), ly = g_stickY.load();
    const auto dir = [](bool less, bool more) { return less == more ? 0 : more ? 1 : -1; };
    int x = dir((pad & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -16000 || (keys && g_keyLeft.load()), (pad & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 16000 || (keys && g_keyRight.load()));
    const int y = dir((pad & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || (keys && g_keyUp.load()), (pad & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || (keys && g_keyDown.load()));
    if (y) x = 0;
    bool fire = false;
    if (x != heldX || y != heldY) { heldX = x; heldY = y; fire = x || y; repeatAt = Now() + 0.42; }
    else if ((x || y) && Now() >= repeatAt) { fire = true; repeatAt = Now() + 0.14; }
    if (!fire || !g_open || !PlayViews() || Now() - g_openedAt < 0.15) return;
    int f = FocusedElem();
    if (f < 0) f = g_view == View::Games ? kCard0 : PlayPage() || LobbyPage() ? kGo : CastPage() ? kCast0 : kChap0 + g_chosen;
    const int to = PlayStep(f, x, y);
    if (to == f) return;
    if (g_view == View::Levels && to >= kChap0 && to < kChap0 + kChapterRows && to - kChap0 != g_chosen) PickChapter(to - kChap0);
    FocusOn(to);
    g_helpFor = -2;
    PlayMenuSound(3);
}

std::wstring PlayHelp(int f) {
    const int set = Cfg().chapter_levels;
    if (g_view == View::Games && f >= kCard0 && f < kCard0 + kCards) {
        const int s = kGameSets[f - kCard0];
        return GameHere(s) ? std::wstring(SetInfo(s)) : L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble.";
    }
    if (LobbyPage()) {
        switch (LobbyNow()) {
        case LobbyGo::Invite: return L"Opens Steam's friends list. Your friend accepts, and their game starts and joins you here.";
        case LobbyGo::Cancel: return L"Stops waiting for your friend.";
        case LobbyGo::Choose: return L"Everyone here? Pick the game and the level. When you press Start, your friend's game goes there too.";
        case LobbyGo::Wait: return L"Nothing to do now: when they start a level, your game goes there too.";
        case LobbyGo::Partner: return L"To where your friend is in this level.";
        case LobbyGo::Resume: return L"You are playing together.";
        default: return gameplay::coop::Available() ? L"The Steam overlay is off. Turn it on to invite, or your friend picks Join Game on you in Steam." : L"Co-op needs Steam running.";
        }
    }
    if (CastPage() && f >= kCast0 && f < kCast0 + kCast) {
        const int i = f - kCast0;
        if (!CastHere(i)) return i ? L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble."
                                   : L"Not imported yet: run definitive-import.exe with your copy of the 2002 game.";
        static const wchar_t* const kSays[kCast] = { L"The Santa of the first game, from your own copy of it.", L"Santa as in the HD game.",
                                                     L"The HD Santa with finer cloth, fur and leather, and a smoother shape.", L"Rosso as in his own game.",
                                                     L"Rosso with four times the detail: round where he was angular, and a sharper picture on him." };
        return kSays[i];
    }
    if (g_view != View::Levels) return L"";
    // Finished or not, and in what time, is on the banners: here it says what waits there.
    if (f >= kLvl0 && f < kLvl0 + kLevelCards && f - kLvl0 < LevelsOf(set, g_chosen)) return LevelStory(set, g_chosen, f - kLvl0);
    return ChapterStory(set, f >= kChap0 && f < kChap0 + ChaptersOf(set) ? f - kChap0 : g_chosen);
}

// The 2002 level being played, 1-10 (0: another one, or none).
int OldLevelNow() {
    const uint8_t* s = game::Session();
    uint32_t classic = 0, v = 0;
    if (!core::kDefinitive || !s || !game::ReadU32(s + game::kSessClassic, classic) || (classic & 0xFF) != 1 || !game::ReadU32(s + game::kSessLevel, v)) return 0;
    const int n = int(v >> 16);
    return (v & 0xFFFF) == 0 && n >= 1 && n <= 10 ? n : 0;
}
std::wstring HdNameNow() {
    int e = 0, l = 0;
    if (!core::kDefinitive || OldLevelNow() || gameplay::random_chapter::CurrentHard() || !game::SessionLevel(e, l) || e < 1 || e > 5 || l < 1 || l > 4) return L"";
    return stories::kHd[(e - 1) * 4 + l - 1].name;
}
void StepChapter(int dir) {   // LB / RB, Q / E: round and round, with the focus on the chapter
    const int n = ChaptersOf(Cfg().chapter_levels);
    PickChapter((g_chosen + dir + n) % n);
    FocusOn(kChap0 + g_chosen);
    PlayMenuSound(3);
}
