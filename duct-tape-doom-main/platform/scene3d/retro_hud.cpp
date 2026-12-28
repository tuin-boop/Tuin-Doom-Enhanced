// DOOM Retro small HUD and widescreen status-bar adaptation.
// Original layout: Brad Harding and contributors, GPL-3.0-or-later.
#include "internal.h"
#include "retro_hud.h"
#ifdef DOOM_TEST_DRIVER
#include "../settings_panel.h"
extern "C" {
#include "m_menu.h"
#include "p_local.h"
extern int screenblocks,key_hud;
}
#endif
#include "../../assets/doomretro-hud/embedded.h"
#include "../../assets/helmets/visor.h"
#include "../../assets/helmets/silver.h"
extern "C" int ST_FaceIndex(void);
namespace doom3d {
GpuTextureRef visorFrame,visorReflection;
std::vector<Vertex> visorQuad,reflectionQuad;
namespace {
int loadedHelmet=0;
void loadVisor(int style){
    SDL_Surface *png=SDL_LoadPNG_IO(style==2?SDL_IOFromConstMem(silverPNG,sizeof silverPNG):
                                             SDL_IOFromConstMem(visorPNG,sizeof visorPNG),true);
    if(!png)return;
    SDL_Surface *frame=SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(png);
    if(!frame)return;
    // Keep antialiasing at the silhouette, seal translucent metal interiors.
    for(int y=0;y<frame->h;y++)for(int x=0;x<frame->w;x++){
        auto p=(Uint8*)frame->pixels+y*frame->pitch+4*x;
        if(p[3]>160)p[3]=255;
    }
    // Wear belongs to the lens. Never consume simulation random numbers.
    unsigned seed=471;
    auto randomUnit=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;};
    auto fleck=[&](int x,int y,int opacity){
        if(x<0||x>=frame->w||y<0||y>=frame->h)return;
        auto p=(Uint8*)frame->pixels+y*frame->pitch+4*x;
        if(p[3]==0){p[0]=186;p[1]=212;p[2]=233;p[3]=Uint8(opacity);}
    };
    for(int i=0;i<460;i++){
        float x=randomUnit()*frame->w,y=randomUnit()*frame->h;
        if(std::hypot(x/frame->w-.5f,y/frame->h-.5f)<.17f)continue;
        float a=14+38*randomUnit();
        fleck(int(x),int(y),int(a));
        if(i<110)fleck(int(x)+1,int(y),int(a*.6f));
        if(i>=30)continue;
        float angle=randomUnit()*6.28f,curve=randomUnit()-.5f;
        int length=12+int(95*randomUnit());
        for(int j=1;j<length;j++){
            float t=float(j)/length;
            x+=std::cos(angle+t*curve);y+=std::sin(angle+t*curve);
            fleck(int(x),int(y),int(a*4*t*(1-t)));
        }
    }
    visorFrame=gpuCreateTexture(GpuFormat::RGBA8,frame->w,frame->h,frame->pixels,frame->pitch);
    SDL_DestroySurface(frame);
    loadedHelmet=style;
    if(visorReflection)return;
    // A soft edge tint and two curved glints slide underneath the metal rim.
    constexpr int w=512,h=288;
    std::vector<Uint8> glass(w*h*4);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        float x=2.f*i/w-1,y=2.f*j/h-1;
        float edge=std::min(1.f,x*x+y*y);
        float s=x+.34f*y+.14f*y*y;
        auto glint=[](float d){return std::exp(-d*d);};
        float shine=glint((s+.54f)*10)+.45f*glint((s+.66f)*28)+.75f*glint((s-.66f)*13);
        auto p=glass.data()+4*(j*w+i);
        p[0]=Uint8(60+106*shine);p[1]=Uint8(99+91*shine);p[2]=Uint8(124+90*shine);
        p[3]=Uint8(edge*edge*17+shine*std::sqrt(edge)*(39-22*y));
    }
    visorReflection=gpuCreateTexture(GpuFormat::RGBA8,w,h,glass.data(),4*w);
}
}
// Reuse live ceiling emitters, including their flicker and shot-out state.
static void visorGlints(const Uniforms &camera,float dx,float dy){
    if(surfaceLights.empty()||!settings.emissive||!numsectors||bakeMap.sectors.size()!=size_t(numsectors))return;
    int sector=int(R_PointInSubsector(fixed_t(camera.eye[0]*FRACUNIT),fixed_t(camera.eye[1]*FRACUNIT))->sector-sectors);
    float budget=.24f;
    for(const auto &p:surfaceLights){
        if(p.key[0]!=0||p.facing!=1||p.strength*p.shine<.03f)continue;
        float x=p.x-camera.eye[0],y=p.y-camera.eye[1],z=p.z-camera.eye[2];
        float r2=x*x+y*y;
        if(z<2||z>200||r2>=112*112)continue;
        float len=std::sqrt(r2+z*z);
        float ray[3]={x/len,y/len,z/len};
        float weight=1-r2/(112*112);
        float a=std::min(budget,.16f*weight*weight*std::min(1.f,p.strength*2)*p.shine*std::clamp((200-z)/110,0.f,1.f));
        if(a<.003f||!traceRay(bakeMap,sector,camera.eye[0],camera.eye[1],camera.eye[2],ray,len-.5f,SkyCeiling::open))continue;
        float side=x*camera.right[0]+y*camera.right[1];
        float ahead=x*camera.forward[0]+y*camera.forward[1];
        float cx=dx+.009f*side,cy=dy+.37f+.004f*ahead-.17f*camera.forward[2];
        auto v=[&](float u,float t){
            return Vertex{cx+.42f*(2*u-1),cy+.16f*(1-2*t),0,u,t,-a,MODE_SCREEN,
                .28f+.72f*p.color[0],.28f+.72f*p.color[1],.28f+.72f*p.color[2]};
        };
        quad(reflectionQuad,v(0,0),v(1,0),v(1,1),v(0,1));
        budget-=a;
        if(budget<.003f)break;
    }
}
static void buildVisorAt(const Uniforms &camera,bool visible,uint64_t now){
    static uint64_t last=0;
    static unsigned level=0;
    static float previous[3],dx=0,dy=0;
    visorQuad.clear();reflectionQuad.clear();
    if(!visible){last=0;return;}
    int style=settings.hudHelmet==2?2:1;
    if(!visorFrame||!visorReflection||loadedHelmet!=style)loadVisor(style);
    if(!visorFrame||!visorReflection)return;
    float dt=float(now-last)*1e-9f;
    auto dotPrevious=[&](const float *v){return previous[0]*v[0]+previous[1]*v[1]+previous[2]*v[2];};
    if(!last||level!=r_levelserial||dt>.2f||dotPrevious(camera.forward)<.75f){
        dx=dy=0;
    }else{
        // A damped response to actual view rotation, with no idle oscillation.
        float decay=std::exp(-dt/.085f);
        dx=std::clamp(dx*decay+.055f*dotPrevious(camera.right),-.016f,.016f);
        dy=std::clamp(dy*decay+.085f*dotPrevious(camera.up),-.024f,.024f);
    }
    std::copy_n(camera.forward,3,previous);last=now;level=r_levelserial;
    auto layer=[](std::vector<Vertex> &out,float x,float y,float zoom){
        auto v=[](float x,float y,float u,float t){return Vertex{x,y,0,u,t,1.f,MODE_SCREEN};};
        quad(out,v(x-zoom,y+zoom,0,0),v(x+zoom,y+zoom,1,0),
                 v(x+zoom,y-zoom,1,1),v(x-zoom,y-zoom,0,1));
    };
    layer(reflectionQuad,dx*2+.09f*camera.forward[1],dy*2+.08f*camera.forward[2],1.15f);
    visorGlints(camera,dx,dy);
    layer(visorQuad,dx,dy,1.04f);
}
void buildVisor(const Uniforms &camera,bool visible){
    buildVisorAt(camera,visible,SDL_GetTicksNS());
}
bool retroWideHudVisible=false,retroHudVisible=false;
GpuTextureRef retroHudTexture;
std::vector<Vertex> retroHudQuad;
std::vector<unsigned> retroHudPixels;
GpuTextureRef retroWideHudTexture;
std::vector<Vertex> retroWideHudQuad;
namespace {
struct HudMotion {int style;float alpha,drop;};
struct HudChange {
    int from=3,to=3,player=0;unsigned level=0;
    uint64_t start=0;float alpha=1;bool active=false;
} hudChange;
HudMotion hudMotion{3,1,0};
HudMotion sampleHudChange(uint64_t now){
    if(!hudChange.active)return {settings.hudStyle,1,0};
    if(hudChange.level!=r_levelserial||hudChange.player!=displayplayer||now<hudChange.start){
        hudChange.active=false;return {settings.hudStyle,1,0};
    }
    float elapsed=(now-hudChange.start)/1e9f;
    float out=hudChange.from==hudChange.to?0:.12f*hudChange.alpha;
    if(elapsed<out){
        float t=elapsed/out,e=t*t*(3-2*t),alpha=hudChange.alpha*(1-e);
        return {hudChange.from,alpha,36*(1-alpha)};
    }
    float t=std::clamp((elapsed-out)/.22f,0.f,1.f);
    float e=1-(1-t)*(1-t)*(1-t);
    float alpha=hudChange.from==hudChange.to?hudChange.alpha+(1-hudChange.alpha)*e:e;
    if(t>=1)hudChange.active=false;
    return {hudChange.to,alpha,36*(1-alpha)};
}
struct HealthShake {
    unsigned level=~0u;int player=-1,tick=-1,damage=0,health=0,armor=0;
    double start=-1,lastTime=-1;
} healthShake;
#ifdef DOOM_TEST_DRIVER
double testHealthShakeClock=-1;
#endif
double healthShakeClock(){
#ifdef DOOM_TEST_DRIVER
    if(testHealthShakeClock>=0)return testHealthShakeClock;
#endif
    return SDL_GetTicksNS()*1e-9;
}
std::array<float,2> sampleHealthShake(double now){
    const auto &p=players[displayplayer];
    bool reset=healthShake.level!=r_levelserial||healthShake.player!=displayplayer||
        leveltime<healthShake.tick||now<healthShake.lastTime;
    bool hit=!reset&&(p.damagecount>healthShake.damage||
        (p.damagecount>0&&(p.health<healthShake.health||p.armorpoints<healthShake.armor)));
    if(reset)healthShake.start=-1;
    if(hit)healthShake.start=now;
    healthShake.level=r_levelserial;healthShake.player=displayplayer;healthShake.tick=leveltime;
    healthShake.damage=p.damagecount;healthShake.health=p.health;healthShake.armor=p.armorpoints;healthShake.lastTime=now;
    float age=float(now-healthShake.start);
    if(healthShake.start<0||age<0||age>=.38f||paused||menuactive)return {0,0};
    float fade=1-age/.38f;
    // Start with a visible kick; the face and percentage share this offset.
    return {std::cos(age*55.f)*1.75f*fade,std::sin(age*73.f-.8f)*fade};
}
struct HudArt {
    std::vector<unsigned> &out;
    const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    const Image *image(const std::string &name){int lump=W_CheckNumForName((char*)name.c_str());return lump<0?nullptr:&lumpImage(lump,false);}
    float width(const std::string &name,float scale){auto p=image(name);return p?p->width*scale:0;}
    void patch(const std::string &name,float x,float y,float scale=1,unsigned opacity=255){
        auto p=image(name);if(!p||p->pixels.empty())return;
        const float pixelScale=scale*2;int ox=int(std::lround(x*2)),oy=int(std::lround(y*2));
        int w=std::max(1,int(std::lround(p->width*pixelScale))),h=std::max(1,int(std::lround(p->height*pixelScale)));
        for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx){int dx=ox+xx,dy=oy+yy;if(dx<0||dy<0||dx>=640||dy>=400)continue;
            int sx=std::min(p->width-1,int(xx/pixelScale)),sy=std::min(p->height-1,int(yy/pixelScale));size_t at=(size_t(sy)*p->width+sx)*2;
            unsigned alpha=p->pixels[at+1]*opacity/255;if(!alpha)continue;const byte *rgb=pal+p->pixels[at]*3;
            out[dy*640+dx]=(alpha<<24)|(unsigned(gammatable[usegamma][rgb[0]])<<16)|(unsigned(gammatable[usegamma][rgb[1]])<<8)|gammatable[usegamma][rgb[2]];
        }
    }
    void number(int value,float x,float y,float scale=1,bool centered=false,bool small=false,bool percent=false,unsigned opacity=255){
        std::string text=std::to_string(std::clamp(value,-99,999));std::vector<std::string> glyphs;float total=0;
        for(char c:text){auto name=c=='-'?std::string("STTMINUS"):(small?"STYSNUM":"STTNUM")+std::string(1,c);glyphs.push_back(name);total+=width(name,scale);}
        if(percent){glyphs.push_back("STTPRCNT");total+=width("STTPRCNT",scale);}
        x-=centered?total/2:total;
        for(const auto &name:glyphs){patch(name,x,y,scale,opacity);x+=width(name,scale);}
    }
    void centered(const std::string &name,float center,float bottom,float scale,unsigned opacity=255){
        auto p=image(name);if(p)patch(name,center-width(name,scale)/2,bottom-p->height*scale,scale,opacity);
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
void beginRetroHudChange(int from,int to){
    uint64_t now=SDL_GetTicksNS();
    HudMotion current=hudChange.active?sampleHudChange(now):HudMotion{from,1,0};
    hudChange={current.style,to,displayplayer,r_levelserial,now,current.alpha,true};
    if(current.style==to&&current.alpha>=1)hudChange.active=false;
    hudMotion=current;
}
float retroHudStatusHeight(){
    return retroWideHudVisible&&(hudMotion.style==4||hudMotion.style==5)?std::max(0.f,32-hudMotion.drop):0.f;
}
// Classic-width bar overlays the full scene. Keep weapon clearance above the
// bar, while allowing real world pixels to fill the exposed side margins.
float retroHudWorldStatusHeight(){
    return hudMotion.style==5?0.f:retroHudStatusHeight();
}
void drawRetroHud(){
    hudMotion=sampleHudChange(SDL_GetTicksNS());
    retroWideHudVisible=false;
    retroHudPixels.assign(640*400,0);retroHudVisible=true;
    HudArt art{retroHudPixels};auto &p=players[displayplayer];int ammo=weaponinfo[p.readyweapon].ammo;
    auto shake=sampleHealthShake(healthShakeClock());
    if(hudMotion.style==3){
        // DOOM Retro's small HUD: live face/health on the left, armor beside
        // it, keys and the selected ammo icon/count on the right, no panels.
        art.centered(faceName(),26.5f+shake[0],183+shake[1],.5f,204);
        art.number(std::max(0,p.health),26.5f+shake[0],184.5f+shake[1],.5f,true,false,true,230);
        if(p.armorpoints>0){
            art.centered(p.armortype==2?"ARM2A0":"ARM1A0",61,183,.5f,204);
            art.number(p.armorpoints,61,184.5f,.5f,true,false,true,230);
        }
        if(ammo>=0&&ammo<NUMAMMO){const char *icons[]={"CLIPA0","SHELA0","CELLA0","ROCKA0"};
            art.centered(icons[ammo],293.5f,183,.5f,204);art.number(p.ammo[ammo],293.5f,184.5f,.5f,true,false,false,230);}
        float x=276;for(int key=NUMCARDS-1;key>=0;--key)if(p.cards[key]){auto name="STKEYS"+std::to_string(key);x-=art.width(name,.5f)+2.5f;art.patch(name,x,184.5f,.5f,204);}
        return;
    }
    if(hudMotion.style!=4&&hudMotion.style!=5)return;retroWideHudVisible=true;
    // The third style uses the IWAD's original 320-wide bar, without extended
    // artwork or stretching its widgets to the screen edges.
    if(hudMotion.style==5)art.patch("STBAR",0,168);
    // Classic Doom widget positions, over DOOM Retro's wider original art.
    if(ammo>=0&&ammo<NUMAMMO)art.number(p.ammo[ammo],44,171);
    art.number(std::max(0,p.health),90,171);art.patch("STTPRCNT",90,171);
    art.number(std::max(0,p.armorpoints),221,171);art.patch("STTPRCNT",221,171);
    const auto face=art.image(faceName());
    if(face)art.patch(faceName(),143-face->left,168-face->top);
    if(!deathmatch){art.patch("STARMS",104,168);
        for(int slot=2;slot<=7;++slot){bool owned=p.weaponowned[slot-1];if(slot==3)owned=owned||p.weaponowned[wp_supershotgun];
            art.patch(std::string(owned?"STYSNUM":"STGNUM")+std::to_string(slot),111+((slot-2)%3)*12,172+((slot-2)/3)*10);}
    }else{int frags=0;for(int i=0;i<MAXPLAYERS;++i)if(playeringame[i])frags+=i==displayplayer?-p.frags[i]:p.frags[i];art.number(frags,138,171);}
    for(int color=0;color<3;++color){int key=p.cards[color+3]?color+3:p.cards[color]?color:-1;
        if(key>=0){auto name="STKEYS"+std::to_string(key);auto icon=art.image(name);
            // The recessed slots share a centre; cards are shorter than skulls.
            if(icon)art.patch(name,241.5f-icon->width*.5f,174.5f+color*10-icon->height*.5f);}}
    const int types[]={am_clip,am_shell,am_misl,am_cell};
    for(int row=0;row<4;++row){art.number(p.ammo[types[row]],288,173+row*6,1,false,true);art.number(p.maxammo[types[row]],314,173+row*6,1,false,true);}
}
void buildRetroWideHud(float uiWidth,int screenWidth){
    retroWideHudQuad.clear();retroHudQuad.clear();
    if(retroHudVisible){
        static std::vector<unsigned> previous;
        if(!retroHudTexture||previous!=retroHudPixels){
            std::vector<unsigned> rgba=retroHudPixels;
            for(auto &c:rgba)c=(c&0xff00ff00)|((c&255)<<16)|((c>>16)&255);
            if(!retroHudTexture)retroHudTexture=gpuCreateTexture(GpuFormat::RGBA8,640,400,rgba.data(),640*4);
            else gpuUpdateTexture(retroHudTexture,GpuFormat::RGBA8,{{0,0,640,400}},rgba.data(),640*4);
            previous=retroHudPixels;
        }
        const float edges[]={0,136,202,320};const float uiX=(screenWidth-uiWidth)/2;
        auto v=[](float x,float y,float u,float t){return Vertex{x,y-hudMotion.drop/100,0,u,t,hudMotion.alpha,MODE_SCREEN};};
        for(int group=0;group<3;++group){
            float shift=(hudMotion.style==4||hudMotion.style==5)?0:group==0?-uiX:group==2?uiX:0;
            float left=2*(uiX+shift+edges[group]*uiWidth/320)/screenWidth-1;
            float right=2*(uiX+shift+edges[group+1]*uiWidth/320)/screenWidth-1;
            quad(retroHudQuad,v(left,1,edges[group]/320,0),v(right,1,edges[group+1]/320,0),v(right,-1,edges[group+1]/320,1),v(left,-1,edges[group]/320,1));
        }
    }
    if(!retroWideHudVisible||hudMotion.style==5)return;
    int width=std::max(320,int(std::ceil(screenWidth*320.f/std::max(1.f,uiWidth))));
    static int oldWidth=0,oldGamma=-1;
    if(!retroWideHudTexture||oldWidth!=width||oldGamma!=usegamma){auto pixels=widePixels(width);
        retroWideHudTexture=gpuCreateTexture(GpuFormat::RGBA8,width,32,pixels.data(),width*4);oldWidth=width;oldGamma=usegamma;}
    auto v=[](float x,float y,float u,float t){return Vertex{x,y-hudMotion.drop/100,0,u,t,hudMotion.alpha,MODE_SCREEN};};
    quad(retroWideHudQuad,v(-1,-.68f,0,0),v(1,-.68f,1,0),v(1,-1,1,1),v(-1,-1,0,1));
}
}

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestRetroHUD(){
 using namespace doom3d;
 auto saved=settings;auto player=players[displayplayer];auto &p=players[displayplayer];
 Settings legacy;
 if(legacy.hudHelmet||legacy.voxelBody)I_Error("Experimental first-person options must start off");
 readOption(legacy,"hud_helmet",2);readOption(legacy,"hud_style",2);finishReading(legacy);
 if(legacy.hudHelmet!=2)I_Error("Helmet setting did not load");
 {
 Uniforms look{};
 look.forward[0]=1;look.right[1]=-1;look.up[2]=1;
 buildVisorAt(look,false,0);
 buildVisorAt(look,true,1000000000);
 if(visorQuad.size()!=6||reflectionQuad.size()<6)I_Error("Visor layers missing");
 float rest=visorQuad.front().x;
 look.forward[0]=std::cos(.2f);look.forward[1]=-std::sin(.2f);
 look.right[0]=look.forward[1];look.right[1]=-look.forward[0];
 buildVisorAt(look,true,1016000000);
 float offset=visorQuad.front().x-rest;
 if(offset>=0||offset<-.0161f)I_Error("Visor did not trail turn");
 buildVisorAt(look,true,1116000000);
 float settled=visorQuad.front().x-rest;
 if(settled>=0||std::abs(settled)>.4f*std::abs(offset))I_Error("Visor failed to settle");
 buildVisorAt(look,false,1116000000);
 if(!visorQuad.empty()||!reflectionQuad.empty())I_Error("Disabled visor still visible");
 buildVisorAt(look,true,1132000000);
 if(visorQuad.front().x!=rest)I_Error("Visor retained stale movement");
 buildVisorAt(look,false,1132000000);
 // Place the eye beneath a live ceiling sample, then extinguish it.
 auto savedLights=surfaceLights;
 for(const auto &lamp:savedLights){
    if(lamp.key[0]||lamp.facing!=1||lamp.strength*lamp.shine<.03f)continue;
    look.eye[0]=lamp.x;look.eye[1]=lamp.y;look.eye[2]=lamp.z-24;
    surfaceLights={lamp};
    visorGlints(look,0,0);
    if(reflectionQuad.empty())continue;
    if(reflectionQuad.size()!=6||reflectionQuad.front().light>=0)I_Error("Visor glint missing");
    reflectionQuad.clear();surfaceLights.front().shine=0;
    visorGlints(look,0,0);
    if(!reflectionQuad.empty())I_Error("Extinguished lamp reflected on visor");
    fprintf(stderr,"PASS visor ceiling reflection and lamp shutoff\n");
    break;
 }
 surfaceLights=std::move(savedLights);
 }
 if(legacy.hudStyle!=3)I_Error("Old HUD setting did not migrate to minimal");
 bool catalogue=false;
 for(auto &tab:optionTabs(legacy))for(auto &section:tab.sections)for(auto &option:section.options){
  if(!strcmp(option.key,"hud_style")){catalogue=true;if(option.values!=std::vector<int>{3,4,5})I_Error("Three HUD choices are missing from menu");}
  if(!strcmp(option.key,"hud_face")||!strcmp(option.key,"hud_scale")||!strcmp(option.key,"hud_layout"))I_Error("Unused old HUD controls remain in menu");
 }
 if(!catalogue)I_Error("HUD style option missing");
 auto wasMenu=menuactive,wasMap=automapactive;menuactive=automapactive=false;
 settings.accelerated=1;settings.hudStyle=3;int oldBlocks=screenblocks;
 for(int key:{key_hud,key_hud,key_hud,key_hud,key_hud,key_hud}){
  int before=settings.hudStyle;event_t event={ev_keydown,key,0,0};
  if(!M_Responder(&event)||settings.hudStyle==(before)||screenblocks!=oldBlocks)I_Error("HUD hotkey did not toggle without resizing view");
 }
 if(settings.hudStyle!=3)I_Error("HUD hotkey cycle lost selection");
 for(int key:{KEY_MINUS,KEY_EQUALS}){event_t e={ev_keydown,key,0,0};M_Responder(&e);if(settings.hudStyle!=3||screenblocks!=oldBlocks)I_Error("Old HUD key still changes view");}
 int oldKey=key_hud;key_hud='j';
 event_t old={ev_keydown,oldKey,0,0};M_Responder(&old);if(settings.hudStyle!=3)I_Error("Old HUD binding still active");
 for(int i=0;i<3;++i){int before=settings.hudStyle;event_t e={ev_keydown,'j',0,0};M_Responder(&e);if(settings.hudStyle==before)I_Error("Remapped HUD key ignored");}
 key_hud=oldKey;
 // Sample the transition with a synthetic clock: no timing-sensitive sleeps.
 const uint64_t base=1000000000ULL;
 for(int from:{3,4,5}){
  int to=from==5?3:from+1;
  hudChange={from,to,displayplayer,r_levelserial,base,1,true};
  auto initial=sampleHudChange(base),out=sampleHudChange(base+60000000),in=sampleHudChange(base+230000000),done=sampleHudChange(base+400000000);
  if(initial.style!=from||initial.alpha!=1||initial.drop!=0||out.style!=from||std::abs(out.alpha-.5f)>.001f||in.style!=to||in.alpha<=.5f||done.style!=to||done.alpha!=1||done.drop!=0||hudChange.active)I_Error("HUD slide/fade transition failed");
 }
 hudChange={3,3,displayplayer,r_levelserial,base,.4f,true};
 if(std::abs(sampleHudChange(base).alpha-.4f)>.001f||sampleHudChange(base+110000000).alpha<=.4f)I_Error("HUD reversal did not preserve opacity");
 hudChange.active=false;hudMotion={settings.hudStyle,1,0};
 menuactive=wasMenu;automapactive=wasMap;

 p.damagecount=0;healthShake={};p.health=87;p.armorpoints=63;p.armortype=2;p.readyweapon=wp_pistol;p.ammo[am_clip]=123;
 auto count=[](const std::vector<unsigned>&v,int x,int y,int w,int h){int n=0;for(int yy=y*2;yy<(y+h)*2;++yy)for(int xx=x*2;xx<(x+w)*2;++xx)n+=v[yy*640+xx]!=0;return n;};
 for(int style:{3,4,5}){
  settings.hudStyle=style;retroWideHudVisible=false;drawRetroHud();auto before=retroHudPixels;
  if(retroWideHudVisible!=(style==4||style==5))I_Error("Retro HUD status-bar visibility mismatch");
  if(!count(before,0,160,100,40)||!count(before,235,168,85,32))I_Error("Retro HUD missing health/ammo art");
  p.health=12;p.ammo[am_clip]=7;drawRetroHud();
  if(before==retroHudPixels)I_Error("Retro HUD health/ammo did not update");
  p.health=87;p.ammo[am_clip]=123;
  if(style==3){
   if(count(before,100,160,135,40))I_Error("Minimal HUD unexpectedly covers centre");
   // At half logical size each original face texel must survive unchanged.
   drawRetroHud();HudArt art{retroHudPixels};auto face=art.image(faceName());
   int x=int((26.5f-face->width*.25f)*2),y=366-face->height;
   const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
   for(int yy=0;yy<face->height;++yy)for(int xx=0;xx<face->width;++xx){size_t i=(yy*face->width+xx)*2;
    if(!face->pixels[i+1])continue;auto rgb=pal+face->pixels[i]*3;
    unsigned wanted=(unsigned(face->pixels[i+1]*204/255)<<24)|(unsigned(gammatable[usegamma][rgb[0]])<<16)|(unsigned(gammatable[usegamma][rgb[1]])<<8)|gammatable[usegamma][rgb[2]];
    if(retroHudPixels[(y+yy)*640+x+xx]!=wanted)I_Error("Minimal HUD discarded source face texels");
   }
   p.armorpoints=0;drawRetroHud();if(count(retroHudPixels,47,160,28,40))I_Error("Zero armour should be hidden");p.armorpoints=63;
  }
  if(style==5){
   drawRetroHud();HudArt art{retroHudPixels};auto bar=art.image("STBAR");
   if(!bar||bar->width!=320||bar->height!=32)I_Error("Classic HUD did not load original IWAD bar");
   if(!count(retroHudPixels,0,168,320,32)||count(retroHudPixels,0,0,320,168))I_Error("Classic HUD escaped status area");
   auto pixels=retroHudPixels;std::vector<unsigned> original(640*400);HudArt baseArt{original};baseArt.patch("STBAR",0,168);
   for(int y=168;y<171;++y)for(int x=0;x<8;++x)if(pixels[(y*2)*640+x*2]!=original[(y*2)*640+x*2])I_Error("Classic bar source pixels changed");
   for(int width:{640,1280,2560}){
    float uiWidth=width*.75f;buildRetroWideHud(uiWidth,width);
    if(!retroWideHudQuad.empty()||retroHudQuad.size()!=18||std::abs(retroHudStatusHeight()-32)>.001f||retroHudWorldStatusHeight()!=0)I_Error("Classic HUD acquired a widescreen extension");
    if(std::abs(retroHudQuad.front().x+.75f)>.001f||std::abs(retroHudQuad[13].x-.75f)>.001f)I_Error("Classic bar did not remain centered at its original proportions");
   }
   Settings parsed;readOption(parsed,"hud_style",5);finishReading(parsed);if(parsed.hudStyle!=5)I_Error("Classic HUD selection did not load");
  }
  if(style==4){
   drawRetroHud();HudArt art{retroHudPixels};auto face=art.image(faceName());
   const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
   for(int yy=0;yy<face->height;++yy)for(int xx=0;xx<face->width;++xx){size_t i=(yy*face->width+xx)*2;
    if(!face->pixels[i+1])continue;auto rgb=pal+face->pixels[i]*3;
    unsigned wanted=(unsigned(face->pixels[i+1])<<24)|(unsigned(gammatable[usegamma][rgb[0]])<<16)|(unsigned(gammatable[usegamma][rgb[1]])<<8)|gammatable[usegamma][rgb[2]];
    for(int y=0;y<2;++y)for(int x=0;x<2;++x)
     if(retroHudPixels[((168-face->top+yy)*2+y)*640+(143-face->left+xx)*2+x]!=wanted)I_Error("Full HUD face offsets are wrong");
   }
   for(int width:{320,427,576,854}){auto pixels=widePixels(width);if(pixels.size()!=size_t(width)*32*4)I_Error("Wrong wide HUD dimensions");
    for(size_t i=3;i<pixels.size();i+=4)if(pixels[i]!=255)I_Error("Wide HUD has gaps");
    for(int y=0;y<32;++y)for(int x=0;x<320;++x)for(int c=0;c<3;++c)
     if(pixels[(size_t(y)*width+x+(width-320)/2)*4+c]!=gammatable[usegamma][wideSource[(y*576+x+128)*4+c]])I_Error("Wide HUD centre artwork shifted");
   }
   for(int kind:{0,3}){
    for(int key=0;key<NUMCARDS;++key)p.cards[key]=key>=kind&&key<kind+3;
    drawRetroHud();
    // Opaque key bounds must have equal margins inside the actual art slots.
    for(int color=0;color<3;++color){
     int minX=640,maxX=-1,minY=400,maxY=-1;
     for(int y=342+color*20;y<356+color*20;++y)for(int x=474;x<492;++x)if(retroHudPixels[y*640+x]>>24){
      minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);
     }
     if(maxX<0||minX+maxX!=965||minY+maxY!=697+color*40)I_Error("Full HUD card/skull is not centered in its slot");
    }
   }
   buildRetroWideHud(960,1920);if(retroWideHudQuad.size()!=6||retroHudQuad.size()!=18||!retroWideHudTexture)I_Error("Wide HUD layers missing");
  }
 }
 // Synthetic render times exercise the motion without sleeps or gameplay RNG.
 healthShake={};p.damagecount=0;sampleHealthShake(10);
 p.damagecount=10;p.health-=10;sampleHealthShake(10);
 auto kick=sampleHealthShake(10.03f);
 if(std::abs(kick[0])<.1f||std::abs(kick[0])>1.75f||std::abs(kick[1])>1.f)I_Error("Minimal health shake must be subtle and visible");
 p.damagecount=9;sampleHealthShake(10.06f);
 if(healthShake.start!=10)I_Error("Damage fade retriggered HUD shake");
 p.damagecount=15;sampleHealthShake(10.08f);
 if(std::abs(healthShake.start-10.08)>.00001)I_Error("Repeated damage did not refresh HUD shake");
 auto settled=sampleHealthShake(10.5);
 if(settled[0]||settled[1])I_Error("Health shake did not settle");
 auto rewound=sampleHealthShake(10.02f);
 if(rewound[0]||rewound[1])I_Error("Rewind retained stale HUD shake");
 // Verify rendered movement after actual damage, including a retreating
 // interpolation fraction at a tick boundary. Gameplay time is not a UI clock.
 auto body=*p.mo;float oldFraction=renderFraction;
 p.health=p.mo->health=100;p.armorpoints=0;p.damagecount=0;
 p.cheats&=~CF_GODMODE;p.powers[pw_invulnerability]=0;
 settings.hudStyle=3;healthShake={};testHealthShakeClock=100;renderFraction=.9f;drawRetroHud();
 P_DamageMobj(p.mo,nullptr,nullptr,10);
 if(p.health>=100)I_Error("HUD damage fixture did not damage player");
 drawRetroHud();
 if(healthShake.start!=100)I_Error("Real damage did not start HUD shake");
 auto moving=healthShake;
 healthShake.start=-1;drawRetroHud();auto resting=retroHudPixels;
 healthShake=moving;testHealthShakeClock=100.07;renderFraction=.1f;drawRetroHud();
 if(healthShake.start!=100)I_Error("Interpolation reset the damage shake");
 auto offset=sampleHealthShake(100.07);int dx=int(std::lround(offset[0]*2)),dy=int(std::lround(offset[1]*2));
 if(std::abs(dx)<2)I_Error("Damage shake is lost to pixel rounding");
 int facePixels=0,numberPixels=0;
 for(int y=310;y<397;++y)for(int x=2;x<90;++x)if(resting[y*640+x]>>24){
  if(retroHudPixels[(y+dy)*640+x+dx]!=resting[y*640+x])I_Error("Health face and percentage did not move together");
  if(y<368)++facePixels;else ++numberPixels;
 }
 if(!facePixels||!numberPixels)I_Error("Damage shake fixture missed face or percentage");
 for(int y=0;y<400;++y)for(int x=94;x<640;++x)if(retroHudPixels[y*640+x]!=resting[y*640+x])I_Error("Health shake moved another widget");
 testHealthShakeClock=100.5;drawRetroHud();
 if(retroHudPixels!=resting)I_Error("Rendered damage shake did not settle");
 testHealthShakeClock=-1;renderFraction=oldFraction;*p.mo=body;
 healthShake={};p=player;
 hudMotion={4,.5f,18};retroHudVisible=retroWideHudVisible=true;
 buildRetroWideHud(320,1280);
 if(retroHudQuad.empty()||retroWideHudQuad.empty()||std::abs(retroHudQuad[0].y-.82f)>.001f||retroHudQuad[0].light!=.5f||retroWideHudQuad[0].light!=.5f||std::abs(retroHudStatusHeight()-14)>.001f)I_Error("HUD animation did not transform both layers together");
 if(std::abs(retroHudWorldStatusHeight()-14)>.001f)I_Error("Widescreen status bar lost its reserved world space");
 hudChange.active=false;hudMotion={saved.hudStyle,1,0};
 settings=saved;settingsChanged();players[displayplayer]=player;retroWideHudVisible=retroHudVisible=false;retroWideHudQuad.clear();retroHudQuad.clear();
 puts("PASS Retro HUDs: single-key HUD toggle, slide/fade animation, smooth reversal, remapping, old +/- disabled, old-HUD migration, three styles including centered original IWAD status bar, source-resolution face, subtle damage shake and rewind reset, centered card/skull keys, zero-armour hiding, live percentages/ammo, offset face and 4:3/widescreen/ultrawide art");return 1;
}
#endif
