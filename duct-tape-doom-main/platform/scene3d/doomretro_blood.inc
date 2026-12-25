/* Doom Retro blood port. Adapted from Brad Harding's p_mobj.c P_SpawnBlood,
   P_SpawnMoreBlood, P_ZMovement and corpse-smear logic, and p_inter.c
   P_SpawnGibBlood. Copyright (C) 2013-2027 Brad Harding; GPL-3.0-or-later.
   Changes: render-only particles/private visual RNG, our 3D
   wall queries and sector-clipped BLD2 decals. See DOOM-RETRO-BLOOD.md.
   Included inside doom3d after bloodFloorSplat. */
struct RetroDrop {float x,y,z,oldx,oldy,oldz,vx,vy,vz;int state,tics,tint;bool flip;};
struct RetroSlide {float x,y;int remaining=512;float z=0,trailDistance=0;int trailTics=0,nextSpurt=0,spurts=0;};
static std::vector<RetroDrop> retroDrops;
struct RetroSplash {float x,y,z,born,strength;int tint;};
static std::vector<RetroSplash> retroSplashes;
static void retroSplash(float x,float y,float z,float strength,int tint){
    if(retroSplashes.size()>=96)retroSplashes.erase(retroSplashes.begin());
    retroSplashes.push_back({x,y,z,gameSeconds(),strength,tint});
}
static std::unordered_map<const mobj_t*,RetroSlide> retroSlides;
static unsigned retroLevel=~0u;
static int retroStyle=-1;
static int retroRandom(int low,int high){return low+int(randomRange(0,float(high-low+1)))%(high-low+1);}
static int retroSubRandom(){return retroRandom(0,255)-retroRandom(0,255);}
static int retroSpriteDimension(const mobj_t &m,int frame,bool width){
    if(m.sprite<0||m.sprite>=numsprites)return 0;
    const auto &sprite=sprites[m.sprite];if(frame<0||frame>=sprite.numframes)return 0;
    const Image &image=lumpImage(firstspritelump+sprite.spriteframes[frame].lump[0],false);
    return width?image.width:image.height;
}
static bool retroFloor(float x,float y,float maximum,const mobj_t *origin=nullptr){
    const sector_t *s=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector;
    if(floorZ(s)>maximum+.1f||s->floorpic==skyflatnum||(size_t(s-sectors)<sectorMist.size()&&sectorMist[s-sectors].liquid))return false;
    if(origin){float dx=x-units(origin->x),dy=y-units(origin->y),reach=std::hypot(dx,dy);WallHit hit;
        if(reach>.1f&&firstSolidWall(units(origin->x),units(origin->y),maximum+1,dx/reach,dy/reach,0,reach,hit))return false;}
    bloodFloorSplat(x,y,int(s-sectors),8,retroSubRandom()*(0x002C62C6u*(2.0*doomPi/4294967296.0)),1,false,gameSeconds(),BLOOD_SPLAT);
    return true;
}
#include "nash_gibs.inc"
static void retroBloodReset(){retroDrops.clear();nashGibs.clear();retroSplashes.clear();retroSlides.clear();retroLevel=r_levelserial;retroStyle=settings.bloodStyle;}
static void retroCheck(){if(retroLevel!=r_levelserial||retroStyle!=settings.bloodStyle)retroBloodReset();}
static void retroAdd(float x,float y,float z,float vx,float vy,float vz,int damage){
    int state=damage<9?S_BLOOD3:damage<=12?S_BLOOD2:S_BLOOD1;
    int tics=std::max(1,int(states[state].tics)-(state==S_BLOOD1?(retroRandom(0,255)&3):0));
    retroDrops.push_back({x,y,z,x,y,z,vx,vy,vz,state,tics,bloodSourceTint,bool(retroRandom(0,1))});
}
void retroBloodHit(const mobj_t *target,float x,float y,float z,float dx,float dy,int damage){
    if(!target||!bloodOn()||(target->flags&MF_NOBLOOD)||target->type==MT_SKULL||target->type==MT_BOSSBRAIN)return;
    retroCheck();BloodSourceScope tint(target);
    if(!settings.bloodSpray){retroFloor(x,y,units(target->floorz),target);return;}
    retroSplash(x,y,z,std::clamp(damage*.08f,.75f,2.f),bloodSourceTint);
    // P_SpawnBlood's count, graded momentum, reverse direction and spread.
    int blood=(std::max(0,damage)>>2)+1,count=std::min(blood,128);
    angle_t angle=R_PointToAngle2(0,0,fixed_t(dx*FRACUNIT),fixed_t(dy*FRACUNIT))+ANG180;
    // Pick a common side for the burst so it reads as a fan from this shot.
    // Keep the leading Retro drop on multi-drop hits and redirect a few followers.
    int roll=retroRandom(0,9);
    int fan=roll<4?std::min(5,(count+1)/2):0;
    float side=roll<2?-1.f:1.f;
    float lift=fan?randomRange(.6f,3.8f):0.f;
    float bottom=units(target->z),top=bottom+float(retroSpriteDimension(*target,0,false));
    for(int i=0;i<count;++i){
        int momentum=count==1?blood:blood-i*(blood-1)/(count-1);
        float vx=units(FixedMul(momentum*FRACUNIT/4,finecosine[angle>>ANGLETOFINESHIFT]));
        float vy=units(FixedMul(momentum*FRACUNIT/4,finesine[angle>>ANGLETOFINESHIFT]));
        float vz=float(2+momentum/6);
        if(i>=count-fan){
            float lateral=side*randomRange(1.9f,3.6f)*std::clamp(1.f+damage*.012f,1.f,1.55f);
            float along=randomRange(-1.3f,1.1f);
            vx=along*dx-lateral*dy;
            vy=along*dy+lateral*dx;
            vz=lift+randomRange(-.8f,.8f);
        }
        retroAdd(x+retroRandom(-2,2),y+retroRandom(-2,2),std::clamp(z+retroSubRandom()/64.f,bottom,top),
                 vx,vy,vz,damage);
        angle+=retroSubRandom()*0x002C62C6u;
    }
}
// Only direct shots carry blood past a living monster. Reuse followers so
// shotgun volleys keep the normal particle budget and the first impact drop.
static void retroShotHit(const mobj_t *target,float x,float y,float z,float dx,float dy,float slope,int damage){
    size_t first=retroDrops.size();
    retroBloodHit(target,x,y,z,dx,dy,damage);
    if(retroDrops.size()<=first+1||target->health<=0||!(target->flags&MF_COUNTKILL))return;
    if(randomRange(0,1)>=std::min(.34f,.10f+.012f*damage))return;
    int count=damage>=12&&retroDrops.size()>=first+3?2:1;
    float speed=randomRange(13.f,19.f),spread=randomRange(-.08f,.08f);
    for(int i=0;i<count;++i){
        auto &d=retroDrops[retroDrops.size()-1-i];
        float side=spread+(i?randomRange(-.14f,.14f):0.f);
        // Trace from the hit, even when the monster is touching a wall.
        d.x=d.oldx=x;d.y=d.oldy=y;d.z=d.oldz=z;
        d.vx=speed*(dx-side*dy);d.vy=speed*(dy+side*dx);
        d.vz=speed*slope+randomRange(1.f,3.f);
        speed*=.8f;
    }
}
void retroBloodGib(const mobj_t &target){
    if(settings.bloodStyle!=1||!settings.bloodSpray||!bloodOn()||(target.flags&MF_NOBLOOD))return;
    retroCheck();BloodSourceScope tint(&target);
    float x=units(target.x),y=units(target.y),z=units(target.z);
    auto &slide=retroSlides[&target];
    slide.x=x;slide.y=y;slide.z=z;slide.trailDistance=0;slide.trailTics=TICRATE;
    slide.nextSpurt=retroRandom(2,3);slide.spurts=3;
    // Doom quarters collision height on death. Use the visible frame instead.
    float tall=std::clamp(float(retroSpriteDimension(target,target.frame&FF_FRAMEMASK,false)),6.f,64.f);
    float center=tall*randomRange(.38f,.62f);
    retroSplash(x,y,z+center,2,bloodSourceTint);
    // Keep an impact burst, with some fragments carried along by the blast.
    for(int i=0;i<30;++i){
        float angle=randomRange(0,2*doomPi),speed=randomRange(2,8);
        float carry=i%3==0?.65f:.15f;
        retroAdd(x,y,z+center+tall*randomRange(-.16f,.16f),
            std::cos(angle)*speed+carry*units(target.momx),
            std::sin(angle)*speed+carry*units(target.momy),
            randomRange(-8,8)+carry*units(target.momz),20);
        if(i<6&&nashGibsActive())spawnNashGib(retroDrops.back(),i);
    }
}
static void retroGibTrail(const mobj_t &m,RetroSlide &slide){
    if(!slide.trailTics)return;
    --slide.trailTics;
    float x=units(m.x),y=units(m.y),z=units(m.z);
    float dx=x-slide.x,dy=y-slide.y,dz=z-slide.z;
    slide.x=x;slide.y=y;slide.z=z;
    float distance=std::sqrt(dx*dx+dy*dy+dz*dz);
    // Sample actual travel, including airborne motion. Never bridge teleports.
    if(distance>64){slide.trailTics=0;return;}
    // Short pulses follow the breakup animation even if the body stops sliding.
    if(slide.spurts&&--slide.nextSpurt==0){
        BloodSourceScope tint(&m);
        float tall=std::clamp(float(retroSpriteDimension(m,m.frame&FF_FRAMEMASK,false)),6.f,64.f);
        float height=tall*randomRange(.42f,.75f);
        float angle=randomRange(0,2*doomPi),lift=randomRange(2.6f,5.2f);
        int drops=retroRandom(2,4);
        for(int i=0;i<drops;++i){
            float a=angle+randomRange(-.7f,.7f),speed=randomRange(.7f,2.4f);
            float carry=randomRange(.65f,.95f);
            retroAdd(x,y,z+height+tall*randomRange(-.09f,.09f),
                     carry*dx+speed*std::cos(a),carry*dy+speed*std::sin(a),
                     carry*dz+lift+randomRange(-.5f,.5f),16);
            auto &drop=retroDrops.back();
            drop.oldx-=dx;drop.oldy-=dy;drop.oldz-=dz;
        }
        --slide.spurts;slide.nextSpurt=retroRandom(3,5);
    }
    if(distance<.01f)return;
    slide.trailDistance+=distance;
    if(slide.trailDistance<5)return;
    int count=std::min(3,int(slide.trailDistance/5));
    slide.trailDistance=std::fmod(slide.trailDistance,5.f);
    BloodSourceScope tint(&m);
    float height=std::clamp(units(m.height)*.5f,2.f,8.f);
    for(int i=0;i<count;++i){
        float carry=randomRange(.15f,.45f);
        retroAdd(x,y,z+height,dx*carry+randomRange(-1.4f,1.4f),
                 dy*carry+randomRange(-1.4f,1.4f),dz*carry+randomRange(.6f,2.4f),12);
    }
}
void retroBloodKill(const mobj_t &target){
    if(settings.bloodStyle!=1||!bloodOn()||(target.flags&MF_NOBLOOD)||target.type==MT_SKULL||target.type==MT_BARREL)return;
    retroCheck();BloodSourceScope tint(&target);
    auto entry=retroSlides.emplace(&target,RetroSlide{units(target.x),units(target.y),512}).first;
    int radius=(retroSpriteDimension(target,0,true)>>1)+12;
    float x=units(target.x),y=units(target.y);
    if(!(target.flags&MF_SPAWNCEILING)){x+=retroRandom(-radius/3,radius/3);y+=retroRandom(-radius/3,radius/3);}
    int count=std::min(entry->second.remaining,retroRandom(150,200)+radius);
    for(int i=0;i<count;++i){int a=retroRandom(0,FINEANGLES-1);fixed_t r=retroRandom(0,radius)*FRACUNIT;if(retroFloor(x+units(FixedMul(r,finecosine[a])),y+units(FixedMul(r,finesine[a])),units(target.floorz),&target))--entry->second.remaining;}
}
void retroCorpseGibbed(mobj_t *target,mobj_t *barrel,int damage){
    if(!target)return;
    forgetFall(target);forgetRagdoll(target);
    if(settings.bloodStyle==1)retroBloodGib(*target);
    else {float dx=barrel?units(target->x-barrel->x):1,dy=barrel?units(target->y-barrel->y):0;
        float n=std::max(.01f,std::hypot(dx,dy));sprayKill(*target,dx/n,dy/n,4,-1,true,damage);}
}
void tickRetroBlood(){
    retroCheck();if(settings.bloodStyle!=1||!bloodOn()||!settings.bloodSpray){retroDrops.clear();retroSplashes.clear();retroSlides.clear();nashGibs.clear();return;}
    tickNashGibs();
    float now=gameSeconds();
    retroSplashes.erase(std::remove_if(retroSplashes.begin(),retroSplashes.end(),[&](const auto &s){return now<s.born||now-s.born>.55f;}),retroSplashes.end());
    for(auto &d:retroDrops){
        d.oldx=d.x;d.oldy=d.y;d.oldz=d.z;
        float h=std::hypot(d.vx,d.vy);WallHit hit;
        if(h>.01f&&firstSolidWall(d.x,d.y,d.z,d.vx/h,d.vy/h,d.vz/h,h,hit)){d.x+=d.vx*std::max(0.f,hit.t-.05f)/h;d.y+=d.vy*std::max(0.f,hit.t-.05f)/h;float z=d.z+d.vz*hit.t/h;
            int previous=bloodSourceTint;bloodSourceTint=d.tint;
            bloodWallSplat(hit,d.x,d.y,z,std::clamp(h*4,4.f,13.f),1,now,BLOOD_SPLAT,h>1.3f);
            bloodSourceTint=previous;
            retroSplash(d.x,d.y,z,.7f,d.tint);
            d.vx=d.vy=0;}
        else{d.x+=d.vx;d.y+=d.vy;}
        d.z+=d.vz;
        const sector_t *s=R_PointInSubsector(fixed_t(d.x*FRACUNIT),fixed_t(d.y*FRACUNIT))->sector;
        if(d.z<=floorZ(s)){
            int previous=bloodSourceTint;bloodSourceTint=d.tint;
            if(retroFloor(d.x,d.y,1e9f))retroSplash(d.x,d.y,floorZ(s)+.2f,.62f,d.tint);
            int x1=retroRandom(-5,5),y1=retroRandom(-5,5),x2,y2;
            do{x2=retroRandom(-5,5);}while(x2==x1);do{y2=retroRandom(-5,5);}while(y2==y1);
            retroFloor(d.x+x1,d.y+y1,1e9f);
            retroFloor(d.x-x2,d.y-y2,1e9f);
            bloodSourceTint=previous;d.state=S_NULL;continue;
        }
        if(d.z>ceilZ(s)){d.z=ceilZ(s);if(d.vz>0)d.vz=0;}
        d.vz=d.vz==0?-2.f:d.vz-1;
        if(--d.tics<=0){int next=states[d.state].nextstate;d.state=next>=S_BLOOD1&&next<=S_BLOOD3?next:S_NULL;if(d.state)d.tics=std::max(1,int(states[d.state].tics));}
    }
    retroDrops.erase(std::remove_if(retroDrops.begin(),retroDrops.end(),[](const RetroDrop &d){return d.state==S_NULL;}),retroDrops.end());
    if(!settings.bloodSpray)return;
    std::unordered_set<const mobj_t*> seen;
    for(int i=0;i<numsectors;++i)for(mobj_t *m=sectors[i].thinglist;m;m=m->snext){
        if(!(m->flags&MF_CORPSE)||(m->flags&MF_NOBLOOD)||m->type==MT_BARREL||m->type==MT_SKULL)continue;
        seen.insert(m);auto found=retroSlides.find(m);
        if(found==retroSlides.end()){retroSlides[m]={units(m->x),units(m->y),512};continue;}
        auto &slide=found->second;
        retroGibTrail(*m,slide);
        int amount=std::min(8,int((std::abs(units(m->momx))+std::abs(units(m->momy)))*4));
        if(m->z<=m->floorz&&amount&&slide.remaining){BloodSourceScope tint(m);int radius=std::max(1,retroSpriteDimension(*m,m->frame&FF_FRAMEMASK,true)>>1);
            for(int n=0;n<amount&&slide.remaining>0;++n){if(retroFloor(units(m->x)+retroRandom(-radius,radius),units(m->y)+retroRandom(-radius,radius),units(m->floorz)))--slide.remaining;}}
    }
    for(auto i=retroSlides.begin();i!=retroSlides.end();)if(!seen.count(i->first))i=retroSlides.erase(i);else ++i;
}
static void buildRetroBlood(const Uniforms &camera){
    retroCheck();if(settings.bloodStyle!=1||!settings.bloodSpray||!bloodOn())return;
    buildNashGibs(camera);
    // Short ballistic spray with stable variation, independent of frame rate.
    for(const auto &s:retroSplashes){
        float t=gameSeconds()-s.born;
        if(t<0||t>.55f)continue;
        float light=settings.litParticles?1.f:.38f+.62f*lighting(R_PointInSubsector(fixed_t(s.x*FRACUNIT),fixed_t(s.y*FRACUNIT))->sector);
        std::array<float,3> color={.87f*light,.012f,.008f};
        if(s.tint==1)color={.035f,.09f,.95f*light};
        if(s.tint==2)color={.035f,.74f*light,.015f};
        color=particleTint(s.x,s.y,s.z,color);
        for(int i=0;i<(s.strength>1?10:4);++i){
            float phase=i*2.4f+s.x*.37f+s.y*.81f;
            float radius=t*s.strength*(32+14*std::cos(phase*3));
            float x=s.x+radius*std::cos(phase),y=s.y+radius*std::sin(phase);
            float vz=std::sqrt(s.strength)*(42+18*std::sin(phase*4)),z=s.z+t*(vz-150*t);
            if(z<s.z-.1f)continue;
            float w=(.38f+.13f*std::cos(phase))*s.strength,h=w*(1+std::abs(vz-300*t)*.012f);
            auto v=[&](float u,float v){
                return Vertex{x+camera.right[0]*w*u+camera.up[0]*h*v,y+camera.right[1]*w*u+camera.up[1]*h*v,z+camera.right[2]*w*u+camera.up[2]*h*v,u,v,1,32768u,color[0],color[1],color[2]};
            };
            quad(particleVertices,v(-1,1),v(1,1),v(1,-1),v(-1,-1));
        }
    }
    for(const auto &d:retroDrops){
        const auto &state=states[d.state];if(state.sprite<0||state.sprite>=numsprites)continue;
        int frame=state.frame&FF_FRAMEMASK;if(frame>=sprites[state.sprite].numframes)continue;
        int lump=firstspritelump+sprites[state.sprite].spriteframes[frame].lump[0],key=0;
        const Image &image=bloodSpriteImage(lump,d.tint,key);
        float f=std::clamp(renderFraction,0.f,1.f),x=d.oldx+(d.x-d.oldx)*f,y=d.oldy+(d.y-d.oldy)*f,z=d.oldz+(d.z-d.oldz)*f;
        float light=lighting(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector);
        auto vertex=[&](float u,float v){float across=u-image.left;Vertex result={x+camera.right[0]*across,y+camera.right[1]*across,z+image.top-v,d.flip?image.width-u:u,v,light,MODE_SPRITE|MODE_RELIT|(d.flip?MODE_FLIPPED:0u)};result.sunU=-3;result.sunV=.67f;return result;};
        quad(batches[key],vertex(0,0),vertex(float(image.width),0),vertex(float(image.width),float(image.height)),vertex(0,float(image.height)));
    }
}
