// See definitive_core.hpp.
#include "installer/definitive_core.hpp"
#include "audio/carol_places.hpp"
#include "core/version_detect.hpp"
#include "importer/importer.hpp"

#include <windows.h>

#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>

namespace scit::setup::definitive {
namespace {

constexpr wchar_t kExe[] = L"SantaClausInTrouble.exe", kProxy[] = L"d3d9.dll", kManifest[] = L"santa-rosso-manifest.txt", kNew[] = L".santa-rosso-new", kImport[] = L"definitive-import.exe";
// The game's own files, for a copy of it. Everything else in its folder is somebody else's, or made while playing.
const wchar_t* const kGame[] = { kExe, L"config.txt", L"data_assets_win32.pak", L"data_audio_win32.pak", L"data_textures_win32.pak", L"data_win32.pak",
                                 L"fmod.dll", L"fmodstudio.dll", L"PhysX_32.dll", L"PhysXCommon_32.dll", L"PhysXCooking_32.dll", L"PhysXDevice.dll", L"PhysXFoundation_32.dll",
                                 L"shaderMagic.dll", L"steam_api.dll" };

bool Exists(const fs::path& p) { std::error_code ec; return fs::exists(p, ec); }
std::wstring Why(DWORD e) {
    return e == ERROR_ACCESS_DENIED ? L"Windows doesn't allow changes there" : e == ERROR_SHARING_VIOLATION ? L"another program is using it"
         : e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL ? L"the disk is full" : L"error " + std::to_wstring(e);
}
std::string Utf8(const std::wstring& w) {
    std::string s(size_t(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr);
    return s;
}
std::wstring Wide(const std::string& s) {
    std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()));
    return w;
}
bool Ours(const fs::path& dll) {   // by what Windows shows as its product, so that the mod it grew from isn't taken for it
    std::ifstream in(dll, std::ios::binary);
    const std::string all{ std::istreambuf_iterator<char>(in), {} };
    for (const std::wstring name : { L"Double Trouble Deluxe", L"Santa & Rosso Definitive" })   // (its name before 0.2)
        if (all.find(std::string(reinterpret_cast<const char*>(name.data()), name.size() * 2)) != std::string::npos) return true;
    return false;
}
bool Write(const fs::path& p, const void* data, size_t size, std::wstring& error) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD wrote = 0;
    const bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, data, DWORD(size), &wrote, nullptr) && wrote == size;
    const DWORD e = GetLastError();
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (!ok) error = L"Couldn't write " + p.filename().wstring() + L": " + Why(e) + L".";
    return ok;
}

// The list: "Double Trouble Deluxe <version>" (before 0.2 "Santa & Rosso Definitive"), "copy" or "in place", then a file a line, from the game's folder on.
struct List { bool there = false, copy = false; std::set<std::wstring> files; };
bool Safe(const std::wstring& f) {   // only below the folder, whatever the list says
    const fs::path p = f;
    return !f.empty() && p.is_relative() && !p.has_root_name() && std::none_of(p.begin(), p.end(), [](const fs::path& part) { return part == L".."; });
}
List ReadList(const fs::path& dir) {
    List l;
    std::ifstream in(dir / kManifest, std::ios::binary);
    std::string line;
    for (int n = 0; std::getline(in, line); ++n) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (n == 0) l.there = line.rfind("Double Trouble Deluxe", 0) == 0 || line.rfind("Santa & Rosso Definitive", 0) == 0;
        else if (n == 1) l.copy = line == "copy";
        else if (l.there) if (const std::wstring f = Wide(line); Safe(f)) l.files.insert(f);
    }
    if (!l.there) l = List{};
    return l;
}
bool WriteList(const fs::path& dir, const List& l, std::wstring& error) {
    std::string s = std::string("Double Trouble Deluxe ") + SCIT_ENHANCED_VERSION + "\r\n" + (l.copy ? "copy" : "in place") + "\r\n";
    for (const std::wstring& f : l.files) s += Utf8(f) + "\r\n";
    return Write(dir / kManifest, s.data(), s.size(), error);
}

// Removes these files and the folders that are empty then. The first that can't be removed is told.
bool Remove(const fs::path& dir, const std::set<std::wstring>& files, std::wstring& error) {
    bool ok = true;
    std::set<fs::path> folders;
    for (const std::wstring& f : files) {
        const fs::path p = dir / f;
        if (!DeleteFileW(p.c_str())) {
            const DWORD e = GetLastError();
            if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND && ok) { ok = false; error = L"Couldn't remove " + p.filename().wstring() + L": " + Why(e) + L"."; }
        }
        for (fs::path up = fs::path(f).parent_path(); !up.empty(); up = up.parent_path()) folders.insert(up);
    }
    for (auto it = folders.rbegin(); it != folders.rend(); ++it) RemoveDirectoryW((dir / *it).c_str());   // the deepest first; only an empty one goes
    return ok;
}
// What the mod makes while it runs.
std::set<std::wstring> Made(const fs::path& dir, bool mine) {
    std::set<std::wstring> out;
    std::error_code ec;
    const auto low = [](std::wstring s) { for (wchar_t& c : s) c = wchar_t(towlower(c)); return s; };
    const auto tree = [&](const wchar_t* folder) {
        for (fs::recursive_directory_iterator it(dir / folder, ec), end; !ec && it != end; it.increment(ec))
            if (std::error_code e2; it->is_regular_file(e2)) out.insert(fs::relative(it->path(), dir, e2).wstring());
        ec.clear();
    };
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::wstring n = it->path().filename().wstring(), l = low(n);
        const auto starts = [&](const wchar_t* s) { return l.rfind(s, 0) == 0; };
        const auto ends = [&](const wchar_t* s) { const std::wstring e = s; return l.size() >= e.size() && l.compare(l.size() - e.size(), e.size(), e) == 0; };
        if (std::error_code e2; !it->is_regular_file(e2)) continue;
        const bool saved = ends(L".bin.rosso") || ends(L".bin.rosso2") || (starts(L"santa-rosso") && l.find(L".toml") != l.npos && l != L"santa-rosso.check.toml") || l == L"santa-rosso-records.ini";
        if (saved ? mine : (starts(L"santa-rosso") && l != kManifest) || starts(L"scit-shaders.bin") || ends(L".bin.check") || ends(kNew)) out.insert(n);
    }
    ec.clear();
    tree(L"santa-rosso-pictures");   // (of the versions before the painted banners)
    if (mine) tree(L"scit-shots");
    for (const wchar_t* n : { L"bin_win32\\ui\\interface.cui", L"bin_win32\\ui\\main.ctx", L"bin_win32\\levels\\random_chapter.txt" }) if (Exists(dir / n)) out.insert(n);
    for (const wchar_t* folder : { L"bin_win32\\levels", L"bin_win32\\textures" }) {   // Rosso's chapter in the playing slot: 601-604
        for (fs::directory_iterator it(dir / folder, ec), end; !ec && it != end; it.increment(ec)) {
            const std::wstring n = low(it->path().filename().wstring());
            for (wchar_t k = L'1'; k <= L'4'; ++k)
                if (n.rfind(std::wstring(L"60") + k + L".", 0) == 0 || n.rfind(std::wstring(L"lmaps_60") + k, 0) == 0) out.insert(std::wstring(folder) + L"\\" + it->path().filename().wstring());
        }
        ec.clear();
    }
    return out;
}

struct Stopped {};
DWORD CALLBACK CopyStep(LARGE_INTEGER, LARGE_INTEGER done, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD, HANDLE, HANDLE, LPVOID p) {
    return (*static_cast<const std::function<bool(unsigned long long)>*>(p))((unsigned long long)done.QuadPart) ? PROGRESS_CONTINUE : PROGRESS_CANCEL;
}

} // namespace

Look Inspect(const fs::path& dir) {
    Look l;
    const setup::Look s = setup::Inspect(dir);   // the exe, its version, whether it runs, whether one can write there
    l.game = s.game; l.knownVersion = s.knownVersion; l.running = s.running; l.writable = s.writable;
    if (!l.game) return l;
    const List list = ReadList(dir);
    const bool proxy = Exists(dir / kProxy);
    l.installed = proxy && Ours(dir / kProxy);
    if (l.installed) l.version = FileProductVersion(dir / kProxy);
    l.copy = list.copy;
    l.settings = Exists(dir / L"santa-rosso.toml");
    l.rosso = Exists(dir / L"bin_win32\\assets\\rosso_01.crf") && Exists(dir / L"bin_win32\\hard\\71\\chapter.txt");
    l.classic = Exists(dir / L"bin_win32\\assets\\classicsanta_01.crf");
    l.again = Exists(dir / L"bin_win32\\textures\\ui\\ag_title.dds");
    l.otherMod = !l.installed && !list.there && (proxy || Exists(dir / L"scit-enhanced-manifest.txt") || Exists(dir / L"scit-blizzard-manifest.txt") ||
                                                Exists(dir / L"bin_win32\\hard") || Exists(dir / L"bin_win32\\settings\\elements.txt"));
    return l;
}

std::vector<std::pair<int, std::wstring>> Music() {
    std::vector<std::pair<int, std::wstring>> out;
    const auto all = setup::Music();
    for (int i = 0; i < int(all.size()); ++i) if (audio::music::ForTheOldGames(all[size_t(i)].substr(all[size_t(i)].find_last_of(L'\\') + 1))) out.push_back({ i, all[size_t(i)] });
    return out;
}

unsigned long long CopyBytes(const fs::path& game) {
    unsigned long long n = 0;
    for (const wchar_t* f : kGame) { std::error_code ec; const auto s = fs::file_size(game / f, ec); if (!ec) n += s; }
    return n;
}

Result Install(const Job& job, const std::atomic<bool>& cancel, const Progress& progress, std::wstring& error) {
    const Look from = Inspect(job.game);
    if (!from.game) { error = L"The game isn't in this folder."; return Result::Failed; }
    if (!from.knownVersion) { error = L"This version of the game isn't supported by the mod."; return Result::Failed; }
    std::error_code ec;
    const bool copying = !job.copy.empty() && !fs::equivalent(job.copy, job.game, ec);
    ec.clear();
    const fs::path to = copying ? job.copy : job.game;
    const Look at = copying ? Inspect(to) : from;
    if (at.running) { error = L"The game is running. Close it first."; return Result::Failed; }
    if (!copying && at.otherMod) { error = L"Another mod is in this folder. Choose the copy of its own."; return Result::Failed; }
    if (copying && at.game && !at.installed && !ReadList(to).there) { error = L"There is another copy of the game in that folder. Choose an empty or a new one."; return Result::Failed; }
    if (copying && !at.game && Exists(to) && !fs::is_empty(to, ec)) { error = L"That folder isn't empty. Choose an empty or a new one."; return Result::Failed; }

    List list = ReadList(to);
    const std::set<std::wstring> before = list.files;
    const bool first = !at.installed && !list.there;
    std::set<std::wstring> wrote;   // new in this run
    const bool madeFolder = copying && !Exists(to);
    const auto undo = [&](Result r) {
        std::wstring ignored;
        DeleteFileW((to / (std::wstring(kProxy) + kNew)).c_str());
        if (first) { Remove(to, wrote, ignored); if (madeFolder) RemoveDirectoryW(to.c_str()); }
        else if (!wrote.empty()) { list.files.insert(wrote.begin(), wrote.end()); list.files.insert(kProxy); WriteList(to, list, ignored); }   // an update: what is new stays listed
        return r;
    };
    const auto free = [&](unsigned long long need) {
        fs::path p = to;
        while (!Exists(p) && p.has_parent_path() && p != p.parent_path()) p = p.parent_path();
        ULARGE_INTEGER space{};
        if (!GetDiskFreeSpaceExW(p.c_str(), &space, nullptr, nullptr) || space.QuadPart >= need) return true;
        error = L"This needs about " + std::to_wstring(need >> 20) + L" MB of free space.";
        return false;
    };
    const bool import = !job.old.empty();
    if (!free((copying && !at.game ? CopyBytes(job.game) : 0) + (import ? 420ull << 20 : 0) + (100ull << 20))) return Result::Failed;
    double base = 0.0;
    try {
        if (copying && !at.game) {
            fs::create_directories(to, ec);
            if (ec) { error = L"Couldn't make the folder: " + Why(DWORD(ec.value())) + L"."; return undo(Result::Failed); }
            const double all = double(std::max(1ull, CopyBytes(job.game)));
            const double part = import ? 0.35 : 0.9;
            unsigned long long done = 0;
            for (const wchar_t* f : kGame) {
                if (!Exists(job.game / f)) continue;
                const std::function<bool(unsigned long long)> step = [&](unsigned long long n) { progress(part * double(done + n) / all, L"Copying the game..."); return !cancel; };
                if (!CopyFileExW((job.game / f).c_str(), (to / f).c_str(), &CopyStep, const_cast<std::function<bool(unsigned long long)>*>(&step), nullptr, COPY_FILE_FAIL_IF_EXISTS)) {
                    const DWORD e = GetLastError();
                    if (cancel) throw Stopped{};
                    error = L"Couldn't copy " + std::wstring(f) + L": " + Why(e) + L".";
                    return undo(Result::Failed);
                }
                wrote.insert(f);
                done += fs::file_size(job.game / f, ec);
            }
            if (!Write(to / L"steam_appid.txt", "1431350", 7, error)) return undo(Result::Failed);   // so that it starts without going through Steam
            wrote.insert(L"steam_appid.txt");
            list.copy = true;
            base = part;
        }
        if (import) {
            const importer::OldGames found = importer::FindOldGames(job.old.wstring());
            importer::OldGames old = importer::ReadOldGames(to.wstring());   // with those that joined in before
            importer::MergeOldGames(old, found);
            if (found.rosso.empty() && found.classic.empty() && found.again.empty()) { error = L"None of the old games is in the folder you chose (Setup looks for bb.xpk, xmas.xpk and the .xpk file of Again)."; return undo(Result::Failed); }
            importer::Files files;
            std::string last;
            double now = base;
            const bool ok = importer::ImportAll(job.game.wstring(), old, -1, files, [&](const std::string& s) {
                if (cancel) throw Stopped{};
                last = s;
                now += (0.85 - now) * 0.035;   // about thirty messages of very different lengths
                progress(now, L"Converting your old games...");
            }, {}, true);
            if (!ok || files.empty()) { error = L"The old games couldn't be converted (" + Wide(last) + L")."; return undo(Result::Failed); }
            size_t n = 0;
            std::set<std::wstring> fresh;
            for (const auto& [name, data] : files) {
                if (cancel) throw Stopped{};
                std::error_code e2;
                const std::wstring rel = (fs::path(L"bin_win32") / Wide(name)).lexically_normal().wstring();
                if (!Safe(rel)) { error = L"An unexpected file name came out of the old games."; return undo(Result::Failed); }
                if (first && !copying && Exists(to / rel)) { error = L"There is a " + fs::path(rel).filename().wstring() + L" of something else in the game's folder. Choose the copy of its own."; return undo(Result::Failed); }
                if (!before.contains(rel)) wrote.insert(rel);
                fresh.insert(rel);
                if (!Write(to / rel, data.data(), data.size(), error)) return undo(Result::Failed);
                progress(0.85 + 0.1 * double(++n) / double(files.size()), L"Writing the levels...");
            }
            // What an earlier version converted and this one doesn't any more. Only when both old games are there again: with one of
            // them, the other's files are still wanted.
            if (!old.rosso.empty() && !old.classic.empty()) {
                std::set<std::wstring> gone;
                for (const std::wstring& f : before)
                    if (!fresh.contains(f) && f.rfind(L"scit-music\\carols\\", 0) != 0 && (f.rfind(L"bin_win32\\", 0) == 0 || f.rfind(L"scit-music\\", 0) == 0 || f.rfind(L"scit-sounds\\", 0) == 0)) gone.insert(f);
                std::wstring ignored;
                if (Remove(to, gone, ignored)) for (const std::wstring& f : gone) list.files.erase(f);
            }
            importer::NoteOldGames(to.wstring(), old);
            DeleteFileW((to / L"bin_win32\\levels\\random_chapter.txt").c_str());   // the chapter in the playing slot is put there again
        }
        if (cancel) throw Stopped{};
    } catch (const Stopped&) { return undo(Result::Cancelled); }
    catch (const std::exception& e) { error = L"Something went wrong: " + Wide(e.what()); return undo(Result::Failed); }

    // The mod itself last: until now the game starts as before.
    progress(0.97, L"Installing the mod...");
    if (job.import && job.importSize) {
        if (!Write(to / kImport, job.import, job.importSize, error)) return undo(Result::Failed);
        if (!before.contains(kImport)) wrote.insert(kImport);
    }
    for (const Job::Piece& p : job.music) {
        if (!Safe(p.name) || !Write(to / p.name, p.data, p.size, error)) return undo(Result::Failed);
        if (!before.contains(p.name)) wrote.insert(p.name);
    }
    const fs::path next = to / (std::wstring(kProxy) + kNew);
    if (!Write(next, job.dll, job.dllSize, error)) return undo(Result::Failed);
    list.files.insert(wrote.begin(), wrote.end());
    list.files.insert(kProxy);
    if (!WriteList(to, list, error)) return undo(Result::Failed);
    if (!MoveFileExW(next.c_str(), (to / kProxy).c_str(), MOVEFILE_REPLACE_EXISTING)) {
        error = L"Couldn't put the mod in place: " + Why(GetLastError()) + L".";
        if (first) DeleteFileW((to / kManifest).c_str());
        return undo(Result::Failed);
    }
    progress(1.0, L"The mod is installed.");
    return Result::Done;
}

bool Uninstall(const fs::path& dir, bool mine, std::wstring& error) {
    const Look l = Inspect(dir);
    const List list = ReadList(dir);
    if (!l.installed && !list.there) { error = L"The mod isn't in this folder."; return false; }
    if (l.running) { error = L"The game is running. Close it first."; return false; }
    std::set<std::wstring> files = Made(dir, mine);
    files.insert(list.files.begin(), list.files.end());
    if (l.installed) files.insert(kProxy);
    if (!Remove(dir, files, error)) return false;   // the list stays, so that it can be tried again
    DeleteFileW((dir / kManifest).c_str());
    if (list.copy) { DeleteFileW((dir / L"log.txt").c_str()); RemoveDirectoryW(dir.c_str()); }   // the game's own log; the folder only if nothing of the player's is left
    return true;
}

} // namespace scit::setup::definitive
