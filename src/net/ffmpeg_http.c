#include <errno.h>
#include <stdio.h>
#include <strings.h>
#include <stdlib.h>
#include <string.h>

#include <libavformat/avio.h>
#include <libavutil/error.h>
#include <libavutil/mem.h>

#include "streamflix/ffmpeg_http.h"
#include "streamflix/http.h"

#define SF_FFMPEG_HTTP_BUFFER_SIZE (32u * 1024u)
#define SF_FFMPEG_HTTP_RESOURCE_LIMIT (512u * 1024u * 1024u)

typedef struct {
    SfHttpStream *stream;
    unsigned long long content_length;
} SfFfmpegHttpResource;

struct SfFfmpegHttpSession {
    SfHttpStreamHeader headers[SF_HTTP_STREAM_HEADER_MAX];
    size_t header_count;
    char root_url[1024];
    AVIOContext *root_io;
    SfFfmpegHttpResource *root_resource;
};

static int sf_ffmpeg_http_read(void *opaque, uint8_t *buffer, int buffer_size)
{
    SfFfmpegHttpResource *resource = opaque;
    int result;
    if (resource == NULL || buffer == NULL || buffer_size <= 0)
        return AVERROR(EINVAL);
    result = sf_http_stream_read(resource->stream, buffer, (size_t)buffer_size);
    if (result < 0) return AVERROR(EIO);
    if (result == 0) return AVERROR_EOF;
    return result;
}

static int64_t sf_ffmpeg_http_seek(void *opaque, int64_t offset, int whence)
{
    SfFfmpegHttpResource *resource = opaque;
    if (resource == NULL) return AVERROR(EINVAL);
    if (whence == AVSEEK_SIZE) {
        if (resource->content_length == 0) return AVERROR(ENOSYS);
        if (resource->content_length > INT64_MAX) return AVERROR(EOVERFLOW);
        return (int64_t)resource->content_length;
    }
    (void)offset;
    return AVERROR(ENOSYS);
}

static AVIOContext *sf_ffmpeg_http_make_io(SfFfmpegHttpResource *resource)
{
    unsigned char *buffer = av_malloc(SF_FFMPEG_HTTP_BUFFER_SIZE);
    AVIOContext *io;
    if (buffer == NULL) return NULL;
    io = avio_alloc_context(buffer, (int)SF_FFMPEG_HTTP_BUFFER_SIZE,
        0, resource, sf_ffmpeg_http_read, NULL, sf_ffmpeg_http_seek);
    if (io == NULL) {
        av_free(buffer);
        return NULL;
    }
    io->seekable = 0;
    return io;
}

static int sf_ffmpeg_http_open_resource(
    SfFfmpegHttpSession *session,
    const char *url,
    SfFfmpegHttpResource **resource_out,
    AVIOContext **io_out)
{
    SfFfmpegHttpResource *resource;
    SfProviderResult result;
    if (session == NULL || url == NULL || resource_out == NULL || io_out == NULL)
        return AVERROR(EINVAL);
    if (session->root_url[0] != '\0' &&
        strncmp(session->root_url, "https://", 8u) == 0 &&
        strncmp(url, "http://", 7u) == 0)
        return AVERROR(EACCES);
    *resource_out = NULL;
    *io_out = NULL;

    resource = calloc(1, sizeof(*resource));
    if (resource == NULL) return AVERROR(ENOMEM);
    {
        SfHttpStreamHeader filtered[SF_HTTP_STREAM_HEADER_MAX];
        size_t filtered_count = 0, i;
        int same_origin = session->root_url[0] == '\0' ||
            sf_http_stream_url_same_origin(session->root_url, url);
        for (i = 0; i < session->header_count; ++i) {
            const char *name = session->headers[i].name;
            int credential = strcasecmp(name, "Authorization") == 0 ||
                             strcasecmp(name, "Cookie") == 0;
            if (same_origin || !credential) {
                filtered[filtered_count++] = session->headers[i];
            }
        }
        result = sf_http_stream_open(url, filtered, filtered_count,
            SF_FFMPEG_HTTP_RESOURCE_LIMIT, &resource->stream, &resource->content_length);
    }
    if (result != SF_PROVIDER_OK) {
        free(resource);
        return result == SF_PROVIDER_ERR_CAPACITY ? AVERROR(EFBIG) :
               result == SF_PROVIDER_ERR_UNAUTHORIZED ? AVERROR(EACCES) :
               AVERROR(EIO);
    }
    *io_out = sf_ffmpeg_http_make_io(resource);
    if (*io_out == NULL) {
        sf_http_stream_close(resource->stream);
        free(resource);
        return AVERROR(ENOMEM);
    }
    *resource_out = resource;
    return 0;
}

static int sf_ffmpeg_http_io_open(
    AVFormatContext *format,
    AVIOContext **io,
    const char *url,
    int flags,
    AVDictionary **options)
{
    SfFfmpegHttpSession *session = format ? format->opaque : NULL;
    SfFfmpegHttpResource *resource = NULL;
    int result;
    (void)options;
    if ((flags & AVIO_FLAG_WRITE) != 0) return AVERROR(EPERM);
    result = sf_ffmpeg_http_open_resource(session, url, &resource, io);
    return result;
}

static int sf_ffmpeg_http_io_close(AVFormatContext *format, AVIOContext *io)
{
    SfFfmpegHttpResource *resource;
    (void)format;
    if (io == NULL) return 0;
    resource = io->opaque;
    avio_context_free(&io);
    if (resource != NULL) {
        sf_http_stream_close(resource->stream);
        free(resource);
    }
    return 0;
}

int sf_ffmpeg_http_open(
    AVFormatContext *format,
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    SfFfmpegHttpSession **session_out)
{
    SfFfmpegHttpSession *session;
    int result;
    if (format == NULL || url == NULL || session_out == NULL ||
        header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0)) return AVERROR(EINVAL);
    *session_out = NULL;

    session = calloc(1, sizeof(*session));
    if (session == NULL) return AVERROR(ENOMEM);
    if (header_count != 0) {
        memcpy(session->headers, headers, header_count * sizeof(headers[0]));
        session->header_count = header_count;
    }
    if (snprintf(session->root_url, sizeof(session->root_url), "%s", url) >=
        (int)sizeof(session->root_url)) {
        free(session);
        return AVERROR(EINVAL);
    }

    result = sf_ffmpeg_http_open_resource(session, url,
        &session->root_resource, &session->root_io);
    if (result < 0) {
        free(session);
        return result;
    }

    format->pb = session->root_io;
    format->flags |= AVFMT_FLAG_CUSTOM_IO;
    format->opaque = session;
    format->io_open = sf_ffmpeg_http_io_open;
    format->io_close2 = sf_ffmpeg_http_io_close;
    *session_out = session;
    return 0;
}

void sf_ffmpeg_http_close(SfFfmpegHttpSession *session)
{
    if (session == NULL) return;
    if (session->root_io != NULL) {
        avio_context_free(&session->root_io);
    }
    if (session->root_resource != NULL) {
        sf_http_stream_close(session->root_resource->stream);
        free(session->root_resource);
    }
    free(session);
}
