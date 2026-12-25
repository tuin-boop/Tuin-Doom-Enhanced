// Native adaptation of QuakeVR vr_particles.cpp / vr_explosiondebris.cpp.
// Original art/mesh retained; gameplay actors and the gameplay RNG are untouched.
#include "../../assets/quakevr-explosions/embedded.h"
struct QuakeBlastParticle {
    ImpactParticle p;
    int kind; // circle, spark, rock, large fireball, smoke, trail flame, molten chunk
    float ramp,roll,spin;
};
static std::vector<QuakeBlastParticle> quakeBlastParticles;
static unsigned quakeBlastSerial=~0u;
// 100000101 belongs to surface glow. Keep the whole imported range separate.
static constexpr int quakeTextureBase=100000200;
struct QuakeBlastFace {float p[3][3],uv[3][2];};
static std::vector<QuakeBlastFace> quakeBlastMesh;
static void resetQuakeBlasts(){
    if(quakeBlastSerial!=r_levelserial){quakeBlastParticles.clear();quakeBlastSerial=r_levelserial;}
    if(!settings.quakeRocketImpact)quakeBlastParticles.clear();
}
static void quakeBlastAssets(){
    if(images.count(-1-quakeTextureBase))return;
    auto texture=[](int n,int w,int h,const byte *pixels){Image im;im.width=w;im.height=h;im.opaque=false;
        im.texture=gpuCreateTexture(GpuFormat::RGBA8,w,h,pixels,w*4);images.emplace(-1-quakeTextureBase-n,std::move(im));};
    texture(0,qvr_explosion_w,qvr_explosion_h,qvr_explosion);
    texture(1,qvr_smoke_w,qvr_smoke_h,qvr_smoke);
    texture(2,qvr_spark_w,qvr_spark_h,qvr_spark);
    texture(3,qvr_rock_w,qvr_rock_h,qvr_rock);
    texture(4,qvr_fire_w,qvr_fire_h,qvr_fire);
    // The upstream model has six molten palette skins and one simple pose.
    auto integer=[](size_t at){int v;if(at+4>sizeof(qvr_debris))I_Error("Truncated explosion mesh");memcpy(&v,qvr_debris+at,4);return v;};
    auto real=[&](size_t at){int v=integer(at);float f;memcpy(&f,&v,4);return f;};
    if(integer(0)!=0x4f504449||integer(4)!=6)I_Error("Invalid explosion mesh");
    int skins=integer(48),w=integer(52),h=integer(56),nv=integer(60),nt=integer(64);
    if(skins!=6||w!=128||h!=128||nv!=126||nt!=80)I_Error("Unsupported explosion mesh");
    size_t at=84;
    for(int s=0;s<skins;++s){if(integer(at))I_Error("Grouped explosion skin");at+=4;
        std::vector<byte> rgba(w*h*4);for(int i=0;i<w*h;++i){int index=qvr_debris[at+i];
            for(int c=0;c<3;++c)rgba[i*4+c]=qvr_palette[index*3+c];rgba[i*4+3]=255;}
        texture(5+s,w,h,rgba.data());at+=w*h;
    }
    size_t st=at,tri=st+nv*12;at=tri+nt*16;
    if(integer(at))I_Error("Grouped explosion pose");at+=28;
    if(at+nv*4>sizeof(qvr_debris))I_Error("Truncated explosion vertices");
    quakeBlastMesh.clear();
    for(int t=0;t<nt;++t){QuakeBlastFace f{};
        for(int c=0;c<3;++c){int index=integer(tri+t*16+4+c*4);if(index<0||index>=nv)I_Error("Invalid explosion vertex");
            for(int k=0;k<3;++k)f.p[c][k]=qvr_debris[at+index*4+k]*real(8+k*4)+real(20+k*4);
            float u=float(integer(st+index*12+4));if(!integer(tri+t*16)&&integer(st+index*12))u+=w/2;
            f.uv[c][0]=u+.5f;f.uv[c][1]=integer(st+index*12+8)+.5f;
        }quakeBlastMesh.push_back(f);
    }
}
static void quakeParticle(int kind,float x,float y,float z,float vx,float vy,float vz,float life,float size,float alpha=1){
    if(quakeBlastParticles.size()>=1536)return;
    int sector=int(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector-sectors);
    float floor=units(sectors[sector].floorheight)+.5f,ceil=units(sectors[sector].ceilingheight)-.5f;
    if(ceil<=floor)return;z=std::clamp(z,floor,ceil);
    ImpactParticle p{x,y,z,x,y,z,vx,vy,vz,0,life,size,alpha,sector,kind==6?4:1,{1,1,1}};
    quakeBlastParticles.push_back({p,kind,randomRange(0,4),randomRange(0,2*doomPi),randomRange(0,1)<.5f?-1.f:1.f});
}
static bool quakeRocketOwner(const mobj_t *mo){return settings.quakeRocketImpact&&mo&&mo->type==MT_ROCKET&&mo->target&&mo->target->player;}
bool quakeRocketImpactHidden(const mobj_t *mo){
    return quakeRocketOwner(mo)&&!(mo->flags&MF_MISSILE);
}
static void quakeRocketImpact(mobj_t *mo){
    resetQuakeBlasts();if(!quakeRocketOwner(mo))return;
    float vx=units(mo->momx),vy=units(mo->momy),vz=units(mo->momz),len=std::sqrt(vx*vx+vy*vy+vz*vz);
    float x=units(mo->x),y=units(mo->y),z=units(mo->z)+units(mo->height)*.5f;
    // Keep the fireball centre on the visible side of the impact surface.
    if(len>.01f){x-=vx/len*8;y-=vy/len*8;z-=vz/len*8;}
    for(int i=0;i<256;++i)quakeParticle(0,x+randomRange(-16,16),y+randomRange(-16,16),z+randomRange(-16,16),randomRange(-256,256),randomRange(-256,256),randomRange(-256,256),1.5f,randomRange(.6f,1.2f));
    for(int kind=1;kind<=2;++kind)for(int i=0;i<(kind==1?64:48);++i)
        quakeParticle(kind,x+randomRange(-16,16),y+randomRange(-16,16),z+randomRange(-16,16),randomRange(-256,256),randomRange(-256,256),randomRange(-256,256),1.5f,kind==1?randomRange(1.9f,2.9f)*.55f:randomRange(.9f,1.9f));
    for(int i=0;i<6;++i)quakeParticle(3,x+randomRange(-11,11),y+randomRange(-11,11),z+randomRange(-11,11),randomRange(-8,8),randomRange(-8,8),randomRange(-8,8),1.5f,randomRange(.5f,2.1f)*2);
    for(int i=0;i<3;++i)quakeParticle(4,x+randomRange(-4,4),y+randomRange(-4,4),z+randomRange(-4,4),randomRange(-24,24),randomRange(-24,24),randomRange(-24,24),3.5f,randomRange(1.2f,1.5f),225.f/255);
    int active=int(std::count_if(quakeBlastParticles.begin(),quakeBlastParticles.end(),[](const auto &p){return p.kind==6;}));
    for(int i=0;i<12&&active+i<96;++i){
        float a=randomRange(0,2*doomPi),up=randomRange(-.35f,1)+.65f,n=std::sqrt(1+up*up),speed=randomRange(90,270);
        quakeParticle(6,x,y,z,std::cos(a)/n*speed,std::sin(a)/n*speed,up/n*speed,randomRange(2,4),randomRange(1.4f,3.2f));
    }
    sparkFlash(x,y,z,240,2.4f,{1,.48f,.12f});
}
static void tickQuakeBlasts(){
    resetQuakeBlasts();constexpr float dt=1.f/TICRATE;
    // Defer trail additions until after stepping, so vector reallocation cannot
    // invalidate a chunk reference. Trails never advance twice in one tick.
    struct Trail{float x,y,z;};std::vector<Trail> trails;
    for(auto &q:quakeBlastParticles){auto &p=q.p;p.ox=p.x;p.oy=p.y;p.oz=p.z;p.age+=dt;
        if(q.kind==0){q.ramp+=dt*(q.spin>0?10:15);if(q.ramp>=8)p.age=p.life;
            float scale=q.spin>0?1+4*dt:1-dt;p.vx*=scale;p.vy*=scale;p.vz*=scale;}
        p.vz+=(q.kind==4?72:q.kind==3||q.kind==5?-40:-400)*dt;
        moveImpactParticle(p,dt);
        q.roll+=q.spin*(q.kind==3?.75f:2.5f)*dt;
        if(q.kind==3){p.size+=135*dt;p.spin-=345.f/255*dt;}
        if(q.kind==4){p.size+=47*dt;p.spin-=70.f/255*dt;}
        if(q.kind==5){p.size+=10*dt;p.spin-=2*dt;}
        if(q.kind==6&&leveltime%3==0&&p.age<1.6f&&std::hypot(p.vx,p.vy)+std::abs(p.vz)>15)trails.push_back({p.x,p.y,p.z});
    }
    quakeBlastParticles.erase(std::remove_if(quakeBlastParticles.begin(),quakeBlastParticles.end(),[](const auto &q){return q.p.age>=q.p.life||q.p.spin<=0;}),quakeBlastParticles.end());
    for(const auto &p:trails){quakeParticle(5,p.x,p.y,p.z,0,0,12,.45f,randomRange(2,4),.7f);
        if(leveltime%6==0)quakeParticle(4,p.x,p.y,p.z,0,0,10,1.2f,randomRange(2,4),.25f);}
}
static void drawQuakeBlasts(const Uniforms &camera){
#ifdef DOOM_TEST_DRIVER
    static unsigned captureLevel=~0u;
    if(M_CheckParm((char*)"-renderquakeblast")&&leveltime>=16&&captureLevel!=r_levelserial){
        captureLevel=r_levelserial;settings.quakeRocketImpact=1;
        mobj_t rocket=*players[displayplayer].mo;rocket.type=MT_ROCKET;rocket.target=players[displayplayer].mo;
        rocket.x=fixed_t((camera.eye[0]+camera.forward[0]*90)*FRACUNIT);
        rocket.y=fixed_t((camera.eye[1]+camera.forward[1]*90)*FRACUNIT);
        rocket.z=fixed_t((camera.eye[2]+camera.forward[2]*90)*FRACUNIT);
        rocket.momx=rocket.momy=rocket.momz=0;quakeRocketImpact(&rocket);
    }
#endif
    resetQuakeBlasts();if(quakeBlastParticles.empty())return;quakeBlastAssets();
    std::vector<const QuakeBlastParticle*> sorted;for(const auto &p:quakeBlastParticles)sorted.push_back(&p);
    auto depth=[&](const auto *q){return (q->p.x-camera.eye[0])*camera.forward[0]+(q->p.y-camera.eye[1])*camera.forward[1]+(q->p.z-camera.eye[2])*camera.forward[2];};
    std::sort(sorted.begin(),sorted.end(),[&](auto a,auto b){return depth(a)>depth(b);});
    for(auto ptr:sorted){const auto &q=*ptr;const auto &p=q.p;if(depth(ptr)<1)continue;
        float f=renderFraction,x=p.ox+(p.x-p.ox)*f,y=p.oy+(p.y-p.oy)*f,z=p.oz+(p.z-p.oz)*f;
        float alpha=std::clamp(p.spin,0.f,1.f)*std::min(1.f,(p.life-p.age)*3);
        float c=std::cos(q.roll),s=std::sin(q.roll);
        if(q.kind==6){
            auto &out=effectBatches[quakeTextureBase+5+int(q.ramp)%6];
            for(const auto &face:quakeBlastMesh)for(int i=0;i<3;++i){auto v=face.p[i];float cy=std::cos(q.roll*.7f),sy=std::sin(q.roll*.7f);
                float a=v[0]*p.size*.5f,b=(cy*v[1]-sy*v[2])*p.size*.5f,d=(sy*v[1]+cy*v[2])*p.size*.5f;
                Vertex vert{x+c*a-s*b,y+s*a+c*b,z+d,face.uv[i][0],face.uv[i][1],alpha,MODE_SPRITE|MODE_RGBA_EFFECT};
                vert.red=1.1f;vert.green=vert.blue=1;out.push_back(vert);
            }continue;
        }
        int tex=q.kind==3?0:q.kind==4?1:q.kind==5?4:q.kind==2?3:2;
        auto &im=images.at(-1-quakeTextureBase-tex);
        float size=p.size*.5f;std::array<float,3> color={1,.48f,.12f};
        if(q.kind==0){color={1,std::max(.08f,.85f-q.ramp*.1f),.03f};size=p.size;}
        if(q.kind==1)color={1,.82f,.24f};
        if(q.kind==2)color={.32f,.25f,.2f};
        if(q.kind==4){float light=std::max(.15f,lighting(&sectors[p.sector]));color={light*.22f,light*.22f,light*.24f};}
        bool compact=settings.softParticles&&(q.kind==2||q.kind==3);
        // The soft pass follows additive sparks. Let the core show through
        // the six overlapping sheets of flame.
        if(compact&&q.kind==3)alpha*=.36f;
        if(settings.litParticles&&(q.kind==2||q.kind==4)){
            if(q.kind==4)color={.22f,.22f,.24f};
            color=particleTint(x,y,z,color);
        }
        auto vertex=[&](float u,float v,float tu,float tv){float a=c*u-s*v,b=s*u+c*v;

            Vertex out{x+camera.right[0]*a+camera.up[0]*b,y+camera.right[1]*a+camera.up[1]*b,z+camera.right[2]*a+camera.up[2]*b,tu,tv,alpha,MODE_SPRITE|MODE_RGBA_EFFECT};
            if(compact)out.mode|=MODE_SOFT_PARTICLE;
            out.red=color[0];out.green=color[1];out.blue=color[2];return out;};
        auto &out=(q.kind==4||compact)?smokeBatches[quakeTextureBase+tex]:q.kind==0||q.kind==1||q.kind==5?effectAddBatches[quakeTextureBase+tex]:effectBatches[quakeTextureBase+tex];
        quad(out,vertex(-size,size,0,0),vertex(size,size,float(im.width),0),vertex(size,-size,float(im.width),float(im.height)),vertex(-size,-size,0,float(im.height)));
    }
}
void quakeRocketLights(const Uniforms &camera){
    resetQuakeBlasts();std::vector<const QuakeBlastParticle*> chunks;
    for(const auto &p:quakeBlastParticles)if(p.kind==6&&p.p.age<2)chunks.push_back(&p);
    auto distance=[&](const auto *q){return std::hypot(q->p.x-camera.eye[0],q->p.y-camera.eye[1]);};
    std::sort(chunks.begin(),chunks.end(),[&](auto a,auto b){return distance(a)<distance(b);});
    for(size_t i=0;i<std::min(size_t(8),chunks.size());++i){auto &p=chunks[i]->p;
        appendLight(p.x,p.y,p.z,48,.5f*std::min(1.f,(2-p.age)*2),{1,.35f,.06f},nullptr,0,false);
    }
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestQuakeBlastRewind(int restore){
    static std::vector<QuakeBlastParticle> baseline;static std::vector<ImpactDent> dentBaseline;static int oldOption,oldDents,oldDestruction;
    if(!restore){
        oldOption=settings.quakeRocketImpact;settings.quakeRocketImpact=1;
        oldDents=settings.impactDents;oldDestruction=settings.breakableWalls;settings.impactDents=1;settings.breakableWalls=0;
        auto *source=players[displayplayer].mo;dropOldLevelImpacts();dentFlat(int(source->subsector->sector-sectors),false,units(source->x),units(source->y),true);dentBaseline=impactDents;
        mobj_t rocket=*players[displayplayer].mo;rocket.type=MT_ROCKET;rocket.target=players[displayplayer].mo;
        rocket.z=players[displayplayer].viewz;rocket.momx=rocket.momy=rocket.momz=0;
        quakeRocketImpact(&rocket);baseline=quakeBlastParticles;
    }else{
        if(baseline.empty()||quakeBlastParticles.size()!=baseline.size()||memcmp(baseline.data(),quakeBlastParticles.data(),baseline.size()*sizeof(baseline[0])))
            I_Error("Rewind did not restore exact Quake rocket particles");
        if(dentBaseline.empty()||dentBaseline.size()!=impactDents.size()||memcmp(dentBaseline.data(),impactDents.data(),dentBaseline.size()*sizeof(ImpactDent)))I_Error("Rewind did not restore cosmetic impact dents");
        settings.impactDents=oldDents;settings.breakableWalls=oldDestruction;dentBaseline.clear();
        settings.quakeRocketImpact=oldOption;baseline.clear();
        puts("PASS Quake explosion rewind: exact particles, molten debris and cosmetic impact dents restored");
    }
}
extern "C" int I_TestQuakeRocketImpact(){
    if(!worldPending||gamestate!=GS_LEVEL||!players[displayplayer].mo)return 0;
    auto old=std::move(quakeBlastParticles);int enabled=settings.quakeRocketImpact,fluid=settings.fluidWeapons;
    auto rng=impactRandom;auto *player=players[displayplayer].mo;
    mobj_t rocket=*player;rocket.type=MT_ROCKET;rocket.info=&mobjinfo[MT_ROCKET];rocket.target=player;
    rocket.z=players[displayplayer].viewz;rocket.height=8*FRACUNIT;rocket.momx=20*FRACUNIT;rocket.momy=rocket.momz=0;
    settings.quakeRocketImpact=0;quakeRocketImpact(&rocket);
    if(!quakeBlastParticles.empty())I_Error("Disabled Quake explosion emitted effects");
    if(quakeRocketImpactHidden(&rocket))I_Error("Disabled Quake option hid a Doom impact");
    settings.quakeRocketImpact=1;settings.fluidWeapons=0;
    rocket.flags|=MF_MISSILE;if(quakeRocketImpactHidden(&rocket))I_Error("Quake option hid a flying rocket");
    rocket.flags&=~MF_MISSILE;if(!quakeRocketImpactHidden(&rocket))I_Error("Quake explosion left the original sprite/voxel blast visible");
    mobj_t enemy=*player;enemy.player=nullptr;rocket.target=&enemy;
    if(quakeRocketImpactHidden(&rocket))I_Error("Quake option hid a monster rocket impact");
    rocket.target=player;rocket.type=MT_PLASMA;
    if(quakeRocketImpactHidden(&rocket))I_Error("Quake option hid another projectile impact");
    rocket.type=MT_ROCKET;quakeRocketImpact(&rocket);
    auto count=[](int kind){return std::count_if(quakeBlastParticles.begin(),quakeBlastParticles.end(),[&](const auto &p){return p.kind==kind;});};
    if(count(0)!=256||count(1)!=64||count(2)!=48||count(3)!=6||count(4)!=3||count(6)!=12)
        I_Error("Incomplete Quake explosion preset without Fluid weapons");
    auto first=quakeBlastParticles.front().p;tickQuakeBlasts();
    if(quakeBlastParticles.front().p.x==first.x&&quakeBlastParticles.front().p.y==first.y)I_Error("Quake particles failed to advance");
    quakeBlastAssets();if(quakeBlastMesh.size()!=80)I_Error("Original molten mesh not loaded");
    for(int i=0;i<11;++i){auto it=images.find(-1-quakeTextureBase-i);
        int size=i==3?64:128;
        if(it==images.end()||it->second.width!=size||it->second.height!=size)I_Error("Missing or aliased original Quake explosion texture");}
    Uniforms view{};view.eye[0]=units(player->x)-64;view.eye[1]=units(player->y);view.eye[2]=units(players[displayplayer].viewz);
    view.forward[0]=1;view.right[1]=-1;view.up[2]=1;view.projection[0]=view.projection[1]=1;
    drawQuakeBlasts(view);size_t vertices=0;
    for(const auto *groups:{&effectBatches,&effectAddBatches,&smokeBatches})for(const auto &b:*groups)if(b.first>=quakeTextureBase&&b.first<quakeTextureBase+11)
        for(const auto &v:b.second){++vertices;if(!std::isfinite(v.x+v.y+v.z+v.light+v.red))I_Error("Invalid Quake explosion geometry");}
    int oldSoft=settings.softParticles,oldLit=settings.litParticles;
    settings.softParticles=settings.litParticles=1;
    drawQuakeBlasts(view);
    bool faded=false;
    for(const auto &batch:smokeBatches)for(const auto &v:batch.second)
        if((v.mode&MODE_SOFT_PARTICLE)&&std::isfinite(v.red+v.green+v.blue))faded=true;
    if(!faded)I_Error("Missing depth-faded Quake particles");
    settings.softParticles=oldSoft;settings.litParticles=oldLit;
    if(vertices<12*80*3)I_Error("Molten debris model failed to draw");
    for(int i=0;i<50;++i)quakeRocketImpact(&rocket);
    if(quakeBlastParticles.size()>1536||count(6)>96)I_Error("Unbounded Quake explosion stress effects");
    for(int i=0;i<150;++i)tickQuakeBlasts();
    if(!quakeBlastParticles.empty())I_Error("Quake explosion particles did not expire");
    quakeRocketImpact(&rocket);settings.quakeRocketImpact=0;tickQuakeBlasts();
    if(!quakeBlastParticles.empty())I_Error("Quake explosion toggle failed to clear effects");
    settings.quakeRocketImpact=enabled;settings.fluidWeapons=fluid;impactRandom=rng;quakeBlastParticles=std::move(old);
    puts("PASS Quake rocket explosions: original textures and mesh, full preset, independent toggle, movement, bounded stress and expiry");
    return 1;
}
#endif
