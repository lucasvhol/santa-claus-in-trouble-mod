// See world_camera.hpp.
#include "rendering/world_camera.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "rendering/camera_math.hpp"
#include "rendering/backdrop.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace scit::rendering::world_camera {
namespace {

using cammath::Mat;

bool g_have = false;
Mat g_proj{};                    // v83: its projection alone
Mat g_vp{};                      // from the game, of the frame being drawn
bool g_seen = false;             // the hook ran since the last frame end
int g_unseen = 1000;             // frames without it
bool g_haveObject = false;       // the fallback, from the camera object
float g_place[12]{};
float g_fov = 0.f;

template <class... A> void Log(const char* fmt, A... a) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "camera", fmt, a...);
}

using SetCameraFn = void(__thiscall*)(uint8_t* renderer, const float* place, float fov);
SetCameraFn g_setCamera = nullptr;

void __fastcall HookSetCamera(uint8_t* renderer, void*, const float* place, float fov) {
    backdrop::GameFrame();   // before the game's snow field and world are drawn
    g_setCamera(renderer, place, fov);
    Mat proj{};
    memcpy(proj.m, renderer + 0x34, sizeof proj.m);
    const Mat vp = cammath::Mul(cammath::View(place), proj);
    for (float f : vp.m) if (!std::isfinite(f)) return;
    g_vp = vp;
    g_proj = proj;
    g_have = g_seen = true;
}

bool ReadObject() {
    auto* world = static_cast<uint8_t*>(game::World());
    void* camV = nullptr;
    if (!game::InLevel() || !world || !game::ReadPtr(world + game::kWorldCamera, camV) || !camV) return false;
    auto* cam = static_cast<uint8_t*>(camV);
    float eye[3], at[3];
    for (int i = 0; i < 3; ++i)
        if (!game::ReadF(cam + 0x28 + i * 4, eye[i]) || !game::ReadF(cam + 0x34 + i * 4, at[i])) return false;
    return game::ReadF(cam + 0x24, g_fov) && g_fov > 0.1f && g_fov < 6.f && cammath::LookAt(eye, at, g_place);
}

} // namespace

void Install() {
    if (!game::Ready()) return;
    g_setCamera = game::Rva<std::remove_pointer_t<SetCameraFn>>(game::kRvaSetCamera);
    if (game::PatchCall(game::kRvaSetCameraCall, game::kRvaSetCamera, reinterpret_cast<void*>(&HookSetCamera)))
        Log("Renderer camera hooked (markers in the world)");
    else
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "camera", "Renderer camera call differs: markers use the camera object");
}

void OnFrameEnd() {
    g_unseen = g_seen ? 0 : g_unseen + 1;
    g_seen = false;
    if (g_unseen > 5) g_have = false;
    g_haveObject = ReadObject();
    // For the log, a few times a session: where Santa is on a 1920 x 1080 screen, by the game and worked out.
    static int frames = 0, lines = 0;
    game::Vec3 feet{};
    if (lines < 3 && g_haveObject && game::GetPos(feet) && ++frames % 300 == 0) {
        ++lines;
        const float p[3] = { feet.x, feet.y + 1.f, feet.z };
        float ax = -1.f, ay = -1.f, bx = -1.f, by = -1.f;
        if (g_have) cammath::ToScreen(g_vp, p, 1920.f, 1080.f, ax, ay, nullptr);
        cammath::ToScreen(cammath::Mul(cammath::View(g_place), cammath::Projection(g_fov, 16.f / 9.f)), p, 1920.f, 1080.f, bx, by, nullptr);
        Log("Santa on screen: %.0f %.0f from the renderer, %.0f %.0f worked out (16:9)", double(ax), double(ay), double(bx), double(by));
    }
}

bool Ready() { return g_have || g_haveObject; }

bool Project(const game::Vec3& p, float W, float H, float& x, float& y, bool* onScreen) {
    if (!Ready() || H <= 0.f) return false;
    const float at[3] = { p.x, p.y, p.z };
    return cammath::ToScreen(g_have ? g_vp : cammath::Mul(cammath::View(g_place), cammath::Projection(g_fov, W / H)), at, W, H, x, y, onScreen);
}

bool DepthTerms(float& a, float& b) {
    const float* m = g_proj.m;
    if (!g_have || std::fabs(m[15]) > 1e-4f || std::fabs(m[11]) < 1e-4f) return false;
    a = m[10] / m[11];
    b = m[14] / std::fabs(m[11]);
    return std::isfinite(a) && std::isfinite(b) && b != 0.f;
}
bool Angles(float& yaw, float& pitch, float& fov) {
    if (!g_have || std::abs(g_proj.m[5]) < 1e-5f) return false;
    fov = 2.f*std::atan(std::abs(g_proj.m[11]/g_proj.m[5]))*57.29578f;
    const float* m = g_vp.m;
    const float horizontal = std::hypot(m[3],m[11]);
    yaw = std::atan2(m[3],m[11])*57.29578f;
    pitch = std::atan2(m[7],horizontal)*57.29578f;
    return true;
}

bool ViewSpace(float aspect, float tanHalf, float (&m)[3][4]) {
    float a, b;
    return DepthTerms(a, b) && cammath::ViewSpace(g_vp, g_proj, aspect, tanHalf, m);
}

bool Ahead(const game::Vec3& p, float& ahead) {
    float a, b;
    if (!DepthTerms(a, b)) return false;
    const float w = p.x * g_vp.m[3] + p.y * g_vp.m[7] + p.z * g_vp.m[11] + g_vp.m[15];
    ahead = w / std::fabs(g_proj.m[11]);
    return std::isfinite(ahead);
}

} // namespace scit::rendering::world_camera
