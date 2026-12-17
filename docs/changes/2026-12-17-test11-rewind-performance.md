# TEST11 rewind performance

The E4M7 save named TEST11 exposed recurring frame-time spikes from compressing a rewind snapshot on the gameplay thread. Snapshot compression now runs on one persistent worker at below-normal scheduling priority on Windows. The game thread still captures every simulation tick, owns all heap references and visual attachments, and restores state. The worker receives only immutable copied bytes and uses the same lossless compression.

The preceding compression job is completed before capturing another tick. Beginning rewind also completes the latest pending snapshot before stepping backwards, so the latest tick is available. Clearing history or loading a level drains and discards any pending job before releasing its references. The 20-second history limit and memory budget still apply; pending bytes are included in history accounting. No graphics option is reduced and no savegame format changes.

## TEST11 measurement

Two consecutive 30-second live runs at the saved E4M7 position, using the same build and copied graphics configuration, VoxelDoom v2.4 and native Fluid resources. Rendering used a 1920x1080 window with normal presentation and simulation. The first second was warmup; audio was disabled by the test harness. No movement, attacks or automated door-use inputs were supplied. God mode protected the benchmark player. The original save and graphics configuration were copied into an isolated test directory.

| Measurement | Original synchronous compression | Background compression |
| --- | ---: | ---: |
| Average FPS | 201.4 | 246.8 |
| Median frame interval | 3.89 ms | 3.90 ms |
| 95th percentile interval | 10.31 ms | 5.36 ms |
| 99th percentile interval | 11.51 ms | 6.27 ms |
| Maximum interval | 20.44 ms | 17.04 ms |

This is approximately 23% higher average throughput and 46% lower 99th-percentile frame time in this measurement. Results depend on scene, CPU scheduling and system load. The unchanged median indicates that the improvement primarily removes periodic recording hitches rather than speeding up ordinary rendering.

Raw logs and CSVs are under `build/test11-performance/live-final` and `live-reference`. The profiler now accepts `-profile-save <copy.dsg>` for four paused views and `-live-save <copy.dsg>` for an untouched live viewpoint. `-sync-rewind` retains the original compression path for developer comparisons.

Validation covers full-state rewind, death reversal, discarded-future branching, map reload, bounded history, heap integrity, clean-run replay, Spider guardian save/rewind and blood stress. The normal renderer and visual settings are unchanged.
