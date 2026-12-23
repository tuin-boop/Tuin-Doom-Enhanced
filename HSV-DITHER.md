# HSV Dither

Open **F4 > Advanced options > Display > HSV Dither**. The effect defaults **off**, and all three appearance presets turn it off. Enabling or adjusting it marks the preset Custom. Settings persist in the existing graphics configuration.

This is a native port of the user-supplied **HSV Dither 1.3 by Immorpher**. The original PK3 is not required at runtime. Original shader, README and upstream algorithm credits are retained in `duct-tape-doom-main/assets/hsv-dither/`.

| Control | Default | Range |
| --- | --- | --- |
| Brightness | 2 | 0–5 |
| Saturation | 2 | 0–5 |
| Banding curve | 2 | 0.1–20 |
| Brightness levels | 24 | 2–64 |
| Brightness dither | Scanline | 13 patterns |
| Colour levels | 24 | 2–64 |
| Colour dither | Motion noise | 13 patterns |
| Dither scale | 2 | 1–32 display pixels |

Patterns: Bayer 2x2, Bayer 8x8, static noise, motion noise, scanline, checker, magic square, grid, ILG noise, Tate, zigzag, diagonal and none. Brightness and colour use independent choices. Brightness/saturation at 1 leave those channels unchanged; None uses ordinary band rounding.

The shader keeps the supplied RGB/HSV conversions, non-linear brightness curve, quantization and pattern thresholds. Motion noise follows game ticks. It runs after scene lighting, bloom and any palette/Retro pixel presentation, before photo styling and flash. It affects the scene and weapon while preserving HUD coverage and the later menu overlays. Scale refers to drawable pixels and remains independent of the scene resolution setting. Retro rendering and the PS2-style filter can be combined with it.

When off, the HSV branch is bypassed. Safe option ranges prevent zero band divisors or a zero curve. No gameplay, collision, saves or random-number generation is changed.
