#include <stdio.h>
#include <string.h>

#include "streamflix/extractor_registry.h"

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "extractor adapter check failed %s:%d: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

SfProviderResult sf_dailymotion_extract(const char *link, SfStream *stream)
{
    if (link == NULL || strcmp(link, "https://www.dailymotion.com/video/x123") != 0 ||
        stream == NULL) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    snprintf(stream->url, sizeof(stream->url), "https://cdn.example.test/dm/master.m3u8");
    stream->protocol = SF_STREAM_HLS;
    return SF_PROVIDER_OK;
}

int main(void)
{
    const SfExtractorAdapter *direct = sf_extractor_adapter_find("direct-hls");
    const SfExtractorAdapter *dm = sf_extractor_adapter_find("dailymotion");
    const SfExtractorAdapter *unknown = sf_extractor_adapter_find("filemoon");
    SfStream stream;

    CHECK(direct && direct->descriptor && direct->ops && direct->ops->extract);
    CHECK(dm && dm->descriptor && dm->ops && dm->ops->extract);
    CHECK(unknown == NULL);
    CHECK(strcmp(direct->descriptor->upstream_class, "NativeDirectHlsExtractor") == 0);
    CHECK(strcmp(dm->descriptor->upstream_class, "DailymotionExtractor()") == 0);
    CHECK(dm->ops->alias_count == 2);
    CHECK(strcmp(dm->ops->primary_domain, "dailymotion.com") == 0);
    CHECK(direct->ops->extract(direct->ops->context,
        "https://cdn.example.test/live/index.m3u8", &stream) == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(dm->ops->extract(dm->ops->context,
        "https://www.dailymotion.com/video/x123", &stream) == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(strcmp(stream.url, "https://cdn.example.test/dm/master.m3u8") == 0);
    puts("Native extractor adapter tests: OK");
    return 0;
}
