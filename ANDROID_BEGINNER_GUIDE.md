# Android guide for complete beginners (Windows)
Goal: turn this project into an app on your Android phone. Expect about 1 hour, mostly waiting for downloads. You need about 10 GB of free disk space, an internet connection, and a USB cable that can carry data (not charge-only).

## Words you will see
- **Android Studio:** the free program that builds Android apps.
- **SDK / NDK / CMake:** tools Android Studio uses to turn C code into an app. You install them from inside Android Studio.
- **Gradle:** the helper that runs the build. It downloads itself.
- **USB debugging:** a phone setting that lets your PC install apps.

## Part 1. Install Android Studio
1. Open https://developer.android.com/studio and click the big **Download Android Studio** button. Accept the terms and download.
2. Run the installer. Keep the defaults and click **Next**, then **Install**, then **Finish**.
3. Start Android Studio. If it asks to import settings, choose **Do not import**.
4. The Setup Wizard opens. Click **Next**, choose **Standard**, **Next**, **Next**, then accept every license (click each one on the left, tick **Accept**) and press **Finish**. It downloads files. Wait until the button says **Finish** and click it.

## Part 2. Install the extra tools (NDK and CMake)
1. On the Welcome screen click **More Actions** (three dots or a gear), then **SDK Manager**. If a project is already open, use **Tools > SDK Manager**.
2. Click the **SDK Tools** tab.
3. Tick **Show Package Details** at the bottom right.
4. Open **NDK (Side by side)** and tick version **28.2.13676358**. Untick other NDK versions if you want to save space.
5. Open **CMake** and tick any version that is 3.22 or newer (the newest is fine).
6. Make sure **Android SDK Build-Tools** and **Android SDK Platform-Tools** are ticked.
7. Click the **SDK Platforms** tab and tick **Android 15.0 ("VanillaIceCream") API 35**.
8. Click **Apply**, then **OK**, and wait for the downloads. Click **Finish**.

## Part 3. Put the game and SDL3 together
1. Unzip `aether_github.zip` somewhere simple, for example `C:\aether`. Avoid very long folder paths and avoid folders synced by OneDrive.
2. Go to https://github.com/libsdl-org/SDL/releases, open the release **3.4.22**, and download **SDL3-3.4.22.zip** (the one that is just a zip, about 16 MB, with no `win32` or `devel` in its name). Unzip it.
3. Open the unzipped folder. You should see files like `CMakeLists.txt`, and folders named `src` and `include`.
4. Select everything **inside** that folder, copy it, and paste it into `C:\aether\android\app\jni\SDL`. Create the `SDL` folder if it doesn't exist.
5. Check: the file `C:\aether\android\app\jni\SDL\CMakeLists.txt` must exist. If it is one folder deeper, move everything up one level.

## Part 4. Open and build the project
1. In Android Studio choose **Open** (Welcome screen) or **File > Open**.
2. Select the folder `C:\aether\android` (the one with `gradlew.bat` inside, **not** the `aether` folder) and click **OK**. If it asks **Trust Project**, click **Trust Project**.
3. Wait. The first sync takes 5 to 15 minutes and downloads a lot. Watch the bar at the bottom right. Do not close it. It is done when the bar disappears.
4. If a yellow banner offers to **update Gradle / Android Gradle Plugin**, click **Don't remind me** or close it. Do not update.
5. If a message says **SDK location not found**, click the link in it, or go to **File > Settings > Languages & Frameworks > Android SDK** and check the path is filled in.

## Part 5. Get your phone ready
1. On the phone open **Settings > About phone**. Tap **OS version** (on some phones **Build number**) **7 times** until it says you are a developer. On Xiaomi / POCO phones the item is **OS version** or **MIUI/HyperOS version**.
2. Go back to **Settings > Additional settings > Developer options** (the location differs by brand; use the search box in Settings and type "developer").
3. Turn **USB debugging** on. On Xiaomi / POCO phones also turn on **Install via USB** and **USB debugging (Security settings)**. You may need to sign in to a Mi account for these.
4. Connect the phone to the PC with the cable. On the phone choose **File transfer** if it asks about USB mode.
5. A box **Allow USB debugging?** appears on the phone. Tick **Always allow from this computer** and tap **Allow**.

## Part 6. Install the game
1. At the top of Android Studio there is a device box. Click it and your phone should appear (the model name). If it says **No devices**, see the problems list below.
2. Click the green **Run** triangle at the top. The first build takes 5 to 20 minutes because it compiles SDL.
3. When it finishes, the game opens on your phone. The app is named **Aether Odyssey** with the ship icon, and stays installed after you unplug.
4. If the phone shows **Install** or **Continue installation** prompts, accept them.

## Part 7. Play
- Left thumb drag: move. Right thumb drag: aim and fire.
- Round buttons: DASH, SHLD (shield), MSL (missiles), MINE, NOVA. Top buttons: F skills, M map, B shop (it glows near a blue station), II pause.
- Back button: pause menu. In Settings, **LOW-END MODE** is on by default; turn it off if your phone is fast.
- Your progress saves automatically at each new sector.

## Making an APK file without a cable
1. In Android Studio choose **Build > Build Bundle(s) / APK(s) > Build APK(s)**.
2. Click **locate** in the popup. The file is `app-debug.apk`.
3. Send it to the phone (cable, cloud drive), tap it, and allow **Install unknown apps** when asked.

## Common problems
| What you see | Fix |
|---|---|
| **No devices** | Try another cable or USB port, set USB mode to **File transfer**, toggle USB debugging off and on, then unplug and replug. |
| Phone says **unauthorized** | Unplug, replug and tap **Allow** on the phone. Or in Developer options tap **Revoke USB debugging authorizations** and try again. |
| **INSTALL_FAILED_USER_RESTRICTED** | Turn on **Install via USB** in Developer options (Xiaomi / POCO). |
| **add_subdirectory given source "SDL" which is not an existing directory** | Part 3 is incomplete. `android\app\jni\SDL\CMakeLists.txt` must exist. |
| **NDK not configured** or NDK version error | Redo Part 2 step 4 and install exactly 28.2.13676358. |
| **CMake not found** | Redo Part 2 step 5. |
| **SDK location not found** | Part 4 step 5. |
| Gradle sync fails with a network error | Check your internet, then **File > Sync Project with Gradle Files**. |
| Red errors in the **Build** panel | Copy the first red lines and send them to me. |
| App opens then closes | In Android Studio open the **Logcat** tab at the bottom, pick your phone, and send me the red lines. |
