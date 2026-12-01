# Streamflix NuVita — Project Definition

## Purpose

Streamflix NuVita is a native PlayStation Vita adaptation of Streamflix Reborn. The Android project under streamflix-reborn-android/ is a behavioral/source reference only; it is not linked into the Vita executable.

## Scope and boundaries

- Recreate the browsing information architecture: home, categories, search, movie/TV details, seasons, episodes, provider selection, favorites and viewing history.
- Keep provider adapters independent from UI, catalogue state, transport and playback.
- Use only content sources the user is authorized to access.
- Do not implement DRM circumvention, credential theft or access-control bypasses.
- Do not claim a provider, stream format or playback feature is available until the native adapter and physical-device behavior are verified.
- Keep credentials, cookies and transient tokens out of committed configuration and logs.
- The imported Android snapshot is reference material, not a build dependency or a source of copied Android runtime components.

## Target

- Platform: native PS Vita / VitaSDK.
- Native executable: ELF/SELF through the VitaSDK toolchain.
- Intended package: VPK with title ID STFN00001 and application version 00.01 as currently declared in CMakeLists.txt.
- Firmware range: to be established by device testing; no broad firmware compatibility is currently claimed.
- UI: controller-first, Vita screen dimensions and native focus/navigation.

## Architecture

1. Presentation: vita2d rendering and SceCtrl input.
2. Application state: navigation, selected media, search and error reporting.
3. Catalogue: bounded normalized media records and local search/cache.
4. Provider registry/adapters: stable IDs, language, kind, status and capability flags.
5. Transport: future HTTPS, certificate verification, redirect/response limits, timeout and cancellation.
6. Playback: future MP4/HLS adapter behind an internal player interface.
7. Persistence: bounded files under ux0:data/streamflix-nuvita/.

The current native code includes the application shell, media model, bounded catalogue lookup/search and two planned provider descriptors (TMDb metadata; Pluto TV Italia live-TV research). It does not yet include a provider network adapter or a video player.

## Dependencies

- VitaSDK and its CMake toolchain (vita.cmake).
- CMake 3.16 or newer.
- vita2d and the linked Vita system stubs declared in CMakeLists.txt.
- Host C compiler for the platform-independent regression harness.
- The nested Android reference tree is excluded from the native Vita target.

## Phases and acceptance criteria

### M0 — native foundation
- [x] CMake/VitaSDK target and native entry point.
- [x] vita2d lifecycle and controller-driven shell.
- [x] Normalized media model and bounded catalogue.
- [x] Host regression harness.
- [x] VitaSDK CI build links ELF/SELF.
- [ ] VPK packaging, SFO, icon and LiveArea assets.
- [ ] Physical Vita launch, rendering and controller validation.

### M1 — provider contracts
- [x] Bounded provider identifiers and explicit registry statuses/capabilities.
- [x] Duplicate-ID, invalid-ID and capability consistency checks.
- [x] Host regressions for invalid identifiers and catalogue bounds.
- [ ] HTTPS transport, JSON parser and typed network errors.
- [ ] First verified metadata adapter; keep TMDb planned until configured and tested.

### M2 — catalogue and playback
- [ ] Category rows, pagination, details and provider directory UI.
- [ ] Bounded artwork cache and persistence.
- [ ] Authorized stream source and tested MP4 path.
- [ ] HLS only after playlist/segment/decoder compatibility is proven.
- [ ] Subtitles and resume only after playback backend validation.

## Tests

- Host: tests/host_smoke.c covers catalogue bounds, search behavior, provider IDs, registry validity and status.
- Target: GitHub Actions VitaSDK build compiles and links ELF/SELF.
- Not yet covered: VPK install, actual Vita input/rendering, HTTPS requests, provider content, decoder and playback.

## Release target

Release target is a PS Vita VPK with title ID STFN00001. The current repository is not release-ready: no VPK is produced, providers are planned only, playback is absent and hardware validation is outstanding. See RELEASE_READINESS.md.
