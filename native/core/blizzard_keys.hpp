#pragma once
// v80: Blizzard's own keys. Every action of the first-person mode has one key or mouse button, which the player may
// change (Blizzard > Keys). Kept as Windows virtual-key codes; 0 is "none". No system headers here: the tests use it.
#include <string>

namespace scit::core::bkeys {

enum Action {
    kForward, kBack, kLeft, kRight, kJump, kFire, kAim, kReload,
    kParry, kInspect, kSwap, kNext, kPrev, kFinder,
    kGun1, kGun2, kGun3, kGun4, kGun5, kGun6, kGun7, kGun8,
    kDash, kSlide,   // v83
    kTravel,         // v127: at a checkpoint, the way to the others
    kCount
};

inline constexpr int kDefault[kCount] = {
    'W', 'S', 'A', 'D', 0x20 /*space*/, 0x01 /*left mouse*/, 0x02 /*right mouse*/, 'R',
    'E', 'F', 'Q', 0, 0, 0x09 /*tab*/,
    '1', '2', '3', '4', '5', '6', '7', '8',
    0xA0 /*left shift*/, 0xA2 /*left ctrl*/, 'T',
};
// The names in the settings file ("blizzard_key_<name>") and on the page.
inline constexpr const char* kFile[kCount] = {
    "forward", "back", "left", "right", "jump", "fire", "aim", "reload",
    "parry", "inspect", "swap", "next", "prev", "finder",
    "gun1", "gun2", "gun3", "gun4", "gun5", "gun6", "gun7", "gun8",
    "dash", "slide", "travel",
};
inline constexpr const wchar_t* kLabel[kCount] = {
    L"Forward", L"Back", L"Left", L"Right", L"Jump", L"Fire", L"Scope / stab", L"Reload",
    L"Parry", L"Look it over", L"Last weapon", L"Next weapon", L"Weapon before", L"Present finder",
    L"Candy Knife", L"Cracker Pistol", L"Tinsel SMG", L"Candy Cane Rifle", L"Chimney Shotgun", L"Icicle Rifle", L"Bauble Launcher", L"Star Cannon",
    L"Dodge dash key", L"Slide key", L"Checkpoint travel key",
};

inline void SetDefaults(int* keys) { for (int i = 0; i < kCount; ++i) keys[i] = kDefault[i]; }

// A key the player may give to an action: not Escape (the menu's), not the Windows keys, not the toggles.
inline bool Allowed(int vk) {
    if (vk <= 0 || vk > 0xFE) return false;
    if (vk == 0x1B || vk == 0x5B || vk == 0x5C || vk == 0x5D) return false;   // Esc, Win, Win, Apps
    if (vk == 0x14 || vk == 0x90 || vk == 0x91 || vk == 0x2C || vk == 0x13) return false;   // Caps, Num, Scroll, Print, Pause
    if (vk == 0x10 || vk == 0x11 || vk == 0x12) return false;   // the either-side Shift / Ctrl / Alt: the sided ones are taken
    if (vk >= 0x70 && vk <= 0x87) return false;   // F keys: the mod's and the game's own
    return true;
}
inline int Valid(int vk) { return vk == 0 || Allowed(vk) ? vk : -1; }

// The action that already has this key, or -1.
inline int Clash(const int* keys, int action, int vk) {
    if (vk == 0) return -1;
    for (int i = 0; i < kCount; ++i) if (i != action && keys[i] == vk) return i;
    return -1;
}

// v127: settings from before an action was there: when its key is in use already, the first of these that is free; or none.
inline int FreeFor(const int* keys, int action) {
    for (int vk : { kDefault[action], int('G'), int('V'), int('B'), int('Z') }) if (Clash(keys, action, vk) < 0) return vk;
    return 0;
}

// What a key is called on the page.
inline std::wstring Name(int vk) {
    if (vk == 0) return L"None";
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::wstring(1, wchar_t(vk));
    if (vk >= 0x60 && vk <= 0x69) return L"Num " + std::wstring(1, wchar_t(L'0' + vk - 0x60));
    switch (vk) {
        case 0x01: return L"Left mouse";
        case 0x02: return L"Right mouse";
        case 0x04: return L"Middle mouse";
        case 0x05: return L"Mouse 4";
        case 0x06: return L"Mouse 5";
        case 0x08: return L"Backspace";
        case 0x09: return L"Tab";
        case 0x0D: return L"Enter";
        case 0x20: return L"Space";
        case 0x21: return L"Page up";
        case 0x22: return L"Page down";
        case 0x23: return L"End";
        case 0x24: return L"Home";
        case 0x25: return L"Left arrow";
        case 0x26: return L"Up arrow";
        case 0x27: return L"Right arrow";
        case 0x28: return L"Down arrow";
        case 0x2D: return L"Insert";
        case 0x2E: return L"Delete";
        case 0x6A: return L"Num *";
        case 0x6B: return L"Num +";
        case 0x6D: return L"Num -";
        case 0x6E: return L"Num .";
        case 0x6F: return L"Num /";
        case 0xA0: return L"Left Shift";
        case 0xA1: return L"Right Shift";
        case 0xA2: return L"Left Ctrl";
        case 0xA3: return L"Right Ctrl";
        case 0xA4: return L"Left Alt";
        case 0xA5: return L"Right Alt";
        case 0xBA: return L";";
        case 0xBB: return L"=";
        case 0xBC: return L",";
        case 0xBD: return L"-";
        case 0xBE: return L".";
        case 0xBF: return L"/";
        case 0xC0: return L"`";
        case 0xDB: return L"[";
        case 0xDC: return L"\\";
        case 0xDD: return L"]";
        case 0xDE: return L"'";
        default: break;
    }
    return L"Key " + std::to_wstring(vk);
}

// The key the old "Parry key" choice stood for (0 E, 1 Q, 2 V, 3 middle mouse, 4 mouse 4, 5 mouse 5). Q is the last
// weapon's now: who had it there parries with E.
inline int FromOldParry(int choice) {
    static constexpr int kOld[6] = { 'E', 'E', 'V', 0x04, 0x05, 0x06 };
    return kOld[choice < 0 || choice > 5 ? 0 : choice];
}

// v80: the weapon before. `held` is what he holds (or is changing to), `last` what he held before it.
struct Swap { int held = -1, last = -1; };
inline void Took(Swap& s, int gun) { if (gun != s.held) { s.last = s.held; s.held = gun; } }

}  // namespace scit::core::bkeys
