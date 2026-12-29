/* Bullet impacts and explosions: wall and floor decals, scorches and
   debris. */
#include "internal.h"
#include "../impact_mark_ids.h"
#include "smoke.h"
#include "p_digwall.h"
extern "C" {
#include "p_solid.h"
#include "p_local.h"
#include "p_arena.h"
#include "p_destruction2.h"
}
#include "../../../map_world.h"
extern const lab::MapWorld *SV_MapWorld();
extern "C" int prndindex;
#ifdef DOOM_TEST_DRIVER
extern "C" void P_ExplodeMissile(mobj_t*);
extern "C" int p_breakablewalls;
#endif

namespace doom3d {
std::map<int,std::vector<Vertex>> smokeBatches;
// Hitscan wall impacts leave fading bullet marks and a short burst of debris
// tinted by the wall texture's average color. Render-only: no game state,
// own random numbers, cleared on level changes and loads.
struct WallDecal { int line,side,section; float along,dz,born,size; bool flip; };
struct Scorch { float x,y,born,size;int sector; };
static std::vector<WallDecal> wallDecals;
std::vector<FlatDecal> flatDecals;
std::vector<Debris> debris;
static std::vector<Scorch> scorches;
struct DoorPanel {float x,y,z,tx,ty,nx,ny,w,h,u,v,vx,vy,vz,born,spin;int texture,sector;float delay;};
static std::vector<DoorPanel> doorPanels;
struct DoorShield {int line,side,kind;float along,z,born;};
static std::vector<DoorShield> doorShields;
static std::set<std::pair<int,int>> detachedDoorEdges;
static int doorSupportTic=-1;
static void clearImpactDents();
static unsigned decalLevelSerial;
std::minstd_rand impactRandom(1993);
// Impacts from a previous level go once the engine has moved on.
void dropOldLevelImpacts() {
    if(decalLevelSerial!=r_levelserial){clearImpactDents();wallDecals.clear();flatDecals.clear();debris.clear();scorches.clear();doorPanels.clear();doorShields.clear();detachedDoorEdges.clear();doorSupportTic=-1;decalLevelSerial=r_levelserial;}
}
// A block size map units across (tall times as high), but never under one
// Doom pixel, set on the Doom-pixel grid at its depth: a pixel of an old
// sprite rather than a soft speck. The color is lit, then put in the palette
// (unless palette is false: liquid crests match the smoothly shaded water).
// Sample once per billboard rather than per vertex. Keep dense sprays
// bounded even when a room contains many missiles and muzzle flashes.
std::array<float,3> particleTint(float x,float y,float z,const std::array<float,3>& base,bool alreadyLit){
    if(!settings.litParticles)return base;
    std::array<float,3> tint={1,1,1};
    if(!alreadyLit){
        auto *sector=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector;
        float room=roomLightAt(x,y,sector,lighting(sector));
        // Moving specks rarely revisit an exact float position. Share the
        // static trace within an 8-unit cell, but never across a sector edge.
        // Dynamic lights and room brightness still use the real position.
        auto center=[](float v){return std::floor(v*.125f)*8.f+4.f;};
        float sx=center(x),sy=center(y);
        if(R_PointInSubsector(fixed_t(sx*FRACUNIT),fixed_t(sy*FRACUNIT))->sector!=sector){sx=x;sy=y;}
        float sz=std::clamp(center(z),floorZ(sector),std::max(floorZ(sector),ceilZ(sector)));
        auto lamps=bakedLightAt(sx,sy,sz,sector);
        for(int k=0;k<3;k++)tint[k]=.12f+.88f*std::clamp(room+lamps[k],0.f,1.3f);
    }
    for(unsigned i=0;i<flashes.count&&i<8;i++){
        const auto &f=flashes.lights[i];
        float dx=x-f.position[0],dy=y-f.position[1],dz=z-f.position[2];
        if(dx*dx+dy*dy+dz*dz>f.position[3]*f.position[3])continue;
        float amount=flashAt(x,y,z,f);
        for(int k=0;k<3;k++)tint[k]+=amount*f.color[k];
    }
    for(int k=0;k<3;k++)tint[k]=std::clamp(base[k]*std::min(tint[k],2.5f),0.f,1.f);
    return tint;
}
// With taken, a block whose Doom-pixel corner is already in it is skipped.
// A resting block stands on the point instead of centering on it, so a floor
// does not swallow half of it. Given its unlit color, the flashlight beam
// lights it too.
std::unordered_set<uint64_t> crestCells;
void pixelBlock(std::vector<Vertex> &out,const Uniforms &camera,float x,float y,float z,float size,float tall,const std::array<float,3> &color,bool resting,
                const std::array<float,3> *albedo,bool palette,std::unordered_set<uint64_t> *taken,float alpha) {
    float d[3]={x-camera.eye[0],y-camera.eye[1],z-camera.eye[2]};
    float depth=d[0]*camera.forward[0]+d[1]*camera.forward[1]+d[2]*camera.forward[2];
    if(depth<4)return;
    float unit=depth/(100*camera.projection[1]),across=100*camera.projection[1]/camera.projection[0]; // Map units per Doom pixel; half the view in Doom pixels.
    float px=(d[0]*camera.right[0]+d[1]*camera.right[1]+d[2]*camera.right[2])/unit;
    float py=(d[0]*camera.up[0]+d[1]*camera.up[1]+d[2]*camera.up[2])/unit;
    float w=std::max(1.0f,std::round(size/unit)),h=std::max(1.0f,std::round(size*tall/unit));
    float left=std::round(px+across-w*0.5f)-across,bottom=std::round(py+100-(resting?0:h*0.5f))-100;
    if(taken&&!taken->insert((uint64_t)(uint32_t)(int32_t)std::lround(left)<<32|(uint32_t)(int32_t)std::lround(bottom)).second)return;
    std::array<float,3> shade=color;
    if(albedo&&flashlightOn&&flashes.count&&flashes.lights[0].direction[3]>0&&camera.effects[2]==0) {
        const Flash &beam=flashes.lights[0];
        float amount=flashAt(x,y,z,beam);
        if(amount>0)for(int c=0;c<3;++c)shade[c]=std::min(1.0f,shade[c]+(*albedo)[c]*amount*beam.color[c]);
    }
    auto lit=palette?paletteColor(shade):shade;
    auto vertex=[&](float sx,float sz) {
        float r=(sx-px)*unit,u=(sz-py)*unit;
        Vertex v={x+camera.right[0]*r+camera.up[0]*u,y+camera.right[1]*r+camera.up[1]*u,z+camera.right[2]*r+camera.up[2]*u,0,0,alpha,0};
        v.red=lit[0];v.green=lit[1];v.blue=lit[2];return v;
    };
    quad(out,vertex(left,bottom+h),vertex(left+w,bottom+h),vertex(left+w,bottom),vertex(left,bottom));
}
// Section 0 is a one-sided wall (anchored to its floor), 1 an upper wall
// (anchored to the back ceiling, e.g. a door face), 2 a lower wall.
bool wallSpan(const line_t &line,int side,int section,WallSpan &span) {
    if(line.sidenum[side]<0)return false;
    const side_t &s=sides[line.sidenum[side]];
    const sector_t *front=s.sector,*back=side?line.frontsector:line.backsector;
    span.a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)};
    span.b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
    if(section==0) {if(back)return false;span.bottom=floorZ(front);span.top=ceilZ(front);span.anchor=span.bottom;span.texture=s.midtexture;}
    else if(!back) return false;
    else if(section==1) {span.bottom=ceilZ(back);span.top=ceilZ(front);span.anchor=span.bottom;span.texture=s.toptexture;}
    else {span.bottom=floorZ(front);span.top=floorZ(back);span.anchor=span.top;span.texture=s.bottomtexture;}
    return span.top>span.bottom;
}
#include "impact_dents.inc"
static void clearImpactDents(){impactDents.clear();actorDentContacts.clear();}
#include "impact_particles.inc"
#include "surface_glow.inc"
#include "quake_rocket_effects.inc"
#include "fluid_effects.inc"
int softParticleImage(){return fluidImage(15);}
#include "environment_reactions.inc"
#include "kamehameha.inc"

#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestIndoorSmokeDefaults(){
    if(!Settings{}.fluidIndoorSmoke)I_Error("Indoor smoke is not enabled by default");
    auto oldSmoke=std::move(indoorSmoke),oldFluid=std::move(fluidParticles);
    auto oldBursts=std::move(fluidBursts);auto oldMarks=std::move(fluidMarks);
    auto oldQuake=std::move(quakeBlastParticles);auto random=impactRandom;
    int smoke=settings.fluidIndoorSmoke,fluid=settings.fluidWeapons,quake=settings.quakeRocketImpact;
    settings.fluidIndoorSmoke=settings.fluidWeapons=1;
    mobj_t rocket=*players[displayplayer].mo;rocket.type=MT_ROCKET;rocket.info=&mobjinfo[MT_ROCKET];rocket.target=players[displayplayer].mo;
    rocket.z=players[displayplayer].viewz;rocket.momx=rocket.momy=rocket.momz=0;
    auto *room=rocket.subsector->sector;int ceiling=room->ceilingpic;
    if(ceiling==skyflatnum)room->ceilingpic=0;
    for(int style=0;style<2;++style){
        settings.quakeRocketImpact=style;indoorSmoke.clear();
        for(int i=0;i<8;++i)fluidProjectileImpact(&rocket);
        if(indoorSmoke.empty()||indoorSmoke.size()>48)I_Error("Rocket style lost bounded indoor haze");
        Uniforms view{};view.eye[0]=units(rocket.x)-160;view.eye[1]=units(rocket.y);view.eye[2]=units(rocket.z);
        view.forward[0]=1;view.right[1]=-1;view.up[2]=1;
        drawFluidEffects(view);
        if(smokeBatches[quakeTextureBase+1].empty())I_Error("Indoor haze bypassed depth-soft smoke rendering");
        for(const auto &v:smokeBatches[quakeTextureBase+1])if(!(v.mode&MODE_RGBA_EFFECT))I_Error("Indoor haze lost the original smoke texture");
        settings.fluidIndoorSmoke=0;tickFluidEffects();
        if(!indoorSmoke.empty())I_Error("Indoor haze toggle failed to clear smoke");
        settings.fluidIndoorSmoke=1;
    }
    settings.fluidWeapons=0;
    float shotgunAmount=0,pistolAmount=0;
    for(int weapon:{wp_pistol,wp_shotgun,wp_supershotgun,wp_chaingun,wp_missile,wp_plasma,wp_bfg}){
        indoorSmoke.clear();fluidIndoorSmoke(rocket.target,weapon);
        if(indoorSmoke.size()!=1||indoorSmoke[0].size>=140||indoorSmoke[0].alpha<=0||indoorSmoke[0].alpha>=.12f)
            I_Error("Gun haze missing or not lighter than a rocket cloud");
        if(weapon==wp_pistol)pistolAmount=indoorSmoke[0].alpha;
        if(weapon==wp_shotgun)shotgunAmount=indoorSmoke[0].alpha;
    }
    if(shotgunAmount<=pistolAmount)I_Error("Shotgun haze should exceed a pistol whiff");
    indoorSmoke.clear();for(int i=0;i<100;++i)fluidIndoorSmoke(rocket.target,wp_chaingun);
    if(indoorSmoke.size()!=1||indoorSmoke[0].alpha>.451f)I_Error("Rapid-fire haze exceeded its cap");
    indoorSmoke.clear();fluidIndoorSmoke(rocket.target,wp_pistol);float single=indoorSmoke[0].alpha;
    for(int shot=0;shot<30;++shot){for(int tic=0;tic<4;++tic)tickFluidEffects();fluidIndoorSmoke(rocket.target,wp_pistol);}
    if(indoorSmoke.size()!=1||indoorSmoke[0].alpha<single*5||indoorSmoke[0].life<25*TICRATE)
        I_Error("Sustained small-arms fire did not accumulate lasting haze");
    for(int tic=0;tic<10*TICRATE;++tic)tickFluidEffects();
    if(indoorSmoke.empty()||indoorSmoke[0].alpha*(1-indoorSmoke[0].age/indoorSmoke[0].life)<=single)
        I_Error("Accumulated small-arms smoke faded too quickly");
    for(int tic=0;tic<30*TICRATE;++tic)tickFluidEffects();
    if(!indoorSmoke.empty())I_Error("Small-arms haze did not eventually clear");
    fluidIndoorSmoke(rocket.target,wp_shotgun);
    indoorSmoke[0].alpha=.4f;fluidIndoorSmoke(rocket.target,wp_shotgun);
    if(indoorSmoke[0].alpha<.4f)I_Error("Gunfire weakened existing heavy smoke");
    indoorSmoke.clear();fluidIndoorSmoke(rocket.target,wp_fist);fluidIndoorSmoke(rocket.target,wp_chainsaw);
    if(!indoorSmoke.empty())I_Error("Melee emitted gunpowder haze");
    auto seed=impactRandom;rocketRoomSmoke(&rocket);auto rocketHaze=indoorSmoke;
    indoorSmoke.clear();impactRandom=seed;
    mobj_t barrel=rocket;barrel.type=MT_BARREL;barrel.info=&mobjinfo[MT_BARREL];
    barrelBlast(barrel,units(barrel.x),units(barrel.y),units(barrel.z));
    if(rocketHaze.empty()||indoorSmoke.size()!=rocketHaze.size())I_Error("Barrel did not create rocket-strength room haze");
    for(size_t i=0;i<rocketHaze.size();++i){auto &a=rocketHaze[i];auto &b=indoorSmoke[i];
        if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.alpha!=b.alpha||a.size!=b.size||a.life!=b.life)
            I_Error("Barrel haze differs from rocket haze");}
    indoorSmoke.clear();settings.fluidIndoorSmoke=0;
    barrelBlast(barrel,units(barrel.x),units(barrel.y),units(barrel.z));
    if(!indoorSmoke.empty())I_Error("Disabled smoke still emitted from barrels");
    int firing=settings.fluidFiringSmoke,hot=settings.fluidHotSmoke;
    settings.fluidWeapons=settings.fluidFiringSmoke=settings.fluidHotSmoke=1;
    fluidParticles.clear();fluidFiringSmoke(&players[displayplayer],1,0,0,1,0,0);
    fluidBarrelSmoke(&players[displayplayer],0,0,0,8,.5f,1,0);
    Uniforms fumeCamera{};auto *viewer=players[displayplayer].mo;
    float a=float(viewer->angle*(2.0*doomPi/4294967296.0));
    fumeCamera.eye[0]=units(viewer->x);fumeCamera.eye[1]=units(viewer->y);fumeCamera.eye[2]=units(players[displayplayer].viewz);
    fumeCamera.forward[0]=std::cos(a);fumeCamera.forward[1]=std::sin(a);fumeCamera.right[0]=-std::sin(a);fumeCamera.right[1]=std::cos(a);fumeCamera.up[2]=1;
    drawFluidEffects(fumeCamera);bool closeFume=false;
    for(auto &batch:smokeBatches)for(auto &v:batch.second)if(v.mode&MODE_MUZZLE_FUME)closeFume=true;
    if(!closeFume)I_Error("Gun fumes lost their short camera-fade tag");
    settings.fluidFiringSmoke=firing;settings.fluidHotSmoke=hot;
    room->ceilingpic=ceiling;settings.fluidIndoorSmoke=smoke;settings.fluidWeapons=fluid;settings.quakeRocketImpact=quake;
    indoorSmoke=std::move(oldSmoke);fluidParticles=std::move(oldFluid);fluidBursts=std::move(oldBursts);fluidMarks=std::move(oldMarks);
    quakeBlastParticles=std::move(oldQuake);impactRandom=random;
    puts("PASS indoor smoke: both rocket styles, sustained small-arms buildup, lingering and eventual fade, bounded density, barrel haze and toggle");
}
#endif

void wallImpact(line_t *line,int side,fixed_t fx,fixed_t fy,fixed_t fz) {
    if(!line||gamestate!=GS_LEVEL)return;
    dropOldLevelImpacts();
    float x=units(fx),y=units(fy),z=units(fz);
    const sector_t *back=side?line->frontsector:line->backsector;
    int section=!back?0:z>=ceilZ(back)?1:z<=floorZ(back)?2:-1;
    WallSpan span;if(section<0||!wallSpan(*line,side,section,span))return;
    float ex=span.b.x-span.a.x,ey=span.b.y-span.a.y,len=std::hypot(ex,ey);if(len<1)return;
    float along=std::clamp(((x-span.a.x)*ex+(y-span.a.y)*ey)/len,0.0f,len);
    float now=leveltime/(float)TICRATE;
    shotWall(*line,side,section,along,x,y,z);
    dentWall(int(line-lines),side,section,along,z-span.anchor,false);
    fluidBulletMark(int(line-lines),side,section,along,z-span.anchor);
    if(!settings.gunImpacts)return;
    if(!P_AnimatedWallProtected(int(line-lines),side)){
        if(wallDecals.size()>=192)wallDecals.erase(wallDecals.begin());
        wallDecals.push_back({int(line-lines),side,section,along,z-span.anchor,now,randomRange(5.0f,7.5f),randomRange(0,1)<0.5f});
    }
    if(span.texture<=0)return;
    Image &image=wallImage(texturetranslation[span.texture]);
    float light=lighting(sides[line->sidenum[side]].sector);
    float nx=ey/len,ny=-ex/len,tx=ex/len,ty=ey/len;
    float wx=span.a.x+tx*along+nx*1.5f,wy=span.a.y+ty*along+ny*1.5f;
    uziImpact(wx+nx*2.5f,wy+ny*2.5f,z,nx,ny,0);
}
void flatImpactParticles(float x,float y,float z,bool ceiling,Image &image,float light) {
    uziImpact(x,y,z+(ceiling?-4.f:4.f),0,0,ceiling?-1.f:1.f);
}
// Called only after a door actually moves upward. Emit at the two jambs,
// never across the face; distance, cadence and a global budget bound the work.
void doorMotion(sector_t *sector) {
    if(!settings.doorSparks||gamestate!=GS_LEVEL||!players[displayplayer].mo)return;
    int index=int(sector-sectors);
    if((leveltime+index)%3)return;
    dropOldLevelImpacts();
    const mobj_t *eye=players[displayplayer].mo;
    float px=units(eye->x),py=units(eye->y),now=leveltime/(float)TICRATE;
    static int budgetTic=-1,budget=0;
    if(budgetTic!=leveltime){budgetTic=leveltime;budget=0;}
    for(int i=0;i<sector->linecount&&budget<24;++i) {
        line_t &line=*sector->lines[i];
        int side=line.backsector==sector?0:1;
        sector_t *front=side?line.backsector:line.frontsector;
        if(!front||line.sidenum[side]<0||sides[line.sidenum[side]].toptexture<=0||
           front->ceilingheight<=sector->ceilingheight)continue;
        float ax=units((side?line.v2:line.v1)->x),ay=units((side?line.v2:line.v1)->y);
        float bx=units((side?line.v1:line.v2)->x),by=units((side?line.v1:line.v2)->y);
        float dx=bx-ax,dy=by-ay,len=std::hypot(dx,dy);if(len<8)continue;
        if(dx*(py-ay)-dy*(px-ax)>0)continue;
        float nx=dy/len,ny=-dx/len;
        for(int end=0;end<2&&budget<24;++end) {
            float f=end?1-2/len:2/len;
            float x=ax+dx*f+nx*2,y=ay+dy*f+ny*2;
            if(std::hypot(x-px,y-py)>640)continue;
            for(int n=0;n<2&&debris.size()<512;++n) {
                float out=randomRange(15,45),slide=randomRange(-24,24);
                debris.push_back({x,y,units(sector->ceilingheight)+1,
                    nx*out+dx/len*slide,ny*out+dy/len*slide,randomRange(-12,38),
                    now,randomRange(.16f,.3f),randomRange(.7f,1.2f),{1,.65f,.18f},1});
                ++budget;
            }
        }
    }
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestIndependentDoorSparks(int sectorIndex){
    auto& room=sectors[sectorIndex];line_t* face=nullptr;
    for(int n=0;n<room.linecount;++n)if(room.lines[n]->backsector==&room&&room.lines[n]->sidenum[0]>=0){face=room.lines[n];break;}
    if(!face)I_Error("Door spark fixture has no front face");
    auto* player=players[displayplayer].mo;auto x=player->x,y=player->y,ceiling=room.ceilingheight;
    auto savedDebris=std::move(debris);auto random=impactRandom;int time=leveltime;
    int walls=settings.breakableWalls,sparks=settings.doorSparks;
    float dx=units(face->dx),dy=units(face->dy),len=std::hypot(dx,dy);
    player->x=(fixed_t)(((double)face->v1->x+face->v2->x)*.5+dy/len*64*FRACUNIT);
    player->y=(fixed_t)(((double)face->v1->y+face->v2->y)*.5-dx/len*64*FRACUNIT);
    room.ceilingheight=room.floorheight+8*FRACUNIT;
    while((leveltime+sectorIndex)%3)++leveltime;
    debris.clear();settings.breakableWalls=0;settings.doorSparks=0;doorMotion(&room);
    if(!debris.empty())I_Error("Disabled door sparks emitted particles");
    settings.doorSparks=1;doorMotion(&room);
    if(debris.empty())I_Error("Door sparks still depend on destruction being enabled");
    settings.breakableWalls=walls;settings.doorSparks=sparks;leveltime=time;
    player->x=x;player->y=y;room.ceilingheight=ceiling;debris=std::move(savedDebris);impactRandom=random;
    puts("PASS door sparks: independent of destruction, enabled particles and disabled toggle");
}
#endif
void doorDamage(line_t *line,int side,fixed_t fx,fixed_t fy,fixed_t fz,int broken) {
    if(!line)return;
    dropOldLevelImpacts();
    WallSpan span;if(!wallSpan(*line,side,1,span))return;
    float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<1)return;
    float along=std::clamp(((units(fx)-span.a.x)*dx+(units(fy)-span.a.y)*dy)/len,0.0f,len);
    float nx=dy/len,ny=-dx/len,x=span.a.x+dx/len*along+nx*2,y=span.a.y+dy/len*along+ny*2;
    float z=std::clamp(units(fz),span.bottom,span.top),now=leveltime/(float)TICRATE;
    if(broken<0){
        doorShields.erase(std::remove_if(doorShields.begin(),doorShields.end(),[&](const auto &q){return q.line==line-lines&&q.side==side;}),doorShields.end());
        if(doorShields.size()>=24)doorShields.erase(doorShields.begin());
        doorShields.push_back({int(line-lines),side,-broken,along,z-span.anchor,now});
        return;
    }
    if(!P_AnimatedWallProtected(int(line-lines),side)){
        if(wallDecals.size()>=192)wallDecals.erase(wallDecals.begin());
        wallDecals.push_back({int(line-lines),side,1,along,z-span.anchor,now,broken?64.f:36.f,false});
    }
    if(broken&&span.texture>0&&!p_destruction2){
        for(int row=0;row<3;++row)for(int col=0;col<3;++col){
            if(doorPanels.size()>=96)doorPanels.erase(doorPanels.begin());
            float w=len/3,h=(span.top-span.bottom)/3,u=(col+.5f)*w,zz=span.bottom+(row+.5f)*h;
            bool hanging=row==2&&col!=1;float force=hanging?randomRange(35,65):randomRange(150,250);
            doorPanels.push_back({span.a.x+dx/len*u-nx*3,span.a.y+dy/len*u-ny*3,zz,dx/len,dy/len,nx,ny,w*.46f,h*.46f,u,span.anchor-zz,
                -nx*force+dx/len*randomRange(-35,35),-ny*force+dy/len*randomRange(-35,35),randomRange(40,95),now,randomRange(-4,4),texturetranslation[span.texture],int(sides[line->sidenum[side]].sector-sectors),hanging?randomRange(.35f,1.15f):0.f});
        }
    }
    int count=broken?16:12;
    if(debris.size()+count>512)debris.erase(debris.begin(),debris.begin()+(debris.size()+count-512));
    for(int i=0;i<count;++i) {
        float out=randomRange(60,220),slide=randomRange(-140,140);
        std::array<float,3> color={1,.65f,.18f};
        if(broken&&i>=8&&span.texture>0)color=texelColor(wallImage(texturetranslation[span.texture]));
        float u=broken?randomRange(2,std::max(2.f,len-2)):along;
        float sx=span.a.x+dx/len*u+nx*2,sy=span.a.y+dy/len*u+ny*2;
        float sz=broken?randomRange(span.bottom,span.top):z;
        debris.push_back({sx,sy,sz,nx*out+dx/len*slide,ny*out+dy/len*slide,randomRange(40,160),now,
            broken?.8f:.4f,broken&&i>=8?randomRange(.5f,1.2f):.5f,color,broken&&i>=8?lighting(sides[line->sidenum[side]].sector):1.f});
    }
}
void solidBulletImpact(float x,float y,float z,float nx,float ny,float nz){
    if(!settings.gunImpacts)return;
    resetImpactLevel();
    // The original wall callback may already have emitted this shot's burst.
    for(const auto& p:gunPuffs)if(p.tic==leveltime){
        float dx=x-p.x,dy=y-p.y,dz=z-p.z;
        if(dx*dx+dy*dy+dz*dz<64)return;
    }
    uziImpact(x+nx*2,y+ny*2,z+nz*2,nx,ny,nz);
}
void surfaceChip(float x,float y,float z,float nx,float ny,float nz){
    dropOldLevelImpacts();
    auto tint=rubbleSurfaceColor(x,y,z);
    float now=leveltime/(float)TICRATE;
    const sector_t *room=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector;
    for(int i=0;i<3&&debris.size()<512;++i){
        float shade=randomRange(.35f,.6f),speed=randomRange(28,55);
        debris.push_back({x,y,z,nx*speed+randomRange(-10,10),ny*speed+randomRange(-10,10),nz*speed+randomRange(12,28),now,
            .65f,randomRange(.4f,1.f),{shade*tint[0],shade*tint[1],shade*tint[2]},lighting(room)});
    }
}
void craterCrumble(float x,float y,float z){
    environmentBlast(x,y,z,.35f);
    if(settings.chainCollapses&&debris.size()<512){
        auto color=rubbleSurfaceColor(x,y,z);for(float &c:color)c*=.4f;
        debris.push_back({x,y,z,randomRange(-4,4),randomRange(-4,4),-8,gameSeconds(),3.5f,3.8f,color});
    }
    dropOldLevelImpacts();
    auto tint=rubbleSurfaceColor(x,y,z);
    float now=leveltime/(float)TICRATE;
    const sector_t *room=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector;
    for(int i=0;i<3&&debris.size()<512;++i){
        float shade=randomRange(.35f,.6f);
        debris.push_back({x,y,z,randomRange(-18,18),randomRange(-18,18),randomRange(-25,5),now,
            1.3f,randomRange(1.5f,3.f),{shade*tint[0],shade*tint[1],shade*tint[2]},lighting(room)});
    }
}
static unsigned shakeLevel;
static int shakeStart;
static float shakeAmount;

float adaptiveShake(float fraction){
    float age=leveltime-shakeStart+fraction;
    if(shakeLevel!=r_levelserial || age<0 || age>=10) return 0;
    return std::sin(age*2.35f)*shakeAmount*(1-age*.1f);
}

// Renderer-only effects. Never draw random values from the simulation.
void adaptiveImpact(const mobj_t *m,int fx){
    const auto *player=players[displayplayer].mo;
    if(!player || !m->subsector)return;
    float x=units(m->x),y=units(m->y),z=units(m->z);
    float distance=std::hypot(x-units(player->x),y-units(player->y));
    if(distance>1080)return;
    resetImpactLevel();
    dropOldLevelImpacts();
    bool heavy=fx==AX_SLAM||fx==AX_STOMP;
    bool ground=heavy||fx==AX_DUST;
    float height=ground?3.f:fx==AX_TRAIL?2.f:std::min(40.f,units(m->height)*.63f);
    z+=height;
    if(fx==AX_FIRE || fx==AX_SMOKE || fx==AX_CHARGE){
        if(m->type==MT_CYBORG)cyberMuzzle(*m,x,y,z);
        fixed_t mx,my,mz;
        if(m->type!=MT_FATSO && P_MonsterMuzzle(m,0,&mx,&my,&mz)){
            x=units(mx);y=units(my);z=units(mz);
        }
        if(m->type==MT_ROCKET)interpolatedPosition(*m,1,x,y,z);
    }
    std::array<float,3> color={1,.55f,.13f};
    if(fx==AX_HEAL||fx==AX_SLAM)color={.17f,1,.32f};
    if(fx==AX_SHOCK||fx==AX_PLASMA)color={.26f,.64f,1};
    if(fx==AX_FIRE)color={1,.19f,.04f};
    if(fx==AX_VEIL)color={.6f,.35f,1};
    if(fx==AX_TRAIL && m->type==MT_BRUISERSHOT)color={.25f,1,.35f};
    if(heavy){
        if(distance<300){
            shakeStart=leveltime;shakeLevel=r_levelserial;
            shakeAmount=2.3f*(1-distance/300);
        }
        auto tone=rubbleSurfaceColor(x,y,z);
        for(int i=0;i<14 && debris.size()<512;i++){
            float a=i*doomPi/7;
            debris.push_back({x,y,z,125*std::cos(a),125*std::sin(a),randomRange(38,110),
                gameSeconds(),.68f,randomRange(1.3f,3.8f),tone,lighting(m->subsector->sector)});
        }
    }
    if(fx!=AX_DUST && fx!=AX_TRAIL)
        sparkFlash(x,y,z,heavy?162:72,heavy?1.2f:.56f,color);
    int count=heavy?36:ground?6:fx==AX_TRAIL?2:10;
    for(int i=0;i<count && impactParticles.size()<512;i++){
        float a=2*doomPi*i/count,dx=std::cos(a),dy=std::sin(a);
        float speed=heavy?randomRange(125,215):randomRange(32,84);
        bool dust=(ground&&(!heavy||i%3==0))||(fx==AX_SMOKE && i%4==0);
        float r=ground?units(m->radius)*(heavy?1.1f:.68f):3;
        impactParticle(x+dx*r,y+dy*r,z,speed*dx,speed*dy,
            randomRange(8,heavy?52.f:34.f),dust?.45f:heavy?.58f:.28f,
            dust?(heavy?1.95f:.85f):heavy?.74f:.43f,dust?2:5,color);
    }
}
void barrelBlast(const mobj_t &thing,float x,float y,float z) {
    toxicBarrelSplash(x,y,z);
    blastRoomSmoke(thing,x,y,z);
    dropOldLevelImpacts();dentFlat(int(thing.subsector->sector-sectors),false,x,y,true);
    environmentBlast(x,y,z+24,1);
    glassBlast(x,y,z+24,128);
    blastLights(x,y,z+24,128);
    float now=gameSeconds();
    if(scorches.size()>=48)scorches.erase(scorches.begin());
    scorches.push_back({x,y,now,randomRange(60,76),int(thing.subsector->sector-sectors)});
    sparkFlash(x,y,z+22,154,1.6f,{1,.54f,.17f});
    // Six sprays from the rupturing shell, plus heavier, longer-lived embers.
    float phase=randomRange(0,2*doomPi);
    for(int jet=0;jet<6;++jet){
        float azimuth=phase+(jet+randomRange(-.3f,.3f))*doomPi/3;
        float elevation=randomRange(-.35f,.85f);
        for(int i=0;i<10&&impactParticles.size()<512;++i){
            bool ember=i>=7;
            float a=azimuth+randomRange(-.17f,.17f);
            float pitch=ember?randomRange(.15f,1.35f):elevation+randomRange(-.18f,.18f);
            float speed=ember?randomRange(95,235):randomRange(235,510);
            float radial=speed*std::cos(pitch);
            impactParticle(x,y,z+randomRange(12,28),std::cos(a)*radial,std::sin(a)*radial,
                speed*std::sin(pitch),ember?randomRange(.66f,1.18f):randomRange(.22f,.58f),
                ember?randomRange(.35f,.56f):randomRange(.17f,.32f),5,{1,.65f,.14f});
            impactParticles.back().wallBouncesLeft=ember?2:1;
        }
    }
}
// A square decal on a sector's floor or ceiling, clipped to its leaves.
static void flatDecal(int sectorIndex,float x,float y,float h,float z,int lump,const Image &image,float fade,bool flip) {
    std::vector<Point> square={{x-h,y-h},{x+h,y-h},{x+h,y+h},{x-h,y+h}};
    for(int leaf:sectorFloors[sectorIndex]) {
        const auto &b=floorBounds[leaf];
        if(b[2]<x-h||b[0]>x+h||b[3]<y-h||b[1]>y+h)continue;
        auto polygon=floors[leaf];
        for(size_t n=0;n<square.size()&&!polygon.empty();++n) {
            Point a=square[n],c=square[(n+1)%square.size()];
            polygon=clip(polygon,a,{c.x-a.x,c.y-a.y},false);
        }
        auto vertex=[&](Point p){float u=(p.x-x+h)/(2*h);return Vertex{p.x,p.y,z,(flip?1-u:u)*image.width,(y+h-p.y)/(2*h)*image.height,fade,0};};
        for(size_t n=1;n+1<polygon.size();++n)
            for(Point p:{polygon[0],polygon[n],polygon[n+1]})decalBatches[lump].push_back(vertex(p));
    }
}
// The game's sprite for an effect role; no frames when the game has none.
static const spritedef_t &effectSprite(game_sprite_role role) {
    static const spritedef_t none={0,nullptr};
    int sprite=Game_Sprite(role);
    return sprite>=0&&sprite<numsprites?sprites[sprite]:none;
}
static void drawArenaBarrier(float now){
    float x,y,r;int remaining;if(!P_ArenaView(&x,&y,&r,&remaining))return;
    auto &out=effectAddBatches[surfaceGlowImage()];
    auto vertex=[](float x,float y,float z,float alpha){return Vertex{x,y,z,0,0,alpha,0,1,.035f,.025f};};
    for(int i=0;i<128;++i){
        float a=i*6.2831853f/128,b=(i+1)*6.2831853f/128;
        float ax=x+std::cos(a)*r,ay=y+std::sin(a)*r,bx=x+std::cos(b)*r,by=y+std::sin(b)*r;
        auto *sec=R_PointInSubsector((ax+bx)*.5f*FRACUNIT,(ay+by)*.5f*FRACUNIT)->sector;
        float lo=units(sec->floorheight),hi=units(sec->ceilingheight);if(hi<=lo)continue;
        float glow=.09f+.025f*std::sin(now*3+a*4);
        auto panel=[&](float z0,float z1,float alpha){auto A=vertex(ax,ay,z0,alpha),B=vertex(bx,by,z0,alpha),C=vertex(bx,by,z1,alpha),D=vertex(ax,ay,z1,alpha);quad(out,A,B,C,D);quad(out,D,C,B,A);};
        panel(lo,hi,glow);panel(lo,lo+2,.65f);panel(hi-2,hi,.65f);
        float scan=lo+std::fmod(now*24,hi-lo);panel(scan,std::min(scan+1.5f,hi),.3f);
        if(!(i%8)){auto A=vertex(ax,ay,lo,.4f),B=vertex(ax+.6f,ay+.6f,lo,.4f),C=vertex(ax+.6f,ay+.6f,hi,.4f),D=vertex(ax,ay,hi,.4f);quad(out,A,B,C,D);quad(out,D,C,B,A);}
    }
}
void drawStrikeMarks(const mobj_t *m){
    for(int i=0;i<3;i++){
        fixed_t x,y;
        int ticks=P_StrikeMark(m,i,&x,&y);
        if(ticks<=0)continue;
        float z=units(R_PointInSubsector(x,y)->sector->floorheight)+.55f;
        auto &out=effectAddBatches[surfaceGlowImage()];
        float urgency=std::min(1.f,ticks/38.f);
        float pulse=.75f+.25f*std::cos(.55f*ticks);
        auto point=[&](float a,float r,float power){
            return Vertex{units(x)+r*std::cos(a),units(y)+r*std::sin(a),z,
                          0,0,power,0,1.f,.033f,.012f};
        };
        auto arc=[&](float a,float b,float r,float s,float inner,float outer){
            quad(out,point(a,r,inner),point(a,s,outer),point(b,s,outer),point(b,r,inner));
        };
        for(int k=0;k<64;k++){
            float a=k*doomPi/32,b=(k+1)*doomPi/32;
            arc(a,b,0,34,.05f,.24f*pulse);
            arc(a,b,33,35,1.f,.85f);
            arc(a,b,35,42,.35f*pulse,0);
            float countdown=4+26*urgency;
            arc(a,b,countdown-1.6f,countdown,.85f,.55f);
            if(k%16<2)arc(a,b,29,40,.92f,.85f);
            if(k%4<3)arc(a,b,38,39,.7f*pulse,.6f*pulse);
        }
    }
}

static void drawDoorShields(float now){
    if(!settings.breakableWalls){doorShields.clear();return;}
    doorShields.erase(std::remove_if(doorShields.begin(),doorShields.end(),[&](const auto &s){return now<s.born-.1f||now-s.born> 1.0f;}),doorShields.end());
    auto &out=effectAddBatches[surfaceGlowImage()];
    auto shieldQuad=[&](Vertex a,Vertex b,Vertex c,Vertex d){quad(out,a,b,c,d);quad(out,d,c,b,a);};
    for(const auto &s:doorShields){
        if(s.kind>=3?!settings.keyDoorShield:!settings.switchDoorShield)continue;
        WallSpan span;if(!wallSpan(lines[s.line],s.side,1,span))continue;
        float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<1)continue;
        float age=std::max(0.f,now-s.born),fade=1-age;
        std::array<float,3> color{1.f,.025f,.015f};
        auto v=[&](float u,float z,float alpha){u=std::clamp(u,0.f,len);z=std::clamp(z,span.bottom,span.top);return Vertex{span.a.x+dx/len*u+dy/len*.7f,span.a.y+dy/len*u-dx/len*.7f,z,0,0,alpha*fade,0,color[0],color[1],color[2]};};
        shieldQuad(v(0,span.bottom,.10f),v(len,span.bottom,.10f),v(len,span.top,.18f),v(0,span.top,.18f));
        // Broad, feathered highlights suggest glass rather than a wire grid.
        float sweep=len*(.18f+age*.55f),h=span.top-span.bottom;
        for(int band=0;band<2;++band){
            float u=sweep+band*len*.22f,w=std::max(3.f,len*.055f);
            auto a=v(u-w,span.bottom,0),b=v(u,span.bottom,.14f),c=v(u+h*.22f,span.top,.22f),d=v(u-w+h*.22f,span.top,0);
            for(auto *q:{&a,&b,&c,&d}){q->green=.30f;q->blue=.26f;}
            shieldQuad(a,b,c,d);
            a=v(u,span.bottom,.14f);b=v(u+w,span.bottom,0);c=v(u+w+h*.22f,span.top,0);d=v(u+h*.22f,span.top,.22f);
            for(auto *q:{&a,&b,&c,&d}){q->green=.30f;q->blue=.26f;}
            shieldQuad(a,b,c,d);
        }
        for(float u:{0.f,std::max(0.f,len-2)})
            shieldQuad(v(u,span.bottom,.9f),v(u+2,span.bottom,.9f),v(u+2,span.top,.9f),v(u,span.top,.9f));
        for(float z:{span.bottom,span.top-2})
            shieldQuad(v(0,z,.9f),v(len,z,.9f),v(len,z+2,.9f),v(0,z+2,.9f));
        // Expanding ripple, clipped to the real door face, works on narrow doors too.
        for(int ring=0;ring<2;++ring){float radius=5+age*110-ring*9;if(radius<2)continue;
            for(int n=0;n<48;++n){float a=n*6.2831853f/48,b=(n+1)*6.2831853f/48,z=span.anchor+s.z;
                shieldQuad(v(s.along+std::cos(a)*radius,z+std::sin(a)*radius,.7f),v(s.along+std::cos(b)*radius,z+std::sin(b)*radius,.7f),v(s.along+std::cos(b)*(radius+2),z+std::sin(b)*(radius+2),.12f),v(s.along+std::cos(a)*(radius+2),z+std::sin(a)*(radius+2),.12f));
            }
        }
    }
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestKeyedDoorShields(){
    extern int p_keydoorshield,p_switchdoorshield;
    auto saved=settings;int walls=p_breakablewalls,key=p_keydoorshield,sw=p_switchdoorshield;
    settings.breakableWalls=settings.keyDoorShield=p_breakablewalls=p_keydoorshield=1;
    settings.switchDoorShield=p_switchdoorshield=0;
    int checked=0;
    for(int i=0;i<numlines;++i){auto &l=lines[i];
        bool manual=l.special==26||l.special==27||l.special==28||l.special==32||l.special==33||l.special==34;
        bool remote=l.special==99||(l.special>=133&&l.special<=137);
        if((!manual&&!remote)||!l.frontsector||!l.backsector)continue;
        if(remote&&(!l.tag||l.tag!=l.backsector->tag))continue;
        if(l.frontsector->ceilingheight<=l.backsector->ceilingheight)continue;
        doorShields.clear();
        fixed_t x=(l.v1->x+l.v2->x)/2,y=(l.v1->y+l.v2->y)/2;
        fixed_t z=l.backsector->ceilingheight+32*FRACUNIT;
        if(!P_DoorShieldImpact(int(l.backsector-sectors),x,y,z))I_Error("Keyed map door not shielded: line %d special %d tag %d",i,l.special,l.backsector->tag);
        if(doorShields.empty()||doorShields.back().kind<3)I_Error("Keyed shield has no visible hit event: line %d",i);
        auto &out=effectAddBatches[surfaceGlowImage()];size_t before=out.size();
        drawDoorShields(leveltime/(float)TICRATE);
        if(out.size()<=before)I_Error("Keyed shield emitted no red glass geometry: line %d",i);
        for(size_t v=before;v<out.size();++v)if(out[v].red<.9f||out[v].blue>.3f)I_Error("Keyed shield lost red colour");
        out.resize(before);++checked;
    }
    doorShields.clear();settings=saved;p_breakablewalls=walls;p_keydoorshield=key;p_switchdoorshield=sw;
    if(!checked)I_Error("No closed keyed doors in shield fixture");
    printf("PASS keyed door shields: %d real map faces protected and rendered red with switch shields off\n",checked);
}
#endif
static void drawDoorPanels(float now){
    doorPanels.erase(std::remove_if(doorPanels.begin(),doorPanels.end(),[&](const auto &p){return now<p.born||now-p.born>12;}),doorPanels.end());
    for(const auto &p:doorPanels){
        wallImage(p.texture);auto &out=batches[p.texture];
        float floor=units(sectors[p.sector].floorheight)+2;
        float land=(p.vz+std::sqrt(p.vz*p.vz+840*std::max(0.f,p.z-floor)))/420;
        float age=std::max(0.f,now-p.born-p.delay),t=std::min(age,land),angle=age<land?p.spin*t:1.5707963f;
        float x=p.x+p.vx*t,y=p.y+p.vy*t,z=std::max(floor,p.z+p.vz*t-210*t*t);
        // Keep flying panels inside actual rooms, including the newly opened door.
        WallHit hit;float distance=std::hypot(x-p.x,y-p.y);
        if(distance>1&&firstSolidWall(p.x,p.y,p.z,(x-p.x)/distance,(y-p.y)/distance,(z-p.z)/distance,distance,hit)){
            float f=std::max(0.f,hit.t-2)/distance;x=p.x+(x-p.x)*f;y=p.y+(y-p.y)*f;
        }
        // A closed, thin slab: textured faces plus darker torn edges.
        // Delayed top pieces hang briefly before breaking loose.
        z-=std::max(0.f,age-10)*2;
        auto vertex=[&](float u,float v,float depth){return Vertex{x+p.tx*u+p.nx*(v*std::sin(angle)+depth*std::cos(angle)),y+p.ty*u+p.ny*(v*std::sin(angle)+depth*std::cos(angle)),z+v*std::cos(angle)-depth*std::sin(angle),p.u+u,p.v-v,lighting(&sectors[p.sector]),sectorMode(&sectors[p.sector])};};
        const float shape[6][2]={{-1,-.75f},{-.6f,-1},{1,-.65f},{.88f,.9f},{0,1},{-1,.65f}};
        auto tri=[&](Vertex a,Vertex b,Vertex c){out.insert(out.end(),{a,b,c,a,c,b});};
        for(int i=0;i<6;++i){
            auto a=vertex(shape[i][0]*p.w,shape[i][1]*p.h,-1.5f),b=vertex(shape[(i+1)%6][0]*p.w,shape[(i+1)%6][1]*p.h,-1.5f);
            auto c=vertex(shape[i][0]*p.w,shape[i][1]*p.h,1.5f),d=vertex(shape[(i+1)%6][0]*p.w,shape[(i+1)%6][1]*p.h,1.5f);
            tri(vertex(0,0,-1.5f),a,b);tri(vertex(0,0,1.5f),d,c);
            for(auto *q:{&a,&b,&c,&d})q->light*=.55f;
            tri(a,c,d);tri(a,d,b);
        }
    }
    // Recheck attachments once per eight game tics, never once per rendered frame.
    bool checkSupport=leveltime/8!=doorSupportTic;doorSupportTic=leveltime/8;
    const auto *world=SV_MapWorld();
    // Reconstruct frame remnants from saved door state, so reloads retain them.
    for(int i=0;i<numsectors;++i){const auto &sec=sectors[i];if(sec.rocketdoorhits<3)continue;
        for(int j=0;j<sec.linecount;++j){auto *line=sec.lines[j];int side=line->backsector==&sec?0:1;
            if(line->sidenum[side]<0||!line->frontsector||!line->backsector)continue;
            int texture=sides[line->sidenum[side]].toptexture;if(texture<=0)continue;
            texture=texturetranslation[texture];wallImage(texture);auto &out=batches[texture];
            float ax=units(line->v1->x),ay=units(line->v1->y),dx=units(line->dx),dy=units(line->dy),len=std::hypot(dx,dy);if(len<8)continue;
            float bottom=units(sec.floorheight),top=units(sec.ceilingheight),h=top-bottom;
            auto *front=sides[line->sidenum[side]].sector;
            float light=lighting(front),offset=units(sides[line->sidenum[side]].textureoffset);
            auto v=[&](float u,float z,float depth){return Vertex{ax+dx/len*u+dy/len*depth,ay+dy/len*u-dx/len*depth,z,u+offset,top-z,light,sectorMode(front)};};
            auto tri=[&](Vertex a,Vertex b,Vertex c){out.insert(out.end(),{a,b,c,a,c,b});};
            // Unequal torn strips with bent tips and dark exposed thickness.
            // Stable seeds keep the same wreckage after loading a save.
            unsigned seed=unsigned(line-lines)*1664525u+1013904223u;
            auto rnd=[&](){seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;};
            for(int edge=0;edge<3;++edge){
                float extent=edge==2?len:h,pos=0;int piece=0;
                while(pos<extent){
                    float end=std::min(extent,pos+7+rnd()*16),middle=pos+(end-pos)*(.2f+rnd()*.6f);
                    float tear=std::min(len*.09f,2+rnd()*7),bend=(rnd()-.5f)*7;
                    auto point=[&](float along,float inward,float depth){
                        return edge==2?v(along,top-inward,depth):v(edge==0?inward:len-inward,bottom+along,depth);
                    };
                    auto key=std::make_pair(int(line-lines),edge*65536+piece++);
                    if(checkSupport&&world&&!detachedDoorEdges.count(key)){
                        auto a=point(pos+(end-pos)*.2f,-3,3),b=point(pos+(end-pos)*.8f,-3,3);
                        if(world->sample({a.x,a.y,a.z})<=0&&world->sample({b.x,b.y,b.z})<=0){
                            detachedDoorEdges.insert(key);
                            auto center=point(middle,tear*.5f,bend);
                            if(doorPanels.size()>=96)doorPanels.erase(doorPanels.begin());
                            doorPanels.push_back({center.x,center.y,center.z,dx/len,dy/len,dy/len,-dx/len,
                                edge==2?(end-pos)*.45f:tear*.5f,edge==2?tear*.5f:(end-pos)*.45f,
                                center.u,center.v,randomRange(-12,12),randomRange(-12,12),-8,now,randomRange(-3,3),texture,int(front-sectors),0});
                        }
                    }
                    if(detachedDoorEdges.count(key)){pos=end;continue;}
                    Vertex a=point(pos,0,.3f),b=point(middle,tear,bend),c=point(end,0,.3f);
                    Vertex d=point(pos,0,2.3f),e=point(middle,tear,bend+2),f=point(end,0,2.3f);
                    tri(a,b,c);tri(d,f,e);
                    for(auto *q:{&d,&e,&f})q->light*=.55f;
                    tri(a,d,e);tri(a,e,b);tri(b,e,f);tri(b,f,c);
                    pos=end;
                }
            }
        }
    }
}
void buildImpacts(const Uniforms &camera) {
    for(auto &batch:decalBatches)batch.second.clear();
    particleVertices.clear();crestVertices.clear();crestCells.clear();
    dropOldLevelImpacts();
    float now=gameSeconds();
    drawDoorPanels(now);
    buildImpactDents(camera);
    scorches.erase(std::remove_if(scorches.begin(),scorches.end(),[&](const Scorch &d){return now-d.born>60||now<d.born;}),scorches.end());
    const auto &blast=effectSprite(GAME_SPRITE_EXPLOSION);
    if(!dentsEnabled()&&blast.numframes>2&&!scorches.empty()) {
        // Scorches reuse a fireball frame's coverage, clipped to the sector floor.
        int lump=firstspritelump+blast.spriteframes[2].lump[0];Image &image=lumpImage(lump,false);
        for(const auto &d:scorches) {
            const sector_t &sector=sectors[d.sector];if(sector.floorpic==skyflatnum)continue;
            float fade=std::clamp((60-(now-d.born))/8,0.0f,1.0f)*0.7f;
            flatDecal(d.sector,d.x,d.y,d.size*0.5f,floorZ(&sector)+0.08f,lump,image,fade,false);
        }
    }
    wallDecals.erase(std::remove_if(wallDecals.begin(),wallDecals.end(),[&](const WallDecal &d){return now-d.born>40||now<d.born||P_AnimatedWallProtected(d.line,d.side);}),wallDecals.end());
    flatDecals.erase(std::remove_if(flatDecals.begin(),flatDecals.end(),[&](const FlatDecal &d){return now-d.born>40||now<d.born;}),flatDecals.end());
    // Do not reuse Doom's grey PUFF sprite as a persistent impact decal.
    // The imported Uzi flash and voxel dust are the complete surface effect.
    debris.erase(std::remove_if(debris.begin(),debris.end(),[&](const Debris &p){return now-p.born>p.life||now<p.born;}),debris.end());
    drawFluidEffects(camera); // Clears additive batches before spark halos are submitted.
    drawImpactParticles(camera);
    drawKamehameha(camera);
    drawQuakeBlasts(camera);
    drawSurfaceGlows();
    drawDoorShields(now);
    drawArenaBarrier(now);
    buildEnvironment(camera);
    buildElectricalArcs(camera);
    // Debris moves at the tic rate, like the rings, stretches upright while
    // it falls fast and shrinks once before it is gone.
    for(auto &p:debris) {
        float t=std::floor((now-p.born)*TICRATE)/TICRATE,x=p.x+p.vx*t,y=p.y+p.vy*t,z=p.z+p.vz*t-210*t*t;
        const sector_t *sector=R_PointInSubsector((fixed_t)(x*FRACUNIT),(fixed_t)(y*FRACUNIT))->sector;
        float floor=floorZ(sector)+0.2f;
        size_t index=sector-sectors;
        if(z<floor&&index<sectorMist.size()&&sectorMist[index].liquid){
            if(settings.environmentEffects&&settings.debrisLiquids){
                if(!p.liquidHit){debrisLiquidSplash(x,y,floor,int(index),p.size);p.liquidHit=true;}
                if(p.size>1.2f)continue; // Heavy rubble sinks; small flecks linger.
            }else if(!sectorMist[index].thick)continue;
        }
        z=std::min(z,ceilZ(sector)-p.size*0.5f);
        float size=t>p.life*0.75f?p.size*0.5f:p.size,tall=std::abs(p.vz-420*t)>220?2.0f:1.0f;
        std::array<float,3> lit;for(int c=0;c<3;++c)lit[c]=std::min(1.0f,p.color[c]*p.light);
        pixelBlock(particleVertices,camera,x,y,std::max(z,floor),size,tall,lit,z<=floor+p.size*0.5f,&p.color);
    }
}
// The first wall a ray from (x,y,z) along the unit horizontal (dx,dy) meets
// within length, climbing dz per unit: one-sided lines, and two-sided ones
// where the ray passes above the far ceiling or below the far floor, at the
// current heights. side faces the ray's origin; section is as in wallSpan.
bool firstSolidWall(float x,float y,float z,float dx,float dy,float dz,float length,WallHit &hit) {
    std::vector<std::pair<float,int>> crossings;
    for(int i=0;i<numlines;++i) {
        const line_t &line=lines[i];
        float ax=units(line.v1->x),ay=units(line.v1->y),ex=units(line.v2->x)-ax,ey=units(line.v2->y)-ay;
        float det=dx*ey-dy*ex;if(std::abs(det)<1e-6f)continue;
        float ox=ax-x,oy=ay-y,t=(ox*ey-oy*ex)/det,u=(ox*dy-oy*dx)/det;
        if(t>0.01f&&t<length&&u>=0&&u<=1)crossings.push_back({t,i});
    }
    std::sort(crossings.begin(),crossings.end());
    for(auto [t,i]:crossings) {
        const line_t &line=lines[i];
        float ax=units(line.v1->x),ay=units(line.v1->y),ex=units(line.v2->x)-ax,ey=units(line.v2->y)-ay;
        int side=ex*(y-ay)-ey*(x-ax)>=0?1:0;
        const sector_t *front=side?line.backsector:line.frontsector,*back=side?line.frontsector:line.backsector;
        if(!front)continue;
        float at=z+dz*t;int section=-1;
        if(!back)section=0;
        else if(at>=ceilZ(back)&&!(front->ceilingpic==skyflatnum&&back->ceilingpic==skyflatnum))section=1;
        else if(at<=floorZ(back))section=2;
        if(section<0)continue;
        hit={i,side,section,t};return true;
    }
    return false;
}
float valueNoise(float x,float y,float cell,uint32_t seed) {
    x/=cell;y/=cell;int ix=(int)std::floor(x),iy=(int)std::floor(y);
    float fx=x-ix,fy=y-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
    float a=hashUnit(ix,iy,seed),b=hashUnit(ix+1,iy,seed),c=hashUnit(ix,iy+1,seed),d=hashUnit(ix+1,iy+1,seed);
    float top=a+(b-a)*fx,bottom=c+(d-c)*fx;
    return top+(bottom-top)*fy;
}
void impactsShutdown() {toxicWasteReset();clearImpactDents();resetEnvironment();smokeBatches.clear();quakeBlastParticles.clear();quakeBlastMesh.clear();fluidParticles.clear();fluidBursts.clear();fluidMarks.clear();wallDecals.clear();flatDecals.clear();debris.clear();scorches.clear();impactParticles.clear();gunPuffs.clear();}
} // namespace doom3d

#ifdef DOOM_TEST_DRIVER
#include "../settings_panel.h"
extern "C" void I_TestRocketFireView(int style){
    using namespace doom3d;
    settings.fluidWeapons=1;settings.fluidRocketFire=style;
    const auto &mask=fluidMasks[14];bool feathered=false;
    for(int y=0;y<mask.h;++y)for(int x=0;x<mask.w;++x){
        int i=y*mask.w+x;byte alpha=fluidMaskCoverage(14,i);
        float nx=(x+.5f)*2/mask.w-1,ny=(y+.5f)*2/mask.h-1;
        if(nx*nx+ny*ny>=1&&alpha)I_Error((char*)"Rounded rocket fire retained square corners");
        if(nx*nx+ny*ny<.5f&&alpha!=mask.alpha[i])I_Error((char*)"Rounded rocket fire lost its bright centre");
        feathered|=alpha>0&&alpha<mask.alpha[i];
        if(fluidMaskCoverage(18,i)!=fluidMasks[18].alpha[i])I_Error((char*)"Rounding rocket fire changed square muzzle fumes");
    }
    if(!feathered)I_Error((char*)"Rounded rocket fire has no soft rim");
    resetFluidEffects();fluidParticles.clear();rubbleParticles.clear();indoorSmoke.clear();
    const mobj_t &p=*players[displayplayer].mo;
    float a=p.angle*(2.0*doomPi/4294967296.0),fx=std::cos(a),fy=std::sin(a);
    float x=units(p.x)+fx*96,y=units(p.y)+fy*96,z=units(players[displayplayer].viewz);
    originalRocketParticle(x,y,z,style?14:15,false,{190/255.f,40/255.f,0},2,35,0,0,0,0,.7f);
    Uniforms camera{};camera.eye[0]=units(p.x);camera.eye[1]=units(p.y);camera.eye[2]=z;
    camera.forward[0]=fx;camera.forward[1]=fy;camera.right[0]=fy;camera.right[1]=-fx;camera.up[2]=1;
    drawFluidEffects(camera);
    size_t vertices=0;
    for(const auto &batch:effectBatches)for(const auto &v:batch.second){
        ++vertices;if(!(v.mode&MODE_SPRITE))I_Error((char*)"Rocket fire was interpreted as decorative scenery");
        if(v.red<.7f||v.green<.1f)I_Error((char*)"Rocket fire lost its warm tint");
    }
    if(vertices!=6)I_Error((char*)"Rocket fire fixture missing its billboard");
    mobj_t angled=p;angled.type=MT_ROCKET;angled.info=&mobjinfo[MT_ROCKET];angled.target=players[displayplayer].mo;angled.flags=MF_MISSILE;
    for(int vertical:{-8,8}){
        angled.momx=20*FRACUNIT;angled.momy=0;angled.momz=vertical*FRACUNIT;
        size_t first=fluidParticles.size();fluidProjectileFlight(angled);const auto &flare=fluidParticles[first];
        float length=std::sqrt(20.f*20+float(vertical*vertical));
        if(std::abs(flare.x-(units(angled.x)-31*20/length))>.001f||
           std::abs(flare.z-(units(angled.z)+1-31*vertical/length))>.001f)
            I_Error((char*)"Rocket exhaust setback did not follow upward/downward flight");
    }
    fluidParticles.clear();
    mobj_t rocket=p;rocket.type=MT_ROCKET;rocket.info=&mobjinfo[MT_ROCKET];rocket.target=players[displayplayer].mo;rocket.flags=MF_MISSILE;
    bool rear=std::getenv("DOOM_TEST_ROCKET_FIRE_REAR")!=nullptr;
    float flightX=rear?fx:fy,flightY=rear?fy:-fx;
    rocket.momx=fixed_t(flightX*20*FRACUNIT);rocket.momy=fixed_t(flightY*20*FRACUNIT);rocket.momz=0;
    for(int tick=0;tick<5;++tick){
        if(tick)tickFluidEffects();float side=-40+tick*20.f;
        rocket.x=fixed_t((x+flightX*side)*FRACUNIT);rocket.y=fixed_t((y+flightY*side)*FRACUNIT);rocket.z=fixed_t((z-5)*FRACUNIT);
        size_t first=fluidParticles.size();fluidProjectileFlight(rocket);
        for(size_t n=first;n<fluidParticles.size();++n){
            const auto &particle=fluidParticles[n];
            float behind=(units(rocket.x)-particle.x)*flightX+(units(rocket.y)-particle.y)*flightY;
            if(behind<21.99f)I_Error((char*)"Rocket fire overlaps the projectile body instead of its exhaust");
            if(std::abs(particle.z-(units(rocket.z)+1))>.001f)I_Error((char*)"Rocket plume was not lowered to the exhaust centre");
        }
    }
    drawFluidEffects(camera);
    size_t trailVertices=0;
    for(const auto *groups:{&effectBatches,&effectAddBatches})for(const auto &batch:*groups)for(const auto &v:batch.second){
        ++trailVertices;if(!(v.mode&MODE_SPRITE)||v.red<.7f)I_Error((char*)"Moving rocket trail lost sprite mode or fire colour");
    }
    if(trailVertices<60)I_Error((char*)"Moving rocket trail missing fading fire particles");
    printf("PASS rocket fire billboard: style %d, sprite mode prevents scenery flag collision, five-tick fading trail\n",style);
}
extern "C" void I_TestParticleBounces() {
    using namespace doom3d;
    // A solid boundary must reflect debris; an open doorway must admit it.
    {sector_t fixture[2]={};sector_t *original=sectors;
     vertex_t a={},b={};a.x=b.x=FRACUNIT;a.y=-10*FRACUNIT;b.y=10*FRACUNIT;
     line_t edge={};edge.v1=&a;edge.v2=&b;edge.dy=20*FRACUNIT;edge.frontsector=&fixture[0];
     line_t *boundary=&edge;for(auto &sec:fixture){sec.ceilingheight=64*FRACUNIT;sec.linecount=1;sec.lines=&boundary;}
     sectors=fixture;
     ImpactParticle p={};p.z=p.oz=32;p.vx=100;p.life=1;
     moveImpactParticle(p,.02f);
     if(p.x>=1||p.vx>=0)I_Error("Impact fragment crossed solid wall");
     p={};p.z=32;p.vx=100;p.life=1;edge.backsector=&fixture[1];
     moveImpactParticle(p,.02f);
     if(p.sector!=1||p.x<1.9f)I_Error("Impact fragment did not cross open portal");
     p={};p.z=32;p.vx=100;p.life=1;fixture[1].ceilingheight=16*FRACUNIT;
     moveImpactParticle(p,.02f);
     if(p.x>=1||p.vx>=0)I_Error("Impact fragment crossed closed door");
     for(int limit:{1,2}){
         p={};p.kind=5;p.life=1;p.wallBouncesLeft=limit;
         for(int hit=0;hit<=limit;++hit){
             p.x=0;p.z=32;p.vx=100;
             moveImpactParticle(p,.02f);
             if(hit<limit){
                 if(p.age>=p.life||p.vx>=0||p.vx<=-100||p.wallBouncesLeft!=limit-hit-1)
                     I_Error("Barrel spark failed to ricochet and lose speed");
             }else if(p.age<p.life)I_Error("Barrel spark exceeded wall bounce limit");
         }
     }
     fixture[1].ceilingheight=64*FRACUNIT;
     p={};p.kind=5;p.z=32;p.vx=100;p.life=1;p.wallBouncesLeft=2;
     moveImpactParticle(p,.02f);
     if(p.sector!=1||p.wallBouncesLeft!=2)I_Error("Open portal consumed spark bounce");
     sectors=original;}
    puts("PASS barrel sparks reflect once or twice, lose speed and cross open portals");
}
extern "C" void I_TestImpactOptions() {
    using namespace doom3d;
    I_TestParticleBounces();
    for(const auto &mask:fluidMasks){bool clear=false,covered=false;for(int i=0;i<mask.w*mask.h;++i){clear|=mask.alpha[i]==0;covered|=mask.alpha[i]>0;}if(!clear||!covered)I_Error("Fluid mask lost transparency");}
    resetFluidEffects();
    auto saveFluidParticles=fluidParticles;auto saveFluidMarks=fluidMarks;auto saveFluidBursts=fluidBursts;
    // This fixture verifies Fluid bursts. The default Quake blast replaces them.
    const auto savedQuake=settings.quakeRocketImpact;
    settings.quakeRocketImpact=0;
    int enabled=settings.fluidWeapons,rocketFire=settings.fluidRocketFire;
    fluidParticles.clear();fluidMarks.clear();fluidBursts.clear();settings.fluidWeapons=1;
    for(int style=0;style<2;++style)for(auto type:{MT_ROCKET,MT_PLASMA,MT_BFG}){
        settings.fluidRocketFire=style;
        mobj_t missile=*players[displayplayer].mo;missile.type=type;missile.target=players[displayplayer].mo;
        missile.flags=MF_MISSILE;missile.momx=20*FRACUNIT;missile.momy=0;missile.momz=8*FRACUNIT;
        missile.z=missile.floorz;missile.info=&mobjinfo[type];
        size_t count=fluidParticles.size();fluidProjectileFlight(missile);
        if(fluidParticles.size()<=count)I_Error("Missing Fluid projectile trail");
        if(type==MT_ROCKET){
            int fire=0;for(size_t i=count;i<fluidParticles.size();++i){
                const auto &p=fluidParticles[i];
                if(p.mask==13)I_Error("Original default disables flight smoke");
                if(std::abs(p.halfSize-2.5f/7.f)>.0001f||p.fadeTics!=p.life-1)I_Error("Original rocket particle scale/fade mismatch");
                if(p.mask==(style?14:15))++fire;
            }
            // Soft glow sparks share mask 12; the flare and four trail particles come first.
            if(fire<5||fire>6)I_Error("Rocket flare/trail style missing");
            if(missile.z!=missile.floorz||missile.momz!=8*FRACUNIT)I_Error("Rocket fire style changed projectile height or velocity");
            const auto &flare=fluidParticles[count];
            float length=std::sqrt(20.f*20+8.f*8);
            if(std::abs(flare.x-(units(missile.x)-31*20/length))>.001f||
               std::abs(flare.z-(units(missile.z)+1-31*8/length))>.001f)
                I_Error("Rocket exhaust setback did not follow its pitched flight direction");
            const auto &trail=fluidParticles[count+1];
            for(size_t i=count+1;i<count+5;++i){const auto &p=fluidParticles[i];
                if(p.life!=5||p.size!=25||p.growth!=-5||p.color!=trail.color)I_Error("Rocket differs from original Fluid trail timing/color");}

        }
        size_t marks=fluidMarks.size();fluidProjectileImpact(&missile);
        if(fluidBursts.empty())I_Error("Missing Fluid projectile impact");
        if(missile.subsector->sector->floorpic!=skyflatnum&&fluidMarks.size()<=marks)I_Error("Missing Fluid projectile scorch");
    }
    for(int i=0;i<80;++i)tickFluidEffects();
    if(!fluidParticles.empty()||!fluidBursts.empty())I_Error("Fluid projectile effects failed to expire");
    fluidParticles.clear();fluidBursts.clear();
    fluidRocketLaunch(players[displayplayer].mo);
    if(!fluidParticles.empty())I_Error("Non-original muzzle trail returned");
    fluidBursts.push_back({0,0,0,MT_ROCKET,0});
    tickFluidEffects();tickFluidEffects();
    int smoke=0,sparks=0;
    for(const auto &p:fluidParticles){
        if(!p.add){++smoke;if(p.color[0]!=30/255.f||p.life<20||p.life>30||p.growth<4.4f||p.growth>5)I_Error("Original impact smoke parameters differ");}
        if(p.fadeTics<0){++sparks;if(!p.add||p.growth>=0||p.life<36||p.life>39)I_Error("Original shrinking impact sparks differ");}
    }
    if(smoke!=2||sparks<30||sparks>40)I_Error("Original impact emission cadence differs");
    fluidParticles.clear();fluidBursts.clear();
    puts("PASS original rocket sizing, fade, shrinking sparks, smoke cadence and no extra muzzle trail");
    // Exercise a real map corner: the next face must share the same UV origin.
    bool wrapped=false;
    for(int i=0;i<numlines&&!wrapped;++i)for(int side=0;side<2&&!wrapped;++side)for(int part=0;part<3&&!wrapped;++part){
        WallSpan span;if(!wallSpan(lines[i],side,part,span)||span.texture<=0)continue;
        fluidMarks.clear();float len=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);
        addFluidMark(i,side,part,-1,false,len-1,(span.top+span.bottom)*.5f-span.anchor,5,.5f);
        if(fluidMarks.size()>1){wrapped=true;const auto first=fluidMarks.front();
            for(const auto &m:fluidMarks)if(m.flip!=first.flip||m.born!=first.born||m.mask!=first.mask)I_Error("Corner decal continuity lost");
        }
    }
    if(!wrapped)I_Error("Fluid decals failed to wrap map corners");
    fluidParticles.clear();fluidBursts.clear();fluidBursts.push_back({0,0,0,MT_PLASMA,0});
    tickFluidEffects();tickFluidEffects();
    if(fluidParticles.size()>10)I_Error("Plasma impact emitted lightning instead of sparks");
    settings.fluidWeapons=0;tickFluidEffects();if(!fluidMarks.empty())I_Error("Disabled Fluid effects left decals");
    settings.fluidWeapons=enabled;settings.fluidRocketFire=rocketFire;settings.quakeRocketImpact=savedQuake;
    fluidParticles=std::move(saveFluidParticles);fluidMarks=std::move(saveFluidMarks);fluidBursts=std::move(saveFluidBursts);
    puts("Fluid rocket/plasma/BFG trails, impacts, scorches, expiry and toggle passed.");
    int optionCount=0;
    Settings config;
      for(const char *key:{"material_rubble","progressive_glass","hidden_machinery","adjacent_reverb","blood_spray","live_readouts","worn_plates","window_streaks"}) {
          int count=0;
          for(auto &tab:optionTabs(config))for(auto &section:tab.sections)for(auto &option:section.options)
              if(!strcmp(option.key,key))++count;
          if(count!=1)I_Error("Missing or duplicate integrated option: %s",key);
      }
      readOption(config,"material_rubble",0);readOption(config,"progressive_glass",0);
      readOption(config,"hidden_machinery",0);readOption(config,"adjacent_reverb",0);
      if(config.materialRubble||config.progressiveGlass||config.hiddenMachinery||config.adjacentReverb)
          I_Error("Integrated feature toggles did not turn off");
      readOption(config,"material_rubble",1);readOption(config,"progressive_glass",1);
      readOption(config,"hidden_machinery",1);readOption(config,"adjacent_reverb",1);
      if(!config.materialRubble||!config.progressiveGlass||!config.hiddenMachinery||!config.adjacentReverb)
          I_Error("Integrated feature toggles did not turn on");
      int colorMode=settings.materialRubble;bool colored=false;
      for(int i=0;i<numlines&&!colored;++i)for(int part=0;part<3&&!colored;++part) {
          WallSpan span;if(!wallSpan(lines[i],0,part,span)||span.texture<=0)continue;
          float x=(span.a.x+span.b.x)*.5f,y=(span.a.y+span.b.y)*.5f,z=(span.bottom+span.top)*.5f;
          settings.materialRubble=1;auto tint=rubbleSurfaceColor(x,y,z);
          if(tint[0]-tint[2]<.15f)continue;
          settings.materialRubble=0;auto grey=rubbleSurfaceColor(x,y,z);
          if(grey!=std::array<float,3>{1,1,1})I_Error("Rubble color toggle did not restore grey");
          settings.materialRubble=1;
          if(tint!=rubbleSurfaceColor(x,y,z))I_Error("Rubble color changed when re-enabled");
          printf("PASS warm wall rubble tint %.3f %.3f %.3f and grey fallback\n",tint[0],tint[1],tint[2]);colored=true;
      }
      settings.materialRubble=colorMode;
      if(!colored)I_Error("Warm wall material not sampled in test map");
    readOption(config,"fluid_rocket_fire",0);
    if(config.fluidRocketFire!=0)I_Error("Soft rocket fire option not loaded");
    readOption(config,"fluid_rocket_fire",1);
    if(config.fluidRocketFire!=1)I_Error("Grainy rocket fire option not loaded");
    for(auto &tab:optionTabs(config))for(auto &section:tab.sections)for(auto &option:section.options)
        if(!strcmp(option.key,"door_sparks")||
           !strcmp(option.key,"gun_impacts")) {
            if(strcmp(tab.title,!strcmp(option.key,"gun_impacts")?"Combat":"Destruction"))I_Error("Impact/door option is in the wrong category");
            ++optionCount;
        }
    if(optionCount!=2)I_Error("Missing/duplicate Destruction options");
    readOption(config,"gun_impacts",0);
    if(config.gunImpacts)I_Error("Impact config keys not loaded");
    dropOldLevelImpacts();
    auto savedGunPuffs=gunPuffs;gunPuffs.clear();
    auto savedParticles=impactParticles;impactParticles.clear();
    auto savedDebris=debris;auto savedWalls=wallDecals;auto savedScorches=scorches;
    int gun=settings.gunImpacts,lights=settings.shootableLights;
    auto random=impactRandom;settings.shootableLights=0;debris.clear();wallDecals.clear();scorches.clear();
    bool tested=false;
    for(int i=0;i<numlines&&!tested;++i) {
        line_t &l=lines[i];WallSpan span;
        if(!wallSpan(l,0,0,span)||span.texture<=0)continue;
        fixed_t x=(fixed_t)((span.a.x+span.b.x)*.5f*FRACUNIT);
        fixed_t y=(fixed_t)((span.a.y+span.b.y)*.5f*FRACUNIT);
        fixed_t z=(fixed_t)((span.bottom+span.top)*.5f*FRACUNIT);
        settings.gunImpacts=0;wallImpact(&l,0,x,y,z);
        if(!impactParticles.empty()||!wallDecals.empty())I_Error("Disabled gun impacts emitted effects");
        settings.gunImpacts=1;wallImpact(&l,0,x,y,z);
        if(impactParticles.size()!=6||wallDecals.size()!=1)I_Error("Enabled gun impact burst missing");
        mobj_t puff={};puff.type=MT_PUFF;puff.x=x;puff.y=y;puff.z=z;
        if(!customGunPuff(&puff))I_Error("Enhanced hit left the original puff visible");
        puff.z+=24*FRACUNIT; // Stock puff rises after spawning; keep it replaced.
        if(!customGunPuff(&puff))I_Error("Rising original puff escaped replacement");
        puff.x+=100*FRACUNIT;
        if(customGunPuff(&puff))I_Error("Unrelated actor puff was hidden");
        tested=true;
    }
    if(!tested)I_Error("No wall for gun impact regression");
    {
        gunPuffs.clear();impactParticles.clear();
        mobj_t puff={};puff.type=MT_PUFF;
        puff.x=players[displayplayer].mo->x;puff.y=players[displayplayer].mo->y;puff.z=players[displayplayer].mo->z+32*FRACUNIT;
        settings.gunImpacts=0;solidBulletImpact(units(puff.x),units(puff.y),units(puff.z),1,0,0);
        if(!impactParticles.empty()||customGunPuff(&puff))I_Error("Disabled solid impact replaced classic puff");
        settings.gunImpacts=1;solidBulletImpact(units(puff.x),units(puff.y),units(puff.z),1,0,0);
        if(impactParticles.size()!=6||!customGunPuff(&puff))I_Error("Solid surface hit did not replace classic puff");
        solidBulletImpact(units(puff.x),units(puff.y),units(puff.z),1,0,0);
        if(impactParticles.size()!=6)I_Error("Solid callback duplicated existing wall effect");
        puff.z+=24*FRACUNIT;if(!customGunPuff(&puff))I_Error("Rising solid puff escaped replacement");
        puts("PASS solid hits replace legacy puffs, honor toggle and avoid duplicate wall bursts");
    }

    impactParticles.clear();debris.clear();wallDecals.clear();scorches.clear();
    for(int i=0;i<100;++i)uziImpact(units(players[displayplayer].mo->x),units(players[displayplayer].mo->y),32,0,0,1);
    if(impactParticles.size()>512)I_Error("Uzi effects exceeded particle budget");
    gunPuffs=std::move(savedGunPuffs);
    impactParticles=std::move(savedParticles);
    debris=std::move(savedDebris);wallDecals=std::move(savedWalls);scorches=std::move(savedScorches);
    settings.gunImpacts=gun;settings.shootableLights=lights;impactRandom=random;
    {
        auto saved=std::move(rubbleParticles);auto savedChunks=std::move(debris);auto savedVoxels=std::move(impactParticles);int chunks=settings.rocketChunks;settings.rocketChunks=1;
        for(int type:{MT_ROCKET,MT_BFG,MT_PLASMA,MT_TROOPSHOT,MT_HEADSHOT,MT_BRUISERSHOT,MT_FATSHOT,MT_ARACHPLAZ,MT_TRACER}){
            rubbleParticles.clear();rubbleImpact(type,0,0,0,0,0,1);
            if(rubbleParticles.empty())I_Error("Missing rubble projectile profile");
            if((type==MT_BFG||type==MT_BRUISERSHOT)&&rubbleParticles[0].color[1]!=1)I_Error("Missing green rubble tint");
            for(int t=0;t<60;++t)tickRubbleEffects();
            if(!rubbleParticles.empty())I_Error("Rubble effect did not expire");
        }
        for(int i=0;i<100;++i)rubbleImpact(MT_BFG,0,0,0,0,0,1);
        if(rubbleParticles.size()!=192)I_Error("Rubble particle cap failed");
        impactParticles.clear();
        auto *player=players[displayplayer].mo;float cx=units(player->x),cy=units(player->y),cz=units(player->z)+24;
        auto expected=rubbleSurfaceColor(cx,cy,cz);
        for(int i=0;i<12;++i)rubbleImpact(MT_ROCKET,cx,cy,cz,0,0,1);
        if(impactParticles.size()!=48)I_Error("Rocket chunk budget failed");
        for(const auto &p:impactParticles)if(p.kind!=4||p.color!=expected||p.size<3.5f||p.size>7)I_Error("Rocket chunk material or size failed");
        auto before=impactParticles.front();moveImpactParticle(impactParticles.front(),1.f/TICRATE);
        if(impactParticles.front().z==before.z)I_Error("Rocket chunk did not move");
        settings.rocketChunks=0;tickImpactParticles();
        if(!impactParticles.empty())I_Error("Rocket chunks toggle did not clear particles");
        impactParticles=std::move(savedVoxels);settings.rocketChunks=chunks;
        rubbleParticles=std::move(saved);debris=std::move(savedChunks);
        puts("PASS rocket voxel chunk material, cap, movement and toggle");
        puts("PASS rubble projectile profiles, expiration and shared 192 particle cap");
    }
    {
        auto saved=std::move(surfaceGlows);
        SurfaceGlow g{{0,0,0},{1,0,0},{0,1,1},gameSeconds(),3,24,units(sectors[0].ceilingheight),0,1};
        fixed_t height=sectors[0].ceilingheight;
        sectors[0].ceilingheight+=16*FRACUNIT;
        if(std::abs(surfaceGlowCenter(g).z-16)>0.01f)I_Error("Surface glow did not follow door height");
        sectors[0].ceilingheight=height;
        int rock=W_CheckNumForName((char*)"DIGROCK"),material=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
        auto &mesh=batches[material];auto oldMesh=std::move(mesh);auto oldSections=std::move(vertexSections[&mesh]);
        mesh.resize(3);mesh[0].y=-4;mesh[0].z=-4;mesh[1].y=4;mesh[1].z=-4;mesh[2].z=4;
        mesh.resize(6);mesh[3]=mesh[1];mesh[4]=mesh[0];mesh[5].x=3;mesh[5].y=0;mesh[5].z=-8;
        vertexSections[&mesh]={{~uint64_t(0),0,6,1}};
        auto folded=glowFacets(mesh,0,6);
        if(folded[0].fold[0]<=0)I_Error("Concave edge missed by heat mask");
        mesh[5].x=0;auto flat=glowFacets(mesh,0,6);
        if(flat[0].fold[0]!=0)I_Error("Flat triangulation edge glows");
        mesh[5].x=-3;auto convex=glowFacets(mesh,0,6);
        if(convex[0].fold[0]!=0)I_Error("Convex edge treated as a hot crevice");
        mesh[5].x=3;
        surfaceGlows={g};auto &overlay=effectAddBatches[surfaceGlowImage()];overlay.clear();drawSurfaceGlows();
        if(overlay.size()<=6)I_Error("Surface glow did not follow concave concrete edges");
        if(rubbleEmissionVertices.size()!=overlay.size()||rubbleEmissionVertices[0].green<=1)I_Error("Rubble missing HDR bloom source");
        g.color={.025f,.4f,1.f};surfaceGlows={g};overlay.clear();drawSurfaceGlows();
        if(overlay.size()!=mesh.size())I_Error("Plasma field did not cover surviving facets");
        for(const auto& v:overlay)if(v.mode!=2048u||v.sunV!=g.radius)I_Error("Plasma field lost local coordinates");
        for(int type:{MT_BFG,MT_ROCKET,MT_TRACER,MT_TROOPSHOT,MT_HEADSHOT,MT_FATSHOT,MT_BRUISERSHOT,MT_ARACHPLAZ}){
            bool thermal=type==MT_ROCKET||type==MT_TRACER||type==MT_TROOPSHOT||type==MT_HEADSHOT||type==MT_FATSHOT;
            g.weapon=type;g.color=type==MT_BFG?std::array<float,3>{.25f,1,.12f}:std::array<float,3>{1,.4f,.02f};
            if(type==MT_ARACHPLAZ)g.color={.025f,.4f,1.f};
            surfaceGlows={g};overlay.clear();drawSurfaceGlows();
            if(overlay.size()!=mesh.size()||effectBatches[surfaceGlowImage()].empty())I_Error("Monster impact fell back to legacy facets");
            if(type==MT_BFG&&overlay.size()!=mesh.size())I_Error("Weapon heat field lost concrete coverage");
            if(type==MT_ROCKET&&(overlay.empty()||effectBatches[surfaceGlowImage()].empty()))I_Error("Rocket missing molten edges or scorch");
            for(const auto& v:overlay)if(v.mode!=(2048u|(thermal?1024u:0u)))I_Error("Wrong projectile heat field profile");
        }
        overlay.clear();mesh.clear();vertexSections[&mesh].clear();drawSurfaceGlows();
        if(!overlay.empty()||!rubbleEmissionVertices.empty()||!effectBatches[surfaceGlowImage()].empty())I_Error("Surface glow remained over removed concrete");
        mesh=std::move(oldMesh);vertexSections[&mesh]=std::move(oldSections);
        surfaceGlows=std::move(saved);
        puts("PASS surface glow follows door height and surviving concrete only");
    }
    puts("Uzi impact toggles and particle budget passed.");
}

#endif

#include "../rewind_state.h"
namespace doom3d {
void rewindImpacts() {
 rewindToxicWaste();
 doomrewind::vector(impactDents);
 doomrewind::vector(wallDecals);doomrewind::vector(flatDecals);doomrewind::vector(debris);doomrewind::vector(scorches);
 doomrewind::vector(doorPanels);doomrewind::vector(doorShields);
 doomrewind::object(detachedDoorEdges,detachedDoorEdges.size()*48);REWIND_STATE(doorSupportTic);REWIND_STATE(impactRandom);
 doomrewind::vector(impactParticles);doomrewind::vector(gunPuffs);
 doomrewind::vector(fluidParticles);doomrewind::vector(rubbleParticles);doomrewind::vector(fluidBursts);
 doomrewind::vector(fluidMarks);doomrewind::vector(indoorSmoke);
 doomrewind::vector(quakeBlastParticles);
}
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestProtectedBulletMarks(int line,int side,float x,float y,float z){
    using namespace doom3d;
    auto marks=std::move(fluidMarks);auto walls=std::move(wallDecals);auto particles=std::move(impactParticles);
    int fluid=settings.fluidWeapons,gun=settings.gunImpacts;auto random=impactRandom;
    settings.fluidWeapons=settings.gunImpacts=1;
    wallImpact(&lines[line],side,fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT),fixed_t(z*FRACUNIT));
    if(!fluidMarks.empty()||!wallDecals.empty())I_Error("Protected wall accepted persistent bullet marks");
    if(impactParticles.empty())I_Error("Protected wall lost brief impact effects");
    auto &wall=lines[line];auto &art=sides[wall.sidenum[side]];
    int special=wall.special,mid=art.midtexture,top=art.toptexture,bottom=art.bottomtexture;
    wall.special=0;art.midtexture=R_TextureNumForName((char*)"GRAY1");art.toptexture=art.bottomtexture=0;
    wallImpact(&wall,side,fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT),fixed_t(z*FRACUNIT));
    if(fluidMarks.empty()||wallDecals.empty())I_Error("Ordinary wall lost its bullet marks");
    wall.special=special;art.midtexture=mid;art.toptexture=top;art.bottomtexture=bottom;
    Uniforms view{};view.projection[0]=view.projection[1]=1;drawFluidEffects(view);
    if(!fluidMarks.empty())I_Error("Existing bullet marks survived on a protected wall");
    settings.fluidWeapons=fluid;settings.gunImpacts=gun;impactRandom=random;
    fluidMarks=std::move(marks);wallDecals=std::move(walls);impactParticles=std::move(particles);
    puts("PASS protected wall: no persistent bullet marks, transient effects retained, ordinary wall marks retained");
}
#endif
