#pragma once
// The levels in another look (Graphics: Original / HD) are only in Santa + Rosso so far (scit-hd-enhanced, native/gameplay/looks.cpp).
// Here every level looks as its game has it; rendering/backdrop.cpp asks these two.
namespace scit::gameplay::looks {
inline bool Swapped() { return false; }   // the level shown has the other look
inline bool Old() { return false; }       // the level shown looks as its game did when it was new
}
