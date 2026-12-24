// The Definitive edition's screens round a level (definitive_flow.hpp), included in native_menu.cpp after its Settings: what they show and what
// their buttons do. Which game, chapter and level: Cfg().chapter_levels, g_chosen and g_level (definitive_play.inc).
namespace md = gameplay::modes;

std::vector<std::pair<int, int>> g_later;   // commands for the game, given at the end of the desktop's update
void Later(int cmd, int param) { if (game::CommandsCount()) GameCommand(cmd, param); else g_later.push_back({ cmd, param }); }

// ---- which games there are ----
bool TitleHere(const wchar_t* name) {      // the importer cuts each old game's title out of the player's own copy
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir.resize(dir.find_last_of(L"\\/") + 1);
    return GetFileAttributesW((dir + L"bin_win32\\textures\\ui\\" + name + L"_title.dds").c_str()) != INVALID_FILE_ATTRIBUTES;
}
bool OldHere(int which) {                  // 0 Rosso, 1 the game of 2002, 2 Again
    static const bool here[3] = { TitleHere(L"rr"), TitleHere(L"ct"), TitleHere(L"ag") };
    return which == 0 ? HasRosso() && GameHere(6) : here[std::clamp(which, 1, 2)];
}
std::vector<int> SetsHere() {
    std::vector<int> v{ 0, 7 };            // both of them are in the HD game itself
    if (OldHere(2)) v.push_back(8);
    if (OldHere(0)) v.push_back(6);
    if (gameplay::coop::Active() && !gameplay::coop::PartnerHasRosso()) std::erase(v, 6);   // only what both have
    return v;
}
int CardNow() { const auto v = SetsHere(); for (int i = 0; i < int(v.size()); ++i) if (v[size_t(i)] == Cfg().chapter_levels) return i; return 0; }
const wchar_t* const kGameTags[4] = { L"20 levels", L"10 levels", L"12 levels", L"21 levels, 3 of them for Easter" };   // as kGameSets
const wchar_t* const kGameWords[4] = {
    L"Christmas Eve, and the presents are scattered all over the village. The search begins in its quiet courtyards.",
    L"Santa's first adventure, from 2002, rebuilt for the HD game. Short, simple, and just as it was.",
    L"The second game, from 2005. Its levels are also in HD, so finished levels and best times count for both.",
    L"The harvest has got away from Rosso, and the trail of carrots begins in his own green meadows." };

// ---- medals ----
struct Won { int bits = 0; double best = 0, target = 0; };   // 1 finished, 2 everything found, 4 fast
Won WonIn(int set, int ch, int l) {
    const md::Medals m = set == 6 ? md::MedalsOf(scit::random::kRosso + 1 + ch, 0, SlotOf(set, ch, l)) : set == 7 ? md::MedalsOf(0, 0, ch * 4 + l + 1) : md::MedalsOf(0, HdChapter(set, ch) + 1, l + 1);
    const int best = BestSeconds(set, ch, l);
    Won w;
    w.bits = (best > 0 || (m.won & md::kFinished) ? 1 : 0) | (m.won & md::kPresents ? 2 : 0) | (m.won & md::kInTime ? 4 : 0);
    w.best = best > 0 ? double(best) : m.best;
    w.target = m.target;
    return w;
}
int FinishedIn(int set, int ch) { int n = 0; for (int l = 0; l < LevelsOf(set, ch); ++l) n += WonIn(set, ch, l).bits & 1; return n; }
int KindOf(int set, int ch) { const int own = set != 6 ? 0 : ch == 5 ? 2 : 1, c = HasRosso() ? Cfg().collectibles : 0; return c ? c - 1 : own; }   // what lies about there: collectibles.hpp's families

void FillLevelCard(bo::Flow::Level& k, int set, int ch, int l) {
    const Won w = WonIn(set, ch, l);
    k.name = Utf8(LevelName(set, ch, l));
    k.medals = w.bits;
    k.line = w.best > 0 ? "Best " + Utf8(Clock(int(w.best + 0.5))) : w.bits & 1 ? "Finished" : "Not Finished Yet";
    k.scene = SceneOf(set, ch);
    k.seed = SeedOf(set, ch, l);
    k.day = DayIn(set);
    k.number = l + 1;
    for (int c = 0; c < ch; ++c) k.number += LevelsOf(set, c);
}
std::wstring ShortName(int set) { return set == 6 ? L"Rosso Rabbit" : set == 7 ? L"Santa Claus (Classic)" : set == 8 ? L"Santa Claus... Again" : L"Santa Claus (HD)"; }

// ---- the level played last, for Continue ----
bool LevelHere(int& set, int& ch, int& l) {
    int e = 0, n = 0;
    if (!game::InLevel()) return false;
    if (const int old = OldLevelNow()) { set = 7; ch = (old - 1) / 4; l = (old - 1) % 4; return true; }
    if (!game::SessionLevel(e, n)) return false;
    if (e == gameplay::random_chapter::kEpisode) {
        const int id = gameplay::random_chapter::CurrentHard();
        if (!scit::random::IsRosso(id)) return false;
        set = 6; ch = id - scit::random::kRosso - 1; l = n - scit::random::FirstLevelOf(id);
    } else {
        if (e < 1 || e > 5) return false;
        const bool again = Cfg().chapter_levels == 8 && e != 1 && e != 4;
        set = again ? 8 : 0; ch = again ? (e == 5 ? 2 : e - 2) : e - 1; l = n - 1;
    }
    return ch >= 0 && ch < ChaptersOf(set) && l >= 0 && l < LevelsOf(set, ch);
}
void NoteLevel() {
    int set = 0, ch = 0, l = 0;
    static int was = -1;
    if (!LevelHere(set, ch, l)) { was = -1; return; }
    const int now = set * 100 + ch * 10 + l;
    if (now == was) return;
    was = now;
    auto& c = Cfg();
    if (c.last_set == set && c.last_chapter == ch && c.last_level == l) return;
    c.last_set = set; c.last_chapter = ch; c.last_level = l;
    core::PluginMain::Instance().SaveConfig();
}
void LastLevel(int& set, int& ch, int& l) {
    const auto& c = Cfg();
    const auto here = SetsHere();
    set = c.last_set; ch = c.last_chapter; l = c.last_level;
    if (ch >= 0 && std::find(here.begin(), here.end(), set) != here.end() && ch < ChaptersOf(set) && l >= 0 && l < LevelsOf(set, ch)) return;
    set = ch = l = 0;                      // none yet: the first that is not finished
    for (int i = 0; i < 20; ++i) if (!(WonIn(0, i / 4, i % 4).bits & 1)) { ch = i / 4; l = i % 4; return; }
}

// ---- starting a level ----
bool StartHere(int set, int ch, int l) {   // set, chapter and level are chosen: go
    namespace rc = gameplay::random_chapter;
    if (l < 0 || ch < 0 || ch >= ChaptersOf(set) || l >= LevelsOf(set, ch)) return false;
    UseLevels(set);
    if (set == 6 && !rc::StartHard(scit::random::kRosso + 1 + ch)) { PlayMenuSound(4); return false; }   // (it says why on the screen)
    Log("Play: %s", Narrow(std::wstring(SetName(set)) + L", " + ChapterName(set, ch) + L", " + LevelName(set, ch, l)).c_str());
    CloseBook(true);
    const bool ok = set == 7 ? StartOld(ch * 4 + l + 1) : StartLevel(set == 6 ? rc::kEpisode : HdChapter(set, ch) + 1, SlotOf(set, ch, l));
    if (!ok) Log("Play: %s", "the level could not be started");
    return ok;
}

// ---- Before You Go: the choices ----
struct Pick {
    const wchar_t* name;
    std::vector<const wchar_t*> option, line, say;
    std::function<int()> now;
    std::function<void(int)> set;
};
std::vector<Pick> GoChoices() {
    auto& c = Cfg();
    const bool rossos = c.chapter_levels == 6, his = WhoNow() == 2;
    std::vector<Pick> v;
    {
        const int low = gameplay::looks::Here(false) || rossos ? 0 : 1;   // Classic comes with the old games
        Pick p{ L"Graphics", { L"Classic", L"HD", L"Deluxe" }, { L"simple models", L"as released", L"sky, mist and more" },
                { L"simple models, the old skies and black depths, as when it was new.", rossos ? L"his levels with the HD game's pieces and pictures." : L"the game exactly as it was released.",
                  L"HD with finer heroes, the whole sky, mist and villages below." },
                [low] { return std::max(0, core::presets::GraphicsNow(Cfg()) - low); }, [low](int i) { SetLook(i + low); } };
        if (low) for (auto* list : { &p.option, &p.line, &p.say }) list->erase(list->begin());
        v.push_back(std::move(p));
    }
    v.push_back({ L"Camera", { L"Classic", L"Free", L"First Person" }, { his ? L"behind Rosso" : L"behind Santa", L"you turn it", L"through his eyes" },
                  { L"behind the hero, as the game came.", L"the mouse or the right stick looks all round the hero.", L"through the hero's own eyes, his hands swinging as he runs." },
                  [] { return CameraNow(Cfg()); }, [](int i) { SetCamera(Cfg(), i); } });
    static constexpr float k[4] = { 1.00f, 1.15f, 1.30f, 1.50f };
    v.push_back({ L"Speed", { L"Default", L"Sport", L"Turbo", L"Nitro" }, { L"as made", L"15% faster", L"30% faster", L"50% faster" },
                  { L"the pace the games were made for.", L"a spring in the step, and every jump still feels familiar.", L"long leaps and quick turns, for levels you know well.", L"full throttle, and the edges come at you quickly." },
                  [] { int i = 0; for (int j = 0; j < 4; ++j) if (Cfg().santa_speed >= k[j] - 0.005f) i = j; return i; }, [](int i) { Cfg().santa_speed = k[i]; } });
    if (HasRosso())
        v.push_back({ L"Collectibles", { L"Default", L"Presents", L"Vegetables", L"Eggs" }, { L"each game's own", L"from Santa", L"from Rosso", L"from Easter" },
                      { L"what each level came with.", L"Santa's presents, in Rosso's levels too.", L"carrots, turnips and cabbages, in Santa's levels too.", L"blue, yellow and red Easter eggs in every level." },
                      [] { return std::clamp(Cfg().collectibles, 0, 3); }, [](int i) { Cfg().collectibles = i; } });
    return v;
}
void AsTheyCame() {                        // All Default: this page as the games were released
    auto& c = Cfg();
    SetLook(1);
    SetCamera(c, 0);
    SetAllDefault(c);
    c.hero = 0;
}
bool IsAsTheyCame() { const auto& c = Cfg(); return AllDefault(c) && core::presets::GraphicsNow(c) == 1 && !CameraNow(c) && !c.hero; }

// ---- Add Your Old Games: definitive-import.exe asks for the folder and makes its files; what it says is in a small file ----
struct Adding { HANDLE process = nullptr; int which = -1, percent = -1; double looked = 0; bool ready = false; std::wstring said; } g_add;
std::wstring GameFolder() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir.resize(dir.find_last_of(L"\\/") + 1);
    return dir;
}
void StartAdding(int which) {
    if (g_add.process || g_add.ready) { PlayMenuSound(4); return; }
    const std::wstring dir = GameFolder(), exe = dir + L"definitive-import.exe", say = dir + L"santa-rosso-import.txt";
    DeleteFileW(say.c_str());
    std::wstring line = L"\"" + exe + L"\" --add " + std::to_wstring(which);
    STARTUPINFOW si{ sizeof si };
    PROCESS_INFORMATION pi{};
    PlayMenuSound(0);
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dir.c_str(), &si, &pi)) {
        Log("Old games: definitive-import.exe could not be started (%s)", std::to_string(GetLastError()).c_str());
        g_add.said = L"The program that does this, definitive-import.exe, is missing next to the game. The mod's installer puts it there.";
        FillBook();
        return;
    }
    CloseHandle(pi.hThread);
    g_add = {};
    g_add.process = pi.hProcess;
    g_add.which = which;
    g_add.said = L"A window asks for the folder. If you do not see it, it is behind the game: Alt and Tab bring it to the front.";
    Log("Old games: %s", which == 0 ? "adding Rosso Rabbit in Trouble" : which == 1 ? "adding the game of 2002" : "adding Again");
    FillBook();
}
void WatchAdding() {
    if (!g_add.process || Now() - g_add.looked < 0.25) return;
    g_add.looked = Now();
    if (std::ifstream f(GameFolder() + L"santa-rosso-import.txt"); f) if (int n = 0; f >> n) g_add.percent = n;
    DWORD code = STILL_ACTIVE;
    GetExitCodeProcess(g_add.process, &code);
    if (g_add.percent >= 0) g_add.said = L"Making its levels and heroes ready for this game. This takes a few minutes, and only has to be done once.";
    if (code != STILL_ACTIVE) {
        CloseHandle(g_add.process);
        g_add.process = nullptr;
        g_add.percent = -1;
        g_add.ready = code == 0;
        g_add.said = code == 0 ? L"It is ready. The game reads its levels when it starts, so close it now and start it again."
                   : code == 2 ? L"No folder was chosen. Nothing has changed."
                   : code == 3 ? L"That game is not in the folder you chose. Choose the folder it is installed in. Nothing has changed."
                   : code == 4 ? L"The old games added before are not where they were. Choose a folder that holds all of them. Nothing has changed."
                               : L"It could not be made ready. The details are in santa-rosso-import.txt, next to the game.";
        Log("Old games: ended with %s", std::to_string(code).c_str());
    }
    if (g_bookOpen && g_book.screen == bo::kAdd) { if (g_add.ready) g_book.focus = bo::kStart; FillBook(); }
}

// ---- the pause menu ----
bool g_leaveAsk = false, g_pauseSeen = false;   // Leave was pressed once; this pause has had its page
double g_pauseLeft = 0;                    // when the page was left
bool PauseShows() { return game::InLevel() && game::WindowVisible(game::kDeskPauseMenu); }
void EmptyPauseWindow() {                  // the game's own stays where it is, so that everything that hangs on it goes on, with nothing in it to be seen
    auto* desk = static_cast<uint8_t*>(game::Desk());
    void* w = nullptr;
    if (!desk || !game::ReadPtr(desk + game::kDeskPauseMenu, w) || !w) return;
    __try {
        auto* head = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(w) + 0x1C);
        int n = 0;
        for (auto* e = *reinterpret_cast<uint8_t**>(head); e != head && n < 100; e = *reinterpret_cast<uint8_t**>(e), ++n) {
            auto* element = *reinterpret_cast<uint8_t**>(e + 8);
            if (element && !(*reinterpret_cast<uint32_t*>(element + 4) & 1)) Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible)(element, nullptr, 0);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void OpenPausePage() {
    if (!g_available) return;
    if (!PauseShows()) { g_pauseSeen = false; return; }
    EmptyPauseWindow();
    if (g_open || g_bookOpen) return;
    if (g_pauseSeen && Now() - g_pauseLeft < 1.5) return;   // it is on its way out
    if (!OpenFrame()) return;
    g_pauseSeen = true;
    g_leaveAsk = false;
    ShowScreen(bo::kPaused, bo::kPause0);
}
void LeavePause() { g_pauseLeft = Now(); CloseBook(false); }
bool ClosePausePage() {                 // true: nothing of ours is open any more
    if (g_bookOpen && g_book.screen == bo::kPaused) LeavePause();
    return !IsOpen();
}
void ResumeGame() { LeavePause(); Later(kCmdContinue, 0); }
void BackToPause() {                       // from Settings
    audio::music::EndPreview();
    if (gopt::Changed()) gopt::g_apply = true;
    ApplyDisplayNow();
    NormalizeMasters(Cfg());
    core::PluginMain::Instance().SaveConfig();
    ShowScreen(bo::kPaused, bo::kPause0 + bo::kPauseSettings);
}
void LeaveSettings() { if (g_bookPause) BackToPause(); else CloseBook(true); }

// ---- what the screens show ----
void FillGamesPage(bo::View& p) {
    bo::Flow& f = p.flow;
    const auto sets = SetsHere();
    f.game.clear();
    f.logos = sets.size() == 4 && OldHere(1);
    static constexpr int seed[4] = { 3, 47, 11, 2 };
    for (const int set : sets) {
        const int i = CardOf(set);
        bo::Flow::Game g;
        g.set = set;
        g.name = Utf8(SetName(set));
        g.scene = set == 8 ? int(rendering::banners::kPeaks) : SceneOf(set, 0);
        g.seed = seed[i];
        g.day = DayIn(set);
        g.total = LevelCount(set);
        for (int c = 0; c < ChaptersOf(set); ++c) g.done += FinishedIn(set, c);
        g.line = g.done ? std::to_string(g.done) + " of " + std::to_string(g.total) + " levels finished" : std::to_string(g.total) + " levels";
        f.game.push_back(std::move(g));
    }
    const int on = p.focus >= bo::kGame0 && p.focus < bo::kGame0 + int(f.game.size()) ? p.focus - bo::kGame0 : std::min(CardNow(), int(f.game.size()) - 1), card = CardOf(f.game[size_t(on)].set);
    p.title = CanChooseForBoth() ? "Choose a Game for Both of You" : "Choose a Game";
    p.garden = f.game[size_t(on)].set == 6;
    p.boxTitle = f.game[size_t(on)].name;
    p.boxTag = Utf8(kGameTags[card]);
    p.box = Utf8(kGameWords[card]);
}
void FillLevelsPage(bo::View& p) {
    bo::Flow& f = p.flow;
    const int set = Cfg().chapter_levels;
    g_chosen = std::clamp(g_chosen, 0, ChaptersOf(set) - 1);
    p.title = Utf8(SetName(set));
    p.garden = set == 6;
    f.chapter.clear();
    for (int c = 0; c < ChaptersOf(set); ++c) f.chapter.push_back({ Utf8(ChapterName(set, c)), FinishedIn(set, c), LevelsOf(set, c) });
    f.chosen = g_chosen;
    f.level.assign(size_t(LevelsOf(set, g_chosen)), {});
    for (int l = 0; l < int(f.level.size()); ++l) FillLevelCard(f.level[size_t(l)], set, g_chosen, l);
    f.kind = KindOf(set, g_chosen);
    static const char* const every[3] = { "All Presents", "All Vegetables", "All Eggs" };
    f.meaning[0] = "Finished"; f.meaning[1] = every[f.kind]; f.meaning[2] = "Fast Time";
    p.boxTag.clear();
    if (p.focus >= bo::kLevel0 && p.focus < bo::kLevel0 + int(f.level.size())) {
        const int l = p.focus - bo::kLevel0;
        const Won w = WonIn(set, g_chosen, l);
        p.boxTitle = f.level[size_t(l)].name;
        if (w.target > 0) p.boxTag = "Fast Time: under " + Utf8(Clock(int(w.target)));
        p.box = Utf8(LevelStory(set, g_chosen, l));
    } else {
        const int c = p.focus >= bo::kChapter0 && p.focus < bo::kChapter0 + int(f.chapter.size()) ? p.focus - bo::kChapter0 : g_chosen;
        p.boxTitle = f.chapter[size_t(c)].name;
        p.box = Utf8(ChapterStory(set, c));
    }
}
void FillGoPage(bo::View& p) {
    bo::Flow& f = p.flow;
    const int set = Cfg().chapter_levels, who = WhoNow();
    p.title = "Before You Go";
    p.garden = set == 6;
    p.heroes = HasRosso();
    p.hero = who == 1 ? "Santa" : "Rosso";
    bo::View::Versions n;
    const auto all = VersionList(who);
    n.name = p.hero;
    n.who = PickNow();
    for (int i = 0; i < int(all.size()); ++i) { n.names.push_back(Utf8(VersionName(all[size_t(i)]))); if (all[size_t(i)] == n.who) n.now = i; }
    p.version.assign(1, std::move(n));
    FillLevelCard(f.card, set, g_chosen, g_level);
    f.card.line = Utf8(ShortName(set)) + " \xC2\xB7 " + Utf8(ChapterName(set, g_chosen));
    f.choice.clear();
    const auto choices = GoChoices();
    for (const Pick& k : choices) {
        bo::Flow::Choice c;
        c.name = Utf8(k.name);
        for (const wchar_t* o : k.option) c.option.push_back(Utf8(o));
        for (const wchar_t* o : k.line) c.line.push_back(Utf8(o));
        c.now = k.now();
        f.choice.push_back(std::move(c));
    }
    f.say.clear();
    f.sayNow = -1;
    p.boxTag.clear();
    p.box.clear();
    if (p.focus >= bo::kChoice0 && p.focus < bo::kChoice0 + int(choices.size())) {
        const Pick& k = choices[size_t(p.focus - bo::kChoice0)];
        p.boxTitle = Utf8(k.name);
        for (size_t i = 0; i < k.say.size(); ++i) f.say.push_back(Utf8(std::wstring(k.option[i]) + L": " + k.say[i]));
        f.sayNow = k.now();
    } else if (p.focus == bo::kHero) {
        p.boxTitle = p.hero;
        p.box = who == 1 ? "He came for the presents, and he runs for the vegetables too. Left or right: Rosso goes instead." : "A rabbit in a hurry, in the snow as well. Left or right: Santa goes instead.";
    } else if (p.focus == bo::kVersion) {
        p.boxTitle = Utf8(kCastNames[p.version[0].who]);
        p.box = Utf8(kVersionWords[p.version[0].who]);
    } else if (p.focus == bo::kAllDefault) {
        p.boxTitle = "All Default";
        p.box = IsAsTheyCame() ? "Everything on this page is as the games were released." : "Everything as the games were released: HD graphics, the Classic camera, the normal speed, and the moves the games came with.";
    } else if (p.focus == bo::kBack) {
        p.boxTitle = "Back";
        p.box = "To the levels. What you chose here stays.";
    } else {
        p.boxTitle = f.card.name;
        p.box = Utf8(LevelStory(set, g_chosen, g_level));
    }
}
void FillAddPage(bo::View& p) {
    static const wchar_t* const name[3] = { L"Rosso Rabbit in Trouble", L"Santa Claus in Trouble", L"Santa Claus in Trouble... Again" };
    static const wchar_t* const year[3] = { L"2004", L"2002", L"2005" };
    static const wchar_t* const text[3] = { L"His 21 levels and Rosso himself, vegetables and Easter eggs, his music and sounds.", L"Classic graphics and the Classic Santa, the old tune and the old sounds.",
                                            L"Its 12 levels as a game of their own, and Classic graphics made for them." };
    bo::Flow& f = p.flow;
    p.title = "Add Your Old Games";
    p.garden = false;
    f.intro = "Everything works without them. If you own one of these games, its extras can join in.";
    f.closing = g_add.ready;
    f.percent = g_add.process ? std::max(0, g_add.percent) : -1;
    f.old.clear();
    const int on = p.focus >= bo::kOld0 && p.focus < bo::kOld0 + 3 ? p.focus - bo::kOld0 : std::max(0, g_add.which);
    for (int i = 0; i < 3; ++i) {
        const bool busy = g_add.process && g_add.which == i, done = OldHere(i) || (g_add.ready && g_add.which == i);
        f.old.push_back({ Utf8(name[i]), Utf8(year[i]), Utf8(text[i]), busy ? g_add.percent >= 0 ? std::to_string(g_add.percent) + "%" : "Choosing\xE2\x80\xA6" : done ? "Choose Again" : "Choose Folder", done, (g_add.process && !busy) || g_add.ready });
    }
    p.boxTitle = Utf8(name[g_add.process || g_add.ready ? g_add.which : on]);
    p.boxTag = !g_add.process && !g_add.ready && OldHere(on) ? "Added" : "";
    p.box = g_add.process || g_add.ready || (!g_add.said.empty() && on == g_add.which) || g_add.which < 0 && !g_add.said.empty() ? Utf8(g_add.said)
          : OldHere(on) ? "This one has joined in already. Choose its folder again if something of it is missing."
                        : "Choose the folder your own copy is in. What it holds is made ready for this game. The old game is not changed.";
}
void FillPausePage(bo::View& p) {
    bo::Flow& f = p.flow;
    auto& c = Cfg();
    int set = 0, ch = 0, l = 0;
    const bool known = LevelHere(set, ch, l), together = gameplay::coop::Active();
    const std::string mate = Capital(gameplay::coop::PartnerName().empty() ? std::string("your friend") : gameplay::coop::PartnerName());
    p.title = "Paused";
    p.garden = GardenNow();
    if (p.focus != bo::kPause0 + bo::kLeave) g_leaveAsk = false;
    static const char* const names[bo::kPauseButtons] = { "Resume", "Back to Checkpoint", "Restart Level", "Settings", "Leave Level" };
    for (int i = 0; i < bo::kPauseButtons; ++i) { f.button[i] = names[i]; f.off[i] = false; }
    if (g_leaveAsk) f.button[bo::kLeave] = "Press Again to Leave";
    if (together) { f.button[bo::kCheckpoint] = "Go to " + mate; f.off[bo::kCheckpoint] = !gameplay::coop::CanGoToPartner(); }
    f.card = {};
    Won w;
    if (known) {
        FillLevelCard(f.card, set, ch, l);
        f.card.line = Utf8(ShortName(set)) + " \xC2\xB7 " + Utf8(ChapterName(set, ch));
        w = WonIn(set, ch, l);
    }
    const auto v = md::Get();
    f.kind = std::clamp(gameplay::collectibles::Now(), 0, 2);
    static const char* const kinds[3][3] = { { "Purple Presents", "Yellow Presents", "Coloured Presents" }, { "Carrots", "Turnips", "Cabbages" }, { "Blue Eggs", "Yellow Eggs", "Red Eggs" } };
    f.fact.clear();
    for (int i = 0; i < 3; ++i) if (v.colour_total[i]) f.fact.push_back({ kinds[f.kind][i], std::to_string(v.colour_found[i]) + " of " + std::to_string(v.colour_total[i]), i });
    std::string time = Utf8(Clock(int(v.time)));
    if (w.best > 0) time += " \xC2\xB7 best " + Utf8(Clock(int(w.best + 0.5)));
    f.fact.push_back({ "Time", time, 3 });
    static const char* const camera[3] = { "Classic camera", "Free camera", "First Person" };
    static const char* const speed[4] = { "Default speed", "Sport speed", "Turbo speed", "Nitro speed" };
    const int s = c.santa_speed >= 1.495f ? 3 : c.santa_speed >= 1.295f ? 2 : c.santa_speed >= 1.145f ? 1 : 0;
    f.setup = Utf8(kLookNames[core::presets::GraphicsNow(c)]) + " \xC2\xB7 " + camera[CameraNow(c)] + " \xC2\xB7 " + speed[s];
    f.setupTitle = "Your Setup";
    if (together) {                        // the friend, and the page where the two of them are
        const bool lead = gameplay::coop::Leading();
        f.setupTitle = "Playing Together";
        f.setup = "With " + mate + (lead ? " \xC2\xB7 You lead" : " \xC2\xB7 They lead") + ((lead ? c.coop_style == 1 : gameplay::coop::TeamNow().rules.team != 0) ? " \xC2\xB7 Team" : " \xC2\xB7 Free");
    }
    const int b = p.focus - bo::kPause0;
    f.hint = b == bo::kCheckpoint && together ? "Takes you to where they are in this level." : b == bo::kRestart && together ? "Begins this level again, for both of you." : b == bo::kCheckpoint ? "Costs a life, as a fall does." : b == bo::kRestart ? "Begins this level again." : b == bo::kLeave ? "What you found in this level is lost."
           : p.pad ? "A: choose     B: back to the game     Hold Y: see the level" : "Enter: choose     Esc: back to the game     Hold Tab: see the level";
}
bool g_shotPage = false;                   // the developer's picture, where there is no game
void FillTogetherPage(bo::View& p) {
    const TogetherIs now = g_shotPage ? TogetherShot() : TogetherNow();
    p.title = "Play Together";
    p.garden = false;
    FillTogether(p.team, p.focus, now);
    if (!tg::Has(p.team, p.focus)) { p.focus = tg::First(p.team); FillTogether(p.team, p.focus, now); }   // it is not there any more
}
void FillFlow() {
    bo::View& p = g_book;
    p.inLevel = game::InLevel();
    p.flow.closing = false;
    p.board = Utf8(BoardWords(Cfg(), p.counts));
    p.flow.hint = p.pad ? "A: choose     B: back" : "Enter: choose     Esc: back";
    switch (p.screen) {
    case bo::kGames: FillGamesPage(p); break;
    case bo::kLevels: p.flow.hint = p.pad ? "LB / RB: chapter     A: choose     B: back" : "Q / E: chapter     Enter: choose     Esc: back"; FillLevelsPage(p); break;
    case bo::kGo: FillGoPage(p); break;
    case bo::kAdd: FillAddPage(p); if (p.flow.closing) p.flow.hint = p.pad ? "A: close the game" : "Enter: close the game"; break;
    case bo::kPaused: FillPausePage(p); break;
    case bo::kTogether: FillTogetherPage(p); break;
    }
}

// ---- the way from one to the next ----
void ShowGames() { ShowScreen(bo::kGames, bo::kGame0 + CardNow()); }
bool OpenGames() {
    const auto here = SetsHere();
    if (std::find(here.begin(), here.end(), Cfg().chapter_levels) == here.end()) UseLevels(0);
    if (!OpenFrame()) return false;
    ShowGames();
    Log("Choose a Game: %s games", std::to_string(here.size()).c_str());
    return true;
}
void ShowLevels(int chapter, int level) {   // chapter below 0: the one played last, else the first with something left; level below 0: the chapter has the focus
    const int set = Cfg().chapter_levels, card = CardOf(set);
    if (chapter < 0) chapter = g_lastChapter[card];
    if (chapter < 0 && Cfg().last_set == set) chapter = Cfg().last_chapter;
    if (chapter < 0) {
        chapter = 0;
        for (int c = ChaptersOf(set) - 1; c >= 0; --c) if (FinishedIn(set, c) < LevelsOf(set, c)) chapter = c;
    }
    g_chosen = std::clamp(chapter, 0, ChaptersOf(set) - 1);
    ShowScreen(bo::kLevels, level < 0 ? bo::kChapter0 + g_chosen : bo::kLevel0 + std::min(level, LevelsOf(set, g_chosen) - 1));
}
void TakeChapter(int c) {
    if (c == g_chosen || c < 0 || c >= ChaptersOf(Cfg().chapter_levels)) return;
    g_chosen = c;
    g_lastChapter[CardOf(Cfg().chapter_levels)] = c;
}
void ShowGo(int level) {
    g_level = level;
    g_lastChapter[CardOf(Cfg().chapter_levels)] = g_chosen;
    ShowScreen(bo::kGo, bo::kStart);
}
// ---- Play Together ----
bool OpenTogether() {                      // over Settings and the pause menu too
    if (!OpenFrame()) return false;
    if (g_book.screen == bo::kSettings) { audio::music::EndPreview(); if (gopt::Changed()) gopt::g_apply = true; ApplyDisplayNow(); }
    ShowScreen(bo::kTogether, tg::First({}));
    BookFocus(tg::First(g_book.team), false);
    return true;
}
void BackFromTogether() {
    if (!g_bookPause) { CloseBook(true); return; }
    core::PluginMain::Instance().SaveConfig();
    ShowScreen(bo::kPaused, bo::kSetup);
}
void PressTogetherAt(int f, int part) {
    if (f == tg::kBack) { PlayMenuSound(0); BackFromTogether(); }
    else if (f == tg::kLeave) { PlayMenuSound(0); gameplay::coop::Leave(); if (g_bookPause) BackFromTogether(); else FillBook(); }
    else if (f == tg::kGo) switch (PressTogether()) {
        case TogetherGo::Choose: OpenGames(); break;
        case TogetherGo::Partner: case TogetherGo::Resume: if (g_bookPause) { BackFromTogether(); ResumeGame(); } else CloseBook(true); break;
        default: FillBook();
        }
    else if (ChangeTogether(g_book.team, f, 1, part)) BookChanged(false);
}
void FlowBack() {
    if (g_book.flow.closing) { PlayMenuSound(4); return; }
    PlayMenuSound(0);
    switch (g_book.screen) {
    case bo::kGo: ShowLevels(g_chosen, g_level); break;
    case bo::kLevels: ShowGames(); break;
    case bo::kPaused: ResumeGame(); break;
    case bo::kGames:
        if (gameplay::coop::Active()) OpenTogether(); else CloseBook(true);   // back to the friend
        break;
    case bo::kTogether: BackFromTogether(); break;
    default: CloseBook(true);
    }
}
// A choice of Before You Go. part: the one clicked on, or half of the hero's square; -1: the keys, dir.
bool FlowChange(int f, int dir, int part) {
    if (g_book.screen == bo::kTogether) { if (!ChangeTogether(g_book.team, f, dir, part)) return false; BookChanged(false); return true; }
    if (g_book.screen != bo::kGo) return false;
    if (f == bo::kHero) {
        if (!g_book.heroes) return false;
        SetHero(WhoNow() == 1 ? 3 + std::clamp(Cfg().rosso_look, 0, 1) : std::max(CastHere(0) ? 0 : 1, std::clamp(Cfg().santa_look, 0, 2)));
    } else if (f == bo::kVersion) {
        const auto all = VersionList(WhoNow());
        const auto& n = g_book.version[0];
        SetHero(all[size_t(part >= 0 ? part : Wrap(n.now + dir, int(all.size())))]);
    } else if (f >= bo::kChoice0 && f < bo::kChoice0 + int(g_book.flow.choice.size())) {
        const auto all = GoChoices();
        const Pick& k = all[size_t(f - bo::kChoice0)];
        const int to = part >= 0 ? part : Wrap(k.now() + dir, int(k.option.size()));
        k.set(to);
        Log("%s -> %s", Narrow(k.name).c_str(), Narrow(k.option[size_t(to)]).c_str());
        PlayMenuSound(3);
    } else return false;
    BookChanged(false);
    return true;
}
void PressPause(int f) {
    const int b = f - bo::kPause0;
    if (f == bo::kSetup && gameplay::coop::Active()) { PlayMenuSound(0); OpenTogether(); return; }
    if (f == bo::kSetup) { PlayMenuSound(0); OpenBook(kSecGameplay); return; }
    if (b < 0 || b >= bo::kPauseButtons || g_book.flow.off[b]) { PlayMenuSound(4); return; }
    PlayMenuSound(0);
    switch (b) {
    case bo::kResume: ResumeGame(); break;
    case bo::kCheckpoint: if (gameplay::coop::Active()) gameplay::coop::GoToPartner(); else gameplay::pit::FallNow(); ResumeGame(); break;
    case bo::kRestart: LeavePause(); RequestRestartLevel(); break;
    case bo::kPauseSettings: OpenBook(); break;
    case bo::kLeave:
        if (!g_leaveAsk) { g_leaveAsk = true; FillBook(); break; }
        LeavePause();
        Log("%s", "Pause: the level is left");
        Later(8, 1);                       // the game's own, as after its question
        break;
    }
}
void FlowPress(int f, int part) {
    if (g_book.screen == bo::kPaused) { PressPause(f); return; }
    if (g_book.screen == bo::kTogether) { PressTogetherAt(f, part); return; }
    if (f == bo::kBack) { FlowBack(); return; }
    if (FlowChange(f, 1, part)) return;
    if (g_book.screen == bo::kGames && f >= bo::kGame0 && f < bo::kGame0 + int(g_book.flow.game.size())) {
        UseLevels(g_book.flow.game[size_t(f - bo::kGame0)].set);
        PlayMenuSound(0);
        ShowLevels(-1, -1);
    } else if (g_book.screen == bo::kLevels && f >= bo::kChapter0 && f < bo::kChapter0 + int(g_book.flow.chapter.size())) {
        PlayMenuSound(0);
        TakeChapter(f - bo::kChapter0);
        if (g_bookMouse) FillBook(); else { FillBook(); BookFocus(bo::kLevel0, false); }   // with the keys on to its levels
    } else if (g_book.screen == bo::kLevels && f >= bo::kLevel0 && f < bo::kLevel0 + int(g_book.flow.level.size())) {
        PlayMenuSound(0);
        ShowGo(f - bo::kLevel0);
    } else if (f == bo::kAllDefault) {
        AsTheyCame();
        PlayMenuSound(0);
        Log("%s", "Before You Go: all default");
        BookChanged(false);
    } else if (f == bo::kStart && g_book.screen == bo::kGo && gameplay::coop::Active() && !gameplay::coop::Leading()) { PlayMenuSound(4); OpenTogether(); }   // the friend picks the levels
    else if (f == bo::kStart && g_book.screen == bo::kGo) StartHere(Cfg().chapter_levels, g_chosen, g_level);
    else if (f == bo::kStart && g_book.flow.closing) { PlayMenuSound(0); CloseBook(true); Later(5, 0); }   // the main menu's Quit
    else if (g_book.screen == bo::kAdd && f >= bo::kOld0 && f < bo::kOld0 + 3) StartAdding(f - bo::kOld0);
}

// ---- the main menu: its buttons in the order they stand in, the last level's name under Continue, and Extras in the same place ----
bool g_extras = false;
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
    static const std::vector<const char*> first = { "GoOn", "NewGame", "Coop", "ModOptions", "Options", "Extras", "QuitGame" }, second = { "Leaderboards", "Help", "Credits", "AddGames", "ExtrasBack" };
    if (at("Extras") < 0 || at("GoOnInfo") < 0) return;   // the menu's files are not the mod's
    static bool was = false;               // B and Esc: back from Extras
    const bool back = BackDown(), fresh = back && !was;
    was = back;
    if (g_extras && fresh && !g_bookOpen && !g_bookHold && !g_open && Submenu() == 6) { PlayMenuSound(0); ShowExtras(false); }
    const bool turned = g_mainDressed != w;
    if (!turned && Now() < g_mainNext) return;
    g_mainNext = Now() + 0.5;
    g_mainDressed = w;
    const int on = g_bookOpen || g_open ? 0 : 1;   // (a screen of the mod's is open over it: its buttons wait)
    for (const char* n : first) WinElem(p, at(n), !g_extras, !g_extras && on);
    for (const char* n : second) WinElem(p, at(n), g_extras, g_extras && on);
    WinElem(p, at("GoOnInfo"), !g_extras, -1);
    WinElem(p, at("ExtrasHead"), g_extras, -1);
    if (turned) {
        std::vector<int> order;
        for (const char* n : g_extras ? second : first) order.push_back(at(n));
        WinGrid(p, order, true);
        if (Submenu() == 6 && !g_bookOpen) *reinterpret_cast<uint32_t*>(desk + 0x70) = grid::Pos(0);
    }
    int set = 0, c = 0, l = 0;
    LastLevel(set, c, l);
    WinText(p, at("GoOnInfo"), ChapterName(set, c) + L": " + LevelName(set, c, l));
}
bool FlowCommand(int cmd) {                // the main menu's own commands. True: it was one
    switch (cmd) {
    case kCmdNewGame: return OpenGames();
    case kCmdExtras: case kCmdExtrasBack: ShowExtras(cmd == kCmdExtras); return true;
    case kCmdAddGames: if (OpenFrame()) ShowScreen(bo::kAdd, g_add.ready ? int(bo::kStart) : int(bo::kOld0)); return true;
    case kCmdGoOn: if (gameplay::coop::Active() && !gameplay::coop::Leading()) return OpenTogether(); else { int set = 0, c = 0, l = 0; LastLevel(set, c, l); StartHere(set, c, l); return true; }
    }
    return false;
}

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=flow<1 games, 2 levels, 3 before you go, 4 add, 5 paused, 7 play together (SCIT_UI_TOGETHER)>-<the focus's number>, SCIT_UI_SET the
// game (0 HD, 7, 8, 6 Rosso), SCIT_UI_CH the chapter, SCIT_UI_ADD how far an import is (101: ready).
bool FlowPreview(const std::string& which) {
    if (which.rfind("flow", 0) || which.size() < 7) return false;
    const auto number = [](const char* name, int otherwise) { char b[8]{}; return GetEnvironmentVariableA(name, b, sizeof b) ? atoi(b) : otherwise; };
    bo::View& v = g_book;
    UseLevels(number("SCIT_UI_SET", 0));
    g_chosen = number("SCIT_UI_CH", 0);
    g_level = 1;
    v.pad = number("SCIT_UI_PAD", 1) != 0;
    v.open = true;
    v.screen = which[4] == '7' ? int(bo::kTogether) : std::clamp(which[4] - '0', 1, 5);
    g_shotPage = true;
    v.focus = atoi(which.c_str() + 6);
    if (const int far_ = number("SCIT_UI_ADD", -1); far_ >= 0) {
        g_add.which = 0; g_add.percent = far_; g_add.ready = far_ > 100;
        if (!g_add.ready) g_add.process = GetCurrentProcess();
        g_add.said = g_add.ready ? L"It is ready. The game reads its levels when it starts, so close it now and start it again." : L"Making its levels and heroes ready for this game. This takes a few minutes, and only has to be done once.";
    }
    FillFlow();
    bo::Flow& f = v.flow;
    static constexpr int done[4] = { 3, 3, 2, 4 }, medals[4] = { 7, 3, 1, 0 };
    static const char* const best[4] = { "Best 1:12", "Best 2:07", "Best 2:41", "Not Finished Yet" };
    for (auto& g : f.game) { g.done = done[CardOf(g.set)]; g.line = std::to_string(g.done) + " of " + std::to_string(g.total) + " levels finished"; }
    for (size_t i = 0; i < f.level.size(); ++i) { f.level[i].medals = medals[i]; f.level[i].line = best[i]; }
    if (!f.chapter.empty()) f.chapter[0].done = std::min(3, f.chapter[0].total);
    if (v.screen == bo::kPaused) {
        const int set = Cfg().chapter_levels;
        FillLevelCard(f.card, set, g_chosen, 1);
        f.card.line = Utf8(ShortName(set)) + " \xC2\xB7 " + Utf8(ChapterName(set, g_chosen));
        f.kind = KindOf(set, g_chosen);
        v.garden = set == 6;
        f.fact = { { set == 6 ? "Carrots" : "Purple Presents", "12 of 31", 0 }, { set == 6 ? "Turnips" : "Yellow Presents", "4 of 9", 1 }, { set == 6 ? "Cabbages" : "Coloured Presents", "1 of 3", 2 }, { "Time", "0:48 \xC2\xB7 best 2:07", 3 } };
    }
    return true;
}
