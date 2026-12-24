// Developer check of co-op with two copies on one PC (coop_local = true; included in native_menu.cpp). SCIT_CHECK="coop <chapter> <level>" for both
// copies: the first invites and leads, the second joins. By the time since both are in the level: how the moving pieces stand, twice a second, on
// the PC's own clock, so that the two logs can be laid side by side (build/coop_log.py); 6 s the leader pauses, 13 s the partner starts the level
// again by the pause menu, 24 s the leader and 31 s the partner is put on a platform, 40 s the partner falls, 46 s the leader starts it again.
// "coop <chapter> <level> travel" (v127): the partner is put on a checkpoint, opens the list there and travels back; the leader's game waits meanwhile.
// "coop <chapter> <level> late": the leader plays first, finds three presents, and only then invites; the partner comes into the middle of it.
bool CheckStart(int chapter, int level) { return core::kDefinitive ? StartShared(chapter, level, 0) : Cfg().fpsShell ? StartSharedBlizzard(chapter, level, 0) : StartLevel(chapter, level); }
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
// "coop <chapter> <level> menu" (v124): Play Together itself, by the pad. In the main menu: it opens by itself in both, the leader chooses Team and
// switches a rule off, the partner takes another colour, the leader goes to the levels and back. In the level: Go to the friend, the page over the
// pause menu, and the end of it. What the other one sees is told by both.
#ifdef SCIT_DEFINITIVE_BUILD
bool TeamPage() { return g_bookOpen && g_book.screen == bo::kTogether; }
bool PausePage() { return g_bookOpen && g_book.screen == bo::kPaused; }
const tg::View& TeamView() { return g_book.team; }
void TeamFocus(int f) { BookFocus(f, false); }
int TeamFocusNow() { return g_book.focus; }
constexpr int kCheckHow = int(bo::kSetup), kCheckGoTo = int(bo::kPause0) + int(bo::kCheckpoint);
bool LevelsPage() { return g_bookOpen && g_book.screen == bo::kGames; }
#else
bool TeamPage() { return g_front == front::kTogether; }
bool PausePage() { return g_front == front::kPause; }
const tg::View& TeamView() { return g_view3.team; }
void TeamFocus(int f) { FrontFocus(f, false); }
int TeamFocusNow() { return g_view3.focus; }
constexpr int kCheckHow = int(front::kHow), kCheckGoTo = int(front::kPause0) + int(front::kCheckpoint);
bool LevelsPage() { return g_front == front::kSets; }
#endif
bool MenuSteps(double t, bool leads, bool inLevel, int chapter, int level) {
    namespace co = gameplay::coop;
    static int step = 0, suit0 = -1;
    static double at = 0;
    const auto say = [&](const std::string& what) { Log("%s", ("check: - " + std::to_string(t) + " " + what).c_str()); };
    const auto shot = [&](const wchar_t* what) { tour::Request((leads ? L"m1-" : L"m2-") + std::wstring(what)); };
    const auto tell = [&](const char* when) {
        const auto& v = TeamView();
        std::string rules;
        for (const auto& r : v.rule) rules += std::to_string(r.now) + " ";
        say(std::string(when) + ": " + (TeamPage() ? "the page is there" : "THE PAGE IS NOT THERE") + ", " + v.seat[0].name + " (" + v.seat[0].line + ") and " + v.seat[1].name + " (" + v.seat[1].line + "), " + (v.styleNow ? "Team" : "Free") + ", rules " + rules
            + (v.mine ? "(mine)" : "(theirs)") + ", they wear " + std::to_string(v.seat[1].dye) + " as " + std::to_string(v.seat[1].who) + ", I wear " + std::to_string(Cfg().suit_colour) + ", button \"" + v.go + "\"");
    };
    const auto tap = [&](int order, double when, int focus, WORD b, const char* what) {   // the focus there, then one press
        if (step == order && t > when) { step = order + 1; at = t; if (focus != TeamFocusNow()) TeamFocus(focus); say(what); }
        if (step == order + 1 && t > at + 0.25 && t < at + 0.40) g_testPad = b;
        if (step == order + 1 && t > at + 0.55) step = order + 2;
    };
    g_testPad = 0;
    if (!inLevel) {
        if (step == 0 && t > 2.4) { step = 1; suit0 = Cfg().suit_colour; tell("at first"); shot(L"page"); }
        if (leads) {
            if (Cfg().fpsShell) tap(1, 3.0, tg::kRule0, XINPUT_GAMEPAD_DPAD_RIGHT, "Thaw Time, to the right"); else tap(1, 3.0, tg::kStyle, XINPUT_GAMEPAD_DPAD_RIGHT, "How you play, to the right");
            tap(3, 4.0, tg::kRule0 + (Cfg().fpsShell ? 3 : 4), XINPUT_GAMEPAD_A, Cfg().fpsShell ? "Weapons for Both, A" : "Shared Combo, A");
            if (step == 5 && t > 7.4) { step = 6; tell("after the partner's colour"); shot(L"team"); }
            tap(6, 8.0, tg::kGo, XINPUT_GAMEPAD_A, "Choose a Level, A");
            if (step == 8 && t > 9.4) { step = 9; say(LevelsPage() ? "the levels are there" : "THE LEVELS ARE NOT THERE"); shot(L"levels"); }
            if (step == 9 && t > 10.0) { g_testPad = t < 10.15 ? XINPUT_GAMEPAD_B : 0; if (t > 11.0) { step = 10; tell("back from the levels"); CheckStart(chapter, level); } }
        } else {
            if (step == 1 && t > 5.4) { step = 2; tell("the leader has chosen"); shot(L"follows"); }
            tap(2, 5.8, tg::kLook, XINPUT_GAMEPAD_DPAD_RIGHT, "my own colour, to the right");
            tap(4, 8.0, tg::kStyle, XINPUT_GAMEPAD_DPAD_LEFT, "How you play is not mine: to the left");
            if (step == 6 && t > 9.6) { step = 7; tell("before the level"); }
        }
        return false;
    }
    static bool first = true;
    if (first) { first = false; step = 100; }
    const auto apart = [&] {
        game::Vec3 p{};
        const co::View o = co::Get();
        if (!o.show || !game::GetPos(p)) return std::string("the other one is not to be seen");
        const float dx = p.x - o.x, dy = p.y - o.y, dz = p.z - o.z;
        char b[80];
        std::snprintf(b, sizeof b, "%.1f m from the other one", double(std::sqrt(dx * dx + dy * dy + dz * dz)));
        return std::string(b);
    };
    const auto paused = [&](double from) { if (t > from && t < from + 0.12) g_testPad = XINPUT_GAMEPAD_START; };
    if (step == 100 && t > 2.0) {   // the leader goes a little on, to a present
        step = 101;
        if (leads) { int nth = 0; game::ForEachElement([&](const game::Element& e) { if (e.behaviour != game::kBehaviourPresent || (e.flags & 3) || !gameplay::pit::Quiet(e.pos) || ++nth < 6) return true; game::Teleport({ e.pos.x, e.pos.y + 0.3f, e.pos.z }); return false; }); }
        say(leads ? "I go on to a present" : "I stay");
    }
    if (!leads) {
        paused(5.0);
        if (step == 101 && t > 6.6) { step = 102; say((PausePage() ? "paused, " : "THE PAUSE MENU IS NOT THERE, ") + apart()); shot(L"paused"); }
        if (step == 102 && t > 7.4) { step = 103; PressPause(kCheckGoTo); say("Go to the friend"); }
        if (step == 103 && t > 9.4) { step = 104; say(apart() + (co::TeamNow().me_down ? ", DOWN" : ", on his feet")); shot(L"went"); }
        if (step == 104 && t > 22.0) { step = 105; say(co::Active() ? "STILL TOGETHER" : "alone again"); shot(L"alone"); }
    } else {
        paused(11.0);
        if (step == 101 && t > 12.6) { step = 102; if (!PausePage()) say("THE PAUSE MENU IS NOT THERE"); PressPause(kCheckHow); }
        if (step == 102 && t > 13.6) { step = 103; tell("over the pause menu"); shot(L"over"); }
        if (step == 103 && t > 14.2) { g_testPad = t < 14.35 ? XINPUT_GAMEPAD_B : 0; if (t > 15.2) { step = 104; say(PausePage() ? "back in the pause menu" : "NOT BACK IN THE PAUSE MENU"); PressPause(kCheckHow); } }
        if (step == 104 && t > 16.2) { step = 105; TeamFocus(tg::kLeave); }
        if (step == 105 && t > 16.6) { g_testPad = t < 16.75 ? XINPUT_GAMEPAD_A : 0; if (t > 18.0) { step = 106; say(co::Active() ? "STILL TOGETHER" : "alone again"); say(PausePage() ? "in the pause menu" : "NOT IN THE PAUSE MENU"); shot(L"left"); } }
        if (step == 106 && t > 19.0) { step = 107; PressPause(kCheckRestart - 2); }   // Resume
        if (step == 107 && t > 21.0) { step = 108; say(PausePage() || TeamPage() ? "THE MENU IS STILL THERE" : "on with the level, alone"); }
    }
    if (t < 24.0) return false;
    if (suit0 > 0) { Cfg().suit_colour = suit0; core::PluginMain::Instance().SaveConfig(); }
    Log("%s", "check: done");
    g_testPad = -1;
    return true;
}
// "coop <chapter> <level> blizzard" (v125): Blizzard for two. By the time since both are in the level: 2 s they stand before each other, the partner shoots at
// the leader (no harm), 7 s the leader shoots a creature and 14 s the partner another one, 21 s the partner is out of health and the leader thaws them, 31 s
// both are (back to the checkpoint), 37 s the leader finds the level's weapon, 40 s the leader stands near the exit (it waits) and 43 s the partner too, 46 s the leader goes in. Both logs say every
// half second how things stand.
bool DuoSteps(double t, bool leads) {
    static int step = 0, pic = 0;
    static double sample = 0, bySide = 0;
    static uint32_t runs = 0;
    const auto say = [&](const std::string& what) { char b[80]; std::snprintf(b, sizeof b, "check: %s %.3f ", leads ? "LEADER " : "PARTNER", Now()); Log("%s", (b + what).c_str()); };
    if (step == 0) { runs = game::LevelRuns(); if (uint8_t* s = game::Session()) game::WriteI32(s + game::kSessLives, 40); step = 1; }
    if (Now() - sample > 0.5) { sample = Now(); say(shooter::CheckDuo()); }
    if (runs != game::LevelRuns()) { runs = game::LevelRuns(); say("the level began again"); }
    // Two presents near each other on floor that holds still, the same two in both games; with a creature: near the nth of them.
    const auto places = [&](int nth, game::Vec3 (&at)[2]) {
        std::vector<game::Vec3> gifts, beasts;
        std::vector<std::pair<uint32_t, game::Vec3>> order;
        game::ForEachElement([&](const game::Element& e) {
            if (e.behaviour == game::kBehaviourPresent && gameplay::pit::Quiet(e.pos)) gifts.push_back(e.pos);
            else if (game::IsCreatureType(e.type) && !(e.flags & 3u)) if (const uint32_t i = gameplay::herd::IndexOf(e.elem); i != kScNone) order.push_back({ i, e.pos });
            return true;
        });
        std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& o : order) beasts.push_back(o.second);
        const auto far1 = [](const game::Vec3& a, const game::Vec3& b) { return std::fabs(a.y - b.y) > 2.5f ? 1e9f : std::hypot(a.x - b.x, a.z - b.z); };
        if (nth < 0) {
            for (const auto& a : gifts) for (const auto& b : gifts) if (const float d = far1(a, b); d > 3.2f && d < 5.5f) { at[0] = a; at[1] = b; return true; }
            return false;
        }
        for (const auto& c : beasts) {
            const game::Vec3* one = nullptr;
            const game::Vec3* two = nullptr;
            for (const auto& g : gifts) if (const float d = far1(c, g); d > 4.f && d < 13.f) { if (!one) one = &g; else if (!two && far1(*one, g) > 1.2f) two = &g; }
            if (one && two && nth-- == 0) { at[0] = *one; at[1] = *two; return true; }
        }
        return false;
    };
    const auto go = [&](int nth, const char* what) {
        game::Vec3 at[2];
        if (!places(nth, at)) { say(std::string(what) + ": NO SUCH PLACE"); return; }
        const game::Vec3 to = at[leads ? 0 : 1];
        say(std::string(what) + (game::Teleport({ to.x, to.y + 0.35f, to.z }) ? ": there" : ": COULD NOT GO THERE"));
    };
    const auto next = [&](double at) { if (t <= at) return false; ++step; return true; };
    using shooter::CheckDuoDo;
    switch (step) {
    case 1: if (next(2.0)) { go(-1, "before each other"); CheckDuoDo(5); } break;
    case 2: if (next(4.2)) { if (!leads) { say("I shoot at the friend"); CheckDuoDo(3); } } break;
    case 3: if (next(5.6)) CheckDuoDo(4); break;
    case 4: if (next(7.0)) { CheckDuoDo(6); go(0, "near a creature"); } break;
    case 5: if (next(8.0)) { if (leads) { say("I shoot it"); CheckDuoDo(1); } } break;
    case 6: if (next(14.0)) { CheckDuoDo(4); CheckDuoDo(6); go(1, "near another"); } break;
    case 7: if (next(15.0)) { if (!leads) { say("I shoot it"); CheckDuoDo(1); } } break;
    case 8: if (next(21.0)) { CheckDuoDo(4); go(-1, "before each other"); CheckDuoDo(5); } break;
    case 9: if (next(22.5)) { if (!leads) { say("out of health"); CheckDuoDo(0); } } break;
    case 10: if (next(26.0)) { const gameplay::coop::View o = gameplay::coop::Get(); if (leads && o.show) { say("I go to the friend"); gameplay::coop::GoToPartner(); } } break;
    case 11: if (next(31.0)) { say("both out of health"); CheckDuoDo(0); } break;
    case 12: if (next(37.0)) { game::Vec3 at{}; if (leads) { if (shooter::CheckPick(at)) { say("to the level's weapon"); game::Teleport({ at.x, at.y + 0.35f, at.z }); } else say("no weapon lies here"); } } break;
    case 13: if (next(leads ? 40.0 : 43.0)) {                  // near the exit: it is closed till both are there
        game::Vec3 p{}, at{}, best{};
        float r = 0.f, d = 1e9f;
        CheckDuoDo(6);
        void* self = game::SantaController();
        if (self && game::GetPos(p) && gameplay::modes::NearestExit(p, at, r)) for (int k = 0; k < 64 && d > 1e8f; ++k) {
            const float a = 0.392699f * float((k % 16 + (leads ? 0 : 8)) % 16), out = 9.5f - 0.7f * float(k / 16), x = at.x + out * std::cos(a), z = at.z + out * std::sin(a);
            game::ray::Hit hit;
            if (out < r + 0.6f || game::ray::Cast(self, x, at.y + 3.f, z, 0.f, -1.f, 0.f, 8.f, hit) != 1 || hit.ny < 0.9f) continue;
            d = out;
            best = { x, at.y + 3.f - hit.dist, z };
        }
        if (d < 1e8f) { say("near the exit (" + std::to_string(r) + " m wide), " + std::to_string(d) + " m from it"); game::Teleport({ best.x, best.y + 0.35f, best.z }); } else say("NO PLACE NEAR THE EXIT");
        } break;
    case 14: if (next(46.0) && leads) {
        game::Vec3 p{}, at{};
        float r = 0.f;
        if (game::GetPos(p) && gameplay::modes::NearestExit(p, at, r)) { say("to the exit"); game::Teleport({ at.x, at.y + 0.35f, at.z }); } else say("NO EXIT");
        } break;
    default: break;
    }
    static constexpr struct { double at; const wchar_t* what; } kPics[] = { { 3.6, L"friend" }, { 4.9, L"shoots" }, { 9.0, L"creature" }, { 16.0, L"another" }, { 24.6, L"ice" }, { 27.0, L"thaw" }, { 34.0, L"checkpoint" }, { 38.0, L"weapon" }, { 42.0, L"waits" }, { 48.5, L"exit" }, { 54.0, L"end" } };
    if (pic < int(std::size(kPics)) && t > kPics[pic].at) tour::Request((leads ? L"d1-" : L"d2-") + std::wstring(kPics[pic++].what));
    (void)bySide;
    if (t < 56.0) return false;
    Log("%s", "check: done");
    return true;
}
// "near": one copy. Santa is put 1.2 m aside at different heights over the floor, once while he stands and once while he falls: does it hold him?
bool RunNearCheck() {
    static int state = 0, n = 0, step = 0;
    static double since = 0;
    if (state == 0) { const char* all = std::getenv("SCIT_CHECK"); state = all && !std::strncmp(all, "near", 4) ? 1 : -1; since = Now(); }
    if (state < 0) return state == -2;
    const double t = Now() - since;
    const auto say = [&](const std::string& what) { Log("%s", ("check: " + what).c_str()); };
    if (state == 1) {
        if (!game::WindowVisible(game::kDeskMainMenu) && !game::InLevel()) { g_testPad = std::fmod(Now(), 1.2) < 0.12 ? XINPUT_GAMEPAD_A : 0; return true; }
        g_testPad = 0;
        if (t < 3.0) return true;
        core::kDefinitive ? StartShared(1, 3, 0) : StartLevel(1, 3);
        state = 2; since = Now();
        return true;
    }
    if (state == 2) { if (game::InLevel() && t > 5.0) { state = 3; since = Now(); } return true; }
    static constexpr float up[] = { 1.0f, 0.8f, 0.6f, 0.5f, 0.4f, 0.3f, 0.25f, 0.2f, 0.15f, 0.1f, 0.05f };
    constexpr int kUp = int(std::size(up));
    if (n >= 2 * kUp && n < 2 * kUp + 3) {   // caught above a pit: back on the last safe ground, and there he is to stay
        game::Vec3 q{};
        game::GetPos(q);
        static float low = 0.f, high = 0.f;
        static int back = 0;
        if (step == 0) { Cfg().pit_rescue = true; Cfg().gameplay_enabled = true; game::Teleport({ 0.f, 1.5f, 0.f }); step = 1; since = Now(); return true; }
        if (step == 1) { if (t > 2.0) { game::Teleport({ -1.2f, -0.6f, 0.f }); step = 2; since = Now(); low = 0.f; high = -9.f; back = 0; } return true; }
        if (q.y > low + 1.f && low < -1.f) { ++back; low = q.y; }
        low = std::min(low, q.y);
        if (t > 2.5) { char b[160]; std::snprintf(b, sizeof b, "into a pit: put back %d times, now at %.2f, %s", back, double(q.y), back == 1 && std::fabs(q.y) < 0.3f ? "he stands" : "NOT RESCUED"); say(b); ++n; step = 0; since = Now() + (std::fabs(q.y) < 0.3f ? 0.0 : 4.0); }
        return true;
    }
    if (n >= 2 * kUp + 3) { say("done"); g_testPad = -1; state = -2; return true; }
    const bool falls = n >= kUp;
    const float h = up[n % kUp];
    game::Vec3 p{};
    game::GetPos(p);
    if (step == 0) { game::Teleport({ 0.f, falls ? 6.f : 1.5f, 0.f }); step = 1; since = Now(); return true; }
    if (step == 1) { if (t > (falls ? 0.45 : 0.9)) { game::Teleport({ -1.2f, h, 0.f }); step = 2; since = Now(); } return true; }
    if (t > 0.45) {
        char b[160];
        std::snprintf(b, sizeof b, "%s, put %.2f m over the floor: at %.2f, %s", falls ? "falling" : "standing", double(h), double(p.y), p.y < -0.3f ? "HE FALLS THROUGH IT" : "he stands");
        say(b);
        ++n; step = 0; since = Now();
    }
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
    static bool late = false, fight = false, menu = false, duo = false, trip = false;
    static int herd = -1;                 // 0 as the game made them, 1 nosy, 2 naughty
    static int found = 0;
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all && !std::strncmp(all, "coop", 4) ? 1 : -1;
        if (state > 0) sscanf_s(all + 4, "%d %d", &chapter, &level), late = std::strstr(all, "late") != nullptr, fight = std::strstr(all, "fight") != nullptr, menu = std::strstr(all, "menu") != nullptr, duo = std::strstr(all, "blizzard") != nullptr, trip = std::strstr(all, "travel") != nullptr, herd = !std::strstr(all, "herd") ? -1 : std::strstr(all, "naughty") ? 2 : std::strstr(all, "nosy") ? 1 : 0;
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
            if (step == 0 && t > 2.0) { step = 1; CheckStart(chapter, level); }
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
        if (menu && MenuSteps(t, leads, false, chapter, level)) state = -2;
        if (leads && !late && !menu && t > 1.0 && step == 0) { step = 1; CheckStart(chapter, level); }
        if (co::Together()) { say("both in the level"); state = 3; step = 0; since = now; runs = game::LevelRuns(); return true; }
        if (t > 50) { say("NOT BOTH IN THE LEVEL"); state = -2; Log("%s", "check: done"); }
        return true;
    }
    // Together in the level.
    if (menu) { if (MenuSteps(t, leads, true, chapter, level)) state = -2; return true; }
    if (duo) { if (DuoSteps(t, leads)) state = -2; return true; }
    if (trip) {
        namespace tr = gameplay::travel;
        static game::Vec3 begun{};
        auto& c = Cfg();
        if (shooter::On()) c.blizzard_travel = true; else { c.checkpoint_travel = true; NormalizeMasters(c); }
        core::PluginMain::Instance().SyncBlizzard();
        game::Vec3 p{};
        game::GetPos(p);
        if (held != game::Held()) { held = game::Held(); say(held ? "I wait for the other" : "I go on"); }
        if (now - sample > 0.5) {
            sample = now;
            const co::View v = co::Get();
            char b[200];
            std::snprintf(b, sizeof b, "I am at %.1f %.1f %.1f, the other is drawn at %.1f %.1f %.1f (%s), the level time %s%s", double(p.x), double(p.y), double(p.z), double(v.x), double(v.y), double(v.z), v.show ? "shown" : "not shown",
                          game::Held() ? "waits" : "goes on", tr::Get().open ? ", my list is open" : tr::Get().prompt ? ", the sign is there" : "");
            told("at", b);
        }
        if (!leads) {
            if (step == 0 && t > 2.0) {
                begun = p;
                game::Vec3 best{};
                float d = 1e9f;
                game::ForEachElement([&](const game::Element& e) {
                    if (e.behaviour == game::kBehaviourSavepoint) if (const float k = std::hypot(e.pos.x - p.x, e.pos.z - p.z); k < d) { d = k; best = e.pos; }
                    return true;
                });
                game::Teleport({ best.x, best.y + 0.3f, best.z });
                step = 1;
            }
            g_testPad = press(5.0, XINPUT_GAMEPAD_Y) | press(8.0, XINPUT_GAMEPAD_DPAD_UP) | press(8.6, XINPUT_GAMEPAD_A);
            if (step == 1 && t > 12.0) { step = 2; const float off = std::hypot(p.x - begun.x, p.z - begun.z); say(off < 4.f && !tr::Get().open ? "TRAVELLED: back at the start" : "NOT TRAVELLED, " + std::to_string(int(off)) + " m from the start"); }
        } else g_testPad = 0;
        static int pics = 0;
        if (pics == 0 && t > 6.8) { pics = 1; shot(L"list"); }
        if (pics == 1 && t > 12.5) { pics = 2; shot(L"back"); }
        if (t > 14.0) { g_testPad = -1; state = -2; Log("%s", "check: done"); }
        return true;
    }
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
