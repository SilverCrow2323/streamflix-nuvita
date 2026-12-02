#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"

int main(void)
{
    const SfMediaItem *item;
    const SfProviderDescriptor *provider;
    SfMediaItem matches[3];
    size_t written;

    assert(sf_catalog_count() == 3u);
    item = sf_catalog_get(0u);
    assert(item != NULL);
    assert(strcmp(item->id, "pending-001") == 0);
    assert(sf_catalog_get(sf_catalog_count()) == NULL);

    item = sf_catalog_find("", "pending-002");
    assert(item != NULL);
    assert(strcmp(item->title, "Provider adapters not configured") == 0);
    assert(sf_catalog_find("tmdb", "pending-002") == NULL);
    assert(sf_catalog_find(NULL, "pending-002") == NULL);
    assert(sf_catalog_find("", NULL) == NULL);

    written = sf_catalog_search("CATALOGUE", matches, 3u);
    assert(written == 1u);
    assert(strcmp(matches[0].id, "pending-001") == 0);

    written = sf_catalog_search("pending", matches, 1u);
    assert(written == 1u);
    assert(strcmp(matches[0].id, "pending-001") == 0);

    assert(sf_catalog_search("", matches, 3u) == 0u);
    assert(sf_catalog_search("   ", matches, 3u) == 0u);
    assert(sf_catalog_search("pending\\n", matches, 3u) == 0u);
    assert(sf_catalog_search("pending\\x7f", matches, 3u) == 0u);
    assert(sf_catalog_search("caf\xc3\xa9", matches, 3u) == 0u);
    {
        const char invalid_utf8[] = { 'p', 'e', 'n', 'd', 'i', 'n', 'g', (char)0xff, '\0' };
        assert(sf_catalog_search(invalid_utf8, matches, 3u) == 0u);
    }
    assert(sf_catalog_search(NULL, matches, 3u) == 0u);
    assert(sf_catalog_search("provider", NULL, 3u) == 0u);
    assert(sf_catalog_search("provider", matches, 0u) == 0u);

    {
        struct GuardedPair {
            unsigned char before[16];
            SfMediaItem output[2];
            unsigned char after[16];
        } guarded;
        size_t index;

        memset(&guarded, 0xA5, sizeof(guarded));
        written = sf_catalog_search("pending", guarded.output, 2u);
        assert(written == 2u);
        assert(strcmp(guarded.output[0].id, "pending-001") == 0);
        assert(strcmp(guarded.output[1].id, "pending-002") == 0);
        for (index = 0u; index < sizeof(guarded.before); ++index) {
            assert(guarded.before[index] == 0xA5u);
            assert(guarded.after[index] == 0xA5u);
        }
    }

    {
        struct GuardedOutput {
            unsigned char before[16];
            SfMediaItem output;
            unsigned char after[16];
        } guarded;
        size_t index;

        memset(&guarded, 0xA5, sizeof(guarded));
        written = sf_catalog_search("pending", &guarded.output, 1u);
        assert(written == 1u);
        assert(strcmp(guarded.output.id, "pending-001") == 0);
        for (index = 0u; index < sizeof(guarded.before); ++index) {
            assert(guarded.before[index] == 0xA5u);
            assert(guarded.after[index] == 0xA5u);
        }
    }

    {
        char max_query[SF_CATALOG_QUERY_MAX + 1u];
        memset(max_query, 'x', SF_CATALOG_QUERY_MAX);
        max_query[SF_CATALOG_QUERY_MAX] = '\0';
        assert(sf_catalog_search(max_query, matches, 3u) == 0u);
    }

    {
        char long_provider[SF_PROVIDER_ID_MAX + 1u];
        char long_media[SF_MEDIA_ID_MAX + 1u];
        memset(long_provider, 'p', sizeof(long_provider) - 1u);
        memset(long_media, 'm', sizeof(long_media) - 1u);
        long_provider[sizeof(long_provider) - 1u] = '\0';
        long_media[sizeof(long_media) - 1u] = '\0';
        assert(sf_catalog_find(long_provider, "pending-001") == NULL);
        assert(sf_catalog_find("", long_media) == NULL);
    }

    {
        char long_query[SF_CATALOG_QUERY_MAX + 2u];
        memset(long_query, 'x', sizeof(long_query) - 1u);
        long_query[sizeof(long_query) - 1u] = '\0';
        memset(&matches[0], 0, sizeof(matches[0]));
        memcpy(matches[0].id, "sentinel", sizeof("sentinel"));
        assert(sf_catalog_search(long_query, matches, 3u) == 0u);
        assert(strcmp(matches[0].id, "sentinel") == 0);
    }


    {
        /* These contain real control bytes, not the two-character escape spellings. */
        assert(sf_catalog_search("pending\n", matches, 3u) == 0u);
        assert(sf_catalog_search("pending\r", matches, 3u) == 0u);
        assert(sf_catalog_search("pending\t", matches, 3u) == 0u);
        assert(sf_catalog_search("pending\x7f", matches, 3u) == 0u);
    }

    assert(sf_provider_registry_count() == 2u);
    assert(sf_provider_registry_validate() == 1);
    provider = sf_provider_registry_find("tmdb");
    assert(provider != NULL);
    assert(provider->kind == SF_PROVIDER_METADATA);
    assert(provider->status == SF_PROVIDER_PLANNED);
    assert(sf_provider_registry_find("pluto-tv-it") != NULL);
    assert(sf_provider_registry_find("missing") == NULL);
    assert(sf_provider_registry_find(NULL) == NULL);
    assert(sf_provider_registry_find("TMDB") == NULL);
    assert(sf_provider_registry_find("../tmdb") == NULL);
    assert(sf_provider_registry_find("-tmdb") == NULL);
    assert(sf_provider_registry_find("tmdb-") == NULL);
    assert(sf_provider_registry_find("tmdb--alias") == NULL);
    assert(sf_provider_registry_find("tmdb_alias") == NULL);
    assert(sf_provider_registry_find("tmdb.alias") == NULL);
    assert(sf_provider_registry_find("tmdb/alias") == NULL);
    {
        char long_id[SF_PROVIDER_ID_MAX + 1u];
        memset(long_id, 'a', sizeof(long_id) - 1u);
        long_id[sizeof(long_id) - 1u] = '\0';
        assert(sf_provider_registry_find(long_id) == NULL);
    }
    assert(sf_provider_registry_get(sf_provider_registry_count()) == NULL);

    return 0;
}
