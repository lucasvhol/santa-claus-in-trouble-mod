#include "rendering/backdrop_math.hpp"
#include "rendering/home_party.hpp"
#include "rendering/backdrop_plan.hpp"
#include "performance/watchdog.hpp"
#include "gameplay/free_camera.hpp"
#include "gameplay/collectibles.hpp"
#include "gameplay/looks.hpp"
#include "importer/model.hpp"
#include "gameplay/hazard_models.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/snow_fx.hpp"
#include "anim/first_hands.hpp"
#include "core/weapon_view.hpp"
#include "gameplay/random_chapter.hpp"
#include "gameplay/safe_start.hpp"
#include "random/hard_themes.hpp"
#include "night/night_math.hpp"
#include "shooter/original_art.hpp"
#include "shooter/attack_art.hpp"
#include "shooter/attack_fx.hpp"
#include "shooter/surface.hpp"
#include "shooter/sfx.hpp"
#include "shooter/sfx_ceiling.hpp"
#include "shooter/duo_math.hpp"
#include "shooter/enemy_brain.hpp"
#include "shooter/fights.hpp"
#include "fight_sim.hpp"
#include "shooter/creature_pose.hpp"
#include "shooter/guard.hpp"
#include "shooter/shooter_math.hpp"
#include "shooter/view_mesh.hpp"
#include "menu/menu_files.hpp"
#include "rendering/banners.hpp"
#include "core/play_styles.hpp"
#include "menu/focus_grid.hpp"
#include "input/key_hold.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/measure.hpp"
#include "gameplay/creature_brain.hpp"
#include "gameplay/lock_math.hpp"
#include "gameplay/team_math.hpp"
#include "gameplay/modes.hpp"
#include <atomic>
#include <thread>
#include <functional>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>
#include "menu/native_menu.hpp"
#include "overlay/game_skin.hpp"
#include "overlay/game_font.hpp"
#include "gameplay/exp_math.hpp"
#include "anim/foot_fit_math.hpp"
#include "anim/hold_math.hpp"
#include "anim/life.hpp"
#include "anim/loco_state.hpp"
#include "anim/anim_data.hpp"
#include "core/presets.hpp"
#include "gameplay/mode_math.hpp"
#include "random/bake.hpp"
#include "random/level.hpp"
#include "random/mesh.hpp"
#include "random/pak_index.hpp"
#include "random/tiles.hpp"
#include "random/levelgen.hpp"
#include "random/blueprint.hpp"
#include "random/hard_version.hpp"
#include "random/own_pieces.hpp"
#include "importer/own_models.hpp"
#include "gameplay/ghost.hpp"
#include "gameplay/ride_math.hpp"
#include "gameplay/moving_math.hpp"
#include "gameplay/herd_math.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/strafe.hpp"
#include "rendering/shader_ahead.hpp"
#include "rendering/camera_math.hpp"
#include "gameplay/free_camera.hpp"
#include "net/scit_coop.h"
#include "audio/audio_config.hpp"
#include "audio/hall.hpp"
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"
#include "core/version_text.hpp"
#include "core/score_guard.hpp"
#include "installer/setup_core.hpp"
#include "installer/definitive_core.hpp"
#include "menu/level_stories.hpp"
#include "menu/title_case.hpp"
#include "net/local_link.hpp"
#include "anim/santa_skin.hpp"
#include "game/game_api.hpp"
#include <string>
#include <memory>
#include <windows.h>
#include <process.h>
#include <Xinput.h>
#include <cmath>
#include "core/aob_scanner.hpp"
#include "core/config.hpp"
#include "core/leaderboard_guard.hpp"
#include "core/choices.hpp"
#include "gameplay/bells.hpp"
#include "menu/front.hpp"
#include "core/version_detect.hpp"
#include "hooks/hook_manager.hpp"
#include "hooks/x86_disasm_min.hpp"
#include "input/controller_hooks.hpp"
#include "performance/frame_limiter.hpp"
#include "performance/pacer.hpp"
#include "rendering/render_manager.hpp"

#include <algorithm>
#include "menu/native_menu.hpp"
#include "menu/definitive_flow.hpp"
#include "importer/importer.hpp"
#include "overlay/garden_frame.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

int g_test_count = 0;
int g_failed = 0;     // v107: also those inside a helper, which only leave the helper

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_test_count;                                                          \
        if (!(cond)) {                                                           \
            ++g_failed;                                                          \
            std::fprintf(stderr, "FAIL at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1;                                                            \
        }                                                                        \
    } while (0)

volatile int g_dummy_bias = 10;

__declspec(noinline) int DummyTarget(int x) {
    return x + g_dummy_bias;
}

using DummyFn = int (*)(int);
DummyFn g_orig_dummy = nullptr;

// SCIT_GAME_DIR: a copy of the game that is not three folders above the tests. Without the game's files several groups test only a part.
void GivenGameDir(std::wstring& dir) {
    wchar_t given[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"SCIT_GAME_DIR", given, MAX_PATH)) dir = given;
}

int DummyDetour(int x) {
    return g_orig_dummy(x) + 100;
}

int TestAobAndAslr() {
    const uint8_t buf[] = {0x55, 0x8B, 0xEC, 0xF3, 0x0F, 0x10, 0x05, 0x11, 0x22, 0x33, 0x44, 0xC3};
    auto m1 = scit::core::AobScanner::ScanRange(buf, sizeof(buf), "F3 0F 10 05 ?? ?? ?? ??");
    CHECK(m1.size() == 1);
    CHECK(m1[0] == reinterpret_cast<uintptr_t>(buf + 3));

    scit::core::BuildInfo b;
    b.is_valid_pe32 = true;
    b.module_base = reinterpret_cast<uintptr_t>(buf);
    b.sections.push_back({".text", reinterpret_cast<uintptr_t>(buf), sizeof(buf), 0x60000020});
    scit::core::SignatureSpec spec{"test_sig", ".text", "F3 0F 10 05 ?? ?? ?? ??", 0, {0xF3, 0x0F}};
    auto res = scit::core::AobScanner::ScanModule(b, spec);
    CHECK(res.found && res.unique && res.validated);
    CHECK(res.rva == 3);
    return 0;
}

int TestConfigAndLeaderboard() {
    const char* toml =
        "[General]\nenabled = true\nunknown_key = 123\n"
        "[Display]\nwindow_mode = \"borderless\"\nvsync = \"off\"\n"
        "[Performance]\nfps_limit = 120\n"
        "[Camera]\nenabled = true\nfov_degrees = 110.0\n"
        "[Controls]\nenabled = true\nleft_stick_deadzone = 0.2\ninvert_camera_y = true\nkey_remaps = \"57:17\"\n"
        "[Gameplay]\nenabled = true\npresent_tracker = true\njump_buffering = false\n"
        "malformed_line_without_equals\n";

    auto parsed = scit::core::ParseConfigToml(toml);
    CHECK(parsed.had_parse_errors);
    CHECK(!parsed.warnings.empty());
    CHECK(parsed.config.window_mode == scit::core::WindowMode::Borderless);
    CHECK(parsed.config.vsync == scit::core::VSyncMode::Off);
    CHECK(parsed.config.fps_limit == 120);
    CHECK(parsed.config.camera_enabled == true);
    CHECK(parsed.config.controls_enabled == true);
    CHECK(parsed.config.key_remaps.size() == 1);

    // Camera + Controls + Present Tracker alone are leaderboard-clean
    auto lb = scit::core::EvaluateLeaderboardCompatibility(parsed.config);
    CHECK(lb.leaderboard_compatible == true);

    // Enabling jump buffering or practice mode marks leaderboard Restricted
    parsed.config.jump_buffering = true;
    auto lb2 = scit::core::EvaluateLeaderboardCompatibility(parsed.config);
    CHECK(lb2.leaderboard_compatible == false);

    auto ser = scit::core::SerializeConfigToml(parsed.config);
    CHECK(ser.find("window_mode = \"borderless\"") != std::string::npos);
    CHECK(ser.find("key_remaps = \"57:17\"") != std::string::npos);

    // New v2 keys survive a save / load, and out-of-range values are clamped.
    {
        scit::core::ModConfig c2;
        c2.santa_speed = 1.3f;
        c2.camera_distance = 1.2f;
        c2.camera_height = 0.8f;
        c2.camera_smoothing = 0.33f;
        c2.first_person = true;
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c2));
        CHECK(std::fabs(back.config.santa_speed - 1.3f) < 1e-4f);
        CHECK(std::fabs(back.config.camera_distance - 1.2f) < 1e-4f);
        CHECK(std::fabs(back.config.camera_height - 0.8f) < 1e-4f);
        CHECK(std::fabs(back.config.camera_smoothing - 0.33f) < 1e-4f);
        CHECK(back.config.first_person && !scit::core::ModConfig{}.first_person);
        for (int i = 0; i < scit::core::presets::Count(); ++i) { auto c3 = c2; scit::core::presets::Apply(c3, i); CHECK(!c3.first_person); }   // a preset sets everything
        {   // the first-person hands: a clip with nothing in it leaves the arm at its place; the right hand is the left one in a mirror
            namespace fh = scit::anim::hands;
            fh::Rig r;
            const char* names[] = { "Bip01Spine1", "Bip01LUpperArm", "Bip01LForearm", "Bip01LHand", "Bip01RUpperArm" };
            const int parents[] = { -1, 0, 1, 2, 0 };
            for (int i = 0; i < 5; ++i) { r.bones.push_back({ uint32_t(i + 1), parents[i], names[i] }); r.inverse.push_back({ 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }); }
            CHECK(fh::Prepare(r) && r.upper == 1 && !r.arm[0] && r.arm[1] && r.arm[3] && !r.arm[4]);
            const fh::Place at;
            const auto left = fh::Pose(r, {}, at, false), right = fh::Pose(r, {}, at, true);
            CHECK(left.size() == 5 && std::fabs(left[3].r[0][3] - at.x) < 1e-4f && std::fabs(left[3].r[1][3] - at.y) < 1e-4f && std::fabs(left[3].r[2][3] - at.z) < 1e-4f);
            for (size_t b = 0; b < 5; ++b)
                for (int i = 0; i < 3; ++i) for (int j = 0; j < 4; ++j) CHECK(std::fabs(right[b].r[i][j] - (i ? 1.f : -1.f) * left[b].r[i][j]) < 1e-4f);
            CHECK(std::fabs(left[0].r[0][0] - left[1].r[0][0]) < 1e-6f);   // what is no arm goes with the upper arm
            scit::anim::skin::SkinPart p;
            p.bone = { { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 0, 1, 0, 0 } };
            p.weight = { { 255, 0, 0, 0 }, { 255, 0, 0, 0 }, { 255, 0, 0, 0 }, { 200, 55, 0, 0 } };
            p.index = { 0, 1, 2, 1, 2, 3 };
            CHECK(fh::Triangles(r, p) == (std::vector<uint16_t>{ 0, 1, 2 }));
        }
        {   // v80: the cane's tricks: it leaves his fist and is back in it exactly, after whole turns; never below his fist
            namespace vm = scit::shooter::vm;
            for (int trick = 1; trick <= 4; ++trick) {
                float top = 0.f;
                for (int n = 0; n <= 400; ++n) {
                    vm::Anim a;
                    a.flourish = float(n) / 400.f * 0.9999f;
                    a.trick = trick;
                    const vm::CaneAir c = vm::CaneTrick(a);
                    CHECK(c.up >= 0.f);
                    top = std::max(top, c.up);
                    if (n == 0 || n == 400) CHECK(c.up < 0.002f && c.slide < 0.01f && (std::fabs(c.turn) < 2.f || std::fabs(std::fmod(c.turn, 360.f)) < 2.f || std::fabs(std::fmod(c.turn, 360.f)) > 358.f));
                }
                CHECK(trick == 1 ? top > 0.12f : trick==4 ? top>.08f : top == 0.f);
            }
            vm::Anim none;
            CHECK(vm::CaneTrick(none).up == 0.f && vm::CaneTrick(none).turn == 0.f);
            for (float i : { 0.f, 0.05f, 0.32f, 0.50f, 0.66f, 0.91f, 0.99f }) {   // looked over (v81: four tricks): in his fist at the start, between the tricks and at the end
                vm::Anim a;
                a.inspect = i;
                const vm::CaneAir c = vm::CaneTrick(a);
                CHECK(c.up == 0.f && c.slide == 0.f);
            }
            for (int n = 0; n <= 800; ++n) {   // v81: never below his fist; each trick ends on whole turns (no jump as it is caught)
                vm::Anim a, b;
                a.inspect = float(n) / 800.f * 0.9999f;
                b.inspect = float(n + 1) / 800.f * 0.9999f;
                const vm::CaneAir c = vm::CaneTrick(a), d = vm::CaneTrick(b);
                CHECK(c.up >= 0.f && c.up < 0.30f);
                const bool whole = std::fabs(std::remainder(c.turn, 360.f)) < 12.f && std::fabs(std::remainder(c.roll, 360.f)) < 12.f;
                if (d.up == 0.f && d.slide == 0.f && d.turn == 0.f) CHECK(whole);
            }
            CHECK(vm::InspectTime(scit::shooter::math::Gun::Sack) > 3.f && vm::InspectTime(scit::shooter::math::Gun::Sack) <= 4.f);
            CHECK(vm::FlourishTime(1) > 0.5f && vm::FlourishTime(1) <= 0.9f && vm::FlourishTime(2) < vm::FlourishTime(1) && vm::FlourishTime(0) == 0.f);
        }
        {   // v83: the dodge dash, the slide, the ledge help
            namespace sm = scit::shooter::math;
            sm::Moves m;
            sm::V2 vel{};
            const float run = 5.f, dt = 1.f / 120.f;
            CHECK(sm::StartDash(m, { 0.f, 0.f }, { 0.f, 1.f }, true));              // no wish: straight ahead
            CHECK(!sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, true));             // not twice
            float went = 0.f, t = 0.f, safeFor = 0.f;
            while (m.dash >= 0.f && t < 1.f) { sm::StepMoves(m, vel, true, run, dt); went += vel.z * dt; t += dt; if (m.safe > 0.f) safeFor = t; }
            CHECK(t > 0.15f && t < 0.22f && went > 1.5f && went < 3.5f && std::fabs(vel.x) < 1e-4f);
            CHECK(safeFor > 0.15f && safeFor < 0.23f);
            CHECK(!sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, true));             // resting
            for (int i = 0; i < 130; ++i) sm::StepMoves(m, vel, true, run, dt);
            CHECK(sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false) && m.dashDir.x > 0.99f);   // in the air, the way he wants
            for (int i = 0; i < 200; ++i) sm::StepMoves(m, vel, false, run, dt);
            CHECK(!sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false));            // once in the air
            sm::StepMoves(m, vel, true, run, dt);
            CHECK(sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false));             // landed in between: again
            sm::Moves s;
            CHECK(!sm::StartSlide(s, { 0.f, 1.f }, true, run));                // too slow
            CHECK(!sm::StartSlide(s, { 0.f, 6.f }, false, run));               // not in the air
            CHECK(sm::StartSlide(s, { 0.f, 6.f }, true, run) && sm::Sliding(s));
            float far_ = 0.f, low = 0.f; t = 0.f;
            while (sm::Sliding(s) && t < 2.f) { sm::StepMoves(s, vel, true, run, dt); far_ += vel.z * dt; low = std::max(low, sm::Duck(s)); t += dt; }
            CHECK(t > 0.55f && t < 0.65f && far_ > 2.5f && far_ < 5.5f && low > 0.95f && sm::Duck(s) == 0.f);
            CHECK(!sm::StartSlide(s, { 0.f, 6.f }, true, run));                // resting
            CHECK(sm::LedgeFits(0.3f, true, 1.0f) && !sm::LedgeFits(0.3f, false, 1.0f) && !sm::LedgeFits(1.2f, true, 1.0f));
            CHECK(!sm::LedgeFits(0.3f, true, 0.2f) && !sm::LedgeFits(0.3f, true, 2.0f));
            const float lift = sm::LedgeLift(1.0f, 9.2f);
            CHECK(lift * lift / (2.f * 9.2f) > 1.0f && lift < 6.f);                 // it reaches over the edge, and not far over
        }
        {   // v83: the parry answers everything: blue in the whole window, gold only by a key just before
            namespace sm = scit::shooter::math;
            CHECK(sm::ParryGrade(-0.01f, false) == 0 && sm::ParryGrade(-0.01f, true) == 0);
            CHECK(sm::ParryGrade(0.05f, false) == 2 && sm::ParryGrade(0.2f, false) == 1 && sm::ParryGrade(0.31f, false) == 0);
            CHECK(sm::ParryGrade(0.05f, true) == 2 && sm::ParryGrade(0.15f, true) == 2 && sm::ParryGrade(0.17f, true) == 0 && sm::ParryGrade(0.25f, true) == 0);
            CHECK(sm::kParryTight > sm::kParryPerfect && sm::kParryTight < sm::kParryWindow);
        }
        {   // v80: Blizzard's keys: defaults, kept in the file, the old parry choice, clashes, the weapon before
            namespace bk = scit::core::bkeys;
            scit::core::ModConfig k;
            CHECK(k.blizzard_keys.v[bk::kSwap] == 'Q');
            CHECK(k.blizzard_keys.v[bk::kParry] == 'E');
            CHECK(k.blizzard_keys.v[bk::kFinder] == 0x09);
            CHECK(k.blizzard_finder == 1);
            for (int i = 0; i < bk::kCount; ++i) CHECK(bk::Clash(k.blizzard_keys.v, i, k.blizzard_keys.v[i]) < 0);
            k.blizzard_keys.v[bk::kSwap] = 'C';
            k.blizzard_keys.v[bk::kNext] = 0x05;
            k.blizzard_keys.v[bk::kJump] = 0xA2;
            CHECK(k.blizzard_gloves == 0);
            k.blizzard_finder = 2;
            CHECK(k.blizzard_slide_legs);
            k.blizzard_gloves = 4;
            k.blizzard_slide_legs = false;
            const auto kept = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(k));
            for (int i = 0; i < bk::kCount; ++i) CHECK(kept.config.blizzard_keys.v[i] == k.blizzard_keys.v[i]);
            CHECK(kept.config.blizzard_finder == 2 && kept.config.blizzard_gloves == 4 && !kept.config.blizzard_slide_legs);
            {   // v127: checkpoint travel: on as it comes, kept, among Blizzard's own; and its key gives way to one that is in use in an older file
                CHECK(k.blizzard_travel && k.blizzard_keys.v[bk::kTravel] == 'T' && !k.checkpoint_travel);
                scit::core::ModConfig a = k, b;
                a.blizzard_travel = false;
                a.blizzard_keys.v[bk::kTravel] = 0x04;
                const auto same = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(a));
                CHECK(!same.config.blizzard_travel && same.config.blizzard_keys.v[bk::kTravel] == 0x04);
                scit::core::CopyBlizzard(b, a);
                CHECK(!b.blizzard_travel && b.blizzard_keys.v[bk::kTravel] == 0x04);
                a.blizzard_keys.v[bk::kTravel] = 0;   // none, and it stays none
                CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(a)).config.blizzard_keys.v[bk::kTravel] == 0);
                const auto before = scit::core::ParseConfigToml("[Gameplay]\nblizzard_key_inspect = 84\nblizzard_key_swap = 71\n");   // T and G
                CHECK(before.config.blizzard_travel && before.config.blizzard_keys.v[bk::kInspect] == 'T' && before.config.blizzard_keys.v[bk::kTravel] == 'V');
                CHECK(scit::core::ParseConfigToml("[Gameplay]\nblizzard_finder = 1\n").config.blizzard_keys.v[bk::kTravel] == 'T');
            }
            const auto old = scit::core::ParseConfigToml("[Gameplay]\nblizzard_parry_key = 1\n");   // Q was the parry: E now
            CHECK(old.config.blizzard_keys.v[bk::kParry] == 'E');
            CHECK(old.config.blizzard_keys.v[bk::kSwap] == 'Q');
            const auto old2 = scit::core::ParseConfigToml("[Gameplay]\nblizzard_parry_key = 4\n");
            CHECK(old2.config.blizzard_keys.v[bk::kParry] == 0x05);
            const auto bad = scit::core::ParseConfigToml("[Gameplay]\nblizzard_key_fire = 27\nblizzard_key_reload = 999\n");   // Esc, nonsense: not taken
            CHECK(bad.config.blizzard_keys.v[bk::kFire] == 0x01);
            CHECK(bad.config.blizzard_keys.v[bk::kReload] == 'R');
            CHECK(bk::Clash(k.blizzard_keys.v, bk::kReload, 'C') == bk::kSwap);
            CHECK(bk::Clash(k.blizzard_keys.v, bk::kSwap, 'C') < 0);
            CHECK(bk::Clash(k.blizzard_keys.v, bk::kReload, 0) < 0);
            CHECK(!bk::Allowed(0x1B));
            CHECK(!bk::Allowed(0x74));
            CHECK(bk::Allowed(0x06));
            CHECK(bk::Name('Q') == L"Q");
            CHECK(bk::Name(0) == L"None");
            CHECK(bk::Name(0x05) == L"Mouse 4");
            bk::Swap sw;
            bk::Took(sw, 1);
            CHECK(sw.last == -1);
            bk::Took(sw, 1);
            CHECK(sw.last == -1);
            bk::Took(sw, 5);
            CHECK(sw.held == 5);
            CHECK(sw.last == 1);
            bk::Took(sw, 1);   // the swap itself: back and forth between the two
            CHECK(sw.held == 1);
            CHECK(sw.last == 5);
            bk::Took(sw, 0);
            CHECK(sw.last == 1);
        }
        const auto clamped = scit::core::ParseConfigToml("[Gameplay]\nsanta_speed = 9\n[Camera]\ncamera_distance = 0.1\n");
        CHECK(std::fabs(clamped.config.santa_speed - 2.0f) < 1e-4f);
        CHECK(std::fabs(clamped.config.camera_distance - 0.5f) < 1e-4f);
    }
    return 0;
}

int TestFramePacing() {
    CHECK(scit::performance::FrameLimiter::ComputeTargetIntervalSeconds(0, false) == 0.0);
    const double i60 = scit::performance::FrameLimiter::ComputeTargetIntervalSeconds(60, false);
    CHECK(i60 > 0.0166 && i60 < 0.0167);
    // Clamped to 150 FPS when allow_unverified == false
    const double i240 = scit::performance::FrameLimiter::ComputeTargetIntervalSeconds(240, false);
    const double i150 = scit::performance::FrameLimiter::ComputeTargetIntervalSeconds(150, false);
    CHECK(i240 == i150);

    // v43: the limiter (144) next to vsync. Ten minutes of pictures; none may miss a refresh the game was in time for.
    for (const double hz : { 59.94, 60.0, 119.98, 143.85, 143.98, 144.0, 144.05, 144.5 }) {
        scit::performance::Pacer pacer;
        const double pace = scit::performance::PaceMs(1000.0 / 144.0, int(hz + 0.5), true), refresh = 1000.0 / hz;
        uint32_t seed = 1;
        auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return double(seed >> 16) / 65536.0; };
        double now = 0.0, shown = -1.0;
        int missed = 0;
        while (now < 600000.0) {
            const double at = std::ceil((now + 2.0 + rnd() * 0.6) / refresh) * refresh;
            if (shown >= 0.0 && at - shown > refresh * 1.5) ++missed;
            shown = at;
            const double back = at + rnd() * 0.15;
            now = std::max(back, pacer.Next(back, pace));
        }
        if (missed) std::printf("  pacing: %d refreshes missed in 10 minutes at %.2f Hz\n", missed, hz);
        CHECK(missed == 0);
    }
    {   // without vsync the limit holds: 600 pictures of 1 ms work take as long as the limit says, also after a slow one
        scit::performance::Pacer pacer;
        const double pace = scit::performance::PaceMs(10.0, 144, false);
        double now = 0.0;
        for (int i = 0; i < 600; ++i) {
            const double back = now + (i == 300 ? 80.0 : 1.0);
            const double until = pacer.Next(back, pace);
            CHECK(until - back < 10.0 + 1e-9);
            if (i == 300) CHECK(until <= back);   // a slow picture is not followed by a wait
            now = std::max(back, until);
        }
        CHECK(now > 5980.0 && now < 6080.0);
    }
    {   // the stutter record: one slow picture is found, a steady rate is not
        scit::performance::HitchMeter m;
        int found = 0;
        for (int i = 0; i < 1000; ++i) found += m.Feed(i == 500 ? 25.0 : 6.9 + (i % 3) * 0.2);
        CHECK(found == 1 && m.Usual() > 6.5 && m.Usual() < 7.6);
    }
    return 0;
}

int TestHookManagerAndDisasm() {
    const uint8_t code[] = {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10, 0xC3};
    CHECK(scit::hooks::DecodeX86InstructionLength(code, sizeof(code)) == 1);
    CHECK(scit::hooks::MeasurePrologueBytes(code, 5) == 6);

    volatile int arg = 5;
    CHECK(DummyTarget(arg) == 15);
    auto& hm = scit::hooks::HookManager::Instance();
    const size_t cp = hm.Checkpoint();
    const bool ok = hm.InstallDetour(
        "dummy_test",
        "tests",
        reinterpret_cast<uintptr_t>(&DummyTarget),
        reinterpret_cast<uintptr_t>(&DummyDetour),
        reinterpret_cast<void**>(&g_orig_dummy));
    CHECK(ok);
    CHECK(DummyTarget(arg) == 115);
    hm.RollbackFrom(cp);
    CHECK(DummyTarget(arg) == 15);
    return 0;
}

int TestPeDetection() {
    // Minimal invalid buffer
    const uint8_t bad[] = {0x00, 0x01, 0x02, 0x03};
    auto res = scit::core::InspectPeBuffer(bad, sizeof(bad), "bad.exe");
    CHECK(!res.is_valid_pe32);
    CHECK(!res.is_known_game_build);

    // Current process is 32-bit x86 PE32
    auto self = scit::core::DetectCurrentProcessBuild();
    CHECK(self.is_valid_pe32);
    CHECK(!self.is_known_game_build);
    return 0;
}

int TestControllerAndProjection() {
    scit::core::ModConfig cfg;
    cfg.controls_enabled = true;
    cfg.left_stick_deadzone = 0.25f;
    cfg.right_stick_deadzone = 0.1f;
    cfg.invert_camera_y = true;
    cfg.rumble_scale = 0.5f;
    cfg.key_remaps.emplace_back(57, 17);

    XINPUT_STATE st{};
    st.Gamepad.sThumbLX = 3000; // inside 0.25 deadzone (~8191)
    st.Gamepad.sThumbLY = 0;
    st.Gamepad.sThumbRY = 32767;
    scit::input::ControllerHooks::ProcessXInputState(st, cfg, false);
    CHECK(st.Gamepad.sThumbLX == 0);
    CHECK(st.Gamepad.sThumbRY < 0); // inverted Y

    XINPUT_VIBRATION vib{20000, 10000};
    scit::input::ControllerHooks::ProcessXInputVibration(vib, cfg);
    CHECK(vib.wLeftMotorSpeed == 10000);
    CHECK(vib.wRightMotorSpeed == 5000);

    uint8_t keys[256]{};
    keys[57] = 0x80;
    scit::input::ControllerHooks::ProcessKeyboardState(keys, cfg, false);
    CHECK(keys[17] == 0x80);

    // Overlay open blocks input
    scit::input::ControllerHooks::ProcessKeyboardState(keys, cfg, true);
    CHECK(keys[17] == 0);

    // Perspective matrix is adjusted; ortho matrix is untouched
    cfg.camera_enabled = true;
    cfg.fov_degrees = 110.0f;
    D3DMATRIX persp{};
    persp._11 = 1.0f; persp._22 = 1.0f; persp._34 = 1.0f; persp._44 = 0.0f;
    CHECK(scit::rendering::RenderManager::AdjustProjectionMatrix(persp, cfg, 16.0f / 9.0f));
    CHECK(persp._11 < 1.0f);

    D3DMATRIX ortho{};
    ortho._11 = 1.0f; ortho._22 = 1.0f; ortho._44 = 1.0f;
    CHECK(!scit::rendering::RenderManager::AdjustProjectionMatrix(ortho, cfg, 16.0f / 9.0f));
    return 0;
}

// The menu-file generator against the game's real data (skipped when the game's pak isn't next to the build).
int TestMenuFiles() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);   // build\<preset>\exe -> game folder
    const std::wstring pak = dir + L"\\data_win32.pak";
    std::string ctx, cui;
    if (!scit::menu::PakReadFile(pak, "ui/main.ctx", ctx) || !scit::menu::PakReadFile(pak, "ui/interface.cui", cui)) {
        std::printf("  (menu files: game pak not found, skipped)\n");
        return 0;
    }
    std::string ctxOut, cuiOut;
    const auto r = scit::menu::BuildMenuFiles(ctx, cui, ctxOut, cuiOut);
    std::printf("  menu files: %s\n", r.note.c_str());
    CHECK(r.ok && r.native_window);
    CHECK(r.string_id > 0);
    CHECK(cuiOut.size() > cui.size() && ctxOut.size() > ctx.size());
    CHECK(cuiOut.find(std::string("\x15\0\0\0\x0A\0\0\0ModOptions", 18)) != std::string::npos);
    // v12: hub + pages in one window: frames, hub buttons, the help text.
    for (const char* nm : { "FrameHub7", "FramePage1", "FramePage8", "FrameSets", "TitleSets", "Hub0", "Hub6", "Set3", "Btn5", "FrameBtn04", "FrameBtn12", "Value7", "Help", "Note", "Pages" }) {
        const std::string want = std::string(1, char(std::strlen(nm))) + std::string(3, '\0') + nm;
        CHECK(cuiOut.find(want) != std::string::npos);
    }
    CHECK(cuiOut.find(std::string("\x06\0\0\0Value8", 10)) == std::string::npos);
    CHECK(r.chapters);
    CHECK(ctxOut.find(std::string("\x0B\0\0\0\x04\0\0\0H\0a\0r\0d\0", 16)) != std::string::npos);   // what the game calls chapter 6
    for (const char* nm : { "LevelInfo0", "LevelInfo3", "FrameClassic" }) CHECK(cuiOut.find(std::string(1, char(std::strlen(nm))) + std::string(3, '\0') + nm) != std::string::npos);
    // v41: the windows as the game reads them: name -> its elements.
    struct El { std::string name; int x, y, w, h; uint32_t cmd, user; };
    const auto windows = [](const std::string& s) {
        std::map<std::string, std::vector<El>> out;
        const auto u32 = [&s](size_t p) { uint32_t v = 0; if (p + 4 <= s.size()) std::memcpy(&v, s.data() + p, 4); return v; };
        const auto u16 = [&s](size_t p) { uint16_t v = 0; if (p + 2 <= s.size()) std::memcpy(&v, s.data() + p, 2); return int(v); };
        const size_t start = s.find(std::string("\0\0\0\0\x09\0\0\0<default>", 17));
        if (start == std::string::npos) return out;
        size_t p = start;
        std::function<void(std::vector<El>&)> element = [&](std::vector<El>& to) {
            p += 17 + size_t(u16(p + 15)) * 6;
            const uint32_t n = u32(p);
            const size_t a = p + 4 + n;
            to.push_back({ s.substr(p + 4, n), u16(a + 2), u16(a + 4), u16(a + 6), u16(a + 8), u32(a + 18), u32(a + 26) });
            const uint32_t kids = u32(a + 50);
            p = a + 54;
            std::vector<El> inner;
            for (uint32_t k = 0; k < kids && p < s.size(); ++k) element(inner);
        };
        for (uint32_t w = 0, count = u32(start - 4); w < count && p < s.size(); ++w) {
            const uint32_t n = u32(p + 4);
            auto& to = out[s.substr(p + 8, n)];
            p += 8 + n;
            const uint32_t els = u32(p);
            p += 4;
            for (uint32_t e = 0; e < els && p < s.size(); ++e) element(to);
            p += 4 + size_t(u32(p)) * 36;
        }
        if (p != s.size()) out.clear();
        return out;
    };
    auto was = windows(cui), now = windows(cuiOut);
    // The game's chapter window: the same places and commands, only the box around Classic Mode has a name now.
    CHECK(was["NewGame"].size() == 14 && now["NewGame"].size() == 14);
    int named = 0;
    for (size_t k = 0; k < 14; ++k) {
        const El &a = was["NewGame"][k], &b = now["NewGame"][k];
        CHECK(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h && a.cmd == b.cmd && a.user == b.user);
        if (a.name != b.name) { ++named; CHECK(a.name == "Frame" && b.name == "FrameClassic" && b.y == 452); }
    }
    CHECK(named == 1);
    // The mod's window, view by view: nothing on top of anything else, rows inside their box, all on the parchment.
    std::map<std::string, El> own;
    for (const El& e : now["ModOptions"]) { CHECK(own.count(e.name) == 0); own[e.name] = e; }
    const auto view = [&](const std::string& what, std::vector<std::string> boxes, std::vector<std::string> inside, std::vector<std::string> rest) {
        std::vector<El> els;
        const auto overlap = [](const El& a, const El& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; };
        bool ok = true;
        for (const auto& n : inside) {
            ok = ok && own.count(n);
            const El& e = own[n];
            int in = 0;
            for (const auto& b : boxes) { const El& f = own[b]; in += e.x >= f.x && e.y >= f.y && e.x + e.w <= f.x + f.w && e.y + e.h <= f.y + f.h; }
            ok = ok && in == 1;
            els.push_back(e);
        }
        for (const auto& n : rest) { ok = ok && own.count(n); els.push_back(own[n]); for (const auto& b : boxes) ok = ok && !overlap(own[n], own[b]); }
        for (size_t a = 0; a < boxes.size(); ++a) for (size_t b = a + 1; b < boxes.size(); ++b) ok = ok && !overlap(own[boxes[a]], own[boxes[b]]);
        for (size_t a = 0; a < els.size(); ++a) {
            ok = ok && els[a].x >= 64 && els[a].y >= 66 && els[a].x + els[a].w <= 960 && els[a].y + els[a].h <= 638;
            for (size_t b = a + 1; b < els.size(); ++b) ok = ok && !overlap(els[a], els[b]);
        }
        if (!ok) std::printf("  menu view with an overlap: %s\n", what.c_str());
        return ok;
    };
    const auto many = [](std::vector<std::string> to, const std::string& n, int from, int count) { for (int i = 0; i < count; ++i) to.push_back(n + std::to_string(from + i)); return to; };
    CHECK(view("Blizzard campaigns", { "FrameCampaign" }, many({}, "Set", 0, 7), { "TitleSets", "Help", "Note", "Back" }));
    CHECK(view("Rosso's chapters", { "FrameSix" }, many({}, "Set", 0, 6), { "TitleSets", "Help", "Note", "Back" }));
    CHECK(view("Blizzard chapters", { "FrameChapters" }, many({}, "Set", 0, 5), { "TitleSets", "Help", "Note", "Back" }));
    CHECK(view("levels", { "FrameSets" }, many({}, "Set", 0, scit::menu::kLevelSets), { "TitleSets", "Help", "Note", "Back" }));
    for (int n = 1; n <= 8; ++n) {
        CHECK(view("list", { "FrameHub" + std::to_string(n) }, many({}, "Hub", 0, n), { "Title", "Help", "Note", "Back" }));
        CHECK(view("page", { "FramePage" + std::to_string(n) }, many(many({}, "Label", 0, n), "Value", 0, n), { "Pages", "Help", "Note", "Back" }));
    }
    for (int set = 0; set < scit::menu::kButtonSets; ++set)   // the settings, the buttons below them
        for (int b = 1; b <= scit::menu::kButtonMost[set]; ++b) {
            const int above = scit::menu::kButtonAfter[set];
            CHECK(view("buttons", { "FramePage" + std::to_string(above), "FrameBtn" + std::to_string(set) + std::to_string(b) },
                       many(many(many({}, "Label", 0, above), "Value", 0, above), "Btn", scit::menu::kButtonFirst[set], b), { "Title", "Help", "Note", "Back" }));
        }
    for (int k = 0; k < scit::menu::kButtons; ++k) CHECK(own["Btn" + std::to_string(k)].cmd == uint32_t(scit::menu::kCmdButton + k));
    // v54: the main menu has one more row, the shooter mode's, under New Game: eight buttons, none over another, and
    // every one of the game's still there with its own command.
    {
        CHECK(r.mode_button && r.mode_string_id > 0 && r.mode_string_id != r.string_id);
        std::map<std::string, El> before, after;
        for (const El& e : was["MainMenu"]) before[e.name] = e;
        for (const El& e : now["MainMenu"]) { CHECK(after.count(e.name) == 0); after[e.name] = e; }
        CHECK(after.size() == before.size() + 2);
        std::vector<El> buttons;
        for (const auto& [name, e] : after) {
            if (name == "TitleLogo") continue;
            buttons.push_back(e);
            if (before.count(name)) CHECK(before[name].cmd == e.cmd && before[name].x == e.x && before[name].w == e.w && before[name].h == e.h);
        }
        CHECK(buttons.size() == 8);
        std::sort(buttons.begin(), buttons.end(), [](const El& a, const El& b) { return a.y < b.y; });
        CHECK(buttons[0].name == "NewGame" && buttons[1].name == "Blizzard" && buttons[6].name == "ModOptions" && buttons[7].name == "QuitGame");
        CHECK(buttons[1].cmd == uint32_t(scit::menu::kCmdBlizzard) && buttons[0].y == 164);
        for (size_t k = 1; k < buttons.size(); ++k) CHECK(buttons[k].y >= buttons[k - 1].y + buttons[k - 1].h + 8);
        CHECK(buttons[7].y + buttons[7].h <= 604);
        // The name is in every language's table.
        const std::string word("B\0l\0i\0z\0z\0a\0r\0d\0", 16);
        size_t count = 0;
        for (size_t p = ctxOut.find(word); p != std::string::npos; p = ctxOut.find(word, p + 1)) ++count;
        CHECK(count >= 8);
    }
    // Running it on its own output must refuse (no duplicate buttons).
    std::string c2, u2;
    CHECK(!scit::menu::BuildMenuFiles(ctxOut, cuiOut, c2, u2).ok);
    {   // v64: the platform mod alone has no Blizzard button; Blizzard alone has the same main menu as both.
        const std::string button = std::string("\x08\0\0\0Blizzard", 12);
        std::string c1, u1, c3, u3;
        const auto alone = scit::menu::BuildMenuFiles(ctx, cui, c1, u1, 1);
        CHECK(alone.ok && alone.native_window && !alone.mode_button && u1.find(button) == std::string::npos && r.mode_button && cuiOut.find(button) != std::string::npos);
        CHECK(u1.find(std::string("\x0A\0\0\0ModOptions", 14)) != std::string::npos);
        CHECK(scit::menu::BuildMenuFiles(ctx, cui, c3, u3, 2).mode_button && u3 == cuiOut && c3 == ctxOut);
        CHECK(scit::menu::BuildMenuFiles(ctx, cui, c3, u3, 3).ok);
        auto fps=windows(u3);
        for(int edition:{4,5}){
            CHECK(scit::menu::BuildMenuFiles(ctx,cui,c3,u3,edition).ok);
            auto platform=windows(u3);
            const bool coop=scit::core::kDefinitive && edition==4;   // it has a Co-op button of its own
            CHECK(platform["MainMenu"].size()==(coop?15u:8u));
            if(coop){   // its two pages in the same place: nothing over anything else, in the order they are walked through
                std::map<std::string,El> by;
                for(auto& e:platform["MainMenu"]){CHECK(!by.count(e.name));by[e.name]=e;}
                for(const auto& page:std::vector<std::vector<const char*>>{{"GoOn","GoOnInfo","NewGame","Coop","ModOptions","Options","Extras","QuitGame"},{"ExtrasHead","Leaderboards","Help","Credits","AddGames","ExtrasBack"}}){
                    int low=0;
                    for(const char* n:page){CHECK(by.count(n));CHECK(by[n].y>=low+2 && by[n].y+by[n].h<=606);low=by[n].y+by[n].h;}
                }
                CHECK(by["GoOn"].cmd==0x47 && by["Extras"].cmd==0x48 && by["ExtrasBack"].cmd==0x49 && by["AddGames"].cmd==0x4A);
                for(const std::string word:{std::string("C\0o\0n\0t\0i\0n\0u\0e\0",16),std::string("A\0d\0d\0 \0Y\0o\0u\0r\0",16)})CHECK(c3.find(word)!=std::string::npos);
            }
            for(auto& e:platform["MainMenu"]){
                if(e.name=="Options")CHECK(e.cmd==scit::menu::kCmdModOptionsMain);
                if(e.name=="ModOptions")CHECK(edition==4 && e.cmd==0x45);
                if(e.name=="Coop")CHECK(coop && e.cmd==uint32_t(scit::menu::kCmdCoopMain));
                if(e.name=="Blizzard")CHECK(edition==5 && e.cmd==scit::menu::kCmdBlizzard);
            }
        }
        {   // The platform mod alone, the new way: six buttons in the plan's order and four of Extras in the same place, none over another, and the last level's name under Continue.
            CHECK(scit::menu::BuildMenuFiles(ctx,cui,c3,u3,6).ok);
            auto front=windows(u3);
            auto& all=front["MainMenu"];
            std::vector<El> rows;
            for(const auto& e:all) if(e.name!="TitleLogo" && e.name!="GoOnInfo") rows.push_back(e);
            std::sort(rows.begin(),rows.end(),[](const El& a,const El& b){return a.y<b.y;});
            const std::vector<std::string> more={"Leaderboards","Help","Credits","ExtrasBack"};
            std::vector<El> extras;
            for(const auto& e:rows) if(std::find(more.begin(),more.end(),e.name)!=more.end()) extras.push_back(e);
            std::erase_if(rows,[&](const El& e){return std::find(more.begin(),more.end(),e.name)!=more.end();});
            CHECK(extras.size()==more.size());
            for(size_t k=0;k<extras.size();++k){
                CHECK(extras[k].name==more[k] && extras[k].x==rows[0].x);
                if(k) CHECK(extras[k].y>=extras[k-1].y+extras[k-1].h+4);
            }
            CHECK(extras.back().cmd==uint32_t(scit::menu::kCmdExtrasBack));
            const std::vector<std::string> order={"GoOn","NewGame","Coop","Options","Extras","QuitGame"};
            CHECK(rows.size()==order.size());
            for(size_t k=0;k<rows.size();++k){
                CHECK(rows[k].name==order[k] && rows[k].x==rows[0].x);
                if(k) CHECK(rows[k].y>=rows[k-1].y+rows[k-1].h+(k==1?26:4));
            }
            CHECK(rows.back().y+rows.back().h<=604);
            CHECK(rows[0].cmd==uint32_t(scit::menu::kCmdGoOn) && rows[1].cmd==0 && rows[2].cmd==uint32_t(scit::menu::kCmdCoopMain) && rows[3].cmd==uint32_t(scit::menu::kCmdModOptionsMain) && rows[4].cmd==uint32_t(scit::menu::kCmdExtras));
            const std::string word("C\0o\0n\0t\0i\0n\0u\0e\0", 16);
            CHECK(c3.find(word)!=std::string::npos);
            CHECK(front["IngameMenu"].size()==windows(u3)["IngameMenu"].size() && !front["IngameMenu"].empty());
            // Blizzard alone: the same six (v125: Co-op is there too).
            std::string c7,u7;
            CHECK(scit::menu::BuildMenuFiles(ctx,cui,c7,u7,7).ok);
            std::vector<El> own;
            auto lone=windows(u7);
            for(const auto& e:lone["MainMenu"]) if(e.name!="TitleLogo" && e.name!="GoOnInfo" && std::find(more.begin(),more.end(),e.name)==more.end()) own.push_back(e);
            std::sort(own.begin(),own.end(),[](const El& a,const El& b){return a.y<b.y;});
            if(own.size()!=order.size()) for(const auto& e:own) std::printf("  Blizzard's main menu: %s at %d\n",e.name.c_str(),int(e.y));
            CHECK(own.size()==order.size());
            for(size_t k=0;k<own.size() && k<order.size();++k) CHECK(own[k].name==order[k] && own[k].y==rows[k].y && own[k].x==rows[0].x);
            CHECK(windows(u7)["MainMenu"].size()==all.size() && windows(u7)["IngameMenu"].size()==front["IngameMenu"].size() && c7==c3);
        }
        CHECK(fps["MainMenu"].size()==6);
        for(const auto& e:fps["MainMenu"]){
            CHECK(e.name!="Leaderboards" && e.name!="ModOptions");
            if(e.name=="NewGame") CHECK(e.cmd==scit::menu::kCmdBlizzard);
            if(e.name=="Options") CHECK(e.cmd==scit::menu::kCmdModOptionsMain);
        }
    }
    return 0;
}

} // namespace

// The four choices before a level, the pages that lead there, and the bells.
// The Settings screen: rows stay inside the list, every row can be reached with the arrows and with the pointer, and the list follows.
int TestFreeCamera() {
    namespace fc = scit::gameplay::freecam;
    int bad = 0;
    const auto want = [&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("Free camera: %s\n", what); } };
    // Wherever the two settings put it, the camera stays above his feet, does not go over the top, and level is always possible.
    for (float d = 0.5f; d <= 2.f; d += 0.1f) for (float h = 0.5f; h <= 2.f; h += 0.1f) {
        const auto r = fc::ReachOf(d, h);
        const float stands = std::atan2(3.f * h, 7.f * d) * 57.29578f;
        want(r.up < r.sink && r.sink <= 0.f && r.down >= 0.f, "it can look level, up and down");
        want(stands + r.sink > 1.f && stands + r.down < 81.f, "it stays between the ground and overhead");
        for (float look = r.up; look <= r.down; look += 1.f) {
            const auto p = fc::Split(look, r);
            want(std::fabs(p.round + p.tilt - look) < 1e-3f && p.tilt <= 0.f && p.round >= r.sink && (p.tilt == 0.f || p.round == r.sink), "it sinks first and tilts only then");
        }
    }
    for (float a : { -540.f, -181.f, -180.f, 0.f, 90.f, 180.f, 181.f, 359.f, 725.f }) { const float w = fc::Wrap(a); want(w >= -180.f && w <= 180.f && std::fabs(std::remainder(w - a, 360.f)) < 1e-3f, "wrapped"); }
    // Turned by hand: at once, all the way round, and it stays there while he stands. It comes back when he runs, and never goes past.
    fc::Orbit o;
    for (int i = 0; i < 100; ++i) o.Step(2.f, false, 0.f, 0.f, 1.f / 60.f);
    want(std::fabs(o.off + 160.f) < 0.01f, "200 degrees to the right is 160 to the left");
    for (int i = 0; i < 600; ++i) o.Step(0.f, false, 0.f, 2.f, 1.f / 60.f);
    want(std::fabs(o.off + 160.f) < 0.01f, "it stays while he stands");
    for (float follow : { 0.f, 0.5f, 1.f, 2.f }) for (float fps : { 30.f, 60.f, 144.f }) for (float from : { 170.f, -90.f, 3.f }) {
        fc::Orbit k;
        k.Step(from, false, 1.f, follow, 1.f / fps);
        k.Step(0.f, false, 1.f, follow, 1.f / fps);
        want(k.off == from, "it waits a moment after the hand");
        float was = k.off;
        for (int i = 0; i < int(fps * 5.f); ++i) { k.Step(0.f, false, 1.f, follow, 1.f / fps); want(k.off * from >= 0.f && std::fabs(k.off) <= std::fabs(was), "back without going past"); was = k.off; }
        want(k.off == 0.f, "behind him within five seconds");
        k.Step(from, false, 0.f, follow, 1.f / fps);
        for (int i = 0; i < int(fps * 0.25f) + 1; ++i) k.Step(0.f, true, 0.f, follow, 1.f / fps);
        want(k.off == 0.f, "the button puts it behind him at once");
    }
    const float eye[3] = { 0.f, 1.f, -7.f }, at[3] = { 0.f, 1.5f, 0.f };
    float to[3];
    fc::TiltUp(eye, at, -30.f, to);
    want(std::fabs(std::atan2(to[1] - eye[1], to[2] - eye[2]) * 57.29578f - (std::atan2(0.5f, 7.f) * 57.29578f + 30.f)) < 0.01f && to[0] == 0.f, "30 degrees further up, straight ahead");
    // On from the start, off in Classic, kept in the file.
    using scit::core::ModConfig;
    ModConfig c;
    scit::core::choices::SetDefaults(c);
    want(c.camera_free && scit::core::ParseConfigToml("[Camera]\ncamera_free = true\n").config.camera_free && scit::core::ParseConfigToml("[Camera]\ncamera_free = false\n").camera_free_seen && !scit::core::ParseConfigToml("[Camera]\n").camera_free_seen, "kept in the file");
    scit::core::choices::SetAllOriginal(c);
    want(c.camera_free && scit::core::choices::AllOriginal(c), "All original leaves the camera");
    scit::core::presets::NormalizeMasters(c);
    want(scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible, "a camera is no advantage for the boards");
    c.camera_free = true;
    want(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.camera_free, "kept in the file");
    scit::core::presets::Apply(c, 0);
    want(!c.camera_free, "Classic has the original camera");
    CHECK(bad == 0);
    return 0;
}
int TestSettingsScreen() {
    namespace fr = scit::menu::front;
    using R = fr::View::Row;
    int bad = 0;
    const auto want = [&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("Settings screen: %s\n", what); } };
    for (int cards = 0; cards < 2; ++cards) for (int count = 1; count <= (cards ? 7 : 40); ++count) for (int hero = 0; hero < (cards ? 1 : 3); ++hero) {
        fr::View v;
        v.screen = fr::kSettings;
        v.heroBeside = hero == 1;
        v.beside = hero == 2 ? fr::kWeaponBeside : fr::kNothing;   // Blizzard: the weapon beside a narrower list
        v.cats.assign(9, "x");
        v.cat = 3;
        for (int i = 0; i < count; ++i) {
            R r;
            r.kind = i % 7 == 0 ? R::Head : i % 7 == 1 ? R::Switch : i % 7 == 2 ? R::Pills : i % 7 == 3 ? R::Step : i % 7 == 4 ? R::Rail : i % 7 == 5 ? R::Press : R::Info;
            if (cards) r.kind = i == 0 ? R::Cards : i == 1 ? R::Head : R::Pills;   // Graphics: two pictures, then their rows
            if (r.kind == R::Pills) r.names.assign(size_t(2 + i % 3), "o");
            if (r.kind == R::Cards) r.names.assign(2, "o");
            v.rows.push_back(r);
        }
        const int first = fr::FirstRow(v);
        int f = fr::Step(v, fr::kCat0 + 3, 1, 0);
        want(count == 1 && !cards ? f == fr::kCat0 + 3 && first < 0 : f == fr::kRow0 + first, "right goes from a category to its first row");
        if (count == 1) continue;
        // Down through all of them, then up again: each one shows whole, inside the list, and the pointer finds it there.
        for (int dy : { 1, -1 }) for (int n = 0; n < 60; ++n) {
            const int i = f - fr::kRow0;
            fr::Reveal(v, i);
            const fr::Box b = fr::RowBox(v, i), k = fr::ValueBox(v, i), all = fr::In(350, fr::kListTop, 1018, fr::ListH(v));
            want(b.w > 0.f && b.y >= all.y && b.y + b.h <= all.y + all.h, "the row with the focus shows whole");
            const bool card = v.rows[size_t(i)].kind == R::Cards;
            want((card || k.x > b.x + 100.f) && k.x + k.w <= b.x + b.w && k.y >= b.y && k.y + k.h <= b.y + b.h, "its value stands inside it");
            want(!hero || b.x + b.w < (hero == 2 ? fr::kShow.x : fr::kSetHero.x), "the rows end before Santa");
            want(b.y + b.h <= fr::StoryBox(v).y, "the rows end above the words");
            if (card) for (int n = 0; n < 2; ++n) { const fr::Box q = fr::CardBox(v, i, n); int at = -1; want(q.x >= b.x && q.x + q.w <= b.x + b.w + 0.1f && fr::At(v, q.x + q.w * 0.5f, q.y + q.h * 0.5f, at) == f && at == n, "the pointer finds each picture"); }
            want(v.top >= 0 && v.top <= fr::LastTop(v), "the list does not go past its end");
            int part = -1;
            want(fr::At(v, k.x + k.w - 1.f, b.y + b.h * 0.5f, part) == f, "the pointer finds the row");
            const auto kind = v.rows[size_t(i)].kind;
            if (kind == R::Pills) want(fr::At(v, k.x + 8.f, k.y + k.h * 0.5f, part) == f && part == 0 && fr::At(v, k.x + k.w - 8.f, k.y + k.h * 0.5f, part) == f && part == int(v.rows[size_t(i)].names.size()) - 1, "the pointer finds the options");
            if (kind == R::Step) want(fr::At(v, k.x + 8.f, k.y + 8.f, part) == f && part == 0 && fr::At(v, k.x + k.w - 8.f, k.y + 8.f, part) == f && part == 1, "back and on");
            if (kind == R::Rail) want(fr::At(v, fr::RailBox(v, i).x + 4.f, k.y + 8.f, part) == f && part == 0 && fr::At(v, b.x + 8.f, k.y + 8.f, part) == f && part == -1, "a slider is taken by its line");
            want(fr::Step(v, f, 1, 0) == f && fr::Step(v, f, -1, 0) == f, "left and right change a row and do not leave it");
            const int to = fr::Step(v, f, 0, dy);
            if (to == f) break;
            want(to >= fr::kRow0 + (cards ? 0 : 1) && v.rows[size_t(to - fr::kRow0)].kind != R::Head, "a section's name never has the focus");
            f = to;
        }
        want(f == fr::kRow0 + first, "down and up again ends where it began");
        fr::Reveal(v, first);
        want(v.top == 0, "the first section's name shows again at the top");
        if (cards && count <= 6) want(fr::LastTop(v) == 0, "Graphics shows whole, without scrolling");
        for (int c = 0; c < 9; ++c) { int part; const fr::Box b = fr::CatBox(c); want(fr::At(v, b.x + 5.f, b.y + 5.f, part) == fr::kCat0 + c && b.y + b.h < fr::kHints.y, "the categories stand above the foot"); }
    }
    want(fr::kSetStory.y >= fr::In(0, fr::kListTop + fr::kListH, 1, 1).y && fr::kSetStory.y + fr::kSetStory.h < fr::kFootBackBox.y, "the words stand between the list and the foot");
    want(fr::kCardStory.y + fr::kCardStory.h < fr::kFootBackBox.y && fr::kFootBoard.x + fr::kFootBoard.w <= fr::kFootBackBox.x && fr::kHints.x + fr::kHints.w <= fr::kFootBoard.x, "the foot has its places");
    return bad;
}
int TestChoices() {
    if (scit::core::kDefinitive) return 0;   // it has settings of its own and none of these
    namespace ch = scit::core::choices;
    namespace fr = scit::menu::front;
    using scit::core::ModConfig;
    const auto clean = [](const ModConfig& c) { return scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible; };
    // Every set of options reads back as itself, from a fresh file and from one full of other settings, and through the file.
    for (int from = 0; from < 2; ++from)
        for (int a = 0; a < ch::At(0).options; ++a) for (int b = 0; b < ch::At(1).options; ++b)
            for (int c = 0; c < ch::At(2).options; ++c) for (int d = 0; d < ch::At(3).options; ++d) {
                ModConfig k;
                if (from) { k.game_mode = 1; k.creature_fight = 2; k.santa_ledge = 1; k.exp_wall_run = true; k.free_move = true; k.jump_buffer_ms = 77; k.creature_attackers = 3; }
                ch::SetAll(k, a, b, c, d);
                CHECK(ch::Get(k, 0) == a && ch::Get(k, 1) == b && ch::Get(k, 2) == c && ch::Get(k, 3) == d);
                CHECK(k.game_mode == 0);
                scit::core::presets::NormalizeMasters(k);
                CHECK(clean(k) == (a + b + c + d == 0));
                const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(k)).config;
                for (int i = 0; i < ch::kCount; ++i) CHECK(ch::Get(back, i) == ch::Get(k, i));
            }
    // A choice changes nothing of another.
    for (int i = 0; i < ch::kCount; ++i) for (int o = 0; o < ch::At(i).options; ++o) {
        ModConfig k;
        ch::SetAll(k, 1, 2, 1, 2);
        ch::Set(k, i, o);
        for (int j = 0; j < ch::kCount; ++j) CHECK(ch::Get(k, j) == (j == i ? o : j == 1 || j == 3 ? 2 : 1));
    }
    {   // A detail of its own; the first start; and "All original" is what the leaderboards take.
        ModConfig k;
        ch::SetAll(k, 1, 1, 1, 1);
        k.jump_buffer_ms = 33;
        CHECK(ch::Get(k, ch::kControls) == ch::kOwn && ch::Get(k, ch::kMoves) == 1 && ch::Get(k, ch::kCreatures) == 1);
        ModConfig first;
        ch::SetDefaults(first);
        scit::core::presets::NormalizeMasters(first);
        for (int i = 0; i < ch::kCount; ++i) CHECK(ch::Get(first, i) == 1);
        CHECK(first.choices_made && !ch::AllOriginal(first) && !clean(first));
        for (ModConfig* c : { &k, &first }) {
            ch::SetAllOriginal(*c);
            CHECK(ch::AllOriginal(*c) && clean(*c));
        }
    }
    {   // Graphics: one choice for the scenery, his model and his movements, and no part of what the leaderboards look at.
        ModConfig k;
        ch::SetAllOriginal(k);
        for (int o : { 1, 0, 1 }) {
            ch::SetGraphics(k, o);
            CHECK(ch::GetGraphics(k) == o && ch::AllOriginal(k) && ch::NotOriginal(k).empty());
            const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(k)).config;
            CHECK(ch::GetGraphics(back) == o && clean(back));
        }
        k.plusSuit = false;
        CHECK(ch::GetGraphics(k) == ch::kOwn);
        k.fps_limit = 0; k.world_sky = false; k.world_dark_mist = true;
        ch::KeepFixes(k);
        CHECK(k.fps_limit == 144 && k.world_sky && !k.world_dark_mist);
        k.fps_limit = 60;
        ch::KeepFixes(k);
        CHECK(k.fps_limit == 60);
        ch::Set(k, ch::kMoves, 1);
        k.gift_finder = true;
        CHECK(ch::NotOriginal(k) == "Moves, Assists");
        CHECK(!ModConfig{}.classic_row);
        k.extra_levels = false; k.santa_sky = 1; k.classic_row = true; k.last_set = 7; k.last_chapter = 2; k.last_level = 1;
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(k)).config;
        CHECK(back.classic_row && back.last_set == 7 && back.last_chapter == 2 && back.last_level == 1);
        CHECK(!back.extra_levels && back.santa_sky == 1 && ModConfig{}.extra_levels);
    }
    {   // Blizzard's four: each sets its own and nothing else, and stays in the file.
        namespace bz = ch::fps;
        ModConfig k;
        for (int i = 0; i < bz::kCount; ++i) for (int o = 0; o < bz::At(i).options; ++o) {
            int was[bz::kCount];
            for (int j = 0; j < bz::kCount; ++j) was[j] = bz::Get(k, j);
            bz::Set(k, i, o);
            const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(k)).config;
            for (int j = 0; j < bz::kCount; ++j) CHECK(bz::Get(k, j) == (j == i ? o : was[j]) && bz::Get(back, j) == bz::Get(k, j));
            CHECK(bz::At(i).option[o].name[0] && bz::At(i).option[o].line[0] && bz::At(i).option[o].about[0]);
        }
        k.blizzard_slide = !k.blizzard_slide;
        CHECK(bz::Get(k, bz::kQuick) == ch::kOwn);
        bz::SetStandard(k);
        const ModConfig as_it_comes;
        for (int i = 0; i < bz::kCount; ++i) CHECK(bz::Get(k, i) == bz::Get(as_it_comes, i));
        for (int o = 0; o < 3; ++o) { bz::SetWeapons(k, o); CHECK(bz::GetWeapons(k) == o); }
        k.world_enabled = 2; bz::SetGraphics(k, 1); CHECK(k.world_enabled == 2 && bz::GetGraphics(k) == 1);
        bz::SetGraphics(k, 0); CHECK(bz::GetGraphics(k) == 0);
        bz::SetGraphics(k, 1); CHECK(k.world_enabled == 1);
    }
    {   // What was set before the choices were there.
        ModConfig k;
        k.game_mode = 0;
        ch::Translate(k);
        CHECK(k.choices_made && ch::Get(k, 1) == 0 && ch::Get(k, 2) == 0 && ch::Get(k, 3) == 0);
        ModConfig j;
        j.game_mode = 4; j.santa_dash = 1; j.free_move = true;
        ch::Translate(j);
        CHECK(ch::Get(j, 0) == 1 && ch::Get(j, 1) == 1 && ch::Get(j, 3) == 1 && j.game_mode == 0);
    }
    for (int i = 0; i < ch::kCount; ++i) for (int o = 0; o < ch::At(i).options; ++o) CHECK(ch::At(i).option[o].name[0] && ch::At(i).option[o].line[0] && ch::At(i).option[o].about[0]);

    // The pages: the arrows reach everything there is and never lead to nothing; the pointer finds each item in its middle; nothing overlaps.
    const std::vector<std::vector<int>> installed = { { 2 }, { 2, 0, 1 }, { 2, 5 }, { 2, 5, 1 } };   // Steam only, with Rosso, with ours, with both
    for (int screen : { fr::kSets, fr::kLevels, fr::kGo, fr::kPause }) for (int chapters : { 3, 5, 6 }) for (int levels : { 2, 3, 4 }) for (size_t inst = 0; inst < installed.size(); ++inst) {
        fr::View v;
        v.screen = screen; v.chapters = chapters; v.levels = levels; v.chosen = 1;
        v.order = chapters == 3 ? 0 : -1;   // Classic Mode: three chapters, and the choice below them
        for (size_t g = 0; g < installed[inst].size(); ++g) for (int i = 0; i < installed[inst][g]; ++i) v.set[v.sets++].group = int(g);
        const auto places = fr::PlaceSets(v);
        for (int i = 0; i < fr::kChoiceRows; ++i) v.choice[i].name.assign(i ? 3 : 2, "x");
        std::vector<std::pair<int, fr::Box>> items;
        if (screen == fr::kSets) for (int i = 0; i < v.sets; ++i) { items.push_back({ fr::kSet0 + i, places.box[i] }); CHECK(places.box[i].y + places.box[i].h <= fr::kFootBackBox.y && places.box[i].h >= 100.f); }
        else if (screen == fr::kLevels) {
            for (int i = 0; i < chapters; ++i) items.push_back({ fr::kChapter0 + i, fr::ChapterBox(chapters, i) });
            for (int i = 0; i < levels; ++i) items.push_back({ fr::kLevel0 + i, fr::LevelBox(i) });
            if (v.order >= 0) { items.push_back({ fr::kOrder, fr::kOrderBox }); CHECK(fr::kOrderBox.y + fr::kOrderBox.h < fr::kLegend.y && fr::ChapterBox(3, 2).y + 72.f < fr::kOrderHead.y); }
        } else if (screen == fr::kPause) {
            for (int i = 0; i < fr::kPauseButtons; ++i) items.push_back({ fr::kPause0 + i, fr::PauseBox(i) });
            items.push_back({ fr::kHow, fr::kHowBox });
        } else {
            for (int i = 0; i < fr::kChoiceRows; ++i) items.push_back({ fr::kChoice0 + i, fr::ChoiceBox(i) });
            items.push_back({ fr::kGraphics, fr::kGraphicsBox }); items.push_back({ fr::kCam, fr::kCamBox }); items.push_back({ fr::kBack, fr::kBackBox });
            items.push_back({ fr::kOriginal, fr::kOriginalBox }); items.push_back({ fr::kStart, fr::kStartBox });
        }
        const auto known = [&](int id) { for (const auto& i : items) if (i.first == id) return true; return false; };
        for (size_t i = 0; i < items.size(); ++i) {
            const fr::Box& b = items[i].second;
            int part = -1;
            CHECK(fr::At(v, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == items[i].first);
            const fr::Box& page = fr::PanelOf(screen);
            CHECK(b.x >= page.x + fr::kBorder && b.x + b.w <= page.x + page.w - fr::kBorder && b.y + b.h <= page.y + page.h - fr::kBorder);
            for (size_t j = i + 1; j < items.size(); ++j) {
                const fr::Box& o = items[j].second;
                CHECK(b.x + b.w <= o.x || o.x + o.w <= b.x || b.y + b.h <= o.y || o.y + o.h <= b.y);
            }
        }
        std::vector<int> seen{ items.front().first };
        for (size_t i = 0; i < seen.size(); ++i) for (int d = 0; d < 4; ++d) {
            const int to = fr::Step(v, seen[i], d == 0 ? -1 : d == 1 ? 1 : 0, d == 2 ? -1 : d == 3 ? 1 : 0);
            CHECK(known(to));
            if (std::find(seen.begin(), seen.end(), to) == seen.end()) seen.push_back(to);
        }
        CHECK(seen.size() == items.size());
        CHECK(known(fr::Step(v, fr::kNobody, 0, 1)));
    }
    {   // a button that can't be used is passed over
        fr::View v;
        v.screen = fr::kPause;
        v.off[fr::kCheckpoint] = v.off[fr::kRestart] = true;
        CHECK(fr::Step(v, fr::kPause0, 0, 1) == int(fr::kPause0) + int(fr::kPauseSettings) && fr::Step(v, int(fr::kPause0) + int(fr::kPauseSettings), 0, -1) == fr::kPause0);
    }
    int part = -1;
    fr::View go;
    go.screen = fr::kGo;
    for (auto& c : go.choice) c.name.assign(3, "x");
    for (int side = 0; side < 2; ++side) for (int n : { 2, 3 }) {   // the two rows under Santa have as many options as they are given
        go.side[side].name.assign(size_t(n), "x");
        for (int o = 0; o < n; ++o) {
            const auto b = fr::Part(side ? fr::kCamBox : fr::kGraphicsBox, n, o);
            CHECK(fr::At(go, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == (side ? int(fr::kCam) : int(fr::kGraphics)) && part == o);
        }
    }
    CHECK(fr::WeaponPlace(go).y >= fr::kHero.y && fr::WeaponPlace(go).y + fr::WeaponPlace(go).h <= fr::kHero.y + fr::kHero.h - fr::kFoot);
    for (int o = 0; o < 3; ++o) {
        const auto b = fr::Part(fr::ChoiceBox(2), 3, o);
        CHECK(fr::At(go, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == fr::kChoice0 + 2 && part == o);
    }
    for (int n = 0; n < 60; ++n) {   // the bells: up to three, each a present there is, no two in one
        const auto v = scit::gameplay::bells::Pick(n);
        CHECK(int(v.size()) == std::min(n, scit::gameplay::bells::kHidden));
        for (size_t i = 0; i < v.size(); ++i) CHECK(v[i] >= 0 && v[i] < n && (i == 0 || v[i] > v[i - 1]));
    }
    return 0;
}

// Game menu skin (DDS decode, mips) and the new v4/v5 config keys.
int TestSkinAndConfigV5() {
    namespace skin = scit::overlay::skin;
    auto dds = [](const char* fourcc, const std::vector<uint8_t>& block) {
        std::string d(128, '\0');
        std::memcpy(d.data(), "DDS ", 4);
        uint32_t hd[31] = {};
        hd[0] = 124; hd[2] = 4; hd[3] = 4;   // size, height, width
        hd[19] = 4;                          // pixel format flags: FOURCC
        std::memcpy(&hd[20], fourcc, 4);
        std::memcpy(d.data() + 4, hd, sizeof hd);
        d.append(reinterpret_cast<const char*>(block.data()), block.size());
        return d;
    };
    std::vector<uint8_t> rgba;
    uint32_t w = 0, h = 0;
    // DXT1: c0 = red (0xF800), c1 = blue (0x001F); pixel 0 index 0, pixel 1 index 1, rest 0.
    CHECK(skin::DecodeDds(dds("DXT1", { 0x00, 0xF8, 0x1F, 0x00, 0x04, 0x00, 0x00, 0x00 }), rgba, w, h));
    CHECK(w == 4 && h == 4 && rgba.size() == 64);
    CHECK(rgba[0] == 255 && rgba[1] == 0 && rgba[2] == 0 && rgba[3] == 255);
    CHECK(rgba[4] == 0 && rgba[6] == 255 && rgba[7] == 255);
    // DXT5: alpha a0 = 200, a1 = 0, all alpha indices 0 -> 200; colour all c0 (green 0x07E0).
    CHECK(skin::DecodeDds(dds("DXT5", { 200, 0, 0, 0, 0, 0, 0, 0, 0xE0, 0x07, 0x00, 0x00, 0, 0, 0, 0 }), rgba, w, h));
    CHECK(rgba[1] == 255 && rgba[0] == 0 && rgba[3] == 200 && rgba[63] == 200);
    CHECK(!skin::DecodeDds(std::string("not a dds"), rgba, w, h));
    // Mips: 4x4 -> 3 levels, BGRA order.
    const auto img = skin::BuildMips(rgba, 4, 4);
    CHECK(img.levels.size() == 3 && img.levels[2].size() == 4);
    CHECK(img.levels[0][1] == 255 && img.levels[0][2] == 0 && img.levels[0][3] == 200);
    skin::UvRect r{};
    CHECK(skin::SpriteUv(skin::kArrow, r) && r.w > 100.f && r.h > 50.f);
    CHECK(!skin::SpriteUv(999, r));

    // The real atlas from the player's texture pak, when the tests run inside the game folder.
    {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir = exe;
        std::wstring pak;
        if (std::wstring given; GivenGameDir(given), !given.empty()) dir = given + L"\\tests.exe";
        for (int up = 0; up < 5 && pak.empty(); ++up) {
            dir = dir.substr(0, dir.find_last_of(L"\\/"));
            const std::wstring cand = dir + L"\\data_textures_win32.pak";
            if (GetFileAttributesW(cand.c_str()) != INVALID_FILE_ATTRIBUTES) pak = cand;
        }
        if (!pak.empty()) {
            std::string atlas;
            CHECK(scit::menu::PakReadFile(pak, "textures/ui/ui_main_dm_01.dds", atlas));
            CHECK(skin::DecodeDds(atlas, rgba, w, h));
            CHECK(w == 2048 && h == 2048);
            std::printf("  skin: ui_main_dm_01.dds decoded from the game's pak (%ux%u)\n", w, h);
        } else {
            std::printf("  skin: game pak not found, real-atlas check skipped\n");
        }
    }

    // Config round trip of the v4 / v5 keys.
    scit::core::ModConfig c;
    c.music_source = 3;
    c.music_shuffle = false;
    c.music_mute = true;
    c.music_midi_boost = 1.4f;
    c.hud_corner = 1;
    c.gift_finder_mode = 1;
    c.checkpoint_travel = true;
    c.free_move = true;
    c.key_strafe = true;
    const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
    CHECK(back.music_source == 3 && !back.music_shuffle && back.music_mute && std::fabs(back.music_midi_boost - 1.4f) < 1e-3f);
    CHECK(back.hud_corner == 1 && back.gift_finder_mode == 1 && back.checkpoint_travel && back.free_move && back.key_strafe);
    {   // v45 A / D: the game's "forward" (or its slower "back") turned so that he goes where the keys say
        namespace st = scit::gameplay::strafe;
        CHECK(!st::Make(0, 1).on && !st::Make(0, 0).on);
        const struct { int x, y; float way; } cases[] = { { 1, 0, 90.f }, { -1, 0, -90.f }, { 1, 1, 45.f }, { -1, 1, -45.f }, { 1, -1, 135.f }, { -1, -1, -135.f } };
        for (const auto& k : cases) {
            const st::Plan p = st::Make(k.x, k.y);
            CHECK(p.on && p.forward != p.back && p.back == (k.y < 0) && std::fabs(p.travel - k.way) < 1e-3f);
            const float yaw = 30.f, a = (yaw + p.turn) * 0.017453292f, dir = p.back ? -1.f : 1.f;   // as the game moves him
            const float want = (yaw + k.way) * 0.017453292f;
            CHECK(std::fabs(std::sin(a) * dir - std::sin(want)) < 1e-4f && std::fabs(std::cos(a) * dir - std::cos(want)) < 1e-4f);
        }
        // v45: the length of a shader's code, with a comment that holds an end mark
        namespace sa = scit::rendering::shader_ahead;
        const DWORD ps[] = { 0xFFFF0300, 0x0002FFFE, 0x0000FFFF, 1, 0x02000001, 0x800F0800, 0x90E40000, 0x0000FFFF, 7 };
        CHECK(sa::CodeLength(ps, 9) == 8 && sa::CodeLength(ps, 7) == 0 && sa::CodeLength(ps + 1, 8) == 0);
    }
    CHECK(scit::core::ParseConfigToml("[Audio]\nmusic_source = 42\n").config.music_source == (scit::core::kDefinitive ? 10 : 8));
    CHECK(scit::core::ParseConfigToml("[Audio]\nmusic_midi_boost = 9.0\n").config.music_midi_boost == 2.0f);
    return 0;
}

// The game's menu font (FntInika.jff).
int TestGameFont() {
    namespace gf = scit::overlay::gamefont;
    // Synthetic font: two glyphs ('A' and 'V'), 'A' kerns -2 before 'V'; codepoints 0x41..0x56.
    std::string d = "ffdj";
    auto u16 = [&](int v) { d.push_back(char(v & 0xFF)); d.push_back(char((v >> 8) & 0xFF)); };
    auto u32 = [&](uint32_t v) { u16(int(v & 0xFFFF)); u16(int(v >> 16)); };
    u32(0); u32(5); u32(1);
    u16(2); u16(22); u16(22); u16(7); u16(18); u16(6); u16(0); u16(0x41); u16(0x56); u16(2);
    auto glyph = [&](int x0, int a, int b, int c, uint8_t chanByte, std::vector<std::pair<int, int>> kern) {
        u16(x0); u16(10); u16(x0 + b); u16(26); u16(a); u16(b); u16(c); u16(16); u16(-16 & 0xFFFF);
        u16(0); u16(0); u16(0);
        for (int i = 0; i < 4; ++i) d.push_back(char(i == chanByte ? 0xFF : 0));
        u16(int(kern.size())); u16(25); u32(0);
        for (auto& [cp, adj] : kern) { u16(cp); u16(adj & 0xFFFF); }
    };
    glyph(100, 0, 17, -1, 2, { { 'V', -2 } });
    glyph(200, 1, 15, 0, 1, {});
    for (int cp = 0x41; cp <= 0x56; ++cp) u16(cp == 'A' ? 0 : cp == 'V' ? 1 : 0xFFFF);
    gf::Font f;
    CHECK(gf::ParseJff(d, f));
    CHECK(f.size == 22 && f.ascent == 18 && f.descent == 6 && f.space == 7 && f.glyphs.size() == 2);
    const gf::Glyph* a = f.Find('A');
    CHECK(a && a->Advance() == 16 && a->channel == 2 && f.Kern(*a, 'V') == -2 && f.Kern(*a, 'A') == 0);
    CHECK(f.Find('V') && f.Find('V')->channel == 1 && !f.Find('B') && !f.Find('Z'));
    CHECK(!gf::ParseJff(std::string("nope"), f));

    // The real font when the tests run inside the game folder.
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe, pak;
    for (int up = 0; up < 5 && pak.empty(); ++up) {
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        if (GetFileAttributesW((dir + L"\\data_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES) pak = dir + L"\\data_win32.pak";
    }
    if (!pak.empty()) {
        std::string jff;
        gf::Font real;
        CHECK(scit::menu::PakReadFile(pak, "ui/FntInika.jff", jff) && gf::ParseJff(jff, real));
        CHECK(real.glyphs.size() == 658 && real.size == 22);
        const gf::Glyph* T = real.Find('T');
        CHECK(T && real.Find('a') && real.Find('?') && real.Kern(*T, 'o') < 0);
        std::printf("  font: FntInika.jff parsed (%zu glyphs)\n", real.glyphs.size());
    }
    return 0;
}

// v36: the key that closed a list stays hidden until the game itself has read it as released.
int TestKeyHold() {
    scit::input::KeyHold h;
    CHECK(!h.On());
    // The game's reads lag 3 frames behind the mod's; `hidden` = what the game gets, as its press counter would see it.
    for (int lag : { 0, 1, 3, 6 }) for (int held : { 1, 4, 30 }) for (double fps : { 30.0, 60.0, 144.0, 400.0 }) {
        scit::input::KeyHold k;
        const double dt = 1.0 / fps;
        if (lag * dt > 0.1) continue;
        double t = 10;
        k.Begin(t);
        int leaks = 0, f = 0;
        for (; f < 2000 && (k.On() || f < held + lag + 5); ++f, t += dt) {
            const bool raw = f >= lag && f < held + lag;   // the game's device
            k.Read(raw, t);
            leaks += raw && !k.On();
            k.Frame(f < held, t);                          // the mod's
        }
        CHECK(leaks == 0 && !k.On() && t - 10 < (held + lag + 4) * dt + 0.14);
    }
    for (double fps : { 60.0, 144.0 }) {   // v37: closed with a short press, pressed again 0.3 s later: that one is the game's
        scit::input::KeyHold k;
        const double dt = 1.0 / fps;
        k.Begin(10);
        for (double t = 10; t < 10.3; t += dt) { k.Read(t < 10.08, t); k.Frame(t < 10.08, t); }
        CHECK(!k.On());
    }
    h.Begin(5);                 // nobody reads the device: it still ends
    h.Frame(true, 6);
    CHECK(h.On());
    h.Frame(false, 6);
    CHECK(!h.On());
    return 0;
}

// v17: the menu's focus grid, and every text against its box.
int TestMenuV17() {
    namespace grid = scit::menu::grid;
    // 12 elements, three rows and OK on screen: 0..3 in order, everything else left out.
    const std::vector<int> order = { 4, 5, 7, 11 };
    const auto pos = grid::Positions(12, order);
    for (size_t k = 0; k < order.size(); ++k) CHECK(pos[size_t(order[k])] == uint32_t(k) << 16);
    CHECK(pos[0] == grid::kNone && pos[6] == grid::kNone && std::count(pos.begin(), pos.end(), grid::kNone) == 8);
    static_assert(grid::kNone == 0xFFFFFFFFu);   // x = y = -1: the game skips negatives
    CHECK(grid::Keep(order, 5) == 5);     // still there
    CHECK(grid::Keep(order, 6) == 5);     // its row went away: the one above
    CHECK(grid::Keep(order, 1) == 4);     // nothing above: the first
    CHECK(grid::Keep({}, 3) == -1);
    {   // v31: a text between buttons is no step of the focus
        int16_t e[5][2] = { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 } }, f[2] = { 0, 3 };
        int16_t* p[6] = { e[0], e[1], e[2], e[3], e[4], nullptr };
        CHECK(grid::Drop(p, 6, 2, f) && e[2][0] == -1 && e[2][1] == -1 && e[1][1] == 1 && e[3][1] == 2 && e[4][1] == 3 && f[1] == 2);
        CHECK(!grid::Drop(p, 6, 2, f) && !grid::Drop(p, 6, 5, f) && e[4][1] == 3 && f[1] == 2);
    }
    {   // v31: the best rank of a level in each set, per mode
        wchar_t me[MAX_PATH]{};
        GetModuleFileNameW(nullptr, me, MAX_PATH);
        std::wstring at = me;
        at = at.substr(0, at.find_last_of(L"\\/")) + (scit::core::kDefinitive ? L"\\santa-rosso-records.ini" : L"\\scit-records.ini");
        std::ofstream(at) << "hard_21_2_0 = 1 61.5\nhard_1_2_0 = 4 99\nlevel_2_2_4 = 0 50\nhard_31_2_0 = 0 134\nway_31_3_0 = 2 300\n";
        namespace gm = scit::gameplay::modes;
        CHECK(gm::BestRank(21, 0, 2, 0) == 1 && gm::BestRank(1, 0, 2, 0) == 4 && gm::BestRank(0, 2, 2, 4) == 0);
        CHECK(gm::BestRank(21, 0, 2, 4) == -1 && gm::BestRank(11, 0, 2, 0) == -1 && gm::BestRank(0, 1, 2, 4) == -1);
        CHECK(gm::BestRank(31, 0, 2, 0) == -1 && gm::BestRank(31, 0, 3, 0) == 2);   // a time of Homeward does not count for The Long Way Home
        DeleteFileW(at.c_str());
    }

    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);
    std::string jff;
    namespace gf = scit::overlay::gamefont;
    gf::Font font;
    if (!scit::menu::PakReadFile(dir + L"\\data_win32.pak", "ui/FntInika.jff", jff) || !gf::ParseJff(jff, font)) return 0;
    auto measure = [&](const std::wstring& t) {
        float w = 0;
        for (size_t i = 0; i < t.size(); ++i) {
            if (t[i] == L' ') { w += float(font.space); continue; }
            const gf::Glyph* g = font.Find(t[i]);
            if (!g) return -1.f;   // not in the game's font
            w += float(g->Advance() + font.Kern(*g, i + 1 < t.size() ? uint32_t(t[i + 1]) : 0u));
        }
        return w;
    };
    // Scales from the game's own screen (menu units per font unit), measured on captures of v16.
    const float kList = 470.f / measure(L"Chapter 3: Northern Lights");
    const float kHelp = 814.f / measure(L"A cold blue night under a bright moon.  Longer levels with stretches from other");
    const float kNote = 176.f / measure(L"A: open    B: close");
    const float kArrows = 2 * 75.f;   // a list row's or value's two arrows at its edges
    using T = scit::menu::MenuText;
    int bad = 0, n = 0;
    for (const T& t : scit::menu::AllTexts()) {
        ++n;
        const float w = measure(t.text);
        bool ok = w >= 0.f;
        float shown = 0.f, box = 0.f;
        switch (t.kind) {
        case T::Title: shown = w * kList; box = scit::menu::kListW; break;
        case T::List:  shown = w * kList; box = scit::menu::kListW - kArrows; break;
        case T::Label: shown = w * kList; box = scit::menu::kLabelW; break;
        case T::Value: shown = w * kList; box = scit::menu::kValueW - kArrows; break;
        case T::Note:  shown = w * kNote; box = scit::menu::kNoteW; break;
        case T::Small: shown = w * kHelp; box = scit::menu::kLevelInfoW; break;
        case T::Help: {   // two lines, broken at the spaces
            box = scit::menu::kHelpW;
            int lines = 1;
            std::wstring line, word;
            for (size_t i = 0; i <= t.text.size(); ++i) {
                if (i < t.text.size() && t.text[i] != L' ') { word += t.text[i]; continue; }
                const std::wstring next = line.empty() ? word : line + L" " + word;
                if (measure(next) * kHelp > box) { ++lines; line = word; } else line = next;
                word.clear();
            }
            ok = ok && lines <= 2;
            shown = measure(line) * kHelp;
            break;
        }
        }
        if (!ok || shown > box) {
            ++bad;
            std::printf("  menu text too wide (%.0f of %.0f, kind %d): %ls\n", double(shown), double(box), int(t.kind), t.text.c_str());
        }
    }
    std::printf("  menu texts: %d checked, %d too wide\n", n, bad);
    CHECK(bad == 0);
    return 0;
}

// v17.1: Adventure rules, present combo, pit rescue, the new settings.
int TestAdventureV171() {
    namespace a = scit::gameplay::adv;
    a::Hearts h;
    CHECK(h.now == 3 && h.Hurt() && h.Hurt() && h.now == 1 && !h.Hurt() && h.now == 0);   // the third hit is the game's death
    h.Refill();
    CHECK(h.now == 3 && !h.Heal());
    CHECK(h.Hurt() && h.Heal() && h.now == 3);
    h.Hurt();
    CHECK(!h.AddPiece() && !h.AddPiece() && !h.AddPiece() && h.AddPiece() && h.max == 4 && h.now == 4 && h.pieces == 0);
    for (int i = 0; i < 40; ++i) h.AddPiece();
    CHECK(h.max == a::kMaxHearts && h.pieces == 0);
    uint32_t seed = 12345;
    int drops = 0;
    a::Recovery recovery;
    for(int i=0;i<3;++i) CHECK(!recovery.Award(false,1,true));
    CHECK(recovery.Award(false,1,true));
    CHECK(!recovery.Award(false,1,true));
    CHECK(recovery.Award(true,1,true) && recovery.misses==0);
    for(int i=0;i<10;++i) CHECK(!recovery.Award(false,1,false));
    CHECK(!recovery.Award(true,0,true));
    CHECK(!recovery.Award(false,2,true) && recovery.misses==0);
    CHECK(!a::QueueSwing(1,true,true,.08,.4f));
    CHECK(a::QueueSwing(1,true,true,.10,.4f));
    CHECK(!a::QueueSwing(1,true,false,.10,.4f));
    CHECK(a::QueueSwing(2,true,true,.1,.4f));
    CHECK(!a::QueueSwing(2,false,true,.2,.4f));
    CHECK(!a::QueueSwing(4,true,true,.4,.4f));
    CHECK(a::PickTarget({{0,0,2},{.4f,0,2.7f,true}},0,1)==1);
    CHECK(a::PickTarget({{0,0,2},{0,0,-1,true},{0,2,1,true}},0,1)==0);
    scit::gameplay::brain::Rules timing;
    CHECK(timing.Sign()==scit::gameplay::brain::kSign);
    timing.adventureTiming=true;
    for(float pace : {1.f,1.25f,1.6f}) {
        timing.pace=pace;
        CHECK(std::abs(timing.Sign()/pace-.25f)<.001f);
    }
    for (int i = 0; i < 4000; ++i) drops += a::DropsHeart(seed) ? 1 : 0;
    CHECK(drops > 850 && drops < 1150);
    // Soft aim, facing +z.
    CHECK(a::PickTarget({}, 0.f, 1.f) == -1);
    // v19.3: from anywhere in aim range the step brings the creature into reach before the swing is through.
    for (float d = 0.f; d <= a::kAimRange; d += 0.1f) {
        const float s = a::StepTo(d);
        CHECK(s >= 0.f && s <= a::kAimStep && d - s <= a::Reach(1, true) && (d <= a::kAimStop || d - s >= a::kAimStop - 0.001f));
        CHECK(std::max(0.f, d - a::Reach(1, true)) / a::kLungeSpeed < a::HitTo(1));
    }
    CHECK(a::Reach(1, false) == 1.8f && a::Reach(3, false) == 1.8f && a::Reach(4, false) == 2.4f);   // the other modes as before
    CHECK(a::HitTo(1) <= a::kSwingLen * a::kSwingCut + 0.01);
    CHECK(std::fabs(a::SwingTime(1.2, 1.0, -1.0) - 0.2) < 1e-9 && std::fabs(a::SwingTime(1.13, 1.0, 1.1) - 0.1) < 1e-9 && std::fabs(a::SwingTime(1.3, 1.0, 1.1) - 0.25) < 1e-9);
    CHECK(std::fabs(a::PushAlong(5, 0, 0, 0, 10, 0, 1, 0, 0.8f) - 0.8f) < 1e-4f && std::fabs(a::PushAlong(5, 0, 0, 0, 10, 0, -1, 0, 0.8f) + 0.8f) < 1e-4f);
    CHECK(std::fabs(a::PushAlong(9.5f, 0, 0, 0, 10, 0, 1, 0, 0.8f) - 0.4f) < 1e-4f);   // never onto the waypoint
    CHECK(a::PushAlong(5, 0, 0, 0, 10, 0, 0, 1, 0.8f) == 0.f && a::PushAlong(5, 1, 0, 0, 10, 0, 1, 0, 0.8f) == 0.f && a::PushAlong(0, 0, 0, 0, 0, 0, 1, 0, 0.8f) == 0.f);
    CHECK(a::PickTarget({ { 0, 0, -1.5f } }, 0.f, 1.f) == -1);                        // behind
    CHECK(a::PickTarget({ { 0, 0, 5.5f }, { 0, 3.f, 2.f } }, 0.f, 1.f) == -1);         // too far, too high
    CHECK(a::PickTarget({ { 0, 0, 3.f }, { 0.3f, 0, 1.5f } }, 0.f, 1.f) == 1);        // the nearer one
    CHECK(a::PickTarget({ { 2.f, 0, 1.f }, { 0, 0, 2.6f } }, 0.f, 1.f) == 1);         // straight ahead beats the side
    a::Combo c;
    c.Add(1, 10.0);
    CHECK(c.count == 1 && !c.Running(10.0));
    c.Add(1, 12.0);
    CHECK(c.count == 2 && c.Running(14.4) && !c.Running(14.6));
    c.Add(1, 20.0);
    CHECK(c.count == 1);
    CHECK(std::string(a::ComboCall(2)).empty() && std::string(a::ComboCall(12)) == "HO HO HO!");
    CHECK(a::ComboPitch(1) == 1.f && a::ComboPitch(3) > a::ComboPitch(2) && std::fabs(a::ComboPitch(50) - 2.f) < 1e-4f);
    a::RescueGuard g;
    CHECK(g.Allow(100.0) && g.Allow(101.0) && g.Allow(102.0) && !g.Allow(103.0) && !g.Allow(104.9) && g.Allow(105.1));
    CHECK(a::CatchMargin(-1.f) >= 0.25f && a::CatchMargin(-20.f) > 3 * 20.f / 60.f && a::CatchMargin(-100.f) <= 2.f);

    scit::core::ModConfig m;
    CHECK(!m.pit_rescue && m.suit_colour == 0 && !m.present_combo);
    m.pit_rescue = true;
    m.suit_colour = 4;
    m.present_combo = true;
    m.game_mode = 4;
    const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(m)).config;
    CHECK(back.pit_rescue && back.suit_colour == 4 && back.present_combo && back.game_mode == 4);
    CHECK(!scit::core::EvaluateLeaderboardCompatibility(m).leaderboard_compatible);
    namespace ps = scit::core::presets;
    ps::Apply(m, 0);   // Classic = the original game, the Fun group too
    CHECK(!m.pit_rescue && m.suit_colour == 0 && !m.present_combo && m.game_mode == 0 && ps::Detect(m) == 0);
    CHECK(!m.chapter_tone);   // v29: the Hard chapters in the original colours
    m.chapter_tone = true;
    CHECK(ps::Detect(m) == 0);   // older settings files stay "Classic"
    m.chapter_tone = false;
    CHECK(!scit::core::ParseConfigToml(scit::core::SerializeConfigToml(m)).config.chapter_tone && scit::core::ParseConfigToml("").config.chapter_tone);
    m.suit_colour = 2;
    CHECK(ps::Detect(m) != 0);
    ps::Apply(m, 3);   // other styles leave the suit alone
    CHECK(m.suit_colour == 2 && ps::Detect(m) == 3);
    CHECK(!m.chapter_tone);
    ps::Apply(m, ps::kClassicPlus);   // Classic + 3D is the original game there too
    CHECK(m.suit_colour == 0 && ps::Detect(m) == ps::kClassicPlus);
    scit::core::ModConfig only;
    only.suit_colour = 3;
    only.present_combo = true;
    CHECK(scit::core::EvaluateLeaderboardCompatibility(only).leaderboard_compatible);   // looks only
    scit::gameplay::modes::Select(m, 4);
    CHECK(m.game_mode == 4 && std::wstring(ps::Name(ps::Detect(m))) == L"Classic + 3D" && m.santa_dash == 0);   // v21: a mode keeps the settings
    return 0;
}

// v18: the Team style's game side.
int TestTeam() {
    namespace k = scit::gameplay::teamm;
    CHECK(k::OnHead(0.3f, 1.6f, 0.2f, -4.f));
    CHECK(!k::OnHead(0.3f, 1.6f, 0.2f, 2.f) && !k::OnHead(0.f, 0.1f, 0.f, -4.f) && !k::OnHead(1.f, 1.6f, 0.f, -4.f) && !k::OnHead(0.f, 3.f, 0.f, -4.f));
    // Walking at the closed exit from 10 m away, straight and at an angle: never closer than 5 m, and free to leave.
    for (float angle : { 0.f, 0.3f, 1.2f }) {
        float x = 10.f, z = 0.f;
        for (int i = 0; i < 400; ++i) {
            const float l = std::sqrt(x * x + z * z);
            float dx = (-x / l * std::cos(angle) - z / l * std::sin(angle)) * 0.1f, dz = (-z / l * std::cos(angle) + x / l * std::sin(angle)) * 0.1f;
            k::Gate(-x, -z, 5.f, dx, dz);
            x += dx; z += dz;
            CHECK(std::sqrt(x * x + z * z) > 4.99f);
        }
        CHECK(std::sqrt(x * x + z * z) < 5.1f);
        float ox = 0.1f, oz = 0.f;
        k::Gate(-x, -z, 5.f, ox, oz);
        if (x > 0.f) CHECK(ox == 0.1f);
    }
    float dx = 0.f, dy = 0.f, dz = 0.f;
    k::Toward(0.f, 0.1f, 0.f, 20.f, 1.f / 60.f, dx, dy, dz);
    CHECK(dy == 0.1f);
    k::Toward(30.f, 0.f, 40.f, 20.f, 0.05f, dx, dy, dz);
    CHECK(std::fabs(std::sqrt(dx * dx + dz * dz) - 1.f) < 1e-4f);
    CHECK(k::Rank(0, 0) == 0 && k::Rank(1, 2) == 3 && k::Rank(3, 5) == 4);
    // Settings: Standard with every rule on by default; kept in the file; Classic goes back to Standard only.
    scit::core::ModConfig c;
    CHECK(c.coop_style == 0 && c.coop_bubble == 1 && c.coop_bubble_limit == 3 && c.coop_bounce && c.coop_twins && c.coop_exit && c.coop_combo && c.coop_rank);
    c.coop_style = 1;
    c.coop_bubble = 0;
    c.coop_twins = false;
    scit::core::presets::Apply(c, 3);
    CHECK(c.coop_style == 1 && c.coop_bubble == 0 && !c.coop_twins);
    scit::core::presets::Apply(c, 0);
    CHECK(c.coop_style == 0 && !c.coop_twins && scit::core::presets::Detect(c) == 0);
    c.ResetTeamRules();
    CHECK(c.coop_bubble == 1 && c.coop_twins);
    return 0;
}

// v17.2: lock-on rules.
int TestLockOn() {
    namespace k = scit::gameplay::lockm;
    // Facing +z (heading 0): right is +x.
    std::vector<k::Cand> list = { { 0, 0, 10.f }, { 1.f, 0, 4.f }, { 0, 0, -3.f }, { 0, 0, 16.f }, { 0, 5.f, 4.f }, { -3.f, 0, 5.f } };
    auto o = k::Order(list, 0.f, 1.f);
    CHECK(o.size() == 3 && o[0] == 1);                                 // behind, too far and too high are out
    CHECK(k::Order({}, 0.f, 1.f).empty());
    CHECK(k::Next(list, 0, 0.f, 1) == 1 && k::Next(list, 0, 0.f, -1) == 5);
    CHECK(k::Next({ { 0, 0, 4.f } }, 0, 0.f, 1) == -1);
    for (float h : { 0.f, 90.f, 200.f, -45.f }) {                      // the local axes turn with the heading
        const float s = std::sin(h * k::kDeg), c = std::cos(h * k::kDeg);
        const auto f = k::ToLocal(s, c, h), r = k::ToLocal(c, -s, h);
        CHECK(std::fabs(f.y - 1.f) < 1e-4f && std::fabs(f.x) < 1e-4f && std::fabs(r.x - 1.f) < 1e-4f && std::fabs(r.y) < 1e-4f);
        CHECK(k::Walk(f) == 1 && k::Walk(r) == 0 && k::Walk({ 0.f, -1.f }) == -1);
        CHECK(k::Dodge(f) == 0 && k::Dodge(r) == 2 && k::Dodge({ -1.f, 0.2f }) == 1 && k::Dodge({ 0.1f, -1.f }) == 3 && k::Dodge({ 0.1f, 0.f }) == 0);
    }
    // Circling right around a creature 3 m ahead for 5 s keeps the distance.
    float px = 0.f, pz = 0.f, circle = 0.f, worst = 0.f, travelled = 0.f;
    for (int i = 0; i < 300; ++i) {
        const float tx = 0.f - px, tz = 3.f - pz, h = std::atan2(tx, tz) / k::kDeg;
        const float sx = std::cos(h * k::kDeg), sz = -std::sin(h * k::kDeg);
        float vx = 0.f, vz = 0.f;
        k::Velocity(sx, sz, k::ToLocal(sx, sz, h), 6.f, tx, tz, circle, vx, vz);
        px += vx / 60.f; pz += vz / 60.f;
        travelled += std::sqrt(vx * vx + vz * vz) / 60.f;
        worst = std::max(worst, std::fabs(std::sqrt(px * px + (pz - 3.f) * (pz - 3.f)) - 3.f));
    }
    CHECK(worst < 0.5f && travelled > 15.f);
    float vx = 1.f, vz = 1.f;
    k::Velocity(0.1f, 0.f, { 0.1f, 0.f }, 6.f, 0.f, 3.f, circle, vx, vz);
    CHECK(vx == 0.f && vz == 0.f && circle == 0.f);
    // Dodges: never to a place without floor.
    CHECK(k::SafeReach(2.4f, [](float) { return true; }) == 2.4f);
    CHECK(k::SafeReach(2.4f, [](float m) { return m < 1.7f; }) == 1.2f);
    CHECK(k::SafeReach(2.4f, [](float m) { return m < 1.3f; }) == 0.f);
    CHECK(k::SafeReach(2.4f, [](float m) { return m < 1.0f || m > 2.0f; }) == 2.4f);   // a gap narrower than the hop
    CHECK(k::SafeReach(2.4f, [](float) { return false; }) == 0.f);
    CHECK(k::ArcTime(k::ArcOf(1)) < 0.5f && k::ArcTime(k::ArcOf(3)) < 0.8f);
    CHECK(k::Blocks(0.f, 1.f, 0.f, 2.f) && k::Blocks(0.f, 1.f, 1.f, 1.f) && !k::Blocks(0.f, 1.f, 2.f, 0.f) && !k::Blocks(0.f, 1.f, 0.f, -1.f));
    return 0;
}

// Experimental moves: pure helpers and config.
int TestExperimental() {
    namespace ex = scit::gameplay::exp;
    const float run = 6.f;
    CHECK(ex::NextHopSpeed(1, 5.f, run) == 5.f);                       // keep: the landing speed
    CHECK(std::fabs(ex::NextHopSpeed(2, 6.f, run) - 6.48f) < 1e-4f);    // build: +8 %
    CHECK(ex::NextHopSpeed(2, 9.5f, run) == 9.6f);                      // build: capped at 1.6x run
    CHECK(ex::NextHopSpeed(2, 12.f, run) == 12.f);                      // a dash-jump landing keeps its speed
    CHECK(ex::NextHopSpeed(1, 30.f, run) == 2.2f * run);                // never past the dash speed
    CHECK(ex::NextHopSpeed(1, 0.f, run) == 0.f);
    float nx = 0, nz = 0;
    CHECK(ex::WallAway(0.f, 0.1f, 1.f, 0.f, nx, nz) && nx == 0.f && nz == -1.f);   // against the attempted move
    CHECK(ex::WallAway(0.f, 0.f, 1.f, 0.f, nx, nz) && nx == -1.f && nz == 0.f);    // against the facing
    CHECK(!ex::WallAway(0.f, 0.f, 0.f, 0.f, nx, nz));
    CHECK(std::fabs(ex::YawFacing(1.f, 0.f) - 90.f) < 1e-3f && std::fabs(ex::YawFacing(0.f, 1.f)) < 1e-3f);
    CHECK(std::fabs(ex::LowGravityLift(1, 9.2f, 0.5f) - 1.84f) < 1e-4f && ex::LowGravityLift(0, 9.2f, 1.f) == 0.f);

    scit::core::ModConfig c;
    CHECK(!c.AnyExtraMove() && !c.AnyMove());
    c.exp_bunny_hop = 2; c.exp_wall_jump = true; c.exp_ground_pound = true; c.exp_super_bounce = true;
    c.exp_glide = true; c.exp_low_gravity = 1; c.exp_slide = true; c.exp_wall_run = true;
    CHECK(c.AnyExtraMove() && c.AnyMove());
    const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
    CHECK(back.exp_bunny_hop == 2 && back.exp_wall_jump && back.exp_ground_pound && back.exp_super_bounce && back.exp_glide &&
          back.exp_low_gravity == 1 && back.exp_slide && back.exp_wall_run);
    CHECK(scit::core::ParseConfigToml("[Gameplay]\nsanta_anims = true\n").config.feet_ground && !scit::core::ParseConfigToml("[Gameplay]\ngame_mode = 0\n").config.feet_ground &&
          !scit::core::ParseConfigToml("[Gameplay]\nsanta_anims = 1\nfeet_ground = false\n").config.feet_ground);
    CHECK(scit::core::ParseConfigToml("[Gameplay]\nsanta_anims = true\n").config.santa_anims == 1 && scit::core::ParseConfigToml("[Gameplay]\nsanta_anims = 2\n").config.santa_anims == 1);
    CHECK(scit::core::ParseConfigToml("[Gameplay]\nexp_bunny_hop = 9\nexp_low_gravity = -3\n").config.exp_bunny_hop == 2);
    return 0;
}

// v7: Santa's move clips, generated from the installed rig (skipped outside the game folder).
int TestMoveClips() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe, pak;
    for (int up = 0; up < 5 && pak.empty(); ++up) {
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        if (GetFileAttributesW((dir + L"\\data_assets_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES) pak = dir + L"\\data_assets_win32.pak";
    }
    if (pak.empty()) return 0;
    std::string crf, idleB, walkB, err;
    std::vector<santa_anim::Bone> bones;
    santa_anim::Clip idle, walk;
    CHECK(scit::menu::PakReadFile(pak, "assets/santa_claus_01.crf", crf) && santa_anim::ReadSkeleton(crf, bones, err));
    CHECK(bones.size() == 48);
    CHECK(scit::menu::PakReadFile(pak, "assets/santa_claus_idle_loop_01.caf", idleB) && santa_anim::Decode(idleB, idle, err));
    CHECK(scit::menu::PakReadFile(pak, "assets/santa_claus_walk_loop_01.caf", walkB) && santa_anim::Decode(walkB, walk, err));
    CHECK(santa_anim::Encode(idle) == idleB);   // exact round trip
    for (int id : { santa_anim::kMvKick, santa_anim::kMvPoundSpin, santa_anim::kMvPoundDrop, santa_anim::kMvPoundLand,
                    santa_anim::kMvHang, santa_anim::kMvClimb, santa_anim::kMvSlide, santa_anim::kMvLong, santa_anim::kMvLand,
                    santa_anim::kMvReady, santa_anim::kMvSideHopL, santa_anim::kMvSideHopR, santa_anim::kMvBack, santa_anim::kMvGuard,
                    santa_anim::kMvJumpAtk, santa_anim::kMvJumpAtkLand, santa_anim::kMvKnock,
                    santa_anim::kMvGlide, santa_anim::kMvGlideR, santa_anim::kMvGlideL, santa_anim::kMvGlideB }) {
        const santa_anim::Clip c = santa_anim::MakeMove(id, idle, bones);
        const bool ok = santa_anim::Validate(c, err);
        if (!ok) std::printf("  clip %s: %s\n", santa_anim::MoveClipName(id), err.c_str());
        CHECK(ok && c.duration > 0.f && c.tracks.size() == idle.tracks.size());
    }
    std::printf("  anim: 21 move clips built from Santa's rig\n");
    // v19.3: the swings. The sack sweeps the space in front of him, boots stay on the floor, the second goes on from the first.
    {
        auto joint = [&](const char* n) { for (size_t i = 0; i < bones.size(); ++i) if (bones[i].name == n) return i; return size_t(0); };
        const size_t tip = joint("Box28"), root0 = joint("Bip01"), toe[2] = { joint("Bip01LToe0"), joint("Bip01RToe0") };
        std::array<float, 4> last{};
        for (int id : { santa_anim::kMvSwipe1, santa_anim::kMvSwipe2, santa_anim::kMvFinish, santa_anim::kMvSpinAtk }) {
            const santa_anim::Clip c = santa_anim::MakeSwing(id, walk, idle, bones);
            const bool ok = santa_anim::Validate(c, err);
            if (!ok) std::printf("  swing %s: %s\n", santa_anim::MoveClipName(id), err.c_str());
            CHECK(ok && c.loop == 0 && c.tracks.size() == idle.tracks.size());
            float ahead = 0.f, slide = 0.f;
            std::array<float, 4> first[2]{};
            for (int k = 0; k <= 80; ++k) {
                const float u = float(k) / 80.f * 0.999f;
                const auto p = santa_anim::JointPositions(c, bones, u);
                ahead = std::max(ahead, p[root0][2] - p[tip][2]);
                for (const auto& q : p) CHECK(std::isfinite(q[0]) && std::fabs(q[0]) < 1.8f && std::fabs(q[2]) < 1.8f && q[1] > -0.3f && q[1] < 2.4f);
                if (id != santa_anim::kMvSpinAtk) for (int s = 0; s < 2; ++s) CHECK(p[toe[s]][1] > -0.02f);
                if (id == santa_anim::kMvSwipe1 || id == santa_anim::kMvSwipe2)
                    if (u > 0.3f && u < 0.76f) for (int s = 0; s < 2; ++s) {   // through the blow both boots hold their place
                        if (first[s][3] == 0.f) { first[s] = { p[toe[s]][0], 0.f, p[toe[s]][2], 1.f }; continue; }
                        slide = std::max(slide, std::hypot(p[toe[s]][0] - first[s][0], p[toe[s]][2] - first[s][2]));
                    }
                if ((id == santa_anim::kMvSwipe2 || id == santa_anim::kMvFinish) && k == 0)
                    CHECK(std::hypot(p[tip][0] - last[0], p[tip][1] - last[1], p[tip][2] - last[2]) < .035f);
            }
            last = santa_anim::JointPositions(c, bones, scit::gameplay::adv::kSwingCut)[tip];
            std::printf("  anim: %s, the sack %.2f m out ahead", santa_anim::MoveClipName(id), double(ahead * 1.5f));
            if (slide > 0.f) std::printf(", a planted boot moves %.0f mm", double(slide * 1500.f));
            std::printf("\n");
            CHECK(ahead * 1.5f > 1.1f);
            CHECK(slide < 0.06f);
        }
    }
    // v97: the moves of Adventure and Extra moves: no jolt inside a clip, the boots stay above the floor where he stands, the
    // eyes ahead, the one-shots end in the standing pose, and what holds goes round without a seam.
    {
        auto joint = [&](const char* n) { for (size_t i = 0; i < bones.size(); ++i) if (bones[i].name == n) return i; return size_t(0); };
        const size_t foot[2] = { joint("Bip01LFoot"), joint("Bip01RFoot") }, headJ = joint("Bip01Head"), eyes = joint("KnochenAugen");
        const auto rest = santa_anim::JointPositions(idle, bones, 0.f);
        auto apart = [](const auto& a, const auto& b) {
            float far1 = 0.f;
            for (size_t i = 0; i < a.size(); ++i) far1 = std::max(far1, std::hypot(a[i][0] - b[i][0], a[i][1] - b[i][1], a[i][2] - b[i][2]));
            return far1;
        };
        int stunts = 0;
        for (int id = 0; id < santa_anim::kMvCount; ++id) {
            if (!santa_anim::IsStunt(id)) continue;
            ++stunts;
            const santa_anim::Clip c = santa_anim::MakeStunt(id, idle, bones);
            const bool ok = santa_anim::Validate(c, err);
            if (!ok) std::printf("  move %s: %s\n", santa_anim::MoveClipName(id), err.c_str());
            CHECK(ok && c.loop == 0 && c.tracks.size() == idle.tracks.size() && !santa_anim::NeedsWalk(id));
            const bool stands = id == santa_anim::kMvGuard || id == santa_anim::kMvReady, holds = stands || id == santa_anim::kMvSlide || id == santa_anim::kMvWall;
            const bool ends = id == santa_anim::kMvJumpAtkLand || id == santa_anim::kMvPoundLand || id == santa_anim::kMvKnock ||
                              id == santa_anim::kMvSideHopL || id == santa_anim::kMvSideHopR;
            float step = 0.f;
            auto last = santa_anim::JointPositions(c, bones, 0.f);
            for (int k = 1; k <= 64; ++k) {
                const auto p = santa_anim::JointPositions(c, bones, float(k) / 64.f * 0.999f);
                if (!holds || float(k - 1) / 64.f >= santa_anim::kStanceIn) step = std::max(step, apart(p, last));   // (what holds comes up in 0.15 s)
                if (stands || ends) for (size_t f : foot) CHECK(p[f][1] > rest[f][1] - 0.03f);
                last = p;
            }
            CHECK(step < 0.30f);
            if (ends) CHECK(apart(last, rest) < 0.05f);
            if (holds) {
                const float seam = apart(santa_anim::JointPositions(c, bones, santa_anim::kStanceIn), last);
                CHECK(seam < 0.02f);
            }
            if (stands) {
                const float face = std::atan2(-(last[eyes][0] - last[headJ][0]), -(last[eyes][2] - last[headJ][2])) * 57.29578f;
                CHECK(std::fabs(face) < 12.f);
            }
            std::printf("  anim: %s (v97), largest step of a key %.0f mm\n", santa_anim::MoveClipName(id), double(step * 1500.f));
        }
        CHECK(stunts == 12);
    }
    // v44: the dive. It takes over from the jump at its top and gives back to the fall without a jolt; in between he is
    // stretched out along the way he goes, the sack behind him, and nothing jumps from one key to the next.
    {
        auto joint = [&](const char* n) { for (size_t i = 0; i < bones.size(); ++i) if (bones[i].name == n) return i; return size_t(0); };
        const size_t tip = joint("Box28"), headJ = joint("Bip01Head"), hips = joint("Bip01"), toe[2] = { joint("Bip01LToe0"), joint("Bip01RToe0") };
        const santa_anim::Clip jump = santa_anim::MakeJump(walk, idle, bones);
        const float ways[4][2] = { { 0.f, -1.f }, { 1.f, 0.f }, { -1.f, 0.f }, { 0.f, 1.f } };   // ahead is -z, his right +x or -x (below)
        const float rightX = santa_anim::JointPositions(idle, bones, 0.f)[toe[1]][0] > santa_anim::JointPositions(idle, bones, 0.f)[toe[0]][0] ? 1.f : -1.f;
        for (int w = 0; w < 4; ++w) {
            const int id = santa_anim::kMvDive + w;
            const santa_anim::Clip c = santa_anim::MakeDive(id, walk, idle, bones);
            const bool ok = santa_anim::Validate(c, err);
            if (!ok) std::printf("  dive %s: %s\n", santa_anim::MoveClipName(id), err.c_str());
            CHECK(ok && c.loop == 0 && c.tracks.size() == idle.tracks.size() && santa_anim::NeedsWalk(id) && !santa_anim::IsSwing(id));
            auto apart = [&](float u, float jumpAt) {
                const auto a = santa_anim::JointPositions(c, bones, u), b = santa_anim::JointPositions(jump, bones, jumpAt);
                float far1 = 0.f;
                for (size_t i = 0; i < a.size(); ++i) far1 = std::max(far1, std::hypot(a[i][0] - b[i][0], a[i][1] - b[i][1], a[i][2] - b[i][2]));
                return far1;
            };
            const float in = apart(0.f, 0.5f), out = apart(0.999f, 0.64f);
            float step = 0.f;
            auto last = santa_anim::JointPositions(c, bones, 0.f);
            for (int k = 1; k <= 48; ++k) {
                const auto p = santa_anim::JointPositions(c, bones, float(k) / 48.f * 0.999f);
                for (size_t i = 0; i < p.size(); ++i) {
                    CHECK(std::isfinite(p[i][0]) && std::fabs(p[i][0]) < 1.8f && std::fabs(p[i][2]) < 1.8f && p[i][1] > -0.3f && p[i][1] < 2.4f);
                    step = std::max(step, std::hypot(p[i][0] - last[i][0], p[i][1] - last[i][1], p[i][2] - last[i][2]));
                }
                last = p;
            }
            const auto p = santa_anim::JointPositions(c, bones, 0.45f);
            const float dx = ways[w][0] * rightX, dz = ways[w][1];
            auto along = [&](size_t i) { return (p[i][0] - p[hips][0]) * dx + (p[i][2] - p[hips][2]) * dz; };
            std::printf("  anim: %s, head %.2f m ahead, sack %.2f, boots %.2f %.2f, largest step of a key %.0f mm, seams %.0f %.0f mm\n", santa_anim::MoveClipName(id),
                        double(along(headJ) * 1.5f), double(along(tip) * 1.5f), double(along(toe[0]) * 1.5f), double(along(toe[1]) * 1.5f), double(step * 1500.f), double(in * 1500.f), double(out * 1500.f));
            CHECK(along(headJ) > 0.1f && along(tip) < -0.1f && along(toe[0]) < 0.f && along(toe[1]) < 0.f);
            CHECK(in < 0.02f && out < 0.05f && step < 0.3f);
        }
    }
    // Deluxe: the dash on the ground (over his boots, the sack behind him, no boot through the floor), a pad's throw and a long
    // fall (loops that close and never stand still), and landings and stops that begin where the fall and the run left him.
    {
        auto joint = [&](const char* n) { for (size_t i = 0; i < bones.size(); ++i) if (bones[i].name == n) return i; return size_t(0); };
        const size_t tip = joint("Box28"), headJ = joint("Bip01Head"), hips = joint("Bip01"), hand = joint("Bip01LHand"), toe[2] = { joint("Bip01LToe0"), joint("Bip01RToe0") }, foot[2] = { joint("Bip01LFoot"), joint("Bip01RFoot") };
        const auto rest = santa_anim::JointPositions(idle, bones, 0.f);
        const santa_anim::Clip jump = santa_anim::MakeJump(walk, idle, bones, true);
        auto apart = [&](const santa_anim::Clip& a, float ua, const santa_anim::Clip& b, float ub) {
            const auto p = santa_anim::JointPositions(a, bones, ua), q = santa_anim::JointPositions(b, bones, ub);
            float far1 = 0.f;
            for (size_t i = 0; i < p.size(); ++i) far1 = std::max(far1, std::hypot(p[i][0] - q[i][0], p[i][1] - q[i][1], p[i][2] - q[i][2]));
            return far1;
        };
        auto steps = [&](const santa_anim::Clip& c, float& least) {   // the largest and the smallest way of any joint in 1/48 of the clip
            float most = 0.f;
            least = 9.f;
            for (int k = 0; k < 48; ++k) { const float s = apart(c, float(k) / 48.f, c, float(k + 1) / 48.f * 0.9999f); most = std::max(most, s); least = std::min(least, s); }
            return most;
        };
        float least = 0.f;
        for (int id = santa_anim::kMvGlide; id <= santa_anim::kMvDiveB; ++id) {
            const santa_anim::Clip c = santa_anim::MakeDive(id, walk, idle, bones, true);
            CHECK(santa_anim::Validate(c, err) && c.loop == 0 && c.tracks.size() == idle.tracks.size());
            CHECK(steps(c, least) < 0.3f);
            if (id > santa_anim::kMvGlideB) continue;
            float low = 9.f;
            for (int k = 0; k <= 48; ++k) { const auto p = santa_anim::JointPositions(c, bones, float(k) / 48.f * 0.9999f); for (int s = 0; s < 2; ++s) low = std::min({ low, p[toe[s]][1] - rest[toe[s]][1], p[foot[s]][1] - rest[foot[s]][1] }); }
            const auto p = santa_anim::JointPositions(c, bones, 0.55f);
            std::printf("  anim: Deluxe %s, sack %.2f m behind, lowest boot %.0f mm\n", santa_anim::MoveClipName(id), double(std::hypot(p[tip][0] - p[hips][0], p[tip][2] - p[hips][2]) * 1.5f), double(low * 1500.f));
            CHECK(low > -0.02f);
            if (id == santa_anim::kMvGlide) CHECK(p[headJ][2] < p[hips][2] - 0.1f && p[tip][2] > p[hips][2] + 0.2f);   // ahead is -z
        }
        for (bool falling : { false, true }) {
            const santa_anim::Clip c = santa_anim::MakeAir(walk, idle, bones, falling);
            const float most = steps(c, least), seam = apart(c, 0.f, c, 0.9999f), join = apart(c, 0.f, jump, falling ? 0.97f : 0.22f);
            std::printf("  anim: Deluxe %s, steps %.0f to %.0f mm, seam %.1f, from the jump %.0f mm\n", falling ? "long fall" : "thrown up", double(least * 1500.f), double(most * 1500.f), double(seam * 1500.f), double(join * 1500.f));
            CHECK(santa_anim::Validate(c, err) && c.loop == 1 && seam < 0.004f && least > 0.004f && most < 0.12f);
            const auto bad = santa_anim::PoseProblems(c, idle, bones, 1.f, 0.f);
            for (const auto& b : bad) std::printf("  %s\n", b.c_str());
            CHECK(bad.empty());
            for (int k = 0; k < 24 && !falling; ++k) { const auto p = santa_anim::JointPositions(c, bones, float(k) / 24.f); CHECK(p[hand][1] > p[headJ][1]); }   // waving over his head
        }
        for (int hard = 0; hard < 2; ++hard) {   // the arm is still up as the boots touch
            const santa_anim::Clip c = santa_anim::MakeStand(idle, bones, hard ? santa_anim::kStLandHard : santa_anim::kStLand, true, &walk);
            const float up = santa_anim::JointPositions(c, bones, 0.f)[hand][1], end = santa_anim::JointPositions(jump, bones, 0.9999f)[hand][1];
            CHECK(santa_anim::Validate(c, err) && std::fabs(up - end) < 0.05f && steps(c, least) < 0.12f && apart(c, 0.9999f, idle, 0.f) < 0.02f);
        }
        for (bool left : { false, true }) { const santa_anim::Clip c = santa_anim::MakeStop(idle, bones, left, &walk); CHECK(santa_anim::Validate(c, err) && steps(c, least) < 0.06f && apart(c, 0.9999f, idle, 0.f) < 0.02f); }
        CHECK(santa_anim::Validate(santa_anim::MakeSomersault(walk, idle, bones, true), err));
        for (int id = 0; id < santa_anim::kExCount; ++id) {   // on the spot: from the standing pose and back to it, no boot through the floor, nothing jumps
            const santa_anim::Clip c = santa_anim::MakeExtra(walk, idle, bones, id);
            const float most = steps(c, least), in = apart(c, 0.f, id == santa_anim::kExWobble ? jump : idle, id == santa_anim::kExWobble ? 0.9999f : 0.f), out = apart(c, 0.9999f, idle, 0.f);
            float low = 9.f, high = -9.f, fist = -9.f;
            for (int k = 0; k <= 96; ++k) {
                const auto p = santa_anim::JointPositions(c, bones, float(k) / 96.f * 0.9999f);
                for (int s = 0; s < 2; ++s) { low = std::min(low, p[toe[s]][1] - rest[toe[s]][1]); high = std::max(high, p[toe[s]][1] - rest[toe[s]][1]); }
                fist = std::max(fist, p[hand][1] - p[headJ][1]);
            }
            std::printf("  anim: Deluxe extra %d, largest step %.0f mm, out %.0f mm, boots %.0f to %.0f mm\n", id, double(most * 1500.f), double(out * 1500.f), double(low * 1500.f), double(high * 1500.f));
            CHECK(santa_anim::Validate(c, err) && c.loop == 0 && std::fabs(c.duration - santa_anim::kExtraTime[id]) < 1e-4f && c.duration == scit::anim::loco::kExtraLength[id]);
            CHECK(most < (id == santa_anim::kExCheer ? 0.28f : 0.16f) && out < 0.03f && low > -0.02f);
            if (id != santa_anim::kExWobble) CHECK(in < 0.03f);
            if (id == santa_anim::kExCheer) CHECK(fist > 0.08f && high > 0.1f);
            if (id == santa_anim::kExStamp) CHECK(high > 0.05f);
        }
    }
    // v18.1: the sidesteps. A planted boot stays on its spot of the floor, the legs reach it, the two sides are alike,
    // and the loop closes.
    const float plant = santa_anim::PlantPhase(walk, bones, false);
    auto bone = [&](const char* n) { for (size_t i = 0; i < bones.size(); ++i) if (bones[i].name == n) return i; return size_t(0); };
    const size_t ball[2] = { bone("Bip01LToe0"), bone("Bip01RToe0") };
    float worst = 0.f;
    const ULONGLONG t0 = GetTickCount64();
    for (int k = 0; k < 20; ++k) santa_anim::MakeSideGait(walk, idle, bones, 90.f, santa_anim::RunSideGait());
    std::printf("  anim: 20 sidesteps built in %llu ms\n", GetTickCount64() - t0);
    for (const santa_anim::SideGait& g : { santa_anim::WalkSideGait(), santa_anim::RunSideGait() })
        for (float a : scit::gameplay::lockm::kSideAngles)
            for (float angle : { -a, a }) {
                const santa_anim::Clip c = santa_anim::MakeSideGait(walk, idle, bones, angle, g);
                const bool ok = santa_anim::Validate(c, err);
                if (!ok) std::printf("  sidestep %.0f: %s\n", double(angle), err.c_str());
                CHECK(ok && c.loop == 1 && c.tracks.size() == idle.tracks.size());
                const float v = g.speed / 1.5f * c.duration, rad = angle * 3.14159265f / 180.f;   // units a cycle
                for (int s = 0; s < 2; ++s) {
                    float x0 = 0.f, z0 = 0.f;
                    for (int k = 0; k <= 10; ++k) {   // the middle of its planting (it lands and leaves at the ends)
                        const float q = g.duty * (0.25f + 0.5f * float(k) / 10.f);
                        float u = plant + (s ? 0.5f : 0.f) + q;
                        u -= std::floor(u);
                        const auto p = santa_anim::JointPositions(c, bones, u)[ball[s]];
                        const float x = p[0] - std::sin(rad) * v * q, z = p[2] - std::cos(rad) * v * q;
                        if (!k) { x0 = x; z0 = z; }
                        worst = std::max(worst, std::sqrt((x - x0) * (x - x0) + (z - z0) * (z - z0)));
                        CHECK(p[1] > -0.01f && p[1] < 0.03f);
                    }
                }
            }
    std::printf("  anim: 20 sidesteps, a planted boot moves %.1f mm on the floor at most\n", double(worst * 1500.f));
    CHECK(worst < 0.02f);
    // v19: the Enhanced animations: the same for straight ahead and back, and the standing and jumping clips.
    float worst19 = 0.f;
    auto check = [&](const santa_anim::Clip& c, const char* what) {
        const bool ok = santa_anim::Validate(c, err);
        if (!ok) std::printf("  %s: %s\n", what, err.c_str());
        CHECK(ok && c.tracks.size() == idle.tracks.size());
        for (int k = 0; k <= 40; ++k)   // the legs stay whole, also in between the keys
            for (const auto& p : santa_anim::JointPositions(c, bones, float(k) / 40.f * 0.999f)) CHECK(std::fabs(p[0]) < 1.2f && p[1] > -0.3f && p[1] < 2.2f && std::fabs(p[2]) < 1.2f);
        return 0;
    };
    struct Dir { santa_anim::SideGait g; float angle; };
    for (const Dir& w : { Dir{ santa_anim::AheadWalk(), 0.f }, Dir{ santa_anim::AheadJog(), 0.f }, Dir{ santa_anim::AheadRun(), 0.f }, Dir{ santa_anim::AheadSprint(), 0.f },
                          Dir{ santa_anim::BackWalk(), 180.f }, Dir{ santa_anim::BackRun(), 180.f } }) {
        const santa_anim::Clip c = santa_anim::MakeSideGait(walk, idle, bones, w.angle, w.g);
        if (check(c, "gait")) return 1;
        CHECK(c.loop == 1);
        const float v = w.g.speed / 1.5f * c.duration, way = w.angle > 90.f ? 1.f : -1.f;
        for (int s = 0; s < 2; ++s) {
            float z0 = 0.f;
            for (int k = 0; k <= 10; ++k) {
                const float q = w.g.duty * (0.25f + 0.5f * float(k) / 10.f);
                float u = plant + (s ? 0.5f : 0.f) + q;
                u -= std::floor(u);
                const auto p = santa_anim::JointPositions(c, bones, u)[ball[s]];
                const float z = p[2] + way * v * q;
                if (!k) z0 = z;
                worst19 = std::max(worst19, std::fabs(z - z0));
                CHECK(p[1] > -0.015f && p[1] < 0.035f);
            }
        }
    }
    std::printf("  anim: 6 gaits ahead and back, a planted boot moves %.1f mm at most\n", double(worst19 * 1500.f));
    CHECK(worst19 < 0.0134f);   // 2 cm
    {   // v22: "Enhanced v20" keeps exactly the clips of v20 (fingerprints taken from that version).
        const auto print = [](const santa_anim::Clip& c) {
            uint32_t h = 2166136261u;
            const auto add = [&h](float v) { const int q = int(std::lround(v * 500.f)); for (int b = 0; b < 4; ++b) h = (h ^ uint32_t(q >> (8 * b) & 255)) * 16777619u; };
            for (const auto& v : c.values) for (int i = 0; i < int(sizeof v / sizeof(float)); ++i) add(reinterpret_cast<const float*>(&v)[i]);
            add(c.duration);
            return h;
        };
        const uint32_t got[] = { print(santa_anim::MakeSideGait(walk, idle, bones, 0.f, santa_anim::AheadWalk())), print(santa_anim::MakeSideGait(walk, idle, bones, 0.f, santa_anim::AheadJog())),
                                 print(santa_anim::MakeSideGait(walk, idle, bones, 0.f, santa_anim::AheadRun())), print(santa_anim::MakeSideGait(walk, idle, bones, 0.f, santa_anim::AheadSprint())),
                                 print(santa_anim::MakeSideGait(walk, idle, bones, 180.f, santa_anim::BackWalk())), print(santa_anim::MakeSideGait(walk, idle, bones, 180.f, santa_anim::BackRun())),
                                 print(santa_anim::MakeSideGait(walk, idle, bones, 90.f, santa_anim::RunSideGait())), print(santa_anim::MakeStand(idle, bones, santa_anim::kStSettle)) };
        const uint32_t v20[] = { 0x689724d1, 0xf22b8643, 0x5c127759, 0x6e959dbf, 0x59b48792, 0xd02eef02, 0x9f053bfc, 0xbea8d51f };
        for (int i = 0; i < 8; ++i) CHECK(got[i] == v20[i]);
    }
    {   // v22: the new footwork. Planted boots stay put: along the ground, and turning about his middle.
        float go = 0.f, spin = 0.f, low = 1.f;
        int gaitIndex=0;
        for (const auto& base : { santa_anim::StepWalk(), santa_anim::StepJog(), santa_anim::StepRun(), santa_anim::StepSprint() }) {
            const auto upgraded=santa_anim::PlusGait(base,gaitIndex++);
            for(const auto& g:{base,upgraded}){
                const santa_anim::Clip c = santa_anim::MakeSideGait(walk, idle, bones, 0.f, g);
                if (check(c, "step")) return 1;
                for (int s = 0; s < 2; ++s) {
                    float z0 = 0.f;
                    for (int k = 0; k <= 10; ++k) {
                        const float q = g.duty * (g.flat + (0.68f - g.flat) * float(k) / 10.f);
                        float u = plant + (s ? 0.5f : 0.f) + q;
                        u -= std::floor(u);
                        const auto p = santa_anim::JointPositions(c, bones, u)[ball[s]];
                        const float z = p[2] - g.speed / 1.5f * c.duration * q;
                        if (!k) z0 = z;
                        go = std::max(go, std::fabs(z - z0));
                        CHECK(p[1] > -0.015f && p[1] < 0.035f);
                    }
                }
                const auto a = santa_anim::JointPositions(c, bones, 0.f), b = santa_anim::JointPositions(c, bones, 0.99999f);
                for (size_t i = 0; i < a.size(); ++i) for (int x = 0; x < 3; ++x) CHECK(std::fabs(a[i][x] - b[i][x]) < 0.002f);
            }
        }
        for (int right = 0; right < 2; ++right) {
            const santa_anim::Clip c = santa_anim::MakeTurnSteps(idle, bones, right == 1);
            if (check(c, "turn")) return 1;
            for (int s = 0; s < 2; ++s) {
                float x0 = 0.f, z0 = 0.f;
                for (int k = 0; k <= 10; ++k) {
                    const float q = 0.62f * (0.05f + 0.68f * float(k) / 10.f);
                    float u = (s ? 0.5f : 0.f) + q;
                    u -= std::floor(u);
                    const auto at = santa_anim::JointPositions(c, bones, u);
                    const auto mid = santa_anim::JointPositions(idle, bones, 0.f)[0];
                    const float t = (right ? 1.f : -1.f) * santa_anim::kTurnSpeed * c.duration * q * 3.14159265f / 180.f;   // how far he has turned
                    const float px = at[ball[s]][0] - mid[0], pz = at[ball[s]][2] - mid[2];
                    const float x = px * std::cos(t) + pz * std::sin(t), z = -px * std::sin(t) + pz * std::cos(t);
                    if (!k) { x0 = x; z0 = z; }
                    spin = std::max(spin, std::hypot(x - x0, z - z0));
                    low = std::min(low, at[ball[s]][1]);
                }
            }
        }
        {   // v22.1: the legs fitted to the floor, on Santa's own skeleton in every gait and standing
            namespace ff = scit::anim::footfit;
            namespace sk2 = scit::anim::skin;
            std::vector<std::array<float, 16>> inverse;
            std::string why2;
            CHECK(sk2::ReadBindMatrices(crf, inverse, why2) && inverse.size() == 48);
            const ff::Bind bind = ff::BindPositions(inverse);
            const auto skin = [&](const santa_anim::Clip& c, float u) {
                std::vector<santa_anim::Vec4> pos, rot;
                santa_anim::JointPose(c, bones, u, pos, rot);
                std::vector<sk2::Bone34> m(47);
                for (size_t i = 0; i < m.size(); ++i) {
                    const auto turn = [&](ff::V r) {
                        const auto& q = rot[i];
                        const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
                        return ff::V{ r[0] + 2 * (q[1] * cz - q[2] * cy), r[1] + 2 * (q[2] * cx - q[0] * cz), r[2] + 2 * (q[0] * cy - q[1] * cx) };
                    };
                    for (size_t j = 0; j < 3; ++j) {
                        const ff::V col = turn({ inverse[i][j * 4], inverse[i][j * 4 + 1], inverse[i][j * 4 + 2] });
                        for (size_t k = 0; k < 3; ++k) m[i].r[k][j] = col[k];
                    }
                    const ff::V t = turn({ inverse[i][12], inverse[i][13], inverse[i][14] });
                    for (size_t k = 0; k < 3; ++k) m[i].r[k][3] = t[k] + pos[i][k];
                }
                return m;
            };
            const santa_anim::Clip stand = santa_anim::MakeStand(idle, bones, santa_anim::kStBreathe);
            {   // the rabbit's bouncier steps: exactly as fast, exactly as many; and Santa's eyes are the file's until something is near, then his gaze moves
                for (int i = 0; i < 4; ++i) {
                    const santa_anim::SideGait plain = santa_anim::StepRun(), hop = santa_anim::HopGait(plain, i);
                    CHECK(hop.speed == plain.speed && hop.cycle == plain.cycle && hop.bob > plain.bob && hop.duty < plain.duty && hop.duty > 0.1f);
                }
                std::vector<uint8_t> eye(128 * 128 * 4, 255), open, aside;
                for (int y = 50; y < 78; ++y) for (int x = 50; x < 78; ++x) eye[size_t(y * 128 + x) * 4] = 0;
                scit::anim::life::State st;
                scit::anim::life::EyePicture(eye, 128, 128, st, open);
                st.shut = 1.f;
                CHECK(open == eye);
                st.eyeYaw = 20.f;
                scit::anim::life::EyePicture(eye, 128, 128, st, aside);
                CHECK(aside.size() == eye.size() && aside != eye && std::count(aside.begin(), aside.end(), uint8_t(0)) == std::count(eye.begin(), eye.end(), uint8_t(0)));
            }
            {   // what hangs on him: comes to rest where the clip has it, bends only so far, the same at every picture rate; he blinks
                namespace li = scit::anim::life;
                std::vector<std::string> names;
                std::vector<int> parents;
                for (const auto& b : bones) { names.push_back(b.name); parents.push_back(b.parent); }
                const li::Body body = li::Know(names, parents, inverse);
                CHECK(bool(body) && !body.rabbit && body.links.size() == 10);
                const auto pose = skin(stand, 0.f);
                const auto far1 = [&](const std::vector<sk2::Bone34>& a, const std::vector<sk2::Bone34>& b, size_t bone) { return ff::Len(ff::At(a[bone], bind[bone] + ff::V{ 0.f, 0.f, 0.05f }) - ff::At(b[bone], bind[bone] + ff::V{ 0.f, 0.f, 0.05f })); };
                const auto run = [&](float rate, float until, float& most, int& blinks) {
                    li::State st;
                    auto m = pose;
                    most = 0.f; blinks = 0;
                    bool shut = false;
                    for (int k = 0; k <= int(until * rate); ++k) {   // stands, dashes 6 m aside, jumps, stands again
                        const float t = float(k) / rate, d = std::clamp(t - 1.f, 0.f, 0.6f), j = std::clamp(t - 2.f, 0.f, 0.7f);
                        li::Motion mo;
                        mo.dt = k ? 1.f / rate : 0.f; mo.turn = 180.f;
                        mo.feet = { 10.f * d, 6.f * j - 6.f / 0.7f * j * j, 3.f };
                        mo.ground = !(j > 0.f && j < 0.7f);
                        li::Step(body, st, pose, mo);
                        m = pose;
                        li::Apply(body, st, m);
                        most = std::max({ most, far1(m, pose, 31), far1(m, pose, 15) });
                        for (const auto& b : m) for (const auto& row : b.r) for (float f : row) if (!std::isfinite(f)) most = 1e9f;
                        if ((st.shut > 0.6f) != shut) { shut = !shut; blinks += shut; }
                    }
                    return m;
                };
                float most = 0.f, most2 = 0.f, off = 0.f;
                int blinks = 0, blinks2 = 0;
                const auto rest = run(60.f, 12.f, most, blinks);
                for (size_t bone : { size_t(31), size_t(15) }) off = std::max(off, far1(rest, pose, bone));
                CHECK(most > 0.03f && most < 0.45f);
                CHECK(blinks >= 2 && blinks <= 9);
                const auto a60 = run(60.f, 1.4f, most, blinks), a240 = run(240.f, 1.4f, most2, blinks2);
                printf("  life: hat and sack swing up to %.3f, rest %.4f off, 60 and 240 pictures a second %.4f and %.4f apart\n", double(most2), double(off), double(far1(a60, a240, 31)), double(far1(a60, a240, 15)));
                CHECK(far1(a60, a240, 31) < 0.03f && far1(a60, a240, 15) < 0.03f);
                CHECK(off < 0.02f);
            }
            std::vector<santa_anim::Clip> clips{ stand, santa_anim::MakeTurnSteps(idle, bones, true) };
            for (const santa_anim::SideGait& g : { santa_anim::StepWalk(), santa_anim::StepJog(), santa_anim::StepRun(), santa_anim::StepSprint() }) clips.push_back(santa_anim::MakeSideGait(walk, idle, bones, 0.f, g));
            float offFlat = 0.f, missed = 0.f, longer = 0.f, jump = 0.f, tiltOff = 0.f;
            float perScene[14] = {};
            int worstScene = -1, wrongKnee = 0, short2 = 0, n2 = 0;
            for (size_t ci = 0; ci < clips.size(); ++ci)
                for (int scene = 0; scene < 14; ++scene) {
                    std::vector<sk2::Bone34> last;
                    for (int k = 0; k <= 60; ++k) {
                        const auto was = skin(clips[ci], float(k) / 60.f * 0.9999f);
                        CHECK(ff::IsSkeleton(was, bind));
                        if(!ci && !scene && !k){
                            auto body=was;body.resize(ff::kBones);
                            {   // the game gives 47 bones; the 48th carries a part of the right boot, and has to follow the toe
                                auto whole=body;
                                CHECK(ff::ToeTip(whole) && whole.size()==ff::kBones+1 && !ff::ToeTip(whole));
                                for(const auto& c:clips) for(int f=0;f<12;++f) {
                                    const float u=float(f)/12.f;
                                    std::vector<santa_anim::Vec4> pos,rot; santa_anim::JointPose(c,bones,u,pos,rot);
                                    auto given=skin(c,u); CHECK(given.size()==ff::kBones && ff::ToeTip(given));
                                    CHECK(ff::Len(ff::At(given[47],bind[47])-ff::V{pos[47][0],pos[47][1],pos[47][2]})<.004f);
                                }
                            }
                            ff::Tailor(body,bind);
                            CHECK(ff::ScaleOf(body[26])>ff::ScaleOf(was[26]));
                            for(int j:{5,6,7,12,18,19,20,26,40,45})
                                CHECK(ff::Len(ff::At(body[j],bind[j])-ff::At(was[j],bind[j]))<.0001f);
                        }
                        ff::Ground g[2];
                        for (int s = 0; s < 2; ++s) {
                            const ff::Leg leg = ff::LegOf(was, bind, s);
                            if (scene >= 1 && scene <= 8) {   // slopes of 10, 18, 26, 35 degrees: ahead up, and up to his right
                                const float a = float(10 + (scene - 1) / 2 * 8 + (scene >= 7 ? 1 : 0)) * 0.0174533f;
                                g[s].n = scene % 2 ? ff::V{ 0, std::cos(a), std::sin(a) } : ff::V{ std::sin(a), std::cos(a), 0 };
                                g[s].up = -(g[s].n[0] * leg.ankle[0] + g[s].n[2] * leg.ankle[2]) / g[s].n[1];
                            } else if (scene >= 9) {          // steps: one boot up or down by 10 to 25 cm
                                const float h[5][2] = { { 0.1f, 0.f }, { 0.f, 0.2f }, { -0.15f, 0.f }, { 0.f, -0.25f }, { 0.12f, -0.12f } };
                                g[s].up = h[scene - 9][s] / 1.5f;
                            }
                        }
                        auto m = was;
                        ff::Fit(m, bind, g);
                        if (scene == 0) for (size_t i = 0; i < m.size(); ++i) offFlat = std::max(offFlat, ff::Len(ff::At(m[i], bind[i]) - ff::At(was[i], bind[i])));
                        CHECK(ff::IsSkeleton(m, bind));
                        for (int s = 0; s < 2; ++s) {
                            const ff::Leg a = ff::LegOf(was, bind, s), b = ff::LegOf(m, bind, s);
                            CHECK(b.hip[1] < a.hip[1] + 0.06f);
                            longer = std::max({ longer, std::fabs(ff::Len(b.knee - b.hip) - ff::Len(a.knee - a.hip)), std::fabs(ff::Len(b.ankle - b.knee) - ff::Len(a.ankle - a.knee)) });
                            const bool down = std::min(a.ankle[1] - ff::kSantaBones.ankleHigh, a.ball[1] - ff::kSantaBones.ballHigh) < 0.004f;
                            if (down) {   // the ball of a planted boot lies on its floor
                                ++n2;
                                const float floor = g[s].up - (g[s].n[0] * (b.ball[0] - a.ankle[0]) + g[s].n[2] * (b.ball[2] - a.ankle[2])) / g[s].n[1];
                                const float over = std::fabs((b.ball[1] - floor) * g[s].n[1] - a.ball[1]);
                                if (ci == 0) { if (over > missed) { missed = over; worstScene = scene; } perScene[scene] = std::max(perScene[scene], over * 1500.f); }
                                else if (over > 0.0067f) ++short2;
                            }
                            // The knee bends toward the boot's tip, unless the step itself had it elsewhere.
                            const auto front = [](const ff::Leg& l) {
                                const ff::V way = ff::Norm(l.ankle - l.hip), out = (l.knee - l.hip) - way * ff::Dot(l.knee - l.hip, way);
                                return ff::Dot(out, ff::Norm(ff::V{ l.ball[0] - l.ankle[0], 0.f, l.ball[2] - l.ankle[2] }));
                            };
                            if (front(b) < -0.01f && front(a) > -0.005f) ++wrongKnee;
                        }
                        if (!last.empty() && ci == 0) for (size_t i = 0; i < m.size(); ++i) jump = std::max(jump, ff::Len(ff::At(m[i], bind[i]) - ff::At(last[i], bind[i])));
                        last = m;
                    }
                }
            (void)tiltOff;
            if (missed > 0.0067f) { std::printf("  worst scene %d:", worstScene); for (float v : perScene) std::printf(" %.0f", double(v)); std::printf("\n"); }
            std::printf("  anim: feet on the ground: flat floor changes %.2f mm; standing on slopes and steps the soles are %.1f mm off at most; moving, %d of %d planted boots out of reach; legs %.2f mm longer, %d knees the wrong way\n",
                        double(offFlat * 1500.f), double(missed * 1500.f), short2, n2, double(longer * 1500.f), wrongKnee);
            CHECK(offFlat < 0.0015f && longer < 1e-3f && wrongKnee == 0 && missed < 0.0067f && jump < 0.06f);
            // From the rays: a slope is followed under the ankle, a step takes the higher tread, a hole or a wall changes nothing.
            const float c20 = std::cos(0.349f), s20 = std::sin(0.349f);
            const ff::V h0{ 0, 0, 0 }, b0{ 0, 0, 0.2f }, a0{ 0, 0, 0.06f };
            ff::Ground r = ff::Choose({ true, 0.f, { 0, c20, -s20 } }, { true, 0.2f * s20 / c20, { 0, c20, -s20 } }, h0, b0, a0);
            CHECK(std::fabs(r.up - 0.06f * s20 / c20) < 1e-4f && r.n[2] < -0.3f);
            r = ff::Choose({ true, 0.f, { 0, 1, 0 } }, { true, 0.15f, { 0, 1, 0 } }, h0, b0, a0);
            CHECK(r.up == 0.15f && r.n[1] == 1.f);
            r = ff::Choose({ false }, { true, -0.9f, { 0, 1, 0 } }, h0, b0, a0);
            CHECK(r.up == 0.f && r.n[1] == 1.f);
            CHECK(ff::Choose({ true, 0.1f, { 1, 0.1f, 0 } }, { false }, h0, b0, a0).up == 0.f);
            {   // one even floor, 10 cm lower than he is: nothing to fit
                ff::Probe even[2][2];
                for (auto& a : even) for (auto& q : a) q = { true, -0.1f, { 0, 1, 0 } };
                CHECK(ff::Even(even));
                even[1][0].up = -0.05f;
                CHECK(!ff::Even(even));
                even[1][0] = { false };
                CHECK(!ff::Even(even));
            }
            ff::Follow fo;
            const ff::Ground step[2] = { { 0.2f, { 0, 1, 0 } }, {} }, none[2] = {};
            CHECK(fo.Flat());
            float before = 0.f;
            for (int k = 0; k < 30; ++k) { fo.Step(step, 1.f / 60.f); CHECK(fo.now[0].up >= before && fo.now[0].up - before < 0.06f); before = fo.now[0].up; }
            CHECK(!fo.Flat() && std::fabs(before - 0.2f) < 0.001f);
            for (int k = 0; k < 60; ++k) fo.Step(none, 1.f / 60.f);
            CHECK(fo.Flat());
        }
        for (int left = 0; left < 2; ++left) if (check(santa_anim::MakeStop(idle, bones, left == 1), "stop")) return 1;
        std::printf("  anim: new steps, a planted boot moves %.1f mm running, %.1f mm turning on the spot\n", double(go * 1500.f), double(spin * 1500.f));
        CHECK(go < 0.008f && spin < 0.008f && low > -0.01f);
    }
    for (int i = 0; i < santa_anim::kStCount; ++i) if (check(santa_anim::MakeStand(idle, bones, i), "stand")) return 1;
    for (bool plus : { false, true }) if (check(santa_anim::MakeSomersault(walk, idle, bones, plus), "somersault")) return 1;
    {   // the Definitive edition's flip: an idle that never stands still must not show in it (Rosso shook)
        santa_anim::Clip restless = idle;
        for (const auto& t : restless.tracks) if (t.kind == 1) for (uint32_t k = 1; k < t.count; ++k) restless.values[t.first + k].pose = { 0.38f, 0.f, 0.f, 0.925f };
        const auto calm = santa_anim::MakeSomersault(walk, idle, bones), other = santa_anim::MakeSomersault(walk, restless, bones);
        CHECK(calm.values.size() == other.values.size());
        float most = 0.f, step = 0.f;
        for (int k = 0; k <= 60; ++k) {
            const auto a = santa_anim::JointPositions(calm, bones, std::min(0.999f, k / 60.f)), b = santa_anim::JointPositions(other, bones, std::min(0.999f, k / 60.f));
            const auto n = santa_anim::JointPositions(calm, bones, std::min(0.999f, (k + 1) / 60.f));
            for (size_t i = 0; i < a.size(); ++i) for (int c = 0; c < 3; ++c) { most = std::max(most, std::fabs(a[i][c] - b[i][c])); step = std::max(step, std::fabs(a[i][c] - n[i][c])); }
        }
        std::printf("  anim: the flip differs %.4f with a restless idle, a joint moves %.3f a step at most\n", double(most), double(step));
        CHECK(most < 0.002f && step < 0.2f);
    }
    if (check(santa_anim::MakeJump(walk, idle, bones), "jump") || check(santa_anim::MakeMove(santa_anim::kMvJump3, idle, bones), "flip")) return 1;
    // v19.1: the ledge clips. Hanging, the hands stay on the edge; along it, each holds on while the body goes by.
    {
        size_t hand[2] = {};
        for (size_t i = 0; i < bones.size(); ++i) { if (bones[i].name == "Bip01LHand") hand[0] = i; if (bones[i].name == "Bip01RHand") hand[1] = i; }
        for (int i = 0; i < santa_anim::kLeCount; ++i) if (check(santa_anim::MakeLedge(walk, idle, bones, i), "ledge")) return 1;
        const santa_anim::Clip hang = santa_anim::MakeLedge(walk, idle, bones, santa_anim::kLeHang), along = santa_anim::MakeLedge(walk, idle, bones, santa_anim::kLeShimmy);
        float still = 0.f, slip = 0.f;
        for (int s = 0; s < 2; ++s) {
            const auto p0 = santa_anim::JointPositions(hang, bones, 0.f)[hand[s]];
            CHECK(std::fabs(p0[1] * 1.5f - 1.55f) < 0.08f);          // at the edge, 1.55 m above his feet
            for (int k = 1; k < 30; ++k) {
                const auto p = santa_anim::JointPositions(hang, bones, float(k) / 30.f)[hand[s]];
                for (int a = 0; a < 3; ++a) still = std::max(still, std::fabs(p[a] - p0[a]));
            }
            float x0 = 0.f;
            for (int k = 0; k <= 10; ++k) {                          // holding: 60% of the cycle
                const float held = 0.04f + 0.52f * float(k) / 10.f;
                float u = held + (s ? 0.f : 0.5f);
                u -= std::floor(u);
                const float x = santa_anim::JointPositions(along, bones, u)[hand[s]][0] - santa_anim::kShimmyCycle / 1.5f * held;   // his right is -X
                if (!k) x0 = x;
                slip = std::max(slip, std::fabs(x - x0));
            }
        }
        std::printf("  anim: hands on the edge move %.1f mm hanging, %.1f mm along it\n", double(still * 1500.f), double(slip * 1500.f));
        CHECK(still < 0.0134f && slip < 0.0134f);                    // 2 cm
    }
    {   // v19.1: the Adventure dash, sprint, ledges and cues
        namespace ad = scit::gameplay::adv;
        namespace ex = scit::gameplay::exp;
        for (float run : { 4.f, 6.f, 6.9f, 12.f }) CHECK(std::fabs(ad::DashTime(run * 2.2f) * run * 2.2f - 3.f) < 0.01f);
        CHECK(ad::DashSafe(0.1f) && !ad::DashSafe(0.21f));
        ad::Sprint sp;
        const float dt = 1.f / 60.f;
        sp.Step(true, true, false, dt);
        CHECK(sp.k == 1.f);                                          // holding alone doesn't start it, a dash does
        sp.Start();
        for (int i = 0; i < 600; ++i) sp.Step(true, true, false, dt);
        CHECK(sp.k == ad::kSprint);                                  // no limit
        for (int i = 0; i < 30; ++i) sp.Step(false, true, true, dt);
        CHECK(sp.k == ad::kSprint);                                  // a jump keeps it, also let go
        for (int i = 0; i < 6; ++i) sp.Step(false, true, false, dt);
        CHECK(sp.k < ad::kSprint && sp.k > 1.f);
        for (int i = 0; i < 12; ++i) sp.Step(true, true, false, dt);
        CHECK(sp.k == 1.f);                                          // ended: pressing again dashes first

        ex::HangRule h;                                              // two control schemes, the idle one always says "no push"
        h.Start(false);
        bool climbed = false;
        for (int i = 0; i < 200; ++i) climbed |= h.Climb(i % 2 == 0, true, float(i) / 120.f);
        CHECK(!climbed);                                             // still holding on since the grab
        for (int i = 0; i < 4; ++i) climbed |= h.Climb(false, true, 2.f);
        CHECK(!climbed && h.Climb(true, false, 2.f));
        h.Start(false);
        for (int i = 0; i < 4; ++i) h.Climb(false, true, 0.05f);
        CHECK(!h.Climb(true, false, 0.1f) && h.Climb(true, false, 0.25f));
        h.Start(true);                                               // turned around at an edge: the stick must rest first
        for (int i = 0; i < 10; ++i) h.Climb(false, false, 1.f);
        CHECK(!h.Climb(true, false, 1.f));
        for (int i = 0; i < 3; ++i) h.Climb(false, true, 1.f);
        CHECK(h.Climb(true, false, 1.f));

        CHECK(ex::ShimmyWay(0.1f, 0.9f) == 1 && ex::ShimmyWay(0.1f, -0.9f) == -1 && ex::ShimmyWay(0.9f, 0.5f) == 0 && ex::ShimmyWay(0.f, 0.3f) == 0);
        CHECK(ex::EdgeGoesOn(5.f, 0.f, 1.f, 5.05f, 0.1f, 0.995f) && !ex::EdgeGoesOn(5.f, 0.f, 1.f, 5.3f, 0.f, 1.f) && !ex::EdgeGoesOn(5.f, 0.f, 1.f, 5.f, 1.f, 0.f));
        CHECK(!ex::LowBlock(0.4f) && ex::LowBlock(0.5f) && ex::LowBlock(1.4f) && !ex::LowBlock(1.5f));
        ex::Push pu;
        int at = -1;
        for (int i = 0; i < 30 && at < 0; ++i) if (pu.Step(true, dt)) at = i;
        CHECK(at >= 13 && at <= 16);
        pu.Step(false, dt);
        CHECK(pu.t == 0.f);
        CHECK(ex::CatchSpeed(2.f, 2.f, 6.f) && !ex::CatchSpeed(6.f, 1.f, 6.f) && !ex::CatchSpeed(2.f, 6.f, 6.f));   // about to run: never
        namespace lk = scit::gameplay::lockm;
        CHECK(lk::Danger(2.f, 1.f, false) && !lk::Danger(2.f, 1.f, true) && !lk::Danger(3.f, 1.f, false) && !lk::Danger(2.f, -1.f, false));

        scit::core::ModConfig cc;
        CHECK(cc.lock_cues);
        cc.lock_cues = false;
        CHECK(!scit::core::ParseConfigToml(scit::core::SerializeConfigToml(cc)).config.lock_cues);
    }
    {
        namespace lo = scit::anim::loco;
        for(int fps:{30,60,144}){
            lo::Chooser landing;
            lo::Input move;
            move.dt=1.f/fps;move.plus=true;move.state=5;move.grounded=false;move.vy=-13;
            for(int j=0;j<fps/2;++j)landing.Step(move);
            move.grounded=true;move.state=1;move.ground=6;move.vy=0;
            CHECK(landing.Step(move).pose==lo::Pose::LandHard);
            for(int j=0;j<fps/6;++j)landing.Step(move);
            CHECK(landing.Step(move).pose==lo::Pose::Ahead);
        }
        {   // Deluxe: a jump pad throws him faster than he jumps, a long fall is faster too: clips of their own, and back without a flicker
            lo::Chooser pad;
            lo::Input p;
            p.plus = true; p.state = 4; p.grounded = false; p.vy = 15.f;
            int changes = 0;
            lo::Pose was = lo::Pose::Stock;
            for (; p.vy > -14.f; p.vy -= 9.2f / 60.f) {
                const auto o = pad.Step(p);
                if (o.pose != was) ++changes;
                was = o.pose;
                if (p.vy > 9.f && p.vy < 14.5f) CHECK(o.pose == lo::Pose::Soar);
                if (std::fabs(p.vy) < 6.f) CHECK(o.pose == lo::Pose::Jump);
                if (p.vy < -10.6f) CHECK(o.pose == lo::Pose::Fall);
            }
            CHECK(changes == 3);
            p.grounded = true; p.state = 0; p.vy = 0.f;
            CHECK(pad.Step(p).pose == lo::Pose::LandHard);
            p.plus = false; p.grounded = false; p.state = 4; p.vy = 15.f;      // the other animations stay as they are
            for (int i = 0; i < 20; ++i) CHECK(pad.Step(p).pose == lo::Pose::Jump);
        }
        {   // Deluxe: the wobble on a moving platform (known a step after the landing), the cheer once, the waiting moves in turn; nothing holds him
            lo::Chooser n;
            lo::Input w;
            auto go = [&](int frames) { lo::Output o; for (int i = 0; i < frames; ++i) o = n.Step(w); return o; };
            auto drop = [&](bool moving) { w.grounded = false; w.state = 5; w.vy = -6.f; w.riding = false; go(30); w.grounded = true; w.state = 0; w.vy = 0.f; go(1); w.riding = moving; return go(1).pose; };
            w.plus = true;
            CHECK(drop(false) == lo::Pose::Land);
            go(60);
            CHECK(drop(true) == lo::Pose::Wobble && go(50).pose == lo::Pose::Wobble && go(10).pose == lo::Pose::Idle);
            CHECK(go(120).pose == lo::Pose::Idle);              // riding on: no second wobble
            CHECK(drop(true) == lo::Pose::Wobble);
            w.state = 1; w.ground = 6.f;
            CHECK(go(8).pose == lo::Pose::Ahead);               // he runs on at once
            w.state = 0; w.ground = 0.f; w.riding = false; go(60);
            w.cheer = true;
            CHECK(go(1).pose == lo::Pose::Cheer && go(80).pose == lo::Pose::Cheer && go(20).pose == lo::Pose::Idle && go(60).pose == lo::Pose::Idle);
            w.cheer = false; go(2); w.cheer = true;
            CHECK(go(5).pose == lo::Pose::Cheer);
            w.state = 4; w.grounded = false; w.vy = 8.f; w.pressed = true;
            CHECK(go(1).pose == lo::Pose::Jump);                // a jump always wins
            w.state = 0; w.grounded = true; w.vy = 0.f; w.pressed = false; w.cheer = false; go(60);
            lo::Pose seen[3]{};
            int count = 0;
            lo::Pose last = lo::Pose::Idle;
            for (int i = 0; i < 60 * 45 && count < 3; ++i) { const auto o = n.Step(w); if (o.pose != last && o.pose != lo::Pose::Idle) seen[count++] = o.pose; last = o.pose; }
            CHECK(count == 3 && seen[0] == lo::Pose::Shiver && seen[1] == lo::Pose::Stamp && seen[2] == lo::Pose::Shiver);
            w.state = 1; w.ground = 6.f;
            CHECK(go(1).pose == lo::Pose::Ahead);
            w.state = 0; w.ground = 0.f; w.cold = false;        // in the meadow nobody shivers
            for (int i = 0; i < 60 * 40; ++i) CHECK(n.Step(w).pose != lo::Pose::Shiver);
            w.state = 1; go(2); w.state = 0; w.rests = false;   // the game is in the middle of an idle move of its own
            for (int i = 0; i < 60 * 20; ++i) CHECK(n.Step(w).pose != lo::Pose::Stamp);
            w.plus = false; w.rests = w.cold = w.cheer = w.riding = true;   // the other animations stay as they are
            for (int i = 0; i < 60 * 20; ++i) { const auto p = n.Step(w).pose; CHECK(p != lo::Pose::Shiver && p != lo::Pose::Stamp && p != lo::Pose::Cheer); }
        }
        lo::Chooser ch;
        lo::Input in;
        auto run = [&](int frames) { lo::Output o; for (int i = 0; i < frames; ++i) o = ch.Step(in); return o; };
        CHECK(run(5).pose == lo::Pose::Idle);
        in.state = 1; in.ground = 6.f;
        CHECK(run(1).gait == 2 && run(30).pose == lo::Pose::Ahead);
        in.ground = 1.5f;
        CHECK(run(20).gait == 0);
        int changes = 0, last = 0;                       // a speed wobbling around a border doesn't flicker
        for (int i = 0; i < 200; ++i) { in.ground = 4.7f + (i % 2 ? 0.2f : -0.2f); const int g = ch.Step(in).gait; changes += i > 20 && g != last; last = g; }
        CHECK(changes == 0);
        in.ground = 6.f; run(40);
        in.state = 5; in.grounded = false; in.vy = -0.5f;   // a bump: the run goes on
        CHECK(run(4).pose == lo::Pose::Ahead);
        in.state = 1; in.grounded = true; in.vy = 0.f; run(30);
        in.state = 0; in.ground = 0.f;
        CHECK(run(1).pose == lo::Pose::Settle && run(40).pose == lo::Pose::Idle);
        // A jump: the phase follows the vertical speed up and over; then a double jump, and the landing.
        in.state = 4; in.grounded = false; in.pressed = true; in.vy = 8.f;
        CHECK(run(1).pose == lo::Pose::Jump && run(1).phase < 0.05f);
        in.pressed = false;
        float before = 0.f;
        for (int i = 0; i < 50; ++i) { in.vy -= 9.2f / 60.f; const auto o = ch.Step(in); CHECK(o.pose == lo::Pose::Jump && o.phase >= before); before = o.phase; }
        in.pressed = true; in.vy = 8.f;
        CHECK(run(1).pose == lo::Pose::Flip);
        in.pressed = false; in.vy = -3.f;
        CHECK(run(60).pose == lo::Pose::Jump);
        in.grounded = true; in.vy = 0.f;                    // the game still says "fall" for a frame
        CHECK(run(1).pose == lo::Pose::Land);
        in.state = 0;
        CHECK(run(3).pose == lo::Pose::Land && run(30).pose == lo::Pose::Idle);
        in.state = 5; in.grounded = false; in.vy = -12.f; run(30);
        in.grounded = true; in.state = 0; in.vy = 0.f;
        CHECK(run(1).pose == lo::Pose::LandHard);
        in.state = 1; in.ground = 6.f;
        CHECK(run(1).pose == lo::Pose::Ahead);              // running on: no landing pose
        in.grounded = false; in.state = 4; in.vy = 10.f;    // thrown up without a jump press (a creature, a spring): no somersault
        CHECK(run(20).pose == lo::Pose::Jump);
        {   // v22: turning on the spot and stopping out of a walk, only with the new footwork
            lo::Chooser n;
            lo::Input w;
            auto go = [&](int frames) { lo::Output o; for (int i = 0; i < frames; ++i) o = n.Step(w); return o; };
            w.turn = 150.f;
            CHECK(go(5).pose == lo::Pose::Idle);
            w.steps = true;
            CHECK(go(2).pose == lo::Pose::Turn && go(1).gait == 1);
            w.turn = -40.f;
            CHECK(go(1).pose == lo::Pose::Turn && go(1).gait == 0);
            w.turn = 10.f;
            CHECK(go(1).pose == lo::Pose::Idle);
            w.turn = 40.f;
            CHECK(go(1).pose == lo::Pose::Idle);
            w.turn = 0.f; w.state = 1; w.ground = 1.7f;
            CHECK(go(30).pose == lo::Pose::Ahead);
            w.state = 0; w.ground = 0.f;
            CHECK(go(1).pose == lo::Pose::Settle && go(40).pose == lo::Pose::Idle);
            w.steps = false; w.state = 1; w.ground = 1.7f;
            go(30);
            w.state = 0; w.ground = 0.f;
            CHECK(go(1).pose == lo::Pose::Idle);
        }
        CHECK(lo::TurnLean(200.f, 6.f) == 7.f && lo::TurnLean(-50.f, 6.f) < 0.f && lo::TurnLean(200.f, 0.f) == 0.f);
    }
    {
        scit::core::ModConfig cf;
        CHECK(!cf.santa_anims && !scit::core::ParseConfigToml("[Gameplay]\ngame_mode = 0\n").config.santa_anims);   // Classic: the original
        CHECK(scit::core::ParseConfigToml("[Gameplay]\nsanta_speed = 1.15\n").config.santa_anims);                  // a file from before: on
        CHECK(!scit::core::ParseConfigToml("[Gameplay]\nsanta_speed = 1.15\nsanta_anims = false\n").config.santa_anims);
        scit::core::presets::Apply(cf, 1);
        CHECK(cf.santa_anims);
        cf.santa_anims = false;
        CHECK(scit::core::presets::Detect(cf) == -1 && scit::core::presets::Base(cf) == 1);
        scit::core::presets::Apply(cf, 0);
        CHECK(!cf.santa_anims && scit::core::presets::Detect(cf) == 0);
    }
    {
        namespace k = scit::gameplay::lockm;
        CHECK(k::SideClip(0.f, -1) == -1 && k::SideClip(180.f, -1) == -1 && k::SideClip(-90.f, -1) == 2 && k::SideClip(90.f, -1) == 7);
        CHECK(k::SideClip(45.f, -1) == 5 && k::SideClip(-140.f, -1) == 4);
        CHECK(k::SideClip(79.f, 7) == 7 && k::SideClip(73.f, 7) == 7 && k::SideClip(66.f, 7) == 6);   // holds on a little
        CHECK(k::SideClip(20.f, 5) == 5 && k::SideClip(20.f, -1) == -1 && k::SideClip(-90.f, 7) == 2);
        CHECK(std::fabs(k::TravelAngle(k::ToLocal(1.f, 0.f, 0.f)) - 90.f) < 0.01f && std::fabs(k::TravelAngle(k::ToLocal(0.f, 1.f, 90.f)) + 90.f) < 0.01f);
    }
    // Developer: SCIT_CLIP_DUMP=<file.csv> writes joint positions (clip, phase, joint, parent, x, y, z) for a contact sheet.
    char dump[MAX_PATH] = {};
    if (GetEnvironmentVariableA("SCIT_CLIP_DUMP", dump, MAX_PATH) > 0) {
        FILE* f = nullptr;
        if (fopen_s(&f, dump, "w") == 0 && f) {
            for (int id : { santa_anim::kMvHang, santa_anim::kMvClimb, santa_anim::kMvSlide, santa_anim::kMvLong, santa_anim::kMvKick,
                            santa_anim::kMvPoundSpin, santa_anim::kMvPoundDrop, santa_anim::kMvPoundLand }) {
                const santa_anim::Clip c = santa_anim::MakeMove(id, idle, bones);
                for (int k = 0; k < 5; ++k) {
                    const float ph = float(k) / 4.f * 0.999f;
                    const auto pos = santa_anim::JointPositions(c, bones, ph);
                    for (size_t j = 0; j < pos.size() && j < bones.size(); ++j)
                        std::fprintf(f, "%s,%.3f,%zu,%d,%.4f,%.4f,%.4f\n", santa_anim::MoveClipName(id), double(ph), j, bones[j].parent,
                                     double(pos[j][0]), double(pos[j][1]), double(pos[j][2]));
                }
            }
            fclose(f);
        }
    }
    return 0;
}

// v7: gameplay styles and the ray-based helpers.
int TestStylesV7() {
    namespace ps = scit::core::presets;
    namespace ex = scit::gameplay::exp;
    CHECK(ps::Count() == 6);
    scit::core::ModConfig fresh;
    CHECK(ps::Detect(fresh) == 0);                                   // the defaults are the original game
    for (int i = 0; i < ps::Count(); ++i) {
        scit::core::ModConfig c;
        // Start from another style: a preset must reset everything it covers.
        ps::Apply(c, (i + 3) % ps::Count());
        c.free_move = !c.free_move;
        c.santa_anims = c.santa_anims ? 0 : 3;
        c.santa_dash = (c.santa_dash + 1) % 3;
        c.creature_speed = 1.5f;
        c.music_source = 2;
        ps::Apply(c, i);
        const int got = ps::Detect(c);
        if (got != i) std::printf("  preset %ls detected as %d\n", ps::Name(i), got);
        CHECK(got == i && ps::Base(c) == i && ps::Find(c.preset) == i);
        CHECK(!c.exp_super_bounce || c.stomp_kills);                 // super bounce needs bounce kills
        if (i == 0) CHECK(!c.free_move && !c.santa_anims && c.music_source == 0 && !c.AnyMove());
        else CHECK(c.free_move == (i != ps::kClassicAnims) && c.santa_anims == 3 && c.plusSuit && c.feet_ground);
        if (i == ps::kClassicAnims) CHECK(!c.AnyMove() && c.creature_where == 0 && scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);   // v33: looks only
        if (i == ps::kClassicAnims || i == ps::kClassicPlus) {   // the original game but for those
            c.free_move = false;
            c.santa_anims = 0; c.plusSuit=false;
            c.feet_ground = false;
            CHECK(ps::Detect(c) == 0);
            ps::Apply(c, i);
        }
        const auto parsed = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c));
        CHECK(ps::Detect(parsed.config) == i && parsed.warnings.empty());
        c.santa_speed += 0.25f;                                       // a change keeps the preset's name and is told
        const auto d = ps::Differences(c, i);
        CHECK(ps::Detect(c) == -1 && ps::Base(c) == i && d.size() == 1 && std::wstring(d[0]) == L"Speed");
        CHECK(ps::Base(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config) == i);
        for (int mode = 0; mode < 5; ++mode) {                        // v21: a mode changes the mode and nothing else
            auto k = c;
            scit::gameplay::modes::Select(k, mode);
            CHECK(k.game_mode == mode);
            k.game_mode = c.game_mode;
            CHECK(scit::core::SerializeConfigToml(k) == scit::core::SerializeConfigToml(c));
        }
    }
    CHECK(std::wstring(ps::Blurb(-1)) == L"Your own mix");
    {   // v33: older names, and the player's own mix in the Preset row
        using scit::core::ModConfig;
        const auto text = [](const ModConfig& c) { return scit::core::SerializeConfigToml(c); };
        const auto load = [&](ModConfig c, const char* name) { c.preset = name; return scit::core::ParseConfigToml(text(c)).config; };
        ModConfig a, p;
        ps::Apply(a, ps::kAdventure);
        CHECK(load(a, "Adventure").preset == "Adventurer" && ps::Detect(load(a, "Adventure")) == ps::kAdventure);
        ps::Apply(p, ps::kClassicPlus);
        CHECK(load(p, "Classic +").preset == "Classic + 3D" && ps::Find("Classic") == 0);
        for (const char* gone : { "Turbo", "Explorer", "Acrobat", "Moon" }) {
            ModConfig c = a;
            c.exp_low_gravity = 1; c.infinite_lives = true;
            ModConfig back = load(c, gone);
            CHECK(ps::Find(gone) < 0 && ps::Find(back.preset) >= 0 && ps::Changed(back));
            back.preset = c.preset;
            CHECK(text(back) == text(c));   // every setting as it was
        }
        // v48: the play styles. From any mix, each sets all of it (but sound, screen and controls), and the mix comes back.
        namespace st = scit::core::styles;
        for (int i = 0; i < st::Count(); ++i) {
            ModConfig c;
            ps::Apply(c, st::At(i).preset);
            c.game_mode = 4; c.santa_dash = 2; c.santa_dash_style = 1; c.creature_where = 1; c.creature_speed = 1.75f; c.creature_attackers = 2; c.creature_tough = 1;
            c.creature_knock = 2; c.creature_quick = 1; c.creature_rush = 1; c.creature_damage = 2; c.ranks = !c.ranks;
            c.creature_sight = 2; c.creature_reach = 1; c.suit_colour = 3; c.present_combo = true; c.music_source = 2; c.coop_style = 1; c.jump_buffering = true;
            c.jump_buffer_ms = 80; c.coyote_time_override = true; c.coyote_time_ms = 300; c.air_control_scale = 0.75f; c.infinite_lives = true; c.fov_degrees = 90.f;
            c.camera_distance = 1.2f; c.camera_height = 1.3f; c.camera_smoothing = 0.66f; c.santa_anims = 1; c.feet_ground = false; c.santa_ledge = 1; c.santa_sack = 1;
            c.exp_bunny_hop = 1; c.exp_wall_jump = c.exp_super_bounce = c.exp_glide = c.exp_slide = c.exp_wall_run = true; c.exp_low_gravity = 2; c.exp_ground_pound = !c.exp_ground_pound;
            c.stomp_kills = !c.stomp_kills; c.gift_finder = true; c.gift_finder_mode = 1; c.checkpoint_travel = !c.checkpoint_travel; c.pit_rescue = !c.pit_rescue;
            c.free_move = !c.free_move; c.key_strafe = true; c.santa_speed = 1.5f; c.chapter_tone = i % 2 == 0;
            c.window_mode = scit::core::WindowMode::Windowed; c.mouse_sensitivity = 2.f;
            const std::string was = text(c);
            CHECK(st::Now(c) == -1 && st::NameNow(c) == L"My settings");
            st::Chooser list;
            list.Begin(c, nullptr);
            CHECK(list.has);
            for (int k = 0; k < st::Count(); ++k) {
                const int to = (i + k) % st::Count();
                list.Pick(c, to);
                CHECK(st::Now(c) == to && c.game_mode == st::At(to).mode && ps::Detect(c) == st::At(to).preset);
                CHECK(c.music_source == 2 && c.window_mode == scit::core::WindowMode::Windowed && c.mouse_sensitivity == 2.f);
                CHECK(ps::Difficulty(c) == (st::At(to).mode == 4 ? 1 : 0));
                CHECK((c.suit_colour == 3) == (st::At(to).preset > ps::kClassicPlus));
                CHECK(st::Now(scit::core::ParseConfigToml(text(c)).config) == to);
                auto h = c;                              // the first page's two rows don't make a mix of it, but for the two Originals
                h.santa_anims = h.santa_anims == 1 ? 3 : 1;
                CHECK((st::Now(h) == to) == (to > 1));
                if (c.game_mode != 5) for (int d : { 1, 2, 3 }) { h = c; ps::SetDifficulty(h, d); CHECK((st::Now(h) == to) == (to > 1)); }
                h = c; h.first_person = true; CHECK((st::Now(h) == to) == (to > 1));
                h = c; h.santa_speed = 1.5f; CHECK(st::Now(h) == -1);
                h = c; h.game_mode = 1; CHECK(st::Now(h) == -1);
            }
            list.Pick(c, st::Count());
            CHECK(text(c) == was);
            st::Chooser later;   // another day: a style is on, the mix comes from its file
            const ModConfig file = scit::core::ParseConfigToml(was).config;
            ModConfig d;
            st::Chooser{}.Pick(d, 3);
            later.Begin(d, &file);
            later.Pick(d, st::Count());
            d.music_source = c.music_source; d.window_mode = c.window_mode; d.mouse_sensitivity = c.mouse_sensitivity;
            CHECK(text(d) == was);
        }
        {
            st::Chooser none;   // nothing of one's own yet
            ModConfig c;
            const ModConfig empty = scit::core::ParseConfigToml("").config;
            none.Begin(c, &empty);
            for (int k = 0; k < st::Count(); ++k) none.Pick(c, k);
            CHECK(!none.has);
        }
        // v74: the player's own styles. A saved one is found again, also from its file's text, and comes back exactly; what is
        // saved is no mix to keep; sound and screen are no part of it.
        for (int i = 0; i < st::Count(); ++i) {
            ModConfig c;
            st::Chooser ch;
            st::Shelf shelf;
            ch.shelf = &shelf;
            ch.Pick(c, i);
            CHECK(st::Changes(c).empty() && st::Root(c) == i && st::Built(c) == st::At(i).name);
            CHECK(int(st::Places(shelf, ch, c).size()) == st::Count() && st::PlaceNow(st::Places(shelf, ch, c), shelf, c) == i);
            c.santa_speed = 1.5f; c.santa_ledge = 1; c.exp_glide = !c.exp_glide;
            CHECK(st::Now(c) == -1 && st::Root(c) == i && st::Changes(c).size() == 3);
            CHECK(st::Built(c) == std::wstring(st::At(i).name) + L" + 3 changes");
            auto pl = st::Places(shelf, ch, c);
            CHECK(int(pl.size()) == st::Count() + 1 && pl.back().kind == 2 && st::PlaceNow(pl, shelf, c) == st::Count());
            shelf.slot[2] = scit::core::ParseConfigToml(text(c)).config;   // saved, as its file gives it back
            shelf.has[2] = true;
            CHECK(shelf.Find(c) == 2 && shelf.Filled() == 1);
            pl = st::Places(shelf, ch, c);
            CHECK(int(pl.size()) == st::Count() + 1 && pl.back().kind == 1 && pl.back().index == 2 && st::PlaceNow(pl, shelf, c) == st::Count());
            CHECK(st::PlaceName(pl.back()) == L"My style 3");
            const std::string mine = text(c);
            for (int k = 0; k < st::Count(); ++k) {       // round through every built-in style and back to the saved one
                st::Go(c, ch, shelf, { 0, k });
                CHECK(st::Now(c) == k && shelf.Find(c) == -1 && !ch.has);
                CHECK(int(st::Places(shelf, ch, c).size()) == st::Count() + 1);
            }
            c.music_source = 5; c.mouse_sensitivity = 2.f;
            st::Go(c, ch, shelf, { 1, 2 });
            CHECK(shelf.Find(c) == 2 && c.music_source == 5 && c.mouse_sensitivity == 2.f);
            c.music_source = 0; c.mouse_sensitivity = 1.f;
            ModConfig was = scit::core::ParseConfigToml(mine).config;
            was.music_source = 0;
            CHECK(st::SameStyle(c, was) && c.santa_speed == 1.5f && c.santa_ledge == 1);
            st::Go(c, ch, shelf, { 1, 4 });               // an empty place changes nothing
            CHECK(shelf.Find(c) == 2);
            c.santa_sack = c.santa_sack == 1 ? 2 : 1;     // changed again: an unsaved mix beside the saved one
            pl = st::Places(shelf, ch, c);
            CHECK(int(pl.size()) == st::Count() + 2 && pl.back().kind == 2 && st::PlaceNow(pl, shelf, c) == st::Count() + 1);
            st::Go(c, ch, shelf, { 1, 2 });
            CHECK(ch.has && shelf.Find(c) == 2);
            pl = st::Places(shelf, ch, c);
            CHECK(int(pl.size()) == st::Count() + 2);
            st::Go(c, ch, shelf, pl.back());              // and the unsaved mix comes back too
            CHECK(shelf.Find(c) == -1 && st::Now(c) == -1 && c.santa_sack != was.santa_sack);
        }
        {   // own attacks: the Adventurer preset and the harder creatures have them, the original game never
            for (int i = 0; i < ps::Count(); ++i) { ModConfig c; ps::Apply(c, i); CHECK(c.creature_attacks == (i == ps::kAdventure ? 1 : 0)); }
            ModConfig c;
            ps::Apply(c, 3);
            for (int d = 0; d < 4; ++d) { ps::SetDifficulty(c, d); CHECK(ps::Difficulty(c) == d && c.creature_attacks == (d >= 2 ? 1 : 0)); }
            ModConfig old = scit::core::ParseConfigToml("[General]\nschema_version = 2\n[Gameplay]\npreset = \"Adventurer\"\ncreature_attacks = 0\n").config;
            CHECK(old.creature_attacks == 1 && old.schema_version == 4);   // (v90: 4)
            old = scit::core::ParseConfigToml("[General]\nschema_version = 2\n[Gameplay]\npreset = \"Recommended\"\n").config;
            CHECK(old.creature_attacks == 0 && old.schema_version == 4);
            old = scit::core::ParseConfigToml("[General]\nschema_version = 3\n[Gameplay]\npreset = \"Adventurer\"\ncreature_attacks = 0\n").config;
            CHECK(old.creature_attacks == 0);
        }
        {   // v90: the World look, shared by every mode
            using scit::core::ParseConfigToml;
            // A file from before: its Blizzard keys become the World look, and where it is shown follows its play style.
            auto r = ParseConfigToml("[Gameplay]\npreset = \"Recommended\"\nblizzard_mist = 2\nblizzard_valley = false\nblizzard_light = 2\nblizzard_strays = true\n");
            CHECK(!r.world_seen && r.config.world_enabled == 2 && r.config.world_mist == 2 && !r.config.world_valley && r.config.world_dark_corners == 2 && r.config.world_hide_far);
            CHECK(ParseConfigToml("[Gameplay]\npreset = \"Classic\"\n").config.world_enabled == 1);
            CHECK(ParseConfigToml("[Gameplay]\npreset = \"Classic + looks\"\n").config.world_enabled == 1);
            // Written under [World], and read back the same.
            ModConfig w;
            w.world_enabled = 0; w.world_mist = 2; w.world_dark_mist = true; w.world_hide_far = true; w.world_valley = false; w.world_feet = false; w.world_dark_corners = 0;
            const std::string text = scit::core::SerializeConfigToml(w);
            CHECK(text.find("[World]") != std::string::npos && text.find("blizzard_mist") == std::string::npos);
            r = ParseConfigToml(text);
            CHECK(r.world_seen && r.controls_seen && r.config.world_enabled == 0 && r.config.world_mist == 2 && r.config.world_dark_mist && r.config.world_hide_far &&
                  !r.config.world_valley && !r.config.world_feet && r.config.world_dark_corners == 0);
            // The shared file of before v90 (no [World], no [Controls]) leaves the mods' own values alone.
            ModConfig mine;
            mine.world_mist = 2; mine.world_enabled = 2; mine.world_feet = false; mine.mouse_sensitivity = 2.5f; mine.invert_camera_x = true;
            scit::core::CopySharedFile(mine, ParseConfigToml("[General]\ncombined_menu = true\n[Audio]\nmusic_volume = 0.5\n"));
            CHECK(mine.world_mist == 2 && mine.world_enabled == 2 && !mine.world_feet && std::fabs(mine.mouse_sensitivity - 2.5f) < 1e-4f && mine.invert_camera_x && mine.combinedMenu);
            // A shared file with them wins.
            scit::core::CopySharedFile(mine, ParseConfigToml("[Controls]\nmouse_sensitivity = 0.5\n[World]\nworld_enabled = 1\nworld_mist = 0\n"));
            CHECK(mine.world_mist == 0 && mine.world_enabled == 1 && std::fabs(mine.mouse_sensitivity - 0.5f) < 1e-4f && !mine.invert_camera_x);
            // The play styles: Original ones in Blizzard only, the others everywhere; a change makes it the player's own mix.
            for (int i = 0; i < st::Count(); ++i) {
                ModConfig c;
                st::Chooser ch;
                ch.Begin(c, nullptr);
                ch.Pick(c, i);
                CHECK(c.world_enabled == (st::At(i).preset > ps::kClassicPlus ? 2 : 1));
                CHECK(st::Now(c) == i);
                c.world_enabled = 0;
                CHECK(st::Now(c) != i);
            }
            // The Blizzard settings file no longer carries it (the shared one does).
            ModConfig b, from;
            from.world_mist = 0;
            scit::core::CopyBlizzard(b, from);
            CHECK(b.world_mist == 1);
        }
    }
    {   // v21: one value a move, the same in every mode
        using scit::core::ResolveMoves;
        scit::core::ModConfig c;
        auto m = ResolveMoves(c);
        CHECK(!m.dash && !m.ledge && !m.sack && !m.experimental);
        CHECK(scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);
        for (int k = 0; k < 27 * 5; ++k) {
            scit::core::ModConfig v;
            v.gameplay_enabled = true;
            v.santa_dash = k % 3; v.santa_ledge = k / 3 % 3; v.santa_sack = k / 9 % 3; v.game_mode = k / 27;
            v = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(v)).config;
            m = ResolveMoves(v);
            CHECK(m.dash == k % 3 && m.ledge == k / 3 % 3 && m.sack == k / 9 % 3 && m.experimental == (m.ledge || m.sack) && !m.exp_glide);
            if (v.AnyMove()) CHECK(!scit::core::EvaluateLeaderboardCompatibility(v).leaderboard_compatible);
            v.gameplay_enabled = false;
            CHECK(!ResolveMoves(v).dash && !ResolveMoves(v).experimental);
        }
        // Files from before: what was in force stays in force.
        const auto old = [](const std::string& keys) { return scit::core::ParseConfigToml("[Gameplay]\nenabled = true\n" + keys).config; };
        for (int bits = 0; bits < 256; ++bits) {
            const auto b = [&](int k) { return (bits >> k & 1) != 0; };
            const auto is = [&](const char* key, bool on) { return std::string(key) + (on ? " = true\n" : " = false\n"); };
            const bool own = b(4), set = b(5), mode = b(6), master = b(7);
            const auto r = old(is("dash_enabled", own) + is("adventure_moves", set) + is("adv_analog", b(0)) + is("adv_dash", b(1)) + is("adv_ledge", b(2)) +
                               is("adv_sack", b(3)) + is("free_move", own) + is("experimental", master) + is("exp_ledge_grab", own) + is("exp_sack_attack", own) +
                               is("exp_glide", true) + is("move_anims", true) + "game_mode = " + (mode ? "4" : "0") + "\n");
            const auto part = [&](int k) { return mode || (set && b(k)); };
            CHECK(r.free_move == (own || part(0)));
            CHECK(r.santa_dash == (part(1) ? 1 : own ? 2 : 0));
            CHECK(r.santa_ledge == (part(2) ? 2 : own && master ? 1 : 0));
            CHECK(r.santa_sack == (part(3) ? 2 : own && master ? 1 : 0));
            CHECK(r.exp_glide == master && r.game_mode == (mode ? 4 : 0));
            const auto again = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(r));
            CHECK(again.warnings.empty() && scit::core::SerializeConfigToml(again.config) == scit::core::SerializeConfigToml(r));
        }
        // The installed v20 file: Recommended with classic movement.
        const auto mine = old("jump_buffering = true\njump_buffer_ms = 120\ncoyote_time_override = true\ncoyote_time_ms = 150\nair_control_scale = 1.25\n"
                              "santa_speed = 1.15\ndash_enabled = true\nstomp_kills = true\ngift_finder = true\ngift_finder_mode = 0\ncheckpoint_travel = true\n"
                              "adventure_moves = false\nfree_move = false\nexperimental = false\nsanta_anims = true\n");
        CHECK(mine.preset == "Recommended" && mine.santa_dash == 2 && !mine.free_move && mine.santa_anims);
        namespace av = scit::gameplay::adv;
        {   // v23: the glide goes its way, slowing down to the sprint
            const float v0 = 6.9f * 2.2f, end = av::kSprint / 2.2f, T = av::GlideTime(v0, end);
            float way = 0.f, last = 1e9f;
            for (int k = 0; k < 1000; ++k) { const float v = v0 * av::GlideShare((float(k) + 0.5f) / 1000.f, end); CHECK(v <= last); last = v; way += v * T / 1000.f; }
            CHECK(std::fabs(way - av::kGlideDist) < 0.01f && std::fabs(last - 6.9f * av::kSprint) < 0.05f && T > 0.24f && T < 0.32f);
        }
        CHECK(av::HiddenJumpButtons(false, false, false) == 0 && av::HiddenJumpButtons(true, true, true) == 0x2300);
        CHECK(av::HiddenJumpButtons(true, false, false) == XINPUT_GAMEPAD_RIGHT_SHOULDER && av::HiddenJumpButtons(false, true, false) == XINPUT_GAMEPAD_B &&
              av::HiddenJumpButtons(false, false, true) == XINPUT_GAMEPAD_LEFT_SHOULDER);
    }

    CHECK(ex::LedgeKind(0.5f) == 0 && ex::LedgeKind(1.0f) == 1 && ex::LedgeKind(1.8f) == 2 && ex::LedgeKind(2.5f) == 0);
    // A 30-degree slope falling toward +x: normal (sin30, cos30, 0).
    CHECK(std::fabs(ex::SlopeAccel(0.5f, 0.866f, 0.f, 1.f, 0.f, 9.2f) - 4.6f) < 0.01f);
    CHECK(ex::SlopeAccel(0.5f, 0.866f, 0.f, -1.f, 0.f, 9.2f) == 0.f);   // uphill
    CHECK(ex::SlopeAccel(0.1f, 0.995f, 0.f, 1.f, 0.f, 9.2f) == 0.f);    // under 12 degrees
    CHECK(ex::WallRunOk(1.f, 0.f, 0.f, 1.f) && !ex::WallRunOk(0.f, -1.f, 0.f, 1.f));
    {   // v120: on a wall. The touch comes and goes from step to step; his pose must not
        for (float dt : { 1.f / 30.f, 1.f / 60.f, 1.f / 144.f }) {
            ex::WallHold w;
            int changes = 0;
            bool was = false;
            for (float t = 0.f; t < 2.f; t += dt) {
                const bool touch = std::fmod(t, 0.09f) < 0.05f, now = w.Step(touch, dt);
                changes += now != was;
                was = now;
            }
            CHECK(changes == 1 && was);
            float t = 0.f;
            while (w.Step(false, dt)) t += dt;
            CHECK(t <= ex::kWallOut + 0.001f && !w.Step(true, 0.001f));      // away from it he soon falls, and one brush of it is no slide
            // Off the wall: turned half round in 0.13 s, evenly, and by the short way.
            float yaw = 170.f, most = 0.f;
            t = 0.f;
            while (std::fabs(yaw - 350.f) > 0.01f && std::fabs(yaw + 10.f) > 0.01f && t < 1.f) { const float n = ex::FaceStep(yaw, 350.f, dt); most = std::max(most, std::fabs(n - yaw)); yaw = n; t += dt; }
            CHECK(t < 0.13f + dt && most <= ex::kFaceTurn * dt + 0.01f && t < ex::kFaceKick);
            CHECK(std::fabs(ex::FaceStep(355.f, 5.f, 1.f) - 365.f) < 0.01f && std::fabs(ex::FaceStep(5.f, 355.f, 1.f) + 5.f) < 0.01f);
        }
        CHECK(ex::SameWall(1.f, 0.f, 0.98f, 0.17f) && !ex::SameWall(1.f, 0.f, 0.f, 1.f) && !ex::SameWall(1.f, 0.f, 0.f, 0.f) && !ex::SameWall(1.f, 0.f, -1.f, 0.f));
    }
    return 0;
}

int TestCreatures() {
    namespace br = scit::gameplay::brain;
    // Simulate a committed blow with the player in front, then behind.
    // A dodge must break the combo and return the shared attack slot.
    for (const float pace : {1.f, 1.6f, 2.f}) {
        for (int id : {2, 13, 20, 368}) {
            br::Rules r;
            r.platformCombat = r.fierce = true;
            r.pace = pace;
            br::PlatformPattern(r, id);
            CHECK(r.StrikeTime(false,0)/pace >= .369f && r.StrikeTime(true,0)/pace >= .419f);
            CHECK(r.StrikeTime(false,1)/pace >= .319f);
            for (float z : {1.5f, -1.5f}) {
                br::Body b;
                b.engaged = b.los = b.token = true;
                b.combo = br::ComboOf(id);
                int slots = 1;
                br::Set(b,br::St::Windup,slots);
                bool signalled = false;
                for (int i=0;i<60 && b.st==br::St::Windup;++i) {
                    CHECK(br::Preparing(b));
                    if (b.hasWant) b.probed = b.wantOk = true;
                    br::Tick(b,r,{0,0,2},2,2,{},{},2,slots,1.f/60);
                    signalled |= br::Parryable(b) && br::Preparing(b);
                }
                CHECK(signalled && b.st == br::St::Lunge && !br::Preparing(b));
                b.t = br::kLunge;
                br::Tick(b,r,{0,0,z},2,2,{},{},2,slots,1.f/60);
                const bool another = z > 0 && (id == 2 || id == 13);
                CHECK(b.st == (another ? br::St::Windup : br::St::Recover));
                CHECK(slots == int(another));
            }
        }
    }
    CHECK(br::Hits(1, true, 0) == 2 && br::Hits(2, true, 0) == 3 && br::Hits(14, true, 0) == 4 && br::Hits(367, true, 0) == 6);
    CHECK(br::Hits(367, false, 0) == 1 && br::Hits(367, false, 2) == 3 && br::Hits(5, true, 1) == 3);
    {   // Rosso's creatures: each has a kind of the game's, with its job, and only what goes on foot leaves its path
        namespace en = scit::shooter::enemy;
        for (uint32_t id : { 501u, 502u, 503u, 506u, 507u, 508u, 509u, 510u, 511u, 512u, 513u, 514u, 515u, 516u, 762u, 763u, 764u, 765u, 766u, 862u }) CHECK(br::KindOf(id) != id && br::KindOf(id) < 401);
        for (uint32_t id = 0; id < 401; ++id) CHECK(br::KindOf(id) == id);
        for (uint32_t id : { 717u, 723u, 743u, 1068u, 500u }) CHECK(br::KindOf(id) == id && !br::Walker(id));   // his traps are no creatures
        for (uint32_t id : { 506u, 507u, 508u, 509u, 510u, 514u, 516u, 762u, 764u, 766u }) CHECK(br::Walker(br::KindOf(id)));
        for (uint32_t id : { 501u, 511u, 512u, 513u, 515u, 763u, 862u }) CHECK(!br::Walker(br::KindOf(id)));
        CHECK(en::RoleOf(br::KindOf(508), false) == en::Role::Leaper && en::RoleOf(br::KindOf(506), false) == en::Role::Rusher && en::RoleOf(br::KindOf(514), false) == en::Role::Roller &&
              en::RoleOf(br::KindOf(764), false) == en::Role::Brute && en::RoleOf(br::KindOf(513), false) == en::Role::Flyer && en::RoleOf(br::KindOf(502), true) == en::Role::Thrower);
        for (uint32_t id : { 2u, 16u, 508u, 764u, 862u }) CHECK(br::KindOf(id + 2048) == br::KindOf(id) && br::KindOf(id + 4096) == br::KindOf(id) && br::KindOf(id + 6144) == br::KindOf(id));
        CHECK(br::Hits(br::KindOf(765), true, 0) == 6 && br::Hits(br::KindOf(508), true, 0) == 2 && br::ComboOf(br::KindOf(764)) == 3);
        CHECK(std::string(br::VoiceOf(506)) == "RR_Egg" && std::string(br::VoiceOf(510)) == "RR_Carrot" && std::string(br::VoiceOf(2)) == "Goblin_Idle");
    }
    CHECK(br::Walker(2) && br::Walker(400) && !br::Walker(9) && !br::Walker(12) && !br::Walker(5) && !br::Walker(397));
    CHECK(br::ChaseSpeed(1.2f) == 2.5f && std::fabs(br::ChaseSpeed(1.9f) - 2.66f) < 0.01f && br::ChaseSpeed(9.f) == 9.f && br::LungeSpeed(12.f) == 8.f);
    CHECK(std::fabs(br::Yaw({ 0.f, 0.f, 1.f }) - 180.f) < 0.01f && std::fabs(br::Yaw({ 1.f, 0.f, 0.f }) - 90.f) < 0.01f);

    // The floor: x -12 .. 12, z -6 .. 6, with a hole (x 3 .. 4) and a wall at z = 4.
    bool hole = false, wall = false;
    const auto floorAt = [&](float x, float z) { return std::fabs(x) <= 12.f && std::fabs(z) <= 6.f && !(hole && x > 3.f && x < 4.f); };
    const auto ray = [&](br::V f, br::V d, float len, float& dist) {
        if (d.y < -0.9f) { dist = f.y; return floorAt(f.x, f.z) && f.y >= 0.f && f.y <= len ? 1 : 0; }
        if (wall && d.z > 0.01f && f.z < 4.f) { dist = (4.f - f.z) / d.z; if (dist <= len) return 1; }
        return 0;
    };
    const float reach = 2.f, dt = 1.f / 60.f;
    bool bad = false;
    int active = 0, most = 0;
    const auto make = [&](float z, float walk) {
        SimFoe f;
        f.way[0] = { -2.f, 0.f, z };
        f.way[1] = { 2.f, 0.f, z };
        f.pos = { 0.3f, 0.f, z };
        f.prev = f.way[0];
        f.target = f.way[1];
        f.walk = f.speed = walk;
        return f;
    };
    float clock = 0.f;
    const auto step = [&](SimFoe& f, const br::Rules& r, br::V santa) {
        f.GameStep(dt);
        f.own += dt;
        f.b.pos = f.pos;
        const br::St before = f.b.st;
        const br::Out o = br::Tick(f.b, r, santa, reach, f.walk, f.prev, f.target, f.speed, active, dt);
        if (o.place) f.pos = o.at;
        if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
        else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
        if (o.cue == br::Cue::Warn) { ++f.warns; f.warnedAt = clock; }
        if (o.cue == br::Cue::Strike) { ++f.signs; f.signAt = f.own; }
        if (o.cue == br::Cue::Charge) { ++f.charges; f.warnedAt = clock; }
        if (o.cue == br::Cue::Wall) ++f.walls;
        if (f.b.st == br::St::Charge && before != br::St::Charge && (before != br::St::Windup || clock - f.warnedAt < br::kChargeWarn - 0.05f)) bad = true;
        if (f.b.st == br::St::Lunge && before != br::St::Lunge) {
            ++f.lunges;
            if (before != br::St::Windup || clock - f.warnedAt < (r.fierce ? br::kNextWindup : br::kWindup) - 0.05f) bad = true;
            if (r.fierce && f.own - f.signAt > br::kSign + 0.05f) bad = true;   // never without its warning
        }
        if (!floorAt(f.pos.x, f.pos.z) || std::fabs(f.pos.y) > 0.01f || (wall && f.pos.z > 3.9f)) bad = true;
        br::Probe(f.b, santa, r, ray);
        most = std::max(most, active);
        clock += dt;
    };
    const auto onPath = [](const SimFoe& f) {
        return !f.b.engaged && f.b.st == br::St::Patrol && std::fabs(f.pos.z - f.way[0].z) < 1e-4f && f.pos.x >= -2.f && f.pos.x <= 2.f && f.speed == f.walk;
    };
    br::Rules rules;
    for (float walk : { 1.2f, 1.9f, 6.f, 12.f, 21.f }) {
        SimFoe f = make(0.f, walk);
        active = 0;
        for (int i = 0; i < 900; ++i) step(f, rules, { 5.f, 0.f, 1.f });
        CHECK(f.warns >= 2 && f.lunges >= 2 && f.b.engaged && active <= 1);          // noticed, chased, struck more than once
        for (int i = 0; i < 1800; ++i) step(f, rules, { 40.f, 0.f, 0.f });            // he is gone: back to its own walk
        CHECK(onPath(f) && active == 0);
        bool ends[2] = {};
        for (int i = 0; i < 900; ++i) { step(f, rules, { 40.f, 0.f, 0.f }); if (f.pos.x <= -1.5f) ends[0] = true; if (f.pos.x >= 1.5f) ends[1] = true; }
        CHECK(onPath(f) && ends[0] && ends[1]);                                       // and walks it from end to end again
        // Off: the same walk as without the mod, to the last bit.
        SimFoe a = make(0.f, walk), b = a;
        br::Rules off;
        off.on = false;
        for (int i = 0; i < 600; ++i) { step(a, off, { 3.f, 0.f, 0.f }); b.GameStep(dt); CHECK(a.pos.x == b.pos.x && a.pos.z == b.pos.z && a.speed == b.speed); }
        // Turned off in the middle of a chase: it goes back by itself.
        SimFoe g = make(0.f, walk);
        for (int i = 0; i < 200; ++i) step(g, rules, { 6.f, 0.f, 2.f });
        CHECK(g.b.engaged);
        for (int i = 0; i < 1300; ++i) step(g, off, { 6.f, 0.f, 2.f });
        CHECK(onPath(g) && active == 0);
        // Santa died: at once.
        SimFoe h = make(0.f, walk);
        for (int i = 0; i < 200; ++i) step(h, rules, { 6.f, 0.f, 2.f });
        const br::Out home = br::Home(h.b, active);
        CHECK(home.place && home.restore && std::fabs(home.at.z) < 1e-4f && active == 0);
    }
    CHECK(!bad);
    // A hole between them: it stops at the edge and gives up. A wall: the same.
    for (int k = 0; k < 2; ++k) {
        hole = k == 0;
        wall = k == 1;
        SimFoe f = make(k == 0 ? 0.f : 1.5f, 1.9f);
        active = 0;
        const br::V santa = k == 0 ? br::V{ 8.f, 0.f, 0.f } : br::V{ 0.f, 0.f, 5.6f };
        for (int i = 0; i < 900; ++i) step(f, rules, santa);
        CHECK(!bad && (k == 1 || f.pos.x <= 3.f) && f.lunges == 0);
        if (k == 1) CHECK(!f.b.engaged);                                              // it never saw him through the wall
    }
    hole = wall = false;
    // Santa running around at random near edges and the hole: it never leaves the floor.
    hole = true;
    uint32_t seed = 7;
    const auto rnd = [&](float lo, float hi) { seed = seed * 1664525u + 1013904223u; return lo + (hi - lo) * float((seed >> 8) & 0xFFFF) / 65535.f; };
    for (int run = 0; run < 12; ++run) {
        SimFoe f = make(run % 3 == 0 ? 5.5f : run % 3 == 1 ? -5.5f : 0.f, run % 2 ? 1.9f : 6.f);
        active = 0;
        br::V santa{ 0.f, 0.f, 0.f };
        for (int i = 0; i < 3000; ++i) {
            if (i % 90 == 0) santa = { rnd(-11.f, 11.f), 0.f, rnd(-5.5f, 5.5f) };
            if (i % 401 == 400 && br::Engage(f.b, f.prev, f.target, f.speed)) br::Stagger(f.b, santa, br::kHitStagger, 1.2f, active);
            step(f, rules, santa);
        }
        CHECK(!bad);
    }
    hole = false;
    // Attackers at once.
    for (int limit : { 1, 2, 0 }) {
        SimFoe f[4] = { make(0.f, 1.9f), make(1.f, 1.9f), make(-1.f, 1.9f), make(2.f, 1.9f) };
        active = most = 0;
        rules.attackers = limit;
        for (int i = 0; i < 1200; ++i) for (SimFoe& s : f) step(s, rules, { 5.f, 0.f, 0.5f });
        CHECK(!bad);
        CHECK(limit == 0 ? most == 4 : most == limit);
    }
    rules.attackers = 1;
    {   // v120 the raven's measure in the platform game (gameplay/measure.hpp)
        namespace me = scit::gameplay::measure;
        me::Turns u;
        CHECK(u.MaySpecial() && u.MayStrike());
        u.Special(1.6f);
        float free_ = 0.f, next_ = 0.f;
        for (float t = 0.f; t < 8.f; t += dt) { u.Step(dt, false, true); if (!free_ && u.MayStrike()) free_ = t; if (!next_ && u.MaySpecial()) next_ = t; }
        CHECK(free_ >= 1.55f && free_ < 1.7f && next_ >= me::kBetween - 0.05f);
        u.Step(dt, true, true);                                              // on a moving platform, off it by a jump, and down
        for (float t = 0.f; t < 3.f; t += dt) u.Step(dt, false, false);
        CHECK(!u.MayStrike());
        for (float t = 0.f; t < me::kRide + 0.1f; t += dt) u.Step(dt, false, true);
        CHECK(u.MayStrike());
        u.Hurt();                                                            // a bell is gone: room for him
        CHECK(!u.MayStrike() && !u.MaySpecial() && u.peace > 2.f);
        for (float t = 0.f; t < me::kBreath + 0.1f; t += dt) u.Step(dt, false, true);
        CHECK(u.MayStrike());
        // A ring of snow: seen for long enough, and a plain jump (4 m/s up or more) is over it when it comes, wherever he stands.
        CHECK(me::kSlamWarn >= 0.8f && 1.4f / me::kSlamSpeed < 0.35f && me::kSlamReach < 9.f);
        CHECK((0.5f - me::kDiveAim) * me::kDiveLeast > 0.33f);               // out of a dive's way: 1.05 m at a run
        // Each kind with the numbers of "Naughty": a charge is never there sooner than a second after its first sign.
        const auto naughty = [&] {
            br::Rules r;
            r.fierce = true; r.pace = 1.25f;
            r.windup = me::kWindup; r.follow = me::kFollow; r.least = me::kLeast; r.chargeSign = me::kLastSign;
            return r;
        };
        for (float walk : { 1.5f, 2.4f, 4.f, 7.f }) for (float far_ : { 4.6f, 5.5f, 7.f, 9.f }) {
            const br::Rules r = naughty();
            SimFoe f = make(0.f, walk);
            active = 0;
            float sign = -1.f, soonest = 9.f, blow = 9.f;
            const int before = f.charges;
            int strikes = 0;
            for (int i = 0; i < 1500; ++i) {
                const br::V at{ f.pos.x < 0.f ? f.pos.x + far_ : f.pos.x - far_, 0.f, 0.f };
                static br::V stands;
                if (f.b.st == br::St::Patrol || f.b.st == br::St::Alert || f.b.st == br::St::Chase) stands = at;
                const br::St was = f.b.st;
                step(f, r, stands);
                if (f.b.st == br::St::Windup && was != br::St::Windup) sign = clock;
                const float gap = br::HDist(f.pos, stands) - reach;
                if (f.b.st == br::St::Charge && gap <= 0.05f && sign >= 0.f) { soonest = std::min(soonest, clock - sign); sign = -1.f; }
                if (f.b.st == br::St::Lunge && was == br::St::Windup) { blow = std::min(blow, clock - sign); ++strikes; }
            }
            if (f.charges > before) CHECK(soonest >= me::kLeast - 0.1f);
            if (strikes) CHECK(blow >= 0.4f);
        }
        {   // He comes off a platform: nobody waits right there, and nobody strikes
            br::Rules r = naughty();
            SimFoe f = make(0.f, 2.4f);
            active = 0;
            for (int i = 0; i < 200; ++i) step(f, r, { 5.f, 0.f, 0.5f });
            CHECK(f.b.engaged);
            r.deferAttack = true; r.clear = me::kClear; r.roam += me::kStepOff;
            const int warned = f.warns + f.charges;
            for (int i = 0; i < 60; ++i) step(f, r, { 5.f, 0.f, 0.5f });     // (what had begun ends)
            const int then = f.warns + f.charges;
            float near_ = 99.f;
            for (int i = 0; i < 240; ++i) { step(f, r, { 5.f, 0.f, 0.5f }); if (i > 100) near_ = std::min(near_, br::HDist(f.pos, { 5.f, 0.f, 0.5f })); }
            CHECK(then <= warned + 1 && f.warns + f.charges == then && near_ > reach + 1.4f);
            r.deferAttack = false; r.clear = 0.f; r.roam = 0.f;
            for (int i = 0; i < 500; ++i) step(f, r, { 5.f, 0.f, 0.5f });
            CHECK(f.warns + f.charges > then);                               // and then it is at him again
        }
        for (float walk : { 1.5f, 2.4f, 4.f }) for (float far_ : { 3.f, 5.5f }) {   // a hit that cost a bell: it is out of him before anything of it counts again
            br::Rules r = naughty();
            SimFoe f = make(0.f, walk);
            me::Turns turns;
            active = 0;
            float hit = -1.f, clear_ = -1.f, next_ = -1.f;
            const br::V stands{ f.pos.x + far_, 0.f, 0.3f };
            for (int i = 0; i < 1500 && next_ < 0.f; ++i) {
                turns.Step(dt, false, true);
                r.deferAttack = !turns.MayStrike();
                r.clear = turns.ride > 0.f ? me::kClear : 0.f;
                r.roam = turns.ride > 0.f ? me::kStepOff : 0.f;
                const br::St was = f.b.st;
                step(f, r, stands);
                const float gap = br::HDist(f.pos, stands) - reach;
                if (hit < 0.f && gap < 0.f && (f.b.st == br::St::Lunge || f.b.st == br::St::Charge)) { hit = clock; turns.Hurt(); }
                if (hit >= 0.f && clear_ < 0.f && gap > 0.2f) clear_ = clock - hit;
                if (hit >= 0.f && f.b.st == br::St::Windup && was != br::St::Windup) next_ = clock - hit;
            }
            CHECK(hit >= 0.f && clear_ > 0.f && clear_ < 2.9f && next_ > clear_ && next_ >= me::kBreath - 0.1f);
        }
        bad = false;                                                         // (the checks above of when a strike may begin know the older times)
        {   // v121: a leap onto the ledge he stands on: seen for a second before anything of it counts, and it comes down beside him
            int leaps = 0;
            for (float h : { -2.f, 1.5f, 3.f }) for (float back : { 0.8f, 2.5f, 3.5f }) for (float r0 : { 1.7f, 2.4f }) {
                SimFoe f = make(0.f, 2.4f);
                f.way[0] = { 0.f, 0.f, -5.f }; f.way[1] = { 0.f, 0.f, 5.f };
                f.pos = f.prev = f.way[0]; f.target = f.way[1];
                const br::V m{ 3.f + back, h, 0.f };
                const auto ray = [&](br::V p, br::V d, float len, float& dist) {
                    if (d.y < -.9f) { dist = p.y - (p.x < 3.f ? 0.f : h); return dist >= 0.f && dist <= len ? 1 : 0; }
                    if (d.y > .9f || (p.x < 3.f) == (p.x + d.x * len < 3.f)) return 0;
                    const float t = (3.f - p.x) / d.x, y = p.y + d.y * t;
                    if (t < 0.f || t > len || y > std::max(0.f, h) || y < std::min(0.f, h)) return 0;
                    dist = t;
                    return 1;
                };
                active = 0;
                float crouch = -1.f;
                for (float t = 0.f; t < 12.f; t += dt) {
                    f.b.pos = f.pos;
                    br::Rules r = naughty();
                    r.on = r.jump = true; r.sight = 9.f; r.noise = 1;
                    br::Climb(r, 1);
                    r.crouch = me::kCrouch; r.landOff = r0 + me::kBeside;
                    br::Probe(f.b, m, r, ray);
                    const br::Out o = br::Tick(f.b, r, m, r0, f.walk, f.prev, f.target, f.speed, active, dt);
                    if (o.place) f.pos = o.at;
                    if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                    else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
                    if (o.cue == br::Cue::Crouch) { crouch = t; ++leaps; CHECK(br::HDist(f.b.leapTo, m) >= r0 + me::kBeside - 0.01f); }
                    if (crouch >= 0.f && (f.b.st == br::St::Windup || f.b.st == br::St::Charge)) { CHECK(t - crouch >= 1.f); crouch = -1.f; }
                    f.GameStep(dt);
                }
            }
            CHECK(leaps > 5);
            active = 0;
        }
        {   // v121: the ring of snow ends at a wall and at a gap, and does not come out again behind them; a step in the ground is nothing
            me::RingPart p;
            for (float r = 0.f; r < 8.f; r += 0.1f) CHECK(p.Step(true, false, r));
            me::RingPart gap;
            for (float r = 0.f; r < 8.f; r += 0.1f) gap.Step(r < 3.f || r > 4.5f, false, r);
            CHECK(gap.over && gap.ground < 3.05f);
            me::RingPart crack;
            for (float r = 0.f; r < 8.f; r += 0.1f) crack.Step(r < 3.f || r > 3.4f, false, r);
            CHECK(!crack.over);
            me::RingPart hedge;
            CHECK(hedge.Step(true, false, 1.f) && !hedge.Step(true, true, 1.5f) && !hedge.Step(true, false, 2.f));
            CHECK(me::PartAt(1.f, 0.f) == 0 && me::PartAt(0.f, 1.f) == 6 && me::PartAt(-1.f, 0.f) == 12 && me::PartAt(0.f, -1.f) == 18 && me::PartAt(1.f, -0.01f) == 0);
        }
        {   // v121: a yeti's own snowball is a turn as any other, and then it is the others'
            me::Turns t;
            CHECK(t.MayThrow());
            t.Own(3.f);
            CHECK(!t.MayThrow() && !t.MayStrike() && !t.MaySpecial());
            float strikes = 0.f, throws = 0.f;
            for (float s = 0.f; s < 6.f; s += dt) { t.Step(dt, false, true); if (!strikes && t.MayStrike()) strikes = s; if (!throws && t.MayThrow()) throws = s; }
            CHECK(strikes > 2.9f && strikes < 3.1f && throws > strikes + me::kOwnRest - 0.05f);
            t.Special(1.5f);
            CHECK(!t.MayThrow());
            for (float s = 0.f; s < 1.6f; s += dt) t.Step(dt, true, false);  // (he rides: the yetis' own balls go on)
            CHECK(t.MayThrow() && !t.MayStrike());
            CHECK(me::MarkHigh(367, 367) > 4.f && me::MarkHigh(472, 367) < 3.f && me::MarkHigh(765, 367) < 3.f && me::MarkHigh(1, 1) < 1.5f);
        }
    }
    {   // v24: heard from behind: it walks towards +x, he is at its back
        CHECK(br::HearAt(9.f, 2, 1.9f) > 5.3f && br::HearAt(9.f, 3, 1.9f) > 7.1f && br::HearAt(9.f, 1, 1.9f) < 3.2f && br::HearAt(9.f, 0, 1.9f) < 3.f);
        const auto notices = [&](float away, int noise, bool behindWall) {
            SimFoe f = make(0.f, 1.9f);
            br::Rules r;
            r.noise = noise;
            active = 0;
            wall = behindWall;
            const br::V at = behindWall ? br::V{ 0.3f, 0.f, 4.5f } : br::V{ f.pos.x - away, 0.f, 0.f };
            bool seen = false;
            for (int i = 0; i < 30; ++i) { step(f, r, at); seen = seen || f.b.engaged; }   // half a second: it doesn't turn round yet
            wall = false;
            return seen;
        };
        CHECK(!notices(4.5f, -1, false) && notices(4.5f, 2, false) && !notices(4.5f, 1, false) && !notices(4.5f, 0, false));
        CHECK(!notices(6.3f, 2, false) && notices(6.3f, 3, false) && notices(3.f, 1, false) && !notices(0.f, 3, true));
    }
    {   // v24 Fierce
        br::Rules fierce;
        fierce.fierce = true;
        CHECK(br::ComboOf(367) == 3 && br::ComboOf(14) == 3 && br::ComboOf(2) == 2);
        for (float walk : { 1.2f, 1.9f, 6.f, 12.f }) {
            SimFoe f = make(0.f, walk);
            active = most = 0;
            int row = 0, longest = 0, was = 0;
            for (int i = 0; i < 1800; ++i) {
                step(f, fierce, { 5.f, 0.f, 0.6f });
                if (f.lunges > was) { was = f.lunges; longest = std::max(longest, ++row); }
                if (f.b.st == br::St::Recover) row = 0;
            }
            CHECK(f.charges >= 1 && f.lunges >= 2 && longest == 2 && f.signs >= f.lunges && most == 1);
            for (int i = 0; i < 2400; ++i) step(f, fierce, { 40.f, 0.f, 0.f });
            CHECK(onPath(f) && active == 0);
        }
        CHECK(!bad);
        // A charge: a step aside once it runs is enough, standing still is not.
        for (int aside = 0; aside < 2; ++aside) {
            SimFoe f = make(0.f, 1.9f);
            active = 0;
            br::V santa{ 6.5f, 0.f, 0.f };
            float closest = 99.f;
            bool ran = false;
            for (int i = 0; i < 400 && !(ran && f.b.st != br::St::Charge); ++i) {
                step(f, fierce, santa);
                if (f.b.st != br::St::Charge) continue;
                ran = true;
                if (aside && santa.z < 3.f) santa.z += 6.9f * dt;
                closest = std::min(closest, br::HDist(f.pos, santa));
            }
            CHECK(ran && (aside ? closest > reach : closest < reach));
        }
        // Into a wall it runs itself dizzy; over an edge never (`bad`).
        {
            SimFoe f = make(0.f, 1.9f);
            active = 0;
            br::V santa{ 0.f, 0.f, 3.8f };
            wall = true;
            fierce.noise = 3;
            f.pos.z = f.prev.z = f.target.z = f.way[0].z = f.way[1].z = -2.f;
            for (int i = 0; i < 600 && !f.walls; ++i) {
                step(f, fierce, santa);
                if (f.b.st == br::St::Charge) santa.x = 6.f;
            }
            CHECK(f.walls == 1 && f.b.st == br::St::Stagger && !bad);
            wall = false;
            fierce.noise = -1;
        }
        hole = true;
        for (int run = 0; run < 12; ++run) {
            SimFoe f = make(run % 3 == 0 ? 5.5f : run % 3 == 1 ? -5.5f : 0.f, run % 2 ? 1.9f : 6.f);
            active = 0;
            br::V santa{ 0.f, 0.f, 0.f };
            for (int i = 0; i < 3000; ++i) {
                if (i % 90 == 0) santa = { rnd(-11.f, 11.f), 0.f, rnd(-5.5f, 5.5f) };
                step(f, fierce, santa);
            }
            CHECK(!bad);
        }
        hole = false;
        for (int limit : { 1, 2 }) {
            SimFoe f[4] = { make(0.f, 1.9f), make(1.f, 1.9f), make(-1.f, 1.9f), make(2.f, 1.9f) };
            active = most = 0;
            fierce.attackers = limit;
            for (int i = 0; i < 1200; ++i) for (SimFoe& s : f) step(s, fierce, { 5.f, 0.f, 0.5f });
            CHECK(!bad && most == limit);
        }
        fierce.attackers = 1;
        for (int style = 0; style < 2; ++style) {   // hit every third of a second: Fierce strikes on, Normal can be held
            SimFoe f = make(0.f, 1.9f);
            fierce.fierce = style == 1;
            active = 0;
            for (int i = 0; i < 1200; ++i) {
                step(f, fierce, { 5.f, 0.f, 0.6f });
                if (i % 20 == 0 && f.b.engaged) br::TakeHit(f.b, fierce.fierce, { 5.f, 0.f, 0.6f }, active);
            }
            CHECK(style ? f.lunges >= 4 : f.lunges == 0);
        }
        // The parry: from the sign to the touch, not before and not after.
        {
            SimFoe f = make(0.f, 1.9f);
            active = 0;
            bool early = false, inTime = true, late = false;
            for (int i = 0; i < 1200; ++i) {
                step(f, fierce, { 5.f, 0.f, 0.6f });
                const bool can = br::Parryable(f.b);
                if (f.b.st == br::St::Windup && !f.b.signalled && can) early = true;
                if (f.b.st == br::St::Lunge && !can) inTime = false;
                if ((f.b.st == br::St::Recover || f.b.st == br::St::Chase || f.b.st == br::St::Stagger) && can) late = true;
            }
            CHECK(!early && inTime && !late);
            CHECK(br::Parries(10.2, 10.0, 9.0) && !br::Parries(10.4, 10.0, 9.0) && !br::Parries(10.2, 10.0, 9.6) && br::Parries(10.1, 10.0, -1.0) && !br::Parries(10.0, -1.0, -1.0));
            br::Set(f.b, br::St::Lunge, active);
            br::Stagger(f.b, { 5.f, 0.f, 0.6f }, br::kSwingStagger, 0.8f, active);
            f.b.open = true;
            for (int i = 0; i < 80; ++i) step(f, fierce, { 5.f, 0.f, 0.6f });
            CHECK(f.b.st == br::St::Stagger && f.b.open);
            for (int i = 0; i < 20; ++i) step(f, fierce, { 5.f, 0.f, 0.6f });
            CHECK(f.b.st != br::St::Stagger && !f.b.open);
        }
    }
    {   // v26: Santa where it can't walk to. A ledge `high` above its floor from x = 5 on, after a gap of `gap`.
        bool hunting = false;                                // v39
        const auto run = [&](float high, float gap, bool jump, bool toss, float santaX, bool fierceStyle, float seconds, float roof, bool wallAhead, SimFoe& f, int& tosses, int& leaps) {
            const auto height = [&](float x, float z, float& y) {
                if (std::fabs(z) > 6.f || x < -12.f || x > 12.f) return false;
                if (x > 5.f - gap && x < 5.f) return false;
                y = x >= 5.f ? high : 0.f;
                return true;
            };
            const auto rayB = [&](br::V a, br::V d, float len, float& dist) {
                float y = 0.f;
                if (d.y < -0.9f) { if (!height(a.x, a.z, y) || a.y < y) return 0; dist = a.y - y; return dist <= len ? 1 : 0; }
                if (d.y > 0.9f) { if (roof > a.y && roof - a.y <= len) { dist = roof - a.y; return 1; } return 0; }
                for (float k = 0.f; k <= len; k += 0.05f) {
                    const br::V p{ a.x + d.x * k, a.y + d.y * k, a.z + d.z * k };
                    if ((height(p.x, p.z, y) && p.y < y - 0.01f) || (wallAhead && p.x > 4.2f && p.x < 4.6f)) { dist = k; return 1; }
                }
                return 0;
            };
            br::Rules r;
            r.jump = jump;
            r.toss = toss;
            r.fierce = fierceStyle;
            active = most = 0;
            tosses = leaps = 0;
            float y = 0.f;
            height(santaX, 0.f, y);
            if (hunting) { r.pace = br::PaceOf(3); br::Hunt(r, 6.9f); }
            const br::V santa{ santaX, y, 0.f };
            bool ok = true;
            float lastToss = -99.f, aimAt = -99.f;
            for (float t = 0.f; t < seconds; t += dt) {
                f.GameStep(dt);
                f.b.pos = f.pos;
                const bool flew = f.b.flying;
                const br::Out o = br::Tick(f.b, r, t < seconds * 0.6f ? santa : br::V{ -60.f, 0.f, 0.f }, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                if (o.place) f.pos = o.at;
                if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
                if (o.cue == br::Cue::Aim) aimAt = t;
                if (o.cue == br::Cue::Crouch) ++leaps;
                if (o.toss) { ++tosses; ok = ok && f.b.los && t - aimAt > br::kTossWarn / r.pace - 0.05f && t - lastToss > r.TossPause() / r.pace - 0.05f; lastToss = t; }
                if (!f.b.flying && !flew) ok = ok && height(f.pos.x, f.pos.z, y) && std::fabs(f.pos.y - y) < 0.72f;   // always on a floor
                br::Probe(f.b, t < seconds * 0.6f ? santa : br::V{ -60.f, 0.f, 0.f }, r, rayB);
                most = std::max(most, active);
            }
            return ok && most <= 1 && active == 0 && std::fabs(f.pos.z) < 0.01f && std::fabs(f.pos.y) < 0.01f && f.pos.x > -2.01f && f.pos.x < 2.01f;   // and home again
        };
        {   // v70: a fence between them, 6 m wide, on one floor: it goes round an end of it and gets to him
            for (float santaZ : { 0.f, 1.5f, -2.f }) {
                const auto rayW = [&](br::V a, br::V d, float len, float& dist) {
                    if (d.y < -0.9f) { if (std::fabs(a.z) > 9.f || a.x < -12.f || a.x > 14.f || a.y < 0.f) return 0; dist = a.y; return dist <= len ? 1 : 0; }
                    if (d.y > 0.9f) return 0;
                    for (float k = 0.f; k <= len; k += 0.05f) {
                        const br::V p{ a.x + d.x * k, a.y + d.y * k, a.z + d.z * k };
                        if (p.x > 4.2f && p.x < 4.6f && std::fabs(p.z) < 3.f && p.y < 1.4f) { dist = k; return 1; }
                    }
                    return 0;
                };
                SimFoe f = make(0.f, 1.9f);
                br::Rules r;
                r.jump = false;
                r.toss = false;
                r.roam = 40.f;
                r.roused = true;   // it knows of him (a fence is no free line)
                active = 0;
                const br::V santa{ 9.f, 0.f, santaZ };
                float best = 99.f;
                bool through = false;
                for (float t = 0.f; t < 30.f; t += dt) {
                    f.GameStep(dt);
                    f.b.pos = f.pos;
                    const br::Out o = br::Tick(f.b, r, santa, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                    if (o.place) f.pos = o.at;
                    if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                    else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
                    through = through || (f.pos.x > 4.2f && f.pos.x < 4.6f && std::fabs(f.pos.z) < 2.9f);
                    best = std::min(best, br::HDist(f.pos, santa));
                    br::Probe(f.b, santa, r, rayW);
                }
                CHECK(!through && best < reach + 1.5f && f.b.rounds >= 1);
            }
            active = 0;
        }
        int tosses = 0, leaps = 0;
        for (int style = 0; style < 2; ++style) {
            for (float high : { 1.f, 1.6f, 2.4f }) {            // up to him, down again, home
                SimFoe f = make(0.f, 1.9f);
                CHECK(run(high, 0.f, true, true, 8.f, style == 1, 40.f, 99.f, false, f, tosses, leaps) && leaps >= 1);
            }
            for (float high : { 3.2f, 4.5f }) {                 // too high: it throws, with its pauses
                SimFoe f = make(0.f, 1.9f);
                CHECK(run(high, 0.f, true, true, 5.6f, style == 1, 40.f, 99.f, false, f, tosses, leaps) && leaps == 0 && tosses >= (style ? 6 : 4) && tosses <= 10);
            }
            SimFoe f = make(0.f, 1.9f);
            CHECK(run(0.f, 2.5f, true, false, 8.f, style == 1, 40.f, 99.f, false, f, tosses, leaps) && leaps >= 1 && tosses == 0);   // over a gap
        }
        SimFoe a = make(0.f, 1.9f), b = make(0.f, 1.9f), c = make(0.f, 1.9f), d = make(0.f, 1.9f), e = make(0.f, 1.9f);
        CHECK(run(1.6f, 0.f, false, false, 8.f, false, 40.f, 99.f, false, a, tosses, leaps) && leaps == 0 && tosses == 0);     // Wait
        CHECK(run(1.6f, 0.f, false, true, 8.f, false, 40.f, 99.f, false, b, tosses, leaps) && leaps == 0 && tosses >= 4);      // Throw
        CHECK(run(1.6f, 0.f, true, false, 8.f, false, 40.f, 2.2f, false, c, tosses, leaps) && leaps == 0);                     // no room under the roof
        CHECK(run(0.f, 0.f, true, true, 8.f, false, 40.f, 99.f, true, d, tosses, leaps) && leaps == 0 && tosses == 0);         // a wall between
        CHECK(run(0.f, 0.f, true, true, 4.f, false, 40.f, 99.f, false, e, tosses, leaps) && leaps == 0 && tosses == 0);        // level ground: just fights
        hunting = true;                                      // v39: ledges and gaps that were safe, and too high: more snowballs
        for (float high : { 1.f, 2.4f, 3.2f, 4.4f }) {
            SimFoe h = make(0.f, 1.9f);
            CHECK(run(high, 0.f, true, true, high > 3.f ? 6.4f : 8.f, true, 40.f, 99.f, false, h, tosses, leaps) && leaps >= 1);
        }
        {
            SimFoe h = make(0.f, 1.9f), g = make(0.f, 1.9f);
            CHECK(run(6.f, 0.f, true, true, 5.6f, true, 40.f, 99.f, false, h, tosses, leaps) && leaps == 0 && tosses >= 12);
            CHECK(run(0.f, 2.9f, true, false, 8.f, true, 40.f, 99.f, false, g, tosses, leaps) && leaps >= 1);
        }
        hunting = false;
        {   // hit in the air: it lands first, then staggers
            br::Body x;
            int n = 0;
            x.floorKnown = true;
            br::Engage(x, {}, { 1.f, 0.f, 0.f }, 1.9f);
            br::Set(x, br::St::Leap, n);
            br::Fly(x, { 3.f, 2.f, 0.f });
            br::Rules r;
            br::TakeHit(x, false, { 4.f, 2.f, 0.f }, n);
            CHECK(x.flying && x.st == br::St::Leap);
            for (int i = 0; i < 120 && x.flying; ++i) br::Tick(x, r, { 4.f, 2.f, 0.f }, reach, 1.9f, x.pos, x.pos, 0.f, n, dt);
            CHECK(!x.flying && x.st == br::St::Stagger && x.pos.x == 3.f && x.pos.y == 2.f);
        }
    }
    {   // v49: the time out of reach, and jumping on heads
        br::Perch p;
        const auto go = [&](float s, bool out, bool struck) { for (float t = 0.f; t < s; t += dt) p.Tick(out, struck, dt); };
        go(5.f, true, false);
        CHECK(!p.On());
        go(1.f, false, false);                   // a short lull
        go(1.2f, true, false);
        CHECK(p.On());
        go(2.f, false, false);
        CHECK(!p.On() && p.t == 0.f);
        go(7.f, true, false);
        p.Tick(true, true, dt);                  // one gets to him: not out of reach
        CHECK(!p.On());
        namespace av = scit::gameplay::adv;
        namespace hazards = scit::gameplay::hazards;
        for (int limit : {0,1,2}) {
            int active = 0;
            for (int enemy = 0; enemy < 6; ++enemy)
                if (hazards::Room(true,active,limit)) ++active;
            CHECK(active == (limit ? limit : 3));
            CHECK(!hazards::Room(false,0,limit));
        }
        for (float radius : {.3f, 4.f, 10.f}) {
            int pieces = 0;
            bool aligned = true;
            hazards::Models({{},radius,2,.5f}, [&](scit::shooter::math::V3 at,int mesh,float size,float,float) {
                aligned &= mesh == 8 && size > 0.f && size <= 1.f;
                aligned &= std::abs(std::hypot(at.x,at.z)-radius) < .001f;
                ++pieces;
            });
            CHECK(aligned && pieces >= 10 && pieces <= 40);
        }
        for (int kind : {0,1,3,4,6,7}) {
            int models = 0;
            bool validModels = true;
            hazards::Models({{},1.f,kind,.5f}, [&](scit::shooter::math::V3,int mesh,float size,float,float) {
                ++models;
                validModels &= mesh > 0 && mesh <= 23 && size > 0.f;
            });
            CHECK(validModels && models > 0);
        }
        {   // Blizzard's pictures of the same attacks: as large as what hurts, from the warning to the end, and each is drawn.
            namespace afx = scit::shooter::afx;
            struct Case { int kind; float radius, warn, life, grow; afx::Is first, then; };
            for (const Case& c : { Case{ 0, 2.3f, 1.4f, 1.4f + hazards::kLanded, 0.f, afx::Is::Icicles, afx::Is::Shatter }, Case{ 4, 1.4f, 1.3f, 1.3f + hazards::kLanded, 0.f, afx::Is::Icicles, afx::Is::Shatter },
                                   Case{ 1, 1.8f, 1.2f, 5.2f, 0.f, afx::Is::Heat, afx::Is::Fire }, Case{ 2, 10.f, .42f, 3.f, 6.f, afx::Is::Wave, afx::Is::Wave }, Case{ 3, .75f, 0.f, 5.f, 0.f, afx::Is::Patch, afx::Is::Patch } }) {
                bool cued = false;
                int seen = 0;
                for (float age = 0.01f; age < c.life - .01f; age += .05f) {
                    afx::Shot s;
                    const bool warns = age < c.warn, falls = c.kind == 0 || c.kind == 4;
                    if (!hazards::PictureOf({ { 1.f, 0.f, 8.f }, c.kind, c.radius, age, c.warn, c.life, c.grow, falls && !warns, 1.f }, s)) { CHECK(c.kind == 2 && (warns || c.grow * (age - c.warn) > c.radius - .4f || c.grow * (age - c.warn) < .06f)); continue; }
                    ++seen;
                    cued = cued || s.cued;
                    CHECK(s.is == (warns ? c.first : c.then) && std::fabs(s.size - (c.kind == 2 ? c.grow * (age - c.warn) : c.radius)) < 1e-3f);
                    scit::shooter::vm::Drawn solid;
                    afx::Soft soft;
                    afx::Build(s, afx::ViewFrom({ 0.f, 3.f, 0.f }, 0.f, -12.f), 1.f, solid, soft);
                    scit::shooter::vm::Finish(solid);
                    soft.Finish();
                    CHECK(!solid.ix.empty() || !soft.ix.empty());
                }
                CHECK(seen > 20 && cued == (c.kind == 0 || c.kind == 4 || c.kind == 2));
            }
        }
        namespace snow = scit::gameplay::snow;
        snow::Pool pool;
        pool.Emit({}, snow::Event::Pound, 1000);
        int visible = 0, rim = 0, stars = 0;
        bool finite = true;
        auto inspect = [&](scit::game::Vec3 point, int mesh, float size, float, float) {
            ++visible;
            finite &= size > 0.f && std::isfinite(point.y);
            if (std::abs(std::hypot(point.x, point.z) - 1.08f) < .001f) ++rim;
            if (mesh == 19) ++stars;
        };
        pool.Visit(1200, inspect);
        CHECK(visible == 48 && rim == 28 && stars == 0);
        pool.Emit({}, snow::Event::Hit, 1200);
        pool.Emit({}, snow::Event::Defeat, 1200);
        visible = 0;
        pool.Visit(1200, inspect);
        CHECK(visible == 80 && stars == 6);
        pool.Emit({}, snow::Event::Pound, 1200);
        visible = 0;
        pool.Visit(1200, inspect);
        CHECK(visible == 96);
        visible = 0;
        pool.Visit(1900, inspect);
        CHECK(visible == 0 && finite);
        pool.Emit({}, snow::Event::Parry, 2000);
        stars = visible = 0;
        pool.Visit(2050,inspect);
        CHECK(visible == 16 && stars == 8 && finite);
        pool.signals.Add({{},14,.3f});
        pool.signalsUntil=2510;
        pool.swing={{},24,2.6f,.4f};
        pool.swingUntil=2520;
        visible=0;
        pool.Visit(2500,inspect);
        CHECK(visible==2);
        visible=0;
        pool.Visit(2515,inspect);
        CHECK(visible==1);
        visible=0;
        pool.Visit(2520,inspect);
        CHECK(visible==0 && finite);

        // Each attack begins on the ground. A chained bounce is tested separately below.
        for (int tough = 0; tough <= 2; ++tough) {
            int previous = 0;
            for (unsigned id : {1u, 2u, 13u, 367u}) {
                const int hp = scit::gameplay::brain::Hits(id, true, tough);
                CHECK(hp > previous);
                previous = hp;
                for (bool nightmare : {false, true}) {
                    const int normal = av::HeadDamage(false, false, nightmare);
                    const int pound = av::HeadDamage(true, false, nightmare);
                    CHECK((hp+pound-1)/pound <= (hp+normal-1)/normal);
                    CHECK(pound > normal && pound <= 3);
                    if (id == 367) CHECK(hp > pound);
                }
            }
        }
        CHECK(av::HeadDamage(false, false, false) == 2 && av::HeadDamage(true, false, false) == 3 && av::HeadDamage(false, true, false) == 1 && av::HeadDamage(true, true, false) == 2);
        CHECK(av::HeadDamage(false, false, true) == 1 && av::HeadDamage(false, true, true) == 1 && av::HeadDamage(true, false, true) == 2);   // Nightmare as it was
        br::Rules r;
        br::Climb(r, 0);
        CHECK(r.leapUp == br::kLeapUp && r.leapDown == br::kLeapDown && r.leapFar == br::kLeapFar);   // Normal as it was
        br::Climb(r, 1); CHECK(r.leapUp == 3.5f);
        br::Climb(r, 2); CHECK(r.leapUp == 4.5f);
    }
    {   // v49: no safe high ground. Santa stands still on a ledge (from x = 5 on) or on a post (1 m square), close to its edge.
        struct Seen { int warns = 0, strikes = 0, tosses = 0, leaps = 0; float reachIt = 0.f, touch = 0.f, longest = 0.f; bool ok = true; };
        const auto watch = [&](bool post, float high, float santaX, int style, bool hits) {   // style 0 Normal, 1 fierce, 2 Nightmare
            const auto height = [&](float x, float z, float& y) {
                if (std::fabs(z) > 8.f || x < -12.f || x > 14.f) return false;
                y = (post ? x >= 5.f && x <= 6.f && std::fabs(z) <= 0.5f : x >= 5.f) ? high : 0.f;
                return true;
            };
            const auto rayB = [&](br::V a, br::V d, float len, float& dist) {
                float y = 0.f;
                if (d.y < -0.9f) { if (!height(a.x, a.z, y) || a.y < y) return 0; dist = a.y - y; return dist <= len ? 1 : 0; }
                for (float k = 0.f; k <= len; k += 0.05f) {
                    const br::V q{ a.x + d.x * k, a.y + d.y * k, a.z + d.z * k };
                    if (height(q.x, q.z, y) && q.y < y - 0.01f) { dist = k; return 1; }
                }
                return 0;
            };
            br::Rules r;
            r.jump = r.toss = true;
            r.fierce = style > 0;
            br::Climb(r, style);
            if (style == 2) { r.pace = br::PaceOf(3); br::Hunt(r, 6.9f); }
            SimFoe f = make(0.f, 1.9f);
            Seen n;
            active = 0;
            const br::V santa{ santaX, high, 0.f };
            float quiet = 0.f, met = -1.f, lastHit = 0.f;
            for (float t = 0.f; t < 40.f; t += dt) {
                f.GameStep(dt);
                f.b.pos = f.pos;
                const br::St before = f.b.st;
                const br::Out o = br::Tick(f.b, r, santa, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                if (o.place) f.pos = o.at;
                if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
                const bool strikes = (f.b.st == br::St::Lunge || f.b.st == br::St::Charge) && before != f.b.st;
                if (o.cue == br::Cue::Warn) ++n.warns;
                if (o.cue == br::Cue::Crouch) ++n.leaps;
                n.strikes += strikes;
                n.tosses += o.toss;
                if (f.b.engaged && met < 0.f) met = t;
                const bool touches = !br::Harmless(f.b) && br::HDist(f.pos, santa) < reach && std::fabs(f.pos.y - high) < 0.6f;   // next to him: that hurts too
                n.touch += touches ? dt : 0.f;
                quiet = strikes || touches || o.toss || o.cue == br::Cue::Crouch || f.b.flying || met < 0.f ? 0.f : quiet + dt;
                n.longest = std::max(n.longest, quiet);
                const float d = br::HDist(f.pos, santa), dy = std::fabs(f.pos.y - high);
                if (met >= 0.f && t > met + 4.f && dy >= 0.6f && d < 3.2f && dy < 2.3f) {   // the sack reaches it, it can't reach him
                    n.reachIt += dt;
                    if (hits && t - lastHit > 0.6f) { lastHit = t; br::TakeHit(f.b, r.fierce, santa, active); }
                }
                float y = 0.f;
                if (!f.b.flying) n.ok = n.ok && height(f.pos.x, f.pos.z, y) && std::fabs(f.pos.y - y) < 0.72f;
                br::Probe(f.b, santa, r, rayB);
            }
            n.ok = n.ok && (met >= 0.f || (high > 5.f && style < 2)) && active <= 1;   // 6 m up only Nightmare notices him
            if (met < 0.f) n.tosses = 99;
            return n;
        };
        int wrong = 0;
        for (int style : { 0, 1, 2 }) for (bool post : { false, true }) for (float high : { 0.5f, 0.8f, 1.f, 1.3f, 1.6f, 2.4f, 3.2f, 4.5f, 6.f }) for (float at : { 5.2f, 5.5f, 5.9f }) for (bool hits : { false, true }) {
            const Seen n = watch(post, high, at, style, hits);
            const bool good = n.ok && n.longest < 7.f && n.reachIt < 5.f && (high < 0.6f || n.strikes + n.tosses + n.leaps >= 4 || n.touch > 8.f);
            if (good) continue;
            ++wrong;
            std::printf("  high ground: style %d %s %.1f m, Santa at %.1f%s: %d warnings, %d strikes, %d throws, %d leaps, quiet %.1f s, in sack range %.1f s%s\n", style, post ? "post" : "ledge", double(high), double(at),
                        hits ? " hitting" : "", n.warns, n.strikes, n.tosses, n.leaps, double(n.longest), double(n.reachIt), n.ok ? "" : ", NOT ON A FLOOR");
        }
        std::printf("  high ground: %d of 324 places are safe for Santa\n", wrong);
        CHECK(wrong == 0);
    }
    {   // v24: older files
        const auto file = [](int ai) { return scit::core::ParseConfigToml("[Gameplay]\ncreature_ai = " + std::to_string(ai) + "\n").config; };
        CHECK(file(0).creature_fight == 0 && file(1).creature_fight == 1 && file(1).creature_where == 0 && file(2).creature_fight == 1 && file(2).creature_where == 1);
        scit::core::ModConfig a;
        scit::core::presets::Apply(a, scit::core::presets::kAdventure);
        CHECK(a.creature_fight == 2 && a.creature_where == 0 && a.creature_reach == 3 && a.santa_dash_style == 0);
        a.creature_reach = 1;
        CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(a)).config.creature_reach == 1);
    }
    {   // v38 the rush
        br::Rules rr;
        rr.sight = 13.f;
        CHECK(br::Parries(1.0, 0.75, -1.0) && !br::Parries(1.0, 0.75, -1.0, br::kParryTight) && br::Parries(1.0, 0.85, -1.0, br::kParryTight));
        const bool was = bad;
        for (int rush : { 1, 2, 3 }) for (bool fierce : { false, true }) for (float walk : { 1.2f, 1.9f, 3.f, 6.f, 12.f }) {
            rr.rush = rush;
            rr.fierce = fierce || rush == 3;
            rr.pace = br::PaceOf(rush == 3 ? 3 : 0);
            if (rush == 3) br::Hunt(rr, 6.9f);               // Santa at 1.15x
            // way: 0 stands, 1 dashes aside when its direction is fixed, 2 dashes as soon as it runs and then stands.
            for (int way = 0; way < 3; ++way) {
                SimFoe f = make(0.f, walk);
                active = 0;
                br::V santa{ 9.f, 0.f, 0.f };
                float closest = 99.f, gone = 0.f, flash = -1.f, touch = -1.f, t = 0.f, side = 0.f;
                bool ran = false;
                for (int i = 0; i < 900 && !(ran && f.b.st != br::St::Charge); ++i, t += dt) {
                    const int signs = f.signs;
                    step(f, rr, santa);
                    if (f.b.st != br::St::Charge || !f.b.rushing) continue;
                    if (!ran) side = f.pos.z > 0.f ? -1.f : 1.f;
                    ran = true;
                    if (f.signs > signs) flash = t;
                    if (way && (way == 2 || f.b.fixed) && gone < 3.6f) { santa.z += side * 13.f * dt; gone += 13.f * dt; }   // a dash
                    const float now = br::HDist(f.pos, santa);
                    closest = std::min(closest, now);
                    if (touch < 0.f && now <= reach) touch = t;
                }
                CHECK(ran && f.b.st == br::St::Recover);
                CHECK(way == 1 ? closest > reach : closest <= reach);
                if (way == 0) CHECK(flash >= 0.f && touch - flash >= 0.3f);
                for (int i = 0; i < 2400; ++i) step(f, rr, { 40.f, 0.f, 0.f });
                CHECK(onPath(f) && active == 0);
            }
            // Strikes in Nightmare: the flash is at least as long as ever.
            SimFoe f = make(0.f, walk);
            active = 0;
            int lunges = 0;
            for (int i = 0; i < 1800; ++i) {
                step(f, rr, { 5.f, 0.f, 0.6f });
                if (f.lunges > lunges) { lunges = f.lunges; if (rr.fierce) CHECK(f.own - f.signAt >= br::kSign - 0.02f); }
            }
        }
        {   // v39: he runs from place to place and keeps away from it, on open ground. How often is he caught?
            const auto open = [](br::V f, br::V d, float len, float& dist) { if (d.y < -0.9f) { dist = f.y; return f.y >= 0.f && f.y <= len ? 1 : 0; } return 0; };
            int hits[2][2] = {};
            float chased[2] = {};
            for (int hunt = 0; hunt < 2; ++hunt) for (int sprint = 0; sprint < 2; ++sprint) for (int run = 0; run < 10; ++run) {
                br::Rules h;
                h.fierce = true; h.rush = 3; h.sight = 13.f; h.pace = br::PaceOf(hunt ? 3 : 2);
                if (hunt) br::Hunt(h, 6.9f);
                SimFoe f = make(0.f, 3.07f);
                active = 0;
                float safe = 0.f;
                br::V santa{ 9.f, 0.f, 0.f }, goal = santa;
                for (int i = 0; i < 3600; ++i) {
                    if (br::HDist(santa, goal) < 1.f) goal = { rnd(-14.f, 14.f), 0.f, rnd(-14.f, 14.f) };
                    br::V way = br::HDir(santa, goal);
                    const float apart = br::HDist(santa, f.pos);
                    if (apart < 6.f) { const br::V off = br::HDir(f.pos, santa); way = br::HDir({}, { way.x + off.x * 1.5f, 0.f, way.z + off.z * 1.5f }); }
                    santa = br::Add(santa, way, (sprint ? 9.3f : 6.9f) * dt);
                    f.GameStep(dt);
                    f.b.pos = f.pos;
                    const br::Out o = br::Tick(f.b, h, santa, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                    if (o.place) f.pos = o.at;
                    if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                    else if (o.drive) { f.prev = f.pos; f.target = o.target; f.speed = o.speed; }
                    br::Probe(f.b, santa, h, open);
                    if (f.b.engaged && f.b.st != br::St::Return) chased[hunt] += dt;
                    safe -= dt;
                    if (safe <= 0.f && br::HDist(f.pos, santa) < reach && !br::Harmless(f.b)) { ++hits[hunt][sprint]; safe = 1.2f; }
                }
            }
            std::printf("  hunt: caught in 10 minutes running %d -> %d, sprinting %d -> %d; after him %.0f%% -> %.0f%% of the time\n", hits[0][0], hits[1][0], hits[0][1], hits[1][1],
                        double(chased[0]) / 12.0, double(chased[1]) / 12.0);
            CHECK(hits[1][0] > hits[0][0] && hits[1][1] > hits[0][1] && chased[1] > chased[0]);
        }
        bad = was;                                           // its warning times are for the normal pace
        hole = true;                                         // never over an edge, whatever he does
        for (int run = 0; run < 16; ++run) {
            rr.rush = 1 + run % 3;
            rr.fierce = run % 2 == 0;
            rr.pace = 1.f;
            if (rr.rush == 3) br::Hunt(rr, 6.9f); else { const bool fi = rr.fierce; const int ru = rr.rush; rr = {}; rr.fierce = fi; rr.rush = ru; rr.sight = 13.f; }
            SimFoe f = make(run % 3 == 0 ? 5.5f : run % 3 == 1 ? -5.5f : 0.f, run % 2 ? 1.9f : 6.f);
            active = 0;
            br::V santa{ 0.f, 0.f, 0.f };
            for (int i = 0; i < 3000; ++i) {
                if (i % 70 == 0) santa = { rnd(-11.f, 11.f), 0.f, rnd(-5.5f, 5.5f) };
                step(f, rr, santa);
                CHECK(floorAt(f.pos.x, f.pos.z));
            }
        }
        hole = false;
        CHECK(br::RushRest(1) > br::RushRest(2) && br::RushRest(2) > br::RushRest(3));
        // Nightmare: its own creatures, the settings untouched; playing together: the original ones.
        namespace co = scit::core;
        co::ModConfig c;
        co::presets::Apply(c, 0);
        CHECK(!co::ResolveCreatures(c, false).fights && co::ResolveCreatures(c, false).rush == 0);
        const std::string before = co::SerializeConfigToml(c);
        c.game_mode = 5;
        for (int hit : { 0, 1, 2 }) {
            c.nightmare_hit = hit;
            const auto s = co::ResolveCreatures(c, false);
            CHECK(s.fights && s.fierce && s.nightmare && s.rush == 3 && s.reach == 3 && s.quick == 3 && s.attackers == 3 && s.knock == 1 && std::fabs(s.speed - 1.6f) < 1e-4f);
            CHECK(s.damage == (hit == 2 ? co::kEveryHeart : hit + 1));
            CHECK(scit::gameplay::modes::RecordMode(c) == (hit == 2 ? scit::gameplay::modes::kTrueNightmare : 5));
            const auto back = co::ParseConfigToml(co::SerializeConfigToml(c)).config;
            CHECK(back.game_mode == 5 && back.nightmare_hit == hit);
            const auto t = co::ResolveCreatures(c, true);
            CHECK(!t.fights && t.rush == 0 && t.knock == 0 && t.tough == 0 && t.speed == 1.f && t.damage == 1);
        }
        CHECK(!co::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);
        c.game_mode = 0;
        c.nightmare_hit = 0;
        CHECK(co::SerializeConfigToml(c) == before);
        c.creature_where = 1; c.creature_rush = 2;
        CHECK(co::ResolveCreatures(c, false).rush == 2 && co::presets::Changed(c));
        CHECK(co::ParseConfigToml(co::SerializeConfigToml(c)).config.creature_rush == 2);
    }
    {   // v40: the safe start
        using scit::gameplay::SafeStart;
        using scit::gameplay::SeesFront;
        const auto until = [&](float fall, float front, float walkAt, float most = 20.f) {   // s until it is over
            SafeStart s;
            s.Begin(0.f, 0.f);
            float t = 0.f;
            for (; s.On() && t < most; t += dt) s.Tick(dt, 0.f, walkAt >= 0.f && t > walkAt ? (t - walkAt) * 6.f : 0.f, t < fall && t > 0.05f, t < front);
            return t;
        };
        CHECK(std::fabs(until(0.f, 0.f, -1.f) - 1.6f) < 0.1f);      // nothing to wait for: 1.5 s
        CHECK(std::fabs(until(1.6f, 0.f, -1.f) - 3.1f) < 0.1f);     // dropped in from 18 m: from the landing on
        CHECK(std::fabs(until(1.6f, 3.f, -1.f) - 4.5f) < 0.1f);     // and the camera still shows his front
        CHECK(std::fabs(until(1.6f, 99.f, 2.f) - 3.65f) < 0.15f);   // he runs towards the camera: that counts as ready
        CHECK(std::fabs(until(99.f, 99.f, -1.f) - 8.f) < 0.1f);     // never longer
        SafeStart s;
        CHECK(!s.On());
        s.Begin(0.f, 0.f);
        s.End();                                                    // a swing
        CHECK(!s.On());
        CHECK(!SeesFront(0.f, -7.f, 0.f, 0.f, 0.f) && SeesFront(0.f, 7.f, 0.f, 0.f, 0.f) && !SeesFront(-7.f, 0.f, 0.f, 0.f, 90.f) && SeesFront(7.f, 0.f, 0.f, 0.f, 90.f));
        // Nobody notices him while it lasts, even next to him; then they do.
        br::Rules w;
        w.fierce = true; w.rush = 3; w.pace = br::PaceOf(3); w.wait = true;
        br::Hunt(w, 6.9f);
        SimFoe f = make(0.f, 1.9f);
        active = 0;
        for (int i = 0; i < 300; ++i) { step(f, w, { 2.5f, 0.f, 0.6f }); CHECK(!f.b.engaged); }
        w.wait = false;
        for (int i = 0; i < 300 && !f.b.engaged; ++i) step(f, w, { 2.5f, 0.f, 0.6f });
        CHECK(f.b.engaged);
    }
    {   // v40: Difficulty on the first page
        namespace co = scit::core;
        for (int style = 0; style < co::presets::Count(); ++style) for (int mode : { 0, 1, 2, 3, 4 }) {
            co::ModConfig c;
            co::presets::Apply(c, style);
            c.game_mode = mode;
            if (mode != 4) CHECK(co::presets::Difficulty(c) == 0);          // every style starts with the original paths there
            for (int d : { 1, 3, 2, 0, 1, 0 }) {
                co::presets::SetDifficulty(c, d);
                CHECK(co::presets::Difficulty(c) == d);
                CHECK(co::ResolveCreatures(c, false).fights == (d > 0));
                CHECK(co::presets::Difficulty(co::ParseConfigToml(co::SerializeConfigToml(c)).config) == d);
            }
            if (mode != 4) CHECK(co::presets::Detect(c) == (mode == 0 || style ? style : 0));   // calm again = the style again
            c.creature_speed = 1.75f;
            CHECK(co::presets::Difficulty(c) == -1);
        }
    }
    {   // v66: a line loses strength on its way; the crosshair's settings are kept; one shot from afar is known where he is
        namespace sm = scit::shooter::math;
        const sm::GunDef& pistol = sm::Def(sm::Gun::Pistol), &smg = sm::Def(sm::Gun::Smg), &ice = sm::Def(sm::Gun::Icicle), &shot = sm::Def(sm::Gun::Shotgun);
        CHECK(sm::AtRange(pistol, 5.f) == pistol.damage && sm::AtRange(pistol, 14.f) == pistol.damage);
        CHECK(sm::AtRange(pistol, 60.f) == pistol.damage * 11 / 20 && sm::AtRange(pistol, 37.f) < pistol.damage && sm::AtRange(pistol, 37.f) > pistol.damage / 2);
        CHECK(sm::AtRange(smg, 9.f) == smg.damage && sm::AtRange(smg, 24.f) == 8 && sm::AtRange(shot, 14.f) == 8);
        // v78: the icicle gains on its way (350 near, 450 from 30 m on): the far distance is its own; the candy cane
        // rifle is whole to 20 m and half at the end of its range.
        const sm::GunDef& rifle = sm::Def(sm::Gun::Rifle);
        CHECK(sm::AtRange(ice, 5.f) == ice.damage && sm::AtRange(ice, 30.f) == 450 && sm::AtRange(ice, 149.f) == 450 && sm::AtRange(ice, 19.f) > ice.damage && sm::AtRange(ice, 19.f) < 450);
        CHECK(sm::AtRange(rifle, 20.f) == rifle.damage && sm::AtRange(rifle, 70.f) == rifle.damage / 2 && sm::AtRange(rifle, 45.f) <= rifle.damage * 3 / 4);
        for (int g = 0; g < int(sm::Gun::Count); ++g) for (float d = 0.f; d < 160.f; d += 3.f) {
            const sm::GunDef& gd = sm::Def(sm::Gun(g));
            CHECK(sm::AtRange(gd, d) >= 1 && sm::AtRange(gd, d) <= (sm::Gun(g) == sm::Gun::Icicle ? 450 : gd.damage));
            if (d >= 3.f) CHECK(sm::Gun(g) == sm::Gun::Icicle ? sm::AtRange(gd, d) >= sm::AtRange(gd, d - 3.f) : sm::AtRange(gd, d) <= sm::AtRange(gd, d - 3.f));
        }
        scit::core::ModConfig c;
        c.blizzard_cross_style = 3; c.blizzard_cross_dynamic = false; c.blizzard_cross_size = 12.f; c.blizzard_cross_thick = 2.5f; c.blizzard_cross_gap = 0.f;
        c.blizzard_cross_outline = false; c.blizzard_cross_colour = 4; c.blizzard_cross_alpha = 60.f;
        CHECK(!c.blizzard_bullet_holes);
        c.blizzard_hit_effects = 3; c.blizzard_traces = 0; c.blizzard_bullet_holes = true;
        c.blizzard_creature_fx = 1; c.blizzard_marks = 2; c.blizzard_parry_star = 1;
        const scit::core::ModConfig r = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
        CHECK(r.blizzard_cross_style == 3 && !r.blizzard_cross_dynamic && r.blizzard_cross_size == 12.f && r.blizzard_cross_thick == 2.5f && r.blizzard_cross_gap == 0.f);
        CHECK(!r.blizzard_cross_outline && r.blizzard_cross_colour == 4 && r.blizzard_cross_alpha == 60.f);
        CHECK(r.blizzard_hit_effects == 3 && r.blizzard_traces == 0 && r.blizzard_bullet_holes);
        CHECK(r.blizzard_creature_fx == 1 && r.blizzard_marks == 2 && r.blizzard_parry_star == 1);
        {   // v103: a file from before has them as its Effects, which had a say over them till then
            namespace sc = scit::core;
            CHECK(sc::ParseConfigToml("[Gameplay]\nblizzard_effects = 2\n").config.blizzard_creature_fx == 2);
            CHECK(sc::ParseConfigToml("[Gameplay]\nblizzard_effects = 2\nblizzard_creature_fx = 0\n").config.blizzard_creature_fx == 0);
            CHECK(sc::ParseConfigToml("[Gameplay]\nblizzard_creature_fx = 9\n").config.blizzard_creature_fx == 2);
            CHECK(sc::ParseConfigToml("").config.blizzard_creature_fx == 0);
        }
        scit::core::ModConfig to;
        scit::core::CopyBlizzard(to, c);
        CHECK(to.blizzard_cross_style == 3 && to.blizzard_cross_colour == 4 && to.blizzard_cross_alpha == 60.f);
        CHECK(to.blizzard_hit_effects == 3 && to.blizzard_traces == 0 && to.blizzard_bullet_holes);
        CHECK(to.blizzard_creature_fx == 1 && to.blizzard_marks == 2 && to.blizzard_parry_star == 1);
    }
    {   // v67: a warp: it stays where it is for most of the warning, then is at the other place, staggered, with its way back
        namespace br = scit::gameplay::brain;
        br::Body b;
        br::Rules r;
        r.on = true;
        b.pos = { 0.f, 5.f, 0.f };
        b.engaged = true;
        b.st = br::St::Chase;
        b.nCrumbs = 1;
        b.crumbs[0] = b.pos;
        b.stuck = 6.f;
        int active = 0;
        const br::V santa{ 20.f, 0.f, 0.f }, to{ 15.f, 0.f, 0.f };
        br::Warp(b, to, 1.f);
        CHECK(b.flying && b.warp && b.warps == 1 && b.stuck == 0.f && b.nCrumbs == 3 && b.hops[2]);
        bool early = true, moved = false;
        float t = 0.f;
        for (int i = 0; i < 200 && b.flying; ++i) {
            const br::Out o = br::Tick(b, r, santa, 0.8f, 1.9f, b.pos, b.pos, 0.f, active, 0.01f);
            t += 0.01f;
            CHECK(o.place);
            if (t < 0.80f && (o.at.x != 0.f || o.at.y != 5.f)) early = false;
            if (t > 0.84f && t < 0.99f && o.at.x == 15.f && o.at.y == 0.f) moved = true;
        }
        CHECK(early && moved && !b.flying && !b.warp && t > 0.97f && t < 1.05f);
        CHECK(b.pos.x == 15.f && b.st == br::St::Stagger);
    }
    {   // v67: every sound of the mode is there, is heard, does not clip and ends in silence
        namespace sfx = scit::shooter::sfx;
        for (int i = 0; i < int(sfx::Id::Count); ++i) {
            const std::vector<int16_t> pcm = sfx::Make(sfx::Id(i));
            int peak = 0; double sum = 0;
            for (int16_t v : pcm) { peak = std::max(peak, std::abs(int(v))); sum += double(v) * v; }
            CHECK(pcm.size() > size_t(sfx::kRate / 25) && pcm.size() < size_t(sfx::kRate * 7 / 4));
            CHECK(peak > 1200 && peak <= 32000 && std::sqrt(sum / double(pcm.size())) > 100.0);
            // v68: as loud as the game's own sounds, measured the same way: none above their loudest tenth
            std::vector<float> x(pcm.size());
            for (size_t k = 0; k < pcm.size(); ++k) x[k] = float(pcm[k]) / 32768.f;
            const float loud = sfx::Loudest(x) * 32768.f;
            CHECK(loud > 600.f && loud < 5600.f);
            CHECK(std::abs(int(pcm.back())) < 200);
            if (i == 0) {   // v77 Extra creatures: none when off; more with "Many", the chapter, the difficulty and his progress
                namespace en2 = scit::shooter::enemy;
                CHECK(en2::ExtraAtOnce(0, 3) == 0 && en2::ExtraInAll(0, 5, 3) == 0 && en2::ExtraByNow(0, 5, 3, 1.f) == 0);
                CHECK(en2::ExtraAtOnce(1, 1) == 2 && en2::ExtraAtOnce(2, 1) == 3 && en2::ExtraAtOnce(2, 3) == 4);
                CHECK(en2::ExtraInAll(1, 1, 0) == 6 && en2::ExtraInAll(2, 5, 3) == 21 && en2::ExtraInAll(2, 1, 1) > en2::ExtraInAll(1, 1, 1));
                CHECK(en2::ExtraByNow(1, 1, 1, 0.f) == 1 && en2::ExtraByNow(1, 1, 1, 0.5f) == 5 && en2::ExtraByNow(1, 1, 1, 1.f) == en2::ExtraInAll(1, 1, 1));
                CHECK(en2::ExtraGap(2, 1) < en2::ExtraGap(1, 1) && en2::ExtraGap(1, 3) < en2::ExtraGap(1, 0));
                CHECK(en2::ExtraPick(1, 1.f, 1.f) == 0 && en2::ExtraPick(6, 0.f, 0.5f) == 0 && en2::ExtraPick(6, 1.f, 0.5f) == 5 && en2::ExtraPick(6, 0.5f, 0.f) < en2::ExtraPick(6, 0.5f, 1.f));
                CHECK(en2::kExtraNear >= 15.f);
            }
        }
        CHECK(sfx::GroupOf(sfx::Id::Parry) == sfx::Group::Hits && sfx::GroupOf(sfx::Id::Blast) == sfx::Group::Hits && sfx::GroupOf(sfx::Id::Ammo) == sfx::Group::Pickups);
    }
    if (scit::core::kDefinitive) {   // the Definitive edition's menu: Play and seven lists: looks, speed, camera, screen, sound, and the moves (off at first)
        std::vector<std::wstring> named;
        size_t pages = 0;
        for (const auto& m : scit::menu::Outline()) {
            ++pages;
            std::printf("  %ls: %d rows\n", m.page.c_str(), int(m.rows.size()));
            CHECK(m.scrolls || (m.page == L"Co-op" ? m.shown : int(m.rows.size())) <= 8);   // Co-op: friends, or the session, never both
            if (m.scrolls) CHECK(m.buttons == 0 && !m.headers.empty() && m.headers.front());
            else if (m.page == L"Play") CHECK(m.buttons == 0 && int(m.rows.size()) == scit::menu::kPlayRows);   // below the five heroes
            else if (m.page == L"Characters") CHECK(m.buttons == 0 && int(m.rows.size()) == scit::menu::kCastRows);   // below the heroes' cards
            else if (m.page == L"Co-op") CHECK(m.buttons == 0 && m.shown >= 1 && m.shown <= scit::menu::kPlayRows);   // the lobby: below the two players
            else if (m.group == L"Co-op") CHECK(m.buttons == 0);
            else {   // one of the places the menu has for its buttons
                bool fits = false;
                for (int b = 0; b < scit::menu::kButtonSets; ++b) fits |= int(m.rows.size()) - m.buttons == scit::menu::kButtonAfter[b] && m.buttons <= scit::menu::kButtonMost[b];
                CHECK(m.buttons > 0 && fits);
            }
            for (size_t i = 0; i < m.rows.size(); ++i) {
                if (m.headers[i] || m.rows[i].empty()) continue;   // (a friend's row has his name)
                if (m.rows[i] != scit::menu::TitleCase(m.rows[i])) std::fprintf(stderr, "Written another way: %ls\n", m.rows[i].c_str());
                CHECK(m.rows[i] == scit::menu::TitleCase(m.rows[i]));
                const std::wstring key = (m.page == L"Co-op" ? std::wstring(L"Lobby") : m.group) + L"/" + m.rows[i];   // the lobby repeats what is chosen before a game
                std::printf("    %ls\n", key.c_str());
                CHECK(std::find(named.begin(), named.end(), key) == named.end());
                named.push_back(key);
            }
        }
        CHECK(pages == 11);
        for (const wchar_t* k : { L"Play/Speed", L"Play/Camera", L"Play/Graphics", L"Play/Collectibles", L"General/Play As", L"General/Graphics", L"Characters/Suit Colour", L"Characters/Animations", L"Characters/Natural Footing",
                                  L"World/Scenery", L"World/Full Sky", L"World/Valley Mist", L"World/Snowy Valley", L"World/Santa's Levels", L"World/Rosso's Levels", L"Camera & Controls/Field of View", L"Display/Screen Mode",
                                  L"Camera & Controls/Camera", L"Camera & Controls/Smooth", L"Camera & Controls/Distance", L"Camera & Controls/Return",
                                  L"Sound/Music", L"Sound/Soundtrack", L"Moves/Movement", L"Moves/Dash (RB/Shift)", L"Moves/Dash Style", L"Moves/Attack (X/F)",
                                  L"Moves/Bounce on Creatures", L"Moves/Finder (LB/Tab)", L"Lobby/Play As", L"Lobby/Co-op Style", L"Lobby/Friends Can Join", L"Lobby/Stop Playing Together", L"Co-op/Co-op Style", L"Co-op/Levels" }) {
            if (std::find(named.begin(), named.end(), k) == named.end()) std::fprintf(stderr, "Missing menu entry: %ls\n", k);
            CHECK(std::find(named.begin(), named.end(), k) != named.end());
        }
        for (const auto& [from, to] : std::initializer_list<std::pair<const wchar_t*, const wchar_t*>>{
                 { L"back to main menu", L"Back to Main Menu" }, { L"144 fps", L"144 fps" }, { L"1280 x 720", L"1280 x 720" }, { L"Dash (RB/Shift)", L"Dash (RB/Shift)" }, { L"co-op style", L"Co-op Style" },
                 { L"Esc: back", L"Esc: Back" }, { L"the way up", L"The Way Up" }, { L"Play as", L"Play As" }, { L"3 per level", L"3 per Level" }, { L"", L"" }, { L"Rosso's levels", L"Rosso's Levels" } })
            CHECK(scit::menu::TitleCase(std::wstring(from)) == to);
        // Whatever an older settings file asks for: the games' own rules, with the looks and the speed kept.
        scit::core::ModConfig c;
        scit::core::presets::Apply(c, scit::core::presets::Count() - 1);
        c.santa_speed = 1.25f; c.hero = 2; c.rosso_look = 0; c.chapter_levels = 6; c.world_enabled = 2;
        scit::core::presets::Definitive(c);
        CHECK(c.game_mode == 0);
        {   // the moves: off in a new settings file, kept when chosen, each one keeps the score off the boards; ledges and extra moves never
            const auto valid = [](const scit::core::ModConfig& x) { return scit::core::EvaluateLeaderboardCompatibility(x).leaderboard_compatible; };
            scit::core::ModConfig fresh;
            scit::core::presets::Definitive(fresh);
            CHECK(!fresh.AnyMove() && !fresh.free_move && !fresh.key_strafe && !fresh.stomp_kills && !fresh.gift_finder && fresh.music_source == 0 && valid(fresh));
            CHECK(c.santa_ledge == 0 && !c.AnyExtraMove());
            CHECK(!fresh.practice_mode && !fresh.present_tracker);   // the level timer and what is left to find: off, and kept when switched on
            for (int i = 0; i < 2; ++i) {
                auto x = fresh;
                (i ? x.practice_mode : x.present_tracker) = true;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.practice_mode == (i == 1) && x.present_tracker == (i == 0) && x.gameplay_enabled && valid(x) == (i == 0));
            }
            for (int i = 0; i < 7; ++i) {
                auto x = fresh;
                (i == 0 ? x.free_move : i == 1 ? x.key_strafe : i == 2 ? x.stomp_kills : i == 3 ? x.gift_finder : i == 6 ? x.checkpoint_travel : x.ranks) = true;
                if (i == 3) x.gift_finder_mode = 1;
                if (i == 4) { x.santa_dash = 2; x.santa_dash_style = 1; }
                if (i == 5) x.santa_sack = 2;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.free_move == (i == 0) && x.key_strafe == (i == 1) && x.stomp_kills == (i == 2) && x.gift_finder == (i == 3) && x.gift_finder_mode == (i == 3 ? 1 : 0));
                CHECK(x.checkpoint_travel == (i == 6));
                CHECK(x.santa_dash == (i == 4 ? 2 : 0) && x.santa_dash_style == (i == 4 ? 1 : 0) && x.santa_sack == (i == 5 ? 2 : 0));
                CHECK(x.gameplay_enabled && !valid(x) && x.creature_fight == fresh.creature_fight && x.creature_tough == 0 && x.game_mode == 0);
            }
            {   // the camera: kept as set, through the file too, and no camera takes anything from the score; an older file's looking up and down is the free one
                auto x = fresh;
                CHECK(!fresh.camera_look && !fresh.camera_free && !fresh.camera_enabled && scit::core::presets::CameraDistance(fresh) == 1 && fresh.camera_smoothing == 0.f);
                x.camera_look = true; x.camera_follow = 0.5f; x.camera_smoothing = 0.33f; x.camera_distance = 1.4f; x.camera_height = 1.f;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.camera_free && !x.camera_look && !x.free_move && scit::core::presets::CameraDistance(x) == 2 && x.camera_follow == 0.5f && std::fabs(x.camera_smoothing - 0.33f) < 0.01f && std::fabs(x.camera_distance - 1.3f) < 0.01f && x.camera_enabled && valid(x));
            }
            {   // co-op: what was chosen stays, and alone it takes nothing from the score
                auto x = fresh;
                x.coop_open = !fresh.coop_open; x.coop_style = 1; x.coop_bubble = 2; x.coop_twins = false; x.coop_rank = false;
                const auto was = x;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.coop_open == was.coop_open && x.coop_style == 1 && x.coop_bubble == 2 && !x.coop_twins && !x.coop_rank && x.coop_bounce == fresh.coop_bounce && valid(x));
            }
            for (int m = -1; m <= 5; ++m) {   // whose sound effects, and what lies about: kept, and never out of range
                auto x = fresh;
                x.sound_source = m; x.collectibles = 4 - m;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.sound_source == std::clamp(m, 0, 3) && x.collectibles == std::clamp(4 - m, 0, 3));
            }
            {   // three kinds of each family, every number belongs to one of them
                namespace co = scit::gameplay::collectibles;
                for (int f = 0; f < co::kFamilies; ++f) for (int v = 0; v < 3; ++v) CHECK(co::FamilyOf(co::IdOf(f, v)) == f);
                for (uint32_t look : { 2048u, 4096u, 6144u }) CHECK(co::FamilyOf(343 + look) == co::kPresents && co::FamilyOf(731 + look) == co::kEggs && co::FamilyOf(16 + look) == -1);   // in another look of the level
                CHECK(co::FamilyOf(342) == -1 && co::FamilyOf(734) == -1 && co::FamilyOf(0) == -1);
            }
            for (int m = 0; m <= 12; ++m) {   // the soundtracks: the ones this edition has stay, the big mod's others are each game's own
                auto x = fresh;
                x.music_source = m;
                x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
                scit::core::presets::Definitive(x);
                CHECK(x.music_source == (m == 1 || m >= 5 ? std::min(m, 10) : 0));
            }
        }
        using WM = scit::core::WindowMode;
        for (int limit : { 0, 30, 60, 144 }) {   // never without a limit on the pictures a second; a chosen one stays
            scit::core::ModConfig x;
            x.fps_limit = limit;
            if (!limit) x.frame_pacing = scit::core::FramePacingMode::None;
            x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
            scit::core::presets::Definitive(x);
            CHECK(x.fps_limit == (limit ? limit : 144) && x.frame_pacing != scit::core::FramePacingMode::None);
        }
        for (int g = 0; g <= 2; ++g) {   // Graphics: Original, HD (nothing of the mod's), Remake: kept through the file, and from each to each
            namespace pr = scit::core::presets;
            scit::core::ModConfig x;
            x.suit_colour = 2; x.santa_sky = true; x.world_mist = 2;
            pr::SetGraphics(x, 2 - g);
            pr::SetGraphics(x, g);
            x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
            pr::Definitive(x);
            CHECK(pr::GraphicsNow(x) == g && x.hd_levels == (g > 0) && x.santa_look == g && x.plusSuit == (g == 2) && x.rosso_look == (g > 0 ? 1 : 0));
            CHECK((x.world_enabled != 0) == (g == 2) && (x.santa_anims != 0) == (g == 2) && x.feet_ground == (g == 2) && (g == 2 || x.suit_colour == 0));
            CHECK(x.santa_sky && x.world_mist == 2 && scit::core::EvaluateLeaderboardCompatibility(x).leaderboard_compatible);
        }
        for (bool hd : { false, true }) {   // Graphics: kept, and nothing of it changes how the games play
            scit::core::ModConfig x;
            x.hd_levels = hd;
            x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
            scit::core::presets::Definitive(x);
            CHECK(x.hd_levels == hd && scit::core::EvaluateLeaderboardCompatibility(x).leaderboard_compatible);
        }
        {   // a model moved up or down: only heights change in its search tree (a slip there ended the game while it started)
            namespace im = scit::importer;
            im::Model m;
            im::ModelPart p;
            p.texture = "plain";
            for (int i = 0; i < 700; ++i) {
                const float a = float(i) * 0.37f;
                for (int k = 0; k < 3; ++k) {
                    im::ModelVertex v;
                    v.p = { std::cos(a) + 0.1f * float(k == 1), float(i) * 0.01f + 0.1f * float(k == 2), std::sin(a) };
                    v.n = { 0, 1, 0 };
                    p.index.push_back(uint32_t(p.v.size()));
                    p.v.push_back(v);
                }
            }
            m.parts.push_back(p);
            im::WriteOptions w;
            w.colour = [](const std::string& t) { return t + "_c"; };
            w.shine = [](const std::string& t) { return t + "_s"; };
            const std::string was = im::WriteCrf(m, w);
            std::string now = was;
            im::Lift(now, 0.127f);
            CHECK(im::TreeOk(was) && im::TreeOk(now) && now.size() == was.size() && now != was);
            const auto u = [](const std::string& f, size_t at) { uint32_t v = 0; memcpy(&v, &f[at], 4); return v; };
            size_t o = 0;
            for (uint32_t i = 0; i < u(was, 16); ++i) if (u(was, u(was, 8) + i * 32) == 0x4D4A37B0u) o = u(was, u(was, 8) + i * 32 + 8);
            const uint32_t n = o ? u(was, o + 5) : 0;
            CHECK(n > 60);
            for (uint32_t i = 0; i < n; ++i) {
                const size_t at = o + 9 + i * im::kTreeNode;
                float a = 0, b = 0;
                memcpy(&a, &was[at + 40], 4); memcpy(&b, &now[at + 40], 4);
                CHECK(std::fabs(b - a - 0.127f) < 1e-4f && !was.compare(at, 40, now, at, 40) && !was.compare(at + 44, 28, now, at + 44, 28));
            }
            const uint32_t wrong = 0x4DF2F000;
            memcpy(&now[o + 9 + 28 * im::kTreeNode + 52], &wrong, 4);
            CHECK(!im::TreeOk(now));
            std::printf("  a model moved: %u nodes of its search tree right\n", n);
        }
        {   // the level files that are swapped for the other look
            int n = 0;
            std::wstring above, end;
            namespace lo = scit::gameplay::looks;
            CHECK(lo::LevelFile(L"C:\\G\\bin_win32\\levels\\201.dat", n, above, end) && n == 201 && above == L"C:\\G\\bin_win32\\" && end == L".dat");
            CHECK(lo::LevelFile(L"bin_win32/levels/003.LMD", n, above, end) && n == 3 && above == L"bin_win32/" && lo::LevelFile(L"levels/601.txt", n, above, end) && above.empty());
            for (const wchar_t* no : { L"levels/main_menu.dat", L"levels/20.dat", L"mylevels/201.dat", L"levels/201.bak", L"textures/201.dat", L"savegame0000.bin", L"" }) CHECK(!lo::LevelFile(no, n, above, end));
        }
        CHECK(c.window_mode == WM::Borderless);   // nothing chosen: borderless
        for (WM m : { WM::Borderless, WM::Windowed, WM::Exclusive }) {   // a choice stays, also through the file
            auto x = c;
            x.window_mode = m;
            x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
            scit::core::presets::Definitive(x);
            CHECK(x.window_mode == m);
        }
        CHECK(c.creature_where == 0 && c.creature_attacks == 0);
        CHECK(c.santa_speed == 1.25f);
        CHECK(c.hero == 2);
        CHECK(c.rosso_look == 0);
        CHECK(c.chapter_levels == 6);
        CHECK(c.world_enabled == 2);
        for (int day = 0; day < 4; ++day) {   // each game's time of day through the file and the edition's own rules
            auto x = c;
            x.santa_sky = (day & 1) != 0; x.rosso_sky = (day & 2) != 0;
            x = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(x)).config;
            scit::core::presets::Definitive(x);
            CHECK(x.santa_sky == ((day & 1) != 0) && x.rosso_sky == ((day & 2) != 0));
        }
        for (int i = 0; i < scit::menu::kCast; ++i) {   // Characters: the cards in the window, apart, above the settings' frame
            const auto b = scit::menu::CastBox(i);
            CHECK(b.x >= 84.f && b.x + b.w <= 940.f && b.y >= 132.f && b.y + b.h <= 136.f + 44.f * float(scit::menu::kCastRow) - 5.f);
            if (i) CHECK(b.x >= scit::menu::CastBox(i - 1).x + scit::menu::CastBox(i - 1).w + 7.f);
        }
        CHECK(scit::menu::kCastRow + scit::menu::kCastRows <= scit::menu::kNativeRows);
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
        CHECK(back.hero == 2 && back.rosso_look == 0 && back.chapter_levels == 6 && back.rosso_sky == c.rosso_sky && back.santa_look == c.santa_look);
        {   // every chapter and level of Rosso's has a name of its own, and the screens' places do not touch
            std::vector<std::wstring> all;
            for (int id = 71; id <= 76; ++id) {
                all.push_back(scit::gameplay::random_chapter::HardChapterName(id));
                for (int l = scit::random::FirstLevelOf(id); l <= 4; ++l) all.push_back(scit::gameplay::random_chapter::HardStageName(id, l));
            }
            CHECK(all.size() == 6 + 21);
            for (size_t i = 0; i < all.size(); ++i) {
                CHECK(!all[i].empty() && all[i].rfind(L"Level ", 0) != 0 && all[i].find(L"Rosso Rabbit") == std::wstring::npos);
                CHECK(std::find(all.begin(), all.begin() + std::ptrdiff_t(i), all[i]) == all.begin() + std::ptrdiff_t(i));
            }
            std::vector<scit::menu::UnitBox> two;
            for (int i = 0; i < scit::menu::kChapterRows; ++i) two.push_back(scit::menu::ChapterBox(i));
            for (int i = 0; i < scit::menu::kLevelCards; ++i) two.push_back(scit::menu::LevelBox(i));
            const auto apart = [](const scit::menu::UnitBox& a, const scit::menu::UnitBox& b) { return a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y; };
            for (size_t i = 0; i < two.size(); ++i) {
                CHECK(two[i].x >= 84.f && two[i].x + two[i].w <= 940.f && two[i].y >= 132.f && two[i].y + two[i].h <= 512.f);
                for (size_t j = 0; j < i; ++j) CHECK(apart(two[i], two[j]));
            }
            for (int i = 0; i < scit::menu::kCards; ++i) {
                const auto b = scit::menu::CardBox(i);
                CHECK(b.x >= 84.f && b.x + b.w <= 940.f && b.y >= 132.f && b.y + b.h <= 512.f);
                if (i) CHECK(apart(b, scit::menu::CardBox(i - 1)));
            }
        }
        {   // Play: the heroes, the settings below them, and Start clear of Back (400-624)
            namespace m = scit::menu;
            std::vector<m::UnitBox> all{ m::kStoryBox };
            for (int i = 0; i < m::kPicks; ++i) all.push_back(m::PickBox(i));
            for (int i = 0; i < m::kPlayRows; ++i) all.push_back(m::OptBox(i));
            CHECK(m::kPlayRow + m::kPlayRows <= m::kNativeRows && m::kCmdPick + 2 * m::kPicks <= m::kCmdGo && m::kOptValue > m::OptBox(0).x + 200.f);
            for (size_t i = 0; i < all.size(); ++i) {
                CHECK(all[i].x >= 84.f && all[i].x + all[i].w <= 940.f && all[i].y >= 132.f && all[i].y + all[i].h <= 512.f);
                for (size_t j = 0; j < i; ++j) CHECK(all[i].x + all[i].w + 7.f <= all[j].x || all[j].x + all[j].w + 7.f <= all[i].x || all[i].y + all[i].h + 7.f <= all[j].y || all[j].y + all[j].h + 7.f <= all[i].y);
            }
        }
        {   // every level of every game has a name and a story, each its own; the same place has the same name in both of Santa's games
            namespace st = scit::menu::stories;
            std::vector<std::wstring> names, told;
            const auto add = [&](const std::wstring& name, const std::wstring& story) {
                CHECK(!name.empty() && name.rfind(L"Level", 0) != 0 && story.size() > 40 && story.size() < 130 && (story.back() == L'.' || story.back() == L'!'));
                CHECK(std::find(names.begin(), names.end(), name) == names.end() && std::find(told.begin(), told.end(), story) == told.end());
                names.push_back(name); told.push_back(story);
            };
            for (const auto& t : st::kHd) add(t.name, t.story);
            add(st::kOld[0].name, st::kOld[0].story);
            add(st::kOld[5].name, st::kOld[5].story);
            for (int i = 0; i < 4; ++i) CHECK(st::kOld[1 + i].name == std::wstring(st::kHd[i].name) && st::kOld[6 + i].name == std::wstring(st::kHd[12 + i].name));
            for (int id = 71; id <= 76; ++id) for (int l = 1; l <= 4; ++l) {
                if (l < scit::random::FirstLevelOf(id)) CHECK(!st::kRosso[id - 71][l - 1][0]);
                else add(scit::gameplay::random_chapter::HardStageName(id, l), st::kRosso[id - 71][l - 1]);
            }
            CHECK(names.size() == 20 + 2 + 21);
        }
        {
            namespace m = scit::menu;
            CHECK(m::kGoBox.x > 624.f && m::kGoBox.x + m::kGoBox.w <= 940.f);
        }
        {   // the banners: every country by day and by night, round corners, the words' side darker, and no two levels of a chapter alike
            namespace b = scit::rendering::banners;
            std::vector<uint32_t> one, two, bare;
            for (int s = 0; s < b::kScenes; ++s) for (int day = 0; day < 2; ++day) {
                b::Paint(s, 1, day != 0, 400, 57, 12.f, one);
                b::Paint(s, 2, day != 0, 400, 57, 12.f, two);
                b::Paint(s, -1, day != 0, 400, 57, 0.f, bare);
                CHECK(one.size() == 400 * 57 && one != two);
                CHECK(one[0] >> 24 == 0 && one[200] >> 24 == 255 && bare[0] >> 24 == 255);
                double a = 0, c = 0;
                for (size_t y = 0; y < 57; ++y) for (size_t x = 20; x < 80; ++x) { a += double(one[y * 400 + x] >> 8 & 255); c += double(bare[y * 400 + x] >> 8 & 255); }
                CHECK(a < c * 0.75);
            }
        }
        CHECK(scit::random::FirstLevelOf(71) == 1 && scit::random::FirstLevelOf(75) == 3 && scit::random::FirstLevelOf(76) == 2);
    } else {   // v40: the menu: every setting once, at most 8 rows a page (v91: once in each section of a list that scrolls)
        std::vector<std::wstring> seen, named;
        size_t rows = 0;
        int scrolling = 0;
        for (const auto& m : scit::menu::Outline()) {
            CHECK(m.shown <= 8 || m.scrolls);   // v91: a page that scrolls has no limit
            scrolling += m.scrolls ? 1 : 0;
            if (m.scrolls) CHECK(m.buttons == 0 && m.shown > 8 && !m.headers.empty() && m.headers.front());   // a list starts with a header
            if (m.page == L"Mod Options") CHECK(m.buttons == 3 && int(m.rows.size()) - m.buttons == scit::menu::kButtonAfter[0] && m.shown == 6);   // v91: + Co-op
            else if (m.page == L"Play") CHECK(m.buttons == 3 && int(m.rows.size()) - m.buttons == scit::menu::kButtonAfter[1]);   // v74: what New Game opens
            else if (m.page == L"Play Blizzard") CHECK(m.buttons == 1 && int(m.rows.size()) - m.buttons == scit::menu::kButtonAfter[0]);   // v68: Start
            else CHECK(m.buttons == 0);
            if (m.page != L"Co-op" && !m.scrolls) CHECK(m.rows.size() <= 8);
            std::wstring section;
            for (size_t i = 0; i < m.rows.size(); ++i) {
                const std::wstring& row = m.rows[i];
                if (i < m.headers.size() && m.headers[i]) { section = row; continue; }
                if (row.empty() || m.group == L"Co-op" || m.group == L"Your style") continue;
                const std::wstring key = m.group + L"/" + section + L"/" + row;
                if(std::find(seen.begin(),seen.end(),key)!=seen.end())std::fprintf(stderr,"Duplicate: %ls\n",key.c_str());
                CHECK(std::find(seen.begin(), seen.end(), key) == seen.end());
                seen.push_back(key);
                named.push_back(m.group + L"/" + row);
                ++rows;
            }
        }
        for (const wchar_t* k : { L"Enemies & Assists/Mode", L"Game/Difficulty", L"Game/Style", L"Game/My styles", L"Game/Co-op", L"Santa/Suit finish", L"Enemies & Assists/Race your best run", L"Game/Levels",
                                  L"Game/Original options", L"Enemies & Assists/Balance", L"Enemies & Assists/Creatures return", L"Santa/Bunny hop", L"Santa/Dodge dash",
                                  L"Visuals & World/Effects", L"Visuals & World/Hit effects", L"Visuals & World/Creature effects", L"Visuals & World/Warning marks", L"Visuals & World/Parry star",
                                  L"Visuals & World/Shot trails", L"Visuals & World/Bullet holes", L"Visuals & World/Walls & items", L"Visuals & World/World look",
                                  L"Visuals & World/Mist below", L"Visuals & World/Floating props", L"Visuals & World/Far props", L"Visuals & World/Dark corners",
                                  L"Weapons/Weapon style", L"Weapons/Animation", L"Weapons/Preview weapon", L"HUD & Display/Colour", L"Santa/Animations", L"Santa/Dash style", L"Enemies & Assists/Bounce kills",
                                  L"Enemies & Assists/Where", L"Enemies & Assists/Rush", L"Enemies & Assists/Toughness", L"Enemies & Assists/Own attacks", L"Enemies & Assists/Pit rescue",
                                  L"Camera & Controls/Vibration", L"Camera & Controls/Field of view", L"Camera & Controls/All keys",
                                  L"HUD & Display/Window", L"HUD & Display/Ranks", L"HUD & Display/HUD size", L"HUD & Display/Hit markers", L"HUD & Display/Startup menu",
                                  L"HUD & Display/Chapter colours", L"HUD & Display/Lock-on cues", L"Audio/Soundtrack", L"Play/Style", L"Play/Levels", L"Play/Difficulty", L"Play/Start",
                                  L"Play/Customise", L"Play/View", L"Game/My styles", L"Camera & Controls/View" })
        {
            if(std::find(named.begin(),named.end(),k)==named.end())std::fprintf(stderr,"Missing menu entry: %ls\n",k);
            CHECK(std::find(named.begin(), named.end(), k) != named.end());
        }
        for (const wchar_t* k : { L"Audio/All of it", L"Weapons/Things in the level", L"Enemies & Assists/Startup menu", L"Enemies & Assists/Field of view", L"Santa/Finish",
                                  L"Camera & Controls/Finder points to", L"Enemies & Assists/Gift finder (LB/Tab)" })   // v91: duplicates left out; v95: one Present finder
            CHECK(std::find(named.begin(), named.end(), k) == named.end());
        CHECK(std::find(named.begin(), named.end(), std::wstring(L"Enemies & Assists/Present finder")) != named.end());
        std::printf("  menu: %d settings, %d lists that scroll\n", int(rows), scrolling);
        CHECK(scrolling == 7);   // v91: every category of Settings but Game (Santa ... Audio)
    }
    {   // v41: "Choose your levels": each choice brings its own five chapters
        auto& c = scit::core::PluginMain::Instance().GetConfig();
        const auto saved = c;
        if (scit::core::kDefinitive) {   // Santa's own, the ten of 2002, and Rosso's five with the Easter levels as a sixth
            for (int set : { 0, 6, 7 }) {
                scit::menu::UseLevels(set);
                CHECK(c.chapter_levels == set && scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.chapter_levels == set);
                for (int ch = 1; ch <= 6; ++ch) {
                    const int id = scit::gameplay::random_chapter::HardId(ch);
                    CHECK(id == (set == 6 ? 70 + ch : 0));
                    CHECK(!id || scit::random::HardExists(id));
                }
            }
        }
        const int first[] = { 0, scit::random::kAdvent, scit::random::kHome, scit::random::kRosso }, chapters[] = { 5, 7, 5, 6 };
        CHECK(scit::menu::LevelSet(scit::core::kDefinitive ? 6 : 3) == 6);
        for (int row = 0; row < (scit::core::kDefinitive ? 0 : 4); ++row) {
            scit::menu::UseLevels(scit::menu::LevelSet(row));
            CHECK((c.chapter_levels == 0) == (row == 0));
            CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.chapter_levels == c.chapter_levels);   // remembered
            if (row) for (int ch = 1; ch <= chapters[row]; ++ch) {
                CHECK(scit::gameplay::random_chapter::HardId(ch) == first[row] + ch);
                CHECK(scit::random::HardExists(first[row] + ch));
            }
        }
        c = saved;
    }
    {   // v37: knockback, reactions, damage, difficulty, ranks
        namespace av = scit::gameplay::adv;
        namespace ps = scit::core::presets;
        CHECK(!av::KnockOf(0, true).edges && std::fabs(av::KnockOf(0, true).Reach() - 1.54f) < 0.01f);   // as before
        CHECK(av::KnockOf(1, false).edges && av::KnockOf(1, false).Reach() > 2.f && av::KnockOf(2, false).Reach() > 4.f && av::KnockOf(2, true).Reach() < 5.5f);
        av::Hearts h;
        h.now = h.max = 3;
        CHECK(h.Hurt(2) && h.now == 1 && !h.Hurt(2) && h.now == 0);
        h.now = 2;
        CHECK(!h.Hurt(2) && h.now == 0);
        // Quicker: more strikes in the same time, each still after a warning, and it still goes home.
        int strikes[3] = {};
        for (int q = 0; q < 3; ++q) for (bool fierce : { false, true }) {
            SimFoe f = make(0.f, 1.9f);
            active = 0;
            br::Rules r;
            r.fierce = fierce;
            r.pace = br::PaceOf(q);
            const bool was = bad;
            for (int i = 0; i < 1800; ++i) { step(f, r, { 5.f, 0.f, 1.f }); }
            bad = was;                                       // its times are for pace 1
            strikes[q] += f.lunges + f.charges;
            CHECK(f.warns + f.charges >= f.lunges && f.b.engaged && active <= 1);
            for (int i = 0; i < 1800; ++i) step(f, r, { 40.f, 0.f, 0.f });
            CHECK(onPath(f) && active == 0);
        }
        CHECK(strikes[0] < strikes[1] && strikes[1] < strikes[2]);
        for (int i = 0; i < ps::Count(); ++i) {
            scit::core::ModConfig a;
            ps::Apply(a, i);
            CHECK(ps::CreatureLevel(a) == 0 && ps::Detect(a) == i && a.ranks == (i > ps::kClassicPlus));
            for (int l : { 1, 2 }) {
                ps::SetCreatureLevel(a, l);
                CHECK(ps::CreatureLevel(a) == l && ps::Changed(a));
                const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(a)).config;
                CHECK(ps::CreatureLevel(back) == l && back.creature_knock == l && back.creature_quick == l && back.creature_rush == l && back.creature_damage == (l == 2 ? 2 : 1));
            }
            ps::SetCreatureLevel(a, 0);
            CHECK(ps::CreatureLevel(a) == 0);
            // A file from before the switch: still the same preset.
            ps::Apply(a, i);
            std::string old = scit::core::SerializeConfigToml(a);
            const size_t at = old.find("ranks = ");
            CHECK(at != std::string::npos);
            old.erase(at, old.find('\n', at) + 1 - at);
            CHECK(ps::Detect(scit::core::ParseConfigToml(old).config) == i);
            a.ranks = !a.ranks;
            CHECK(ps::Changed(a) && scit::core::ParseConfigToml(scit::core::SerializeConfigToml(a)).config.ranks == a.ranks);
        }
        scit::core::ModConfig g;
        ps::Apply(g, 0);
        g.gameplay_enabled = false;
        g.creature_knock = 1;
        CHECK(!scit::core::EvaluateLeaderboardCompatibility(g).leaderboard_compatible);
    }
    // Settings: saved, reset by every preset, counted by the guard.
    scit::core::ModConfig c;
    CHECK(c.creature_fight == 1 && c.creature_where == 0 && c.creature_speed == 1.f && c.creature_sight == 1 && c.creature_attackers == 1 && c.creature_tough == 0);
    c.creature_fight = 2; c.creature_where = 1; c.creature_speed = 1.75f; c.creature_sight = 2; c.creature_attackers = 0; c.creature_tough = 2;
    c = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
    CHECK(c.creature_fight == 2 && c.creature_where == 1 && std::fabs(c.creature_speed - 1.75f) < 0.001f && c.creature_sight == 2 && c.creature_attackers == 0 && c.creature_tough == 2);
    scit::core::presets::Apply(c, 0);
    CHECK(c.creature_fight == 1 && c.creature_where == 0 && c.creature_speed == 1.f && c.creature_sight == 1 && c.creature_attackers == 1 && c.creature_tough == 0);
    CHECK(scit::core::presets::Detect(c) == 0);
    for (int k = 0; k < 3; ++k) {
        scit::core::ModConfig g;
        scit::core::presets::Apply(g, 0);
        g.gameplay_enabled = false;
        CHECK(scit::core::EvaluateLeaderboardCompatibility(g).leaderboard_compatible);
        if (k == 0) g.creature_where = 1; else if (k == 1) g.creature_speed = 1.25f; else g.creature_tough = 1;
        CHECK(!scit::core::EvaluateLeaderboardCompatibility(g).leaderboard_compatible && scit::core::presets::Detect(g) != 0);
    }
    return 0;
}

// v8: game modes (ranks, route targets, records order, config, presets).
int TestModesV8() {
    namespace mm = scit::gameplay::modemath;
    CHECK(mm::RankFromShare(1.f) == mm::kS && mm::RankFromShare(0.95f) == mm::kA && mm::RankFromShare(0.8f) == mm::kB &&
          mm::RankFromShare(0.5f) == mm::kC && mm::RankFromShare(0.2f) == mm::kD);
    CHECK(mm::MixedRank(4,10,0,0)==mm::kD && mm::MixedRank(0,0,5,10)==mm::kC);
    CHECK(mm::MixedRank(9,10,10,10)==mm::kA && mm::MixedRank(10,10,10,10)==mm::kS);
    CHECK(mm::RankFromBoth(1.f, 1.f) == mm::kS && mm::RankFromBoth(1.f, 0.99f) == mm::kA && mm::RankFromBoth(0.5f, 0.5f) == mm::kC);
    CHECK(mm::RankFromTime(60, 60) == mm::kS && mm::RankFromTime(70, 60) == mm::kA && mm::RankFromTime(85, 60) == mm::kB &&
          mm::RankFromTime(110, 60) == mm::kC && mm::RankFromTime(200, 60) == mm::kD && mm::RankFromTime(10, 0) == mm::kD);
    // Route: start -> nearest checkpoint chain -> nearest exit.
    const float r = mm::RouteLength({ 0, 0, 0 }, { { 20, 0, 0 }, { 10, 0, 0 } }, { { 20, 0, 30 }, { 50, 0, 0 } });
    CHECK(std::fabs(r - 50.f) < 0.01f);   // 10 + 10 + 30
    CHECK(std::fabs(mm::RouteLength({ 0, 0, 0 }, {}, {}) ) < 0.001f);
    CHECK(std::fabs(mm::TargetTime(0.f, 1.f) - mm::kTargetBase) < 1e-6 && mm::TargetTime(100.f, 2.f) > 2 * mm::TargetTime(100.f, 1.f) - 1e-6);
    CHECK(mm::FormatTime(101.64) == "1:41.6" && mm::FormatTime(5.0) == "0:05.0" && mm::FormatTime(-3) == "0:00.0");
    CHECK(mm::Better(0, 99, 1, 10) && !mm::Better(2, 5, 1, 99) && mm::Better(1, 50, 1, 60) && mm::Better(4, 1e9, -1, 0));
    CHECK(std::string(mm::RankLetter(0)) == "S" && std::string(mm::RankLetter(9)) == "-");

    scit::core::ModConfig c;
    CHECK(c.game_mode == 0 && !c.santa_sack);
    CHECK(scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);
    c.game_mode = 1;
    CHECK(!scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);   // Slayer brings mod moves
    c.game_mode = 3;
    CHECK(scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible);    // a timer alone changes nothing
    c.santa_sack = 1; c.ta_target_factor = 1.3f;
    const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
    CHECK(back.game_mode == 3 && back.santa_sack == 1 && std::fabs(back.ta_target_factor - 1.3f) < 0.001f);
    CHECK(scit::core::ParseConfigToml("[Gameplay]\ngame_mode = 9\nta_target_factor = 7\n").config.game_mode == 5);
    CHECK(scit::core::ParseConfigToml("[Gameplay]\nta_target_factor = 7\n").config.ta_target_factor == 2.0f);
    // Classic resets the mode to Present Hunt; other styles keep it; Adventurer brings the sack.
    namespace ps = scit::core::presets;
    scit::core::ModConfig m;
    m.game_mode = 2;
    ps::Apply(m, 1);
    CHECK(m.game_mode == 2 && ps::Detect(m) == 1);
    ps::Apply(m, 0);
    CHECK(m.game_mode == 0 && ps::Detect(m) == 0);
    for (int i = 0; i < ps::Count(); ++i) {
        ps::Apply(m, i);
        CHECK(m.santa_sack == (i == ps::kAdventure ? 2 : 0));
    }
    return 0;
}

// v9 Random chapter: tile masks, the page codec, the occlusion baker on a made-up scene, the mesh reader
// and the level codec on the game's own files (skipped without the game's paks).
// v27: the level plans of some chapters, apart from TestRandomV9 because building them takes the longest by far.
static int TestPlans(std::initializer_list<int> chapters) {
    namespace sr = scit::random;
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);
    sr::GameData g;
    std::string err;
    if (!g.Open(dir, err)) { std::printf("  (plans: game paks not found, skipped)\n"); return 0; }
    for (int ch : chapters) {   // every plan there is: no design problem left, the game's present counts
        const std::string plan = sr::BlueprintOf(ch);
        CHECK(!plan.empty());
        levelgen::Chapter built;
        std::vector<sr::BlueprintReport> reports;
        std::string e;
        CHECK(sr::BuildBlueprints([&g](const std::string& p, std::string& o) { return g.Read(p, o); }, plan, built, reports, e));
        CHECK(int(reports.size()) == 5 - sr::FirstLevelOf(ch));
        for (auto& r : reports) {
            for (auto& why : r.problems) std::printf("  plan %d: %s\n", r.number, why.c_str());
            CHECK(r.problems.empty() && r.presents[0] == 60 && r.presents[1] == 30 && r.presents[2] == 10 && r.length > (sr::IsChristmasDay(ch) ? 150.f : 180.f));
            CHECK(!sr::IsAdvent(ch) || (sr::IsChristmasDay(ch) ? r.creatures == 0 && r.saves >= 3 : r.creatures >= 5 && r.saves >= 5));
            {   // The first-person mode's own version: more creatures where there are few, never on Christmas Day; the walkers first, each on a path of its own.
                bool stands = false;
                int paths = 0, snowmen = 0;
                for (const auto& [q, p] : r.crowd) {
                    CHECK(q.index == -1 && (q.path >= 0 ? !stands && p.points.size() == 2 && (!paths || q.path > paths) : p.points.empty() && ++snowmen <= 3));
                    if (q.path >= 0) paths = q.path; else stands = true;
                }
                CHECK(int(r.crowd.size()) <= 8 && (!sr::IsChristmasDay(ch) || r.crowd.empty()));
            }
            CHECK(!sr::IsHome(ch) || (r.nearby >= 50 && r.length > 470.f && r.saves >= 8 && r.creatures >= 12));   // as long as the original levels (their median is 472 m)
        }
    }
    return 0;
}
// The Long Way Home, a chapter each
int TestHome1() { return TestPlans({ 31 }); }
int TestHome2() { return TestPlans({ 32 }); }
int TestHome3() { return TestPlans({ 33 }); }
int TestHome4() { return TestPlans({ 34 }); }
int TestHome5() { return TestPlans({ 35 }); }
// The Advent calendar: its levels (no design problem: the exit, every checkpoint and all presents with the original moves), its doors,
// and the pieces of our own they are made of.
int TestAdvent1() { return TestPlans({ 61 }); }
int TestAdvent2() { return TestPlans({ 62 }); }
int TestAdvent3() { return TestPlans({ 63 }); }
int TestAdvent4() { return TestPlans({ 64 }); }
int TestAdvent5() { return TestPlans({ 65 }); }
int TestAdvent6() { return TestPlans({ 66, 67 }); }
int TestAdvent() {
    namespace sr = scit::random;
    namespace own = scit::random::own;
    CHECK(!sr::HardExists(60) && !sr::HardExists(68) && !sr::IsAdvent(68) && !sr::IsAdvent(71) && sr::IsNewHard(61) && sr::IsChristmasDay(67) && sr::KeepsNight(67) && sr::KeepsNight(33) && !sr::KeepsNight(66) && !sr::KeepsNight(1));
    CHECK(sr::FirstLevelOf(61) == 1 && sr::FirstLevelOf(66) == 1 && sr::FirstLevelOf(67) == 4 && sr::HardChapterTitle(61) == "Village Eve" && sr::HardChapterTitle(67) == "Christmas Day" && sr::HardLevelNames(67) == "-, -, -, Christmas Day");
    std::set<std::string> doors;
    for (int id = 61; id <= 67; ++id) {
        CHECK(sr::HardExists(id) && sr::IsAdvent(id));
        std::istringstream names(sr::HardLevelNames(id));
        int l = 0;
        for (std::string n; std::getline(names >> std::ws, n, ',');) { ++l; if (l >= sr::FirstLevelOf(id)) CHECK(n.size() > 5 && n.size() < 22 && doors.insert(n).second); }
        CHECK(l == 4);
    }
    CHECK(doors.size() == 25 && doors.count("Candy Cane Thicket") && doors.count("The Great Fir"));
    {   // Continue and the chapter list keep the set
        scit::core::ModConfig c;
        c.last_set = 8; c.last_chapter = 0; c.last_level = 2; c.chapter_levels = 8;
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
        CHECK(back.chapter_levels == 8 && (scit::core::kDefinitive || (back.last_set == 8 && back.last_chapter == 0 && back.last_level == 2)));
    }
    CHECK(sr::AdventDoor(61, 1) == 1 && sr::AdventDoor(62, 2) == 6 && sr::AdventDoor(66, 4) == 24 && sr::AdventDoor(67, 4) == 25);
    for (const wchar_t* story : scit::menu::stories::kAdvent) CHECK(std::wcslen(story) > 40 && std::wcslen(story) < 130);
    for (const wchar_t* story : scit::menu::stories::kHome) CHECK(std::wcslen(story) > 40 && std::wcslen(story) < 130);
    for (const wchar_t* story : scit::menu::stories::kHomeChapters) CHECK(std::wcslen(story) > 40 && std::wcslen(story) < 130);
    for (int old : { 1, 3, 5 }) {   // a set that is no more: the calendar
        scit::core::ModConfig c;
        c.chapter_levels = old;
        CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.chapter_levels == (scit::core::kDefinitive ? old : 8));
    }
    {   // the Remixes: The Long Way Home
        scit::core::ModConfig c;
        c.chapter_levels = 2;
        CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.chapter_levels == (scit::core::kDefinitive ? 2 : 4));
    }
    // The lists: our block goes in once, comes out whole, and everybody else's lines stay as they are.
    for (const std::string& list : { std::string("Element (1, \"A\", Decoration)\n{\n}\n"), std::string("Element (1, \"A\", Decoration)\r\n{\r\n}\r\n// Rosso Rabbit in Trouble\r\nElement (500, \"RR_A\", Decoration)\r\n{\r\n}\r\n"), std::string("one line") }) {
        const std::string with = own::With(list, own::kElements);
        CHECK(with.size() > list.size() && with.find(list.substr(0, list.find_last_not_of("\r\n") + 1)) == 0 && own::With(with, own::kElements) == with);
        const std::string back = own::Without(with);
        CHECK(back.substr(0, back.find_last_not_of("\r\n") + 1) == list.substr(0, list.find_last_not_of("\r\n") + 1) && own::Without(list) == list);
    }
    // Numbers of our own (430-498 and 2000-2099), nobody else's; every model there, readable, with every file a list names.
    const auto files = scit::importer::OwnPieceFiles();
    const auto pieces = levelwalk::LoadElements(own::kElements, own::kPhysics);
    int count = 0;
    for (size_t at = 0; (at = std::string(own::kElements).find("Element (", at)) != std::string::npos; at += 9) {
        const int id = std::atoi(own::kElements + at + 9);
        CHECK(((id >= 430 && id <= 498) || (id >= 2000 && id < 2100)) && !pieces.Get(uint32_t(id)).name.empty());
        ++count;
    }
    CHECK(count == 105);
    const std::string text = own::kElements;
    for (size_t at = 0; (at = text.find("Resource \"", at)) != std::string::npos;) {
        at += 10;
        const std::string name = text.substr(at, text.find('"', at) - at);
        static const std::set<std::string> game = { "deco_fir_tree.crf", "wintertroll_01.crf", "yeti_01.crf", "snowman_01.crf", "penguin_01.crf", "hedgehog_01.crf", "raven_01.crf" };
        CHECK(game.count(name) || files.count("assets/" + name));   // (the big tree's firs and the creatures are the game's)
    }
    for (const auto& [name, data] : files) CHECK(data.size() > 1000 && (name.rfind("assets/sc_", 0) == 0 || name.rfind("textures/sc_", 0) == 0));
    {   // Into a game folder and out again: only the game's own archive is left; with Rosso's lines in the lists those stay.
        namespace fs = std::filesystem;
        wchar_t exe[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const fs::path game = fs::path(exe).parent_path().parent_path().parent_path().parent_path(), dir = fs::path(exe).parent_path() / L"own-pieces-test", bin = dir / L"bin_win32";
        std::error_code ec;
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
        if (fs::exists(game / L"data_win32.pak") && (CreateHardLinkW((dir / L"data_win32.pak").c_str(), (game / L"data_win32.pak").c_str(), nullptr) || fs::copy_file(game / L"data_win32.pak", dir / L"data_win32.pak", ec))) {
            const auto slurp = [](const fs::path& p) { std::ifstream in(p, std::ios::binary); std::stringstream s; s << in.rdbuf(); return s.str(); };
            std::string note;
            CHECK(scit::importer::EnsureOwnPieces(dir.wstring(), note) && note.find("models made") != std::string::npos);
            const std::string et = slurp(bin / L"settings" / L"elements.txt"), pt = slurp(bin / L"settings" / L"physics.txt");
            const auto elements = levelwalk::LoadElements(et, pt);
            CHECK(elements.Get(445).name == "Rising_Trunk" && elements.Get(445).Moves() && elements.Get(445).Standable() && !elements.Get(1).name.empty());
            for (const auto& f : files) CHECK(fs::exists(bin / f.first));
            CHECK(scit::importer::EnsureOwnPieces(dir.wstring(), note = "") && note == "up to date");
            std::ofstream(bin / L"settings" / L"elements.txt", std::ios::binary) << own::Without(et) << "\n\n// Rosso Rabbit in Trouble\nElement (500, \"RR_A\", Decoration)\n{\n}\n";   // his importer ran in between
            CHECK(scit::importer::EnsureOwnPieces(dir.wstring(), note = "") && slurp(bin / L"settings" / L"elements.txt").find("RR_A") != std::string::npos && slurp(bin / L"settings" / L"elements.txt").find("Rising_Trunk") != std::string::npos);
            fs::remove(bin / L"assets" / L"sc_trunk.crf");   // one is missing: made again
            CHECK(scit::importer::EnsureOwnPieces(dir.wstring(), note = "") && fs::exists(bin / L"assets" / L"sc_trunk.crf"));
            scit::importer::RemoveOwnPieces(dir.wstring());
            CHECK(slurp(bin / L"settings" / L"elements.txt").find("RR_A") != std::string::npos && slurp(bin / L"settings" / L"elements.txt").find("Rising_Trunk") == std::string::npos && !fs::exists(bin / L"settings" / L"physics.txt"));
            for (const auto& f : files) CHECK(!fs::exists(bin / f.first));
            fs::remove(bin / L"settings" / L"elements.txt");
            CHECK(scit::importer::EnsureOwnPieces(dir.wstring(), note = ""));
            scit::importer::RemoveOwnPieces(dir.wstring());
            int left = 0;
            for (const auto& f : fs::recursive_directory_iterator(dir)) left += f.is_regular_file();
            CHECK(left == 1);   // the archive
        }
        fs::remove_all(dir, ec);
    }
    {   // Door 25: the lights wait until he is near, all are on after a few seconds, and the rockets keep coming.
        namespace pl = scit::rendering::backdrop::plan;
        CHECK(pl::LitAt(-1.0, 0.f) == 0.f && pl::LitAt(0.0, 20.f) == 0.f && pl::LitAt(0.4, 0.f) == 1.f && pl::LitAt(pl::kPartyLights + 0.36, 40.f) == 1.f && pl::LitAt(1.2, 5.f) > pl::LitAt(1.2, 20.f));
        CHECK(pl::RocketsUntil(0.5) == 0 && pl::RocketsUntil(10.0) >= 10 && pl::RocketsUntil(60.0) > pl::RocketsUntil(30.0));
        std::vector<pl::Glow> sky;
        pl::Fireworks(1.0, {}, sky);
        CHECK(sky.empty());
        for (double t = 2.0; t < 40.0; t += 0.05) {
            sky.clear();
            pl::Fireworks(t, { 100.f, 20.f, -50.f }, sky);
            CHECK(sky.size() < 1700);
            for (const auto& g : sky) CHECK(g.y > 21.f && g.y < 80.f && std::fabs(g.x - 100.f) < 40.f && g.z > -50.f - 8.f && g.size > 0.f && g.colour >> 24);
        }
        for (uint32_t id : { 470u, 471u, 497u, 2000u, 2008u }) CHECK(own::IsThing(id));
        CHECK(own::IsGuest(2003) && !own::IsGuest(470) && !own::IsThing(472) && scit::gameplay::brain::KindOf(472) == 367);
    }
    return 0;
}

int TestRandomV9() {
    // Tile sides: one quarter turn takes +z to +x, so local +x faces world -z.
    CHECK(tiles::ToWorld(0x1, 1) == 0x8 && tiles::ToWorld(0x2, 1) == 0x1 && tiles::ToWorld(0x5, 2) == 0x5);
    for (int m = 0; m < 16; ++m)
        for (int k = 0; k < 4; ++k) CHECK(tiles::ToLocal(tiles::ToWorld(uint8_t(m), k), k) == m);
    namespace bk = scit::random::bake;
    using scit::random::V3;
    // Page codec: a green gradient survives DXT1 within a few steps.
    bk::Page p;
    p.w = 64; p.h = 32;
    for (int y = 0; y < p.h; ++y)
        for (int x = 0; x < p.w; ++x) p.g.push_back(uint8_t(x * 4 + (y & 3)));
    bk::Page q;
    CHECK(bk::DecodePage(bk::EncodePage(p), q) && q.w == 64 && q.h == 32);
    int worst = 0;
    for (size_t i = 0; i < p.g.size(); ++i) worst = std::max(worst, std::abs(int(p.g[i]) - int(q.g[i])));
    CHECK(worst <= 8);
    // Caster rule (measured with scit_level_tool bakegate): moving pieces and creatures don't occlude,
    // static scenery does, a creature-class piece marked SetStatic does.
    bk::LightFlags f;
    CHECK(bk::Casts("Rectform", &f) && !bk::Casts("SelfRotating", &f) && !bk::Casts("Mover", &f) && !bk::Casts("Enemy", &f));
    f.setStatic = true;
    CHECK(bk::Casts("Enemy", &f));
    f.castsAo = false;
    CHECK(!bk::Casts("Rectform", &f));
    CHECK(scit::random::MeshPartForLightmapPart("house04.crf", 0) == 1 && scit::random::MeshPartForLightmapPart("snow_full_a.crf", 1) == 1);
    // Occlusion: a 2 m slab 0.3 m over a 40 m ground darkens the ground under it, not 10 m away.
    scit::random::Mesh ground, slab;
    {
        scit::random::MeshPart g;
        g.pos = { { -20, 0, -20 }, { 20, 0, -20 }, { 20, 0, 20 }, { -20, 0, 20 } };
        g.index = { 0, 2, 1, 0, 3, 2 };
        ground.parts.push_back(g);
        scit::random::MeshPart s;
        for (int c = 0; c < 8; ++c) s.pos.push_back({ c & 1 ? 1.f : -1.f, c & 2 ? 1.3f : 0.3f, c & 4 ? 1.f : -1.f });
        s.index = { 0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3 };
        slab.parts.push_back(s);
    }
    bk::Scene scene;
    bk::Placement at;
    scene.Add(ground, at);
    scene.Add(slab, at);
    scene.Build();
    const float under = scene.Ao({ 0, 0, 0 }, { 0, 1, 0 }, 12.f, 64, 7, false);
    const float away = scene.Ao({ 10, 0, 0 }, { 0, 1, 0 }, 12.f, 64, 7, false);
    CHECK(under < 0.4f && away > 0.95f);
    CHECK(std::fabs(scene.AoTurned({ 0, 0, 0 }, { 0, 1, 0 }, 1, 12.f, 64, 7) - under) < 0.15f);

    // The game's own files.
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);
    scit::random::GameData g;
    std::string err;
    if (!g.Open(dir, err)) { std::printf("  (random: game paks not found, skipped)\n"); return 0; }
    std::string crf, dat, raw;
    scit::random::Mesh m;
    CHECK(g.Read("assets/snow_full_a.crf", crf) && scit::random::ParseMesh(crf, m, err) && !m.parts.empty());
    bool uvOk = !m.parts[0].lu.empty();
    for (const auto& part : m.parts)
        for (size_t i = 0; i < part.lu.size(); ++i) uvOk &= part.lu[i] >= -0.001f && part.lu[i] <= 1.001f && part.lv[i] >= -0.001f && part.lv[i] <= 1.001f;
    CHECK(uvOk);
    level::Level lv;
    // Written back and read again, a level's body is byte-identical (the packing itself may differ).
    std::string raw2;
    level::Level again;
    CHECK(g.Read("levels/101.dat", dat) && level::Unpack(dat, raw, &lv, err) && level::Unpack(level::Pack(lv), raw2, &again, err) &&
          raw2 == raw && again.records.size() == lv.records.size());
    scit::core::ModConfig c;
    c.random_replay = true;
    CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.random_replay);
    {
        namespace sr = scit::random;
        for (int id : { 0, 1, 2, 3, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16, 21, 22, 23, 24, 25, 26, 51, 52, 53, 54, 55, 56 }) CHECK(!sr::HardExists(id) && !sr::HardVersionOf(id) && sr::HardChapterTitle(id).empty() && sr::HardLevelNames(id).empty());   // the Remixes, Towers, Journeys and Machinations are no more
        for (int id : { 1, 5, 11, 25, 51 }) CHECK(sr::Retired(id));
        CHECK(std::string(sr::RecordName(31)) == "way" && std::string(sr::RecordName(61)) == "hard" && std::string(sr::RecordName(41)) == "hard" && std::string(sr::RecordName(71)) == "hard");   // Homeward's times are not the new levels'
        CHECK(!sr::Retired(0) && !sr::Retired(31) && !sr::Retired(41) && !sr::Retired(61) && !sr::Retired(71));
        CHECK(sr::HardVersionOf(31) > 0 && sr::HardVersionOf(31) != sr::HardVersionOf(32));
        CHECK(sr::HardChapterOf(33) == 3 && sr::IsNewHard(31) && !sr::IsNewHard(5));
        CHECK(!sr::HardExists(30) && !sr::HardExists(36) && sr::IsHome(31) && sr::HardChapterOf(34) == 4 && sr::HardChapterTitle(35) == "Christmas Morning" && sr::HardChapterTitle(2).empty());
        for (int id : { 31, 32, 33, 34, 35, 61, 62, 63, 64, 65, 66, 67 }) {   // all there, with a name and four level names each
            const std::string names = sr::HardLevelNames(id);
            CHECK(sr::HardExists(id) && !sr::HardChapterTitle(id).empty() && std::count(names.begin(), names.end(), ',') == 3);
        }
        CHECK(scit::core::ParseConfigToml("").config.chapter_levels == 0);
        for (int which : { 4, 8 }) {
            c.chapter_levels = which;
            CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.chapter_levels == which);
        }
    }
    std::printf("  random: tile masks, DXT1, baker, mesh reader and level codec ok\n");

    // v10 ghost runs: the file round trip, interpolation between samples, ends clamped, junk refused;
    // the "Race your best run" setting saved and read back.
    {
        namespace gh = scit::gameplay::ghost;
        gh::Track t;
        for (int i = 0; i < 5; ++i) { t.xyz.push_back(float(i)); t.xyz.push_back(1.f); t.xyz.push_back(-float(i) * 2.f); }
        gh::Track back;
        CHECK(gh::Decode(gh::Encode(t), back) && back.xyz == t.xyz);
        scit::game::Vec3 gp{};
        CHECK(back.At(0.075, gp) && std::fabs(gp.x - 1.5f) < 1e-4f && std::fabs(gp.z + 3.f) < 1e-4f);
        CHECK(back.At(99.0, gp) && std::fabs(gp.x - 4.f) < 1e-4f && back.At(-1.0, gp) && gp.x == 0.f);
        CHECK(std::fabs(back.Duration() - 0.2) < 1e-6);
        std::string bad = gh::Encode(t);
        bad.resize(bad.size() - 4);
        CHECK(!gh::Decode(bad, back) && !gh::Decode("SCGX", back));
        scit::core::ModConfig cg;
        cg.ta_ghost = false;
        CHECK(!scit::core::ParseConfigToml(scit::core::SerializeConfigToml(cg)).config.ta_ghost);
        CHECK(scit::core::ModConfig{}.ta_ghost);
    }
    // v14 partner Santa: the skinned mesh, rigid moves, the network pose, register layouts, the suit.
    {
        namespace sk = scit::anim::skin;
        std::string scrf;
        std::vector<sk::SkinPart> parts;
        CHECK(g.Read("assets/santa_claus_01.crf", scrf) && sk::ParseSkinnedCrf(scrf, parts, err));
        CHECK(parts.size() == 2 && parts[0].vertices == 202 && parts[0].triangles == 360 && parts[1].vertices == 8426 &&
              parts[1].triangles == 14796);
        bool weightsOk = true, bonesOk = true;
        for (const auto& part : parts)
            for (size_t i = 0; i < part.vertices; ++i) {
                const int sum = part.weight[i][0] + part.weight[i][1] + part.weight[i][2] + part.weight[i][3];
                weightsOk &= sum >= 253 && sum <= 257;
                for (int k = 0; k < 4; ++k) bonesOk &= part.weight[i][k] == 0 || part.bone[i][k] < 48;
            }
        CHECK(weightsOk && bonesOk);
        std::vector<std::array<float, 16>> bind;
        CHECK(sk::ReadBindMatrices(scrf, bind, err) && bind.size() == 48);
        bool ortho = true;
        for (const auto& bm : bind)
            for (int r = 0; r < 3; ++r) ortho &= std::fabs(bm[r * 4] * bm[r * 4] + bm[r * 4 + 1] * bm[r * 4 + 1] + bm[r * 4 + 2] * bm[r * 4 + 2] - 1.f) < 0.02f;
        CHECK(ortho);

        // Facing: forward (sin a, cos a) turns into (sin b, cos b); the feet go where they should.
        const float from[3] = { 10, 2, -5 }, to[3] = { -3, 4, 7 };
        const sk::Rigid mv = sk::YawMove(from, 30.f, to, 120.f);
        float fp[3] = {}, fw[3] = {}, ahead[3] = { from[0] + std::sin(30.f * 0.0174533f), from[1], from[2] + std::cos(30.f * 0.0174533f) };
        sk::ApplyPoint(mv, from, fp);
        sk::ApplyPoint(mv, ahead, fw);
        CHECK(std::fabs(fp[0] - to[0]) < 1e-4f && std::fabs(fp[1] - to[1]) < 1e-4f && std::fabs(fp[2] - to[2]) < 1e-4f);
        CHECK(std::fabs(fw[0] - to[0] - std::sin(120.f * 0.0174533f)) < 1e-4f && std::fabs(fw[2] - to[2] - std::cos(120.f * 0.0174533f)) < 1e-4f);
        const sk::Rigid back = sk::Compose(sk::Inverse(mv), mv);
        CHECK(std::fabs(back.R[0][0] - 1.f) < 1e-5f && std::fabs(back.t[0]) < 1e-4f && std::fabs(back.t[2]) < 1e-4f);

        // A pose through the network: within a millimetre and a tenth of a degree or so.
        std::vector<sk::Bone34> pose(48);
        for (int i = 0; i < 48; ++i) {
            const float p0[3] = { 0, 0, 0 }, p1[3] = { 0.02f * i, 0.03f * i - 0.5f, -0.01f * i };
            const sk::Rigid r = sk::YawMove(p0, 0.f, p1, float(i * 37 % 360));
            for (int a = 0; a < 3; ++a) {
                for (int b2 = 0; b2 < 3; ++b2) pose[size_t(i)].r[a][b2] = r.R[a][b2] * 1.25f;   // Santa's scale
                pose[size_t(i)].r[a][3] = r.t[a];
            }
        }
        const std::string blob = sk::EncodePose(pose);
        std::vector<sk::Bone34> got, mid;
        CHECK(blob.size() == 2 + 48 * 16 && sk::DecodePose(blob, got) && got.size() == 48);
        float pworst = 0.f;
        for (int i = 0; i < 48; ++i)
            for (int a = 0; a < 3; ++a)
                for (int b2 = 0; b2 < 4; ++b2) pworst = std::max(pworst, std::fabs(got[size_t(i)].r[a][b2] - pose[size_t(i)].r[a][b2]));
        CHECK(pworst < 2e-3f);
        CHECK(!sk::DecodePose(blob.substr(0, blob.size() - 1), got) && !sk::DecodePose("", got));
        CHECK(sk::BlendPoses(pose, pose, 0.5f, mid) && std::fabs(mid[7].r[0][3] - pose[7].r[0][3]) < 1e-4f);
        CHECK(sk::DecodePose(blob, got) && sk::BlendPoses(got, pose, 0.f, mid) && std::fabs(mid[3].r[1][1] - got[3].r[1][1]) < 1e-4f);

        // Register layouts: what is read is what is written back.
        for (sk::Layout l : { sk::Layout::R34, sk::Layout::R44T, sk::Layout::R44 }) {
            const int per = sk::RegsPerBone(l);
            std::vector<float> regs(size_t(48 * per * 4), 0.f);
            for (int i = 0; i < 48; ++i) sk::WriteBone(l, pose[size_t(i)], regs.data() + size_t(i) * per * 4);
            CHECK(sk::DetectLayout(regs.data(), uint32_t(48 * per)) == l);
            sk::Bone34 rb{};
            CHECK(sk::ReadBone(l, regs.data() + size_t(5) * per * 4, rb) && std::fabs(rb.r[2][3] - pose[5].r[2][3]) < 1e-6f &&
                  std::fabs(rb.r[0][2] - pose[5].r[0][2]) < 1e-6f);
        }
        CHECK(sk::DetectLayout(nullptr, 144) == sk::Layout::None);

        // The suit: the clothes take the colour, with their light and shade; cheeks, face, buckle and belt keep theirs. Laid out as his texture is.
        const uint32_t W = 512, H = 512;
        std::vector<uint8_t> img(size_t(W) * H * 4, 0), dyed;
        const auto put = [&](float u0, float v0, float u1, float v1, int r, int g, int b) {
            for (uint32_t y = uint32_t(v0 * H); y < uint32_t(v1 * H); ++y) for (uint32_t x = uint32_t(u0 * W); x < uint32_t(u1 * W); ++x) { uint8_t* q = img.data() + (size_t(y) * W + x) * 4; q[0] = uint8_t(r); q[1] = uint8_t(g); q[2] = uint8_t(b); q[3] = 255; }
        };
        const auto of = [&](const std::vector<uint8_t>& t, float u, float v) { return t.data() + (size_t(v * H) * W + size_t(u * W)) * 4; };
        put(0, 0, 1, 1, 184, 184, 184);
        put(.26f, .03f, .87f, .70f, 140, 34, 12);            // coat and trousers
        put(.45f, .10f, .50f, .20f, 60, 14, 5);              // a fold
        put(.08f, .80f, .53f, .99f, 140, 34, 12);            // hat
        put(.02f, .88f, .05f, .98f, 90, 20, 8);              // inside a sleeve
        put(.05f, .28f, .33f, .60f, 196, 140, 110);          // his face
        put(.10f, .43f, .17f, .50f, 196, 70, 58);            // a cheek there
        put(.23f, .61f, .384f, .78f, 190, 60, 62);           // his nose and cheeks
        put(.59f, .44f, .63f, .50f, 210, 160, 30);           // the buckle
        const auto cloth = sk::FindCloth(img, W, H);
        CHECK(cloth.pixels > size_t(W) * H / 4 && cloth.middle > 100.f && cloth.middle < 150.f);
        for (int colour = 1; colour < sk::kSuitColours; ++colour) {
            uint8_t rgb[3];
            sk::DyeColour(colour == sk::kRainbow ? sk::kRainbowDye + 7 : colour, rgb);
            sk::DyeCloth(img, cloth, rgb, dyed);
            for (const auto& [u, v] : { std::pair{ .7f, .3f }, { .3f, .9f } }) for (int k = 0; k < 3; ++k) CHECK(std::abs(int(of(dyed, u, v)[k]) - int(rgb[k])) < 14);
            for (int k = 0; k < 3; ++k) CHECK(of(dyed, .47f, .15f)[k] <= of(dyed, .7f, .3f)[k]);                                 // the fold is still darker
            CHECK(memcmp(of(dyed, .035f, .93f), of(img, .035f, .93f), 3) != 0);
            for (const auto& [u, v] : { std::pair{ .2f, .35f }, { .13f, .46f }, { .3f, .7f }, { .38f, .7f }, { .38f, .77f }, { .61f, .47f }, { .95f, .5f }, { .3f, .73f } }) CHECK(memcmp(of(dyed, u, v), of(img, u, v), 4) == 0);
        }
        std::printf("  partner santa: mesh %u + %u vertices, 48 bones, pose %zu bytes (pworst %.4f)\n", parts[0].vertices, parts[1].vertices,
                    blob.size(), double(pworst));
    }
    // v13 co-op: the Rust core as linked into the proxy (32-bit, static CRT); its rules are tested in Rust.
    {
        CHECK(scit_coop_abi(sizeof(ScFrameIn), sizeof(ScElem), sizeof(ScCmd), sizeof(ScStatus), sizeof(ScPartner), sizeof(ScTeam), sizeof(ScPiece), sizeof(ScBeast), sizeof(ScWalk), sizeof(ScTell)) == 1);
        ScCoop* core = scit_coop_new();
        CHECK(core != nullptr && !scit_coop_poisoned(core));
        const ScWhere here{ 1, 2, 0 };
        const ScElem elems[] = { { 3, kScPresent, 0, { 10, 0, 2 } }, { 12, kScCheckpoint, 0, { 50, 0, 0 } } };
        scit_coop_set_level(core, here, { 0, 0, 0 }, elems, 2);
        ScFrameIn in{};
        in.at = here; in.in_level = 1; in.lives = 3; in.loopback = 1; in.game_stamp = 1; in.hard_version = 2;
        in.board = kScNone;
        uint8_t flags[2] = { 0, 0 };
        int logs = 0, sends = 0;
        for (int i = 0; i < 120; ++i) {
            in.now = i / 60.0;
            in.feet = { float(i) * 0.1f, 0, 0 };
            if (i == 30) flags[0] = 1;   // picked up the present: its echo comes back as "taken here already"
            scit_coop_frame(core, &in, flags, 2);
            ScCmd cmd{};
            while (scit_coop_next(core, &cmd)) { logs += cmd.kind == kScLog; sends += cmd.kind == kScSend; }
        }
        ScStatus st{};
        scit_coop_status(core, &st);
        CHECK(st.state == 3 && st.leader == 1 && std::string(st.name) == "Echo");
        ScVec3 v{};
        CHECK(scit_coop_view(core, &v) == 1 && v.x > 2.f);   // the echo, 2 m beside where you were a second ago
        CHECK(logs > 0 && sends == 0);                     // loopback never touches Steam
        scit_coop_free(core);
        std::printf("  coop: Rust core linked, loopback connected, echo drawn at x=%.2f\n", double(v.x));
    }
    // v122: two games of one level whose moving pieces are apart, put in step as the co-op does it (moving_math.hpp). The steps are the game's
    // own (0x42FD14, 0x4383F0, 0x4387E0).
    {
        namespace mv = scit::gameplay::moving;
        const auto swing = [](const mv::Track& k, mv::State& s, float dt) {   // a platform to and fro: it eases to its speed, and turns at the ends
            const float to = s.phase == 1 ? -k.speed : k.speed;
            const float next = s.a + s.v * dt;
            if ((s.phase == 1 && (std::fabs(s.v) * dt > std::fabs(s.a) || next < 0.f)) || (s.phase == 0 && (std::fabs(s.v) * dt > std::fabs(k.length - s.a) || next > k.length))) s.phase ^= 1;
            s.v = std::clamp(s.v + (to - s.v) * 10.f * dt, -k.speed, k.speed);
            s.a += s.v * dt;
        };
        const auto flip = [](const mv::Track& k, mv::State& s, float dt) {
            s.a += dt;
            const float t = s.phase & 1 ? k.odd : k.even;
            if (s.a >= t) { s.phase = (s.phase + 1) & 3; if (s.a > t) s.a -= t; }
        };
        const auto push = [](const mv::Track& k, mv::State& s, float dt) {
            s.a += dt;
            if (s.a >= k.even) { s.a = 0.f; s.phase ^= 1; }
        };
        const auto turn = [](const mv::Track&, mv::State& s, float dt) { s.a += dt; };
        struct Case { const char* name; mv::Track k; void (*step)(const mv::Track&, mv::State&, float); float round; };
        const Case cases[] = { { "platform", { mv::Kind::Swing, 9.f, 3.f }, swing, 6.f }, { "flap", { mv::Kind::Flipper, 0.f, 0.f, 1.5f, 0.4f }, flip, 3.8f },
                               { "pusher", { mv::Kind::Pusher, 0.f, 0.f, 1.2f }, push, 2.4f }, { "hammer", { mv::Kind::Turner }, turn, 0.f } };
        for (const Case& c : cases)
            for (float late = 0.f; late < 7.f; late += 0.37f) {
                mv::State a, b;
                a.v = b.v = c.k.speed;
                for (int i = 0; i < int(late * 144.f); ++i) c.step(c.k, a, 1.f / 144.f);
                const float apart = mv::Behind(c.k, b, a), want = mv::Wrap(late, c.round);
                CHECK(c.k.kind == mv::Kind::Swing ? std::fabs(apart) < 3.4f : std::fabs(std::fabs(apart) - std::fabs(want)) < 0.05f);
                CHECK(mv::Sane(c.k, a) && mv::Sane(c.k, b));
                // Once a second how the other stands, 0.05 s old, at another frame rate.
                mv::Judge judge;
                int put = 0;
                double worst = 0;
                for (int s = 0; s < 40; ++s) {
                    const mv::State sent = a;
                    for (int i = 0; i < 7; ++i) c.step(c.k, a, 1.f / 144.f);
                    for (int i = 0; i < 3; ++i) c.step(c.k, b, 1.f / 60.f);
                    if (judge.Due(mv::Behind(c.k, b, sent))) { b = sent; ++put; }
                    for (int i = 0; i < 137; ++i) c.step(c.k, a, 1.f / 144.f);
                    for (int i = 0; i < 57; ++i) c.step(c.k, b, 1.f / 60.f);
                    if (s > 2) worst = std::max(worst, double(std::fabs(mv::Behind(c.k, b, a))));
                }
                const int most = c.k.kind == mv::Kind::Pusher ? 4 : 2;   // a pusher loses the rest of a picture at each turn: at two frame rates it runs apart by itself
                if (put > most || worst > 0.3) std::printf("  %s %.2f s apart: put right %d times, then %.2f s\n", c.name, double(late), put, worst);
                CHECK(put <= most && worst <= 0.3);
            }
        // The short way round: just before and just after the turn is next to nothing.
        const mv::Track k{ mv::Kind::Swing, 10.f, 2.f };
        CHECK(std::fabs(mv::Behind(k, { 9.9f, 2.f, 0.f, 0 }, { 9.8f, -2.f, 0.f, 1 }) - 0.15f) < 1e-3f);
        CHECK(std::fabs(mv::Behind(k, { 0.1f, -2.f, 0.f, 1 }, { 0.1f, 2.f, 0.f, 0 }) - 0.1f) < 1e-3f);
        // From another PC comes only what such a piece can be.
        const float nan = std::nanf("");
        CHECK(!mv::Sane(k, { nan, 0, 0, 0 }) && !mv::Sane(k, { 5.f, nan, 0, 0 }) && !mv::Sane(k, { 400.f, 0, 0, 0 }) && !mv::Sane(k, { 5.f, 900.f, 0, 0 }) && !mv::Sane(k, { 5.f, 1.f, 0, 2 }) && mv::Sane(k, { 5.f, 2.f, 0, 1 }));
        CHECK(!mv::Sane({ mv::Kind::Turner }, { 1e9f, 0, 0, 0 }) && !mv::Sane({ mv::Kind::Turner }, { -1.f, 0, 0, 0 }) && !mv::Sane({ mv::Kind::None }, {}));
        // A late message once is no reason to move a piece; twice the same way is.
        mv::Judge j;
        CHECK(!j.Due(0.3f) && !j.Due(-0.3f) && j.Due(-0.3f) && !j.Due(0.3f) && !j.Due(0.05f) && !j.Due(0.3f) && j.Due(2.f));
        std::printf("  moving pieces: platforms, flaps, pushers and hammers come in step within two messages and stay there\n");
    }
    // v123: the creatures when two play (herd_math.hpp).
    {
        namespace hd = scit::gameplay::herd;
        // The leader's rules arrive as they were sent; nothing sent is the original game.
        const uint8_t none[16]{};
        bool attacks = true;
        const auto orig = hd::Unpack(none, attacks);
        CHECK(!orig.fights && !orig.fierce && !attacks && orig.attackers == 1 && orig.damage == 1 && orig.speed == 1.f && orig.tough == 0 && orig.knock == 0);
        for (int fight = 0; fight < 3; ++fight)
            for (int k = 0; k < 40; ++k) {
                scit::core::ModConfig c;
                c.creature_fight = fight; c.creature_where = k % 5 != 0; c.creature_reach = k % 4; c.creature_sight = k % 3; c.creature_attackers = k % 4; c.creature_tough = k % 3;
                c.creature_knock = (k / 3) % 3; c.creature_quick = (k / 2) % 3; c.creature_rush = k % 3; c.creature_speed = 1.f + 0.05f * float(k % 16); c.creature_attacks = k % 2; c.game_mode = k % 6;
                const auto a = scit::core::CreaturesForTwo(c);
                uint8_t b[16];
                hd::Pack(a, c.creature_attacks != 0, b);
                const auto r = hd::Unpack(b, attacks);
                CHECK(r.fights == a.fights && r.fierce == a.fierce && !r.nightmare && r.reach == a.reach && r.sight == a.sight && r.tough == a.tough && r.knock == a.knock && r.quick == a.quick &&
                      r.damage == a.damage && r.rush == a.rush && std::fabs(r.speed - a.speed) < 0.006f && attacks == (a.fights && c.creature_attacks != 0));
                CHECK(!a.fights || r.attackers == a.attackers);
                CHECK(a.fights == (fight != 0 && c.creature_where == 1));   // Nightmare and the old Adventure modes are for one
            }
        // v126: one that is after the partner hurts here by its attack only, as it does its own player in Blizzard; a raven speaks for itself.
        for (int shooter = 0; shooter < 2; ++shooter) {
            CHECK(hd::OnlyPasses(0u, shooter != 0) && hd::OnlyPasses(hd::kSign, shooter != 0) && hd::OnlyPasses(hd::kPuppet, shooter != 0));
            CHECK(!hd::OnlyPasses(hd::kStrikes, shooter != 0) && !hd::OnlyPasses(hd::kRuns, shooter != 0) && !hd::OnlyPasses(hd::kStrikes | hd::kRuns | hd::kRushes, shooter != 0));
            CHECK(!hd::OnlyPasses(hd::kFlies, shooter != 0) && !hd::OnlyPasses(hd::kFlies | hd::kStrikes, shooter != 0));
            CHECK(hd::OnlyPasses(hd::kStrikes | hd::kSign | hd::kWindsUp, shooter != 0) == (shooter != 0));
        }
        CHECK(hd::kWindsUp < 0x10000u);   // the message holds sixteen
        // Two games of a creature on its round, as the game walks it: straight to the next point, onto it, and the rest of the picture is lost.
        struct Walker {
            const float (*pt)[3]; int n; int at = 0; hd::Path p;
            void Aim(float v) { for (int i = 0; i < 3; ++i) { p.from[i] = pt[at][i]; p.to[i] = pt[(at + 1) % n][i]; } p.speed = v; }
            void Step(float v, float dt) {
                const float left = hd::Apart(p.pos, p.to), go = p.speed * dt;
                if (go >= left) { for (int i = 0; i < 3; ++i) p.pos[i] = p.to[i]; at = (at + 1) % n; Aim(v); return; }
                for (int i = 0; i < 3; ++i) p.pos[i] += (p.to[i] - p.pos[i]) / left * go;
            }
        };
        const float round[4][3] = { { 0, 0, 0 }, { 8, 0, 0 }, { 8, 1, 6 }, { 0, 0, 6 } }, line[2][3] = { { 0, 0, 0 }, { 9, 0, 0 } };
        int most = 0, jumps = 0;
        double worst = 0;
        for (int shape = 0; shape < 2; ++shape)
            for (float late = -3.f; late < 3.1f; late += 0.23f) {
                const float v = 2.5f;
                Walker a{ shape ? line : round, shape ? 2 : 4 }, b = a;
                a.Aim(v); b.Aim(v);
                for (int i = 0; i < int(std::fabs(late) * 144.f); ++i) (late > 0.f ? a : b).Step(v, 1.f / 144.f);
                hd::Keeper keep;
                int put = 0;
                double apart = 0;
                for (int s = 0; s < 60; ++s) {
                    const hd::Path sent = a.p;
                    const int was = a.at;
                    for (int i = 0; i < 7; ++i) a.Step(v, 1.f / 144.f);
                    for (int i = 0; i < 3; ++i) b.Step(v, 1.f / 60.f);
                    const float need = hd::SpeedFor(b.p, sent);
                    switch (keep.Do(hd::Behind(b.p, sent), need > 0.f)) {
                    case hd::Fix::There: b.p = sent; b.at = was; ++put; break;
                    case hd::Fix::Speed: b.p.speed = need; break;
                    default: break;
                    }
                    for (int i = 0; i < 137; ++i) a.Step(v, 1.f / 144.f);
                    for (int i = 0; i < 57; ++i) b.Step(v, 1.f / 60.f);
                    if (s > 8) apart = std::max(apart, double(hd::Apart(a.p.pos, b.p.pos)));
                }
                most = std::max(most, put);
                jumps += put;
                worst = std::max(worst, apart);
                CHECK(put <= 2 && apart < 1.0);
            }
        CHECK(jumps < 60);
        const hd::Path here{ { 1, 0, 0 }, { 0, 0, 0 }, { 8, 0, 0 }, 2.f, 90.f }, back{ { 1, 0, 0 }, { 8, 0, 0 }, { 0, 0, 0 }, 2.f, 270.f };
        CHECK(std::fabs(hd::Behind(here, here)) < 1e-4f && std::fabs(std::fabs(hd::Behind(here, back)) - 1.f) < 1e-3f);   // the same place the other way round is not the same
        hd::Path bad = here;
        bad.to[1] = std::nanf("");
        CHECK(hd::Sane(here) && !hd::Sane(bad));
        float x = 0.f, z = 0.f;
        hd::Ahead(90.f, x, z);
        CHECK(std::fabs(x - 1.f) < 1e-4f && std::fabs(z) < 1e-4f);
        std::printf("  creatures for two: the leader's rules arrive whole; on their paths put right at most %d times, then %.2f m apart at most\n", most, worst);
    }
    // v15 local co-op: two endpoints on 127.0.0.1 find each other, and two Rust cores connect over them.
    {
        namespace lo = scit::net::local;
        lo::Endpoint* a = lo::OpenEndpoint();
        lo::Endpoint* b = lo::OpenEndpoint();
        if (!a || !b) {
            std::printf("  (local co-op: no free UDP ports, skipped)\n");
        } else {
            lo::SetPresence(a, "hello");
            bool seen = false;
            for (int i = 0; i < 300 && !seen; ++i) {
                const auto& fb = lo::FriendsOf(b, 0);
                lo::FriendsOf(a, 0);
                seen = fb.size() == 1 && fb[0].id == lo::IdOf(a) && fb[0].coop == "hello" && fb[0].name.rfind("Santa ", 0) == 0;
                if (!seen) Sleep(5);
            }
            CHECK(seen);
            CHECK(lo::SendFrom(a, lo::IdOf(b), "event", 1) && lo::SendFrom(a, lo::IdOf(b), "pose", 0));
            std::vector<lo::Received> ev, pr;
            for (int i = 0; i < 100 && (ev.empty() || pr.empty()); ++i) {
                lo::ReceiveAt(b, 1, ev);
                lo::ReceiveAt(b, 0, pr);
                if (ev.empty() || pr.empty()) Sleep(2);
            }
            CHECK(ev.size() == 1 && ev[0].data == "event" && pr.size() == 1 && pr[0].data == "pose");

            ScCoop* ca = scit_coop_new();
            ScCoop* cb = scit_coop_new();
            const ScWhere menus{ 0, 0, 0 };
            scit_coop_invite(ca, lo::IdOf(b), "Santa B");
            scit_coop_join(cb, lo::IdOf(a), "Santa A");
            ScCoop* cores[2] = { ca, cb };
            lo::Endpoint* ends[2] = { a, b };
            ScStatus sa{}, sb{};
            for (int i = 0; i < 400 && !(sa.state == 3 && sb.state == 3); ++i) {
                for (int k = 0; k < 2; ++k) {
                    std::vector<lo::Received> in;
                    lo::ReceiveAt(ends[k], 1, in);
                    lo::ReceiveAt(ends[k], 0, in);
                    for (const auto& r : in) scit_coop_packet(cores[k], r.from, uint8_t(r.is_friend), reinterpret_cast<const uint8_t*>(r.data.data()), uint32_t(r.data.size()));
                    ScFrameIn fin{};
                    fin.now = i / 60.0;
                    fin.my_id = lo::IdOf(ends[k]);
                    fin.at = menus;
                    fin.in_menus = 1;
                    fin.lives = -1;
                    fin.game_stamp = 1;
                    fin.hard_version = 2;
                    scit_coop_frame(cores[k], &fin, nullptr, 0);
                    ScCmd cmd{};
                    while (scit_coop_next(cores[k], &cmd))
                        if (cmd.kind == kScSend)
                            lo::SendFrom(ends[k], cmd.peer, std::string(reinterpret_cast<const char*>(cmd.data), cmd.len), cmd.reliable ? 1 : 0);
                }
                scit_coop_status(ca, &sa);
                scit_coop_status(cb, &sb);
                Sleep(1);
            }
            CHECK(sa.state == 3 && sb.state == 3 && sa.leader == 1 && sb.leader == 0);
            scit_coop_free(ca);
            scit_coop_free(cb);
            std::printf("  local co-op: two copies found each other on 127.0.0.1 and connected\n");
        }
        lo::CloseEndpoint(a);
        lo::CloseEndpoint(b);
    }
    return 0;
}

// v12: a Hard chapter's look merged into a level's settings: theme keys replace the level's (all lines of
// the key), the level's own height keys stay, indexed ambient lines are told apart.
int TestHardThemesV12() {
    const auto t = scit::random::Theme(2);
    CHECK(t.name == L"Blizzard");
    CHECK(!t.blurb.empty());
    const std::string level = "LevelDeadZoneHeightStart -15.9\r\nFogHeightRanges\t-19.0  14.0\r\nFogColor 1 1 1\r\nFogColor 2 2 2\r\n"
                              "AmbientLightColor 0 1 1 1 1\r\nAmbientLightColor 3 9 9 9 9\r\n";
    const std::string out = scit::random::ApplyTheme(level, t);
    CHECK(out.find("LevelDeadZoneHeightStart -15.9") != std::string::npos);
    CHECK(out.find("FogHeightRanges\t-19.0  14.0") != std::string::npos);
    CHECK(out.find("FogColor 1 1 1") == std::string::npos && out.find("FogColor 2 2 2") == std::string::npos);
    CHECK(out.find("FogColor\t0.19 0.21 0.25") != std::string::npos);
    CHECK(out.find("AmbientLightColor 0 1 1 1 1") == std::string::npos);
    CHECK(out.find("AmbientLightColor 3 9 9 9 9") != std::string::npos);   // not in the theme: kept
    CHECK(out.find("SnowFieldSampleDims") != std::string::npos);
    // Luminance guardrails: keep snow and dark hazards legible across every chapter and level.
    const auto themeLum = [](const std::string& val, bool scaled) {
        std::istringstream in(val);
        float r = 0, g = 0, b = 0, s = 1.f;
        in >> r >> g >> b;
        if (scaled) in >> s;
        return (0.2126f * r + 0.7152f * g + 0.0722f * b) * s;
    };
    const auto lumOk = [&](const scit::random::HardTheme& h, bool morning = false) {   // (Christmas morning is a day: bright all round)
        float tot = 0.f, fog = 0.f;
        for (const auto& [k, v] : h.lines) {
            if (k.rfind("AmbientLightColor", 0) == 0 || k == "DirectionalLightColor") tot += themeLum(v, true);
            if (k == "FogColor") fog = themeLum(v, false);
        }
        return morning ? tot <= 1.45f && fog <= 0.75f : tot <= 1.35f && fog <= 0.25f;
    };
    for (int c = 1; c <= 5; ++c) { CHECK(!scit::random::Theme(c).name.empty() && !scit::random::Theme(c).lines.empty()); CHECK(lumOk(scit::random::Theme(c))); }
    for (int c = 31; c <= 35; ++c)   // The Long Way Home, every level's own sky: the same keys, readable numbers
        for (int l = 1; l <= 4; ++l) {
            const auto h = scit::random::Theme(c, L"", l);
            CHECK(!h.name.empty() && h.lines.size() >= 8);
            CHECK(lumOk(h, c == 35));
            for (const auto& [key, value] : h.lines) { std::istringstream in(value); float f = 0; int n = 0; while (in >> f) ++n; CHECK(in.eof() && n == (key.rfind("Sky", 0) == 0 ? 6 : key.find("Ranges") != std::string::npos || key.find("Angles") != std::string::npos ? 2 : key[0] == 'F' || key[0] == 'S' ? 3 : 4)); }
        }
    CHECK(scit::random::Theme(35, L"", 4).lines != scit::random::Theme(35, L"", 3).lines);
    return 0;
}

// v19.2: the camera as the game builds it, and the dash that a missed floor contact doesn't end.
int TestCameraV192() {
    using namespace scit::rendering::cammath;
    const float eye[3] = { 3.f, 5.f, -8.f }, at[3] = { 1.f, 2.f, 4.f };
    float place[12];
    CHECK(LookAt(eye, at, place));
    const Mat v = View(place);
    const float fov = 100.f * 3.14159265f / 180.f;
    for (float W : { 1920.f, 2560.f, 1440.f }) {   // 16:9, 21:9, 4:3
        const float H = 1080.f;
        const Mat vp = Mul(v, Projection(fov, W / H));
        float x = 0, y = 0, x2 = 0, y2 = 0;
        bool on = false;
        CHECK(ToScreen(vp, at, W, H, x, y, &on) && on && std::fabs(x - W / 2) < 0.1f && std::fabs(y - H / 2) < 0.1f);
        // 1 m up and 1 m to the right at distance d: H/2 / tan(25 degrees) / d pixels, the same both ways.
        const float d = std::sqrt(4.f + 9.f + 144.f), px = H / 2 / std::tan(25.f * 3.14159265f / 180.f) / d;
        const float up[3] = { at[0] + place[3], at[1] + place[4], at[2] + place[5] }, right[3] = { at[0] + place[0], at[1] + place[1], at[2] + place[2] };
        CHECK(ToScreen(vp, up, W, H, x2, y2, &on) && std::fabs(y - y2 - px) < 0.1f && std::fabs(x2 - x) < 0.1f);
        CHECK(ToScreen(vp, right, W, H, x2, y2, &on) && std::fabs(x2 - x - px) < 0.1f && std::fabs(y2 - y) < 0.1f);
        const float behind[3] = { 2 * eye[0] - at[0], 2 * eye[1] - at[1], 2 * eye[2] - at[2] };
        CHECK(!ToScreen(vp, behind, W, H, x2, y2, &on));
    }
    CHECK(!LookAt(eye, eye, place));
    const float above[3] = { 3.f, 9.f, -8.f };
    CHECK(!LookAt(eye, above, place));

    namespace adv = scit::gameplay::adv;
    adv::DashFloor f;
    CHECK(!f.Left(true, 0.f, 0.016f) && !f.Left(false, -0.2f, 0.016f) && !f.Left(true, 0.f, 0.016f));   // the contact missed for a step
    CHECK(f.Left(false, 6.f, 0.016f));                                                                   // a jump
    f = {};
    int steps = 0;
    while (!f.Left(false, -1.f, 1.f / 60.f)) CHECK(++steps < 20);                                        // off an edge
    CHECK(steps >= 5 && steps <= 7);
    return 0;
}

// v34: the installer on throwaway folders with a stand-in game. Every case compares the whole folder.
static std::map<std::string, std::string> FolderNow(const std::filesystem::path& dir) {
    std::map<std::string, std::string> out;
    for (const auto& e : std::filesystem::recursive_directory_iterator(dir)) {
        std::string data = "<folder>";
        if (e.is_regular_file()) { std::ifstream in(e.path(), std::ios::binary); data.assign(std::istreambuf_iterator<char>(in), {}); }
        out[std::filesystem::relative(e.path(), dir).generic_string()] = data;
    }
    return out;
}
static void Put(const std::filesystem::path& p, const std::string& data) {
    std::filesystem::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << data;
}
// v34: scores made with the mod's help stay off the public leaderboards (a stand-in for Steam's interface).
struct FakeStats { void** vt; int sent = 0; int32_t last = 0; };
static uint64_t __fastcall FakeUpload(FakeStats* self, void*, uint64_t board, int method, int32_t score, const int32_t* details, int count) {
    self->sent += board == 0x1122334455667788ull && method == 1 && details[0] == 7 && count == 1;
    self->last = score;
    return 0xAABBCCDD00112233ull;
}
static int TestScoreGuard() {
    namespace sg = scit::core::score_guard;
    static void* vt[40] = {};
    vt[sg::kUploadSlot] = reinterpret_cast<void*>(&FakeUpload);
    FakeStats st{ vt };
    const int32_t details[1] = { 7 };
    auto send = [&](int32_t score) {   // through the slot, as the game does
        using Fn = uint64_t(__fastcall*)(void*, void*, uint64_t, int, int32_t, const int32_t*, int);
        return reinterpret_cast<Fn>(st.vt[sg::kUploadSlot])(&st, nullptr, 0x1122334455667788ull, 1, score, details, 1);
    };
    CHECK(sg::Hook(vt) && vt[sg::kUploadSlot] != reinterpret_cast<void*>(&FakeUpload));
    CHECK(send(100) == 0xAABBCCDD00112233ull && st.sent == 1 && st.last == 100);   // a clean run goes out unchanged
    scit::core::ModConfig c;
    auto clean = [&] { return scit::core::EvaluateLeaderboardCompatibility(c).leaderboard_compatible; };
    for (int i : { 0, scit::core::presets::kClassicAnims }) { scit::core::presets::Apply(c, i); CHECK(!sg::Spoils(true, 1, clean())); }
    CHECK(sg::Spoils(true, 6, clean()));   // the mod's chapters, also in Classic
    for (int i = scit::core::presets::kClassicPlus; i < scit::core::presets::Count(); ++i) { scit::core::presets::Apply(c, i); scit::core::presets::NormalizeMasters(c); CHECK(sg::Spoils(true, 1, clean()) && !sg::Spoils(false, 1, clean())); }
    sg::Note(false);
    CHECK(!sg::Tainted() && send(200) != 0 && st.sent == 2);
    sg::Note(true);
    sg::Note(false);   // back to Classic: what was made before may still be waiting to be sent
    CHECK(sg::Tainted() && send(300) == 0 && st.sent == 2 && st.last == 200);
    scit::hooks::HookManager::Instance().RemoveHook("steam_upload_score");
    CHECK(vt[sg::kUploadSlot] == reinterpret_cast<void*>(&FakeUpload));
    return 0;
}

// v35: the soundtrack on a stand-in for FMOD: sounds with a length, channels that move on with the clock.
namespace fake {
struct Sound { std::string name; double len; bool soft = false; double busy = 0; bool seeking = false; };   // soft: opened in the background; busy: until then
struct Dsp { int type = 0; struct Channel* channel = nullptr; bool on = true; };
struct Channel { Sound* s = nullptr; double at = 0; bool paused = true, loop = false, on = false; float vol = 1.f; std::vector<Dsp*> chain; };   // chain: the last effect first, as FMOD counts
static std::vector<std::unique_ptr<Dsp>> g_dsps;
static double g_now = 100;
static bool g_level = false;
static std::map<std::string, double> g_len;
static std::vector<std::unique_ptr<Sound>> g_sounds;
static std::vector<std::unique_ptr<Channel>> g_channels;
static int g_released = 0, g_plays = 0, g_seeks = 0, g_waits = 0;   // waits: calls that would have held up the game
static int __stdcall Create(void*, const char* name, unsigned mode, void*, void** out) {
    const std::string n = name, f = n.substr(n.find_last_of("/\\") + 1);
    if (!g_len.count(f)) return 18;
    g_sounds.push_back(std::make_unique<Sound>(Sound{ f, g_len[f], (mode & 0x10000) != 0, g_now + 0.1 }));
    g_waits += !(mode & 0x10000);
    *out = g_sounds.back().get();
    return 0;
}
static int __stdcall Play(void*, void* s, void*, int paused, void** ch) {
    ++g_plays;
    g_waits += static_cast<Sound*>(s)->soft && static_cast<Sound*>(s)->busy > g_now;
    for (auto& c : g_channels) if (c->s == s) c->on = false;   // a stream plays once at a time
    g_channels.push_back(std::make_unique<Channel>());
    *g_channels.back() = { static_cast<Sound*>(s), 0, paused != 0, false, true, 1.f, {} };
    *ch = g_channels.back().get();
    return 0;
}
static Channel* Live(void* c) { auto* p = static_cast<Channel*>(c); return p->on ? p : nullptr; }
static int __stdcall Stop(void* c) { if (auto* p = Live(c)) { p->on = false; return 0; } return 30; }
static int __stdcall IsPlaying(void* c, bool* on) { *on = Live(c) != nullptr; return *on ? 0 : 30; }
static int __stdcall SetMode(void* c, unsigned m) { if (auto* p = Live(c)) { p->loop = m == 2; return 0; } return 30; }
static int __stdcall Release(void* s) { ++g_released; for (auto& c : g_channels) if (c->s == s) c->on = false; return 0; }
static int __stdcall SetPaused(void* c, int v) { if (auto* p = Live(c)) { g_waits += !v && p->s->soft && p->s->busy > g_now; p->paused = v != 0; return 0; } return 30; }
static int __stdcall GetVolume(void* c, float* v) { if (auto* p = Live(c)) { *v = p->vol; return 0; } return 30; }
static int __stdcall SetVolume(void* c, float v) { if (auto* p = Live(c)) { p->vol = v; return 0; } return 30; }
static int __stdcall GetPosition(void* c, unsigned* v, unsigned) { if (auto* p = Live(c)) { *v = unsigned(p->at * 1000); return 0; } return 30; }
static int __stdcall SetPosition(void* c, unsigned v, unsigned) { ++g_seeks; if (auto* p = Live(c)) { p->at = v / 1000.0; g_waits += !p->s->soft; p->s->busy = g_now + 0.12; p->s->seeking = true; return 0; } return 30; }
static int __stdcall OpenState(void* s, int* st, unsigned*, bool*, bool*) { *st = static_cast<Sound*>(s)->busy > g_now ? (static_cast<Sound*>(s)->seeking ? 7 : 1) : 0; return 0; }
static int __stdcall GetLength(void* s, unsigned* v, unsigned) { *v = unsigned(static_cast<Sound*>(s)->len * 1000); return 0; }
static int __stdcall MakeDsp(void*, int type, void** d) { g_dsps.push_back(std::make_unique<Dsp>(Dsp{ type })); *d = g_dsps.back().get(); return 0; }
static int __stdcall SetDsp(void*, int, float) { return 0; }
static int __stdcall AddDsp(void* c, int at, void* d) { auto* p = Live(c); if (!p) return 30; static_cast<Dsp*>(d)->channel = p; p->chain.insert(p->chain.begin() + at, static_cast<Dsp*>(d)); return 0; }
static int __stdcall RemoveDsp(void* c, void* d) { auto* p = static_cast<Channel*>(c); std::erase(p->chain, static_cast<Dsp*>(d)); return p->on ? 0 : 30; }
static int __stdcall ReleaseDsp(void* d) { static_cast<Dsp*>(d)->on = false; return 0; }
static void Run(double seconds) {   // 50 frames a second
    for (int i = 0; i < int(seconds * 50 + 0.5); ++i) {
        g_now += 0.02;
        for (auto& c : g_channels) if (c->on && !c->paused && (c->at += 0.02) >= c->s->len) { if (c->loop) c->at -= c->s->len; else c->on = false; }
        scit::audio::music::TestTick();
    }
}
static Channel* Heard() {   // exactly one plays at any time
    Channel* out = nullptr;
    for (auto& c : g_channels) if (c->on && !c->paused) { if (out) return nullptr; out = c.get(); }
    return out;
}
static bool Hears(const char* name, double from, double to) { auto* c = Heard(); return c && c->s->name == name && c->at >= from && c->at <= to; }
} // namespace fake

static int TestMusic() {
    namespace mu = scit::audio::music;
    auto p = [](auto* f) { return reinterpret_cast<uintptr_t>(f); };
    static mu::TestHooks h{ p(fake::Create), p(fake::Play), p(fake::Stop), p(fake::IsPlaying), p(fake::SetMode), p(fake::Release), p(fake::SetPaused), p(fake::GetVolume), p(fake::SetVolume),
                            p(fake::GetPosition), p(fake::SetPosition), p(fake::GetLength), p(fake::OpenState), [] { return fake::g_now; }, [] { return fake::g_level; }, {}, {}, false, nullptr,
                            p(fake::MakeDsp), p(fake::SetDsp), p(fake::AddDsp), p(fake::RemoveDsp), p(fake::ReleaseDsp) };
    h.classic = { { L"C:\\m\\01. M02b.mp3", false }, { L"C:\\m\\02. Main.mp3", false }, { L"C:\\m\\03. Menu.mp3", true } };
    h.midi = { { L"C:\\m\\a.mid", false }, { L"C:\\m\\b.mid", false }, { L"C:\\m\\c.mid", false } };
    fake::g_len = { { "playlist01.mp3", 600 }, { "01. M02b.mp3", 293 }, { "02. Main.mp3", 444 }, { "03. Menu.mp3", 31 }, { "a.mid", 60 }, { "b.mid", 60 }, { "c.mid", 60 } };
    mu::UseForTests(h);
    auto& cfg = scit::core::PluginMain::Instance().GetConfig();
    const auto before = cfg;
    int system = 0, group = 0;
    void *sound = nullptr, *ch = nullptr;
    auto gamePlays = [&] {   // 0x514170: paused, its volume, then on
        mu::TestPlay(&system, sound, &group, &ch);
        fake::SetVolume(ch, 0.5f);
        fake::SetPaused(ch, 0);
    };

    // The game's own soundtrack: one play, no seeks, through menus and levels.
    cfg.music_source = mu::kGame;
    CHECK(mu::TestCreate(&system, "x/audio/music/playlist01.mp3", &sound) == 0);
    gamePlays();
    fake::Run(20);
    fake::g_level = true;
    fake::Run(20);
    fake::g_level = false;
    fake::Run(20);
    CHECK(fake::g_plays == 1 && fake::g_seeks == 0 && fake::Hears("playlist01.mp3", 59, 61) && fake::Heard()->vol == 0.5f);

    // Classic, with Shuffle on: Menu in the menus; Main in the levels, on and on over many short ones.
    cfg.music_source = mu::kClassic;
    cfg.music_shuffle = true;
    fake::g_waits = 0;
    fake::Run(5);
    CHECK(fake::Hears("03. Menu.mp3", 4, 5) && fake::Heard()->vol == 0.5f);   // as loud as the game's
    fake::Run(40);
    CHECK(fake::Hears("03. Menu.mp3", 0, 31));   // it loops
    double heard = 0;
    for (int level = 0; level < 4; ++level) {
        fake::g_level = true;
        fake::Run(60);
        heard += 59.5;   // without the half second in which the menu fades out
        CHECK(fake::Hears("02. Main.mp3", heard - 1, heard + 4) && fake::Heard()->vol == 0.5f);
        heard = fake::Heard()->at;
        fake::g_level = false;
        fake::Run(0.2);
        CHECK(fake::Hears("02. Main.mp3", heard, heard + 1) && fake::Heard()->vol < 0.5f && fake::Heard()->vol > 0.1f);   // fading
        heard += 0.5;
        fake::Run(10);
        CHECK(fake::Hears("03. Menu.mp3", 9, 10));
    }
    CHECK(heard > 235 && heard < 245);
    // A menu that is only passed through for a moment: nothing changes.
    fake::g_level = true;
    fake::Run(30);
    fake::g_level = false;
    fake::Run(0.3);
    fake::g_level = true;
    fake::Run(1);
    CHECK(fake::Hears("02. Main.mp3", heard + 29, heard + 33) && fake::Heard()->vol == 0.5f);
    heard = fake::Heard()->at;
    // The game starts its music again (its own channel is long gone), and stops it and starts it: ours goes on.
    gamePlays();
    fake::Run(1);
    CHECK(fake::Hears("02. Main.mp3", heard + 0.5, heard + 1.5));
    mu::TestStop(ch);
    fake::Run(5);
    CHECK(!fake::Heard() && fake::g_waits == 0);   // the game wants silence
    gamePlays();
    fake::g_waits = 0;   // the one case where the game wants a track at once
    fake::Run(1);
    CHECK(fake::Hears("02. Main.mp3", heard + 1, heard + 3));
    // To the very end, and only then M02b, then Main from its beginning.
    heard = fake::Heard()->at;
    fake::Run(444 - heard - 1);
    CHECK(fake::Hears("02. Main.mp3", 442, 444));
    fake::Run(3);
    CHECK(fake::Hears("01. M02b.mp3", 1, 3) && fake::Heard()->vol == 0.5f);
    fake::Run(293);
    CHECK(fake::Hears("02. Main.mp3", 1, 4));

    CHECK(fake::g_waits == 0);   // v36: all of that without once holding up the game
    fake::g_level = false;       // the same track belongs to both soundtracks: it isn't even touched
    fake::Run(5);
    const int same = fake::g_plays;
    cfg.music_source = mu::kClassicAndGame;
    fake::Run(5);
    CHECK(fake::g_plays == same && fake::Hears("03. Menu.mp3", 8, 10));
    cfg.music_source = mu::kClassic;
    fake::g_level = true;
    fake::Run(3);

    // Another soundtrack and back: each goes on where it was.
    cfg.music_source = mu::kMidi;
    fake::Run(10);
    auto* c = fake::Heard();
    CHECK(c && c->s->name.ends_with(".mid"));
    const std::string song = c->s->name;
    cfg.music_source = mu::kClassic;
    fake::Run(3);
    CHECK(fake::Hears("02. Main.mp3", 3, 8));
    cfg.music_source = mu::kMidi;
    fake::Run(3);
    CHECK(fake::Hears(song.c_str(), 11, 13));
    fake::g_level = false;   // MIDI files have no menu track: the same one plays on
    fake::Run(3);
    CHECK(fake::Hears(song.c_str(), 14, 16));
    std::string last = song;
    for (int i = 0; i < 12; ++i) {   // shuffled: never the same twice in a row
        fake::Run(60.3);
        CHECK(fake::Heard() && (fake::Heard()->s->name != last || fake::Heard()->at > 50));
        last = fake::Heard()->s->name;
    }
    cfg.music_source = mu::kGame;
    fake::Run(2);
    CHECK(fake::Hears("playlist01.mp3", 59, 64));
    // Through the choices quickly: only the last one counts, and nothing that was being opened is left over.
    for (int i : { mu::kClassic, mu::kMidi, mu::kClassic, mu::kMidi, mu::kClassic }) { cfg.music_source = i; fake::Run(0.1); }
    fake::g_level = true;
    fake::Run(3);
    CHECK(fake::Hears("02. Main.mp3", 1, 20));
    int open = 0;
    for (auto& c2 : fake::g_channels) open += c2->on && !c2->paused;
    CHECK(open == 1);   // the others wait, paused
    // Every soundtrack that made room goes on without being opened or moved again.
    const int plays = fake::g_plays, seeks = fake::g_seeks;
    for (int i : { mu::kGame, mu::kClassic, mu::kGame, mu::kMidi, mu::kClassic }) { cfg.music_source = i; fake::Run(2); CHECK(fake::Heard()); }
    CHECK(fake::g_plays <= plays + 2 && fake::g_seeks <= seeks + 1 && fake::g_waits == 0);
    // Many tracks over hours: what isn't needed is closed after a load (a long frame), and not before.
    h.midi.clear();
    for (int i = 0; i < 20; ++i) { const std::string n = "long" + std::to_string(i) + ".mid"; fake::g_len[n] = 30; h.midi.push_back({ L"C:\\m\\" + std::wstring(n.begin(), n.end()), false }); }
    cfg.music_source = mu::kMidi;
    fake::g_released = 0;
    fake::Run(30 * 14);
    CHECK(fake::Heard() && fake::g_released == 0);
    fake::g_now += 2;   // a level loads
    fake::Run(1);
    CHECK(fake::Heard() && fake::g_released >= 6);

    // The mod's own soundtracks: a piece for every place. The right one plays, another level brings another, the end of a level its own,
    // and the menus theirs; in one place the piece goes round and round, in its hall.
    {
        namespace st = scit::setup;
        using mu::LevelSet;
        auto name = [](const std::wstring& w) { return std::string(w.begin(), w.end()); };
        std::vector<std::wstring> shipped;
        for (const std::wstring& n : st::Music()) shipped.push_back(n.substr(n.find_last_of(L'\\') + 1));
        const std::set<std::wstring> all(shipped.begin(), shipped.end());
        CHECK(shipped.size() == size_t(3 * mu::kPieces) && all.size() == shipped.size());
        for (int style = 0; style < 3; ++style) {
            std::set<std::wstring> used;
            const auto at = [&](LevelSet set, int n, bool done = false) { return mu::CarolFile({ true, done, set, n }, style); };
            const int count[4] = { 20, 20, 25, 21 };
            for (int set = 0; set < 4; ++set) {
                for (int n = 1; n <= count[set]; ++n) {
                    const std::wstring f = at(LevelSet(set), n), end = at(LevelSet(set), n, true);
                    CHECK(all.count(f) && used.insert(f).second && f.rfind(std::wstring(mu::kStyleNames[style]) + L" ", 0) == 0);   // each level its own, and in the installer
                    CHECK(all.count(end) && (end.find(L" Ending - ") != std::wstring::npos) == (n == count[set] || (set == 2 && n == 24)));
                }
                used.insert(at(LevelSet(set), count[set], true));
                CHECK(at(LevelSet(set), 0) == at(LevelSet(set), 1) && at(LevelSet(set), 99) == at(LevelSet(set), 1) && at(LevelSet(set), 99, true) == at(LevelSet(set), 1, true));   // nobody knows it: the first
            }
            used.insert(mu::CarolFile({}, style));
            used.insert(at(LevelSet::Night, 2));
            used.insert(at(LevelSet::Santa, 3, true));
            CHECK(used.size() == size_t(mu::kPieces) && std::includes(all.begin(), all.end(), used.begin(), used.end()));
            const auto list = mu::CarolCatalog(style);
            CHECK(std::set<std::wstring>(list.begin(), list.end()) == used && list.size() == used.size());
        }
        {   // The pieces, their names and the levels' own names belong together.
            const auto same = [](const std::string& list, const wchar_t* const* names, int from) {
                std::istringstream in(list);
                int n = from;
                for (std::string one; std::getline(in, one, ','); ++n) {
                    one.erase(0, one.find_first_not_of(' '));
                    if (one != "-" && std::wstring(one.begin(), one.end()) != names[n]) { std::printf("  music: %s has the piece %ls\n", one.c_str(), names[n]); return false; }
                }
                return n > from;
            };
            for (int c = 1; c <= 5; ++c) CHECK(same(scit::random::HardLevelNames(scit::random::kHome + c), mu::kHomePieces, (c - 1) * 4));
            for (int c = 1; c <= 7; ++c) CHECK(same(scit::random::HardLevelNames(scit::random::kAdvent + c), mu::kDoorPieces, c == 7 ? 21 : (c - 1) * 4));   // door 25 is alone, on the last place of its chapter
            for (int c = 1; c <= 6; ++c) CHECK(same(scit::random::HardLevelNames(scit::random::kRosso + c), mu::kRossoPieces, (c - 1) * 4 - (c == 5 ? 2 : c == 6 ? 3 : 0)));
        }
        {   // From the chapters' numbers to the places.
            using mu::PlaceInChapter;
            CHECK((PlaceInChapter(31, 1) == mu::CarolPlace{ true, false, LevelSet::Home, 1 }) && (PlaceInChapter(35, 4) == mu::CarolPlace{ true, false, LevelSet::Home, 20 }));
            CHECK((PlaceInChapter(61, 2) == mu::CarolPlace{ true, false, LevelSet::Advent, 2 }) && (PlaceInChapter(66, 4) == mu::CarolPlace{ true, false, LevelSet::Advent, 24 }) && PlaceInChapter(67, 4).number == 25);
            CHECK(PlaceInChapter(41, 1).set == LevelSet::Night && (PlaceInChapter(0, 3) == mu::CarolPlace{ true, false, LevelSet::Santa, 0 }));
            int n = 0;
            for (int id = 71; id <= 76; ++id)
                for (int l = scit::random::FirstLevelOf(id); l <= 4; ++l) CHECK((PlaceInChapter(id, l) == mu::CarolPlace{ true, false, LevelSet::Rosso, ++n }));
            CHECK(n == 21);
        }
        {   // The installer's list of files is in the order of Music(), and every one is there.
            std::ifstream rc(std::string(SCIT_SOURCE_DIR) + "/native/installer/setup.rc.in");
            size_t n = 0;
            for (std::string line; std::getline(rc, line);) {
                const size_t k = line.find("/assets/carols/");
                if (k == std::string::npos) continue;
                CHECK(n < shipped.size() && line == std::to_string(110 + n) + " RCDATA \"@CMAKE_CURRENT_SOURCE_DIR@/assets/carols/" + name(shipped[n]) + "\"");
                std::ifstream f(std::string(SCIT_SOURCE_DIR) + line.substr(k, line.size() - k - 1), std::ios::binary);
                char head[4] = {};
                f.read(head, 4);
                CHECK(f && std::string(head, 4) == "MThd");
                ++n;
            }
            CHECK(n == shipped.size());
        }
        CHECK(mu::CleanTrackName(L"C:\\x\\scit-music\\carols\\Nocturne Door 09 - Icicle Cave.mid") == L"Icicle Cave" && mu::CleanTrackName(L"Starlight Menu - First Star.mid") == L"First Star");
        CHECK(mu::CleanTrackName(L"01 - A song of mine.mp3") == L"01 - A song of mine");
        CHECK(mu::OwnPiece(L"C:\\x\\scit-music\\carols\\Fireside 03 - The Mountain Road.mid") && !mu::OwnPiece(L"C:\\x\\scit-music\\midi\\Fireside 03.mid") && !mu::OwnPiece(L"C:\\x\\scit-music\\carols\\Winter 03.mid") && !mu::OwnPiece(L""));

        for (const std::wstring& n : shipped) fake::g_len[name(n)] = 20;
        static mu::CarolPlace where;
        h.place = [] { return where; };
        const auto now = [&] { return name(mu::CarolFile(where, mu::kStyleStarlight)); };
        const auto go = [&](mu::CarolPlace p) { where = p; fake::Run(3); };
        cfg.music_source = mu::kCarols;
        fake::g_level = false;
        fake::g_waits = 0;
        go({});
        CHECK(fake::Hears("Starlight Menu - First Star.mid", 0, 3));
        fake::g_level = true;
        go({ true, false, LevelSet::Santa, 8 });
        CHECK(fake::Hears("Starlight 08 - The Giant Trees.mid", 0, 3));
        CHECK(std::fabs(fake::Heard()->vol - 0.5f * 5.6f) < 1e-3f);   // MIDI plays louder than the game's volume says
        const int before2 = fake::g_plays;
        fake::Run(50);   // 20 s long: it goes round, nothing else is started
        CHECK(fake::Hears("Starlight 08 - The Giant Trees.mid", 0, 20) && fake::g_plays == before2);
        for (const mu::CarolPlace& p : { mu::CarolPlace{ true, true, LevelSet::Santa, 8 }, mu::CarolPlace{ true, false, LevelSet::Santa, 9 }, mu::CarolPlace{ true, false, LevelSet::Home, 20 }, mu::CarolPlace{ true, true, LevelSet::Home, 20 },
                                         mu::CarolPlace{ true, false, LevelSet::Advent, 24 }, mu::CarolPlace{ true, true, LevelSet::Advent, 24 }, mu::CarolPlace{ true, false, LevelSet::Rosso, 21 }, mu::CarolPlace{ true, false, LevelSet::Night, 1 } }) {
            go(p);
            CHECK(fake::Hears(now().c_str(), 0, 3));
            // Its hall: an echo with a limiter behind it, on this channel; the ones of channels that are gone are gone too.
            const auto* c2 = fake::Heard();
            int here = 0, lost = 0;
            for (const auto& d : fake::g_dsps) { here += d->on && d->channel == c2; lost += d->on && !d->channel->on; }
            CHECK(here == 2 && lost == 0 && c2->chain.size() == 2 && c2->chain[0]->type == scit::audio::hall::kLimiterType && c2->chain[1]->type == scit::audio::hall::kDspType);
        }
        fake::g_level = false;
        go({});
        CHECK(fake::Hears("Starlight Menu - First Star.mid", 0, 6) && fake::g_waits == 0);
        cfg.music_source = mu::kMidi;   // another soundtrack and back: the player's own files have no hall
        fake::Run(3);
        CHECK(fake::Heard() && fake::Heard()->s->name.rfind("long", 0) == 0 && fake::Heard()->chain.empty() && std::fabs(fake::Heard()->vol - 0.5f * 3.0f) < 1e-3f);
        cfg.music_source = mu::kWinter;
        fake::Run(3);
        CHECK(fake::Hears("Nocturne Menu - First Star.mid", 0, 6));
        cfg.music_source = mu::kClassic;   // and an mp3 after it is back at the game's volume
        fake::Run(3);
        CHECK(fake::Heard() && std::fabs(fake::Heard()->vol - 0.5f) < 1e-3f && fake::Heard()->chain.empty());
        h.place = nullptr;
    }
    cfg = before;
    return 0;
}

// The Definitive edition's installer, on throwaway folders: into the game, into a copy, updated, stopped, removed. (The old games
// themselves can't be here: tests only what happens when they are missing.)
static int DefinitiveInstaller(const std::filesystem::path& root) {
    namespace fs = std::filesystem;
    namespace df = scit::setup::definitive;
    const fs::path game = root / L"def game \u00e9", copy = root / L"new" / L"copy of it";
    for (const wchar_t* f : { L"config.txt", L"data_win32.pak", L"data_assets_win32.pak", L"data_audio_win32.pak", L"data_textures_win32.pak", L"fmod.dll", L"steam_api.dll" }) Put(game / f, "the game's");
    Put(game / L"SantaClausInTrouble.exe", "a stand-in for the game");
    Put(game / L"savegame0000.bin", "save");
    Put(game / L"bin_win32" / L"own.txt", "the player's");
    const auto vanilla = FolderNow(game);
    const std::wstring product = L"Double Trouble Deluxe";
    const std::string one = "MZ one " + std::string(reinterpret_cast<const char*>(product.data()), product.size() * 2), two = one + " two";
    std::atomic<bool> stop{ false };
    std::wstring err;
    double last = 0;
    bool rising = true;
    // The soundtracks for its levels: 45 pieces of each, none of the other mods' levels, and every one is in the source.
    const auto songs = df::Music();
    CHECK(songs.size() == 135);
    for (const auto& [n, name] : songs) CHECK(n >= 0 && n < 279 && scit::setup::Music()[size_t(n)] == name && name.find(L" Home ") == name.npos && name.find(L" Door ") == name.npos && name.find(L"Night") == name.npos);
    const auto run = [&](const fs::path& to, const std::string& dll, const fs::path& old = {}) {
        df::Job j; j.game = game; j.copy = to; j.old = old; j.dll = dll.data(); j.dllSize = dll.size();
        for (const auto& [n, name] : songs) j.music.push_back({ name, "a song", 6 });
        last = 0; err.clear();
        return df::Install(j, stop, [&](double f, const std::wstring&) { rising &= f >= last && f <= 1.0; last = f; }, err);
    };
    // In the game's folder, and out again without a trace; the settings only when asked.
    CHECK(run({}, one) == df::Result::Done && err.empty() && last == 1.0);
    CHECK(df::Inspect(game).installed && !df::Inspect(game).copy && !df::Inspect(game).otherMod && fs::exists(game / songs.front().second) && fs::exists(game / songs.back().second));
    for (const wchar_t* made : { L"santa-rosso.log", L"santa-rosso.old1.log", L"scit-shaders.bin", L"savegame0000.bin.check" }) Put(game / made, "x");
    Put(game / L"santa-rosso-pictures" / L"1.dds", "x");
    Put(game / L"bin_win32" / L"levels" / L"601.lvl", "x");
    Put(game / L"santa-rosso.toml", "mine"); Put(game / L"savegame0000.bin.rosso", "mine");
    CHECK(run({}, two) == df::Result::Done);
    CHECK(df::Uninstall(game, false, err) && fs::exists(game / L"santa-rosso.toml") && fs::exists(game / L"savegame0000.bin.rosso"));
    CHECK(!df::Uninstall(game, false, err));   // it isn't there any more
    CHECK(run({}, one) == df::Result::Done && df::Uninstall(game, true, err) && FolderNow(game) == vanilla);
    // A folder without the old games: said, and nothing left behind, in both places.
    fs::create_directories(root / L"no games");
    CHECK(run({}, one, root / L"no games") == df::Result::Failed && err.find(L"bb.xpk") != err.npos && FolderNow(game) == vanilla);
    CHECK(run(copy, one, root / L"no games") == df::Result::Failed && !fs::exists(copy) && FolderNow(game) == vanilla);
    // Another mod is there: refused in the folder, fine as a copy, which leaves the folder as it is.
    Put(game / L"d3d9.dll", "MZ something else");
    const auto modded = FolderNow(game);
    CHECK(df::Inspect(game).otherMod && run({}, one) == df::Result::Failed && FolderNow(game) == modded);
    CHECK(run(copy, one) == df::Result::Done && FolderNow(game) == modded);
    const df::Look c = df::Inspect(copy);
    CHECK(c.game && c.installed && c.copy && fs::exists(copy / L"steam_appid.txt") && !fs::exists(copy / L"savegame0000.bin") && !fs::exists(copy / L"bin_win32"));
    CHECK(run(copy, two) == df::Result::Done && df::Inspect(copy).copy);   // an update
    Put(copy / L"scit-music" / L"custom" / L"song.mp3", "the player's");
    CHECK(df::Uninstall(copy, true, err) && FolderNow(copy).size() == 3 && fs::exists(copy / L"scit-music" / L"custom" / L"song.mp3"));
    // A folder with something in it, or with a game that isn't setup's copy, is left alone; stopped halfway: nothing left.
    CHECK(run(copy, one) == df::Result::Failed && FolderNow(copy).size() == 3);
    const fs::path other = root / L"other game";
    Put(other / L"SantaClausInTrouble.exe", "a stand-in for the game");
    CHECK(run(other, one) == df::Result::Failed && FolderNow(other).size() == 1);
    stop = true;
    CHECK(run(root / L"stopped", one) == df::Result::Cancelled && !fs::exists(root / L"stopped"));
    stop = false;
    // A list that names files outside the folder can't remove them.
    Put(root / L"outside.txt", "safe");
    CHECK(run(root / L"evil", one) == df::Result::Done);
    { std::ofstream f(root / L"evil" / L"santa-rosso-manifest.txt", std::ios::app | std::ios::binary); f << "..\\outside.txt\r\n" << (root / L"outside.txt").string() << "\r\n"; }
    CHECK(df::Uninstall(root / L"evil", true, err) && fs::exists(root / L"outside.txt") && !fs::exists(root / L"evil"));
    CHECK(rising);
    return 0;
}
static int TestInstaller() {
    namespace fs = std::filesystem;
    namespace st = scit::setup;
    CHECK(scit::core::VersionText("1.0.0-beta.1") == "1.0.0 beta 1" && scit::core::VersionText("1.2.3") == "1.2.3");

    const fs::path root = fs::temp_directory_path() / (L"scit-setup-tests-" + std::to_wstring(GetCurrentProcessId()));
    fs::remove_all(root);
    const fs::path second = root / L"Zweite Bibliothek \u00e9", dir = second / L"steamapps" / L"common" / L"Santa Claus in Trouble";
    const std::string exe = "a stand-in for the game";
    Put(dir / L"SantaClausInTrouble.exe", exe);
    Put(dir / L"savegame0000.bin", "save");
    Put(dir / L"config.txt", "config");
    Put(dir / L"data_win32.pak", "pak");
    Put(dir / L"bin_win32" / L"audio" / L"own.txt", "the game's");
    const auto vanilla = FolderNow(dir);

    // Steam's second library, also with another folder name in the manifest.
    const auto libs = st::ParseLibraryFolders("\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"C:\\\\Program Files (x86)\\\\Steam\"\n\t\t\"label\"\t\t\"\"\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"D:\\\\Games\"\n\t\t\"apps\"\n\t\t{\n\t\t\t\"1431350\"\t\t\"5\"\n\t\t}\n\t}\n}\n");
    CHECK(libs.size() == 2 && libs[0] == fs::path(L"C:\\Program Files (x86)\\Steam") && libs[1] == fs::path(L"D:\\Games"));
    CHECK(st::FindGameIn({ root / L"nothing", second }) == std::vector<fs::path>{ dir });
    Put(root / L"third" / L"steamapps" / L"common" / L"Other Name" / L"SantaClausInTrouble.exe", exe);
    Put(root / L"third" / L"steamapps" / L"appmanifest_1431350.acf", "\"AppState\"\n{\n\t\"installdir\"\t\t\"Other Name\"\n}\n");
    CHECK(st::FindGameIn({ root / L"third" }).size() == 1);

    const std::string dll = "xx SCIT HD Enhanced v-one xx", dll2 = "xx SCIT HD Enhanced v-two, longer xx", lev = "levels one";
    auto files = [&](const std::string& d) { return std::vector<st::File>{ { L"d3d9.dll", d.data(), d.size() }, { L"scit-levels.exe", lev.data(), lev.size() } }; };
    std::wstring err;

    // An unknown version of the game: nothing happens.
    CHECK(!st::Install(dir, files(dll), {}, err) && !err.empty() && FolderNow(dir) == vanilla);
    CHECK(!st::Install(root, files(dll), {}, err));
    st::AcceptExeForTests(scit::core::ComputeFileSha256((dir / L"SantaClausInTrouble.exe").wstring()));

    // Fresh, with each of the three starts; uninstalled completely: file for file as before.
    for (const char* preset : { "Classic", "Classic + looks", "Recommended" }) {
        st::InstallOptions o;
        o.preset = preset;
        err.clear();
        CHECK(st::Install(dir, files(dll), o, err) && err.empty());
        const auto cfg = scit::core::LoadConfigFile((dir / L"scit-enhanced.toml").wstring());
        CHECK(cfg.loaded_from_file && !cfg.had_parse_errors && cfg.config.preset == preset && scit::core::presets::Detect(cfg.config) == scit::core::presets::Find(preset));
        CHECK(cfg.config.gameplay_enabled == (std::string(preset) == "Recommended") && cfg.config.camera_enabled == cfg.config.gameplay_enabled);   // in force from the first start
        const st::Look l = st::Inspect(dir);
        CHECK(l.game && l.knownVersion && l.proxy == st::Proxy::Ours && l.settings && !l.running && l.writable && l.chapters == 12 && l.chaptersReady == 0);
        CHECK(FolderNow(dir).size() == vanilla.size() + 4);   // two programs, the settings, the list
        CHECK(st::Uninstall(dir, true, err) && FolderNow(dir) == vanilla);
    }

    {   // v65: two mods in one set of files, each with its own list and settings; either comes and goes without the other.
        const auto load = [&](const wchar_t* n) { return scit::core::LoadConfigFile((dir / n).wstring()); };
        st::InstallOptions b;
        b.part = st::Part::Blizzard;
        b.preset = "Recommended";   // not asked for by Blizzard: the game itself plays as the original
        CHECK(st::Install(dir, files(dll), b, err) && err.empty());
        st::Look l = st::Inspect(dir);
        CHECK(l.blizzard && !l.platform && l.blizzardSettings && !l.settings && l.proxy == st::Proxy::Ours);
        CHECK(load(L"scit-blizzard.toml").config.preset == "Classic" && !load(L"scit-blizzard.toml").config.gameplay_enabled);
        CHECK(FolderNow(dir).size() == vanilla.size() + 4);
        // The platform mod beside it: its own settings, Blizzard's untouched.
        auto mine = load(L"scit-blizzard.toml").config;
        mine.blizzard_level = 2;
        mine.blizzard_gun_z = -5.f;
        CHECK(scit::core::SaveConfigFileAtomic((dir / L"scit-blizzard.toml").wstring(), mine));
        const std::string blizzardFile = FolderNow(dir)["scit-blizzard.toml"];
        st::InstallOptions p;
        p.preset = "Recommended";
        CHECK(st::Install(dir, files(dll2), p, err));
        l = st::Inspect(dir);
        CHECK(l.blizzard && l.platform && l.settings && load(L"scit-enhanced.toml").config.preset == "Recommended");
        CHECK(FolderNow(dir)["scit-blizzard.toml"] == blizzardFile && FolderNow(dir).size() == vanilla.size() + 6);
        // Blizzard again (an update): both settings files stay as they are.
        const std::string platformFile = FolderNow(dir)["scit-enhanced.toml"];
        CHECK(st::Install(dir, files(dll), b, err) && FolderNow(dir)["scit-blizzard.toml"] == blizzardFile && FolderNow(dir)["scit-enhanced.toml"] == platformFile);
        // The platform mod removed: Blizzard works on (the shared files stay), and its settings are its own.
        CHECK(st::Uninstall(dir, true, err, st::Part::Platform));
        l = st::Inspect(dir);
        CHECK(l.blizzard && !l.platform && !l.settings && l.blizzardSettings && l.proxy == st::Proxy::Ours && FolderNow(dir)["scit-blizzard.toml"] == blizzardFile);
        // And the other way round.
        CHECK(st::Install(dir, files(dll), p, err) && st::Uninstall(dir, false, err, st::Part::Blizzard));
        l = st::Inspect(dir);
        CHECK(!l.blizzard && l.platform && l.settings && l.blizzardSettings && l.proxy == st::Proxy::Ours);   // not asked to delete: its settings wait
        // The last one removed takes everything.
        CHECK(st::Uninstall(dir, true, err, st::Part::Platform) && FolderNow(dir) == vanilla);
        CHECK(st::Install(dir, files(dll), b, err) && st::Uninstall(dir, true, err, st::Part::Blizzard) && FolderNow(dir) == vanilla);
        // Blizzard's own rows, and only those, are what its file adds beside the platform mod.
        scit::core::ModConfig x, y;
        CHECK(x.blizzard_balance==0);
        y.blizzard_balance=1; y.hudSize=1.2f; y.unifiedAudio=true; y.combinedMenu=true;
        y.blizzard_level = 0; y.blizzard_fov = 120.f; y.blizzard_gun_fov = 60.f; y.blizzard_gun_x = 2.f; y.blizzard_left = true; y.santa_speed = 2.f;
        scit::core::CopyBlizzard(x, y);
        CHECK(x.blizzard_balance==1);
        CHECK(x.blizzard_level == 0 && x.blizzard_fov == 120.f && x.blizzard_gun_fov == 60.f && x.blizzard_gun_x == 2.f && x.blizzard_left && x.santa_speed == 1.f);
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(y)).config;
        CHECK(back.blizzard_balance==1); CHECK(back.hudSize==1.2f && back.unifiedAudio && back.combinedMenu);
        {
            namespace view = scit::core::weapon_view;
            CHECK(view::Pick(.5f,1.2f)==1 && view::Pick(.2f,3.1f)==3);
            CHECK(view::Pick(.2f,8.f)<0 && view::Pick(-.1f,2.f)<0 && view::Pick(.5f,.5f)<0);
            for(auto rail:{view::side,view::height,view::distance,view::lens}){
                CHECK(rail.At(-1.f)==rail.low && rail.At(2.f)==rail.high);
                for(int n=0;n<=334;++n){
                    const float position=n/334.f;
                    CHECK(std::abs(rail.Fraction(rail.At(position))-position)<=rail.step/(rail.high-rail.low));
                }
            }
            auto custom=y;
            custom.blizzard_gun_x=10.3f; custom.blizzard_gun_y=-8.7f;
            custom.blizzard_gun_z=18.4f; custom.blizzard_gun_fov=83.5f;
            const auto read=scit::core::ParseConfigToml(scit::core::SerializeConfigToml(custom)).config;
            CHECK(read.blizzard_gun_x==10.3f && read.blizzard_gun_y==-8.7f);
            CHECK(read.blizzard_gun_z==18.4f && read.blizzard_gun_fov==83.5f);
        }
        CHECK(back.blizzard_gun_fov == 60.f && back.blizzard_gun_x == 2.f && back.blizzard_left && back.edition == 0);
        scit::core::ModConfig c;
        c.edition = 2;
        CHECK(scit::core::BlizzardOnly(c) && scit::core::HasBlizzard(c));
        c.edition = 1;
        CHECK(!scit::core::BlizzardOnly(c) && !scit::core::HasBlizzard(c) && scit::core::HasBlizzard(scit::core::ModConfig{}));
    }

    // What the mod writes while playing goes too; settings, records, ghosts and own music stay unless asked.
    CHECK(st::Install(dir, files(dll), {}, err));
    for (const wchar_t* n : { L"scit-enhanced.log", L"scit-enhanced.2.log", L"bin_win32/ui/interface.cui", L"bin_win32/ui/main.ctx", L"bin_win32/levels/601.dat", L"bin_win32/levels/604.lmd",
                              L"bin_win32/levels/random_chapter.txt", L"bin_win32/textures/lmaps_601_00_1a.dds", L"bin_win32/textures/lmaps_604_12.dds", L"bin_win32/hard/25/chapter.txt", L"bin_win32/hard/25/levels/601.dat" }) Put(dir / n, "mod");
    for (const wchar_t* n : { L"scit-records.ini", L"scit-ghosts/hard_1_1_3.ghost", L"scit-my-settings.toml", L"scit-music/custom/song.mp3", L"savegame0000.bin.p2" }) Put(dir / n, "mine");
    Put(dir / L"bin_win32" / L"levels" / L"605.dat", "not ours");
    Put(dir / L"bin_win32" / L"levels" / L"6010.dat", "not ours");
    CHECK(st::Uninstall(dir, false, err));
    auto left = FolderNow(dir);
    CHECK(left.count("scit-records.ini") && left.count("scit-ghosts/hard_1_1_3.ghost") && left.count("scit-enhanced.toml") && left.count("scit-my-settings.toml") && left.count("scit-music/custom/song.mp3"));
    CHECK(left.count("bin_win32/levels/605.dat") && left.count("bin_win32/levels/6010.dat") && !left.count("bin_win32/levels/601.dat") && !left.count("bin_win32/hard") && !left.count("bin_win32/ui") &&
          !left.count("bin_win32/textures") && !left.count("d3d9.dll") && !left.count("scit-enhanced.log") && !left.count("scit-enhanced-manifest.txt"));
    // Installed again: the player's settings are the ones kept.
    Put(dir / L"scit-enhanced.toml", "[Gameplay]\npreset = \"Classic\"\n");
    CHECK(st::Install(dir, files(dll), {}, err) && FolderNow(dir)["scit-enhanced.toml"] == "[Gameplay]\npreset = \"Classic\"\n");

    // The mod's own music comes and goes with it, and what came with older versions goes when it arrives (not while Blizzard is in the same folder);
    // a player's music is added, never replaced, and stays.
    const std::string song = "MThd a carol", piece = "scit-music/carols/Starlight Menu - First Star.mid";
    auto withCarols = files(dll);
    for (const std::wstring& n : st::Music()) withCarols.push_back({ n, song.data(), song.size() });
    CHECK(st::OldMusic().size() == 191);
    for (const std::wstring& n : st::OldMusic()) Put(dir / n, "an old one");
    CHECK(st::Install(dir, files(dll), {}, err) && FolderNow(dir).count("scit-music/carols/Silent Night.mid"));   // nothing new to put there: they stay
    Put(dir / L"scit-blizzard-manifest.txt", "SCIT Blizzard");
    CHECK(st::Install(dir, withCarols, {}, err) && FolderNow(dir)["scit-music/carols/Silent Night.mid"] == "an old one" && FolderNow(dir)[piece] == song);
    fs::remove(dir / L"scit-blizzard-manifest.txt");
    CHECK(st::Install(dir, withCarols, {}, err) && FolderNow(dir)[piece] == song);
    for (const std::wstring& n : st::OldMusic()) CHECK(!fs::exists(dir / n));
    const fs::path from = root / L"my music";
    for (const wchar_t* n : { L"01. M02b.mp3", L"02. Main.MP3", L"03. Menu.mp3", L"cover.jpg", L"inside/not this.mp3" }) Put(from / n, "new");
    Put(dir / L"scit-music" / L"classic" / L"02. Main.mp3", "was here");
    const auto found = st::FindMusic(from);
    st::MusicAdded added;
    CHECK(found.files.size() == 3 && found.menu && st::FindMusic(root / L"nothing").files.empty());
    CHECK(st::AddMusic(dir, found, true, added, err) && added.added == 2 && added.there == 1);
    CHECK(FolderNow(dir)["scit-music/classic/02. Main.mp3"] == "was here" && FolderNow(dir)["scit-music/classic/03. Menu.mp3"] == "new" && !FolderNow(dir).count("scit-music/classic/cover.jpg"));
    Put(dir / L"scit-music" / L"carols" / L"mine.mid", "mine");
    CHECK(st::Uninstall(dir, true, err));
    left = FolderNow(dir);
    CHECK(left.count("scit-music/classic/01. M02b.mp3") && left.count("scit-music/carols/mine.mid") && !left.count(piece));
    fs::remove_all(dir / L"scit-music" / L"classic");
    fs::remove(dir / L"scit-music" / L"carols" / L"mine.mid");
    CHECK(st::Install(dir, withCarols, {}, err) && st::Uninstall(dir, true, err) && !FolderNow(dir).count(piece) && !fs::exists(dir / L"scit-music" / L"carols"));
    // A folder that can't be made: nothing stays behind.
    fs::remove_all(dir / L"scit-music");
    Put(dir / L"scit-music", "a file in the way");
    const auto blocked = FolderNow(dir);
    CHECK(!st::Install(dir, withCarols, {}, err) && FolderNow(dir) == blocked);
    fs::remove(dir / L"scit-music");
    Put(dir / L"scit-music" / L"custom" / L"song.mp3", "mine");
    CHECK(st::Install(dir, files(dll), {}, err));

    // An update: new files, everything else untouched.
    auto before = FolderNow(dir);
    CHECK(st::Install(dir, files(dll2), {}, err));
    auto after = FolderNow(dir);
    CHECK(after["d3d9.dll"] == dll2);
    after["d3d9.dll"] = dll;
    CHECK(after == before);

    // The second file can't be replaced (in use): the first one goes back, nothing is left lying around.
    before = FolderNow(dir);
    HANDLE hold = CreateFileW((dir / L"scit-levels.exe").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    err.clear();
    CHECK(hold != INVALID_HANDLE_VALUE && !st::Install(dir, files(dll), {}, err) && err.find(L"scit-levels.exe") != std::wstring::npos);
    CloseHandle(hold);
    CHECK(FolderNow(dir) == before);
    CHECK(st::Uninstall(dir, true, err));
    fs::remove_all(dir / L"scit-music");
    fs::remove_all(dir / L"bin_win32" / L"levels");
    CHECK(FolderNow(dir) == vanilla);

    // Another mod's d3d9.dll: refused, then set aside, kept through an update, put back at the end.
    Put(dir / L"d3d9.dll", "ReShade");
    const auto other = FolderNow(dir);
    CHECK(st::Inspect(dir).proxy == st::Proxy::Other && !st::Install(dir, files(dll), {}, err) && FolderNow(dir) == other);
    CHECK(st::Uninstall(dir, true, err) && FolderNow(dir) == other);   // not ours: stays
    st::InstallOptions aside;
    aside.setAside = true;
    CHECK(st::Install(dir, files(dll), aside, err) && st::Install(dir, files(dll2), {}, err));
    CHECK(FolderNow(dir)["d3d9.dll.before-scit"] == "ReShade" && st::Inspect(dir).proxy == st::Proxy::Ours);
    CHECK(st::Uninstall(dir, true, err) && FolderNow(dir) == other);

    // Chapters: an old design or a half-written one isn't ready.
    const int id = 61, v = scit::random::HardVersionOf(id);
    const fs::path hard = dir / L"bin_win32" / L"hard" / L"61";
    Put(hard / L"chapter.txt", "seed 1\nhard 61\nversion " + std::to_string(v) + "\n");
    CHECK(!st::ChapterReady(dir, id));
    Put(hard / L"levels" / L"601.dat", "level");
    CHECK(st::ChapterReady(dir, id) && st::MissingChapters(dir).size() == 11);
    Put(hard / L"chapter.txt", "seed 1\nhard 61\nversion " + std::to_string(v + 1) + "\n");
    CHECK(!st::ChapterReady(dir, id) && st::MissingChapters(dir).size() == 12);
    fs::remove_all(dir / L"bin_win32" / L"hard");
    fs::remove(dir / L"d3d9.dll");

    if (!scit::core::kDefinitive) {   // Which levels: the game's own, or Rewrapped's as well; changed later, with everything else as it was.
        namespace ch = scit::core::choices;
        const auto load = [&] { return scit::core::LoadConfigFile((dir / L"scit-enhanced.toml").wstring()).config; };
        for (int start = 0; start < 3; ++start) {
            st::InstallOptions o;
            o.start = start; o.extraLevels = 0;
            CHECK(st::Install(dir, files(dll), o, err));
            const auto k = load();
            CHECK(k.choices_made && ch::AllOriginal(k) == (start < 2) && ch::GetGraphics(k) == (start ? 1 : 0) && !k.extra_levels && !st::Inspect(dir).extraLevels);
            CHECK(scit::core::EvaluateLeaderboardCompatibility(k).leaderboard_compatible == (start < 2));
            CHECK(st::Uninstall(dir, true, err));
        }
        st::InstallOptions o;
        o.start = 2; o.extraLevels = 1;
        CHECK(st::Install(dir, files(dll), o, err) && load().extra_levels);
        auto k = load();
        ch::Set(k, ch::kMoves, 2);
        k.camera_smoothing = 0.2f;
        CHECK(scit::core::SaveConfigFileAtomic((dir / L"scit-enhanced.toml").wstring(), k));
        const auto chapter = [&](int n) {
            Put(dir / L"bin_win32" / L"hard" / std::to_wstring(n) / L"chapter.txt", "seed 1\nhard " + std::to_string(n) + "\nversion " + std::to_string(scit::random::HardVersionOf(n)) + "\n");
            Put(dir / L"bin_win32" / L"hard" / std::to_wstring(n) / L"levels" / L"601.dat", "level");
        };
        const auto rosso = [&] {
            for (int n : { 71, 76 }) chapter(n);
            Put(dir / L"bin_win32" / L"settings" / L"elements.txt", "his");
            Put(dir / L"bin_win32" / L"settings" / L"elements.txt.before-rosso", "somebody's");
            Put(dir / L"bin_win32" / L"assets" / L"carrot.crf", "his");
            Put(dir / L"scit-music" / L"rosso" / L"one.ogg", "his");
            Put(dir / L"bin_win32" / L"scit-rosso.txt", "assets/carrot.crf\nsettings/elements.txt\n../scit-music/rosso/one.ogg\n../../outside.txt\nhard/71/chapter.txt\n");
        };
        Put(root / L"outside.txt", "safe");
        for (int n : { 1, 31, 35, 61 }) chapter(n);   // (1: a Remix of before, no chapter any more)
        rosso();
        Put(dir / L"scit-records.ini", "records");
        Put(dir / L"bin_win32" / L"levels" / L"601.dat", "a copy");
        st::Look l = st::Inspect(dir);
        CHECK(l.extraLevels && l.rosso && l.chaptersReady == 3);
        // Ours out: his stay.
        o.extraLevels = 0;
        CHECK(st::Install(dir, files(dll2), o, err) && st::RemoveLevels(dir, err));
        l = st::Inspect(dir);
        CHECK(!l.extraLevels && l.rosso && l.chaptersReady == 0 && !FolderNow(dir).count("bin_win32/hard/1/levels/601.dat") && FolderNow(dir).count("bin_win32/hard/76/levels/601.dat") && !FolderNow(dir).count("bin_win32/levels/601.dat"));
        CHECK(ch::Get(load(), ch::kMoves) == 2 && std::fabs(load().camera_smoothing - 0.2f) < 1e-4f && FolderNow(dir)["scit-records.ini"] == "records" && FolderNow(dir)["savegame0000.bin"] == "save");
        // An update that says nothing about them leaves it so.
        CHECK(st::Install(dir, files(dll), {}, err) && !st::Inspect(dir).extraLevels);
        // His out, by the list he came with, and what was there before him comes back. Nothing outside is touched.
        CHECK(st::RemoveRosso(dir, err) && !st::Inspect(dir).rosso);
        const auto now = FolderNow(dir);
        CHECK(now.count("bin_win32/settings/elements.txt") && now.at("bin_win32/settings/elements.txt") == "somebody's" && !now.count("bin_win32/assets/carrot.crf") && !now.count("scit-music/rosso/one.ogg") && !now.count("bin_win32/scit-rosso.txt") && !fs::exists(dir / L"bin_win32" / L"hard"));
        CHECK(fs::exists(root / L"outside.txt"));
        CHECK(st::RemoveRosso(dir, err) && st::RemoveLevels(dir, err) && FolderNow(dir) == now);   // nothing there: nothing happens
        fs::remove_all(dir / L"bin_win32" / L"settings");
        // His in, ours back.
        o.extraLevels = 1;
        rosso();
        chapter(31);
        CHECK(st::Install(dir, files(dll), o, err) && st::Inspect(dir).extraLevels && st::Inspect(dir).rosso);
        // Beside Blizzard the level files stay: it plays them too.
        st::InstallOptions b;
        b.part = st::Part::Blizzard;
        CHECK(st::Install(dir, files(dll), b, err) && st::RemoveLevels(dir, err) && st::Inspect(dir).chaptersReady == 1);
        // Blizzard has them only if asked for, wants its own files with them, and leaves them while the other mod is there.
        CHECK(!st::Inspect(dir, st::Part::Blizzard).blizzardLevels && st::Inspect(dir).extraLevels && !st::ChapterReady(dir, 31, st::Part::Blizzard) && st::ChapterReady(dir, 31));
        b.extraLevels = 1;
        CHECK(st::Install(dir, files(dll), b, err) && st::Inspect(dir, st::Part::Blizzard).blizzardLevels && st::Inspect(dir).extraLevels && st::RemoveLevels(dir, err, st::Part::Blizzard) && st::ChapterReady(dir, 31));
        std::ofstream(dir / L"bin_win32" / L"hard" / L"31" / L"chapter.txt", std::ios::app) << "crowd " << scit::random::kCrowdBuilder << "\n";
        CHECK(st::ChapterReady(dir, 31, st::Part::Blizzard) && st::ChapterReady(dir, 31) && st::Inspect(dir, st::Part::Blizzard).chaptersReady == 1);
        // His game isn't in the folder: said in words, nothing changed.
        const auto was = FolderNow(dir);
        std::atomic<bool> go{ false };
        CHECK(!st::HasRosso(root / L"my music") && st::AddRosso(dir, root / L"my music", go, err) == st::Build::Failed && err.find(L"bb.xpk") != std::wstring::npos && FolderNow(dir) == was);
        CHECK(st::Uninstall(dir, true, err, st::Part::Blizzard) && st::Uninstall(dir, true, err) && !fs::exists(dir / L"bin_win32" / L"hard"));
    }
    if (DefinitiveInstaller(root)) return 1;
    fs::remove_all(root);
    std::printf("  installer: install, update, roll back, set aside, uninstall\n");
    return 0;
}

// v42: the game's own order: the fixed steps (Santa, then the physics reaches the platform's last place), then the platform
// moves on by the frame's time, then the picture.
// v60 Long Night: the loot mode's rules, and its levels.
static int TestNight() {
    namespace nr = scit::night::rules;
    namespace sm = scit::shooter::math;
    // Directions: north is yaw 0, east 90; a turn takes the short way.
    CHECK(std::fabs(nr::YawOf({ 0.f, 1.f })) < 0.01f && std::fabs(nr::YawOf({ 1.f, 0.f }) - 90.f) < 0.01f);
    CHECK(std::fabs(nr::TurnTo(170.f, -170.f, 90.f) - (-170.f)) < 0.01f && std::fabs(nr::TurnTo(0.f, 90.f, 30.f) - 30.f) < 0.01f);
    // The swing: what is ahead and near, not what is behind or far; the ring takes everything around.
    CHECK(nr::InArc({ 0, 0 }, 0.f, { 0.f, 2.f }, 3.f, 75.f) && nr::InArc({ 0, 0 }, 0.f, { 1.8f, 1.8f }, 3.f, 75.f));
    CHECK(!nr::InArc({ 0, 0 }, 0.f, { 0.f, -2.f }, 3.f, 75.f) && !nr::InArc({ 0, 0 }, 0.f, { 0.f, 4.f }, 3.f, 75.f));
    CHECK(nr::InArc({ 0, 0 }, 0.f, { 0.f, 3.6f }, 3.f, 75.f, 0.8f) && nr::InArc({ 0, 0 }, 0.f, { 0.f, -2.f }, 6.f, 180.f));
    // The eye is behind him to the south and above, at the distance asked for.
    {
        const sm::V3 e = nr::EyeOf({ 10.f, 6.f, 20.f }, 22.f);
        CHECK(std::fabs(e.x - 10.f) < 1e-4f && e.z < 20.f && e.y > 6.f && std::fabs(sm::Len(sm::Sub(e, { 10.f, 7.f, 20.f })) - 22.f) < 0.01f);
    }
    // Movement: he reaches his speed within a quarter of a second and stands within a quarter of one.
    {
        const sm::Tune t = nr::MoveTune(1.f);
        sm::V2 v;
        for (int i = 0; i < 15; ++i) sm::Step(v, { 0.f, 1.f }, true, false, 6.f, t, 1.f / 60.f);
        CHECK(sm::Len(v) > 0.9f * 1.2f * 6.f && sm::Len(v) <= 1.2f * 6.f + 0.01f);
        for (int i = 0; i < 15; ++i) sm::Step(v, {}, true, false, 6.f, t, 1.f / 60.f);
        CHECK(sm::Len(v) < 0.05f);
    }
    // Things: every one made is whole, says what it is, and comes back from its text as it was.
    {
        sm::Rng rng;
        int byRarity[4] = {};
        for (int i = 0; i < 4000; ++i) {
            const int level = 1 + i % 12;
            const nr::Item it = nr::MakeItem(rng, level, 0, i % 50 == 0);
            ++byRarity[it.rarity];
            bool ok = it.Is() && it.slot < int(nr::Slot::Count) && it.affixes == nr::kLinesOf[it.rarity] && !nr::NameOf(it).empty() && nr::NameOf(it).size() < 56;
            for (int k = 0; k < it.affixes; ++k) {
                ok = ok && it.affix[k].value >= 1 && it.affix[k].value <= nr::StatMost(nr::Stat(it.affix[k].stat), level);
                for (int m = 0; m < k; ++m) ok = ok && it.affix[m].stat != it.affix[k].stat;
            }
            nr::Item back;
            ok = ok && nr::Unpack(nr::Pack(it).c_str(), back) && nr::Pack(back) == nr::Pack(it) && nr::Worth(it) > 0;
            if (!ok) { CHECK(ok); break; }
        }
        CHECK(byRarity[0] > byRarity[1] && byRarity[1] > byRarity[2] && byRarity[2] > byRarity[3] && byRarity[3] > 20);
        nr::Item bad;
        CHECK(!nr::Unpack("", bad) && !nr::Unpack("9 0 1 0 5 0", bad) && !nr::Unpack("0 0 1 0 5 2 1 4", bad) && !nr::Unpack("0 0 0 0 5 0", bad));
        // Luck makes the better kinds likelier, a higher level makes a thing stronger.
        CHECK(nr::RarityOf(0.03f, 0) == nr::Rarity::Rare && nr::RarityOf(0.03f, 100) == nr::Rarity::Fabled && nr::RarityOf(0.99f, 300) == nr::Rarity::Plain);
        sm::Rng a, b;
        CHECK(nr::MakeItem(a, 10, 0, false, 0).power > nr::MakeItem(b, 1, 0, false, 0).power);
    }
    // Santa: levels cost more and more, a level and a better sack make him stronger, the bag holds kBag things.
    {
        nr::Hero h;
        const nr::Stats bare = nr::StatsOf(h);
        CHECK(bare.health == 100 && std::fabs(bare.damage - 20.f) < 0.01f && bare.armour == 0);
        CHECK(nr::XpToNext(2) > nr::XpToNext(1) && nr::Gain(h, nr::XpToNext(1) - 1) == 0 && nr::Gain(h, 1) == 1 && h.level == 2 && h.xp == 0);
        CHECK(nr::Gain(h, 1000000) == nr::kLevelMost - 2 && h.level == nr::kLevelMost && h.xp < nr::XpToNext(h.level));
        h = {};
        nr::Item sack;
        sack.slot = 0; sack.level = 3; sack.power = 40; sack.affixes = 2;
        sack.affix[0] = { uint8_t(nr::Stat::Damage), 50 };
        sack.affix[1] = { uint8_t(nr::Stat::Health), 30 };
        nr::Item coat;
        coat.slot = uint8_t(nr::Slot::Coat); coat.level = 3; coat.power = 12;
        CHECK(nr::Stow(h, sack) == 0 && nr::Stow(h, coat) == 1 && nr::Wear(h, 0) && nr::Wear(h, 1) && !h.bag[0].Is() && !nr::Wear(h, 0));
        const nr::Stats s = nr::StatsOf(h);
        CHECK(std::fabs(s.damage - 60.f) < 0.01f && s.health == 130 && s.armour == 12);
        for (int i = 0; i < nr::kBag; ++i) CHECK(nr::Stow(h, coat) == i);
        CHECK(nr::Stow(h, coat) == -1);
        // A second coat worn: the first comes back into its place.
        nr::Item better = coat;
        better.power = 20;
        h.bag[3] = better;
        CHECK(nr::Wear(h, 3) && h.worn[int(nr::Slot::Coat)].power == 20 && h.bag[3].power == 12);
        // Armour takes a part of a hit, never more than three quarters; a hard hit counts double.
        CHECK(nr::Taken(40, 0, 1) == 40 && nr::Taken(40, 52, 1) == 20 && nr::Taken(40, 100000, 1) == 10 && nr::Taken(1, 100000, 1) == 1);
        sm::Rng rng;
        nr::Stats sure = s;
        sure.crit = 1.f;
        nr::Stats never = s;
        never.crit = 0.f;
        const nr::Blow hard = nr::Strike(sure, nr::Skill::Swing, rng), soft = nr::Strike(never, nr::Skill::Swing, rng);
        CHECK(hard.hard && !soft.hard && hard.damage >= 108 && hard.damage <= 132 && soft.damage >= 54 && soft.damage <= 66);
    }
    // The creatures grow with the place; a brute leaves something far more often.
    CHECK(nr::FoeHealth(100, 1) == 80 && nr::FoeHealth(100, 10) > 3 * nr::FoeHealth(100, 1) && nr::FoeTouch(28, 1) < 28 && nr::FoeTouch(28, 10) > 28);
    CHECK(nr::Drops(0.1f, 0, false) && !nr::Drops(0.2f, 0, false) && nr::Drops(0.6f, 0, true) && nr::FoeXp(100, 2) > nr::FoeXp(100, 1));
    // Every skill has a name and a key, and only the ring and the snowball cost spirit.
    for (int i = 0; i < int(nr::Skill::Count); ++i) CHECK(nr::kSkills[i].name[0] && nr::kSkills[i].key[0] && nr::kSkills[i].cooldown > 0.f);
    CHECK(nr::Def(nr::Skill::Swing).cost == 0 && nr::Def(nr::Skill::Dash).cost == 0 && nr::Def(nr::Skill::Ring).cost > nr::Def(nr::Skill::Throw).cost);

    // Its levels: a chapter of its own that no list shows, four levels, every one can be walked to its exit, crowded.
    namespace sr = scit::random;
    CHECK(sr::IsNight(41) && !sr::IsHome(41) && sr::IsNewHard(41) && sr::HardExists(41) && !sr::HardExists(42) && sr::HardChapterTitle(41) == "Long Night");
    CHECK(sr::HardLevelNames(41) == "The Drift, Frozen Cellars, Howling Wood, The Long Night");
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);
    sr::GameData g;
    std::string err;
    if (!g.Open(dir, err)) { std::printf("  (night: game paks not found, levels skipped)\n"); return 0; }
    levelgen::Chapter built;
    std::vector<sr::BlueprintReport> reports;
    CHECK(sr::BuildBlueprints([&g](const std::string& p, std::string& o) { return g.Read(p, o); }, sr::BlueprintOf(41), built, reports, err));
    CHECK(reports.size() == 4 && built.levels.size() == 4);
    for (size_t i = 0; i < reports.size() && i < built.levels.size(); ++i) {
        const auto& r = reports[i];
        // The only thing the design check may say here: a checkpoint in the middle of a wide room can be walked past.
        for (auto& why : r.problems) if (why.find("can be passed by") == std::string::npos) { std::printf("  night plan %d: %s\n", r.number, why.c_str()); CHECK(false); }
        CHECK(r.creatures >= 40 && r.saves >= 4 && r.length > 200.f && r.presents[0] + r.presents[1] + r.presents[2] == 100);
    }
    return 0;
}

// v54 Blizzard: the shooter mode's rules.
static int TestShooter() {
    {   // Blizzard's medals: from the best times there are, and the two that are written beside them.
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring ini = exe;
        ini = ini.substr(0, ini.find_last_of(L"\\/") + 1) + L"scit-blizzard.ini";
        DeleteFileW(ini.c_str());
        const auto put = [&](const wchar_t* section, const wchar_t* key, const wchar_t* v) { WritePrivateProfileStringW(section, key, v, ini.c_str()); };
        put(L"best_ms", L"1-2-1", L"83500"); put(L"best_ms", L"1-2-3", L"101000"); put(L"experimental_ms", L"2-1-0", L"90000"); put(L"best_ms", L"161-3-2", L"61000");
        put(L"won", L"1-2", L"3"); put(L"won", L"161-3", L"2");
        using scit::shooter::BestsOf;
        const auto a = BestsOf(1, 2), b = BestsOf(2, 1), c = BestsOf(161, 3), none = BestsOf(1, 1);
        CHECK(a.finished && a.hard && a.presents && a.creatures && a.best > 83.4f && a.best < 83.6f);   // Normal is set
        CHECK(b.finished && !b.hard && !b.presents && b.best == 0.f);
        CHECK(c.finished && c.hard && !c.presents && c.creatures && c.best == 0.f);
        CHECK(!none.finished && !none.hard && !none.presents && !none.creatures && none.best == 0.f);
        DeleteFileW(ini.c_str());
    }
    namespace sm = scit::shooter::math;
    namespace vm = scit::shooter::vm;
    const sm::Tune t;
    const float run = 6.f, top = t.run * run, dt = 1.f / 60.f;
    // The view: right raises the yaw, the mouse's "down" lowers the pitch, and it stops short of straight up.
    {
        sm::View v;
        sm::Turn(v, 90.f, 0.f);
        CHECK(std::fabs(sm::Ahead(v).x - 1.f) < 1e-4f && std::fabs(sm::Ahead(v).z) < 1e-4f);
        sm::Turn(v, 0.f, -1000.f);
        CHECK(v.pitch == sm::kPitchLimit && sm::Ahead(v).y > 0.99f);
        sm::Turn(v, 200.f, 2000.f);
        CHECK(v.pitch == -sm::kPitchLimit && v.yaw > -180.f && v.yaw <= 180.f);
        const sm::View w{ 30.f, 20.f };
        const sm::V3 a = sm::Ahead(w), r = sm::Right(w), u = sm::Up(w);
        CHECK(std::fabs(sm::Dot(a, r)) < 1e-4f && std::fabs(sm::Dot(a, u)) < 1e-4f && std::fabs(sm::Len(u) - 1.f) < 1e-4f && u.y > 0.f);
        // "Forward" and "to the right" on the ground are his own forward and right.
        const sm::V2 f = sm::Wish(30.f, 1.f, 0.f), s = sm::Wish(30.f, 0.f, 1.f);
        CHECK(std::fabs(f.x - std::sin(30.f * sm::kDeg)) < 1e-4f && std::fabs(s.x - r.x) < 1e-4f && std::fabs(s.z - r.z) < 1e-4f);
        CHECK(std::fabs(sm::Len(sm::Wish(0.f, 1.f, 1.f)) - 1.f) < 1e-4f);   // a diagonal is no faster
    }
    // On the ground: at full speed within a quarter of a second, never above it, and at rest soon after the key is let go.
    {
        sm::V2 v;
        float at = 0.f;
        for (int i = 0; i < 60 && sm::Len(v) < top * 0.99f; ++i) { sm::Step(v, { 0.f, 1.f }, true, false, run, t, dt); at += dt; }
        CHECK(at < 0.25f && sm::Len(v) <= top + 1e-3f);
        for (int i = 0; i < 120; ++i) sm::Step(v, { 0.f, 1.f }, true, false, run, t, dt);
        CHECK(std::fabs(sm::Len(v) - top) < 0.05f);
        float stop = 0.f;
        for (int i = 0; i < 120 && sm::Len(v) > 0.f; ++i) { sm::Step(v, {}, true, false, run, t, dt); stop += dt; }
        CHECK(sm::Len(v) == 0.f && stop < 0.6f);
        // A turn on the ground takes the speed along at once: no sliding on.
        v = { 0.f, top };
        for (int i = 0; i < 30; ++i) sm::Step(v, { 1.f, 0.f }, true, false, run, t, dt);
        CHECK(v.x > top * 0.95f && std::fabs(v.z) < top * 0.1f);
    }
    // In the air: holding forward adds nothing to a full run, a straight jump keeps its speed, and "back" brakes it (as in
    // the old arena shooters) without ever sending him the other way faster than the air allows.
    {
        sm::V2 v{ 0.f, top };
        for (int i = 0; i < 60; ++i) sm::Step(v, { 0.f, 1.f }, false, false, run, t, dt);
        CHECK(std::fabs(sm::Len(v) - top) < 1e-3f);
        for (int i = 0; i < 60; ++i) sm::Step(v, { 0.f, -1.f }, false, false, run, t, dt);
        CHECK(v.z < 0.f && v.z >= -top - 1e-3f);
        // v58: a jump is aimed in the air. From a standing jump he is at most of a run's speed before he lands (a jump
        // lasts about 0.7 s), a half turn of the key turns his way, and none of it ever makes him faster than he was.
        sm::V2 s;
        for (int i = 0; i < 42; ++i) { sm::Step(s, { 1.f, 0.f }, false, false, run, t, dt); CHECK(sm::Len(s) <= top + 1e-3f); }
        CHECK(s.x > 0.8f * top);
        sm::V2 turn{ 0.f, top };
        for (int i = 0; i < 30; ++i) { sm::Step(turn, { 1.f, 0.f }, false, false, run, t, dt); CHECK(sm::Len(turn) <= top + t.airWish * top + 1e-3f); }
        CHECK(turn.x > 0.5f * top && turn.z < 0.8f * top);
        // Faster than a run (strafe jumps): steering turns him and takes nothing away.
        sm::V2 fast{ 0.f, 1.8f * top };
        sm::Step(fast, { 0.f, 1.f }, false, true, run, t, dt);
        CHECK(std::fabs(sm::Len(fast) - 1.8f * top) < 1e-3f);
    }
    // Strafe jumping: sideways key and a steady turn the same way build speed hop after hop, up to the limit and no further.
    {
        sm::V2 v{ 0.f, top };
        float yaw = 0.f;
        for (int i = 0; i < 60 * 6; ++i) {
            const float speed = sm::Len(v), heading = std::atan2(v.x, v.z) / sm::kDeg;
            // The best angle: the wish a little more than a right angle off the way he goes.
            yaw = heading + std::acos(std::min(1.f, t.airWish * top / std::max(speed, 0.1f))) / sm::kDeg - 90.f + 1.f;
            sm::Step(v, sm::Wish(yaw, 0.f, 1.f), false, true, run, t, dt);
            CHECK(sm::Len(v) <= t.most * run + 1e-3f);
        }
        CHECK(sm::Len(v) > top * 1.5f);
        // Held jump: the landing costs nothing. Let go: the ground takes the extra speed back.
        const float fast = sm::Len(v);
        sm::Step(v, {}, true, true, run, t, dt);
        CHECK(std::fabs(sm::Len(v) - fast) < 1e-3f);
        for (int i = 0; i < 90; ++i) sm::Step(v, sm::Wish(std::atan2(v.x, v.z) / sm::kDeg, 1.f, 0.f), true, false, run, t, dt);
        CHECK(sm::Len(v) < top * 1.05f);
    }
    // A wall: what he really did is his speed afterwards; a free step changes nothing.
    {
        sm::V2 v{ 3.f, 4.f };
        sm::Clip(v, { 3.f * dt, 4.f * dt }, { 3.f * dt, 4.f * dt }, dt);
        CHECK(v.x == 3.f && v.z == 4.f);
        sm::Clip(v, { 3.f * dt, 4.f * dt }, { 3.f * dt, 0.f }, dt);
        CHECK(std::fabs(v.x - 3.f) < 1e-3f && v.z == 0.f);
        // v58: a platform that carries him against his run is no wall: his own speed stays, and what it adds is known.
        v = { 3.f, 4.f };
        sm::Clip(v, { 3.f * dt, 4.f * dt }, { 1.f * dt, 4.f * dt }, dt, false);
        CHECK(v.x == 3.f && v.z == 4.f);
        const sm::V2 carry = sm::Carry({ 3.f * dt, 4.f * dt }, { 1.f * dt, 4.5f * dt }, dt);
        CHECK(std::fabs(carry.x + 2.f) < 1e-3f && std::fabs(carry.z - 0.5f) < 1e-3f);
        CHECK(sm::Len(sm::Carry({}, { 40.f, 0.f }, dt)) == 0.f);                    // a respawn is not a ride
    }
    // Lines and balls.
    {
        CHECK(std::fabs(sm::HitBall({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, 10 }, 1.f) - 9.f) < 1e-4f);
        CHECK(sm::HitBall({ 0, 0, 0 }, { 0, 0, 1 }, { 1.2f, 0, 10 }, 1.f) < 0.f);        // past it
        CHECK(sm::HitBall({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, -10 }, 1.f) < 0.f);          // behind him
        CHECK(sm::HitBall({ 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, 0.5f }, 1.f) == 0.f);        // inside it
        // Every line of a shot stays in its cone, and a shot can be worked out again from the same start.
        const sm::View v{ 40.f, -10.f };
        sm::Rng a, b;
        float widest = 0.f;
        for (int i = 0; i < 500; ++i) {
            const sm::V3 l = sm::Line(v, 5.5f, a), l2 = sm::Line(v, 5.5f, b);
            CHECK(l.x == l2.x && l.y == l2.y && l.z == l2.z && std::fabs(sm::Len(l) - 1.f) < 1e-4f);
            widest = std::max(widest, std::acos(std::min(1.f, sm::Dot(l, sm::Ahead(v)))) / sm::kDeg);
        }
        CHECK(widest <= 5.5f + 1e-2f && widest > 4.f);
        sm::Rng c;
        const sm::V3 exact = sm::Line(v, 0.f, c);
        CHECK(sm::Dot(exact, sm::Ahead(v)) > 0.99999f);
    }
    // The weapons: each has its place, costs what its kind holds, and none is free and endless but the first two.
    for (int g = 0; g < int(sm::Gun::Count); ++g) {
        const sm::GunDef& d = sm::Def(sm::Gun(g));
        CHECK(d.name && d.name[0] && d.interval > 0.03f && d.pellets >= 1 && d.damage > 0 && d.range > 1.f);
        CHECK((d.ammo == sm::Ammo::None) == (g <= int(sm::Gun::Pistol)));
        if (d.ammo != sm::Ammo::None) CHECK(d.perShot >= 1 && sm::kAmmoMost[int(d.ammo)] >= d.perShot * 5);
        CHECK(d.flies == (d.blast > 0.f));
    }
    // Health: armour takes half while it lasts (v114), and neither goes below nothing.
    {
        int h = 100, a = 0;
        sm::Hurt(h, a, 20);
        CHECK(h == 80 && a == 0);
        a = 50;
        sm::Hurt(h, a, 30);
        CHECK(h == 65 && a == 35);
        a = 5;
        sm::Hurt(h, a, 30);
        CHECK(h == 40 && a == 0);
        sm::Hurt(h, a, 500);
        CHECK(h == 0);
    }
    // The creatures' roles: by size and by whether the kind throws; the big one takes most, hits hardest and rarely flinches.
    {
        namespace en = scit::shooter::enemy;
        CHECK(en::RoleOf(20, false) == en::Role::Leaper && en::RoleOf(2, false) == en::Role::Rusher && en::RoleOf(999, false) == en::Role::Rusher);
        CHECK(en::RoleOf(999, true) == en::Role::Thrower && en::RoleOf(367, true) == en::Role::Brute && en::RoleOf(13, false) == en::Role::Brute);
        // v58: three or four touches of the common one end a life on Normal, and a ball or two more.
        CHECK(en::Of(en::Role::Rusher).touch * 4 >= sm::kHealth && en::Of(en::Role::Rusher).touch * 3 < sm::kHealth && sm::kBallDamage * 5 >= sm::kHealth);
        // How they hunt here: further sight and longer throws with every level, never slower than a walk, and on Normal a
        // creature is slower than his run but its lunge is not.
        {
            namespace br = scit::gameplay::brain;
            br::Rules easy, normal, hard;
            en::Rules(easy, 6.f, 0); en::Rules(normal, 6.f, 1); en::Rules(hard, 6.f, 2);
            CHECK(easy.sight < normal.sight && normal.sight < hard.sight && normal.sight >= 2.f * br::SightOf(2));
            CHECK(easy.tossNear > normal.tossNear && normal.tossNear > hard.tossNear && hard.tossNear > 0.f && normal.tossFrom > normal.sight);
            CHECK(normal.Chase(2.f) < t.run * 6.f && normal.Lunge(2.f) > t.run * 6.f && hard.Chase(2.f) > normal.Chase(2.f));
            CHECK(normal.jump && normal.Leash() > 40.f);
            CHECK(br::Rules().tossNear == 0.f);                                     // the platform game's creatures: as they were
            CHECK(en::BackAfter(0) == 0.f && en::BackAfter(2) < en::BackAfter(1));
        }
        const en::Stats &brute = en::Of(en::Role::Brute), &little = en::Of(en::Role::Leaper);
        CHECK(brute.health > 3 * little.health && brute.touch > little.touch && brute.pain < little.pain);
        // v61, the balance. On Normal in the first chapter the pistol needs about a second and a half for the common one
        // (the first play: under a second, and none ever reached him), the brute is a fight of several seconds with it,
        // and every weapon found later is quicker than the pistol at what it is for.
        {
            en::WarningGap gap;
            float samples[24]{}, height=0;
            samples[0]=.2f;
            CHECK(sm::FloorOffset(samples,-7.5f*sm::kDeg,2.f,height) && std::abs(height-.2f)<.001f);
            samples[23]=99.f;
            CHECK(!sm::FloorOffset(samples,-7.5f*sm::kDeg,2.f,height));
            en::PatrolPace patrol;
            CHECK(!patrol.Ready(4.f,false,1) && !patrol.Ready(.6f,true,1));
            CHECK(!patrol.Ready(4.f,false,1) && patrol.Ready(.6f,false,1));
            CHECK(en::ExtraGap(1,1,0) < en::ExtraGap(1,1,2));
            for (const auto role : {en::Role::Rusher,en::Role::Leaper,en::Role::Roller,en::Role::Brute,en::Role::Thrower}) {
                for (bool stuck : {false,true}) {
                    scit::gameplay::brain::Rules rule;
                    en::Rules(rule,6.f,1);
                    en::RoleRules(role,rule);
                    en::Approach(role,rule,stuck);
                    CHECK(rule.toss);
                    CHECK(rule.tossNear == (stuck || role == en::Role::Thrower ? 6.f : role == en::Role::Rusher ? 17.f : 0.f));
                }
            }
            gap.Start(1.);
            CHECK(gap.Busy(1.23) && !gap.Busy(1.25));
            CHECK(en::HealthAt(en::Role::Flyer,5,1)==51);
            CHECK(en::HealthAt(en::Role::Flyer,5,1,true)==40);
            CHECK(en::HealthAt(en::Role::Flyer,5,2,true)==en::HealthAt(en::Role::Flyer,5,2));
            en::HitOn snow{en::Role::Thrower};
            snow.dist=12.f;
            CHECK(en::Dealt(40,{},snow)==20);
            CHECK(en::Dealt(40,{},snow,nullptr,true)==27);
            snow.dist=10.f;
            CHECK(en::Dealt(40,{},snow,nullptr,true)==40);
        }
        CHECK(en::RecoveryFor(en::Role::Rusher,1,25)==8);
        CHECK(en::RecoveryFor(en::Role::Brute,1,26)==9);
        CHECK(en::RecoveryFor(en::Role::Brute,3,10)==0);
        CHECK(en::HealthAt(en::Role::Brute,5,1)==603);
        CHECK(en::HealthAt(en::Role::Rusher,5,1)==216);
        const int rusher = en::HealthAt(en::Role::Rusher, 1, 1), leaper = en::HealthAt(en::Role::Leaper, 1, 1), big = en::HealthAt(en::Role::Brute, 1, 1);
        CHECK(en::TimeToKill(sm::Gun::Pistol, rusher) > 1.2f && en::TimeToKill(sm::Gun::Pistol, rusher) < 2.0f);
        CHECK(en::TimeToKill(sm::Gun::Pistol, big) > 4.5f && en::TimeToKill(sm::Gun::Shotgun, big) < en::TimeToKill(sm::Gun::Pistol, big));
        CHECK(en::TimeToKill(sm::Gun::Shotgun, leaper) == 0.f && en::TimeToKill(sm::Gun::Shotgun, rusher) > 0.f);   // one load for a small one only
        for (sm::Gun g : { sm::Gun::Smg, sm::Gun::Rifle, sm::Gun::Shotgun, sm::Gun::Icicle, sm::Gun::Bauble, sm::Gun::Star })
            CHECK(en::TimeToKill(g, rusher) < en::TimeToKill(sm::Gun::Pistol, rusher));
        // The icicle takes anything but a brute at once in every chapter and on every difficulty; the star doesn't end a brute.
        for (int c = 1; c <= 5; ++c)
            for (int l = 0; l < 3; ++l) {
                CHECK(en::TimeToKill(sm::Gun::Icicle, en::HealthAt(en::Role::Rusher, c, l)) == 0.f);
                CHECK(en::HealthAt(en::Role::Brute, c, 1) > sm::Def(sm::Gun::Star).damage);
                if (c > 1) CHECK(en::HealthAt(en::Role::Rusher, c, l) > en::HealthAt(en::Role::Rusher, c - 1, l));
                if (l > 0) CHECK(en::HealthAt(en::Role::Rusher, c, l) > en::HealthAt(en::Role::Rusher, c, l - 1));
            }
        {   // v78: what each weapon is the answer to, the openings, and the icicle's own distance
            const en::HitOn distant{ en::Role::Thrower, false, false, false, false, false, 20.f }, walking{ en::Role::Thrower, false, true, false, false, false, 5.f };
            bool weak = false;
            const en::HitBy byRifle{ sm::Gun::Rifle }, byIcicle{ sm::Gun::Icicle }, byBurst{ sm::Gun::Bauble, true }, byShotgun{ sm::Gun::Shotgun }, byStab{ sm::Gun::Sack, false, true };
            const en::HitBy byPistol{ sm::Gun::Pistol }, byStar{ sm::Gun::Star, true };
            const en::HitOn bruteHead{ en::Role::Brute, true, false, false, false, false, 30.f };
            CHECK(en::Dealt(100, byRifle, distant) == 50 && en::Dealt(100, byRifle, walking) == 67);          // packed snow, as before
            CHECK(en::Dealt(100, byIcicle, distant, &weak) == 100 && !weak && en::Dealt(100, byIcicle, walking) == 100);   // the icicle goes through it
            CHECK(en::Dealt(100, byBurst, walking, &weak) == 150 && weak);                                    // a burst breaks a snowman
            en::HitOn close = distant; close.dist = 5.f;
            CHECK(en::Dealt(20, byShotgun, close, &weak) == 30 && weak && en::Dealt(20, byShotgun, distant, &weak) == 10 && !weak);
            en::HitOn head = distant; head.head = true;
            CHECK(en::Dealt(100, byRifle, head) == 200 && en::Dealt(100, byIcicle, head) == 300 && en::Dealt(100, byStab, head) == 100);
            en::HitOn rolled{ en::Role::Roller, false, false, true, false, false, 8.f }, uncurled{ en::Role::Roller, false, false, false, true, false, 8.f };
            CHECK(en::Dealt(40, byPistol, rolled, &weak) == 12 && !weak && en::Dealt(350, byIcicle, rolled) == 350);
            CHECK(en::Dealt(100, byStar, rolled, &weak) == 100 && weak && en::Dealt(175, byStab, rolled, &weak) == 175 && weak);
            CHECK(en::Dealt(40, byPistol, uncurled, &weak) == 60 && weak);
            en::HitOn brute{ en::Role::Brute, false, false, false, false, false, 12.f }, back{ en::Role::Brute, false, false, false, true, true, 12.f }, front{ en::Role::Brute, false, false, false, true, false, 12.f };
            CHECK(en::Dealt(100, byRifle, brute, &weak) == 100 && !weak && en::Dealt(100, byIcicle, brute, &weak) == 125 && weak);
            CHECK(en::Dealt(100, byRifle, back, &weak) == 200 && weak && en::Dealt(100, byRifle, front, &weak) == 100 && !weak);
            CHECK(en::Dealt(1, byPistol, rolled) == 1);
            // The icicle: one shot for everything but a brute at every distance, chapter and difficulty, snow and spines
            // or not; a brute's head is one shot from 30 m everywhere, and two in the body are enough on Normal.
            for (int c = 1; c <= 5; ++c)
                for (int l = 0; l <= 3; ++l) {
                    for (en::Role r : { en::Role::Rusher, en::Role::Thrower, en::Role::Leaper, en::Role::Roller, en::Role::Flyer })
                        for (float d : { 3.f, 15.f, 40.f }) CHECK(en::ShotsFor(sm::Gun::Icicle, r, en::HealthAt(r, c, l), d) == 1);
                    CHECK(en::Dealt(sm::AtRange(sm::Def(sm::Gun::Icicle), 30.f), byIcicle, bruteHead) >= en::HealthAt(en::Role::Brute, c, l));
                    if (l <= 1) CHECK(en::ShotsFor(sm::Gun::Icicle, en::Role::Brute, en::HealthAt(en::Role::Brute, c, l), 10.f) <= 2);
                }
            // Beyond 40 m the icicle is quicker than the candy cane rifle at anything; inside 15 m the rifle is quicker at a troll.
            const int troll = en::HealthAt(en::Role::Rusher, 3, 1);
            CHECK(en::TimeFor(sm::Gun::Icicle, en::Role::Rusher, troll, 45.f) < en::TimeFor(sm::Gun::Rifle, en::Role::Rusher, troll, 45.f));
            CHECK(en::ShotsFor(sm::Gun::Rifle, en::Role::Rusher, troll, 60.f) > en::ShotsFor(sm::Gun::Rifle, en::Role::Rusher, troll, 10.f));
            // More icicles to work with: fifteen carried, three in a box.
            CHECK(sm::kAmmoMost[int(sm::Ammo::Icicles)] == 15 && sm::kAmmoDrop[int(sm::Ammo::Icicles)] == 3 && sm::kScopeBack <= 0.5f);
            if (std::getenv("SCIT_TABLE")) {   // the table to read: shots (seconds) per weapon and creature, body shots
                static constexpr en::Role kRoles[6] = { en::Role::Flyer, en::Role::Leaper, en::Role::Thrower, en::Role::Roller, en::Role::Rusher, en::Role::Brute };
                static constexpr const char* kNames[6] = { "raven", "little yeti", "snowman", "hedgehog", "troll", "brute" };
                for (int c : { 1, 3, 5 })
                    for (int l : { 1, 2 }) {
                        std::printf("\nChapter %d, %s: shots (seconds) with body shots\n%-18s", c, l == 1 ? "Normal" : "Hard", "");
                        for (float d : { 5.f, 15.f, 30.f, 60.f }) std::printf("| %-58.0f m", double(d));
                        std::printf("\n%-18s", "");
                        for (int k = 0; k < 4; ++k) for (const char* n : kNames) std::printf("%-11.10s", n);
                        std::printf("\n");
                        for (int g = 1; g < int(sm::Gun::Count); ++g) {
                            std::printf("%-18s", sm::Def(sm::Gun(g)).name);
                            for (float d : { 5.f, 15.f, 30.f, 60.f })
                                for (en::Role r : kRoles) {
                                    if (d > sm::Def(sm::Gun(g)).range) { std::printf("%-11s", "-"); continue; }
                                    char cell[32];
                                    std::snprintf(cell, sizeof cell, "%d (%.1f)", en::ShotsFor(sm::Gun(g), r, en::HealthAt(r, c, l), d), double(en::TimeFor(sm::Gun(g), r, en::HealthAt(r, c, l), d)));
                                    std::printf("%-11s", cell);
                                }
                            std::printf("\n");
                        }
                    }
            }
        }
        // Each has its job: the pistol is the most exact of the quick ones and the slowest of them, the SMG and the shotgun
        // reach no further than a room, the rifle reaches far and costs more a shot.
        CHECK(sm::Def(sm::Gun::Pistol).spread < sm::Def(sm::Gun::Rifle).spread && sm::Def(sm::Gun::Rifle).spread < sm::Def(sm::Gun::Smg).spread);
        CHECK(sm::Def(sm::Gun::Smg).range < 25.f && sm::Def(sm::Gun::Shotgun).range < sm::Def(sm::Gun::Smg).range && sm::Def(sm::Gun::Rifle).range > 60.f);
        CHECK(sm::Def(sm::Gun::Rifle).perShot > sm::Def(sm::Gun::Smg).perShot);
        sm::Rng rng;
        int small_n = 0, brute_n = 0;
        for (int i = 0; i < 2000; ++i) { small_n += en::Pain(en::Role::Leaper, 15, rng); brute_n += en::Pain(en::Role::Brute, 15, rng); }
        CHECK(small_n > 800 && small_n < 1250 && brute_n > 60 && brute_n < 250);
        CHECK(en::Pain(en::Role::Rusher, 150, rng));                                // a hit that hard always shows
        // A burst: all of it close by, less further out, nothing beyond its reach.
        CHECK(en::BlastDamage(110, 0.f, 3.5f) == 110 && en::BlastDamage(110, 1.f, 3.5f) == 110);
        CHECK(en::BlastDamage(110, 2.5f, 3.5f) < 110 && en::BlastDamage(110, 3.4f, 3.5f) >= 27 && en::BlastDamage(110, 3.5f, 3.5f) == 0);
        for (float d = 0.f; d < 3.4f; d += 0.1f) CHECK(en::BlastDamage(110, d + 0.1f, 3.5f) <= en::BlastDamage(110, d, 3.5f));
        // The blast jump: a bauble at his feet throws him higher than any jump and costs a part of his health, never most of it.
        const en::Push at_feet = en::BlastPush(110, 0.7f, 3.5f), distant = en::BlastPush(110, 3.f, 3.5f), none = en::BlastPush(110, 4.f, 3.5f);
        CHECK(at_feet.up > 11.f && at_feet.damage > 10 && at_feet.damage <= 30);
        CHECK(distant.up < at_feet.up && distant.up > 4.f && distant.along < at_feet.along && none.up == 0.f && none.damage == 0);
        // What flies: the bauble falls, the star doesn't; both are quicker than he ever runs.
        CHECK(en::FlightOf(sm::Gun::Bauble).gravity > 0.f && en::FlightOf(sm::Gun::Star).gravity == 0.f);
        CHECK(en::FlightOf(sm::Gun::Bauble).speed > t.most * run && en::FlightOf(sm::Gun::Star).speed > en::FlightOf(sm::Gun::Bauble).speed);
    }
    // What he owns: the sack and the pistol from the start. v61: the other six come with the levels, one about every
    // three, each with the twelfth present found in its level; the presents after it bring ammo for what he has.
    {
        sm::Kit k;
        int armour = 0;
        CHECK(sm::Ready(k, sm::Gun::Sack) && sm::Ready(k, sm::Gun::Pistol) && !sm::Ready(k, sm::Gun::Smg));
        CHECK(sm::NextGun(k, sm::Gun::Pistol, 1) == sm::Gun::Sack && sm::NextGun(k, sm::Gun::Sack, -1) == sm::Gun::Pistol);
        CHECK(sm::BestGun(k) == sm::Gun::Pistol);
        CHECK(sm::LevelIndex(1, 1) == 1 && sm::LevelIndex(2, 3) == 7 && sm::LevelIndex(5, 4) == sm::kLevels && sm::LevelIndex(11, 2) == sm::kLevels);
        {   // v76: a chapter of the mod: a weapon in each of its first six levels, all of them from the seventh on
            int before = 0;
            for (int c = 1; c <= 5; ++c) for (int l = 1; l <= 4; ++l) {
                const int n = (c - 1) * 4 + l;
                sm::Kit k;
                const int given = sm::EnterLevel(k, sm::OwnLevelIndex(c, l));
                CHECK((n <= 11 ? sm::OwnLevelIndex(c, l) > before : sm::OwnLevelIndex(c, l) == sm::kLevels) && given == std::min(n - 1, 6));
                CHECK((sm::Hidden(k) != sm::Gun::Count) == (n <= 6));
                before = sm::OwnLevelIndex(c, l);
            }
            // and what a creature takes: never more than a clip of the rifle for the common one, a brute no more than 16 loads of the pistol's worth
            for (int c = 1; c <= 5; ++c) for (int lv = 0; lv <= 3; ++lv) {
                namespace en = scit::shooter::enemy;
                CHECK(en::HealthAt(en::Role::Rusher, c, lv) <= 10 * sm::Def(sm::Gun::Rifle).damage);
                CHECK(en::HealthAt(en::Role::Brute, c, lv) <= 800);
                if (lv) CHECK(en::HealthAt(en::Role::Brute, c, lv) > en::HealthAt(en::Role::Brute, c, lv - 1));
            }
        }
        // The whole first level: a hundred presents and no new weapon (the first play had four in its first minute).
        CHECK(sm::EnterLevel(k, 1) == 0 && sm::Hidden(k) == sm::Gun::Count);
        for (int i = 0; i < 100; ++i) CHECK(sm::FindPresent(k, armour).gun == sm::Gun::Count);
        for (int g = 2; g < int(sm::Gun::Count); ++g) CHECK(!k.have[g]);
        CHECK(armour == 100 && k.ammo[int(sm::Ammo::Pellets)] == 0);                // nothing for what he hasn't got
        // The second holds the SMG: it lies in the world (v63: no present ever holds a weapon), and comes with its first ammo.
        CHECK(sm::EnterLevel(k, 2) == 0 && sm::Hidden(k) == sm::Gun::Smg);
        for (int i = 0; i < 20; ++i) CHECK(sm::FindPresent(k, armour).gun == sm::Gun::Count);
        CHECK(!k.have[int(sm::Gun::Smg)]);
        sm::Give(k, sm::Gun::Smg);
        k.presents = 0;
        CHECK(sm::Ready(k, sm::Gun::Smg) && k.ammo[int(sm::Ammo::Pellets)] == sm::kAmmoWith[int(sm::Ammo::Pellets)]);
        CHECK(sm::Hidden(k) == sm::Gun::Count);
        sm::Found f = sm::FindPresent(k, armour);
        CHECK(f.gun == sm::Gun::Count && f.ammo && k.ammo[int(sm::Ammo::Pellets)] == sm::kAmmoWith[int(sm::Ammo::Pellets)] + sm::kAmmoFound[int(sm::Ammo::Pellets)]);
        CHECK(k.ammo[int(sm::Ammo::Shells)] == 0);
        CHECK(sm::BestGun(k) == sm::Gun::Smg && sm::NextGun(k, sm::Gun::Pistol, 1) == sm::Gun::Smg);
        k.ammo[int(sm::Ammo::Pellets)] = 0;
        CHECK(!sm::Ready(k, sm::Gun::Smg) && sm::NextGun(k, sm::Gun::Pistol, 1) == sm::Gun::Sack && sm::BestGun(k) == sm::Gun::Pistol);
        // A weapon left behind (he took the exit without it) is his when the next level begins. v63: one in each of the
        // first levels.
        CHECK(sm::EnterLevel(k, 3) == 0 && sm::Hidden(k) == sm::Gun::Shotgun);
        CHECK(sm::EnterLevel(k, 4) == 1 && sm::Hidden(k) == sm::Gun::Rifle && k.have[int(sm::Gun::Shotgun)] && k.ammo[int(sm::Ammo::Shells)] == sm::kAmmoWith[int(sm::Ammo::Shells)]);
        // A start further on has what the levels before held, and nothing of what comes later.
        sm::Kit late;
        CHECK(sm::EnterLevel(late, 11) == 4 && late.have[int(sm::Gun::Icicle)] && !late.have[int(sm::Gun::Bauble)] && sm::Hidden(late) == sm::Gun::Bauble);
        // The whole game: every weapon in its turn, never two in one level, the last before the last chapter is over.
        sm::Kit all;
        int owned = 2, a2 = 0;
        for (int l = 1; l <= sm::kLevels; ++l) {
            sm::EnterLevel(all, l);
            if (l == 1 || l == 5) CHECK(sm::Hidden(all) == sm::Gun::Count);
            if (const sm::Gun h = sm::Hidden(all); h != sm::Gun::Count) sm::Give(all, h);   // he picks it up
            for (int i = 0; i < 100; ++i) sm::FindPresent(all, a2);
            int now = 0;
            for (int g = 0; g < int(sm::Gun::Count); ++g) now += all.have[g];
            CHECK(now - owned <= 1);
            if (l == 1) CHECK(now == 2);
            if (l == 4) CHECK(now == 5);          // the whole first chapter: SMG, shotgun, rifle
            if (l == 8) CHECK(now == 6);
            owned = now;
        }
        CHECK(owned == int(sm::Gun::Count) && sm::kUnlocks[5].level <= 17);
        // What a level's presents hold: less than a full store of any kind but the pellets, and never more than the most.
        sm::Kit full;
        sm::EnterLevel(full, sm::kLevels);
        for (int a = 1; a < int(sm::Ammo::Count); ++a) full.ammo[a] = 0;
        for (int i = 0; i < 100; ++i) sm::FindPresent(full, a2);
        // (v62: the presents give a little; most comes from the creatures.)
        CHECK(full.ammo[int(sm::Ammo::Pellets)] == 100 && full.ammo[int(sm::Ammo::Shells)] == 12 && full.ammo[int(sm::Ammo::Icicles)] == 6);
        CHECK(full.ammo[int(sm::Ammo::Baubles)] == 5 && full.ammo[int(sm::Ammo::Stars)] == 2);
        for (int i = 0; i < 400; ++i) sm::FindPresent(full, a2);
        for (int a = 1; a < int(sm::Ammo::Count); ++a) CHECK(full.ammo[a] == sm::kAmmoMost[a]);
        CHECK(a2 == sm::kArmourMost);
        // A step of the mod that has only the first weapons built hands out no later one.
        sm::Kit early;
        CHECK(sm::EnterLevel(early, sm::kLevels, int(sm::Gun::Shotgun)) == 3 && early.have[int(sm::Gun::Shotgun)] && early.have[int(sm::Gun::Rifle)] && !early.have[int(sm::Gun::Icicle)]);
    }
    // v62: how the weapons handle.
    {
        namespace en = scit::shooter::enemy;
        // Clips: a shot comes out of the clip, the clip is filled from the store, and without the setting it is as before.
        sm::Kit k;
        k.clips = true;
        sm::EnterLevel(k, 8);                                   // SMG, shotgun, rifle
        for (int g = 0; g < int(sm::Gun::Count); ++g) if (k.have[g]) sm::Load(k, sm::Gun(g));
        CHECK(k.clip[int(sm::Gun::Pistol)] == sm::FeelOf(sm::Gun::Pistol).clip && sm::Stored(k, sm::Gun::Pistol) < 0);
        const int pellets = k.ammo[int(sm::Ammo::Pellets)];
        CHECK(k.clip[int(sm::Gun::Smg)] == 30 && pellets == 2 * sm::kAmmoWith[int(sm::Ammo::Pellets)] - 30 - 2 * 25 && k.clip[int(sm::Gun::Rifle)] == 25);   // each came with its ammo, and loaded
        for (int i = 0; i < 30; ++i) CHECK(sm::Spend(k, sm::Gun::Smg));
        CHECK(!sm::Spend(k, sm::Gun::Smg) && !sm::CanFire(k, sm::Gun::Smg) && k.ammo[int(sm::Ammo::Pellets)] == pellets);   // the store is untouched by shots
        CHECK(sm::CanReload(k, sm::Gun::Smg) && sm::Ready(k, sm::Gun::Smg));
        k.ammo[int(sm::Ammo::Pellets)] = 7;
        CHECK(sm::Load(k, sm::Gun::Smg) == 7 && k.clip[int(sm::Gun::Smg)] == 7 && k.ammo[int(sm::Ammo::Pellets)] == 0 && !sm::CanReload(k, sm::Gun::Smg));
        k.ammo[int(sm::Ammo::Pellets)] = 5;
        k.clip[int(sm::Gun::Rifle)] = 0;
        CHECK(sm::Load(k, sm::Gun::Rifle) == 2 && k.ammo[int(sm::Ammo::Pellets)] == 1);                                       // two pellets a shot
        for (int i = 0; i < 12; ++i) CHECK(sm::Spend(k, sm::Gun::Pistol));
        CHECK(!sm::CanFire(k, sm::Gun::Pistol) && sm::Load(k, sm::Gun::Pistol) == 12);                                        // its store never ends
        CHECK(!sm::Clipped(k, sm::Gun::Sack) && sm::Spend(k, sm::Gun::Sack) && !sm::CanReload(k, sm::Gun::Sack));
        sm::Kit plain;
        sm::EnterLevel(plain, 3);
        const int before = plain.ammo[int(sm::Ammo::Pellets)];
        CHECK(!sm::Clipped(plain, sm::Gun::Smg) && sm::Spend(plain, sm::Gun::Smg) && plain.ammo[int(sm::Ammo::Pellets)] == before - 1 && !sm::CanReload(plain, sm::Gun::Smg));
        for (int g = 0; g < int(sm::Gun::Count); ++g) {
            const sm::Feel& f = sm::FeelOf(sm::Gun(g));
            CHECK(f.weight <= 1.f && f.weight >= 0.95f && f.head >= 1.f);                     // "just a tad slow"
            if (g > int(sm::Gun::Sack)) CHECK(f.clip >= 1 && f.reload > 1.f && f.reload < 3.5f);
            if (g > 0) CHECK(f.weight <= sm::FeelOf(sm::Gun(g - 1)).weight);
        }
        // Aim: the first shot standing is the most exact there is, the run and the air open it, and so does a spray.
        for (sm::Gun g : { sm::Gun::Pistol, sm::Gun::Smg, sm::Gun::Rifle }) {
            const float still = sm::Spread(g, 0.f, false, 0, false);
            CHECK(still == sm::Def(g).spread && sm::Spread(g, 1.f, false, 0, false) > still && sm::Spread(g, 1.f, true, 0, false) > sm::Spread(g, 1.f, false, 0, false));
            CHECK(sm::Spread(g, 0.f, false, 6, false) > still && sm::Spread(g, 0.f, false, 500, false) <= still + sm::FeelOf(g).sprayMost + 1e-4f);
        }
        // The rifle is the exact one standing and the worst on the run; the SMG the other way round.
        CHECK(sm::Spread(sm::Gun::Rifle, 0.f, false, 0, false) < sm::Spread(sm::Gun::Smg, 0.f, false, 0, false));
        CHECK(sm::Spread(sm::Gun::Rifle, 1.f, false, 0, false) > sm::Spread(sm::Gun::Smg, 1.f, false, 0, false));
        // The icicle rifle: exact only behind its scope and standing.
        CHECK(sm::Spread(sm::Gun::Icicle, 0.f, false, 0, true) == 0.f && sm::Spread(sm::Gun::Icicle, 0.f, false, 0, false) >= sm::kHipSpread);
        // v78: behind the scope a walk costs little (it was up to 5 degrees: every shot on the move missed).
        CHECK(sm::Spread(sm::Gun::Icicle, 1.f, false, 0, true) > 0.5f && sm::Spread(sm::Gun::Icicle, 1.f, false, 0, true) < 1.5f && sm::kHipSpread <= 2.f);
        // A spray is the same spray for a moment after the last shot, then it is forgotten shot by shot.
        CHECK(sm::SprayAfter(8, 0.1f) == 8 && sm::SprayAfter(8, sm::kSprayHold + 0.01f) == 7 && sm::SprayAfter(8, 2.f) == 0 && sm::SprayAfter(0, 0.f) == 0);
        // The pattern: the same every time, little and straight at first, then it climbs and goes to both sides.
        float up = 0.f, left = 0.f, right = 0.f;
        for (int i = 0; i < 25; ++i) {
            const sm::Punch a = sm::Recoil(sm::Gun::Rifle, i), b = sm::Recoil(sm::Gun::Rifle, i);
            CHECK(a.up == b.up && a.side == b.side && a.up > 0.f);
            if (i < 2) CHECK(a.side == 0.f && a.up < sm::FeelOf(sm::Gun::Rifle).up);
            up += a.up; left = std::min(left, a.side); right = std::max(right, a.side);
        }
        CHECK(up > sm::kPunchMost && left < -0.3f && right > 0.3f);
        CHECK(sm::Recoil(sm::Gun::Smg, 10).up < sm::Recoil(sm::Gun::Rifle, 10).up);
        // The scope: two steps, each a smaller share of the view; the game's number for it shrinks with it.
        CHECK(sm::kZoom[0] == 1.f && sm::kZoom[1] < 0.5f && sm::kZoom[2] < sm::kZoom[1]);
        CHECK(std::fabs(sm::ZoomFov(140.f, 0) - 140.f) < 1e-3f && sm::ZoomFov(140.f, 1) < 70.f && sm::ZoomFov(140.f, 2) < sm::ZoomFov(140.f, 1) && sm::ZoomFov(140.f, 2) > 8.f);
        // It wanders most when it has just come up, and on the move; standing a second later it is nearly still.
        const auto reach = [](float since, float move) { float m = 0.f; for (float t = 0.f; t < 12.f; t += 0.05f) m = std::max(m, sm::Len(sm::Sway(since, move, t))); return m; };
        CHECK(reach(0.f, 0.f) > 1.f && reach(1.5f, 0.f) < 0.25f && reach(1.5f, 1.f) > 0.4f);
        CHECK(reach(0.35f, 0.f) < 0.2f && reach(1.5f, 1.f) < 1.f);   // v78: steady a third of a second after it is up; a walk costs little
        // Head shots: double for the aimed weapons, so the rifle needs half the shots.
        CHECK(sm::FeelOf(sm::Gun::Rifle).head == 2.f && sm::FeelOf(sm::Gun::Sack).head == 1.f && sm::FeelOf(sm::Gun::Star).head == 1.f);
        // What a creature leaves: about every second one a box, a brute always and double; of what he is shortest of, never
        // of what he has no weapon for, and nothing when he is full.
        sm::Kit d;
        sm::EnterLevel(d, 5);                                   // SMG and shotgun
        d.ammo[int(sm::Ammo::Pellets)] = 150; d.ammo[int(sm::Ammo::Shells)] = 2;
        CHECK(sm::Drop(d, 0.9f, 0.f, false).kind == sm::Ammo::None && sm::Drop(d, 0.1f, 0.f, false).kind == sm::Ammo::Shells);
        CHECK(sm::Drop(d, 0.9f, 0.f, true).count == 2 * sm::Drop(d, 0.1f, 0.f, false).count);
        d.ammo[int(sm::Ammo::Shells)] = sm::kAmmoMost[int(sm::Ammo::Shells)];
        CHECK(sm::Drop(d, 0.1f, 0.f, false).kind == sm::Ammo::Pellets);
        d.ammo[int(sm::Ammo::Pellets)] = sm::kAmmoMost[int(sm::Ammo::Pellets)];
        CHECK(sm::Drop(d, 0.1f, 0.f, true).kind == sm::Ammo::None);
        sm::Kit none;
        CHECK(sm::Drop(none, 0.f, 0.f, true).kind == sm::Ammo::None);                // only the sack and the pistol: nothing to fill
        for (float pick = 0.f; pick <= 1.f; pick += 0.1f) { const sm::Ammo a = sm::Drop(d, 0.f, pick, true).kind; CHECK(a == sm::Ammo::None); }
        // v63: where the weapon lies: on the way to the first checkpoint, between two presents of the row that leads there.
        {
            const sm::V3 cps[2] = { { 200, 0, 0 }, { 60, 1, 0 } };
            const sm::V3 row[6] = { { 10, 1, 0 }, { 48, 1, 0 }, { 51, 1, 0 }, { 54, 1, 0 }, { 66, 1, 0 }, { 55, 9, 0 } };   // one behind it, one on a roof
            sm::Placed p = sm::PlaceWeapon({ 0, 0, 0 }, cps, 2, row, 6);
            CHECK(p.ok && p.how == 1 && std::fabs(p.at.x - 52.5f) < 1e-3f && p.at.y == 1.f);
            p = sm::PlaceWeapon({ 0, 0, 0 }, cps, 2, row, 1);                       // no presents near: at the checkpoint itself
            CHECK(p.ok && p.how == 2 && p.at.x == 60.f);
            p = sm::PlaceWeapon({ 0, 0, 0 }, cps, 0, row, 6);                       // no checkpoint: some 35 m in
            CHECK(p.ok && p.how == 3 && p.at.x > 40.f && p.at.x < 56.f);
            CHECK(!sm::PlaceWeapon({ 0, 0, 0 }, cps, 0, row, 0).ok);               // nothing at all: handed over
        }
        // The weapon no longer comes with a present where it lies in the world.
        sm::Kit w;
        int arm = 0;
        sm::EnterLevel(w, 2);
        for (int i = 0; i < 100; ++i) CHECK(sm::FindPresent(w, arm).gun == sm::Gun::Count);
        CHECK(!w.have[int(sm::Gun::Smg)] && sm::Hidden(w) == sm::Gun::Smg);
        sm::Give(w, sm::Gun::Smg);
        CHECK(w.have[int(sm::Gun::Smg)] && sm::Hidden(w) == sm::Gun::Count);
        // The creatures' jobs: a rusher never throws, a leaper leaps further and sooner and never charges, a brute is slow,
        // stays on its floor and charges from far. They take turns and come round his sides, and don't give up at once.
        namespace br = scit::gameplay::brain;
        br::Rules base;
        en::Rules(base, 6.f, 1);
        base.toss = base.jump = true;
        base.rush = 1;
        br::Rules alone = base;
        CHECK(alone.attackers == br::Rules().attackers && alone.flank == 0.f && alone.commit == 0.f);   // Long Night's: as it was
        en::Squad(base, 1);
        CHECK(base.attackers == 3 && base.flank > 2.f && base.commit >= 4.f);
        br::Rules r = base, l = base, b = base;
        en::RoleRules(en::Role::Rusher, r); en::RoleRules(en::Role::Leaper, l); en::RoleRules(en::Role::Brute, b);
        CHECK(!r.toss && r.tossNear == 0.f && r.jump && r.rush == base.rush);
        CHECK(!l.toss && l.jump && l.rush == 0 && l.leapFar > base.leapFar && l.leapRest < base.leapRest && l.lungeLen > base.lungeLen);
        CHECK(!b.toss && !b.jump && b.rush >= 2 && b.Chase(2.f) < r.Chase(2.f) * 0.7f && b.rushFrom > base.rushFrom);
        // v63: the hedgehog is no small troll: it rolls at him from far, nearly straight, and is all spines while it rolls.
        CHECK(en::RoleOf(1, false) == en::Role::Roller && en::RoleOf(366, false) == en::Role::Rusher && en::RoleOf(9, false) == en::Role::Flyer && en::RoleOf(398, false) == en::Role::Flyer);
        br::Rules h = base;
        en::RoleRules(en::Role::Roller, h);
        CHECK(!h.toss && !h.jump && h.rush == 3 && h.rushFrom > b.rushFrom && h.rushTurn < base.rushTurn * 0.5f);
        CHECK(en::Rolled(40) == 12 && en::Rolled(1) == 1 && en::Rolled(350) < 140);
        CHECK(en::Of(en::Role::Roller).health == en::Of(en::Role::Rusher).health && en::Of(en::Role::Flyer).touch == en::Of(en::Role::Rusher).touch);   // Long Night's numbers stand
        // The ravens: one shot of anything brings one down, in every chapter but not on Hard's last ones with the SMG.
        CHECK(en::HealthAt(en::Role::Flyer, 1, 1) <= sm::Def(sm::Gun::Pistol).damage && en::HealthAt(en::Role::Flyer, 5, 2) <= 2 * sm::Def(sm::Gun::Pistol).damage);
        // A dive: from its place down to him at the half, out to a side on the way, and back exactly to its place.
        const sm::V3 from{ 10, 12, 0 }, to{ 0, 1.6f, 0 };
        const sm::V3 d0 = en::DiveAt(from, to, 0.f), dh = en::DiveAt(from, to, 0.5f), d1 = en::DiveAt(from, to, 1.f), dq = en::DiveAt(from, to, 0.25f);
        CHECK(sm::Len(sm::Sub(d0, from)) < 1e-3f && sm::Len(sm::Sub(d1, from)) < 1e-3f && sm::Len(sm::Sub(dh, to)) < 1e-3f);
        CHECK(std::fabs(dq.z) > 1.5f && dq.y < from.y && dq.y > to.y);
        float lastY = from.y;
        for (float u = 0.02f; u <= 0.5f; u += 0.02f) { const float y = en::DiveAt(from, to, u).y; CHECK(y <= lastY + 1e-4f); lastY = y; }   // down all the way, never back up
        CHECK(en::DiveTime(5.f) >= 1.4f && en::DiveTime(20.f) > en::DiveTime(10.f) && en::DiveTime(100.f) <= 3.2f);
        CHECK(en::DivesAtOnce(0) == 1 && en::DivesAtOnce(2) == 3);
        // Forward swoop path: starts and ends at `from`, hits `to` at 0.5, continues FORWARD past `to` after 0.5 (never whips backward).
        const sm::V3 sw0 = en::SwoopAt(from, to, 0.f, 1.f), swh = en::SwoopAt(from, to, 0.5f, 1.f), sw1 = en::SwoopAt(from, to, 1.f, 1.f);
        CHECK(sm::Len(sm::Sub(sw0, from)) < 1e-3f && sm::Len(sm::Sub(sw1, from)) < 1e-3f && sm::Len(sm::Sub(swh, to)) < 1e-3f);
        const sm::V3 swPast = en::SwoopAt(from, to, 0.55f, 1.f);
        CHECK(swPast.x < to.x);   // moving forward past Santa (-x) during pull-up
        // Both wing sides mirror cleanly.
        const sm::V3 swL = en::SwoopAt(from, to, 0.72f, 1.f), swR = en::SwoopAt(from, to, 0.72f, -1.f);
        CHECK(std::fabs(swL.z + swR.z) < 1e-3f && std::fabs(swL.z) > 1.f);
        // RavenYaw matches engine convention (180 - atan2(dx, dz)) and TurnYaw takes the shortest wrapped arc.
        CHECK(std::fabs(en::RavenYaw({ 0.f, 0.f, 1.f }) - 180.f) < 1e-2f);
        CHECK(std::fabs(en::RavenYaw({ 1.f, 0.f, 0.f }) - 90.f) < 1e-2f);
        CHECK(std::fabs(en::TurnYaw(350.f, 10.f, 15.f) - 5.f) < 1e-2f);
        CHECK(std::fabs(en::TurnYaw(10.f, 350.f, 15.f) - 355.f) < 1e-2f);
    }
    // v61: the new motions. Every weapon takes its own time to come up, the heavy ones longest; all the way up, looked
    // over, knocked by a hit, shaken by an empty click or (the sack) stopped on what it met, it is still in the picture.
    {
        CHECK(vm::DrawTime(sm::Gun::Pistol) < vm::DrawTime(sm::Gun::Smg) && vm::DrawTime(sm::Gun::Smg) < vm::DrawTime(sm::Gun::Shotgun));
        CHECK(vm::DrawTime(sm::Gun::Shotgun) < vm::DrawTime(sm::Gun::Star) && vm::DrawTime(sm::Gun::Star) < 0.9f && vm::DrawTime(sm::Gun::Pistol) >= 0.15f);
        for (int g = 0; g < int(sm::Gun::Count); ++g) {
            float rest[3], mz[3], last = -10.f;
            vm::Muzzle(sm::Gun(g), {}, {}, rest);
            for (int i = 0; i <= 20; ++i) {                 // on the way up: it rises, and ends where it rests
                vm::Anim a;
                a.raise = float(i) / 20.f;
                vm::Muzzle(sm::Gun(g), a, {}, mz);
                CHECK(std::isfinite(mz[0]) && std::isfinite(mz[1]) && std::isfinite(mz[2]));
                if (i == 0) last = mz[1];
                // v64: it goes a little past its place and settles back; the knife turns over in his hand on the way.
                if (g != int(sm::Gun::Sack)) { if (!(mz[1] >= last - 0.16f)) std::printf("  weapon %d at %d/20 of the way up: %.3f after %.3f\n", g, i, mz[1], last); CHECK(mz[1] >= last - 0.16f); }   // (a long barrel's mouth settles back further)
                last = std::max(last, mz[1]);
            }
            CHECK(std::fabs(mz[0] - rest[0]) < 1e-4f && std::fabs(mz[1] - rest[1]) < 1e-4f && std::fabs(mz[2] - rest[2]) < 1e-4f);
            vm::Anim acts[5];
            acts[0].inspect = 0.30f; acts[1].hurt = 1.f; acts[2].dry = 0.03f; acts[3].shot = 0.2f; acts[3].struck = true; acts[4].inspect = 0.999f;   // v64: looked over when asked
            for (int k = 0; k < 5; ++k) {
                vm::Muzzle(sm::Gun(g), acts[k], {}, mz);
                if ((k != 3 || g != int(sm::Gun::Sack)) && k != 0) {  // the knife's slash goes right across the picture: checked below; looked over, a long one's mouth may leave it
                    if (!(mz[2] > 0.3f && mz[2] < 2.0f && mz[0] > -0.30f && mz[0] < 0.45f && mz[1] > -0.6f && mz[1] < 0.35f)) std::printf("  weapon %d, act %d: muzzle %.3f %.3f %.3f\n", g, k, mz[0], mz[1], mz[2]);
                    CHECK(mz[2] > 0.3f && mz[2] < 2.0f && mz[0] > -0.30f && mz[0] < 0.45f && mz[1] > -0.6f && mz[1] < 0.35f);
                }
                if (k == 4) CHECK(std::fabs(mz[0] - rest[0]) < 1e-4f && std::fabs(mz[1] - rest[1]) < 1e-4f);   // the look is over: as at rest
                else if (k < 3) CHECK(std::fabs(mz[0] - rest[0]) + std::fabs(mz[1] - rest[1]) > 1e-3f);          // ... and each of the others shows
            }
        }
        // The sack's three swings differ, and one that met something is behind one that didn't, by the stop.
        float s0[3], s1[3], s2[3], met[3];
        vm::Anim sw;
        sw.shot = 0.2f;
        sw.shots = 0; vm::Muzzle(sm::Gun::Sack, sw, {}, s0);
        sw.shots = 1; vm::Muzzle(sm::Gun::Sack, sw, {}, s1);
        sw.stab = true; vm::Muzzle(sm::Gun::Sack, sw, {}, s2);   // v64: the knife: two slashes and the hard one
        sw.stab = false; sw.shots = 0; sw.struck = true; vm::Muzzle(sm::Gun::Sack, sw, {}, met);
        // v64: it comes up past its place and settles; his left hand goes to the clip in a reload and away while he looks
        // the weapon over, and is where it belongs otherwise; the clip leaves and is back before the reload is over.
        {
            float rest[3], over[3];
            vm::Muzzle(sm::Gun::Pistol, {}, {}, rest);
            vm::Anim up; up.raise = 0.85f;
            vm::Muzzle(sm::Gun::Pistol, up, {}, over);
            CHECK(over[1] > rest[1] + 0.002f);
            for (int g = 1; g < int(sm::Gun::Count); ++g) {
                vm::Anim a;
                vm::M34 m = vm::LeftHand(sm::Gun(g), a);
                if (g == int(sm::Gun::Pistol)) CHECK(m.r[1][3] < -0.3f);   // v66: held in one hand: the other is down, out of the picture
                else CHECK(std::fabs(m.r[0][3]) + std::fabs(m.r[1][3]) + std::fabs(m.r[2][3]) < 1e-6f);
                a.inspect = 0.5f;
                m = vm::LeftHand(sm::Gun(g), a);
                CHECK(m.r[1][3] < -0.25f);
                a = {}; a.raise = 0.2f;
                CHECK(vm::LeftHand(sm::Gun(g), a).r[1][3] < -0.1f);   // it arrives after the weapon
                CHECK(vm::InspectTime(sm::Gun(g)) > 2.f && vm::InspectTime(sm::Gun(g)) < 5.f);
            }
        }
        CHECK(std::fabs(s0[0] - s1[0]) + std::fabs(s0[1] - s1[1]) > 0.02f && std::fabs(s0[0] - s2[0]) + std::fabs(s0[1] - s2[1]) > 0.02f);
        CHECK(std::fabs(s0[0] - met[0]) + std::fabs(s0[1] - met[1]) + std::fabs(s0[2] - met[2]) > 1e-3f);
    }
    // The weapon in the hand: in front of the eye, on its own side of the picture, inside the lens' near and far ends,
    // and still there in every moment of its motion; the flash only right after a shot.
    for (int g = 0; g < int(sm::Gun::Count); ++g) {
        vm::Anim moments[6];
        moments[1].shot = 0.02f;
        moments[2].shot = 0.06f;
        moments[3].bob = 2.f; moments[3].bobAmount = 1.f; moments[3].swayX = -1.f; moments[3].swayY = 1.f;
        moments[4].fall = -1.f; moments[4].land = 1.f;
        moments[5].raise = 0.f;
        for (int m = 0; m < 6; ++m) {
            vm::Drawn d;
            vm::Build(sm::Gun(g), moments[m], {}, d);
            CHECK(!d.v.empty() && d.ix.size() % 3 == 0 && d.glowFrom % 3 == 0 && d.glowFrom <= d.ix.size() && d.v.size() < 65000);
            if (g < int(sm::Gun::Bauble))   // (v65: the launcher and the star cannon of the second look have lit parts of their own)
                CHECK((d.glowFrom < d.ix.size()) == ((m == 1 || m == 2) && g != int(sm::Gun::Sack)));   // the flash, then sparks and smoke
            for (uint16_t i : d.ix) CHECK(i < d.v.size());
            float mz[3];
            vm::Muzzle(sm::Gun(g), moments[m], {}, mz);
            if (m == 5) { CHECK(mz[1] < -0.3f); continue; }   // put away: below the picture
            const float top = g == int(sm::Gun::Sack) ? 0.3f : 0.09f;   // (v65: the long shotgun of the second look)   // the sack is swung from over his shoulder; a heavy kick lifts a mouth to the eye's height
            if (!(mz[2] > 0.4f && mz[2] < 1.9f && mz[0] > -0.02f && mz[0] < 0.3f && mz[1] < top)) std::printf("  weapon %d, moment %d: muzzle %.3f %.3f %.3f\n", g, m, mz[0], mz[1], mz[2]);
            CHECK(mz[2] > 0.4f && mz[2] < 1.9f && mz[0] > -0.02f && mz[0] < 0.3f && mz[1] < top);
            int behind = 0;
            for (const vm::Vtx& v : d.v) {
                behind += v.p[2] < vm::kNear;
                CHECK(v.p[2] < vm::kFar);
                CHECK(std::fabs(v.n[0] * v.n[0] + v.n[1] * v.n[1] + v.n[2] * v.n[2] - 1.f) < 1e-2f);
            }
            CHECK(behind < int(d.v.size()) / 4);   // only the far end of the sleeve may reach behind the lens
        }
        // In the middle of the picture when asked.
        float mid[3];
        vm::Look centre;
        centre.centre = true;
        vm::Muzzle(sm::Gun(g), {}, centre, mid);
        if (g != int(sm::Gun::Sack)) CHECK(std::fabs(mid[0]) < 0.02f);   // (v64: the knife has no mouth and is held with its blade turned in)
    }
    const int oldLook = vm::LookNow();
    vm::SetLook(2);
    {
        const auto gun=sm::Gun::Icicle;
        const auto& rifle=vm::Weapon(gun);
        // Tip, muzzle effect and tracer share the same point. No floating trim
        // or snow-globe pieces may rotate in front of the eyepiece.
        float tip=-1.f, shaft=-1.f;
        for(const auto& part:rifle.parts) if(!part.arm && !part.glow && !part.ix.empty()) {
            CHECK(part.id!=vm::kDetail && part.id!=vm::kTrim);
            for(const auto& v:part.v) {
                if(part.id==vm::kFixed) tip=std::max(tip,v.p[2]);
                if(part.id==vm::kSlide) shaft=std::max(shaft,v.p[2]);
            }
        }
        CHECK(std::abs(tip-rifle.muzzle[2])<.0001f);
        for(int frame=0;frame<=60;++frame) {
            vm::Anim a;
            a.shot=.30f+frame*.01f;
            const auto m=vm::PartMove(gun,vm::kSlide,a);
            const float y=rifle.slideAxis[1];
            CHECK(std::abs(y*m.r[0][1]+m.r[0][3])<1e-5f);
            CHECK(std::abs(y*m.r[1][1]+m.r[1][3]-y)<1e-5f);
            CHECK(shaft+m.r[2][3]>0.f);
            if(m.r[2][3]<-.0001f) CHECK(std::abs(m.r[0][0]-std::cos(rifle.slideTurn*sm::kDeg))<.0001f);
            if(frame==27) CHECK(std::abs(m.r[2][3]+rifle.slideBack)<.0001f);
            if(!frame || frame==60) CHECK(std::abs(m.r[2][3])<.0001f && m.r[0][0]>.9999f);
        }
    }
    {
        const auto gun=sm::Gun::Pistol;
        const auto grip=vm::LeftHand(gun,{});
        CHECK(std::abs(grip.r[1][3])<.1f);
        vm::Anim anim;
        anim.inspect=.5f;
        CHECK(vm::LeftHand(gun,anim).r[1][3]<-.25f);
        anim.inspect=-1.f;
        for(float time:{0.f,.9999f}){
            anim.reload=time;
            const auto hand=vm::LeftHand(gun,anim);
            for(int j=0;j<3;++j) for(int k=0;k<4;++k)
                CHECK(std::abs(hand.r[j][k]-grip.r[j][k])<.001f);
        }
    }
    for (int gun=0; gun<int(sm::Gun::Count); ++gun) {
        vm::Anim action;
        action.shot = .04f;
        action.shots = 1;
        vm::Drawn pose;
        vm::Build(sm::Gun(gun),action,{},pose);
        CHECK(!pose.v.empty() && pose.v.size() < 60000);
        for (auto index : pose.ix) CHECK(index < pose.v.size());
        for (const auto& v : pose.v)
            CHECK(std::isfinite(v.p[0]) && std::isfinite(v.p[1]) && std::isfinite(v.p[2]));
        // The launcher's flash used to write into a discarded part before
        // its smoke appeared. Exercise both sides of the smoke threshold.
        for (float age : {.01f,.031f,.225f,.45f}) {
            action.shot = age;
            action.dash = .6f;
            action.strafe = -.8f;
            size_t last = 0;
            for (float amount : {0.f,.55f,1.f}) {
                vm::Look look;
                look.flash = amount;
                vm::Build(sm::Gun(gun),action,look,pose);
                CHECK(pose.v.size() < 65000 && pose.ix.size() >= last);
                for (auto index : pose.ix) CHECK(index < pose.v.size());
                if (gun == int(sm::Gun::Bauble) && age < .03f && amount > 0)
                    CHECK(pose.ix.size() - pose.glowFrom > 90);
                last = pose.ix.size();
            }
        }
        vm::Look quiet;
        quiet.bobScale = 0.f;
        const auto a = vm::Rig(sm::Gun(gun), action, quiet);
        action.dash = action.strafe = 0;
        action.slide = 1.f;
        const auto b = vm::Rig(sm::Gun(gun), action, quiet);
        for (int row=0;row<3;++row) for(int col=0;col<4;++col)
            CHECK(std::abs(a.r[row][col]-b.r[row][col])<.00001f);
    }
    for(const auto gun:{sm::Gun::Bauble,sm::Gun::Star}) {
        const auto& model=vm::Weapon(gun);
        float lip=-1.f;
        for(const auto& p:model.parts)
            if(!p.arm && p.id==vm::kFixed)
                for(const auto& v:p.v) lip=std::max(lip,v.p[2]);
        CHECK(std::abs(lip-model.muzzle[2])<.0001f);
        // The rotating drum and dial must stay centred on the bore.
        for(float t:{0.f,.13f,.32f,.65f,1.f}) {
            vm::Anim a;
            a.shot=t; a.shots=1; a.time=t;
            const auto m=vm::PartMove(gun,vm::kTrim,a);
            const float y=model.muzzle[1];
            CHECK(std::abs(m.r[0][1]*y+m.r[0][3])<1e-5f);
            CHECK(std::abs(m.r[1][1]*y+m.r[1][3]-y)<1e-5f);
        }
        // The solid round survives every effects setting and has thickness
        // along the flight axis. Trails and debris occupy different depths.
        for(bool impact:{false,true}) for(float t:{0.f,.025f,.12f,.34f,.36f}) {
            size_t last=0;
            for(float amount:{.25f,.55f,1.f}) {
                vm::Drawn d;
                vm::LauncherFx fx{gun,{0,0,24},{.12f,-.10f,.4f},gun==sm::Gun::Star?0.f:16.f,
                                  impact?sm::Def(gun).blast:0.f};
                vm::BuildLauncherFx(fx,vm::Move(0,0,6),t,amount,d);
                vm::Finish(d);
                if(impact && t>=vm::kLauncherBlastTime) { CHECK(d.ix.empty()); continue; }
                CHECK(d.glowFrom>0 && d.glowFrom<d.ix.size());
                CHECK(d.ix.size()>=last && d.v.size()<4000);
                last=d.ix.size();
                for(auto index:d.ix) CHECK(index<d.v.size());
                for(const auto& v:d.v) for(int k=0;k<3;++k)
                    CHECK(std::isfinite(v.p[k]) && std::isfinite(v.n[k]));
                if(t==.12f) {
                    float lo=100,hi=-100;
                    for(size_t i=0;i<d.glowFrom;++i) {
                        const float z=d.v[d.ix[i]].p[2];
                        lo=std::min(lo,z); hi=std::max(hi,z);
                    }
                    CHECK(hi-lo>(impact?.65f:.12f));
                    if(!impact && amount==1.f) {
                        float tail=6.f;
                        for(size_t i=d.glowFrom;i<d.ix.size();++i) tail=std::min(tail,d.v[d.ix[i]].p[2]);
                        CHECK(tail<4.5f);
                        // With trails disabled, the solid 3D round stays intact without far-trailing ribbon vertices.
                        vm::Drawn noTrail;
                        vm::LauncherFx cleanFx=fx;
                        cleanFx.showTrails=false;
                        vm::BuildLauncherFx(cleanFx,vm::Move(0,0,6),t,amount,noTrail);
                        vm::Finish(noTrail);
                        CHECK(noTrail.glowFrom==d.glowFrom);
                        CHECK(noTrail.ix.size()<d.ix.size());
                        float cleanTail=6.f;
                        for(size_t i=noTrail.glowFrom;i<noTrail.ix.size();++i) cleanTail=std::min(cleanTail,noTrail.v[noTrail.ix[i]].p[2]);
                        CHECK(cleanTail>5.5f);
                    }
                }
            }
        }
    }
    for(int kind=24;kind<=27;++kind) {
        vm::Drawn trail;
        vm::BuildFx(kind,vm::Move(0,0,5),.75f,trail,45.f);
        vm::Finish(trail);
        CHECK(!trail.ix.empty() && trail.glowFrom<trail.ix.size());
        for (auto index:trail.ix) CHECK(index<trail.v.size());
        for (const auto& v:trail.v)
            CHECK(std::isfinite(v.p[0]) && std::isfinite(v.p[1]) && std::isfinite(v.p[2]));
    }
    // v107: the Icicle Rifle's bolt, in every style: his left hand leaves the wood, holds the knob all the way up, back, home and
    // down, and is back where it was; never a jump, never two left hands, and a shot out of the scope is done with it in time.
    for (int look : { 1, 2, 3, 4 }) {
        vm::SetLook(look);
        const auto gun = sm::Gun::Icicle;
        const auto& mo = vm::Weapon(gun);
        CHECK(mo.hasGloves && mo.slideBack > .04f && mo.knob[0] < -.02f);
        int spare = 0;
        size_t weapon = 0, extra = 0;
        for (const auto& p : mo.parts) { if (p.id >= vm::kFeed) { ++spare; CHECK(p.arm && p.hand == 1); extra = std::max(extra, p.v.size()); } else weapon += p.v.size(); }
        CHECK(spare == 6 && extra > 500);
        const auto dist = [](const float a[3], const float b[3]) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); };
        const auto put = [](const vm::M34& m, const float p[3], float o[3]) { for (int k = 0; k < 3; ++k) o[k] = m.r[k][0] * p[0] + m.r[k][1] * p[1] + m.r[k][2] * p[2] + m.r[k][3]; };
        vm::Anim rest; rest.shot = 5.f;
        const vm::M34 idle = vm::LeftHand(gun, rest);
        for (int j = 0; j < 3; ++j) for (int k = 0; k < 4; ++k) CHECK(std::fabs(idle.r[j][k] - (j == k ? 1.f : 0.f)) < .05f);
        vm::Drawn still, now;
        vm::Build(gun, rest, {}, still);
        struct Way { int kind; float from, to, hold0, hold1; } ways[] = { { 0, 0.f, 1.25f, .34f, .85f }, { 1, 0.f, .70f, .12f, .43f }, { 2, 0.f, .9999f, .670f, .842f }, { 3, 0.f, .9999f, .10f, .69f } };
        for (const Way& way : ways) {
            const auto at = [&](float t) { vm::Anim a; a.shot = 5.f; a.shots = 3; if (way.kind == 2) a.reload = t; else if (way.kind == 3) a.raise = t; else { a.shot = t; a.quick = way.kind == 1; } return a; };
            float before[3] = {}, most = 0.f, apart0 = -1.f, apart1 = -1.f, back = 0.f;
            for (int n = 0; n <= 500; ++n) {
                const float t = way.from + (way.to - way.from) * float(n) / 500.f;
                const vm::Anim a = at(t);
                float palm[3], knob[3], in[3];
                vm::Palm(gun, a, {}, palm);
                const vm::M34 bolt = vm::PartMove(gun, vm::kSlide, a);
                float own[3] = { mo.knob[0], mo.knob[1], mo.knob[2] };
                put(bolt, own, in);
                put(vm::Rig(gun, a, {}), in, knob);
                back = std::max(back, mo.knob[2] - in[2]);
                if (n && way.kind != 3) most = std::max(most, dist(palm, before));   // (coming up he brings the whole rifle)
                std::copy_n(palm, 3, before);
                if (t >= way.hold0 && t <= way.hold1) {      // held: as far from the ball at every moment (his wrist gives a little)
                    const float d = dist(palm, knob);
                    apart0 = apart0 < 0.f ? d : std::min(apart0, d); apart1 = std::max(apart1, d);
                }
                if (n % 20 == 0) {
                    vm::Build(gun, a, {}, now);
                    bool fine = !now.v.empty();
                    for (const auto& v : now.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2] + v.n[0] + v.n[1] + v.n[2]);
                    CHECK(fine && now.v.size() < weapon + extra + 6000);
                }
            }
            std::printf("  bolt look %d way %d: step %.4f, palm to knob %.4f..%.4f, back %.4f\n", look, way.kind, double(most), double(apart0), double(apart1), double(back));
            CHECK(most < .030f && apart1 < .075f && apart1 - apart0 < .012f && back > mo.slideBack * .95f * .9f);
        }
        vm::Anim end; end.shot = 1.09f;                // done: both the bolt and his hand
        const vm::M34 h = vm::LeftHand(gun, end), b = vm::PartMove(gun, vm::kSlide, end);
        for (int j = 0; j < 3; ++j) CHECK(std::fabs(h.r[j][3] - idle.r[j][3]) < 1e-3f && std::fabs(b.r[j][3]) < 1e-4f && std::fabs(b.r[j][j] - 1.f) < 1e-4f);
        end.quick = true; end.shot = sm::kScopeBack - .05f;
        const vm::M34 q = vm::PartMove(gun, vm::kSlide, end);
        for (int j = 0; j < 3; ++j) CHECK(std::fabs(q.r[j][3]) < 1e-4f);
        CHECK(sm::Def(gun).interval > 1.09f);
        vm::Build(gun, rest, {}, now);
        CHECK(now.v.size() == still.v.size());
    }
    {   // v107: every weapon has its own voices: warm, about as loud as each other to an ear, and there whenever a move is heard; so has a hit (v108).
        namespace voice = scit::shooter::voice;
        namespace sfx = scit::shooter::sfx;
        std::vector<std::vector<int16_t>> made; made.resize(voice::kCount);
        for (int g = 0; g < voice::kSets; ++g)
            for (int s = 0; s < voice::kSlots; ++s) made[size_t(voice::Number(g, s))] = voice::Make(g, s);
        size_t bytes = 0;
        for (int g = 0; g < voice::kSets; ++g) {
            for (int s = 0; s < voice::kSlots; ++s) {
                const auto& pcm = made[size_t(voice::Number(g, s))];
                if (s < voice::Dry) CHECK(!pcm.empty());
                if (g > 0 && s == voice::Dry) CHECK(!pcm.empty());
                if (g == voice::kMarks) CHECK(pcm.empty() == (s > voice::Dry));
                CHECK(voice::Lead(g, s) >= 0.f && voice::Lead(g, s) < .15f && (voice::Lead(g, s) == 0.f || !pcm.empty()));
                if (pcm.empty()) continue;
                bytes += pcm.size() * 2;
                CHECK(pcm.size() % 2 == 0 && pcm.size() / 2 > size_t(voice::kStored / 20) && pcm.size() / 2 < size_t(voice::kStored * 3));
                int peak = 0;
                std::vector<float> x(pcm.size() / 2);
                double all = 0, high = 0;
                float lp = 0.f, lp2 = 0.f;
                const float k = 1.f - std::exp(-6.2831853f * 4000.f / float(voice::kStored));
                for (size_t i = 0; i < x.size(); ++i) {
                    peak = std::max({ peak, std::abs(int(pcm[i * 2])), std::abs(int(pcm[i * 2 + 1])) });
                    const float v = (float(pcm[i * 2]) + float(pcm[i * 2 + 1])) / 65536.f;
                    x[i] = v;
                    lp += k * (v - lp); const float h1 = v - lp; lp2 += k * (h1 - lp2); const float h2 = h1 - lp2;
                    all += double(v) * v; high += double(h2) * h2;
                }
                CHECK(peak > 600 && peak <= 32000 && all > 0 && high < .06 * all);
                CHECK(std::abs(int(pcm[pcm.size() - 1])) < 200 && std::abs(int(pcm[pcm.size() - 2])) < 200);
                {   // as an ear finds it: the shots together, the hits just as loud, the small things well below
                    std::vector<float> two(pcm.size() * 2);   // (the measure is made for twice the rate)
                    for (size_t i = 0; i < pcm.size() / 2; ++i) for (int c = 0; c < 2; ++c) {
                        const float a = float(pcm[i * 2 + size_t(c)]) / 32768.f, b = i + 1 < pcm.size() / 2 ? float(pcm[i * 2 + 2 + size_t(c)]) / 32768.f : 0.f;
                        two[i * 4 + size_t(c)] = a; two[i * 4 + 2 + size_t(c)] = (a + b) * .5f;
                    }
                    const float loud = voice::Loud(two, 2);
                    const bool shot = s < voice::kShots || s == voice::Blast || g == voice::kMarks;
                    if (!(loud > (shot && g ? -18.6f : -24.f) && loud < (shot && g ? -13.f : -19.f))) std::printf("  voice %d %d: %.1f dB\n", g, s, double(loud));
                    CHECK(shot && g ? loud > -18.6f && loud < -13.f : loud > -24.f && loud < -19.f);
                }
            }
            for (int s = 1; s < voice::kShots; ++s) CHECK(made[size_t(voice::Number(g, s))] != made[size_t(voice::Number(g, 0))]);
        }
        std::printf("  voices: %.1f MB\n", double(bytes) / 1048576.0);
        CHECK(bytes < 5u * 1048576u);
        for (int look : { 1, 2, 3, 4 }) {
            vm::SetLook(look);
            for (int g = 0; g < voice::kGuns; ++g) {
                const auto gun = sm::Gun(g);
                const auto check = [&](std::span<const vm::LoadSound> list, float most) {
                    for (size_t i = 0; i < list.size(); ++i) CHECK(list[i].t > 0.f && list[i].t <= most && (i == 0 || list[i].t > list[i - 1].t) && list[i].what > voice::Dry && list[i].what < voice::Stab && !made[size_t(voice::Number(g, list[i].what))].empty());
                };
                check(vm::LoadCues(gun), .9999f);
                check(vm::DrawCues(gun), 1.f);
                check(vm::WorkCues(gun, false), sm::Def(gun).interval);
                if (gun == sm::Gun::Icicle) check(vm::WorkCues(gun, true), sm::kScopeBack);   // (nothing else has a scope)
                CHECK(g == 0 || vm::LoadCues(gun).size() >= 2);
                CHECK((vm::WorkCues(gun, false).size() > 0) == (gun == sm::Gun::Shotgun || gun == sm::Gun::Icicle));
                const auto all = scit::shooter::Rehearsal(gun);   // the menu's sample: the whole of it, in order
                CHECK(all.size() >= 3 && all.back().t < 12.0);
                for (size_t i = 0; i < all.size(); ++i)
                    CHECK(all[i].t >= 0.0 && (i == 0 || all[i].t >= all[i - 1].t) && all[i].volume > 0.f && !made[size_t(voice::Number(g, all[i].slot))].empty());
            }
        }
        for (int s : { 0, 1, 2, 3, 9 }) {             // v110: Festive (0) and nonsense are Detailed (2) now; the others stay as they were chosen
            const auto r = scit::core::ParseConfigToml("[Gameplay]\nblizzard_style = " + std::to_string(s) + "\nblizzard_rim = false\n");
            CHECK(!r.had_parse_errors && r.warnings.empty() && r.config.blizzard_style == (s == 1 || s == 3 ? s : 2));
            CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(r.config)).config.blizzard_style == r.config.blizzard_style);
            CHECK(scit::core::SerializeConfigToml(r.config).find("blizzard_rim") == std::string::npos);
        }
        CHECK(scit::core::ModConfig{}.blizzard_style == 2);
        const auto old = scit::core::ParseConfigToml("[Gameplay]\nblizzard_tone = 1\n");   // a file from before: nothing to warn of
        CHECK(!old.had_parse_errors && old.warnings.empty() && scit::core::SerializeConfigToml(old.config).find("blizzard_tone") == std::string::npos);
        CHECK(!sfx::Voice(-1, 0) && !sfx::Voice(1, voice::kSlots) && !sfx::Voice(voice::kSets, 0));
    }
    {   // v108: the ceiling: what fits goes through untouched (2 ms later), what does not is never above it, and nothing jumps.
        namespace sfx = scit::shooter::sfx;
        for (int ways : { 1, 2, 8 }) {
            const int rate = 48000, n = rate;
            std::vector<float> in(size_t(n * ways)), out(in.size());
            for (int pass = 0; pass < 2; ++pass) {
                for (int i = 0; i < n; ++i) for (int c = 0; c < ways; ++c)
                    in[size_t(i * ways + c)] = (pass ? .5f + 1.9f * std::pow(std::max(0.f, std::sin(float(i) * .0013f)), 4.f) : .95f) * std::sin(float(i) * .031f + float(c));
                sfx::Ceiling top;
                top.Reset(ways, rate);
                for (int at = 0; at < n; at += 480) top.Run(&in[size_t(at * ways)], &out[size_t(at * ways)], 480);
                float most = 0.f, off = 0.f, step = 0.f;
                for (int i = 0; i < n; ++i) for (int c = 0; c < ways; ++c) {
                    const float v = out[size_t(i * ways + c)];
                    most = std::max(most, std::fabs(v));
                    if (i >= top.Late()) off = std::max(off, std::fabs(v - in[size_t((i - top.Late()) * ways + c)]));
                    if (i > top.Late()) step = std::max(step, std::fabs(v - out[size_t((i - 1) * ways + c)]));   // (it begins in the middle of a wave)
                }
                std::printf("  ceiling %d ways, pass %d: most %.3f, step %.3f, off %.6f\n", ways, pass, double(most), double(step), double(off));
                CHECK(pass ? most <= sfx::Ceiling::kMost + 1e-4f && most > .9f && step < .08f : off < 1e-6f);
            }
            sfx::Ceiling top;                          // in place, silence, and nonsense in it
            top.Reset(ways, rate);
            std::fill(in.begin(), in.end(), 3.f); in[0] = std::numeric_limits<float>::quiet_NaN();
            top.Run(in.data(), in.data(), 4800);
            CHECK(std::all_of(in.begin(), in.begin() + 4800 * ways, [](float v) { return std::isfinite(v) && std::fabs(v) <= sfx::Ceiling::kMost + 1e-4f; }));
            top.Run(nullptr, in.data(), 4800);
            CHECK(std::all_of(in.begin() + 4000 * ways, in.begin() + 4800 * ways, [](float v) { return v == 0.f; }));
        }
    }
    // The candy cane's spin clears the closed fingers.
    {
        vm::SetLook(2);
        vm::Anim spin;
        spin.flourish = 0.45f; spin.trick = 2;
        const auto cane = vm::PartMove(sm::Gun::Sack, vm::kClip, spin);
        CHECK(std::fabs(cane.r[0][3]) > 0.02f);
    }
    {   // v100: the Original style: its own models with the Festive measures, few triangles, only its own surfaces
        namespace art = scit::shooter::art;
        CHECK(art::Count() > 20 && art::Count() <= scit::shooter::paint::kArtCount);
        std::vector<uint32_t> px;
        uint32_t w = 0, h = 0;
        for (int mat : { art::kFelt, art::kFur, art::kRedCloth }) CHECK(art::Pixels(mat, px, w, h) && w == 256 && h == 256 && px.size() == 65536);
        CHECK(!art::Pixels(scit::shooter::paint::kFrostMark, px, w, h) && !art::Pixels(scit::shooter::paint::kArt + art::Count(), px, w, h));
        CHECK(!art::Is(scit::shooter::paint::kCloth) && !art::Is(scit::shooter::paint::kFrostMark) && art::Is(art::kFelt));
        static constexpr int kMoves[8][3] = { { vm::kClip, vm::kDetail, -1 }, { vm::kSlide, vm::kClip, vm::kDetail }, { vm::kClip, vm::kTrim, vm::kSlide }, { vm::kSlide, vm::kClip, vm::kDetail },
                                              { vm::kSlide, -1, -1 }, { vm::kSlide, vm::kClip, -1 }, { vm::kTrim, vm::kDetail, -1 }, { vm::kTrim, vm::kDetail, -1 } };
        size_t rich[8] = {};
        for (int look : { 3, 4 }) for (int i = 0; i < int(sm::Gun::Count); ++i) {   // v110: 4 is the look without the decoration
            vm::SetLook(2);
            const vm::RigData festive = vm::Weapon(sm::Gun(i));
            vm::SetLook(3);
            const vm::Model* const full = &vm::Weapon(sm::Gun(i));
            vm::SetLook(look);
            const vm::Model& mo = vm::Weapon(sm::Gun(i));
            CHECK(mo.plain && mo.ink);
            for (int k = 0; k < 3; ++k) CHECK(mo.muzzle[k] == festive.muzzle[k] && mo.clip[k] == festive.clip[k] && mo.wrist[0][k] == festive.wrist[0][k]);
            size_t tris = 0;
            float front = -1.f;
            for (const auto& p : mo.parts) {
                if (p.glow) continue;
                CHECK(art::Is(p.mat) && p.mat < scit::shooter::paint::kArt + art::Count());
                for (auto ix : p.ix) CHECK(ix < p.v.size());
                if (p.arm) { CHECK(p.mat == art::kFelt); continue; }
                tris += p.ix.size() / 3;
                for (const auto& v : p.v) front = std::max(front, v.p[2]);
            }
            CHECK(tris > 500 && tris < (look == 4 ? 3500 : i == int(sm::Gun::Bauble) ? 4600 : i == int(sm::Gun::Smg) ? 4400 : i == int(sm::Gun::Icicle) ? 6000 : 3500));   // (v109: the launcher has its garland, v110: the SMG its tinsel, v111: the Icicle Rifle its snowflakes)
            const bool both = i == int(sm::Gun::Sack) || i == int(sm::Gun::Shotgun);   // the same one in both looks
            if (look == 3) rich[i] = tris; else CHECK((&mo == full) == both && (both ? tris == rich[i] : tris < rich[i]));
            if (i) CHECK(std::fabs(front - mo.muzzle[2]) < 0.006f);
            for (int id : kMoves[i]) if (id >= 0 && !(look == 4 && i >= int(sm::Gun::Bauble) && id == vm::kDetail)) CHECK(std::any_of(mo.parts.begin(), mo.parts.end(), [&](const vm::Part& p) { return p.id == id && !p.ix.empty(); }));
        }
        // The SMG's wheel and key stay on their axles; everything is home again after a reload.
        for (float t : { 0.f, 0.03f, 0.2f }) {
            vm::Anim a;
            a.shot = t; a.shots = 4;
            const auto wheel = vm::PartMove(sm::Gun::Smg, vm::kClip, a), key = vm::PartMove(sm::Gun::Smg, vm::kTrim, a);
            CHECK(std::fabs(wheel.r[1][1] * -.040f + wheel.r[1][2] * .108f + wheel.r[1][3] + .040f) < 1e-5f && std::fabs(wheel.r[2][1] * -.040f + wheel.r[2][2] * .108f + wheel.r[2][3] - .108f) < 1e-5f);
            CHECK(std::fabs(key.r[1][1] * .035f + key.r[1][2] * .030f + key.r[1][3] - .035f) < 1e-5f && std::fabs(key.r[0][3]) < 1e-6f);
            // v109: the launcher's small baubles hang on their hook, the cannon's planets keep going round their sun, at one height.
            a.time = 3.7f + t;
            const auto hung = vm::PartMove(sm::Gun::Bauble, vm::kDetail, a), sun = vm::PartMove(sm::Gun::Star, vm::kDetail, a);
            const float hook[3] = { -.0500f, .0480f, .0665f };
            for (int r = 0; r < 3; ++r) CHECK(std::fabs(hung.r[r][0] * hook[0] + hung.r[r][1] * hook[1] + hung.r[r][2] * hook[2] + hung.r[r][3] - hook[r]) < 1e-5f);
            CHECK(std::fabs(sun.r[1][1] - 1.f) < 1e-6f && std::fabs(sun.r[1][3]) < 1e-6f && std::fabs(sun.r[0][2] * .0530f + sun.r[0][3]) < 1e-5f && std::fabs(sun.r[2][2] * .0530f + sun.r[2][3] - .0530f) < 1e-5f);
            CHECK(std::fabs(sun.r[0][2]) > 0.02f);
        }
        // The garland is the game's own fir, with what is see-through in its picture (when the game's files are there).
        const int fir = art::Find("fir");
        CHECK(fir >= scit::shooter::paint::kArt);
        if (art::Pixels(fir, px, w, h)) {
            const auto clear = std::count_if(px.begin(), px.end(), [](uint32_t c) { return (c >> 24) < 100; });
            CHECK(clear > std::ptrdiff_t(px.size() / 5) && clear < std::ptrdiff_t(px.size() * 4 / 5));
        }
    }
    {   // v101: the five weapons made anew: in the file, in the mod's own materials, their mouths where the shots leave,
        // and the pieces that move are there; no two faces lie in one place on the Minimal SMG's handguard any more
        struct Anew { int look; sm::Gun gun; std::vector<int> moves; };
        const Anew all[] = { { 2, sm::Gun::Smg, { vm::kSlide, vm::kClip, vm::kTrim, vm::kDetail } }, { 2, sm::Gun::Rifle, { vm::kSlide, vm::kClip, vm::kTrim, vm::kDetail } },
                             { 2, sm::Gun::Shotgun, { vm::kSlide, vm::kDetail } }, { 1, sm::Gun::Bauble, { vm::kHammer } }, { 1, sm::Gun::Star, { vm::kHammer } } };
        for (const Anew& w : all) {
            vm::SetLook(w.look);
            const vm::Model& mo = vm::Weapon(w.gun);
            CHECK(mo.made && !mo.plain && mo.ink == (w.look == 2));
            size_t tris = 0;
            float front = -1.f;
            bool glove = false, flash = false;
            for (const auto& p : mo.parts) {
                for (auto ix : p.ix) CHECK(ix < p.v.size());
                if (p.id == vm::kFlash) { flash = true; continue; }
                if (p.arm) { glove = true; continue; }
                tris += p.ix.size() / 3;
                for (const auto& v : p.v) {
                    if (p.id == vm::kFixed) front = std::max(front, v.p[2]);
                    CHECK(std::fabs(v.n[0] * v.n[0] + v.n[1] * v.n[1] + v.n[2] * v.n[2] - 1.f) < 1e-2f);
                }
            }
            CHECK(glove && flash && tris > 3000 && tris < 20000);
            CHECK(std::fabs(front - mo.muzzle[2]) < 0.012f);
            for (int id : w.moves) CHECK(std::any_of(mo.parts.begin(), mo.parts.end(), [&](const vm::Part& p) { return p.id == id && !p.ix.empty(); }));
        }
        vm::SetLook(1);
        for (sm::Gun g : { sm::Gun::Smg, sm::Gun::Rifle, sm::Gun::Shotgun, sm::Gun::Icicle }) {   // their stocks: back to where the shoulder is
            float back = 0.f;
            for (const auto& p : vm::Weapon(g).parts) if (!p.arm && p.id == vm::kFixed) for (const auto& v : p.v) back = std::min(back, v.p[2]);
            CHECK(back < -0.30f);
        }
        // His mittens: one felt, no stripe and no flake: every corner has the same red, only lighter or darker.
        for (const auto& p : vm::Weapon(sm::Gun::Smg).parts)
            if (p.arm) for (const auto& v : p.v) { const float r = float((v.c >> 16) & 255), g = float((v.c >> 8) & 255); CHECK(r > 100.f && g < r * 0.30f); }
    }
    {   // v102: the creatures' attacks: their models, and every one of them in every state gives something that can be drawn
        namespace afx = scit::shooter::afx;
        namespace cam = scit::rendering::cammath;
        const auto unit = [](const vm::Vtx& v) { return std::fabs(v.n[0] * v.n[0] + v.n[1] * v.n[1] + v.n[2] * v.n[2] - 1.f) < 2e-2f; };
        for (int piece = 21; piece < scit::shooter::art::kModels; ++piece) {
            vm::Drawn d;
            vm::BuildPiece(piece, {}, 1.f, 1.f, 1.f, d);
            vm::Finish(d);
            CHECK(d.ix.size() >= 120 && d.ix.size() % 3 == 0);
            CHECK(d.v.size() >= 30 && d.v.size() < 4000);
            for (const auto& v : d.v) CHECK(unit(v));
        }
        CHECK(scit::shooter::art::Find("psnow") >= scit::shooter::paint::kArt && scit::shooter::art::Find("no such thing") == -1);
        // The game's camera as view space: the same places on the picture as the game's own count.
        float place[12], m[3][4];
        const float eye[3] = { 3.f, 2.f, -7.f }, at[3] = { 8.f, .5f, 4.f }, aspect = 16.f / 9.f, tanHalf = .55f;
        CHECK(cam::LookAt(eye, at, place));
        const cam::Mat proj = cam::Projection(2.4f, 1.6f), vp = cam::Mul(cam::View(place), proj);
        CHECK(cam::ViewSpace(vp, proj, aspect, tanHalf, m));
        for (int i = 0; i < 60; ++i) {
            const float p[3] = { float(i % 7) * 2.f - 1.f, float(i % 5) - 1.f, float(i % 11) };
            float sx, sy, v[3];
            for (int k = 0; k < 3; ++k) v[k] = m[k][0] * p[0] + m[k][1] * p[1] + m[k][2] * p[2] + m[k][3];
            if (!cam::ToScreen(vp, p, 1600.f, 900.f, sx, sy, nullptr)) { CHECK(v[2] < .06f); continue; }
            CHECK(std::fabs((.5f + .5f * v[0] / (v[2] * tanHalf * aspect)) * 1600.f - sx) < .05f * std::max(1.f, std::fabs(sx) / 500.f));
            CHECK(std::fabs((.5f - .5f * v[1] / (v[2] * tanHalf)) * 900.f - sy) < .05f * std::max(1.f, std::fabs(sy) / 500.f));
        }
        const auto view = afx::ViewFrom({ 0.f, 1.7f, 0.f }, 20.f, -8.f);
        const auto ahead = [](float f, float r, float y) { return sm::V3{ f * std::sin(20.f * sm::kDeg) + r * std::cos(20.f * sm::kDeg), y, f * std::cos(20.f * sm::kDeg) - r * std::sin(20.f * sm::kDeg) }; };
        float ground[24], here[24], cut[24], gone[24];
        for (int i = 0; i < 24; ++i) { ground[i] = .02f * float(i % 3); here[i] = 1.f; cut[i] = i < 12 ? 0.f : 99.f; gone[i] = i < 12 ? 1.f : 0.f; }
        std::vector<sm::V3> path;
        for (int i = 0; i < 10; ++i) path.push_back(ahead(9.f - .4f * float(i), .5f, 0.f));
        const auto make = [&](afx::Is is, float t, int kind) {
            afx::Shot s;
            s.is = is; s.at = ahead(5.f, .3f, is == afx::Is::Roll ? .9f : is == afx::Is::Wave || is == afx::Is::Portal || is == afx::Is::Fire ? 0.f : 1.2f);
            s.dir = { -3.f, -1.f, -6.f };
            s.size = is == afx::Is::Wave ? std::max(.02f, 9.f * t) : is == afx::Is::Roll ? .9f : is == afx::Is::Icicles || is == afx::Is::Fire ? 2.3f : .5f;
            s.age = (is == afx::Is::Splat ? 1.f : 3.f) * t; s.k = t; s.fall = kind & 2 ? 7.f : 0.f; s.floor = kind & 1; s.cued = kind & 1; s.red = kind & 2; s.minor = kind & 2; s.back = kind == 3; s.seed = kind;
            s.ground = ground; s.here = here; s.path = path.data(); s.paths = int(path.size());
            return s;
        };
        const auto s_cued = [](int kind) { return (kind & 1) != 0; };
        for (int is = 0; is <= int(afx::Is::Splat); ++is)
            for (float t : { 0.f, .01f, .3f, .77f, 1.f })
                for (int kind = 0; kind < 4; ++kind) {
                    vm::Drawn d;
                    afx::Soft soft;
                    afx::Build(make(afx::Is(is), t, kind), view, kind == 1 ? .25f : 1.f, d, soft);
                    const size_t flat = soft.ix.size(), cards = soft.cards.size();
                    vm::Finish(d);
                    soft.Finish();
                    CHECK(soft.ix.size() == flat + cards * 6 && d.v.size() < 20000 && soft.v.size() < 4000);
                    if (d.ix.empty() && soft.ix.empty() && t == .3f && (is != int(afx::Is::Beak) || s_cued(kind))) std::printf("attack %d, kind %d: nothing\n", is, kind);
                    if (t == .3f && (is != int(afx::Is::Beak) || s_cued(kind))) CHECK(!d.ix.empty() || !soft.ix.empty());
                    bool fine = true;
                    for (const auto& v : d.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2]) && unit(v);
                    for (const auto& v : soft.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2]) && v.u >= 0.f && v.u <= 1.f && v.v >= 0.f && v.v <= 1.f;
                    for (auto ix : d.ix) fine = fine && ix < d.v.size();
                    for (auto ix : soft.ix) fine = fine && ix < soft.v.size();
                    // from far to near
                    const auto middle = [&](size_t i) { return soft.v[soft.ix[i]].p[2] + soft.v[soft.ix[i + 2]].p[2]; };
                    if (is != int(afx::Is::Fire)) for (size_t i = flat + 6; i < soft.ix.size(); i += 6) fine = fine && middle(i) <= middle(i - 6) + 2e-3f;
                    if (!fine) std::printf("attack %d at %.2f, kind %d: %zu %zu %zu %zu, %zu\n", is, double(t), kind, d.v.size(), d.ix.size(), soft.v.size(), soft.ix.size(), flat);
                    CHECK(fine);
                }
        // v106: what warns of a danger is there at once, not only when its ice has grown; and nothing of it is a flat picture alone.
        for (auto is : { afx::Is::Icicles, afx::Is::Rime, afx::Is::Patch, afx::Is::Portal, afx::Is::MarkBlue }) {
            afx::Shot s;
            s.is = is; s.at = ahead(5.f, 0.f, 0.f); s.size = is == afx::Is::MarkBlue ? .4f : 1.4f; s.seed = 3;
            s.k = is == afx::Is::Patch ? 5.f : is == afx::Is::Portal ? 1.f : .09f; s.age = is == afx::Is::Patch ? .12f : .1f;
            vm::Drawn early, late; afx::Soft soft, more;
            afx::Build(s, view, 1.f, early, soft);
            uint32_t most = 0;
            for (const auto& v : soft.v) most = std::max(most, v.c >> 24);
            if (is == afx::Is::Icicles || is == afx::Is::Rime) CHECK(most > 150);
            s.k = is == afx::Is::Patch ? 5.f : 1.f; s.age = 1.f;
            afx::Build(s, view, .15f, late, more);
            vm::Finish(late);
            CHECK(late.ix.size() > (is == afx::Is::MarkBlue ? 200u : 900u) && late.v.size() < 16000);
            float out = 0.f, high = -9.f;             // they end about where the danger ends
            for (const auto& v : late.v) { const float x = v.p[0], z = v.p[2] - 5.f; if (is != afx::Is::Icicles) out = std::max(out, std::sqrt(x * x + z * z)); high = std::max(high, v.p[1]); }
            CHECK(out < s.size * 1.45f);
            (void)high;
        }
        // v104: his own shots and moves, for every weapon, surface and creature, near and far, from the first moment to the last.
        for (int is = int(afx::Is::Flash); is < int(afx::Is::Count); ++is)
            for (int what = 0; what < 9; ++what)
                for (float t : { 0.f, .004f, .05f, .3f, .7f, 1.f })
                    for (float far_ : { .6f, 5.f, 40.f })
                        for (int kind = 0; kind < 3; ++kind) {
                            const auto I = afx::Is(is);
                            afx::Shot s;
                            s.is = I; s.what = what; s.at = ahead(far_, .3f, 1.4f); s.k = I == afx::Is::Flash || I == afx::Is::Dent || I == afx::Is::Speed ? 1.f : t; s.age = t * (I == afx::Is::Speed ? 5.f : .7f);
                            s.dir = I == afx::Is::Trail ? ahead(far_ + 20.f, 2.f, 2.f) : I == afx::Is::Skid ? sm::V3{ 6.f, 0.f, 6.f } : sm::Unit(sm::Sub({ 0.f, 1.7f, 0.f }, s.at));
                            s.size = I == afx::Is::Met ? .2f : I == afx::Is::Dent ? .1f : 1.f; s.minor = kind == 1; s.back = kind == 2; s.seed = what * 7 + kind; s.floorY = 0.f;
                            const float much = kind == 1 ? .15f : 1.f;
                            vm::Drawn d;
                            afx::Soft soft;
                            afx::Build(s, view, much, d, soft);
                            const size_t flat = soft.ix.size(), cards = soft.cards.size();
                            vm::Finish(d);
                            soft.Finish();
                            bool fine = soft.ix.size() == flat + cards * 6 && d.v.size() < 6000 && soft.v.size() < 1000;
                            for (const auto& v : d.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2]) && unit(v);
                            for (const auto& v : soft.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2]) && v.u >= 0.f && v.u <= 1.f && v.v >= 0.f && v.v <= 1.f;
                            for (auto ix : d.ix) fine = fine && ix < d.v.size();
                            for (auto ix : soft.ix) fine = fine && ix < soft.v.size();
                            const bool seen = I == afx::Is::Met || I == afx::Is::Bits || I == afx::Is::Dent ? far_ < 10.f && t == .3f : I == afx::Is::Skid || I == afx::Is::Speed ? far_ == 5.f && t == .3f
                                            : I == afx::Is::Trail ? what == int(sm::Gun::Rifle) && t == .05f && far_ < 10.f : what > 0 && what < 8 && far_ == 5.f && (s.minor ? t == .3f : t == .05f);
                            if (seen && d.ix.empty() && soft.ix.empty()) fine = false;
                            if ((I == afx::Is::Met || I == afx::Is::Bits || I == afx::Is::Skid) && t == 1.f && soft.ix.size() + d.ix.size() > 0) for (const auto& v : soft.v) fine = fine && (v.c >> 24) < 40;   // it is gone by then, not cut off
                            if (!fine) std::printf("own effect %d of %d at %.3f, %.0f m, kind %d: %zu %zu %zu %zu\n", is, what, double(t), double(far_), kind, d.v.size(), d.ix.size(), soft.v.size(), soft.ix.size());
                            CHECK(fine);
                        }
        {   // a mark lies on its surface, and none is seen from behind
            for (const sm::V3 n : { sm::V3{ 0, 1, 0 }, sm::V3{ .6f, .8f, 0 }, sm::V3{ 1, 0, 0 }, sm::V3{ 0, 0, -1 } }) for (float side : { 1.f, -1.f }) {
                afx::Shot s;
                s.is = afx::Is::Dent; s.at = ahead(5.f, 0.f, 1.f); s.dir = sm::Mul(n, side); s.size = .2f; s.k = 1.f;
                vm::Drawn d; afx::Soft soft;
                afx::Build(s, view, 1.f, d, soft);
                const sm::V3 eye{ 0.f, 1.7f, 0.f };
                const bool toHim = sm::Dot(s.dir, sm::Sub(eye, s.at)) > 0.f;
                CHECK(soft.ix.empty() == !toHim);
                float c[3], nn[3];
                for (int k = 0; k < 3; ++k) { c[k] = view.at.r[k][0] * s.at.x + view.at.r[k][1] * s.at.y + view.at.r[k][2] * s.at.z + view.at.r[k][3]; nn[k] = view.at.r[k][0] * s.dir.x + view.at.r[k][1] * s.dir.y + view.at.r[k][2] * s.dir.z; }
                for (const auto& v : soft.v) { const float off = (v.p[0] - c[0]) * nn[0] + (v.p[1] - c[1]) * nn[1] + (v.p[2] - c[2]) * nn[2]; CHECK(off > .005f && off < .04f); }
            }
        }
        {   // v103: what a thrown thing has lost stays where it was lost; the star can be made small or left out; less is less
            const auto soft = [&](afx::Is is, float age, float density, float star, bool cued) {
                vm::Drawn d;
                afx::Soft s;
                afx::Shot q;
                q.is = is; q.dir = { 9.f, 1.f, 0.f }; q.fall = 3.f; q.size = .22f; q.age = age; q.k = .3f; q.star = star; q.cued = cued;
                const sm::V3 from = ahead(6.f, -2.f, 1.5f);
                q.at = { from.x + 9.f * age, from.y, from.z };
                afx::Build(q, view, density, d, s);
                return s;
            };
            // Seen from the ball, a puff is left behind: the same one is further back a moment later.
            const auto a = soft(afx::Is::Ball, .150f, 1.f, 1.f, false), b = soft(afx::Is::Ball, .154f, 1.f, 1.f, false);
            CHECK(a.cards.size() >= 9 && a.cards.size() <= b.cards.size() + 1);
            CHECK(soft(afx::Is::Ball, .4f, .2f, 1.f, false).cards.size() < soft(afx::Is::Ball, .4f, 1.f, 1.f, false).cards.size());
            CHECK(soft(afx::Is::Beak, .4f, 1.f, 1.f, true).cards.size() == 4);
            CHECK(soft(afx::Is::Beak, .4f, 1.f, 0.f, true).cards.empty() && soft(afx::Is::Beak, .4f, 1.f, 1.f, false).cards.empty());
            CHECK(soft(afx::Is::Beak, .4f, .2f, .6f, true).cards.size() == 4);
            const auto wide = [](const afx::Soft& s) { return std::fabs(s.v[1].p[0] - s.v[0].p[0]) + std::fabs(s.v[1].p[1] - s.v[0].p[1]); };
            CHECK(wide(soft(afx::Is::Beak, .4f, 1.f, .6f, true)) < .8f * wide(soft(afx::Is::Beak, .4f, 1.f, 1.f, true)));
        }
        {   // no ground, no mark; and the marks end where the danger ends
            const auto edge = [&](afx::Is is, const float* g, const float* h, size_t& flat, size_t& solid) {
                vm::Drawn d;
                afx::Soft soft;
                afx::Shot s = make(is, .5f, 0);
                s.at = ahead(5.f, 0.f, 0.f); s.ground = g; s.here = h;
                if (is == afx::Is::Wave) s.size = 3.f;
                afx::Build(s, view, 1.f, d, soft);
                flat = soft.ix.size(); solid = d.v.size();
                vm::Finish(d);
                return d.ix.size();
            };
            size_t whole = 0, half = 0, a = 0, b = 0;
            edge(afx::Is::Icicles, ground, here, whole, a);
            edge(afx::Is::Icicles, cut, here, half, b);
            CHECK(whole > 0 && half < whole * 6 / 10 && half > whole * 4 / 10);
            const size_t wave = edge(afx::Is::Wave, ground, here, whole, a), part = edge(afx::Is::Wave, ground, gone, half, b);
            CHECK(wave > 6000 && part < wave * 7 / 10 && part > wave * 3 / 10);
            for (afx::Is is : { afx::Is::Icicles, afx::Is::Patch }) {
                vm::Drawn d;
                afx::Soft soft;
                afx::Shot s = make(is, .5f, 0);
                s.at = ahead(5.f, 0.f, 0.f); s.ground = nullptr; s.size = is == afx::Is::Patch ? .75f : 2.3f;
                afx::Build(s, view, 1.f, d, soft);
                vm::Finish(d);
                float far_ = 0.f;                          // the widest disc is the ring's: its picture has the ring at kRing
                for (size_t i = 0; i + 25 <= soft.v.size() && soft.ix.size() >= 72; i += 25) {
                    const auto &c = soft.v[i], &q = soft.v[i + 1];
                    if (i / 25 < soft.ix.size() / 72) far_ = std::max(far_, std::sqrt((c.p[0] - q.p[0]) * (c.p[0] - q.p[0]) + (c.p[1] - q.p[1]) * (c.p[1] - q.p[1]) + (c.p[2] - q.p[2]) * (c.p[2] - q.p[2])));
                }
                if (is == afx::Is::Icicles) CHECK(std::fabs(far_ * afx::kRing - s.size) < .01f);
                // v106: what stands on the ground (the ice, the bank of snow) ends where the danger ends too.
                const float up[3] = { view.at.r[0][1], view.at.r[1][1], view.at.r[2][1] };
                float mid[3], foot = 0.f;
                for (int k = 0; k < 3; ++k) mid[k] = view.at.r[k][0] * s.at.x + view.at.r[k][1] * s.at.y + view.at.r[k][2] * s.at.z + view.at.r[k][3];
                for (const auto& v : d.v) {
                    const float q[3] = { v.p[0] - mid[0], v.p[1] - mid[1], v.p[2] - mid[2] }, h = q[0] * up[0] + q[1] * up[1] + q[2] * up[2];
                    if (h < .05f && h > -.3f) foot = std::max(foot, std::sqrt(std::max(0.f, q[0] * q[0] + q[1] * q[1] + q[2] * q[2] - h * h)));
                }
                CHECK(foot > s.size * .92f && foot < s.size * 1.16f);
            }
        }
        std::vector<uint32_t> sheet[afx::kSheetLevels];
        if (afx::MakeSheet(sheet)) {
            CHECK(sheet[0].size() == size_t(afx::kSheetW) * afx::kSheetH && sheet[4].size() == sheet[0].size() / 256);
            bool fine = true;
            const auto dent = [](int x, int y) {      // v104: these four take light away in one place and add some in another
                for (int k = 0; k < 4; ++k) { const afx::Rect r = afx::Of(afx::Pic(int(afx::Pic::DentSnow) + k)); if (x >= int(r.u0 * afx::kSheetW) && x < int(r.u1 * afx::kSheetW + .5f) && y >= int(r.v0 * afx::kSheetH) && y < int(r.v1 * afx::kSheetH + .5f)) return true; }
                return false;
            };
            for (int y = 0; y < afx::kSheetH; ++y) for (int x = 0; x < afx::kSheetW; ++x) {
                const uint32_t c = sheet[0][size_t(y) * afx::kSheetW + size_t(x)];
                if ((c >> 24) + 2 < std::max({ c >> 16 & 255, c >> 8 & 255, c & 255 }) && !dent(x, y)) fine = false;   // its colours are times its alpha
            }
            for (int i = 0; i < int(afx::Pic::Count); ++i) for (int j = 0; j < i; ++j) {   // v104: no picture on another
                const afx::Rect a = afx::Of(afx::Pic(i)), b = afx::Of(afx::Pic(j));
                const bool same = a.u0 == b.u0 && a.v0 == b.v0;
                if (!same && std::min(a.u1, b.u1) > std::max(a.u0, b.u0) + 1e-4f && std::min(a.v1, b.v1) > std::max(a.v0, b.v0) + 1e-4f) { std::printf("pictures %d and %d overlap\n", i, j); CHECK(false); }
            }
            CHECK(fine);
            for (int i = 0; i < int(afx::Pic::Count); ++i) {
                const afx::Rect r = afx::Of(afx::Pic(i));
                int most = 0;
                for (int y = int(r.v0 * afx::kSheetH); y < int(r.v1 * afx::kSheetH); ++y) for (int x = int(r.u0 * afx::kSheetW); x < int(r.u1 * afx::kSheetW); ++x) most = std::max(most, int(sheet[0][size_t(y) * afx::kSheetW + x] >> 24));
                CHECK(most > 100);
            }
        } else std::printf("skipped: the attacks' pictures (no game files beside the build)\n");
    }
    {   // v104: a slide shows his legs, never over what he aims at; a dash tips the weapon against his way; and the fire at the
        // muzzle is left to the level when it is drawn there.
        namespace vm = scit::shooter::vm;
        // v105: his boots come from the game's model; here a block as large as one of them stands for each.
        static scit::shooter::arms::Arm boots[2];
        for (auto& boot : boots) {
            boot.v.clear(); boot.ix.clear();
            for (int k = 0; k < 8; ++k) boot.v.push_back({ { k & 1 ? .12f : -.12f, k & 2 ? .09f : -.11f, k & 4 ? .29f : -.10f }, { 0.f, 1.f, 0.f }, .6f, .9f, 0 });
            for (uint16_t k : { 0, 1, 2, 1, 3, 2, 4, 6, 5, 5, 6, 7 }) boot.ix.push_back(k);
        }
        vm::UseBoots(&boots[0], &boots[1]);
        for (int look : { 1, 2, 3, 4 }) {
            vm::SetLook(look);
            for (int g = 0; g < int(sm::Gun::Count); ++g) {
                const auto gun = sm::Gun(g);
                vm::Look l; vm::Anim still, slide, left, right;
                slide.slide = 1.f;
                left.dash = right.dash = 1.f; left.dashAhead = right.dashAhead = 0.f; left.dashSide = -1.f; right.dashSide = 1.f;
                vm::Drawn a, b;
                vm::Build(gun, still, l, a);
                vm::Build(gun, slide, l, b);
                CHECK(b.v.size() > a.v.size() + 1200);
                {   // the option leaves them out; half way down they are on their way, all in one piece
                    vm::Look bare = l; bare.legs = false;
                    vm::Drawn c;
                    vm::Build(gun, slide, bare, c);
                    CHECK(c.v.size() == a.v.size());
                    for (float in : { .02f, .3f, .7f }) {
                        vm::Anim part; part.slide = in;
                        vm::Build(gun, part, l, c);
                        bool whole = c.v.size() == b.v.size();
                        for (const auto& v : c.v) whole = whole && std::isfinite(v.p[0] + v.p[1] + v.p[2] + v.n[0] + v.n[1] + v.n[2]) && std::fabs(v.p[1]) < 6.f;
                        CHECK(whole);
                    }
                }
                {   // v105: a parry is there within a tenth of a second, stands, and ends where it began; what it meets shakes it
                    const auto rig = [&](float p, float met) { vm::Anim q; q.parry = p; q.met = met; return vm::Rig(gun, q, l); };
                    const auto apart = [](const vm::M34& p, const vm::M34& q) { float m = 0.f; for (int j = 0; j < 3; ++j) for (int k = 0; k < 4; ++k) m = std::max(m, std::fabs(p.r[j][k] - q.r[j][k])); return m; };
                    const vm::M34 rest = vm::Rig(gun, still, l);
                    CHECK(apart(rig(0.f, -1.f), rest) < .01f && apart(rig(.9999f, -1.f), rest) < .01f);
                    CHECK(apart(rig(.10f / vm::kGuardTime, -1.f), rest) > .10f && apart(rig(.22f, -1.f), rig(.45f, -1.f)) < .02f);
                    CHECK(apart(rig(.3f, .03f), rig(.3f, -1.f)) > .03f && apart(rig(-1.f, .59f), rest) < .02f);
                    float jump = 0.f;
                    for (int f = 1; f <= 200; ++f) jump = std::max(jump, apart(rig(float(f) / 200.f * .9999f, -1.f), rig(float(f - 1) / 200.f * .9999f, -1.f)));
                    CHECK(jump < .12f);
                    vm::Anim fires; fires.parry = .4f; fires.shot = .06f;      // he fires out of it: the weapon is back in front
                    vm::Anim only; only.shot = .06f;
                    CHECK(apart(vm::Rig(gun, fires, l), vm::Rig(gun, only, l)) < .01f);
                    if (gun == sm::Gun::Pistol) {
                        float from[3], to[3];
                        vm::Anim q; vm::Palm(gun, q, l, from); q.parry = .25f; vm::Palm(gun, q, l, to);
                        if (look != 1) CHECK(to[2] > from[2] + .12f && to[1] > from[1] + .03f);
                    }
                }
                bool clear = true;
                for (const auto& v : b.v) if (v.p[2] > 2.f && v.p[1] / v.p[2] > -.03f) clear = false;
                CHECK(clear);
                slide.slideWay = 180.f;               // he slides backwards: they are behind him
                vm::Build(gun, slide, l, b);
                bool behind = true;
                for (const auto& v : b.v) if (v.p[2] > 2.f) behind = false;
                CHECK(behind);
                CHECK(vm::Rig(gun, right, l).r[0][3] < vm::Rig(gun, still, l).r[0][3] - .01f && vm::Rig(gun, left, l).r[0][3] > vm::Rig(gun, still, l).r[0][3] - .02f);
                CHECK(vm::Rig(gun, left, l).r[0][3] > vm::Rig(gun, right, l).r[0][3] + .04f);
                if (gun == sm::Gun::Sack) continue;
                vm::Anim shot; shot.shot = .01f; shot.shots = 3;
                const auto glows = [](const vm::Drawn& d) { size_t n = 0; for (const auto& q : d.batches) n += q.glow ? q.count : 0; return n; };
                vm::Build(gun, shot, l, a);
                l.worldFlash = true;
                vm::Build(gun, shot, l, b);
                CHECK(glows(a) > glows(b));
                l.flash = 0.f;
                vm::Drawn none;
                vm::Build(gun, shot, l, none);
                CHECK(glows(b) == glows(none));
            }
        }
        vm::UseBoots(nullptr, nullptr);
        {   // v106: the Chimney Shotgun is fed through its hearth: the grate hangs open while a shell goes in, no shell is drawn past
            // the wall, his second hand is only there in a reload, and one hand goes on where the other stops.
            vm::SetLook(3);
            const auto& mo = vm::Weapon(sm::Gun::Shotgun);
            int spare = 0;
            for (const auto& p : mo.parts) spare += p.id >= vm::kFeed;
            CHECK(mo.plain ? spare == 6 : spare == 0);
            if (mo.plain) {
                const auto grate = [&](float r) { vm::Anim q; q.reload = r; const vm::M34 m = vm::PartMove(sm::Gun::Shotgun, vm::kDetail, q); return std::atan2(m.r[1][0], m.r[0][0]) * 57.29578f; };
                CHECK(std::fabs(grate(.02f)) < .5f && std::fabs(grate(.80f)) < .5f && std::fabs(grate(.9999f)) < .5f);
                for (float r = .20f; r < .67f; r += .01f) CHECK(grate(r) > 110.f && grate(r) < 140.f);
                vm::Anim still, half;
                half.reload = .5f;
                vm::Drawn a, b;
                vm::Build(sm::Gun::Shotgun, still, {}, a);
                size_t weapon = 0, first = 0, own = 0;
                for (const auto& p : mo.parts) { if (p.id == vm::kFeed) first = p.v.size(); if (p.id >= vm::kFeed) continue; weapon += p.v.size(); if (p.arm && p.hand == 1) own = p.v.size(); }
                CHECK(first > 500 && own > 500 && a.v.size() < weapon + 6000);      // none of the six is drawn beside the usual one
                float before[3] = {}, most = 0.f;
                for (int n = 0; n <= 600; ++n) {
                    vm::Anim q; q.reload = float(n) / 600.f * .9999f;
                    float palm[3];
                    vm::Palm(sm::Gun::Shotgun, q, {}, palm);
                    if (n) most = std::max(most, std::sqrt((palm[0] - before[0]) * (palm[0] - before[0]) + (palm[1] - before[1]) * (palm[1] - before[1]) + (palm[2] - before[2]) * (palm[2] - before[2])));
                    std::copy_n(palm, 3, before);
                    vm::Build(sm::Gun::Shotgun, q, {}, b);
                    bool fine = !b.v.empty();
                    for (const auto& v : b.v) fine = fine && std::isfinite(v.p[0] + v.p[1] + v.p[2] + v.n[0] + v.n[1] + v.n[2]);
                    CHECK(fine);
                }
                CHECK(most < .025f);
            }
        }
        for (int look : { 1, 2, 3, 4 }) {                // v105: the cane in both hands: the left one is there in the middle and gone at both ends
            vm::SetLook(look);
            vm::Anim still, first, mid, last;
            first.trick = mid.trick = last.trick = -1;
            first.inspect = .05f; mid.inspect = .45f; last.inspect = .95f;
            vm::Drawn a, b, c, d;
            vm::Build(sm::Gun::Sack, still, {}, a); vm::Build(sm::Gun::Sack, first, {}, b); vm::Build(sm::Gun::Sack, mid, {}, c); vm::Build(sm::Gun::Sack, last, {}, d);
            CHECK(b.v.size() == a.v.size() && d.v.size() == a.v.size());
            CHECK(look == 1 ? c.v.size() == a.v.size() : c.v.size() > a.v.size() + 500);
            if (look == 1) continue;
            CHECK(std::fabs(vm::CaneTrick(mid).roll) > 30.f && vm::CaneTrick(mid).up == 0.f);
            mid.inspect = .6f;
            CHECK(std::fabs(vm::CaneTrick(mid).roll - 360.f) < .01f);
        }
        const auto floor = scit::shooter::surface::Guess({ 0, 1, 0 }), wall = scit::shooter::surface::Guess({ 1, 0, 0 });
        CHECK(floor.what == scit::shooter::surface::kSnow && wall.what == scit::shooter::surface::kStone && !floor.known);
    }
    // v104: a reload is seen: in every style his hand goes to where the new thing goes in, holds it all the way (the two
    // keep together), never jumps, and is in the picture most of the time, however low the weapon is held.
    for (int look : { 1, 2, 3, 4 }) {
        vm::SetLook(look);
        for (int g = 1; g < int(sm::Gun::Count); ++g) {
            const auto gun = sm::Gun(g);
            const auto sounds = vm::LoadCues(gun);
            CHECK(sounds.size() >= 2 && sounds.size() <= 8);
            for (size_t i = 0; i < sounds.size(); ++i) CHECK(sounds[i].t > 0.f && sounds[i].t < 1.f && sounds[i].what > scit::shooter::voice::Dry && sounds[i].what < scit::shooter::voice::Stab && (i == 0 || sounds[i].t > sounds[i - 1].t));
            for (bool inspect : { false, true }) {
                float before[3] = {};
                float most = 0.f;
                for (int f = 0; f <= 400; ++f) {
                    vm::Anim a;
                    (inspect ? a.inspect : a.reload) = float(f) / 400.f * 0.9999f;
                    float palm[3];
                    vm::Palm(gun, a, {}, palm);
                    for (int k = 0; k < 3; ++k) {
                        CHECK(std::isfinite(palm[k]));
                        if (f) most = std::max(most, std::fabs(palm[k] - before[k]));
                        before[k] = palm[k];
                    }
                }
                CHECK(most < 0.030f);              // in 1/400 of it: no jump
            }
            const vm::M34 first = [&] { vm::Anim a; a.reload = 0.f; return vm::LeftHand(gun, a); }(), rest = vm::LeftHand(gun, {});
            for (int j = 0; j < 3; ++j) for (int k = 0; k < 4; ++k) CHECK(std::fabs(first.r[j][k] - rest.r[j][k]) < 1e-3f);
            if (gun == sm::Gun::Pistol || gun == sm::Gun::Smg || gun == sm::Gun::Rifle || gun == sm::Gun::Icicle) {
                float out = 0.f, gap[3] = {};
                bool gone = false, home = false;
                for (int f = 0; f <= 100; ++f) {
                    vm::Anim a; a.reload = float(f) * 0.0099f;
                    const vm::M34 clip = vm::PartMove(gun, vm::kClip, a), hand = vm::LeftHand(gun, a);
                    const float away = std::sqrt(clip.r[0][3] * clip.r[0][3] + clip.r[1][3] * clip.r[1][3] + clip.r[2][3] * clip.r[2][3]);
                    out = std::max(out, away);
                    if (away > 1e-4f) {
                        // a point of the hand and the same point of the clip: always the same way apart
                        float in[3];
                        for (int k = 0; k < 3; ++k) in[k] = hand.r[0][k] * clip.r[0][0] + hand.r[1][k] * clip.r[1][0] + hand.r[2][k] * clip.r[2][0];
                        if (!gone) for (int k = 0; k < 3; ++k) gap[k] = in[k];
                        for (int k = 0; k < 3; ++k) CHECK(std::fabs(in[k] - gap[k]) < 1e-3f);
                        gone = true;
                        CHECK(!home);              // once it is in it stays in
                    } else if (gone) home = true;
                }
                CHECK(gone && home && out > 0.15f);
            }
            for (float low : { 0.f, -0.061f }) {
                vm::Look hold; hold.ofs[1] = low;
                int seen = 0;
                for (int f = 0; f < 50; ++f) {
                    vm::Anim a; a.reload = (float(f) + 0.5f) / 50.f;
                    float p[3];
                    vm::Palm(gun, a, hold, p);
                    const float half = std::tan(hold.fovY * 0.5f * 3.14159265f / 180.f);
                    if (p[2] > 0.05f && p[1] / p[2] > -half * 1.12f && std::fabs(p[0] / p[2]) < half * 1.7f) ++seen;
                }
                CHECK(seen >= (look == 1 && gun == sm::Gun::Pistol ? 26 : 30));   // (one hand on it: the other is not there to begin with)
            }
        }
    }
    for (int look : { 1, 2, 3, 4 }){
        vm::SetLook(look);
        for(int i=0;i<int(sm::Gun::Count);++i){
            const auto gun=sm::Gun(i);
            for(int action=0;action<6;++action){
                if(i==0 && action==2)continue;
                float travel=0,prev[3]{};
                for(int frame=0;frame<=48;++frame){
                    const float u=frame/48.f;
                    vm::Anim a;
                    switch(action){
                        case 0:a.raise=u;break;
                        case 1:a.shot=u*sm::Def(gun).interval;a.shots=1;break;
                        case 2:a.reload=u;break;
                        case 3:a.inspect=u;break;
                        case 4:a.parry=u;break;
                        case 5:a.bob=u*6.283185f;a.bobAmount=1;break;
                    }
                    float tip[3]{};
                    vm::Muzzle(gun,a,{},tip);
                    for(int k=0;k<3;k++){
                        CHECK(std::isfinite(tip[k]) && std::abs(tip[k])<4);
                        if(frame)travel+=std::abs(tip[k]-prev[k]);
                        prev[k]=tip[k];
                    }
                    if(frame%12==0){
                        vm::Drawn d;
                        vm::Build(gun,a,{},d);
                        CHECK(!d.v.empty() && d.v.size()<65536);
                        CHECK(std::all_of(d.ix.begin(),d.ix.end(),[&](auto ix){return ix<d.v.size();}));
                        CHECK(std::all_of(d.v.begin(),d.v.end(),[](const auto& v){
                            return std::isfinite(v.p[0]) && std::isfinite(v.p[1]) && std::isfinite(v.p[2]);
                        }));
                    }
                }
                CHECK(travel>.001f);
            }
        }
    }
    vm::SetLook(oldLook);
    {
        float terrain[24]{};
        terrain[2]=99.f;
        vm::Drawn ring;
        vm::BuildFx(16,vm::Move(0,0,5),.4f,ring,.5f,terrain);
        vm::Finish(ring);
        CHECK(ring.ix.size()==22*3);
        for(auto index:ring.ix) CHECK(index!=3);
    }
    for (int kind=1; kind<=vm::kFxKinds; ++kind) {
        vm::Drawn effect;
        vm::BuildFx(kind,vm::Move(0,0,5),.2f,effect,45.f);
        vm::Finish(effect);
        CHECK(!effect.v.empty() && !effect.ix.empty());
        for (auto index : effect.ix) CHECK(index < effect.v.size());
    }
    return 0;
}

// The game sets the height below which Santa dies once, when it starts, and a level's file changes it only if it names one. Here the mod's real hook
// sits on a stand-in for the game's program with the same call at the same place.
static float g_levelNames = NAN;   // the height in the level's file, NAN: none
static void __fastcall StandInLevelSettings(uint8_t* world, void*) {
    if (!std::isnan(g_levelNames)) memcpy(world + scit::game::kWorldKillHeight, &g_levelNames, 4);
}
static int TestDeadlyHeight() {
    namespace g = scit::game;
    auto* module = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x400000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    CHECK(module);
    const auto jump = [&](uint32_t rva, uint8_t op, const void* to) {
        const int32_t rel = int32_t(static_cast<const uint8_t*>(to) - (module + rva + 5));
        module[rva] = op;
        memcpy(module + rva + 1, &rel, 4);
    };
    jump(g::kRvaLevelSettingsCall, 0xE8, module + g::kRvaLevelSettings);
    module[g::kRvaLevelSettingsCall + 5] = 0xC3;
    jump(g::kRvaLevelSettings, 0xE9, reinterpret_cast<const void*>(&StandInLevelSettings));

    std::vector<uint8_t> world(0x400);
    const auto play = [&](float names) {   // the height in force once the level is there
        g_levelNames = names;
        reinterpret_cast<void(__fastcall*)(uint8_t*, void*)>(module + g::kRvaLevelSettingsCall)(world.data(), nullptr);
        float now = 0.f;
        memcpy(&now, world.data() + g::kWorldKillHeight, 4);
        return now;
    };
    const float first = g::kFirstKillHeight;
    memcpy(world.data() + g::kWorldKillHeight, &first, 4);
    // Without the mod: Home at Last, First Carrots, The Great Clockwork. Its lower floors are at 2 m.
    CHECK(play(10.f) == 10.f && play(NAN) == 10.f && play(NAN) == 10.f);

    g::Init(reinterpret_cast<uintptr_t>(module), true);
    scit::gameplay::pit::Install();
    g::Init(0, false);
    CHECK(play(10.f) == 10.f);           // a level's own height counts
    CHECK(play(NAN) == -1.f);            // and stays in that level
    CHECK(play(NAN) == -1.f);
    CHECK(play(-3.f) == -3.f && play(26.9f) == 26.9f && play(NAN) == -1.f);
    VirtualFree(module, 0, MEM_RELEASE);
    return 0;
}

static int TestRide() {
    namespace rd = scit::gameplay::ride;
    constexpr double kPi = 3.14159265358979;
    const auto turn = [](char axis, double a, rd::V3 at) {
        const double s = std::sin(a / 2), c = std::cos(a / 2);
        return rd::FromQuat(axis == 'x' ? s : 0, axis == 'y' ? s : 0, axis == 'z' ? s : 0, c, at);
    };
    struct Platform { const char* name; std::function<rd::Frame(double)> at; rd::V3 stand; };
    const Platform platforms[] = {
        { "board on ropes", [&](double t) { return turn('z', kPi / 6 * std::sin(2 * kPi * t / 6), { 3, 40, -7 }); }, { 1.5, -22.6, 0.4 } },
        { "mover", [&](double t) { return turn('y', 0, { 3.3 * t, 2, 0 }); }, { 0.5, 0, 0.5 } },
        { "rising mover", [&](double t) { return turn('y', 0, { 0, 2 + 3.3 * t, 0 }); }, { 0.5, 0, 0.5 } },
        { "spinning trunk", [&](double t) { return turn('y', -130 * kPi / 180 * t, { 1, 2, 3 }); }, { 2.5, 0, 0 } },
    };
    {   // there and back, and the same handedness as the game's axes
        const rd::Frame f = turn('y', kPi / 2, { 1, 2, 3 });
        CHECK(rd::Len(f.World({ 0, 0, 1 }) - rd::V3{ 2, 2, 3 }) < 1e-9 && rd::Len(f.Local(f.World({ 4, 5, 6 })) - rd::V3{ 4, 5, 6 }) < 1e-9 && f.Sane());
    }
    for (const Platform& p : platforms) for (int fps : { 30, 60, 75, 120, 144, 240, 0 }) for (double walk : { 0.0, 4.0 }) {   // 0 = uneven
        rd::Follow follow;
        rd::Frame target = p.at(0), phys = target;
        rd::V3 local = p.stand, feet = target.World(local), lastDrawn, lastPlace;
        double t = 0, left = 0, worst = 0, worstReal = 0, snap = 0;
        bool on = false;
        rd::V3 lastReal;
        for (int n = 0; t < 6.0; ++n) {
            const double dt = fps ? 1.0 / fps : 1.0 / (90 + 60 * std::sin(n * 1.7));
            int steps = 0;
            for (left += dt; left > 0.95 / 60 && steps < 3; left -= 1.0 / 60, ++steps) {
                on = t > 1.0 && t < 5.0;                       // lands after 1 s, jumps off after 5
                if (t < 5.0) {
                    if (on) local.x += walk * std::cos(t * 2) / 60;
                    feet = phys.World(local);
                }
                follow.Step(on ? &p : nullptr, phys, feet);
                phys = target;
            }
            t += dt;
            target = p.at(t);
            const rd::V3 before = follow.Offset(), drawn = feet + follow.Picture(dt, steps, on ? &target : nullptr, feet);
            const rd::V3 place = target.Local(drawn), real = target.Local(feet);
            if (t > 1.3 && t < 5.0) {
                worst = std::max(worst, rd::Len(place - lastPlace) - walk * dt);
                worstReal = std::max(worstReal, rd::Len(real - lastReal) - walk * dt);
            }
            if (t > 5.05) snap = std::max(snap, rd::Len(follow.Offset() - before) - dt * 12);
            if (t > 5.2) CHECK(rd::Len(follow.Offset()) < 1e-9 && !follow.Active());
            lastPlace = place;
            lastReal = real;
            lastDrawn = drawn;
        }
        CHECK(worst < 0.012);        // the game itself: up to 17 cm at 144 fps, see the line below
        if (walk == 0.0) CHECK(worst < 1e-6);
        CHECK(snap < 0.02);
        if (fps == 144 && walk == 0.0) std::printf("  ride, %s at 144 fps: %.1f cm from picture to picture, %.1f without the fix\n", p.name, worst * 100, worstReal * 100);
    }
    {   // a respawn far away is not a ride
        rd::Follow follow;
        const rd::Frame f = turn('y', 0, { 0, 0, 0 });
        follow.Step(&f, f, { 1, 0, 0 });
        follow.Picture(1.0 / 60, 1, &f, { 1, 0, 0 });
        CHECK(rd::Len(follow.Picture(1.0 / 60, 0, &f, { 50, 0, 0 })) < 1e-9);
    }
    return 0;
}

// Without arguments: everything, in this order. With names: those groups only, so ctest can run independent parts side by side
// (CMakeLists.txt; "--rest a b c" = all but those, so a new group can't be forgotten).
// v85: the backdrop's level plan (route, floating props, bases) and the light floor patch.
int TestBackdrop() {
    namespace bd = scit::rendering::backdrop;
    levelwalk::Elements el;
    levelwalk::ElementInfo floor;
    floor.kind = levelwalk::kFloor; floor.name = "Snow_Full"; floor.boxes.push_back({ 0, 0, 1.5f, 1.5f, -1.f, 0.f });
    el.info[10] = floor;
    levelwalk::ElementInfo house;
    house.kind = levelwalk::kDeco; house.name = "House_01"; house.hasVisual = true; house.visual = { 0, 0, 3.f, 2.f, -3.5f, 5.f };
    el.info[292] = house;
    levelwalk::ElementInfo tree = house;
    tree.name = "DECO_Fir_Tree"; tree.visual = { 0, 0, 1.5f, 1.5f, -1.5f, 6.f };
    el.info[311] = tree;
    levelwalk::ElementInfo save;
    save.kind = levelwalk::kSave; save.name = "Savepoint";
    el.info[50] = save;
    level::Level lv;
    const auto put = [&](uint32_t id, float x, float y, float z) { level::Record r; r.element = id; r.a = { x, y, z }; r.b = r.a; lv.records.push_back(r); };
    for (int i = 0; i < 6; ++i) put(10, float(i) * 3.f, 4.f, 0.f);   // a path at 4 m
    put(10, 30.f, 1.f, 0.f);                                         // a lower step at 1 m
    put(50, 30.f, 1.f, 0.f);
    put(292, 6.f, 7.5f, 0.f);       // a house standing on the path (its mesh 3.5 m into the floor)
    put(292, 9.f, 2.f, 12.f);       // a house hanging beside the path
    put(311, 200.f, -3.f, 200.f);   // a tree far away, hanging
    const float spawn[3] = { 0.f, 4.5f, 0.f };
    memcpy(lv.trailer + 8, spawn, sizeof spawn);
    const bd::plan::Plan p = bd::plan::Make(lv, el);
    CHECK(p.route);
    CHECK(std::fabs(p.routeLow - 1.f) < 0.01f);    // the checkpoint's step
    CHECK(p.props.size() == 3);
    CHECK(!p.props[0].floating);
    CHECK(p.props[1].floating && !p.props[1].stray);
    CHECK(p.props[2].floating && p.props[2].stray);
    CHECK(p.floating == 2 && p.strays == 1);
    CHECK(p.columns.empty() && p.markers.empty());   // all of it fits the game's box of 12 m, and nothing in it is a marker
    {   // What the game leaves out of the view although it could be seen (rendering/draw_reach.hpp), and the smoke's marker.
        levelwalk::Elements big;
        levelwalk::ElementInfo hill = house;
        hill.name = "Hill_01_Large"; hill.visual = { 1.f, 0, 17.f, 15.f, -14.f, 9.f };
        big.info[1] = hill;
        levelwalk::ElementInfo wheel = hill;
        wheel.name = "Swing"; wheel.cls = "SelfRotating"; wheel.visual = { 0, 0, 1.f, 1.f, -20.f, 0.f };
        big.info[2] = wheel;
        levelwalk::ElementInfo lift = hill;
        lift.cls = "Mover";
        big.info[3] = lift;
        levelwalk::ElementInfo smoke = house;
        smoke.name = "Smoke"; smoke.resource = "blade_dummy.crf"; smoke.visual = { 0, 0, .5f, .5f, 0.f, 0.f };
        big.info[4] = smoke;
        level::Level hills;
        const auto place = [&](uint32_t id, float x, float y, float z) { level::Record r; r.element = id; r.a = { x, y, z }; r.b = r.a; hills.records.push_back(r); };
        place(1, -40.f, 3.f, 13.f);
        place(2, 100.f, 50.f, 0.f);
        place(3, 200.f, 0.f, 0.f);
        place(4, 7.f, 1.f, 8.f);
        const bd::plan::Plan h = bd::plan::Make(hills, big);
        CHECK(h.markers.size() == 1 && h.markers[0].x == 7.f);
        CHECK(h.columns.size() == 2);                                  // not the lift: what moves is always drawn
        if (h.columns.size() == 2) {
            CHECK(h.columns[0].x == -6 && h.columns[0].z == 2);        // cut towards 0, as the game does (-40 / 6 = -6.7)
            float box[6] = { -48.f, -9.f, 0.f, -24.f, 15.f, 24.f };    // the game's own for that column
            CHECK(bd::plan::Widen(h.columns[0], box));
            CHECK(box[0] <= -56.f && box[3] >= -22.f && box[1] <= -11.f && box[4] == 15.f && box[2] <= -2.f && box[5] >= 28.f);
            CHECK(!bd::plan::Widen(h.columns[0], box));                // once is enough
            CHECK(h.columns[1].box.y1 >= 70.f && h.columns[1].box.x0 <= 80.f);   // a swing points anywhere
        }
    }
    {   // Grounded scenery: Full has walls, hills and houses' own stones, Partial none of them.
        levelwalk::Elements many = el;
        levelwalk::ElementInfo wall = floor;
        wall.kind = levelwalk::kOther; wall.name = "Wall_Length_End"; wall.hasVisual = true; wall.visual = { 0, 0, 1.5f, 1.5f, -3.f, 0.f };
        wall.foot = { { -1.5f, -1.5f, 1.5f, -1.5f } };
        many.info[20] = wall;
        levelwalk::ElementInfo hill = house;
        hill.name = "Hill_01"; hill.visual = { 0, 0, 8.f, 8.f, -6.f, 6.f };
        many.info[21] = hill;
        many.info[292].foot = { { -2, -1, 2, -1 }, { 2, 1, -2, 1 } };
        level::Level more = lv;
        for (const auto& [id, x] : { std::pair{ 20u, 60.f }, { 21u, 100.f } }) { level::Record r; r.element = id; r.a = { x, 4.f, 30.f }; r.b = r.a; more.records.push_back(r); }
        const bd::plan::Plan full = bd::plan::Make(more, many, true), part = bd::plan::Make(more, many, false);
        const auto count = [](const bd::plan::Plan& q, bd::plan::Kind k) { return std::count_if(q.props.begin(), q.props.end(), [&](const bd::plan::Prop& r) { return r.kind == k; }); };
        CHECK(full.feet && count(full, bd::plan::Kind::Wall) == 1 && count(full, bd::plan::Kind::Hill) == 1 && full.faded.size() == 4);
        CHECK(!part.feet && part.props.size() == 3 && part.faded.empty());
        CHECK(!full.props[1].foot.empty() && part.props[1].foot.empty());
        // A wall over a way through stays as it is: two floors under it, a jump apart. And no hill's snow over a floor.
        level::Level hall = more;
        for (const float z : { 26.f, 31.f }) { level::Record r; r.element = 10; r.a = { 60.f, -2.f, z }; r.b = r.a; hall.records.push_back(r); }
        CHECK(count(bd::plan::Make(hall, many, true), bd::plan::Kind::Wall) == 0);
        hall.records.back().a.z = 60.f;   // the other floor is far away now: no way through
        CHECK(count(bd::plan::Make(hall, many, true), bd::plan::Kind::Wall) == 1);
        // Nor does a tower's foot that stands in a roof: a floor on both sides of it.
        level::Level roof = more;
        for (const float z : { 27.f, 30.f }) { level::Record r; r.element = 10; r.a = { 60.f, 4.f, z }; r.b = r.a; roof.records.push_back(r); }
        CHECK(count(bd::plan::Make(roof, many, true), bd::plan::Kind::Wall) == 0);
        // A gateway: the same wall between two that go deeper stays open; between one of them and nothing it goes down.
        {
            levelwalk::Elements gate = many;
            levelwalk::ElementInfo post = wall;
            post.name = "Wall_Single"; post.visual = { 0, 0, 1.f, 1.f, -9.f, -3.f };
            post.foot = { { -1.f, -1.f, 1.f, -1.f } };
            gate.info[22] = post;
            level::Level open = more;
            for (const float x : { 57.8f, 62.2f }) { level::Record r; r.element = 22; r.a = { x, 4.f, 28.5f }; r.b = r.a; open.records.push_back(r); }
            const auto lintels = [&](const level::Level& l) { const bd::plan::Plan q = bd::plan::Make(l, gate, true); return std::count_if(q.props.begin(), q.props.end(), [](const bd::plan::Prop& r) { return r.element == 20; }); };
            CHECK(lintels(open) == 0);
            open.records.back().a.x = 90.f;
            CHECK(lintels(open) == 1);
            CHECK(bd::plan::HouseFade(true).left < bd::plan::HouseFade(false).left);   // softer by day
        }
        // A wall goes on as light as the piece above it ends, at each end of its edge.
        {
            bd::plan::Plan q; bd::plan::Prop w2; w2.kind = bd::plan::Kind::Wall; w2.record = 7; w2.foot = { { 0.f, 0.f, 3.f, 0.f, 1, 0.f, 0.f, 1.f, 0.f } };
            q.props.push_back(w2);
            level::Lightmap lm; lm.pages = { "a" }; lm.entries = { { 7, 0, 0.f, 0.f, 0.1f, 0.1f, 0 }, { 7, 1, 0.5f, 0.5f, 0.25f, 0.25f, 0 } };
            CHECK(bd::plan::LightFeet(q, lm, [](uint32_t, float x, float) { return x; }) == 2);
            CHECK(std::fabs(q.props[0].foot[0].la - 0.5f) < 0.001f && std::fabs(q.props[0].foot[0].lb - 0.75f) < 0.001f);
            CHECK(bd::plan::LightFeet(q, lm, [](uint32_t, float, float) { return -1.f; }) == 0);
            std::vector<bd::plan::Corner> down; bd::plan::WallDown(down, q.props[0].foot[0], 10.f, 0.f, 0, 0.f, 0.22f);
            CHECK((down[0].colour >> 16 & 255) == 100 && (down[1].colour >> 16 & 255) == 150);
            CHECK((down.back().colour >> 16 & 255) < 70);
            // v120: it meets the piece above exactly and then runs 3 cm further in, so that it never lies in the plane of a lower
            // floor's wall; round a corner of its own piece both walls still meet.
            const std::vector<levelwalk::Edge> square{ { 1.f, -1.f, -1.f, -1.f }, { 1.f, 1.f, 1.f, -1.f }, { -1.f, 1.f, 1.f, 1.f }, { -1.f, -1.f, -1.f, 1.f } };
            for (size_t i = 0; i < 4; ++i) {
                const bd::plan::Inward in = bd::plan::InwardOf(square, i);
                std::vector<bd::plan::Corner> wall3; bd::plan::WallDown(wall3, square[i], 10.f, 0.f, 0, 0.5f, 0.22f, &in);
                CHECK(std::fabs(square[i].ax + in.ax) < 0.971f && std::fabs(std::fabs(square[i].ax + in.ax) - 0.97f) < 0.001f && std::fabs(std::fabs(square[i].az + in.az) - 0.97f) < 0.001f);
                CHECK(std::fabs(std::fabs(square[i].bx + in.bx) - 0.97f) < 0.001f && std::fabs(std::fabs(square[i].bz + in.bz) - 0.97f) < 0.001f);
                for (const bd::plan::Corner& c : wall3) {
                    const float most = std::max(std::fabs(c.x), std::fabs(c.z));
                    CHECK(c.y > 9.99f ? most == 1.f : c.y <= 9.7501f && std::fabs(most - 0.97f) < 0.001f);
                }
                CHECK(wall3.back().y == 0.f || wall3[wall3.size() - 2].y == 0.f);
            }
        }
        // The night's light (100, -40): it comes from above and from -z, hardly from the side (seen in the game on 4-4's pillars).
        float way[3]; bd::plan::ToSun(100.f * 0.0174533f, -40.f * 0.0174533f, way);
        CHECK(std::fabs(way[0] - 0.133f) < 0.002f && std::fabs(way[1] - 0.643f) < 0.002f && std::fabs(way[2] + 0.754f) < 0.002f);
        level::Level slope = more;
        { level::Record r; r.element = 10; r.a = { 110.f, -6.f, 30.f }; r.b = r.a; slope.records.push_back(r); }
        CHECK(count(bd::plan::Make(slope, many, true), bd::plan::Kind::Hill) == 0);
    }
    std::vector<bd::plan::Corner> corners;
    bd::plan::Bases(p, -10.f, false, corners);
    CHECK(!corners.empty() && corners.size() % 3 == 0);
    float lowest = 1e9f, highest = -1e9f;
    for (const auto& c : corners) { lowest = std::min(lowest, c.y); highest = std::max(highest, c.y); }
    CHECK(lowest <= -10.f && highest <= 9.f);       // from the feet down into the mist
    const size_t all = corners.size();
    bd::plan::Bases(p, -10.f, true, corners);       // the far one hidden: no base for it
    CHECK(corners.size() < all && !corners.empty());
    // v86: the valley floor: under the hanging house, never up to the route, falling away by the path.
    const bd::plan::Field field = bd::plan::MakeField(p);
    CHECK(field.Valid() && field.level.size() == size_t(field.nx) * size_t(field.nz));
    const bd::plan::Valley valley = bd::plan::MakeValley(field, p.routeLow, -16.f, false);
    const float under = bd::plan::GroundAt(valley, 9.f, 12.f), byPath = bd::plan::GroundAt(valley, 6.f, 0.f);
    std::printf("  valley: under the house %.2f, by the path %.2f, deep %.2f, route %.2f\n", double(under), double(byPath), double(valley.deep), double(p.routeLow));
    for (float y : valley.h) CHECK(y <= p.routeLow - 2.5f);
    bd::plan::Valley bank;
    bank.cell = 4; bank.nx = bank.nz = 2; bank.deep = -20;
    bank.h = { 0, -8, -8, 0 };
    CHECK(bd::plan::GroundAt(bank, 2, 2) == -8);
    CHECK(bd::plan::GroundUnder(bank, 1, 1, 1, 1) == -8);
    bd::plan::Plan bankPlan;
    bankPlan.props.push_back({ bd::plan::Kind::House, 292, { 1, 0, 1 }, { 0, 2, 0, 2, -5, 2 }, true, false });
    const auto houseField = bd::plan::MakeField(bankPlan);
    const auto snowBank = bd::plan::MakeValley(houseField, 10.f, -16.f, false);
    const float wallSnow = bd::plan::GroundAt(snowBank, 1, 1);
    CHECK(wallSnow > -5.f && wallSnow < -1.5f);
    CHECK(*std::min_element(snowBank.shade.begin(), snowBank.shade.end()) < 0.75f);
    bankPlan.props.front().stray = true;
    const auto hidden = bd::plan::MakeValley(bd::plan::MakeField(bankPlan), 10.f, -16.f, true);
    CHECK(*std::min_element(hidden.shade.begin(), hidden.shade.end()) == 1.f);
    bd::plan::Bases(bankPlan, -16, false, corners, &bank);
    CHECK(corners.size() == 30 && corners[2].y < -7);   // four walls and (v89) a top
    bool roofed = false;   // v89: the top: two triangles flat at the walls' upper edge
    for (size_t c = 24; c + 2 < corners.size(); c += 3) roofed = roofed || (corners[c].y == corners[c + 1].y && corners[c].y == corners[c + 2].y && corners[c].y == corners[0].y);
    CHECK(roofed);
    CHECK(under <= p.routeLow - 2.5f && under > valley.deep + 1.f);
    CHECK(std::fabs(byPath - valley.deep) < 0.01f);
    CHECK(std::fabs(bd::plan::GroundAt(valley, 9000.f, 0.f) - valley.deep) < 0.01f);
    const float snow[3] = { 0.5f, 0.5f, 0.6f };
    std::vector<bd::plan::Corner> ground;
    bd::plan::Ground(valley, snow, ground);
    CHECK(!ground.empty() && ground.size() % 3 == 0);
    bd::plan::Bases(p, -16.f, false, corners, &valley);
    for (const auto& c : corners) CHECK(c.y >= valley.deep - 2.f);
    CHECK(!p.tall);   // a 3 m climb
    // v89: a tower: a route from 0 to 40 m, a tree low beside it, a house 30 m up, a platform at 25 m with nothing
    // under it, and a cut trunk (Tree_Top on a Tree) hanging open at 18 m.
    {
        level::Level tw = lv;
        tw.records.clear();
        const auto putT = [&](uint32_t id, float x, float y, float z) { level::Record r; r.element = id; r.a = { x, y, z }; r.b = r.a; tw.records.push_back(r); };
        for (int i = 0; i < 8; ++i) putT(10, float(i) * 3.f, 0.f, 0.f);          // the ground floor
        for (int i = 0; i < 6; ++i) putT(10, 40.f + float(i) * 3.f, 25.f, 0.f);  // a platform 25 m up, over open space
        putT(10, 40.f, 40.f, 30.f);                                              // the top
        putT(50, 0.f, 0.f, 0.f);
        putT(50, 40.f, 40.f, 30.f);
        putT(311, 6.f, -1.f, 14.f);       // a tree beside the ground floor
        putT(311, 46.f, -1.f, 10.f);      // and one low near the platform
        putT(292, 52.f, 33.5f, 30.f);     // a house hanging 30 m up
        levelwalk::ElementInfo top = floor, mid = floor;
        top.name = "Tree_Top"; top.kind = levelwalk::kFloor; top.hasVisual = true; top.visual = { 0, 0, 2.f, 2.f, -1.f, 0.f };
        top.boxes = { { 0, 0, 2.f, 2.f, -1.f, 0.f } };
        mid.name = "Tree"; mid.kind = levelwalk::kFloor; mid.hasVisual = true; mid.visual = { 0, 0, 2.f, 2.f, -12.f, 0.f };
        mid.boxes = { { 0, 0, 2.f, 2.f, -12.f, 0.f } };
        el.info[400] = top;
        el.info[401] = mid;
        putT(400, 20.f, 30.f, 30.f);
        putT(401, 20.f, 29.f, 30.f);      // its stack ends open at 17 m
        memcpy(tw.trailer + 8, spawn, sizeof spawn);
        const bd::plan::Plan t = bd::plan::Make(tw, el);
        std::printf("  tower: floors %.1f..%.1f, tall %d, %zu props\n", double(t.routeLow), double(t.routeHigh), int(t.tall), t.props.size());
        CHECK(t.tall && t.routeLow <= 0.01f && t.routeHigh >= 39.9f);
        const bd::plan::Prop* trunk = nullptr;
        for (const auto& pr : t.props) if (pr.kind == bd::plan::Kind::Trunk) trunk = &pr;
        CHECK(trunk && trunk->floating && trunk->piece && !trunk->stray);
        CHECK(trunk && std::fabs(trunk->box.y0 - 17.f) < 0.01f && trunk->pos.y == 29.f);   // the stack's lowest piece
        const bd::plan::Field tf = bd::plan::MakeField(t), every = bd::plan::MakeField(t, 4.f, true);
        const float mist = t.routeLow - 19.5f;
        const bd::plan::Valley tv = bd::plan::MakeValley(tf, t.routeLow, mist, false), old = bd::plan::MakeValley(every, t.routeLow, mist, false);
        // Under the platform 25 m up: no hole in the snow any more (before v89 there was one).
        CHECK(tv.Valid() && bd::plan::GroundAt(tv, 46.f, 4.f) > tv.deep + 1.f);
        CHECK(bd::plan::GroundAt(old, 46.f, 4.f) < bd::plan::GroundAt(tv, 46.f, 4.f) - 1.f);
        // By the ground floor it still falls away.
        CHECK(std::fabs(bd::plan::GroundAt(tv, 9.f, 0.f) - tv.deep) < 0.01f);
        std::vector<bd::plan::Range> ranges;
        std::vector<bd::plan::Base> kinds;
        bd::plan::Bases(t, mist, false, corners, &tv, &ranges, &kinds);
        CHECK(kinds.size() == t.props.size());
        for (size_t i = 0; i < t.props.size(); ++i) {
            const auto& pr = t.props[i];
            float lowest = 1e9f;
            for (const auto& r : ranges) if (r.prop == i) for (uint32_t c = r.first; c < r.first + r.count; ++c) lowest = std::min(lowest, corners[c].y);
            if (pr.kind == bd::plan::Kind::House) {   // 30 m up: an island 4 to 7 m deep, not a 30 m column
                CHECK(kinds[i] == bd::plan::Base::Island);
                CHECK(pr.box.y0 - lowest > 3.5f && pr.box.y0 - lowest < 7.6f);
            }
            if (pr.kind == bd::plan::Kind::Tree) CHECK(kinds[i] == bd::plan::Base::Pillar || kinds[i] == bd::plan::Base::None);   // low: as before
            if (pr.kind == bd::plan::Kind::Trunk) CHECK(kinds[i] == bd::plan::Base::Trunk && lowest < pr.box.y0 - 10.f);       // on down as a trunk
        }
        size_t sum = 0;
        for (const auto& r : ranges) { CHECK(r.first == sum); sum += r.count; }   // in order, covering every corner
        CHECK(sum == corners.size());
        // v94: the trunk's base is as wide as the trunk (it was a pole of 0.42 of it), and dark.
        float trunkBase = 1e9f;   // how deep the trunk's own base goes (into the valley's ground)
        for (size_t i = 0; i < t.props.size(); ++i) {
            if (t.props[i].kind != bd::plan::Kind::Trunk) continue;
            float widest = 0.f;
            for (const auto& r : ranges) if (r.prop == i) {
                CHECK(r.kind == bd::plan::Base::Trunk);
                for (uint32_t c = r.first; c < r.first + r.count; ++c) {
                    widest = std::max(widest, std::hypot(corners[c].x - 20.f, corners[c].z - 30.f));
                    trunkBase = std::min(trunkBase, corners[c].y);
                }
            }
            CHECK(widest > 1.85f && widest < 2.3f);   // its box is 2 m round
        }
        for (const auto& c : corners) CHECK(((c.colour >> 16) & 0xFF) < 0x80 && (c.colour & 0xFF) < 0x80);   // no bright stone, rock or snow
        // v94: the game's trunk copied on down from the stack's lowest piece into the mist; a capped stack (a
        // platform, Tree_Top) gets no crown.
        CHECK(trunk && trunk->scale == 6.3f && trunk->capped && !trunk->crown && !trunk->lowEnd && trunk->stack.size() == 2);
        CHECK(t.trunkMids.size() == 1 && t.firs.empty());
        std::vector<bd::plan::Echo> echoes;
        bd::plan::Echoes(t, mist, &tv, true, echoes);
        CHECK(!echoes.empty());
        float deepest = 1e9f;
        for (const auto& e : echoes) {
            CHECK(e.mesh == 0 && std::fabs(e.rows[1][1] - 6.3f) < 1e-4f && std::fabs(e.rows[0][3] - 20.f) < 1e-4f && std::fabs(e.rows[2][3] - 30.f) < 1e-4f);
            CHECK(e.rows[1][3] <= 29.f - 12.f + 0.16f);   // starts inside the middle piece's last 15 cm, then on down
            deepest = std::min(deepest, e.rows[1][3] - bd::plan::kTrunkUnit * 6.3f);
        }
        CHECK(deepest <= trunkBase + 0.01f && deepest < trunk->box.y0 - 10.f);   // as deep as its own base went
        bd::plan::Echoes(t, mist, nullptr, true, echoes);   // with no valley: into the mist
        deepest = 1e9f;
        for (const auto& e : echoes) deepest = std::min(deepest, e.rows[1][3] - bd::plan::kTrunkUnit * 6.3f);
        CHECK(deepest < mist + 0.01f);
        // Two open stacks: one rising 20 m over everything (its top gets a fir), one by the ground floor (none).
        level::Level tw2 = tw;
        levelwalk::ElementInfo end = mid;
        end.name = "Tree_End_Big"; end.visual = { 0, 0, 2.f, 2.f, -6.f, 0.f };
        el.info[402] = end;
        const auto putT2 = [&](uint32_t id, float x, float y, float z) { level::Record r; r.element = id; r.a = { x, y, z }; r.b = r.a; tw2.records.push_back(r); };
        putT2(401, 90.f, 60.f, 70.f); putT2(401, 90.f, 48.f, 70.f); putT2(402, 90.f, 36.f, 70.f);
        putT2(401, 10.f, 1.f, 12.f);
        const bd::plan::Plan t2 = bd::plan::Make(tw2, el);
        int crowned = 0, open = 0;
        for (const auto& pr : t2.props) {
            if (pr.kind != bd::plan::Kind::Trunk) continue;
            if (std::fabs(pr.pos.x - 90.f) < 0.1f) { CHECK(pr.crown && pr.lowEnd && pr.scale == 8.4f && pr.pos.y == 36.f); ++crowned; }
            if (std::fabs(pr.pos.x - 10.f) < 0.1f) { CHECK(!pr.crown && !pr.capped); ++open; }
        }
        CHECK(crowned == 1 && open == 1);
        bd::plan::Echoes(t2, mist, nullptr, true, echoes);
        int firs = 0;
        for (const auto& e : echoes) {
            if (e.mesh != 1) continue;
            ++firs;
            const float s = bd::plan::kCrownScale * 8.4f;
            CHECK(std::fabs(e.rows[1][1] - s) < 1e-3f && e.rows[1][3] > 60.f && e.rows[1][3] < 61.f);   // on the top, the game's giant fir 3.5 times its trunk
            CHECK(std::fabs(std::hypot(e.rows[0][0], e.rows[0][2]) - s) < 1e-3f);
        }
        CHECK(firs == 1);
        bd::plan::Echoes(t2, mist, nullptr, false, echoes);   // no crowns outside first person
        for (const auto& e : echoes) CHECK(e.mesh == 0);
        // The end piece's copy starts in its lower half, so its fringe shows the trunk through its gaps.
        bool endCopied = false;
        for (const auto& e : echoes) if (std::fabs(e.rows[0][3] - 90.f) < 0.1f && e.rows[1][3] < 36.f && e.rows[1][3] > 36.f - bd::plan::kTrunkEnd * 8.4f) endCopied = true;
        CHECK(endCopied);
        // v95: a stump (Tree_Short_Small) on the ground floor under its cut top (as in 2-2 and 3-1): one trunk that
        // stands on the floor, with nothing on down under it. Before, the flat top alone hung 3.5 m up, and a brown
        // base or the game's trunk went on down through the stump.
        level::Level tw3 = tw;
        levelwalk::ElementInfo stump = mid, cut = top;
        stump.name = "Tree_Short_Small"; stump.visual = { 0, 0, 2.f, 2.f, -4.f, 0.f }; stump.boxes = { { 0, 0, 2.f, 2.f, -4.f, 0.f } };
        cut.name = "Tree_Top_Small"; cut.visual = { 0, 0, 2.f, 2.f, 0.f, 0.f };
        el.info[403] = stump;
        el.info[404] = cut;
        const auto putT3 = [&](uint32_t id, float x, float y, float z) { level::Record r; r.element = id; r.a = { x, y, z }; r.b = r.a; tw3.records.push_back(r); };
        putT3(404, 3.f, 3.5f, 0.f);
        putT3(403, 3.f, 3.5f, 0.f);
        const bd::plan::Plan t3 = bd::plan::Make(tw3, el);
        int stumps = 0;
        for (const auto& pr : t3.props) {
            if (pr.kind != bd::plan::Kind::Trunk || std::fabs(pr.pos.x - 3.f) > 0.1f) continue;
            CHECK(!pr.floating && pr.capped && pr.stack.size() == 2 && std::fabs(pr.box.y0 + 0.5f) < 0.01f && pr.scale == 4.2f);
            ++stumps;
        }
        CHECK(stumps == 1);
        bd::plan::Echoes(t3, mist, nullptr, true, echoes);
        for (const auto& e : echoes) CHECK(std::fabs(e.rows[0][3] - 3.f) > 0.1f);
        CHECK(bd::plan::TrunkPiece("Tree_Short") && bd::plan::TrunkPiece("Tree_Short_Big") && bd::plan::TrunkPiece("Tree_Top_Big"));
        CHECK(!bd::plan::TrunkPiece("Tree_Small_Short_Rotating") && !bd::plan::TrunkPiece("Capsule_Tree_A") && !bd::plan::TrunkPiece("Fir_Tree"));
    }
    // The mist under the route.
    bd::mist::Fog own{};
    own.heightFrom = -20.f; own.heightSpan = 18.f;
    const float sky[6] = { 0.6f, 0.6f, 3.f, 0, 0, 0.1f };
    const bd::mist::Fog soft = bd::mist::Make(own, sky, 1, true, 1.f), bright = bd::mist::Make(own, sky, 2, true, 1.f);
    for (int strength : { 1, 2 }) {
        const auto normal = bd::mist::Make(own, sky, strength, true, 1.f);
        const auto dark = bd::mist::Make(own, sky, strength, true, 1.f, true);
        CHECK(dark.heightFrom == normal.heightFrom && dark.heightSpan == normal.heightSpan);
        for (int i = 0; i < 3; ++i) CHECK(std::fabs(dark.colour[i] - normal.colour[i] * 0.72f) <= 0.002f);   // v99: a night is dark blue as it is
    }
    scit::core::ModConfig settings, copy;
    CHECK(!settings.world_dark_mist);
    settings.world_dark_mist = true;
    scit::core::CopyShared(copy, scit::core::ParseConfigToml(scit::core::SerializeConfigToml(settings)).config);   // v90: shared, no longer Blizzard's
    CHECK(copy.world_dark_mist);
    CHECK(std::fabs(soft.heightFrom + soft.heightSpan - (-1.3f)) < 0.11f);   // v99: a night's lies deeper than a day's
    {
        bd::mist::Fog haze = own;
        haze.colour[0] = 0.6f; haze.colour[1] = 0.75f; haze.colour[2] = 0.82f;
        const auto day = bd::mist::Make(haze, sky, 1, true, 1.f);
        CHECK(std::fabs(day.heightFrom + day.heightSpan - (-0.5f)) < 0.11f && day.heightSpan < soft.heightSpan);
        for (int i = 0; i < 3; ++i) CHECK(std::fabs(day.colour[i] - haze.colour[i]) < 1e-6f);
        // Blue, and well under the light of the path (its snow has about 0.35 0.47 0.6).
        CHECK(bright.colour[2] > 2.5f * bright.colour[1] && bright.colour[1] >= bright.colour[0] && bright.colour[2] < 0.2f);
        const auto snowNight = bd::plan::SnowAtNight(bright.colour);
        for (int i = 0; i < 3; ++i) CHECK(snowNight.c[i] > bright.colour[i]);
        CHECK(snowNight.c[1] < 0.2f && snowNight.c[2] < 0.42f);
    }
    {   // v99: villages: a flat field of 200 x 200 m with a path across its middle.
        bd::plan::Field f;
        f.nx = f.nz = 51; f.cell = 4.f;
        f.level.resize(51 * 51); f.nearAll.assign(51 * 51, 100.f); f.nearKept = f.nearAll; f.heightAll.assign(51 * 51, -5.f); f.heightKept = f.heightAll;
        for (int k = 0; k < 51; ++k) for (int i = 0; i < 51; ++i) f.level[size_t(k) * 51 + i] = std::fabs(float(i - 25)) * 4.f;
        bd::plan::Valley v = bd::plan::MakeValley(f, 0.f, -20.f, false), again = v;
        const std::vector<float> before = v.h;
        const auto all = bd::plan::Villages(f, v, 0.f), twice = bd::plan::Villages(f, again, 0.f);
        CHECK(all.size() > 3 && all.size() == twice.size());
        for (size_t i = 0; i < all.size(); ++i) {
            CHECK(all[i].x == twice[i].x && all[i].y == twice[i].y);          // the same every time
            CHECK(std::fabs(all[i].x - 100.f) > 11.f && all[i].y < -6.f);     // away from the path, and far below it
            CHECK(all[i].y > v.deep + 1.f);                                   // on its hill, not in the thick of the mist
        }
        for (size_t c = 0; c < before.size(); ++c) CHECK(v.h[c] >= before[c] && (f.level[c] > 5.f || v.h[c] == before[c]));
        std::vector<bd::plan::Corner> ground, built;
        std::vector<bd::plan::Glow> glows;
        const float snow[3] = { 0.1f, 0.14f, 0.3f };
        bd::plan::Ground(v, snow, ground, 0.9f);
        const auto plainGround = ground;
        bd::plan::BuildVillages(all, v, snow, ground, built, glows);
        CHECK(glows.size() == all.size() * 4 && built.size() % 3 == 0 && !built.empty());
        int lit = 0, warm = 0;
        for (const auto& c : built) lit += (c.colour >> 24) == 0x1F;
        for (size_t c = 0; c < ground.size(); ++c) { warm += ground[c].colour != plainGround[c].colour; CHECK((ground[c].colour >> 24) == 0xFF); }
        CHECK(lit == int(all.size()) * 6 * 6 && warm > 0);                    // six windows each
        const float eye[3] = { 100.f, 5.f, 100.f };
        const auto shine = bd::plan::Shine(glows, eye);
        CHECK(!shine.empty() && shine.size() % 36 == 0);
        for (const auto& c : shine) CHECK(std::isfinite(c.x) && std::isfinite(c.y) && std::isfinite(c.z));
        const auto sheets = bd::Sheets(eye, -20.f);
        CHECK(sheets.size() == 18);
        for (const auto& c : sheets) CHECK(c.y > -20.f && c.y < -15.f);
        CHECK(sheets.front().y < sheets.back().y);                            // from above: the lowest first
        int n = 0;
        const auto cloud = bd::CloudPixels(n);
        CHECK(n == 128 && cloud.size() == 128 * 128 && *std::max_element(cloud.begin(), cloud.end()) > *std::min_element(cloud.begin(), cloud.end()) + 60);
    }
    CHECK(bright.heightFrom + bright.heightSpan > soft.heightFrom + soft.heightSpan);
    const bd::mist::Fog old = bd::mist::Make(own, sky, 1);
    CHECK(std::fabs(old.heightFrom - (-15.f)) < 0.01f);   // without a route: as v84
    // The light floor: after the lightmap's read, only in programs with a cube map.
    const uint32_t ps[] = {
        0xFFFF0300u,
        0x0200001Fu, 0x80010005u, 0x900F0001u,   // dcl_texcoord1 v1
        0x0200001Fu, 0x98000000u, 0xA00F0807u,   // dcl_cube s7
        0x0200001Fu, 0x90000000u, 0xA00F0806u,   // dcl_2d s6
        0x03000042u, 0x800F0003u, 0x90E40001u, 0xA0E40806u,   // texld r3, v1, s6
        0x02000001u, 0x800F0800u, 0x80E40003u,   // mov oC0, r3
        0x0000FFFFu };
    std::vector<uint32_t> out;
    CHECK(bd::shaders::PatchLightmapFloor(ps, sizeof ps / 4, out));
    CHECK(out.size() == sizeof ps / 4 + 4);
    CHECK(out[14] == 0x0300000Bu && out[15] == 0x80020003u && out[16] == 0x80550003u && out[17] == 0xA00000DFu);
    uint32_t flat[sizeof ps / 4];
    memcpy(flat, ps, sizeof ps);
    flat[5] = 0x90000000u;   // no cube map: left alone
    CHECK(!bd::shaders::PatchLightmapFloor(flat, sizeof ps / 4, out));
    return 0;
}

// v98: a game that hangs is noticed, lets go of the screen and is ended, each once and in that order.
int TestWatchdog() {
    namespace wd = scit::performance::watchdog;
    using A = wd::Act;
    for (const bool leaving : { false, true }) {
        A done = A::None;
        std::vector<A> did;
        for (double t = 0.; t < 40.; t += 0.25) {
            const A a = wd::Next(t, leaving, done);
            if (a == A::None) continue;
            CHECK(a > done);
            CHECK(a != A::End || t >= (leaving ? wd::kQuit : wd::kEnd));
            did.push_back(done = a);
        }
        CHECK(did == (leaving ? std::vector<A>{ A::Note, A::End } : std::vector<A>{ A::Note, A::LetGo, A::End }));
        CHECK(wd::Next(3.9, leaving, A::None) == A::None);   // a slow moment is no hang
    }
    CHECK(wd::Where(GetCurrentThread(), 8).empty());   // its own stack: refused, not a stop for good
    std::atomic<bool> go{ false };
    std::thread other([&go] { while (!go) Sleep(5); });
    Sleep(30);
    const std::string at = wd::Where(other.native_handle(), 8);
    go = true;
    other.join();
    std::printf("  a waiting thread stands at %s\n", at.c_str());
    CHECK(at.find('+') != std::string::npos);
    return 0;
}

// v98: Rosso's scenery: a flower gets a stem down into the mist, a wall with nothing below a column, never one across a floor under it.
// v100: nothing of Santa's levels hangs over the valley cut off: walls, houses, tall canes, toys and hills go on down, and the black
// the game lays over their feet is taken out of its pictures.
int TestFeet() {
    namespace bp = scit::rendering::backdrop::plan;
    using Edge = levelwalk::Edge;
    // A house's foot with a notch in it: one ring round it, a hand wider.
    const std::vector<Edge> foot = { { -3, -2, 3, -2 }, { 3, -2, 3, 2 }, { 3, 2, -3, 2 }, { -3, 2, -3, -2 } };
    const std::vector<Edge> ring = bp::Plinth(foot);
    CHECK(ring.size() >= 4);
    float x0 = 9, x1 = -9, z0 = 9, z1 = -9;
    for (const Edge& e : ring) { x0 = std::min({ x0, e.ax, e.bx }); x1 = std::max({ x1, e.ax, e.bx }); z0 = std::min({ z0, e.az, e.bz }); z1 = std::max({ z1, e.az, e.bz }); }
    CHECK(std::fabs(x0 + 3.12f) < 0.02f && std::fabs(x1 - 3.12f) < 0.02f && std::fabs(z0 + 2.12f) < 0.02f && std::fabs(z1 - 2.12f) < 0.02f);
    // One of each, 12 m over the ground: all of them reach the bottom, in one make each, and none is left out.
    bp::Plan p;
    p.route = true;
    p.routeLow = 10.f;
    const struct { bp::Kind kind; int picture; } all[] = { { bp::Kind::Wall, bp::kRock }, { bp::Kind::House, bp::kSquared }, { bp::Kind::Pole, bp::kStripes }, { bp::Kind::Stand, bp::kSquared }, { bp::Kind::Hill, bp::kSnow } };
    for (const auto& a : all) {
        bp::Prop q;
        const float x = 40.f * float(p.props.size());
        q.kind = a.kind; q.picture = a.picture; q.floating = true; q.pos = { x, 12, 0 };
        q.box = { x - 3, x + 3, -2, 2, 12, 22 };
        if (a.kind != bp::Kind::Stand && a.kind != bp::Kind::Hill) for (Edge e : ring) { e.ax += x; e.bx += x; q.foot.push_back(e); }
        p.props.push_back(q);
    }
    std::vector<bp::Corner> out;
    std::vector<bp::Range> ranges;
    std::vector<bp::Base> kinds;
    bp::Bases(p, -9.5f, false, out, nullptr, &ranges, &kinds);
    CHECK(kinds.size() == p.props.size() && ranges.size() == p.props.size() && out.size() % 3 == 0);
    for (const bp::Range& r : ranges) {
        CHECK(kinds[r.prop] != bp::Base::None && r.count > 0 && size_t(r.first) + r.count <= out.size());
        float low = 1e9f, high = -1e9f;
        for (uint32_t i = r.first; i < r.first + r.count; ++i) {
            low = std::min(low, out[i].y); high = std::max(high, out[i].y);
            CHECK((out[i].colour >> 24) == (bp::kOwnWall >> 24));   // the game's own stones and light
            CHECK(std::isfinite(out[i].x) && std::isfinite(out[i].z) && std::fabs(out[i].x - p.props[r.prop].pos.x) < 60.f);
        }
        CHECK(low <= -9.f && high >= 11.9f && high < 22.f);
    }
    // The pictures: an overlay's alpha goes down in its black patch and nowhere else; a hill's own picture turns to snow below.
    const auto dds = [](const char* kind, uint32_t w, uint32_t h, const std::string& block) {
        std::string d(128, '\0');
        memcpy(&d[12], &h, 4); memcpy(&d[16], &w, 4); memcpy(&d[84], kind, 4);
        d[28] = 1;
        for (uint32_t i = 0; i < w / 4 * (h / 4); ++i) d += block;
        return d;
    };
    const uint8_t over[16] = { 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, rock[8] = { 0x00, 0x20, 0x00, 0x10, 0x1B, 0, 0, 0 };
    std::string d = dds("DXT5", 64, 64, std::string(reinterpret_cast<const char*>(over), 16));
    bp::SoftenFade(d, 0.5f, 0.f, 1.f, 0.25f, 0.2f);
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) CHECK(uint8_t(d[128 + size_t(y * 16 + x) * 16]) == (x >= 8 && y < 4 ? 51 : 255));
    d = dds("DXT1", 64, 256, std::string(reinterpret_cast<const char*>(rock), 8));
    const std::string was = d;
    const float snow[3] = { 0.5f, 0.6f, 0.7f };
    bp::SnowyFoot(d, snow);
    CHECK(d.size() == was.size() && !d.compare(0, 128 + 16 * 8 * 40, was, 0, 128 + 16 * 8 * 40));   // the rock stays as it is
    uint16_t last = 0;
    memcpy(&last, &d[d.size() - 8], 2);
    CHECK(std::abs(int(last >> 11) - 16) <= 1 && std::abs(int(last >> 5 & 63) - 38) <= 1 && std::abs(int(last & 31) - 22) <= 1);
    std::string other = dds("DXT5", 16, 16, std::string(16, 'x'));
    const std::string same = other;
    bp::SnowyFoot(other, snow);
    CHECK(other == same);
    // A hill's snow is the valley's once the light is on it, never lighter than the game's own.
    for (const bool day : { false, true }) {
        const float light[16] = { 0.4f, 0.6f, 1.2f, 0, 0.8f, 0.7f, 0.6f, 0, 0, 1, 0, 0, 0.2f, 0.3f, 0.8f, 0 }, mist[3] = { 0.03f, 0.04f, 0.12f };
        float c[3];
        bp::HillSnow(day ? bp::Colours(false, true) : bp::NightColours(mist), light, c);
        for (float v : c) CHECK(v > 0.f && v <= 0.761f);
    }
    return 0;
}

int TestRossoScenery() {
    namespace bp = scit::rendering::backdrop::plan;
    bp::Plan p;
    p.rosso = true;
    p.route = true;
    p.routeLow = 10.f;
    p.props.push_back({ bp::Kind::Flower, 1, { 0, 12, 0 }, { -2, 2, -2, 2, 12, 20 }, true, false });
    p.props.push_back({ bp::Kind::Block, 2, { 30, 12, 0 }, { 28, 32, -2, 2, 12, 16 }, true, false });
    for (const bool day : { false, true }) {
        std::vector<bp::Corner> out;
        std::vector<bp::Base> kinds;
        bp::Bases(p, -9.5f, false, out, nullptr, nullptr, &kinds, bp::Colours(true, day));
        CHECK(kinds.size() == 2 && !out.empty() && out.size() % 3 == 0);
        float lowFlower = 1e9f, lowBlock = 1e9f, high = -1e9f;
        for (const auto& c : out) { (c.x < 15.f ? lowFlower : lowBlock) = std::min(c.x < 15.f ? lowFlower : lowBlock, c.y); high = std::max(high, c.y); }
        CHECK(lowFlower <= -9.5f && lowBlock <= -9.5f);   // both end in the mist
        CHECK(high <= 13.f);                              // and stay below what stands on them
    }
    p.earth = true;   // Grounded scenery on Full: the wall's own rock, all the way down
    {
        std::vector<bp::Corner> out;
        std::vector<bp::Range> ranges;
        bp::Bases(p, -9.5f, false, out, nullptr, &ranges, nullptr, bp::Colours(true, true));
        CHECK(ranges.size() == 2);
        float low = 1e9f, x0 = 1e9f, x1 = -1e9f;
        for (uint32_t i = ranges[1].first; i < ranges[1].first + ranges[1].count; ++i) {
            CHECK((out[i].colour >> 24) == (bp::kOwnWall >> 24));
            low = std::min(low, out[i].y); x0 = std::min(x0, out[i].x); x1 = std::max(x1, out[i].x);
        }
        CHECK(low <= -9.5f && std::fabs(x0 - 28.f) < 0.01f && std::fabs(x1 - 32.f) < 0.01f);
    }
    const auto same = [](const bp::Palette& a, const bp::Palette& b) { return !memcmp(&a, &b, sizeof a); };
    CHECK(!same(bp::Colours(true, true), bp::Colours(false, true)));    // grass, not snow
    CHECK(!same(bp::Colours(false, true), bp::Colours(false, false)));  // day, not night
    CHECK(!same(bp::Colours(true, true), bp::Colours(true, false)));
    return 0;
}

// v112: the original chapters as made for the first-person mode, and what a won fight pays.
// v113: creatures fight from their own paths (shooter/guard.hpp and Rules::guard of the creature brain).
int TestGuard() {
    {   // v119 "the others"
        namespace gd = scit::shooter::guard;
        namespace en = scit::shooter::enemy;
        namespace sm = scit::shooter::math;
        namespace br = scit::gameplay::brain;
        CHECK(gd::Slides(11) && gd::Slides(12) && !gd::Slides(20) && gd::Races(14) && gd::Races(15) && !gd::Races(13) && !gd::Races(400));
        // A sled on its track: 6 m away at 12 m/s, 1 m beside him: there in half a second. One that goes away, or stands: never.
        const gd::Pass p = gd::Passing({ -6.f, 0.f, 1.f }, { 12.f, 0.f, 0.f });
        CHECK(std::fabs(p.in - 0.5f) < 0.001f && std::fabs(p.miss - 1.f) < 0.001f);
        CHECK(gd::Passing({ 6.f, 0.f, 1.f }, { 12.f, 0.f, 0.f }).in > 90.f && gd::Passing({ -6.f, 0.f, 1.f }, {}).in > 90.f);
        for (int l = 0; l < 4; ++l) {
            // Whatever is thrown is in the air long enough to be seen, from however near; from far off nothing changes.
            for (float d = 2.f; d < 30.f; d += 1.f) { const float v = gd::FlySpeed(24.f, d, l); CHECK(v <= 24.f && (d / v >= gd::kFlyLeast[l] - 0.001f || v <= gd::kFlySlow + 0.001f)); }
            CHECK(gd::FlySpeed(24.f, 28.f, l) == 24.f && gd::FlySpeed(5.f, 3.f, l) == 5.f);
            // A bear of a racing sled is no faster on its way to him than any other bear.
            br::Rules r; en::Rules(r, 6.f, l); en::RoleRules(en::Role::Brute, r); gd::Apply(en::Role::Brute, r, l, {}, false, 15);
            CHECK(r.Chase(12.f) <= gd::kStride[l] && r.Chase(15.f) <= gd::kStride[l] && r.Rush(15.f) <= gd::kRunTop[l] && r.askFloor);
            CHECK(l == 0 || (gd::kStride[l] > gd::kStride[l - 1] && gd::kFlyLeast[l] < gd::kFlyLeast[l - 1] && gd::kSlideFrom[l] > gd::kSlideFrom[l - 1] && gd::kSmallRest[l] < gd::kSmallRest[l - 1]));
            // The penguin slides straight and past him and lies there; the little yeti turns after him, and hops to and fro.
            gd::Temper hot; hot.anger = 1.f;
            br::Rules peng = r, yeti = r;
            en::Rules(peng, 6.f, l); en::Rules(yeti, 6.f, l); peng.extraRecovery = yeti.extraRecovery = 0.f;
            gd::Apply(en::Role::Leaper, peng, l, hot, false, 11); gd::Apply(en::Role::Leaper, yeti, l, hot, false, 20);
            CHECK(peng.past > br::kChargePast && peng.extraRecovery > 0.4f && peng.weave == 0.f && peng.rush > 0 && yeti.weave > 0.f && yeti.past == br::kChargePast);
            CHECK(l == 0 || (peng.rushTurn < yeti.rushTurn && peng.rushFrom > yeti.rushFrom));
            for (int c = 1; c <= 5; ++c) CHECK(en::HealthAt(en::Role::Flyer, c, l) <= 90);      // a parried raven goes down, always
        }
        CHECK(gd::kBump < gd::kTouch[int(en::Role::Brute)] && en::TouchAt(gd::kBump, 3) <= 45);
        // One asked over a gap has no floor. Asked again on its path, it has: after three yeses in a row, and only where that is asked for.
        for (const bool again : { true, false }) {
            br::Body b; br::Rules r; r.askFloor = again; int active = 0;
            bool gap = true;
            const auto ray = [&](br::V, br::V d, float len, float& dist) { if (d.y > -0.9f) return 0; dist = 1.f; return !gap && dist <= len ? 1 : 0; };
            b.pos = { 0.f, 0.f, 0.f };
            br::Probe(b, { 5.f, 0.f, 0.f }, r, ray);
            CHECK(b.noFloor && !b.floorKnown);
            gap = false;
            float took = 0.f;
            for (; took < 5.f && b.noFloor; took += 1.f / 60.f) { br::Probe(b, { 5.f, 0.f, 0.f }, r, ray); r.wait = true; br::Tick(b, r, { 5.f, 0.f, 0.f }, 1.9f, 1.9f, { -2.f, 0.f, 0.f }, { 2.f, 0.f, 0.f }, 1.9f, active, 1.f / 60.f); }
            CHECK(again ? !b.noFloor && b.floorKnown && took > 0.6f && took < 2.f : b.noFloor);
        }
        CHECK(!br::Walker(12));                                                                 // only in this mode, as number 11
        CHECK(en::Dealt(40, { sm::Gun::Smg, false, false }, { en::Role::Leaper, false, false, false, true, false, 5.f }) == 60);
    }
    namespace br = scit::gameplay::brain;
    namespace gd = scit::shooter::guard;
    namespace en = scit::shooter::enemy;
    namespace sm = scit::shooter::math;
    // A path as in the originals: 3 m wide, along x from -12 to 12, over a drop; and another beside it, 6 m further in z.
    bool wall = false, step = false;
    const auto floorAt = [&](float x, float z) { return (std::fabs(x) <= 12.f && std::fabs(z) <= 1.5f) || (std::fabs(x) <= 12.f && std::fabs(z - 9.f) <= 1.5f); };
    const auto cast = [&](float fx, float fy, float fz, float dx, float dy, float dz, float len, float& dist) {
        if (dy < -0.9f) {
            const float top = step && fx > 3.f ? 1.f : 0.f;
            dist = fy - top;
            return floorAt(fx, fz) && dist >= 0.f && dist <= len ? 1 : 0;
        }
        if (wall && dz > 0.01f && fz < 1.2f) { dist = (1.2f - fz) / dz; if (dist <= len) return 1; }
        (void)dx;
        return 0;
    };
    const auto ray = [&](br::V f, br::V d, float len, float& dist) { return cast(f.x, f.y, f.z, d.x, d.y, d.z, len, dist); };
    const auto ray3 = [&](sm::V3 f, sm::V3 d, float len, float& dist) { return cast(f.x, f.y, f.z, d.x, d.y, d.z, len, dist); };
    const auto rules = [&](en::Role role, int level) {
        br::Rules r;
        r.fierce = true; r.toss = r.jump = true; r.rush = 3; r.noise = 2;
        en::Rules(r, 6.f, level); en::Squad(r, level); en::RoleRules(role, r); en::Approach(role, r, false);
        gd::Apply(role, r, level);
        return r;
    };
    // v114: the same with a temper, as the game has it, and with what he does: what comes of it, counted.
    const auto tempered = [&](en::Role role, int level, const gd::Temper& temper, bool stuck = false) {
        br::Rules r;
        static constexpr int kQuick[4] = { 0, 1, 2, 2 };
        r.fierce = true; r.toss = r.jump = true; r.rush = kQuick[level]; r.noise = 2; r.pace = br::PaceOf(kQuick[level]);
        en::Rules(r, 6.f, level); en::Squad(r, level); en::RoleRules(role, r); en::Approach(role, r, false);
        r.tossFrom = 32.f;
        if (temper.fire > 0.f) { r.roused = true; r.sight += 70.f; r.roam += 45.f; r.noticeUp = 30.f; r.tossFrom += 25.f; }
        gd::Apply(role, r, level, temper, stuck);
        return r;
    };
    struct Fought { int throws = 0, strikes = 0, leaps = 0, off = 0; float first = 99.f, nearest = 99.f, away = 0.f, home = 99.f; };
    // Santa stands `at`; from second 1 on he fires every `shots` s (0: never); from second `leaves` on he backs away along +x at `away` m/s.
    const auto fight = [&](en::Role role, uint32_t id, int level, br::V at, float shots, float leaves, float away, float seconds, const auto& cast_, bool calm = false) {
        Fought got;
        SimFoe f;
        f.way[0] = { -4.f, 0.f, 0.f }; f.way[1] = { 0.f, 0.f, 0.f };
        f.pos = { -2.f, 0.f, 0.f }; f.prev = f.way[0]; f.target = f.way[1]; f.walk = f.speed = 1.9f;
        f.b.combo = br::ComboOf(id);
        gd::Temper temper;
        int active = 0;
        float shot = 1.f;
        const float dt = 1.f / 60.f;
        const br::Rules quiet = tempered(role, level, {});
        for (int i = 0; float(i) * dt < seconds; ++i) {
            const float t = float(i) * dt;
            if (t > leaves) at.x += away * dt;
            f.b.pos = f.pos;
            const float d = br::HDist(f.pos, at);
            if (!calm) {
                if (shots > 0.f && t >= shot) { shot += shots; if (temper.ShotAt(role, level, d)) f.b.tossWait = std::min(f.b.engaged ? f.b.tossWait : 99.f, gd::kReact[level] * quiet.pace); }
                temper.Step(role, level, d, br::SegDist(at, f.way[0], f.way[1]), at.y - f.pos.y, f.b.los, dt);
            }
            const br::Rules r = tempered(role, level, temper, f.b.stuck > 1.2f);
            br::Probe(f.b, at, r, cast_);
            const br::St was = f.b.st;
            const br::Out o = br::Tick(f.b, r, at, 1.4f, f.walk, f.prev, f.target, f.speed, active, dt);
            if (o.place) f.pos = o.at;
            if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
            else if (o.drive) { f.prev = f.b.pos; f.target = o.target; f.speed = o.speed; }
            const bool strikes = was != f.b.st && (f.b.st == br::St::Lunge || f.b.st == br::St::Charge);
            if (std::getenv("SCIT_GAP") && was != f.b.st && role == en::Role::Rusher && level == 1 && at.x == 10.5f && at.y == 0.f) std::printf("   gap %.2f s: state %d at %.1f, his %.1f, charging %d\n", double(t), int(f.b.st), double(f.pos.x), double(at.x), int(f.b.charging));
            got.throws += o.toss; got.strikes += strikes; got.leaps += was != f.b.st && f.b.st == br::St::Leap && !f.b.tossed;
            if (o.toss || strikes) got.first = std::min(got.first, t);
            f.GameStep(dt);
            float down = 0.f;
            got.off += !f.b.flying && cast_(br::V{ f.pos.x, f.pos.y + 1.f, f.pos.z }, br::V{ 0.f, -1.f, 0.f }, 3.f, down) != 1;
            got.nearest = std::min(got.nearest, br::HDist(f.pos, at));
            got.away = std::max(got.away, br::SegDist(f.pos, f.way[0], f.way[1]));
            if (!f.b.engaged && t > 5.f) got.home = std::min(got.home, t);
        }
        return got;
    };
    {
        // A long path, and one with a gap of 3 m from x = 4 to 7.
        const auto longWay = [](br::V p, br::V d, float len, float& dist) { dist = p.y; return d.y < -0.9f && std::fabs(p.z) <= 1.5f && p.x > -8.f && p.x < 200.f && dist >= 0.f && dist <= len ? 1 : 0; };
        const auto gapWay = [](br::V p, br::V d, float len, float& dist) { dist = p.y; return d.y < -0.9f && std::fabs(p.z) <= 1.5f && p.x > -8.f && p.x < 200.f && !(p.x > 4.f && p.x < 7.f) && dist >= 0.f && dist <= len ? 1 : 0; };
        const bool show = std::getenv("SCIT_DUEL") != nullptr;
        struct Kind { en::Role role; uint32_t id; };
        for (const Kind k : { Kind{ en::Role::Rusher, 366 }, Kind{ en::Role::Thrower, 368 }, Kind{ en::Role::Leaper, 20 }, Kind{ en::Role::Brute, 13 }, Kind{ en::Role::Roller, 1 } }) {
            int shotWas = 0;
            for (int level = 0; level < 4; ++level) {
                const Fought left = fight(k.role, k.id, level, { 23.f, 0.f, 0.f }, 0.f, 99.f, 0.f, 21.f, longWay), under = fight(k.role, k.id, level, { 23.f, 0.f, 0.f }, .38f, 99.f, 0.f, 21.f, longWay);
                const float in = gd::NearOf(k.role, level) - 2.5f;
                const Fought close = fight(k.role, k.id, level, { in, 0.f, 0.f }, 0.f, 99.f, 0.f, 11.f, longWay), was = fight(k.role, k.id, level, { in, 0.f, 0.f }, 0.f, 99.f, 0.f, 11.f, longWay, true);
                const Fought backs = fight(k.role, k.id, level, { 5.f, 0.f, 0.f }, .38f, .8f, 8.1f * sm::kBack, 8.f, longWay), runs = fight(k.role, k.id, level, { 5.f, 0.f, 0.f }, 0.f, .8f, 8.1f, 30.f, longWay);
                const Fought gap = fight(k.role, k.id, level, { 10.5f, 0.f, 0.f }, .38f, 99.f, 0.f, 11.f, gapWay);
                if (show) std::printf("  %-7s %d | 25 m, 20 s: left alone %2d throws, shot at %2d (first %.1f s) | %.0f m, 10 s: %2d strikes %2d throws first %.1f s (calm: %d and %d) | backs off: %d strikes, nearest %.1f | runs: %d, home at %.0f, %.0f m out | gap: %d leaps %d strikes %d throws, off %d\n",
                    en::kRoleName[int(k.role)], level, left.throws, under.throws, double(under.first - 1.f), double(in), close.strikes, close.throws, double(close.first), was.strikes, was.throws, backs.strikes, double(backs.nearest), runs.strikes, double(runs.home), double(runs.away),
                    gap.leaps, gap.strikes, gap.throws, gap.off + close.off + backs.off + runs.off);
                CHECK(gap.off + close.off + backs.off + runs.off + left.off + under.off == 0);                 // nobody walks over nothing
                // From far: he starts it, and it answers, the more the harder; left alone it throws half as often at most (none on Easy).
                CHECK(under.throws >= 4 && under.throws > shotWas && left.throws <= under.throws * 6 / 10 && under.strikes == 0);
                if (left.throws == 0) CHECK(under.first - 1.f > gd::kReact[level] && under.first - 1.f < 2.2f);
                shotWas = under.throws;
                // Near: at him within a second and a half, again and again; the snowmen throw instead. It never comes without that.
                CHECK(close.first < 1.6f && close.strikes + close.throws >= (gd::Comes(k.role) ? (level ? 5 : 4) : level > 1 ? 6 : 1));
                if (gd::Comes(k.role) && level > 0) CHECK(close.strikes >= was.strikes);
                // Backing off alone does not save him from Hard on; running does, and it goes home then. (v118: on Normal its sign is
                // long enough to step back out of its reach.)
                if (k.role == en::Role::Rusher) CHECK(level < 2 ? backs.nearest > 2.f : backs.nearest < 2.f);
                CHECK(runs.strikes <= 2 && runs.home < 28.f && runs.away <= gd::ChaseOf(k.role, level) + br::kRushLeash + 1.f);
                CHECK(gap.strikes + gap.throws >= 3);                                                          // a gap is no place to be safe from any of them
                if (k.role == en::Role::Rusher) CHECK(level == 0 ? gap.leaps == 0 && gap.throws >= 3 : gap.leaps >= 1 && gap.strikes >= 3);
            }
        }
    }
    // Whoever stands on his path or on the one beside it, at every level: the creature keeps within its leash, is never over
    // the drop, never leaps, attacks him, and when he is gone it walks its path again.
    const float dt = 1.f / 60.f, reach = 1.4f;
    struct Way { en::Role role; uint32_t id; };
    for (const Way w : { Way{ en::Role::Rusher, 366 }, Way{ en::Role::Thrower, 368 }, Way{ en::Role::Brute, 13 }, Way{ en::Role::Roller, 1 } })
        for (int level = 0; level < 4; ++level)
            for (const br::V him : { br::V{ 6.f, 0.f, 0.f }, br::V{ 11.f, 0.f, 0.f }, br::V{ 0.f, 0.f, 9.f }, br::V{ -10.f, 0.f, 9.f } }) {
                const br::Rules r = rules(w.role, level);
                SimFoe f;
                f.way[0] = { -4.f, 0.f, 0.f }; f.way[1] = { 1.f, 0.f, 0.f };
                f.pos = { -2.f, 0.f, 0.f };
                f.prev = f.way[0]; f.target = f.way[1];
                f.walk = f.speed = 1.9f;
                f.b.combo = br::ComboOf(w.id);
                int active = 0, throws = 0, warns = 0, leaps = 0, off = 0;
                float farthest = 0.f, lost = 0.f;
                bool home = false;
                for (int i = 0; i < 60 * 60; ++i) {
                    const bool here = i < 60 * 25;
                    const br::V santa = here ? him : br::V{ 300.f, 0.f, 0.f };
                    f.b.pos = f.pos;
                    br::Probe(f.b, santa, r, ray);
                    const br::Out o = br::Tick(f.b, r, santa, reach, f.walk, f.prev, f.target, f.speed, active, dt);
                    if (o.place) f.pos = o.at;
                    if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
                    else if (o.drive) { f.prev = f.b.pos; f.target = o.target; f.speed = o.speed; }
                    throws += o.toss; warns += o.cue == br::Cue::Warn || o.cue == br::Cue::Charge; leaps += f.b.flying;
                    f.GameStep(dt);
                    off += !floorAt(f.pos.x, f.pos.z);
                    farthest = std::max(farthest, br::SegDist(f.pos, f.way[0], f.way[1]));
                    if (here) lost = f.b.engaged ? 0.f : lost + dt;
                    if (!here && !f.b.engaged) home = true;
                }
                if (off || leaps || !home || active || throws + warns < 2 || lost >= 5.f || farthest > gd::kLeash[int(w.role)] + br::kRushLeash + 0.5f)
                    std::printf("  guard %s level %d him %.0f %.0f: off %d leaps %d throws %d warns %d far %.1f home %d active %d lost %.1f\n", en::kRoleName[int(w.role)], level, double(him.x), double(him.z), off, leaps, throws, warns, double(farthest), int(home), active, double(lost));
                CHECK(off == 0 && leaps == 0);
                CHECK(farthest <= gd::kLeash[int(w.role)] + br::kRushLeash + 0.5f);
                CHECK(throws + warns >= 2);
                if (him.z > 5.f) CHECK(throws >= 3 && warns == 0 && farthest < 0.5f);          // over the gap: only what flies, from its path
                if (him.x == 6.f && w.role != en::Role::Thrower) CHECK(warns >= 2);             // on its path and near: along it
                CHECK(lost < 5.f && home && active == 0);
                CHECK(br::SegDist(f.pos, f.way[0], f.way[1]) < 0.1f);
            }
    {   // the little yeti still comes, but no further than its leash; the others may not leap
        for (int level = 0; level < 4; ++level) {
            const br::Rules l = rules(en::Role::Leaper, level), t = rules(en::Role::Rusher, level);
            CHECK(l.guard == 0.f && l.jump && std::fabs(l.Leash() - 14.f) < 0.01f && t.guard == 5.f && !t.jump && t.Leash() == 5.f);
            gd::Temper shot, near_;          // v114: shot at from far it stands and answers; with him near all but the snowmen come
            CHECK(shot.ShotAt(en::Role::Leaper, level, 40.f) && !shot.ShotAt(en::Role::Leaper, level, 40.f) && !shot.Angry());
            CHECK(tempered(en::Role::Leaper, level, shot).guard > 0.f && tempered(en::Role::Leaper, level, shot).toss);
            CHECK(!near_.Step(en::Role::Rusher, level, gd::kNear[level] + 0.5f, 3.f, 0.f, true, 0.1f) && !near_.Step(en::Role::Rusher, level, 3.f, 3.f, 0.f, false, 0.1f));   // too far, or unseen
            CHECK(near_.Step(en::Role::Rusher, level, gd::kNear[level] - 0.5f, 3.f, 0.f, true, 0.1f) && !near_.Step(en::Role::Rusher, level, 3.f, 3.f, 0.f, true, 0.1f));       // once
            for (const en::Role role : { en::Role::Rusher, en::Role::Brute, en::Role::Roller })
                CHECK(tempered(role, level, near_).guard == 0.f && std::fabs(tempered(role, level, near_).Leash() - gd::ChaseOf(role, level)) < 0.01f && tempered(role, level, near_).run > tempered(role, level, {}).run);
            CHECK(tempered(en::Role::Thrower, level, near_).guard > 0.f && tempered(en::Role::Thrower, level, near_).tossRest < tempered(en::Role::Thrower, level, {}).tossRest);
            for (float s = 0.f; s < gd::kAngryFor[level] + 0.3f; s += 0.1f) near_.Step(en::Role::Rusher, level, gd::kNear[level] * 1.6f, 3.f, 0.f, true, 0.1f);
            CHECK(!near_.Angry() && near_.angryFor == 0.f);                                                  // away again: it cools down
            near_.ShotAt(en::Role::Rusher, level, gd::kNear[level] * 1.5f);
            CHECK(near_.Angry() && near_.Step(en::Role::Rusher, level, gd::kNear[level] * 1.5f, 3.f, 0.f, true, 0.1f));   // a shot from half far does it as well
            near_.Step(en::Role::Rusher, level, 5.f, gd::kChase[level] + 4.f, 0.f, true, 0.1f);
            CHECK(!near_.Angry());                                                                           // further than it would come
        }
        CHECK(rules(en::Role::Rusher, 2).tossRest < rules(en::Role::Rusher, 0).tossRest);
        CHECK(std::fabs(gd::Miss({ 0, 1, 0 }, { 0, 0, 1 }, 50.f, { 2.f, 1.f, 20.f }) - 2.f) < 1e-4f && gd::Miss({ 0, 1, 0 }, { 0, 0, 1 }, 50.f, { 0, 1, -3.f }) > 100.f && gd::Miss({ 0, 1, 0 }, { 0, 0, 1 }, 50.f, { 0, 1, 60.f }) > 100.f);
        for (int level = 0; level < 4; ++level) CHECK(gd::BallSpeed(15.f, 8.f, level) == 15.f && gd::BallSpeed(15.f, 60.f, level) <= 15.f * 1.71f && (level == 0 || gd::BallSpeed(15.f, 30.f, level) > gd::BallSpeed(15.f, 30.f, level - 1)));
        // What a kill gives back, and the way he backs off.
        CHECK(en::RecoveryFor(en::Role::Rusher, 1, 80, 4.f) == 9 && en::RecoveryFor(en::Role::Rusher, 1, 80, 10.f) == 5 && en::RecoveryFor(en::Role::Rusher, 1, 80, 25.f) == 2 && en::RecoveryFor(en::Role::Rusher, 1, 20, 25.f) == 8 && en::RecoveryFor(en::Role::Rusher, 3, 20, 4.f) == 6 && en::RecoveryFor(en::Role::Rusher, 3, 20, 9.f) == 0);
        for (float yaw : { 0.f, 90.f, -130.f }) {
            CHECK(std::fabs(sm::Len(sm::Backing(sm::Wish(yaw, 1.f, 0.f), yaw)) - 1.f) < 1e-3f && std::fabs(sm::Len(sm::Backing(sm::Wish(yaw, 0.f, 1.f), yaw)) - 1.f) < 1e-3f);
            const float straight = sm::Len(sm::Backing(sm::Wish(yaw, -1.f, 0.f), yaw)), slanting = sm::Len(sm::Backing(sm::Wish(yaw, -1.f, 1.f), yaw));
            CHECK(std::fabs(straight - sm::kBack) < 1e-3f && slanting > straight && slanting < 1.f);
        }
    }
    // Edges. In the middle of the path: a push along it finds none, a slanting one goes over the side, a weak one doesn't.
    const sm::V3 mid{ 0.f, 0.f, 0.f };
    gd::Edge e;
    CHECK(!gd::FindEdge(mid, { 1.f, 0.f }, gd::kKick, ray3, e));
    CHECK(gd::FindEdge(mid, { 0.f, 1.f }, gd::kKick, ray3, e) && e.at > 1.4f && e.at < 2.1f && e.drop == gd::kDeep && e.dir.z > 0.9f);
    const float a60 = 1.05f;
    CHECK(gd::FindEdge(mid, { std::cos(a60), std::sin(a60) }, gd::PushOf(sm::Gun::Shotgun, false), ray3, e) && e.dir.z > 0.8f);
    CHECK(!gd::FindEdge(mid, { std::cos(0.2f), std::sin(0.2f) }, gd::PushOf(sm::Gun::Sack, false), ray3, e));
    CHECK(gd::FindEdge({ 11.f, 0.f, 0.f }, { 1.f, 0.f }, gd::kKick, ray3, e) && e.at < 1.5f);                 // the end of the path
    CHECK(!gd::FindEdge(mid, { 0.f, 1.f }, {}, ray3, e) && !gd::FindEdge(mid, { 0.f, 1.f }, gd::PushOf(sm::Gun::Smg, false), ray3, e));
    wall = true;
    CHECK(!gd::FindEdge(mid, { 0.f, 1.f }, gd::kKick, ray3, e));                                               // a fence along that side
    CHECK(gd::FindEdge(mid, { 0.f, -1.f }, gd::kKick, ray3, e));
    wall = false;
    step = true;
    CHECK(!gd::FindEdge({ 2.f, 0.f, 0.f }, { 1.f, 0.f }, gd::kKick, ray3, e));                                 // a block in the way
    step = false;
    CHECK(!gd::FindEdge({ 0.f, 0.f, 5.f }, { 0.f, 1.f }, gd::kKick, ray3, e));                                 // nothing fixed under it
    CHECK(!gd::FindEdge(mid, { 0.f, 1.f }, gd::kKick, [](sm::V3, sm::V3, float, float&) { return -1; }, e));   // the level can't be asked
    {   // the joint between two tiles, 5 cm wide, is no edge; a floor 6 m down is where it lands
        const auto joint = [&](sm::V3 f, sm::V3 d, float len, float& dist) {
            if (d.y > -0.9f) return 0;
            const float top = f.z > 3.f ? -6.f : 0.f;
            dist = f.y - top;
            return std::fabs(f.z - 1.4f) < 0.025f ? 0 : dist <= len ? 1 : 0;
        };
        CHECK(!gd::FindEdge(mid, { 0.f, 1.f }, gd::kKick, joint, e));
        CHECK(gd::FindEdge({ 0.f, 0.f, 2.f }, { 0.f, 1.f }, gd::kKick, joint, e) && std::fabs(e.drop - 6.f) < 0.01f);
    }
    // The fall: over the path until it is past the edge, then down; never up again, and gone where it lands.
    for (const float at : { 0.6f, 1.4f, 2.6f, 3.0f })
        for (const float drop : { 3.2f, 6.f, gd::kDeep }) {
            float was = 0.f, along = 0.f;
            bool through = false, gone = false, fell = false, back = false;
            for (float s = 0.f; s < 2.5f && !gone; s += dt) {
                const gd::Fall f = gd::FallAt(s, at, drop);
                through = through || (f.up < -0.01f && f.along < at + 0.3f);
                fell = fell || f.up < was - 1e-4f;
                back = back || f.along < along - 1e-4f || (fell && f.up > was + 1e-4f);
                was = f.up; along = f.along; gone = f.gone;
            }
            CHECK(!through && gone && !back && along > at);
        }
    CHECK(!gd::GoesOver(en::Role::Flyer, 500, 1, 40) && !gd::GoesOver(en::Role::Brute, 80, 500, 520) && gd::GoesOver(en::Role::Brute, 80, 200, 520) && gd::GoesOver(en::Role::Brute, 350, 500, 520) && gd::GoesOver(en::Role::Rusher, 40, 180, 180));
    CHECK(gd::Joined({ -8.f, 0.f, 0.f }, { 8.f, 0.f, 0.f }, ray3) && !gd::Joined({ 0.f, 0.f, 0.f }, { 0.f, 0.f, 9.f }, ray3));
    // v114: a hit throws him back only as far as there is floor: along the path all the way, over its side not at all.
    CHECK(gd::ThrowBack(mid, { 1.f, 0.f }, ray3) == 1.f && gd::ThrowBack(mid, { 0.f, 1.f }, ray3) <= 0.4f && gd::ThrowBack({ 0.f, 0.f, 1.3f }, { 0.f, 1.f }, ray3) == 0.f);
    CHECK(gd::ThrowBack({ 0.f, 0.f, -1.3f }, { 0.f, 1.f }, ray3) >= 0.7f && gd::ThrowBack({ 11.f, 0.f, 0.f }, { 1.f, 0.f }, ray3) == 0.2f);
    for (float x = -11.5f; x < 11.6f; x += 0.5f) for (float z = -1.4f; z < 1.5f; z += 0.35f) for (float a = 0.f; a < 6.2f; a += 0.3f) {
        const float k = gd::ThrowBack({ x, 0.f, z }, { std::cos(a), std::sin(a) }, ray3), by = k * gd::kBackBy;
        if (k > 0.f && !floorAt(x + std::cos(a) * by, z + std::sin(a) * by)) CHECK(false);
    }
    {   // a kill gives the dash back, in the air too; a kicked slide ends softly
        sm::Moves m;
        CHECK(!gd::GiveDash(m));
        CHECK(sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false) && m.airUsed);
        sm::V2 v{};
        for (int i = 0; i < 20; ++i) sm::StepMoves(m, v, false, 8.f, dt);
        CHECK(!sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false) && gd::GiveDash(m) && sm::StartDash(m, { 1.f, 0.f }, { 0.f, 1.f }, false));
        sm::Moves k;
        CHECK(sm::StartSlide(k, { 8.f, 0.f }, true, 8.f));
        for (int i = 0; i < 6; ++i) sm::StepMoves(k, v, true, 8.f, dt);
        CHECK(sm::Duck(k) > 0.95f && v.x > 8.f);
        sm::HaltSlide(k);
        float duck = sm::Duck(k), most = 0.f, gone = 0.f;
        while (sm::Sliding(k)) { sm::StepMoves(k, v, true, 8.f, dt); most = std::max(most, std::fabs(sm::Duck(k) - duck)); duck = sm::Duck(k); gone += v.x * dt; }
        CHECK(most < 0.2f && gone < 0.4f);
        for (int i = 0; i < 120; ++i) sm::StepMoves(k, v, true, 8.f, dt);
        CHECK(sm::StartSlide(k, { 8.f, 0.f }, true, 8.f) && !k.halt);
    }
    {   // the setting
        CHECK(scit::core::ParseConfigToml("").config.blizzard_paths);
        bool there = false;                  // and Blizzard's own menu has its row, and the one for the levels
        for (const auto& m : scit::menu::BlizzardOutline()) {
            const auto has = [&](const wchar_t* row) { return std::find(m.rows.begin(), m.rows.end(), row) != m.rows.end(); };
            if (m.page == L"Combat" && has(L"Creatures")) there = has(L"Creatures fight") && has(L"Original levels") && m.shown <= 8;
        }
        CHECK(there);
        scit::core::ModConfig c;
        c.blizzard_paths = false;
        CHECK(!scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.blizzard_paths);
    }
    return 0;
}

int TestFights() {
    const bool show = std::getenv("SCIT_DUEL") != nullptr;
    if (show) FightTable(100);
    Fight3 got[3][2][4];
    for (const int before : { 2, 1, 0 })
        for (int style = 0; style < 2; ++style)
            for (int level = 0; level < 4; ++level) {
                const Fight3 f = got[before][style][level] = FightThree(level, style, before, 100);
                if (show) std::printf("  %s, %s, level %d: %4.1f s, %4.1f strikes begun, hit %.2f times by them and %.2f by snowballs, %3.0f damage, dies %2.0f %%\n", before == 2 ? "v114" : before ? "v115" : "now ",
                    style ? "stands his ground" : "backs off        ", level, f.seconds, f.strikes, f.touches, f.balls, f.damage, f.deaths * 100.0);
            }
    // Every level is clearly harder than the one before, whatever he does; Easy and Normal kill nobody who fights back.
    // v118: he who stands there and shoots dies now and then on Hard and often on Nightmare; he who backs off seldom.
    for (int style = 0; style < 2; ++style) {
        const auto& f = got[0][style];
        for (int level = 1; level < 4; ++level) CHECK(f[level].damage > 1.25 * f[level - 1].damage + (level == 1 ? 1.0 : 2.0));   // (v120: who backs off on Easy takes 1, on Normal 3)
        CHECK(f[0].damage < 12.0 && f[1].damage < 50.0 && f[0].deaths == 0.0 && f[1].deaths <= 0.02);
        CHECK(style ? f[2].deaths >= 0.01 && f[2].deaths <= 0.3 && f[3].deaths >= 0.3 && f[3].deaths <= 0.8 : f[2].deaths <= 0.1 && f[3].deaths >= 0.08 && f[3].deaths <= 0.45);
        CHECK(f[3].deaths > f[2].deaths);
    }
    {   // v118 "The raven's measure", as it comes out in fights, for every kind, whatever he does
        namespace gd = scit::shooter::guard;
        namespace en = scit::shooter::enemy;
        namespace sm = scit::shooter::math;
        // (v119: with their real sizes and speeds; the snowmen only throw)
        for (const Kind3& k : kReal) {
            if (k.role == en::Role::Thrower) continue;
            for (int l = 0; l < 4; ++l) {
                Fight3 now[3];
                for (int style = 0; style < 3; ++style) {
                    const Fight3 f = now[style] = FightThree(l, style, 0, 100, k, k.role == en::Role::Brute ? sm::Gun::Rifle : sm::Gun::Pistol, 3, 1);
                    CHECK(f.soonRun >= gd::kRunLeast[l] * (k.role == en::Role::Leaper ? 0.8f : 1.f) - 0.12f);       // seen for that long, however near it was
                    CHECK(f.soonHit >= gd::kHitNext[l] * gd::kSlow[int(k.role)] - 0.06f);      // (the second blow of one is wound up for less long)
                    CHECK(f.fastest <= gd::kRunTop[l] * gd::kQuick[int(k.role)] + 0.1f);
                    CHECK(f.heard >= 0.24f);                                                                       // and heard before it is there
                    CHECK(f.together * 40 <= f.there + 39);                                                        // hardly ever two at once
                }
                if (l >= 2) {   // it pays to look: far less than for one who stands there, and never more than it was
                    const Fight3 was = FightThree(l, 2, 3, 100, k, k.role == en::Role::Brute ? sm::Gun::Rifle : sm::Gun::Pistol, 3, 1);
                    if (show) std::printf("  %-11s level %d: he who looks %3.0f damage (v117 %3.0f), he who stands %3.0f\n", k.name, l, now[2].damage, was.damage, now[1].damage);
                    CHECK(now[2].damage < 0.8 * now[1].damage && now[2].damage <= was.damage + 2.0);
                    // v119: and none of them is harmless to one who does not look.
                    CHECK(now[1].damage > (l == 3 ? 30.0 : 14.0));
                }
            }
        }
        for (int l = 1; l < 4; ++l) {
            CHECK(gd::kRunWarn[l] < gd::kRunWarn[l - 1] && gd::kRunTop[l] > gd::kRunTop[l - 1] && gd::kRunLeast[l] < gd::kRunLeast[l - 1] && gd::kRunFrom[l] > gd::kRunFrom[l - 1] && gd::kRunRest[l] < gd::kRunRest[l - 1]);
            CHECK(gd::kHitWarn[l] < gd::kHitWarn[l - 1] && gd::kApart[l] < gd::kApart[l - 1] && gd::kSlamTell[l] < gd::kSlamTell[l - 1]);
        }
        // v120 "The balls too": from the first sign it takes about as long as a run at him, from near and from far; it costs no more than
        // a touch; on Nightmare the colours take turns, and it pays to listen: who does takes far less from snowmen than who stands there.
        for (int l = 0; l < 4; ++l) {
            for (const float d : { 3.f, 8.f, 14.f, 25.f, 40.f }) CHECK(gd::BallIn(d, l) >= gd::kRunLeast[l] - (d < 5.f ? 0.5f : 0.35f) && (l == 0 || gd::BallIn(d, l) < gd::BallIn(d, l - 1)));
            CHECK(!gd::RedBall(l, 1) && gd::RedBall(l, 2) == (l == 3) && !gd::RedBall(l, 3));
            CHECK(en::TouchAt(gd::kBall, l) <= 24 && gd::kBall < gd::kTouch[int(en::Role::Leaper)] && gd::Brush(gd::kTouch[int(en::Role::Brute)]) < gd::kBump);
        }
        for (int l = 2; l < 4; ++l) {
            const Fight3 look = FightThree(l, 2, 0, 200, kReal[5], sm::Gun::Smg, 3, 1), stand = FightThree(l, 1, 0, 200, kReal[5], sm::Gun::Smg, 3, 1), was = FightThree(l, 2, 3, 200, kReal[5], sm::Gun::Smg, 3, 1);
            if (show) std::printf("  snowmen     level %d: he who listens %.1f damage (v117 %.1f), he who stands %.1f\n", l, look.damage, was.damage, stand.damage);
            CHECK(look.damage < 0.75 * stand.damage && look.damage < 0.5 * was.damage && stand.damage > (l == 3 ? 6.0 : 3.0));
        }
        for (int l = 0; l < 4; ++l)
            for (int r = 0; r < int(en::Role::Count); ++r) CHECK(gd::kTouch[r] < en::kStats[r].touch + 9 && en::TouchAt(gd::kTouch[r] + gd::kRunDown, l) <= 72);
    }
    namespace gd = scit::shooter::guard;
    namespace en = scit::shooter::enemy;
    namespace sm = scit::shooter::math;
    if (show)
        for (const auto& [gun, name] : { std::pair{ sm::Gun::Rifle, "rifle" }, std::pair{ sm::Gun::Smg, "smg" }, std::pair{ sm::Gun::Icicle, "icicle" } })
            for (int count = 1; count <= 3; ++count)
                for (int level = 0; level < 4; ++level) {
                    const Kind3 k = kReal[3];
                    const Fight3 f = FightThree(level, 0, 0, 100, k, gun, count, 3), g = FightThree(level, 1, 0, 100, k, gun, count, 3);
                    std::printf("  %d bears, %-6s level %d | backs off: %4.1f s, touched %.2f, balls %.2f, %3.0f damage, dies %2.0f %% | stands: %4.1f s, touched %.2f, balls %.2f, %3.0f damage, dies %2.0f %%\n", count, name, level,
                        f.seconds, f.touches, f.balls, f.damage, f.deaths * 100, g.seconds, g.touches, g.balls, g.damage, g.deaths * 100);
                }
    {   // v116: two bears with the weapon he has by then: a duel each, harder at every level, and never a lost fight
        const Kind3 bear = kReal[3], yeti = kReal[1];
        Fight3 b[4], y[4];
        for (int l = 0; l < 4; ++l) { b[l] = FightThree(l, 0, 0, 100, bear, sm::Gun::Rifle, 2, 3); y[l] = FightThree(l, 1, 0, 100, yeti); }
        for (int l = 1; l < 4; ++l) CHECK(b[l].damage > b[l - 1].damage && y[l].damage > y[l - 1].damage);
        CHECK(b[0].deaths == 0.0 && b[1].deaths <= 0.03 && b[2].deaths <= 0.4 && b[3].deaths <= 0.55);
        CHECK(y[1].damage > 1.5 && y[3].damage > 10.0 && y[3].deaths <= 0.1);
    }
    for (int l = 0; l < 4; ++l) {   // one mistake never ends a life that was whole; who hits harder still hits harder
        int most = 0;
        for (int r = 0; r < int(en::Role::Count); ++r) most = std::max(most, en::TouchAt(en::kStats[r].touch + gd::kRunDown, l));
        CHECK(most < 75 && en::TouchAt(45, l) > en::TouchAt(28, l) && (l == 0 || en::TouchAt(28, l) > en::TouchAt(28, l - 1)));
        CHECK(l == 0 || (gd::kDiveFar[l] > gd::kDiveFar[l - 1] && gd::kDiveRest[l] < gd::kDiveRest[l - 1] && gd::kNearTell[l] < gd::kNearTell[l - 1] && gd::kNearRest[l] < gd::kNearRest[l - 1] && gd::kPounce[l] > gd::kPounce[l - 1]));
        CHECK(gd::kNearTell[l] >= 0.4f);     // time to see it and be gone
    }
    CHECK(std::fabs(gd::Landing(0.f, 6.3f) - 1.3696f) < 0.01f && std::fabs(gd::Landing(2.157f, 0.f) - 0.685f) < 0.01f && gd::Landing(0.f, 0.f) == 0.f);
    {   // one that waits its turn comes near and doesn't strike; as soon as it may, it does
        namespace br = scit::gameplay::brain;
        const auto flat = [](br::V p, br::V d, float len, float& dist) { dist = p.y; return d.y < -0.9f && dist >= 0.f && dist <= len ? 1 : 0; };
        SimFoe f;
        f.way[0] = { -4.f, 0.f, 0.f }; f.way[1] = { 0.f, 0.f, 0.f }; f.pos = { 0.f, 0.f, 0.f }; f.prev = f.way[0]; f.target = f.way[1]; f.walk = f.speed = 2.5f;
        gd::Temper temper;
        int active = 0, early = 0, later = 0;
        for (float t = 0.f; t < 12.f; t += 1.f / 60.f) {
            const br::V me{ 6.f, 0.f, 0.f };
            f.b.pos = f.pos;
            temper.Step(en::Role::Brute, 3, br::HDist(f.pos, me), 6.f, 0.f, f.b.los, 1.f / 60.f);
            br::Rules r;
            r.fierce = true; r.toss = r.jump = true; r.rush = 2;
            en::Rules(r, 6.f, 3); en::Squad(r, 3); en::RoleRules(en::Role::Brute, r); en::Approach(en::Role::Brute, r, false);
            gd::Apply(en::Role::Brute, r, 3, temper, false);
            r.waits = t < 6.f;
            br::Probe(f.b, me, r, flat);
            const br::St st = f.b.st;
            const br::Out o = br::Tick(f.b, r, me, 2.3f, f.walk, f.prev, f.target, f.speed, active, 1.f / 60.f);
            if (st != f.b.st && (f.b.st == br::St::Windup || f.b.st == br::St::Charge)) ++(t < 6.f ? early : later);
            if (o.place) f.pos = o.at;
            if (o.restore) { f.prev = f.b.prev; f.target = f.b.target; f.speed = f.walk; }
            else if (o.drive) { f.prev = f.b.pos; f.target = o.target; f.speed = o.speed; }
            f.GameStep(1.f / 60.f);
        }
        CHECK(early == 0 && later > 0);
    }
    CHECK(gd::HeadStuns(0, true, 1.1) && !gd::HeadStuns(0, true, 0.9) && gd::HeadStuns(1, false, 2.0) && !gd::HeadStuns(1, true, 9.0) && !gd::HeadStuns(2, true, 9.0) && !gd::HeadStuns(3, false, 1000.0));
    return g_failed ? 1 : 0;
}

// v117: the ravens' and snowmen's own movements, the ravens' timing, the snowmen's turns.
int TestPose() {
    namespace ps = scit::shooter::pose;
    namespace gd = scit::shooter::guard;
    // A little rig of the raven's and the snowman's size: a chain, so that every joint counts.
    const auto rigOf = [](int n) { ps::Rig r; for (int i = 0; i < n; ++i) { r.parent.push_back(i ? (i - 1) / 2 : -1); r.joint.push_back({ 0.05f * float(i % 5) - 0.1f, 0.04f * float(i % 7), 0.03f * float(i % 3) }); } return r; };
    const auto still = [](int n) { std::vector<ps::Mat> m(static_cast<size_t>(n)); for (auto& b : m) for (int i = 0; i < 3; ++i) b.r[i][i] = 1.f; return m; };
    const auto far_ = [](const std::vector<ps::Mat>& a, const std::vector<ps::Mat>& b) { float d = 0.f; for (size_t i = 0; i < a.size(); ++i) for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) d = std::max(d, std::fabs(a[i].r[r][c] - b[i].r[r][c])); return d; };
    const ps::Rig bird = rigOf(ps::kRavenBones), snow = rigOf(ps::kSnowmanBones);
    {   // nothing asked: nothing changes, whatever the game's clip does; and what is no skeleton is not taken for one
        auto m = still(ps::kRavenBones);
        for (size_t i = 1; i < m.size(); ++i) m[i] = ps::Times(m[size_t(bird.parent[i])], ps::TurnAt(ps::ToRot(ps::About(int(i % 3), 17.f)), { 1, 1, 1 }, bird.joint[i], bird.joint[i]));
        const auto was = m;
        CHECK(ps::Fits(m, bird) && !ps::Fits(m, snow));
        ps::Put(m, bird, ps::AskOf(ps::Raven{}));
        CHECK(far_(m, was) < 1e-4f);
        m[5].r[0][3] += 3.f;
        CHECK(!ps::Fits(m, bird));
        std::vector<ps::Mat> none(still(ps::kRavenBones).size());
        CHECK(!ps::Fits(none, bird));
    }
    // From one picture to the next no jump (but the snowman's throw, which is one), every number sound, and still a skeleton.
    for (int kind = 0; kind < 5; ++kind) {
        const bool isBird = kind < 2;
        const ps::Rig& rig = isBird ? bird : snow;
        std::vector<ps::Mat> last;
        float most = 0.f;
        const float len = kind == 0 ? 0.75f : kind == 1 ? 2.f : 0.5f + ps::kSettle;
        for (float t = 0.f; t <= len; t += 1.f / 144.f) {
            auto m = still(isBird ? ps::kRavenBones : ps::kSnowmanBones);
            const float u = t / len;
            ps::Put(m, rig, kind == 0 ? ps::AskOf(ps::Rears(u, len)) : kind == 1 ? ps::AskOf(ps::Stoops(u, u < 0.5f ? -0.6f * std::sin(u * 6.283f) : 0.5f * std::sin((u - 0.5f) * 6.283f), 20.f * std::sin(u * 6.283f))) : ps::AskOf(ps::Heaves(ps::Heave(kind - 2), t, 0.5f)));
            bool sound = true;
            for (const auto& b : m) for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) sound = sound && std::isfinite(b.r[r][c]) && std::fabs(b.r[r][c]) < 4.f;
            CHECK(sound);
            if (!last.empty()) most = std::max(most, far_(m, last));
            last = m;
        }
        CHECK(most < 0.35f);
        CHECK(far_(last, still(isBird ? ps::kRavenBones : ps::kSnowmanBones)) < (kind == 0 ? 9.f : 0.05f));   // at rest again (the bird that reared goes on into its stoop)
    }
    {   // the stoop begins where the rearing ends
        auto a = still(ps::kRavenBones), b = a;
        ps::Put(a, bird, ps::AskOf(ps::Rears(1.f, 0.75f)));
        ps::Put(b, bird, ps::AskOf(ps::Stoops(0.f, 0.f, 0.f)));
        CHECK(far_(a, b) < 0.02f);
    }
    for (int l = 0; l < 4; ++l) {   // a raven: seen and heard long enough, and never faster than he can follow
        for (float d = 3.f; d <= 36.f; d += 1.f) {
            const float there = gd::kDiveWarn[l] + gd::DiveFor(l, d) * 0.5f;
            CHECK(there >= 1.4f && gd::DiveFor(l, d) * 0.5f > gd::kDiveHeard && d / (gd::DiveFor(l, d) * 0.5f) <= gd::kDiveSpeed[l] + 0.01f);
        }
        CHECK(l == 0 || (gd::kDiveSpeed[l] > gd::kDiveSpeed[l - 1] && gd::kDiveWarn[l] < gd::kDiveWarn[l - 1] && gd::kDivesAtOnce[l] >= gd::kDivesAtOnce[l - 1]));
        CHECK(scit::shooter::enemy::TouchAt(gd::kDiveTouch, l) <= 36);
    }
    // v118: everyone else. Nothing asked, nothing changes; no jump whatever it is interrupted by; and at rest again after it.
    for (int b = int(ps::Beast::Troll); b < int(ps::Beast::Count); ++b) {
        const ps::Beast beast = ps::Beast(b);
        const int n = ps::kBonesOf[b];
        const ps::Rig rig = rigOf(n);
        ps::Moves clip;
        for (int i = 0; i < ps::kMoments; ++i) {      // a clip of its own: the hedgehog's turns once round, the others' sway
            auto m = still(n);
            for (auto& bone : m) bone = ps::Times(ps::TurnAt(ps::ToRot(ps::About(0, beast == ps::Beast::Hedgehog ? 360.f * float(i) / float(ps::kMoments) : beast == ps::Beast::Penguin ? -75.f + 10.f * std::sin(6.2832f * float(i) / float(ps::kMoments)) : 40.f + 25.f * std::sin(6.2832f * float(i) / float(ps::kMoments)))), { 1, 1, 1 }, { 0.f, 0.1f, 0.f }, { 0.f, 0.1f, 0.f }), bone);
            ps::AddMoment(clip, m, rig);
        }
        auto calm = still(n);
        ps::Put(calm, rig, ps::AskOf(beast, ps::Walker{}, clip, 0.4f));
        CHECK(far_(calm, still(n)) < 1e-4f);
        for (int act = 1; act <= int(ps::Act::Spent); ++act)
            for (const float cut : { 9.f, 0.3f, 0.75f }) {      // (shot out of it after so much of it)
                ps::Walker now{};
                float phase = 0.f, most = 0.f, seen = 0.f;
                std::vector<ps::Mat> last;
                const float len = 0.6f;
                for (float t = 0.f; t < 2.6f; t += 1.f / 144.f) {
                    ps::Doing d;
                    if (t < std::min(cut, 1.f) * len) d = { ps::Act(act), t, len, false };
                    else if (cut > 1.f && t < len + 0.7f && act != int(ps::Act::Spent)) d = { ps::Act(act), t - len, 1.f, true };
                    ps::Follow(beast, now, phase, ps::Shows(beast, d), d.goes, 1.f / 144.f);
                    auto m = still(n);
                    ps::Put(m, rig, ps::AskOf(beast, now, clip, phase));
                    bool sound = true;
                    for (const auto& x : m) for (int r = 0; r < 3; ++r) for (int c = 0; c < 4; ++c) sound = sound && std::isfinite(x.r[r][c]) && std::fabs(x.r[r][c]) < 4.f;
                    CHECK(sound);
                    if (t < len) seen = std::max(seen, far_(m, still(n)));
                    if (!last.empty()) most = std::max(most, far_(m, last));
                    last = m;
                }
                if (std::getenv("SCIT_DUEL") && most > 0.4f) std::printf("  beast %d act %d cut %.2f: %.2f from one picture to the next\n", b, act, cut, most);
                CHECK(most < 0.62f);
                CHECK(ps::Still(now) && far_(last, still(n)) < 0.02f);
                CHECK(act == int(ps::Act::Leap) || act == int(ps::Act::Flail) || act == int(ps::Act::Spent) || cut < 1.f || seen > 0.25f);      // its sign is seen
            }
    }
    CHECK(ps::BeastOf(366) == ps::Beast::Troll && ps::BeastOf(1) == ps::Beast::Hedgehog && ps::BeastOf(20) == ps::Beast::Yeti && ps::BeastOf(14) == ps::Beast::Bear && ps::BeastOf(11) == ps::Beast::Penguin && ps::BeastOf(9) == ps::Beast::Count);
    // Eleven snowmen for a minute: how many attacks, the most in 3.5 s, and the longest rest of theirs.
    double before = 0.0;
    for (int l = 0; l < 4; ++l) {
        gd::Turns turns;
        std::vector<float> wait(11), at;
        for (size_t i = 0; i < wait.size(); ++i) wait[i] = 0.1f * float(i);
        for (float t = 0.f; t < 60.f; t += 1.f / 60.f) {
            turns.Step(1.f / 60.f);
            for (float& w : wait) { w -= 1.f / 60.f; if (w <= 0.f && turns.May()) { at.push_back(t); turns.Take(l); w = gd::kTossFire[l] + gd::kHeave[l]; } }
        }
        size_t most = 0;
        float rest = 0.f;
        for (size_t i = 0; i < at.size(); ++i) { size_t n = 0; for (float x : at) n += x >= at[i] && x < at[i] + 3.5f; most = std::max(most, n); if (i) rest = std::max(rest, at[i] - at[i - 1]); }
        if (std::getenv("SCIT_DUEL")) std::printf("  eleven snowmen, level %d: %.2f attacks a second, at most %zu in 3.5 s, then %.1f s of rest\n", l, double(at.size()) / 60.0, most, double(rest));
        CHECK(double(at.size()) / 60.0 > before && most <= 6 && rest >= gd::kTurnPause[l] - 0.05f && rest <= gd::kTurnPause[l] + 0.1f);
        before = double(at.size()) / 60.0;
        CHECK(gd::kHeave[l] >= 0.5f && (l == 0 || gd::kHeave[l] < gd::kHeave[l - 1]));
    }
    return g_failed ? 1 : 0;
}

int TestCut() {
    namespace sr = scit::random;
    namespace sm = scit::shooter::math;
    namespace ft = scit::shooter::fights;
    {   // who stands together
        int e[8] = {};
        std::vector<ft::Foe> foes = { { &e[0], { 0, 0, 0 } }, { &e[1], { 8, 0, 0 } }, { &e[2], { 16, 0, 0 } },      // a row: one fight
                                      { &e[3], { 40, 0, 0 } }, { &e[4], { 46, 0, 0 } },                              // two: none
                                      { &e[5], { 0, 9, 0 } } };                                                      // over their heads: none
        ft::Level l = ft::Make(foes);
        CHECK(l.list.size() == 1 && l.list[0].all == 3 && std::fabs(l.list[0].at.x - 8.f) < 0.01f);
        CHECK(!ft::Down(l, &e[3]) && !ft::Down(l, &e[0]) && !ft::Down(l, &e[2]) && !ft::Down(l, &e[0]) && !ft::Down(l, nullptr));
        const ft::Fight* won = ft::Down(l, &e[1]);
        CHECK(won && won->all == 3 && l.won == 1 && !ft::Down(l, &e[1]) && l.won == 1);   // once
        CHECK(ft::Make({}).list.empty());
        // The pay: the two emptiest kinds he has a weapon for, never more armour than there is room for.
        sm::Kit k;
        sm::EnterLevel(k, 6);
        for (int a = 1; a < int(sm::Ammo::Count); ++a) k.ammo[a] = 0;
        const ft::Pay p = ft::PayFor(*won, k, 0, false), few = ft::PayFor(*won, k, 90, false), half = ft::PayFor(*won, k, 0, true);
        CHECK(p.box[0].kind != sm::Ammo::None && p.box[1].kind != sm::Ammo::None && p.box[0].kind != p.box[1].kind && p.armour == ft::kArmour && few.armour == 0);
        CHECK(ft::PayFor(*won, k, 45, false).armour == 5 && ft::PayFor({ 6, 0, {} }, k, 0, false).armour == ft::kArmourBig);
        CHECK(half.armour < p.armour && half.box[0].count < p.box[0].count && half.box[0].count > 0);
        for (int a = 1; a < int(sm::Ammo::Count); ++a) k.ammo[a] = sm::kAmmoMost[a];
        const ft::Pay full = ft::PayFor(*won, k, sm::kArmourMost, false);
        CHECK(full.box[0].kind == sm::Ammo::None && full.armour == 0);
    }
    {   // the setting
        CHECK(!scit::core::ParseConfigToml("").config.blizzard_cut);   // v113: the originals as they were, unless he asks
        scit::core::ModConfig c;
        c.blizzard_cut = true;
        CHECK(scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config.blizzard_cut);
    }
    CHECK(sr::IsCut(81) && !sr::IsCut(80) && !sr::IsCut(86) && !sr::IsRosso(81) && !sr::IsHome(81) && !sr::IsNight(81) && sr::HardChapterOf(81) == 1);
    CHECK(sr::HardExists(81) && !sr::HardExists(82) && sr::HardLevelNames(81) == "Level 1-1, The Village Square, Level 1-3, Level 1-4");
    const auto& ids = scit::gameplay::random_chapter::HardChapterName(81);
    CHECK(!ids.empty());
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    for (int i = 0; i < 4; ++i) dir = dir.substr(0, dir.find_last_of(L"\\/"));
    GivenGameDir(dir);
    sr::GameData g;
    std::string err;
    if (!g.Open(dir, err)) { std::printf("  (cut: game paks not found, levels skipped)\n"); return 0; }
    const levelgen::ReadFn read = [&g](const std::string& p, std::string& o) { return g.Read(p, o); };
    std::string et, pt;
    CHECK(read("settings/elements.txt", et) && read("settings/physics.txt", pt));
    const levelwalk::Elements el = levelwalk::LoadElements(et, pt);
    for (int id = sr::kCut + 1; id <= sr::kCut + 5; ++id) {
        if (!sr::HardExists(id)) continue;
        levelgen::Chapter built;
        std::vector<sr::CutReport> reports;
        CHECK(sr::BuildCuts(read, sr::BlueprintOf(id), built, reports, err));
        if (!err.empty()) std::printf("  cut %d: %s\n", id, err.c_str());
        CHECK(reports.size() == 4 && built.levels.size() == 4);
        for (const auto& r : reports) {
            for (const auto& why : r.problems) { std::printf("  cut %d (%d): %s\n", id, r.from, why.c_str()); CHECK(false); }
            char name[32];
            std::snprintf(name, sizeof name, "levels/%03d.dat", r.number);
            std::string was, raw, raw2;
            level::Level now, before;
            std::snprintf(name, sizeof name, "levels/%03d.dat", r.from);
            CHECK(read(name, was) && level::Unpack(was, raw, &before, err));
            std::snprintf(name, sizeof name, "levels/%03d.dat", r.number);
            CHECK(level::Unpack(built.files[name], raw2, &now, err) && now.records.size() >= before.records.size());
            // Everything of the original that matters is where it was: presents, checkpoints, lives, the exit, the start.
            const auto kept = [&](const level::Level& lv) {
                std::multiset<std::tuple<uint32_t, int, int, int>> all;
                for (const auto& q : lv.records) {
                    const auto k = q.kind == 1 ? el.Of(q.element) : levelwalk::kOther;
                    if ((k >= levelwalk::kPresentA && k <= levelwalk::kPresentC) || k == levelwalk::kSave || k == levelwalk::kExit || k == levelwalk::kLife)
                        all.insert({ q.element, int(std::lround(q.a.x * 10)), int(std::lround(q.a.y * 10)), int(std::lround(q.a.z * 10)) });
                }
                return all;
            };
            CHECK(kept(before) == kept(now) && !kept(now).empty());
            if (!r.tiles && !r.foes) { CHECK(raw == raw2); continue; }   // not changed: the original to the byte
            // Every creature that walks stands on a floor, clear of blocks, and what stands together makes fights.
            std::vector<ft::Foe> foes;
            std::vector<levelwalk::Rect> floors;
            for (const auto& q : now.records) if (q.kind == 1 && (el.Get(q.element).kind == levelwalk::kFloor || el.Get(q.element).kind == levelwalk::kSolid)) levelwalk::BoxesAt(el.Get(q.element), q, q.a, false, floors);
            int walkers = 0;
            for (const auto& q : now.records) {
                if (q.kind != 1 || el.Of(q.element) != levelwalk::kEnemy) continue;
                const std::string& n = el.Get(q.element).name;
                if (n.find("troll") == std::string::npos && n.find("Snowman") == std::string::npos) continue;
                ++walkers;
                bool on = false, in = false;
                for (const auto& b : floors) {
                    if (q.a.x < b.x0 - 0.05f || q.a.x > b.x1 + 0.05f || q.a.z < b.z0 - 0.05f || q.a.z > b.z1 + 0.05f) continue;
                    on = on || std::fabs(b.y1 - q.a.y) < 0.35f;
                    in = in || (b.y1 > q.a.y + 0.6f && b.y0 < q.a.y + 0.3f);
                }
                if (!on || in) std::printf("  cut %d (%d): %s at %.1f %.1f %.1f %s\n", id, r.from, n.c_str(), double(q.a.x), double(q.a.y), double(q.a.z), in ? "is inside something" : "stands on nothing");
                CHECK(on && !in);
                foes.push_back({ &q, { q.a.x, q.a.y, q.a.z } });
            }
            const ft::Level fights = ft::Make(foes);
            std::string sizes;
            for (const auto& f : fights.list) sizes += " " + std::to_string(f.all) + " at " + std::to_string(int(f.at.x)) + "/" + std::to_string(int(f.at.z));
            std::printf("  %d for Blizzard: %d tiles laid, %d creatures (%d walk), %d fights:%s\n", r.from, r.tiles, r.creatures, walkers, int(fights.list.size()), sizes.c_str());
            CHECK(fights.list.size() >= 4);
        }
    }
    return g_failed ? 1 : 0;
}

// The Definitive edition's Settings: where things stand is where the pointer finds them, the keys reach everything, and no setting was left behind.
// The Definitive edition's screens round a level: nothing on top of anything else, every item found by the pointer and reached by the keys.
static int TestFlow() {
    namespace bo = scit::menu::book;
    int part = 0;
    const auto apart = [](const std::vector<bo::Box>& all) {
        for (size_t a = 0; a < all.size(); ++a) for (size_t b = a + 1; b < all.size(); ++b)
            if (all[a].x < all[b].x + all[b].w && all[b].x < all[a].x + all[a].w && all[a].y < all[b].y + all[b].h && all[b].y < all[a].y + all[a].h) { printf("  %d over %d\n", int(a), int(b)); return false; }
        return true;
    };
    const auto inside = [](const bo::Box& b, const bo::Box& p) { return b.x >= p.x + bo::kBorder && b.y >= p.y + bo::kBorder && b.x + b.w <= p.x + p.w - bo::kBorder && b.y + b.h <= p.y + p.h - bo::kBorder; };
    const auto walk = [&](bo::View& v, int start, const std::vector<std::pair<int, bo::Box>>& items) {   // all of them, from the first focus
        std::set<int> seen{ start };
        for (std::vector<int> todo{ start }; !todo.empty();) {
            const int f = todo.back();
            todo.pop_back();
            for (const auto& [dx, dy] : { std::pair{ 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } }) if (const int to = bo::FlowStep(v, f, dx, dy); seen.insert(to).second) todo.push_back(to);
        }
        bool ok = seen.size() == items.size();
        for (const auto& [id, b] : items) { const bool k = seen.contains(id), h = bo::FlowAt(v, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == id; if (!k || !h) printf("  screen %d item %d: keys %d pointer %d\n", v.screen, id, k, h); ok = ok && k && h; }
        if (seen.size() != items.size()) printf("  screen %d: %d reached of %d\n", v.screen, int(seen.size()), int(items.size()));
        return ok;
    };
    for (const bool pad : { false, true }) {
        bo::View v;
        v.pad = pad;
        for (int n = 2; n <= 4; ++n) {   // Choose a Game
            v.screen = bo::kGames;
            v.flow = {};
            v.flow.game.resize(size_t(n));
            std::vector<std::pair<int, bo::Box>> items;
            std::vector<bo::Box> all{ bo::kWideStory, bo::kFlowBack, bo::kFlowHintsMouse };
            for (int i = 0; i < n; ++i) { items.push_back({ bo::kGame0 + i, bo::GameBox(i, n) }); all.push_back(bo::GameBox(i, n)); }
            if (!pad) items.push_back({ bo::kBack, bo::kFlowBack });
            CHECK(apart(all) && walk(v, bo::kGame0, items));
            for (const auto& b : all) CHECK(inside(b, bo::kPanel));
        }
        for (int chapters : { 3, 5, 6 }) for (int levels = 2; levels <= 4; ++levels) {   // Levels
            v.screen = bo::kLevels;
            v.flow = {};
            v.flow.chapter.resize(size_t(chapters));
            v.flow.level.resize(size_t(levels));
            v.flow.chosen = chapters - 1;
            std::vector<std::pair<int, bo::Box>> items;
            std::vector<bo::Box> all{ bo::kLevelStory, bo::kFlowBack, bo::kFlowHintsMouse, bo::MeaningBox(0), bo::MeaningBox(1), bo::MeaningBox(2) };
            for (int i = 0; i < chapters; ++i) { items.push_back({ bo::kChapter0 + i, bo::ChapterBox(i) }); all.push_back(bo::ChapterBox(i)); }
            for (int i = 0; i < levels; ++i) { items.push_back({ bo::kLevel0 + i, bo::LevelBox(i) }); all.push_back(bo::LevelBox(i)); }
            if (!pad) items.push_back({ bo::kBack, bo::kFlowBack });
            CHECK(apart(all) && walk(v, bo::kChapter0, items));
            for (const auto& b : all) CHECK(inside(b, bo::kPanel));
        }
        for (const bool both : { false, true }) {   // Before You Go, with and without Rosso
            v.screen = bo::kGo;
            v.flow = {};
            v.heroes = both;
            v.version.assign(1, {});
            v.version[0].names = { "a", "b", "c" };
            const int rows = both ? 4 : 3;
            v.flow.choice.resize(size_t(rows));
            for (auto& k : v.flow.choice) k.option = { "a", "b", "c" };
            std::vector<std::pair<int, bo::Box>> items{ { bo::kVersion, bo::kGoVersion }, { bo::kBack, bo::kGoBack }, { bo::kAllDefault, bo::kAllDefaultBox }, { bo::kStart, bo::kStartBox } };
            std::vector<bo::Box> all{ bo::kGoHero, bo::kGoVersion, bo::kGoCard, bo::GoStory(rows), bo::kGoBack, bo::kAllDefaultBox, bo::kGoBoard, bo::kStartBox };
            if (both) items.push_back({ bo::kHero, bo::kGoHero });
            for (int i = 0; i < rows; ++i) { items.push_back({ bo::kChoice0 + i, bo::ChoiceBox(i, rows) }); all.push_back(bo::ChoiceBox(i, rows)); }
            CHECK(apart(all) && walk(v, bo::kStart, items));
            for (const auto& b : all) CHECK(inside(b, bo::kPanel));
            const auto p = bo::Part(bo::ChoiceBox(1, rows), 3, 2);
            CHECK(bo::FlowAt(v, p.x + 5, p.y + 5, part) == bo::kChoice0 + 1 && part == 2);
            CHECK(bo::FlowStep(v, bo::kChoice0, 1, 0) == bo::kChoice0);   // left and right change it
        }
        {   // Add Your Old Games
            v.screen = bo::kAdd;
            v.flow = {};
            v.flow.old.resize(3);
            std::vector<std::pair<int, bo::Box>> items;
            std::vector<bo::Box> all{ bo::kOldStory, bo::kFlowBack, bo::kFlowHintsMouse, bo::kOldClose };
            for (int i = 0; i < 3; ++i) {
                items.push_back({ bo::kOld0 + i, bo::OldBox(i) });
                all.push_back(bo::OldBox(i));
                const auto b = bo::OldBox(i), q = bo::OldButton(i);
                CHECK(q.x > b.x && q.y > b.y && q.x + q.w < b.x + b.w && q.y + q.h < b.y + b.h);
            }
            if (!pad) items.push_back({ bo::kBack, bo::kFlowBack });
            if (!apart({ bo::kFlowHintsMouse, bo::kOldClose })) all.erase(all.begin() + 2);
            CHECK(apart(all) && walk(v, bo::kOld0, items));
            v.flow.closing = true;   // one was added: nothing but the way out
            CHECK(walk(v, bo::kStart, { { bo::kStart, bo::kOldClose } }));
        }
        for (const bool off : { false, true }) {   // Paused; together there is no way back to a checkpoint
            v.screen = bo::kPaused;
            v.flow = {};
            v.flow.off[bo::kCheckpoint] = off;
            std::vector<std::pair<int, bo::Box>> items{ { bo::kSetup, bo::kSetupBox } };
            std::vector<bo::Box> all{ bo::kPauseCard, bo::kSetupBox, bo::kPauseHints };
            for (int i = 0; i < bo::kPauseButtons; ++i) { all.push_back(bo::PauseBox(i)); if (!off || i != bo::kCheckpoint) items.push_back({ bo::kPause0 + i, bo::PauseBox(i) }); }
            for (int i = 0; i < 4; ++i) all.push_back(bo::FactBox(i));
            CHECK(apart(all) && walk(v, bo::kPause0, items));
            for (const auto& b : all) CHECK(inside(b, bo::kPausePanel));
        }
    }
    if (scit::core::kDefinitive) {   // Continue is kept
        scit::core::ModConfig c;
        CHECK(c.last_chapter == -1);
        c.last_set = 6; c.last_chapter = 5; c.last_level = 2;
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c));
        CHECK(back.config.last_set == 6 && back.config.last_chapter == 5 && back.config.last_level == 2);
    }
    for (int n = 1; n <= bo::kStopsShown; ++n) {   // the checkpoints: on the screen, inside the frame, room for two lines below them
        const bo::Box p = bo::TravelPanel(n), last = bo::StopBox(n - 1, n);
        CHECK(p.y >= 40.f && p.y + p.h <= bo::kH - 40.f && bo::StopBox(0, n).y >= p.y + bo::kBorder + 62.f && last.y + last.h + 80.f <= p.y + p.h - bo::kBorder);
        for (int i = 0; i < n; ++i) CHECK(inside(bo::StopBox(i, n), p));
    }
    {   // Where the old games are: remembered while they are there; a folder without the wanted one changes nothing
        namespace fs = std::filesystem;
        namespace im = scit::importer;
        const fs::path root = fs::temp_directory_path() / (L"scit-old-games-\u00e9-" + std::to_wstring(GetCurrentProcessId()));
        fs::remove_all(root);
        Put(root / L"old" / L"bb.xpk", "not a real one");
        Put(root / L"game" / L"SantaClausInTrouble.exe", "x");
        const std::wstring game = (root / L"game").wstring(), old = (root / L"old").wstring();
        im::OldGames g = im::FindOldGames(old);
        CHECK(!g.rosso.empty() && g.classic.empty());
        g.classic = (root / L"gone.xpk").wstring();
        CHECK(im::NoteOldGames(game, g));
        const im::OldGames back = im::ReadOldGames(game);
        CHECK(back.rosso == g.rosso && back.classic.empty());
        const auto quiet = [](const std::string&) {};
        CHECK(im::AddOldGame(game, 0, L"", quiet) == im::Added::NoFolder && im::AddOldGame(game, 1, old, quiet) == im::Added::NotThere);
        Put(root / L"game" / L"bin_win32" / L"textures" / L"ui" / L"ct_title.dds", "x");   // the game of 2002 was added, and is not to be found
        CHECK(im::AddOldGame(game, 0, old, quiet) == im::Added::NeedsOthers);
        CHECK(!fs::exists(root / L"game" / L"bin_win32" / L"settings"));
        fs::remove_all(root);
    }
    return 0;
}
// Play Together: whatever is on the page can be reached by the arrows and found by the pointer, nothing overlaps, and it is all inside the frame.
static int TestTogether() {
    namespace tg = scit::menu::together;
    const auto page = [](const tg::Box& b) { return b.x >= 262.f && b.y >= 142.f && b.x + b.w <= 262.f + 1396.f && b.y + b.h <= 142.f + 796.f; };
    for (int k = 0; k < 128; ++k) {
        tg::View v;
        if (k & 64) v.ruleCount = 4;   // v125: Blizzard
        v.openShows = k & 1; v.leaveShows = k & 2; v.goOff = k & 4; v.rules = k & 8; v.mine = k & 16;
        if (k & 32) v.looks = { "Default", "Santa", "Rosso" }; else v.colours.assign(9, 1u);
        v.style = { "Free", "Team" };
        v.rule[0].names = { "Off", "3 a Level", "Always" };
        std::vector<std::pair<int, tg::Box>> items{ { tg::kLook, tg::LookBox(v) }, { tg::kStyle, tg::kStyleBox }, { tg::kBack, tg::kBackBox } };
        std::vector<tg::Box> all{ tg::SeatBox(v, 0), tg::SeatBox(v, 1), tg::LookBox(v), tg::kStyleBox, tg::kRulesBox, tg::kSharedBox, tg::kStory, tg::kBackBox, tg::kGoBox };
        if (v.openShows) { items.push_back({ tg::kOpen, tg::kOpenBox }); all.push_back(tg::kOpenBox); }
        if (v.leaveShows) { items.push_back({ tg::kLeave, tg::kLeaveBox }); all.push_back(tg::kLeaveBox); all.push_back(tg::kBoard); }
        if (!v.goOff) items.push_back({ tg::kGo, tg::kGoBox });
        if (v.rules) for (int i = 0; i < v.ruleCount; ++i) items.push_back({ tg::kRule0 + i, tg::RuleBox(v, i) });
        for (size_t a = 0; a < all.size(); ++a) {
            CHECK(page(all[a]));
            for (size_t b = a + 1; b < all.size(); ++b) CHECK(all[a].x + all[a].w <= all[b].x || all[b].x + all[b].w <= all[a].x || all[a].y + all[a].h <= all[b].y || all[b].y + all[b].h <= all[a].y);
        }
        for (int i = 0; i < v.ruleCount; ++i) {   // the rows of the rules: one below the other, in their box, each with room for what sets it
            const auto b = tg::RuleBox(v, i), q = tg::RuleValue(v, i);
            CHECK(b.x > tg::kRulesBox.x && b.x + b.w < tg::kRulesBox.x + tg::kRulesBox.w && b.y + b.h < tg::kRulesBox.y + tg::kRulesBox.h && (i == 0 || b.y >= tg::RuleBox(v, i - 1).y + tg::RuleBox(v, i - 1).h));
            CHECK(q.x > b.x + 200.f && q.x + q.w <= b.x + b.w);
        }
        CHECK(tg::Has(v, tg::First(v)));
        int part = 0;
        std::set<int> seen{ tg::First(v) };
        for (std::vector<int> todo{ tg::First(v) }; !todo.empty();) {
            const int f = todo.back();
            todo.pop_back();
            for (const auto& [dx, dy] : { std::pair{ 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } }) { const int to = tg::Step(v, f, dx, dy); CHECK(tg::Has(v, to)); if (seen.insert(to).second) todo.push_back(to); }
        }
        CHECK(seen.size() == items.size());
        for (const auto& [id, b] : items) CHECK(seen.contains(id) && tg::At(v, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == id);
        CHECK(tg::Step(v, tg::kLook, 1, 0) == tg::kLook && tg::Step(v, tg::kStyle, -1, 0) == tg::kStyle);   // left and right change these
        CHECK(tg::Has(v, tg::Step(v, tg::kNobody, 0, 1)));
        for (int n = int(v.colours.empty() ? v.looks.size() : v.colours.size()), o = 0; o < n; ++o) {   // every colour (or hero) under the pointer
            const auto b = tg::Part(tg::LookValue(v), n, o);
            CHECK(b.w >= 36.f && tg::At(v, b.x + b.w * 0.5f, b.y + b.h * 0.5f, part) == tg::kLook && part == o);
        }
        for (int o = 0; o < 2; ++o) { const auto b = tg::Part(tg::kStyleBox, 2, o); CHECK(tg::At(v, b.x + 9.f, b.y + 9.f, part) == tg::kStyle && part == o); }
        if (v.rules) for (int o = 0; o < 3; ++o) { const auto b = tg::Part(tg::RuleValue(v, 0), 3, o); CHECK(tg::At(v, b.x + 9.f, b.y + 9.f, part) == tg::kRule0 && part == o); }
        // The screens round it hand their questions on.
        scit::menu::front::View fv;
        fv.screen = scit::menu::front::kTogether; fv.team = v;
        scit::menu::book::View bv;
        bv.screen = scit::menu::book::kTogether; bv.team = v;
        for (const auto& [id, b] : items) {
            CHECK(scit::menu::front::At(fv, b.x + 9.f, b.y + 9.f, part) == id && scit::menu::book::FlowAt(bv, b.x + 9.f, b.y + 9.f, part) == id);
            CHECK(scit::menu::front::Step(fv, id, 0, 1) == tg::Step(v, id, 0, 1) && scit::menu::book::FlowStep(bv, id, 0, -1) == tg::Step(v, id, 0, -1));
        }
    }
    return 0;
}

// v125: Blizzard for two. What both games must agree on, what goes over the wire and comes back, the friend's arms on their weapon, and what the settings keep.
static int TestDuo() {
    namespace d = scit::shooter::duo;
    // The leader's rules, in the bytes the platform game has its creatures in.
    for (int k = 0; k < 64; ++k) {
        const d::Rules a{ k & 3, k >> 2 & 1, (k & 8) != 0, (k & 16) != 0, (k & 32) != 0 };
        uint8_t raw[16];
        d::Rules b;
        d::Pack(a, raw);
        CHECK(d::Unpack(raw, b) && b.level == a.level && b.balance == a.balance && b.paths == a.paths && b.tough == a.tough && b.share == a.share);
    }
    d::Rules kept{ 3, 1, false, false, false };
    const uint8_t other[16] = { 7, 9, 9, 9 };
    CHECK(!d::Unpack(other, kept) && kept.level == 3);
    // Whom a creature fights: both games say the same, whichever of them asks, and it is the nearer one as soon as that is clear.
    int leaders = 0;
    for (uint32_t i = 0; i < 400; ++i) {
        const float a = float(i * 37 % 211) * 0.13f, b = float(i * 91 % 197) * 0.13f;
        const bool leads = d::Theirs(a, b, i, true), follows = d::Theirs(b, a, i, false);
        CHECK(leads != follows);
        if (std::fabs(a - b) > d::kAsNear) CHECK(leads == (b < a)); else leaders += !d::Theirs(a, b, i, true);
    }
    int near2 = 0;
    for (uint32_t i = 0; i < 40; ++i) near2 += !d::Theirs(5.f, 5.f, i, true);
    CHECK(near2 == 20 && leaders > 0);                  // side by side: half of them each
    // Health for two: more, never twice as much, and as it was without the rule.
    for (int level = 0; level < 4; ++level) {
        CHECK(d::Health(100, level, false) == 100 && d::Health(100, level, true) > 100 && d::Health(100, level, true) < 200 && d::Health(1, level, true) >= 1);
        CHECK(d::kThawed[level] > 0 && d::kThawed[level] < scit::shooter::math::kHealth && (level == 0 || d::kThawed[level] <= d::kThawed[level - 1]));
    }
    // Where the friend's figure is: at the level's zero point, where every level begins, too.
    {
        using namespace scit::anim::skin;
        CHECK(SpaceOf(0.7f, 0.4f, true) == Space::Model && SpaceOf(16.7f, 0.39f, true) == Space::Model && SpaceOf(16.7f, 0.39f, false) == Space::Model);
        CHECK(SpaceOf(0.7f, 0.9f, false) == Space::World && SpaceOf(0.7f, 60.f, true) == Space::World && SpaceOf(9.f, 60.f, false) == Space::None);
    }
    // ... and that is worth it: whole fights, two against one alone. Neither longer nor harder for each of them, and no walk either.
    std::vector<std::thread> fights;
    Duo2 two[4];
    for (int level = 0; level < 4; ++level) fights.emplace_back([&two, level] { two[level] = FightForTwo(level, float(d::kToughFor[level]) / 100.f, 80); });
    for (auto& f : fights) f.join();
    for (int level = 0; level < 4; ++level) {
        if (two[level].time > 0.95 || two[level].time < 0.6 || two[level].hurt > 1.1 || two[level].hurt < 0.55) std::printf("  level %d for two: %.2f as long, %.2f as much hurt\n", level, two[level].time, two[level].hurt);
        CHECK(two[level].time < 0.95 && two[level].time > 0.6 && two[level].hurt < 1.1 && two[level].hurt > 0.55);
    }
    // Both hit the same one at once: what was hit here lately stands; quiet for a while: theirs does.
    CHECK(d::Left(30, 45, 0.2) == 30 && d::Left(30, 45, 1.5) == 45 && d::Left(-5, 45, 0.2) == -5);
    // Something thrown comes over whole.
    for (int k = 0; k < 256; ++k) {
        const d::Throw a{ k % 5, k * 4 % 1000, (k & 1) != 0, (k & 2) != 0, (k & 4) != 0, float(k % 40) * 0.5f, 0.05f + float(k % 30) * 0.05f, float(k % 13) * 0.4f, uint32_t(k * 257 & 0xFFFF) };
        const float raw[3] = { d::Pack0(a), d::Pack1(a), d::Pack2(a) };
        const d::Throw b = d::Unthrow(raw);
        CHECK(a.kind == b.kind && a.damage == b.damage && a.roll == b.roll && a.quill == b.quill && a.back == b.back && a.id == b.id);
        CHECK(std::fabs(a.grav - b.grav) < 0.03f && std::fabs(a.radius - b.radius) < 0.006f && std::fabs(a.burst - b.burst) < 0.06f);
    }
    const float bad[3] = { std::numeric_limits<float>::quiet_NaN(), -4.f, 1e30f };
    CHECK(d::Unthrow(bad).id == 0 && d::Unthrow(bad).damage == 0 && d::Unthrow(bad).radius > 0.f);

    // The arms: Santa's own measures (shoulders 0.44 apart, two bones of 0.155). The hands come together before him, no bone gets longer, and
    // what does not hang on them stays: his head. The sack, whose bone hangs on his right hand, goes over his shoulder.
    namespace h = scit::anim::hold;
    using scit::anim::skin::Bone34;
    const std::vector<std::string> names{ "Bip01Spine1", "Bip01Head", "Bip01RUpperArm", "Bip01RForearm", "Bip01RHand", "Bip01RFinger1", "Box25", "Bip01LUpperArm", "Bip01LForearm", "Bip01LHand" };
    const std::vector<int> parents{ -1, 0, 0, 2, 3, 4, 4, 0, 7, 8 };
    const h::Bind bind{ { 0.f, 0.61f, 0.01f }, { 0.f, 0.84f, 0.05f }, { -0.22f, 0.74f, 0.05f }, { -0.35f, 0.68f, 0.f }, { -0.33f, 0.77f, -0.12f }, { -0.2f, 0.84f, -0.15f }, { -0.22f, 0.76f, -0.15f },
                        { 0.22f, 0.73f, 0.01f }, { 0.23f, 0.65f, 0.14f }, { 0.28f, 0.53f, 0.12f } };
    const h::Arms arms = h::Know(names, parents);
    CHECK(arms.ok && !h::Know({ "Bip01Head" }, { -1 }).ok);
    Bone34 still{};
    for (int i = 0; i < 3; ++i) still.r[i][i] = 1.f;
    for (int turn = 0; turn < 8; ++turn) {
        const float a = float(turn) * 0.785398f;
        Bone34 spun{};                                  // the model may face any way: so does he
        spun.r[0][0] = std::cos(a); spun.r[0][2] = std::sin(a); spun.r[1][1] = 1.f; spun.r[2][0] = -std::sin(a); spun.r[2][2] = std::cos(a);
        std::vector<Bone34> m(names.size(), turn ? spun : still);
        const h::V ahead{ turn ? -std::sin(a) : 0.f, 0.f, turn ? -std::cos(a) : -1.f };
        const auto was = m;
        const h::V grip = h::Hold(m, bind, arms, ahead);
        namespace ff = scit::anim::footfit;
        const auto at = [&](const std::vector<Bone34>& q, size_t bone, size_t joint) { return ff::At(q[bone], bind[joint]); };
        for (const auto& [up, fore, hand] : { std::array<size_t, 3>{ 2, 3, 4 }, std::array<size_t, 3>{ 7, 8, 9 } }) {
            CHECK(ff::Len(at(m, up, up) - at(was, up, up)) < 1e-3f);                                              // the shoulder stays
            CHECK(ff::Len(at(m, up, fore) - at(m, fore, fore)) < 1e-3f && ff::Len(at(m, fore, hand) - at(m, hand, hand)) < 1e-3f);   // and the joints meet
            CHECK(ff::Dot(at(m, hand, hand) - at(was, 0, 0), ahead) > 0.12f);                                     // the hand is before him
        }
        CHECK(ff::Len(at(m, 4, 4) - grip) < 0.02f && ff::Len(at(m, 9, 9) - at(m, 4, 4)) < 0.26f);
        {   // the sack: over the right shoulder, its neck above it and no longer before his chest
            const h::V neck = at(m, 6, 6) - (at(was, 2, 2) + at(was, 7, 7)) * 0.5f, right = ff::Cross({ 0, 1, 0 }, ahead);
            CHECK(std::fabs(ff::Dot(neck, ahead) - h::kNeck[2]) < 1e-3f && std::fabs(ff::Dot(neck, right) - h::kNeck[0]) < 1e-3f && std::fabs(neck[1] - h::kNeck[1]) < 1e-3f);
        }
        for (const size_t same : { size_t(0), size_t(1) }) CHECK(ff::Len(at(m, same, same) - at(was, same, same)) < 1e-6f);
        CHECK(ff::Len(at(m, 5, 5) - at(m, 4, 4)) < 0.2f);                                                        // the fingers go with the hand
    }
    std::vector<Bone34> few(3, still);
    h::Hold(few, bind, arms, { 0, 0, -1 });                                                                       // (too few bones: nothing happens)

    // The settings: kept in the file with Blizzard, and no preset takes them away.
    scit::core::ModConfig c;
    CHECK(c.coop_ice && c.coop_tough && c.coop_share && c.coop_thaw == 1);
    if (scit::core::HasBlizzard(c)) {
        c.coop_ice = false; c.coop_thaw = 2; c.coop_tough = false; c.coop_share = false;
        const auto back = scit::core::ParseConfigToml(scit::core::SerializeConfigToml(c)).config;
        CHECK(!back.coop_ice && back.coop_thaw == 2 && !back.coop_tough && !back.coop_share);
    }
    return 0;
}

static int TestBook() {
    namespace bo = scit::menu::book;
    namespace ga = scit::overlay::garden;
    using R = bo::View::Row;
    bo::View v;
    v.cats.assign(7, "x");
    const auto row = [&](R::Kind k, std::vector<std::string> names = {}) { R r; r.kind = k; r.names = std::move(names); if (k == R::Dots) r.colours.assign(5, 1u); v.rows.push_back(r); };
    row(R::Head); row(R::Pills, { "a", "b", "c", "d" }); row(R::Switch, { "Off", "On" }); row(R::Step); row(R::Head); row(R::Rail); row(R::Press); row(R::Dots); row(R::Info);
    for (int i = 0; i < 9; ++i) row(R::Pills, { "a", "b" });
    int part = 0;
    for (int page : { bo::kList, bo::kHeroPage, bo::kCardPage }) {
        v.page = page; v.top = 0; v.pad = false;
        v.rows[1].names.resize(page == bo::kHeroPage ? 3 : 4, "d");   // (beside the hero more than three become a step)
        v.version.assign(1, {});
        v.version[0].names = { "a", "b", "c" };
        v.cards = { "a", "b", "c" };
        const bo::Box list = bo::ListBox(page);
        CHECK(list.y + list.h <= bo::kStory.y && bo::ScrollBox(page).x + 9 <= bo::In(1396, 0, 0, 0).x);
        for (int i = 0; i < 7; ++i) { const auto b = bo::CatBox(i); CHECK(bo::At(v, b.x + 5, b.y + 5, part) == bo::kCat0 + i && b.y + b.h < bo::kBackBox.y && b.x + b.w < list.x); }
        CHECK(bo::At(v, bo::kBackBox.x + 5, bo::kBackBox.y + 5, part) == bo::kBack);
        // All the way down with the keys: every row that can be chosen comes by, shows, and is found by the pointer.
        int f = bo::FirstItem(v), seen = 0;
        for (int k = 0; k < 40; ++k) {
            if (f >= bo::kRow0) {
                bo::Reveal(v, f - bo::kRow0);
                const auto b = bo::RowBox(v, f - bo::kRow0);
                CHECK(b.w > 0.f && b.y >= list.y && b.y + b.h <= list.y + list.h + 0.5f && bo::At(v, b.x + 3, b.y + 26, part) == f);
                const auto w = bo::ValueBox(v, f - bo::kRow0);
                CHECK(w.x > b.x + 150.f && w.x + w.w < b.x + b.w);
            }
            const int to = bo::Step(v, f, 0, 1);
            if (to == f) break;
            CHECK(bo::Step(v, to, 0, -1) == f);
            f = to; ++seen;
        }
        CHECK(f == bo::kRow0 + int(v.rows.size()) - 1 && seen >= 15 && v.top == bo::LastTop(v));
        CHECK(bo::Step(v, f, 1, 0) == f && bo::Step(v, bo::kCat0 + 2, 1, 0) == bo::FirstItem(v));
        v.pad = true;
        CHECK(bo::Step(v, bo::kCat0 + 6, 0, 1) == bo::kCat0 + 6 && bo::At(v, bo::kBackBox.x + 5, bo::kBackBox.y + 5, part) != bo::kBack);
    }
    // Both heroes in the square: two lines of versions, one below the other, each found by the pointer. And two pictures instead of three.
    v.page = bo::kHeroPage; v.top = 0; v.pad = false;
    v.version.assign(2, {});
    for (auto& n : v.version) n.names = { "a", "b", "c" };
    CHECK(bo::Step(v, bo::kHero, 0, 1) == bo::kVersion && bo::Step(v, bo::kVersion, 0, 1) == bo::kVersion2 && bo::Step(v, bo::kVersion2, 0, 1) == bo::kRow0 + 1);
    CHECK(bo::Step(v, bo::kRow0 + 1, 0, -1) == bo::kVersion2 && bo::Step(v, bo::kVersion2, 0, -1) == bo::kVersion);
    for (int l = 0; l < 2; ++l) {
        const auto b = bo::Part(bo::VersionPills(true, l), 3, 1);
        CHECK(bo::At(v, b.x + 5, b.y + 5, part) == bo::kVersion + l && part == 1);
        CHECK(bo::VersionBox(true, l).y >= bo::HeroBox(true).y + bo::HeroBox(true).h && bo::VersionBox(true, l).y + 52.f < bo::kStory.y);
    }
    v.heroes = false;   // Santa alone: nothing to choose in the square
    v.version.resize(1);
    CHECK(bo::FirstItem(v) == bo::kVersion && bo::Step(v, bo::kVersion, 0, -1) == bo::kVersion);
    CHECK(bo::At(v, bo::HeroBox(false).x + 9, bo::HeroBox(false).y + 9, part) == bo::kNobody);
    v.page = bo::kCardPage;
    v.cards = { "a", "b" };
    CHECK(bo::At(v, bo::CardBox(1, 2).x + 5, bo::CardBox(1, 2).y + 5, part) == bo::kCards && part == 1 && std::fabs(bo::CardBox(1, 2).x + bo::CardBox(1, 2).w - bo::CardBox(2, 3).x - bo::CardBox(2, 3).w) < 0.5f);
    v.page = bo::kList; v.top = 0; v.rows[1].names.resize(4, "d");
    const auto pill = bo::Part(bo::ValueBox(v, 1), 4, 2);
    CHECK(bo::At(v, pill.x + 5, pill.y + 5, part) == bo::kRow0 + 1 && part == 2);
    const auto fit = bo::FitTo(2560.f, 1600.f);
    CHECK(std::fabs(fit.scale - 2560.f / 1920.f) < 1e-4f && fit.x == 0.f && fit.y > 0.f);
    // Rosso's frame: red turns orange, green stays green, the cream and what cannot be seen are kept.
    const auto hue = [](uint32_t c) { return std::array<int, 3>{ int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255) }; };
    const auto red = hue(ga::Recolour(0xffb3202a)), green = hue(ga::Recolour(0xff4f8a34));
    CHECK(red[0] > red[1] && red[1] > red[2] + 20 && red[1] > 70);
    CHECK(green[1] > green[0] && green[1] > green[2] + 40);
    CHECK(ga::Recolour(0x00000000) == 0 && (ga::Recolour(0x80b3202a) >> 24) == 0x80 && ga::Recolour(0xffffffff) == 0xffffffff);
    for (const auto& s : ga::kAlong) CHECK(s.x < 780.f && s.y < 40.f);
    if (scit::core::kDefinitive) {
        const auto left = scit::menu::SettingsWithoutPlace();
        for (const auto& l : left) printf("no place in Settings: %ls\n", l.c_str());
        CHECK(left.empty());
        for (int m : { 0, 1, 5, 6, 7, 8, 9, 10 }) {   // every soundtrack of its menu stays chosen
            scit::core::ModConfig c;
            c.music_source = m;
            scit::core::presets::Definitive(c);
            CHECK(c.music_source == m);
        }
    }
    return 0;
}

// Every setting of the menus, chosen, saved and read again at the next start.
struct OfThisEdition {   // the settings of the mod this is, as its own file and menus have them; afterwards they are as they were: all groups may run in one process
    scit::core::ModConfig& c = const_cast<scit::core::ModConfig&>(scit::core::PluginMain::Instance().UserConfig());
    const scit::core::ModConfig was = c;
    ~OfThisEdition() { c = was; }
    OfThisEdition(const OfThisEdition&) = delete;
    OfThisEdition& operator=(const OfThisEdition&) = delete;
    OfThisEdition() {
#ifdef SCIT_BLIZZARD_BUILD
    c.edition = 2; c.fpsShell = true;
#else
    c.edition = 1; c.fpsShell = false;
#endif
    scit::core::presets::AtStart(c);
    }
};
static int TestSettingsKept() {
    int seen = 0;
    const OfThisEdition mine;
    const auto lost = scit::menu::SettingsNotKept(seen);
    printf("%d settings stepped through\n", seen);
    CHECK(seen > 40);
    for (const auto& l : lost) printf("not kept: %ls\n", l.c_str());
    CHECK(lost.empty());
#ifdef SCIT_BLIZZARD_BUILD
    const auto late = scit::menu::SettingsNotReached();
    for (const auto& l : late) printf("not in the level: %ls\n", l.c_str());
    CHECK(late.empty());
#endif
    return 0;
}

// The three mods' Settings side by side: this prints them all (build/parity.py compares), and holds what each must have.
static int TestSettingsAlike() {
    const OfThisEdition mine;
    const auto list = scit::menu::SettingsList();
    const auto utf = [](const std::wstring& s) { std::string o(s.size() * 3 + 1, 0); o.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), o.data(), int(o.size()), nullptr, nullptr))); return o; };
    for (const auto& l : list) printf("ROW\t%s\t%s\t%s\t%s\t%s\t%s\n", utf(l.category).c_str(), utf(l.section).c_str(), utf(l.label).c_str(), utf(l.options).c_str(), utf(l.now).c_str(), utf(l.words).c_str());
    CHECK(list.size() > 40);
    // What has nothing to do with how a mod plays is in all three, by the same name and with the same choices ("" : not looked at).
    static const wchar_t* const kEverywhere[][2] = {
        { L"Mouse Sensitivity", L"slider" }, { L"Quick Restart Key", L"Off, F5, F6, F7, F8, Backspace" }, { L"Right Stick Sensitivity", L"slider" }, { L"Left Stick Dead Zone", L"slider" },
        { L"Right Stick Dead Zone", L"slider" }, { L"Vibration", L"slider" }, { L"Input Device", L"" }, { L"Invert Horizontal", L"Off, On" }, { L"Invert Vertical", L"Off, On" }, { L"Field of View", L"slider" },
        { L"Window Mode", L"" }, { L"Resolution", L"" }, { L"Window Size", L"" }, { L"Monitor", L"" }, { L"Vertical Sync", L"" }, { L"Frame Rate Limit", L"30 fps, 60 fps, 75 fps, 90 fps, 120 fps, 144 fps" },
        { L"Shadows", L"Low, Good, Best" }, { L"Texture Filtering", L"" }, { L"Level Timer", L"Off, On" }, { L"FPS Counter", L"Off, On" }, { L"Frame Time Graph", L"Off, On" },
        { L"Display Position", L"Top Left, Top Right, Bottom Left, Bottom Right" }, { L"Rosso's Levels", L"Night, Day" },
        { L"Music", L"slider" }, { L"Effects", L"slider" }, { L"Ambience", L"slider" }, { L"Voices", L"slider" }, { L"Menu Sounds", L"slider" }, { L"Soundtrack", L"" }, { L"Shuffle", L"Off, On" } };
    int missing = 0;
    for (const auto& want : kEverywhere) {
        const auto it = std::find_if(list.begin(), list.end(), [&](const auto& l) { return l.label == want[0]; });
        if (it == list.end()) { printf("not in this mod's Settings: %ls\n", want[0]); ++missing; }
        else if (*want[1] && it->options != want[1]) { printf("%ls: %ls instead of %ls\n", want[0], it->options.c_str(), want[1]); ++missing; }
    }
    CHECK(missing == 0);
    if (const auto n = std::count_if(list.begin(), list.end(), [](const auto& l) { return l.category == L"Keys"; }); n > 0) {   // v127 Blizzard: every key can be changed there
        printf("%d rows on Keys\n", int(n));
        CHECK(n == scit::core::bkeys::kCount + 1);   // and the one that sets them all back
        CHECK(std::any_of(list.begin(), list.end(), [](const auto& l) { return l.category == L"Keys" && l.label == L"Checkpoint Travel"; }));
    }
    int silent = 0;   // and every row says what it does (the keys say it by their names)
    for (const auto& l : list) if (l.words.empty() && l.category != L"Keys") { printf("no words: %ls\n", l.label.c_str()); ++silent; }
    CHECK(silent == 0);
    return 0;
}

int main(int argc, char** argv) {
    std::set_terminate([] {   // says what went wrong; without it only a number is left
        try { if (auto e = std::current_exception()) std::rethrow_exception(e); } catch (const std::exception& e) { std::fprintf(stderr, "ended by: %s\n", e.what()); } catch (...) {}
        std::fflush(nullptr);
        std::_Exit(3);
    });
    struct Group { const char* name; int (*run)(); };
#define GROUP(f) { #f, &f }
    static const Group groups[] = {
        GROUP(TestAobAndAslr),
        GROUP(TestConfigAndLeaderboard),
        GROUP(TestFramePacing),
        GROUP(TestHookManagerAndDisasm),
        GROUP(TestPeDetection),
        GROUP(TestControllerAndProjection),
        GROUP(TestMenuFiles),
        GROUP(TestChoices),
        GROUP(TestSettingsScreen),
        GROUP(TestFreeCamera),
        GROUP(TestSkinAndConfigV5),
        GROUP(TestGameFont),
        GROUP(TestKeyHold),
        GROUP(TestMenuV17),
        GROUP(TestBook), GROUP(TestSettingsKept), GROUP(TestSettingsAlike), GROUP(TestFlow), GROUP(TestTogether), GROUP(TestDuo),
        GROUP(TestAdventureV171),
        GROUP(TestLockOn),
        GROUP(TestCameraV192),
        GROUP(TestTeam),
        GROUP(TestExperimental),
        GROUP(TestMoveClips),
        GROUP(TestStylesV7),
        GROUP(TestModesV8),
        GROUP(TestCreatures),
        GROUP(TestRandomV9),
        GROUP(TestHome1),
        GROUP(TestHome2),
        GROUP(TestHome3),
        GROUP(TestHome4),
        GROUP(TestHome5),
        GROUP(TestAdvent),
        GROUP(TestAdvent1),
        GROUP(TestAdvent2),
        GROUP(TestAdvent3),
        GROUP(TestAdvent4),
        GROUP(TestAdvent5),
        GROUP(TestAdvent6),
        GROUP(TestHardThemesV12),
        GROUP(TestScoreGuard),
        GROUP(TestRide),
        GROUP(TestDeadlyHeight),
        GROUP(TestShooter),
        GROUP(TestNight),
        GROUP(TestCut),
        GROUP(TestGuard),
        GROUP(TestFights),
        GROUP(TestPose),
        GROUP(TestMusic),
        GROUP(TestInstaller),
        GROUP(TestBackdrop),
        GROUP(TestWatchdog),
        GROUP(TestFeet),
        GROUP(TestRossoScenery),
    };
#undef GROUP
    const bool rest = argc > 1 && std::strcmp(argv[1], "--rest") == 0;
    for (int a = rest ? 2 : 1; a < argc; ++a) {
        bool known = false;
        for (const Group& g : groups) known = known || std::strcmp(g.name, argv[a]) == 0;
        if (!known) { std::printf("No such test group: %s\n", argv[a]); return 1; }
    }
    for (const Group& g : groups) {
        bool named = false;
        for (int a = rest ? 2 : 1; a < argc; ++a) named = named || std::strcmp(g.name, argv[a]) == 0;
        if (argc > 1 && named == rest) continue;
        const ULONGLONG from = GetTickCount64();
        // The menus are made once, for the mod the settings say (as in the game). These two are that mod from the start, the others the joined edition:
        // with others they get a process of their own.
        if (rest || argc != 2)
            if (!std::strcmp(g.name, "TestSettingsKept") || !std::strcmp(g.name, "TestSettingsAlike")) {
                wchar_t exe[MAX_PATH]{};
                GetModuleFileNameW(nullptr, exe, MAX_PATH);
                const std::wstring name(g.name, g.name + std::strlen(g.name));
                std::fflush(nullptr);
                if (_wspawnl(_P_WAIT, exe, L"scit_native_tests", name.c_str(), nullptr) != 0) { std::printf("%s failed\n", g.name); return 1; }
                continue;
            }
        if (g.run() != 0 || g_failed) return 1;
        std::printf("[%s: %.1f s]\n", g.name, double(GetTickCount64() - from) / 1000.0);
    }
    std::printf("All %d native checks passed.\n", g_test_count);
    return 0;
}
