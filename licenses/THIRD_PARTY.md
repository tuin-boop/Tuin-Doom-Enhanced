# Third-party code and data

Duct-Tape DOOM is licensed under the GNU General Public License, version 3
([`../LICENSE`](../LICENSE)), with the attribution term in
[`NOTICE.txt`](NOTICE.txt). This file lists everything in the game that
comes from elsewhere, and its license.

| Part | Where | License |
| --- | --- | --- |
| Doom Liquid Texture Pack 6.7 by ProjectRemap, original splash base by Enjay | Embedded material maps and splash frames in `assets/liquid_maps.inc` and `assets/liquid_splashes.inc`, native shader adaptation in `platform/shaders/world/liquids.glsl` | [Author's pack](https://www.moddb.com/games/doom-ii/addons/doom-liquid-texture-pack) permits map and mod creators to use the texture pack in their own projects. |
| NashGore NEXT by Nash Muhandes, voxel models by Daniel "Cheello" Peterson | Optional external voxel pack, loaded by `platform/scene3d/nash_gibs.inc` | Player supplied. Neither NashGore pack is distributed here. |
| Doom Retro blood and corpse-gib routines and artwork, Brad Harding | `platform/scene3d/doomretro_blood.inc`, `linuxdoom-1.10/p_inter.c`, `assets/doomretro-blood/`; see [port notes](../DOOM-RETRO-BLOOD.md) | [GPL 3 or later](DOOM-RETRO-GPL-3.0.md) |
| Doom Retro HUD layouts and widescreen status-bar artwork, Brad Harding and contributors | `platform/scene3d/retro_hud.cpp`, `assets/doomretro-hud/`; see [HUD notes](../DOOM-RETRO-HUDS.md) | [GPL 3 or later](DOOM-RETRO-GPL-3.0.md) |
| DOOM source code, id Software | `linuxdoom-1.10/`, the base of the engine | GPL 2 or later, used here under GPL 3 |
| [SDL](https://libsdl.org/) 3.4.18 | downloaded by `CMakeLists.txt`, linked into the program | zlib, with the notices in [`SDL3-NOTICES.txt`](SDL3-NOTICES.txt) |
| [Nuked OPL3](https://github.com/nukeykt/Nuked-OPL3), Nuke.YKT | downloaded by `CMakeLists.txt`, linked into the program | GNU LGPL 2.1 or later |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont), Bernhard Schelling | downloaded by `CMakeLists.txt`, linked into the program | MIT |
| [GeneralUser GS](https://schristiancollins.com/generaluser.php) 2.0.3, S. Christian Collins | SoundFont downloaded by `CMakeLists.txt`, shipped in `soundfonts/` | its own license, allowing use in software ([`soundfonts/GeneralUser-GS-LICENSE.txt`](https://github.com/mrbumpy409/GeneralUser-GS/blob/main/documentation/LICENSE.txt)) |
| [Freedoom](https://freedoom.github.io/) 0.13.0 | game data in the downloads only, not in this repository | BSD 3-Clause |
| SADIE II measured HRTFs, University of York | `platform/audio/hrtf_kemar.inc`, `platform/audio/hrtf_ku100.inc`; resampled filters adapted from DERP | [Apache License 2.0](APACHE-2.0.txt), with [dataset attribution](SADIE-II-NOTICE.txt) |

**DOOM source.** id Software released the Linux DOOM source under the GPL on
3 October 1999, "either version 2 of the License, or (at your option) any
later version" (`doomsrc.zip` in the idgames archive, `source/`). This copy
started from id's GitHub repository, whose headers still named the 1997
"DOOM Source Code License"; they now carry the 1999 notice again.

**This Windows build.** SDL3 and the configured audio libraries are linked into the executable. Their notices are retained in this directory and the in-game F7 viewer. GeneralUser GS and Freedoom are optional upstream packaging components; neither is bundled in this Windows package. Supply your own compatible IWAD. The pinned dependency sources and build options are recorded in CMake and the source tree.

**Hash functions.** A few small integer hashes use published, public-domain
constructions: Chris Wellons' `lowbias32` and a two-round mixer from his
[hash-prospector](https://github.com/skeeto/hash-prospector) (Unlicense), and
the final mixing step of Austin Appleby's MurmurHash2 (public domain), plus
well-known multipliers from the literature (Knuth's multiplicative hash,
Teschner et al.'s spatial-hash primes, the Numerical Recipes generator).

**File formats.** The WAD, DeHackEd, BEX, MUS, MIDI and GENMIDI readers are
written from the format descriptions. Names those formats define, such as
DeHackEd's "Hit points" or BEX's `GOTARMOR`, appear exactly as patch files
spell them. The OPL music player is built from the Yamaha YMF262 register
manual and the Doom Wiki's GENMIDI and MUS pages; its behaviour is written up
in [`platform/audio/opl_music_spec.md`](platform/audio/opl_music_spec.md).

## This Windows native-port package

Tuin Engine is maintained by Tuin / tuin-boop, based on Duct-Tape DOOM/DERP by Robert Heidenreich. The original Duct-Tape attribution and GPL-3.0 notice are retained in NOTICE.txt. DOOM source by id Software remains GPL-2.0-or-later, used here under GPL-3.0.

The single EXE bundles FluidWeapons, FluidWeapons-SFX and FluidMonsters, including their original notices and credits. Native ports adapt their animations and effects. mickromash and the original archive contributors are credited in the supplied FluidWeapons files. FluidMonsters retains its GPL-3.0 notice and identifies the UZDoom monster state tables. No general ZScript runtime is implied. Artwork and sound credits do not relicense individual media assets.

Additional libraries include miniz (RAD Game Tools, Valve Software and contributors), stb_image/stb_vorbis (Sean Barrett and contributors), and dr_mp3 (David Reid), with their supplied notices in this directory and source in `duct-tape-doom-main/third_party`. Fluid particle/decal artwork derived from UZDoom and Smooth Doom/TuinRPG impact effects retain their source attribution in the asset credit files.

The in-game **F7 CREDITS / LICENCES** screen is available from the title/menu; gameplay F7 remains Screenshot. Full original notice files, including archive credits, are embedded with the EXE. The readable project overview is [CREDITS.md](../CREDITS.md). [TUIN-NOTICES.zip](TUIN-NOTICES.zip) contains the original notice materials and a manifest. The engine's GPL does not relicense supplied media or commercial game data.

## QuakeVR rocket explosion assets and adaptation

Original explosion, smoke, spark, rock and fire textures, molten debris MDL
and palette are from QuakeVR by Vittorio Romeo and contributors, under its
GPL-2.0 licence (QUAKEVR-GPL-2.0.txt). Assets and provenance are retained in
`duct-tape-doom-main/assets/quakevr-explosions`. The native effect adapts the
upstream explosion preset, debris, trails and lights to Tuin's renderer.

## Handheld flashlight assets

The flashlight MDL and full-colour skin are from QuakeVR by Vittorio Romeo
and contributors, under its upstream GPL-2.0 licence. The editable Blender
source and embedded originals are retained in
`duct-tape-doom-main/assets/flashlight`; see that directory's README and
`licenses/QUAKEVR-GPL-2.0.txt`. Upstream source:
https://github.com/vittorioromeo/quakevr . Tuin's model adapter, mouse-follow
pose and lighting integration are implemented natively; no Quake game data
or OpenXR runtime is required.

## Cosmetic carved impact dents

The ragged bowl/rim profile in `platform/shaders/impact_dent.glsl` adapts
QuakeVR's `CarveRag`/`CarveProfile`/`CarveHeight` in `vr_glsl_world.h` at commit
5187f3e5e01df56ee1350ef3f9425caf828cf390. Bullet/blast dimensions follow
`vr_decals.cpp`'s impact shapes. Vittorio Romeo and contributors, GPL-2.0;
see `licenses/QUAKEVR-GPL-2.0.txt` and `CARVED-IMPACT-DENTS.md`.

## Optional Quake secret notification

No Quake sound is bundled. The runtime can read `sound/misc/secret.wav` from
user-owned Quake game data. That original recording remains copyright id
Software, separate from the GPL engine. If it is unavailable, the user's Doom
IWAD supplies the power-up cue. See
`duct-tape-doom-main/assets/quake-secret/SOURCE.md` for local setup.

The procedural scorch and bullet-chip cells (including cracks, dust halos and debris flecks) adapt QuakeVR `vr_decals.cpp`, under the same GPL-2.0 licence. See `platform/scene3d/quake_impact_marks.inc` in the engine source. They contain no Quake game textures.

## User-supplied menu and experimental effect assets

The 3D menu head and its palette texture, lag indicator image, Kamehameha hand images and sound were supplied by the user for inclusion. Their source files and provenance notes are under `duct-tape-doom-main/assets/menu-head`, `assets/lag-indicator` and `assets/kamehameha`. These media assets are separate from the engine source-code licences; no ownership of the depicted characters is claimed.

## HSV Dither

`platform/shaders/hsv_dither.glsl` adapts the user's HSV Dither 1.3 package by Immorpher. Its original shader, README and upstream algorithm credits are retained under `duct-tape-doom-main/assets/hsv-dither/`. The port preserves its HSV conversion, non-linear banding and thirteen patterns, with engine-native options and HUD/menu exclusion. The original PK3 is not required at runtime.

## LibreQuake backpack artwork

The embedded backpack mesh, skin and palette come from LibreQuake, replacing the original Quake backpack. Copyright 2019–2023 Contributors to the LibreQuake project. Supplied redistribution terms are in `LIBREQUAKE-COPYING.txt`; the complete original licence and contributor credits are also retained in `duct-tape-doom-main/assets/librequake-backpack/`. See its SOURCE.md for the supplied archive paths and model details.

## Additional artwork and optional external resources

The Tiny/TINYBABY font is credited to Jimmy, with Doom Delta and the supplied TuinDoomRPG provenance retained in `assets/arcade/CREDITS.txt`. Impact masks and dust credit the supplied TuinRPG/Smooth Doom and Romero-2005 resources in `assets/uzi-impacts/credits.txt`; UZDoom/Fluid particle and decal sources are in `assets/fluid-effects/credits.txt`.

Menu-head, lag, Toasty/Romero portraits/audio, podium and Kamehameha media are user-supplied; individual media authors and rights are not inferred where the supplied files do not identify them. The TE application icon is supplied by the user; the wider project logo was generated for this project, as documented in `assets/branding/README.md`. These credits do not grant rights to depicted characters or third-party recordings.

VoxelDoom by Cheello is optional and supplied externally. Its local supplied v2.4 readme and LGPL-3.0 notice are retained as optional-resource credits; voxel models are not bundled. Doom IWAD, map, texture, music, font and sound authors retain their original rights. Custom WADs are loaded externally and may carry additional credits in their own archives. The original Quake secret sound is read only from user-owned game data; the old original-Quake backpack has been replaced by LibreQuake.
