# Doom Retro HUD styles

Choose **F4 > Display > View > HUD style**, use the **Doom Retro HUDs** chapter in the F1 startup guide, or press **H** during gameplay to cycle through all three. The selection is saved. Rebind **Change HUD** in **Main menu > Controls**. Switching slides and fades the old HUD away, then brings the new one into place; the weapon/view offset moves smoothly too. Repeating the key during a transition advances to the next style smoothly.

- **Doom Retro minimal:** transparent corner HUD with a small live Doomguy face, health percentage, armour icon/percentage when armour is present, selected ammo icon/count and collected keys.
- **Classic status bar:** the original 320-wide status bar from your IWAD, centered at its original proportions without extending its artwork across a widescreen display. It keeps the live face, percentages, ammo, weapon slots and keys, with live gameplay visible beside the bar.
- **Doom Retro widescreen:** the original Doom Retro wide status-bar artwork, with Doom's live face, health/armour percentages, ready ammo, weapon slots, keys and current/maximum ammo reserves. It reserves space below the world view, so aiming stays centred above the bar. Deathmatch shows frags instead of weapon slots.

Taking damage gives the minimal HUD's face and health percentage a small, shared shake that settles within 0.38 seconds. Armour, ammo and keys stay steady. The full HUD keeps its widgets steady, with cards and skull keys centered in their recessed slots.

All three use crisp pixels and the user's IWAD sprites and numbers. The wide bar keeps the central layout at its original proportions, crops its extended art for narrower displays and repeats its outer stone texture on ultrawide displays. These are the three accelerated HUD choices; the old Classic, Modern compact and Modern tactical choices and their unused controls have been removed. Older settings using those styles migrate to minimal. Software rendering retains the classic status bar.

Layout reference: `HU_DrawSmallHUD()` in the supplied Doom Retro source. The widescreen background is its unmodified `res/STBAR.png` (576 x 32). Brad Harding and contributors; GPL-3.0-or-later. See [asset provenance](duct-tape-doom-main/assets/doomretro-hud/README.md) and [third-party notices](licenses/THIRD_PARTY.md). Numbers, faces, keys and ammo icons are read from the user's IWAD and are not newly bundled.

The Retro widgets use a dedicated 640 x 400 overlay so half-size artwork retains every original sprite pixel. Face offsets are respected inside the full bar. The full-bar weapon position uses the same reduced view-height offset as classic Doom, showing the pistol hand above the bar. The minimal style keeps its full-view weapon placement.

The optional **Lag warning picture** appears in the top-right after a gameplay frame exceeds **50 ms** by default. It shakes briefly and fades within about 0.9 seconds of the last slow frame. It uses a steady render clock, requires no gameplay randomness, and stays hidden during loading, menus, pause, photo mode, focus loss and screenshot captures. A five-second warm-up prevents return-to-play warnings. Adjust or disable it in **F4 > Display > View**, with the threshold adjustable from 20 to 200 ms. The user-supplied transparent image is embedded unchanged.
