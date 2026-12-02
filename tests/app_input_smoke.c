#include <assert.h>

#include <psp2/ctrl.h>

#include "streamflix/app.h"

static int g_peek_result;
static unsigned int g_buttons;
static int g_home_init_calls;
static int g_home_update_calls;
static int g_home_draw_calls;
static int g_home_shutdown_calls;
static unsigned int g_last_buttons;
static int g_sampling_mode;

int sceCtrlSetSamplingMode(int mode)
{
    g_sampling_mode = mode;
    return 0;
}

int sceCtrlPeekBufferPositive(int port, SceCtrlData *data, int count)
{
    assert(port == 0);
    assert(count == 1);
    if (g_peek_result >= 0) {
        data->buttons = g_buttons;
    }
    return g_peek_result;
}

void sf_home_init(void)
{
    ++g_home_init_calls;
}

void sf_home_update(const SceCtrlData *pad)
{
    ++g_home_update_calls;
    g_last_buttons = pad->buttons;
}

void sf_home_draw(void)
{
    ++g_home_draw_calls;
}

void sf_home_shutdown(void)
{
    ++g_home_shutdown_calls;
}

int main(void)
{
    g_peek_result = -1;
    app_init();
    assert(g_sampling_mode == SCE_CTRL_MODE_ANALOG);
    assert(g_home_init_calls == 1);

    app_update();
    assert(g_home_update_calls == 0);

    g_peek_result = 0;
    g_buttons = 0x1234u;
    app_update();
    assert(g_home_update_calls == 1);
    assert(g_last_buttons == 0x1234u);

    app_draw();
    app_shutdown();
    assert(g_home_draw_calls == 1);
    assert(g_home_shutdown_calls == 1);
    return 0;
}
