# Streamflix NuVita — Release Qualification

## Product boundary

Streamflix NuVita is the native C application shell and catalog/provider integration project for PS Vita. The current native catalog is a bounded host-testable placeholder and provider registry; it is not yet a complete streaming application. Provider metadata, network access, media decoding and playback are separate implementation phases.

The imported Streamflix Reborn Android source is an upstream reference and must retain its own licenses, assets and attribution. Android code is not automatically a Vita implementation.

## Automated acceptance

- Host C build uses C99 with -Wall, -Wextra, -Wpedantic and -Werror.
- Catalog query validation rejects NULL, empty, whitespace-only, over-limit and ASCII-control queries.
- Search respects caller capacity and leaves guard bytes before/after the output buffer unchanged.
- Provider registry rejects malformed identifiers and reports only explicitly planned providers.
- VitaSDK build and host tests are reported separately.

## Vita acceptance

Record Vita model, firmware, SDK/toolchain revision, VPK SHA-256 and available memory. Verify launch, controller navigation, catalog rendering, provider error states, network timeout behavior, playback start/stop, audio/video synchronization, suspend/resume and clean exit on hardware.

## Release blockers

- Provider marked available without a working adapter and source/license review.
- Placeholder records presented as real media.
- Playback or streaming claims based only on native compilation.
- Buffer, parser or provider-registry regression.
- Missing physical Vita run.

## Target

Target artifact: development PS Vita VPK built by the VitaSDK workflow. No stable version or public release is assigned. Keep provider records explicitly planned until the adapter and playback evidence exist.
