#include "core/instance.hpp"
#include "core/plugin_main.hpp"
#include "audio/audio_config.hpp"
#include "audio/music_player.hpp"
#include "core/leaderboard_guard.hpp"
#include "core/presets.hpp"
#include "anim/anim_player.hpp"
#include "game/game_api.hpp"
#include "gameplay/looks.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/moving.hpp"
#include "gameplay/ride.hpp"
#include "gameplay/strafe.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/random_chapter.hpp"
#include "menu/menu_files.hpp"
#include "importer/own_models.hpp"
#include "menu/native_menu.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "hooks/hook_manager.hpp"
#include "input/controller_hooks.hpp"
#include "input/input_manager.hpp"
#include "overlay/overlay_renderer.hpp"
#include "performance/frame_limiter.hpp"
#include "performance/hitches.hpp"
#include "rendering/world_camera.hpp"
#include "rendering/backdrop.hpp"

#include "core/choices.hpp"
#include <sstream>

namespace scit::core {

PluginMain& PluginMain::Instance() {
    static PluginMain inst;
    return inst;
}

void PluginMain::EnsureInitialized(HMODULE self_module) {
    if (initialized_) return;
    initialized_ = true;

    wchar_t modPath[MAX_PATH] = {};
    if (self_module && GetModuleFileNameW(self_module, modPath, MAX_PATH) > 0) {
        std::wstring full(modPath);
        auto pos = full.find_last_of(L"\\/");
        base_dir_ = (pos != std::wstring::npos) ? full.substr(0, pos) : L".";
    } else {
        base_dir_ = L".";
    }

    // v65: two mods share these files. Each installer leaves a list of what it installed, and by those the game knows
    // which is here; without either (a copy put here by hand) both are. Blizzard keeps its settings in a file of its
    // own: alone, all of them; beside the platform mod, its own rows only.
    const auto there = [&](const wchar_t* name) { return GetFileAttributesW((base_dir_ + L"\\" + name).c_str()) != INVALID_FILE_ATTRIBUTES; };
    [[maybe_unused]] const bool platformHere = there(L"scit-enhanced-manifest.txt"), blizzardHere = there(L"scit-blizzard-manifest.txt");
#ifdef SCIT_BLIZZARD_BUILD
    // v69: built as Blizzard's own project: whatever lies in the folder, this is the first-person mod alone. The
    // platform mod's moves, modes, presets and co-op are not reachable from it.
    const int edition = 2;
#elif defined(SCIT_DEFINITIVE_BUILD)
    const int edition = 1;   // the first-person mode is not in it, whatever lies in the folder
#else
    const int edition = platformHere == blizzardHere ? 0 : platformHere ? 1 : 2;
#endif
    blizzard_path_ = base_dir_ + L"\\scit-blizzard.toml";
#ifdef SCIT_BLIZZARD_BUILD
    blizzard_file_ = true;
#else
    blizzard_file_ = blizzardHere && !kDefinitive;
#endif
    config_path_ = kDefinitive ? base_dir_ + (CheckRun() ? L"\\santa-rosso.check.toml" : L"\\santa-rosso.toml") : edition == 2 ? blizzard_path_ : base_dir_ + L"\\scit-enhanced.toml";
    auto cfgRes = LoadConfigFile(config_path_);
    config_ = cfgRes.config;
    if (edition == 0 && blizzardHere && there(L"scit-blizzard.toml")) CopyBlizzard(config_, LoadConfigFile(blizzard_path_).config);
    config_.edition = edition;
    if (!kDefinitive && edition != 2 && !cfgRes.camera_free_seen) config_.camera_free = true;   // new, and on for everyone once

    instance::Detect();   // v15: a second copy beside the first (local co-op) gets its own log and saves
    const auto shared=base_dir_+L"\\scit-shared.toml";
    if (!kDefinitive) {
        if(there(L"scit-shared.toml")) CopySharedFile(config_,LoadConfigFile(shared));   // v90: World look and controls too
        else if(instance::Index()==0){
            for(const auto& path:{config_path_,blizzard_path_})
                CopyFileW(path.c_str(),(path+L".before-hub").c_str(),TRUE);
            SaveConfigFileAtomic(shared,config_);
        }
    }
    if(blizzard_file_ && (edition==2 || !config_.combinedMenu)){
        const auto previous=config_;
        config_path_=blizzard_path_;
        if(there(L"scit-blizzard.toml")) config_=LoadConfigFile(blizzard_path_).config;
        CopyShared(config_,previous);
        config_.world_enabled=previous.world_enabled;   // v90: shared
        config_.edition=2;
        config_.fpsShell=true;
    }
    file_window_mode_ = config_.window_mode;
    if (config_.coop_local) config_.window_mode = WindowMode::Windowed;   // two windows side by side

    const auto logLevel = diagnostics::ParseLogLevel(config_.log_level);
    diagnostics::Logger::Instance().Init(base_dir_ + (instance::Index() ? L"\\scit-enhanced.2.log" :
#ifdef SCIT_BLIZZARD_BUILD
                                         L"\\scit-blizzard.log"
#elif defined(SCIT_DEFINITIVE_BUILD)
                                         L"\\santa-rosso.log"
#else
                                         L"\\scit-enhanced.log"
#endif
                                         ), logLevel,
                                         config_.max_log_bytes);
    if (!kDefinitive && edition == 1 && !config_.fpsShell && !config_.choices_made) {   // the four choices, for the first time
        if (cfgRes.loaded_from_file) {
            CopyFileW(config_path_.c_str(), (config_path_ + L".before-choices").c_str(), TRUE);   // how it was set before: kept beside it
            choices::Translate(config_);
        } else choices::SetDefaults(config_);
        presets::NormalizeMasters(config_);
        std::string now;
        for (int i = 0; i < choices::kCount; ++i) now += " " + std::to_string(choices::Get(config_, i));
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "core", "The four choices, set for the first time:%s", now.c_str());
    }
    if (!kDefinitive && edition == 1 && !config_.fpsShell) {
        choices::KeepFixes(config_);   // its menus have no rows for them
        game::CountClassicLevels(true);
    }
    if (kDefinitive) {
        game::CountClassicLevels(true);
        if (!cfgRes.loaded_from_file) presets::SetGraphics(config_, 1);   // the first start: the HD game as it came; Classic and Deluxe are one row away
        if (!cfgRes.camera_free_seen && config_.camera_follow < 0.01f) config_.camera_follow = 1.f;   // Free: behind him again when he runs on
        presets::Definitive(config_);
    }
    if (BlizzardOnly(config_)) {   // v64: the platform game is the original one here, with the fixes and nothing else
        presets::BlizzardAlone(config_);
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "core", "Blizzard only: the platform game plays as the original");
    }
    auto& log = diagnostics::Logger::Instance();

    log.Log(diagnostics::LogLevel::Info, "core", "Edition %d, primary %ls, separate Blizzard settings %d, window mode %d",
            edition, config_path_.c_str(), int(edition == 0 && blizzardHere), int(config_.window_mode));
    log.Log(diagnostics::LogLevel::Info, "core", "SCIT HD Enhanced %s initializing", SCIT_ENHANCED_VERSION);
    for (const auto& w : cfgRes.warnings) {
        log.Log(diagnostics::LogLevel::Warn, "config", "%s", w.c_str());
    }

    build_info_ = DetectCurrentProcessBuild();
    log.Log(
        diagnostics::LogLevel::Info,
        "version",
        "Exe=%s | PE32=%d | Known=%d | Timestamp=%u | SHA256=%s",
        build_info_.build_label.c_str(),
        build_info_.is_valid_pe32 ? 1 : 0,
        build_info_.is_known_game_build ? 1 : 0,
        build_info_.timestamp,
        build_info_.sha256.c_str());

    if (!config_.enabled) {
        pass_through_ = true;
        log.Log(diagnostics::LogLevel::Info, "core", "Disabled via config; entering safe pass-through mode.");
        return;
    }

    if (build_info_.is_known_game_build) {
        pass_through_ = false;
        for (const auto& spec : GetKnownGameSignatures()) {
            auto res = AobScanner::ScanModule(build_info_, spec);
            log.Log(
                res.validated ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn,
                "aob",
                "Signature %s: found=%d unique=%d validated=%d rva=0x%X",
                res.name.c_str(),
                res.found ? 1 : 0,
                res.unique ? 1 : 0,
                res.validated ? 1 : 0,
                static_cast<unsigned>(res.rva));
            signatures_.push_back(std::move(res));
        }
        input::ControllerHooks::Install(build_info_.module_base);
        instance::InstallSaveRedirect(build_info_.module_base);

        // Native "Mod Options" window + live gameplay / audio features.
        game::Init(build_info_.module_base, true);
        std::wstring gameDir = L".";
        {
            wchar_t exe[MAX_PATH] = {};
            if (GetModuleFileNameW(nullptr, exe, MAX_PATH) > 0) {
                std::wstring e(exe);
                const auto slash = e.find_last_of(L"\\/");
                if (slash != std::wstring::npos) gameDir = e.substr(0, slash);
            }
        }
        if (!kDefinitive) {   // the pieces of our own, before the game reads its lists. Without the extra levels nothing needs them.
            std::string note;
            const bool wanted = config_.extra_levels, there = wanted && importer::EnsureOwnPieces(gameDir, note);
            if (!wanted) importer::RemoveOwnPieces(gameDir);
            else log.Log(there ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn, "pieces", "Pieces of our own: %s", note.c_str());
            gameplay::random_chapter::OwnPieces(there);
        }
        const auto menuFiles = menu::EnsureMenuFiles(gameDir, config_.fpsShell?7:config_.edition==1?(kDefinitive?4:6):5);
        menu::Install(menuFiles.ok && menuFiles.native_window);
        gameplay::GameplayQol::Instance().InstallHooks();
        gameplay::CameraControl::Instance().InstallHook();
        gameplay::moves::Install();
        gameplay::pit::Install();
        gameplay::ride::Install();
        gameplay::moving::Install();
        if (!game::WatchLevels()) log.Log(diagnostics::LogLevel::Warn, "startup", "The way a level is put back differs: after Restart the level time goes on");
        gameplay::strafe::Install();
        rendering::world_camera::Install();
        rendering::backdrop::Install();
        anim::Install();
        gameplay::travel::Install();
        gameplay::random_chapter::Install();
        gameplay::looks::Install();
        gameplay::heroes::Install();
    } else {
        pass_through_ = true;
        log.Log(diagnostics::LogLevel::Warn, "version", "Unknown executable build; engine hooks disabled (safe pass-through).");
    }

    audio::AudioMixer::Instance().InstallLate();
    audio::music::InstallLate();
    audio::AudioMixer::Instance().Apply(config_);

    display::DisplayManager::Instance().ApplyDpiAwareness(config_);
    display::DisplayManager::Instance().RefreshMonitors();
    performance::FrameLimiter::Instance().Initialize();

    const auto lb = EvaluateLeaderboardCompatibility(config_);
    log.Log(diagnostics::LogLevel::Info, "leaderboard", "Status: %s", lb.summary.c_str());
}

void PluginMain::SetShooterMode(bool on) {
    if (on == shooter_) return;
    if (on) {
        shooter_config_ = config_;
        presets::Apply(shooter_config_, 0);            // Classic: none of the platform game's extras
        shooter_config_.music_source = config_.music_source;
        shooter_config_.chapter_tone = config_.chapter_tone;
        shooter_config_.chapter_levels = config_.chapter_levels;   // v69: the extra levels in first person
        // v90: aim, sticks and the World look as the player set them, in every menu (before: the Blizzard menu only).
        shooter_config_.controls_enabled = true;
        CopyControls(shooter_config_, config_);
        CopyWorldLook(shooter_config_, config_);
        shooter_config_.world_enabled = config_.world_enabled;
        shooter_config_.game_mode = 0;
        if (!BlizzardOnly(config_)) shooter_config_.practice_mode = shooter_config_.present_tracker = false;   // v90: the restart key works here too (as the pause menu's Restart level); v126: so do these
        shooter_config_.infinite_lives = true;         // a death costs the way back from the checkpoint, nothing more
        // v56: its creatures are the mod's fighting ones at their hardest: they hear and see far, all come at once,
        // charge, leap up to him and throw (shooter/enemy_brain.hpp has what the shooter adds).
        shooter_config_.creature_fight = 2;
        shooter_config_.creature_where = 1;
        shooter_config_.creature_reach = 3;
        shooter_config_.creature_sight = 2;
        const int level = std::clamp(duo_level_ >= 0 ? duo_level_ : config_.blizzard_level, 0, 2);
        shooter_config_.creature_attackers = level == 0 ? 2 : 0;
        shooter_config_.creature_quick = level;
        shooter_config_.creature_rush = level;
        shooter_config_.creature_speed = level == 2 ? 1.25f : level == 1 ? 1.15f : 1.f;
        shooter_config_.creature_tough = 0;
        shooter_config_.creature_knock = 0;
        shooter_config_.fov_degrees = std::clamp(config_.blizzard_fov, 100.f, 190.f);           // shooter_math.hpp kViewFov: 70 degrees from top to bottom
        presets::NormalizeMasters(shooter_config_);
    }
    shooter_ = on;
    night_ = false;
    if (on && duo_level_ >= 0) SyncBlizzard();
}

void PluginMain::SetDuo(int level, int balance, bool paths) {
    level = std::clamp(level, -1, 3);
    if (level == duo_level_ && balance == duo_balance_ && paths == duo_paths_) return;
    duo_level_ = level;
    duo_balance_ = balance;
    duo_paths_ = paths;
    SyncBlizzard();
}

void PluginMain::SyncBlizzard() {
    if (!shooter_) return;
    CopyShared(shooter_config_,config_);   // v90: with the World look and the controls, in every menu
    shooter_config_.world_enabled = config_.world_enabled;
    shooter_config_.controls_enabled = true;
    shooter_config_.santa_sky = config_.santa_sky; shooter_config_.rosso_sky = config_.rosso_sky;   // v126: changed over a pause, the light changes at once
    shooter_config_.quick_restart_enabled = config_.quick_restart_enabled; shooter_config_.quick_restart_key = config_.quick_restart_key;
    if (night_) return;   // v90: Long Night keeps its own creatures (below are Blizzard's)
    if (BlizzardOnly(config_)) { shooter_config_.practice_mode = config_.practice_mode; shooter_config_.present_tracker = config_.present_tracker; }
    CopyBlizzard(shooter_config_, config_);
    if (duo_level_ >= 0) {
        shooter_config_.blizzard_level = duo_level_;
        shooter_config_.blizzard_balance = duo_balance_;
        shooter_config_.blizzard_paths = duo_paths_;
        shooter_config_.blizzard_returns = false;   // the two games would each bring them back at a moment of their own
        shooter_config_.blizzard_extra = 0;
    }
    const int level = std::clamp(shooter_config_.blizzard_level, 0, 2);
    shooter_config_.creature_attackers = level == 0 ? 2 : 0;
    shooter_config_.creature_quick = level;
    shooter_config_.creature_rush = level;
    shooter_config_.creature_speed = level == 2 ? 1.25f : level == 1 ? 1.15f : 1.f;
    shooter_config_.fov_degrees = std::clamp(config_.blizzard_fov, 100.f, 190.f);
}

void PluginMain::SetNightMode(bool on) {
    if (on == shooter_) return;
    if (on) {
        shooter_config_ = config_;
        presets::Apply(shooter_config_, 0);            // Classic: none of the platform game's extras
        shooter_config_.music_source = config_.music_source;
        shooter_config_.chapter_tone = config_.chapter_tone;
        shooter_config_.chapter_levels = config_.chapter_levels;   // v69: the extra levels in first person
        // v90: aim, sticks and the World look as the player set them, in every menu (before: the Blizzard menu only).
        shooter_config_.controls_enabled = true;
        CopyControls(shooter_config_, config_);
        CopyWorldLook(shooter_config_, config_);
        shooter_config_.world_enabled = config_.world_enabled;
        shooter_config_.game_mode = 0;
        shooter_config_.practice_mode = shooter_config_.present_tracker = false;   // v90: the restart key works here too (as the pause menu's Restart level)
        shooter_config_.infinite_lives = true;         // a death costs the way back from the checkpoint
        shooter_config_.santa_anims = 1;               // his own run and steps, and the sack swings
        // Its creatures are the mod's fighting ones: they see and hear far, all come at once, charge, leap and throw.
        shooter_config_.creature_fight = 2;
        shooter_config_.creature_where = 1;
        shooter_config_.creature_reach = 3;
        shooter_config_.creature_sight = 2;
        shooter_config_.creature_attackers = 0;
        shooter_config_.creature_quick = 1;
        shooter_config_.creature_rush = 1;
        shooter_config_.creature_speed = 1.1f;
        shooter_config_.creature_tough = 0;
        shooter_config_.creature_knock = 0;
        shooter_config_.fov_degrees = 100.f;           // night_math.hpp kCamFov: 50 degrees from top to bottom
        presets::NormalizeMasters(shooter_config_);
    }
    shooter_ = on;
    night_ = on;
}

bool PluginMain::IsOverlayAllowed() const {
    if (!config_.enabled) return false;
    if (!pass_through_) return true;
    // Allow overlay in synthetic d3d9_harness for validation
    return build_info_.exe_path.find("d3d9_harness") != std::string::npos;
}

bool PluginMain::SaveConfig() const {
    if (config_path_.empty()) return false;
    if (instance::Index() != 0) return true;   // v15: the second copy never writes the toml
    ModConfig saved = config_;   // (never the Blizzard mode's copy)
    if (saved.coop_local) saved.window_mode = file_window_mode_;   // the forced window isn't the user's choice
    if (blizzard_file_ && config_path_ != blizzard_path_) {   // v65: both mods: Blizzard's rows go to its own file as well
        ModConfig b = LoadConfigFile(blizzard_path_).config;
        CopyBlizzard(b, saved);
        SaveConfigFileAtomic(blizzard_path_, b);
    }
    if (kDefinitive) return SaveConfigFileAtomic(config_path_, saved);
    const auto shared=base_dir_+L"\\scit-shared.toml";
    if(!SaveConfigFileAtomic(shared,saved)) return false;
    return SaveConfigFileAtomic(config_path_, saved);
}

bool PluginMain::ExportDiagnostics() const {
    std::ostringstream ss;
    ss << "Version: " << SCIT_ENHANCED_VERSION << "\n";
    ss << "Build: " << build_info_.build_label << " | SHA256: " << build_info_.sha256 << "\n";
    ss << "PassThrough: " << (pass_through_ ? "Yes" : "No") << "\n";
    ss << "Modules: " << build_info_.modules.size() << "\n";
    ss << "Hooks: " << hooks::HookManager::Instance().GetSnapshot().size() << "\n";
    return diagnostics::Logger::Instance().ExportDiagnosticReport(base_dir_ + L"\\scit-enhanced-diag.txt", ss.str());
}

void PluginMain::Shutdown() {
    if (!initialized_) return;
    performance::hitches::Summary();
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "core", "Shutting down SCIT HD Enhanced.");
    overlay::OverlayRenderer::Instance().Shutdown();
    input::InputManager::Instance().DetachWindow();
    display::DisplayManager::Instance().RestoreWindowStyle();
    performance::FrameLimiter::Instance().Shutdown();
    hooks::HookManager::Instance().ShutdownAll();
    diagnostics::Logger::Instance().Shutdown();
    initialized_ = false;
}

} // namespace scit::core
