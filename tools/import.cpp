// definitive-import: reads the older games from the player's own folders and writes what the HD game needs of them.
//
//   definitive-import <HD game folder> <folder with the old games> [out folder = the game's bin_win32] [only this level of Rosso's]
//
// The same program for the platform mod and Blizzard is scit-rosso.exe: Rosso's levels, creatures, sounds and music only. Started
// without anything after its name it works for the game folder it is in and asks where Rosso Rabbit in Trouble is.
#include "importer/importer.hpp"
#include <Windows.h>
#include <shobjidl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <vector>
namespace fs = std::filesystem;
using namespace scit::importer;

#ifdef SCIT_DEFINITIVE_BUILD
constexpr bool kLevelsOnly = false;
#else
constexpr bool kLevelsOnly = true;
#endif

fs::path AskFolder(const wchar_t* title = L"Where is Rosso Rabbit in Trouble? Choose its folder") {
    fs::path chosen;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return chosen;
    IFileOpenDialog* d = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(FileOpenDialog), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) {
        DWORD o = 0;
        d->GetOptions(&o);
        d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        d->SetTitle(title);
        IShellItem* item = nullptr;
        if (SUCCEEDED(d->Show(nullptr)) && SUCCEEDED(d->GetResult(&item))) {
            PWSTR p = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p))) { chosen = p; CoTaskMemFree(p); }
            item->Release();
        }
        d->Release();
    }
    CoUninitialize();
    return chosen;
}

int Run(const fs::path& game, const fs::path& old, const fs::path& out, int only, const std::vector<LookJob>& looks = {}, const LogFn& log = [](const std::string& s) { std::cout << s << std::endl; }) {
    std::error_code ec;
    Files files;
    const bool ok = ImportAll(game.wstring(), FindOldGames(old.wstring()), only, files, log, looks, !kLevelsOnly && looks.empty() && only < 0);
    if (kLevelsOnly && !files.empty()) {
        if (!files.count("settings/elements.txt")) { log("Rosso Rabbit in Trouble is not in that folder (its file is bb.xpk)"); return 1; }
        OnlyLevels(files);
        // Somebody else's lists of the game's pieces stay beside the new ones.
        if (!fs::exists(out / kImportList, ec))
            for (const char* n : { "settings/elements.txt", "settings/physics.txt", "audio/sound_sets.txt" })
                if (files.count(n) && fs::exists(out / n, ec)) fs::copy_file(out / n, (out / n).wstring() + L".before-rosso", fs::copy_options::skip_existing, ec);
        std::string list;
        for (auto& [name, data] : files) list += name + "\n";
        files[kImportList] = list;
    }
    if (files.empty()) return 1;
    // First the list of what is written, so that it can be taken out again whatever happens; then what nothing asks for yet, the lists of the
    // game's pieces, and at the very end the notes by which the game knows that the levels are there.
    std::vector<Files::value_type*> order;
    for (auto& f : files) order.push_back(&f);
    const auto when = [](const std::string& n) { return n == kImportList ? 0 : n.ends_with("chapter.txt") ? 3 : n.rfind("settings/", 0) == 0 || n.ends_with("sound_sets.txt") ? 2 : 1; };
    std::stable_sort(order.begin(), order.end(), [&](const auto* a, const auto* b) { return when(a->first) < when(b->first); });
    size_t bytes = 0;
    for (const auto* one : order) {
        const auto& [name, data] = *one;
        const fs::path p = out / name;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream f(p, std::ios::binary | std::ios::trunc);
        if (!f.write(data.data(), std::streamsize(data.size()))) { log("can't write " + p.string()); return 1; }
        bytes += data.size();
    }
    // The chapter in the playing slot is a copy of an older import: without its note it is put there again.
    fs::remove(out / "levels" / "random_chapter.txt", ec);
    log(std::to_string(files.size()) + " files, " + std::to_string(bytes / 1024) + " KB");
    return ok ? 0 : 1;
}

// Started by the game itself (its Add Your Old Games): asks for the folder, and says in santa-rosso-import.txt how far it is (the first line, in
// percent; before a folder is chosen there is no such file). How it ended is the exit code.
int Add(int which, fs::path chosen) {
    wchar_t me[MAX_PATH]{};
    GetModuleFileNameW(nullptr, me, MAX_PATH);
    const fs::path game = fs::path(me).parent_path(), note = game / L"santa-rosso-import.txt";
    if (which < 0 || which > 2 || !fs::exists(game / L"SantaClausInTrouble.exe")) return 1;
    static const wchar_t* const kAsk[3] = { L"Where is Rosso Rabbit in Trouble (2004)? Choose its folder", L"Where is Santa Claus in Trouble (2002)? Choose its folder",
                                            L"Where is Santa Claus in Trouble... Again (2005)? Choose its folder" };
    if (chosen.empty()) chosen = AskFolder(kAsk[which]);
    if (chosen.empty()) return int(Added::NoFolder);
    std::string said;
    double done = 0;
    const auto tell = [&] { std::ofstream(note, std::ios::binary | std::ios::trunc) << int(done * 100) << "\r\n" << said; };
    tell();
    const Added r = AddOldGame(game.wstring(), which, chosen.wstring(), [&](const std::string& s) { said += s + "\r\n"; done += (0.97 - done) * 0.04; tell(); });
    said += "ended with " + std::to_string(int(r)) + "\r\n";
    if (r == Added::Done) done = 1;
    tell();
    return int(r);
}

// The same for scit-rosso.exe: Rosso's levels only, started from his card in the game. Its note is scit-rosso-import.txt.
int AddRosso(fs::path chosen) {
    wchar_t me[MAX_PATH]{};
    GetModuleFileNameW(nullptr, me, MAX_PATH);
    const fs::path game = fs::path(me).parent_path(), note = game / L"scit-rosso-import.txt";
    if (!fs::exists(game / L"SantaClausInTrouble.exe")) return int(Added::Failed);
    if (chosen.empty()) chosen = AskFolder(L"Where is Rosso Rabbit in Trouble (2004)? Choose its folder");
    if (chosen.empty()) return int(Added::NoFolder);
    if (FindOldGames(chosen.wstring()).rosso.empty()) return int(Added::NotThere);
    std::string said;
    double done = 0;
    const auto tell = [&] { std::ofstream(note, std::ios::binary | std::ios::trunc) << int(done * 100) << "\r\n" << said; };
    tell();
    const int r = Run(game, chosen, game / "bin_win32", -1, {}, [&](const std::string& s) { said += s + "\r\n"; done += (0.97 - done) * 0.04; tell(); });
    said += "ended with " + std::to_string(r) + "\r\n";
    if (!r) done = 1;
    tell();
    return r ? int(Added::Failed) : int(Added::Done);
}

int wmain(int argc, wchar_t** argv) {
    if (kLevelsOnly && (argc == 2 || argc == 3) && !wcscmp(argv[1], L"--add")) return AddRosso(argc > 2 ? argv[2] : L"");   // (with the folder: without asking)
    if (!kLevelsOnly && (argc == 3 || argc == 4) && !wcscmp(argv[1], L"--add")) return Add(_wtoi(argv[2]), argc > 3 ? argv[3] : L"");   // (with the folder: without asking)
    if (kLevelsOnly && argc == 1) {
        wchar_t me[MAX_PATH]{};
        GetModuleFileNameW(nullptr, me, MAX_PATH);
        const fs::path game = fs::path(me).parent_path();
        std::cout << "Rosso's levels for Santa Claus in Trouble HD\n\n";
        int r = 1;
        if (!fs::exists(game / L"SantaClausInTrouble.exe")) std::cout << "This program belongs in the folder of Santa Claus in Trouble HD.\n";
        else if (const fs::path old = AskFolder(); old.empty()) std::cout << "No folder was chosen: nothing was changed.\n";
        else if (!(r = Run(game, old, game / "bin_win32", -1))) std::cout << "\nDone. Rosso Rabbit is among the levels the next time the game starts.\n";
        std::cout << "\nPress Enter to close this window.";
        std::cin.get();
        return r;
    }
    if (argc < 3) { std::cerr << "usage: " << (kLevelsOnly ? "scit-rosso" : "definitive-import") << " <HD game folder> <old games folder> [out folder]\n"; return 2; }
    if (argc > 6 && !wcscmp(argv[5], L"looks")) {   // for trying things out: "o201" a Santa level with the old pieces, "c101" the same with those of 2002, "r71/601" one of Rosso's in HD
        std::vector<LookJob> jobs;
        for (int i = 6; i < argc; ++i) {
            const std::string a = fs::path(argv[i]).string(), n = a.substr(1);
            if (a[0] == 'r') jobs.push_back({ true, false, "hard/" + n.substr(0, n.find('/')) + "/levels/" + n.substr(n.find('/') + 1), "hard/92/levels/" + n.substr(n.find('/') + 1) });
            else jobs.push_back({ false, a[0] == 'c', "levels/" + n, "hard/91/levels/" + n });
        }
        return Run(argv[1], argv[2], argv[3], _wtoi(argv[4]), jobs);
    }
    return Run(argv[1], argv[2], argc > 3 ? fs::path(argv[3]) : fs::path(argv[1]) / "bin_win32", argc > 4 ? _wtoi(argv[4]) : -1);
}
