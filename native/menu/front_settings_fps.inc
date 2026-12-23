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
take(L"Appearance", L"Sway", L"Sway");
take(L"Position", L"Weapon view", L"Place and lens").press = true;
head(L"In the picture");
take(L"Position", L"Preview weapon", L"Weapon", {}, L"The weapon shown here. The keys 1 to 8 choose it too.");

category(L"Crosshair", L"Its shape, size and colour, as large as in play.");
v.back().beside = fr::kCrossBeside;
head(L"Shape");
take(L"Crosshair", L"Style", L"Style");
take(L"Crosshair", L"Movement", L"Movement");
take(L"Crosshair", L"Size", L"Size");
take(L"Crosshair", L"Width", L"Width");
take(L"Crosshair", L"Gap", L"Gap");
head(L"Colour");
take(L"Crosshair", L"Colour", L"Colour");
take(L"Crosshair", L"Outline", L"Dark outline");
take(L"Crosshair", L"Opacity", L"Opacity");

category(L"Graphics", L"The scenery round the levels, and how much there is to see in a fight. It only changes the looks.");
head(L"Scenery");
put(HelpEach(Choice(L"Graphics", { L"Original", L"Blizzard" }, [&c] { return ch::fps::GetGraphics(c); }, [&c](int i) { ch::fps::SetGraphics(c, i); }), [&c] { return ch::fps::GetGraphics(c); },
             { L"The levels hang in the dark, as in the original game.", L"Villages, a valley and mist round the levels, and a sky all the way round." }));
const auto lit = [&c] { return c.world_enabled != 0; };
shownWhen(put(HelpEach(Choice(L"Time of day", { L"Night", L"Day" }, [&c] { return c.santa_sky ? 1 : 0; }, [&c](int i) { c.santa_sky = i == 1; }), [&c] { return c.santa_sky ? 1 : 0; },
                       { L"Santa's levels at night, as in the original game.", L"Santa's levels on a clear winter day. The Long Way Home keeps its own light." })), lit);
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
head(L"Mouse");
take(L"Aim", L"Mouse speed", L"Mouse sensitivity");
head(L"Controller");
take(L"Aim", L"Stick speed", L"Right stick sensitivity");
take(L"Aim", L"Move deadzone", L"Left stick dead zone");
take(L"Aim", L"Aim deadzone", L"Right stick dead zone");
Row pad{ L"Input device", [] { return opt::Words(0x3B + opt::Get(0xBC), L"All"); }, [](int dir) { for (int i = 0; i < (dir < 0 ? 3 : 1); ++i) opt::Send(opt::kPad); } };
pad.visible = opt::Here;
put(Help(std::move(pad), L"Which of keyboard, mouse and controller the game listens to. Takes effect when you leave Settings."));
head(L"View");
take(L"Aim", L"Field of view", L"Field of view", {}, L"How much of the world you see, in degrees. 90 is the classic shooter view. The weapon keeps its size.");
take(L"Aim", L"Invert X", L"Invert horizontal");
take(L"Aim", L"Invert Y", L"Invert vertical");

category(L"Keys", L"A key or a mouse button for everything. Choose one, then press the key you want.");
namespace bk = core::bkeys;
const auto keys = [&](const wchar_t* page, std::initializer_list<int> which) {
    for (int i : which) take(page, bk::kLabel[i], i == bk::kDash ? L"Dash" : i == bk::kSlide ? L"Slide" : bk::kLabel[i]).press = true;
};
head(L"Moving");
keys(L"Keys", { bk::kForward, bk::kBack, bk::kLeft, bk::kRight, bk::kJump, bk::kDash, bk::kSlide });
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
