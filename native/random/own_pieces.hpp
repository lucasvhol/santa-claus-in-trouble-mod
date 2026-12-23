#pragma once
// Pieces of our own (the Advent levels): lines for the game's lists settings/elements.txt and settings/physics.txt.
//
// The game reads both when it starts, after Direct3DCreate9 (0x53510, "World Data"), and takes a loose file in bin_win32 before the one
// in its archive. So the mod writes them there first (importer/own_models: the models and pictures are made there too), and everything
// that plans or lights levels reads the lists through With(). Rosso Rabbit's pieces have a block of their own in the same files:
// ours stands between two marks, so it can be renewed or taken out without touching the rest.
//
// Numbers: the game's own end at 402, Rosso Rabbit's begin at 500 (the Definitive edition's at 500 and 7000). Ours: 430-498
// (499 is Rosso beside Santa in the menu) and 2000-2099: 2000-2019 are the guests, from 2020 on the landmarks of The Long Way Home.
#include <string>

namespace scit::random::own {
// Who waits for him at his own house (door 25): creatures of the game that hurt nobody and are nobody's prey.
constexpr bool IsGuest(unsigned id) { return id >= 2000 && id < 2020; }
// Pieces that move by the rules of a creature but are none: logs that roll, icicles that come down, and the guests.
constexpr bool IsThing(unsigned id) { return id == 470 || id == 471 || id == 497 || IsGuest(id); }
constexpr int kVersion = 4;             // bump when a line below or a model of importer/own_models changes
extern const char* const kElements;
extern const char* const kPhysics;
std::string Without(const std::string& list);                      // the list with no block of ours in it
std::string With(const std::string& list, const char* block);      // the list with this one, at its end
} // namespace scit::random::own
