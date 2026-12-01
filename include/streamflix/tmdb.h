#ifndef STREAMFLIX_TMDB_H
#define STREAMFLIX_TMDB_H

#include <stddef.h>

#include "streamflix/media.h"
#include "streamflix/provider.h"

/* Parse TMDb v3 search responses into bounded native media records. */
SfProviderResult sf_tmdb_parse_movie_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
);

SfProviderResult sf_tmdb_parse_tv_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
);

/* Uses ux0:data/streamflix-nuvita/tmdb.token; never logs or persists the token. */
SfProviderResult sf_tmdb_search_movies(
    const char *query,
    unsigned int page,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
);

SfProviderResult sf_tmdb_search_tv(
    const char *query,
    unsigned int page,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
);

void sf_tmdb_shutdown(void);

#endif
