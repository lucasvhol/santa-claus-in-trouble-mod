// The pause menu in the look of the way into a level (front.inc includes this): what the level still has, how it is played, and the game's own
// buttons. The game's pause window stays where it is, so everything that hangs on it goes on as ever, with nothing in it to be seen.
bool g_leaveAsk = false, g_pauseSeen = false;   // Leave was pressed once; this pause has had its page
double g_pauseLeft = 0;                 // when the page was left

bool PauseShows() { return game::InLevel() && game::WindowVisible(game::kDeskPauseMenu); }
void EmptyPauseWindow() {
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
void OpenPause() {
    if (!PauseShows()) { g_pauseSeen = false; return; }
    EmptyPauseWindow();
    if (g_open || (shooter::Active() && !Fps()) || night::Active()) return;
    if (g_pauseSeen && Now() - g_pauseLeft < 1.5) return;   // it is on its way out
    g_pauseSeen = true;
    g_leaveAsk = false;
    SetGameMenusEnabled(false);
    g_frontAt = Now();
    g_view3.peek = false;
    ShowFront(fr::kPause, fr::kPause0);
}
void LeavePause() { g_pauseLeft = Now(); CloseFront(false); }
bool ClosePausePage() {                 // true: nothing of ours is open any more
    if (g_front == fr::kPause) LeavePause();
    return !IsOpen();
}
void ResumeGame() {
    LeavePause();
    ContinueGame();
}
void BackToPause() {                     // from Settings
    LeaveSettings();
    NormalizeMasters(Cfg());
    core::PluginMain::Instance().SaveConfig();
    g_frontAt = Now();
    ShowFront(fr::kPause, int(fr::kPause0) + int(fr::kPauseSettings));
}
bool RunHere() { int e = 0, l = 0; return game::InLevel() && game::SessionLevel(e, l) && e == 0 && Cfg().classic_row; }   // Classic Mode all in a row
void PressPause(int f) {
    const int b = f - fr::kPause0;
    if (f == fr::kHow && gameplay::coop::Active()) { PlayMenuSound(0); g_teamPause = true; g_frontAt = Now(); ShowTogether(); return; }
    if (f == fr::kHow) { PlayMenuSound(0); OpenSettings(0); return; }
    if (b < 0 || b >= fr::kPauseButtons || g_view3.off[b]) { PlayMenuSound(4); return; }
    PlayMenuSound(0);
    switch (b) {
    case fr::kResume: ResumeGame(); break;
    case fr::kCheckpoint: if (gameplay::coop::Active()) gameplay::coop::GoToPartner(); else gameplay::pit::FallNow(); ResumeGame(); break;
    case fr::kRestart: LeavePause(); RequestRestartLevel(); break;
    case fr::kPauseSettings: OpenSettings(); break;
    case fr::kLeave:
        if (!g_leaveAsk) { g_leaveAsk = true; FillFront(); break; }
        LeavePause();
        Log("Pause: the level is left");
        Command(8, 1);                   // the game's own, as after its question
        break;
    }
}
void FillPause(fr::View& p) {
    const auto& c = Cfg();
    const bool run = RunHere(), together = !p.mate.empty();
    int set = 0, chapter = 0, level = 0;
    const bool known = LevelHere(set, chapter, level);
    p.title = "Paused";
    p.inLevel = true;
    if (p.focus != int(fr::kPause0) + int(fr::kLeave)) g_leaveAsk = false;
    static const char* const names[fr::kPauseButtons] = { "Resume", "Back to Checkpoint", "Restart Level", "Settings", "Leave Level" };
    for (int i = 0; i < fr::kPauseButtons; ++i) { p.button[i] = names[i]; p.off[i] = false; }
    if (g_leaveAsk) p.button[fr::kLeave] = "Press Again to Leave";
    if (together) { p.button[fr::kCheckpoint] = "Go to " + p.mate; p.off[fr::kCheckpoint] = g_shotMate.empty() && !gameplay::coop::CanGoToPartner(); }
    p.off[fr::kRestart] = run;       // it goes on from level to level with the same lives

    auto v = md::Get();
    md::Medals m;
    p.card = {};
    if (known) {
        FillFrontLevel(p.card, set, chapter, level);
        p.card.here = true;
        p.cardLine = Utf8(std::wstring(FrontSetName(set)) + L" \u00B7 " + FrontChapter(set, chapter));
        m = FrontMedals(set, chapter, level);
    } else {
        uint32_t at = 0;
        uint8_t* s = game::Session();
        if (s) game::ReadU32(s + game::kSessLevel, at);
        const int n = std::clamp(int(at >> 16), 1, 10);
        p.card.name = Utf8(stories::kOld[n - 1].name);
        p.card.scene = FrontScene(kClassic, 0);
        p.card.seed = 40 + n;
        p.card.number = n;
        p.cardLine = Utf8(FrontSetName(kClassic));
        md::CountHere(v);
    }
    const auto of = [](int found, int total) { return std::to_string(found) + " of " + std::to_string(total); };
    p.fact[0] = { "Finished", m.won & md::kFinished ? "won" : known ? "not yet" : "", "", (m.won & md::kFinished) != 0 };
    p.fact[1] = { "Presents", v.presents_total ? of(v.presents_found, v.presents_total) : "none here", "", (m.won & md::kPresents) != 0 };
    p.fact[2] = { "Creatures", v.creatures_total ? of(v.creatures_defeated, v.creatures_total) : "none here", "", (m.won & md::kCreatures) != 0 };
    p.fact[3] = { "Time", known ? Utf8(Clock(int(v.time))) : "", "", (m.won & md::kInTime) != 0 };
    if (known) {
        if (m.best > 0) p.fact[3].note = "best " + Utf8(Clock(int(m.best + 0.5)));
        if (m.target > 0) p.fact[3].note += (p.fact[3].note.empty() ? "medal " : " \xC2\xB7 medal ") + Utf8(Clock(int(m.target)));
    }
    for (int i = 0; i < 3; ++i) p.colour[i] = { v.colour_found[i], v.colour_total[i] };

    if (Fps()) {   // the time stands first, and the fourth medal is for Hard
        const std::string on = Utf8(ch::fps::At(ch::fps::kDifficulty).option[ChoiceNow(ch::fps::kDifficulty)].name);
        int down = 0, all = 0;
        const float time = shooter::LevelTime(down, all);
        p.fact[0] = { "Time", Utf8(Clock(int(time))), m.best > 0 ? "best on " + on + " " + Utf8(Clock(int(m.best + 0.5))) : m.won & md::kFinished ? "" : "not finished yet", (m.won & md::kFinished) != 0 };
        p.fact[2] = { "Creatures", all ? of(down, all) : "none here", "", (m.won & md::kCreatures) != 0 };
        p.fact[3] = { "Hard or Nightmare", m.won & md::kInTime ? "won" : "not yet", "", (m.won & md::kInTime) != 0 };
    }

    std::string how;
    for (int i = 0; i < fr::kChoiceRows; ++i) {
        if (Fps() && i == ch::fps::kExtra && ChoiceNow(i) == 0) continue;
        const int o = ChoiceNow(i);
        const std::string label = Utf8(ChoiceAt(i).label), name = o < 0 ? "Own" : Utf8(ChoiceAt(i).option[o].name);
        how += (how.empty() ? "" : " \xC2\xB7 ") + (Fps() ? i == ch::fps::kExtra ? name + " extra creatures" : i == ch::fps::kQuick ? name + " moves" : name : o < 0 ? "Own " + label : name);
    }
    p.how[0] = !Fps() && ch::NotOriginal(c).empty() ? "Everything original" : how;
    const int g = ch::GetGraphics(c);
    static const char* const camera[3] = { "Original camera", "Free camera", "First Person" };
    static const char* const weapons[3] = { "Detailed weapons", "Simple weapons", "Minimal weapons" };
    if (Fps()) p.how[1] = std::string(ch::fps::GetGraphics(c) ? "Blizzard graphics" : "Original graphics") + " \xC2\xB7 " + weapons[ch::fps::GetWeapons(c)];
    else p.how[1] = std::string(g == 1 ? "Rewrapped graphics" : g == 0 ? "Original graphics" : "Own graphics") + " \xC2\xB7 " + camera[CameraNow3()];
    p.howTitle = "How You Play";
    p.howDo = "Change";
    if (together) {                      // the friend, and the page where the two of them are
        const bool lead = gameplay::coop::Leading();
        p.howTitle = "Playing Together";
        p.how[0] = "With " + p.mate + (lead ? " \xC2\xB7 You lead" : " \xC2\xB7 They lead");
        p.how[1] = (lead ? gameplay::coop::MyRules(c).team : gameplay::coop::TeamNow().rules.team) ? Fps() ? "Team \xC2\xB7 Thaw each other" : "Team \xC2\xB7 Moves and goals for two" : "Free \xC2\xB7 The normal game, shared";
    }

    const int b = p.focus - fr::kPause0;
    p.hint = b == fr::kCheckpoint && together ? "Takes you to where they are in this level." : b == fr::kRestart && together ? "Begins this level again, for both of you." : b == fr::kCheckpoint ? Fps() ? "As after a fall. What you found stays found." : "Costs a life, as a fall does." : b == fr::kRestart ? "Begins this level again." : b == fr::kLeave ? run ? "The run ends: the next one begins with the first level." : "What you found in this level is lost."
           : p.pad ? "A: choose     B: back to the game" : "Enter: choose     Esc: back to the game";
    FillBoard(p, known ? set : kClassic);
}
void ShotPause() {                       // the developer's picture, where there is no game
    fr::View& p = g_view3;
    FillFrontLevel(p.card, 0, 0, 1);
    p.cardLine = "Original \xC2\xB7 Prologue";
    if (Fps()) {
        p.fact[0] = { "Time", "1:26", "best on Normal 1:58", true };
        p.fact[1] = { "Presents", "31 of 48", "", false };
        p.fact[2] = { "Creatures", "14 of 23", "", false };
        p.fact[3] = { "Hard or Nightmare", "not yet", "", false };
        p.colour[0] = { 24, 30 }; p.colour[1] = { 6, 15 }; p.colour[2] = { 1, 3 };
        FillBoard(p, 0);
        return;
    }
    p.fact[0] = { "Finished", "won", "", true };
    p.fact[1] = { "Presents", "31 of 48", "", false };
    p.fact[2] = { "Creatures", "4 of 9", "", false };
    p.fact[3] = { "Time", "0:48", "best 1:58 \xC2\xB7 medal 1:45", false };
    p.colour[0] = { 24, 30 }; p.colour[1] = { 6, 15 }; p.colour[2] = { 1, 3 };
    p.off[fr::kRestart] = false;
    FillBoard(p, 0);
}
