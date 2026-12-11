# Fork tooling (Windows). Builds the APKs in a Linux container; outputs land in ./dist.
#   powershell -File tools/fork/docker-build.ps1 [-Mode debug|release]
param([string]$Mode = "debug")
$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot/../..").Path
docker build -t origin-fork-build -f "$root/tools/fork/docker/Dockerfile" "$root/tools/fork"
if ($LASTEXITCODE) { throw "image build failed" }
New-Item -ItemType Directory -Force "$root/dist" | Out-Null
# /work is a named volume (fast ext4, keeps incremental builds); the repo is synced in, dist/ is synced out.
# Signing keys live OUTSIDE the repo: %USERPROFILE%\.origin-fork-keys (phone.jks + phone.properties), mounted read-only.
$keys = "$env:USERPROFILE\.origin-fork-keys"
$keyArgs = @(); if (Test-Path "$keys\phone.properties") { $keyArgs = @("-v", "${keys}:/root/origin-build/android/keys:ro") } else { Write-Warning "no signing key at ${keys} - debug-key build" }
docker run --rm -v "${root}:/src:ro" -v origin-fork-work:/work -v "${root}/dist:/out" @keyArgs origin-fork-build bash -c @"
set -e
rsync -a --exclude build/ --exclude dist/ --exclude android-phone/app/build/ --exclude android-phone/.gradle/ /src/ /work/
cd /work && tools/fork/build-all.sh $Mode
cp -f dist/*.apk /out/
"@
