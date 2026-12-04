#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jansson.h>
#include <psp2/io/stat.h>

#include "streamflix/favorites.h"
#include "streamflix/persist.h"

#define SF_FAVORITES_PATH "ux0:data/streamflix-nuvita/favorites.json"
#define SF_FAVORITES_BUFFER (128u * 1024u)

static SfMediaItem g_favorites[SF_FAVORITES_MAX];
static size_t g_favorites_count;
static char g_favorites_buffer[SF_FAVORITES_BUFFER];

static void sf_copy_field(char *destination, size_t capacity, json_t *value)
{
    const char *source;

    if (capacity == 0) {
        return;
    }
    destination[0] = '\0';
    if (!json_is_string(value)) {
        return;
    }
    source = json_string_value(value);
    if (source != NULL) {
        snprintf(destination, capacity, "%s", source);
    }
}

static int sf_favorite_matches(const SfMediaItem *left, const SfMediaItem *right)
{
    return left != NULL && right != NULL &&
        strcmp(left->id, right->id) == 0 &&
        strcmp(left->provider_id, right->provider_id) == 0;
}

static int sf_favorites_document_valid(const char *data, size_t size, void *context)
{
    json_t *root = json_loadb(data, size, JSON_REJECT_DUPLICATES, NULL);
    int valid = json_is_array(root);
    (void)context;
    if (root != NULL) {
        json_decref(root);
    }
    return valid;
}

static SfProviderResult sf_favorites_save(void)
{
    json_t *root = json_array();
    char *serialized;
    size_t i;
    size_t length;
    int stored;

    if (root == NULL) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    for (i = 0; i < g_favorites_count; ++i) {
        const SfMediaItem *item = &g_favorites[i];
        json_t *entry = json_object();

        if (entry == NULL ||
            json_object_set_new(entry, "id", json_string(item->id)) < 0 ||
            json_object_set_new(entry, "provider_id", json_string(item->provider_id)) < 0 ||
            json_object_set_new(entry, "title", json_string(item->title)) < 0 ||
            json_object_set_new(entry, "overview", json_string(item->overview)) < 0 ||
            json_object_set_new(entry, "poster_url", json_string(item->poster_url)) < 0 ||
            json_object_set_new(entry, "backdrop_url", json_string(item->backdrop_url)) < 0 ||
            json_object_set_new(entry, "year", json_integer(item->year)) < 0 ||
            json_object_set_new(entry, "duration", json_integer(item->duration_minutes)) < 0 ||
            json_object_set_new(entry, "rating", json_integer(item->rating_tenths)) < 0 ||
            json_object_set_new(entry, "type", json_integer(item->type)) < 0 ||
            json_array_append_new(root, entry) < 0) {
            if (entry != NULL) {
                json_decref(entry);
            }
            json_decref(root);
            return SF_PROVIDER_ERR_CAPACITY;
        }
    }

    serialized = json_dumps(root, JSON_COMPACT);
    json_decref(root);
    if (serialized == NULL) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    length = strlen(serialized);
    if (length >= SF_FAVORITES_BUFFER) {
        free(serialized);
        return SF_PROVIDER_ERR_CAPACITY;
    }

    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    stored = sf_persist_write(SF_FAVORITES_PATH, serialized, length);
    free(serialized);
    if (stored != 0) {
        return SF_PROVIDER_ERR_NETWORK;
    }

    return SF_PROVIDER_OK;
}

SfProviderResult sf_favorites_load(void)
{
    size_t bytes = 0;
    int loaded;
    json_error_t error;
    json_t *root;
    size_t i;

    g_favorites_count = 0;
    memset(g_favorites, 0, sizeof(g_favorites));

    /* Falls back to favorites.json.tmp / .bak after an interrupted save. */
    loaded = sf_persist_read(SF_FAVORITES_PATH, g_favorites_buffer,
        sizeof(g_favorites_buffer), &bytes, sf_favorites_document_valid, NULL, NULL);
    if (loaded == 0) {
        return SF_PROVIDER_OK;
    }
    if (loaded < 0) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(g_favorites_buffer, bytes,
        JSON_REJECT_DUPLICATES, &error);
    if (!json_is_array(root)) {
        if (root != NULL) {
            json_decref(root);
        }
        return SF_PROVIDER_ERR_PARSE;
    }

    for (i = 0; i < json_array_size(root) &&
         g_favorites_count < SF_FAVORITES_MAX; ++i) {
        json_t *entry = json_array_get(root, i);
        json_t *type_value;
        json_t *year_value;
        json_t *duration_value;
        json_t *rating_value;
        SfMediaItem item;

        if (!json_is_object(entry)) {
            continue;
        }

        memset(&item, 0, sizeof(item));
        sf_copy_field(item.id, sizeof(item.id), json_object_get(entry, "id"));
        sf_copy_field(item.provider_id, sizeof(item.provider_id),
            json_object_get(entry, "provider_id"));
        sf_copy_field(item.title, sizeof(item.title),
            json_object_get(entry, "title"));
        sf_copy_field(item.overview, sizeof(item.overview),
            json_object_get(entry, "overview"));
        sf_copy_field(item.poster_url, sizeof(item.poster_url),
            json_object_get(entry, "poster_url"));
        sf_copy_field(item.backdrop_url, sizeof(item.backdrop_url),
            json_object_get(entry, "backdrop_url"));

        type_value = json_object_get(entry, "type");
        year_value = json_object_get(entry, "year");
        duration_value = json_object_get(entry, "duration");
        rating_value = json_object_get(entry, "rating");

        if (item.id[0] == '\0' || item.provider_id[0] == '\0' ||
            item.title[0] == '\0' || !json_is_integer(type_value)) {
            continue;
        }

        item.type = (SfMediaType)json_integer_value(type_value);
        if (item.type < SF_MEDIA_MOVIE || item.type > SF_MEDIA_LIVE_CHANNEL) {
            continue;
        }
        if (json_is_integer(year_value)) {
            json_int_t year = json_integer_value(year_value);
            if (year >= 1888 && year <= 2200) {
                item.year = (unsigned short)year;
            }
        }
        if (json_is_integer(duration_value)) {
            json_int_t duration = json_integer_value(duration_value);
            if (duration > 0 && duration <= 1000) {
                item.duration_minutes = (unsigned short)duration;
            }
        }
        if (json_is_integer(rating_value)) {
            json_int_t rating = json_integer_value(rating_value);
            if (rating >= 0 && rating <= 100) {
                item.rating_tenths = (unsigned char)rating;
            }
        }

        if (!sf_favorites_contains(&item)) {
            g_favorites[g_favorites_count++] = item;
        }
    }

    json_decref(root);
    return SF_PROVIDER_OK;
}

size_t sf_favorites_count(void)
{
    return g_favorites_count;
}

const SfMediaItem *sf_favorites_get(size_t index)
{
    return index < g_favorites_count ? &g_favorites[index] : NULL;
}

int sf_favorites_contains(const SfMediaItem *item)
{
    size_t i;
    if (item == NULL) {
        return 0;
    }
    for (i = 0; i < g_favorites_count; ++i) {
        if (sf_favorite_matches(&g_favorites[i], item)) {
            return 1;
        }
    }
    return 0;
}

SfProviderResult sf_favorites_toggle(const SfMediaItem *item)
{
    size_t i;

    if (item == NULL || item->id[0] == '\0' ||
        item->provider_id[0] == '\0' || item->title[0] == '\0') {
        return SF_PROVIDER_ERR_PARSE;
    }

    for (i = 0; i < g_favorites_count; ++i) {
        if (sf_favorite_matches(&g_favorites[i], item)) {
            SfMediaItem removed = g_favorites[i];
            SfProviderResult result;

            if (i + 1 < g_favorites_count) {
                memmove(&g_favorites[i], &g_favorites[i + 1],
                    (g_favorites_count - i - 1) * sizeof(g_favorites[0]));
            }
            --g_favorites_count;
            memset(&g_favorites[g_favorites_count], 0, sizeof(g_favorites[0]));
            result = sf_favorites_save();
            if (result != SF_PROVIDER_OK) {
                memmove(&g_favorites[i + 1], &g_favorites[i],
                    (g_favorites_count - i) * sizeof(g_favorites[0]));
                g_favorites[i] = removed;
                ++g_favorites_count;
            }
            return result;
        }
    }

    if (g_favorites_count >= SF_FAVORITES_MAX) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    g_favorites[g_favorites_count++] = *item;
    {
        SfProviderResult result = sf_favorites_save();
        if (result != SF_PROVIDER_OK) {
            --g_favorites_count;
            memset(&g_favorites[g_favorites_count], 0,
                sizeof(g_favorites[0]));
        }
        return result;
    }
}
