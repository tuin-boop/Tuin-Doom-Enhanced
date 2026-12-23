# Tuin Engine — Light Bleed, F7 Credits and LibreQuake Backpack

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. This build replaces the original Quake backpack artwork with LibreQuake assets.

## Restore Standard light bleed

**Standard** and **Explosive 2.0** now enable emissive texture lighting and bounced light. An earlier captured preset had both disabled, removing the coloured light bleed from lamps, screens and other glowing surfaces. **Restart with this build, reselect Standard or Explosive 2.0 in F4, and apply it** to restore these settings in an existing profile. Classic keeps its original lighting style. Other saved preferences are retained.

## F7 credits and licences

**F7 on the title/menu screen** opens the offline credits and licence viewer. **F7 during gameplay still takes screenshots.** Left/Right or Tab changes document; arrows, Page Up/Down, Home/End and the wheel scroll; Escape or F7 closes it.

The viewer includes **43 documents**, with Tuin / tuin-boop credited for project direction and feature development, including **Destruction 2.0**, material interiors, wall/floor excavation, debris/collapse behaviour and performance work, with OpenAI Codex implementation assistance. Original Duct-Tape DOOM/DERP, id Software, Doom Retro, QuakeVR, Fluid, LibreQuake, shader, library and other supplied credits remain distinct.

Full original notice bytes and their manifest are included in **TUIN-NOTICES.zip**, embedded in the EXE and available as a release download. Supplied media retain their own rights and provenance; the engine's GPL does not relicense those assets. See [project credits](../../CREDITS.md).

## LibreQuake backpack and TE icon

Netmode recovery uses the **LibreQuake backpack model and skin**, replacing the original Quake model. The mesh, skin and palette are embedded, with the supplied COPYING and complete CREDITS retained. No Quake or LibreQuake installation is required for the backpack. Inventory recovery, leftover ammo, save/load and rewind behaviour are unchanged. See [backpack notes](../../NETMODE-BACKPACK.md).

The supplied transparent **TE emblem** is now the Windows EXE, launcher, LAN-window and game-window icon, with seven icon sizes from 16 to 256 pixels.

## Verification

Passed preset-lighting and F4/F6 checks, all-document wrapping/navigation and pause/input checks, original-notice manifest verification, LibreQuake mesh decoding, netmode pickup/save/load/rewind checks, and bundled launcher checks. Credits and backpack captures were inspected; launcher and native EXE icons were extracted and verified.

The downloadable EXE matches the locally installed package. Its embedded native engine is checked against the build. **SHA256SUMS.txt** covers the release downloads. This release also retains Ultra-Violence II and optional HSV Dither from the earlier December 23 release.
