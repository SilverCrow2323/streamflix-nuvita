#ifndef STREAMFLIX_HOME_H
#define STREAMFLIX_HOME_H

#include <psp2/ctrl.h>

void sf_home_init(void);
void sf_home_update(const SceCtrlData *pad);
void sf_home_draw(void);
void sf_home_shutdown(void);

#endif
