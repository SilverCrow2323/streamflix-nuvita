#include <string.h>

#include "streamflix/dailymotion.h"
#include "streamflix/extractor_registry.h"

static SfProviderResult sf_direct_hls_extract(
    void *context, const char *server_url, SfStream *stream
)
{
    (void)context;
    return sf_extractor_resolve_direct_hls(server_url, stream);
}

static SfProviderResult sf_dailymotion_extract_adapter(
    void *context, const char *server_url, SfStream *stream
)
{
    (void)context;
    return sf_dailymotion_extract(server_url, stream);
}

static const char *const g_dailymotion_aliases[] = {
    "www.dailymotion.com",
    "geo.dailymotion.com"
};

static const SfExtractorOps g_direct_hls_ops = {
    "Direct HTTPS HLS",
    NULL,
    NULL,
    0,
    sf_direct_hls_extract,
    NULL
};

static const SfExtractorOps g_dailymotion_ops = {
    "Dailymotion",
    "dailymotion.com",
    g_dailymotion_aliases,
    sizeof(g_dailymotion_aliases) / sizeof(g_dailymotion_aliases[0]),
    sf_dailymotion_extract_adapter,
    NULL
};

static SfExtractorAdapter g_direct_hls_adapter = { NULL, &g_direct_hls_ops };
static SfExtractorAdapter g_dailymotion_adapter = { NULL, &g_dailymotion_ops };

const SfExtractorAdapter *sf_extractor_adapter_find(const char *extractor_id)
{
    SfExtractorAdapter *adapter = NULL;
    if (extractor_id == NULL) return NULL;
    if (strcmp(extractor_id, "direct-hls") == 0) adapter = &g_direct_hls_adapter;
    else if (strcmp(extractor_id, "dailymotion") == 0) adapter = &g_dailymotion_adapter;
    if (adapter == NULL) return NULL;
    adapter->descriptor = sf_extractor_registry_find(extractor_id);
    return adapter->descriptor != NULL ? adapter : NULL;
}
