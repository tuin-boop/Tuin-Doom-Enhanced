# Tuin Engine - December 17, 2026

Download **Tuin-Engine.exe**, the single Windows executable containing the launcher, engine and bundled native Fluid packages. Supply your own compatible IWAD; VoxelDoom remains an optional external pack.

## Optional boss encounters

**F4 > Gameplay > Combat and arenas** has separate switches for ammo-based health, attack phases and health bars. Health scaling and attack phases start off.

- The final health rule is **base HP + 40% of the damage potential of carried ammo**, using weapons already owned. Uncollected map ammo does not contribute. The first player hit locks the calculation.
- E1M8's **Bruiser Brothers** keep both base health pools and split one ammo bonus between their two health bars. E2M8 uses **The Cyberdemon**; E3M8/E4M8 use **The Spider Mastermind**. Bars appear after the first hit.
- At half HP, each Baron fires triple fireballs. The Cyberdemon becomes 50% faster and periodically gives its moo warning before a five-second triple-rocket barrage.
- The Spider switches to spread plasma and occasionally gives its sight sound plus a 1.5-second BFG warning.
- At quarter HP, the Spider disappears with teleport fog and sound. Three Cacodemon guardians appear: 30% bigger, three times faster, four times normal HP, with triple fireballs. Defeat them and the Spider returns to its saved position, 50% faster. An occupied return point delays the return safely.

These changes are limited to the specified original Doom boss maps and local single-player. Existing saves with an already-triggered boss keep their locked HP: test the new formula from before the first hit. Existing clean replays retain their recorded health rule. See [boss details](../../BOSS-HEALTH.md).

## Experimental split sliding doors

**F4 > Destruction > Destruction and doors > Split sliding doors** makes supported doors split from the centre and slide into their sides. The opening controls walking, shots, projectiles and sight. The upper textured panel moves too, with textured exposed edges and support for the tested E1M1 secret and exit-approach doors.

This option starts off. Unsupported door shapes keep their normal vertical motion. It supports saves and rewind in local accelerated play; see [supported shapes and limits](../../SIDEWAYS-DOORS.md).

## Redesigned startup field guide

- **F1** opens or closes the guide, including when Show on startup is disabled. The shortcut is explained on the welcome page.
- New gold-and-teal layout with **Lucida Console**, chapter navigation, mouse and keyboard controls, and a sharper portrait drawn from the original image at screen resolution.
- **30 illustrated chapters**, with related switches directly on each page.
- **All options** exposes all **216 registered settings** from the same catalogue as F4: on/off switches, choices, sliders, bindings and full descriptions. Changes save immediately; dependencies and experimental confirmations are preserved.
- Video, replay, graffiti and other tool chapters link directly to their F4 controls. Reopen through F1 or **F4 > Game > Startup guide**.

## Smoother rewind recording

Rewind snapshot compression now runs on a persistent background worker while capture and restore stay on the game thread. Every simulation tick is still recorded, with the existing lossless state, 20-second limit and memory budget.

In a local 30-second TEST11/E4M7 benchmark at 1920x1080, the original compression path averaged **201 FPS** and the new path **247 FPS**. The 99th-percentile frame interval fell from **11.51 ms to 6.27 ms**. Visual settings and rewind remained enabled. These are measurements of this scene and system, with test audio disabled; gains vary with workload. See [method and results](2026-12-17-test11-rewind-performance.md).

## Validation

The complete Release build succeeds. All **69 registered checks** and **4 standalone geometry contracts** pass, covering the new boss/door behaviours, guide controls, full rewind, clean replays, save/load, blood, weapons, controllers, audio and shader compilation. The single EXE is verified against the compiled native engine SHA-256, and bundled-launcher checks pass. Release assets include SHA256SUMS.txt.

## Included and credited

The existing Fluid weapons and gestures, Doom Retro blood, wall video/PNG media, video lighting, graffiti, Tiny explorer, Romero commentary, detailed skies, spatial audio and controller features remain included. Commercial game data and VoxelDoom are not bundled. See [third-party notices](../../licenses/THIRD_PARTY.md) and the bundled licence files.
