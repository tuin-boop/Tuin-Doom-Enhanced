# Tuin Engine - Headlamp, Pickup Glow and Wound Removal

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## Flashlight modes

- **Tap F:** toggle the handheld flashlight, with the existing low-right model and tuned sway. The weapon lowers and firing, reloading and tricks are blocked while it is equipped. A weapon number puts the light away and selects that weapon.
- **Hold F for 0.3 seconds:** toggle a headlamp with no visible model, mounted just above the eyes with gentle movement. It retains the same beam, spill, shadows, bounce lighting and air cone. Your weapon remains usable, including after changing weapons.
- Repeat the same action to put that mode away; selecting the other mode switches to it. The light stays on after releasing the key. Both actions follow the flashlight binding in **Main menu > Controls**. **X** remains time slow, off by default.

The first activation shows a brief hint in Doom's font using your assigned key. It is saved so it does not repeat across launches. Holding the key does not also trigger its tap action. Menus, automap, focus loss and level changes cancel pending presses. Rewind and clean replays retain the chosen mode, including older off/handheld recordings. [Flashlight details](../../HANDHELD-FLASHLIGHT.md).

## Bonus pickup lighting

Blue health bonus potions cast a small blue pool of light, and green armour bonuses cast a small green pool. Their glow lights nearby surfaces even with baked-only lighting selected, disappears when collected, and uses the existing bounded pickup-light budget. Pickup rules and gameplay randomness are unchanged.

## Removed wound effects

Monster wound holes, torn wound edges and wound drips have been removed, including their menu option. Old configuration entries cannot re-enable them. Regular blood spray, corpse smears and the existing monster motion/death effects remain.

## Validation

All Release targets build, and all **97 registered checks pass**, including flashlight tap/hold and remapping, first-use hint persistence, handheld weapon suppression, headlamp weapon availability, serialized mode replay, full rewind, both bonus pickup lights, save/load, destruction, doors, LAN, headless builds and shader compilation. The packaged launcher checks also pass, and its embedded engine matches the tested native build. SHA256SUMS.txt accompanies the downloads.
