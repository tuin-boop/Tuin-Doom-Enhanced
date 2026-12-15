# Fluid Weapons 1.0.3pre1 integration

The bundled main archive is the supplied MR_FluidWeapons-1.0.3pre1-GZ.pk3, retained byte for byte. The existing sound add-on is retained. This engine uses native animation code rather than executing the archive's ZScript.

## Controls

Enable FluidWeapons through F4 > Bundled mods.

| Weapon | R | Right mouse |
| --- | --- | --- |
| Fists | Toggle second fist | Fist bump |
| Pistol | Toggle support hand | Rack slide and catch bullet |
| Shotgun | Pump and catch shell | Same |
| Super shotgun | Manual reload | Same |
| Chaingun | Grab/release the disk to flick it; tap R again during a flick or coast to chain the original spin variations | Accelerate to firing-speed spin; hold to keep momentum |
| Rocket launcher | Show/toss/catch rocket; a second R tap immediately cancels the toss and puts the hand away | Move muzzle cap |
| Plasma | Push, remove and reinsert muzzle | Nudge muzzle |
| BFG | Knock on casing | Toggle idle charge |
| Chainsaw | Starter pull (hold to repeat) | Same |

Hold the bound Use key (normally E) and press R for the shared chaingun/rocket/plasma/BFG inspection. The rocket gesture requires at least two rockets, consumes none, and uses the ROCKA0 pickup sprite from the active IWAD. The rocket can remain in hand while firing the launcher; low ammo makes the hand put it away. Changing weapons clears its overlays. R remains available with automatic idle gestures disabled.

Manual chaingun flicks now coast for longer than the original default stop preset. Another short R tap is queued until the next authored trick branch, and tapping R during the coast enters a spin variation rather than restarting the brake/grip. Right-click acceleration survives the R animation and respects the hand holding the disk. Primary-fire spin-down keeps its existing behavior. The R hand flick and right-click motor turn in opposite directions. A new right-click press reverses an R spin; releasing it preserves that direction while coasting. A new R trick selects the hand-flick direction again.

## Updated and checked

- Updated archive artwork and composed textures, including renamed pistol grip layers P1SGX/Y/Z.
- Separate muzzle flashes and gun lighting for pistol, shotgun and SSG; new pistol recovery frame.
- Pistol and shotgun flashes use the original independent negative overlay:
  six source frames, unscaled by gun recoil, drawn behind the barrel. The
  pistol uses the original 0.8 shrink pivot; the shotgun applies its source
  sideways recoil nudge once. Their neutral shot frame now precedes recoil,
  preserving horizontal alignment with the original firing sequence. GunLight
  remains a separate overlay above the weapon, including its interpolation.
- Plasma, both BFG knocks/LED responses, rocket toss/catch/drop/empty-hand and chaingun manual-spin sequences are compiled directly from the original archive states, preserving repeated frames, waits, zero-tic actions, cross-overlay signals and random branches.
- Gesture sounds retain original random pitch and volume; the mixer accepts their continuous pitch ratios.
- GZDoom reference traces are checked with identical initial transforms and recorded random inputs: 2,091 overlay snapshots, including overlay lifetimes. Run `python tools/check_fluid_reference.py ../build/Release/doom-fluid-weapons-tests.exe` from the source directory.
- Short R input buffer during settling; interpolated hand and detached-object histories.
- Existing weapon firing, smoke, shell catches, glove choices and draw/holster sequences retained.
- Asset checks exercise all nine classic slots, both fist variants, manual gestures and Use+R, plus switch poses against the new archive and IWAD.

## Remaining upstream differences

This is a native adaptation, not full GZDoom behavior parity. The four updated R gesture programs use original state arithmetic, while the rest of the older native integration is not a full ZScript runtime. Optional screen-quake presets above the source default are not imported. The new optional chainsaw auto-off and SSG gib switches are not exposed. Optional rifle/dual-wield/ID24 weapons, every upstream preset and special mid-fire switch/reload branch remain outside the classic nine-slot integration. No gameplay damage or ammo rules are imported from those optional modes.

## Controller weapon gestures

Left trigger (LT, the lower-left shoulder control on an Xbox pad) performs the same weapon-handling input as R. Use + LT reaches the existing heavy-weapon inspections; pressing LT again cancels the rocket toss as R does. Right-trigger firing remains independent. LB now performs the alternate/right-click gesture, which combines with LT for the existing weapon tricks. The weapon wheel remains available for selection; RB still cycles weapons.

F4 > Controls > Xbox bindings > Weapon gesture (R) offers LT, LB, RB, either stick click or Off. If a button is selected, it is reserved for gestures and does not also trigger its previous tool/weapon-cycle action. The preference is saved as `controller_gesture` (-1 LT, -2 Off, otherwise SDL button ID). The separate Alt gesture (right-click) setting offers LB, RB, either stick click or Off and saves as `controller_alt_gesture` (default 9/LB). Disabling Fluid Weapons releases both bindings for the original controls.

Controller gesture state is separate from physical keyboard R, cleared on focus loss/disconnection, and recorded through the existing clean-run auxiliary-input bits. `gpu-controller-gestures` exercises a virtual Xbox pad with physical input backends disabled, including LT/RT together, release, keyboard mixing, focus loss, shoulder-cycle preservation, remapping, disabled mode, saved configuration and Use+LT inspection.


Rocket-fire follow-up: effect vertices now carry `MODE_SPRITE`, so the stippled-fire bit (4096) cannot enter the non-sprite `MODE_SCENERY_RETURN` path in `world.vert`. That path had moved the flare toward the sky curtain and zeroed its colour, leaving a dark square around the rocket. The original square-grain/soft-glow choices remain available. `gpu-rocket-fire-0/1` check billboard flags and warm tint and render both styles through the GPU.


Rocket exhaust placement: move the complete flight effect 22 world units backward along the missile's three-dimensional velocity direction and 4 units downward. This keeps the flare, fading trail and sparks behind the body for horizontal and pitched shots, while preserving the original particle scale, fade, colour and velocity. Gameplay rocket position, collision and speed are unchanged. Both fire-style render fixtures now check the exhaust setback; the projectile-options test checks pitched placement.


Rounded rocket plume: grainy fire mask 14 now has a circular cross-section with a smooth outer-quarter coverage fade. The centre keeps the original brightness and stipple; additive trail particles inherit the rounded outline. Soft-glow mode already uses a round mask. Mask 18 (square muzzle fumes), timing, particle size and the exhaust setback are unchanged. The rocket render tests check corner transparency, preserved core coverage and an intermediate soft rim, and include a rear-view flight capture.
