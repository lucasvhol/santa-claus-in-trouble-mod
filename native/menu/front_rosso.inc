// Rosso's card on the page of the level sets (Rewrapped), included in front.inc. His levels are made from the player's own copy of Rosso Rabbit
// in Trouble: scit-rosso.exe asks for its folder and makes them, and says in a small file how far it is. The game reads them when it starts.
namespace rosso {
constexpr const char* kIdle = "Do you have Rosso Rabbit in Trouble (2004)? This brings in its 21 levels from your own copy.";
constexpr const char* kWork = "Making his levels ready. You can go on playing meanwhile.";
struct Adding { HANDLE process = nullptr; int percent = -1; double looked = 0; bool ready = false; std::string said; } g_add;

std::wstring Folder() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir.resize(dir.find_last_of(L"\\/") + 1);
    return dir;
}
const char* EndedWith(unsigned code) {   // importer::Added
    return code == 0 ? "They are ready. Press again to close the game, then start it again."
         : code == 2 ? "No folder was chosen. Nothing has changed."
         : code == 3 ? "That game is not in the folder you chose. Choose the folder it is installed in."
                     : "They could not be made ready. The reason is in scit-rosso-import.txt, next to the game.";
}
std::string Says() { return g_add.said.empty() ? kIdle : g_add.said; }
void Press() {
    if (g_add.ready) { PlayMenuSound(0); CloseFront(true); Command(5, 0); return; }   // the main menu's Quit
    if (g_add.process) { PlayMenuSound(4); return; }
    const std::wstring dir = Folder(), exe = dir + L"scit-rosso.exe";
    DeleteFileW((dir + L"scit-rosso-import.txt").c_str());
    std::wstring line = L"\"" + exe + L"\" --add";
    STARTUPINFOW si{ sizeof si };
    PROCESS_INFORMATION pi{};
    PlayMenuSound(0);
    g_add = {};
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dir.c_str(), &si, &pi)) {
        const DWORD e = GetLastError();
        Log("Rosso: scit-rosso.exe could not be started (%s)", std::to_string(e).c_str());
        g_add.said = e == 4551 || e == ERROR_ACCESS_DISABLED_BY_POLICY ? "Windows blocked scit-rosso.exe (Smart App Control or a similar rule)."
                                                                       : "scit-rosso.exe is missing next to the game. The mod's installer puts it there.";
        return;
    }
    CloseHandle(pi.hThread);
    g_add.process = pi.hProcess;
    g_add.said = "A window asks for the folder of that game. If you do not see it, press Alt and Tab.";
    Log("Rosso: asking for the folder of his game");
}
void Watch() {   // every frame
    if (!g_add.process || Now() - g_add.looked < 0.25) return;
    g_add.looked = Now();
    if (std::ifstream f(Folder() + L"scit-rosso-import.txt"); f) if (int n = 0; f >> n) { g_add.percent = std::clamp(n, 0, 100); g_add.said = kWork; }
    DWORD code = STILL_ACTIVE;
    GetExitCodeProcess(g_add.process, &code);
    if (code == STILL_ACTIVE) return;
    CloseHandle(g_add.process);
    g_add = {};
    g_add.ready = code == 0;
    g_add.said = EndedWith(code);
    Log("Rosso: ended with %s", std::to_string(code).c_str());
    if (g_add.ready && g_front != fr::kSets) gameplay::random_chapter::Tell("Rosso's levels are ready: start the game again to play them", 8.0);
}
} // namespace rosso
