#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <psp2/net/http.h>
#include <psp2/kernel/threadmgr.h>

#include "streamflix/http.h"
#include "streamflix/http_stream.h"

struct SfHttpStream {
    int template_id;
    int connection_id;
    int request_id;
    size_t max_bytes;
    size_t bytes_read;
    unsigned long long content_length;
    char original_url[1024];
    int allow_cross_origin;
};

#define SF_HTTP_STREAM_ACTIVE_MAX 8
static SceUID g_stream_mutex = -1;
static SfHttpStream *g_active_streams[SF_HTTP_STREAM_ACTIVE_MAX];
static volatile int g_stream_abort_requested;

static int sf_stream_registry_init(void)
{
    if (g_stream_mutex >= 0) return 0;
    g_stream_mutex = sceKernelCreateMutex("sf_http_streams", 0, 0, NULL);
    return g_stream_mutex < 0 ? g_stream_mutex : 0;
}

static int sf_stream_registry_add(SfHttpStream *stream)
{
    size_t i;
    if (sf_stream_registry_init() < 0) return -1;
    sceKernelLockMutex(g_stream_mutex, 1, NULL);
    for (i = 0; i < SF_HTTP_STREAM_ACTIVE_MAX; ++i) {
        if (g_active_streams[i] == NULL) {
            g_active_streams[i] = stream;
            sceKernelUnlockMutex(g_stream_mutex, 1);
            return 0;
        }
    }
    sceKernelUnlockMutex(g_stream_mutex, 1);
    return -1;
}

static void sf_stream_registry_remove(SfHttpStream *stream)
{
    size_t i;
    if (g_stream_mutex < 0) return;
    sceKernelLockMutex(g_stream_mutex, 1, NULL);
    for (i = 0; i < SF_HTTP_STREAM_ACTIVE_MAX; ++i) {
        if (g_active_streams[i] == stream) {
            g_active_streams[i] = NULL;
            break;
        }
    }
    sceKernelUnlockMutex(g_stream_mutex, 1);
}

void sf_http_stream_abort_all(void)
{
    size_t i;
    g_stream_abort_requested = 1;
    if (g_stream_mutex < 0) return;
    sceKernelLockMutex(g_stream_mutex, 1, NULL);
    for (i = 0; i < SF_HTTP_STREAM_ACTIVE_MAX; ++i) {
        SfHttpStream *stream = g_active_streams[i];
        if (stream != NULL && stream->request_id >= 0)
            sceHttpAbortRequest(stream->request_id);
    }
    sceKernelUnlockMutex(g_stream_mutex, 1);
}

static int sf_http_stream_redirect(int request, int status_code,
    int *method, const char *location, void *user_arg)
{
    const SfHttpStream *stream = user_arg;
    (void)request;
    (void)status_code;
    (void)method;
    if (stream == NULL || !sf_http_stream_url_is_allowed(location)) return -1;
    if (strncmp(stream->original_url, "https://", 8u) == 0 &&
        strncmp(location, "http://", 7u) == 0) return -1;
    if (!stream->allow_cross_origin &&
        !sf_http_stream_url_same_origin(stream->original_url, location)) return -1;
    return 0;
}

void sf_http_stream_reset_abort(void)
{
    g_stream_abort_requested = 0;
}

static int sf_header_name_allowed(const char *name)
{
    static const char *allowed[] = {
        "User-Agent", "Accept", "Accept-Language", "Referer", "Origin",
        "Authorization", "Cookie", "X-Requested-With"
    };
    size_t i;
    for (i = 0; i < sizeof(allowed) / sizeof(allowed[0]); ++i)
        if (strcasecmp(name, allowed[i]) == 0) return 1;
    return 0;
}

static int sf_header_valid(const SfHttpStreamHeader *header)
{
    size_t i;
    if (header == NULL || header->name[0] == '\0' ||
        memchr(header->name, '\0', sizeof(header->name)) == NULL ||
        memchr(header->value, '\0', sizeof(header->value)) == NULL ||
        !sf_header_name_allowed(header->name)) return 0;
    for (i = 0; header->name[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)header->name[i];
        if (!(isalnum(ch) || ch == '-')) return 0;
    }
    for (i = 0; header->value[i] != '\0'; ++i) {
        if (header->value[i] == '\r' || header->value[i] == '\n') return 0;
    }
    return 1;
}

void sf_http_stream_close(SfHttpStream *stream)
{
    if (stream == NULL) return;
    sf_stream_registry_remove(stream);
    if (stream->request_id >= 0) sceHttpDeleteRequest(stream->request_id);
    if (stream->connection_id >= 0) sceHttpDeleteConnection(stream->connection_id);
    if (stream->template_id >= 0) sceHttpDeleteTemplate(stream->template_id);
    free(stream);
}

SfProviderResult sf_http_stream_open(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    size_t max_bytes,
    SfHttpStream **out_stream,
    unsigned long long *content_length)
{
    SfHttpStream *stream;
    unsigned long long length = 0;
    int status = 0;
    size_t i;
    SfProviderResult result;

    if (out_stream == NULL || url == NULL || header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0)) return SF_PROVIDER_ERR_PARSE;
    *out_stream = NULL;
    if (content_length != NULL) *content_length = 0;
    if (!sf_http_stream_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;

    result = sf_http_init();
    if (result != SF_PROVIDER_OK) return result;

    stream = calloc(1, sizeof(*stream));
    if (stream == NULL) return SF_PROVIDER_ERR_CAPACITY;
    stream->template_id = -1;
    stream->connection_id = -1;
    stream->request_id = -1;
    stream->max_bytes = max_bytes == 0 ? SF_HTTP_STREAM_DEFAULT_LIMIT : max_bytes;
    if (snprintf(stream->original_url, sizeof(stream->original_url), "%s", url) >=
        (int)sizeof(stream->original_url)) goto parse_error;
    stream->allow_cross_origin = 1;
    for (i = 0; i < header_count; ++i) {
        if (strcasecmp(headers[i].name, "Authorization") == 0 ||
            strcasecmp(headers[i].name, "Cookie") == 0)
            stream->allow_cross_origin = 0;
    }

    stream->template_id = sceHttpCreateTemplate("Streamflix NuVita/0.3", SCE_HTTP_VERSION_1_1, 1);
    if (stream->template_id < 0) goto network_error;
    if (sceHttpSetResolveTimeOut(stream->template_id, 10u * 1000u * 1000u) < 0 ||
        sceHttpSetConnectTimeOut(stream->template_id, 15u * 1000u * 1000u) < 0 ||
        sceHttpSetSendTimeOut(stream->template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetRecvTimeOut(stream->template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetCookieEnabled(stream->template_id, 0) < 0 ||
        sceHttpSetRedirectCallback(stream->template_id, sf_http_stream_redirect,
            stream) < 0 ||
        sceHttpSetAutoRedirect(stream->template_id, 1) < 0) goto network_error;

    if (sceHttpAddRequestHeader(stream->template_id, "Accept", "*/*", SCE_HTTP_HEADER_ADD) < 0)
        goto network_error;

    for (i = 0; i < header_count; ++i) {
        if (!sf_header_valid(&headers[i])) goto parse_error;
        if (sceHttpAddRequestHeader(stream->template_id, headers[i].name,
                headers[i].value, SCE_HTTP_HEADER_ADD) < 0) goto network_error;
    }

    stream->connection_id = sceHttpCreateConnectionWithURL(stream->template_id, url, 0);
    if (stream->connection_id < 0) goto network_error;
    stream->request_id = sceHttpCreateRequestWithURL(
        stream->connection_id, SCE_HTTP_METHOD_GET, url, 0
    );
    if (stream->request_id < 0) goto network_error;
    if (sf_stream_registry_add(stream) < 0) {
        sf_http_stream_close(stream);
        return SF_PROVIDER_ERR_CAPACITY;
    }
    if (g_stream_abort_requested) {
        sceHttpAbortRequest(stream->request_id);
        sf_http_stream_close(stream);
        return SF_PROVIDER_ERR_NETWORK;
    }
    if (sceHttpSendRequest(stream->request_id, NULL, 0) < 0) goto network_error;
    if (sceHttpGetStatusCode(stream->request_id, &status) < 0) goto network_error;
    if (status == 401 || status == 403) {
        sf_http_stream_close(stream);
        return SF_PROVIDER_ERR_UNAUTHORIZED;
    }
    if (status < 200 || status >= 300) goto network_error;

    if (sceHttpGetResponseContentLength(stream->request_id, &length) >= 0) {
        if (length > stream->max_bytes) {
            sf_http_stream_close(stream);
            return SF_PROVIDER_ERR_CAPACITY;
        }
    }
    stream->content_length = length;
    if (content_length != NULL) *content_length = length;
    *out_stream = stream;
    return SF_PROVIDER_OK;

parse_error:
    sf_http_stream_close(stream);
    return SF_PROVIDER_ERR_PARSE;
network_error:
    sf_http_stream_close(stream);
    return SF_PROVIDER_ERR_NETWORK;
}

int sf_http_stream_read(SfHttpStream *stream, void *buffer, size_t capacity)
{
    int bytes;
    if (stream == NULL || buffer == NULL || capacity == 0) return -1;
    if (stream->content_length != 0 &&
        stream->bytes_read >= (size_t)stream->content_length) return 0;
    if (stream->bytes_read >= stream->max_bytes) return -1;
    if (capacity > stream->max_bytes - stream->bytes_read)
        capacity = stream->max_bytes - stream->bytes_read;
    bytes = sceHttpReadData(stream->request_id, buffer, (unsigned int)capacity);
    if (bytes < 0) return -1;
    stream->bytes_read += (size_t)bytes;
    return bytes;
}
