#pragma once
// v102 Blizzard: the pictures of the creatures' attacks. The game has fine ones of its own (flames, puffs, snow thrown
// up, sparkles, the star portal), and none of them was used. They are read from the player's files when the mode starts,
// on a second thread, and laid on one sheet, with a few painted here (rime, the raven's shadow, a feather). One sheet and
// one way of mixing it in, so all of a fight's soft things are one draw, back to front.
#include <cstdint>
#include <vector>

namespace scit::shooter::afx {

constexpr int kSheetW = 2048, kSheetH = 1024, kSheetLevels = 5;   // further copies would run its pictures together

enum class Pic : int {
    Soft,                                             // a round glow
    Glint,                                            // the game's four-pointed sparkle
    BurstA, BurstB, SprayA, SprayB,                   // snow thrown up; snow falling off
    Rings,                                            // thin rings of light
    Scorch,                                           // burnt ground
    FlakeA, FlakeB,                                   // small snowflakes
    Portal,                                           // the star portal of its exits
    Shade,                                            // a round shadow
    Frost, Rime,                                      // a snowflake of ice on the ground with a torn edge; the edge alone
    Flake,                                            // the blue mark: a cut snowflake with a dark rim
    Warn,                                             // a scratched warm ring
    Raven, Feather,
    DentSnow, DentStone, DentWood, DentIce,           // v104: where a shot went in
    Streak, Paper,                                    // a soft band, along u; a plain scrap
    Count
};
struct Rect { float u0, v0, u1, v1; };
Rect Of(Pic p);
constexpr int kFlames = 20, kBlazes = 25, kPuffs = 22;
Rect Flame(int frame);                                // one flame that comes up and dies
Rect Blaze(int frame);                                // a ball of fire
Rect Puff(int frame);                                 // smoke or powder that thins out

// How large a ring of Frost, Rime and Warn is within its picture (1: it touches the sides).
constexpr float kRing = 0.88f;

// The whole sheet with its smaller copies, BGRA, its colours already times its alpha. False: the game's pictures can't be read.
bool MakeSheet(std::vector<uint32_t> (&levels)[kSheetLevels]);

// How it gets to the graphics card: Prepare reads it ahead on a second thread (call it every picture), Take gives it away
// once, Placed says whether the card has it now. Ready: it has, so the attacks are drawn with it.
void Prepare();
bool Take(std::vector<uint32_t> (&levels)[kSheetLevels]);
void Placed(bool there);
bool Ready();
void Forget();                                        // the device was made anew: it is wanted again

} // namespace scit::shooter::afx
