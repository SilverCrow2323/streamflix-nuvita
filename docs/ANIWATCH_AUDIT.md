# Aniwatch Vita — source audit

Audit date: 2026-12-02

## Source examined

- Repository: https://github.com/sadports102/aniwatch-vita
- Branch: `main`
- Audited source snapshot: commit `9a0897022033858f9482e2b187a96f6e9469e692` (2026-11-21)
- Published release visible in the repository: `V0.1.0`
- Repository license: MIT
- Main implementation: one large `main.c` translation unit (about 150 KB at the inspected snapshot)

The public source snapshot and its release README are the basis of this audit. Community posts dated 2026-11-30 describe a later online-streaming development build, but that newer streaming implementation is not present in the inspected `main` source or the published V0.1.0 release. It is therefore treated as an unverified development update, not as code available for integration. The inspected `main.c` also defines `APP_VERSION` as `v1.0.0` while the README and published release identify the app as `0.1.0`; this version-label mismatch should be resolved upstream before treating build metadata as authoritative.

## What Aniwatch actually implements in the inspected source

### Library and metadata

- Local library rooted at `ux0:data/aniwatch/`, split into `anime/` and `movies/`.
- Show folders can contain season subfolders; the scanner merges those seasons into one show.
- Local `cover.jpg`, `banner.jpg` / `fanart.jpg`, and `info.txt` metadata are supported.
- The online metadata UI can search Kitsu, TMDb, or both through a project-hosted Cloudflare Worker endpoint.
- Metadata and artwork retrieval are separate from video playback. The app does not expose a public anime episode stream resolver in this source snapshot.

### Playback

- The inspected player opens local file paths using `sceAvPlayerAddSource`.
- The README documents MP4 with H.264 video (up to 960×544) and AAC audio; soft subtitles are not supported and subtitles must be burned into the video.
- The app supplies custom AVPlayer memory callbacks, allocates video-frame memory with Vita memory blocks/CDRAM where possible, and uses a separate audio-output worker around `sceAudioOut`.
- Player UI includes pause, seek, volume, previous/next episode and touch controls.
- Progress is saved per file; a Continue Watching row, resume behavior, intro/outro markers, skip modes and next-episode countdown are implemented.
- The published README documents auto-next across seasons. The inspected `player_open` / `pl_prev_next` implementation is a useful reference for episode progression and resource lifecycle.

The repository README and code snapshot do **not** establish working online video playback. A Reddit development update from 2026-11-30 claims an online MP4 stream path, later resolution support and subtitle work, but those changes are not in the audited public `main` source. See the discussion: https://www.reddit.com/r/VitaPiracy/comments/1y95xds/aniwatch_update_2_close_to_a_new_release/

### UI and typography

- SDL2 renderer with SDL2_image and SDL2_ttf.
- Dark library UI with purple accent, animated panels/cards, poster/banner art, touch hit targets and controller navigation.
- Outfit is bundled in regular and bold TTF files under the app resources, with its SIL Open Font License.
- NuVita has adopted Outfit as its bundled UI typeface, while retaining its own Vita2D rendering and screen/navigation design.

### Networking and trust boundary

- Metadata networking uses libcurl and a bundled CA certificate file; the source sets `NET_INSECURE 0` and supplies `CURLOPT_CAINFO`.
- The source enables `CURLOPT_FOLLOWLOCATION 1`. NuVita will not copy this policy as-is: our metadata transport deliberately disables automatic redirects to avoid forwarding credentials across hosts.
- The metadata service is a project-operated endpoint. Availability, rate limits, API compatibility and image proxy behavior depend on that service.
- The source contains an opt-in insecure TLS compile-time switch. NuVita will not enable or reproduce insecure TLS behavior.

## Build dependencies and integration cost

Aniwatch's CMake target links SDL2, SDL2_ttf, SDL2_image, FreeType, curl, OpenSSL, image codecs, compression libraries, Vita AVPlayer, audio, touch and related system stubs. The main implementation is monolithic and combines UI, library scanning, metadata networking, persistence, audio and playback in one file.

Although the repository is MIT-licensed, importing the whole application would add a second UI/rendering stack, duplicate catalogue and persistence systems, and tightly couple NuVita to Aniwatch's metadata worker and filesystem layout. That is not a good architectural fit.

## What NuVita should reuse as engineering references

1. **Hardware player lifecycle:** AVPlayer initialization, custom memory allocation, frame retrieval and orderly teardown.
2. **Audio worker design:** separate audio output loop and format-change handling.
3. **Per-episode progress model:** durable position/duration records, watched threshold and resume prompt.
4. **Episode UX:** intro/outro timestamps, manual/automatic skip, countdown and next-episode behavior.
5. **Media library UX:** Continue Watching, season grouping, artwork and detail hierarchy.
6. **Outfit typography:** already adopted by NuVita in the current branch.

## What must not be claimed or copied yet

- Do not claim online streaming based only on the 2026-11-30 social post; inspect the corresponding released source when it becomes public.
- Do not claim external subtitle support; the inspected release supports burned-in subtitles only.
- Do not assume 1080p or arbitrary H.264 profiles work on Vita hardware; the published release states up to 960×544 and its code should be tested against exact codec/profile constraints.
- Do not copy its metadata Worker as a NuVita provider. It is an app-specific service, not a stable public API contract.
- Do not copy the whole monolithic `main.c`; extract and reimplement small, well-defined patterns behind NuVita's own interfaces.

## NuVita integration plan

- Keep the existing native Vita2D interface and TMDb catalogue.
- Implement a modular local MP4 playback proof-of-concept behind `include/streamflix/playback.h`, using AVPlayer lifecycle patterns as reference. This should be the first player milestone before any network stream source.
- Add a separate, bounded source-I/O abstraction for progressive HTTP and HLS only after local playback, pause, seek, audio synchronization and cleanup are stable.
- Add viewing history/resume and season/episode continuation as independent modules, with crash-safe persistence and tests.
- Consider a user-selected local library path as an additional content source, without making local-file playback dependent on Aniwatch's folder convention.
- Revisit the later Aniwatch streaming code only when the author publishes the implementation and its license/dependency state can be audited.

## References

- Aniwatch source: https://github.com/sadports102/aniwatch-vita
- Aniwatch release: https://github.com/sadports102/aniwatch-vita/releases/tag/V0.1.0
- Brewology listing: https://store.brewology.com/vita/aniwatch/
- 2026-11-30 development update: https://www.reddit.com/r/VitaPiracy/comments/1y95xds/aniwatch_update_2_close_to_a_new_release/
