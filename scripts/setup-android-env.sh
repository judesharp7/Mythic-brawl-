#!/usr/bin/env bash
# Source this file:  source /home/uchenna/MythicBrawl/scripts/setup-android-env.sh

export ANDROID_HOME="${ANDROID_HOME:-$HOME/Android/Sdk}"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-$ANDROID_HOME/ndk/26.1.10909125}"
export NDK="$ANDROID_NDK_HOME"

if [ -d "$HOME/.local/jdks/jdk-17" ] && [ -z "${JAVA_HOME:-}" ]; then
  export JAVA_HOME="$HOME/.local/jdks/jdk-17"
fi
if [ -n "${JAVA_HOME:-}" ] && [ -d "$JAVA_HOME/bin" ]; then
  export PATH="$JAVA_HOME/bin:$PATH"
fi
if [ -d "$HOME/.local/gradle/gradle-8.7/bin" ]; then
  export PATH="$HOME/.local/gradle/gradle-8.7/bin:$PATH"
fi
if [ -d "$ANDROID_HOME/cmake/3.22.1/bin" ]; then
  export PATH="$ANDROID_HOME/cmake/3.22.1/bin:$PATH"
fi

export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$ANDROID_HOME/emulator:$PATH"

echo "JAVA_HOME=${JAVA_HOME:-<not set>}"
echo "ANDROID_HOME=$ANDROID_HOME"
echo "ANDROID_NDK_HOME=$ANDROID_NDK_HOME"
echo "java: $(command -v java || echo 'NOT FOUND')"
echo "gradle: $(command -v gradle || echo 'NOT FOUND')"
echo "sdkmanager: $(command -v sdkmanager || echo 'NOT FOUND')"
echo "adb: $(command -v adb || echo 'NOT FOUND')"
echo "cmake: $(command -v cmake || echo 'NOT FOUND')"
echo "ninja: $(command -v ninja || echo 'NOT FOUND')"
