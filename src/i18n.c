#include "streamflix/i18n.h"

#include <stddef.h>
#include <string.h>

static SfLanguage g_language = SF_LANG_EN;

static const char *const g_english[SF_TXT_COUNT] = {
    "HOME", "MOVIES", "SERIES", "SEARCH", "FAVORITES", "PROVIDERS",
    "D-PAD NAVIGATE       START EXIT",
    "X TYPE  O BACKSPACE  SQUARE CLEAR  TRIANGLE SEARCH  R MOVIES/TV",
    "D-PAD SELECT  X EPISODES  O BACK",
    "D-PAD BROWSE EPISODES  O SEASONS",
    "O BACK  X SEASONS  SQUARE FAVORITE  START EXIT",
    "O BACK  SQUARE FAVORITE  START EXIT",
    "D-PAD SELECT  X DETAILS  SQUARE GENRE  LEFT/RIGHT PAGE  TRIANGLE REFRESH  START EXIT",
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
    "X INSERISCI  O CANCELLA  QUADRATO PULISCI  TRIANGOLO CERCA  R FILM/TV",
    "CROCETTA SELEZIONA  X EPISODI  O INDIETRO",
    "CROCETTA SCORRI EPISODI  O STAGIONI",
    "O INDIETRO  X STAGIONI  QUADRATO PREFERITO  START ESCI",
    "O INDIETRO  QUADRATO PREFERITO  START ESCI",
    "CROCETTA SELEZIONA  X DETTAGLI  QUADRATO GENERE  SINISTRA/DESTRA PAGINA  TRIANGOLO AGGIORNA  START ESCI",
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


typedef struct {
    const char *english;
    const char *italian;
} SfTranslationPair;

static const SfTranslationPair g_translations[] = {
    {"%u seasons loaded.", "%u stagioni caricate."},
    {"%u episodes loaded.", "%u episodi caricati."},
    {"%u genres loaded. Press SQUARE to cycle filters.", "%u generi caricati. Premi QUADRATO per scorrere i filtri."},
    {"No results found.", "Nessun risultato trovato."},
    {"%u results loaded - page %u.", "%u risultati caricati - pagina %u."},
    {"%u results loaded.", "%u risultati caricati."},
    {"Could not create TMDb worker thread.", "Impossibile creare il thread TMDb."},
    {"Could not start TMDb worker thread.", "Impossibile avviare il thread TMDb."},
    {"Enter a title before searching.", "Inserisci un titolo prima di cercare."},
    {"Searching TMDb... please wait.", "Ricerca su TMDb... attendere."},
    {"Loading TV catalogue...", "Caricamento catalogo serie TV..."},
    {"Loading movie catalogue...", "Caricamento catalogo film..."},
    {"Loading title details...", "Caricamento dettagli del titolo..."},
    {"Loading TV seasons...", "Caricamento stagioni..."},
    {"Loading season episodes...", "Caricamento episodi della stagione..."},
    {"Loading TMDb genres...", "Caricamento generi TMDb..."},
    {"Loading all titles...", "Caricamento di tutti i titoli..."},
    {"Loading genre catalogue...", "Caricamento catalogo per genere..."},
    {"Loading previous catalogue page...", "Caricamento pagina precedente..."},
    {"Loading next catalogue page...", "Caricamento pagina successiva..."},
    {"Refreshing catalogue...", "Aggiornamento catalogo..."},
    {"EXPERIMENTAL", "SPERIMENTALE"},
    {"AVAILABLE", "DISPONIBILE"},
    {"UNSUPPORTED", "NON SUPPORTATO"},
    {"PLANNED", "PIANIFICATO"},
    {"CATALOGUE", "CATALOGO"},
    {"LIVE TV", "TV IN DIRETTA"},
    {"ON DEMAND", "ON DEMAND"},
    {"METADATA", "METADATI"},
    {"DIRECTORY", "DIRECTORY"},
    {"PROVIDER", "PROVIDER"},
    {"Sources identified in the port. PLANNED entries are not operational yet.", "Fonti individuate nel porting. Le voci PIANIFICATE non sono ancora operative."},
    {"HOME", "HOME"},
    {"SEARCH", "RICERCA"},
    {"DETAILS", "DETTAGLI"},
    {"LIVE", "DIRETTA"},
    {"Status changes only after implementation and real provider verification.", "Lo stato cambia solo dopo implementazione e verifica reale del provider."},
    {"CONTINUE WATCHING", "CONTINUA A GUARDARE"},
    {"Your library will appear here when a provider is configured.", "La tua raccolta apparira' qui quando un provider sara' configurato."},
    {"WAITING FOR CONFIGURATION", "IN ATTESA DI CONFIGURAZIONE"},
    {"READY FOR PORTING", "PRONTI PER IL PORTING"},
    {"TMDb catalogue connected: Movies, Series, search and favorites. Playback is in development.", "Catalogo TMDb collegato: Film, Serie, ricerca e preferiti. Riproduzione in sviluppo."},
    {"MOVIES / POPULAR", "FILM / POPOLARI"},
    {"TV SERIES / POPULAR", "SERIE TV / POPOLARI"},
    {"FAVORITES", "PREFERITI"},
    {"ALL", "TUTTI"},
    {"GENRE: %s", "GENERE: %s"},
    {"No favorites yet. Add a title from its details page.", "Nessun preferito. Aggiungi un titolo dalla sua scheda."},
    {"No results. Check the TMDb token or refresh the catalogue.", "Nessun risultato. Controlla il token TMDb o aggiorna il catalogo."},
    {"%02u  %s  (%u)  %u.%u/10", "%02u  %s  (%u)  %u.%u/10"},
    {"No synopsis available.", "Nessuna trama disponibile."},
    {"SEASONS", "STAGIONI"},
    {"SEASON %d  %s  /  %u EPISODES  /  %u", "STAGIONE %d  %s  /  %u EPISODI  /  %u"},
    {"EPISODES", "EPISODI"},
    {"S%02u E%02u  %s  /  %u MIN", "S%02u E%02u  %s  /  %u MIN"},
    {"%s  /  %u  /  %s %u min  /  %u.%u/10", "%s  /  %u  /  %s %u min  /  %u.%u/10"},
    {"TV SERIES", "SERIE TV"},
    {"MOVIE", "FILM"},
    {"RUNTIME", "DURATA"},
    {"OVERVIEW", "TRAMA"},
    {"SQUARE  REMOVE FROM FAVORITES", "QUADRATO  RIMUOVI DAI PREFERITI"},
    {"SQUARE  ADD TO FAVORITES", "QUADRATO  AGGIUNGI AI PREFERITI"},
    {"X  OPEN SEASONS AND EPISODES", "X  APRI STAGIONI ED EPISODI"},
    {"Playback is not connected yet. Press O to return to results.", "La riproduzione non e' ancora collegata. Premi O per tornare ai risultati."},
    {"IN DEVELOPMENT", "IN SVILUPPO"},
    {"This section will be connected to the remote catalogue.", "Questa sezione verra' collegata al catalogo remoto."},
    {"Local favorites persistence is not implemented yet.", "La persistenza locale dei preferiti non e' ancora implementata."},
    {"No feature is shown as active before verification.", "Nessuna funzionalita' viene mostrata come attiva prima della verifica."},
    {"TMDb SEARCH", "RICERCA TMDb"},
    {"TV SERIES  /  R CHANGE MODE", "SERIE TV  /  R CAMBIA MODALITA'"},
    {"MOVIES  /  R CHANGE MODE", "FILM  /  R CAMBIA MODALITA'"},
    {"Type a title...", "Scrivi un titolo..."},
    {"SPACE", "SPAZIO"},
    {"NUVITA  /  HOME", "NUVITA  /  HOME"},
    {"MOVIES", "FILM"},
    {"SERIES", "SERIE"},
    {"PROVIDERS", "PROVIDER"},
    {"LIBRARY", "RACCOLTA"},
    {"LOCAL MP4 LIBRARY", "RACCOLTA MP4 LOCALE"},
    {"No local MP4 files found.", "Nessun file MP4 locale trovato."},
    {"Place compatible MP4 files in ux0:video/ or ux0:data/streamflix-nuvita/videos/.", "Inserisci MP4 compatibili in ux0:video/ oppure ux0:data/streamflix-nuvita/videos/."},
    {"D-PAD SELECT  X PLAY  TRIANGLE RESCAN", "CROCETTA SELEZIONA  X RIPRODUCI  TRIANGOLO SCANSIONA"},
    {"X PAUSE/RESUME  LEFT/RIGHT SEEK  UP/DOWN VOLUME  O STOP", "X PAUSA/RIPRENDI  SINISTRA/DESTRA CERCA  SU/GIU VOLUME  O FERMA"},
    {"OPENING VIDEO...", "APERTURA VIDEO..."},
    {"PLAYBACK FINISHED", "RIPRODUZIONE TERMINATA"},
    {"PLAYBACK ERROR - CHECK MP4 H.264 + AAC", "ERRORE RIPRODUZIONE - VERIFICA MP4 H.264 + AAC"},
    {"VIDEO", "VIDEO"},
    {"SCAN AGAIN", "NUOVA SCANSIONE"},
    {"CHOOSE CONTENT LANGUAGE", "SCEGLI LA LINGUA DEI CONTENUTI"},
    {"CHOOSE PROVIDER", "SCEGLI IL PROVIDER"},
    {"PROVIDER STATUS", "STATO DEL PROVIDER"},
    {"Italiano", "Italiano"},
    {"English", "Inglese"},
    {"Español", "Spagnolo"},
    {"Français", "Francese"},
    {"Deutsch", "Tedesco"},
    {"Polski", "Polacco"},
    {"Español", "Spagnolo"},
    {"Français", "Francese"},
    {"Deutsch", "Tedesco"},
    {"Unclassified", "Non classificati"},
    {"%u PROVIDERS", "%u PROVIDER"},
    {"Languages are based on upstream provider declarations.", "Le lingue dipendono dalle dichiarazioni delle fonti originali."},
    {"UP/DOWN SELECT LANGUAGE  X CONTINUE", "SU/GIU SCEGLI LINGUA  X CONTINUA"},
    {"No provider is registered for this language.", "Nessun provider registrato per questa lingua."},
    {"UP/DOWN SELECT PROVIDER  X DETAILS  O BACK", "SU/GIU SCEGLI PROVIDER  X DETTAGLI  O INDIETRO"},
    {"This source is inventoried, but its Vita adapter is not implemented.", "Questa fonte e' censita, ma l'adapter Vita non e' ancora implementato."},
    {"No fake catalogue is loaded from TMDb.", "Non viene caricato un catalogo fittizio da TMDb."},
    {"O BACK TO PROVIDERS", "O TORNA AI PROVIDER"},
    {"PROVIDER DIRECTORY", "DIRECTORY PROVIDER"},
    {"Sources identified in the port. Planned entries are not operational yet.", "Fonti individuate nel porting. Le voci PLANNED non sono ancora operative."},
    {"Provider status changes only after implementation and real verification.", "Lo stato cambia solo dopo implementazione e verifica reale del provider."},
    {"Continue watching", "CONTINUA A GUARDARE"},
    {"Your library will appear here when a provider is configured.", "La tua raccolta apparira qui quando un provider sara configurato."},
    {"Waiting for configuration", "IN ATTESA DI CONFIGURAZIONE"},
    {"Ready for porting", "PRONTI PER IL PORTING"},
    {"TMDb catalogue connected: Movies, Series, search and favorites. Playback is in development.", "Catalogo TMDb collegato: Film, Serie, ricerca e preferiti. Riproduzione in sviluppo."},
    {"Favorites", "PREFERITI"},
    {"All", "TUTTI"},
    {"No favorites yet. Add a title from its details page.", "Nessun preferito. Aggiungi un titolo dalla sua scheda."},
    {"No results. Check the TMDb token or refresh the catalogue.", "Nessun risultato. Controlla il token TMDb o aggiorna il catalogo."},
    {"No synopsis available.", "Nessuna trama disponibile."},
    {"Seasons", "STAGIONI"},
    {"Episodes", "EPISODI"},
    {"TV series", "SERIE TV"},
    {"Movie", "FILM"},
    {"Overview", "TRAMA"},
    {"SQUARE  REMOVE FROM FAVORITES", "QUADRATO  RIMUOVI DAI PREFERITI"},
    {"SQUARE  ADD TO FAVORITES", "QUADRATO  AGGIUNGI AI PREFERITI"},
    {"X  OPEN SEASONS AND EPISODES", "X  APRI STAGIONI ED EPISODI"},
    {"Playback is not connected yet. Press O to return to results.", "La riproduzione non e ancora collegata. Premi O per tornare ai risultati."},
    {"In development", "IN SVILUPPO"},
    {"This section will be connected to the remote catalogue.", "Questa sezione verra collegata al catalogo remoto."},
    {"Local favorites persistence is not implemented yet.", "La persistenza locale dei preferiti non e ancora implementata."},
    {"No feature is shown as active before verification.", "Nessuna funzionalita viene mostrata come attiva prima della verifica."},
    {"TMDb search", "RICERCA TMDb"},
    {"Type a title...", "Scrivi un titolo..."},
    {"TV SERIES  /  R CHANGE MODE", "SERIE TV  /  R CAMBIA MODALITA"},
    {"MOVIES  /  R CHANGE MODE", "FILM  /  R CAMBIA MODALITA"},
    {"Unable to open local video (0x%08X).", "Impossibile aprire il video locale (0x%08X)."},
    {"Press TRIANGLE to search TMDb.", "Premi TRIANGOLO per cercare su TMDb."},
    {"MOVIES / POPULAR", "FILM / POPOLARI"},
    {"TV SERIES / POPULAR", "SERIE TV / POPOLARI"},
    {"GENRE: %s", "GENERE: %s"},
    {"IPTV", "IPTV"},
    {"IPTV PRESET DIRECTORY", "DIRECTORY PRESET IPTV"},
    {"Public GitHub playlist indexes. Select a preset to inspect it.", "Indici di playlist pubbliche GitHub. Seleziona un preset per consultarne i dettagli."},
    {"SELECTED PLAYLIST", "PLAYLIST SELEZIONATA"},
    {"D-PAD UP/DOWN  X LOAD CHANNELS  /  O BACK", "CROCETTA SU/GIU  X CARICA CANALI  /  O INDIETRO"},
    {"IPTV CHANNEL CATALOGUE", "CATALOGO CANALI IPTV"},
    {"SELECTED CHANNEL", "CANALE SELEZIONATO"},
    {"X PLAY CHANNEL", "X RIPRODUCI CANALE"},
    {"UP/DOWN SELECT CHANNEL  X PLAY  O BACK", "SU/GIU SELEZIONA CANALE  X RIPRODUCI  O INDIETRO"},
    {"Network player is not included in this build.", "Lettore di rete non incluso in questa build."},
    {"CONNECTING TO STREAM...", "CONNESSIONE AL FLUSSO..."},
    {"PLAYING", "IN RIPRODUZIONE"},
    {"PAUSED", "IN PAUSA"},
    {"STREAM ENDED", "FLUSSO TERMINATO"},
    {"STREAM ERROR: %d", "ERRORE FLUSSO: %d"},
    {"X PAUSE / RESUME  O STOP", "X PAUSA / RIPRENDI  O FERMA"},
    {"Unable to start network player (%d)", "Impossibile avviare il lettore di rete (%d)"},
    {"Network player integration is not complete.", "Il lettore di rete non e ancora integrato."},
    {"UP/DOWN SELECT CHANNEL  O BACK TO PLAYLISTS", "SU/GIU SELEZIONA CANALE  O TORNA ALLE PLAYLIST"},
    {"%u channels loaded from GitHub playlist.", "%u canali caricati dalla playlist GitHub."},
    {"Channels %u-%u loaded (page %u). LEFT/RIGHT: change page.", "Canali %u-%u caricati (pagina %u). SINISTRA/DESTRA: cambia pagina."},
    {"Loading channel page...", "Caricamento pagina canali..."},
    {"PROVIDER LIVE CATALOGUE", "CATALOGO LIVE DEL PROVIDER"},
    {"Native playlist catalogue adapter is available for this region.", "L adapter del catalogo playlist nativo e disponibile per questa regione."},
    {"X OPEN LIVE CHANNEL CATALOGUE", "X APRI CATALOGO CANALI LIVE"},
    {"UP/DOWN SELECT CHANNEL  O BACK TO PROVIDER", "SU/GIU SELEZIONA CANALE  O TORNA AL PROVIDER"},
    {"%u channels loaded from provider playlist.", "%u canali caricati dalla playlist del provider."},
    {"Loading provider live catalogue...", "Caricamento catalogo live del provider..."},
    {"Downloading and parsing public playlist...", "Download e analisi della playlist pubblica..."},
    {"All imported Reborn sources are listed; PLANNED is not operational.", "Tutte le fonti Reborn importate sono elencate; PLANNED non significa operativo."},
    {"SELECTED PROVIDER", "PROVIDER SELEZIONATO"},
    {"Capabilities are inventory hints, not enabled features.", "Le capacita sono indicazioni di inventario, non funzioni attive."},
    {"D-PAD UP/DOWN  SELECT SOURCE  /  NATIVE ADAPTERS IN DEVELOPMENT", "CROCETTA SU/GIU  SELEZIONA FONTE  /  ADATTATORI NATIVI IN SVILUPPO"},
    {"EXTRACTORS", "ESTRATTORI"},
    {"EXTRACTOR DIRECTORY", "DIRECTORY ESTRATTORI"},
    {"All upstream server resolvers are inventoried; none is enabled yet.", "Tutti i resolver server upstream sono censiti; nessuno e ancora abilitato."},
    {"SELECTED EXTRACTOR", "ESTRATTORE SELEZIONATO"},
    {"Native resolver requires independent review and testing.", "Il resolver nativo richiede revisione e test indipendenti."},
    {"D-PAD UP/DOWN  SELECT EXTRACTOR  /  NATIVE PORTING IN DEVELOPMENT", "CROCETTA SU/GIU  SELEZIONA ESTRATTORE  /  PORTING NATIVO IN SVILUPPO"},
    {"RESEARCH", "DA ANALIZZARE"},
    {"TV SERIES  /  R CHANGE MODE", "SERIE TV  /  R CAMBIA MODALITA'"},
    {"MOVIES  /  R CHANGE MODE", "FILM  /  R CAMBIA MODALITA'"},
    {"START CLOSE  TRIANGLE SEARCH  R MOVIES/TV  O DELETE LAST  SQUARE CLEAR", "START CHIUDI  TRIANGOLO CERCA  R FILM/TV  O CANCELLA  QUADRATO PULISCI"},
    {"L/R SWITCH SECTIONS  START SEARCH  SELECT LANGUAGE", "L/R CAMBIA SEZIONE  START RICERCA  SELECT LINGUA"}
};

const char *sf_i18n_translate(const char *text)
{
    size_t i;
    if (text == NULL) {
        return "";
    }
    for (i = 0; i < sizeof(g_translations) / sizeof(g_translations[0]); ++i) {
        if (strcmp(text, g_translations[i].english) == 0 ||
            strcmp(text, g_translations[i].italian) == 0) {
            return g_language == SF_LANG_IT
                ? g_translations[i].italian : g_translations[i].english;
        }
    }
    return text;
}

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
    if (id < 0 || id >= SF_TXT_COUNT) {
        return "";
    }
    return g_language == SF_LANG_IT ? g_italian[id] : g_english[id];
}
