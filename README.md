# STARBOUND: ORBITAL RESCUE

![Space mission visual preview](preview.png)

*Visual mock-up composed from the included background and sprites; the live game renders its HUD and gameplay dynamically.*

A windowed 2D space game written in C with **SDL 3.4.18** and **SDL3_image**. It uses generated PNG artwork, animated parallax stars, particles, a bitmap HUD, keyboard movement, collision detection, fuel management, collectible energy cores, a pulse shield, and two game modes. Mission Mode preserves the original three-stage campaign. Endless Survival continues until the spacecraft loses all hull, while asteroid speed and object spawn rate gradually increase. Players enter a pilot name before each new run, and completed runs are saved to a persistent leaderboard.

## Modes, names, and leaderboard

When the game opens, use **Left / Right** to choose a mode and press **Enter**, or press **1** for Mission Mode or **2** for Endless Survival. Enter a pilot name and press **Enter** to start. Names may contain letters, numbers, spaces, hyphens, and underscores (up to 31 characters). Backspace edits the name; Esc returns to mode selection.

- **Mission Mode:** the original three-stage game. Collect the required energy cores, reach each portal, avoid asteroids, manage fuel, and complete all sectors.
- **Endless Survival:** survive for as long as possible. Asteroids become faster over time and both obstacle and collectible spawn intervals gradually shorten. Fuel still drains and can be replenished with fuel cells, but reaching zero fuel does not end Endless Survival; the run ends when hull health reaches zero.
- **Leaderboard:** after a run ends, the game saves the pilot name, score, and mode to `leaderboard.csv` in the project folder. Scores are sorted from highest to lowest. The results screen shows ten rows at a time; use **Up / Down** to scroll one row or **Page Up / Page Down** to move by a page. All saved entries remain in the file across game launches. Each completed run adds a new entry, including replayed runs.

Run the game from the project root so the `assets/` directory and `leaderboard.csv` resolve in the expected location. The leaderboard file is created automatically when the first run ends.

## How to play

- **WASD or arrow keys:** steer the spacecraft
- **Left / right Shift:** boost (uses fuel faster)
- **E:** activate a temporary pulse shield (8-second recharge)
- **P:** pause or resume
- **R:** restart a run
- **Enter:** confirm a mode, start after entering a name, or return from a results screen to mode selection
- **1 / 2:** directly choose Mission Mode / Endless Survival on the mode screen
- **Left / Right:** switch the selected mode
- **Backspace:** delete the last character while entering a pilot name
- **Up / Down:** scroll the leaderboard one row at a time on the results screen
- **Page Up / Page Down:** scroll the leaderboard by ten rows
- **Esc:** pause during play, resume while paused, return to mode selection from name entry or results, or exit from mode selection

In Mission Mode, collect blue energy cores to open the wormhole, reach the portal, avoid asteroids, collect green fuel cells, and pick up the occasional service drone for bonus points, fuel, and hull repair. Running out of fuel or hull ends a Mission Mode run. In Endless Survival, focus on dodging the increasingly fast asteroids and collecting items for as long as possible; losing all hull ends the run.

## Build on Windows with MSYS2 (UCRT64)

Open **MSYS2 UCRT64** (not the plain MSYS terminal) and install SDL3, SDL3_image, and the pkg-config helper:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-sdl3-image mingw-w64-ucrt-x86_64-pkgconf
```

Go to this project folder in that terminal, then build and launch:

```bash
cd /d/path/to/SpaceMission
gcc -std=c11 -O2 -Wall -Wextra main.c -o SpaceMission.exe $(pkg-config --cflags --libs sdl3 sdl3-image) -lm
./SpaceMission.exe
```

Replace `/d/path/to/SpaceMission` with the actual folder path. For example, a folder stored at `D:\Projects\SpaceMission` is `/d/Projects/SpaceMission` in the UCRT64 terminal.

Run the program from the project root, because the PNG textures are loaded from the relative `assets/` folder. Launching from an unrelated working directory will make the game unable to find its images.

### Exact SDL 3.4.18 version

The source is migrated to SDL3's current API and targets SDL 3.4.18. The MSYS2 repository can lag behind upstream releases; at the time this project was updated, its UCRT64 `sdl3` package listed version 3.4.16. Check the actual version selected on your system with:

```bash
pkg-config --modversion sdl3
```

For an exact 3.4.18 build, download the official **SDL3-devel-3.4.18-mingw** SDK from the [SDL 3.4.18 release page](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.18), extract it, and set `PKG_CONFIG_PATH` to the SDK's `lib/pkgconfig` directory before running the build. Keep SDL3_image available through the MSYS2 `sdl3-image` package. Ensure the SDL3 3.4.18 `SDL3.dll` is the one found at runtime (placing it beside `SpaceMission.exe` takes precedence over DLLs elsewhere on PATH).

### One-command build

From the UCRT64 terminal, run:

```bash
bash build_ucrt64.sh
```

The script compiles `SpaceMission.exe` and prints a clear error if `pkg-config` cannot find SDL3 or SDL3_image. It also warns if pkg-config selects a version other than exactly 3.4.18.

## Visuals and implementation

- `assets/space_background.png` is the wide nebula background.
- `assets/spacecraft.png`, `asteroid.png`, `energy_star.png`, `fuel_cell.png`, `energy_crystal.png`, `energy_orb.png`, `portal.png`, and `supply_drone.png` are the isolated game sprites.
- The heads-up display, bars, rings, small-font glyphs, stars, thruster exhaust, and particles are drawn in C with SDL3's 2D renderer.
- `Spacecraft`, `Entity`, `Star`, `Particle`, and `Game` structures keep gameplay data organized. Functions separate rendering, asset loading, particle spawning, entity spawning, input, collisions, stage transitions, and cleanup.

## Troubleshooting

- **`SDL3/SDL.h` not found:** install the `mingw-w64-ucrt-x86_64-sdl3` package and build from the UCRT64 terminal.
- **`SDL3_image/SDL_image.h` not found:** install `mingw-w64-ucrt-x86_64-sdl3-image`.
- **`pkg-config` not found:** install `mingw-w64-ucrt-x86_64-pkgconf` in UCRT64.
- **Window opens but art is missing:** run the executable with `SpaceMission/` as the current working directory, so `assets/` resolves correctly.
- **DLL error when starting the EXE:** run it from the UCRT64 shell, whose PATH includes the MSYS2 runtime and SDL3/SDL3_image DLL directories. If using the official SDL 3.4.18 SDK, make sure its `SDL3.dll` is next to the executable.

The game uses SDL3 and SDL3_image; it does not need SDL_ttf, an external font, a web connection, or a separate asset download after extraction.
