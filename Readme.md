# START HERE
**`src/game.c` is already included in this version, so skip step 2.**

**Where is the main file?** `src/game.c`. It does not exist yet: step 2 creates it from your own `aether_p1.c` (the file you compiled in Phase 1). The program starts in `main()` inside `include/app.h`, which `game.c` includes at its very end.

1. Unzip SDL3 (MinGW package) to `C:\SDL3`, so `C:\SDL3\x86_64-w64-mingw32` exists. Otherwise edit the path at the top of `build.bat`.
2. Copy `aether_p1.c` into this folder, then run: `python tools/migrate.py aether_p1.c`
3. Double-click `build.bat`.
4. The game starts. Next time, just double-click `build.bat` again, or `aether.exe` if nothing changed.

---

# Aether Odyssey 3D

A fast top-down space shooter written in C with SDL3, with procedural music, four sectors and a final boss.
Runs on Windows now; Android is prepared, but touch controls come in Phase 5.

## Quick start (Windows)
You need MinGW GCC, the SDL3 MinGW development package, and Python 3 (only once, for step 2).

1. **Get SDL3:** download `SDL3-devel-<version>-mingw.zip` from the SDL GitHub releases and unzip it. Note the `x86_64-w64-mingw32` folder inside; below it is called `S`.
2. **Generate the game source (one time only).** The game logic lives in `src/game.c`, which is produced from your previous Windows version:

       python tools/migrate.py path/to/aether_p1.c

   If `src/game.c` already exists in your repository, skip this step.
3. **Build:**

       gcc src/game.c src/gdi_sdl3.c -Iinclude -IS/include -LS/lib -o aether.exe -O2 -mwindows -lSDL3

4. **Run:** copy `S/bin/SDL3.dll` next to `aether.exe`, then start `aether.exe`.

If the build prints errors, copy them and ask for help. If the window opens but there is no sound, check your default audio device.

## How to play
Pick a ship, fly around a sector, decrypt **3 green beacons**, then fly into the **warp gate** at the sector centre. Clear all four sectors and destroy the Citadel Overlord to win.

| Action | Input |
|---|---|
| Thrust | W A S D / arrow keys |
| Aim and fire | Mouse (hold left button to fire) |
| Dash | Space |
| Shield | Q |
| Homing missiles | R |
| Gravity mine | C or middle click |
| Nova (needs a full overdrive bar) | E or right click |
| Skill tree | F (1-6 to upgrade) |
| Star map and waypoint | M, then click |
| Shop | B while near a blue station (1-3 to buy) |
| Pause | P |
| Hide intro banner | Tab |
| Pause menu | Esc (Resume, Restart, Settings, Main menu) |
| Restart after death or victory | R |

Menus: mouse, or Up/Down + Enter, Left/Right to adjust sliders. New Game opens ship select. Defeat enemies for XP and scrap, take mods from beacons, and spend scrap at stations.

## Android
See `ANDROID.md`. The project is in `android/`.

## Project layout
```
aether/
  src/        game.c (game + simulation + rendering), gdi_sdl3.c (drawing layer)
  include/    app.h (entry point, events), player.h, input.h, audio.h, scenery.h, gdi_compat.h
  assets/     icon files
  android/    Android Studio project
  tools/      one-time migration scripts (delete after migrating)
  CMakeLists.txt
  README.md  ARCHITECTURE.md  BUILD.md  ROADMAP.md
```
Read `ARCHITECTURE.md` to see how the pieces fit together.

## Roadmap
See `ROADMAP.md`. Next up is Phase 2 (state machine, saves, lifecycle).

## Publishing to GitHub
After migrating and confirming it runs, delete `tools/`, make sure `src/game.c` exists, then:

    git init && git add . && git commit -m "Aether Odyssey SDL3"

The included `.gitignore` keeps `.exe` and `.dll` files out of the repository.
