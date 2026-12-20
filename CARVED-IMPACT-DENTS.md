# Carved impact dents

Enable **F4 > Destruction > Carved impact dents (cosmetic)**, or use its F1 guide chapter. It starts on, with real destruction off. **Enabling Breakable surfaces automatically switches cosmetic impacts off**; they can be enabled again after real destruction is switched off. This option never changes wall/floor geometry, collision, damage or navigation.

Bullets use QuakeVR-style chip decals with shaded pits, jagged cracks, a light dust halo and debris flecks. Rocket and barrel impacts make larger craters with QuakeVR scorch decals. The shader samples the struck surface's own texture with a view-dependent offset, a ragged bowl, raised lip and shading. Looking from another angle changes the apparent recess. It is not a painted hole and you cannot walk or shoot through it.

Marks are clipped to the original wall section or sector floor/ceiling polygons. Vertical doors follow their current heights. Animated/scrolled walls, sky surfaces and liquids are excluded. At most 256 marks are retained per level (192 bullets and 64 blasts); older marks are replaced. Repeated nearby hits replace a mark instead of stacking extra shader layers. Only marks within 1024 units draw. Rewind restores their exact state. Cosmetic marks clear on level/load transitions.

The bowl/rim profile adapts QuakeVR's `CarveRag`, `CarveProfile` and `CarveHeight` in [vr_glsl_world.h](https://github.com/vittorioromeo/quakevr/blob/5187f3e5e01df56ee1350ef3f9425caf828cf390/Quake/vr/vr_glsl_world.h), with bullet/blast dimensions based on `impactShape` in `vr_decals.cpp`. Vittorio Romeo and contributors, GPL-2.0; see [licence](licenses/QUAKEVR-GPL-2.0.txt). Tuin uses a bounded per-mark decal pass rather than Quake's world decal grid. No Quake textures or game files are bundled for this effect.

Gun fumes: weapon-emitted smoke now uses a short 1–5 unit near-camera fade. The general 4–32 unit fade was nearly hiding muzzle smoke emitted 5 units ahead and barrel smoke emitted 10 units ahead. Wall/ceiling depth fading stays in place. Small-arms room haze still lasts 25 seconds (30 for shotguns) after the last nearby shot and builds through repeated fire.

Wall, floor and ceiling rocket impacts now use the same profile ID, radius, depth, outline fade and texture-relative shading. No wall-only stretching or perimeter variation is applied. Bullet marks use the separate QuakeVR chip generator.

Wall rocket craters continue across adjoining solid linedefs, including corners. One continuous crater coordinate and seed span the connected faces; each face samples its own texture with its original offsets and pegging. Shared corner offsets avoid hairline gaps. Empty openings and protected animated surfaces do not receive fragments. Traversal is bounded to 64 connected faces per crater.

Bullet dents receive baked light, coloured local lights and the flashlight with the engine's wall occlusion checks. Black puncture centres stay within the central 30 percent of the pit radius, while surrounding chipped material remains textured and lit. A GPU image check compares bullet-chip brightness with the surrounding lit metal wall to catch uniformly black discs.

Wall rocket craters also carry the existing irregular rocket scorch mask at half opacity. The scorch uses the crater's shared coordinates across connected linedefs and corners; floor craters and bullet chips stay unchanged.

Rocket crater material responds to the occluded flashlight and dynamic lights, using its perturbed surface normal. The black scorch remains partially transparent so illuminated material shows through.

Imp, Cacodemon, Baron/Hell Knight and Mancubus fireballs, Revenant missiles and Arachnotron plasma leave cosmetic craters at 75% of rocket radius and depth. Monster-fired rockets keep the full rocket size. These use the same cosmetic toggle, surface protection, lighting, linedef wrapping, caps and rewind state. Player plasma/BFG effects stay unchanged.

Blast craters continue across adjoining floor sectors and unfold over exposed step faces, with vertical step height included in the footprint. A wall blast near the ground continues onto the floor. Every receiving surface keeps its own texture and lighting. Traversal stays within connected, open sectors and a maximum of 64 connected sectors; liquids and sky remain excluded. Bullet chips keep their previous footprint.

Blast craters now receive baked room illumination as well as dynamic and flashlight lighting. Each receiving wall section or clipped floor polygon samples its own nearby lighting, including wrapped steps. This fixes unlit crater patches in otherwise illuminated rooms without making the material emissive.

Crater darkening uses 80% strength on flat surfaces and 50% on walls. The separate wall scorch mask uses 50% opacity. Texture distortion, rim highlights and lighting remain full strength; bullet chips are unchanged.

The experimental shared world-material renderer was reverted after circular wall overlays and missing floor craters were reported. Blasts retain the working cosmetic decal renderer, floor/step wrapping, monster impacts and room/flashlight lighting. Wall material lighting uses the previously tested middle-ground adjustment; floor/wall darkening remains 80% / 50%.

Wall-only colour sampling experiment: one scene snapshot is captured after the world and shadows and before impact decals, only when wall blast craters are present. Wall craters derive their appearance from that already-lit receiver and apply the existing texture displacement/scorch. They do not add their separately calculated room lighting, fog or exposure a second time. Floor craters and bullet chips keep their previous path. Single-sample and MSAA rendering are supported; a 24,000-pixel floor-region comparison was unchanged when wall sampling was enabled.

Wall seam refinement: wall blasts now displace the rendered reference image directly, avoiding the doubled original/warped panel seams produced by the paint-ratio method. A separate depth reference rejects foreground objects and unrelated surfaces. Wall recess shading is slightly stronger (0.45 depth factor versus the flat surface's unchanged 0.35); crater radius, floor rendering and bullet chips are unchanged. Red panel walls, WALLTEST, floor/step reference comparisons and MSAA captures were checked.

Blast craters on floors and ceilings also receive the irregular black rocket-scorch mask at 80% maximum opacity. It shares the crater coordinates across sector joins and steps; exposed step faces use the wall strength of 50%. Bullet marks use their own QuakeVR pit/crack/dust cells.

The three scorch and five bullet-chip variants are generated from the QuakeVR `vr_decals.cpp` algorithms once per texture cache. Their modulating blend multiplies the receiving surface rather than painting a fixed colour, preserving the underlying material, lighting and flashlight response.

Projectile hits on actors also mark nearby solid ground, including lethal hits. The impact centre must be within 64 map units of the floor for rockets (48 for smaller monster projectiles). The actual collision position is recorded before damage moves or kills the victim, and the same explosion does not stamp an unrelated wall behind it. Liquid/sky exclusions and the real-destruction guard still apply.
