// scit-levels.exe (scit-random.exe before v10): builds level sets for the mod, in its own process so the
// game (a 32-bit process without large-address support) keeps all of its memory and stays smooth.
//
//   scit-levels.exe <game dir> hard <id> <out dir>      (v10: a Hard chapter, always the same; id: random/hard_version.hpp)
//   scit-levels.exe <game dir> <seed (hex)> <staging dir> [recent file]   (a Random chapter; off in v10)
//
// Reads the game's archives (never changes them) and writes into <staging dir>:
//   levels\601..604.{dat,lmd,txt}, textures\lmaps_60N_PP.dds, and last of all chapter.txt (the "ready"
//   marker: seed, the level descriptions, each level's exit stand for "Skip this Random level").
// The mod (native/gameplay/random_chapter.cpp) starts it at the main menu and moves the files into
// bin_win32 when the player picks Random. Sections listed in [recent file] (one chapter per line,
// comma-separated, as chapter.txt's "sections" line) are only used again when nothing else fits.
#include "random/blueprint.hpp"
#include "random/hard_version.hpp"
#include "random/levelgen.hpp"
#include "random/pak_index.hpp"
#include "random/relight.hpp"

#include <Windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {
std::wstring Widen(const char* s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring w(size_t(n > 0 ? n - 1 : 0), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
    return w;
}

bool WriteFileAtomic(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f.write(data.data(), std::streamsize(data.size()))) return false;
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

FILE* g_log = nullptr;
void Log(const char* fmt, const std::string& a = std::string()) {
    if (!g_log) return;
    fprintf(g_log, fmt, a.c_str());
    fputc('\n', g_log);
    fflush(g_log);
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: scit-levels <game dir> hard <chapter> <out dir> | <game dir> <seed hex> <staging dir> [recent file]\n");
        return 2;
    }
    // Background work: below the game in every way (idle CPU priority, low disk and memory priority).
    SetPriorityClass(GetCurrentProcess(), PROCESS_MODE_BACKGROUND_BEGIN);
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    const bool hard = wcscmp(argv[2], L"hard") == 0;
    if (hard && argc < 5) return 2;
    const int hardChapter = hard ? _wtoi(argv[3]) : 0;
    const std::wstring gameDir = argv[1], staging = hard ? argv[4] : argv[3];
    const uint32_t seed0 = hard ? 0u : uint32_t(wcstoul(argv[2], nullptr, 16));
    if (hard) CreateDirectoryW(staging.substr(0, staging.find_last_of(L"\\/")).c_str(), nullptr);
    CreateDirectoryW(staging.c_str(), nullptr);
    CreateDirectoryW((staging + L"\\levels").c_str(), nullptr);
    CreateDirectoryW((staging + L"\\textures").c_str(), nullptr);
    DeleteFileW((staging + L"\\chapter.txt").c_str());
    // Files of an earlier build (a chapter can come out with fewer pages than the last one).
    for (const wchar_t* sub : { L"\\levels\\", L"\\textures\\" }) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((staging + sub + L"*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((staging + sub + fd.cFileName).c_str());
        while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    g_log = _wfopen((staging + L"\\build.log").c_str(), L"w");
    const auto t0 = std::chrono::steady_clock::now();
    auto ms = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };

    scit::random::GameData g;
    std::string err;
    if (!g.Open(gameDir, err)) { Log("game data: %s", err); return 1; }
    const levelgen::ReadFn read = [&g](const std::string& path, std::string& out) { return g.Read(path, out); };

    std::set<std::string> avoid;
    if (!hard && argc > 4) {
        std::ifstream in(argv[4]);
        for (std::string line; std::getline(in, line);) {
            std::stringstream ss(line);
            for (std::string s; std::getline(ss, s, ',');) if (!s.empty()) avoid.insert(s);
        }
    }

    levelgen::Library lib;
    if (!lib.Load(read, err)) { Log("library: %s", err); return 1; }
    char buf[512];
    snprintf(buf, sizeof buf, "library loaded in %.0f ms", ms());
    Log("%s", buf);

    levelgen::Chapter ch;
    uint32_t seed = seed0;
    bool built = false;
    const bool cut = hard && scit::random::IsCut(hardChapter);
    if (cut) {   // v112: the originals with changes on top
        std::vector<scit::random::CutReport> cr;
        built = scit::random::BuildCuts(read, scit::random::BlueprintOf(hardChapter), ch, cr, err);
        if (!built) Log("blizzard chapter failed: %s", err);
        for (auto& r : cr) for (auto& p : r.problems) Log("%s", std::to_string(r.number) + ": " + p);
        seed = 0x42000000u + uint32_t(hardChapter) + 1;
    } else if (hard) {   // levels of their own, from the plans
        std::vector<scit::random::BlueprintReport> br;
        built = scit::random::BuildBlueprints(read, scit::random::BlueprintOf(hardChapter), ch, br, err);
        if (!built) Log("chapter failed: %s", err);
        for (auto& r : br) for (auto& p : r.problems) Log("%s", std::to_string(r.number) + ": " + p);
        seed = 0x27000000u + uint32_t(hardChapter) + 1;
    }
    for (int tries = 0; !hard && tries < 8 && !built; ++tries, ++seed) {
        built = levelgen::BuildChapter(lib, seed, ch, err, &avoid);
        if (!built) Log("seed failed: %s", err);
    }
    if (!built) return 1;
    --seed;
    ch.heldBack = int(avoid.size());
    snprintf(buf, sizeof buf, "chapter built in %.0f ms", ms());
    Log("%s", buf);

    scit::random::Relighter relight;
    relight.fresh = hard && !cut;
    // A few threads only: the game keeps its cores; a chapter takes about half a minute this way.
    relight.threads = int(std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u));
    std::vector<scit::random::RelightReport> rr;
    if (!relight.Load(read, err) || !relight.Apply(ch, rr, err)) { Log("relight: %s", err); return 1; }
    snprintf(buf, sizeof buf, "relit in %.0f ms", ms());
    Log("%s", buf);

    auto pathOf = [&](const std::string& rel) {
        std::wstring w = staging + L"\\" + Widen(rel.c_str());
        std::replace(w.begin(), w.end(), L'/', L'\\');
        return w;
    };
    for (const auto& l : ch.levels) {   // the first-person mode's own version of a thin level
        if (l.crowd.empty()) continue;
        char name[32];
        std::string raw;
        level::Level lv;
        snprintf(name, sizeof name, "levels/%03d.dat", l.number);
        if (!level::Unpack(ch.files[name], raw, &lv, err)) { Log("extra creatures: %s", err); return 1; }
        for (const auto& [r, p] : l.crowd) { lv.records.push_back(r); if (r.path >= 0) lv.paths.push_back(p); }
        snprintf(name, sizeof name, "levels/fps%03d.dat", l.number);
        ch.files[name] = level::Pack(lv);
        snprintf(buf, sizeof buf, "%d: %zu more creatures for the first-person mode", l.number, l.crowd.size());
        Log("%s", buf);
    }
    for (auto& [path, data] : ch.files)
        if (!WriteFileAtomic(pathOf(path), data)) { Log("could not write %s", path); return 1; }
    for (auto& [path, data] : ch.pages)
        if (!WriteFileAtomic(pathOf(path), data)) { Log("could not write %s", path); return 1; }

    // chapter.txt, last: the ready marker the mod waits for.
    std::string txt;
    snprintf(buf, sizeof buf, "seed %08X\n", seed);
    txt += buf;
    if (hard) {
        snprintf(buf, sizeof buf, "hard %d\nversion %d\n", hardChapter, scit::random::HardVersionOf(hardChapter));
        txt += buf;
        if (!cut) txt += "crowd " + std::to_string(scit::random::kCrowdBuilder) + "\n";
    }
    std::string sections;
    for (auto& l : ch.levels)
        for (auto& s : l.sections) sections += (sections.empty() ? "" : ",") + s;
    txt += "sections " + sections + "\n";
    for (size_t i = 0; i < ch.levels.size(); ++i) {
        const auto& l = ch.levels[i];
        float stand[3];
        char base[32];
        snprintf(base, sizeof base, "levels/%03d.dat", l.number);
        if (levelgen::ExitStand(lib, ch.files[base], stand)) {
            snprintf(buf, sizeof buf, "exit %d %.2f %.2f %.2f\n", l.number, double(stand[0]), double(stand[1]), double(stand[2]));
            txt += buf;
        }
        if (hard && !cut) {   // v28: the way as it is walked, for the Time Attack target
            snprintf(buf, sizeof buf, "route %d %.0f\n", l.number, double(l.length));
            txt += buf;
        }
        if (i < rr.size()) {
            snprintf(buf, sizeof buf, "relit %d %d of %d pieces, %d pages, %d tiles swapped, %.0f ms\n", l.number, rr[i].changed, rr[i].pieces,
                     rr[i].pages, l.tilesSwapped, rr[i].ms);
            txt += buf;
        }
    }
    snprintf(buf, sizeof buf, "time %.0f ms\n", ms());
    txt += buf;
    txt += levelgen::Describe(ch);
    if (!WriteFileAtomic(staging + L"\\chapter.txt", txt)) { Log("could not write chapter.txt"); return 1; }
    Log("%s", "ready");
    if (g_log) fclose(g_log);
    return 0;
}
