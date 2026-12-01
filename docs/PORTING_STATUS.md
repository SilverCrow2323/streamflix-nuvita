# Porting status

Last updated: 2026-12-01

## Milestone 0 — repository and application shell

- [x] Establish project identity and repository documentation.
- [x] Add VitaSDK/CMake application target.
- [x] Add native application entry point and vita2d lifecycle.
- [x] Add controller-driven home-screen shell.
- [x] Add placeholder catalogue model and UI integration boundary.
- [ ] Run a VitaSDK build in a configured toolchain.
- [ ] Package a VPK with final SFO, icon and LiveArea assets.
- [ ] Validate startup, rendering and input on physical PS Vita.

## Milestone 1 — original-app parity audit

- [ ] Inspect the upstream Streamflix Reborn source tree and record the actual screens, navigation, provider contracts and persistence behavior.
- [ ] Inventory provider implementations and their dependencies.
- [ ] Record original-app assets and identify what can be recreated without copying incompatible assets.
- [ ] Produce a screen-by-screen Vita parity matrix.

## Milestone 2 — catalogue and providers

- [ ] Finalize normalized media and provider interfaces.
- [ ] Implement transport with certificate verification, bounded responses and cancellation.
- [ ] Implement one provider only after confirming its API/markup and access requirements.
- [ ] Add search, detail records and poster cache.
- [ ] Add provider capability/error reporting.

## Milestone 3 — playback

- [ ] Audit VitaMediaDeck, Vita decoder modules and Vita HTTPS APIs.
- [ ] Confirm HLS playlist, variant, segment, byte-range and redirect behavior.
- [ ] Integrate a tested MP4 path, then HLS if the backend supports it.
- [ ] Add player controls, subtitles and resume.
- [ ] Validate on physical hardware with representative streams.

## Known technical risks

- Android/Kotlin UI and ExoPlayer cannot be transplanted directly.
- A Vita UI shell is not evidence that providers or playback work.
- Modern TLS alone does not solve provider scraping, JavaScript challenges, HLS demuxing or codec compatibility.
- HLS is not confirmed by the current public VitaMediaDeck Jellyfin feature set.
- DRM-protected media is out of scope.
- Provider markup and availability can change without notice.

## Verification record

No VitaSDK build or physical-device test has been performed by this milestone. The repository changes are source scaffolding and documentation only.
