# Dropbox full-folder inspection — 2026-12-03

Dropbox source folder located: `/streamflix` (namespace path `ns:3818335441//streamflix`).

Recursive Dropbox listing completed: 72 entries total, no further pagination.

## Present and inspected

- Root README.md — Streamflix Reborn, Android/Kotlin project, described as educational/personal-use aggregator.
- LICENSE — Apache License 2.0.
- Root build.gradle, settings.gradle, gradle.properties, gradlew.
- app/build.gradle and app/src/main/AndroidManifest.xml.
- app/src/main/res resources, launcher images and Italian/Arabic string resources.
- app/src/test/java contains VidzySourceParserTest.kt.
- app/src/debug resources.
- retrofit-jsoup-converter module, including JsoupConverter.kt and JsoupConverterFactory.kt.
- Supabase migrations and setup/profile merge documentation.
- Existing separate Dropbox ZIP archives for providers and extractors remain available.

## Important completeness issue

The Dropbox folder currently does **not** contain the source paths expected by its own Gradle configuration:

- `app/src/main/java/` is absent (confirmed by listing `app/src/main`, whose only children are AndroidManifest.xml, ic_launcher-playstore.png and res/).
- `:navigation` is included in `settings.gradle`, but no `navigation/` module appears in the recursive folder listing.
- `app/build.gradle` loads root `local.properties` unconditionally and expects APP_LAYOUT, TMDB_API_KEY, SUBDL_API_KEY and RABBITSTREAM_SOURCE_API. No local.properties was present in the listing. Do not upload real secrets; provide a redacted local.properties.example instead.

Therefore this is a useful project-root/resource/configuration upload, but it is not yet a complete buildable Android source tree. It does not replace the previously uploaded provider and extractor source archives, and the original Kotlin application implementation still needs to be added.

## Next required source folders

Please ensure Dropbox sync includes:
1. `app/src/main/java/com/streamflixreborn/streamflix/` (the Kotlin app source, including models, providers, extractors, player, networking, repositories, UI and utilities).
2. `navigation/` module (build.gradle and src).
3. Any other modules or source sets referenced by Gradle.

Keep secrets out of the upload. A redacted example file is enough to document required property names.

## Porting guidance

Use the original Kotlin sources as behavioral reference, not as code to compile directly on Vita. Map models, provider parsing, extractor resolution, subtitles, headers, playback state and metadata to native VitaSDK/Lua equivalents. Retain Apache-2.0 attribution and license notices for any reused/derived code. Do not mark providers as operational until endpoint and end-to-end tests pass.
