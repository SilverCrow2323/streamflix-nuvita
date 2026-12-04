#include <stdio.h>
#include <string.h>

#include "streamflix/persist.h"

#define SF_PERSIST_PATH_MAX 256
#define SF_PERSIST_SUFFIX_MAX 8

static int sf_persist_name(const char *path, const char *suffix,
                           char *out, size_t capacity)
{
    size_t length = strlen(path);
    size_t suffix_length = strlen(suffix);
    if (length + suffix_length + 1 > capacity) return -1;
    memcpy(out, path, length);
    memcpy(out + length, suffix, suffix_length + 1);
    return 0;
}

int sf_persist_write(const char *path, const void *data, size_t size)
{
    char temp[SF_PERSIST_PATH_MAX + SF_PERSIST_SUFFIX_MAX];
    char backup[SF_PERSIST_PATH_MAX + SF_PERSIST_SUFFIX_MAX];
    FILE *file;
    size_t written;
    int closed;

    if (path == NULL || path[0] == '\0' || (data == NULL && size != 0)) return -1;
    if (strlen(path) > SF_PERSIST_PATH_MAX) return -1;
    if (sf_persist_name(path, ".tmp", temp, sizeof(temp)) < 0 ||
        sf_persist_name(path, ".bak", backup, sizeof(backup)) < 0) return -1;

    file = fopen(temp, "wb");
    if (file == NULL) return -1;
    written = size == 0 ? 0 : fwrite(data, 1, size, file);
    closed = fclose(file);
    if (written != size || closed != 0) {
        remove(temp);
        return -1;
    }

    /*
     * The rename may fail simply because there is no previous file yet, and a
     * platform rename need not overwrite, so the old file is moved aside first.
     */
    remove(backup);
    rename(path, backup);
    if (rename(temp, path) != 0) {
        rename(backup, path);
        remove(temp);
        return -1;
    }
    remove(backup);
    return 0;
}

/* 1 = valid copy loaded, 0 = file missing, -1 = present but unusable. */
static int sf_persist_try(const char *name, char *buffer, size_t capacity,
                          size_t *size, SfPersistValidate validate, void *context)
{
    FILE *file = fopen(name, "rb");
    size_t length;
    if (file == NULL) return 0;
    length = fread(buffer, 1, capacity - 1, file);
    if (ferror(file) || length >= capacity - 1) {
        /* A full buffer means the file may be larger than we can hold. */
        int extra = fgetc(file);
        if (ferror(file) || extra != EOF) {
            fclose(file);
            return -1;
        }
    }
    fclose(file);
    buffer[length] = '\0';
    if (validate != NULL && !validate(buffer, length, context)) return -1;
    *size = length;
    return 1;
}

int sf_persist_read(const char *path, char *buffer, size_t capacity,
                    size_t *size, SfPersistValidate validate, void *context,
                    SfPersistSource *source)
{
    static const struct { const char *suffix; SfPersistSource from; } order[] = {
        { "", SF_PERSIST_FROM_MAIN },
        { ".tmp", SF_PERSIST_FROM_TEMP },
        { ".bak", SF_PERSIST_FROM_BACKUP }
    };
    char name[SF_PERSIST_PATH_MAX + SF_PERSIST_SUFFIX_MAX];
    size_t i;
    int found_unusable = 0;

    if (size != NULL) *size = 0;
    if (source != NULL) *source = SF_PERSIST_FROM_NONE;
    if (path == NULL || path[0] == '\0' || buffer == NULL || capacity < 2 ||
        size == NULL || strlen(path) > SF_PERSIST_PATH_MAX) return -1;
    buffer[0] = '\0';

    for (i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
        int state;
        if (sf_persist_name(path, order[i].suffix, name, sizeof(name)) < 0) return -1;
        state = sf_persist_try(name, buffer, capacity, size, validate, context);
        if (state == 1) {
            if (source != NULL) *source = order[i].from;
            return 1;
        }
        if (state < 0) found_unusable = 1;
    }
    buffer[0] = '\0';
    *size = 0;
    return found_unusable ? -1 : 0;
}
