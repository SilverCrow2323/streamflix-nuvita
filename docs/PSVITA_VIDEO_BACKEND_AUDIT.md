# PS Vita video playback backend audit

Audit date: 2026-12-04

This document compares public PS Vita media-player implementations to guide the NuVita IPTV backend. It records architecture and compatibility constraints; it does not copy third-party implementation code.

## Projects inspected

### Vita IPTV — MIT

Repository: https://github.com/emrhky/VitaIPTV

Relevant implementation:
- `src/tsplayer.c`: native transport-stream playback path.
- `src/tsdemux.c`, `src/hls.c`: MPEG-TS and HLS parsing.
- `src/httpio.c`: bounded HTTP range reader used by the SceAvPlayer path.
- `src/player.c`: SceAvPlayer-based playback path for supported file/container sources.

Observed design:
- The live TS path owns the Vita H.264 decoder directly and maintains distinct compressed audio/video queues and decoded-picture slots.
- Network reads, demuxing, decoding, audio output, and picture presentation are coordinated through separate work paths rather than one synchronous packet loop.
- The implementation has explicit receive timeouts, reconnect limits, bounded access-unit sizes, queue packet/byte ceilings, decoder memory plans, and periodic diagnostics.
- HLS master playlists are parsed to select a variant; the project documents MPEG-TS HLS segments and direct MPEG-TS over HTTP as supported.
- The project documents important device limits: H.264 profile/level, reference-frame count, progressive/interlaced behaviour, audio codec support, and unsupported encrypted/fMP4 HLS cases.

Important caution:
- `src/player.c` and `src/tsplayer.c` are different playback paths. The SceAvPlayer HTTP reader should not be mistaken for the complete live HLS/TS decoder pipeline.
- The project itself has compatibility boundaries; “HLS supported” does not mean every HLS profile, segment container, encryption mode, or codec is supported.

### VitaMediaDeck — GPL-3.0-only

Repository: https://github.com/spyro-98/VitaMediaDeck

Relevant implementation:
- `src/network/hls_source.c`: custom HLS resource/segment transport and FFmpeg demux setup.
- `src/media/vita_decoder.c`: common decoder facade over hardware and software decoder backends.
- `src/media/hw_player_screen.c`: hardware-player presentation path.
- `tests/iptv/`: host-side HLS, demux, lifecycle, failure, and UI tests.

Observed design:
- HLS resource fetching is bounded and cancellable, with retry limits, URL validation, explicit resource-count and byte limits, and error propagation.
- The HLS source configures FFmpeg with custom resource open/close callbacks, an interrupt callback, bounded stream discovery, and explicit live-playlist options.
- The decoder facade adapts one stream-factory contract to separate hardware and software implementations.
- The test suite exercises manifest selection, HLS lifecycle, failure paths, playback restart, and panel behaviour.

Licensing:
- VitaMediaDeck is GPL-3.0-only. This audit uses it as architectural reference only; its source must not be copied into NuVita unless the project intentionally adopts compatible licensing.

### Vita-Media-Player — mixed licensing / ReAvPlayer module

Repository: https://github.com/SonicMastr/Vita-Media-Player

Observed design:
- Uses the system SceAvPlayer path with the ReAvPlayer module to enable 1080p output.
- Focuses on local MP4 playback and external SRT subtitles; its README explicitly says MKV is not supported.
- It is useful as a reference for the Vita system-player path, but it is not a full IPTV/HLS implementation.

## NuVita current implementation

Relevant files:
- `src/playback/ffmpeg_player.c`
- `src/net/http_stream.c`
- `src/net/ffmpeg_http.c`
- `src/providers/iptv_parser.c`
- `src/providers/direct_hls.c`

Observed in the current branch:
- The FFmpeg player opens HLS, MPEG-TS, or an auto-probed stream and discovers streams through FFmpeg.
- Video uses the `h264_vita` decoder with `vita_h264_dr=1`; AAC uses `aac_vita`. This is not a generic desktop software H.264 decoder.
- One player worker currently performs packet reads, video decode/frame conversion, and AAC decode/audio output in a sequential loop.
- The app currently does not expose Vita IPTV's full native TS queue/clock/reconnect architecture, nor VitaMediaDeck's separate HLS source/decoder facade.
- The public player path only accepts AAC audio tracks. A stream with H.264 video but MP2/MP3/AC-3 audio may therefore fail or play without sound depending on demux/track selection.
- The current video output converts decoded frames to RGBA for the UI. A direct NV12/YUV-to-GXM path may reduce memory bandwidth and conversion cost, but must be benchmarked before replacing the current path.

## Engineering conclusions for NuVita

1. Do not equate playlist parsing with playback support. Verify the complete chain: M3U entry -> URL and headers -> master manifest -> selected variant -> media playlist -> segment fetch -> demux -> supported H.264/AAC stream -> decoder -> synchronized audio/video output.
2. Keep the current URL/security policy separate from stream parsing. Do not disable TLS verification or allow redirects to silently downgrade HTTPS to HTTP.
3. Add a diagnostic stage and retain the original FFmpeg/Vita error at every failure boundary. A generic numeric error is insufficient to identify whether the failure is playlist, segment transport, demux, codec, decoder memory, or audio output.
4. Add deterministic host fixtures for: direct TS; HLS master + media playlist; relative and absolute segment URLs; redirects; missing segments; malformed manifests; H.264 + AAC; unsupported HEVC; unsupported audio; and timeout/cancel/restart.
5. The next architectural improvement should be a bounded producer/consumer pipeline: network/demux worker -> bounded audio/video packet queues -> decoder worker(s) -> synchronized presentation/audio output. Queue limits must be expressed in both bytes and duration, and all workers must stop cleanly on channel change or app exit.
6. Validate actual Vita hardware before declaring IPTV playback fixed. Host tests cannot prove the hardware decoder, audio device, memory allocation, or Wi-Fi behaviour.

## Sources

- Vita IPTV: https://github.com/emrhky/VitaIPTV
- VitaMediaDeck: https://github.com/spyro-98/VitaMediaDeck
- Vita-Media-Player: https://github.com/SonicMastr/Vita-Media-Player
