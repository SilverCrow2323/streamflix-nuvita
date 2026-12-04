#include <string.h>
#include <strings.h>

#include "streamflix/extractor_registry.h"
#include "streamflix/http.h"
#include "streamflix/http_stream.h"

static int sf_url_has_suffix(const char *url, const char *suffix)
{
    const char *path, *end, *slash, *dot;
    size_t suffix_len;
    if (url == NULL || suffix == NULL) return 0;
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
    suffix_len = strlen(suffix);
    return (size_t)(end - dot) == suffix_len && strncasecmp(dot, suffix, suffix_len) == 0;
}

static int sf_url_contains_case_n(const char *text, size_t length, const char *needle)
{
    size_t n = strlen(needle);
    if (text == NULL || needle == NULL || n == 0 || length < n) return 0;
    for (size_t i = 0; i + n <= length; ++i) {
        if (strncasecmp(text + i, needle, n) == 0) return 1;
    }
    return 0;
}

static int sf_url_is_likely_stream_endpoint(const char *url)
{
    const char *scheme = strstr(url, "://");
    const char *path;
    const char *end;
    static const char *const tokens[] = {
        "live", "stream", "channel", "video", "movie", "episode", "hls", "vod"
    };
    if (scheme == NULL) return 0;
    path = strchr(scheme + 3, '/');
    if (path == NULL) return 0;
    end = strpbrk(path, "?#");
    if (end == NULL) end = url + strlen(url);
    for (size_t i = 0; i < sizeof(tokens) / sizeof(tokens[0]); ++i) {
        if (sf_url_contains_case_n(path, (size_t)(end - path), tokens[i])) return 1;
    }
    return 0;
}

SfProviderResult sf_extractor_resolve_direct_stream(const char *url, SfStream *stream)
{
    size_t length;
    if (url == NULL || stream == NULL) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    if (!sf_http_stream_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    if (sf_url_has_suffix(url, "mpd") || sf_url_has_suffix(url, "m3u"))
        return SF_PROVIDER_ERR_UNSUPPORTED;
    length = strlen(url);
    if (length >= sizeof(stream->url)) return SF_PROVIDER_ERR_CAPACITY;
    memcpy(stream->url, url, length + 1u);
    if (sf_url_has_suffix(url, "m3u8")) {
        memcpy(stream->mime_type, "application/vnd.apple.mpegurl",
            sizeof("application/vnd.apple.mpegurl"));
        stream->protocol = SF_STREAM_HLS;
    } else if (sf_url_has_suffix(url, "ts")) {
        memcpy(stream->mime_type, "video/mp2t", sizeof("video/mp2t"));
        stream->protocol = SF_STREAM_MPEG_TS;
    } else {
        /* Extensionless IPTV endpoints exist, but a normal web page must not
         * be treated as a stream merely because its URL is HTTPS. */
        if (!sf_url_is_likely_stream_endpoint(url))
            return SF_PROVIDER_ERR_UNSUPPORTED;
        memcpy(stream->mime_type, "application/octet-stream",
            sizeof("application/octet-stream"));
        stream->protocol = SF_STREAM_AUTO;
    }
    return SF_PROVIDER_OK;
}

SfProviderResult sf_extractor_resolve_direct_hls(const char *url, SfStream *stream)
{
    SfProviderResult result;
    if (!sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    result = sf_extractor_resolve_direct_stream(url, stream);
    if (result == SF_PROVIDER_OK && stream->protocol != SF_STREAM_HLS)
        return SF_PROVIDER_ERR_UNSUPPORTED;
    return result;
}
