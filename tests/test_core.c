#include <stdio.h>
#include <string.h>

#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_catalogue(void)
{
    size_t count = sf_catalog_count();
    const SfMediaItem *first;

    CHECK(count == 3);
    first = sf_catalog_get(0);
    CHECK(first != NULL);
    CHECK(strcmp(first->id, "pending-001") == 0);
    CHECK(first->type == SF_MEDIA_UNKNOWN);
    CHECK(sf_catalog_get(count) == NULL);
    return 0;
}

static int test_provider_registry(void)
{
    const SfProviderDescriptor *tmdb;
    const SfProviderDescriptor *pluto;

    CHECK(sf_provider_registry_count() == 2);
    tmdb = sf_provider_registry_find("tmdb");
    pluto = sf_provider_registry_find("pluto-tv-it");

    CHECK(tmdb != NULL);
    CHECK(strcmp(tmdb->name, "TMDb") == 0);
    CHECK(tmdb->kind == SF_PROVIDER_METADATA);
    CHECK(tmdb->status == SF_PROVIDER_PLANNED);
    CHECK((tmdb->capabilities & SF_PROVIDER_CAP_SEARCH) != 0);
    CHECK((tmdb->capabilities & SF_PROVIDER_CAP_STREAMS) == 0);

    CHECK(pluto != NULL);
    CHECK(strcmp(pluto->language, "it") == 0);
    CHECK(pluto->kind == SF_PROVIDER_LIVE_TV);
    CHECK(pluto->status == SF_PROVIDER_PLANNED);
    CHECK((pluto->capabilities & SF_PROVIDER_CAP_LIVE) != 0);

    CHECK(sf_provider_registry_find("not-a-provider") == NULL);
    CHECK(sf_provider_registry_find(NULL) == NULL);
    CHECK(sf_provider_registry_find("") == NULL);
    CHECK(sf_provider_registry_get(sf_provider_registry_count()) == NULL);
    return 0;
}

int main(void)
{
    if (test_catalogue() != 0 || test_provider_registry() != 0) {
        return 1;
    }

    puts("Streamflix NuVita core tests: OK");
    return 0;
}
