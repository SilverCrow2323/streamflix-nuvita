# Single-branch consolidation — Lua UI

## Canonical branch
`main` is the canonical development line. It has been fast-forwarded to the fully Lua-rendered implementation from `lua-ui-rebuild`. All future feature work and release candidates must land on `main`.

## Architecture rule
- Lua (`ui/main.lua`) is the only application UI.
- Native C is retained only for Vita platform services, networking, provider adapters, parsers, catalog data, playback, input plumbing, and Lua bindings.
- `src/ui/home.c` must not become a second application interface. Any functionality found there must be moved behind core APIs and surfaced through Lua.
- The VPK/build workflow must package the Lua UI and its assets.

## Branch audit (2026-12-03)
| Branch | Unique work worth retaining | Do not merge wholesale |
|---|---|---|
| `feature/native-player-complete` | Resume persistence, SRT/WebVTT parsing, FFmpeg/player improvements | Native `home.c` UI changes |
| `feature/player-final-tracks-resume` | Same player/resume/subtitle line; compare against native-player branch and deduplicate | Duplicate commits and native UI |
| `feature/iptv-m3u-metadata-groups` | M3U metadata, global/per-channel EPG URL parsing, group and language metadata | Its full branch history and unrelated native UI changes |
| `import-originals` | Changelog/docs and selected playback/IPTV changes | Wholesale merge; overlaps player and IPTV branches |
| `factory/host-catalog-tests-20261201` | Host-test workflow and catalog contract/tests, after adapting to current Lua architecture | Old CMake snapshot and placeholder catalog implementation |
| `main` | No unique changes relative to current canonical line; 603 commits behind at audit time | Do not merge into canonical branch |

## Integration policy
1. Port unique backend features selectively into `lua-ui-rebuild`.
2. Keep the existing Lua renderer and its event/state model as the only UI.
3. Reconcile duplicate feature branches by comparing file-level changes, not by merging all histories.
4. Run host tests and Vita build before declaring integration complete.
5. Keep source branches untouched until the canonical branch passes tests and a release VPK is verified. Branch deletion is a separate cleanup action.

## Current status
This is an audit and integration policy, not a claim that the feature branches have already been merged. The canonical branch is now `main`. `lua-ui-rebuild` is retained as a safety snapshot until the other feature branches have been selectively reconciled.
