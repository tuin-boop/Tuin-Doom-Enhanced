extern "C" {
#include "v_video.h"
}
#include "p_bosshealth.h"
#include "internal.h"
#include "blood_tint.h"
#include "../../linuxdoom-1.10/blood_translation.h"
#include "teleporter_preview.h"
#include "../mod_archive.h"
#include "../voxel_model.h"
#include <regex>
#include <unordered_map>
#include <memory>
#include <stdexcept>
namespace doom3d {
std::vector<VoxelInstance> voxelDraws,voxelMirrorDraws;
namespace {
std::unique_ptr<doommod::Archive> voxelArchive;
bool attempted=false;
struct Landmark {
 float x=0,y=0,z=0,mass=0;
 void add(float px,float py,float pz,float weight=1){
  x+=px*weight;y+=py*weight;z+=pz*weight;mass+=weight;
 }
 void finish(){if(mass>0){x/=mass;y/=mass;z/=mass;}}
};
struct VoxelProfile {
 Landmark feet[4],hinges[4];
 float ground[4]={1e6f,1e6f,1e6f,1e6f};
 Landmark ankle[2],knee[2],hand[2],chest;
 float sole[2]={1e6f,1e6f},pitch[2]={};
 float row[8][4]={};
 float height=0,width=0;
};
struct Entry {bool spider=false,cyber=false,firing=false,twin=false;VoxelProfile profile;std::string file;float angle=0;std::unique_ptr<doomvoxel::Model> model;int key=0;};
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
   auto f=files.find(model);if(f==files.end())continue;Entry entry;entry.spider=key.compare(0,4,"SPID")==0||key.compare(0,4,"BSPI")==0;entry.twin=key.compare(0,4,"FATT")==0;entry.cyber=key.compare(0,4,"CYBR")==0;
   entry.firing=entry.cyber&&(key[4]=='E'||key[4]=='F');entry.file=f->second;std::smatch a;if(std::regex_search(props,a,std::regex(R"(AngleOffset\s*=\s*(-?[0-9.]+))")))entry.angle=std::stof(a[1]);voxelEntries[key]=std::move(entry);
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
#include "highlight_voxel.inc"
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
// Bake limb membership once per mesh. The live shader can then move the
// barrel as one unit, including its bottom face, independently of the knee.
static float armWeight(const doomvoxel::Model &m,float x,float y,float z,const Entry &entry){
 auto ramp=[](float a,float b,float t){
  float u=std::clamp((t-a)/(b-a),0.f,1.f);
  return u*u*(3-2*u);
 };
 float h=z/std::max(1.f,m.pivot[2]);
 float across=std::abs(x)/m.size[0];
 float shoulder=1-ramp(.66f,.84f,h);
 if(entry.twin){
  // Both cannons extend in front of the body and can drop below the knees.
  float barrel=1-ramp(-.08f,.18f,y/m.pivot[2]);
  return ramp(.13f,.24f,across)*barrel*shoulder;
 }
 if(entry.cyber){
  bool firing=entry.firing;
  // In the raised pose the far leg extends farther sideways than the
  // cannon. Split by depth at the gap in front of the chest.
  if(firing&&x>0){
   float front=1-ramp(.05f,.19f,y/m.pivot[2]);
   return front*ramp(.05f,.21f,across)*ramp(.18f,.31f,h)*shoulder;
  }
  if(x<0){
   // The metal knee flares out beneath the fist during the stride.
   float hand=ramp(.345f,.388f,across);
   if(!firing)hand=std::max(hand,ramp(.265f,.32f,across)*ramp(.366f,.39f,h)*
                                     (1-ramp(-.14f,-.07f,y/m.pivot[2])));
   return hand*ramp(.3f,.327f,h)*shoulder;
  }
  float outer=ramp(.31f,.345f,across);
  if(!firing&&x>0){
   float front=1-ramp(-.09f,.02f,y/m.pivot[2]);
   outer=std::max(outer,front*ramp(.206f,.274f,across)*ramp(.25f,.295f,h));
  }
  return outer*ramp(.235f,.275f,h)*shoulder;
 }
 return ramp(.16f,.34f,across)*ramp(.24f,.42f,h)*shoulder;
}
std::vector<Vertex> voxelMesh(int key) {
 for(const auto &e:voxelEntries)if(e.second.key==key&&e.second.model){
  std::vector<Vertex> result;
  const auto &m=*e.second.model;
  for(const auto &f:m.faces){
   int u=(f.axis+1)%3,v=(f.axis+2)%3;Vertex q[4];
   for(int n=0;n<4;++n){auto p=f.p;p[u]+=(n==1||n==2)?f.w:0;p[v]+=n>=2?f.h:0;
    q[n]={float(p[0]),float(p[1]),float(p[2]),float(f.tx+((n==1||n==2)?f.w:0)),float(f.ty+(n>=2?f.h:0)),0,0x80000000u};
    q[n].light=armWeight(m,p[0]-m.pivot[0],m.pivot[1]-p[1],m.pivot[2]-p[2],e.second);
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
// Area-weighted centres on either side of the model track opposite strides.
// Sample each atlas rectangle once per surface texel, only on first use.
static const VoxelProfile &profileOf(Entry &e){
 auto &p=e.profile;
 if(p.height>0)return p;
 loadModel(e);
 const auto &m=*e.model;
 p.height=std::max(1.f,m.pivot[2]);
 p.width=std::max(1.f,m.size[0]*.265f);
 const bool spider=e.spider;
 if(spider)for(const auto &f:m.faces)if(f.axis==2){
  for(int a=0;a<f.w;a++)for(int b=0;b<f.h;b++){
   float x=f.p[0]+a+.5f-m.pivot[0],y=m.pivot[1]-f.p[1]-b-.5f;
   if(std::abs(x)<.32f*p.height||std::abs(y)<.19f*p.height)continue;
   auto &g=p.ground[(x>0)+2*(y>0)];
   g=std::min(g,m.pivot[2]-f.p[2]);
  }
 }
 float weights[8][4]={};
 for(const auto &f:m.faces){
  int u=(f.axis+1)%3,v=(f.axis+2)%3;
  for(int a=0;a<f.w;a++)for(int b=0;b<f.h;b++){
   auto pt=f.p;pt[u]+=a+.5f;pt[v]+=b+.5f;
   float x=pt[0]-m.pivot[0],y=m.pivot[1]-pt[1];
   float r=std::clamp((m.pivot[2]-pt[2])*7/p.height,0.f,7.f);
   float z=m.pivot[2]-pt[2],h=z/p.height;
   int limb=x>=0;
   if(spider&&std::abs(x)>.32f*p.height&&std::abs(y)>.19f*p.height){
    int i=limb+2*(y>0);
    if(z<p.ground[i]+.095f*p.height)p.feet[i].add(x,y,z);
    if(h>.59f)p.hinges[i].add(x,y,z);
   }
   float arm=armWeight(m,x,y,z,e);
   if(h<.145f&&arm<.1f){
    p.ankle[limb].add(x,y,z);
    p.sole[limb]=std::min(p.sole[limb],z);
   }
   if(h>.21f&&h<.36f&&arm<.1f)p.knee[limb].add(x,y,z);
   if(h>.51f&&h<.76f&&std::abs(x)<p.width*.58f)p.chest.add(x,y,z);
   if(arm>.5f){
    // Downweight the bright, transient muzzle flare in firing frames.
    int index=3*m.texels[2*((f.ty+b)*m.texWidth+f.tx+a)];
    float w=m.palette[index]>200&&m.palette[index+1]>100?.05f:1.f;
    p.hand[limb].add(x,y,z,w*arm);
   }
   int side=x<-p.width?0:x<0?1:x<p.width?2:3;
   for(int j=int(r);j<=std::min(7,int(r)+1);++j){
    float w=1-std::abs(r-j);
    weights[j][side]+=w;
    p.row[j][side]+=y*w;
   }
  }
 }
 for(int j=0;j<8;j++)for(int k=0;k<4;k++)
  p.row[j][k]/=std::max(1.f,weights[j][k]);
 p.chest.finish();
 for(int i=0;i<4;i++){p.feet[i].finish();p.hinges[i].finish();}
 for(int i=0;i<2;++i){p.ankle[i].finish();p.knee[i].finish();p.hand[i].finish();}
 // Sample the underside on either side of the ankle. Ignore the shin
 // and keep the planted foot anchored even when the other boot lifts.
 if(e.cyber){
  float low[2][2]={{1e6f,1e6f},{1e6f,1e6f}};
  for(const auto &f:m.faces)if(f.axis==2){
   float z=m.pivot[2]-f.p[2];
   if(z>p.height*.145f)continue;
   for(int a=0;a<f.w;++a)for(int b=0;b<f.h;++b){
    int i=f.p[0]+a+.5f>=m.pivot[0];
    float d=m.pivot[1]-f.p[1]-b-.5f-p.ankle[i].y;
    if(std::abs(d)<.045f*p.height)continue;
    auto &bottom=low[i][d>0];
    bottom=std::min(bottom,z);
   }
  }
  for(int i=0;i<2;i++)if(std::max(low[i][0],low[i][1])<1e6f)
   p.pitch[i]=std::clamp((low[i][1]-low[i][0])/(.12f*p.height),-.45f,.45f);
 }
 // Outside lanes can be empty below a swinging arm. Extend the nearest
 // occupied band into the gap so the fingertips move with the forearm.
 for(int k=0;k<4;k++)for(int j=0;j<8;j++)if(!weights[j][k]){
  for(int n=1;n<8;n++){
   if(j+n<8&&weights[j+n][k]){p.row[j][k]=p.row[j+n][k];break;}
   if(j>=n&&weights[j-n][k]){p.row[j][k]=p.row[j-n][k];break;}
  }
 }
 return p;
}

#ifdef DOOM_TEST_DRIVER
static float comparisonFraction=-1;
extern "C" void I_VoxelComparison(int smooth,float fraction){
 settings.voxelModels=1;settings.smoothVoxels=smooth;
 comparisonFraction=fraction;
}
#endif
// Both sides of a keyframe move towards the same landmarks. A foot moves as
// one piece and the arm rotates about its centre while following the shoulder.
static bool spiderMotion(VoxelInstance &v,const VoxelProfile &a,const VoxelProfile &b,float w){
 for(auto p:{&a,&b})for(int i=0;i<4;i++)
  if(!p->feet[i].mass||p->ground[i]>.4f*p->height)return false;
 float h=std::min(a.height,b.height);
 auto move=[&](float d){return w*std::clamp(d,-.46f*h,.46f*h);};
 v.morph[0]=1+move(b.height-a.height)/a.height;
 v.morph[1]=a.width;v.morph[3]=-a.height;
 for(int i=0;i<4;i++){
  auto &f=v.motion[i];auto &k=v.motion[4+i];
  f[0]=move(b.feet[i].x-a.feet[i].x);
  f[1]=move(b.feet[i].y-a.feet[i].y);
  f[2]=move(b.ground[i]/v.morph[0]-a.ground[i]);
  f[3]=a.ground[i]/a.height;
  if(a.hinges[i].mass&&b.hinges[i].mass){
   k[0]=move(b.hinges[i].x-a.hinges[i].x);
   k[1]=move(b.hinges[i].y-a.hinges[i].y);
  }
 }
 v.origin[3]+=.45f*h;
 return true;
}
static bool limbMotion(VoxelInstance &v,const VoxelProfile &a,const VoxelProfile &b,float w,int type){
 switch(type){
  case MT_PLAYER:case MT_POSSESSED:case MT_SHOTGUY:case MT_CHAINGUY:
  case MT_TROOP:case MT_BRUISER:case MT_KNIGHT:case MT_CYBORG:case MT_VILE:
  case MT_UNDEAD:case MT_FATSO:case MT_WOLFSS:break;
  default:return false;
 }
 auto usable=[](const VoxelProfile &p){
  if(!p.chest.mass||p.width>p.height*.4f)return false;
  for(int s=0;s<2;s++)if(!p.ankle[s].mass||!p.knee[s].mass||!p.hand[s].mass)return false;
  return true;
 };
 if(!usable(a)||!usable(b))return false;
 float height=std::min(a.height,b.height);
 auto move=[&](float d){return w*std::clamp(d,-height*.42f,height*.42f);};
 v.morph[0]=1+move(b.height-a.height)/a.height;
 v.morph[1]=a.width;v.morph[3]=a.height;
 v.motion[3][0]=move(b.chest.x-a.chest.x);
 v.motion[3][1]=move(b.chest.y-a.chest.y);
 for(int i=0;i<2;++i){
  auto &foot=v.motion[i];
  foot[0]=a.ankle[i].x;foot[1]=a.ankle[i].y;
  foot[2]=move(b.ankle[i].x-foot[0]);foot[3]=move(b.ankle[i].y-foot[1]);
  v.motion[2][2*i]=move(b.knee[i].x-a.knee[i].x);
  v.motion[2][2*i+1]=move(b.knee[i].y-a.knee[i].y);
  auto angle=[i](const VoxelProfile &p){
   return std::atan2(p.hand[i].y-p.chest.y,.76f*p.height-p.hand[i].z);
  };
  float arc=type==MT_CYBORG?1.32f:type==MT_FATSO?.28f:.32f;
  float turn=w*std::clamp(std::remainder(angle(b)-angle(a),6.2831853f),-arc,arc);
  auto &pivot=v.motion[4+2*i];auto &shift=v.motion[5+2*i];
  pivot[0]=a.hand[i].y;pivot[1]=a.hand[i].z;
  pivot[2]=std::cos(turn)-1;pivot[3]=-std::sin(turn);
  shift[0]=move(b.hand[i].x-a.hand[i].x);
  shift[1]=move(b.hand[i].y-a.hand[i].y);
  shift[2]=move(b.hand[i].z/v.morph[0]-a.hand[i].z);
  if(type==MT_CYBORG){
   shift[3]=w*(b.pitch[i]-a.pitch[i]);
   v.motion[3][2+i]=w*std::clamp(b.sole[i]/v.morph[0]-a.sole[i],-.09f*height,.09f*height);
  }
  // A transient flash or a weapon crossing the torso can move an inferred
  // hand much farther than its shoulder. Bound that relative stretch.
  float slack=w*height*(type==MT_CYBORG?.36f:.10f);
  for(int axis=0;axis<3;++axis){
   float base=v.motion[3][axis];
   shift[axis]=std::clamp(shift[axis],base-slack,base+slack);
  }
 }
 v.origin[3]+=height*.5f;
 return true;
}

// Follow actual frame changes for incoming motion. Only anticipate within the
// current sprite family. The texture and all action callbacks stay on their tic.
static void smoothPose(VoxelInstance &v,Entry &entry,const mobj_t &actor,const std::string &key){
 if(!actor.state||actor.sprite<0||actor.sprite>=NUMSPRITES||actor.tics==0)return;
 // A changing flame silhouette must never stretch the fixed torch stand.
 switch(actor.sprite){
  case SPR_TBLU:case SPR_TGRN:case SPR_TRED:
  case SPR_SMBT:case SPR_SMGT:case SPR_SMRT:return;
  default:break;
 }
 // Exploding bosses lose entire sections of the model between poses.
 // Keep the original frames from the killing blow through the final wreck.
 if((actor.type==MT_CYBORG||actor.type==MT_SPIDER)
    &&(actor.health<=0||(actor.flags&MF_CORPSE)))return;
 struct Track {Entry *current,*previous;int tick,seen,sprite;bool interrupted;Entry *expected;};
 static std::unordered_map<const mobj_t*,Track> tracks;
 static unsigned serial=~0u;
 static int cleaned=-1;
 if(serial!=r_levelserial){tracks.clear();serial=r_levelserial;cleaned=-1;}
 if(cleaned!=leveltime){
  for(auto it=tracks.begin();it!=tracks.end();)
   if(leveltime-it->second.seen>8)it=tracks.erase(it);else ++it;
  cleaned=leveltime;
 }
 auto &t=tracks[&actor];
 if(!t.current||t.sprite!=actor.sprite||leveltime-t.seen>2)
  t={&entry,nullptr,leveltime,leveltime,actor.sprite};
 if(t.current!=&entry){t.interrupted=t.expected!=&entry;t.previous=t.current;t.current=&entry;t.tick=leveltime;}
 t.seen=leveltime;
 float fraction=renderFraction;
#ifdef DOOM_TEST_DRIVER
 if(comparisonFraction>=0)fraction=comparisonFraction;
#endif
 float age=leveltime-t.tick+fraction;
 float remaining=actor.tics-fraction;
 int next=actor.state->nextstate;
 // Walking often uses two or more consecutive states with the same model.
 for(int i=0;i<6&&next>0&&next<NUMSTATES;i++){
  const auto &s=states[next];
  if(s.sprite!=actor.sprite||(s.frame&FF_FRAMEMASK)!=(actor.frame&FF_FRAMEMASK))break;
  if(s.tics<0||s.nextstate==next){next=0;break;}
  remaining+=s.tics;next=s.nextstate;
 }
 t.expected=nullptr;
 if(actor.tics>0&&next>0&&next<NUMSTATES&&states[next].sprite==actor.sprite){
  auto name=key;name.back()=char('A'+(states[next].frame&FF_FRAMEMASK));
  auto it=voxelEntries.find(name);
  if(it!=voxelEntries.end())t.expected=&it->second;
 }
 Entry *other=nullptr;
 float distance=0;
 bool incoming=t.previous&&age<4&&(actor.tics<0||age<remaining);
 if(incoming){
  other=t.previous;distance=age;
 }else if(actor.tics>0&&remaining<4){
  other=t.expected;
  distance=remaining;
 }
 if(!other||other==&entry||other->angle!=entry.angle)return;
 float half=actor.tics<0?4.f:std::clamp((age+remaining)*.5f,.5f,4.f);
 float u=std::clamp(1-distance/half,0.f,1.f);
 if(u<=0)return;
 float weight=u*u*(3-u)*.25f;
 auto &a=profileOf(entry);auto &b=profileOf(*other);
 // An interrupt (pain, firing, death) has no preceding wind-up.
 if(t.interrupted&&incoming)weight*=1.08f;
 if(entry.firing&&other->firing)weight*=.25f;
 if(entry.firing!=other->firing)weight*=.62f;
 // Avoid pulling a collapsed corpse or a large burst back into a rig.
 if(actor.health>0&&(actor.type==MT_BABY||actor.type==MT_SPIDER)
    &&spiderMotion(v,a,b,weight))return;
 if(actor.health>0&&limbMotion(v,a,b,weight,actor.type))return;
 float cap=std::clamp(std::min(a.height,b.height)*.40f,3.f,42.f);
 float dh=std::clamp(b.height-a.height,-cap,cap)*weight;
 float extent=std::abs(dh);
 for(int j=0;j<8;j++)for(int k=0;k<4;k++){
  float d=std::clamp(b.row[j][k]-a.row[j][k],-cap,cap)*weight;
  v.motion[j][k]=d;extent=std::max(extent,std::abs(d));
 }
 // Limit shear where a hand overlaps a moving leg or a thin muzzle
 // enters an otherwise empty band. Keep neighbouring offsets coherent.
 float limit=weight*std::min(a.height,b.height)*.13f;
 for(int k=0;k<4;k++){
  int anchor=(k==0||k==3)?4:1;
  for(int step:{-1,1})for(int j=anchor+step;j>=0&&j<8;j+=step){
   float base=v.motion[j-step][k];
   v.motion[j][k]=std::clamp(v.motion[j][k],base-limit,base+limit);
  }
 }
 for(auto &row:v.motion)for(int k:{0,3}){
  int inner=k?2:1;
  float mid=(row[k]+row[inner])*.5f;
  float spread=std::min(a.width,b.width)*weight*.52f;
  row[k]=std::clamp(row[k],mid-spread,mid+spread);
  row[inner]=std::clamp(row[inner],mid-spread,mid+spread);
 }
 if(extent<.01f)return;
 v.morph[0]=1+dh/a.height;v.morph[1]=a.width;v.morph[2]=7/a.height;
 v.origin[3]+=2*extent;
}
#ifdef DOOM_TEST_DRIVER
// Exercise all available state links, including attacks, pain, deaths and
// resurrection. This never runs an action or consumes gameplay random numbers.
extern "C" void I_CheckVoxelTransitions(){
 registerVoxels();
 int matched=0,moved=0,attacks=0,limbs=0,spiders=0,bossDeaths=0,torches=0;
 std::set<int> attackStates;
 std::map<int,int> types;
 for(int i=0;i<NUMMOBJTYPES;i++){
  const auto &m=mobjinfo[i];
  if(m.spawnstate<=0||m.spawnstate>=NUMSTATES)continue;
  types.emplace(states[m.spawnstate].sprite,i);
  for(int start:{int(m.missilestate),int(m.meleestate)}){
   int st=start;
   for(int count=0;count<32&&st>0&&st<NUMSTATES&&st!=m.seestate;count++){
    attackStates.insert(st);st=states[st].nextstate;
   }
  }
 }
 int oldTime=leveltime;
 comparisonFraction=.95f;
 for(int st=1;st<NUMSTATES;st++){
  auto &s=states[st];
  if(s.tics<1||s.nextstate<=0||s.nextstate>=NUMSTATES||s.sprite>=NUMSPRITES)continue;
  auto &n=states[s.nextstate];
  if(s.sprite!=n.sprite)continue;
  std::string name=sprnames[s.sprite];
  auto a=voxelEntries.find(name+char('A'+(s.frame&FF_FRAMEMASK)));
  auto b=voxelEntries.find(name+char('A'+(n.frame&FF_FRAMEMASK)));
  if(a==voxelEntries.end()||b==voxelEntries.end()||a==b)continue;
  mobj_t actor={};actor.state=&s;actor.sprite=s.sprite;actor.frame=s.frame;actor.tics=1;
  actor.type=(mobjtype_t)types[s.sprite];actor.health=1;
  bool bossDeath=(st>=S_CYBER_DIE1&&st<=S_CYBER_DIE10)||(st>=S_SPID_DIE1&&st<=S_SPID_DIE11);
  if(bossDeath){actor.health=0;actor.flags|=MF_CORPSE;}
  leveltime+=10;
  VoxelInstance v={};smoothPose(v,a->second,actor,a->first);
  if(name=="TBLU"||name=="TGRN"||name=="TRED"||name=="SMBT"||name=="SMGT"||name=="SMRT"){
   if(v.morph[1])I_Error("Unexpected torch interpolation at state %d",st);
   ++torches;continue;
  }
  if(bossDeath){
   if(v.morph[1])I_Error("Unexpected boss death interpolation at state %d",st);
   ++bossDeaths;
   continue;
  }
  ++matched;
  if(!v.morph[1]&&getenv("TUIN_VOXEL_TRACE"))printf("Stationary: %s %s\n",a->first.c_str(),b->first.c_str());
  if(v.morph[1]>0){
   ++moved;if(v.morph[3]>0)++limbs;if(v.morph[3]<0)++spiders;
   if(attackStates.count(st))++attacks;
   for(auto &row:v.motion)for(float x:row)if(!std::isfinite(x))I_Error("Invalid voxel motion");
  }
 }
 leveltime=oldTime;comparisonFraction=-1;
 printf("Original boss death transitions: %d\n",bossDeaths);
 printf("Original torch transitions: %d\n",torches);
 printf("Voxel links: %d of %d moving, %d attacks, %d articulated, %d spider links\n",moved,matched,attacks,limbs,spiders);
 if(!attacks||!limbs)I_Error("Voxel transition test did not cover attacks and limbs");
}
#endif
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
  if(!tilt&&(scale==1||settings.smoothVoxels)&&!M_CheckParm((char*)"-cpuvoxels")){
   auto extent=[&](int i){return std::max(std::abs(m.pivot[i]),std::abs(float(m.size[i])-m.pivot[i]));};
   float radius=std::max(std::hypot(extent(0),extent(1)),extent(2));
   VoxelInstance instance={entry.key,imageKey,{x,y,z,radius},{m.pivot[0],m.pivot[1],m.pivot[2],light},{cs,sn},{0,0},
    {full?0:baked[0],full?0:baked[1],full?0:baked[2],0},{localEye[0],localEye[1],localEye[2],0},{mode,statics,tint,0}};
   if(settings.smoothVoxels&&sprite==thing.sprite)
    smoothPose(instance,entry,thing,key);
   if(scale!=1){instance.baked[3]=scale;instance.origin[3]*=scale;}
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
