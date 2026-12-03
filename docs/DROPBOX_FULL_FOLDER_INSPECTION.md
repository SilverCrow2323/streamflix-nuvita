# Dropbox full-source audit — 2026-12-03

The user uploaded the complete Streamflix project folder to Dropbox at `/streamflix`.

## Dropbox inventory verification

A recursive listing was paginated to completion:
- Page 1: 600 entries
- Page 2: 231 entries
- Total: 831 entries
- Dropbox reported `has_more=false`.

This supersedes the earlier preliminary inspection. The earlier statement that `app/src/main/java/` and `navigation/` were missing was based on an incomplete first listing and is incorrect. Both are present in the completed listing.

## Confirmed project structure

- Root Gradle wrapper, settings.gradle, build.gradle, gradle.properties, README, LICENSE.
- `:app`, `:navigation`, and `:retrofit-jsoup-converter` modules.
- Full application Kotlin tree at `app/src/main/java/com/streamflixreborn/streamflix/`.
- Providers, extractors, models, adapters, database, sync, UI, and utilities.
- Native C++ template and CMake configuration.
- TV/mobile layouts, settings, navigation resources, translations including Italian, launcher artwork, and app assets.
- Tests including `VidzySourceParserTest.kt`.
- Supabase migrations and setup documentation.

## Source files inspected directly from Dropbox

### Provider contract

`providers/Provider.kt` defines:
- `baseUrl`, `name`, `logo`, `language`
- `getHome()`, `search(query,page)`
- `getMovies(page)`, `getTvShows(page)`
- `getMovie(id)`, `getTvShow(id)`
- `getEpisodesBySeason(seasonId)`
- `getGenre(id,page)`, `getPeople(id,page)`
- `getServers(id, videoType)`, `getVideo(server)`
- `ProviderSupport(movies,tvShows)` and `IptvProvider`.

### Data model

`Movie.kt` and `TvShow.kt` carry stable provider IDs, title, overview, release date, runtime, trailer, quality, rating, poster, banner, IMDb ID, provider attribution, genres, directors, cast, recommendations and favorites. Series additionally carry seasons and resume episode identity/state.

`Video.kt`, `Episode.kt`, and `Season.kt` are present and need full targeted port analysis.

### TMDb

`providers/TmdbProvider.kt` was inspected. It supplies localized catalog categories, trending/popular/discovery collections and maps TMDb movie/TV records into the shared Movie/TvShow models with poster and backdrop URLs. It uses TMDb configuration/API integration and user preferences. The Vita port must not assume Android Room/Retrofit/coroutines are available; implement equivalent native networking/cache layers.

### Player UI

`ui/PlayerMobileView.kt` and `ui/PlayerTvView.kt` were inspected. Both wrap AndroidX Media3 PlayerView. TV view handles remote key seeking, previous/next, controller visibility and manual zoom. The source layout references separate player settings and Exo controller resources. The actual playback session/controller logic remains to be mapped from its owning fragments/viewmodels.

### License

Root LICENSE is Apache-2.0. Any copied/derived source needs attribution, license inclusion, and modified-file notices where required.

## Important implementation boundary

This repository is Android/Kotlin. It cannot be compiled as a Vita application. The NuVita port must translate behavior and data contracts to VitaSDK C/Lua and available Vita media/network libraries. Avoid claiming all upstream providers are working merely because source files exist. Provider endpoint status must be tested separately.

## NuVita work plan

1. [x] Complete Dropbox recursive inventory (831 entries, pagination exhausted).
2. [x] Confirm full Kotlin application tree and both Gradle modules exist.
3. [x] Inspect Provider interface and normalized Movie/TvShow models.
4. [x] Inspect TMDb catalog mapping and artwork URL behavior.
5. [x] Inspect Android Media3 view wrappers and remote-control behaviors.
6. [ ] Inspect Video/Server/Subtitles/headers model and actual player session lifecycle.
7. [ ] Map all provider and extractor implementations to Vita-compatible request/parser requirements.
8. [ ] Implement provider registry, catalog/search/details/season/episode flows.
9. [ ] Implement independent artwork download/cache and 960x544 UI binding.
10. [ ] Implement IPTV playlist/channel/EPG model separately from VOD.
11. [ ] Implement Vita player integration preserving URL, headers, MIME, subtitles and resume where hardware supports it.
12. [ ] Host tests, VitaSDK build, VPK validation, and physical Vita OLED tests.

No release is considered complete until build and end-to-end playback tests pass on hardware.
