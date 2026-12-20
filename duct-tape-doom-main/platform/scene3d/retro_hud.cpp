// DOOM Retro small HUD and widescreen status-bar adaptation.
// Original layout: Brad Harding and contributors, GPL-3.0-or-later.
#include "internal.h"
#include "retro_hud.h"
#include "../../assets/doomretro-hud/embedded.h"
extern "C" int ST_FaceIndex(void);
namespace doom3d {
bool retroWideHudVisible=false;
GpuTextureRef retroWideHudTexture;
std::vector<Vertex> retroWideHudQuad;
namespace {
struct HudArt {
    std::vector<unsigned> &out;
    const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    const Image *image(const std::string &name){int lump=W_CheckNumForName((char*)name.c_str());return lump<0?nullptr:&lumpImage(lump,false);}
    int width(const std::string &name,float scale){auto p=image(name);return p?std::max(1,int(std::lround(p->width*scale))):0;}
    void patch(const std::string &name,int x,int y,float scale=1,unsigned opacity=255){
        auto p=image(name);if(!p||p->pixels.empty())return;
        int w=std::max(1,int(std::lround(p->width*scale))),h=std::max(1,int(std::lround(p->height*scale)));
        for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx){int dx=x+xx,dy=y+yy;if(dx<0||dy<0||dx>=SCREENWIDTH||dy>=SCREENHEIGHT)continue;
            int sx=std::min(p->width-1,int(xx/scale)),sy=std::min(p->height-1,int(yy/scale));size_t at=(size_t(sy)*p->width+sx)*2;
            unsigned alpha=p->pixels[at+1]*opacity/255;if(!alpha)continue;const byte *rgb=pal+p->pixels[at]*3;
            out[dy*SCREENWIDTH+dx]=(alpha<<24)|(unsigned(gammatable[usegamma][rgb[0]])<<16)|(unsigned(gammatable[usegamma][rgb[1]])<<8)|gammatable[usegamma][rgb[2]];
        }
    }
    void number(int value,int x,int y,float scale=1,bool centered=false,bool small=false,bool percent=false,unsigned opacity=255){
        std::string text=std::to_string(std::clamp(value,-99,999));std::vector<std::string> glyphs;int total=0;
        for(char c:text){auto name=c=='-'?std::string("STTMINUS"):(small?"STYSNUM":"STTNUM")+std::string(1,c);glyphs.push_back(name);total+=width(name,scale);}
        if(percent){glyphs.push_back("STTPRCNT");total+=width("STTPRCNT",scale);}
        x-=centered?total/2:total;
        for(const auto &name:glyphs){patch(name,x,y,scale,opacity);x+=width(name,scale);}
    }
    void centered(const std::string &name,int center,int bottom,float scale,unsigned opacity=255){
        auto p=image(name);if(p)patch(name,center-width(name,scale)/2,bottom-int(std::lround(p->height*scale)),scale,opacity);
    }
};
std::string faceName(){
    int face=std::clamp(ST_FaceIndex(),0,41),pain=face/8,variant=face%8;char name[9];
    if(face==40)return "STFGOD0";if(face==41)return "STFDEAD0";
    if(variant<3)snprintf(name,sizeof(name),"STFST%d%d",pain,variant);
    else if(variant<5)snprintf(name,sizeof(name),variant==3?"STFTR%d0":"STFTL%d0",pain);
    else snprintf(name,sizeof(name),variant==5?"STFOUCH%d":variant==6?"STFEVL%d":"STFKILL%d",pain);
    return name;
}
std::vector<byte> wideSource;
void loadWideSource(){
    if(!wideSource.empty())return;
    SDL_Surface *png=SDL_LoadPNG_IO(SDL_IOFromConstMem(retroStatusBarPNG,sizeof(retroStatusBarPNG)),true);
    SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;if(png)SDL_DestroySurface(png);
    if(!rgba||rgba->w!=576||rgba->h!=32)I_Error("Invalid DOOM Retro status bar");
    wideSource.resize(576*32*4);
    for(int y=0;y<32;++y)memcpy(wideSource.data()+y*576*4,(byte*)rgba->pixels+y*rgba->pitch,576*4);
    SDL_DestroySurface(rgba);
}
std::vector<byte> widePixels(int width){
    loadWideSource();std::vector<byte> pixels(size_t(width)*32*4);
    for(int y=0;y<32;++y)for(int x=0;x<width;++x){int sx=x-width/2+288;
        if(sx<0)sx=((sx%128)+128)%128;
        if(sx>=576)sx=448+(sx-576)%128;
        for(int c=0;c<3;++c)pixels[(size_t(y)*width+x)*4+c]=gammatable[usegamma][wideSource[(y*576+sx)*4+c]];
        pixels[(size_t(y)*width+x)*4+3]=255;
    }return pixels;
}
}
void drawRetroHud(std::vector<unsigned> &out){
    HudArt art{out};auto &p=players[displayplayer];int ammo=weaponinfo[p.readyweapon].ammo;
    if(settings.hudStyle==3){
        // DOOM Retro's small HUD: live face/health on the left, armor beside
        // it, keys and the selected ammo icon/count on the right, no panels.
        art.centered(faceName(),20,181,.5f,220);
        art.number(std::max(0,p.health),20,185,.5f,true,false,false,230);
        art.centered(p.armortype==2?"ARM2A0":"ARM1A0",56,181,.5f,220);
        art.number(std::max(0,p.armorpoints),56,185,.5f,true,false,false,230);
        if(ammo>=0&&ammo<NUMAMMO){const char *icons[]={"CLIPA0","SHELA0","CELLA0","ROCKA0"};
            art.centered(icons[ammo],300,181,.5f,220);art.number(p.ammo[ammo],300,185,.5f,true,false,false,230);}
        int x=280;for(int key=NUMCARDS-1;key>=0;--key)if(p.cards[key]){auto name="STKEYS"+std::to_string(key);x-=art.width(name,.5f)+3;art.patch(name,x,185,.5f,220);}
        return;
    }
    if(settings.hudStyle!=4)return;retroWideHudVisible=true;
    // Classic Doom widget positions, over DOOM Retro's wider original art.
    if(ammo>=0&&ammo<NUMAMMO)art.number(p.ammo[ammo],44,171);
    art.number(std::max(0,p.health),90,171);art.patch("STTPRCNT",90,171);
    art.number(std::max(0,p.armorpoints),221,171);art.patch("STTPRCNT",221,171);
    art.patch(faceName(),143,168);
    if(!deathmatch){art.patch("STARMS",104,168);
        for(int slot=2;slot<=7;++slot){bool owned=p.weaponowned[slot-1];if(slot==3)owned=owned||p.weaponowned[wp_supershotgun];
            art.patch(std::string(owned?"STYSNUM":"STGNUM")+std::to_string(slot),111+((slot-2)%3)*12,172+((slot-2)/3)*10);}
    }else{int frags=0;for(int i=0;i<MAXPLAYERS;++i)if(playeringame[i])frags+=i==displayplayer?-p.frags[i]:p.frags[i];art.number(frags,138,171);}
    for(int color=0;color<3;++color){int key=p.cards[color+3]?color+3:p.cards[color]?color:-1;
        if(key>=0)art.patch("STKEYS"+std::to_string(key),239,171+color*10);}
    const int types[]={am_clip,am_shell,am_misl,am_cell};
    for(int row=0;row<4;++row){art.number(p.ammo[types[row]],288,173+row*6,1,false,true);art.number(p.maxammo[types[row]],314,173+row*6,1,false,true);}
}
void buildRetroWideHud(float uiWidth,int screenWidth){
    retroWideHudQuad.clear();if(!retroWideHudVisible)return;
    int width=std::max(320,int(std::ceil(screenWidth*320.f/std::max(1.f,uiWidth))));
    static int oldWidth=0,oldGamma=-1;
    if(!retroWideHudTexture||oldWidth!=width||oldGamma!=usegamma){auto pixels=widePixels(width);
        retroWideHudTexture=gpuCreateTexture(GpuFormat::RGBA8,width,32,pixels.data(),width*4);oldWidth=width;oldGamma=usegamma;}
    auto v=[](float x,float y,float u,float t){return Vertex{x,y,0,u,t,1,MODE_SCREEN};};
    quad(retroWideHudQuad,v(-1,-.68f,0,0),v(1,-.68f,1,0),v(1,-1,1,1),v(-1,-1,0,1));
}
}

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestRetroHUD(){
 using namespace doom3d;
 auto saved=settings;auto player=players[displayplayer];auto &p=players[displayplayer];
 p.health=87;p.armorpoints=63;p.armortype=2;p.readyweapon=wp_pistol;p.ammo[am_clip]=123;
 auto count=[](const std::vector<unsigned>&v,int x,int y,int w,int h){int n=0;for(int yy=y;yy<y+h;++yy)for(int xx=x;xx<x+w;++xx)n+=v[yy*320+xx]!=0;return n;};
 for(int style:{3,4}){
  settings.hudStyle=style;std::vector<unsigned> before(320*200),after(320*200);
  retroWideHudVisible=false;drawRetroHud(before);
  if(retroWideHudVisible!=(style==4))I_Error("Retro HUD status-bar visibility mismatch");
  if(!count(before,0,168,100,32)||!count(before,235,168,85,32))I_Error("Retro HUD missing health/ammo art");
  p.health=12;p.ammo[am_clip]=7;drawRetroHud(after);
  if(before==after)I_Error("Retro HUD health/ammo did not update");
  p.health=87;p.ammo[am_clip]=123;
  if(style==3&&count(before,100,168,135,32))I_Error("Minimal HUD unexpectedly covers centre");
  if(style==4){
   for(int width:{320,427,576,854}){auto pixels=widePixels(width);if(pixels.size()!=size_t(width)*32*4)I_Error("Wrong wide HUD dimensions");
    for(size_t i=3;i<pixels.size();i+=4)if(pixels[i]!=255)I_Error("Wide HUD has gaps");
    for(int y=0;y<32;++y)for(int x=0;x<320;++x)for(int c=0;c<3;++c)
     if(pixels[(size_t(y)*width+x+(width-320)/2)*4+c]!=gammatable[usegamma][wideSource[(y*576+x+128)*4+c]])I_Error("Wide HUD centre artwork shifted");
   }
   buildRetroWideHud(960,1920);if(retroWideHudQuad.size()!=6||!retroWideHudTexture)I_Error("Wide HUD background missing");
  }
 }
 settings=saved;players[displayplayer]=player;retroWideHudVisible=false;retroWideHudQuad.clear();
 puts("PASS Retro HUDs: minimal icons, live health/ammo, classic widgets and gap-free 4:3/widescreen/ultrawide art");return 1;
}
#endif
