// v8 game modes. See modes.hpp.
#include "gameplay/modes.hpp"
#include "gameplay/mode_math.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/bells.hpp"
#include "gameplay/fun.hpp"
#include "gameplay/team.hpp"
#include "gameplay/team_math.hpp"
#include "gameplay/lock_on.hpp"
#include "gameplay/random_chapter.hpp"
#include "gameplay/ghost.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/hazards.hpp"
#include "core/config.hpp"
#include "core/presets.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "menu/menu_files.hpp"
#include "menu/native_menu.hpp"
#include "random/level.hpp"
#include "random/hard_version.hpp"
#include <regex>
#include <set>
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

namespace scit::gameplay::modes {
namespace {

using diagnostics::LogLevel;
namespace mm = modemath;

const wchar_t* kNames[kModeCount + 1] = { L"Original Game", L"Creature Hunt", L"Full Hunt", L"Time Attack", L"Adventure", L"Nightmare", L"True Nightmare" };
const wchar_t* kGoals[kModeCount] = { L"Collect the presents and reach the exit.",
                                      L"Defeat every creature, with the sack (X / F) or by jumping on them.",
                                      L"Collect every present and defeat every creature.",
                                      L"Reach the exit as fast as you can. Ranks from D to S.",
                                      L"Hearts, lock-on and creatures that fight back. Find the heart pieces.",
                                      L"Experimental and very hard: fast creatures rush you. Dodge and parry." };

void Log(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "mode", "%s", buf);
}

// ---- level state ----
View g_view;
int g_ep = -1, g_lvl = -1;
void* g_levelPtr = nullptr;
bool g_started = false;          // the first in-level frame (start position read)
bool g_finished = false;
bool g_voided = false;           // v9: the level was skipped (Random chapter): no rank, no record
double g_finishAt = 0.0;
bool g_windowsLogged = false;
struct Exit { game::Vec3 pos; float radius; };
std::vector<Exit> g_exits;

// ---- records: <game>\scit-records.ini, "level_<ep>_<lvl>_<mode> = <rank> <time>" ----
std::wstring RecordsPath() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/")) + (core::kDefinitive ? core::CheckRun() ? L"\\santa-rosso-records.check.ini" : L"\\santa-rosso-records.ini" : L"\\scit-records.ini");
}
std::map<std::string, std::pair<int, double>> LoadRecords() {
    std::map<std::string, std::pair<int, double>> m;
    std::ifstream in(RecordsPath());
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (line.empty() || line[0] == '#' || line[0] == ';' || eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        while (!key.empty() && key.back() == ' ') key.pop_back();
        int r = -1;
        double t = 0.0;
        std::istringstream vs(line.substr(eq + 1));
        if (vs >> r >> t && r >= 0 && r <= 4) m[key] = { r, t };
    }
    return m;
}
void SaveRecords(const std::map<std::string, std::pair<int, double>>& m) {
    std::ofstream out(RecordsPath(), std::ios::trunc);
    out << "# SCIT HD Enhanced: best rank (0 S .. 4 D) and time (s) per level and game mode\n";
    for (const auto& [k, v] : m) out << k << " = " << v.first << " " << v.second << "\n";
}
std::string RecordKey(int mode) {
    char b[64];
    // v9: a Random chapter's levels are new every chapter, so their records go by the chapter's seed.
    if (g_ep == random_chapter::kEpisode && random_chapter::CurrentHard())   // v10: Hard chapters
        std::snprintf(b, sizeof b, "%s_%d_%d_%d", scit::random::RecordName(random_chapter::CurrentHard()), random_chapter::CurrentHard(), g_lvl, mode);
    else if (g_ep == random_chapter::kEpisode && random_chapter::Seed())
        std::snprintf(b, sizeof b, "random_%08X_%d_%d", random_chapter::Seed(), g_lvl, mode);
    else
        std::snprintf(b, sizeof b, "level_%d_%d_%d", g_ep, g_lvl, mode);
    return b;
}
// v93: a ghost goes with the layout it was run on. A plan chapter's levels change with its plans (HardVersionOf), so
// its ghost file names the layout: a ghost from before a change is not raced (the next finished run becomes the ghost).
// Best times and ranks stay by level.
std::string GhostKey(int mode) {
    std::string k = RecordKey(mode);
    if (g_ep == random_chapter::kEpisode && random_chapter::CurrentHard()) {
        char b[16];
        std::snprintf(b, sizeof b, "_l%08X", unsigned(scit::random::HardVersionOf(random_chapter::CurrentHard())));
        k += b;
    }
    return k;
}

// ---- medals: <game>\scit-medals.ini, "level_<ep>_<lvl> = <medals> <best time> <target>" ----
std::wstring MedalsPath() {
    std::wstring p = RecordsPath();
    return p.substr(0, p.find_last_of(L'\\') + 1) + (core::kDefinitive ? core::CheckRun() ? L"santa-rosso-medals.check.ini" : L"santa-rosso-medals.ini" : L"scit-medals.ini");
}
std::map<std::string, Medals> g_medals;
bool g_medalsRead = false;
void ReadMedals() {
    if (g_medalsRead) return;
    g_medalsRead = true;
    std::ifstream in(MedalsPath());
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find(" = ");
        if (line.empty() || line[0] == '#' || eq == std::string::npos) continue;
        Medals m;
        std::istringstream vs(line.substr(eq + 3));
        if (vs >> m.won >> m.best >> m.target) { m.won &= kAllMedals; g_medals[line.substr(0, eq)] = m; }
    }
    // The records there were before: a level with one was finished, and an S says all of what that mode was about.
    for (const auto& [k, v] : LoadRecords()) {
        const size_t at = k.find_last_of('_');
        if (at == std::string::npos || k.rfind("random", 0) == 0) continue;
        const int mode = std::atoi(k.c_str() + at + 1);
        Medals& m = g_medals[k.substr(0, at)];
        m.won |= kFinished;
        if (v.first == 0) m.won |= mode == 0 ? kPresents : mode == 1 ? kCreatures : mode == 3 ? kInTime : kPresents | kCreatures;
        if (v.second > 0 && (m.best <= 0 || v.second < m.best)) m.best = v.second;
    }
}
void WriteMedals() {
    std::ofstream out(MedalsPath(), std::ios::trunc);
    out << "# SCIT HD Enhanced: medals (1 finished, 2 all presents, 4 all creatures, 8 in time), best time and target time (s) per level\n";
    for (const auto& [k, m] : g_medals) out << k << " = " << m.won << " " << m.best << " " << m.target << "\n";
}
std::string MedalKey() {   // the level being played; empty: none that keeps medals
    std::string k = RecordKey(0);
    return k.rfind("random", 0) == 0 ? std::string() : k.substr(0, k.find_last_of('_'));
}
void KnowTarget(double target) {
    const std::string k = MedalKey();
    if (k.empty() || target <= 0) return;
    ReadMedals();
    Medals& m = g_medals[k];
    if (std::fabs(m.target - target) < 0.5) return;
    m.target = target;
    WriteMedals();
}
void WinMedals(const View& v) {
    const std::string k = MedalKey();
    if (k.empty()) return;
    ReadMedals();
    Medals& m = g_medals[k];
    m.won |= kFinished;
    if (v.presents_found >= v.presents_total) m.won |= kPresents;
    if (v.creatures_defeated >= v.creatures_total) m.won |= kCreatures;
    if (v.target > 0 && v.time <= v.target) m.won |= kInTime;
    if (m.best <= 0 || v.time < m.best) m.best = v.time;
    WriteMedals();
}

int BestOf(int hard, int episode, int level, int mode) {
    char b[64];
    if (hard) std::snprintf(b, sizeof b, "%s_%d_%d_%d", scit::random::RecordName(hard), hard, level, mode);
    else std::snprintf(b, sizeof b, "level_%d_%d_%d", episode, level, mode);
    const auto rec = LoadRecords();
    const auto it = rec.find(b);
    return it == rec.end() ? -1 : it->second.first;
}

// ---- counting ----
void Count(int& pTotal, int& pFound, int& cTotal, int& cDone) {
    pTotal = pFound = cTotal = cDone = 0;
    for (int i = 0; i < 3; ++i) g_view.colour_total[i] = g_view.colour_found[i] = 0;
    game::ForEachElement([&](const game::Element& e) {
        if (e.flags & 2) return true;   // inactive
        if (e.behaviour == game::kBehaviourPresent) {
            ++pTotal;
            if (e.flags & 1) ++pFound;
            uint32_t variant = 0;
            game::ReadU32(e.type + game::kTypeMisc, variant);
            variant = std::min<uint32_t>(variant, 2);
            ++g_view.colour_total[variant];
            if (e.flags & 1) ++g_view.colour_found[variant];
        } else if (game::IsCreatureBehaviour(e.behaviour)) {
            if (game::IsCreatureType(e.type)) {
                ++cTotal;
                if (e.flags & 1) ++cDone;
            }
        }
        return true;
    });
}

// v10: the exits of a level from its file. The game's elements carry no exit behaviour in the original
// levels (none with behaviour 8), so Time Attack never ranked there; the level file names them: elements
// of class Exit in settings/elements.txt ("Platform_Exit", trigger radius 1.35 at scaling 2.8).
bool ReadGameFile(const std::string& name, std::string& out) {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    std::wstring loose = dir + L"\\bin_win32\\" + std::wstring(name.begin(), name.end());
    std::replace(loose.begin(), loose.end(), L'/', L'\\');
    std::ifstream f(loose, std::ios::binary);
    if (f) { std::ostringstream ss; ss << f.rdbuf(); out = ss.str(); return true; }
    for (const wchar_t* pak : { L"data_win32.pak", L"data_assets_win32.pak" })
        if (menu::PakReadFile(dir + L"\\" + pak, name, out)) return true;
    return false;
}
bool ExitsFromFile(int ep, int lvl, std::vector<game::Vec3>& out, float& radius) {
    static std::map<uint32_t, float> exitIds;   // element id -> trigger radius (scaled)
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        std::string text;
        if (ReadGameFile("settings/elements.txt", text)) {
            static const std::regex head(R"(Element\s*\(\s*(\d+)\s*,\s*\"[^\"]+\"\s*,\s*Exit\s*\)\s*\{([^}]*)\})");
            static const std::regex rad(R"(Radius\s+(-?[0-9.]+))"), scal(R"(Scaling\s+(-?[0-9.]+))");
            for (std::sregex_iterator it(text.begin(), text.end(), head), end; it != end; ++it) {
                const std::string body = (*it)[2];
                std::smatch m;
                float r = 1.35f, sc = 1.f;
                if (std::regex_search(body, m, rad)) r = std::stof(m[1]);
                if (std::regex_search(body, m, scal)) sc = std::stof(m[1]);
                exitIds[uint32_t(std::stoul((*it)[1]))] = r * sc;
            }
        }
        Log("exit element types in settings/elements.txt: %zu", exitIds.size());
    }
    if (exitIds.empty()) return false;
    char name[32];
    std::snprintf(name, sizeof name, "levels/%03d.dat", ep * 100 + lvl);
    std::string dat, raw, err;
    level::Level lv;
    if (!ReadGameFile(name, dat) || !level::Unpack(dat, raw, &lv, err)) return false;
    for (const auto& r : lv.records) {
        auto it = r.kind == 1 ? exitIds.find(r.element) : exitIds.end();
        if (it == exitIds.end()) continue;
        out.push_back(game::Vec3{ r.a.x, r.a.y, r.a.z });
        radius = it->second;
    }
    return !out.empty();
}

// A new level: its exits and (Time Attack) the route target from where Santa starts.
void StartLevel(const core::ModConfig& c, const game::Vec3& start) {
    g_exits.clear();
    std::vector<mm::P> cps, exits;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourExit) {
            float rad = 1.f;
            game::ReadF(e.type + game::kTypeSphereRadius, rad);
            g_exits.push_back({ e.pos, std::clamp(rad, 0.5f, 6.f) });
            exits.push_back({ e.pos.x, e.pos.y, e.pos.z });
        } else if (e.behaviour == game::kBehaviourSavepoint) {
            cps.push_back({ e.pos.x, e.pos.y, e.pos.z });
        }
        return true;
    });
    if (g_exits.empty()) {
        // v9: a Random level's exit as the generator placed it.
        float x[3];
        std::vector<game::Vec3> fromFile;
        float radius = 2.f;
        if (g_ep == random_chapter::kEpisode && random_chapter::ExitOf(g_lvl, x)) {
            g_exits.push_back({ game::Vec3{ x[0], x[1], x[2] }, 2.0f });
            exits.push_back({ x[0], x[1], x[2] });
        } else if (ExitsFromFile(g_ep, g_lvl, fromFile, radius)) {
            for (const auto& p : fromFile) {
                g_exits.push_back({ p, std::clamp(radius, 1.f, 5.f) });
                exits.push_back({ p.x, p.y, p.z });
            }
        } else {
            // Diagnostics: which behaviours the level's elements have (the Exit one is expected to be 8).
            std::map<uint32_t, int> seen;
            game::ForEachElement([&](const game::Element& e) { ++seen[e.behaviour]; return true; });
            std::string list;
            for (auto& [b, n] : seen) list += std::to_string(b) + "x" + std::to_string(n) + " ";
            Log("level %d-%d: no exit element found; behaviours seen: %s", g_ep, g_lvl, list.c_str());
        }
    }
    float route = mm::RouteLength({ start.x, start.y, start.z }, cps, exits);
    // v28: straight lines between checkpoints are far too short for a way that winds around a tower.
    if (g_ep == random_chapter::kEpisode) route = std::max(route, random_chapter::RouteOf(g_lvl));
    g_view.target = mm::TargetTime(route, std::clamp(c.ta_target_factor, 0.5f, 2.0f));
    Log("level %d-%d: %zu exit(s), %zu checkpoint(s), route %.0f m, Time Attack target %s", g_ep, g_lvl, g_exits.size(),
        cps.size(), double(route), mm::FormatTime(g_view.target).c_str());
}

// v37: Santa touched the exit: the game's own flag, set by the exit element and cleared when a level starts. Before, the
// mod ended the run as soon as he came near, so a present on the exit itself was missing from the rank.
constexpr uint32_t kWorldFinished = 0x1C4;
bool g_flagWasOff = false;       // seen off in this level: what comes next is this level's finish
bool TouchedExit() {
    auto* w = static_cast<uint8_t*>(game::World());
    uint32_t v = 0;
    if (!w || !game::ReadU32(w + kWorldFinished, v)) return false;
    if ((v & 0xFF) == 0) { g_flagWasOff = true; return false; }
    return g_flagWasOff;
}

bool ExitNear(const float feet[3], float exitPos[3]) {
    for (const Exit& x : g_exits) {
        const float dx = feet[0] - x.pos.x, dz = feet[2] - x.pos.z, dy = feet[1] - x.pos.y;
        if (dx * dx + dz * dz <= (x.radius + 0.6f) * (x.radius + 0.6f) && std::fabs(dy) <= x.radius + 2.5f) {
            exitPos[0] = x.pos.x; exitPos[1] = x.pos.y; exitPos[2] = x.pos.z;
            return true;
        }
    }
    return false;
}

void Finish(int mode) {
    g_finished = true;
    g_finishAt = GetTickCount64() / 1000.0;
    View& v = g_view;
    if (coop::Active() && coop::TeamNow().rules.team && coop::TeamNow().rules.rank) {   // v18: shown, never saved
        const float share = v.presents_total > 0 ? float(v.presents_found) / float(v.presents_total) : 1.f;
        v.team_falls = coop::TeamNow().falls;
        v.rank = teamm::Rank(mm::RankFromShare(share), v.team_falls);
        v.result_time = v.time;
        v.results = true;
        ghost::End(false, false);
        Log("level %d-%d finished as a team: rank %s (presents %d/%d, both down %d times)", g_ep, g_lvl, mm::RankLetter(v.rank),
            v.presents_found, v.presents_total, v.team_falls);
        return;
    }
    if (g_voided) { v.results = false; ghost::End(false, false); Log("level %d-%d %s: no rank", g_ep, g_lvl, coop::Active() ? "played together" : "skipped"); return; }
    const float ps = v.presents_total > 0 ? float(v.presents_found) / float(v.presents_total) : 1.f;
    const float cs = v.creatures_total > 0 ? float(v.creatures_defeated) / float(v.creatures_total) : 1.f;
    switch (mode) {
    case 1: v.rank = mm::RankFromShare(cs); break;
    case 2:
    case 4:
    case 5:
    case kTrueNightmare: v.rank = mm::MixedRank(v.presents_found,v.presents_total,v.creatures_defeated,v.creatures_total); break;
    case 3: v.rank = mm::RankFromTime(v.time, v.target); break;
    default: v.rank = mm::RankFromShare(ps); break;
    }
    v.result_time = v.time;
    WinMedals(v);
    auto rec = LoadRecords();
    const std::string key = RecordKey(mode);
    const auto it = rec.find(key);
    const int oldRank = it == rec.end() ? -1 : it->second.first;
    const double oldTime = it == rec.end() ? 0.0 : it->second.second;
    v.new_best = mm::Better(v.rank, v.time, oldRank, oldTime);
    // v10: a faster Time Attack run becomes the level's ghost (time, not rank: the ghost is a pace).
    ghost::End(mode == 3 && (oldTime <= 0.0 || v.time < oldTime), mode == 3);
    if (v.new_best) {
        rec[key] = { v.rank, v.time };
        SaveRecords(rec);
        v.best_rank = v.rank;
        v.best_time = v.time;
    } else {
        v.best_rank = oldRank;
        v.best_time = oldTime;
    }
    v.results = true;
    Log("level %d-%d finished in %ls: rank %s, %s (presents %d/%d, creatures %d/%d)%s", g_ep, g_lvl, kNames[mode],
        mm::RankLetter(v.rank), mm::FormatTime(v.time).c_str(), v.presents_found, v.presents_total, v.creatures_defeated,
        v.creatures_total, v.new_best ? ", new best" : "");
}

} // namespace

bool NearestExit(const game::Vec3& from, game::Vec3& at, float& radius) {
    float best = 1e30f;
    for (const Exit& x : g_exits) {
        const float dx = x.pos.x - from.x, dy = x.pos.y - from.y, dz = x.pos.z - from.z, d = dx * dx + dy * dy + dz * dz;
        if (d < best) { best = d; at = x.pos; radius = x.radius; }
    }
    return best < 1e30f;
}
bool AtExitNow(const float feet[3], float exitPos[3]) { return ExitNear(feet, exitPos); }

const wchar_t* Name(int m) { return m >= 0 && m <= kModeCount ? kNames[m] : L"?"; }
const wchar_t* Goal(int m) { return m >= 0 && m < kModeCount ? kGoals[m] : L""; }

// v21: the goal and its rules only; the player's moves, animations and helpers stay as they are.
void Select(core::ModConfig& c, int mode) {
    c.game_mode = std::clamp(mode, 0, kModeCount - 1);
}

int RecordMode(const core::ModConfig& c) {
    const int m = std::clamp(c.game_mode, 0, kModeCount - 1);
    return m == 5 && c.nightmare_hit >= 2 ? kTrueNightmare : m;
}

void CountHere(View& v) {
    int pt = 0, pf = 0, ct = 0, cd = 0;
    Count(pt, pf, ct, cd);
    v = g_view;
    v.presents_total = pt; v.presents_found = pf; v.creatures_total = ct; v.creatures_defeated = cd;
}

void Frame(const core::ModConfig& c, double dt) {
    // v11: playing together is the game's own mode (Story), without ranks or records (presents are shared).
    const bool together = coop::Active();
    const int mode = together ? 0 : RecordMode(c);
    g_view.mode = mode;
    if (!game::Ready() || !game::InLevel()) {
        if (g_started && !g_finished && TouchedExit()) {   // the game can leave the level in the frame that finishes it
            int pt = 0, pf = 0, ct = 0, cd = 0;
            Count(pt, pf, ct, cd);
            if (pt == g_view.presents_total) g_view.presents_found = std::max(pf, g_view.presents_found);
            if (ct == g_view.creatures_total) g_view.creatures_defeated = std::max(cd, g_view.creatures_defeated);
            Finish(mode);
        }
        g_started = g_flagWasOff = false;
        g_ep = g_lvl = -1;
        g_levelPtr = nullptr;
        ghost::Clear();
        adventure::Leave();
        bells::Leave();
        creature_ai::Leave();
        fun::Frame(c, false, 0);
        // The results stay up a while if the game leaves the level for its own results screen.
        const bool keep = g_view.results && GetTickCount64() / 1000.0 - g_finishAt < 20.0;
        if (!keep) g_view = View{};
        g_view.mode = mode;
        g_view.active = false;
        return;
    }
    int e = 0, l = 0;
    void* lvl = game::Level();
    if (!game::SessionLevel(e, l)) return;
    static uint32_t s_run = 0;
    const bool fresh = e != g_ep || l != g_lvl || lvl != g_levelPtr || s_run != game::LevelRuns();
    if (fresh) {   // a new level, or the same one started again
        g_ep = e;
        g_lvl = l;
        g_levelPtr = lvl;
        s_run = game::LevelRuns();
        g_view = View{};
        g_view.mode = mode;
        g_started = false;
        g_finished = false;
        g_flagWasOff = false;
        g_voided = false;
    }
    if (together) g_voided = true;
    game::Vec3 feet{};
    const bool havePos = game::GetPos(feet);
    if (!g_started && havePos) {
        g_started = true;
        StartLevel(c, feet);
        KnowTarget(g_view.target);
        if (mode == 3) ghost::Begin(GhostKey(mode), c.ta_ghost);   // v10: Time Attack records the run
        else ghost::Clear();
    }
    Count(g_view.presents_total, g_view.presents_found, g_view.creatures_total, g_view.creatures_defeated);
    adventure::Frame(fresh, e, l);
    bells::Frame(fresh);
    creature_ai::Frame(fresh, game::Paused() || menu::IsOpen(), dt);
    hazards::Frame(fresh, game::Paused() || menu::IsOpen(), dt);   // v73
    fun::Frame(c, true, g_view.presents_found);
    const bool paused = game::Paused() || menu::IsOpen();
    if (!g_finished) {
        if (!paused && dt > 0.0 && dt < 1.0) g_view.time += dt;
        if (mode == 3 && g_started && havePos && !paused) ghost::Sample(g_view.time, feet);
        if (g_started && TouchedExit()) Finish(mode);
    }
    // Once per session: which desk windows the game shows on its results screen (ENGINE_NOTES).
    if (g_finished && !g_windowsLogged && GetTickCount64() / 1000.0 - g_finishAt > 1.5) {
        g_windowsLogged = true;
        std::string shown;
        for (uint32_t off = 0x2A0; off <= 0x2E0; off += 4)
            if (game::WindowVisible(off)) { char b[16]; std::snprintf(b, sizeof b, " 0x%X", off); shown += b; }
        Log("windows shown after the exit:%s", shown.empty() ? " none" : shown.c_str());
    }
    g_view.active = mode != 0 && !g_finished;
}

Medals MedalsOf(int hard, int episode, int level) {
    ReadMedals();
    char b[48];
    std::snprintf(b, sizeof b, "%s_%d_%d", hard ? scit::random::RecordName(hard) : "level", hard ? hard : episode, level);
    const auto it = g_medals.find(b);
    return it == g_medals.end() ? Medals{} : it->second;
}
int BestRank(int hard, int episode, int level, int mode) { return BestOf(hard, episode, level, mode); }
void VoidRun() { g_voided = true; }

View Get() {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=modehud / results.
    static const int preview = [] {
        char buf[32]{};
        if (!GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf)) return 0;
        if (strstr(buf, "adventure")) return 3;
        return strstr(buf, "modehud") ? 1 : (strstr(buf, "results") ? 2 : 0);
    }();
    if (preview) {
        View v;
        v.mode = preview == 1 ? 3 : preview == 3 ? 4 : 2;
        v.active = preview == 1 || preview == 3;
        v.presents_total = 30; v.presents_found = 27;
        v.creatures_total = 12; v.creatures_defeated = preview == 3 && !strstr(GetCommandLineA(), "hudfull") ? 5 : 12;
        v.time = 74.3; v.target = 68.0;
        v.results = preview == 2;
        v.rank = 1; v.result_time = 101.6;
        v.best_rank = 1; v.best_time = 101.6; v.new_best = true;
        return v;
    }
    return g_view;
}

} // namespace scit::gameplay::modes
