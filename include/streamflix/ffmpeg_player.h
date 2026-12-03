#ifndef STREAMFLIX_FFMPEG_PLAYER_H
#define STREAMFLIX_FFMPEG_PLAYER_H

#include <stdint.h>
#include "streamflix/http_stream.h"

typedef enum {
    SF_FFMPEG_PLAYER_IDLE = 0,
    SF_FFMPEG_PLAYER_OPENING,
    SF_FFMPEG_PLAYER_PLAYING,
    SF_FFMPEG_PLAYER_PAUSED,
    SF_FFMPEG_PLAYER_ENDED,
    SF_FFMPEG_PLAYER_ERROR
} SfFfmpegPlayerState;

typedef struct {
    SfFfmpegPlayerState state;
    int error_code;
    uint64_t position_ms;
    uint64_t duration_ms;
    unsigned int width;
    unsigned int height;
    unsigned char is_live;
    unsigned char has_audio;
    unsigned char audio_track_count;
    unsigned char audio_track_index;
    unsigned char subtitle_track_count;
    int subtitle_track_index; /* -1 means subtitles disabled */
    unsigned char subtitles_enabled;
    char subtitle_text[384];
} SfFfmpegPlayerStatus;

/* Starts an HTTPS HLS session asynchronously. H.264 + AAC are required. */
int sf_ffmpeg_player_open(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count
);
void sf_ffmpeg_player_update(void);
void sf_ffmpeg_player_draw(void);
void sf_ffmpeg_player_set_paused(int paused);
int sf_ffmpeg_player_seek(uint64_t position_ms);
void sf_ffmpeg_player_set_volume(int volume);
int sf_ffmpeg_player_cycle_audio(void);
int sf_ffmpeg_player_cycle_subtitle(void);
void sf_ffmpeg_player_set_subtitles_enabled(int enabled);
void sf_ffmpeg_player_get_status(SfFfmpegPlayerStatus *status);
int sf_ffmpeg_player_is_active(void);
void sf_ffmpeg_player_stop(void);

#endif
