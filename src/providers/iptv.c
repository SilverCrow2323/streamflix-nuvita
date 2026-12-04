#include <stdio.h>
#include <string.h>

#include "streamflix/http.h"
#include "streamflix/iptv.h"
#include "streamflix/iptv_presets.h"

static char g_iptv_remote_body[SF_IPTV_REMOTE_BODY_MAX];
static char g_iptv_epg_body[SF_IPTV_REMOTE_BODY_MAX];

/* Snapshot of the last successfully downloaded playlist, shared by all pages. */
static char g_iptv_snapshot_preset[48];
static size_t g_iptv_snapshot_size;

SfProviderResult sf_iptv_load_epg(const char *url,
    SfXmltvProgramme *programmes, size_t capacity, size_t *written)
{
    size_t body_size = 0;
    int status = 0;
    SfProviderResult result;
    if (written == NULL || (programmes == NULL && capacity != 0) ||
        url == NULL || !sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    result = sf_http_get(url, NULL, g_iptv_epg_body, sizeof(g_iptv_epg_body),
        &body_size, &status);
    if (result != SF_PROVIDER_OK || status < 200 || status >= 300)
        return result == SF_PROVIDER_ERR_CAPACITY ? result : SF_PROVIDER_ERR_NETWORK;
    {
        int parsed = sf_xmltv_parse(g_iptv_epg_body, body_size,
            programmes, capacity, written);
        if (parsed == 0) return SF_PROVIDER_OK;
        return parsed == -2 ? SF_PROVIDER_ERR_CAPACITY : SF_PROVIDER_ERR_PARSE;
    }
}


SfProviderResult sf_iptv_load_preset_page(const char *preset_id, size_t skip,
                       SfIptvChannel *channels, size_t capacity,
                       size_t *written, int *has_more)
{
    const SfIptvPreset *preset;
    size_t body_size = 0;
    int status = 0;
    SfProviderResult result;

    if (has_more != NULL) *has_more = 0;
    if (written == NULL) return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    if (preset_id == NULL || (channels == NULL && capacity != 0)) return SF_PROVIDER_ERR_PARSE;

    preset = sf_iptv_presets_find(preset_id);
    if (preset == NULL || !sf_http_url_is_allowed(preset->playlist_url)) return SF_PROVIDER_ERR_PARSE;

    if (skip > 0 && g_iptv_snapshot_size > 0 &&
        strncmp(g_iptv_snapshot_preset, preset_id, sizeof(g_iptv_snapshot_preset)) == 0) {
        body_size = g_iptv_snapshot_size;
    } else {
        /* The buffer may be partially overwritten by a failed download. */
        g_iptv_snapshot_size = 0;
        g_iptv_snapshot_preset[0] = '\0';
        result = sf_http_get(preset->playlist_url, NULL,
            g_iptv_remote_body, sizeof(g_iptv_remote_body), &body_size, &status);
        if (result != SF_PROVIDER_OK || status < 200 || status >= 300)
            return result == SF_PROVIDER_ERR_CAPACITY ? result : SF_PROVIDER_ERR_NETWORK;
        snprintf(g_iptv_snapshot_preset, sizeof(g_iptv_snapshot_preset), "%s", preset_id);
        g_iptv_snapshot_size = body_size;
    }

    {
        int parsed = sf_iptv_parse_m3u_page(g_iptv_remote_body, body_size, skip,
            channels, capacity, written, has_more);
        return parsed == 0 ? SF_PROVIDER_OK : SF_PROVIDER_ERR_PARSE;
    }
}

SfProviderResult sf_iptv_load_preset(const char *preset_id,
                       SfIptvChannel *channels, size_t capacity, size_t *written)
{
    int more = 0;
    SfProviderResult result = sf_iptv_load_preset_page(preset_id, 0,
        channels, capacity, written, &more);
    /* Legacy contract: a playlist larger than `capacity` reports CAPACITY. */
    if (result == SF_PROVIDER_OK && more) return SF_PROVIDER_ERR_CAPACITY;
    return result;
}
