#ifndef STREAMFLIX_PLAYBACK_H
#define STREAMFLIX_PLAYBACK_H

#include <stddef.h>
#include <stdint.h>

#include "streamflix/provider.h"

#define SF_PLAYBACK_URL_MAX 512
#define SF_PLAYBACK_HEADER_MAX 8
#define SF_PLAYBACK_HEADER_NAME_MAX 48
#define SF_PLAYBACK_HEADER_VALUE_MAX 256
#define SF_PLAYBACK_MESSAGE_MAX 96

typedef enum {
    SF_PLAYBACK_PROTOCOL_UNKNOWN = 0,
    SF_PLAYBACK_PROTOCOL_MP4,
    SF_PLAYBACK_PROTOCOL_HLS
} SfPlaybackProtocol;

typedef enum {
    SF_PLAYBACK_IDLE = 0,
    SF_PLAYBACK_OPENING,
    SF_PLAYBACK_BUFFERING,
    SF_PLAYBACK_PLAYING,
    SF_PLAYBACK_PAUSED,
    SF_PLAYBACK_ENDED,
    SF_PLAYBACK_ERROR
} SfPlaybackState;

typedef struct {
    char name[SF_PLAYBACK_HEADER_NAME_MAX];
    char value[SF_PLAYBACK_HEADER_VALUE_MAX];
} SfPlaybackHeader;

typedef struct {
    char url[SF_PLAYBACK_URL_MAX];
    SfPlaybackProtocol protocol;
    uint64_t duration_ms;
    unsigned char is_live;
    unsigned char header_count;
    SfPlaybackHeader headers[SF_PLAYBACK_HEADER_MAX];
} SfPlaybackSource;

typedef struct {
    SfPlaybackState state;
    uint64_t position_ms;
    uint64_t duration_ms;
    unsigned int width;
    unsigned int height;
    unsigned int buffering_percent;
    int error_code;
    char message[SF_PLAYBACK_MESSAGE_MAX];
} SfPlaybackStatus;

/*
 * Backend contract only. No Vita decoder is wired to this interface yet.
 * A backend must own its worker threads and join them before shutdown returns.
 * It must never log source headers, tokens or credential-bearing URLs.
 */
typedef struct {
    SfProviderResult (*open)(const SfPlaybackSource *source);
    void (*stop)(void);
    SfProviderResult (*pause)(int paused);
    SfProviderResult (*seek)(uint64_t position_ms);
    SfProviderResult (*poll)(SfPlaybackStatus *status);
    void (*shutdown)(void);
} SfPlaybackBackend;

#endif
