#include <string.h>

#include "streamflix/http.h"
#include "streamflix/iptv.h"
#include "streamflix/iptv_presets.h"

static char g_iptv_remote_body[SF_IPTV_REMOTE_BODY_MAX];

int sf_iptv_load_preset(const char *preset_id,
                       SfIptvChannel *channels, size_t capacity, size_t *written)
{
    const SfIptvPreset *preset;
    size_t body_size = 0;
    int status = 0;
    SfProviderResult result;

    if (written == NULL) return -1;
    *written = 0;
    if (preset_id == NULL || (channels == NULL && capacity != 0)) return -1;

    preset = sf_iptv_presets_find(preset_id);
    if (preset == NULL || !sf_http_url_is_allowed(preset->playlist_url)) return -1;

    result = sf_http_get(preset->playlist_url, NULL,
        g_iptv_remote_body, sizeof(g_iptv_remote_body), &body_size, &status);
    if (result != SF_PROVIDER_OK || status < 200 || status >= 300) return -3;

    return sf_iptv_parse_m3u(g_iptv_remote_body, body_size,
        channels, capacity, written);
}
