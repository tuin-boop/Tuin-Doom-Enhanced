# Tuin Engine - Carved Impacts, HUD Fixes and Gun Fumes

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## Cosmetic carved impacts

Enable **F4 > Destruction > Carved impact dents (cosmetic)**, or select it in the F1 guide. It defaults off and requires **Breakable surfaces off**. These are texture-based recesses: collision, geometry, damage and navigation stay unchanged.

Bullets leave small, irregular chips with dark puncture centres and lit material around them. Rockets and barrels leave larger bowls with raised lips. Craters sample and distort the struck surface's own texture as your viewing angle changes.

Wall rocket craters use the same profile as floor craters and continue across connected solid linedefs and corners. Each face retains its own texture alignment. An irregular black rocket scorch overlays wall craters at half opacity. The crater material responds to the flashlight and dynamic lights with wall occlusion checks.

Animated/scrolled walls, liquids and sky are excluded. Rendering is limited to 256 marks, within 1024 map units; connected-wall traversal is capped at 64 faces. Nearby repeated hits replace marks instead of stacking. Rewind restores their state. [Details and credits](../../CARVED-IMPACT-DENTS.md).

## Retro HUD fixes

The Retro HUD overlay renders at native detail, with corrected face placement in the widescreen bar. The full-bar weapon framing shows more of the gun. The minimal layout uses percentage values and hides zero armour. Existing HUD styles remain available. [Details](../../DOOM-RETRO-HUDS.md).

## Visible gun fumes

Weapon smoke now uses a shorter near-camera fade, so muzzle and barrel fumes remain visible close to the player. Soft intersections against walls and ceilings remain. Small-arms room haze still builds with repeated fire and lingers for 25 seconds, or 30 seconds for shotguns.

## Validation

All 96 registered release tests passed, including GPU shader compilation, impact colours, linedef/corner continuity, rewind, HUDs, doors and bundled startup. Rendered checks cover flashlight illumination, textured bullet chips and a rocket crater spanning a real map corner. The package is verified against the native executable and tested through the bundled launcher.

## Credits

The carved profile adapts QuakeVR code by Vittorio Romeo and contributors under GPL-2.0. See [third-party notices](../../licenses/THIRD_PARTY.md) and [licence](../../licenses/QUAKEVR-GPL-2.0.txt). The other features and credits from the [earlier December 20 release](RELEASE-2026-12-20-FLASHLIGHT-SMOKE.md) are retained.
