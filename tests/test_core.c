#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"

static void test_catalogue(void)
{
    size_t count = sf_catalog_count();
    const SfMediaItem *first;

    assert(count == 3);
    first = sf_catalog_get(0);
    assert(first != NULL);
    assert(strcmp(first->id, "pending-001") == 0);
    assert(first->type == SF_MEDIA_UNKNOWN);
    assert(sf_catalog_get(count) == NULL);
}

static void test_provider_registry(void)
{
    const SfProviderDescriptor *tmdb;
    const SfProviderDescriptor *pluto;

    assert(sf_provider_registry_count() == 2);
    tmdb = sf_provider_registry_find("tmdb");
    pluto = sf_provider_registry_find("pluto-tv-it");

    assert(tmdb != NULL);
    assert(strcmp(tmdb->name, "TMDb") == 0);
    assert(tmdb->kind == SF_PROVIDER_METADATA);
    assert(tmdb->status == SF_PROVIDER_PLANNED);
    assert((tmdb->capabilities & SF_PROVIDER_CAP_SEARCH) != 0);
    assert((tmdb->capabilities & SF_PROVIDER_CAP_STREAMS) == 0);

    assert(pluto != NULL);
    assert(strcmp(pluto->language, "it") == 0);
    assert(pluto->kind == SF_PROVIDER_LIVE_TV);
    assert(pluto->status == SF_PROVIDER_PLANNED);
    assert((pluto->capabilities & SF_PROVIDER_CAP_LIVE) != 0);

    assert(sf_provider_registry_find("not-a-provider") == NULL);
    assert(sf_provider_registry_find(NULL) == NULL);
    assert(sf_provider_registry_find("") == NULL);
    assert(sf_provider_registry_get(sf_provider_registry_count()) == NULL);
}

int main(void)
{
    test_catalogue();
    test_provider_registry();
    puts("Streamflix NuVita core tests: OK");
    return 0;
}
