#ifndef STREAMFLIX_HTTP_STREAM_H
#define STREAMFLIX_HTTP_STREAM_H

#include <stddef.h>
#include "streamflix/provider.h"

#define SF_HTTP_STREAM_HEADER_MAX 8
#define SF_HTTP_STREAM_HEADER_NAME_MAX 48
#define SF_HTTP_STREAM_HEADER_VALUE_MAX 256
#define SF_HTTP_STREAM_DEFAULT_LIMIT (16u * 1024u * 1024u)

typedef struct {
    char name[SF_HTTP_STREAM_HEADER_NAME_MAX];
    char value[SF_HTTP_STREAM_HEADER_VALUE_MAX];
} SfHttpStreamHeader;

typedef struct SfHttpStream SfHttpStream;

/* Opens a bounded media response. HTTPS is verified; HTTP is allowed only for explicit public IPTV streams. */
SfProviderResult sf_http_stream_open(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    size_t max_bytes,
    SfHttpStream **out_stream,
    unsigned long long *content_length
);

int sf_http_stream_url_is_allowed(const char *url);
int sf_http_stream_url_same_origin(const char *left, const char *right);

/* Returns bytes read, 0 at EOF, or a negative value on failure. */
int sf_http_stream_read(SfHttpStream *stream, void *buffer, size_t capacity);
void sf_http_stream_close(SfHttpStream *stream);
void sf_http_stream_abort_all(void);
void sf_http_stream_reset_abort(void);

#endif
