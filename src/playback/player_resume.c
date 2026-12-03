#include "streamflix/player_resume.h"

#include <stdio.h>
#include <string.h>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define SF_RESUME_DIR "ux0:data/streamflix-nuvita/resume"
#define SF_RESUME_PATH_MAX 192

static unsigned int sf_resume_hash(const char *text)
{
    unsigned int hash = 2166136261u;
    while (*text != '\0') {
        hash ^= (unsigned char)*text++;
        hash *= 16777619u;
    }
    return hash;
}

static int sf_resume_filename(const char *media_path, char *out, size_t capacity)
{
    int written;
    if (media_path == NULL || media_path[0] == '\0' || out == NULL || capacity == 0)
        return -1;
    written = snprintf(out, capacity, SF_RESUME_DIR "/%08X.pos",
                       sf_resume_hash(media_path));
    return written < 0 || (size_t)written >= capacity ? -1 : 0;
}

static void sf_resume_ensure_dir(void)
{
    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    sceIoMkdir(SF_RESUME_DIR, 0777);
}

int sf_player_resume_load(const char *media_path, uint64_t *position_ms)
{
    char filename[SF_RESUME_PATH_MAX];
    char data[64];
    SceUID fd;
    int count;
    unsigned long long position = 0;
    if (position_ms == NULL || sf_resume_filename(media_path, filename, sizeof(filename)) < 0)
        return -1;
    *position_ms = 0;
    fd = sceIoOpen(filename, SCE_O_RDONLY, 0);
    if (fd < 0) return 0;
    count = sceIoRead(fd, data, sizeof(data) - 1);
    sceIoClose(fd);
    if (count <= 0) return 0;
    data[count] = '\0';
    if (sscanf(data, "%llu", &position) != 1) return 0;
    *position_ms = (uint64_t)position;
    return 1;
}

int sf_player_resume_save(const char *media_path, uint64_t position_ms,
                          uint64_t duration_ms)
{
    char filename[SF_RESUME_PATH_MAX];
    char data[96];
    int length;
    SceUID fd;
    if (sf_resume_filename(media_path, filename, sizeof(filename)) < 0) return -1;
    sf_resume_ensure_dir();
    /* Do not keep a resume point for the final 90 seconds or for tiny clips. */
    if (duration_ms > 0 && (position_ms >= duration_ms ||
        duration_ms - position_ms <= 90000U))
        return sf_player_resume_clear(media_path);
    length = snprintf(data, sizeof(data), "%llu\n%llu\n",
        (unsigned long long)position_ms, (unsigned long long)duration_ms);
    if (length <= 0 || (size_t)length >= sizeof(data)) return -1;
    fd = sceIoOpen(filename, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd < 0) return -1;
    if (sceIoWrite(fd, data, length) != length) {
        sceIoClose(fd);
        return -1;
    }
    sceIoClose(fd);
    return 0;
}

int sf_player_resume_clear(const char *media_path)
{
    char filename[SF_RESUME_PATH_MAX];
    if (sf_resume_filename(media_path, filename, sizeof(filename)) < 0) return -1;
    if (sceIoRemove(filename) < 0) return 0;
    return 0;
}
