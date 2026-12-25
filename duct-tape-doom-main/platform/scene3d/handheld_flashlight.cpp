// Native Quake-MDL asset adapter; no Quake VM or VR runtime is required.
#include "internal.h"
#include "handheld_flashlight.h"
#include "../../assets/flashlight/embedded.h"
#include <stdexcept>
namespace doom3d {
std::vector<Vertex> handheldFlashlightVertices,handheldFlashlightBeam;
GpuTextureRef handheldFlashlightTexture;
namespace {
using V=std::array<float,3>;
V add(V a,V b){for(int k=0;k<3;++k)a[k]+=b[k];return a;}
V sub(V a,V b){for(int k=0;k<3;++k)a[k]-=b[k];return a;}
V mul(V a,float b){for(float &v:a)v*=b;return a;}
float dot(V a,V b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
V unit(V a){return mul(a,1/std::max(.0001f,std::sqrt(dot(a,a))));}
V vec(const float *a){return {a[0],a[1],a[2]};}
struct ModelVertex {V p;float u,v;};
std::vector<std::array<ModelVertex,3>> mesh;
V origin{},axis{},right{},up{},lens{},previousForward{};
float yawMotion=0,pitchMotion=0,strafeMotion=0;
uint64_t motionClock=0;int motionTick=-1;unsigned level=~0u;bool active=false,lastHeadlamp=false;
#ifdef DOOM_TEST_DRIVER
float testMotionStep=-1;
#endif
constexpr float modelScale=3.2f,lensX=1.982f;
void load(){
 if(!mesh.empty())return;
 auto integer=[](size_t p){if(p+4>sizeof(handheld_mdl))throw std::runtime_error("Truncated flashlight model");int32_t v;memcpy(&v,handheld_mdl+p,4);return v;};
 auto real=[&](size_t p){int32_t bits=integer(p);float v;memcpy(&v,&bits,4);return v;};
 if(integer(0)!=0x4f504449||integer(4)!=6)throw std::runtime_error("Invalid flashlight MDL");
 int skins=integer(48),w=integer(52),h=integer(56),nv=integer(60),nt=integer(64);
 if(skins!=2||w!=256||h!=128||nv<1||nv>10000||nt<1||nt>10000)throw std::runtime_error("Unsupported flashlight model");
 size_t at=84;for(int s=0;s<skins;++s){if(integer(at)!=0)throw std::runtime_error("Grouped flashlight skin");at+=4+size_t(w)*h;}
 size_t st=at;at+=nv*12;size_t triangles=at;at+=nt*16;
 if(integer(at)!=0)throw std::runtime_error("Grouped flashlight pose");at+=4+24;
 if(at+size_t(nv)*4>sizeof(handheld_mdl))throw std::runtime_error("Truncated flashlight vertices");
 V scale={real(8),real(12),real(16)},offset={real(20),real(24),real(28)};
 for(int i=0;i<nt;++i){std::array<ModelVertex,3> tri;
  for(int c=0;c<3;++c){int index=integer(triangles+i*16+4+c*4);if(index<0||index>=nv)throw std::runtime_error("Invalid flashlight triangle");
   auto &v=tri[c];for(int k=0;k<3;++k)v.p[k]=handheld_mdl[at+index*4+k]*scale[k]+offset[k];
   int s=integer(st+index*12+4),t=integer(st+index*12+8);
   if(!integer(triangles+i*16)&&integer(st+index*12))s+=w/2;
   v.u=(s+.5f)/w;v.v=(t+.5f)/h;
  }mesh.push_back(tri);
 }
 SDL_Surface *png=SDL_LoadPNG_IO(SDL_IOFromConstMem(handheld_png,sizeof(handheld_png)),true);
 SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;
 if(png)SDL_DestroySurface(png);if(!rgba)throw std::runtime_error("Cannot decode flashlight texture");
 handheldFlashlightTexture=gpuCreateTexture(GpuFormat::RGBA8,rgba->w,rgba->h,rgba->pixels,rgba->pitch);SDL_DestroySurface(rgba);
}
V transform(V p){return add(origin,add(mul(axis,p[0]*modelScale),add(mul(right,-p[1]*modelScale),mul(up,p[2]*modelScale))));}
}
bool handheldFlashlightLight(float position[3],float direction[3]){
 if(!active)return false;std::copy(lens.begin(),lens.end(),position);std::copy(axis.begin(),axis.end(),direction);return true;
}
void handheldFlashlightPrepare(const Uniforms &camera){
 handheldFlashlightVertices.clear();handheldFlashlightBeam.clear();active=false;
 if(!worldPending||!flashlightOn||gamestate!=GS_LEVEL||!players[displayplayer].mo){motionClock=0;return;}
 try{load();}catch(const std::exception &e){I_Error("Handheld flashlight: %s",e.what());}
 V eye=vec(camera.eye),forward=unit(vec(camera.forward)),viewRight=unit(vec(camera.right)),viewUp=unit(vec(camera.up));
 float now=gameSeconds(),sway=settings.flashlightSway*.01f;
 // Use a continuous render clock for hand motion. Simulation interpolation
 // can repeat or retreat slightly at tick boundaries, and bullet time must
 // not make mouse-follow sticky. Only an actual rewind/level jump resets it.
 uint64_t clock=SDL_GetTicksNS();
 bool reset=lastHeadlamp!=flashlightHeadlamp||!motionClock||clock<motionClock||clock-motionClock>500000000ULL||level!=r_levelserial||leveltime<motionTick;
 float dt=reset?0:std::min(.05f,float((clock-motionClock)/1e9));
#ifdef DOOM_TEST_DRIVER
 if(!reset&&testMotionStep>=0)dt=testMotionStep;
#endif
 if(reset){yawMotion=pitchMotion=strafeMotion=0;previousForward=forward;level=r_levelserial;}
 motionClock=clock;motionTick=leveltime;lastHeadlamp=flashlightHeadlamp;
 bool frozen=paused||menuactive||I_Render3DSettingsOpen();
 if(frozen){dt=0;previousForward=forward;}
 float turn=std::atan2(dot(previousForward,viewRight),dot(previousForward,forward));
 float tilt=std::asin(std::clamp(dot(previousForward,viewUp),-.8f,.8f));
 float strafe=std::clamp(players[displayplayer].cmd.sidemove/50.f,-1.f,1.f);
 // Follow left/right input directly. A wide angular sweep is necessary:
 // from this low-right grip a small yaw still projects as a left-leaning
 // barrel in both directions. Keep the grip anchored instead of translating
 // it outwards and cancelling that visible change in barrel direction.
 // Remember the viewing direction briefly instead of amplifying per-frame
 // mouse velocity. This retains a gentle follow through a quick turn.
 float targetYaw=std::clamp((-turn*5.f+strafe*.3f)*sway,-.8f,.8f);
 float targetPitch=std::clamp(-tilt*2.f*sway,-.12f,.12f);
 float blend=1-std::exp(-dt/.19f);
 if(sway<=0)yawMotion=pitchMotion=strafeMotion=0;
 else {
  // Limit travel speed as well as smoothing it, in both directions. There
  // is no spring or overshoot, and the full left/right range stays intact.
  yawMotion+=std::clamp((targetYaw-yawMotion)*blend,-1.4f*dt,1.4f*dt);
  pitchMotion+=std::clamp((targetPitch-pitchMotion)*blend,-.6f*dt,.6f*dt);
  strafeMotion+=(strafe*.25f*sway-strafeMotion)*blend;
 }
 float follow=1-std::exp(-dt/.4f);
 previousForward=unit(add(previousForward,mul(sub(forward,previousForward),follow)));
 // Scale the finished pose so the slower follow timing stays unchanged.
 constexpr float swayAmount=.375f;
 float yaw=yawMotion*swayAmount*(yawMotion<0?.6f:1.f),pitch=pitchMotion*swayAmount;
#ifdef DOOM_TEST_DRIVER
 int pose=M_CheckParm((char*)"-renderflashlightswing");
 if(pose&&pose+1<myargc)yaw=std::clamp(float(atof(myargv[pose+1])),-1.f,1.f)*.9f;
#endif
 float bob=std::min(1.f,players[displayplayer].bob/(16.f*FRACUNIT));
 float wave=now*(2*doomPi*TICRATE/64.f);
 float lateral=swayAmount*(strafeMotion+.15f*sway*std::sin(wave)*bob);
 origin=add(eye,add(mul(viewRight,8.f+lateral),add(mul(forward,12),mul(viewUp,-11-swayAmount*.2f*sway*std::abs(std::sin(wave))*bob))));
 V aim=unit(add(forward,add(mul(viewRight,std::tan(yaw)),mul(viewUp,std::tan(pitch)))));
 axis=unit(sub(add(eye,mul(aim,256)),origin));right=unit(cross(axis,viewUp));up=unit(cross(right,axis));lens=transform({lensX,0,0});
 // Keep the head visible throughout the sweep. Otherwise the right-facing
 // pose projects below the bottom edge and looks like it never turns.
 V framed=sub(lens,eye);float depth=std::max(1.f,dot(framed,forward));
 float limit=.78f*depth/std::max(.1f,camera.projection[0]);
 float dx=std::clamp(dot(framed,viewRight),-limit,limit)-dot(framed,viewRight);
 float dz=std::max(0.f,-.75f*depth/std::max(.1f,camera.projection[1])-dot(framed,viewUp));
 V framing=add(mul(viewRight,dx),mul(viewUp,dz));origin=add(origin,framing);lens=add(lens,framing);
 if(flashlightHeadlamp){
  // Small symmetric head movement, independent of the tuned handheld grip.
  float hyaw=yawMotion*.08f+.006f*sway*std::sin(wave)*bob;
  float hpitch=pitchMotion*.15f+.004f*sway*std::sin(wave*2)*bob;
  axis=unit(add(forward,add(mul(viewRight,std::tan(hyaw)),mul(viewUp,std::tan(hpitch)))));
  lens=add(eye,add(mul(viewUp,6.f+.12f*sway*std::sin(wave*2)*bob),mul(forward,2.f)));
  right=unit(cross(axis,viewUp));up=unit(cross(right,axis));
 }
 V delta=sub(lens,eye);float distance=std::sqrt(dot(delta,delta));WallHit wall;
 if(distance>1&&firstSolidWall(eye[0],eye[1],eye[2],delta[0]/distance,delta[1]/distance,delta[2]/distance,distance,wall)){
  V safe=add(eye,mul(unit(delta),std::max(.5f,wall.t-1.5f)));origin=add(origin,sub(safe,lens));lens=safe;
 }
 active=true;
 struct Face {std::array<Vertex,3> v;float distance;};std::vector<Face> faces;faces.reserve(mesh.size());
 auto *sector=R_PointInSubsector(int(eye[0]*FRACUNIT),int(eye[1]*FRACUNIT))->sector;
 float ambient=.65f+.35f*std::clamp(lighting(sector),0.f,1.f);
 if(!flashlightHeadlamp)for(const auto &tri:mesh){V p[3]={transform(tri[0].p),transform(tri[1].p),transform(tri[2].p)};
  // Quake alias triangles use clockwise outward winding.
  V n=unit(cross(sub(p[2],p[0]),sub(p[1],p[0]))),middle=mul(add(add(p[0],p[1]),p[2]),1.f/3);
  if(dot(n,sub(eye,middle))<=0)continue;
  float shade=ambient*(.45f+.55f*std::max(0.f,dot(n,unit(add(mul(viewRight,-.4f),add(mul(forward,-.6f),mul(viewUp,.8f)))))));
  bool glass=tri[0].p[0]>lensX-.05f&&tri[1].p[0]>lensX-.05f&&tri[2].p[0]>lensX-.05f;
  if(glass)shade=1.35f;
  Face face;face.distance=dot(sub(middle,eye),forward);
  for(int c=0;c<3;++c){Vertex v{p[c][0],p[c][1],p[c][2],tri[c].u,tri[c].v,1,0};v.red=shade;v.green=shade;v.blue=shade;face.v[c]=v;}
  faces.push_back(face);
 }
 std::sort(faces.begin(),faces.end(),[](const Face &a,const Face &b){return a.distance>b.distance;});
 for(const auto &face:faces)handheldFlashlightVertices.insert(handheldFlashlightVertices.end(),face.v.begin(),face.v.end());
 // QuakeVR flashlight profile, in Doom units. Scene depth clips the
 // sides of both shells in the shaft pass, including moving geometry.
 if((settings.quakeVrRoomFog||settings.quakeVrLiquidFog)&&camera.effects[2]==0){
  float reach=360;WallHit stop;
  if(firstSolidWall(lens[0],lens[1],lens[2],axis[0],axis[1],axis[2],reach,stop))
   reach=std::max(1.f,stop.t-1);
  auto ease=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
  for(float angle:{10.f,22.f}){
   float slope=std::tan(angle*doomPi/180.f);
   Vertex rings[10][16];
   for(int j=0;j<16;++j){
    float a=j*doomPi/8;
    V radial=add(mul(right,std::cos(a)),mul(up,std::sin(a)));
    V normal=unit(sub(radial,mul(axis,slope)));
    for(int i=0;i<10;++i){
     float fraction=i*i/81.f,d=reach*fraction;
     V point=add(lens,add(mul(axis,d),mul(radial,(.415f*modelScale/.404f+d)*slope)));
     V delta=sub(point,eye);
     float facing=dot(normal,unit(delta));
     float intensity=.175f*(angle==10?1.f:.5f)*facing*facing*ease((std::sqrt(dot(delta,delta))-3.6f)/10.8f);
     intensity*=ease((1-fraction)/.35f)/(1+d/18.f);
     rings[i][j]={point[0],point[1],point[2],0,0,intensity,MODE_SUNBEAM,1.f,settings.classicFlashlight?.86f:.96f,settings.classicFlashlight?.62f:.86f};
     rings[i][j].sunU=1;
    }
   }
   for(int i=0;i<9;++i)for(int j=0;j<16;++j){
    int k=(j+1)%16;
    quad(handheldFlashlightBeam,rings[i][j],rings[i][k],rings[i+1][k],rings[i+1][j]);
   }
  }
  return;
 }
 // The additive mist pass reconstructs viewing rays from clip coordinates.
 // Send the lens offset, beam direction and central wall distance once per frame.
 if(settings.fog&&camera.effects[2]==0){
  float reach=360;WallHit stop;
  if(firstSolidWall(lens[0],lens[1],lens[2],axis[0],axis[1],axis[2],reach,stop))
   reach=std::max(1.f,stop.t);
  V offset=sub(lens,eye);
  auto corner=[&](float x,float y){
   Vertex v{x,y,0,axis[0],axis[1],axis[2],MODE_SCREEN,offset[0],offset[1],offset[2]};
   v.sunU=reach;v.sunV=settings.classicFlashlight?1.f:0.f;return v;
  };
  quad(handheldFlashlightBeam,corner(-1,1),corner(1,1),corner(1,-1),corner(-1,-1));
  return;
 }
 // A faint open cone from the actual lens, stopped at the first wall. Depth
 // testing also clips its sides against the room, monsters and door panels.
 float reach=180;WallHit hit;if(firstSolidWall(lens[0],lens[1],lens[2],axis[0],axis[1],axis[2],reach,hit))reach=std::max(1.f,hit.t-.5f);
 for(int ring=0;ring<6;++ring)for(int side=0;side<16;++side){
  auto beamVertex=[&](int r,int s){float t=reach*r/6.f,a=2*doomPi*s/16,radius=1.6f+t*.18f;
   V p=add(lens,add(mul(axis,t),add(mul(right,std::cos(a)*radius),mul(up,std::sin(a)*radius))));
   Vertex v{p[0],p[1],p[2],0,0,.012f*(1-t/std::max(1.f,reach)),0};v.red=1;v.green=.94f;v.blue=.78f;return v;};
  Vertex a=beamVertex(ring,side),b=beamVertex(ring,side+1),c=beamVertex(ring+1,side+1),d=beamVertex(ring+1,side);
  handheldFlashlightBeam.insert(handheldFlashlightBeam.end(),{a,b,c,a,c,d});
 }
}
void handheldFlashlightShutdown(){handheldFlashlightTexture.reset();handheldFlashlightVertices.clear();handheldFlashlightBeam.clear();mesh.clear();motionClock=0;motionTick=-1;active=false;level=~0u;}
}
#ifdef DOOM_TEST_DRIVER
extern "C" {
#include "g_game.h"
#include "p_run_replay.h"
extern boolean gamekeydown[];
extern int key_fire;
extern boolean *mousebuttons;
void P_FireWeapon(player_t*);
void P_MovePsprites(player_t*);
void G_BuildTiccmd(ticcmd_t*);
}
extern "C" void I_TestFlashlightAtmosphere(int mode){
 using namespace doom3d;
 settings.fog=mode!=0;settings.dust=1;flashlightOn=true;flashlightHeadlamp=mode==2;
}
extern "C" int I_TestHandheldFlashlight(){
 using namespace doom3d;
 if(!worldPending||gamestate!=GS_LEVEL||!players[displayplayer].mo)return 0;
 auto fail=[](const char *why){fprintf(stderr,"Handheld flashlight check: %s\n",why);return -1;};
 bool old=flashlightOn,oldHeadlamp=flashlightHeadlamp;float sway=settings.flashlightSway;
 const auto *player=players[displayplayer].mo;
 Uniforms eye{};eye.eye[0]=units(player->x);eye.eye[1]=units(player->y);eye.eye[2]=units(player->z)+41;
 eye.projection[0]=1;eye.projection[1]=1.6f;
 eye.forward[0]=1;eye.right[1]=-1;eye.up[2]=1;
 // Isolate indoor motes from sunlight, baked lights and the torch.
 auto savedParticles=std::move(particleVertices);
 int oldSun=settings.sun,oldDust=settings.dust;
 bool oldBake=bakedLightsActive;
 std::vector<int> levels;
 for(int i=0;i<numsectors;++i)levels.push_back(sectors[i].lightlevel);
 flashlightOn=false;settings.sun=0;bakedLightsActive=false;eye.fx2[0]=6;
 auto dustCount=[&](int level,int enabled){
  for(int i=0;i<numsectors;++i)sectors[i].lightlevel=level;
  settings.dust=enabled;particleVertices.clear();buildDust(eye);
  return particleVertices.size()/6;
 };
 auto dark=dustCount(32,1),disabled=dustCount(255,0),lit=dustCount(255,1);
 for(int i=0;i<numsectors;++i)sectors[i].lightlevel=levels[i];
 settings.sun=oldSun;settings.dust=oldDust;bakedLightsActive=oldBake;
 particleVertices=std::move(savedParticles);
 if(dark||disabled||!lit)return fail("room dust visibility");
 fprintf(stderr,"Dust motes: %zu lit, %zu dark, %zu disabled\n",lit,dark,disabled);
 flashlightOn=false;I_Render3DToggleFlashlight();settings.flashlightSway=100;handheldFlashlightPrepare(eye);
 int oldFog=settings.fog,oldRoom=settings.quakeVrRoomFog,oldLiquid=settings.quakeVrLiquidFog;
 for(int mask=1;mask<=3;++mask)for(int fog=0;fog<=1;++fog){
  settings.quakeVrRoomFog=mask&1;settings.quakeVrLiquidFog=(mask>>1)&1;
  settings.fog=fog;handheldFlashlightPrepare(eye);
  if(handheldFlashlightBeam.size()!=2*9*16*6||handheldFlashlightBeam.front().mode!=MODE_SUNBEAM)
   return fail("Either QuakeVR fog switch must draw exactly one pair of flashlight cones");
 }
 settings.quakeVrRoomFog=oldRoom;settings.quakeVrLiquidFog=oldLiquid;settings.fog=oldFog;handheldFlashlightPrepare(eye);
 if(mesh.size()!=2800||!handheldFlashlightTexture||handheldFlashlightVertices.empty()||handheldFlashlightBeam.empty())return fail("model, texture or visible beam missing");
 float lamp[3],direction[3];if(!handheldFlashlightLight(lamp,direction))return fail("missing lens light");
 auto projectX=[&](V p){V d=sub(p,vec(eye.eye));return dot(d,vec(eye.right))/std::max(.1f,dot(d,vec(eye.forward)));};
 auto screenHead=[&](){return projectX(lens);};
 testMotionStep=1.f/60;
 float lean[2]={};int side=0;
 for(int sign:{1,-1}){
  motionClock=0;eye.forward[0]=1;eye.forward[1]=0;eye.right[0]=0;eye.right[1]=-1;
  handheldFlashlightPrepare(eye);float home=screenHead(),peak=0,minimum=0,settled=0;
  float strongestLean=screenHead()-projectX(transform({-1.3648f,0,0}));
  for(int frame=1;frame<=180;++frame){
   // Deliberate fast turns retain both full poses; normal turns use much
   // less of the sweep after reducing sensitivity.
   float angle=sign*.75f*std::min(frame/12.f,1.f);
   eye.forward[0]=std::cos(angle);eye.forward[1]=std::sin(angle);eye.right[0]=eye.forward[1];eye.right[1]=-eye.forward[0];
   float before=yawMotion;
   handheldFlashlightPrepare(eye);float travel=-sign*(screenHead()-home);
   if(std::abs(yawMotion-before)>1.401f/60)return fail("sway exceeded gentle angular speed limit");
   float barrel=screenHead()-projectX(transform({-1.3648f,0,0}));
   if(-sign*barrel>-sign*strongestLean)strongestLean=barrel;
   {
    V d=sub(lens,vec(eye.eye));float z=dot(d,vec(eye.up))*eye.projection[1]/std::max(.1f,dot(d,vec(eye.forward)));
    if(z<-.751f||std::abs(screenHead())>.781f)return fail("head must remain visible in both sweep poses");
   }
   peak=std::max(peak,travel);if(frame>12)minimum=std::min(minimum,travel);settled=travel;
  }
  lean[side++]=strongestLean;
  fprintf(stderr,"Flashlight direct sweep %d: peak %.4f, minimum %.4f, settled %.4f\n",sign,peak,minimum,settled);
  float minimumTravel=sign==1?.048f:.08f;
  if(peak<minimumTravel||minimum<-.005f||std::abs(settled)>.025f)return fail("direct sweep needs visible travel and return without spring bounce");
 }
 fprintf(stderr,"Flashlight projected barrel lean: left %.4f, right %.4f\n",lean[0],lean[1]);
 if(lean[1]-lean[0]<.16f)return fail("barrel must visibly sweep in both directions at reduced amplitude");
 testMotionStep=-1;motionClock=0;
 for(const auto &v:handheldFlashlightVertices)if(!std::isfinite(v.x+v.y+v.z+v.red))return fail("invalid model vertices");
 boolean oldFire=gamekeydown[key_fire],oldR=gamekeydown['r'],oldAlt=mousebuttons[1];
 int oldAux=p_runaux;player_t savedPlayer=players[consoleplayer];
 gamekeydown[key_fire]=gamekeydown['r']=mousebuttons[1]=true;
 ticcmd_t cmd{};G_BuildTiccmd(&cmd);
 if((cmd.buttons&BT_ATTACK)||(p_runaux&3)||!(p_runaux&RUN_AUX_FLASHLIGHT_TOOL))return fail("fire and gesture input must be blocked");
 auto &p=players[consoleplayer];int ammo=p.ammo[am_clip];
 P_FireWeapon(&p);if(p.ammo[am_clip]!=ammo)return fail("blocked fire consumed ammo");
 p.cmd.buttons=BT_ATTACK;p.psprites[ps_weapon].state=&states[S_PISTOL1];p.psprites[ps_weapon].tics=1;
 P_MovePsprites(&p);
 if(p.psprites[ps_weapon].state!=&states[weaponinfo[p.readyweapon].readystate]||p.ammo[am_clip]!=ammo)return fail("delayed attack was not cancelled");
 boolean oldSlot=gamekeydown['3'];gamekeydown['3']=true;G_BuildTiccmd(&cmd);gamekeydown['3']=oldSlot;
 if(flashlightOn||(p_runaux&RUN_AUX_FLASHLIGHT_TOOL)||!(cmd.buttons&BT_CHANGE)||((cmd.buttons&BT_WEAPONMASK)>>BT_WEAPONSHIFT)!=wp_shotgun)return fail("number key must put flashlight away and select requested weapon");
 handheldFlashlightPrepare(eye);
 if(handheldFlashlightLight(lamp,direction)||!handheldFlashlightVertices.empty()||!handheldFlashlightBeam.empty())return fail("off must hide model, beam and light");
 G_BuildTiccmd(&cmd);if(!(cmd.buttons&BT_ATTACK)||(p_runaux&RUN_AUX_FLASHLIGHT_TOOL)||!(p_runaux&2))return fail("putting flashlight away must restore weapon input");
 I_Render3DToggleHeadlamp();motionClock=0;handheldFlashlightPrepare(eye);
 if(!flashlightOn||!flashlightHeadlamp||!handheldFlashlightVertices.empty()||handheldFlashlightBeam.empty()||!handheldFlashlightLight(lamp,direction))return fail("headlamp must retain beam and light without model");
 if(lamp[2]<=eye.eye[2]+3)return fail("headlamp must sit above eyes");
 G_BuildTiccmd(&cmd);
 if(!(cmd.buttons&BT_ATTACK)||(p_runaux&RUN_AUX_FLASHLIGHT_TOOL))return fail("headlamp must allow weapon input");
 gamekeydown['3']=true;G_BuildTiccmd(&cmd);gamekeydown['3']=oldSlot;
 if(!flashlightOn||!flashlightHeadlamp||!(cmd.buttons&BT_CHANGE))return fail("weapon selection must retain headlamp");
 if(!R_RunReplayLight||R_RunReplayLight()!=2)return fail("headlamp replay encoding");
 R_RunReplayView(0,1);if(!handheldFlashlightEquipped())return fail("legacy replay handheld mode");
 R_RunReplayView(0,2);if(!flashlightHeadlamp||handheldFlashlightEquipped())return fail("replay headlamp mode");
 I_Render3DToggleHeadlamp();if(flashlightOn)return fail("second hold must turn headlamp off");
 players[consoleplayer]=savedPlayer;p_runaux=oldAux;gamekeydown[key_fire]=oldFire;gamekeydown['r']=oldR;mousebuttons[1]=oldAlt;
 flashlightOn=old;flashlightHeadlamp=oldHeadlamp;settings.flashlightSway=sway;
 fprintf(stderr,"PASS handheld flashlight: bidirectional sway, weapon-number selection, fire/reload/gesture block, delayed-shot cancellation, ammo preservation and input restoration\n");
 return 1;
}
#endif
