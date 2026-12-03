#include "streamflix/local_library.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>

#define SF_LOCAL_SCAN_DEPTH 5
#define SF_LOCAL_APP_DIR "ux0:data/streamflix-nuvita/videos"

static SfLocalVideo g_videos[SF_LOCAL_LIBRARY_MAX];
static size_t g_video_count;

static int sf_is_mp4(const char *name)
{
    size_t length;
    if (name == NULL) return 0;
    length = strlen(name);
    return length >= 4 && strcasecmp(name + length - 4, ".mp4") == 0;
}

static void sf_make_title(const char *filename, char *out, size_t capacity)
{
    const char *base = strrchr(filename, '/');
    size_t i;
    size_t length;
    if (base != NULL) filename = base + 1;
    length = strlen(filename);
    if (length >= 4 && strcasecmp(filename + length - 4, ".mp4") == 0) {
        length -= 4;
    }
    if (length >= capacity) length = capacity - 1;
    for (i = 0; i < length; ++i) {
        char ch = filename[i];
        out[i] = ch == '_' ? ' ' : ch;
    }
    out[length] = '\0';
}

static int sf_video_exists(const char *path)
{
    size_t i;
    for (i = 0; i < g_video_count; ++i) {
        if (strcmp(g_videos[i].path, path) == 0) {
            return 1;
        }
    }
    return 0;
}

static void sf_scan_directory(const char *directory, unsigned int depth)
{
    SceUID handle;
    SceIoDirent entry;

    if (depth > SF_LOCAL_SCAN_DEPTH ||
        g_video_count >= SF_LOCAL_LIBRARY_MAX) {
        return;
    }

    handle = sceIoDopen(directory);
    if (handle < 0) {
        return;
    }

    memset(&entry, 0, sizeof(entry));
    while (sceIoDread(handle, &entry) > 0 &&
           g_video_count < SF_LOCAL_LIBRARY_MAX) {
        char path[SF_LOCAL_PATH_MAX];
        int written;

        if (entry.d_name[0] == '\0' ||
            strcmp(entry.d_name, ".") == 0 ||
            strcmp(entry.d_name, "..") == 0) {
            memset(&entry, 0, sizeof(entry));
            continue;
        }

        written = snprintf(path, sizeof(path), "%s/%s",
            directory, entry.d_name);
        if (written < 0 || (size_t)written >= sizeof(path)) {
            memset(&entry, 0, sizeof(entry));
            continue;
        }

        if (SCE_S_ISDIR(entry.d_stat.st_mode)) {
            if (depth < SF_LOCAL_SCAN_DEPTH) {
                sf_scan_directory(path, depth + 1U);
            }
        } else if (sf_is_mp4(entry.d_name) && !sf_video_exists(path)) {
            SfLocalVideo *video = &g_videos[g_video_count++];
            memset(video, 0, sizeof(*video));
            snprintf(video->path, sizeof(video->path), "%s", path);
            sf_make_title(entry.d_name, video->title, sizeof(video->title));
            video->size_bytes = entry.d_stat.st_size > 0
                ? (uint64_t)entry.d_stat.st_size : 0U;
        }
        memset(&entry, 0, sizeof(entry));
    }

    sceIoDclose(handle);
}

static int sf_compare_videos(const void *left, const void *right)
{
    const SfLocalVideo *a = (const SfLocalVideo *)left;
    const SfLocalVideo *b = (const SfLocalVideo *)right;
    return strcasecmp(a->title, b->title);
}

size_t sf_local_library_scan(void)
{
    memset(g_videos, 0, sizeof(g_videos));
    g_video_count = 0;

    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    sceIoMkdir(SF_LOCAL_APP_DIR, 0777);
    sf_scan_directory("ux0:video", 0);
    sf_scan_directory(SF_LOCAL_APP_DIR, 0);

    qsort(g_videos, g_video_count, sizeof(g_videos[0]), sf_compare_videos);
    return g_video_count;
}

size_t sf_local_library_count(void)
{
    return g_video_count;
}

const SfLocalVideo *sf_local_library_get(size_t index)
{
    return index < g_video_count ? &g_videos[index] : NULL;
}
