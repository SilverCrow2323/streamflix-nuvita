#include "streamflix/i18n.h"

static SfLanguage g_language = SF_LANG_EN;

static const char *const g_english[SF_TXT_COUNT] = {
    "HOME", "MOVIES", "SERIES", "SEARCH", "FAVORITES", "PROVIDERS",
    "D-PAD NAVIGATE       START EXIT",
    "X TYPE  O BACKSPACE  SQUARE CLEAR  TRIANGLE SEARCH  L1 MOVIES/TV  L2/R2 TABS",
    "D-PAD SELECT  X EPISODES  O BACK",
    "D-PAD BROWSE EPISODES  O SEASONS",
    "O BACK  X SEASONS  SQUARE FAVORITE  START EXIT",
    "O BACK  SQUARE FAVORITE  START EXIT",
    "D-PAD SELECT  X DETAILS  SQUARE GENRE  L1/R1 PAGE  TRIANGLE REFRESH  START EXIT",
    "SELECT: SWITCH LANGUAGE",
    "Enter a title, then press TRIANGLE to search.",
    "Press TRIANGLE to search TMDb.",
    "Search text cleared.",
    "Search mode changed. Press TRIANGLE to search.",
    "Title details loaded.",
    "Added to favorites.",
    "Removed from favorites.",
    "Could not save favorites.",
    "%u favorites loaded.",
    "TMDb token missing or rejected. See docs/TMDB_SETUP.md.",
    "Network or HTTPS error. Check Wi-Fi and Vita certificates.",
    "TMDb returned data that could not be parsed.",
    "Result buffer is full. Narrow the search.",
    "Request complete.",
    "Request is not available."
};

static const char *const g_italian[SF_TXT_COUNT] = {
    "HOME", "FILM", "SERIE", "RICERCA", "PREFERITI", "PROVIDER",
    "CROCETTA NAVIGA       START ESCI",
    "X INSERISCI  O CANCELLA  QUADRATO PULISCI  TRIANGOLO CERCA  L1 FILM/TV  L2/R2 SCHEDE",
    "CROCETTA SELEZIONA  X EPISODI  O INDIETRO",
    "CROCETTA SCORRI EPISODI  O STAGIONI",
    "O INDIETRO  X STAGIONI  QUADRATO PREFERITO  START ESCI",
    "O INDIETRO  QUADRATO PREFERITO  START ESCI",
    "CROCETTA SELEZIONA  X DETTAGLI  QUADRATO GENERE  L1/R1 PAGINA  TRIANGOLO AGGIORNA  START ESCI",
    "SELECT: CAMBIA LINGUA",
    "Inserisci un titolo, poi premi TRIANGOLO per cercare.",
    "Premi TRIANGOLO per cercare su TMDb.",
    "Testo di ricerca cancellato.",
    "Modalita' di ricerca cambiata. Premi TRIANGOLO per cercare.",
    "Dettagli del titolo caricati.",
    "Aggiunto ai preferiti.",
    "Rimosso dai preferiti.",
    "Impossibile salvare i preferiti.",
    "%u preferiti caricati.",
    "Token TMDb assente o rifiutato. Consulta docs/TMDB_SETUP.md.",
    "Errore di rete o HTTPS. Controlla Wi-Fi e certificati Vita.",
    "Impossibile interpretare la risposta di TMDb.",
    "Elenco pieno. Restringi la ricerca.",
    "Richiesta completata.",
    "Richiesta non disponibile."
};

void sf_i18n_init(SfLanguage language)
{
    sf_i18n_set_language(language);
}

void sf_i18n_set_language(SfLanguage language)
{
    g_language = language == SF_LANG_IT ? SF_LANG_IT : SF_LANG_EN;
}

void sf_i18n_toggle(void)
{
    g_language = g_language == SF_LANG_EN ? SF_LANG_IT : SF_LANG_EN;
}

SfLanguage sf_i18n_language(void)
{
    return g_language;
}

const char *sf_i18n_language_code(void)
{
    return g_language == SF_LANG_IT ? "IT" : "EN";
}

const char *sf_i18n_get(SfTextId id)
{
    if ((unsigned int)id >= (unsigned int)SF_TXT_COUNT) {
        return "";
    }
    return g_language == SF_LANG_IT ? g_italian[id] : g_english[id];
}
