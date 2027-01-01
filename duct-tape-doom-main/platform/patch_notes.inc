// Offline release notes shipped with this engine build.
static bool patchNotesOpen=false,patchNotesWasPaused=false;
static int patchNotesScroll=0;
static std::vector<std::string> patchNotesRows;
static std::vector<bool> patchNotesTuin;
static constexpr int patchNotesVisible=15;
static void preparePatchNotes(){
    if(!patchNotesRows.empty())return;
    const char *paragraphs[]={
        "JANUARY 1, 2027   BUILD 2027.01.01.1",
        "*CLEARER RUN HIGHLIGHTS",
        "Larger pixel lettering, brighter warning titles and two-line captions make the recap easier to read. Text appears as soon as each card opens. Each highlight still lasts five seconds.",
        "JANUARY 1, 2027   BUILD 2027.01.01",
        "*RUN HIGHLIGHTS",
        "After the solo tally, see up to three moments from your run. Each card lasts five seconds. Press Fire or Use during a card to skip the recap.",
        "Leave one monster alive to see The One That Got Away. Look for triple kills, close calls, boss finishes and quiet runs. Monsters use sprites or your loaded voxel models.",
        "Run highlights starts on. Find it under F4 > Display > View. After loading a save, combat tracking starts again from that point.",
        "*DOOM EPISODE ENDINGS",
        "With highlights enabled, the solo tally now plays before the episode finale. Advancing during the pause after counting opens the first card.",
        "DECEMBER 31, 2026   BUILD 2026.12.31",
        "*VOXEL TORCH FIX",
        "Tall and short red, green and blue torches keep their original flame frames. The stands stay steady when Smooth voxel animations is enabled. Monster smoothing is unchanged.",
        "*CLEAN RUN REPLAYS",
        "Recordings made with the experimental 22-tick tuinshotty timing keep that timing during playback. Live play still uses the Doom shotgun and 15 ticks between shots.",
        "DECEMBER 30, 2026   BUILD 2026.12.30",
        "*SMOOTH VOXEL ANIMATIONS",
        "Load Cheello's VoxelDoom with accelerated rendering. Enable Voxel models and Smooth voxel animations under F4 > Bundled mods. Smoothing is experimental and off by default.",
        "Spider legs move independently. Walking and attacks blend between poses without changing attack timing. Cyberdemon and Spider Mastermind deaths keep their original frames.",
        "*ATTACK ARENA TEAM BATTLES",
        "Load the updated AttackArena.wad with Doom II and start a fresh MAP01. Press Use on blue ALLY and red ENEMY switches, then turn around. Each team has 17 choices and six reusable spawn pads.",
        "Enemies fight your allies first, even against their own species. When no allies remain, enemies can attack you.",
        "*ADAPTIVE MONSTER AI",
        "On regular maps the optional AI checks your performance every eight seconds. Imps and Cacodemons can fire volleys earlier. Heavy damage eases the pressure.",
        "DECEMBER 29, 2026   BUILD 2026.12.29.2",
        "*ADAPTIVE MONSTER AI",
        "Enable this optional single-player setting under F4 > Monster AI. Monsters try new attacks and team tactics when you are doing well. Pressure eases when you take damage. Off by default.",
        "Watch for the Cyberdemon's stomp and red rocket markers, the Baron's plasma slam and the Arch-vile's fire wall.",
        "*ATTACK ARENA",
        "Load AttackArena.wad with Doom II. Press Use on a portrait switch in MAP01 to spawn a monster. With Adaptive AI enabled, the arena starts at maximum pressure.",
        "*VOXEL MONSTER FIRING POSITIONS",
        "With VoxelDoom loaded, shots start at the guns, hands and mouths of supported monsters. The Mancubus fires both cannons. Direct Cyberdemon rockets fly straight from the barrel. Voxel rockets tilt with their flight path.",
        "DECEMBER 29, 2026   BUILD 2026.12.29.1",
        "*SAFE MODE RENDERING FIXES",
        "Fixed a low-detail crash when drawing sprites and masked walls. Weapons and muzzle flashes remain visible, and floors and ceilings draw within the view.",
        "The classic detail toggle now takes effect during play. The window title identifies Safe Mode.",
        "DECEMBER 29, 2026   BUILD 2026.12.29",
        "*SAFE MODE",
        "Click Safe Mode next to Diagnose Startup if the game fails to open. The picker and game use software rendering in a window for this session. Your game and add-ons stay selected.",
        "Use Play Doom next time to return to your normal graphics settings. If problems continue, try without add-ons and use Diagnose Startup to copy a report.",
        "DECEMBER 28, 2026   BUILD 2026.12.28",
        "*STARTUP DIAGNOSTICS",
        "Use Diagnose Startup beside Play Doom to check game files, add-ons, graphics and recent launches. Copy report lets you share the results. Review filenames before posting.",
        "Missing add-ons stay listed. The launcher reports picker failures and warns when maps need a different base game. For Master Levels choose Doom II.",
        "*HELMET VISORS AND VOXEL BODY",
        "F4 > Display > View > Helmet visor adds bronze or silver frames with subtle movement and ceiling light reflections. First-person body shows your legs when looking down with compatible player voxels. Both options start off.",
        "World shadows and glow no longer show through solid weapon and visor surfaces.",
        "*TUINSHOTTY REPLAYS",
        "Clean runs now record the shotgun cheat state. Held fire uses one shell every 15 game ticks. The super shotgun is unchanged.",
        "DECEMBER 26, 2026   BUILD 2026.12.26",
        "*KEYCARD LIGHTING",
        "Narrow red, blue and yellow door bars now cast light from their visible height. This keeps the glow around the bars and reduces bright patches on the ceiling.",
        "*COLORED BLOOD",
        "Blue and green TuinBlood splashes now use the same detailed floor and wall patterns as red blood. Fresh splashes glint in their own color with Wet Blood Shine enabled.",
        "*TUINSHOTTY",
        "Type tuinshotty in the console to skip the regular shotgun pump. Hold fire for rapid shots. Each shot uses one shell. Type it again to restore the pump. The super shotgun is unchanged.",
        "DECEMBER 25, 2026   BUILD 2026.12.25.5",
        "*FLOORS AND CEILINGS",
        "Fixed gray gaps where visible floors and ceilings could disappear, including in E1M1. The engine still skips hidden rooms.",
        "*GAME PICKER",
        "If a map requires Doom II and you choose Doom, the picker now points you to Doom II. It also checks for Doom episode maps when you choose Doom II.",
        "*CREDITS",
        "F7 now credits video playback, PNG wall pictures, Arcade high scores, photo mode, Camera Director and Run Replays.",
        "DECEMBER 25, 2026   BUILD 2026.12.25.4",
        "*LARGE MAPS",
        "The renderer reuses unchanged geometry and skips more hidden walls, monsters and blood marks. Monsters still move and attack out of sight.",
        "*MOVING DOORS",
        "Opening a door reuses more of the previous lighting calculations to reduce brief pauses.",
        "*CROWDED FIGHTS",
        "Nearby particles share static lighting samples. Dense TuinBlood splatters show the two newest marks per color in each small floor cell. Rewind keeps the full history.",
        "*TUIN HIGHLIGHTS",
        "More Tuin contributions now appear in cyan in F4, F6 and F7.",
        "DECEMBER 25, 2026   BUILD 2026.12.25.3",
        "*VOLUMETRIC LIGHTING",
        "Sunlight, doorway light and artificial lights work independently of fog. Standard and Explosive 2.0 enable all three. Find them in F4 under Advanced options, Atmosphere, Air.",
        "*LAMPS AND SCREENS",
        "Wide fixtures spread light across their width. Dense banks cast less glare. Key strips, switches and monitors cast a softer glow close to the wall.",
        "*LIQUID LAB",
        "Load LiquidLab.wad with Doom II and start MAP01. Follow the pools to the ceiling lights, 40 working buttons and computer gallery.",
        "*TALLY INPUT",
        "Quick left clicks now advance the tally with a controller connected.",
        "*SKY FIXES",
        "Outdoor walls stay visible beside low sky edges. Sunlight follows one direction. Authored episodes and Legacy atmospheric fog start off.",
        "DECEMBER 25, 2026   BUILD 2026.12.25.2",
        "SIGIL AND SIGIL II",
        "Select Ultimate Doom and add either episode or both. SIGIL II now appears under New Game even when SIGIL is absent. The launcher keeps the correct IWAD selected for both episodes.",
        "*PARTICLES AND CONTACT SHADING",
        "Open F4, Advanced options, Atmosphere to adjust Soft particles, Lit particles and Dynamic ambient occlusion separately. All three work with Destruction 2.0 off.",
        "DEFAULTS",
        "New profiles, Standard and Explosive 2.0 enable these effects and Liquid fog. Classic disables them. Water stays clear of liquid fog. Room fog remains off by default.",
        "DECEMBER 25, 2026   BUILD 2026.12.25.1",
        "*CAMPAIGN SAVES",
        "Doom, Doom II, TNT and Plutonia each have six single-player slots. Old shared saves stay on disk but no longer appear in the launcher games. The loader checks map geometry before restoring a save.",
        "*GAME PICKER",
        "Choose game at startup opens a classic menu when two or more supported games are available. The picker plays title music and menu sounds from your IWADs. Choosing a game melts straight into its title screen.",
        "The launcher scans only on request. Enable Include duplicates to see multiple copies of the same filename.",
        "The loading disk keeps its original pixels without stretching into the screen margins.",
        "*PSX-STYLE FILTER",
        "Open F4 > Advanced options > Display > Retro look to try 240-line rendering, 15-bit color and ordered dithering. Menus and the HUD stay sharp.",
        "PREVIOUS UPDATE   2026.12.25",
        "*LIQUID AND ROOM FOG",
        "Open F4 > Advanced options > Atmosphere > QuakeVR fog. Both options start off on new profiles.",
        "Liquid fog adds drifting colored vapor over slime, nukage, blood and lava. Water stays clear. Your previous QuakeVR fog setting now controls Liquid fog.",
        "Room fog adds drifting haze around lights and throughout rooms. Either option gives the handheld flashlight a soft beam. Atmospheric fog stays separate.",
        "Fine dust catches the light in bright areas and in the flashlight beam. Animated liquid surfaces keep steadier lighting.",
        "*CONTROLS",
        "Selecting Standard or Explosive 2.0 turns on Mouse look and Controller auto aim. Classic leaves both settings alone.",
        "PREVIOUS UPDATE   2026.12.24.5",
        "*DESTRUCTION 2.0",
        "Rocket blasts now clear floating texture fragments from damaged walls, ledges and ceilings, including in existing saves.",
        "The renderer skips off-screen crater interiors and debris where possible. Blast damage and collision stay in place.",
        "PREVIOUS UPDATE   2026.12.24.4",
        "*NETMODE RESPAWN FIX",
        "Fixed a crash after dying with F5 Netmode enabled on E1M4 and other maps with similar start angles. You can respawn and recover your backpack as usual.",
        "*ENHANCED LIQUIDS",
        "Enhanced liquids are on by default for new profiles, Standard and Explosive 2.0. Classic keeps the original look. Change this in F4 > Advanced options > Liquids.",
        "Water, blood, sludge, nukage and lava have moving waves and pixel-sharp textures. Lava keeps a softer edge around the hot channels. Splash animations are included.",
        "*TUINBLOOD AND VOXEL INTEGRATION",
        "Blood pools and gibs respond to room light and the flashlight. Shots can splash blood behind a monster. Blue and green stains keep their colour.",
        "Load nashgore_voxels_official.pk3 alongside VoxelDoom for bouncing pieces. No base NashGore pack is needed.",
        "*CHRISTMAS EVE",
        "The title screen greets you on December 24. Snow continues through December 26.",
        "*DRYING TOXIC WASTE",
        "Barrel splashes stay wet for 15 seconds. Over the next 45 seconds they lose their shine and leave dark green stains on walls and floors.",
        "*TUINBLOOD SPRAY",
        "Hits sometimes spray blood sideways. Gibs spurt at different heights and leave a short trail as they slide.",
        "ROCKET EXPLOSIONS",
        "New profiles, Standard and Explosive 2.0 use QuakeVR explosions. Classic keeps the original blast. Damage stays the same.",
        "F7 now lists the team and sources behind the new effects. Open it from the title screen.",
        "*FLASHLIGHT AND HEADLAMP",
        "Both beams reveal fine drifting dust and a soft haze that fades against nearby surfaces. Dust is half its preview size. Adjust Atmospheric fog and Dust motes separately in F4.",
        "*TUINBLOOD",
        "New profiles and Standard use TuinBlood. Existing profiles keep their saved choice. Switch under F4 > Advanced options > Combat > Blood style.",
        "Fresh blood reflects the room. Droplets splash and leave wall drips. Shots through bodies and nearby barrel blasts can spray blood even with corpse gibbing off.",
        "*BARREL EXPLOSIONS",
        "Fine sparks can bounce off walls once and heavier embers twice. They slow down and cool as they fly.",
        "Fast jets of waste burst out first. Slower drops splash again on walls and floors. Reflective puddles form on the ground and waste runs down crater slopes.",
        "Standard and Explosive 2.0 enable toxic residue. Classic leaves it off. Turn it off under Environment > Blasts and rubble to keep just the sparks.",
        "*CONTROLLER TALLY CONFIRM",
        "Press A / South to finish the count. Release and press again to advance, regardless of gameplay remaps.",
        "DECEMBER 23, 2026",
        "STANDARD LIGHT BLEED RESTORED",
        "Standard and Explosive 2.0 enable emissive texture glow and bounced light again. Reselect the preset and apply it to restore coloured light bleed in an existing profile. Classic keeps its original lighting style.",
        "*CREDITS AND LICENCES",
        "F7 on the title/menu opens the offline credits and full licence viewer. Tuin feature development, original engine authors, native adaptations, art, libraries and original archive notices are included. Gameplay F7 remains Screenshot.",
        "*ULTRA-VIOLENCE II",
        "New difficulty: Ultra-Violence II. Ultra-Violence monster placement, damage and ammunition with fast monsters enabled. No Nightmare respawns or doubled ammo. Choose it before Nightmare in the New Game menu.",
        "Netmode deaths now leave a recoverable backpack with your weapons, ammo and backpack capacity. The LibreQuake backpack mesh and skin are embedded in the EXE. Keys stay with you; leftover ammo remains when you are full.",
        "Optional HSV Dither, adapted from the supplied Immorpher effect, is in Advanced options > Display. It starts off. Brightness, saturation, banding, thirteen patterns and pixel scale are adjustable; HUD and menus stay sharp.",
        "Tuin keeps its own menu graphics and Doom lettering when playing Back to Saturn X and other add-ons. Maps, world textures, music and in-game HUD resources keep their normal add-on overrides.",
        "Back to Saturn X Episodes 1 and 2 retain their own sky artwork. Their six sky variants are excluded from procedural buildings and cloud layers; other WAD sky enhancements are unchanged.",
        "F6 on the title/menu screen opens these notes. Use arrows, Page Up/Down or the mouse wheel to scroll. F6 quicksave during gameplay is unchanged.",
        "",
        "*DECEMBER 22: FLYING F5 HEAD AND SPRITE FEET",
        "Fixed monster sprites sinking into dry floors during hit flinches. The flinch now keeps the same floor adjustment as the normal sprite. Fluid walking and collision are unchanged.",
        "The Doomguy head flies around the F5 cheats menu with ten routines: turns, barrel rolls, somersaults, double spins, wiggles, nods, figure-eights, twisting rolls, bounces and backward glances.",
        "The title screen shows F4 for options, F5 for cheats (ingame) and F6 for latest changes.",
        "",
        "*DECEMBER 22: DOOR SHIELDS",
        "Fixed red shield effects on tagged Doom II key doors. Selecting Explosive 2.0 or enabling Destruction 2.0 also enables switch-operated door shields. Reselect the preset to apply its defaults.",
        "",
        "*DECEMBER 22: OPTIONS AND SMOOTHER DESTRUCTION",
        "F4 opens a compact Doom-font menu with Standard, Classic and Explosive 2.0 presets. All three turn window glass off. Advanced options contains the full settings catalogue. Manual changes show Custom.",
        "HUD changes preview live. H cycles minimal, widescreen and original-width classic HUDs. The centered classic bar keeps game scenery visible beside it.",
        "Optional Retro rendering adds 200- or 400-row scene pixels. It starts off. Menus and HUDs stay sharp. Classic restores normal chaingun speed.",
        "Destruction 2.0 spreads crater construction and wall/floor clipping over frames, and reuses unchanged crater sections. Large destruction scenes can still be demanding.",
        "Only rockets project a nearby ground crater when hitting actors. Monster fireballs still leave their direct wall/floor impacts.",
        "A lag indicator ignores the first five seconds of a level. The experimental kamehameha console cheat provides a charged beam and one spherical explosion; right-click uses its quick version.",
        "",
        "*DECEMBER 21: HUD, MONSTER SIGHT AND HEADLAMP",
        "The minimal HUD shakes its face and health percentage when damaged. Full-HUD keys are centered. Monster sight checks use a faster path through unchanged geometry.",
        "Tap F for the handheld flashlight; hold F for the headlamp. X is time slow, disabled by default. Change bindings in the main menu Controls screen."
    };
    for(const char *text:paragraphs){
        // A leading star marks Tuin feature headings, including every wrapped row.
        bool tuin=*text=='*';
        std::string paragraph=text+int(tuin),line;size_t at=0;
        auto push=[&](const std::string &row){patchNotesRows.push_back(row);patchNotesTuin.push_back(tuin);};
        if(paragraph.empty()){push("");continue;}
        while(at<paragraph.size()){
            auto end=paragraph.find(' ',at);if(end==std::string::npos)end=paragraph.size();
            auto word=paragraph.substr(at,end-at),next=line.empty()?word:line+" "+word;
            if(!line.empty()&&textWidth(next)>552){push(line);line=word;}else line=next;
            at=end+1;
        }
        if(!line.empty())push(line);
        push("");
    }
}
static void closePatchNotes(){patchNotesOpen=false;paused=patchNotesWasPaused;}
static void patchNotesKey(int key){
    preparePatchNotes();int end=std::max(0,int(patchNotesRows.size())-patchNotesVisible);
    switch(key){
    case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F6:closePatchNotes();return;
    case SDL_SCANCODE_UP:--patchNotesScroll;break;
    case SDL_SCANCODE_DOWN:++patchNotesScroll;break;
    case SDL_SCANCODE_PAGEUP:patchNotesScroll-=patchNotesVisible;break;
    case SDL_SCANCODE_PAGEDOWN:case SDL_SCANCODE_SPACE:patchNotesScroll+=patchNotesVisible;break;
    case SDL_SCANCODE_HOME:patchNotesScroll=0;break;
    case SDL_SCANCODE_END:patchNotesScroll=end;break;
    }
    patchNotesScroll=std::clamp(patchNotesScroll,0,end);
}
static void drawPatchNotes(unsigned *pixels){
    image=pixels;loadFont();preparePatchNotes();fill(0,0,width,height,0xf008080b);
    doomHomeText("LATEST CHANGES",40,22,3,0xffff5438);
    doomHomeText("CYAN = TUIN FEATURES",40,62,1,tuinColor);
    fill(40,84,560,1,0xff6a2424);
    for(int row=0;row<patchNotesVisible;++row){int at=patchNotesScroll+row;if(at>=int(patchNotesRows.size()))break;
        const auto &line=patchNotesRows[at];bool heading=line.rfind("DECEMBER",0)==0||line.rfind("LATEST:",0)==0;
        bool tuin=patchNotesTuin[at];
        doomHomeText(line,40,100+row*16,1,tuin?tuinColor:heading?0xffff7560:0xffe6e1d8);
    }
    fill(40,347,560,1,0xff6a2424);
    doomHomeText("ARROWS / PGUP / PGDN / WHEEL: SCROLL",40,359,1,0xffc7ba9b);
    doomHomeText("ESC / F6: BACK",40,379,1,0xffffa070);
    char page[40];snprintf(page,sizeof(page),"%d / %d",patchNotesScroll+1,int(patchNotesRows.size()));
    doomHomeText(page,600-textWidth(page),379,1,0xffc7ba9b);
}
