# Tuin Engine - HUD Damage Feedback and Faster Monster Sight

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial game data and VoxelDoom are not bundled.

## HUD improvements

Taking damage gives the minimal HUD's Doomguy face and health percentage a small, shared shake. It starts with a visible kick and settles in about **0.38 seconds**. A steady animation clock prevents interpolation between game ticks from cancelling the effect. Armour, ammo and keys stay steady.

The full widescreen HUD now centers both key cards and skull keys in their recessed slots, accounting for their different sprite sizes. **H** still switches between both HUDs with the slide/fade transition. Rebind the key in **Main menu > Controls**. [HUD details](../../DOOM-RETRO-HUDS.md).

## Faster monster sight

All monsters using Doom's normal sight checks benefit from a faster path through unchanged map geometry. These checks use Doom's BSP instead of constructing detailed solid-geometry tiles along the view.

The optimization checks a conservative region enclosing the full sight cone. Nearby excavations retain the existing solid trace, including stretched craters and cuts attached to moving sectors. Saved and rewound cuts are checked in their current positions. Sliding-door mode keeps detailed solid tracing. Sight results are not cached or delayed, and enemy update frequency is unchanged.

In the copied **WALLTEST** save on NERVE MAP03, profiling traced a repeatable hitch to an Arachnotron sight update taking about **24 ms**, including a solid trace across roughly 3124 map units. That hitch was absent in the same 31-second test after the fix, with solid maps and rewind recording still enabled.

At 2560 x 1440 on the test RTX 5070, the fixed run measured **8.22 ms median**, **11.10 ms P95**, **13.30 ms P99**, and **24.77 ms maximum** after a five-second warm-up. No slow solid trace or slow monster thinker was logged. This is a fixed-view test with active monsters, not a guarantee of frame rates in every map or combat scene. The original save and user settings were verified unchanged.

## Validation

All Release targets build and all **98 registered checks pass**, including rendered HUD damage feedback, centered cards/skulls, intact/distant/crossing excavation sight routing, stretched and moving cuts, save/load, rewind, sliding doors, Destruction 2.0, bundled clean replay, headless builds, LAN and shader compilation. The bundled launcher checks passed. The release executable embeds the tested native engine and matches the locally installed package byte for byte. SHA256SUMS.txt accompanies the downloads.
