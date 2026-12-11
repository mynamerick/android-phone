#!/bin/bash
# Fork tooling (not part of upstream). Provisions the "private build folder" that upstream's scripts expect at
# $HOME/origin-build, on Linux: Android SDK + NDK r27c, Gradle 8.11.1, and the source tarballs for SDL2, mbedTLS, curl.
# Idempotent. Used by tools/fork/docker/Dockerfile and by the GitHub Actions workflow.
# Also installs two shims so upstream's macOS-oriented scripts run unmodified on Linux:
#   - NDK .../prebuilt/darwin-x86_64 -> linux-x86_64 (tools/phone/build.sh, tools/build-engine.sh hard-code darwin)
#   - /usr/libexec/java_home (tools/phone/apk.sh looks for a JDK 17-23 there)
set -euo pipefail
PRIV="${ORIGIN_BUILD:-$HOME/origin-build}"
NDK_VER=27.2.12479018
mkdir -p "$PRIV/android" "$PRIV/src" "$PRIV/mac"
SDK="$PRIV/android/sdk"

fetch() { # url dest
  [ -s "$2" ] || { echo "fetch $1"; curl -fsSL --retry 3 -o "$2.part" "$1" && mv "$2.part" "$2"; }
}

# --- Android command-line tools, SDK platform, build-tools, NDK ---
if [ ! -x "$SDK/cmdline-tools/latest/bin/sdkmanager" ]; then
  fetch https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip "$PRIV/cmdline-tools.zip"
  mkdir -p "$SDK/cmdline-tools" && unzip -q -o "$PRIV/cmdline-tools.zip" -d "$SDK/cmdline-tools" && rm -rf "$SDK/cmdline-tools/latest" && mv "$SDK/cmdline-tools/cmdline-tools" "$SDK/cmdline-tools/latest"
fi
SDKM="$SDK/cmdline-tools/latest/bin/sdkmanager"
yes | "$SDKM" --sdk_root="$SDK" --licenses >/dev/null 2>&1 || true
[ -d "$SDK/platforms/android-36" ] || "$SDKM" --sdk_root="$SDK" "platforms;android-36"
ls "$SDK/build-tools" >/dev/null 2>&1 || "$SDKM" --sdk_root="$SDK" "build-tools;35.0.0"
[ -d "$SDK/ndk/$NDK_VER" ] || "$SDKM" --sdk_root="$SDK" "ndk;$NDK_VER"
PRE="$SDK/ndk/$NDK_VER/toolchains/llvm/prebuilt"
[ -e "$PRE/darwin-x86_64" ] || ln -s linux-x86_64 "$PRE/darwin-x86_64"

# --- Gradle ---
if [ ! -x "$PRIV/android/gradle-8.11.1/bin/gradle" ]; then
  fetch https://services.gradle.org/distributions/gradle-8.11.1-bin.zip "$PRIV/gradle.zip"
  unzip -q -o "$PRIV/gradle.zip" -d "$PRIV/android"
fi

# --- native dependency sources (versions pinned by tools/phone/build-deps.sh) ---
fetch https://curl.se/download/curl-8.11.1.tar.xz "$PRIV/src/curl-8.11.1.tar.xz"
fetch https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.2/mbedtls-3.6.2.tar.bz2 "$PRIV/src/mbedtls-3.6.2.tar.bz2"
if [ ! -d "$PRIV/mac/SDL2-2.30.12" ]; then
  fetch https://github.com/libsdl-org/SDL/releases/download/release-2.30.12/SDL2-2.30.12.tar.gz "$PRIV/src/SDL2-2.30.12.tar.gz"
  tar -xzf "$PRIV/src/SDL2-2.30.12.tar.gz" -C "$PRIV/mac"
fi

# --- java_home shim (needs root; skipped silently when not root and already present) ---
JH="$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")"
if [ ! -x /usr/libexec/java_home ]; then
  SUDO=""; [ "$(id -u)" = 0 ] || SUDO="sudo"
  $SUDO mkdir -p /usr/libexec
  printf '#!/bin/sh\necho %s\n' "$JH" | $SUDO tee /usr/libexec/java_home >/dev/null && $SUDO chmod 755 /usr/libexec/java_home
fi
echo "provisioned $PRIV (JDK $JH)"
