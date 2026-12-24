// Blizzard's Settings (front_settings.inc includes this inside SetCategories, with its helpers): the rows are those of FpsPages, with plainer names.
category(L"Combat", L"The four choices, the same as before a level, and how the creatures fight.");
head(L"How you play");
for (int w = 0; w < fr::kChoiceRows; ++w) {
    Names names;
    std::vector<std::wstring> about;
    for (int o = 0; o < ChoiceAt(w).options; ++o) { names.push_back(ChoiceAt(w).option[o].name); about.push_back(ChoiceAt(w).option[o].about); }
    Row r = Choice(ChoiceAt(w).label, names, [w] { return ChoiceNow(w); }, [w](int i) { ChoiceSet(w, i); }, L"Own");
    r.help = [w, about] { const int i = ChoiceNow(w); return i < 0 ? std::wstring(L"Own: you changed a detail yourself. Choose one of these to set them all again.") : about[size_t(i)]; };
    put(std::move(r));
}
put(Help(Row{ L"Set the four back", [] { return std::wstring(L"Standard"); }, [&c](int) { ch::fps::SetStandard(c); } }, L"Normal, creatures on their path, no extra ones, and quick moves: as Blizzard comes.")).press = true;
head(L"Creatures and weapons");
take(L"Combat", L"Creatures return", L"Creatures come back");
take(L"Combat", L"Reloads", L"Reloading");
take(L"Combat", L"Balance", L"Balance", { L"Standard", L"Experimental" });
take(L"Combat", L"Original levels", L"Level 1-2", { L"Rebuilt", L"Original" });
head(L"Set back");
take(L"General", L"Reset Blizzard", L"All of Blizzard's settings");
take(L"General", L"Reset shared", L"Display, sound and scenery");

category(L"Moves", L"What Santa can do. The choice Moves sets the first four together.");
head(L"Quick moves", ch::fps::kQuick);
take(L"Movement", L"Dodge dash", L"Dash");
take(L"Movement", L"Slide", L"Slide");
take(L"Movement", L"Bunny hop", L"Bunny hop");
take(L"Movement", L"Ledge help", L"Ledge help");
head(L"Help");
take(L"Movement", L"Finder points to", L"Present finder", { L"Off", L"Hidden First", L"Nearest" });
take(L"Movement", L"Checkpoint travel", L"Checkpoint travel");

category(L"Weapons", L"How the weapon and Santa's hands look, and where they are held.");
v.back().beside = fr::kWeaponBeside;
head(L"Look");
take(L"Appearance", L"Weapon style", L"Style");
take(L"Appearance", L"Gloves", L"Gloves");
take(L"Appearance", L"Brightness", L"Brightness", {}, L"How bright the weapons are. They also take the tone of the level: dark at night, warm at sunset.");
take(L"Appearance", L"Knife tricks", L"Knife tricks");
take(L"Appearance", L"Legs in a slide", L"Legs in a slide");
head(L"Place");
take(L"Appearance", L"Placement", L"Shown");
take(L"Appearance", L"Hand", L"Hand");
take(L"Position", L"Preset", L"Distance");
take(L"Position", L"Side", L"Sideways");
take(L"Position", L"Height", L"Height");
take(L"Position", L"Depth", L"Depth");
take(L"Position", L"Gun FOV", L"Lens");
take(L"Appearance", L"Sway", L"Sway", {}, L"How much the weapon swings as you walk and turn.");
take(L"Position", L"Weapon view", L"Place and lens").press = true;
head(L"In the picture");
take(L"Position", L"Preview weapon", L"Weapon", {}, L"The weapon shown here. The keys 1 to 8 choose it too.");

category(L"Crosshair", L"Its shape, size and colour, as large as in play.");
v.back().beside = fr::kCrossBeside;
head(L"Shape");
take(L"Crosshair", L"Style", L"Style");
take(L"Crosshair", L"Movement", L"Movement");
take(L"Crosshair", L"Size", L"Size", {}, L"How long the bars are.");
take(L"Crosshair", L"Width", L"Width", {}, L"How thick the bars are.");
take(L"Crosshair", L"Gap", L"Gap", {}, L"How far the bars stand from the middle.");
head(L"Colour");
take(L"Crosshair", L"Colour", L"Colour");
take(L"Crosshair", L"Outline", L"Dark outline");
take(L"Crosshair", L"Opacity", L"Opacity", {}, L"How solid it is drawn.");

category(L"Graphics", L"The scenery round the levels, and how much there is to see in a fight. It only changes the looks.");
head(L"Scenery");
put(HelpEach(Choice(L"Graphics", { L"Original", L"Blizzard" }, [&c] { return ch::fps::GetGraphics(c); }, [&c](int i) { ch::fps::SetGraphics(c, i); }), [&c] { return ch::fps::GetGraphics(c); },
             { L"The levels hang in the dark, as in the original game.", L"Villages, a valley and mist round the levels, and a sky all the way round." }));
const auto lit = [&c] { return c.world_enabled != 0; };
shownWhen(put(HelpEach(Choice(L"Time of day", { L"Night", L"Day" }, [&c] { return c.santa_sky ? 1 : 0; }, [&c](int i) { c.santa_sky = i == 1; }), [&c] { return c.santa_sky ? 1 : 0; },
                       { L"Santa's levels at night, as in the original game.", L"Santa's levels on a clear winter day. The Long Way Home keeps its own light." })), lit);
rossoLight();
shownWhen(v.back().items.back(), lit);
shownWhen(take(L"Scenery", L"Mist below", L"Mist"), lit);
shownWhen(take(L"Visuals", L"Far props", L"Distant props", { L"Show", L"Hide" }), lit);
shownWhen(take(L"Visuals", L"Dark corners", L"Dark areas", { L"Original", L"Lighter", L"Lightest" }), lit);
head(L"In a fight");
take(L"Visuals", L"Effects", L"Flashes and red screen");
take(L"Visuals", L"Creature effects", L"Creature attacks");
take(L"Visuals", L"Hit effects", L"Hits");
take(L"Visuals", L"Shot trails", L"Shot trails");
take(L"Visuals", L"Bullet holes", L"Marks of shots");
take(L"Visuals", L"Warning marks", L"Warnings over creatures");
take(L"Visuals", L"Parry star", L"Parry star");
take(L"Visuals", L"Walls & items", L"Items behind walls", { L"Show", L"Hide" });

category(L"Controls", L"Mouse, controller and the view.");
head(L"Mouse and keyboard");
take(L"Aim", L"Mouse speed", L"Mouse sensitivity", {}, L"How fast the mouse turns you.");
{
    static const std::vector<std::string> names = { "", "F5", "F6", "F7", "F8", "BACKSPACE" };
    put(Help(Choice(L"Quick restart key", { L"Off", L"F5", L"F6", L"F7", L"F8", L"Backspace" }, [&c] { return c.quick_restart_enabled ? IndexOf(names, c.quick_restart_key) : 0; },
                    [&c](int i) { c.quick_restart_enabled = i > 0; if (i > 0) c.quick_restart_key = names[size_t(i)]; }), L"A keyboard key that restarts the level at once."));
}
head(L"Controller");
take(L"Aim", L"Stick speed", L"Right stick sensitivity", {}, L"How fast the right stick turns you.");
take(L"Aim", L"Move deadzone", L"Left stick dead zone", {}, L"How far the left stick moves before Santa does.");
take(L"Aim", L"Aim deadzone", L"Right stick dead zone", {}, L"How far the right stick moves before the view does.");
{
    Row shake{ L"Vibration", [&c] { return Fmt(L"%.0f%%", double(c.rumble_scale * 100.f)); }, [&c](int d) { c.rumble_scale = std::clamp(std::round(c.rumble_scale * 4.f + float(d)) / 4.f, 0.f, 1.f); } };
    shake.sliderValue = &c.rumble_scale;
    shake.range = { 0.f, 1.f, 0.25f };
    shake.resetValue = 1.f;
    put(Help(std::move(shake), L"How strongly the controller shakes. 0%: never."));
}
Row pad{ L"Input device", [] { return opt::Words(0x3B + opt::Get(0xBC), L"All"); }, [](int dir) { for (int i = 0; i < (dir < 0 ? 3 : 1); ++i) opt::Send(opt::kPad); } };
pad.visible = opt::Here;
put(Help(std::move(pad), L"Which of keyboard, mouse and controller the game listens to. Takes effect when you leave Settings."));
head(L"View");
take(L"Aim", L"Field of view", L"Field of view", {}, L"How much of the world you see, in degrees. 90 is the classic shooter view. The weapon keeps its size.");
take(L"Aim", L"Invert X", L"Invert horizontal", {}, L"Turns the view the other way left and right.");
take(L"Aim", L"Invert Y", L"Invert vertical", {}, L"Turns the view the other way up and down.");
head(L"Controller buttons");
info(L"Fire", L"RT", L"Hold it to keep firing, with the weapons that can.");
info(L"Scope / stab", L"LT", L"The Icicle Rifle looks through its scope, the knife stabs.");
info(L"Jump", L"A", L"Always there.");
info(L"Parry", L"B", L"Just before a creature's attack lands. It also gives you ammunition.");
info(L"Dash", L"B twice", L"With Dash on, under Moves.");
info(L"Slide", L"D-pad down", L"With Slide on, under Moves, while running.");
info(L"Reload", L"X", L"With Reloading on, under Combat.");
info(L"Look it over", L"Y", L"Santa turns the weapon in his hands.");
info(L"Weapon before, next", L"LB  /  RB", L"Through the weapons you have found.");
info(L"Last weapon", L"Y twice  /  R3", L"Back to the one you held before.");
info(L"Present finder", L"L3", L"With Present Finder on, under Moves.");
info(L"Checkpoint travel", L"Y", L"On a checkpoint you have reached, with Checkpoint Travel on, under Moves.");

category(L"Keys", L"A key or a mouse button for everything. Choose one, then press the key you want.");
namespace bk = core::bkeys;
const auto keys = [&](const wchar_t* page, std::initializer_list<int> which) {
    for (int i : which) take(page, bk::kLabel[i], i == bk::kDash ? L"Dash" : i == bk::kSlide ? L"Slide" : i == bk::kTravel ? L"Checkpoint travel" : bk::kLabel[i]).press = true;
};
head(L"Moving");
keys(L"Keys", { bk::kForward, bk::kBack, bk::kLeft, bk::kRight, bk::kJump, bk::kDash, bk::kSlide });
keys(L"Movement", { bk::kTravel });
head(L"Fighting");
keys(L"Keys", { bk::kFire });
keys(L"More keys", { bk::kAim, bk::kReload, bk::kParry, bk::kInspect, bk::kFinder });
head(L"Weapons");
keys(L"More keys", { bk::kSwap, bk::kNext, bk::kPrev });
keys(L"Weapon keys", { bk::kGun1, bk::kGun2, bk::kGun3, bk::kGun4, bk::kGun5, bk::kGun6, bk::kGun7, bk::kGun8 });
head(L"Set back");
take(L"Key settings", L"All keys", L"All keys").press = true;

display();
sound();
