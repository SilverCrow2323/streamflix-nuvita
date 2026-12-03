#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "streamflix/streamingcommunity.h"
#include <jansson.h>

static int sc_attr_value(const char *html, size_t size, const char *key,
                         const char **value, size_t *value_size)
{
    size_t i = 0, key_len = strlen(key);
    while (i + key_len + 2 < size) {
        size_t start, end;
        char quote;
        if ((i == 0 || isspace((unsigned char)html[i - 1])) &&
            memcmp(html + i, key, key_len) == 0) {
            start = i + key_len;
            while (start < size && isspace((unsigned char)html[start])) ++start;
            if (start >= size || html[start++] != '=') { ++i; continue; }
            while (start < size && isspace((unsigned char)html[start])) ++start;
            if (start >= size || (html[start] != '"' && html[start] != '\'')) { ++i; continue; }
            quote = html[start++];
            end = start;
            while (end < size && html[end] != quote) ++end;
            if (end == size) return 0;
            *value = html + start;
            *value_size = end - start;
            return 1;
        }
        ++i;
    }
    return 0;
}

static int sc_entity_decode(const char *src, size_t src_len, char *dst, size_t cap)
{
    size_t i = 0, out = 0;
    if (!src || !dst || cap == 0) return 0;
    while (i < src_len) {
        const char *replacement = NULL;
        size_t consumed = 1, n = 1;
        char numeric[16];
        if (src[i] == '&') {
            if (i + 6 <= src_len && memcmp(src + i, "&quot;", 6) == 0) { replacement = "\""; consumed = 6; }
            else if (i + 6 <= src_len && memcmp(src + i, "&apos;", 6) == 0) { replacement = "'"; consumed = 6; }
            else if (i + 5 <= src_len && memcmp(src + i, "&#39;", 5) == 0) { replacement = "'"; consumed = 5; }
            else if (i + 5 <= src_len && memcmp(src + i, "&amp;", 5) == 0) { replacement = "&"; consumed = 5; }
            else if (i + 4 <= src_len && memcmp(src + i, "&lt;", 4) == 0) { replacement = "<"; consumed = 4; }
            else if (i + 4 <= src_len && memcmp(src + i, "&gt;", 4) == 0) { replacement = ">"; consumed = 4; }
            else if (i + 6 <= src_len && memcmp(src + i, "&#x27;", 6) == 0) { replacement = "'"; consumed = 6; }
            else if (i + 6 <= src_len && memcmp(src + i, "&#039;", 6) == 0) { replacement = "'"; consumed = 6; }
            else if (i + 6 <= src_len && memcmp(src + i, "&#34;", 5) == 0) { replacement = "\""; consumed = 5; }
        }
        if (replacement) n = strlen(replacement);
        else if (src[i] == '&') {
            size_t j = i + 1;
            while (j < src_len && j - i < sizeof(numeric) - 1 && src[j] != ';') ++j;
            if (j < src_len && src[j] == ';' && j > i + 1 && src[i + 1] == '#') {
                unsigned long cp = 0;
                char *tail = NULL;
                size_t digits = j - i - 2;
                if (digits > 0 && digits < sizeof(numeric)) {
                    memcpy(numeric, src + i + 2, digits); numeric[digits] = 0;
                    cp = strtoul(numeric, &tail, (numeric[0] == 'x' || numeric[0] == 'X') ? 16 : 10);
                    if (tail && *tail == 0 && cp > 0 && cp <= 0x7f) {
                        dst[out++] = (char)cp; i = j + 1; continue;
                    }
                }
            }
        }
        if (out + n >= cap) return 0;
        if (replacement) memcpy(dst + out, replacement, n);
        else dst[out] = src[i];
        out += n; i += consumed;
    }
    dst[out] = 0;
    return 1;
}

SfProviderResult sf_sc_parse_inertia_page(const char *html, size_t html_size,
    char *json, size_t json_capacity, size_t *json_size,
    char *version, size_t version_capacity)
{
    const char *app, *attr, *tag_end;
    size_t app_len = 0, attr_len = 0, tag_size;
    json_error_t error;
    json_t *root, *v;
    if (json_size) *json_size = 0;
    if (version && version_capacity) version[0] = 0;
    if (!html || !html_size || !json || json_capacity < 2 || !json_size ||
        !version || version_capacity < 2) return SF_PROVIDER_ERR_PARSE;
    app = NULL;
    while (app_len + 8 <= html_size) {
        if (memcmp(html + app_len, "id=\"app\"", 8) == 0 ||
            memcmp(html + app_len, "id='app'", 8) == 0) { app = html + app_len; break; }
        ++app_len;
    }
    if (!app) return SF_PROVIDER_ERR_PARSE;
    tag_end = memchr(app, '>', html_size - (size_t)(app - html));
    if (!tag_end) return SF_PROVIDER_ERR_PARSE;
    tag_size = (size_t)(tag_end - app);
    if (!sc_attr_value(app, tag_size, "data-page", &attr, &attr_len))
        return SF_PROVIDER_ERR_PARSE;
    if (!sc_entity_decode(attr, attr_len, json, json_capacity)) return SF_PROVIDER_ERR_CAPACITY;
    *json_size = strlen(json);
    root = json_loadb(json, *json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) { if (root) json_decref(root); *json_size = 0; return SF_PROVIDER_ERR_PARSE; }
    v = json_object_get(root, "version");
    if (json_is_string(v)) {
        const char *s = json_string_value(v);
        if (strlen(s) >= version_capacity) { json_decref(root); return SF_PROVIDER_ERR_CAPACITY; }
        snprintf(version, version_capacity, "%s", s);
    }
    json_decref(root);
    return SF_PROVIDER_OK;
}
