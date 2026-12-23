#pragma once
// "Mod Options" in the game's own menus, as data.
//
// The game opens <cwd>\bin_win32\<path> from disk before looking in its paks, so the mod writes edited
// copies of ui/interface.cui (menu layouts) and ui/main.ctx (15-language string table) there at startup,
// generated from the ORIGINAL files inside data_win32.pak. Nothing in the paks is changed; deleting the
// two loose files (uninstalling does) restores the original menus.
#include "core/config.hpp"
#include <cstdint>
#include <string>

namespace scit::menu {

// Command ids. CDesktop::OnCommand only handles 0..0x12 and ignores anything else, so these buttons
// do nothing without the mod.
constexpr int kCmdModOptionsMain  = 0x40;
constexpr int kCmdModOptionsPause = 0x41;
constexpr int kCmdCoopMain        = 0x46;   // the Definitive edition: Co-op in the main menu
constexpr int kCmdGoOn = 0x47, kCmdExtras = 0x48, kCmdExtrasBack = 0x49, kCmdAddGames = 0x4A;   // Continue, Extras (Leaderboards, Help and Credits have a page of their own there), and what is in it
constexpr int kCmdBlizzard        = 0x42;   // v54: the shooter mode's button in the main menu
constexpr int kCmdBack            = 0x12;   // the game's own Options "Confirm" / back command
// String id 11 is empty in every language of the game; it would name a sixth chapter, so it says "Hard".
constexpr uint32_t kRandomNameId  = 11;

// The native settings window: one more .cui template ("ModOptions") after the game's 0..20.
// v12: two views in one template. The hub: up to kHubRows category buttons (the chapter select's look) that
// send kCmdHub + i. A page: kNativeRows rows of a label and a left/right value button that sends
// kCmdRow + 2i (left) / +1 (right). Both: a framed list, a help text above OK, a hint line and Back.
constexpr int kNativeTemplate = 21;
constexpr int kNativeRows     = 8;
constexpr int kHubRows        = 8;   // v13: + Co-op
constexpr int kSetRows        = 7;   // v41: "Choose your levels", before New Game, in New Game's geometry
constexpr int kLevelSets      = core::kDefinitive ? 7 : 4;   // how many sets there are; the places are for the chapters too (the calendar has seven)
// v41: a page's buttons stand in a box of their own below the settings. v48: two places for it. v74: up to 4 buttons below 3 settings
// (the first page, Play, Play Blizzard), up to 2 below 5. Buttons are numbered through: 0-3, 4-6, 7-8.
constexpr int kButtonSets     = 3;
constexpr int kButtonAfter[kButtonSets] = { 3, 4, 5 };   // settings above it (4: Play, since it has the View row)
constexpr int kButtonMost[kButtonSets]  = { 4, 3, 2 };
constexpr int kButtonFirst[kButtonSets] = { 0, 4, 7 };
constexpr int kButtons        = 9;
constexpr int kCmdRow         = 0x50;
constexpr int kCmdHub         = 0x70;
constexpr int kCmdPage        = 0x80;   // v36: the arrows beside a page's title: previous, +1 next
constexpr int kCmdButton      = 0x88;   // v41: + button
// The Definitive edition's New Game, Levels and Play screens (definitive_play.inc): buttons without a text, in template units; the overlay
// draws the banners over them. Play has the hero in one large square, his versions below it, and beside them the four settings (the page's rows 4
// to 7, as the lobby's are) with a box for what the one looked at does; Start beside Back.
constexpr int kCards = 4, kChapterRows = 6, kLevelCards = 4, kPlayRow = 4, kPlayRows = 4;
// Characters (v98): the five heroes on cards of their own, its three settings at rows 5 to 7 below them.
constexpr int kCast = 5, kCastRow = 5, kCastRows = 3;
constexpr int kCmdCard = 0xA0, kCmdChapterRow = 0xA8, kCmdLevel = 0xB0, kCmdCast = 0xB4, kCmdPick = 0xBA, kCmdGo = 0xBF;   // Pick: two each, back and on
struct UnitBox { float x, y, w, h; };
constexpr UnitBox CardBox(int i) { return { 84.f, 138.f + 92.f * float(i), 856.f, 82.f }; }
constexpr UnitBox CastBox(int i) { return { 84.f + 173.f * float(i), 138.f, 164.f, 206.f }; }
constexpr UnitBox ChapterBox(int i) { return { 84.f, 140.f + 60.f * float(i), 266.f, 52.f }; }
constexpr UnitBox LevelBox(int i) { return { 366.f, 140.f + 90.f * float(i), 574.f, 82.f }; }
constexpr int kPicks = 2;   // Play: 0 the hero, 1 his version
constexpr UnitBox PickBox(int i) { return i ? UnitBox{ 84.f, 456.f, 300.f, 42.f } : UnitBox{ 84.f, 138.f, 300.f, 306.f }; }
constexpr float VersionEdge(int count, int i) { return i <= 0 ? 0.f : i >= count ? 1.f : count == 3 ? (i == 1 ? 0.40f : 0.60f) : 0.52f; }   // where version i begins, as a part of the box (the last word is the long one)
constexpr UnitBox OptBox(int i) { return { 400.f, 138.f + 54.f * float(i), 540.f, 46.f }; }
constexpr float kOptValue = 640.f;   // where a setting's value begins
constexpr UnitBox kStoryBox = { 400.f, 360.f, 540.f, 138.f };
constexpr UnitBox SeatBox(int i) { return { 84.f + 433.f * float(i), 138.f, 423.f, 164.f }; }   // Co-op: two players
constexpr UnitBox kGoBox = { 648.f, 560.f, 292.f, 56.f };
// Text boxes (the tests check that every text fits them).
constexpr uint16_t kLabelW = 378, kValueW = 430, kHelpW = 816, kHelpY = 512, kNoteW = 290, kListW = 640;
constexpr uint16_t kLevelInfoW = 302;   // v31: the small line under a level button


struct MenuFilesResult {
    bool ok = false;
    bool native_window = false;
    bool chapters = false;       // v41: the chapter select's Classic Mode box has a name, the level select its lines
    uint32_t string_id = 0;
    uint32_t mode_string_id = 0; // v54: "Blizzard"
    bool mode_button = false;    // ... and its button is in the main menu
    std::string note;
};

// Pure data transform (unit-tested): original ctx + cui in, edited copies out.
// edition (v64, core::ModConfig): 1 has no Blizzard button in the main menu. 6: the platform mod alone, with Continue and Co-op (front.inc); 7: Blizzard alone, the same without Co-op.
MenuFilesResult BuildMenuFiles(const std::string& ctx_in, const std::string& cui_in, std::string& ctx_out, std::string& cui_out, int edition = 0);

// Reads one file out of a PKBE archive without loading the whole archive.
bool PakReadFile(const std::wstring& pak, const std::string& name, std::string& out);

// Startup: (re)writes bin_win32\ui\interface.cui + main.ctx under game_dir when they differ from what
// the current pak + this mod version would produce. Returns true if the loose files are in place.
MenuFilesResult EnsureMenuFiles(const std::wstring& game_dir, int edition = 0);

} // namespace scit::menu
