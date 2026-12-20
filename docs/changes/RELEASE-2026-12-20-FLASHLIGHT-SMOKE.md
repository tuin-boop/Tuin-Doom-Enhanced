# Tuin Engine - Retro HUDs, Handheld Flashlight and Lingering Smoke

Download **Tuin-Engine.exe**, the single Windows executable containing the
launcher, engine and bundled native Fluid packages. Supply your own compatible
IWAD. Commercial game data and VoxelDoom are not bundled.

## Handheld flashlight

Hold **F** for 0.3 seconds to equip or put away the flashlight. A tap still
toggles bullet time. The original QuakeVR model and full-colour skin sit low
on the right, with slow, gentle sway in both directions and no spring bounce.
The model and beam follow ordinary mouse-look together.

The lens casts a bright core, softer outer beam and faint spill, with room
shadows and a subtle air cone. Your weapon lowers while the light is equipped;
shooting, reloading and tricks stay blocked until it is put away. Selecting
a weapon number also puts the light away and switches to that weapon.

Adjust **F4 > Lighting > Flashlight and shadows > Handheld flashlight sway**.
Clean-run recordings preserve the new weapon suppression behavior, and the
flashlight supports rewind. [Details](../../HANDHELD-FLASHLIGHT.md).

## Optional QuakeVR rocket explosions

Enable **F4 > Environment > Blasts and rubble > QuakeVR rocket explosions**.
It starts off. Fireballs, smoke, sparks and rock particles use the original
QuakeVR textures. Glowing fragments use its original debris mesh and leave
flame and smoke trails, with a limited number of small orange lights.

The original Doom impact animation stays visible, including a supplied voxel
replacement. The rocket's flight plume is retained. Damage, ammo use and
Doom's explosion sound are unchanged. This is a native effect adaptation;
no VR runtime or Quake installation is required.
[Details](../../QUAKEVR-ROCKET-IMPACTS.md).

## Smoke that builds up and clears naturally

**Indoor smoke buildup** now defaults on, including after resetting settings.
Rockets and exploding barrels produce the same lingering room haze. Shotguns
and other guns emit smaller whiffs; rapid-fire weapons add less per shot.
Classic and Fluid weapon models both support it.

Pistol and chaingun smoke lasts 25 seconds after the last nearby shot;
shotgun smoke lasts 30 seconds. Repeated fire increases the density, within
particle and opacity limits, rather than disappearing after a few seconds.
It gradually clears when firing stops.

The haze uses the newer QuakeVR smoke texture. Smoke fades against scene
depth at walls, ceilings, floors and actors, and when approaching the camera,
reducing the straight edges of intersecting particle billboards. Single-sample
rendering and MSAA are supported. Imported textures have separate identifiers
from impact glows, fixing an alias that could select the wrong image.

## Doom Retro HUDs and hit blood colours

**F4 > Display > View > HUD style** now includes **Doom Retro minimal** and
**Doom Retro widescreen**. Minimal uses small transparent corner icons and
numbers. Widescreen uses Doom Retro's original extended status-bar artwork,
with live face, health, armour, weapon slots, keys and ammo reserves. Both are
also selectable in the F1 guide. Existing HUD styles remain available.
[Details and credits](../../DOOM-RETRO-HUDS.md).

Cacodemon hit blood is blue; Baron and Hell Knight hit blood is green.
The original sprite frames, software renderer and supplied voxel blood
replacements now use the appropriate colours, with both blood styles.
External voxel palettes also receive tinting outside Retro's original red ramp.

## Teleporter appearance and defaults

- Preview rims now use green pixel cells and drifting green particles.
- The destination preview retains its resolution and filtering.
- Footsteps now default off and remain switchable in F4.
- The F1 guide contains the new flashlight and explosion controls.

All previous Destruction 2.0, sliding-door, secret-wall, rewind and replay
features remain available. Existing profile/save folder names are retained.

## Validation

The full native release build passed all 94 registered tests; all four shared geometry contract tests also passed.

The new HUD checks cover live values and opaque, aligned background artwork
at 4:3, widescreen and ultrawide widths. Rendered 16:9 captures were inspected.
Blood checks cover every hit sprite frame, software translation tables and
24 voxel frame/type/style combinations on both GPU and CPU voxel paths.

## Credits and source

The flashlight and explosion assets are from QuakeVR by Vittorio Romeo and
contributors. Original assets, editable flashlight source, regeneration tools
and GPL-2.0 notices are included in the repository. See
[third-party notices](../../licenses/THIRD_PARTY.md) and
[QuakeVR licence](../../licenses/QUAKEVR-GPL-2.0.txt).
