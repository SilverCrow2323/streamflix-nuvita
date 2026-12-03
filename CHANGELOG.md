# Changelog

## 0.2.1 — 2026-12-03 — player completion candidate

### Player
- Added network HLS VOD resume persistence with periodic saves and completion cleanup; live streams do not save resume points.
- Added selectable AAC audio renditions for the FFmpeg HLS backend.
- Added selectable WebVTT, MOV_TEXT and SubRip text subtitle streams with on-screen rendering and an OFF state.
- Added Square/ Triangle track controls and on-screen track status.
- Enabled LGPL FFmpeg text subtitle decoders in the pinned Vita build.
- Retained local SceAvPlayer playback, sidecar SRT/WebVTT subtitles, volume, seek and local resume.
- Documented the public SceAvPlayer limitation: its exposed API does not provide manual audio-track selection.

### Validation
- VitaSDK CI is required for both standard and FFmpeg-enabled VPK builds on this branch.
- Physical PS Vita testing is still required for H.264/AAC decoder behavior, audio/video synchronization, subtitle timing, track switching, Wi-Fi interruptions and repeated playback/exit cycles.
- No DRM, encrypted HLS, bitmap subtitles (PGS/VobSub), or unsupported codecs are claimed.


## 0.2.0 — 2026-12-02 — development build

### Added
- English and Italian UI with persistent language selection (SELECT), including locale-aware TMDb metadata.
- Italian project guide in README.it.md.
- Local MP4 library scanning in ux0:video/ and ux0:data/streamflix-nuvita/videos/.
- First SceAvPlayer backend with aligned frame-memory callbacks, NV12-to-RGBA upload, audio worker, pause/resume, seek, volume and stop.
- Controller-driven local library and playback screens.
- Automated ELF padding adjustment before Vita SELF/VPK packaging.

### Reborn and IPTV development additions
- Provider navigation now follows language → provider → status/catalogue; the standalone Extractors tab was removed.
- Added audited Italian, English, Spanish, French and German language groups; unknown provider languages remain unclassified.
- Added bounded M3U parsing and verified-HTTPS remote IPTV preset loading, including channel metadata and up to 256 visible entries per playlist.
- Connected seven regional Pluto TV playlist catalogues (IT/US/ES/FR/DE/MX/AR) to the Providers flow as EXPERIMENTAL adapters. These are third-party playlist mappings; stream playback is not yet available.
- Added a bounded SceHttp sequential stream reader, origin-safe FFmpeg custom AVIO and HLS codec probe.
- Added an initial asynchronous HLS player using FFmpeg-vita H.264/AAC hardware decoder paths, SceAudioOut and Vita2D presentation; channel selection can launch it in FFmpeg-enabled builds. Its FFmpeg-enabled build and physical playback are still unverified, so it remains experimental.

### Validation
- Host core and localization tests pass in the recorded successful build.
- Exact-revision host core/localization tests, VitaSDK cross-build, automatic ELF padding, SELF/VPK packaging and artifact upload passed on commit `2d2ac6e` (Actions run 46957723149).
- Physical PS Vita validation of the 0.2.0 VPK, including MP4 playback, audio, pause/seek, language persistence and font readability, remains outstanding.


- Latest regular VitaSDK build for the 256-channel IPTV catalogue passed host core tests and cross-compilation on commit `cf5a977bb3ffdbf8f638b3f565f3de71d2c61adb` (Actions run 46981066942). Artifact ID: `15659219176`.
- The VPK is a development build, not a final streaming release. Network HLS playback and physical PS Vita validation remain outstanding.
