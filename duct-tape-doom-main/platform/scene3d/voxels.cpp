#include "p_bosshealth.h"
#include "internal.h"
#include "blood_tint.h"
#include "../../linuxdoom-1.10/blood_translation.h"
#include "teleporter_preview.h"
#include "../mod_archive.h"
#include "../voxel_model.h"
#include <regex>
#include <memory>
#include <stdexcept>
namespace doom3d {
std::vector<VoxelInstance> voxelDraws,voxelMirrorDraws;
namespace {
std::unique_ptr<doommod::Archive> voxelArchive;
bool attempted=false;
struct Entry {std::string file;float angle=0;std::unique_ptr<doomvoxel::Model> model;int key=0;};
std::map<std::string,Entry> voxelEntries;
unsigned voxelMap=~0u;bool registered=false;
size_t meshBytes=0;
void registerVoxels() {
 if(registered||!voxelDetected())return;registered=true;
 std::map<std::string,std::string> files;
 for(const auto &n:voxelArchive->names())if(n.rfind("voxels/",0)==0&&n.size()>4&&n.substr(n.size()-4)==".kvx")files[n.substr(7,n.size()-11)]=n;
 if(gamemode==commercial)for(const auto &n:voxelArchive->names())if(n.rfind("filter/doom.id.doom2/voxels/",0)==0&&n.substr(n.size()-4)==".kvx")files[n.substr(28,n.size()-32)]=n;
 auto definitions=[&](const char *name){if(!voxelArchive->contains(name))return;
  std::string text=voxelArchive->text(name);text=std::regex_replace(text,std::regex(R"(/\*[\s\S]*?\*/|//[^\r\n]*)"),"");
  std::regex line(R"rx(([A-Za-z0-9_\[\]\\^]{5})\s*=\s*"([^"]+)"\s*\{([^}]*)\})rx");
  for(std::sregex_iterator i(text.begin(),text.end(),line),end;i!=end;++i){std::string key=(*i)[1],model=(*i)[2],props=(*i)[3];for(char &c:model)c=(char)tolower((unsigned char)c);for(char &c:key)c=(char)toupper((unsigned char)c);
   auto f=files.find(model);if(f==files.end())continue;Entry entry;entry.file=f->second;std::smatch a;if(std::regex_search(props,a,std::regex(R"(AngleOffset\s*=\s*(-?[0-9.]+))")))entry.angle=std::stof(a[1]);voxelEntries[key]=std::move(entry);
  }
 };
 definitions("voxeldef.txt");if(gamemode==commercial)definitions("filter/doom.id.doom2/voxeldef.txt");
 fprintf(stderr,"VoxelDoom detected: %zu model frames (Cheello). Native models; scripts are not executed.\n",voxelEntries.size());
}
void loadModel(Entry &e) {
 if(e.model)return;
 auto model=std::make_unique<doomvoxel::Model>(doomvoxel::decode(voxelArchive->read(e.file)));
 size_t bytes=model->faces.size()*sizeof(doomvoxel::Face)+model->texels.size();
 if(meshBytes+bytes>384*1024*1024)throw std::runtime_error("Voxel model cache exceeds 384 MB");
 meshBytes+=bytes;e.model=std::move(model);
}
void ensureTexture(Entry &e) {
 if(!e.key)e.key=-3000000; // Assigned below, independent of WAD lump keys.
 static int next=-3000001;if(e.key==-3000000)e.key=next--;
 if(images.count(e.key))return;
 const auto &m=*e.model;const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
 byte remap[256];
 for(int c=0;c<256;++c){int best=0,dist=INT_MAX;for(int i=0;i<256;++i){int d=0;for(int k=0;k<3;++k){int delta=int(m.palette[c*3+k])-pal[i*3+k];d+=delta*delta;}if(d<dist){dist=d;best=i;}}remap[c]=byte(best);}
 std::vector<byte> pixels(m.texels.size()),normals(m.texels.size());
 for(size_t i=0;i<m.texels.size();i+=2){pixels[i]=remap[m.texels[i]];pixels[i+1]=255;normals[i]=normals[i+1]=m.texels[i+1]?255:128;}
 images.emplace(e.key,upload(m.texWidth,m.texHeight,pixels.data(),0,0,nullptr,normals.data()));
}
}
bool prepareVoxelScan(int sprite,int frame,float angle) {
 if(!settings.voxelModels||!voxelDetected())return false;
 std::string key=sprnames[sprite];key+=char('A'+(frame&FF_FRAMEMASK));
 auto found=voxelEntries.find(key);if(found==voxelEntries.end())return false;
 try{
  auto &e=found->second;loadModel(e);ensureTexture(e);auto &m=*e.model;
  float cs=std::cos(angle),sn=std::sin(angle);
  float distance=std::max({float(m.size[0]),float(m.size[1]),float(m.size[2])})*1.2f+10;
  scanCamera.eye[1]=-distance;
  VoxelInstance v={e.key,e.key,{0,0,0,0},{m.size[0]*.5f,m.size[1]*.5f,m.size[2]*.5f,1},{cs,sn},{0,0},{0,0,0,0},{0,0,0,0},{MODE_SPRITE|MODE_VOXEL|0x40000000u,0,0xffffffffu,0}};
  v.localEye[0]=-sn*distance+v.pivotLight[0];v.localEye[1]=cs*distance+v.pivotLight[1];v.localEye[2]=v.pivotLight[2];
  scanVoxels.push_back(v);return true;
 }catch(const std::exception &e){I_Error("Monster scan voxel: %s",e.what());}
 return false;
}
std::vector<Vertex> voxelMesh(int key) {
 for(const auto &e:voxelEntries)if(e.second.key==key&&e.second.model){
  std::vector<Vertex> result;
  for(const auto &f:e.second.model->faces){
   int u=(f.axis+1)%3,v=(f.axis+2)%3;Vertex q[4];
   for(int n=0;n<4;++n){auto p=f.p;p[u]+=(n==1||n==2)?f.w:0;p[v]+=n>=2?f.h:0;
    q[n]={float(p[0]),float(p[1]),float(p[2]),float(f.tx+((n==1||n==2)?f.w:0)),float(f.ty+(n>=2?f.h:0)),0,0x80000000u};
    q[n].red=f.axis==0?float(f.sign):0;q[n].green=f.axis==1?float(f.sign):0;q[n].blue=f.axis==2?float(f.sign):0;
   }
   if(f.sign>0)quad(result,q[0],q[1],q[2],q[3]);else quad(result,q[3],q[2],q[1],q[0]);
  }return result;
 }return {};
}
bool voxelDetected() {
 if(attempted)return bool(voxelArchive);attempted=true;
 int arg=M_CheckParm((char*)"-voxeldoom");if(!arg)return false;
 if(arg+1>=myargc||myargv[arg+1][0]=='-')I_Error("-voxeldoom requires a PK3 path");
 try {
  auto a=std::make_unique<doommod::Archive>(myargv[arg+1]);
  if(!a->contains("voxeldef.txt")||!a->contains("voxels/possa.kvx")||!a->contains("zscript/cheellovox/cheellomonstersdoom1.zc"))throw std::runtime_error("Not a supported VoxelDoom pack");
  voxelArchive=std::move(a);
 }catch(const std::exception &e){I_Error("VoxelDoom: %s",e.what());}
 return bool(voxelArchive);
}
// The official NashGore voxel pack supplies airborne A and settled B frames.
// Keep these separate from VoxelDoom's actor namespace and mesh cache.
namespace {
std::array<Entry,20> nashFrames;
bool nashLoaded=false;
void prepareNashFrames(){
    int arg=M_CheckParm((char*)"-nashvoxels");
    if(!arg||nashLoaded)return;
    if(arg+1>=myargc||myargv[arg+1][0]=='-')I_Error("-nashvoxels requires the official voxel PK3");
    try{
        doommod::Archive pack(myargv[arg+1]);
        if(!pack.contains("voxeldef.txt")||!pack.contains("zscript.zc"))throw std::runtime_error("Expected NashGore official voxel pack");
        for(int i=0;i<20;++i){
            auto &e=nashFrames[i];
            e.file="voxels/gib"+std::to_string(i/2)+(i%2?"b.kvx":"a.kvx");
            auto model=doomvoxel::decode(pack.read(e.file));
            if(model.faces.empty()||model.faces.size()>4096||*std::max_element(model.size,model.size+3)>64)
                throw std::runtime_error("Invalid gib frame "+e.file);
            e.model=std::make_unique<doomvoxel::Model>(std::move(model));
        }
        nashLoaded=true;
        fprintf(stderr,"NashGore: 20 native gib frames loaded (Cheello). TuinBlood handles physics.\n");
    }catch(const std::exception &e){I_Error("NashGore voxels: %s",e.what());}
}
}
bool nashGibsActive(){return nashLoaded&&settings.voxelModels;}
void drawNashGib(int frame,int tint,float x,float y,float z,float yaw,float roll,const Uniforms &camera){
    if(!nashGibsActive()||frame<0||frame>=20||std::hypot(x-camera.eye[0],y-camera.eye[1])>1024)return;
    auto &entry=nashFrames[frame];ensureTexture(entry);
    auto &m=*entry.model;int key=entry.key;
    if(tint)bloodVoxelImage(images.at(key),key,tint,key,m.texels);
    auto &out=batches[key];
    auto sector=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector;
    float light=roomLightAt(x,y,sector,lighting(sector));
    float c=std::cos(yaw),s=std::sin(yaw),r=std::cos(roll),t=std::sin(roll);
    float scale=.65f,dx=(camera.eye[0]-x)/scale,dy=(camera.eye[1]-y)/scale;
    float pivotZ=frame%2?float(m.size[2]):m.pivot[2],dz=(camera.eye[2]-z)/scale;
    // Sample the rotated model centre. Resting frames pivot at the floor.
    float midZ=z+scale*(r*(pivotZ-.5f*m.size[2])-t*(.5f*m.size[1]-m.pivot[1]));
    StaticSample statics{};
    auto baked=bakedLightAt(x,y,midZ,sector,&statics);
    unsigned direction=packedStaticDirection(statics),lamp=packedLampTint(statics,light);
    float across=s*dx-c*dy;
    float eye[]={m.pivot[0]+c*dx+s*dy,m.pivot[1]+r*across-t*dz,pivotZ-t*across-r*dz};
    for(const auto &f:m.faces){
        if((eye[f.axis]-f.p[f.axis])*f.sign<=0)continue;
        int u=(f.axis+1)%3,v=(f.axis+2)%3;Vertex q[4];
        for(int n=0;n<4;++n){
            auto p=f.p;int du=(n==1||n==2)?f.w:0,dv=n>=2?f.h:0;
            p[u]+=du;p[v]+=dv;
            float a=p[0]-m.pivot[0],b=p[1]-m.pivot[1],h=pivotZ-p[2];
            float side=r*b+t*h;
            q[n]={x+scale*(c*a+s*side),y+scale*(s*a-c*side),z+scale*(r*h-t*b),
                  float(f.tx+du),float(f.ty+dv),light,MODE_SPRITE|MODE_VOXEL|MODE_RELIT};
            q[n].red=baked[0];q[n].green=baked[1];q[n].blue=baked[2];
            q[n].statics=direction;q[n].lampTint=lamp;
        }
        if(f.sign>0)quad(out,q[0],q[1],q[2],q[3]);else quad(out,q[3],q[2],q[1],q[0]);
    }
}
void prepareVoxelModels() {
 if(settings.voxelModels)prepareNashFrames();
 if(!settings.voxelModels||!voxelDetected())return;
 try {registerVoxels();if(voxelMap==r_levelserial)return;voxelMap=r_levelserial;
  // Preload every animation in each actor family already present on the map.
  // This avoids a disk read when a monster first turns or attacks.
  std::set<std::string> families;
  for(int i=0;i<numsectors;++i)for(mobj_t *m=sectors[i].thinglist;m;m=m->snext)if(m->sprite>=0&&m->sprite<NUMSPRITES)families.insert(sprnames[m->sprite]);
  for(auto &e:voxelEntries)if(families.count(e.first.substr(0,4))){loadModel(e.second);ensureTexture(e.second);}
 }catch(const std::exception &e){I_Error("VoxelDoom preload: %s",e.what());}
}
// Unknown models get one normal draw to establish bounds, never a guessed size.
int voxelFramePresent(const char *key){
 return settings.voxelModels && registered && voxelEntries.count(key);
}
int voxelCyberEnabled(){
 return settings.voxelModels && voxelDetected() && voxelEntries.count("CYBRF");
}
bool cyberMuzzle(const mobj_t &source,float &x,float &y,float &z){
 // VoxelDoom CYBRE/F. The firing frame includes a flash beyond the tube.
 if(source.type!=MT_CYBORG || !voxelCyberEnabled())return false;
 float angle=float(source.angle*(2.0*doomPi/4294967296.0));
 float c=std::cos(angle),s=std::sin(angle);
 x=units(source.x)+46*c-28*s;
 y=units(source.y)+46*s+28*c;
 z=units(source.z)+59;
 return true;
}
float actorVoxelRadius(int sprite,int frame){
 if(!settings.voxelModels||!voxelDetected()||sprite<0||sprite>=NUMSPRITES)return 0;
 std::string key=sprnames[sprite];key+=char('A'+(frame&FF_FRAMEMASK));
 auto it=voxelEntries.find(key);
 if(it==voxelEntries.end())return 0;
 if(!it->second.model)return 1e9f;
 const auto &m=*it->second.model;
 auto extent=[&](int i){return std::max(std::abs(m.pivot[i]),std::abs(float(m.size[i])-m.pivot[i]));};
 return std::hypot(extent(0),extent(1));
}
extern "C" int director_view_active;
bool firstPersonBody(const Uniforms &camera){
 const auto &player=players[displayplayer];
 return camera.forward[2]<-.48f && settings.voxelModels && settings.voxelBody &&
        !director_view_active && !r_photoactive && player.mo && player.health>0 &&
        player.mo->sprite==SPR_PLAY && !P_TinyActor(player.mo) &&
        voxelEntries.count("PLAYA")!=0;
}
bool drawVoxel(std::map<int,std::vector<Vertex>> &out,const mobj_t &thing,int sprite,int frame,angle_t facing,float x,float y,float z,float light,const std::array<float,3> &baked,unsigned statics,unsigned tint,const Uniforms &camera,bool body) {
 if(!settings.voxelModels||!voxelDetected()||sprite<0||sprite>=NUMSPRITES)return false;
 std::string key=sprnames[sprite];key+=char('A'+(frame&FF_FRAMEMASK));auto found=voxelEntries.find(key);
 if(found==voxelEntries.end())return false;
 try {
  Entry &entry=found->second;loadModel(entry);ensureTexture(entry);const auto &m=*entry.model;
  float angle=float(facing*(2.0*doomPi/4294967296.0))+(entry.angle+90)*doomPi/180;
  int imageKey=entry.key;
  int bloodTint=thing.type==MT_BLOOD?(thing.flags&MF_TRANSLATION)>>MF_TRANSSHIFT:0;
  if(bloodTint)bloodVoxelImage(images.at(entry.key),entry.key,bloodTint,imageKey,m.texels);
  if(thing.player&&((thing.flags&MF_TRANSLATION)>>MF_TRANSSHIFT)){
   imageKey=-20000000+entry.key*4-((thing.flags&MF_TRANSLATION)>>MF_TRANSSHIFT);
   if(!images.count(imageKey)){
   std::vector<byte> normals(m.texels.size());for(size_t i=0;i<normals.size();i+=2)normals[i]=normals[i+1]=m.texels[i+1]?255:128;
   playerColourImage(images.at(entry.key),entry.key,(thing.flags&MF_TRANSLATION)>>MF_TRANSSHIFT,imageKey,normals.data());
   }
  }
  float cs=std::cos(angle),sn=std::sin(angle);auto &vertices=out[imageKey];
  unsigned mode=MODE_SPRITE|MODE_VOXEL|(thing.flags&MF_SHADOW?MODE_FUZZ:0);
  bool full=frame&FF_FULLBRIGHT;if(!full)mode|=MODE_RELIT;
  bool eyes=settings.glowingEyes&&settings.voxelEyes&&(thing.flags&MF_COUNTKILL)&&thing.health>0;
  if(eyes)mode|=MODE_GLOWING_EYES;
  if(body){
   // PLAYA is mid-stride. Pair its forward boot with a mirrored copy
   // so both feet rest on the ground, independent of the attack pose.
   float eyeHeight=camera.eye[2]-z;
   float cut=m.pivot[2]-std::min(34.f,eyeHeight*.86f);
   float speed=std::min(1.f,std::hypot(units(thing.momx),units(thing.momy))/9.f);
   float phase=gameSeconds()*doomPi*4;
   float ahead=units(thing.momy)*camera.right[0]-units(thing.momx)*camera.right[1];
   float sideways=units(thing.momx)*camera.right[0]+units(thing.momy)*camera.right[1];
   float stride=std::max(1.f,std::hypot(ahead,sideways));
   for(int side:{-1,1}){
    float step=side*speed*std::sin(phase);
    float lift=std::max(0.f,side*speed*std::cos(phase));
    for(const auto &f:m.faces){
     int u=(f.axis+1)%3,v=(f.axis+2)%3;
     auto end=[&](int i){return f.p[i]+(u==i?f.w:v==i?f.h:0);};
     // Crop at the waist, the symmetry plane and the gap between the legs.
     // The extended weapon on PLAYA also reaches below the chest.
     if(end(2)<=cut||end(0)<=m.pivot[0]||end(1)<=m.pivot[1]-1)continue;
     if(f.p[1]>m.pivot[1]+10&&end(2)<m.pivot[2]-24)continue;
     Vertex q[4];
     for(int n=0;n<4;++n){
      auto p=f.p;
      p[u]+=(n==1||n==2)?f.w:0;p[v]+=n>=2?f.h:0;
      p[0]=std::max(p[0],m.pivot[0]);p[1]=std::max(p[1],m.pivot[1]-1);p[2]=std::max(p[2],cut);
      float height=m.pivot[2]-p[2],foot=std::clamp(1-height/23,0.f,1.f);
      float toe=p[1]-m.pivot[1];
      float hip=std::clamp((height-19.f)/4.f,0.f,1.f);
      float across=side*std::max(0.f,p[0]-m.pivot[0]+foot*(1.2f+.18f*toe)-2.f*hip);
      float forward=toe-9.5f-.25f*height-std::max(0.f,height-25.f)*1.3f+step*foot*5*ahead/stride;
      across+=step*foot*3*sideways/stride;
      q[n]={camera.eye[0]+camera.right[0]*across-camera.right[1]*forward,
            camera.eye[1]+camera.right[1]*across+camera.right[0]*forward,z+height+lift*foot*2,
            f.tx+(p[u]-f.p[u]),f.ty+(p[v]-f.p[v]),light,mode};
      q[n].red=baked[0];q[n].green=baked[1];q[n].blue=baked[2];q[n].statics=statics;q[n].lampTint=tint;
     }
     quad(vertices,q[0],q[1],q[2],q[3]);
    }
   }
   return true;
  }
  float scale=P_BossActorScale(&thing);
  float dx=(camera.eye[0]-x)/scale,dy=(camera.eye[1]-y)/scale;
  // Tilt around the world-space right axis after applying the pack's yaw.
  // Transform the eye inversely for correct face rejection on steep dives.
  bool tilt=thing.type==MT_ROCKET && (thing.flags&MF_MISSILE) && thing.momz;
  float dz=(camera.eye[2]-z)/scale,fx=0,fy=0,c=1,s=0;
  if(tilt){
   float yaw=float(thing.angle*(2.0*doomPi/4294967296.0));
   fx=std::cos(yaw);fy=std::sin(yaw);
   float horizontal=std::hypot(units(thing.momx),units(thing.momy));
   float speed=std::hypot(horizontal,units(thing.momz));
   c=horizontal/speed;s=units(thing.momz)/speed;
   float forward=dx*fx+dy*fy,shift=(c-1)*forward+s*dz;
   dx+=fx*shift;dy+=fy*shift;dz=c*dz-s*forward;
  }
  const float localEye[3]={cs*dx+sn*dy+m.pivot[0],sn*dx-cs*dy+m.pivot[1],m.pivot[2]-dz};
  if(!tilt&&scale==1&&!M_CheckParm((char*)"-cpuvoxels")){
   auto extent=[&](int i){return std::max(std::abs(m.pivot[i]),std::abs(float(m.size[i])-m.pivot[i]));};
   float radius=std::max(std::hypot(extent(0),extent(1)),extent(2));
   VoxelInstance instance={entry.key,imageKey,{x,y,z,radius},{m.pivot[0],m.pivot[1],m.pivot[2],light},{cs,sn},{0,0},
    {full?0:baked[0],full?0:baked[1],full?0:baked[2],0},{localEye[0],localEye[1],localEye[2],0},{mode,statics,tint,0}};
   (&out==&teleporterPreview.sprites?teleporterPreview.voxels:&out==&mirrorBatches?voxelMirrorDraws:voxelDraws).push_back(instance);return true;
  }
  // Reject invisible back faces before transforming or uploading any vertices.
  for(const auto &f:m.faces){if((localEye[f.axis]-f.p[f.axis])*f.sign<=0)continue;int u=(f.axis+1)%3,v=(f.axis+2)%3;Vertex q[4];
   for(int n=0;n<4;++n){auto p=f.p;p[u]+=(n==1||n==2)?f.w:0;p[v]+=n>=2?f.h:0;
    float lx=p[0]-m.pivot[0],ly=-(p[1]-m.pivot[1]);
    float wx=cs*lx-sn*ly,wy=sn*lx+cs*ly,wz=m.pivot[2]-p[2];
    if(tilt){
     float forward=wx*fx+wy*fy,shift=(c-1)*forward-s*wz;
     wx+=fx*shift;wy+=fy*shift;wz=c*wz+s*forward;
    }
    q[n]={x+scale*wx,y+scale*wy,z+scale*wz,float(f.tx+((n==1||n==2)?f.w:0)),float(f.ty+(n>=2?f.h:0)),light,mode};
    q[n].red=full?0:baked[0];q[n].green=full?0:baked[1];q[n].blue=full?0:baked[2];q[n].statics=statics;q[n].lampTint=tint;
   }
   if(f.sign>0)quad(vertices,q[0],q[1],q[2],q[3]);else quad(vertices,q[3],q[2],q[1],q[0]);
  }
  return true;
 }catch(const std::exception &e){I_Error("VoxelDoom model %s: %s",key.c_str(),e.what());}
 return false;
}
extern "C" void I_TestVoxelModels() {
 if(!voxelDetected())I_Error("Voxel test needs -voxeldoom");registerVoxels();size_t faces=0,eyes=0;
 for(auto &e:voxelEntries){loadModel(e.second);for(auto &f:e.second.model->faces){++faces;if(f.eye)++eyes;}}
 if(voxelEntries.size()<200||faces==0||eyes==0)I_Error("Incomplete voxel model decode");
 // Malformed assets must fail before allocating a model or reading past data.
 bool rejected=false;try{doomvoxel::decode(std::vector<uint8_t>(800,255));}catch(const std::exception&){rejected=true;}
 if(!rejected)I_Error("Malformed KVX accepted");
 printf("PASS VoxelDoom: %zu frames, %zu merged faces, %zu eye faces; malformed asset rejected; cache %zu bytes\n",voxelEntries.size(),faces,eyes,meshBytes);
}
#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestHitBloodColours(){
 if(!worldPending||gamestate!=GS_LEVEL||!players[displayplayer].mo)return 0;
 int oldStyle=settings.bloodStyle;auto oldDraws=std::move(voxelDraws);
 const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
 auto check=[&](const Image &image,int tint){double sum[3]={};int covered=0;
  for(size_t i=0;i<image.pixels.size();i+=2)if(image.pixels[i+1]){++covered;for(int c=0;c<3;++c)sum[c]+=pal[image.pixels[i]*3+c];}
  if(!covered)I_Error("Blood colour check has no visible texels");
  int dominant=tint==1?2:tint==2?1:0;
  for(int c=0;c<3;++c)if(c!=dominant&&sum[dominant]<=sum[c]*1.2)I_Error("Hit blood has wrong dominant colour (style %d, tint %d, RGB %.0f %.0f %.0f)",settings.bloodStyle,tint,sum[0],sum[1],sum[2]);
 };
 int sprite=states[mobjinfo[MT_BLOOD].spawnstate].sprite,voxelFrames=0;
 Uniforms camera{};camera.eye[0]=units(players[displayplayer].mo->x)+64;camera.eye[1]=units(players[displayplayer].mo->y)+64;camera.eye[2]=units(players[displayplayer].viewz)+32;
 for(int style:{0,1}){settings.bloodStyle=style;
  for(int type:{MT_POSSESSED,MT_HEAD,MT_BRUISER,MT_KNIGHT}){mobj_t target{};target.type=mobjtype_t(type);
   int tint=monsterBloodTint(&target);if(tint!=(type==MT_HEAD?1:type==MT_POSSESSED?0:2))I_Error("Wrong monster blood tag");
   for(int frame=0;frame<sprites[sprite].numframes;++frame){
    int lump=firstspritelump+sprites[sprite].spriteframes[frame].lump[0],key=-1-lump;
    check(bloodSpriteImage(lump,tint,key),tint);
    if(tint){const auto &source=lumpImage(lump,false);auto data=source.pixels;const byte *table=DoomBloodTranslation(pal,tint);
     for(size_t i=0;i<data.size();i+=2)data[i]=table[data[i]];Image translated;translated.pixels=std::move(data);check(translated,tint);
    }
    if(voxelDetected()){
     mobj_t blood=*players[displayplayer].mo;blood.player=nullptr;blood.type=MT_BLOOD;blood.info=&mobjinfo[MT_BLOOD];blood.health=0;
     blood.flags=MF_NOBLOCKMAP|(tint<<MF_TRANSSHIFT);std::map<int,std::vector<Vertex>> out;size_t before=voxelDraws.size();
     if(!drawVoxel(out,blood,sprite,frame,0,units(blood.x),units(blood.y),units(blood.z)+32,1,{0,0,0},0,0xffffffffu,camera))I_Error("Native blood voxel frame missing");
     int imageKey=voxelDraws.size()>before?voxelDraws.back().imageKey:out.begin()->first;
     check(images.at(imageKey),tint);++voxelFrames;
    }
   }
  }
 }
 settings.bloodStyle=oldStyle;voxelDraws=std::move(oldDraws);
 printf("PASS hit blood colours: red humans, blue Cacodemons, green Barons/Hell Knights; all sprite frames, software tables and %d voxel frames\n",voxelFrames);
 return 1;
}
#endif
}
