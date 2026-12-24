#pragma once

#include "core/aob_scanner.hpp"
#include "core/config.hpp"
#include "core/version_detect.hpp"

#include <windows.h>
#include <string>
#include <vector>

namespace scit::core {

class PluginMain {
public:
    static PluginMain& Instance();

    void EnsureInitialized(HMODULE self_module);
    void Shutdown();

    // v54: while the Blizzard mode is played, everything but the mode itself sees a plain copy of the settings (the
    // original game's rules, the player's own screen, sound and controls). The player's settings are never changed by it.
    ModConfig& GetConfig() { return shooter_ ? shooter_config_ : config_; }
    // v66: the player's own settings, whatever mode is played: what Mod Options shows and changes. (Its pages are built
    // once and keep the settings they were built on: built in a Blizzard level they kept that mode's working copy, and
    // every change made there was lost when the menu closed.)
    ModConfig& UserConfig() { return config_; }
    const ModConfig& GetConfig() const { return shooter_ ? shooter_config_ : config_; }
    void SetShooterMode(bool on);
    // v67: while Blizzard's own pages are open over a level the mode stays on, and its working copy takes every change
    // of the player's Blizzard rows at once (the world's field of view, the creatures' level, the weapon, the crosshair).
    void SyncBlizzard();
    // v125: Blizzard for two: how the creatures fight is the leader's (level -1: the player's own again). In the working copy only.
    void SetDuo(int level, int balance, bool paths);
    bool ShooterMode() const { return shooter_; }
    void SetNightMode(bool on);   // v60 Long Night: the same for the loot mode (the two never run together)
    const BuildInfo& GetBuildInfo() const { return build_info_; }
    const std::vector<SignatureResult>& GetSignatureResults() const { return signatures_; }

    bool IsPassThroughMode() const { return pass_through_; }
    bool IsOverlayAllowed() const;
    bool SaveConfig() const;
    bool ExportDiagnostics() const;
    std::wstring GetBaseDirectory() const { return base_dir_; }

private:
    PluginMain() = default;

    bool initialized_ = false;
    bool pass_through_ = true;
    std::wstring base_dir_;
    std::wstring config_path_;
    ModConfig config_;
    ModConfig shooter_config_;
    std::wstring blizzard_path_;       // v65: scit-blizzard.toml, Blizzard's own settings
    bool blizzard_file_ = false;       // ... which are kept there (its installer was run)
    bool shooter_ = false;
    int duo_level_ = -1, duo_balance_ = 0;
    bool duo_paths_ = true;
    bool night_ = false;          // v90: the working copy is Long Night's (SyncBlizzard leaves its creatures)
    WindowMode file_window_mode_ = WindowMode::Vanilla;   // v15: as in the toml (coop_local forces Windowed)
    BuildInfo build_info_;
    std::vector<SignatureResult> signatures_;
};

} // namespace scit::core
