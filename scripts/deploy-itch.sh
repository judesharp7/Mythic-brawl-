#!/usr/bin/env bash
set -euo pipefail

# Pushes a packaged Mythic Brawl build to itch.io with butler.
#
# Requires butler:   https://itch.io/docs/butler/installing.html
# Requires login:    butler login
# Configure target:  export ITCH_TARGET="yourname/mythic-brawl"
# Optional channel:  export ITCH_CHANNEL="linux"   (default: linux)

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ZIP_PATH="${1:-$ROOT_DIR/dist/MythicBrawl-linux-x86_64.zip}"
TARGET="${ITCH_TARGET:?Set ITCH_TARGET, e.g. export ITCH_TARGET=yourname/mythic-brawl}"
CHANNEL="${ITCH_CHANNEL:-linux}"

if ! command -v butler >/dev/null 2>&1; then
    echo "butler not found. Install from https://itch.io/docs/butler/installing.html" >&2
    exit 1
fi

if [[ ! -f "$ZIP_PATH" ]]; then
    echo "Missing build zip: $ZIP_PATH (run scripts/build-unity-linux.sh first)." >&2
    exit 1
fi

butler push "$ZIP_PATH" "$TARGET:$CHANNEL"
