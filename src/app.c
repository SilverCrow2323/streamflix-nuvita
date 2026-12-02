#include <psp2/ctrl.h>

#include "streamflix/app.h"
#include "streamflix/home.h"

void app_init(void)
{
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sf_home_init();
}

void app_update(void)
{
    SceCtrlData pad = {0};

    /* Never pass uninitialized controller state into navigation. */
    if (sceCtrlPeekBufferPositive(0, &pad, 1) < 0) {
        return;
    }
    sf_home_update(&pad);
}

void app_draw(void)
{
    sf_home_draw();
}

void app_shutdown(void)
{
    sf_home_shutdown();
}
