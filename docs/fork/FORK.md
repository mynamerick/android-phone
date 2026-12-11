# Stremio Origin, customised fork (Android phone)

Customised fork of Stremio Origin for Android phones. Upstream: https://github.com/stremio-origin/android-phone (GPL-3.0; all upstream licence and notices kept). The fork installs as **Stremio Origin** (`app.stremioorigin.phone.fork`) (its own app ID, so it can sit next to the official app or replace it; it never self-updates). Self-update is disabled (`SB_FORK`).

Not changed: the C core, SDL2/GLES2 UI, libVLC, the torrent engine, the Gopeed downloader. No authentication, subscription or entitlement logic was touched.

## Features added
- **Offline-first playback** (`src/phone/localfirst.c`): a finished download is played instead of looking for a stream, including automatic next episode. Settings > Network and mobile data: prefer downloaded content, offline-only mode, allow streaming fallback, allow streaming on mobile data, ask before streaming on mobile data, allow automatic next-episode streaming on mobile data. A blocked stream is refused with a toast, never silently played.
- **Ask before mobile streaming**: first press of play on mobile data shows a toast; press play again within 8 seconds to continue. (No dialog; known limitation.)
- **Gestures** (Settings > Gestures): sideways seek, swipe down to close, brightness, volume, double-tap seek and its seconds, sensitivity, and "ignore swipes from the screen edges" so Android's own back/home gestures are not hijacked. Works with gesture and 3-button navigation.
- **Downloads > Automatic** (`src/phone/autodl.c`): keep the next N episodes downloaded (queued when you play an episode of a series you already download from; uses the normal downloader queue, quality and Wi-Fi-only settings) and delete watched downloads (right away / 1 / 7 / 30 days; never while playing, never a file shared with another entry).
- **Downloads page**: one card per series with collapsible season sections; swipe a series or a season left to delete it (asks first). The Notifications settings page can turn off the "download finished" notification. Up to 200 downloads (upstream: 64).
- **Download quality**: a free-space estimate under the Smaller / Balanced / Best choice, and a GB-an-hour slider in Customize.
- **Storage page** (Settings > Storage): downloads by title (tap to delete a title's downloads) and "delete watched downloads now".
- **Clear reasons**: a failed stream search says "No internet connection" when the phone is offline; downloads wait with "Not enough storage" when free space is low (and auto-download queues nothing under 2 GB free); a finished download whose file was deleted shows "File missing: tap to download again".
- **Library**: a Downloaded filter and a Calendar (episodes of your library series by air date: next six weeks, then the last week).
- **TMDB key** (Settings > Language): paste your own free key from the clipboard; it fixes translated titles and "Original language" audio.
- Existing downloader settings (Wi-Fi only, concurrency, quality, location, mode) are unchanged.

## Build (Windows, Docker)
Upstream scripts assume macOS, so the build runs in a Linux image (`tools/fork/docker/Dockerfile`).
```powershell
powershell -NoProfile -File tools/fork/docker-build.ps1 -Mode debug   # or release
```
APKs land in `dist/`. First build is slow (about 12 min); later ones about a minute. The image is about 5.6 GB; remove it with `docker rmi origin-fork-build` and `docker volume rm origin-fork-work`.

## Install
```powershell
adb install -r dist/stremio-origin-phone-1.2.2-arm64-v8a-debug.apk
```
Wireless: Developer options > Wireless debugging > pair with `adb pair <ip>:<pairing port>` then `adb connect <ip>:<port>` (the two ports differ).

## Signing
The key lives outside the repo: `%USERPROFILE%\.origin-fork-keys\phone.jks` + `phone.properties`. It is mounted read-only into the container. **Back it up**: without it updates will not install over the old APK. Never commit it.

## GitHub Actions
`.github/workflows/fork-build.yml` (manual run or `fork-v*` tag) builds in the same image. Add repository secrets `FORK_KEYSTORE_B64` (base64 of the jks), `FORK_KEYSTORE_PASSWORD`, `FORK_KEY_ALIAS`. Without them it builds with the debug key.

## Merging upstream
```powershell
git fetch upstream
git merge upstream/main
```
Fork changes are kept small and mostly in new files (`localfirst.*`, `autodl.c`, `tools/fork/`). Shared-file edits are marked `SB_FORK` / `SB_PHONE`, or "fork" in comments: `core/app.c`, `core/update.c`, `core/stremio.c/.h` (one function), `screens/player.c`, `phone/player_phone.c`, `phone/s_settings.c`, `phone/downloads.c` (one line), `build.gradle`, `AndroidManifest.xml`, `ApkProvider.java`. Rebuild and re-test offline next-episode after each merge.

## Known issues
- No TMDB key in this build (upstream's is private): the title's original language is unknown, so "Original language" audio falls back to the file's first track, and titles are English-only. Paste your own free key in Settings > Language (or set `TMDB_API_KEY` in `~/origin-build/keys.env` when building).
- Skip-intro data is fetched online and is not cached for offline use.
- Account-entry feature stays off (needs a private upstream key; see `NOTICE-keys.md`).
- Auto-delete-watched and next-N were built and UI-checked but not exercised end-to-end on device (deleting real downloads was avoided).
