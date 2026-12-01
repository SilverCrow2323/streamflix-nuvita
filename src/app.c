#include <psp2/ctrl.h>
#include <vita2d.h>

#include "streamflix/app.h"

void sf_home_update(const SceCtrlData *pad);
void sf_home_draw(void);
void sf_home_init(void);
void sf_home_shutdown(void);

static SceCtrlData g_previous_pad;

void app_init(void)
{
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sf_home_init();
    g_previous_pad = (SceCtrlData){0};
}

void app_update(void)
{
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(0, &pad, 1);
    sf_home_update(&pad);
    g_previous_pad = pad;
}

void app_draw(void)
{
    (void)g_previous_pad;
    sf_home_draw();
}

void app_shutdown(void)
{
    sf_home_shutdown();
}
