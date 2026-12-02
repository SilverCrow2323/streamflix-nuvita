#ifndef STREAMFLIX_IPTV_H
#define STREAMFLIX_IPTV_H

#include <stddef.h>

#define SF_IPTV_CHANNEL_NAME_MAX 128
#define SF_IPTV_CHANNEL_URL_MAX 512
#define SF_IPTV_CHANNEL_LOGO_MAX 256
#define SF_IPTV_CHANNEL_GROUP_MAX 64
#define SF_IPTV_CHANNELS_MAX 256

typedef struct {
    char name[SF_IPTV_CHANNEL_NAME_MAX];
    char url[SF_IPTV_CHANNEL_URL_MAX];
    char logo[SF_IPTV_CHANNEL_LOGO_MAX];
    char group[SF_IPTV_CHANNEL_GROUP_MAX];
    char user_agent[128];
    char referrer[SF_IPTV_CHANNEL_URL_MAX];
} SfIptvChannel;

/*
 * Parse an M3U playlist into caller-owned records.
 * Only HTTP(S) stream URLs are accepted. Attribute and line lengths are
 * bounded; malformed entries are skipped; capacity exhaustion is explicit.
 */
int sf_iptv_parse_m3u(
    const char *data, size_t size,
    SfIptvChannel *channels, size_t capacity, size_t *written
);

#endif
