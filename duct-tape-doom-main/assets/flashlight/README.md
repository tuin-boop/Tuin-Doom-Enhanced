# QuakeVR handheld flashlight

`vrflashlight.mdl` and `vrflashlight.png` are the original flashlight model
and full-colour skin from the user's QuakeVR.zip, by Vittorio Romeo and the
QuakeVR project. They are retained under the upstream GPL-2.0 licence;
see [licence text](../../../licenses/QUAKEVR-GPL-2.0.txt).

Upstream: https://github.com/vittorioromeo/quakevr

The upstream editable Blender model is included as `vrflashlight.blend`.
Its source location is
`Misc/quakevr/src_models/blend/vrflashlight/vrflashlight.blend`.
The procedural model generator is `Misc/quakevr/make_flashlight.py` upstream.

`embedded.h` embeds the MDL and PNG so the normal single-EXE build needs no
Quake installation or external files. Regenerate it with
`python duct-tape-doom-main/tools/embed-flashlight.py` from the repository root.

Tuin's MDL reader, weighted camera-follow pose and mesh draw are native
adapters. They use the actual mesh and skin, rather than a replacement sprite.
The beam uses Tuin's existing shadowed live lights, plus a native faint air
cone. Its 10-degree core, 22-degree outer cone and 45-degree spill are based
on the upstream flashlight's beam dimensions. QuakeVR's VR grips, hand
tracking, attachments and OpenXR runtime are not part of this adapter.
