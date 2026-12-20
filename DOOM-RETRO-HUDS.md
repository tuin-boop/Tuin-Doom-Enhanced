# Doom Retro HUD styles

Choose **F4 > Display > View > HUD style**, or use the **Doom Retro HUDs** chapter in the F1 startup guide.

- **Doom Retro minimal:** transparent corner HUD with a small live Doomguy face, health percentage, armour icon/percentage when armour is present, selected ammo icon/count and collected keys.
- **Doom Retro widescreen:** the original Doom Retro wide status-bar artwork, with Doom's live face, health/armour percentages, ready ammo, weapon slots, keys and current/maximum ammo reserves. It reserves space below the world view, so aiming stays centred above the bar. Deathmatch shows frags instead of weapon slots.

Both use crisp pixels and the user's IWAD sprites and numbers. The wide bar keeps the central layout at its original proportions, crops its extended art for narrower displays and repeats its outer stone texture on ultrawide displays. Neither replaces the existing Classic, Modern compact or Modern tactical choices. These new styles use the accelerated renderer; software rendering retains the classic status bar. Modern-only face/size/layout controls apply to the two modern layouts.

Layout reference: `HU_DrawSmallHUD()` in the supplied Doom Retro source. The widescreen background is its unmodified `res/STBAR.png` (576 x 32). Brad Harding and contributors; GPL-3.0-or-later. See [asset provenance](duct-tape-doom-main/assets/doomretro-hud/README.md) and [third-party notices](licenses/THIRD_PARTY.md). Numbers, faces, keys and ammo icons are read from the user's IWAD and are not newly bundled.

The Retro widgets use a dedicated 640 x 400 overlay so half-size artwork retains every original sprite pixel. Face offsets are respected inside the full bar. The full-bar weapon position uses the same reduced view-height offset as classic Doom, showing the pistol hand above the bar. Other HUD styles keep their existing weapon placement.
