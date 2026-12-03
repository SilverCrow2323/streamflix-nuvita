#ifndef STREAMFLIX_IPTV_H
#define STREAMFLIX_IPTV_H

#include <stddef.h>
#include "streamflix/xmltv.h"
#include "streamflix/provider.h"

#define SF_IPTV_CHANNEL_NAME_MAX 128
#define SF_IPTV_CHANNEL_URL_MAX 512
#define SF_IPTV_CHANNEL_LOGO_MAX 256
#define SF_IPTV_CHANNEL_GROUP_MAX 64
#define SF_IPTV_CHANNEL_TVG_ID_MAX 128
#define SF_IPTV_CHANNEL_TVG_NAME_MAX 128
#define SF_IPTV_CHANNEL_TVG_LANGUAGE_MAX 32
#define SF_IPTV_CHANNEL_TVG_COUNTRY_MAX 16
#define SF_IPTV_CHANNEL_EPG_URL_MAX 512
#define SF_IPTV_CHANNELS_MAX 256
#define SF_IPTV_REMOTE_BODY_MAX (2u * 1024u * 1024u)

typedef struct {
    char name[SF_IPTV_CHANNEL_NAME_MAX];
    char url[SF_IPTV_CHANNEL_URL_MAX];
    char logo[SF_IPTV_CHANNEL_LOGO_MAX];
    char group[SF_IPTV_CHANNEL_GROUP_MAX];
    char tvg_id[SF_IPTV_CHANNEL_TVG_ID_MAX];
    char tvg_name[SF_IPTV_CHANNEL_TVG_NAME_MAX];
    char tvg_language[SF_IPTV_CHANNEL_TVG_LANGUAGE_MAX];
    char tvg_country[SF_IPTV_CHANNEL_TVG_COUNTRY_MAX];
    char epg_url[SF_IPTV_CHANNEL_EPG_URL_MAX];
    char current_programme[SF_XMLTV_TITLE_MAX];
    char next_programme[SF_XMLTV_TITLE_MAX];
    unsigned int source_index;
    char user_agent[128];
    char referrer[SF_IPTV_CHANNEL_URL_MAX];
} SfIptvChannel;

/* Downloads and parses an XMLTV document from a playlist/provider EPG URL. */
SfProviderResult sf_iptv_load_epg(const char *url,
    SfXmltvProgramme *programmes, size_t capacity, size_t *written);

/*
 * Parses one page of an M3U playlist: the first `skip` valid channels are
 * ignored, then up to `capacity` channels are stored. source_index is the
 * absolute position in the playlist, so ordering survives paging. *has_more
 * (optional) is set to 1 when at least one more valid channel follows the page.
 * Returns 0 on success, -1 on invalid arguments.
 */
int sf_iptv_parse_m3u_page(
    const char *data, size_t size, size_t skip,
    SfIptvChannel *channels, size_t capacity,
    size_t *written, int *has_more
);

/* First-page parse; returns -2 when the playlist has more than `capacity` entries. */
int sf_iptv_parse_m3u(
    const char *data, size_t size,
    SfIptvChannel *channels, size_t capacity, size_t *written
);

/* Downloads a public preset over verified HTTPS, then parses its M3U entries. */
SfProviderResult sf_iptv_load_preset(
    const char *preset_id,
    SfIptvChannel *channels, size_t capacity, size_t *written
);

/*
 * Paged variant. skip == 0 always downloads a fresh playlist; skip > 0 re-parses
 * the snapshot downloaded for the same preset so every page comes from one
 * consistent copy (and no extra request is made), downloading only if that
 * snapshot is missing. *has_more (optional) reports whether more channels follow.
 */
SfProviderResult sf_iptv_load_preset_page(
    const char *preset_id, size_t skip,
    SfIptvChannel *channels, size_t capacity,
    size_t *written, int *has_more
);

#endif
