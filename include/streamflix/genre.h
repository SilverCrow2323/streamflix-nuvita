#ifndef STREAMFLIX_GENRE_H
#define STREAMFLIX_GENRE_H

#define SF_GENRE_ID_MAX 1000000
#define SF_GENRE_NAME_MAX 64
#define SF_GENRES_MAX 32

typedef struct {
    int id;
    char name[SF_GENRE_NAME_MAX];
} SfGenre;

#endif
