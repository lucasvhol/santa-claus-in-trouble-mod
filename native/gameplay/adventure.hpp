#pragma once
// v17.1 Adventure mode (game mode 4): hearts instead of instant death, a three-swing sack combo on creatures
// that take one to three hits, and heart pieces: the presents off the main trails. Rules in adventure_math.hpp.
// moves.cpp asks here about every touch and every swing (game thread); modes.cpp runs Frame. Co-op plays the
// Story rules, so it is off there.
#include <cstdint>

#include "game/game_api.hpp"

namespace scit::core { struct ModConfig; }

namespace scit::gameplay::adventure {

bool On();                                  // the mode is played right now

// Something that hurts touched Santa (the game's hit test said yes). True = no death; `knock` is set when he
// is to be pushed back (a heart was lost). `source` = the element's position.
bool Absorb(uint8_t* elem, const game::Vec3& feet, const game::Vec3& source, bool dashing, bool& knock, int hearts = 1);
// A creature was hit, in any mode: true = defeated (the caller marks it), false = it is stunned and stays. How many
// hits it takes: brain::Hits (creature_brain.hpp).
bool Strike(uint8_t* elem, const game::Vec3& at, int damage, bool twice = false, bool stuns = true);
int Worth(int damage, bool twice);          // v123: how many hits that is, without hearts
bool Count(uint8_t* elem, int hits, bool stuns);   // v123: the partner's Santa hit it. True: that was its last
void Stun(uint8_t* elem, double seconds);   // v17.2: it can't hurt Santa for a moment
bool Stunned(uint8_t* elem);
void HitsLeft(uint8_t* elem, int& left, int& total);
bool OnPit();                               // falling into a pit: true = a heart paid, bring him back

void Frame(bool newLevel, int episode, int level);   // from modes::Frame, in a level
void Leave();                               // not in a level

struct View {
    bool show = false;
    int hearts = 0, max = 0, pieces = 0;
    int pieces_left = 0;                    // heart pieces still in the level
    int pieces_total = 0;                   // v25: and all of them
    float hurt = 0.f;                       // 1 right after losing a heart .. 0
    const char* note = "";                  // "Heart piece", "New heart!", ...
    float note_age = 100.f;                 // s
};
View Get();

} // namespace scit::gameplay::adventure
