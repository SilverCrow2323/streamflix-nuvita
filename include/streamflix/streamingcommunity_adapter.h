#ifndef STREAMFLIX_STREAMINGCOMMUNITY_ADAPTER_H
#define STREAMFLIX_STREAMINGCOMMUNITY_ADAPTER_H

#include "streamflix/provider.h"

/* Stable provider adapter IDs: streaming-community-it / streaming-community-en. */
const SfProviderAdapter *sf_streamingcommunity_adapter_find(const char *provider_id);

#endif
