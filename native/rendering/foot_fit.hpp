#pragma once
// v22.1 "Feet on the ground": before each draw of Santa his legs are fitted to the floor under each boot
// (anim/foot_fit_math.hpp), and his bones are put back afterwards. Looks only: the game, its physics and the pose sent to
// a co-op partner know nothing of it. The floor comes from rays in Santa's physics step (game/scene_ray.hpp), cast under
// where the boots were in the last picture. Game thread = render thread.
#include <d3d9.h>

#include "anim/santa_skin.hpp"
#include "game/game_api.hpp"

#include <vector>

namespace scit::rendering::foot_fit {

// In Santa's controller move. on: he walks or stands on the floor and no move of the mod holds his body;
// level: what carries him is not part of the still level (a moving board): his boots stay flat.
void Step(void* controller, const game::Vec3& feet, float speed, bool on, bool level, float dt);
void OnFrameEnd();
// v125: the friend's pose, as they sent it, with both hands on a weapon (anim/hold_math.hpp); grip: where it is held, in the model's space.
bool HoldWeapon(std::vector<anim::skin::Bone34>& pose, float grip[3]);
void OnDeviceGone();
void BeforeDraw(IDirect3DDevice9* dev, INT base, UINT numVertices, UINT primCount);
void AfterDraw(IDirect3DDevice9* dev);

} // namespace scit::rendering::foot_fit
