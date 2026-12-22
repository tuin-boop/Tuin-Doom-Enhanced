extern "C" {
#include "p_kamehameha.h"
#include "m_arcade.h"
}
// Original procedural energy artwork; no Dragon Ball textures or models.
static constexpr int kameImageBase=100000700;
static int kameImage(bool stripe){
 int lump=kameImageBase+(stripe?1:0),key=-1-lump;
 if(!images.count(key)){
  int width=64,height=stripe?4:64;std::vector<byte> pixels(width*height*2);
  for(int y=0;y<height;++y)for(int x=0;x<width;++x){
   float u=(x+.5f)*2/width-1,v=(y+.5f)*2/height-1;
   float distance=stripe?std::abs(u):std::hypot(u,v);
   float coverage=std::pow(std::max(0.f,1-distance),stripe?.55f:1.6f);
   pixels[2*(y*width+x)]=0;pixels[2*(y*width+x)+1]=byte(255*coverage);
  }
  images.emplace(key,upload(width,height,pixels.data()));
 }
 return lump;
}
static Vertex kameVertex(lab::Vec p,float u,float v,float alpha,std::array<float,3> color){
 Vertex out{p.x,p.y,p.z,u,v,alpha,MODE_SPRITE};out.red=color[0];out.green=color[1];out.blue=color[2];return out;
}
static void kameOrb(const Uniforms &camera,lab::Vec p,float radius,std::array<float,3> color,float alpha){
 auto& out=effectAddBatches[kameImage(false)];
 lab::Vec right{camera.right[0]*radius,camera.right[1]*radius,camera.right[2]*radius},up{camera.up[0]*radius,camera.up[1]*radius,camera.up[2]*radius};
 quad(out,kameVertex(p-right+up,0,0,alpha,color),kameVertex(p+right+up,64,0,alpha,color),
          kameVertex(p+right-up,64,64,alpha,color),kameVertex(p-right-up,0,64,alpha,color));
}
static void kameSmoke(const Uniforms &camera,lab::Vec p,float radius,float alpha){
 quakeBlastAssets();int lump=quakeTextureBase+1;const auto& im=images.at(-1-lump);auto& out=smokeBatches[lump];
 lab::Vec right{camera.right[0]*radius,camera.right[1]*radius,camera.right[2]*radius},up{camera.up[0]*radius,camera.up[1]*radius,camera.up[2]*radius};
 auto vertex=[&](lab::Vec at,float u,float v){auto q=kameVertex(at,u,v,alpha,{.28f,.38f,.46f});q.mode|=MODE_RGBA_EFFECT;return q;};
 quad(out,vertex(p-right+up,0,0),vertex(p+right+up,float(im.width),0),vertex(p+right-up,float(im.width),float(im.height)),vertex(p-right-up,0,float(im.height)));
}
static void kameRibbon(lab::Vec a,lab::Vec b,lab::Vec side,float startRadius,float endRadius,std::array<float,3> color,float alpha){
 auto& out=effectAddBatches[kameImage(true)];auto r=side*startRadius,s=side*endRadius;
 quad(out,kameVertex(a-r,0,0,alpha,color),kameVertex(a+r,64,0,alpha,color),kameVertex(b+s,64,4,alpha,color),kameVertex(b-s,0,4,alpha,color));
}
static lab::Vec kameMuzzle(const Uniforms &camera){
 return {camera.eye[0]+camera.forward[0]*30-camera.up[0]*9+camera.right[0]*3,
         camera.eye[1]+camera.forward[1]*30-camera.up[1]*9+camera.right[1]*3,
         camera.eye[2]+camera.forward[2]*30-camera.up[2]*9+camera.right[2]*3};
}
void drawKamehameha(const Uniforms &camera){
 doom_kame_view_t v{};if(camera.effects[2]!=0||!P_KamehamehaView(displayplayer,&v))return;
 float time=v.seconds,power=std::clamp(time/float(KAME_LAUNCH_SECONDS),0.f,1.f);
 auto muzzle=kameMuzzle(camera);lab::Vec end{v.end[0],v.end[1],v.end[2]},normal{v.normal[0],v.normal[1],v.normal[2]};
 const std::array<float,3> blue{.025f,.27f,1},cyan{.12f,.72f,1},white{.86f,.97f,1};
 if(v.phase==1){
  float radius=2+11*power,pulse=1+.06f*std::sin(time*28);
  kameOrb(camera,muzzle,radius*3.2f,blue,.22f+.2f*power);kameOrb(camera,muzzle,radius*1.6f,cyan,.7f);kameOrb(camera,muzzle,radius*pulse,white,1);
  // Inward trails gather into the sphere while two orbiting ribbons tighten.
  for(int i=0;i<54;++i){float f=std::fmod(time*(.4f+float(i%7)*.035f)+i*.618034f,1.f),angle=i*2.399963f+time*(i%2?1:-1)*1.8f;
   float r=radius+35*(1-f),up=std::sin(angle)*r,right=std::cos(angle)*r;
   lab::Vec p=muzzle+lab::Vec{camera.right[0]*right+camera.up[0]*up,camera.right[1]*right+camera.up[1]*up,camera.right[2]*right+camera.up[2]*up};
   kameOrb(camera,p,.4f+1.5f*f,cyan,.3f+.6f*f);
  }
  for(int orbit=0;orbit<2;++orbit)for(int n=0;n<40;++n){
   float a=n*2*doomPi/40+time*(orbit?3:-3),b=a+.14f,r=radius*(1.2f+.25f*orbit);
   lab::Vec u{camera.right[0],camera.right[1],camera.right[2]},w{camera.up[0],camera.up[1],camera.up[2]};
   auto p=muzzle+u*(std::cos(a)*r)+w*(std::sin(a)*r),q=muzzle+u*(std::cos(b)*r)+w*(std::sin(b)*r);
   kameRibbon(p,q,w,.3f+power*.4f,.3f+power*.4f,cyan,.8f);
  }
 }else if(v.phase==2){
  float travel=std::clamp((time-float(KAME_LAUNCH_SECONDS))/float(KAME_IMPACT_SECONDS-KAME_LAUNCH_SECONDS),0.f,1.f);
  auto head=muzzle+(end-muzzle)*travel;auto direction=lab::normalized(head-muzzle);
  lab::Vec side=lab::cross(direction,{camera.forward[0],camera.forward[1],camera.forward[2]});
  if(lab::length(side)<.01f)side={camera.right[0],camera.right[1],camera.right[2]};side=lab::normalized(side);
  auto other=lab::normalized(lab::cross(direction,side));float length=lab::length(head-muzzle);
  if(length>1)for(int i=0;i<24;++i){float a=i/24.f,b=(i+1)/24.f;auto p=muzzle+(head-muzzle)*a,q=muzzle+(head-muzzle)*b;
   float size=9+22*b,wave=1+.05f*std::sin(time*32-b*40);
   for(auto axis:{side,other}){kameRibbon(p,q,axis,9+22*a,size,blue,.25f);kameRibbon(p,q,axis,(4+10*a)*wave,(4+10*b)*wave,cyan,.65f);kameRibbon(p,q,axis,2+4*a,2+4*b,white,1);}
  }
  kameOrb(camera,muzzle,24,cyan,.8f);kameOrb(camera,muzzle,11,white,1);
  kameOrb(camera,head,50,blue,.5f);kameOrb(camera,head,29,cyan,.9f);kameOrb(camera,head,16,white,1);
  for(int i=0;i<60;++i){float f=std::fmod(time*.8f+i*.618034f,1.f),angle=i*2.399963f+time*8;
   auto p=muzzle+(head-muzzle)*f+side*(std::cos(angle)*20)+other*(std::sin(angle)*20);
   kameOrb(camera,p,1.3f,cyan,.8f);
  }
 }else{
  float age=std::max(0.f,time-float(KAME_IMPACT_SECONDS)),fade=std::clamp((float(KAME_END_SECONDS)-time)/2.f,0.f,1.f);
  auto at=end+normal*5;
  kameOrb(camera,at,65+age*28,blue,.55f*fade);kameOrb(camera,at,40+age*18,cyan,.8f*fade);
  kameOrb(camera,at,28+age*10,white,std::exp(-age*3)*1.5f);
  lab::Vec right{camera.right[0],camera.right[1],camera.right[2]},up{camera.up[0],camera.up[1],camera.up[2]};
  for(int ring=0;ring<3;++ring){float r=age*160-ring*28;if(r<=0)continue;float alpha=std::clamp(1-r/300,0.f,1.f)*fade;
   for(int n=0;n<64;++n){float a=n*2*doomPi/64,b=(n+1)*2*doomPi/64;
    kameRibbon(at+right*(std::cos(a)*r)+up*(std::sin(a)*r),at+right*(std::cos(b)*r)+up*(std::sin(b)*r),up,2.5f,2.5f,cyan,alpha);
   }
  }
  for(int i=0;i<20;++i){float a=i*2.399963f,r=15+age*(15+i%7*4);
   kameSmoke(camera,at+lab::Vec{std::cos(a)*r,std::sin(a)*r,age*16+(i%5)*8.f},18+age*12,std::min(1.f,age*2)*fade*.24f);
  }
  for(int i=0;i<96;++i){float a=i*2.399963f,z=((i*37)%97)/48.f-1,r=std::sqrt(std::max(0.f,1-z*z));
   auto p=at+lab::Vec{std::cos(a)*r,std::sin(a)*r,z}*(age*(55+(i%13)*7));p.z-=age*age*10;
   kameOrb(camera,p,2.5f*(1-age/4),i%3?cyan:white,fade);
  }
 }
}
void kamehamehaLights(const Uniforms &camera){
 doom_kame_view_t v{};if(camera.effects[2]!=0||!P_KamehamehaView(displayplayer,&v))return;
 auto p=kameMuzzle(camera);float power=std::clamp(v.seconds/float(KAME_LAUNCH_SECONDS),0.f,1.f);
 if(v.phase==1)appendLight(p.x,p.y,p.z,90+150*power,.5f+power,{.08f,.5f,1},nullptr,0,true);
 else if(v.phase==2){
  float travel=std::clamp((v.seconds-float(KAME_LAUNCH_SECONDS))/float(KAME_IMPACT_SECONDS-KAME_LAUNCH_SECONDS),0.f,1.f);
  for(int i=0;i<4;++i){float f=travel*i/3;appendLight(p.x+(v.end[0]-p.x)*f,p.y+(v.end[1]-p.y)*f,p.z+(v.end[2]-p.z)*f,180,1.25f,{.08f,.55f,1},nullptr,0,true);}
 }else {float fade=std::max(0.f,1-(v.seconds-float(KAME_IMPACT_SECONDS))/float(KAME_END_SECONDS-KAME_IMPACT_SECONDS));
  appendLight(v.end[0]+v.normal[0]*8,v.end[1]+v.normal[1]*8,v.end[2]+v.normal[2]*8,420,2.5f*fade,{.15f,.65f,1},nullptr,0,true);
 }
}
#ifdef DOOM_TEST_DRIVER
static double kameTestClock;
static unsigned kameLivePhases;static size_t kameLiveCuts;
static double kameTestAudio(int operation,double seconds){if(operation==0)kameTestClock=seconds;else if(operation==2)kameTestClock=-1;return kameTestClock;}
extern "C" void P_MovePsprites(player_t*);
extern "C" void G_BuildTiccmd(ticcmd_t*);
extern "C" boolean* mousebuttons;
extern "C" int p_runaux;
extern "C" void P_UnsetThingPosition(mobj_t*);
extern "C" void P_SetThingPosition(mobj_t*);
extern "C" mobj_t* P_SpawnMobj(fixed_t,fixed_t,fixed_t,mobjtype_t);
extern "C" void P_RemoveMobj(mobj_t*);
extern "C" void SV_FinishDestruction();
extern "C" void A_FireBFG(player_t*,pspdef_t*);
extern "C" void I_TestKamehameha(){
 auto& p=players[0];
 if(getenv("DOOM_KAME_LIVE")){
  p.cheats|=CF_GODMODE;kameLivePhases=0;kameLiveCuts=SV_MapWorld()->cutCount();
  if(!P_KamehamehaEnabled(&p))P_KamehamehaToggle(&p);
  p.readyweapon=wp_bfg;p.pendingweapon=wp_nochange;p.cmd.buttons=0;P_MovePsprites(&p);
  p.cmd.buttons=BT_ATTACK;P_MovePsprites(&p);p.cmd.buttons=0;return;
 }
 auto savedAudio=R_KamehamehaAudio;R_KamehamehaAudio=kameTestAudio;
 auto start=[&](bool quick=false){
  if(!P_KamehamehaEnabled(&p))P_KamehamehaToggle(&p);
  p.readyweapon=wp_bfg;p.pendingweapon=wp_nochange;p.cmd.buttons=0;P_MovePsprites(&p);
  p.cmd.buttons=BT_ATTACK|(quick?BT_ROMERO_ALT:0);P_MovePsprites(&p);p.cmd.buttons=0;
 };
 start();doom_kame_view_t v{};const char* preview=getenv("DOOM_KAME_PREVIEW_TIME");
 if(preview){kameTestClock=atof(preview);P_MovePsprites(&p);SV_FinishDestruction();return;}
 int cells=p.ammo[am_cell];auto cuts=SV_MapWorld()->cutCount();
 auto step=[&](double time,int phase){kameTestClock=time;P_MovePsprites(&p);if(P_KamehamehaView(0,&v)!=(phase!=0)||(phase&&v.phase!=phase))I_Error("Kamehameha cue mismatch at %.3f",time);};
 step(4,1);step(8.239,1);step(KAME_LAUNCH_SECONDS,2);
 if(SV_MapWorld()->cutCount()!=cuts)I_Error("Kamehameha carved before impact cue");
 // Exercise every beam tick while translating and sweeping aim. The launch
 // target must stay fixed, and pending excavation must also remain empty.
 auto launch=v;auto savedX=p.mo->x,savedY=p.mo->y;auto savedAngle=p.mo->angle;
 auto* beamBarrel=P_SpawnMobj(fixed_t((v.start[0]+v.direction[0]*24)*FRACUNIT),
  fixed_t((v.start[1]+v.direction[1]*24)*FRACUNIT),fixed_t(v.start[2]*FRACUNIT),MT_BARREL);
 beamBarrel->z-=beamBarrel->height/2;
 int barrelHealth=beamBarrel->health;auto* barrelState=beamBarrel->state;
 for(int i=1;i<=200;++i){
  P_UnsetThingPosition(p.mo);
  p.mo->x=savedX+fixed_t(std::sin(i*.15)*48*FRACUNIT);
  p.mo->y=savedY+fixed_t(std::cos(i*.15)*48*FRACUNIT);
  P_SetThingPosition(p.mo);p.mo->angle=savedAngle+angle_t(i*0x07000000u);
  step(KAME_LAUNCH_SECONDS+(KAME_IMPACT_SECONDS-KAME_LAUNCH_SECONDS-.01)*i/200,2);
  SV_FinishDestruction();
  if(SV_MapWorld()->cutCount()!=cuts)I_Error("Moving beam carved early at %.3f",v.seconds);
  if(beamBarrel->health!=barrelHealth||beamBarrel->state!=barrelState)I_Error("Moving beam damaged barrel before final explosion at %.3f",v.seconds);
  for(int axis=0;axis<3;++axis)if(v.end[axis]!=launch.end[axis])I_Error("Moving beam changed locked target");
 }
 P_RemoveMobj(beamBarrel);
 P_UnsetThingPosition(p.mo);p.mo->x=savedX;p.mo->y=savedY;P_SetThingPosition(p.mo);p.mo->angle=savedAngle;
 puts("PASS moving beam: 200 position/aim changes, no early terrain or barrel damage, target stayed fixed");
 step(KAME_IMPACT_SECONDS-.001,2);
 if(SV_MapWorld()->cutCount()!=cuts)I_Error("Kamehameha impact occurred early");
 step(KAME_IMPACT_SECONDS,3);SV_FinishDestruction();
 if(v.distance>=2048||SV_MapWorld()->cutCount()!=cuts+1)I_Error("Kamehameha must excavate exactly one impact volume");
 const auto& ball=SV_MapWorld()->damageCuts().back();
 if(ball.stretch!=1||ball.radius<=64)I_Error("Kamehameha blast was stretched into a tunnel or lost its large radius");
 lab::Vec expected{v.end[0]-v.normal[0]*ball.radius*.4f,v.end[1]-v.normal[1]*ball.radius*.4f,v.end[2]-v.normal[2]*ball.radius*.4f};
 if(lab::length(ball.center-expected)>.01f)I_Error("Kamehameha sphere moved away from locked impact");
 puts("PASS one large spherical impact: one cut, equal-axis radius, locked impact center");
 if(p.ammo[am_cell]!=cells)I_Error("Testing beam consumed cells");
 auto explosionCuts=SV_MapWorld()->cutCount();
 for(int i=1;i<=50;++i){p.mo->angle+=0x07000000u;step(KAME_IMPACT_SECONDS+(16-KAME_IMPACT_SECONDS)*i/50,3);SV_FinishDestruction();
  if(SV_MapWorld()->cutCount()!=explosionCuts)I_Error("Kamehameha repeated final excavation while turning");}
 p.mo->angle=savedAngle;step(KAME_END_SECONDS,0);
 // Right-click skips charging, seeks directly to the short beam sound,
 // then uses the same once-only spherical explosion with its synced cue.
 P_KamehamehaToggle(&p);p.mo->angle=savedAngle+ANG90;start(true);
 auto savedRight=mousebuttons[1];mousebuttons[1]=true;ticcmd_t rightCommand{};G_BuildTiccmd(&rightCommand);mousebuttons[1]=savedRight;
 if((rightCommand.buttons&(BT_ATTACK|BT_ROMERO_ALT))!=(BT_ATTACK|BT_ROMERO_ALT)||(p_runaux&1))I_Error("Right mouse did not select quick fire independently of tricks");
 if(std::abs(kameTestClock-(KAME_IMPACT_SECONDS-.75f))>.001)I_Error("Quick beam audio did not skip charge");
 step(KAME_IMPACT_SECONDS-.75f,2);auto quickLaunch=v;auto quickCuts=SV_MapWorld()->cutCount();
 p.cmd.buttons=BT_ATTACK|BT_ROMERO_ALT;
 for(int i=1;i<=25;++i){p.mo->angle+=0x07000000u;step(KAME_IMPACT_SECONDS-.75f+.749f*i/25,2);SV_FinishDestruction();
  if(SV_MapWorld()->cutCount()!=quickCuts)I_Error("Quick laser carved before its explosion");
  for(int axis=0;axis<3;++axis)if(v.end[axis]!=quickLaunch.end[axis])I_Error("Quick laser target moved");}
 step(KAME_IMPACT_SECONDS,3);SV_FinishDestruction();
 if(SV_MapWorld()->cutCount()!=quickCuts+1||SV_MapWorld()->damageCuts().back().stretch!=1)I_Error("Quick explosion was not one sphere");
 step(KAME_IMPACT_SECONDS+.999f,3);step(KAME_IMPACT_SECONDS+1,0);
 for(int i=0;i<50;++i)step(KAME_IMPACT_SECONDS+1,0);
 if(SV_MapWorld()->cutCount()!=quickCuts+1||p.ammo[am_cell]!=cells)I_Error("Held quick fire repeated damage or used cells");
 p.cmd.buttons=0;p.mo->angle=savedAngle;
 puts("PASS right-click quick fire: input mapping, immediate laser, .75-second travel, single explosion, 1-second tail, held-button guard");
 P_KamehamehaToggle(&p);R_KamehamehaAudio=nullptr;start(true);
 for(int i=0;i<24;++i)P_MovePsprites(&p);
 if(!P_KamehamehaView(0,&v)||v.phase!=2)I_Error("Silent quick beam ended too early");
 for(int i=0;i<4;++i)P_MovePsprites(&p);
 if(!P_KamehamehaView(0,&v)||v.phase!=3)I_Error("Silent quick beam missed its explosion");
 for(int i=0;i<40;++i)P_MovePsprites(&p);
 if(P_KamehamehaView(0,&v))I_Error("Silent quick attack did not finish");
 R_KamehamehaAudio=kameTestAudio;
 puts("PASS quick fire without audio device: short beam, explosion and ending");
 P_KamehamehaToggle(&p);start();step(2,1);p.pendingweapon=wp_pistol;P_MovePsprites(&p);
 if(P_KamehamehaView(0,&v))I_Error("Weapon change did not cancel energy attack");
 P_KamehamehaToggle(&p);p.pendingweapon=wp_nochange;
 netgame=true;P_KamehamehaToggle(&p);if(P_KamehamehaEnabled(&p))I_Error("Network game enabled energy cheat");netgame=false;
 demoplayback=true;P_KamehamehaToggle(&p);demoplayback=false;if(P_KamehamehaEnabled(&p))I_Error("Demo enabled energy cheat");
 int oldArcade=arcade_active;arcade_active=1;P_KamehamehaToggle(&p);arcade_active=oldArcade;if(P_KamehamehaEnabled(&p))I_Error("Scored mode enabled energy cheat");
 p.readyweapon=wp_bfg;p.ammo[am_cell]=p.maxammo[am_cell];int before=p.ammo[am_cell];A_FireBFG(&p,&p.psprites[ps_weapon]);
 if(p.ammo[am_cell]>=before)I_Error("Normal BFG did not return after cheat off");
 R_KamehamehaAudio=savedAudio;
 printf("Kamehameha cue checks: launch %.2f s, impact %.2f s, ending %.2f s; terrain %zu -> %zu cuts\n",double(KAME_LAUNCH_SECONDS),double(KAME_IMPACT_SECONDS),double(KAME_END_SECONDS),cuts,SV_MapWorld()->cutCount());
}
extern "C" float I_KamehamehaLiveTime(int finish){
 doom_kame_view_t v{};int active=P_KamehamehaView(0,&v);
 if(active&&!(kameLivePhases&(1u<<v.phase))){kameLivePhases|=1u<<v.phase;printf("LIVE Kamehameha phase %d at audio %.4f seconds\n",v.phase,v.seconds);}
 if(finish){if(kameLivePhases!=14||active||SV_MapWorld()->cutCount()<=kameLiveCuts)I_Error("Live Kamehameha audio/terrain timeline incomplete: mask %u active %d cuts %zu -> %zu",kameLivePhases,active,kameLiveCuts,SV_MapWorld()->cutCount());
  puts("PASS live Kamehameha original stereo audio, 8.24/14.09/17.28 cue sequence and terrain impact");}
 return active?v.seconds:kameLivePhases==14?float(KAME_END_SECONDS)+.1f:0;
}
#endif
