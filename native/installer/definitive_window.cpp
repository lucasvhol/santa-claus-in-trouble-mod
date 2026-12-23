// Santa-Rosso-Definitive-Setup.exe: one window to install, update and uninstall the Definitive edition (logic: definitive_core.cpp).
// Without a window, for checks: --install | --uninstall | --status  --dir <the game> [--copy <folder>] [--old <folder>]
// [--delete-mine]; the exit code is 0 when it worked.
#include "installer/definitive_core.hpp"
#include "core/version_text.hpp"
#include "importer/importer.hpp"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <mutex>
#include <thread>

using namespace scit;
namespace fs = std::filesystem;
namespace def = scit::setup::definitive;

namespace {

constexpr wchar_t kTitle[] = L"Double Trouble Deluxe Setup", kLink[] = L"Double Trouble Deluxe.lnk";
enum Id { kDir = 100, kBrowse, kState, kCopy, kCopyDir, kCopyBrowse, kHere, kOld, kOldBrowse, kFound, kShortcut, kInstall, kUninstall, kMusic, kClose, kBar, kNote };
constexpr UINT kMsgProgress = WM_APP + 1, kMsgDone = WM_APP + 2;
constexpr int kW = 580, kH = 500;

HWND g_wnd = nullptr;
HFONT g_font = nullptr, g_bold = nullptr;
int g_dpi = 96;
fs::path g_dir, g_copy, g_old;
def::Look g_game, g_at;          // the game's folder, and the folder that gets the mod
importer::OldGames g_oldGames;
std::atomic<bool> g_cancel{ false };
bool g_busy = false;
std::thread g_worker;
std::mutex g_mutex;
std::wstring g_doing, g_error;
def::Result g_result = def::Result::Done;

int D(int v) { return MulDiv(v, g_dpi, 96); }
HWND Item(int id) { return GetDlgItem(g_wnd, id); }
void Text(int id, const std::wstring& s) {   // only a changed text is drawn again
    wchar_t now[1024] = {};
    GetWindowTextW(Item(id), now, 1024);
    if (s != now) SetWindowTextW(Item(id), s.c_str());
}
std::wstring Wide(const std::string& s) { return { s.begin(), s.end() }; }
bool Copying() { return IsDlgButtonChecked(g_wnd, kCopy) == BST_CHECKED; }
fs::path Target() { return Copying() ? g_copy : g_dir; }

void Payload(def::Job& job) {
    const auto part = [](int id, const void*& data, size_t& size) {
        HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
        data = r ? LockResource(LoadResource(nullptr, r)) : nullptr;
        size = r ? SizeofResource(nullptr, r) : 0;
    };
    part(101, job.dll, job.dllSize);
    part(102, job.import, job.importSize);
    for (const auto& [n, name] : def::Music()) {
        def::Job::Piece p{ name };
        part(110 + n, p.data, p.size);
        if (p.data) job.music.push_back(std::move(p));
    }
}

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
    if (FAILED(TaskDialogIndirect(&c, &hit, nullptr, checked)))
        hit = MessageBoxW(g_wnd, text.c_str(), head, buttons.empty() ? MB_OK : MB_OKCANCEL) == IDOK && !buttons.empty() ? buttons[0].nButtonID : 0;
    return hit;
}

void Refresh() {
    g_game = g_dir.empty() ? def::Look{} : def::Inspect(g_dir);
    const bool blocked = g_game.otherMod;   // another mod is in the game's folder: only a copy will do
    if (blocked && !Copying()) CheckRadioButton(g_wnd, kCopy, kHere, kCopy);
    if (g_game.installed && g_game.copy && Copying()) CheckRadioButton(g_wnd, kCopy, kHere, kHere);   // the copy itself was chosen as the game
    g_at = Copying() ? def::Inspect(g_copy) : g_game;
    std::wstring s;
    if (g_dir.empty()) s = L"The game wasn't found. Choose its folder with Browse.";
    else if (!g_game.game) s = L"The game isn't in this folder.";
    else if (!g_game.knownVersion) s = L"This version of the game isn't supported. The mod is made for the Steam version of July 2023.";
    else if (g_at.installed) {
        s = L"Installed: version " + Wide(core::VersionText(g_at.version)) + L".";
        if (g_at.version != SCIT_ENHANCED_VERSION) s += L" This is version " + Wide(core::VersionText()) + L".";
        s += g_at.rosso ? L" Rosso's levels are there." : L" Rosso's levels aren't there yet.";
    } else if (blocked) s = L"Game found, with another mod in its folder. A separate copy keeps both.";
    else s = L"Game found. The mod isn't installed yet.";
    if (g_at.running) s += L"\nThe game is running: close it first.";
    Text(kState, s);
    const bool ok = g_game.game && g_game.knownVersion && !g_busy;
    Text(kInstall, !g_at.installed ? L"&Install" : g_at.version == SCIT_ENHANCED_VERSION ? L"&Install again" : L"&Update");
    EnableWindow(Item(kInstall), ok);
    EnableWindow(Item(kUninstall), g_at.installed && !g_busy);
    EnableWindow(Item(kMusic), g_at.installed && !g_busy);
    EnableWindow(Item(kHere), ok && !blocked);
    for (int id : { kCopy, kCopyBrowse, kOldBrowse, kBrowse }) EnableWindow(Item(id), !g_busy);
    EnableWindow(Item(kShortcut), !g_busy && Copying());
    const std::wstring size = g_game.game ? L" (about " + std::to_wstring(def::CopyBytes(g_dir) >> 20) + L" MB)" : L"";
    Text(kCopy, L"In a &separate copy of the game" + size + L". The Steam game stays as it is.");
    std::wstring f;
    if (g_old.empty()) f = g_at.rosso || g_at.classic ? L"Already converted. Choose the folder only to do it again." : L"Everything works without them. They can also be added later, in the game: Extras, Add Your Old Games.";
    else f = std::wstring(L"Rosso Rabbit in Trouble: ") + (g_oldGames.rosso.empty() ? L"not found" : L"found") + L".   Santa Claus in Trouble (2002): " + (g_oldGames.classic.empty() ? L"not found" : L"found") + L".   Again (2005): " + (g_oldGames.again.empty() ? L"not found" : L"found") + L".";
    Text(kFound, f);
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

void Browse(int id) {
    if (id == kBrowse) {
        if (const fs::path p = PickFolder(L"The folder with SantaClausInTrouble.exe"); !p.empty()) { g_dir = p; Text(kDir, p.wstring()); }
    } else if (id == kCopyBrowse) {
        fs::path p = PickFolder(L"Where to put the copy of the game");
        std::error_code ec;
        if (p.empty()) return;
        if (!def::Inspect(p).installed && !fs::is_empty(p, ec)) p /= L"Double Trouble Deluxe";   // a folder of its own in the one chosen
        g_copy = p;
        Text(kCopyDir, p.wstring());
        CheckRadioButton(g_wnd, kCopy, kHere, kCopy);
    } else {
        const fs::path p = PickFolder(L"The folder with the old games");
        if (p.empty()) return;
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32514) /* IDC_WAIT */));
        g_oldGames = importer::FindOldGames(p.wstring());
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */));
        if (g_oldGames.rosso.empty() && g_oldGames.classic.empty() && g_oldGames.again.empty()) {
            Ask(L"The old games aren't in this folder", L"Setup looks for bb.xpk (Rosso Rabbit in Trouble) and xmas.xpk (Santa Claus in Trouble of 2002), or for the .xpk file of Santa Claus in Trouble... Again, also in the folders inside it. "
                                                       L"Install the old games first, then choose the folder they are in.", TD_INFORMATION_ICON);
            return;
        }
        g_old = p;
        Text(kOld, p.wstring());
    }
    Text(kNote, L"");
    Refresh();
}

// ---- the shortcut on the desktop, for a copy ----
fs::path LinkPath() {
    PWSTR p = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &p))) out = fs::path(p) / kLink;
    CoTaskMemFree(p);
    return out;
}
void MakeLink(const fs::path& dir) {
    IShellLinkW* l = nullptr;
    IPersistFile* f = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return;
    l->SetPath((dir / L"SantaClausInTrouble.exe").c_str());
    l->SetWorkingDirectory(dir.c_str());
    l->SetDescription(L"Santa Claus in Trouble and Rosso Rabbit in Trouble (Steam must be running)");
    if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) { f->Save(LinkPath().c_str(), TRUE); f->Release(); }
    l->Release();
}
void DropLink(const fs::path& dir) {   // only the one that leads to this copy
    IShellLinkW* l = nullptr;
    IPersistFile* f = nullptr;
    wchar_t to[MAX_PATH] = {};
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&l)))) return;
    if (SUCCEEDED(l->QueryInterface(IID_PPV_ARGS(&f)))) {
        if (SUCCEEDED(f->Load(LinkPath().c_str(), STGM_READ))) l->GetPath(to, MAX_PATH, nullptr, 0);
        f->Release();
    }
    l->Release();
    if (*to && _wcsicmp(to, (dir / L"SantaClausInTrouble.exe").c_str()) == 0) DeleteFileW(LinkPath().c_str());
}

// True if the folder can be changed. Otherwise offers to start again with administrator rights.
bool Writable() {
    if (!g_at.game || g_at.writable) return true;
    if (Ask(L"Windows protects this folder", L"Changing it needs administrator rights. Start this setup again with them?", TD_SHIELD_ICON, { { 100, L"Start again" } }) != 100) return false;
    wchar_t me[1024] = {};
    GetModuleFileNameW(nullptr, me, 1024);
    const std::wstring args = L"--dir \"" + g_dir.wstring() + L"\"";
    if (reinterpret_cast<INT_PTR>(ShellExecuteW(g_wnd, L"runas", me, args.c_str(), nullptr, SW_SHOWNORMAL)) > 32) DestroyWindow(g_wnd);
    return false;
}
bool GameClosed() {
    while (g_at.running) {
        if (Ask(L"The game is running", L"Close it, then continue.", TD_WARNING_ICON, { { 100, L"Continue" } }) != 100) return false;
        Refresh();
    }
    return true;
}

void DoInstall() {
    Refresh();
    if (!IsWindowEnabled(Item(kInstall)) || !GameClosed() || !Writable()) return;
    def::Job job;
    job.game = g_dir;
    if (Copying()) job.copy = g_copy;
    job.old = g_old;
    Payload(job);
    g_busy = true;
    g_cancel = false;
    g_error.clear();
    Refresh();
    if (g_worker.joinable()) g_worker.join();
    g_worker = std::thread([job, wnd = g_wnd] {
        std::wstring error;
        const def::Result r = def::Install(job, g_cancel, [wnd](double f, const std::wstring& s) {
            { std::lock_guard lock(g_mutex); g_doing = s; }
            PostMessageW(wnd, kMsgProgress, WPARAM(f * 1000), 0);
        }, error);
        { std::lock_guard lock(g_mutex); g_error = error; g_result = r; }
        PostMessageW(wnd, kMsgDone, 0, 0);
    });
}

void Finished() {
    if (g_worker.joinable()) g_worker.join();
    g_busy = false;
    EnableWindow(Item(kClose), TRUE);
    const bool fresh = !g_at.installed;
    Refresh();
    if (g_result == def::Result::Cancelled) { Text(kNote, fresh ? L"Stopped. Nothing was installed." : L"Stopped. Run it again to finish the update."); return; }
    if (g_result == def::Result::Failed) { Text(kNote, L""); Ask(L"The mod wasn't installed", g_error, TD_ERROR_ICON); return; }
    Text(kNote, L"The mod is installed.");
    const bool link = Copying() && IsDlgButtonChecked(g_wnd, kShortcut);
    if (link) MakeLink(g_copy);
    std::wstring t = !Copying() ? L"Start the game from Steam as usual." : link ? L"Start it with the new shortcut on your desktop, with Steam running." : L"Start SantaClausInTrouble.exe in the copy, with Steam running:\n" + g_copy.wstring();
    if (!g_at.rosso) t += L"\n\nRosso's levels aren't there yet: in the game, Extras and then Add Your Old Games brings them in from your own copy.";
    Ask(L"The mod is installed", t, TD_INFORMATION_ICON);
}

void DoUninstall() {
    Refresh();
    if (!IsWindowEnabled(Item(kUninstall)) || !GameClosed() || !Writable()) return;
    BOOL mine = FALSE;
    const fs::path at = Target();
    const std::wstring what = g_at.copy ? L"This removes the separate copy of the game with everything setup put there:\n" + at.wstring() + L"\n\nThe Steam game isn't touched."
                                        : L"This removes the mod and the converted levels. The game is as before then, and its own saved game stays.";
    if (Ask(L"Remove Double Trouble Deluxe?", what, TD_WARNING_ICON, { { 100, L"Uninstall" } }, L"Also delete my settings, best times and saved game of this mod", &mine) != 100) return;
    std::wstring error;
    const bool ok = def::Uninstall(at, mine != FALSE, error);
    if (ok) DropLink(at);
    Refresh();
    Text(kNote, ok ? L"The mod is removed." : L"");
    if (ok) Ask(L"The mod is removed", mine ? L"Nothing of it is left, except files you put there yourself." : L"Your settings, best times and saved game are still in its folder.", TD_INFORMATION_ICON);
    else Ask(L"Not everything could be removed", error + L"\n\nClose other programs and try again.", TD_ERROR_ICON);
}

// The player's own songs: copied to scit-music\custom of the game with the mod.
void DoMusic() {
    Refresh();
    if (!IsWindowEnabled(Item(kMusic)) || !Writable()) return;
    const fs::path from = PickFolder(L"The folder with your music files");
    if (from.empty()) return;
    const setup::MusicFound m = setup::FindMusic(from);
    if (m.files.empty()) { Ask(L"No music here", L"This folder has no mp3, ogg, wav, flac or mid files. Folders inside it aren't searched.", TD_INFORMATION_ICON); return; }
    const auto files = [](int n) { return std::to_wstring(n) + (n == 1 ? L" file" : L" files"); };
    if (Ask(L"Add this music?", L"Found " + files(int(m.files.size())) + L" (" + std::to_wstring((m.bytes >> 20) + 1) + L" MB). They are copied into the game's folder.", TD_INFORMATION_ICON, { { 100, L"Add" } }) != 100) return;
    setup::MusicAdded r;
    std::wstring error;
    if (!setup::AddMusic(Target(), m, false, r, error)) { Ask(L"Not everything was copied", error + L"\n\n" + files(r.added) + L" added before that.", TD_ERROR_ICON); return; }
    std::wstring t = files(r.added) + L" added.";
    if (r.there) t += L" " + files(r.there) + (r.there == 1 ? L" with the same name was" : L" with the same names were") + L" there already and stayed as before.";
    Ask(L"Your music is ready", t + L"\n\nIn the game: Settings > Sound > Soundtrack > My Music.", TD_INFORMATION_ICON);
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

void Fill() {
    Make(L"STATIC", (L"Double Trouble Deluxe " + Wide(core::VersionText())).c_str(), SS_NOPREFIX, 0, 20, 14, 540, 28, g_bold);
    Make(L"STATIC", L"An unofficial mod for Santa Claus in Trouble (HD), with the levels of Rosso Rabbit in Trouble", SS_NOPREFIX, 0, 20, 44, 540, 20);
    Make(L"STATIC", L"Santa Claus in Trouble (HD), from Steam", 0, 0, 20, 74, 540, 18);
    Make(L"EDIT", g_dir.c_str(), ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, kDir, 20, 94, 440, 25);
    Make(L"BUTTON", L"B&rowse...", WS_TABSTOP, kBrowse, 468, 93, 92, 27);
    Make(L"STATIC", L"", SS_NOPREFIX, kState, 20, 126, 540, 36);
    Make(L"BUTTON", L"Where to install", BS_GROUPBOX, 0, 20, 166, 540, 112);
    Make(L"BUTTON", L"", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, kCopy, 34, 188, 512, 20);
    Make(L"EDIT", g_copy.c_str(), ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, kCopyDir, 52, 211, 396, 25);
    Make(L"BUTTON", L"C&hange...", WS_TABSTOP, kCopyBrowse, 456, 210, 92, 27);
    Make(L"BUTTON", L"In the &game's own folder", BS_AUTORADIOBUTTON, kHere, 34, 246, 512, 20);
    Make(L"BUTTON", L"The old games, for Rosso's levels and the old heroes and music", BS_GROUPBOX | WS_GROUP, 0, 20, 288, 540, 82);
    Make(L"EDIT", g_old.empty() ? L"Not chosen" : g_old.c_str(), ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, kOld, 34, 310, 414, 25);
    Make(L"BUTTON", L"Ch&oose...", WS_TABSTOP, kOldBrowse, 456, 309, 92, 27);
    Make(L"STATIC", L"", SS_NOPREFIX, kFound, 34, 343, 512, 20);
    Make(L"BUTTON", L"Put a shortcut to the copy on the &desktop", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, kShortcut, 20, 380, 540, 20);
    Make(PROGRESS_CLASSW, L"", 0, kBar, 20, 408, 540, 12);
    SendMessageW(Item(kBar), PBM_SETRANGE32, 0, 1000);
    Make(L"STATIC", L"", SS_NOPREFIX, kNote, 20, 424, 540, 20);
    Make(L"BUTTON", L"&Uninstall...", WS_GROUP | WS_TABSTOP, kUninstall, 20, 452, 110, 30);
    Make(L"BUTTON", L"Add my &music...", WS_TABSTOP, kMusic, 138, 452, 130, 30);
    Make(L"BUTTON", L"&Install", BS_DEFPUSHBUTTON | WS_TABSTOP, kInstall, 332, 452, 110, 30);
    Make(L"BUTTON", L"Close", WS_TABSTOP, kClose, 450, 452, 110, 30);
    const def::Look here = g_dir.empty() ? def::Look{} : def::Inspect(g_dir);
    CheckRadioButton(g_wnd, kCopy, kHere, here.installed ? kHere : kCopy);
    CheckDlgButton(g_wnd, kShortcut, BST_CHECKED);
}

LRESULT CALLBACK Proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case kBrowse: case kCopyBrowse: case kOldBrowse: Browse(LOWORD(wp)); break;
        case kCopy: case kHere: Refresh(); break;
        case kInstall: DoInstall(); break;
        case kUninstall: DoUninstall(); break;
        case kMusic: DoMusic(); break;
        case kClose: case IDCANCEL: Cancel(); break;
        }
        return 0;
    case WM_ACTIVATE:   // back from the game or Explorer
        if (LOWORD(wp) != WA_INACTIVE && Item(kClose) && !g_busy) Refresh();
        return DefWindowProcW(w, m, wp, lp);
    case kMsgProgress:
        SendMessageW(Item(kBar), PBM_SETPOS, wp, 0);
        if (!g_cancel) { std::wstring s; { std::lock_guard lock(g_mutex); s = g_doing; } Text(kNote, s); }
        return 0;
    case kMsgDone: Finished(); return 0;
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

int Quiet(const std::wstring& what, bool mine) {
    std::wstring error;
    if (what == L"--status") {
        for (const fs::path& p : setup::FindGame()) Say(L"found: " + p.wstring());
        const def::Look l = def::Inspect(g_dir);
        Say(L"game=" + std::to_wstring(l.game) + L" known=" + std::to_wstring(l.knownVersion) + L" installed=" + std::to_wstring(l.installed) + L" version=" + Wide(l.version) + L" copy=" + std::to_wstring(l.copy) +
            L" other=" + std::to_wstring(l.otherMod) + L" rosso=" + std::to_wstring(l.rosso) + L" classic=" + std::to_wstring(l.classic) + L" settings=" + std::to_wstring(l.settings) +
            L" running=" + std::to_wstring(l.running) + L" writable=" + std::to_wstring(l.writable));
        return l.game ? 0 : 1;
    }
    if (what == L"--uninstall") {
        if (def::Uninstall(g_dir, mine, error)) return 0;
        Say(error);
        return 1;
    }
    def::Job job;
    job.game = g_dir;
    job.copy = g_copy;
    job.old = g_old;
    Payload(job);
    std::wstring last;
    if (def::Install(job, g_cancel, [&](double f, const std::wstring& s) { if (s != last) Say(std::to_wstring(int(f * 100)) + L"% " + s); last = s; }, error) == def::Result::Done) return 0;
    Say(error);
    return 1;
}

} // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    int n = 0;
    LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
    std::wstring quiet;
    bool mine = false;
    for (int i = 1; i < n; ++i) {
        const std::wstring s = a[i];
        if (s == L"--install" || s == L"--uninstall" || s == L"--status") quiet = s;
        else if (s == L"--dir" && i + 1 < n) g_dir = a[++i];
        else if (s == L"--copy" && i + 1 < n) g_copy = a[++i];
        else if (s == L"--old" && i + 1 < n) g_old = a[++i];
        else if (s == L"--delete-mine") mine = true;
    }
    LocalFree(a);
    def::Job whole;
    Payload(whole);
    if (!whole.dll || !whole.dllSize) { MessageBoxW(nullptr, L"This file is damaged. Please download it again.", kTitle, MB_ICONERROR); return 3; }
    if (!quiet.empty()) return Quiet(quiet, mine);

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
    if (g_copy.empty()) {
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Profile, 0, nullptr, &p))) {
            g_copy = fs::path(p) / L"Games" / L"Santa and Rosso Definitive";   // a copy made before 0.2 is brought up to date where it is
            if (!def::Inspect(g_copy).installed) g_copy = fs::path(p) / L"Games" / L"Double Trouble Deluxe";
        }
        CoTaskMemFree(p);
    }
    if (!g_old.empty()) g_oldGames = importer::FindOldGames(g_old.wstring());
    WNDCLASSW c{};
    c.lpfnWndProc = Proc;
    c.hInstance = inst;
    c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    c.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    c.lpszClassName = L"DefinitiveSetup";
    RegisterClassW(&c);
    RECT r{ 0, 0, D(kW), D(kH) };
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);
    g_wnd = CreateWindowW(L"DefinitiveSetup", kTitle, style, (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2, (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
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
