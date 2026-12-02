#ifndef STREAMFLIX_IPTV_H
#define STREAMFLIX_IPTV_H

#include <stddef.h>
#include "streamflix/provider.h"

#define SF_IPTV_CHANNEL_NAME_MAX 128
#define SF_IPTV_CHANNEL_URL_MAX 512
#define SF_IPTV_CHANNEL_LOGO_MAX 256
#define SF_IPTV_CHANNEL_GROUP_MAX 64
#define SF_IPTV_CHANNELS_MAX 256
#define SF_IPTV_REMOTE_BODY_MAX (2u * 1024u * 1024u)

typedef struct {
    char name[SF_IPTV_CHANNEL_NAME_MAX];
    char url[SF_IPTV_CHANNEL_URL_MAX];
    char logo[SF_IPTV_CHANNEL_LOGO_MAX];
    char group[SF_IPTV_CHANNEL_GROUP_MAX];
    char user_agent[128];
    char referrer[SF_IPTV_CHANNEL_URL_MAX];
} SfIptvChannel;

int sf_iptv_parse_m3u(
    const char *data, size_t size,
    SfIptvChannel *channels, size_t capacity, size_t *written
);

/* Downloads a public preset over verified HTTPS, then parses its M3U entries. */
SfProviderResult sf_iptv_load_preset(
    const char *preset_id,
    SfIptvChannel *channels, size_t capacity, size_t *written
);

#endif
