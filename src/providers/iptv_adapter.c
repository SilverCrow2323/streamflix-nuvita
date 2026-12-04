#include <string.h>

#include "streamflix/iptv.h"
#include "streamflix/iptv_presets.h"
#include "streamflix/provider_registry.h"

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


