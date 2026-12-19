# Tuin Engine - Destruction 2.0 and Portal Previews

Download **Tuin-Engine.exe**, the single Windows executable containing the
launcher, engine and bundled native Fluid packages. Supply your own compatible
IWAD. Commercial game data and VoxelDoom are not bundled.

## Destruction 2.0

A separate experimental option adds material-based crater interiors, door
fatigue and support checks, and detached pieces that tumble, bounce and settle.
Wood, brick, stone, metal and flesh have appropriate interior treatments;
craters retain the sampled wall colour instead of turning grey or near-black.
Gunfire chips are smaller than explosion debris.

Large explosion cuts and moving-door damage prepare on a background worker.
Geometry and collision publish together on a fixed simulation deadline to
preserve replay and rewind timing. Unchanged crater interiors can also be
reused while nearby doors move, reducing redundant rendering work.

Animated and scrolling walls are protected from excavation and persistent
bullet/scorch marks in both destruction modes. Temporary impact effects remain.
Breachable doors and Third-rocket door blowout are independent switches;
Destruction 2.0 no longer bypasses disabled door protection. Opening-door
sparks default on and remain separately toggleable.

Destruction 2.0 starts **off** and requires confirmation. Enable Breakable
surfaces, then Destruction 2.0 in **F4 > Destruction**, or use the startup guide.
It is a native Tuin Engine experiment inspired by QuakeVR's destruction work,
not a complete port of QuakeVR's geometry system.
[Details and limits](../../DESTRUCTION-2.0.md).

## Teleporter destination previews

Nearby teleporters show their destination through a shimmering oval. The
camera uses the exit marker's direction and the player's eye height, and
follows looking up or down. The animated rim fits below the ceiling and is
capped at 80 map units above the pad.

Only the nearest visible entrance within 320 map units renders a preview,
at up to 15 updates per second. Walls and closed doors hide it; distant
entrances do no capture work. Crossing the original trigger still performs
Doom's normal teleport.

Toggle it in **F4 > Textures > Surface detail** or the startup guide.
[Supported triggers and limits](../../TELEPORTER-PREVIEWS.md).

## Secret-wall breakup and sliding doors

Supported concealed doors can fracture from the centre into textured,
spinning pieces with blue-white sparks. Closing doors re-form in reverse.
The detector uses the original map's secret flags, including supported small
connector arrangements. Normal secret counting is preserved. Unusual
arrangements may be missed.

The effect is **off by default**, requires confirmation, and can be selected
in F4 or the startup guide. [Secret-wall details](../../SECRET-WALL-DISSOLVE.md).
Existing optional [split sliding doors](../../SIDEWAYS-DOORS.md) remain
included, with their full upper artwork and collision matching the centre gap.

## Guide, search, console and controls

- Search in F4 finds relevant options across categories.
- The startup guide includes the new experiments and an Emergency Reset.
  Reset switches destruction and door experiments off while preserving HUD
  size and fullscreen. The small Romero portrait accompanies the reset.
- Press **~** for the [console](../../GAME-CONSOLE.md); **Tab** lists commands.
  Commands include `god`, `giveall`, `noclip`, `notarget`,
  `johnromeroboomstick` and `johnromerogod`.
- Default lean keys are **X left / C right**, keeping **Z** for rewind.
- `johnromeroboomstick` can equip the super shotgun in Doom 1 using resources
  imported privately from your own Doom II IWAD. These assets are not shipped
  in this release. [Setup](../../DOOM1-BOOMSTICK.md).

## Performance and correctness fixes

Rewind restores only changed destruction regions instead of clearing every
cached tile. In the saved REWINDTESTLAG test, maximum CPU restoration time fell
from about 391 ms to 8 ms. In LAG5, one matched closing-door sample's solid-map
preparation fell from about 32 ms to 2 ms by retaining unchanged crater geometry.
These are scene-specific CPU measurements, not overall FPS guarantees.
[Rewind measurements](2026-12-18-rewindtestlag.md) and
[door measurements](2026-12-18-lag5-door.md) document the methods and limits.

Moving-door damage follows the panel smoothly. Protected doors reject new
partial craters as well as complete breaches. Turning an option off preserves
existing damage; reload a pre-damage save or restart the level for an intact
surface.

## Validation and downloads

All **88 registered checks** and **four shared geometry contracts** pass.
Additional checks cover exact retained-crater versus full-rebuild comparisons,
resident GPU uploads, and bundled-launcher checks. SHA256SUMS.txt accompanies
the executable and licence assets.

Existing boss encounters, Fluid weapons, Doom Retro blood, rewind, bullet
time, wall video/PNG media, graffiti, Tiny explorer, commentary, controller
support and the F1 guide shortcut remain included. See the repository's
licences and third-party notices for credits.
