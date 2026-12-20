# Mythic Brawl — Android C++ Setup & Install Guide (Linux/Ubuntu)

This folder contains the project planning docs and the setup instructions to build **Mythic Brawl** as a **C++ game for Android**.

## Project folder (give this to yourself / open on your PC)

**Directory:** the repository root (for example `~/MythicBrawl-upgraded`)

Contents:
- `docs/PRD.md` — Product Requirements Document
- `docs/REQUIREMENTS.md` — Requirements/specification
- `docs/DEPLOYMENT_PLAN.md` — Deployment/ops plan
- `SETUP_ANDROID_CPP.md` — this setup guide
- `scripts/setup-android-env.sh` — environment helper script (source it)

> Note: The planning docs were originally drafted with a PC/UE5-facing lens; the build target for this project is **Android (C++)**. The gameplay architecture (fixed 60 Hz deterministic sim, FSM, frame data, hitbox/hurtbox, rollback-ready design) remains the same.

---

## 1) What we are building (recommended Android C++ stack)

For a 3D fighting game on Android in C++, use:

- **Language:** C++17/20
- **Build:** CMake + Ninja
- **Android toolchain:** Android NDK (clang toolchains)
- **SDK/packaging:** Android SDK command-line tools + Gradle + JDK
- **Window/input/rendering:** NativeActivity / GameActivity + OpenGL ES 3.2 (or Vulkan 1.1 on capable devices)
- **Math/utility:** GLM (header-only)
- **Asset/model loading:** tinygltf / cgltf, stb_image
- **Audio:** Oboe (low-latency) or AAudio
- **Physics/collision (gameplay):** custom deterministic hitbox/hurtbox (do NOT use non-deterministic physics for combat)
- **Version control:** Git + Git LFS

This gives you full control over deterministic combat simulation (important for fighting games).

---

## 2) System prerequisites (Ubuntu)

Your machine detected: Ubuntu (apt). `g++` is already installed.

Run these commands:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential git git-lfs curl wget unzip zip \
  cmake ninja-build pkg-config \
  openjdk-17-jdk \
  python3 python3-pip \
  adb \
  clang lld
```

Verify:

```bash
g++ --version
cmake --version
ninja --version
java -version
adb version
git lfs version
```

Notes:
- JDK 17 is a safe default for modern Android Gradle Plugin.
- If you prefer JDK 21, that also works with recent AGP; be consistent across the team.

---

## 3) Install Android SDK Command-line Tools

We’ll install the SDK to: `~/Android/Sdk` (standard location).

```bash
mkdir -p ~/Android/Sdk/cmdline-tools
cd /tmp
# Download latest command line tools (Linux) from Google
# If this URL changes, get the current one from: https://developer.android.com/studio#command-line-tools-only
wget -O commandlinetools-linux.zip "https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip"
unzip -q commandlinetools-linux.zip -d ~/Android/Sdk/cmdline-tools
# The tools expect this folder name:
mv ~/Android/Sdk/cmdline-tools/cmdline-tools ~/Android/Sdk/cmdline-tools/latest
```

Add environment variables (put in `~/.bashrc` or `~/.profile`):

```bash
export ANDROID_HOME="$HOME/Android/Sdk"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$ANDROID_HOME/emulator:$PATH"
```

Reload shell:

```bash
source ~/.bashrc
# or: source ~/.profile
```

Verify:

```bash
sdkmanager --version
```

---

## 4) Install Android SDK packages (platforms, build-tools, NDK, CMake)

Install the required packages (adjust API levels as needed):

```bash
yes | sdkmanager --licenses

sdkmanager \
  "platform-tools" \
  "platforms;android-34" \
  "build-tools;34.0.0" \
  "ndk;26.1.10909125" \
  "cmake;3.22.1"
```

**Recommended targets (practical):**
- `minSdk`: 24 (Android 7.0) for wide device reach
- `targetSdk/compileSdk`: 34 (or current required by Play Store at release time)
- `ABI`: `arm64-v8a` (required baseline) and optionally `armeabi-v7a` (legacy)

Verify NDK:

```bash
ls "$ANDROID_HOME/ndk/26.1.10909125/build/cmake/android.toolchain.cmake"
```

Set NDK env (add to `~/.bashrc`):

```bash
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/26.1.10909125"
export NDK="$ANDROID_NDK_HOME"
```

---

## 5) Install Gradle (or use Gradle wrapper per project)

You can install system Gradle, but **prefer the Gradle wrapper** inside each Android project. For now:

```bash
sudo apt-get install -y gradle
gradle -v
```

(When the Android project is created, use `./gradlew`.)

---

## 6) Optional but useful tools

```bash
sudo apt-get install -y \
  gdb-multiarch lldb \
  vulkan-tools \
  imagemagick \
  ffmpeg
```

- `vulkan-tools` (`vulkaninfo`) helps check Vulkan support.
- `lldb`/`gdb` useful for native debugging.
- `imagemagick/ffmpeg` for asset pipeline scripts.

For device GPU profiling/debugging later, install **Android Studio** (optional) for profilers and Layout/Logcat UI:
```bash
# Optional: download from https://developer.android.com/studio
# Studio is helpful but not required for command-line builds.
```

---

## 7) Create the Android C++ game project (skeleton)

From the project folder:

```bash
cd /home/uchenna/MythicBrawl
mkdir -p android/app/src/main/cpp
mkdir -p src/core src/game src/render src/net src/platform_android
mkdir -p assets scripts
```

### 7.1 CMakeLists.txt (native game lib)

Create `android/app/src/main/cpp/CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.22.1)
project(mythicbrawl LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Deterministic-friendly flags (tune per-platform as needed)
add_compile_options(-Wall -Wextra -Wpedantic)

file(GLOB_RECURSE GAME_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/*.cpp"
)

add_library(mythicbrawl SHARED
    ${GAME_SRC}
    native_main.cpp
)

find_library(log-lib log)
find_library(android-lib android)
find_library(gles-lib GLESv3)
# find_library(vulkan-lib vulkan) # enable when Vulkan renderer is added

target_include_directories(mythicbrawl PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src
)

target_link_libraries(mythicbrawl
    ${log-lib}
    ${android-lib}
    ${gles-lib}
    # ${vulkan-lib}
)
```

### 7.2 Native entry point (placeholder)

Create `android/app/src/main/cpp/native_main.cpp`:

```cpp
#include <android/log.h>
#include <jni.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MythicBrawl", __VA_ARGS__)

extern "C" JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)vm;
    (void)reserved;
    LOGI("MythicBrawl native library loaded");
    return JNI_VERSION_1_6;
}
```

> For a real game loop, use **GameActivity** (Android Game Development Kit) or NativeActivity with a render/input loop. GameActivity is recommended for modern touch/input handling.

### 7.3 Gradle config (app/build.gradle.kts)

Create `android/app/build.gradle.kts` (template):

```kotlin
plugins {
    id("com.android.application")
}

android {
    namespace = "com.mythicbrawl.game"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.mythicbrawl.game"
        minSdk = 24
        targetSdk = 34
        versionCode = 1
        versionName = "1.0.0"

        ndk {
            abiFilters += listOf("arm64-v8a") // add "armeabi-v7a" if needed
        }

        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++20", "-fno-exceptions", "-fno-rtti")
                arguments += listOf("-DANDROID_STL=c++_static")
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
        debug {
            isDebuggable = true
            isJniDebuggable = true
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }
}

dependencies {
    implementation("androidx.appcompat:appcompat:1.7.0")
    implementation("androidx.games:games-activity:3.0.5") // GameActivity (AGDK)
}
```

### 7.4 Top-level Gradle files

`android/build.gradle.kts`:
```kotlin
plugins {
    id("com.android.application") version "8.5.2" apply false
}
```

`android/settings.gradle.kts`:
```kotlin
pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
    }
}
rootProject.name = "MythicBrawl"
include(":app")
```

`android/gradle.properties`:
```properties
org.gradle.jvmargs=-Xmx4g -Dfile.encoding=UTF-8
android.useAndroidX=true
android.nonTransitiveRClass=true
```

### 7.5 AndroidManifest.xml (template)

Create `android/app/src/main/AndroidManifest.xml`:

```xml
<manifest xmlns:android="http://schemas.android.com/apk/res/android">
    <uses-feature android:glEsVersion="0x00030002" android:required="true" />
    <uses-permission android:name="android.permission.INTERNET" />

    <application
        android:label="Mythic Brawl"
        android:hasCode="false"
        android:allowBackup="false"
        android:theme="@android:style/Theme.NoTitleBar.Fullscreen">

        <activity
            android:name="android.app.NativeActivity"
            android:exported="true"
            android:screenOrientation="landscape"
            android:configChanges="orientation|keyboardHidden|screenSize"
            android:launchMode="singleTask">
            <meta-data android:name="android.app.lib_name" android:value="mythicbrawl" />
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>
    </application>
</manifest>
```

> For production, switch to `GameActivity` (AGDK) for better input. NativeActivity is shown as a minimal bootstrap.

---

## 8) Build commands

```bash
cd /home/uchenna/MythicBrawl/android

# First time: generate wrapper if needed (requires gradle installed)
gradle wrapper --gradle-version 8.7

# Build debug APK
./gradlew :app:assembleDebug

# Install to connected device
adb devices
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Manual CMake build (NDK) for native-only checks:

```bash
cmake -S android/app/src/main/cpp -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-24 \
  -DANDROID_STL=c++_static \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build build-android -j
```

---

## 9) Android-specific game architecture notes (important)

- **Fixed 60 Hz sim:** run gameplay logic on a fixed timestep; render independently.
- **Determinism:** avoid non-deterministic physics for combat. Use custom hitboxes/hurtboxes.
- **Touch controls:** implement virtual stick + buttons; also support Bluetooth controllers (HID/XInput mapping).
- **Performance budget:** target 60 FPS on mid-range devices; keep draw calls/overdraw low; use compressed textures (ASTC/ETC2).
- **Orientation:** lock to landscape.
- **Memory:** keep RAM/VRAM budgets tight; stream assets.
- **Network:** for online play, UDP + rollback netcode; handle mobile network jitter/loss.

---

## 10) Quick environment check script

Run:

```bash
bash /home/uchenna/MythicBrawl/scripts/check-env.sh
```

(See script in `scripts/`.)

---

## 11) Troubleshooting

- `sdkmanager: command not found` -> ensure `PATH` includes `$ANDROID_HOME/cmdline-tools/latest/bin` and reload shell.
- `NDK not found` -> confirm `ANDROID_NDK_HOME` and that the ndk version is installed.
- `No connected devices` -> enable USB debugging on phone; run `adb devices`; accept RSA prompt.
- Gradle/JDK mismatch -> use JDK 17 and AGP 8.5.x.
- Build fails on CMake version -> install `cmake;3.22.1` via sdkmanager or use system cmake.

---

## 12) Next implementation steps

1. Initialize Git repo in `/home/uchenna/MythicBrawl`.
2. Create the Android project skeleton files above.
3. Implement core deterministic sim loop (60 Hz) in `src/core/`.
4. Add input system (touch + gamepad) in `src/platform_android/`.
5. Add renderer (OpenGL ES 3.2 first) in `src/render/`.
6. Implement character FSM + frame-data loader.
7. Prototype 2 fighters (Amadioha vs Shango) before full roster.
8. Add rollback-ready state snapshot/restore for gameplay state.