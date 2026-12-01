# Streamflix NuVita

**A native PlayStation Vita adaptation of Streamflix Reborn.**

Streamflix NuVita is a from-scratch PS Vita application intended to reproduce the browsing and playback experience of Streamflix Reborn as closely as the Vita hardware and available software stack allow.

> **Development status:** upstream audit, native provider contracts, provider directory UI and host-side core tests are in place. VitaSDK cross-compilation and VPK packaging are under active verification. Provider networking, live catalogue data and video playback are not implemented yet.

## Project goals

- Recreate the original Streamflix information architecture and user journey: home, categories, search, title details, source selection and playback.
- Preserve the original distinction between movies, TV shows, seasons, episodes, genres, people, favorites and viewing history.
- Use native PS Vita controls and a readable TV-style interface adapted to the Vita screen.
- Keep provider integrations modular so each source can be tested, enabled or disabled independently.
- Use a bounded on-device cache for artwork and metadata.
- Prefer direct, non-DRM HLS or MP4 playback through a reusable Vita playback backend, subject to real hardware validation.
- Preserve playback position and basic viewing history.
- Keep network credentials and transient tokens out of persistent logs and configuration files.

## Original Android source

The imported Streamflix Reborn project is retained in `streamflix-reborn-android/` as a reference snapshot. It is not compiled into the Vita application.

See:

- [Upstream source audit](docs/UPSTREAM_AUDIT.md)
- [Native architecture](docs/ARCHITECTURE.md)
- [Porting status](docs/PORTING_STATUS.md)

## Platform and implementation

| Original app layer | NuVita direction |
| --- | --- |
| Kotlin / Android framework | C / VitaSDK |
| Retrofit and provider clients | Vita-compatible HTTP transport |
| Jsoup / JSON parsing | Small, explicit HTML and JSON parsers |
| ExoPlayer / Media3 | Reusable Vita decoder / playback backend |
| Leanback / Android TV UI | Native Vita UI, controller-first |
| Android Room persistence | Bounded files below `ux0:data/streamflix-nuvita/` |

The native shell includes a controller-driven provider directory. Its entries show their declared capabilities and explicitly remain **planned** until an adapter is implemented and tested. Host-side tests cover the provider registry and catalogue boundaries.

## Repository layout

```text
streamflix-nuvita/
├── CMakeLists.txt
├── README.md
├── docs/
├── include/streamflix/
├── src/
├── tests/test_core.c
└── streamflix-reborn-android/
    └── Original Android reference source
```

## Build

### Host-side core tests

These tests do not require VitaSDK:

```sh
cmake -S . -B build-tests -DSF_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

### PS Vita application

Requires a working VitaSDK installation and CMake:

```sh
export VITASDK=/path/to/vitasdk
export PATH="$VITASDK/bin:$PATH"

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build --parallel
```

The CMake target now generates the Vita EBOOT/SELF and an installable VPK. Final icon/LiveArea artwork and physical-device validation remain open; a successful host-side test is not evidence of a working Vita build.

## Provider and content policy

Provider adapters are intended for sources the user is authorized to access. NuVita will not implement DRM circumvention, credential theft or access-control bypasses. Unsupported JavaScript-heavy sites, CAPTCHAs and protected streams must be reported as unsupported rather than silently treated as working.

The initial registry contains research-only entries for TMDb metadata and Pluto TV Italia live-TV compatibility. Both are marked **planned**, not available.

## Status

See [docs/PORTING_STATUS.md](docs/PORTING_STATUS.md) for completed work, open risks and the next milestone.
