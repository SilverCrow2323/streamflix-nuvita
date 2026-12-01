# Architecture

## Design rule

Keep the user interface, application state, normalized media model, provider adapters, transport, persistence and playback backend independent. A provider must never own UI state, and a UI screen must never parse provider HTML directly.

The imported Android project is a behavioral reference in `streamflix-reborn-android/`; it is not a dependency of the Vita executable. See [UPSTREAM_AUDIT.md](UPSTREAM_AUDIT.md) for the source-backed feature inventory.

## Layers

1. **Presentation** — controller-first screens and reusable components.
2. **Application state** — navigation, selected media, search query, playback intent and error reporting.
3. **Catalogue** — normalized media records, categories, pagination and metadata cache.
4. **Provider adapters** — one module per approved source, implementing the common C contract in `include/streamflix/provider.h`.
5. **Transport** — HTTPS requests, redirects, bounded response bodies, timeouts and cancellation.
6. **Playback** — stream selection, MP4/HLS session where supported, subtitles, resume and player telemetry.
7. **Persistence** — bounded cache, preferences and playback history below `ux0:data/streamflix-nuvita/`.

## Normalized data model

`media.h` defines bounded, fixed-size records for movies, TV shows, episodes and live channels. The model stores provider identity separately from media identity so records from different providers cannot silently collide.

The initial media model intentionally avoids Android Room types, Kotlin classes, dynamic allocation and Android-specific parcel formats. Ratings use a compact tenths-of-ten integer representation; absent values remain zero until the UI gains explicit availability flags.

## Provider contract

The native provider contract separates metadata from source capabilities. Each descriptor declares:

- Stable provider ID, display name and language.
- Provider kind: metadata, catalogue, live TV or on-demand.
- Status: planned, experimental, available or unsupported.
- Explicit capabilities such as search, details, movies, TV shows, live channels, stream resolution and subtitles.

Adapter callbacks use caller-owned output buffers and return explicit result codes. They must report the number of records written, respect capacity, avoid unbounded allocation and never log credentials.

The registry currently contains two **planned research targets**, not working adapters:

- TMDb for metadata and discovery only.
- Pluto TV Italia for a separate live-TV compatibility investigation.

No network request is performed by the registry. Provider status must not be changed to available until a real adapter is implemented and tested.

## Playback boundary

The application will consume a small internal playback interface rather than binding UI code to a specific decoder library. The adapter must own stream opening, state transitions, seek, pause/resume, subtitle selection and teardown. It must not claim HLS support until a real HLS path has been integrated and tested.

The upstream Android app uses Media3/ExoPlayer, including HLS and DASH modules. Those Android libraries cannot be linked into the native Vita application. VitaMediaDeck is a research reference, not an assumed drop-in dependency; its precise module APIs, license obligations and format support must be checked before integration.

## Network and storage safeguards

- Verify HTTPS certificates; do not silently downgrade HTTPS to HTTP.
- Bound response size, redirect count and request duration.
- Never write passwords, cookies, API keys or bearer tokens to logs.
- Keep caches bounded and disposable.
- Treat provider HTML, JSON and stream URLs as untrusted input.
- Do not implement DRM circumvention or access-control bypasses.
- Report unsupported JavaScript challenges, CAPTCHAs and protected streams clearly.
