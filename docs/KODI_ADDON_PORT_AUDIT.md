# Kodi addon source audit: S4Me and GROOVE360

Audit date: 2026-12-04
Targets: Dropbox folders `/S4Me` and `/GROOVE360`.

This document records a compatibility review for the native PS Vita / VitaSDK
application. It is not a claim that upstream streaming endpoints are live or
that their content is authorized for redistribution.

## Inventory

### S4Me

The uploaded folder contains 18 filesystem entries. It is a small Kodi addon
bootstrap/updater snapshot, not the complete Stream4Me provider/channel tree.
It includes `default.py`, `downloader_service.py`, Kodi UI/configuration
helpers and `dependencies/scrapertools.py`.

Portable ideas:
- bounded text extraction helpers (single/multiple regex matches);
- explicit separation between UI bootstrap and provider modules;
- language resources and configuration organization.

Not portable as-is:
- Kodi APIs (`xbmc`, `xbmcaddon`, `xbmcvfs`, dialogs and special paths);
- updater behavior that downloads and replaces a Kodi addon directory;
- Python runtime and its dependency tree.

The S4Me `addon.xml` declares GNU GPL v3. No S4Me source was copied into the
Vita application in this pass.

### GROOVE360

The uploaded folder contains 126 filesystem entries. The most relevant modules
are:
- `resources/modules/httpclient.py` and `UA.json`: request headers, per-client
  User-Agent, timeout and redirect-capable requests session;
- `resources/modules/item_parser.py`: Kodi XML item/dir parsing and queued
  parsing;
- `resources/modules/thegroove/epg.py` and `epg_light.py`: XMLTV download,
  decompression, programme indexing and channel-name matching;
- `thegroove_resolvers.py`: resolver dispatch and stream URL normalization;
- `panel_api.py` and `portal_api.py`: Xtream-style and Stalker/MAG portal APIs;
- `acestream_http_api.py`: local AceStream engine integration and an HTTP
  proxy for manifests/segments;
- `player_overlay.py`: Kodi playback overlay and engine statistics.

Portable design observations:
- retain request headers (User-Agent, Referer, Cookie) with each stream descriptor;
- process redirects and response status explicitly;
- treat each playlist's XMLTV source as an independent namespace;
- keep parsing/network work off the UI thread;
- normalize resolver output before handing it to the player.

Not suitable for a direct Vita port:
- Kodi Python APIs and Kodi plugin URLs;
- AceStream/Plexus/F4M engine and local threaded proxy assumptions;
- Stalker/MAG device-emulation/account handshake flow;
- Kodi's dynamic Python `exec`/`eval` resolver scripts;
- Python requests/websocket/DoH dependency stack;
- insecure TLS workarounds or hard-coded service credentials/tokens.

## Licensing and provenance gate

S4Me's addon metadata declares GPL-3.0.

GROOVE360's `LICENSE` file contains GPL-3.0 text, but its `addon.xml` declares
"Attribuzione - Non commerciale - Non opere derivate Internazionale"
(CC BY-NC-ND). These declarations conflict. Until the upstream maintainer or
repository history clarifies which terms apply to each source file, NuVita will
not copy, translate, or distribute GROOVE360 implementation code. Its
architecture and protocol behavior may be used as research input for
independently written native implementations. The uploaded `token.json` is
not imported or used.

## NuVita changes made from this review

- The Vita HTTP client already uses Vita-native HTTP/SSL APIs, enables automatic
  redirects, supports per-request headers, and verifies TLS certificates.
  The Kodi Python HTTP client is therefore a reference, not a dependency.
- IPTV channel parsing already retains per-channel/global EPG URL metadata,
  User-Agent and Referer.
- Fixed EPG attachment so each distinct XMLTV URL in a playlist is fetched once
  and matched only to channels that declare that same URL. This replaces the
  previous single-first-feed behavior.
- Added a host regression test proving that per-channel `tvg-url` overrides
  the global `url-tvg` source while channels without overrides inherit it.

## Follow-up priorities

1. Validate the multiple-EPG behavior with representative public XMLTV files.
2. Add diagnostics that distinguish playlist download, M3U parse, EPG fetch,
   unsupported stream protocol and playback backend errors.
3. Keep IPTV playback descriptors carrying User-Agent and Referer through the
   player boundary; verify this with the optional Vita FFmpeg backend and a
   physical console.
4. Evaluate individual GROOVE360 resolver ideas only after protocol, endpoint,
   TLS, licensing and Vita-runtime review. Do not port AceStream/MAG internals
   as a shortcut.

## Verification boundary

The code changes are committed to `main`, but they are not yet considered
verified until host CI and the VitaSDK package build pass. EPG behavior on a
physical Vita and playback of any external channel remain unverified.
