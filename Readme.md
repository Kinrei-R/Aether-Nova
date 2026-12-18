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
# KINREI // Aether Nova — Controls Guide

## Flight & Combat

| Action | Key / Input |
| :--- | :--- |
| Move / Thrust | `W` `A` `S` `D` or Arrow Keys |
| Aim | Mouse Cursor |
| Primary Fire | Left Click (Hold) |
| Dash / Boost | `Space` |
| Aegis Deflector Shield | `Q` |
| Swarm Missiles | `R` |
| Singularity Mine | `C` |
| Overdrive Nova (at 100%) | `E` |

## Navigation, Upgrades & Menus

| Action | Key / Input |
| :--- | :--- |
| Dock / Open Shop (near Orbital Station) | `F` / `E` |
| Skill Tree | `K` / `Tab` |
| Sector Map | `M` |
| Pause / Close Overlay / Back to Menu | `Esc` |

---

*Developed by **Kinrei Interactive**.*

### Save It in One Step (VS Code PowerShell)
If you want to create the file without manually pasting, copy the block above to your clipboard and run:

```powershell
Get-Clipboard | Set-Content -Path "C:\Users\munta\Desktop\Aether Nova\README.md" -E
