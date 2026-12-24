// Developer check of the four-choice menus, Rewrapped's and Blizzard's (included in native_menu.cpp). SCIT_CHECK holds runs separated by ';':
//   menu                          New Game with every card's levels and Before You Go, Extras, and every page of Settings, by pad
//   <set> <chapter> <level> [..]  a level by its Start button (set 0 the game's, 4 Way Home, 6 Rosso, 7 of 2002, 8 Advent; the others from 1), photographed at
//                                 the start, running, jumping, twice jumping and paused; the words after it: "naughty" (creatures), "nosy" (the milder ones), "only<id>" ("creatures", but these kinds alone, 14 s each), "at<x>,<y>,<z>" (he is put there), "swing" (and swings the sack), "creatures" (one of
//                                 each kind, looked at for 7 s; only once in a check), "stand<s>" (in front of one that leaves its path), "bells<n>", "effects" (Blizzard: warp and marks on the ground), "nopause",
//                                 "corners" (the mod's counters in each corner), "travel" (to the first checkpoint, and back to the start by its list; with "key" the list is opened by its key), "key" (restart by its key), "rossonight" (his levels by night), "music<n>" (the soundtrack), "suit<n>", "restart" (by the pause menu, after he ran on), "walls" (Reindeer: to the nearest
//                                 wall, down it, off it; every picture of it is written down) or "along" (a run along it, and off it)
//   quit                          the main menu's Quit
// Pictures: scit-shots\fc-<run>-<what>.png; "check: done" ends the log.
void RunFrontCheck() {
    struct Run { bool swing = false; game::Vec3 place{}; std::vector<uint32_t> only; bool menu = false, quit = false, nosy = false, naughty = false, creatures = false, effects = false, pause = true, restart = false, key = false, corners = false, travel = false, walls = false, along = false; int stand = 0, bells = -1; int set = 0, chapter = 1, level = 1, music = -1, suit = -1; };
    static std::vector<Run> runs;
    static size_t at = 0;
    static int state = 0, step = 0, tries = 0;
    static double since = 0;
    static game::Vec3 startAt{};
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
            if (!(in >> r.set >> r.chapter >> r.level)) continue;   // ("walls" is best tried at 0 5 1)
            while (in >> w) {
                if (w == "naughty") r.naughty = true;
                else if (w == "nosy") r.nosy = true;
                else if (w == "swing") r.swing = true;
                else if (w == "creatures") r.creatures = true;
                else if (w.rfind("at", 0) == 0) sscanf_s(w.c_str() + 2, "%f,%f,%f", &r.place.x, &r.place.y, &r.place.z);
                else if (w.rfind("only", 0) == 0) { r.creatures = true; r.only.push_back(uint32_t(atoi(w.c_str() + 4))); }
                else if (w == "effects") r.effects = true;
                else if (w.rfind("bells", 0) == 0) r.bells = std::clamp(atoi(w.c_str() + 5), 0, 2);
                else if (w.rfind("stand", 0) == 0) { r.creatures = true; r.stand = std::max(5, atoi(w.c_str() + 5)); }
                else if (w == "nopause") r.pause = false;
                else if (w == "restart") r.restart = true;
                else if (w == "corners") r.corners = true;
                else if (w == "travel") r.travel = true;
                else if (w == "key") r.restart = r.key = true;   // by the restart key
                else if (w == "rossonight") c.rosso_sky = false;
                else if (w == "walls" || w == "along") { r.walls = true; r.along = w == "along"; }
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
        if (r.nosy && !Fps()) ch::Set(c, ch::kCreatures, ch::At(ch::kCreatures).options - 2);
        if (r.naughty) { if (Fps()) ch::fps::Set(c, ch::fps::kDifficulty, 3); else ch::Set(c, ch::kCreatures, ch::At(ch::kCreatures).options - 1); }
        if (r.bells >= 0 && !Fps()) ch::Set(c, ch::kBells, r.bells);
        if (r.walls && !Fps()) { ch::Set(c, ch::kControls, 1); ch::Set(c, ch::kMoves, 2); }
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
        static bool twice = false, began = false;
        if (step == 0) twice = false;
        if (step == 1 && !began) { began = true; game::GetPos(startAt); }
        if (r.walls) { if (step == 0 && t < kShots[0].at) return; began = false; next(11); return; }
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
        began = false;
        next(r.travel ? 13 : r.corners ? 12 : r.restart ? 10 : r.effects ? 6 : r.creatures ? 7 : r.pause ? 8 : 9);
        return;
    }
    case 10: {  // Restart as a player does it: the pause menu, two down, A. He is where he began, and the level goes on
        static float gone = 0.f;
        static uint32_t runs0 = 0;
        game::Vec3 p{};
        const bool here = game::InLevel() && game::GetPos(p);
        const float off = here ? std::hypot(p.x - startAt.x, p.z - startAt.z) : 99.f;
        if (step == 0) { gone = off; runs0 = game::LevelRuns(); step = 1; }
        const bool again = r.key ? game::LevelRuns() != runs0 : gone > 1.5f;   // (by the key: he may stand at the start already)
        if (r.key) {
            static bool down = false;
            c.quick_restart_enabled = true; c.quick_restart_key = "F6"; NormalizeMasters(c); core::PluginMain::Instance().SyncBlizzard();
            DWORD front = 0;
            if (const HWND w = GetForegroundWindow()) GetWindowThreadProcessId(w, &front);
            static double from = 0.0;
            if (t < 0.45) from = from == 0.0 ? now : from;
            if (t >= 0.4 && t < 0.5 && !down && front != GetCurrentProcessId()) {   // it only counts in the front window: wait for that
                if (now - from > 8.0) { say("THE KEY: not tried, the game is not in front"); next(9); return; }
                since = now - 0.4;
                return;
            }
            if (const bool want = t > 0.5 && t < 0.7; want != down) { down = want; keybd_event(VK_F6, 0, want ? 0 : KEYEVENTF_KEYUP, 0); }
        } else g_testPad = held(0.3, XINPUT_GAMEPAD_START) | held(1.5, XINPUT_GAMEPAD_DPAD_DOWN) | held(2.0, XINPUT_GAMEPAD_DPAD_DOWN) | held(2.7, XINPUT_GAMEPAD_A);
        if (t < 3.5) return;
        g_testPad = 0;
        if (step == 1 && here && !g_front && !game::Paused() && off < 0.6f && again) { step = 2; since = now - 3.5; }
        if (step == 2 && t > 6.5) { shot(L"restarted"); say("Restart: he was " + std::to_string(int(gone * 10.f)) + " dm away and is back at the start"); next(r.pause ? 8 : 9); return; }
        if (step == 1 && t > 16) { say("RESTART DID NOTHING (" + std::to_string(int(off * 10.f)) + " dm from the start, was " + std::to_string(int(gone * 10.f)) + ")"); shot(L"norestart"); if (g_front) LeavePause(); next(9); }
        return;
    }
    case 12: {  // v126: all the mod's counters in each corner in turn
        static core::ModConfig was;
        static const wchar_t* const names[4] = { L"topleft", L"topright", L"bottomleft", L"bottomright" };
        if (step == 0) { was = c; c.show_fps_counter = c.show_frametime_graph = c.practice_mode = c.present_tracker = true; NormalizeMasters(c); core::PluginMain::Instance().SyncBlizzard(); step = 1; }
        const int k = int(t / 1.2);
        if (k < 4) { c.hud_corner = k; core::PluginMain::Instance().SyncBlizzard(); if (step == 1 + k && t > 1.2 * k + 0.8) { shot(names[k]); ++step; } return; }
        c.hud_corner = was.hud_corner; c.show_fps_counter = was.show_fps_counter; c.show_frametime_graph = was.show_frametime_graph; c.practice_mode = was.practice_mode; c.present_tracker = was.present_tracker;
        NormalizeMasters(c); core::PluginMain::Instance().SyncBlizzard();
        next(r.restart ? 10 : r.pause ? 8 : 9);
        return;
    }
    case 13: {  // v127: put on the nearest checkpoint; its sign, the list, back to the start, and the list closed there again
        namespace tr = gameplay::travel;
        static bool down = false;
        game::Vec3 p{};
        game::GetPos(p);
        if (Fps()) c.blizzard_travel = true; else { c.checkpoint_travel = true; NormalizeMasters(c); }
        core::PluginMain::Instance().SyncBlizzard();
        const auto ask = [&](double from) {   // Y, or the key while the game is in front
            if (!r.key) { g_testPad = held(from, XINPUT_GAMEPAD_Y); return; }
            const BYTE vk = Fps() ? BYTE(c.blizzard_keys.v[core::bkeys::kTravel]) : BYTE('E');
            DWORD front = 0;
            if (const HWND w = GetForegroundWindow()) GetWindowThreadProcessId(w, &front);
            if (const bool want = t > from && t < from + 0.12 && front == GetCurrentProcessId(); want != down) { down = want; keybd_event(vk, 0, want ? 0 : KEYEVENTF_KEYUP, 0); }
        };
        const auto stop = [&](const char* why) { say(std::string("TRAVEL: ") + why); shot(L"travelfails"); g_testPad = 0; next(9); };
        if (step == 0) {
            game::Vec3 best{};
            float d = 1e9f;
            game::ForEachElement([&](const game::Element& e) {
                if (e.behaviour == game::kBehaviourSavepoint) if (const float k = std::hypot(e.pos.x - p.x, e.pos.z - p.z); k < d) { d = k; best = e.pos; }
                return true;
            });
            if (d > 1e8f) { stop("no checkpoint in this level"); return; }
            game::Teleport({ best.x, best.y + 0.3f, best.z });
            say("travel: put on a checkpoint " + std::to_string(int(d)) + " m away");
            step = 1; since = now;
            return;
        }
        if (step == 1) { if (t < 2.5) return; if (!tr::Get().prompt) { if (t > 8) stop("no sign at the checkpoint"); return; } shot(L"sign"); step = 2; since = now; return; }
        if (step == 2) {
            ask(0.4);
            if (t < 1.4) return;
            if (!tr::Get().open) { stop("the list did not open"); return; }
            say("travel: the list is open, " + std::to_string(tr::Get().rows.size()) + " places, by " + (r.key ? "the key " + tr::KeyName() : std::string("Y")) + (Fps() ? shooter::Playing() ? ", THE FIGHT GOES ON" : ", the fight waits" : ""));
            shot(L"list"); step = 3; since = now;
            return;
        }
        if (step == 3) {
            g_testPad = held(0.4, XINPUT_GAMEPAD_DPAD_UP) | held(1.0, XINPUT_GAMEPAD_A);
            if (t < 3.2) return;
            const float off = std::hypot(p.x - startAt.x, p.z - startAt.z);
            if (tr::Get().open || off > 3.f) { stop("still at the checkpoint"); return; }
            say("travel: he is at the start, sign " + std::string(tr::Get().prompt ? "there" : "NOT THERE") + ", " + (Fps() ? shooter::Playing() ? "and plays on" : "BUT NOTHING GOES ON" : ""));
            shot(L"back"); step = 4; since = now;
            return;
        }
        if (step == 4) { ask(0.4); if (t < 1.2) return; if (!tr::Get().open) { stop("the list did not open at the start"); return; } step = 5; since = now; return; }
        if (step == 5) {
            g_testPad = held(0.3, XINPUT_GAMEPAD_B);
            if (t < 1.4) return;
            say(tr::Get().open || game::Paused() ? "travel: THE LIST DID NOT CLOSE" : "travel: closed by B, the level goes on");
            step = 6; since = now;
            return;
        }
        next(r.corners ? 12 : r.restart ? 10 : r.effects ? 6 : r.creatures ? 7 : r.pause ? 8 : 9);
        return;
    }
    case 11: {  // the nearest wall: turn to it, run, jump, slide down it, jump off it
        static float to = 0.f, wall = 0.f, was = 0.f;
        static int frame = 0;
        static bool jumped = false, off = false;
        static double jumpAt = 0, offAt = 0, turned = 0;
        static float to2 = 0.f;
        game::Vec3 p{};
        uint8_t* pl = game::Player();
        void* self = game::SantaController();
        if (!pl || !self || !game::GetPos(p)) return;
        const auto ahead = [&](float yaw, float up, float far_) {
            const float a = yaw * 3.14159265f / 180.f;
            game::ray::Hit h;
            return game::ray::Cast(self, p.x, p.y + up, p.z, std::sin(a), 0.f, std::cos(a), far_, h) == 1 && std::fabs(h.ny) < 0.2f ? h.dist : 99.f;
        };
        if (step == 0) {
            wall = 99.f;
            for (int k = 0; k < 48; ++k) {
                const float yaw = float(k) * 7.5f, low = ahead(yaw, 0.6f, 16.f), high = ahead(yaw, 2.6f, 16.f), top = ahead(yaw, 3.6f, 16.f);
                if (low < 90.f && high < 90.f && top < 90.f && std::fabs(low - high) < 0.6f && low < wall) { wall = low; to = yaw; }
            }
            if (wall > 90.f) { say("no wall near here"); next(9); return; }
            say("a wall " + std::to_string(int(wall * 10.f)) + " dm away, towards " + std::to_string(int(to)));
            step = 1; frame = 0; jumped = off = false;
        }
        if (step == 1) {                       // the camera behind him, looking at it
            game::WriteF(pl + game::kPlayerYaw, to);
            if (t > 0.1 && t < 0.2) gameplay::analog::SwingBehind();
            if (t < 1.4) return;
            step = 2;
            turned = 0;
        }
        const float d = ahead(to, 0.8f, 16.f);
        g_testAhead = t < 1.4 + 6.0;
        if (r.along && !turned && d < 0.9f) {   // (the wall's own direction: the ray may have met it at a slant)
            const float a = to * 3.14159265f / 180.f;
            game::ray::Hit h;
            turned = t;
            to2 = (game::ray::Cast(self, p.x, p.y + 0.8f, p.z, std::sin(a), 0.f, std::cos(a), 3.f, h) == 1 ? std::atan2(-h.nx, -h.nz) * 57.29578f : to) + 84.f;
        }
        if (turned > 0) {                      // at the wall: turn along it, look that way, run on
            if (t - turned < 0.6) { g_testAhead = false; game::WriteF(pl + game::kPlayerYaw, to2); if (t - turned > 0.05 && t - turned < 0.2) gameplay::analog::SwingBehind(); }
            else if (!jumped && t - turned > 0.85) { jumped = true; jumpAt = t; }
        } else if (!r.along && !jumped && d < 1.7f) { jumped = true; jumpAt = t; }
        float vy = 0.f, yaw = 0.f, air = 0.f;
        game::Vec3 v{};
        if (game::GetVelocity(v)) vy = v.y;
        game::ReadF(pl + game::kPlayerYaw, yaw);
        game::ReadF(pl + game::kPlayerAirTime, air);
        if (jumped && !off && t - jumpAt > (r.along ? 0.8 : 1.6)) { off = true; offAt = t; }
        g_testPad = (jumped && t - jumpAt < 0.12) || (off && t - offAt < 0.12) ? int(XINPUT_GAMEPAD_A) : 0;
        if (jumped && t - jumpAt < 3.0) {
            char w[170];
            std::snprintf(w, sizeof w, "wall %3d t %.3f dist %.2f up %.2f vy %.2f yaw %.0f (%.0f) air %.2f clip %s", frame, t - jumpAt, double(d), double(p.y), double(vy), double(yaw), double(yaw - was), double(air), gameplay::moves::GetMotion().grounded ? "ground" : "air");
            Log("%s", w);
            ++frame;
        }
        was = yaw;
        struct Pic { double at; const wchar_t* name; bool afterOff; };
        static constexpr Pic kRun[] = { { 0.30, L"run1", false }, { 0.42, L"run2", false }, { 0.55, L"run3", false }, { 0.10, L"kick", true } };
        static constexpr Pic kPics[] = { { 1.30, L"slide", false }, { 0.10, L"kick1", true }, { 0.25, L"kick2", true }, { 0.45, L"kick3", true } };
        if (step >= 2 && step < 6) { const Pic& k = r.along ? kRun[step - 2] : kPics[step - 2]; if (k.afterOff ? off && t - offAt >= k.at : jumped && t - jumpAt >= k.at) { shot(k.name); ++step; } }
        if ((jumped && t - jumpAt > 3.2) || t > 9.0) { g_testAhead = false; g_testPad = 0; if (!jumped) say("he did not get to the wall"); next(9); }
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
        g_checkStand = r.stand;
        g_checkOnly = r.only;
        g_checkAt = r.place;
        g_checkSwing = r.swing;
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
        if (step == 7) {   // Play Together, alone: down to the last item and out by B
            HookDeskCommand(game::Desk(), nullptr, 0, kCmdExtrasBack, 0);
            HookDeskCommand(game::Desk(), nullptr, 0, kCmdCoopMain, 0);
            say(g_front == fr::kTogether ? "Play Together, the button: " + g_view3.team.go : std::string("PLAY TOGETHER NOT OPEN"));
            step = 11; since = now;
            return;
        }
        if (step == 11) { if (t < 0.9) return; shot(L"together"); step = 12; since = now; return; }
        if (step == 12) { g_testPad = held(0.3, XINPUT_GAMEPAD_B); if (t < 1.2) return; say(g_front ? "PLAY TOGETHER STILL OPEN" : "back in the main menu"); step = 13; return; }
        if (step == 13) { OpenSettings(0); say(g_front == fr::kSettings ? "Settings" : "SETTINGS NOT OPEN"); step = 8; since = now; return; }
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
