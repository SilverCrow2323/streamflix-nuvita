#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <jansson.h>
#include "streamflix/extractor_registry.h"
#include "streamflix/http.h"

static int sf_dailymotion_valid_id(const char *id, size_t length)
{
    size_t i;
    if (id == NULL || length == 0 || length >= SF_MEDIA_ID_MAX) return 0;
    for (i = 0; i < length; ++i) if (!isalnum((unsigned char)id[i])) return 0;
    return 1;
}

SfProviderResult sf_dailymotion_parse_video_id(
    const char *link, char *video_id, size_t video_id_capacity
)
{
    const char *candidate, *end, *scheme;
    size_t length;
    if (link == NULL || video_id == NULL || video_id_capacity < 2) return SF_PROVIDER_ERR_PARSE;
    video_id[0] = '\0';
    scheme = strstr(link, "://");
    if (scheme == NULL) {
        candidate = link;
        end = candidate + strlen(candidate);
    } else {
        const char *authority, *authority_end, *path;
        size_t host_length;
        if (strncmp(link, "https://", 8) != 0 || !sf_http_url_is_allowed(link))
            return SF_PROVIDER_ERR_PARSE;
        authority = link + 8;
        authority_end = strpbrk(authority, "/?#");
        if (authority_end == NULL) authority_end = link + strlen(link);
        host_length = (size_t)(authority_end - authority);
        if (!((host_length == strlen("www.dailymotion.com") &&
               strncasecmp(authority, "www.dailymotion.com", host_length) == 0) ||
              (host_length == strlen("dailymotion.com") &&
               strncasecmp(authority, "dailymotion.com", host_length) == 0) ||
              (host_length == strlen("geo.dailymotion.com") &&
               strncasecmp(authority, "geo.dailymotion.com", host_length) == 0)))
            return SF_PROVIDER_ERR_PARSE;
        path = authority_end;
        candidate = strstr(path, "/video/");
        if (candidate != NULL) candidate += strlen("/video/");
        else {
            candidate = strstr(path, "video=");
            if (candidate == NULL) return SF_PROVIDER_ERR_PARSE;
            candidate += strlen("video=");
        }
        end = strpbrk(candidate, "_/?#&");
        if (end == NULL) end = candidate + strlen(candidate);
    }
    length = (size_t)(end - candidate);
    if (!sf_dailymotion_valid_id(candidate, length) || length >= video_id_capacity)
        return SF_PROVIDER_ERR_PARSE;
    memcpy(video_id, candidate, length);
    video_id[length] = '\0';
    return SF_PROVIDER_OK;
}

SfProviderResult sf_dailymotion_parse_response(
    const char *json_data, size_t json_size, SfStream *stream
)
{
    json_error_t error;
    json_t *root, *qualities, *automatic;
    size_t i;
    if (json_data == NULL || json_size == 0 || stream == NULL) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }
    qualities = json_object_get(root, "qualities");
    automatic = json_is_object(qualities) ? json_object_get(qualities, "auto") : NULL;
    if (!json_is_array(automatic)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }
    for (i = 0; i < json_array_size(automatic); ++i) {
        json_t *entry = json_array_get(automatic, i);
        json_t *url_value;
        const char *url;
        if (!json_is_object(entry)) continue;
        url_value = json_object_get(entry, "url");
        if (!json_is_string(url_value)) continue;
        url = json_string_value(url_value);
        if (url == NULL || url[0] == '\0') continue;
        if (sf_extractor_resolve_direct_hls(url, stream) == SF_PROVIDER_OK) {
            snprintf(stream->headers[0].name, sizeof(stream->headers[0].name), "%s", "Referer");
            snprintf(stream->headers[0].value, sizeof(stream->headers[0].value), "%s", "https://geo.dailymotion.com");
            stream->header_count = 1;
            json_decref(root);
            return SF_PROVIDER_OK;
        }
    }
    json_decref(root);
    return SF_PROVIDER_ERR_UNSUPPORTED;
}
