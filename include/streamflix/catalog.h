#ifndef STREAMFLIX_CATALOG_H
#define STREAMFLIX_CATALOG_H

#include <stddef.h>

#include "streamflix/media.h"

/* The catalogue owns its bounded in-memory records. */
size_t sf_catalog_count(void);

/* Returns NULL when index is outside the current catalogue. */
const SfMediaItem *sf_catalog_get(size_t index);

#endif
