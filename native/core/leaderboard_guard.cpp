#include "core/leaderboard_guard.hpp"
#include "gameplay/coop.hpp"

#include <cmath>

namespace scit::core {

const char* FeatureCategoryToString(FeatureCategory c) {
    switch (c) {
    case FeatureCategory::VisualOnly: return "Visual-only";
    case FeatureCategory::Compatibility: return "Compatibility";
    case FeatureCategory::Accessibility: return "Accessibility";
    case FeatureCategory::GameplayAltering: return "Gameplay-altering";
    case FeatureCategory::Experimental: return "Experimental";
    }
    return "Unknown";
}

LeaderboardStatus EvaluateLeaderboardCompatibility(const ModConfig& cfg) {
    LeaderboardStatus status;
    const bool gameplayAlteringActive =
        cfg.gameplay_enabled &&
        (cfg.jump_buffering ||
         cfg.coyote_time_override ||
         std::fabs(cfg.air_control_scale - 1.0f) > 0.01f ||
         std::fabs(cfg.santa_speed - 1.0f) > 0.01f ||
         cfg.stomp_kills || cfg.gift_finder || cfg.checkpoint_travel || cfg.free_move || cfg.key_strafe || cfg.pit_rescue ||
         cfg.practice_mode ||
         cfg.infinite_lives || cfg.AnyMove()) ||
        (cfg.creature_fight != 0 && cfg.creature_where == 1) || cfg.creature_speed > 1.001f || cfg.creature_tough > 0 || cfg.creature_knock > 0 || cfg.creature_rush > 0 ||   // v20, v37
        cfg.bells > 0 || cfg.game_mode == 1 || cfg.game_mode == 2 || AdventureLike(cfg.game_mode);   // v8: the Slayer modes (v17.1: and
                                                    // Adventure) bring bounce kills and the sack attack
                                                    // (Time Attack only times the run; its style counts on its own)
    // v9: Random chapter levels are episode 6 (601-604), which the game's own records and boards don't have;
    // their mod records are kept apart by seed (modes.cpp RecordKey), so they need no switch here.

    std::vector<FeatureDescriptor> features = {
        {"borderless", "Borderless Fullscreen", FeatureCategory::Compatibility, cfg.window_mode == WindowMode::Borderless},
        {"msaa", "MSAA Override", FeatureCategory::VisualOnly, cfg.msaa_samples >= 0},
        {"anisotropy", "Anisotropic Filtering", FeatureCategory::VisualOnly, cfg.anisotropy >= 0},
        {"frame_limiter", "Safe Frame Limiter (<=150 FPS)", FeatureCategory::Compatibility, cfg.fps_limit > 0 && cfg.fps_limit <= 150},
        {"unverified_fps", "Unverified FPS (>150)", FeatureCategory::Experimental, cfg.allow_unverified_fps},
        {"fov", "FOV / Camera Aspect", FeatureCategory::VisualOnly, cfg.camera_enabled},
        {"controls", "Input Remapping & Deadzones", FeatureCategory::Accessibility, cfg.controls_enabled},
        {"present_tracker", "Present Tracker HUD", FeatureCategory::Accessibility, cfg.gameplay_enabled && cfg.present_tracker},
        {"gameplay_altering", "Gameplay QoL (Jump Buffer/Coyote/Air/Practice)", FeatureCategory::GameplayAltering, gameplayAlteringActive},
        // v11: playing together shares presents and checkpoints between two games.
        {"coop", "Online co-op", FeatureCategory::GameplayAltering, gameplay::coop::Active()},
    };

    for (const auto& f : features) {
        if (!f.enabled) continue;
        if (f.category == FeatureCategory::GameplayAltering || f.category == FeatureCategory::Experimental) {
            status.leaderboard_compatible = false;
            status.blocking_features.push_back(f.name + " [" + FeatureCategoryToString(f.category) + "]");
        }
    }

    if (!status.leaderboard_compatible) {
        status.summary = "Restricted (Leaderboard Guard Active)";
    } else {
        status.summary = "Clean (Visual/Accessibility/Compatibility only)";
    }
    return status;
}

} // namespace scit::core
