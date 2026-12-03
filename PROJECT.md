# Project brief — Streamflix NuVita

## Problem and purpose
Streamflix Reborn is an Android application. Its Kotlin/Android UI, networking and playback stack cannot be reused as a native PlayStation Vita application. Streamflix NuVita is a from-scratch C/VitaSDK adaptation that preserves the original browsing model where the Vita hardware and documented provider interfaces allow it.

## Scope
- Native PS Vita application shell and controller-first navigation.
- Movie and TV metadata discovery, search, details, seasons/episodes, genres and people.
- Favorites and bounded local viewing-history state.
- Modular provider adapters with explicit capabilities and unsupported-state reporting.
- HTTPS metadata requests, bounded response handling and a reusable playback boundary.
- Local artwork/metadata cache with a documented storage budget.

## Non-goals
- Compiling or embedding the Android application as part of the Vita binary; `streamflix-reborn-android/` is a reference snapshot only.
- Hosting content, supplying subscriptions or representing metadata providers as video sources.
- DRM circumvention, credential theft, access-control bypass, CAPTCHA bypass or unauthorized scraping.
- Claiming playback compatibility for sources/codecs not tested on a physical Vita.

## Users and use cases
PS Vita owners who want a native catalogue interface and who provide their own TMDb Read Access Token and authorized content sources. Typical use: browse/search metadata, inspect a title, manage favorites, select an explicitly supported source and play compatible non-DRM media when a validated backend exists.

## Target platform
- Primary: PlayStation Vita, built with VitaSDK and CMake.
- Host development: Linux build/test environment with CMake, C compiler and Jansson.
- Device firmware minimum, decoder limits and supported Vita models remain release-gate questions until tested on hardware.

## Current functionality and status
- CI builds the Vita application shell and VPK.
- Native provider contracts, TMDb HTTPS transport and movie/TV JSON parsers are present.
- Favorites are stored in a bounded local JSON file under `ux0:data/streamflix-nuvita/`.
- Search and metadata catalogue workflows are in active development; the playback backend and real source integrations are not release-ready.
- Pluto TV Italia remains research-only and must not be presented as a working stream source.

## Architecture
- `src/main.c`, `src/app.c`: application lifecycle and top-level orchestration.
- `src/ui/`: native screen and controller-first interaction.
- `src/catalog/`: metadata models, favorites and local catalogue state.
- `src/providers/`: TMDb parsing and provider capability registry.
- `src/net/`: Vita SceHttp/SceSsl transport and HTTPS URL policy.
- `include/streamflix/`: public module contracts.
- `tools/build-jansson-vita.sh`: pinned, checksum-verified Vita-safe Jansson build.
- `streamflix-reborn-android/`: upstream/reference snapshot, not compiled into NuVita.

## Dependencies and integrations
VitaSDK, CMake, Jansson, Vita2D, FreeType, PNG/JPEG, zlib and Vita system stubs for controller, filesystem, network, HTTP, SSL, display and graphics. TMDb is a metadata provider and requires a user-supplied Read Access Token. Playback depends on a compatible Vita decoder/backend and sources that the user is authorized to access.

## Security, accessibility and localization
- Accept only absolute HTTPS URLs; reject user-info, malformed authorities and invalid ports before creating a request.
- Keep TLS certificate, hostname, validity-period and known-CA checks enabled; disable automatic redirects and bound response sizes.
- Store the TMDb token only in `ux0:data/streamflix-nuvita/tmdb.token`; never commit it or write it to logs.
- Do not persist provider credentials in catalogue metadata. Report unsupported or protected streams explicitly.
- Keep navigation usable with Vita controls and maintain readable text/contrast on the Vita screen. Formal localization and accessibility review remains open.

## Verification
- Automated host tests: CMake/CTest core tests, parser fixtures, provider contracts and HTTPS URL-policy cases.
- Cross-build: VitaSDK configure, compile and VPK packaging in CI.
- Manual host review: metadata, error states, settings and cache behavior.
- Hardware: physical Vita network/TLS, controller, storage, memory, artwork and playback checks. CI/VPK output is not hardware evidence.

## Release target and risks
Next target: development VPK 0.1.x with metadata browsing/search stabilized. Stable 1.0.0 requires a tested playback backend, authorized provider integrations, bounded cache/history behavior, reproducible packaging and a physical Vita validation matrix. Main risks are decoder availability, provider changes, network/TLS behavior on supported firmware, upstream licensing and limited device memory.
