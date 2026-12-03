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
#include <libavutil/error.h>
#include <libavutil/imgutils.h>
#include <libavutil/mem.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>

#include "streamflix/ffmpeg_http.h"
#include "streamflix/ffmpeg_player.h"
#include "streamflix/http.h"

#define SF_FF_PLAYER_MAX_WIDTH 960
#define SF_FF_PLAYER_MAX_HEIGHT 544
#define SF_FF_PLAYER_RGBA_SIZE (SF_FF_PLAYER_MAX_WIDTH * SF_FF_PLAYER_MAX_HEIGHT * 4)
#define SF_FF_PLAYER_STACK (256 * 1024)
#define SF_FF_PLAYER_PRIORITY 0x10000100

typedef struct {
    volatile int running;
    volatile int paused;
    int volume;
    int audio_track_count, audio_track_index;
    int subtitle_track_count, subtitle_track_index;
    int audio_switch_pending, audio_switch_target;
    int subtitle_switch_pending, subtitle_switch_target;
    int subtitles_enabled;
    uint64_t subtitle_start_ms, subtitle_end_ms;
    char subtitle_text[384];
    int seek_pending;
    uint64_t seek_target_ms;
    int thread;
    int mutex;
    SfFfmpegPlayerState state;
    int error_code;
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
    SfHttpStreamHeader headers[SF_HTTP_STREAM_HEADER_MAX];
    size_t header_count;
} SfFfmpegPlayer;

static SfFfmpegPlayer g_ff_player = {
    .thread = -1,
    .mutex = -1,
    .state = SF_FFMPEG_PLAYER_IDLE,
    .volume = 8,
    .subtitle_track_index = -1,
    .audio_switch_target = -1,
    .subtitle_switch_target = -1,
    .subtitles_enabled = 1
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


static int sf_ff_player_open_audio_stream(
    AVFormatContext *format, int stream_index,
    AVCodecContext **context_out, SwrContext **swr_out, int *sample_rate_out)
{
    const AVCodec *decoder = avcodec_find_decoder_by_name("aac_vita");
    AVCodecContext *context;
    SwrContext *swr = NULL;
    AVChannelLayout output_layout = AV_CHANNEL_LAYOUT_STEREO;
    int result;
    *context_out = NULL; *swr_out = NULL; *sample_rate_out = 0;
    if (decoder == NULL) return AVERROR_DECODER_NOT_FOUND;
    context = avcodec_alloc_context3(decoder);
    if (context == NULL) return AVERROR(ENOMEM);
    result = avcodec_parameters_to_context(context, format->streams[stream_index]->codecpar);
    if (result < 0) goto fail;
    context->thread_count = 1;
    result = avcodec_open2(context, decoder, NULL);
    if (result < 0) goto fail;
    if (context->sample_rate != 32000 && context->sample_rate != 44100 &&
        context->sample_rate != 48000) { result = AVERROR(EINVAL); goto fail; }
    result = swr_alloc_set_opts2(&swr, &output_layout, AV_SAMPLE_FMT_S16,
        context->sample_rate, &context->ch_layout, context->sample_fmt,
        context->sample_rate, 0, NULL);
    if (result < 0 || swr == NULL) goto fail;
    result = swr_init(swr);
    if (result < 0) goto fail;
    *context_out = context; *swr_out = swr; *sample_rate_out = context->sample_rate;
    return 0;
fail:
    if (swr != NULL) swr_free(&swr);
    avcodec_free_context(&context);
    return result;
}

static int sf_ff_player_open_subtitle_stream(
    AVFormatContext *format, int stream_index, AVCodecContext **context_out)
{
    const AVCodec *decoder =
        avcodec_find_decoder(format->streams[stream_index]->codecpar->codec_id);
    AVCodecContext *context;
    int result;
    *context_out = NULL;
    if (decoder == NULL) return AVERROR_DECODER_NOT_FOUND;
    context = avcodec_alloc_context3(decoder);
    if (context == NULL) return AVERROR(ENOMEM);
    result = avcodec_parameters_to_context(context, format->streams[stream_index]->codecpar);
    if (result < 0) { avcodec_free_context(&context); return result; }
    context->thread_count = 1;
    result = avcodec_open2(context, decoder, NULL);
    if (result < 0) { avcodec_free_context(&context); return result; }
    *context_out = context;
    return 0;
}

static void sf_ff_player_publish_subtitle(const AVSubtitle *subtitle, uint64_t packet_time_ms)
{
    char output[384];
    size_t used = 0;
    unsigned int i;
    uint64_t start_ms = packet_time_ms + subtitle->start_display_time;
    uint64_t end_ms = packet_time_ms + subtitle->end_display_time;
    output[0] = '\0';
    for (i = 0; i < subtitle->num_rects && used + 1 < sizeof(output); ++i) {
        const char *source = subtitle->rects[i]->text;
        if (source == NULL) continue;
        while (*source != '\0' && used + 1 < sizeof(output)) {
            if (*source == '<') {
                while (*source != '\0' && *source != '>') ++source;
                if (*source == '>') ++source;
                continue;
            }
            if (*source == '\\' && (source[1] == 'N' || source[1] == 'n')) {
                output[used++] = '\n'; source += 2; continue;
            }
            output[used++] = *source++;
        }
        if (i + 1 < subtitle->num_rects && used + 1 < sizeof(output))
            output[used++] = '\n';
    }
    output[used] = '\0';
    if (output[0] == '\0') return;
    if (end_ms <= start_ms) end_ms = start_ms + 3500U;
    if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    snprintf(g_ff_player.subtitle_text, sizeof(g_ff_player.subtitle_text), "%s", output);
    g_ff_player.subtitle_start_ms = start_ms;
    g_ff_player.subtitle_end_ms = end_ms;
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
}

static int sf_ff_player_worker(SceSize args, void *argp)
{
    AVFormatContext *format = NULL;
    AVCodecContext *video_ctx = NULL;
    AVCodecContext *audio_ctx = NULL;
    AVCodecContext *subtitle_ctx = NULL;
    const AVCodec *video_decoder;
    AVPacket *packet = NULL;
    AVFrame *frame = NULL;
    SwrContext *swr = NULL;
    struct SwsContext *sws = NULL;
    SfFfmpegHttpSession *http_session = NULL;
    int video_index = -1, audio_index = -1, subtitle_index = -1;
    int audio_indices[8], subtitle_indices[8];
    int audio_count = 0, subtitle_count = 0;
    int selected_audio_track = 0, selected_subtitle_track = -1;
    int audio_port = -1, audio_port_frames = 0;
    int audio_rate = 0;
    unsigned int i;
    int result = 0;
    int out_width = 0, out_height = 0;
    int last_src_width = 0, last_src_height = 0, last_src_format = -1;

    (void)args;
    (void)argp;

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
    result = sf_ffmpeg_http_open(format, g_ff_player.url,
        g_ff_player.headers, g_ff_player.header_count, &http_session);
    if (result < 0) goto cleanup;

    result = avformat_open_input(&format, g_ff_player.url,
        av_find_input_format("hls"), NULL);
    if (result < 0) goto cleanup;
    result = avformat_find_stream_info(format, NULL);
    if (result < 0) goto cleanup;

    for (i = 0; i < format->nb_streams; ++i) {
        AVCodecParameters *par = format->streams[i]->codecpar;
        if (par->codec_type == AVMEDIA_TYPE_VIDEO && video_index < 0)
            video_index = (int)i;
        else if (par->codec_type == AVMEDIA_TYPE_AUDIO &&
                 par->codec_id == AV_CODEC_ID_AAC && audio_count < 8) {
            audio_indices[audio_count++] = (int)i;
            if (audio_index < 0 || (format->streams[i]->disposition & AV_DISPOSITION_DEFAULT))
                audio_index = (int)i;
        } else if (par->codec_type == AVMEDIA_TYPE_SUBTITLE &&
                   (par->codec_id == AV_CODEC_ID_WEBVTT ||
                    par->codec_id == AV_CODEC_ID_MOV_TEXT ||
                    par->codec_id == AV_CODEC_ID_SUBRIP) && subtitle_count < 8) {
            subtitle_indices[subtitle_count++] = (int)i;
        }
    }
    if (video_index < 0) {
        result = AVERROR_STREAM_NOT_FOUND;
        goto cleanup;
    }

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
        for (i = 0; i < (unsigned int)audio_count; ++i)
            if (audio_indices[i] == audio_index) selected_audio_track = (int)i;
        result = sf_ff_player_open_audio_stream(format, audio_index,
            &audio_ctx, &swr, &audio_rate);
        if (result < 0) goto cleanup;
    }
    if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.audio_track_count = audio_count;
    g_ff_player.audio_track_index = selected_audio_track;
    g_ff_player.subtitle_track_count = subtitle_count;
    g_ff_player.subtitle_track_index = -1;
    g_ff_player.subtitles_enabled = 1;
    g_ff_player.subtitle_text[0] = '\0';
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);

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
        if (g_ff_player.paused) {
            sceKernelDelayThread(10000);
            continue;
        }
        int requested_audio_track = -2;
        int requested_subtitle_track = -2;
        if (g_ff_player.mutex >= 0)
            sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
        if (g_ff_player.audio_switch_pending) {
            requested_audio_track = g_ff_player.audio_switch_target;
            g_ff_player.audio_switch_pending = 0;
        }
        if (g_ff_player.subtitle_switch_pending) {
            requested_subtitle_track = g_ff_player.subtitle_switch_target;
            g_ff_player.subtitle_switch_pending = 0;
        }
        if (g_ff_player.seek_pending) {
            requested_seek_ms = g_ff_player.seek_target_ms;
            g_ff_player.seek_pending = 0;
            perform_seek = 1;
        }
        if (g_ff_player.mutex >= 0)
            sceKernelUnlockMutex(g_ff_player.mutex, 1);
        if (requested_audio_track != -2) {
            if (audio_port >= 0) {
                sceAudioOutOutput(audio_port, NULL);
                sceAudioOutReleasePort(audio_port);
                audio_port = -1; audio_port_frames = 0;
            }
            if (swr != NULL) swr_free(&swr);
            if (audio_ctx != NULL) avcodec_free_context(&audio_ctx);
            if (requested_audio_track >= 0 && requested_audio_track < audio_count) {
                audio_index = audio_indices[requested_audio_track];
                result = sf_ff_player_open_audio_stream(format, audio_index,
                    &audio_ctx, &swr, &audio_rate);
                if (result < 0) goto cleanup;
                selected_audio_track = requested_audio_track;
            } else { audio_index = -1; audio_rate = 0; }
            if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
            g_ff_player.audio_track_index = selected_audio_track;
            g_ff_player.has_audio = audio_ctx != NULL;
            g_ff_player.audio_clock_us = g_ff_player.position_ms * 1000U;
            if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
        }
        if (requested_subtitle_track != -2) {
            if (subtitle_ctx != NULL) avcodec_free_context(&subtitle_ctx);
            subtitle_index = -1;
            if (requested_subtitle_track >= 0 && requested_subtitle_track < subtitle_count) {
                subtitle_index = subtitle_indices[requested_subtitle_track];
                result = sf_ff_player_open_subtitle_stream(format, subtitle_index, &subtitle_ctx);
                if (result < 0) { subtitle_index = -1; subtitle_ctx = NULL; selected_subtitle_track = -1; result = 0; }
                else selected_subtitle_track = requested_subtitle_track;
            } else selected_subtitle_track = -1;
            if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
            g_ff_player.subtitle_track_index = selected_subtitle_track;
            g_ff_player.subtitle_text[0] = '\0';
            if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
        }
        if (perform_seek) {
            int seek_result = av_seek_frame(format, -1,
                av_rescale_q((int64_t)requested_seek_ms,
                    (AVRational){ 1, 1000 }, AV_TIME_BASE_Q),
                AVSEEK_FLAG_BACKWARD);
            if (seek_result >= 0) {
                avcodec_flush_buffers(video_ctx);
                if (audio_ctx != NULL) avcodec_flush_buffers(audio_ctx);
                if (subtitle_ctx != NULL) avcodec_flush_buffers(subtitle_ctx);
                if (g_ff_player.mutex >= 0)
                    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
                g_ff_player.position_ms = requested_seek_ms;
                g_ff_player.audio_clock_us = requested_seek_ms * 1000U;
                g_ff_player.video_start_pts_us = UINT64_MAX;
                g_ff_player.frame_ready = 0;
                g_ff_player.subtitle_text[0] = '\0';
                g_ff_player.subtitle_start_ms = 0;
                g_ff_player.subtitle_end_ms = 0;
                if (g_ff_player.mutex >= 0)
                    sceKernelUnlockMutex(g_ff_player.mutex, 1);
            }
        }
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
                    result = sf_ff_player_audio_output(frame,
                        format->streams[audio_index]->time_base, swr, audio_rate,
                        &audio_port, &audio_port_frames);
                    av_frame_unref(frame);
                    if (result < 0) break;
                }
                if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) result = 0;
            }
        } else if (packet->stream_index == subtitle_index && subtitle_ctx != NULL) {
            AVSubtitle decoded_subtitle;
            int got_subtitle = 0;
            memset(&decoded_subtitle, 0, sizeof(decoded_subtitle));
            result = avcodec_decode_subtitle2(subtitle_ctx, &decoded_subtitle,
                &got_subtitle, packet);
            if (result >= 0 && got_subtitle) {
                uint64_t base_us = sf_ff_player_pts_us(packet->pts,
                    format->streams[subtitle_index]->time_base);
                if (base_us == UINT64_MAX) base_us = g_ff_player.position_ms * 1000U;
                sf_ff_player_publish_subtitle(&decoded_subtitle, base_us / 1000U);
                avsubtitle_free(&decoded_subtitle);
            }
            result = 0;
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
    if (subtitle_ctx != NULL) avcodec_free_context(&subtitle_ctx);
    if (format != NULL) avformat_close_input(&format);
    if (http_session != NULL) sf_ffmpeg_http_close(http_session);
    if (!g_ff_player.running && g_ff_player.state != SF_FFMPEG_PLAYER_ERROR)
        sf_ff_player_set_state(SF_FFMPEG_PLAYER_ENDED, 0);
    g_ff_player.running = 0;
    return result;
}

int sf_ffmpeg_player_open(const char *url,
    const SfHttpStreamHeader *headers, size_t header_count)
{
    int result;
    if (url == NULL || header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0) ||
        !sf_http_url_is_allowed(url)) return -1;

    sf_ffmpeg_player_stop();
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
    g_ff_player.running = 1;
    g_ff_player.paused = 0;
    g_ff_player.seek_pending = 0;
    g_ff_player.audio_track_count = 0;
    g_ff_player.audio_track_index = 0;
    g_ff_player.subtitle_track_count = 0;
    g_ff_player.subtitle_track_index = -1;
    g_ff_player.audio_switch_pending = 0;
    g_ff_player.subtitle_switch_pending = 0;
    g_ff_player.subtitle_text[0] = '\0';
    g_ff_player.subtitles_enabled = 1;
    g_ff_player.state = SF_FFMPEG_PLAYER_OPENING;
    g_ff_player.error_code = 0;
    g_ff_player.position_ms = 0;
    g_ff_player.duration_ms = 0;
    g_ff_player.audio_clock_us = 0;
    g_ff_player.video_start_pts_us = UINT64_MAX;
    g_ff_player.wall_start_us = 0;
    g_ff_player.has_audio = 0;
    g_ff_player.is_live = 0;
    g_ff_player.frame_ready = 0;
    g_ff_player.audio_track_count = 0;
    g_ff_player.subtitle_track_count = 0;
    g_ff_player.subtitle_track_index = -1;
    g_ff_player.subtitle_text[0] = '\0';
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

void sf_ffmpeg_player_update(void)
{
    unsigned int width, height, y;
    uint8_t *destination;
    unsigned int destination_pitch;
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
    if (g_ff_player.texture == NULL) return;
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

int sf_ffmpeg_player_cycle_audio(void)
{
    int next;
    if (g_ff_player.mutex < 0) return -1;
    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    if (g_ff_player.audio_track_count < 2) { sceKernelUnlockMutex(g_ff_player.mutex, 1); return -1; }
    next = (g_ff_player.audio_track_index + 1) % g_ff_player.audio_track_count;
    g_ff_player.audio_switch_target = next; g_ff_player.audio_switch_pending = 1;
    sceKernelUnlockMutex(g_ff_player.mutex, 1);
    return next;
}

int sf_ffmpeg_player_cycle_subtitle(void)
{
    int next;
    if (g_ff_player.mutex < 0) return -1;
    sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    if (g_ff_player.subtitle_track_count == 0) { sceKernelUnlockMutex(g_ff_player.mutex, 1); return -1; }
    next = g_ff_player.subtitle_track_index + 1;
    if (next >= g_ff_player.subtitle_track_count) next = -1;
    g_ff_player.subtitle_switch_target = next; g_ff_player.subtitle_switch_pending = 1;
    sceKernelUnlockMutex(g_ff_player.mutex, 1);
    return next;
}

void sf_ffmpeg_player_set_subtitles_enabled(int enabled)
{
    if (g_ff_player.mutex >= 0) sceKernelLockMutex(g_ff_player.mutex, 1, NULL);
    g_ff_player.subtitles_enabled = enabled != 0;
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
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
    status->audio_track_count = (unsigned char)g_ff_player.audio_track_count;
    status->audio_track_index = (unsigned char)g_ff_player.audio_track_index;
    status->subtitle_track_count = (unsigned char)g_ff_player.subtitle_track_count;
    status->subtitle_track_index = g_ff_player.subtitle_track_index;
    status->subtitles_enabled = (unsigned char)g_ff_player.subtitles_enabled;
    if (g_ff_player.subtitles_enabled &&
        g_ff_player.position_ms >= g_ff_player.subtitle_start_ms &&
        g_ff_player.position_ms <= g_ff_player.subtitle_end_ms)
        snprintf(status->subtitle_text, sizeof(status->subtitle_text), "%s", g_ff_player.subtitle_text);
    if (g_ff_player.mutex >= 0) sceKernelUnlockMutex(g_ff_player.mutex, 1);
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
