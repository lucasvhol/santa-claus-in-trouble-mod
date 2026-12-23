#pragma once
// Live camera: field of view, distance, height and smooth follow.
//
// The game draws with shaders, so the projection can't be changed at the D3D level. Instead the mod writes
// the camera's own settings object (the parsed global.txt), which Camera::Update (0x4241A0) reads every
// frame: `[[world+0x1B4]+0x1C]` CameraFOV +0xF8 (degrees), CameraPositionOffset +0x9C (vec3, (0, 3, -7)).
// The camera also keeps the FOV in radians at cam+0x24, so both are written.
//
// Smooth follow hooks Camera::Update's only call (E8 at 0x453B2E): for that call the player's position and
// yaw are swapped for smoothed copies (and the air time for 0, so the camera stops pitching in jumps), then
// put back right after.
#include "core/config.hpp"
#include <cstdint>

namespace scit::gameplay {

void LookMouse(float dy);  // mouse Y counts, for looking up and down
float CameraTurn();        // the free camera with tank controls: degrees it is turned from behind Santa (else 0)
// Around the game's keyboard scheme: hands the mouse to the camera, and keeps it from turning Santa while the free camera has it.
void CameraBeforeKeyboard(unsigned char* manager);
void CameraAfterKeyboard(unsigned char* manager);
void CameraFixOutput(uint32_t* out);   // after either scheme: the right stick turns the camera, not Santa
bool CameraHasMouse();     // its counts are wanted plain: the sensitivity is put on them later
void LookLevel();          // straight ahead again (the first-person view, after a restart)
float LookNow();           // degrees it is tilted by now

class CameraControl {
public:
    static CameraControl& Instance();

    void InstallHook();                          // startup, known build only
    void UpdateFrame(const core::ModConfig& cfg); // Present: writes the camera settings
    bool Found() const { return settings_ != nullptr; }

private:
    CameraControl() = default;
    bool Locate(unsigned char* s);

    unsigned char* settings_ = nullptr;
    unsigned char* rejected_ = nullptr;
    int fov_at_ = -1, offset_at_ = -1;
    float vanilla_fov_ = 100.f, vanilla_offset_[3] = { 0.f, 3.f, -7.f };
    bool written_ = false;
};

} // namespace scit::gameplay
