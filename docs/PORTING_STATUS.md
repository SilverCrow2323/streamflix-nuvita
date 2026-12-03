# Porting status

Last updated: 2026-12-02

Aniwatch Vita source audit: [docs/ANIWATCH_AUDIT.md](ANIWATCH_AUDIT.md). NuVita's first player milestone is now explicitly local MP4/SceAvPlayer before network streaming.

## Milestone 0 — native application shell and packaging

- [x] Add an English/Italian runtime language catalogue and translated home, search, catalogue, provider, library and player controls.
- [x] Add SELECT language toggle, Italian first-run default and persistent preference in ux0:data/streamflix-nuvita/language.cfg.
- [x] Switch TMDb search, discovery, genres, details, seasons and episodes between it-IT and en-US with the selected UI language.
- [x] Add local MP4 library scanning for ux0:video/ and ux0:data/streamflix-nuvita/videos/, including nested folders.
- [x] Connect local library selection to SceAvPlayer, with Vita2D frame rendering, audio output, pause/resume, 10-second seek, volume and stop controls.
- [x] Add bilingual local library/player UI and visible local-file open errors.
- [ ] Verify NV12 frame layout, audio sync, supported MP4 profile and repeated teardown on physical PS Vita hardware.

- [x] Establish project identity and repository documentation.
- [x] Add VitaSDK/CMake application target and select the Vita toolchain before project initialization.
- [x] Add native application entry point and vita2d lifecycle.
- [x] Add controller-driven home-screen shell and provider directory.
- [x] Add clean START-button exit and PGF fallback lifecycle.
- [x] Bundle Outfit typography with a system-PGF fallback and package its OFL license in the VPK.
- [x] Add EBOOT/SELF and VPK generation targets.
- [x] Produce successful VitaSDK cross-build and VPK artifacts in GitHub Actions.
- [ ] Add final icon and LiveArea artwork.
- [x] User-confirmed: install and launch an earlier VPK on a physical PS Vita.
- [x] Build VPK 0.2.0 development candidate on the exact code revision with host tests and VitaSDK CI.
- [ ] Install VPK 0.2.0 on hardware and validate Outfit font, language persistence and local playback.
- [ ] Record model/firmware and complete the remaining device checks (exit/relaunch, networking, cache and persistence).

## Milestone 1 — upstream parity audit and native contracts

- [x] Import the original Android source into streamflix-reborn-android/ on the import-originals branch.
- [x] Inventory the Android TV/mobile split, screens, data model, persistence and playback stack.
- [x] Record the upstream provider contract and extractor separation.
- [x] Add a normalized native media model.
- [x] Add provider descriptors, capability flags, statuses and bounded adapter callbacks.
- [x] Add research entries for TMDb metadata and Pluto TV Italia live-TV investigation.
- [x] Document unsupported Android-specific and browser-dependent components.

## Milestone 2 — build reliability and native core verification

- [x] Separate host-side core tests from the VitaSDK cross-build.
- [x] Add active CTest checks for catalogue bounds and provider registry behavior.
- [x] Add host tests for TMDb movie and TV JSON parsing, capacity handling and malformed payloads.
- [x] Correct VitaSDK compiler selection, libvita2d PGF functions and required system stub libraries.
- [x] Add VPK packaging to the VitaSDK build.
- [x] Build a pinned non-PIC Jansson archive to avoid Vita SELF-incompatible relocations.
- [x] Verify the Vita executable and VPK artifact in GitHub Actions.

## Milestone 3 — metadata transport and TMDb client

- [x] Add native SceNet/SceHttp/SceSsl lifecycle.
- [x] Add finite request timeouts and bounded 128 KiB response buffers.
- [x] Explicitly enable server certificate, hostname, certificate date and known-CA checks.
- [x] Disable automatic redirects to avoid forwarding bearer credentials.
- [x] Add local TMDb Bearer token file support without embedding secrets.
- [x] Add TMDb movie and TV search request functions.
- [x] Parse movie and TV search/discover results and detail payloads into normalized media records.
- [x] Add popularity-sorted Film and Series catalogue lists.
- [x] Add movie and TV metadata detail views with synopsis.
- [x] Connect the search client to the Vita controller keyboard UI.
- [x] Run TMDb requests on a worker thread to keep the interface responsive.
- [x] Add a fixed four-slot poster cache and JPEG rendering for visible list/detail entries.
- [x] Add local favorites with a 64-item limit, JSON persistence and add/remove controls.
- [x] Add TV season and episode parsing, API calls and controller navigation.
- [x] Add bounded parsing and localized retrieval of TMDb movie/TV genre lists.
- [x] Add genre-filtered TMDb movie/TV discovery API.
- [x] Add controller-driven page navigation for movie and TV discovery (pages 1–500; empty pages are reported by TMDb).
- [x] Add SQUARE-driven genre cycling and filtered movie/TV catalogue views.
- [ ] Validate HTTPS and API requests on physical PS Vita hardware.

## Milestone 4 — playback

- [x] Add a host-testable NV12/NV21 to RGBA8888 frame conversion primitive with explicit pitch/alignment inputs and regression coverage.
- [x] Add the first Vita-only SceAvPlayer backend: local-file open/stop, aligned frame-memory callbacks, NV12-to-Vita2D texture upload, audio worker, pause, seek and status reporting.
- [x] Cross-build the AVPlayer backend and include it in the VPK.
- [ ] Validate AVPlayer module loading, frame layout, audio synchronization and repeated teardown on physical hardware before marking playback operational.

- [x] Define a provider-independent playback backend contract.
- [x] Audit candidate player repositories and record license/security constraints.
- [x] Vendor isolated MIT HLS, MPEG-TS demux and VOD parser modules with upstream notices.
- [x] Add host regression cases for HLS master/media parsing and MP4/TS container probing.
- [x] Correct escaped-newline HLS fixtures and the genre parser's empty-string check after CI exposed both issues; the current exact code revision now passes host tests and VitaSDK packaging.
- [ ] Isolate the MIT VitaIPTV HLS/TS/VOD modules behind the NuVita playback contract.
- [ ] Replace or harden its unverified TLS transport before any HTTPS playback.
- [ ] Confirm HLS playlist, variant, segment, byte-range and redirect behavior.
- [x] Integrate the first local MP4/SceAvPlayer path and controller player screen (hardware validation pending).
- [ ] Integrate secure HTTP progressive MP4 and HLS MPEG-TS paths.
- [x] Add local SRT/WebVTT sidecar subtitle parsing, overlay rendering and hashed resume persistence.
- [x] Add HLS AAC audio-rendition switching, WebVTT/MOV_TEXT/SubRip subtitle selection/rendering and VOD resume persistence.
- [ ] Validate subtitle timing, track switching, resume and A/V synchronization on physical PS Vita hardware.
- [ ] Validate on physical hardware with representative authorized streams.

## Milestone 5 — IPTV presets and Reborn source inventory

- [x] Inventory every configured Streamflix Reborn provider instance (71 configurations) and extractor instance (111 configurations, including nested variants).
- [x] Register all 71 provider configurations in the native directory, preserving language variants and movie/TV capability metadata.
- [x] Register all 111 upstream extractor configurations in a separate native inventory, including nested extractor variants.
- [x] Add controller-driven Provider and Extractor directory screens with explicit PLANNED/RESEARCH states; none is falsely marked operational.
- [x] Add a complete compatibility matrix separating provider catalogues from server extractors.
- [x] Add a native IPTV preset registry backed by public iptv-org playlist indexes.
- [x] Add worldwide, country, Italy, category, language and region preset groups.
- [x] Add a controller-driven IPTV preset directory screen with English/Italian labels.
- [x] Add host regression coverage for preset lookup and bounds.
- [ ] Implement bounded remote M3U download/import with secure URL policy, timeouts, redirects and cache limits.
- [ ] Parse M3U channel metadata into normalized live-channel records.
- [ ] Add channel search, categories, favorites and optional XMLTV/EPG integration.
- [ ] Port providers and extractors individually after source, license, protocol and access-control review; no upstream Android resolver is assumed to work on Vita.
- [ ] Connect only validated non-DRM MP4/HLS sources to the Vita playback backend.

## Known technical risks

- Android/Kotlin UI, Room, Retrofit and ExoPlayer cannot be transplanted directly.
- The user has confirmed that an earlier VPK installs, launches and works on their physical PS Vita; the new 0.2.0 development VPK still requires installation and media-playback tests.
- The Vita system certificate store may reject current HTTPS chains on an unupdated firmware environment; certificate verification must remain enabled.
- Network HLS is integrated in the optional FFmpeg-enabled VPK; hardware decoder behavior, audio/video synchronization, live refresh, subtitle timing, track switching, resume and repeated teardown still require real-device validation.
- DRM-protected media and access-control bypasses are out of scope.
- Provider markup and availability can change without notice.
- The imported Android Gradle configuration expects a local local.properties file; API keys and private values must remain local and must not be committed.

## Verification record

- GitHub Actions run 46957723149 passed on exact branch head 2d2ac6e7583551d34eb26db4a9b8e0f4fbb1e1fb: host core/localization tests, VitaSDK cross-compilation, ELF padding, SELF/VPK packaging and artifact upload.
- The new NV12/NV21 conversion helper passed a standalone GCC build with `-Wall -Wextra -Wpedantic -Werror` and AddressSanitizer/UndefinedBehaviorSanitizer; this does not replace the full CMake/CTest and VitaSDK workflow.
- The 0.2.0 development VPK includes Outfit, bilingual UI, local MP4 library and SceAvPlayer backend; exact-revision CI packaging succeeded. Physical playback remains unverified.
- The user has confirmed installation, launch and normal operation of the previous VPK on a physical PS Vita. The new Outfit-font VPK still needs a fresh install/readability check.
- TMDb search is connected to the UI, but live API behavior still requires a physical-console test.
- Pluto TV Italia remains research-only; no live provider is active.
- A local MP4 SceAvPlayer backend and controller-driven playback screen are integrated. No remote stream resolver is implemented. Portable HLS/TS/VOD parser modules are vendored and host-test cases are added, but they are not linked into the Vita executable. Genre list retrieval, filtered discovery APIs and SQUARE-driven genre cycling are implemented. People/cast/crew navigation remains open. Movie/TV discovery now supports controller-driven page navigation; the current UI does not yet expose TMDb's total-page count. Poster caching is limited to four replaceable slots.


## 2026-12-02 — HTTPS transport preflight

- [x] Add a host-testable HTTPS URL policy and enforce it before any Vita networking request is created.
- [x] Cover HTTP downgrade, missing host, user-info, whitespace, malformed DNS labels, invalid ports and valid IPv6 authority forms.
- [ ] Verify actual SceHttp/SceSsl behavior, CA store and Wi-Fi requests on a physical PS Vita; host URL tests do not establish device TLS readiness.


## Milestone 6 — Reborn-style provider navigation (2026-12-02)

- [x] Remove the standalone Extractors top-level tab; extractor inventory remains an internal development resource.
- [x] Replace the flat provider inventory screen with language → provider → provider status navigation.
- [x] Filter provider instances by their declared language and preserve separate language variants.
- [x] Add English/Italian labels and controller navigation for the new provider flow.
- [x] Explicitly distinguish inventoried providers from implemented Vita adapters; do not substitute TMDb results for provider catalogues.
- [ ] Replace provisional/unknown upstream language tags with verified values from each provider implementation.
- [ ] Add the native provider runtime (HTTP/session, parser, provider home/catalogue/search/details/episodes/server operations).
- [ ] Port and validate at least one complete provider end-to-end before enabling catalogue navigation.
- [ ] Add internal extractor resolution from provider server candidates to normalized stream descriptors.
- [ ] Connect only supported, authorized, non-DRM stream formats to a network-capable Vita player backend.

The language-first screen is a navigation milestone, not a finished provider runtime. The current provider descriptors still have no native catalogue adapters; selecting one reports this state instead of showing invented content. A release must not be called feature-complete until the remaining adapter, extractor, network-player and physical-device gates above pass.


## Milestone 7 — Remote IPTV preset catalogues (2026-12-02)

- [x] Add a bounded M3U parser with channel name, stream URL, logo, group, User-Agent and referrer extraction.
- [x] Reject non-HTTP(S) stream targets and malformed URL authorities.
- [x] Add host-side parser tests for metadata, EXT-VLC options, invalid schemes and capacity limits.
- [x] Add verified-HTTPS remote preset loading with a 2 MiB response bound.
- [x] Load playlists on a worker thread and expose the parsed channel catalogue in the IPTV screen.
- [x] Keep the selected channel URL visible for inspection.
- [ ] Add robust pagination for playlists larger than the current 96-channel UI window.
- [x] Implement and cross-build the optional FFmpeg-vita HTTPS HLS playback backend; the standard SceAvPlayer path remains local-file only.
- [ ] Validate playlist availability, stream rights and playback on physical Vita hardware.

The IPTV preset workflow now downloads and parses actual public M3U channel listings rather than only showing preset URLs. Channel playback is now connected to the optional FFmpeg HLS player for supported unencrypted H.264/AAC streams. CI compilation passed; physical-console playback and public playlist availability/rights still require verification.


## Milestone 8 — Verified provider language metadata (2026-12-02)

- [x] Correct language declarations for Fanpelis (es), Serien Stream (de), Anime World (it), Wiflix (fr), Cuevana EU (es), CB01 (it), IPTV-Org (en), and Pluto TV regional instances (it/en/es/fr/de) against the bundled Kotlin implementations.
- [x] Expand the language selector to Italian, English, Spanish, French, German and unclassified sources.
- [x] Add host-side assertions for selected upstream language declarations.
- [ ] Audit every remaining provider instance; unverified entries intentionally remain unclassified.
- [ ] Port provider catalogue adapters and connect them to the new navigation.


## Milestone 9 — First provider-native live catalogues

- [x] Reuse the audited Reborn Pluto TV regional M3U source mapping for IT, US, ES, FR, DE, MX and AR.
- [x] Load each region's own playlist through the bounded verified-HTTPS M3U loader.
- [x] Connect the regional Pluto entries to the Providers flow: language → Pluto region → live channel catalogue.
- [x] Mark these entries EXPERIMENTAL rather than AVAILABLE because physical-console playback has not yet been validated.
- [x] Keep direct stream URLs and optional request headers in bounded channel records.
- [x] Implement and compile the optional native HTTPS HLS playback backend for supported non-DRM H.264/AAC streams. Remote MP4 playback is not claimed.
- [ ] Add catalogue paging beyond the first 256 channels.
- [ ] Verify the third-party playlist source's availability and content rights before any public release.
- [ ] Validate each regional catalogue and playback on physical PS Vita hardware.

This is the first provider-specific catalogue path connected to the Providers navigation. It follows the playlist-backed implementation in the bundled Reborn Pluto TV adapters. The playlist generator is third-party, not an official Pluto TV API. The provider remains EXPERIMENTAL and does not claim that its stream URLs can currently be played by NuVita.


## Milestone 10 — Secure network-player foundation

- [x] Compare Vita network-player implementations and document license/security constraints.
- [x] Select an LGPL-only FFmpeg-vita route rather than importing GPL-3.0 player code or TLS-verification-disabled transport.
- [x] Pin FFmpeg-vita source revision `3736b0c78da9553b2098dbb0ade0a2e0ddd1753f`.
- [x] Add a reproducible VitaSDK cross-build script with network protocols disabled and only HLS/TS/MP4/Matroska demuxers plus H.264/AAC hardware decoders enabled.
- [x] Add a separate CI workflow to compile and archive the LGPL-only FFmpeg-vita libraries.
- [x] Add a bounded sequential HTTPS stream reader using the app's authenticated SceHttp/TLS setup, with optional validated request headers.
- [x] Add FFmpeg custom AVIO callbacks for root playlists and nested HLS resources, with credential headers restricted to the original HTTPS origin.
- [x] Add a codec compatibility probe for HLS sources (H.264/AAC only, bounded Vita video dimensions).
- [x] Implement the asynchronous HLS playback path and wire Cross/Back controls from IPTV and regional provider channel catalogues. The FFmpeg-enabled VitaSDK build passes; physical Vita playback tests remain pending.
- [x] Pass the FFmpeg-vita CI build and verify the actual H.264/AAC decoder, HLS and MPEG-TS configuration (run 46995702465).
- [x] Integrate the libraries with NuVita's verified SceHttp custom I/O and compile the FFmpeg-enabled NuVita VPK.
- [x] Implement HLS demux/decode/audio/presentation in the asynchronous player and compile it for VitaSDK.
- [ ] Validate actual HLS playback, audio/video synchronization, live refresh, cancellation and recovery on physical PS Vita hardware.

The FFmpeg-enabled build now links the LGPL-only FFmpeg-vita libraries into NuVita and packages a separate VPK. It is a compiled implementation, not yet a hardware-verified release: physical-device playback and recovery tests remain open.


## Milestone 11 — Readable UI and controller navigation (2026-12-03)

- [x] Remove Search from the main tab row and expose it as a START-key overlay available from every section.
- [x] Reserve L1/R1 exclusively for switching the seven main sections.
- [x] Move catalogue pagination to L2/R2 and search media-type switching to L2.
- [x] Add explicit search-overlay controls and English/Italian translations.
- [x] Increase text weight with a one-pixel overprint and brighten muted UI text for stronger contrast.
- [x] Rebuild the standard VitaSDK VPK and run host-side tests successfully (run 46995702475).
- [x] Rebuild the FFmpeg-enabled VPK successfully (run 46995702465).
- [ ] Confirm the updated font weight, layout and controller behavior on physical PS Vita hardware.


## Player completion candidate — 2026-12-03

- [x] Add HLS audio-track selection for compatible AAC renditions.
- [x] Add embedded text subtitle selection (WebVTT, MOV_TEXT, SubRip) with an OFF state and overlay rendering.
- [x] Add five-second periodic VOD resume saves, resume-on-open, completion cleanup and live-stream exclusion.
- [x] Add player track state and Square/Triangle controller controls.
- [ ] Pass the updated standard VitaSDK workflow.
- [ ] Pass the updated LGPL FFmpeg-vita build and FFmpeg-enabled VPK packaging workflow.
- [ ] Validate the FFmpeg-enabled VPK on a physical PS Vita 1000 OLED.
- [ ] Validate representative authorized HTTPS HLS VOD and live streams, audio/video sync, subtitles, interruption recovery and repeated stop/reopen cycles.


## 2026-12-03 — IPTV playlist metadata and browsing

- [x] Extend the M3U model with tvg-id, tvg-name, tvg-language and tvg-country.
- [x] Extract playlist-level url-tvg/x-tvg-url and per-channel tvg-url metadata, validating that advertised EPG sources are absolute HTTP(S) URLs.
- [x] Preserve source order so the UI can return to the original playlist ordering after sorting.
- [x] Add channel ordering modes: playlist order, A–Z and group/A–Z.
- [x] Add a grouped browsing mode, with channels sorted into their M3U group-title sections.
- [x] Add the user-supplied Italy — InTheMix playlist URL as a clearly attributed third-party preset.
- [ ] Download and cache XMLTV safely with bounded response sizes and refresh controls.
- [ ] Parse XMLTV channel/programme records and match primarily by tvg-id.
- [ ] Show current/next programme information in the channel detail panel after real playlist/EPG validation.
- [ ] Review and package Vita-specific icon/LiveArea artwork. The root assets directory currently contains only the Outfit font and its licence; Android reference assets are not Vita-ready artwork.
