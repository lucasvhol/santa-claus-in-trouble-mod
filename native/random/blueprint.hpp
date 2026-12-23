#pragma once
// v27 Hard levels of their own: a level drawn as a plan (random/blueprints/*.inc) is turned into a real one.
//
// Units: x and z in cells of 3 m (the size of a floor tile), y in metres. One command a line, # starts a comment.
//   level <601..604> like <NNN> time <s> face <degrees> name <text>
//                                         the level whose settings and sky it takes; Santa starts at 0 0
//   base <stone|snow|iron|grass>          what floor, road and "stone" are made of from here on (snow stands on rock)
//   floor x z nx nz y [d<metres>] [ice]   tiles, x z = the first one; d = the wall below, that deep
//   road y x z x z ... [d<m>] [ice]       a path one tile wide along these corners
//   hop <stone|ice|pillar|snow|snowS|iceS|iceL|ground|groundS|treeS|tree|treeB> [d<m>] x z y  x z y ...   single places to
//                                         stand (the trees are cut trunks, 4.3 / 6.6 / 8.5 m wide)
//   log y x z x z                         a fallen trunk, narrow, straight from one cell to the other
//   spin <S|L|G> x z y                    a trunk that turns (6 / 9.3 / 24.5 m wide)
//   fan x z y                             three blades turning flat, 15 m across, to ride on
//   mill <n|e> x z y                      a windmill whose blades sweep over a path that runs north / east
//   push <e|n> x z y                      a block that shoves Santa east / north off this tile
//   ring x z nx nz <type> <from> <count> <stride> <y> <rise> [d<m>] [ccw]
//                                         places around a building (x z nx nz = its tiles), clockwise from its south-west corner
//   lift <S|L> x z y  x z y [once]        a moving platform; once = it doesn't go back and forth by itself
//   jump x z y                            a jump pad
//   trap <A|B> x z y                      a platform that flips over
//   exit x z y | save x z [y] | life x z [y]
//   a|b|c [@y] x z  x z ...               presents, 1 m above the highest floor there (@y: that isn't above y)
//   fill                                  the presents still missing (60 + 30 + 10), spread evenly over every place to stand
//   row <a|b|c> x z y  x z y  n           n presents along a line, 1 m above these heights
//   walk <creature> x z y  x z y ...      a creature walking up and down these points
//   foe <element> x z y <n|e|s|w>         a creature or hazard standing there
//   line <element> x z y  x z y           one moving straight between two points
//   prop <element> x z y [quarter turns]
//   rail <n|e|s|w> x z n y                a fence of n tiles along that side
//   sign <n|e|s|w> x z y
//   side ... endside                      what is between is only for Santa's new moves (checked with their reach)
//   lamps <0..1>                          v51: how often a lantern stands at an open side of the way, whatever the look
//   mixed                                 v50: narrow ways and wide places both (else a level with a look is mostly narrow)
//   open                                  uses full look dressing without narrow/wide corridor checks (e.g. vertical Towers)
//   look <bare|forest|clearing|street|roofs|yard|cave|ridge|works|home>
//                                         v30: what lies on and stands beside everything laid from here on, as in the originals.
//                                         With it, the scenery of "woods" stands on the height of the way beside it.
//   plat y x z n [e]                      n snowy slabs in a row, 2.5 m each and 4 m wide, going north (or east)
//   cap <A|B|C|D> x z y ...               v32: ice mushrooms to stand on, their tops at y (5 / 8 / 10 / 18 m wide)
//   tube y x z x z                        a frozen pipe, narrow and round, straight from one cell to the other
//   drum <n|e> <S|M|L|XL> x z y           a drum lying north / east that rolls; y = its top (9 / 15 m thin, 12 / 18 m thick)
//   hammer <n|e> x z y                    swings across a way that runs north / east over this floor
//   roof <house|tower> x z y turns        building with a 3 m snow landing at y
//   cog <n|e> <S|L> <L|R> x z y           vertical rotating cogwheel to ride/cross (y = center; S is east-west only)
//   swing <n|e> <1|2> x z y               pendulum ride-on platform (y = platform height; pivot hangs 23 m above)
//   ramp <n|e> x z y                      tilting seesaw bridge (y = flat top height)
//   mill3 <n|e> x z y                     three-blade vertical rotor sweeping over a path running north / east
//   drum_tree <n|e> x z y                 giant rotating barrel bridge (y = top height)
//   jumper <S|M|B|H|SS> x z y             jump pad variant (Small / Medium / Big / High / Super Small)
//   spike <dark|stump> x z y [n|e|s|w]    high-contrast dark spike hazard (easier to read on snow than ice spikes)
//   buffer x z y                          a piston that shoots up; place inside a gap of the way with wait tiles on both sides
//   stamp x z y                           a block that stamps on this tile
//   woods <seed> <trees> <houses> <y> [hills <n>] [vulcan <n>] [giants <n>]   scenery around it all, on a ground at height y
#include "random/levelgen.hpp"

namespace scit::random {

struct BlueprintReport {
    int number = 0;
    std::string name;
    int wide = -1;                           // v50, "mixed": % of the floor in places of 4 x 4 tiles and more
    int narrow = -1, nearby = 0;             // v30, with a look: % of the floor one or two tiles wide, scenery within 10 m of it
    int tiles = 0, walls = 0, records = 0, presents[3] = {}, creatures = 0, saves = 0;
    float length = 0;                        // m from the start to the exit, the shortest way
    std::vector<std::string> problems;       // empty = fine
    std::string route;                       // the places of the shortest way (for the designer)
};

// The plans of a Hard chapter (four levels) by its id (11-15, 21-25, 31-35, 41, 51-55), or empty when it has none yet.
std::string BlueprintOf(int id);
// Builds levels 601-604 from plans. False only when it can't be built; design mistakes are in the reports.
bool BuildBlueprints(const levelgen::ReadFn& read, const std::string& plans, levelgen::Chapter& out,
                     std::vector<BlueprintReport>& reports, std::string& err);

// v112 the Blizzard cut (blueprint_cut.inc): original levels with changes on top, for the first-person mode.
struct CutReport {
    int number = 0, from = 0;
    std::string name;
    int tiles = 0, retiled = 0, dropped = 0, moved = 0, put = 0, foes = 0, creatures = 0;
    std::vector<std::string> problems;       // empty = fine
};
bool BuildCuts(const levelgen::ReadFn& read, const std::string& plans, levelgen::Chapter& out, std::vector<CutReport>& reports,
               std::string& err);

} // namespace scit::random
