# Changelog

## 0.2.0 — 2026-12-02 — development build

### Added
- English and Italian UI with persistent language selection (SELECT), including locale-aware TMDb metadata.
- Italian project guide in README.it.md.
- Local MP4 library scanning in ux0:video/ and ux0:data/streamflix-nuvita/videos/.
- First SceAvPlayer backend with aligned frame-memory callbacks, NV12-to-RGBA upload, audio worker, pause/resume, seek, volume and stop.
- Controller-driven local library and playback screens.
- Automated ELF padding adjustment before Vita SELF/VPK packaging.

### Validation
- Host core and localization tests pass in the recorded successful build.
- VitaSDK cross-build and VPK packaging succeeded on an earlier revision containing the first local playback integration.
- The 0.2.0 VPK must pass its exact-revision CI build and physical PS Vita playback validation before being treated as a final stable release.
