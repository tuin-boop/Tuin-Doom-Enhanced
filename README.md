# Tuin Engine

**Classic worlds. New possibilities.**

Tuin Engine (previously Tuin-Doom-Enhanced) is a Windows fork of **Duct-Tape DOOM/DERP** with native Fluid weapons, rewind and bullet time, interactive wall media, graffiti, modern lighting and sound, controller support, and TuinBlood effects based on Doom Retro blood, enabled by default.

**[Download the latest Windows release](https://github.com/tuin-boop/Tuin-Doom-Enhanced/releases/latest)** · [Build instructions](BUILDING.md) · [Detailed change notes](docs/changes)

[The latest tally update](docs/changes/RELEASE-2027-01-01.1.md) makes highlight captions larger and easier to read in small windows. Long captions wrap onto two lines.

[Run Highlights](docs/changes/RELEASE-2027-01-01.md) adds up to three animated cards after the solo tally. Leave exactly one enemy alive to see **The One That Got Away**. Cards use your active sprites or voxel models. Toggle them under **F4 > Display > View > Run highlights**.

The [voxel torch fix](docs/changes/RELEASE-2026-12-31.md) keeps torch stands steady while the flames flicker. You can leave **Smooth voxel animations** on for monsters.

The [team arena and voxel animation update](docs/changes/RELEASE-2026-12-30.md) adds 34 portrait switches to [Attack Arena](test-maps/AttackArena.wad). Start a fresh Doom II MAP01 and use the blue and red switches to pit monsters against each other. With VoxelDoom loaded, try **Smooth voxel animations** under **F4 > Bundled mods**. It starts off.

The [volumetric lighting update](docs/changes/RELEASE-2026-12-25.3.md) adds sunlight, doorway shafts and localized lamp and monitor glow. Try the expanded [Liquid Lab](test-maps/LiquidLab.wad) on Doom II MAP01. Follow the pools to the ceiling fixtures, switch hall and computer gallery. Cyan highlights mark Tuin additions in F4 options, F6 patch notes and F7 credits.

The [SIGIL II and atmosphere update](docs/changes/RELEASE-2026-12-25.2.md) fixes episode selection for SIGIL II and adds three independent graphics options. Select Ultimate Doom and add either SIGIL episode or both.

The [game picker and campaign saves update](docs/changes/RELEASE-2026-12-25.1.md) adds a classic startup menu, separate save slots for each campaign and an optional PSX-style filter. **Older shared saves stay on disk and no longer appear in the launcher's games.**

Under **F4 > Advanced options > Atmosphere > Air**, try **Volumetric sunlight**, **Volumetric doorway light** and **Volumetric artificial lights**. Standard and 2.0 enable all three by default. Each works independently with all fog disabled. Sunlight replaces the old sunbeam strips and uses the sun visibility map even with Sun shadows off. Authored episodes start off. Enabling them can hide the sun during storms. Doorway light needs a brighter room on the other side. Lamps cast soft colored cones.

Under **F4 > Advanced options > Atmosphere > Particles and contact shading**, enable **Soft particles** for softer intersections with walls and floors, **Lit particles** for smoke and spray that react to room lights and the flashlight, or **Dynamic ambient occlusion** for contact shading from visible surfaces. New profiles, Standard and Explosive 2.0 enable all three. Classic switches them off. Each option works independently with Destruction 2.0 disabled. Dynamic ambient occlusion uses screen depth, so details outside the view cannot contribute.

For a first-generation PlayStation look, enable **F4 > Advanced options > Display > Retro look > PSX-style filter** in the accelerated renderer. It uses 240 lines, 15-bit color and a fixed 4×4 dither pattern. The HUD and menus stay sharp. The filter works independently of HSV Dither. If you also enable Retro rendering, its pixel size takes precedence.

New profiles, Standard and Explosive 2.0 enable **Liquid fog** for non-water liquids. Classic disables it. **Room fog** stays off by default. Adjust either under **F4 > Advanced options > Atmosphere > QuakeVR fog**.

The [December 25 update](docs/changes/RELEASE-2026-12-25.md) adds separate QuakeVR liquid and room fog controls, a soft handheld flashlight beam with either option, and drifting dust in lit areas. Standard and Explosive 2.0 now enable Mouse look and Controller auto aim when selected.

The [Destruction 2.0 update](docs/changes/RELEASE-2026-12-24.5.md) clears floating wall and ledge fragments after blasts and reduces rendering work for off-screen damage.

The [Netmode hotfix](docs/changes/RELEASE-2026-12-24.4.md) fixes a respawn crash on E1M4 and other maps with similar player starts.

The [Enhanced Liquids update](docs/changes/RELEASE-2026-12-24.3.md) enables animated liquids by default for new profiles, Standard and Explosive 2.0. Classic keeps the original textures. Use **F4 > Advanced options > Liquids** to switch. Try [LiquidLab](test-maps/LiquidLab.wad) with Doom II on MAP01 to compare the pools. The update also adds optional voxel gibs and improves TuinBlood lighting.

The [December 24 effects update](docs/changes/RELEASE-2026-12-24.2.md) adds dark green stains as barrel waste dries, sideways blood spray and moving gib trails. Standard now uses QuakeVR rocket explosions.

The [December 24 release](docs/changes/RELEASE-2026-12-24-RETROBLOODPLUS.md) made **RetroBloodPlus** (now TuinBlood) the default for new profiles and Standard, adds toxic barrel splashes and bouncing sparks, improves flashlight fog and dust, and lets controller players advance the tally with A.

The [December 23 lighting update](docs/changes/RELEASE-2026-12-23-LIGHTS-CREDITS-LIBREQUAKE.md) restores **Standard/Explosive 2.0 light bleed**, adds **F7 credits and licences**, replaces the backpack with **LibreQuake artwork**, and adds the supplied **TE application icon**. Restart, reselect your preset in F4 and apply it to restore lighting in an existing profile.

The [December 23 update](docs/changes/RELEASE-2026-12-23-UVII-BACKPACK-DITHER.md) adds **Ultra-Violence II** (Ultra-Violence with fast monsters), recoverable **netmode backpacks** (now using an embedded LibreQuake model), and optional **HSV Dither** with 13 patterns. Dithering defaults off; find it in **F4 > Advanced options > Display**.

The [preset glass update](docs/changes/RELEASE-2026-12-22-PRESET-GLASS.md) turns window glass off in Standard, Classic and Explosive 2.0. Reselect your preset to apply the new default; glass remains available in Advanced options.

The [BTSX compatibility and F6 update](docs/changes/RELEASE-2026-12-22-BTSX-F6.md) keeps Tuin's menu with add-ons, preserves the original skies in Back to Saturn X Episodes 1 and 2, and adds **F6 LATEST CHANGES** on the title/menu screen. In-game F6 quicksave is unchanged.

The [flying F5 head and sprite-feet update](docs/changes/RELEASE-2026-12-22-F5-HEAD-SPRITE-FEET.md) fixes monster sprites sinking during hit flinches, adds ten flying head dance routines to the F5 cheats menu, and shows the F5 shortcut with its in-game label on the title screen.

The [door-shield update](docs/changes/RELEASE-2026-12-22-DOOR-SHIELDS.md) fixes the red shield effect on tagged Doom II keyed doors and enables switch-operated shields when selecting or enabling Destruction 2.0. Reselect Explosive 2.0 to apply the new default.

The [December 22 update](docs/changes/RELEASE-2026-12-22-OPTIONS-DESTRUCTION.md) adds the Doom-font F4 menu, Standard/Classic/Explosive 2.0 presets, optional Retro pixels, a 3D Doomguy helper, a third classic HUD, smoother Destruction 2.0, a lag indicator and the experimental Kamehameha cheat. It fixes weapon-switch settling and makes Classic restore normal chaingun speed.

![Tuin Engine pixel logo](assets/branding/tuin-engine-logo.png)

## Latest update

The [new F4 options page](RETRO-OPTIONS-MENU.md) uses Doom lettering, with detailed controls behind **Advanced options**. It adds Standard, Classic and Explosive 2.0 presets, an off-by-default Retro rendering filter, and the supplied animated 3D Doomguy head with 48 rotating tips. The head also performs small idle dances in the main menu.

The [HUD feedback and monster sight update](docs/changes/RELEASE-2026-12-21-HUD-SIGHT.md) adds a brief damage shake to the minimal HUD's face and health percentage, centers full-HUD key icons, and speeds up monster sight checks through unchanged geometry. Excavations and sliding doors keep detailed checks. The repeatable Arachnotron sight hitch in the WALLTEST save was absent after the fix.

The [headlamp and pickup lighting update](docs/changes/RELEASE-2026-12-21-HEADLAMP-PICKUPS.md) adds **hold F** for a gently moving headlamp with no model and your weapon available. **Tap F** keeps the handheld light. A one-time hint explains both modes using your assigned key. Blue health potions and green armour bonuses now cast small coloured light pools. Wound holes, torn wound edges and wound drips have been removed, together with their menu option; ordinary blood effects remain.

The [Controls, HUD transitions and holidays update](docs/changes/RELEASE-2026-12-21-CONTROLS-HUD-HOLIDAYS.md) adds a dedicated main-menu Controls screen, handheld flashlight on **F**, time slow on **X** (off by default), and **H** for animated switching between the two HUDs. It also adds ten calendar greetings, Christmas snow, New Year fireworks and a clear Highscore-mode restriction notice.

The [QuakeVR marks and netmode update](docs/changes/RELEASE-2026-12-20-QUAKE-MARKS-NETMODE.md) adds texture-preserving scorch marks and bullet chips with cracks, dust halos and debris flecks. Hits on monsters can leave nearby ground craters, and the optional new rocket explosion replaces the old sprite/voxel blast. Type **netmode** in the console for local respawning at the map start while keeping world progress.

The [secret slabs and HUD switching update](docs/changes/RELEASE-2026-12-20-SECRET-SLABS-HUDS.md) adds heavy wall-textured secret slabs, secret discovery audio from a local Quake install (with a Doom fallback), and switching between the two Retro HUDs. It fixes wall-crater colour and doubled seams. Secret slabs and cosmetic impacts now default on; real destruction and split sliding doors default off.

The [crater wrapping and lighting update](docs/changes/RELEASE-2026-12-20-WRAPPED-CRATERS.md) extends blast craters across floor sectors, step faces and wall-to-ground edges. Monster fireballs and similar projectiles leave craters 25% smaller than rockets. Crater textures now receive baked room lighting as well as dynamic and flashlight light; final darkening is 80% on floors and 50% on walls.

The [carved impacts update](docs/changes/RELEASE-2026-12-20-CARVED-IMPACTS.md) adds optional [cosmetic impact dents](CARVED-IMPACT-DENTS.md), fixes Retro HUD detail and framing, and restores visible gun fumes. Enable **Carved impact dents (cosmetic)** in **F4 > Destruction** or the F1 guide, with **Breakable surfaces off**. Rocket craters follow the surface texture, continue across wall seams and corners, and respond to the flashlight. Bullet chips keep their own smaller profile.

The [December 20 release](docs/changes/RELEASE-2026-12-20-FLASHLIGHT-SMOKE.md) adds a [handheld flashlight](HANDHELD-FLASHLIGHT.md), optional [QuakeVR rocket effects](QUAKEVR-ROCKET-IMPACTS.md), and softer, longer-lasting indoor smoke.

**Tap F** to equip or put away the handheld flashlight; **hold F** toggles the headlamp. **X** toggles bullet time when enabled. The weapon lowers only in handheld mode. A weapon number key puts the handheld light away and selects that weapon; the headlamp stays on. Tune the slow, gentle sway in **F4 > Lighting > Flashlight and shadows**.

**QuakeVR rocket explosions** are enabled for new profiles, Standard and Explosive 2.0. Classic keeps the original blast. Change this under **F4 > Advanced options > Environment > Blasts and rubble**. The new effect replaces the original explosion sprite or voxel; flying rockets keep their normal appearance. **Indoor smoke buildup** defaults on: rockets and barrels fill rooms, while repeated small-arms fire builds a lighter haze that lingers for 25-30 seconds. Smoke fades softly against walls and ceilings. Footsteps now default off.

Teleporter preview rims are now green and pixelated, with drifting green particles; the destination picture stays unchanged. All new options are included in the F1 guide.

Both [Doom Retro HUD styles](DOOM-RETRO-HUDS.md) are selectable in F4 and the F1 guide: a minimal corner layout and a full widescreen status bar. Cacodemon hit blood is blue and Baron/Hell Knight hit blood green, including voxel replacements.

## Previous updates

The [December 19 release](docs/changes/RELEASE-2026-12-19-DESTRUCTION-PORTALS.md) brings Destruction 2.0, teleporter destination previews, secret-wall breakup, F4 search, an in-game console, and the latest door and rewind performance fixes.

[Destruction 2.0](DESTRUCTION-2.0.md) is a separate, off-by-default experiment with material interiors and resistance, cumulative door fatigue, frame support checks and bounded physical chunks. F4 and the startup guide offer the same toggle; Emergency Reset disables it.

The startup guide now includes **Emergency Reset**, which resets mod options after confirmation with real destruction, door breaches and sliding doors switched off. Cosmetic impact dents and heavy secret slabs are on. The existing small Romero portrait appears with “Don’t you worry, I got ya covered.” HUD size, fullscreen, saved games and recordings are kept.

[Heavy stone secret slabs](SECRET-WALL-DISSOLVE.md) are on by default: concealed walls shake briefly, rise slowly, then accelerate with grinding and dust. Split sliding doors remain off by default. [Cosmetic impact dents](CARVED-IMPACT-DENTS.md) start on; enabling real destruction switches them off.

Nearby [teleporter previews](TELEPORTER-PREVIEWS.md) show the destination and arrival direction through a shimmering window. Toggle them in **F4 > Textures > Surface detail**. Only one visible entrance within 320 map units renders, at 15 updates per second.

The [F1 shortcut hotfix](docs/changes/RELEASE-2026-12-17-F1-HOTFIX.md) prevents PDA/photo input from swallowing the tutorial key.

The [December 17 release](docs/changes/RELEASE-2026-12-17-BOSS-GUIDE-REWIND.md) adds optional [boss encounters](BOSS-HEALTH.md) with **base HP + 40% carried-ammo damage**, attack phases and separate Baron bars; experimental [split sliding doors](SIDEWAYS-DOORS.md); the redesigned **F1 field guide** with 216 adjustable settings; and smoother background rewind recording. Boss scaling, attack phases and sliding doors start off.

## Getting started

1. Download `Tuin-Engine.exe` from Releases.
2. Run `Tuin-Engine.exe` and select your own compatible Doom, Doom II, Final Doom, or Freedoom IWAD.
3. Add any compatible map WADs, then click **PLAY DOOM**.
4. Press **F4** for settings and bundled-mod toggles; **F5** opens the cheat/test menu.

The startup field guide introduces the controls and features over 30 pages,
with a Lucida Console menu, mouse navigation and keyboard support. Related switches
appear on each chapter; **All options** exposes the complete F4 settings catalogue,
including choices, sliders and full descriptions. Changes save immediately. Uncheck
**Show this guide on startup** if you prefer. Press **F1** to open or close it anytime,
even with startup disabled, or use **F4 > Game > Startup guide**.
Open **Main menu > Controls** to rebind movement, firing, use, running, flashlight,
time slow, rewind, weapon gestures, **Q weapon wheel**, **P PDA**, leaning, automap,
pause and every weapon slot. Next/previous weapon can also be assigned.
Enter captures a key, Escape cancels, and
Backspace clears it. Choosing an assigned key swaps the two bindings. Changes save
immediately. **Tab** switches to the shortcut reference for function keys, mouse,
automap and photo controls. Controller bindings remain in **F4 > Controls**.

Bullet time defaults to off; enable it under **F4 > Gameplay > Time controls**.
Flashlight control works independently.

During single-player gameplay, **press X** to toggle bullet time (30% speed by default;
adjust 10–100% under **F4 > Gameplay > Bullet time speed (%)**);
**press F once** to toggle the flashlight. Aiming stays responsive, and the world and weapon animations
slow together. New and loaded levels start at normal speed. Bullet time is
unavailable during multiplayer, demos and scored Arcade runs. The controller's
assigned flashlight button still toggles the flashlight directly.

**Hold Z to rewind**, then release to continue playing from that earlier moment.
It restores the current level's player, enemies, pickups, projectiles, doors and
destruction, with up to 20 seconds of history. Enable or disable it under
**F4 → Gameplay → Time controls → Rewind (hold Z)**. The history uses a 128 MB
budget; large scenes may retain less time. New/loaded levels and F4 setting
changes clear the history. Rewind is unavailable in multiplayer, demos and
scored Arcade runs. Music and wall videos continue playing normally.

**F4 → Run Replays** records a separate clean gameplay timeline. Rewinding
removes the discarded future from the recording; replay shows only the path
you kept. Includes aim height, bullet time and level transitions. See
[Run Replays](RUN-REPLAYS.md) for controls, file locations and compatibility.

The Windows launcher includes the engine and the supplied FluidWeapons, FluidWeapons SFX add-on, and FluidMonsters packages. You do not need to add those three manually. **Commercial game IWADs are not included.** A Vulkan-capable graphics driver and Windows x64 with .NET Framework 4.5+ are required.

## Earlier feature highlights

[Destruction 2.0](DESTRUCTION-2.0.md) is a separate, off-by-default experiment with material interiors and resistance, cumulative door fatigue, frame support checks and bounded physical chunks. F4 and the startup guide offer the same toggle; Emergency Reset disables it.

The December 15 release introduces the **Tuin Engine** name and pixel-art logo, **full rewind**, **clean run replays**, configurable **bullet time**, optional **Doom Retro blood**, **explosions that gib corpses**, optional **timed Berserk**, and sourced **Romero commentary**. It updates the bundled Fluid Weapons port to **1.0.3pre1-GZ**, adds **LT/LB weapon gestures**, improves F4 navigation and the startup guide, optimises blood rendering/rewind, and fixes rounded rocket exhaust colour and alignment. [Release notes](docs/changes/RELEASE-2026-12-15-TUIN-ENGINE.md).

The December 11 update adds **wall-mounted MP4/WebM videos with live colored lighting**, **transparent PNG wall pictures**, a **voxel graffiti sprayer with a color wheel**, **ant-size Tiny mode with walking and jetpack flight**, and **calendar birthday messages**. Start in **F4 > Video**, **F4 > Graffiti**, or **F4 > Game > Tiny explorer**. [Latest release notes](docs/changes/RELEASE-2026-12-11-WALL-VIDEO.md).

The December 8 update adds **detailed Doom 1/2 skies**, steadier cloud motion and smoother sky gradients; **doorway lighting, room-wide flashes and monster light blocking**; **map-traced room reverberation and optional headphone spatial audio**; and **Xbox controller support** with configurable buttons, sensitivity, controller-only aim assistance and stick-based weapon selection. CPU light baking remains the default; optional GPU baking covers sunlight, sky light and ambient occlusion.

**Finish outdoor walls** is a **highly experimental visual option**, **off by default**, under **F4 > Atmosphere > Air**. Enabling it requires confirmation, with **No** selected initially. It can extend nearby wall textures around exposed building corners without changing collision or shooting, but may produce incorrect walls or clipping on some maps. [Full December release notes](docs/changes/RELEASE-2026-12-08-SKIES-AUDIO.md).

The November 10 update adds the **Field PDA** for discovered monsters, weapons and items, plus optional compact green discovery cards. Open the PDA with **P** or the separate button to the right of the weapon wheel. Discovery cards remain off by default. [PDA and discovery update notes](docs/changes/RELEASE-2026-11-10-PDA.md).

The previous update keeps **voxel meshes resident on the GPU**, reducing repeated CPU work and geometry uploads while retaining full model detail, lighting and glowing eyes. It also fixes the chainsaw starter animation showing an extra hand. [GPU voxel update notes](docs/changes/RELEASE-2026-11-01-GPU-VOXELS.md).

The November 1 release adds **in-game LAN hosting and browsing**, **mid-match joining**, host-controlled co-op friendly fire, player colours, synchronized vertical aiming, a normal-speed multiplayer weapon wheel and live multiplayer photo mode. Both PCs need the same build and game files. See [LAN setup and limitations](launcher/LAN-MULTIPLAYER.md).

Previous updates include **Camera Director (F9)** with saved wall-camera layouts, per-level takes, replay and take deletion; an **Arcade / Hall of Fame** mode with per-level scores; a smoothly interpolated slow-motion weapon wheel; and Toasty once per level on a randomly chosen early gib. It also includes key pickup hands, helmet mugshots, HUD refinements and hold-to-peek controls.

Surface-coloured destruction, refined weapon impacts, liquid splashes and native VoxelDoom support remain included. Load VoxelDoom v2.4 separately through the launcher.

For optional voxel gibs, select **VoxelDoom_v2.4.pk3** and **nashgore_voxels_official.pk3** in either order. Enable Voxel models, TuinBlood and blood spray. The official add-on uses Daniel "Cheello" Peterson's models for Nash Muhandes's NashGore NEXT. Tuin loads ten airborne and ten resting frames and handles movement, impacts and rewind natively. Six pieces can tumble from a gibbed body, bounce twice and remain for up to 12 seconds, with a limit of 96 pieces. Neither pack is bundled. The base nashgore.pk3 is unnecessary and ignored when paired with its voxel pack. This adapter does not execute ZScript or implement NashGore menus, ice chunks or sticky gibs.

Type `johnromerogod` for the optional sticky/drunken rocket cheat. Right-click launches 25 rockets along your aim before they begin wandering; child rockets never multiply. A shaking Doomguy popup and Toasty sound mark the toggle.

[Full release notes](docs/changes/RELEASE-2026-11-01.md). Older releases remain in [release history](https://github.com/tuin-boop/Tuin-Doom-Enhanced/releases). Existing save/settings folder names are retained.

Compatible classic/Boom map WADs are supported; arbitrary GZDoom/UDMF maps and general ZScript are not supported. Native voxel models do not implement the pack's scripts or sprite-specific deformation. Destruction can bypass map progression; performance depends on map complexity and accumulated damage.

## Features added in this version

### Tiny explorer

- **F4 > Game > Shrink to ant size** makes your body, collision radius, eye height, walking speed and gravity 1/128 of normal size. New levels start at normal size; saves retain the actual body size. Single player only.
- **Tiny jetpack** starts enabled: WASD flies toward your view, Space rises, C descends, and Shift boosts. Release movement to hover. Controller: A rises, B descends, and left stick click boosts. Switch the jetpack off in F4 to walk; Space gives a tiny jump.
- **Return to normal size** restores you where you are. Growth is blocked under low ceilings or inside narrow gaps; move to an open area and try again. Walls and solid things still block movement.

### Graffiti sprayer

- **F4 > Graffiti** is the only way to equip the spray can. Open **Color wheel...** and click or drag to choose any paint color; the center is white and the rim is saturated. The adjacent brightness slider reaches black. **Choose color** applies it; **Cancel** or Escape keeps your previous color. Arrows adjust the color, Tab switches to brightness, and Enter applies. Twelve presets remain available. Adjust spray size and pressure, then choose **Equip sprayer**.
- Hold **left mouse**, the configured keyboard fire key, or **controller fire** while aiming at a nearby solid wall; move your aim to draw. Right mouse or **Put sprayer away** returns to the normal weapon. Number keys also put the can away. Your weapon does not shoot while the sprayer is equipped.
- Aerosol paint has scattered droplets, soft overspray, distance-dependent spread and gradual color/opacity buildup. A genuine voxel spray can (without arms or hands), drifting mist and a quiet spray hiss accompany it. The selected paint colors the can's label, and mist comes from the modeled nozzle. No ammo is consumed.
- **Clear graffiti** removes the paint. This is local cosmetic wall paint, cleared on level changes or loading a save; it is not saved or sent to other multiplayer players. Paint memory is bounded to 64 wall faces and 64 MB, with only changed texture regions uploaded during spraying.

### In-game video player

- **F4 > Video > Choose video...** opens a local **MP4 or WebM** video in the top-left corner while you play. Playback uses the installed Windows media codecs; no extra player or executable is required. H.264/AAC MP4 and VP8/Vorbis or VP9/Opus WebM are tested; other codec combinations depend on Windows codec availability.
- Pause/resume, restart, skip back/forward thirty seconds, four sizes, independent audio volume, looping, and stop controls are in the same tab. Turning **Show video** off pauses both picture and audio.
- During playback, **Numpad +** or **]** skips forward thirty seconds; **Numpad -** or **[** goes back thirty seconds. Hold the key to repeat after the keyboard's initial repeat delay, at most five skips per second; release it to stop. These work for corner, fullscreen, and wall videos, and only handle the keys when a video is visible.
- While a video is playing in the corner, tap **Use** (normally **E**, or the controller Use button) **three times quickly while facing a nearby wall** to mount it there in a framed screen. It waits 400 ms after the third tap to distinguish it from a fourth. **Four taps from the corner** select fullscreen instead; **four while fullscreen or wall-mounted** stop and hide the video and silence its audio. Holding the key does not count; taps must be within 400 ms of one another. Screens preserve the video's proportions, stay on the selected wall, and are hidden by intervening map geometry and monsters. Changing levels returns a wall video to the corner.
- Aim at a wall-mounted video and **scroll up/down** to enlarge/shrink it. The picture keeps its proportions and bezel, and its maximum size fits the selected wall surface. Scrolling elsewhere does not resize it.
- Ordinary Use presses still open doors and activate switches while a wall video plays, on keyboard and controller. The fourth rapid tap is handled by the video shortcut.
- To change a mounted video's file, use **F4 > Video > Choose video...** as usual. The new MP4/WebM replaces it on the same wall, keeping the frame's position and size. Different video proportions fit inside that frame; cancelling the picker or selecting an unsupported file keeps the previous movie.
- **F4 > Video > Load PNG pictures...** is a separate picture option. Choose one or several PNGs; each appears in the top-left corner, then **three quick Use/E taps at a wall** place it. Earlier pictures remain when you load and place more. A multi-file selection advances to the next preview after each placement.
- PNG transparency, including translucent edges, is preserved on the preview and wall, with crisp pixel-art scaling. Aim at a picture and scroll to resize it. Four quick Use taps remove the aimed picture; the menu also offers removal, clearing placed pictures, and cancelling a preview. Placements last for the current level. Up to 64 pictures and 256 MB of loaded image textures are supported, with source PNGs up to 4096 pixels per side.
- Wall screens cast live colored light from six areas (three across, two down). Each area's predominant visible hue controls the light color; picture brightness controls intensity, so small bright alerts cannot overpower a larger darker picture. The lower image illuminates the floor independently of the upper image. Colors blend smoothly, the glow scales with the screen, and existing wall/doorway occlusion keeps it from shining through solid walls. Pausing holds the picture's light; stopping or hiding the video removes it.
- Off at startup; the movie is not automatically reopened next session. Decoding starts only when a file is selected, runs on a separate worker, and keeps a bounded frame/audio buffer. Video resolution adapts to its physical display size: the corner overlay uses smaller frames, while fullscreen preserves source detail up to 4K, independent of the game's render-resolution setting. Source dimensions up to 4096 pixels per side are accepted; video proportions are preserved and smaller sources are not enlarged during decoding.

### Weapons and bundled mods

- All three bundled mods can be enabled or disabled independently in-game through **F4 > Bundled mods**. Settings persist; no level restart is required.
- Native Fluid Weapons presentation for all nine classic weapon slots: fists, pistol, shotgun, super shotgun, chaingun, rocket launcher, plasma rifle, BFG and chainsaw.
- Recoil, animated weapon parts, pumping, reload hands, shell/bullet catches, muzzle flashes, plasma overlays, BFG charge effects, melee motion and chainsaw animations.
- Original draw/holster poses with separate support hands, frame changes, alternate poses, rotation, scaling and pivots. Gloved fists have their own sequences.
- Smooth display-frame interpolation between the original 35-Hz switch poses, without slowing their animation timing. Firing and auxiliary actions can interrupt settling.
- Right mouse / **R** weapon fidgets and inspections, including pistol slide/catch and grip, shotgun pump, SSG reload, chaingun spin, rocket cap, plasma nudge, BFG idle, fist bump and chainsaw starter.
- Corrected SSG manual-fidget timing and hand frames; normal reload remains separate.
- Widescreen weapon framing prevents reload hands being cut off by the old 4:3 boundary.
- Alternating fist attacks with direction-sensitive hand selection; turning/walking sway, breathing, idle gestures and jump bounce.
- Corrected chaingun barrel-tip pivots and layering. Holding right mouse preserves spin between primary-fire bursts; firing resumes while it remains held. Spin sound tracks barrel speed.
- Corrected firing/recovery presentation, including continuous plasma fire; fast-pistol option.
- Selectable glove colors, custom highlight/shadow colors and bare/gloved fists.
- Native playback of the supplied weapon SFX, including named sounds, aliases and random choices.
- Invisibility now applies the weapon fuzz effect to the weapon's layers.
- Hold **Q** for the weapon wheel; release to select. Slot 1 toggles fists/chainsaw without requiring Berserk.

### Monsters and movement

- Native FluidMonsters walking for 15 ground-monster types, retaining the original AI action cadence.
- Recovery from slightly overlapping spawn positions that could trap monsters when taking small movement steps.
- Additional fixes for separating overlapping monsters and escaping existing wall overlap, plus a door/corner chase correction.
- Living monster sprites fit within floor/ceiling space where possible, reducing apparent sinking and ceiling clipping without changing collision height.
- Local single-player movement preset with autorun, jumping, mouse look and limited air steering. Demo/network modes retain their documented compatibility restrictions.
- Typed **notarget** cheat and F5 No target toggle.

### Lighting and water

- Automatic emission control based on actual emissive surface coverage, reducing excessive color flooding on maps such as SIGIL while leaving sparse fixtures at their normal strength.
- A local light accumulation limit moderates overlapping lights. Lava/slime retain visible self-glow and a minimum emitted-light contribution.
- Colored light from all six key cards/skulls, green/blue armor and major powerups. Pickup lights disappear with their items.
- Red/green lighting from stock paired SW1/SW2 switches, following the active state without retaining the old color.
- Broken computer/light presentation remains broken across sector flicker changes.
- Calmer distant liquid animation and highlights; nearby liquid artwork and animation remain intact.
- Reduced liquid light spilling onto vertical walls, bounded reflection distortion and fading reflection edges.
- Sky lighting excludes nearby local glow through the corrected fog path, preventing that source of sky pulsing.
- Shorter settled-corpse shadow footprints.
- Removed unwanted bloom from ordinary pickups while retaining intended special-item glow.

### Local respawn command

Open the console with **~** and type **netmode** (or `netmode on`) to enable local cooperative-style respawning. After death, press **Use** to return to the original map start with fresh health and a pistol. The world, collected keys and level progress remain intact; no network session or extra players are created. `netmode off` restores the ordinary level restart. It starts off for a new game and remains a session setting rather than changing save formats. Actual multiplayer, vanilla demos and scored Arcade runs reject the command.

### HUD and event messages

- Doom Retro minimal and widescreen HUDs; press H during play to switch and save the selection (Change HUD in Controls).
- Widescreen edge anchoring for health/armor and ammo/keys; proportions are preserved.
- Top-right **Kills / Secrets / Items** counters, with completed nonempty categories highlighted.
- Corrected duplicate HUD statistics appearing through a rendering pass.
- Doom-style animated notices with category colors, three text variants per event category, simultaneous-message stacking and an overflow queue.
- Messages for killing a Cyberdemon or Spider Mastermind, discovering a secret, finding a secret exit and discovering each weapon for the first time.
- Pickup messages for soulspheres, megaspheres, invulnerability, Berserk, invisibility, radiation suits, computer maps and light-amplification visors.
- Completion messages for all kills, all secrets, all counted items and overall 100% completion. Empty categories do not independently award messages.
- Combat notices for surviving a close call, multi-kills, barrel-chain kills, fist kills against tough monsters and a damage-free full completion. Repeatable combat events have cooldowns.
- First-weapon discovery and completion tracking survive save/load appropriately. Combat notices can be disabled.
- High-resolution **Toasty** portrait and sound with a 2% cosmetic chance on monster gib deaths; **F5 > TEST TOASTY** previews it. Cosmetic randomness does not consume Doom's gameplay RNG.

### Performance and diagnostics

- CPU lighting work spread across worker threads, with persistent workers for background baking.
- Faster bake-ray traversal through a spatial bounding tree, retaining exact intersection checks.
- Exact light/shadow caching, selective invalidation for moving sectors and LRU eviction instead of flushing stationary-light caches.
- Faster surface-light merging and reusable geometry, shadow and lighting buffers to reduce allocation spikes.
- Door-opening/closing optimizations aimed at the reproduced Tech Gone Bad save-game slowdown.
- In-game **FPS and frame-time display**, plus developer profiling and cache/ray/thread verification modes.
- These performance changes retain the renderer and graphics settings; there is no blanket reduction of resolution, shadows or reflection quality.

### Launcher, maps and compatibility

- Single-executable Windows launcher with the supplied image header, dark green styling and highlighted Play button.
- The launcher restores saved IWADs without scanning folders at startup. Use **Browse** for one file, **Scan for IWADs** for common locations, or **Scan folder** for a specific directory.
- Single-player saves use separate slots for Doom, Doom II, TNT and Plutonia. The launcher ignores old shared doomsav files so they cannot load into a different campaign.
- **Choose game at startup** opens a classic game picker on single-player launch when you select a supported game and have at least two available. It recognizes DOOM.WAD (or DOOMU.WAD), DOOM2.WAD, TNT.WAD and PLUTONIA.WAD. Use the arrows and Enter, the mouse, or the controller D-pad and A. Escape or B returns to the launcher. Multiplayer and SIGIL launches use the selected IWAD directly. For other game-specific add-ons, select the matching game or turn off the picker.
- The list shows one copy per filename by default, keeping the selected path. Check **Include duplicates** to show saved alternatives and include same-name copies in either scan. Unchecking it hides extra copies without deleting files.
- Ordered add-on loading, drag-and-drop and saved choices.
- The redundant bundled-mod text has been removed from the launcher.
- Startup/title artwork clipping corrected for rerelease assets.
- In-game map selection and fullscreen toggle (**F11**).
- SIGIL and SIGIL II episode/map routing, sky, secret route, ending and MP3 soundtrack support with a compatible Ultimate Doom IWAD.
- Corrected positional sound attenuation on map 8; intentionally global sounds retain their behavior.
- Material-gallery test maps covering stock wall/door/floor/ceiling materials and liquids, plus switch-gallery maps showing both switch states. See [test-maps](test-maps).

## Validation and limits

For this release, all three shared geometry contract suites pass and the published engine source builds successfully on Windows. Saved-game replays cover plasma impacts, excavated stairs and damaged moving doors. Remaining door-opening stalls are still being investigated; this release does not claim to eliminate every slowdown.

Historical validation: the full suite passed **24/24 tests** before the earlier interpolation correction; the three relevant weapon/texture suites passed again afterward. Fullscreen switching captures covered all nine weapons at 2560×1440. Historical measurements and their conditions are in [docs/changes](docs/changes).

Performance depends on the map, hardware, settings and active effects. This is **not a guaranteed 60-FPS minimum**. The earlier Tech Gone Bad door comparison improved from about 51 FPS average during movement to 93–96 FPS in repeated fullscreen tests on the test PC; those figures are workload-specific, not a universal benchmark.

This is targeted native support for the supplied mod versions, **not a general ZScript/DECORATE runtime**. Full Fluid Weapons option/animation parity is still incomplete, including special mid-fire switch/reload branches, optional draw starter-cord mode, dual wield and ID24 weapon variants. General world casing physics, arbitrary custom shaders and voxel mods are not implemented. Some reported visual situations were not reproduced exactly; historical notes identify those limits. A shutdown crash reported against an older build was not reproduced or diagnosed.

## Source and credits

**F7 on the title/menu screen** opens the offline [credits and licences](CREDITS.md), including Tuin feature development, original engine/mod/library authors and full supplied notices. Gameplay F7 remains Screenshot.

- **Duct-Tape DOOM — https://github.com/robongrui/duct-tape-doom** — original engine and renderer by Robert Heidenreich. Its lighting, reflections and environmental systems are the foundation of this build, not newly invented features of this fork.
- DOOM source by **id Software**; original notices are retained.
- **MR's Fluid Weapons** by mickromash and contributors, its SFX add-on, and **FluidMonsters**: original bundled archives and their credits/notices are retained in [launcher/mods](launcher/mods).
- **QuakeVR** by Vittorio Romeo and contributors: original flashlight model/skin and explosion art/debris, adapted natively for Tuin. Asset provenance and GPL notices are retained in [flashlight assets](duct-tape-doom-main/assets/flashlight) and [explosion assets](duct-tape-doom-main/assets/quakevr-explosions).
- Two focused liquid-light/distant-water ideas were adapted from the supplied DERP 0.5.0; this is not a wholesale merge of that version.
- SDL3, Nuked OPL3, TinySoundFont and other dependencies retain their licenses in [licenses](licenses) and their source trees.
- The supplied Toasty portrait/audio are separate media assets; the engine's GPL does not relicense those assets.

See [LICENSE](LICENSE), [licenses/NOTICE.txt](licenses/NOTICE.txt), and [licenses/THIRD_PARTY.md](licenses/THIRD_PARTY.md). Original per-component licensing and attribution requirements remain applicable.

Experimental local trial: F4 > Destruction > Destruction and doors > **Split sliding doors (experimental)**. Off by default. [Details and limits](SIDEWAYS-DOORS.md).

Optional [ammo-scaled boss encounters and Doom-font boss bars](BOSS-HEALTH.md) are available in F4 > Gameplay > Combat and arenas.

The main menu celebrates New Year, Valentine's Day, April Fools, Easter Sunday/Monday, King's Day, Liberation Day, Halloween, Sinterklaas, Christmas (December 24 through 26), and New Year's Eve. Christmas brings falling pixel snow; New Year brings pixel fireworks. Greetings follow the local calendar, including Easter and the King's Day Sunday exception. Overlapping holidays alternate, and game birthdays remain available.
