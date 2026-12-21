# Doom Retro HUD styles

Choose **F4 > Display > View > HUD style**, use the **Doom Retro HUDs** chapter in the F1 startup guide, or press **H** during gameplay to switch between the two. The selection is saved. Rebind **Change HUD** in **Main menu > Controls**. Switching slides and fades the old HUD away, then brings the new one into place; the weapon/view offset moves smoothly too. Repeating the key during a transition reverses it smoothly.

- **Doom Retro minimal:** transparent corner HUD with a small live Doomguy face, health percentage, armour icon/percentage when armour is present, selected ammo icon/count and collected keys.
- **Doom Retro widescreen:** the original Doom Retro wide status-bar artwork, with Doom's live face, health/armour percentages, ready ammo, weapon slots, keys and current/maximum ammo reserves. It reserves space below the world view, so aiming stays centred above the bar. Deathmatch shows frags instead of weapon slots.

Taking damage gives the minimal HUD's face and health percentage a small, shared shake that settles within 0.38 seconds. Armour, ammo and keys stay steady. The full HUD keeps its widgets steady, with cards and skull keys centered in their recessed slots.

Both use crisp pixels and the user's IWAD sprites and numbers. The wide bar keeps the central layout at its original proportions, crops its extended art for narrower displays and repeats its outer stone texture on ultrawide displays. These are the two accelerated HUD choices; the old Classic, Modern compact and Modern tactical choices and their unused controls have been removed. Older settings using those styles migrate to minimal. Software rendering retains the classic status bar.

Layout reference: `HU_DrawSmallHUD()` in the supplied Doom Retro source. The widescreen background is its unmodified `res/STBAR.png` (576 x 32). Brad Harding and contributors; GPL-3.0-or-later. See [asset provenance](duct-tape-doom-main/assets/doomretro-hud/README.md) and [third-party notices](licenses/THIRD_PARTY.md). Numbers, faces, keys and ammo icons are read from the user's IWAD and are not newly bundled.

The Retro widgets use a dedicated 640 x 400 overlay so half-size artwork retains every original sprite pixel. Face offsets are respected inside the full bar. The full-bar weapon position uses the same reduced view-height offset as classic Doom, showing the pistol hand above the bar. The minimal style keeps its full-view weapon placement.
