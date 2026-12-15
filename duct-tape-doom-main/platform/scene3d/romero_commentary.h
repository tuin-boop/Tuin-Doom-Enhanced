#pragma once
#include "../romero_notes.h"
#include "../../assets/romero-commentary/portrait.h"
#include "../../assets/romero-commentary/map_hashes.h"
#include "romero_portrait.h"
extern "C" {
#include "p_rewind.h"
}
namespace doom3d {
GpuTextureRef commentaryTexture;
bool commentaryVisible=false;
float commentaryAspect=1;
static romeroNotes::State commentary;
static bool commentaryLoaded=false;
static const char *commentaryFile="romero-notes-seen.txt";
static void commentaryLoad(){
    if(commentaryLoaded)return;commentaryLoaded=true;
    if(FILE *f=fopen(commentaryFile,"r")){
        char id[96];while(fscanf(f,"%95s",id)==1)for(const auto &n:romeroNotes::notes)if(std::string(id)==n.id)commentary.seen.insert(id);
        fclose(f);
    }
}
static void commentarySave(){
    // Write only after a note finishes or history is reset, never every frame. Keep the old file
    // intact if the replacement cannot be written.
    const std::string temp=std::string(commentaryFile)+".tmp";
    if(FILE *f=fopen(temp.c_str(),"w")){
        bool ok=true;for(const auto &id:commentary.seen)if(fprintf(f,"%s\n",id.c_str())<0)ok=false;
        if(fclose(f)!=0)ok=false;
        if(ok&&!SDL_RenamePath(temp.c_str(),commentaryFile))fprintf(stderr,"Could not persist Romero notes: %s\n",SDL_GetError());
    }
}
extern "C" void I_ResetRomeroNotes(){
    commentaryLoad();commentary.seen.clear();commentary.active=-1;commentary.age=0;commentary.wait=12;
    commentaryVisible=false;commentarySave();
    players[consoleplayer].message=(char*)"ROMERO COMMENTARY HISTORY RESET";
}
static int commentaryMap(){
    if(gamestate!=GS_LEVEL||gamemission!=doom||gameepisode<1||gameepisode>3||gamemap<1||gamemap>9)return 0;
    // Check geometry and things, not just E#M# or modifiedgame: texture/weapon
    // mods are fine, but replacement maps and Freedoom must not get false lore.
    static unsigned checked=~0u;static int map=0;
    if(checked==r_levelserial)return map;
    checked=r_levelserial;map=0;
    char name[9];snprintf(name,sizeof(name),"E%dM%d",gameepisode,gamemap);
    int lump=W_CheckNumForName(name);if(lump<0||lump+ML_SECTORS>=numlumps)return 0;
    const int parts[]={ML_THINGS,ML_LINEDEFS,ML_SIDEDEFS,ML_VERTEXES,ML_SECTORS};
    unsigned hash=2166136261u;
    for(int part:parts){
        int size=W_LumpLength(lump+part);if(size<0)return 0;
        const byte *data=(const byte*)W_CacheLumpNum(lump+part,PU_CACHE);
        for(int i=0;i<size;++i)hash=(hash^data[i])*16777619u;
    }
    if(hash==romeroMapHashes[(gameepisode-1)*9+gamemap-1])map=gameepisode*10+gamemap;
    return map;
}
static void commentaryDraw(std::vector<unsigned>& out){
    commentaryVisible=false;
    static uint64_t previous=0;
    uint64_t now=SDL_GetTicksNS();double dt=previous&&now>=previous?(now-previous)/1e9:0;previous=now;
    commentaryLoad();
    bool visible=worldPending&&gamestate==GS_LEVEL&&!menuactive&&!paused&&!automapactive&&!pdaActive
        &&!I_Render3DSettingsOpen()&&!r_photoactive&&!director_watch&&!demoplayback&&!RunReplay_Playing()
        &&!P_RewindActive()&&!P_TimedBerserkActive(&players[displayplayer])&&!(videoPlayer::visible&&!videoPlayer::onWall)&&!videoPlayer::fullscreen;
    int map=commentaryMap();
    if(commentary.advance(dt,map,r_levelserial,settings.romeroCommentary!=0,visible))commentarySave();
    if(!visible||!settings.romeroCommentary||commentary.active<0)return;
    const auto &note=romeroNotes::notes[commentary.active];
    auto lines=romeroNotes::wrap(note.text,30);
    auto rect=[&](int x,int y,int w,int h,unsigned color){
        for(int yy=std::max(0,y);yy<std::min(SCREENHEIGHT,y+h);++yy)for(int xx=std::max(0,x);xx<std::min(SCREENWIDTH,x+w);++xx)out[yy*SCREENWIDTH+xx]=color;
    };
    // Fixed placement and legible 3x5 lettering, independent of HUD docking.
    static const char *alphabet="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-/:.'!?";
    static const char *glyphs[]={"111101101101111","010110010010111","111001111100111","111001111001111","101101111001001","111100111001111","111100111101111","111001010010010","111101111101111","111101111001111",
        "010101111101101","110101110101110","111100100100111","110101101101110","111100110100111","111100110100100","111100101101111","101101111101101","111010010010111","001001001101111","101101110101101","100100100100111","101111111101101","110101101101101","111101101101111","111101111100100","111101101111001","110101110101101","111100111001111","111010010010010","101101101101111","101101101101010","101101111111101","101101010101101","101101010010010","111001010100111","000000111000000","001001010100100","000010000010000","000000000000010","010010000000000","010010010000010","111001010000010"};
    auto text=[&](const std::string &value,int x,int y,unsigned color){
        for(char c:value){char upper=c>='a'&&c<='z'?c-'a'+'A':c;const char *found=strchr(alphabet,upper);
            if(found)for(int row=0;row<5;++row)for(int col=0;col<3;++col)if(glyphs[found-alphabet][row*3+col]=='1')rect(x+col,y+row,1,1,color);
            x+=4;
        }
    };
    int bottom=std::max(58,26+int(lines.size())*6+2);
    rect(4,4,168,bottom-4,0xf00c151d);rect(4,4,2,bottom-4,0xffff60b0);
    char heading[40];snprintf(heading,sizeof heading,"JOHN ROMERO / E%dM%d",map/10,map%10);
    text(heading,10,9,0xffffb3d5);
    text(note.specific?"LEVEL SUMMARY":"DOOM HISTORY SUMMARY",42,18,0xff85c9d6);
    if(!commentaryTexture){
        SDL_Surface *png=SDL_LoadPNG_IO(SDL_IOFromConstMem(commentaryPortraitPng,sizeof(commentaryPortraitPng)),true);
        SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;SDL_DestroySurface(png);
        if(rgba){commentaryTexture=gpuCreateTexture(GpuFormat::RGBA8,rgba->w,rgba->h,rgba->pixels,rgba->pitch);commentaryAspect=float(rgba->w)/rgba->h;SDL_DestroySurface(rgba);}
    }
    commentaryVisible=bool(commentaryTexture);
    size_t remaining=commentary.revealed();
    // Wrap the complete text first, so partial words never jump between rows.
    for(size_t row=0;row<lines.size();++row){
        size_t count=std::min(remaining,lines[row].size());text(lines[row].substr(0,count),42,26+int(row)*6,0xffedf2f4);
        if(remaining<=lines[row].size()){if(commentary.age*2-int(commentary.age*2)<.55)rect(42+int(count)*4,30+int(row)*6,3,1,0xffff60b0);break;}
        remaining-=lines[row].size()+1;
    }
}
#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestRomeroNotes(){
    int savedEpisode=gameepisode,savedMap=gamemap;auto savedMission=gamemission;unsigned savedSerial=r_levelserial;
    bool ok=true;
    for(int e=1;e<=3;++e)for(int m=1;m<=9;++m){gameepisode=e;gamemap=m;++r_levelserial;if(commentaryMap()!=e*10+m)ok=false;}
    gameepisode=1;gamemap=1;++r_levelserial;
    int lump=W_GetNumForName((char*)"E1M1");byte *data=(byte*)W_CacheLumpNum(lump+ML_THINGS,PU_CACHE);
    data[0]^=1;if(commentaryMap()!=0)ok=false;data[0]^=1;++r_levelserial;
    gamemission=doom2;if(commentaryMap()!=0)ok=false;gamemission=savedMission;
    gameepisode=savedEpisode;gamemap=savedMap;r_levelserial=savedSerial;
    if(commentaryMap()!=11)ok=false;
    // Exercise replacement of an existing seen file, not just first creation.
    auto old=commentary;const char *oldFile=commentaryFile;bool oldLoaded=commentaryLoaded;
    commentaryFile="romero-smoke-seen.txt";commentary={};commentary.seen.insert("hangar-last");commentarySave();
    commentary.seen.insert("hangar-horseshoe");commentarySave();commentary.seen.clear();commentaryLoaded=false;commentaryLoad();
    if(commentary.seen.size()!=2)ok=false;
    char *oldMessage=players[consoleplayer].message;
    I_ResetRomeroNotes();commentaryLoaded=false;commentaryLoad();
    if(!commentary.seen.empty()||commentary.active!=-1||commentary.wait!=12)ok=false;
    players[consoleplayer].message=oldMessage;
    remove(commentaryFile);commentaryFile=oldFile;commentaryLoaded=oldLoaded;commentary=old;
    // Render the actual panel and check its on/off behavior in a loaded scene.
    bool wasWorld=worldPending,wasPaused=paused;int wasSetting=settings.romeroCommentary;
    worldPending=true;paused=false;settings.romeroCommentary=1;
    commentary.map=11;commentary.serial=r_levelserial;commentary.active=0;commentary.age=1.6;commentaryLoaded=true;
    std::vector<unsigned> pixels(SCREENWIDTH*SCREENHEIGHT,0);commentaryDraw(pixels);
    if(pixels[4*SCREENWIDTH+4]!=0xffff60b0||!commentaryTexture||!commentaryVisible||commentaryAspect<.9f||commentaryAspect>1.1f)ok=false;
    settings.romeroCommentary=0;std::fill(pixels.begin(),pixels.end(),0);commentaryDraw(pixels);
    if(commentaryVisible||std::any_of(pixels.begin(),pixels.end(),[](unsigned c){return c!=0;}))ok=false;
    worldPending=wasWorld;paused=wasPaused;settings.romeroCommentary=wasSetting;
    // Leave a partially typed example for the smoke screenshot, without saving it.
    commentary=old;commentary.map=11;commentary.serial=r_levelserial;commentary.active=0;commentary.age=1.6;
    return ok?1:0;
}
#endif
}
