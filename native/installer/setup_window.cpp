// v34 SCIT-HD-Enhanced-Setup.exe: one window to install, update and uninstall the mod (logic: setup_core.cpp).
// Without a window, for checks: --install | --uninstall | --status  --dir <folder> [--preset <name>] [--set-aside]
// [--start original|graphics|rewrapped] [--levels steam|rewrapped] [--rosso <folder of his game> | --no-rosso]
// [--chapters] [--delete-mine] [--classic-music <folder>] [--custom-music <folder>]; the exit code is 0 when it worked.
#include "installer/setup_core.hpp"
#include "core/version_text.hpp"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>

#include <cstdio>
#include <thread>

using namespace scit;
namespace fs = std::filesystem;

namespace {

// v65: the same program is built twice: as the platform mod's installer, and (SCIT_SETUP_BLIZZARD) as Blizzard's, which
// installs the original game's fixes and the first-person mode and asks nothing about the platform mod.
#ifdef SCIT_SETUP_BLIZZARD
constexpr bool kBliz = true;
constexpr wchar_t kTitle[] = L"SCIT Blizzard Setup";
#else
constexpr bool kBliz = false;
constexpr wchar_t kTitle[] = L"Rewrapped Setup";
#endif
constexpr setup::Part kPart = kBliz ? setup::Part::Blizzard : setup::Part::Platform;
enum Id { kDir = 100, kBrowse, kState, kClassic, kLooks, kRecommended, kKeep, kChapters, kInstall, kUninstall, kMusic, kClose, kBar, kNote, kSteam, kOwnLevels, kRosso, kRossoDir, kRossoFind };
constexpr UINT kMsgProgress = WM_APP + 1, kMsgDone = WM_APP + 2;

HWND g_wnd = nullptr;
HFONT g_font = nullptr, g_bold = nullptr;
int g_dpi = 96;
fs::path g_dir, g_shown, g_rossoFrom;   // g_shown: the folder the choices were set for; g_rossoFrom: where Rosso's game is, chosen here
setup::Look g_look;
std::atomic<bool> g_cancel{ false };
bool g_busy = false;
std::thread g_worker;
setup::Build g_built = setup::Build::Done;
std::wstring g_buildError;

int D(int v) { return MulDiv(v, g_dpi, 96); }
HWND Item(int id) { return GetDlgItem(g_wnd, id); }
void Text(int id, const std::wstring& s) {   // only a changed text is drawn again
    wchar_t now[1024] = {};
    GetWindowTextW(Item(id), now, 1024);
    if (s != now) SetWindowTextW(Item(id), s.c_str());
}
std::wstring Wide(const std::string& s) { return { s.begin(), s.end() }; }

setup::File Payload(int id, const wchar_t* name) {
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    return { name, r ? LockResource(LoadResource(nullptr, r)) : nullptr, r ? SizeofResource(nullptr, r) : 0 };
}
std::vector<setup::File> Payloads() {
    std::vector<setup::File> out{ Payload(101, L"d3d9.dll"), Payload(102, L"scit-levels.exe"), Payload(104, L"scit-rosso.exe") };
    const auto music = setup::Music();
    for (int i = 0; i < int(music.size()); ++i) out.push_back(Payload(110 + i, music[size_t(i)].c_str()));
    return out;
}
bool PayloadsOk() { for (const auto& f : Payloads()) if (!f.data || !f.size) return false; return true; }

// A question or a message in Windows' own style. Returns the button.
int Ask(const wchar_t* head, const std::wstring& text, PCWSTR icon, std::vector<TASKDIALOG_BUTTON> buttons = {}, const wchar_t* check = nullptr, BOOL* checked = nullptr) {
    TASKDIALOGCONFIG c{ sizeof c };
    c.hwndParent = g_wnd;
    c.dwFlags = TDF_POSITION_RELATIVE_TO_WINDOW | TDF_ALLOW_DIALOG_CANCELLATION;
    c.pszWindowTitle = kTitle;
    c.pszMainIcon = icon;
    c.pszMainInstruction = head;
    c.pszContent = text.c_str();
    c.cButtons = UINT(buttons.size());
    c.pButtons = buttons.data();
    c.dwCommonButtons = buttons.empty() ? TDCBF_OK_BUTTON : TDCBF_CANCEL_BUTTON;
    c.pszVerificationText = check;
    int hit = 0;
    if (FAILED(TaskDialogIndirect(&c, &hit, nullptr, checked))) hit = MessageBoxW(g_wnd, text.c_str(), head, buttons.empty() ? MB_OK : MB_OKCANCEL) == IDOK && !buttons.empty() ? buttons[0].nButtonID : IDCANCEL;
    return hit;
}

void Refresh() {
    g_look = g_dir.empty() ? setup::Look{} : setup::Inspect(g_dir, kPart);
    // v65: this mod is here if its own list is (an install from before the lists were two counts as the platform mod's).
    const bool files = g_look.proxy == setup::Proxy::Ours, other = kBliz ? g_look.platform : g_look.blizzard;
    const bool ours = files && (kBliz ? g_look.blizzard : g_look.platform || !g_look.blizzard);
    std::wstring s;
    if (g_dir.empty()) s = L"The game wasn't found. Choose its folder with Browse.";
    else if (!g_look.game) s = L"The game isn't in this folder.";
    else if (!g_look.knownVersion) s = L"This version of the game isn't supported. The mod is made for the Steam version of July 2023, and would stay off.";
    else if (ours) {
        s = g_look.version.empty() ? L"An older version of the mod is installed." : L"Installed: version " + Wide(core::VersionText(g_look.version)) + L".";
        if (g_look.version != SCIT_ENHANCED_VERSION) s += L" This is version " + Wide(core::VersionText()) + L".";
    } else if (files && other) s = kBliz ? L"Game found. Blizzard isn't installed yet. Rewrapped is: the two work side by side, each with its own settings."
                                         : L"Game found. Rewrapped isn't installed yet. Blizzard is: the two work side by side, each with its own settings.";
    else s = L"Game found. The mod isn't installed yet.";
    if (g_look.game && g_look.running) s += L"\nThe game is running: close it first.";
    Text(kState, s);
    const bool can = g_look.game && g_look.knownVersion && !g_busy;
    Text(kInstall, !ours ? L"Install" : g_look.version == SCIT_ENHANCED_VERSION ? L"Install again" : L"Update");
    EnableWindow(Item(kInstall), can);
    EnableWindow(Item(kUninstall), g_look.game && !g_busy && (ours || (g_look.leftovers && !other)));
    EnableWindow(Item(kMusic), g_look.game && !g_busy && ours);
    for (int id : { kClassic, kLooks, kRecommended }) EnableWindow(Item(id), can && !g_look.settings);
    ShowWindow(Item(kKeep), (kBliz ? g_look.blizzardSettings : g_look.settings) ? SW_SHOW : SW_HIDE);
    const int missing = g_look.chapters - g_look.chaptersReady;
    if (!kBliz) {
        if (g_shown != g_dir) {   // what is there now is what is ticked
            g_shown = g_dir;
            g_rossoFrom.clear();
            CheckRadioButton(g_wnd, kSteam, kOwnLevels, ours && g_look.settings && !g_look.extraLevels ? kSteam : kOwnLevels);
            CheckDlgButton(g_wnd, kRosso, g_look.rosso ? BST_CHECKED : BST_UNCHECKED);
        }
        for (int id : { kSteam, kOwnLevels, kRosso }) EnableWindow(Item(id), can);
        const bool rosso = IsDlgButtonChecked(g_wnd, kRosso) != 0;
        EnableWindow(Item(kRossoFind), can && rosso);
        Text(kRossoDir, !rosso ? L"Made from your own copy of Rosso Rabbit in Trouble." : !g_rossoFrom.empty() ? g_rossoFrom.wstring() : g_look.rosso ? L"His levels are installed." : L"Choose the folder of his game.");
    }
    if (kBliz) {
        if (g_shown != g_dir) {
            g_shown = g_dir;
            CheckDlgButton(g_wnd, kOwnLevels, ours && g_look.blizzardLevels ? BST_CHECKED : BST_UNCHECKED);
        }
        EnableWindow(Item(kOwnLevels), can);
    }
    EnableWindow(Item(kChapters), can && missing > 0 && IsDlgButtonChecked(g_wnd, kOwnLevels));
    Text(kChapters, missing > 0 ? L"&Make them now (" + std::to_wstring((setup::kChapterBytes * missing) >> 20) + L" MB, a few minutes). Else the game does it while you play."
                                : std::wstring(L"These levels are ready."));
    for (int id : { kDir, kBrowse }) EnableWindow(Item(id), !g_busy);
    Text(kClose, g_busy ? L"Cancel" : L"Close");
    ShowWindow(Item(kBar), g_busy ? SW_SHOW : SW_HIDE);
}

fs::path PickFolder(const wchar_t* title) {
    IFileOpenDialog* d = nullptr;
    fs::path out;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return out;
    DWORD o = 0;
    d->GetOptions(&o);
    d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    d->SetTitle(title);
    if (SUCCEEDED(d->Show(g_wnd))) {
        IShellItem* it = nullptr;
        PWSTR p = nullptr;
        if (SUCCEEDED(d->GetResult(&it)) && SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) { out = p; CoTaskMemFree(p); }
        if (it) it->Release();
    }
    d->Release();
    return out;
}

void Browse() {
    const fs::path p = PickFolder(L"The folder with SantaClausInTrouble.exe");
    if (p.empty()) return;
    g_dir = p;
    Text(kDir, g_dir.wstring());
    Text(kNote, L"");
    Refresh();
}

void FindRosso() {
    const fs::path p = PickFolder(L"The folder of Rosso Rabbit in Trouble");
    if (!p.empty() && setup::HasRosso(p)) g_rossoFrom = p;
    else if (!p.empty()) Ask(L"Rosso Rabbit isn't there", L"This folder doesn't have Rosso Rabbit in Trouble (its levels are in the file bb.xpk).", TD_INFORMATION_ICON);
    if (g_rossoFrom.empty() && !g_look.rosso) CheckDlgButton(g_wnd, kRosso, BST_UNCHECKED);
    Refresh();
}
void RossoTicked() {
    if (IsDlgButtonChecked(g_wnd, kRosso) && g_rossoFrom.empty() && !g_look.rosso) FindRosso();
    else Refresh();
}

// True if the folder can be changed. Otherwise offers to start again with administrator rights.
bool Writable() {
    if (g_look.writable) return true;
    if (Ask(L"Windows protects this folder", L"Changing the game's folder needs administrator rights here. Start this setup again with them?", TD_SHIELD_ICON, { { 100, L"Start again" } }) != 100) return false;
    wchar_t me[1024] = {};
    GetModuleFileNameW(nullptr, me, 1024);
    const std::wstring args = L"--dir \"" + g_dir.wstring() + L"\"";
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(g_wnd, L"runas", me, args.c_str(), nullptr, SW_SHOWNORMAL)) > 32) DestroyWindow(g_wnd);
    return false;
}

bool GameClosed() {
    while (g_look.running) {
        if (Ask(L"The game is running", L"Close Santa Claus in Trouble, then continue.", TD_WARNING_ICON, { { 100, L"Continue" } }) != 100) return false;
        Refresh();
    }
    return true;
}

void Finished() {
    std::wstring t = kBliz ? g_look.platform ? L"Start the game from Steam as usual. Blizzard is in the main menu, under New Game; its settings are under Mod Options."
                 : L"Start the game from Steam as usual. New Game starts Blizzard, and everything can be changed in the game under Settings."
                           : L"Start the game from Steam as usual. Everything can be changed in the game under Settings.";
    if (g_built == setup::Build::Cancelled) t += std::wstring(L"\n\nIt was stopped early. ") + (kBliz ? L"The levels that are missing are made while you play." : L"Rewrapped's levels that are missing are made while you play; Rosso Rabbit's can be added by starting this setup again.");
    if (g_built == setup::Build::Failed || g_built == setup::Build::NoSpace) t += L"\n\nNot all levels are there: " + g_buildError + L" The rest of the mod works.";
    Text(kNote, L"The mod is installed.");
    Ask(L"The mod is installed", t, g_built == setup::Build::Failed || g_built == setup::Build::NoSpace ? TD_WARNING_ICON : TD_INFORMATION_ICON);
}

void DoInstall() {
    Refresh();
    if (!IsWindowEnabled(Item(kInstall)) || !GameClosed() || !Writable()) return;
    setup::InstallOptions o;
    o.preset = IsDlgButtonChecked(g_wnd, kClassic) ? "Classic" : IsDlgButtonChecked(g_wnd, kLooks) ? "Classic + looks" : "Recommended";
    o.part = kPart;
    const bool own = IsDlgButtonChecked(g_wnd, kOwnLevels), rosso = !kBliz && IsDlgButtonChecked(g_wnd, kRosso);
    if (!kBliz) {
        o.start = IsDlgButtonChecked(g_wnd, kClassic) ? 0 : IsDlgButtonChecked(g_wnd, kLooks) ? 1 : 2;
        o.extraLevels = own;
        std::wstring gone;
        if (!own && g_look.chaptersReady && !g_look.blizzard) gone = L"Rewrapped's own levels";
        if (!rosso && g_look.rosso) gone += (gone.empty() ? L"" : L" and ") + std::wstring(L"Rosso Rabbit's levels") + (g_look.blizzard ? L" (from Blizzard too)" : L"");
        if (!gone.empty() && Ask(L"Take levels out?", L"This removes " + gone + L" from the game. Your saved game, medals and best times stay, and you can add the levels again with this setup.",
                                 TD_WARNING_ICON, { { 100, L"Remove them" } }) != 100) return;
    }
    if (kBliz) {
        o.extraLevels = own;
        if (!own && g_look.blizzardLevels && g_look.chaptersReady && !g_look.platform &&
            Ask(L"Take levels out?", L"This removes the Advent calendar and The Long Way Home from the game. Your best times stay, and you can add the levels again with this setup.",
                TD_WARNING_ICON, { { 100, L"Remove them" } }) != 100) return;
    }
    if (g_look.proxy == setup::Proxy::Other) {
        if (Ask(L"Another mod is here", L"This folder has a d3d9.dll of another mod (for example ReShade or DXVK). Both can't be active at once.\n\n"
                                        L"Setup can set it aside as d3d9.dll.before-scit. Uninstalling this mod puts it back.", TD_WARNING_ICON, { { 100, L"Set it aside and install" } }) != 100) return;
        o.setAside = true;
    }
    const bool chapters = IsWindowEnabled(Item(kChapters)) && IsDlgButtonChecked(g_wnd, kChapters);
    std::wstring error;
    if (!setup::Install(g_dir, Payloads(), o, error)) { Refresh(); Ask(L"The mod wasn't installed", error + L"\n\nNothing was changed.", TD_ERROR_ICON); return; }
    g_built = setup::Build::Done;
    if (kBliz) {
        if (!own && !setup::RemoveLevels(g_dir, error, kPart)) { g_built = setup::Build::Failed; g_buildError = error; }
    } else {
        if ((!own && !setup::RemoveLevels(g_dir, error)) || (!rosso && !setup::RemoveRosso(g_dir, error))) { g_built = setup::Build::Failed; g_buildError = error; }
    }
    const fs::path from = rosso ? g_rossoFrom : fs::path();
    g_rossoFrom.clear();
    if (!chapters && from.empty()) { Refresh(); Finished(); return; }
    g_busy = true;
    g_cancel = false;
    Refresh();
    Text(kNote, from.empty() ? L"The mod is installed. Making the levels..." : L"The mod is installed. Making Rosso Rabbit's levels...");
    if (g_worker.joinable()) g_worker.join();
    g_worker = std::thread([dir = g_dir, wnd = g_wnd, from, chapters] {
        std::wstring first;
        const setup::Build his = from.empty() ? setup::Build::Done : setup::AddRosso(dir, from, g_cancel, first);
        if (chapters && his != setup::Build::Cancelled) g_built = setup::BuildChapters(dir, g_cancel, [wnd](double f, int done, int total) { PostMessageW(wnd, kMsgProgress, WPARAM(f * 1000), MAKELPARAM(done, total)); }, g_buildError, kPart);
        if (his != setup::Build::Done && (g_built == setup::Build::Done || his == setup::Build::Cancelled)) { g_built = his; g_buildError = first; }
        PostMessageW(wnd, kMsgDone, 0, 0);
    });
}

void DoUninstall() {
    Refresh();
    if (!IsWindowEnabled(Item(kUninstall)) || !GameClosed() || !Writable()) return;
    BOOL mine = FALSE;
    const bool stays = kBliz ? g_look.platform : g_look.blizzard;   // v65: the other mod, and the files the two share
    const std::wstring what = stays ? (kBliz ? L"This removes Blizzard from the game. Rewrapped stays as it is." : L"This removes Rewrapped from the game. Blizzard stays as it is.")
                                    : L"This removes the mod, its menus and the levels it added. Your saved game and your own music files stay.";
    if (Ask(L"Remove the mod?", what, TD_WARNING_ICON, { { 100, L"Uninstall" } },
            kBliz ? L"Also delete my Blizzard settings and best times" : L"Also delete my mod settings, records and ghosts", &mine) != 100) return;
    std::wstring error;
    const bool ok = setup::Uninstall(g_dir, mine != FALSE, error, kPart);
    Refresh();
    Text(kNote, ok ? L"The mod is removed." : L"");
    if (ok) Ask(L"The mod is removed", stays ? L"The other mod is as it was." : L"The game is as it was before.", TD_INFORMATION_ICON);
    else Ask(L"Not everything could be removed", error + L"\n\nClose other programs and try again.", TD_ERROR_ICON);
}

std::wstring Files(int n) { return std::to_wstring(n) + (n == 1 ? L" file" : L" files"); }
std::wstring MusicResult(const setup::MusicFound& m, const setup::MusicAdded& r, bool classic) {
    std::wstring t = Files(r.added) + L" added.";
    if (r.there) t += L" " + Files(r.there) + (r.there == 1 ? L" with the same name was" : L" with the same names were") + L" there already and stayed as before.";
    t += std::wstring(L"\n\nIn the game: Settings > Sound > Soundtrack > ") + (classic ? L"Classic." : L"Custom folder.");
    if (classic && !m.menu) t += L"\n\nNo file has \"menu\" in its name, so the same music plays in the menus and in the levels. A file named like \"Menu.mp3\" plays only in the menus.";
    return t;
}

void DoMusic() {
    Refresh();
    if (!IsWindowEnabled(Item(kMusic)) || !Writable()) return;
    const fs::path from = PickFolder(L"The folder with your music files");
    if (from.empty()) return;
    const setup::MusicFound m = setup::FindMusic(from);
    if (m.files.empty()) { Ask(L"No music here", L"This folder has no mp3, ogg, wav, flac or mid files. Folders inside it aren't searched.", TD_INFORMATION_ICON); return; }
    const int pick = Ask(L"Where should this music play?", L"Found " + Files(int(m.files.size())) + L" (" + std::to_wstring((m.bytes >> 20) + 1) + L" MB). They are copied into the game's folder.\n\n"
                         L"Classic soundtrack: the music of the game of 2002, if you have it. Custom: anything else.", TD_INFORMATION_ICON, { { 100, L"Classic soundtrack" }, { 101, L"Custom" } });
    if (pick != 100 && pick != 101) return;
    setup::MusicAdded r;
    std::wstring error;
    const bool ok = setup::AddMusic(g_dir, m, pick == 100, r, error);
    if (ok) Ask(L"Your music is ready", MusicResult(m, r, pick == 100), TD_INFORMATION_ICON);
    else Ask(L"Not everything was copied", error + L"\n\n" + Files(r.added) + L" added before that.", TD_ERROR_ICON);
}

void Cancel() {
    if (!g_busy) { DestroyWindow(g_wnd); return; }
    g_cancel = true;
    EnableWindow(Item(kClose), FALSE);
    Text(kNote, L"Stopping...");
}

HWND Make(const wchar_t* cls, const wchar_t* text, DWORD style, int id, int x, int y, int w, int h, HFONT font = nullptr) {
    HWND c = CreateWindowExW(wcscmp(cls, L"EDIT") == 0 ? WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | WS_VISIBLE | style, D(x), D(y), D(w), D(h), g_wnd,
                             reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
    SendMessageW(c, WM_SETFONT, WPARAM(font ? font : g_font), TRUE);
    return c;
}
constexpr int kW = 560, kH = kBliz ? 536 : 618;

void Fill() {
    const std::wstring head = (kBliz ? L"SCIT Blizzard " : L"Rewrapped ") + Wide(core::VersionText());
    Make(L"STATIC", head.c_str(), SS_NOPREFIX, 0, 20, 16, 520, 28, g_bold);
    Make(L"STATIC", kBliz ? L"An unofficial first-person mode for Santa Claus in Trouble (HD)" : L"An unofficial mod for Santa Claus in Trouble (HD)", SS_NOPREFIX, 0, 20, 46, 520, 20);
    Make(L"STATIC", L"Game folder", 0, 0, 20, 80, 520, 18);
    Make(L"EDIT", g_dir.c_str(), ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, kDir, 20, 100, 420, 25);
    Make(L"BUTTON", L"B&rowse...", WS_TABSTOP, kBrowse, 448, 99, 92, 27);
    Make(L"STATIC", L"", SS_NOPREFIX, kState, 20, 134, 520, 40);
    if (kBliz) {   // v65: nothing to choose: what it installs, in words, where the other installer asks how to play
        Make(L"BUTTON", L"What is installed", BS_GROUPBOX, 0, 20, 180, 520, 118);
        Make(L"STATIC", L"Blizzard: the game's levels in first person, with eight weapons and creatures that fight back.", SS_NOPREFIX, 0, 34, 202, 490, 20);
        Make(L"STATIC", L"The fixes: widescreen, frame rate, picture, controller and sound. New scenery and new music.", SS_NOPREFIX, 0, 34, 226, 490, 20);
        Make(L"STATIC", L"Nothing of Rewrapped, the platform mod (new moves, co-op). The two can be side by side.", SS_NOPREFIX, 0, 34, 250, 490, 20);
        Make(L"STATIC", L"Your Blizzard settings are kept. Change them in the game under Settings.", 0, kKeep, 34, 273, 490, 18);
        Make(L"BUTTON", L"Extra levels", BS_GROUPBOX, 0, 20, 308, 520, 104);
        Make(L"BUTTON", L"Re&wrapped's levels too: 45 more", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, kOwnLevels, 34, 330, 490, 20);
        Make(L"STATIC", L"The Advent calendar (25) and The Long Way Home (20), with more creatures for Blizzard.", SS_NOPREFIX, 0, 52, 352, 472, 18);
        Make(L"BUTTON", L"", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, kChapters, 52, 377, 472, 20);
        Make(PROGRESS_CLASSW, L"", 0, kBar, 20, 428, 520, 14);
        SendMessageW(Item(kBar), PBM_SETRANGE32, 0, 1000);
        Make(L"STATIC", L"", SS_NOPREFIX, kNote, 20, 448, 520, 20);
        Make(L"BUTTON", L"&Uninstall...", WS_GROUP | WS_TABSTOP, kUninstall, 20, 486, 110, 30);
        Make(L"BUTTON", L"Add my &music...", WS_TABSTOP, kMusic, 138, 486, 130, 30);
        Make(L"BUTTON", L"&Install", BS_DEFPUSHBUTTON | WS_TABSTOP, kInstall, 312, 486, 110, 30);
        Make(L"BUTTON", L"Close", WS_TABSTOP, kClose, 430, 486, 110, 30);
        CheckDlgButton(g_wnd, kChapters, BST_CHECKED);
        return;
    }
    Make(L"BUTTON", L"Which levels?", BS_GROUPBOX, 0, 20, 180, 520, 138);
    Make(L"BUTTON", L"&Steam levels only: Original and Classic Mode", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, kSteam, 34, 201, 490, 20);
    Make(L"STATIC", L"With all of Rewrapped's graphics, moves, camera and creatures.", SS_NOPREFIX, 0, 52, 222, 472, 18);
    Make(L"BUTTON", L"Steam levels + Re&wrapped levels: 45 more", BS_AUTORADIOBUTTON, kOwnLevels, 34, 244, 490, 20);
    Make(L"STATIC", L"The Advent calendar (25) and The Long Way Home (20).", SS_NOPREFIX, 0, 52, 265, 472, 18);
    Make(L"BUTTON", L"", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, kChapters, 52, 287, 472, 20);
    Make(L"BUTTON", L"&Rosso Rabbit's levels too", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, kRosso, 34, 328, 380, 20);
    Make(L"STATIC", L"", SS_NOPREFIX | SS_PATHELLIPSIS, kRossoDir, 52, 350, 388, 18);
    Make(L"BUTTON", L"&Folder...", WS_TABSTOP, kRossoFind, 448, 334, 92, 27);
    Make(L"BUTTON", L"How should the game play at first?", BS_GROUPBOX, 0, 20, 378, 520, 118);
    Make(L"BUTTON", L"&Original: the game exactly as it was", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, kClassic, 34, 400, 490, 20);
    Make(L"BUTTON", L"Original with Rewrapped &graphics: plays the same, looks better", BS_AUTORADIOBUTTON, kLooks, 34, 424, 490, 20);
    Make(L"BUTTON", L"R&ecommended: new moves, easier jumps, creatures that notice you", BS_AUTORADIOBUTTON, kRecommended, 34, 448, 490, 20);
    Make(L"STATIC", L"Your settings are kept. Change them in the game under Settings.", 0, kKeep, 34, 471, 490, 18);
    Make(PROGRESS_CLASSW, L"", 0, kBar, 20, 510, 520, 14);
    SendMessageW(Item(kBar), PBM_SETRANGE32, 0, 1000);
    Make(L"STATIC", L"", SS_NOPREFIX, kNote, 20, 530, 520, 20);
    Make(L"BUTTON", L"&Uninstall...", WS_GROUP | WS_TABSTOP, kUninstall, 20, 568, 110, 30);
    Make(L"BUTTON", L"Add my &music...", WS_TABSTOP, kMusic, 138, 568, 130, 30);
    Make(L"BUTTON", L"&Install", BS_DEFPUSHBUTTON | WS_TABSTOP, kInstall, 312, 568, 110, 30);
    Make(L"BUTTON", L"Close", WS_TABSTOP, kClose, 430, 568, 110, 30);
    CheckRadioButton(g_wnd, kClassic, kRecommended, kRecommended);
    CheckRadioButton(g_wnd, kSteam, kOwnLevels, kOwnLevels);
    CheckDlgButton(g_wnd, kChapters, BST_CHECKED);
}

LRESULT CALLBACK Proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case kBrowse: Browse(); break;
        case kInstall: DoInstall(); break;
        case kUninstall: DoUninstall(); break;
        case kMusic: DoMusic(); break;
        case kSteam: case kOwnLevels: Refresh(); break;
        case kRosso: RossoTicked(); break;
        case kRossoFind: FindRosso(); break;
        case kClose: case IDCANCEL: Cancel(); break;
        }
        return 0;
    case WM_ACTIVATE:   // back from the game or Explorer
        if (LOWORD(wp) != WA_INACTIVE && Item(kClose) && !g_busy) Refresh();
        return DefWindowProcW(w, m, wp, lp);
    case kMsgProgress:
        SendMessageW(Item(kBar), PBM_SETPOS, wp, 0);
        if (!g_cancel && HIWORD(lp)) Text(kNote, L"The mod is installed. Making the levels: chapter " + std::to_wstring(LOWORD(lp)) + L" of " + std::to_wstring(HIWORD(lp)) + L" ready");
        return 0;
    case kMsgDone:
        if (g_worker.joinable()) g_worker.join();
        g_busy = false;
        EnableWindow(Item(kClose), TRUE);
        Refresh();
        Finished();
        return 0;
    case WM_CTLCOLORSTATIC:
        SetBkColor(reinterpret_cast<HDC>(wp), GetSysColor(COLOR_WINDOW));
        return LRESULT(GetSysColorBrush(COLOR_WINDOW));
    case WM_CLOSE: Cancel(); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

void Say(const std::wstring& s) {   // for the checks that run it without a window
    const int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string u(size_t(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, u.data(), n, nullptr, nullptr);
    u.back() = '\n';
    DWORD wrote = 0;
    if (HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); h && h != INVALID_HANDLE_VALUE) WriteFile(h, u.data(), DWORD(u.size()), &wrote, nullptr);
}

int Quiet(const std::wstring& what, const setup::InstallOptions& o, bool chapters, bool mine, const fs::path& music, const fs::path& rosso, bool noRosso) {
    std::wstring error;
    if (what == L"--classic-music" || what == L"--custom-music") {
        const setup::MusicFound m = setup::FindMusic(music);
        setup::MusicAdded r;
        const bool ok = setup::AddMusic(g_dir, m, what == L"--classic-music", r, error);
        Say(ok ? MusicResult(m, r, what == L"--classic-music") : error);
        return ok ? 0 : 1;
    }
    if (what == L"--status") {
        for (const fs::path& p : setup::FindGame()) Say(L"found: " + p.wstring());
        const setup::Look l = setup::Inspect(g_dir, kPart);
        Say(L"game=" + std::to_wstring(l.game) + L" known=" + std::to_wstring(l.knownVersion) + L" proxy=" + std::to_wstring(int(l.proxy)) + L" version=" + Wide(l.version) + L" settings=" +
            std::to_wstring(l.settings) + L" levels=" + std::to_wstring(l.extraLevels) + L" rosso=" + std::to_wstring(l.rosso) + L" platform=" + std::to_wstring(l.platform) + L" blizzard=" + std::to_wstring(l.blizzard) + L" running=" + std::to_wstring(l.running) + L" writable=" + std::to_wstring(l.writable) + L" chapters=" + std::to_wstring(l.chaptersReady) + L"/" + std::to_wstring(l.chapters));
        return l.game ? 0 : 1;
    }
    if (what == L"--uninstall") {
        if (setup::Uninstall(g_dir, mine, error, kPart)) return 0;
        Say(error);
        return 1;
    }
    if (!setup::Install(g_dir, Payloads(), o, error)) { Say(error); return 1; }
    if ((o.extraLevels == 0 && !setup::RemoveLevels(g_dir, error, kPart)) || (noRosso && !setup::RemoveRosso(g_dir, error))) { Say(error); return 2; }
    if (!rosso.empty() && setup::AddRosso(g_dir, rosso, g_cancel, error) != setup::Build::Done) { Say(error); return 2; }
    if (o.extraLevels != 0 && chapters && setup::BuildChapters(g_dir, g_cancel, [](double, int, int) {}, error, kPart) != setup::Build::Done) { Say(error); return 2; }
    return 0;
}

} // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    int n = 0;
    LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
    std::wstring quiet;
    fs::path music, rosso;
    setup::InstallOptions o;
    bool chapters = false, mine = false, noRosso = false;
    for (int i = 1; i < n; ++i) {
        const std::wstring s = a[i];
        if (s == L"--install" || s == L"--uninstall" || s == L"--status") quiet = s;
        else if ((s == L"--classic-music" || s == L"--custom-music") && i + 1 < n) { quiet = s; music = a[++i]; }
        else if (s == L"--dir" && i + 1 < n) g_dir = a[++i];
        else if (s == L"--preset" && i + 1 < n) { o.preset.clear(); for (const wchar_t* p = a[++i]; *p; ++p) o.preset += char(*p); }
        else if (s == L"--set-aside") o.setAside = true;
        else if (!kBliz && s == L"--start" && i + 1 < n) { const std::wstring w = a[++i]; o.start = w == L"original" ? 0 : w == L"graphics" ? 1 : 2; }
        else if (s == L"--levels" && i + 1 < n) o.extraLevels = std::wstring(a[++i]) != L"steam";
        else if (!kBliz && s == L"--rosso" && i + 1 < n) rosso = a[++i];
        else if (!kBliz && s == L"--no-rosso") noRosso = true;
        else if (s == L"--chapters") chapters = true;
        else if (s == L"--delete-mine") mine = true;
    }
    LocalFree(a);
    o.part = kPart;
    if (!PayloadsOk()) { MessageBoxW(nullptr, L"This file is damaged. Please download it again.", kTitle, MB_ICONERROR); return 3; }
    if (!quiet.empty()) return Quiet(quiet, o, chapters, mine, music, rosso, noRosso);

    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 3;
    INITCOMMONCONTROLSEX ic{ sizeof ic, ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS };
    InitCommonControlsEx(&ic);
    HDC dc = GetDC(nullptr);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    NONCLIENTMETRICSW nm{ sizeof nm };
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0);
    g_font = CreateFontIndirectW(&nm.lfMessageFont);
    nm.lfMessageFont.lfHeight = nm.lfMessageFont.lfHeight * 3 / 2;
    nm.lfMessageFont.lfWeight = FW_SEMIBOLD;
    g_bold = CreateFontIndirectW(&nm.lfMessageFont);

    if (g_dir.empty()) if (const auto found = setup::FindGame(); !found.empty()) g_dir = found.front();
    WNDCLASSW c{};
    c.lpfnWndProc = Proc;
    c.hInstance = inst;
    c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    c.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    c.lpszClassName = L"ScitSetup";
    RegisterClassW(&c);
    RECT r{ 0, 0, D(kW), D(kH) };
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);
    g_wnd = CreateWindowW(L"ScitSetup", kTitle, style, (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2, (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                          r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, nullptr);
    if (!g_wnd) return 3;
    Fill();
    Refresh();
    ShowWindow(g_wnd, show);
    SetFocus(Item(kInstall));
    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
        if (!IsDialogMessageW(g_wnd, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    g_cancel = true;
    if (g_worker.joinable()) g_worker.join();
    CoUninitialize();
    return 0;
}
