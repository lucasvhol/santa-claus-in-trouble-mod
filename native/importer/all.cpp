// Everything the importer makes, in one call: for definitive-import and for the installer.
#include "importer/importer.hpp"
#include <filesystem>
namespace scit::importer {
namespace fs = std::filesystem;

OldGames FindOldGames(const std::wstring& folder) {
    OldGames g;
    std::error_code ec;
    if (folder.empty() || !fs::is_directory(folder, ec)) return g;
    int seen = 0;
    for (auto it = fs::recursive_directory_iterator(folder, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (++seen > 60000) break;   // a whole drive was chosen: enough
        std::wstring n = it->path().filename().wstring();
        for (wchar_t& c : n) c = wchar_t(towlower(c));
        std::wstring* to = n == L"bb.xpk" ? &g.rosso : n == L"xmas.xpk" ? &g.classic : n == L"m3.wav" ? &g.rossoMusic : n == L"m02b.wav" ? &g.classicMusic : nullptr;
        if (to && to->empty()) *to = it->path().wstring();
        if (!to && g.again.empty() && n.size() > 4 && n.compare(n.size() - 4, 4, L".xpk") == 0) {   // the second game, by what is in it
            Xpk x;
            std::string err, text;
            if (x.Open(it->path().wstring(), err) && x.Read("data/materials.txt", text)) g.again = it->path().wstring();
        }
    }
    return g;
}

void OnlyLevels(Files& files) {
    const auto starts = [](const std::string& n, const char* s) { return n.rfind(s, 0) == 0; };
    for (auto it = files.begin(); it != files.end();) {
        const std::string& n = it->first;
        const bool hero = starts(n, "assets/rosso") || starts(n, "assets/classicsanta") || starts(n, "textures/rosso") || starts(n, "textures/classicsanta");
        const bool own = n == "levels/main_menu.dat" || n == "textures/ui/rr_title.dds" || n == "textures/ui/ct_title.dds" || n == "textures/ui/ag_title.dds" || n == "textures/ui/rr_ui_main_1.dds" || n == "textures/ui/rr_ui_main_3.dds" || n == "textures/ui/rr_ui_main_5.dds" || starts(n, "../scit-sounds/") || starts(n, "../scit-music/classic/");
        it = hero || own ? files.erase(it) : std::next(it);
    }
    if (const auto it = files.find("settings/elements.txt"); it != files.end()) {   // Rosso beside Santa in the main menu
        const size_t at = it->second.find("Element (499, \"RR_Rosso_Menu\""), end = at == std::string::npos ? at : it->second.find("}", at);
        if (end != std::string::npos) it->second.erase(at, end + 1 - at);
    }
}

bool ImportAll(const std::wstring& hdFolder, const OldGames& old, int onlyLevel, Files& out, const LogFn& log, const std::vector<LookJob>& looks) {
    std::string err;
    random::GameData hd;
    if (!hd.Open(hdFolder, err)) { log("HD game: " + err); return false; }
    Xpk classic, rosso, again;
    const bool haveC = !old.classic.empty() && classic.Open(old.classic, err), haveR = !old.rosso.empty() && rosso.Open(old.rosso, err), haveA = !old.again.empty() && again.Open(old.again, err);
    log(std::string("Santa Claus in Trouble (2002): ") + (haveC ? "found" : "not found"));
    log(std::string("Rosso Rabbit in Trouble (2004): ") + (haveR ? "found" : "not found"));
    const Sources src{ &hd, haveC ? &classic : nullptr, haveR ? &rosso : nullptr, haveA ? &again : nullptr, onlyLevel };
    bool ok = ImportHeroes(src, out, log);
    if (haveR) ok &= ImportRosso(src, out, log);
    if (!looks.empty()) ok &= ImportLooks(src, out, log, looks);
    ok &= ImportExtras(src, old.classicMusic, old.rossoMusic, out, log);
    return ok;
}
}
