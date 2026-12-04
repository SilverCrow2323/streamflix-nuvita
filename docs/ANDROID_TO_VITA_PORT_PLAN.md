# Android to PS Vita port plan

Target: Streamflix NuVita (SilverCrow2323/streamflix-nuvita)

Reference inputs:
- Imported Android/Kotlin project: streamflix-reborn-android/
- Dropbox provider source archive: /streamflix-main_app-src-main-java-com-streamflixreborn-streamflix-providers.zip
- Dropbox extractor source archive: /streamflix-main_app-src-main-java-com-streamflixreborn-streamflix-extractors.zip
- Dropbox full Android project: /streamflix-main.zip (8.56 MiB; still needs a split or another inspection route because Dropbox text extraction has a 5 MiB limit)

## Porting principle

This is a native port of Streamflix Reborn behavior to PS Vita, not an Android compatibility layer. Keep the current division:
- C / VitaSDK: networking, provider adapters, parsing, media models, extractor resolution, playback hand-off, persistence and bounded caches.
- Lua: presentation and navigation only. Lua must not own provider HTTP logic or media resolution.
- Vita player: consumes a normalized stream descriptor and reports precise transport/demux/decoder/audio errors.

Do not attempt to compile or embed Kotlin, AndroidX, Retrofit, OkHttp, Jsoup, coroutines, Room, Supabase or Media3 on Vita. Reimplement only the portable behavior using VitaSDK-compatible C and already-approved native dependencies.

## Inventory reconciliation gate

The source archives contain:
- 79 provider-area Kotlin files: 77 named provider implementation/adapter files, the shared Provider contract and an HDFilme adapter.
- 96 extractor-area Kotlin files: 95 named extractor/helper/resolver files and the shared Extractor contract.

The current compatibility document records 71 configured provider instances and 111 configured extractor instances. The current native C registries contain 79 provider descriptors and 113 extractor descriptors. These counts describe different things and must not be presented as a single coverage number.

Before implementation is called complete, generate and maintain a manifest with one row per upstream source class and one row per configured upstream instance:
- canonical class name and source path;
- registered instance name and language/region, where applicable;
- upstream capabilities and dependencies;
- NuVita module/file and native implementation status;
- required HTTP methods, headers, cookies, redirects and response formats;
- whether browser JavaScript or unsupported platform behavior is required;
- host test fixture and Vita-device verification status;
- reason for any UNSUPPORTED, RESEARCH or intentionally omitted item.

Nested extractor variants must remain distinct records. Helper classes and resolvers must not be misrepresented as separately configured extractors. Provider language variants (for example StreamingCommunity and Vavoo) must remain distinct configured instances where upstream does so.

## Native contracts

### Provider adapter

Each provider adapter must expose only the capabilities it actually supports:
- stable provider ID, display name, language/region and base URL;
- home/categories and search with bounded pagination;
- movies, TV shows, details, seasons and episodes where implemented;
- genres/people only where supported upstream;
- server candidates for a selected title or episode;
- cancellation/timeout behavior and a structured diagnostic result.

Normalize catalog items into a common C model with provider attribution and stable IDs. Do not invent missing metadata. Keep live TV/IPTV channels in a separate channel model rather than coercing them into movie/series records.

### Extractor adapter

Each extractor must accept a server candidate and return a normalized descriptor:
- direct media URL;
- stream/container type (HLS, MPEG-TS, MP4 or explicitly unsupported);
- required HTTP headers (including Referer and User-Agent only when required);
- subtitle tracks and language metadata when available;
- URL expiry/session information when known;
- structured error category and safe diagnostic text.

Preserve the provider-to-server-to-extractor hand-off. A provider may expose multiple servers and a server may need a specific extractor. Do not assume one provider maps to one extractor or that every iframe URL is a playable media URL.

### Network and parser layer

Use one bounded native HTTP layer with:
- strict HTTPS validation and no insecure TLS fallback;
- bounded response sizes and timeouts;
- explicit redirect policy;
- safe header forwarding;
- cancellation and retry rules;
- parsers for JSON, HTML and M3U with fixture-based tests.

Do not implement DRM circumvention, CAPTCHA bypass, credential theft, access-control bypass, private API key reuse or TLS verification disabling. If a service depends on those behaviors, document it as unsupported.

## Implementation sequence

1. Snapshot and license reconciliation
   - Compare Dropbox split archives with the imported Android source tree.
   - Inspect the full Android ZIP in smaller parts if needed.
   - Confirm Apache-2.0 notices and preserve attribution.
   - Produce the complete import manifest before claiming full provider coverage.
2. Core model and native compatibility layer
   - Finalize provider, catalog item, season/episode, server candidate, extractor and stream descriptor C contracts.
   - Add common HTTP/HTML/JSON helpers with bounded memory.
   - Add source diagnostics and per-provider capability flags.
3. Provider port batches
   - Port metadata/catalog providers first, then anime and regional catalog providers.
   - Port public IPTV/EPG providers as a separate live-TV family.
   - Port each adapter with fixture-based parser tests and negative/error cases.
   - Keep endpoint reachability separate from code completeness.
4. Extractor port batches
   - Start with standards-based direct HLS/MP4 and simple public hosters.
   - Then add extractors with stable, documented request/response behavior.
   - Defer browser-JavaScript-heavy or unsupported flows rather than shipping a fake resolver.
   - Preserve nested variants and required headers in the normalized result.
5. UI integration
   - Build provider/source selection screens from native capability/status data.
   - Show unavailable, experimental and supported states honestly.
   - Keep Lua UI responsive; all network work runs outside the UI thread.
   - Add localized provider names, source errors and empty states.
6. Playback integration and verification
   - Validate each media descriptor against the Vita player’s actual supported formats.
   - Test authorized public sample streams and locally controlled fixtures.
   - Test memory, timeouts, redirects, expired URLs, subtitles, playback exit/re-entry and controller navigation on hardware.
   - A VitaSDK build is not proof of successful playback on a physical Vita.

## Status vocabulary

- PLANNED: inventory entry exists; no native implementation.
- RESEARCH: source behavior or endpoint needs further investigation.
- PARTIAL: some native behavior is implemented, but required capability/tests remain missing.
- UNSUPPORTED: requires prohibited behavior or capabilities unavailable on Vita.
- IMPLEMENTED: native code and host tests cover the adapter/resolver.
- AVAILABLE: IMPLEMENTED plus current endpoint checks and end-to-end verification on a physical Vita with authorized content.

## Definition of done

- Every provider and extractor source class and every configured instance is reconciled in the manifest.
- Every entry has a truthful status and reason.
- Every IMPLEMENTED item has host tests and VitaSDK build coverage.
- Every AVAILABLE item has repeatable physical-device evidence.
- The VPK, docs, attribution and release notes are reproducible.
- No provider or extractor is called functional merely because its name appears in a menu or registry.

## Confirmed upstream registry snapshot deltas

The Dropbox split archives' own Kotlin registries parse to 71 provider instances and 108 extractor instances. The Android source tree already imported on main parses to 71 provider instances and 111 extractor instances. The three extractor registration differences are VidnestTmdbResolver(), AbyssExtractor() and EmbedbanditExtractor(). VidnestTmdbResolver.kt is present in the Dropbox source archive but is not registered by its Extractor.kt; AbyssExtractor.kt and EmbedbanditExtractor.kt are not present in the Dropbox extractor ZIP. Preserve both snapshots in the manifest and use the imported main-branch Android tree as the current 111-instance baseline unless the full Dropbox archive proves otherwise.

NuVita currently has 79 provider descriptors and 113 extractor descriptors. The eight provider and two extractor descriptor differences from the imported upstream registry must be individually explained as native services, aliases, variants or stale entries. Do not silently drop them or count them as upstream coverage.


### Native-only descriptor accounting

The 79 native provider descriptors reconcile as the 71 upstream configured provider instances plus eight NuVita additions: TMDb and seven IPTV-Org catalogue presets (News, Sports, Documentary, Movies, Kids, Music and English). Keep these additions, but label them as NuVita-native rather than upstream provider instances.

The 113 native extractor descriptors reconcile as the 111 imported Android configured instances plus two NuVita-native entries: Vixcloud and Direct HTTPS HLS. The Dropbox split archive's 108-instance registry remains an older/different snapshot; the imported main-branch Android registry is the current 111-instance baseline.
