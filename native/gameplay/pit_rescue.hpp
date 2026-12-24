#pragma once
// v17.1 pit rescue: Santa is put back on the last safe ground instead of dying in a pit. The game kills him
// below the height at world +0x170 (0x426AA7); just above it the mod catches him. Safe ground = solid, flat
// level geometry all around his feet (rays, only from inside his controller's move), not a moving board, and
// nothing that hurts close by. Not in Time Attack. In the Adventure mode a pit costs a heart.
#include "game/game_api.hpp"

namespace scit::gameplay::pit {

void GroundStep(void* controller, const game::Vec3& feet);   // a physics step standing on the ground, no board
bool Frame(bool airborne);                                   // game thread, while playing: true = just rescued
bool Quiet(const game::Vec3& at);                             // v124: nothing that hurts stands near this place
bool LastSafe(game::Vec3& at, float& yaw);                   // v18: the last safe ground in this level
// The pause menu's Back to Checkpoint: the game itself lets Santa fall, as into a pit: a life, and back to its last checkpoint.
void FallNow();
void Step();                                                 // every update of a level, before the game looks how deep he is
// The game sets the deadly height once, when it starts: a level that names none (most of the originals, all of Rosso's) kept the one of the
// level played before it. After Home at Last (10 m) the lower floors of The Great Clockwork (2 m) were deadly. Now each level starts from the game's own.
void Install();
void Struck(const char* by);                                  // v120: ... or the mod itself is, with this
void Touched(const uint8_t* type, const float* pos);         // the game is about to hurt him with this
void Watch();                                                // every update of a level: a death goes to the log, with its place and cause
void StartFade();
float Fade();                                                // black over the screen, 1 .. 0

} // namespace scit::gameplay::pit
