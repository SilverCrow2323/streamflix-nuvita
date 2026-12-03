# IPTV Presets

Streamflix NuVita includes a curated directory of public playlist indexes from
[iptv-org/iptv](https://github.com/iptv-org/iptv). The presets point to upstream
M3U files; NuVita does not bundle channel streams or redistribute video.

## Preset groups

- **Worldwide** — complete public index.
- **Country** — country index and Italy.
- **Category** — news, documentary, movies, series, sports, kids, music, culture and education.
- **Language** — language index, Italian, Spanish and English.
- **Region** — Europe and worldwide.

The URLs are maintained upstream and playlist contents can change without a NuVita
release. The canonical index and complete generated playlist directory are
published by iptv-org. See [PLAYLISTS.md](https://github.com/iptv-org/iptv/blob/master/PLAYLISTS.md).

## Planned Vita workflow

1. Open **PROVIDERS** and choose IPTV Org / IPTV Spain for the native provider flow, or open **IPTV** from the main navigation for the full preset directory.
2. Browse presets by group or search the preset/channel catalogue.
3. Preview playlist metadata and channel count before importing.
4. Import selected playlists into a bounded local cache; allow refresh and removal.
5. Parse M3U entries into normalized live-channel records.
6. Display EPG availability when a playlist advertises an XMLTV source.
7. Open a channel only when the stream is reachable and compatible with the native
   playback backend; show unsupported codecs/protocols explicitly.

IPTV Org Italy, IPTV Spain and the category/language aliases also appear in the provider browser. They share the bounded M3U loader and expose direct HTTPS HLS channels to the native player when the channel URL and codecs are supported. This does not guarantee every channel is reachable or licensed in every territory.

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
- Upstream describes its playlist collection as CC0; individual stream rights remain
  with their respective broadcasters. NuVita links to the generated public playlists
  rather than copying the upstream channel database.

