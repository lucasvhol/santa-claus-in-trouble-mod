// The Definitive edition's menu, made of the rows native_menu.cpp has (included there, in its unnamed namespace).
// Play (the games' cards, who, how fast) and seven short lists: how the games play changes only with the speed and with Moves, which is off at first.

int g_checkStart = 0;   // RunDefinitiveCheck: -1: the next card pressed goes back to the main menu instead

// Every look at once: 0 as the games came, 1 all enhanced, -1 an own mix. The time of day is no part of it.
void SetLooks(core::ModConfig& c, int i) {
    c.santa_look = i ? 2 : 1;
    c.plusSuit = i != 0;
    c.rosso_look = i ? 1 : 0;
    c.santa_anims = i ? 3 : 0;
    c.feet_ground = i != 0;
    c.world_enabled = i ? 2 : 0;
    if (!i) c.suit_colour = 0;
}
int LooksNow(const core::ModConfig& c) {
    for (int i = 0; i < 2; ++i) {
        core::ModConfig x = c;
        SetLooks(x, i);
        if (x.santa_look == c.santa_look && x.rosso_look == c.rosso_look && x.santa_anims == c.santa_anims && x.feet_ground == c.feet_ground &&
            x.world_enabled == c.world_enabled && x.suit_colour == c.suit_colour) return i;
    }
    return -1;
}

// Every setting of the camera at once: 0 the games' own, 1 the same view with a soft follow, 2 turned freely round the hero, 3 the same from
// further off, 4 through his own eyes (the settings below keep what they were), -1 an own mix. The free ones need 3D analog movement (the hero then runs where the stick points), so they set it.
void SetCamera(core::ModConfig& c, int i) {
    static constexpr struct { float fov, dist, height, smooth, follow; bool free; } k[4] = {
        { 100.f, 1.0f, 1.0f, 0.f, 0.f, false }, { 100.f, 1.0f, 1.0f, 0.33f, 0.f, false }, { 100.f, 1.0f, 1.0f, 0.33f, 0.f, true }, { 100.f, 1.3f, 1.2f, 0.33f, 0.f, true } };
    c.first_person = i == 4;
    if (i == 4) return;
    const auto& s = k[std::clamp(i, 0, 3)];
    c.fov_degrees = s.fov; c.camera_distance = s.dist; c.camera_height = s.height; c.camera_smoothing = s.smooth; c.camera_follow = s.follow;
    c.camera_look = c.free_move = s.free;
    if (s.free) c.key_strafe = false;
}
int CameraNow(const core::ModConfig& c) {
    if (c.first_person) return 4;
    for (int i = 0; i < 4; ++i) {
        core::ModConfig x = c;
        SetCamera(x, i);
        const auto same = [](float a, float b) { return std::fabs(a - b) < 0.02f; };
        if (same(x.fov_degrees, c.fov_degrees) && same(x.camera_distance, c.camera_distance) && same(x.camera_height, c.camera_height) && same(x.camera_smoothing, c.camera_smoothing) &&
            (!x.free_move || same(x.camera_follow, c.camera_follow)) && x.camera_look == c.camera_look && x.free_move == c.free_move) return i;
    }
    return -1;
}

// Another name for a row taken from the big mod's pages, for its choices, and for what its help calls the other rows.
void Rename(Page& pg, const wchar_t* from, const wchar_t* to, std::vector<std::wstring> names = {}) {
    for (Row& r : pg.rows) {
        if (r.label != from) continue;
        r.label = to;
        if (!names.empty() && names.size() == r.names.size()) {
            r.value = [pick = r.pick, names, was = r.value] { const int i = pick(); return i >= 0 && i < int(names.size()) ? names[size_t(i)] : was(); };
            r.names = names;
        }
        if (r.help) r.help = [was = r.help] {
            std::wstring t = was();
            const std::wstring a = L"Mist below";
            for (size_t at; (at = t.find(a)) != std::wstring::npos;) t.replace(at, a.size(), L"Valley mist");
            return t;
        };
    }
}

std::vector<Page> DefinitivePages(const std::vector<Page>& from, core::ModConfig& c) {
    namespace he = gameplay::heroes;
    namespace rc = gameplay::random_chapter;
    std::vector<Page> p;
    const auto nothing = [] { return std::wstring(); };
    const auto take = [&from](Page& to, const wchar_t* page, std::initializer_list<const wchar_t*> labels = {}) {
        for (const Page& g : from) {
            if (wcscmp(g.name, page)) continue;
            to.live = to.live || g.live;
            if (!labels.size()) for (const Row& r : g.rows) { if (!r.button) to.rows.push_back(r); }
            for (const wchar_t* l : labels) for (const Row& r : g.rows) if (r.label == l) { to.rows.push_back(r); break; }
            return;
        }
    };
    const auto rossoHere = [] { return he::Here(he::kRosso); };
    const auto missing = L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble.";

    const auto who = [&c, rossoHere, missing] {
        Row r = HelpEach(Choice(L"Play as", { L"Original", L"Santa", L"Rosso" }, [&c] { return c.hero; }, [&c](int i) { c.hero = i; }), [&c] { return c.hero; },
                         { L"The hero each game was made for: Santa in his levels, Rosso in his.", L"Santa runs through every level, Rosso's meadows too.", L"Rosso hops through every level, Santa's snow too." });
        return Needs(std::move(r), rossoHere, missing);
    };
    // Four speeds with a name; one from the settings file that is none of them shows as the nearest below it.
    const auto speed = [&c] {
        static constexpr float k[4] = { 1.00f, 1.15f, 1.30f, 1.50f };
        const auto now = [&c] { int i = 0; for (int j = 0; j < 4; ++j) if (c.santa_speed >= k[j] - 0.005f) i = j; return i; };
        return HelpEach(Choice(L"Speed", { L"Original", L"Sport", L"Turbo", L"Nitro" }, now, [&c](int i) { c.santa_speed = k[i]; }), now,
                        { L"The pace the games were made for. The only one that counts for the leaderboards.",
                          L"15% faster: a spring in the step, and every jump still feels familiar. No leaderboard scores.",
                          L"30% faster: long leaps and quick turns, for levels you know well. No leaderboard scores.",
                          L"50% faster: full throttle, and the edges come at you quickly. No leaderboard scores." });
    };
    const auto looks = [&c] {
        return HelpFn(Choice(L"Graphics", { L"Original", L"Remake" }, [&c] { return LooksNow(c); }, [&c](int i) { SetLooks(c, i); }), [&c]() -> std::wstring {
            const int i = LooksNow(c);
            return i == 0 ? L"Heroes, animations and scenery just as the games came." : i == 1 ? L"Remade heroes and animations, the whole sky, mist and scenery. Plays exactly the same."
                                                                                          : L"Your own mix, from Characters and World.";
        });
    };

    const auto cameraStyle = [&c] {
        const auto style = [&c] { return CameraNow(c); };
        return HelpFn(Choice(L"Camera", { L"Original", L"Smooth", L"Free", L"Wide", L"Immersive" }, style, [&c](int i) { SetCamera(c, i); }), [style]() -> std::wstring {
            static const wchar_t* t[] = { L"As the games came: fixed behind the hero, and every step shows.",
                                          L"The original view, but it glides after the hero. Plays exactly the same.",
                                          L"The right stick or the mouse looks all round the hero, up and down too. Sets Movement to Analog: no leaderboard scores.",
                                          L"As Free, but from further off and higher: you see more of the way. Sets Movement to Analog: no leaderboard scores.",
                                          L"First person: the same game through the hero's own eyes, his hands swinging as he runs. The mouse or right stick looks round." };
            const int i = style();
            return i < 0 ? std::wstring(L"Your own mix, from Camera & Controls.") : std::wstring(t[i]);
        });
    };

    const auto items = [&c, rossoHere, missing] {
        Row r = HelpEach(Choice(L"Collectibles", { L"Original", L"Presents", L"Vegetables", L"Eggs" }, [&c] { return c.collectibles; }, [&c](int i) { c.collectibles = i; }),
                         [&c] { return c.collectibles; },
                         { L"As each game came: presents for Santa, vegetables for Rosso, eggs in his Easter levels.", L"Santa's presents in every level, Rosso's too. They count the same.",
                           L"Carrots, turnips and cabbages in every level, Santa's too. They count the same.", L"Blue, yellow and red Easter eggs in every level. They count the same." });
        return Needs(std::move(r), rossoHere, missing);
    };

    {
        Page pg{ L"Play", {} };
        // Below the five heroes (definitive_play.inc).
        pg.rows.push_back(speed());
        pg.rows.push_back(cameraStyle());
        pg.rows.push_back(items());
        pg.rows.push_back(HelpEach(Choice(L"Scenery", { L"Original", L"Remake" }, [&c] { return c.world_enabled ? 1 : 0; }, [&c](int i) { c.world_enabled = i ? 2 : 0; }),
                                   [&c] { return c.world_enabled ? 1 : 0; }, { L"The games' own sky, and black below the levels.", L"The whole sky, mist and scenery round the level. Plays exactly the same." }));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"General", {} };
        pg.rows.push_back(looks());
        pg.rows.push_back(who());
        pg.rows.push_back(speed());
        pg.rows.push_back(cameraStyle());
        pg.rows.push_back(items());
        Row original{ L"Original options", nothing, [](int) {} };
        original.button = true;
        original.open = [] { Close(true); ReadOriginalMix(); originalOpen = GameCommand(g_fromPause ? 7 : 1, 0); };
        pg.rows.push_back(Help(std::move(original), L"The game's own options."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Characters", {} };   // three rows below the heroes' cards, where the looks are chosen (definitive_play.inc)
        Row suit = Choice(L"Suit colour", { L"Original", L"Green", L"Blue", L"Gold", L"Rainbow" }, [&c] { return c.suit_colour; }, [&c](int i) { c.suit_colour = i; });
        pg.rows.push_back(Needs(Help(std::move(suit), L"The colour of Santa's suit. Rainbow changes slowly."), [&c] { return c.santa_look != 0; }, L"For the HD and Remake Santa."));
        pg.rows.push_back(HelpEach(Choice(L"Animations", { L"Original", L"Remake", L"Expressive" }, [&c] { return c.santa_anims == 0 ? 0 : c.santa_anims == 3 ? 2 : 1; },
                                          [&c](int i) { c.santa_anims = i == 2 ? 3 : i; }), [&c] { return c.santa_anims == 0 ? 0 : c.santa_anims == 3 ? 2 : 1; },
                                   { L"The animations the games came with.", L"A livelier run, jump and idle, and real steps. Looks only: he moves the same.",
                                     L"Remake, with bigger strides and more swing. Looks only: he moves the same." }));
        pg.rows.push_back(Needs(HelpEach(Toggle(L"Natural footing", c.feet_ground), [&c] { return c.feet_ground ? 1 : 0; },
                                         { L"Boots stay level, as in the original game.", L"Boots fit slopes and stairs. Looks only." }),
                                [&c] { return c.santa_look != 0; }, L"For the HD and Remake Santa."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Moves", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Getting about"));
        const auto way = [&c] { return c.free_move ? 2 : c.key_strafe ? 1 : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Movement", { L"Original", L"Sidestep", L"Analog" }, way, [&c](int i) { c.free_move = i == 2; c.key_strafe = i == 1; }), way,
                                   { L"As the games came: left and right turn the hero, up runs.",
                                     L"For the keyboard: A and D step sideways. The mouse or the arrow keys turn the hero. No leaderboard scores.",
                                     L"The hero runs where the stick or the keys point, seen from the camera, at any angle. No leaderboard scores." }));
        const auto dash = [&c] { return c.santa_dash; };
        pg.rows.push_back(HelpEach(Choice(L"Dash (RB/Shift)", { L"Off", L"Sprint", L"Long" }, dash, [&c](int i) { c.santa_dash = i; }), dash,
                                   { L"No dash, as the games came.", L"Tap for a short dash, keep holding to sprint. Once in the air too. No leaderboard scores.",
                                     L"A long burst for as long as you hold it. Once in the air too. No leaderboard scores." }));
        const auto style = [&c] { return c.santa_dash_style; };
        pg.rows.push_back(Needs(HelpEach(Choice(L"Dash style", { L"Hop", L"Ground" }, style, [&c](int i) { c.santa_dash_style = i; }), style,
                                         { L"A dash from the ground starts with a jump.", L"A dash from the ground glides along it." }),
                                [&c] { return c.santa_dash != 0; }, L"Only with the dash on."));
        pg.rows.push_back(Header(L"Creatures"));
        const auto attack = [&c] { return c.santa_sack; };
        pg.rows.push_back(HelpEach(Choice(L"Attack (X/F)", { L"Off", L"Swipes", L"Swings" }, attack, [&c](int i) { c.santa_sack = i; }), attack,
                                   { L"Creatures can only be avoided, as the games came.",
                                     L"Santa swings his sack and Rosso his basket: two quick swipes, a spin in the air. One hit defeats a creature. No leaderboard scores.",
                                     L"Three wide swings in a row that reach further, a spin in the air. One hit defeats a creature. No leaderboard scores." }));
        pg.rows.push_back(HelpEach(Toggle(L"Bounce on creatures", c.stomp_kills), [&c] { return c.stomp_kills ? 1 : 0; },
                                   { L"Jumping on a creature hurts, as the games came.", L"Jumping on a creature defeats it and bounces you up. No leaderboard scores." }));
        pg.rows.push_back(Header(L"Finding things"));
        const auto finder = [&c] { return c.gift_finder ? 1 + c.gift_finder_mode : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Finder (LB/Tab)", { L"Off", L"Hidden", L"Nearest" }, finder, [&c](int i) { c.gift_finder = i > 0; if (i) c.gift_finder_mode = i - 1; }), finder,
                                   { L"You find everything yourself, as the games came.",
                                     L"An arrow to a present, or to a vegetable in Rosso's levels: those off the beaten track first. No leaderboard scores.",
                                     L"An arrow to the nearest present, or vegetable in Rosso's levels. No leaderboard scores." }));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"World", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Time of day"));
        pg.rows.push_back(HelpEach(Choice(L"Santa's levels", { L"Night", L"Day" }, [&c] { return c.santa_sky ? 1 : 0; }, [&c](int i) { c.santa_sky = i == 1; }),
                                   [&c] { return c.santa_sky ? 1 : 0; }, { L"The winter night, as his games came.", L"Rosso's daylight over Santa's levels, those of 2002 too: a blue sky, and white hills." }));
        pg.rows.push_back(Needs(HelpEach(Choice(L"Rosso's levels", { L"Night", L"Day" }, [&c] { return c.rosso_sky ? 1 : 0; }, [&c](int i) { c.rosso_sky = i == 1; }),
                                         [&c] { return c.rosso_sky ? 1 : 0; }, { L"Santa's night over Rosso's levels: dark meadows under the stars.", L"A blue sky with clouds and green hills, as fits his spring levels." }),
                                rossoHere, missing));
        pg.rows.push_back(Header(L"Every level"));
        pg.rows.push_back(HelpEach(Choice(L"Scenery", { L"Original", L"Remake" }, [&c] { return c.world_enabled ? 1 : 0; }, [&c](int i) { c.world_enabled = i ? 2 : 0; }),
                                   [&c] { return c.world_enabled ? 1 : 0; }, { L"The games' own sky, and black below the levels.", L"The whole sky, mist and scenery round every level: what is on in this list." }));
        const size_t first = pg.rows.size();
        take(pg, L"Scenery", { L"Whole sky", L"Mist below", L"Mist tone", L"Mist surface", L"Valley floor", L"Floating props", L"Solid undersides" });
        take(pg, L"Visuals", { L"Dark corners", L"Far props" });
        for (size_t i = first; i < pg.rows.size(); ++i) pg.rows[i].visible = nullptr;   // they were for the first-person mode's menu
        for (size_t i = first; i < pg.rows.size(); ++i) pg.rows[i] = Needs(std::move(pg.rows[i]), [&c] { return c.world_enabled != 0; }, L"Only with the Remake scenery.");
        // The big mod's names say what a setting does to the picture there; here they say what you see.
        Rename(pg, L"Whole sky", L"Full sky");
        Rename(pg, L"Mist below", L"Valley mist");
        Rename(pg, L"Mist tone", L"Mist colour", { L"Natural", L"Darker" });
        Rename(pg, L"Mist surface", L"Drifting mist");
        Rename(pg, L"Valley floor", L"Snowy valley");
        Rename(pg, L"Floating props", L"Grounded scenery");
        Rename(pg, L"Solid undersides", L"Solid platforms");
        Rename(pg, L"Dark corners", L"Corner light", { L"Original", L"Soft", L"Bright" });
        Rename(pg, L"Far props", L"Distant scenery", { L"Show", L"Hide" });
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Camera & Controls", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"View"));
        pg.rows.push_back(cameraStyle());
        take(pg, L"Camera");
        std::erase_if(pg.rows, [](const Row& r) { return !r.header && r.label == L"View"; });   // it is one of the styles above
        pg.rows.push_back(HelpEach(Toggle(L"Look up and down", c.camera_look), [&c] { return c.camera_look ? 1 : 0; },
                                   { L"The camera keeps its angle, as the games came.", L"The right stick or the mouse also tilts the camera. R3 or the middle mouse button makes it level again." }));
        static constexpr float kBack[4] = { 0.f, 0.5f, 1.f, 2.f };
        const auto back = [&c] { for (int i = 0; i < 4; ++i) if (std::fabs(c.camera_follow - kBack[i]) < 0.02f) return i; return -1; };
        pg.rows.push_back(Needs(HelpEach(Choice(L"Swing back", { L"Never", L"Slow", L"Normal", L"Fast" }, back, [&c](int i) { c.camera_follow = kBack[i]; }), back,
                                         { L"The camera stays where you turned it. R3 or the middle mouse button puts it behind the hero.", L"Behind a running hero again after a while.",
                                           L"Behind a running hero again soon.", L"Behind a running hero again at once." }),
                                [&c] { return c.free_move || c.camera_look; }, L"For Look Up and Down, and for Analog movement."));
        pg.rows.push_back(Header(L"Mouse and controller"));
        take(pg, L"Controls");
        Rename(pg, L"Invert camera X", L"Invert left / right");
        Rename(pg, L"Invert camera Y", L"Invert up / down");
        std::erase_if(pg.rows, [](const Row& r) { return r.label == L"Restart key"; });   // Restart level is in the pause menu
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Display", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Screen"));
        take(pg, L"Display");
        std::erase_if(pg.rows, [](const Row& r) { return r.label == L"World look"; });
        take(pg, L"On-screen info", { L"FPS counter", L"Mod info position" });
        Rename(pg, L"Vertical sync", L"Vertical sync", { L"Default", L"On", L"Off" });
        Rename(pg, L"Texture filtering", L"Texture sharpness", { L"Game default", L"2x", L"4x", L"8x", L"16x" });
        Rename(pg, L"Window size", L"Window size", { L"Game default", L"1280 x 720", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" });
        Rename(pg, L"FPS counter", L"Show frame rate");
        Rename(pg, L"Mod info position", L"Frame rate corner");
        static constexpr core::WindowMode kModes[3] = { core::WindowMode::Borderless, core::WindowMode::Windowed, core::WindowMode::Exclusive };
        const auto mode = [&c] { for (int i = 0; i < 3; ++i) if (c.window_mode == kModes[i]) return i; return 0; };
        for (Row& r : pg.rows) if (r.label == L"Window") {
            r = HelpEach(Choice(L"Screen mode", { L"Borderless", L"Windowed", L"Fullscreen" }, mode, [&c](int i) { c.window_mode = kModes[i]; }), mode,
                         { L"Fills the screen, and switching to another program is instant.", L"A window with a title bar. Its size is the row below.",
                           L"The whole screen for the game alone. Switching to another program is slow, and some screens flicker." });
            r.display = true;
        }
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Sound", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Volume"));
        take(pg, L"Volume");
        pg.rows.push_back(Header(L"Sound effects"));
        namespace os = audio::old_sounds;
        static constexpr int kPackOf[4] = { os::kHd, os::kHd, os::kRosso, os::kClassic };
        pg.rows.push_back(HelpFn(Choice(L"Sound effects", { L"Original", L"Santa HD", L"Rosso", L"Santa 2002" }, [&c] { return c.sound_source; }, [&c](int i) { c.sound_source = i; }), [&c]() -> std::wstring {
            static const wchar_t* t[] = { L"Each game's own: the HD game's effects in its levels and the menus, Rosso's in his levels, those of 2002 in the first game's.",
                                          L"The effects of the HD game, with Santa's voice, in every level and menu.", L"The effects of Rosso's game in every level and menu: jumps, pickups, creatures. No voice.",
                                          L"The effects of the first game in every level and menu. No voice." };
            const int i = std::clamp(c.sound_source, 0, 3);
            return i && !os::Here(kPackOf[i]) ? std::wstring(L"Not imported yet: run definitive-import.exe with your copies of the old games.") : std::wstring(t[i]);
        }));
        pg.rows.push_back(Header(L"Soundtrack"));
        take(pg, L"Soundtrack");
        namespace mu = audio::music;
        static constexpr int kSound[5] = { mu::kGame, mu::kHdGame, mu::kClassic, mu::kRosso, mu::kCustom };
        const auto which = [&c] { for (int i = 0; i < 5; ++i) if (c.music_source == kSound[i]) return i; return 0; };
        for (Row& r : pg.rows) {
            if (r.label == L"Soundtrack" && r.pick) {
                r = HelpFn(Choice(L"Soundtrack", { L"Original", L"Santa HD", L"Santa 2002", L"Rosso", L"My folder" }, which, [&c](int i) { mu::EndPreview(); c.music_source = kSound[i]; }), [which, &c]() -> std::wstring {
                    static const wchar_t* t[] = { L"Each game's own: the HD game's music in its levels and the menus, the tune of 2002 in those levels, Rosso's song in his.",
                                                  L"The music of the HD game, in every level and menu.", L"The tune of 2002, in every level and menu.", L"Rosso's song, in every level and menu.",
                                                  L"Your own music, from scit-music\\custom in the game's folder." };
                    const int i = which();
                    if (i >= 2 && mu::TrackCount(c.music_source) == 0)
                        return i == 4 ? L"Nothing there yet: put music in scit-music\\custom in the game's folder." : L"Not imported yet: run definitive-import.exe with your copies of the old games.";
                    return t[i];
                });
            } else if (r.label == L"Shuffle music" || r.label == L"MIDI loudness") r.visible = [&c] { return c.music_source == mu::kCustom; };
            else if (r.label == L"Preview track") r.visible = [&c] { return c.music_source == mu::kCustom && mu::TrackCount(mu::kCustom) > 1; };
            else if (r.label == L"Restart track") r.visible = [&c] { return c.music_source != mu::kGame && c.music_source != mu::kHdGame; };
        }
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Co-op", {} };
        {   // the lobby: four rows below the two places (definitive_play.inc); its button does the rest
            namespace co = gameplay::coop;
            Page all{ L"Co-op", {} }, how{ L"Co-op style", {} };
            take(all, L"Co-op");
            take(how, L"Co-op style", { L"Co-op style" });
            pg.live = true;
            pg.rows.push_back(who());
            pg.rows.push_back(speed());
            for (Row& r : how.rows) pg.rows.push_back(std::move(r));
            bool other = false;
            for (Row& r : all.rows) {
                if (r.label == L"Friends can join" || r.label == L"Stop playing together") pg.rows.push_back(std::move(r));
                else if (r.label.empty() && !other) { other = true; pg.rows.push_back(std::move(r)); }   // another copy on this PC
            }
            for (Row& r : pg.rows) if (r.label == L"Stop playing together") r.visible = [] { return co::Active(); };   // before that, the button cancels
        }
        p.push_back(std::move(pg));
        Page style{ L"Co-op style", {} };
        take(style, L"Co-op style");
        p.push_back(std::move(style));
        Page both{ L"Together", {} };
        const auto say = [&both](const wchar_t* label, const wchar_t* value, const wchar_t* text) { both.rows.push_back(Help(Row{ label, [value] { return std::wstring(value); }, [](int) {} }, text)); };
        say(L"Presents, lives", L"Shared", L"Presents, vegetables, checkpoints, defeated creatures and lives count for both.");
        say(L"Heroes and moves", L"Your own", L"Who you play as, the moves, the speed, the camera and the music: each player's own settings.");
        say(L"Levels", L"All three games", L"The leader picks the level. For Rosso's levels, both of you need them imported.");
        say(L"Best times", L"Not kept", L"No best times, ranks or leaderboard scores while you play together.");
        p.push_back(std::move(both));
    }
    // One way of writing names, for the rows taken from the big mod as well.
    for (Page& pg : p) for (Row& r : pg.rows) {
        if (r.label.empty()) continue;   // somebody's name
        r.label = TitleCase(r.label);
        if (r.dynLabel) r.dynLabel = [was = r.dynLabel] { return TitleCase(was()); };
        if (r.label == L"Playing" || r.label == L"Preview Track") continue;   // the name of a file
        for (auto& n : r.names) n = TitleCase(n);
        if (r.value) r.value = [was = r.value] { return TitleCase(was()); };
    }
    return p;
}
