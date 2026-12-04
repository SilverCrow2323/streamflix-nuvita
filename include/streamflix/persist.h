#ifndef STREAMFLIX_PERSIST_H
#define STREAMFLIX_PERSIST_H

#include <stddef.h>

/*
 * Crash-tolerant single-file persistence (ISO C only, so it builds on the host
 * and on VitaSDK). A file "path" is replaced through "path.tmp" and "path.bak":
 *
 *   1. write the complete new content to path.tmp
 *   2. remove path.bak, rename path -> path.bak
 *   3. rename path.tmp -> path, remove path.bak
 *
 * At every step at least one complete copy exists, and sf_persist_read() can
 * find it again after a power loss.
 */

typedef enum {
    SF_PERSIST_FROM_NONE = 0,
    SF_PERSIST_FROM_MAIN,
    SF_PERSIST_FROM_TEMP,
    SF_PERSIST_FROM_BACKUP
} SfPersistSource;

/* Returns non-zero when the bytes form a complete, usable document. */
typedef int (*SfPersistValidate)(const char *data, size_t size, void *context);

/* Returns 0 on success, -1 on invalid arguments or I/O failure. */
int sf_persist_write(const char *path, const void *data, size_t size);

/*
 * Loads the newest valid copy, trying path, then path.tmp, then path.bak.
 * A copy larger than capacity - 1 bytes counts as invalid. The buffer is
 * NUL-terminated on success.
 *
 * Returns 1 when a valid copy was loaded (*source tells which one),
 *         0 when no copy exists at all,
 *        -1 on invalid arguments or when copies exist but none is valid.
 */
int sf_persist_read(const char *path, char *buffer, size_t capacity,
                    size_t *size, SfPersistValidate validate, void *context,
                    SfPersistSource *source);

#endif
