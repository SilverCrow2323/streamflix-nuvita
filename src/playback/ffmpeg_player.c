#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/sysmodule.h>
#include <vita2d.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/dict.h>
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libavutil/mem.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>

#include "streamflix/ffmpeg_http.h"
#include "streamflix/ffmpeg_player.h"
#include "streamflix/http.h"
#include "streamflix/player_resume.h"
#include "streamflix/player_subtitles.h"

#define SF_FF_PLAYER_MAX_WIDTH 960
#define SF_FF_PLAYER_MAX_HEIGHT 544
#define SF_FF_PLAYER_RGBA_SIZE (SF_FF_PLAYER_MAX_WIDTH * SF_FF_PLAYER_MAX_HEIGHT * 4)
#define SF_FF_PLAYER_STACK (256 * 1024)
#define SF_FF_PLAYER_PRIORITY 0x10000100

typedef struct {
    volatile int running;
    volatile int paused;
    int volume;
    int seek_pending;
    int audio_switch_pending;
    unsigned int requested_audio_track;
    SfFfmpegTrack audio_tracks[SF_FFMPEG_TRACKS_MAX];
    SfFfmpegTrack subtitle_tracks[SF_FFMPEG_TRACKS_MAX];
    unsigned int audio_track_count;
    unsigned int subtitle_track_count;
    unsigned int selected_audio_track;
    uint64_t seek_target_ms;
    int thread;
    int mutex;
    SfFfmpegPlayerState state;
    int error_code;
    char error_stage[32];
    uint64_t position_ms;
    uint64_t duration_ms;
    uint64_t audio_clock_us;
    uint64_t video_start_pts_us;
    uint64_t wall_start_us;
    int has_audio;
    int is_live;
    unsigned int frame_width;
    unsigned int frame_height;
    uint64_t frame_pts_us;
    int frame_ready;
    uint8_t frame_buffer[SF_FF_PLAYER_RGBA_SIZE];
    vita2d_texture *texture;
    unsigned int texture_width;
    unsigned int texture_height;
    char url[1024];
    SfStreamProtocol protocol;
    SfHttpStreamHeader headers[SF_HTTP_STREAM_HEADER_MAX];
    size_t header_count;
} SfFfmpegPlayer;

static char g_resume_media_key[SF_PROVIDER_ID_MAX + SF_MEDIA_ID_MAX + 2];
static uint64_t g_resume_last_saved_ms;
static int g_resume_key_pending;

static SfFfmpegPlayer g_ff_player = {
    .thread = -1,
    .mutex = -1,
    .state = SF_FFMPEG_PLAYER_IDLE,
    .volume = 8
};

static void sf_ff_player_set_state(SfFfmpegPlayerState state, int error)
{
    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.state = state;
    g_ff_player.error_code = error;
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

static void sf_ff_player_set_stage(const char *stage)
{
    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    snprintf(g_ff_player.error_stage, sizeof(g_ff_player.error_stage), "%s",
        stage != NULL ? stage : "unknown");
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

static uint64_t sf_ff_player_pts_us(int64_t pts, AVRational time_base)
{
    int64_t value;
    if (pts == AV_NOPTS_VALUE) return UINT64_MAX;
    value = av_rescale_q(pts, time_base, AV_TIME_BASE_Q);
    return value < 0 ? 0u : (uint64_t)value;
}

static void sf_ff_player_publish_frame(
    struct SwsContext *sws,
    AVFrame *frame,
    AVRational time_base,
    unsigned int out_width,
    unsigned int out_height)
{
    uint8_t *rgba;
    uint8_t *dst_data[4] = { NULL, NULL, NULL, NULL };
    int dst_linesize[4] = { 0, 0, 0, 0 };
    int rows;
    unsigned int y;
    uint64_t pts_us;

    rgba = av_malloc((size_t)out_width * out_height * 4u);
    if (rgba == NULL) return;
    dst_data[0] = rgba;
    dst_linesize[0] = (int)(out_width * 4u);
    rows = sws_scale(sws, (const uint8_t * const *)frame->data,
        frame->linesize, 0, frame->height, dst_data, dst_linesize);
    if (rows != (int)out_height) {
        av_free(rgba);
        return;
    }

    pts_us = sf_ff_player_pts_us(frame->best_effort_timestamp, time_base);

    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    for (y = 0; y < out_height; ++y) {
        memcpy(g_ff_player.frame_buffer + (size_t)y * SF_FF_PLAYER_MAX_WIDTH * 4u,
            rgba + (size_t)y * out_width * 4u, (size_t)out_width * 4u);
    }
    g_ff_player.frame_width = out_width;
    g_ff_player.frame_height = out_height;
    g_ff_player.frame_pts_us = pts_us;
    g_ff_player.frame_ready = 1;
    if (pts_us != UINT64_MAX && !g_ff_player.has_audio) {
        if (g_ff_player.video_start_pts_us == UINT64_MAX) {
            g_ff_player.video_start_pts_us = pts_us;
            g_ff_player.wall_start_us = sceKernelGetSystemTimeWide();
        }
        g_ff_player.position_ms = pts_us / 1000u;
    }
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
    av_free(rgba);
}

static int sf_ff_player_audio_output(
    AVFrame *frame,
    AVRational time_base,
    SwrContext *swr,
    int sample_rate,
    int *port,
    int *port_frames)
{
    uint8_t *pcm;
    uint8_t *out_planes[1];
    int max_samples;
    int out_samples;
    int result;
    uint64_t pts_us;

    max_samples = swr_get_out_samples(swr, frame->nb_samples);
    if (max_samples <= 0 || max_samples > 65472) return -1;
    pcm = av_malloc((size_t)max_samples * 2u * sizeof(int16_t));
    if (pcm == NULL) return -1;
    out_planes[0] = pcm;
    out_samples = swr_convert(swr, out_planes, max_samples,
        (const uint8_t **)frame->extended_data, frame->nb_samples);
    if (out_samples <= 0) {
        av_free(pcm);
        return out_samples < 0 ? out_samples : 0;
    }

    if (*port < 0) {
        *port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,
            out_samples, sample_rate, SCE_AUDIO_OUT_MODE_STEREO);
        if (*port < 0) {
            av_free(pcm);
            return *port;
        }
        *port_frames = out_samples;
    } else if (*port_frames != out_samples) {
        result = sceAudioOutSetConfig(*port, out_samples, sample_rate,
            SCE_AUDIO_OUT_MODE_STEREO);
        if (result < 0) {
            av_free(pcm);
            return result;
        }
        *port_frames = out_samples;
    }

    {
        int scaled = 32768 * g_ff_player.volume / 10;
        int volume[2] = { scaled, scaled };
        sceAudioOutSetVolume(*port,
            SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH, volume);
    }
    result = sceAudioOutOutput(*port, pcm);
    pts_us = sf_ff_player_pts_us(frame->best_effort_timestamp, time_base);
    if (result >= 0) {
        if (g_ff_player.mutex >= 0)
            sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
        if (pts_us != UINT64_MAX)
            g_ff_player.audio_clock_us = pts_us + (uint64_t)out_samples * 1000000u / (unsigned int)sample_rate;
        else
            g_ff_player.audio_clock_us += (uint64_t)out_samples * 1000000u / (unsigned int)sample_rate;
        g_ff_player.position_ms = g_ff_player.audio_clock_us / 1000u;
        if (g_ff_player.mutex >= 0)
            sceKernelUnlockMutex(g_ff_player.mutex, 1);
    }
    av_free(pcm);
    return result;
}

static void sf_ff_track_metadata(SfFfmpegTrack *track, AVStream *stream,
    int stream_index)
{
    AVDictionaryEntry *entry;
    memset(track, 0, sizeof(*track));
    track->stream_index = stream_index;
    entry = av_dict_get(stream->metadata, "language", NULL, 0);
    if (entry != NULL && entry->value != NULL)
        snprintf(track->language, sizeof(track->language), "%s", entry->value);
    entry = av_dict_get(stream->metadata, "title", NULL, 0);
    if (entry != NULL && entry->value != NULL)
        snprintf(track->title, sizeof(track->title), "%s", entry->value);
}

static int sf_ff_player_switch_audio(AVFormatContext *format, int stream_index,
    AVCodecContext **audio_ctx, SwrContext **swr, int *audio_rate)
{
    const AVCodec *decoder;
    AVCodecContext *new_ctx;
    SwrContext *new_swr = NULL;
    AVChannelLayout out_layout = AV_CHANNEL_LAYOUT_STEREO;
    AVCodecParameters *par;
    int result;
    if (stream_index < 0 || (unsigned int)stream_index >= format->nb_streams)
        return AVERROR(EINVAL);
    par = format->streams[stream_index]->codecpar;
    if (par->codec_type != AVMEDIA_TYPE_AUDIO || par->codec_id != AV_CODEC_ID_AAC)
        return AVERROR_DECODER_NOT_FOUND;
    decoder = avcodec_find_decoder_by_name("aac_vita");
    if (decoder == NULL) return AVERROR_DECODER_NOT_FOUND;
    new_ctx = avcodec_alloc_context3(decoder);
    if (new_ctx == NULL) return AVERROR(ENOMEM);
    result = avcodec_parameters_to_context(new_ctx, par);
    if (result < 0) { avcodec_free_context(&new_ctx); return result; }
    new_ctx->thread_count = 1;
    result = avcodec_open2(new_ctx, decoder, NULL);
    if (result < 0) { avcodec_free_context(&new_ctx); return result; }
    if (new_ctx->sample_rate != 32000 && new_ctx->sample_rate != 44100 &&
        new_ctx->sample_rate != 48000) {
        avcodec_free_context(&new_ctx);
        return AVERROR(EINVAL);
    }
    result = swr_alloc_set_opts2(&new_swr, &out_layout,
        AV_SAMPLE_FMT_S16, new_ctx->sample_rate, &new_ctx->ch_layout,
        new_ctx->sample_fmt, new_ctx->sample_rate, 0, NULL);
    if (result < 0 || swr_init(new_swr) < 0) {
        swr_free(&new_swr);
        avcodec_free_context(&new_ctx);
        return result < 0 ? result : AVERROR(EINVAL);
    }
    avcodec_free_context(audio_ctx);
    swr_free(swr);
    *audio_ctx = new_ctx;
    *swr = new_swr;
    *audio_rate = new_ctx->sample_rate;
    return 0;
}

static int sf_ff_player_worker(SceSize args, void *argp)
{
    AVFormatContext *format = NULL;
    AVCodecContext *video_ctx = NULL;
    AVCodecContext *audio_ctx = NULL;
    const AVCodec *video_decoder;
    const AVCodec *audio_decoder;
    AVPacket *packet = NULL;
    AVFrame *frame = NULL;
    SwrContext *swr = NULL;
    struct SwsContext *sws = NULL;
    SfFfmpegHttpSession *http_session = NULL;
    int video_index = -1, audio_index = -1;
    int audio_port = -1, audio_port_frames = 0;
    int audio_rate = 0;
    SfFfmpegTrack discovered_audio[SF_FFMPEG_TRACKS_MAX];
    SfFfmpegTrack discovered_subtitles[SF_FFMPEG_TRACKS_MAX];
    unsigned int discovered_audio_count = 0, discovered_subtitle_count = 0;
    unsigned int i;
    int result = 0;
    int out_width = 0, out_height = 0;
    int last_src_width = 0, last_src_height = 0, last_src_format = -1;
    AVChannelLayout out_layout = AV_CHANNEL_LAYOUT_STEREO;

    (void)args;
    (void)argp;
    memset(discovered_audio, 0, sizeof(discovered_audio));
    memset(discovered_subtitles, 0, sizeof(discovered_subtitles));

    sf_ff_player_set_stage("decoder modules");
    if (sceSysmoduleLoadModule(SCE_SYSMODULE_AVCDEC) < 0 ||
        sceSysmoduleLoadModule(SCE_SYSMODULE_AUDIOCODEC) < 0) {
        result = AVERROR(ENOSYS);
        goto cleanup;
    }

    format = avformat_alloc_context();
    if (format == NULL) {
        result = AVERROR(ENOMEM);
        goto cleanup;
    }
    sf_ff_player_set_stage("HTTP playlist");
    result = sf_ffmpeg_http_open(format, g_ff_player.url,
        g_ff_player.headers, g_ff_player.header_count, &http_session);
    if (result < 0) goto cleanup;

    sf_ff_player_set_stage(g_ff_player.protocol == SF_STREAM_MPEG_TS
        ? "MPEG-TS demux" : (g_ff_player.protocol == SF_STREAM_HLS
            ? "HLS demux" : "stream probe"));
    result = avformat_open_input(&format, g_ff_player.url,
        g_ff_player.protocol == SF_STREAM_MPEG_TS
            ? av_find_input_format("mpegts")
            : (g_ff_player.protocol == SF_STREAM_HLS
                ? av_find_input_format("hls") : NULL), NULL);
    if (result < 0) goto cleanup;
    sf_ff_player_set_stage("stream discovery");
    result = avformat_find_stream_info(format, NULL);
    if (result < 0) goto cleanup;

    for (i = 0; i < format->nb_streams; ++i) {
        AVCodecParameters *par = format->streams[i]->codecpar;
        if (par->codec_type == AVMEDIA_TYPE_VIDEO && video_index < 0) {
            video_index = (int)i;
        } else if (par->codec_type == AVMEDIA_TYPE_AUDIO &&
            par->codec_id == AV_CODEC_ID_AAC &&
            discovered_audio_count < SF_FFMPEG_TRACKS_MAX) {
            unsigned int n = discovered_audio_count++;
            sf_ff_track_metadata(&discovered_audio[n], format->streams[i], (int)i);
            if (audio_index < 0) audio_index = (int)i;
        } else if (par->codec_type == AVMEDIA_TYPE_SUBTITLE &&
            discovered_subtitle_count < SF_FFMPEG_TRACKS_MAX) {
            unsigned int n = discovered_subtitle_count++;
            sf_ff_track_metadata(&discovered_subtitles[n], format->streams[i], (int)i);
        }
    }
    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    memcpy(g_ff_player.audio_tracks, discovered_audio, sizeof(discovered_audio));
    memcpy(g_ff_player.subtitle_tracks, discovered_subtitles, sizeof(discovered_subtitles));
    g_ff_player.audio_track_count = discovered_audio_count;
    g_ff_player.subtitle_track_count = discovered_subtitle_count;
    g_ff_player.selected_audio_track = 0;
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
    if (video_index < 0) {
        result = AVERROR_STREAM_NOT_FOUND;
        goto cleanup;
    }

    sf_ff_player_set_stage("H.264 decoder");
    video_decoder = avcodec_find_decoder_by_name("h264_vita");
    if (video_decoder == NULL) {
        result = AVERROR_DECODER_NOT_FOUND;
        goto cleanup;
    }
    video_ctx = avcodec_alloc_context3(video_decoder);
    if (video_ctx == NULL) {
        result = AVERROR(ENOMEM);
        goto cleanup;
    }
    result = avcodec_parameters_to_context(video_ctx,
        format->streams[video_index]->codecpar);
    if (result < 0) goto cleanup;
    video_ctx->pix_fmt = AV_PIX_FMT_NV12;
    video_ctx->thread_count = 1;
    av_opt_set_int(video_ctx->priv_data, "vita_h264_dr", 1, 0);
    result = avcodec_open2(video_ctx, video_decoder, NULL);
    if (result < 0) goto cleanup;

    if (audio_index >= 0) {
        sf_ff_player_set_stage("AAC decoder");
        audio_decoder = avcodec_find_decoder_by_name("aac_vita");
        if (audio_decoder == NULL) {
            result = AVERROR_DECODER_NOT_FOUND;
            goto cleanup;
        }
        audio_ctx = avcodec_alloc_context3(audio_decoder);
        if (audio_ctx == NULL) {
            result = AVERROR(ENOMEM);
            goto cleanup;
        }
        result = avcodec_parameters_to_context(audio_ctx,
            format->streams[audio_index]->codecpar);
        if (result < 0) goto cleanup;
        audio_ctx->thread_count = 1;
        result = avcodec_open2(audio_ctx, audio_decoder, NULL);
        if (result < 0) goto cleanup;
        audio_rate = audio_ctx->sample_rate;
        if (audio_rate != 32000 && audio_rate != 44100 && audio_rate != 48000) {
            result = AVERROR(EINVAL);
            goto cleanup;
        }
        result = swr_alloc_set_opts2(&swr, &out_layout, AV_SAMPLE_FMT_S16, audio_rate,
            &audio_ctx->ch_layout, audio_ctx->sample_fmt, audio_ctx->sample_rate,
            0, NULL);
        if (result < 0 || swr_init(swr) < 0) goto cleanup;
    }

    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.has_audio = audio_index >= 0;
    if (format->duration != AV_NOPTS_VALUE && format->duration > 0) {
        g_ff_player.duration_ms = (uint64_t)format->duration * 1000u / AV_TIME_BASE;
        g_ff_player.is_live = 0;
    } else {
        g_ff_player.duration_ms = 0;
        g_ff_player.is_live = 1;
    }
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);

    if (g_resume_media_key[0] != '\0' && !g_ff_player.is_live) {
        uint64_t resume_ms = 0;
        if (sf_player_resume_load(g_resume_media_key, &resume_ms) > 0 &&
            resume_ms < g_ff_player.duration_ms && resume_ms > 3000U) {
            if (av_seek_frame(format, -1,
                av_rescale_q((int64_t)resume_ms, (AVRational){1, 1000}, AV_TIME_BASE_Q),
                AVSEEK_FLAG_BACKWARD) >= 0) {
                avcodec_flush_buffers(video_ctx);
                if (audio_ctx != NULL) avcodec_flush_buffers(audio_ctx);
                g_ff_player.position_ms = resume_ms;
            }
        }
        g_resume_last_saved_ms = g_ff_player.position_ms;
    }

    packet = av_packet_alloc();
    frame = av_frame_alloc();
    if (packet == NULL || frame == NULL) {
        result = AVERROR(ENOMEM);
        goto cleanup;
    }
    sf_ff_player_set_state(SF_FFMPEG_PLAYER_PLAYING, 0);

    while (g_ff_player.running) {
        uint64_t requested_seek_ms = 0;
        int perform_seek = 0;
        int switch_audio = 0;
        unsigned int requested_audio = 0;
        if (g_ff_player.mutex >= 0)
            sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
        if (g_ff_player.audio_switch_pending) {
            requested_audio = g_ff_player.requested_audio_track;
            g_ff_player.audio_switch_pending = 0;
            switch_audio = 1;
        }
        if (g_ff_player.mutex >= 0)
            sceKernelUnlockMutex(g_ff_player.mutex, 1);
        if (switch_audio && requested_audio < g_ff_player.audio_track_count) {
            int target_stream = g_ff_player.audio_tracks[requested_audio].stream_index;
            if (sf_ff_player_switch_audio(format, target_stream,
                &audio_ctx, &swr, &audio_rate) == 0) {
                audio_index = target_stream;
                audio_port_frames = 0;
                if (g_ff_player.mutex >= 0)
                    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
                g_ff_player.selected_audio_track = requested_audio;
                g_ff_player.has_audio = 1;
                if (g_ff_player.mutex >= 0)
                    sceKernelUnlockMutex(g_ff_player.mutex, 1);
            }
        }
        if (g_ff_player.paused) {
            sceKernelDelayThread(10000);
            continue;
        }
        if (g_ff_player.mutex >= 0)
            sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
        if (g_ff_player.seek_pending) {
            requested_seek_ms = g_ff_player.seek_target_ms;
            g_ff_player.seek_pending = 0;
            perform_seek = 1;
        }
        if (g_ff_player.mutex >= 0)
            sceKernelUnlockMutex(g_ff_player.mutex, 1);
        if (perform_seek) {
            int seek_result = av_seek_frame(format, -1,
                av_rescale_q((int64_t)requested_seek_ms,
                    (AVRational){ 1, 1000 }, AV_TIME_BASE_Q),
                AVSEEK_FLAG_BACKWARD);
            if (seek_result >= 0) {
                avcodec_flush_buffers(video_ctx);
                if (audio_ctx != NULL) avcodec_flush_buffers(audio_ctx);
                if (g_ff_player.mutex >= 0)
                    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
                g_ff_player.position_ms = requested_seek_ms;
                g_ff_player.audio_clock_us = requested_seek_ms * 1000U;
                g_ff_player.video_start_pts_us = UINT64_MAX;
                g_ff_player.frame_ready = 0;
                if (g_ff_player.mutex >= 0)
                    sceKernelUnlockMutex(g_ff_player.mutex, 1);
            }
        }
        sf_ff_player_set_stage("packet read");
        result = av_read_frame(format, packet);
        if (result < 0) {
            if (result == AVERROR_EOF) {
                sf_ff_player_set_state(SF_FFMPEG_PLAYER_ENDED, 0);
                result = 0;
            }
            break;
        }

        if (packet->stream_index == video_index) {
            result = avcodec_send_packet(video_ctx, packet);
            if (result >= 0) {
                while ((result = avcodec_receive_frame(video_ctx, frame)) >= 0) {
                    unsigned int w = (unsigned int)frame->width;
                    unsigned int h = (unsigned int)frame->height;
                    float scale;
                    if (w == 0 || h == 0) {
                        result = AVERROR(EINVAL);
                        break;
                    }
                    scale = fminf((float)SF_FF_PLAYER_MAX_WIDTH / w,
                                  (float)SF_FF_PLAYER_MAX_HEIGHT / h);
                    out_width = ((int)(w * scale)) & ~1;
                    out_height = ((int)(h * scale)) & ~1;
                    if (out_width < 2 || out_height < 2) {
                        result = AVERROR(EINVAL);
                        break;
                    }
                    if (last_src_width != frame->width ||
                        last_src_height != frame->height ||
                        last_src_format != frame->format ||
                        sws == NULL) {
                        sws_freeContext(sws);
                        sws = sws_getContext(frame->width, frame->height,
                            (enum AVPixelFormat)frame->format,
                            out_width, out_height, AV_PIX_FMT_RGBA,
                            SWS_BILINEAR, NULL, NULL, NULL);
                        if (sws == NULL) {
                            result = AVERROR(ENOMEM);
                            break;
                        }
                        last_src_width = frame->width;
                        last_src_height = frame->height;
                        last_src_format = frame->format;
                    }
                    sf_ff_player_publish_frame(sws, frame,
                        format->streams[video_index]->time_base,
                        (unsigned int)out_width, (unsigned int)out_height);
                    av_frame_unref(frame);
                }
                if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) result = 0;
            }
        } else if (packet->stream_index == audio_index && audio_ctx != NULL) {
            result = avcodec_send_packet(audio_ctx, packet);
            if (result >= 0) {
                while ((result = avcodec_receive_frame(audio_ctx, frame)) >= 0) {
                    sf_ff_player_set_stage("audio output");
                    result = sf_ff_player_audio_output(frame,
                        format->streams[audio_index]->time_base, swr, audio_rate,
                        &audio_port, &audio_port_frames);
                    av_frame_unref(frame);
                    if (result < 0) break;
                }
                if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) result = 0;
            }
        } else {
            result = 0;
        }
        av_packet_unref(packet);
        if (result < 0) break;
    }

cleanup:
    if (audio_port >= 0) {
        sceAudioOutOutput(audio_port, NULL);
        sceAudioOutReleasePort(audio_port);
    }
    if (result < 0) sf_ff_player_set_state(SF_FFMPEG_PLAYER_ERROR, result);
    if (packet != NULL) av_packet_free(&packet);
    if (frame != NULL) av_frame_free(&frame);
    if (swr != NULL) swr_free(&swr);
    if (sws != NULL) sws_freeContext(sws);
    if (video_ctx != NULL) avcodec_free_context(&video_ctx);
    if (audio_ctx != NULL) avcodec_free_context(&audio_ctx);
    if (format != NULL) avformat_close_input(&format);
    if (http_session != NULL) sf_ffmpeg_http_close(http_session);
    if (!g_ff_player.running && g_ff_player.state != SF_FFMPEG_PLAYER_ERROR)
        sf_ff_player_set_state(SF_FFMPEG_PLAYER_ENDED, 0);
    g_ff_player.running = 0;
    return result;
}

static int sf_ffmpeg_player_open_protocol(const char *url,
    const SfHttpStreamHeader *headers, size_t header_count,
    SfStreamProtocol protocol)
{
    int result;
    if (url == NULL || header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0) ||
        (protocol != SF_STREAM_HLS && protocol != SF_STREAM_MPEG_TS &&
         protocol != SF_STREAM_AUTO) ||
        !sf_http_stream_url_is_allowed(url)) return -1;

    sf_ffmpeg_player_stop();
    if (!g_resume_key_pending) g_resume_media_key[0] = '\0';
    g_resume_key_pending = 0;
    sf_http_stream_reset_abort();
    g_ff_player.mutex = sceKernelCreateMutex("sf_ffmpeg_player", 0, 0, NULL);
    if (g_ff_player.mutex < 0) return g_ff_player.mutex;
    if (snprintf(g_ff_player.url, sizeof(g_ff_player.url), "%s", url) >=
        (int)sizeof(g_ff_player.url)) {
        sf_ffmpeg_player_stop();
        return -1;
    }
    if (header_count != 0) {
        memcpy(g_ff_player.headers, headers, header_count * sizeof(headers[0]));
        g_ff_player.header_count = header_count;
    } else {
        g_ff_player.header_count = 0;
    }
    g_ff_player.protocol = protocol;
    g_ff_player.running = 1;
    g_ff_player.paused = 0;
    g_ff_player.seek_pending = 0;
    g_ff_player.audio_switch_pending = 0;
    g_ff_player.audio_track_count = 0;
    g_ff_player.subtitle_track_count = 0;
    g_ff_player.selected_audio_track = 0;
    g_ff_player.state = SF_FFMPEG_PLAYER_OPENING;
    g_ff_player.error_code = 0;
    g_ff_player.error_stage[0] = 0;
    g_ff_player.position_ms = 0;
    g_ff_player.duration_ms = 0;
    g_ff_player.audio_clock_us = 0;
    g_ff_player.video_start_pts_us = UINT64_MAX;
    g_ff_player.wall_start_us = 0;
    g_ff_player.has_audio = 0;
    g_ff_player.is_live = 0;
    g_ff_player.frame_ready = 0;
    g_ff_player.frame_width = 0;
    g_ff_player.frame_height = 0;
    g_ff_player.thread = sceKernelCreateThread("sf_ffmpeg_player",
        sf_ff_player_worker, SF_FF_PLAYER_PRIORITY, SF_FF_PLAYER_STACK, 0, 0, NULL);
    if (g_ff_player.thread < 0) {
        result = g_ff_player.thread;
        sf_ffmpeg_player_stop();
        return result;
    }
    result = sceKernelStartThread(g_ff_player.thread, 0, NULL);
    if (result < 0) {
        sf_ffmpeg_player_stop();
        return result;
    }
    return 0;
}

int sf_ffmpeg_player_open(const char *url,
    const SfHttpStreamHeader *headers, size_t header_count)
{
    if (!sf_http_url_is_allowed(url)) return -1;
    return sf_ffmpeg_player_open_protocol(url, headers, header_count, SF_STREAM_HLS);
}

int sf_ffmpeg_player_open_stream(const SfStream *stream)
{
    SfHttpStreamHeader headers[SF_HTTP_STREAM_HEADER_MAX];
    size_t i;

    if (stream == NULL || stream->url[0] == '\0' ||
        memchr(stream->url, '\0', sizeof(stream->url)) == NULL ||
        (stream->protocol != SF_STREAM_HLS &&
         stream->protocol != SF_STREAM_MPEG_TS &&
         stream->protocol != SF_STREAM_AUTO) ||
        stream->header_count > SF_HTTP_STREAM_HEADER_MAX) {
        return AVERROR(EINVAL);
    }

    memset(headers, 0, sizeof(headers));
    for (i = 0; i < stream->header_count; ++i) {
        if (memchr(stream->headers[i].name, '\0',
                sizeof(stream->headers[i].name)) == NULL ||
            memchr(stream->headers[i].value, '\0',
                sizeof(stream->headers[i].value)) == NULL ||
            stream->headers[i].name[0] == '\0' ||
            snprintf(headers[i].name, sizeof(headers[i].name), "%s",
                stream->headers[i].name) >= (int)sizeof(headers[i].name) ||
            snprintf(headers[i].value, sizeof(headers[i].value), "%s",
                stream->headers[i].value) >= (int)sizeof(headers[i].value)) {
            return AVERROR(EINVAL);
        }
    }

    return sf_ffmpeg_player_open_protocol(stream->url, headers,
        stream->header_count, stream->protocol);
}

int sf_ffmpeg_player_open_media(const SfMediaItem *media, const SfStream *stream)
{
    if (media == NULL || media->id[0] == '\0' ||
        memchr(media->id, '\0', sizeof(media->id)) == NULL ||
        media->type == SF_MEDIA_LIVE_CHANNEL) return AVERROR(EINVAL);
    sf_ffmpeg_player_stop();
    if (snprintf(g_resume_media_key, sizeof(g_resume_media_key), "%s:%s",
        media->provider_id, media->id) >= (int)sizeof(g_resume_media_key)) return AVERROR(EINVAL);
    g_resume_key_pending = 1;
    sf_player_subtitles_unload();
    g_resume_last_saved_ms = 0;
    return sf_ffmpeg_player_open_stream(stream);
}

int sf_ffmpeg_player_load_external_subtitles(const char *subtitle_path)
{
    return sf_player_subtitles_load(subtitle_path);
}

void sf_ffmpeg_player_clear_external_subtitles(void)
{
    sf_player_subtitles_unload();
}

void sf_ffmpeg_player_update(void)
{
    unsigned int width, height, y;
    uint8_t *destination;
    unsigned int destination_pitch;
    if (g_resume_media_key[0] != '\0' && !g_ff_player.is_live &&
        g_ff_player.duration_ms > 0 &&
        g_ff_player.position_ms >= g_resume_last_saved_ms + 10000U) {
        if (sf_player_resume_save(g_resume_media_key, g_ff_player.position_ms,
            g_ff_player.duration_ms) == 0)
            g_resume_last_saved_ms = g_ff_player.position_ms;
    }
    if (g_ff_player.mutex < 0) return;
    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    if (!g_ff_player.frame_ready) {
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
        return;
    }
    if (g_ff_player.has_audio &&
        g_ff_player.frame_pts_us != UINT64_MAX &&
        g_ff_player.frame_pts_us > g_ff_player.audio_clock_us + 30000u) {
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
        return;
    }
    if (!g_ff_player.has_audio &&
        g_ff_player.frame_pts_us != UINT64_MAX &&
        g_ff_player.video_start_pts_us != UINT64_MAX &&
        sceKernelGetSystemTimeWide() - g_ff_player.wall_start_us + 10000u <
            g_ff_player.frame_pts_us - g_ff_player.video_start_pts_us) {
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
        return;
    }
    width = g_ff_player.frame_width;
    height = g_ff_player.frame_height;
    if (g_ff_player.texture == NULL ||
        g_ff_player.texture_width != width ||
        g_ff_player.texture_height != height) {
        vita2d_wait_rendering_done();
        if (g_ff_player.texture != NULL) vita2d_free_texture(g_ff_player.texture);
        g_ff_player.texture = vita2d_create_empty_texture_format(
            width, height, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR);
        if (g_ff_player.texture == NULL) {
            g_ff_player.frame_ready = 0;
            sceKernelUnlockMutex(g_ff_player.mutex, 1);
            return;
        }
        vita2d_texture_set_filters(g_ff_player.texture,
            SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR);
        g_ff_player.texture_width = width;
        g_ff_player.texture_height = height;
    }
    destination_pitch = vita2d_texture_get_stride(g_ff_player.texture);
    destination = vita2d_texture_get_datap(g_ff_player.texture);
    if (destination != NULL && destination_pitch >= width * 4u) {
        for (y = 0; y < height; ++y) {
            memcpy(destination + (size_t)y * destination_pitch,
                g_ff_player.frame_buffer + (size_t)y * SF_FF_PLAYER_MAX_WIDTH * 4u,
                (size_t)width * 4u);
        }
        g_ff_player.frame_ready = 0;
    }
    sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

void sf_ffmpeg_player_draw(void)
{
    float scale, x, y;
    if (g_ff_player.texture == NULL) {
        vita2d_draw_rectangle(0, 0, 960, 544, 0xFF000000);
        return;
    }
    vita2d_draw_rectangle(0, 0, 960, 544, 0xFF000000);
    scale = fminf(960.0f / (float)g_ff_player.texture_width,
                  544.0f / (float)g_ff_player.texture_height);
    x = (960.0f - (float)g_ff_player.texture_width * scale) * 0.5f;
    y = (544.0f - (float)g_ff_player.texture_height * scale) * 0.5f;
    vita2d_draw_texture_scale(g_ff_player.texture, x, y, scale, scale);
}

void sf_ffmpeg_player_set_paused(int paused)
{
    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.paused = paused != 0;
    if (g_ff_player.state == SF_FFMPEG_PLAYER_PLAYING && paused)
        g_ff_player.state = SF_FFMPEG_PLAYER_PAUSED;
    else if (g_ff_player.state == SF_FFMPEG_PLAYER_PAUSED && !paused)
        g_ff_player.state = SF_FFMPEG_PLAYER_PLAYING;
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

int sf_ffmpeg_player_seek(uint64_t position_ms)
{
    if (g_ff_player.mutex < 0) return -1;
    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    if (g_ff_player.is_live || g_ff_player.duration_ms == 0U) {
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
        return -1;
    }
    if (position_ms > g_ff_player.duration_ms)
        position_ms = g_ff_player.duration_ms;
    g_ff_player.seek_target_ms = position_ms;
    g_ff_player.seek_pending = 1;
    sceKernelUnlockMutex(g_ff_player.mutex, 1);
    return 0;
}

void sf_ffmpeg_player_set_volume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 10) volume = 10;
    if (g_ff_player.mutex >= 0)
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.volume = volume;
    if (g_ff_player.mutex >= 0)
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

int sf_ffmpeg_player_select_audio(unsigned int track_ordinal)
{
    if (g_ff_player.mutex < 0) return -1;
    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    if (track_ordinal >= g_ff_player.audio_track_count ||
        g_ff_player.state == SF_FFMPEG_PLAYER_IDLE ||
        g_ff_player.state == SF_FFMPEG_PLAYER_ERROR) {
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
        return -1;
    }
    g_ff_player.requested_audio_track = track_ordinal;
    g_ff_player.audio_switch_pending = 1;
    sceKernelUnlockMutex(g_ff_player.mutex, 1);
    return 0;
}

void sf_ffmpeg_player_get_status(SfFfmpegPlayerStatus *status)
{
    if (status == NULL) return;
    memset(status, 0, sizeof(*status));
    if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    status->state = g_ff_player.state;
    status->error_code = g_ff_player.error_code;
    status->position_ms = g_ff_player.position_ms;
    status->duration_ms = g_ff_player.duration_ms;
    status->width = g_ff_player.frame_width;
    status->height = g_ff_player.frame_height;
    status->is_live = (unsigned char)g_ff_player.is_live;
    status->has_audio = (unsigned char)g_ff_player.has_audio;
    status->audio_track_count = g_ff_player.audio_track_count;
    status->subtitle_track_count = g_ff_player.subtitle_track_count;
    status->selected_audio_track = g_ff_player.selected_audio_track;
    memcpy(status->audio_tracks, g_ff_player.audio_tracks, sizeof(status->audio_tracks));
    memcpy(status->subtitle_tracks, g_ff_player.subtitle_tracks, sizeof(status->subtitle_tracks));
    snprintf(status->error_stage, sizeof(status->error_stage), "%s",
        g_ff_player.error_stage);
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
    sf_player_subtitles_current(status->position_ms, status->subtitle_text,
        sizeof(status->subtitle_text));
}

int sf_ffmpeg_player_is_active(void)
{
    int active;
    if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    active = g_ff_player.state != SF_FFMPEG_PLAYER_IDLE;
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
    return active;
}

void sf_ffmpeg_player_stop(void)
{
    if (g_resume_media_key[0] != '\0' &&
        g_ff_player.state != SF_FFMPEG_PLAYER_IDLE &&
        !g_ff_player.is_live && g_ff_player.duration_ms > 0) {
        sf_player_resume_save(g_resume_media_key, g_ff_player.position_ms,
            g_ff_player.duration_ms);
    }
    if (g_ff_player.mutex >= 0) {
        sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
        g_ff_player.running = 0;
        sceKernelUnlockMutex(g_ff_player.mutex, 1);
    } else {
        g_ff_player.running = 0;
    }
    if (g_ff_player.thread >= 0) {
        sf_http_stream_abort_all();
        sceKernelWaitThreadEnd(g_ff_player.thread, NULL, NULL);
        sceKernelDeleteThread(g_ff_player.thread);
        g_ff_player.thread = -1;
    }
    if (g_ff_player.texture != NULL) {
        vita2d_wait_rendering_done();
        vita2d_free_texture(g_ff_player.texture);
        g_ff_player.texture = NULL;
    }
    if (g_ff_player.mutex >= 0) {
        sceKernelDeleteMutex(g_ff_player.mutex);
        g_ff_player.mutex = -1;
    }
    g_ff_player.running = 0;
    g_ff_player.paused = 0;
    g_ff_player.state = SF_FFMPEG_PLAYER_IDLE;
    g_ff_player.error_code = 0;
    g_ff_player.frame_ready = 0;
    g_ff_player.frame_width = 0;
    g_ff_player.frame_height = 0;
    g_ff_player.texture_width = 0;
    g_ff_player.texture_height = 0;
    g_ff_player.header_count = 0;
}
