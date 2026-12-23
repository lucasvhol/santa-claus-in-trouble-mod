// Developer check of the Definitive edition (included in native_menu.cpp). SCIT_CHECK holds runs separated by ';':
//   <chapter id: 71-76 Rosso's, 0 the levels of 2002, -1..-5 the HD game's> <level> <hero 0-2> <looks 0 original, 1 remake, 2 Santa of 2002, 3 HD> [day] [s<speed>] [x y z ...]
// From the main menu each one is started from its picture on the Levels screen, pressed with the self-test's pad, and photographed: the
// start, a jump, and each place given (he is put there). scit-shots\def-<run>-<n>.png; "check: done" ends the log.
// "moves" (after the looks): 3D analog, the dash, the attack and the finder on: a dash on the ground and in the air, the finder, then walking
// creatures attacked with both attacks (def-<run>-dash, -airdash, -finder, -hit1 ..; the log says whether each is gone). All off again afterwards.
// "day": Santa's level is turned from night to day at the end and photographed again (def-<run>-day.png).
// "look" (in place of "moves"): the free camera: level, tilted all the way up and down, then after a run, when it has to be level again.
// "front" (there too): the hero near by: standing, running, then turned to the camera, standing and jumping.
// "eyes" (there too): the first-person view: standing, running, a jump, looking down.
// "items<0-3><0-3>" (there too, after "eyes"): what lies about and whose sound effects, as the settings count them: beside a thing to collect,
// on it, then with the next kind chosen while he stands there (def-<run>-item.png, -item2.png); the log has the count and the effects heard.
// "ground" (there too): Grounded Scenery on Partial, then on Full, where he starts and at each place given: a picture of both (def-<run>-<n>-partial.png,
// -full.png), and in the log how long a picture takes. No jump.
// "quit" (last): back to the main menu and its Quit; tools/gamerun.ps1 -Quit times how long the game takes to go.
// "menu": the screens before a level by pad, for each game, then Extras. "screen": Windowed and Borderless chosen on the Display page by pad, and the window
// measured then, 17 s later and with the menu closed; "window": only measured (after a restart).
// "mouse": the same with the real pointer over each item, then the press a click on it makes (clicks made by a program do not reach the game).
// A crash during the check says where: the first access violation inside the game's own code, with the calls on the stack.
LONG CALLBACK CheckCrash(EXCEPTION_POINTERS* e) {
    static bool said = false;
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const CONTEXT& r = *e->ContextRecord;
    if (said || e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r.Eip < base + 0x1000 || r.Eip > base + 0x245000) return EXCEPTION_CONTINUE_SEARCH;
    said = true;
    char where[240];
    std::snprintf(where, sizeof where, "check: CRASH at %05X reading %08X; eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X", unsigned(r.Eip - base),
                  unsigned(e->ExceptionRecord->ExceptionInformation[1]), unsigned(r.Eax), unsigned(r.Ebx), unsigned(r.Ecx), unsigned(r.Edx), unsigned(r.Esi), unsigned(r.Edi));
    Log("%s", where);
    std::string calls;
    const auto* s = reinterpret_cast<const uint32_t*>(r.Esp);
    const auto* top = reinterpret_cast<const uint32_t*>(__readfsdword(4));
    int n = 0;
    for (int i = 0; i < 700 && s + i < top && n < 40; ++i) {
        if (s[i] < base + 0x1000 || s[i] > base + 0x245000 || *reinterpret_cast<const uint8_t*>(s[i] - 5) != 0xE8) continue;
        char t[16];
        std::snprintf(t, sizeof t, " %05X", unsigned(s[i] - base));
        calls += t;
        ++n;
    }
    Log("check: calls%s", calls.c_str());
    return EXCEPTION_CONTINUE_SEARCH;
}
void RunDefinitiveCheck() {
    struct Run { int items = -1, effects = 0; bool menu = false, book = false, quit = false, day = false, moves = false, look = false, eyes = false, front = false, ground = false, restart = false; int screen = 0; bool mouse = false; int id = 0, level = 1, hero = 0, looks = 1; float speed = 0.f; std::vector<game::Vec3> places; };
    static std::vector<Run> runs;
    static size_t at = 0, place = 0;
    static int state = 0, tries = 0;
    static double since = 0;
    static bool movesDone = false;
    if (state < 0) return;
    const double now = Now();
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all ? 1 : -1;
        if (!all) return;
        AddVectoredExceptionHandler(1, CheckCrash);
        std::istringstream list(all);
        for (std::string one; std::getline(list, one, ';');) {
            std::istringstream in(one);
            Run r;
            if (one == "menu") { r.menu = true; runs.push_back(r); continue; }
            if (one == "settings") { r.book = true; runs.push_back(r); continue; }
            if (one == "quit") { r.quit = true; runs.push_back(r); continue; }
            if (one == "mouse") { r.mouse = true; runs.push_back(r); continue; }
            if (one == "screen" || one == "window") { r.screen = one == "screen" ? 1 : 2; runs.push_back(r); continue; }
            if (!(in >> r.id >> r.level)) continue;
            in >> r.hero >> r.looks;
            if ((in >> std::ws).peek() == 'b') { std::string w; in >> w; r.book = true; }   // Settings over the paused level
            if ((in >> std::ws).peek() == 'm') { std::string w; in >> w; r.moves = true; }
            if ((in >> std::ws).peek() == 'l') { std::string w; in >> w; r.look = true; }
            if ((in >> std::ws).peek() == 'f') { std::string w; in >> w; r.front = true; }
            if ((in >> std::ws).peek() == 'g') { std::string w; in >> w; r.ground = true; }
            if ((in >> std::ws).peek() == 'e') { std::string w; in >> w; r.eyes = true; }
            if ((in >> std::ws).peek() == 'r') { std::string w; in >> w; r.restart = true; }   // Restart by the pause menu
            if ((in >> std::ws).peek() == 'i') { std::string w; in >> w; if (w.size() > 6) { r.items = std::clamp(w[5] - '0', 0, 3); r.effects = std::clamp(w[6] - '0', 0, 3); } }
            if ((in >> std::ws).peek() == 'd') { std::string w; in >> w; r.day = true; }
            if ((in >> std::ws).peek() == 's') { in.get(); in >> r.speed; }
            for (game::Vec3 p{}; in >> p.x >> p.y >> p.z;) r.places.push_back(p);
            runs.push_back(r);
        }
        since = now;
    }
    if (tour::Pending()) return;
    auto& c = Cfg();
    const auto next = [&](int s) { state = s; since = now; };
    const auto shot = [&](const wchar_t* what) { tour::Request(L"def-" + std::to_wstring(at + 1) + L"-" + what); };
    if (at >= runs.size()) { g_testPad = -1; state = -1; Log("check: done"); return; }
    const Run& r = runs[at];
    switch (state) {
    case 1:   // the main menu; from a level by the pause menu's Quit
        if (game::InLevel()) {
            if (now - since < 0.5) return;
            if (g_bookOpen) CloseBook(false);
            g_testPad = 0;
            Later(8, 1);   // the pause menu's Leave Level
            since = now + 3.0;
            return;
        }
        if (!g_open && !game::WindowVisible(game::kDeskMainMenu)) {   // the window after a level: Continue
            const double t = std::fmod(now, 1.2);
            g_testPad = t < 0.12 ? XINPUT_GAMEPAD_A : 0;
            since = now;
            return;
        }
        g_testPad = 0;
        if (g_open) { since = now; return; }
        if (now - since < 2.0) return;
        if (r.quit) { Log("check: %s", "quitting to the desktop"); g_testPad = -1; state = -1; GameCommand(5, 0); return; }   // the main menu's Quit button
        if (r.menu) { if (at == 0) shot(L"main"); tries = 0; next(20); return; }
        if (r.mouse) { tries = 0; next(40); return; }
        if (r.book && !r.id) { tries = 0; next(50); return; }
        if (r.screen) { tries = 0; next(30); return; }
        core::presets::SetGraphics(c, r.looks == 0 ? 0 : r.looks == 3 ? 1 : 2);
        if (r.looks == 2) { c.santa_look = 0; c.plusSuit = false; }
        c.hero = r.hero;
        if (r.day) c.santa_sky = false;   // from night to day while it is played
        c.santa_speed = r.speed > 0.f ? r.speed : 1.f;
        c.collectibles = std::max(0, r.items);
        c.sound_source = r.effects;
        c.chapter_levels = r.id == 0 ? 7 : r.id > 70 ? 6 : 0;
        if (at == 0) shot(L"main");
        next(2);
        return;
    case 2:
        if (now - since < 0.4) return;
        SetCursorPos(4, 4);   // the pointer off the cards: where it rests it holds the focus
        if (!OpenGames()) { Log("check: %s", "the menu did not open"); ++at; next(1); return; }
        g_testPad = 0;
        tries = 0;
        next(3);
        return;
    case 3:   // the first press only wakes the pad's focus, on the first button: it is made before a level is chosen
        g_testPad = now - since > 0.1 && now - since < 0.22 ? XINPUT_GAMEPAD_DPAD_RIGHT : 0;
        if (now - since < 0.7) return;
        ShowLevels(r.id == 0 ? (r.level - 1) / 4 : r.id > 70 ? r.id - 71 : -r.id - 1, r.id == 0 ? (r.level - 1) % 4 : r.level - (r.id > 70 ? scit::random::FirstLevelOf(r.id) : 1));
        next(4);
        return;
    case 4:   // A, held 0.12 s: Before You Go with the focus on Start, then the level
        g_testPad = now - since > 0.3 && now - since < 0.42 ? XINPUT_GAMEPAD_A : 0;
        if (now - since < 1.5) return;
        if (!g_bookOpen) { g_testPad = 0; next(5); return; }
        if (std::getenv("SCIT_CHECK_JUMP")) { POINT pt{}; GetCursorPos(&pt); Log("check: press %s", (std::to_string(tries) + ": screen " + std::to_string(g_book.screen) + ", focus " + std::to_string(g_book.focus) + ", pointer " + std::to_string(pt.x) + " " + std::to_string(pt.y)).c_str()); }
        if (++tries > 5) { Log("check: the level did not take the press (focus %s)", std::to_string(g_book.focus).c_str()); ++at; CloseBook(false); next(1); return; }
        since = now;
        return;
    case 5:
        if (!game::InLevel()) { if (now - since > 30) { Log("check: %s", "the level did not come"); ++at; next(1); } return; }
        place = 0;
        next(6);
        return;
    case 6: {
        const double t = now - since;
        if (t < 2.6) return;
        shot(L"start");
        Log("check: run %s: %s", std::to_string(at + 1).c_str(), gameplay::heroes::At(gameplay::heroes::Playing()).name);
        next(r.restart ? 60 : r.ground ? 19 : 7);
        return;
    }
    case 60: {   // v120: he runs a little, then the pause menu, two down, A: he is back where he began
        static game::Vec3 startAt{};
        static float gone = 0.f;
        static int step = 0;
        const double t = now - since;
        game::Vec3 p{};
        const bool here = game::InLevel() && game::GetPos(p);
        if (t < 0.1) { step = 0; if (here) startAt = p; return; }
        const float off = here ? std::hypot(p.x - startAt.x, p.z - startAt.z) : 99.f;
        const auto held = [&](double from, WORD b) { return t > from && t < from + 0.12 ? int(b) : 0; };
        g_testAhead = t > 0.3 && t < 1.3;
        if (t > 1.8 && step == 0) { gone = off; step = 1; }
        g_testPad = held(2.0, XINPUT_GAMEPAD_START) | held(3.2, XINPUT_GAMEPAD_DPAD_DOWN) | held(3.7, XINPUT_GAMEPAD_DPAD_DOWN) | held(4.4, XINPUT_GAMEPAD_A);
        if (t < 5.2) return;
        g_testPad = 0;
        if (step == 1 && here && !game::Paused() && off < 0.6f && gone > 1.5f) { step = 2; since = now - 5.2; return; }
        if (step == 2 && t > 8.2) { shot(L"restarted"); Log("check: Restart: he was %s dm away and is back at the start", std::to_string(int(gone * 10.f)).c_str()); next(7); return; }
        if (step == 1 && t > 18) { Log("check: RESTART DID NOTHING (%s dm from the start, was %s)", std::to_string(int(off * 10.f)).c_str(), std::to_string(int(gone * 10.f)).c_str()); shot(L"norestart"); next(7); }
        return;
    }
    case 19: {
        static size_t spot = 0;   // 0: where he starts
        static int step = 0;
        const double t = now - since;
        const auto to = [&](int s) { step = s; since = now; };
        double ms = 0, waited = 0;
        if (step == 0) { c.world_feet = false; if (t > 1.8) { performance::hitches::Taken(ms, waited); to(1); } return; }
        if (step == 2) { c.world_feet = true; if (t > 1.8) { performance::hitches::Taken(ms, waited); to(3); } return; }
        if (step == 4) {   // the picture is saved: on to the next place
            step = 0;
            if (spot >= r.places.size()) { spot = 0; ++at; next(1); return; }
            game::Teleport(r.places[spot++]);
            since = now;
            return;
        }
        if (t < 1.6) return;
        const int n = performance::hitches::Taken(ms, waited);
        char w[150];
        std::snprintf(w, sizeof w, "check: ground %s, spot %d: %d pictures, %.2f ms each, %.2f of it waiting for the limiter", step == 1 ? "Partial" : "Full", int(spot), n, ms, waited);
        Log("%s", w);
        shot((std::to_wstring(spot) + (step == 1 ? L"-partial" : L"-full")).c_str());
        to(step == 1 ? 2 : 4);
        return;
    }
    case 7: {   // a jump, and the second one in the air: the flip, in four pictures from when the game says it is spent
        const double t = now - since;
        static int seen = 0;
        static double up = 0, spent = 0;
        static float from = 0.f;   // the pictures go by the game's own time in the air: saving one holds the game up
        float air = 0.f;
        uint32_t flags = 0;
        if (const uint8_t* p = game::Player()) { game::ReadF(p + 0x1574, air); game::ReadU32(p + game::kPlayerFlags, flags); }
        if (static double said = 0; std::getenv("SCIT_CHECK_JUMP") && now - said > 0.045) {   // what the jump does, for the log
            said = now;
            game::Vec3 at3{};
            game::GetPos(at3);
            char w[130]; std::snprintf(w, sizeof w, "check: jump t %.2f pad %X air %.2f flags %X height %.2f z %.2f", t, unsigned(g_testPad.load()), double(air), unsigned(flags), double(at3.y), double(at3.z));
            Log("%s", w);
        }
        if (t < 0.2) { seen = 0; up = spent = 0; return; }
        if (!up && air > 0.f) up = now;
        if (up && !spent && (flags & 4u)) { spent = now; from = air; Log("check: the second jump after %s ms in the air", std::to_string(int((now - up) * 1000)).c_str()); }
        g_testPad = (t < 0.32 || (up && !spent && now - up > 0.55)) ? XINPUT_GAMEPAD_A : 0;   // (the game takes no second jump within 0.5 s: JumpRepeatMinDelay)
        static constexpr double kWhen[4] = { 0.08, 0.20, 0.32, 0.44 };
        if (spent && seen < 4 && air - from >= float(kWhen[seen])) { shot((L"flip" + std::to_wstring(seen)).c_str()); ++seen; return; }
        if (seen < 4 && t < 4.0) return;
        if (seen < 4) { char w[120]; std::snprintf(w, sizeof w, "%s: %d of 4 pictures, flags %X, in the air %.2f s", !up ? "no jump at all" : spent ? "the second jump was short" : "no second jump", seen, unsigned(flags), double(air)); Log("check: %s", w); }
        g_testPad = 0;
        next(r.speed > 0.f ? 11 : 8);
        return;
    }
    case 11: {   // how fast he runs: half a second of the stick forward, after half a second to get going
        static float from[3];
        static double began = 0;
        static bool timed = false;
        const double t = now - since;
        uint8_t* p = game::Player();
        g_testPad = 0;
        g_testAhead = t > 0.9 && t < 1.7;
        if (t < 0.9) { timed = false; return; }
        float at3[3]{};
        for (int k = 0; p && k < 3; ++k) game::ReadF(p + game::kPlayerPos + 4 * k, at3[k]);
        if (!timed && t >= 1.2) { timed = true; began = now; memcpy(from, at3, sizeof from); return; }
        if (!timed || now - began < 0.4) return;
        char line[96];
        std::snprintf(line, sizeof line, "check: at %.2fx he runs %.2f m/s", double(r.speed), std::hypot(at3[0] - from[0], at3[2] - from[2]) / (now - began));
        Log("%s", line);
        g_testAhead = false;
        next(8);
        return;
    }
    case 8:
        if (now - since < 1.2) return;
        if (place >= r.places.size()) { if (r.book && !movesDone) { movesDone = true; tries = 0; next(51); return; } if (r.moves && !movesDone) { movesDone = true; next(14); return; } if (r.look && !movesDone) { movesDone = true; next(15); return; } if (r.front && !movesDone) { movesDone = true; next(18); return; } if (r.eyes && !movesDone) { movesDone = true; next(16); return; } if (r.items >= 0 && !movesDone) { movesDone = true; next(17); return; } movesDone = false; if (r.day) { c.santa_sky = true; next(13); return; } ++at; next(1); return; }
        game::Teleport(r.places[place]);
        next(9);
        return;
    case 14: {   // the moves by pad, each press held 0.12 s
        static int step = 0, victims = 0;
        static uint8_t* who = nullptr;
        static double at0 = 0;
        static bool shotDone = false;
        const auto set = [&](bool on) {
            c.free_move = on; c.santa_dash = on ? 1 : 0; c.santa_dash_style = on ? 1 : 0; c.santa_sack = on ? 2 : 0; c.gift_finder = on; c.gift_finder_mode = 0;
            NormalizeMasters(c);
        };
        const auto go = [&](int s) { step = s; at0 = now; shotDone = false; };
        const double t = now - at0;
        const auto press = [&](double from, WORD b) { return t > from && t < from + 0.12 ? int(b) : 0; };
        const auto once = [&](double when, const std::wstring& name) { if (!shotDone && t > when) { shotDone = true; shot(name.c_str()); } };
        if (step == 0) { set(true); victims = 0; go(1); return; }
        if (step == 1) { g_testPad = press(0.3, XINPUT_GAMEPAD_RIGHT_SHOULDER); once(0.42, L"dash"); if (t > 1.4) go(2); return; }
        if (step == 2) { g_testPad = press(0.2, XINPUT_GAMEPAD_A) | press(0.6, XINPUT_GAMEPAD_RIGHT_SHOULDER); once(0.78, L"airdash"); if (t > 2.2) go(3); return; }
        if (step == 3) {
            g_testPad = press(0.2, XINPUT_GAMEPAD_LEFT_SHOULDER);
            if (!shotDone && t > 0.9) { const auto f = gameplay::moves::Finder(); char w[110]; std::snprintf(w, sizeof w, "finder %s, %s, %.0f m, %d left", f.visible ? "shows" : "MISSING", f.garden ? "vegetables" : "presents", double(f.distance), f.left); Log("check: %s", w); }
            once(0.9, L"finder");
            if (t > 1.6) go(4);
            return;
        }
        // Walking creatures, met head on from outside their touch: the first with Swings + spin, the second with Swipes, up to six tries.
        struct Seen { uint8_t* elem; game::Vec3 pos; };
        static std::vector<Seen> seen;
        static std::vector<uint8_t*> tried;
        static float ahead = 0.f;
        uint8_t* pl = game::Player();
        float death = -1.f;
        const bool alive = pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
        if (step == 4) {
            g_testPad = 0;
            if (!alive) { at0 = now; return; }
            if (t < 0.5) { seen.clear(); return; }
            if (seen.empty()) { game::ForEachElement([&](const game::Element& e) { if (gameplay::lock::IsTarget(e)) seen.push_back({ e.elem, e.pos }); return true; }); if (seen.empty()) seen.push_back({}); return; }
            if (t < 0.9) return;
            who = nullptr;
            game::Vec3 at{}, to{};
            float radius = 0.f, speed = 0.f;
            if (victims < 2 && tried.size() < 6) game::ForEachElement([&](const game::Element& e) {
                if (!gameplay::lock::IsTarget(e) || std::find(tried.begin(), tried.end(), e.elem) != tried.end()) return true;
                for (const Seen& was : seen) {
                    const float dx = e.pos.x - was.pos.x, dz = e.pos.z - was.pos.z, d = std::sqrt(dx * dx + dz * dz);
                    if (was.elem != e.elem || d < 0.2f || std::fabs(e.pos.y - was.pos.y) > 0.05f) continue;
                    who = e.elem; at = e.pos; to = { dx / d, 0.f, dz / d }; speed = d / 0.4f;
                    game::ReadF(e.type + game::kTypeSphereRadius, radius);
                    return false;
                }
                return true;
            });
            if (!who) {
                Log("check: %s", tried.empty() ? "no walking creature here" : victims == 2 ? "both attacks hit" : "NOT BOTH ATTACKS HIT");
                tried.clear(); set(false); step = 0; next(8);
                return;
            }
            tried.push_back(who);
            c.santa_sack = victims == 0 ? 2 : 1;
            ahead = radius + 1.2f + speed * 0.45f;
            char w[120]; std::snprintf(w, sizeof w, "%s at a creature of radius %.1f, %.1f m/s, from %.1f m", victims == 0 ? "swings" : "swipes", double(radius), double(speed), double(ahead));
            Log("check: %s", w);
            game::Teleport({ at.x + to.x * ahead, at.y + 0.3f, at.z + to.z * ahead });
            game::WriteF(pl + game::kPlayerYaw, std::atan2(-to.x, -to.z) * 57.29578f);
            go(5);
            return;
        }
        g_testPad = press(0.35, XINPUT_GAMEPAD_X) | press(0.6, XINPUT_GAMEPAD_X) | press(0.85, XINPUT_GAMEPAD_X) | press(1.1, XINPUT_GAMEPAD_X);
        once(0.5, L"hit" + std::to_wstring(tried.size()));
        game::Element e{};
        void* after = nullptr;
        const bool gone = !game::ReadElement(who, e, after) || (e.flags & 1u);
        if (!gone && alive && t < 1.6) return;
        Log("check: %s", gone ? "creature defeated" : alive ? "creature STILL THERE" : "the creature got the hero first");
        if (gone) ++victims;
        go(4);
        return;
    }
    case 15: {   // the free camera
        static int step = 0;
        const double t = now - since;
        if (t < 0.3) { if (step == 0) { SetCamera(c, 1); c.camera_follow = 1.f; NormalizeMasters(c); step = 1; } return; }
        const auto tilt = [&](long d) { gameplay::LookMouse(d); };
        static double said = 0;
        if (step == 4 && now - said > 0.3) {
            said = now;
            char w[96]; std::snprintf(w, sizeof w, "check: tilt %.1f", double(gameplay::LookNow()));
            Log("%s", w);
        }
        if (step == 1 && t > 1.0) { shot(L"look-level"); step = 2; since = now - 1.0; return; }
        if (step == 2) { tilt(-60); if (t > 1.6) { shot(L"look-up"); step = 3; since = now - 1.0; } return; }
        if (step == 3) { tilt(60); if (t > 1.9) { shot(L"look-down"); step = 4; since = now - 1.0; } return; }
        if (step == 4) { g_testAhead = t > 1.1 && t < 2.9; if (t > 2.9) { shot(L"look-run"); step = 5; since = now - 1.0; } return; }
        if (step == 5 && t > 1.2) { g_testAhead = false; SetCamera(c, 0); NormalizeMasters(c); step = 0; next(8); }
        return;
    }
    case 16: {   // through the hero's own eyes
        struct Shot { double at; const wchar_t* name; };
        static const Shot kShots[] = { { 1.4, L"eyes-stand" }, { 2.4, L"eyes-run1" }, { 2.52, L"eyes-run2" }, { 2.64, L"eyes-run3" }, { 3.1, L"eyes-jump" }, { 4.6, L"eyes-down" } };
        static int step = 0;
        const double t = now - since;
        if (step == 0) SetCamera(c, 2);
        NormalizeMasters(c);
        g_testAhead = t > 1.7 && t < 3.6;
        g_testPad = t > 2.8 && t < 2.95 ? XINPUT_GAMEPAD_A : 0;
        if (t > 4.0 && t < 4.5) gameplay::LookMouse(6);
        if (step < int(std::size(kShots)) && t >= kShots[step].at) shot(kShots[step++].name);
        if (t > 5.0) { step = 0; g_testAhead = false; SetCamera(c, 0); NormalizeMasters(c); next(8); }
        return;
    }
    case 18: {   // the hero himself, from near by
        struct Shot { double at; const wchar_t* name; };
        static const Shot kShots[] = { { 0.9, L"near-stand" }, { 1.6, L"near-run1" }, { 1.72, L"near-run2" }, { 1.84, L"near-run3" }, { 2.75, L"front-stop" }, { 3.6, L"front1" }, { 4.4, L"front2" }, { 5.2, L"front3" }, { 5.75, L"front-jump" }, { 7.0, L"front4" } };
        static int step = 0;
        const double t = now - since;
        if (t < 0.1) { c.free_move = true; c.camera_distance = 0.6f; NormalizeMasters(c); }
        g_testAhead = t > 1.1 && t < 2.0;
        g_testBack = t > 2.2 && t < 2.6;
        g_testPad = t > 5.4 && t < 5.55 ? XINPUT_GAMEPAD_A : 0;
        if (step < int(std::size(kShots)) && t >= kShots[step].at) shot(kShots[step++].name);
        if (t > 7.5) { step = 0; g_testAhead = g_testBack = false; c.free_move = false; c.camera_distance = 1.f; NormalizeMasters(c); next(8); }
        return;
    }
    case 17: {   // things to collect of another game
        static int step = 0, had = 0;
        static game::Vec3 it{};
        const double t = now - since;
        const auto count = [&](const char* when) {
            int total = 0, got = 0;
            game::CountPresents(total, got);
            char w[110]; std::snprintf(w, sizeof w, "check: %s: %d of %d collected, kind %d", when, got, total, gameplay::collectibles::Now());
            Log("%s", w);
            return got;
        };
        const auto nearest = [&] {
            const uint8_t* p = game::Player();
            game::Vec3 me{};
            float best = 1e9f;
            for (int k = 0; p && k < 3; ++k) game::ReadF(p + game::kPlayerPos + 4 * k, (&me.x)[k]);
            game::ForEachElement([&](const game::Element& e) {
                const float dx = e.pos.x - me.x, dy = e.pos.y - me.y, dz = e.pos.z - me.z, d = dx * dx + dy * dy + dz * dz;
                if (e.behaviour == game::kBehaviourPresent && !(e.flags & 1u) && d > 9.f && d < best) { best = d; it = e.pos; }
                return true;
            });
            game::Teleport({ it.x, it.y + 0.4f, it.z + 2.2f });
            if (uint8_t* q = game::Player()) game::WriteF(q + game::kPlayerYaw, 0.f);
        };
        if (step == 0) { had = count("before"); nearest(); step = 1; since = now; return; }
        if (step == 1 && t > 0.5) { shot(L"item"); step = 2; since = now; return; }
        if (step == 2 && t > 0.3) { game::Teleport(it); step = 3; since = now; return; }
        if (step == 3 && t > 0.8) { if (count("after") <= had) Log("check: %s", "NOTHING WAS COLLECTED"); c.collectibles = c.collectibles % 3 + 1; step = 4; since = now; return; }
        if (step == 4 && t > 0.3) { nearest(); step = 5; since = now; return; }
        if (step == 5 && t > 0.5) { count("the next kind"); shot(L"item2"); step = 0; next(8); }
        return;
    }
    case 13:
        if (now - since < 1.6) return;
        shot(L"day");
        ++at;
        next(1);
        return;
    case 9:
        if (now - since < 1.6) return;
        shot((L"at" + std::to_wstring(++place)).c_str());
        next(8);
        return;
    case 40: {   // the pointer over an item, what it finds there, and the press a click makes
        static const struct { bo::Box at; int want; const wchar_t* name; } kAt[] = {
            { bo::GameBox(int(SetsHere().size()) - 1, int(SetsHere().size())), bo::kGame0 + int(SetsHere().size()) - 1, L"mouse-game" }, { bo::ChapterBox(2), bo::kChapter0 + 2, L"mouse-chapter" },
            { bo::LevelBox(1), bo::kLevel0 + 1, L"mouse-level" }, { bo::ChoiceBox(1, 4), bo::kChoice0 + 1, L"mouse-choice" }, { bo::kGoBack, bo::kBack, L"mouse-back" }, { bo::kFlowBack, bo::kBack, L"mouse-back2" }, { bo::kFlowBack, bo::kBack, L"mouse-back3" } };
        const double t = now - since;
        static int did = 0;
        g_testPad = -1;
        if (tries >= int(std::size(kAt))) { Log("check: %s", g_bookOpen ? "mouse: the menu is still open" : "mouse: back in the main menu"); if (g_bookOpen) CloseBook(true); ++at; next(1); return; }
        if (did == 0) {
            if (!tries) { UseLevels(0); OpenGames(); }
            did = 1; since = now; return;
        }
        if (did == 1 && t > 0.6) {
            const HWND w = GetForegroundWindow();
            RECT a{};
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            if (pid != GetCurrentProcessId() || !g_bookOpen || !GetClientRect(w, &a)) { Log("check: %s", "mouse: not our window"); tries = 99; did = 0; return; }
            const auto f = bo::FitTo(float(a.right), float(a.bottom));
            POINT pt{ LONG(f.x + (kAt[tries].at.x + 60.f) * f.scale), LONG(f.y + (kAt[tries].at.y + 25.f) * f.scale) };
            ClientToScreen(w, &pt);
            SetCursorPos(pt.x, pt.y);
            did = 2;
        }
        if (did == 2 && t > 1.0) {
            Log("check: mouse over %s", (std::to_string(g_book.focus) + (g_book.focus == kAt[tries].want ? ", right" : ", WRONG, wanted " + std::to_string(kAt[tries].want))).c_str());
            shot(kAt[tries].name);
            did = 3;
            return;
        }
        if (did == 3 && t > 1.3) { FlowPress(kAt[tries].want, -1); did = 0; ++tries; }
        return;
    }
    case 30: {   // the window: chosen, kept, and kept with the menu closed
        const auto say = [&](const char* when) {
            const HWND w = GetForegroundWindow();
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            RECT a{};
            GetWindowRect(w, &a);
            MONITORINFO m{ sizeof m };
            GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &m);
            char line[220];
            std::snprintf(line, sizeof line, "check: window %s: setting %d, ours %d, title bar %d, topmost %d, %ld,%ld %ldx%ld on a screen of %ldx%ld", when, int(c.window_mode), pid == GetCurrentProcessId(),
                          (GetWindowLongW(w, GWL_STYLE) & WS_CAPTION) == WS_CAPTION, (GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0, a.left, a.top, a.right - a.left, a.bottom - a.top,
                          m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top);
            Log("%s", line);
        };
        const double t = now - since;
        if (r.screen == 2) { if (t < 1.5) return; say("after the start"); ++at; next(1); return; }
        const auto press = [&](double from) { return t > from && t < from + 0.12; };
        if (tries == 0) { say("before"); SetCursorPos(4, 4); Open(false); OpenGroup(3); tries = 1; since = now; return; }
        if (tries == 1) {
            for (size_t i = 0; i < g_shown.size(); ++i) if (g_shown[i]->label == L"Screen Mode") FocusRow(int(i));
            tries = 2; since = now; return;
        }
        g_testPad = press(0.5) || press(3.5) || press(3.9) ? XINPUT_GAMEPAD_DPAD_RIGHT : 0;   // Borderless -> Windowed; -> Fullscreen -> Borderless
        if (tries == 2 && t > 3.0) { say("windowed"); tries = 5; return; }
        if (tries == 5 && t > 6.5) { say("borderless"); shot(L"borderless"); tries = 3; return; }
        if (tries == 3 && t > 23.0) { say("17 s later"); Close(true); tries = 4; return; }
        if (tries == 4 && t > 25.0) { say("menu closed"); g_testPad = -1; ++at; next(1); }
        return;
    }
    case 50: case 51: {   // Settings by pad, from the main menu (50) or the pause menu (51): every section, a change and back, the way out
        struct Press { double wait; WORD button; const wchar_t* name; double hold = 0.12; };
        static const Press kMain[] = { { 1.2, 0, L"set-gameplay" }, { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { 1.6, 0, L"set-characters" }, { .3, XINPUT_GAMEPAD_A, nullptr }, { .3, XINPUT_GAMEPAD_DPAD_RIGHT, nullptr }, { 1.6, 0, L"set-other" },
            { .3, XINPUT_GAMEPAD_DPAD_LEFT, nullptr }, { .3, XINPUT_GAMEPAD_B, nullptr }, { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .7, 0, L"set-graphics" }, { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .7, 0, L"set-camera" },
            { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .7, 0, L"set-controls" }, { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .7, 0, L"set-display" }, { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .7, 0, L"set-sound" },
            { .3, XINPUT_GAMEPAD_RIGHT_SHOULDER, nullptr }, { .3, XINPUT_GAMEPAD_A, nullptr }, { .3, XINPUT_GAMEPAD_DPAD_RIGHT, nullptr }, { .5, 0, L"set-speed" }, { .3, XINPUT_GAMEPAD_DPAD_LEFT, nullptr }, { .4, XINPUT_GAMEPAD_B, nullptr }, { .5, XINPUT_GAMEPAD_B, nullptr }, { 1.2, 0, L"set-closed" } };
        static const Press kPause[] = { { 1.2, 0, L"set-paused" }, { .3, XINPUT_GAMEPAD_Y, L"set-look", 1.0 }, { .3, XINPUT_GAMEPAD_DPAD_RIGHT, nullptr }, { .5, 0, L"set-setup" }, { .3, XINPUT_GAMEPAD_A, nullptr }, { .8, 0, L"set-settings" },
            { .4, XINPUT_GAMEPAD_B, nullptr }, { .3, XINPUT_GAMEPAD_B, nullptr }, { .8, 0, L"set-pause-again" }, { .3, XINPUT_GAMEPAD_DPAD_DOWN, nullptr }, { .3, XINPUT_GAMEPAD_A, nullptr }, { .5, 0, L"set-leave" }, { .3, XINPUT_GAMEPAD_B, nullptr }, { 1.5, 0, L"set-resumed" } };
        const bool pause = state == 51;
        const Press* list = pause ? kPause : kMain;
        const int count = pause ? int(std::size(kPause)) : int(std::size(kMain));
        const double t = now - since;
        if (tries == 0) {   // the button, as the game sends it (a level is paused first)
            SetCursorPos(4, 4);
            g_testPad = pause && t > 0.2 && t < 0.32 ? XINPUT_GAMEPAD_START : 0;
            if (t < (pause ? 1.8 : 0.3)) return;
            if (pause && !(g_bookOpen && g_book.screen == bo::kPaused)) Log("check: %s", "pause: OUR PAGE IS NOT THERE");
            if (!pause) HookDeskCommand(game::Desk(), nullptr, 0, kCmdModOptionsMain, 0);
            Log("check: settings: %s", g_bookOpen ? "open" : "NOT open");
            tries = 1;
            since = now;
            return;
        }
        if (tries > count) {
            const bool behind = pause ? !game::WindowVisible(game::kDeskPauseMenu) : game::WindowVisible(game::kDeskMainMenu);   // (after the pause menu: the level goes on)
            char w[120];
            std::snprintf(w, sizeof w, "settings: %s, the menu behind is %s, speed %.2f", g_bookOpen ? "STILL open" : "closed", behind ? "there" : "GONE", double(c.santa_speed));
            Log("check: %s", w);
            if (g_bookOpen) CloseBook(true);
            g_testPad = -1;
            if (pause) next(8); else { ++at; next(1); }
            return;
        }
        const Press& s = list[tries - 1];
        if (t < s.wait) return;
        g_testPad = s.button;
        if (s.button && t < s.wait + s.hold) { if (s.name && t > s.wait + s.hold * 0.6 && place != size_t(tries) + 1000) { place = size_t(tries) + 1000; shot(s.name); } return; }
        g_testPad = 0;
        if (!s.button && s.name) { shot(s.name); Log("check: settings: section %s", (std::to_string(g_bookCat) + ", focus " + std::to_string(g_book.focus)).c_str()); }
        ++tries;
        since = now;
        return;
    }
    case 20: {   // the screens before a level by pad, for each game; then Extras and Add Your Old Games
        struct Step { double wait; WORD press; const wchar_t* name; int cmd = 0; int set = -1; };
#define K(button) { .3, XINPUT_GAMEPAD_##button, nullptr }
        static const Step kSteps[] = {
            { .9, 0, L"games", kCmdNewGame, 0 }, K(DPAD_DOWN), { .6, 0, L"games-2" }, K(DPAD_UP), K(A), { .9, 0, L"levels-santa" }, K(DPAD_DOWN), K(DPAD_DOWN), K(DPAD_RIGHT), { .6, 0, L"levels-santa3" }, K(DPAD_DOWN), K(A), { 1.2, 0, L"go-santa" },
            K(DPAD_UP), { .5, 0, L"go-row" }, K(DPAD_UP), K(DPAD_UP), K(DPAD_UP), K(DPAD_UP), K(DPAD_UP), K(DPAD_RIGHT), { 1.2, 0, L"go-hero" }, K(DPAD_RIGHT), K(B), { .6, 0, L"back-levels" }, K(RIGHT_SHOULDER), { .6, 0, L"levels-next" }, K(B), { .6, 0, L"back-games" }, K(B), { .9, 0, L"back-main" },
            { .6, 0, nullptr, kCmdNewGame, 7 }, K(A), { .9, 0, L"levels-2002" }, K(B), K(B), { .6, 0, nullptr, kCmdNewGame, 8 }, K(A), { .9, 0, L"levels-again" }, K(B), K(B), { .6, 0, nullptr, kCmdNewGame, 6 }, K(A), { .9, 0, L"levels-rosso" }, K(LEFT_SHOULDER), { .6, 0, L"levels-easter" }, K(B), K(B),
            { .9, 0, L"extras", kCmdExtras }, { .9, 0, L"add", kCmdAddGames }, K(B), { .6, 0, L"extras-again" }, K(B), { .9, 0, L"main-again" } };
#undef K
        static bool acted = false;
        if (tries >= int(std::size(kSteps))) { g_testPad = -1; Log("check: menu: %s", g_bookOpen ? "STILL open" : g_extras ? "STILL in Extras" : "back in the main menu"); if (g_bookOpen) CloseBook(true); ++at; next(1); return; }
        const Step& s = kSteps[tries];
        if (!acted) {
            acted = true;
            since = now;
            SetCursorPos(4, 4);
            if (s.set >= 0) UseLevels(s.set);
            if (s.cmd || s.set >= 0) HookDeskCommand(game::Desk(), nullptr, 0, s.cmd, 0);   // the button, as the game sends it (New Game is 0)
            return;
        }
        if (now - since < s.wait) return;
        if (s.press && now - since < s.wait + 0.12) { g_testPad = s.press; return; }
        g_testPad = 0;
        if (s.name) { shot(s.name); Log("check: menu: %s", (Narrow(s.name) + ": screen " + std::to_string(g_bookOpen ? g_book.screen : -1) + ", focus " + std::to_string(g_book.focus)).c_str()); }
        acted = false;
        ++tries;
        return;
    }
    }
}
