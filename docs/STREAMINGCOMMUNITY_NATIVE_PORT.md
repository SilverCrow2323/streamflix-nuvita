# StreamingCommunity native port — current scope

The Android source defines StreamingCommunity search as `GET /{language}/search?q={query}&page={page}&lang={language}` and archive pagination as `GET /api/archive?lang={language}&offset={(page-1)*60}&type=movie|tv`. Search responses expose a `data` array; archive responses expose a `titles` array. The native parser maps `id`, `slug`, `name`, `type`, `last_air_date`, `score`, and the `images[]` entry whose type is `poster`.

## Implemented in Vita C

- Bounded JSON parsing for search and archive payloads.
- Provider IDs distinguish Italian and English instances.
- Movie / TV-show typing, year, rating, title and poster URL mapping.
- HTTPS GET wrappers for search, movies and TV shows.
- Query URL encoding, language allow-list, hostname validation and page/offset bounds.
- Host-side parser tests for normal results, archive results, malformed hostnames and output-capacity handling.

## Not yet implemented

- Home/Inertia slider parsing and genre navigation.
- Details, seasons and episode requests.
- Iframe discovery, Vixcloud / Vixsrc resolution and stream headers.
- Redirect/domain rotation and the Android app's SSL fallback behaviour.
- Wiring these functions into the interactive provider selector and catalog UI.

The native implementation intentionally does not disable TLS verification or reproduce the Android `trustAll` fallback. The provider registry remains `PLANNED` until the missing flows are implemented and verified on-device. The default upstream host in the Android source is `streamingunity.fun`; pass a currently valid hostname explicitly rather than assuming it will remain stable.
