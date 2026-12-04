#include <stdio.h>
#include <string.h>

#include <vita2d.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include "streamflix/lua_ui.h"

#define SF_LUA_UI_W 960
#define SF_LUA_UI_H 544
#define SF_LUA_UI_ITEMS 12
#define SF_LUA_UI_TEXT_MAX 128
#define SF_LUA_UI_MEMORY_LIMIT (2u * 1024u * 1024u)

#define SF_UI_BG       RGBA8(8, 11, 18, 255)
#define SF_UI_SURFACE  RGBA8(17, 24, 39, 255)
#define SF_UI_RAISED   RGBA8(26, 36, 54, 255)
#define SF_UI_ACCENT   RGBA8(240, 68, 94, 255)
#define SF_UI_WHITE    RGBA8(245, 247, 250, 255)
#define SF_UI_MUTED    RGBA8(238, 242, 250, 255)
#define SF_UI_LINE     RGBA8(47, 59, 78, 255)
#define SF_UI_WARNING  RGBA8(245, 190, 84, 255)

static lua_State *g_lua;
static vita2d_font *g_font;
static vita2d_pgf *g_fallback;
static vita2d_texture *g_posters[4];
static vita2d_texture *g_logo;
static int g_ready;

static int sf_lua_rect(lua_State *L)
{
    float x = (float)luaL_checknumber(L, 1);
    float y = (float)luaL_checknumber(L, 2);
    float w = (float)luaL_checknumber(L, 3);
    float h = (float)luaL_checknumber(L, 4);
    unsigned int color = (unsigned int)luaL_checkinteger(L, 5);
    if (w > 0.0f && h > 0.0f && w <= SF_LUA_UI_W && h <= SF_LUA_UI_H)
        vita2d_draw_rectangle(x, y, w, h, color);
    return 0;
}

static int sf_lua_text(lua_State *L)
{
    float x = (float)luaL_checknumber(L, 1);
    float y = (float)luaL_checknumber(L, 2);
    unsigned int size = (unsigned int)luaL_checkinteger(L, 3);
    unsigned int color = (unsigned int)luaL_checkinteger(L, 4);
    const char *value = luaL_checkstring(L, 5);
    if (size < 16u) size = 16u;
    size = (size * 120u + 99u) / 100u;
    if (size > 52u) size = 52u;
    /*
     * Outfit's variable face can rasterize too lightly on the Vita OLED.
     * Use a dark offset edge and a 3x2 foreground overprint so small labels
     * remain distinct from cards and background without relying on color alone.
     */
    if (g_font != NULL) {
        unsigned int edge = RGBA8(0, 0, 0, 220);
        vita2d_font_draw_text(g_font, (int)x + 2, (int)y + 2, edge, size, value);
        vita2d_font_draw_text(g_font, (int)x,     (int)y,     color, size, value);
        vita2d_font_draw_text(g_font, (int)x + 1, (int)y,     color, size, value);
        vita2d_font_draw_text(g_font, (int)x + 2, (int)y,     color, size, value);
        vita2d_font_draw_text(g_font, (int)x,     (int)y + 1, color, size, value);
        vita2d_font_draw_text(g_font, (int)x + 1, (int)y + 1, color, size, value);
        vita2d_font_draw_text(g_font, (int)x + 2, (int)y + 1, color, size, value);
    } else if (g_fallback != NULL) {
        float scale = (float)size / 30.0f;
        unsigned int edge = RGBA8(0, 0, 0, 220);
        vita2d_pgf_draw_text(g_fallback, x + 2.0f, y + 2.0f, edge, scale, value);
        vita2d_pgf_draw_text(g_fallback, x,        y,        color, scale, value);
        vita2d_pgf_draw_text(g_fallback, x + 1.0f,  y,        color, scale, value);
        vita2d_pgf_draw_text(g_fallback, x + 2.0f,  y,        color, scale, value);
        vita2d_pgf_draw_text(g_fallback, x,        y + 1.0f, color, scale, value);
        vita2d_pgf_draw_text(g_fallback, x + 1.0f,  y + 1.0f, color, scale, value);
        vita2d_pgf_draw_text(g_fallback, x + 2.0f,  y + 1.0f, color, scale, value);
    }
    return 0;
}

static int sf_lua_logo(lua_State *L)
{
    float x = (float)luaL_checknumber(L, 1);
    float y = (float)luaL_checknumber(L, 2);
    float w = (float)luaL_checknumber(L, 3);
    float h = (float)luaL_checknumber(L, 4);
    if (g_logo == NULL || w <= 0.0f || h <= 0.0f || x < 0.0f || y < 0.0f ||
        x + w > SF_LUA_UI_W || y + h > SF_LUA_UI_H) {
        lua_pushboolean(L, 0);
        return 1;
    }
    /* Keep the source artwork's proportions: the boot splash supplies a
     * bounding box, not a forced aspect ratio. Center the PNG inside it. */
    float image_w = (float)vita2d_texture_get_width(g_logo);
    float image_h = (float)vita2d_texture_get_height(g_logo);
    float scale_x = w / image_w;
    float scale_y = h / image_h;
    float scale = scale_x < scale_y ? scale_x : scale_y;
    float draw_w = image_w * scale;
    float draw_h = image_h * scale;
    float draw_x = x + (w - draw_w) * 0.5f;
    float draw_y = y + (h - draw_h) * 0.5f;
    vita2d_draw_texture_scale(g_logo, draw_x, draw_y, scale, scale);
    lua_pushboolean(L, 1);
    return 1;
}

static int sf_lua_poster(lua_State *L)
{
    int slot = (int)luaL_checkinteger(L, 1);
    float x = (float)luaL_checknumber(L, 2);
    float y = (float)luaL_checknumber(L, 3);
    float w = (float)luaL_checknumber(L, 4);
    float h = (float)luaL_checknumber(L, 5);
    char path[128];
    if (slot < 0 || slot >= 4 || w <= 0.0f || h <= 0.0f ||
        x < 0.0f || y < 0.0f || x + w > SF_LUA_UI_W || y + h > SF_LUA_UI_H) {
        lua_pushboolean(L, 0);
        return 1;
    }
    if (g_posters[slot] == NULL) {
        snprintf(path, sizeof(path),
            "ux0:data/streamflix-nuvita/cache/posters/poster_%d.jpg", slot);
        g_posters[slot] = vita2d_load_JPEG_file(path);
    }
    if (g_posters[slot] == NULL) {
        lua_pushboolean(L, 0);
        return 1;
    }
    vita2d_draw_texture_scale(g_posters[slot], x, y,
        w / (float)vita2d_texture_get_width(g_posters[slot]),
        h / (float)vita2d_texture_get_height(g_posters[slot]));
    lua_pushboolean(L, 1);
    return 1;
}

static void sf_lua_set_function(lua_State *L, const char *name, lua_CFunction fn)
{
    lua_pushcfunction(L, fn);
    lua_setfield(L, -2, name);
}

static void sf_lua_set_color(lua_State *L, const char *name, unsigned int color)
{
    lua_pushinteger(L, (lua_Integer)color);
    lua_setfield(L, -2, name);
}

static void sf_lua_open_safe_libraries(lua_State *L)
{
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);
    lua_pop(L, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
    lua_pop(L, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
    lua_pop(L, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    lua_pop(L, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_pop(L, 1);
    /* io, os, package, debug and native module loading are intentionally absent. */
}

int sf_lua_ui_init(void)
{
    lua_State *L;
    if (g_ready) return 0;

    g_font = vita2d_load_font_file("app0:/assets/fonts/Outfit-Variable.ttf");
    g_logo = vita2d_load_PNG_file("app0:/assets/fonts/streamflix-nu-vita_nulogo.png");
    if (g_font == NULL) g_fallback = vita2d_load_default_pgf();

    L = luaL_newstate();
    if (L == NULL) return -1;
    g_lua = L;
    sf_lua_open_safe_libraries(L);

    lua_newtable(L);
    sf_lua_set_function(L, "rect", sf_lua_rect);
    sf_lua_set_function(L, "text", sf_lua_text);
    sf_lua_set_function(L, "poster", sf_lua_poster);
    sf_lua_set_function(L, "logo", sf_lua_logo);
    lua_newtable(L);
    sf_lua_set_color(L, "background", SF_UI_BG);
    sf_lua_set_color(L, "surface", SF_UI_SURFACE);
    sf_lua_set_color(L, "raised", SF_UI_RAISED);
    sf_lua_set_color(L, "accent", SF_UI_ACCENT);
    sf_lua_set_color(L, "white", SF_UI_WHITE);
    sf_lua_set_color(L, "muted", SF_UI_MUTED);
    sf_lua_set_color(L, "line", SF_UI_LINE);
    sf_lua_set_color(L, "warning", SF_UI_WARNING);
    sf_lua_set_color(L, "flag_red", RGBA8(220, 38, 54, 255));
    sf_lua_set_color(L, "flag_green", RGBA8(0, 146, 70, 255));
    sf_lua_set_color(L, "flag_blue", RGBA8(0, 51, 153, 255));
    sf_lua_set_color(L, "flag_yellow", RGBA8(255, 205, 0, 255));
    sf_lua_set_color(L, "flag_black", RGBA8(20, 20, 20, 255));
    sf_lua_set_color(L, "flag_white", RGBA8(255, 255, 255, 255));
    lua_setfield(L, -2, "colors");
    lua_setglobal(L, "sf");

    if (luaL_loadfile(L, "app0:/ui/main.lua") != LUA_OK ||
        lua_pcall(L, 0, 0, 0) != LUA_OK) {
        lua_close(L);
        g_lua = NULL;
        return -2;
    }
    g_ready = 1;
    return 0;
}

int sf_lua_ui_ready(void)
{
    return g_ready && g_lua != NULL;
}

void sf_lua_ui_invalidate_posters(void)
{
    int i;
    for (i = 0; i < 4; ++i) {
        if (g_posters[i] != NULL) {
            vita2d_free_texture(g_posters[i]);
            g_posters[i] = NULL;
        }
    }
}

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
    const char *subtitle_text)
{
    lua_State *L = g_lua;
    size_t i, count = item_count;
    if (!sf_lua_ui_ready()) return;
    if (count > SF_LUA_UI_ITEMS) count = SF_LUA_UI_ITEMS;

    lua_getglobal(L, "draw");
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    lua_newtable(L);
    lua_pushinteger(L, tab); lua_setfield(L, -2, "tab");
    lua_pushinteger(L, selected); lua_setfield(L, -2, "selected");
    lua_pushinteger(L, keyboard_index); lua_setfield(L, -2, "keyboard_index");
    lua_pushboolean(L, language_setup); lua_setfield(L, -2, "language_setup");
    lua_pushinteger(L, language_mask); lua_setfield(L, -2, "language_mask");
    lua_pushinteger(L, language_selected); lua_setfield(L, -2, "language_selected");
    lua_pushboolean(L, searching); lua_setfield(L, -2, "searching");
    lua_pushboolean(L, player_active); lua_setfield(L, -2, "player_active");
    lua_pushstring(L, status != NULL ? status : "");
    lua_setfield(L, -2, "status");
    lua_pushstring(L, query != NULL ? query : "");
    lua_setfield(L, -2, "query");
    lua_pushstring(L, player_title != NULL ? player_title : "");
    lua_setfield(L, -2, "player_title");
    lua_pushstring(L, subtitle_text != NULL ? subtitle_text : "");
    lua_setfield(L, -2, "subtitle_text");
    lua_newtable(L);
    for (i = 0; i < count; ++i) {
        lua_pushstring(L, items != NULL && items[i] != NULL ? items[i] : "");
        lua_rawseti(L, -2, (lua_Integer)i + 1);
    }
    lua_setfield(L, -2, "items");

    if (media != NULL) {
        lua_newtable(L);
        lua_pushstring(L, media->title); lua_setfield(L, -2, "title");
        lua_pushstring(L, media->overview); lua_setfield(L, -2, "overview");
        lua_pushstring(L, media->poster_url); lua_setfield(L, -2, "poster_url");
        lua_pushinteger(L, media->year); lua_setfield(L, -2, "year");
        lua_pushinteger(L, media->duration_minutes); lua_setfield(L, -2, "duration");
        lua_pushinteger(L, media->rating_tenths); lua_setfield(L, -2, "rating");
        lua_pushinteger(L, media->type); lua_setfield(L, -2, "type");
        lua_setfield(L, -2, "media");
    }
    lua_pushboolean(L, detail_mode); lua_setfield(L, -2, "detail_mode");
    if (provider != NULL) {
        lua_newtable(L);
        lua_pushstring(L, provider->name); lua_setfield(L, -2, "name");
        lua_pushstring(L, provider->language); lua_setfield(L, -2, "language");
        lua_pushinteger(L, provider->status); lua_setfield(L, -2, "status");
        lua_pushinteger(L, provider->kind); lua_setfield(L, -2, "kind");
        lua_pushinteger(L, (lua_Integer)provider->capabilities); lua_setfield(L, -2, "capabilities");
        lua_setfield(L, -2, "provider");
    }
    if (channel != NULL) {
        lua_newtable(L);
        lua_pushstring(L, channel->name); lua_setfield(L, -2, "name");
        lua_pushstring(L, channel->group); lua_setfield(L, -2, "group");
        lua_pushstring(L, channel->tvg_id); lua_setfield(L, -2, "tvg_id");
        lua_pushstring(L, channel->tvg_name); lua_setfield(L, -2, "tvg_name");
        lua_pushstring(L, channel->tvg_language); lua_setfield(L, -2, "language");
        lua_pushstring(L, channel->tvg_country); lua_setfield(L, -2, "country");
        lua_pushstring(L, channel->epg_url); lua_setfield(L, -2, "epg_url");
        lua_pushstring(L, channel->current_programme); lua_setfield(L, -2, "current_programme");
        lua_pushstring(L, channel->next_programme); lua_setfield(L, -2, "next_programme");
        lua_setfield(L, -2, "channel");
    }

    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        const char *error = lua_tostring(L, -1);
        vita2d_draw_rectangle(0, 0, SF_LUA_UI_W, SF_LUA_UI_H, SF_UI_BG);
        vita2d_draw_rectangle(36, 170, 888, 190, SF_UI_SURFACE);
        if (g_font != NULL) {
            vita2d_font_draw_text(g_font, 64, 220, SF_UI_WARNING, 24,
                "STREAMFLIX UI ERROR");
            vita2d_font_draw_text(g_font, 64, 264, SF_UI_WHITE, 17,
                error != NULL ? error : "Unknown Lua error");
            vita2d_font_draw_text(g_font, 64, 318, SF_UI_MUTED, 16,
                "Restart the application to retry the interface.");
        }
        lua_pop(L, 1);
    }
}

void sf_lua_ui_shutdown(void)
{
    if (g_lua != NULL) {
        lua_close(g_lua);
        g_lua = NULL;
    }
    g_ready = 0;
    for (int i = 0; i < 4; ++i) {
        if (g_posters[i] != NULL) {
            vita2d_free_texture(g_posters[i]);
            g_posters[i] = NULL;
        }
    }
    if (g_logo != NULL) {
        vita2d_free_texture(g_logo);
        g_logo = NULL;
    }
    if (g_font != NULL) {
        vita2d_free_font(g_font);
        g_font = NULL;
    }
    if (g_fallback != NULL) {
        vita2d_free_pgf(g_fallback);
        g_fallback = NULL;
    }
}
