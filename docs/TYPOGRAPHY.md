# Typography

NuVita uses **Outfit** for its in-app interface. It is a contemporary geometric sans-serif used by the independently developed Aniwatch Vita player as well; its rounded forms give the media interface a more distinctive streaming-app character while remaining readable at Vita UI sizes.

- Typeface: Outfit Variable (default Regular instance)
- Runtime: libvita2d's FreeType-backed `vita2d_load_font_file` / `vita2d_font_draw_text`
- Bundled path: `app0:/assets/fonts/Outfit-Variable.ttf`
- License: SIL Open Font License 1.1; see `assets/fonts/OFL-Outfit.txt`
- Fallback: system PGF if the bundled TTF cannot be loaded

The VPK packages the font and license under `assets/fonts/`. The font is loaded locally; no network access is required. UI size values are mapped to pixel sizes at the single text-rendering helper so the existing layout keeps its hierarchy. The renderer now uses a dark offset edge and a six-pass 3x2 foreground overprint to thicken strokes; the UI size mapping has been increased to 120%, and the muted text palette has been raised close to white. This is a code-level contrast improvement, not yet a substitute for checking the result on the physical OLED.

The user has confirmed that an earlier VPK launches and works on their physical PS Vita. The latest stronger text-rendering change has not yet passed a new VitaSDK build or physical-console check. Verify footer hints, accented Italian text, long descriptions and clipping before calling typography complete.
