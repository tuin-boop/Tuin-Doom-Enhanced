# Tuin Engine - QuakeVR Impact Marks, Ground Craters and Netmode

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## QuakeVR scorch and bullet marks

Cosmetic blast craters now receive QuakeVR-style scorch marks on floors, ceilings and walls. Floor marks continue across adjoining sectors and exposed step faces, with 80% floor strength and 50% wall strength.

Bullet marks now use QuakeVR's procedural chipped-pit style, including jagged cracks, light dust halos and debris flecks. Three scorch variants and five bullet-chip variants are generated and cached. Their material-modulating blend preserves the surface texture, room lighting and flashlight response. Original Quake textures are not required. [Impact details](../../CARVED-IMPACT-DENTS.md).

## Ground craters from monster hits

Projectile impacts on actors leave a cosmetic crater and scorch on nearby solid ground, including lethal hits. Rocket impacts must be within 64 map units of the floor; smaller supported monster projectiles use a 48-unit reach and their existing 75% crater size. The collision point is captured before damage can kill or move the victim. The same explosion cannot also stamp an unrelated wall behind it. Liquid, sky and real-destruction exclusions remain in place.

## One rocket explosion

When **QuakeVR rocket explosions** is enabled, it replaces the original player-rocket explosion sprite or voxel. Flying rockets, damage and other projectiles keep their normal behavior. Switching the option off restores the original blast. [Explosion details](../../QUAKEVR-ROCKET-IMPACTS.md).

## Local respawning with netmode

Open the console with **~** and type **netmode** or **netmode on**. After dying, press **Use** to respawn at the original map start with fresh health and a pistol. Collected keys and world/level progress remain intact; a monster camping the start is cleared. This does not start a network session or add players.

Use **netmode off** to restore normal single-player restarts. The mode starts off for a new game and remains a session setting without changing disk-save formats. Actual multiplayer, vanilla demos and scored Arcade runs reject the command. Rewind captures the mode, and clean-run recordings retain it; older recordings remain readable. Tab in the console lists the command.

## Validation

The full Release build passed across all targets, and all 97 registered checks passed. Coverage includes native death/Use/respawn, occupied spawn clearing, console commands and guards, actual lethal monster impacts, distant-hit exclusions, floor/step and wall wrapping, procedural dust/fleck cells, material-preserving lighting, rocket rendering, save/load, clean runs, rewind and shader compilation. Floor captures were inspected with and without MSAA, plus tech and red-wall captures. The release executable matches the locally installed package and passes bundled launcher checks.

## Credits

The procedural cells adapt QuakeVR's `Quake/vr/vr_decals.cpp` and its random stream, by Vittorio Romeo and contributors, under GPL-2.0. The source and credit are retained in `platform/scene3d/quake_impact_marks.inc`. See the [third-party notices](../../licenses/THIRD_PARTY.md) and [QuakeVR licence](../../licenses/QUAKEVR-GPL-2.0.txt).
