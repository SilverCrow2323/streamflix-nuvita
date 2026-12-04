# StreamingCommunity native port — current scope

The bundled Android provider is the compatibility reference. It declares `streamingunity.fun` as its default host and uses the following routes:

- Search: `/{language}/search?q={query}&page={page}&lang={language}` (JSON `data` array).
- Archive pagination: `/api/archive?lang={language}&offset={(page-1)*60}&type=movie|tv` (JSON `titles`NaN`/{language}/titles/{id}?lang={language}` using the Inertia version handshake.
- Season episodes: `/{language}/titles/{id}/season-{number}?lang={language}` using the Inertia version handshake.
- Server discovery: `/{language}/iframe/{id}?language={language}` followed by a Vixcloud iframe and its HLS playlist.

## Implemented in Vita C

- Bounded JSON parsing for search, archive, title details, seasons and episode payloads.
- Provider IDs distinguish Italian and English instances.
- Movie / TV-show typing, year, rating, title and poster URL mapping.
- Search and archive URL construction, query encoding, language allow-list, hostname validation and page/offset bounds.
- Inertia bootstrap parser and version-aware detail/episode requests with a bounded retry on version mismatch.
- Iframe discovery and a native Vixcloud token/playlist resolver with User-Agent, Referer, language and cookie headers.
- Host-side fixtures for search, archive, details, seasons, episodes, Inertia bootstrap and malformed input.

## Known limits — do not advertise as stable

- The adapter remains `EXPERIMENTAL` and has not been validated against a live, authorized source on physical Vita hardware.
- The default hostname follows the bundled Android source, but domain availability and redirects are not guaranteed. It is not a permanent or independently verified endpoint.
- Home sliders, full genre navigation, Vixsrc, automatic domain rotation and the Android app's unsafe SSL fallback are not ported.
- TLS verification remains enabled. No certificate bypass or access-control workaround is implemented.
- HLS playback is limited by the Vita decoder path and the codecs currently built into FFmpeg-vita.

The native adapter must remain visibly experimental until an authorized source passes host tests, network integration tests and a physical Vita playback test. Do not silently substitute third-party mirror domains when the configured host is unavailable.
