// Supplied indexed 3D geometry, rendered into a bounded menu-only image.
#include "../assets/menu-head/embedded.h"
namespace {
struct HeadPoint {float x,y,z,u,sx,sy,invW;};
static std::vector<unsigned> headTexture,headFrame,headRaster;
static std::vector<float> headDepth;
static int headTextureWidth=0;
static uint64_t headFrameTime=0;
static unsigned headRandom=0x7475696eu;
static unsigned headRand(){headRandom^=headRandom<<13;headRandom^=headRandom>>17;headRandom^=headRandom<<5;return headRandom;}
#ifdef DOOM_TEST_DRIVER
static double headTestTime=-1;
#endif
double menuHeadSeconds(){
#ifdef DOOM_TEST_DRIVER
    if(headTestTime>=0)return headTestTime;
#endif
    return SDL_GetTicksNS()*1e-9;
}
void prepareMenuHead(bool playful,bool roaming=false){
    if(headTexture.empty()){
        headRandom^=unsigned(SDL_GetTicksNS());
        auto png=SDL_LoadPNG_IO(SDL_IOFromConstMem(menuHeadPNG,sizeof(menuHeadPNG)),true);
        auto rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;if(png)SDL_DestroySurface(png);
        if(!rgba)return;headTextureWidth=rgba->w;headTexture.resize(rgba->w);
        for(int x=0;x<rgba->w;++x){auto c=(const byte*)rgba->pixels+x*4;headTexture[x]=0xff000000u|(unsigned(c[0])<<16)|(unsigned(c[1])<<8)|c[2];}
        SDL_DestroySurface(rgba);
    }
    headFrameTime=SDL_GetTicksNS();double t=menuHeadSeconds();
    // Pose follows the render clock, not the 35-Hz simulation or a 15-fps cache.
    float dance=playful?1.f:.35f;
    static uint64_t lastDance=~uint64_t(0);static int move=0;uint64_t cycle=uint64_t(t/9);
    if(lastDance!=cycle){move=int(headRand()%4);lastDance=cycle;}
    float beat=float(t-std::floor(t/9)*9);
    float envelope=beat<3?std::sin(float(doomPi)*beat/3):0,active=envelope*envelope;
    float yaw=.12f*std::sin(t*.6)+dance*active*(move==0?.55f*std::sin(t*4):move==3?.8f:0);
    float pitch=.06f*std::sin(t*.8)+dance*active*(move==1?.3f*std::sin(t*6):0);
    float roll=dance*active*(move==2?.25f*std::sin(t*5):0);
    float bounce=0,stretch=1;
    if(roaming){
        yaw+=.3f*std::cos(t*.24);pitch+=.1f*std::cos(t*.19+1.4);roll+=.12f*std::sin(t*.19);
        static uint64_t lastFlightDance=~uint64_t(0);static int flightMove=-1;static float direction=1;
        uint64_t flightCycle=uint64_t(t/7);
        if(flightCycle!=lastFlightDance){int next=int(headRand()%10);if(next==flightMove)next=(next+1)%10;flightMove=next;direction=headRand()&1?1.f:-1.f;lastFlightDance=flightCycle;}
        float beat=float(t-std::floor(t/7)*7),p=std::clamp(beat/4.5f,0.f,1.f);
        float turn=p*p*(3-2*p),envelope=std::sin(doomPi*p),dance=envelope*envelope;
        switch(flightMove){
        case 0:yaw+=direction*2*doomPi*turn;break; // Look all the way around.
        case 1:roll+=direction*2*doomPi*turn;break; // Barrel roll.
        case 2:pitch+=direction*2*doomPi*turn;break; // Somersault.
        case 3:yaw+=direction*4*doomPi*turn;roll+=dance*.35f;break;
        case 4:roll+=dance*.5f*std::sin(beat*7);bounce=dance*std::sin(beat*9)*5;break;
        case 5:pitch+=dance*.5f*std::sin(beat*8);yaw+=dance*.25f*std::sin(beat*4);break;
        case 6:yaw+=dance*.8f*std::sin(beat*4);pitch+=dance*.3f*std::sin(beat*8);break;
        case 7:roll+=direction*2*doomPi*turn;yaw+=dance*.6f*std::sin(beat*5);break;
        case 8:bounce=dance*std::sin(beat*10)*7;stretch=1+dance*.07f*std::sin(beat*10);pitch+=dance*.2f;break;
        case 9:yaw+=direction*doomPi*dance;roll+=dance*.4f*std::sin(beat*6);break;
        }
    }
    float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),cr=std::cos(roll),sr=std::sin(roll);
    constexpr int raster=512,output=256;constexpr float supersample=raster/128.f;
    // Another 15% smaller than the previously reduced head. Translation is
    // subpixel inside the image, so floating never jumps whole menu pixels.
    float centerX=64+(playful&&!roaming?float(std::sin(t*.35))*12:0);
    float centerY=64+(playful&&!roaming?float(std::sin(t*.28))*18:0)+dance*active*std::sin(float(t*6))*2+bounce;
    std::vector<HeadPoint> points;points.reserve(std::size(menuHeadVertices));
    for(auto v:menuHeadVertices){float x=v.x*cy+v.z*sy,z=-v.x*sy+v.z*cy,y=v.y*cp-z*sp;z=v.y*sp+z*cp;
        float xx=x*cr-y*sr;y=(x*sr+y*cr)*stretch;x=xx/stretch;float inv=1/(4-z);
        points.push_back({x,y,z,v.u,(centerX+x*76.16f*inv)*supersample,(centerY-y*76.16f*inv)*supersample,inv});}
    headRaster.assign(raster*raster,0);headDepth.assign(raster*raster,-1e9f);
    for(size_t i=0;i<std::size(menuHeadIndices);i+=3){auto a=points[menuHeadIndices[i]],b=points[menuHeadIndices[i+1]],c=points[menuHeadIndices[i+2]];
        float area=(b.sx-a.sx)*(c.sy-a.sy)-(b.sy-a.sy)*(c.sx-a.sx);if(std::abs(area)<.001f)continue;
        float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
        float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,len=std::sqrt(nx*nx+ny*ny+nz*nz);
        float key=std::max(0.f,(nx*.3f+ny*.4f+nz*.85f)/std::max(.00001f,len));
        float fillLight=std::max(0.f,(-nx*.7f+ny*.2f+nz*.5f)/std::max(.00001f,len));
        float light=std::min(1.f,.56f+.34f*key+.1f*fillLight);
        int x0=std::max(0,int(std::floor(std::min({a.sx,b.sx,c.sx})))),x1=std::min(raster-1,int(std::ceil(std::max({a.sx,b.sx,c.sx}))));
        int y0=std::max(0,int(std::floor(std::min({a.sy,b.sy,c.sy})))),y1=std::min(raster-1,int(std::ceil(std::max({a.sy,b.sy,c.sy}))));
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){float px=x+.5f,py=y+.5f;
            float wa=((b.sx-px)*(c.sy-py)-(b.sy-py)*(c.sx-px))/area;
            float wb=((c.sx-px)*(a.sy-py)-(c.sy-py)*(a.sx-px))/area,wc=1-wa-wb;
            if(wa<-.00001f||wb<-.00001f||wc<-.00001f)continue;
            float inv=wa*a.invW+wb*b.invW+wc*c.invW;int at=y*raster+x;if(inv<headDepth[at])continue;headDepth[at]=inv;
            float u=(wa*a.u*a.invW+wb*b.u*b.invW+wc*c.u*c.invW)/inv;
            auto color=headTexture[std::clamp(int(u*headTextureWidth),0,headTextureWidth-1)];
            headRaster[at]=shaded(color,int(light*255));
        }
    }
    // Resolve four coverage samples into the dedicated high-resolution layer.
    // The head is never flattened into the low-resolution font/menu image.
    headFrame.assign(output*output,0);
    for(int y=0;y<output;++y)for(int x=0;x<output;++x){unsigned red=0,green=0,blue=0,count=0;
        for(int yy=0;yy<2;++yy)for(int xx=0;xx<2;++xx){auto c=headRaster[(y*2+yy)*raster+x*2+xx];
            if(c>>24){red+=c>>16&255;green+=c>>8&255;blue+=c&255;++count;}}
        if(count)headFrame[y*output+x]=((count*255+2)/4)<<24|(red/count)<<16|(green/count)<<8|blue/count;
    }
    auto edge=headFrame;
    for(int y=1;y<output-1;++y)for(int x=1;x<output-1;++x){int at=y*output+x;if(edge[at]>>24)continue;
        for(int offset:{-1,1,-output,output})if(edge[at+offset]>>24){headFrame[at]=edge[at+offset]&0xffffff;break;}}
}
const char *headTips[]={
 "H cycles all three HUD styles.","Tap your flashlight key for the handheld light.","Hold the flashlight key for headlamp mode.",
 "The headlamp leaves your weapon available.","Pick a weapon to put away the handheld flashlight.","Classic HUD keeps the game visible beside its bar.",
 "Retro rendering is optional. Your HUD stays crisp.","Fine pixels give a gentler retro look.","Standard restores the usual Tuin Engine look.",
 "Advanced options holds every detailed setting.","Explosive 2.0 enables real terrain destruction.","Classic uses simpler effects and Doom-sized pixels.",
 "Presets keep your key bindings.","Escape applies your menu changes.","F10 discards your menu changes.",
 "Rebind actions in Main menu, Controls.","Hiding the FPS counter is in Advanced, Display.","Cosmetic craters do not change collision.",
 "Real destruction replaces cosmetic impact dents.","Rockets can mark ground near an actor hit.","Fireballs mark surfaces they hit directly.",
 "Door breach settings are separate from destruction.","Try less MSAA if you need more performance.","Lower render resolution can reduce GPU work.",
 "Lighting and sound have their own Advanced tabs.","Indoor smoke builds up when you keep firing.","Barrels can fill a room with smoke.",
 "Check your corners. I only have a head.","Remember to save before a risky fight.","I would lend a hand, but... you know.",
 "A little strafe can save a lot of health.","Keep moving when the rockets start flying.","The best armour is sometimes a nearby wall.",
 "Save a rocket for that suspicious barrel.","Blue health potions cast a small blue glow.","Armour bonuses give off a green light.",
 "The weapon wheel binding is listed in Controls.","Time slow starts disabled. Enable it if wanted.","Secret walls may have a heavy opening animation.",
 "Use Advanced search to find a setting by name.","The minimal HUD shakes slightly when you take damage.","Your IWAD supplies the classic status-bar artwork.",
 "Voxel models can be changed in Advanced options.","Explosive 2.0 keeps your door-breach preferences.","Try Classic, then Standard to compare.",
 "No need to tweak everything. Start with a preset.","Use the startup guide for feature explanations.","I promise this dance is purely tactical."
};
void drawHeadTip(){
    static uint64_t last=0;static int tip=-1;uint64_t now=SDL_GetTicksNS();
    if(tip<0||now-last>9000000000ULL){int next=int(headRand()%std::size(headTips));if(next==tip)next=(next+1)%std::size(headTips);tip=next;last=now;}
    drawTextAt("DOOMGUY SAYS",452,9,heading);
    std::string words=headTips[tip],line,word;int row=10;
    for(size_t pos=0;pos<=words.size();++pos){char c=pos==words.size()?' ':words[pos];if(c!=' '){word+=c;continue;}
        if(textWidth(line+(line.empty()?"":" ")+word)>174&&!line.empty()){drawTextAt(line,452,row++,description);line.clear();}
        if(!line.empty())line+=' ';line+=word;word.clear();}
    if(!line.empty())drawTextAt(line,452,row,description);
}
}
