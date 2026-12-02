#ifndef STREAMFLIX_IPTV_PRESETS_H
#define STREAMFLIX_IPTV_PRESETS_H

#include <stddef.h>

typedef enum {
    SF_IPTV_GROUP_ALL = 0,
    SF_IPTV_GROUP_COUNTRY,
    SF_IPTV_GROUP_CATEGORY,
    SF_IPTV_GROUP_LANGUAGE,
    SF_IPTV_GROUP_REGION
} SfIptvPresetGroup;

typedef struct {
    const char *id;
    const char *name;
    const char *description;
    const char *playlist_url;
    SfIptvPresetGroup group;
} SfIptvPreset;

/* Curated links to public playlist indexes; no channel stream is bundled. */
size_t sf_iptv_presets_count(void);
const SfIptvPreset *sf_iptv_presets_get(size_t index);
const SfIptvPreset *sf_iptv_presets_find(const char *id);

#endif
