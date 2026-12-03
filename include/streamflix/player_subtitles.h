#ifndef STREAMFLIX_PLAYER_SUBTITLES_H
#define STREAMFLIX_PLAYER_SUBTITLES_H

#include <stddef.h>
#include <stdint.h>

#define SF_SUBTITLE_TEXT_MAX 384

/* Loads a sidecar named <video>.srt or <video>.vtt. Returns cue count. */
int sf_player_subtitles_load(const char *media_path);
void sf_player_subtitles_unload(void);
int sf_player_subtitles_current(uint64_t position_ms, char *out, size_t capacity);
int sf_player_subtitles_available(void);

#endif
