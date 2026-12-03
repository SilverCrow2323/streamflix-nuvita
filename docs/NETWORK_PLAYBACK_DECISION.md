# NuVita Network Playback Engineering Decision

Date: 2026-12-02

## Current hard limit

The standard VPK retains the local `SceAvPlayer` path. An optional FFmpeg-vita build is now also compiled and packaged with a native HTTPS HLS player: playlists and segments use NuVita's verified SceHttp custom I/O, and decoding uses the Vita H.264/AAC hardware decoder paths. The FFmpeg-enabled VPK has passed the VitaSDK CI cross-build, but playback has not yet been validated on a physical console. Remote MP4 playback is not currently claimed.

## Source and license review

The bundled `third_party/vitaiptv` snapshot is MIT-licensed and already supplies:
- HLS master/media playlist parsing, variant and audio-rendition selection;
- MPEG-TS demuxing into H.264 access units and AAC frames;
- MP4/Matroska/TS VOD index readers.

Its original network transport was deliberately not imported because its TLS implementation disables certificate verification. NuVita must use authenticated HTTPS and bounded response handling.

Two useful Vita projects were reviewed as engineering references:
- ViTube demonstrates HLS, hardware video decoding and live/on-demand playback on Vita, but its repository and hardware-decoder dependency are GPL-3.0. Copying or linking that implementation would impose a project-wide copyleft decision. It is not being imported.
- VitaMediaDeck also provides a mature network playback implementation, but the reviewed repository is GPL-3.0. Its source is not being copied into this project.
- FFmpeg-vita is primarily LGPL-2.1-or-later when built without optional GPL components. Its Vita fork adds `h264_vita`, `aac_vita` and `mp3_vita` hardware decoder integrations. The reviewed revision is pinned below.

## Selected implementation direction

Build a NuVita-owned network playback backend around:
1. FFmpeg-vita's LGPL-only codec/demux libraries, with GPL and nonfree components disabled.
2. NuVita's authenticated SceHttp transport, exposed to FFmpeg through bounded custom I/O callbacks. Do not rely on an unreviewed HTTP/TLS stack.
3. FFmpeg HLS demuxing for master/media playlists, variants, segment sequencing, timestamps and live playlist refresh.
4. Vita hardware H.264/AAC decoder paths exposed by FFmpeg-vita, with direct frame presentation to Vita2D.
5. Existing provider/extractor contracts returning normalized stream descriptors; DRM-protected streams and browser-challenge bypasses remain unsupported.

The HLS demuxer validates URL schemes with `avio_find_protocol_name()` before calling custom `io_open`. NuVita therefore carries a small, reproducible patch that recognizes `https://` only when its custom AVIO session is attached. FFmpeg is built with `--disable-network` and only the `file` protocol enabled; all HLS playlists and segments are fetched through verified SceHttp. AES-128/SAMPLE-AES encrypted HLS is explicitly rejected, and DRM streams are unsupported.

The first cross-build exposed four enum/function-pointer type mismatches in FFmpeg 6.0's `libavutil/opt.c` under the Vita GCC toolchain. A small reproducible cast-only patch is maintained in `tools/patch-ffmpeg-vita.py`; it does not change decoder behavior.

Pinned FFmpeg-vita source revision:
`fish47/FFmpeg-vita@3736b0c78da9553b2098dbb0ade0a2e0ddd1753f`

Relevant public API documentation:
- VitaSDK SceVideodec: https://docs.vitasdk.org/group__SceVideoDecUser.html
- VitaSDK SceAudiodec: https://docs.vitasdk.org/group__SceAudiodecUser.html
- FFmpeg-vita hardware decoder notes: https://github.com/fish47/FFmpeg-vita/blob/vita/README-vita.md

## Acceptance gates

- [x] Build the pinned FFmpeg-vita libraries with LGPL-only configuration and archive the complete build configuration (CI run 46995702465).
- [x] Add a Vita HTTPS sequential stream reader with strict HTTPS URL policy, bounded response size, optional validated headers and TLS peer verification inherited from the shared HTTP initializer.
- [x] Track active stream requests and abort them when the user stops playback, including request-setup races.
- [x] Add FFmpeg custom AVIO callbacks for root playlists and nested HLS resources over the verified HTTPS stream reader.
- [x] Follow HTTPS redirects through an explicit redirect callback; cross-origin redirects are blocked whenever Authorization/Cookie credentials are present, and automatic cookie storage is disabled.
- [x] Prevent Authorization/Cookie headers from being forwarded to cross-origin CDN resources; only non-credential headers may cross origins.
- [ ] Add host tests for custom-IO URL validation, range handling, redirect policy and bounded reads.
- [x] Add an HLS compatibility probe that uses custom HTTPS AVIO and accepts only H.264 video plus AAC audio within the Vita decode envelope.
- [x] Implement an asynchronous HLS player using FFmpeg-vita H.264/AAC hardware decoders, SceAudioOut, Vita2D frame presentation and channel-selection controls.
- [x] Add AAC audio-rendition enumeration and user-driven audio-track switching.
- [x] Add WebVTT, MOV_TEXT and SubRip text-subtitle stream enumeration, decoding, selection and Vita2D overlay rendering.
- [x] Add periodic HLS VOD resume saves, resume-on-open and completion cleanup; live streams remain non-seekable and are excluded from resume.
- [x] Add Square/ Triangle audio/subtitle controls and on-screen track status.
- [ ] Verify the new subtitle decoder configuration and FFmpeg-enabled VPK in the current VitaSDK CI run.
- [ ] Validate audio-track switching, subtitle timing, A/V sync and resume behavior on a physical PS Vita.
- [x] Compile and package the NuVita application with `SF_ENABLE_FFMPEG_HLS=ON` in CI run 46995702465.
- [ ] Add a deterministic HLS VOD fixture test covering master selection, media segments, timestamps and end-of-list.
- [ ] Decode a known H.264/AAC sample using the Vita hardware decoder on a physical console.
- [ ] Play a public, non-DRM HLS test stream over verified HTTPS with audio/video synchronization.
- [ ] Test live playlist refresh, network interruption, cancellation and memory bounds.
- [ ] Only after physical-device validation enable provider server playback as operational and change provider status from EXPERIMENTAL to AVAILABLE.

## Explicit non-goals

- No disabling TLS verification.
- No DRM decryption, Widevine/PlayReady/FairPlay bypass, CAPTCHA bypass or browser challenge evasion.
- No claiming that a playlist parser or stream URL is equivalent to successful playback.
- No GPL-3.0 player code imported without an explicit project licensing decision.


## CI build verification (2026-12-03)

- Standard VitaSDK application build: [run 46995702475](https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46995702475), success; artifact `streamflix-nuvita-vita-build`.
- FFmpeg-vita LGPL hardware backend and FFmpeg-enabled NuVita VPK: [run 46995702465](https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46995702465), success; artifact `ffmpeg-vita-lgpl-hardware`.
- The FFmpeg run verified the H.264/AAC Vita decoder configuration, HLS and MPEG-TS demuxers, built the static libraries, and compiled the application with `SF_ENABLE_FFMPEG_HLS=ON`.
- These are build/CI results, not proof of successful playback on physical hardware. The hardware decoder, audio/video synchronization, live refresh, cancellation and recovery still require device tests.


## Player feature integration pass (2026-12-03)

The FFmpeg-enabled HLS player now exposes AAC audio renditions and text subtitle tracks (WebVTT, MOV_TEXT and SubRip). Audio selection cycles through compatible AAC tracks; subtitle selection cycles through supported text tracks and OFF. Text cues are rendered in a bounded overlay above the video. PGS/VobSub bitmap subtitles are not rendered.

HLS VOD resume points use the existing hashed-key resume store, are saved every five seconds and on exit, and are cleared near completion. Live streams are deliberately excluded from seeking and resume. The local SceAvPlayer path retains external SRT/WebVTT sidecars and resume; the public SceAvPlayer API exposes stream information but no manual audio-track selection call, so manual track switching is limited to the FFmpeg backend.

The implementation is submitted in PR #4. A passing VitaSDK build proves compile/link/package compatibility only; physical hardware testing remains required before any provider is marked operational.
