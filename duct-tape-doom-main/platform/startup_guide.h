/* Included by settings_menu.cpp after its font/layout helpers. Uses the same
   640x400 panel coordinates for drawing, mouse hit testing and keyboard focus. */
#include "../assets/guide/portrait.h"
#include "../assets/guide/cursor.h"

struct GuideState {
    bool open=false,wasPaused=false,startupChecked=false;
    int page=0,focus=4;
    SDL_Cursor *cursor=nullptr,*previousCursor=nullptr;
} guide;
struct GuidePage {const char *title;const char *paragraphs[3];};
static const GuidePage guidePages[]={
    {"WELCOME",{
        "Welcome to Tuin Engine. Classic Doom worlds with new ways to fight, explore, create and replay.",
        "This guide covers the main features. Use the wheel or arrow keys for pages; click Next or Continue at any time.",
        "Turn rewind, bullet time and Romero notes on or off below. Show on startup is saved; reopen via F4 > Game."}},
    {"MENUS AND SHORTCUTS",{
        "F4 opens settings; Tab changes category, arrows select, and the wheel scrolls. Escape applies; F10 discards edits.",
        "F5 opens cheats and test tools. F7 takes a screenshot, F8 opens photo mode, and F11 toggles fullscreen.",
        "F4 > Game includes map selection and this guide. Most features have their own switch and help text."}},
    {"REWIND WITH Z",{
        "Hold Z to rewind up to 20 seconds within this level. Release Z and continue from that earlier moment.",
        "Player, monsters, pickups, projectiles, doors, destruction and visual effects go back together.",
        "History is memory-limited. Loading, changing levels or F4 options clears it. Local single-player only."}},
    {"BULLET TIME AND FLASHLIGHT",{
        "Tap F to toggle bullet time. Hold F for 0.3 seconds to toggle the flashlight without also slowing time.",
        "F4 > Gameplay > Time controls sets speed from 10 to 100 percent; the default is 30. Aiming stays responsive.",
        "Switch bullet time off below or in F4. The flashlight hold remains available. Time assists are single-player."}},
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
    {"BLOOD AND CORPSE GIBS",{
        "F4 > Combat > Blood style selects Tuin Engine or Doom Retro blood. Retro uses its original splat art and corpse trails.",
        "Explosions gib nearby corpses lets rockets and barrels gib dead monsters and fallen marines in single-player.",
        "Retro blood and corpse gibbing start off. Blood, spray, wounds and body motion have separate F4 switches."}},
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
        "F4 > Destruction controls breakable surfaces, craters, through-wall breaches and detached fragments.",
        "Door options include sparks, shields for locked doors and optional blowouts after three direct rocket hits.",
        "Breachable doors and through-wall damage can bypass map progression. Read each option before enabling it."}},
    {"COMBAT AND MONSTER MOTION",{
        "F4 controls monster flinches, death falls, body motion, wounds and blood. FluidMonsters smooths ground walking.",
        "Corner peeking has remappable keys in Controls. It leans the view around nearby cover in single-player.",
        "Optional arena and monster-AI settings change combat. Cheats live in F5; scored Arcade restricts some assists."}},
    {"LIGHTING AND GLASS",{
        "F4 > Lighting controls sunlight, coloured lamps, glowing surfaces, doorway spill, shadows and flashlight effects.",
        "Shootable lamps and breakable glass react to combat. Water and reflective surfaces have their own settings.",
        "CPU baking is the default. Optional GPU baking accelerates supported bakes; indoor maps still have local light."}},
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
        "Toggle notes below; reset history in F4 > Game. Birthday messages use system dates for Doom, Doom II, Duke 3D and ROTT."}},
    {"HUD, PHOTOS AND VOXELS",{
        "Choose classic or modern HUD layouts, scale, mugshot style and counters in F4. F8 photo mode has its own help.",
        "F7 saves screenshots. Photo mode offers camera movement, zoom, focus and colour looks; F9 is Camera Director.",
        "VoxelDoom models are supported as an optional external pack. Supply it yourself in the launcher; it is not bundled."}},
    {"MULTIPLAYER AND ARCADE",{
        "The launcher and F4 Multiplayer offer LAN hosting and browsing, co-op or deathmatch, player colours and join-in-play.",
        "Players need matching builds and game files. Rewind, Tiny mode and several gameplay assists are single-player only.",
        "Arcade and Hall of Fame track scored runs. Scored modes restrict cheats and assists to keep their rules consistent."}},
    {"PERFORMANCE AND FILES",{
        "F4 > Display > View > Show FPS and frame time shows performance. Resolution, MSAA and reflections affect GPU cost.",
        "Performance settings reduce lighting work. The native and Retro blood styles keep their own visual behaviour.",
        "Supply your own IWAD. Classic/Boom maps work; arbitrary GZDoom scripts are not supported. Reopen this guide anytime."}}
};
constexpr int guidePageCount=sizeof(guidePages)/sizeof(guidePages[0]);

template<size_t N> std::vector<unsigned> guideDecode(const uint32_t (&runs)[N],int count){
    std::vector<unsigned> pixels;pixels.reserve(count);
    for(size_t i=0;i+1<N;i+=2)pixels.insert(pixels.end(),runs[i],runs[i+1]);
    return pixels;
}
void guideOpen(){
    if(guide.open)return;
    guide.open=true;guide.page=0;guide.focus=4;guide.wasPaused=paused;
    if(!netgame)paused=true;
    guide.previousCursor=SDL_GetCursor();
    if(!guide.cursor){
        static auto pixels=guideDecode(guideHandRuns,guideHandWidth*guideHandHeight);
        SDL_Surface *surface=SDL_CreateSurfaceFrom(guideHandWidth,guideHandHeight,SDL_PIXELFORMAT_ARGB8888,pixels.data(),guideHandWidth*4);
        if(surface){guide.cursor=SDL_CreateColorCursor(surface,20,4);SDL_DestroySurface(surface);}
    }
    if(guide.cursor)SDL_SetCursor(guide.cursor);
    SDL_ShowCursor();
}
void guideClose(){
    if(!guide.open)return;
    paused=guide.wasPaused;guide.open=false;
    SDL_SetCursor(guide.previousCursor?guide.previousCursor:SDL_GetDefaultCursor());
    guide.previousCursor=nullptr;
}
void showGuideFromSettings(){closePanel();guideOpen();}
void guidePage(int direction){
    guide.page=std::clamp(guide.page+direction,0,guidePageCount-1);
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
}
void guideActivate(int control){
    guide.focus=control;
    if(control==0){settings.rewind=!settings.rewind;settingsChanged();}
    else if(control==1){settings.bulletTime=!settings.bulletTime;settingsChanged();}
    else if(control==2){settings.startupGuide=!settings.startupGuide;settingsChanged();}
    else if(control==3){guidePage(-1);return;}
    else if(control==4){if(guide.page+1==guidePageCount)guideClose();else guidePage(1);return;}
    else if(control==5)guideClose();
    else if(control==6){settings.romeroCommentary=!settings.romeroCommentary;settingsChanged();}
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));
}
void guideKey(int key,int shift){
    switch(key){
    case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F4:guideClose();break;
    case SDL_SCANCODE_LEFT:case SDL_SCANCODE_PAGEUP:guidePage(-1);break;
    case SDL_SCANCODE_RIGHT:case SDL_SCANCODE_PAGEDOWN:guidePage(1);break;
    case SDL_SCANCODE_HOME:guide.page=0;break;
    case SDL_SCANCODE_END:guide.page=guidePageCount-1;break;
    case SDL_SCANCODE_TAB:guide.focus=(guide.focus+(shift?6:1))%7;break;
    case SDL_SCANCODE_UP:guide.focus=(guide.focus+6)%7;break;
    case SDL_SCANCODE_DOWN:guide.focus=(guide.focus+1)%7;break;
    case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_SPACE:guideActivate(guide.focus);break;
    default:break;
    }
}
void guideMouse(int x,int y,int button){
    if(button==4||button==5){guidePage(button==4?-1:1);return;}
    int control=-1;
    if(x>=240&&x<624&&y>=256&&y<280)control=0;
    else if(x>=240&&x<624&&y>=288&&y<312)control=1;
    else if(x>=16&&x<430&&y>=320&&y<344)control=2;
    else if(x>=16&&x<216&&y>=288&&y<312)control=6;
    else if(y>=368&&y<394){
        if(x>=16&&x<128)control=3;
        else if(x>=144&&x<256)control=4;
        else if(x>=480&&x<624)control=5;
    }
    if(control<0)return;
    guide.focus=control;
    if(button==1)guideActivate(control);
}
void guideButton(int x,int y,int w,const std::string&label,int control,bool enabled=true){
    fill(x,y,w,24,guide.focus==control&&enabled?selectionBar:0xff203137);
    if(guide.focus==control&&enabled)fill(x,y,w,1,heading);
    drawTextAt(label,x+8,y/cellHeight,enabled?bright:dim);
}
void guideDraw(unsigned *pixels){
    image=pixels;loadFont();fill(0,0,width,height,0xff0a1316);
    fill(0,0,width,32,0xff18292c);
    drawText("TUIN ENGINE // FIELD GUIDE",2,0,heading);
    drawTextRight(std::to_string(guide.page+1)+" / "+std::to_string(guidePageCount),78,0,description);
    fill(228,48,1,264,separator);
    fill(16,48,200,256,0xff0c191d);
    static auto art=guideDecode(guidePortraitRuns,guidePortraitWidth*guidePortraitHeight);
    for(int y=0;y<224;++y)for(int x=0;x<224;++x){
        unsigned c=art[(y*guidePortraitHeight/224)*guidePortraitWidth+x*guidePortraitWidth/224],a=c>>24;
        if(!a)continue;
        unsigned &out=image[(64+y)*width+4+x];
        if(a==255)out=c;
        else {unsigned result=0xff000000u;for(int shift=0;shift<24;shift+=8)result|=((((c>>shift)&255)*a+((out>>shift)&255)*(255-a))/255)<<shift;out=result;}
    }
    guideButton(16,288,200,std::string("ROMERO NOTES: ")+(settings.romeroCommentary?"ON":"OFF"),6);
    const auto &page=guidePages[guide.page];drawTextAt(page.title,240,3,heading);
    int row=5;
    for(auto paragraph:page.paragraphs){
        auto lines=wrap(paragraph,376,3);
        for(auto &line:lines)drawTextAt(line,240,row++,text);
        ++row;
    }
    guideButton(240,256,384,std::string("Z REWIND: ")+(settings.rewind?"ON":"OFF"),0);
    guideButton(240,288,384,std::string("F BULLET TIME: ")+(settings.bulletTime?"ON":"OFF"),1);
    if(guide.focus==2)fill(16,320,414,24,0xff203137);
    fill(24,324,12,12,settings.startupGuide?onColor:dim);
    if(settings.startupGuide)drawTextAt("X",26,20,0xff0a1316);
    drawTextAt(std::string("SHOW THIS GUIDE ON STARTUP: ")+(settings.startupGuide?"ON":"OFF"),48,20,bright);
    drawText("CLICK TO CHOOSE / WHEEL OR ARROWS: PAGES / TAB: FOCUS",2,22,description);
    guideButton(16,368,112,"PREVIOUS",3,guide.page>0);
    guideButton(144,368,112,guide.page+1==guidePageCount?"FINISH":"NEXT",4);
    guideButton(480,368,144,"CONTINUE",5);
}
void guideStartup(){
    if(guide.startupChecked||!settings.accelerated)return;
    if(gamestate!=GS_LEVEL&&gamestate!=GS_DEMOSCREEN)return;
    guide.startupChecked=true;
    if(!settings.startupGuide||netgame||demoplayback||demorecording)return;
    if(M_CheckParm((char*)"-rendercheck")&&!M_CheckParm((char*)"-renderguide"))return;
#ifdef DOOM_TEST_DRIVER
    if(!getenv("DOOM_TEST_STARTUP_GUIDE")&&!M_CheckParm((char*)"-renderguide"))return;
#endif
    guideOpen();
}
void guideShutdown(){
    guideClose();
    if(guide.cursor)SDL_DestroyCursor(guide.cursor);
    guide.cursor=guide.previousCursor=nullptr;
}
