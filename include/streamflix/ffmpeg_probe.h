#ifndef STREAMFLIX_FFMPEG_PROBE_H
#define STREAMFLIX_FFMPEG_PROBE_H

#include <stdint.h>
#include "streamflix/http_stream.h"
#include "streamflix/provider.h"

typedef struct {
    int video_codec_id;
    int audio_codec_id;
    unsigned int width;
    unsigned int height;
    uint64_t duration_ms;
    unsigned char has_audio;
    unsigned char is_live;
} SfFfmpegProbeInfo;

/*
 * Probes a verified-HTTPS HLS source using the custom SceHttp AVIO layer.
 * Only H.264 video and AAC audio are accepted by the current Vita decoder
 * build. This probes/demuxes; it does not yet start playback.
 */
SfProviderResult sf_ffmpeg_probe_hls(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    SfFfmpegProbeInfo *info
);

#endif
