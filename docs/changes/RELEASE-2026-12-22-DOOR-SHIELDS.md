# Tuin Engine — Doom II Door Shields

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD. Commercial Doom game data and VoxelDoom are not bundled.

## Destruction 2.0 defaults

Selecting **Explosive 2.0**, or enabling Destruction 2.0 through **F4 > Advanced options** or the **F1 guide**, now enables switch-operated door shields. The setting remains independently adjustable afterward. Reselect Explosive 2.0 to apply this default to an existing configuration; loading existing settings does not silently overwrite the choice.

## Doom II keyed doors

Fixed keyed doors losing their red shield hit effect when their sector tag is shared with manual-door or unrelated map actions. An explicit local key lock now remains sufficient evidence for protection. This covers tagged doors found in Doom II MAP02, MAP03 and MAP05, while preserving the stricter classification used to blow doors apart. Unknown/scripted doors are not newly made destructible.

Key-door shields still use their own toggle and work with switch-operated shields disabled. Both Doom I and Doom II use the same red glass hit effect.

## Validation

- Seven regression checks passed: keyed-door shield rendering, F4 home/presets, advanced settings, Destruction 2.0, moving-door damage, cosmetic impact dents and the F1 guide.
- Separate real-map checks verified red shield geometry on **36 keyed faces** across Doom II MAP02, MAP03 and MAP05 with switch-operated shields off. The Doom I E1M2 check also passed.
- The bundled launcher checks passed. The release executable matches the locally installed package, and its embedded native engine was verified during packaging.

This release includes everything from the [options, presets and smoother destruction update](RELEASE-2026-12-22-OPTIONS-DESTRUCTION.md). Source is available at the release tag; **SHA256SUMS.txt** accompanies the executable and licence/attribution downloads.
