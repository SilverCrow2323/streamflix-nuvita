# VitaIPTV parser snapshot

- Upstream: https://github.com/emrhky/VitaIPTV
- Reviewed version: 1.2.0 (README/CMake metadata)
- Snapshot date: 2026-12-02
- License: MIT (full text retained in LICENSE)
- Scope imported: HLS manifest parser, MPEG-TS demuxer and VOD container/index parser only.

The modules are kept isolated under this directory. They are not yet wired into the Vita executable. Host tests exercise HLS master/media parsing and basic MP4/TS container detection.

Not imported:
- VitaIPTV UI, playlist and account management;
- player worker, decoder/audio code and stream resolver;
- custom socket/HTTP/TLS transport;
- bundled mbedTLS and FFmpeg binaries or archives.

The upstream `src/curlio.c` explicitly sets `MBEDTLS_SSL_VERIFY_NONE`; its HTTPS transport does not authenticate peer certificates. It must not be copied into NuVita unchanged. NuVita requires authenticated TLS and redirect/credential policy before any network stream reader is enabled.

Any later adaptation must preserve the MIT notice and separately review every additional upstream dependency and license.
