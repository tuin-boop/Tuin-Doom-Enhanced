# Tuin Engine — Ultra-Violence II, Backpacks and HSV Dither

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial Doom IWADs, VoxelDoom and Back to Saturn X are not bundled.

## Ultra-Violence II

Choose **Ultra-Violence II** between Ultra-Violence and Nightmare in New Game. It keeps Ultra-Violence monster placement, damage and pickup ammunition, with Doom’s fast-monster rules enabled. There are no Nightmare respawns or doubled ammo. The new difficulty is also available in the LAN lists and through `-skill 6`.

Original skill/save/demo numbers are preserved. Save/load retains the new difficulty. Repeated starts apply fast timing once; changing back restores normal timing and projectile speeds. See [Ultra-Violence II](../../ULTRA-VIOLENCE-II.md).

## Recoverable netmode backpacks

With `netmode on`, dying drops your weapons, ammo and backpack capacity upgrade at your death position. Touch the bag after respawning to recover them. Any ammo you cannot carry stays in the bag for another visit. Surviving armour is also recoverable; keys already stay with the player. Health and temporary powers are not recovered.

The original Quake backpack model, its skin and palette are embedded in the EXE, so no Quake installation is required for the model. The bag receives world and flashlight lighting. Ordinary Doom backpacks retain their normal pickup behaviour. Drops support save/load and rewind. See [netmode backpacks](../../NETMODE-BACKPACK.md).

## Optional HSV Dither

**F4 > Advanced options > Display > HSV Dither** adds a native port of the supplied HSV Dither 1.3 effect by Immorpher. It is **off by default in all presets**. Adjust brightness, saturation, banding, separate brightness/colour patterns and pixel scale; all 13 supplied patterns are included. The supplied defaults use Scanline brightness dithering, Motion noise colour dithering, scale 2 and 24 levels per channel.

HUD and menus stay sharp, and the original PK3 is not needed at runtime. Original shader, README and credits are retained with the source. See [HSV Dither](../../HSV-DITHER.md).

## Validation and downloads

Checks passed for Ultra-Violence II menu selection, matching UV population/damage/ammo, fast behavior, no respawns, repeated transitions, save/load, Nightmare and `-fast`; netmode deaths, equipment recovery, partial ammo, rewind, disk save/load, ordinary pickups and embedded model; HSV patterns, range extremes, live toggling, persistence and disabled restoration; F4 options and F6 patch notes. Menu/model captures were inspected. Bundled launcher verification passed.

The release executable matches the locally installed package and its embedded native engine was verified against the build. **SHA256SUMS.txt** accompanies the executable and licence/attribution downloads. Source is available at the release tag. The original Quake backpack artwork is identified separately from GPL engine source in the third-party notices.
