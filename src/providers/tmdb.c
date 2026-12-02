#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <psp2/io/fcntl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>

#include "streamflix/http.h"
#include "streamflix/tmdb.h"
#include "streamflix/i18n.h"

#define SF_TMDB_TOKEN_PATH "ux0:data/streamflix-nuvita/tmdb.token"
#define SF_TMDB_TOKEN_MAX 512
#define SF_TMDB_QUERY_MAX 192
#define SF_TMDB_URL_MAX 1024

static char g_tmdb_response[SF_HTTP_MAX_BODY];
static char g_tmdb_image_response[SF_HTTP_MAX_BODY];

static int sf_tmdb_read_token(char *token, size_t capacity)
{
    SceUID file;
    int bytes;
    size_t length;
    size_t start;
    size_t end;

    if (token == NULL || capacity < 2) {
        return 0;
    }

    file = sceIoOpen(SF_TMDB_TOKEN_PATH, SCE_O_RDONLY, 0);
    if (file < 0) {
        return 0;
    }

    bytes = sceIoRead(file, token, (unsigned int)(capacity - 1));
    sceIoClose(file);

    if (bytes <= 0 || (size_t)bytes >= capacity - 1) {
        token[0] = '\0';
        return 0;
    }

    token[bytes] = '\0';
    length = (size_t)bytes;
    start = 0;
    end = length;

    while (start < end && isspace((unsigned char)token[start])) {
        ++start;
    }
    while (end > start && isspace((unsigned char)token[end - 1])) {
        --end;
    }

    if (start == end) {
        token[0] = '\0';
        return 0;
    }

    if (start != 0) {
        memmove(token, token + start, end - start);
    }
    token[end - start] = '\0';
    return 1;
}

static int sf_tmdb_url_encode(
    const char *source,
    char *destination,
    size_t capacity
)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t output = 0;

    if (source == NULL || destination == NULL || capacity == 0) {
        return 0;
    }

    while (*source != '\0') {
        unsigned char value = (unsigned char)*source++;

        if ((value >= 'a' && value <= 'z') ||
            (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9') ||
            value == '-' || value == '_' || value == '.' || value == '~') {
            if (output + 1 >= capacity) {
                return 0;
            }
            destination[output++] = (char)value;
        } else {
            if (output + 3 >= capacity) {
                return 0;
            }
            destination[output++] = '%';
            destination[output++] = hex[value >> 4];
            destination[output++] = hex[value & 0x0F];
        }
    }

    destination[output] = '\0';
    return 1;
}

static SfProviderResult sf_tmdb_fetch_url(
    const char *url,
    size_t *response_size
)
{
    char token[SF_TMDB_TOKEN_MAX];
    char auth_header[SF_TMDB_TOKEN_MAX + 16];
    int http_status = 0;
    int auth_size;
    SfProviderResult result;

    if (url == NULL || response_size == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *response_size = 0;

    if (!sf_tmdb_read_token(token, sizeof(token))) {
        return SF_PROVIDER_ERR_UNAUTHORIZED;
    }

    auth_size = snprintf(auth_header, sizeof(auth_header), "Bearer %s", token);
    memset(token, 0, sizeof(token));
    if (auth_size < 0 || (size_t)auth_size >= sizeof(auth_header)) {
        memset(auth_header, 0, sizeof(auth_header));
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_http_get(
        url,
        auth_header,
        g_tmdb_response,
        sizeof(g_tmdb_response),
        response_size,
        &http_status
    );
    memset(auth_header, 0, sizeof(auth_header));
    return result;
}

static const char *sf_tmdb_language(void)
{
    return sf_i18n_language() == SF_LANG_IT ? "it-IT" : "en-US";
}

static unsigned int sf_tmdb_page(unsigned int page)
{
    if (page == 0) {
        return 1;
    }
    return page > 500 ? 500 : page;
}

static SfProviderResult sf_tmdb_search(
    const char *endpoint,
    const char *query,
    unsigned int page,
    SfMediaItem *items,
    size_t capacity,
    size_t *written,
    int is_tv
)
{
    char encoded_query[SF_TMDB_QUERY_MAX * 3 + 1];
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int url_size;
    SfProviderResult result;

    if (written == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;

    if (query == NULL || query[0] == '\0' ||
        (items == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }
    if (strlen(query) >= SF_TMDB_QUERY_MAX) {
        return SF_PROVIDER_ERR_CAPACITY;
    }
    if (!sf_tmdb_url_encode(query, encoded_query, sizeof(encoded_query))) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    url_size = snprintf(
        url,
        sizeof(url),
        "https://api.themoviedb.org/3/search/%s?query=%s&include_adult=false&language=%s&page=%u",
        endpoint,
        encoded_query,
        sf_tmdb_language(),
        sf_tmdb_page(page)
    );
    if (url_size < 0 || (size_t)url_size >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }

    if (is_tv) {
        return sf_tmdb_parse_tv_search(
            g_tmdb_response, response_size, items, capacity, written
        );
    }
    return sf_tmdb_parse_movie_search(
        g_tmdb_response, response_size, items, capacity, written
    );
}

SfProviderResult sf_tmdb_search_movies(
    const char *query, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
)
{
    return sf_tmdb_search(
        "movie", query, page, items, capacity, written, 0
    );
}

SfProviderResult sf_tmdb_search_tv(
    const char *query, unsigned int page,
    SfMediaItem *items, size_t capacity, size_t *written
)
{
    return sf_tmdb_search(
        "tv", query, page, items, capacity, written, 1
    );
}

static SfProviderResult sf_tmdb_discover(
    const char *endpoint,
    unsigned int page,
    int genre_id,
    SfMediaItem *items,
    size_t capacity,
    size_t *written,
    int is_tv
)
{
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int url_size;
    SfProviderResult result;

    if (written == NULL || (items == NULL && capacity != 0) ||
        genre_id < 0 || genre_id > SF_GENRE_ID_MAX) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;

    if (genre_id > 0) {
        url_size = snprintf(
            url, sizeof(url),
            "https://api.themoviedb.org/3/discover/%s?include_adult=false&language=%s&page=%u&sort_by=popularity.desc&with_genres=%d",
            endpoint, sf_tmdb_language(), sf_tmdb_page(page), genre_id
        );
    } else {
        url_size = snprintf(
            url, sizeof(url),
            "https://api.themoviedb.org/3/discover/%s?include_adult=false&language=%s&page=%u&sort_by=popularity.desc",
            endpoint, sf_tmdb_language(), sf_tmdb_page(page)
        );
    }
    if (url_size < 0 || (size_t)url_size >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }

    if (is_tv) {
        return sf_tmdb_parse_tv_search(
            g_tmdb_response, response_size, items, capacity, written
        );
    }
    return sf_tmdb_parse_movie_search(
        g_tmdb_response, response_size, items, capacity, written
    );
}

SfProviderResult sf_tmdb_discover_movies(
    unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    return sf_tmdb_discover("movie", page, 0, items, capacity, written, 0);
}

SfProviderResult sf_tmdb_discover_tv(
    unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    return sf_tmdb_discover("tv", page, 0, items, capacity, written, 1);
}

SfProviderResult sf_tmdb_discover_movies_by_genre(
    int genre_id, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    if (genre_id <= 0) return SF_PROVIDER_ERR_PARSE;
    return sf_tmdb_discover("movie", page, genre_id, items, capacity, written, 0);
}

SfProviderResult sf_tmdb_discover_tv_by_genre(
    int genre_id, unsigned int page, SfMediaItem *items,
    size_t capacity, size_t *written
)
{
    if (genre_id <= 0) return SF_PROVIDER_ERR_PARSE;
    return sf_tmdb_discover("tv", page, genre_id, items, capacity, written, 1);
}

static SfProviderResult sf_tmdb_get_genres(
    const char *media_type, SfGenre *genres,
    size_t capacity, size_t *written
)
{
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int url_size;
    SfProviderResult result;

    if (written == NULL || (genres == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;
    url_size = snprintf(url, sizeof(url),
        "https://api.themoviedb.org/3/genre/%s/list?language=%s",
        media_type, sf_tmdb_language());
    if (url_size < 0 || (size_t)url_size >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }
    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }
    return sf_tmdb_parse_genres(
        g_tmdb_response, response_size, genres, capacity, written
    );
}

SfProviderResult sf_tmdb_get_movie_genres(
    SfGenre *genres, size_t capacity, size_t *written
)
{
    return sf_tmdb_get_genres("movie", genres, capacity, written);
}

SfProviderResult sf_tmdb_get_tv_genres(
    SfGenre *genres, size_t capacity, size_t *written
)
{
    return sf_tmdb_get_genres("tv", genres, capacity, written);
}

static int sf_tmdb_valid_id(const char *media_id)
{
    size_t length = 0;

    if (media_id == NULL || media_id[0] == '\0') {
        return 0;
    }

    while (media_id[length] != '\0') {
        if (!isdigit((unsigned char)media_id[length])) {
            return 0;
        }
        ++length;
        if (length > 16) {
            return 0;
        }
    }
    return 1;
}

static SfProviderResult sf_tmdb_details(
    const char *endpoint,
    const char *media_id,
    SfMediaItem *item,
    int is_tv
)
{
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int url_size;
    SfProviderResult result;

    if (!sf_tmdb_valid_id(media_id) || item == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }

    url_size = snprintf(
        url, sizeof(url),
        "https://api.themoviedb.org/3/%s/%s?language=%s",
        endpoint, media_id, sf_tmdb_language()
    );
    if (url_size < 0 || (size_t)url_size >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }

    if (is_tv) {
        return sf_tmdb_parse_tv_details(
            g_tmdb_response, response_size, item
        );
    }
    return sf_tmdb_parse_movie_details(
        g_tmdb_response, response_size, item
    );
}

SfProviderResult sf_tmdb_get_movie_details(
    const char *media_id, SfMediaItem *item
)
{
    return sf_tmdb_details("movie", media_id, item, 0);
}

SfProviderResult sf_tmdb_get_tv_details(
    const char *media_id, SfMediaItem *item
)
{
    return sf_tmdb_details("tv", media_id, item, 1);
}


static int sf_tmdb_poster_path(
    unsigned int cache_slot,
    char *path,
    size_t path_capacity
)
{
    int length;

    if (cache_slot > 3 || path == NULL || path_capacity == 0) {
        return 0;
    }

    length = snprintf(
        path, path_capacity,
        "ux0:data/streamflix-nuvita/cache/posters/poster_%u.jpg",
        cache_slot
    );
    return length >= 0 && (size_t)length < path_capacity;
}

void sf_tmdb_clear_poster_slot(unsigned int cache_slot)
{
    char path[128];

    if (sf_tmdb_poster_path(cache_slot, path, sizeof(path))) {
        sceIoRemove(path);
    }
}

SfProviderResult sf_tmdb_download_poster(
    const SfMediaItem *item,
    unsigned int cache_slot
)
{
    char path[128];
    size_t image_size = 0;
    int http_status = 0;
    SceUID file;
    int bytes_written;
    SfProviderResult result;

    if (item == NULL || cache_slot > 3 ||
        !sf_tmdb_poster_path(cache_slot, path, sizeof(path))) {
        return SF_PROVIDER_ERR_PARSE;
    }

    if (item->poster_url[0] == '\0') {
        sf_tmdb_clear_poster_slot(cache_slot);
        return SF_PROVIDER_ERR_PARSE;
    }

    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    sceIoMkdir("ux0:data/streamflix-nuvita/cache", 0777);
    sceIoMkdir("ux0:data/streamflix-nuvita/cache/posters", 0777);
    sceIoRemove(path);

    result = sf_http_get(
        item->poster_url,
        NULL,
        g_tmdb_image_response,
        sizeof(g_tmdb_image_response),
        &image_size,
        &http_status
    );
    if (result != SF_PROVIDER_OK || http_status != 200 || image_size == 0) {
        memset(g_tmdb_image_response, 0, sizeof(g_tmdb_image_response));
        return result == SF_PROVIDER_OK
            ? SF_PROVIDER_ERR_NETWORK : result;
    }

    file = sceIoOpen(
        path,
        SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC,
        0666
    );
    if (file < 0) {
        memset(g_tmdb_image_response, 0, sizeof(g_tmdb_image_response));
        return SF_PROVIDER_ERR_NETWORK;
    }

    bytes_written = sceIoWrite(
        file, g_tmdb_image_response, (unsigned int)image_size
    );
    sceIoClose(file);
    memset(g_tmdb_image_response, 0, sizeof(g_tmdb_image_response));

    if (bytes_written < 0 || (size_t)bytes_written != image_size) {
        sceIoRemove(path);
        return SF_PROVIDER_ERR_NETWORK;
    }

    return SF_PROVIDER_OK;
}

void sf_tmdb_shutdown(void)
{
    memset(g_tmdb_response, 0, sizeof(g_tmdb_response));
    memset(g_tmdb_image_response, 0, sizeof(g_tmdb_image_response));
    sf_http_shutdown();
}

SfProviderResult sf_tmdb_get_tv_seasons(
    const char *tv_id,
    SfSeason *seasons,
    size_t capacity,
    size_t *written
)
{
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int length;
    SfProviderResult result;

    if (!sf_tmdb_valid_id(tv_id) || written == NULL ||
        (seasons == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;

    length = snprintf(url, sizeof(url),
        "https://api.themoviedb.org/3/tv/%s?language=%s", tv_id, sf_tmdb_language());
    if (length < 0 || (size_t)length >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }
    return sf_tmdb_parse_tv_seasons(
        g_tmdb_response, response_size, seasons, capacity, written
    );
}

SfProviderResult sf_tmdb_get_season_episodes(
    const char *tv_id,
    int season_number,
    SfEpisode *episodes,
    size_t capacity,
    size_t *written
)
{
    char url[SF_TMDB_URL_MAX];
    size_t response_size = 0;
    int length;
    SfProviderResult result;

    if (!sf_tmdb_valid_id(tv_id) || season_number < 0 ||
        season_number > 100 || written == NULL ||
        (episodes == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;

    length = snprintf(url, sizeof(url),
        "https://api.themoviedb.org/3/tv/%s/season/%d?language=%s",
        tv_id, season_number, sf_tmdb_language());
    if (length < 0 || (size_t)length >= sizeof(url)) {
        return SF_PROVIDER_ERR_CAPACITY;
    }

    result = sf_tmdb_fetch_url(url, &response_size);
    if (result != SF_PROVIDER_OK) {
        return result;
    }
    return sf_tmdb_parse_season_episodes(
        g_tmdb_response, response_size, episodes, capacity, written
    );
}

