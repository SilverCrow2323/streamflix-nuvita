#ifndef STREAMFLIX_PROVIDER_H
#define STREAMFLIX_PROVIDER_H

#include <stddef.h>

#include "streamflix/media.h"

#define SF_PROVIDER_NAME_MAX 48
#define SF_PROVIDER_LANGUAGE_MAX 8
#define SF_CATEGORY_ID_MAX 48
#define SF_CATEGORY_NAME_MAX 64

typedef enum {
    SF_PROVIDER_METADATA = 0,
    SF_PROVIDER_CATALOGUE,
    SF_PROVIDER_LIVE_TV,
    SF_PROVIDER_ON_DEMAND
} SfProviderKind;

typedef enum {
    SF_PROVIDER_PLANNED = 0,
    SF_PROVIDER_EXPERIMENTAL,
    SF_PROVIDER_AVAILABLE,
    SF_PROVIDER_UNSUPPORTED
} SfProviderStatus;

typedef enum {
    SF_PROVIDER_OK = 0,
    SF_PROVIDER_ERR_NOT_IMPLEMENTED,
    SF_PROVIDER_ERR_NETWORK,
    SF_PROVIDER_ERR_PARSE,
    SF_PROVIDER_ERR_UNAUTHORIZED,
    SF_PROVIDER_ERR_UNSUPPORTED,
    SF_PROVIDER_ERR_CAPACITY
} SfProviderResult;

enum {
    SF_PROVIDER_CAP_HOME       = 1u << 0,
    SF_PROVIDER_CAP_SEARCH     = 1u << 1,
    SF_PROVIDER_CAP_DETAILS    = 1u << 2,
    SF_PROVIDER_CAP_MOVIES     = 1u << 3,
    SF_PROVIDER_CAP_TV_SHOWS   = 1u << 4,
    SF_PROVIDER_CAP_EPISODES   = 1u << 5,
    SF_PROVIDER_CAP_LIVE       = 1u << 6,
    SF_PROVIDER_CAP_STREAMS    = 1u << 7,
    SF_PROVIDER_CAP_SUBTITLES  = 1u << 8
};

typedef struct {
    char id[SF_CATEGORY_ID_MAX];
    char name[SF_CATEGORY_NAME_MAX];
    size_t item_count;
} SfCategory;

typedef struct {
    char id[SF_PROVIDER_ID_MAX];
    char name[SF_PROVIDER_NAME_MAX];
    char language[SF_PROVIDER_LANGUAGE_MAX];
    SfProviderKind kind;
    SfProviderStatus status;
    unsigned int capabilities;
} SfProviderDescriptor;

/*
 * Adapter callbacks use caller-owned, bounded output buffers.
 * Implementations must set written to the number of records actually produced.
 * A provider must never write beyond capacity or persist credentials in logs.
 */
typedef struct {
    SfProviderResult (*get_home)(
        void *context,
        SfCategory *categories,
        size_t capacity,
        size_t *written
    );
    SfProviderResult (*search)(
        void *context,
        const char *query,
        unsigned int page,
        SfMediaItem *items,
        size_t capacity,
        size_t *written
    );
    SfProviderResult (*get_details)(
        void *context,
        const char *media_id,
        SfMediaItem *item
    );
    SfProviderResult (*resolve_stream)(
        void *context,
        const char *media_id,
        SfStream *stream
    );
} SfProviderOps;

typedef struct {
    const SfProviderDescriptor *descriptor;
    const SfProviderOps *ops;
    void *context;
} SfProviderAdapter;

#endif
