#pragma once
// Checkpoint travel: the level start and every checkpoint Santa has touched glow (the checkpoint's own steady
// effect); standing at one, Y / E opens a travel list (the game pauses) of those points, each with the number
// of presents still hidden nearest to it. Travelling moves Santa like the game's respawn does; the game's own
// respawn point is left alone, so nothing is skipped: only points already reached can be chosen.
//
// v127: in Blizzard as well, with a setting and a key of its own there (E is the parry): blizzard_travel, bkeys::kTravel.
//
// Pause: Game::Update (0x4228F0, through the vtable slot at 0x28E6F8) is skipped while the list is open.
#include <windows.h>
#include <Xinput.h>

#include <cstdint>
#include <string>
#include <vector>

namespace scit::gameplay::travel {

void Install();             // Game::Update hook (known build)
void Update();              // game thread, once per update (control-scheme hook)
void OnFrame();             // Present: runs the open list (the game update is paused then)

// Input the game must not see (the travel key while the prompt shows, menu keys while open / until released).
WORD HiddenPadButtons();
bool KeyHidden(uint8_t dik);
// v36: the keyboard / pad as the game reads them, and whether pausing must wait (list open or its key still down).
void FeedKeys(const uint8_t* raw);
void FeedPad(WORD raw_buttons);
bool BlocksPause();

struct Row { std::string name; int presents = 0; bool here = false; };
struct View {
    bool prompt = false;        // at a travel point: "Y / E  Travel"
    bool open = false;
    std::vector<Row> rows;
    int sel = 0;
    int ahead = 0;              // presents nearest to checkpoints not reached yet
    int left = 0;               // presents left in the level
    float fade = 0.f;           // black screen fade 0..1
    float open_anim = 0.f;      // 0..1 since the list opened
};
const View& Get();
bool ListOpen();                // v122: the game waits for the list
std::string KeyName();          // v127: the key at a checkpoint, as it is called; "" when it has none

} // namespace scit::gameplay::travel
