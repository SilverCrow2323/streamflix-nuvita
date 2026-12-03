#ifndef STREAMFLIX_LUA_UI_H
#define STREAMFLIX_LUA_UI_H

#include <stddef.h>
#include "streamflix/media.h"
#include "streamflix/provider.h"
#include "streamflix/iptv.h"

int sf_lua_ui_init(void);
int sf_lua_ui_ready(void);
void sf_lua_ui_invalidate_posters(void);
void sf_lua_ui_draw(
    unsigned int tab,
    unsigned int selected,
    unsigned int keyboard_index,
    int language_setup,
    unsigned int language_mask,
    unsigned int language_selected,
    const char *status,
    int searching,
    const char *query,
    const char *const *items,
    size_t item_count,
    const char *player_title,
    int player_active,
    const SfMediaItem *media,
    int detail_mode,
    const SfProviderDescriptor *provider,
    const SfIptvChannel *channel,
    const char *subtitle_text
);
void sf_lua_ui_shutdown(void);

#endif
