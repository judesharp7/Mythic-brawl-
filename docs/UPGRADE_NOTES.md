# Mythic Brawl v1.1.0 — Upgrade & Build Notes

This folder is the upgraded working copy created from `judesharp7/Mythic-brawl-`.
It keeps the original deterministic C++20 simulation and adds bug fixes,
performance work, UX improvements, documentation, and a buildable/installable
signed Android APK.

## 1. What was delivered

| Item | Result |
|---|---|
| Native C++20 Android game | Upgraded in place under `src/` and `android/` |
| Host test suite | 3,809 checks, 0 failures |
| Debug APK | `dist/MythicBrawl-v1.1.0-debug.apk` |
| Signed release APK | `dist/MythicBrawl-v1.1.0-release.apk` |
| APK verification | `apksigner` v2 scheme verified, 1 signer, RSA-3072 |
| Package identity | `com.mythicbrawl.game`, versionCode `2`, versionName `1.1.0` |
| ABIs | `arm64-v8a` and `armeabi-v7a` |
| Android platform | `minSdk 24`, `targetSdk/compileSdk 34` |
| OpenGL ES | 3.0 required (down from 3.2) |
| Permissions | None requested |
| Unity native plugins | Regenerated locally for Linux x86_64 and Android arm64-v8a |

The release APK was signed with a locally generated key stored at
`$HOME/.local/share/mythic-brawl/release-key.jks` and configured through
`$HOME/.gradle/gradle.properties`. Keep that key and those properties safe:
Android updates must be signed with the same key. To use your own key, generate
it, replace the four `mythicRelease*` properties, uninstall the old app, and
rebuild.

## 2. Build and install

Prerequisites used here: JDK 17, Gradle 8.7, Android SDK platform 34, build
tools 34.0.0, NDK 26.1.10909125, and Android CMake 3.22.1. The repository
script activates them.

```bash
cd MythicBrawl-upgraded

# Host regression tests
source scripts/setup-android-env.sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host -j
ctest --test-dir build-host --output-on-failure

# Build APK (release by default; pass debug for a debug build)
bash scripts/build-apk.sh release

# Install on a connected device
adb install -r dist/MythicBrawl-v1.1.0-release.apk
```

If a previous install used a different signing key:

```bash
adb uninstall com.mythicbrawl.game
adb install dist/MythicBrawl-v1.1.0-release.apk
```

Verification commands used locally:

```bash
export JAVA_HOME="$HOME/.local/jdks/jdk-17"
export PATH="$JAVA_HOME/bin:$HOME/Android/Sdk/build-tools/34.0.0:$PATH"

aapt dump badging dist/MythicBrawl-v1.1.0-release.apk
apksigner verify --print-certs --verbose dist/MythicBrawl-v1.1.0-release.apk
```

## 3. Faults fixed

### 3.1 Combat simulation (`src/core/sim.cpp`)

- **Stale combo damage:** `comboDamage` was not reset when a new combo began,
  so damage from an earlier combo could leak into later scaling/display data.
  A fresh clean hit now sets `comboCount = 1` and `comboDamage = 0` before
  accumulating damage.
- **Dead branch after stun recovery:** the code checked `isHitstunState()` on the
  player after it had already been set back to `Idle`, so the comment about
  resetting combo tracking was unreachable. The reset now happens directly when
  blockstun/hitstun ends.
- **Double KO:** a 1-1 double KO previously awarded no point and replayed the
  round forever. The trailing player is now leveled up; when scores are tied,
  both players gain a round. A 2-2 double KO ends as a draw
  (`winnerIndex == -1`) instead of an arbitrary P2 win.

Regression coverage: `tests/test_combat_fsm.cpp` cases 9 and 10.

### 3.2 Input and mobility (`src/core/input.*`, `src/core/sim.cpp`)

- **Unreachable dash/backdash:** `FighterStateId::Dash` and `Backdash` had data
  and exit logic but no entry path. Added facing-aware `66` / `44` double-tap
  detection; forward double-tap enters `Dash` using `dashSpeed`, back double-tap
  enters `Backdash` using `backdashSpeed`.
- **Unmapped motions:** `421` and `22` were parsed and advertised but never used
  by combat. They now map to Special3 and Special2 respectively, alongside
  `623` → Special3 and `214` → Special2. Removed the redundant `qcf || true`
  fallback that made neutral special selection misleading.

Regression coverage: `tests/test_input_parser.cpp` case 5 and
`tests/test_combat_fsm.cpp` cases 7 and 8.

### 3.3 Android lifecycle (`src/platform_android/android_app.cpp`)

- **Stuck inputs after focus loss:** `APP_CMD_LOST_FOCUS` cleared touches but not
  the latched gamepad/keyboard mask. Both focus loss and window teardown now
  clear touch state, `gamepadButtons`, and the `TouchControlMapper` gamepad mask.
- Added an `H` keyboard toggle for hitbox/hurtbox guides during training.

### 3.4 Network packet hardening (`src/net/net_packet.cpp`)

`InputPacket::deserialize()` now rejects:

- `senderPlayer` outside `0..1`
- `ackFrame` or `checksumFrame` beyond `latestFrame`
- trailing bytes (exact length required)
- input frames beyond `latestFrame`
- duplicate/out-of-order input frames
- undefined button bits

Regression coverage: `tests/test_rollback_net.cpp` case 1b.

> Scope note: the repository contains packet serialization and a deterministic
> in-process fault-injection link, but no live UDP socket or matchmaking service.
> The misleading `INTERNET` permission was removed from the APK, and the README
> now describes this honestly.

### 3.5 Rendering and performance (`src/render/gles_renderer.*`)

- Replaced one-draw-call-per-quad with a single dynamic vertex/color buffer and
  one `glDrawArrays` submission per frame. All stage layers, fighters, VFX, HUD,
  and touch overlays are batched.
- Added a seven-segment numeric round timer so the native HUD no longer shows an
  empty timer box.
- Added round-win pips, full three-bar meter rendering, impact sparks, clash
  flash, ground shadows, limbs/crests, perspective floor tiles, and per-theme
  stage motifs while keeping the original geometric art direction.
- Lowered the shader/manifest requirement from OpenGL ES 3.2 to 3.0, widening
  device support.
- Added an app icon and launcher label using the existing original artwork.

### 3.6 Build and documentation

- Added `armeabi-v7a` alongside `arm64-v8a` so the APK installs on older 64-bit
  and legacy 32-bit ARM devices.
- Bumped versionCode to `2`, versionName to `1.1.0`.
- Added `scripts/build-apk.sh` for one-command debug/release builds that also
  copies the APK into `dist/` with a stable name.
- Fixed stale hard-coded paths in `scripts/setup-android-env.sh` and
  `SETUP_ANDROID_CPP.md`.
- Marked the original PRD, SRS, and deployment plan as historical planning
  documents so they are not confused with the shipped Android scope.

## 4. Verification record

```text
=== Mythic Brawl C++ Test Suite ===
Checks executed: 3809, Failures: 0
```

`aapt dump badging` confirmed:

```text
package: name='com.mythicbrawl.game' versionCode='2' versionName='1.1.0'
sdkVersion:'24'
targetSdkVersion:'34'
uses-gl-es: '0x30000'
native-code: 'arm64-v8a' 'armeabi-v7a'
```

`apksigner verify --print-certs --verbose` confirmed a valid APK Signature
Scheme v2 signature with one RSA-3072 signer
(`CN=Mythic Brawl, OU=Game, O=Community, ...`).

Final artifacts and SHA-256 checksums:

```text
341K  dist/MythicBrawl-v1.1.0-debug.apk
266K  dist/MythicBrawl-v1.1.0-release.apk

1d32d6fddc13cbc374c87c2c829c5253e0c6c723622048f28a259af5a6ff6b63  debug
c1ff12bfd3aa6d513589b0c51bf5726bfdef2e673da642b0fb96de275c578aef  release
```

`ctest --test-dir build-host --output-on-failure` also passed 1/1 test target.
A device install was not run because `adb devices` reported no attached device
or emulator. The APK was validated with `aapt` and `apksigner` instead.

## 5. Known limitations / next steps

- The native APK still launches a fixed Amadioha vs Shango sparring match and
  auto-restarts after `MatchOver`. The Unity front end has roster/stage menus;
  adding a native menu and result screen is the largest remaining UX gap.
- There is no audio system in the native path.
- Live online play still requires a real UDP transport, NAT traversal, and
  matchmaking. Only serialization and simulated fault injection are shipped.
- Unity plugin `.so` files are generated locally by the existing scripts and are
  intentionally ignored by Git; run the plugin scripts before opening Unity.
- The original PRD/SRS/deployment plan remain historical references for the
  earlier PC/console vision, not the Android release scope.
