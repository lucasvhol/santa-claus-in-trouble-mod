#pragma once
// Graphics: Original / HD (the Definitive edition). Every level is there twice: as its game came, and in the other look (importer/looks.cpp:
// Santa's with the pieces of 2002 and 2005, Rosso's with the HD game's in spring colours). Only pictures differ: a level has the same
// pieces in the same places. Which one a level gets is decided when the game opens its files.
#include <cstdint>
#include <string>
namespace scit::gameplay::looks {
void Install();                 // once, at start
bool Here(bool rosso);          // the other look of Santa's or Rosso's levels is there
bool Swapped();                 // the level shown has the other look
bool Old();                     // the level shown looks as its game did when it was new
int TypeStep();                 // what the numbers of the pieces of the level's look have more than the usual ones (0: nothing)
// "...\\bin_win32\\levels\\201.dat": true, 201, the folder above "levels" with its slash, and ".dat" (.lmd, .txt).
bool LevelFile(const std::wstring& path, int& level, std::wstring& above, std::wstring& ending);
// The light page a level asks for by its number ("lmaps_201_00") under the name it has in this look. False: as it is.
bool Page(const char* name, uint32_t length, char out[16]);
}
