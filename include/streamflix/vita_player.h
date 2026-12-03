#ifndef STREAMFLIX_VITA_PLAYER_H
#define STREAMFLIX_VITA_PLAYER_H

#include <stdint.h>
#include <vita2d.h>

typedef enum {
    SF_VITA_PLAYER_IDLE = 0,
    SF_VITA_PLAYER_OPENING,
    SF_VITA_PLAYER_PLAYING,
    SF_VITA_PLAYER_PAUSED,
    SF_VITA_PLAYER_ENDED,
    SF_VITA_PLAYER_ERROR
} SfVitaPlayerState;

typedef struct {
    SfVitaPlayerState state;
    uint64_t position_ms;
    uint64_t duration_ms;
    unsigned int width;
    unsigned int height;
    int error_code;
} SfVitaPlayerStatus;

/* Local-file MP4 backend. Call update/draw on the main thread only. */
int sf_vita_player_open(const char *path);
void sf_vita_player_stop(void);
int sf_vita_player_set_paused(int paused);
int sf_vita_player_seek(uint64_t position_ms);
void sf_vita_player_set_volume(int volume);
void sf_vita_player_update(void);
void sf_vita_player_get_status(SfVitaPlayerStatus *status);
vita2d_texture *sf_vita_player_get_texture(void);

#endif
