#ifndef STREAMFLIX_STREAMINGCOMMUNITY_H
#define STREAMFLIX_STREAMINGCOMMUNITY_H
#include <stddef.h>
#include "streamflix/provider.h"
#define SF_SC_INERTIA_VERSION_MAX 96
SfProviderResult sf_sc_parse_inertia_page(const char *html, size_t html_size, char *json, size_t json_capacity, size_t *json_size, char *version, size_t version_capacity);
SfProviderResult sf_sc_search(const char *domain, const char *language, const char *query, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_get_movies(const char *domain, const char *language, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_build_archive_url(const char *domain, const char *language, unsigned int page, const char *type, char *url, size_t url_capacity);
SfProviderResult sf_sc_get_details(const char *domain, const char *language, const char *media_id, SfMediaItem *item);
SfProviderResult sf_sc_get_seasons(const char *domain, const char *language, const char *media_id, SfSeason *seasons, size_t capacity, size_t *written);
SfProviderResult sf_sc_get_episodes(const char *domain, const char *language, const char *media_id, unsigned int season_number, SfEpisode *episodes, size_t capacity, size_t *written);
SfProviderResult sf_sc_get_stream(const char *domain, const char *language, const char *media_id, const char *episode_id, SfStream *stream);
SfProviderResult sf_sc_get_tv_shows(const char *domain, const char *language, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written);
SfProviderResult sf_sc_parse_search(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
SfProviderResult sf_sc_parse_archive(const char *, size_t, const char *, const char *, SfMediaItem *, size_t, size_t *);
SfProviderResult sf_sc_parse_details(const char *, size_t, const char *, const char *, SfMediaItem *);
SfProviderResult sf_sc_parse_seasons(const char *, size_t, const char *, const char *, SfSeason *, size_t, size_t *);
SfProviderResult sf_sc_parse_episodes(const char *, size_t, const char *, const char *, unsigned int, SfEpisode *, size_t, size_t *);
#endif
