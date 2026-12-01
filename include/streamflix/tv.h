#ifndef STREAMFLIX_TV_H
#define STREAMFLIX_TV_H

#include <stddef.h>

#define SF_TV_SEASONS_MAX 20
#define SF_TV_EPISODES_MAX 50

typedef struct {
    int season_number;
    char name[96];
    char overview[256];
    char poster_url[256];
    unsigned short episode_count;
    unsigned short year;
} SfSeason;

typedef struct {
    char id[64];
    unsigned short season_number;
    unsigned short episode_number;
    char name[128];
    char overview[384];
    unsigned short runtime_minutes;
} SfEpisode;

#endif
