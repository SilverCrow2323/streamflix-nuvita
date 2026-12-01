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

static int sf_text_fits(const char *value, size_t maximum, int allow_empty)
{
    size_t index;

    if (value == NULL) {
        return 0;
    }
    for (index = 0u; index <= maximum; ++index) {
        if (value[index] == '\0') {
            return allow_empty || index > 0u;
        }
    }
    return 0;
}

static int sf_provider_id_valid(const char *value)
{
    size_t index;

    if (!sf_text_fits(value, SF_PROVIDER_ID_MAX - 1u, 0)) {
        return 0;
    }
    for (index = 0u; value[index] != '\0'; ++index) {
        const char character = value[index];
        if (!((character >= 'a' && character <= 'z') ||
              (character >= '0' && character <= '9') ||
              character == '-')) {
            return 0;
        }
        if (character == '-' &&
            (index == 0u || value[index + 1u] == '\0' || value[index - 1u] == '-')) {
            return 0;
        }
    }
    return 1;
}

static int sf_language_valid(const char *value)
{
    size_t index;

    if (!sf_text_fits(value, SF_PROVIDER_LANGUAGE_MAX - 1u, 0)) {
        return 0;
    }
    for (index = 0u; value[index] != '\0'; ++index) {
        const char character = value[index];
        if (!((character >= 'a' && character <= 'z') || character == '-')) {
            return 0;
        }
    }
    return 1;
}

int sf_provider_registry_validate(void)
{
    const unsigned int known_capabilities =
        SF_PROVIDER_CAP_HOME | SF_PROVIDER_CAP_SEARCH | SF_PROVIDER_CAP_DETAILS |
        SF_PROVIDER_CAP_MOVIES | SF_PROVIDER_CAP_TV_SHOWS | SF_PROVIDER_CAP_EPISODES |
        SF_PROVIDER_CAP_LIVE | SF_PROVIDER_CAP_STREAMS | SF_PROVIDER_CAP_SUBTITLES;
    size_t index;

    for (index = 0u; index < sf_provider_registry_count(); ++index) {
        const SfProviderDescriptor *provider = &g_providers[index];
        size_t previous;

        if (!sf_provider_id_valid(provider->id) ||
            !sf_text_fits(provider->name, SF_PROVIDER_NAME_MAX - 1u, 0) ||
            !sf_language_valid(provider->language) ||
            provider->kind < SF_PROVIDER_METADATA ||
            provider->kind > SF_PROVIDER_ON_DEMAND ||
            provider->status < SF_PROVIDER_PLANNED ||
            provider->status > SF_PROVIDER_UNSUPPORTED ||
            provider->capabilities == 0u ||
            (provider->capabilities & ~known_capabilities) != 0u) {
            return 0;
        }
        if (provider->kind == SF_PROVIDER_LIVE_TV &&
            (provider->capabilities & SF_PROVIDER_CAP_LIVE) == 0u) {
            return 0;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (strcmp(provider->id, g_providers[previous].id) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

const SfProviderDescriptor *sf_provider_registry_find(const char *provider_id)
{
    size_t i;

    if (!sf_provider_id_valid(provider_id)) {
        return NULL;
    }

    for (i = 0; i < sf_provider_registry_count(); ++i) {
        if (strcmp(g_providers[i].id, provider_id) == 0) {
            return &g_providers[i];
        }
    }

    return NULL;
}
