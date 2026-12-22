# Tuin Engine — Flying F5 Head and Sprite Feet Fix

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial Doom game data and VoxelDoom are not bundled.

## Monster feet during hits

Fixed monster sprites briefly sinking their feet into dry floors during hit flinches. The flinch renderer now uses the same floor-fitted sprite origin as the ordinary sprite. Original Doom patch offsets can extend below an actor's origin; the separate flinch drawing path had ignored the existing floor correction.

This changes visual placement only. Fluid Monsters movement, actor collision, voxel pivots, intentional liquid foot clipping and corpse/fall placement are unchanged. [Details](SPRITE-HIT-FLINCH-GROUNDING.md).

## Flying Doomguy in F5

The 3D head now flies smoothly around the full screen in the **F5 cheats menu**, including widescreen margins. Ten varied routines add full turns, barrel rolls, somersaults, double spins, wiggles, nods, figure-eights, twisting rolls, bounces and backward glances. Routines vary direction and ease in and out while the head keeps moving. The animation uses the display clock and cosmetic randomness, and does not intercept menu controls.

The title screen shows matching tilted **F4 FOR OPTIONS** and **F5 FOR CHEATS (INGAME)** hints, fitted to the left margin. The F4 helper and main-menu head retain their own behavior. [Options and helper details](../../RETRO-OPTIONS-MENU.md).

## Validation

The sprite-grounding check covers 120 combinations: five monster types, eight viewing directions and three interpolation fractions, using actual hit-flinch impulses and rendered geometry. The F4 menu, title-screen branding, save/load and full-rewind checks also pass. Rendered captures confirm the flying head and complete shortcut wording. The bundled launcher checks passed, and the uploaded executable is the same verified package installed locally.

This release includes the previous Doom II keyed-door shield fixes and Destruction 2.0 switch-shield defaults. Source is available at the release tag; **SHA256SUMS.txt** accompanies the executable and licence/attribution downloads.
