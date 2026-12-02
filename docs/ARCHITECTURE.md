# Architecture

## Design rule

Keep the user interface, application state, normalized media model, provider adapters, transport, persistence and playback backend independent. A provider must never own UI state, and a UI screen must never parse provider HTML directly.

The imported Android project is a behavioral reference in streamflix-reborn-android/; it is not a dependency of the Vita executable. See UPSTREAM_AUDIT.md for the source-backed feature inventory.

## Layers

1. **Presentation** — controller-first screens and reusable components.
2. **Application state** — navigation, selected media, search query, playback intent and error reporting.
3. **Catalogue** — normalized media records, categories, pagination and metadata cache.
4. **Provider adapters** — one module per approved source, implementing the common C contract in include/streamflix/provider.h.
5. **Transport** — native SceHttp/SceSsl HTTPS, bounded response bodies and explicit timeouts.
6. **Playback** — stream selection, MP4/HLS session where supported, subtitles, resume and player telemetry.
7. **Persistence** — favorites, bounded image cache, preferences and future playback history below ux0:data/streamflix-nuvita/.

## Normalized data model

media.h defines bounded, fixed-size records for movies, TV shows, episodes and live channels. The model stores provider identity separately from media identity so records from different providers cannot silently collide.

The initial media model intentionally avoids Android Room types, Kotlin classes, dynamic allocation and Android-specific parcel formats. Ratings use a compact tenths-of-ten integer representation; absent values remain zero.

## Provider contract

The native provider contract separates metadata from source capabilities. Each descriptor declares:

- Stable provider ID, display name and language.
- Provider kind: metadata, catalogue, live TV or on-demand.
- Status: planned, experimental, available or unsupported.
- Explicit capabilities such as search, details, movies, TV shows, live channels, stream resolution and subtitles.

Adapter callbacks use caller-owned output buffers and return explicit result codes. They must report the number of records written, respect capacity, avoid unbounded allocation and never log credentials.

The registry currently contains two research entries:

- **TMDb** — metadata and discovery. Its native HTTPS client and movie/TV JSON parsers are implemented; the search UI is not connected yet.
- **Pluto TV Italia** — live-TV compatibility research only. No adapter is implemented.

The registry descriptors remain **planned** until a complete adapter is available and tested. A parser or API client alone does not make the provider available.

## TMDb client

The TMDb module reads the API Read Access Token from ux0:data/streamflix-nuvita/tmdb.token. The token is sent only in the HTTPS Authorization header and is not logged or committed.

The native transport:

- Initializes SceNet, SceHttp and SceSsl lazily.
- Uses finite DNS, connect, send and receive timeouts.
- Enforces server certificate, hostname, validity-period and known-CA verification.
- Disables automatic redirects to prevent forwarding credentials to a different host.
- Caps response bodies at 128 KiB.
- Returns explicit unauthorized, network, parse and capacity errors.

The favorites module stores up to 64 normalized media records in a local JSON file, writes through a temporary file with backup/rollback behavior, and restores the list at startup. The JSON parser maps movie and TV search/discover payloads and individual detail responses into bounded SfMediaItem records. Film and Series tabs use discover endpoints for popularity-sorted lists; the Search tab uses the search endpoints; selecting a list item fetches its detail record. A fixed four-slot poster cache stores three list thumbnails and one detail poster, preventing unbounded image accumulation. The TV detail flow now retrieves seasons and season episode lists through the TMDb TV detail and season endpoints. Episodes are metadata-only and are not yet connected to stream resolution or playback. Genre filters and category rows remain unimplemented. See TMDB_SETUP.md.

## Playback boundary

The application consumes the backend contract in include/streamflix/playback.h rather than binding UI code to a specific decoder library. The contract is defined but no backend is integrated yet. The adapter must own stream opening, state transitions, seek, pause/resume, subtitle selection and teardown. It must not claim HLS support until a real HLS path has been integrated and tested.

The upstream Android app uses Media3/ExoPlayer, including HLS and DASH modules. Those Android libraries cannot be linked into the native Vita application. VitaMediaDeck is GPL-3.0 and remains a technical reference only. The MIT-licensed VitaIPTV media stack is the current integration candidate, but its custom TLS transport disables certificate verification and must not be reused unchanged. See PLAYBACK_RESEARCH.md for the licensing and security assessment.

## Network and storage safeguards

- Never downgrade HTTPS to HTTP.
- Bound response size, redirect behavior and request duration.
- Never write passwords, cookies, API keys or bearer tokens to logs.
- Keep caches bounded and disposable.
- Treat provider HTML, JSON and stream URLs as untrusted input.
- Do not implement DRM circumvention or access-control bypasses.
- Report unsupported JavaScript challenges, CAPTCHAs and protected streams clearly.
