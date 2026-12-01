#ifndef STREAMFLIX_CATALOG_H
#define STREAMFLIX_CATALOG_H

#include <stddef.h>

#define SF_CATALOG_TITLE_MAX 96
#define SF_CATALOG_ID_MAX 48

typedef struct {
    char id[SF_CATALOG_ID_MAX];
    char title[SF_CATALOG_TITLE_MAX];
    unsigned int year;
    unsigned char is_series;
} SfMediaItem;

/* Returns the number of built-in placeholder entries. */
size_t sf_catalog_count(void);

/* Returns NULL when index is outside the current catalogue. */
const SfMediaItem *sf_catalog_get(size_t index);

#endif
