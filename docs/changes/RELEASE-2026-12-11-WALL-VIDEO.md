# December 11, 2026 — Wall videos, voxel graffiti and Tiny mode

Download **Tuin-Doom-Enhanced.exe** below and supply your own compatible IWAD. The launcher, engine and bundled FluidWeapons/FluidMonsters packages are included in one executable. Older releases remain available.

## Wall videos and live screen lighting

- **F4 > Video > Choose video...** loads local MP4 or WebM files. Playback starts in the top-left corner, with its own audio and volume controls.
- Face a nearby wall and tap **Use/E three times quickly** to mount the video as a framed screen. Aim at it and scroll to resize it while preserving proportions.
- The wall screen casts live colored light into the room from six sampled image regions. Predominant colors and brightness follow the movie, using existing wall/door light occlusion.
- Choosing another video replaces the movie on the same wall, keeping its frame position and size.
- Four quick Use taps from the corner select fullscreen. Four while fullscreen or wall-mounted stop playback, hide the screen and silence its audio. Normal Use presses still work on doors and switches.
- **Numpad + / -** or **] / [** skips forward/backward thirty seconds. Hold to repeat. Pause, restart and looping are available in F4.
- Playback uses Windows media codecs. A local recording can be used to play along with a creator's run; this is not live streaming or synchronized co-op.

## PNG wall pictures

- A separate **F4 > Video > Load PNG pictures...** option supports one or several files, including transparent PNGs.
- Each image previews in the corner; three quick Use taps place it. Multiple pictures can remain on the walls. Aim and scroll to resize, or use four quick taps to remove the aimed picture.
- Up to 64 pictures and 256 MB of loaded image data, with source PNGs up to 4096 pixels per side. Placements reset on level changes or loading a save.

## Graffiti sprayer and color wheel

- Available only through **F4 > Graffiti > Equip sprayer**. The first-person model is a real voxel spray can, without arms or hands, and its label follows the selected paint color.
- **Color wheel...** supports clicking/dragging, brightness adjustment, a color preview, and Choose/Cancel. Keyboard arrows, Tab and Enter are supported; twelve presets remain available.
- Hold left mouse, keyboard fire or controller fire to paint nearby walls. Soft overspray, scattered droplets, distance-dependent spread and repeated paint buildup accompany drifting mist and a spray hiss. Mist originates at the modeled nozzle.
- Right mouse, number keys or the F4 put-away action return to the ordinary weapon. Painting suppresses weapon attacks and consumes no ammo.
- Paint is local and cosmetic, bounded to 64 wall faces and 64 MB. It is not saved or synchronized to other multiplayer players, and clears on level changes or loading a save.

## Tiny explorer

- **F4 > Game > Shrink to ant size** scales collision dimensions, camera height, walking movement and gravity to 1/128 of normal size.
- **Tiny jetpack**: fly toward your aim, Space to rise, C to descend, and Shift to boost. Releasing movement hovers. Controller: A/B rise/descend and left-stick click boosts.
- Switch the jetpack off to walk. **Return to normal size** restores your body when there is sufficient room; growing under a low ceiling or inside a narrow gap is blocked.
- Single player only. New levels start at normal size; saves retain actual body dimensions. Tiny mode is off by default.

## Birthday messages

The main menu uses the computer's local date to celebrate DOOM, DOOM II, Duke Nukem 3D and Rise of the Triad on their original public-release anniversaries, displaying the respective age. These messages do not depend on the loaded IWAD.

## Validation and credits

The full Release build completed and all **31 registered automated checks passed**, including shader compilation. Separate video playback and birthday checks also passed.

Targeted native render/input checks cover wall-screen placement and resizing, transparent PNG placement, graffiti paint buildup and fire suppression, color-wheel drag/apply/cancel, and Tiny mode dimensions, movement, hover and safe growth. The release executable's embedded engine is checked against the compiled engine before upload.

Built on Duct-Tape DOOM/DERP. Existing engine, mod and dependency credits remain in the repository. No commercial IWAD, video recording, VoxelDoom package or YouTube promotional artwork is bundled. Prior experimental outdoor wall finishing remains off by default.
