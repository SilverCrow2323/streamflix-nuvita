# Streamflix NuVita — Lua UI Rebuild Plan

Status: approved implementation plan; implementation not yet complete.
Target branch: `lua-ui-rebuild`
Platform: PlayStation Vita (960×544, VitaSDK)

## Product decision

Replace the current monolithic C/vita2d screen implementation with a Lua-driven presentation layer. Keep the application engine in C. Lua owns screen composition, layout, visual states, transitions, focus styling and UI copy. C remains the trusted host for controller input, network access, TMDb, provider adapters, image decoding/cache, persistence, audio/video playback, worker threads and lifecycle.

This is a deliberate redesign, not a reskin of `src/ui/home.c`. The old screen remains available during migration and is removed only after feature parity and device acceptance.

## Why embedded Lua

Use upstream Lua 5.4 embedded in the existing VitaSDK executable, built as a static library from a pinned, checksum-verified source archive. Do not depend on a separate LuaPlayer application, external interpreter installation or Android runtime. The app remains one installable VPK. Keep the bridge small, typed, documented and capability-limited.

The Lua layer is not allowed to perform raw networking, spawn threads, load arbitrary native modules, alter TLS policy or own decoder resources. It calls explicit host functions and receives immutable snapshots/events.

## Visual direction: STREAMFLIX / CINEMA

- Canvas: 960×544, safe margins 42 px horizontal and 28 px vertical.
- Background: near-black navy (#080B12), raised surfaces (#111827 / #192235), coral-red accent (#F0445E), warm white text (#F5F7FA), muted slate (#AAB4C5).
- Typography: bundled Outfit; Bold for titles and selected navigation, SemiBold for controls, Medium/Regular for metadata. Establish a strict minimum body size; no text rendered below 16 px except optional tertiary metadata.
- Focus: a single unmistakable focus treatment (coral outline + surface lift + subtle glow); never rely on color alone.
- Cards: consistent 2:3 poster crop, rounded 8 px corners, restrained shadows, no squeezed artwork, no dense grids.
- Hero: wide backdrop, left-side gradient for text, title, compact metadata, two clear actions.
- Motion: short eased transitions (120–180 ms), no continuous expensive animation, no blur-heavy effects.
- Contrast and layout must remain legible on the physical Vita OLED at normal viewing distance.

## Information architecture

1. **Home** — featured title, continue watching (when history exists), trending films/series, curated rows.
2. **Films** — discovery, genres, sort order, pagination and details.
3. **Series** — discovery, genres, seasons, episodes and details.
4. **Anime** — a filtered discovery surface; no invented independent catalogue.
5. **Search** — global query with explicit result categories and empty/loading/error states.
6. **Favorites** — saved films and series, with empty state.
7. **Providers** — language → provider → capabilities/status → catalogue. Planned sources must never look enabled.
8. **IPTV** — playlist sources, approved public presets, import/manage playlist, channel groups and favorites.
9. **Player** — playback surface, transport controls, stream/audio/subtitle selection only when supported by the active backend.
10. **Settings** — language, appearance, cache, TMDb configuration status, network diagnostics and about/licenses.

## Vita control contract

- D-pad: move focus.
- Cross: activate / confirm.
- Circle: back / close.
- L trigger: previous top-level section.
- R trigger: next top-level section.
- Square: contextual action where one exists.
- Triangle: open search from browsable screens.
- SELECT: language shortcut only where it does not conflict with player/system behavior.
- START: application menu / exit confirmation, never immediate accidental exit.

No UI hint may mention L1, L2, R1 or R2 as physical Vita buttons. Trigger navigation is edge-triggered, debounced and disabled while a modal text-entry control owns focus. Left/right paging inside a catalogue must not conflict with section switching: use D-pad focus navigation and explicit pagination controls.

## Screen and component system

Lua modules:
- `ui/app.lua` — root state machine and screen router.
- `ui/theme.lua` — palette, typography, spacing, radii, motion constants.
- `ui/components.lua` — text, button, poster, chip, panel, row, modal, toast, skeleton.
- `ui/screens/home.lua`
- `ui/screens/catalog.lua`
- `ui/screens/details.lua`
- `ui/screens/search.lua`
- `ui/screens/favorites.lua`
- `ui/screens/providers.lua`
- `ui/screens/iptv.lua`
- `ui/screens/player.lua`
- `ui/screens/settings.lua`

Every screen must define loading, populated, empty, offline/error and focus states. Components use a shared layout/focus system; no screen draws ad-hoc text positions or invents its own controller mapping.

## C host API boundary

Expose only stable operations such as:
- `sf.ui.snapshot()` — immutable app/catalogue/provider/playback snapshot.
- `sf.ui.dispatch(action, payload)` — validated application intent.
- `sf.ui.image(id, x, y, w, h, fit)` — draw an already-decoded cached image.
- `sf.ui.rect(...)`, `sf.ui.text(...)`, `sf.ui.measure_text(...)` — bounded vita2d primitives.
- `sf.ui.time_ms()` — monotonic frame time.

Controller input is normalized by C and delivered as semantic events (left/right/up/down/confirm/back/context/search/menu). Lua does not inspect Vita button bitmasks. Host calls validate arguments and return explicit errors. Lua memory, instruction count and frame time are bounded; errors show a recoverable UI error state rather than crashing the app.

## Migration plan

### Phase 0 — Baseline and contract
- Freeze the known-good native build as rollback reference.
- Record all current screens, actions, state transitions and host dependencies.
- Define Lua version, source checksum, license notices, bridge API and build reproducibility.
- Add a dedicated branch and CI path; do not disturb `import-originals`.

### Phase 1 — Embedded runtime
- Add checksum-pinned Lua source build.
- Initialize/close Lua safely with app lifecycle.
- Register minimal drawing, text measurement, image and semantic event APIs.
- Add host-side Lua syntax/API smoke tests and a deterministic boot screen.
- Keep old C UI as fallback until Lua boot succeeds on device.

### Phase 2 — Design system
- Implement typography scale, spacing, colors, focus ring, buttons, chips, poster cards, panels, modal, toast and skeletons.
- Add screenshot/test scenes for text bounds, clipping, focus and low-resolution readability.
- Validate on 960×544 screenshots and physical OLED.

### Phase 3 — Screens
- Implement Home, Films, Series, Search, Details, Favorites, Providers, IPTV, Player and Settings.
- Connect existing C application services through typed dispatch/snapshot APIs.
- Preserve current data, TMDb configuration, favorites and IPTV preset behavior.
- Add loading/empty/error/offline states for every async operation.

### Phase 4 — Quality and performance
- Profile frame time, Lua allocations, image cache, input latency and screen transitions.
- Add stress tests for long catalogues, missing artwork, long localized titles and network failure.
- Enforce no clipping, no unreadable text and no focus loss.
- Verify language parity (Italian and English).

### Phase 5 — Release gate
- CI: host tests, Lua syntax checks, bridge tests, VitaSDK build, ELF/VPK checks and artifact upload.
- Device: cold launch, all controls, every screen, network failures, favorites persistence, IPTV playlist flow, player lifecycle, suspend/resume and exit.
- Only publish a final release after physical PS Vita validation. Until then artifacts are explicitly labelled preview/test.

## Acceptance criteria

- The app remains a single native Vita VPK.
- All existing supported C services remain authoritative and are reachable from the new UI.
- No fake provider availability, fake playback capability or fake data.
- Every screen has usable focus navigation and visible focus.
- All primary text is readable at 960×544; no clipped labels in Italian or English.
- L/R section navigation works; no references to nonexistent L1/L2/R1/R2.
- UI does not block the main loop during network or media work.
- Lua errors are contained and recoverable.
- No final-release claim without a successful CI build and physical-console test.
