#ifndef STREAMFLIX_TEST_PSP2_CTRL_H
#define STREAMFLIX_TEST_PSP2_CTRL_H

typedef struct {
    unsigned int buttons;
} SceCtrlData;

#define SCE_CTRL_MODE_ANALOG 1

int sceCtrlSetSamplingMode(int mode);
int sceCtrlPeekBufferPositive(int port, SceCtrlData *data, int count);

#endif
