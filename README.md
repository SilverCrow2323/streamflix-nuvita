# Streamflix NuVita

**A native PlayStation Vita adaptation of Streamflix Reborn.**

Streamflix NuVita is a from-scratch PS Vita application intended to reproduce the browsing and playback experience of Streamflix Reborn as closely as the Vita hardware and available software stack allow.

> **Development status:** native foundation and upstream parity audit complete. The repository now includes a normalized media model and provider adapter contract. Provider networking, live catalogue data and video playback are not implemented yet.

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

- [Project definition](docs/PROJECT.md)
- [Release readiness gates](docs/RELEASE_READINESS.md)
- [Upstream source audit](docs/UPSTREAM_AUDIT.md)
- [Native architecture](docs/ARCHITECTURE.md)
- [Porting status](docs/PORTING_STATUS.md)

The audit records the upstream mobile/TV split, provider interface, media model, persistence and Media3 player dependencies. Android/Kotlin code, Retrofit services, Room entities and ExoPlayer cannot be used directly by the native Vita executable.

## Platform and implementation

| Original app layer | NuVita direction |
| --- | --- |
| Kotlin / Android framework | C / VitaSDK |
| Retrofit and provider clients | Vita-compatible HTTP transport |
| Jsoup / JSON parsing | Small, explicit HTML and JSON parsers |
| ExoPlayer / Media3 | Reusable Vita decoder / playback backend |
| Leanback / Android TV UI | Native Vita UI, controller-first |
| Android Room persistence | Bounded files below `ux0:data/streamflix-nuvita/` |

The first UI foundation uses vita2d and VitaSDK input APIs. The normalized media model and provider callback contract are now in place. Playback and secure transport remain separate integration layers.

## Repository layout

```text
streamflix-nuvita/
├── CMakeLists.txt
├── README.md
├── docs/
│   ├── ARCHITECTURE.md
│   ├── PORTING_STATUS.md
│   └── UPSTREAM_AUDIT.md
├── include/streamflix/
│   ├── app.h
│   ├── catalog.h
│   ├── home.h
│   ├── media.h
│   ├── provider.h
│   └── provider_registry.h
├── src/
│   ├── app.c
│   ├── main.c
│   ├── catalog/catalog.c
│   ├── providers/provider_registry.c
│   └── ui/home.c
└── streamflix-reborn-android/
    └── Original Android reference source
```

## Build

Requires a working VitaSDK installation and CMake.

```sh
export VITASDK=/path/to/vitasdk
export PATH="$VITASDK/bin:$PATH"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The current GitHub Actions VitaSDK build (run #17) completed the native ELF/SELF link. This is toolchain evidence only: VPK packaging, final application assets and physical-device validation remain open.

## Provider and content policy

Provider adapters are intended for sources the user is authorized to access. NuVita will not implement DRM circumvention, credential theft or access-control bypasses. Unsupported JavaScript-heavy sites, CAPTCHAs and protected streams must be reported as unsupported rather than silently treated as working.

The initial registry contains research-only entries for TMDb metadata and Pluto TV Italia live-TV compatibility. Both are marked **planned**, not available.

## Status

See [docs/PORTING_STATUS.md](docs/PORTING_STATUS.md) for completed work, open risks and the next milestone.
