# Streamflix NuVita

[English](README.md) · [Italiano](README.it.md)

**Adattamento nativo di Streamflix Reborn per PlayStation Vita.**

Streamflix NuVita è un'applicazione PS Vita sviluppata da zero in C/VitaSDK, con interfaccia Vita2D e navigazione tramite controller.

## Stato del progetto

L'app include ricerca e cataloghi TMDb per film e serie, dettagli, stagioni/episodi, locandine, preferiti e paginazione. I filtri per genere sono accessibili con QUADRATO. La ricerca è separata dai tab: START apre o chiude una schermata dedicata da qualsiasi sezione. La sezione Provider propone la scelta della lingua (italiano, inglese, spagnolo, francese, tedesco e fonti non classificate) e poi il provider; gli adapter di catalogo sono ancora da portare.

L'interfaccia supporta **italiano e inglese** (italiano al primo avvio): premi SELECT per cambiare lingua. La scelta viene salvata in `ux0:data/streamflix-nuvita/language.cfg` e determina anche la lingua dei metadati TMDb.

È integrata una libreria video locale che cerca file MP4 in:

- `ux0:video/`
- `ux0:data/streamflix-nuvita/videos/`

La scansione include le sottocartelle. Il player locale usa SceAvPlayer e offre pausa/ripresa, ricerca di 10 secondi, volume, ripresa persistente e sottotitoli esterni SRT/WebVTT con nome uguale al video. La selezione manuale delle tracce audio non è esposta dall'API pubblica di SceAvPlayer.

Una versione VPK precedente è stata installata e avviata correttamente su una PS Vita fisica. Il font Outfit è incluso nel pacchetto, con fallback PGF. La ricerca TMDb è accessibile con START in una schermata dedicata, senza occupare un tab. L1/R1 sono riservati esclusivamente al cambio delle sette sezioni; L2/R2 cambiano pagina nei cataloghi Film/Serie. La sezione IPTV scarica le playlist pubbliche iptv-org tramite HTTPS verificato, ne analizza canali, gruppi, loghi, URL e header opzionali e mostra fino a 256 canali per playlist. La build FFmpeg-vita include il player HLS HTTPS con decoder hardware H.264/AAC, SceAudioOut e presentazione Vita2D. Supporta tracce audio AAC selezionabili, sottotitoli testuali WebVTT/MOV_TEXT/SubRip selezionabili, volume, pausa, ricerca VOD e ripresa persistente dei contenuti on-demand. I canali live restano non ricercabili e non salvano una posizione di ripresa. Sono supportati solo flussi compatibili, non DRM e non cifrati. La build FFmpeg e quella standard devono superare la CI aggiornata; la prova su PS Vita fisica resta obbligatoria per confermare sincronizzazione, stabilità e compatibilità dei provider. Le varianti regionali Pluto TV (IT/US/ES/FR/DE/MX/AR) caricano i rispettivi cataloghi M3U di terze parti nella sezione Provider e restano SPERIMENTALI. Gli adapter VOD degli altri provider e la risoluzione dei server/estrattori sono ancora incompleti.

## Navigazione dell'interfaccia

| Tasto | Funzione |
| --- | --- |
| L1 / R1 | Sezione precedente / successiva (unici tasti per cambiare tab) |
| START | Apri / chiudi ricerca |
| D-pad + X | Naviga la tastiera di ricerca e inserisci caratteri |
| Cerchio | Cancella l'ultimo carattere nella ricerca |
| Quadrato | Pulisci la ricerca; nei cataloghi apre i filtri di genere |
| Triangolo | Esegui la ricerca |
| L2 | Cambia ricerca Film / TV; nei cataloghi L2/R2 cambiano pagina |
| SELECT | Cambia lingua |
| Quadrato (solo HLS) | Passa alla traccia audio AAC successiva |
| Triangolo (solo HLS) | Passa alla traccia sottotitoli successiva / OFF |

## Controlli del player

| Tasto | Funzione |
| --- | --- |
| X | Pausa / riprendi |
| Sinistra / destra | Avanti o indietro di 10 secondi |
| Su / giù | Volume |
| Cerchio | Ferma e torna alla libreria |
| SELECT | Cambia lingua |

## Configurazione TMDb

Il client richiede il TMDb API Read Access Token in:

```
ux0:data/streamflix-nuvita/tmdb.token
```

Non inserire mai il token nel repository. La documentazione completa è in [docs/TMDB_SETUP.md](docs/TMDB_SETUP.md).

La connessione nativa verifica certificato, hostname, validità e CA note; i redirect automatici sono disabilitati. Non viene usato HTTP non sicuro come fallback.

## Build

### Test host

```bash
sudo apt install build-essential cmake libjansson-dev
cmake -S . -B build-tests -DSF_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

### PS Vita

```bash
export VITASDK=/percorso/del/vitasdk
export PATH="$VITASDK/bin:$PATH"
bash tools/build-jansson-vita.sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build --parallel
```

Il VPK viene generato in `build/streamflix_nuvita.vpk`.

## Architettura e sicurezza

- C e VitaSDK per l'applicazione nativa.
- Vita2D per l'interfaccia e le texture.
- SceHttp/SceSsl per le richieste HTTPS.
- Jansson per il parsing JSON.
- SceAvPlayer per la riproduzione locale; FFmpeg-vita opzionale per HLS su HTTPS non DRM.
- TMDb fornisce metadati, non flussi video.
- Pluto TV Italia è ancora in fase di ricerca e non è un provider operativo.

NuVita non implementa aggiramento DRM o bypass dei controlli di accesso. I flussi protetti o non supportati devono essere segnalati come tali.

## Documentazione

- [Stato del porting](docs/PORTING_STATUS.md)
- [Architettura della riproduzione di rete](docs/NETWORK_PLAYBACK_DECISION.md)
- [Requisiti release](docs/RELEASE_READINESS.md)
- [Ricerca playback](docs/PLAYBACK_RESEARCH.md)
- [Audit Aniwatch Vita](docs/ANIWATCH_AUDIT.md)
- [Setup TMDb](docs/TMDB_SETUP.md)
- [Tipografia](docs/TYPOGRAPHY.md)
- [Cronologia modifiche](CHANGELOG.md)