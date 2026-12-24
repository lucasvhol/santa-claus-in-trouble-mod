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
// "coop <chapter> <level> herd [nosy|naughty]" (v123): the creatures. The leader sets how they are, the partner's own settings say something else. By the
// time since both are in the level: 5 s the partner is put before a walker, 17 s the leader before another, 29 s both before a third, 41 s the partner
// before the first again and the leader beside them, swinging the sack. Four times a second where every creature is (build/herd_log.py).
// "fight": both stand in front of the same creature for 17 s each time (366, 368, one that throws) and lose nothing; the leader swings.
bool HerdSteps(double t, bool leads, int how, bool fight) {
    namespace hd = gameplay::herd;
    static double sample = 0;
    static int step = 0;
    static float death = -1.f;
    const auto say = [&](const char* what, const std::string& more) { Log("%s", ("check: " + std::string(what) + " " + std::to_string(Now()) + " " + more).c_str()); };
    if (Now() - sample > 0.25) {
        sample = Now();
        std::istringstream all(hd::Sample());
        std::string part;
        for (std::string w; all >> w;) { if (part.size() + w.size() > 150) { say("herd", part); part.clear(); } part += (part.empty() ? "" : " ") + w; }
        say("herd", part);
    }
    float d = -1.f;
    if (const uint8_t* p = game::Player()) game::ReadF(p + game::kPlayerDeath, d);
    if ((d >= 0.f) != (death >= 0.f)) say("-", d >= 0.f ? "he dies" : "he is back");
    death = d;
    auto& c = Cfg();
#ifndef SCIT_DEFINITIVE_BUILD
    if (step == 0) {
        namespace ch = core::choices;
        const int most = ch::At(ch::kCreatures).options - 1, mine = how == 2 ? most : how == 1 ? most - 1 : 0;
        ch::Set(c, ch::kCreatures, leads ? mine : mine == 0 ? most : 0);
        if (leads && how) c.creature_tough = fight ? 3 : 1;
        if (fight) gameplay::bells::endless = true;
        c.bells = 2;                         // (they live long enough to be hit, and to hit)
        c.santa_sack = 2;
    }
#endif
    if (step == 0) if (uint8_t* s = game::Session()) game::WriteI32(s + game::kSessLives, 40);
    // "restart": the partner's creature is after him while the leader starts the level again; all of them are to stand at their start in both.
    static const bool restart = [] { const char* all = std::getenv("SCIT_CHECK"); return all && std::strstr(all, "restart"); }();
    const auto put = [&](size_t nth, float side, uint32_t kind = 0, float far_ = 3.6f) {   // before the nth walker with floor there; kind 1: one that throws
        if (death >= 0.f) return;
        void* self = game::SantaController();
        std::vector<std::pair<uint32_t, game::Element>> all;
        game::ForEachElement([&](const game::Element& e) {
            uint32_t id = 0;
            float range = 0.f;
            game::ReadU32(e.type + game::kTypeId, id);
            game::ReadF(e.type + game::kTypeRange, range);
            if (kind ? game::IsCreatureType(e.type) && (kind == 1 ? e.behaviour == 16 && range > 1.f : id == kind && e.behaviour != 12) : (e.behaviour == 9 || e.behaviour == 13 || e.behaviour == 18) && game::IsCreatureType(e.type) && id != 366 && id != 367) all.push_back({ hd::IndexOf(e.elem), e });   // (not the giants)
            return true;
        });
        std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        size_t good = 0;
        for (const auto& [index, e] : all) {
            if (e.flags & 3) { ++good; if (good > nth) { say("-", "that one is beaten already"); return; } continue; }
            for (int k = 0; k < 24; ++k) {      // all round it, and nearer when there is no floor so far away
                const float a = 0.785398f * float(k % 8) + side, out = far_ * (k < 8 ? 1.f : k < 16 ? 0.75f : 0.55f), x = e.pos.x + out * std::cos(a), z = e.pos.z + out * std::sin(a);
                game::ray::Hit hit;
                if (!self || game::ray::Cast(self, x, e.pos.y + 2.f, z, 0.f, -1.f, 0.f, kind == 1 ? 9.f : 3.2f, hit) != 1) continue;
                if (good++ < nth) break;
                game::Teleport({ x, e.pos.y + 2.f - hit.dist + 0.1f, z });
                say("-", "put before creature #" + std::to_string(index));
                return;
            }
        }
        say("-", "NO SUCH CREATURE");
    };
    if (step == 0 && t > 2.0) {
        const auto r = hd::Rules();
        char b[160];
        std::snprintf(b, sizeof b, "the creatures here: fights %d, fierce %d, own attacks %d, speed %.2f, tough %d, attackers %d", int(r.fights), int(r.fierce), int(hd::OwnAttacks()), double(r.speed), r.tough, r.attackers);
        say("-", b);
        step = 1;
    }
    if (fight && step >= 1) {
        static const bool balls = std::strstr(std::getenv("SCIT_CHECK"), "throw") != nullptr;   // "throw": three that throw
        static const uint32_t kinds[] = { balls ? 1u : 366u, balls ? 1u : 368u, 1u };
        const auto nth = [&](int s) { return size_t(balls ? s : 0); };
        const auto out = [&](int s) { return balls || s == 2 ? 9.f : 8.f; };
        const int stage = (step - 1) / 2;
        if (stage < 3) {
            const double at = 4.0 + 17.0 * stage + (step % 2 ? 0.0 : 1.5);
            if (t > at) { ++step; if (leads == (stage != 1) ? !(step % 2) : step % 2) put(nth(stage), step % 2 ? 0.7854f : 0.f, kinds[stage], out(stage)); }
        }
        // Who it is after steps back again and again: from near it only runs at them, and what it does from afar would never be seen.
        static double again = 0.0;
        const int now = (step - 1) / 2 - (step % 2 ? 1 : 0);
        if (step >= 2 && now >= 0 && now < 3 && leads == (now != 1) && t > again) { if (again > 0.0) put(nth(now), 0.7854f * float(int(t) % 8), kinds[now], out(now)); again = t + 3.0; }
        g_testPad = leads && t > 12.0 && std::fmod(t - 4.0, 17.0) > 8.0 && std::fmod(t, 0.9) < 0.12 ? XINPUT_GAMEPAD_X : 0;
        static int pic = 0;
        static const double when[] = { 8.0, 12.0, 17.0, 25.0, 29.0, 34.0, 42.0, 46.0, 1e9 };
        if (t > when[pic]) { ++pic; tour::Request((leads ? L"h1-" : L"h2-") + std::to_wstring(int(t))); }
        if (t < 55.0) return false;
        Log("%s", "check: done");
        g_testPad = -1;
        return true;
    }
    if (step == 1 && t > 5.0) { step = 2; if (!leads) put(0, 0.f); }
    if (step == 2 && t > 17.0) { step = 3; if (leads) put(1, 0.f); }
    if (step == 3 && t > 29.0) { step = 4; put(2, leads ? 0.f : 3.14159f); }
    if (step == 4 && t > (restart ? 42.5 : 41.0)) { step = 5; if (!leads) put(0, 0.f); }
    if (step == 5 && t > 43.5) { step = 6; if (leads && !restart) put(0, 1.57f); }
    static uint32_t runs = 0;
    if (runs != game::LevelRuns()) { runs = game::LevelRuns(); say("-", "the level began again (" + std::to_string(runs) + ")"); }
    if (restart && step == 6 && leads && t > 45.5) { step = 7; say("-", "Restart is pressed"); PressPause(kCheckRestart); }
    if (restart) g_testPad = leads && t > 44.0 && t < 44.12 ? XINPUT_GAMEPAD_START : 0;
    else g_testPad = leads && t > 43.6 && t < 53.0 && std::fmod(t, 0.9) < 0.12 ? XINPUT_GAMEPAD_X : 0;
    static double shots[] = { 7.0, 9.0, 19.0, 21.0, 31.0, 46.0, 1e9 };
    static int pics = 0;
    if (t > shots[pics]) { ++pics; tour::Request((leads ? L"h1-" : L"h2-") + std::to_wstring(int(t))); }
    if (t < 55.0) return false;
    Log("%s", "check: done");
    g_testPad = -1;
    return true;
}
bool RunCoopCheck() {
    namespace co = gameplay::coop;
    namespace mv = gameplay::moving;
    static int state = 0, chapter = 1, level = 3, step = 0;
    static double since = 0, sample = 0, watch = 0;
    static uint32_t on = kScNone;
    static bool held = false, dead = false;
    static uint32_t runs = 0;
    static bool late = false, fight = false;
    static int herd = -1;                 // 0 as the game made them, 1 nosy, 2 naughty
    static int found = 0;
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all && !std::strncmp(all, "coop", 4) ? 1 : -1;
        if (state > 0) sscanf_s(all + 4, "%d %d", &chapter, &level), late = std::strstr(all, "late") != nullptr, fight = std::strstr(all, "fight") != nullptr, herd = !std::strstr(all, "herd") ? -1 : std::strstr(all, "naughty") ? 2 : std::strstr(all, "nosy") ? 1 : 0;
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
    if (herd >= 0) { if (HerdSteps(t, leads, herd, fight)) state = -2; return true; }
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
