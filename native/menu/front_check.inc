// Developer check of the four-choice menus, Rewrapped's and Blizzard's (included in native_menu.cpp). SCIT_CHECK holds runs separated by ';':
//   menu                          New Game with every card's levels and Before You Go, Extras, and every page of Settings, by pad
//   <set> <chapter> <level> [..]  a level by its Start button (set 0 the game's, 4 Way Home, 6 Rosso, 7 of 2002, 8 Advent; the others from 1), photographed at
//                                 the start, running, jumping, twice jumping and paused; the words after it: "naughty" (creatures), "creatures" (one of
//                                 each kind, looked at for 7 s; only once in a check), "effects" (Blizzard: warp and marks on the ground), "nopause",
//                                 "music<n>" (the soundtrack), "suit<n>"
//   quit                          the main menu's Quit
// Pictures: scit-shots\fc-<run>-<what>.png; "check: done" ends the log.
void RunFrontCheck() {
    struct Run { bool menu = false, quit = false, naughty = false, creatures = false, effects = false, pause = true; int set = 0, chapter = 1, level = 1, music = -1, suit = -1; };
    static std::vector<Run> runs;
    static size_t at = 0;
    static int state = 0, step = 0, tries = 0;
    static double since = 0;
    if (state < 0) return;
    const double now = Now();
    auto& c = Cfg();
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all ? 1 : -1;
        if (!all) return;
        std::istringstream list(all);
        for (std::string one; std::getline(list, one, ';');) {
            std::istringstream in(one);
            Run r;
            std::string w;
            if (one == "menu" || one == "quit") { (one == "menu" ? r.menu : r.quit) = true; runs.push_back(r); continue; }
            if (!(in >> r.set >> r.chapter >> r.level)) continue;
            while (in >> w) {
                if (w == "naughty") r.naughty = true;
                else if (w == "creatures") r.creatures = true;
                else if (w == "effects") r.effects = true;
                else if (w == "nopause") r.pause = false;
                else if (w.rfind("music", 0) == 0) r.music = atoi(w.c_str() + 5);
                else if (w.rfind("suit", 0) == 0) r.suit = atoi(w.c_str() + 4);
            }
            runs.push_back(r);
        }
        since = now;
    }
    if (tour::Pending()) return;
    const auto next = [&](int s) { state = s; since = now; step = 0; };
    const auto shot = [&](const std::wstring& what) { tour::Request(L"fc-" + std::to_wstring(at + 1) + L"-" + what); };
    const auto say = [&](const std::string& what) { Log("check: %s", what.c_str()); };
    if (at >= runs.size()) { g_testPad = -1; g_testAhead = false; state = -1; say("done"); return; }
    const Run& r = runs[at];
    const double t = now - since;
    const auto held = [&](double from, WORD b) { return t > from && t < from + 0.12 ? int(b) : 0; };
    switch (state) {
    case 1:   // the main menu; out of a level first
        g_testAhead = false;
        if (game::InLevel()) {
            if (t < 0.5) return;
            if (g_front) LeavePause();
            g_testPad = 0;
            Command(8, 1);
            since = now + 3.0;
            return;
        }
        if (!g_front && !game::WindowVisible(game::kDeskMainMenu)) { g_testPad = std::fmod(now, 1.2) < 0.12 ? XINPUT_GAMEPAD_A : 0; since = now; return; }   // the window after a level
        g_testPad = 0;
        if (g_front) { CloseFront(false); since = now; return; }
        if (t < 2.0) return;
        if (at == 0 && step == 0) { shot(L"main"); step = 1; return; }
        if (r.quit) { say("quitting to the desktop"); g_testPad = -1; state = -1; GameCommand(5, 0); return; }
        tries = 0;
        next(r.menu ? 20 : 2);
        return;
    case 2:   // New Game as the game sends it, then this level's Before You Go with the focus on Start
        SetCursorPos(4, 4);   // (where the pointer rests it holds the focus)
        HookDeskCommand(game::Desk(), nullptr, 0, kCmdNewGame, 0);
        if (g_front != fr::kSets && g_front != fr::kLevels) { say("NEW GAME DID NOT OPEN"); ++at; next(1); return; }
        if (std::find(g_fSets.begin(), g_fSets.end(), r.set) == g_fSets.end()) { say("this set of levels is NOT HERE"); ++at; next(1); return; }
        if (r.naughty) { if (Fps()) ch::fps::Set(c, ch::fps::kDifficulty, 3); else ch::Set(c, ch::kCreatures, ch::At(ch::kCreatures).options - 1); }
        if (r.music >= 0) c.music_source = r.music;
        if (r.suit >= 0) c.suit_colour = r.suit;
        g_fSet = r.set; g_fChapter = g_fShown[r.set] = r.chapter - 1; g_fLevel = r.level - 1;
        ShowFront(fr::kGo, fr::kStart);
        next(3);
        return;
    case 3:   // the first press may only wake the pad: Start is pressed until a level comes
        g_testPad = held(0.4, XINPUT_GAMEPAD_A);
        if (!g_front) { g_testPad = 0; next(4); return; }
        if (t < 1.2) return;
        if (++tries > 6) { say("THE LEVEL DID NOT TAKE THE PRESS (focus " + std::to_string(g_view3.focus) + ")"); CloseFront(false); ++at; next(1); return; }
        since = now;
        return;
    case 4:
        if (!game::InLevel() || (Fps() && !shooter::Active())) { if (t > 40) { say("THE LEVEL DID NOT COME"); ++at; next(1); } return; }
        next(5);
        return;
    case 5: {   // he stands, runs, jumps, and jumps again (not within 0.5 s: the game takes none before that)
        struct Shot { double at; const wchar_t* name; };
        static constexpr Shot kShots[] = { { 2.8, L"start" }, { 4.2, L"run" }, { 4.9, L"jump" }, { 5.45, L"again" } };
        static bool twice = false;
        if (step == 0) twice = false;
        g_testAhead = t > 3.4 && t < 4.4;
        g_testPad = held(4.5, XINPUT_GAMEPAD_A) | held(5.15, XINPUT_GAMEPAD_A);
        uint32_t flags = 0;
        if (const uint8_t* p = game::Player(); p && game::ReadU32(p + game::kPlayerFlags, flags) && (flags & 4u)) twice = true;
        if (step < int(std::size(kShots)) && t >= kShots[step].at) { shot(kShots[step].name); ++step; return; }
        if (t < 6.8) return;
        g_testPad = 0;
        float death = -1.f;
        if (const uint8_t* p = game::Player()) game::ReadF(p + game::kPlayerDeath, death);
        say("run " + std::to_string(at + 1) + ": " + Narrow(FrontLevel(r.set, r.chapter - 1, r.level - 1)) + ", second jump " + (twice ? "yes" : "no") + ", " + (death < 0.f ? "alive" : "DEAD") + ", soundtrack " +
            std::to_string(c.music_source) + ": " + Narrow(audio::music::TrackTitle()));
        next(r.effects ? 6 : r.creatures ? 7 : r.pause ? 8 : 9);
        return;
    }
    case 6: {   // Blizzard's own: a warp, and every mark on the ground
        struct Shot { double at; int demo; const wchar_t* name; };
        static constexpr Shot kShots[] = { { 0.1, 0, nullptr }, { 0.3, 1, nullptr }, { 1.0, -1, L"warp" }, { 3.3, 2, nullptr }, { 3.8, -1, L"marks1" }, { 4.9, -1, L"marks2" }, { 5.9, -1, L"marks3" } };
        if (step >= int(std::size(kShots))) { next(r.creatures ? 7 : r.pause ? 8 : 9); return; }
        if (t < kShots[step].at) return;
        if (kShots[step].demo >= 0) shooter::Demo(kShots[step].demo);
        if (kShots[step].name) shot(kShots[step].name);
        ++step;
        return;
    }
    case 7:
        if (CheckCreatures()) next(r.pause ? 8 : 9);
        return;
    case 8:   // the pause menu, its Settings, and back into the level, all by pad
        g_testPad = held(0.2, XINPUT_GAMEPAD_START) | held(2.4, XINPUT_GAMEPAD_A);
        if (step == 0 && t > 1.6) { say(g_front == fr::kPause ? "paused" : "THE PAUSE MENU IS NOT THERE"); shot(L"paused"); step = 1; return; }
        if (t < 3.4) return;
        say(g_front || game::Paused() ? "RESUME DID NOT GO ON" : "on with the level");
        next(9);
        return;
    case 9:
        ++at;
        next(1);
        return;
    case 20: {   // the menus: every set's card, its levels, Before You Go; Extras; Settings
        static int set = 0, cat = 0;
        if (step == 0) {
            if (tries == 0) { set = cat = 0; tries = 1; }
            SetCursorPos(4, 4);
            HookDeskCommand(game::Desk(), nullptr, 0, kCmdNewGame, 0);
            say(std::string("New Game: ") + (g_front == fr::kSets ? "the cards" : g_front == fr::kLevels ? "one set, its levels" : "NOT OPEN") + ", " + std::to_string(g_fSets.size()) + " sets");
            step = 1; since = now;
            return;
        }
        if (step == 1) { if (t < 0.9) return; if (set == 0) shot(L"sets"); step = 2; since = now; return; }
        if (step == 2) {   // the card, by A
            if (g_front == fr::kSets && t < 0.2) { g_view3.focus = fr::kSet0 + set; FillFront(); return; }
            g_testPad = g_front == fr::kSets ? held(0.3, XINPUT_GAMEPAD_A) : 0;
            if (t < 1.0) return;
            say("set " + std::to_string(g_fSets[size_t(set)]) + ": " + (g_front == fr::kLevels ? "its levels" : "NOT ITS LEVELS"));
            shot(L"levels" + std::to_wstring(g_fSets[size_t(set)]));
            step = 3; since = now;
            return;
        }
        if (step == 3) {   // the level that has the focus, by A
            if (g_front == fr::kLevels && t < 0.2) { g_view3.focus = fr::kLevel0; FillFront(); return; }
            g_testPad = held(0.3, XINPUT_GAMEPAD_A);
            if (t < 1.2) return;
            say("set " + std::to_string(g_fSets[size_t(set)]) + ": " + (g_front == fr::kGo ? "Before You Go" : "NOT BEFORE YOU GO"));
            shot(L"go" + std::to_wstring(g_fSets[size_t(set)]));
            step = 4; since = now;
            return;
        }
        if (step == 4) {   // back by B until the main menu is there
            g_testPad = std::fmod(t, 0.5) > 0.3 && std::fmod(t, 0.5) < 0.42 ? XINPUT_GAMEPAD_B : 0;
            if (g_front && t < 4.0) return;
            if (g_front) { say("B DOES NOT GO BACK"); CloseFront(false); }
            g_testPad = 0;
            ++set;
            step = set < int(g_fSets.size()) ? 0 : 5;
            since = now;
            return;
        }
        if (step == 5) { if (t < 0.6) return; HookDeskCommand(game::Desk(), nullptr, 0, kCmdExtras, 0); step = 6; since = now; return; }
        if (step == 6) { if (t < 0.9) return; shot(L"extras"); step = 7; since = now; return; }
        if (step == 7) { HookDeskCommand(game::Desk(), nullptr, 0, kCmdExtrasBack, 0); OpenSettings(0); say(g_front == fr::kSettings ? "Settings" : "SETTINGS NOT OPEN"); step = 8; since = now; return; }
        if (step == 8) {
            if (t < 0.8) return;
            shot(L"settings" + std::to_wstring(cat));
            step = 10;
            return;
        }
        if (step == 10) {   // the picture is taken: the next page
            step = ++cat < int(SetCategories().size()) ? 8 : 9;
            if (step == 8) ChooseCategory(cat, false);
            since = now;
            return;
        }
        g_testPad = held(0.3, XINPUT_GAMEPAD_B) | held(0.8, XINPUT_GAMEPAD_B);
        if (t < 1.4) return;
        say(g_front ? "SETTINGS STILL OPEN" : "back in the main menu");
        ++at;
        next(1);
        return;
    }
    }
}
