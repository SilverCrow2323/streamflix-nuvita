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
    /*
     * START is the in-app search key. Quit only on the explicit
     * START + SELECT chord so normal navigation never terminates the app.
     */
    if ((pad.buttons & (SCE_CTRL_START | SCE_CTRL_SELECT)) ==
        (SCE_CTRL_START | SCE_CTRL_SELECT)) {
        g_should_exit = 1;
        return;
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
