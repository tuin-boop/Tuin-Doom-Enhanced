# Tuin Engine — BTSX Compatibility and F6 Patch Notes

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial Doom game data, VoxelDoom and Back to Saturn X are not bundled.

## Keep Tuin's menu with add-ons

Menu artwork and small Doom lettering now come from the base IWAD, so Back to Saturn X menu replacements no longer change Tuin's menu appearance. Controls and High Scores use the same base menu artwork. Normal add-on precedence remains for maps, world textures, music and in-game HUD assets.

Back to Saturn X Episode 1 was checked with both WAD parts loaded: six overridden menu resources were isolated while its MAP01 override remained active. Add-on files are not modified.

## Original BTSX skies

Back to Saturn X Episodes 1 and 2 now keep their original sky artwork. The enhanced-sky detector could mistake bright painted details for lit windows, generating unwanted city towers and replacement layers.

The exception recognizes all six composed sky variants by their artwork and dimensions. It does not depend on filenames or map slots. Other WADs retain their existing sky enhancements, including Doom II's actual city sky. [Sky details](BTSX-ORIGINAL-SKIES.md).

## F6 latest changes

The title screen now shows **F6 LATEST CHANGES** alongside the F4 and F5 hints. Press F6 from the title/menu screen to read the offline patch notes included with the build.

- Scroll using Up/Down, Page Up/Down, Home/End or the mouse wheel.
- Return with Escape, F6, right-click or the Back footer.
- Closing restores the prior pause state and menu without changing settings.
- F6 still performs quicksave during ordinary gameplay.

The notes cover the newest compatibility changes and recent menu, HUD, destruction, door-shield, flying-head and sprite-foot fixes. [Menu details](../../RETRO-OPTIONS-MENU.md).

## Validation

Checks passed for all six BTSX sky variants, unchanged source pixels, disabled generated layers/city classification, and all three stock Doom II skies as a control. The stock Doom I sky check also passed. Rendered captures were inspected for both BTSX episodes.

F6 opening, text wrapping, keyboard/mouse scrolling, closing and unchanged settings/pause passed with both the base game and BTSX Episode 1. Menu branding, key bindings, F4 options, the F1 guide, GPU save/load and bundled clean-run checks passed. The bundled launcher checks passed, and the release executable matches the locally installed package.

Source is available at the release tag; **SHA256SUMS.txt** accompanies the executable and licence/attribution downloads.
