#pragma once
// 3D analog movement (option "Movement: 3D analog"): the left stick / W A S D / arrow keys point where Santa
// should run, relative to the camera; the right stick / mouse turn the camera, which also swings back behind
// a running Santa. R3 / middle mouse puts the camera behind Santa.
//
// The game only knows tank controls (its control schemes report forward / back bits and turn amounts), so:
//  - the mod turns Santa itself (player yaw +0x1544, yaw velocity +0x1548 cleared) toward the stick direction;
//  - the game is told "forward" while the stick is pushed (out[0] bit 2) and nothing else, so its own run,
//    jump, air control, ice, footsteps and animations all apply (and so do Santa speed, dash and stomps);
//  - the camera hook hands Camera::Update the mod's camera yaw in place of Santa's.
// Yaw convention (from the exe): forward = (sin yaw, cos yaw); turning right raises the yaw (0x427D47).
#include <cstdint>

namespace scit::gameplay::analog {

bool Active();
void Frame();                        // once per game update (control-scheme hook)
void FixOutput(uint32_t* out);       // after each control scheme: forward only, no turning
bool CameraYaw(float& yaw);          // the camera's yaw while active
float SpeedScale();                  // 0.35..1: a partly tilted stick walks
void AddMouse(float dx);             // mouse X counts
// v17.2 lock-on: active as well while it is held, with classic movement too. Santa faces the creature, the stick
// moves him without turning, the right stick switches creature.
void StickWorld(float& x, float& z); // the left stick / keys as a world direction x tilt
void SwingBehind();                  // turns the camera behind Santa (like R3)
void ResetCamera();                  // e.g. after a checkpoint travel

} // namespace scit::gameplay::analog
