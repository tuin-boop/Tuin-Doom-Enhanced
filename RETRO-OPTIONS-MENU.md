# F4 options, presets and Doomguy helper

## Add-on menus and F6 latest changes

The engine keeps its menu patches and small Doom font from the base IWAD, so Back to Saturn X and other PWAD menu replacements do not replace Tuin's menu layout or lettering. The Controls and High Scores labels use those same base menu patches. Normal PWAD precedence remains for maps, world textures, music and in-game HUD assets. Back to Saturn X Episode 1 was checked with both supplied WAD parts; its files are not bundled or modified.

The title screen includes **F6 LATEST CHANGES**. Press F6 from the title/menu screen to open the offline notes shipped with this build. Up/Down, Page Up/Down, Home/End and the mouse wheel scroll; Escape, F6, right-click or the Back footer close it. Closing restores the prior pause state and menu. F6 retains quicksave during ordinary gameplay. The compiled notes are maintained in `platform/patch_notes.inc` alongside release updates.

F4 now opens a compact page drawn with the IWAD Doom font. Everyday controls include presets, Retro rendering, HUD style, fullscreen and field of view. **Advanced options** opens the complete previous catalogue, including search, dependencies, warnings and per-option reset. Escape returns from Advanced to the simple page; Escape or F4 applies from the simple page, F4 applies from Advanced, and F10 discards edits. Mouse clicks and the wheel also work.

## Presets

- **Standard** restores the user-selected applied appearance captured on December 22: Retro rendering off, PS2-style filter on, classic status bar, palette colours, simpler lighting, voxel models and cosmetic impact dents. Window glass is off. It does not erase key bindings, field of view, fullscreen or unrelated menu edits.
- **Classic** selects the centered classic HUD, 200-row pixel presentation and palette colours, crisp textures, simpler lighting and original sprites, with real destruction and cosmetic craters off. Enhanced chaingun is disabled to restore normal firing speed and bullet capacity.
- **Explosive 2.0** starts from Standard, enables voxel models, enhanced destruction, switch-operated door shields, player/monster surface damage and the new rocket explosion, disables cosmetic dents, and keeps door/through-wall breach preferences. It is unavailable during scored Arcade, multiplayer and vanilla demo use. Enabling Destruction 2.0 through Advanced options or the F1 guide also enables switch-operated door shields; they can be changed afterward.

HUD selection previews immediately, including when a preset changes it. Discard restores the opening HUD. Other preset changes remain in the draft until applied. Retro rendering defaults **off**, and opening F4 does not select a preset automatically.

All three presets turn window glass off. It remains available in Advanced options; enabling it manually marks the preset Custom.

## Retro rendering

Off, Classic pixels (200 logical rows), and Fine pixels (400 rows). The widescreen grid preserves Doom's 320-by-200 detail at 4:3 and adds horizontal samples for wider screens. The final presentation samples whole scene pixels and snaps them to the current IWAD palette. HUD pixels, full status bars, menus and other overlays keep their original detail. Photo mode and the existing optional palette/scanline settings remain separate.

This is a presentation filter, not an emulation of Doom Retro's software renderer. It does not reduce geometry or GPU render-target work; the separate Advanced Resolution control is the performance option.

## Supplied 3D head

In the F5 cheats menu, the head roams smoothly across the drawable screen with ten rotating dance routines: full turns, barrel rolls, somersaults, double spins, wiggles, nods, figure-eights, twisting rolls, bounces and backward glances. Routines vary direction and ease in and out, using the render clock and cosmetic randomness. It stays within the display edges, including widescreen margins, and does not intercept menu controls. The title screen shows matching tilted F4 FOR OPTIONS and F5 FOR CHEATS (INGAME) prompts, fitted to the left margin.

The supplied tuin-head.glb and tuin-head_0.png are copied unchanged under assets/menu-head. The indexed model is rendered as actual geometry into a bounded menu overlay, with perspective-correct depth and texture sampling, key/fill lighting, a 512-by-512 supersampled render and a dedicated 256-by-256 antialiased overlay. It updates every rendered frame, independently of paused simulation; it no longer has a 15-fps cap or uses the low-resolution font image. Both heads are another 15% smaller than the earlier 30% reduction. It never creates a world actor or consumes gameplay randomness. The F4 page has 48 short rotating tips, no immediate repeats, and gentle head movement. The main menu gets a lower-right floating head with randomly selected short nod/tilt/look-around dances, clear of the menu controls and title logo.

Original source model: 11,032 vertices, 6,456 triangles. Its texture is embedded with the geometry, so there is no separate runtime asset requirement.

Field of view can be increased or decreased with keyboard arrows, left/right mouse clicks, its visible arrow controls, or the wheel over the value. The range remains 60-120. Right-clicking an editable row changes it backwards instead of closing F4.

Manual setting changes automatically label the selection **Custom**, including edits in Advanced options. That label is saved with the configuration. Choosing Standard, Classic or Explosive 2.0 restores its named mode. Standard and Explosive 2.0 enable voxels; Classic uses sprites.

The main menu and idle title screen include a tilted red **F4 FOR OPTIONS** prompt in the top-left display corner. It uses the IWAD lettering with a dark outline and shallow extrusion, and scales within the left margin to avoid the title logo.
