#ifndef STREAMFLIX_STREAMINGCOMMUNITY_H
#define STREAMFLIX_STREAMINGCOMMUNITY_H
#include <stddef.h>
#include "streamflix/provider.h"
SfProviderResult sf_sc_parse_search(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
SfProviderResult sf_sc_parse_archive(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
#endif
