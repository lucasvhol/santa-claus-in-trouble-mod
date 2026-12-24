#pragma once
// "Mod Options": the mod's settings as a real game window, opened from the game's main menu and pause
// menu (buttons added by menu_files.cpp). Built from the game's own widgets, font, sounds and focus
// handling; every setting applies immediately and is saved when the window closes.
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

namespace scit::menu {
namespace front { struct View; }
bool OwnTitle();                    // the main menu has the mod's title: the overlay draws it
const front::View* FrontScreen();   // the way into a level (front.hpp), while it shows; the overlay draws it whole
namespace book { struct View; }
std::vector<std::wstring> SettingsNotKept(int& seen);   // for the tests: settings that a save and a new start of the game would lose
struct Listed { std::wstring category, section, label, options, now, words; };   // options: "Off, On"; "slider"; "" for a value of its own
std::vector<Listed> SettingsList();                     // for the tests: every row of Settings as it is read there, in its order
std::vector<std::wstring> SettingsNotReached();          // for the tests: Blizzard: settings that a change over a paused level would not bring into it
std::vector<std::wstring> SettingsWithoutPlace();   // for the tests: the old pages' rows the Definitive edition's Settings do not have
const book::View* BookScreen();     // the Definitive edition's Settings (definitive_front.hpp), while it shows; the overlay draws it whole
bool UsingPad();                    // the pad was used last, not the keys or the mouse: which button a hint shows
bool Garden();                      // Rosso's frame: in his levels, and while his game is the one chosen
bool OwnsInput();                   // ... and the game gets no key and no button: they are all the screen's, until what closed it is let go

// Startup: hooks CDesktop::OnCommand and adds the button to the menus' keyboard / pad focus order.
// `native_window` = the ModOptions template is in the loose interface.cui (menu_files.cpp).
void Install(bool native_window);
bool Available();          // the button and window exist
bool IsOpen();
struct SantaView { int clip, angle; float height; float left = -1.f, top = -1.f; };   // v91: left / top (screen fractions) beside the window; -1 = in its middle
bool PreviewSanta(SantaView&);
// Coordinates are fractions of the game's virtual desktop.
struct ViewTracks {
    float left=0, right=0, top=0, pitch=0, fraction[8]{}, normal[8]{};
    int active=-1,mask=0;
};
bool WeaponTracks(ViewTracks& tracks);
// v91: a page that scrolls, as the overlay draws it over the window: section headers, switches, choice pills and the
// scroll bar (the game's pointer is a Windows cursor, above all of it). Places are in the window's template units
// (1024 x 700); on the screen, as a fraction of its width / height: o + units * s.
struct ListDraw {
    enum Shape { None, Header, Switch, Pills, Rail };   // Rail: a slider's name and value
    struct Slot { Shape shape = None; int chosen = -1; bool focused = false; std::vector<std::string> names; std::string text; };   // UTF-8
    float ox = 0, oy = 0, sx = 0, sy = 0;
    float rowTop = 0, pitch = 0, valueLeft = 0, valueRight = 0, frameLeft = 0, frameRight = 0, barX = 0, barTop = 0, barBottom = 0;
    Slot slot[8];
    int first = 0, shown = 0, total = 0;   // the rows shown, from which, of how many
};
bool ListWidgets(ListDraw& out);
// The Definitive edition's New Game (screen 1), Levels (2), Characters (3) and Play (4), as the overlay draws them over their empty buttons (menu_files.hpp has
// the places). UTF-8.
struct PlayDraw {
    float ox = 0, oy = 0, sx = 0, sy = 0;
    int screen = 0, game = 0;   // game: the card whose levels show
    struct Card { std::string name, line; int scene = 0, seed = 0, done = 0, total = 0; bool day = false, here = true, focused = false; } card[4];   // scene: rendering/banners.hpp
    struct Cast { std::string name, line; bool here = true, chosen = false, focused = false; } cast[5];   // Characters (screen 3), as portraits::Who counts
    struct Chapter { std::string name; int done = 0, total = 0; bool chosen = false, focused = false, extra = false; } chapter[6];
    struct Level { std::string name, line; int scene = 0, seed = 0, number = 0; bool day = false, done = false, focused = false; } level[4];
    int chapters = 0, levels = 0;
    // Play (screen 4): the hero stands in level[0]'s country; his versions, the settings, and a box with what the one looked at does, or the level's story.
    struct Hero { std::string name; std::vector<std::string> versions; std::vector<bool> have; int who = 0, version = 0; bool focused = false, versionFocused = false; } hero;
    struct Option { std::string label, value; bool focused = false; } option[4];
    std::string storyTitle, story;
    bool go = false;   // the focus is on Start
    std::string goText = "Start";
    bool goOff = false;   // it says what is waited for
};
bool PlayScreen(PlayDraw& out);
// v66 Blizzard: the open page is one of Blizzard's while a level is behind it: 1 the weapon stays up and shows every
// change, 2 the crosshair's page (it is shown in a box of its own). 0 otherwise.
int PreviewWeapon();
int PreviewMotion();
bool WeaponPanel();
bool WeaponInPage();                 // Blizzard's Settings and Before You Go show the weapon inside their page (front.hpp)
bool WeaponBox(float W, float H, float& x, float& y, float& w, float& h);
int BlizzardPage();
// "Try it": the seconds left before the settings come back; 0 when none is running.
float TryLeft();

// Game thread, once per frame (Present): close keys, deferred game commands, live display resets.
void OnFrame();
void SliderWheel(int steps);

// Raw pad buttons, before the mod's own filtering (XInput hook).
void FeedPad(WORD raw_buttons);
void FeedStick(SHORT left_y, SHORT left_x = 0);   // v91: the left stick up / down moves through a long page too
// v36: the keyboard as the game reads it (256 DIK bytes), before the mod hides anything.
void FeedKeys(const uint8_t* raw);

// v17 controller self-test (menu_tour): while it runs, the pad's state is the test's. True = `buttons` is set.
bool TestPad(WORD& buttons);
short TestStick();   // the Definitive check: the left stick held forward or back

// While true the game must not see Esc / Pause, or B / Start (our window is open, or the key that closed it isn't
// released yet). v36: also no pausing or resuming then (gameplay_qol's pause hooks).
bool SwallowKeys();
bool SwallowPad();

// Gameplay: ask the game to restart the current level (quick-restart key, "Restart level" row).
// Runs on the next OnFrame; false if no level is being played.
bool RequestRestartLevel();        // together with a partner the leader's game starts it again, and both follow
void RestartForPartner();          // v122: the partner chose it: as soon as no page of Settings is open here
// v11 co-op: start a level from the game's menus (desk command 0xE, param episode << 8 | level).
bool StartLevel(int episode, int level);
int CastNow();   // the Definitive edition: the hero who goes into the next level, as portraits::Who counts
void MenuSound(int id);   // v60: the game's own menu sounds: 0 click, 3 focus, 4 error
// v9: closes the game's pause menu (its own "Continue"), if it shows. False if it doesn't.
bool ContinueGame();

// Every text the window can show, for the tests (does it fit its box?). Steps through the settings' values
// and puts the settings back.
struct MenuText { enum Kind { Title, List, Label, Value, Help, Note, Small } kind; std::wstring text; };
std::vector<MenuText> AllTexts();
struct MenuPlace { std::wstring group, page; std::vector<std::wstring> rows; int shown = 0, buttons = 0; bool scrolls = false; std::vector<bool> headers; };   // v40: for the tests (v91: a page that scrolls holds any number; which rows are section headers)
std::vector<MenuPlace> Outline();
std::vector<MenuPlace> BlizzardOutline();

// v41: "Choose your levels": a row -> the chapter_levels setting, and choosing one.
int LevelSet(int row);
void UseLevels(int which);

// The game's own UI sounds: 0 click, 3 focus, 4 error.
void UiSound(int id);

// The Definitive edition: the level of 2002 being played (1-10, else 0), and a co-op partner's level started here too.
int OldPlaying();
bool StartShared(int episode, int level, int extra);
// v125 Blizzard: a co-op partner's level (hard: the number of one of the mod's own chapters in the sixth place).
bool StartSharedBlizzard(int episode, int level, int hard);
} // namespace scit::menu
