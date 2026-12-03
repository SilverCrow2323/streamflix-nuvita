# Embedded Lua UI — implementation notes

The Vita application embeds Lua 5.4.8 from the immutable upstream commit
`6e22fedb74cf0c9b6656e9fce8b7331db847c605`.

The Lua runtime is presentation-only. It exposes bounded `sf.rect` and
`sf.text` drawing calls and a palette. The app deliberately does not open
Lua's `io`, `os`, `package`, or `debug` libraries. Networking, playback,
controller sampling, persistence and provider execution remain native C.

The new UI entry point is `ui/main.lua`. It is loaded from the VPK at
`app0:/ui/main.lua`. The current C screen state is passed to Lua as a
read-only table containing the selected section, selected row, search state,
status message and visible item labels.

This is the first executable migration slice: the new screen renderer is
Lua-driven, while existing C service and input code is retained to avoid
breaking catalogues and playlist navigation during the migration. Subsequent
work must move the remaining presentation states to Lua and add a device
acceptance pass before a final release is declared.
