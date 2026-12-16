# Mythic Brawl — Android C++20 Fighting Game

**Mythic Brawl: Gods of the Anvil and Thunder** is a 2.5D deterministic fighting game built in C++20 for Android (NativeActivity + OpenGL ES 3.2), featuring original fighting-game interpretations of Igbo and Yoruba figures: **Amadioha, Ikenga, Ala, Shango, Ogun, Oya, Eshu, Babalu-Aye, Aja, and Olokun**.

## Architecture
- `src/core/` — Fixed 60 Hz deterministic simulation (`int32_t` milli-units), input ring buffer, numpad motion parser (`236`, `214`, `623`, `421`, `22`), FSM, hitbox/hurtbox resolution, Covenant Clash, combo scaling, 3-bar Ase/Chi meter, 128-frame rollback snapshot/resimulation.
- `src/game/` — Ten-fighter move data, individual mechanics, ten stages, and cultural codex entries. Arena scenery is drawn from original geometric motifs and stage palettes; no external game assets are required.
- `src/net/` — Redundant UDP input packet serialization and simulated fault-injection harness.
- `src/render/` — Read-only `RenderSnapshot` extractor + OpenGL ES 3.2 renderer (`GLESv3` + `EGL`).
- `src/platform_android/` — Multi-touch virtual stick/buttons + gamepad input mapper and `NativeActivity` loop.
- `android/` — Gradle 8.7 + AGP 8.5.2 + NDK CMake project targeting `arm64-v8a` (`minSdk 24`, `compileSdk/targetSdk 34`).
- `tests/` — Unit, 1200-frame determinism, and rollback network simulation test suite.

The original arenas include a carved village square, sacred grove, royal courtyard, iron forge, four-way crossroads, sunken temple, and basalt highland. Eshu and Olokun have persistent ranged specials; a 100-point meter breaker is available by pressing guard + special during hitstun. On Android keyboards, **Z/X/C** are light/medium/heavy, **V** is special, **F** is throw, and **G** is guard; controller **L1** also guards. The on-screen **B** button guards mid and overhead attacks, while directional back/down-back guard continues to cover lows.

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
