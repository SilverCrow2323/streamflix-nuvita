#ifndef STREAMFLIX_DAILYMOTION_H
#define STREAMFLIX_DAILYMOTION_H

#include "streamflix/extractor_registry.h"

/* Resolve a public Dailymotion video URL to a supported direct HTTPS HLS stream. */
SfProviderResult sf_dailymotion_extract(const char *link, SfStream *stream);

#endif
