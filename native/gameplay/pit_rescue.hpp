#pragma once
// v17.1 pit rescue: Santa is put back on the last safe ground instead of dying in a pit. The game kills him
// below the height at world +0x170 (0x426AA7); just above it the mod catches him. Safe ground = solid, flat
// level geometry all around his feet (rays, only from inside his controller's move), not a moving board, and
// nothing that hurts close by. Not in Time Attack. In the Adventure mode a pit costs a heart.
#include "game/game_api.hpp"

namespace scit::gameplay::pit {

void GroundStep(void* controller, const game::Vec3& feet);   // a physics step standing on the ground, no board
bool Frame(bool airborne);                                   // game thread, while playing: true = just rescued
bool LastSafe(game::Vec3& at, float& yaw);                   // v18: the last safe ground in this level
// The pause menu's Back to Checkpoint: the game itself lets Santa fall, as into a pit: a life, and back to its last checkpoint.
void FallNow();
void Step();                                                 // every update of a level, before the game looks how deep he is
void StartFade();
float Fade();                                                // black over the screen, 1 .. 0

} // namespace scit::gameplay::pit
