#ifndef STREAMFLIX_FAVORITES_H
#define STREAMFLIX_FAVORITES_H

#include <stddef.h>

#include "streamflix/media.h"
#include "streamflix/provider.h"

#define SF_FAVORITES_MAX 64

SfProviderResult sf_favorites_load(void);
SfProviderResult sf_favorites_toggle(const SfMediaItem *item);
size_t sf_favorites_count(void);
const SfMediaItem *sf_favorites_get(size_t index);
int sf_favorites_contains(const SfMediaItem *item);

#endif
