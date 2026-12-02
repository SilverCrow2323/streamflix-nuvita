#include <string.h>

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

static int sf_text_fits(const char *value, size_t max_length, int allow_empty)
{
    size_t index;

    if (value == NULL) {
        return 0;
    }
    for (index = 0u; index <= max_length; ++index) {
        if (value[index] == '\0') {
            return allow_empty || index > 0u;
        }
    }
    return 0;
}

static int sf_query_valid(const char *query)
{
    size_t index;
    int has_visible_character = 0;

    if (!sf_text_fits(query, SF_CATALOG_QUERY_MAX, 0)) {
        return 0;
    }
    for (index = 0u; query[index] != '\0'; ++index) {
        const unsigned char character = (unsigned char)query[index];
        if (character < 0x20u || character == 0x7fu) {
            return 0;
        }
        if (character != (unsigned char)' ') {
            has_visible_character = 1;
        }
    }
    return has_visible_character;
}

static unsigned char sf_ascii_lower(unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int sf_contains_ascii_case_insensitive(const char *text, const char *query)
{
    const char *candidate;

    if (text == NULL || query == NULL || query[0] == '\0') {
        return 0;
    }

    for (candidate = text; *candidate != '\0'; ++candidate) {
        size_t offset = 0;
        while (query[offset] != '\0' &&
               candidate[offset] != '\0' &&
               sf_ascii_lower((unsigned char)candidate[offset]) ==
                   sf_ascii_lower((unsigned char)query[offset])) {
            ++offset;
        }
        if (query[offset] == '\0') {
            return 1;
        }
    }

    return 0;
}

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

const SfMediaItem *sf_catalog_find(const char *provider_id, const char *media_id)
{
    size_t index;

    if (!sf_text_fits(provider_id, SF_PROVIDER_ID_MAX - 1u, 1) ||
        !sf_text_fits(media_id, SF_MEDIA_ID_MAX - 1u, 0)) {
        return NULL;
    }

    for (index = 0; index < sf_catalog_count(); ++index) {
        const SfMediaItem *item = &g_placeholder_items[index];
        if (strcmp(item->provider_id, provider_id) == 0 &&
            strcmp(item->id, media_id) == 0) {
            return item;
        }
    }

    return NULL;
}

size_t sf_catalog_search(
    const char *query,
    SfMediaItem *out_items,
    size_t capacity
)
{
    size_t index;
    size_t written = 0;

    if (!sf_query_valid(query) ||
        out_items == NULL || capacity == 0u) {
        return 0;
    }

    for (index = 0; index < sf_catalog_count() && written < capacity; ++index) {
        const SfMediaItem *item = &g_placeholder_items[index];
        if (sf_contains_ascii_case_insensitive(item->id, query) ||
            sf_contains_ascii_case_insensitive(item->provider_id, query) ||
            sf_contains_ascii_case_insensitive(item->title, query) ||
            sf_contains_ascii_case_insensitive(item->overview, query)) {
            out_items[written] = *item;
            ++written;
        }
    }

    return written;
}
