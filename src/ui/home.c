#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#include <psp2/ctrl.h>
#include <psp2/rtc.h>
#include <psp2/kernel/threadmgr.h>
#include <vita2d.h>

#include "streamflix/app.h"
#include "streamflix/catalog.h"
#include "streamflix/favorites.h"
#include "streamflix/provider_registry.h"
#include "streamflix/streamingcommunity.h"
#include "streamflix/iptv_presets.h"
#include "streamflix/iptv.h"
#ifdef SF_ENABLE_FFMPEG_HLS
#include "streamflix/ffmpeg_player.h"
#endif
#include "streamflix/extractor_registry.h"
#include "streamflix/tmdb.h"
#include "streamflix/i18n.h"
#include "streamflix/local_library.h"
#include "streamflix/vita_player.h"
#include "streamflix/lua_ui.h"

#define SF_SCREEN_W 960
#define SF_SCREEN_H 544
#define SF_COLOR_BG       RGBA8(9, 12, 20, 255)
#define SF_COLOR_PANEL    RGBA8(19, 26, 39, 255)
#define SF_COLOR_PANEL_2  RGBA8(27, 37, 54, 255)
#define SF_COLOR_ACCENT   RGBA8(235, 67, 87, 255)
#define SF_COLOR_TEXT     RGBA8(239, 243, 249, 255)
#define SF_COLOR_MUTED    RGBA8(169, 182, 199, 255)
#define SF_COLOR_WARNING  RGBA8(242, 183, 72, 255)

static vita2d_font *g_font;
static vita2d_pgf *g_fallback_font;
static unsigned int g_selected_tab;
static int g_search_active;
static unsigned int g_selected_card;
static unsigned int g_catalog_page;

static const char *g_tab_text[] = {
    "HOME", "MOVIES", "SERIES", "FAVORITES",
    "LIBRARY", "PROVIDERS", "IPTV"
};

#define SF_TAB_COUNT (sizeof(g_tab_text) / sizeof(g_tab_text[0]))
#define SF_FAVORITES_TAB 3
#define SF_LOCAL_TAB 4
#define SF_PROVIDER_TAB 5
#define SF_IPTV_TAB 6
#define SF_SEARCH_QUERY_MAX 64
#define SF_SEARCH_RESULT_MAX 64

typedef enum {
    SF_TASK_NONE = 0,
    SF_TASK_SEARCH_MOVIES,
    SF_TASK_SEARCH_TV,
    SF_TASK_DISCOVER_MOVIES,
    SF_TASK_DISCOVER_TV,
    SF_TASK_DISCOVER_MOVIE_GENRE,
    SF_TASK_DISCOVER_TV_GENRE,
    SF_TASK_GENRES_MOVIE,
    SF_TASK_GENRES_TV,
    SF_TASK_DETAILS_MOVIE,
    SF_TASK_DETAILS_TV,
    SF_TASK_TV_SEASONS,
    SF_TASK_TV_EPISODES,
    SF_TASK_IPTV_PRESET,
    SF_TASK_PROVIDER_M3U,
    SF_TASK_SC_SEARCH,
    SF_TASK_SC_DETAILS,
    SF_TASK_SC_SEASONS,
    SF_TASK_SC_EPISODES,
    SF_TASK_SC_PLAY
} SfTmdbTask;

static const char g_search_keys[4][10] = {
    { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J' },
    { 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T' },
    { 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3' },
    { '4', '5', '6', '7', '8', '9', '-', '_', ' ', '.' }
};

static char g_search_query[SF_SEARCH_QUERY_MAX];
static SfMediaItem g_search_results[SF_SEARCH_RESULT_MAX];
static SfMediaItem g_detail_item;
static SfSeason g_seasons[SF_TV_SEASONS_MAX];
static SfEpisode g_episodes[SF_TV_EPISODES_MAX];
static size_t g_season_count;
static size_t g_episode_count;
static unsigned int g_selected_season;
static unsigned int g_selected_episode;
static int g_tv_nav_mode;
static size_t g_search_count;
static SfGenre g_genres[SF_GENRES_MAX];
static size_t g_genre_count;
static unsigned int g_selected_genre;
static int g_genres_tv;
static int g_active_genre_id;
static unsigned int g_keyboard_index;
static int g_search_tv;
static int g_detail_mode;
static SfTmdbTask g_search_task;
static SfProviderResult g_search_result = SF_PROVIDER_ERR_NOT_IMPLEMENTED;
static SceUID g_search_thread = -1;
static volatile int g_search_complete;
static int g_search_running;
static vita2d_texture *g_poster_textures[3];
static vita2d_texture *g_detail_texture;
static size_t g_local_selected;
static int g_player_active;
static int g_player_volume = 8;
static char g_player_title[SF_LOCAL_TITLE_MAX];
static char g_network_player_title[SF_MEDIA_TITLE_MAX];
static char g_local_message[112];
#ifdef SF_ENABLE_FFMPEG_HLS
static void sf_start_ffmpeg_channel(const SfIptvChannel *channel);
#endif
static unsigned int g_provider_nav_mode;
static unsigned int g_provider_language;
static unsigned int g_provider_selected;
static char g_sc_domain[128] = "streamingunity.fun";
static char g_sc_episode_id[SF_MEDIA_ID_MAX];
static SfStream g_sc_stream;
#define SF_IPTV_CHANNEL_VIEW_MAX SF_IPTV_CHANNELS_MAX
static SfIptvChannel g_iptv_channels[SF_IPTV_CHANNEL_VIEW_MAX];
static SfXmltvProgramme g_iptv_epg_programmes[SF_XMLTV_MAX_PROGRAMMES];
static size_t g_iptv_channel_count;
#define SF_IPTV_PAGE_SIZE SF_IPTV_CHANNEL_VIEW_MAX
static size_t g_iptv_page_offset;       /* first channel of the visible page */
static size_t g_iptv_request_offset;    /* page the worker is loading */
static int g_iptv_has_more;             /* visible page is followed by more */
static int g_iptv_request_has_more;     /* worker output, committed on success */
static unsigned int g_iptv_nav_mode;
static unsigned int g_iptv_sort_mode;
static int g_iptv_group_mode;
static unsigned int g_iptv_selected_preset;
static char g_iptv_preset_id[48];
static const char *g_provider_languages[] = { "it", "en", "es", "fr", "de", "pl" };
#define SF_PROVIDER_LANGUAGE_COUNT (sizeof(g_provider_languages) / sizeof(g_provider_languages[0]))
#define SF_CONTENT_LANGUAGE_PATH "ux0:data/streamflix-nuvita/content_languages.cfg"
#define SF_CONTENT_LANGUAGE_ALL ((1u << SF_PROVIDER_LANGUAGE_COUNT) - 1u)
static unsigned int g_content_language_mask = 1u;
static unsigned int g_language_selected;
static int g_language_setup_active;

static int sf_content_language_enabled(const char *language)
{
    size_t i;
    if (language == NULL) return 0;
    for (i = 0; i < SF_PROVIDER_LANGUAGE_COUNT; ++i)
        if (strcmp(language, g_provider_languages[i]) == 0)
            return (g_content_language_mask & (1u << i)) != 0;
    return 0;
}

static size_t sf_content_language_visible_count(void)
{
    size_t i, count = 0;
    for (i = 0; i < SF_PROVIDER_LANGUAGE_COUNT; ++i)
        if (g_content_language_mask & (1u << i)) ++count;
    return count;
}

static unsigned int sf_content_language_visible_index(unsigned int visible)
{
    size_t i;
    for (i = 0; i < SF_PROVIDER_LANGUAGE_COUNT; ++i) {
        if (!(g_content_language_mask & (1u << i))) continue;
        if (visible-- == 0) return (unsigned int)i;
    }
    return 0;
}

static void sf_content_language_load(void)
{
    char buffer[24];
    SceUID file = sceIoOpen(SF_CONTENT_LANGUAGE_PATH, SCE_O_RDONLY, 0);
    int bytes;
    if (file < 0) {
        g_content_language_mask = 1u;
        g_language_setup_active = 1;
        return;
    }
    bytes = sceIoRead(file, buffer, sizeof(buffer) - 1);
    sceIoClose(file);
    if (bytes <= 0) {
        g_content_language_mask = 1u;
        g_language_setup_active = 1;
        return;
    }
    buffer[bytes] = 0;
    g_content_language_mask = (unsigned int)strtoul(buffer, NULL, 10) & SF_CONTENT_LANGUAGE_ALL;
    if (g_content_language_mask == 0) {
        g_content_language_mask = 1u;
        g_language_setup_active = 1;
    } else {
        g_language_setup_active = 0;
    }
}

static void sf_content_language_save(void)
{
    char buffer[24];
    SceUID file;
    int length;
    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    length = snprintf(buffer, sizeof(buffer), "%u\n", g_content_language_mask);
    file = sceIoOpen(SF_CONTENT_LANGUAGE_PATH,
        SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (file >= 0) {
        sceIoWrite(file, buffer, (unsigned int)length);
        sceIoClose(file);
        g_language_setup_active = 0;
    }
}

static const char *sf_iptv_preset_language(const char *id)
{
    if (!id) return NULL;
    if (!strcmp(id, "inthemix-italy") || !strcmp(id, "italy") ||
        !strcmp(id, "iptv-org") || !strcmp(id, "pluto-tv-it") ||
        !strcmp(id, "italian-language")) return "it";
    if (!strcmp(id, "iptv-spain") || !strcmp(id, "pluto-tv-es") ||
        !strcmp(id, "pluto-tv-ar")) return "es";
    if (!strcmp(id, "iptv-org-english") || !strcmp(id, "english-language") ||
        !strcmp(id, "iptv-org-news") || !strcmp(id, "iptv-org-sports") ||
        !strcmp(id, "iptv-org-documentary") || !strcmp(id, "iptv-org-movies") ||
        !strcmp(id, "iptv-org-kids") || !strcmp(id, "iptv-org-music") ||
        !strcmp(id, "pluto-tv-us")) return "en";
    if (!strcmp(id, "pluto-tv-fr")) return "fr";
    if (!strcmp(id, "pluto-tv-de")) return "de";
    return NULL;
}

static const SfIptvPreset *sf_iptv_visible_preset_get(size_t visible)
{
    size_t i;
    for (i = 0; i < sf_iptv_presets_count(); ++i) {
        const SfIptvPreset *preset = sf_iptv_presets_get(i);
        const char *language = preset ? sf_iptv_preset_language(preset->id) : NULL;
        if (language && sf_content_language_enabled(language)) {
            if (visible-- == 0) return preset;
        }
    }
    return NULL;
}

static size_t sf_iptv_visible_preset_count(void)
{
    size_t i, count = 0;
    for (i = 0; i < sf_iptv_presets_count(); ++i) {
        const SfIptvPreset *preset = sf_iptv_presets_get(i);
        const char *language = preset ? sf_iptv_preset_language(preset->id) : NULL;
        if (language && sf_content_language_enabled(language)) ++count;
    }
    return count;
}

static int sf_iptv_channel_compare(const void *left, const void *right)
{
    const SfIptvChannel *a = (const SfIptvChannel *)left;
    const SfIptvChannel *b = (const SfIptvChannel *)right;
    if (g_iptv_sort_mode == 1) return strcasecmp(a->name, b->name);
    if (g_iptv_sort_mode == 2) {
        int group = strcasecmp(a->group, b->group);
        return group != 0 ? group : strcasecmp(a->name, b->name);
    }
    if (a->source_index < b->source_index) return -1;
    if (a->source_index > b->source_index) return 1;
    return 0;
}

static void sf_iptv_sort_channels(void)
{
    if (g_iptv_channel_count > 1)
        qsort(g_iptv_channels, g_iptv_channel_count,
            sizeof(g_iptv_channels[0]), sf_iptv_channel_compare);
}

static char g_search_message[112] = "Enter a title, then press TRIANGLE to search.";

static void sf_catalog_load_discover(int is_tv);
static void sf_free_list_posters(void);
static void sf_free_detail_poster(void);
static void sf_load_list_posters(void);
static void sf_load_detail_poster(void);
static void sf_catalog_load_details(void);

static size_t sf_current_list_count(void)
{
    if (g_search_active) return g_search_count;
    if (g_selected_tab == SF_LOCAL_TAB) {
        return sf_local_library_count();
    }
    if (g_selected_tab == SF_PROVIDER_TAB) {
        if (g_provider_nav_mode == 0) return sf_content_language_visible_count();
        if (g_provider_nav_mode == 3) return g_iptv_channel_count;
        if (g_provider_nav_mode == 4) return g_search_count;
        if (g_provider_nav_mode == 1) {
            size_t i, count = 0;
            for (i = 0; i < sf_provider_registry_count(); ++i) {
                const SfProviderDescriptor *p = sf_provider_registry_get(i);
                if (p != NULL && strcmp(p->language, g_provider_languages[g_provider_language]) == 0) ++count;
            }
            return count;
        }
        return 1;
    }
    if (g_selected_tab == SF_IPTV_TAB) {
        return g_iptv_nav_mode == 0 ? sf_iptv_visible_preset_count() : g_iptv_channel_count;
    }
    if (g_selected_tab == 1 || g_selected_tab == 2 ||
        g_selected_tab == SF_FAVORITES_TAB) {
        return g_search_count;
    }
    return sf_catalog_count();
}

void sf_home_init(void)
{
    g_local_selected = 0;
    sf_local_library_scan();
    g_player_active = 0;
    g_player_volume = 8;
    g_player_title[0] = '\0';
    g_local_message[0] = '\0';
    g_font = vita2d_load_font_file("app0:/assets/fonts/Outfit-Variable.ttf");
    g_fallback_font = g_font == NULL ? vita2d_load_default_pgf() : NULL;
    g_selected_tab = 0;
    g_search_active = 0;
    g_selected_card = 0;
    g_provider_nav_mode = 0;
    g_provider_language = 0;
    g_provider_selected = 0;
    g_iptv_nav_mode = 0;
    g_iptv_sort_mode = 0;
    g_iptv_group_mode = 0;
    g_iptv_selected_preset = 0;
    g_iptv_preset_id[0] = 0;
    g_iptv_channel_count = 0;
    g_iptv_page_offset = 0;
    g_iptv_request_offset = 0;
    g_iptv_has_more = 0;
    g_iptv_request_has_more = 0;
    memset(g_iptv_channels, 0, sizeof(g_iptv_channels));
    g_catalog_page = 1;
    g_genre_count = 0;
    g_selected_genre = 0;
    g_genres_tv = 0;
    g_active_genre_id = 0;
    memset(g_genres, 0, sizeof(g_genres));
    g_search_query[0] = '\0';
    memset(g_search_results, 0, sizeof(g_search_results));
    memset(&g_detail_item, 0, sizeof(g_detail_item));
    memset(g_seasons, 0, sizeof(g_seasons));
    memset(g_episodes, 0, sizeof(g_episodes));
    g_season_count = 0;
    g_episode_count = 0;
    g_selected_season = 0;
    g_selected_episode = 0;
    g_tv_nav_mode = 0;
    g_search_count = 0;
    g_keyboard_index = 0;
    g_search_thread = -1;
    g_search_complete = 0;
    g_search_running = 0;
    g_search_tv = 0;
    g_detail_mode = 0;
    g_search_task = SF_TASK_NONE;
    snprintf(g_search_message, sizeof(g_search_message),
        "%s", sf_i18n_get(SF_TXT_SEARCH_PROMPT));
    sf_content_language_load();
    sf_lua_ui_init();
}

static void sf_free_list_posters(void)
{
    size_t i;
    for (i = 0; i < 3; ++i) {
        if (g_poster_textures[i] != NULL) {
            vita2d_free_texture(g_poster_textures[i]);
            g_poster_textures[i] = NULL;
        }
    }
}

static void sf_free_detail_poster(void)
{
    if (g_detail_texture != NULL) {
        vita2d_free_texture(g_detail_texture);
        g_detail_texture = NULL;
    }
}

static void sf_load_list_posters(void)
{
    char path[128];
    size_t i;

    sf_free_list_posters();
    for (i = 0; i < 3; ++i) {
        snprintf(path, sizeof(path),
            "ux0:data/streamflix-nuvita/cache/posters/poster_%u.jpg",
            (unsigned int)i);
        g_poster_textures[i] = vita2d_load_JPEG_file(path);
    }
}

static void sf_load_detail_poster(void)
{
    char path[128];

    sf_free_detail_poster();
    snprintf(path, sizeof(path),
        "ux0:data/streamflix-nuvita/cache/posters/poster_3.jpg");
    g_detail_texture = vita2d_load_JPEG_file(path);
}

static void sf_search_clear_results(void)
{
    memset(g_search_results, 0, sizeof(g_search_results));
    sf_vita_player_stop();
    g_player_active = 0;
    sf_free_list_posters();
    sf_free_detail_poster();
    g_search_count = 0;
    g_search_result = SF_PROVIDER_ERR_NOT_IMPLEMENTED;
    g_detail_mode = 0;
    g_tv_nav_mode = 0;
    g_season_count = 0;
    g_episode_count = 0;
}

static void sf_search_add_character(char value)
{
    size_t length = strlen(g_search_query);

    if (length + 1 >= sizeof(g_search_query)) {
        return;
    }

    g_search_query[length] = value;
    g_search_query[length + 1] = '\0';
    sf_search_clear_results();
    snprintf(g_search_message, sizeof(g_search_message),
        sf_i18n_get(SF_TXT_SEARCH_READY));
}

static void sf_search_backspace(void)
{
    size_t length = strlen(g_search_query);

    if (length > 0) {
        g_search_query[length - 1] = '\0';
        sf_search_clear_results();
        snprintf(g_search_message, sizeof(g_search_message),
            "%s", sf_i18n_get(SF_TXT_SEARCH_READY));
    }
}

static const char *sf_search_error_text(SfProviderResult result)
{
    switch (result) {
    case SF_PROVIDER_ERR_UNAUTHORIZED:
        return sf_i18n_get(SF_TXT_TOKEN_ERROR);
    case SF_PROVIDER_ERR_NETWORK:
        return sf_i18n_get(SF_TXT_NETWORK_ERROR);
    case SF_PROVIDER_ERR_PARSE:
        return sf_i18n_get(SF_TXT_PARSE_ERROR);
    case SF_PROVIDER_ERR_CAPACITY:
        return sf_i18n_get(SF_TXT_CAPACITY_ERROR);
    case SF_PROVIDER_OK:
        return sf_i18n_get(SF_TXT_REQUEST_COMPLETE);
    default:
        return sf_i18n_get(SF_TXT_REQUEST_UNAVAILABLE);
    }
}

static void sf_iptv_attach_epg(void)
{
    size_t i, j;
    SceDateTime now;
    int64_t now_epoch;

    if (sceRtcGetCurrentClock(&now, 0) < 0) return;
    now_epoch = sf_xmltv_datetime_to_epoch(now.year, now.month, now.day,
        now.hour, now.minute, now.second);
    if (now_epoch < 0) return;

    /*
     * M3U playlists may declare more than one XMLTV source. Process each
     * distinct URL once and attach its programmes only to channels that
     * reference that same source; never mix unrelated guide namespaces.
     */
    for (i = 0; i < g_iptv_channel_count; ++i) {
        const char *epg_url = g_iptv_channels[i].epg_url;
        size_t count = 0;
        int already_processed = 0;

        g_iptv_channels[i].current_programme[0] = '\0';
        g_iptv_channels[i].next_programme[0] = '\0';
        if (epg_url[0] == '\0') continue;

        for (j = 0; j < i; ++j) {
            if (strcmp(g_iptv_channels[j].epg_url, epg_url) == 0) {
                already_processed = 1;
                break;
            }
        }
        if (already_processed) continue;

        if (sf_iptv_load_epg(epg_url, g_iptv_epg_programmes,
                SF_XMLTV_MAX_PROGRAMMES, &count) != SF_PROVIDER_OK || count == 0)
            continue;

        for (j = i; j < g_iptv_channel_count; ++j) {
            SfXmltvProgramme current, next;
            const char *id;
            int found;
            if (strcmp(g_iptv_channels[j].epg_url, epg_url) != 0) continue;
            id = g_iptv_channels[j].tvg_id[0] != '\0'
                ? g_iptv_channels[j].tvg_id : g_iptv_channels[j].tvg_name;
            if (id[0] == '\0') continue;
            found = sf_xmltv_find_current_next(g_iptv_epg_programmes,
                count, id, now_epoch, &current, &next);
            if (found & 1)
                snprintf(g_iptv_channels[j].current_programme,
                    sizeof(g_iptv_channels[j].current_programme), "%s",
                    current.title);
            if (found & 2)
                snprintf(g_iptv_channels[j].next_programme,
                    sizeof(g_iptv_channels[j].next_programme), "%s",
                    next.title);
        }
    }
}

static int sf_search_worker(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    switch (g_search_task) {
    case SF_TASK_SEARCH_MOVIES:
        g_search_result = sf_tmdb_search_movies(
            g_search_query, 1, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_SEARCH_TV:
        g_search_result = sf_tmdb_search_tv(
            g_search_query, 1, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_DISCOVER_MOVIES:
        g_search_result = sf_tmdb_discover_movies(
            g_catalog_page, g_search_results, SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_DISCOVER_TV:
        g_search_result = sf_tmdb_discover_tv(
            g_catalog_page, g_search_results, SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_DISCOVER_MOVIE_GENRE:
        g_search_result = sf_tmdb_discover_movies_by_genre(
            g_active_genre_id, g_catalog_page, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_DISCOVER_TV_GENRE:
        g_search_result = sf_tmdb_discover_tv_by_genre(
            g_active_genre_id, g_catalog_page, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
        break;
    case SF_TASK_GENRES_MOVIE:
        g_search_result = sf_tmdb_get_movie_genres(
            g_genres, SF_GENRES_MAX, &g_genre_count
        );
        break;
    case SF_TASK_GENRES_TV:
        g_search_result = sf_tmdb_get_tv_genres(
            g_genres, SF_GENRES_MAX, &g_genre_count
        );
        break;
    case SF_TASK_DETAILS_MOVIE:
        g_search_result = sf_tmdb_get_movie_details(
            g_search_results[g_selected_card].id, &g_detail_item
        );
        break;
    case SF_TASK_DETAILS_TV:
        g_search_result = sf_tmdb_get_tv_details(
            g_search_results[g_selected_card].id, &g_detail_item
        );
        break;
    case SF_TASK_TV_SEASONS:
        g_search_result = sf_tmdb_get_tv_seasons(
            g_detail_item.id, g_seasons, SF_TV_SEASONS_MAX, &g_season_count
        );
        break;
    case SF_TASK_TV_EPISODES:
        g_search_result = sf_tmdb_get_season_episodes(
            g_detail_item.id,
            g_seasons[g_selected_season].season_number,
            g_episodes, SF_TV_EPISODES_MAX, &g_episode_count
        );
        break;
    case SF_TASK_IPTV_PRESET:
        g_search_result = sf_iptv_load_preset(
            g_iptv_preset_id, g_iptv_channels,
            SF_IPTV_CHANNEL_VIEW_MAX, &g_iptv_channel_count
        );
        if (g_search_result == SF_PROVIDER_OK)
            sf_iptv_attach_epg();
        break;
    case SF_TASK_SC_SEARCH:
        g_search_result = sf_sc_search(g_sc_domain,
            g_provider_languages[g_provider_language], g_search_query, 1,
            g_search_results, SF_SEARCH_RESULT_MAX, &g_search_count);
        break;
    case SF_TASK_SC_DETAILS:
        if (g_selected_card < g_search_count)
            g_search_result = sf_sc_get_details(g_sc_domain,
                g_provider_languages[g_provider_language],
                g_search_results[g_selected_card].id, &g_detail_item);
        else g_search_result = SF_PROVIDER_ERR_PARSE;
        break;
    case SF_TASK_SC_SEASONS:
        g_search_result = sf_sc_get_seasons(g_sc_domain,
            g_provider_languages[g_provider_language], g_detail_item.id,
            g_seasons, SF_TV_SEASONS_MAX, &g_season_count);
        break;
    case SF_TASK_SC_EPISODES:
        if (g_selected_season < g_season_count)
            g_search_result = sf_sc_get_episodes(g_sc_domain,
                g_provider_languages[g_provider_language], g_detail_item.id,
                (unsigned int)g_seasons[g_selected_season].season_number,
                g_episodes, SF_TV_EPISODES_MAX, &g_episode_count);
        else g_search_result = SF_PROVIDER_ERR_PARSE;
        break;
    case SF_TASK_SC_PLAY:
        g_search_result = sf_sc_get_stream(g_sc_domain,
            g_provider_languages[g_provider_language], g_detail_item.id,
            g_sc_episode_id[0] ? g_sc_episode_id : NULL, &g_sc_stream);
        break;
    case SF_TASK_PROVIDER_M3U:
        g_search_result = sf_iptv_load_preset_page(
            g_iptv_preset_id, g_iptv_request_offset, g_iptv_channels,
            SF_IPTV_CHANNEL_VIEW_MAX, &g_iptv_channel_count,
            &g_iptv_request_has_more
        );
        if (g_search_result == SF_PROVIDER_OK)
            sf_iptv_attach_epg();
        break;
    case SF_TASK_NONE:
    default:
        g_search_result = SF_PROVIDER_ERR_NOT_IMPLEMENTED;
        break;
    }

    if (g_search_result == SF_PROVIDER_OK) {
        if (g_search_task == SF_TASK_DETAILS_MOVIE ||
            g_search_task == SF_TASK_DETAILS_TV) {
            sf_tmdb_clear_poster_slot(3);
            sf_tmdb_download_poster(&g_detail_item, 3);
        } else if (g_search_task == SF_TASK_SC_SEARCH ||
                   g_search_task == SF_TASK_SEARCH_MOVIES ||
                   g_search_task == SF_TASK_SEARCH_TV ||
                   g_search_task == SF_TASK_DISCOVER_MOVIES ||
                   g_search_task == SF_TASK_DISCOVER_TV ||
                   g_search_task == SF_TASK_DISCOVER_MOVIE_GENRE ||
                   g_search_task == SF_TASK_DISCOVER_TV_GENRE) {
            unsigned int slot;
            for (slot = 0; slot < 3; ++slot) {
                if (slot < g_search_count) {
                    sf_tmdb_download_poster(&g_search_results[slot], slot);
                } else {
                    sf_tmdb_clear_poster_slot(slot);
                }
            }
        }
    } else if (g_search_task == SF_TASK_DETAILS_MOVIE ||
               g_search_task == SF_TASK_DETAILS_TV) {
        sf_tmdb_clear_poster_slot(3);
    } else if (g_search_task == SF_TASK_SC_SEARCH ||
               g_search_task == SF_TASK_SEARCH_MOVIES ||
               g_search_task == SF_TASK_SEARCH_TV ||
               g_search_task == SF_TASK_DISCOVER_MOVIES ||
               g_search_task == SF_TASK_DISCOVER_TV ||
               g_search_task == SF_TASK_DISCOVER_MOVIE_GENRE ||
               g_search_task == SF_TASK_DISCOVER_TV_GENRE) {
        sf_tmdb_clear_poster_slot(0);
        sf_tmdb_clear_poster_slot(1);
        sf_tmdb_clear_poster_slot(2);
    }

    g_search_complete = 1;
    return sceKernelExitDeleteThread(0);
}

static void sf_iptv_commit_page(void)
{
    g_iptv_page_offset = g_iptv_request_offset;
    g_iptv_has_more = g_iptv_request_has_more;
}

static void sf_iptv_page_message(void)
{
    unsigned int first = (unsigned int)g_iptv_page_offset + 1u;
    unsigned int last = (unsigned int)(g_iptv_page_offset + g_iptv_channel_count);
    if (g_iptv_channel_count == 0) first = last = (unsigned int)g_iptv_page_offset;
    snprintf(g_search_message, sizeof(g_search_message),
        sf_i18n_translate("Channels %u-%u loaded (page %u). LEFT/RIGHT: change page."),
        first, last, (unsigned int)(g_iptv_page_offset / SF_IPTV_PAGE_SIZE) + 1u);
}

static void sf_search_poll(void)
{
    SfTmdbTask completed_task;

    if (!g_search_running || !g_search_complete) {
        return;
    }

    /* Texture objects are released on the render thread, never the network worker. */
    sf_lua_ui_invalidate_posters();
    completed_task = g_search_task;
    g_search_running = 0;
    g_search_thread = -1;
    g_search_task = SF_TASK_NONE;

    if (completed_task == SF_TASK_DETAILS_MOVIE ||
        completed_task == SF_TASK_DETAILS_TV ||
        completed_task == SF_TASK_SC_DETAILS) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_detail_mode = 1;
            sf_load_detail_poster();
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_get(SF_TXT_TITLE_DETAILS_LOADED));
        } else {
            g_detail_mode = 0;
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    if (completed_task == SF_TASK_TV_SEASONS ||
        completed_task == SF_TASK_SC_SEASONS) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_tv_nav_mode = 1;
            g_selected_season = 0;
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_translate("%u seasons loaded."), (unsigned int)g_season_count);
        } else {
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    if (completed_task == SF_TASK_TV_EPISODES ||
        completed_task == SF_TASK_SC_EPISODES) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_tv_nav_mode = 2;
            g_selected_episode = 0;
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_translate("%u episodes loaded."), (unsigned int)g_episode_count);
        } else {
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    if (completed_task == SF_TASK_SC_PLAY) {
        if (g_search_result == SF_PROVIDER_OK) {
#ifdef SF_ENABLE_FFMPEG_HLS
            int open_result = sf_ffmpeg_player_open_media(&g_detail_item, &g_sc_stream);
            if (open_result == 0) {
                if (g_sc_episode_id[0] && g_selected_episode < g_episode_count)
                    snprintf(g_network_player_title, sizeof(g_network_player_title),
                        "%s - %s", g_detail_item.title, g_episodes[g_selected_episode].name);
                else snprintf(g_network_player_title, sizeof(g_network_player_title), "%s", g_detail_item.title);
                snprintf(g_search_message, sizeof(g_search_message), "Opening StreamingCommunity stream...");
            } else snprintf(g_search_message, sizeof(g_search_message), "Player rejected stream (%d).", open_result);
#else
            snprintf(g_search_message, sizeof(g_search_message), "HLS player is not enabled in this build.");
#endif
        } else snprintf(g_search_message, sizeof(g_search_message), "%s", sf_search_error_text(g_search_result));
        return;
    }

    if (completed_task == SF_TASK_PROVIDER_M3U) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_provider_nav_mode = 3;
            g_selected_card = 0;
            sf_iptv_commit_page();
            if (g_iptv_page_offset == 0 && !g_iptv_has_more) {
                snprintf(g_search_message, sizeof(g_search_message),
                    sf_i18n_translate("%u channels loaded from provider playlist."),
                    (unsigned int)g_iptv_channel_count);
            } else {
                sf_iptv_page_message();
            }
        } else {
            g_iptv_channel_count = 0;
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    if (completed_task == SF_TASK_IPTV_PRESET) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_iptv_nav_mode = 1;
            g_selected_card = 0;
            sf_iptv_commit_page();
            sf_iptv_sort_channels();
            if (g_iptv_page_offset != 0 || g_iptv_has_more) {
                sf_iptv_page_message();
            } else {
                snprintf(g_search_message, sizeof(g_search_message),
                    sf_i18n_translate("%u channels loaded from GitHub playlist."),
                    (unsigned int)g_iptv_channel_count);
            }
        } else {
            g_iptv_channel_count = 0;
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    if (completed_task == SF_TASK_GENRES_MOVIE ||
        completed_task == SF_TASK_GENRES_TV) {
        if (g_search_result == SF_PROVIDER_OK) {
            g_selected_genre = 0;
            g_active_genre_id = 0;
            g_genres_tv = completed_task == SF_TASK_GENRES_TV;
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_translate("%u genres loaded. Press SQUARE to cycle filters."),
                (unsigned int)g_genre_count);
        } else {
            g_genre_count = 0;
            snprintf(g_search_message, sizeof(g_search_message), "%s",
                sf_search_error_text(g_search_result));
        }
        return;
    }

    sf_load_list_posters();
    if (g_search_result == SF_PROVIDER_OK && g_search_count == 0) {
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("No results found."));
    } else if (g_search_result == SF_PROVIDER_OK &&
               (completed_task == SF_TASK_DISCOVER_MOVIES ||
                completed_task == SF_TASK_DISCOVER_TV ||
                completed_task == SF_TASK_DISCOVER_MOVIE_GENRE ||
                completed_task == SF_TASK_DISCOVER_TV_GENRE)) {
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("%u results loaded - page %u."),
            (unsigned int)g_search_count, g_catalog_page);
    } else if (g_search_result == SF_PROVIDER_OK) {
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("%u results loaded."), (unsigned int)g_search_count);
    } else {
        snprintf(g_search_message, sizeof(g_search_message), "%s",
            sf_search_error_text(g_search_result));
    }

    if (g_search_count > 0 && g_selected_card >= g_search_count) {
        g_selected_card = (unsigned int)(g_search_count - 1);
    }
}

static void sf_start_tmdb_task(SfTmdbTask task, const char *message)
{
    int result;

    if (g_search_running) {
        return;
    }

    g_search_task = task;
    g_search_result = SF_PROVIDER_ERR_NETWORK;
    g_search_complete = 0;
    g_search_running = 1;
    snprintf(g_search_message, sizeof(g_search_message), "%s", message);

    g_search_thread = sceKernelCreateThread(
        "sf_tmdb_request",
        sf_search_worker,
        0x10000100,
        0x10000,
        0,
        0,
        NULL
    );
    if (g_search_thread < 0) {
        g_search_running = 0;
        g_search_task = SF_TASK_NONE;
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("Could not create TMDb worker thread."));
        return;
    }

    result = sceKernelStartThread(g_search_thread, 0, NULL);
    if (result < 0) {
        sceKernelDeleteThread(g_search_thread);
        g_search_thread = -1;
        g_search_running = 0;
        g_search_task = SF_TASK_NONE;
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("Could not start TMDb worker thread."));
    }
}

static void sf_search_execute(void)
{
    if (g_search_query[0] == '\0') {
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("Enter a title before searching."));
        return;
    }

    g_search_active = 0;
    sf_search_clear_results();
    if (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 4) {
        sf_start_tmdb_task(SF_TASK_SC_SEARCH, "Searching StreamingCommunity...");
        return;
    }
    sf_start_tmdb_task(
        g_search_tv ? SF_TASK_SEARCH_TV : SF_TASK_SEARCH_MOVIES,
        sf_i18n_translate("Searching TMDb... please wait.")
    );
}

static void sf_catalog_load_discover(int is_tv)
{
    sf_search_clear_results();
    g_selected_card = 0;
    g_catalog_page = 1;
    g_selected_genre = 0;
    g_active_genre_id = 0;
    sf_start_tmdb_task(
        is_tv ? SF_TASK_DISCOVER_TV : SF_TASK_DISCOVER_MOVIES,
        is_tv ? sf_i18n_translate("Loading TV catalogue...") : sf_i18n_translate("Loading movie catalogue...")
    );
}

static void sf_catalog_load_details(void)
{
    if (g_selected_card >= g_search_count) {
        return;
    }
    sf_free_detail_poster();
    g_tv_nav_mode = 0;

    if (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 4) {
        sf_start_tmdb_task(SF_TASK_SC_DETAILS, "Loading StreamingCommunity details...");
    } else {
        sf_start_tmdb_task(
            g_search_results[g_selected_card].type == SF_MEDIA_TV_SHOW
                ? SF_TASK_DETAILS_TV : SF_TASK_DETAILS_MOVIE,
            sf_i18n_translate("Loading title details...")
        );
    }
}

static void sf_tv_load_seasons(void)
{
    if (g_detail_item.type != SF_MEDIA_TV_SHOW) {
        return;
    }
    memset(g_seasons, 0, sizeof(g_seasons));
    g_season_count = 0;
    g_tv_nav_mode = 0;
    sf_start_tmdb_task(
        g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 4
            ? SF_TASK_SC_SEASONS : SF_TASK_TV_SEASONS,
        sf_i18n_translate("Loading TV seasons..."));
}

static void sf_sc_start_play(const char *episode_id)
{
    g_sc_episode_id[0] = 0;
    if (episode_id != NULL)
        snprintf(g_sc_episode_id, sizeof(g_sc_episode_id), "%s", episode_id);
    sf_start_tmdb_task(SF_TASK_SC_PLAY, "Resolving StreamingCommunity video source...");
}

static void sf_tv_load_episodes(void)
{
    if (g_selected_season >= g_season_count) {
        return;
    }
    memset(g_episodes, 0, sizeof(g_episodes));
    g_episode_count = 0;
    sf_start_tmdb_task(
        g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 4
            ? SF_TASK_SC_EPISODES : SF_TASK_TV_EPISODES,
        sf_i18n_translate("Loading season episodes..."));
}

static void sf_on_tab_changed(void)
{
    g_selected_card = 0;
    g_detail_mode = 0;
    g_search_active = 0;
    if (g_selected_tab == SF_IPTV_TAB) {
        g_iptv_nav_mode = 0;
        g_iptv_channel_count = 0;
        g_iptv_preset_id[0] = 0;
    } else if (g_selected_tab == SF_PROVIDER_TAB) {
        g_provider_nav_mode = 0;
        g_provider_language = 0;
        g_provider_selected = 0;
    }

    if (g_selected_tab == 1) {
        sf_catalog_load_discover(0);
    } else if (g_selected_tab == 2) {
        sf_catalog_load_discover(1);
    } else if (g_selected_tab == SF_LOCAL_TAB) {
        g_local_selected = 0;
        sf_local_library_scan();
    } else if (g_selected_tab == SF_FAVORITES_TAB) {
        size_t i;
        size_t count = sf_favorites_count();
        sf_search_clear_results();
        if (count > SF_SEARCH_RESULT_MAX) {
            count = SF_SEARCH_RESULT_MAX;
        }
        for (i = 0; i < count; ++i) {
            const SfMediaItem *item = sf_favorites_get(i);
            if (item != NULL) {
                g_search_results[i] = *item;
                ++g_search_count;
            }
        }
        g_search_result = SF_PROVIDER_OK;
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_get(SF_TXT_FAVORITES_LOADED), (unsigned int)g_search_count);
    }
}

static void sf_change_language(void)
{
    sf_i18n_toggle();
    sf_i18n_save();

    if (g_detail_mode &&
        (g_selected_tab == 1 || g_selected_tab == 2 || g_selected_tab == SF_FAVORITES_TAB)) {
        sf_catalog_load_details();
    } else if (g_selected_tab == 1 || g_selected_tab == 2 ||
               g_selected_tab == SF_FAVORITES_TAB) {
        sf_on_tab_changed();
    }
}

static void sf_iptv_change_page(int forward, SfTmdbTask task)
{
    size_t offset;
    if (forward) {
        if (!g_iptv_has_more) return;
        offset = g_iptv_page_offset + SF_IPTV_PAGE_SIZE;
    } else {
        if (g_iptv_page_offset == 0) return;
        offset = g_iptv_page_offset >= SF_IPTV_PAGE_SIZE
            ? g_iptv_page_offset - SF_IPTV_PAGE_SIZE : 0;
    }
    g_iptv_request_offset = offset;
    g_iptv_channel_count = 0;
    memset(g_iptv_channels, 0, sizeof(g_iptv_channels));
    sf_start_tmdb_task(task, sf_i18n_translate("Loading channel page..."));
}

void sf_home_update(const SceCtrlData *pad)
{
    static unsigned int previous_buttons;
    unsigned int pressed;

    if (pad == NULL) {
        return;
    }

    pressed = pad->buttons & ~previous_buttons;
    previous_buttons = pad->buttons;

    if (g_language_setup_active) {
        if ((pressed & SCE_CTRL_UP) && g_language_selected > 0) --g_language_selected;
        if ((pressed & SCE_CTRL_DOWN) && g_language_selected + 1 < SF_PROVIDER_LANGUAGE_COUNT) ++g_language_selected;
        if (pressed & SCE_CTRL_CROSS)
            g_content_language_mask ^= (1u << g_language_selected);
        if (pressed & (SCE_CTRL_TRIANGLE | SCE_CTRL_START)) {
            if (g_content_language_mask == 0) {
                snprintf(g_search_message, sizeof(g_search_message), "Select at least one content language.");
            } else {
                sf_content_language_save();
                snprintf(g_search_message, sizeof(g_search_message), "Content languages saved.");
                g_provider_language = sf_content_language_visible_index(0);
            }
        }
        return;
    }

#ifdef SF_ENABLE_FFMPEG_HLS
    sf_ffmpeg_player_update();
    if (sf_ffmpeg_player_is_active()) {
        SfFfmpegPlayerStatus network_status;
        sf_ffmpeg_player_get_status(&network_status);
        if (pressed & SCE_CTRL_CIRCLE) {
            sf_ffmpeg_player_stop();
        } else if (pressed & SCE_CTRL_CROSS) {
            sf_ffmpeg_player_set_paused(
                network_status.state != SF_FFMPEG_PLAYER_PAUSED);
        } else if (pressed & SCE_CTRL_LEFT) {
            uint64_t target = network_status.position_ms > 10000U
                ? network_status.position_ms - 10000U : 0U;
            sf_ffmpeg_player_seek(target);
        } else if (pressed & SCE_CTRL_RIGHT) {
            sf_ffmpeg_player_seek(network_status.position_ms + 10000U);
        } else if (pressed & SCE_CTRL_UP) {
            if (g_player_volume < 10) ++g_player_volume;
            sf_ffmpeg_player_set_volume(g_player_volume);
        } else if (pressed & SCE_CTRL_DOWN) {
            if (g_player_volume > 0) --g_player_volume;
            sf_ffmpeg_player_set_volume(g_player_volume);
        } else if ((pressed & SCE_CTRL_SQUARE) &&
            network_status.audio_track_count > 1) {
            unsigned int next_audio = (network_status.selected_audio_track + 1U) %
                network_status.audio_track_count;
            sf_ffmpeg_player_select_audio(next_audio);
        }
        return;
    }
#endif

    if (g_player_active) {
        SfVitaPlayerStatus player_status;
        sf_vita_player_update();
        sf_vita_player_get_status(&player_status);
        if (pressed & SCE_CTRL_SELECT) {
            sf_change_language();
        } else if (pressed & SCE_CTRL_CIRCLE) {
            sf_vita_player_stop();
            g_player_active = 0;
        } else if (pressed & SCE_CTRL_CROSS) {
            sf_vita_player_set_paused(
                player_status.state != SF_VITA_PLAYER_PAUSED
            );
        } else if (pressed & SCE_CTRL_LEFT) {
            uint64_t target = player_status.position_ms > 10000U
                ? player_status.position_ms - 10000U : 0U;
            sf_vita_player_seek(target);
        } else if (pressed & SCE_CTRL_RIGHT) {
            sf_vita_player_seek(player_status.position_ms + 10000U);
        } else if (pressed & SCE_CTRL_UP) {
            if (g_player_volume < 10) ++g_player_volume;
            sf_vita_player_set_volume(g_player_volume);
        } else if (pressed & SCE_CTRL_DOWN) {
            if (g_player_volume > 0) --g_player_volume;
            sf_vita_player_set_volume(g_player_volume);
        }
        return;
    }

    sf_search_poll();
    if (g_search_running) {
        return;
    }

    if (!g_search_active && (pressed & SCE_CTRL_LTRIGGER)) {
        g_search_active = 0;
        if (g_selected_tab > 0) {
            --g_selected_tab;
            sf_on_tab_changed();
        }
        return;
    }
    if (!g_search_active && (pressed & SCE_CTRL_RTRIGGER)) {
        g_search_active = 0;
        if (g_selected_tab + 1 < SF_TAB_COUNT) {
            ++g_selected_tab;
            sf_on_tab_changed();
        }
        return;
    }
    if (pressed & SCE_CTRL_START) {
        g_search_active = !g_search_active;
        if (g_search_active) {
            g_keyboard_index = 0;
            sf_search_clear_results();
            snprintf(g_search_message, sizeof(g_search_message),
                "%s", sf_i18n_get(SF_TXT_SEARCH_PROMPT));
        }
        return;
    }

    if (pressed & SCE_CTRL_SELECT) {
        sf_change_language();
        return;
    }

    if (g_search_active) {
        if (pressed & SCE_CTRL_START) {
            g_search_active = 0;
            return;
        }
        if (pressed & SCE_CTRL_RTRIGGER) {
            g_search_tv = !g_search_tv;
            sf_search_clear_results();
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_get(SF_TXT_SEARCH_MODE_CHANGED));
            return;
        }
        if ((pressed & SCE_CTRL_LEFT) && g_keyboard_index % 10 > 0) {
            g_keyboard_index--;
        }
        if ((pressed & SCE_CTRL_RIGHT) && g_keyboard_index % 10 < 9) {
            g_keyboard_index++;
        }
        if ((pressed & SCE_CTRL_UP) && g_keyboard_index >= 10) {
            g_keyboard_index -= 10;
        }
        if ((pressed & SCE_CTRL_DOWN) && g_keyboard_index < 30) {
            g_keyboard_index += 10;
        }
        if (pressed & SCE_CTRL_CROSS) {
            sf_search_add_character(
                g_search_keys[g_keyboard_index / 10][g_keyboard_index % 10]
            );
        }
        if (pressed & SCE_CTRL_CIRCLE) {
            sf_search_backspace();
        }
        if (pressed & SCE_CTRL_SQUARE) {
            g_search_query[0] = '\0';
            sf_search_clear_results();
            snprintf(g_search_message, sizeof(g_search_message),
                sf_i18n_get(SF_TXT_SEARCH_CLEARED));
        }
        if (pressed & SCE_CTRL_TRIANGLE) {
            sf_search_execute();
        }
        return;
    }

    if (g_selected_tab == SF_IPTV_TAB) {
        if (g_iptv_nav_mode == 1) {
            if (pressed & SCE_CTRL_CIRCLE) {
                g_iptv_nav_mode = 0;
                g_selected_card = g_iptv_selected_preset;
                return;
            }
            if (pressed & SCE_CTRL_SQUARE) {
                g_iptv_sort_mode = (g_iptv_sort_mode + 1U) % 3U;
                sf_iptv_sort_channels();
                g_selected_card = 0;
                snprintf(g_search_message, sizeof(g_search_message), "SORT: %s",
                    g_iptv_sort_mode == 0 ? "PLAYLIST ORDER" :
                    (g_iptv_sort_mode == 1 ? "CHANNEL NAME" : "GROUP / NAME"));
                return;
            }
            if (pressed & SCE_CTRL_TRIANGLE) {
                g_iptv_group_mode = !g_iptv_group_mode;
                snprintf(g_search_message, sizeof(g_search_message), "GROUP LABELS: %s",
                    g_iptv_group_mode ? "ON" : "OFF");
                return;
            }
            if (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) {
                sf_iptv_change_page((pressed & SCE_CTRL_RIGHT) != 0, SF_TASK_IPTV_PRESET);
                return;
            }
            if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) --g_selected_card;
            if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < g_iptv_channel_count) ++g_selected_card;
#ifdef SF_ENABLE_FFMPEG_HLS
            if (pressed & SCE_CTRL_CROSS)
                sf_start_ffmpeg_channel(&g_iptv_channels[g_selected_card]);
#endif
            return;
        }
        if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) --g_selected_card;
        if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < sf_iptv_visible_preset_count()) ++g_selected_card;
        if (pressed & SCE_CTRL_CROSS) {
            const SfIptvPreset *preset = sf_iptv_visible_preset_get(g_selected_card);
            if (preset != NULL) {
                snprintf(g_iptv_preset_id, sizeof(g_iptv_preset_id), "%s", preset->id);
                g_iptv_selected_preset = g_selected_card;
                g_iptv_channel_count = 0;
                g_iptv_page_offset = 0;
                g_iptv_request_offset = 0;
                g_iptv_has_more = 0;
                memset(g_iptv_channels, 0, sizeof(g_iptv_channels));
                sf_start_tmdb_task(SF_TASK_IPTV_PRESET,
                    sf_i18n_translate("Downloading and parsing public playlist..."));
            }
        }
        return;
    }

    if (g_selected_tab == SF_PROVIDER_TAB) {
        if (g_provider_nav_mode == 4) {
            if (g_detail_mode) {
                if (g_tv_nav_mode == 1) {
                    if (pressed & SCE_CTRL_CIRCLE) { g_tv_nav_mode = 0; return; }
                    if ((pressed & SCE_CTRL_UP) && g_selected_season > 0) --g_selected_season;
                    if ((pressed & SCE_CTRL_DOWN) && g_selected_season + 1 < g_season_count) ++g_selected_season;
                    if (pressed & SCE_CTRL_CROSS) sf_tv_load_episodes();
                    return;
                }
                if (g_tv_nav_mode == 2) {
                    if (pressed & SCE_CTRL_CIRCLE) { g_tv_nav_mode = 1; return; }
                    if ((pressed & SCE_CTRL_UP) && g_selected_episode > 0) --g_selected_episode;
                    if ((pressed & SCE_CTRL_DOWN) && g_selected_episode + 1 < g_episode_count) ++g_selected_episode;
                    if ((pressed & SCE_CTRL_CROSS) && g_selected_episode < g_episode_count)
                        sf_sc_start_play(g_episodes[g_selected_episode].id);
                    return;
                }
                if (pressed & SCE_CTRL_CIRCLE) { g_detail_mode = 0; return; }
                if (pressed & SCE_CTRL_CROSS) {
                    if (g_detail_item.type == SF_MEDIA_TV_SHOW) sf_tv_load_seasons();
                    else sf_sc_start_play(NULL);
                    return;
                }
                return;
            }
            if (pressed & SCE_CTRL_CIRCLE) { g_provider_nav_mode = 2; sf_search_clear_results(); return; }
            if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) --g_selected_card;
            if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < g_search_count) ++g_selected_card;
            if (pressed & SCE_CTRL_START) { g_search_active = 1; g_keyboard_index = 0; g_search_query[0] = 0; return; }
            if (pressed & SCE_CTRL_CROSS) { sf_catalog_load_details(); return; }
            return;
        }
        if (g_provider_nav_mode == 3) {
            if (pressed & SCE_CTRL_CIRCLE) {
                g_provider_nav_mode = 2;
                return;
            }
            if (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) {
                sf_iptv_change_page((pressed & SCE_CTRL_RIGHT) != 0, SF_TASK_PROVIDER_M3U);
                return;
            }
            if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) --g_selected_card;
            if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < g_iptv_channel_count) ++g_selected_card;
#ifdef SF_ENABLE_FFMPEG_HLS
            if (pressed & SCE_CTRL_CROSS)
                sf_start_ffmpeg_channel(&g_iptv_channels[g_selected_card]);
#endif
            return;
        }
        if (g_provider_nav_mode == 2) {
            if (pressed & SCE_CTRL_CIRCLE) {
                g_provider_nav_mode = 1;
                return;
            }
            if (pressed & SCE_CTRL_CROSS) {
                const SfProviderDescriptor *provider =
                    sf_provider_registry_get(g_provider_selected);
                if (provider != NULL && (strcmp(provider->id, "streaming-community-it") == 0 ||
                    strcmp(provider->id, "streaming-community-en") == 0)) {
                    snprintf(g_sc_domain, sizeof(g_sc_domain), "%s", "streamingunity.fun");
                    g_provider_nav_mode = 4;
                    g_search_query[0] = 0;
                    sf_search_clear_results();
                    snprintf(g_search_message, sizeof(g_search_message),
                        "StreamingCommunity ready. Press START to search.");
                } else if (provider != NULL && sf_iptv_presets_find(provider->id) != NULL) {
                    snprintf(g_iptv_preset_id, sizeof(g_iptv_preset_id), "%s", provider->id);
                    g_iptv_channel_count = 0;
                    g_iptv_page_offset = 0;
                    g_iptv_request_offset = 0;
                    g_iptv_has_more = 0;
                    memset(g_iptv_channels, 0, sizeof(g_iptv_channels));
                    sf_start_tmdb_task(SF_TASK_PROVIDER_M3U,
                        sf_i18n_translate("Loading provider live catalogue..."));
                }
            }
            return;
        }
        if (g_provider_nav_mode == 1 && (pressed & SCE_CTRL_CIRCLE)) {
            g_provider_nav_mode = 0;
            g_selected_card = g_provider_language;
            return;
        }
        if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) --g_selected_card;
        if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < sf_current_list_count()) ++g_selected_card;
        if (pressed & SCE_CTRL_CROSS) {
            if (g_provider_nav_mode == 0) {
                g_provider_language = sf_content_language_visible_index(g_selected_card);
                g_provider_nav_mode = 1;
                g_selected_card = 0;
            } else if (g_provider_nav_mode == 1) {
                size_t i, visible = 0;
                for (i = 0; i < sf_provider_registry_count(); ++i) {
                    const SfProviderDescriptor *p = sf_provider_registry_get(i);
                    if (p != NULL && strcmp(p->language, g_provider_languages[g_provider_language]) == 0) {
                        if (visible == g_selected_card) {
                            g_provider_selected = (unsigned int)i;
                            g_provider_nav_mode = 2;
                            break;
                        }
                        ++visible;
                    }
                }
            }
        }
        return;
    }

    if (g_selected_tab == SF_LOCAL_TAB) {
        if ((pressed & SCE_CTRL_UP) && g_local_selected > 0) {
            --g_local_selected;
        }
        if ((pressed & SCE_CTRL_DOWN) &&
            g_local_selected + 1 < sf_local_library_count()) {
            ++g_local_selected;
        }
        if (pressed & SCE_CTRL_TRIANGLE) {
            g_local_selected = 0;
            g_local_message[0] = '\0';
            sf_local_library_scan();
        }
        if ((pressed & SCE_CTRL_CROSS) &&
            g_local_selected < sf_local_library_count()) {
            const SfLocalVideo *video = sf_local_library_get(g_local_selected);
            if (video != NULL) {
                int result = sf_vita_player_open(video->path);
                if (result == 0) {
                    snprintf(g_player_title, sizeof(g_player_title), "%s", video->title);
                    g_player_active = 1;
                } else {
                    snprintf(g_local_message, sizeof(g_local_message),
                        sf_i18n_translate("Unable to open local video (0x%08X)."), (unsigned int)result);
                }
            }
        }
        return;
    }

    if (g_selected_tab == 1 || g_selected_tab == 2 || g_selected_tab == SF_FAVORITES_TAB) {
        if (g_detail_mode) {
            if (g_tv_nav_mode == 1) {
                if (pressed & SCE_CTRL_CIRCLE) {
                    g_tv_nav_mode = 0;
                    return;
                }
                if ((pressed & SCE_CTRL_UP) && g_selected_season > 0) {
                    g_selected_season--;
                }
                if ((pressed & SCE_CTRL_DOWN) &&
                    g_selected_season + 1 < g_season_count) {
                    g_selected_season++;
                }
                if (pressed & SCE_CTRL_CROSS) {
                    sf_tv_load_episodes();
                }
                return;
            }
            if (g_tv_nav_mode == 2) {
                if (pressed & SCE_CTRL_CIRCLE) {
                    g_tv_nav_mode = 1;
                    return;
                }
                if ((pressed & SCE_CTRL_UP) && g_selected_episode > 0) {
                    g_selected_episode--;
                }
                if ((pressed & SCE_CTRL_DOWN) &&
                    g_selected_episode + 1 < g_episode_count) {
                    g_selected_episode++;
                }
                return;
            }

            if (pressed & SCE_CTRL_SQUARE) {
                SfProviderResult favorite_result =
                    sf_favorites_toggle(&g_detail_item);
                if (favorite_result == SF_PROVIDER_OK) {
                    snprintf(g_search_message, sizeof(g_search_message),
                        sf_favorites_contains(&g_detail_item)
                            ? sf_i18n_get(SF_TXT_FAVORITE_ADDED)
                            : sf_i18n_get(SF_TXT_FAVORITE_REMOVED));
                } else {
                    snprintf(g_search_message, sizeof(g_search_message),
                        sf_i18n_get(SF_TXT_FAVORITE_SAVE_FAILED));
                }
            }
            if ((pressed & SCE_CTRL_CROSS) &&
                g_detail_item.type == SF_MEDIA_TV_SHOW) {
                sf_tv_load_seasons();
                return;
            }
            if (pressed & SCE_CTRL_CIRCLE) {
                g_detail_mode = 0;
                if (g_selected_tab == SF_FAVORITES_TAB) {
                    sf_on_tab_changed();
                }
                return;
            }
            return;
        }

        if (g_selected_tab != SF_FAVORITES_TAB && (pressed & SCE_CTRL_SQUARE)) {
            int is_tv = g_selected_tab == 2;
            if (g_genre_count == 0 || g_genres_tv != is_tv) {
                memset(g_genres, 0, sizeof(g_genres));
                g_genre_count = 0;
                g_genres_tv = is_tv;
                sf_start_tmdb_task(
                    is_tv ? SF_TASK_GENRES_TV : SF_TASK_GENRES_MOVIE,
                    sf_i18n_translate("Loading TMDb genres...")
                );
                return;
            }
            ++g_selected_genre;
            if (g_selected_genre > g_genre_count) g_selected_genre = 0;
            g_active_genre_id = g_selected_genre == 0
                ? 0 : g_genres[g_selected_genre - 1].id;
            g_catalog_page = 1;
            g_selected_card = 0;
            sf_search_clear_results();
            sf_start_tmdb_task(
                g_active_genre_id == 0
                    ? (is_tv ? SF_TASK_DISCOVER_TV : SF_TASK_DISCOVER_MOVIES)
                    : (is_tv ? SF_TASK_DISCOVER_TV_GENRE : SF_TASK_DISCOVER_MOVIE_GENRE),
                g_active_genre_id == 0
                    ? sf_i18n_translate("Loading all titles...") : sf_i18n_translate("Loading genre catalogue...")
            );
            return;
        }
        if (g_selected_tab != SF_FAVORITES_TAB && (pressed & SCE_CTRL_LEFT) && g_catalog_page > 1) {
            --g_catalog_page;
            g_selected_card = 0;
            sf_search_clear_results();
            sf_start_tmdb_task(
                g_active_genre_id != 0
                    ? (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV_GENRE : SF_TASK_DISCOVER_MOVIE_GENRE)
                    : (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV : SF_TASK_DISCOVER_MOVIES),
                sf_i18n_translate("Loading previous catalogue page...")
            );
            return;
        }
        if (g_selected_tab != SF_FAVORITES_TAB && g_search_count > 0 &&
            (pressed & SCE_CTRL_RIGHT) && g_catalog_page < 500) {
            ++g_catalog_page;
            g_selected_card = 0;
            sf_search_clear_results();
            sf_start_tmdb_task(
                g_active_genre_id != 0
                    ? (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV_GENRE : SF_TASK_DISCOVER_MOVIE_GENRE)
                    : (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV : SF_TASK_DISCOVER_MOVIES),
                sf_i18n_translate("Loading next catalogue page...")
            );
            return;
        }
        if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) {
            g_selected_card--;
        }
        if ((pressed & SCE_CTRL_DOWN) &&
            g_selected_card + 1 < sf_current_list_count()) {
            g_selected_card++;
        }
        if ((pressed & SCE_CTRL_TRIANGLE) && g_selected_tab != SF_FAVORITES_TAB) {
            g_catalog_page = 1;
            g_selected_card = 0;
            sf_search_clear_results();
            sf_start_tmdb_task(
                g_active_genre_id != 0
                    ? (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV_GENRE : SF_TASK_DISCOVER_MOVIE_GENRE)
                    : (g_selected_tab == 2 ? SF_TASK_DISCOVER_TV : SF_TASK_DISCOVER_MOVIES),
                sf_i18n_translate("Refreshing catalogue...")
            );
        }
        if (pressed & SCE_CTRL_CROSS) {
            sf_catalog_load_details();
        }
        return;
    }

    if ((pressed & SCE_CTRL_UP) && g_selected_card > 0) {
        g_selected_card--;
    }
    if ((pressed & SCE_CTRL_DOWN) &&
        g_selected_card + 1 < sf_current_list_count()) {
        g_selected_card++;
    }
}

static void sf_text(float x, float y, unsigned int color, float size, const char *value)
{
    if (value == NULL) {
        return;
    }

    if (g_font != NULL) {
        unsigned int pixel_size = (unsigned int)(size * 30.0f + 0.5f);
        if (pixel_size < 13) {
            pixel_size = 13;
        }
        /* Multi-direction overprint produces a genuinely heavier stroke on Vita. */
        vita2d_font_draw_text(g_font, (int)x, (int)y, color, pixel_size, value);
        vita2d_font_draw_text(g_font, (int)x + 1, (int)y, color, pixel_size, value);
        vita2d_font_draw_text(g_font, (int)x, (int)y + 1, color, pixel_size, value);
        vita2d_font_draw_text(g_font, (int)x + 1, (int)y + 1, color, pixel_size, value);
    } else if (g_fallback_font != NULL) {
        vita2d_pgf_draw_text(g_fallback_font, x, y, color, size, value);
    }
}

static const char *sf_provider_status_name(SfProviderStatus status)
{
    switch (status) {
    case SF_PROVIDER_EXPERIMENTAL: return sf_i18n_translate("EXPERIMENTAL");
    case SF_PROVIDER_AVAILABLE: return sf_i18n_translate("AVAILABLE");
    case SF_PROVIDER_UNSUPPORTED: return sf_i18n_translate("UNSUPPORTED");
    case SF_PROVIDER_PLANNED:
    default: return sf_i18n_translate("PLANNED");
    }
}

static const char *sf_provider_kind_name(SfProviderKind kind)
{
    switch (kind) {
    case SF_PROVIDER_CATALOGUE: return sf_i18n_translate("CATALOGUE");
    case SF_PROVIDER_LIVE_TV: return sf_i18n_translate("LIVE TV");
    case SF_PROVIDER_ON_DEMAND: return sf_i18n_translate("ON DEMAND");
    case SF_PROVIDER_METADATA:
    default: return sf_i18n_translate("METADATA");
    }
}

#ifdef SF_ENABLE_FFMPEG_HLS
static void sf_start_ffmpeg_channel(const SfIptvChannel *channel)
{
    SfStream stream;
    int result;

    if (channel == NULL || channel->url[0] == '\0') return;
    memset(&stream, 0, sizeof(stream));
    if (sf_extractor_resolve_direct_stream(channel->url, &stream) != SF_PROVIDER_OK) {
        snprintf(g_search_message, sizeof(g_search_message), "%s",
            sf_i18n_translate("Unsupported stream URL: use HLS, MPEG-TS or an auto-detectable direct stream (DASH/M3U files are not supported)."));
        return;
    }
    if (channel->user_agent[0] != '\0') {
        snprintf(stream.headers[stream.header_count].name,
            sizeof(stream.headers[stream.header_count].name), "User-Agent");
        snprintf(stream.headers[stream.header_count].value,
            sizeof(stream.headers[stream.header_count].value), "%s",
            channel->user_agent);
        ++stream.header_count;
    }
    if (channel->referrer[0] != '\0' &&
        stream.header_count < SF_STREAM_HEADER_MAX) {
        snprintf(stream.headers[stream.header_count].name,
            sizeof(stream.headers[stream.header_count].name), "Referer");
        snprintf(stream.headers[stream.header_count].value,
            sizeof(stream.headers[stream.header_count].value), "%s",
            channel->referrer);
        ++stream.header_count;
    }

    snprintf(g_network_player_title, sizeof(g_network_player_title), "%s",
        channel->name);
    g_search_message[0] = '\0';
    result = sf_ffmpeg_player_open_stream(&stream);
    if (result < 0) {
        snprintf(g_search_message, sizeof(g_search_message),
            sf_i18n_translate("Unable to start network player (%d)"), result);
    }
}
#endif

static void sf_draw_provider_directory(void)
{
    size_t i, visible = 0;
    const char *language = g_provider_languages[g_provider_language];
    const SfProviderDescriptor *selected = NULL;

    sf_text(34, 158, SF_COLOR_TEXT, 1.02f,
        g_provider_nav_mode == 0 ? sf_i18n_translate("CHOOSE CONTENT LANGUAGE") :
        (g_provider_nav_mode == 1 ? sf_i18n_translate("CHOOSE PROVIDER") :
                                    sf_i18n_translate("PROVIDER STATUS")));

    if (g_provider_nav_mode == 0) {
        static const char *labels[] = { "Italiano", "English", "Español", "Français", "Deutsch", "Polski", "Unclassified" };
        for (i = 0; i < SF_PROVIDER_LANGUAGE_COUNT; ++i) {
            size_t count = 0, j;
            char count_text[48];
            for (j = 0; j < sf_provider_registry_count(); ++j) {
                const SfProviderDescriptor *p = sf_provider_registry_get(j);
                if (p != NULL && strcmp(p->language, g_provider_languages[i]) == 0) ++count;
            }
            vita2d_draw_rectangle(34, 198 + (float)i * 62, 892, 48,
                i == g_selected_card ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL);
            if (i == g_selected_card)
                vita2d_draw_rectangle(34, 198 + (float)i * 62, 4, 48, SF_COLOR_ACCENT);
            sf_text(56, 228 + (float)i * 62, SF_COLOR_TEXT, 0.82f, sf_i18n_translate(labels[i]));
            snprintf(count_text, sizeof(count_text), "%u PROVIDERS", (unsigned int)count);
            sf_text(760, 228 + (float)i * 62, SF_COLOR_MUTED, 0.60f, count_text);
        }
        sf_text(34, 430, SF_COLOR_MUTED, 0.62f,
            sf_i18n_translate("Languages are based on upstream provider declarations."));
        sf_text(34, 514, SF_COLOR_MUTED, 0.56f,
            sf_i18n_translate("UP/DOWN SELECT LANGUAGE  X CONTINUE"));
        return;
    }

    if (g_provider_nav_mode == 1) {
        sf_text(34, 184, SF_COLOR_MUTED, 0.62f, language);
        for (i = 0; i < sf_provider_registry_count(); ++i) {
            const SfProviderDescriptor *p = sf_provider_registry_get(i);
            float y;
            if (p == NULL || strcmp(p->language, language) != 0) continue;
            if (visible >= g_selected_card && visible < g_selected_card + 8) {
                y = 220.0f + (float)(visible - g_selected_card) * 34.0f;
                vita2d_draw_rectangle(34, y - 22, 892, 29,
                    visible == g_selected_card ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL);
                if (visible == g_selected_card)
                    vita2d_draw_rectangle(34, y - 22, 4, 29, SF_COLOR_ACCENT);
                sf_text(52, y, SF_COLOR_TEXT, 0.68f, p->name);
                sf_text(760, y, SF_COLOR_WARNING, 0.50f, sf_provider_status_name(p->status));
            }
            ++visible;
        }
        if (visible == 0)
            sf_text(52, 250, SF_COLOR_WARNING, 0.78f,
                sf_i18n_translate("No provider is registered for this language."));
        sf_text(34, 514, SF_COLOR_MUTED, 0.56f,
            sf_i18n_translate("UP/DOWN SELECT PROVIDER  X DETAILS  O BACK"));
        return;
    }

    if (g_provider_nav_mode == 3) {
        size_t first = g_selected_card > 7 ? g_selected_card - 7 : 0;
        const SfIptvChannel *channel = g_selected_card < g_iptv_channel_count
            ? &g_iptv_channels[g_selected_card] : NULL;
        sf_text(34, 158, SF_COLOR_TEXT, 1.02f,
            sf_i18n_translate("PROVIDER LIVE CATALOGUE"));
        sf_text(34, 184, SF_COLOR_WARNING, 0.60f, g_search_message);
        for (size_t row = 0; row < 8 && first + row < g_iptv_channel_count; ++row) {
            size_t index = first + row;
            float y = 220.0f + (float)row * 34.0f;
            vita2d_draw_rectangle(34, y - 22, 420, 29,
                index == g_selected_card ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL);
            if (index == g_selected_card)
                vita2d_draw_rectangle(34, y - 22, 4, 29, SF_COLOR_ACCENT);
            sf_text(48, y, SF_COLOR_TEXT, 0.64f, g_iptv_channels[index].name);
            sf_text(340, y, SF_COLOR_MUTED, 0.46f, g_iptv_channels[index].group);
        }
        vita2d_draw_rectangle(474, 206, 452, 258, SF_COLOR_PANEL);
        if (channel != NULL) {
            sf_text(494, 244, SF_COLOR_ACCENT, 0.74f,
                sf_i18n_translate("SELECTED CHANNEL"));
            sf_text(494, 282, SF_COLOR_TEXT, 0.78f, channel->name);
            sf_text(494, 316, SF_COLOR_MUTED, 0.54f, channel->group);
            sf_text(494, 360, SF_COLOR_MUTED, 0.48f, channel->url);
#ifdef SF_ENABLE_FFMPEG_HLS
            sf_text(494, 418, SF_COLOR_ACCENT, 0.58f,
                sf_i18n_translate("X PLAY CHANNEL"));
#else
            sf_text(494, 418, SF_COLOR_WARNING, 0.55f,
                sf_i18n_translate("Network player is not included in this build."));
#endif
        }
        sf_text(34, 516, SF_COLOR_MUTED, 0.56f,
            sf_i18n_translate("UP/DOWN SELECT CHANNEL  X PLAY  O BACK"));
        return;
    }

    selected = sf_provider_registry_get(g_provider_selected);
    vita2d_draw_rectangle(34, 194, 892, 230, SF_COLOR_PANEL);
    if (selected != NULL) {
        sf_text(58, 238, SF_COLOR_TEXT, 0.92f, selected->name);
        sf_text(58, 272, SF_COLOR_MUTED, 0.64f, selected->language);
        sf_text(58, 308, SF_COLOR_WARNING, 0.66f, sf_provider_status_name(selected->status));
        if (sf_iptv_presets_find(selected->id) != NULL) {
            sf_text(58, 350, SF_COLOR_MUTED, 0.62f,
                sf_i18n_translate("Native playlist catalogue adapter is available for this region."));
            sf_text(58, 382, SF_COLOR_WARNING, 0.60f,
                sf_i18n_translate("X OPEN LIVE CHANNEL CATALOGUE"));
        } else {
            sf_text(58, 350, SF_COLOR_MUTED, 0.62f,
                sf_i18n_translate("This source is inventoried, but its Vita adapter is not implemented."));
            sf_text(58, 382, SF_COLOR_MUTED, 0.60f,
                sf_i18n_translate("No fake catalogue is loaded from TMDb."));
        }
    }
    sf_text(34, 514, SF_COLOR_MUTED, 0.56f,
        sf_i18n_translate("O BACK TO PROVIDERS"));
}

static void sf_draw_iptv_presets(void)
{
    if (g_iptv_nav_mode == 1) {
        size_t first = g_selected_card > 7 ? g_selected_card - 7 : 0;
        const SfIptvChannel *selected = g_selected_card < g_iptv_channel_count
            ? &g_iptv_channels[g_selected_card] : NULL;
        sf_text(34, 158, SF_COLOR_TEXT, 1.02f, sf_i18n_translate("IPTV CHANNEL CATALOGUE"));
        sf_text(34, 184, SF_COLOR_WARNING, 0.60f, g_search_message);
        for (size_t row = 0; row < 8 && first + row < g_iptv_channel_count; ++row) {
            size_t index = first + row;
            float y = 220.0f + (float)row * 34.0f;
            vita2d_draw_rectangle(34, y - 22, 420, 29,
                index == g_selected_card ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL);
            if (index == g_selected_card)
                vita2d_draw_rectangle(34, y - 22, 4, 29, SF_COLOR_ACCENT);
            sf_text(48, y, SF_COLOR_TEXT, 0.64f, g_iptv_channels[index].name);
            sf_text(340, y, SF_COLOR_MUTED, 0.46f, g_iptv_channels[index].group);
        }
        vita2d_draw_rectangle(474, 206, 452, 258, SF_COLOR_PANEL);
        if (selected != NULL) {
            sf_text(494, 244, SF_COLOR_ACCENT, 0.74f, sf_i18n_translate("SELECTED CHANNEL"));
            sf_text(494, 282, SF_COLOR_TEXT, 0.78f, selected->name);
            sf_text(494, 316, SF_COLOR_MUTED, 0.54f, selected->group);
            sf_text(494, 360, SF_COLOR_MUTED, 0.48f, selected->url);
#ifdef SF_ENABLE_FFMPEG_HLS
            sf_text(494, 418, SF_COLOR_ACCENT, 0.58f,
                sf_i18n_translate("X PLAY CHANNEL"));
#else
            sf_text(494, 418, SF_COLOR_WARNING, 0.55f,
                sf_i18n_translate("Network player is not included in this build."));
#endif
        }
        sf_text(34, 516, SF_COLOR_MUTED, 0.56f,
            sf_i18n_translate("UP/DOWN SELECT CHANNEL  X PLAY  O BACK"));
        return;
    }

    size_t count = sf_iptv_presets_count();
    size_t first = g_selected_card > 7 ? g_selected_card - 7 : 0;
    size_t end = first + 8;
    size_t i;
    const SfIptvPreset *selected = sf_iptv_presets_get(g_selected_card);

    if (end > count) {
        end = count;
        first = end > 8 ? end - 8 : 0;
    }

    sf_text(34, 160, SF_COLOR_TEXT, 1.05f,
        sf_i18n_translate("IPTV PRESET DIRECTORY"));
    sf_text(34, 184, SF_COLOR_MUTED, 0.65f,
        sf_i18n_translate("Public GitHub playlist indexes. Select a preset to inspect it."));

    for (i = first; i < end; ++i) {
        const SfIptvPreset *preset = sf_iptv_presets_get(i);
        float y = 216.0f + (float)(i - first) * 34.0f;
        unsigned int panel = i == g_selected_card
            ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL;
        if (preset == NULL) {
            continue;
        }
        vita2d_draw_rectangle(34, y - 22, 420, 29, panel);
        if (i == g_selected_card) {
            vita2d_draw_rectangle(34, y - 22, 4, 29, SF_COLOR_ACCENT);
        }
        sf_text(48, y, SF_COLOR_TEXT, 0.67f, preset->name);
        sf_text(340, y, SF_COLOR_MUTED, 0.48f,
            preset->group == SF_IPTV_GROUP_COUNTRY ? "COUNTRY" :
            preset->group == SF_IPTV_GROUP_CATEGORY ? "CATEGORY" :
            preset->group == SF_IPTV_GROUP_LANGUAGE ? "LANGUAGE" :
            preset->group == SF_IPTV_GROUP_REGION ? "REGION" : "ALL");
    }

    vita2d_draw_rectangle(474, 206, 452, 258, SF_COLOR_PANEL);
    sf_text(494, 244, SF_COLOR_ACCENT, 0.76f,
        sf_i18n_translate("SELECTED PLAYLIST"));
    if (selected != NULL) {
        sf_text(494, 282, SF_COLOR_TEXT, 0.82f, selected->name);
        sf_text(494, 316, SF_COLOR_MUTED, 0.58f, selected->description);
        sf_text(494, 364, SF_COLOR_TEXT, 0.52f, selected->playlist_url);
    }
    vita2d_draw_rectangle(34, 486, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 516, SF_COLOR_MUTED, 0.58f,
        sf_i18n_translate("D-PAD UP/DOWN  X LOAD CHANNELS  /  O BACK"));
}

static void sf_draw_home_placeholder(void)
{
    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, sf_i18n_translate("Continue watching"));
    sf_text(34, 184, SF_COLOR_MUTED, 0.68f,
        sf_i18n_translate("Your library will appear here when a provider is configured."));

    for (unsigned int i = 0; i < 3; ++i) {
        float x = 34.0f + (float)i * 294.0f;
        unsigned int bg = (i == g_selected_card)
            ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL;
        const SfMediaItem *item = sf_catalog_get(i);

        vita2d_draw_rectangle(x, 205, 270, 116, bg);
        vita2d_draw_rectangle(x, 205, 270, 4,
            (i == g_selected_card) ? SF_COLOR_ACCENT : SF_COLOR_PANEL_2);

        if (item != NULL) {
            sf_text(x + 16, 252, SF_COLOR_TEXT, 0.76f, item->title);
            sf_text(x + 16, 286, SF_COLOR_MUTED, 0.62f,
                sf_i18n_translate("Waiting for configuration"));
        }
    }

    vita2d_draw_rectangle(34, 350, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 390, SF_COLOR_TEXT, 0.95f, sf_i18n_translate("Ready for porting"));
    sf_text(34, 420, SF_COLOR_MUTED, 0.72f,
        sf_i18n_translate("TMDb catalogue connected: Movies, Series, search and favorites. Playback is in development."));
}

static void sf_draw_catalog_page(void)
{
    char line[160];
    char genre_line[96];
    size_t start = g_selected_card >= 6 ? g_selected_card - 5 : 0;
    const char *title = g_selected_tab == 1 ? sf_i18n_translate("MOVIES / POPULAR") :
        (g_selected_tab == 2 ? sf_i18n_translate("TV SERIES / POPULAR") : sf_i18n_translate("Favorites"));

    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, title);
    sf_text(34, 181, SF_COLOR_WARNING, 0.62f, g_search_message);
    if (g_selected_tab == 1 || g_selected_tab == 2) {
        const char *genre_name = sf_i18n_translate("All");
        if (g_selected_genre > 0 && g_selected_genre <= g_genre_count) {
            genre_name = g_genres[g_selected_genre - 1].name;
        }
        snprintf(genre_line, sizeof(genre_line), sf_i18n_translate("GENRE: %s"), genre_name);
        sf_text(34, 204, SF_COLOR_MUTED, 0.58f, genre_line);
    }

    if (g_search_count == 0) {
        sf_text(34, 235, SF_COLOR_MUTED, 0.74f,
            g_selected_tab == SF_FAVORITES_TAB
                ? sf_i18n_translate("No favorites yet. Add a title from its details page.")
                : sf_i18n_translate("No results. Check the TMDb token or refresh the catalogue."));
    }

    for (size_t row = 0; row < 6 && start + row < g_search_count; ++row) {
        size_t index = start + row;
        const SfMediaItem *item = &g_search_results[index];
        float y = 220.0f + (float)row * 42.0f;

        if (index == g_selected_card) {
            vita2d_draw_rectangle(34, y - 25, 892, 34, SF_COLOR_PANEL_2);
            vita2d_draw_rectangle(34, y - 25, 4, 34, SF_COLOR_ACCENT);
        }

        snprintf(line, sizeof(line), sf_i18n_translate("%02u  %s  (%u)  %u.%u/10"),
            (unsigned int)(index + 1),
            item->title,
            (unsigned int)item->year,
            (unsigned int)(item->rating_tenths / 10),
            (unsigned int)(item->rating_tenths % 10));
        if (index < 3 && g_poster_textures[index] != NULL) {
            vita2d_draw_texture_scale(
                g_poster_textures[index], 46, y - 27, 0.14f, 0.14f
            );
        }
        sf_text(92, y, SF_COLOR_TEXT, 0.66f, line);
    }
}


static void sf_draw_wrapped_text(
    float x,
    float y,
    unsigned int color,
    float size,
    const char *source,
    size_t max_chars,
    size_t max_lines
)
{
    size_t line_number;
    const char *cursor = source;

    if (cursor == NULL || cursor[0] == '\0') {
        sf_text(x, y, color, size, sf_i18n_translate("No synopsis available."));
        return;
    }

    for (line_number = 0; line_number < max_lines && cursor[0] != '\0';
         ++line_number) {
        char line[128];
        size_t remaining = strlen(cursor);
        size_t length = remaining < max_chars ? remaining : max_chars;

        if (remaining > max_chars) {
            size_t split = length;
            while (split > 0 && cursor[split] != ' ') {
                --split;
            }
            if (split > 0) {
                length = split;
            }
        }

        if (length >= sizeof(line)) {
            length = sizeof(line) - 1;
        }
        memcpy(line, cursor, length);
        line[length] = '\0';
        sf_text(x, y + (float)line_number * 27.0f, color, size, line);

        cursor += length;
        while (*cursor == ' ') {
            ++cursor;
        }
    }
}


static void sf_draw_season_page(void)
{
    char line[160];
    size_t start = g_selected_season >= 10 ? g_selected_season - 9 : 0;
    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, sf_i18n_translate("Seasons"));
    sf_text(34, 181, SF_COLOR_WARNING, 0.62f, g_search_message);

    for (size_t row = 0; row < 10 && start + row < g_season_count; ++row) {
        size_t i = start + row;
        float y = 225.0f + (float)row * 29.0f;
        if (i == g_selected_season) {
            vita2d_draw_rectangle(34, y - 22, 892, 25, SF_COLOR_PANEL_2);
            vita2d_draw_rectangle(34, y - 22, 4, 25, SF_COLOR_ACCENT);
        }
        snprintf(line, sizeof(line), sf_i18n_translate("SEASON %d  %s  /  %u EPISODES  /  %u"),
            g_seasons[i].season_number,
            g_seasons[i].name,
            (unsigned int)g_seasons[i].episode_count,
            (unsigned int)g_seasons[i].year);
        sf_text(52, y, SF_COLOR_TEXT, 0.64f, line);
    }
}

static void sf_draw_episode_page(void)
{
    char line[160];
    size_t start = g_selected_episode >= 10 ? g_selected_episode - 9 : 0;
    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, sf_i18n_translate("Episodes"));
    sf_text(34, 181, SF_COLOR_WARNING, 0.62f, g_search_message);

    for (size_t row = 0; row < 10 && start + row < g_episode_count; ++row) {
        size_t i = start + row;
        float y = 225.0f + (float)row * 29.0f;
        if (i == g_selected_episode) {
            vita2d_draw_rectangle(34, y - 22, 892, 25, SF_COLOR_PANEL_2);
            vita2d_draw_rectangle(34, y - 22, 4, 25, SF_COLOR_ACCENT);
        }
        snprintf(line, sizeof(line), sf_i18n_translate("S%02u E%02u  %s  /  %u MIN"),
            (unsigned int)g_episodes[i].season_number,
            (unsigned int)g_episodes[i].episode_number,
            g_episodes[i].name,
            (unsigned int)g_episodes[i].runtime_minutes);
        sf_text(52, y, SF_COLOR_TEXT, 0.64f, line);
    }
}

static void sf_draw_detail_page(void)
{
    char line[128];
    const SfMediaItem *item = &g_detail_item;

    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, item->title);
    snprintf(line, sizeof(line), sf_i18n_translate("%s  /  %u  /  %s %u min  /  %u.%u/10"),
        item->type == SF_MEDIA_TV_SHOW ? sf_i18n_translate("TV series") : sf_i18n_translate("Movie"),
        (unsigned int)item->year,
        item->type == SF_MEDIA_TV_SHOW ? "EP" : sf_i18n_translate("RUNTIME"),
        (unsigned int)item->duration_minutes,
        (unsigned int)(item->rating_tenths / 10),
        (unsigned int)(item->rating_tenths % 10));
    sf_text(34, 190, SF_COLOR_WARNING, 0.68f, line);

    vita2d_draw_rectangle(34, 218, 892, 190, SF_COLOR_PANEL);
    sf_text(56, 254, SF_COLOR_TEXT, 0.70f, sf_i18n_translate("Overview"));
    sf_draw_wrapped_text(
        56, 288, SF_COLOR_MUTED, 0.64f, item->overview, 76, 5
    );
    if (g_detail_texture != NULL) {
        vita2d_draw_texture_scale(g_detail_texture, 790, 230, 0.48f, 0.48f);
    }
    sf_text(56, 425, SF_COLOR_WARNING, 0.62f,
        sf_favorites_contains(item)
            ? sf_i18n_translate("SQUARE  REMOVE FROM FAVORITES")
            : sf_i18n_translate("SQUARE  ADD TO FAVORITES"));
    if (item->type == SF_MEDIA_TV_SHOW) {
        sf_text(56, 450, SF_COLOR_TEXT, 0.60f,
            sf_i18n_translate("X  OPEN SEASONS AND EPISODES"));
    }
    sf_text(56, 475, SF_COLOR_MUTED, 0.55f, g_search_message);
    sf_text(34, 500, SF_COLOR_MUTED, 0.55f,
        sf_i18n_translate("Playback is not connected yet. Press O to return to results."));
}

static void sf_draw_placeholder_page(void)
{
    const char *title = sf_i18n_translate("In development");
    const char *description = sf_i18n_translate("This section will be connected to the remote catalogue.");

    if (g_selected_tab == SF_FAVORITES_TAB) {
        title = sf_i18n_translate("Favorites");
        description = sf_i18n_translate("Local favorites persistence is not implemented yet.");
    }

    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, title);
    vita2d_draw_rectangle(34, 188, 892, 174, SF_COLOR_PANEL);
    sf_text(58, 240, SF_COLOR_MUTED, 0.78f, description);
    sf_text(58, 282, SF_COLOR_WARNING, 0.68f,
        sf_i18n_translate("No feature is shown as active before verification."));
}

static void sf_draw_search(void)
{
    char line[160];

    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, sf_i18n_translate("TMDb SEARCH"));
    sf_text(34, 181, SF_COLOR_MUTED, 0.62f,
        g_search_tv ? sf_i18n_translate("TV SERIES  /  R CHANGE MODE") :
                      sf_i18n_translate("MOVIES  /  R CHANGE MODE"));

    vita2d_draw_rectangle(34, 195, 892, 38, SF_COLOR_PANEL);
    sf_text(48, 221, SF_COLOR_TEXT, 0.78f,
        g_search_query[0] != '\0' ? g_search_query : sf_i18n_translate("Type a title..."));

    sf_text(34, 258, SF_COLOR_WARNING, 0.62f, g_search_message);

    for (size_t i = 0; i < g_search_count && i < 3; ++i) {
        const SfMediaItem *item = &g_search_results[i];
        snprintf(line, sizeof(line), "%s  (%u)  %u.%u/10",
            item->title,
            (unsigned int)item->year,
            (unsigned int)(item->rating_tenths / 10),
            (unsigned int)(item->rating_tenths % 10));
        sf_text(34, 284.0f + (float)i * 23.0f,
            SF_COLOR_TEXT, 0.60f, line);
    }

    for (unsigned int row = 0; row < 4; ++row) {
        for (unsigned int column = 0; column < 10; ++column) {
            unsigned int index = row * 10 + column;
            float x = 34.0f + (float)column * 89.0f;
            float y = 355.0f + (float)row * 37.0f;
            unsigned int color = (index == g_keyboard_index)
                ? SF_COLOR_ACCENT : SF_COLOR_PANEL_2;
            char label[2] = { g_search_keys[row][column], '\0' };

            vita2d_draw_rectangle(x, y, 78, 30, color);
            if (label[0] == ' ') {
                sf_text(x + 15, y + 21, SF_COLOR_TEXT, 0.55f, sf_i18n_translate("SPACE"));
            } else {
                sf_text(x + 29, y + 21, SF_COLOR_TEXT, 0.70f, label);
            }
        }
    }
}


static void sf_format_player_time(uint64_t milliseconds, char *out, size_t capacity)
{
    uint64_t total_seconds = milliseconds / 1000U;
    uint64_t hours = total_seconds / 3600U;
    uint64_t minutes = (total_seconds / 60U) % 60U;
    uint64_t seconds = total_seconds % 60U;
    if (hours > 0U) {
        snprintf(out, capacity, "%llu:%02llu:%02llu",
            (unsigned long long)hours,
            (unsigned long long)minutes,
            (unsigned long long)seconds);
    } else {
        snprintf(out, capacity, "%02llu:%02llu",
            (unsigned long long)minutes,
            (unsigned long long)seconds);
    }
}

static void sf_draw_local_library(void)
{
    char line[180];
    size_t count = sf_local_library_count();
    size_t start = g_local_selected >= 7 ? g_local_selected - 6 : 0;

    sf_text(34, 158, SF_COLOR_TEXT, 1.02f,
        sf_i18n_translate("LOCAL MP4 LIBRARY"));
    sf_text(34, 184, SF_COLOR_MUTED, 0.62f,
        sf_i18n_translate("Place compatible MP4 files in ux0:video/ or ux0:data/streamflix-nuvita/videos/."));
    sf_text(34, 208, SF_COLOR_WARNING, 0.58f, g_local_message);

    if (count == 0) {
        sf_text(54, 250, SF_COLOR_WARNING, 0.82f,
            sf_i18n_translate("No local MP4 files found."));
    } else {
        for (size_t row = 0; row < 7 && start + row < count; ++row) {
            size_t index = start + row;
            const SfLocalVideo *video = sf_local_library_get(index);
            float y = 238.0f + (float)row * 34.0f;
            if (video == NULL) continue;
            if (index == g_local_selected) {
                vita2d_draw_rectangle(34, y - 24, 892, 30, SF_COLOR_PANEL_2);
                vita2d_draw_rectangle(34, y - 24, 4, 30, SF_COLOR_ACCENT);
            }
            snprintf(line, sizeof(line), "%02u  %s  /  %.1f MB",
                (unsigned int)(index + 1), video->title,
                (double)video->size_bytes / (1024.0 * 1024.0));
            sf_text(52, y, SF_COLOR_TEXT, 0.64f, line);
        }
    }

    vita2d_draw_rectangle(34, 478, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 514, SF_COLOR_MUTED, 0.56f,
        sf_i18n_translate("D-PAD SELECT  X PLAY  TRIANGLE RESCAN"));
    sf_text(760, 514, SF_COLOR_ACCENT, 0.56f,
        sf_i18n_translate("SCAN AGAIN"));
}

static void sf_draw_player_video_only(void)
{
    SfVitaPlayerStatus status;
    vita2d_texture *texture;
    sf_vita_player_get_status(&status);
    texture = sf_vita_player_get_texture();
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, SF_SCREEN_H, RGBA8(0, 0, 0, 255));
    if (texture != NULL && status.width > 0 && status.height > 0) {
        float scale_x = 960.0f / (float)status.width;
        float scale_y = 472.0f / (float)status.height;
        float scale = scale_x < scale_y ? scale_x : scale_y;
        float draw_w = (float)status.width * scale;
        float draw_h = (float)status.height * scale;
        vita2d_draw_texture_scale(texture, (960.0f - draw_w) * 0.5f,
            (472.0f - draw_h) * 0.5f, scale, scale);
    }
}

static void sf_draw_player(void)
{
    SfVitaPlayerStatus status;
    vita2d_texture *texture;
    char current[24];
    char duration[24];

    sf_vita_player_get_status(&status);
    texture = sf_vita_player_get_texture();
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, SF_SCREEN_H, RGBA8(0, 0, 0, 255));

    if (texture != NULL && status.width > 0 && status.height > 0) {
        float scale_x = 960.0f / (float)status.width;
        float scale_y = 500.0f / (float)status.height;
        float scale = scale_x < scale_y ? scale_x : scale_y;
        float draw_w = (float)status.width * scale;
        float draw_h = (float)status.height * scale;
        vita2d_draw_texture_scale(
            texture, (960.0f - draw_w) * 0.5f,
            (500.0f - draw_h) * 0.5f, scale, scale
        );
    } else {
        sf_text(34, 250, SF_COLOR_TEXT, 0.90f,
            sf_i18n_translate("OPENING VIDEO..."));
    }

    vita2d_draw_rectangle(0, 478, 960, 66, RGBA8(8, 10, 15, 235));
    sf_text(30, 504, SF_COLOR_TEXT, 0.76f, g_player_title);

    if (status.state == SF_VITA_PLAYER_ERROR) {
        sf_text(30, 528, SF_COLOR_WARNING, 0.58f,
            sf_i18n_translate("PLAYBACK ERROR - CHECK MP4 H.264 + AAC"));
    } else if (status.state == SF_VITA_PLAYER_ENDED) {
        sf_text(30, 528, SF_COLOR_WARNING, 0.58f,
            sf_i18n_translate("PLAYBACK FINISHED"));
    } else {
        sf_format_player_time(status.position_ms, current, sizeof(current));
        sf_format_player_time(status.duration_ms, duration, sizeof(duration));
        sf_text(30, 528, SF_COLOR_MUTED, 0.54f, current);
        sf_text(900, 528, SF_COLOR_MUTED, 0.54f, duration);
        vita2d_draw_rectangle(112, 518, 760, 4, SF_COLOR_PANEL_2);
        if (status.duration_ms > 0U) {
            float ratio = (float)status.position_ms / (float)status.duration_ms;
            if (ratio > 1.0f) ratio = 1.0f;
            vita2d_draw_rectangle(112, 518, 760.0f * ratio, 4, SF_COLOR_ACCENT);
        }
    }

    sf_text(30, 458, SF_COLOR_MUTED, 0.54f,
        sf_i18n_translate("X PAUSE/RESUME  LEFT/RIGHT SEEK  UP/DOWN VOLUME  O STOP"));
}

static void sf_home_draw_legacy(void)
{
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, SF_SCREEN_H, SF_COLOR_BG);
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, 76, SF_COLOR_PANEL);
    sf_text(34, 48, SF_COLOR_ACCENT, 1.35f, "STREAMFLIX");
    sf_text(230, 46, SF_COLOR_MUTED, 0.72f, sf_i18n_translate("NUVITA  /  HOME"));
    sf_text(862, 46, SF_COLOR_ACCENT, 0.72f, sf_i18n_language_code());

    for (unsigned int i = 0; i < SF_TAB_COUNT; ++i) {
        float x = 18.0f + (float)i * 132.0f;
        unsigned int color = (i == g_selected_tab)
            ? SF_COLOR_ACCENT : SF_COLOR_MUTED;

        sf_text(x, 105, color, 0.70f, sf_i18n_translate(g_tab_text[i]));
        if (i == g_selected_tab) {
            vita2d_draw_rectangle(x, 116, 112, 4, SF_COLOR_ACCENT);
        }
    }

    if (g_player_active) {
        SfVitaPlayerStatus status;
        char status_line[96];
        sf_draw_player_video_only();
        sf_vita_player_get_status(&status);
        if (status.state == SF_VITA_PLAYER_OPENING)
            snprintf(status_line, sizeof(status_line), "OPENING VIDEO...");
        else if (status.state == SF_VITA_PLAYER_PLAYING)
            snprintf(status_line, sizeof(status_line), "PLAYING  %llu / %llu SEC",
                (unsigned long long)(status.position_ms / 1000U),
                (unsigned long long)(status.duration_ms / 1000U));
        else if (status.state == SF_VITA_PLAYER_PAUSED)
            snprintf(status_line, sizeof(status_line), "PAUSED");
        else if (status.state == SF_VITA_PLAYER_ERROR)
            snprintf(status_line, sizeof(status_line), "PLAYBACK ERROR");
        else
            snprintf(status_line, sizeof(status_line), "PLAYBACK FINISHED");
        sf_lua_ui_draw(g_selected_tab, g_selected_card, g_keyboard_index,
            g_language_setup_active, g_content_language_mask, g_language_selected,
            status_line, 0,
            "", NULL, 0, g_player_title, 1, NULL, 0, NULL, NULL, NULL);
        return;
    }

#ifdef SF_ENABLE_FFMPEG_HLS
    if (sf_ffmpeg_player_is_active()) {
        SfFfmpegPlayerStatus network_status;
        char status_line[96];
        sf_ffmpeg_player_draw();
        sf_ffmpeg_player_get_status(&network_status);
        if (network_status.state == SF_FFMPEG_PLAYER_OPENING) {
            sf_text(34, 38, SF_COLOR_TEXT, 0.72f, sf_i18n_translate("CONNECTING TO STREAM..."));
        } else if (network_status.state == SF_FFMPEG_PLAYER_PLAYING) {
            sf_text(34, 38, SF_COLOR_TEXT, 0.72f, sf_i18n_translate("PLAYING"));
        } else if (network_status.state == SF_FFMPEG_PLAYER_PAUSED) {
            sf_text(34, 38, SF_COLOR_TEXT, 0.72f, sf_i18n_translate("PAUSED"));
        } else if (network_status.state == SF_FFMPEG_PLAYER_ENDED) {
            sf_text(34, 38, SF_COLOR_WARNING, 0.72f, sf_i18n_translate("STREAM ENDED"));
        } else if (network_status.state == SF_FFMPEG_PLAYER_ERROR) {
            snprintf(status_line, sizeof(status_line), sf_i18n_translate("STREAM ERROR: %d"), network_status.error_code);
            sf_text(34, 38, SF_COLOR_WARNING, 0.72f, status_line);
        }
        if (g_network_player_title[0] != '\0') {
            sf_text(34, 486, SF_COLOR_TEXT, 0.70f, g_network_player_title);
        }
        if (network_status.is_live) {
            sf_text(840, 486, SF_COLOR_ACCENT, 0.62f,
                sf_i18n_translate("LIVE"));
        } else if (network_status.duration_ms > 0U) {
            char position[32], duration[32];
            sf_format_player_time(network_status.position_ms, position, sizeof(position));
            sf_format_player_time(network_status.duration_ms, duration, sizeof(duration));
            sf_text(34, 508, SF_COLOR_MUTED, 0.56f, position);
            sf_text(880, 508, SF_COLOR_MUTED, 0.56f, duration);
        }
        sf_text(34, 532, SF_COLOR_TEXT, 0.58f,
            sf_i18n_translate("X PAUSE / RESUME  O STOP"));
        return;
    }
#endif

    if (g_search_active) {
        sf_draw_search();
    } else if (g_selected_tab == SF_LOCAL_TAB) {
        sf_draw_local_library();
    } else if (g_selected_tab == SF_PROVIDER_TAB) {
        sf_draw_provider_directory();
    } else if (g_selected_tab == SF_IPTV_TAB) {
        sf_draw_iptv_presets();
    } else if (g_selected_tab == 0) {
        sf_draw_home_placeholder();
    } else if (g_selected_tab == 1 || g_selected_tab == 2 ||
               g_selected_tab == SF_FAVORITES_TAB) {
        if (g_detail_mode) {
            if (g_tv_nav_mode == 1) {
                sf_draw_season_page();
            } else if (g_tv_nav_mode == 2) {
                sf_draw_episode_page();
            } else {
                sf_draw_detail_page();
            }
        } else {
            sf_draw_catalog_page();
        }
    } else {
        sf_draw_placeholder_page();
    }

    if (g_search_active) {
        sf_text(34, 524, SF_COLOR_TEXT, 0.62f,
            sf_i18n_translate("△ CERCA   ○ INDIETRO   □ PULISCI"));
    } else {
        sf_text(34, 500, SF_COLOR_MUTED, 0.60f,
            sf_i18n_translate("◀/▶ SEZIONI   ◎ LINGUA"));
        if ((g_selected_tab == 1 || g_selected_tab == 2 ||
             g_selected_tab == SF_FAVORITES_TAB) && g_detail_mode && g_tv_nav_mode == 1) {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_SEASON_HINT));
        } else if ((g_selected_tab == 1 || g_selected_tab == 2 ||
                    g_selected_tab == SF_FAVORITES_TAB) && g_detail_mode && g_tv_nav_mode == 2) {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_EPISODE_HINT));
        } else if ((g_selected_tab == 1 || g_selected_tab == 2 ||
                    g_selected_tab == SF_FAVORITES_TAB) && g_detail_mode &&
                   g_detail_item.type == SF_MEDIA_TV_SHOW) {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_DETAIL_TV_HINT));
        } else if ((g_selected_tab == 1 || g_selected_tab == 2 ||
                    g_selected_tab == SF_FAVORITES_TAB) && g_detail_mode) {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_DETAIL_MOVIE_HINT));
        } else if (g_selected_tab == 1 || g_selected_tab == 2 ||
                   g_selected_tab == SF_FAVORITES_TAB) {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_CATALOG_HINT));
        } else {
            sf_text(34, 524, SF_COLOR_MUTED, 0.55f, sf_i18n_get(SF_TXT_NAV_HINT));
        }
    }
}


static size_t sf_home_ui_collect_items(char items[12][128], unsigned int *display_selected)
{
    size_t count = 0, total = 0, first = 0, i;
    unsigned int selected = g_selected_card;
    if (display_selected != NULL) *display_selected = 0;

    if (g_search_active) {
        total = g_search_count;
    } else if (g_selected_tab == SF_LOCAL_TAB) {
        total = sf_local_library_count();
    } else if (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode != 4) {
        if (g_provider_nav_mode == 0) total = sf_content_language_visible_count();
        else if (g_provider_nav_mode == 1) {
            for (i = 0; i < sf_provider_registry_count(); ++i) {
                const SfProviderDescriptor *p = sf_provider_registry_get(i);
                if (p != NULL && strcmp(p->language,
                    g_provider_languages[g_provider_language]) == 0) ++total;
            }
        } else if (g_provider_nav_mode == 3) total = g_iptv_channel_count;
        else if (g_provider_nav_mode == 4) total = g_search_count;
        else total = 1;
    } else if (g_selected_tab == SF_IPTV_TAB) {
        total = g_iptv_nav_mode == 0
            ? sf_iptv_visible_preset_count() : g_iptv_channel_count;
    } else if (g_detail_mode && g_tv_nav_mode == 1) {
        total = g_season_count;
        selected = g_selected_season;
    } else if (g_detail_mode && g_tv_nav_mode == 2) {
        total = g_episode_count;
        selected = g_selected_episode;
    } else if (g_detail_mode) {
        total = 1;
        selected = 0;
    } else if (g_selected_tab == 0) {
        total = sf_catalog_count();
    } else {
        total = g_search_count;
    }

    first = selected > 3u ? (size_t)selected - 3u : 0u;
    if (first + 7u > total && total > 7u) first = total - 7u;
    for (i = first; i < total && count < 7u; ++i) {
        const char *label = NULL;
        char fallback[128];
        fallback[0] = '\0';

        if (g_search_active || g_selected_tab == 1 ||
            g_selected_tab == 2 || g_selected_tab == SF_FAVORITES_TAB ||
            (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 4 && !g_detail_mode)) {
            if (i < g_search_count) label = g_search_results[i].title;
        } else if (g_selected_tab == SF_LOCAL_TAB) {
            const SfLocalVideo *video = sf_local_library_get(i);
            if (video != NULL) label = video->title;
        } else if (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode != 4) {
            if (g_provider_nav_mode == 0) {
                static const char *languages[] = {
                    "Italiano", "English", "Espanol", "Francais",
                    "Deutsch", "Polski"
                };
                unsigned int language_index = sf_content_language_visible_index((unsigned int)i);
                if (language_index < SF_PROVIDER_LANGUAGE_COUNT) label = languages[language_index];
            } else if (g_provider_nav_mode == 1) {
                size_t visible = 0, j;
                for (j = 0; j < sf_provider_registry_count(); ++j) {
                    const SfProviderDescriptor *p = sf_provider_registry_get(j);
                    if (p == NULL || strcmp(p->language,
                        g_provider_languages[g_provider_language]) != 0) continue;
                    if (visible++ == i) { label = p->name; break; }
                }
            } else if (g_provider_nav_mode == 3) {
                if (i < g_iptv_channel_count) label = g_iptv_channels[i].name;
            } else if (g_provider_nav_mode == 4) {
                if (i < g_search_count) label = g_search_results[i].title;
            } else {
                const SfProviderDescriptor *p =
                    sf_provider_registry_get(g_provider_selected);
                label = p != NULL ? p->name : "Provider details";
            }
        } else if (g_selected_tab == SF_IPTV_TAB) {
            if (g_iptv_nav_mode == 0) {
                const SfIptvPreset *preset = sf_iptv_visible_preset_get(i);
                if (preset != NULL) label = preset->name;
            } else if (i < g_iptv_channel_count) {
                if (g_iptv_group_mode && g_iptv_channels[i].group[0] != '\0')
                    snprintf(fallback, sizeof(fallback), "[%s] %s",
                        g_iptv_channels[i].group, g_iptv_channels[i].name);
                else
                    snprintf(fallback, sizeof(fallback), "%s", g_iptv_channels[i].name);
                label = fallback;
            }
        } else if (g_detail_mode && g_tv_nav_mode == 1) {
            if (i < g_season_count) {
                snprintf(fallback, sizeof(fallback), "Season %d",
                    g_seasons[i].season_number);
                label = fallback;
            }
        } else if (g_detail_mode && g_tv_nav_mode == 2) {
            if (i < g_episode_count) label = g_episodes[i].name;
        } else if (g_detail_mode) {
            label = g_detail_item.title;
        } else if (g_selected_tab == 0) {
            const SfMediaItem *item = sf_catalog_get(i);
            if (item != NULL) label = item->title;
        } else if (i < g_search_count) {
            label = g_search_results[i].title;
        }

        if (label == NULL || label[0] == '\0') label = "No title available";
        snprintf(items[count], sizeof(items[count]), "%s", label);
        ++count;
    }

    if (display_selected != NULL && selected >= first) {
        *display_selected = (unsigned int)(selected - first);
    }
    return count;
}

void sf_home_draw(void)
{
    char items[12][128];
    const char *item_ptrs[12];
    unsigned int display_selected = 0;
    size_t count, i;

    if (g_player_active) {
        SfVitaPlayerStatus status;
        char status_line[96];
        sf_draw_player_video_only();
        sf_vita_player_get_status(&status);
        if (status.state == SF_VITA_PLAYER_OPENING)
            snprintf(status_line, sizeof(status_line), "OPENING VIDEO...");
        else if (status.state == SF_VITA_PLAYER_PLAYING)
            snprintf(status_line, sizeof(status_line), "PLAYING  %llu / %llu SEC",
                (unsigned long long)(status.position_ms / 1000U),
                (unsigned long long)(status.duration_ms / 1000U));
        else if (status.state == SF_VITA_PLAYER_PAUSED)
            snprintf(status_line, sizeof(status_line), "PAUSED");
        else if (status.state == SF_VITA_PLAYER_ERROR)
            snprintf(status_line, sizeof(status_line), "PLAYBACK ERROR");
        else
            snprintf(status_line, sizeof(status_line), "PLAYBACK FINISHED");
        sf_lua_ui_draw(g_selected_tab, g_selected_card, g_keyboard_index,
            g_language_setup_active, g_content_language_mask, g_language_selected,
            status_line, 0,
            "", NULL, 0, g_player_title, 1, NULL, 0, NULL, NULL, NULL);
        return;
    }

#ifdef SF_ENABLE_FFMPEG_HLS
    if (sf_ffmpeg_player_is_active()) {
        SfFfmpegPlayerStatus status;
        char status_line[112];
        sf_ffmpeg_player_draw();
        sf_ffmpeg_player_get_status(&status);
        if (status.state == SF_FFMPEG_PLAYER_OPENING)
            snprintf(status_line, sizeof(status_line), "CONNECTING TO STREAM...");
        else if (status.state == SF_FFMPEG_PLAYER_PLAYING) {
            if (status.audio_track_count > 1)
                snprintf(status_line, sizeof(status_line), "PLAYING  AUDIO %u/%u",
                    status.selected_audio_track + 1U, status.audio_track_count);
            else
                snprintf(status_line, sizeof(status_line), "PLAYING");
        }
        else if (status.state == SF_FFMPEG_PLAYER_PAUSED)
            snprintf(status_line, sizeof(status_line), "PAUSED");
        else if (status.state == SF_FFMPEG_PLAYER_ERROR)
            snprintf(status_line, sizeof(status_line), "STREAM ERROR %d @ %.28s",
                status.error_code, status.error_stage[0] != 0
                    ? status.error_stage : "unknown stage");
        else
            snprintf(status_line, sizeof(status_line), "STREAM ENDED");
        sf_lua_ui_draw(g_selected_tab, g_selected_card, g_keyboard_index,
            g_language_setup_active, g_content_language_mask, g_language_selected,
            status_line, 0,
            "", NULL, 0, g_network_player_title, 1, NULL, 0, NULL, NULL, status.subtitle_text);
        return;
    }
#endif

    count = sf_home_ui_collect_items(items, &display_selected);
    for (i = 0; i < count; ++i) item_ptrs[i] = items[i];
    if (sf_lua_ui_ready()) {
        const SfMediaItem *ui_media = NULL;
        const SfProviderDescriptor *ui_provider = NULL;
        if (g_detail_mode) {
            ui_media = &g_detail_item;
        } else if (g_search_active || g_selected_tab == 1 || g_selected_tab == 2) {
            if (g_selected_card < g_search_count) ui_media = &g_search_results[g_selected_card];
        } else if (g_selected_tab == SF_FAVORITES_TAB) {
            ui_media = sf_favorites_get(g_selected_card);
        }
        if (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 2) {
            ui_provider = sf_provider_registry_get(g_provider_selected);
        }
        const SfIptvChannel *ui_channel = NULL;
        if ((g_selected_tab == SF_IPTV_TAB && g_iptv_nav_mode != 0) ||
            (g_selected_tab == SF_PROVIDER_TAB && g_provider_nav_mode == 3)) {
            if (g_selected_card < g_iptv_channel_count)
                ui_channel = &g_iptv_channels[g_selected_card];
        }
        sf_lua_ui_draw(g_selected_tab, display_selected, g_keyboard_index,
            g_language_setup_active, g_content_language_mask, g_language_selected,
            g_search_message,
            g_search_active, g_search_query, item_ptrs, count, "", 0,
            ui_media, g_detail_mode, ui_provider, ui_channel, NULL);
    } else {
        vita2d_draw_rectangle(0, 0, SF_SCREEN_W, SF_SCREEN_H, RGBA8(8, 11, 18, 255));
        sf_text(34, 260, SF_COLOR_WARNING, 0.90f,
            "Lua interface unavailable - restart Streamflix NuVita");
    }
}

void sf_home_shutdown(void)
{
    sf_lua_ui_shutdown();
#ifdef SF_ENABLE_FFMPEG_HLS
    sf_ffmpeg_player_stop();
#endif
    while (g_search_running && !g_search_complete) {
        sceKernelDelayThread(10000);
    }
    g_search_running = 0;
    sf_free_list_posters();
    sf_free_detail_poster();

    if (g_font != NULL) {
        vita2d_free_font(g_font);
        g_font = NULL;
    }
    if (g_fallback_font != NULL) {
        vita2d_free_pgf(g_fallback_font);
        g_fallback_font = NULL;
    }
}
