#ifndef STREAMFLIX_CATALOG_H
#define STREAMFLIX_CATALOG_H

#include <stddef.h>

#define SF_CATALOG_QUERY_MAX 128u

#include "streamflix/media.h"

/* The catalogue owns its bounded in-memory records. */
size_t sf_catalog_count(void);

/* Returns NULL when index is outside the current catalogue. */
const SfMediaItem *sf_catalog_get(size_t index);

/* Provider ID is part of identity because media IDs are provider-scoped. */
const SfMediaItem *sf_catalog_find(const char *provider_id, const char *media_id);

/*
 * Copy up to capacity records whose ID, title, overview or provider ID contains
 * query (ASCII case-insensitive). Returns the number of records written.
 * A NULL/empty query or a NULL/zero-capacity output buffer returns zero.
 */
size_t sf_catalog_search(
    const char *query,
    SfMediaItem *out_items,
    size_t capacity
);

#endif
