#include <string.h>

#include "streamflix/http.h"
#include "streamflix/iptv.h"
#include "streamflix/iptv_presets.h"
#include "streamflix/provider_registry.h"

static char g_iptv_remote_body[SF_IPTV_REMOTE_BODY_MAX];
static char g_iptv_epg_body[SF_IPTV_REMOTE_BODY_MAX];

typedef struct {
    const char *provider_id;
    const char *preset_id;
} SfIptvProviderMap;

static const SfIptvProviderMap g_iptv_provider_map[] = {
    { "iptv-org", "iptv-org" },
    { "iptv-org-news", "iptv-org-news" },
    { "iptv-org-sports", "iptv-org-sports" },
    { "iptv-org-documentary", "iptv-org-documentary" },
    { "iptv-org-movies", "iptv-org-movies" },
    { "iptv-org-kids", "iptv-org-kids" },
    { "iptv-org-music", "iptv-org-music" },
    { "iptv-org-english", "iptv-org-english" },
    { "iptv-spain", "iptv-spain" },
    { "pluto-tv-it", "pluto-tv-it" },
    { "pluto-tv-us", "pluto-tv-us" },
    { "pluto-tv-es", "pluto-tv-es" },
    { "pluto-tv-fr", "pluto-tv-fr" },
    { "pluto-tv-de", "pluto-tv-de" },
    { "pluto-tv-mx", "pluto-tv-mx" },
    { "pluto-tv-ar", "pluto-tv-ar" }
};

const SfIptvProviderAdapter *sf_iptv_provider_adapter_find(const char *provider_id)
{
    static SfIptvProviderAdapter adapter;
    size_t i;
    if (provider_id == NULL || provider_id[0] == '\\0') return NULL;
    for (i = 0; i < sizeof(g_iptv_provider_map) / sizeof(g_iptv_provider_map[0]); ++i) {
        if (strcmp(provider_id, g_iptv_provider_map[i].provider_id) == 0) {
            const SfProviderDescriptor *descriptor =
                sf_provider_registry_find(provider_id);
            const SfIptvPreset *preset =
                sf_iptv_presets_find(g_iptv_provider_map[i].preset_id);
            if (descriptor == NULL || descriptor->kind != SF_PROVIDER_LIVE_TV ||
                preset == NULL) return NULL;
            adapter.descriptor = descriptor;
            adapter.preset_id = g_iptv_provider_map[i].preset_id;
            return &adapter;
        }
    }
    return NULL;
}

SfProviderResult sf_iptv_load_provider(const char *provider_id,
    SfIptvChannel *channels, size_t capacity, size_t *written)
{
    const SfIptvProviderAdapter *adapter =
        sf_iptv_provider_adapter_find(provider_id);
    if (written == NULL) return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    if (adapter == NULL) return SF_PROVIDER_ERR_NOT_IMPLEMENTED;
    return sf_iptv_load_preset(adapter->preset_id, channels, capacity, written);
}

SfProviderResult sf_iptv_load_epg(const char *url,
    SfXmltvProgramme *programmes, size_t capacity, size_t *written)
{
    size_t body_size = 0;
    int status = 0;
    SfProviderResult result;
    if (written == NULL || (programmes == NULL && capacity != 0) ||
        url == NULL || !sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    result = sf_http_get(url, NULL, g_iptv_epg_body, sizeof(g_iptv_epg_body),
        &body_size, &status);
    if (result != SF_PROVIDER_OK || status < 200 || status >= 300)
        return result == SF_PROVIDER_ERR_CAPACITY ? result : SF_PROVIDER_ERR_NETWORK;
    {
        int parsed = sf_xmltv_parse(g_iptv_epg_body, body_size,
            programmes, capacity, written);
        if (parsed == 0) return SF_PROVIDER_OK;
        return parsed == -2 ? SF_PROVIDER_ERR_CAPACITY : SF_PROVIDER_ERR_PARSE;
    }
}


SfProviderResult sf_iptv_load_preset(const char *preset_id,
                       SfIptvChannel *channels, size_t capacity, size_t *written)
{
    const SfIptvPreset *preset;
    size_t body_size = 0;
    int status = 0;
    SfProviderResult result;

    if (written == NULL) return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    if (preset_id == NULL || (channels == NULL && capacity != 0)) return SF_PROVIDER_ERR_PARSE;

    preset = sf_iptv_presets_find(preset_id);
    if (preset == NULL || !sf_http_url_is_allowed(preset->playlist_url)) return SF_PROVIDER_ERR_PARSE;

    result = sf_http_get(preset->playlist_url, NULL,
        g_iptv_remote_body, sizeof(g_iptv_remote_body), &body_size, &status);
    if (result != SF_PROVIDER_OK || status < 200 || status >= 300) return result == SF_PROVIDER_ERR_CAPACITY ? result : SF_PROVIDER_ERR_NETWORK;

    {
        int parsed = sf_iptv_parse_m3u(g_iptv_remote_body, body_size,
            channels, capacity, written);
        if (parsed == 0) return SF_PROVIDER_OK;
        return parsed == -2 ? SF_PROVIDER_ERR_CAPACITY : SF_PROVIDER_ERR_PARSE;
    }
}
