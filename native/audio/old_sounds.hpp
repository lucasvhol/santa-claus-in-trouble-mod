#pragma once
// The Definitive edition: the sound effects of the old games. The importer writes them as scit-sounds\<rosso|classic>\<name of the HD
// game's sound>.wav beside bin_win32 (extras.cpp has the list); each one is opened right after the HD game opened its own of that name,
// and played in its place while its game's sounds are wanted.
namespace scit::audio::old_sounds {
enum Pack { kHd, kRosso, kClassic, kPacks };
using CreateFn = int(__stdcall*)(void* system, const char* name, unsigned mode, void* exinfo, void** sound);
void OnCreate(void* system, const char* name, unsigned mode, void* sound, CreateFn create);
void* For(void* sound);     // what to play for one of the game's own sounds
int PackNow();              // by the setting, and by the level for "each game's own"
bool Here(int pack);        // imported
}
