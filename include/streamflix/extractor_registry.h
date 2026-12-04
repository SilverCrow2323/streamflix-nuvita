#ifndef STREAMFLIX_EXTRACTOR_REGISTRY_H
#define STREAMFLIX_EXTRACTOR_REGISTRY_H

#include <stddef.h>

#include "streamflix/media.h"
#include "streamflix/provider.h"

#define SF_EXTRACTOR_ID_MAX 48
#define SF_EXTRACTOR_NAME_MAX 64
#define SF_EXTRACTOR_SOURCE_MAX 64

typedef enum {
    SF_EXTRACTOR_RESEARCH = 0,
    SF_EXTRACTOR_PORTABLE,
    SF_EXTRACTOR_UNSUPPORTED,
    SF_EXTRACTOR_AVAILABLE
} SfExtractorStatus;

typedef struct {
    char id[SF_EXTRACTOR_ID_MAX];
    char name[SF_EXTRACTOR_NAME_MAX];
    char upstream_class[SF_EXTRACTOR_SOURCE_MAX];
    SfExtractorStatus status;
} SfExtractorDescriptor;

typedef struct {
    const SfExtractorDescriptor *descriptor;
    const SfExtractorOps *ops;
} SfExtractorAdapter;

/* Operational native adapters only; inventoried extractors return NULL. */
const SfExtractorAdapter *sf_extractor_adapter_find(const char *extractor_id);

/* Full upstream inventory plus native Vita resolvers. */
size_t sf_extractor_registry_count(void);
const SfExtractorDescriptor *sf_extractor_registry_get(size_t index);
const SfExtractorDescriptor *sf_extractor_registry_find(const char *id);

/* Resolve direct HLS or MPEG-TS URLs; no page scraping or JavaScript execution. */
SfProviderResult sf_extractor_resolve_direct_stream(const char *url, SfStream *stream);
SfProviderResult sf_extractor_resolve_direct_hls(const char *url, SfStream *stream);

/* Dailymotion response and video-id parsing; only verified HTTPS HLS is accepted. */
SfProviderResult sf_dailymotion_parse_video_id(
    const char *link, char *video_id, size_t video_id_capacity
);
SfProviderResult sf_dailymotion_parse_response(
    const char *json_data, size_t json_size, SfStream *stream
);

#endif
