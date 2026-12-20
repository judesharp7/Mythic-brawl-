#!/usr/bin/env bash
# One-command APK build for the upgraded native game.
# Usage: bash scripts/build-apk.sh [debug|release]   (default: release)
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VARIANT="${1:-release}"

case "$VARIANT" in
    debug|release) ;;
    *)
        echo "Usage: $0 [debug|release]" >&2
        exit 2
        ;;
esac

# shellcheck source=setup-android-env.sh
source "$ROOT_DIR/scripts/setup-android-env.sh"

cd "$ROOT_DIR/android"
if [[ "$VARIANT" == "debug" ]]; then
    ./gradlew :app:assembleDebug --no-daemon
    SRC="$ROOT_DIR/android/app/build/outputs/apk/debug/app-debug.apk"
    DST="$ROOT_DIR/dist/MythicBrawl-v1.1.0-debug.apk"
else
    ./gradlew :app:assembleRelease --no-daemon
    SRC="$ROOT_DIR/android/app/build/outputs/apk/release/app-release.apk"
    DST="$ROOT_DIR/dist/MythicBrawl-v1.1.0-release.apk"
fi

mkdir -p "$ROOT_DIR/dist"
cp "$SRC" "$DST"
echo "APK: $DST"
