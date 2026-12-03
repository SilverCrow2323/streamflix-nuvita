#ifndef STREAMFLIX_XMLTV_H
#define STREAMFLIX_XMLTV_H

#include <stddef.h>
#include <stdint.h>

#define SF_XMLTV_CHANNEL_ID_MAX 128
#define SF_XMLTV_TITLE_MAX 160
#define SF_XMLTV_DESCRIPTION_MAX 384
#define SF_XMLTV_MAX_PROGRAMMES 256

typedef struct {
    char channel_id[SF_XMLTV_CHANNEL_ID_MAX];
    char title[SF_XMLTV_TITLE_MAX];
    char description[SF_XMLTV_DESCRIPTION_MAX];
    int64_t start_epoch;
    int64_t stop_epoch;
} SfXmltvProgramme;

/* Parses XMLTV programme entries with explicit timezone offsets. */
int sf_xmltv_parse(const char *xml, size_t size,
    SfXmltvProgramme *programmes, size_t capacity, size_t *written);

int64_t sf_xmltv_datetime_to_epoch(int year, unsigned month, unsigned day,
    unsigned hour, unsigned minute, unsigned second);

/* Returns the current and next programme for an exact XMLTV channel id. */
int sf_xmltv_find_current_next(const SfXmltvProgramme *programmes,
    size_t count, const char *channel_id, int64_t now_epoch,
    SfXmltvProgramme *current, SfXmltvProgramme *next);

#endif
