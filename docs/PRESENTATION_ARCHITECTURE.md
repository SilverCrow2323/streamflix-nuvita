# Presentation architecture

The presentation layer is replaceable and must not own business logic.

## Runtime

The target application embeds upstream Lua 5.4 statically inside the VitaSDK executable. Lua source is fetched by a reproducible build script using a fixed version and SHA-256. The dependency is not downloaded at application runtime.

## Frame flow

1. C samples the Vita controller and translates buttons into semantic events.
2. C advances application services and async workers without blocking the render loop.
3. C creates a bounded immutable snapshot of visible application state.
4. Lua receives semantic events and the snapshot, updates presentation state and selects a screen tree.
5. The host executes validated drawing commands through vita2d and the existing font/image services.
6. C swaps buffers and enforces frame-time and memory budgets.

## Security and stability

Lua is a presentation sandbox, not an application scripting escape hatch. No io/os/package/debug libraries, native module loading, raw sockets, arbitrary file access or process execution are exposed. Host APIs validate argument types, string lengths, coordinates, image handles and action identifiers. Provider/network/player operations remain C-owned. Lua errors are caught with protected calls and switch to a recoverable error panel.

## Compatibility

The Lua renderer must use the existing 960×544 framebuffer, Outfit font asset and Vita image cache. All text is measured before clipping; minimum primary/body sizes are enforced by the theme. Semantic controller actions prevent screens from depending on hardware bitmasks.
