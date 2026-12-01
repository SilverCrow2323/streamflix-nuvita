#include <psp2/ctrl.h>
#include <vita2d.h>

#include "streamflix/app.h"
#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"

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
#define SF_PROVIDER_TAB 5

static size_t sf_current_list_count(void)
{
    return g_selected_tab == SF_PROVIDER_TAB
        ? sf_provider_registry_count()
        : sf_catalog_count();
}

void sf_home_init(void)
{
    g_font = vita2d_pgf_open_default();
    g_selected_tab = 0;
    g_selected_card = 0;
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
    } else {
        sf_draw_home_placeholder();
    }

    sf_text(34, 524, SF_COLOR_MUTED, 0.55f,
        "D-PAD  NAVIGA       X  SELEZIONA       O  INDIETRO");
}

void sf_home_shutdown(void)
{
    if (g_font != NULL) {
        vita2d_pgf_close(g_font);
        g_font = NULL;
    }
}
