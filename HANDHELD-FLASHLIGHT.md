# Handheld flashlight

**Tap F** to toggle the handheld flashlight. **Hold F for 0.3 seconds** to toggle a headlamp. Release after activation; either mode stays on until toggled off. Switching modes replaces the active light. Rebind the flashlight action in **Main menu > Controls**; both tap and hold follow the assigned key. **X** still toggles time slow when enabled, and time slow defaults to off.

The first activation shows a brief Doom-font hint explaining both modes. It displays the assigned keyboard key and is remembered across launches.

Handheld mode aims the model and light together with normal mouse-look, a loose weighted follow, walking bob and slight idle movement. The flashlight sits low on the right with its handle tucked below the view. Your weapon lowers; firing, reloads and gestures are blocked, including delayed shots already winding up. Tap the flashlight key again to put it away and raise the weapon. A weapon number key also puts the handheld flashlight away and selects that weapon. Movement and door use remain available.

Headlamp mode uses the same spotlight, spill, shadows, bounce lighting and air cone, from just above the eyes. It has no visible model and adds gentle, symmetric head movement. Weapons remain available, and switching weapons keeps the headlamp on. Hold the flashlight key again to put it away.

Mouse turns and strafing gently rotate the barrel in both directions.
It follows a briefly retained viewing direction and eases back without spring
bounce. Leftward angular sway is shorter than rightward sway. Visible turn
speed is capped at 30 degrees per second, so quick mouse flicks
cannot snap it across the screen. The head stays
inside the view in both poses, with the handle below the screen. Motion uses
continuous render time, freezes with the menu/pause, and resets on rewind or
a level jump. The lens and light follow the same model pose.

Adjust **F4 > Lighting > Flashlight and shadows > Handheld flashlight sway**:
0% is a tight follow, 100% is the default weighted setting, and 200% is looser.
This setting also appears in the F1 guide's All options catalogue.

The actual QuakeVR model and full-colour skin are embedded in the EXE. The
light originates at its lens, with a bright core, softer outer beam and faint
wide spill. Tuin's wall/monster shadows and bounce lighting remain active.
A faint, depth-tested air cone stops at the wall ahead. Classic flashlight
retains its warmer, shorter light. The model stays out of camera-director
and photo-mode captures.

This is a native mouse-look adaptation, with no VR runtime or Quake game data
required. See the [asset provenance and licence](duct-tape-doom-main/assets/flashlight/README.md).

Clean replays and rewind retain the selected flashlight mode. Replay light values 0/1 keep their original off/handheld meaning; value 2 records the headlamp. Weapon suppression remains specific to handheld mode. Older recordings keep their original shooting rules.
