#include <psp2/kernel/processmgr.h>
#include <vita2d.h>

#include "streamflix/app.h"

int main(void)
{
    vita2d_init();
    app_init();

    while (!app_should_exit()) {
        app_update();

        vita2d_start_drawing();
        vita2d_clear_screen();
        app_draw();
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }

    app_shutdown();
    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
