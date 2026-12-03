#include <string.h>
#include <strings.h>

#include "streamflix/extractor_registry.h"
#include "streamflix/http.h"

static int sf_has_hls_suffix(const char *url)
{
    const char *path;
    const char *end;
    const char *slash;
    const char *dot;
    size_t length;

    if (url == NULL) return 0;
    path = strstr(url, "://");
    if (path == NULL) return 0;
    path += 3;
    slash = strpbrk(path, "/?#");
    if (slash == NULL || *slash != '/') return 0;
    end = strpbrk(slash, "?#");
    if (end == NULL) end = url + strlen(url);
    dot = end;
    while (dot > slash && dot[-1] != '.') --dot;
    if (dot <= slash || dot[-1] != '.') return 0;
    ++dot;
    length = (size_t)(end - dot);
    return length == 5u && strncasecmp(dot, "m3u8", 4u) == 0;
}

SfProviderResult sf_extractor_resolve_direct_hls(const char *url, SfStream *stream)
{
    size_t length;
    if (url == NULL || stream == NULL) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    if (!sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    if (!sf_has_hls_suffix(url)) return SF_PROVIDER_ERR_UNSUPPORTED;
    length = strlen(url);
    if (length >= sizeof(stream->url)) return SF_PROVIDER_ERR_CAPACITY;
    memcpy(stream->url, url, length + 1u);
    memcpy(stream->mime_type, "application/vnd.apple.mpegurl",
        sizeof("application/vnd.apple.mpegurl"));
    stream->protocol = SF_STREAM_HLS;
    return SF_PROVIDER_OK;
}
