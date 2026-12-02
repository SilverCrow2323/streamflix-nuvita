#include <string.h>

#include "streamflix/i18n.h"

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

int main(void)
{
    sf_i18n_init(SF_LANG_EN);
    CHECK(sf_i18n_language() == SF_LANG_EN);
    CHECK(strcmp(sf_i18n_language_code(), "EN") == 0);
    CHECK(strcmp(sf_i18n_get(SF_TXT_HOME), "HOME") == 0);
    sf_i18n_toggle();
    CHECK(sf_i18n_language() == SF_LANG_IT);
    CHECK(strcmp(sf_i18n_language_code(), "IT") == 0);
    CHECK(strcmp(sf_i18n_get(SF_TXT_MOVIES), "FILM") == 0);
    CHECK(strcmp(sf_i18n_translate("CONTINUE WATCHING"), "CONTINUA A GUARDARE") == 0);
    CHECK(strcmp(sf_i18n_translate("No results found."), "Nessun risultato trovato.") == 0);
    CHECK(strcmp(sf_i18n_translate("TV SERIES / POPULAR"), "SERIE TV / POPOLARI") == 0);
    CHECK(strcmp(sf_i18n_translate("GENRE: %s"), "GENERE: %s") == 0);
    CHECK(strcmp(sf_i18n_translate("CHOOSE CONTENT LANGUAGE"), "SCEGLI LA LINGUA DEI CONTENUTI") == 0);
    CHECK(strcmp(sf_i18n_translate("English"), "Inglese") == 0);
    CHECK(strcmp(sf_i18n_translate("Español"), "Spagnolo") == 0);
    CHECK(strcmp(sf_i18n_translate("Français"), "Francese") == 0);
    CHECK(strcmp(sf_i18n_translate("Deutsch"), "Tedesco") == 0);
    CHECK(strcmp(sf_i18n_translate("Polski"), "Polacco") == 0);
    CHECK(strcmp(sf_i18n_translate("O BACK TO PROVIDERS"), "O TORNA AI PROVIDER") == 0);
    CHECK(strcmp(sf_i18n_translate("X PLAY CHANNEL"), "X RIPRODUCI CANALE") == 0);
    CHECK(strcmp(sf_i18n_translate("STREAM ENDED"), "FLUSSO TERMINATO") == 0);
    sf_i18n_set_language(SF_LANG_EN);
    CHECK(strcmp(sf_i18n_translate("CONTINUA A GUARDARE"), "CONTINUE WATCHING") == 0);
    CHECK(strcmp(sf_i18n_translate("unknown"), "unknown") == 0);
    CHECK(strcmp(sf_i18n_translate("SERIE TV / POPOLARI"), "TV SERIES / POPULAR") == 0);
    sf_i18n_set_language((SfLanguage)99);
    CHECK(sf_i18n_language() == SF_LANG_EN);
    CHECK(strcmp(sf_i18n_get((SfTextId)999), "") == 0);
    return 0;
}
