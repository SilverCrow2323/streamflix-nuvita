#include <stdio.h>
#include <string.h>

#include "streamflix/provider_registry.h"
#include "streamflix/streamingcommunity.h"
#include "streamflix/streamingcommunity_adapter.h"

#define SF_SC_DEFAULT_DOMAIN "streamingunity.fun"

typedef struct {
    const char *provider_id;
    const char *language;
    const char *domain;
} SfScAdapterContext;

static SfScAdapterContext g_sc_it = {
    "streaming-community-it", "it", SF_SC_DEFAULT_DOMAIN
};
static SfScAdapterContext g_sc_en = {
    "streaming-community-en", "en", SF_SC_DEFAULT_DOMAIN
};

static void sc_tag_items(
    const SfScAdapterContext *sc, SfMediaItem *items, size_t count
)
{
    size_t i;
    if (sc == NULL || items == NULL) return;
    for (i = 0; i < count; ++i)
        snprintf(items[i].provider_id, sizeof(items[i].provider_id), "%s", sc->provider_id);
}

static SfProviderResult sc_get_home(
    void *context, SfCategory *categories, size_t capacity, size_t *written
)
{
    (void)context;
    if (written == NULL || (categories == NULL && capacity != 0))
        return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    if (capacity < 2) return SF_PROVIDER_ERR_CAPACITY;
    memset(categories, 0, sizeof(*categories) * 2u);
    snprintf(categories[0].id, sizeof(categories[0].id), "movies");
    snprintf(categories[0].name, sizeof(categories[0].name), "Movies");
    snprintf(categories[1].id, sizeof(categories[1].id), "tv");
    snprintf(categories[1].name, sizeof(categories[1].name), "TV Shows");
    *written = 2;
    return SF_PROVIDER_OK;
}

static SfProviderResult sc_get_movies(
    void *context, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    SfProviderResult result;
    if (sc == NULL || written == NULL) return SF_PROVIDER_ERR_PARSE;
    result = sf_sc_get_movies(sc->domain, sc->language, page, items, capacity, written);
    if (result == SF_PROVIDER_OK) sc_tag_items(sc, items, *written);
    return result;
}

static SfProviderResult sc_get_tv_shows(
    void *context, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    SfProviderResult result;
    if (sc == NULL || written == NULL) return SF_PROVIDER_ERR_PARSE;
    result = sf_sc_get_tv_shows(sc->domain, sc->language, page, items, capacity, written);
    if (result == SF_PROVIDER_OK) sc_tag_items(sc, items, *written);
    return result;
}

static SfProviderResult sc_get_category(
    void *context, const char *category_id, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
)
{
    if (category_id == NULL) return SF_PROVIDER_ERR_PARSE;
    if (strcmp(category_id, "movies") == 0)
        return sc_get_movies(context, page, items, capacity, written);
    if (strcmp(category_id, "tv") == 0)
        return sc_get_tv_shows(context, page, items, capacity, written);
    if (written != NULL) *written = 0;
    return SF_PROVIDER_ERR_UNSUPPORTED;
}

static SfProviderResult sc_search(
    void *context, const char *query, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    SfProviderResult result;
    if (sc == NULL || written == NULL) return SF_PROVIDER_ERR_PARSE;
    result = sf_sc_search(sc->domain, sc->language, query, page, items, capacity, written);
    if (result == SF_PROVIDER_OK) sc_tag_items(sc, items, *written);
    return result;
}

static SfProviderResult sc_get_details(
    void *context, const char *media_id, SfMediaItem *item
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    SfProviderResult result;
    if (sc == NULL || item == NULL) return SF_PROVIDER_ERR_PARSE;
    result = sf_sc_get_details(sc->domain, sc->language, media_id, item);
    if (result == SF_PROVIDER_OK)
        snprintf(item->provider_id, sizeof(item->provider_id), "%s", sc->provider_id);
    return result;
}

static SfProviderResult sc_get_seasons(
    void *context, const char *media_id, SfSeason *seasons,
    size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    if (sc == NULL) return SF_PROVIDER_ERR_PARSE;
    return sf_sc_get_seasons(sc->domain, sc->language, media_id, seasons, capacity, written);
}

static SfProviderResult sc_get_episodes(
    void *context, const char *media_id, int season_number,
    SfEpisode *episodes, size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    if (sc == NULL || season_number < 0) return SF_PROVIDER_ERR_PARSE;
    return sf_sc_get_episodes(sc->domain, sc->language, media_id,
        (unsigned int)season_number, episodes, capacity, written);
}

static SfProviderResult sc_get_servers(
    void *context, const char *media_id, const char *episode_id,
    SfServerCandidate *servers, size_t capacity, size_t *written
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    if (written == NULL || sc == NULL || media_id == NULL || media_id[0] == '\0' ||
        (servers == NULL && capacity != 0))
        return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    if (capacity == 0) return SF_PROVIDER_ERR_CAPACITY;
    if (strlen(media_id) >= sizeof(servers[0].media_id) ||
        (episode_id != NULL && strlen(episode_id) >= sizeof(servers[0].episode_id)))
        return SF_PROVIDER_ERR_CAPACITY;

    memset(&servers[0], 0, sizeof(servers[0]));
    snprintf(servers[0].id, sizeof(servers[0].id), "%s", "vixcloud");
    snprintf(servers[0].label, sizeof(servers[0].label), "%s", "Vixcloud");
    snprintf(servers[0].media_id, sizeof(servers[0].media_id), "%s", media_id);
    if (episode_id != NULL)
        snprintf(servers[0].episode_id, sizeof(servers[0].episode_id), "%s", episode_id);
    *written = 1;
    return SF_PROVIDER_OK;
}

static SfProviderResult sc_get_video(
    void *context, const SfServerCandidate *server, SfStream *stream
)
{
    const SfScAdapterContext *sc = (const SfScAdapterContext *)context;
    if (sc == NULL || server == NULL || stream == NULL ||
        strcmp(server->id, "vixcloud") != 0 || server->media_id[0] == '\0')
        return SF_PROVIDER_ERR_PARSE;
    return sf_sc_get_stream(sc->domain, sc->language, server->media_id,
        server->episode_id[0] != '\0' ? server->episode_id : NULL, stream);
}

static const SfProviderOps g_sc_ops = {
    sc_get_home,
    sc_get_movies,
    sc_get_tv_shows,
    sc_get_category,
    sc_search,
    sc_get_details,
    sc_get_seasons,
    sc_get_episodes,
    sc_get_servers,
    sc_get_video
};

static SfProviderAdapter g_sc_it_adapter = {
    NULL, &g_sc_ops, &g_sc_it
};
static SfProviderAdapter g_sc_en_adapter = {
    NULL, &g_sc_ops, &g_sc_en
};

const SfProviderAdapter *sf_streamingcommunity_adapter_find(const char *provider_id)
{
    SfProviderAdapter *adapter = NULL;
    if (provider_id == NULL) return NULL;
    if (strcmp(provider_id, g_sc_it.provider_id) == 0) adapter = &g_sc_it_adapter;
    else if (strcmp(provider_id, g_sc_en.provider_id) == 0) adapter = &g_sc_en_adapter;
    if (adapter == NULL) return NULL;
    adapter->descriptor = sf_provider_registry_find(provider_id);
    return adapter->descriptor != NULL ? adapter : NULL;
}

const SfProviderAdapter *sf_provider_adapter_find(const char *provider_id)
{
    return sf_streamingcommunity_adapter_find(provider_id);
}
