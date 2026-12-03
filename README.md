# Streamflix NuVita

[English](README.md) · [Italiano](README.it.md)

**A native PlayStation Vita adaptation of Streamflix Reborn.**

Streamflix NuVita is a from-scratch PS Vita application intended to reproduce the browsing and playback experience of Streamflix Reborn as closely as the Vita hardware and available software stack allow.

**Development status:** native VitaSDK VPK builds in CI. The app includes controller-driven TMDb movie/TV discovery, search, details, seasons/episodes, posters, favorites and paged discovery. Film and Series support Square-driven genre cycling and filtered discovery, in addition to page navigation. The UI supports English and Italian (Italian is the first-run default; SELECT toggles the language. The choice is saved locally and also controls the TMDb metadata language). A local MP4 library scans ux0:video/ and ux0:data/streamflix-nuvita/videos/. Local SceAvPlayer playback includes pause/resume, 10-second seeking, volume, persistent resume and external SRT/WebVTT sidecars. The optional FFmpeg-enabled VPK adds HTTPS HLS playback with selectable AAC audio tracks, selectable WebVTT/MOV_TEXT/SubRip text subtitle tracks, VOD seeking/resume and live playback controls. The public SceAvPlayer API does not expose manual audio-track selection, so that control is available on the FFmpeg HLS backend. The user has confirmed that an earlier VPK launches and works on a physical PS Vita. The bundled Outfit font replaces the default system font in the UI (with PGF fallback).

## Project goals

- Recreate the original Streamflix information architecture and user journey: home, categories, search, title details, source selection and playback.
- Preserve the original distinction between movies, TV shows, seasons, episodes, genres, people, favorites and viewing history.
- Use native PS Vita controls and a readable TV-style interface adapted to the Vita screen.
- Keep provider integrations modular so each source can be tested, enabled or disabled independently.
- Use a bounded on-device cache for artwork and metadata.
- Prefer direct, non-DRM HLS or MP4 playback through a reusable Vita playback backend, subject to real hardware validation.
- Preserve playback position and basic viewing history.
- Keep network credentials and transient tokens out of persistent logs and configuration files.

## Original Android source

The imported Streamflix Reborn project is retained in streamflix-reborn-android/ as a reference snapshot. It is not compiled into the Vita application.

Project contract: [PROJECT.md](PROJECT.md) · [ROADMAP.md](ROADMAP.md)

See:

- Release readiness gates: docs/RELEASE_READINESS.md
- IPTV public playlist presets: docs/IPTV_PRESETS.md
- Complete Streamflix Reborn provider/extractor inventory: docs/UPSTREAM_COMPATIBILITY_MATRIX.md
- Upstream source audit: docs/UPSTREAM_AUDIT.md
- Streamflix Reborn runtime behavior and Vita port specification: docs/REBORN_RUNTIME_SPEC.md
- Catalogue API and paging: docs/CATALOGUE_API.md
- UI runtime decision: docs/UI_RUNTIME_DECISION.md
- Aniwatch Vita source audit: docs/ANIWATCH_AUDIT.md
- Typography and bundled font: docs/TYPOGRAPHY.md
- Native architecture: docs/ARCHITECTURE.md
- Playback research and licensing assessment: docs/PLAYBACK_RESEARCH.md
- TMDb setup: docs/TMDB_SETUP.md
- Porting status: docs/PORTING_STATUS.md
- Secure network playback architecture and dependency review: docs/NETWORK_PLAYBACK_DECISION.md

## Platform and implementation

| Original app layer | NuVita direction |
| --- | --- |
| Kotlin / Android framework | C / VitaSDK |
| Retrofit and provider clients | Native Vita SceHttp/SceSsl transport |
| Jsoup / JSON parsing | Jansson and explicit provider adapters |
| ExoPlayer / Media3 | Reusable Vita decoder / playback backend |
| Leanback / Android TV UI | Native Vita UI, controller-first |
| Android Room persistence | Bounded files below ux0:data/streamflix-nuvita/ |

The Favorites tab stores up to 64 titles in a local JSON file under ux0:data/streamflix-nuvita/. The selected UI language is stored in ux0:data/streamflix-nuvita/language.cfg. Local video files can be placed in ux0:video/ or ux0:data/streamflix-nuvita/videos/; the library scans nested folders and currently lists MP4 files only. In the player, X pauses/resumes, left/right seek by 10 seconds, up/down adjust volume, and Circle stops playback. The initial AVPlayer frame path targets the NV12 layout observed in the audited Aniwatch Vita implementation and must be checked against real-device samples. The Providers section now follows a language → provider → status flow, with verified Italian, English, Spanish, French and German labels for audited upstream sources; remaining unknown sources stay unclassified. Provider entries are still inventory-only until a native Vita adapter exists; the Extractors inventory is no longer exposed as a top-level user tab. Film and Series tabs load TMDb discovery lists, support controller-driven page navigation (L2/R2), genre cycling (Square), open metadata details and support refresh. L1/R1 are reserved exclusively for switching between the seven main sections. Search is not a tab: START opens or closes a dedicated search overlay from any section; its controller keyboard uses D-pad + Cross, Circle deletes the last character, Square clears the query, Triangle runs the search and L2 switches between movie and TV search. The first three visible list items and the current detail page can display cached poster thumbnails. The dedicated START search overlay supports movie and TV queries with a controller keyboard and asynchronous HTTPS requests. A local API Read Access Token is required. The IPTV tab downloads public iptv-org and user-added preset playlists over verified HTTPS. Its M3U parser retains channel names, groups, logos, tvg-id/tvg-name, language, country, advertised XMLTV URL metadata and optional request headers. Channel browsing supports playlist order, A–Z, group-based ordering and a grouped presentation (up to 256 channels per playlist). XMLTV programme downloading/parsing and now/next display remain pending. The optional FFmpeg-vita build now compiles and packages a native HTTPS HLS playback path using Vita hardware H.264/AAC decoders, SceAudioOut and Vita2D presentation; it targets unencrypted, non-DRM HLS only. Both standard and FFmpeg-enabled VPK builds pass CI. Physical-console playback, synchronization, interruption recovery and live-stream validation are still required before playback can be called operational. The Reborn Pluto TV regional entries (IT/US/ES/FR/DE/MX/AR) load their region-specific third-party M3U channel catalogues in the Providers flow and remain EXPERIMENTAL. Other VOD provider adapters and server/extractor resolution are still incomplete.

## Repository layout

    streamflix-nuvita/
    ├── CMakeLists.txt
    ├── README.md
    ├── docs/
    ├── include/streamflix/
    ├── src/
    │   ├── net/
    │   ├── providers/
    │   ├── catalog/
    │   ├── playback/
    │   └── ui/
    ├── tests/test_core.c
    ├── tools/build-jansson-vita.sh
    └── streamflix-reborn-android/
        └── Original Android reference source

## Build

### Host-side core tests

Install the host Jansson development package, then run:

    sudo apt install build-essential cmake libjansson-dev
    cmake -S . -B build-tests -DSF_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
    cmake --build build-tests --parallel
    ctest --test-dir build-tests --output-on-failure

### PS Vita application

Requires a working VitaSDK installation, CMake, curl and standard build tools:

    export VITASDK=/path/to/vitasdk
    export PATH="$VITASDK/bin:$PATH"

    bash tools/build-jansson-vita.sh

    cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
    cmake --build build --parallel

The Jansson builder pins and verifies the source archive, disables PIC for the Vita static archive, and checks for relocation types that the Vita SELF converter cannot encode. The resulting VPK is written to build/streamflix_nuvita.vpk.

## TMDb configuration

The native client expects the TMDb API Read Access Token in:

    ux0:data/streamflix-nuvita/tmdb.token

Create the directory on the Vita and store only the token in that file. Never commit the token. Full instructions and the HTTPS security behavior are in docs/TMDB_SETUP.md.

The app enforces certificate, hostname, validity-period and known-CA checks, disables automatic redirects and limits response bodies. It does not fall back to insecure HTTP.

## Provider and content policy

Provider adapters are intended for sources the user is authorized to access. NuVita will not implement DRM circumvention, credential theft or access-control bypasses. Unsupported JavaScript-heavy sites, CAPTCHAs and protected streams must be reported as unsupported rather than silently treated as working.

TMDb is a metadata provider only. Pluto TV Italia is still under compatibility research. Neither is represented as a working video-stream source.

## Status

See docs/PORTING_STATUS.md for completed work, open risks and the next milestone. The change history is in [CHANGELOG.md](CHANGELOG.md).
