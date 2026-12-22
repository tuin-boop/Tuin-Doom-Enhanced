# Tuin Engine — New Options Menu, Presets and Smoother Destruction

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial Doom game data and VoxelDoom are not bundled.

## Options and presets

**F4** now opens a compact page using the Doom font. Choose Standard, Classic or Explosive 2.0, change HUD style, Retro rendering, fullscreen or field of view, or open **Advanced options** for the complete settings catalogue and search. Manual changes show **Custom**. HUD changes preview immediately; discarding restores the original HUD. Field-of-view controls work in both directions. The title screen has a tilted **F4 FOR OPTIONS** prompt.

- **Standard** uses the saved December 22 appearance, with voxel models enabled.
- **Classic** uses original sprites, the centered classic status bar, palette colours and chunky pixels, with destruction and cosmetic craters off. It also disables Enhanced chaingun to restore normal firing speed and bullet capacity.
- **Explosive 2.0** starts from Standard with voxels, enhanced destruction and the new rocket explosion. Existing door and through-wall breach preferences are preserved.

Key bindings, field of view and display preferences remain separate from presets. Retro rendering starts off and offers 200- or 400-row scene pixels while keeping menus and HUD detail sharp. It is a presentation filter, not a reduction in geometry or GPU render-target work.

The supplied 3D Doomguy head appears in F4 with 48 rotating tips and in the main menu with small floating/dancing animations. It renders every display frame with antialiasing and perspective-correct texture sampling. [Options details](../../RETRO-OPTIONS-MENU.md).

## HUD and weapon fixes

**H** now cycles through three HUDs: minimal, full widescreen, and the original-width centered status bar. The third HUD leaves the game visible beside the bar. The final weapon-raise poses blend into the live ready position, removing the small upward jump after switching weapons with the classic HUDs. [HUD details](../../DOOM-RETRO-HUDS.md).

## Destruction and impacts

Destruction 2.0 spreads crater construction and wall/floor clipping over frames, and reuses unchanged crater sections. Geometry validation covers overlapping impacts, moving surfaces, save/load and rewind. These changes reduce bursts of work; large destruction scenes can still be demanding. [Destruction details](../../DESTRUCTION-2.0.md).

Only rockets project a nearby ground crater when hitting an actor. Imp fireballs and similar projectiles retain their direct wall/floor impacts without creating ground craters when hitting the player or another monster.

A shaking lag indicator appears after slow frames, with a five-second grace period after entering a level.

## Experimental Kamehameha cheat

Type **kamehameha** in the console to equip the BFG destruction-test effect. Left fire charges the ball, launches the visual beam at 8.24 seconds and triggers one spherical explosion at 14.09 seconds, synchronized with the supplied sound. Right-click skips charging for a short beam followed by the explosion. Moving during the beam cannot carve extra tunnels: damage happens only at the final explosion. The cheat starts off and is unavailable in multiplayer, vanilla demos, clean-run playback and scored Arcade play. [Cheat details](../../KAMEHAMEHA-CHEAT.md).

Source is available at the release tag. **SHA256SUMS.txt** accompanies the executable and licence/attribution downloads.

## Validation

All 104 registered checks have passed across the full run and targeted reruns after correcting an early-input font-initialization bug and missing isolated-audio test fixtures. Coverage includes shader compilation, presets and menus, HUDs, weapon interpolation, destruction staging and section reuse, impacts, Kamehameha timing, save/load, rewind, LAN, headless builds and bundled clean-run replay. The packaged launcher also verifies its embedded engine and bundled weapon packs before publication.
