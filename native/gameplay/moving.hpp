#pragma once
// v122: the moving pieces of a level in co-op: read for the partner's game, put in step with it, and not thrown back to their start by one
// player's fall. Game thread only.
#include "gameplay/ride_math.hpp"
#include "net/scit_coop.h"

#include <cstdint>
#include <string>
#include <vector>

namespace scit::gameplay::moving {

void Install();
void Scan();                                            // a new level (or the same one again)
void Forget();
const std::vector<ScPiece>& Read(uint32_t only);        // how they stand: all of them (kScNone), or this one
void Apply(const uint8_t* pieces, uint32_t count);      // ScPieces, as they stand in the partner's game
void KeepUp(uint32_t index);                            // the partner stands on it: a platform that goes under a player goes here too
uint32_t Under(void* actor);                            // the piece this physics actor belongs to, kScNone
bool Drawn(uint32_t index, ride::Frame& out);           // where it is drawn now
std::string Sample();                                   // for the developer check: how the first of every kind stand
uint32_t Nearest(bool contact);                         // the same: the nearest platform to Santa, of those that go under a player or the others

} // namespace scit::gameplay::moving
