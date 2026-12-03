#ifndef STREAMFLIX_LUA_UI_H
#define STREAMFLIX_LUA_UI_H

#include <stddef.h>

int sf_lua_ui_init(void);
int sf_lua_ui_ready(void);
void sf_lua_ui_invalidate_posters(void);
void sf_lua_ui_draw(
    unsigned int tab,
    unsigned int selected,
    const char *status,
    int searching,
    const char *query,
    const char *const *items,
    size_t item_count,
    const char *player_title,
    int player_active
);
void sf_lua_ui_shutdown(void);

#endif
