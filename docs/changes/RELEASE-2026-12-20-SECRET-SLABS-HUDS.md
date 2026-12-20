# Tuin Engine - Heavy Secret Slabs, HUD Switching and Impact Fixes

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## Heavy secret slabs

Concealed secret doors now shake for about 0.7 seconds with almost no lift, start rising slowly, then accelerate. The concealed wall texture covers the front, back, edges and underside, with grinding and falling dust. Collision follows the actual opening. The effect also supports the split-sliding option, and secret counting, save compatibility and rewind are retained. Detection remains conservative and excludes keyed, remote and exit doors. [Details](../../SECRET-WALL-DISSOLVE.md).

Entering a secret area now plays a discovery cue when the local player earns the secret. The original Quake cue is read from the user's local Quake install; without it, the user's Doom power-up sound is used. No Quake sound is included in the download. Nonstandard Quake installs can use `TUIN_QUAKE_PAK` or a local `quake-secret.wav`; see [setup](../../duct-tape-doom-main/assets/quake-secret/SOURCE.md).

## Two HUDs, one shortcut

The accelerated renderer now offers **Doom Retro minimal** and **Doom Retro widescreen**. Press **- or +** during gameplay to switch; the choice is saved without resizing the view. Old Classic/Modern HUD settings migrate to minimal, and the old panel layouts and unused controls have been removed. Software rendering retains its classic status bar. F4, F1 and Emergency Reset preserve the selected new HUD. [HUD details](../../DOOM-RETRO-HUDS.md).

## Wall impact colour and seams

Cosmetic wall blast craters now distort a captured view of the actual lit wall, preserving its material colour and avoiding doubled seams on panelled walls. A depth check rejects samples from other surfaces. Floor impacts and bullet chips keep their approved rendering. Existing wall/floor wrapping, 80% floor and 50% wall darkening, flashlight response and rewind remain available. [Impact details](../../CARVED-IMPACT-DENTS.md).

## Defaults

- Heavy secret slabs: **On**.
- Cosmetic impact dents: **On**.
- Real destruction and Destruction 2.0: **Off**.
- Split sliding doors: **Off**.

Enabling **Breakable surfaces** automatically turns cosmetic impact dents off. They can be enabled again after real destruction is switched off. Emergency Reset restores these defaults while retaining fullscreen and the selected HUD. Existing saved preferences are otherwise respected.

## Validation

All 96 registered release checks passed, including GPU shader compilation, destruction and rewind, secret detection/counting, both HUDs and their keyboard shortcut, startup-guide/reset behavior, blood rendering, save/load and compatibility checks. Older test fixtures now select their intended destruction, secret-door and HUD modes explicitly. Additional playback checks confirmed the local Quake cue and the Doom fallback. The packaged launcher passes its bundled-resource checks; no original Quake recording is embedded.

## Credits

See the [third-party notices](../../licenses/THIRD_PARTY.md), [QuakeVR GPL-2.0 licence](../../licenses/QUAKEVR-GPL-2.0.txt), and [Doom Retro HUD provenance](../../duct-tape-doom-main/assets/doomretro-hud/README.md). Optional Quake audio is loaded only from local user-owned data and is not included in the source or release package.
