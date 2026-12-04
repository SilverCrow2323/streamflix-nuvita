#ifndef STREAMFLIX_FFMPEG_HTTP_H
#define STREAMFLIX_FFMPEG_HTTP_H

#include <stddef.h>
#include <libavformat/avformat.h>

#include "streamflix/http_stream.h"

/* Opaque owner for the root playlist I/O and all nested HLS resources. */
typedef struct SfFfmpegHttpSession SfFfmpegHttpSession;

/*
 * Installs an AVIOContext for a media stream. HTTPS is verified; HTTP is
 * accepted only by the explicit IPTV stream path. HLS child playlists and
 * segments are independently bounded.
 */
int sf_ffmpeg_http_open(
    AVFormatContext *format,
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    SfFfmpegHttpSession **session
);

/* Call after avformat_close_input(); custom root AVIO is caller-owned. */
void sf_ffmpeg_http_close(SfFfmpegHttpSession *session);

#endif
