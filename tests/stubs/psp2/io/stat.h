#ifndef SF_TEST_STUB_PSP2_IO_STAT_H
#define SF_TEST_STUB_PSP2_IO_STAT_H

/* Host-test stand-in for the one PS Vita call favorites.c still needs. */
#include <sys/stat.h>

static inline int sceIoMkdir(const char *path, int mode)
{
    return mkdir(path, (mode_t)mode);
}

#endif
