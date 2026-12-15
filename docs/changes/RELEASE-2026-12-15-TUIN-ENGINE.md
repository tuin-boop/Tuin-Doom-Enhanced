# December 15, 2026 — Tuin Engine

Tuin-Doom-Enhanced is now **Tuin Engine**. This release adds the new pixel-art logo to the Windows launcher and the main menu, where it replaces the rainbow signature at a modest size and a six-degree tilt. Existing profile/save locations are retained.

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. The repository URL remains the existing address so older links still work.

## Start here

The mouse-friendly startup field guide now has **26 short pages** covering time controls, weapons and inspections, Xbox controls, the PDA, blood, Berserk, replays, wall media, graffiti, Tiny mode, destruction, lighting, skies, audio, commentary, photos, multiplayer, Arcade and performance. Choose whether it appears on startup, and switch rewind, bullet time and Romero notes directly in the guide. Reopen through **F4 > Game > Startup guide**.

## Time controls and clean replays

- **Hold Z** for full local rewind, then release to continue from that moment. Up to 20 seconds within the current level; a 128 MiB memory budget can shorten history in complex scenes.
- **Tap F** for configurable bullet time (10–100%, default 30%). **Hold F for 0.3 seconds** to toggle the flashlight.
- **F4 > Run Replays** records an independent clean gameplay timeline. Rewinding trims the discarded future. Replay shows the path you kept without the backwards motion or bullet-time slowdown.
- Playback has no replay label over the game. Optional smooth replay camera eases sharp turns without changing recorded aiming or simulation. Camera Director remains separate.

## Doom Retro blood and explosion gibs

- Optional **F4 > Combat > Blood style > Doom Retro** adapts the original splat artwork, damage-scaled spray, source colours and corpse trails to this GPU renderer. The original Tuin blood style remains selectable.
- Fixed black striping, distant blood turning brown and splats becoming too thin at steep view angles.
- Optional **Explosions gib nearby corpses** lets barrel/rocket blasts gib dead monsters and fallen marines. It starts off and applies to local single-player.
- Both blood styles skip offscreen geometry and reuse clipping scratch storage. Settled blood shares unchanged rewind chunks instead of being copied/compressed every tick; Retro's full splat buffer now uses a circular cursor.
- Local CPU stress measurements with about 23,000 Retro marks fell from roughly **13.7 to 3.3 ms** for blood geometry and **5.9 to 1.7 ms** for total rewind capture. These are subsystem timings, not complete-game FPS claims. Blood limits and artwork are retained.

## Weapons and controller gestures

- Bundled Fluid Weapons updated to **1.0.3pre1-GZ**, with native gesture/frame checks against original reference traces.
- Corrected pistol/shotgun muzzle-flash layers, offsets and interpolation; refined plasma/BFG presentation, chaingun tricks and rocket-toss cancellation.
- **R / LT** plays weapon gestures. **Right-click / LB** supplies alternate handling; combine them for weapon tricks. **Use + R/LT** reaches supported heavy-weapon inspections.
- Both controller gesture bindings are remappable under **F4 > Controls > Xbox bindings**. Mouse/keyboard and controller input mix without stuck gesture keys; remapped gesture buttons do not also switch weapons.
- Rocket fire no longer shares a non-sprite scenery path that turned it into a dark square. The grainy plume now has a rounded soft rim; the complete effect is moved backward 22 map units along flight and lowered 4 units. Soft-glow mode remains available.

## Berserk, commentary and menus

- Optional **Timed Berserk**: picking up a pack grants 30 gameplay seconds of 500-damage punches at 50% faster speed. A compact Doom-font label and red bar show its duration. Off by default.
- Optional **John Romero commentary**: portrait and typewriter summaries of sourced remarks, with original-map fingerprint checks and persistent seen-note history. General history is labelled separately; no invented quotations or voice cloning.
- F4 categories scroll to accommodate the growing option list. The startup guide has mouse controls and the supplied custom pointer.
- PDA knowledge persists across levels. Wall videos, transparent PNG pictures, video-driven room lighting, graffiti, Tiny explorer, detailed skies, spatial audio and LAN features from earlier releases remain included.

## Scope and credits

Built on Duct-Tape DOOM/DERP, with native ports of the supplied Fluid packages. Doom Retro blood source/art is credited to Brad Harding; see [port boundaries](../../DOOM-RETRO-BLOOD.md) and [third-party notices](../../licenses/THIRD_PARTY.md). This is not a full GZDoom/ZScript runtime or a pixel-identical clone of Doom Retro's software renderer. Commercial IWADs and VoxelDoom are not bundled.

Outdoor wall finishing remains highly experimental, off by default, and requires confirmation. Gameplay-changing destruction can bypass map progression. Local creative effects and time assists have the mode restrictions described in the guide and feature documentation.


## Validation

The complete Release build succeeds. All **55 registered checks** now pass, covering the startup guide, embedded main-menu logo, controller gestures, blood stress/rendering, rewind, clean replays, save/load, performance profiling, weapons, audio and shader compilation. The standalone Fluid reference comparison also passes **2,091 original overlay snapshots**. The final EXE is checked against the compiled native engine hash, and launcher tests verify the embedded logo, transparent background and bundled-pack routing.

Standalone test linkage was updated for shared room-audio sources and rewind helpers; the profiler sound test now passes the current reach argument. These harness fixes let the full source/test build complete alongside the playable game.
