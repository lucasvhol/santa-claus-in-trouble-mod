#pragma once
// Soundtrack choice: the game's own OST, the classic 2002 tracks, both, Christmas MIDIs, a custom folder, or one of the mod's own three, with a piece for every level.
//
// The game plays its music through one FMOD channel group named "playlist" (0x514A90): it stops the group,
// then plays every stream loaded from audio/music/*.mp3 into it (paused, delayed back to back, then unpaused).
// It ships one file, so the playlist is one looping track. The mod hooks the exe's FMOD imports:
//   System::playSound  - a play into the playlist group gets the chosen track's Sound instead (same group,
//                        so the game's pause / stop / music volume and the mod's music slider still apply);
//   ChannelControl::stop - the game stopping the playlist group (level change, quit) is remembered;
//   Studio::System::update - once per game frame, on the game's thread: advances to the next track when one
//                        ends, and switches live when the music option or front end / level changes.
// v35: the game starts its music once and lets it run; so does the mod. A track that has to make room (menu / level, another
// soundtrack) goes on later where it stopped (playlist.hpp).
// Tracks are read from <game>\scit-music\{classic,midi,custom}\ (the player's own files) and carols\ (the mod's MIDI files,
// used when midi\ is empty).
// FMOD opens them itself: FMOD_CREATESOUNDEXINFO.ignoresetfilesystem bypasses the game's pak file system.
#include "audio/carol_places.hpp"
#include "audio/playlist.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace scit::audio::music {

enum Source : int {
    kGame = 0,           // Original OST (the Steam game's shipped soundtrack)
    kClassic = 1,        // Classic 2002 OST
    kClassicAndGame = 2, // Classic + Original OST
    kMidi = 3,           // Christmas MIDI (scit-music\midi, falls back to carols\)
    kEverything = 4,     // All of the above
    kCustom = 5,         // Custom folder (mp3 / ogg / wav / flac / mid)
    kCarols = 6,         // Starlight (this and the next two: tools/make_music.py)
    kWinter = 7,         // Nocturne
    kFireside = 8,       // Fireside
    kSourceCount,
    // The Definitive edition. There kGame is each game's own music: the HD game's, the tune of 2002 in its levels, Rosso's in his.
    kRosso = kSourceCount,  // Rosso's music (scit-music\rosso)
    kHdGame                 // the HD game's everywhere
};

inline bool IsCuratedCarol(int source) { return source == kCarols || source == kWinter || source == kFireside; }

// DllMain and plugin init (like AudioMixer): patches the exe's import slots once fmod is bound.
void InstallEarly();
void InstallLate();

// v17.1: the next sound effect played between these two calls is pitched (1 = normal); Disarm says whether one was.
void ArmPitch(float pitch);
bool DisarmPitch();

// For the menu: "Classic (3 tracks)" etc. and preview/status helpers.
int TrackCount(int source);
std::wstring MusicFolder();
void Browse(int direction);
void EndPreview();
bool IsPreviewing();
void RestartTrack();
std::wstring TrackTitle();
std::wstring TrackContext();
bool PreviewIndex(int& at, int& total);

// A stand-in for FMOD and the game, so the whole path can be tested (tests/native_tests).
struct TestHooks {
    uintptr_t create, play, stop, isPlaying, setMode, release, setPaused, getVolume, setVolume, getPosition, setPosition, getLength, openState;
    double (*now)();
    bool (*level)();
    std::vector<Track> classic, midi;
    bool threads = false;   // music_probe: close on another thread, as in the game
    CarolPlace (*place)() = nullptr;   // where the game is, for the mod's own soundtracks
    uintptr_t makeDsp = 0, setDsp = 0, addDsp = 0, removeDsp = 0, releaseDsp = 0;   // the hall
};
void UseForTests(const TestHooks& t);
int TestCreate(void* system, const char* name, void** sound);
int TestPlay(void* system, void* sound, void* group, void** channel);   // paused, as the game does
int TestStop(void* control);
void TestTick();

} // namespace scit::audio::music
