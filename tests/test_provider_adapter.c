#include <stdio.h>
#include <string.h>

#include "streamflix/provider_registry.h"
#include "streamflix/streamingcommunity.h"

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "adapter check failed %s:%d: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

static int g_seen_language;
static int g_seen_page;

SfProviderResult sf_sc_get_movies(const char *domain, const char *language,
    unsigned int page, SfMediaItem *items, size_t capacity, size_t *written)
{
    if (strcmp(domain, "streamingunity.fun") || capacity < 1 || !items || !written)
        return SF_PROVIDER_ERR_PARSE;
    g_seen_language = strcmp(language, "it") == 0 ? 1 : 2;
    g_seen_page = (int)page;
    memset(items, 0, sizeof(*items));
    snprintf(items[0].id, sizeof(items[0].id), "movie-42");
    *written = 1;
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_tv_shows(const char *domain, const char *language,
    unsigned int page, SfMediaItem *items, size_t capacity, size_t *written)
{
    return sf_sc_get_movies(domain, language, page, items, capacity, written);
}

SfProviderResult sf_sc_search(const char *domain, const char *language,
    const char *query, unsigned int page, SfMediaItem *items, size_t capacity, size_t *written)
{
    if (!query || strcmp(query, "Dune")) return SF_PROVIDER_ERR_PARSE;
    return sf_sc_get_movies(domain, language, page, items, capacity, written);
}

SfProviderResult sf_sc_get_details(const char *domain, const char *language,
    const char *media_id, SfMediaItem *item)
{
    if (!domain || !language || !media_id || !item) return SF_PROVIDER_ERR_PARSE;
    memset(item, 0, sizeof(*item));
    snprintf(item->id, sizeof(item->id), "%s", media_id);
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_seasons(const char *domain, const char *language,
    const char *media_id, SfSeason *seasons, size_t capacity, size_t *written)
{
    if (!domain || !language || !media_id || !seasons || capacity < 1 || !written)
        return SF_PROVIDER_ERR_PARSE;
    memset(seasons, 0, sizeof(*seasons));
    seasons[0].season_number = 1;
    *written = 1;
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_episodes(const char *domain, const char *language,
    const char *media_id, unsigned int season, SfEpisode *episodes,
    size_t capacity, size_t *written)
{
    if (!domain || !language || !media_id || season != 1 || !episodes ||
        capacity < 1 || !written) return SF_PROVIDER_ERR_PARSE;
    memset(episodes, 0, sizeof(*episodes));
    snprintf(episodes[0].id, sizeof(episodes[0].id), "episode-9");
    *written = 1;
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_stream(const char *domain, const char *language,
    const char *media_id, const char *episode_id, SfStream *stream)
{
    if (!domain || !language || !media_id || !stream) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    snprintf(stream->url, sizeof(stream->url), "https://cdn.example.test/master.m3u8");
    stream->protocol = SF_STREAM_HLS;
    if (episode_id && strcmp(episode_id, "episode-9")) return SF_PROVIDER_ERR_PARSE;
    return SF_PROVIDER_OK;
}

int main(void)
{
    const SfProviderAdapter *it = sf_provider_adapter_find("streaming-community-it");
    const SfProviderAdapter *en = sf_provider_adapter_find("streaming-community-en");
    const SfProviderAdapter *missing = sf_provider_adapter_find("fanpelis");
    SfCategory categories[2];
    SfMediaItem items[2], detail;
    SfSeason seasons[2];
    SfEpisode episodes[2];
    SfServerCandidate servers[2];
    SfStream stream;
    size_t written = 0;

    CHECK(it && it->descriptor && it->ops && it->context);
    CHECK(en && en->descriptor && en->ops && en->context);
    CHECK(missing == NULL);
    CHECK(strcmp(it->descriptor->language, "it") == 0);
    CHECK(strcmp(en->descriptor->language, "en") == 0);
    CHECK((it->descriptor->capabilities & SF_PROVIDER_CAP_STREAMS) != 0);

    CHECK(it->ops->get_home(it->context, categories, 2, &written) == SF_PROVIDER_OK);
    CHECK(written == 2 && strcmp(categories[0].id, "movies") == 0);
    CHECK(it->ops->get_home(it->context, categories, 1, &written) == SF_PROVIDER_ERR_CAPACITY);
    CHECK(it->ops->get_category(it->context, "movies", 3, items, 2, &written) == SF_PROVIDER_OK);
    CHECK(written == 1 && g_seen_language == 1 && g_seen_page == 3);
    CHECK(strcmp(items[0].provider_id, "streaming-community-it") == 0);
    CHECK(it->ops->get_category(it->context, "tv", 4, items, 2, &written) == SF_PROVIDER_OK);
    CHECK(strcmp(items[0].provider_id, "streaming-community-it") == 0);
    CHECK(it->ops->search(it->context, "Dune", 2, items, 2, &written) == SF_PROVIDER_OK);
    CHECK(strcmp(items[0].provider_id, "streaming-community-it") == 0);
    CHECK(it->ops->get_details(it->context, "42-dune", &detail) == SF_PROVIDER_OK);
    CHECK(strcmp(detail.provider_id, "streaming-community-it") == 0);
    CHECK(it->ops->get_seasons(it->context, "42-dune", seasons, 2, &written) == SF_PROVIDER_OK);
    CHECK(written == 1 && seasons[0].season_number == 1);
    CHECK(it->ops->get_episodes(it->context, "42-dune", 1, episodes, 2, &written) == SF_PROVIDER_OK);
    CHECK(written == 1 && strcmp(episodes[0].id, "episode-9") == 0);
    CHECK(it->ops->get_episodes(it->context, "42-dune", -1, episodes, 2, &written) == SF_PROVIDER_ERR_PARSE);
    CHECK(it->ops->get_servers(it->context, "42-dune", "episode-9", servers, 2, &written) == SF_PROVIDER_OK);
    CHECK(written == 1 && strcmp(servers[0].id, "vixcloud") == 0);
    CHECK(strcmp(servers[0].media_id, "42-dune") == 0);
    CHECK(strcmp(servers[0].episode_id, "episode-9") == 0);
    CHECK(it->ops->get_video(it->context, &servers[0], &stream) == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(strcmp(stream.url, "https://cdn.example.test/master.m3u8") == 0);
    CHECK(it->ops->get_servers(it->context, "42-dune", NULL, servers, 0, &written) == SF_PROVIDER_ERR_CAPACITY);
    puts("StreamingCommunity provider adapter tests: OK");
    return 0;
}
