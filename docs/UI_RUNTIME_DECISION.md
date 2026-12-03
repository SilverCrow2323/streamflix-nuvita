# UI runtime decision

Reviewed: 2026-12-03

## Decision: embedded Lua presentation layer

The earlier decision to keep the entire UI in C is superseded for the redesign branch. Streamflix NuVita will use an embedded, statically linked upstream Lua 5.4 runtime for presentation while retaining VitaSDK/vita2d and all trusted application services in C.

This is not a switch to an external LuaPlayer environment. The result remains one native PS Vita executable and VPK.

## Responsibility split

**Lua owns:** screen composition, layout, reusable visual components, focus presentation, navigation state presentation, transitions, localized UI strings and screen-specific empty/loading/error states.

**C owns:** Vita lifecycle, controller sampling and semantic input, networking/TLS, provider adapters, catalogue parsing and normalized data, filesystem/persistence, image decoding/cache, asynchronous workers, audio/video playback and shutdown.

Lua may not access raw networking, credentials, threads, arbitrary native modules or decoder internals. A narrow validated bridge exposes snapshots, semantic actions and bounded drawing primitives.

## Runtime selection

Use upstream Lua 5.4 as a static embedded library. Pin the exact release and SHA-256 in the dependency build script; preserve upstream license text in the VPK and repository. No runtime is vendored until its source archive checksum is verified.

## Migration and rollback

The current C screen remains a temporary fallback during the transition. The new `lua-ui-rebuild` branch is isolated from `import-originals`. The old UI is removed only after feature parity, CI success and physical Vita validation.

See [LUA_UI_REBUILD.md](LUA_UI_REBUILD.md) for the full visual system, screen map, API contract, phases and acceptance gates.
