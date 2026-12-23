# Santa Claus in Trouble: Rewrapped

*The Santa Claus and Rosso Rabbit Collection* (before 0.2: Santa & Rosso Definitive)

- **The original game stays the original game.** Pick *Classic* and it plays exactly as it did.
- **New animations and moves** for Santa: 3D movement, dash, ledge grabs, a sack swing. Each one can be switched on its own.
- **An Advent calendar of new levels**: 24 doors with a new idea behind each one, from toadstools that throw you up to an airship ride and a sleigh
  run. All of them can be finished, with every present, with the original run and double jump; the new moves open short cuts. There are also
  20 levels of *The Long Way Home*: every present is delivered, and Santa walks home from sunset to Christmas morning, past a clock tower, a
  lighthouse, a snowed-in train and a fair where nobody can stop the carousels. *Start Game* asks which levels you want to play.
- **Rosso Rabbit's levels**, if you own the old game *Rosso Rabbit in Trouble*: run `scit-rosso.exe` once and they are among the levels, with creatures that fight back.
- **First person**: *View* on the Play page shows the platform game through Santa's eyes, with its own rules.
- **New ways to play**: Adventure (hearts, lock-on, creatures that fight back), Creature Hunt, Full Hunt, Time Attack against your own ghost,
  and the experimental Nightmare, for those who dodge and parry well.
- **Online co-op for two** (beta) with a Steam friend.
- All of it is set in the game's own menu: **Mod Options**, in the main menu and the pause menu. Pick a *Play style*
  and everything is set, or answer five questions under *Make it my own*; every detail is under *All settings*.

## Install

You need **Santa Claus in Trouble (HD)** from Steam (version of July 2023). For Rosso's levels, the old heroes and the old music you also
need your own copies of *Rosso Rabbit in Trouble* and *Santa Claus in Trouble* (2002), installed in any folder.

1. Get `Santa-Rosso-Definitive-Setup.exe` from [Releases](https://github.com/lucasvhol/santa-claus-and-rosso-in-trouble/releases) and run it.
2. Choose where it goes: **a separate copy of the game** (about 700 MB; the Steam game stays as it is, also with another mod in it), or the
   game's own folder.
3. Choose the folder with the old games. Setup looks through the folders inside it, and converts what it finds. This takes about a minute
   and 175 MB. Without the old games you have the HD game's levels and the ten of 2002.
4. A copy starts from its shortcut on the desktop, with Steam running.

The extra chapters take about 900 MB. They are made on your PC from the game's own files: during the installation
(a few minutes) or in the background while you play. Start the game from Steam as usual; the title screen shows the
mod's version in the bottom right corner.

Windows may warn about an unknown publisher, because the installer isn't signed. With Smart App Control on, Windows blocks the mod.

## Co-op (beta)

Two Steam friends play any level of the three games together, each as the hero they like: **Co-op** in the main menu, then
*Invite a friend*. Your friend accepts in Steam, both of you see the lobby, and *Choose a level* takes both games there.
Presents, vegetables, checkpoints, defeated creatures and lives are shared. *Co-op style* has a Team variant with a bubble in place of a
lost life, a bounce off your partner's head and presents for two. Both players need this mod in the same version, and Rosso's levels
imported to play those. It doesn't connect to SCIT HD Enhanced. Best times and leaderboard scores aren't kept while you play together.

## Good to know

- The game opens borderless. Windowed and Fullscreen are in Settings, Display.
- Scores are kept off the leaderboards at any running speed but Classic, and with any of the Moves on.
- Rosso's chapters follow one another like in his own game, with your lives and points.
- The saved game and the settings are the mod's own (`savegame0000.bin.rosso`, `santa-rosso.toml`).

Built on [SCIT HD Enhanced](https://github.com/lucasvhol/santa-claus-in-trouble-mod); its engine notes are in `docs/`.
Developers: `tools/gamerun.ps1` runs checks in the game (their format is in `native/menu/definitive_check.inc`).

- **Leaderboards**: *Original* and *Original + new look* send scores as the game does. Once you play with anything that changes
  the gameplay, or in the mod's own chapters, no scores are sent until you start the game again.
- **Music**: *Mod Options > All settings > Sound* plays the game's music, one of the mod's own soundtracks, or your own files.
  *Starlight* (wonder and hope), *Nocturne* (longing and mystery) and *Fireside* (comfort and memories) each have a piece
  composed for every level; *Christmas MIDI* shuffles them. *Add my music* in the installer copies your own files to
  `scit-music` in the game's folder. Files in `scit-music\midi` take the place of the mod's in *Christmas MIDI*.
- **The soundtrack of the 2002 game isn't included.** It belongs to its makers, who still sell the game. If you have it, *Add my
  music* brings it in as *Classic*: *Main* first, then the others, and a file with "menu" in its name in the menus.
- **Other mods that use `d3d9.dll`** (ReShade, DXVK) can't be active at the same time. The installer offers to set them aside.

Visual Studio 2022 Build Tools (x86), CMake, Ninja and Rust (target `i686-pc-windows-msvc`), in an x86 developer prompt:

    cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build/win32-relwithdebinfo
    cmake --build build/win32-relwithdebinfo
    ctest --test-dir build/win32-relwithdebinfo -j 6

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

The music in `assets/carols` was composed for this mod (`tools/scores`, played into files by `tools/make_music.py`) and has the same licence.
Santa's levels each hide an old carol; none of those tunes is under copyright (`tools/carol_tunes.py` says who wrote each).

The game's name, its logo in the mod's title picture and the two screenshots in `native/resources/pictures` belong to the game's makers and are not under
that licence.

The build also makes the installer, `build/win32-relwithdebinfo/SCIT-HD-Enhanced-Setup.exe`. The version is set once, at the
top of `CMakeLists.txt`. Pushing the tag `v<version>` builds it on GitHub and prepares a draft release.

## Documentation

- [Changelog](docs/CHANGELOG.md)
- [Engine notes](docs/ENGINE_NOTES.md) (addresses used by the native menu, gameplay and audio features)

The research reports and binary dumps used during development are kept out of this repository: they are
derived from the game's files.
