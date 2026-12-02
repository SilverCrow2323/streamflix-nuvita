# Changelog

## Unreleased — local playback and bilingual UI

### Added
- English and Italian UI with persistent language selection (SELECT).
- Italian project guide in README.it.md.
- Local MP4 library scanning in ux0:video/ and ux0:data/streamflix-nuvita/videos/.
- First SceAvPlayer backend with aligned frame-memory callbacks, NV12-to-RGBA upload, audio worker, pause/resume, seek, volume and stop.
- Controller-driven local library and playback screens.
- Automated ELF padding adjustment before Vita SELF/VPK packaging.

### Validation
- Host core and localization tests pass in the recorded successful build.
- VitaSDK cross-build and VPK packaging succeeded on an earlier revision containing the first local playback integration.
- The newest code revision still requires its own CI result and physical PS Vita playback validation.
