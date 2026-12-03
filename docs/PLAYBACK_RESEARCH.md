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

### Aniwatch Vita — MIT, practical local-player reference

Repository: https://github.com/sadports102/aniwatch-vita

The source-level audit is recorded in [ANIWATCH_AUDIT.md](ANIWATCH_AUDIT.md). The inspected public `main` snapshot (2026-11-21, release V0.1.0) is a local-file player: `player_open` passes a filesystem path to `sceAvPlayerAddSource`. It documents MP4/H.264 up to 960×544 and AAC, and implements custom AVPlayer memory callbacks, a separate `sceAudioOut` worker, seek/volume controls, per-episode progress, resume, intro/outro markers and next-episode UX.

This is a valuable implementation reference for NuVita's **first local MP4 playback milestone**, especially AVPlayer lifecycle, memory allocation, audio worker and persistent progress. Its 150 KB monolithic `main.c` should not be imported wholesale; NuVita should implement these patterns as separate modules behind `playback.h`.

The inspected source's online feature is metadata search through a project-operated Cloudflare Worker (Kitsu/TMDb), not an online episode stream resolver. A 2026-11-30 community/developer update describes a later online MP4 streaming WIP, but that code is absent from the audited public branch and release. We will reassess it only after the implementation is published and its transport/security boundary can be reviewed.

Aniwatch uses libcurl with a bundled CA file and sets `NET_INSECURE 0`, but also enables automatic redirects. NuVita will retain its stricter no-automatic-redirect policy. Its MIT license permits study/adaptation subject to preserving notices; no source code has been copied from Aniwatch.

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
2. Implement and validate a local MP4 player first, using Aniwatch's MIT-licensed AVPlayer/audio-worker design as a reference, not importing its monolithic UI or storage system.
3. Prototype a secure streaming I/O adapter using the isolated MIT-licensed VitaIPTV media modules, not its UI, playlist/account features or insecure TLS transport.
4. Separate HLS manifest parsing, segment transport, MPEG-TS demux, H.264 hardware decode and audio output into testable units.
5. Then add authorized, non-DRM HLS MPEG-TS and progressive HTTP MP4. Do not claim fMP4 HLS, encrypted HLS, DASH, AC-3, subtitles or seeking until each path is integrated and validated.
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

## Local video frame bridge (2026-12-02)

The first reusable rendering primitive is now separated from VitaSDK and the UI:
`src/playback/yuv.c` converts semiplanar 8-bit 4:2:0 frames (NV12 or NV21) into packed RGBA8888. It accepts explicit source pitch, aligned luma-plane height and destination pitch, so the AVPlayer adapter can handle padded frame buffers without assuming tightly packed rows. The conversion uses the BT.601 limited-range matrix and is covered by host regression tests for black/white/gray samples, both chroma byte orders and invalid buffer geometry.

Aniwatch's inspected implementation uses a 16-byte aligned luma pitch and 16-row aligned luma height for its AVPlayer frame layout. Those are upstream implementation observations, not a guarantee for every Vita firmware/codec combination. The NuVita adapter must verify actual frame dimensions/stride on device before selecting those values. RGBA conversion is an initial compatibility bridge; performance profiling will determine whether a GXM YUV shader is needed to avoid CPU conversion at higher resolutions.

## First local playback integration (2026-12-02)

The first Vita-side player path is now connected to the application:

- Local MP4 discovery scans `ux0:video/` and `ux0:data/streamflix-nuvita/videos/`, including nested directories (bounded depth and 64 entries).
- `src/playback/vita_player.c` owns the SceAvPlayer lifecycle, memory replacement callbacks, CDRAM frame allocation with a main-memory fallback, an audio-output worker, pause/resume, seeking and volume.
- Video frames are interpreted as aligned NV12, converted to RGBA8888 and uploaded to a Vita2D texture. The initial target is deliberately capped at 960x544, matching the public Aniwatch Vita compatibility notes.
- The player screen is controller-driven: Cross pause/resume, left/right seek by 10 seconds, up/down volume, Circle stop and return to the local library.
- The local library is intentionally independent of TMDb. TMDb metadata is not treated as a playable source.

This is an initial implementation, not a hardware-verified player. The exact AVPlayer frame layout, audio timing, MP4 codec profile, repeated open/close stability and real playback performance must still be checked on a physical Vita. No remote streaming, subtitle rendering, audio-track selection, playback history or resume persistence is claimed. Until hardware checks pass, treat this backend as a development path only.
