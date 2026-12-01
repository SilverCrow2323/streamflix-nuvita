#include <stdio.h>
#include <string.h>

#include <psp2/ctrl.h>
#include <psp2/kernel/threadmgr.h>
#include <vita2d.h>

#include "streamflix/app.h"
#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"
#include "streamflix/tmdb.h"

#define SF_SCREEN_W 960
#define SF_SCREEN_H 544
#define SF_COLOR_BG       RGBA8(9, 12, 20, 255)
#define SF_COLOR_PANEL    RGBA8(19, 26, 39, 255)
#define SF_COLOR_PANEL_2  RGBA8(27, 37, 54, 255)
#define SF_COLOR_ACCENT   RGBA8(235, 67, 87, 255)
#define SF_COLOR_TEXT     RGBA8(239, 243, 249, 255)
#define SF_COLOR_MUTED    RGBA8(139, 154, 174, 255)
#define SF_COLOR_WARNING  RGBA8(242, 183, 72, 255)

static vita2d_pgf *g_font;
static unsigned int g_selected_tab;
static unsigned int g_selected_card;

static const char *g_tabs[] = {
    "HOME", "FILM", "SERIE", "RICERCA", "PREFERITI", "PROVIDER"
};

#define SF_TAB_COUNT (sizeof(g_tabs) / sizeof(g_tabs[0]))
#define SF_SEARCH_TAB 3
#define SF_PROVIDER_TAB 5
#define SF_SEARCH_QUERY_MAX 64
#define SF_SEARCH_RESULT_MAX 12

static const char g_search_keys[4][10] = {
    { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J' },
    { 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T' },
    { 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3' },
    { '4', '5', '6', '7', '8', '9', '-', '_', ' ', '.' }
};

static char g_search_query[SF_SEARCH_QUERY_MAX];
static SfMediaItem g_search_results[SF_SEARCH_RESULT_MAX];
static size_t g_search_count;
static unsigned int g_keyboard_index;
static int g_search_tv;
static SfProviderResult g_search_result = SF_PROVIDER_ERR_NOT_IMPLEMENTED;
static SceUID g_search_thread = -1;
static volatile int g_search_complete;
static int g_search_running;
static char g_search_message[112] = "Enter a title, then press TRIANGLE to search.";

static size_t sf_current_list_count(void)
{
    return g_selected_tab == SF_PROVIDER_TAB
        ? sf_provider_registry_count()
        : sf_catalog_count();
}

void sf_home_init(void)
{
    g_font = vita2d_load_default_pgf();
    g_selected_tab = 0;
    g_selected_card = 0;
    g_search_query[0] = '\0';
    g_search_count = 0;
    g_keyboard_index = 0;
    g_search_thread = -1;
    g_search_complete = 0;
    g_search_running = 0;
    g_search_tv = 0;
    snprintf(g_search_message, sizeof(g_search_message),
        "Enter a title, then press TRIANGLE to search.");
}

static void sf_search_clear_results(void)
{
    memset(g_search_results, 0, sizeof(g_search_results));
    g_search_count = 0;
    g_search_result = SF_PROVIDER_ERR_NOT_IMPLEMENTED;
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
        "Press TRIANGLE to search TMDb.");
}

static void sf_search_backspace(void)
{
    size_t length = strlen(g_search_query);

    if (length > 0) {
        g_search_query[length - 1] = '\0';
        sf_search_clear_results();
        snprintf(g_search_message, sizeof(g_search_message),
            "Press TRIANGLE to search TMDb.");
    }
}

static const char *sf_search_error_text(SfProviderResult result)
{
    switch (result) {
    case SF_PROVIDER_ERR_UNAUTHORIZED:
        return "TMDb token missing or rejected. See docs/TMDB_SETUP.md.";
    case SF_PROVIDER_ERR_NETWORK:
        return "Network or HTTPS error. Check Wi-Fi and Vita certificates.";
    case SF_PROVIDER_ERR_PARSE:
        return "TMDb returned data that could not be parsed.";
    case SF_PROVIDER_ERR_CAPACITY:
        return "Result buffer is full. Narrow the search.";
    case SF_PROVIDER_OK:
        return "Search complete.";
    default:
        return "Search is not available.";
    }
}

static int sf_search_worker(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    if (g_search_tv) {
        g_search_result = sf_tmdb_search_tv(
            g_search_query, 1, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
    } else {
        g_search_result = sf_tmdb_search_movies(
            g_search_query, 1, g_search_results,
            SF_SEARCH_RESULT_MAX, &g_search_count
        );
    }

    g_search_complete = 1;
    return sceKernelExitDeleteThread(0);
}

static void sf_search_poll(void)
{
    if (!g_search_running || !g_search_complete) {
        return;
    }

    g_search_running = 0;
    g_search_thread = -1;

    if (g_search_result == SF_PROVIDER_OK && g_search_count == 0) {
        snprintf(g_search_message, sizeof(g_search_message),
            "No results found.");
    } else {
        snprintf(g_search_message, sizeof(g_search_message), "%s",
            sf_search_error_text(g_search_result));
    }
}

static void sf_search_execute(void)
{
    int result;

    if (g_search_running) {
        return;
    }
    if (g_search_query[0] == '\0') {
        snprintf(g_search_message, sizeof(g_search_message),
            "Enter a title before searching.");
        return;
    }

    sf_search_clear_results();
    g_search_result = SF_PROVIDER_ERR_NETWORK;
    g_search_complete = 0;
    g_search_running = 1;
    snprintf(g_search_message, sizeof(g_search_message),
        "Searching TMDb... please wait.");

    g_search_thread = sceKernelCreateThread(
        "sf_tmdb_search",
        sf_search_worker,
        0x10000100,
        0x10000,
        0,
        0,
        NULL
    );
    if (g_search_thread < 0) {
        g_search_running = 0;
        snprintf(g_search_message, sizeof(g_search_message),
            "Could not create search worker thread.");
        return;
    }

    result = sceKernelStartThread(g_search_thread, 0, NULL);
    if (result < 0) {
        sceKernelDeleteThread(g_search_thread);
        g_search_thread = -1;
        g_search_running = 0;
        snprintf(g_search_message, sizeof(g_search_message),
            "Could not start search worker thread.");
    }
}

void sf_home_update(const SceCtrlData *pad)
{
    static unsigned int previous_buttons;
    unsigned int pressed;

    if (pad == NULL) {
        return;
    }

    sf_search_poll();
    if (g_search_running) {
        return;
    }

    pressed = pad->buttons & ~previous_buttons;
    previous_buttons = pad->buttons;

    if (g_selected_tab == SF_SEARCH_TAB) {
        if ((pressed & SCE_CTRL_L2) && g_selected_tab > 0) {
            g_selected_tab--;
            g_selected_card = 0;
            return;
        }
        if ((pressed & SCE_CTRL_R2) && g_selected_tab + 1 < SF_TAB_COUNT) {
            g_selected_tab++;
            g_selected_card = 0;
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
                "Search text cleared.");
        }
        if (pressed & SCE_CTRL_L1) {
            g_search_tv = !g_search_tv;
            sf_search_clear_results();
            snprintf(g_search_message, sizeof(g_search_message),
                "Search mode changed. Press TRIANGLE to search.");
        }
        if (pressed & SCE_CTRL_TRIANGLE) {
            sf_search_execute();
        }
        return;
    }

    if ((pressed & SCE_CTRL_LEFT) && g_selected_tab > 0) {
        g_selected_tab--;
        g_selected_card = 0;
    }
    if ((pressed & SCE_CTRL_RIGHT) && g_selected_tab + 1 < SF_TAB_COUNT) {
        g_selected_tab++;
        g_selected_card = 0;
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
    if (g_font != NULL && value != NULL) {
        vita2d_pgf_draw_text(g_font, x, y, color, size, value);
    }
}

static const char *sf_provider_status_name(SfProviderStatus status)
{
    switch (status) {
    case SF_PROVIDER_EXPERIMENTAL: return "EXPERIMENTAL";
    case SF_PROVIDER_AVAILABLE: return "AVAILABLE";
    case SF_PROVIDER_UNSUPPORTED: return "UNSUPPORTED";
    case SF_PROVIDER_PLANNED:
    default: return "PLANNED";
    }
}

static const char *sf_provider_kind_name(SfProviderKind kind)
{
    switch (kind) {
    case SF_PROVIDER_CATALOGUE: return "CATALOGUE";
    case SF_PROVIDER_LIVE_TV: return "LIVE TV";
    case SF_PROVIDER_ON_DEMAND: return "ON DEMAND";
    case SF_PROVIDER_METADATA:
    default: return "METADATA";
    }
}

static void sf_draw_provider_directory(void)
{
    size_t count = sf_provider_registry_count();

    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, "DIRECTORY PROVIDER");
    sf_text(34, 184, SF_COLOR_MUTED, 0.68f,
        "Fonti individuate nel porting. Le voci PLANNED non sono ancora operative.");

    for (size_t i = 0; i < count; ++i) {
        const SfProviderDescriptor *provider = sf_provider_registry_get(i);
        float x = 34.0f + (float)i * 448.0f;
        unsigned int panel = (i == g_selected_card)
            ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL;

        if (provider == NULL) {
            continue;
        }

        vita2d_draw_rectangle(x, 210, 420, 220, panel);
        vita2d_draw_rectangle(x, 210, 420, 4,
            (i == g_selected_card) ? SF_COLOR_ACCENT : SF_COLOR_PANEL_2);

        sf_text(x + 18, 252, SF_COLOR_TEXT, 0.92f, provider->name);
        sf_text(x + 18, 284, SF_COLOR_WARNING, 0.68f,
            sf_provider_status_name(provider->status));
        sf_text(x + 18, 316, SF_COLOR_MUTED, 0.64f,
            sf_provider_kind_name(provider->kind));
        sf_text(x + 18, 346, SF_COLOR_MUTED, 0.64f, provider->language);

        if ((provider->capabilities & SF_PROVIDER_CAP_HOME) != 0) {
            sf_text(x + 18, 382, SF_COLOR_TEXT, 0.58f, "HOME");
        }
        if ((provider->capabilities & SF_PROVIDER_CAP_SEARCH) != 0) {
            sf_text(x + 88, 382, SF_COLOR_TEXT, 0.58f, "SEARCH");
        }
        if ((provider->capabilities & SF_PROVIDER_CAP_DETAILS) != 0) {
            sf_text(x + 178, 382, SF_COLOR_TEXT, 0.58f, "DETAILS");
        }
        if ((provider->capabilities & SF_PROVIDER_CAP_LIVE) != 0) {
            sf_text(x + 278, 382, SF_COLOR_TEXT, 0.58f, "LIVE");
        }
    }

    vita2d_draw_rectangle(34, 458, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 492, SF_COLOR_MUTED, 0.62f,
        "Lo stato cambia solo dopo implementazione e verifica reale del provider.");
}

static void sf_draw_home_placeholder(void)
{
    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, "CONTINUA A GUARDARE");
    sf_text(34, 184, SF_COLOR_MUTED, 0.68f,
        "La tua raccolta apparira qui quando un provider sara configurato.");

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
                "IN ATTESA DI CONFIGURAZIONE");
        }
    }

    vita2d_draw_rectangle(34, 350, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 390, SF_COLOR_TEXT, 0.95f, "PRONTI PER IL PORTING");
    sf_text(34, 420, SF_COLOR_MUTED, 0.72f,
        "UI nativa inizializzata. Provider, catalogo remoto e player sono i prossimi moduli.");
}

static void sf_draw_placeholder_page(void)
{
    const char *title = "IN SVILUPPO";
    const char *description = "Questa sezione verra collegata al catalogo remoto.";

    if (g_selected_tab == 1) {
        title = "FILM";
        description = "La navigazione per categorie e i dettagli dei film sono in lavorazione.";
    } else if (g_selected_tab == 2) {
        title = "SERIE TV";
        description = "Serie, stagioni ed episodi verranno collegati al catalogo TMDb.";
    } else if (g_selected_tab == 4) {
        title = "PREFERITI";
        description = "La persistenza locale dei preferiti non e ancora implementata.";
    }

    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, title);
    vita2d_draw_rectangle(34, 188, 892, 174, SF_COLOR_PANEL);
    sf_text(58, 240, SF_COLOR_MUTED, 0.78f, description);
    sf_text(58, 282, SF_COLOR_WARNING, 0.68f,
        "Nessuna funzionalita viene mostrata come attiva prima della verifica.");
}

static void sf_draw_search(void)
{
    char line[160];

    sf_text(34, 155, SF_COLOR_TEXT, 1.02f, "RICERCA TMDb");
    sf_text(34, 181, SF_COLOR_MUTED, 0.62f,
        g_search_tv ? "SERIE TV  /  L1 CAMBIA MODALITA" :
                      "FILM  /  L1 CAMBIA MODALITA");

    vita2d_draw_rectangle(34, 195, 892, 38, SF_COLOR_PANEL);
    sf_text(48, 221, SF_COLOR_TEXT, 0.78f,
        g_search_query[0] != '\0' ? g_search_query : "Scrivi un titolo...");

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
                sf_text(x + 15, y + 21, SF_COLOR_TEXT, 0.55f, "SPACE");
            } else {
                sf_text(x + 29, y + 21, SF_COLOR_TEXT, 0.70f, label);
            }
        }
    }
}

void sf_home_draw(void)
{
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, SF_SCREEN_H, SF_COLOR_BG);
    vita2d_draw_rectangle(0, 0, SF_SCREEN_W, 76, SF_COLOR_PANEL);
    sf_text(34, 48, SF_COLOR_ACCENT, 1.35f, "STREAMFLIX");
    sf_text(230, 46, SF_COLOR_MUTED, 0.72f, "NUVITA  /  HOME");

    for (unsigned int i = 0; i < SF_TAB_COUNT; ++i) {
        float x = 34.0f + (float)i * 142.0f;
        unsigned int color = (i == g_selected_tab)
            ? SF_COLOR_ACCENT : SF_COLOR_MUTED;

        sf_text(x, 105, color, 0.78f, g_tabs[i]);
        if (i == g_selected_tab) {
            vita2d_draw_rectangle(x, 116, 92, 3, SF_COLOR_ACCENT);
        }
    }

    if (g_selected_tab == SF_PROVIDER_TAB) {
        sf_draw_provider_directory();
    } else if (g_selected_tab == SF_SEARCH_TAB) {
        sf_draw_search();
    } else if (g_selected_tab == 0) {
        sf_draw_home_placeholder();
    } else {
        sf_draw_placeholder_page();
    }

    if (g_selected_tab == SF_SEARCH_TAB) {
        sf_text(34, 524, SF_COLOR_MUTED, 0.55f,
            "X INSERISCI  O BACKSPACE  QUADRATO PULISCI  TRIANGOLO CERCA  L1 FILM/TV  L2/R2 TAB");
    } else {
        sf_text(34, 524, SF_COLOR_MUTED, 0.55f,
            "D-PAD NAVIGA       START ESCI");
    }
}

void sf_home_shutdown(void)
{
    while (g_search_running && !g_search_complete) {
        sceKernelDelayThread(10000);
    }
    g_search_running = 0;

    if (g_font != NULL) {
        vita2d_free_pgf(g_font);
        g_font = NULL;
    }
}
