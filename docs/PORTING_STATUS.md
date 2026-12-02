# Porting status

Last updated: 2026-12-01

## Milestone 0 — repository and application shell

- [x] Establish project identity and repository documentation.
- [x] Add VitaSDK/CMake application target.
- [x] Add native application entry point and vita2d lifecycle.
- [x] Add controller-driven home-screen shell.
- [x] Add placeholder catalogue model and UI integration boundary.
- [x] Run a VitaSDK build in a configured VitaSDK toolchain (GitHub Actions, 2026-12-01; ELF and SELF link completed).
- [ ] Package a VPK with final SFO, icon and LiveArea assets.
- [ ] Validate startup, rendering and input on physical PS Vita.

## Milestone 1 — upstream parity audit and native contracts

- [x] Import the original Android source into streamflix-reborn-android/ on the import-originals branch.
- [x] Inventory the Android TV/mobile split, screens, data model, persistence and playback stack.
- [x] Record the upstream provider contract and extractor separation.
- [x] Add a normalized native media model.
- [x] Add provider descriptors, capability flags, statuses and bounded adapter callbacks.
- [x] Add a research-only provider registry for TMDb metadata and Pluto TV Italia live-TV investigation.
- [x] Document unsupported Android-specific and browser-dependent components.
- [x] Add bounded catalogue lookup and ASCII case-insensitive search over the current in-memory records.
- [x] Add a host regression harness for catalogue and provider registry contracts.
- [x] Build the current native target with the VitaSDK compiler and libraries in GitHub Actions.
- [ ] Package a VPK and verify the installed application on hardware.

## Milestone 2 — native catalogue and first verified source

- [ ] Implement transport with certificate verification, bounded responses and cancellation.
- [ ] Add JSON parsing and typed error reporting.
- [ ] Implement TMDb metadata search after local API-key configuration is defined.
- [ ] Add category rows, pagination and title details.
- [ ] Add poster cache with storage and size limits.
- [ ] Add provider directory UI with language, capabilities and status.
- [ ] Keep all unverified providers marked planned or unsupported.

## Milestone 3 — playback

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
- The imported Android Gradle configuration expects a local local.properties file; API keys and private values must remain local and must not be committed.

## Verification record

The upstream audit and native interfaces are committed. The host regression harness checks only the platform-independent catalogue and provider registry. The current head also passes the VitaSDK toolchain build and produces the ELF/SELF build outputs. No VPK packaging or physical-device test is claimed. Provider registry entries remain metadata only; no provider adapter or network transport is active.

## 2026-12-01 — bounded catalogue input contracts

- [x] Define a 128-byte maximum ASCII search-query length for the native catalogue and reject longer/non-terminated input before scanning records.
- [x] Bound provider IDs and media IDs against their fixed-size model capacities before identity lookup.
- [x] Add host regressions for overlong provider/media identifiers and an overlong query; rejected search leaves the caller's output buffer unchanged.
- [ ] Re-run the host harness and VitaSDK compile on the updated head; no VPK or physical Vita validation is inferred.

## 2026-12-01 — VitaSDK toolchain selection correction

- [x] Make the native build job verify the VitaSDK environment and `vita.toolchain.cmake` before configuring.
- [x] Pass the VitaSDK toolchain file explicitly to CMake so the job cannot silently select the host compiler for a Vita target.
- [ ] Re-run the workflow after this correction; the earlier failed run used the host compiler and lacked the VitaSDK headers, so it was not a valid Vita build result.


## 2026-12-01 — provider registry validation

- [x] Validate provider IDs as bounded lowercase identifiers before lookup.
- [x] Validate registry descriptor strings, enum ranges, non-empty known capability masks and live-TV capability consistency.
- [x] Reject duplicate provider IDs and add host assertions for malformed/overlong lookups.
- [ ] Keep provider entries marked planned until a source adapter, transport security, source provenance and authorized-content behavior are implemented and tested.


## 2026-12-01 — current CI evidence

- [x] Host catalogue/provider regression run #31 completed successfully: https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46716028619
- [x] VitaSDK build run #17 completed successfully and linked the ELF/SELF outputs: https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46716028589
- [ ] VPK packaging, SFO/icon/LiveArea validation and physical Vita startup remain open.
- [ ] Provider networking, metadata requests and playback remain unimplemented; planned registry entries are not available providers.

## 2026-12-01 — bounded catalogue output contract

- [x] Add a sentinel-guarded host regression for `sf_catalog_search` with capacity one and multiple possible matches.
- [x] Verify adjacent bytes remain unchanged and a query at `SF_CATALOG_QUERY_MAX` is handled without an out-of-bounds write.
- [ ] Keep provider transport, VPK packaging and physical Vita validation open; the host contract does not establish a working streaming client.


## 2026-12-02 — controller read failure boundary

- [x] Initialize the controller sample before reading it.
- [x] Stop the update tick when VitaSDK reports a failed controller read instead of forwarding undefined input to the UI.
- [x] Add a host-compiled regression harness with Vita controller stubs for failed and successful reads.
- [ ] Verify input behavior, resume and controller mapping on physical PS Vita hardware; host stubs do not emulate the Vita input stack.


## 2026-12-02 — catalogue query control-byte regression

- [x] Exercise actual newline, carriage-return, tab and DEL bytes in search queries; escaped backslash spellings do not test the control-byte rejection branch.
- [x] Keep the assertions in the host catalogue harness so they run with the existing C regression job.
- [ ] Verify the same behavior through the on-device search UI; host C tests do not establish controller or rendering behavior.


## 2026-12-02 — printable ASCII query boundary

- [x] Reject every search-query byte outside printable ASCII, avoiding partial UTF-8 byte matching in an explicitly ASCII case-insensitive API.
- [x] Add host regressions for a valid multibyte UTF-8 query and an invalid high-byte sequence.
- [ ] Keep provider transport, VPK packaging and physical PS Vita validation open; this is a native host input contract only.
