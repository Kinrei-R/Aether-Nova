# Android status and steps
**Current status: you cannot play on Android yet.** Two things are missing:
1. An APK build (steps below, not tested by me).
2. Touch flight controls (joystick and buttons). Menus work with taps, but flying needs Phase 5.

## Build steps (SDL3 official route)
1. Install Android Studio, then the SDK and NDK from its SDK Manager.
2. Download the SDL3 **source** (SDL3-3.4.22.zip from the SDL releases). Copy its `android-project` folder somewhere as `aether-android`.
3. Copy the whole SDL folder to `aether-android/app/jni/SDL`.
4. Copy this project's `src/` and `include/` into `aether-android/app/jni/src`, and list `game.c` and `gdi_sdl3.c` in that folder's CMakeLists.txt.
5. Follow SDL's `docs/README-android.md` to set the app name and build, then run Gradle (`./gradlew installDebug`) with a phone in USB debugging mode.
6. Settings are saved in the app's private folder automatically.
