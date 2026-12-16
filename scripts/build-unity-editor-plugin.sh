#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT_DIR/scripts/setup-android-env.sh"
BUILD_DIR="$ROOT_DIR/build-host"
PLUGIN_DIR="$ROOT_DIR/unity/Assets/Plugins/Linux/x86_64"

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --target mythic_unity -j
mkdir -p "$PLUGIN_DIR"
cp "$BUILD_DIR/libmythic_unity.so" "$PLUGIN_DIR/libmythic_unity.so"

echo "Built Unity Linux editor plugin: $PLUGIN_DIR/libmythic_unity.so"
