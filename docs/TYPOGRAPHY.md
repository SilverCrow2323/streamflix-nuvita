# Typography

NuVita uses **Outfit** for its in-app interface. It is a contemporary geometric sans-serif used by the independently developed Aniwatch Vita player as well; its rounded forms give the media interface a more distinctive streaming-app character while remaining readable at Vita UI sizes.

- Typeface: Outfit Variable (default Regular instance)
- Runtime: libvita2d's FreeType-backed `vita2d_load_font_file` / `vita2d_font_draw_text`
- Bundled path: `app0:/assets/fonts/Outfit-Variable.ttf`
- License: SIL Open Font License 1.1; see `assets/fonts/OFL-Outfit.txt`
- Fallback: system PGF if the bundled TTF cannot be loaded

The VPK packages the font and license under `assets/fonts/`. The font is loaded locally; no network access is required. UI size values are mapped to pixel sizes at the single text-rendering helper so the existing layout keeps its hierarchy. The renderer uses a crisp one-pixel dark outline with a single foreground pass to preserve letter counters and avoid muddy overprinting; the UI size mapping is 120%, and the muted text palette is near-white. This is a code-level contrast improvement, not yet a substitute for checking the result on the physical OLED. The boot splash uses the repository PNG `streamflix-nu-vita_nulogo.png`, packaged at `app0:/assets/fonts/streamflix-nu-vita_nulogo.png`; the renderer contains the image proportionally within the splash's logo area.

The user has confirmed that an earlier VPK launches and works on their physical PS Vita. The latest stronger text-rendering change has not yet passed a new VitaSDK build or physical-console check. Verify footer hints, accented Italian text, long descriptions and clipping before calling typography complete.
