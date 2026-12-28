# Aether Nova

A lightweight, cross-platform space shooter written in **C11** and **SDL3**, running natively on both **PC (Windows)** and **Android**. Built with a custom Win32 GDI-to-SDL3 compatibility layer (`gdi_sdl3.c`) so the exact same core game engine compiles for desktop and mobile.

## Screenshots

| PC | Android |
| :---: | :---: |
| ![PC Gameplay](docs/screenshots/pc-gameplay.png) | ![Android Gameplay](docs/screenshots/android-gameplay.png) |

## Features
- **Cross-Platform Core:** Shared C11 engine (`src/game.c`, `include/`) for Windows and Android.
- **Custom GDI-to-SDL3 Layer:** Lightweight vector/primitive rendering via `src/gdi_sdl3.c` and `include/gdi_compat.h`.
- **Mobile Ready:** True fullscreen landscape mode (`SDL_WINDOW_FULLSCREEN` + `SDL_HINT_ORIENTATIONS`) with on-screen touch controls for abilities (Dash, Shield, Missiles, Mine, Nova).
- **Zero Heavy Dependencies:** Only requires C11 and SDL3.

## Downloads
Grab the latest prebuilt **PC** and **Android (`.apk`)** builds from the [Releases](../../releases) page.

> **Android Install Note:** Download `aether-nova-android.apk`, allow *Install unknown apps* if prompted, and install.

## Building from Source

### Android (Android Studio + NDK)
1. Open `android/` in **Android Studio**.
2. Make sure NDK (`28.x`) is installed via **SDK Manager → SDK Tools**.
3. Ensure `android/app/jni/src/Android.mk` points to `../../../../src/game.c` and `../../../../src/gdi_sdl3.c`.
4. Ensure `android/app/jni/Application.mk` includes:
   ```makefile
   APP_SHORT_COMMANDS := true
   APP_ABI := armeabi-v7a arm64-v8a
   ```
   *(`APP_SHORT_COMMANDS := true` prevents the Windows 32,767-char linker command-line limit when linking `libSDL3.so` in Gradle.)*
5. Build via **Build → Generate Bundle(s) / APK(s) → Generate APK(s)** or run directly on a connected device.

### PC (Windows)
Compile `src/game.c` and `src/gdi_sdl3.c` against **SDL3** with include path `include/` using your C11 compiler (MinGW/GCC or MSVC).

## Tech Stack
- **Language:** C11
- **Graphics / Platform:** SDL3, OpenGL ES 2.0 (Android)
- **Mobile Toolchain:** Android NDK (`ndk-build`), Gradle

## Author
Built by **Muntasir Rifat** ([Kinrei-R](https://github.com/Kinrei-R)).
