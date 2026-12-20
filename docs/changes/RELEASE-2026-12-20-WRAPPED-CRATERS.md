# Tuin Engine - Wrapped Craters, Monster Impacts and Room Lighting

Download **Tuin-Engine.exe**, the single Windows executable with the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## Craters across floors and steps

Cosmetic blast craters now continue across adjoining floor sectors and unfold over exposed step faces. A wall blast near the ground continues onto the floor. Step height counts toward the footprint, and each receiving surface retains its own texture and lighting. Traversal stays within connected, open sectors, with a limit of 64 sectors. Wall-to-wall linedef and corner wrapping remains available.

## Smaller monster impacts

Imp, Cacodemon, Baron/Hell Knight and Mancubus fireballs, Revenant missiles and Arachnotron plasma leave cosmetic craters at 75% of rocket radius and depth. Monster-fired rockets keep the full rocket size. Player plasma/BFG effects and bullet chips keep their existing appearance.

## Room lighting and final darkness

Blast craters now receive baked room illumination in addition to dynamic lights and the flashlight. This fixes dark crater patches in otherwise lit rooms. Wrapped wall sections and floor polygons sample their own nearby lighting.

Darkening uses **80% strength on floors** and **50% on walls**. The irregular wall scorch also uses 50% opacity. Texture distortion, raised-lip highlights and lighting remain intact.

Enable **F4 > Destruction > Carved impact dents (cosmetic)**, or use the F1 guide. It defaults off and requires **Breakable surfaces off**. Geometry, collision, actor damage and navigation are unchanged. Animated/scrolled walls, liquids and sky remain excluded. Existing mark budgets, distance limits and rewind support are retained. [Details](../../CARVED-IMPACT-DENTS.md).

## Validation

All 96 registered release tests passed, including GPU shader compilation, gameplay, rendering, rewind and compatibility checks. Targeted checks cover six monster projectile types, 120 floor-sector joins, 58 textured step faces, existing wall seams/corners, lit bullet chips and exact rewind restoration. Rendered corner and step captures were inspected. The release executable matches the locally installed package and passes bundled launcher checks.

## Credits

This update retains all features and credits from the [previous release](RELEASE-2026-12-20-CARVED-IMPACTS.md). See the [third-party notices](../../licenses/THIRD_PARTY.md) and [QuakeVR GPL-2.0 licence](../../licenses/QUAKEVR-GPL-2.0.txt).
