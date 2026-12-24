#include "core/weapon_view.hpp"
#include "shooter/sfx.hpp"
// The mod's settings as a real game window.
//
// menu_files.cpp appends a "ModOptions" template (index 21) to the game's interface.cui, built from the
// game's own widgets: frames, the chapter select's buttons (the hub), rows of label + left/right value
// button (a page), the Help screen's text (the help under the list), a note line and Back. This file builds
// a window from that template exactly the way the game's desktop init builds its own (0x42C590 /
// COptionsWindow ctor 0x4491E0), adds it to the desktop, and fills the texts at runtime with
// CWindowElement::SetText.
//
// Every menu command goes through XMas::CDesktop::OnCommand (0x42DB40, vtable slot rva 0x290374,
// thiscall(u8, int cmd, int param) ret 0Ch), which only knows 0..0x12. The hook takes our ids: 0x40 / 0x41
// open the window, 0x70.. are the hub's groups, 0x50.. a page's rows, 0x12 (Back) goes back to the hub or
// closes. While it is open the game's own menu windows are disabled the way the game does it for Options.
//
// v12: the window opens on the hub (Categories()); a group opens its page, LB / RB step through the pages,
// and the help text follows the focus (window +0x70). Values apply live (the mod reads its config every
// frame; screen mode / vsync changes go through the game's own lost-device recovery), saved on close.
#include "input/key_hold.hpp"
#include "menu/native_menu.hpp"
#include "gameplay/camera_control.hpp"
#include "night/night.hpp"
#include "shooter/duo_math.hpp"
#include "shooter/shooter.hpp"
#include "menu/menu_files.hpp"
#include "menu/focus_grid.hpp"
#include "menu/menu_tour.hpp"
#include "core/plugin_main.hpp"
#include "core/play_styles.hpp"
#include "core/choices.hpp"
#include "core/score_guard.hpp"
#include "core/leaderboard_guard.hpp"
#include "gameplay/pit_rescue.hpp"
#include "anim/santa_skin.hpp"
#include "menu/front.hpp"
#include "menu/definitive_flow.hpp"
#include "performance/hitches.hpp"
#include "rendering/portraits.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/travel.hpp"
#include "game/game_api.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "audio/audio_config.hpp"
#include "audio/music_player.hpp"
#include "core/version_text.hpp"

#include <Xinput.h>

#include <algorithm>
#include <set>
#include <tuple>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <cstring>
#include <functional>
#include "gameplay/mode_math.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/bells.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/herd.hpp"
#include "gameplay/moving.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/creature_brain.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/looks.hpp"
#include "gameplay/lock_on.hpp"
#include "gameplay/random_chapter.hpp"
#include "random/hard_version.hpp"
#include "rendering/banners.hpp"
#include "audio/old_sounds.hpp"
#include "gameplay/collectibles.hpp"
#include "menu/level_stories.hpp"
#include "menu/title_case.hpp"

#include "core/instance.hpp"
#include "core/presets.hpp"
#include <string>
#include <vector>

namespace scit::menu {
namespace {

using diagnostics::LogLevel;

// ---- game functions (rva) ---------------------------------------------------------------------------
constexpr uint32_t kRvaNew          = 0x1E06D0;  // cdecl operator new(size)
constexpr uint32_t kRvaWindowCtor   = 0x7DEC0;   // thiscall CWindow::CWindow(const short rect[4], int flags) ret 8
constexpr uint32_t kRvaFactoryCtor  = 0x7F470;   // thiscall factory(desk) ret 4, at window+0x40
constexpr uint32_t kRvaNameTable    = 0x7FF60;   // thiscall names(int count, const char** names) ret 8, at window+0x50
constexpr uint32_t kRvaLoadTemplate = 0x82AD0;   // thiscall uiMgr->Load(int tmpl, factory*, window*, int layer) ret 10h
constexpr uint32_t kRvaFocusInit    = 0x80FB0;   // thiscall names->(int) ret 4
constexpr uint32_t kRvaFocusFirst   = 0x81240;   // thiscall names->(u16 out[2]) -> out, ret 4
constexpr uint32_t kRvaAddChild     = 0x7D6A0;   // thiscall desk->AddChild(window) ret 4
constexpr uint32_t kRvaSetVisible   = 0x7DA00;   // thiscall window->SetVisible(bool) ret 4
constexpr uint32_t kRvaSetEnabled   = 0x7DC00;   // thiscall window->SetEnabled(bool, bool recursive) ret 8
constexpr uint32_t kRvaElemText     = 0x80810;   // thiscall names->SetText(int idx, const std::wstring*) ret 8
constexpr uint32_t kRvaElemVisible  = 0x80D30;   // thiscall names->SetVisible(int idx, bool) ret 8
constexpr uint32_t kRvaElemEnabled  = 0x80D80;   // thiscall names->SetEnabled(int idx, bool) ret 8
constexpr uint32_t kRvaElem         = 0x80E50;   // thiscall names->Get(int idx) ret 4
constexpr uint32_t kRvaBaseVtbl     = 0x28E768;  // XMas::CBaseWindow
constexpr uint32_t kRvaFactoryVtbl  = 0x28E738;
constexpr uint32_t kRvaNewGameVtbl  = 0x292764;  // the chapter select's window (ctor 0x448CA0)
constexpr uint32_t kRvaButtonVtbl   = 0x2950A0;  // text button with arrows: +0x108 command, +0x164 arrow mode
constexpr uint32_t kRvaButtonArrows = 0x560D0;   // thiscall(a, rect*, rect*, bool) ret 0x10, slot 19: draws the arrows, only when highlighted
constexpr uint32_t kRvaNewGameLocks = 0x48FA0;   // thiscall: the chapters' locks from the savegame
constexpr uint32_t kRvaGetTexts     = 0x6E710;   // thiscall desk->(table id) ret 4: the text table (+0x38 count, +0x60 std::wstring[])
constexpr uint32_t kRvaTitleCalls[] = { 0x3BCD3, 0x3DC8F };   // SetText(0, chapter name): pause menu, level completed
constexpr uint32_t kRvaStartCalls[] = { 0x2D615, 0x2DE29 };   // v40: GetText(5, episode): the name over a chapter's first level
constexpr uint32_t kRvaGetText      = 0x2ACE0;   // thiscall desk->GetText(int base, int plus) ret 8, const std::wstring*
constexpr uint32_t kRvaCaption      = 0x2DAF0;   // thiscall desk->ShowCaption(const std::wstring*) ret 4, xmm2 s in all, xmm3 s before
constexpr uint8_t  kCaptionSig[10]  = { 0x55, 0x8B, 0xEC, 0x56, 0x8B, 0xB1, 0xF0, 0x02, 0x00, 0x00 };
constexpr uint32_t kDeskCaption     = 0x2F0;     // its window: flags +4 (bit 0 hidden), +0x74 s before, +0x70 s shown
constexpr uint32_t kRvaNumberCall   = 0x3BD65;                // SetText(1, "Level N"): pause menu
constexpr uint32_t kRvaNewGameCmd   = 0x49100;   // thiscall(a, cmd, param) ret 0xC, slot 1 of its vtable: a chapter (0xC) opens the
                                                 // level window at +0x78, a level there (0xE) goes to the desk as episode << 8 | level
constexpr int      kPickTitle = 2, kPickLevel0 = 3, kPickLock0 = 7;   // the level window's names
// The chapter window's names: title, Cancel, Classic Mode, five chapters, five locks; 13 is ours (AddButtonToFocusOrder).
constexpr int      kNewGameTitle = 0, kNewGameBack = 1, kNewGameClassic = 2, kNewGameChapter0 = 3, kNewGameLock0 = 8, kNewGameClassicBox = 13;
constexpr int      kPickInfo0       = 11;        // v31: "LevelInfo0".. in the level window
constexpr uint32_t kDeskNewGame     = 0x2D0;     // the chapter window, made once
constexpr uint32_t kDeskSubmenu     = 0x2E4;     // which of the main menu's windows is open: 1 the chapters, 6 none
constexpr uint32_t kStrNewGame = 4, kStrChapter1 = 6, kStrClassicMode = 18, kStrConfirm = 0x35, kStrCancel = 0x36;
constexpr uint32_t kRvaOptionsSize  = 0x28E37C;  // short w, h of the Options window (1024 x 700)
constexpr uint8_t  kDeskCmdSig[10]  = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x53, 0x8B, 0xD9, 0x56 };
constexpr uint8_t  kPrologue[3]     = { 0x55, 0x8B, 0xEC };

constexpr int kCmdContinue = 6;     // pause menu "Continue"
constexpr int kCmdNewGame = 0, kCmdChapter = 0xC, kCmdClassic = 0xD;
constexpr int kCmdPlayLevel = 0xE;  // level select: param = episode << 8 | level

// Element indexes = positions in our name table (unique names, so the game's lookup is exact).
// v12.1: a frame per row count (FrameHub<n>, FramePage<n>), so the frame fits its rows.
constexpr int kTitle = 0, kTitleSets = 1, kLabel0 = 2, kValue0 = kLabel0 + kNativeRows, kHub0 = kValue0 + kNativeRows,
              kSet0 = kHub0 + kHubRows, kBtn0 = kSet0 + kSetRows, kFrameHub1 = kBtn0 + kButtons,
              kFramePage1 = kFrameHub1 + kHubRows, kFrameBtn0 = kFramePage1 + kNativeRows, kFrameSets = kFrameBtn0 + kButtons,
              kHelp = kFrameSets + 1, kNote = kHelp + 1, kBack = kNote + 1, kPages = kBack + 1, kStage0 = kPages + 1, kFrameStages = kStage0 + 4, kFrameChapters = kFrameStages + 1, kFrameCampaign = kFrameChapters + 1, kFrameSix = kFrameCampaign + 1,
              kCard0 = kFrameSix + 1, kChap0 = kCard0 + kCards, kLvl0 = kChap0 + kChapterRows, kFramePlay = kLvl0 + kLevelCards, kCast0 = kFramePlay + 1, kFrameCast = kCast0 + kCast, kPick0 = kFrameCast + 1, kOpt0 = kPick0 + kPicks, kGo = kOpt0 + kPlayRows,   // the Definitive edition's
              kElems = core::kDefinitive ? kGo + 1 : kCard0;
const char** ElemNames() {
    static std::vector<std::string> s;
    static const char* p[kElems] = {};
    if (s.empty()) {
        s.resize(kElems);
        s[kTitle] = "Title";
        s[kTitleSets] = "TitleSets";
        for (int i = 0; i < kNativeRows; ++i) {
            s[size_t(kLabel0 + i)] = "Label" + std::to_string(i);
            s[size_t(kValue0 + i)] = "Value" + std::to_string(i);
            s[size_t(kFramePage1 + i)] = "FramePage" + std::to_string(i + 1);
        }
        for (int i = 0; i < kHubRows; ++i) {
            s[size_t(kHub0 + i)] = "Hub" + std::to_string(i);
            s[size_t(kFrameHub1 + i)] = "FrameHub" + std::to_string(i + 1);
        }
        for (int i = 0; i < kSetRows; ++i) s[size_t(kSet0 + i)] = "Set" + std::to_string(i);
        for (int b = 0; b < kButtonSets; ++b)
            for (int k = 0; k < kButtonMost[b]; ++k) {
                s[size_t(kBtn0 + kButtonFirst[b] + k)] = "Btn" + std::to_string(kButtonFirst[b] + k);
                s[size_t(kFrameBtn0 + kButtonFirst[b] + k)] = "FrameBtn" + std::to_string(b) + std::to_string(k + 1);
            }
        s[kFrameSets] = "FrameSets";
        s[kHelp] = "Help";
        s[kNote] = "Note";
        s[kBack] = "Back";
        s[kPages] = "Pages";
        s[kFrameStages]="FrameStages";
        s[kFrameChapters]="FrameChapters";
        s[kFrameCampaign]="FrameCampaign";
        s[kFrameSix]="FrameSix";
        for(int i=0;i<4;++i) s[kStage0+i]="Stage"+std::to_string(i);
        if (core::kDefinitive) {
            for (int i = 0; i < kCards; ++i) s[size_t(kCard0 + i)] = "Card" + std::to_string(i);
            for (int i = 0; i < kChapterRows; ++i) s[size_t(kChap0 + i)] = "Chap" + std::to_string(i);
            for (int i = 0; i < kLevelCards; ++i) s[size_t(kLvl0 + i)] = "Lvl" + std::to_string(i);
            s[size_t(kFramePlay)] = "FramePlay";
            for (int i = 0; i < kCast; ++i) s[size_t(kCast0 + i)] = "Cast" + std::to_string(i);
            s[size_t(kFrameCast)] = "FrameCast";
            for (int i = 0; i < kPicks; ++i) s[size_t(kPick0 + i)] = "Pick" + std::to_string(i);
            for (int i = 0; i < kPlayRows; ++i) s[size_t(kOpt0 + i)] = "Opt" + std::to_string(i);
            s[size_t(kGo)] = "Go";
        }
        for (int i = 0; i < kElems; ++i) p[i] = s[size_t(i)].c_str();
    }
    return p;
}

static_assert(sizeof(std::wstring) == 24, "SetText expects the MSVC x86 std::wstring layout");

using PFN_DeskCmd = bool(__fastcall*)(void* desk, void* edx, int a, int cmd, int param);
PFN_DeskCmd g_realCmd = nullptr;

bool     g_available = false, g_nativeWindow = false, g_tried = false, g_open = false, g_fromPause = false;
uint8_t* g_win = nullptr;
int      g_page = 0;
int      rehearsalPage = -1;                           // v107: the page a weapon is being heard on (shooter::Rehearse)
int previewWeapon=1, previewMotion=0;
int previewAction=0,previewAngle=0;
int      g_playChapter = 0, g_playLevel = 0;   // v68: the level Play Blizzard starts (from 0)
int      g_playSet = 0;                        // v69: and of which levels (the chapter_levels setting)
bool     g_tryAsk = false;                     // v66: "Try it" was pressed
int      g_tryStage = 0, g_tryCat = 0, g_tryPage = 0, g_tryRow = 0;   // 1 playing, 2 the pause menu was asked for
double   g_tryUntil = 0.0;
enum class View { Hub, Page, Sets, Slots, SlotAct, Campaign, Chapter, Stage, Levels, Games };   // v74: the player's own styles, and what to do with one
View     g_view = View::Hub;          // v12: the list under All settings or one page; v41: "Choose your levels"
// Categories(): the list under All settings (v74: five groups, and Blizzard's where it is installed), then the first page, Blizzard's
// start and the platform game's Play screen.
constexpr int kSantaGroup = 0, kCreaturesGroup = 1, kRulesGroup = 2, kScreenGroup = 3, kCoopGroup = 4, kBlizzardGroup = 5, kAllGroups = 6,
              kMainGroup = 6, kPlayGroup = 7, kNewGameGroup = 8;
bool     g_coopFromFirst = false;     // Co-op was opened by the first page's button, not from the list
int      g_slot = 0;                  // v74: the saved style being looked at
int      g_listFrom = 0, g_hubFrom = 0;   // the page a list was opened from: back goes there
int      g_cat = kMainGroup;                   // v12: the category the page belongs to
int      g_helpFor = -2;              // v12: the element the help text was last written for
std::vector<int> g_order;             // v17: the buttons on screen, top to bottom = the focus grid's rows
int      g_lastFocus = -1;            // v17: the button last focused or under the mouse
bool     g_usingPad = false, g_notePad = false;   // v17: what the hints are for, and what they show now
bool     g_fromSets = false;          // v41: the chapters came after the choice of levels: Cancel goes back to it
void PlayMenuSound(int which);
// v80: a Blizzard key is being chosen (Blizzard > Keys): the next key or mouse button pressed is it.
int      g_bindAction = -1, g_bindNoteFor = -1;
bool     g_bindArmed = false;     // every key was up once since the row was pressed
double   g_bindDone = -10.0;      // the press that chose it must not press the row again
std::wstring g_bindNote;
double   g_openedAt = 0;
std::atomic<WORD> g_pad{ 0 };
std::atomic<bool> g_keyUp{ false }, g_keyDown{ false };   // v91
std::atomic<SHORT> g_stickY{ 0 }, g_stickX{ 0 };
std::atomic<bool> g_keyLeft{ false }, g_keyRight{ false };
input::KeyHold g_holdKeys, g_holdPad;       // the key / button that closed the window isn't released yet
bool     g_displayDirty = false;
double   g_displayChangedAt = 0;
double displayUntil=0;
core::ModConfig oldDisplay;
void UndoDisplay(){
    if(!displayUntil)return;
    auto& c=core::PluginMain::Instance().UserConfig();
    c.window_mode=oldDisplay.window_mode; c.width=oldDisplay.width; c.height=oldDisplay.height;
    c.monitor_index=oldDisplay.monitor_index; c.vsync=oldDisplay.vsync;
    displayUntil=0;g_displayDirty=true;
}
// Deferred level restart: 1 = resume from pause first, 2 = waiting for the pause menu to go, 3 = start.
int      g_restartStage = 0;
double   g_restartAt = 0;

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

template <class F> F Fn(uint32_t rva) { return reinterpret_cast<F>(game::Rva(rva)); }
void* Names() { return g_win + 0x50; }
core::ModConfig& Cfg() { return core::PluginMain::Instance().UserConfig(); }   // v66: never a mode's working copy

void Log(const char* fmt, const char* a = "", const char* b = "") {
    diagnostics::Logger::Instance().Log(LogLevel::Info, "menu", fmt, a, b);
}

// ---- settings model ---------------------------------------------------------------------------------
struct Row {
    std::wstring label;
    std::function<std::wstring()> value;
    std::function<void(int dir)> step;      // dir -1 / +1
    std::function<bool()> visible;          // empty = always
    bool display = false;                   // needs the device reset (applied shortly after the last change)
    bool action = false;                    // runs something; the window closes
    bool button = false;                    // v41: pressed, not set: a button in the box below the settings
    std::function<std::wstring()> dynLabel; // v11: a label that changes (a friend's name)
    std::function<std::wstring()> help;     // v12: the help text while the row has the focus
    std::function<void()> open;             // v40: opens another page; the window stays
    std::function<float()> readRail;
    std::function<void(float)> writeRail;
    std::function<std::wstring()> full;     // v97: a slider's whole name and value, for a list that scrolls (the overlay writes it)
    float* sliderValue=nullptr;
    core::weapon_view::Range range{};
    float resetValue=0;
    // v91: on a page that scrolls (Page::scrolls) a row of two to four short choices is drawn as a switch or as choice
    // pills over its value button, and a header names the section below it (no value, the focus passes it by).
    bool header = false;
    std::vector<std::wstring> names;        // the choices (Toggle: Off, On); a click on a pill steps to it
    std::function<int()> pick;              // which is set now (-1: none of them)
    const wchar_t* section = nullptr;       // v91: in a Combined list, the header it stands under
    bool live = false;                      // v91: it came from a live page (its text changes as it is shown)
};
struct Page { const wchar_t* name; std::vector<Row> rows; bool live = false; int group=-1; bool scrolls = false; };
std::wstring LabelOf(const Row& r) { return r.dynLabel ? r.dynLabel() : r.label; }
Row Header(const wchar_t* text) { Row r{ text, [] { return std::wstring(); }, [](int) {} }; r.header = true; return r; }

std::string Utf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(std::max(0, n)), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
std::string Narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += c < 128 ? char(c) : '?'; return s; }
std::wstring OnOff(bool b) { return b ? L"On" : L"Off"; }
int Wrap(int i, int n) { return ((i % n) + n) % n; }
std::wstring Fmt(const wchar_t* fmt, double v) { wchar_t b[48]; swprintf_s(b, fmt, v); return b; }

Row Toggle(const wchar_t* label, bool& v) {
    Row r{ label, [&v] { return OnOff(v); }, [&v](int) { v = !v; } };
    r.names = { L"Off", L"On" };
    r.pick = [&v] { return v ? 1 : 0; };
    return r;
}

// Cycles through choices; `cur` returns the current index or -1 (shown as `custom`, the first step picks 0).
Row Choice(const wchar_t* label, std::vector<std::wstring> names, std::function<int()> cur, std::function<void(int)> set,
           const wchar_t* custom = L"Custom") {
    std::wstring customS = custom;
    Row r{ label,
           [=] { const int i = cur(); return i >= 0 && i < int(names.size()) ? names[size_t(i)] : customS; },
           [=](int dir) { const int i = cur(); set(i < 0 ? 0 : Wrap(i + dir, int(names.size()))); } };
    r.names = names;
    r.pick = cur;
    return r;
}

// A number stepped within [lo, hi] (stops at the ends, like the game's own sliders).
Row Number(const wchar_t* label, float& v, float lo, float hi, float step, const wchar_t* fmt, float shown = 1.f) {
    Row number{ label,
             [=, &v] { return Fmt(fmt, double(v * shown)); },
             [=, &v](int dir) { v = std::clamp(std::round((v + dir * step) / step) * step, lo, hi); } };
    if(!Cfg().fpsShell){
        number.sliderValue=&v;number.range={lo,hi,step};number.resetValue=1.f;
        if(&v==&Cfg().left_stick_deadzone)number.resetValue=core::ModConfig{}.left_stick_deadzone;
        if(&v==&Cfg().right_stick_deadzone)number.resetValue=core::ModConfig{}.right_stick_deadzone;
        number.full=[label,get=number.value]{const auto v=get();return std::wstring(label)+L"  "+(v==L"Original"?L"1.00x":v);};
        number.value=[label,get=number.value]{   // the game's own text holds about 15 letters
            std::wstring n=label;
            if(n==L"Move deadzone")n=L"Move zone";
            if(n==L"Camera deadzone")n=L"Cam zone";
            if(n==L"Camera stick speed")n=L"Stick";
            if(n==L"Mouse speed")n=L"Mouse";
            if(n==L"Field of view")n=L"FOV";
            if(n==L"Ambience")n=L"Ambient";
            if(n==L"Air control")n=L"Air";
            if(n==L"Creature speed")n=L"Enemies";
            auto value=get();
            return n+L" "+(value==L"Original"?L"1.00x":value);
        };
    }
    return number;
}

template <class T> int IndexOf(const std::vector<T>& list, const T& v) {
    for (size_t i = 0; i < list.size(); ++i) if (list[i] == v) return int(i);
    return -1;
}

// ---- presets and the player's own mix (core/presets.hpp) ---------------------------------------------------
core::styles::Chooser g_presets;
bool g_mineRead = false;
std::wstring MinePath() { return core::PluginMain::Instance().GetBaseDirectory() + L"\\scit-my-settings.toml"; }
// v74: the player's own styles, a file each next to the settings (scit-style-1.toml ...).
core::styles::Shelf g_shelf;
std::wstring SlotPath(int i) { return core::PluginMain::Instance().GetBaseDirectory() + L"\\scit-style-" + std::to_wstring(i + 1) + L".toml"; }
void ShelfBegin() {
    static bool read = false;
    g_presets.shelf = &g_shelf;
    if (read) return;
    read = true;
    for (int i = 0; i < core::styles::kSlots; ++i) {
        if (GetFileAttributesW(SlotPath(i).c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        const auto res = core::LoadConfigFile(SlotPath(i));
        if (res.had_parse_errors) continue;
        g_shelf.slot[i] = res.config;
        g_shelf.has[i] = true;
    }
}
void SaveSlot(int i) {
    if (i < 0 || i >= core::styles::kSlots) return;
    g_shelf.slot[i] = Cfg();
    g_shelf.has[i] = true;
    if (core::instance::Index() == 0) core::SaveConfigFileAtomic(SlotPath(i), Cfg());
}
void ClearSlot(int i) {
    if (i < 0 || i >= core::styles::kSlots) return;
    g_shelf.has[i] = false;
    if (core::instance::Index() == 0) DeleteFileW(SlotPath(i).c_str());
}
// The Style row, the same on the Play screen and on the first page: left and right walk through the built-in styles and the saved ones.
void PresetsBegin() {
    if (core::kDefinitive) return;
    core::ModConfig file;
    bool ok = false;
    if (!g_mineRead) {
        g_mineRead = true;
        if (GetFileAttributesW(MinePath().c_str()) != INVALID_FILE_ATTRIBUTES) {
            const auto res = core::LoadConfigFile(MinePath());
            ok = !res.had_parse_errors;
            file = res.config;
        }
    }
    ShelfBegin();
    g_presets.Begin(Cfg(), ok ? &file : nullptr);
}
void PresetsEnd() {
    if (core::kDefinitive) return;
    g_presets.Keep(Cfg());
    static std::string written;
    if (!g_presets.has || core::instance::Index() != 0) return;
    const std::string now = core::SerializeConfigToml(g_presets.mine);
    if (now != written && core::SaveConfigFileAtomic(MinePath(), g_presets.mine)) written = now;
}
// The feature groups' master switches follow their settings, so the menu has no "enable" rows.
using core::presets::NormalizeMasters;

std::wstring Percent(float v) { return Fmt(L"%.0f%%", double((v < 0.f ? 1.f : v) * 100.f)); }
bool GameCommand(int,int);
bool originalOpen=false;
float originalMix[5]{};
void ReadOriginalMix(){
    auto& mixer=audio::AudioMixer::Instance();
    auto& c=Cfg();
    int i=0;
    bool changed=false;
    for(float* setting:{&c.interface_volume,&c.fx_volume,&c.ambient_volume,&c.music_volume,&c.voices_volume}){
        const float raw=mixer.GameVolume(i);
        if(originalOpen && mixer.GroupCaptured(i) && raw!=originalMix[i]){
            *setting=std::sqrt(std::clamp(raw,0.f,1.f));
            changed=true;
        }
        originalMix[i++]=raw;
    }
    if(changed){
        core::PluginMain::Instance().SyncBlizzard();
        mixer.Apply(c);
    }
}
std::vector<Page> FpsPages(std::vector<Page>& old,core::ModConfig& c){
    std::vector<Page> pages;
    pages.reserve(32);
    auto add=[&](int group,const wchar_t* title)->Page&{
        pages.push_back({title,{},false,group});
        return pages.back();
    };
    auto copy=[&](Page& dest,const wchar_t* source,std::initializer_list<const wchar_t*> labels={}){
        for(auto& page:old) if(!wcscmp(source,page.name)){
            if(!labels.size()) dest.rows=page.rows;
            for(auto key:labels) for(auto& r:page.rows) if(r.label==key){dest.rows.push_back(r);break;}
            return;
        }
    };
    auto rail=[&c](const wchar_t* name,float& value,float lo,float hi,float step,float initial,float multiplier=1.f,const wchar_t* fmt=L"%.2f"){
        Row r=Number(name,value,lo,hi,step,fmt,multiplier);
        if(c.fpsShell)r.value=[name,read=r.value]{return std::wstring(name)+L" "+read();};
        r.sliderValue=&value;r.range={lo,hi,step};r.resetValue=initial;
        r.help=[] {return std::wstring(L"Drag or scroll to adjust. Double click to reset. Use left and right for small steps.");};
        return r;
    };
    auto percent=[&](const wchar_t* name,float& v,float normal){
        return rail(name,v,0,1,.01f,normal,100,L"%.0f%%");
    };
    auto action=[](const wchar_t* name,std::function<void()> go){
        Row r{name,[]{return std::wstring(L"Open");},[go](int){go();}};
        r.action=true;return r;
    };
    if(c.fpsShell){
    auto& general=add(0,L"General");
    general.rows.push_back(Choice(L"Startup menu",{L"Blizzard",L"Combined"},[&c]{return int(c.combinedMenu);},[&c](int i){c.combinedMenu=i!=0;}));
    general.rows.push_back(action(L"Original options",[]{ReadOriginalMix();originalOpen=GameCommand(g_fromPause?7:1,0);}));
    auto reset=[](const wchar_t* label,std::function<void()> apply){
        static const wchar_t* armed=nullptr;
        static double until=0;
        auto ready=[label]{return armed==label && Now()<until;};
        Row r{label,[ready]{return std::wstring(ready()?L"Confirm":L"Reset");},
            [ready,label,apply](int){
                if(ready()){armed=nullptr;apply();}
                else {armed=label;until=Now()+4.;}
            }};
        r.help=[]{return std::wstring(L"Press twice within four seconds to restore defaults.");};
        return r;
    };
    general.rows.push_back(reset(L"Reset Blizzard",[&c]{
        core::ModConfig defaults;core::CopyBlizzard(c,defaults);
        c.mouse_sensitivity=c.right_stick_sensitivity=1;c.left_stick_deadzone=c.right_stick_deadzone=.15f;
        c.invert_camera_x=c.invert_camera_y=false;
        c.rumble_scale=1;c.quick_restart_enabled=c.practice_mode=c.present_tracker=false;
        core::PluginMain::Instance().SaveConfig();
    }));
    general.rows.push_back(reset(L"Reset shared",[&c]{
        auto defaults=core::ModConfig{};
        defaults.combinedMenu=c.combinedMenu;
        defaults.unifiedAudio=true;
        defaults.window_mode=c.window_mode; defaults.width=c.width; defaults.height=c.height;
        defaults.monitor_index=c.monitor_index;defaults.vsync=c.vsync;
        core::CopyControls(defaults,c);   // (they are in "Reset Blizzard")
        core::CopyShared(c,defaults);
        audio::AudioMixer::Instance().Apply(c);
        core::PluginMain::Instance().SaveConfig();
        display::DisplayManager::Instance().RequestLiveReset();
    }));
    auto& combat=add(1,L"Combat");
    copy(combat,L"Blizzard",{L"Creatures",L"Creatures fight",L"Original levels",L"Balance",L"Reloads"});   // v113: the second and third
    copy(combat,L"Blizzard creatures",{L"Creatures return",L"Extra creatures"});
    auto& move=add(1,L"Movement");
    copy(move,L"FPS moves");
    copy(move,L"Blizzard",{L"Bunny hop"});
    copy(move,L"Key settings",{L"Finder points to"});
    auto& aim=add(2,L"Aim");
    aim.rows={rail(L"Mouse speed",c.mouse_sensitivity,.1f,5,.05f,1),rail(L"Stick speed",c.right_stick_sensitivity,.25f,3,.05f,1),
        rail(L"Move deadzone",c.left_stick_deadzone,0,.4f,.01f,.15f,100,L"%.0f%%"),rail(L"Aim deadzone",c.right_stick_deadzone,0,.4f,.01f,.15f,100,L"%.0f%%"),
        Toggle(L"Invert X",c.invert_camera_x),Toggle(L"Invert Y",c.invert_camera_y)};
    copy(aim,L"Blizzard",{L"Field of view"});
    auto& fov=aim.rows.back();
    fov.readRail=[&c]{return 114.59156f*std::atan(std::tan(c.blizzard_fov*.004363323f)*4/3);};
    fov.writeRail=[&c](float deg){c.blizzard_fov=229.18312f*std::atan(std::tan(deg*.008726646f)*.75f);};
    fov.value=[read=fov.readRail]{return Fmt(L"World FOV %.0f",read());};
    fov.step=[read=fov.readRail,write=fov.writeRail](int i){write(std::clamp(std::round(read())+i,70.f,110.f));};
    fov.range={70,110,1};fov.resetValue=90;
    for(auto key:{L"Keys",L"More keys",L"Weapon keys",L"Key settings"}){
        auto& keys=add(2,key);copy(keys,key);
        std::erase_if(keys.rows,[](const Row& r){return r.label==L"Finder points to";});
    }
    auto& gun=add(3,L"Appearance");
    copy(gun,L"Weapon view",{L"Weapon style",L"Gloves",L"Legs in a slide",L"Hand",L"Weapon",L"Dark rim"});
    for(auto& row:gun.rows){
        if(row.label==L"Weapon") row.label=L"Placement";
        else if(row.label==L"Things in the level") row.label=L"Walls & items";
        else if(row.label==L"Dark rim") row.label=L"Outline";
    }
    copy(gun,L"Blizzard",{L"Knife tricks"});
    Row light{L"Brightness",[&c]{return Fmt(L"Light %.0f%%",c.blizzard_gun_light);},[&c](int i){c.blizzard_gun_light=std::clamp(c.blizzard_gun_light+i,50,120);}};
    light.readRail=[&c]{return float(c.blizzard_gun_light);};light.writeRail=[&c](float x){c.blizzard_gun_light=int(x);};
    light.range={50,120,1};light.resetValue=80;gun.rows.push_back(light);
    auto sway=rail(L"Sway",c.swayAmount,0,1.5f,.05f,1,100,L"%.0f%%");
    if(c.fpsShell){
        if(!c.blizzard_bob)c.swayAmount=0;
        c.blizzard_bob=true;
    }
    gun.rows.push_back(sway);
    auto& pos=add(3,L"Position");copy(pos,L"Fine tune");
    copy(pos,L"Weapon view",{L"Position"});
    pos.rows.back().label=L"Preset";
    Row sampleGun=Choice(L"Preview weapon",{L"Knife",L"Pistol",L"SMG",L"Rifle",L"Shotgun",L"Icicle",L"Bauble",L"Star"},
        []{return previewWeapon;},[](int i){previewWeapon=i;});
    sampleGun.visible=[]{return !g_fromPause;};
    sampleGun.help=[]{return std::wstring(L"Change the example shown here and on Appearance. Choose Side or Centre to show it.");};
    pos.rows.push_back(std::move(sampleGun));
    copy(add(4,L"Visuals"),L"Visuals");
    copy(add(4,L"Scenery"),L"Scenery");   // v85
    auto& hud=add(4,L"Interface");
    hud.rows={rail(L"Scale",c.hudSize,.7f,1.4f,.05f,1,100,L"%.0f%%"),rail(L"Opacity",c.hudAlpha,.3f,1,.01f,1,100,L"%.0f%%"),
        rail(L"Bar",c.barTime,0,5,.1f,1.8f,1,L"%.1f s"),Toggle(L"Damage direction",c.damageArrows),Toggle(L"Hit markers",c.hitMarkers)};
    if(c.fpsShell)copy(hud,L"On-screen info",{L"Presents left",L"Level timer"});   // v126
    copy(hud,L"On-screen info",{L"FPS counter",L"Frame time graph",L"Mod info position"});
    auto& cross=add(4,L"Crosshair");
    copy(cross,L"Crosshair",{L"Style",L"Movement",L"Colour",L"Outline"});
    cross.rows.push_back(rail(L"Size",c.blizzard_cross_size,2,24,.5f,7));
    cross.rows.push_back(rail(L"Width",c.blizzard_cross_thick,1,6,.25f,1.5f));
    cross.rows.push_back(rail(L"Gap",c.blizzard_cross_gap,0,20,.5f,4));
    cross.rows.push_back(rail(L"Opacity",c.blizzard_cross_alpha,20,100,1,100,1,L"%.0f%%"));
    }
    auto& screen=add(5,L"Display");
    copy(screen,L"Display");
    screen.rows.push_back(Row{L"Keep changes",[]{return Fmt(L"%.0f s",std::max(0.,displayUntil-Now()));},
        [](int){displayUntil=0;},[]{return displayUntil>0;}});
    screen.live=true;
    auto& mix=add(9,L"Volume");
    mix.rows={percent(L"Music",c.music_volume,1),Toggle(L"Mute music",c.music_mute),percent(L"Effects",c.fx_volume,1),percent(L"Ambience",c.ambient_volume,1),percent(L"Voices",c.voices_volume,1),percent(L"Menu",c.interface_volume,1)};
    if(c.fpsShell){
    auto& fx=add(9,L"Combat");
    fx.rows={percent(L"Weapons",c.blizzard_snd_weapons,1),percent(L"Hits",c.blizzard_snd_hits,.8f),percent(L"Pickups",c.blizzard_snd_pickups,.9f)};
    copy(fx,L"Blizzard sound",{L"Sample",L"Play sample"});
    }
    auto& tracks=add(9,L"Soundtrack");
    copy(tracks,L"Sound",{L"Soundtrack",L"Shuffle music",L"MIDI loudness"});
    tracks.rows[1].visible=[&c]{return c.music_source>=2 && c.music_source<=5;};
    tracks.rows[2].visible=[&c]{return c.music_source>=3;};
    auto change=tracks.rows.front().step;
    tracks.rows.front().step=[change](int dir){audio::music::EndPreview();change(dir);};
    Row listen{L"Preview track",[]{
        int at=0,total=0;
        if(audio::music::PreviewIndex(at,total))return std::to_wstring(at+1)+L" / "+std::to_wstring(total);
        return std::wstring(L"Prev / Next");
    },[](int dir){audio::music::Browse(dir);},[&c]{return c.music_source!=0;}};
    listen.help=[]{return audio::music::TrackContext()+L": "+audio::music::TrackTitle()+L"  (left / right to audition)";};
    tracks.rows.push_back(listen);
    Row stopPrev{L"Stop preview",[]{return std::wstring(L"Back to place");},[](int){audio::music::EndPreview();},[]{return audio::music::IsPreviewing();}};
    stopPrev.action=true;
    stopPrev.help=[]{return std::wstring(L"Returns to the track mapped to this menu or level.");};
    tracks.rows.push_back(stopPrev);
    Row restartTrack{L"Restart track",[]{return std::wstring(L"From 0:00");},[](int){audio::music::RestartTrack();},[&c]{return c.music_source!=0;}};
    restartTrack.action=true;
    restartTrack.help=[]{return std::wstring(L"Starts the current track again from the beginning.");};
    tracks.rows.push_back(restartTrack);
    Row playing{L"Playing",[]{
        auto t=audio::music::TrackTitle();
        return t.size()>26?t.substr(0,25)+L"…":t;
    },[](int){}};
    playing.help=[]{return audio::music::TrackContext()+L": "+audio::music::TrackTitle();};
    tracks.rows.push_back(playing);
    tracks.live=true;
    copy(add(kPlayGroup,L"Play Blizzard"),L"Play Blizzard");
    return pages;
}

Row Volume(const wchar_t* label, float& v) {
    return { label, [&v] { return Percent(v); },
             [&v](int dir) {
                 const float cur = v < 0.f ? 1.f : v;
                 const float next = std::clamp(std::round(cur * 10.f + float(dir)) / 10.f, 0.f, 1.f);
                 v = next >= 0.999f ? -1.f : next;   // 100% = the game's own mix
             } };
}

bool CanRestartHere() {
    if (!g_fromPause || !game::InLevel()) return false;
    int e = 0, l = 0;
    uint8_t* s = game::Session();
    uint32_t classic = 1;
    return game::SessionLevel(e, l) && s && game::ReadU32(s + game::kSessClassic, classic) && classic == 0;
}

// ---- shared rows ----------------------------------------------------------------------------------------
Row SpeedRow(core::ModConfig& c) {
    static const std::vector<float> k = { 1.00f, 1.15f, 1.30f, 1.50f };
    static const wchar_t* names[] = { L"Original", L"Brisk", L"Fast", L"Turbo" };
    return { L"Speed",
             [&c] {
                 int i = -1;
                 for (size_t j = 0; j < k.size(); ++j) if (std::fabs(c.santa_speed - k[j]) < 0.005f) i = int(j);
                 const float run = gameplay::GameplayQol::Instance().VanillaRunSpeed() * c.santa_speed;
                 wchar_t b[64];
                 if (i == 0) swprintf_s(b, run > 0.f ? L"Original  %.1f m/s" : L"Original", double(run));
                 else if (run > 0.f) swprintf_s(b, L"%ls %.2fx  %.1f m/s", i >= 0 ? names[i] : L"", double(c.santa_speed), double(run));
                 else swprintf_s(b, L"%ls %.2fx", i >= 0 ? names[i] : L"", double(c.santa_speed));
                 return std::wstring(b);
             },
             [&c](int dir) {
                 int i = 0;
                 for (size_t j = 0; j < k.size(); ++j) if (c.santa_speed >= k[j] - 0.005f) i = int(j);
                 c.santa_speed = k[size_t(std::clamp(i + dir, 0, int(k.size()) - 1))];
             } };
}
bool Combined();
// v95: in the Combined menu one row sets both modes' finders (Blizzard's "Finder points to" was a second copy of it).
Row FinderRow(core::ModConfig& c) {
    Row r = Choice(L"Gift finder (LB/Tab)", { L"Off", L"Hidden first", L"Nearest" },
                   [&c] { return c.gift_finder ? 1 + c.gift_finder_mode : 0; },
                   [&c](int i) {
                       c.gift_finder = i > 0;
                       if (i > 0) c.gift_finder_mode = i - 1;
                       if (Combined()) c.blizzard_finder = i;
                   });
    if (Combined()) r.label = L"Present finder";
    return r;
}
Row FovRow(core::ModConfig& c) {
    auto r=Number(L"Field of view",c.fov_degrees,70,130,1,L"%.0f");
    r.resetValue=100; return r;
}
Row Scale(const wchar_t* label, float& v, float lo, float hi, float step) {
    Row number{ label,
             [&v] { return std::fabs(v - 1.f) < 0.005f ? std::wstring(L"Original") : Fmt(L"%.2fx", v); },
             [=, &v](int dir) { v = std::clamp(std::round((v + dir * step) / step) * step, lo, hi); } };
    if(!Cfg().fpsShell){
        number.sliderValue=&v;number.range={lo,hi,step};number.resetValue=1.f;
        if(&v==&Cfg().left_stick_deadzone)number.resetValue=core::ModConfig{}.left_stick_deadzone;
        if(&v==&Cfg().right_stick_deadzone)number.resetValue=core::ModConfig{}.right_stick_deadzone;
        number.full=[label,get=number.value]{const auto v=get();return std::wstring(label)+L"  "+(v==L"Original"?L"1.00x":v);};
        number.value=[label,get=number.value]{   // the game's own text holds about 15 letters
            std::wstring n=label;
            if(n==L"Move deadzone")n=L"Move zone";
            if(n==L"Camera deadzone")n=L"Cam zone";
            if(n==L"Camera stick speed")n=L"Stick";
            if(n==L"Mouse speed")n=L"Mouse";
            if(n==L"Field of view")n=L"FOV";
            if(n==L"Ambience")n=L"Ambient";
            if(n==L"Air control")n=L"Air";
            if(n==L"Creature speed")n=L"Enemies";
            auto value=get();
            return n+L" "+(value==L"Original"?L"1.00x":value);
        };
    }
    return number;
}

// v12: one plain sentence for the help text under the list (shown while the row has the focus).
Row Help(Row r, const wchar_t* text) { std::wstring t = text; r.help = [t] { return t; }; return r; }
Row HelpFn(Row r, std::function<std::wstring()> f) { r.help = std::move(f); return r; }

// v21: the help text of the choice that is set.
Row HelpEach(Row r, std::function<int()> cur, std::vector<std::wstring> texts) {
    r.help = [cur = std::move(cur), texts = std::move(texts)] { const int i = cur(); return i >= 0 && i < int(texts.size()) ? texts[size_t(i)] : std::wstring(); };
    return r;
}
// v90: where the World look (sky, mist, valley, bases: rendering/backdrop) is drawn. Changes live in a paused level.
Row WorldLookRow(core::ModConfig& c) {
    return HelpEach(Choice(L"World look", { L"Off", L"Blizzard only", L"All modes" }, [&c] { return std::clamp(c.world_enabled, 0, 2); },
                           [&c](int i) { c.world_enabled = i; }),
                    [&c] { return std::clamp(c.world_enabled, 0, 2); },
                    { L"The game's own sky and black depths in every mode.",
                      L"The whole sky, mist, valley and bases in Blizzard. The platform game looks as it always did.",
                      L"The whole sky, mist, valley and bases in every mode: Platform, Blizzard, co-op and Long Night." });
}
// The original game through his own eyes (gameplay/first_person): on Play and on the camera page.
Row ViewRow(core::ModConfig& c) {
    return HelpEach(Choice(L"View", { L"Third Person", L"First Person" }, [&c] { return c.first_person ? 1 : 0; }, [&c](int i) { c.first_person = i == 1; }),
                    [&c] { return c.first_person ? 1 : 0; },
                    { L"The camera behind the hero, as in the original game.",
                      L"The same game through his own eyes: his hands swing as he runs. No weapons. The mouse or right stick looks round." });
}
// v40: a row that does nothing as things are stays where it is, and its help text says why.
Row Needs(Row r, std::function<bool()> ok, const wchar_t* why) {
    r.help = [h = std::move(r.help), ok = std::move(ok), w = std::wstring(why)] { return !ok() ? w : h ? h() : std::wstring(); };
    return r;
}
// The Slayer modes and Nightmare can't be won without the sack: they bring the swipes when it is off.
bool SackGiven(const core::ModConfig& c) { return c.game_mode == 1 || c.game_mode == 2 || core::Nightmare(c); }
int DashNow(const core::ModConfig& c) { return core::Nightmare(c) && !c.santa_dash ? 1 : c.santa_dash; }   // v38
int SackNow(const core::ModConfig& c) { return SackGiven(c) ? std::max(1, c.santa_sack) : c.santa_sack; }

// v38: a creature row that doesn't count right now says so and can't be changed.
// v123: playing together the leader's creatures are both's (herd.hpp), and Nightmare is for one.
const wchar_t* CreaturesLocked(const core::ModConfig& c) { return gameplay::coop::Active() ? (gameplay::coop::Leading() ? nullptr : L"Your partner's") : core::Nightmare(c) ? L"Nightmare" : nullptr; }
void LockCreatures(Row& r) {
    r.value = [v = r.value] { const wchar_t* w = CreaturesLocked(Cfg()); return w ? std::wstring(w) : v(); };
    r.step = [s = r.step](int dir) { if (!CreaturesLocked(Cfg())) s(dir); };
    r.help = [h = r.help]() -> std::wstring {
        if (gameplay::coop::Active() && !gameplay::coop::Leading()) return L"Your partner leads: their creatures are in both games.";
        if (core::Nightmare(Cfg()) && !gameplay::coop::Active()) return L"Nightmare has its own creatures. Your settings come back in the other modes.";
        return h ? h() : std::wstring();
    };
}

std::wstring List(const std::vector<std::wstring>& parts, size_t most) {
    std::wstring s;
    for (size_t i = 0; i < parts.size() && i < most; ++i) s += (i ? L", " : L"") + parts[i];
    if (parts.size() > most) s += L" and " + std::to_wstring(parts.size() - most) + L" more";
    return s;
}
std::wstring ModeHelp(const core::ModConfig& c) {
    if (gameplay::coop::Active() && c.game_mode) return L"Paused while you play together: it is the Original Game for both of you.";   // v38
    const std::wstring t = gameplay::modes::Goal(c.game_mode);
    if (c.game_mode == 3) return t + L" Race your best run is under Helpers.";
    if (core::Nightmare(c)) return t + L" Brings the sack and the dash.";
    return t;
}
// What is set now, for the list of groups.
std::wstring SantaNow(const core::ModConfig& c) {
    std::vector<std::wstring> v{ c.santa_anims ? L"Rewrapped animations" : L"original animations", c.free_move ? L"3D analog" : c.key_strafe ? L"A/D sidestep" : L"original movement" };
    v.push_back(DashNow(c) == 0 ? L"dash off" : DashNow(c) == 1 ? L"short dash" : L"long dash");
    if (c.santa_ledge) v.push_back(L"ledges");
    if (SackNow(c)) v.push_back(L"sack");
    if (c.AnyExtraMove()) v.push_back(L"extra moves");
    return List(v, 9);
}
std::wstring CreaturesNow(const core::ModConfig& c) {
    if (core::Nightmare(c)) return L"set by Nightmare";
    std::vector<std::wstring> v{ c.creature_fight == 0 || (!c.creature_where && c.game_mode != 4) ? L"original paths" : std::wstring(c.creature_fight == 2 ? L"fierce" : L"normal") + (c.creature_where ? L" in every mode" : L"") };
    if (c.creature_speed > 1.001f) v.push_back(L"speed " + Fmt(L"%.4gx", double(c.creature_speed)));
    if (c.creature_tough) v.push_back(L"+" + std::to_wstring(c.creature_tough) + (c.creature_tough == 1 ? L" hit" : L" hits"));
    if (c.creature_rush) v.push_back(L"rushes");
    if (c.creature_knock) v.push_back(L"knockback");
    if (c.stomp_kills) v.push_back(L"bounce kills");
    return List(v, 9);
}
std::wstring MovesNow(const core::ModConfig& c) {   // v48
    std::vector<std::wstring> v;
    if (DashNow(c)) v.push_back(DashNow(c) == 1 ? L"short dash (RB / Shift)" : L"long dash (RB / Shift)");
    if (c.santa_ledge) v.push_back(L"ledges");
    if (SackNow(c)) v.push_back(L"sack (X / F)");
    if (c.stomp_kills) v.push_back(L"bounce kills");
    if (c.exp_ground_pound) v.push_back(L"ground pound");
    if (c.exp_bunny_hop) v.push_back(L"bunny hop");
    if (c.exp_wall_jump) v.push_back(L"wall jump");
    if (c.exp_wall_run) v.push_back(L"wall run");
    if (c.exp_slide) v.push_back(L"belly slide");
    if (c.exp_glide) v.push_back(L"glide");
    if (c.exp_super_bounce) v.push_back(L"super bounce");
    return v.empty() ? std::wstring(L"Run and double jump, as in the original game.") : L"Besides running and jumping: " + List(v, 11) + L".";
}
std::wstring HelpersNow(const core::ModConfig& c) {
    std::vector<std::wstring> v;
    if (c.gift_finder) v.push_back(L"gift finder");
    if (c.checkpoint_travel) v.push_back(L"checkpoint travel");
    if (c.pit_rescue) v.push_back(L"pit rescue");
    if (c.jump_buffering || c.coyote_time_override) v.push_back(L"easier jumps");
    if (c.infinite_lives) v.push_back(L"infinite lives");
    return v.empty() ? std::wstring(L"all off") : List(v, 9);
}

// v12 layout: the hub lists the categories; a category is one or two pages (LB / RB between pages).
// Every setting is on exactly one page.
enum class Branch { Root, Platform, Blizzard };
Branch branch = Branch::Root;
bool Combined() { return !Cfg().fpsShell && Cfg().edition==0 && core::HasBlizzard(Cfg()); }
bool FrontMode() { return !core::kDefinitive && (Cfg().edition == 1 || Cfg().fpsShell); }   // the way into a level in front.inc: Rewrapped alone, or Blizzard alone
bool FrontCommand(int cmd);
bool OpenFront(int screen);
void CloseFront(bool save);
extern int g_front;
std::atomic<int> wheel{ 0 };             // notches of the mouse wheel not used yet
bool g_optQuiet = false;                // the game's own options window is used from here: what it tells the desktop is not a command
bool g_bookOpen = false, g_bookQuiet = false;   // the Definitive edition's Settings (definitive_front.inc); the game's own options window is used from there
void CloseBook(bool save);
bool BookCommand(int cmd);
bool OpenGames();                      // its Choose a Game (definitive_flow.inc)
int g_oldWanted = 0;                   // the level of 2002 to start at the desktop's next update
std::vector<const char*> g_mainNames;  // the main menu's elements by their numbers
void ShowHub(int focusRow);
void ShowSlots();
void Close(bool save);
void StartPlay();
void StartLongNight();
int SetRowOf(int which);
std::vector<std::wstring> SetNames();   // in the order of the rows
const wchar_t* SetInfo(int which);
void OpenGroup(int group);
bool CanChooseForBoth();   // co-op: together, leading, and in the menus
void CoopChoose();
// The three soundtracks of the mod's own.
const wchar_t* const kCarolsHelp = L"Wonder and hope: harp, flute and soft voices. Every level has its own piece.";
const wchar_t* const kWinterHelp = L"Longing and mystery: low bells, cello and glassy echoes. Every level has its own piece.";
const wchar_t* const kFiresideHelp = L"Comfort and memories: soft piano, warm strings and a music box. Every level has its own piece.";
const wchar_t* const kCarolsMissing = L"The music files are missing. Run the mod's installer again to bring them back.";

// v40: the first page's Difficulty; v74: also on the Play screen.
Row Difficulty(core::ModConfig& c) {
    // Difficulty, or in Nightmare what a hit costs: one row in the same place.
    Row level = Choice(L"Difficulty", { L"Calm", L"Normal", L"Hard", L"Brutal" }, [&c] { return core::presets::Difficulty(c); }, [&c](int i) { core::presets::SetDifficulty(c, i); });
    Row cost = Choice(L"A hit costs", { L"One heart", L"Two hearts", L"Everything" }, [&c] { return c.nightmare_hit; }, [&c](int i) { c.nightmare_hit = i; });
    Row both{ L"Difficulty",
              [&c, level, cost] { return gameplay::coop::Active() ? std::wstring(L"Paused in co-op") : core::Nightmare(c) ? cost.value() : level.value(); },
              [&c, level, cost](int dir) { if (!gameplay::coop::Active()) (core::Nightmare(c) ? cost : level).step(dir); } };
    both.dynLabel = [&c] { return std::wstring(core::Nightmare(c) ? L"A hit costs" : L"Difficulty"); };
    both.help = [&c]() -> std::wstring {
        if (gameplay::coop::Active()) return L"Playing together, the leader's Creatures settings count for both.";
        if (core::Nightmare(c)) return c.nightmare_hit == 0 ? L"Creatures take one heart a hit." : c.nightmare_hit == 1 ? L"Creatures take two hearts a hit."
                                     : L"True Nightmare: the first hit of a creature is the last. Its bests are kept apart.";
        const bool hearts = c.game_mode == 4;
        switch (core::presets::Difficulty(c)) {
        case 0: return L"Creatures keep to their own paths, as in the original game.";
        case 1: return hearts ? L"Creatures notice Santa, chase him and strike after a warning." : L"Creatures chase Santa and strike after a warning. Without hearts a touch costs a life.";
        case 2: return L"Fierce and faster, two attack at once, they rush and can throw Santa off a ledge. Each kind has its own attack.";
        case 3: return L"They all attack at once, hardly warn, rush often and throw Santa far. Each kind has its own attack.";
        default: return L"Your own mix of enemy settings. Left or right picks one of the levels instead.";
        }
    };
    return both;
}

// v112: the original chapter as made for the first-person mode, when there is one and it is wanted (else 0: the original).
int CutId(int chapter) { const int id = scit::random::kCut + chapter; return Cfg().blizzard_cut && scit::random::HardExists(id) ? id : 0; }
// v97: the extra chapter chosen on Play Blizzard (0: one of the original ones).
int PlayId() {
    namespace rd = scit::random;
    if (!g_playSet) return CutId(g_playChapter + 1);
    static const int base[] = { -1, -1, -1, -1, rd::kHome, -1, rd::kRosso, -1, rd::kAdvent };   // by set: see UseLevels
    const int set = std::clamp(g_playSet, 0, 8);
    return base[set] < 0 ? 0 : base[set] + g_playChapter + 1;
}
// The twenty-fifth door of the calendar is there once the other twenty-four are finished.
bool g_shotDoors = false;   // the developer's picture
bool LastDoorOpen() {
    if (g_shotDoors) return true;
    for (int id = scit::random::kAdvent + 1; id <= scit::random::kAdvent + 6; ++id)
        for (int l = 1; l <= 4; ++l) if (Cfg().fpsShell ? !shooter::BestsOf(100 + id, l).finished : !(gameplay::modes::MedalsOf(id, id - scit::random::kAdvent, l).won & gameplay::modes::kFinished)) return false;
    return true;
}
int ChaptersIn(int set) {   // Rosso's Easter levels are a sixth
    if (set != 8) return set == 6 ? 6 : 5;
    return LastDoorOpen() ? 7 : 6;
}
int LevelsIn(int id) { return 5 - scit::random::FirstLevelOf(id); }
void LaunchBlizzard(){
    // Inside the game's own handling of the click, as the main menu's button did it before v68: started a
    // frame later from the mod's frame hook, the game took the command and no level came (the user's log).
    { char b[64]; std::snprintf(b, sizeof b, "Blizzard: level %d-%d chosen", g_playChapter + 1, g_playLevel + 1); Log(b); }
    UseLevels(std::clamp(g_playSet, 0, 8));   // v75
    // v75: the mod's own levels are a chapter put in place in the sixth episode (as the chapter list does it);
    // before, the game's own chapter of that number was started whatever "Levels" said.
    namespace rc = gameplay::random_chapter;
    const int id = Cfg().chapter_levels ? rc::HardId(g_playChapter + 1) : CutId(g_playChapter + 1);
    if (id && rc::StartHard(id)) {
        Log("Blizzard: %s in place", rc::IdText(id).c_str());
        g_playLevel = std::clamp(g_playLevel, 0, LevelsIn(id) - 1);
        shooter::Begin(rc::kEpisode, scit::random::FirstLevelOf(id) + g_playLevel, g_playChapter + 1);
        return;
    }
    if(id || Cfg().chapter_levels){Log("Blizzard: chapter unavailable");return;}   // (StartHard has told why on the screen)
    shooter::Begin(g_playChapter + 1, g_playLevel + 1);
}

// v91: the Combined menu sorts its settings by what they change: a category is one list that scrolls, and the pages
// it is made of are its sections, each under a header. Rows that only matter in Blizzard stand under a header that
// says so. Buttons stay on their own pages; a row named in `skip` is left out (it is in another list already).
void MakeLists(std::vector<Page>& p, core::ModConfig& c) {
    {   // Blizzard's HUD had rows only in a Blizzard-only install
        Page hud{ L"Blizzard HUD", {} };
        const auto rail = [](const wchar_t* name, float& v, float lo, float hi, float step, float normal, float shown, const wchar_t* fmt, const wchar_t* text) {
            Row r = Number(name, v, lo, hi, step, fmt, shown);
            r.sliderValue = &v;
            r.range = { lo, hi, step };
            r.resetValue = normal;
            return Help(std::move(r), text);
        };
        hud.rows.push_back(rail(L"HUD size", c.hudSize, .7f, 1.4f, .05f, 1.f, 100.f, L"%.0f%%", L"How large health, ammunition and the rest are drawn. Double click: as it came."));
        hud.rows.push_back(rail(L"Opacity", c.hudAlpha, .3f, 1.f, .01f, 1.f, 100.f, L"%.0f%%", L"How solid the HUD is drawn. Double click: as it came."));
        hud.rows.push_back(rail(L"Gun list", c.barTime, 0.f, 5.f, .1f, 1.8f, 1.f, L"%.1f s", L"How long the list of weapons stays up the right side after a change. 0: never shown."));
        hud.rows.push_back(Help(Toggle(L"Damage direction", c.damageArrows), L"Red marks round the middle show where a hit came from and which creature is about to attack."));
        hud.rows.push_back(Help(Toggle(L"Hit markers", c.hitMarkers), L"A short mark in the middle when a shot hits."));
        p.push_back(std::move(hud));
    }
    {   // the Startup menu was on Blizzard creatures' last page
        Page menus{ L"Menus", {} };
        for (Page& g : p)
            if (!wcscmp(g.name, L"Blizzard creatures"))
                for (const Row& r : g.rows)
                    if (r.label == L"Startup menu")
                        menus.rows.push_back(HelpEach(Row(r), [&c] { return int(c.combinedMenu); },
                                                      { L"The game starts in Blizzard's own menu, made for the first-person mode.",
                                                        L"The game starts in this menu: Platform and Blizzard side by side." }));
        p.push_back(std::move(menus));
    }
    struct Part { const wchar_t* page; const wchar_t* header; std::vector<std::wstring> skip; std::vector<std::wstring> only; };   // header nullptr: the section goes on
    const auto list = [&p](const wchar_t* name, const std::vector<Part>& parts) {
        Page out{ name, {} };
        out.scrolls = true;
        size_t head = 0;
        const wchar_t* section = nullptr;
        std::vector<std::function<bool()>> shows;   // the section's rows' own visibility: its header shows with any of them
        bool always = false;
        const auto close = [&] {
            if (out.rows.empty()) return;
            if (head + 1 == out.rows.size()) { out.rows.pop_back(); return; }   // nothing under it
            if (!always) out.rows[head].visible = [shows] { for (const auto& f : shows) if (f()) return true; return false; };
        };
        for (const Part& part : parts) {
            const Page* src = nullptr;
            for (const Page& g : p) if (!wcscmp(g.name, part.page)) src = &g;
            if (!src) continue;
            if (part.header) {
                close();
                head = out.rows.size();
                section = part.header;
                shows.clear();
                always = false;
                out.rows.push_back(Header(part.header));
            }
            if (!section) continue;   // a list starts with a header
            for (const Row& r : src->rows) {
                const auto named = [&r](const std::vector<std::wstring>& v) { return std::find(v.begin(), v.end(), r.label) != v.end(); };
                if (r.button || named(part.skip) || (!part.only.empty() && !named(part.only))) continue;
                Row copy = r;
                copy.section = section;
                copy.live = src->live;
                out.live = out.live || src->live;
                if (copy.visible) shows.push_back(copy.visible); else always = true;
                out.rows.push_back(std::move(copy));
            }
        }
        close();
        p.push_back(std::move(out));
    };
    list(L"Santa", { { L"Look", L"Look" }, { L"Preview", L"Preview", { L"Finish" } }, { L"Moves", L"Moves" }, { L"Extra moves", L"Extra moves" },
                     { L"FPS moves", L"Moves in Blizzard" } });
    list(L"Enemies & Assists", { { L"Behaviour", L"Behaviour" }, { L"Strength", L"Strength" }, { L"Game mode", L"Game mode" }, { L"Helpers", L"Helpers" },
                                 { L"Blizzard", L"Creatures in Blizzard", { L"Field of view" } }, { L"Blizzard creatures", nullptr, { L"Startup menu" } } });
    list(L"Camera & Controls", { { L"Camera", L"Camera" }, { L"Controls", L"Controls" }, { L"Blizzard", L"Aim in Blizzard", {}, { L"Field of view" } },
                                 { L"Keys", L"Blizzard keys" }, { L"More keys", nullptr }, { L"Weapon keys", nullptr },
                                 { L"Key settings", nullptr, { L"Finder points to" } } });   // v95: one Present finder (Helpers) for both
    list(L"Weapons", { { L"Weapon view", L"Weapon view", { L"Things in the level" } }, { L"Weapon motion", L"Motion" }, { L"Fine tune", L"Fine tune" } });
    list(L"HUD & Display", { { L"Display", L"Display", { L"World look" } }, { L"On-screen info", L"On-screen info" }, { L"Blizzard HUD", L"Blizzard HUD" }, { L"Crosshair", L"Crosshair" },
                             { L"Menus", L"Menus" } });
    list(L"Audio", { { L"Volume", L"Volume" }, { L"Soundtrack", L"Soundtrack" }, { L"Blizzard sound", L"Blizzard sounds", { L"All of it" } } });
}

} // namespace
bool StartLevel(int episode, int level);
namespace {
Row SuitRow(const wchar_t* label);
#include "menu/definitive_pages.inc"
// Santa's animations: three to choose from.
const wchar_t* const kAnimNames[3] = { L"Original", L"Smooth", L"Rewrapped" };
const wchar_t* const kAnimAbout[3] = { L"The run, jump and idle of the original game.", L"A new run, jump and idle with real steps. He plays the same.", L"The new run, jump and idle in full: bigger strides, more arm swing and a bouncing hat. He plays the same." };
// The camera, as the page before a level has it in one row.
const wchar_t* const kCameraNames[3] = { L"Original", L"Free", L"First Person" };
const wchar_t* const kCameraAbout[3] = { L"Third Person. The original camera: behind Santa, at one height.", L"Third Person. Turn it all round Santa, and up and down, with the mouse or the right stick. Works with all controls.",
                                         L"Through Santa's own eyes. The mouse or the right stick looks round." };
int CameraNow3() { return Cfg().first_person ? 2 : Cfg().camera_free ? 1 : 0; }
int AnimsNow() { const int a = Cfg().santa_anims; return a == 0 ? 0 : a == 3 ? 2 : 1; }
void SetAnims(int i) { Cfg().santa_anims = i == 2 ? 3 : i; }
Row SuitRow(const wchar_t* label) {   // the colour of his clothes, in the menus' order
    namespace sk = anim::skin;
    std::vector<std::wstring> names;
    for (const int i : sk::kSuitOrder) names.push_back(sk::SuitColourOf(i).name);
    const auto at = [] { int k = 0; for (int i = 0; i < sk::kSuitColours; ++i) if (sk::kSuitOrder[i] == Cfg().suit_colour) k = i; return k; };
    return Help(Choice(label, names, at, [](int i) { Cfg().suit_colour = anim::skin::kSuitOrder[i]; }), L"The colour of his coat, trousers and hat. Rainbow changes slowly. Looks only.");
}
std::vector<Page> BuildPages() {
    core::ModConfig& c = Cfg();
    std::vector<Page> p;

    // One of the biggest changes of the mod, so v42 shows it on the first page too.
    const auto animations = [] {
        return HelpEach(Choice(L"Animations", { kAnimNames[0], kAnimNames[1], kAnimNames[2] }, [] { return AnimsNow(); }, [](int i) { SetAnims(i); }),
                        [] { return AnimsNow(); }, { kAnimAbout[0], kAnimAbout[1], kAnimAbout[2] });
    };

    // v74: the Style row.
    const auto styleRow = [] {
        Row r{ L"Style",
               [] { const auto pl = core::styles::Places(g_shelf, g_presets, Cfg()); return core::styles::PlaceName(pl[size_t(core::styles::PlaceNow(pl, g_shelf, Cfg()))]); },
               [](int dir) {
                   const auto pl = core::styles::Places(g_shelf, g_presets, Cfg());
                   const int at = core::styles::PlaceNow(pl, g_shelf, Cfg());
                   { const auto before=Cfg(); core::styles::Go(Cfg(), g_presets, g_shelf, pl[size_t(Wrap(at + dir, int(pl.size())))]); core::CopyShared(Cfg(),before); }
               } };
        r.help = [] {
            const int slot = core::styles::Now(Cfg()) < 0 ? g_shelf.Find(Cfg()) : -1;
            return slot >= 0 ? L"One of your own. " + core::styles::From(Cfg()) : core::styles::About(Cfg());
        };
        return r;
    };
    // -- v74: Play, what New Game opens: how to play and which levels, then the chapters --
    {
        Page pg{ L"Play", {} };
        pg.rows.push_back(styleRow());
        Row levels = Choice(L"Levels", SetNames(), [&c] { return SetRowOf(c.chapter_levels); }, [](int i) { UseLevels(LevelSet(i)); });
        pg.rows.push_back(HelpFn(levels, [&c] { return std::wstring(SetInfo(c.chapter_levels)); }));
        pg.rows.push_back(Difficulty(c));
        pg.rows.push_back(ViewRow(c));
        const auto press = [&pg](Row r, const wchar_t* text) { r.button = true; pg.rows.push_back(Help(std::move(r), text)); };
        const auto nothing = [] { return std::wstring(); };
        Row go{ L"Start", nothing, [](int) {} };
        go.open = [] { StartPlay(); };
        press(go, L"On to the chapters, with the style, levels and difficulty above.");
        Row more{ L"Customise", nothing, [](int) {} };
        more.open = [] { g_hubFrom = kNewGameGroup; branch=Branch::Root; ShowHub(0); };   // v91: the one list of categories
        press(more, L"Adjust platform settings. A star marks changes from your preset.");
        // (My styles is on Mod Options: with the View row three buttons fit here.)
        Row night{ L"Long Night", nothing, [](int) {} };
        night.open = [] { StartLongNight(); };
        press(night, L"A mode of its own, seen from above: packs of creatures, things to find and wear.");
        p.push_back(std::move(pg));
    }

    // -- The first page (v40): what matters; v48: the two settings one changes most, and the ways on from here --
    {
        Page pg{ L"Mod Options", {} };
        pg.rows.push_back(styleRow());
        pg.rows.push_back(Difficulty(c));
        pg.rows.push_back(animations());   // v42: also under Santa > Look
        // v41: what is pressed stands below what is set.
        const auto press = [&pg](Row r, const wchar_t* text) { r.button = true; pg.rows.push_back(Help(std::move(r), text)); };
        const auto nothing = [] { return std::wstring(); };
        Row coop{ L"Co-op", nothing, [](int) {} };
        coop.dynLabel = [] { return std::wstring(gameplay::coop::Active() ? L"Co-op (playing)" : L"Co-op"); };
        coop.open = [] { g_coopFromFirst = true; OpenGroup(kCoopGroup); };
        Row more{ L"All settings", nothing, [](int) {} };
        more.open = [] { g_hubFrom = kMainGroup; ShowHub(0); };
        press(more, L"Adjust platform settings. A star marks changes from your preset.");
        Row mine{ L"My styles", nothing, [](int) {} };
        mine.open = [] { g_listFrom = kMainGroup; ShowSlots(); };
        press(mine, L"Five places to keep how the game plays now, and to bring it back later.");
        press(coop, L"Beta: play together with a Steam friend who has the game and this mod.");
        Row restart{ L"Restart level", nothing, [](int) { RequestRestartLevel(); }, [] { return CanRestartHere(); } };
        restart.action = true;
        press(restart, L"Starts this level again from the beginning.");
        p.push_back(std::move(pg));
    }

    // -- The game mode by itself (v48): the play styles bring their own --
    {
        Page pg{ L"Game mode", {} };
        std::vector<std::wstring> modes;
        for (int i = 0; i < gameplay::modes::kModeCount; ++i) modes.push_back(gameplay::modes::Name(i));
        pg.rows.push_back(HelpFn(Choice(L"Mode", modes, [&c] { return c.game_mode; }, [&c](int i) { gameplay::modes::Select(c, i); }), [&c] { return ModeHelp(c); }));
        auto target=Number(L"Target",c.ta_target_factor,.5f,2.f,.05f,L"%.0f%%",100);
        target.visible=[&c]{return c.game_mode==3;};
        pg.rows.push_back(Help(target,L"Time Attack target for the next start. Higher gives more time. 100% is standard."));
        Row cost = Choice(L"A hit costs", { L"One heart", L"Two hearts", L"Everything" }, [&c] { return c.nightmare_hit; }, [&c](int i) { if (core::Nightmare(c)) c.nightmare_hit = i; });
        cost.value = [&c, v = cost.value] { return core::Nightmare(c) ? v() : std::wstring(L"Not used"); };   // v97: no choice where it does nothing
        pg.rows.push_back(Needs(HelpEach(cost,
                                         [&c] { return c.nightmare_hit; },
                                         { L"Creatures take one heart a hit.", L"Creatures take two hearts a hit.", L"True Nightmare: the first hit of a creature is the last. Its bests are kept apart." }),
                                [&c] { return core::Nightmare(c); }, L"Only counts in Nightmare."));
        p.push_back(std::move(pg));
    }

    // -- v57 Blizzard, the first-person mode: its own few settings; no play style touches them --
    {
        Page pg{ L"Blizzard", {} };   // (v64: its rows are also the first page of a Blizzard-only install, see below)
        pg.rows.push_back(Help(Choice(L"Balance", {L"Balanced", L"Experimental"},
            [&c]{ return c.blizzard_balance; }, [&c](int i){ c.blizzard_balance=i; }),
            L"Applies on level start. Experimental spaces attacks, softens distant snowman armour and changes openings. Separate best times."));
        pg.rows.push_back(HelpEach(Choice(L"Creatures", { L"Easy", L"Normal", L"Hard", L"Nightmare" }, [&c] { return c.blizzard_level; }, [&c](int i) { c.blizzard_level = i; }),
                                   [&c] { return c.blizzard_level; },
                                   { L"Blizzard only. Two attack at a time, they warn longer and their hits cost less.", L"Three attackers at once. At low health, each kill restores eight health or more.",
                                     L"Blizzard only. Faster, hardly a warning, they rush from afar and their hits cost half as much again.",
                                     L"Six at once, mostly red, a hit costs double. Health only for a kill from close by or a parry. With Creatures return, those shot come back as frost shades." }));
        pg.rows.push_back(HelpEach(Choice(L"Creatures fight", { L"From their path", L"By hunting you" }, [&c] { return c.blizzard_paths ? 0 : 1; }, [&c](int i) { c.blizzard_paths = i == 0; }),
                                   [&c] { return c.blizzard_paths ? 0 : 1; },
                                   { L"Shot at from afar they throw back. Come near and they come at you. A hard hit throws them over an edge. Each kill gives your dash back.",
                                     L"They leave their path and come after you through the whole level. Edges do nothing to them." }));
        pg.rows.push_back(HelpEach(Choice(L"Original levels", { L"Blizzard version", L"As they were" }, [&c] { return c.blizzard_cut ? 0 : 1; }, [&c](int i) { c.blizzard_cut = i == 0; }),
                                   [&c] { return c.blizzard_cut ? 0 : 1; },
                                   { L"The same levels with more ground, cover and creatures where they are rebuilt already: 1-2 so far. From the next start of a level.",
                                     L"The original levels just as they are in the platform game. From the next start of a level." }));
        pg.rows.push_back(Help(Toggle(L"Weapon sway", c.blizzard_bob), L"The weapon moves with his steps. Off: it stays still while he runs."));
        pg.rows.push_back(HelpFn(Toggle(L"Bunny hop", c.blizzard_hop), [&c]() -> std::wstring {
            return c.blizzard_hop ? L"Hold jump to hop without a pause. Turning in the air with a side key builds speed, and hops keep it."
                                  : L"Jumps as in the original game, and never faster than a run.";
        }));
        pg.rows.push_back(HelpFn(Toggle(L"Reloads", c.blizzard_reload), [&c]() -> std::wstring {
            return c.blizzard_reload ? L"Weapons have clips. R or X changes one; an empty one is changed by itself."
                                     : L"No clips: every weapon shoots straight from its store.";
        }));
        pg.rows.push_back(HelpEach(Choice(L"Knife tricks", { L"Full", L"Short", L"Off" }, [&c] { return c.blizzard_flourish; }, [&c](int i) { c.blizzard_flourish = i; }),
                                   [&c] { return c.blizzard_flourish; },
                                   { L"The candy cane is thrown up and caught as it is drawn, or spun by its crook. An attack ends the trick at once.",
                                     L"A short spin by its crook as it is drawn.", L"It is drawn plainly. Looking it over still shows its tricks." }));
        // v65: in degrees, as shooters count it (from side to side on a 4:3 screen); the game keeps twice the angle from top to bottom.
        static const auto shown = [](float game) { return 2.f * std::atan(std::tan(game * 0.25f * 0.0174533f) * 4.f / 3.f) / 0.0174533f; };
        static const auto kept = [](float deg) { return 4.f * std::atan(std::tan(deg * 0.5f * 0.0174533f) * 0.75f) / 0.0174533f; };
        Row fov{ L"Field of view",
                 [&c] { return Fmt(L"%.0f", double(std::round(shown(c.blizzard_fov)))); },
                 [&c](int dir) { c.blizzard_fov = kept(std::clamp(std::round(shown(c.blizzard_fov) / 2.f) * 2.f + 2.f * float(dir), 70.f, 110.f)); } };
        pg.rows.push_back(Help(fov, L"How much of the world is seen, in degrees: 90 is the classic shooter view. The weapon keeps its size."));
        p.push_back(std::move(pg));
    }
    // Dedicated Visuals page: all Blizzard clutter, effects and depth toggles in one calm screen (5 rows).
    {
        Page vis{ L"Visuals", {} };
        vis.rows.push_back(HelpEach(Choice(L"Effects", { L"Full", L"Soft", L"Minimal" }, [&c] { return c.blizzard_effects; }, [&c](int i) { c.blizzard_effects = i; }),
                                    [&c] { return c.blizzard_effects; },
                                    { L"Full muzzle flash and hit screen tint.",
                                      L"Half the flash, gentler hit tint, no white flash.",
                                      L"No muzzle flash and minimal screen tint." }));
        vis.rows.push_back(HelpEach(Choice(L"Creature effects", { L"Full", L"Calm", L"Minimal" }, [&c] { return c.blizzard_creature_fx; }, [&c](int i) { c.blizzard_creature_fx = i; }),
                                    [&c] { return c.blizzard_creature_fx; },
                                    { L"The creatures' attacks with all their snow, smoke, sparks and feathers.",
                                      L"Half the loose snow, smoke, sparks and feathers.",
                                      L"Only the attack itself and where it lands, with hardly any loose snow." }));
        vis.rows.push_back(HelpEach(Choice(L"Warning marks", { L"Normal", L"Small", L"Off" }, [&c] { return c.blizzard_marks; }, [&c](int i) { c.blizzard_marks = i; }),
                                    [&c] { return c.blizzard_marks; },
                                    { L"A snowflake or a gold bauble over a creature about to attack.",
                                      L"The same marks, smaller.",
                                      L"No marks over the creatures. Rings on the ground still show where it is dangerous." }));
        vis.rows.push_back(HelpEach(Choice(L"Parry star", { L"Normal", L"Small", L"Off" }, [&c] { return c.blizzard_parry_star; }, [&c](int i) { c.blizzard_parry_star = i; }),
                                    [&c] { return c.blizzard_parry_star; },
                                    { L"A gold star shows the moment to parry.",
                                      L"The same star, smaller.",
                                      L"No star. The sound still tells the moment." }));
        vis.rows.push_back(HelpEach(Choice(L"Hit effects", { L"Full", L"Reduced", L"Minimal", L"Off" }, [&c] { return c.blizzard_hit_effects; }, [&c](int i) { c.blizzard_hit_effects = i; }),
                                    [&c] { return c.blizzard_hit_effects; },
                                    { L"Snow and pieces fly off whatever a shot hits, creatures too.",
                                      L"The same, with fewer pieces.",
                                      L"A small puff and a few pieces.",
                                      L"Nothing flies off. The crosshair hit marker still shows." }));
        vis.rows.push_back(HelpEach(Choice(L"Shot trails", { L"Off", L"Launcher only", L"All" }, [&c] { return c.blizzard_traces; }, [&c](int i) { c.blizzard_traces = i; }),
                                    [&c] { return c.blizzard_traces; },
                                    { L"No lines behind shots. Baubles and stars themselves are always visible.",
                                      L"Trails behind baubles and stars only.",
                                      L"Every shot leaves a short line of light." }));
        vis.rows.push_back(HelpEach(Toggle(L"Bullet holes", c.blizzard_bullet_holes), [&c] { return c.blizzard_bullet_holes ? 1 : 0; },
                                    { L"Shots leave no mark.",
                                      L"Shots leave a mark that fits what they hit: snow, stone, wood or ice. It fades after a while." }));
        vis.rows.push_back(HelpEach(Choice(L"Walls & items", { L"Always show", L"Hide behind" }, [&c] { return c.blizzard_in_world ? 1 : 0; }, [&c](int i) { c.blizzard_in_world = i == 1; }),
                                    [&c] { return c.blizzard_in_world ? 1 : 0; },
                                    { L"Draw items and effects over the level, visible through walls.",
                                      L"Walls and floors hide the items and effects behind them." }));
        vis.rows.push_back(HelpEach(Choice(L"Dark corners", { L"As made", L"Some light", L"More light" }, [&c] { return c.world_dark_corners; }, [&c](int i) { c.world_dark_corners = i; }),
                                    [&c] { return c.world_dark_corners; },
                                    { L"The baked shadows as the game made them: black where its camera never looked.",
                                      L"The blackest corners and walls get a little light.",
                                      L"They get more light." }));
        vis.rows.push_back(HelpEach(Choice(L"Far props", { L"Keep", L"Hide" }, [&c] { return c.world_hide_far ? 1 : 0; }, [&c](int i) { c.world_hide_far = i == 1; }),
                                    [&c] { return c.world_hide_far ? 1 : 0; },
                                    { L"Floating houses and trees far from the path stay in the scenery.",
                                      L"Floating houses and trees far from the path are left out." }));
        // v85: what lies round the level (v84's rows moved here from Visuals, with the new ones).
        Page scene{ L"Scenery", {} };
        scene.rows.push_back(WorldLookRow(c));   // v90: one World look for every mode
        scene.rows.push_back(HelpEach(Toggle(L"Whole sky", c.world_sky), [&c] { return c.world_sky ? 1 : 0; },
                                    { L"The game's own sky: made for a camera that never looks up or down.",
                                      L"Stars overhead, a sky all the way round, and snow falling above and below you at any height." }));
        scene.rows.push_back(HelpEach(Choice(L"Mist below", { L"Off", L"Soft", L"Bright" }, [&c] { return c.world_mist; }, [&c](int i) { c.world_mist = i; }),
                                    [&c] { return c.world_mist; },
                                    { L"Below the level is black, as in the original game.",
                                      L"The level stands in a dark mist in the colour of its sky, thickening slowly below the path.",
                                      L"The same mist, lighter and closer under the path." }));
        scene.rows.push_back(HelpEach(Choice(L"Mist tone", { L"Original", L"Darker" }, [&c] { return c.world_dark_mist ? 1 : 0; }, [&c](int i) { c.world_dark_mist = i == 1; }),
                                    [&c] { return c.world_dark_mist ? 1 : 0; },
                                    { L"Keep the usual mist colour for this sky.",
                                      L"Darken the mist and lower sky. Mist below still controls how quickly the mist thickens." }));
        scene.rows.push_back(HelpEach(Toggle(L"Solid undersides", c.world_solid), [&c] { return c.world_solid ? 1 : 0; },
                                    { L"Platforms, houses and mushrooms are see-through from below, as in the original game.",
                                      L"Platforms, houses and mushrooms are closed when seen from below or behind." }));
        scene.rows.push_back(HelpEach(Toggle(L"Mist surface", c.world_mist_surface), [&c] { return c.world_mist_surface ? 1 : 0; },
                                    { L"The mist has no visible top.",
                                      L"Soft, slowly drifting sheets show where the mist begins (with Mist below on)." }));
        scene.rows.push_back(HelpEach(Toggle(L"Valley floor", c.world_valley), [&c] { return c.world_valley ? 1 : 0; },
                                      { L"Below the level there is only mist.",
                                        L"The houses and trees below the path stand on snowy ground that fades into the mist (with Mist below on)." }));
        const auto stands = [&c] { return !c.world_bases ? 0 : c.world_feet ? 2 : 1; };
        scene.rows.push_back(HelpEach(Choice(L"Floating props", { L"Off", L"Partial", L"Full" }, stands, [&c](int i) { c.world_bases = i > 0; c.world_feet = i != 1; }), stands,
                                    { L"Houses, trees and hills with nothing under them hang in the air, as in the original game.",
                                      L"Houses, trees and mushrooms stand on stone and snowy rock. Walls and hills still end in the air.",
                                      L"Everything reaches the ground: walls and houses in their own stones, hills in deep snow." }));

        // v91 (the new menu's first page): the two pages as one list that scrolls, in two sections, with switches and
        // choice pills. The rows are the same settings.
        Page world{ L"Visuals & World", {} };
        world.scrolls = true;
        world.rows.push_back(Header(L"The world, in every mode"));
        for (const Row& r : scene.rows) world.rows.push_back(r);
        world.rows.push_back(vis.rows[9]);   // Far props
        world.rows.push_back(vis.rows[8]);   // Dark corners
        world.rows.push_back(Header(L"Blizzard effects"));
        for (size_t i = 0; i < 8; ++i) world.rows.push_back(vis.rows[i]);
        p.push_back(std::move(vis));
        p.push_back(std::move(scene));
        p.push_back(std::move(world));
    }
    // -- v80: Blizzard's keys, three pages of eight --
    {
        namespace bk = core::bkeys;
        static const wchar_t* const kHelpOf[bk::kCount] = {
            L"Walk forward.", L"Walk back.", L"Step left.", L"Step right.", L"Jump (pad: A).", L"Shoot, or slash with the knife (pad: right trigger).",
            L"The Icicle Rifle's scope, the knife's stab (pad: left trigger).", L"Change the clip (pad: X).",
            L"A swat (pad: B). It answers every attack: blue ones at any time, gold ones only just before they hit.",
            L"Santa looks his weapon over (pad: Y).", L"Back to the weapon held before this one (pad: press the right stick, or Y twice quickly).",
            L"The next weapon (also the mouse wheel; pad: RB).", L"The weapon before in the row (also the mouse wheel; pad: LB).",
            L"Shows the way and the distance to a present not yet found (pad: press the left stick).",
            L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.", L"Takes this weapon.",
            L"A short quick step the way you move (pad: B twice quickly).", L"From a run: low and fast (pad: D-pad down).",
            L"On a checkpoint you have reached: the list of the others (pad: Y).",
        };
        const auto keyRow = [&c](int action) {
            Row r{ bk::kLabel[action],
                   [&c, action] { return g_bindAction == action ? std::wstring(L"Press a key...") : bk::Name(c.blizzard_keys.v[action]); },
                   [action](int) {
                       if (g_bindAction >= 0 || Now() - g_bindDone < 0.4) return;
                       g_bindAction = action; g_bindArmed = false; g_bindNote.clear(); g_bindNoteFor = -1; g_helpFor = -2;
                   } };
            return HelpFn(std::move(r), [action]() -> std::wstring {
                if (g_bindAction == action) return L"Press the key or mouse button for it. Backspace: no key. Esc: leave it as it is.";
                if (g_bindNoteFor == action && !g_bindNote.empty()) return g_bindNote;
                return std::wstring(kHelpOf[action]) + L"  Press to change.";
            });
        };
        // v86: the moving keys together (dash and slide were only on FPS moves), the doing ones on the next page.
        Page a{ L"Keys", {} }, b{ L"More keys", {} }, w{ L"Weapon keys", {} }, o{ L"Key settings", {} };
        for (int i : { bk::kForward, bk::kBack, bk::kLeft, bk::kRight, bk::kJump, bk::kDash, bk::kSlide, bk::kFire }) a.rows.push_back(keyRow(i));
        for (int i : { bk::kAim, bk::kReload, bk::kParry, bk::kInspect, bk::kSwap, bk::kNext, bk::kPrev, bk::kFinder }) b.rows.push_back(keyRow(i));
        o.rows.push_back(HelpEach(Choice(L"Finder points to", { L"Off", L"Hidden first", L"Nearest" }, [&c] { return c.blizzard_finder; }, [&c](int i) { c.blizzard_finder = i; }),
                                  [&c] { return c.blizzard_finder; },
                                  { L"Its key does nothing.", L"Its key points to a present off the trails first, then to the others.", L"Its key points to the nearest present not yet found." }));
        o.rows.push_back(Help(Row{ L"All keys", [] { return std::wstring(L"Set back"); },
                                   [&c](int) { if (g_bindAction >= 0 || Now() - g_bindDone < 0.4) return; bk::SetDefaults(c.blizzard_keys.v); g_bindNote.clear(); } },
                              L"Every Blizzard key as it came: W A S D, Space, Left Shift, Left Ctrl, the mouse, R, E, F, Q, T, Tab and 1 to 8."));
        for (int i = bk::kGun1; i <= bk::kGun8; ++i) w.rows.push_back(keyRow(i));
        // v83: Santa's quick moves, each with its switch and its key.
        Page mv{ L"FPS moves", {} };
        mv.rows.push_back(Help(Toggle(L"Dodge dash", c.blizzard_dash), L"A short quick step the way you move, on the ground and once in the air. Nothing hurts you at its start."));
        mv.rows.push_back(Help(Toggle(L"Slide", c.blizzard_slide), L"From a run: low and fast for a moment. Thrown things and waves of snow pass over you."));
        mv.rows.push_back(Help(Toggle(L"Ledge help", c.blizzard_ledge), L"A jump that just misses an edge carries you up onto it."));
        mv.rows.push_back(HelpEach(Toggle(L"Checkpoint travel", c.blizzard_travel), [&c] { return c.blizzard_travel ? 1 : 0; },   // v127
                                   { L"The way back is on foot, as in the original game.",
                                     L"The checkpoints you have reached glow. Stand on one, and you can go to any other, or to the start, for what you missed." }));
        mv.rows.push_back(keyRow(bk::kTravel));
        p.push_back(std::move(a));
        p.push_back(std::move(b));
        p.push_back(std::move(mv));
        p.push_back(std::move(w));
        p.push_back(std::move(o));
    }
    // -- v65: the weapon's own picture. v66: three short pages; the weapon stays up behind them and shows every change --
    {
        const auto tryIt = [] {
            Row r{ L"Try it", [] { return std::wstring(L"5 seconds"); }, [](int) { g_tryAsk = true; } };
            r.visible = [] { return g_fromPause && game::InLevel(); };
            return Help(std::move(r), L"Closes the menu and lets you play for five seconds with what is set, then brings you back to this row.");
        };
        Page pg{ L"Weapon view", {} };
        struct Place { float x, y, z; };
        static const std::vector<Place> places = { { 0.f, 0.f, 0.f }, { -1.5f, 1.f, -5.f }, { 1.5f, -1.5f, 6.f } };
        pg.rows.push_back(HelpEach(Choice(L"Position", { L"Classic", L"Close", L"Far" },
                                          [&c] {
                                              for (size_t i = 0; i < places.size(); ++i)
                                                  if (std::fabs(c.blizzard_gun_x - places[i].x) < 0.1f && std::fabs(c.blizzard_gun_y - places[i].y) < 0.1f && std::fabs(c.blizzard_gun_z - places[i].z) < 0.1f) return int(i);
                                              return -1;
                                          },
                                          [&c](int i) { c.blizzard_gun_x = places[size_t(i)].x; c.blizzard_gun_y = places[size_t(i)].y; c.blizzard_gun_z = places[size_t(i)].z; }),
                                   [&c] { return std::fabs(c.blizzard_gun_z) < 0.1f ? 0 : c.blizzard_gun_z < 0.f ? 1 : 2; },
                                   { L"Where the weapon is held, as the mode came.", L"Nearer and higher: more of the weapon and of Santa's arms.", L"Further away and lower: more of the world." }));
        pg.rows.push_back(Help(Choice(L"Hand", { L"Right", L"Left" }, [&c] { return c.blizzard_left ? 1 : 0; }, [&c](int i) { c.blizzard_left = i == 1; }),
                               L"The hand the weapon is held in: the picture is mirrored."));
        pg.rows.push_back(HelpEach(Choice(L"Weapon", { L"Side", L"Centre", L"Hidden" }, [&c] { return c.blizzard_weapon; }, [&c](int i) { c.blizzard_weapon = i; }),
                                   [&c] { return c.blizzard_weapon; },
                                   { L"Hand selects which side the weapon appears on.", L"The weapon is held in the middle, as in the oldest shooters.", L"Only the crosshair. Shots are the same." }));
        const auto style = [&c] { return c.blizzard_style == 1 ? 2 : c.blizzard_style == 3 ? 1 : 0; };
        pg.rows.push_back(HelpEach(Choice(L"Weapon style", { L"Detailed", L"Simple", L"Minimal" }, style, [&c](int i) { c.blizzard_style = i == 2 ? 1 : i == 1 ? 3 : 2; }), style,
                                   { L"As if they had always been in the game, decorated for Christmas: painted panels, gold edges, fir and stars.",
                                     L"The same weapons with less decoration: plain wood and iron.",
                                     L"Slim weapons with the shapes of real ones, in Christmas colours." }));
        pg.rows.push_back(Help(Choice(L"Gloves", { L"Red", L"Brown", L"Green", L"Blue", L"Black", L"White" }, [&c] { return c.blizzard_gloves; }, [&c](int i) { c.blizzard_gloves = i; }),
                               L"The colour of Santa's gloves, with every weapon style."));
        pg.rows.push_back(Help(Toggle(L"Legs in a slide", c.blizzard_slide_legs), L"Santa's own legs and boots in front of you while you slide."));
        pg.rows.push_back(Help(Choice(L"Weapon brightness", { L"60%", L"70%", L"80%", L"90%", L"100%", L"110%" },
                                      [&c] { return std::clamp((c.blizzard_gun_light - 55) / 10, 0, 5); }, [&c](int i) { c.blizzard_gun_light = 60 + 10 * i; }),
                               L"How bright the weapons are. They also take the tone of the level: dark at night, warm at sunset."));
        pg.rows.push_back(HelpEach(Choice(L"Things in the level", { L"Always show", L"Hide behind" }, [&c] { return c.blizzard_in_world ? 1 : 0; }, [&c](int i) { c.blizzard_in_world = i == 1; }),
                                   [&c] { return c.blizzard_in_world ? 1 : 0; },
                                   { L"Weapons, boxes, marks and effects are drawn over the level, as before: seen through walls.",
                                     L"Weapons, boxes, marks and effects are hidden by walls and floors, and take the level's fog." }));
        pg.rows.push_back(tryIt());
        p.push_back(std::move(pg));

        {   // v77: what the creatures of a level do besides fighting
            Page more{ L"Blizzard creatures", {} };
            more.rows.push_back(HelpEach(Choice(L"Creatures return", { L"Off", L"On" }, [&c] { return c.blizzard_returns ? 1 : 0; }, [&c](int i) { c.blizzard_returns = i == 1; }),
                                         [&c] { return c.blizzard_returns ? 1 : 0; },
                                         { L"A creature shot stays down, also after Santa starts again from a checkpoint.",
                                           L"A creature shot is back on its path after a while, once Santa is far from it. In Nightmare: once, as a frost shade." }));
            more.rows.push_back(HelpEach(Choice(L"Extra creatures", { L"Off", L"Some", L"Many" }, [&c] { return c.blizzard_extra; }, [&c](int i) { c.blizzard_extra = i; }),
                                         [&c] { return c.blizzard_extra; },
                                         { L"Only the creatures the level has, each once.",
                                           L"Creatures you shot come back ahead of you, out of sight: more and stronger the further you are.",
                                           L"The same, more of them and sooner. Difficulty and chapter add to their number." }));
            p.push_back(std::move(more));
        }
        Page fine{ L"Fine tune", {} };
        const auto slider=[&](const wchar_t* title,float& v,core::weapon_view::Range range,float normal,const wchar_t* help){
            Row row=Number(title,v,range.low,range.high,range.step,normal?L"%.1f":L"%+.1fcm");
            row.sliderValue=&v;
            row.range=range;
            row.resetValue=normal;
            if(c.fpsShell)row.value=[title,read=row.value]{return std::wstring(title)+L" "+read();};
            fine.rows.push_back(Help(std::move(row),help));
        };
        slider(L"Side",c.blizzard_gun_x,core::weapon_view::side,0,L"Drag the gold handle or use left and right. Side has no effect in centred view.");
        slider(L"Height",c.blizzard_gun_y,core::weapon_view::height,0,L"Drag to raise or lower the weapon. The small notch marks the default.");
        slider(L"Depth",c.blizzard_gun_z,core::weapon_view::distance,0,L"Drag right to move the weapon away, left to bring it closer.");
        slider(L"Gun FOV",c.blizzard_gun_fov,core::weapon_view::lens,54,L"Field of view in degrees. Higher values show more of the arms. The world view stays the same.");
        { Row t = tryIt(); t.label = L"Try these"; fine.rows.push_back(std::move(t)); }
        Row reset{ L"Weapon view", [] { return std::wstring(L"Reset"); }, [&c](int) { const core::ModConfig d; c.blizzard_gun_x = c.blizzard_gun_y = c.blizzard_gun_z = 0.f; c.blizzard_gun_fov = d.blizzard_gun_fov; c.blizzard_left = false; } };
        fine.rows.push_back(Help(reset, L"Puts the weapon back where it came: position, lens and hand."));
        p.push_back(std::move(fine));

        {   // v68: which level Blizzard starts in (the main menu's Blizzard button). Every level is open.
            Page play{ L"Play Blizzard", {} };
            play.rows.push_back(HelpFn(Choice(L"Levels", SetNames(), [] { return SetRowOf(g_playSet); }, [](int i) { g_playSet = LevelSet(i); }), []() -> std::wstring { return SetInfo(g_playSet); }));
            play.rows.push_back(HelpFn(Row{ L"Chapter", [] { return std::to_wstring(g_playChapter + 1); }, [](int d) { const int n = ChaptersIn(g_playSet); g_playChapter = (std::min(g_playChapter, n - 1) + d + n) % n; } },
                                       []() -> std::wstring {   // v97: its name, and whether it can be played already
                                           const int id = PlayId();
                                           if (!id) return L"The chapter to start in. Every level is open.";
                                           const std::wstring how = gameplay::random_chapter::HardStatus(id);
                                           return gameplay::random_chapter::HardChapterName(id) + L". " +
                                                  (how == L"Ready" ? std::wstring(L"Every level is open.") : L"Not ready to play yet: " + how + L".");
                                       }));
            play.rows.push_back(Help(Row{ L"Level", [] { return std::to_wstring(std::min(g_playLevel, LevelsIn(PlayId()) - 1) + 1); }, [](int d) { const int n = LevelsIn(PlayId()); g_playLevel = (std::min(g_playLevel, n - 1) + d + n) % n; } },
                                     L"The level of that chapter. Further on you start with the weapons the levels before it hold, loaded."));
            Row go{ L"Start", [] { return std::wstring(); }, [](int) {
                LaunchBlizzard();
            } };
            go.button = true;
            play.rows.push_back(Help(std::move(go), L"Starts that level in the first-person mode. After it the game goes on with the next one."));
            p.push_back(std::move(play));
        }
        Page snd{ L"Blizzard sound", {} };
        const auto vol = [](const wchar_t* label, float& v, const wchar_t* text) { return Help(Number(label, v, 0.f, 1.f, 0.1f, L"%.0f%%", 100.f), text); };
        snd.rows.push_back(vol(L"All of it", c.blizzard_snd_all, L"The mode's own sounds together: shots, reloads, hits and finds. The game's own sounds and music are under Sound."));
        snd.rows.push_back(vol(L"Weapons", c.blizzard_snd_weapons, L"Shots, the knife, reloads and a weapon being drawn."));
        snd.rows.push_back(vol(L"Hits", c.blizzard_snd_hits, L"The tick of a hit, the bell of one in the head, a creature going down, bursts, and creatures warping."));
        snd.rows.push_back(vol(L"Pickups", c.blizzard_snd_pickups, L"A box of ammunition or a new weapon picked up."));
        static int sample=1;
        snd.rows.push_back(Help(Choice(L"Sample", {L"Candy Knife",L"Pistol",L"SMG",L"Rifle",L"Shotgun",L"Icicle Rifle",L"Launcher",L"Star Cannon",L"Hit",L"Head",L"Kill"}, []{return sample;}, [](int i){sample=i; shooter::Rehearse(-1);}), L"Pick a weapon or a hit, then press Play sample to hear it."));
        snd.rows.push_back(Help(Row{L"Play sample", []{return L"Listen";}, [](int){
            using namespace scit::shooter;
            if(sample>=8) { sfx::Voice(voice::kMarks,sample==8?voice::Hit:sample==9?voice::Head:voice::Kill); return; }
            shooter::Rehearse(sample); rehearsalPage=g_page;
        }, []{return true;}}, L"The weapon as you hear it in play: drawn, fired and reloaded, with the settings here."));

        p.push_back(std::move(snd));

        Page cr{ L"Crosshair", {} };
        cr.rows.push_back(HelpEach(Choice(L"Style", { L"Cross", L"Cross and point", L"Point", L"Circle", L"None" }, [&c] { return c.blizzard_cross_style; }, [&c](int i) { c.blizzard_cross_style = i; }),
                                   [&c] { return c.blizzard_cross_style; },
                                   { L"Four bars.", L"Four bars and a point in the middle, as the mode came.", L"Only a point.", L"A ring.", L"Nothing in the middle of the picture. Hits still show." }));
        cr.rows.push_back(HelpEach(Choice(L"Movement", { L"Static", L"Dynamic" }, [&c] { return c.blizzard_cross_dynamic ? 1 : 0; }, [&c](int i) { c.blizzard_cross_dynamic = i == 1; }),
                                   [&c] { return c.blizzard_cross_dynamic ? 1 : 0; },
                                   { L"Always the same, whatever he does.", L"Opens with running, jumping and firing: it shows where the next shot may fall." }));
        cr.rows.push_back(Help(Number(L"Size", c.blizzard_cross_size, 2.f, 24.f, 1.f, L"%.0f"), L"How long the bars are, or how large the point or ring."));
        cr.rows.push_back(Help(Number(L"Thickness", c.blizzard_cross_thick, 1.f, 6.f, 0.5f, L"%.1f"), L"How thick the bars or the ring are."));
        cr.rows.push_back(Help(Number(L"Gap", c.blizzard_cross_gap, 0.f, 20.f, 1.f, L"%.0f"), L"The space in the middle. Dynamic: the smallest it gets."));
        cr.rows.push_back(Help(Toggle(L"Outline", c.blizzard_cross_outline), L"A dark edge, so it shows on snow as well as on the night sky."));
        cr.rows.push_back(Help(Choice(L"Colour", { L"Cream", L"White", L"Gold", L"Green", L"Red", L"Blue" }, [&c] { return c.blizzard_cross_colour; }, [&c](int i) { c.blizzard_cross_colour = i; }),
                               L"Its colour. Green and blue stand out most on the game's reds and golds."));
        cr.rows.push_back(Help(Number(L"Opacity", c.blizzard_cross_alpha, 20.f, 100.f, 10.f, L"%.0f%%"), L"How solid it is. Lower lets the world show through."));
        p.push_back(std::move(cr));
    }

    // -- Santa (v21): one row a thing, the same in every mode. v33: Look changes nothing about how he plays, Moves does --
    {
        Page pg{ L"Look", {} };
        pg.rows.push_back(HelpEach(Choice(L"Suit finish",{L"Original",L"Rewrapped"},[&c]{return int(c.plusSuit);},[&c](int i){c.plusSuit=i!=0;}), [&c]{return int(c.plusSuit);},
                                   { L"Santa's suit as in the original game.", L"Finer cloth, fur and leather, and a smoother shape. Looks only." }));
        pg.rows.push_back(animations());
        pg.rows.push_back(HelpEach(Toggle(L"Feet on the ground", c.feet_ground), [&c] { return c.feet_ground ? 1 : 0; },
                                   { L"Santa's boots stay level, as in the original game.", L"Santa's boots fit slopes and stairs. Looks only: he moves the same." }));
        pg.rows.push_back(SuitRow(L"Suit colour"));
        pg.rows.push_back(Help(Toggle(L"Present combo", c.present_combo),
                               L"Presents picked up quickly after each other count up, with sparkles and rising jingles."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Moves", {} };
        pg.rows.push_back(HelpEach(Choice(L"Movement", { L"Original", L"A/D sidestep", L"3D analog" }, [&c] { return c.free_move ? 2 : c.key_strafe ? 1 : 0; },
                                          [&c](int i) { c.free_move = i == 2; c.key_strafe = i == 1; }),
                                   [&c] { return c.free_move ? 2 : c.key_strafe ? 1 : 0; },
                                   { L"As in the original game: left and right turn Santa, up runs.",
                                     L"For mouse and keyboard: A and D step sideways. The mouse or the left and right arrow keys turn Santa.", L"Santa runs where the stick points, at any angle and speed. Works in every game mode." }));
        pg.rows.push_back(Help(Number(L"Speed",c.santa_speed,1,1.5f,.05f,L"%.2fx"), L"How fast Santa runs."));
        pg.rows.push_back(HelpEach(Choice(L"Dash (RB/Shift)", { L"Off", L"Short + sprint", L"Long" }, [&c] { return DashNow(c); }, [&c](int i) { c.santa_dash = i ? i : core::Nightmare(c) ? 1 : 0; }),
                                   [&c] { return DashNow(c); },
                                   { L"No dash, as in the original game.", L"Tap RB / Shift for a short dash, keep holding to sprint.",
                                     L"A long burst for as long as you hold RB / Shift. Works once in the air too." }));
        Row style = HelpEach(Choice(L"Dash style", { L"Hop", L"Ground" }, [&c] { return c.santa_dash_style; }, [&c](int i) { c.santa_dash_style = i; }),
                             [&c] { return c.santa_dash_style; },
                             { L"A dash from the ground starts with a jump. In the air and locked on it stays level.", L"A dash from the ground glides along it. Jump yourself to take the speed along." });
        pg.rows.push_back(Needs(style, [&c] { return DashNow(c) != 0; }, L"Only counts when the Dash is on."));
        pg.rows.push_back(HelpEach(Choice(L"Ledges", { L"Off", L"Grab + climb", L"Full" }, [&c] { return c.santa_ledge; }, [&c](int i) { c.santa_ledge = i; }),
                                   [&c] { return c.santa_ledge; },
                                   { L"Santa can't hold on to ledges, as in the original game.", L"Santa catches a ledge he just misses and pulls himself up.",
                                     L"Also: move along the edge, leap off it, climb low blocks and catch the edge you walk off." }));
        Row sack{ L"Sack (X/F)",
                  [&c] { static const wchar_t* n[] = { L"Off", L"Swipes", L"Swings + spin" }; return std::wstring(n[SackNow(c)]); },
                  [&c](int dir) { c.santa_sack = SackGiven(c) ? (SackNow(c) == 1 ? 2 : 1) : Wrap(c.santa_sack + dir, 3); } };
        pg.rows.push_back(HelpFn(sack, [&c] {
            static const wchar_t* t[] = { L"Santa can't swing his sack, as in the original game.", L"X / F: two quick swings, and a spin in the air.",
                                          L"X / F: three wide swings in a row that reach further, and a spin in the air." };
            return std::wstring(t[SackNow(c)]) + (SackGiven(c) ? L" This game mode needs the sack, so it can't be off." : L"");
        }));
        p.push_back(std::move(pg));
    }

    // -- Creatures (v20) --
    {
        Page pg{ L"Behaviour", {} };
        pg.rows.push_back(Help(Toggle(L"Bounce kills", c.stomp_kills), L"Jumping on a creature defeats it and bounces Santa up."));
        pg.rows.push_back(HelpFn(Choice(L"Fighting", { L"Calm", L"Normal", L"Fierce" }, [&c] { return c.creature_fight; }, [&c](int i) { c.creature_fight = i; }), [&c] {
            return std::wstring(c.creature_fight == 0 ? L"Creatures keep to their own paths." :
                                c.creature_fight == 1 ? L"The ones on foot chase Santa and strike once after a warning." :
                                SackNow(c) ? (c.game_mode == 4 ? L"Watch the ornament. Swing (X / F) on the gold star to parry. Hit again while stars circle for double damage."
                                                     : L"They charge and strike in a row. Swing (X / F) at the bright flash to parry. The next hit counts double.")
                                           : L"They charge and strike in a row. Parrying needs the Sack: turn it on under Santa > Moves."); }));
        Row where = HelpEach(Choice(L"Where", { L"In Adventure", L"Every mode" }, [&c] { return c.creature_where; }, [&c](int i) { c.creature_where = i; }),
                             [&c] { return c.creature_where; },
                             { L"Creatures fight only in the Adventure mode.", L"Creatures fight in every mode. Without hearts a touch costs a life. Not in online co-op." });
        pg.rows.push_back(Needs(where, [&c] { return c.creature_fight != 0; }, L"Only counts when Fighting isn't Calm."));
        const auto fights = [&c] { return core::ResolveCreatures(c, false).fights; };
        const wchar_t* why = L"Only counts when creatures fight: set Difficulty to Normal or higher.";
        Row high = HelpEach(Choice(L"Out of reach", { L"Wait", L"Jump", L"Throw", L"Both" }, [&c] { return c.creature_reach; }, [&c](int i) { c.creature_reach = i; }),
                            [&c] { return c.creature_reach; },
                            { L"If they can't get to Santa, they wait and go home.", L"If they can't walk to Santa, they leap up to him or down after him.",
                              L"If they can't get to Santa, they throw snowballs. A well-timed swing (X / F) sends one back.",
                              L"If they can't walk to Santa, they leap after him or throw snowballs. A well-timed swing (X / F) sends one back." });
        pg.rows.push_back(Needs(high, fights, why));
        Row sight = Help(Choice(L"Sight", { L"Near (6 m)", L"Normal (9 m)", L"Far (13 m)" }, [&c] { return c.creature_sight; }, [&c](int i) { c.creature_sight = i; }),
                         L"How far they see ahead. Close by they also hear him on every side: walk slowly with the stick to be quiet.");
        pg.rows.push_back(Needs(sight, fights, why));
        for (size_t i = 1; i < pg.rows.size(); ++i) LockCreatures(pg.rows[i]);   // all but Bounce kills
        p.push_back(std::move(pg));
    }
    {   // v37: how strong they are, one by one; v40: at once = Difficulty on the first page
        Page pg{ L"Strength", {} };
        const auto fights = [&c] { return core::ResolveCreatures(c, false).fights; };
        const wchar_t* why = L"Only counts when creatures fight: set Difficulty to Normal or higher.";
        pg.rows.push_back(Help(Number(L"Creature speed",c.creature_speed,1,1.75f,.05f,L"%.2fx"),
                               L"How fast creatures are, in every mode. Not in online co-op."));
        Row quick = HelpEach(Choice(L"Reactions", { L"Normal", L"Quick", L"Very quick" }, [&c] { return c.creature_quick; }, [&c](int i) { c.creature_quick = i; }),
                             [&c] { return c.creature_quick; },
                             { L"They warn before every strike, rest after it and leap up to 2.5 m high.", L"Shorter warnings and rests, and they leap up to 3.5 m high.", L"Hardly a warning, hardly a rest, and they leap up to 4.5 m high." });
        pg.rows.push_back(Needs(quick, fights, why));
        static const std::vector<int> count = { 1, 2, 0 };
        Row many = Help(Choice(L"Attackers at once", { L"One", L"Two", L"All" }, [&c] { return IndexOf(count, c.creature_attackers); },
                               [&c](int i) { c.creature_attackers = count[size_t(i)]; }),
                        L"How many strike at the same time. The others wait a few steps away.");
        pg.rows.push_back(Needs(many, fights, why));
        Row rush = HelpFn(Choice(L"Rush", { L"Off", L"Sometimes", L"Often" }, [&c] { return c.creature_rush; }, [&c](int i) { c.creature_rush = i; }), [&c]() -> std::wstring {
            if (!c.creature_rush) return L"Creatures don't run at Santa from afar.";
            return std::wstring(L"They run at Santa and throw him far, also off ledges. Dodge late, or ") +
                   (SackNow(c) ? L"parry: swing (X / F) at the bright flash." : L"parry. That needs the Sack: turn it on under Santa > Moves.");
        });
        pg.rows.push_back(Needs(rush, fights, why));
        pg.rows.push_back(Needs(Help(Choice(L"Own attacks", { L"Off", L"On" }, [&c] { return c.creature_attacks; }, [&c](int i) { c.creature_attacks = i; }),
                               L"Each kind attacks in its own way: a troll's ring of snow to jump, icicles and spines to step away from. A hit counts like a touch."), fights, why));
        pg.rows.push_back(HelpEach(Choice(L"Knockback", { L"Stops at edges", L"Off ledges", L"Far" }, [&c] { return c.creature_knock; }, [&c](int i) { c.creature_knock = i; }),
                                   [&c] { return c.creature_knock; },
                                   { L"In Adventure a hit pushes Santa back, but never over an edge.",
                                     L"A hit throws Santa back, also off a ledge. Without hearts the hit itself costs no life, only the fall does.",
                                     L"A hit throws Santa far, a charge even further. Without hearts the hit itself costs no life, only the fall does." }));
        pg.rows.push_back(Needs(Help(Choice(L"Damage", { L"One heart", L"Two hearts" }, [&c] { return c.creature_damage - 1; }, [&c](int i) { c.creature_damage = i + 1; }),
                               L"What a creature's hit costs in the Adventure mode."), [&c] { return c.game_mode == 4; }, L"Only counts in the Adventure mode, where Santa has hearts."));
        static const std::vector<int> tough = { 0, 1, 2 };
        pg.rows.push_back(Help(Choice(L"Toughness", { L"Original", L"+1 hit", L"+2 hits" }, [&c] { return IndexOf(tough, c.creature_tough); },
                                      [&c](int i) { c.creature_tough = i; }),
                               L"How many more hits it takes to defeat a creature, in every mode. Not in online co-op."));
        for (Row& row : pg.rows) LockCreatures(row);
        p.push_back(std::move(pg));
    }

    // -- Helpers --
    {
        Page pg{ L"Helpers", {} };
        pg.rows.push_back(Help(FinderRow(c), L"Hold LB / Tab for an arrow to the next present."));
        pg.rows.push_back(Help(Toggle(L"Checkpoint travel", c.checkpoint_travel), L"At a checkpoint, press Y / E to travel to any checkpoint you have reached."));
        pg.rows.push_back(Help(Toggle(L"Pit rescue", c.pit_rescue), L"Falling into a pit puts Santa back on the last safe ground. Off in Time Attack."));
        static const std::vector<int> buf = { 0, 80, 120, 160, 200 };
        pg.rows.push_back(Help(Choice(L"Jump buffer", { L"Off", L"80 ms", L"120 ms", L"160 ms", L"200 ms" },
                                      [&c] { return c.jump_buffering ? IndexOf(buf, c.jump_buffer_ms) : 0; },
                                      [&c](int i) { c.jump_buffering = i > 0; if (i > 0) c.jump_buffer_ms = buf[size_t(i)]; }),
                               L"A jump pressed just before landing still happens."));
        static const std::vector<int> coyote = { 0, 150, 200, 250, 300 };
        pg.rows.push_back(Help(Choice(L"Ledge jump time", { L"Original", L"150 ms", L"200 ms", L"250 ms", L"300 ms" },
                                      [&c] { return c.coyote_time_override ? IndexOf(coyote, c.coyote_time_ms) : 0; },
                                      [&c](int i) { c.coyote_time_override = i > 0; if (i > 0) c.coyote_time_ms = coyote[size_t(i)]; }),
                               L"How long after running off a ledge Santa can still jump."));
        pg.rows.push_back(Help(Scale(L"Air control", c.air_control_scale, 0.5f, 2.f, 0.25f), L"How much Santa can steer in the air."));
        pg.rows.push_back(Help(Toggle(L"Infinite lives", c.infinite_lives), L"Falling or getting hurt never ends the game."));
        pg.rows.push_back(Needs(Help(Toggle(L"Race your best run", c.ta_ghost), L"Shows where your best Time Attack run was at this moment."),   // v10
                                [&c] { return c.game_mode == 3; }, L"Only counts in Time Attack."));
        p.push_back(std::move(pg));
    }

    // -- Extra moves (page 3 of Santa) --
    {
        Page pg{ L"Extra moves", {} };
        pg.rows.push_back(HelpEach(Choice(L"Bunny hop", { L"Off", L"Keep speed", L"Build speed" }, [&c] { return c.exp_bunny_hop; }, [&c](int i) { c.exp_bunny_hop = i; }),
                                   [&c] { return c.exp_bunny_hop; },
                                   { L"A jump right after landing is a normal jump.", L"Jumping again right as Santa lands keeps his speed.",
                                     L"Jumping again right as Santa lands makes him faster each time." }));
        pg.rows.push_back(Help(Toggle(L"Wall jump + slide", c.exp_wall_jump), L"Slide down walls and jump off them."));
        pg.rows.push_back(Help(Toggle(L"Wall run", c.exp_wall_run), L"Run along walls for a short way."));
        pg.rows.push_back(Help(Toggle(L"Ground pound (B/Ctrl)", c.exp_ground_pound), L"Slam down from the air."));
        pg.rows.push_back(Help(Toggle(L"Belly slide (B/Ctrl)", c.exp_slide), L"Slide on Santa's belly while running."));
        pg.rows.push_back(Help(Toggle(L"Glide (hold jump)", c.exp_glide), L"Hold jump while falling to float down slowly."));
        pg.rows.push_back(HelpEach(Choice(L"Low gravity", { L"Off", L"Moon", L"Floaty" }, [&c] { return c.exp_low_gravity; }, [&c](int i) { c.exp_low_gravity = i; }),
                                   [&c] { return c.exp_low_gravity; },
                                   { L"Santa falls as in the original game.", L"Much higher and longer jumps.", L"Slightly higher and longer jumps." }));
        Row super = Help(Toggle(L"Super bounce", c.exp_super_bounce), L"Press jump just as you bounce on a creature to fly much higher.");
        super.visible = [&c] { return c.stomp_kills || (c.game_mode != 0 && c.game_mode != 3); };   // the modes that always have bounce kills
        pg.rows.push_back(super);
        p.push_back(std::move(pg));
    }

    // -- Camera & controls --
    {
        Page pg{ L"Camera", {} };
        pg.rows.push_back(ViewRow(c));
        if (!core::kDefinitive) {   // (that edition has its own: definitive_pages.inc)
            Row turn = HelpEach(Choice(L"Camera control", { kCameraNames[0], kCameraNames[1] }, [&c] { return c.camera_free ? 1 : 0; }, [&c](int i) { c.camera_free = i == 1; }), [&c] { return c.camera_free ? 1 : 0; },
                                { L"The original camera: behind Santa, at one height. With Modern controls you can turn it sideways.", L"Turn the camera all round Santa, and up and down, with the mouse or the right stick. The middle mouse button or R3 puts it behind him again." });
            turn.visible = [&c] { return !c.first_person; };
            pg.rows.push_back(std::move(turn));
            static const float kBackAt[4] = { 0.f, 0.5f, 1.f, 2.f };
            const auto back = [&c] { for (int i = 0; i < 4; ++i) if (std::fabs(c.camera_follow - kBackAt[i]) < 0.02f) return i; return -1; };
            Row ret = Help(Choice(L"Return behind Santa", { L"Off", L"Slow", L"Normal", L"Fast" }, back, [&c](int i) { c.camera_follow = kBackAt[i]; }),
                           L"How fast the camera comes back behind a running Santa. With tank controls it always does.");
            ret.visible = [&c] { return !c.first_person && (c.camera_free || c.free_move); };
            pg.rows.push_back(std::move(ret));
        }
        pg.rows.push_back(Help(FovRow(c), L"How wide the camera sees."));
        pg.rows.push_back(Help(Scale(L"Distance", c.camera_distance, 0.6f, 1.6f, 0.1f), L"How far the camera stays behind Santa."));
        pg.rows.push_back(Help(Scale(L"Height", c.camera_height, 0.5f, 2.f, 0.1f), L"How high the camera sits."));
        static const std::vector<float> smooth = { 0.f, 0.33f, 0.66f, 1.f };
        pg.rows.push_back(Help(Choice(L"Smooth follow", { L"Off", L"Light", L"Medium", L"Strong" },
                                      [&c] {
                                          for (size_t i = 0; i < smooth.size(); ++i) if (std::fabs(c.camera_smoothing - smooth[i]) < 0.02f) return int(i);
                                          return -1;
                                      },
                                      [&c](int i) { c.camera_smoothing = smooth[size_t(i)]; }),
                               L"The camera eases after Santa instead of following every step."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Controls", {} };
        pg.rows.push_back(Help(Number(L"Move deadzone", c.left_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.0f%%", 100.f), L"How far the left stick moves before Santa does."));
        pg.rows.push_back(Help(Number(L"Camera deadzone", c.right_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.0f%%", 100.f), L"How far the right stick moves before the camera does."));
        pg.rows.push_back(Help(Number(L"Camera stick speed", c.right_stick_sensitivity, 0.5f, 2.5f, 0.25f, L"%.2fx"), L"How fast the right stick turns the camera."));
        pg.rows.push_back(Help(Toggle(L"Invert camera X", c.invert_camera_x), L"Turns the camera the other way left and right."));
        pg.rows.push_back(Help(Toggle(L"Invert camera Y", c.invert_camera_y), L"Turns the camera the other way up and down."));
        pg.rows.push_back(Help(Number(L"Mouse speed", c.mouse_sensitivity, 0.25f, 3.f, 0.25f, L"%.2fx"), L"How fast the mouse turns the camera."));
        pg.rows.push_back(Help(Number(L"Vibration", c.rumble_scale, 0.f, 1.f, 0.25f, L"%.0f%%", 100.f), L"How strongly the controller shakes. 0%: never."));
        static const std::vector<std::string> keys = { "", "F5", "F6", "F7", "F8", "BACKSPACE" };
        pg.rows.push_back(Help(Choice(L"Restart key", { L"Off", L"F5", L"F6", L"F7", L"F8", L"Backspace" },
                                      [&c] { return c.quick_restart_enabled ? IndexOf(keys, c.quick_restart_key) : 0; },
                                      [&c](int i) { c.quick_restart_enabled = i > 0; if (i > 0) c.quick_restart_key = keys[size_t(i)]; }),
                               L"A keyboard key that restarts the level at once."));
        p.push_back(std::move(pg));
    }

    // -- Screen & HUD --
    {
        Page pg{ L"Display", {} };
        Row mode = Choice(L"Window", { L"Original", L"Fullscreen", L"Borderless", L"Windowed" },
                          [&c] {
                              switch (c.window_mode) {
                              case core::WindowMode::Vanilla: return 0;
                              case core::WindowMode::Exclusive: return 1;
                              case core::WindowMode::Borderless: return 2;
                              default: return 3;
                              }
                          },
                          [&c](int i) {
                              static const core::WindowMode m[] = { core::WindowMode::Vanilla, core::WindowMode::Exclusive,
                                                                    core::WindowMode::Borderless, core::WindowMode::Windowed };
                              c.window_mode = m[i];
                          });
        mode.display = true;
        pg.rows.push_back(Help(mode, L"How the game shows on your screen. Changes apply in a moment."));

        static const std::vector<std::pair<int, int>> sizes = { { 0, 0 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
        Row size = Choice(L"Window size", { L"Original", L"1280 x 720", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" },
                          [&c] { return IndexOf(sizes, std::make_pair(c.width, c.height)); },
                          [&c](int i) { c.width = sizes[size_t(i)].first; c.height = sizes[size_t(i)].second; });
        size.display = true;
        size.visible = [&c] { return c.window_mode == core::WindowMode::Windowed; };
        pg.rows.push_back(Help(size, L"The size of the game's window."));

        Row mon{ L"Monitor",
                 [&c] { return Fmt(L"Monitor %.0f", double(c.monitor_index + 1)); },
                 [&c](int dir) {
                     const int n = std::max<int>(1, int(display::DisplayManager::Instance().GetMonitors().size()));
                     c.monitor_index = Wrap(c.monitor_index + dir, n);
                 },
                 [&c] { return c.window_mode != core::WindowMode::Vanilla && display::DisplayManager::Instance().GetMonitors().size() > 1; } };
        mon.display = true;
        pg.rows.push_back(Help(mon, L"Which screen the game uses."));

        Row vs = Choice(L"Vertical sync", { L"Original", L"On", L"Off" },
                        [&c] { return c.vsync == core::VSyncMode::Vanilla ? 0 : c.vsync == core::VSyncMode::On ? 1 : 2; },
                        [&c](int i) { c.vsync = i == 0 ? core::VSyncMode::Vanilla : i == 1 ? core::VSyncMode::On : core::VSyncMode::Off; });
        vs.display = true;
        pg.rows.push_back(Help(vs, L"Waits for the screen's refresh: no tearing, a little more delay."));

        static const std::vector<int> fps = core::kDefinitive ? std::vector<int>{ 30, 60, 75, 90, 120, 144 } : std::vector<int>{ 0, 30, 60, 75, 90, 120, 144 };   // (presets::Definitive)
        std::vector<std::wstring> names;
        for (int f : fps) names.push_back(f ? std::to_wstring(f) + L" fps" : L"Off");
        pg.rows.push_back(Help(Choice(L"Frame rate limit", names,
                                      [&c] { return IndexOf(fps, c.fps_limit); }, [&c](int i) { c.fps_limit = fps[size_t(i)]; }),
                               L"The most frames per second the game draws."));
        static const std::vector<int> aniso = { -1, 2, 4, 8, 16 };
        pg.rows.push_back(Help(Choice(L"Texture filtering", { L"Original", L"2x", L"4x", L"8x", L"16x" },
                                      [&c] { return IndexOf(aniso, c.anisotropy); }, [&c](int i) { c.anisotropy = aniso[size_t(i)]; }),
                               L"Sharper ground and walls at a distance."));
        pg.rows.push_back(WorldLookRow(c));   // v90: the World look (its details: Scenery); v97: not in the Combined lists, Visuals & World has it
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"On-screen info", {} };
        pg.rows.push_back(Help(Choice(L"Mod info position", { L"Top left", L"Top right", L"Bottom left", L"Bottom right" },
                                      [&c] { return c.hud_corner; }, [&c](int i) { c.hud_corner = i; }),
                               L"Where the mod's own counters sit on screen."));
        pg.rows.push_back(Help(Toggle(L"Presents left", c.present_tracker), L"How many presents are still hidden in the level."));
        Row cues = Toggle(L"Lock-on cues", c.lock_cues);
        pg.rows.push_back(Needs(Help(cues, L"Marks the creature you would lock onto, and the pointer warns in red."), [&c] { return core::AdventureLike(c.game_mode); },
                                L"Only counts in Adventure and Nightmare, which have the lock-on."));
        pg.rows.push_back(Help(Toggle(L"Level timer", c.practice_mode), L"A clock for the current level."));
        pg.rows.push_back(Help(Toggle(L"FPS counter", c.show_fps_counter), L"Frames per second."));
        pg.rows.push_back(Help(Toggle(L"Frame time graph", c.show_frametime_graph), L"A small graph of how smoothly frames arrive."));
        pg.rows.push_back(Help(Toggle(L"Ranks", c.ranks), L"S to D at the exit and under the levels. Off: Time Attack shows only the time. Your bests are kept either way."));
        pg.rows.push_back(Help(Choice(L"Chapter colours", { L"Original", L"Own" }, [&c] { return c.chapter_tone ? 1 : 0; }, [&c](int i) { c.chapter_tone = i == 1; }),
                               L"The light, sky and fog of the extra chapters. Shows when a level starts."));
        p.push_back(std::move(pg));
    }

    // -- Sound (on top of the game's own Music / Effects volumes) --
    {
        Page pg{ L"Sound", {} };
        Row track = Choice(L"Soundtrack",
                           { L"Original OST", L"Classic 2002 OST", L"Classic + Original", L"Christmas MIDI", L"Everything", L"Custom folder",
                             L"Starlight", L"Nocturne", L"Fireside" },
                           [&c] { return c.music_source; },
                           [&c](int i) { audio::music::EndPreview(); c.music_source = i; });
        auto empty = [&c] { return c.music_source != 0 && audio::music::TrackCount(c.music_source) == 0; };
        track.dynLabel = [empty] { return std::wstring(empty() ? L"Soundtrack: no files" : L"Soundtrack"); };
        track.help = [&c, empty]() -> std::wstring {
            if (!empty() && audio::music::IsCuratedCarol(c.music_source)) return c.music_source == 6 ? kCarolsHelp : c.music_source == 7 ? kWinterHelp : kFiresideHelp;
            if (!empty() && c.music_source == 0) return L"The Steam game's shipped soundtrack.";
            if (!empty() && c.music_source == 1) return L"The original 2002 game soundtrack  (" + std::to_wstring(audio::music::TrackCount(1)) + L" tracks).";
            if (!empty()) return L"Plays in menus and levels. Tracks resume where they stopped  (" + std::to_wstring(audio::music::TrackCount(c.music_source)) + L" tracks).";
            if (c.music_source >= 6) return kCarolsMissing;
            const wchar_t* folder = c.music_source == 3 ? L"scit-music\\midi" : c.music_source == 5 ? L"scit-music\\custom" : c.music_source == 4 ? L"scit-music" : L"scit-music\\classic";
            return L"No files yet. \"Add my music\" in the mod's installer brings them in, or put them in " + std::wstring(folder) + L" yourself.";
        };
        pg.rows.push_back(track);
        Row shuffle = Help(Toggle(L"Shuffle music", c.music_shuffle), L"Plays the soundtrack in random order.");
        shuffle.visible = [&c] { return c.music_source >= 2 && c.music_source <= 5; };
        pg.rows.push_back(shuffle);
        Row midiBoost{ L"MIDI loudness",
                       [&c] { return Fmt(L"%.0f%%", c.music_midi_boost * 100.f); },
                       [&c](int dir) { c.music_midi_boost = std::clamp(std::round((c.music_midi_boost + 0.1f * float(dir)) * 10.f) / 10.f, 0.5f, 2.0f); } };
        midiBoost.visible = [&c] { return c.music_source >= 3; };
        midiBoost.help = [] { return std::wstring(L"How loud the MIDI music plays. 100% is as loud as the other soundtracks."); };
        pg.rows.push_back(midiBoost);
        Row preview{ L"Preview track",
                     [] {
                         int at = 0, total = 0;
                         if (audio::music::PreviewIndex(at, total)) return std::to_wstring(at + 1) + L" / " + std::to_wstring(total);
                         return std::wstring(L"Prev / Next");
                     },
                     [](int dir) { audio::music::Browse(dir); },
                     [&c] { return c.music_source != 0; } };
        preview.help = [] { return audio::music::TrackContext() + L": " + audio::music::TrackTitle() + L"  (left / right to audition)"; };
        pg.rows.push_back(preview);
        Row stopPrev{ L"Stop preview", [] { return std::wstring(L"Back to place"); }, [](int) { audio::music::EndPreview(); }, [] { return audio::music::IsPreviewing(); } };
        stopPrev.action = true;
        stopPrev.help = [] { return std::wstring(L"Returns to the track mapped to this menu or level."); };
        pg.rows.push_back(stopPrev);
        Row restart{ L"Restart track", [] { return std::wstring(L"From 0:00"); }, [](int) { audio::music::RestartTrack(); }, [&c] { return c.music_source != 0; } };
        restart.action = true;
        restart.help = [] { return std::wstring(L"Starts the current track again from the beginning."); };
        pg.rows.push_back(restart);
        Row nowPlaying{ L"Playing",
                        [] {
                            auto t = audio::music::TrackTitle();
                            return t.size() > 26 ? t.substr(0, 25) + L"…" : t;
                        },
                        [](int) {} };
        nowPlaying.help = [] { return audio::music::TrackContext() + L": " + audio::music::TrackTitle(); };
        pg.rows.push_back(nowPlaying);
        pg.rows.push_back(Help(Toggle(L"Mute music", c.music_mute), L"Mutes all music without changing your Music volume slider."));
        pg.rows.push_back(Help(Volume(L"Effects", c.fx_volume), L"On top of the game's own volume settings."));
        pg.rows.push_back(Help(Volume(L"Music", c.music_volume), L"On top of the game's own volume settings."));
        pg.rows.push_back(Help(Volume(L"Ambience", c.ambient_volume), L"Wind, fire and other background sounds."));
        pg.rows.push_back(Help(Volume(L"Voices", c.voices_volume), L"Santa's and the creatures' voices."));
        pg.rows.push_back(Help(Volume(L"Menu sounds", c.interface_volume), L"Clicks in the menus."));
        pg.live = true;
        p.push_back(std::move(pg));
    }

    // -- Co-op (v11; v13: the Rust core): the Steam friends playing the game right now --
    {
        Page pg{ L"Co-op", {}, true };
        namespace co = gameplay::coop;
        pg.rows.push_back(HelpFn(Row{ L"Status", [] { return co::StatusText(); }, [](int) {} }, [] {
            return std::wstring(co::Active() ? L"The one who invited leads; the other follows them into each level."
                                             : L"Beta. Invite a friend or let them join you. Both need this mod, version " +
                                                   [] { const std::string v = core::VersionText(); return std::wstring(v.begin(), v.end()); }() + L".");
        }));
        // v16: Steam's own friend picker.
        Row steamInvite{ L"Invite through Steam", [] { return std::wstring(L"Open Steam"); }, [](int) { co::SteamInvite(); },
                         [] { return co::CanSteamInvite(); } };
        pg.rows.push_back(Help(steamInvite, L"Your friend gets a Steam invite. It starts the game for them and joins you."));
        Row noOverlay{ L"Invite through Steam", [] { return std::wstring(L"Overlay is off"); }, [](int) {},
                       [] { return co::Available() && !co::Local() && !co::Active() && !co::CanSteamInvite(); } };
        pg.rows.push_back(Help(noOverlay, L"Turn on the Steam overlay to invite from here. Or your friend picks Join Game on you in their Steam friends list."));
        Row choose{ L"Choose a level", [] { return std::wstring(L"For both of you"); }, [](int) { CoopChoose(); }, [] { return CanChooseForBoth(); } };
        choose.action = true;
        pg.rows.push_back(Help(choose, L"Everyone here? Pick a level and start it: your friend's game follows."));
        Row wait{ L"Choose a level", [] { return std::wstring(L"Your friend picks"); }, [](int) {}, [] { return co::Active() && !co::Leading() && !game::InLevel(); } };
        pg.rows.push_back(Help(wait, L"Nothing to do: when they start a level, your game goes there too."));
        Row open = Toggle(L"Friends can join", c.coop_open);
        open.visible = [] { return co::Available() && !co::Local() && !co::Active(); };
        pg.rows.push_back(Help(open, L"Friends can pick Join Game on you in Steam while you play alone."));
        for (int i = 0; i < 5; ++i) {
            Row r{ L"", [i] { return co::FriendAction(i); }, [i](int) { co::PickFriend(i); }, [i] { return co::Local() && i < co::FriendCount(); } };   // (two copies on this PC: there is no Steam to invite with)
            r.dynLabel = [i] { return co::FriendName(i) + (co::FriendInGame(i) && !co::Local() ? L"  (in game)" : L""); };
            r.help = [i] {
                return std::wstring(L"Another copy of the game on this PC.");
            };
            pg.rows.push_back(r);
        }
        Row none{ L"Friends", [] { return std::wstring(L"None yet"); }, [](int) {},
                  [] { return co::Local() && !co::Active() && co::FriendCount() == 0 && co::Available(); } };
        pg.rows.push_back(HelpFn(none, [] {
            return std::wstring(L"Start the game a second time to play together on this PC.");
        }));
        Row go{ L"Go to your partner", [] { return std::wstring(L"Travel now"); }, [](int) { co::GoToPartner(); },
                [] { return co::CanGoToPartner(); } };
        go.action = true;
        pg.rows.push_back(Help(go, L"Jump to where your partner is in this level."));
        Row leave{ L"Stop playing together", [] { return std::wstring(co::SessionState() == 3 ? L"Leave" : L"Cancel"); },
                   [](int) { co::Leave(); }, [] { return co::CanLeave(); } };
        leave.dynLabel = [] {
            const int st = co::SessionState();
            return std::wstring(st == 1 ? L"Invite pending" : st == 2 ? L"Joining" : L"Stop playing together");
        };
        leave.help = [] {
            return std::wstring(co::SessionState() == 3 ? L"Ends the session; you both keep playing on your own." : L"Stops waiting for your friend.");
        };
        pg.rows.push_back(leave);
        p.push_back(std::move(pg));
    }

    // -- What works together (v38) --
    {
        Page pg{ L"Together", {} };
        const auto say = [&pg](const wchar_t* label, const wchar_t* value, const wchar_t* text) {
            pg.rows.push_back(Help(Row{ label, [value] { return std::wstring(value); }, [](int) {} }, text));
        };
        say(L"Presents, lives", L"Shared", L"Presents, checkpoints, defeated creatures and lives count for both.");
        say(L"Moves and looks", L"Your own", L"Dash, sack, ledges, animations, 3D movement, camera, suit and music: each player's own settings.");
        say(L"Levels", L"All of them", L"The original levels, and the extra chapters that are ready on both PCs.");
        say(L"Game mode", L"Original Game", L"Every other mode pauses while you play together.");
        if (core::kDefinitive) say(L"Creatures", L"The same", L"They are in the same places in both games.");
        else say(L"Creatures", L"The leader's", L"How they act, how fast and how strong they are. Each one goes after one of you at a time.");
        say(L"Ranks and bests", L"Team rank only", L"Nothing is saved as a best. The Team style has a rank of its own.");
        p.push_back(std::move(pg));
    }

    // -- Co-op style (v18): the leader's settings count for both; the partner sees them --
    {
        Page pg{ L"Co-op style", {}, true };
        namespace co = gameplay::coop;
        auto rules = [&c] {
            return co::Leading() ? co::MyRules(c) : co::TeamNow().rules;
        };
        auto help = [](Row r, const wchar_t* text) {
            std::wstring t = text;
            r.help = [t] { return co::Leading() ? t : std::wstring(L"Your partner leads and picks this for both of you."); };
            return r;
        };
        auto onlyTeam = [rules] { return rules().team != 0; };
        pg.rows.push_back(help(Row{ L"Co-op style", [rules] { return std::wstring(rules().team ? L"Team" : L"Standard"); },
                                    [&c](int) { if (co::Leading()) c.coop_style = c.coop_style == 1 ? 0 : 1; } },
                               L"Standard: the normal game, shared. Team: moves and goals made for two. The leader's choice counts for both."));
        Row bubble{ L"Bubble", [rules]() -> std::wstring {
                        const ScRules r = rules();
                        return r.bubble == 0 ? L"Off" : r.bubble == 2 ? L"Unlimited" : std::to_wstring(int(r.limit)) + L" per level";
                    },
                    [&c](int dir) { if (co::Leading()) c.coop_bubble = Wrap(c.coop_bubble + dir, 3); }, onlyTeam };
        pg.rows.push_back(help(bubble, L"A fall or a hit puts you in a bubble until your partner touches it. Off: it costs a life, as usual."));
        auto sw = [&](const wchar_t* label, uint8_t ScRules::*now, bool core::ModConfig::*set, const wchar_t* text) {
            pg.rows.push_back(help(Row{ label, [rules, now] { return OnOff(rules().*now != 0); },
                                        [&c, set](int) { if (co::Leading()) c.*set = !(c.*set); }, onlyTeam }, text));
        };
        sw(L"Head bounce", &ScRules::bounce, &core::ModConfig::coop_bounce, L"Land on your partner's head to jump higher. Hold jump for even more.");
        sw(L"Twin presents", &ScRules::twins, &core::ModConfig::coop_twins, L"Three sparkling presents a level open only when you are both there. All three give a life.");
        sw(L"Exit waits for both", &ScRules::exit, &core::ModConfig::coop_exit, L"The level ends when you are both at the exit. Off: the first one there ends it for both.");
        sw(L"Shared combo", &ScRules::combo, &core::ModConfig::coop_combo, L"Presents picked up quickly by either of you count up together.");
        sw(L"Team rank", &ScRules::rank, &core::ModConfig::coop_rank, L"S to D at the exit, from your presents. Both being down costs a step.");
        Row reset{ L"Default rules", [] { return std::wstring(L"Reset"); }, [&c](int) { if (co::Leading()) c.ResetTeamRules(); }, onlyTeam };
        pg.rows.push_back(help(reset, L"Puts the rules above back to how they came."));
        p.push_back(std::move(pg));
    }

    if(c.fpsShell) return FpsPages(p,c);
    Page preview{L"Preview",{}};
    preview.rows.push_back(Help(Choice(L"Action",{L"Idle",L"Walk",L"Run",L"Sprint",L"Jump",L"Landing",L"Sack swing"},
        []{return previewAction;},[](int i){previewAction=i;}),L"Change the action to try a different pose. No gameplay settings change."));
    preview.rows.push_back(Help(Choice(L"Angle",{L"Front",L"Quarter",L"Side",L"Back",L"Rotate"},
        []{return previewAngle;},[](int i){previewAngle=i;}),L"Turn Santa to inspect the suit and movement."));
    preview.rows.push_back(Help(Choice(L"Finish",{L"Original",L"Rewrapped"},[&c]{return int(c.plusSuit);},[&c](int i){c.plusSuit=i!=0;}),
        L"Compare the two models. Changes also apply in the game."));
    p.push_back(std::move(preview));
    auto shared=FpsPages(p,c);
    for(auto& s:shared){
        if(!wcscmp(s.name,L"Display")){
            for(auto& pg:p)if(!wcscmp(pg.name,L"Display")) pg=std::move(s);
        }else if(s.group==9)p.push_back(std::move(s));
    }
    for(auto& pg:p)if(!wcscmp(pg.name,L"Mod Options")){
        auto& rows=pg.rows;
        rows.erase(rows.begin()+2,rows.begin()+4);
        rows.erase(rows.begin()+3,rows.end());
        for(auto& src:p)if(!wcscmp(src.name,L"Play"))rows.insert(rows.begin()+2,src.rows[1]);
        if(Combined()){   // v91: Co-op was a category of Platform Mode's list, which is gone
            Row coop{L"Co-op",[]{return std::wstring();},[](int){}};
            coop.dynLabel=[]{return std::wstring(gameplay::coop::Active()?L"Co-op (playing)":L"Co-op");};
            coop.button=true;
            coop.open=[]{g_coopFromFirst=true;OpenGroup(kCoopGroup);};
            rows.push_back(Help(std::move(coop),L"Beta: play together with a Steam friend who has the game and this mod."));
        }
        Row original{L"Original options",[]{return std::wstring();},[](int){}};
        original.button=true;
        original.help=[]{return std::wstring(L"Open the original game options.");};
        original.open=[]{Close(true);ReadOriginalMix();originalOpen=GameCommand(g_fromPause?7:1,0);};
        rows.push_back(original);

    }
    // v64: what was installed decides what is here (core::ModConfig::edition).
    const auto page = [&p](const wchar_t* name) -> Page* { for (Page& g : p) if (wcscmp(g.name, name) == 0) return &g; return nullptr; };
    const auto hide = [](Row& r) { r.visible = [] { return false; }; };
    if (!core::HasBlizzard(c)) for (const wchar_t* nm : { L"Blizzard", L"Blizzard creatures", L"Visuals", L"Scenery", L"FPS moves", L"Weapon view", L"Fine tune", L"Blizzard sound", L"Crosshair" }) if (Page* b = page(nm)) for (Row& r : b->rows) hide(r);
    if(Combined()){
        Page motion{L"Weapon motion",{}};
        motion.rows.push_back(Help(Choice(L"Preview weapon",{L"Knife",L"Pistol",L"SMG",L"Rifle",L"Shotgun",L"Icicle",L"Bauble",L"Star"},
            []{return previewWeapon;},[](int i){previewWeapon=i;}),
            L"Only changes the preview. Select Side or Centre on Weapon view to see the model."));
        motion.rows.push_back(Help(Choice(L"Animation",{L"Idle",L"Draw",L"Fire",L"Reload",L"Inspect",L"Parry",L"Run"},
            []{return previewMotion;},[](int i){previewMotion=i;}),
            L"Loop an action in the panel. Reload shows the heavy strike on the knife."));
        auto& combat=page(L"Blizzard")->rows;
        auto& moves=page(L"FPS moves")->rows;
        auto hop=std::find_if(combat.begin(),combat.end(),[](const Row& r){return r.label==L"Bunny hop";});
        if(hop!=combat.end()){moves.insert(moves.begin(),*hop);combat.erase(hop);}
        for(auto label:{L"Weapon sway",L"Knife tricks"}){
            auto it=std::find_if(combat.begin(),combat.end(),[label](const Row& r){return r.label==label;});
            if(it!=combat.end()){motion.rows.push_back(*it);combat.erase(it);}
        }
        motion.rows.push_back(Help(Number(L"Sway",c.swayAmount,0.f,1.5f,.05f,L"%.0f%%",100.f),
            L"How much the weapon moves when running. Enable Weapon sway to see it."));
        p.push_back(std::move(motion));
    }
    if(c.edition==0 && core::HasBlizzard(c)){
        for(auto& section:p)if(!wcscmp(section.name,L"Blizzard creatures"))
            section.rows.push_back(Choice(L"Startup menu",{L"Blizzard",L"Combined"},[&c]{return int(c.combinedMenu);},[&c](int i){c.combinedMenu=i!=0;}));
    }
    if (core::kDefinitive) return DefinitivePages(p, c);
    if (Combined()) MakeLists(p, c);
    if (core::BlizzardOnly(c)) {
        // The first page: the two settings one changes most, and the ways on. All the rest of the platform mod has no page to be reached from.
        Page* first = page(L"Mod Options");
        Page* bliz = page(L"Blizzard");
        if (first && bliz && bliz->rows.size() >= 2) {
            first->rows.clear();
            first->rows.push_back(bliz->rows.front());   // Creatures
            first->rows.push_back(bliz->rows[1]);        // Weapon sway (v74: three settings stand above the buttons)
            first->rows.push_back(bliz->rows.back());    // View
            const auto press = [first](const wchar_t* label, int group, const wchar_t* text) {
                Row r{ label, [] { return std::wstring(); }, [](int) {} };
                r.open = [group] { OpenGroup(group); };
                r.button = true;
                first->rows.push_back(Help(std::move(r), text));
            };
            press(L"Blizzard", kBlizzardGroup, L"Everything about the first-person mode: creatures, hops, reloads, the view, where the weapon is held and the crosshair. In a level the weapon stays up behind these pages and shows every change.");
            press(L"Screen & sound", kScreenGroup, L"Window, frame rate and the FPS counter; the soundtrack and the volumes.");
        }
        if (Page* g = page(L"Game mode")) for (Row& r : g->rows) hide(r);
        if (Page* o = page(L"On-screen info"))
            for (Row& r : o->rows)
                if (r.label != L"Mod info position" && r.label != L"FPS counter" && r.label != L"Frame time graph") hide(r);
    }
    return p;
}
std::vector<Page>& Pages() { static std::vector<Page> p = BuildPages(); return p; }

// The hub's categories: pages of Pages() by name, in order.
constexpr int platformGroups[]={6,0,1,2,10,3,9,4};
struct Category { const wchar_t* name; const wchar_t* blurb; std::function<std::wstring()> now; std::vector<int> pages; };
// The help text in the list: what it is about and, v21, how it is set.
std::wstring HubHelp(const Category& k) { const std::wstring n = k.now ? k.now() : L""; return std::wstring(k.blurb) + (n.empty() ? L"" : L"  Now: " + n + L"."); }
#include "menu/definitive_categories.inc"
std::vector<Category>& Categories() {
    static std::vector<Category> cats = [] {
        if (core::kDefinitive) return DefinitiveCategories();
        std::vector<Category> v = {
            { L"Santa", L"His look and moves, the camera and the controls.", [] { return SantaNow(Cfg()); }, {} },
            { L"Creatures", L"How they act and how strong they are, one by one.", [] { return CreaturesNow(Cfg()); }, {} },
            { L"Rules", L"The game mode and the helpers.", [] { return std::wstring(gameplay::modes::Name(Cfg().game_mode)) + L", helpers " + HelpersNow(Cfg()); }, {} },
            { L"Screen & sound", L"Window, frame rate, what shows on screen, the soundtrack and the volumes.", {}, {} },
            { L"Co-op", L"Beta: play together with a Steam friend who has the game and this mod.", {}, {} },   // kCoopGroup
            { L"Blizzard", L"The first-person mode: its creatures, the view, and where and how the weapon is held. Kept in its own file.", {}, {} },   // kBlizzardGroup (v65)
            { L"Mod Options", L"Every setting applies at once and is saved when you leave.", {}, {} },        // kMainGroup
            { L"Play Blizzard", L"Choose the level to start in.", {}, {} },   // kPlayGroup (v68)
            { L"Play", L"How to play and which levels. The style is kept for next time.", {}, {} },   // kNewGameGroup (v74)
        };
        if(Cfg().fpsShell){
            v.push_back({L"Audio",L"Volume, combat sounds and music.",{},{}});
            const wchar_t* names[]={L"General",L"Gameplay",L"Controls",L"Weapons",L"Visuals & HUD",L"Graphics",L"Audio"};
            const wchar_t* tips[]={L"Startup mode, original options and resets.",L"Difficulty, balance, reloads and movement.",L"Aim, field of view and key bindings.",L"Appearance, animation and position.",L"Effects, hit bursts, trails, bullet holes and crosshair.",L"Display and performance.",L"Music, combat sounds and previews."};
            for(int i=0;i<7;++i)v[i==6?9:i]={names[i],tips[i],{},{}};
            for(int i=0;i<int(Pages().size());++i)v[Pages()[i].group].pages.push_back(i);
            return v;
        }
        v[1].name=L"Gameplay"; v[1].blurb=L"Moves, creatures, game rules and assists.";
        v[2]={L"Controls",L"Mouse, controller and shortcuts.",{},{}};
        v[3]={L"Graphics",L"Display, performance and HUD.",{},{}};
        v[6]={L"General",L"Presets, difficulty and original options.",{},{}};
        v[0].blurb=L"Appearance, animation and foot placement.";
        v.push_back({L"Audio",L"Volume and soundtrack.",{},{}});
        v.push_back({L"Camera",L"Field of view and camera behaviour.",{},{}});
        static const std::vector<std::vector<const wchar_t*>> of = {
            {L"Look",L"Preview"}, {L"Moves",L"Extra moves",L"Behaviour",L"Strength",L"Game mode",L"Helpers"}, {L"Controls"}, {L"Display",L"On-screen info"},
            { L"Co-op", L"Co-op style", L"Together" }, { L"Blizzard", L"Blizzard creatures", L"Visuals", L"Scenery", L"FPS moves", L"Weapon view", L"Fine tune", L"Crosshair", L"Blizzard sound", L"Keys", L"More keys", L"Weapon keys", L"Key settings" }, { L"Mod Options" }, { L"Play Blizzard" }, { L"Play" },{L"Volume",L"Soundtrack"},{L"Camera"} };
        for (size_t k = 0; k < v.size(); ++k)
            for (const wchar_t* nm : of[k])
                for (size_t i = 0; i < Pages().size(); ++i)
                    if (wcscmp(Pages()[i].name, nm) == 0 &&
                        std::find(v[k].pages.begin(), v[k].pages.end(), int(i)) == v[k].pages.end())
                        v[k].pages.push_back(int(i));
        if(Combined()){
            // Reuse the actual settings rows, including visibility, bindings and previews.
            auto group=[&](int id,const wchar_t* name,const wchar_t* help,std::initializer_list<const wchar_t*> pages){
                while(id>=int(v.size()))v.push_back({L"",L"",{},{}});
                v[id]={name,help,{},{}};
                for(auto label:pages)for(int j=0;j<int(Pages().size());++j)
                    if(!wcscmp(Pages()[j].name,label))v[id].pages.push_back(j);
            };
            // v91: by what the settings change, not by mode: each category one list (MakeLists), Blizzard's rows under
            // headers of their own. Co-op is reached from Game.
            v[1]={L"",L"",{},{}};
            v[5]={L"",L"",{},{}};
            v[10]={L"",L"",{},{}};
            group(6,L"Game",L"Style, difficulty and levels; your own styles, co-op and the original options.",{L"Mod Options"});
            group(0,L"Santa",L"His look with a preview, his moves, and his moves in Blizzard.",{L"Santa"});
            group(11,L"Enemies & Assists",L"How creatures act and how strong they are, the game mode, the helpers, and Blizzard's creatures.",{L"Enemies & Assists"});
            group(2,L"Camera & Controls",L"The camera, mouse and controller; Blizzard's aim and keys.",{L"Camera & Controls"});
            group(14,L"Weapons",L"Blizzard's weapons: how they look, move and are held, with a preview.",{L"Weapons"});
            group(13,L"Visuals & World",L"The scenery round the level in every mode, and Blizzard's effects.",{L"Visuals & World"});
            group(3,L"HUD & Display",L"Window and frame rate, what shows on screen, Blizzard's HUD and crosshair.",{L"HUD & Display"});
            group(9,L"Audio",L"Volume, soundtrack and Blizzard's sounds.",{L"Audio"});
            group(4,L"Co-op",L"Play together with a Steam friend.",{L"Co-op",L"Co-op style",L"Together"});
            while(v.size()<16)v.push_back({L"",L"",{},{}});   // 15 (HUD & Keys) is empty now; the old FPS list still names it
        }
        return v;
    }();
    return cats;
}
static_assert(kAllGroups <= kHubRows);
// v40: where a page is: "Creatures: Strength  2/2".
std::wstring PageTitle(const Category& k, const Page& page, int mine, int count) {
    std::wstring t = wcscmp(k.name, page.name) ? std::wstring(k.name) + L": " + page.name : std::wstring(page.name);
    if(Combined()){
        if(!wcscmp(page.name,L"Mod Options"))t=L"Game";
        else if(!wcscmp(page.name,L"Blizzard"))t=L"FPS Mode: Combat";
        else if(!wcscmp(page.name,L"Visuals"))t=L"FPS Mode: Visuals";
        else if(!wcscmp(page.name,L"Scenery"))t=L"FPS Mode: Scenery";
        else if(!wcscmp(page.name,L"Play"))t=L"Play Platform";
        else if(!wcscmp(k.name,page.name))t=page.name;
        else t=std::wstring(k.name)+L": "+page.name;
    }
    if (count > 1) t += L"  " + std::to_wstring(mine) + L"/" + std::to_wstring(count);
    if (core::kDefinitive) return TitleCase(t);
    return t;
}
std::vector<Row*> g_shown;     // the current page's visible settings, top to bottom
std::vector<Row*> g_buttons;   // v41: and the buttons below them
int g_buttonSet = 0;           // which of the two places they stand at
// v91: a page that scrolls (Page::scrolls) shows its rows from g_scroll on in the eight places.
int g_scroll = 0;
bool Scrolls() { return g_view == View::Page && Pages()[size_t(g_page)].scrolls; }
bool PlayPage();
extern int g_chosen, g_level;
std::wstring ChapterName(int set, int ch);
std::wstring LevelName(int set, int ch, int l);
void PickStory(PlayDraw& d, int f); void OpenPreviewPlay();
bool PlayViews();
bool CastPage();
int RowShift() { return PlayPage() ? kPlayRow : CastPage() ? kCastRow : 0; }   // the Definitive edition's Play and Characters: the settings stand below the cards
Row* ShownAt(int place) {
    const int i = g_scroll + place - RowShift();
    return place >= 0 && place < kNativeRows && i >= 0 && i < int(g_shown.size()) ? g_shown[size_t(i)] : nullptr;
}
bool Pickable(int i) { return i >= 0 && i < int(g_shown.size()) && !g_shown[size_t(i)]->header; }
// v91: a row of this section (or its header) is among the rows shown now.
bool SectionShown(const wchar_t* name) {
    for (int r = 0; r < kNativeRows; ++r)
        if (const Row* row = ShownAt(r))
            if ((row->section && !wcscmp(row->section, name)) || (row->header && row->label == name)) return true;
    return false;
}
// How a row is drawn: switches and pills only on a page that scrolls, when what it shows is one of its choices (not
// "Custom", not a note on why it is locked) and every choice fits its pill.
enum class Shape { Plain, Header, Switch, Pills, Rail };
Shape ShapeOf(const Row& r) {
    if (r.header) return Shape::Header;
    if (Scrolls() && r.sliderValue && r.full) return Shape::Rail;
    if (!(Scrolls() || (core::kDefinitive && g_view == View::Page)) || !r.pick || r.action || r.button || r.open || r.sliderValue || r.readRail || r.names.size() < 2 || r.names.size() > 4)
        return Shape::Plain;
    const int i = r.pick();
    if (i < 0 || i >= int(r.names.size()) || r.value() != r.names[size_t(i)]) return Shape::Plain;
    if (r.names.size() == 2 && r.names[0] == L"Off" && r.names[1] == L"On") return Shape::Switch;
    static constexpr size_t kLetters[5] = { 0, 0, 14, 10, 7 };   // letters one pill of 2, 3, 4 holds
    for (const std::wstring& n : r.names) if (n.size() > kLetters[r.names.size()]) return Shape::Plain;
    return Shape::Pills;
}

// ---- game calls (SEH-guarded) -----------------------------------------------------------------------
void SetText(int idx, const std::wstring& s) {
    if (!g_win) return;   // the old windowed menu is not there
    __try { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(Names(), nullptr, idx, &s); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void ShowElem(int idx, bool on) {
    if (!g_win) return;   // the old windowed menu is not there
    __try {
        Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemVisible)(Names(), nullptr, idx, on);
        Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemEnabled)(Names(), nullptr, idx, on);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void SetGameMenusEnabled(bool on) {
    auto setEnabled = Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaSetEnabled);
    for (uint32_t off : { game::kDeskMainMenu, game::kDeskPauseMenu }) {
        void* w = nullptr;
        if (!game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + off, w) || !w) continue;
        __try { setEnabled(w, nullptr, on, 1); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}
void PlayMenuSound(int id) {   // desktop vtable slot 10: 0 click, 3 focus, 4 error
    void* desk = game::Desk();
    __try {
        void** vt = *static_cast<void***>(desk);
        reinterpret_cast<void(__fastcall*)(void*, void*, int)>(vt[10])(desk, nullptr, id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
bool SetWindowVisible(bool on) {
    __try { Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible)(g_win, nullptr, on); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool GameCommand(int cmd, int param) {
    if (!g_realCmd || !game::Desk()) return false;
    if (cmd == kCmdPlayLevel && game::LevelOver()) Log("%s", "A level from within a level: this one counts as over");   // v120
    __try { g_realCmd(game::Desk(), nullptr, 0, cmd, param); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

const std::wstring* GameString(uint32_t id) {   // one of the game's own texts, in the language it runs in
    auto* desk = static_cast<uint8_t*>(game::Desk());
    __try {
        auto* t = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, uint32_t)>(kRvaGetTexts)(desk, nullptr, *reinterpret_cast<uint32_t*>(desk + 0x298)));
        if (!t || id >= *reinterpret_cast<uint32_t*>(t + 0x38)) return nullptr;
        return *reinterpret_cast<const std::wstring**>(t + 0x60) + id;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

void SetLabel(void* element, const wchar_t* t) {
    const std::wstring s = t;
    Fn<void(__fastcall*)(void*, void*, const std::wstring*, int, int)>(0xC2C10)(element, nullptr, &s, 0, 0);
}
// The window after a level (CDesktop + 0x2BC) counts presents by their colours; in Rosso's levels it counts what is picked up
// there. Its labels have no number to reach them by: they are found once among its elements (a list at + 0x1C, the words at
// + 0xB4 of each), by the game's English words. In another language they stay.
void RossoTexts() {
    static const wchar_t* const word[3][3] = { { L"Purple gifts collected", L"Yellow gifts collected", L"Colored gifts collected" },
                                               { L"Carrots collected", L"Turnips collected", L"Cabbages collected" },
                                               { L"Blue eggs collected", L"Yellow eggs collected", L"Red eggs collected" } };
    static void* label[3]{};
    static bool looked = false;
    static int shown = 0;
    const int want = gameplay::collectibles::Now();
    if (want == shown) return;
    __try {
        auto* desk = static_cast<uint8_t*>(game::Desk());
        auto* w = desk ? *reinterpret_cast<uint8_t**>(desk + 0x2BC) : nullptr;
        if (!w) return;
        if (!looked) {
            looked = true;
            auto* head = *reinterpret_cast<uint8_t**>(w + 0x1C);
            int n = 0;
            for (auto* e = *reinterpret_cast<uint8_t**>(head); e != head && n < 200; e = *reinterpret_cast<uint8_t**>(e), ++n) {
                auto* element = *reinterpret_cast<uint8_t**>(e + 8);
                const auto* text = reinterpret_cast<const std::wstring*>(element + 0xB4);
                for (int i = 0; i < 3; ++i)
                    if (const size_t k = wcslen(word[0][i]); *reinterpret_cast<const uint32_t*>(element + 0xC4) == k && !wmemcmp(text->c_str(), word[0][i], k)) label[i] = element;
            }
            Log(label[0] && label[1] && label[2] ? "the window after a level counts Rosso's things in his levels" : "the window after a level keeps its words");
        }
        shown = want;
        if (label[0] && label[1] && label[2]) for (int i = 0; i < 3; ++i) SetLabel(label[i], word[want][i]);
    } __except (EXCEPTION_EXECUTE_HANDLER) { shown = want; }
}

// Continue after the last level of one of Rosso's chapters: his game goes on, with the lives and points of this one. The game
// steps to the level after the session's, so the session is put just before the next chapter's first.
void NextAgainChapter() {   // the second game's third chapter is the HD game's fifth: past the fourth, that was never in it
    int e = 0, l = 0;
    uint32_t old = 0, step = 0;
    void* window = nullptr;
    uint8_t* session = game::Session();
    if (!core::kDefinitive || Cfg().chapter_levels != 8 || gameplay::random_chapter::CurrentHard() || !session || !game::SessionLevel(e, l) || e != 3 || l != 4 ||
        !game::ReadU32(session + game::kSessClassic, old) || (old & 0xFF) == 1 || !game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + 0x2BC, window) || !window ||
        !game::ReadU32(static_cast<uint8_t*>(window) + 0x78, step) || step != 5) return;   // still counting
    *reinterpret_cast<uint32_t*>(session + game::kSessLevel) = 5u;
    Log("on to the second game's last chapter");
}
// v112: after the last level of a chapter made for Blizzard the original's next one comes, made for it as well if there is one.
void NextCutChapter() {
    const int now = gameplay::random_chapter::CurrentHard();
    int e = 0, l = 0;
    if (!scit::random::IsCut(now) || !shooter::Active() || !game::SessionLevel(e, l) || e != gameplay::random_chapter::kEpisode || l != 4) return;
    const int chapter = scit::random::HardChapterOf(now) + 1;
    uint8_t* session = game::Session();
    void* window = nullptr;
    uint32_t step = 0;
    if (chapter > 5 || !session || !game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + 0x2BC, window) || !window ||
        !game::ReadU32(static_cast<uint8_t*>(window) + 0x78, step) || step != 5) return;   // still counting
    const int next = CutId(chapter);
    const bool own = next && gameplay::random_chapter::HardStatus(next) == L"Ready" && gameplay::random_chapter::StartHard(next);
    *reinterpret_cast<uint32_t*>(session + game::kSessLevel) = uint32_t(own ? e : chapter);   // before its first level
    Log("on to chapter %s%s", std::to_string(chapter).c_str(), own ? ", made for Blizzard" : "");
}
void NextRossoChapter() {
    const int now = gameplay::random_chapter::CurrentHard(), next = now + 1;
    int e = 0, l = 0;
    if (!gameplay::heroes::RossoLevel() || !game::SessionLevel(e, l) || l != 4 || now < 71 || next > 75) return;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint8_t* session = game::Session();
    void* window = nullptr;
    uint32_t step = 0;
    if (!session || !game::ReadPtr(desk + 0x2BC, window) || !window || !game::ReadU32(static_cast<uint8_t*>(window) + 0x78, step) || step != 5) return;   // still counting
    if (gameplay::random_chapter::HardStatus(next) != L"Ready" || !gameplay::random_chapter::StartHard(next)) return;
    *reinterpret_cast<uint32_t*>(session + game::kSessLevel) = uint32_t(e) | uint32_t(scit::random::FirstLevelOf(next) - 1) << 16;
    Log("on to %s", gameplay::random_chapter::IdText(next).c_str());
}

// ---- v41: which levels the chapters are. Asked before New Game; chapter_levels 0 original, 4 The Long Way Home, 6 Rosso Rabbit, 8 the Advent calendar. ----
const wchar_t* SetName(int which) { if (core::kDefinitive) return which == 6 ? L"Rosso Rabbit in Trouble" : which == 7 ? L"Santa Claus in Trouble (Classic)" : which == 8 ? L"Santa Claus in Trouble... Again" : L"Santa Claus in Trouble (HD)"; return which == 8 ? L"Advent Calendar" : which == 6 ? L"Rosso Rabbit" : which == 4 ? L"The Long Way Home" : L"Original"; }
const wchar_t* SetInfo(int which) {
    if (core::kDefinitive)
        return which == 6 ? L"Rosso's own adventure: spring meadows, high trees and deep holes, with his three Easter levels as an extra chapter."
             : which == 8 ? L"The twelve levels of the second game, as they stand in the HD game: three chapters, one after the other."
             : which == 7 ? L"The ten levels Santa's first game had in 2002, rebuilt for the HD game. Short, simple and just as they were."
                          : L"The new levels of Santa Claus in Trouble HD: five chapters, from quiet woods to the big city.";
    return which == 8 ? L"An Advent calendar of levels, with a new idea behind every door."
         : which == 6 ? L"The levels of Rosso Rabbit in Trouble: meadows, giant trees and old walls, with his own creatures."
         : which == 4 ? L"Santa's way home in five chapters, from sunset to Christmas morning."
         : L"The game's own levels.";
}
std::vector<std::wstring> SetNames() { std::vector<std::wstring> v; for (int i = 0; i < kLevelSets; ++i) v.push_back(!core::kDefinitive && LevelSet(i) == 8 ? L"Advent" : !core::kDefinitive && LevelSet(i) == 4 ? L"The Way Home" : SetName(LevelSet(i))); return v; }   // (a row's value is short)
int SetRowOf(int which) { for (int i = 0; i < kLevelSets; ++i) if (LevelSet(i) == which) return i; return 0; }

bool Shows(int page) {   // a page with at least one row to show
    for (Row& r : Pages()[size_t(page)].rows) if (!r.visible || r.visible()) return true;
    return false;
}
// The hints name the buttons of what was used last.
enum class Hint { Sets, List, First, Page, Pages, Lists, Levels };
std::wstring HintWords(bool pad, Hint h);
std::wstring HintText(bool pad, Hint h) { return core::kDefinitive ? TitleCase(HintWords(pad, h)) : HintWords(pad, h); }
std::wstring HintWords(bool pad, Hint h) {
    switch (h) {
    case Hint::Sets:     return pad ? L"A: choose    B: back" : L"Enter: choose    Esc: back";
    case Hint::List:     return pad ? L"A: open    B: back" : L"Enter: open    Esc: back";
    case Hint::First:    return pad ? L"B: close" : L"Esc: close";
    case Hint::Page:     return pad ? L"B: back" : L"Esc: back";
    case Hint::Levels:   return pad ? L"LB / RB: chapter    B: back" : L"Q / E: chapter    Esc: back";
    case Hint::Lists:    return pad ? L"LB / RB: next list    B: back" : L"Q / E: next list    Esc: back";   // v91
    default:            return pad ? L"LB / RB: page    B: back" : L"Q / E: page    Esc: back";
    }
}

// v48: the views that are a list to press: a title, the choices, and which one is set now (-1 = none).
struct ListView { std::wstring title; std::vector<std::wstring> names, helps; int now = -1; };
std::wstring NowMark(const std::wstring& s) { return s + L"  (now)"; }
// v74: what differs from the built-in style the settings come from is marked with a star.
bool Marked(const std::vector<const wchar_t*>& diff, const std::wstring& name) {
    for (const wchar_t* d : diff) if (name == d) return true;
    return false;
}
bool GroupMarked(const std::vector<const wchar_t*>& diff, int group) {
    if (diff.empty() || group < 0 || group > kRulesGroup) return false;
    const Category& k = Categories()[size_t(group)];
    if (Marked(diff, k.name)) return true;
    for (int pi : k.pages) {
        if (Marked(diff, Pages()[size_t(pi)].name)) return true;
        if (group != kCreaturesGroup) for (Row& r : Pages()[size_t(pi)].rows) if (Marked(diff, r.label)) return true;
    }
    return false;
}
std::wstring Star(const std::wstring& s, bool on) { return on ? s + L" *" : s; }
ListView SlotsList() {
    ListView l{ L"My styles", {}, {}, core::styles::Now(Cfg()) < 0 ? g_shelf.Find(Cfg()) : -1 };
    for (int i = 0; i < core::styles::kSlots; ++i) {
        const std::wstring n = std::to_wstring(i + 1) + L". ";   // "2. Adventure *": the built-in style it comes from, a star when it differs
        l.names.push_back(g_shelf.has[i] ? Star(n + core::styles::At(core::styles::Root(g_shelf.slot[i])).name, !core::styles::Changes(g_shelf.slot[i]).empty()) : n + L"(empty)");
        l.helps.push_back(g_shelf.has[i] ? core::styles::From(g_shelf.slot[i]) + L" Choose it to play it, save over it or delete it."
                                         : std::wstring(L"Keeps how the game plays now in this place: mode, moves, creatures and helpers."));
    }
    return l;
}
ListView SlotActList() {
    return { L"My style " + std::to_wstring(g_slot + 1), { L"Play this style", L"Save over it", L"Delete it" },
             { L"Sets how the game plays to what is kept here. Sound, screen and controls stay.", L"What is kept here is replaced by how the game plays now: mode, moves, creatures and helpers.", L"Empties this place." }, -1 };
}
constexpr int kPlatformLink=-1, kBlizzardLink=-2;
const std::vector<int>& HubGroups(){
    static const std::vector<int> root{6,0,11,2,14,13,3,9};   // v91: one list of categories (it was Platform, FPS, Controls, Display, Audio)
    static const std::vector<int> platform{6,0,11,4};
    static const std::vector<int> blizzard{5,13,14,15};
    static const std::vector<int> standalone(std::begin(platformGroups),std::end(platformGroups));
    static const std::vector<int> definitive{ kMainGroup, 0, 4, 1, 2, 3, 9, 5 };
    if (core::kDefinitive) return definitive;
    if(!Combined())return standalone;
    return branch==Branch::Platform?platform:branch==Branch::Blizzard?blizzard:root;
}
ListView HubList() {
    ListView l{ L"All settings", {}, {}, -1 };
    if(Cfg().fpsShell){
        l.title=L"Settings";
        for(int i:{0,1,2,3,4,5,9}){const auto& cat=Categories()[i];l.names.push_back(cat.name);l.helps.push_back(cat.blurb);}
        return l;
    }
    l.title=L"Settings";
    if(Combined()) l.title=branch==Branch::Platform?L"Platform Mode":branch==Branch::Blizzard?L"FPS Mode":L"Settings";
    for(int i:HubGroups()){
        if(i<0){
            l.names.push_back(i==kPlatformLink?L"Platform Mode":L"FPS Mode");
            l.helps.push_back(i==kPlatformLink?L"Third-person play style, Santa, camera, enemies, assists and co-op.":L"First-person gameplay, visuals, weapons, crosshair and key bindings.");
            continue;
        }
        auto& cat=Categories()[i];
        l.names.push_back(cat.name);l.helps.push_back(cat.blurb);
    }
    return l;
}
bool PickingLevel(){return g_view==View::Campaign || g_view==View::Chapter || g_view==View::Stage;}
int CampaignId(int chapter){
    static constexpr int base[]={0,0,0,0,scit::random::kHome,0,scit::random::kRosso,0,scit::random::kAdvent};
    if(!g_playSet)return CutId(chapter);
    const int id=base[g_playSet]+chapter;
    return scit::random::HardExists(id)?id:0;
}
int ListBase() { return g_view==View::Stage ? kStage0 : PickingLevel() ? kSet0 : kHub0; }
const wchar_t* const kCutChapter=L"Some of its levels are rebuilt for Blizzard: more ground and more creatures. All four are open.";
const wchar_t* const kCutLevel=L"Rebuilt for Blizzard: room to fight, cover and more creatures. Every fight can be passed by, and winning one pays.";
ListView LevelList(){
    namespace rc=gameplay::random_chapter;
    ListView l;
    if(g_view==View::Campaign){
        l.title=L"Play Blizzard";
        for(int i=0;i<kLevelSets;++i){
            l.names.push_back(SetName(LevelSet(i)));
            l.helps.push_back(SetInfo(LevelSet(i)));
        }
    }else if(g_view==View::Chapter){
        l.title=SetName(g_playSet);
        for(int c=1;c<=ChaptersIn(g_playSet);++c){
            int id=CampaignId(c);
            const bool ready=!id || rc::HardStatus(id)==L"Ready";
            auto name=rc::HardChapterName(id?id:c);
            if(name.empty())name=L"Chapter "+std::to_wstring(c);
            const auto* original = !g_playSet ? GameString(kStrChapter1 + c - 1) : nullptr;
            l.names.push_back(original ? *original : std::to_wstring(c)+L". "+name);
            if(!g_playSet){
                l.helps.push_back(!ready?L"Made ready for the first time: "+rc::HardStatus(id)+L".":
                    id?std::wstring(kCutChapter):std::wstring(L"All four levels are open. Select a starting point."));
                continue;
            }
            l.helps.push_back(id?name+L"  -  "+rc::HardStatus(id):g_playSet?
                L"This chapter is unavailable. Choose another chapter.":L"All four levels are open. Select a starting point.");
        }
    }else{
        const int c=g_playChapter+1,id=CampaignId(c);
        const auto* original = !g_playSet ? GameString(kStrChapter1 + c - 1) : nullptr;
        const bool cut=scit::random::IsCut(id);
        l.title=original ? *original : id ? rc::HardChapterName(id) : L"Chapter "+std::to_wstring(c);
        for(int i=1;i<=LevelsIn(id);++i){
            const int place=scit::random::FirstLevelOf(id)+i-1;
            auto number=std::to_wstring(c)+L"-"+std::to_wstring(i);
            auto name=id>10?rc::HardStageName(id,place):L"Level "+number;
            const bool rebuilt=cut && name!=L"Level "+number;
            l.names.push_back(id>10 && (!cut || rebuilt)?number+L"  "+name:name);
            if(rebuilt && rc::HardStatus(id)==L"Ready"){
                l.helps.push_back(kCutLevel);
                continue;
            }
            l.helps.push_back(id && rc::HardStatus(id)!=L"Ready"?rc::HardStatus(id):
                c==1 && i==1?L"Begin Blizzard with the starting weapons.":L"Start here with weapons from previous levels already loaded.");
        }
    }
    return l;
}
bool IsList() { return PickingLevel() || g_view == View::Hub || g_view == View::Slots || g_view == View::SlotAct; }
ListView g_list;   // the one on screen

uint8_t* ElemPtr(int idx) {
    if (!g_win) return nullptr;
    __try { return static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(Names(), nullptr, idx)); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
// The desktop (window +0x4C) keeps its own copy of the focus at its +0x70 while keys / pad drive the menus
// ([desk+0x134] == 1); that copy is the one the game moves and draws the arrows for (0x424020 / 0x42B13B).
// When the player changes from the mouse to the pad the game starts from the window's copy (0x423FD3).
uint8_t* FocusDesk() {
    if (!g_win) return nullptr;
    __try {
        auto* d = *reinterpret_cast<uint8_t**>(g_win + 0x4C);
        return d && *reinterpret_cast<int*>(d + 0x134) == 1 ? d : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
// Where button k of g_order stands in the focus grid. On the Definitive edition's Play and Levels the places are two apart: the
// game finds nothing on the next one, and definitive_play.inc makes the steps, to the sides too.
bool g_apart = false;
uint32_t StepPos(int k) { return grid::Pos(g_apart ? 2 * k : k); }
// The button at the focus position (x, y words; the window's or the desktop's +0x70), -1 = none.
int GridElem() {
    if (!g_win) return -1;
    uint8_t* d = FocusDesk();
    const uint32_t f = *reinterpret_cast<uint32_t*>((d ? d : g_win) + 0x70);
    for (size_t i = 0; i < g_order.size(); ++i) if (StepPos(int(i)) == f) return g_order[i];
    return -1;
}
// Puts the focus on element idx (its position, as the game's own focus moves do).
void FocusElem(int idx) {
    const auto it = std::find(g_order.begin(), g_order.end(), idx);
    if (!g_win || it == g_order.end()) return;
    const uint32_t p = StepPos(int(it - g_order.begin()));
    *reinterpret_cast<uint32_t*>(g_win + 0x70) = p;
    if (uint8_t* d = FocusDesk()) *reinterpret_cast<uint32_t*>(d + 0x70) = p;
}
void SetElemPos(int idx, uint32_t pos) {
    uint8_t* e = ElemPtr(idx);
    if (!e) return;
    __try { *reinterpret_cast<uint32_t*>(e + 0x14) = pos; } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// v17: the buttons on screen are the only steps of the focus grid (see focus_grid.hpp).
void WriteGrid(const std::vector<int>& order) {
    const int before = GridElem();
    g_order = order;
    g_apart = PlayViews();
    std::vector<uint32_t> pos(size_t(kElems), grid::kNone);
    for (size_t k = 0; k < order.size(); ++k) if (order[k] >= 0 && order[k] < kElems) pos[size_t(order[k])] = StepPos(int(k));
    for (int i = 0; i < kElems; ++i) SetElemPos(i, pos[size_t(i)]);
    FocusElem(grid::Keep(order, before));
}
// The button the player looks at: under the mouse (its highlight flag, +4 bit 2, the one the game draws the
// arrows for), or the pad / keyboard focus.
int FocusedElem() {
    if (!g_win) return -1;
    if (FocusDesk()) return g_lastFocus = GridElem();
    for (int idx : g_order) {
        uint8_t* e = ElemPtr(idx);
        uint32_t flags = 0;
        if (!e || !game::ReadU32(e + 4, flags) || !(flags & 4u)) continue;
        if (idx != g_lastFocus) FocusElem(idx);   // a pad picked up now goes on from here
        return g_lastFocus = idx;
    }
    // Between two rows: the last one stays.
    return std::find(g_order.begin(), g_order.end(), g_lastFocus) != g_order.end() ? g_lastFocus : -1;
}

int PagesHere() {   // of this group, with something to show
    int n = 0;
    for (int pi : Categories()[size_t(g_cat)].pages) n += Shows(pi) || pi == g_page ? 1 : 0;
    return n;
}
Hint HintNow() {
    if (g_view == View::Sets) return Hint::Sets;
    if (g_view == View::Levels) return Hint::Levels;
    if (g_view == View::Games) return Hint::Sets;
    if (PickingLevel() || g_view == View::Hub) return Hint::List;
    if (IsList()) return Hint::Sets;
    if (core::kDefinitive) return g_cat == kNewGameGroup ? Hint::Sets : Hint::Lists;
    if (g_cat == kMainGroup && Combined()) return Hint::Lists;   // v91: Game is the first of Settings' lists
    return g_cat == kMainGroup || g_cat == kNewGameGroup ? Hint::First : PagesHere() > 1 ? Hint::Pages : Combined() && Pages()[size_t(g_page)].scrolls ? Hint::Lists : Hint::Page;
}

void SetNote() {
    g_notePad = g_usingPad;
    SetText(kNote, HintText(g_usingPad, HintNow()));
}

void RefreshGames();
void FillPick();
void RefreshCast();
int CastAt();
void RefreshLevels();
void Refresh() {
    g_shown.clear();
    g_buttons.clear();
    if (g_view == View::Levels) { RefreshLevels(); return; }
    if (g_view == View::Games) { RefreshGames(); return; }
    const int shift = RowShift();
    if (core::kDefinitive) {
        for (int i = kCard0; i < kElems; ++i) ShowElem(i, i == kGo ? PlayPage() : i >= kPick0 ? PlayPage() : i >= kCast0 && CastPage());
        if (PlayPage()) FillPick();
        if (CastPage()) RefreshCast();
    }
    const bool hub = IsList(), sets = g_view == View::Sets;
    int rows = 0;
    bool moreAbove = false, moreBelow = false;   // v91
    std::vector<int> order;
    for (int i = 0; i < kSetRows; ++i) {
        ShowElem(kSet0 + i, sets && i < kLevelSets);
        if (sets && i < kLevelSets) { SetText(kSet0 + i, SetName(LevelSet(i))); order.push_back(kSet0 + i); }
    }
    for(int i=0;i<4;++i) ShowElem(kStage0+i,false);
    ShowElem(kFrameStages,g_view==View::Stage);
    ShowElem(kFrameChapters,g_view==View::Chapter && ChaptersIn(g_playSet)==5);
    ShowElem(kFrameSix,g_view==View::Chapter && ChaptersIn(g_playSet)==6);
    ShowElem(kFrameCampaign,g_view==View::Campaign);
    if (hub || sets) {
        if (hub) g_list = PickingLevel()?LevelList():g_view == View::Slots ? SlotsList() : g_view == View::SlotAct ? SlotActList() : HubList();
        rows = hub ? std::min(int(g_list.names.size()), kHubRows) : 0;
        for (int i = 0; i < kHubRows; ++i) {
            ShowElem(kHub0 + i, !PickingLevel() && i < rows);
            if (i < rows) {
                const int button=ListBase()+i;
                ShowElem(button,true);
                SetText(button,i == g_list.now ? NowMark(g_list.names[size_t(i)]) : g_list.names[size_t(i)]);
                order.push_back(button);
            }
        }
        for (int r = 0; r < kNativeRows; ++r) { ShowElem(kLabel0 + r, false); ShowElem(kValue0 + r, false); }
        SetText(sets || PickingLevel() ? kTitleSets : kTitle, sets ? std::wstring(L"Choose your levels") : g_list.title);
    } else {
        for (int i = 0; i < kHubRows; ++i) ShowElem(kHub0 + i, false);
        Page& page = Pages()[size_t(g_page)];
        for (Row& r : page.rows) if (!r.visible || r.visible()) (r.button ? g_buttons : g_shown).push_back(&r);
        // v91: a page that scrolls shows eight of its rows; while more lie above or below, the keys' focus steps stop at
        // the first and last row shown (OnFrame's StepList scrolls on), so the page arrows, the buttons and OK join the
        // steps only at the list's ends.
        const int total = int(g_shown.size());
        g_scroll = page.scrolls ? std::clamp(g_scroll, 0, std::max(0, total - kNativeRows)) : 0;
        rows = std::min(total - g_scroll, kNativeRows);
        moreAbove = g_scroll > 0;
        moreBelow = g_scroll + rows < total;
        // Pages of this category with something to show (LB / RB), and where this one is among them.
        int count = 0, mine = 0;
        for (int pi : Categories()[size_t(g_cat)].pages) {
            if (!Shows(pi) && pi != g_page) continue;
            ++count;
            if (pi == g_page) mine = count;
        }
        const auto diff = g_cat <= kRulesGroup && !core::kDefinitive ? core::styles::Changes(Cfg()) : std::vector<const wchar_t*>();
        SetText(kTitle, Star(PageTitle(Categories()[size_t(g_cat)], page, mine, count), Marked(diff, page.name) || (g_cat == kCreaturesGroup && Marked(diff, L"Creatures"))));
        const bool play = PlayPage();   // its settings have buttons of their own, and the overlay draws them
        if (play) for (int i = kPick0; i < kGo; ++i) order.push_back(i);
        if (CastPage()) for (int i = 0; i < kCast; ++i) order.push_back(kCast0 + i);
        if (count > 1 && !moreAbove) order.push_back(kPages);   // v36: one step above the first row; left / right there turns the page
        for (int r = 0; r < kNativeRows; ++r) {
            const Row* row = r >= shift && r - shift < rows ? g_shown[size_t(g_scroll + r - shift)] : nullptr;
            const Shape shape = row ? ShapeOf(*row) : Shape::Plain;
            ShowElem(kLabel0 + r, row && !play && shape != Shape::Header && !row->sliderValue && !row->readRail);
            ShowElem(kValue0 + r, row && !play && shape != Shape::Header);   // v91: a header is drawn by the overlay, and not a step
            if (!row || play || shape == Shape::Header) continue;
            SetText(kLabel0 + r, Star(LabelOf(*row), g_cat != kCreaturesGroup && Marked(diff, row->label)));
            SetText(kValue0 + r, shape == Shape::Plain ? row->value() : std::wstring());   // a switch or pills: drawn over it
            order.push_back(kValue0 + r);
        }
    }
    g_buttonSet = 0;
    for (int b = 0; b < kButtonSets; ++b) if (rows >= kButtonAfter[b]) g_buttonSet = b;
    if (g_buttons.size() > size_t(kButtonMost[g_buttonSet])) g_buttons.resize(size_t(kButtonMost[g_buttonSet]));
    for (int b = 0; b < kButtonSets; ++b)
        for (int k = 0; k < kButtonMost[b]; ++k) {
            const int i = kButtonFirst[b] + k;
            const bool here = b == g_buttonSet, on = here && k < int(g_buttons.size());
            ShowElem(kBtn0 + i, on);
            ShowElem(kFrameBtn0 + i, here && k + 1 == int(g_buttons.size()));
            if (on) { SetText(kBtn0 + i, LabelOf(*g_buttons[size_t(k)])); if (!moreBelow) order.push_back(kBtn0 + i); }
        }
    if (!moreBelow) order.push_back(kBack);
    if (PlayPage()) order.push_back(kGo);
    if (const std::wstring* s = GameString(sets || PickingLevel() ? kStrCancel : kStrConfirm)) SetText(kBack, *s);
    if (PlayPage()) { SetText(kBack, L"Back"); SetText(kTitle, ChapterName(Cfg().chapter_levels, g_chosen) + L": " + LevelName(Cfg().chapter_levels, g_chosen, g_level)); }
    ShowElem(kTitle, !sets && !PickingLevel());
    ShowElem(kTitleSets, sets || PickingLevel());
    ShowElem(kFrameSets, sets);
    ShowElem(kPages, g_view == View::Page && PagesHere() > 1);
    rows = std::max(rows, 1);
    for (int n = 1; n <= kHubRows; ++n) ShowElem(kFrameHub1 + n - 1, hub && !PickingLevel() && n == rows);
    for (int n = 1; n <= kNativeRows; ++n) ShowElem(kFramePage1 + n - 1, g_view == View::Page && n == rows && !shift);
    SetNote();
    ShowElem(kNote, true);
    WriteGrid(order);
    g_helpFor = -2;   // the help text follows on the next frame
}

std::wstring PlayHelp(int f);
std::wstring HelpText(int f) {
    if (g_view == View::Levels || g_view == View::Games || ((PlayPage() || CastPage()) && f >= kCard0)) return PlayHelp(f);
    if (g_view == View::Sets) return f >= kSet0 && f < kSet0 + kLevelSets ? SetInfo(LevelSet(f - kSet0)) : L"";
    if (IsList()) {
        const int i = f - ListBase();
        return i >= 0 && i < int(g_list.helps.size()) ? g_list.helps[size_t(i)] : std::wstring(L"Every setting applies at once and is saved when you leave.");
    }
    if (f >= kBtn0 && f < kBtn0 + kButtons) {
        const size_t k = size_t(f - kBtn0 - kButtonFirst[g_buttonSet]);
        return k < g_buttons.size() && g_buttons[k]->help ? g_buttons[k]->help() : std::wstring();
    }
    if (f >= kValue0 && f < kValue0 + kNativeRows) {
        if (const Row* r = ShownAt(f - kValue0)) return r->help ? r->help() : std::wstring();
    }
    return Categories()[size_t(g_cat)].blurb;
}
void UpdateHelp() {
    const int f = FocusedElem();
    if (PlayPage()) { if (f != g_helpFor) ShowElem(kHelp, false); g_helpFor = f; return; }   // it has a box of its own for that
    if (f == g_helpFor) return;
    g_helpFor = f;
    const std::wstring text = HelpText(f);
    SetText(kHelp, text);
    ShowElem(kHelp, !text.empty());
}

void ShowHub(int focusRow) {
    g_view = View::Hub;
    Refresh();
    g_lastFocus = kHub0 + std::clamp(focusRow, 0, int(g_list.names.size())-1);
    FocusElem(g_lastFocus);
}
void ShowList(View v, int focusRow = -1) {   // v48: on the choice that is set now
    g_view = v;
    Refresh();
    g_lastFocus = ListBase() + std::clamp(focusRow >= 0 ? focusRow : g_list.now, 0, int(g_list.names.size()) - 1);
    FocusElem(g_lastFocus);
}
void ShowSlots() { ShowList(View::Slots, std::max(0, g_list.now)); }
void ShowSets() {   // v41: on the levels played last
    g_view = View::Sets;
    Refresh();
    g_lastFocus = kSet0 + SetRowOf(Cfg().chapter_levels);
    FocusElem(g_lastFocus);
}
// v91: moves a page that scrolls so row i shows (with the header right above it, when it comes in at the top).
void ScrollTo(int i) {
    if (i < g_scroll) g_scroll = i > 0 && g_shown[size_t(i - 1)]->header ? i - 1 : i;
    else if (i >= g_scroll + kNativeRows) g_scroll = i - kNativeRows + 1;
    g_scroll = std::clamp(g_scroll, 0, std::max(0, int(g_shown.size()) - kNativeRows));
}
void FocusRow(int i) {   // row i of the page, which shows
    g_lastFocus = kValue0 + std::clamp(i - g_scroll + RowShift(), 0, kNativeRows - 1);
    FocusElem(g_lastFocus);
}
// focusRow: of the page's rows shown (a header passes the focus on to the row under it).
void ShowPage(int page, int focusRow = 0) {
    if (g_view != View::Page || g_page != page) g_scroll = 0;
    g_view = View::Page;
    g_page = page;
    Refresh();
    int at = std::clamp(focusRow, 0, std::max(0, int(g_shown.size()) - 1));
    while (at + 1 < int(g_shown.size()) && g_shown[size_t(at)]->header) ++at;
    if (Pages()[size_t(page)].scrolls && !g_shown.empty()) {
        const int was = g_scroll;
        ScrollTo(at);
        if (g_scroll != was) Refresh();
    }
    FocusRow(std::min(at, g_scroll + std::max(0, std::min(int(g_shown.size()) - g_scroll, kNativeRows) - 1)));
}
// v91: keys and pad: from the first or last row shown on to the next one out of sight (the game's own focus step
// cannot: nothing stands there in its grid). False when that row shows already, or there is none.
bool StepList(int dir) {
    if (!Scrolls()) return false;
    const int f = FocusedElem();
    if (f < kValue0 || f >= kValue0 + kNativeRows) return false;
    int next = g_scroll + (f - kValue0) + dir;
    while (next >= 0 && next < int(g_shown.size()) && g_shown[size_t(next)]->header) next += dir;
    if (!Pickable(next) || (next >= g_scroll && next < g_scroll + kNativeRows)) return false;
    ScrollTo(next);
    Refresh();
    FocusRow(next);
    PlayMenuSound(3);
    return true;
}
// v91: the wheel or the scroll bar: the rows move, the focus stays on its row while it shows (keys), else on the
// nearest one shown.
void ScrollBy(int n) {
    if (!Scrolls()) return;
    const int was = g_scroll, f = FocusedElem();
    const int at = f >= kValue0 && f < kValue0 + kNativeRows ? was + (f - kValue0) : -1;
    g_scroll = std::clamp(g_scroll + n, 0, std::max(0, int(g_shown.size()) - kNativeRows));
    if (g_scroll == was) return;
    Refresh();
    if (at < 0 || !FocusDesk()) return;
    int keep = std::clamp(at, g_scroll, g_scroll + kNativeRows - 1);
    for (int d = 0; d < kNativeRows; ++d) {   // the nearest row that is not a header
        if (Pickable(keep + d) && keep + d < g_scroll + kNativeRows) { keep += d; break; }
        if (Pickable(keep - d) && keep - d >= g_scroll) { keep -= d; break; }
    }
    FocusRow(keep);
}
// v91: where the window's 1024 x 700 template stands on the screen (as WeaponTracks: the desk centres it, 18 in).
struct Place { float ox = 0, oy = 0, sx = 0, sy = 0; };   // screen fraction = o + units * s
bool WindowPlace(Place& p) {
    if (!g_win) return false;
    const auto* desk = *reinterpret_cast<uint8_t**>(g_win + 0x4C);
    if (!desk) return false;
    const auto* rect = reinterpret_cast<const short*>(desk + 0x0C);
    const int w = rect[2] - rect[0], h = rect[3] - rect[1];
    if (w <= 0 || h <= 0) return false;
    p.sx = 1.f / float(w);
    p.sy = 1.f / float(h);
    p.ox = float((w - 1024) / 2 + 18) * p.sx;
    p.oy = float((h - 700) / 2 + 18) * p.sy;
    return true;
}
// The mouse in template units (and as screen fractions); false when the game is not in front.
bool MouseIn(const Place& p, float& tx, float& ty, float* fx = nullptr, float* fy = nullptr) {
    HWND win = GetForegroundWindow();
    DWORD pid = 0;
    POINT pt{};
    RECT area{};
    if (!win || !GetWindowThreadProcessId(win, &pid) || pid != GetCurrentProcessId() || !GetCursorPos(&pt) || !ScreenToClient(win, &pt) ||
        !GetClientRect(win, &area) || !area.right || !area.bottom)
        return false;
    const float x = float(pt.x) / float(area.right), y = float(pt.y) / float(area.bottom);
    if (fx) *fx = x;
    if (fy) *fy = y;
    tx = (x - p.ox) / p.sx;
    ty = (y - p.oy) / p.sy;
    return x >= 0.f && x <= 1.f && y >= 0.f && y <= 1.f;
}
// The places of the rows (menu_files.cpp's Value0..7) and of what the overlay draws over them, in template units.
constexpr float kRowTop = 144.f, kRowPitch = 44.f, kValueLeft = 490.f, kValueRight = 920.f, kPillInset = 36.f;
constexpr float kFrameLeft = 84.f, kFrameRight = 940.f, kBarX = 929.f;
int PillAt(size_t count, float tx) {   // which pill of `count` across a value box the point is over, -1 none
    const float a = kValueLeft + kPillInset, b = kValueRight - kPillInset;
    if (count < 2 || tx < a || tx >= b) return -1;
    return std::min(int(count) - 1, int((tx - a) / ((b - a) / float(count))));
}
// v40: a group's first page with something to show.
void OpenGroup(int group) {
    const Category& cat = Categories()[size_t(group)];
    if (cat.pages.empty()) return;
    g_cat = group;
    int first = cat.pages.front();
    for (int pi : cat.pages) if (Shows(pi)) { first = pi; break; }
    ShowPage(first);
    if (CastPage()) { g_lastFocus = kCast0 + CastAt(); FocusElem(g_lastFocus); }   // on the hero one is
}
void FocusButton(int k) { g_lastFocus = kBtn0 + kButtonFirst[g_buttonSet] + k; FocusElem(g_lastFocus); }
// The first page, on the row it was left from.
void ShowFirst(const wchar_t* from = nullptr) {
    OpenGroup(kMainGroup);
    if (!from) return;
    for (size_t i = 0; i < g_buttons.size(); ++i) if (g_buttons[i]->label == from) FocusButton(int(i));
}
// v74: a page of buttons, on the one a list was opened from.
void ShowPageButton(int group, const wchar_t* label) {
    OpenGroup(group);
    for (size_t i = 0; i < g_buttons.size(); ++i) if (g_buttons[i]->label == label) FocusButton(int(i));
}

void ApplyDisplayNow();
// LB / RB: the next page of this group with something to show, round and round.
void StepChapter(int dir);
void ChangePage(int dir, bool arrows = false) {
    if (g_view == View::Levels) { StepChapter(dir); return; }
    if (g_view == View::Games) return;
    if (g_view == View::Page && (Combined() || (core::kDefinitive && g_cat != kNewGameGroup)) && PagesHere() < 2) {   // v91: a list on its own: the next list of Settings
        const std::vector<int>& groups = HubGroups();
        const int at = IndexOf(groups, g_cat);
        if (at < 0) return;
        audio::music::EndPreview();
        if (displayUntil) { UndoDisplay(); ApplyDisplayNow(); }
        OpenGroup(groups[size_t(Wrap(at + dir, int(groups.size())))]);
        PlayMenuSound(3);
        return;
    }
    if (g_view != View::Page || PagesHere() < 2) return;
    const std::vector<int>& pages = Categories()[size_t(g_cat)].pages;
    int at = std::max(0, IndexOf(pages, g_page));
    for (size_t guard = 0; guard < pages.size(); ++guard) {
        at = Wrap(at + dir, int(pages.size()));
        if (Shows(pages[size_t(at)])) break;
    }
    audio::music::EndPreview();
    ShowPage(pages[size_t(at)]);
    if (arrows) { g_lastFocus = kPages; FocusElem(kPages); }   // the arrows keep the focus for the next press
    PlayMenuSound(3);
}

// v36: the page arrows. The game draws a button's arrows only while it is highlighted; these two always show, so
// this one button has a copy of its class's vtable with the arrow drawing (slot 19) wrapped.
using PFN_Arrows = void(__fastcall*)(void*, void*, void*, const short*, const short*, int);
constexpr int kArrowSlot = 19, kButtonSlots = 20;
void* g_pageVtbl[kButtonSlots + 1] = {};   // [0] = the class's type info, which stands before the first slot
void __fastcall DrawPageArrows(void* self, void*, void* to, const short* box, const short* text, int skip) {
    auto* b = static_cast<uint8_t*>(self);
    auto& flags = *reinterpret_cast<uint32_t*>(b + 4);
    const uint32_t was = flags;
    const uint8_t sides = b[0x16C];
    if (!(was & 4u)) b[0x16C] = 0;   // not under the mouse: both arrows the same, not one of them dimmed
    flags |= 4u;
    reinterpret_cast<PFN_Arrows>(game::Rva(kRvaButtonArrows))(self, nullptr, to, box, text, skip);
    flags = was;
    b[0x16C] = sides;
}
void MakePageArrows(uint8_t* b) {
    if (!b) return;
    SetText(kPages, L" ");   // the title is an element of its own, in the titles' look
    *reinterpret_cast<int*>(b + 0x164) = 2;
    *reinterpret_cast<int*>(b + 0x168) = kCmdPage + 1;
    b[0x16C] = 1;
    void** vt = *reinterpret_cast<void***>(b);
    if (vt != game::Rva<void*>(kRvaButtonVtbl) || vt[kArrowSlot] != game::Rva(kRvaButtonArrows)) { Log("Page arrows: the button differs, they show only when pointed at"); return; }
    memcpy(g_pageVtbl, vt - 1, sizeof g_pageVtbl);
    g_pageVtbl[1 + kArrowSlot] = reinterpret_cast<void*>(&DrawPageArrows);
    *reinterpret_cast<void***>(b) = g_pageVtbl + 1;
}

// ---- building the window ----------------------------------------------------------------------------
bool Create() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    void* mgr = nullptr;
    if (!desk || !game::ReadPtr(desk + game::kDeskUiMgr, mgr) || !mgr) { Log("Native window: no UI manager"); return false; }
    for (uint32_t rva : { kRvaNew, kRvaWindowCtor, kRvaFactoryCtor, kRvaNameTable, kRvaLoadTemplate, kRvaFocusInit,
                          kRvaFocusFirst, kRvaAddChild, kRvaSetVisible, kRvaSetEnabled, kRvaElemText, kRvaElemVisible,
                          kRvaElemEnabled, kRvaElem }) {
        if (memcmp(game::Rva<uint8_t>(rva), kPrologue, sizeof kPrologue) != 0) { Log("Native window: game code differs"); return false; }
    }
    __try {
        auto* win = static_cast<uint8_t*>(Fn<void*(__cdecl*)(size_t)>(kRvaNew)(0x78));
        if (!win) return false;
        memset(win, 0, 0x78);
        // Centered like COptionsWindow (+0x12), in the desktop's own coordinates.
        const short* size = game::Rva<short>(kRvaOptionsSize);
        const short* dr = reinterpret_cast<short*>(desk + 0x0C);   // l, t, r, b
        short rect[4];
        rect[0] = short(((dr[2] - dr[0]) - size[0]) / 2 + 0x12);
        rect[1] = short(((dr[3] - dr[1]) - size[1]) / 2 + 0x12);
        rect[2] = short(rect[0] + size[0]);
        rect[3] = short(rect[1] + size[1]);
        Fn<void(__fastcall*)(void*, void*, const short*, int)>(kRvaWindowCtor)(win, nullptr, rect, 0x80);
        Fn<void(__fastcall*)(void*, void*, void*)>(kRvaFactoryCtor)(win + 0x40, nullptr, desk);
        *reinterpret_cast<void**>(win) = game::Rva(kRvaBaseVtbl);
        *reinterpret_cast<void**>(win + 0x40) = game::Rva(kRvaFactoryVtbl);
        *reinterpret_cast<uint32_t*>(win + 0x48) = kNativeTemplate;
        *reinterpret_cast<void**>(win + 0x4C) = desk;
        Fn<void(__fastcall*)(void*, void*, int, const char**)>(kRvaNameTable)(win + 0x50, nullptr, kElems, ElemNames());
        *reinterpret_cast<uint16_t*>(win + 0x70) = 0xFFFF;
        *reinterpret_cast<uint16_t*>(win + 0x72) = 0xFFFF;
        win[0x74] = 0;
        auto load = Fn<void(__fastcall*)(void*, void*, int, void*, void*, int)>(kRvaLoadTemplate);
        load(mgr, nullptr, 3, win + 0x40, win, 0x14);                 // FrameTemplateDefault: frame + parchment
        load(mgr, nullptr, kNativeTemplate, win + 0x40, win, 0x14);
        Fn<void(__fastcall*)(void*, void*, int)>(kRvaFocusInit)(win + 0x50, nullptr, 0);
        uint16_t out[2] = { 0xFFFF, 0xFFFF };
        const uint16_t* f = Fn<const uint16_t*(__fastcall*)(void*, void*, uint16_t*)>(kRvaFocusFirst)(win + 0x50, nullptr, out);
        if (f) { *reinterpret_cast<uint16_t*>(win + 0x70) = f[0]; *reinterpret_cast<uint16_t*>(win + 0x72) = f[1]; }
        Fn<void(__fastcall*)(void*, void*, void*)>(kRvaAddChild)(desk, nullptr, win);
        Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible)(win, nullptr, 0);
        g_win = win;
        // Value buttons become left/right selectors, like the game's Options rows (factory override 0x449670).
        int found = 0;
        for (int i = 0; i < kNativeRows; ++i) {
            auto* b = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kValue0 + i));
            if (!b) continue;
            ++found;
            *reinterpret_cast<int*>(b + 0x164) = 2;
            *reinterpret_cast<int*>(b + 0x168) = kCmdRow + 2 * i + 1;
            b[0x16C] = 1;
        }
        for (int i = kPick0; core::kDefinitive && i < kGo; ++i)   // Play's hero, version and settings: left and right too
            if (auto* b = ElemPtr(i)) {
                *reinterpret_cast<int*>(b + 0x164) = 2;
                *reinterpret_cast<int*>(b + 0x168) = i < kOpt0 ? kCmdPick + 2 * (i - kPick0) + 1 : kCmdRow + 2 * (kPlayRow + i - kOpt0) + 1;
                b[0x16C] = 1;
            }
        for(int i=0;i<4;++i)
            if(auto* b=ElemPtr(kStage0+i)) *reinterpret_cast<int*>(b+0x164)=1;
        MakePageArrows(static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kPages)));
        // v17: the lists' arrows stand at the row's edges and point inwards, as on New Game's chapters (its
        // factory 0x448EC0 gives them mode 1; the plain factory's 0 puts the arrows tight around the text).
        for (int i = 0; i < kHubRows + kSetRows + kButtons; ++i)
            if (auto* b = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kHub0 + i)))
                *reinterpret_cast<int*>(b + 0x164) = 1;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "menu", "Native window created (%d of %d value buttons)", found, kNativeRows);
        return found == kNativeRows;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("Native window: creating it faulted");
        g_win = nullptr;
        return false;
    }
}

void ApplyDisplayNow() {
    if (!g_displayDirty) return;
    g_displayDirty = false;
    display::DisplayManager::Instance().RequestLiveReset();
    Log("Display settings changed: resetting the device through the game's own recovery");
}

// ---- the game's own chapter and level windows -------------------------------------------------------
void WinText(uint8_t* w, int idx, const std::wstring& s) {
    __try { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(w + 0x50, nullptr, idx, &s); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void WinElem(uint8_t* w, int idx, int visible, int enabled) {   // -1: leave it
    __try {
        if (visible >= 0) Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemVisible)(w + 0x50, nullptr, idx, visible);
        if (enabled >= 0) Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemEnabled)(w + 0x50, nullptr, idx, enabled);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void WinLocks(uint8_t* w) {
    __try { Fn<void(__fastcall*)(void*, void*)>(kRvaNewGameLocks)(w, nullptr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// v31: the small line under a level: its name where it has one of its own, and the best rank in the mode that is on.
std::wstring LevelInfo(const std::wstring& name, int rank) {
    if (rank < 0) return name;
    const std::string l = gameplay::modemath::RankLetter(rank);
    const std::wstring letter(l.begin(), l.end());
    return name.empty() ? L"Best: " + letter : name + L"  (" + letter + L")";
}
// The game numbers every named element for the focus, our texts too, and the pad only moves to the next number: take the
// texts out and close the gap. Once per window; a text that is out already stays out.
void SkipInGrid(uint8_t* w, int first, int count) {
    __try {
        const int n = std::min(*reinterpret_cast<int*>(w + 0x50), 64);
        auto** all = *reinterpret_cast<uint8_t***>(w + 0x50 + 0x14);
        int16_t* pos[64] = {};
        for (int i = 0; i < n; ++i) pos[i] = all[i] ? reinterpret_cast<int16_t*>(all[i] + 0x14) : nullptr;
        for (int k = first; k < first + count; ++k) grid::Drop(pos, n, k, reinterpret_cast<int16_t*>(w + 0x70));
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
std::wstring ChapterRow(int id) {
    namespace rc = gameplay::random_chapter;
    if (!id) return L"Coming later";   // v30: Hard 2 grows chapter by chapter
    const std::wstring s = rc::HardStatus(id);
    // Short, the row is narrow; picking a chapter that isn't ready says the rest.
    const bool soon = s.rfind(L"Preparing", 0) == 0 || s == L"Waiting";
    return rc::HardChapterName(id) + (s == L"Ready" ? L"" : soon ? L" (wait)" : s == L"Not imported" ? L" (not imported)" : L" (failed)");
}

// The game's chapter window, if it is the one we know, with our name in its list.
uint8_t* ChapterWindow() {
    void* w = nullptr;
    uint32_t vt = 0, names = 0;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    if (!desk || !game::ReadPtr(desk + kDeskNewGame, w) || !w) return nullptr;
    auto* p = static_cast<uint8_t*>(w);
    if (!game::ReadU32(p, vt) || vt != uint32_t(reinterpret_cast<uintptr_t>(game::Rva(kRvaNewGameVtbl)))) return nullptr;
    return game::ReadU32(p + 0x50, names) && names == uint32_t(kNewGameClassicBox + 1) ? p : nullptr;
}
int Submenu() { uint32_t s = 6; return game::Desk() && game::ReadU32(static_cast<uint8_t*>(game::Desk()) + kDeskSubmenu, s) ? int(s) : 6; }
bool ElemEnabled(uint8_t* w, int idx) {
    __try {
        auto* e = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(w + 0x50, nullptr, idx));
        return e && !(*reinterpret_cast<uint32_t*>(e + 4) & 0x40u);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// Numbers a game window's focus steps: the elements in `order` from top to bottom, everything else out.
void WinGrid(uint8_t* w, const std::vector<int>& order, bool first) {
    const int* list = order.data();
    const int count = int(order.size());
    __try {
        const int n = std::min(*reinterpret_cast<int*>(w + 0x50), 64);
        auto** all = *reinterpret_cast<uint8_t***>(w + 0x50 + 0x14);
        for (int i = 0; i < n; ++i) {
            if (!all[i]) continue;
            uint32_t pos = grid::kNone;
            for (int k = 0; k < count; ++k) if (list[k] == i) pos = grid::Pos(k);
            *reinterpret_cast<uint32_t*>(all[i] + 0x14) = pos;
        }
        if (first) *reinterpret_cast<uint32_t*>(w + 0x70) = grid::Pos(0);   // the desktop takes it over when the window shows
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

uint8_t* LevelWindow(uint8_t* w) {   // the chapter window's own "which level" window, while it shows
    auto* p = *reinterpret_cast<uint8_t**>(w + 0x78);
    return p && !(*reinterpret_cast<uint32_t*>(p + 4) & 1) ? p : nullptr;
}

// Names the five chapters after the chosen set. now: at once, also while the window is hidden; first: with the focus on the first chapter.
void DressChapters(bool now = false, bool first = false) {
    static int last = -1;
    static double at = 0;
    static std::wstring shown[7];
    uint8_t* w = ChapterWindow();
    if (!w || (!now && ((*reinterpret_cast<uint32_t*>(w + 4) & 1) || LevelWindow(w)))) { last = -1; return; }   // behind the level window they are locked
    const int which = std::clamp(Cfg().chapter_levels, 0, 8);
    const bool fresh = now || last != which;
    if (!fresh && Now() - at < 0.25) return;
    at = Now();
    auto put = [&](int slot, int idx, const std::wstring& s) { if (fresh || shown[slot] != s) { shown[slot] = s; WinText(w, idx, s); } };
    if (which) put(5, kNewGameTitle, SetName(which));
    else if (const std::wstring* s = GameString(kStrNewGame)) put(5, kNewGameTitle, *s);
    // Classic Mode plays the original levels. With Rosso's its button is the sixth chapter, the Easter levels (HookNewGameCmd).
    const bool sixth = which == 6 && !core::kDefinitive;
    if (sixth) put(6, kNewGameClassic, ChapterRow(gameplay::random_chapter::HardId(6)));
    else if (const std::wstring* s = GameString(kStrClassicMode)) put(6, kNewGameClassic, *s);
    WinElem(w, kNewGameClassic, !which || sixth, !which || sixth);
    WinElem(w, kNewGameClassicBox, !which, -1);
    if (!which && fresh) WinLocks(w);
    std::vector<int> order;
    for (int i = 0; i < 5; ++i) {
        if (which) {
            const int id = gameplay::random_chapter::HardId(i + 1);
            put(i, kNewGameChapter0 + i, ChapterRow(id));
            WinElem(w, kNewGameLock0 + i, id || core::kDefinitive ? 0 : 1, -1);
            WinElem(w, kNewGameChapter0 + i, core::kDefinitive ? (id ? 1 : 0) : -1, id ? 1 : 0);
        } else if (fresh) {
            if (core::kDefinitive) WinElem(w, kNewGameChapter0 + i, 1, -1);
            if (const std::wstring* s = GameString(kStrChapter1 + uint32_t(i))) put(i, kNewGameChapter0 + i, *s);
        }
        if (fresh && ElemEnabled(w, kNewGameChapter0 + i)) order.push_back(kNewGameChapter0 + i);
    }
    if (fresh) {
        if (!which || sixth) order.push_back(kNewGameClassic);
        order.push_back(kNewGameBack);
        WinGrid(w, order, first);
    }
    last = which;
}

// Where the game names the chapter and the level of the one being played.
int HardPlaying(int& level) {
    int e = 0;
    const int hard = gameplay::random_chapter::CurrentHard();
    return hard && game::SessionLevel(e, level) && e == gameplay::random_chapter::kEpisode ? hard : 0;
}
// v112: a chapter made for Blizzard goes by the original's name.
std::wstring PlayedChapter(int hard) {
    const std::wstring* original = scit::random::IsCut(hard) ? GameString(kStrChapter1 + scit::random::HardChapterOf(hard) - 1) : nullptr;
    return original ? *original : gameplay::random_chapter::HardChapterName(hard);
}
void NamesText(void* names, int idx, const std::wstring* s) { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(names, nullptr, idx, s); }
void __fastcall TitleThunk(void* names, void*, int idx, const std::wstring* s) {
    int l = 0;
    if (const int hard = HardPlaying(l)) {
        const std::wstring own = PlayedChapter(hard);
        NamesText(names, idx, &own);
        return;
    }
    NamesText(names, idx, s);
}
// v50: the window after a level. The very last one of the way home has its own words.
const std::wstring kMerryChristmas = L"Merry Christmas, Santa!";
void __fastcall CompletedThunk(void* names, void* edx, int idx, const std::wstring* s) {
    int l = 0;
    if (HardPlaying(l) == scit::random::kHome + 5 && l == 4) { NamesText(names, idx, &kMerryChristmas); return; }
    TitleThunk(names, edx, idx, s);
}
int OldLevelNow();
std::wstring OldName(int n);
std::wstring HdNameNow();   // the Definitive edition: the HD game's level being played (empty: another one, or none)
void __fastcall NumberThunk(void* names, void*, int idx, const std::wstring* s) {
    int l = 0;
    if (const int hard = HardPlaying(l); hard && scit::random::IsNewHard(hard)) {
        const std::wstring own = (scit::random::IsRosso(hard) || scit::random::IsCut(hard) ? L"" : scit::random::IsAdvent(hard) ? L"Door " + std::to_wstring(scit::random::AdventDoor(hard, l)) + L": " : *s + L": ") + gameplay::random_chapter::HardStageName(hard, l);
        NamesText(names, idx, &own);
        return;
    }
    if (const int old = OldLevelNow()) { const std::wstring own = OldName(old); NamesText(names, idx, &own); return; }
    if (const std::wstring own = HdNameNow(); !own.empty()) { NamesText(names, idx, &own); return; }
    NamesText(names, idx, s);
}

// v40: the name over a chapter's first level, when it starts: the game's own words only know "Hard".
const std::wstring* __fastcall StartNameThunk(void* desk, void*, int base, int plus) {
    int l = 0;
    const int hard = base == 5 ? HardPlaying(l) : 0;
    if (hard) {
        static std::wstring own;
        own = PlayedChapter(hard);
        return &own;
    }
    return Fn<const std::wstring*(__fastcall*)(void*, void*, int, int)>(kRvaGetText)(desk, nullptr, base, plus);
}
bool ShowCaption(const std::wstring& text, float before) {   // the same lettering, for a level's own name
    void* desk = game::Desk();
    void* call_to = game::Rva(kRvaCaption);
    if (!desk || memcmp(call_to, kCaptionSig, sizeof kCaptionSig) != 0) return false;
    const std::wstring* words = &text;
    const float all = 5.6f;   // as the game's own
    __try {
        __asm {
            movss xmm2, all
            movss xmm3, before
            mov ecx, desk
            push words
            call call_to
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// Each new level says its name: at once, or after the chapter's name at a first level.
int OldLevelNow();
std::wstring OldName(int n);
void NameLevel() {
    static int wasE = 0, wasL = 0;
    static void* wasP = nullptr;
    static bool due = false;
    static double since = 0;
    int e = 0, l = 0;
    const int old = OldLevelNow();   // the Definitive edition: a level of 2002
    if (!game::InLevel() || (!old && !game::SessionLevel(e, l))) { wasE = 0; due = false; return; }
    if (old) { e = -1; l = old; }
    void* p = game::Level();
    int n = 0;
    const int hard = HardPlaying(n);
    const bool first = l == 1;
    if (e != wasE || l != wasL || p != wasP) {
        wasE = e; wasL = l; wasP = p;
        due = old || core::kDefinitive || (hard && (!first || scit::random::IsNewHard(hard)));
        since = Now();
    }
    if (!due || (!hard && !old && !core::kDefinitive) || Now() - since < 0.2) return;
    if (first) {   // the chapter's name is on screen: wait for it
        void* win = nullptr;
        uint32_t flags = 0;
        if (Now() - since < 3.0 || !game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + kDeskCaption, win) || !win ||
            !game::ReadU32(static_cast<uint8_t*>(win) + 4, flags) || !(flags & 1u)) return;
    }
    due = false;
    const std::wstring name = old ? OldName(old) : core::kDefinitive && !hard ? HdNameNow() : gameplay::random_chapter::HardStageName(hard, l);
    if (name.empty()) return;
    const bool ok = ShowCaption(name, first ? 0.3f : 2.0f);
    std::string plain;
    for (wchar_t c : name) plain += char(c);
    Log(ok ? "Level name shown: %s" : "The caption differs: no level name for %s", plain.c_str());
}

void DressLevels(uint8_t* p, int hard, int episode) {   // v31
    SkipInGrid(p, kPickInfo0, 4);
    for (int i = 0; i < 4; ++i) {
        const std::wstring name = hard && scit::random::IsNewHard(hard) ? gameplay::random_chapter::HardStageName(hard, i + 1) : L"";
        if (core::kDefinitive) {   // Rosso's levels go by their own numbers, on the button itself
            WinText(p, kPickLevel0 + i, hard ? gameplay::random_chapter::HardStageName(hard, i + 1) : LevelName(0, std::max(0, episode - 1), i));
            WinText(p, kPickInfo0 + i, L"");
            continue;
        }
        WinText(p, kPickInfo0 + i, LevelInfo(name, Cfg().ranks ? gameplay::modes::BestRank(hard, episode, i + 1, gameplay::modes::RecordMode(Cfg())) : -1));
    }
}

// The chapter window's own commands. With levels of the mod chosen, a chapter opens the game's level window as episode 6,
// under its own name and with all four levels open; picking one puts that chapter's files in place and goes on as ever.
using PFN_WinCmd = bool(__fastcall*)(void*, void*, int, int, int);
PFN_WinCmd g_realNewGameCmd = nullptr;
int g_pickHard = 0;
// The Definitive edition: a chapter with fewer than four levels has them at the end of the slot; the first buttons go away, and
// out of the focus's steps. The window is one for all chapters, so its steps are kept as they were and put back first.
void TrimLevels(uint8_t* p, int first) {
    static int16_t was[64][2];
    static uint8_t* of = nullptr;
    if (first <= 1 && !of) return;   // nothing was ever taken out
    __try {
        const int n = std::min(*reinterpret_cast<int*>(p + 0x50), 64);
        auto** all = *reinterpret_cast<uint8_t***>(p + 0x50 + 0x14);
        for (int i = 0; i < n; ++i) {
            if (!all[i]) continue;
            auto* pos = reinterpret_cast<int16_t*>(all[i] + 0x14);
            for (int k = 0; k < 2; ++k) if (of == p) pos[k] = was[i][k]; else was[i][k] = pos[k];
        }
        of = p;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    for (int i = 0; i < 4; ++i) {
        const bool here = i + 1 >= first;
        WinElem(p, kPickLevel0 + i, here, here ? -1 : 0);
        WinElem(p, kPickInfo0 + i, here, -1);
    }
    if (first > 1) SkipInGrid(p, kPickLevel0, first - 1);
}
bool __fastcall HookNewGameCmd(void* win, void* edx, int a, int cmd, int param) {
    namespace rc = gameplay::random_chapter;
    auto* w = static_cast<uint8_t*>(win);
    if (cmd == kCmdClassic && Cfg().chapter_levels == 6 && !core::kDefinitive) { cmd = kCmdChapter; param = 5; }   // the sixth chapter
    if (cmd == 0x0C) {
        g_pickHard = 0;
        if (Cfg().chapter_levels && param >= 0 && param < ChaptersIn(Cfg().chapter_levels)) {
            const int id = rc::HardId(param + 1);
            if (!id) { PlayMenuSound(4); return true; }
            if (rc::HardStatus(id) != L"Ready") {   // says why, and has it built next
                rc::StartHard(id);
                PlayMenuSound(4);
                return true;
            }
            const bool r = g_realNewGameCmd(win, edx, a, cmd, rc::kEpisode - 1);
            if (uint8_t* p = LevelWindow(w)) {
                g_pickHard = id;
                WinText(p, kPickTitle, rc::HardChapterName(id));
                for (int i = 0; i < 4; ++i) { WinElem(p, kPickLevel0 + i, -1, 1); WinElem(p, kPickLock0 + i, 0, -1); }
                DressLevels(p, id, 0);
                TrimLevels(p, scit::random::FirstLevelOf(id));
            }
            Log("Chapter selection: %s, which level?", rc::IdText(id).c_str());
            return r;
        }
        const bool r = g_realNewGameCmd(win, edx, a, cmd, param);
        if (uint8_t* p = LevelWindow(w)) { DressLevels(p, 0, param + 1); TrimLevels(p, 1); }
        return r;
    } else if (cmd == kCmdPlayLevel && g_pickHard) {
        const int id = g_pickHard;
        if (!rc::StartHard(id)) { PlayMenuSound(4); return true; }
        Log("Starting %s", (rc::IdText(id) + ", level " + std::to_string(param + 1)).c_str());
    }
    const bool levels = cmd == kCmdBack && LevelWindow(w);
    const bool r = g_realNewGameCmd(win, edx, a, cmd, param);
    if (levels) DressChapters(true);   // the chapters are in front again, with the savegame's locks: ours at once
    return r;
}

void Close(bool save) {
    if (!g_open) return;
    audio::music::EndPreview();
    UndoDisplay();
    g_open = false;
    const bool options = g_view != View::Sets;
    SetWindowVisible(false);
    SetGameMenusEnabled(true);
    PlayMenuSound(0);
    ApplyDisplayNow();
    NormalizeMasters(Cfg());
    if (save && !Cfg().fpsShell) PresetsEnd();
    if (save) core::PluginMain::Instance().SaveConfig();
    g_holdKeys.Begin(Now());   // the closing Esc / B must not reach the game
    g_holdPad.Begin(Now());
    if (options) Log("Mod Options closed (%s menu), settings saved", g_fromPause ? "pause" : "main");
}

#include "menu/definitive_play.inc"
void OneMixer() {   // the game's own volumes and the mod's become one set, once
    auto& c=Cfg();
    if(c.unifiedAudio)return;
    int index=0;
    for(float* v:{&c.interface_volume,&c.fx_volume,&c.ambient_volume,&c.music_volume,&c.voices_volume})
        *v=std::sqrt(std::clamp(audio::AudioMixer::Instance().Effective(index++),0.f,1.f));
    c.unifiedAudio=true;
    for(float* v:{&c.blizzard_snd_weapons,&c.blizzard_snd_hits,&c.blizzard_snd_pickups}) *v*=c.blizzard_snd_all;
    c.blizzard_snd_all=1;
}
bool Open(bool fromPause, bool sets = false) {   // sets: "Choose your levels" instead of Mod Options
    if (!g_tried) { g_tried = true; if (!Create()) { g_available = false; return false; } }
    if (!g_win) return false;
    if (g_open) return true;
    g_fromPause = fromPause;
    SetGameMenusEnabled(false);
    if (!SetWindowVisible(true)) { SetGameMenusEnabled(true); return false; }
    g_open = true;
    g_openedAt = Now();
    if(sets)g_hubFrom=kNewGameGroup;
    if (sets) {   // v74: the Play screen, on its Start
        PresetsBegin();
        if (core::kDefinitive) { OpenPlay(); Log("Play: %s", Narrow(SetName(Cfg().chapter_levels)).c_str()); return true; }
        ShowPageButton(kNewGameGroup, L"Start");
        Log("Play: style, levels and difficulty");
        return true;
    }
    if(!Cfg().fpsShell){g_hubFrom=kMainGroup;g_coopFromFirst=false;PresetsBegin();}
    OneMixer();
    branch=Branch::Root; ShowHub(0);return true;
}
// ---- co-op ----
bool OpenTogether();                       // its page in the frame of the edition's other screens (front.inc, definitive_flow.inc)
bool CanChooseForBoth() { return gameplay::coop::Active() && gameplay::coop::Leading() && !game::InLevel(); }
void CoopChoose() {
    if (!CanChooseForBoth()) return;
    if (core::kDefinitive) { Close(true); OpenGames(); }
    else ShowPageButton(kNewGameGroup, L"Start");
}
// A friend has joined: whoever is in the main menu sees the page with the two of them, whichever way they came together.
void CoopTick() {
    static bool was = false, due = false;
    static double seen = 0;
    const bool on = gameplay::coop::Active() && !Cfg().coop_loopback;
    if (on && !was) { due = true; seen = 0; }
    was = on;
    if (!on || game::InLevel()) due = false;
    if (due && g_available && (g_open ? !g_fromPause : game::WindowVisible(game::kDeskMainMenu))) {
        if (!seen) seen = Now();
        if (Now() - seen < 0.6) return;   // the main menu has just come up
        due = false;
        if (core::kDefinitive || FrontMode()) { if (g_open) Close(true); OpenTogether(); }
        else if (Open(false)) { g_coopFromFirst = true; OpenGroup(kCoopGroup); }
    }
}
// v41: a set was chosen: the game's own New Game window opens with its chapters.
void PickSet(int row) {
    UseLevels(LevelSet(row));
    Close(false);
    core::PluginMain::Instance().SaveConfig();
    Log("Levels: %s", Narrow(SetName(Cfg().chapter_levels)).c_str());
    DressChapters(true, true);   // before it shows: the focus is taken over then
    if (!GameCommand(kCmdNewGame, 0)) return;
    DressChapters(true);         // and after: showing it sets the savegame's locks
    g_fromSets = true;
}
void BackToSets() { g_fromSets = false; Open(false, true); }
// v74: Start on the Play screen: the game's own New Game window opens with the chapters of the levels chosen.
void StartPlay() {
    Close(true);
    Log("Play: %s, levels %s", Narrow(core::styles::NameNow(Cfg())).c_str(), Narrow(SetName(Cfg().chapter_levels)).c_str());
    DressChapters(true, true);   // before it shows: the focus is taken over then
    if (!GameCommand(kCmdNewGame, 0)) return;
    DressChapters(true);         // and after: showing it sets the savegame's locks
    g_fromSets = true;
}
void StartLongNight() {
    Log("Long Night chosen");
    night::Begin();
    if (night::On()) Close(true);
    else PlayMenuSound(4);   // its levels are still being made: the notice under the menu says so
}

int PlayDir(int dir);
bool RowCommand(int cmd) {
    const int r = (cmd - kCmdRow) / 2;
    int dir = (cmd - kCmdRow) % 2 ? 1 : -1;
    if (PlayPage()) dir = PlayDir(dir);
    if (g_view != View::Page) return true;
    if (Row* row = ShownAt(r)) {
        if (row->action) {
            Close(true);
            row->step(dir);
            return true;
        }
        if(row->display && !core::kDefinitive){   // the Definitive edition has no "Keep changes": what was chosen stays
            if(!displayUntil)oldDisplay=Cfg();
            displayUntil=Now()+15.;
        }
        // v91: a click on one of a row's pills sets that one (by steps, so whatever a step does besides happens too).
        int pill = -1;
        if (ShapeOf(*row) == Shape::Pills && !FocusDesk() && !PlayPage()) {
            Place p;
            float tx = 0, ty = 0;
            if (WindowPlace(p) && MouseIn(p, tx, ty) && std::fabs(ty - (kRowTop + kRowPitch * (float(r) + 0.5f))) < kRowPitch * 0.5f)
                pill = PillAt(row->names.size(), tx);
        }
        if (pill >= 0) for (size_t n = 0; n < row->names.size() && row->pick() != pill; ++n) row->step(1);
        else row->step(dir);
        NormalizeMasters(Cfg());
        if (row->display) { g_displayDirty = true; g_displayChangedAt = Now(); }
        audio::AudioMixer::Instance().Apply(Cfg());
        char label[64], value[64];
        WideCharToMultiByte(CP_UTF8, 0, LabelOf(*row).c_str(), -1, label, sizeof label, nullptr, nullptr);
        WideCharToMultiByte(CP_UTF8, 0, row->value().c_str(), -1, value, sizeof value, nullptr, nullptr);
        Log("%s -> %s", label, value);
    }
    Refresh();
    PlayMenuSound(3);
    return true;
}

bool ButtonCommand(int i) {   // v41
    const int k = i - kButtonFirst[g_buttonSet];
    if (g_view != View::Page || k < 0 || size_t(k) >= g_buttons.size()) return true;
    Row* row = g_buttons[size_t(k)];
    if (row->open) { row->open(); PlayMenuSound(0); return true; }
    Close(true);
    row->step(1);
    return true;
}

void Applied() { NormalizeMasters(Cfg()); audio::AudioMixer::Instance().Apply(Cfg()); }
// v74: a place of My styles. An empty one takes how the game plays now; a filled one asks what to do with it.
void PickSlot(int i) {
    if (i < 0 || i >= core::styles::kSlots) return;
    g_slot = i;
    if (g_shelf.has[i]) { ShowList(View::SlotAct, 0); return; }
    SaveSlot(i);
    Log("My style %s saved: %s", std::to_string(i + 1).c_str(), Narrow(core::styles::Built(Cfg())).c_str());
    ShowList(View::Slots, i);
}
void PickSlotAct(int i) {
    if (i == 0) {
        { const auto before=Cfg(); core::styles::Go(Cfg(), g_presets, g_shelf, { 1, g_slot }); core::CopyShared(Cfg(),before); }
        Applied();
        Log("My style %s chosen", std::to_string(g_slot + 1).c_str());
        ShowPageButton(g_listFrom, L"My styles");
        return;
    }
    if (i == 1) { SaveSlot(g_slot); Log("My style %s saved over: %s", std::to_string(g_slot + 1).c_str(), Narrow(core::styles::Built(Cfg())).c_str()); }
    else if (i == 2) { g_presets.Keep(Cfg()); ClearSlot(g_slot); g_presets.Keep(Cfg()); Log("My style %s deleted", std::to_string(g_slot + 1).c_str()); }
    ShowList(View::Slots, g_slot);
}

// Back / B / Esc, v40: always one step: a page to the list under All settings, that list and Co-op to the first page; v48: a question to the one
// before it. The first page and the choice of levels close.
void GoBack() {
    if(g_view==View::Levels){OpenPlay();PlayMenuSound(0);return;}
    if(g_view==View::Games){Close(true);return;}
    if(PlayPage()){BackToLevels();PlayMenuSound(0);return;}
    if(g_view==View::Stage){ShowList(View::Chapter,g_playChapter);return;}
    if(g_view==View::Chapter){ShowList(View::Campaign,SetRowOf(g_playSet));return;}
    if(g_view==View::Campaign){Close(false);return;}
    if(Cfg().fpsShell){
        audio::music::EndPreview();
        if(displayUntil){UndoDisplay();ApplyDisplayNow();}
        if(g_view==View::Hub || g_cat==kPlayGroup) Close(true);
        else ShowHub(g_cat==9?6:g_cat);
        return;
    }
    if (g_view == View::Sets) { Close(false); return; }
    audio::music::EndPreview();
    if(displayUntil){UndoDisplay();ApplyDisplayNow();}
    if(g_view==View::Hub && Combined() && branch!=Branch::Root && g_hubFrom!=kNewGameGroup){
        int focus=branch==Branch::Platform?0:1;
        branch=Branch::Root; ShowHub(focus);return;
    }
    if(g_view==View::Hub && g_hubFrom!=kNewGameGroup){Close(true);return;}
    if (g_view == View::Page && (g_cat == kPlayGroup || g_cat == kNewGameGroup)) { Close(true); return; }   // v68: back to the main menu
    if (g_view == View::Hub) ShowPageButton(g_hubFrom, g_hubFrom == kNewGameGroup ? L"Customise" : L"All settings");
    else if (g_view == View::Slots) ShowPageButton(g_listFrom, L"My styles");
    else if (g_view == View::SlotAct) ShowList(View::Slots, g_slot);
    else if (g_cat == kCoopGroup && g_coopFromFirst) ShowFirst(L"Co-op");
    else if (core::BlizzardOnly(Cfg())) ShowFirst(Categories()[size_t(g_cat)].name);   // v64: it has no list, its first page has the buttons
    else {
        const auto& groups=HubGroups();
        auto it=std::find(groups.begin(),groups.end(),g_cat);
        ShowHub(it==groups.end()?0:int(it-groups.begin()));
    }
    PlayMenuSound(0);
}

bool HubCommand(int i) {
    if (g_view == View::Sets) { if (i >= 0 && i < kLevelSets) PickSet(i); return true; }
    if (!IsList() || i < 0 || i >= int(g_list.names.size())) return true;
    switch (g_view) {
    case View::Campaign:
        if(g_playSet!=LevelSet(i))g_playChapter=g_playLevel=0;
        g_playSet=LevelSet(i);
        ShowList(View::Chapter,g_playChapter);
        break;
    case View::Chapter:
        if(g_playSet && !CampaignId(i+1)){PlayMenuSound(4);return true;}
        if(g_playChapter!=i)g_playLevel=0;
        g_playChapter=i;
        ShowList(View::Stage,g_playLevel);
        break;
    case View::Stage:{
        int id=CampaignId(g_playChapter+1);
        if((g_playSet && !id) || (id && gameplay::random_chapter::HardStatus(id)!=L"Ready")){
            if(id)gameplay::random_chapter::StartHard(id);
            Refresh();PlayMenuSound(4);return true;
        }
        g_playLevel=i;
        Close(true);
        LaunchBlizzard();
        return true;
    }
    case View::Slots: PickSlot(i); break;
    case View::SlotAct: PickSlotAct(i); break;
    default: {
        g_coopFromFirst=false;
        const int group=Cfg().fpsShell?(i==6?9:i):HubGroups()[i];
        if(group<0){branch=group==kPlatformLink?Branch::Platform:Branch::Blizzard;ShowHub(0);}
        else OpenGroup(group);
    }
    }
    PlayMenuSound(0);
    return true;
}

bool __fastcall HookDeskCommand(void* desk, void* edx, int a, int cmd, int param) {
    game::SetDesk(desk);
    if (g_optQuiet) return true;
    if (g_open) {
        if (cmd == kCmdBack) { GoBack(); return true; }
        if (cmd >= kCmdRow && cmd < kCmdRow + 2 * kNativeRows) return RowCommand(cmd);
        if (cmd == kCmdPage || cmd == kCmdPage + 1) { ChangePage(cmd == kCmdPage ? -1 : 1, true); return true; }
        if (cmd >= kCmdHub && cmd < kCmdHub + kHubRows) return HubCommand(cmd - kCmdHub);
        if (cmd >= kCmdButton && cmd < kCmdButton + kButtons) return ButtonCommand(cmd - kCmdButton);
        if (core::kDefinitive && PlayCommand(cmd)) return true;
    }
    if (core::kDefinitive ? BookCommand(cmd) : FrontCommand(cmd)) return true;
    if (cmd == kCmdModOptionsMain || cmd == kCmdModOptionsPause) {
        if (g_available) Open(cmd == kCmdModOptionsPause);
        return true;
    }
    if (core::kDefinitive && cmd == kCmdCoopMain) { OpenTogether(); return true; }
    if (cmd == kCmdPlayLevel) gameplay::heroes::Asked(param >> 8);
    if (cmd == 9 && (core::kDefinitive || !gameplay::coop::Active())) { NextAgainChapter(); NextRossoChapter(); NextCutChapter(); }
    if (core::kDefinitive && cmd == 0x45 && g_available) { if (Open(false)) OpenGroup(0); return true; }   // Characters
    if(!Cfg().fpsShell && cmd==0x45 && g_available)return Open(false,true);
    if(!Cfg().fpsShell && cmd==0x44 && g_available){
        if(Open(true)){
            OpenGroup(2);
            if(Combined() && shooter::Active()){   // v91: in Blizzard, its aim and keys first
                for(int i=0;i<int(g_shown.size());++i)
                    if(g_shown[size_t(i)]->header && g_shown[size_t(i)]->label==L"Aim in Blizzard"){g_scroll=i;Refresh();FocusRow(i+1);break;}
            }
        }
        return true;
    }
    if(cmd==0x43 && game::InLevel())return RequestRestartLevel();
    if(Cfg().fpsShell && cmd==0x44 && g_available){   // v91: not cmd 3, the main menu's Help, which opened Aim
        if(Open(game::InLevel()))OpenGroup(2);
        return true;
    }
    if (cmd == kCmdBlizzard) {   // v54: the shooter mode, from the main menu
        Log("Blizzard chosen in the main menu");
        if (g_available && Open(false)) ShowList(View::Campaign,SetRowOf(g_playSet));   // v68: which level first
        else shooter::Begin();
        return true;
    }
    // v41: Start Game asks which levels first, and the chapters' Cancel comes back to that.
    if (cmd == kCmdNewGame) {
        g_fromSets = false;
        if (!core::BlizzardOnly(Cfg()) && g_available && g_realNewGameCmd && ChapterWindow() && (core::kDefinitive || gameplay::random_chapter::HaveChapters()) && Open(false, true)){if(!Combined() && !core::kDefinitive){StartPlay();g_fromSets=false;}return true;}
        Cfg().chapter_levels = 0;   // nothing to choose from: the original levels, as ever
        DressChapters(true, true);
    }
    if (cmd == kCmdChapter || cmd == kCmdClassic || cmd == kCmdPlayLevel) g_fromSets = false;
    const bool chapters = cmd == kCmdBack && g_fromSets && Submenu() == 1;
    const bool r = g_realCmd(desk, edx, a, cmd, param);
    if(originalOpen && cmd==kCmdBack){
        ReadOriginalMix();
        originalOpen=false;
        core::PluginMain::Instance().SaveConfig();
    }
    if (chapters) BackToSets();
    return r;
}

// Keyboard / controller focus. A menu window only lets focus visit the elements named in its name table
// (built by 0x47FF60 from a static array: `push names; push count`), so "ModOptions" is appended to the
// main menu's and the pause menu's arrays before the game builds those windows. Appending keeps every
// index the game uses.
void AddButtonToFocusOrder() {
    struct Site { uint32_t pushNames, pushCount, names; uint8_t count; const char* what; std::vector<const char*> own; };
    static std::vector<Site> sites = {
        { 0x4255F, 0x42564, 0x38C6D0, 7, "main", { "ModOptions", "Blizzard" } },             // window ctor of template 1 (MainMenu)
        { 0x2C6EF, 0x2C6F4, 0x38C5BC, 9, "pause", { "ModOptions" } },            // template 2 (IngameMenu)
        { 0x48D3B, 0x48D40, 0x38C6F8, 13, "chapter", { "FrameClassic" } },       // template 4 (NewGame), v41
        { 0x2ADDA, 0x2ADDF, 0x38C3D4, 11, "level", { "LevelInfo0", "LevelInfo1", "LevelInfo2", "LevelInfo3" } },   // template 20, v31
    };
    static const char* lists[4][16];
    if(Combined())sites[0].own={"Blizzard"};
    if (!core::HasBlizzard(Cfg()) && sites[0].own.size() == 2) sites[0].own.pop_back();   // v64: no such button
    if (FrontMode()) sites[0].own = { "Coop", "GoOn", "GoOnInfo", "Extras", "ExtrasBack" };
    if (core::kDefinitive) sites[0].own = { "ModOptions", "Coop", "GoOn", "GoOnInfo", "Extras", "ExtrasBack", "AddGames", "ExtrasHead" };
    for (size_t i = 0; i < sites.size(); ++i) {
        const Site& s = sites[i];
        uint8_t* pn = game::Rva<uint8_t>(s.pushNames);
        uint8_t* pc = game::Rva<uint8_t>(s.pushCount);
        const char** orig = game::Rva<const char*>(s.names);
        uint32_t imm;
        memcpy(&imm, pn + 1, 4);
        if (pn[0] != 0x68 || imm != uint32_t(reinterpret_cast<uintptr_t>(orig)) || pc[0] != 0x6A || pc[1] != s.count) {
            Log("The %s menu's name list differs: %s is mouse-only there", s.what, s.own[0]);
            continue;
        }
        for (int k = 0; k < s.count; ++k) lists[i][k] = orig[k];
        for (size_t k = 0; k < s.own.size(); ++k) lists[i][s.count + k] = s.own[k];
        const uint32_t mine = uint32_t(reinterpret_cast<uintptr_t>(&lists[i][0]));
        DWORD old;
        if (!VirtualProtect(pn, 8, PAGE_EXECUTE_READWRITE, &old)) continue;
        memcpy(pn + 1, &mine, 4);
        pc[1] = uint8_t(s.count + s.own.size());
        if (i == 0) g_mainNames.assign(lists[0], lists[0] + s.count + s.own.size());
        VirtualProtect(pn, 8, old, &old);
        FlushInstructionCache(GetCurrentProcess(), pn, 8);
    }
}

bool __fastcall HookDeskCommand(void* desk, void* edx, int a, int cmd, int param);
bool BackDown() {
    const bool pad = (g_pad.load() & XINPUT_GAMEPAD_B) != 0;
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool esc = pid == GetCurrentProcessId() && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    return pad || esc;
}

// v97: B goes back in the game's own windows of the main menu too (the chapters, their levels, Leaderboards, Help, Credits). There
// the game takes B as the right mouse button, which does nothing: only their Cancel closed them. If a press did change something
// (another window, a level), nothing more happens.
void PadBack() {
    static bool was = false;
    static double pressed = -1;
    static int submenu = 6;
    static bool levels = false;
    const auto picking = [] { uint8_t* w = ChapterWindow(); return w && LevelWindow(w) != nullptr; };
    const bool b = (g_pad.load() & XINPUT_GAMEPAD_B) != 0, fresh = b && !was;
    was = b;
    if (g_open || g_front || g_bookOpen || g_holdPad.On() || game::InLevel() || !game::WindowVisible(game::kDeskMainMenu)) { pressed = -1; return; }
    if (fresh && Submenu() != 6) {
        pressed = Now();
        submenu = Submenu();
        levels = submenu == 1 && picking();
        return;
    }
    if (pressed < 0 || Now() - pressed < 0.06) return;
    pressed = -1;
    if (Submenu() != submenu || (submenu == 1 && picking()) != levels) return;
    PlayMenuSound(0);
    if (levels) HookNewGameCmd(ChapterWindow(), nullptr, 0, kCmdBack, 0);
    else HookDeskCommand(game::Desk(), nullptr, 0, kCmdBack, 0);
}

// v17: which hints to show: a pad button, or any key / mouse move since.
void TrackInput() {
    static POINT last{};
    POINT p{};
    GetCursorPos(&p);
    const bool mouse = p.x != last.x || p.y != last.y;
    last = p;
    bool key = false;
    for (int vk : { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_ESCAPE, VK_SPACE, int('Q'), int('E'), int('W'), int('A'), int('S'), int('D') })
        key |= (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (g_pad.load()) g_usingPad = true;
    else if (mouse || key) g_usingPad = false;
}

#include "menu/together.inc"
// Each edition has its own way into a level, Settings and pause page; the other one's are not in the DLL.
#ifdef SCIT_DEFINITIVE_BUILD
#include "menu/definitive_front.inc"
#include "menu/definitive_flow.inc"
int g_front = 0;
bool FrontCommand(int) { return false; }
bool OpenFront(int) { return false; }
void CloseFront(bool) {}
#else
#include "menu/front.inc"
void CloseBook(bool) {}
bool BookCommand(int) { return false; }
bool OpenGames() { return false; }
#endif

void RunRestart() {
    if (g_restartStage == 0) return;
    if (!game::InLevel()) { g_restartStage = 0; return; }
    if (g_restartStage < 0) {   // v122: asked for by the partner's game
        if (!ClosePausePage()) return;
        g_restartStage = 1;
    }
    if (g_restartStage == 1) {
        if (game::WindowVisible(game::kDeskPauseMenu)) GameCommand(kCmdContinue, 0);
        g_restartStage = 2;
        g_restartAt = Now();
        return;
    }
    if (g_restartStage == 2) {
        if (game::PauseWindow() && Now() - g_restartAt < 1.5) return;   // give the pause menu time to go
        g_restartStage = 3;
    }
    g_restartStage = 0;
    int e = 0, l = 0;
    if (game::PauseWindow() || !game::SessionLevel(e, l)) { Log("Restart skipped (paused or no level)"); return; }
    char buf[64];
    snprintf(buf, sizeof buf, "%d-%d", e, l);
    Log("Restarting level %s", buf);
    gameplay::GameplayQol::Instance().OnLevelRestart();
    // v120: this runs in the mod's own frame, where a command for a level is not heard (game_api.cpp, CommandsCount), and the level counts as over
    // first (LevelOver): without the two it did nothing at all.
    if (!e) { StartOld(l); return; }
#ifdef SCIT_DEFINITIVE_BUILD
    Later(kCmdPlayLevel, (e << 8) | l);
#else
    Command(kCmdPlayLevel, (e << 8) | l);
#endif
}

// ---- v16 menu tour: every screen of the window photographed once (menu_tour = true) ----
struct TourStep { int cat = -1, page = -1, row = 0; std::wstring name; std::function<void()> show; };
std::vector<TourStep> g_tour;
int g_tourAt = -1, g_tourWait = 0;
double g_tourMenuSince = 0;
bool g_tourShots = false;   // F9 takes a shot any time once the tour key was on in this run

std::wstring ShotName(int n, const std::wstring& what) {
    std::wstring s;
    for (wchar_t c : what) s += (iswalnum(c) ? c : L'-');
    wchar_t b[16];
    swprintf_s(b, L"%02d-", n);
    return b + s;
}

void BuildTour() {
    g_tour.clear();
    int n = 0;
    if(Combined()){
        g_tour.push_back({-1,-1,0,ShotName(n++,L"settings"),[]{branch=Branch::Root;ShowHub(0);}});
        for(int id:{6,0,11,2,14,13,3,9,4}){
            for(int pi:Categories()[id].pages){
                if(!Shows(pi))continue;
                if(!Pages()[size_t(pi)].scrolls){g_tour.push_back({id,pi,0,ShotName(n++,Pages()[pi].name),{}});continue;}
                // v91: a list, eight rows at a time down to its end
                int shown=0;
                for(const Row& r:Pages()[size_t(pi)].rows)shown+=(!r.visible || r.visible())?1:0;
                for(int from=0;;from+=kNativeRows){
                    const int top=std::min(from,std::max(0,shown-kNativeRows));
                    g_tour.push_back({-1,-1,0,ShotName(n++,std::wstring(Pages()[pi].name)+L"-"+std::to_wstring(top+1)),[id,top]{OpenGroup(id);g_scroll=top;Refresh();}});
                    if(top+kNativeRows>=shown)break;
                }
            }
        }
        for(int gun=0;gun<8;++gun){
            g_tour.push_back({-1,-1,0,ShotName(gun,L"arsenal"),[gun]{
                previewWeapon=gun; previewMotion=2;
                OpenGroup(14);
            }});
        }
        // v97: the screens the tour never saw.
        for(int set=0;set<7;++set)
            g_tour.push_back({-1,-1,0,ShotName(set,L"play-blizzard"),[set]{g_playSet=LevelSet(set);OpenGroup(kPlayGroup);FocusRow(set?1:0);}});
        g_tour.push_back({-1,-1,0,L"play-platform",[]{g_playSet=0;ShowPageButton(kNewGameGroup,L"Start");}});
        g_tour.push_back({-1,-1,0,L"my-styles",[]{g_listFrom=kMainGroup;ShowSlots();}});
        g_tour.push_back({-1,-1,0,L"my-style",[]{g_slot=0;ShowList(View::SlotAct,0);}});
        g_tour.push_back({-1,-1,0,L"settings-return",[]{previewMotion=0;previewWeapon=1;branch=Branch::Root;ShowHub(0);}});
        return;
    }
    for (size_t k = 0; k < size_t(kAllGroups); ++k)
        g_tour.push_back({ int(k), -1, 0, ShotName(n++, std::wstring(L"hub-") + Categories()[k].name), {} });
    g_tour.push_back({ -1, -1, 0, ShotName(n++, L"first"), [] { ShowFirst(L"All settings"); } });
    g_tour.push_back({ -1, -1, 0, ShotName(n++, L"play"), [] { ShowPageButton(kNewGameGroup, L"Start"); } });   // v74
    g_tour.push_back({ -1, -1, 0, ShotName(n++, L"my-styles"), [] { g_listFrom = kMainGroup; ShowSlots(); } });
    g_tour.push_back({ -1, -1, 0, ShotName(n++, L"my-style"), [] { g_slot = 0; ShowList(View::SlotAct, 0); } });
    for (size_t k = 0; k < Categories().size(); ++k)
        for (int pi : Categories()[k].pages) {
            int shown = 0;
            for (Row& r : Pages()[size_t(pi)].rows) shown += (!r.visible || r.visible()) ? 1 : 0;
            shown = std::min(shown, kNativeRows);
            for (int r = 0; r < shown; ++r)
                g_tour.push_back({ int(k), pi, r, ShotName(n++, std::wstring(Pages()[size_t(pi)].name) + L"-row" + std::to_wstring(r + 1)), {} });
        }
}

// ---- v17 controller self-test: after the photographs, the pad's buttons are pressed through the mod's own
// XInput hook (no system input), and the log says where the focus went.
struct PadStep { WORD button; const char* what; std::function<void()> before; std::function<bool()> ok; std::wstring shot; bool stop = false; };   // stop: when wrong, the rest is left (it could start a level)
std::vector<PadStep> g_pads;
int g_padAt = -1, g_padStage = 0, g_padBad = 0;
double g_padSince = 0;
std::atomic<bool> g_testAhead{ false }, g_testBack{ false };
std::atomic<int> g_testPad{ -1 };   // -1 = not running, else the buttons held

bool __fastcall HookDeskCommand(void* desk, void* edx, int a, int cmd, int param);
void BuildPadTest() {
    g_pads.clear();
    g_padBad = 0;
    auto add = [](WORD b, const char* what, std::function<bool()> ok, std::wstring shot = L"", std::function<void()> before = {}) {
        g_pads.push_back({ b, what, std::move(before), std::move(ok), std::move(shot) });
    };
    auto at = [](int elem) { return [elem] { return FocusedElem() == elem; }; };
    if(Combined()){   // v91: Settings is one list of categories (HubGroups): Game, Santa, Enemies, Camera, Weapons, ...
        const auto list=[](int cat){return [cat]{return g_view==View::Page && g_cat==cat;};};
        const auto row=[](const wchar_t* label){return [label]{   // a row of the list, scrolled to and focused
            for(int i=0;i<int(g_shown.size());++i)if(g_shown[size_t(i)]->label==label){ScrollTo(i);Refresh();FocusRow(i);return;}
        };};
        add(XINPUT_GAMEPAD_DPAD_DOWN,"focus list",at(kHub0+1),L"",[]{branch=Branch::Root;ShowHub(0);});
        add(XINPUT_GAMEPAD_DPAD_UP,"focus Game",at(kHub0));
        add(XINPUT_GAMEPAD_A,"Game",list(kMainGroup),L"pad-game");
        add(XINPUT_GAMEPAD_B,"back to the list on Game",at(kHub0));
        add(XINPUT_GAMEPAD_DPAD_DOWN,"Santa",at(kHub0+1));
        add(XINPUT_GAMEPAD_A,"Santa's list",list(0),L"pad-santa");
        add(XINPUT_GAMEPAD_RIGHT_SHOULDER,"RB: the next list",list(11));
        add(XINPUT_GAMEPAD_LEFT_SHOULDER,"LB: back to Santa",list(0));
        add(XINPUT_GAMEPAD_B,"back to the list on Santa",at(kHub0+1));
        add(XINPUT_GAMEPAD_DPAD_DOWN,"Enemies",at(kHub0+2));
        add(XINPUT_GAMEPAD_DPAD_DOWN,"Camera",at(kHub0+3));
        add(XINPUT_GAMEPAD_DPAD_DOWN,"Weapons",at(kHub0+4));
        add(XINPUT_GAMEPAD_A,"weapon list",list(14));
        add(XINPUT_GAMEPAD_DPAD_RIGHT,"preview selection",[]{return previewWeapon==2;},L"sample-weapon",row(L"Preview weapon"));
        add(XINPUT_GAMEPAD_DPAD_RIGHT,"preview draw",[]{return previewMotion==1;},L"sample-draw",row(L"Animation"));
        for(int action=2;action<=6;++action)
            add(XINPUT_GAMEPAD_DPAD_RIGHT,"preview cycle",[action]{return previewMotion==action;},ShotName(action,L"motion"));
        add(XINPUT_GAMEPAD_B,"back to the list on Weapons",at(kHub0+4));
        add(XINPUT_GAMEPAD_DPAD_UP,"Camera & Controls",at(kHub0+3));
        add(XINPUT_GAMEPAD_A,"shared controls",list(2));
        add(XINPUT_GAMEPAD_B,"back to the list on Camera",at(kHub0+3));
        add(XINPUT_GAMEPAD_B,"main",[]{return !g_open;},L"combined-title");
        // v97: Play Platform, its chapters in every set of levels, a chapter's levels, Help, and back out.
        const size_t first=g_pads.size();
        add(XINPUT_GAMEPAD_DPAD_UP,"play: up from Start to the last setting",at(kValue0+3),L"pad-play",[]{
            SetCursorPos(4,4);   // the pointer off the rows: where it rests it holds the focus
            HookDeskCommand(game::Desk(),nullptr,0,kCmdNewGame,0);
        });
        const auto chapters=[]{uint8_t* w=ChapterWindow();return !g_open && Submenu()==1 && w && !LevelWindow(w);};
        for(int set=0;set<7;++set){
            add(XINPUT_GAMEPAD_A,"play: A on Start opens the chapters",chapters,ShotName(set,L"chapters"),[set]{UseLevels(LevelSet(set));Refresh();FocusButton(0);});
            add(XINPUT_GAMEPAD_A,"chapters: A opens its levels",[]{uint8_t* w=ChapterWindow();return !g_open && Submenu()==1 && w && LevelWindow(w);},ShotName(set,L"levels"));
            add(XINPUT_GAMEPAD_B,"levels: B, back to the chapters",chapters);
            add(XINPUT_GAMEPAD_B,"chapters: B, back to Play",[]{return g_open && g_view==View::Page && g_cat==kNewGameGroup;});
        }
        add(XINPUT_GAMEPAD_B,"play: B closes",[]{return !g_open && Submenu()==6;});
        add(0,"Help opens",[]{return !g_open && Submenu()!=6;},L"help",[]{GameCommand(3,0);});
        add(XINPUT_GAMEPAD_B,"Help: B closes",[]{return !g_open && Submenu()==6;});
        for(size_t i=first;i<g_pads.size();++i)g_pads[i].stop=true;
        return;
    }
    const int hub = kAllGroups;
    add(XINPUT_GAMEPAD_DPAD_DOWN, "first page: down", at(kValue0 + 1), L"", [] { ShowFirst(); });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "first page: down from the settings to the buttons", [] { return FocusedElem() == kBtn0 + kButtonFirst[g_buttonSet]; }, L"pad-first",
        [] { FocusElem(kValue0 + int(g_shown.size()) - 1); });
    add(XINPUT_GAMEPAD_DPAD_UP, "first page: up from OK to the last button", [] { return FocusedElem() == kBtn0 + kButtonFirst[g_buttonSet] + int(g_buttons.size()) - 1; }, L"",
        [] { FocusElem(kBack); });
    add(XINPUT_GAMEPAD_A, "first page: A on All settings opens the list", [] { return g_view == View::Hub; }, L"", [] { ShowFirst(L"All settings"); });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down", at(kHub0 + 1), L"", [] { ShowHub(0); });
    for (int i = 2; i < hub; ++i) add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down", at(kHub0 + i));
    add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down to OK", at(kBack), L"pad-ok");
    add(XINPUT_GAMEPAD_DPAD_UP, "list: up from OK", at(kHub0 + hub - 1));
    add(XINPUT_GAMEPAD_A, "list: A opens a page", [] { return g_view == View::Page && g_cat == kCreaturesGroup && FocusedElem() == kValue0; },
        L"pad-page", [] { FocusElem(kHub0 + kCreaturesGroup); });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "page: down", at(kValue0 + 1));
    static int fight = 0;   // the creatures' Behaviour page: row 2 is Fighting
    add(XINPUT_GAMEPAD_DPAD_RIGHT, "page: right changes the value", [] { return Cfg().creature_fight != fight; }, L"",
        [] { fight = Cfg().creature_fight; });
    add(XINPUT_GAMEPAD_DPAD_LEFT, "page: left changes it back", [] { return Cfg().creature_fight == fight; });
    add(XINPUT_GAMEPAD_RIGHT_SHOULDER, "page: RB, its second page", [] { return g_view == View::Page && g_cat == kCreaturesGroup && g_page == Categories()[kCreaturesGroup].pages[1]; });
    add(XINPUT_GAMEPAD_RIGHT_SHOULDER, "page: RB, round to its first page", [] { return g_view == View::Page && g_cat == kCreaturesGroup && g_page == Categories()[kCreaturesGroup].pages[0]; });
    add(XINPUT_GAMEPAD_DPAD_UP, "page: up to the page arrows", at(kPages), L"pad-arrows");
    static int turned = 0;
    add(XINPUT_GAMEPAD_DPAD_RIGHT, "arrows: right turns the page", [] { return g_page != turned && FocusedElem() == kPages; }, L"", [] { turned = g_page; });
    add(XINPUT_GAMEPAD_DPAD_LEFT, "arrows: left turns it back", [] { return g_page == turned && FocusedElem() == kPages; });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "arrows: down to the first row", at(kValue0));
    add(XINPUT_GAMEPAD_B, "page: B, back to the list", [] { return g_view == View::Hub && g_open; });
    add(XINPUT_GAMEPAD_B, "list: B, back to the first page on All settings", [] { return g_open && g_view == View::Page && g_cat == kMainGroup && FocusedElem() >= kBtn0; });
    // v74: the player's own styles: into the list and back, nothing chosen.
    add(XINPUT_GAMEPAD_A, "first page: A on My styles opens the list", [] { return g_view == View::Slots; }, L"pad-styles", [] { ShowFirst(L"My styles"); });
    add(XINPUT_GAMEPAD_B, "my styles: B, back to the first page", [] { return g_view == View::Page && g_cat == kMainGroup; });
    add(XINPUT_GAMEPAD_A, "first page: A on OK closes", [] { return !g_open; }, L"", [] { FocusElem(kBack); });
    // v74: Start Game, the Play screen, the chapters, and back out.
    add(XINPUT_GAMEPAD_DPAD_UP, "play: up from Start to the last setting", at(kValue0 + 3), L"pad-play", [] { HookDeskCommand(game::Desk(), nullptr, 0, kCmdNewGame, 0); });
    add(XINPUT_GAMEPAD_A, "play: A on Start opens the chapters", [] { return !g_open && Submenu() == 1; }, L"pad-chapters", [] { FocusButton(0); });
    add(XINPUT_GAMEPAD_B, "chapters: B, back to the Play screen", [] { return g_open && g_view == View::Page && g_cat == kNewGameGroup; });
    add(XINPUT_GAMEPAD_B, "play: B closes", [] { return !g_open && Submenu() == 6; });
}

// True while it runs. One step: set up, hold the button 0.12 s, let go, look 0.35 s later.
bool RunPadTest() {
    if (g_padAt < 0) return false;
    if (tour::Pending()) return true;
    if (size_t(g_padAt) >= g_pads.size()) {
        Log("Controller check done: %s of %s steps right", std::to_string(int(g_pads.size()) - g_padBad).c_str(), std::to_string(g_pads.size()).c_str());
        g_padAt = -1;
        g_testPad = -1;
        return false;
    }
    const PadStep& s = g_pads[size_t(g_padAt)];
    const double t = Now() - g_padSince;
    if (g_padStage == 0) {
        if (s.before) s.before();
        g_padStage = 1;
        g_padSince = Now();
    } else if (g_padStage == 1 && t > 0.15) {
        g_testPad = s.button;
        g_padStage = 2;
        g_padSince = Now();
    } else if (g_padStage == 2 && t > 0.12) {
        g_testPad = 0;
        g_padStage = 3;
        g_padSince = Now();
    } else if (g_padStage == 3 && t > 0.35) {
        const bool ok = s.ok();
        if (!ok) ++g_padBad;
        Log(ok ? "pad check ok: %s (element %s)" : "pad check WRONG: %s (element %s)", s.what, std::to_string(FocusedElem()).c_str());
        if (!s.shot.empty()) tour::Request(s.shot);
        g_padStage = 0;
        if (!ok && s.stop) {
            Log("The rest of the check is left out: the menu is not where it should be");
            g_padBad += int(g_pads.size()) - g_padAt - 1;
            g_padAt = int(g_pads.size());
        } else ++g_padAt;
    }
    return true;
}

// Developer check, SCIT_CHECK_CREATURES=1: one of every kind of creature in the level, one after another. Santa is put onto its way
// a few metres from it and stands there; the creature brain's own lines in the log tell what it does. True: done.
game::Vec3 g_checkAt{};          // v121: he is put here, not where a place is found (x, y and z all 0: found)
bool g_checkSwing = false;       // and swings the sack all the time
std::vector<uint32_t> g_checkOnly;   // v121: these kinds alone, each for 14 s
double g_checkStand = 0;   // v120: s in front of the first one that leaves its path, again after every death; 0: each kind for 7 s
bool CheckCreatures() {
    struct Kind { uint32_t id; uint8_t* elem; bool good = false; };
    static std::vector<Kind> kinds;
    // v120: a place near it with floor there, round it and on the way to it. v121: and no fire or trap (creatures' kinds without movements).
    const auto Spot = [](const game::Element& e, game::Vec3* out) {
        void* self = game::SantaController();
        if (!self || shooter::Active()) return false;
        static std::vector<game::Vec3> hurts;
        hurts.clear();
        game::ForEachElement([&](const game::Element& o) {
            if (o.elem != e.elem && !(o.flags & 3u) && (game::IsCreatureBehaviour(o.behaviour) || o.behaviour == 12) && std::hypot(o.pos.x - e.pos.x, o.pos.z - e.pos.z) < 11.f) hurts.push_back(o.pos);
            return true;
        });
        const auto floor = [&](float x, float z, float& y) {
            game::ray::Hit h;
            if (game::ray::Cast(self, x, e.pos.y + 1.5f, z, 0.f, -1.f, 0.f, 3.f, h) != 1) return false;
            y = e.pos.y + 1.5f - h.dist;
            return true;
        };
        game::Vec3 goes{};                   // v121: before it, if there is room
        for (int i = 0; i < 3; ++i) game::ReadF(e.elem + game::kElemTarget + 4 * i, (&goes.x)[i]);
        const float ahead = std::hypot(goes.x - e.pos.x, goes.z - e.pos.z) > 0.3f ? std::atan2(goes.z - e.pos.z, goes.x - e.pos.x) : 0.f;
        for (float far_ : { 6.5f, 5.5f, 4.5f, 8.f }) for (int k = 0; k < 24; ++k) {
            const float a = ahead + float(k % 2 ? -(k + 1) / 2 : k / 2) * 0.2618f, x = e.pos.x + std::cos(a) * far_, z = e.pos.z + std::sin(a) * far_;
            float y = 0.f, n = 0.f;
            bool ok = floor(x, z, y);
            for (int j = 0; ok && j < 4; ++j) ok = floor(x + (j == 0 ? 1.f : j == 1 ? -1.f : 0.f), z + (j == 2 ? 1.f : j == 3 ? -1.f : 0.f), n) && std::fabs(n - y) < 0.2f;
            for (int j = 1; ok && j < 5; ++j) ok = floor(x + (e.pos.x - x) * float(j) / 5.f, z + (e.pos.z - z) * float(j) / 5.f, n) && std::fabs(n - y) < 0.7f;
            for (const game::Vec3& h : hurts) ok = ok && (std::hypot(h.x - x, h.z - z) > 2.6f || std::fabs(h.y - y) > 3.f);
            if (!ok) continue;
            if (out) *out = { x, y + 0.3f, z };
            return true;
        }
        return false;
    };
    static size_t at = 0;
    static double since = 0;
    static int shots = 0;
    const double now = Now();
    if (since == 0) since = now;
    if (kinds.empty()) {
        if (now - since < 3.0) return false;
        game::ForEachElement([&](const game::Element& e) {
            uint32_t id = 0;
            if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
            if (!game::IsCreatureType(e.type) || !game::ReadU32(e.type + game::kTypeId, id)) return true;
            if (!g_checkOnly.empty() && std::find(g_checkOnly.begin(), g_checkOnly.end(), id) == g_checkOnly.end()) return true;
            if (g_checkAt.x != 0.f) {        // the nearest of them to that place
                for (Kind& k : kinds) if (k.id == id) {
                    game::Element o{};
                    void* after = nullptr;
                    if (game::ReadElement(k.elem, o, after) && std::hypot(e.pos.x - g_checkAt.x, e.pos.z - g_checkAt.z) < std::hypot(o.pos.x - g_checkAt.x, o.pos.z - g_checkAt.z)) k.elem = e.elem;
                    return true;
                }
            }
            for (Kind& k : kinds) if (k.id == id) { if (k.good || !Spot(e, nullptr)) return true; k = { id, e.elem, true }; return true; }
            kinds.push_back({ id, e.elem, Spot(e, nullptr) });
            return true;
        });
        Log("check: %s kinds of creatures here", std::to_string(kinds.size()).c_str());
        if (kinds.empty()) return true;
        since = 1;   // the first at once
        at = size_t(-1);
    }
    const auto place = [&](const Kind& k) {
        game::Element e{};
        void* after = nullptr;
        if (!game::ReadElement(k.elem, e, after)) return;
        float t[3]{};
        for (int i = 0; i < 3; ++i) game::ReadF(k.elem + game::kElemTarget + 4 * i, t[i]);
        float dx = t[0] - e.pos.x, dz = t[2] - e.pos.z;
        const float d = std::sqrt(dx * dx + dz * dz), go = std::min(d, 6.f);
        const bool asked = g_checkAt.x != 0.f || g_checkAt.y != 0.f || g_checkAt.z != 0.f;
        if (game::Vec3 to = g_checkAt; asked || Spot(e, &to)) {
            game::Teleport(to);
            if (uint8_t* p = game::Player()) game::WriteF(p + game::kPlayerYaw, std::atan2(e.pos.x - to.x, e.pos.z - to.z) * 57.29578f);
            return;
        }
        if (d > 0.5f && e.behaviour != 12) game::Teleport({ e.pos.x + dx / d * go, e.pos.y + (t[1] - e.pos.y) * go / d + 0.4f, e.pos.z + dz / d * go });
        else game::Teleport({ e.pos.x + 5.f, e.pos.y + 0.4f, e.pos.z });
        game::Vec3 me{};
        if (!game::GetPos(me)) return;
        const float yaw = std::atan2(e.pos.x - me.x, e.pos.z - me.z) * 57.29578f;
        if (shooter::Active()) shooter::CheckView(yaw, 4.f);
        else if (uint8_t* p = game::Player()) game::WriteF(p + game::kPlayerYaw, yaw);
    };
    if (g_checkStand > 0) {
        static double begun = 0, back = 0;
        if (begun == 0) {
            begun = now;
            std::erase_if(kinds, [](const Kind& k) { return !gameplay::brain::Walker(gameplay::brain::KindOf(k.id)); });
            if (kinds.empty()) { Log("check: %s", "nobody here leaves its path"); return true; }
            place(kinds[0]);
        }
        float death = -1.f;
        game::Vec3 me{};
        game::Element e{};
        void* after = nullptr;
        const uint8_t* p = game::Player();
        if (p && game::ReadF(p + game::kPlayerDeath, death) && death < 0.f && game::GetPos(me) && game::ReadElement(kinds[0].elem, e, after)) {
            if (std::hypot(e.pos.x - me.x, e.pos.z - me.z) < 20.f) back = now;
            else if (now - back > 3.0) { Log("check: %s", "back in front of it"); place(kinds[0]); back = now; }
        }
        if (now - begun > 6.0 && shots < 3 && gameplay::hazards::HasViews()) { static double last = 0; if (now - last > 0.5) { last = now; tour::Request(L"attack-" + std::to_wstring(++shots)); } }
        return now - begun > g_checkStand;
    }
    static int marks = 0;
    static double marked = 0;
    if (at == size_t(-1) || now - since > (g_checkOnly.empty() ? 7.0 : 25.0 / double(std::max<size_t>(1, g_checkOnly.size())) + 4.0)) {
        ++at;
        shots = marks = 0;
        since = now;
        if (at >= kinds.size()) { Log("check: every kind of creature was looked at"); return true; }
        char b[120];
        game::Element e{};
        void* after = nullptr;
        game::ReadElement(kinds[at].elem, e, after);
        snprintf(b, sizeof b, "check: creature %u (behaviour %u, as %u) at %.1f %.1f %.1f", kinds[at].id, e.behaviour, gameplay::brain::KindOf(kinds[at].id), double(e.pos.x), double(e.pos.y), double(e.pos.z));
        Log("%s", b);
        gameplay::hazards::watched = kinds[at].elem;
        place(kinds[at]);
        return false;
    }
    if (g_checkSwing) g_testPad = std::fmod(now - since, 0.9) < 0.12 ? XINPUT_GAMEPAD_X : 0;
    if (!shooter::Active() && marks < (g_checkOnly.empty() ? 5 : 16) && now - marked > 0.45 && gameplay::hazards::HasViews()) {   // v121: a mark or an attack is to be seen
        marked = now;
        char b[80];
        snprintf(b, sizeof b, "check: %.1f s: something of %u is to be seen", now - since, kinds[at].id);
        Log("%s", b);
        tour::Request(L"mark-p" + std::to_wstring(kinds[at].id) + L"-" + std::to_wstring(++marks));
        return false;
    }
    if (!g_checkOnly.empty()) {   // and back in front of it
        static double back = 0;
        float death = -1.f;
        game::Element e{};
        void* after = nullptr;
        game::Vec3 me{};
        const uint8_t* p = game::Player();
        if (now - since < 0.1) back = now;
        if (p && game::ReadF(p + game::kPlayerDeath, death) && death < 0.f && game::ReadElement(kinds[at].elem, e, after) && game::GetPos(me)) {
            if (std::hypot(e.pos.x - me.x, e.pos.z - me.z) < 20.f) back = now;
            else if (now - back > 3.0) { Log("check: %s", "back in front of it"); place(kinds[at]); back = now; }
        }
    }
    static constexpr double kWhen[3] = { 0.8, 2.2, 4.2 };
    if (shots < 3 && now - since > kWhen[shots]) {
        game::Element e{};
        void* after = nullptr;
        game::Vec3 me{};
        if (game::ReadElement(kinds[at].elem, e, after) && game::GetPos(me)) {
            char b[120];
            snprintf(b, sizeof b, "check: ... %.1f s: %.1f m from him, %s", now - since, double(std::hypot(e.pos.x - me.x, e.pos.z - me.z)), gameplay::creature_ai::Managed(kinds[at].elem) ? "after him" : "on its own way");
            Log("%s", b);
            if (shooter::Active()) shooter::CheckView(std::atan2(e.pos.x - me.x, e.pos.z - me.z) * 57.29578f, 4.f);
        }
        tour::Request((shooter::Active() ? L"check-b" : L"check-p") + std::to_wstring(kinds[at].id) + L"-" + std::to_wstring(++shots));
    }
    return false;
}

// v77 developer check: SCIT_CHECK="<chapter id> <level>" starts that level of one of the mod's chapters in Blizzard by
// itself from the main menu and photographs the start, a warp and the attacks on the ground (scit-shots\check-*.png).
void RunCheck() {
    static int state = 0, id = 0, level = 1, step = 0;
    static double since = 0, asked = 0;
    static bool ground = false;
    if (state == 0) {
        char b[40]{};
        state = GetEnvironmentVariableA("SCIT_CHECK", b, sizeof b) && sscanf_s(b, "%d %d", &id, &level) == 2 ? 1 : -1;
    }
    if (state < 0) return;
    namespace rc = gameplay::random_chapter;
    const double now = Now();
    if (state == 1) {
        if (g_open || !game::WindowVisible(game::kDeskMainMenu) || game::InLevel()) { since = 0; return; }
        if (since == 0) since = now;
        if (now - since < 3.0 || now - asked < 2.0) return;
        asked = now;
        // Diagnostic 0 1 follows Play Platform into the original opening stage.
        if(id==0 && Combined()){
            SetCursorPos(4,4);
            if(!Open(false,true))return;
            UseLevels(0);
            state=10; since=now; return;
        }
        // Negative chapter numbers select the original levels in Blizzard.
        if (std::getenv("SCIT_CHECK_PLATFORM") && id > 0) {   // the same level in the platform game, through its chapters
            SetCursorPos(4, 4);
            if (!Open(false, true)) return;
            UseLevels(scit::random::IsAdvent(id) ? 8 : scit::random::IsRosso(id) ? 6 : 4);
            ground = true;
            state = 10;
            since = now;
            return;
        }
        if (id == 0 || id < -5 || level < 1 || level > 4 || (id > 0 && !rc::StartHard(id)) || !Open(false)) return;
        // Through the Play Blizzard page's own Start, pressed with the self-test's pad: a level only comes when it is
        // asked for inside the game's handling of a press.
        g_playSet = id < 0 || scit::random::IsCut(id) ? 0 : scit::random::IsAdvent(id) ? 8 : scit::random::IsRosso(id) ? 6 : 4;
        g_playChapter = std::abs(id) % 10 - 1;
        g_playLevel = level - 1;
        SetCursorPos(4, 4);   // the pointer off the rows: where it rests it holds the focus
        ShowPageButton(kPlayGroup, L"Start");
        Log("check: %s ready, level %s: pressing Start", id < 0 ? "Original" : rc::IdText(id).c_str(), std::to_string(level).c_str());
        state = 10;
        since = now;
        return;
    }
    if (state >= 10) {   // Down, Down, Down (to the Start button), A: each held 0.12 s, 0.3 s apart
        static const WORD kKeys[] = { XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_A };
        const int press = (state - 10) / 2;
        static std::vector<WORD> keys;
        if (keys.empty()) {
            keys.assign(kKeys, kKeys + (id == 0 ? 6 : 4));
            if (ground || id == 0) keys.insert(keys.begin(), WORD(XINPUT_GAMEPAD_DPAD_DOWN));   // the Play page has a row more
            if (ground) {
                for (int i = 1; i < id % 10; ++i) keys.push_back(XINPUT_GAMEPAD_DPAD_DOWN);
                keys.push_back(XINPUT_GAMEPAD_A);
                for (int i = 1; i < level; ++i) keys.push_back(XINPUT_GAMEPAD_DPAD_DOWN);
                keys.push_back(XINPUT_GAMEPAD_A);
            }
        }
        if (press >= int(keys.size())) { if (now - since > 0.5) { g_testPad = -1; state = 2; since = 0; } return; }
        if ((state - 10) % 2 == 0) { if (now - since > 0.3) { g_testPad = keys[size_t(press)]; ++state; since = now; } else g_testPad = 0; }
        else if (now - since > 0.12) { g_testPad = 0; ++state; since = now; }
        return;
    }
    if(id==0 && !std::getenv("SCIT_CHECK_EYES")){
        if(state!=2 || !game::InLevel() || tour::Pending())return;
        if(since==0)since=now;
        const double t=now-since;
        g_testPad=t>=2.5 && t<2.68?XINPUT_GAMEPAD_A:0;
        const double times[]={2.,2.8,3.05,3.4,4.1,5.};
        if(t>=times[step]){
            tour::Request(ShotName(step,L"platform"));
            if(++step==int(std::size(times))){g_testPad=-1;state=3;Log("Platform check done");}
        }
        return;
    }
    if (std::getenv("SCIT_CHECK_CREATURES") && state == 2) {
        if (game::InLevel() && (ground || shooter::Active()) && !tour::Pending() && CheckCreatures()) { state = 4; Log("check: done"); }
        return;
    }
    if (std::getenv("SCIT_CHECK_EYES") && (ground || id == 0) && state == 2) {   // the first-person view with the original rules
        if (!game::InLevel() || tour::Pending()) return;
        if (since == 0) { since = now; step = 0; Cfg().first_person = true; core::presets::NormalizeMasters(Cfg()); }
        const double t = now - since;
        struct Shot { double at; const wchar_t* name; };
        static const Shot kShots[] = { { 0.8, L"start" }, { 1.5, L"still" }, { 2.2, L"stand" }, { 3.3, L"run1" }, { 3.42, L"run2" }, { 3.54, L"run3" }, { 3.95, L"jump" }, { 4.3, L"fall" }, { 5.6, L"down" }, { 6.6, L"up" },
                                       { 7.6, L"pit" }, { 8.6, L"pit" }, { 9.6, L"pit" }, { 11.0, L"again" }, { 13.0, L"again" } };
        g_testAhead = t > 2.6 && t < 4.7;
        g_testPad = t > 3.7 && t < 3.85 ? XINPUT_GAMEPAD_A : 0;
        if (t > 4.9 && t < 5.4) gameplay::LookMouse(6);
        if (t > 5.8 && t < 6.5) gameplay::LookMouse(-10);
        if (static bool pit = false; !pit && t > 6.9) {   // over the edge, and back from the checkpoint
            pit = true;
            game::Vec3 at{};
            uint8_t* p = game::Player();
            if (p && game::ReadF(p + game::kPlayerPos, at.x) && game::ReadF(p + game::kPlayerPos + 4, at.y) && game::ReadF(p + game::kPlayerPos + 8, at.z)) { at.y += 1.f; at.z += 45.f; game::Teleport(at); }
        }
        if (step < int(std::size(kShots)) && t >= kShots[step].at) {
            tour::Request(std::wstring(L"check-eyes") + std::to_wstring(step + 1) + L"-" + kShots[step].name);
            if (++step == int(std::size(kShots))) { g_testPad = -1; g_testAhead = false; state = 4; Log("check: done"); }
        }
        return;
    }
    if (ground) return;
    if (!shooter::Active() || tour::Pending()) return;
    if (since == 0) since = now;
    // Optional developer inspection. Each line of SCIT_CHECK_VIEWS is x y z yaw pitch dark.
    // Drop onto a surface, let physics settle, capture it and log the actual standing height.
    if (const char* views = std::getenv("SCIT_CHECK_VIEWS")) {
        static std::istringstream positions(views);
        auto& dark = core::PluginMain::Instance().GetConfig().world_dark_mist;
        static const bool original = dark;
        if (state == 2 && now - since >= (step ? 0.25 : 4.5)) {
            game::Vec3 at{};
            float yaw, pitch;
            int tone;
            if (!(positions >> at.x >> at.y >> at.z >> yaw >> pitch >> tone)) {
                dark = original;
                state = 4;
                return;
            }
            dark = tone != 0;
            if (at.x != 0.f || at.y != 0.f || at.z != 0.f) game::Teleport(at);   // 0 0 0: where he stands (the start)
            else if (step == 0) {
                game::Vec3 here{};
                char b[80];
                if (game::GetPos(here)) { snprintf(b, sizeof b, "check: standing at %.1f %.1f %.1f", double(here.x), double(here.y), double(here.z)); Log("%s", b); }
            }
            shooter::CheckView(yaw, pitch);
            since = now;
            state = 3;
        } else if (state == 3 && now - since >= 1.25) {
            shooter::Demo(0);
            tour::Request(L"check-view-" + std::to_wstring(++step));
            since = now;
            state = 2;
        }
        return;
    }
    struct Step { double at; int demo; const wchar_t* shot; };
    static const Step kSteps[] = { { 3.0, 0, L"check-1-start" }, { 5.0, 1, nullptr }, { 5.7, -1, L"check-2-warp-ring" }, { 6.25, -1, L"check-3-warp-leaving" },
                                   { 6.5, -1, L"check-4-warp-column" }, { 8.0, 2, nullptr }, { 8.5, -1, L"check-5-attacks" }, { 9.6, -1, L"check-6-attacks" },
                                   { 10.6, -1, L"check-7-attacks" },
                                   { 12.0, 3, nullptr }, { 20.0, 4, nullptr }, { 20.6, -1, L"check-8-extra" } };
    if (step >= int(std::size(kSteps))) { if (state == 2) { state = 3; Log("check: done"); } return; }
    if (now - since < kSteps[step].at) return;
    if (kSteps[step].demo >= 0) shooter::Demo(kSteps[step].demo);
    if (kSteps[step].shot) tour::Request(kSteps[step].shot);
    ++step;
}

// v91 developer check: SCIT_MENU_CHECK=1 opens Visuals & World from the main menu (Combined) and goes through it with the
// pad (the self-test's), the mouse (the pointer placed, clicks sent as the game sends them) and the wheel. Photographs
// scit-shots\menu-*.png and logs "menu check: ..."; every setting it changed is set back. (The game's pointer is a Windows
// cursor: it is not in the photographs, and the overlay never covers it.)
void RunMenuCheck() {
    static int state = 0;
    static size_t at = 0;
    static double since = 0;
    struct Step { double wait; std::function<void()> act; const wchar_t* shot; };
    static std::vector<Step> steps;
    static core::ModConfig before;
    if (state == 0) {
        char b[8]{};
        state = GetEnvironmentVariableA("SCIT_MENU_CHECK", b, sizeof b) ? 1 : -1;
    }
    if (state < 0 || state == 3) return;
    const double now = Now();
    const auto say = [](const char* what) {
        const int f = FocusedElem();
        char b[200];
        snprintf(b, sizeof b, "menu check: %s: scroll %d, focus %s %d, mist %d, sky %d, walls %d", what, g_scroll,
                 f >= kValue0 && f < kValue0 + kNativeRows ? "row" : f == kBack ? "OK" : "element",
                 f >= kValue0 && f < kValue0 + kNativeRows ? g_scroll + f - kValue0 : f, Cfg().world_mist, int(Cfg().world_sky), int(Cfg().blizzard_in_world));
        Log("%s", b);
    };
    const auto mouseMode = [] {   // as when the mouse moves: the desk leaves the keys' focus
        if (!g_win) return;
        __try { if (auto* d = *reinterpret_cast<uint8_t**>(g_win + 0x4C)) *reinterpret_cast<int*>(d + 0x134) = 0; }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    };
    const auto pointAt = [](float tx, float ty) {   // the real pointer onto a template point
        Place p;
        HWND win = GetForegroundWindow();
        RECT area{};
        if (!WindowPlace(p) || !win || !GetClientRect(win, &area)) return;
        POINT pt{ LONG((p.ox + tx * p.sx) * float(area.right)), LONG((p.oy + ty * p.sy) * float(area.bottom)) };
        ClientToScreen(win, &pt);
        SetCursorPos(pt.x, pt.y);
    };
    if (state == 1) {
        if (g_open || !game::WindowVisible(game::kDeskMainMenu) || game::InLevel()) { since = 0; return; }
        if (since == 0) since = now;
        if (now - since < 3.0 || !Combined()) return;
        SetCursorPos(4, 4);
        if (!Open(false)) return;
        before = Cfg();
        OpenGroup(13);
        g_testPad = 0;
        const auto press = [](WORD b) {
            steps.push_back({ 0.3, [b] { g_testPad = b; }, nullptr });
            steps.push_back({ 0.12, [] { g_testPad = 0; }, nullptr });
        };
        const auto note = [say](const char* what, const wchar_t* shot = nullptr) { steps.push_back({ 0.35, [say, what] { say(what); }, shot }); };
        note("opened", L"menu-1-top");
        for (int i = 0; i < 7; ++i) press(XINPUT_GAMEPAD_DPAD_DOWN);
        note("down 7 (row 8, one row scrolled)", L"menu-2-scrolled");
        for (int i = 0; i < 8; ++i) press(XINPUT_GAMEPAD_DPAD_DOWN);
        note("down 8 more (past the last row to OK)", L"menu-3-end");
        press(XINPUT_GAMEPAD_DPAD_UP);
        press(XINPUT_GAMEPAD_DPAD_RIGHT);
        note("up, right (Walls & items)", L"menu-4-pills-key");
        press(XINPUT_GAMEPAD_DPAD_LEFT);
        note("left");
        for (int i = 0; i < 16; ++i) press(XINPUT_GAMEPAD_DPAD_UP);
        note("up 16 (the top)", L"menu-5-top-again");
        // The mouse: the pointer onto Mist below's third pill ("Bright"), then the click the game sends for it.
        steps.push_back({ 0.3, [] { g_testPad = -1; }, nullptr });
        steps.push_back({ 0.3, [mouseMode, pointAt] {
            mouseMode();
            pointAt(kValueLeft + kPillInset + (kValueRight - kValueLeft - 2 * kPillInset) * (2.5f / 3.f), kRowTop + kRowPitch * 3.5f);
            Cfg().world_mist = 0;
            Refresh();
        }, L"menu-6-mist-off" });
        steps.push_back({ 0.3, [mouseMode] { mouseMode(); HookDeskCommand(game::Desk(), nullptr, 0, kCmdRow + 2 * 3 + 1, 0); }, nullptr });
        note("a click on Mist below's third pill (mist 2)", L"menu-7-clicked");
        steps.push_back({ 0.3, [mouseMode] { mouseMode(); HookDeskCommand(game::Desk(), nullptr, 0, kCmdRow + 2 * 2 + 1, 0); }, nullptr });
        note("a click on the Whole sky switch", L"menu-8-switch");
        steps.push_back({ 0.3, [mouseMode, pointAt] { mouseMode(); pointAt(300.f, kRowTop + kRowPitch * 5.5f); SliderWheel(-1); }, nullptr });
        note("the wheel, one notch down (two rows)", L"menu-9-wheel");
        steps.push_back({ 0.3, [] { SliderWheel(-5); }, nullptr });
        note("the wheel, five notches down (the end)", L"menu-10-wheel-end");
        Log("menu check: %s steps", std::to_string(steps.size()).c_str());
        state = 2;
        since = now;
        at = 0;
        return;
    }
    if (tour::Pending()) return;
    if (at >= steps.size()) {
        g_testPad = -1;
        Cfg().world_mist = before.world_mist;
        Cfg().world_sky = before.world_sky;
        Cfg().blizzard_in_world = before.blizzard_in_world;
        Close(false);
        state = 3;
        Log("menu check: done");
        return;
    }
    if (now - since < steps[at].wait) return;
    if (steps[at].act) steps[at].act();
    if (steps[at].shot) tour::Request(steps[at].shot);
    since = now;
    ++at;
}

#ifdef SCIT_DEFINITIVE_BUILD
#include "menu/definitive_check.inc"
#else
void RunDefinitiveCheck() {}
#include "menu/front_check.inc"
#endif
#include "menu/coop_check.inc"

void RunTour() {
    RossoTexts();
    if (RunCoopCheck() || RunNearCheck()) {}
    else if (core::kDefinitive) RunDefinitiveCheck();
#ifndef SCIT_DEFINITIVE_BUILD
    else if (FrontMode()) RunFrontCheck();
#endif
    else RunCheck();
    RunMenuCheck();
    if (RunPadTest()) return;
    static bool wasF9 = false;
    const bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    if (g_tourShots && f9 && !wasF9 && !tour::Pending()) {
        static int manual = 0;
        tour::Request(ShotName(90 + manual++, L"manual"));
    }
    wasF9 = f9;
    if (!Cfg().menu_tour) return;
    g_tourShots = true;
    if (g_tourAt < 0) {   // wait on the main menu for a few quiet seconds, then start
        if (g_open || !game::WindowVisible(game::kDeskMainMenu) || game::InLevel()) { g_tourMenuSince = 0; return; }
        if (g_tourMenuSince == 0) g_tourMenuSince = Now();
        if (Now() - g_tourMenuSince < 3.0 || !Open(false)) return;
        BuildTour();
        g_tourAt = 0;
        g_tourWait = -1;
        Log("Menu tour: %s screens to photograph", std::to_string(g_tour.size()).c_str());
        return;
    }
    if (!g_open) { g_tourAt = -1; Cfg().menu_tour = false; return; }   // closed by hand: stop
    if (tour::Pending()) return;
    if (g_tourWait < 0) {   // show the step
        if (size_t(g_tourAt) >= g_tour.size()) {
            Cfg().menu_tour = false;
            g_tourAt = -1;
            Log("Menu tour done: the shots are in scit-shots. Now the controller");
            BuildPadTest();
            g_testPad = 0;
            g_padAt = g_padStage = 0;
            g_padSince = Now();
            return;
        }
        const TourStep& s = g_tour[size_t(g_tourAt)];
        if (s.show) s.show();
        else if (s.page < 0) {
            ShowHub(s.cat);
        } else {
            g_cat = s.cat;
            ShowPage(s.page);
            const size_t at = size_t(s.row + (PagesHere() > 1 ? 1 : 0));   // the page arrows are the first step
            if (at < g_order.size()) FocusElem(g_order[at]);
        }
        g_helpFor = -2;
        g_tourWait = 8;   // frames for the texts and help to settle
        return;
    }
    if (g_tourWait > 0) { --g_tourWait; return; }
    tour::Request(g_tour[size_t(g_tourAt)].name);
    ++g_tourAt;
    g_tourWait = -1;
}

} // namespace

void StartWanted();
void Install(bool native_window) {
    if (!game::Ready()) return;
    void** slot = game::Rva<void*>(game::kRvaDeskCmdSlot);
    if (*slot != game::Rva(game::kRvaDeskCmd) || memcmp(game::Rva<uint8_t>(game::kRvaDeskCmd), kDeskCmdSig, sizeof kDeskCmdSig) ||
        memcmp(game::Rva<uint8_t>(kRvaSetEnabled), kPrologue, sizeof kPrologue)) {
        Log("Desktop command handler differs: Mod Options disabled");
        return;
    }
    g_realCmd = reinterpret_cast<PFN_DeskCmd>(*slot);
    game::PatchPointer(slot, reinterpret_cast<void*>(&HookDeskCommand));
#ifdef SCIT_DEFINITIVE_BUILD
    game::AfterDeskUpdate(&BookAfterDesk);
#else
    game::AfterDeskUpdate(&StartWanted);
#endif
    if (!game::WatchDesk()) Log("The desktop's update differs: the title screen's version shows after the first click");
    g_nativeWindow = native_window;
    g_available = native_window;
    if (native_window) AddButtonToFocusOrder();
    if (native_window) {
        void** cmdSlot = game::Rva<void*>(kRvaNewGameVtbl + 4);
        if (*cmdSlot == game::Rva(kRvaNewGameCmd)) {
            g_realNewGameCmd = reinterpret_cast<PFN_WinCmd>(*cmdSlot);
            game::PatchPointer(cmdSlot, reinterpret_cast<void*>(&HookNewGameCmd));
        } else Log("The chapter window's commands differ: it starts the original levels only");
    }
    if (!game::PatchCall(kRvaNumberCall, kRvaElemText, reinterpret_cast<void*>(&NumberThunk))) Log("The level number's call differs");
    if (core::kDefinitive && !game::PatchCall(0x3DD15, kRvaElemText, reinterpret_cast<void*>(&NumberThunk))) Log("The level number's call after a level differs");
    for (uint32_t call : kRvaStartCalls)
        if (!game::PatchCall(call, kRvaGetText, reinterpret_cast<void*>(&StartNameThunk))) Log("A level start's name call differs: it says Hard there");
    for (uint32_t call : kRvaTitleCalls)
        if (!game::PatchCall(call, kRvaElemText, reinterpret_cast<void*>(call == kRvaTitleCalls[1] ? &CompletedThunk : &TitleThunk))) Log("A stage title call differs: Hard stages keep the chapter's name there");
    Log("Menu command hook installed%s", native_window ? ", Mod Options button active" : " (no native window)");
}

bool Available() { return g_available; }
bool IsOpen() { return g_open || g_front || g_bookOpen; }
bool PreviewSanta(SantaView& v){
    if(!g_open || !g_win || g_view!=View::Page || Cfg().fpsShell || g_cat!=0)return false;
    const bool list=Combined() && Pages()[size_t(g_page)].scrolls;   // v91: while the list shows its Preview rows, beside the window
    if(list ? !SectionShown(L"Preview") : wcscmp(Pages()[g_page].name,L"Preview")!=0)return false;
    const auto* desk=*reinterpret_cast<uint8_t**>(g_win+0x4C);
    if(!desk)return false;
    const auto* r=reinterpret_cast<const short*>(desk+12);
    if(r[3]<=r[1])return false;
    v={previewAction,previewAngle,190.f/(r[3]-r[1])};
    Place p;
    if(list && WindowPlace(p)){
        v.left=p.ox+(1024.f-18.f+14.f)*p.sx;   // the window's right edge, and a little room
        v.top=p.oy+(kRowTop-18.f)*p.sy;
    }
    return true;
}
void SliderWheel(int steps){wheel.fetch_add(steps);}
static int grabbed=-1;
bool WeaponTracks(ViewTracks& t) {
    if(!g_open || !g_win || g_view!=View::Page || g_shown.empty()) return false;
    const auto* desk=*reinterpret_cast<uint8_t**>(g_win+0x4C);
    if(!desk) return false;
    const auto* rect=reinterpret_cast<const short*>(desk+0x0C);
    const int w=rect[2]-rect[0],h=rect[3]-rect[1];
    if(w<=0 || h<=0) return false;
    // Match CreateWindow's centred 1024 x 700 template, including its 18-unit inset.
    const float x=float((w-1024)/2+18),y=float((h-700)/2+18);
    t.left=(x+128)/w;
    t.right=(x+462)/w;
    t.top=(y+166)/h;
    t.pitch=44.f/h;
    t.active=grabbed>=0?grabbed:FocusedElem()-kValue0;
    for(int i=0;i<kNativeRows;++i){
        const Row* shown=ShownAt(i);
        if(!shown) break;
        const Row& r=*shown;
        if(!r.sliderValue && !r.readRail) continue;
        t.mask|=1<<i;
        t.fraction[i]=r.range.Fraction(r.readRail?r.readRail():*r.sliderValue);
        t.normal[i]=r.range.Fraction(r.resetValue);
    }
    return t.mask!=0;
}

bool ListWidgets(ListDraw& d) {
    if (!g_open || !g_win || PlayPage() || !(Scrolls() || (core::kDefinitive && g_view == View::Page))) return false;
    Place p;
    if (!WindowPlace(p)) return false;
    d.ox = p.ox; d.oy = p.oy; d.sx = p.sx; d.sy = p.sy;
    d.rowTop = kRowTop; d.pitch = kRowPitch;
    d.valueLeft = kValueLeft + kPillInset; d.valueRight = kValueRight - kPillInset;
    d.frameLeft = kFrameLeft; d.frameRight = kFrameRight;
    d.barX = kBarX; d.barTop = kRowTop; d.barBottom = kRowTop + kRowPitch * float(kNativeRows);
    const int focus = FocusedElem() - kValue0;
    for (int i = 0; i < kNativeRows; ++i) {
        const Row* r = ShownAt(i);
        if (!r) { if (i < RowShift()) continue; break; }
        ListDraw::Slot& s = d.slot[i];
        const Shape shape = ShapeOf(*r);
        s.shape = shape == Shape::Header ? ListDraw::Header : shape == Shape::Switch ? ListDraw::Switch : shape == Shape::Pills ? ListDraw::Pills : shape == Shape::Rail ? ListDraw::Rail : ListDraw::None;
        s.focused = i == focus;
        if (shape == Shape::Header) s.text = Utf8(LabelOf(*r));
        if (shape == Shape::Rail) s.text = Utf8(r->full());
        if (shape == Shape::Switch || shape == Shape::Pills) {
            s.chosen = r->pick();
            for (const std::wstring& n : r->names) s.names.push_back(Utf8(n));
        }
    }
    d.first = g_scroll;
    d.total = int(g_shown.size());
    d.shown = std::min(d.total - g_scroll, kNativeRows);
    return true;
}

// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=cast<0-4>, games<0-3>, levels<0-3> (of the third game's number in the
// order of the banners) or start<0-4>, the one with the focus.
bool PlayPreview(PlayDraw& d) {
    static const std::string which = [] { char b[32]{}; GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b); return std::string(b); }();
    if (which.rfind("cast", 0) && which.rfind("games", 0) && which.rfind("levels", 0) && which.rfind("start", 0)) return false;
    static PlayDraw s_shown;
    if (!s_shown.screen) {
        const int f = which.back() - '0', set = Cfg().chapter_levels;
        if (which[0] == 'c') { RefreshCast(); if (f >= 0 && f < kCast) g_play.cast[f].focused = true; }
        else if (which[0] == 'g') { FillGames(); for (int i = 0; i < kCards; ++i) { auto& k = g_play.card[i]; k.focused = i == f; k.here = true; k.done = 3 * i; k.line = "3 of 20 levels finished"; } }
        else if (which[0] == 'l') { FillLevels(set); g_play.level[f & 3].focused = true; g_play.level[0].done = true; g_play.level[0].line = "2:07"; }
        else {   // start0-5: the hero, his version, the settings; start9: Start
            OpenPreviewPlay();
            FillPick();
            g_play.go = f == 9; g_play.hero.focused = f == 0; g_play.hero.versionFocused = f == 1;
            if (f >= 2 && f < 6) g_play.option[f - 2].focused = true;
            PickStory(g_play, f == 9 ? kGo : kPick0 + f);
        }
        s_shown = g_play;
        s_shown.sx = 1.f / 1366.f; s_shown.sy = 1.f / 768.f;
        s_shown.ox = 189.f * s_shown.sx; s_shown.oy = 52.f * s_shown.sy;
    }
    d = s_shown;
    return true;
}
bool PlayScreen(PlayDraw& d) {
    if (core::kDefinitive && PlayPreview(d)) return true;
    if (!core::kDefinitive || !g_open || !g_win || !PlayViews() || !g_play.screen) return false;
    Place p;
    if (!WindowPlace(p)) return false;
    d = g_play;
    d.ox = p.ox; d.oy = p.oy; d.sx = p.sx; d.sy = p.sy;
    const int f = FocusedElem();
    for (int i = 0; i < kCards; ++i) d.card[i].focused = f == kCard0 + i;
    for (int i = 0; i < kCast; ++i) d.cast[i].focused = f == kCast0 + i;
    if (d.screen == 4) {
        d.hero.focused = f == kPick0;
        d.hero.versionFocused = f == kPick0 + 1;
        for (int i = 0; i < kPlayRows; ++i) d.option[i].focused = f == kOpt0 + i;
        PickStory(d, f);
    }
    d.go = f == kGo;
    for (int i = 0; i < kChapterRows; ++i) d.chapter[i].focused = f == kChap0 + i;
    for (int i = 0; i < kLevelCards; ++i) d.level[i].focused = f == kLvl0 + i;
    return true;
}
static void DragWeaponView(){
    if(g_front || g_bookOpen)return;   // the wheel is its own
    static bool held=false;
    const bool down=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    const bool press=down&&!held;
    held=down;
    ViewTracks t;
    int scroll=wheel.exchange(0);
    if(!down)grabbed=-1;
    // v91: a long page's scroll bar (taken by its thumb or clicked on its track), and the wheel anywhere but on a slider.
    static bool barHeld=false;
    static float barGrab=0;
    if(!down)barHeld=false;
    Place place;
    float tx=0,ty=0,fx=0,fy=0;
    if(g_open && Scrolls() && (press || barHeld || scroll) && WindowPlace(place) && MouseIn(place,tx,ty,&fx,&fy)){
        const int total=int(g_shown.size()),room=total-kNativeRows;
        const float height=kRowPitch*float(kNativeRows);
        if(room>0){
            const float thumb=height*float(kNativeRows)/float(total);
            const float thumbTop=kRowTop+(height-thumb)*float(g_scroll)/float(room);
            if(press && std::fabs(tx-kBarX)<9.f && ty>=kRowTop && ty<=kRowTop+height){
                barHeld=true;
                barGrab=ty>=thumbTop && ty<=thumbTop+thumb?ty-thumbTop:thumb*.5f;
            }
            if(barHeld){
                const float along=std::clamp((ty-barGrab-kRowTop)/std::max(1.f,height-thumb),0.f,1.f);
                ScrollBy(int(std::lround(along*float(room)))-g_scroll);
                return;
            }
        }
        if(scroll){
            bool onSlider=false;
            if(WeaponTracks(t)){
                const int pick=core::weapon_view::Pick((fx-t.left)/(t.right-t.left),(fy-t.top)/t.pitch);
                onSlider=pick>=0 && (t.mask&(1<<pick));
            }
            if(!onSlider){ScrollBy(-2*scroll);scroll=0;}
        }
    }
    if((!down && !scroll) || !WeaponTracks(t)){grabbed=-1;return;}
    HWND win=GetForegroundWindow();
    DWORD pid=0;
    POINT pt{};
    RECT area{};
    if(!win || !GetWindowThreadProcessId(win,&pid) || pid!=GetCurrentProcessId() ||
       !GetCursorPos(&pt) || !ScreenToClient(win,&pt) || !GetClientRect(win,&area) || !area.right || !area.bottom){
        grabbed=-1;return;
    }
    const float x=float(pt.x)/area.right,y=float(pt.y)/area.bottom;
    const float along=(x-t.left)/(t.right-t.left);
    static double clicked=-1;
    static int last=-1;
    static bool resetting=false;
    if(press || scroll){
        grabbed=core::weapon_view::Pick(along,(y-t.top)/t.pitch);
        if(grabbed>=0 && !(t.mask&(1<<grabbed))) grabbed=-1;
        if(grabbed>=0){
            resetting=press && last==grabbed && Now()-clicked<GetDoubleClickTime()*.001;
            clicked=resetting?-1:Now();last=grabbed;
            FocusElem(kValue0+grabbed);
            PlayMenuSound(3);
        }
    }
    if(grabbed<0 || !(t.mask&(1<<grabbed)) || !ShownAt(grabbed)) return;
    Row& r=*ShownAt(grabbed);
    const float current=r.readRail?r.readRail():*r.sliderValue;
    const float value=scroll?r.range.Clamp(current+scroll*r.range.step):resetting?r.resetValue:r.range.At(along);
    if((r.readRail?r.readRail():*r.sliderValue)!=value){
        if(r.writeRail)r.writeRail(value);else *r.sliderValue=value;
        if(Cfg().fpsShell && g_cat==9)audio::AudioMixer::Instance().Apply(Cfg());
        if(ShapeOf(r)!=Shape::Rail)SetText(kValue0+grabbed,r.value());
    }
}

int PreviewWeapon() { return previewWeapon; }
int PreviewMotion() { return Combined() && g_cat==14 && g_view==View::Page ? previewMotion : 0; }   // v91: one list, its Motion rows set it
#ifndef SCIT_DEFINITIVE_BUILD
bool WeaponInPage() { return g_front && g_view3.beside == front::kWeaponBeside && !g_view3.peek; }
bool WeaponBox(float W, float H, float& x, float& y, float& w, float& h) {
    if (!WeaponInPage()) return false;
    const front::Fit f = front::FitTo(W, H);
    const front::Box b = front::WeaponPlace(g_view3);
    x = f.x + b.x * f.scale; y = f.y + b.y * f.scale; w = b.w * f.scale; h = b.h * f.scale;
    return true;
}
#else
bool WeaponInPage() { return false; }
bool WeaponBox(float, float, float&, float&, float&, float&) { return false; }
#endif
bool WeaponPanel() {
    if (WeaponInPage()) return true;
    return g_open && g_view == View::Page && (Cfg().fpsShell ? g_cat==3 : Combined() && g_cat==14);
}
int BlizzardPage() {
    if (g_front && Cfg().fpsShell) return game::InLevel() ? 1 : 0;   // its weapon stays in the picture behind its own pages
    if (!g_open || g_view != View::Page || !g_fromPause || !game::InLevel()) return 0;
    const bool crosshair = wcscmp(Pages()[size_t(g_page)].name, L"Crosshair") == 0;
    if (Cfg().fpsShell) return g_cat == 2 || g_cat == 3 || g_cat == 4 ? (crosshair ? 2 : 1) : 0;
    if (Combined()) {   // v91: Blizzard's own settings in the lists: the weapon stays up behind them, the crosshair shows by its rows
        if (g_cat == 13 || g_cat == 14) return 1;
        if (g_cat == 3) return SectionShown(L"Crosshair") ? 2 : SectionShown(L"Blizzard HUD") ? 1 : 0;
        if (g_cat == 2) return SectionShown(L"Aim in Blizzard") || SectionShown(L"Blizzard keys") ? 1 : 0;
        return 0;
    }
    return g_cat == kBlizzardGroup ? (crosshair ? 2 : 1) : 0;
}
float TryLeft() { return g_tryStage == 1 ? float(std::max(0.0, g_tryUntil - Now())) : 0.f; }
void FeedPad(WORD raw_buttons) {
    g_pad = raw_buttons;
    g_holdPad.Read((raw_buttons & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0, Now());
}
void FeedKeys(const uint8_t* raw) {
    g_holdKeys.Read(((raw[0x01] | raw[0xC5]) & 0x80) != 0, Now());   // Esc, Pause
    g_keyUp = (raw[0xC8] & 0x80) != 0;     // v91: the arrow keys, for a long page (DIK_UP, DIK_DOWN)
    g_keyDown = (raw[0xD0] & 0x80) != 0;
    g_keyLeft = (raw[0xCB] & 0x80) != 0;
    g_keyRight = (raw[0xCD] & 0x80) != 0;
}
void FeedStick(SHORT left_y, SHORT left_x) { g_stickY = left_y; g_stickX = left_x; }
short TestStick() { return g_testAhead ? short(32767) : g_testBack ? short(-32767) : short(0); }
bool TestPad(WORD& buttons) {
    const int b = g_testPad.load();
    if (b < 0) return false;
    buttons = WORD(b);
    return true;
}
bool SwallowKeys() { return g_open || g_front || g_bookOpen || g_holdKeys.On(); }
bool SwallowPad() { return g_open || g_front || g_bookOpen || g_holdPad.On(); }
#ifdef SCIT_DEFINITIVE_BUILD
bool OwnsInput() { return g_bookOpen || g_bookHold; }
bool OwnTitle() { return false; }
const front::View* FrontScreen() { return nullptr; }
const book::View* BookScreen() { return BookPreview() || g_bookOpen ? &g_book : nullptr; }
std::vector<std::wstring> SettingsWithoutPlace() { return BookMissing(); }
#else
bool OwnsInput() { return g_front != 0 || g_frontHold; }
bool OwnTitle() {
    static const bool shot = [] { char b[16]{}; return GetEnvironmentVariableA("SCIT_UI_PREVIEW", b, sizeof b) && !strcmp(b, "title"); }();
    return FrontMode() && (g_ownTitle || shot);
}
const front::View* FrontScreen() { return FrontPreview() || g_front ? &g_view3 : nullptr; }
const book::View* BookScreen() { return nullptr; }
std::vector<std::wstring> SettingsWithoutPlace() { return {}; }
#endif
std::vector<Listed> SettingsList() {
    std::vector<Listed> v;
    const auto add = [&v](const wchar_t* category, const Row& r, bool info, std::wstring& section, const auto& written) {
        if (r.header) { section = written(LabelOf(r)); return; }
        Listed l{ category, section, written(LabelOf(r)), {}, info || !r.value ? std::wstring() : written(r.value()), r.help ? r.help() : std::wstring() };
        for (const auto& n : r.names) l.options += (l.options.empty() ? L"" : L", ") + written(n);
        if (info) l.options = L"told"; else if (r.sliderValue || r.readRail) l.options = L"slider";
        v.push_back(std::move(l));
    };
#ifdef SCIT_DEFINITIVE_BUILD
    for (const auto& s : BookSections()) { std::wstring section; for (const auto& i : s.items) add(s.name, i.row, i.info, section, [](std::wstring t) { return TitleCase(t); }); }
#else
    for (const auto& s : SetCategories()) { std::wstring section; for (const auto& i : s.items) add(s.name, i.row, i.info, section, [](std::wstring t) { return Titled(t); }); }
#endif
    return v;
}
// For the tests: a level of Blizzard plays on a working copy of the settings. Each row changed as over a pause: what it writes to the file must be in the copy too.
std::vector<std::wstring> SettingsNotReached() {
    std::vector<std::wstring> v;
#ifndef SCIT_DEFINITIVE_BUILD
    auto& plugin = core::PluginMain::Instance();
    auto& c = Cfg();
    const auto lines = [](const core::ModConfig& of) {
        std::vector<std::string> l;
        std::istringstream s(core::SerializeConfigToml(of));
        for (std::string t; std::getline(s, t);) l.push_back(t);
        return l;
    };
    const core::ModConfig first = c;
    plugin.SetShooterMode(true);
    for (const auto& s : SetCategories()) for (const auto& i : s.items) {
        const Row& r = i.row;
        if (r.header || i.info || i.press || !r.step || !r.value || (r.names.empty() && !r.sliderValue && !r.readRail)) continue;
        plugin.SyncBlizzard();
        const auto was = lines(c), wasThere = lines(plugin.GetConfig());
        r.step(1);
        plugin.SyncBlizzard();
        const auto now = lines(c), there = lines(plugin.GetConfig());
        for (size_t n = 0; n < now.size() && now.size() == was.size() && now.size() == there.size(); ++n)
            if (now[n] != was[n] && there[n] == wasThere[n] && there[n] != now[n]) v.push_back(std::wstring(s.name) + L"/" + LabelOf(r) + L": " + std::wstring(now[n].begin(), now[n].end()) + L" stays " + std::wstring(there[n].begin(), there[n].end()));
        c = first;
    }
    plugin.SetShooterMode(false);
#endif
    return v;
}
// For the tests: every setting there is, stepped through, saved, read again as a start of the game does it. What is not kept is named.
std::vector<std::wstring> SettingsNotKept(int& seen) {
    std::vector<std::wstring> v;
    seen = 0;
    auto& c = Cfg();
    const core::ModConfig first = c;
    const auto walk = [&](const wchar_t* page, const Row& r) {
        if (r.header || r.button || r.action || r.open || !r.step || !r.value) return;
        if (r.label == L"Shadows") return;                             // the game's own, which is not here
        if (r.names.empty() && !r.sliderValue && !r.readRail) return;   // something to press, a number of the game's own, or a word
        if (core::kDefinitive && r.label == L"Mute Music") return;   // not in its menus: the volume says it
        ++seen;
        const int n = r.names.empty() ? 3 : int(r.names.size());
        for (int i = 0; i < n; ++i) {
            const std::wstring before = r.value();
            r.step(1);
            const std::wstring chosen = r.value();
            if (chosen == before && n > 1 && !i && !r.names.empty()) { v.push_back(std::wstring(page) + L"/" + LabelOf(r) + L": stays " + chosen); break; }
            const core::ModConfig now = c;
            const int edition = c.edition;
            const bool shell = c.fpsShell, combined = c.combinedMenu;
            c = core::ParseConfigToml(core::SerializeConfigToml(now)).config;
            c.edition = edition; c.fpsShell = shell; c.combinedMenu = combined;   // (from which files there are, not from the settings)
            core::presets::AtStart(c);
            const std::wstring later = r.value();
            c = now;
            if (later == chosen) continue;
            v.push_back(std::wstring(page) + L"/" + LabelOf(r) + L": " + chosen + L" becomes " + later);
            break;
        }
        c = first;
    };
#ifdef SCIT_DEFINITIVE_BUILD
    for (const Page& p : Pages()) for (const Row& r : p.rows) walk(p.name, r);
    for (const auto& s : BookSections()) for (const auto& i : s.items) if (!i.info && !i.press) walk(s.name, i.row);
#else
    for (const auto& s : SetCategories()) for (const auto& i : s.items) if (!i.info && !i.press) walk(s.name, i.row);
#endif
    return v;
}
bool UsingPad() {
    static const int preview = [] { char b[8]{}; return GetEnvironmentVariableA("SCIT_UI_PAD", b, sizeof b) ? atoi(b) : -1; }();   // developer pictures
    if (preview >= 0) return preview != 0;
    TrackInput();
    return g_usingPad;
}
#ifdef SCIT_DEFINITIVE_BUILD
bool Garden() {
    static const bool preview = [] { char b[8]{}; return GetEnvironmentVariableA("SCIT_UI_SET", b, sizeof b) && atoi(b) == 6; }();
    return preview || GardenNow();
}
#else
bool Garden() { return false; }
#endif

bool ContinueGame() {
    if (!game::WindowVisible(game::kDeskPauseMenu)) return false;
    return GameCommand(kCmdContinue, 0);
}

bool RequestRestartLevel() {
    if (!game::InLevel()) return false;
    if (gameplay::coop::AskRestart()) {   // the partner leads: their game does it, and this one follows
        if (game::WindowVisible(game::kDeskPauseMenu)) ContinueGame();
        return true;
    }
    g_restartStage = 1;
    return true;
}
void RestartForPartner() {
    if (game::InLevel() && !g_restartStage) g_restartStage = -1;
}

void MenuSound(int id) { PlayMenuSound(id); }

// Its game becomes the one chosen in Play, so that what follows the level is the same for both.
bool StartShared(int episode, int level, int extra) {
    namespace rc = gameplay::random_chapter;
    if (!core::kDefinitive || !game::Desk()) return false;
    if (g_open) Close(true);   // waiting in the lobby, or anywhere else in the menu
    if (g_bookOpen) CloseBook(true);
    if (extra > gameplay::coop::kOldMark) { UseLevels(7); return StartOld(extra - gameplay::coop::kOldMark); }
    if (episode == rc::kEpisode) {
        if (!scit::random::IsRosso(extra) || !rc::StartHard(extra)) return false;   // (it says why on the screen)
        UseLevels(6);
    } else if (Cfg().chapter_levels != 8 || episode == 1 || episode == 4) UseLevels(0);
    return StartLevel(episode, level);
}
bool StartSharedBlizzard(int episode, int level, int hard) {
    namespace rc = gameplay::random_chapter;
    int as = 0;
    if (!game::Desk()) return false;
    if (episode == rc::kEpisode) {
        if (!rc::StartHard(hard)) return false;
        as = std::clamp(scit::random::HardChapterOf(hard), 1, 5);
    }
    if (shooter::On()) return StartLevel(episode, level);       // on from one level to the next: the mode goes on
    shooter::Begin(episode, level, as);
    return shooter::On();
}
int OldPlaying() { return OldLevelNow(); }
int CastNow() { return core::kDefinitive ? PickNow() : 0; }

#ifndef SCIT_DEFINITIVE_BUILD
int g_startWanted = 0;
void StartWanted() {
    if (opt::g_apply) { opt::g_apply = false; opt::Send(opt::kApply); Log("Resolution, shadows, controller or language: set through the game's own options"); }
    if (!g_wanted.empty()) { const auto all = std::move(g_wanted); g_wanted.clear(); for (const auto& [cmd, param] : all) GameCommand(cmd, param); }
    if (g_oldWanted) { const int n = g_oldWanted; g_oldWanted = 0; if (!StartOld(n)) Log("Classic level %s could not be started", std::to_string(n).c_str()); }
    if (!g_startWanted) return;
    const int at = g_startWanted;
    g_startWanted = 0;
    if (!GameCommand(kCmdPlayLevel, at)) Log("Level %s could not be started", (std::to_string(at >> 8) + "-" + std::to_string(at & 255)).c_str());
}
#endif
bool StartLevel(int episode, int level) {
    if (!g_realCmd || !game::Desk() || episode < 1 || episode > 255 || level < 1 || level > 255) return false;
    if (g_open) Close(true);   // a partner in co-op, taken along from the menu
    if (g_front) CloseFront(true);
    if (g_bookOpen) CloseBook(true);
    g_fromSets = false;
    gameplay::heroes::Asked(episode);
    if (!game::CommandsCount()) {   // from the mod's own frame: at the desktop's next update
#ifdef SCIT_DEFINITIVE_BUILD
        g_later.push_back({ kCmdPlayLevel, (episode << 8) | level });
#else
        g_startWanted = (episode << 8) | level;
#endif
        return true;
    }
    return GameCommand(kCmdPlayLevel, (episode << 8) | level);
}

// v80: the key for a Blizzard action is taken here, straight from the keyboard and the mouse.
void BindTick() {
    if (g_bindAction < 0) return;
    namespace bk = core::bkeys;
#ifndef SCIT_DEFINITIVE_BUILD
    const bool front = g_front == front::kSettings;
    const auto end = [front] { g_bindAction = -1; g_bindDone = Now(); g_helpFor = -2; if (front) FillFront(); else Refresh(); };
#else
    const bool front = false;
    const auto end = [] { g_bindAction = -1; g_bindDone = Now(); g_helpFor = -2; Refresh(); };
#endif
    if (!front && (!g_open || g_view != View::Page)) { g_bindAction = -1; return; }
    int down = 0;
    for (int vk = 1; vk <= 0xFE && !down; ++vk) {
        if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU) continue;   // the sided ones come after them
        if (GetAsyncKeyState(vk) & 0x8000) down = vk;
    }
    if (!g_bindArmed) { g_bindArmed = down == 0; return; }
    if (!down) return;
    int* keys = Cfg().blizzard_keys.v;
    const int action = g_bindAction;
    if (down == VK_ESCAPE) { end(); return; }
    if (down == VK_BACK) { keys[action] = 0; end(); return; }
    g_bindNoteFor = action;
    if (!bk::Allowed(down)) {
        g_bindNote = L"That key cannot be used here. Nothing changed.";
        PlayMenuSound(4);
    } else if (const int other = bk::Clash(keys, action, down); other >= 0) {
        g_bindNote = bk::Name(down) + L" is already the key for \"" + bk::kLabel[other] + L"\". Give that one another key first.";
        PlayMenuSound(4);
    } else {
        keys[action] = down;
        g_bindNote.clear();
    }
    end();
}
bool Binding() { return g_bindAction >= 0 || Now() - g_bindDone < 0.3; }

void OnFrame() {
    if(originalOpen)ReadOriginalMix();
    BindTick();
    DragWeaponView();
    if(WeaponPanel() && !Binding()){
        DWORD owner=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&owner);
        if(owner==GetCurrentProcessId()){
            for(int i=0;i<8;i++)if(GetAsyncKeyState('1'+i)&0x8000){
                if(i!=previewWeapon){
                    previewWeapon=i;
#ifndef SCIT_DEFINITIVE_BUILD
                    if(g_front)FillFront();else
#endif
                    Refresh();
                }
                break;
            }
        }
    }
    if(rehearsalPage>=0) {
        if(g_front ? g_front!=front::kSettings : !g_open || g_view!=View::Page || g_page!=rehearsalPage) { shooter::Rehearse(-1); rehearsalPage=-1; }
        else shooter::StepRehearsal();
    }
    // v11: a live page (Co-op) shows changes as they happen.
    static double lastLive = 0;
    if (g_open && g_view == View::Sets && game::InLevel()) Close(false);   // v41: a co-op partner started a level
    if (g_open && ((PickingLevel() && g_playSet) || (g_view == View::Page && Pages()[size_t(g_page)].live)) && Now() - lastLive > 0.5) { lastLive = Now(); Refresh(); }
    if (g_open) {
        TrackInput();
        if (g_usingPad != g_notePad) SetNote();
        UpdateHelp();
    } else if (g_available && !game::InLevel()) {
        DressChapters();
        // The chapters closed without their Cancel command: the same step back.
        static int was = 6;
        const int now = Submenu();
        if (g_fromSets && was == 1 && now == 6 && game::WindowVisible(game::kDeskMainMenu)) BackToSets();
        was = now;
    }
    NameLevel();   // v40
    // v66 "Try it": the window and the pause menu close, five seconds of play, then both come back to the same row.
    if (g_tryAsk) {
        g_tryAsk = false;
        if (g_open && g_view == View::Page && g_fromPause && game::InLevel()) {
            g_tryCat = g_cat; g_tryPage = g_page; g_tryRow = g_scroll + std::max(0, FocusedElem() - kValue0);
            Close(true);
            if (ContinueGame()) { g_tryStage = 1; g_tryUntil = Now() + 5.0; Log("Try it: five seconds of play"); }
        }
    }
    if (g_tryStage && !game::InLevel()) g_tryStage = 0;
    if (g_tryStage == 1 && !g_open && (Now() >= g_tryUntil || game::WindowVisible(game::kDeskPauseMenu))) {
        if (!game::WindowVisible(game::kDeskPauseMenu)) gameplay::RequestPause();
        g_tryStage = 2;
        g_tryUntil = Now() + 1.5;
    }
    if (g_tryStage == 2) {
        if (g_open) g_tryStage = 0;
        else if (game::WindowVisible(game::kDeskPauseMenu)) {
            g_tryStage = 0;
            if (Open(true)) { g_cat = g_tryCat; ShowPage(g_tryPage, g_tryRow); }
        } else if (Now() >= g_tryUntil) g_tryStage = 0;   // the game did not pause (he fell, the level ended): nothing more
    }
    static bool wasBack = false;
    const bool back = BackDown();
    if (g_open && Now() - g_openedAt > 0.15 && back && !wasBack) GoBack();
    g_holdKeys.Frame(back, Now());
    g_holdPad.Frame(back, Now());
    wasBack = back;
    PadBack();
    // Leaving the level / main menu behind the window's back (e.g. the game's own focus-loss pause):
    // nothing to do, the window stays modal until Back.
    if(displayUntil && Now()>=displayUntil){UndoDisplay();ApplyDisplayNow();if(g_open)Refresh();}
    if (g_displayDirty && Now() - g_displayChangedAt > 0.7) ApplyDisplayNow();
    RunRestart();

    // Page switching: LB / RB on the pad, Q / E or Page Up / Page Down on the keyboard.
    static bool wasPrev = false, wasNext = false;
    const WORD pad = g_pad.load();
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool focused = pid == GetCurrentProcessId();
    auto key = [&](int vk) { return focused && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const bool prev = (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || key('Q') || key(VK_PRIOR);
    const bool next = (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || key('E') || key(VK_NEXT);
    if (g_open && Now() - g_openedAt > 0.15) {
        if (prev && !wasPrev) ChangePage(-1);
        else if (next && !wasNext) ChangePage(1);
    }
    wasPrev = prev;
    wasNext = next;
    // v91: on through a long page past its first or last row shown (the arrow keys, the d-pad or the left stick, repeating
    // while held as the game's own steps do). Only when the game's step did not move the focus in this frame.
    {
        static int heldDir = 0, focusBefore = -1;
        static double repeatAt = 0;
        const SHORT ly = g_stickY.load();
        const bool up = (pad & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || (focused && g_keyUp.load());
        const bool down = (pad & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || (focused && g_keyDown.load());
        const int dir = up == down ? 0 : down ? 1 : -1;
        bool fire = false;
        if (dir != heldDir) { heldDir = dir; fire = dir != 0; repeatAt = Now() + 0.42; }
        else if (dir && Now() >= repeatAt) { fire = true; repeatAt = Now() + 0.11; }
        const bool list = g_open && Scrolls() && Now() - g_openedAt > 0.15 && !Binding();
        if (fire && list && FocusedElem() == focusBefore) StepList(dir);
        focusBefore = g_open ? FocusedElem() : -1;
    }
#ifdef SCIT_DEFINITIVE_BUILD
    PlayKeys();
    if (!BookPreview()) { WatchAdding(); OpenPausePage(); BookFrame(); NoteLevel(); DressMain(); }
#else
    if (FrontMode() && !FrontPreview()) { rosso::Watch(); FrontFrame(); NoteLevel(); DressMain(); }
#endif
    CoopTick();
    RunTour();
}

int LevelSet(int row) { static constexpr int k[] = { 0, 8, 4, 6 }, old[] = { 0, 2, 1, 3, 5, 4, 6 }; return core::kDefinitive ? old[std::clamp(row, 0, 6)] : k[std::clamp(row, 0, 3)]; }   // Original, Advent Calendar, The Long Way Home, Rosso Rabbit
void UseLevels(int which) {
    Cfg().chapter_levels = which;
}

std::vector<MenuText> AllTexts() {
    std::vector<MenuText> out;
    out.push_back({ MenuText::Help, kCarolsHelp });
    out.push_back({ MenuText::Help, kCarolsMissing });
    out.push_back({ MenuText::Help, kWinterHelp });
    out.push_back({ MenuText::Help, kFiresideHelp });
    const core::ModConfig saved = Cfg();
    out.push_back({ MenuText::Title, L"Mod Options" });
    out.push_back({ MenuText::Title, L"Choose your levels" });
    const auto list = [&out](const ListView& l) {
        out.push_back({ MenuText::Title, l.title });
        for (const auto& n : l.names) { out.push_back({ MenuText::List, NowMark(n) }); out.push_back({ MenuText::Title, n }); }
        for (const auto& h : l.helps) out.push_back({ MenuText::Help, h });
    };
    {   // v74: the player's own styles, empty and full, of every style and with the longest mix
        const core::styles::Shelf shelf = g_shelf;
        list(SlotsList());
        for (int i = 0; i < core::styles::Count(); ++i) {
            core::styles::Chooser ch;
            ch.Pick(Cfg(), i);
            for (int own = 0; own < 2; ++own) {
                for (int k = 0; k < core::styles::kSlots; ++k) { g_shelf.slot[k] = Cfg(); g_shelf.has[k] = true; }
                list(SlotsList());
                out.push_back({ MenuText::Help, L"One of your own. " + core::styles::From(Cfg()) });
                out.push_back({ MenuText::Help, core::styles::About(Cfg()) });
                list(HubList());
                Cfg().santa_speed = 1.5f; Cfg().santa_dash = 1; Cfg().santa_dash_style = 1; Cfg().exp_low_gravity = 1; Cfg().gift_finder = true; Cfg().checkpoint_travel = false; Cfg().camera_distance = 1.3f;
                Cfg().santa_ledge = 1; Cfg().santa_sack = 1; Cfg().pit_rescue = !Cfg().pit_rescue; Cfg().creature_reach = 1; Cfg().ranks = !Cfg().ranks; Cfg().infinite_lives = true; Cfg().game_mode = 1;
            }
        }
        for (g_slot = 0; g_slot < core::styles::kSlots; ++g_slot) list(SlotActList());
        g_slot = 0;
        g_shelf = shelf;
        for (int i = 0; i < core::styles::kSlots; ++i) out.push_back({ MenuText::Value, core::styles::PlaceName({ 1, i }) });
        out.push_back({ MenuText::Value, core::styles::PlaceName({ 2, 0 }) });
    }
    list(HubList());
    Cfg() = saved;
    if (core::kDefinitive) {
        for (int set : kGameSets) {
            Cfg().chapter_levels = set;
            out.push_back({ MenuText::Title, SetName(set) });
            out.push_back({ MenuText::Help, SetInfo(set) });
            for (int c = 0; c < ChaptersOf(set); ++c) {
                out.push_back({ MenuText::Title, ChapterName(set, c) });
                out.push_back({ MenuText::Help, ChapterStory(set, c) });
                for (int l = 0; l < LevelsOf(set, c); ++l) {
                    out.push_back({ MenuText::Title, LevelName(set, c, l) });
                    out.push_back({ MenuText::Title, ChapterName(set, c) + L": " + LevelName(set, c, l) });
                    out.push_back({ MenuText::Help, LevelStory(set, c, l) });
                }
            }
        }
        out.push_back({ MenuText::Help, L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble." });
        Cfg() = saved;
    }
    for (int k = 0; k < kLevelSets; ++k) { const int i = LevelSet(k); out.push_back({ MenuText::List, SetName(i) }); out.push_back({ MenuText::Title, SetName(i) }); out.push_back({ MenuText::Help, SetInfo(i) }); }
    out.push_back({ MenuText::Title, kMerryChristmas });
    out.push_back({ MenuText::Help, kCutChapter });
    out.push_back({ MenuText::Help, kCutLevel });
    out.push_back({ MenuText::List, L"1-2  The Village Square" });
    out.push_back({ MenuText::List, ChapterRow(0) });
    for (int id : { 31, 32, 33, 34, 35, 71, 72, 73, 74, 75, 76 }) {
        if (!scit::random::HardExists(id)) continue;
        out.push_back({ MenuText::List, gameplay::random_chapter::HardChapterName(id) + L" (failed)" });
        for (int l = 1; l <= 4; ++l) {
            out.push_back({ MenuText::Title, gameplay::random_chapter::HardStageName(id, l) });
            out.push_back({ MenuText::Small, LevelInfo(gameplay::random_chapter::HardStageName(id, l), 0) });
        }
        out.push_back({ MenuText::Title, gameplay::random_chapter::HardChapterName(id) });
    }
    for (const Category& c : Categories()) {
        if (!c.name || !c.name[0]) continue;
        out.push_back({ MenuText::List, c.name });
        out.push_back({ MenuText::Help, c.blurb });
        for (int i = 0; i < core::presets::Count(); ++i) {   // v21: the line with how it is set
            core::presets::Apply(Cfg(), i);
            for (int m = 0; m < gameplay::modes::kModeCount; ++m) { Cfg().game_mode = m; out.push_back({ MenuText::Help, HubHelp(c) }); }
            Cfg().santa_anims = Cfg().santa_anims ? 0 : 3;
            Cfg().creature_speed = 1.75f;
            Cfg().creature_fight = 2;
            Cfg().creature_where = 1;
            Cfg().creature_tough = 2;
            Cfg().creature_knock = 2;
            Cfg().santa_dash = 1;
            Cfg().santa_ledge = 1;
            Cfg().santa_sack = 2;
            Cfg().exp_wall_jump = Cfg().pit_rescue = Cfg().checkpoint_travel = true;
            out.push_back({ MenuText::Help, HubHelp(c) });
        }
        Cfg() = saved;
        for (int pi : c.pages)
            out.push_back({ MenuText::Title, PageTitle(c, Pages()[size_t(pi)], 2, int(c.pages.size())) });
    }
    for (bool pad : { false, true })
        for (Hint h : { Hint::Sets, Hint::List, Hint::First, Hint::Page, Hint::Pages, Hint::Levels }) out.push_back({ MenuText::Note, HintText(pad, h) });
    out.push_back({ MenuText::Value, L"Paused in co-op" });   // v38
    out.push_back({ MenuText::Help, L"Playing together, the leader's Creatures settings count for both." });
    out.push_back({ MenuText::Help, L"Paused while you play together: it is the Original Game for both of you." });
    for (Page& p : Pages()) {
        if (p.live && !p.scrolls && wcscmp(p.name, L"Co-op style") != 0) continue;   // Co-op: names and status come from Steam
        for (Row& r : p.rows) {
            if (r.live) continue;   // v91: a list's rows from a live page, as above
            if (r.button) { out.push_back({ MenuText::List, LabelOf(r) }); out.push_back({ MenuText::Help, r.help() }); continue; }
            if (r.header) { out.push_back({ MenuText::Title, LabelOf(r) }); continue; }   // v91: across the list, not in a label's box
            out.push_back({ MenuText::Label, LabelOf(r) });
            for (int mode : { 0, 1, 4, 5 }) {   // the mode changes some rows
            Cfg().game_mode = mode;
            for (int i = 0; i < 24; ++i) {
                out.push_back({ MenuText::Value, r.value() });
                if (r.help) out.push_back({ MenuText::Help, r.help() });
                if (r.action) break;
                r.step(i < 12 ? 1 : -1);
            }
            }
            Cfg() = saved;
        }
    }
    return out;
}

std::vector<MenuPlace> Outline() {
    std::vector<MenuPlace> out;
    for (const Category& k : Categories())
        for (int pi : k.pages) {
            MenuPlace m{ k.name, Pages()[size_t(pi)].name, {}, 0 };
            m.scrolls = Pages()[size_t(pi)].scrolls;
            for (const Row& r : Pages()[size_t(pi)].rows) { m.rows.push_back(r.label); m.headers.push_back(r.header); m.buttons += r.button ? 1 : 0; m.shown += !r.visible || r.visible() ? 1 : 0; }
            out.push_back(std::move(m));
        }
    return out;
}

// v113: the pages of Blizzard's own menu, which picks its rows by name (one that is not picked cannot be reached there).
std::vector<MenuPlace> BlizzardOutline() {
    const core::ModConfig saved = Cfg();
    Cfg().fpsShell = true;
    std::vector<MenuPlace> out;
    for (const Page& p : BuildPages()) {
        MenuPlace m{ L"", p.name, {}, 0 };
        for (const Row& r : p.rows) { m.rows.push_back(r.label); m.shown += !r.visible || r.visible() ? 1 : 0; }
        out.push_back(std::move(m));
    }
    Cfg() = saved;
    return out;
}

void UiSound(int id) { if (game::Desk()) PlayMenuSound(id); }

} // namespace scit::menu
