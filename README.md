# Streamflix NuVita

**A native PlayStation Vita adaptation of Streamflix Reborn.**

Streamflix NuVita is a from-scratch PS Vita application intended to reproduce the browsing and playback experience of Streamflix Reborn as closely as the Vita hardware and available software stack allow.

> **Development status:** early foundation / Milestone 0. The repository currently establishes the application shell, architecture and integration boundaries. Provider scraping, live catalogue data and video playback are not implemented yet.

## Project goals

- Recreate the original Streamflix information architecture and user journey: home, categories, search, title details, source selection and playback.
- Use native PS Vita controls and a readable TV-style interface adapted to the Vita screen.
- Keep provider integrations modular so each source can be tested, enabled or disabled independently.
- Use a bounded on-device cache for artwork and metadata.
- Prefer direct, non-DRM HLS or MP4 playback through a reusable Vita playback backend.
- Preserve playback position and basic viewing history.
- Keep network credentials and transient tokens out of persistent logs and configuration files.

## Platform and implementation

| Original app layer | NuVita direction |
| --- | --- |
| Kotlin / Android framework | C / VitaSDK |
| Retrofit and provider clients | Vita-compatible HTTP transport |
| Jsoup / JSON parsing | Small, explicit HTML and JSON parsers |
| ExoPlayer | Reusable Vita decoder / playback backend |
| Leanback / Android TV UI | Native Vita UI, controller-first |
| Android local persistence | Bounded files under ux0:data/streamflix-nuvita/ |

The first UI foundation uses vita2d and VitaSDK input APIs. Playback and secure transport are separate integration layers; they will not be replaced with speculative one-off implementations.

## Repository layout

```text
streamflix-nuvita/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── ARCHITECTURE.md
│   └── PORTING_STATUS.md
├── include/
│   └── streamflix/
│       ├── app.h
│       └── catalog.h
└── src/
    ├── app.c
    ├── main.c
    └── ui/
        └── home.c
```

## Build

Requires a working VitaSDK installation and CMake.

```sh
export VITASDK=/path/to/vitasdk
export PATH="$VITASDK/bin:$PATH"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The current foundation targets the native Vita executable. VPK packaging, application assets and physical-device validation are tracked as subsequent work; a successful host-side configure is not evidence of a working Vita build.

## Playback strategy

The playback backend will be selected after an API and license audit of the available Vita projects. VitaMediaDeck is a particularly relevant reference because it already separates the application from reusable hardware/software decoder and HTTPS components. Its public documentation describes local playback and authenticated network transports, while also listing HLS as a current limitation of its Jellyfin path. NuVita must therefore verify the exact backend API and HLS capabilities before claiming Streamflix-compatible playback.

Potential integration references:

- https://github.com/spyro-98/VitaMediaDeck
- https://github.com/spyro-98/vita-hw-decoder
- https://github.com/spyro-98/vita-https
- https://github.com/vitasdk

No third-party source code is copied into this repository at this stage. Dependency versions, licenses, build instructions and notices must be recorded before vendoring or linking release binaries.

## Provider and content policy

Provider adapters are intended for sources the user is authorized to access. NuVita will not implement DRM circumvention, Widevine/CDM emulation, credential theft, or bypasses for access controls. Unsupported JavaScript-heavy sites, CAPTCHAs and protected streams must be reported as unsupported rather than silently treated as working.

## Status

See docs/PORTING_STATUS.md for completed work, open risks and the next milestone.