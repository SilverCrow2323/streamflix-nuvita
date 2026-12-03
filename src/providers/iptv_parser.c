#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "streamflix/iptv.h"

static void sf_copy(char *out, size_t cap, const char *start, size_t len)
{
    if (cap == 0) return;
    if (len >= cap) len = cap - 1;
    memcpy(out, start, len);
    out[len] = '\0';
}

static int sf_http_stream_url(const char *url)
{
    const char *authority;
    const char *end;
    size_t i;
    if (url == NULL) return 0;
    if (strncmp(url, "https://", 8) == 0) authority = url + 8;
    else if (strncmp(url, "http://", 7) == 0) authority = url + 7;
    else return 0;
    end = authority + strcspn(authority, "/?#");
    if (end == authority) return 0;
    for (i = 0; authority + i < end; ++i) {
        unsigned char ch = (unsigned char)authority[i];
        if (isspace(ch) || ch == '@' || ch == '\\' || ch == '<' || ch == '>') return 0;
    }
    return 1;
}

static const char *sf_find_bytes(const char *haystack, size_t haystack_len,
                                 const char *needle, size_t needle_len)
{
    size_t i;
    if (needle_len == 0 || haystack_len < needle_len) return NULL;
    for (i = 0; i <= haystack_len - needle_len; ++i) {
        if (memcmp(haystack + i, needle, needle_len) == 0) return haystack + i;
    }
    return NULL;
}

static void sf_attr(const char *line, size_t len, const char *key,
                    char *out, size_t cap)
{
    size_t key_len = strlen(key);
    size_t i = 0;
    if (cap == 0) return;
    out[0] = '\0';
    while (i + key_len + 1 < len) {
        size_t value_start, value_end;
        if ((i == 0 || line[i - 1] == ' ' || line[i - 1] == ',') &&
            memcmp(line + i, key, key_len) == 0 &&
            line[i + key_len] == '=') {
            value_start = i + key_len + 1;
            if (value_start < len && line[value_start] == '"') {
                ++value_start;
                value_end = value_start;
                while (value_end < len && line[value_end] != '"') ++value_end;
            } else {
                value_end = value_start;
                while (value_end < len && line[value_end] != ',' &&
                       !isspace((unsigned char)line[value_end])) ++value_end;
            }
            sf_copy(out, cap, line + value_start, value_end - value_start);
            return;
        }
        ++i;
    }
}

static void sf_epg_attr(const char *line, size_t len, char *out, size_t cap)
{
    char candidate[SF_IPTV_CHANNEL_EPG_URL_MAX];
    sf_attr(line, len, "tvg-url", candidate, sizeof(candidate));
    if (candidate[0] == '\0') sf_attr(line, len, "url-tvg", candidate, sizeof(candidate));
    if (candidate[0] == '\0') sf_attr(line, len, "x-tvg-url", candidate, sizeof(candidate));
    if (sf_http_stream_url(candidate)) {
        snprintf(out, cap, "%s", candidate);
    }
}

int sf_iptv_parse_m3u_page(const char *data, size_t size, size_t skip,
                           SfIptvChannel *channels, size_t capacity,
                           size_t *written, int *has_more)
{
    size_t pos = 0, count = 0, seen = 0;
    SfIptvChannel pending;
    char global_epg_url[SF_IPTV_CHANNEL_EPG_URL_MAX] = {0};
    int have_info = 0;

    if (has_more != NULL) *has_more = 0;
    if (written == NULL) return -1;
    *written = 0;
    if (data == NULL || size == 0 || (channels == NULL && capacity != 0)) return -1;
    memset(&pending, 0, sizeof(pending));

    while (pos < size) {
        size_t start = pos, len;
        while (pos < size && data[pos] != '\n' && data[pos] != '\r') ++pos;
        len = pos - start;
        while (pos < size && (data[pos] == '\n' || data[pos] == '\r')) ++pos;
        while (len > 0 && isspace((unsigned char)data[start])) { ++start; --len; }
        while (len > 0 && isspace((unsigned char)data[start + len - 1])) --len;
        if (len == 0) continue;

        if (len >= 7 && memcmp(data + start, "#EXTM3U", 7) == 0) {
            sf_epg_attr(data + start, len, global_epg_url, sizeof(global_epg_url));
        } else if (len >= 7 && memcmp(data + start, "#EXTINF", 7) == 0) {
            const char *comma = memchr(data + start, ',', len);
            memset(&pending, 0, sizeof(pending));
            if (comma != NULL && comma < data + start + len) {
                const char *name = comma + 1;
                size_t name_len = (size_t)((data + start + len) - name);
                while (name_len > 0 && isspace((unsigned char)*name)) { ++name; --name_len; }
                sf_copy(pending.name, sizeof(pending.name), name, name_len);
            }
            sf_attr(data + start, len, "tvg-id", pending.tvg_id, sizeof(pending.tvg_id));
            sf_attr(data + start, len, "tvg-name", pending.tvg_name, sizeof(pending.tvg_name));
            sf_attr(data + start, len, "tvg-logo", pending.logo, sizeof(pending.logo));
            sf_attr(data + start, len, "group-title", pending.group, sizeof(pending.group));
            sf_attr(data + start, len, "tvg-language", pending.tvg_language, sizeof(pending.tvg_language));
            sf_attr(data + start, len, "tvg-country", pending.tvg_country, sizeof(pending.tvg_country));
            sf_epg_attr(data + start, len, pending.epg_url, sizeof(pending.epg_url));
            if (pending.epg_url[0] == '\0' && global_epg_url[0] != '\0')
                snprintf(pending.epg_url, sizeof(pending.epg_url), "%s", global_epg_url);
            if (pending.tvg_name[0] == '\0' && pending.tvg_id[0] == '\0')
                snprintf(pending.tvg_name, sizeof(pending.tvg_name), "%s", pending.name);
            sf_attr(data + start, len, "http-user-agent", pending.user_agent, sizeof(pending.user_agent));
            sf_attr(data + start, len, "http-referrer", pending.referrer, sizeof(pending.referrer));
            have_info = pending.name[0] != '\0';
        } else if (len > 14 && memcmp(data + start, "#EXTVLCOPT:", 11) == 0 && have_info) {
            if (sf_find_bytes(data + start, len, "http-user-agent=", 16) != NULL) {
                const char *v = sf_find_bytes(data + start, len, "http-user-agent=", 16) + 16;
                sf_copy(pending.user_agent, sizeof(pending.user_agent), v, strcspn(v, "\r\n"));
            } else if (sf_find_bytes(data + start, len, "http-referrer=", 14) != NULL) {
                const char *v = sf_find_bytes(data + start, len, "http-referrer=", 14) + 14;
                sf_copy(pending.referrer, sizeof(pending.referrer), v, strcspn(v, "\r\n"));
            }
        } else if (len > 9 && memcmp(data + start, "#EXTGRP:", 8) == 0 && have_info) {
            sf_copy(pending.group, sizeof(pending.group), data + start + 8, len - 8);
        } else if (have_info && ((len >= 8 && memcmp(data + start, "https://", 8) == 0) ||
                                 (len >= 7 && memcmp(data + start, "http://", 7) == 0))) {
            char url[SF_IPTV_CHANNEL_URL_MAX];
            sf_copy(url, sizeof(url), data + start, len);
            if (sf_http_stream_url(url)) {
                if (seen < skip) {
                    /* Valid channel that belongs to an earlier page. */
                    ++seen;
                } else {
                    if (count >= capacity) {
                        /* A further valid channel exists beyond this page. */
                        if (has_more != NULL) *has_more = 1;
                        *written = count;
                        return 0;
                    }
                    snprintf(pending.url, sizeof(pending.url), "%s", url);
                    pending.source_index = (unsigned int)seen;
                    channels[count++] = pending;
                    ++seen;
                }
            }
            have_info = 0;
        }
    }

    *written = count;
    return 0;
}

int sf_iptv_parse_m3u(const char *data, size_t size,
                      SfIptvChannel *channels, size_t capacity, size_t *written)
{
    int more = 0;
    int parsed = sf_iptv_parse_m3u_page(data, size, 0, channels, capacity,
        written, &more);
    if (parsed == 0 && more) return -2;
    return parsed;
}
