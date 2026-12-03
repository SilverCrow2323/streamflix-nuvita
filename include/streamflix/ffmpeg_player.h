#ifndef STREAMFLIX_FFMPEG_PLAYER_H
#define STREAMFLIX_FFMPEG_PLAYER_H

#include <stdint.h>
#include "streamflix/http_stream.h"
#include "streamflix/media.h"

typedef enum {
    SF_FFMPEG_PLAYER_IDLE = 0,
    SF_FFMPEG_PLAYER_OPENING,
    SF_FFMPEG_PLAYER_PLAYING,
    SF_FFMPEG_PLAYER_PAUSED,
    SF_FFMPEG_PLAYER_ENDED,
    SF_FFMPEG_PLAYER_ERROR
} SfFfmpegPlayerState;

typedef struct {
    int stream_index;
    char language[16];
    char title[64];
} SfFfmpegTrack;

#define SF_FFMPEG_TRACKS_MAX 8

typedef struct {
    SfFfmpegPlayerState state;
    int error_code;
    uint64_t position_ms;
    uint64_t duration_ms;
    unsigned int width;
    unsigned int height;
    unsigned char is_live;
    unsigned char has_audio;
    char error_stage[32];
    char subtitle_text[384];
    SfFfmpegTrack audio_tracks[SF_FFMPEG_TRACKS_MAX];
    SfFfmpegTrack subtitle_tracks[SF_FFMPEG_TRACKS_MAX];
    unsigned int audio_track_count;
    unsigned int subtitle_track_count;
    unsigned int selected_audio_track;
} SfFfmpegPlayerStatus;

/* Starts an HTTPS HLS session asynchronously. H.264 + AAC are required. */
int sf_ffmpeg_player_open(
    const char *url,
    const SfHttpStreamHeader *headers,
    size_t header_count
);

/* Opens a normalized provider/IPTV stream. This backend currently accepts
 * verified-HTTPS HLS only; unsupported protocols fail explicitly. */
int sf_ffmpeg_player_open_stream(const SfStream *stream);
int sf_ffmpeg_player_open_media(const SfMediaItem *media, const SfStream *stream);
int sf_ffmpeg_player_load_external_subtitles(const char *subtitle_path);
void sf_ffmpeg_player_clear_external_subtitles(void);
void sf_ffmpeg_player_update(void);
void sf_ffmpeg_player_draw(void);
void sf_ffmpeg_player_set_paused(int paused);
int sf_ffmpeg_player_seek(uint64_t position_ms);
void sf_ffmpeg_player_set_volume(int volume);
int sf_ffmpeg_player_select_audio(unsigned int track_ordinal);
void sf_ffmpeg_player_get_status(SfFfmpegPlayerStatus *status);
int sf_ffmpeg_player_is_active(void);
void sf_ffmpeg_player_stop(void);

#endif
