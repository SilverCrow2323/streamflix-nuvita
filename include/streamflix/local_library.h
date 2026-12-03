#ifndef STREAMFLIX_LOCAL_LIBRARY_H
#define STREAMFLIX_LOCAL_LIBRARY_H

#include <stddef.h>
#include <stdint.h>

#define SF_LOCAL_LIBRARY_MAX 64
#define SF_LOCAL_PATH_MAX 512
#define SF_LOCAL_TITLE_MAX 128

typedef struct {
    char path[SF_LOCAL_PATH_MAX];
    char title[SF_LOCAL_TITLE_MAX];
    uint64_t size_bytes;
} SfLocalVideo;

size_t sf_local_library_scan(void);
size_t sf_local_library_count(void);
const SfLocalVideo *sf_local_library_get(size_t index);

#endif
