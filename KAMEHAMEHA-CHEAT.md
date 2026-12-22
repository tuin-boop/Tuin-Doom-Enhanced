# Kamehameha BFG destruction-test cheat

Open the console with `~`, type `kamehameha`, and press Enter. It gives/equips the BFG and replaces its artwork with the two user-supplied hand poses. Type the command again for the normal BFG. The cheat defaults off, is session-local, and is unavailable in multiplayer, vanilla demos, clean-run playback and scored Arcade play.

Press left fire once to start the full sequence. Right-click fires the quick version immediately: no charging, a 0.75-second travelling laser, the same single spherical explosion, then a 1-second impact tail. The sound skips to the corresponding beam/impact segment; it is not pitch-shifted. Holding right-click does not repeatedly trigger it. It uses no cells. Changing weapons, equipping the handheld flashlight, dying or switching the cheat off cancels the effect and its audio. Normal BFG projectile/ammo behavior returns when off.

| Original kame.wav cue | Effect |
| --- | --- |
| 0–8.24 seconds | Energy ball builds between the charging hands; inward particles and blue lighting grow |
| 8.24 seconds | Hands change to the supplied firing pose; a blue-white beam travels outward |
| 14.09 seconds | Beam reaches the target; the main impact, one large spherical excavation and shock rings start |
| 14.09–17.28 seconds | Sparks, smoke and blue impact light fade with the original sound tail |
| 17.28 seconds | Sequence ends; hands return to the idle charging pose |

The original 44.1 kHz stereo PCM is embedded unchanged. Actual audio sample position drives visual cue timing. Gameplay damage/excavation triggers on the first 35 Hz simulation tick at/after the cue; the existing background destruction publication deadline is retained. The energy sound pauses with the game/menus, cannot be stolen by other effects, and resumes at a restored offset after rewind. Without an audio device or with `-nosound`, the same timeline uses game ticks.

Terrain excavation uses the current Breakable surfaces, Destruction 2.0, player-surface damage, breach/depth and door-shield settings. The cheat does not silently turn these experiments on. For maximum terrain testing enable Breakable surfaces and Destruction 2.0 in F4; enable Through-wall breaches only if wanted. Ordinary animated/scrolling-surface and protected-door exclusions remain. The travelling beam is visual only: it cannot damage actors, trigger barrels or carve terrain. Its destination locks at launch; the final explosion applies terrain/area damage once at 14.09 seconds, even while the player moves or turns. The shooter is excluded from cheat damage.

Final hand images are `duct-tape-doom-main/assets/kamehameha/charge-hands.png` and `fire-hands.png`, copied unchanged from the user's final selections. Both retain their original transparency and render through a 320 x 180 Doom-palette/nearest-pixel conversion. Both poses warm before firing to avoid a decode/upload burst at 8.24 seconds. Earlier generated hand variants were replaced and are not used in the game.

The final terrain burst uses one isotropic sphere (up to 128 units radius, adjusted by material strength), rather than several projected impacts. Wall-damage gain does not stretch this sphere into a tunnel. Existing breach/depth caps may limit it; old saved craters retain their original shapes.
