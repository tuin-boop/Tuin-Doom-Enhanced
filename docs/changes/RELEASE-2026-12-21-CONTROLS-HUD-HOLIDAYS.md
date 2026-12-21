# Tuin Engine - Controls, HUD Transitions and Holidays

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## Main-menu Controls

The new **Controls** entry matches Doom's large, bevelled menu lettering. Its binding screen uses the original Doom HUD font and includes 32 keyboard actions: movement, firing, use, running, flashlight, time slow, rewind, weapon gestures, weapon wheel, PDA, automap, pause, weapon slots, leaning and HUD switching. Next/previous weapon can also be assigned.

Press **Enter** to capture a key, **Escape** to cancel and **Backspace** to clear a binding. Choosing an assigned key swaps the bindings. Changes save immediately; leaning stays synchronized with F4. **Tab** opens a reference for function keys and mouse, automap, photo and other contextual controls. Those reference shortcuts are not additional remappable actions.

Default controls now include:

- **F:** toggle the handheld flashlight immediately, with one press.
- **X:** toggle time slow when enabled in F4. Time slow defaults to off.
- **H:** switch back and forth between the minimal and widescreen Retro HUDs.
- **V / C:** hold to lean left/right; **Z** remains rewind.
- **Q:** hold the weapon wheel; **P:** open the field PDA.

**Use/Open 2 (UZ)** names the secondary Use key for UZDoom movement, default E. It does not mean the keyboard's Alt key. Controller bindings remain in **F4 > Controls**. Automap shortcuts keep their own context: F no longer also toggles the flashlight, and C is not consumed by leaning while clearing map marks. The photo-mode P shortcut no longer opens the PDA instead.

## Animated HUD switching

**H** replaces the old -/= HUD shortcuts in the accelerated renderer. Switching slides and fades the current HUD down, then brings the new HUD into place. Bar artwork and live widgets move together, with a matching smooth weapon/view offset. Pressing the key again during a transition reverses it smoothly. The selected style is saved. [HUD details](../../DOOM-RETRO-HUDS.md), [flashlight details](../../HANDHELD-FLASHLIGHT.md).

## Holidays and anniversaries

Ten local-calendar greetings appear on the main menu: New Year, Valentine's Day, April Fools' Day, Easter Sunday/Monday, King's Day, Liberation Day, Halloween, Sinterklaas, Christmas on December 25 and 26, and New Year's Eve. They have themed colours and pixel icons. Christmas adds falling pixel snow; New Year and New Year's Eve add pixel fireworks. The effects are confined to the menu and do not use gameplay randomness.

Gregorian Easter is calculated each year. King's Day moves to April 26 when April 27 is a Sunday. Overlapping holidays alternate. ROTT now has two labelled anniversaries: **Shareware, December 21, 1994**, and **Full game, February 17, 1995**. Existing Doom, Doom II and Duke birthdays remain.

![All ten holiday greetings](../../assets/previews/menu-holidays.png)

## Highscore notice

The leaderboard now explains before starting a run that **most mod functions are unavailable during play**, naming cheats, rewind and time slow. The F1 guide also explains the restrictions, including saving/loading. The leaderboard keeps scrolling access to every score.

## Validation

The full Release build passed across all targets, and all 98 registered checks passed. Coverage includes native keyboard rebinding, conflict swaps and persistence, wheel/PDA remapping, automap context, HUD toggling and transition math, flashlight behavior and replay, destruction, doors, teleporter effects, rewind, clean runs, LAN, headless builds and shader compilation. The standalone Highscore run regression also passed. All ten holiday previews were captured from the native renderer; calendar checks cover Easter/Monday, the King's Day exception, overlapping holidays, Christmas on both days, and inactive dates. The packaged executable passes bundled launcher checks, embeds the tested native engine, and matches the locally installed copy byte for byte.
