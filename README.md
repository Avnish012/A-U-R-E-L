# AUREL

**The art of sound.**

AUREL is an independent, premium music-player project. It is being built from its own codebase; it does not copy LastWave's source code or branding.

## Project status

**Phase 1 — Flutter foundation:** in progress.

The first commit establishes the Flutter app shell and a responsive premium dark interface for Android, Android TV layouts, and Windows.

### Current foundation
- Premium dark graphite interface with champagne-gold accents.
- Home, Search, Library, and Now Playing views.
- Selectable demo tracks and working local UI playback state (play/pause and track selection).
- Responsive navigation for compact and wide screens.
- No external music provider or streaming catalogue is connected yet.

### Planned development
1. Connect lawful music sources and user-owned audio files.
2. Implement real playback, background audio, queue management, and media controls.
3. Add playlists, favourites, search, and listening history.
4. Add synchronized lyrics where a permitted lyrics provider is available.
5. Add equalizer and audio-quality controls where supported by the platform.
6. Build DJ tools: BPM/key analysis, beat-aware transitions, and Automix.
7. Add offline downloads only for audio that the selected source explicitly permits downloading.
8. Complete Android, Android TV, and Windows packaging and testing.

## Music rights and sources

AUREL will only play or cache audio through sources the app is authorized to use, user-owned local files, or catalogues whose terms permit the intended use. A UI prototype is not a licensed music catalogue.

## Getting started

Install the Flutter SDK, then run:

```bash
flutter pub get
flutter run
```

For desktop development, enable the Windows desktop target in your Flutter installation. Android builds require the Android SDK.

## Repository workflow

Before adding a feature, check this README and the existing implementation to avoid duplicates. Update this README when a feature is added, changed, or removed.
