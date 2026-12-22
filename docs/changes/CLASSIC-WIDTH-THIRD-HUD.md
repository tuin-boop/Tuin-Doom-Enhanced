# Classic-width third HUD

Added **Classic status bar** to F4 > Display > View > HUD style. It uses the original IWAD STBAR artwork at its centered 320-wide proportions, without the Doom Retro widescreen extension. The original widget layout, live face, keys, ammo and weapon placement remain. The classic bar overlays the full game view, so live scenery fills its side margins. Weapon clearance above the bar is retained. The widescreen HUD still reserves its full-width status area.

H now cycles Minimal -> Doom Retro widescreen -> Classic status bar -> Minimal. All three use the existing slide/fade transition and saved selection. Legacy HUD settings still migrate to Minimal. The startup guide includes the third choice.

Validation: gpu-retro-huds, gpu-kamehameha, gpu-handheld-flashlight, gpu-startup-guide, gpu-settings-search and gpu-startup-guide-main-menu passed. Expanded HUD checks cover all three settings, cycle/remapping/animation, classic source pixels, centered geometry at multiple display widths, no widescreen background in classic mode, status height and settings loading. A real 1280x720 classic screenshot was inspected for bar proportions, side margins, face and pistol placement. Build and bundled launcher checks passed.
