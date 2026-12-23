// See setup_core.hpp.
#include "installer/setup_core.hpp"
#include "audio/carol_places.hpp"
#include "importer/importer.hpp"
#include "importer/own_models.hpp"
#include "core/choices.hpp"
#include "core/config.hpp"
#include "core/presets.hpp"
#include "core/version_detect.hpp"
#include "random/hard_version.hpp"

#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>

namespace scit::setup {
namespace {

constexpr wchar_t kExe[] = L"SantaClausInTrouble.exe";
constexpr wchar_t kProxy[] = L"d3d9.dll";
constexpr wchar_t kAside[] = L"d3d9.dll.before-scit";   // another mod's, put back when uninstalling
constexpr wchar_t kSettings[] = L"scit-enhanced.toml";
constexpr wchar_t kManifest[] = L"scit-enhanced-manifest.txt";
constexpr wchar_t kBlizzardSettings[] = L"scit-blizzard.toml", kBlizzardManifest[] = L"scit-blizzard-manifest.txt";   // v65 (core/plugin_main.cpp reads both)
constexpr wchar_t kNew[] = L".scit-new", kOld[] = L".scit-old";

std::string g_exe = core::kKnownExeSha256_20230706;

std::wstring Wide(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}
bool Exists(const fs::path& p) { std::error_code ec; return fs::exists(p, ec); }
std::string ReadAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return { std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
}
std::wstring Why(DWORD e) {
    if (e == ERROR_ACCESS_DENIED) return L"Windows doesn't allow changes there";
    if (e == ERROR_SHARING_VIOLATION) return L"another program is using it";
    if (e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL) return L"the disk is full";
    return L"error " + std::to_wstring(e);
}

// Programs with this file name that run from `dir`. One whose place Windows won't tell counts as running here.
std::vector<DWORD> RunningFrom(const fs::path& dir, const wchar_t* name) {
    std::vector<DWORD> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W e{};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e)) {
        if (_wcsicmp(e.szExeFile, name) != 0) continue;
        bool here = true;
        if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID)) {
            wchar_t full[1024] = {};
            DWORD n = 1024;
            std::error_code ec;
            if (QueryFullProcessImageNameW(p, 0, full, &n)) here = fs::equivalent(fs::path(full).parent_path(), dir, ec) && !ec;
            CloseHandle(p);
        }
        if (here) out.push_back(e.th32ProcessID);
    }
    CloseHandle(snap);
    return out;
}
// The mod's own chapter builder may still run after the game was closed. It writes into a folder that only counts
// once it is complete, so it can be stopped at any moment.
void StopBuilder(const fs::path& dir) {
    for (const wchar_t* name : { L"scit-levels.exe", L"scit-random.exe" })
        for (DWORD id : RunningFrom(dir, name))
            if (HANDLE p = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, id)) {
                if (TerminateProcess(p, 1)) WaitForSingleObject(p, 5000);
                CloseHandle(p);
            }
}

bool WriteFileWhole(const fs::path& p, const void* data, size_t size, std::wstring& error) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { error = L"Couldn't write " + p.filename().wstring() + L": " + Why(GetLastError()) + L"."; return false; }
    DWORD wrote = 0;
    const bool ok = WriteFile(h, data, DWORD(size), &wrote, nullptr) && wrote == size && FlushFileBuffers(h);
    const DWORD e = GetLastError();
    CloseHandle(h);
    if (!ok) { error = L"Couldn't write " + p.filename().wstring() + L": " + Why(e) + L"."; DeleteFileW(p.c_str()); }
    return ok;
}
bool Move(const fs::path& from, const fs::path& to) { return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; }

bool Matches(const std::wstring& n, const wchar_t* prefix, std::initializer_list<const wchar_t*> ends) {
    const size_t k = wcslen(prefix);   // prefix, then 1-4 (levels 601-604)
    if (n.size() <= k || _wcsnicmp(n.c_str(), prefix, k) != 0 || n[k] < L'1' || n[k] > L'4') return false;
    for (const wchar_t* e : ends) {
        const size_t m = wcslen(e);
        if (n.size() > k + m && _wcsicmp(n.c_str() + n.size() - m, e) == 0) return true;
    }
    return false;
}

// What scit-rosso.exe made of the player's copy of Rosso Rabbit in Trouble, apart from the levels in "hard": it wrote down every file.
std::vector<fs::path> RossoFiles(const fs::path& dir) {
    std::vector<fs::path> out;
    const fs::path bin = dir / L"bin_win32";
    std::ifstream list(bin / importer::kImportList);
    for (std::string line; std::getline(list, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const bool inside = line.rfind("assets/", 0) == 0 || line.rfind("audio/", 0) == 0 || line.rfind("settings/", 0) == 0 || line.rfind("textures/", 0) == 0 || line.rfind("../scit-music/rosso/", 0) == 0;
        if (inside && line.find("..", 2) == std::string::npos && Exists(bin / fs::path(line).make_preferred())) out.push_back(bin / fs::path(line).make_preferred());
    }
    if (Exists(bin / importer::kImportList)) out.push_back(bin / importer::kImportList);
    return out;
}
// The four places of a level set that is played: a copy of a chapter, put there again when it is picked.
std::vector<fs::path> SlotFiles(const fs::path& dir) {
    std::vector<fs::path> out;
    std::error_code ec;
    const fs::path bin = dir / L"bin_win32";
    for (fs::directory_iterator it(bin / L"levels", ec), end; !ec && it != end; it.increment(ec)) {
        const std::wstring n = it->path().filename().wstring();
        if (n.size() == 7 && Matches(n, L"60", { L".dat", L".lmd", L".txt" })) out.push_back(it->path());
    }
    ec.clear();
    for (fs::directory_iterator it(bin / L"textures", ec), end; !ec && it != end; it.increment(ec))
        if (Matches(it->path().filename().wstring(), L"lmaps_60", { L".dds" })) out.push_back(it->path());
    if (Exists(bin / L"levels" / L"random_chapter.txt")) out.push_back(bin / L"levels" / L"random_chapter.txt");
    return out;
}
bool Remove(const std::vector<fs::path>& all, std::wstring& error) {
    bool ok = true;
    for (const fs::path& p : all) {
        std::error_code ec;
        fs::remove_all(p, ec);
        if (ec && ok) { ok = false; error = L"Couldn't remove " + p.filename().wstring() + L": " + Why(DWORD(ec.value())) + L"."; }
    }
    return ok;
}
void RemoveEmptyFolders(const fs::path& dir);

// Everything the mod puts in the game's folder, as it is there now. The game's own levels, textures and menus are
// inside its .pak files; what lies loose under bin_win32 by these names is the mod's.
std::vector<fs::path> OwnFiles(const fs::path& dir, bool mine) {
    std::vector<fs::path> out;
    auto add = [&](const fs::path& p) { if (Exists(dir / p)) out.push_back(dir / p); };
    for (const wchar_t* n : { L"scit-levels.exe", L"scit-rosso.exe", L"scit-random.exe", L"scit-rosso-import.txt", L"scit-enhanced.log", L"scit-enhanced.2.log", L"scit-shaders.bin", L"scit-enhanced-diag.txt", L"scit-shots" }) add(n);
    if (Exists(dir / kProxy) && IsOurProxy(dir / kProxy)) add(kProxy);
    for (const wchar_t* n : { kProxy, L"scit-levels.exe", L"scit-rosso.exe" }) { add(std::wstring(n) + kNew); add(std::wstring(n) + kOld); }
    for (const std::wstring& n : Music()) { add(n); add(n + kNew); add(n + kOld); }   // by name: the player may have put something next to them
    for (const std::wstring& n : OldMusic()) add(n);
    const fs::path bin = L"bin_win32";
    for (const fs::path& p : RossoFiles(dir)) out.push_back(p);
    for (const wchar_t* n : { L"hard", L"random_next", L"ui\\interface.cui", L"ui\\main.ctx", L"ui\\interface.cui.tmp", L"ui\\main.ctx.tmp",
                              L"levels\\random_chapter.txt", L"levels\\random_recent.txt" }) add(bin / n);
    for (const fs::path& p : SlotFiles(dir)) if (p.filename() != L"random_chapter.txt") out.push_back(p);
    std::error_code ec;
    if (mine)
        for (const wchar_t* n : { kSettings, kBlizzardSettings, L"scit-blizzard.toml.tmp", L"scit-enhanced.toml.tmp", L"scit-my-settings.toml", L"scit-records.ini", L"scit-blizzard.ini", L"scit-ghosts" }) add(n);
    ec.clear();
    if (mine)   // the second player's own save and options, when co-op was played with two copies on one PC
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
            if (it->path().filename().wstring().ends_with(L".bin.p2")) out.push_back(it->path());
    add(kBlizzardManifest);
    add(kManifest);   // last: if something fails before, the folder still says that the mod is here
    return out;
}

std::string Entry(const std::string& line, const char* key) {   // "key"  "value"
    std::vector<std::string> parts;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] != '"') continue;
        std::string s;
        for (++i; i < line.size() && line[i] != '"'; ++i) s += line[i] == '\\' && i + 1 < line.size() ? line[++i] : line[i];
        parts.push_back(s);
    }
    return parts.size() == 2 && _stricmp(parts[0].c_str(), key) == 0 ? parts[1] : std::string();
}

} // namespace

namespace {
void RemoveEmptyFolders(const fs::path& dir) {
    for (const wchar_t* n : { L"bin_win32\\hard", L"bin_win32\\settings", L"bin_win32\\ui", L"bin_win32\\levels", L"bin_win32\\textures\\ui", L"bin_win32\\textures", L"bin_win32\\assets", L"bin_win32\\audio\\sounds", L"bin_win32\\audio", L"bin_win32\\settings", L"bin_win32", L"scit-music\\rosso", L"scit-music\\classic", L"scit-music\\midi", L"scit-music\\custom", L"scit-music\\carols", L"scit-music" })
        RemoveDirectoryW((dir / n).c_str());
}
} // namespace

// ---- the mod's own music ----
std::vector<std::wstring> Music() {
    std::vector<std::wstring> out;
    for (int style = 0; style < 3; ++style)
        for (const std::wstring& n : audio::music::CarolCatalog(style)) out.push_back(L"scit-music\\carols\\" + n);
    return out;
}
std::vector<std::wstring> OldMusic() {
    static const wchar_t* const names[] = {
#include "installer/old_music.inc"
    };
    std::vector<std::wstring> out;
    for (const wchar_t* n : names) out.push_back(std::wstring(L"scit-music\\carols\\") + n);
    return out;
}

// ---- finding the game ----
std::vector<fs::path> ParseLibraryFolders(const std::string& vdf) {
    std::vector<fs::path> out;
    std::istringstream in(vdf);
    for (std::string line; std::getline(in, line);)
        if (const std::string p = Entry(line, "path"); !p.empty()) out.push_back(Wide(p));
    return out;
}

std::vector<fs::path> FindGameIn(const std::vector<fs::path>& libraries) {
    std::vector<fs::path> out;
    for (const fs::path& lib : libraries) {
        std::vector<fs::path> names = { L"Santa Claus in Trouble" };
        std::istringstream acf(ReadAll(lib / L"steamapps" / L"appmanifest_1431350.acf"));
        for (std::string line; std::getline(acf, line);)
            if (const std::string d = Entry(line, "installdir"); !d.empty()) names.insert(names.begin(), Wide(d));
        for (const fs::path& n : names) {
            const fs::path dir = lib / L"steamapps" / L"common" / n;
            if (!Exists(dir / kExe)) continue;
            std::error_code ec;
            if (std::none_of(out.begin(), out.end(), [&](const fs::path& o) { return fs::equivalent(o, dir, ec); })) out.push_back(dir);
        }
    }
    return out;
}

std::vector<fs::path> FindGame() {
    std::vector<fs::path> roots, libs;
    auto reg = [&](HKEY root, const wchar_t* key, const wchar_t* value) {
        wchar_t b[1024] = {};
        DWORD n = sizeof b - 2;
        if (RegGetValueW(root, key, value, RRF_RT_REG_SZ, nullptr, b, &n) == ERROR_SUCCESS && b[0]) roots.push_back(fs::path(b).make_preferred());
    };
    reg(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    reg(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath");
    reg(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath");
    roots.push_back(L"C:\\Program Files (x86)\\Steam");
    for (const fs::path& r : roots) {
        libs.push_back(r);
        for (const fs::path& l : ParseLibraryFolders(ReadAll(r / L"steamapps" / L"libraryfolders.vdf"))) libs.push_back(l);
    }
    return FindGameIn(libs);
}

// ---- what is in a folder ----
void AcceptExeForTests(const std::string& sha256) { g_exe = sha256; }

bool IsOurProxy(const fs::path& dll) {   // every version of the mod carries its name (the first ones had no version info)
    return ReadAll(dll).find("SCIT HD Enhanced") != std::string::npos;
}

std::string FileProductVersion(const fs::path& file) {
    DWORD unused = 0;
    const DWORD n = GetFileVersionInfoSizeW(file.c_str(), &unused);
    if (!n) return {};
    std::vector<uint8_t> buf(n);
    wchar_t* v = nullptr;
    UINT len = 0;
    if (!GetFileVersionInfoW(file.c_str(), 0, n, buf.data()) || !VerQueryValueW(buf.data(), L"\\StringFileInfo\\040904B0\\ProductVersion", reinterpret_cast<void**>(&v), &len) || !v) return {};
    std::string s;
    for (const wchar_t* p = v; *p; ++p) s += *p < 128 ? char(*p) : '?';
    return s;
}

Look Inspect(const fs::path& dir, Part part) {
    Look l;
    l.game = Exists(dir / kExe);
    for (int base : { random::kAdvent, random::kHome })   // the ones BuildChapters makes (not Long Night's)
        for (int c = 1; c <= 7; ++c) if (random::HardExists(base + c)) { ++l.chapters; l.chaptersReady += ChapterReady(dir, base + c, part); }
    if (!l.game) return l;
    l.knownVersion = core::ComputeFileSha256((dir / kExe).wstring()) == g_exe;
    if (Exists(dir / kProxy)) l.proxy = IsOurProxy(dir / kProxy) ? Proxy::Ours : Proxy::Other;
    if (l.proxy == Proxy::Ours) l.version = FileProductVersion(dir / kProxy);
    l.leftovers = l.proxy != Proxy::Ours && !OwnFiles(dir, false).empty();
    l.settings = Exists(dir / kSettings);
    l.platform = Exists(dir / kManifest);
    l.blizzard = Exists(dir / kBlizzardManifest);
    l.blizzardSettings = Exists(dir / kBlizzardSettings);
    l.running = !RunningFrom(dir, kExe).empty();
    if (l.settings) l.extraLevels = core::LoadConfigFile((dir / kSettings).wstring()).config.extra_levels;
    if (l.blizzardSettings) l.blizzardLevels = core::LoadConfigFile((dir / kBlizzardSettings).wstring()).config.extra_levels;
    l.rosso = Exists(dir / L"bin_win32" / L"hard" / std::to_wstring(importer::kRossoChapters) / L"chapter.txt");
    const fs::path probe = dir / L"scit-setup-test.tmp";
    HANDLE h = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    l.writable = h != INVALID_HANDLE_VALUE;
    if (l.writable) CloseHandle(h);
    return l;
}

// ---- install ----
bool Install(const fs::path& dir, const std::vector<File>& files, const InstallOptions& o, std::wstring& error) {
    const Look now = Inspect(dir);
    if (!now.game) { error = L"The game isn't in this folder."; return false; }
    if (!now.knownVersion) { error = L"This version of the game isn't supported by the mod."; return false; }
    if (now.running) { error = L"The game is running. Close it first."; return false; }
    if (now.proxy == Proxy::Other && !o.setAside) { error = L"Another mod's d3d9.dll is in this folder."; return false; }
    if (now.proxy == Proxy::Other && Exists(dir / kAside)) { error = L"There are two files of another mod here (d3d9.dll and d3d9.dll.before-scit). Please remove one of them first."; return false; }
    StopBuilder(dir);

    // 1. Everything next to its place, under another name: nothing that works now is touched yet.
    std::vector<fs::path> made;   // folders that weren't there
    auto tidy = [&] {
        for (const File& f : files) DeleteFileW((dir / (f.name + kNew)).c_str());
        for (auto it = made.rbegin(); it != made.rend(); ++it) RemoveDirectoryW(it->c_str());
    };
    for (const File& f : files) {
        std::vector<fs::path> need;
        for (fs::path p = (dir / f.name).parent_path(); p != dir && p.has_relative_path() && !Exists(p); p = p.parent_path()) need.push_back(p);
        for (auto it = need.rbegin(); it != need.rend(); ++it) {
            if (!CreateDirectoryW(it->c_str(), nullptr)) { error = L"Couldn't make the folder " + it->filename().wstring() + L": " + Why(GetLastError()) + L"."; tidy(); return false; }
            made.push_back(*it);
        }
    }
    for (const File& f : files)
        if (!WriteFileWhole(dir / (f.name + kNew), f.data, f.size, error)) { tidy(); return false; }

    // 2. Swap, remembering each step; on a failure go back through them.
    std::vector<std::pair<fs::path, fs::path>> moved;   // now at first, came from second
    auto move = [&](const fs::path& from, const fs::path& to) {
        if (!Move(from, to)) { error = L"Couldn't replace " + to.filename().wstring() + L": " + Why(GetLastError()) + L"."; return false; }
        moved.push_back({ to, from });
        return true;
    };
    auto back = [&] {
        for (auto it = moved.rbegin(); it != moved.rend(); ++it) Move(it->first, it->second);
        tidy();
    };
    if (now.proxy == Proxy::Other && !move(dir / kProxy, dir / kAside)) { back(); return false; }
    for (const File& f : files) {
        if (Exists(dir / f.name) && !move(dir / f.name, dir / (f.name + kOld))) { back(); return false; }
        if (!move(dir / (f.name + kNew), dir / f.name)) { back(); return false; }
    }
    // 3. Settings, only if there are none, and the list of what is installed.
    // v65: of this mod; the other's are not touched.
    const bool blizzard = o.part == Part::Blizzard;
    const wchar_t* const settings = blizzard ? kBlizzardSettings : kSettings;
    const wchar_t* const manifest = blizzard ? kBlizzardManifest : kManifest;
    const bool fresh = !Exists(dir / settings);
    const std::string was = fresh ? std::string() : ReadAll(dir / settings);
    if (!fresh && o.extraLevels >= 0) {   // everything else in it stays as the player set it
        core::ModConfig c = core::LoadConfigFile((dir / settings).wstring()).config;
        if (c.extra_levels != (o.extraLevels != 0)) {
            c.extra_levels = o.extraLevels != 0;
            if (!core::SaveConfigFileAtomic((dir / settings).wstring(), c)) { error = L"Couldn't write the settings file."; back(); return false; }
        }
    }
    if (fresh) {
        core::ModConfig c;
        core::presets::Apply(c, blizzard ? 0 : std::max(0, core::presets::Find(o.preset)));   // Blizzard alone plays the original game
        if (!blizzard && o.start >= 0) {
            c = core::ModConfig{};
            if (o.start == 2) core::choices::SetDefaults(c);
            else {
                core::presets::Apply(c, 0);
                core::choices::SetAllOriginal(c);
                core::choices::SetGraphics(c, o.start);
                c.choices_made = true;
            }
        }
        if (o.extraLevels >= 0 || blizzard) c.extra_levels = o.extraLevels > 0;   // (Blizzard: only if asked for)
        core::presets::NormalizeMasters(c);   // else the moves stay off until Mod Options was opened once
        // v65: Blizzard was part of the platform mod until now: what was set for it there comes along, once.
        if (blizzard && Exists(dir / kSettings)) core::CopyBlizzard(c, core::LoadConfigFile((dir / kSettings).wstring()).config);
        if (!core::SaveConfigFileAtomic((dir / settings).wstring(), c)) { error = L"Couldn't write the settings file."; back(); return false; }
    }
    std::string list = std::string(blizzard ? "SCIT Blizzard " : "Rewrapped ") + SCIT_ENHANCED_VERSION "\r\n";
    for (const File& f : files) for (wchar_t ch : f.name + L"\r\n") list += char(ch);
    if (!WriteFileWhole(dir / manifest, list.data(), list.size(), error)) {
        if (fresh) DeleteFileW((dir / settings).c_str());
        else { std::wstring ignore; WriteFileWhole(dir / settings, was.data(), was.size(), ignore); }
        back();
        return false;
    }
    for (const File& f : files) DeleteFileW((dir / (f.name + kOld)).c_str());
    DeleteFileW((dir / L"scit-random.exe").c_str());   // the builder's name in v9
    const bool music = std::any_of(files.begin(), files.end(), [](const File& f) { return f.name.rfind(L"scit-music\\carols\\", 0) == 0; });
    if (music && !Exists(dir / (blizzard ? kManifest : kBlizzardManifest))) for (const std::wstring& n : OldMusic()) DeleteFileW((dir / n).c_str());
    return true;
}

// ---- uninstall ----
bool Uninstall(const fs::path& dir, bool mine, std::wstring& error, Part part) {
    if (!Exists(dir / kExe)) { error = L"The game isn't in this folder."; return false; }
    if (!RunningFrom(dir, kExe).empty()) { error = L"The game is running. Close it first."; return false; }
    const bool blizzard = part == Part::Blizzard;
    if (Exists(dir / (blizzard ? kManifest : kBlizzardManifest))) {
        // v65: the other mod stays, and with it the files the two share. This one's list goes: the game then shows
        // nothing of it. Its settings and records go only if asked.
        bool ok = true;
        std::vector<const wchar_t*> gone;
        if (mine && blizzard) gone = { kBlizzardSettings, L"scit-blizzard.toml.tmp", L"scit-blizzard.ini" };
        if (mine && !blizzard) gone = { kSettings, L"scit-enhanced.toml.tmp", L"scit-my-settings.toml", L"scit-records.ini", L"scit-ghosts" };
        gone.push_back(blizzard ? kBlizzardManifest : kManifest);
        for (const wchar_t* n : gone) {
            std::error_code ec;
            fs::remove_all(dir / n, ec);
            if (ec && ok) { ok = false; error = L"Couldn't remove " + std::wstring(n) + L": " + Why(DWORD(ec.value())) + L"."; }
        }
        return ok;
    }
    StopBuilder(dir);
    bool ok = true;
    for (const fs::path& p : OwnFiles(dir, mine)) {
        if (!ok && (p.filename() == kManifest || p.filename() == kBlizzardManifest)) continue;
        std::error_code ec;
        fs::remove_all(p, ec);
        if (ec && ok) { ok = false; error = L"Couldn't remove " + p.filename().wstring() + L": " + Why(DWORD(ec.value())) + L"."; }
    }
    if (Exists(dir / kAside) && !Exists(dir / kProxy) && !Move(dir / kAside, dir / kProxy) && ok) { ok = false; error = L"Couldn't put back the other mod's d3d9.dll (it is there as d3d9.dll.before-scit)."; }
    importer::RemoveOwnPieces(dir.wstring());   // and our lines in the game's two lists
    // Folders the mod made, if nothing else is in them (fs::remove leaves a folder that isn't empty).
    RemoveEmptyFolders(dir);
    return ok;
}

// ---- the player's own music ----
MusicFound FindMusic(const fs::path& from) {
    MusicFound m;
    std::error_code ec;
    for (fs::directory_iterator it(from, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (!it->is_regular_file(e2)) continue;
        std::wstring name = it->path().filename().wstring(), ext = it->path().extension().wstring();
        for (std::wstring* s : { &name, &ext }) for (wchar_t& c : *s) c = wchar_t(towlower(c));
        if (ext != L".mp3" && ext != L".ogg" && ext != L".wav" && ext != L".flac" && ext != L".mid" && ext != L".midi") continue;
        m.files.push_back(it->path());
        m.bytes += it->file_size(e2);
        m.menu |= name.find(L"menu") != std::wstring::npos;
    }
    std::sort(m.files.begin(), m.files.end());
    return m;
}

bool AddMusic(const fs::path& dir, const MusicFound& found, bool classic, MusicAdded& result, std::wstring& error) {
    if (!Exists(dir / kExe)) { error = L"The game isn't in this folder."; return false; }
    const fs::path to = dir / L"scit-music" / (classic ? L"classic" : L"custom");
    std::error_code ec;
    fs::create_directories(to, ec);
    for (const fs::path& f : found.files) {
        const fs::path at = to / f.filename();
        if (CopyFileW(f.c_str(), at.c_str(), TRUE)) { ++result.added; continue; }   // TRUE: never over a file that is there
        const DWORD e = GetLastError();
        if (e == ERROR_FILE_EXISTS || e == ERROR_ALREADY_EXISTS) { ++result.there; continue; }
        error = L"Couldn't copy " + f.filename().wstring() + L": " + Why(e) + L".";
        return false;
    }
    return true;
}

// ---- the extra chapters ----
bool ChapterReady(const fs::path& dir, int id, Part part) {   // as random_chapter.cpp's HardOk
    const fs::path at = dir / L"bin_win32" / L"hard" / std::to_wstring(id);
    std::ifstream in(at / L"chapter.txt");
    int hard = 0, version = 0, crowd = 0;
    for (std::string line; std::getline(in, line);) {
        std::istringstream ss(line);
        std::string key;
        ss >> key;
        if (key == "hard") ss >> hard;
        else if (key == "version") ss >> version;
        else if (key == "crowd") ss >> crowd;
    }
    return hard == id && id != 0 && version == random::HardVersionOf(id) && (part != Part::Blizzard || crowd == random::kCrowdBuilder) && Exists(at / L"levels" / (L"60" + std::to_wstring(random::FirstLevelOf(id)) + L".dat"));
}

std::vector<int> MissingChapters(const fs::path& dir, Part part) {
    std::vector<int> out;
    for (int base : { random::kAdvent, random::kHome })
        for (int c = 1; c <= 7; ++c) if (random::HardExists(base + c) && !ChapterReady(dir, base + c, part)) out.push_back(base + c);
    return out;
}

Build BuildChapters(const fs::path& dir, const std::atomic<bool>& cancel, const std::function<void(double, int, int)>& progress, std::wstring& error, Part part) {
    const std::vector<int> todo = MissingChapters(dir, part);
    const int total = int(todo.size());
    if (!total) { progress(1, 0, 0); return Build::Done; }
    ULARGE_INTEGER space{};
    if (GetDiskFreeSpaceExW(dir.c_str(), &space, nullptr, nullptr) && space.QuadPart < kChapterBytes * (unsigned long long)(total) + (200ull << 20)) {
        error = L"The extra chapters need about " + std::to_wstring(kChapterBytes * total >> 20) + L" MB of free space.";
        return Build::NoSpace;
    }
    std::error_code ec;
    const fs::path root = dir / L"bin_win32" / L"hard";
    fs::create_directories(root, ec);
    // If the installer goes away, so do the builders.
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};
    lim.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &lim, sizeof lim);

    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    const size_t atOnce = std::clamp<size_t>(si.dwNumberOfProcessors / 4, 1, 4);   // each one uses a few threads itself
    struct Run { int id; HANDLE proc; ULONGLONG since; };
    std::vector<Run> runs;
    size_t next = 0;
    int done = 0;
    double average = 45000;
    Build result = Build::Done;
    auto folder = [&](int id) { return root / std::to_wstring(id); };
    while ((next < todo.size() || !runs.empty()) && result == Build::Done) {
        if (cancel) { result = Build::Cancelled; break; }
        while (next < todo.size() && runs.size() < atOnce) {
            const int id = todo[next++];
            const fs::path exe = dir / L"scit-levels.exe";
            std::wstring cmd = L"\"" + exe.wstring() + L"\" \"" + dir.wstring() + L"\" hard " + std::to_wstring(id) + L" \"" + folder(id).wstring() + L"\"";
            STARTUPINFOW st{};
            st.cb = sizeof st;
            PROCESS_INFORMATION pi{};
            if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS, nullptr, dir.c_str(), &st, &pi)) {
                const DWORD e = GetLastError();
                error = e == 4551 || e == ERROR_ACCESS_DISABLED_BY_POLICY ? std::wstring(L"Windows blocked scit-levels.exe (Smart App Control or a similar rule).")
                                                                           : L"scit-levels.exe couldn't start: " + Why(e) + L".";
                result = Build::Failed;
                break;
            }
            AssignProcessToJobObject(job, pi.hProcess);
            ResumeThread(pi.hThread);
            CloseHandle(pi.hThread);
            runs.push_back({ id, pi.hProcess, GetTickCount64() });
        }
        double share = 0;
        for (size_t i = 0; i < runs.size();) {
            const Run r = runs[i];
            const double ms = double(GetTickCount64() - r.since);
            if (WaitForSingleObject(r.proc, 0) == WAIT_OBJECT_0) {
                DWORD code = 1;
                GetExitCodeProcess(r.proc, &code);
                CloseHandle(r.proc);
                runs.erase(runs.begin() + ptrdiff_t(i));
                if (code != 0 || !ChapterReady(dir, r.id, part)) { error = L"Chapter " + std::to_wstring(r.id) + L" couldn't be built (code " + std::to_wstring(code) + L")."; result = Build::Failed; fs::remove_all(folder(r.id), ec); break; }
                average = done ? (average * done + ms) / (done + 1) : ms;
                ++done;
                continue;
            }
            share += std::min(0.95, ms / average);
            ++i;
        }
        progress((done + share) / total, done, total);
        Sleep(100);
    }
    for (const Run& r : runs) {   // stopped halfway: an unfinished chapter goes, the game builds it later
        TerminateProcess(r.proc, 1);
        WaitForSingleObject(r.proc, 5000);
        CloseHandle(r.proc);
        if (!ChapterReady(dir, r.id, part)) fs::remove_all(folder(r.id), ec);
    }
    CloseHandle(job);
    if (result == Build::Done && !Exists(dir / (part == Part::Blizzard ? kManifest : kBlizzardManifest)))   // the sets that gave way to the Advent calendar and The Long Way Home (an older version of the other mod may still play them)
        for (int id = 0; id < random::kHardIds; ++id) if (random::Retired(id)) fs::remove_all(folder(id), ec);
    RemoveDirectoryW(root.c_str());   // only if empty
    return result;
}

bool RemoveLevels(const fs::path& dir, std::wstring& error, Part part) {
    if (Exists(dir / (part == Part::Blizzard ? kManifest : kBlizzardManifest))) return true;   // its own setting decides which of them it plays
    StopBuilder(dir);
    std::vector<fs::path> all;
    for (int id = 0; id < random::kHardIds; ++id)
        if (const fs::path p = dir / L"bin_win32" / L"hard" / std::to_wstring(id); random::HardExists(id) && !random::IsRosso(id) && Exists(p)) all.push_back(p);
        else if (random::Retired(id) && Exists(p)) all.push_back(p);
    if (all.empty()) return true;
    for (const fs::path& p : SlotFiles(dir)) all.push_back(p);
    if (const fs::path p = dir / L"bin_win32" / L"random_next"; Exists(p)) all.push_back(p);
    const bool ok = Remove(all, error);
    RemoveEmptyFolders(dir);
    return ok;
}

// ---- Rosso Rabbit's levels ----
bool HasRosso(const fs::path& folder) { return !folder.empty() && !importer::FindOldGames(folder.wstring()).rosso.empty(); }

Build AddRosso(const fs::path& dir, const fs::path& from, const std::atomic<bool>& cancel, std::wstring& error) {
    if (!HasRosso(from)) { error = L"Rosso Rabbit in Trouble isn't in that folder (its levels are in bb.xpk)."; return Build::Failed; }
    ULARGE_INTEGER space{};
    if (GetDiskFreeSpaceExW(dir.c_str(), &space, nullptr, nullptr) && space.QuadPart < 1ull << 30) { error = L"Rosso Rabbit's levels need about 1 GB of free space."; return Build::NoSpace; }
    const fs::path exe = dir / L"scit-rosso.exe";
    std::wstring cmd = L"\"" + exe.wstring() + L"\" \"" + dir.wstring() + L"\" \"" + from.wstring() + L"\"";
    STARTUPINFOW st{};
    st.cb = sizeof st;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, dir.c_str(), &st, &pi)) {
        const DWORD e = GetLastError();
        error = e == 4551 || e == ERROR_ACCESS_DISABLED_BY_POLICY ? std::wstring(L"Windows blocked scit-rosso.exe (Smart App Control or a similar rule).") : L"scit-rosso.exe couldn't start: " + Why(e) + L".";
        return Build::Failed;
    }
    CloseHandle(pi.hThread);
    bool stopped = false;
    while (WaitForSingleObject(pi.hProcess, 100) != WAIT_OBJECT_0)
        if (cancel && !stopped) { stopped = true; TerminateProcess(pi.hProcess, 1); }
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    if (code == 0) return Build::Done;
    std::wstring ignore;
    RemoveRosso(dir, ignore);
    if (stopped) return Build::Cancelled;
    error = L"Rosso Rabbit's levels couldn't be made from that folder.";
    return Build::Failed;
}

bool RemoveRosso(const fs::path& dir, std::wstring& error) {
    const fs::path bin = dir / L"bin_win32";
    std::vector<fs::path> all;
    for (int id = 0; id < random::kHardIds; ++id)
        if (const fs::path p = bin / L"hard" / std::to_wstring(id); random::IsRosso(id) && Exists(p)) all.push_back(p);
    const std::vector<fs::path> list = RossoFiles(dir);
    if (all.empty() && list.empty()) return true;
    all.insert(all.end(), list.begin(), list.end());
    for (const fs::path& p : SlotFiles(dir)) all.push_back(p);
    const bool ok = Remove(all, error);
    for (const wchar_t* n : { L"settings\\elements.txt", L"settings\\physics.txt", L"audio\\sound_sets.txt" })   // lists that were there before his
        if (Exists(bin / (std::wstring(n) + L".before-rosso"))) Move(bin / (std::wstring(n) + L".before-rosso"), bin / n);
    RemoveEmptyFolders(dir);
    return ok;
}

} // namespace scit::setup
