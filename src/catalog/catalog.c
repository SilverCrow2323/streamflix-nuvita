#include "streamflix/catalog.h"

static const SfMediaItem g_placeholder_items[] = {
    { "pending-001", "Catalogue connection pending", 0u, 0u },
    { "pending-002", "Provider adapters not configured", 0u, 0u },
    { "pending-003", "Playback backend not connected", 0u, 0u }
};

size_t sf_catalog_count(void)
{
    return sizeof(g_placeholder_items) / sizeof(g_placeholder_items[0]);
}

const SfMediaItem *sf_catalog_get(size_t index)
{
    if (index >= sf_catalog_count()) {
        return NULL;
    }

    return &g_placeholder_items[index];
}
