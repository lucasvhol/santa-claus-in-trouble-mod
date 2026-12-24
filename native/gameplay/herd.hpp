#pragma once
// v123: the creatures of a level belong to both players (docs/COOP.md "Creatures"). One that is after a player belongs to that player's game,
// which thinks for it and tells where it is; here it is then a puppet. On its path every creature walks by itself in both games, in step with
// the leader's. Hits, and what a creature does to the ground, are told. Game thread only.
#include "core/config.hpp"
#include "gameplay/herd_math.hpp"
#include "net/scit_coop.h"

#include <cstdint>
#include <string>
#include <vector>

namespace scit::gameplay::herd {

// How the creatures are now: this player's settings, or playing together the leader's.
core::CreatureSet Rules();
bool OwnAttacks();                                       // each kind's own attack on the ground (hazards.hpp)

// For coop.cpp.
void NewLevel();
void Forget();                                           // the level is gone: nothing of it is touched any more
const std::vector<ScBeast>& Mine();                      // those that are after this player
void Show(const ScBeast* list, uint32_t n);              // the partner's, now
const std::vector<ScWalk>& Walks(uint32_t only);         // how those on their paths walk; `only`: this one (kScNone: all)
void Put(const uint8_t* walks, uint32_t count, bool freed);
void Hear(const ScTell& t);
uint32_t IndexOf(const uint8_t* elem);                   // its place in the level's own list, the same in both games. kScNone: none

// For the rest of the mod. Alone all of these are nothing.
bool Shared();                                           // both are in this level: a creature is never sent home at once
uint32_t State(const uint8_t* elem);                     // What bits with kPuppet: the partner's game thinks for it. Else 0
inline bool Puppet(const uint8_t* elem) { return (State(elem) & kPuppet) != 0; }
bool Busy(const uint8_t* elem);                          // off its path, whoever it is after
float OwnSpeed(const uint8_t* elem, float speed);       // the one it goes at by itself, when `speed` was only to come in step with the partner's game
bool TakeOpen(const uint8_t* elem);                      // a puppet that was parried: once
void Quiet(const uint8_t* elem, float seconds);          // a puppet that was just hit or parried here: harmless until its own game has heard of it
void Tell(Told kind, const uint8_t* elem, const float at[3], float a = 0.f, float b = 0.f, float c = 0.f, float d = 0.f, float e = 0.f, float f = 0.f);
bool Lives(const uint8_t* elem);                         // a creature of this level that has not been beaten

std::string Sample();                                    // for the developer check: where the creatures are

} // namespace scit::gameplay::herd
