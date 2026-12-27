# Build
## Windows, MinGW GCC
Download `SDL3-devel-<version>-mingw.zip` from the SDL GitHub releases. With `S` as its `x86_64-w64-mingw32` folder:

    gcc src/game.c src/gdi_sdl3.c -Iinclude -IS/include -LS/lib -o aether.exe -O2 -mwindows -lSDL3

Copy `S/bin/SDL3.dll` next to `aether.exe`.

## Android (prepared, not yet tested)
1. Install Android Studio, SDK and NDK. Get the SDL3 source.
2. Copy SDL's `android-project` folder, and put SDL in `app/jni/SDL`.
3. Put this project in `app/jni/src`, using our CMakeLists.txt, and switch the Gradle build to CMake as SDL's `docs/README-android.md` describes.
4. Set landscape orientation in the manifest, then build.

Taps work as mouse clicks. Flying by touch arrives in Phase 5.
