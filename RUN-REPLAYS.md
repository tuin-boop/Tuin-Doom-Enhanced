# Clean gameplay replays

**F4 > Run Replays > Smooth replay camera** eases quick horizontal and vertical
turns during playback, with a short 40 ms response. It starts enabled and also
works on existing recordings. The filtered view is presentation only: player
aim, shooting, the saved timeline and simulation checksums stay unchanged. Turn
it off for the original replay camera. Live mouse input stays immediate.

Open **F4 → Run Replays → Record from here** during a local single-player game.
The engine reloads a private checkpoint at your current position, then records
your gameplay. This is separate from Camera Director, its cameras and takes.

Hold **Z** to rewind as usual. The recorder removes the discarded future from
its input timeline. Release Z and continue: playback will follow only the path
you kept, without showing the backwards motion or the abandoned attempt.

Choose **Stop and save recording**, then **Replay latest run**. **Load replay
file…** opens another `.tcr` file. **Stop replay / resume game** leaves playback
at its current position. The on-screen indicator and F4 descriptions show the
recorder's status. Playback has no replay label or timer over the game; its status remains available in F4. Playback stops at the end until you leave it through F4.

Files are stored in `RunReplays` under the engine's active working directory. The
Windows engine changes into its roaming profile on startup, so the usual location
is `%APPDATA%\Local Games\DERP Solid Maps\RunReplays`.
Private replay checkpoints do not replace any numbered save slot. Normal exit
also saves an active recording; use the explicit save action before closing if
you want to check its result.

Recordings contain a starting checkpoint for each level and the final forward
inputs. Natural level transitions continue the recording; replay skips the
intermissions. Menus, pause time and rewinding are omitted. Aim height, firing,
Fluid weapon auxiliary controls, bullet time, wheel slow motion and tiny-mode
movement inputs are recorded. Bullet-time sections play at normal speed, while preserving the original aim and firing inputs. Rewind retains its usual current-level history
limit; it cannot erase a previous level.

Replay files require a compatible engine version and matching game resources. Compatible interface-only updates preserve replay support. Each simulation
tick has a checksum: playback stops and reports a divergence if it no longer
matches. They are gameplay replays, not exported video files; wall videos,
graffiti and Camera Director edits are outside this recording. Starting a new
game, loading a user save or changing simulation settings ends the recording
and saves its current timeline. This feature is unavailable in multiplayer,
classic demos and scored Arcade runs. Recording automatically saves at the
128 MiB input/checkpoint budget, 128 levels or four hours in one level.

PDA knowledge is retained across levels and rewind. Known entries no longer
produce another new-discovery popup on a later map, and replay viewing does
not unlock entries in the persistent PDA.

Replay initialization resets the shooting context, including the range used
by rocket-trail puffs. Rewind restores that context as well. This prevents a
previous melee attack from changing puff animation states and triggering a
false replay stop after loading the same run in an existing session.
