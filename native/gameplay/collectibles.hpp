#pragma once
// What lies about to be collected: the HD game's presents, Rosso's vegetables or his Easter eggs. The three kinds of each are pieces of
// the same sort, with the same reach and points (importer/rosso.cpp), and the game loads every model at its start: so any level can
// show any of them, and only the picture changes.
#include <cstdint>
namespace scit::gameplay::collectibles {
enum Family { kPresents, kVegetables, kEggs, kFamilies };
int FamilyOf(uint32_t id);      // of an element's number; -1: nothing to collect
uint32_t IdOf(int family, int variant);
void Frame();
int Now();                      // the family shown in this level
}
