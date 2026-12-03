# IPTV Presets

Streamflix NuVita includes a curated directory of public playlist indexes from
[iptv-org/iptv](https://github.com/iptv-org/iptv). The presets point to upstream
M3U files; NuVita does not bundle channel streams or redistribute video.

## Preset groups

- **Worldwide** — complete public index.
- **Country** — country index, Italy and the user-supplied InTheMix Italy playlist.
- **Category** — news, documentary, movies, series, sports, kids, music, culture and education.
- **Language** — language index, Italian and English.
- **Region** — Europe and worldwide.

The URLs are maintained upstream and playlist contents can change without a NuVita
release. The canonical index and complete generated playlist directory are
published by iptv-org. See [PLAYLISTS.md](https://github.com/iptv-org/iptv/blob/master/PLAYLISTS.md).

## Planned Vita workflow

1. Open **IPTV** from the main navigation.
2. Browse presets by group or search the preset/channel catalogue.
3. Preview playlist metadata and channel count before importing.
4. Import selected playlists into a bounded local cache; allow refresh and removal.
5. Parse M3U entries into normalized live-channel records, including tvg-id, tvg-name, language, country, group, logo and channel-level EPG metadata.
6. Extract playlist-level url-tvg/x-tvg-url and per-channel tvg-url values; accept only absolute HTTP(S) EPG URLs.
7. Parse XMLTV programme data and match channels by tvg-id (name matching only as a fallback).
7. Open a channel only when the stream is reachable and compatible with the native
   playback backend; show unsupported codecs/protocols explicitly.

The current registry is a data catalogue. M3U metadata parsing extracts advertised EPG URLs, but XMLTV downloading, programme parsing and on-screen now/next data are still pending. Remote playlist loading, HLS playback and every listed channel are not guaranteed to be operational.

## Rights, safety and reliability

- Publicly reachable does not automatically mean freely licensed in every territory.
  Users must check the broadcaster's terms and local law.
- No paid, private, credential-gated or DRM-protected playlist is bundled.
- Treat playlist metadata, logos, EPG URLs and stream URLs as untrusted input.
- Enforce HTTPS URL policy, bounded downloads, redirect limits and timeouts.
- Never bypass DRM, paywalls, login checks or access controls.
- Upstream availability, geoblocking and channel ownership are not guaranteed.

## Source and attribution

- Playlist source: [iptv-org/iptv](https://github.com/iptv-org/iptv).
- Additional Italy playlist: InTheMix URL supplied by the user; third-party content, not affiliated with NuVita.
- Upstream describes its playlist collection as CC0; individual stream rights remain
  with their respective broadcasters. NuVita links to the generated public playlists
  rather than copying the upstream channel database.

