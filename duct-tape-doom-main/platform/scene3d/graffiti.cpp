// Local, cosmetic paint. Each wall face owns a bounded RGBA canvas; repeated
// aerosol deposits build opacity instead of allocating a decal per particle.
#include "internal.h"
#include "graffiti.h"

extern "C" {extern int r_spraytool,r_photoactive,snd_SfxVolume,key_fire;extern boolean gamekeydown[];void G_BuildTiccmd(ticcmd_t*);int I_PdaOpen(void);}

namespace doom3d {
std::vector<GraffitiDraw> graffitiDraws;
std::vector<Vertex> graffitiMist;

int graffitiColor=0;
float graffitiRed=255,graffitiGreen=70,graffitiBlue=50,graffitiSize=5,graffitiPressure=65;
namespace {
constexpr size_t maxBytes=64*1024*1024,maxWalls=64;
struct Canvas {
    int line,side,section,w,h;float length,low,high;
    std::vector<unsigned char> pixels;GpuTextureRef texture;
    int left=INT_MAX,bottom=INT_MAX,right=0,top=0;
};
struct Droplet {float x,y,z,vx,vy,vz,life,age,size;std::array<float,3> color;};
std::vector<Canvas> walls;
std::vector<Droplet> mist;
size_t bytes=0;
unsigned held=0;
uint64_t lastFrame=0;
float deposits=0;
bool spraying=false;
SDL_AudioStream *hiss=nullptr;
bool triedAudio=false;
std::minstd_rand audioRandom(1994);
void spraySound(bool active){
    if(M_CheckParm((char*)"-nosound")||M_CheckParm((char*)"-rendercheck")||snd_SfxVolume<=0)active=false;
    if(active&&!hiss&&!triedAudio){triedAudio=true;if(SDL_WasInit(SDL_INIT_AUDIO)){SDL_AudioSpec spec{SDL_AUDIO_F32,1,48000};hiss=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);if(hiss)SDL_ResumeAudioStreamDevice(hiss);}}
    if(!hiss)return;
    if(!active){SDL_ClearAudioStream(hiss);return;}
    std::array<float,2048> sound;
    for(int chunk=0;chunk<3&&SDL_GetAudioStreamQueued(hiss)>=0&&SDL_GetAudioStreamQueued(hiss)<4096*int(sizeof(float));++chunk){
        float gain=.045f*std::clamp(snd_SfxVolume/15.f,0.f,1.f);
        for(auto &sample:sound)sample=(float(audioRandom())/audioRandom.max()*2-1)*gain;
        if(!SDL_PutAudioStreamData(hiss,sound.data(),int(sound.size()*sizeof(float))))break;
    }
}
std::minstd_rand random(0x1993);
float uniform(){return float(random())/float(random.max());}
float gaussian(){return std::sqrt(-2.f*std::log(std::max(.00001f,uniform())))*std::cos(6.2831853f*uniform());}
std::array<float,3> color(){
    static const unsigned palette[]={0xff4632,0xff9632,0xffdd38,0x55df66,0x27dbcf,0x329bff,0x7555ff,0xe550ec,0xff71a3,0xf5f2e7,0x20232b,0x8c939f};
    if(graffitiColor>=0&&graffitiColor<12){unsigned c=palette[graffitiColor];return {float(c>>16)/255,float((c>>8)&255)/255,float(c&255)/255};}
    return {std::clamp(graffitiRed/255,0.f,1.f),std::clamp(graffitiGreen/255,0.f,1.f),std::clamp(graffitiBlue/255,0.f,1.f)};
}
Canvas *canvas(const WallHit &hit,const WallSpan &span){
    for(auto &c:walls)if(c.line==hit.line&&c.side==hit.side&&c.section==hit.section)return &c;
    float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y),height=span.top-span.bottom;
    int w=std::clamp(int(std::ceil(length*2)),8,1024),h=std::clamp(int(std::ceil(height*2)),8,1024);
    size_t cost=size_t(w)*h*4;
    if(walls.size()>=maxWalls||cost>maxBytes-bytes||length<1||height<1)return nullptr;
    Canvas c{hit.line,hit.side,hit.section,w,h,length,span.bottom-span.anchor,span.top-span.anchor};
    c.pixels.resize(cost);c.texture=gpuCreateTexture(GpuFormat::RGBA8,w,h,c.pixels.data(),w*4);
    if(!c.texture)return nullptr;
    bytes+=cost;walls.push_back(std::move(c));return &walls.back();
}
// Source-over in straight alpha. The cutoff is transparent, never an opaque
// square. Texture filtering preserves the soft fringe and pinprick overspray.
void dab(Canvas &c,float along,float z,float radius,float opacity,const std::array<float,3>&paint){
    float sx=c.w/c.length,sy=c.h/(c.high-c.low),cx=along*sx,cy=(z-c.low)*sy;
    float rx=std::max(.6f,radius*sx),ry=std::max(.6f,radius*sy);
    int x0=std::max(0,int(std::floor(cx-rx))),x1=std::min(c.w-1,int(std::ceil(cx+rx)));
    int y0=std::max(0,int(std::floor(cy-ry))),y1=std::min(c.h-1,int(std::ceil(cy+ry)));
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
        float dx=(x+.5f-cx)/rx,dy=(y+.5f-cy)/ry,r2=dx*dx+dy*dy;if(r2>=1)continue;
        float a=opacity*std::max(0.f,(std::exp(-4*r2)-std::exp(-4.f))/.9816844f);
        auto *p=&c.pixels[(size_t(y)*c.w+x)*4];float old=p[3]/255.f,out=a+old*(1-a);
        if(out<1.f/255)continue;
        for(int k=0;k<3;++k)p[k]=(unsigned char)std::clamp(int(std::lround((paint[k]*a+p[k]/255.f*old*(1-a))/out*255)),0,255);
        p[3]=(unsigned char)std::clamp(int(std::lround(out*255)),0,255);
    }
    if(x1>=x0&&y1>=y0){c.left=std::min(c.left,x0);c.right=std::max(c.right,x1+1);c.bottom=std::min(c.bottom,y0);c.top=std::max(c.top,y1+1);}
}
bool trace(const float *origin,const float *direction,WallHit &hit,WallSpan &span,float &x,float &y,float &z){
    float flat=std::hypot(direction[0],direction[1]);if(flat<.01f)return false;
    if(!firstSolidWall(origin[0],origin[1],origin[2],direction[0]/flat,direction[1]/flat,direction[2]/flat,256*flat,hit)||hit.line<0||hit.line>=numlines)return false;
    if(!wallSpan(lines[hit.line],hit.side,hit.section,span)||span.texture<=0)return false;
    x=origin[0]+direction[0]/flat*hit.t;y=origin[1]+direction[1]/flat*hit.t;z=origin[2]+direction[2]/flat*hit.t;
    return true;
}
void spray(const Uniforms &eye,float dt){
    auto paint=color();auto origin=graffitiNozzle(eye);
    WallHit centerHit;WallSpan centerSpan;float cx=0,cy=0,cz=0;
    bool target=trace(eye.eye,eye.forward,centerHit,centerSpan,cx,cy,cz);
    float dx=cx-eye.eye[0],dy=cy-eye.eye[1],dz=cz-eye.eye[2];
    float reach=target?std::sqrt(dx*dx+dy*dy+dz*dz):200;
    float radius=std::clamp(graffitiSize,1.f,16.f)*(.55f+reach/140.f);
    deposits+=dt*600;int count=std::min(40,int(deposits));deposits-=count;
    for(int i=0;i<count;++i){
        float spreadX=std::clamp(gaussian(),-2.5f,2.5f)*radius*.45f,spreadY=std::clamp(gaussian(),-2.5f,2.5f)*radius*.45f;
        float dir[3];float len=0;
        for(int k=0;k<3;++k){float aim=target?(k==0?cx:k==1?cy:cz):eye.eye[k]+eye.forward[k]*reach;dir[k]=aim+eye.right[k]*spreadX+eye.up[k]*spreadY-origin[k];len+=dir[k]*dir[k];}
        len=std::sqrt(len);if(len<1)continue;for(float &v:dir)v/=len;
        WallHit hit;WallSpan span;float x,y,z;
        if(trace(origin.data(),dir,hit,span,x,y,z))if(auto *c=canvas(hit,span)){
            float tx=(span.b.x-span.a.x)/c->length,ty=(span.b.y-span.a.y)/c->length;
            float along=(x-span.a.x)*tx+(y-span.a.y)*ty;
            dab(*c,along,z-span.anchor,std::max(.8f,radius*.32f),std::clamp(graffitiPressure/100,0.1f,1.f)*.21f,paint);
        }
        if(i%3==0&&mist.size()<192){
            float life=std::min(.28f,len/220.f);
            mist.push_back({origin[0],origin[1],origin[2],dir[0]*220,dir[1]*220,dir[2]*220,life,0,.25f+uniform()*.6f,paint});
        }
    }
}
}
bool graffitiVisible(){return r_spraytool&&gamestate==GS_LEVEL&&players[displayplayer].mo&&players[displayplayer].health>0&&!menuactive&&!paused&&!I_PdaOpen()&&!I_Render3DSettingsOpen()&&!r_photoactive&&!I_Render3DWheelOpen();}
bool graffitiSpraying(){return spraying;}
std::array<float,3> graffitiPaintColor(){return color();}
void graffitiEquip(){if(gamestate==GS_LEVEL&&players[consoleplayer].health>0){r_spraytool=1;held=0;deposits=0;}}
void graffitiClear(){walls.clear();mist.clear();graffitiDraws.clear();graffitiMist.clear();bytes=0;held=0;deposits=0;lastFrame=0;}
void graffitiShutdown(){graffitiClear();graffitiCan.clear();if(hiss)SDL_DestroyAudioStream(hiss);hiss=nullptr;triedAudio=false;r_spraytool=0;}
void graffitiBuild(const Uniforms &eye){
    uint64_t now=SDL_GetTicksNS();float dt=lastFrame?std::clamp(float(now-lastFrame)*1e-9f,0.f,.05f):0;lastFrame=now;
    spraying=graffitiVisible()&&held;
    static bool checked=false;
    if(!checked&&M_CheckParm((char*)"-rendergraffiti")&&worldPending&&gamestate==GS_LEVEL&&gametic>=9){
        checked=true;graffitiEquip();
        I_GraffitiFire(1,1);I_GraffitiFire(4,1);I_GraffitiFire(4,0);
        if(held!=1)I_Error((char*)"Graffiti check: controller release cancelled mouse spray");
        I_GraffitiRelease();if(held)I_Error((char*)"Graffiti check: input release stuck");
        boolean oldFire=gamekeydown[key_fire];gamekeydown[key_fire]=true;ticcmd_t command{};G_BuildTiccmd(&command);gamekeydown[key_fire]=oldFire;
        if(command.buttons&BT_ATTACK)I_Error((char*)"Graffiti check: spraying fired the equipped gun");
        for(int n=0;n<100;++n){Uniforms brush=eye;float turn=(n-50)*.0015f;brush.forward[0]=eye.forward[0]+eye.right[0]*turn;brush.forward[1]=eye.forward[1]+eye.right[1]*turn;graffitiColor=n<55?5:0;spray(brush,.016f);}
        if(walls.empty())I_Error((char*)"Graffiti check: aim at a solid wall within 256 units");
        size_t solid=0,fringe=0;for(auto &c:walls)for(size_t p=3;p<c.pixels.size();p+=4){solid+=c.pixels[p]>180;fringe+=c.pixels[p]>0&&c.pixels[p]<80;}
        if(!solid||!fringe||bytes>maxBytes)I_Error((char*)"Graffiti check: missing paint buildup or soft overspray");
        mist.clear(); // Discard the synthetic burst before testing real-time emission.
        fprintf(stderr,"Graffiti camera %.1f %.1f %.1f forward %.3f %.3f %.3f wall %d side %d.\n",eye.eye[0],eye.eye[1],eye.eye[2],eye.forward[0],eye.forward[1],eye.forward[2],walls[0].line,walls[0].side);
        fprintf(stderr,"Graffiti check passed: %zu surfaces, %zu opaque pixels, %zu soft edge pixels, %zu bytes.\n",walls.size(),solid,fringe,bytes);
    }
    if(M_CheckParm((char*)"-rendercheck")&&M_CheckParm((char*)"-rendergraffitistream"))spraying=graffitiVisible();
    spraySound(spraying);
    if(spraying)spray(eye,dt);else deposits=0;
    graffitiCanBuild(eye);
    graffitiDraws.clear();graffitiMist.clear();
    for(auto &c:walls){
        if(c.left!=INT_MAX){gpuUpdateTexture(c.texture,GpuFormat::RGBA8,{{c.left,c.bottom,c.right-c.left,c.top-c.bottom}},c.pixels.data(),c.w*4);c.left=c.bottom=INT_MAX;c.right=c.top=0;}
        WallSpan span;if(!wallSpan(lines[c.line],c.side,c.section,span))continue;
        float low=std::max(span.bottom,span.anchor+c.low),high=std::min(span.top,span.anchor+c.high);if(high<=low)continue;
        float tx=(span.b.x-span.a.x)/c.length,ty=(span.b.y-span.a.y)/c.length,nx=ty,ny=-tx;
        // The stored side is stable: never flip the paint toward a viewer
        // behind the wall, and never extend its quad beyond the wall section.
        float light=std::clamp(lighting(sides[lines[c.line].sidenum[c.side]].sector),.08f,1.f);
        auto vertex=[&](float along,float z,float u,float v){Vertex out{span.a.x+tx*along+nx*.18f,span.a.y+ty*along+ny*.18f,z,u,v,1,0};out.red=out.green=out.blue=light;return out;};
        float v0=(low-span.anchor-c.low)/(c.high-c.low),v1=(high-span.anchor-c.low)/(c.high-c.low);
        GraffitiDraw draw{c.texture,{}};quad(draw.vertices,vertex(0,high,0,v1),vertex(c.length,high,1,v1),vertex(c.length,low,1,v0),vertex(0,low,0,v0));graffitiDraws.push_back(std::move(draw));
    }
    for(size_t i=0;i<mist.size();){
        auto &p=mist[i];p.age+=dt;if(p.age>=p.life){mist[i]=mist.back();mist.pop_back();continue;}
        p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt+dt*2;p.size+=dt*2;
        float alpha=.12f*(1-p.age/p.life);
        auto vertex=[&](float x,float y){Vertex v{p.x+eye.right[0]*x*p.size+eye.up[0]*y*p.size,p.y+eye.right[1]*x*p.size+eye.up[1]*y*p.size,p.z+eye.right[2]*x*p.size+eye.up[2]*y*p.size,x,y,alpha,16384};v.red=p.color[0];v.green=p.color[1];v.blue=p.color[2];return v;};
        quad(graffitiMist,vertex(-1,1),vertex(1,1),vertex(1,-1),vertex(-1,-1));++i;
    }
}
}
extern "C" int I_GraffitiEquipped(void){return r_spraytool;}
extern "C" void I_GraffitiFire(int source,int down){if(down&&r_spraytool)doom3d::held|=unsigned(source);else doom3d::held&=~unsigned(source);}
extern "C" void I_GraffitiRelease(void){doom3d::held=0;}
extern "C" void I_GraffitiPutAway(void){r_spraytool=0;doom3d::held=0;}
