#include <errno.h>
#include <string.h>

#include <libavcodec/codec_id.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <psp2/sysmodule.h>

#include "streamflix/ffmpeg_http.h"
#include "streamflix/ffmpeg_probe.h"
#include "streamflix/http.h"

SfProviderResult sf_ffmpeg_probe_hls(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count,
    SfFfmpegProbeInfo *info)
{
    AVFormatContext *format = NULL;
    SfFfmpegHttpSession *session = NULL;
    int result;
    int video_index = -1;
    int audio_index = -1;
    unsigned int i;
    SfProviderResult provider_result = SF_PROVIDER_ERR_NETWORK;

    if (info == NULL || url == NULL || header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0)) return SF_PROVIDER_ERR_PARSE;
    memset(info, 0, sizeof(*info));
    if (!sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;

    if (sceSysmoduleLoadModule(SCE_SYSMODULE_AVCDEC) < 0 ||
        sceSysmoduleLoadModule(SCE_SYSMODULE_AUDIOCODEC) < 0)
        return SF_PROVIDER_ERR_UNSUPPORTED;

    format = avformat_alloc_context();
    if (format == NULL) return SF_PROVIDER_ERR_CAPACITY;

    result = sf_ffmpeg_http_open(format, url, headers, header_count, &session);
    if (result < 0) {
        provider_result = result == AVERROR(ENOMEM) ? SF_PROVIDER_ERR_CAPACITY :
                          result == AVERROR(EACCES) ? SF_PROVIDER_ERR_UNAUTHORIZED :
                          SF_PROVIDER_ERR_NETWORK;
        goto cleanup;
    }

    result = avformat_open_input(&format, url, av_find_input_format("hls"), NULL);
    if (result < 0) goto cleanup;
    result = avformat_find_stream_info(format, NULL);
    if (result < 0) goto cleanup;

    for (i = 0; i < format->nb_streams; ++i) {
        AVCodecParameters *par = format->streams[i]->codecpar;
        if (par->codec_type == AVMEDIA_TYPE_VIDEO && video_index < 0)
            video_index = (int)i;
        else if (par->codec_type == AVMEDIA_TYPE_AUDIO && audio_index < 0)
            audio_index = (int)i;
    }
    if (video_index < 0) {
        provider_result = SF_PROVIDER_ERR_UNSUPPORTED;
        goto cleanup;
    }

    {
        AVCodecParameters *video = format->streams[video_index]->codecpar;
        info->video_codec_id = video->codec_id;
        info->width = (unsigned int)video->width;
        info->height = (unsigned int)video->height;
        if (video->codec_id != AV_CODEC_ID_H264 ||
            video->width <= 0 || video->height <= 0 ||
            video->width > 1920 || video->height > 1080) {
            provider_result = SF_PROVIDER_ERR_UNSUPPORTED;
            goto cleanup;
        }
    }

    if (audio_index >= 0) {
        AVCodecParameters *audio = format->streams[audio_index]->codecpar;
        info->audio_codec_id = audio->codec_id;
        info->has_audio = 1;
        if (audio->codec_id != AV_CODEC_ID_AAC) {
            provider_result = SF_PROVIDER_ERR_UNSUPPORTED;
            goto cleanup;
        }
    }

    if (format->duration != AV_NOPTS_VALUE && format->duration > 0) {
        info->duration_ms = (uint64_t)format->duration * 1000u / AV_TIME_BASE;
    } else {
        info->is_live = 1;
    }
    provider_result = SF_PROVIDER_OK;

cleanup:
    if (format != NULL) avformat_close_input(&format);
    if (session != NULL) sf_ffmpeg_http_close(session);
    return provider_result;
}
