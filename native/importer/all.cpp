// Everything the importer makes, in one call: for definitive-import and for the installer.
#include "importer/importer.hpp"
#include "importer/model.hpp"
#include <Windows.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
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

namespace {
constexpr const char* kOldNames[5] = { "rosso", "classic", "rossoMusic", "classicMusic", "again" };
std::wstring* Field(OldGames& g, int i) { std::wstring* const f[5] = { &g.rosso, &g.classic, &g.rossoMusic, &g.classicMusic, &g.again }; return f[i]; }
std::string Narrow8(const std::wstring& w) { const auto u = fs::path(w).u8string(); return { u.begin(), u.end() }; }
std::wstring Wide8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())).wstring(); }
bool SameFile(const fs::path& p, const std::string& data) {
    std::error_code ec;
    if (fs::file_size(p, ec) != data.size() || ec) return false;
    std::ifstream f(p, std::ios::binary);
    return std::equal(data.begin(), data.end(), std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}
} // namespace

OldGames ReadOldGames(const std::wstring& gameFolder) {
    OldGames g;
    std::ifstream f(fs::path(gameFolder) / kOldGamesNote, std::ios::binary);
    for (std::string line; std::getline(f, line);) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        for (int i = 0; i < 5; ++i) {
            std::error_code ec;
            if (line.compare(0, eq, kOldNames[i]) == 0) if (const std::wstring p = Wide8(line.substr(eq + 1)); fs::is_regular_file(p, ec)) *Field(g, i) = p;
        }
    }
    return g;
}
bool NoteOldGames(const std::wstring& gameFolder, const OldGames& g) {
    OldGames all = g;
    std::ofstream f(fs::path(gameFolder) / kOldGamesNote, std::ios::binary | std::ios::trunc);
    for (int i = 0; i < 5; ++i) if (!Field(all, i)->empty()) f << kOldNames[i] << '=' << Narrow8(*Field(all, i)) << "\r\n";
    return bool(f.flush());
}
void MergeOldGames(OldGames& into, const OldGames& more) {
    OldGames m = more;
    for (int i = 0; i < 5; ++i) if (!Field(m, i)->empty()) *Field(into, i) = *Field(m, i);
}

Added AddOldGame(const std::wstring& gameFolder, int which, const std::wstring& chosen, const LogFn& log) {
    const fs::path game = gameFolder, bin = game / "bin_win32";
    std::error_code ec;
    if (chosen.empty()) return Added::NoFolder;
    const OldGames found = FindOldGames(chosen);
    if ((which == 0 ? found.rosso : which == 1 ? found.classic : found.again).empty()) return Added::NotThere;
    OldGames old = ReadOldGames(gameFolder);
    MergeOldGames(old, found);
    // The lists of the game's pieces are written whole: a game added before has to be read again, or its pieces would be gone from them.
    const auto had = [&](const char* title) { return fs::exists(bin / "textures" / "ui" / title, ec); };
    if ((had("rr_title.dds") && old.rosso.empty()) || (had("ct_title.dds") && old.classic.empty()) || (had("ag_title.dds") && old.again.empty())) return Added::NeedsOthers;
    Files files;
    if (!ImportAll(gameFolder, old, -1, files, log, {}, true) || files.empty()) return Added::Failed;
    // First what nothing asks for yet, then the lists, and at the very end the titles, by which the game knows what was added.
    std::vector<const Files::value_type*> order;
    for (const auto& f : files) order.push_back(&f);
    const auto when = [](const std::string& n) { return n.ends_with("_title.dds") ? 2 : n.rfind("settings/", 0) == 0 || n.ends_with("sound_sets.txt") ? 1 : 0; };
    std::stable_sort(order.begin(), order.end(), [&](const auto* a, const auto* b) { return when(a->first) < when(b->first); });
    size_t wrote = 0;
    for (const auto* f : order) {
        const fs::path p = bin / f->first;
        if (SameFile(p, f->second)) continue;   // (the running game may be reading it)
        fs::create_directories(p.parent_path(), ec);
        std::ofstream out(p, std::ios::binary | std::ios::trunc);
        if (!out.write(f->second.data(), std::streamsize(f->second.size())) || !out.flush()) { log("can't write " + Narrow8(p.wstring())); return Added::Failed; }
        ++wrote;
    }
    fs::remove(bin / "levels" / "random_chapter.txt", ec);   // the chapter in the playing slot is put there again
    NoteOldGames(gameFolder, old);
    if (const fs::path list = game / "santa-rosso-manifest.txt"; fs::exists(list, ec)) {   // the installer's: so that uninstalling takes these too
        std::set<std::string> known;
        std::string text;
        { std::ifstream in(list, std::ios::binary); text.assign(std::istreambuf_iterator<char>(in), {}); }
        for (size_t a = 0; a < text.size();) { size_t b = text.find('\n', a); if (b == std::string::npos) b = text.size(); std::string line = text.substr(a, b - a); if (!line.empty() && line.back() == '\r') line.pop_back(); known.insert(line); a = b + 1; }
        std::ofstream add(list, std::ios::binary | std::ios::app);
        if (!text.empty() && text.back() != '\n') add << "\r\n";
        for (const auto& f : files) if (const std::string n = Narrow8((fs::path(L"bin_win32") / Wide8(f.first)).lexically_normal().make_preferred().wstring()); !known.contains(n)) add << n << "\r\n";
    }
    log(std::to_string(files.size()) + " files, " + std::to_string(wrote) + " new or changed");
    return Added::Done;
}

void OnlyLevels(Files& files) {
    const auto starts = [](const std::string& n, const char* s) { return n.rfind(s, 0) == 0; };
    for (auto it = files.begin(); it != files.end();) {
        const std::string& n = it->first;
        const bool hero = starts(n, "assets/rosso") || starts(n, "assets/classicsanta") || starts(n, "assets/rh_") || starts(n, "textures/rosso") || starts(n, "textures/classicsanta");
        const bool own = n == "levels/main_menu.dat" || n == "textures/ui/rr_title.dds" || n == "textures/ui/ct_title.dds" || n == "textures/ui/ag_title.dds" || n == "textures/ui/rr_ui_main_1.dds" || n == "textures/ui/rr_ui_main_3.dds" || n == "textures/ui/rr_ui_main_5.dds" || starts(n, "../scit-sounds/") || starts(n, "../scit-music/classic/");
        it = hero || own || starts(n, "../scit-sounds/classic/") ? files.erase(it) : std::next(it);
    }
    if (const auto it = files.find("settings/elements.txt"); it != files.end()) {   // Rosso beside Santa in the main menu
        const size_t at = it->second.find("Element (499, \"RR_Rosso_Menu\""), end = at == std::string::npos ? at : it->second.find("}", at);
        if (end != std::string::npos) it->second.erase(at, end + 1 - at);
    }
}

bool ImportAll(const std::wstring& hdFolder, const OldGames& old, int onlyLevel, Files& out, const LogFn& log, const std::vector<LookJob>& looks, bool everyLook) {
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
    if (!looks.empty() || everyLook) ok &= ImportLooks(src, out, log, looks, everyLook);
    for (auto& [name, data] : out) if (name.ends_with(".crf") && !TreeOk(data)) { log(name + " is damaged"); ok = false; }
    ok &= ImportExtras(src, old.classicMusic, old.rossoMusic, out, log);
    return ok;
}
}
