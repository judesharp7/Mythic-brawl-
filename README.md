# Mythic Brawl — Android C++20 Fighting Game

**Mythic Brawl: Gods of the Anvil and Thunder** is a 2.5D deterministic fighting game built in C++20 for Android (NativeActivity + OpenGL ES 3.0), featuring original fighting-game interpretations of Igbo and Yoruba figures: **Amadioha, Ikenga, Ala, Shango, Ogun, Oya, Eshu, Babalu-Aye, Aja, and Olokun**. The upgraded native release is **v1.1.0**.

## Architecture
- `src/core/` — Fixed 60 Hz deterministic simulation (`int32_t` milli-units), input ring buffer, numpad motion parser (`236`, `214`, `623`, `421`, `22`), FSM, hitbox/hurtbox resolution, Covenant Clash, combo scaling, 3-bar Ase/Chi meter, 128-frame rollback snapshot/resimulation.
- `src/game/` — Ten-fighter move data, individual mechanics, ten stages, and cultural codex entries. Arena scenery is drawn from original geometric motifs and stage palettes; no external game assets are required.
- `src/net/` — Redundant input packet serialization with strict validation and a simulated fault-injection harness (no live UDP transport is shipped).
- `src/render/` — Read-only `RenderSnapshot` extractor + batched OpenGL ES 3.0 renderer (`GLESv3` + `EGL`) with numeric HUD timer and stage VFX.
- `src/platform_android/` — Multi-touch virtual stick/buttons + gamepad input mapper and `NativeActivity` loop.
- `android/` — Gradle 8.7 + AGP 8.5.2 + NDK CMake project targeting `arm64-v8a` and `armeabi-v7a` (`minSdk 24`, `compileSdk/targetSdk 34`).
- `tests/` — Unit, 1200-frame determinism, rollback network simulation, and regression tests for the v1.1.0 fixes.

The original arenas include a carved village square, sacred grove, royal courtyard, iron forge, four-way crossroads, sunken temple, and basalt highland. Eshu and Olokun have persistent ranged specials; a 100-point meter breaker is available by pressing guard + special during hitstun. On Android keyboards, **Z/X/C** are light/medium/heavy, **V** is special, **F** is throw, and **G** is guard; controller **L1** also guards. The on-screen **B** button guards mid and overhead attacks, while directional back/down-back guard continues to cover lows.

The original itch.io project cover is maintained at `assets/itch-cover.png`.

## Upgraded Native Release (v1.1.0)

See [`docs/UPGRADE_NOTES.md`](docs/UPGRADE_NOTES.md) for the full audit, fixes, and verification record.

Highlights:
- All five advertised motions (`236`, `214`, `623`, `421`, `22`) now map to real specials.
- `66` / `44` double-taps enter the previously unreachable dash and backdash states.
- Fresh combos no longer inherit stale combo damage; double KO at 1-1 is a draw instead of a replay.
- Malformed rollback packets are rejected before they can corrupt simulation state.
- Focus loss clears touch and gamepad state, preventing stuck inputs after resume.
- Renderer batches every quad into one draw call, adds a numeric timer, round pips, meter bars, stage detail, and an `H` hitbox overlay toggle.
- APK now ships both 64-bit and 32-bit ARM libraries, uses an app icon/label, and requires only OpenGL ES 3.0.

## Unity Front End

The Unity project in `unity/` provides a stylized 2.5D presentation over the same deterministic C++ combat simulation. It includes a ten-fighter roster with move/power details, ten selectable arenas, an AI sparring opponent, touch controls, match HUD, and an original Android app icon. Unity renders at 30 FPS while the native simulation advances at 60 Hz. The Unity scene uses no runtime physics.

### Build the Native Plugin
```bash
source scripts/setup-android-env.sh
bash scripts/build-unity-android-plugin.sh
```

For Unity Editor play mode on Linux, also build the host plugin:
```bash
bash scripts/build-unity-editor-plugin.sh
```

Open `unity/` with Unity 2022.3 LTS and install its Android Build Support module. After the project finishes importing, choose **Mythic Brawl → Generate Playable Scene** from the editor menu. This creates the startup scene, registers it for builds, sets landscape orientation and ARM64 Android settings, and applies the app icon. Choose **Mythic Brawl → Play Game** to open the scene and enter Play mode, or select the scene and press Play manually.

In the Unity version, keyboard controls are arrows to move, **Z/X/C** for light/medium/heavy attacks, **V** for special, **F** for throw, and **G** for block. Android builds use on-screen directional and action buttons. The sparring opponent is controlled by the shared native AI.

## Ship the Linux Build to itch.io

The repository ships a repeatable Linux build/package pipeline. It builds the Unity
player headlessly and zips the result for itch.io:

```bash
bash scripts/build-unity-linux.sh   # -> dist/MythicBrawl-linux-x86_64.zip
```

Configure the itch.io target and push with butler:

```bash
export ITCH_TARGET="yourname/mythic-brawl"
butler login                        # one-time browser authentication
bash scripts/deploy-itch.sh         # butler push dist/...zip  $ITCH_TARGET:linux
```

`UNITY_EDITOR` and `UNITY_COMPAT_LIB` can be overridden if Unity is installed
elsewhere. On recent Linux distributions Unity 2022.3 needs the bundled
`libxml2.so.2` compatibility library (handled automatically by the script).

## Quick Build & Test

### 1. Host C++20 Unit & Determinism Tests
```bash
source scripts/setup-android-env.sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host -j
ctest --test-dir build-host --output-on-failure
```

### 2. Android Debug APK
```bash
source scripts/setup-android-env.sh
cd android
./gradlew :app:assembleDebug
```
Output APK: `android/app/build/outputs/apk/debug/app-debug.apk`.

### 3. Signed Android Release APK
Create a release key outside the repository. `keytool` will prompt for the passwords; do not put them in a command, source file, or chat:
```bash
mkdir -p "$HOME/.local/share/mythic-brawl"
keytool -genkeypair -v \
  -keystore "$HOME/.local/share/mythic-brawl/release-key.jks" \
  -alias mythicbrawl -keyalg RSA -keysize 3072 -validity 10000
```

Add these properties to `~/.gradle/gradle.properties` (use the actual absolute keystore path and your locally chosen passwords). Keep this file private (`chmod 600`) and never commit it:
```properties
mythicReleaseStoreFile=/absolute/path/to/release-key.jks
mythicReleaseStorePassword=your-local-store-password
mythicReleaseKeyAlias=mythicbrawl
mythicReleaseKeyPassword=your-local-key-password
```

Back up the keystore and passwords securely; future app updates must use the same signing key. Then build:
```bash
source scripts/setup-android-env.sh
cd android
./gradlew :app:assembleRelease
```
The signed APK is written to `android/app/build/outputs/apk/release/app-release.apk`. Release builds fail early if signing properties are missing.

### 4. One-Command Build & Install
```bash
bash scripts/build-apk.sh release       # or: debug
adb install -r dist/MythicBrawl-v1.1.0-release.apk
```

The APK requests no permissions, runs on Android 7.0+ (`minSdk 24`), supports
`arm64-v8a` and `armeabi-v7a`, and launches in landscape with the game icon
shown in the launcher. Use `adb uninstall com.mythicbrawl.game` before installing
a build signed with a different key.

### 5. Controls Quick Reference
- **Move:** D-pad/arrow keys, gamepad left stick, or the on-screen stick.
- **Attacks:** `Z` Light, `X` Medium, `C` Heavy, `V` Special, `F` Throw.
- **Guard:** `G`, gamepad `L1`, back/down-back, or the on-screen `B` button.
- **Mobility:** tap forward/back twice (`66`/`44`) to dash/backdash.
- **Specials:** `236`/`214`/`623`/`421`/`22` plus Special, or held back/down plus Special.
- **Training overlay:** press `H` on a keyboard to toggle hitbox/hurtbox guides.
