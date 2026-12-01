#include <psp2/ctrl.h>
#include <vita2d.h>

#include "streamflix/app.h"
#include "streamflix/catalog.h"

#define SF_SCREEN_W 960
#define SF_SCREEN_H 544
#define SF_COLOR_BG       RGBA8(9, 12, 20, 255)
#define SF_COLOR_PANEL    RGBA8(19, 26, 39, 255)
#define SF_COLOR_PANEL_2  RGBA8(27, 37, 54, 255)
#define SF_COLOR_ACCENT   RGBA8(235, 67, 87, 255)
#define SF_COLOR_TEXT     RGBA8(239, 243, 249, 255)
#define SF_COLOR_MUTED    RGBA8(139, 154, 174, 255)

static vita2d_pgf *g_font;
static unsigned int g_selected_tab;
static unsigned int g_selected_card;

static const char *g_tabs[] = {
    "HOME", "FILM", "SERIE", "RICERCA", "PREFERITI"
};

#define SF_TAB_COUNT (sizeof(g_tabs) / sizeof(g_tabs[0]))

void sf_home_init(void)
{
    g_font = vita2d_pgf_open_default();
    g_selected_tab = 0;
    g_selected_card = 0;
}

void sf_home_update(const SceCtrlData *pad)
{
    static unsigned int previous_buttons;
    unsigned int pressed = pad->buttons & ~previous_buttons;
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
    if ((pressed & SCE_CTRL_DOWN) && g_selected_card + 1 < sf_catalog_count()) {
        g_selected_card++;
    }
}

static void sf_text(float x, float y, unsigned int color, float size, const char *value)
{
    if (g_font != NULL && value != NULL) {
        vita2d_pgf_draw_text(g_font, x, y, color, size, value);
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
        unsigned int color = (i == g_selected_tab) ? SF_COLOR_ACCENT : SF_COLOR_MUTED;
        sf_text(x, 105, color, 0.82f, g_tabs[i]);
        if (i == g_selected_tab) {
            vita2d_draw_rectangle(x, 116, 92, 3, SF_COLOR_ACCENT);
        }
    }

    sf_text(34, 160, SF_COLOR_TEXT, 1.05f, "CONTINUA A GUARDARE");
    sf_text(34, 184, SF_COLOR_MUTED, 0.68f, "La tua raccolta apparira qui quando un provider sara configurato.");

    for (unsigned int i = 0; i < 3; ++i) {
        float x = 34.0f + (float)i * 294.0f;
        unsigned int bg = (i == g_selected_card) ? SF_COLOR_PANEL_2 : SF_COLOR_PANEL;
        vita2d_draw_rectangle(x, 205, 270, 116, bg);
        vita2d_draw_rectangle(x, 205, 270, 4, (i == g_selected_card) ? SF_COLOR_ACCENT : SF_COLOR_PANEL_2);

        const SfMediaItem *item = sf_catalog_get(i);
        if (item != NULL) {
            sf_text(x + 16, 252, SF_COLOR_TEXT, 0.76f, item->title);
            sf_text(x + 16, 286, SF_COLOR_MUTED, 0.62f, "IN ATTESA DI CONFIGURAZIONE");
        }
    }

    vita2d_draw_rectangle(34, 350, 892, 1, SF_COLOR_PANEL_2);
    sf_text(34, 390, SF_COLOR_TEXT, 0.95f, "PRONTI PER IL PORTING");
    sf_text(34, 420, SF_COLOR_MUTED, 0.72f, "UI nativa inizializzata. Provider, catalogo remoto e player sono i prossimi moduli.");
    sf_text(34, 492, SF_COLOR_MUTED, 0.65f, "D-PAD  Naviga       X  Seleziona       O  Indietro");
    sf_text(34, 524, SF_COLOR_MUTED, 0.55f, "MILESTONE 0  |  APPLICATION SHELL");
}

void sf_home_shutdown(void)
{
    if (g_font != NULL) {
        vita2d_pgf_close(g_font);
        g_font = NULL;
    }
}
