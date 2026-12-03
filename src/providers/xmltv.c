#include "streamflix/xmltv.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int64_t xml_days_from_civil(int y, unsigned m, unsigned d)
{
    int era;
    unsigned yoe, doy, doe;
    y -= m <= 2;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = (unsigned)(y - era * 400);
    doy = (153 * (m + (m > 2 ? (unsigned)-3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

int64_t sf_xmltv_datetime_to_epoch(int year, unsigned month, unsigned day,
    unsigned hour, unsigned minute, unsigned second)
{
    if (month < 1 || month > 12 || day < 1 || day > 31 ||
        hour > 23 || minute > 59 || second > 60) return -1;
    return xml_days_from_civil(year, month, day) * 86400 +
        (int64_t)hour * 3600 + (int64_t)minute * 60 + second;
}

static int xml_parse_time(const char *s, int64_t *epoch)
{
    int y, mo, d, h, mi, se, offset_h = 0, offset_m = 0;
    char sign = '+';
    int fields;
    const char *tz;
    if (!s || !epoch || strlen(s) < 14) return -1;
    fields = sscanf(s, "%4d%2d%2d%2d%2d%2d", &y, &mo, &d, &h, &mi, &se);
    if (fields != 6 || mo < 1 || mo > 12 || d < 1 || d > 31 ||
        h > 23 || mi > 59 || se > 60) return -1;
    tz = s + 14;
    while (*tz == ' ' || *tz == '\t') ++tz;
    if (*tz == '+' || *tz == '-') {
        sign = *tz++;
        if (sscanf(tz, "%2d%2d", &offset_h, &offset_m) != 2 ||
            offset_h > 23 || offset_m > 59) return -1;
    } else if (*tz != '\0') {
        return -1;
    }
    *epoch = xml_days_from_civil(y, (unsigned)mo, (unsigned)d) * 86400 +
        h * 3600 + mi * 60 + se -
        (sign == '+' ? 1 : -1) * (offset_h * 3600 + offset_m * 60);
    return 0;
}

static void xml_decode(char *out, size_t cap, const char *src, size_t len)
{
    size_t i = 0, n = 0;
    if (cap == 0) return;
    while (i < len && n + 1 < cap) {
        if (src[i] == '&') {
            const char *entity = src + i;
            size_t remain = len - i;
            char ch = 0;
            size_t used = 0;
            if (remain >= 5 && memcmp(entity, "&amp;", 5) == 0) { ch='&'; used=5; }
            else if (remain >= 4 && memcmp(entity, "&lt;", 4) == 0) { ch='<'; used=4; }
            else if (remain >= 4 && memcmp(entity, "&gt;", 4) == 0) { ch='>'; used=4; }
            else if (remain >= 6 && memcmp(entity, "&quot;", 6) == 0) { ch='"'; used=6; }
            else if (remain >= 6 && memcmp(entity, "&apos;", 6) == 0) { ch='\''; used=6; }
            if (used) { out[n++] = ch; i += used; continue; }
        }
        if (src[i] != '\r') out[n++] = src[i];
        ++i;
    }
    out[n] = '\0';
}

static int xml_attr(const char *tag, size_t len, const char *key,
    char *out, size_t cap)
{
    size_t key_len = strlen(key), i = 0;
    if (cap == 0) return 0;
    out[0] = '\0';
    while (i + key_len + 2 < len) {
        if ((i == 0 || isspace((unsigned char)tag[i - 1])) &&
            memcmp(tag + i, key, key_len) == 0) {
            size_t p = i + key_len, start;
            char quote;
            while (p < len && isspace((unsigned char)tag[p])) ++p;
            if (p >= len || tag[p++] != '=') { ++i; continue; }
            while (p < len && isspace((unsigned char)tag[p])) ++p;
            if (p >= len || (tag[p] != '"' && tag[p] != '\'')) { ++i; continue; }
            quote = tag[p++]; start = p;
            while (p < len && tag[p] != quote) ++p;
            if (p >= len) return 0;
            xml_decode(out, cap, tag + start, p - start);
            return 1;
        }
        ++i;
    }
    return 0;
}

static void xml_element_text(const char *block, size_t len, const char *name,
    char *out, size_t cap)
{
    char open[32], close[32];
    const char *start, *end;
    int a = snprintf(open, sizeof(open), "<%s", name);
    int b = snprintf(close, sizeof(close), "</%s>", name);
    if (a < 0 || b < 0 || (size_t)a >= sizeof(open) || (size_t)b >= sizeof(close)) return;
    start = NULL;
    {
        size_t i;
        for (i = 0; i + (size_t)a < len; ++i) {
            if (memcmp(block + i, open, (size_t)a) == 0 &&
                (block[i + (size_t)a] == '>' || isspace((unsigned char)block[i + (size_t)a]))) {
                start = memchr(block + i, '>', len - i);
                if (start) ++start;
                break;
            }
        }
    }
    if (!start) return;
    end = NULL;
    {
        size_t remain = len - (size_t)(start - block), close_len = (size_t)b, i;
        for (i = 0; i + close_len <= remain; ++i)
            if (memcmp(start + i, close, close_len) == 0) { end = start + i; break; }
    }
    if (end) xml_decode(out, cap, start, (size_t)(end - start));
}

int sf_xmltv_parse(const char *xml, size_t size,
    SfXmltvProgramme *programmes, size_t capacity, size_t *written)
{
    size_t pos = 0, count = 0;
    if (!written) return -1;
    *written = 0;
    if (!xml || !programmes || capacity == 0) return -1;
    while (pos < size) {
        const char *open = NULL, *close;
        size_t i;
        for (i = pos; i + 10 < size; ++i) {
            if (xml[i] == '<' && memcmp(xml + i, "<programme", 10) == 0 &&
                (isspace((unsigned char)xml[i + 10]) || xml[i + 10] == '>')) {
                open = xml + i; break;
            }
        }
        if (!open) break;
        close = NULL;
        for (i = (size_t)(open - xml); i + 12 <= size; ++i) {
            if (memcmp(xml + i, "</programme>", 12) == 0) { close = xml + i; break; }
        }
        if (!close) return -1;
        {
            const char *tag_end = memchr(open, '>', (size_t)(close - open));
            SfXmltvProgramme p;
            char start[40] = {0}, stop[40] = {0};
            if (!tag_end) return -1;
            memset(&p, 0, sizeof(p));
            xml_attr(open + 10, (size_t)(tag_end - (open + 10)), "channel",
                p.channel_id, sizeof(p.channel_id));
            xml_attr(open + 10, (size_t)(tag_end - (open + 10)), "start",
                start, sizeof(start));
            xml_attr(open + 10, (size_t)(tag_end - (open + 10)), "stop",
                stop, sizeof(stop));
            if (p.channel_id[0] && xml_parse_time(start, &p.start_epoch) == 0 &&
                xml_parse_time(stop, &p.stop_epoch) == 0 &&
                p.stop_epoch > p.start_epoch) {
                xml_element_text(tag_end + 1,
                    (size_t)(close - (tag_end + 1)), "title",
                    p.title, sizeof(p.title));
                xml_element_text(tag_end + 1,
                    (size_t)(close - (tag_end + 1)), "desc",
                    p.description, sizeof(p.description));
                if (count >= capacity) { *written = count; return -2; }
                programmes[count++] = p;
            }
        }
        pos = (size_t)(close - xml) + 12;
    }
    *written = count;
    return 0;
}

int sf_xmltv_find_current_next(const SfXmltvProgramme *programmes,
    size_t count, const char *channel_id, int64_t now_epoch,
    SfXmltvProgramme *current, SfXmltvProgramme *next)
{
    size_t i;
    const SfXmltvProgramme *best_current = NULL, *best_next = NULL;
    if (!programmes || !channel_id || !*channel_id) return -1;
    for (i = 0; i < count; ++i) {
        const SfXmltvProgramme *p = &programmes[i];
        if (strcmp(p->channel_id, channel_id) != 0) continue;
        if (p->start_epoch <= now_epoch && now_epoch < p->stop_epoch) {
            if (!best_current || p->start_epoch > best_current->start_epoch) best_current = p;
        } else if (p->start_epoch > now_epoch) {
            if (!best_next || p->start_epoch < best_next->start_epoch) best_next = p;
        }
    }
    if (current) {
        if (best_current) *current = *best_current;
        else memset(current, 0, sizeof(*current));
    }
    if (next) {
        if (best_next) *next = *best_next;
        else memset(next, 0, sizeof(*next));
    }
    return (best_current ? 1 : 0) | (best_next ? 2 : 0);
}
