# Provider-to-player integration

## Shared stream contract

Provider adapters must return a normalized `SfStream` from `include/streamflix/media.h`. The presentation layer must not parse provider pages or infer stream protocols.

The FFmpeg-vita backend exposes `sf_ffmpeg_player_open_stream(const SfStream *)`. It validates the descriptor and currently accepts **HLS only**. URLs are passed through NuVita's HTTPS URL policy and SceHttp TLS verification; provider headers are copied into bounded host-owned buffers. Credentials are not forwarded across origins by the HTTP bridge.

The IPTV and regional Pluto playlist flows now construct this same `SfStream` contract and use the shared player entry point. This removes the old special-case raw URL call.

## Supported playback paths

- Local MP4: SceAvPlayer; device codec/profile compatibility still requires hardware validation.
- Network HLS, direct MPEG-TS and auto-probed direct media: optional FFmpeg-vita backend, H.264 video and AAC audio decode path, bounded custom HTTP I/O. HTTPS is verified; direct IPTV may use HTTP where a playlist requires it. Cross-build success does not equal hardware playback validation.
- Remote MP4: not enabled; current custom HTTP I/O is sequential/non-seekable and the FFmpeg build does not expose a verified remote MP4 path.
- DASH, DRM, encrypted HLS and browser-challenge streams: unsupported.

## Provider integration status

- IPTV-Org and IPTV Spain are wired directly to the provider browser through native preset-backed entries: Italy, Spain (Spanish-language), English-language, News, Sports, Documentary, Movies, Kids and Music. Each entry downloads its corresponding public M3U playlist. The player accepts direct HLS (.m3u8), MPEG-TS (.ts) and auto-probed extensionless media URLs over HTTPS or HTTP; HTTPS is verified, while HTTP is limited to the explicit media-stream path. DASH (.mpd) and M3U playlist documents are not playback streams.
- Regional Pluto playlist mappings can provide channel URLs to the HLS player when the third-party playlist is reachable and contains compatible HLS streams; these remain EXPERIMENTAL until independently verified.
- The 71 Reborn provider descriptors and 111 extractor descriptors are an inventory, not 71 working Vita adapters or 111 working resolvers.
- StreamingCommunity IT/EN have an experimental native search/details/seasons/episode and Vixcloud resolver path. The default domain follows the bundled Reborn provider source; domain availability, redirects, catalogue responses and playback are not hardware-verified. Keep the provider EXPERIMENTAL until an authorized source and physical Vita test pass.
- Other on-demand providers remain PLANNED until individually implemented and tested. A provider adapter must not be marked AVAILABLE because its name exists in the registry.
- User-supplied streams and playlists are supported only within the declared protocol, TLS and codec limits.

## Device acceptance

Before enabling any provider as AVAILABLE, verify its real catalogue and server flow, stream descriptor, supported HLS codecs, TLS/redirect behavior, audio/video sync, stop/cancel, network loss and memory bounds on a physical Vita. Use content the user is authorized to access. Never bypass DRM, CAPTCHA, authentication or access controls.
