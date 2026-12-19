# REWINDTESTLAG: local destruction restoration

The E3M4 save REWINDTESTLAG contains 289 saved solid-map cuts. Rewind previously
cleared every cached tile and rebuilt the whole destruction journal whenever
any cut or sector height changed. It also invalidated otherwise unchanged
rendering and support caches. This caused large pauses while holding Z.

Restoration now preserves the common cut prefix and unchanged tile revisions.
Sector heights use the existing bounded mover update. Changed journal tails
mark their old and new tile ranges, then rebuild only those ranges from the
restored journal. Removed cuts restore solid material as well as artwork.
Background-job invalidation still advances; obsolete workers cannot publish.
Save formats, rewind coverage and visual settings are unchanged.

## Saved-scene measurement

A private copy of the user's save and graphics settings was loaded with the
native Fluid packs and DiggingMaterials WAD. The test accumulates history,
adds test rocket fire, drives rewind across that history, and resumes.
Hidden windows release physical keys, so the harness drives the simulation
rewind control directly. Audio is disabled. These are CPU restore timings,
not complete rendered-frame times or an FPS claim. Scheduling changes the
number of available restoration samples: 76 before and 108 after.

| CPU timing | Before | After |
| --- | ---: | ---: |
| Mean solid-map restore | 49.09 ms | 0.63 ms |
| 95th percentile solid-map restore | 352.64 ms | 3.78 ms |
| Maximum solid-map restore | 387.14 ms | 5.25 ms |
| Mean complete state restore | 52.56 ms | 3.50 ms |
| 95th percentile complete state restore | 355.47 ms | 6.54 ms |
| Maximum complete state restore | 390.72 ms | 7.91 ms |

Raw logs: `build/rewindtestlag-data/baseline.log` and `after.log`.
The original save is unmodified (SHA256
`E4DA48CFF2F9ACB91F8D914757F138B8CE79900329CFF687F66E544D20D4BE76`).

The map-world contract compares incremental undo/redo, including moving-door
anchors, against a complete fresh save rebuild: exact density fields, mesh
triangle counts and shared tile seams. It also verifies that distant damage
keeps its existing revision.
