// The Definitive edition's menu, made of the rows native_menu.cpp has (included there, in its unnamed namespace).
// Play (the games' cards, who, how fast) and seven short lists: how the games play changes only with the speed and with Moves, which is off at first.


// The camera: 0 Classic, as the games came; 1 Free, turned all round the hero with every kind of movement; 2 First Person, through his own eyes.
void SetCamera(core::ModConfig& c, int i) { c.first_person = i == 2; c.camera_free = i == 1; c.camera_look = false; }
int CameraNow(const core::ModConfig& c) { return c.first_person ? 2 : c.camera_free ? 1 : 0; }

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
    const auto missing = L"Comes with your copy of Rosso Rabbit in Trouble: Extras, Add Your Old Games.";

    const auto who = [&c, rossoHere, missing] {
        Row r = HelpEach(Choice(L"Play as", { L"Default", L"Santa", L"Rosso" }, [&c] { return c.hero; }, [&c](int i) { c.hero = i; }), [&c] { return c.hero; },
                         { L"Each game with its own hero: Santa in his levels, Rosso in his.", L"Santa runs through every level, Rosso's meadows too.", L"Rosso hops through every level, Santa's snow too." });
        return Needs(std::move(r), rossoHere, missing);
    };
    // Four speeds with a name; one from the settings file that is none of them shows as the nearest below it.
    const auto speed = [&c] {
        static constexpr float k[4] = { 1.00f, 1.15f, 1.30f, 1.50f };
        const auto now = [&c] { int i = 0; for (int j = 0; j < 4; ++j) if (c.santa_speed >= k[j] - 0.005f) i = j; return i; };
        return HelpEach(Choice(L"Speed", { L"Default", L"Sport", L"Turbo", L"Nitro" }, now, [&c](int i) { c.santa_speed = k[i]; }), now,
                        { L"The pace the games were made for. The only one that counts for the leaderboards.",
                          L"15% faster: a spring in the step, and every jump still feels familiar. No leaderboard scores.",
                          L"30% faster: long leaps and quick turns, for levels you know well. No leaderboard scores.",
                          L"50% faster: full throttle, and the edges come at you quickly. No leaderboard scores." });
    };
    const auto looks = [&c] {
        namespace pr = core::presets;
        return HelpFn(Choice(L"Graphics", { L"Classic", L"HD", L"Deluxe" }, [&c] { return pr::GraphicsNow(c); }, [&c](int i) { pr::SetGraphics(c, i); }), [&c]() -> std::wstring {
            namespace lo = gameplay::looks;
            const std::wstring later = game::InLevel() ? L" Levels change from the next one on." : L"";
            const int now = pr::GraphicsNow(c);
            if (!now) return (lo::Here(false) ? L"As the games looked when they were new: simple models, the old skies, black depths. Plays exactly the same."
                                              : L"The heroes as they were. Santa's Classic levels come with your old Santa games: Extras, Add Your Old Games.") + later;
            if (!lo::Here(true)) return L"Rosso's levels in HD are not made yet: Extras, Add Your Old Games." + later;
            return (now == 1 ? L"The HD game exactly as it was released, and Rosso's levels to match. Plays exactly the same."
                             : L"HD with more: finer heroes and livelier animations, the whole sky, mist and scenery round the levels. Plays exactly the same.") + later;
        });
    };

    const auto cameraStyle = [&c] {
        const auto style = [&c] { return CameraNow(c); };
        return HelpEach(Choice(L"Camera", { L"Classic", L"Free", L"First Person" }, style, [&c](int i) { SetCamera(c, i); }), style,
                        { L"Behind the hero, as the games came.",
                          L"The right stick or the mouse looks all round the hero, up and down too. It works with every kind of movement.",
                          L"Through the hero's own eyes, his hands swinging as he runs. The right stick or the mouse looks round." });
    };

    const auto items = [&c, rossoHere, missing] {
        Row r = HelpEach(Choice(L"Collectibles", { L"Default", L"Presents", L"Vegetables", L"Eggs" }, [&c] { return c.collectibles; }, [&c](int i) { c.collectibles = i; }),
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
        pg.rows.push_back(looks());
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
        pg.rows.push_back(Needs(SuitRow(L"Suit colour"), [&c] { return c.santa_look != 0; }, L"For the HD and Deluxe Santa."));
        const auto lively = [&c] { return c.santa_anims ? 1 : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Animations", { L"Classic", L"Deluxe" }, lively, [&c](int i) { c.santa_anims = i ? 3 : 0; }), lively,
                                   { L"The animations the games came with.", L"A livelier run, jump and idle, with bigger strides and more swing. Looks only: he moves the same." }));
        pg.rows.push_back(Needs(HelpEach(Toggle(L"Natural footing", c.feet_ground), [&c] { return c.feet_ground ? 1 : 0; },
                                         { L"Boots stay level, as in the original game.", L"Boots fit slopes and stairs. Looks only." }),
                                [&c] { return c.santa_look != 0; }, L"For the HD and Deluxe Santa."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Moves", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Getting about"));
        const auto way = [&c] { return c.free_move ? 2 : c.key_strafe ? 1 : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Movement", { L"Classic", L"Sidestep", L"Analog" }, way, [&c](int i) { c.free_move = i == 2; c.key_strafe = i == 1; }), way,
                                   { L"Left and right turn the hero, up runs. As the games came.",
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
        pg.rows.push_back(HelpEach(Toggle(L"Checkpoint Travel (Y/E)", c.checkpoint_travel), [&c] { return c.checkpoint_travel ? 1 : 0; },
                                   { L"The way back is on foot, as the games came.",
                                     L"The checkpoints you have reached glow. Stand on one, and you can go to any other, or to the start, for what you missed. No leaderboard scores." }));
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
        pg.rows.push_back(HelpEach(Choice(L"Scenery", { L"Classic", L"Deluxe" }, [&c] { return c.world_enabled ? 1 : 0; }, [&c](int i) { c.world_enabled = i ? 2 : 0; }),
                                   [&c] { return c.world_enabled ? 1 : 0; }, { L"The games' own sky, and black below the levels.", L"The whole sky, mist and scenery round every level: what is on in this list. With Graphics on Classic, Santa's nights and Rosso's days keep their games' own." }));
        const size_t first = pg.rows.size();
        take(pg, L"Scenery", { L"Whole sky", L"Mist below", L"Mist tone", L"Mist surface", L"Valley floor", L"Floating props", L"Solid undersides" });
        take(pg, L"Visuals", { L"Dark corners", L"Far props" });
        for (size_t i = first; i < pg.rows.size(); ++i) pg.rows[i].visible = nullptr;   // they were for the first-person mode's menu
        for (size_t i = first; i < pg.rows.size(); ++i) pg.rows[i] = Needs(std::move(pg.rows[i]), [&c] { return c.world_enabled != 0; }, L"Only with the Deluxe scenery.");
        // The big mod's names say what a setting does to the picture there; here they say what you see.
        Rename(pg, L"Whole sky", L"Full sky");
        Rename(pg, L"Mist below", L"Valley mist");
        Rename(pg, L"Mist tone", L"Mist colour", { L"Natural", L"Darker" });
        Rename(pg, L"Mist surface", L"Drifting mist");
        Rename(pg, L"Valley floor", L"Snowy valley");
        Rename(pg, L"Floating props", L"Grounded scenery");
        Rename(pg, L"Solid undersides", L"Solid platforms");
        Rename(pg, L"Dark corners", L"Corner light", { L"Default", L"Soft", L"Bright" });
        Rename(pg, L"Far props", L"Distant scenery", { L"Show", L"Hide" });
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Camera & Controls", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"View"));
        pg.rows.push_back(cameraStyle());
        const auto reach = [&c] { return core::presets::CameraDistance(c); };
        pg.rows.push_back(HelpEach(Choice(L"Distance", { L"Near", L"Default", L"Far" }, reach, [&c](int i) { core::presets::SetCameraDistance(c, i); }), reach,
                                   { L"Closer behind the hero, and a little lower.", L"As far behind the hero as the games had it.", L"Further off and higher: you see more of the way." }));
        const auto smooth = [&c] { return c.camera_smoothing > 0.01f ? 1 : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Smooth", { L"Off", L"On" }, smooth, [&c](int i) { c.camera_smoothing = i ? core::presets::kSmooth : 0.f; }), smooth,
                                   { L"The camera follows every step at once, as the games came.", L"The camera glides after the hero instead of following every step." }));
        static constexpr float kReturns[4] = { 0.f, 0.5f, 1.f, 2.f };
        const auto back = [&c] { int n = 0; for (int i = 1; i < 4; ++i) if (std::fabs(c.camera_follow - kReturns[i]) < std::fabs(c.camera_follow - kReturns[n])) n = i; return n; };
        pg.rows.push_back(HelpEach(Choice(L"Return", { L"Never", L"Slow", L"Normal", L"Fast" }, back, [&c](int i) { c.camera_follow = kReturns[i]; }), back,
                                   { L"The camera stays where you turned it, until R3 or the middle mouse button. With Classic movement it still comes back when the hero runs on.",
                                     L"The camera goes back behind a running hero after a while. R3 or the middle mouse button does it at once.",
                                     L"The camera goes back behind a running hero soon. R3 or the middle mouse button does it at once.",
                                     L"The camera goes back behind a running hero quickly. R3 or the middle mouse button does it at once." }));
        take(pg, L"Camera", { L"Field of view" });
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
        Rename(pg, L"Vertical sync", L"Vertical sync", { L"Default", L"On", L"Off" });
        Rename(pg, L"Texture filtering", L"Texture sharpness", { L"Game default", L"2x", L"4x", L"8x", L"16x" });
        Rename(pg, L"Window size", L"Window size", { L"Game default", L"1280 x 720", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" });
        static constexpr core::WindowMode kModes[3] = { core::WindowMode::Borderless, core::WindowMode::Windowed, core::WindowMode::Exclusive };
        const auto mode = [&c] { for (int i = 0; i < 3; ++i) if (c.window_mode == kModes[i]) return i; return 0; };
        for (Row& r : pg.rows) if (r.label == L"Window") {
            r = HelpEach(Choice(L"Screen mode", { L"Borderless", L"Windowed", L"Fullscreen" }, mode, [&c](int i) { c.window_mode = kModes[i]; }), mode,
                         { L"Fills the screen, and switching to another program is instant.", L"A window with a title bar. Its size is the row below.",
                           L"The whole screen for the game alone. Switching to another program is slow, and some screens flicker." });
            r.display = true;
        }
        pg.rows.push_back(Header(L"On-screen info"));
        pg.rows.push_back(HelpEach(Toggle(L"Left to find", c.present_tracker), [&c] { return c.present_tracker ? 1 : 0; },
                                   { L"Only the games' own counters.", L"How many presents are still hidden in the level. In Rosso's levels: vegetables or eggs." }));
        pg.rows.push_back(HelpEach(Toggle(L"Level timer", c.practice_mode), [&c] { return c.practice_mode ? 1 : 0; },
                                   { L"No clock, as the games came.", L"A clock for the level you are in. No leaderboard scores." }));
        take(pg, L"On-screen info", { L"FPS counter", L"Mod info position" });
        Rename(pg, L"FPS counter", L"Show frame rate");
        Rename(pg, L"Mod info position", L"Corner");
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Sound", {} };
        pg.scrolls = true;
        pg.rows.push_back(Header(L"Volume"));
        take(pg, L"Volume");
        pg.rows.push_back(Header(L"Sound effects"));
        // Whose they are: only what is there to choose from. (sound_source: 0 each game's own, 1 the HD game, 2 Rosso, 3 the first game)
        namespace os = audio::old_sounds;
        std::vector<int> whose = { 0, 1 };
        if (os::Here(os::kClassic)) whose.push_back(3);
        if (os::Here(os::kRosso)) whose.push_back(2);
        std::vector<std::wstring> names, texts;
        for (int i : whose) {
            static const wchar_t* n[] = { L"Default", L"Santa HD", L"Rosso", L"Santa Classic" };
            static const wchar_t* t[] = { L"Each game with its own effects: jumps, pickups, creatures.",
                                          L"The effects of the HD game, with Santa's voice, in every level and menu.", L"The effects of Rosso's game in every level and menu: jumps, pickups, creatures. No voice.",
                                          L"The effects of the first game (2002) in every level and menu. No voice." };
            names.push_back(n[i]);
            texts.push_back(t[i]);
        }
        const auto effects = [&c, whose] { for (size_t i = 0; i < whose.size(); ++i) if (whose[i] == c.sound_source) return int(i); return 0; };
        Row sounds = HelpEach(Choice(L"Sound effects", names, effects, [&c, whose](int i) { c.sound_source = whose[size_t(i)]; }), effects, texts);
        sounds.visible = [n = whose.size()] { return n > 2; };   // with the HD game alone they are the default already
        pg.rows.push_back(std::move(sounds));
        pg.rows.push_back(Header(L"Soundtrack"));
        take(pg, L"Soundtrack");
        namespace mu = audio::music;
        std::vector<int> songs = { mu::kGame, mu::kHdGame };
        if (mu::TrackCount(mu::kClassic)) songs.push_back(mu::kClassic);
        if (mu::TrackCount(mu::kRosso)) songs.push_back(mu::kRosso);
        if (songs.size() == 2) songs.pop_back();   // with the HD game alone its music is the default already
        for (int i : { mu::kCarols, mu::kWinter, mu::kFireside }) if (mu::TrackCount(i)) songs.push_back(i);
        songs.push_back(mu::kCustom);
        const auto which = [&c, songs] { for (size_t i = 0; i < songs.size(); ++i) if (c.music_source == songs[i]) return int(i); return 0; };
        for (Row& r : pg.rows) {
            if (r.label == L"Soundtrack" && r.pick) {
                std::vector<std::wstring> title;
                for (int i : songs) title.push_back(i == mu::kGame ? L"Default" : i == mu::kHdGame ? L"Santa HD" : i == mu::kClassic ? L"Santa Classic" : i == mu::kRosso ? L"Rosso" : i == mu::kCarols ? L"Starlight" : i == mu::kWinter ? L"Nocturne" : i == mu::kFireside ? L"Fireside" : L"My Music");
                r = HelpFn(Choice(L"Soundtrack", title, which, [&c, songs](int i) { mu::EndPreview(); c.music_source = songs[size_t(i)]; }), [which, songs]() -> std::wstring {
                    const int i = songs[size_t(which())];
                    if (i == mu::kCustom && mu::TrackCount(i) == 0) return L"Nothing there yet: put your own songs in scit-music\\custom, in the game's folder, or use Add My Music in the setup program.";
                    const std::wstring now = mu::TrackTitle();
                    if (i == mu::kCarols || i == mu::kWinter || i == mu::kFireside)
                        return std::wstring(i == mu::kCarols ? L"Wonder and hope" : i == mu::kWinter ? L"Longing and mystery" : L"Comfort and memories") + L": a piece composed for every level." + (now.empty() || now == L"Original OST" ? L"" : L" Now playing: " + now + L".");
                    return std::wstring(i == mu::kGame ? L"Each game with its own music." : i == mu::kHdGame ? L"The music of the HD game, everywhere." : i == mu::kClassic ? L"The tune of the first game (2002), everywhere."
                                        : i == mu::kRosso ? L"Rosso's song, everywhere." : L"The songs in your own music folder.") + (i != mu::kCustom || now.empty() || now == L"Original OST" ? L"" : L" Now playing: " + now + L".");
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
