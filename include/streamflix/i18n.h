#ifndef STREAMFLIX_I18N_H
#define STREAMFLIX_I18N_H

typedef enum {
    SF_LANG_EN = 0,
    SF_LANG_IT = 1
} SfLanguage;

typedef int SfTextId;

enum {
    SF_TXT_HOME = 0,
    SF_TXT_MOVIES,
    SF_TXT_SERIES,
    SF_TXT_SEARCH,
    SF_TXT_FAVORITES,
    SF_TXT_PROVIDERS,
    SF_TXT_NAV_HINT,
    SF_TXT_SEARCH_HINT,
    SF_TXT_SEASON_HINT,
    SF_TXT_EPISODE_HINT,
    SF_TXT_DETAIL_TV_HINT,
    SF_TXT_DETAIL_MOVIE_HINT,
    SF_TXT_CATALOG_HINT,
    SF_TXT_LANGUAGE_HINT,
    SF_TXT_SEARCH_PROMPT,
    SF_TXT_SEARCH_READY,
    SF_TXT_SEARCH_CLEARED,
    SF_TXT_SEARCH_MODE_CHANGED,
    SF_TXT_TITLE_DETAILS_LOADED,
    SF_TXT_FAVORITE_ADDED,
    SF_TXT_FAVORITE_REMOVED,
    SF_TXT_FAVORITE_SAVE_FAILED,
    SF_TXT_FAVORITES_LOADED,
    SF_TXT_TOKEN_ERROR,
    SF_TXT_NETWORK_ERROR,
    SF_TXT_PARSE_ERROR,
    SF_TXT_CAPACITY_ERROR,
    SF_TXT_REQUEST_COMPLETE,
    SF_TXT_REQUEST_UNAVAILABLE,
    SF_TXT_COUNT
};

void sf_i18n_init(SfLanguage language);
SfLanguage sf_i18n_load(void);
int sf_i18n_save(void);
void sf_i18n_set_language(SfLanguage language);
void sf_i18n_toggle(void);
SfLanguage sf_i18n_language(void);
const char *sf_i18n_language_code(void);
const char *sf_i18n_get(SfTextId id);
const char *sf_i18n_translate(const char *text);

#endif
