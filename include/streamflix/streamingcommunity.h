#ifndef STREAMFLIX_STREAMINGCOMMUNITY_H
#define STREAMFLIX_STREAMINGCOMMUNITY_H
#include <stddef.h>
#include "streamflix/provider.h"
SfProviderResult sf_sc_search(const char *domain, const char *language, const char *query, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_get_movies(const char *domain, const char *language, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_get_tv_shows(const char *domain, const char *language, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_parse_search(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
SfProviderResult sf_sc_parse_archive(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
#endif
