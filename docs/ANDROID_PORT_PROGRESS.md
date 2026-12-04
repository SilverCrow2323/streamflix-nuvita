# Android port progress — native Vita status

Updated: 2026-12-04

This document distinguishes source inventory, native implementation, CI compilation, and real-device playback. A provider listed in the compatibility registry is not automatically an operational provider.

## Native implementation status

| Area | State | Notes |
|---|---|---|
| TMDb metadata | Available | Native search/detail parsing; metadata only, not a stream host |
| StreamingCommunity IT/EN | Experimental | Native provider adapter and UI route; Inertia/catalog/detail/episode flow plus Vixcloud path. Live endpoint can change; not verified on physical Vita |
| Direct HLS / MPEG-TS / AUTO | Available | Native URL policy and stream normalization |
| Dailymotion | Portable adapter | Native response parser and extractor adapter; current host behavior still requires live endpoint validation |
| IPTV channel model | Available | Dedicated `SfIptvChannel`; M3U metadata, per-channel headers, XMLTV EPG and current/next programme parsing |
| IPTV-Org / IPTV Spain | Adapter mapped | Provider IDs resolve to their own M3U presets through `sf_iptv_load_provider` |
| Pluto TV regional lists | Adapter mapped | Italy, US, Spain, France, Germany, Mexico, Argentina use the regional M3U preset bridge. These are third-party playlist mirrors, not official Pluto API integrations |
| Vavoo | Planned | Android source uses MediaHub catalog/resolve, rotating base URLs and short-lived addon signatures. No native session/signature adapter yet; deliberately not mapped to an unrelated M3U |
| AnimeWorld / AnimeUnity / AnimeSaturn / Anikoto | Planned | Android source inventory and endpoint/selector audit started; no native end-to-end provider adapter yet |
| Italian/international movie providers | Planned | Registry inventory only, apart from StreamingCommunity and TMDb metadata |
| Rabbitstream / Megacloud | Research | Android flow uses encrypted source responses and a remote key endpoint; no native resolver yet |
| Filemoon | Research / gated | Android flow includes challenge/attestation and may require CAPTCHA/PoW. No challenge or access-control bypass is implemented |
| StreamWish | Research | Android source relies on WebView redirect resolution and JavaScript unpacking; Vita-native redirect and bounded unpacker work is still required |
| Vidplay / MyCloud variants | Research | Android flow uses remote key material, ID transformation and encrypted response parsing; no native resolver yet |
| Player | Build-integrated | Vita FFmpeg HLS backend compiles and VPK packaging succeeds. No physical-console end-to-end playback certification yet |

## Dedicated IPTV adapter added

The live-channel path remains separate from movie/series media models. The new `SfIptvProviderAdapter` maps supported provider IDs to the correct M3U preset and validates that the registry entry is a live-TV provider.

Implemented mapping:
- `iptv-org`, news, sports, documentary, movies, kids, music and English
- `iptv-spain`
- Pluto TV regional playlists: `pluto-tv-it`, `us`, `es`, `fr`, `de`, `mx`, `ar`

Public entry point:
- `sf_iptv_provider_adapter_find(provider_id)`
- `sf_iptv_load_provider(provider_id, channels, capacity, written)`

Vavoo intentionally returns no adapter until its actual MediaHub session and resolve protocol is ported. It must not be silently represented as an IPTV-Org playlist.

## Dropbox Android source audit

The Dropbox source archives were located:
- Provider source archive: 79 Kotlin files (77 provider implementations/adapters plus shared contract and HDFilme adapter).
- Extractor source archive: 96 Kotlin files (95 named extractor/helper/resolver files plus shared contract).

Representative source behavior reviewed:
- AnimeWorld uses HTML pages and site-specific selectors, plus an SSL fallback that disables certificate verification. That fallback must not be copied; Vita TLS verification remains enabled.
- AnimeUnity uses GraphQL/Kitsu metadata, archive pages, HTML parsing and Vixcloud.
- AnimeSaturn uses HTML plus GraphQL/Kitsu metadata and a site-specific embed token flow.
- Anikoto uses HTML catalog pages and AJAX episode/server endpoints.
- Vavoo uses MediaHubMX catalog/resolve JSON, generated addon signatures and a fresh resolve before playback.
- Rabbitstream/Megacloud use encrypted source responses and remote key extraction.
- Filemoon uses challenge/attestation and may branch into CAPTCHA/PoW.
- StreamWish uses WebView redirect handling and unpacked JavaScript.
- Vidplay uses remote keys, ID transformation and encrypted source responses.

These Android dependencies (Retrofit, OkHttp, Jsoup, WebView, coroutines, Media3) are not copied as runtime dependencies. The native port must implement bounded VitaSDK-compatible networking and parsing. No TLS bypass, DRM circumvention, CAPTCHA bypass or access-control bypass is allowed.

## Verification

- [x] Host CI tests passed on commit `d25746c934ddbd60b9823bc75123fe4667498871` (4/4).
- [x] VitaSDK cross-build completed on that commit.
- [x] `streamflix_nuvita.elf`, `eboot.bin` and `streamflix_nuvita.vpk` were generated and uploaded as workflow artifact.
- [x] Host CI re-run after the IPTV adapter changes: 4/4 test suites passed on commit `32b3d5b77beb518745a964861a8bc0c172ca7eb0`.
- [ ] VitaSDK cross-build after the IPTV adapter changes: running as workflow run `47300207126`.
- [ ] Add host fixtures for each native anime/movie provider and each supported extractor.
- [ ] Verify live provider endpoints and playlist availability independently of compilation.
- [ ] Install the VPK on a PS Vita OLED and test search, details, episodes, server selection, HLS playback, audio, subtitles, seek and resume.

## Release rule

Do not mark an adapter `AVAILABLE` merely because its name exists in the registry. It must pass fixture tests, bounded-response/error tests, and an endpoint-specific end-to-end check. A successful VitaSDK build is necessary but does not prove that the service works on the console.
