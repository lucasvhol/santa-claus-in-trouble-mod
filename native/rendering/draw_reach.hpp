#pragma once
// What the game leaves out of the picture although it could be seen, put back in.
//
// The game keeps its level in columns of 6 x 6 m and draws a column when a box of 12 m round it is in the view. A mountain is up to
// 29 m wide: it went out of the picture while half of it was in view. It also leaves out whatever stands farther than 1.02 x the far
// plane (122 m) from the camera, by the piece's middle, where the near side of a mountain is only half in the fog (80 to 119 m). And
// creatures change to a coarser model 20 to 60 m away. See docs/ENGINE_NOTES.md, "What the game leaves out".
#include "rendering/backdrop_plan.hpp"

#include <vector>

namespace scit::rendering::draw_reach {

void Install();                                          // the two distances and the creatures' models
bool Far();                                              // pieces are drawn till they are wholly in the fog
void Level(std::vector<backdrop::plan::Column> columns); // the columns with pieces larger than the game's box (empty: none)
void Frame();                                            // before the game looks what is in the view

} // namespace scit::rendering::draw_reach
