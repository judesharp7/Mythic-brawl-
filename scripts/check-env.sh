#!/usr/bin/env bash
set -u

echo "== Mythic Brawl Android C++ environment check =="
echo "Date: $(date)"
echo

check() {
  local name="$1"; shift
  if command -v "$1" >/dev/null 2>&1; then
    printf "[OK]   %-12s %s\n" "$name" "$(command -v "$1")"
    "$@" --version 2>/dev/null | head -n 1 || true
  else
    printf "[MISS] %-12s %s\n" "$name" "$1"
  fi
  echo
}

check g++ g++
check cmake cmake
check ninja ninja
check java java
check git git
check adb adb
check sdkmanager sdkmanager
check ndk-build ndk-build

echo "== Env vars =="
echo "ANDROID_HOME=${ANDROID_HOME:-<not set>}"
echo "ANDROID_SDK_ROOT=${ANDROID_SDK_ROOT:-<not set>}"
echo "ANDROID_NDK_HOME=${ANDROID_NDK_HOME:-<not set>}"
echo

if [ -n "${ANDROID_HOME:-}" ] && [ -d "$ANDROID_HOME" ]; then
  echo "[OK] ANDROID_HOME exists"
else
  echo "[MISS] ANDROID_HOME missing"
fi

if [ -n "${ANDROID_NDK_HOME:-}" ] && [ -f "$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" ]; then
  echo "[OK] NDK toolchain file found"
else
  echo "[MISS] NDK toolchain file not found (expected at \$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake)"
fi
