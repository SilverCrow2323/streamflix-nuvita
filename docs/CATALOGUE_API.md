# TMDb catalogue API

## Discovery pagination

Movie and TV discovery use TMDb v3 `/discover/movie` and `/discover/tv` endpoints. Page values are normalized to 1–500. The native UI exposes L1/R1 to move between pages on the Film and Series tabs. The UI currently does not parse or display TMDb's `total_pages` field, so the final empty page is reported as an empty result set.

## Genre lists

Localized genre lists are fetched from:

- `/genre/movie/list?language=it-IT`
- `/genre/tv/list?language=it-IT`

`sf_tmdb_parse_genres` accepts a bounded caller-owned output array, skips malformed entries and non-positive/out-of-range IDs, and returns `SF_PROVIDER_ERR_CAPACITY` if valid entries exceed the supplied capacity. The current model allows up to 32 entries when callers use `SF_GENRES_MAX`.

## Genre-filtered discovery

- `sf_tmdb_discover_movies_by_genre(genre_id, page, ...)`
- `sf_tmdb_discover_tv_by_genre(genre_id, page, ...)`

These use TMDb's `with_genres` filter, preserve popularity ordering and exclude adult results. A genre ID must be between 1 and `SF_GENRE_ID_MAX`.

The provider API is implemented and host parser regression coverage is included. The Vita UI exposes genre cycling on Film and Series: press Square to load the localized genre list on first use, then press Square again to cycle through genres and back to All. Filter changes reset pagination to page 1. This is implemented in the current branch but still requires physical-console usability testing.

## Controls

On Film and Series lists:

- D-pad Up/Down: move the selection.
- L1: previous page.
- R1: next page.
- Square: load/cycle genre filters (All plus each localized genre).
- Triangle: reload the current filter from page 1.
- Cross: open title details.

The Favorites list is local and does not use remote pagination.
