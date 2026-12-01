#include <string.h>

#include "streamflix/provider_registry.h"

/*
 * Research targets only. These descriptors intentionally remain PLANNED:
 * no network adapter or playback path is wired to them yet.
 */
static const SfProviderDescriptor g_providers[] = {
    {
        "tmdb",
        "TMDb",
        "it",
        SF_PROVIDER_METADATA,
        SF_PROVIDER_PLANNED,
        SF_PROVIDER_CAP_HOME |
        SF_PROVIDER_CAP_SEARCH |
        SF_PROVIDER_CAP_DETAILS |
        SF_PROVIDER_CAP_MOVIES |
        SF_PROVIDER_CAP_TV_SHOWS
    },
    {
        "pluto-tv-it",
        "Pluto TV Italia",
        "it",
        SF_PROVIDER_LIVE_TV,
        SF_PROVIDER_PLANNED,
        SF_PROVIDER_CAP_HOME |
        SF_PROVIDER_CAP_SEARCH |
        SF_PROVIDER_CAP_LIVE
    }
};

size_t sf_provider_registry_count(void)
{
    return sizeof(g_providers) / sizeof(g_providers[0]);
}

const SfProviderDescriptor *sf_provider_registry_get(size_t index)
{
    if (index >= sf_provider_registry_count()) {
        return NULL;
    }

    return &g_providers[index];
}

const SfProviderDescriptor *sf_provider_registry_find(const char *provider_id)
{
    size_t i;

    if (provider_id == NULL || provider_id[0] == '\0') {
        return NULL;
    }

    for (i = 0; i < sf_provider_registry_count(); ++i) {
        if (strcmp(g_providers[i].id, provider_id) == 0) {
            return &g_providers[i];
        }
    }

    return NULL;
}
