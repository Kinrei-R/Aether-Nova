# KINREI // Aether Nova

A 3D space action RPG built in pure C with custom 3D projection, procedural audio, and Win32 GDI rendering—developed under **Kinrei Interactive**.

---

## Features

### Engine & Audio (Done)
- **Custom 3D Projection & Fixed-Timestep Loop:** Pure C engine with 3D matrix rotation, perspective projection, and a dedicated 60 Hz simulation tick.
- **Adaptive Audio Mixer (`audio.h`):** Sector-specific adaptive music layers with overlapping procedural sound effects via WinMM.
- **Visuals & Scenery (`scenery.h`):** Sector backdrops, alpha-blended glow effects, vignette, and radio story lines.
- **Stability Fixes:** Proper GDI object cleanup, Alt-Tab focus handling (no stuck keys), and paused physics behind menus.

### Core Gameplay
- **4 Campaign Sectors:** Exoskeleton Perimeter, Kessler Asteroid Belt, Ion Storm Nebula (with EMP lightning), and The Sovereign Citadel (boss sector).
- **3 Playable Ships:** Vanguard MK-IV (Balanced Interceptor), Spectre-X Rail (Piercing Railgun), and Bastion-9 Siege (Triple Scatter Dreadnought).
- **Progression & Combat:** Relic beacon decryption, orbital station docking & shop, scrap economy, 6-node skill tree, 3 weapon mods (Ricochet, Cryo-Lattice, Vampiric Siphon), swarm missiles, singularity mines, and Aegis deflectors.

---

## Project Structure

```text
aether-nova/
├── src/
│   └── main.c          # Core game loop & Win32 entry (or aether_p1.c / aether.c)
├── include/
│   ├── audio.h         # Procedural audio mixer & adaptive sector music
│   ├── scenery.h       # Sector backdrops, glow & vignette rendering
│   ├── player.h        # Player state struct (g_players[])
│   └── input.h         # Input handling & action commands
├── README.md
└── ROADMAP.md
```
Build Instructions
MinGW (GCC on Windows)
gcc aether.c -o aether-nova.exe -std=c11 -O2 -mwindows -lgdi32 -luser32 -lwinmm -lmsimg32

(If using the src/ and include/ layout, add -Iinclude and point to src/main.c.)

MSVC (Visual Studio Developer Command Prompt)
cl aether.c /O2 /Fe:aether-nova.exe user32.lib gdi32.lib winmm.lib msimg32.lib
Controls
Action	Key / Input
Move / Thrust	W A S D or Arrow Keys
Aim / Fire	Mouse Aim + Left Click (hold)
Dash / Boost	Space
Aegis Deflector Shield	Q
Swarm Missiles	R
Singularity Mine	C
Overdrive Nova (at 100%)	E
Dock / Shop (near Station)	F / E
Skill Tree	K / Tab
Sector Map	M
Pause / Back to Menu	Esc
Roadmap
Next Up
Feel: Gamepad support, volume & settings menu, difficulty levels, save file system.
Content: Unique boss phases, new enemy types, mission variety, intro & ending scenes.
Renderer: Migrate from Win32 GDI to SDL3 (or raylib) with shaders for real bloom, meshes, resolution scaling, and cross-platform/Android readiness.
Production: Authored music & art, modular codebase split, playtesting, and installer packaging.
Credits

Developed by Muntasir Rifat (Kinrei / Kinrei-R) — Kinrei Interactive.

### Save It in One Step (VS Code PowerShell)
If you want to create the file without manually pasting, copy the block above to your clipboard and run:

```powershell
Get-Clipboard | Set-Content -Path "C:\Users\munta\Desktop\Aether Nova\README.md" -E
