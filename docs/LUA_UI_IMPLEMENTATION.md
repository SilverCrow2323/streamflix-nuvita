# Embedded Lua UI — implementation notes

The Vita application embeds Lua 5.4.8 from the immutable upstream commit
`6e22fedb74cf0c9b6656e9fce8b7331db847c605`.

The Lua runtime is presentation-only. It exposes bounded `sf.rect`,
`sf.text`, `sf.poster` and `sf.logo` drawing calls plus a fixed palette.
The app deliberately does not open Lua's `io`, `os`, `package`, or
`debug` libraries. Networking, playback, controller sampling, persistence
and provider execution remain native C.

The VPK loads `ui/main.lua` from `app0:/ui/main.lua`. The C bridge passes a
bounded snapshot containing the current section, selected row, search state,
status message, visible labels, selected normalized media metadata, detail
mode and (when applicable) the selected provider descriptor. Media snapshots
include title, synopsis, year, runtime, rating and poster URL. Provider
snapshots include name, language, kind, status and capability flags.

The startup renderer uses the bundled Streamflix NuVita PNG logo when it can
be loaded, with a text-only fallback. The splash is animated in Lua and
transitions to the home screen after its frame sequence. Poster drawing uses
the existing four-slot JPEG cache; list slots 0–2 and detail slot 3 remain
owned and invalidated by the native C layer.

This is still a migration slice, not full UI feature parity. The native
controller/state machine continues to own navigation, network workers,
catalogue requests, provider status, IPTV and player lifecycle. The Lua
renderer currently receives a snapshot for presentation; it does not yet
dispatch user actions or own every screen transition. Provider catalogue
adapters and artwork URLs are not invented: providers without implemented
native adapters remain visibly PLANNED/RESEARCH. The 4-slot poster cache is
not yet a scrolling, identity-keyed artwork cache.

Remaining UI work includes full provider/language/category screens,
complete details/seasons/episodes presentation, IPTV and settings parity,
focus-state consistency, localized copy, long-title clipping, accessibility
readability, frame-time profiling and physical-console validation.
