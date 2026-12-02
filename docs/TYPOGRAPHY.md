# Typography

NuVita uses **Inter** for its in-app interface. Inter is designed for screen UI and has a large x-height, which keeps labels and synopsis text legible on the Vita's 960×544 display.

- Typeface: Inter Variable (default Regular instance)
- Runtime: libvita2d's FreeType-backed `vita2d_load_font_file` / `vita2d_font_draw_text`
- Bundled path: `app0:/assets/fonts/Inter-Variable.ttf`
- License: SIL Open Font License 1.1; see `assets/fonts/OFL.txt`
- Fallback: system PGF if the bundled TTF cannot be loaded

The VPK packages the font and license under `assets/fonts/`. The font is loaded locally; no network access is required. UI size values are mapped to pixel sizes at the single text-rendering helper so the existing layout keeps its hierarchy.

The user has confirmed that the current application VPK launches and works on their physical PS Vita. The Inter typography change needs a fresh VPK build and a quick readability check on-device, especially for the small footer hints and long Italian descriptions.
