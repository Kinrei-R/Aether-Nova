# Architecture

## Big picture
The game is one C program built from two source files. Everything else is a header pulled into `game.c`, so it is a single translation unit.

```
SDL events (app.h)
   -> PlayerInput (input.h)        keyboard/mouse -> a command object
   -> step_physics, 60 Hz (game.c)  simulation: world, enemies, combat
   -> events_drain (player.h)       sim requests sounds through a queue
   -> render_frame (game.c)         draws with GDI-style calls
   -> gdi_sdl3.c                    those calls become SDL3 drawing
   -> SDL_RenderPresent
```

## Files
| File | Role |
|---|---|
| src/game.c | Game data (sectors, ships), simulation, rendering |
| src/gdi_sdl3.c + include/gdi_compat.h | Implements the Windows drawing calls on SDL3, so game code did not need rewriting |
| include/app.h | `main()`, event handling, Esc/menu/resume logic, on-screen key prompts, main loop |
| include/player.h | `Player` struct, `PlayerInput`, button flags, sound event queue |
| include/input.h | Turns raw keys and mouse into `PlayerInput`; applies ability buttons; state `Snapshot` |
| include/touch.h | Touch joystick and buttons, fed into PlayerInput |
| include/ui.h | Menus: main, ship select, settings, how-to, pause; settings file |
| include/audio.h | Procedural music per sector and a sound-effect mixer on an SDL audio stream |
| include/scenery.h | Sector backdrops, vignette, radio story lines |

## Key ideas
- **Fixed timestep:** the simulation advances in 1/60 s ticks, whatever the frame rate. `g_tick` counts ticks.
- **Input abstraction:** the simulation only reads `g_in` (a `PlayerInput`), never the keyboard, so network input could use the same structure later.
- **Player list:** per-player data lives in `g_players[]`; code reaches the current one through macros like `g_hp`.
- **Separate randomness:** visual effects use `fx_rand`, so they never change gameplay randomness.
- **Audio thread safety:** the audio callback and `play_sfx` share a mutex.

## Known debt before multiplayer
1. Split `game.c` into a simulation module and a render module, so the simulation can run without SDL or drawing types.
2. Update every player each tick; today the world update follows only the current player.
3. Define a portable, versioned snapshot format (`Snapshot` is a raw memory copy now).
