# Third-party notices

## VitaIPTV media parser modules (MIT)

NuVita vendors a limited set of portable HLS, MPEG-TS demux and VOD container/index parser modules from [VitaIPTV](https://github.com/emrhky/VitaIPTV), copyright © 2026 emrhky, under the MIT License. The upstream license is retained at `third_party/vitaiptv/LICENSE`.

Imported source files:

- `third_party/vitaiptv/src/hls.c` and `include/hls.h`
- `third_party/vitaiptv/src/tsdemux.c` and `include/tsdemux.h`
- `third_party/vitaiptv/src/vod.c` and `include/vod.h`

Only these parser/demux modules are included. VitaIPTV's application UI, playlist/account code, player worker, custom HTTP client and mbedTLS transport have **not** been imported. In particular, its HTTPS transport disables peer verification and is not acceptable for NuVita. The vendored modules are built into the host test target only at this stage; no playback claim is made.


## Outfit typeface (SIL Open Font License 1.1)

NuVita bundles the Outfit variable typeface by The Outfit Project Authors, sourced from Google Fonts. The font is included at `assets/fonts/Outfit-Variable.ttf`; its full SIL Open Font License 1.1 text is included at `assets/fonts/OFL-Outfit.txt`. Upstream: https://github.com/Outfitio/Outfit-Fonts
