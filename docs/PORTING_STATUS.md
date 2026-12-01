# Porting status

Last updated: 2026-12-02

## Milestone 0 — repository and application shell

- [x] Establish project identity and repository documentation.
- [x] Add VitaSDK/CMake application target.
- [x] Add native application entry point and vita2d lifecycle.
- [x] Add controller-driven home-screen shell.
- [x] Add provider directory screen with truthful planned/available status labels.
- [x] Add placeholder catalogue model and UI integration boundary.
- [x] Select the VitaSDK CMake toolchain before project initialization.
- [x] Add CMake targets for EBOOT/SELF and VPK generation.
- [ ] Confirm a successful VitaSDK cross-build and VPK artifact.
- [ ] Add final icon and LiveArea artwork.
- [ ] Validate startup, rendering and input on physical PS Vita.
- [ ] Validate startup, rendering and input on physical PS Vita.

## Milestone 1 — upstream parity audit and native contracts

- [x] Import the original Android source into `streamflix-reborn-android/` on the `import-originals` branch.
- [x] Inventory the Android TV/mobile split, screens, data model, persistence and playback stack.
- [x] Record the upstream provider contract and extractor separation.
- [x] Add a normalized native media model.
- [x] Add provider descriptors, capability flags, statuses and bounded adapter callbacks.
- [x] Add a research-only provider registry for TMDb metadata and Pluto TV Italia live-TV investigation.
- [x] Document unsupported Android-specific and browser-dependent components.
- [x] Add host-side unit tests for the core catalogue and provider registry.

## Milestone 2 — build reliability and native core verification

- [x] Separate host-side core tests from the VitaSDK cross-build.
- [x] Add active CTest checks for catalogue bounds, provider lookup, provider kind/status and capability flags.
- [x] Configure CI to use `$VITASDK/share/vita.toolchain.cmake`.
- [x] Replace the incorrect PGF font function names with the exported libvita2d API.
- [x] Add VPK packaging to the VitaSDK build target.
- [ ] Confirm the latest VitaSDK workflow passes.
- [ ] Add automated static analysis and packaging checks.

## Milestone 3 — native catalogue and first verified source

- [ ] Implement transport with certificate verification, bounded responses and cancellation.
- [ ] Add JSON parsing and typed error reporting.
- [ ] Implement TMDb metadata search after local API-key configuration is defined.
- [ ] Add category rows, pagination and title details.
- [ ] Add poster cache with storage and size limits.
- [ ] Add provider directory UI with language, capabilities and status.
- [ ] Keep all unverified providers marked planned or unsupported.

## Milestone 4 — playback

- [ ] Audit VitaMediaDeck, Vita decoder modules and Vita HTTPS APIs.
- [ ] Confirm HLS playlist, variant, segment, byte-range and redirect behavior.
- [ ] Integrate a tested MP4 path, then HLS if the backend supports it.
- [ ] Add player controls, subtitles and resume.
- [ ] Validate on physical hardware with representative authorized streams.

## Known technical risks

- Android/Kotlin UI, Room, Retrofit and ExoPlayer cannot be transplanted directly.
- A Vita UI shell is not evidence that providers or playback work.
- Modern TLS alone does not solve provider scraping, JavaScript challenges, HLS demuxing or codec compatibility.
- HLS is not confirmed by the current public VitaMediaDeck Jellyfin feature set.
- DRM-protected media and access-control bypasses are out of scope.
- Provider markup and availability can change without notice.
- The imported Android Gradle configuration expects a local `local.properties` file; API keys and private values must remain local and must not be committed.

## Verification record

- The first CI attempt selected the Ubuntu host compiler instead of the Vita cross-compiler; this was corrected by selecting the VitaSDK toolchain before CMake project initialization.
- Host-side core tests passed in CI.
- A later Vita cross-build exposed invalid PGF function names. The UI now uses `vita2d_load_default_pgf` and `vita2d_free_pgf`, matching the libvita2d header.
- The latest link fixes add the PGF system stub and math library required by libvita2d; the corrected build is awaiting CI confirmation.
- VPK packaging is configured but has not yet produced a verified artifact.
- No physical PS Vita test has been performed.
- Provider registry entries remain metadata only; no provider adapter, network transport or player is active.
