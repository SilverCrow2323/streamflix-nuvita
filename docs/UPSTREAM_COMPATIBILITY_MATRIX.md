# Streamflix Reborn compatibility inventory

Source snapshot: `streamflix-reborn-android/` on branch `import-originals`.

This is a source inventory, not a claim that the listed sites are currently reachable,
authorized in every country, or compatible with PS Vita playback.

## Provider configurations

The upstream `Provider.providers` map contains **71 provider configurations**.
The source provider area contains 78 Kotlin files (including shared interfaces,
support classes and UI-related files); the map below records the actual configured
provider instances.

- `FanpelisProvider`
- `SerienStreamProvider`
- `StreamingCommunityProvider("it")`
- `StreamingCommunityProvider("en")`
- `AnimeWorldProvider`
- `MkissaProvider`
- `AniWorldProvider`
- `RidomoviesProvider`
- `AnikotoProvider`
- `NetPrimeProvider`
- `WiflixProvider`
- `MStreamProvider`
- `FrenchAnimeProvider`
- `FilmPalastProvider`
- `FilmoProvider`
- `PoseidonHD2Provider`
- `CuevanaEuProvider`
- `LatanimeProvider`
- `DoramasflixProvider`
- `CineCalidadProvider`
- `SeriesFlixProvider`
- `SeriesTurcasProvider`
- `FlixLatamProvider`
- `LaCartoonsProvider`
- `JKAnimeProvider`
- `TioAnimeProvider`
- `AnimeAv1Provider`
- `AnimeOnlineNinjaProvider`
- `SoloLatinoProvider`
- `Cine24hProvider`
- `PelisplustoProvider`
- `PelisflixHdProvider`
- `CableVisionHDProvider`
- `Altadefinizione01Provider`
- `GuardaFlixProvider`
- `CB01Provider`
- `AnimeUnityProvider`
- `AnimeSaturnProvider`
- `FrenchStreamProvider`
- `GuardaSerieProvider`
- `EinschaltenProvider`
- `KellerKinoProvider`
- `KinoGerProvider`
- `HDFilmeProvider`
- `MEGAKinoProvider`
- `FilmyOnlineCcProvider`
- `ZaluknijProvider`
- `TvporinternetHDProvider`
- `FrembedProvider`
- `KidrazProvider`
- `FrenchMangaProvider`
- `IptvOrgProvider`
- `IptvSpainProvider`
- `TvLibrefutbolProvider`
- `PelotaLibreTvHdProvider`
- `PlutoTvMxProvider`
- `PlutoTvArProvider`
- `PlutoTvDeProvider`
- `PlutoTvEsProvider`
- `PlutoTvFrProvider`
- `PlutoTvItProvider`
- `PlutoTvUsProvider`
- `CineCityProvider`
- `CineHaxProvider`
- `VavooProvider("de")`
- `VavooProvider("it")`
- `VavooProvider("fr")`
- `VavooProvider("es")`
- `VavooProvider("pl")`
- `VavooProvider("en")`
- `euroStreamingProvider`

NuVita must preserve the complete provider directory as a compatibility catalogue,
but each entry needs its own native adapter and explicit state. No provider becomes
AVAILABLE merely because an Android implementation exists. Language-specific
instances (for example StreamingCommunity and Vavoo) remain separate configurations.

### Verified language declarations

NuVita currently exposes Italian, English, Spanish, French, German, Polish and unclassified
language groups. The following assignments were checked against the bundled Kotlin
provider implementations: Fanpelis (es), Serien Stream (de), Anime World (it),
Wiflix (fr), Cuevana EU (es), CB01 (it), IPTV-Org (en), and Pluto TV regional
instances (IT/EN/ES/FR/DE). Remaining provider instances stay unclassified until
their own `language` property is audited.

## Extractor configurations

The upstream `Extractor.extractors` registry contains **111 configured
extractor instances**, including nested variants. The extractor source area has
100 Kotlin files when the common base and parser test are counted.

1. `FirestreamExtractor()`
2. `JKPlayerExtractor()`
3. `RabbitstreamExtractor()`
4. `RabbitstreamExtractor.MegacloudExtractor()`
5. `RabbitstreamExtractor.DokicloudExtractor()`
6. `RabbitstreamExtractor.PremiumEmbedingExtractor()`
7. `UpzoneExtractor()`
8. `StreamhubExtractor()`
9. `VtubeExtractor()`
10. `NuuploadExtractor()`
11. `VoeExtractor()`
12. `StreamtapeExtractor()`
13. `VidozaExtractor()`
14. `VidsrcToExtractor()`
15. `VidplayExtractor()`
16. `NekostreamExtractor()`
17. `FilemoonExtractor()`
18. `VidplayExtractor.MyCloud()`
19. `VidplayExtractor.VidplayOnline()`
20. `MyFileStorageExtractor()`
21. `MoflixExtractor()`
22. `MStreamDayExtractor()`
23. `VidsrcNetExtractor()`
24. `StreamWishExtractor()`
25. `StreamWishExtractor.UqloadsXyz()`
26. `StreamWishExtractor.SwishExtractor()`
27. `StreamWishExtractor.HlswishExtractor()`
28. `StreamWishExtractor.PlayerwishExtractor()`
29. `StreamWishExtractor.SwiftPlayersExtractor()`
30. `TwoEmbedExtractor()`
31. `ChillxExtractor()`
32. `ChillxExtractor.JeanExtractor()`
33. `MoviesapiExtractor()`
34. `CloseloadExtractor()`
35. `LuluVdoExtractor()`
36. `FastreamExtractor()`
37. `DoodLaExtractor()`
38. `DoodLaExtractor.DoodLiExtractor()`
39. `VidPlyExtractor()`
40. `MagaSavorExtractor()`
41. `VidMoLyExtractor()`
42. `VidMoLyExtractor.ToDomain()`
43. `VideoSibNetExtractor()`
44. `SaveFilesExtractor()`
45. `BigWarpExtractor()`
46. `DoodLaExtractor.DoodExtractor()`
47. `LoadXExtractor()`
48. `VidHideExtractor()`
49. `VeevExtractor()`
50. `RidooExtractor()`
51. `USTRExtractor()`
52. `VidGuardExtractor()`
53. `OkruExtractor()`
54. `StreamSBExtractor()`
55. `Mp4UploadExtractor()`
56. `StreamlareExtractor()`
57. `NinjaStreamExtractor()`
58. `UchExtractor()`
59. `VixSrcExtractor()`
60. `GoodstreamExtractor()`
61. `LamovieExtractor()`
62. `UqloadExtractor()`
63. `MailRuExtractor()`
64. `MixDropExtractor()`
65. `SupervideoExtractor()`
66. `DroploadExtractor()`
67. `RpmvidExtractor()`
68. `YourUploadExtractor()`
69. `PlusPomlaExtractor()`
70. `OneuploadExtractor()`
71. `FsvidExtractor()`
72. `GoogleDriveExtractor()`
73. `PcloudExtractor()`
74. `AmazonDriveExtractor()`
75. `VidzyExtractor()`
76. `GuploadExtractor()`
77. `StreamUpExtractor()`
78. `EinschaltenExtractor()`
79. `VidLinkExtractor()`
80. `VidsrcRuExtractor()`
81. `VidflixExtractor()`
82. `VidrockExtractor()`
83. `VidzeeExtractor()`
84. `VidnestExtractor()`
85. `VidnestTmdbResolver()`
86. `PrimeSrcExtractor()`
87. `VidoraExtractor()`
88. `GxPlayerExtractor()`
89. `UpZurExtractor()`
90. `DailymotionExtractor()`
91. `ApiVoirFilmExtractor()`
92. `StreamixExtractor()`
93. `ShareCloudyExtractor()`
94. `StreamrubyExtractor()`
95. `VidaraExtractor()`
96. `VidsonicExtractor()`
97. `HxfileExtractor()`
98. `ZillaExtractor()`
99. `PDrainExtractor()`
100. `MaxstreamExtractor()`
101. `VidxGoExtractor()`
102. `VidloveExtractor()`
103. `VidemExtractor()`
104. `HexloadExtractor()`
105. `MovieMasterExtractor()`
106. `DeltaBitExtractor()`
107. `TurbovidExtractor()`
108. `VideoappExtractor()`
109. `TurbovioExtractor()`
110. `AbyssExtractor()`
111. `EmbedbanditExtractor()`

These are individual server resolvers, not catalogue providers. The upstream flow is:

1. A provider discovers a title and its server list.
2. The selected server is resolved by a matching extractor.
3. The extractor returns a video object with source URL, optional headers,
   subtitles and media/session flags.
4. The Android player consumes that result.

NuVita needs an equivalent native boundary: provider -> server candidates ->
extractor -> normalized stream descriptor -> validated playback backend.

## Porting rules

Every configured entry above must receive a tracking record with one of these states:

- **PORTABLE** — protocol and parsing can be implemented natively with bounded,
  testable HTTP/HTML/JSON handling.
- **RESEARCH** — behavior or endpoint is unclear, unstable or requires a controlled
  compatibility investigation.
- **UNSUPPORTED** — requires browser JavaScript execution, CAPTCHA circumvention,
  DRM/access-control bypass, private credentials, or platform capabilities absent
  from VitaSDK.
- **AVAILABLE** — only after a native adapter passes parser/transport tests and a
  real-device end-to-end check with authorized content.

The source list is not to be transplanted as Kotlin or converted mechanically.
Android/OkHttp/Jsoup/Coroutines/ExoPlayer code is not a Vita dependency. Extractor
logic must be reviewed individually; do not copy obfuscated scripts, challenge
bypasses, token theft, protected stream handling or insecure TLS behavior.

## IPTV is a separate provider family

The upstream IPTV providers and the public playlist presets are not the same thing.
NuVita's first IPTV milestone is the public M3U preset directory documented in
[IPTV_PRESETS.md](IPTV_PRESETS.md). NuVita now has a bounded M3U parser, verified-HTTPS remote preset loading and a
controller-driven channel catalogue (first 256 entries shown). Search/favorites,
EPG and network playback remain open. The regional Pluto TV providers reuse their
audited Reborn playlist mappings and are marked EXPERIMENTAL, not AVAILABLE.

## Provider port progress

- StreamingCommunity archive requests now match the upstream root API route and include the required `lang` query parameter. A pure URL-builder test covers Italian and English pagination and rejects invalid domains/types. This fixes the request route but does not yet make the complete provider flow AVAILABLE.

## Extractor port progress

- Dailymotion has a native Vita request path and a bounded response parser. The adapter sends explicit User-Agent, Referer and language headers and selects only a verified-HTTPS HLS manifest from `qualities.auto`. DASH-only responses remain unsupported. The extractor remains PORTABLE rather than AVAILABLE until live-service and physical-Vita playback verification.

## Current implementation boundary

- Native TMDb metadata integration is implemented.
- The Providers UI follows language → provider → provider-native catalogue/status.
- Pluto TV regional configurations (IT/US/ES/FR/DE/MX/AR) load their mapped public
  M3U catalogues through the same native bounded parser as IPTV-Org. They are
  AVAILABLE as catalogue adapters; playback is limited to direct HTTPS HLS URLs
  accepted by the optional FFmpeg-vita backend.
- The IPTV tab and provider browser download public M3U presets over verified HTTPS, parse channel metadata and show the first 256 entries. Native preset adapters cover IPTV-Org (Italy, Spain, English, News, Sports, Documentary, Movies, Kids and Music) and all seven Reborn Pluto TV regions (IT/US/ES/FR/DE/MX/AR). Direct HTTPS HLS playback is wired to the optional FFmpeg-vita path; other protocols, EPG and physical-device verification remain open.
- An optional pinned LGPL FFmpeg-vita build, verified HTTPS sequential reader,
  origin-filtered custom AVIO and HLS codec probe are under CI validation. These
  are playback foundations, not a finished player.
- The other 64 provider configurations and all 111 extractor configurations are
  still inventory/research entries; no provider is marked AVAILABLE merely from
  its Android source.
