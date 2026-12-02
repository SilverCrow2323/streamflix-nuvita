#include <stddef.h>
#include <string.h>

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
