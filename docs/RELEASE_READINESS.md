# Release readiness gates

Target: Streamflix NuVita 1.0.0 stable

A successful cross-build is necessary but not sufficient. Every item below must have evidence before a stable release is published.

## Application and catalogue

- [x] English/Italian runtime language switch for primary navigation, control hints and common feedback (SELECT toggles language).
- [x] Persist the English/Italian choice and translate the current navigation, catalogue, provider, library, player and control screens; continue auditing new strings as features are added.

- [x] Native VitaSDK application lifecycle and VPK packaging.
- [x] TMDb HTTPS metadata transport with certificate and hostname verification in the native metadata client.
- [x] Movie/TV discovery, search, details, seasons and episodes.
- [x] Favorites persistence and bounded poster cache.
- [x] Host parser/core regression tests.
- [x] Discovery pagination and TMDb genre-list/filtered-discovery API.
- [x] Square-driven genre cycling and filtered movie/TV catalogue views.
- [ ] People/cast/crew views and full catalogue navigation.
- [ ] Total-page-aware pagination, retries, loading/empty/error states.
- [ ] Viewing history and resume persistence.

## Playback

- [ ] Integrate a backend behind `include/streamflix/playback.h`.
- [x] Add a first local-file SceAvPlayer backend with memory callbacks, audio output, pause/seek API and Vita2D frame upload.
- [ ] Cross-build and validate the SceAvPlayer backend on hardware with known-compatible MP4 H.264/AAC samples; do not treat code integration as proof of playback.
- [ ] Secure HTTPS stream transport with peer certificate-chain and hostname validation.
- [ ] Secure progressive HTTP MP4 and HLS MPEG-TS live/VOD path with explicit codec/container limits.
- [ ] Audio/video synchronization, buffering, pause, seek where supported, stop and recovery.
- [ ] Subtitles and track selection where supported.
- [ ] No DRM circumvention or access-control bypass.

Aniwatch Vita is the local MP4 / SceAvPlayer lifecycle reference; its audited public release does not provide online episode streaming. VitaIPTV is the HLS/TS technical reference, but its current `src/curlio.c` configures mbedTLS with `MBEDTLS_SSL_VERIFY_NONE`. Its transport must not be reused unchanged. The current upstream README also excludes encrypted HLS and fMP4 HLS. See [PLAYBACK_RESEARCH.md](PLAYBACK_RESEARCH.md).

## Lua presentation migration

- [x] Load a bundled Lua 5.4 presentation module from the VPK with restricted standard libraries.
- [x] Pass selected normalized media fields and selected provider descriptor fields through the native snapshot bridge.
- [x] Add a native logo texture bridge and Lua startup splash with text fallback.
- [x] Reuse the existing bounded poster JPEG cache from Lua presentation.
- [ ] Complete all screen parity, action dispatch, provider/language/category flows and identity-keyed scrolling artwork cache.
- [ ] Profile UI frame time and memory on physical Vita OLED; validate Italian/English clipping and focus states.

## Packaging and presentation

The user has confirmed that an earlier VPK runs correctly on their physical PS Vita. The 0.2.0 development VPK has now passed the exact-revision CI build; its new player, font readability and playback behavior still require on-device checks.

- [x] CI-generated VPK artifact.
- [x] Bundle Outfit UI typeface and its OFL license.
- [ ] Final icon0 and LiveArea assets.
- [x] Versioned 0.2.0 development changelog and installation instructions.
- [ ] Publish a signed-off stable release with final checksums and installation/upgrade instructions.
- [ ] Third-party notices and license audit for every included component.
- [ ] Privacy/security documentation and token setup walkthrough.
- [ ] Reproducible clean build from documented dependencies.

## Physical PS Vita validation

Required on at least one real Vita 1000 and one Vita 2000, with model/firmware recorded:

- [x] Install and launch an earlier VPK (user-confirmed on physical PS Vita).
- [ ] Install and launch the 0.2.0 development VPK; confirm Outfit readability and language persistence.
- [ ] Record model/firmware, exit/relaunch and repeat-startup behavior.
- [ ] Controller navigation, all tabs, keyboard and screen readability.
- [ ] Wi-Fi connectivity, certificate validation, TMDb token handling and API failures.
- [ ] Poster download, cache limits, corrupt/missing artwork behavior.
- [ ] Favorites/history persistence, corrupt-file recovery and storage-full behavior.
- [ ] Authorized HLS and MP4 playback, buffering, audio sync, controls and error recovery.
- [ ] Memory pressure, long playback, suspend/resume and repeated open/close cycles.

## Release policy

- Development VPKs may be published with an explicit experimental label and known limitations.
- Beta requires at least one playback path to work on real hardware.
- Stable 1.0.0 requires all mandatory gates above to be complete and independently reviewed.
- Never describe an untested stream, provider, codec, Vita model or firmware as supported.
