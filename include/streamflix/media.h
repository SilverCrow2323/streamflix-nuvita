#ifndef STREAMFLIX_MEDIA_H
#define STREAMFLIX_MEDIA_H

#include <stddef.h>

#define SF_MEDIA_ID_MAX 64
#define SF_MEDIA_TITLE_MAX 128
#define SF_MEDIA_OVERVIEW_MAX 384
#define SF_MEDIA_IMAGE_URL_MAX 256
#define SF_PROVIDER_ID_MAX 32
#define SF_STREAM_URL_MAX 512
#define SF_STREAM_MIME_MAX 64
#define SF_SUBTITLE_LANG_MAX 12
#define SF_STREAM_HEADER_MAX 8
#define SF_STREAM_HEADER_NAME_MAX 48
#define SF_STREAM_HEADER_VALUE_MAX 256

typedef enum {
    SF_MEDIA_UNKNOWN = 0,
    SF_MEDIA_MOVIE,
    SF_MEDIA_TV_SHOW,
    SF_MEDIA_EPISODE,
    SF_MEDIA_LIVE_CHANNEL
} SfMediaType;

typedef struct {
    char id[SF_MEDIA_ID_MAX];
    char provider_id[SF_PROVIDER_ID_MAX];
    char title[SF_MEDIA_TITLE_MAX];
    char overview[SF_MEDIA_OVERVIEW_MAX];
    char poster_url[SF_MEDIA_IMAGE_URL_MAX];
    char backdrop_url[SF_MEDIA_IMAGE_URL_MAX];
    unsigned short year;
    unsigned short duration_minutes;
    unsigned char rating_tenths;
    SfMediaType type;
    unsigned int external_id;
} SfMediaItem;

typedef enum {
    SF_STREAM_UNKNOWN = 0,
    SF_STREAM_MP4,
    SF_STREAM_HLS,
    SF_STREAM_DASH,
    SF_STREAM_MPEG_TS,
    SF_STREAM_AUTO
} SfStreamProtocol;

typedef struct {
    char name[SF_STREAM_HEADER_NAME_MAX];
    char value[SF_STREAM_HEADER_VALUE_MAX];
} SfStreamHeader;

typedef struct {
    char url[SF_STREAM_URL_MAX];
    char mime_type[SF_STREAM_MIME_MAX];
    SfStreamProtocol protocol;
    SfStreamHeader headers[SF_STREAM_HEADER_MAX];
    size_t header_count;
} SfStream;

typedef struct {
    char url[SF_STREAM_URL_MAX];
    char language[SF_SUBTITLE_LANG_MAX];
    unsigned char is_default;
} SfSubtitle;

#endif
