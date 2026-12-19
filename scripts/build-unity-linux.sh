#!/usr/bin/env bash
set -euo pipefail

# Builds the Mythic Brawl Unity Linux player and packages it for itch.io.
# Override UNITY_EDITOR / UNITY_COMPAT_LIB if Unity lives elsewhere.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UNITY_EDITOR="${UNITY_EDITOR:-$HOME/Unity/Hub/Editor/2022.3.62f1/Editor/Unity}"
UNITY_COMPAT_LIB="${UNITY_COMPAT_LIB:-$HOME/Unity/compat/usr/lib/x86_64-linux-gnu}"
PROJECT_PATH="$ROOT_DIR/unity"
PLAYER_DIR="$PROJECT_PATH/Build/Linux64"
DIST_DIR="$ROOT_DIR/dist"
ZIP_PATH="$DIST_DIR/MythicBrawl-linux-x86_64.zip"

if [[ ! -x "$UNITY_EDITOR" ]]; then
    echo "Unity editor not found at: $UNITY_EDITOR (set UNITY_EDITOR)." >&2
    exit 1
fi

# Unity 2022.3 links against libxml2.so.2, which recent distros no longer ship.
if [[ -d "$UNITY_COMPAT_LIB" ]]; then
    export LD_LIBRARY_PATH="$UNITY_COMPAT_LIB${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

echo "Building Linux player with: $UNITY_EDITOR"
"$UNITY_EDITOR" -batchmode -nographics -logFile - \
    -projectPath "$PROJECT_PATH" \
    -executeMethod MythicBrawl.Unity.Editor.MythicBuilder.BuildLinux64

if [[ ! -x "$PLAYER_DIR/MythicBrawl.x86_64" ]]; then
    echo "Build output missing at: $PLAYER_DIR" >&2
    exit 1
fi

mkdir -p "$DIST_DIR"
rm -f "$ZIP_PATH"
( cd "$PLAYER_DIR" && zip -q -r "$ZIP_PATH" . )

echo "Packaged itch.io build: $ZIP_PATH"
