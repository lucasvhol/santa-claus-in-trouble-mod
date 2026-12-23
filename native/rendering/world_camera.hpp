#pragma once
// v10: where the game's camera is and how it projects, so the overlay can draw things at places in the world
// (ghost, partner, lock-on). v19.2: taken from the game itself, at its only call of Renderer::SetCamera each
// frame (0x422F7F -> 0x4B7D90: the camera's place and FOV in, the finished projection at renderer+0x34).
// Earlier versions looked for the matrix among the shader uploads and often found none. Without the hook the
// same numbers are worked out from the camera object. Render thread.

namespace scit::game { struct Vec3; }

namespace scit::rendering::world_camera {

void Install();
void OnFrameEnd();   // once per frame, before Present

bool Ready();
// World point -> back-buffer pixel (W x H). False when unknown or behind the camera.
bool Project(const game::Vec3& p, float W, float H, float& x, float& y, bool* onScreen = nullptr);

// v83: how far ahead of the game's camera a place is (metres along its view), and what the game writes into its
// depth buffer for that: a + b / ahead. Only with the renderer's own camera (false otherwise).
bool Angles(float& yaw, float& pitch, float& fov);
bool Ahead(const game::Vec3& p, float& ahead);
bool DepthTerms(float& a, float& b);
// v102: the world in view space, for a picture that high and wide (cammath::ViewSpace).
bool ViewSpace(float aspect, float tanHalf, float (&m)[3][4]);

} // namespace scit::rendering::world_camera
