# Architecture

## Design rule

Keep the user interface, catalogue model, provider adapters, transport and playback backend independent. A provider must never own UI state, and a UI screen must never parse provider HTML directly.

## Planned layers

1. **Presentation** — controller-first screens and reusable components.
2. **Application state** — navigation, selected media, search query, playback intent and error reporting.
3. **Catalogue** — normalized media records, categories, pagination and metadata cache.
4. **Provider adapters** — one module per upstream provider, implementing a common interface.
5. **Transport** — HTTPS requests, redirects, bounded response bodies, timeouts and cancellation.
6. **Playback** — stream selection, HLS/MP4 session, subtitles, resume and player telemetry.
7. **Persistence** — bounded cache, preferences and playback history below ux0:data/streamflix-nuvita/.

## Provider contract (planned)

Each provider should expose explicit capability flags and return normalized records. Search, detail lookup and stream resolution are separate operations. Provider failures must be distinguishable (network, parse, unsupported challenge, no results, protected media).

No provider implementation should assume that arbitrary JavaScript can run on Vita. Unsupported challenge pages must fail clearly.

## Playback boundary

The application will consume a small internal playback interface rather than binding UI code to a specific decoder library. The adapter must own stream opening, state transitions, seek, pause/resume, subtitle selection and teardown. It must not claim HLS support until a real HLS path has been integrated and tested.

VitaMediaDeck is a research reference, not an assumed drop-in dependency. Its current public documentation describes a modular decoder/HTTPS family and explicitly notes that its Jellyfin path does not currently expose HLS. The precise module APIs, license obligations and compatibility must be checked before integration.

## Network and storage safeguards

- Verify HTTPS certificates; do not silently downgrade HTTPS to HTTP.
- Bound response size, redirect count and request duration.
- Never write passwords, cookies or bearer tokens to logs.
- Keep caches bounded and disposable.
- Treat provider HTML, JSON and stream URLs as untrusted input.
- Do not implement DRM circumvention or access-control bypasses.
