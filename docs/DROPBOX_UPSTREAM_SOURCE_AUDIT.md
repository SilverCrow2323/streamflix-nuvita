# Dropbox Streamflix source audit

Audit date: 2026-12-03
Target port: Streamflix NuVita (PS Vita / VitaSDK + Lua presentation)
Source of truth: the three Streamflix ZIP archives located in the user's connected Dropbox.

## Source archives

| Archive | Dropbox path | Size | Inspection |
|---|---|---:|---|
| Main project | `/streamflix-main.zip` | 8,972,539 bytes (8.56 MiB) | Metadata verified; Dropbox text extraction refuses files above its 5 MiB limit |
| Provider sources | `/streamflix-main_app-src-main-java-com-streamflixreborn-streamflix-providers.zip` | 415,459 bytes | Extracted and inspected |
| Extractor sources | `/streamflix-main_app-src-main-java-com-streamflixreborn-streamflix-extractors.zip` | 168,830 bytes | Extracted and inspected |

All three files are ZIP archives and were modified on 2026-12-03. The two source-only archives were readable through Dropbox's extraction service. The main project ZIP must be made available as smaller parts (or individual extracted files) before its Gradle setup, models, utilities, player, TMDb implementation, artwork handling, and license can be audited directly. Do not silently substitute a public mirror for that archive.

## What the provider source archive contains

79 Kotlin files, including the `Provider.kt` contract and provider implementations/adapters.

Provider contract observed in `Provider.kt`:
- identity: `baseUrl`, `name`, `logo`, `language`
- home/category listing: `getHome()`
- search: `search(query, page)`
- movies and series: `getMovies`, `getTvShows`
- details: `getMovie`, `getTvShow`
- episodic navigation: `getEpisodesBySeason`
- discovery: `getGenre`, `getPeople`
- playback hand-off: `getServers`, `getVideo`
- IPTV marker interface: `IptvProvider`

Provider source inventory:
AfterDarkProvider, Altadefinizione01Provider, AniWorldProvider, AnikotoProvider,
AnimeAv1Provider, AnimeBumProvider, AnimeOnlineNinjaProvider, AnimeSaturnProvider,
AnimeUnityProvider, AnimeWorldProvider, AnyMovieProvider, CB01Provider,
CableVisionHDProvider, Cine24hProvider, CineCalidadProvider, CineCityProvider,
CineHaxProvider, CuevanaEuProvider, DoramasflixProvider, EinschaltenProvider,
FanpelisProvider, FilmPalastProvider, FilmoProvider, FilmyOnlineCcProvider,
FlixLatamProvider, FrembedProvider, FrenchAnimeProvider, FrenchMangaProvider,
FrenchStreamProvider, GuardaFlixProvider, GuardaSerieProvider, HDFilmeProvider,
HDFilmeTodayAdapter, HiAnimeProvider, IptvOrgProvider, IptvSpainProvider,
JKAnimeProvider, KellerKinoProvider, KidrazProvider, KinoGerProvider,
LaCartoonsProvider, LatanimeProvider, MEGAKinoProvider, MStreamProvider,
MkissaProvider, NetPrimeProvider, OtakufrProvider, PelisflixHdProvider,
PelisplustoProvider, PelotaLibreTvHdProvider, PlutoTvArProvider, PlutoTvDeProvider,
PlutoTvEsProvider, PlutoTvFrProvider, PlutoTvItProvider, PlutoTvMxProvider,
PlutoTvUsProvider, PoseidonHD2Provider, Provider, RidomoviesProvider,
SerienStreamProvider, SeriesFlixProvider, SeriesTurcasProvider, SflixProvider,
SoloLatinoProvider, StreamingCommunityProvider, StreamingItaProvider,
SuperStreamProvider, TioAnimeProvider, TmdbProvider, TvLibrefutbolProvider,
TvporinternetHDProvider, UnJourUnFilmProvider, VavooMhubV2, VavooProvider,
VavooVodProvider, WiflixProvider, ZaluknijProvider, euroStreamingProvider.

Notes:
- The inventory count includes the provider interface and HDFilme adapter; it is not a claim that 79 independently verified services are operational.
- The source explicitly contains IPTV-oriented implementations such as IPTV-org, IPTV Spain, Pluto TV regional variants, Vavoo, and sports/live-TV providers.
- The source's provider capability registry marks movie/series support individually. The Vita port must preserve those capability flags rather than show unsupported categories.

## What the extractor source archive contains

96 Kotlin files: the common `Extractor.kt` contract plus 95 named extractor/resolver files.

Extractor source inventory:
AfterDarkExtractor, AmazonDriveExtractor, ApiVoirFilmExtractor, BigWarpExtractor,
ChillxExtractor, CloseloadExtractor, DailymotionExtractor, DeltaBitExtractor,
DoodLaExtractor, DroploadExtractor, EinschaltenExtractor, Extractor,
FastreamExtractor, FilemoonExtractor, FirestreamExtractor, FrembedExtractor,
FsvidExtractor, GenericPackedSourceExtractor, GoodstreamExtractor, GoogleDriveExtractor,
GuploadExtractor, GxPlayerExtractor, HexloadExtractor, HxfileExtractor,
JKPlayerExtractor, LamovieExtractor, LoadXExtractor, LuluVdoExtractor,
MStreamDayExtractor, MagaSavorExtractor, MailRuExtractor, MaxstreamExtractor,
MixDropExtractor, MoflixExtractor, MovieMasterExtractor, MoviesapiExtractor,
MyFileStorageExtractor, NekostreamExtractor, NuuploadExtractor, OkruExtractor,
OnRegardeOuExtractor, OneuploadExtractor, PDrainExtractor, PcloudExtractor,
PlusPomlaExtractor, PrimeSrcExtractor, RabbitstreamExtractor, RidooExtractor,
RpmvidExtractor, SaveFilesExtractor, ShareCloudyExtractor, StreamUpExtractor,
StreamWishExtractor, StreamhubExtractor, StreamixExtractor, StreamrubyExtractor,
StreamtapeExtractor, SupervideoExtractor, TurbovidExtractor, TurbovioExtractor,
TwoEmbedExtractor, USTRExtractor, UpZurExtractor, UpzoneExtractor, UqloadExtractor,
VeevExtractor, VidGuardExtractor, VidHideExtractor, VidLinkExtractor,
VidMoLyExtractor, VidPlyExtractor, VidaraExtractor, VidemExtractor, VideoSibNet,
VideoappExtractor, VidflixExtractor, VidloveExtractor, VidnestExtractor,
VidnestTmdbResolver, VidoraExtractor, VidozaExtractor, VidplayExtractor,
VidrockExtractor, VidsonicExtractor, VidsrcNetExtractor, VidsrcRuExtractor,
VidsrcToExtractor, VidxGoExtractor, VidzeeExtractor, VidzyExtractor,
VixSrcExtractor, VixcloudExtractor, VoeExtractor, VtubeExtractor,
YourUploadExtractor, ZillaExtractor.

The common extractor flow returns a normalized video object. The source examples include stream URL, MIME/type, HTTP headers, and subtitle tracks. Some providers expose multiple servers or special server-list methods; the Vita bridge must preserve this hand-off instead of assuming every provider returns one direct URL.

## Porting rules for NuVita

1. Treat the Dropbox provider and extractor archives as the upstream implementation reference. Keep original class names and source mapping in an import manifest.
2. Do not mechanically translate Android APIs, Retrofit/OkHttp, Jsoup, WebView, coroutines, or Media3 calls into VitaSDK calls. First isolate each provider's request/parse logic and declare its network/runtime requirements.
3. Build a native provider adapter contract around: provider identity, language, supported media types, categories, pagination, item metadata, seasons/episodes, server list, and diagnostics.
4. Normalize each result into the existing Vita media model: stable provider ID, title, overview, poster/backdrop, release year/date, rating, genres, runtime, content type, season/episode references, and source attribution.
5. Keep artwork retrieval independent from catalog parsing. Use bounded asynchronous downloads, JPEG decode, a disk cache keyed by URL/content ID, and a visible fallback. Do not block the Vita UI thread on network or image decode.
6. Treat a provider as AVAILABLE only after a current endpoint test and an end-to-end catalog/detail/server test. Otherwise label it EXPERIMENTAL, UNAVAILABLE, or PLANNED with a diagnostic reason.
7. For IPTV, parse M3U/M3U8 and EPG metadata as a separate channel model; preserve group, logo, tvg-id, language, and guide data. Do not force live channels into movie/series structures.
8. The player hand-off must preserve URL, MIME type, request headers, subtitle tracks, and live/VOD distinction. Resume state belongs to the player/session layer and must be persisted per stable media/episode identity.
9. Before importing or redistributing source code, inspect the license and notices from the main project archive. That archive is not yet readable through Dropbox's text extractor because it exceeds the 5 MiB limit.

## Verification status

- [x] Located all three Dropbox archives and verified file metadata.
- [x] Extracted provider archive and inventoried 79 Kotlin files.
- [x] Extracted extractor archive and inventoried 96 Kotlin files.
- [x] Read the provider interface and inspected representative TMDb, IPTV, Vavoo, and euroStreaming implementations.
- [ ] Inspect main project ZIP, build scripts, data models, player, network utilities, resources, and license.
- [ ] Map every provider/extractor dependency to Vita-supported implementations.
- [ ] Port provider registry and metadata adapters.
- [ ] Port eligible IPTV playlists/EPG.
- [ ] Implement and test artwork pipeline.
- [ ] Integrate player with headers/subtitles/resume.
- [ ] Run host tests, VitaSDK build, VPK package validation, and physical Vita OLED tests.

This audit records source contents only. It does not claim that every third-party endpoint currently works or that every provider is legally authorized in every region.
