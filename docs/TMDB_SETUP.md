# TMDb setup

NuVita uses TMDb for metadata and discovery only. TMDb does not provide the video streams used by the player.

## Create an API Read Access Token

1. Sign in to your account at https://www.themoviedb.org/.
2. Open account Settings and the API section.
3. Request an API key for developer use and accept TMDb's terms.
4. Copy the API Read Access Token.

NuVita sends this token as an HTTP Bearer token. Treat it as a password.

## Install the token on the Vita

Using VitaShell's file manager or FTP:

1. Create ux0:data/streamflix-nuvita/ if it does not exist.
2. Create a plain-text file named tmdb.token in that directory.
3. Paste only the API Read Access Token into the file. A trailing newline is fine.

The resulting path must be:

    ux0:data/streamflix-nuvita/tmdb.token

Do not put the token in source code, README files, screenshots, issue reports or Git commits. NuVita does not print it to logs.

## Current API surface

The native client provides:

- sf_tmdb_search_movies(query, page, ...)
- sf_tmdb_search_tv(query, page, ...)

Search requests use TMDb API v3, Italian metadata (it-IT), exclude adult results and clamp page numbers to the supported local range. The parser maps IDs, titles, overviews, poster paths, release/first-air years and ratings into bounded native records.

The Film and Series tabs load TMDb discovery lists sorted by popularity. Use UP/DOWN to select a title, CROSS to open its details, SQUARE to add or remove it from Favorites, TRIANGLE to refresh the list and CIRCLE to return from details. Favorites are saved locally (up to 64 titles) and do not require a TMDb request to browse. The first page contains up to 20 results; the screen shows six rows at a time.

The Search tab is connected to movie and TV search. Use the controller keyboard: CROSS inserts a character, CIRCLE deletes the last character, SQUARE clears the query, TRIANGLE starts the search, L1 switches between movies and TV, and L2/R2 changes tabs. Requests run on a worker thread so the interface remains responsive.

## HTTPS behavior

NuVita uses Vita's native SceHttp/SceSsl stack. It explicitly enables server certificate, hostname, validity-period and known-CA checks. Automatic redirects are disabled so an Authorization header cannot be forwarded to a redirected host. The response body is bounded to 128 KiB.

If HTTPS fails on the console, check the device's firmware certificate store and network configuration. NuVita deliberately does not disable certificate validation or fall back to plain HTTP.

## Host tests

The TMDb JSON parser is covered by host-side tests. The actual HTTPS request, token-file flow and on-screen result behavior still require validation on a physical Vita connected to the network. The Search screen shows up to three matching results. Film/Series lists and detail pages download poster JPEGs into a fixed four-slot cache (three list thumbnails plus one detail poster), keeping storage bounded. The detail view displays metadata, synopsis and poster. On a TV detail page, CROSS opens seasons; UP/DOWN selects a season, CROSS loads its episodes and CIRCLE navigates back. Episode rows currently show number, title and runtime; they are not playable yet. Genre/category navigation, pagination, full artwork browsing and playback remain future work.
