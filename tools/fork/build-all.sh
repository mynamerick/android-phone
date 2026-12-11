#!/bin/bash
# Fork tooling. Builds all native parts for both ABIs and the APKs, using upstream's scripts unmodified.
#   tools/fork/build-all.sh [debug|release]      (run on Linux: inside the fork Docker image, or in CI)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
MODE="${1:-debug}"
export GO="${GO:-/usr/local/go/bin/go}"
for ABI in arm64-v8a armeabi-v7a; do
  tools/phone/build-deps.sh "$ABI"
  tools/phone/build.sh "$ABI"
done
tools/build-engine.sh android-arm64
tools/build-engine.sh android-armv7
tools/gopeed/build.sh android-arm64
tools/gopeed/build.sh android-armv7
tools/phone/apk.sh "$MODE"
ls -l dist/*.apk
