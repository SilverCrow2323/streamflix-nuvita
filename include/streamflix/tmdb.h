#ifndef STREAMFLIX_TMDB_H
#define STREAMFLIX_TMDB_H

#include <stddef.h>

#include "streamflix/media.h"
#include "streamflix/provider.h"

/*
 * Parse a TMDb v3 movie-search response into bounded native media records.
 * The caller owns the output array. No API credentials or network calls are
 * handled by this parser.
 */
SfProviderResult sf_tmdb_parse_movie_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
);

#endif
