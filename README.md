# Santa Claus in Trouble: Rewrapped

An unofficial, open-source mod for **Santa Claus in Trouble (HD)** on Steam. Not affiliated with Joymania Development.

- **The original game stays the original game.** Pick *Classic* and it plays exactly as it did.
- **New animations and moves** for Santa: 3D movement, dash, ledge grabs, a sack swing. Each one can be switched on its own.
- **Four new sets of chapters**: Towers, Journeys, Homeward (Santa's way home, from sunset to Christmas morning) and Remix, five chapters each, next to the original levels. *Start Game*
  asks which ones you want to play.
- **Rosso Rabbit's levels**, if you own the old game *Rosso Rabbit in Trouble*: run `scit-rosso.exe` once and they are among the levels, with creatures that fight back.
- **First person**: *View* on the Play page shows the platform game through Santa's eyes, with its own rules.
- **New ways to play**: Adventure (hearts, lock-on, creatures that fight back), Creature Hunt, Full Hunt, Time Attack against your own ghost,
  and the experimental Nightmare, for those who dodge and parry well.
- **Online co-op for two** (beta) with a Steam friend.
- All of it is set in the game's own menu: **Mod Options**, in the main menu and the pause menu. Pick a *Play style*
  and everything is set, or answer five questions under *Make it my own*; every detail is under *All settings*.

## Install

You need the game on Steam, in its version of July 2023 (the current one).

1. Download `SCIT-HD-Enhanced-Setup.exe` from the [releases page](https://github.com/lucasvhol/santa-claus-in-trouble-mod/releases).
2. Close the game and run it. It finds the game by itself.
3. Choose how the game should play at first, then **Install**.

The extra chapters take about 950 MB. They are made on your PC from the game's own files: during the installation
(a few minutes) or in the background while you play. Start the game from Steam as usual; the title screen shows the
mod's version in the bottom right corner.

**Windows may warn you.** The installer isn't signed, so Windows doesn't know its publisher. Only run it if you downloaded
it from the page above; `SHA256SUMS.txt` there lets you check the file. On a PC with *Smart App Control* switched on,
Windows blocks the mod and it can't be used.

**To update**, run the new installer: your settings, records and ghosts stay. **To uninstall**, run it again and choose
*Uninstall*. The game's own files and your saved game are never changed.

## Good to know

- **Play style**, on the first page of *Mod Options*: *Original* is the original game, *Original + new look* adds only the new animations,
  *Original + 3D* adds 3D movement, *Recommended* adds new moves and helpers. *Adventure*, *Time Attack* and *Nightmare* bring their own goal.
  Your own mix is kept as *My settings*. (The installer calls the first two *Classic* and *Classic + looks*.)
- **Mouse and keyboard**: *Mod Options > All settings > Santa > Moves > Movement > A/D sidestep* lets A and D step sideways; the mouse or the left
  and right arrow keys turn Santa.
- **Co-op is a beta.** It is well tested on one PC and in simulations, but hardly between two. Both players need the mod in
  the same version. Invite a friend under *Mod Options > Co-op*, or let them pick *Join Game* on you in Steam.

  | Together | Paused while you play together |
  |---|---|
  | Presents, checkpoints, defeated creatures and lives are shared | Every other game mode: you play the Original Game |
  | Each player's own moves, animations, camera, suit and music | Creatures that chase, rush or throw, and their extra speed and toughness |
  | The original levels, and the extra chapters ready on both PCs | Ranks, bests and ghosts (the Team style has a rank of its own) |
  | Team style: bubbles, twin presents, a shared exit | Levels of the Random chapter |

- **Leaderboards**: *Original* and *Original + new look* send scores as the game does. Once you play with anything that changes
  the gameplay, or in the mod's own chapters, no scores are sent until you start the game again.
- **Music**: *Mod Options > All settings > Sound* plays the game's music, the mod's own Christmas carols, one for every level (*Carols*) or shuffled (*Christmas
  MIDI*), or your own files: *Add my music* in the installer copies them to `scit-music` in the game's folder. Own files in
  `scit-music\midi` replace the carols.
- **The soundtrack of the 2002 game isn't included.** It belongs to its makers, who still sell the game. If you have it, *Add my
  music* brings it in as *Classic*: *Main* first, then the others, and a file with "menu" in its name in the menus.
- **Other mods that use `d3d9.dll`** (ReShade, DXVK) can't be active at the same time. The installer offers to set them aside.

## Something doesn't work?

[Open an issue](https://github.com/lucasvhol/santa-claus-in-trouble-mod/issues) and say what you did and what happened. Please add
`scit-enhanced.log` from the game's folder. It contains folder names, which may include your Windows user name, and Steam
IDs of co-op partners: look through it first.

## Building from Source (Windows x86)

```powershell
# From an x64_x86 Visual Studio Developer Command Prompt:
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build/win32-relwithdebinfo
cmake --build build/win32-relwithdebinfo
ctest --test-dir build/win32-relwithdebinfo --output-on-failure
cargo test --workspace --offline
pip install pefile
python -m unittest discover -s tests -v
```

The carols in `assets/carols` are old tunes in arrangements written for this mod (`tools/make_carols.py`), under the same licence.

The build also makes the installer, `build/win32-relwithdebinfo/SCIT-HD-Enhanced-Setup.exe`. The version is set once, at the
top of `CMakeLists.txt`. Pushing the tag `v<version>` builds it on GitHub and prepares a draft release.

## Documentation

- [Changelog](docs/CHANGELOG.md)
- [Engine notes](docs/ENGINE_NOTES.md) (addresses used by the native menu, gameplay and audio features)

The research reports and binary dumps used during development are kept out of this repository: they are
derived from the game's files.
