# AUREL

**The art of sound.**

AUREL is an independent, premium music-player project. It is being built from its own codebase; it does not copy LastWave's source code or branding.

## Project status

**Phase 1 — Flutter foundation:** in progress.

The first commit establishes the Flutter app shell and a responsive premium dark interface for Android, Android TV layouts, and Windows.

### Current foundation
- Premium dark graphite interface refreshed with deep blue-green panels and bright turquoise accents.
- French-language interface for navigation, library actions, playback controls, lyrics tools, and import feedback.
- Home, Search, Library, a compact now-playing bar, and a full-screen player opened from the mini-player.
- Import audio files from the device with the system file picker.
- File import prevents duplicate picker launches, disables import controls while the native picker is active, and reports an already-open picker without crashing.
- Real local-file audio playback using just_audio, with play/pause, previous/next, seeking, and a queue in the full-screen player.
- No demo tracks are shown: the library starts empty and lists only music imported by the user.
- Embedded cover art and common title/artist tags are read from supported local audio formats using the cross-platform `audio_metadata_reader` package. A gradient artwork fallback is used when a file has no embedded cover.
- The mini-player shows the track artwork and a live playback progress bar; tapping it opens the full-screen player.
- The full-screen player exposes an Android native audio equalizer with per-band gain sliders and Flat, Bass, Voice, and Treble presets. Equalizer processing is applied to the player's audio pipeline on supported Android devices; it is not a decorative-only control.
- The full-screen player includes a dedicated Lyrics view with a karaoke-style layout, a bright softly glowing active line, smooth auto-follow for timestamped lyrics, and tap-to-seek.
- Lyrics can be read from supported embedded audio metadata, loaded from local `.lrc`/`.txt` files, or fetched online from LRCLIB using the track title and artist. Timestamped lyrics auto-follow playback; untimed lyrics are displayed without pretending to be synchronized. Lyrics loaded for a track are kept in memory during the current app session.
- Library import displays the number of tracks processed out of the selected total.
- Responsive navigation for compact and wide screens.
- Local personalized recommendations rank imported tracks using liked artists and recent listening activity, with a one-tap shuffled recommendation mix and a recently played section. Recommendations are generated on-device from the user's own library; no external catalogue is implied.
- No external music provider or streaming catalogue is connected yet.

### Planned development
1. Add persistent library storage, metadata/duration reading, and robust playlist/queue management.
2. Add background playback, lock-screen/media controls, and audio focus handling.
3. Connect lawful online music sources where licensing and provider terms permit.
4. Persist playlists, favourites, search, and listening history; the current recommendation profile is session-only.
5. Expand lyrics support with embedded-tag extraction, provider fallback and persistent caching; current implementation supports embedded lyrics, LRCLIB online lookup and local `.lrc`/`.txt` files.
6. Expand equalizer and audio-quality controls to other platforms; the current native equalizer is Android-only.
7. Build DJ tools: BPM/key analysis, beat-aware transitions, and Automix.
8. Add offline downloads only for audio that the selected source explicitly permits downloading.
9. Complete Android, Android TV, and Windows packaging and testing.

## Recommendations and provider connections

The current recommendation engine works with music imported by the user and uses favourites plus recent plays to rank a personal mix. It does not require an account. YouTube Music does not provide a general public API for accessing a user's personalized recommendations or queues, so AUREL does not claim to sign in to YouTube Music or reproduce its private recommendation feed. Any future provider integration must use an officially supported authorization and playback route.

## Music rights and sources

AUREL will only play or cache audio through sources the app is authorized to use, user-owned local files, or catalogues whose terms permit the intended use. A UI prototype is not a licensed music catalogue.

## Getting started

Install the Flutter SDK, then run:

```bash
flutter pub get
flutter run
```

For desktop development, enable the Windows desktop target in your Flutter installation. Android builds require the Android SDK.

## Android APK build

A GitHub Actions workflow is configured at `.github/workflows/android.yml`.
It generates the Android platform scaffolding when needed, installs Android API 36,
downloads Flutter dependencies first, then updates `compileSdk` to 36 in the generated
Android app and in Android Gradle files inside the Flutter Pub plugin cache. The workflow
verifies that `file_picker` is configured for API 36 before starting the APK build.
The APK is signed with a temporary Android debug key for direct installation/testing, then verified with `apksigner` before it is uploaded as the **AUREL-android-apk** workflow artifact. The signing step uses single-line shell commands to avoid YAML/shell line-continuation parsing errors. This is not a production signing key; a private release keystore must be configured before public distribution.

To create a build manually, open the repository's **Actions** tab, select
**Android APK**, choose **Run workflow**, and download the artifact from the
completed run. Workflow artifacts are temporary (14 days). This initial build
is for testing and is not yet a production-signed distribution release.

The app supports playback of audio files selected from the device, embedded artwork and basic tags for supported formats, and a full-screen player. Background playback, persistent library storage, online catalogues, and music streaming rights remain separate development tasks.

## Repository workflow

Before adding a feature, check this README and the existing implementation to avoid duplicates. Update this README when a feature is added, changed, or removed.


## Interface refresh

The mobile experience has been redesigned with an original AUREL visual identity: editorial hero panel, colorful mood mixes, clean track rows, a compact now-playing bar, and bottom navigation inspired by modern music apps. This is a design direction inspired by familiar music-player usability, not a copy of Spotify or another product.
