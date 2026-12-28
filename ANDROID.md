# Building the Android app
**Status:** the project is prepared (`android/`), the game has touch controls and a low-end mode, but I could not run an Android build here, so the first build may need small fixes. Send me any error.

## One-time setup
1. Install **Android Studio**. In Tools > SDK Manager > SDK Tools, install **NDK (Side by side) 28.2.13676358** and **CMake**.
2. Download the SDL3 **source** (`SDL3-3.4.22.zip`, or Source code (zip), from the SDL releases page) and unzip it.
3. Copy the *contents* of that SDL folder (the part containing `CMakeLists.txt`, `src`, `include`) into `android/app/jni/SDL`.

## Build and install
1. Open the `android/` folder in Android Studio and wait for Gradle sync.
2. On the phone: enable Developer options and USB debugging, connect it, and press Run.
3. Or from a terminal in `android/`: `gradlew assembleDebug`, then install `app/build/outputs/apk/debug/app-debug.apk`.

## On the phone
- Left side drag: move. Right side drag: aim and fire. Round buttons: dash, shield, missiles, mine, nova. F, M, B, II (top): skills, map, shop (glows near a station), pause.
- Android Back button = pause menu.
- Low-end mode is on by default on Android (fewer effects). Turn it off in Settings if your phone is fast.
- Builds for 32-bit (armeabi-v7a) and 64-bit (arm64-v8a) phones.
