#pragma once
// Ported from the author's earlier santa-patcher project (patcher/levelgen.h), v9 Random chapter.
// Random chapter: four levels stitched from sections of the game's own levels (docs/levels.md).
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <vector>
#include "random/level.hpp"

namespace levelgen {

// Reads one file from the game data: data_win32.pak paths ("levels/201.dat", "settings/elements.txt")
// and data_assets_win32.pak meshes ("assets/tree.crf"); false if missing.
using ReadFn = std::function<bool(const std::string& path, std::string& out)>;

// A lightmap rectangle (0..1 in the page) whose dark texels are raised to its lit level, at least `floor`
// (0..255, green: the lightmaps keep the light in green).
struct Lift { float x = 0, y = 0, w = 0, h = 0; uint8_t floor = 0; };

struct LevelReport {
    int number = 0;                       // 601..604
    std::vector<std::string> sections;    // "203 s1" ...
    int presents = 0, checkpoints = 0, enemies = 0, records = 0, attempts = 0, lightPages = 0;
    int added = 0, dropped = 0;           // presents added to reach 100, pieces left out for overlaps
    int droppedSolid = 0, droppedCreatures = 0;   // of those: pieces with collision (may leave a baked shadow), creatures
    int rotationPieces = 0, rotationMisses = 0, fillers = 0;   // RandomRotation pieces, those not given their baked
                                                                // rotation, hidden pieces that use up unwanted rolls
    int lifted = 0;                       // lit pieces whose orphan shadows are lifted
    int signsTurned = 0, signsDropped = 0;   // arrow signs turned to this level's route / left out at joins
    int tilesSwapped = 0;                 // v9: cut-edge floor tiles swapped for their kit's closed variant
    int edgesOpen = 0;                    // v9: cut edges left open (no kit member fits)
    int routeChecks = 0, routeRejects = 0;    // walk checks while stitching, and how many failed
    bool routeOk = false;                 // start -> every checkpoint -> exit, on the finished level
    float walked = 0;                     // walking distance from the start to the exit, metres
    float deadZone = 0;                   // fall-death height written to the .txt
    int time = 0;                         // level time, seconds
    std::vector<int> chapters;            // chapters whose sections this level mixes
    std::vector<int> sourceLevels;        // levels of similar brightness it could take sections from
    std::vector<float> offsetY;           // height each section was moved by (source -> this level), metres
    std::vector<int> turns;               // quarter turns of each section
    int hops = 0;                         // joins that are a jump over a gap (the others meet edge to edge)
    int overlaps = 0;                     // audit: pieces that show and share space with another placement (must be 0)
    float fogShift = 0;                   // the fog band moved down by this much (lowest section move), metres
    float length = 0;                     // sum of the sections' walking lengths, metres
    std::vector<uint8_t> slotOf;          // section slot of every record (for maps)
    std::vector<std::pair<level::Record, level::Path>> crowd;     // creatures the first-person mode adds: levels/fps601.dat (random/blueprint_crowd.inc)
    std::vector<std::pair<int, int>> origin;   // (source level, source record) of every record; (0, -1) = added
};

struct Chapter {
    std::map<std::string, std::string> files;   // pak-style paths: levels/601.dat, .lmd, .txt
    // Lightmap pages to copy (destination, source), e.g. textures/lmaps_601_00.dds <- textures/lmaps_201_03.dds.
    // The game loads lmaps_<level>_<page> by its own level number and ignores the names in the .lmd.
    std::vector<std::pair<std::string, std::string>> textures;
    // Lightmap rectangles to lift per destination page (LiftShadows): pieces whose source level had
    // something above them that this level does not, so their baked shadow has nothing to come from.
    std::map<std::string, std::vector<Lift>> lifts;
    // v9: relit pages of the chapter's own (scit::random::Relighter): path -> DDS bytes. When filled,
    // textures and lifts above are empty and these are written instead.
    std::map<std::string, std::string> pages;
    std::vector<LevelReport> levels;
    uint32_t seed = 0;
    float sourceMs = 0;   // time the library took to read the source levels and learn their routes
    float buildMs = 0;    // time this chapter took to build
    int heldBack = 0;     // sections of the last runs held back (set by the mod)
};

// The 20 chapter levels read, their routes learned and cut into sections: the slow part (1-2 s), the
// same for every chapter, so it is done once (the mod loads it in the background at game start).
// Read-only after Load, so one Library can serve any number of BuildChapter calls.
class Library {
public:
    bool Load(const ReadFn& read, std::string& err);
    bool Loaded() const { return impl_ != nullptr; }
    float loadMs = 0;
    struct Impl;
    std::shared_ptr<Impl> impl_;
};

// Builds levels 601..604. Each level mixes sections from two or three chapters around a centre that
// rises with the level (chapter 1 for the first, chapter 5 for the last). Every level is checked to be
// walkable from start to exit; false (with err) if no such level could be made.
// avoid (optional): sections of the last runs ("102 s2"), used only if nothing else fits.
bool BuildChapter(const Library& lib, uint32_t seed, Chapter& out, std::string& err, const std::set<std::string>* avoid = nullptr);
bool BuildChapter(const ReadFn& read, uint32_t seed, Chapter& out, std::string& err);   // loads a Library first

std::string Describe(const Chapter& c);   // one line per level, for logs

// Applies the lifts to a lightmap page (DXT1 DDS, edited in place); false if the page is not DXT1.
bool LiftShadows(std::string& dds, const std::vector<Lift>& lifts);

// The top of the exit platform of a level file (x, y, z): where "Skip this Random level" puts Santa.
bool ExitStand(const Library& lib, const std::string& dat, float out[3]);

// Checks every section on its own (SantaLevelTool sections); bad = how many fail.
std::string CheckSections(const Library& lib, int* bad = nullptr);
// How the arrow signs' rotations were learned from the original levels (SantaLevelTool sections).
std::string SignReport(const Library& lib);
// v12: every hazard / moving piece of the originals and how it is placed (SantaLevelTool hazards).
std::string HazardSurvey(const Library& lib);
// Source facts: turning sense of quarter turns, backdrop-size pieces, pieces cut off at section edges.
std::string AuditSources(const Library& lib);

}  // namespace levelgen
