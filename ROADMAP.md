# Aether Odyssey roadmap

## Done in this pass
- Mixer with adaptive music per sector and overlapping SFX
- Sector backdrops, glow, vignette, radio story lines
- Fixes: GDI object deletion, stuck keys on alt-tab, physics running behind menus

## Next
1. Feel: gamepad, volume and settings menu, difficulty levels, save file
2. Content: unique boss phases, new enemy types, mission variety, intro and ending scenes
3. Renderer: move from GDI to raylib or SDL3 with shaders (real bloom, meshes, resolution scaling)
4. Production: authored music and art, split into modules, playtesting, installer

"AAA" normally means large teams and years of work. A polished indie game is the realistic target.

## Build
MinGW: gcc aether.c -o aether.exe -O2 -mwindows -lgdi32 -lwinmm -lmsimg32
MSVC:  cl aether.c /O2 user32.lib gdi32.lib winmm.lib msimg32.lib
