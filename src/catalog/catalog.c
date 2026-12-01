#include "streamflix/catalog.h"

static const SfMediaItem g_placeholder_items[] = {
    {
        .id = "pending-001",
        .title = "Catalogue connection pending",
        .type = SF_MEDIA_UNKNOWN
    },
    {
        .id = "pending-002",
        .title = "Provider adapters not configured",
        .type = SF_MEDIA_UNKNOWN
    },
    {
        .id = "pending-003",
        .title = "Playback backend not connected",
        .type = SF_MEDIA_UNKNOWN
    }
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
