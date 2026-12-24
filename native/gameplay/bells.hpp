#pragma once
// Bells: what takes a hit for Santa in the levels (config bells: 0 none, 1 some to find, 2 one at the start as well). Some of the presents off
// the way hide one. A hit rings a bell away and does nothing else to him: no throw, his jump goes on. A fall is still a fall.
#include "game/game_api.hpp"

#include <vector>

namespace scit::gameplay::bells {

constexpr int kMost = 3, kHidden = 3;       // carried at once; hidden in a level
constexpr double kSafe = 1.6;               // s after a hit in which nothing hurts him
std::vector<int> Pick(int presents);        // which of so many presents hide a bell: spread over the level (pure, for the tests)

bool On();
void Frame(bool newLevel);                  // game thread, in a level
void Leave();
inline bool endless = false;                // developer check: a hit rings a bell and costs none
bool Absorb();                              // a hit: true = a bell took it, or he is still safe from the last one

struct View { bool show = false; int bells = 0, left = 0; float rang = 100.f, found = 100.f; };   // left: still hidden here; s since a hit, since one was found
View Get();

} // namespace scit::gameplay::bells
