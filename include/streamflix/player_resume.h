#ifndef STREAMFLIX_PLAYER_RESUME_H
#define STREAMFLIX_PLAYER_RESUME_H

#include <stdint.h>

/* Per-file resume points stored under ux0:data/streamflix-nuvita/resume/. */
int sf_player_resume_load(const char *media_path, uint64_t *position_ms);
int sf_player_resume_save(const char *media_path, uint64_t position_ms,
                          uint64_t duration_ms);
int sf_player_resume_clear(const char *media_path);

#endif
