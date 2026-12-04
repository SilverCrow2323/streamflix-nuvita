#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int sf_http_url_same_origin(const char *left, const char *right);

static int sf_ascii_alnum(char value)
{
    return (value >= 'a' && value <= 'z') ||
           (value >= 'A' && value <= 'Z') ||
           (value >= '0' && value <= '9');
}

static int sf_valid_port(const char *begin, const char *end)
{
    unsigned long port = 0;
    const char *cursor;

    if (begin == end) {
        return 0;
    }
    for (cursor = begin; cursor < end; ++cursor) {
        if (*cursor < '0' || *cursor > '9') {
            return 0;
        }
        port = (port * 10u) + (unsigned long)(*cursor - '0');
        if (port > 65535u) {
            return 0;
        }
    }
    return port > 0u;
}

static int sf_valid_dns_host(const char *begin, const char *end)
{
    const char *label = begin;
    const char *cursor;

    if (begin == end || (size_t)(end - begin) > 253u) {
        return 0;
    }
    for (cursor = begin; cursor <= end; ++cursor) {
        if (cursor == end || *cursor == '.') {
            size_t length = (size_t)(cursor - label);
            if (length == 0u || length > 63u ||
                label[0] == '-' || label[length - 1u] == '-') {
                return 0;
            }
            label = cursor + 1;
        } else if (!sf_ascii_alnum(*cursor) && *cursor != '-') {
            return 0;
        }
    }
    return 1;
}

int sf_http_url_is_allowed(const char *url)
{
    const char *authority;
    const char *end;
    const char *cursor;
    const char *port = NULL;

    if (url == NULL || strncmp(url, "https://", 8u) != 0) {
        return 0;
    }
    for (cursor = url; *cursor != '\0'; ++cursor) {
        unsigned char value = (unsigned char)*cursor;
        if (value <= 0x20u || value == 0x7fu || value == '\\') {
            return 0;
        }
    }

    authority = url + 8;
    end = authority;
    while (*end != '\0' && *end != '/' && *end != '?' && *end != '#') {
        if (*end == '@') {
            return 0;
        }
        ++end;
    }
    if (authority == end) {
        return 0;
    }

    if (*authority == '[') {
        const char *close = NULL;
        unsigned int colons = 0u;
        for (cursor = authority + 1; cursor < end; ++cursor) {
            if (*cursor == ']') {
                close = cursor;
                break;
            }
            if (*cursor == ':') {
                ++colons;
            } else if (!sf_ascii_alnum(*cursor) && *cursor != '.') {
                return 0;
            }
        }
        if (close == NULL || colons < 2u || close == authority + 1) {
            return 0;
        }
        if (close + 1 < end) {
            if (close[1] != ':') {
                return 0;
            }
            port = close + 2;
            if (!sf_valid_port(port, end)) {
                return 0;
            }
        }
        return 1;
    }

    for (cursor = authority; cursor < end; ++cursor) {
        if (*cursor == ':') {
            if (port != NULL) {
                return 0;
            }
            port = cursor + 1;
        }
    }
    if (port != NULL) {
        const char *colon = port - 1;
        if (!sf_valid_dns_host(authority, colon) || !sf_valid_port(port, end)) {
            return 0;
        }
    } else if (!sf_valid_dns_host(authority, end)) {
        return 0;
    }
    return 1;
}

static int sf_http_stream_normalize(const char *url, char *out, size_t capacity)
{
    int length;
    if (url == NULL || out == NULL || capacity < 9u) return 0;
    if (strncmp(url, "https://", 8u) == 0) {
        if (!sf_http_url_is_allowed(url)) return 0;
        length = snprintf(out, capacity, "%s", url);
    } else if (strncmp(url, "http://", 7u) == 0) {
        length = snprintf(out, capacity, "https://%s", url + 7);
    } else {
        return 0;
    }
    return length > 0 && (size_t)length < capacity && sf_http_url_is_allowed(out);
}

int sf_http_stream_url_is_allowed(const char *url)
{
    char normalized[2048];
    return sf_http_stream_normalize(url, normalized, sizeof(normalized));
}

int sf_http_stream_url_same_origin(const char *left, const char *right)
{
    char normalized_left[2048], normalized_right[2048];
    int left_http, right_http;
    if (left == NULL || right == NULL) return 0;
    left_http = strncmp(left, "http://", 7u) == 0;
    right_http = strncmp(right, "http://", 7u) == 0;
    if (left_http != right_http) return 0;
    if (!sf_http_stream_normalize(left, normalized_left, sizeof(normalized_left)) ||
        !sf_http_stream_normalize(right, normalized_right, sizeof(normalized_right))) return 0;
    return sf_http_url_same_origin(normalized_left, normalized_right);
}

static int sf_https_authority(const char *url, char *out, size_t capacity)
{
    const char *start;
    const char *end;
    const char *cursor;
    size_t length;
    int has_port = 0;
    if (!sf_http_url_is_allowed(url) || out == NULL || capacity < 6u) return 0;
    start = url + 8;
    end = start;
    while (*end != '\0' && *end != '/' && *end != '?' && *end != '#') ++end;
    length = (size_t)(end - start);
    if (length + 5u >= capacity) return 0;
    for (cursor = start; cursor < end; ++cursor) {
        if (*cursor == ':') {
            if (*start == '[') {
                const char *close = memchr(start, ']', length);
                if (close != NULL && cursor > close) has_port = 1;
            } else {
                has_port = 1;
            }
        }
    }
    {
        size_t i;
        for (i = 0; i < length; ++i)
            out[i] = (char)tolower((unsigned char)start[i]);
        out[length] = '\0';
    }
    if (!has_port) {
        if (snprintf(out + length, capacity - length, ":443") < 0) return 0;
    }
    return 1;
}

int sf_http_url_same_origin(const char *left, const char *right)
{
    char left_origin[320];
    char right_origin[320];
    if (!sf_https_authority(left, left_origin, sizeof(left_origin)) ||
        !sf_https_authority(right, right_origin, sizeof(right_origin))) return 0;
    return strcmp(left_origin, right_origin) == 0;
}
