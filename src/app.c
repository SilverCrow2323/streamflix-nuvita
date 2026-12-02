#include <psp2/ctrl.h>
#include <psp2/sysmodule.h>

#include "streamflix/app.h"
#include "streamflix/home.h"
#include "streamflix/favorites.h"
#include "streamflix/tmdb.h"
#include "streamflix/i18n.h"

static int g_should_exit;

void app_init(void)
{
    g_should_exit = 0;
    sf_i18n_init(sf_i18n_load());
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceSysmoduleLoadModule(SCE_SYSMODULE_PGF);
    sf_favorites_load();
    sf_home_init();
}

void app_update(void)
{
    SceCtrlData pad;

    sceCtrlPeekBufferPositive(0, &pad, 1);
    if ((pad.buttons & SCE_CTRL_START) != 0) {
        g_should_exit = 1;
    }
    sf_home_update(&pad);
}

int app_should_exit(void)
{
    return g_should_exit;
}

void app_draw(void)
{
    sf_home_draw();
}

void app_shutdown(void)
{
    sf_home_shutdown();
    sf_tmdb_shutdown();
    sceSysmoduleUnloadModule(SCE_SYSMODULE_PGF);
}
