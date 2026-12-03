#ifndef STREAMFLIX_TMDB_H
#define STREAMFLIX_TMDB_H

#include <stddef.h>

#include "streamflix/media.h"
#include "streamflix/provider.h"
#include "streamflix/tv.h"
#include "streamflix/genre.h"

/* Parse TMDb v3 search/discover responses into bounded native media records. */
SfProviderResult sf_tmdb_parse_movie_search(
    const char *json_data, size_t json_size,
    SfMediaItem *items, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_parse_tv_search(
    const char *json_data, size_t json_size,
    SfMediaItem *items, size_t capacity, size_t *written
);

/* Parse TMDb genre lists and retrieve localized movie/TV genres. */
SfProviderResult sf_tmdb_parse_genres(
    const char *json_data, size_t json_size,
    SfGenre *genres, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_get_movie_genres(
    SfGenre *genres, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_get_tv_genres(
    SfGenre *genres, size_t capacity, size_t *written
);

/* Parse single movie / TV detail responses. */
SfProviderResult sf_tmdb_parse_movie_details(
    const char *json_data, size_t json_size, SfMediaItem *item
);
SfProviderResult sf_tmdb_parse_tv_details(
    const char *json_data, size_t json_size, SfMediaItem *item
);

/* Uses ux0:data/streamflix-nuvita/tmdb.token; never logs or persists the token. */
SfProviderResult sf_tmdb_search_movies(
    const char *query, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_search_tv(
    const char *query, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_discover_movies(
    unsigned int page, SfMediaItem *items, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_discover_tv(
    unsigned int page, SfMediaItem *items, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_discover_movies_by_genre(
    int genre_id, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_discover_tv_by_genre(
    int genre_id, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_get_movie_details(
    const char *media_id, SfMediaItem *item
);
SfProviderResult sf_tmdb_get_tv_details(
    const char *media_id, SfMediaItem *item
);
SfProviderResult sf_tmdb_parse_tv_seasons(
    const char *json_data, size_t json_size,
    SfSeason *seasons, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_parse_season_episodes(
    const char *json_data, size_t json_size,
    SfEpisode *episodes, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_get_tv_seasons(
    const char *tv_id, SfSeason *seasons, size_t capacity, size_t *written
);
SfProviderResult sf_tmdb_get_season_episodes(
    const char *tv_id, int season_number,
    SfEpisode *episodes, size_t capacity, size_t *written
);

SfProviderResult sf_tmdb_download_poster(
    const SfMediaItem *item, unsigned int cache_slot
);
void sf_tmdb_clear_poster_slot(unsigned int cache_slot);

void sf_tmdb_shutdown(void);

#endif
