// Developer check of co-op with two copies on one PC (coop_local = true; included in native_menu.cpp). SCIT_CHECK="coop <chapter> <level>" for both
// copies: the first invites and leads, the second joins. By the time since both are in the level: how the moving pieces stand, twice a second, on
// the PC's own clock, so that the two logs can be laid side by side (build/coop_log.py); 6 s the leader pauses, 13 s the partner starts the level
// again by the pause menu, 24 s the leader and 31 s the partner is put on a platform, 40 s the partner falls, 46 s the leader starts it again.
// "coop <chapter> <level> late": the leader plays first, finds three presents, and only then invites; the partner comes into the middle of it.
#ifdef SCIT_DEFINITIVE_BUILD
constexpr int kCheckRestart = int(book::kPause0) + int(book::kRestart);
#else
constexpr int kCheckRestart = int(front::kPause0) + int(front::kRestart);
#endif
bool RunCoopCheck() {
    namespace co = gameplay::coop;
    namespace mv = gameplay::moving;
    static int state = 0, chapter = 1, level = 3, step = 0;
    static double since = 0, sample = 0, watch = 0;
    static uint32_t on = kScNone;
    static bool held = false, dead = false;
    static uint32_t runs = 0;
    static bool late = false;
    static int found = 0;
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all && !std::strncmp(all, "coop", 4) ? 1 : -1;
        if (state > 0) sscanf_s(all + 4, "%d %d", &chapter, &level), late = std::strstr(all, "late") != nullptr;
        since = Now();
    }
    if (state < 0) return state == -2;
    const bool leads = core::instance::Index() == 0;
    const double now = Now(), t = now - since;
    const auto told = [&](const char* what, const std::string& more) { char b[600]; std::snprintf(b, sizeof b, "check: %s %.3f %s", what, now, more.c_str()); Log("%s", b); };
    const auto say = [&](const std::string& what) { told("-", what); };
    const auto shot = [&](const wchar_t* what) { tour::Request((leads ? L"c1-" : L"c2-") + std::wstring(what)); };
    const auto press = [&](double from, WORD b) { return t > from && t < from + 0.12 ? int(b) : 0; };
    if (state == 1) {                     // the main menu, then each other
        if (!game::WindowVisible(game::kDeskMainMenu) && !game::InLevel()) { g_testPad = std::fmod(now, 1.2) < 0.12 ? XINPUT_GAMEPAD_A : 0; if (t > 60) { say("NO MAIN MENU"); state = -2; Log("%s", "check: done"); } return true; }
        g_testPad = 0;
        const auto count = [&](const char* when) { int all = 0, got = 0; game::CountPresents(all, got); say(std::string(when) + ": " + std::to_string(got) + " of " + std::to_string(all) + " presents"); };
        if (late && leads && found < 5) {
            if (step == 0 && t > 2.0) { step = 1; core::kDefinitive ? StartShared(chapter, level, 0) : StartLevel(chapter, level); }
            if (game::InLevel() && now - sample > 1.5) {
                sample = now;
                if (++found > 4) { count("before anyone joins"); step = 0; since = now - 4.0; return true; }
                int nth = 0;
                game::ForEachElement([&](const game::Element& e) {
                    if (e.behaviour != game::kBehaviourPresent || (e.flags & 3) || ++nth < 2) return true;
                    game::Teleport({ e.pos.x, e.pos.y + 0.3f, e.pos.z });
                    return false;
                });
            }
            return true;
        }
        if (co::Active()) { say(leads ? "together, and I lead" : "together"); state = 2; since = now; return true; }
        if (now - watch > 2.0 && co::FriendCount() > 0 && co::SessionState() == 0 && (leads ? t > 4.0 : co::FriendInvitesMe(0))) { watch = now; co::PickFriend(0); }
        if (t > 60) { say("THE TWO DID NOT MEET"); state = -2; Log("%s", "check: done"); }
        return true;
    }
    if (state == 2) {
        if (leads && !late && t > 1.0 && step == 0) { step = 1; core::kDefinitive ? StartShared(chapter, level, 0) : StartLevel(chapter, level); }
        if (co::Together()) { say("both in the level"); state = 3; step = 0; since = now; runs = game::LevelRuns(); return true; }
        if (t > 50) { say("NOT BOTH IN THE LEVEL"); state = -2; Log("%s", "check: done"); }
        return true;
    }
    // Together in the level.
    if (now - sample > 0.5) {
        sample = now;
        told("at", mv::Sample());
    }
    if (held != game::Held()) { held = game::Held(); say(held ? "I wait for the other" : "I go on"); if (held) shot(L"waits"); }
    if (runs != game::LevelRuns()) {
        runs = game::LevelRuns();
        game::Vec3 p{};
        game::GetPos(p);
        char b[120];
        std::snprintf(b, sizeof b, "the level began again (%u), he is at %.1f %.1f %.1f", runs, double(p.x), double(p.y), double(p.z));
        say(b);
    }
    if (late && step == 0 && t > 3.0) {
        int all = 0, got = 0;
        game::CountPresents(all, got);
        say("together: " + std::to_string(got) + " of " + std::to_string(all) + " presents");
        shot(L"joined");
        Log("%s", "check: done");
        g_testPad = -1;
        state = -2;
        return true;
    }
    float death = -1.f;
    if (const uint8_t* p = game::Player()) game::ReadF(p + game::kPlayerDeath, death);
    if (dead != (death >= 0.f)) { dead = death >= 0.f; say(dead ? "he dies" : "he is back"); }
    // Where the other one is drawn against the piece they are on.
    if (const co::View v = co::Get(); v.show && now - watch > 0.25) {
        watch = now;
        const std::string r = co::RideText();
        if (!r.empty()) told("ride", r);
    }
    int pad = 0;
    const bool pause = t > 6.0 && t < 12.0;
    if (leads && pause) pad = press(6.0, XINPUT_GAMEPAD_START) | press(10.0, XINPUT_GAMEPAD_A);
    if (!leads && t > 13.0 && t < 20.0) {
        pad = press(13.0, XINPUT_GAMEPAD_START);
        if (step == 0 && t > 14.5) { step = 1; say("Restart is pressed"); PressPause(kCheckRestart); }
    }
    if (leads && t > 45.0 && t < 52.0) {
        pad = press(46.0, XINPUT_GAMEPAD_START);
        if (step < 5 && t > 47.5) { step = 5; say("Restart is pressed"); PressPause(kCheckRestart); }
    }
    g_testPad = pad;
    if (leads && step < 2 && t > 11.5) { step = 2; shot(L"after"); }
    const auto board = [&](bool contact) {
        gameplay::ride::Frame f;
        on = mv::Nearest(contact);
        if (on == kScNone || !mv::Drawn(on, f)) { say("no such piece here"); return; }
        const game::Vec3 to{ float(f.at.x), float(f.at.y) + 2.5f, float(f.at.z) };
        char b[120];
        std::snprintf(b, sizeof b, "onto piece %u at %.1f %.1f %.1f: %s", on, f.at.x, f.at.y, f.at.z, game::Teleport(to) ? "put there" : "FAILED");
        say(b);
    };
    if (leads && step < 3 && t > 24.0) { step = 3; board(false); }
    if (!leads && step < 3 && t > 31.0) { step = 3; board(true); }
    static int pics = 0;
    if (pics == 0 && t > 26.5) { pics = 1; shot(L"leader-rides"); }
    if (pics == 1 && t > 33.5) { pics = 2; shot(L"partner-rides"); }
    if (!leads && step < 4 && t > 40.0) {
        step = 4;
        say("he is dropped below the level");
        game::Vec3 p{};
        if (game::GetPos(p)) game::Teleport({ p.x, p.y - 60.f, p.z });
    }
    if (t > 56.0) { shot(L"end"); Log("%s", "check: done"); g_testPad = -1; state = -2; }
    return true;
}
