# Streamflix NuVita — Release Readiness

**Current state: NOT READY.** No release, tag or VPK publication is authorized or prepared by this document.

## Evidence available

| Gate | State | Evidence |
| --- | --- | --- |
| Host catalogue/provider tests | PASS | GitHub Actions host run #31: https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46716028619 |
| VitaSDK toolchain build | PASS | GitHub Actions VitaSDK run #17 linked ELF/SELF: https://github.com/SilverCrow2323/streamflix-nuvita/actions/runs/46716028589 |
| Native VPK package | OPEN | No packaged VPK, SFO, icon or final LiveArea assets verified |
| Physical Vita startup/render/input | OPEN | No hardware evidence recorded |
| Provider transport and metadata | OPEN | TMDb and Pluto TV Italia remain PLANNED registry entries; no network adapter is active |
| Stream resolution and playback | OPEN | No player/decoder integration; MP4/HLS are not claimed |
| Persistence/resume/subtitles | OPEN | Not implemented or hardware-tested |
| Security review | PARTIAL | Architecture requirements are documented; no live HTTPS/provider integration exists to test |

## Release target

- Platform: PS Vita.
- Package: VPK.
- Title ID: STFN00001.
- Version currently declared in CMake: 00.01.
- Required package checks: SFO/title ID, bubble icon, LiveArea assets, executable and required runtime assets.
- No version bump or tag until the package and release notes are reviewed.

## Blocking acceptance criteria

1. Build a VPK from the VitaSDK output and inspect its contents without relying on a host-only build.
2. Install and launch on a physical Vita; verify rendering, D-pad/analog focus, buttons, suspend/resume and clean exit.
3. Implement HTTPS transport with certificate verification, bounded redirects/response bodies, timeouts and cancellation.
4. Implement one authorized metadata/catalogue adapter with source attribution, explicit failure states and bounded parsing.
5. Add an authorized, non-DRM test stream and verify the actual Vita decoder path before advertising any format.
6. Validate cache size limits, persistence, error handling and log redaction.
7. Re-run host tests and VitaSDK build on the final release candidate.
8. Prepare complete English changelog/release notes and verify license notices for all included components.

## Hardware matrix still required

Record each test separately by Vita model, firmware, HENkaku/Ensō method, storage layout, VPK SHA-256, launch result, rendering/input result, network state, playback format and logs. A green GitHub Actions run is not a hardware test.

## Next action

Finish VPK packaging and run the first physical Vita smoke test before beginning provider/playback claims. Until then the repository remains a native foundation, not a usable streaming client.
