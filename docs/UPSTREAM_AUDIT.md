# Streamflix Reborn upstream audit

Audit source: `streamflix-reborn-android/` on branch `import-originals`.

This document records what is visible in the imported source tree. It separates upstream Android behavior from NuVita implementation status; the presence of an Android class does not mean that feature has been ported or that its upstream endpoint currently works.

## Repository snapshot

- The imported Git tree contains 854 entries: 717 file blobs and directory tree objects.
- The Android project is Kotlin-based and contains separate mobile and TV application layouts.
- The app module declares Android SDK 36, Java/Kotlin 17, minSdk 21 and versionName `1.7.255` in the inspected Gradle file.
- The Gradle configuration reads `local.properties` unconditionally and expects values such as `APP_LAYOUT`, `TMDB_API_KEY`, `SUBDL_API_KEY` and `RABBITSTREAM_SOURCE_API`. That local file is not part of the inspected repository tree. A reproducible Android build therefore needs locally supplied configuration; secrets must not be copied into NuVita.
- Dependencies include AndroidX Navigation, Leanback, Room, Retrofit, OkHttp, Jsoup, Kotlin coroutines/serialization, Supabase clients and AndroidX Media3/ExoPlayer.

## Application structure observed

The upstream project is not just a home-screen and a player. Its visible feature areas include:

- Main navigation and distinct mobile / TV activities.
- Home, movie, TV-show, search, provider, profile and settings screens.
- Movie and TV-show details, seasons, episodes, genres and people.
- Provider selection and provider-specific support for movies and TV shows.
- Favorites, watch state, playback history and resume information.
- Player screens and player settings for mobile and TV.
- A Room persistence layer with separate entities/DAOs for media and profiles.
- A TMDb integration used for metadata, artwork and discovery categories.

The Vita port should reproduce the information architecture with a controller-first layout, not copy Android layouts pixel-for-pixel.

## Upstream provider contract

The upstream `Provider` interface exposes these operations:

1. `getHome()`
2. `search(query, page)`
3. `getMovies(page)`
4. `getTvShows(page)`
5. `getMovie(id)`
6. `getTvShow(id)`
7. `getEpisodesBySeason(seasonId)`
8. `getGenre(id, page)`
9. `getPeople(id, page)`
10. `getServers(id, videoType)`
11. `getVideo(server)`
12. Provider capability metadata for movie / TV support is maintained separately.

The source tree contains 78 Kotlin files in the provider area after excluding the provider interface and the three provider-screen/view-model files. The directory also includes multiple locale-specific and specialized implementations. This is a source inventory, not a count of verified working services.

The upstream extractor area contains 100 Kotlin files including the common extractor base and a parser test. Extractors are separate from catalogue providers: they resolve a selected server into a video object. They are not a safe or portable drop-in for Vita.

## Media and playback model observed

The upstream `Video` object can carry:

- A source URL.
- Subtitle entries and default-selection flags.
- Optional request headers.
- A media type.
- Extra-buffering and token/session behavior flags.

The Android app declares Media3 ExoPlayer modules for the core player, DASH, HLS, session and UI. These dependencies do not provide a Vita implementation. NuVita must define its own playback boundary and validate the actual Vita decoder/network capabilities before advertising MP4, HLS, DASH, subtitles or resume as supported.

## Porting decisions

### Reuse as behavioral reference

- Screen hierarchy and navigation intent.
- Normalized media concepts: movie, TV show, season, episode, genre, person and live channel.
- Provider capabilities and the separation between catalogue discovery and stream resolution.
- Favorites, watch history and resume as product requirements.
- The distinction between metadata services and playable-content sources.

### Reimplement natively

- All rendering, focus handling and controller navigation.
- Network transport and response parsing.
- Persistence and cache management.
- Provider adapters, each with explicit capability and status.
- Player integration, stream lifecycle, subtitle handling and resume.

### Do not port blindly

- Android/Kotlin classes, Room entities, Retrofit services or ExoPlayer UI.
- Android-specific WebView challenge handling.
- Extractors that depend on JavaScript execution, browser challenges, token manipulation or other unavailable platform behavior.
- Any DRM circumvention or access-control bypass.

### Initial integration candidates

- **TMDb**: metadata/catalogue integration only. It is not a video-stream provider; API credentials must be configured locally and never committed.
- **Pluto TV Italy**: a separate live-TV research candidate. Do not mark it available until its documented access method, transport and playback compatibility have been verified on Vita.
- Other upstream provider names remain an inventory for compatibility research only. No endpoint, scraper or stream resolver is considered supported merely because it exists in the Android source.

## Vita parity order

1. Home and navigation shell.
2. Media model and category rows.
3. Search and title details.
4. Provider directory, language and capability display.
5. Favorites and local watch history.
6. A verified metadata provider.
7. A verified authorized stream source.
8. Playback backend and controls.
9. Subtitle and resume support, only after backend validation.

## Current limitations

- No Vita provider adapter is implemented.
- No network catalogue is connected.
- No stream resolver is implemented.
- No video decoder/player is integrated.
- No Android build has been run from this imported copy as part of this audit.
- The current VitaSDK GitHub Actions build completed successfully on 2026-12-01 and linked ELF/SELF outputs (run #17). No VPK packaging or physical-device test has been performed.

The imported Android source is retained as a reference snapshot. NuVita remains a separate native C/VitaSDK implementation.
