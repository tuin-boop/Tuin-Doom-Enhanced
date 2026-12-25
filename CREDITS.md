# Tuin Engine — Credits and licences

Press **F7 on the title/menu screen** for the embedded credits and licence viewer. F7 during normal gameplay still takes a screenshot. Left/Right selects a document; arrows, Page Up/Down, Home/End and the wheel scroll. Escape or F7 closes it. All notices are available offline, without a separate installation folder.

## Tuin project team

- **Tuin / tuin-boop** — Tuin Engine project direction, integration, feature design and testing. Development assistance: OpenAI Codex.

## Engine foundations

- **Robert Heidenreich and Duct-Tape DOOM/DERP contributors** — original engine, renderer and its lighting, reflections, environment and audio foundations. Required attribution: **Duct-Tape DOOM — https://github.com/robongrui/duct-tape-doom**. The original GPL-3.0 notice and attribution term are retained.
- **id Software** — original DOOM engine source, GPL-2.0-or-later, used here under GPL-3.0. Original game data retains its own rights and is supplied externally.

## Tuin lighting and test maps

Tuin / tuin-boop designed and tested the volumetric lighting and Liquid Lab galleries with implementation assistance from OpenAI Codex. The work includes directional sunlight, light through opening doors, fixture sizing, light balancing for lamp banks, and local glow for key markers, switches and monitors.

## Tuin feature development

**Tuin / tuin-boop, with OpenAI Codex implementation assistance** — Destruction 2.0 and its engine integration: wall/floor excavation, material interiors and resistance, cumulative door damage, physical debris, support/collapse behavior, crater clipping and performance work that spreads builds/clipping over frames and reuses unchanged sections. This credit also covers the Tuin-specific door shields and the integration of surface-wrapping cosmetic impacts.

Tuin feature design/integration also includes rewind and bullet time, the Kamehameha test attack, native animation adaptations, F4 options/presets, HUD feedback and transitions, handheld/headlamp controls, menu-head behavior, netmode inventory recovery, Ultra-Violence II, compatibility fixes, and the credits viewer.

## Tuin media, cameras and scoring

**Tuin / tuin-boop** designed and tested these features with implementation assistance from **OpenAI Codex**.

- **Video player** integrates local MP4 and WebM playback with corner, fullscreen and wall-mounted views, playback controls and colored light from wall screens.
- **PNG wall pictures** preserve transparency and support previewing, placing, resizing and removing individual pictures.
- **Arcade high scores and Hall of Fame** include scoring for kills, pickups and secrets, time bonuses, player names, per-level leaderboards and podium effects.
- **Live photo mode (F8)** adds camera controls for orbit, zoom and subject selection, plus depth of field, color filters and F7 screenshots.
- **Camera Director (F9)** saves wall camera layouts per level, tracks the player and switches viewpoints during playback. Players can record, replay and delete takes.
- **Run Replays (F4)** records gameplay and removes discarded actions after a rewind. The optional smooth replay camera eases turns without changing recorded inputs.

## Tuin effects and controls

**Tuin / tuin-boop** designed and tested these changes with implementation assistance from **OpenAI Codex**.

- **TuinBlood** by Tuin / tuin-boop adds reflective pools, wall drips, impact splashes, moving gib trails and native physics and room lighting for optional voxel pieces.
- **Barrel explosions** use Tuin Engine's procedural waste patterns, reflective puddles, downhill flow, secondary splashes and cooling sparks with wall ricochets.
- **Flashlight and headlamp** gained depth-aware beam fog and fine drifting dust.
- **Controller support** includes A / South to advance the tally independently of gameplay bindings. Quick mouse clicks also work with a controller connected.
- **Enhanced liquids** include the native shader adaptation by Tuin / tuin-boop, rolling waves, lighting, texture filtering and the Liquid Lab test map.
- **Campaign and display options** include the game picker, campaign save slots and PSX-style filter.

## Native adaptations and art

The original Duct-Tape renderer/environment/audio foundations remain credited to Robert Heidenreich. QuakeVR's adapted impact profiles, decals, particle artwork and flashlight sources retain their separate original attribution below; native adaptations do not claim authorship of upstream code or artwork.

- **Liquid Lab** uses artwork from the player's Doom II IWAD.
- **TuinBlood** uses blood and corpse routines, splat artwork and colour translations from Brad Harding and the Doom Retro contributors.
- **Optional NashGore voxels** use Daniel "Cheello" Peterson's models for Nash Muhandes's NashGore NEXT, loaded from the player's external pack.
- **Flashlight and headlamp** use QuakeVR assets and build on the atmospheric rendering developed by Robert Heidenreich and the Duct-Tape DOOM contributors.
- **ProjectRemap** created [Doom Liquid Texture Pack 6.7](https://www.moddb.com/games/doom-ii/addons/doom-liquid-texture-pack). The native renderer uses ProjectRemap's material maps and splash frames. ProjectRemap credits Enjay for the original splash base.

- **Brad Harding and Doom Retro contributors** — blood/corpse-gib routines and artwork, HUD layouts and widescreen status-bar artwork; supplied GPL-3.0-or-later notices retained.
- **mickromash and FluidWeapons contributors** — Fluid weapon animations, effects and source mod. Original credits include id Software, Perkristian, JoeyTD, Agent_Ash, DrPyspy, Patis, Smooth Doom, Beautiful Doom, Hideous Destructor and the other contributors listed in the full archive credits. The SFX add-on's separate original credits are also included.
- **FluidMonsters and UZDoom contributors** — supplied FluidWalk and monster state tables; original GPL-3.0 notice retained. UZDoom contributors also credited for adapted particle/decal resources.
- **Vittorio Romeo and QuakeVR contributors** — flashlight model and skin, inspiration for the soft flashlight cones, drifting fog and dust, explosion particle art and debris, and adapted impact effects. Original supplied GPL-2.0 notice retained.
- **LibreQuake project contributors** — embedded backpack model, skin and palette; original COPYING and complete CREDITS retained.
- **Immorpher** — HSV Dither 1.3. Upstream credits include SolarLune, Sam Hocevar, hughsk, the linked noise/ILG sources, Molecicco, IDDQD1337 and proydoha. Original README and shader retained; no new licence grant is inferred where one was not supplied.
- **Jimmy and the Doom Delta team** — Tiny/TINYBABY font and source presentation; supplied provenance retained.
- **TuinRPG, Smooth Doom and supplied Romero-2005 resource contributors** — imported spark, impact and dust source attribution retained verbatim.
- **Cheello / VoxelDoom contributors** — optional external voxel pack, not bundled. Supplied v2.4 readme and LGPL-3.0 notice retained for reference.

## Libraries and audio data

- **SDL contributors** — SDL3, zlib licence, plus its complete supplied third-party notices.
- **Nuke.YKT** — Nuked OPL3, LGPL-2.1-or-later; its original copyright and emulator contributor acknowledgements are included.
- **Bernhard Schelling; Steve Folta / SFZero** — TinySoundFont, supplied MIT notice.
- **RAD Game Tools, Valve Software, Rich Geldreich / Tenacious Software and contributors** — miniz, supplied MIT notice.
- **Sean Barrett and contributors** — stb libraries, supplied MIT/public-domain alternatives.
- **David Reid** — dr_libs / dr_mp3, supplied MIT/public-domain alternatives.
- **University of York / SADIE II; Armstrong and co-authors** — measured KEMAR and KU100 HRTFs, Apache-2.0; dataset citation retained.
- **Chris Wellons and Austin Appleby** — published hash constructions, with original public-domain/Unlicense attribution retained in third-party notes.
- GeneralUser GS by **S. Christian Collins** and **Freedoom contributors** are optional upstream resources, **not included in this Windows build**. Their rights apply if users supply them in other builds.

## User-supplied media

The Doomguy head, lag image, Toasty/Romero portraits and recordings, podium illustration, Kamehameha hand images/audio and TE icon were supplied by the project owner. The wide logo's generation is documented in its branding README. Original asset notes are retained. The engine's GPL does not relicense these media, depicted characters or recordings; individual authors are not invented where source metadata is missing.

## Original notices

The F7 viewer includes the full supplied engine/library licences, upstream attribution notice, Fluid archive credits/readme, LibreQuake credits/licence, shader credits and asset provenance files. [licenses/TUIN-NOTICES.zip](licenses/TUIN-NOTICES.zip) preserves the original notice bytes and a manifest, and is embedded in the single EXE. Source: https://github.com/tuin-boop/Tuin-Doom-Enhanced . External WADs and packs retain their own additional credits.
