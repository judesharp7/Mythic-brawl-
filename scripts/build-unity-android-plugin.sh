#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT_DIR/scripts/setup-android-env.sh"
SDK_ROOT="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}}"
NDK_ROOT="${ANDROID_NDK_HOME:-$SDK_ROOT/ndk/26.1.10909125}"
TOOLCHAIN="$NDK_ROOT/build/cmake/android.toolchain.cmake"
PLUGIN_DIR="$ROOT_DIR/unity/Assets/Plugins/Android/arm64-v8a"
BUILD_DIR="$ROOT_DIR/build-unity-android"

if [[ ! -f "$TOOLCHAIN" ]]; then
    echo "Android NDK CMake toolchain not found: $TOOLCHAIN" >&2
    exit 1
fi

cmake -S "$ROOT_DIR/unity/Native" -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DANDROID_STL=c++_static \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_LIBRARY_OUTPUT_DIRECTORY="$PLUGIN_DIR"
cmake --build "$BUILD_DIR" --config Release

if [[ ! -f "$PLUGIN_DIR/libmythic_unity.so" ]]; then
    echo "Unity Android native plugin was not produced at $PLUGIN_DIR" >&2
    exit 1
fi

echo "Built Unity Android plugin: $PLUGIN_DIR/libmythic_unity.so"
