# StreamingCommunity native port — current scope

The Android source defines StreamingCommunity search as `GET /{language}/search?q={query}&page={page}&lang={language}` and archive pagination as `GET /api/archive?lang={language}&offset={(page-1)*60}&type=movie|tv`. Search responses expose a `data` array; archive responses expose a `titles` array. The native parser maps `id`, `slug`, `name`, `type`, `last_air_date`, `score`, and the `images[]` entry whose type is `poster`.

## Implemented in Vita C

- Bounded JSON parsing for search, archive, title details, seasons and episode payloads.
- Provider IDs distinguish Italian and English instances.
- Movie / TV-show typing, year, rating, title and poster URL mapping.
- HTTPS GET wrappers for search, movies and TV shows.
- Query URL encoding, language allow-list, hostname validation and page/offset bounds.
- Host-side parser tests for search, archive, details, seasons, episodes, malformed hostnames and output-capacity handling.

## Not yet implemented

- Home/Inertia slider parsing and genre navigation.
- Season and episode HTTP requests and navigation (their payload parsers exist, but the live request flow is not yet wired).
- Iframe discovery, Vixcloud / Vixsrc resolution and stream headers.
- Redirect/domain rotation and the Android app's SSL fallback behaviour.
- Wiring these functions into the interactive provider selector and catalog UI.

The native implementation intentionally does not disable TLS verification or reproduce the Android `trustAll` fallback. The provider registry remains `PLANNED` until the missing flows are implemented and verified on-device. The default upstream host in the Android source is `streamingunity.fun`; pass a currently valid hostname explicitly rather than assuming it will remain stable.

## Inertia bootstrap and live details

The Vita adapter includes a bounded HTML `#app[data-page]` parser that decodes the HTML entities used by the upstream page and extracts the Inertia JSON payload and `version`. The details request path implements the upstream Retrofit-style Inertia handshake:

- bootstrap version from `GET /{language}/`
- request `GET /{language}/titles/{id}?lang={language}`
- send `X-Inertia: true`, `X-Inertia-Version`, `X-Requested-With: XMLHttpRequest`, `Accept: application/json, text/plain, */*`, `Referer`, and the language cookie
- if the server responds with HTTP 409 (Inertia version mismatch), refresh the bootstrap page and retry once

Public API: `sf_sc_get_details(domain, language, media_id, item)`.

The request continues to use the Vita HTTP layer with TLS verification enabled. This does not use the Android source's unsafe SSL fallback. The implementation is committed; host tests and Vita compilation must pass, and the live endpoint still requires on-device verification before the provider registry should advertise full detail support.
