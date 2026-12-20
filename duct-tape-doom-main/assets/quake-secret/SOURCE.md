# Optional Quake secret cue

No Quake audio is bundled. The engine can read `sound/misc/secret.wav` from a local Quake `id1/pak0.pak` at runtime. It checks the standard Windows Steam installation and Linux Steam directory, or an explicit `TUIN_QUAKE_PAK` environment variable containing the full PAK path. A user-provided `quake-secret.wav` in the engine working directory also works.

If no supported cue is available, the user's Doom IWAD supplies the power-up notification sound instead. Both use effects volume and play only when the local player earns a secret. The original Quake asset remains copyright id Software, separate from the GPL engine.
