#include "streamflix/player_subtitles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/io/fcntl.h>

#define SF_SUBTITLE_MAX_CUES 160
#define SF_SUBTITLE_FILE_MAX (128 * 1024)
#define SF_SUBTITLE_LINE_MAX 512

typedef struct {
    uint64_t start_ms;
    uint64_t end_ms;
    char text[SF_SUBTITLE_TEXT_MAX];
} SfSubtitleCue;

static SfSubtitleCue g_cues[SF_SUBTITLE_MAX_CUES];
static size_t g_cue_count;

static int sf_subtitle_time(const char *text, uint64_t *milliseconds)
{
    unsigned int h = 0, m = 0, s = 0, ms = 0;
    char separator = ',';
    int fields;
    if (text == NULL || milliseconds == NULL) return -1;
    fields = sscanf(text, "%u:%u:%u%1[, .]%u", &h, &m, &s, &separator, &ms);
    if (fields < 4) return -1;
    if (separator == '.' && ms > 999U) return -1;
    if (m > 59U || s > 59U) return -1;
    *milliseconds = (((uint64_t)h * 60U + m) * 60U + s) * 1000U + ms;
    return 0;
}

static void sf_trim_line(char *line)
{
    size_t n = strlen(line);
    while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == '\n' ||
                     line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = '\0';
    while (*line == ' ' || *line == '\t') memmove(line, line + 1, strlen(line));
}

static int sf_parse_timestamp_line(const char *line, uint64_t *start, uint64_t *end)
{
    char left[40], right[40];
    const char *arrow = strstr(line, "-->");
    size_t left_len;
    if (arrow == NULL) return -1;
    left_len = (size_t)(arrow - line);
    if (left_len == 0 || left_len >= sizeof(left)) return -1;
    memcpy(left, line, left_len);
    left[left_len] = '\0';
    snprintf(right, sizeof(right), "%s", arrow + 3);
    sf_trim_line(left);
    sf_trim_line(right);
    /* Ignore WebVTT cue settings after the end timestamp. */
    {
        char *space = strchr(right, ' ');
        if (space != NULL) *space = '\0';
    }
    return sf_subtitle_time(left, start) == 0 &&
           sf_subtitle_time(right, end) == 0 && *end >= *start ? 0 : -1;
}

static int sf_load_file(const char *path)
{
    char *buffer;
    SceUID fd;
    int bytes;
    char *cursor;
    int vtt = strstr(path, ".vtt") != NULL;
    buffer = (char *)malloc(SF_SUBTITLE_FILE_MAX + 1);
    if (buffer == NULL) return -1;
    fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) {
        free(buffer);
        return -1;
    }
    bytes = sceIoRead(fd, buffer, SF_SUBTITLE_FILE_MAX);
    sceIoClose(fd);
    if (bytes <= 0) {
        free(buffer);
        return -1;
    }
    buffer[bytes] = '\0';
    cursor = buffer;
    while (*cursor != '\0' && g_cue_count < SF_SUBTITLE_MAX_CUES) {
        char *line = cursor;
        char *newline = strchr(cursor, '\n');
        uint64_t start, end;
        size_t used;
        if (newline != NULL) {
            *newline = '\0';
            cursor = newline + 1;
        } else {
            cursor += strlen(cursor);
        }
        sf_trim_line(line);
        if (line[0] == '\0' || strncmp(line, "WEBVTT", 6) == 0 ||
            strncmp(line, "NOTE", 4) == 0) continue;
        if (sf_parse_timestamp_line(line, &start, &end) < 0) {
            /* SRT cue number or optional WebVTT cue identifier. */
            if (vtt) continue;
            continue;
        }
        {
            SfSubtitleCue *cue = &g_cues[g_cue_count];
            size_t out = 0;
            cue->start_ms = start;
            cue->end_ms = end;
            cue->text[0] = '\0';
            while (*cursor != '\0') {
                char *text_line = cursor;
                char *next = strchr(cursor, '\n');
                if (next != NULL) {
                    *next = '\0';
                    cursor = next + 1;
                } else {
                    cursor += strlen(cursor);
                }
                sf_trim_line(text_line);
                if (text_line[0] == '\0') break;
                used = strlen(text_line);
                if (out != 0 && out + 1 < sizeof(cue->text))
                    cue->text[out++] = '\n';
                if (used > sizeof(cue->text) - out - 1)
                    used = sizeof(cue->text) - out - 1;
                memcpy(cue->text + out, text_line, used);
                out += used;
                cue->text[out] = '\0';
            }
            if (out != 0) ++g_cue_count;
        }
    }
    free(buffer);
    return (int)g_cue_count;
}

int sf_player_subtitles_load(const char *media_path)
{
    char path[512];
    int written;
    sf_player_subtitles_unload();
    if (media_path == NULL || media_path[0] == '\0') return 0;
    written = snprintf(path, sizeof(path), "%s", media_path);
    if (written < 0 || (size_t)written >= sizeof(path)) return 0;
    {
        char *dot = strrchr(path, '.');
        if (dot != NULL) *dot = '\0';
    }
    if (snprintf(path + strlen(path), sizeof(path) - strlen(path), ".srt") > 0 &&
        sf_load_file(path) > 0) return (int)g_cue_count;
    {
        char *dot = strrchr(path, '.');
        if (dot != NULL) *dot = '\0';
        if (snprintf(path + strlen(path), sizeof(path) - strlen(path), ".vtt") > 0)
            return sf_load_file(path);
    }
    return 0;
}

void sf_player_subtitles_unload(void)
{
    memset(g_cues, 0, sizeof(g_cues));
    g_cue_count = 0;
}

int sf_player_subtitles_current(uint64_t position_ms, char *out, size_t capacity)
{
    size_t i;
    if (out == NULL || capacity == 0) return 0;
    out[0] = '\0';
    for (i = 0; i < g_cue_count; ++i) {
        if (position_ms >= g_cues[i].start_ms && position_ms <= g_cues[i].end_ms) {
            snprintf(out, capacity, "%s", g_cues[i].text);
            return 1;
        }
    }
    return 0;
}

int sf_player_subtitles_available(void)
{
    return g_cue_count != 0;
}
