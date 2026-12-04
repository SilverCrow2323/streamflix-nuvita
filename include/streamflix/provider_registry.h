#ifndef STREAMFLIX_PROVIDER_REGISTRY_H
#define STREAMFLIX_PROVIDER_REGISTRY_H

#include <stddef.h>

#include "streamflix/provider.h"

size_t sf_provider_registry_count(void);
const SfProviderDescriptor *sf_provider_registry_get(size_t index);
const SfProviderDescriptor *sf_provider_registry_find(const char *provider_id);

/* Returns an operational adapter only when native callbacks are implemented. */
const SfProviderAdapter *sf_provider_adapter_find(const char *provider_id);

#endif
