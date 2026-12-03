#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "streamflix/dailymotion.h"
#include "streamflix/http.h"
#include "streamflix/i18n.h"

#define SF_DAILYMOTION_URL_MAX 2048
static char g_dailymotion_response[SF_HTTP_MAX_BODY];

SfProviderResult sf_dailymotion_extract(const char *link, SfStream *stream)
{
    static const char alphabet[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    static const char user_agent[] =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
        "(KHTML, like Gecko) Chrome/121.0.0.0 Safari/537.36";
    char video_id[SF_MEDIA_ID_MAX], uuid[37], view_id[20], url[SF_DAILYMOTION_URL_MAX];
    SfHttpStreamHeader headers[4];
    size_t response_size = 0;
    int http_status = 0, url_size, i;
    time_t now;
    unsigned long long tail;
    SfProviderResult result;

    if (stream == NULL) return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    result = sf_dailymotion_parse_video_id(link, video_id, sizeof(video_id));
    if (result != SF_PROVIDER_OK) return result;
    now = time(NULL);
    if (now < 1) now = 1;
    tail = (((unsigned long long)(unsigned int)rand()) << 32) | (unsigned int)rand();
    snprintf(uuid, sizeof(uuid), "%08x-%04x-4%03x-%04x-%08x%04x",
        (unsigned int)rand(), (unsigned int)rand() & 0xffffu,
        (unsigned int)rand() & 0x0fffu,
        ((unsigned int)rand() & 0x3fffu) | 0x8000u,
        (unsigned int)(tail >> 16), (unsigned int)(tail & 0xffffu));
    for (i = 0; i < 19; ++i)
        view_id[i] = alphabet[(unsigned int)rand() % (unsigned int)(sizeof(alphabet) - 1)];
    view_id[19] = '\0';

    url_size = snprintf(url, sizeof(url),
        "https://geo.dailymotion.com/video/%s.json"
        "?legacy=true&player-id=xtv3w&is_native_app=0&app=com.dailymotion.neon"
        "&client_type=website&section_type=player&component_style=_&parallelCalls=1"
        "&locale=%s&dmV1st=%s&dmTs=%lld&dmViewId=%s",
        video_id, sf_i18n_language() == SF_LANG_IT ? "it" : "en",
        uuid, (long long)now, view_id);
    if (url_size < 0 || (size_t)url_size >= sizeof(url)) return SF_PROVIDER_ERR_CAPACITY;

    memset(headers, 0, sizeof(headers));
    snprintf(headers[0].name, sizeof(headers[0].name), "%s", "User-Agent");
    snprintf(headers[0].value, sizeof(headers[0].value), "%s", user_agent);
    snprintf(headers[1].name, sizeof(headers[1].name), "%s", "Referer");
    snprintf(headers[1].value, sizeof(headers[1].value), "%s", "https://geo.dailymotion.com/player/xtv3w.html?");
    snprintf(headers[2].name, sizeof(headers[2].name), "%s", "Accept");
    snprintf(headers[2].value, sizeof(headers[2].value), "%s", "application/json, text/plain, */*");
    snprintf(headers[3].name, sizeof(headers[3].name), "%s", "Accept-Language");
    snprintf(headers[3].value, sizeof(headers[3].value), "%s",
        sf_i18n_language() == SF_LANG_IT ? "it-IT,it;q=0.9" : "en-US,en;q=0.9");

    result = sf_http_get_with_headers(url, headers, 4, g_dailymotion_response,
        sizeof(g_dailymotion_response), &response_size, &http_status);
    if (result != SF_PROVIDER_OK) return result;
    return sf_dailymotion_parse_response(g_dailymotion_response, response_size, stream);
}
