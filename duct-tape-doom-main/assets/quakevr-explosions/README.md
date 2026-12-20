# QuakeVR explosion assets

Original particle TGA images and `vr_explosion_debris.mdl` are copied from
the user's QuakeVR.zip, by Vittorio Romeo and the QuakeVR contributors.
`quake.pal` is the upstream Quake palette, converted losslessly from the
JASC palette in `Misc/quakevr/blender/addons/quakevr_models/palettes/quake.pal`.
The model's six original skins are decoded with this palette at runtime.

Upstream: https://github.com/vittorioromeo/quakevr
Licence: [GPL-2.0](../../../licenses/QUAKEVR-GPL-2.0.txt).
The native adapter is `platform/scene3d/quake_rocket_effects.inc`, based on
`Quake/vr/vr_particles.cpp` (explosion preset, particle updates) and
`Quake/vr/vr_explosiondebris.cpp` (molten fragments, trails and lights).

Run `python duct-tape-doom-main/tools/embed-quakevr-explosions.py` from the
repository root to regenerate `embedded.h`. The generator preserves the
original image dimensions, RGB and transparency; no resampling is applied.
