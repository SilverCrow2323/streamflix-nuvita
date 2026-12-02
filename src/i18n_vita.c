#include "streamflix/i18n.h"

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define SF_LANGUAGE_PATH "ux0:data/streamflix-nuvita/language.cfg"

SfLanguage sf_i18n_load(void)
{
    SceUID file;
    char value = 'E';
    int bytes;

    file = sceIoOpen(SF_LANGUAGE_PATH, SCE_O_RDONLY, 0);
    if (file < 0) {
        return SF_LANG_EN;
    }
    bytes = sceIoRead(file, &value, 1);
    sceIoClose(file);

    return bytes == 1 && value == 'I' ? SF_LANG_IT : SF_LANG_EN;
}

int sf_i18n_save(void)
{
    SceUID file;
    char value = sf_i18n_language() == SF_LANG_IT ? 'I' : 'E';
    int bytes;

    sceIoMkdir("ux0:data/streamflix-nuvita", 0777);
    file = sceIoOpen(
        SF_LANGUAGE_PATH,
        SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC,
        0666
    );
    if (file < 0) {
        return (int)file;
    }
    bytes = sceIoWrite(file, &value, 1);
    sceIoClose(file);
    return bytes == 1 ? 0 : -1;
}
