# Playback backend research and integration decision

Last reviewed: 2026-12-02

## Current state

NuVita has metadata, discovery, title details, TV seasons/episodes, favorites and a bounded poster cache. It does **not** yet have a stream resolver, demuxer, video decoder, audio output or playback UI. TMDb is metadata only and never supplies a playable stream.

The native playback boundary is described in include/streamflix/playback.h. It carries a source URL, explicit MP4/HLS protocol, bounded request headers, live/VOD intent and a normalized status record. It is an interface contract, not an implemented player.

## Candidate projects inspected

### VitaIPTV — MIT, strongest integration candidate

Repository: https://github.com/emrhky/VitaIPTV

The upstream README describes a native PS Vita / PS TV player with HLS, MPEG-TS, HTTP-FLV, MKV and MP4, a hardware H.264 path, software audio decoders, subtitles, VOD seeking and resume. It includes a separate HLS playlist parser, TS demuxer, VOD reader, stream probe and player worker. The project states it has been tested on physical Vita hardware.

The code is MIT-licensed. Any copied or adapted portions must retain its copyright and license notice, and third-party notices must be preserved.

**Security blocker:** its current curlio.c explicitly says certificate verification is disabled for its custom mbedTLS HTTPS transport. Encryption without server authentication is not acceptable for NuVita. We must not integrate that transport unchanged. A candidate port must use certificate and hostname verification with a maintained CA bundle, or use a separately verified transport. Redirects must be constrained so credentials cannot leak to another host.

The player is not a drop-in static library: its current CMake builds a complete application, and the player depends on many app modules. The reusable TS/HLS/VOD code must be isolated behind NuVita's playback interface, with its dependencies and threading reviewed before inclusion.

**Re-check against upstream 1.2 source (2026-12-02):** the current `src/curlio.c` still calls `mbedtls_ssl_conf_authmode(&c->conf, MBEDTLS_SSL_VERIFY_NONE)`. It sets the hostname for SNI, but does not load a CA chain or authenticate the peer. The file header explicitly says certificates are not checked. Therefore HTTPS in this upstream implementation is encrypted but vulnerable to active man-in-the-middle attacks. This confirms the security blocker in the actual source, not merely an old note. Its redirect resolver (`hls_resolve`) also needs a separate same-origin/credential-forwarding audit before reuse.

### VitaMediaDeck — GPL-3.0

Repository: https://github.com/spyro-98/VitaMediaDeck

Its current source tree has HLS and DASH source modules, a reusable decoder boundary, bounded network sources, hardware/software decoder paths and extensive playback state handling. Its repository declares GPL-3.0. NuVita's original Android source is Apache-2.0; importing this GPL implementation would impose a materially different licensing decision. It is retained as a technical reference only and will not be copied into the current port.

### vita-sw-video-decoder — GPL-3.0-only

Repository: https://github.com/spyro-98/vita-sw-video-decoder

This is a reusable software H.264 decoder module, but its license is GPL-3.0-only and it is designed around the VitaMediaDeck audio interface. It is not selected for integration under the current licensing direction.

### NetStream — no license declaration found in repository metadata

Repository: https://github.com/GrapheneCt/NetStream

It contains PS Vita streaming/player code and SceAvPlayer integrations. No repository license was declared in the metadata inspected. Without an explicit license, its source cannot be copied or adapted. It remains a behavioral/technical reference only.

## Isolated parser integration (2026-12-02)

NuVita now vendors only the portable MIT-licensed VitaIPTV 1.2 parser modules:

- HLS master/media playlist parsing and variant selection;
- MPEG-TS demuxing into H.264/AAC access units;
- VOD container probing and MP4/Matroska/TS indexing helpers.

They live under `third_party/vitaiptv/`, retain the upstream MIT license, and are compiled into the host-side core test target. Host regression cases cover HLS master/media parsing and basic MP4/TS container detection. The modules are **not yet linked into the Vita application**, and no stream is playable through NuVita at this stage.

The VitaIPTV player worker, decoder integration, playlist/account code and network transport have not been copied. The upstream transport still disables certificate verification. The next integration step is a secure streaming I/O adapter with bounded reads, cancellation, range support and strict redirect policy, followed by a Vita-side demux/decoder worker.

## Selected direction

1. Keep NuVita's player API independent from any third-party implementation.
2. Prototype an adapter using the MIT-licensed VitaIPTV media modules, not its UI, playlist/account features or insecure TLS transport.
3. Separate HLS manifest parsing, segment transport, MPEG-TS demux, H.264 hardware decode and audio output into testable units.
4. Start with authorized, non-DRM HLS MPEG-TS and progressive MP4. Do not claim fMP4 HLS, encrypted HLS, DASH, AC-3, subtitles or seeking until each path is integrated and validated.
5. Keep network credentials out of logs and reject redirects to untrusted hosts.
6. Run host parser/demux tests, then VitaSDK build, then physical-device playback tests with representative authorized streams.

## Required playback milestones

- Secure transport suitable for modern HTTPS endpoints, including certificate-chain and hostname validation.
- HLS master/media playlist parsing, variant selection, segment download, discontinuity handling and live-window refresh.
- MPEG-TS demux and H.264 hardware decoder integration.
- Audio decode/output and A/V clock synchronization.
- Progressive MP4 read/seek path.
- Controller playback screen: play/pause, seek, buffering, track selection, exit and error recovery.
- Subtitle parsing/rendering, resume and playback history after core playback is stable.
- Physical PS Vita validation across Wi-Fi conditions, resolutions, frame rates and stream types.

DRM circumvention and access-control bypasses are out of scope.


## Transport boundary (2026-12-02)

The native HTTP adapter now accepts only absolute HTTPS URLs with a non-empty, syntactically bounded authority. It rejects user-info, whitespace/control characters, malformed DNS labels and invalid ports before creating a Vita HTTP request. TLS certificate, hostname, validity-date and known-CA checks remain enabled in the Vita transport. Host tests exercise the pure URL policy without claiming network or console validation.
