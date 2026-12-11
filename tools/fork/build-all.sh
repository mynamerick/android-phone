#!/bin/bash
# Fork tooling. Builds all native parts for both ABIs and the APKs, using upstream's scripts unmodified.
#   tools/fork/build-all.sh [debug|release]      (run on Linux: inside the fork Docker image, or in CI)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
MODE="${1:-debug}"
export SB_EXTRA_CFLAGS="${SB_EXTRA_CFLAGS:-} -DSB_FORK=1"   # fork build: updater off (src/core/update.c)
export GO="${GO:-/usr/local/go/bin/go}"
for ABI in arm64-v8a armeabi-v7a; do
  tools/phone/build-deps.sh "$ABI"
  tools/phone/build.sh "$ABI"
done
# The engine and downloader never change with the app's own code: build once, reuse (FORCE_NATIVE=1 to rebuild).
[ -f build/phone-arm64-v8a/libsbengine.so ] && [ -z "${FORCE_NATIVE:-}" ] || tools/build-engine.sh android-arm64
[ -f build/phone-armeabi-v7a/libsbengine.so ] && [ -z "${FORCE_NATIVE:-}" ] || tools/build-engine.sh android-armv7
[ -f build/phone-arm64-v8a/libsbdl.so ] && [ -z "${FORCE_NATIVE:-}" ] || tools/gopeed/build.sh android-arm64
[ -f build/phone-armeabi-v7a/libsbdl.so ] && [ -z "${FORCE_NATIVE:-}" ] || tools/gopeed/build.sh android-armv7
tools/phone/apk.sh "$MODE"
ls -l dist/*.apk
