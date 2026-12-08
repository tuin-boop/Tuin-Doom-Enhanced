# Skies, lighting, spatial audio and controller update

Download `Tuin-Doom-Enhanced.exe` and supply your own compatible IWAD. The launcher, engine and bundled FluidWeapons/FluidMonsters packages are included in one executable. Existing PDA, GPU voxel caching and LAN features remain included; multiplayer PCs must use the same build and game files.

## Skies and lighting

- Detailed Doom 1 and Doom 2 sky scenery, including clouds, mountains, cities and hell scenery, adapted from the supplied upstream DERP source.
- Steady cloud wind instead of feeding changing gust speeds into elapsed-time displacement; smoother detailed-sky gradients while retaining the world's palette option.
- Lighting through doorways, room-wide gunfire/explosion flashes, and living monster silhouettes blocking individual live lights.
- Optional GPU sunlight, sky-light and ambient-occlusion baking, with validation and CPU fallback. CPU baking remains the default; bounce lighting remains on the CPU.
- This imports the sky rendering, not the upstream mod's wider weather system.

## Sound

- Room responses traced from map geometry, neighbouring room reverberation through doorways, and room-tail processing.
- Optional KEMAR/KU100 headphone spatial audio, including elevation cues; speaker output remains available.
- Retains native FluidWeapons sound playback and existing custom sound support.
- See the accompanying SADIE-II notice for the KU100 impulse-response dataset attribution.

## Xbox controllers and startup

- Xbox-compatible controllers through XInput, with controller button assignments and right-stick sensitivity in F4 settings.
- Controller-only aim assistance while firing, including vertical aiming; mouse and keyboard remain usable alongside the controller.
- Direct weapon-wheel selection with either stick and improved directional snapping.
- Avoids broad HID/DirectInput discovery on Windows, which caused long controller initialization on the test PC; safe disconnection/reconnection handling.
- Timestamped launcher output and error logs for diagnosing startup and runtime issues.

## Highly experimental outdoor wall finishing

- Optional decorative wall returns at exposed outdoor building corners, including angled sides, with bounded 192-unit extensions and continuous texture coordinates.
- Adjustments for low sky ceilings, side-angle clipping and joining existing side walls. Original sky masking remains in place for unrelated level geometry.
- Purely visual: map collision, movement and shooting use the original map.
- **Off by default.** Find **Finish outdoor walls (experimental)** under **F4 > Atmosphere > Air**. Enabling it opens an **Are you sure?** warning, initially selecting **No - keep off**. Disabling it needs no confirmation.
- This is a geometry inference trick and is not guaranteed to produce correct results on every map. Incorrect walls, clipping or other rendering glitches remain possible.

## Validation and credits

The full Release build and all **30 registered automated checks** passed for this release, including shader compilation. Headless adapters and isolated speaker-routing fixtures were updated for the new controller/audio interfaces.

Earlier targeted render checks covered Doom 1/2 skies, audio output modes, lighting and outdoor wall views. Wall checks included the saved E1M1 TEST scene from eight camera positions and both sides of the E3M1 entrance. The TEST save was verified unchanged. Prior GPU bake checks compared sampled GPU results against CPU results; headphone checks covered finite output, left/right symmetry and elevation differences.

Built on Duct-Tape DOOM/DERP. Existing engine, mod and dependency credits remain in the repository. No commercial IWAD or VoxelDoom package is bundled. Older releases remain available.
