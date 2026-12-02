# UI runtime decision

Reviewed: 2026-12-02

## Decision

Keep the production application UI in C with VitaSDK and vita2d for the current release track. Do not replace the existing UI with Lua before the native catalogue and playback work is complete.

## Why

- The current application already has a native VitaSDK lifecycle, controller input, asynchronous metadata worker and vita2d rendering.
- A Lua rewrite would add an interpreter/runtime, a C/Lua bridge for TMDb, filesystem persistence, worker lifecycle and playback status, plus another packaging and compatibility surface.
- Lua interpreters exist for Vita, but they are separate projects with separate licenses and runtime assumptions. They are not drop-in UI libraries for this executable.
- The player backend is the dominant technical risk. Rewriting the UI now would delay the work that determines whether NuVita can actually play media.

## Reconsideration path

After a stable native player exists, evaluate an optional scriptable presentation layer only if it can be sandboxed and kept separate from networking, credentials, storage and decoder ownership. The native C layer must remain authoritative for:

- HTTPS policy and credentials;
- provider requests and bounded parsing;
- file persistence and cache limits;
- worker/thread lifecycle;
- playback backend and decoder ownership;
- controller focus and application shutdown.

A Lua/theme layer must never be able to disable TLS verification or bypass provider/source authorization.

## Current UI status

The native UI provides HOME, FILM, SERIE, RICERCA, PREFERITI and PROVIDER tabs; controller-driven search, title details, TV seasons/episodes, favorite toggling and movie/TV discovery pagination. Genre/category navigation, people pages, a final visual polish pass and physical-console usability testing remain open.
