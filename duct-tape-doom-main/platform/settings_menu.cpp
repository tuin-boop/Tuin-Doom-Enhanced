/* The in-game F4 graphics panel. It draws into its own 640x400 image on a
 * grid of 8x16 cells, like a text-mode setup program, in the WAD's own small
 * font (STCFN), uppercase as in DOOM's messages; the renderer scales it by
 * whole pixels over the dimmed view. Changes apply when the panel closes. */
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "guide_font.h"
#include "loading_disk.h"
extern "C" {
#include "doomtype.h"
#include "doomdef.h"
#include "s_sound.h"
#include "w_wad.h"
#include "z_zone.h"
#include "doomstat.h"
#include "m_argv.h"
#include "g_game.h"
#include "p_tiny.h"
#include "p_kamehameha.h"
#include "p_tick.h"
#include "p_rewind.h"
#include "p_run_replay.h"
#include "st_stuff.h"
#include "m_arcade.h"
#include "p_local.h"
#include "i_system.h"
#include "i_lan.h"
extern boolean paused;
extern void M_OpenLanMenu(void);
extern int Menu_BrandOpen(void);
extern int Menu_CheatsOpen(void);
extern void I_ResetRomeroNotes(void);
#ifdef DOOM_TEST_DRIVER
extern int p_breakablewalls,p_throughwalls,p_breachdoors,p_sidewaysdoors,p_destruction2;
#endif
}
#include <SDL3/SDL.h>
#include "i_render3d.h"
#include "scene3d.h"
#include "settings_panel.h"
#include "scene3d/retro_hud.h"
#include "video_player.h"
#include "scene3d/picture_wall.h"
#include "scene3d/graffiti.h"
#include "game_profile.h"

using namespace doom3d;

namespace {
// One row of the current tab: a section heading (option null) or an option.
struct Line { const OptionSection *section; Option *option; std::string location; };

struct Panel {
    bool open=false,wasPaused=false,home=true;
    int homeRow=0,preset=0;
    Settings opened;
    int aiWarning=0;
    bool wallWarning=false,wallWarningYes=false,secretWarning=false,d2Warning=false;
    bool binding=false,colorWheel=false;
    bool searching=false,searchEditing=false;
    std::string query;
    Settings draft,defaults; // defaults: as R sets them, for the per-option reset and marks
    std::vector<OptionTab> tabs;
    std::vector<Line> lines;
    int tab=0,selected=0,scroll=0,tabScroll=0;
    
} panel;
static int selectedMap=0;
static std::vector<std::string> mapNames;
static std::vector<std::pair<int,int>> mapNumbers;
static std::string videoStatus;
void chooseVideo(){pictureWallCancelPreview();videoPlayer::choose();}
void addVideoTab(){
    videoStatus=videoPlayer::status();
    auto action=[](const char *name,const char *tip,void (*call)()){
        Option o{};o.kind=OptionKind::Action;o.key="";o.title=name;o.tip=tip;o.action=call;return o;
    };
    Option show{};show.kind=OptionKind::Check;show.key="";show.title="Show video";show.flag=&videoPlayer::visible;
    show.tip="Show the video in the top-left corner. Switching this off also pauses video and its audio.";
    Option repeat=show;repeat.title="Loop video";repeat.flag=&videoPlayer::loop;repeat.tip="Restart the video when it ends.";
    Option size{};size.kind=OptionKind::Choice;size.key="";size.title="Video size";size.tip="Percentage of the screen width. Original video proportions are preserved.";size.flag=&videoPlayer::size;
    size.items={"Small","Medium","Large","Extra large"};size.values={20,25,33,40};
    Option volume{};volume.kind=OptionKind::Slider;volume.key="";volume.title="Video volume";volume.tip="Video audio volume, independent of game sound. Zero mutes the video.";volume.number=&videoPlayer::volume;volume.low=0;volume.high=100;volume.step=5;
    panel.tabs.push_back({"Video",{{"Local video player",{
        action("Choose video...",videoStatus.c_str(),chooseVideo),show,
        action("Pause / resume","Pause or resume the video without stopping your game.",videoPlayer::pause),
        action("Restart video","Play the current video from the beginning.",videoPlayer::restart),
        action("Back 30 seconds","Rewind thirty seconds. Tap or hold Numpad - or [ while watching.",videoPlayer::seekBack),
        action("Forward 30 seconds","Skip ahead thirty seconds. Tap or hold Numpad + or ] while watching.",videoPlayer::seekForward),
        size,volume,repeat,action("Stop video","Close the video and release its decoder and audio stream.",videoPlayer::stop)
    }},{"Wall pictures (PNG)",{
        action("Load PNG pictures...","Choose one or several PNG files. Preview each in the corner, then tap Use three times at a wall. Transparency is preserved.",pictureWallChoose),
        action("Cancel picture preview","Hide the PNG preview and cancel any queued pictures. Placed pictures remain on the walls.",pictureWallCancelPreview),
        action("Remove aimed picture","Remove the PNG picture you are looking at. Four quick Use taps also remove it.",pictureWallRemoveTarget),
        action("Clear wall pictures","Remove all placed PNG pictures from this level.",pictureWallClear)
    }}}});
}
void markCustomPreset(){panel.preset=-1;panel.draft.appearancePreset=-1;}
void closePanel();
void previewHud();
void discardPanel();
void showGuideFromSettings();
void recordRun(){closePanel();RunReplay_Record();}
void stopRun(){closePanel();RunReplay_Stop();}
void replayRun(){closePanel();RunReplay_PlayLatest();}
void selectedRun(void*,const char*const*files,int){if(files&&files[0])RunReplay_PlayFile(files[0]);}
void chooseRun(){closePanel();static const SDL_DialogFileFilter filter[]={ {"Tuin clean gameplay replay","tcr"} };SDL_ShowOpenFileDialog(selectedRun,nullptr,SDL_GetKeyboardFocus(),filter,1,nullptr,false);}
void addRunReplayTab(){
    auto action=[](const char*name,const char*tip,void(*call)()){Option o{};o.kind=OptionKind::Action;o.key="";o.title=name;o.tip=tip;o.action=call;return o;};
    Option smooth{};smooth.kind=OptionKind::Check;smooth.key="run_replay_smooth";smooth.title="Smooth replay camera";smooth.flag=&panel.draft.runReplaySmooth;smooth.tip="Ease fast mouse turns and vertical look during playback. Recorded aim and shots stay exact. Enabled by default; works with existing clean-run recordings.";
    panel.tabs.push_back({"Run Replays",{{"Clean gameplay recording",{
        smooth,
        action("Record from here","Reload a checkpoint at your current position and record gameplay. Hold Z to erase mistakes from the recording. Separate from Camera Director.",recordRun),
        action("Stop and save recording","Save your final timeline in RunReplays. Rewound and discarded actions are removed; the replay contains only the path you kept.",stopRun),
        action("Replay latest run","Replay the latest clean run with its original gameplay settings. Requires compatible engine and game files.",replayRun),
        action("Load replay file...","Choose a saved .tcr clean gameplay replay.",chooseRun),
        action("Stop replay / resume game","Leave playback and resume playing from the current replay position.",stopRun)
    }}}});
}
void openPaintWheel();
void equipGraffiti(){closePanel();graffitiEquip();}
void addGraffitiTab(){
    auto action=[](const char *name,const char *tip,void (*call)()){Option o{};o.kind=OptionKind::Action;o.key="";o.title=name;o.tip=tip;o.action=call;return o;};
    auto slider=[](const char *name,float *value,float low,float high,float step,const char *tip){Option o{};o.kind=OptionKind::Slider;o.key="";o.title=name;o.tip=tip;o.number=value;o.low=low;o.high=high;o.step=step;return o;};
    Option color{};color.kind=OptionKind::Choice;color.key="";color.title="Color preset";color.tip="Choose a preset, or open Color wheel to mix any color. Wheel colors appear as Custom.";color.flag=&graffitiColor;
    color.items={"Red","Orange","Yellow","Green","Cyan","Blue","Violet","Magenta","Pink","White","Black","Silver","Custom"};
    for(int i=0;i<13;++i)color.values.push_back(i);
    panel.tabs.push_back({"Graffiti",{{"Spray can",{
        action("Equip sprayer","Only available here in F4. Hold left mouse or controller fire at a nearby wall. Move your aim to draw. Right mouse puts it away.",equipGraffiti),
        action("Put sprayer away","Return to your regular weapon.",I_GraffitiPutAway),
        action("Color wheel...","Click or drag around the wheel to choose your paint. The center is white, the edge is saturated. Adjust brightness for darker colors.",openPaintWheel),color,
        slider("Spray size",&graffitiSize,1,16,1,"Small for outlines, larger for filling. Spraying farther away gives a wider, softer mark."),
        slider("Paint pressure",&graffitiPressure,10,100,5,"How quickly paint builds up. Hold still for a dense coat; sweep quickly for a light mist."),
        action("Clear graffiti","Remove your painted graffiti from this level. Paint is cosmetic and resets when a level is loaded.",graffitiClear)
    }}}});
}
void openMultiplayer(){closePanel();M_OpenLanMenu();}
void addMultiplayerTab(){
    Option lobby{};lobby.kind=OptionKind::Action;lobby.key="";lobby.title="Host / join LAN game";
    lobby.tip="Open the multiplayer menu. Host a match or join another computer on your LAN. Use the same build and game files.";lobby.action=openMultiplayer;
    panel.tabs.insert(panel.tabs.begin(),{"Multiplayer",{{"LAN multiplayer",{lobby}}}});
}
void startSelectedMap(){
    if(netgame)return;
    if(selectedMap<0||selectedMap>=(int)mapNumbers.size())return;
    auto map=mapNumbers[selectedMap];closePanel();
    G_DeferedInitNew(gameskill,map.first,map.second);
}
void shrinkPlayer(){if(P_SetTiny(&players[consoleplayer],true))closePanel();}
void growPlayer(){if(P_SetTiny(&players[consoleplayer],false))closePanel();}
void addMapTab(){
    mapNames.clear();mapNumbers.clear();selectedMap=0;
    for(int episode=1;episode<=(gamemode==commercial?1:9);++episode)
        for(int map=1;map<=(gamemode==commercial?32:9);++map){
            char name[9];if(gamemode==commercial)snprintf(name,sizeof(name),"MAP%02d",map);else snprintf(name,sizeof(name),"E%dM%d",episode,map);
            if(W_CheckNumForName(name)<0)continue;
            if(episode==gameepisode&&map==gamemap)selectedMap=(int)mapNames.size();
            mapNames.emplace_back(name);mapNumbers.emplace_back(episode,map);
        }
    if(mapNames.empty())return;
    Option map{};map.kind=OptionKind::Choice;map.key="";map.title="Map";map.tip="Choose a loaded map, then select Start map. This starts a new game on that map.";map.flag=&selectedMap;
    for(size_t n=0;n<mapNames.size();++n){map.items.push_back(mapNames[n].c_str());map.values.push_back((int)n);}
    Option start{};start.kind=OptionKind::Action;start.key="";start.title="Start map";start.tip="Start the selected map at the current difficulty. Current level progress will be replaced.";start.action=startSelectedMap;
    auto action=[](const char *title,const char *tip,void (*call)()){Option o{};o.kind=OptionKind::Action;o.key="";o.title=title;o.tip=tip;o.action=call;o.enabled=[](const Settings&){return gamestate==GS_LEVEL&&!netgame&&!demoplayback&&!demorecording&&players[consoleplayer].playerstate==PST_LIVE;};return o;};
    Option jet{};jet.kind=OptionKind::Check;jet.key="";jet.title="Tiny jetpack";jet.flag=&tinyJetpack;jet.tip="While tiny: hover and fly toward your aim. Space rises, C descends, Shift boosts. Controller: A up, B down, left stick click boost. Switch off to walk.";
    Option tutorial{};tutorial.kind=OptionKind::Action;tutorial.key="";tutorial.title="Startup guide";tutorial.tip="Read the illustrated guide and choose your rewind, bullet-time and startup preferences.";tutorial.action=showGuideFromSettings;
    Option resetNotes{};resetNotes.kind=OptionKind::Action;resetNotes.key="";resetNotes.title="Reset commentary history";resetNotes.tip="Allow Romero notes to appear again. Only fully displayed notes count as seen. With commentary enabled, the next note starts after 12 seconds of active play.";resetNotes.action=I_ResetRomeroNotes;
    panel.tabs.insert(panel.tabs.begin(),{"Game",{{"Getting started",{tutorial,resetNotes}},{"Change map",{map,start}},{"Tiny explorer",{
        action("Shrink to ant size","Become 1/128 of normal size, with a matching collision body and camera. Single player. Off by default on new levels.",shrinkPlayer),jet,
        action("Return to normal size","Grow back at your current position. If the space is too small, move into an open area first.",growPlayer)
    }}}});
}

// The image is a grid of 8x16 character cells, 80 columns by 25 rows.
const int width=DOOM_SETTINGS_WIDTH,height=DOOM_SETTINGS_HEIGHT,cellWidth=8,cellHeight=16;
const int listRow=2,visibleLines=17,sidebarLines=17,descriptionRow=20,descriptionLines=4,helpRow=24;
const int leftColumn=20,rightColumn=78,sliderColumns=14,valueColumns=6;

// Colors as 0xAARRGGBB, the byte order of the B8G8R8A8 texture.
const unsigned backdrop=0xc8080808,separator=0xff3a3a3a,text=0xffe6e6e6,heading=0xffe8b040,dim=0xff686868,
               description=0xffb4b4b4,selectionBar=0xff7a1414,bright=0xffffffff,onColor=0xff8cd48c,
               tabBar=0xffa01818,track=0xff505050,trackFill=0xffd03030;

unsigned *image;

void fill(int x,int y,int w,int h,unsigned color) {
    for(int row=std::max(0,y);row<std::min(height,y+h);++row)
        std::fill(image+row*width+std::max(0,x),image+row*width+std::min(width,x+w),color);
}

// The game's small font ('!' to '_', Game_FontLump: DOOM's STCFN, Heretic's
// FONTA) as brightness masks: 0 is transparent, otherwise the palette color's
// brightness relative to the font's brightest pixel, so the artwork's
// shading survives any text color. glyphHeight is the tallest letter's.
struct Glyph { int width=0,height=0,left=0,top=0;std::vector<unsigned char> shade; };
const int firstGlyph='!',lastGlyph='_',spaceWidth=4;
int glyphHeight=7;
std::vector<Glyph> glyphs;

void loadFont() {
    if(!glyphs.empty())return;
    glyphs.resize(lastGlyph-firstGlyph+1);
    const byte *palette=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    std::vector<int> brightness(256);
    for(int i=0;i<256;++i)brightness[i]=palette[3*i]*299+palette[3*i+1]*587+palette[3*i+2]*114;
    std::vector<std::vector<int>> raw(glyphs.size());
    int brightest=1,letterHeight=0;
    for(int c=firstGlyph;c<=lastGlyph;++c) {
        int lump=Game_FontLump(c);
        if(lump<0)continue;
        const byte *data=(const byte*)W_CacheLumpNum(lump,PU_CACHE);
        int size=W_LumpLength(lump);
        if(size<8)continue;
        Glyph &glyph=glyphs[(size_t)(c-firstGlyph)];
        int w=(short)(data[0]|data[1]<<8),h=(short)(data[2]|data[3]<<8);
        if(w<=0||h<=0||w>32||h>32||8+4*w>size)continue;
        std::vector<int> &pixels=raw[(size_t)(c-firstGlyph)];
        pixels.assign((size_t)(w*h),-1);
        // Patch columns: posts of (top, length, pad, pixels, pad) up to 0xff.
        for(int x=0;x<w;++x) {
            int at=data[8+4*x]|data[9+4*x]<<8|data[10+4*x]<<16|data[11+4*x]<<24;
            while(at>=0&&at<size&&data[at]!=0xff) {
                if(at+2>=size)break;
                int top=data[at],length=data[at+1];
                if(at+3+length>size)break;
                for(int y=0;y<length;++y)if(top+y<h) {
                    int index=data[at+3+y];
                    pixels[(size_t)((top+y)*w+x)]=index;
                    brightest=std::max(brightest,brightness[(size_t)index]);
                }
                at+=length+4;
            }
        }
        glyph.width=w;glyph.height=h;
        if(c>='A'&&c<='Z')letterHeight=std::max(letterHeight,h);
        glyph.left=(short)(data[4]|data[5]<<8);glyph.top=(short)(data[6]|data[7]<<8);
    }
    if(letterHeight)glyphHeight=letterHeight;
    for(size_t i=0;i<glyphs.size();++i) {
        Glyph &glyph=glyphs[i];
        glyph.shade.resize(raw[i].size());
        for(size_t p=0;p<raw[i].size();++p)
            glyph.shade[p]=raw[i][p]<0?0:(unsigned char)std::max(1,brightness[(size_t)raw[i][p]]*255/brightest);
    }
}

const Glyph *glyphFor(char c) {
    // Input can measure a value before the first menu frame is drawn.
    loadFont();
    int upper=std::toupper((unsigned char)c);
    if(upper<firstGlyph||upper>lastGlyph)return nullptr;
    const Glyph &glyph=glyphs[(size_t)(upper-firstGlyph)];
    return glyph.width?&glyph:nullptr;
}

int textWidth(const std::string &string) {
    int w=0;
    for(char c:string) {const Glyph *glyph=glyphFor(c);w+=glyph?glyph->width+Game_FontSpacing():spaceWidth;}
    return w;
}

std::string clipped(std::string value,int pixels) {
    if(textWidth(value)<=pixels)return value;
    while(!value.empty()&&textWidth(value+"...")>pixels)value.pop_back();
    return value+"...";
}

// Probe the same predicates used by controls, without changing the draft.
std::string dependencyHint(const Option &option) {
    if(option.arcadeLocked())return "Forced OFF for Arcade. Your normal setting is preserved.";
    std::string key=option.key?option.key:"";
    if(key.find("fluid_")==0&&!panel.draft.fluidWeapons)return "Enable FluidWeapons in Bundled mods first.";
    for(const auto &tab:panel.tabs)for(const auto &section:tab.sections)for(const auto &parent:section.options) {
        if(!parent.key||!*parent.key||!parent.flag||&parent==&option)continue;
        Settings probe=panel.draft;
        auto offset=(const char*)parent.flag-(const char*)&panel.draft;
        int *flag=(int*)((char*)&probe+offset);
        if(parent.kind==OptionKind::Check) {
            *flag=!*parent.flag;
            if(option.isEnabled(probe))return std::string(*flag?"Enable ":"Disable ")+parent.title+" in "+tab.title+".";
        } else if(parent.kind==OptionKind::Choice) {
            for(size_t i=0;i<parent.values.size();++i) {
                *flag=parent.values[i];
                if(option.isEnabled(probe))return std::string("Set ")+parent.title+" to "+parent.items[i]+" in "+tab.title+".";
            }
        }
    }
    return "Unavailable with the current settings or renderer. Check the requirements below.";
}

unsigned shaded(unsigned color,int shade) {
    unsigned r=(color>>16&255)*shade/255,g=(color>>8&255)*shade/255,b=(color&255)*shade/255;
    return (color&0xff000000)|r<<16|g<<8|b;
}

// Draws from pixel x, vertically centered in the row's cell; returns the end.
int drawTextAt(const std::string &string,int x,int row,unsigned color) {
    int baseline=row*cellHeight+(cellHeight-glyphHeight)/2;
    for(char c:string) {
        const Glyph *glyph=glyphFor(c);
        if(!glyph) {x+=spaceWidth;continue;}
        int left=x-glyph->left,top=baseline-glyph->top;
        for(int y=0;y<glyph->height;++y)
            for(int i=0;i<glyph->width;++i) {
                int shade=glyph->shade[(size_t)(y*glyph->width+i)],px=left+i,py=top+y;
                if(shade&&px>=0&&px<width&&py>=0&&py<height)image[py*width+px]=shaded(color,shade);
            }
        x+=glyph->width+Game_FontSpacing();
    }
    return x;
}

void drawText(const std::string &string,int column,int row,unsigned color) { drawTextAt(string,column*cellWidth,row,color); }

// Ends the text at the left edge of column.
void drawTextRight(const std::string &string,int column,int row,unsigned color) {
    drawTextAt(string,column*cellWidth-textWidth(string),row,color);
}

int rowY(int row) { return row*cellHeight; }

void drawSeparator(int row) { fill(leftColumn*cellWidth,rowY(row)+cellHeight/2,(rightColumn-leftColumn)*cellWidth,1,separator); }

// The wheel is a real HSV picker in the F4 image, with the same coordinate
// mapping as every other menu control. Edits are applied only on Choose.
struct PaintWheel {
    float hue=0,saturation=0,value=1;
    int drag=0,focus=0;
    std::array<float,3> original{};
} paintWheel;
constexpr int wheelX=290,wheelY=190,wheelRadius=91,brightnessX=414,brightnessY=99,brightnessHeight=183;
std::array<float,3> wheelRgb(float hue,float saturation,float value){
    hue-=std::floor(hue);float h=hue*6;int sector=(int)h;float f=h-sector;
    float p=value*(1-saturation),q=value*(1-saturation*f),t=value*(1-saturation*(1-f));
    switch(sector){case 0:return {value,t,p};case 1:return {q,value,p};case 2:return {p,value,t};case 3:return {p,q,value};case 4:return {t,p,value};default:return {value,p,q};}
}
unsigned paintPixel(const std::array<float,3> &rgb){
    auto byte=[](float c){return unsigned(std::lround(std::clamp(c,0.f,1.f)*255));};
    return 0xff000000u|byte(rgb[0])<<16|byte(rgb[1])<<8|byte(rgb[2]);
}
void openPaintWheel(){
    auto rgb=graffitiPaintColor();paintWheel={};paintWheel.original=rgb;
    float high=std::max({rgb[0],rgb[1],rgb[2]}),low=std::min({rgb[0],rgb[1],rgb[2]}),range=high-low;
    paintWheel.value=high;paintWheel.saturation=high>0?range/high:0;
    if(range>0){float h=high==rgb[0]?(rgb[1]-rgb[2])/range:high==rgb[1]?2+(rgb[2]-rgb[0])/range:4+(rgb[0]-rgb[1])/range;paintWheel.hue=h/6;paintWheel.hue-=std::floor(paintWheel.hue);}
    panel.colorWheel=true;
}
void finishPaintWheel(bool apply){
    if(apply){auto rgb=wheelRgb(paintWheel.hue,paintWheel.saturation,paintWheel.value);graffitiColor=12;graffitiRed=std::round(rgb[0]*255);graffitiGreen=std::round(rgb[1]*255);graffitiBlue=std::round(rgb[2]*255);}
    panel.colorWheel=false;paintWheel.drag=0;
}
void paintWheelMouse(int x,int y,int button){
    if(button<0){paintWheel.drag=0;return;}
    if(button==3){finishPaintWheel(false);return;}
    float dx=float(x-wheelX),dy=float(y-wheelY),distance=std::hypot(dx,dy);
    if(button==1){
        if(x>=456&&x<608&&y>=256&&y<280){finishPaintWheel(true);return;}
        if(x>=456&&x<608&&y>=292&&y<316){finishPaintWheel(false);return;}
        paintWheel.drag=distance<=wheelRadius+2?1:x>=brightnessX-6&&x<brightnessX+26&&y>=brightnessY-4&&y<brightnessY+brightnessHeight+4?2:0;
        if(paintWheel.drag)paintWheel.focus=paintWheel.drag-1;
    }
    if(paintWheel.drag==1){
        if(distance>.001f){paintWheel.hue=std::atan2(dy,dx)/6.283185307f;paintWheel.hue-=std::floor(paintWheel.hue);}
        paintWheel.saturation=std::clamp(distance/wheelRadius,0.f,1.f);
    }else if(paintWheel.drag==2)paintWheel.value=1-std::clamp(float(y-brightnessY)/(brightnessHeight-1),0.f,1.f);
}
void paintWheelKey(int key,int shift){
    float step=shift?.01f:.035f;
    switch(key){
    case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F4:case SDL_SCANCODE_F10:finishPaintWheel(false);return;
    case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:finishPaintWheel(true);return;
    case SDL_SCANCODE_TAB:paintWheel.focus=1-paintWheel.focus;return;
    case SDL_SCANCODE_LEFT:paintWheel.hue-=step*.4f;break;
    case SDL_SCANCODE_RIGHT:paintWheel.hue+=step*.4f;break;
    case SDL_SCANCODE_UP:if(paintWheel.focus)paintWheel.value+=step;else paintWheel.saturation+=step;break;
    case SDL_SCANCODE_DOWN:if(paintWheel.focus)paintWheel.value-=step;else paintWheel.saturation-=step;break;
    case SDL_SCANCODE_PAGEUP:paintWheel.value+=step;break;
    case SDL_SCANCODE_PAGEDOWN:paintWheel.value-=step;break;
    default:break;
    }
    paintWheel.hue-=std::floor(paintWheel.hue);paintWheel.saturation=std::clamp(paintWheel.saturation,0.f,1.f);paintWheel.value=std::clamp(paintWheel.value,0.f,1.f);
}
void drawPaintWheel(){
    fill(0,0,width,height,0xd0080808);fill(172,36,448,300,0xff121b1c);
    fill(172,36,448,2,heading);drawText("PAINT COLOR",24,3,heading);
    // Saturation rises from white at the center to pure hue at the rim.
    for(int y=-wheelRadius-2;y<=wheelRadius+2;++y)for(int x=-wheelRadius-2;x<=wheelRadius+2;++x){
        float radius=std::hypot(float(x),float(y));if(radius>wheelRadius+2)continue;
        unsigned pixel=paintWheel.focus==0?heading:separator;
        if(radius<=wheelRadius){float hue=std::atan2(float(y),float(x))/6.283185307f;pixel=paintPixel(wheelRgb(hue,radius/wheelRadius,paintWheel.value));}
        image[(wheelY+y)*width+wheelX+x]=pixel;
    }
    float angle=paintWheel.hue*6.283185307f;
    int sx=wheelX+int(std::lround(std::cos(angle)*paintWheel.saturation*wheelRadius)),sy=wheelY+int(std::lround(std::sin(angle)*paintWheel.saturation*wheelRadius));
    for(int y=-5;y<=5;++y)for(int x=-5;x<=5;++x){int d=x*x+y*y;if(d>=9&&d<=25)fill(sx+x,sy+y,1,1,d>=16?0xff050505:bright);}
    fill(brightnessX-2,brightnessY-2,22,brightnessHeight+4,paintWheel.focus==1?heading:separator);
    for(int y=0;y<brightnessHeight;++y)fill(brightnessX,brightnessY+y,18,1,paintPixel(wheelRgb(paintWheel.hue,paintWheel.saturation,1-float(y)/(brightnessHeight-1))));
    int valueY=brightnessY+int(std::lround((1-paintWheel.value)*(brightnessHeight-1)));
    fill(brightnessX-4,valueY-2,26,5,0xff060606);fill(brightnessX-3,valueY-1,24,3,bright);
    auto rgb=wheelRgb(paintWheel.hue,paintWheel.saturation,paintWheel.value);
    drawText("NEW",58,5,description);fill(464,100,136,48,paintPixel(rgb));
    drawText("CURRENT",58,10,description);fill(464,180,136,24,paintPixel(paintWheel.original));
    char hex[16];snprintf(hex,sizeof(hex),"#%06X",paintPixel(rgb)&0xffffff);drawText(hex,58,14,bright);
    fill(456,256,152,24,selectionBar);drawText("CHOOSE COLOR",58,16,bright);
    fill(456,292,152,24,track);drawText("CANCEL",58,18,text);
    drawText("CLICK / DRAG: COLOR AND BRIGHTNESS",24,20,description);
    drawText("ARROWS: COLOR  TAB: BRIGHTNESS",24,22,description);
    drawText("ENTER: CHOOSE  ESC: CANCEL",24,23,description);
}
void checkPaintWheel(){
    int oldColor=graffitiColor;float oldR=graffitiRed,oldG=graffitiGreen,oldB=graffitiBlue;
    openPaintWheel();
    I_Render3DSettingsClick(wheelX,wheelY,1);I_Render3DSettingsClick(wheelX,wheelY,-1);
    if(paintWheel.saturation!=0)I_Error((char*)"Color wheel: center must be white");
    I_Render3DSettingsClick(wheelX+wheelRadius,wheelY,1);
    I_Render3DSettingsClick(wheelX,wheelY-wheelRadius,0);
    if(std::abs(paintWheel.hue-.75f)>.001f)I_Error((char*)"Color wheel: dragging did not select violet");
    I_Render3DSettingsClick(wheelX,wheelY-wheelRadius,-1);
    I_Render3DSettingsClick(wheelX,wheelY,0);
    if(paintWheel.saturation<.99f)I_Error((char*)"Color wheel: release did not end dragging");
    I_Render3DSettingsClick(brightnessX+8,brightnessY+brightnessHeight-1,1);
    I_Render3DSettingsClick(brightnessX+8,brightnessY+brightnessHeight-1,-1);
    auto rgb=wheelRgb(paintWheel.hue,paintWheel.saturation,paintWheel.value);
    if(rgb[0]!=0||rgb[1]!=0||rgb[2]!=0)I_Error((char*)"Color wheel: brightness must reach black");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);
    if(panel.colorWheel||graffitiColor!=oldColor||graffitiRed!=oldR||graffitiGreen!=oldG||graffitiBlue!=oldB)I_Error((char*)"Color wheel: cancel changed the paint");
    openPaintWheel();I_Render3DSettingsClick(wheelX+wheelRadius,wheelY,1);I_Render3DSettingsClick(wheelX+wheelRadius,wheelY,-1);
    I_Render3DSettingsClick(brightnessX+8,brightnessY,1);I_Render3DSettingsClick(brightnessX+8,brightnessY,-1);
    I_Render3DSettingsClick(500,266,1);
    if(panel.colorWheel||!panel.open||graffitiColor!=12||graffitiRed!=255||graffitiGreen!=0||graffitiBlue!=0)I_Error((char*)"Color wheel: Choose did not apply red");
    openPaintWheel();I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);I_Render3DSettingsKey(SDL_SCANCODE_DOWN,0);I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    if(graffitiRed>=255||graffitiRed<=220||graffitiGreen||graffitiBlue)I_Error((char*)"Color wheel: keyboard brightness did not apply");
    graffitiColor=oldColor;graffitiRed=oldR;graffitiGreen=oldG;graffitiBlue=oldB;
    fprintf(stderr,"Color wheel check passed: drag, release, white/black, cancel, choose and keyboard brightness.\n");
}



// Splits text into lines at most lineWidth pixels wide; the last line ends
// in "..." when the text does not fit.
std::vector<std::string> wrap(const std::string &string,int lineWidth,size_t maxLines) {
    std::vector<std::string> lines;
    std::string line,word;
    auto flushWord=[&] {
        if(word.empty())return;
        if(line.empty())line=word;
        else if(textWidth(line+" "+word)<=lineWidth)line+=" "+word;
        else {lines.push_back(line);line=word;}
        word.clear();
    };
    for(char c:string) {if(c==' ')flushWord();else word+=c;}
    flushWord();
    if(!line.empty())lines.push_back(line);
    if(lines.size()>maxLines) {
        lines.resize(maxLines);
        std::string &last=lines.back();
        while(!last.empty()&&textWidth(last+"...")>lineWidth)last.pop_back();
        last+="...";
    }
    return lines;
}

std::string valueText(const Option &option) {
    if(option.arcadeLocked())return "OFF (ARCADE)";
    if(option.kind==OptionKind::Key)return panel.binding&&panel.lines[(size_t)panel.selected].option==&option?"PRESS KEY":*option.flag?SDL_GetScancodeName((SDL_Scancode)*option.flag):"UNBOUND";
    if(option.kind==OptionKind::Action)return option.action==startSelectedMap?"Start":"Select";
    if(option.kind==OptionKind::Check)return *option.flag?"On":"Off";
    if(option.kind==OptionKind::Choice) {
        for(size_t i=0;i<option.values.size();++i)if(option.values[i]==*option.flag)return option.items[i];
        return option.items.front();
    }
    size_t step=(size_t)std::lround((*option.number-option.low)/option.step);
    if(step<option.items.size())return option.items[step];
    char value[16];
    snprintf(value,sizeof(value),option.step>=1?"%.0f":"%.2f",*option.number);
    return value;
}

void searchInput(bool editing){
    panel.searchEditing=editing;
    if(auto *window=SDL_GetKeyboardFocus()){if(editing)SDL_StartTextInput(window);else SDL_StopTextInput(window);}
}
void filterOptions(){
    panel.lines.clear();panel.selected=-1;panel.scroll=0;
    auto lower=[](std::string value){for(char &c:value)c=(char)std::tolower((unsigned char)c);return value;};
    std::vector<std::string> words;std::string word;
    for(char c:lower(panel.query)+" "){if(std::isspace((unsigned char)c)){if(!word.empty())words.push_back(word);word.clear();}else word+=c;}
    for(auto &tab:panel.tabs)for(auto &section:tab.sections){
        bool headingAdded=false;std::string location=std::string(tab.title)+" / "+section.title;
        for(auto &option:section.options){
            std::string haystack=lower(location+" "+option.title+" "+(option.key?option.key:"")+" "+(option.tip?option.tip:""));
            for(const auto *item:option.items)haystack+=" "+lower(item);
            if(!std::all_of(words.begin(),words.end(),[&](const auto &w){return haystack.find(w)!=std::string::npos;}))continue;
            if(!headingAdded){panel.lines.push_back({&section,nullptr,location});headingAdded=true;}
            panel.lines.push_back({&section,&option,location});if(panel.selected<0)panel.selected=(int)panel.lines.size()-1;
        }
    }
}
void beginSearch(){panel.searching=true;searchInput(true);filterOptions();}
void selectTab(int tab) {
    panel.home=false;
    searchInput(false);panel.searching=false;panel.query.clear();
    int count=(int)panel.tabs.size();
    panel.tab=(tab%count+count)%count;
    if(panel.tab<panel.tabScroll)panel.tabScroll=panel.tab;
    if(panel.tab>=panel.tabScroll+sidebarLines)panel.tabScroll=panel.tab-sidebarLines+1;
    panel.tabScroll=std::clamp(panel.tabScroll,0,std::max(0,count-sidebarLines));
    panel.lines.clear();
    for(OptionSection &section:panel.tabs[(size_t)panel.tab].sections) {
        panel.lines.push_back({&section,nullptr});
        for(Option &option:section.options)panel.lines.push_back({&section,&option});
    }
    panel.selected=1;panel.scroll=0;
}

void keepSelectionVisible() {
    // The first option brings its section heading into view too.
    if(panel.selected==1)panel.scroll=0;
    if(panel.selected<panel.scroll)panel.scroll=panel.selected;
    if(panel.selected>=panel.scroll+visibleLines)panel.scroll=panel.selected-visibleLines+1;
}

void moveSelection(int direction) {
    int count=(int)panel.lines.size();
    if(!count||panel.selected<0)return;
    do panel.selected=((panel.selected+direction)%count+count)%count;
    while(!panel.lines[(size_t)panel.selected].option);
    keepSelectionVisible();
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
}

Option &selectedOption() { return *panel.lines[(size_t)panel.selected].option; }

void setSlider(Option &option,double value) { float next=option.snap(value);if(next!=*option.number&&option.key&&*option.key)markCustomPreset();*option.number=next; }

// The options point into panel.draft; this is the same member of panel.defaults.
template<class T> T *defaultOf(T *member) {
    return (T*)((char*)&panel.defaults+((char*)member-(char*)&panel.draft));
}

bool isDefault(const Option &option) {
    // Map selectors and actions do not point into Settings.
    if(!option.key||!*option.key||option.kind==OptionKind::Action)return true;
    if(option.kind==OptionKind::Slider)return option.snap(*option.number)==option.snap(*defaultOf(option.number));
    return *option.flag==*defaultOf(option.flag);
}

void resetOption() {
    if(panel.selected<0)return;
    Option &option=selectedOption();
    if(!option.isEnabled(panel.draft)||isDefault(option)) {S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
    if(option.kind==OptionKind::Slider)*option.number=*defaultOf(option.number);
    else *option.flag=*defaultOf(option.flag);
    if(option.key&&*option.key)markCustomPreset();
    if(option.flag==&panel.draft.hudStyle)previewHud();
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));
}

void changeOption(int direction) {
    if(panel.selected<0)return;
    Option &option=selectedOption();
    if(!option.isEnabled(panel.draft)) {S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
    if(option.kind==OptionKind::Action){if(direction>0&&option.action)option.action();return;}
    if(option.kind==OptionKind::Key){panel.binding=true;return;}
    if(option.kind==OptionKind::Check){
        if((option.flag==&panel.draft.outdoorWallFinish||option.flag==&panel.draft.secretDissolve||option.flag==&panel.draft.destruction2)&&!*option.flag){
            panel.secretWarning=option.flag==&panel.draft.secretDissolve;panel.d2Warning=option.flag==&panel.draft.destruction2;
            panel.wallWarning=true;panel.wallWarningYes=false;
            S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;
        }
        *option.flag=!*option.flag;
        if(panel.draft.breakableWalls)panel.draft.impactDents=0;
        if(*option.flag){
            if(option.flag==&panel.draft.advancedTactics)panel.aiWarning=1;
            else if(option.flag==&panel.draft.aggressiveAI)panel.aiWarning=2;
        }
    }
    else if(option.kind==OptionKind::Choice) {
        int count=(int)option.values.size(),index=0;
        for(int i=0;i<count;++i)if(option.values[(size_t)i]==*option.flag)index=i;
        *option.flag=option.values[(size_t)(((index+direction)%count+count)%count)];
    } else setSlider(option,*option.number+direction*option.step);
    if(option.kind!=OptionKind::Slider&&option.key&&*option.key)markCustomPreset();
    if(option.flag==&panel.draft.hudStyle)previewHud();
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));
}

void confirmWallFinish(bool enable) {
    if(enable){markCustomPreset();if(panel.d2Warning){panel.draft.destruction2=1;panel.draft.switchDoorShield=1;}else if(panel.secretWarning)panel.draft.secretDissolve=1;else panel.draft.outdoorWallFinish=1;}
    if(panel.draft.breakableWalls)panel.draft.impactDents=0;
    panel.wallWarning=false;panel.wallWarningYes=false;
    S_StartSound(NULL,Game_MenuSound(enable?GAME_MENU_CHANGE:GAME_MENU_CLOSE));
}

void previewHud(){
    if(settings.hudStyle==panel.draft.hudStyle)return;
    beginRetroHudChange(settings.hudStyle,panel.draft.hudStyle);
    settings.hudStyle=panel.draft.hudStyle;
}
void discardPanel(){
    searchInput(false);panel.colorWheel=false;
    if(settings.hudStyle!=panel.opened.hudStyle){beginRetroHudChange(settings.hudStyle,panel.opened.hudStyle);settings.hudStyle=panel.opened.hudStyle;}
    paused=panel.wasPaused;panel.open=false;settingsChanged();
}

void closePanel() {
    searchInput(false);
    panel.colorWheel=false;paintWheel.drag=0;
    settings=panel.draft;
    paused=panel.wasPaused;
    panel.open=false;
    settingsChanged();
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_CLOSE));
}

#include "menu_head.inc"
// F4 opens on everyday settings; the existing complete catalogue is Advanced.
void presetFields(Settings &to,const Settings &from){
#define COPY_PRESET(k) to.k=from.k
    COPY_PRESET(volumetricSun);COPY_PRESET(volumetricDoor);COPY_PRESET(volumetricLamps);
    COPY_PRESET(authored);COPY_PRESET(softParticles);COPY_PRESET(litParticles);COPY_PRESET(dynamicAO);
    COPY_PRESET(retroPixels);COPY_PRESET(palette);COPY_PRESET(retro);COPY_PRESET(filter);COPY_PRESET(spriteFilter);
    COPY_PRESET(psxStyle);COPY_PRESET(ps2Style);COPY_PRESET(msaa);COPY_PRESET(emissive);COPY_PRESET(detail);COPY_PRESET(fog);
    COPY_PRESET(quakeVrLiquidFog);COPY_PRESET(quakeVrRoomFog);COPY_PRESET(enhancedLiquids);COPY_PRESET(reflections);COPY_PRESET(sun);COPY_PRESET(bounce);COPY_PRESET(voxelModels);COPY_PRESET(voxelBody);COPY_PRESET(smoothVoxels);COPY_PRESET(hudStyle);
    COPY_PRESET(quakeRocketImpact);COPY_PRESET(impactDents);COPY_PRESET(breakableWalls);COPY_PRESET(destruction2);
    COPY_PRESET(playerSurfaceDamage);COPY_PRESET(monsterSurfaceDamage);COPY_PRESET(windowGlass);COPY_PRESET(hsvDither);COPY_PRESET(barrelToxicWaste);
#undef COPY_PRESET
}
Settings standardAppearance(){
    Settings s;fitGame(s);
#include "../assets/presets/standard.inc"
    return s;
}
Settings presetAppearance(int next){
    auto s=standardAppearance();
    if(next==1){
        s.volumetricSun=s.volumetricDoor=s.volumetricLamps=0;
        s.softParticles=s.litParticles=s.dynamicAO=0;
        s.retroPixels=200;s.palette=1;s.retro=s.filter=s.spriteFilter=s.ps2Style=0;s.msaa=0;
        s.emissive=s.detail=s.fog=s.quakeVrLiquidFog=s.enhancedLiquids=s.reflections=s.sun=s.bounce=s.voxelModels=0;s.hudStyle=5;
        s.quakeRocketImpact=s.breakableWalls=s.destruction2=s.impactDents=s.barrelToxicWaste=0;
        s.boostChaingun=0;
    }else if(next==2){
        s.retroPixels=0;s.breakableWalls=s.destruction2=s.quakeRocketImpact=1;s.impactDents=0;
        s.playerSurfaceDamage=s.monsterSurfaceDamage=1;s.voxelModels=1;
        s.switchDoorShield=1;
    }
    return s;
}
bool matchesPreset(const Settings &a,int mode){
    auto b=presetAppearance(mode);
    if(mode==0&&a.bloodStyle!=b.bloodStyle)return false;
    if(mode==1&&a.boostChaingun!=b.boostChaingun)return false;
    if(mode==2&&!a.switchDoorShield)return false;
#define SAME(k) if(a.k!=b.k)return false
    if(mode==0||mode==2){SAME(look);SAME(controllerAimAssist);}
    SAME(volumetricSun);SAME(volumetricDoor);SAME(volumetricLamps);
    SAME(authored);SAME(softParticles);SAME(litParticles);SAME(dynamicAO);
    SAME(retroPixels);SAME(palette);SAME(retro);SAME(filter);SAME(spriteFilter);SAME(psxStyle);SAME(ps2Style);SAME(msaa);
    SAME(emissive);SAME(detail);SAME(fog);SAME(quakeVrLiquidFog);SAME(quakeVrRoomFog);SAME(enhancedLiquids);SAME(reflections);SAME(sun);SAME(bounce);SAME(voxelModels);SAME(voxelBody);SAME(smoothVoxels);SAME(hudStyle);
    SAME(quakeRocketImpact);SAME(impactDents);SAME(breakableWalls);SAME(destruction2);SAME(playerSurfaceDamage);SAME(monsterSurfaceDamage);
    SAME(windowGlass);
    SAME(hsvDither);SAME(barrelToxicWaste);
#undef SAME
    return true;
}
void choosePreset(int next){
    if(next==2&&(arcade_active||netgame||demoplayback||demorecording)){S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
    auto appearance=presetAppearance(next);presetFields(panel.draft,appearance);
    if(next==0||next==2){
        panel.draft.look=appearance.look;
        panel.draft.controllerAimAssist=appearance.controllerAimAssist;
    }
    if(next==0)panel.draft.bloodStyle=appearance.bloodStyle;
    if(next==1)panel.draft.boostChaingun=appearance.boostChaingun;
    if(next==2)panel.draft.switchDoorShield=appearance.switchDoorShield;
    panel.preset=panel.draft.appearancePreset=next;
    previewHud();
}

void homeChange(int direction){
    auto &s=panel.draft;auto before=s;
    switch(panel.homeRow){
    case 0:choosePreset(panel.preset<0?(direction>0?0:2):(panel.preset+direction+3)%3);break;
    case 1:s.retroPixels=s.retroPixels==0?(direction>0?200:400):s.retroPixels==200?(direction>0?400:0):(direction>0?0:200);break;
    case 2:s.hudStyle=3+(s.hudStyle-3+direction+3)%3;previewHud();break;
    case 3:s.fullscreen=!s.fullscreen;break;
    case 4:s.fov=std::clamp(s.fov+direction*5,60.f,120.f);break;
    case 5:selectTab(panel.tab);break;
    case 6:closePanel();break;
    case 7:discardPanel();break;
    }
    if(panel.homeRow>=1&&panel.homeRow<=4&&(before.retroPixels!=s.retroPixels||before.hudStyle!=s.hudStyle||before.fullscreen!=s.fullscreen||before.fov!=s.fov))markCustomPreset();
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));
}
void homeKey(int key){
    if(key==SDL_SCANCODE_UP||key==SDL_SCANCODE_DOWN){panel.homeRow=(panel.homeRow+(key==SDL_SCANCODE_UP?7:1))%8;S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));}
    else if(key==SDL_SCANCODE_LEFT)homeChange(-1);
    else if(key==SDL_SCANCODE_RIGHT||key==SDL_SCANCODE_RETURN||key==SDL_SCANCODE_KP_ENTER||key==SDL_SCANCODE_SPACE)homeChange(1);
    else if(key==SDL_SCANCODE_ESCAPE||key==SDL_SCANCODE_F4)closePanel();
    else if(key==SDL_SCANCODE_F10)discardPanel();
}
void doomHomeText(const std::string &value,int x,int y,int scale,unsigned color){
    for(char c:value){auto g=glyphFor(c);if(!g){x+=spaceWidth*scale;continue;}
        for(int yy=0;yy<g->height;++yy)for(int xx=0;xx<g->width;++xx){int shade=g->shade[yy*g->width+xx];
            if(shade)fill(x+(xx-g->left)*scale,y+(yy-g->top)*scale,scale,scale,shaded(color,shade));}
        x+=(g->width+Game_FontSpacing())*scale;
    }
}
void drawOptionsPrompt(){
    // Original IWAD Doom lettering, with a dark bevel/extrusion and a gentle
    // upward tilt. Cached artwork stays separate from menu selection state.
    static std::vector<unsigned> badge;
    int artWidth=std::min(width-20,std::max(textWidth("F4 FOR OPTIONS"),textWidth("F5 FOR CHEATS (INGAME)"))*2+20),artHeight=118;
    if(badge.empty()){
        badge.assign(width*height,0);auto *target=image;image=badge.data();
        const char *labels[]={"F4 FOR OPTIONS","F5 FOR CHEATS (INGAME)","F6 LATEST CHANGES","F7 CREDITS / LICENCES"};
        for(int row=0;row<4;++row){const char *text=labels[row];int y=10+row*24;
            for(int d=3;d>=1;--d)doomHomeText(text,8+d,y+d,2,0xff380707);
            for(auto offset:std::array<std::array<int,2>,4>{{{{-1,0}},{{1,0}},{{0,-1}},{{0,1}}}})
                doomHomeText(text,8+offset[0],y+offset[1],2,0xff100303);
            doomHomeText(text,8,y,2,0xffff5438);
        }image=target;
    }
    constexpr float angle=-.15f;float c=std::cos(angle),s=std::sin(angle);
    float centerX=40+artWidth*.5f,centerY=28+artHeight*.5f;
    for(int y=0;y<178;++y)for(int x=0;x<std::min(width,artWidth+80);++x){
        float dx=x-centerX,dy=y-centerY;
        int sx=int(std::floor(c*dx+s*dy+artWidth*.5f)),sy=int(std::floor(-s*dx+c*dy+artHeight*.5f));
        if(sx<0||sx>=artWidth||sy<0||sy>=artHeight)continue;
        unsigned color=badge[sy*width+sx];if(color>>24)image[y*width+x]=color;
    }
}
// Explicit keys keep inherited options and external integrations neutral.
constexpr unsigned tuinColor=0xff67e8ef;
bool tuinOption(const Option &option){
    static const char *const keys[]={
        "adaptive_ai","advanced_tactics","aggressive_ai","arena_radius","barrel_corpse_gibs",
        "barrel_toxic_waste","blood_spray","boost_chaingun","boss_ammo",
        "boss_health_bars","boss_second_phases","breach_doors","breakable_walls",
        "bullet_time","bullet_time_speed","chain_collapses","collapse_size",
        "combat_notices","controller_alt_gesture","controller_auto_aim","controller_fire",
        "controller_flashlight","controller_gesture","controller_map","controller_pda",
        "controller_run","controller_sensitivity","controller_use","controller_wheel",
        "corner_peek","debris_liquids","deeper_digging","destruction2",
        "door_blowout","door_sparks","dynamic_ao","electrical_damage",
        "environment_budget","environment_effects","flashlight_sway","gun_impacts",
        "hanging_fragments","helmet_face","hidden_machinery","hud_helmet","hud_style",
        "impact_dents","key_arena","key_door_shield","key_pickup_hands",
        "lag_indicator","lag_threshold","liquid_projectile_impacts","lit_particles",
        "material_rubble","monster_light_blocks","monster_recovery","monster_scanner",
        "monster_surface_damage","near_miss_sounds","outdoor_wall_finish","outdoor_wind",
        "outdoor_wind_density","pda","peek_left","peek_right",
        "persistent_pursuit","player_surface_damage","pressure_waves","progressive_glass",
        "psx_style","retro_pixels","rewind","run_replay_smooth",
        "secret_dissolve","settling_dust","sliding_doors","soft_particles",
        "startup_guide","switch_door_shield","teleporter_previews","through_walls",
        "timed_berserk","volumetric_door","volumetric_lamps","volumetric_sun",
        "wall_damage","blood_style","rocket_chunks","voxel_eyes",
        "quakevr_fog","quakevr_room_fog","enhanced_liquids","ps2_style",
        "fluid_indoor_smoke","fluid_hot_smoke","fluid_smoke_duration",
    };
    if(option.key)for(auto key:keys)if(!strcmp(option.key,key))return true;
    return false;
}
void drawHome(unsigned *pixels){
    image=pixels;loadFont();fill(0,0,width,height,0xb0080808);
    doomHomeText("OPTIONS",80,30,3,0xffff4444);
    const char *names[]={"PRESET","RETRO RENDERING","HUD STYLE","FULLSCREEN","FIELD OF VIEW","ADVANCED OPTIONS","APPLY AND RETURN","DISCARD CHANGES"};
    const char *presets[]={"STANDARD","CLASSIC","EXPLOSIVE 2.0"};
    auto &s=panel.draft;
    std::string values[]={panel.preset<0?"CUSTOM":presets[panel.preset],s.retroPixels==0?"OFF":s.retroPixels==200?"CLASSIC":"FINE",s.hudStyle==3?"MINIMAL":s.hudStyle==4?"WIDESCREEN":"CLASSIC",s.fullscreen?"ON":"OFF","< "+std::to_string(int(s.fov))+" >",">","",""};
    for(int row=0;row<8;++row){int y=84+row*28;
        doomHomeText(names[row],80,y,2,row<=2?(row==panel.homeRow?0xffaffaff:tuinColor):(row==panel.homeRow?0xffffeeee:0xffe05544));
        if(row==panel.homeRow)doomHomeText(">",52,y,2,0xffffc060);
        doomHomeText(values[row],std::max(285,420-textWidth(values[row])*2),y,2,0xffdddddd);
    }
    drawHeadTip();
    const char *tips[]={"STANDARD RESTORES THE USUAL TUIN ENGINE LOOK.","DOOM-SIZED PIXELS. HUD AND MENUS STAY SHARP.","PRESS H DURING PLAY TO CYCLE THE THREE HUDS.","USE YOUR WHOLE DISPLAY.","LEFT / RIGHT ARROWS OR MOUSE BUTTONS CHANGE FOV.","ALL DETAILED SETTINGS ARE IN HERE.","SAVE YOUR CHANGES AND RETURN TO THE GAME.","RETURN WITHOUT APPLYING CHANGES."};
    drawTextAt(tips[panel.homeRow],48,21,description);
    drawTextAt("ARROWS: SELECT / CHANGE   ENTER: CHOOSE   ESC: APPLY",48,23,description);
}

#include "patch_notes.inc"
#include "credits.inc"
int sliderLeft() { return (rightColumn-valueColumns-sliderColumns)*cellWidth; }
int sliderWidth() { return (sliderColumns-1)*cellWidth; }

// A small triangle in the column right of the list, pointing where more options are.
void drawArrow(int row,bool up) {
    int x=(rightColumn+1)*cellWidth+cellWidth/2,y=rowY(row)+(cellHeight-4)/2;
    for(int i=0;i<4;++i)fill(x-(up?i:3-i),y+i,2*(up?i:3-i)+1,1,dim);
}

void drawSlider(const Option &option,int row,bool enabled) {
    int x=sliderLeft(),w=sliderWidth(),y=rowY(row)+cellHeight/2;
    int position=(int)std::lround((*option.number-option.low)/(option.high-option.low)*(w-1));
    fill(x,y-1,w,2,track);
    fill(x,y-1,position,2,enabled?trackFill:dim);
    fill(x+position-2,y-5,5,10,enabled?bright:dim);
}

// A small diamond in the margin left of an option changed from its default.
void drawChangedMark(int row,bool enabled) {
    int x=(leftColumn+1)*cellWidth+cellWidth/2,y=rowY(row)+cellHeight/2-2;
    for(int i=0;i<5;++i) {int half=2-std::abs(i-2);fill(x-half,y+i,2*half+1,1,enabled?heading:dim);}
}
#include "startup_guide.h"
#include "game_console.inc"
}

void I_Render3DStartupGuide(void){guideStartup();}
float I_Render3DShortcutPromptWidth(void){return std::min(width-20,std::max(textWidth("F4 FOR OPTIONS"),textWidth("F5 FOR CHEATS (INGAME)"))*2+20)+40.f;}
void I_Render3DGuideShutdown(void){guideShutdown();}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_CaptureMenuHeadTime(double seconds){headTestTime=seconds;}
#endif
int I_Render3DGuidePortrait(const unsigned **pixels,int *artWidth,int *artHeight,int rect[4]){
    if(patchNotesOpen||creditsOpen)return 0;
    if(!guide.open){
        bool home=panel.open&&panel.home,main=!panel.open&&!lan_menu&&menuactive;
        if(!home&&!main)return 0;
        bool roaming=main&&Menu_CheatsOpen();
        prepareMenuHead(main,roaming);*pixels=headFrame.data();*artWidth=*artHeight=256;
        rect[0]=home?506:496;rect[1]=home?8:170;rect[2]=rect[3]=128;
        if(roaming){
            double t=menuHeadSeconds();
            // Fractions of the available drawable travel area, in ten-
            // thousandths, retain subpixel motion at widescreen resolutions.
            rect[0]=int((.5+.46*std::sin(t*.24))*10000);
            rect[1]=int((.5+.46*std::sin(t*.19+1.4))*10000);
            return 3;
        }
        return 2; // Animated high-resolution overlay; upload every frame.
    }
    if(guide.warning==4||guide.warning==5){
        static const auto rescue=guideDecode(emergencyPortraitRuns,emergencyPortraitWidth*emergencyPortraitHeight);
        *pixels=rescue.data();*artWidth=emergencyPortraitWidth;*artHeight=emergencyPortraitHeight;
        rect[0]=200;rect[1]=108;rect[2]=rect[3]=96;return 1;
    }
    if(guide.options)return 0;
    static const auto art=guideDecode(guidePortraitRuns,guidePortraitWidth*guidePortraitHeight);
    *pixels=art.data();*artWidth=guidePortraitWidth;*artHeight=guidePortraitHeight;
    rect[0]=24;rect[1]=216;rect[2]=rect[3]=128;
    return 1;
}

void I_Render3DSettingsMenu(void) {
    if(panel.open)return;
    fprintf(stderr,"F4 settings: building tabs.\n");fflush(stderr);
    panel.aiWarning=0;
    panel.wallWarning=false;panel.wallWarningYes=false;
    panel.binding=false;panel.colorWheel=false;
    panel.draft=settings;panel.opened=settings;panel.homeRow=0;panel.preset=std::clamp(panel.draft.appearancePreset,-1,2);
    if(panel.preset>=0&&!matchesPreset(panel.draft,panel.preset))markCustomPreset();
    if(auto *window=SDL_GetKeyboardFocus())panel.draft.fullscreen=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0;
    panel.defaults=Settings{};fitGame(panel.defaults);
    panel.tabs=optionTabs(panel.draft);
    fprintf(stderr,"F4 settings: built %zu tabs.\n",panel.tabs.size());fflush(stderr);
    addMapTab();
    addMultiplayerTab();
    addVideoTab();
    addRunReplayTab();
    addGraffitiTab();
    if(M_CheckParm((char*)"-rendervideomenu"))for(size_t i=0;i<panel.tabs.size();++i)if(std::string(panel.tabs[i].title)=="Video")panel.tab=(int)i;
    if(M_CheckParm((char*)"-renderrunmenu"))for(size_t i=0;i<panel.tabs.size();++i)if(std::string(panel.tabs[i].title)=="Run Replays")panel.tab=(int)i;
    if(M_CheckParm((char*)"-rendergraffitimenu"))panel.tab=(int)panel.tabs.size()-1;
    if(M_CheckParm((char*)"-rendertinymenu"))panel.tab=1;
    selectTab(panel.tab);
    panel.home=!(M_CheckParm((char*)"-rendervideomenu")||M_CheckParm((char*)"-renderrunmenu")||M_CheckParm((char*)"-rendergraffitimenu")||M_CheckParm((char*)"-rendertinymenu")||M_CheckParm((char*)"-rendercolorwheel"));
    panel.wasPaused=paused;if(!netgame)paused=true;
    panel.open=true;
    if(M_CheckParm((char*)"-verifycolorwheel"))checkPaintWheel();
    if(M_CheckParm((char*)"-rendercolorwheel"))openPaintWheel();
    fprintf(stderr,"F4 settings: panel state ready.\n");fflush(stderr);
    S_StartSound(NULL,Game_MenuSound(GAME_MENU_OPEN));
}

int I_Render3DSettingsOpen(void) { return creditsOpen||patchNotesOpen||console.open||guide.open||panel.open||lan_menu; }
int I_Render3DCreditsOpen(void){return creditsOpen;}
void I_Render3DConsoleToggle(void){consoleToggle();}
void I_Render3DSettingsText(const char *text){
    if(console.open){consoleText(text);return;}
    if(!panel.open||!panel.searchEditing||panel.binding||panel.wallWarning||panel.colorWheel||panel.aiWarning)return;
    if(panel.query.empty()&&std::string(text)=="/")return;
    for(const unsigned char *p=(const unsigned char*)text;*p;++p)if(*p>=32&&*p<127&&panel.query.size()<64)panel.query+=(char)*p;
    filterOptions();
}

void I_Render3DSettingsKey(int scancode,int shift) {
    if(creditsOpen){creditsKey(scancode);return;}
    if(scancode==SDL_SCANCODE_F7&&!patchNotesOpen&&!console.open&&!guide.open&&!panel.open&&!lan_menu&&(menuactive||gamestate==GS_DEMOSCREEN)){
        creditsWasPaused=paused;creditsDocument=creditsScroll=0;creditsRows.clear();creditsOpen=true;if(gamestate==GS_LEVEL&&!netgame)paused=true;return;
    }
    if(patchNotesOpen){patchNotesKey(scancode);return;}
    if(scancode==SDL_SCANCODE_F6&&!console.open&&!guide.open&&!panel.open&&!lan_menu&&(menuactive||gamestate==GS_DEMOSCREEN)){
        patchNotesWasPaused=paused;patchNotesScroll=0;patchNotesOpen=true;if(gamestate==GS_LEVEL&&!netgame)paused=true;return;
    }
    if(console.open){consoleKey(scancode);return;}
    if(scancode==SDL_SCANCODE_F1){
        if(guide.open)guideClose();else if(panel.open){panel.binding=false;panel.colorWheel=false;showGuideFromSettings();}else guideOpen();
        return;
    }
    if(guide.open){guideKey(scancode,shift);return;}
    if(lan_menu){
        int key=0;
        switch(scancode){
        case SDL_SCANCODE_UP:key=KEY_UPARROW;break;case SDL_SCANCODE_DOWN:key=KEY_DOWNARROW;break;
        case SDL_SCANCODE_LEFT:key=KEY_LEFTARROW;break;case SDL_SCANCODE_RIGHT:key=KEY_RIGHTARROW;break;
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:key=KEY_ENTER;break;
        case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F4:key=KEY_ESCAPE;break;
        case SDL_SCANCODE_BACKSPACE:key=KEY_BACKSPACE;break;case SDL_SCANCODE_PERIOD:case SDL_SCANCODE_KP_PERIOD:key='.';break;
        case SDL_SCANCODE_R:key='r';break;case SDL_SCANCODE_0:case SDL_SCANCODE_KP_0:key='0';break;
        default:if(scancode>=SDL_SCANCODE_1&&scancode<=SDL_SCANCODE_9)key='1'+scancode-SDL_SCANCODE_1;
            if(scancode>=SDL_SCANCODE_KP_1&&scancode<=SDL_SCANCODE_KP_9)key='1'+scancode-SDL_SCANCODE_KP_1;break;
        }
        if(key)M_LanKey(key);return;
    }
    if(!panel.open)return;
    if(panel.home){homeKey(scancode);return;}
    if(panel.colorWheel){paintWheelKey(scancode,shift);return;}
    if(panel.wallWarning){
        switch(scancode){
        case SDL_SCANCODE_Y:confirmWallFinish(true);break;
        case SDL_SCANCODE_N:case SDL_SCANCODE_ESCAPE:case SDL_SCANCODE_F4:case SDL_SCANCODE_F10:
            confirmWallFinish(false);break;
        case SDL_SCANCODE_LEFT:case SDL_SCANCODE_RIGHT:case SDL_SCANCODE_TAB:
        case SDL_SCANCODE_UP:case SDL_SCANCODE_DOWN:
            panel.wallWarningYes=!panel.wallWarningYes;break;
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_SPACE:
            confirmWallFinish(panel.wallWarningYes);break;
        default:break;
        }
        return;
    }
    if(panel.binding){
        if(scancode==SDL_SCANCODE_ESCAPE){panel.binding=false;return;}
        int code=(scancode==SDL_SCANCODE_DELETE||scancode==SDL_SCANCODE_BACKSPACE)?0:scancode;
        if(code&&!validPeekBinding(code)){S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
        int *chosen=selectedOption().flag;
        int *other=chosen==&panel.draft.peekLeft?&panel.draft.peekRight:&panel.draft.peekLeft;
        if(code&&*other==code)*other=0;
        if(*chosen!=code)markCustomPreset();*chosen=code;panel.binding=false;S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));return;
    }
    if(panel.aiWarning){panel.aiWarning=0;return;}
    if(panel.searchEditing){
        switch(scancode){
        case SDL_SCANCODE_BACKSPACE:if(!panel.query.empty()){panel.query.pop_back();filterOptions();}break;
        case SDL_SCANCODE_DELETE:panel.query.clear();filterOptions();break;
        case SDL_SCANCODE_A:if(SDL_GetModState()&SDL_KMOD_CTRL){panel.query.clear();filterOptions();}break;
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_DOWN:searchInput(false);break;
        case SDL_SCANCODE_ESCAPE:selectTab(panel.tab);break;
        case SDL_SCANCODE_F4:closePanel();break;
        case SDL_SCANCODE_F10:discardPanel();break;
        default:break;
        }
        return;
    }
    if(scancode==SDL_SCANCODE_SLASH||(scancode==SDL_SCANCODE_F&&(SDL_GetModState()&SDL_KMOD_CTRL))){beginSearch();return;}
    if(panel.searching&&scancode==SDL_SCANCODE_ESCAPE){selectTab(panel.tab);return;}
    switch(scancode) {
    case SDL_SCANCODE_UP: moveSelection(-1); break;
    case SDL_SCANCODE_DOWN: moveSelection(1); break;
    case SDL_SCANCODE_LEFT: changeOption(-1); break;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE:
        changeOption(1); break;
    case SDL_SCANCODE_TAB: selectTab(panel.tab+(shift?-1:1)); S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE)); break;
    case SDL_SCANCODE_PAGEUP: selectTab(panel.tab-1); S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE)); break;
    case SDL_SCANCODE_PAGEDOWN: selectTab(panel.tab+1); S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE)); break;
    case SDL_SCANCODE_BACKSPACE: case SDL_SCANCODE_DELETE: resetOption(); break;
    case SDL_SCANCODE_R: resetOption(); break;
    case SDL_SCANCODE_HOME: if(!panel.lines.empty())panel.selected=1;panel.scroll=0;break;
    case SDL_SCANCODE_END: panel.selected=(int)panel.lines.size()-1;keepSelectionVisible();break;
    case SDL_SCANCODE_F10: discardPanel();S_StartSound(NULL,Game_MenuSound(GAME_MENU_CLOSE));break;
    case SDL_SCANCODE_ESCAPE: panel.home=true;panel.homeRow=5;break;
    case SDL_SCANCODE_F4: closePanel(); break;
    default:
        if(scancode>=SDL_SCANCODE_1&&scancode<SDL_SCANCODE_1+std::min(9,(int)panel.tabs.size())) {
            selectTab(scancode-SDL_SCANCODE_1);S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
        }
        break;
    }
}

void I_Render3DSettingsClick(int x,int y,int button) {
    if(creditsOpen){creditsClick(x,y,button);return;}
    if(patchNotesOpen){if(button==4)for(int i=0;i<3;++i)patchNotesKey(SDL_SCANCODE_UP);else if(button==5)for(int i=0;i<3;++i)patchNotesKey(SDL_SCANCODE_DOWN);else if(button==3||(button==1&&y>=370))closePatchNotes();return;}
    if(console.open){if(button==4)consoleKey(SDL_SCANCODE_PAGEUP);else if(button==5)consoleKey(SDL_SCANCODE_PAGEDOWN);return;}
    if(guide.open){guideMouse(x,y,button);return;}
    if(panel.open&&panel.colorWheel){if(button==4||button==5)I_Render3DSettingsKey(button==4?SDL_SCANCODE_UP:SDL_SCANCODE_DOWN,0);else paintWheelMouse(x,y,button);return;}
    if(button<0)return;
    if(panel.open&&panel.home){
        int row=(y-80)/28;bool hit=x>=42&&x<440&&y>=80&&row>=0&&row<8;
        if(button==4||button==5){
            if(hit&&row<5&&x>=285){panel.homeRow=row;homeChange(button==4?1:-1);}
            else homeKey(button==4?SDL_SCANCODE_UP:SDL_SCANCODE_DOWN);return;
        }
        if(hit){panel.homeRow=row;
            if(button==3&&row<5)homeChange(-1);
            else if(button==1){
                float left=420-textWidth("< "+std::to_string(int(panel.draft.fov))+" >")*2;
                homeChange(row==4&&x>=left&&x<(left+420)*.5f?-1:1);
            }else if(button==3)closePanel();
        }else if(button==3)closePanel();return;
    }
    // Wheel events already use panel coordinates, just like clicks.
    if(button==4||button==5){
        if(panel.open&&!panel.binding&&!panel.wallWarning&&!panel.aiWarning){
            int direction=button==4?-1:1;
            if(x<(leftColumn-1)*cellWidth)selectTab(panel.tab+direction);
            else moveSelection(direction);
            S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
        }else if(lan_menu)M_LanKey(button==4?KEY_UPARROW:KEY_DOWNARROW);
        return;
    }
    if(lan_menu){
        if(y/cellHeight==helpRow&&button==1){M_LanKey(KEY_ESCAPE);return;}
        int row=(y/cellHeight-2)/2;
        if(x>=leftColumn*cellWidth&&x<rightColumn*cellWidth&&y>=2*cellHeight&&row>=0&&row<(lan_character?2:lan_browse?8:9)){
            int index=lan_browse?(lan_choice/8)*8+row:row;
            if(!lan_browse||index<lan_game_count){lan_choice=index;if(button)M_LanKey(button==1?KEY_ENTER:KEY_LEFTARROW);}
        }
        return;
    }
    if(panel.binding)return;
    if(!panel.open||x<0||y<0||x>=width||y>=height)return;
    if(panel.wallWarning){
        if(button==3){confirmWallFinish(false);return;}
        if(y>=rowY(15)&&y<rowY(16)){
            if(x>=6*cellWidth&&x<24*cellWidth){panel.wallWarningYes=false;if(button==1)confirmWallFinish(false);}
            else if(x>=30*cellWidth&&x<54*cellWidth){panel.wallWarningYes=true;if(button==1)confirmWallFinish(true);}
        }
        return;
    }
    if(panel.aiWarning){if(button)panel.aiWarning=0;return;}
    int row=y/cellHeight;
    if(row==1&&x>=leftColumn*cellWidth&&button==1){beginSearch();return;}
    if(row==helpRow&&button==1) {
        if(x>=width-128){closePanel();return;}
        if(x>=width-232){I_Render3DSettingsKey(SDL_SCANCODE_F10,0);return;}
    }
    if(x<(leftColumn-1)*cellWidth) {
        if(button==1){
            if(row==1&&panel.tabScroll>0)selectTab(panel.tabScroll-1);
            else if(row==listRow+sidebarLines&&panel.tabScroll+sidebarLines<(int)panel.tabs.size())selectTab(panel.tabScroll+sidebarLines);
            else if(row>=listRow&&row<listRow+sidebarLines&&panel.tabScroll+row-listRow<(int)panel.tabs.size())selectTab(panel.tabScroll+row-listRow);
            else return;
            S_StartSound(NULL,Game_MenuSound(GAME_MENU_MOVE));
        }
        return;
    }
    int index=panel.scroll+row-listRow;
    if(row<listRow||row>=listRow+visibleLines||index>=(int)panel.lines.size()||!panel.lines[(size_t)index].option)return;
    panel.selected=index;
    if(button==0)return; // Hovering highlights the option.
    searchInput(false);
    Option &option=selectedOption();
    if(option.kind==OptionKind::Slider&&button==1&&x>=sliderLeft()-cellWidth) {
        if(!option.isEnabled(panel.draft)) {S_StartSound(NULL,Game_MenuSound(GAME_MENU_DENY));return;}
        double fraction=(double)(x-sliderLeft())/(sliderWidth()-1);
        setSlider(option,option.low+std::clamp(fraction,0.0,1.0)*(option.high-option.low));
        S_StartSound(NULL,Game_MenuSound(GAME_MENU_CHANGE));
    } else changeOption(button==1?1:-1);
}

void I_Render3DSettingsDraw(unsigned *pixels) {
    if(creditsOpen){drawCredits(pixels);return;}
    if(patchNotesOpen){drawPatchNotes(pixels);return;}
    if(console.open){consoleDraw(pixels);return;}
    if(guide.open){guideDraw(pixels);return;}
    if(panel.open&&panel.home){drawHome(pixels);return;}
    if(!panel.open&&!lan_menu&&(menuactive||gamestate==GS_DEMOSCREEN)){
        image=pixels;loadFont();fill(0,0,width,height,0);
        if(Menu_BrandOpen()||(!menuactive&&gamestate==GS_DEMOSCREEN))drawOptionsPrompt();return;
    }
    if(lan_menu){
        image=pixels;loadFont();fill(0,0,width,height,backdrop);
        fill(8,24,(leftColumn-2)*cellWidth,280,0xe0101010);
        drawText("SETTINGS",2,0,heading);fill(8,rowY(2),(leftColumn-2)*cellWidth,cellHeight,tabBar);
        drawText("MULTIPLAYER",2,2,bright);drawText("LAN",2,4,description);
        drawText(lan_character?"CHARACTER":lan_browse?"BROWSE LAN GAMES":"MULTIPLAYER",leftColumn,0,heading);drawSeparator(1);
        char label[100];int count=lan_character?2:lan_browse?8:9;
        for(int i=0;i<count;i++){
            M_LanRow(i,label,sizeof(label));if(!*label)continue;
            int row=2+i*2;bool selected=i==(lan_browse?lan_choice%8:lan_choice);
            if(selected)fill((leftColumn+1)*cellWidth,rowY(row),(rightColumn-leftColumn)*cellWidth,cellHeight,selectionBar);
            bool enabled=lan_character||lan_browse||(!(lan_lobby||lan_session)||i==6||i==8||(i==7&&lan_host&&!lan_session));
            drawText(clipped(label,(rightColumn-leftColumn-2)*cellWidth),leftColumn+2,row,!enabled?dim:selected?bright:text);
        }
        if(lan_browse&&!lan_game_count){drawText("Searching for hosts...",leftColumn+2,3,description);drawText("No games found yet. Try Join by IP.",leftColumn+2,5,description);}
        drawSeparator(19);drawText(clipped(lan_status,608),2,20,heading);
        if(lan_browse&&lan_game_count&&lan_choice<lan_game_count){
            const auto &g=lan_games[lan_choice];
            if(gamemode==commercial)snprintf(label,sizeof(label),"%s / MAP%02d / %d OF 4 PLAYERS",g.address,g.map,g.players);
            else snprintf(label,sizeof(label),"%s / E%dM%d / %d OF 4 PLAYERS",g.address,g.episode,g.map,g.players);
            drawText(label,2,21,description);
            drawText(g.compatible?"Enter: join this game (also while playing)":"Different build or game files - cannot join",2,22,g.compatible?description:heading);
        }else{
            const char *a=getenv("TUIN_LAN_ADDRESSES");
            drawText(clipped(lan_host&&(lan_lobby||lan_session)&&a?std::string("HOST: ")+a:"Players can join before or during a match.",608),2,21,description);
            drawText("Host sets friendly fire before starting the match.",2,22,description);
        }
        drawText(lan_browse?"Arrows: select  Enter: join  R: refresh":"Arrows: select / change  Enter: choose",2,helpRow,description);
        drawTextRight("Esc: back",78,helpRow,bright);return;
    }
    if(!panel.open)return;
    image=pixels;
    loadFont();
    fill(0,0,width,height,backdrop);

    fill(8,24,(leftColumn-2)*cellWidth,280,0xe0101010);
    drawText("ADVANCED",2,0,heading);
    if(panel.tabScroll>0)drawText("^ PREVIOUS",2,1,heading);
    else drawText("CATEGORIES",2,1,dim);
    for(int row=0;row<sidebarLines&&panel.tabScroll+row<(int)panel.tabs.size();++row) {
        int index=panel.tabScroll+row;
        bool current=index==panel.tab;
        if(current)fill(8,rowY(listRow+row),(leftColumn-2)*cellWidth,cellHeight,tabBar);
        drawText(clipped(panel.tabs[index].title,(leftColumn-4)*cellWidth),2,listRow+row,current?bright:description);
    }
    if(panel.tabScroll+sidebarLines<(int)panel.tabs.size())drawText("MORE V",2,listRow+sidebarLines,heading);
    else drawText(std::to_string(panel.tab+1)+" / "+std::to_string(panel.tabs.size()),2,listRow+sidebarLines,dim);
    drawText(panel.searching?"SEARCH RESULTS":panel.tabs[panel.tab].title,leftColumn,0,heading);
    int item=0,total=0;
    for(size_t i=0;i<panel.lines.size();++i)if(panel.lines[i].option){++total;if((int)i<=panel.selected)++item;}
    drawTextRight(std::to_string(item)+" / "+std::to_string(total),rightColumn,0,description);
    fill(leftColumn*cellWidth,rowY(1),(rightColumn-leftColumn)*cellWidth,cellHeight,panel.searchEditing?selectionBar:0xff202b30);
    drawText(clipped(panel.searching?std::string("Search: ")+panel.query+(panel.searchEditing?"_":""):"Search all options...  /",(rightColumn-leftColumn)*cellWidth),leftColumn,1,panel.searchEditing?bright:description);
    for(int i=0;i<visibleLines&&panel.scroll+i<(int)panel.lines.size();++i) {
        const Line &line=panel.lines[(size_t)(panel.scroll+i)];
        int row=listRow+i;
        if(!line.option) {drawText(clipped(panel.searching?line.location:line.section->title,(rightColumn-leftColumn)*cellWidth),leftColumn,row,heading);continue;}
        const Option &option=*line.option;
        bool selected=panel.scroll+i==panel.selected,enabled=option.isEnabled(panel.draft);
        if(selected)fill((leftColumn+1)*cellWidth,rowY(row),(rightColumn-leftColumn)*cellWidth,cellHeight,selectionBar);
        unsigned color=!enabled?dim:selected?bright:text;
        int valueLeft=option.kind==OptionKind::Slider?sliderLeft()-12:rightColumn*cellWidth-textWidth(valueText(option))-16;
        drawText(clipped(option.title,valueLeft-(leftColumn+2)*cellWidth),leftColumn+2,row,tuinOption(option)?(!enabled?0xff528288:selected?0xffaffaff:tuinColor):color);
        if(!isDefault(option))drawChangedMark(row,enabled);
        unsigned valueColor=enabled&&option.kind==OptionKind::Check&&*option.flag?onColor:color;
        drawTextRight(valueText(option),rightColumn,row,valueColor);
        if(option.kind==OptionKind::Slider)drawSlider(option,row,enabled);
    }
    if(panel.scroll>0)drawArrow(listRow,true);
    if(panel.scroll+visibleLines<(int)panel.lines.size())drawArrow(listRow+visibleLines-1,false);
    drawSeparator(descriptionRow-1);

    if(panel.selected<0){
        drawText("No matching options. Try another word.",leftColumn+2,listRow+1,description);
        drawText(panel.searchEditing?"Type to search  Esc: clear":"/: edit  Esc: clear search",2,helpRow,description);
        fill(width-232,rowY(helpRow),100,cellHeight,0xff303030);
        drawTextAt("F10 Discard",width-228,helpRow,text);
        fill(width-128,rowY(helpRow),120,cellHeight,selectionBar);
        drawTextAt("F4 Apply / close",width-124,helpRow,bright);
        return;
    }
    const Option &option=selectedOption();
    int tipRow=descriptionRow;
    std::string status=option.isEnabled(panel.draft)?std::string(option.title):dependencyHint(option);
    if(tuinOption(option))status="TUIN / "+status;
    drawText(clipped(status,608),2,tipRow++,option.isEnabled(panel.draft)?(tuinOption(option)?tuinColor:heading):0xffffbc72);
    std::string detail=option.tip?option.tip:"";
    if(option.action==chooseVideo){
        detail=videoPlayer::status();auto progress=videoPlayer::progress();
        if(progress.loaded){char time[80];snprintf(time,sizeof(time),"  %d:%02d / %d:%02d%s",(int)progress.seconds/60,(int)progress.seconds%60,(int)progress.duration/60,(int)progress.duration%60,progress.paused?" (paused)":"");detail+=time;}
    }
    if(option.action==pictureWallChoose)detail=pictureWallStatus();
    if(option.action==recordRun||option.action==stopRun||option.action==replayRun||option.action==chooseRun)detail=std::string(RunReplay_Status())+" "+detail;
    if(option.cost)detail+=" "+std::string(option.cost);
    auto lines=wrap(detail,608,3);
    for(size_t i=0;i<lines.size();++i)drawText(lines[i],2,tipRow+(int)i,description);
    drawText(panel.searchEditing?"Type to search  Enter: results":panel.searching?"/: edit  Esc: clear  R: reset":"/: search  Tab: category  R: reset",2,helpRow,description);
    fill(width-232,rowY(helpRow),100,cellHeight,0xff303030);
    drawTextAt("F10 Discard",width-228,helpRow,text);
    fill(width-128,rowY(helpRow),120,cellHeight,selectionBar);
    drawTextAt("F4 Apply / close",width-124,helpRow,bright);
    if(panel.colorWheel){drawPaintWheel();return;}
    if(panel.aiWarning){
        fill(24,128,width-48,144,0xff180c08);
        drawText(panel.aiWarning==2?"AGGRESSIVE AI ENABLED":"ADVANCED TACTICS ENABLED",6,9,heading);
        drawText("Warning: this can make the game hard,",6,11,bright);
        drawText("and VERY HARD with pistol starts.",6,12,heading);
        drawText("Press any key or click to continue.",6,15,description);
    }
    if(panel.wallWarning){
        fill(24,128,width-48,160,0xff180c08);
        drawText(panel.d2Warning?"EXPERIMENTAL: DESTRUCTION 2.0":panel.secretWarning?"EXPERIMENTAL: SECRET WALL DISSOLVE":"HIGHLY EXPERIMENTAL: OUTDOOR WALLS",6,9,heading);
        drawText(panel.d2Warning?"Material damage, door fatigue and physical chunks.":panel.secretWarning?"Automatic secret-door detection can be wrong.":"This visual trick can cause incorrect walls,",6,11,bright);
        drawText(panel.d2Warning?"May affect performance and level progression.":panel.secretWarning?"Try it on classic maps; switch off to restore.":"clipping and other rendering glitches.",6,12,bright);
        drawText("Are you sure you want to enable it?",6,13,heading);
        fill((panel.wallWarningYes?30:6)*cellWidth,rowY(15),24*cellWidth,cellHeight,selectionBar);
        drawText("NO - KEEP OFF",6,15,bright);
        drawText("YES - ENABLE",30,15,bright);
        drawText("Y: enable   N / Esc: cancel",6,17,description);
    }
    // The renderer repeats the border texels beyond the image, so they stay plain backdrop.
    fill(0,0,width,1,backdrop);fill(0,height-1,width,1,backdrop);
    fill(0,0,1,height,backdrop);fill(width-1,0,1,height,backdrop);
}

void I_Render3DLoadingDraw(unsigned *pixels,const char *title,const char *stage,float fraction) {
    image=pixels;
    loadFont();
    const unsigned black=0xff000000;
    fill(0,0,width,height,black);
    const int titleRow=11,barY=rowY(titleRow+1)+4,barWidth=320,barX=(width-barWidth)/2,barHeight=6;
    drawTextAt(title,(width-textWidth(title))/2,titleRow,heading);
    fill(barX-2,barY-2,barWidth+4,barHeight+4,track);
    fill(barX-1,barY-1,barWidth+2,barHeight+2,black);
    fill(barX,barY,(int)std::lround(barWidth*std::clamp(fraction,0.0f,1.0f)),barHeight,trackFill);
    drawTextAt(stage,(width-textWidth(stage))/2,titleRow+2,description);
    int disk=W_CheckNumForName((char*)"STDISK"),pal=W_CheckNumForName((char*)"PLAYPAL");
    if(disk>=0&&pal>=0&&W_LumpLength(pal)>=768){
        const byte *data=(const byte*)W_CacheLumpNum(disk,PU_CACHE);
        drawLoadDisk(pixels,width,height,2,data,W_LumpLength(disk),(const byte*)W_CacheLumpNum(pal,PU_CACHE));
    }
}

void I_Render3DSettings(void) { I_Render3DSettingsMenu(); }

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestGuideModalInput(int color){
    if(!panel.open)return 0;
    if(color){openPaintWheel();return panel.colorWheel;}
    panel.draft.cornerPeek=1;
    for(size_t t=0;t<panel.tabs.size();++t)if(std::string(panel.tabs[t].title)=="Controls"){
        selectTab((int)t);for(size_t n=0;n<panel.lines.size();++n)
            if(panel.lines[n].option&&panel.lines[n].option->kind==OptionKind::Key){panel.selected=(int)n;changeOption(1);return panel.binding;}
    }
    return 0;
}
#endif

// Exercises the actual guide controls and the persisted option table.
extern "C" int I_TestStartupGuide(void){
    if(!guide.open||(gamestate==GS_LEVEL&&!paused))return 0;
    Settings saved=settings;guide.options=false;guideRefresh();
    auto fail=[](const char *why){fprintf(stderr,"Guide check: %s\n",why);return 0;};
#ifdef _WIN32
    if(!guideLucida)return fail("Lucida Console did not load");
#endif
    if(guide.cursor&&SDL_GetCursor()!=guide.cursor)return fail("cursor");
    auto art=guideDecode(guidePortraitRuns,guidePortraitWidth*guidePortraitHeight);
    if(art.size()!=size_t(guidePortraitWidth*guidePortraitHeight))return fail("portrait");
    const unsigned *portrait=nullptr;int portraitW=0,portraitH=0,portraitRect[4];
    if(!I_Render3DGuidePortrait(&portrait,&portraitW,&portraitH,portraitRect)||portraitW!=256||portraitH!=256||memcmp(portrait,art.data(),art.size()*sizeof(unsigned))||portraitRect[2]!=128||portraitRect[3]!=128)return fail("original full-resolution portrait");
    for(int page=0;page<guidePageCount;++page){
        int y=90;for(auto paragraph:guidePages[page].paragraphs){auto lines=guideWrap(paragraph,420);for(auto &line:lines){if(guideTextWidth(line)>420)return fail("text width");y+=12;}y+=4;}
        if(y>224){fprintf(stderr,"Guide overflow %d ends at %d\n",page,y);return fail("chapter text overlaps controls");}
        guide.page=page;guideRefresh();
        std::string keys=guideRelated[page];size_t expected=keys.empty()?0:1+std::count(keys.begin(),keys.end(),'|');
        if(guide.controls.size()!=expected)return fail("missing related option");
    }
    guide.page=30;guideRefresh();settings.teleporterPreviews=1;
    if(guide.controls.size()!=1||std::string(guide.controls[0]->key)!="teleporter_previews")return fail("teleporter chapter switch");
    I_Render3DSettingsClick(580,238,1);if(settings.teleporterPreviews)return fail("teleporter guide off switch");
    I_Render3DSettingsClick(580,238,1);if(!settings.teleporterPreviews)return fail("teleporter guide on switch");
    guide.page=31;guideRefresh();settings.secretDissolve=0;
    if(guide.controls.size()!=1||std::string(guide.controls[0]->key)!="secret_dissolve")return fail("secret dissolve chapter switch");
    I_Render3DSettingsClick(580,238,1);if(guide.warning!=3||settings.secretDissolve)return fail("secret dissolve confirmation");
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(guide.warning||settings.secretDissolve)return fail("secret dissolve default cancel");
    I_Render3DSettingsClick(580,238,1);I_Render3DSettingsClick(420,252,1);if(!settings.secretDissolve)return fail("secret dissolve enable confirmation");
    I_Render3DSettingsClick(580,238,1);if(settings.secretDissolve)return fail("secret dissolve disable");
    if(Settings{}.destruction2)return fail("Destruction 2.0 must default off");
    guide.page=32;settings.breakableWalls=1;settings.destruction2=0;guideRefresh();
    if(guide.controls.size()!=4||std::string(guide.controls[1]->key)!="destruction2")return fail("Destruction 2.0 chapter controls");
    I_Render3DSettingsClick(580,266,1);if(guide.warning!=6||settings.destruction2)return fail("Destruction 2.0 confirmation");
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(guide.warning||settings.destruction2)return fail("Destruction 2.0 default cancel");
    settings.switchDoorShield=0;
    I_Render3DSettingsClick(580,266,1);I_Render3DSettingsClick(420,252,1);if(!settings.destruction2||!settings.switchDoorShield)return fail("Destruction 2.0 enable with switch shields");
    I_Render3DSettingsClick(580,266,1);if(settings.destruction2)return fail("Destruction 2.0 disable");
    settings.flashlightHintSeen=1;settings.rewind=settings.bulletTime=settings.romeroCommentary=settings.startupGuide=1;
    guide.page=0;guideRefresh();settingsChanged();
    I_Render3DSettingsClick(580,238,1);if(settings.rewind||p_rewind)return fail("rewind live switch");
    I_Render3DSettingsClick(580,266,1);if(settings.bulletTime||p_bullettime)return fail("bullet time live switch");
    I_Render3DSettingsClick(580,294,1);if(settings.romeroCommentary)return fail("commentary switch");
    I_Render3DSettingsClick(80,361,1);if(settings.startupGuide)return fail("startup footer");
    guide.page=3;guideRefresh();guide.focus=1;float disabledSpeed=settings.bulletTimeSpeed;
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);if(settings.bulletTimeSpeed!=disabledSpeed)return fail("disabled slider changed");settings.bulletTime=1;
    int oldSpeed=(int)settings.bulletTimeSpeed;guide.focus=1;I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);
    if(settings.bulletTimeSpeed<=oldSpeed||p_bullettime_speed!=settings.bulletTimeSpeed)return fail("slider live change");
    guide.page=9;guideRefresh();guide.focus=1;int oldBlood=settings.bloodStyle;
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);if(settings.bloodStyle==oldBlood)return fail("choice change");
    guide.page=24;guideRefresh();settings.outdoorWallFinish=0;
    I_Render3DSettingsClick(580,322,1);if(!guide.warning||settings.outdoorWallFinish)return fail("missing experimental confirmation");
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(guide.warning||settings.outdoorWallFinish)return fail("confirmation must default to cancel");
    I_Render3DSettingsClick(580,322,1);I_Render3DSettingsClick(390,251,1);
    if(guide.warning||!settings.outdoorWallFinish)return fail("mouse confirmation");
    I_Render3DSettingsClick(580,322,1);if(settings.outdoorWallFinish)return fail("disable experiment");
    // Every registered setting is reachable once in the complete catalogue.
    I_Render3DSettingsClick(500,28,1);if(!guide.options)return fail("all options tab");
    if(I_Render3DGuidePortrait(&portrait,&portraitW,&portraitH,portraitRect))return fail("portrait leaked into option list");
    int actual=0,expected=0;for(auto &tab:guide.tabs)for(auto &section:tab.sections)expected+=(int)section.options.size();
    for(int tab=0;tab<(int)guide.tabs.size();++tab){guide.category=tab;auto pages=guideOptionPages();
        for(int page=0;page<(int)pages.size();++page){guide.optionPage=page;guideRefresh();actual+=(int)guide.controls.size();
            if(guide.controls.empty()||guide.controls.size()>5)return fail("catalogue pagination");
            for(auto *o:guide.controls)if(!o->tip||!*o->tip)return fail("missing description");
        }}
    if(actual!=expected)return fail("catalogue omitted or duplicated settings");
    settings.cornerPeek=1;Option *peek=guideFind("peek_left");if(!peek)return fail("missing key binding");
    int oldPeek=settings.peekLeft;guideChange(*peek,1);if(!guide.binding)return fail("binding entry");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(guide.binding||settings.peekLeft!=oldPeek)return fail("binding cancel");
    guideChange(*peek,1);I_Render3DSettingsKey(SDL_SCANCODE_V,0);if(guide.binding||settings.peekLeft!=SDL_SCANCODE_V)return fail("binding apply");
    // Description scrolling and mouse navigation use the same rendered coordinates.
    guide.category=0;guide.optionPage=0;guideRefresh();guide.focus=0;
    I_Render3DSettingsKey(SDL_SCANCODE_H,0);if(!guide.details)return fail("description keyboard");
    I_Render3DSettingsClick(400,200,5);if(guide.detailScroll!=1)return fail("description scroll");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(guide.details)return fail("description close");
    I_Render3DSettingsClick(30,80+18,1);if(guide.category!=1)return fail("category mouse selection");
    I_Render3DSettingsClick(500,28,1);if(guide.options)return fail("return to guide");
    guide.page=0;guideRefresh();I_Render3DSettingsClick(320,385,1);if(guide.page!=1)return fail("next");
    I_Render3DSettingsClick(300,120,5);if(guide.page!=2)return fail("wheel page");
    I_Render3DSettingsClick(220,385,1);if(guide.page!=1)return fail("previous");
    I_Render3DSettingsKey(SDL_SCANCODE_END,0);if(guide.page!=guidePageCount-1)return fail("last page");
    I_Render3DSettingsKey(SDL_SCANCODE_HOME,0);if(guide.page!=0)return fail("first page");
    guide.focus=0;I_Render3DSettingsKey(SDL_SCANCODE_TAB,0);if(guide.focus!=1)return fail("tab focus");
    Settings parsed;int arg=M_CheckParm((char*)"-graphics");const char *path=arg&&arg+1<myargc?myargv[arg+1]:"graphics.cfg";FILE *f=fopen(path,"r");if(!f)return fail("config file");
    char key[64];double value;while(fscanf(f,"%63s %lf",key,&value)==2)readOption(parsed,key,value);fclose(f);finishReading(parsed);
    if(!parsed.flashlightHintSeen||parsed.rewind||parsed.romeroCommentary||parsed.startupGuide||parsed.bulletTimeSpeed!=settings.bulletTimeSpeed||parsed.bloodStyle!=settings.bloodStyle||parsed.outdoorWallFinish)return fail("persisted values");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(guide.open||paused)return fail("close pause restoration");
    settings=parsed;guide.startupChecked=false;guideStartup();if(guide.open)return fail("startup preference ignored");
    I_Render3DSettingsKey(SDL_SCANCODE_F1,0);if(!guide.open||!paused)return fail("F1 opens with startup off");
    I_Render3DSettingsKey(SDL_SCANCODE_F1,0);if(guide.open||paused)return fail("F1 closes and restores pause");
    settings=saved;settingsChanged();I_Render3DSettingsMenu();bool found=false;
    for(auto &tab:panel.tabs)for(auto &section:tab.sections)for(auto &o:section.options)if(o.action==showGuideFromSettings)found=true;
    if(!found)return fail("F4 reopening entry");I_Render3DSettingsKey(SDL_SCANCODE_F1,0);if(!guide.open||panel.open||!paused)return fail("F4 reopening");
    guide.page=16;guideRefresh();guideActivate(106);if(guide.open||!panel.open||std::string(panel.tabs[panel.tab].title)!="Video")return fail("video tools route");
    showGuideFromSettings();I_Render3DSettingsClick(550,385,1);if(guide.open||paused)return fail("continue");
    if(guide.cursor&&SDL_GetCursor()==guide.cursor)return fail("cursor restoration");
    // Emergency reset is reachable from either guide mode and never fires
    // until explicitly confirmed. Defaults use the same game adaptation as F4.
    guideOpen();guide.options=true;guideRefresh();guide.details=true;
    settings.secretDissolve=settings.slidingDoors=settings.outdoorWallFinish=1;settings.startupGuide=0;settings.peekLeft=SDL_SCANCODE_V;settings.bulletTimeSpeed=25;
    settings.fullscreen=1;settings.hudScale=65;settings.hudStyle=4;settings.hudFace=2;settings.hudLayout=1;settings.helmetFace=3;settings.destruction2=1;
    settings.breakableWalls=settings.throughWalls=settings.breachDoors=settings.deeperDig=1;
    settings.doorBlowout=settings.keyDoorShield=settings.switchDoorShield=settings.doorSparks=1;
    settings.playerSurfaceDamage=settings.monsterSurfaceDamage=settings.chainCollapses=settings.hangingFragments=1;
    int oldSecrets=players[displayplayer].secretcount,oldHealth=players[displayplayer].health;
    auto oldState=gamestate;auto *actor=players[displayplayer].mo;fixed_t oldX=actor?actor->x:0,oldY=actor?actor->y:0;
    I_Render3DSettingsClick(350,28,1);
    if(guide.warning!=4||!settings.secretDissolve||!settings.outdoorWallFinish)return fail("emergency reset fired before confirmation");
    auto rescue=guideDecode(emergencyPortraitRuns,emergencyPortraitWidth*emergencyPortraitHeight);
    if(!I_Render3DGuidePortrait(&portrait,&portraitW,&portraitH,portraitRect)||portraitW!=157||portraitH!=157||portraitRect[2]!=96||memcmp(portrait,rescue.data(),rescue.size()*sizeof(unsigned)))return fail("existing small emergency portrait");
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    if(guide.warning||!settings.secretDissolve||settings.startupGuide)return fail("emergency cancel must keep settings");
    guide.focus=107;I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(guide.warning!=4)return fail("emergency keyboard entry");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);
    guide.binding=true;guide.pending=guideFind("peek_left");I_Render3DSettingsClick(350,28,1);
    if(guide.warning!=4||guide.binding)return fail("emergency reset from binding prompt");
    I_Render3DSettingsClick(420,252,1);
    if(guide.warning!=5||guide.options||!guide.open||!paused)return fail("emergency success stays in guide");
    Settings expectedDefaults;fitGame(expectedDefaults);
    expectedDefaults.secretDissolve=expectedDefaults.impactDents=1;
    expectedDefaults.slidingDoors=0;
    expectedDefaults.breakableWalls=expectedDefaults.throughWalls=expectedDefaults.breachDoors=expectedDefaults.deeperDig=0;
    expectedDefaults.doorBlowout=expectedDefaults.keyDoorShield=expectedDefaults.switchDoorShield=0;
    expectedDefaults.doorSparks=1;
    expectedDefaults.playerSurfaceDamage=expectedDefaults.monsterSurfaceDamage=expectedDefaults.chainCollapses=expectedDefaults.hangingFragments=0;
    expectedDefaults.fullscreen=1;expectedDefaults.hudScale=65;expectedDefaults.hudStyle=4;expectedDefaults.hudFace=2;expectedDefaults.hudLayout=1;expectedDefaults.helmetFace=3;
    if(settings.fullscreen!=1||settings.hudScale!=65||settings.hudStyle!=4||settings.hudFace!=2||settings.hudLayout!=1||settings.helmetFace!=3)return fail("emergency reset changed fullscreen or HUD preferences");
#ifdef DOOM_TEST_DRIVER
    if(p_breakablewalls||p_throughwalls||p_breachdoors||p_sidewaysdoors||p_destruction2)return fail("emergency reset left native destruction or doors active");
#endif
    auto expectedTabs=optionTabs(expectedDefaults),resetTabs=optionTabs(settings);
    if(expectedTabs.size()!=resetTabs.size())return fail("reset option catalogue");
    for(size_t t=0;t<resetTabs.size();++t)for(size_t section=0;section<resetTabs[t].sections.size();++section){
        const auto &a=resetTabs[t].sections[section].options,&b=expectedTabs[t].sections[section].options;
        if(a.size()!=b.size())return fail("reset option count");
        for(size_t i=0;i<a.size();++i){if(a[i].kind==OptionKind::Action)continue;
            if(a[i].kind==OptionKind::Slider){if(*a[i].number!=*b[i].number)return fail("reset slider default");}
            else if(*a[i].flag!=*b[i].flag)return fail("reset switch or key default");
        }
    }
    if(gamestate!=oldState||players[displayplayer].secretcount!=oldSecrets||players[displayplayer].health!=oldHealth||(actor&&(actor->x!=oldX||actor->y!=oldY)))return fail("reset altered gameplay progress");
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(guide.warning||!guide.open)return fail("emergency success dismissal");
    if(!I_Render3DGuidePortrait(&portrait,&portraitW,&portraitH,portraitRect)||portraitW!=256)return fail("normal portrait restoration");
    Settings resetParsed;f=fopen(path,"r");if(!f)return fail("reset config file");while(fscanf(f,"%63s %lf",key,&value)==2)readOption(resetParsed,key,value);fclose(f);finishReading(resetParsed);
    if(!resetParsed.secretDissolve||!resetParsed.impactDents||resetParsed.slidingDoors||resetParsed.outdoorWallFinish||resetParsed.peekLeft!=expectedDefaults.peekLeft||resetParsed.bulletTimeSpeed!=expectedDefaults.bulletTimeSpeed||!resetParsed.startupGuide)return fail("reset defaults were not saved");
    if(resetParsed.fullscreen!=1||resetParsed.hudStyle!=4||resetParsed.helmetFace!=3)return fail("preserved fullscreen or HUD preferences were not saved");
    if(resetParsed.destruction2||resetParsed.breakableWalls||resetParsed.throughWalls||resetParsed.breachDoors||resetParsed.doorBlowout||resetParsed.keyDoorShield||resetParsed.switchDoorShield||!resetParsed.doorSparks||resetParsed.playerSurfaceDamage||resetParsed.monsterSurfaceDamage||resetParsed.chainCollapses||resetParsed.hangingFragments||resetParsed.deeperDig)return fail("recovery must disable destruction and retain cosmetic door sparks");
    guideClose();settings=saved;settingsChanged();
    fprintf(stderr,"Guide catalogue: %d options, %d illustrated chapters; Lucida %s.\n",actual,guidePageCount,guideLucida?"yes":"fallback");
    return 1;
}

// Runs within the native smoke harness, with a level loaded and the panel closed.
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestGuideKeyInput(int,int,int);
extern "C" void I_TestGuideTextInput(const char*);
extern "C" int I_TestConsoleControls(){
    player_t &p=players[consoleplayer];auto saved=p;int health=p.mo->health;
    bool oldPaused=paused;boolean oldTarget=debugnotarget,oldFly=debugfly;
    auto key=[](int scan){I_TestGuideKeyInput(scan,1,0);I_TestGuideKeyInput(scan,0,0);};
    auto command=[&](const char *text){I_TestGuideTextInput(text);key(SDL_SCANCODE_RETURN);};
    key(SDL_SCANCODE_GRAVE);if(!console.open||!paused)return 0;
    key(SDL_SCANCODE_TAB);
    for(auto &c:consoleCommands){bool found=false;for(auto &line:console.lines)if(line.find(c.name)!=std::string::npos)found=true;if(!found)return 0;}
    key(SDL_SCANCODE_P);if(I_PdaOpen())return 0;
    p.cheats&=~CF_GODMODE;command("god");if(!(p.cheats&CF_GODMODE))return 0;
    key(SDL_SCANCODE_UP);if(console.input!="god")return 0;
    key(SDL_SCANCODE_RETURN);if(p.cheats&CF_GODMODE)return 0;
    command("noclip");if((p.cheats&CF_NOCLIP)==(saved.cheats&CF_NOCLIP))return 0;
    command("notarget");if(debugnotarget==oldTarget)return 0;
    command("giveall");for(int a=0;a<NUMAMMO;++a)if(p.ammo[a]!=p.maxammo[a])return 0;
    auto beforeShotty=p;
    p.cheats&=~CF_TUINSHOTTY;
    command("tuinshotty");
    if(!(p.cheats&CF_TUINSHOTTY))return 0;
    auto advanceShot=[&](weapontype_t weapon,statenum_t shot,statenum_t expected){
        p.readyweapon=weapon;
        p.pendingweapon=wp_nochange;
        p.cmd.buttons=0;
        p.psprites[ps_weapon].state=&states[shot];
        p.psprites[ps_weapon].tics=1;
        P_MovePsprites(&p);
        return p.psprites[ps_weapon].state==&states[expected];
    };
    if(!advanceShot(wp_shotgun,S_SGUN2,S_SGUN9))return 0;
    p.cmd.buttons=BT_ATTACK;
    p.psprites[ps_weapon].state=&states[S_SGUN2];
    p.psprites[ps_weapon].tics=1;
    p.ammo[am_shell]=3;
    int firstShot=-1,secondShot=-1;
    for(int tic=0;tic<30;++tic){
        int shells=p.ammo[am_shell];
        P_MovePsprites(&p);
        if(p.ammo[am_shell]<shells){
            if(firstShot<0)firstShot=tic;
            else secondShot=tic;
        }
    }
    if(p.ammo[am_shell]!=1||firstShot<0||secondShot-firstShot!=15)return 0;
    if(!advanceShot(wp_supershotgun,S_DSGUN2,S_DSGUN3))return 0;
    command("tuinshotty");
    if(!advanceShot(wp_shotgun,S_SGUN2,S_SGUN3))return 0;
    p=beforeShotty;
    p.weaponowned[wp_supershotgun]=false;command("johnromeroboomstick");
    if(P_SuperShotgunAvailable()!=bool(p.weaponowned[wp_supershotgun]))return 0;
    command("kamehameha");if(!P_KamehamehaEnabled(&p))return 0;
    command("kamehameha");if(P_KamehamehaEnabled(&p))return 0;
    int romero=p.cheats&CF_ROMERO;command("johnromerogod");if((p.cheats&CF_ROMERO)==romero)return 0;
    int flags=p.cheats;netgame=true;command("god");netgame=false;if(p.cheats!=flags)return 0;
    int previousNetmode=g_localrespawn;g_localrespawn=0;
    command("netmode");if(!g_localrespawn||netgame||deathmatch)return 0;
    command("netmode off");if(g_localrespawn)return 0;
    int liveHealth=p.health;p.health=0;command("netmode on");p.health=liveHealth;
    if(!g_localrespawn)return 0;
    netgame=true;command("netmode off");netgame=false;if(!g_localrespawn)return 0;
    command("netmode banana");if(!g_localrespawn||console.lines.back().find("Usage:")==std::string::npos)return 0;
    command("netmode 0");if(g_localrespawn)return 0;g_localrespawn=previousNetmode;
    command("not-a-command");if(console.lines.back().find("Unknown command")==std::string::npos)return 0;
    command("clear");if(!console.lines.empty())return 0;
    key(SDL_SCANCODE_GRAVE);if(console.open||paused!=oldPaused)return 0;
    p=saved;p.mo->health=health;debugnotarget=oldTarget;debugfly=oldFly;
    return 1;
}
#endif
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestHSVDither(int mode){
    if(mode==-2){
        Settings s;
        if(s.hsvDither||s.hsvBrightness!=2||s.hsvSaturation!=2||s.hsvCurve!=2||s.hsvBrightnessLevels!=24||s.hsvColorLevels!=24||s.hsvBrightnessDither!=4||s.hsvColorDither!=3||s.hsvDitherScale!=2)I_Error("HSV defaults differ from supplied effect");
        if(s.authored)I_Error("Authored episodes must default off");
        if(s.psxStyle)I_Error("PSX filter must default off");
        if(s.fog||!s.quakeVrLiquidFog||s.quakeVrRoomFog||!s.dynamicAO||!s.litParticles||!s.softParticles)I_Error("Atmosphere effects must default on");
        if(!s.volumetricSun||!s.volumetricDoor||!s.volumetricLamps)I_Error("Light volumes must default on");
        readOption(s,"volumetric_door",0);
        readOption(s,"dynamic_ao",0);
        readOption(s,"lit_particles",0);
        readOption(s,"soft_particles",0);
        readOption(s,"soft_particles",1);
        if(!s.softParticles||s.dynamicAO||s.litParticles)I_Error("Soft particles not independent");
        readOption(s,"lit_particles",1);
        readOption(s,"dynamic_ao",1);
        readOption(s,"psx_style",1);
        readOption(s,"hsv_dither",1);readOption(s,"hsv_brightness",1.7);readOption(s,"hsv_color_dither",11);
        FILE *file=tmpfile();if(!file)I_Error("HSV roundtrip file failed");writeOptions(file,s);rewind(file);
        Settings loaded;char key[128];double value;while(fscanf(file,"%127s %lf",key,&value)==2)readOption(loaded,key,value);fclose(file);
        if(!loaded.dynamicAO||!loaded.litParticles||!loaded.softParticles)I_Error("Atmosphere effects did not persist");
        if(!loaded.volumetricSun||loaded.volumetricDoor||!loaded.volumetricLamps)I_Error("Light volumes did not persist");
        readOption(loaded,"volumetric_door",1);
        if(!loaded.volumetricSun||!loaded.volumetricDoor||!loaded.volumetricLamps)I_Error("Light volumes not independent");
        readOption(loaded,"dynamic_ao",0);
        if(loaded.dynamicAO||!loaded.litParticles||!loaded.softParticles)I_Error("Dynamic AO not independent");
        if(!loaded.psxStyle)I_Error("PSX filter did not persist");
        readOption(loaded,"psx_style",0);
        if(loaded.psxStyle)I_Error("PSX filter did not disable");
        if(!loaded.hsvDither||std::abs(loaded.hsvBrightness-1.7f)>.0001f||loaded.hsvColorDither!=11||loaded.hsvBrightnessDither!=4)I_Error("HSV settings did not persist");
        readOption(loaded,"hsv_curve",-1);readOption(loaded,"hsv_brightness_levels",0);readOption(loaded,"hsv_dither_scale",0);
        if(std::abs(loaded.hsvCurve-.1f)>.0001f||loaded.hsvBrightnessLevels!=2||loaded.hsvDitherScale!=1)I_Error("HSV unsafe settings accepted");
        settings.hsvDither=0;settings.hudStyle=4;settings.fluidWeapons=0;
        puts("PASS HSV settings: disabled defaults, supplied parameters, config roundtrip and safe ranges");return;
    }
    settings.hsvDither=mode>=0;
    settings.hsvBrightness=settings.hsvSaturation=settings.hsvCurve=settings.hsvDitherScale=2;
    settings.hsvBrightnessLevels=settings.hsvColorLevels=24;
    settings.hsvBrightnessDither=mode<13?std::max(0,mode):4;
    settings.hsvColorDither=mode<13?std::max(0,mode):3;
    if(mode==14){settings.hsvCurve=20;settings.hsvBrightnessLevels=settings.hsvColorLevels=2;settings.hsvDitherScale=32;}
    if(mode==15){settings.hsvBrightness=settings.hsvSaturation=5;settings.hsvCurve=.1f;settings.hsvBrightnessLevels=settings.hsvColorLevels=64;settings.hsvDitherScale=1;}
}
extern "C" void I_TestCredits(void){
    bool wasPaused=paused,wasMenu=menuactive;int hud=settings.hudStyle;float fov=settings.fov;
    if(creditsCount()<40)I_Error("Credits inventory incomplete");
    if(std::string(creditsDocuments[0].text).find("Destruction 2.0")==std::string::npos||std::string(creditsDocuments[0].text).find("tuin-boop")==std::string::npos||std::string(creditsDocuments[0].text).find("OpenAI Codex")==std::string::npos)I_Error("Own development credits missing");
    I_Render3DSettingsKey(SDL_SCANCODE_F7,0);
    if(!creditsOpen||!I_Render3DSettingsOpen()||!I_Render3DCreditsOpen())I_Error("F7 did not open credits");
    bool gpl=false,notice=false,libre=false,fluid=false,hsv=false,sdl=false;
    for(int doc=0;doc<creditsCount();++doc){creditsDocument=doc;creditsRows.clear();prepareCredits();
        std::string source=creditsDocuments[doc].text,joined;
        source.erase(std::remove(source.begin(),source.end(),'\n'),source.end());source.erase(std::remove(source.begin(),source.end(),'\r'),source.end());
        for(const auto &row:creditsRows){if(textWidth(row)>552)I_Error("Credits row overflow");joined+=row;}
        if(tuinCredit.size()!=creditsRows.size())I_Error("Credits color count mismatch");
        if(doc==0){
            for(const char *phrase:{"Tuin feature design/integration","rewind and bullet time","Ultra-Violence II",
                "Video player","PNG wall pictures","Arcade high scores and Hall of Fame","Live photo mode (F8)",
                "Camera Director (F9)","Run Replays (F4)","smooth replay camera","The original Duct-Tape","ProjectRemap created"}){
                size_t start=joined.find(phrase),offset=0;
                if(start==std::string::npos)I_Error("Missing credit: %s",phrase);
                for(size_t i=0;i<creditsRows.size();++i){
                    size_t end=offset+creditsRows[i].size();
                    if(offset<start+strlen(phrase)&&end>start&&tuinCredit[i]!=(start<joined.find("# Native adaptations")))
                        I_Error("Wrong credit color: %s",phrase);
                    offset=end;
                }
            }
        }else if(std::find(tuinCredit.begin(),tuinCredit.end(),true)!=tuinCredit.end())I_Error("Tinted external notice");
        if(joined!=source)I_Error("Credits wrapping lost source characters");
        std::string title=creditsDocuments[doc].title;gpl|=title=="ENGINE GPL-3.0 LICENCE";notice|=title=="licenses/NOTICE.txt";
        libre|=title.find("librequake-backpack/CREDITS")!=std::string::npos;fluid|=title.find("FluidWeapons.pk3 / Credits.txt")!=std::string::npos;
        hsv|=title.find("hsv-dither/README-original.txt")!=std::string::npos;sdl|=title=="licenses/SDL3-NOTICES.txt";
    }
    if(!gpl||!notice||!libre||!fluid||!hsv||!sdl)I_Error("Required licence/credit document missing");
    creditsDocument=0;creditsRows.clear();I_Render3DSettingsKey(SDL_SCANCODE_END,0);if(!creditsScroll)I_Error("Credits cannot scroll");
    I_Render3DSettingsKey(SDL_SCANCODE_HOME,0);if(creditsScroll)I_Error("Credits Home failed");
    I_Render3DSettingsClick(100,120,5);if(!creditsScroll)I_Error("Credits wheel failed");
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);if(creditsDocument!=1||creditsScroll)I_Error("Credits document switch failed");
    I_Render3DSettingsKey(SDL_SCANCODE_LEFT,0);if(creditsDocument)I_Error("Credits previous document failed");
    I_Render3DSettingsKey(SDL_SCANCODE_F7,0);if(creditsOpen||paused!=wasPaused)I_Error("Credits close changed pause");
    menuactive=false;I_Render3DSettingsKey(SDL_SCANCODE_F7,0);if(creditsOpen)I_Error("Credits stole gameplay screenshot key");menuactive=wasMenu;
    I_Render3DSettingsKey(SDL_SCANCODE_F7,0);I_Render3DSettingsClick(100,380,1);
    if(creditsOpen||paused!=wasPaused||settings.hudStyle!=hud||settings.fov!=fov)I_Error("Credits changed settings");
    printf("PASS F7 credits: %d documents, own destruction credit, full notices, lossless wrapping, navigation, wheel, close, gameplay-key scope and unchanged settings/pause\n",creditsCount());
}
extern "C" void I_TestPatchNotes(void){
    bool wasPaused=paused;int hud=settings.hudStyle;float fov=settings.fov;
    I_Render3DSettingsKey(SDL_SCANCODE_F6,0);
    if(!patchNotesOpen||!I_Render3DSettingsOpen())I_Error("F6 did not open patch notes");
    I_Render3DSettingsKey(SDL_SCANCODE_END,0);if(patchNotesScroll<=0)I_Error("Patch notes cannot scroll");
    I_Render3DSettingsKey(SDL_SCANCODE_HOME,0);if(patchNotesScroll)I_Error("Patch notes Home failed");
    I_Render3DSettingsClick(100,120,5);if(!patchNotesScroll)I_Error("Patch notes mouse wheel failed");
    if(patchNotesTuin.size()!=patchNotesRows.size())I_Error("Patch notes color count mismatch");
    for(size_t i=0;i<patchNotesRows.size();++i){
        const auto &line=patchNotesRows[i];
        if((line=="TUINBLOOD"||line=="ENHANCED LIQUIDS"||line=="FLASHLIGHT AND HEADLAMP")&&!patchNotesTuin[i])
            I_Error("Missing feature heading color");
    }
    for(const auto &row:patchNotesRows)if(textWidth(row)>552)I_Error("Patch notes overflow");
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);
    if(patchNotesOpen||paused!=wasPaused||settings.hudStyle!=hud||settings.fov!=fov)I_Error("Patch notes changed settings or pause state");
    I_Render3DSettingsKey(SDL_SCANCODE_F6,0);I_Render3DSettingsKey(SDL_SCANCODE_F6,0);
    if(patchNotesOpen||paused!=wasPaused)I_Error("F6 did not toggle patch notes closed");
    puts("PASS F6 patch notes: open, wrap, keyboard/wheel scroll, close and unchanged settings/pause");
}
#endif
extern "C" int I_TestSettingsControls(void) {
    I_Render3DSettingsMenu();
    Settings saved=panel.draft;
    if(!panel.home||panel.draft.retroPixels!=settings.retroPixels||Settings{}.retroPixels)return 0;
    panel.draft.boostChaingun=1;panel.draft.windowGlass=1;
    panel.draft.look=panel.draft.controllerAimAssist=0;
    choosePreset(1);if(panel.draft.quakeRocketImpact||panel.draft.emissive||panel.draft.bounce||panel.draft.windowGlass||panel.draft.voxelModels||panel.draft.retroPixels!=200||panel.draft.breakableWalls||panel.draft.hudStyle!=5||panel.draft.boostChaingun)return 0;
    panel.draft.boostChaingun=1;if(matchesPreset(panel.draft,1))return 0;
    if(panel.draft.look||panel.draft.controllerAimAssist)return 0;
    panel.draft.boostChaingun=0;
    panel.draft.switchDoorShield=0;panel.draft.windowGlass=1;
    choosePreset(2);if(!panel.draft.emissive||!panel.draft.bounce||panel.draft.windowGlass||!panel.draft.voxelModels||!panel.draft.destruction2||!panel.draft.breakableWalls||panel.draft.impactDents||!panel.draft.quakeRocketImpact||!panel.draft.switchDoorShield)return 0;
    if(!panel.draft.look||!panel.draft.controllerAimAssist||!matchesPreset(panel.draft,2))return 0;
    panel.draft.look=0;if(matchesPreset(panel.draft,2))return 0;
    panel.draft.look=1;
    panel.draft.switchDoorShield=0;if(matchesPreset(panel.draft,2))return 0;
    panel.draft.switchDoorShield=1;
    if(panel.draft.throughWalls!=saved.throughWalls||panel.draft.breachDoors!=saved.breachDoors||panel.draft.peekLeft!=saved.peekLeft)return 0;
    for(int mode=0;mode<3;++mode){
        auto preset=presetAppearance(mode);
        if(preset.fog||preset.quakeVrLiquidFog!=(mode!=1)||preset.quakeVrRoomFog)return 0;
    }
    for(int preset:{1,0,2}){
        Settings actual;
        actual.authored=1;
        actual.volumetricSun=actual.volumetricDoor=actual.volumetricLamps=preset==1;
        actual.softParticles=actual.litParticles=actual.dynamicAO=actual.quakeVrLiquidFog=preset==1;
        presetFields(actual,presetAppearance(preset));
        int expected=preset!=1;
        if(actual.volumetricSun!=expected||actual.volumetricDoor!=expected||actual.volumetricLamps!=expected)return 0;
        if(actual.authored||actual.softParticles!=expected||actual.litParticles!=expected||actual.dynamicAO!=expected||actual.quakeVrLiquidFog!=expected)return 0;
    }
    if(!standardAppearance().enhancedLiquids||presetAppearance(1).enhancedLiquids||!presetAppearance(2).enhancedLiquids)return 0;
    if(Settings{}.bloodStyle!=1||!Settings{}.quakeRocketImpact)return 0;
    readOption(panel.draft,"quake_rocket_impact",0);
    if(panel.draft.quakeRocketImpact)return 0;
    panel.draft.bloodStyle=0;
    panel.draft.look=panel.draft.controllerAimAssist=0;
    panel.draft.emissive=panel.draft.bounce=0;panel.draft.windowGlass=1;auto standard=standardAppearance();choosePreset(0);if(!panel.draft.emissive||!panel.draft.bounce||panel.draft.windowGlass||!panel.draft.voxelModels||panel.draft.retroPixels!=standard.retroPixels||panel.draft.destruction2!=standard.destruction2||panel.draft.hudStyle!=standard.hudStyle||panel.draft.impactDents!=standard.impactDents||panel.draft.voxelModels!=standard.voxelModels||panel.draft.ps2Style!=standard.ps2Style||panel.draft.palette!=standard.palette)return 0;
    if(panel.preset!=0||panel.draft.appearancePreset!=0||!panel.draft.quakeRocketImpact||panel.draft.bloodStyle!=1)return 0;
    if(!panel.draft.look||!panel.draft.controllerAimAssist||!matchesPreset(panel.draft,0))return 0;
    auto manualAim=panel.draft;manualAim.controllerAimAssist=0;if(matchesPreset(manualAim,0))return 0;
    auto nativeBlood=panel.draft;readOption(nativeBlood,"blood_style",0);
    if(nativeBlood.bloodStyle!=0||matchesPreset(nativeBlood,0))return 0;
    Settings custom;readOption(custom,"appearance_preset",-1);if(custom.appearancePreset!=-1)return 0;
    readOption(custom,"appearance_preset",3);if(custom.appearancePreset!=-1)return 0;
    FILE *presetFile=tmpfile();if(!presetFile)return 0;writeOptions(presetFile,custom);rewind(presetFile);
    Settings loaded;char presetKey[128];double presetValue;while(fscanf(presetFile,"%127s %lf",presetKey,&presetValue)==2)readOption(loaded,presetKey,presetValue);
    fclose(presetFile);if(loaded.appearancePreset!=-1)return 0;
    int oldArcade=arcade_active;arcade_active=1;choosePreset(2);arcade_active=oldArcade;if(panel.preset!=0)return 0;
    Settings pixelSettings;readOption(pixelSettings,"retro_pixels",400);finishReading(pixelSettings);if(pixelSettings.retroPixels!=400)return 0;
    readOption(pixelSettings,"retro_pixels",123);if(pixelSettings.retroPixels!=400)return 0;
    panel.homeRow=4;panel.draft.fov=90;
    I_Render3DSettingsKey(SDL_SCANCODE_LEFT,0);if(panel.draft.fov!=85||panel.preset!=-1||panel.draft.appearancePreset!=-1)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);if(panel.draft.fov!=90)return 0;
    I_Render3DSettingsClick(400,200,3);if(!panel.open||panel.draft.fov!=85)return 0;
    I_Render3DSettingsClick(400,200,4);if(panel.draft.fov!=90)return 0;
    I_Render3DSettingsClick(400,200,5);if(panel.draft.fov!=85)return 0;
    I_Render3DSettingsClick(422-textWidth("< "+std::to_string(int(panel.draft.fov))+" >")*2,200,1);if(panel.draft.fov!=80)return 0;
    panel.draft.fov=60;homeChange(-1);if(panel.draft.fov!=60)return 0;
    panel.draft.fov=120;homeChange(1);if(panel.draft.fov!=120)return 0;
    panel.homeRow=0;homeChange(1);if(panel.preset!=0||panel.draft.appearancePreset!=0||!panel.draft.voxelModels)return 0;
    panel.draft.fov=saved.fov;panel.homeRow=2;
    int beforeHud=settings.hudStyle;homeChange(1);if(settings.hudStyle!=panel.draft.hudStyle||settings.hudStyle==beforeHud)return 0;
    homeChange(-1);if(settings.hudStyle!=beforeHud)return 0;
    homeChange(1);discardPanel();if(settings.hudStyle!=saved.hudStyle)return 0;
    I_Render3DSettingsMenu();panel.draft=saved;previewHud();
    #ifdef DOOM_TEST_DRIVER
    headTestTime=1.;prepareMenuHead(false);auto firstHead=headFrame;
    headTestTime=1.+1./120;prepareMenuHead(false);headTestTime=-1;
    if(firstHead==headFrame||headFrame.size()!=256*256)return 0;
    if(std::count_if(headFrame.begin(),headFrame.end(),[](unsigned c){auto a=c>>24;return a>0&&a<255;})<20)return 0;
    #else
    prepareMenuHead(false);
    #endif
    const unsigned *headPixels=nullptr;int hw=0,hh=0,headRect[4];
    if(I_Render3DGuidePortrait(&headPixels,&hw,&hh,headRect)!=2||hw!=256||hh!=256||headRect[2]!=128)return 0;
    std::vector<unsigned> homePixels(width*height);drawHome(homePixels.data());
    if(headTexture.empty()||std::count_if(headFrame.begin(),headFrame.end(),[](unsigned c){return c!=0;})<500)return 0;
    if(std::size(headTips)<40)return 0;
    panel.homeRow=5;I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);if(panel.home)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(!panel.home)return 0;
    I_Render3DSettingsClick(140,84+5*28+4,1);if(panel.home)return 0;
    puts("PASS simple F4 home, Doom font, advanced route, three presets, Standard preset, persistent Custom label after manual edits, reversible mouse/keyboard FOV, live HUD preview/discard, retro defaults and high-resolution 3D head/tip pool");
    auto choose=[](const char *key){
        for(size_t t=0;t<panel.tabs.size();++t) {
            selectTab((int)t);
            for(size_t i=0;i<panel.lines.size();++i) {
                auto *o=panel.lines[i].option;
                if(o&&std::string(o->key)==key){panel.selected=(int)i;return true;}
            }
        }
        return false;
    };
    if(!choose("retro_pixels"))return 0;choosePreset(0);changeOption(1);if(panel.preset!=-1)return 0;choosePreset(0);
    if(!choose("peek_left"))return 0;
    panel.draft.cornerPeek=panel.draft.accelerated=1;
    panel.draft.peekLeft=SDL_SCANCODE_Z;panel.draft.peekRight=SDL_SCANCODE_C;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    if(!panel.binding)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_F4,0);
    if(!panel.binding||panel.draft.peekLeft!=SDL_SCANCODE_Z)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_C,0);
    if(panel.binding||panel.draft.peekLeft!=SDL_SCANCODE_C||panel.draft.peekRight)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);
    if(panel.binding||!panel.open||panel.draft.peekLeft!=SDL_SCANCODE_C)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_DELETE,0);
    if(panel.binding||panel.draft.peekLeft)return 0;
    panel.draft.cornerPeek=0;changeOption(1);if(panel.binding)return 0;
    if(!choose("fluid_rocket_fire"))return 0;
    panel.draft.fluidWeapons=0;
    int value=panel.draft.fluidRocketFire;
    changeOption(1);resetOption();
    if(panel.draft.fluidRocketFire!=value||selectedOption().isEnabled(panel.draft))return 0;
    if(dependencyHint(selectedOption()).find("FluidWeapons")==std::string::npos)return 0;
    panel.draft.fluidWeapons=1;
    changeOption(1);
    if(panel.draft.fluidRocketFire==value)return 0;
    if(!choose("fluid_glove_red"))return 0;
    panel.draft.fluidGloves=0;
    if(selectedOption().isEnabled(panel.draft))return 0;
    panel.draft.fluidGloves=7;
    if(!selectedOption().isEnabled(panel.draft))return 0;
    if(!choose("progressive_glass"))return 0;
    panel.draft.windowGlass=0;
    if(selectedOption().isEnabled(panel.draft))return 0;
    panel.draft.windowGlass=1;
    if(!selectedOption().isEnabled(panel.draft))return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_F10,0);
    if(panel.open)return 0;
    I_Render3DSettingsMenu();
    if(panel.draft.fluidRocketFire!=saved.fluidRocketFire||panel.draft.fluidGloves!=saved.fluidGloves||panel.draft.peekLeft!=saved.peekLeft||panel.draft.peekRight!=saved.peekRight)return 0;
    // Every category must stay visible and clickable without entering the footer.
    int last=(int)panel.tabs.size()-1;
    selectTab(last);
    if(panel.tabScroll<=0||last-panel.tabScroll>=sidebarLines)return 0;
    I_Render3DSettingsClick(24,(listRow+last-panel.tabScroll)*cellHeight+4,1);
    if(panel.tab!=last)return 0;
    selectTab(0);
    if(panel.tabScroll!=0)return 0;
    I_Render3DSettingsClick(24,(listRow+sidebarLines)*cellHeight+4,1);
    if(panel.tab<sidebarLines)return 0;
    I_Render3DSettingsClick(24,cellHeight+4,1);
    if(panel.tab>=sidebarLines)return 0;
    selectTab(0);
    I_Render3DSettingsClick(24,listRow*cellHeight+4,5);
    if(panel.tab!=1)return 0;
    I_Render3DSettingsClick(24,listRow*cellHeight+4,4);
    if(panel.tab!=0)return 0;
    I_Render3DSettingsClick(24,2*cellHeight+4,1);
    if(panel.tab!=0)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_END,0);
    if(selectedOption().kind!=OptionKind::Action)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_SLASH,0);
    I_Render3DSettingsText("HUD_STYLE");
    if(!panel.searching||panel.selected<0||std::string(selectedOption().key)!="hud_style")return 0;
    int hud=panel.draft.hudStyle;
    I_Render3DSettingsKey(SDL_SCANCODE_R,0);if(panel.draft.hudStyle!=hud)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);if(panel.draft.hudStyle==hud)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_SLASH,0);I_Render3DSettingsKey(SDL_SCANCODE_DELETE,0);
    I_Render3DSettingsText("no such option qzx");if(panel.selected!=-1||!panel.lines.empty())return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    for(int key:{SDL_SCANCODE_HOME,SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_RIGHT,SDL_SCANCODE_R})I_Render3DSettingsKey(key,0);
    if(panel.selected!=-1)return 0;
    I_Render3DSettingsClick(leftColumn*cellWidth+4,cellHeight+4,1);
    I_Render3DSettingsKey(SDL_SCANCODE_DELETE,0);I_Render3DSettingsText("breakable_walls");
    if(panel.selected<0||std::string(selectedOption().key)!="breakable_walls")return 0;
    panel.draft.breakableWalls=0;panel.draft.impactDents=1;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);
    if(!panel.draft.breakableWalls||panel.draft.impactDents)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_RIGHT,0);
    if(panel.draft.breakableWalls||panel.draft.impactDents)return 0;
    Settings defaults;
    if(!defaults.secretDissolve||!defaults.impactDents||defaults.slidingDoors||defaults.breakableWalls)return 0;
    readOption(defaults,"breakable_walls",1);readOption(defaults,"impact_dents",1);finishReading(defaults);
    if(defaults.impactDents)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_SLASH,0);
    I_Render3DSettingsKey(SDL_SCANCODE_DELETE,0);I_Render3DSettingsText("destruction2");
    if(panel.selected<0||std::string(selectedOption().key)!="destruction2")return 0;
    panel.draft.breakableWalls=1;panel.draft.destruction2=0;
    I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);I_Render3DSettingsKey(SDL_SCANCODE_RETURN,0);
    if(!panel.wallWarning||panel.draft.destruction2)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(panel.wallWarning||panel.draft.destruction2)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_ESCAPE,0);if(panel.searching)return 0;
    I_Render3DSettingsKey(SDL_SCANCODE_F10,0);
    if(settings.hudStyle!=saved.hudStyle)return 0;
    return 1;
}
