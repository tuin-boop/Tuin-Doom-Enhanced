# Rewind

Hold **Z** during single-player gameplay to move backward through the recorded
state of the current level. Release Z to resume from that point. The discarded
future is replaced by whatever you do next. Holding at the oldest available
state keeps the world there until release.

The feature starts enabled. Its switch is under **F4 → Gameplay → Time controls**.
The rolling history covers up to 20 seconds of simulation, with a 128 MiB history
budget. Complex maps or large effects can shorten the available history. The
on-screen rewind notice shows how much recorded time remains. Pause, menus,
photo mode and losing focus release the rewind control. A new game, level load
or F4 setting change clears the buffer. Rewind does not cross level boundaries.

Recorded state includes player position, health, armor, ammo, keys, powerups,
weapon states, enemies and their targets, removed pickups and projectiles,
moving sectors, switches, door damage, excavation, solid-map damage and pending
collapses. Combat random state, FluidMonsters walking/navigation state, Fluid
weapon animation, blood, glass, particles, monster body motion and shot-out
lights are restored with the native world.

Music and video playback follow real time. Old-timeline sound effects stop when
rewinding begins; gameplay audio resumes through subsequent game events.
Loaded media, pictures, graffiti canvases and configuration edits are tools
outside the gameplay history. Multiplayer, recorded demos, demo playback and
scored Arcade runs do not record or apply rewind.

## Implementation

Snapshots store compressed payloads of level-tagged zone allocations together
with the simulation's global state and explicit CPU presentation snapshots.
Snapshots retain removed allocations until no history entry references them;
restoration keeps the original actor addresses and pointer links. Allocator
headers, device handles, GPU resources and the input clock are never copied.
Purging history releases retired blocks, and memory pressure can drop history
before the zone allocator retries an allocation.

Rewinding does not call the map loader or repeat lighting bakes. Solid geometry
invalidates its derived caches only when restored damage or sector heights
change. The native on-disk save structures remain unchanged.

Destruction restoration is local: unchanged cuts retain their field, mesh and
GPU-cache revisions. Moving sectors use their normal local invalidation; undo
and redo rebuild only tiles reached by the differing cut-journal suffix. An
undone crater fills back in for both rendering and collision. This avoids
rebuilding every old crater when a door moves or a recent shot is undone.
`-profilerewind` reports decompression, heap, state/solid restoration and visual
attachment timings separately.

## Validation

`DOOM_TEST_REWIND=1` in the gameplay smoke harness checks exact actor/player
restoration, target links, pickup/projectile resurrection, death recovery,
moving doors, RNG, branch-and-resume, the oldest-frame hold, duration/memory
bounds, zone consistency and clearing on a level reload. With `-digglobal` or
`-solidmaps`, it also verifies that wall damage is undone byte-for-byte in the
native destruction records.

`DOOM_TEST_REWIND_LIVE=1` exercises rendered rewind and subsequent gameplay
with Fluid weapons, monster body motion and generated GPU sprite cards.
Normal gameplay/save/load and bullet-time/flashlight tests cover integration.
