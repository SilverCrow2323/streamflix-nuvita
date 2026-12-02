# Typography

NuVita uses **Outfit** for its in-app interface. It is a contemporary geometric sans-serif used by the independently developed Aniwatch Vita player as well; its rounded forms give the media interface a more distinctive streaming-app character while remaining readable at Vita UI sizes.

- Typeface: Outfit Variable (default Regular instance)
- Runtime: libvita2d's FreeType-backed `vita2d_load_font_file` / `vita2d_font_draw_text`
- Bundled path: `app0:/assets/fonts/Outfit-Variable.ttf`
- License: SIL Open Font License 1.1; see `assets/fonts/OFL-Outfit.txt`
- Fallback: system PGF if the bundled TTF cannot be loaded

The VPK packages the font and license under `assets/fonts/`. The font is loaded locally; no network access is required. UI size values are mapped to pixel sizes at the single text-rendering helper so the existing layout keeps its hierarchy.

The user has confirmed that an earlier VPK launches and works on their physical PS Vita. The Outfit change requires a fresh VPK build and an on-device readability check, especially for footer hints, accented Italian text and long descriptions.
