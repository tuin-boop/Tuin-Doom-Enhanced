/* Included by settings_menu.cpp after its font/layout helpers. Uses the same
   640x400 panel coordinates for drawing, mouse hit testing and keyboard focus. */
#include "../assets/guide/portrait.h"
#include "../assets/guide/cursor.h"
#include "../assets/guide/emergency-portrait.h"

struct GuideState {
    bool open=false,wasPaused=false,startupChecked=false;
    int page=0,focus=4,category=0,optionPage=0,sideScroll=0,detailScroll=0;
    bool options=false,details=false,binding=false;
    int warning=0;
    Option *pending=nullptr;
    std::vector<OptionTab> tabs;
    std::vector<Option*> controls;
    SDL_Cursor *cursor=nullptr,*previousCursor=nullptr;
} guide;
struct GuidePage {const char *title;const char *paragraphs[3];};
static const GuidePage guidePages[]={
    {"WELCOME",{
        "Welcome to Tuin Engine. Press F1 anytime to open or close this guide, even with Show on startup switched off.",
        "Explore the extra features here. Wheel or PgUp/PgDn changes pages; Tab selects controls. Click Continue to play.",
        "Use the switches here or All options. Emergency Reset at the top restores default mod options after confirmation. Changes save immediately."}},
    {"MENUS AND SHORTCUTS",{
        "F4 opens settings. Click Search or press / to find relevant options across categories. Enter browses results; Escape clears search. F10 discards edits.",
        "F5 opens cheats and test tools. F7 takes a screenshot, F8 opens photo mode, and F11 toggles fullscreen.",
        "Press ~ for the console; Tab lists commands such as god, giveall, noclip, notarget and netmode (local respawns). Up/Down browses command history; Escape closes it."}},
    {"REWIND WITH Z",{
        "Hold Z to rewind up to 20 seconds within this level. Release Z and continue from that earlier moment.",
        "Player, monsters, pickups, projectiles, doors, destruction and visual effects go back together.",
        "History is memory-limited. Loading, changing levels or F4 options clears it. Local single-player only."}},
    {"BULLET TIME AND FLASHLIGHT",{
        "Main menu > Controls includes Q weapon wheel, PDA, leaning, weapons and movement; Tab shows shortcuts. Press F once to toggle the flashlight. X toggles bullet time when enabled in F4; bullet time is disabled by default.",
        "F4 > Gameplay > Time controls sets speed from 10 to 100 percent; the default is 30. Aiming stays responsive.",
        "The held flashlight lowers your weapon and blocks firing and tricks until put away. Tune its weighted sway in F4 > Lighting."}},
    {"WEAPONS AND BUNDLED MODS",{
        "F4 > Bundled mods switches Fluid Weapons, weapon sounds and FluidMonsters independently.",
        "The native Fluid Weapons port covers the nine classic weapons, with animated parts, hands, recoil and flashes.",
        "Hold Q for the weapon wheel. Aim with mouse or either controller stick, then release or left-click to equip."}},
    {"WEAPON TRICKS",{
        "Press R to play with the equipped weapon. Right-click adds alternate handling; hold Use with R for inspections.",
        "Press R again to cancel the rocket toss. The chaingun supports repeated R tricks and right-click spin control.",
        "Controller defaults: LT acts like R; LB acts like right-click. Combine them for tricks. Remap in F4 > Controls."}},
    {"XBOX CONTROLLERS",{
        "Use mouse, keyboard or an Xbox-compatible controller whenever you like. Left stick moves; right stick aims.",
        "Defaults: RT fires, A uses doors, B runs, Y opens the wheel, Back opens PDA, X opens the map, LS toggles the lamp.",
        "F4 > Controls remaps buttons and adjusts sensitivity. Optional auto aim follows visible targets during controller fire."}},
    {"FIELD PDA AND DISCOVERIES",{
        "P opens the Field PDA for discovered monsters, weapons, items and powerups. Entries stay known across levels.",
        "The PDA is also beside the weapon wheel. Optional green discovery cards appear only for new discoveries.",
        "F4 > Display > View controls PDA and popups. Combat notices celebrate secrets, pickups, chains and perfect clears."}},
    {"EXPERIMENTAL SLIDING DOORS",{
        "F4 > Destruction > Destruction and doors has Split sliding doors. It is off by default; enable it to try it.",
        "The whole panel splits at the centre, including its upper section. Textured edges, walking and shots match the gap.",
        "Unusual doors stay vertical. Local accelerated play only. Sliding panels cannot be excavated in this trial."}},
    {"BLOOD AND CORPSE GIBS",{
        "F4 > Combat > Blood style selects Tuin Engine or Doom Retro blood. Retro uses its original splat art and corpse trails.",
        "Explosions gib nearby corpses lets rockets and barrels gib dead monsters and fallen marines in single-player.",
        "Retro blood and corpse gibbing start off. Blood, spray, wounds and body motion have separate F4 switches."}},
    {"BOSS ENCOUNTERS",{
        "F4 > Gameplay > Combat and arenas has Boss HP: base + 40% carried ammo. It starts off. Bars are separate.",
        "The first hit locks base HP plus 40% of damage from your carried ammo and owned weapons. Uncollected map ammo does not count.",
        "Bruiser Brothers keep both base pools, split one ammo bonus and get two bars. E2M8: The Cyberdemon. E3M8/E4M8: The Spider Mastermind."}},
    {"BOSS ATTACK PHASES",{
        "F4 > Gameplay > Combat and arenas: Boss attack phases. Optional and off by default; only the four Doom boss maps.",
        "At half HP, Barons fire triple balls. The Cyberdemon gets 50% faster, moos, then fires triple rockets for five seconds.",
        "The Spider fires spread plasma and uses its sight sound before a BFG. You have 1.5 seconds to hide. Bars appear on first hit."}},
    {"THE SPIDER GUARDIANS",{
        "With boss attack phases enabled, the Spider vanishes once at 25% HP in E3M8 or E4M8. It cannot be hit while hidden.",
        "Three special Cacodemons appear: 30% bigger, three times faster, four times the HP, and triple fireball volleys.",
        "Defeat all three and the Spider returns 50% faster to its saved spot, with the same HP. If you stand there, it waits safely."}},
    {"TIMED BERSERK",{
        "F4 > Gameplay > Combat and arenas offers Timed Berserk. It starts off; classic Berserk remains available.",
        "With it enabled, a Berserk pickup grants 30 seconds of 500-damage fist hits and 50 percent faster punches.",
        "A small BERSERK label and red bar show the time left. The effect supports saves and rewind in single-player."}},
    {"CLEAN GAMEPLAY REPLAYS",{
        "F4 > Run Replays > Record from here starts a separate gameplay recording from your current checkpoint.",
        "Rewind with Z to erase mistakes, then continue. Stop and save; replay follows only the final path you kept.",
        "Playback has no replay label and runs bullet-time sections at normal speed. Smooth replay camera eases fast turns."}},
    {"REPLAY FILES AND DIRECTOR",{
        "Load saved .tcr files from F4 > Run Replays. They need a compatible build and the same game and mod files.",
        "Replays are stored in RunReplays inside the game profile. Windows normally uses AppData/Roaming/Local Games/DERP Solid Maps.",
        "F9 Camera Director is separate: place cameras, record level takes, replay them and manage saved camera layouts."}},
    {"WALL VIDEOS",{
        "F4 > Video > Choose video opens a local MP4 or WebM in the top-left corner, with its own audio and volume.",
        "Face a nearby wall and tap Use/E three times quickly to mount it. The framed screen lights the room with video colours.",
        "Choose another video to replace one on the wall. Play along with a recorded run, such as a John Romero playthrough."}},
    {"VIDEO PLAYBACK CONTROLS",{
        "Four quick Use taps switch a corner video to fullscreen. Four in fullscreen or on the wall stop and hide it.",
        "Aim at a wall screen and scroll to resize. Numpad + / - or ] / [ skip 30 seconds; hold to repeat.",
        "F4 provides pause, restart, loop and volume. Ordinary Use presses still open doors while a wall video plays."}},
    {"PNG WALL PICTURES",{
        "F4 > Video > Load PNG pictures is separate from videos. Choose one PNG or several; transparency is supported.",
        "Pictures preview in the corner. Three quick Use taps place one; the next selected picture then previews.",
        "Multiple pictures can share a level. Aim and scroll to resize; four quick Use taps remove the aimed picture."}},
    {"GRAFFITI SPRAYER",{
        "F4 > Graffiti is the way to equip the voxel spray can. Hold fire at a nearby wall and move your aim to draw.",
        "Color wheel chooses hue, saturation and brightness. Presets, spray size and paint pressure are also available.",
        "Paint builds up with soft overspray and drifting mist. Right-click or Put sprayer away returns to your weapon."}},
    {"TINY EXPLORER",{
        "F4 > Game > Tiny explorer shrinks you to ant size. Walk around the familiar level from a new point of view.",
        "Jetpack: fly toward your aim; Space rises, C descends, Shift boosts. Controller A/B rise/descend; LS boosts.",
        "Switch the jetpack off to walk. Return to normal size needs clear space. This optional mode is single-player."}},
    {"DESTRUCTION AND DOORS",{
        "F4 > Destruction controls breakable surfaces, craters and fragments. Animated or scrolling walls are always protected from holes; impact effects remain.",
        "Door options include sparks, shields for locked doors and optional blowouts after three direct rocket hits.",
        "Breachable doors and through-wall damage can bypass map progression. Read each option before enabling it."}},
    {"COMBAT AND MONSTER MOTION",{
        "F4 controls monster flinches, death falls, body motion, wounds and blood. FluidMonsters smooths ground walking.",
        "Hold V to lean left or C to lean right; remap them in Controls. X is reserved for bullet time and Z for rewind. Peeking works around nearby cover in single-player.",
        "Optional arena and monster-AI settings change combat. Cheats live in F5; scored Arcade restricts some assists."}},
    {"LIGHTING AND GLASS",{
        "F4 > Lighting controls sunlight, coloured lamps, glowing surfaces, doorway spill, shadows and flashlight effects.",
        "Shootable lamps and breakable glass react to combat. Water and reflective surfaces have their own settings.",
        "CPU baking is the default; optional GPU baking speeds supported bakes. Nearby teleporter destination views can be toggled in F4 > Textures > Surface detail."}},
    {"SKIES AND ATMOSPHERE",{
        "Detailed skies cover Doom and Doom II. F4 > Atmosphere offers fog, weather, embers, dust and other effects.",
        "Weather is optional. Reflections, ripples, splashes and liquid projectile effects can be adjusted separately.",
        "Outdoor wall finishing is visual only, highly experimental and off by default. Enabling it asks for confirmation."}},
    {"SOUND AND MUSIC",{
        "F4 > Sound controls room acoustics, traced reverberation and echoes travelling through nearby doorways.",
        "Choose speakers or headphone spatial audio. Wall muffling, distance falloff and adjoining-room tails are optional.",
        "Footsteps, splashes, machinery, computers and environmental ambience have separate controls and volume settings."}},
    {"JOHN ROMERO AND BIRTHDAYS",{
        "Romero notes show a portrait and typewriter summaries of sourced remarks on supported original Doom maps.",
        "The first note waits 12 seconds of active play. Later notes wait longer. Seen stories stay remembered through rewind.",
        "Toggle notes below; reset history in F4 > Game. Birthday messages use system dates for Doom, Doom II, Duke 3D and ROTT. Ten holiday greetings follow your local date, including Christmas with falling pixel snow on December 25 and 26."}},
    {"HUD, PHOTOS AND VOXELS",{
        "Choose classic or modern HUD layouts, scale, mugshot style and counters in F4. F8 photo mode has its own help.",
        "F7 saves screenshots. Photo mode offers camera movement, zoom, focus and colour looks; F9 is Camera Director.",
        "VoxelDoom models are supported as an optional external pack. Supply it yourself in the launcher; it is not bundled."}},
    {"MULTIPLAYER AND ARCADE",{
        "The launcher and F4 Multiplayer offer LAN hosting and browsing, co-op or deathmatch, player colours and join-in-play.",
        "Players need matching builds and game files. Rewind, Tiny mode and several gameplay assists are single-player only.",
        "Highscore / Hall of Fame runs disable most mod functions during play, including cheats, rewind, time slow and saving/loading, to keep scores consistent."}},
    {"PERFORMANCE AND FILES",{
        "F4 > Display > View > Show FPS and frame time shows performance. Resolution, MSAA and reflections affect GPU cost.",
        "Performance settings reduce lighting work. The native and Retro blood styles keep their own visual behaviour.",
        "Supply your own IWAD. Classic/Boom maps work; arbitrary GZDoom scripts are not supported. Reopen this guide anytime."}},
    {"TELEPORTER PREVIEWS",{
        "See the other side before stepping in: a nearby teleporter shows the actual exit and the direction you will face.",
        "The shimmering window stays close to the pad, at most 80 map units above its floor, and fits below low ceilings.",
        "Use the switch below to enable or disable previews. Only one nearby visible portal captures at 15 fps to limit GPU work."}}
    ,{"HEAVY STONE SECRET SLABS",{
        "On by default. Concealed manual doors beside secret sectors can open as heavy stone slabs.",
        "A wall-textured slab shakes first, rises slowly, then accelerates with grinding and falling dust. It follows the real opening and respects the sliding-door option.",
        "Detection is conservative and may miss custom-map secrets. Use the switch below; re-enabling requires confirmation. Disable to restore normal artwork."}}
    ,{"DESTRUCTION 2.0",{
        "1.0 already breaks doors and has falling debris. 2.0 adds material-specific crater textures and resistance. Experimental, off by default; needs Breakable surfaces.",
        "Door strength now depends on material and panel size. Chunks bounce against the damaged world and settle (64 pieces maximum, 12 seconds).",
        "Explosion craters and moving-door damage build in the background, then appear with their collision after two ticks. Holes retain the wall colour. Breaches stay separate. Emergency Reset turns this off."}}
    ,{"QUAKEVR ROCKET EXPLOSIONS",{
        "F4 > Environment > Blasts and rubble: QuakeVR rocket explosions. Optional and off by default.",
        "Player rockets burst into textured fireballs, sparks, rock fragments and rising smoke. Molten chunks trail fire and smoke.",
        "Original QuakeVR art and debris mesh, adapted to Tuin. Cosmetic only; damage stays the same. Bounded effects support rewind."}}
    ,{"DOOM RETRO HUDS",{
        "F4 > Display > HUD style includes Doom Retro minimal and Doom Retro widescreen. Choose your style below.",
        "Minimal keeps a small face, health, armour, ammo and key icons at the bottom corners without panels.",
        "Widescreen uses Doom Retro's full-width status bar with live face, weapon slots, keys and ammo reserves. Press H during play to switch between the two HUDs. Rebind Change HUD in Main menu > Controls."}}
    ,{"CARVED IMPACT DENTS",{
        "F4 > Destruction: Carved impact dents (cosmetic). On by default. Enabling Breakable surfaces switches cosmetic dents off.",
        "Bullets leave small pits; rockets and barrels leave larger craters. Monster fireballs and similar projectiles leave craters 25% smaller than rockets. They distort the surface's own texture with a recessed centre and raised rim.",
        "These are visual dents: collision stays solid. Animated walls and liquids are protected. At most 256 marks per level, with rewind support."}}

};
constexpr int guidePageCount=sizeof(guidePages)/sizeof(guidePages[0]);

#include "startup_guide_menu.h"
