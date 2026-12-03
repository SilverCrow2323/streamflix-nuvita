# Streamflix Reborn Runtime — Behavioral Audit and Vita Port Specification

This document records behavior verified in the Reborn source snapshot bundled under `streamflix-reborn-android/`. It is an implementation specification for NuVita, not a claim that the corresponding Vita adapters already exist.

## 1. The actual Reborn model

Reborn is not a static catalogue of provider names. Each provider is an executable adapter implementing the `Provider` contract. The provider owns its language, base URL, branding, catalogue navigation, search, details, and server discovery.

The observed contract includes:

- `language`, `name`, `logo`, `baseUrl`
- `getHome()` — provider-native home categories
- `search(query, page)`
- `getMovies(page)` and `getTvShows(page)`
- `getMovie(id)` and `getTvShow(id)`
- `getEpisodesBySeason(seasonId)`
- `getGenre(id, page)` and `getPeople(id, page)`
- `getServers(id, videoType)`
- `getVideo(server)`

The provider support map separately declares whether a source supports movies and/or TV shows. It is not safe to infer support from a provider's name.

### Runtime sequence

1. User chooses a content language.
2. App filters provider instances by their declared language. A provider can have multiple instances, such as StreamingCommunity in Italian and English, or Vavoo in several languages.
3. User chooses one provider instance.
4. App calls that provider's own home/categories. Selecting a category or section calls the provider's corresponding catalogue method. Search is performed against the provider, not against TMDb.
5. Selecting an item loads provider-native details. For a TV show, the app requests seasons/episodes through that provider.
6. Selecting a movie or episode requests that item's server list from the provider.
7. User chooses a server. The provider resolves the server page/link to a video descriptor or passes it to the extractor pipeline.
8. The extractor resolver matches the server URL against known extractor domains/aliases/rotating-domain rules, then extracts a normalized video source, headers, subtitles, and playback flags.
9. The player consumes that normalized descriptor. Provider metadata and playback extraction remain separate concerns.

## 2. Extractor behavior

The Reborn `Extractor` abstraction exposes a name, primary domain, optional alias domains, optional rotating-domain patterns, and an `extract(link)` operation. The resolver first normalizes the URL, then attempts primary-domain and alias matching, fallback domain matching, rotating-domain patterns, and finally a server-name match.

The bundled snapshot also contains a special redirect-bridge path before normal extractor matching. This is an implementation detail, not a user-facing navigation destination.

**NuVita rule:** extractors are an internal resolver service. They must never appear as a standalone top-level tab. The user sees the provider's server choices; NuVita selects the appropriate supported resolver behind the scenes.

## 3. What the current NuVita implementation does not yet replicate

The current native C implementation has a TMDb metadata/discovery client and a provider inventory. The provider descriptors are mostly marked `PLANNED`; their capability bits are inventory hints, not working operations. The current provider screen lists all descriptors in one flat list. It does not yet perform the language → provider → provider-native home/catalogue sequence.

The current top-level navigation also exposes an Extractors directory. This is unlike Reborn and must be removed.

The current TMDb search/discovery flow must remain separate from provider-native catalogue browsing. TMDb can enrich a provider item with artwork or external metadata when identifiers are available, but it must not fabricate a provider's home, categories, search results, server list, or stream.

## 4. Vita-native architecture

The native public adapter contract in `include/streamflix/provider.h` now models the complete provider-side operation sequence: home, movies, TV shows, category pages, search, details, seasons, episodes, server candidates and provider-specific video resolution. The separate extractor contract accepts a selected server URL and returns a normalized `SfStream`. Callbacks use caller-owned bounded buffers.

These are interfaces, not proof of working adapters. At present, the registry is still inventory-only and the provider navigation explicitly reports that the native adapter is missing. Do not mark a provider AVAILABLE until its callbacks are connected to real transport/parser code and pass end-to-end checks.

## 5. Vita-native implementation constraints\n
Keep the native C/Vita2D application. Do not attempt to run Android/Kotlin code on Vita. Port provider behavior into bounded, testable C adapters.

Recommended layers:

- **Provider registry:** provider ID, display name, exact language, source type, supported media types, implementation state, adapter pointer.
- **Provider adapter:** native callbacks corresponding to home, search, movies, TV shows, details, seasons/episodes, categories/genres, and servers.
- **HTTP/session layer:** bounded requests and responses, per-provider headers/cookies, redirect policy, timeouts, TLS validation, and provider-specific session state.
- **Parser layer:** provider-specific HTML/JSON parsing into shared NuVita media/category/server structures.
- **Server resolver:** internal extractor registry keyed by normalized host, aliases, and explicitly supported URL patterns.
- **Playback descriptor:** source URL, MIME/container, headers, subtitles, and stream flags. Unsupported stream types must fail clearly rather than being sent to the local MP4 player.
- **UI state machine:** language selection → provider selection → provider home → category/catalogue/search → details → seasons/episodes → server selection → playback.
- **Persistence:** last language/provider, favorites, watch history, and per-provider preferences.

All callbacks must be asynchronous from the UI's perspective, use bounded buffers, report pagination, and expose explicit errors. No adapter is marked available until its live requests, parser fixtures, and end-to-end server resolution pass tests.

## 6. Porting constraints and acceptance criteria

PS Vita is not Android: there is no Android WebView, Cronet, Retrofit, Jsoup, Kotlin coroutine runtime, or ExoPlayer. Providers that depend on interactive browser challenges, WebView cookie acquisition, JavaScript execution, DRM, or unsupported adaptive-stream behavior cannot be treated as direct ports. They require a separate feasibility review and must not be advertised as working merely because their Kotlin source exists.

A provider adapter is accepted only when all of the following pass:

1. Correct language and provider identity are shown.
2. Home/categories are fetched from the provider itself.
3. Search and pagination return provider-native results.
4. Details and (where supported) seasons/episodes resolve correctly.
5. Server selection returns real provider server entries.
6. Only a supported extractor is invoked for a selected server.
7. The resulting stream descriptor is compatible with the Vita playback backend.
8. Network, parse, empty-catalogue, unsupported-stream, and timeout errors are handled without UI hangs.
9. Host-side parser tests use saved fixtures; live tests are clearly separated from deterministic tests.
10. The feature is tested on Vita hardware before being described as hardware-verified.

## 7. Implementation order

1. Replace the flat provider directory with language selection and language-filtered provider selection.
2. Remove the Extractors top-level tab; keep resolver details internal.
3. Replace the inventory-only provider structure with a real adapter contract and explicit per-adapter status.
4. Port one provider end-to-end only after reviewing its implementation and confirming the Vita network/parser/player requirements.
5. Add additional providers incrementally, reusing shared HTTP/session and media models where appropriate.
6. Connect provider server results to the internal resolver and the player only for stream formats the Vita backend can actually decode.
7. Keep IPTV as its own section and workflow.

## 8. Source snapshot and provenance

The bundled source snapshot identifies Streamflix Reborn as an independent continuation of the original Streamflix project and declares Apache-2.0 licensing. The snapshot's README points to the Reborn project at `streamflix-reborn2/streamflix`. The current upstream GitHub repository was not retrievable through the connected GitHub service during this audit, so the findings above are grounded in the source snapshot bundled in this repository. Re-check upstream before implementing provider-specific behavior because domains, APIs, and extractors change frequently.

