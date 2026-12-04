# Roadmap — Streamflix NuVita

## Phase 1 — Native foundation
**Status: in progress**
- [x] Establish C/VitaSDK application shell and reproducible CMake/VPK build.
- [x] Pin and checksum the Vita-safe Jansson dependency.
- [x] Define provider contracts and TMDb movie/TV parsers.
- [x] Enforce HTTPS URL policy before SceHttp requests.
- [ ] Verify token rotation, API rate limits and error presentation on device.

## Phase 2 — Metadata catalogue
- [ ] Complete home/category/search/detail navigation for movies and TV.
- [ ] Complete seasons, episodes, genres and people views with stable IDs.
- [x] Add controller-driven pagination for movie and TV discovery.
- [ ] Add deterministic total-page handling, genre filters, empty/error/loading states and retry behavior.
- [ ] Keep provider capability labels separate from working-source claims.

Acceptance: host parser/registry tests pass; metadata requests are bounded and HTTPS-only; all visible navigation works with Vita controls; no provider is labelled playable without a tested source adapter.

## Phase 3 — Local state and resource budgets
- [ ] Define a bounded artwork cache with eviction and corrupt-file recovery.
- [x] Persist favorites atomically with recovery from an interrupted save (`persist` module: path.tmp / path.bak); the 64-title ceiling is unchanged.
- [ ] Persist viewing history (resume points) atomically; `player_resume.c` still truncates in place.
- [ ] Add storage-full and low-memory handling.
- [ ] Measure cache, JSON and image-decoding memory on Vita hardware.

Acceptance: state survives restart, corrupt files fail safely, cache limits are enforced, and the UI remains responsive under the measured device budget.

## Phase 4 — Playback backend and providers
- [ ] Select a Vita-compatible decoder/backend after source and license review.
- [ ] Implement direct non-DRM HLS/MP4 playback only where codec/container support is verified.
- [ ] Define source-selection, playback-state, retry and unsupported-format contracts.
- [ ] Keep Pluto TV Italia as research-only until compatibility and authorization are established.

Acceptance: each supported source has a reproducible test case, documented codec/network limits and physical-device evidence. No DRM or access-control bypass.

## Phase 5 — Release candidate
- [ ] Complete Vita firmware/model compatibility matrix.
- [ ] Verify controller navigation, Wi-Fi/TLS, token storage, cache limits, playback, exit/relaunch and upgrade behavior on a physical Vita.
- [ ] Produce reproducible VPK packaging, checksums, installation notes and privacy/security documentation.
- [ ] Complete upstream attribution and licensing review.

Acceptance: host tests and VitaSDK build pass; all release claims have matching device evidence; no secrets or unreviewed upstream binaries are bundled.

## Release targets
- **0.1.x development VPK:** native shell, metadata catalogue and HTTPS provider foundation.
- **0.5.0 beta:** complete metadata workflows, local state and at least one authorized playback path validated on Vita hardware.
- **1.0.0 stable:** supported-device matrix, tested playback, bounded resource behavior, reproducible packaging and complete documentation.


## 2026-12-02 — TMDb search capacity semantics

- [x] Skip malformed or non-positive media IDs before deciding that the caller's output capacity has been exhausted.
- [x] Add a host regression proving an invalid row after the last valid slot does not turn a complete result into a capacity error.
- [ ] Keep provider/search behavior host-tested before expanding the native catalogue UI; VitaSDK packaging and physical Vita playback remain separate gates.
