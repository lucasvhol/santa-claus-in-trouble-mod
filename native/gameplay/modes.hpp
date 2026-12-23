#pragma once
// v8 game modes (v17.1: + Adventure, see adventure.hpp) on the game's own levels: Original Game (was Present Hunt), Creature Hunt, Full Hunt and Time
// Attack, each ranked S-D at the level's exit, with a best per level and mode in scit-records.ini.
// Game thread only (the frame update). Reads level elements and draws; it never changes the level.
#include <string>

#include "game/game_api.hpp"

namespace scit::core { struct ModConfig; }

namespace scit::gameplay::modes {

constexpr int kModeCount = 6;
constexpr int kTrueNightmare = kModeCount;   // v38: not a mode of its own, but its bests are
const wchar_t* Name(int mode);
const wchar_t* Goal(int mode);
// Selecting a mode in the menu: Time Attack also applies the Speedrunner style once, Adventure its own.
void Select(core::ModConfig& c, int mode);

struct View {
    int mode = 0;
    bool active = false;        // in a level, in a mode with a HUD
    int presents_total = 0, presents_found = 0;
    int creatures_total = 0, creatures_defeated = 0;
    int colour_total[3]{}, colour_found[3]{};   // the presents: purple, yellow, coloured
    double time = 0.0, target = 0.0;   // Time Attack: running time and the level's target (s)
    // results (at the exit, until the level is left)
    bool results = false;
    int rank = -1;
    double result_time = 0.0;
    int best_rank = -1;
    double best_time = 0.0;
    bool new_best = false;
    int team_falls = -1;        // v18: the team's rank (no record): times both were down, else -1
};

// The four medals of a level: what was ever done there, whatever the settings were (scit-medals.ini; what the records before them say counts too).
enum Medal { kFinished = 1, kPresents = 2, kCreatures = 4, kInTime = 8, kAllMedals = 15 };
struct Medals { int won = 0; double best = 0.0, target = 0.0; };   // s; 0: not known yet
Medals MedalsOf(int hard, int episode, int level);     // as BestRank's; read from the disk once and kept

int RecordMode(const core::ModConfig& c);   // the mode the bests go by
void Frame(const core::ModConfig& c, double dt);
View Get();
void CountHere(View& v);   // the presents and creatures of the level now: for the ten of 2002, that have no records
// v31: the best rank ever in this mode on a level (0 S .. 4 D), -1 = never finished. hard: the Hard chapter's id, or 0 and the episode.
int BestRank(int hard, int episode, int level, int mode);
// v9: this level's run gets no rank or record (it was skipped).
void VoidRun();
// v13 co-op: Santa (feet) stands in one of this level's exits; exitPos = its centre.
bool NearestExit(const game::Vec3& from, game::Vec3& at, float& radius);   // v18: near or not; radius = its trigger
bool AtExitNow(const float feet[3], float exitPos[3]);

} // namespace scit::gameplay::modes
