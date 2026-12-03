#include "streamflix/vita_player.h"

#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/avplayer.h>
#include <psp2/audioout.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>

#include "playback/yuv.h"

#define SF_AVPLAYER_MAX_WIDTH 960U
#define SF_AVPLAYER_MAX_HEIGHT 544U
#define SF_AVPLAYER_AUDIO_STACK 0x10000
#define SF_AVPLAYER_AUDIO_PRIORITY 0x10000100

typedef struct {
    SceAvPlayerHandle handle;
    SceUID audio_thread;
    volatile int audio_running;
    volatile int paused;
    volatile int volume;
    int module_loaded;
    volatile int opened;
    int ended;
    unsigned int polls_without_frame;
    volatile int error;
    uint64_t duration_ms;
    uint64_t position_ms;
    unsigned int width;
    unsigned int height;
    vita2d_texture *texture;
} SfVitaPlayer;

static SfVitaPlayer g_player = {
    .handle = -1,
    .audio_thread = -1,
    .volume = 8
};

static unsigned int sf_next_power_of_two(unsigned int value)
{
    unsigned int result = 16U;
    while (result < value && result <= 0x40000000U) {
        result <<= 1;
    }
    return result;
}

static void *sf_av_alloc(void *arg, uint32_t alignment, uint32_t size)
{
    unsigned int safe_alignment = alignment < 16U ? 16U : alignment;
    (void)arg;
    if (size == 0U || safe_alignment > 0x40000000U) {
        return NULL;
    }
    safe_alignment = sf_next_power_of_two(safe_alignment);
    return memalign(safe_alignment, size);
}

static void sf_av_free(void *arg, void *ptr)
{
    (void)arg;
    free(ptr);
}

static unsigned int sf_round_up(unsigned int value, unsigned int alignment)
{
    if (value > UINT32_MAX - (alignment - 1U)) {
        return 0U;
    }
    return (value + alignment - 1U) & ~(alignment - 1U);
}

static void *sf_av_alloc_frame(void *arg, uint32_t alignment, uint32_t size)
{
    SceUID block;
    void *base = NULL;
    unsigned int rounded;
    (void)arg;
    (void)alignment;

    if (size == 0U) {
        return NULL;
    }

    rounded = sf_round_up(size, 0x40000U);
    if (rounded == 0U) {
        return NULL;
    }

    block = sceKernelAllocMemBlock(
        "sf_av_frame", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
        rounded, NULL
    );
    if (block < 0) {
        rounded = sf_round_up(size, 0x100000U);
        if (rounded == 0U) {
            return NULL;
        }
        block = sceKernelAllocMemBlock(
            "sf_av_frame", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW,
            rounded, NULL
        );
    }
    if (block < 0) {
        return NULL;
    }
    if (sceKernelGetMemBlockBase(block, &base) < 0 || base == NULL) {
        sceKernelFreeMemBlock(block);
        return NULL;
    }
    return base;
}

static void sf_av_free_frame(void *arg, void *ptr)
{
    SceUID block;
    (void)arg;
    if (ptr == NULL) {
        return;
    }
    block = sceKernelFindMemBlockByAddr(ptr, 0);
    if (block >= 0) {
        sceKernelFreeMemBlock(block);
    }
}

static int sf_audio_worker(SceSize args, void *argp)
{
    int port = -1;
    int current_rate = 0;
    int current_channels = 0;
    int current_frames = 0;
    int current_volume = -1;
    (void)args;
    (void)argp;

    while (g_player.audio_running) {
        SceAvPlayerFrameInfo frame;
        int channels;
        int sample_rate;
        int sample_frames;
        int mode;

        if (g_player.paused || !g_player.opened) {
            sceKernelDelayThread(4000);
            continue;
        }

        memset(&frame, 0, sizeof(frame));
        if (!sceAvPlayerGetAudioData(g_player.handle, &frame) ||
            frame.pData == NULL) {
            sceKernelDelayThread(2000);
            continue;
        }

        channels = (int)frame.details.audio.channelCount;
        sample_rate = (int)frame.details.audio.sampleRate;
        if (channels < 1 || channels > 2 || sample_rate <= 0 ||
            frame.details.audio.size == 0U ||
            frame.details.audio.size % (2U * (unsigned int)channels) != 0U) {
            continue;
        }

        sample_frames = (int)(frame.details.audio.size /
            (2U * (unsigned int)channels));
        if (sample_frames < 64 || sample_frames > 65472) {
            continue;
        }
        mode = channels == 1
            ? SCE_AUDIO_OUT_MODE_MONO : SCE_AUDIO_OUT_MODE_STEREO;

        if (port < 0) {
            port = sceAudioOutOpenPort(
                SCE_AUDIO_OUT_PORT_TYPE_BGM, sample_frames, sample_rate, mode
            );
            if (port < 0) {
                g_player.error = port;
                g_player.audio_running = 0;
                break;
            }
            current_rate = sample_rate;
            current_channels = channels;
            current_frames = sample_frames;
        } else if (sample_rate != current_rate ||
                   channels != current_channels ||
                   sample_frames != current_frames) {
            if (sceAudioOutSetConfig(port, sample_frames, sample_rate, mode) < 0) {
                continue;
            }
            current_rate = sample_rate;
            current_channels = channels;
            current_frames = sample_frames;
        }

        if (current_volume != g_player.volume) {
            int scaled_volume = 32768 * g_player.volume / 10;
            int volume[2] = { scaled_volume, scaled_volume };
            current_volume = g_player.volume;
            sceAudioOutSetVolume(
                port,
                SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH,
                volume
            );
        }
        sceAudioOutOutput(port, frame.pData);
    }

    if (port >= 0) {
        sceAudioOutOutput(port, NULL);
        sceAudioOutReleasePort(port);
    }
    return 0;
}

void sf_vita_player_stop(void)
{
    if (g_player.audio_thread >= 0) {
        g_player.audio_running = 0;
        sceKernelWaitThreadEnd(g_player.audio_thread, NULL, NULL);
        sceKernelDeleteThread(g_player.audio_thread);
        g_player.audio_thread = -1;
    }

    if (g_player.opened) {
        sceAvPlayerStop(g_player.handle);
        sceAvPlayerClose(g_player.handle);
        g_player.opened = 0;
    }

    if (g_player.texture != NULL) {
        vita2d_wait_rendering_done();
        vita2d_free_texture(g_player.texture);
        g_player.texture = NULL;
    }

    if (g_player.module_loaded) {
        sceSysmoduleUnloadModule(SCE_SYSMODULE_AVPLAYER);
        g_player.module_loaded = 0;
    }

    g_player.handle = -1;
    g_player.paused = 0;
    g_player.ended = 0;
    g_player.polls_without_frame = 0;
    g_player.error = 0;
    g_player.duration_ms = 0;
    g_player.position_ms = 0;
    g_player.width = 0;
    g_player.height = 0;
}

int sf_vita_player_open(const char *path)
{
    SceAvPlayerInitData init_data;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }
    sf_vita_player_stop();

    result = sceSysmoduleLoadModule(SCE_SYSMODULE_AVPLAYER);
    if (result < 0) {
        g_player.error = result;
        return result;
    }
    g_player.module_loaded = 1;

    memset(&init_data, 0, sizeof(init_data));
    init_data.memoryReplacement.allocate = sf_av_alloc;
    init_data.memoryReplacement.deallocate = sf_av_free;
    init_data.memoryReplacement.allocateTexture = sf_av_alloc_frame;
    init_data.memoryReplacement.deallocateTexture = sf_av_free_frame;
    init_data.basePriority = 0x60U;
    init_data.numOutputVideoFrameBuffers = 2;
    init_data.autoStart = SCE_TRUE;

    g_player.handle = sceAvPlayerInit(&init_data);
    if (g_player.handle < 0) {
        int error = g_player.handle;
        sf_vita_player_stop();
        g_player.error = error;
        return error;
    }
    g_player.opened = 1;

    result = sceAvPlayerAddSource(g_player.handle, path);
    if (result < 0) {
        sf_vita_player_stop();
        g_player.error = result;
        return result;
    }
    sceAvPlayerSetLooping(g_player.handle, SCE_FALSE);

    g_player.audio_running = 1;
    g_player.audio_thread = sceKernelCreateThread(
        "sf_audio", sf_audio_worker, SF_AVPLAYER_AUDIO_PRIORITY,
        SF_AVPLAYER_AUDIO_STACK, 0, 0, NULL
    );
    if (g_player.audio_thread < 0) {
        result = g_player.audio_thread;
        g_player.audio_running = 0;
        sf_vita_player_stop();
        g_player.error = result;
        return result;
    }

    result = sceKernelStartThread(g_player.audio_thread, 0, NULL);
    if (result < 0) {
        sceKernelDeleteThread(g_player.audio_thread);
        g_player.audio_thread = -1;
        g_player.audio_running = 0;
        sf_vita_player_stop();
        g_player.error = result;
        return result;
    }

    return 0;
}

int sf_vita_player_set_paused(int paused)
{
    int result;
    if (!g_player.opened) {
        return -1;
    }
    if (paused) {
        result = sceAvPlayerPause(g_player.handle);
    } else {
        result = sceAvPlayerResume(g_player.handle);
    }
    if (result >= 0) {
        g_player.paused = paused != 0;
    }
    return result;
}

int sf_vita_player_seek(uint64_t position_ms)
{
    if (!g_player.opened) {
        return -1;
    }
    if (g_player.duration_ms > 0 && position_ms > g_player.duration_ms) {
        position_ms = g_player.duration_ms;
    }
    return sceAvPlayerJumpToTime(g_player.handle, position_ms);
}

void sf_vita_player_set_volume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 10) volume = 10;
    g_player.volume = volume;
}

static void sf_player_update_duration(void)
{
    uint32_t index;
    uint64_t duration = 0;
    for (index = 0; index < 8U; ++index) {
        SceAvPlayerStreamInfo info;
        memset(&info, 0, sizeof(info));
        if (sceAvPlayerGetStreamInfo(g_player.handle, index, &info) < 0) {
            continue;
        }
        if (info.duration > duration) {
            duration = info.duration;
        }
    }
    g_player.duration_ms = duration;
}

static int sf_player_upload_frame(SceAvPlayerFrameInfo *frame)
{
    unsigned int width = frame->details.video.width;
    unsigned int height = frame->details.video.height;
    unsigned int source_pitch;
    unsigned int source_height;
    unsigned int destination_pitch;
    uint8_t *destination;

    if (width == 0U || height == 0U ||
        width > SF_AVPLAYER_MAX_WIDTH || height > SF_AVPLAYER_MAX_HEIGHT ||
        (width & 1U) != 0U || (height & 1U) != 0U) {
        return -1;
    }

    /* Matches the aligned NV12 frame layout observed in the Aniwatch Vita port. */
    source_pitch = (width + 15U) & ~15U;
    source_height = (height + 15U) & ~15U;

    if (g_player.texture == NULL ||
        width != g_player.width || height != g_player.height) {
        vita2d_texture *texture;
        vita2d_wait_rendering_done();
        if (g_player.texture != NULL) {
            vita2d_free_texture(g_player.texture);
        }
        texture = vita2d_create_empty_texture_format(
            width, height, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR
        );
        if (texture == NULL) {
            g_player.texture = NULL;
            g_player.width = 0;
            g_player.height = 0;
            return -1;
        }
        vita2d_texture_set_filters(
            texture, SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR
        );
        g_player.texture = texture;
        g_player.width = width;
        g_player.height = height;
    }

    destination_pitch = vita2d_texture_get_stride(g_player.texture);
    destination = (uint8_t *)vita2d_texture_get_datap(g_player.texture);
    if (destination == NULL || destination_pitch < width * 4U) {
        return -1;
    }

    if (sf_yuv420sp_to_rgba8888(
            frame->pData, width, height, source_pitch, source_height,
            SF_YUV420SP_NV12, destination, destination_pitch) != 0) {
        return -1;
    }

    return 0;
}

void sf_vita_player_update(void)
{
    SceAvPlayerFrameInfo frame;

    if (!g_player.opened || g_player.paused || g_player.ended) {
        return;
    }

    memset(&frame, 0, sizeof(frame));
    if (sceAvPlayerGetVideoData(g_player.handle, &frame) && frame.pData != NULL) {
        if (sf_player_upload_frame(&frame) < 0) {
            g_player.error = -2;
            g_player.ended = 1;
            return;
        }
        g_player.position_ms = frame.timeStamp;
        g_player.polls_without_frame = 0;
        if (g_player.duration_ms == 0U) {
            sf_player_update_duration();
        }
    } else if (g_player.polls_without_frame < UINT32_MAX) {
        ++g_player.polls_without_frame;
    }

    if (g_player.duration_ms == 0U) {
        sf_player_update_duration();
    }

    if (!sceAvPlayerIsActive(g_player.handle) &&
        (g_player.texture != NULL || g_player.polls_without_frame > 600U)) {
        if (g_player.texture != NULL) {
            g_player.position_ms = sceAvPlayerCurrentTime(g_player.handle);
            g_player.ended = 1;
        } else {
            g_player.error = -3;
            g_player.ended = 1;
        }
    }
}

void sf_vita_player_get_status(SfVitaPlayerStatus *status)
{
    if (status == NULL) {
        return;
    }
    memset(status, 0, sizeof(*status));
    status->state = SF_VITA_PLAYER_IDLE;

    if (g_player.error != 0) {
        status->state = SF_VITA_PLAYER_ERROR;
        status->error_code = g_player.error;
    } else if (g_player.ended) {
        status->state = g_player.texture != NULL
            ? SF_VITA_PLAYER_ENDED : SF_VITA_PLAYER_ERROR;
        status->error_code = g_player.error;
    } else if (g_player.opened) {
        status->state = g_player.paused
            ? SF_VITA_PLAYER_PAUSED : SF_VITA_PLAYER_PLAYING;
    }

    status->position_ms = g_player.opened
        ? sceAvPlayerCurrentTime(g_player.handle) : g_player.position_ms;
    status->duration_ms = g_player.duration_ms;
    status->width = g_player.width;
    status->height = g_player.height;
}

vita2d_texture *sf_vita_player_get_texture(void)
{
    return g_player.texture;
}
