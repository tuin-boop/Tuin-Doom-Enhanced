# Original FluidWeapons reference traces

Captured from the supplied 1.0.3pre1-GZ archive in GZDoom 4.14.2 with automatic idle gestures and sway disabled. The original state is started after the normal weapon replacement and raise. Trace helpers record the original action RNG outputs without changing animation arithmetic; bfg2 selects the valid second knock branch explicitly. Native playback uses the same initial body transform and random inputs.

Each TRACE records tick, overlay ID, weapon class, frame, X, Y, rotation, scale X/Y and pivot X/Y. RNG records float/integer source bounds and result (integer upper bound is exclusive for native RNG playback). The check compares both overlay presence and all recorded fields to 0.00015; the reference prints five decimal places. The chaingun body frame is animated by the existing barrel renderer and is checked separately from these hand states.

Run `python tools/check_fluid_reference.py ../build/Release/doom-fluid-weapons-tests.exe` from the source directory. These tests use no GPU, window, audio or installed GZDoom at runtime.

`pistol-flash.trace` and `shotgun-flash.trace` record the original negative
GunFlash overlay (-1001) for all six visible ticks in GZDoom 4.14.2, using the
supplied 1.0.3pre1-GZ archive. Idle/switch animation was disabled and InstantFire
enabled. The body starts at X/Y zero, unit scale and zero rotation; the regular
Fire state creates the original GunLight and GunFlash overlays. These traces
also include OldX/OldY and the interpolation flag. The shotgun's recorded
one-time recoil shift is -1.605917. The native weapon tests check these original
frames/transforms, separation from gun recoil, behind-barrel ordering and the
shot/recoil timing at both tick boundaries and intermediate render fractions.
