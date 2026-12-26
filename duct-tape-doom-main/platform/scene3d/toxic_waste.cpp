// Cosmetic barrel residue: independent of blood, game RNG and collision.
#include "internal.h"
#include "p_digwall.h"
extern "C" {
#include "p_solid.h"
#include "p_rewind.h"
#include "p_tick.h"
extern int prndindex;
}
#include "../rewind_state.h"
extern uint64_t SV_PublishedDestruction();
namespace doom3d {
#include "impact_particle.h"
namespace {
constexpr int wasteKey=-72000000,bloodWallKey=wasteKey+32,wasteLimit=256;
// Match TuinBlood floor marks. Keep the pigment after the shine is gone.
constexpr float freshFor=15.f,dryAt=60.f;
float wetness(float age){return std::clamp((dryAt-age)/(dryAt-freshFor),0.f,1.f);}
float pigment(float wet){return .52f+.48f*wet;}
struct Waste {int sector,line,side,section,variant;float x,y,z,size,angle,stretch,born;};
std::vector<Waste> waste;
std::vector<ImpactParticle> spray;
struct Kick {float x,y,z,nx,ny,size,born;};
std::vector<Kick> kicks;
void splash(float x,float y,float z,float nx,float ny,float size,float born){
 if(kicks.size()>=128)kicks.erase(kicks.begin());
 kicks.push_back({x,y,z,nx,ny,size,born});
}
using XYZ=std::array<float,3>;
struct Path {uint64_t ticket; unsigned revision; float floor; std::vector<XYZ> points;};
std::map<std::tuple<int,float,float,float>,Path> paths;
void clearWaste(){waste.clear();spray.clear();kicks.clear();paths.clear();}
unsigned wasteLevel=~0u,wasteRandom=0x70c1c199u;
float roll(){wasteRandom=wasteRandom*1664525u+1013904223u;return (wasteRandom>>8)*(1.f/16777216.f);}
float range(float a,float b){return a+(b-a)*roll();}
float hash(int x,int y,int seed){unsigned h=unsigned(x)*374761393u+unsigned(y)*668265263u+unsigned(seed)*2246822519u;h=(h^(h>>13))*1274126177u;return float(h&65535u)/65535.f;}
void sync(){if(wasteLevel!=r_levelserial){wasteLevel=r_levelserial;clearWaste();wasteRandom=0x70c1c199u;}}
Image &wasteImage(int variant,int tint=-1){
 int key=(tint>=0?bloodWallKey+32*tint:wasteKey)+variant;auto found=images.find(key);if(found!=images.end())return found->second;
 constexpr int size=64;std::vector<byte> pixels(size*size*2);byte colors[16];
 const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
 for(int n=0;n<16;++n){float shade=.30f+n*.045f;int target[3]={int(36*shade),int(175*shade),int(12*shade)},best=0,distance=INT_MAX;
  if(tint==0){target[0]=int(205*shade);target[1]=int(12*shade);target[2]=int(18*shade);}
  if(tint==1){target[0]=int(15*shade);target[1]=int(24*shade);target[2]=int(215*shade);}
  if(tint==2){target[0]=int(65*shade);target[1]=int(205*shade);target[2]=int(42*shade);}
  for(int p=0;p<256;++p){int score=0;for(int c=0;c<3;++c){int d=int(pal[p*3+c])-target[c];score+=d*d;}if(score<distance){distance=score;best=p;}}colors[n]=(byte)best;}
 bool wall=variant>=8;int seed=variant*191+31;
 for(int y=0;y<size;++y)for(int x=0;x<size;++x){float u=(x+.5f)/size*2-1,v=(y+.5f)/size*2-1,mask=0;
  // The flow mesh supplies its own silhouette. Use a continuous wet skin.
  if(variant==16){
   float shine=std::exp(-45.f*(u+.37f)*(u+.37f));
   int shade=int(5+4*hash(x/5,y/3,seed)+4*shine+2*(1-u*u));
   pixels[(y*size+x)*2]=colors[shade];pixels[(y*size+x)*2+1]=255;continue;
  }
  // Overlapping asymmetric lobes and separate droplets.
  for(int l=0;l<9;++l){float a=hash(l,1,seed)*2*doomPi,d=hash(l,2,seed)*.39f,px=std::cos(a)*d,py=std::sin(a)*d;
   if(wall)py=py*.65f-.22f;float rx=.19f+.24f*hash(l,3,seed),ry=rx*(wall?.75f:1.f);
   float q=std::hypot((u-px)/rx,(v-py)/ry);mask=std::max(mask,std::clamp((1-q)*7.f,0.f,1.f));}
  for(int l=0;l<17;++l){float a=hash(l,4,seed)*2*doomPi,d=.47f+hash(l,5,seed)*.43f,r=.015f+.045f*hash(l,6,seed);
   mask=std::max(mask,std::clamp((r-std::hypot(u-std::cos(a)*d,v-std::sin(a)*d))*90.f,0.f,1.f));}
  float grain=hash(x/2,y/2,seed),edge=std::min({x,y,size-1-x,size-1-y})/3.f;mask*=std::min(1.f,edge);
  int shade=std::clamp(int(4+grain*7+mask*4),0,15);pixels[(y*size+x)*2]=colors[shade];pixels[(y*size+x)*2+1]=byte(mask*255);
 }
 return images.emplace(key,upload(size,size,pixels.data())).first->second;
}
void keep(Waste w){if(waste.size()>=wasteLimit)waste.erase(waste.begin());waste.push_back(w);}
void floorMark(Waste mark){
 std::vector<int> visit={mark.sector};
 for(size_t n=0;n<visit.size()&&n<8;++n){int s=visit[n];mark.sector=s;keep(mark);
  for(int i=0;i<sectors[s].linecount;++i){const line_t *l=sectors[s].lines[i];if(!l->frontsector||!l->backsector)continue;
   const sector_t *other=l->frontsector==&sectors[s]?l->backsector:l->frontsector;int k=int(other-sectors);
   if(std::find(visit.begin(),visit.end(),k)!=visit.end()||std::abs(floorZ(other)-floorZ(&sectors[s]))>.01f||ceilZ(other)<=floorZ(other)+1)continue;
   float ax=units(l->v1->x),ay=units(l->v1->y),dx=units(l->dx),dy=units(l->dy),length=dx*dx+dy*dy;
   float t=length>0?std::clamp(((mark.x-ax)*dx+(mark.y-ay)*dy)/length,0.f,1.f):0;
   if(std::hypot(mark.x-ax-t*dx,mark.y-ay-t*dy)<=mark.size*.72f&&visit.size()<8)visit.push_back(k);
  }
 }
}
// Follow the local fall line on the excavated surface. Reject cliffs and gaps.
float surface(int sector,float x,float y,float floor){
 if(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector!=&sectors[sector])return INFINITY;
 if(SV_Active()&&SV_Edited(x,y,floor-.25f)){
  float hit[6];int owner;
  if(SV_Trace(x,y,floor+1,0,0,-100,hit,&owner)>=1)return INFINITY;
  return hit[2];
 }
 return floor-P_GlobalDigFlatDepth(sector,0,x,y);
}
template<class Sample> std::vector<XYZ> downhill(XYZ p,Sample sample){
 std::vector<XYZ> path={p};
 for(int n=0;n<28;++n){
  XYZ next=p;float best=.035f;
  for(int i=0;i<8;++i){
   float a=i*doomPi*.25f,x=p[0]+2*std::cos(a),y=p[1]+2*std::sin(a);
   float z=sample(x,y),fall=p[2]-z;
   if(fall>best&&fall<5){best=fall;next={x,y,z};}
  }
  if(next[2]>=p[2])break;
  path.push_back(next);p=next;
 }
 return path;
}
void bead(const Uniforms &camera,float x,float y,float z,float size,float tall,float light,float alpha=1){
 auto v=[&](float u,float v){
  float w=u*size,h=v*size*tall;
  return Vertex{x+w*camera.right[0]+h*camera.up[0],y+w*camera.right[1]+h*camera.up[1],z+w*camera.right[2]+h*camera.up[2],u,v,alpha,32768u,.12f*light,.83f*light,.04f*light};
 };
 quad(particleVertices,v(-1,1),v(1,1),v(1,-1),v(-1,-1));
}
void stream(XYZ a,XYZ b,Point side,float along,float length,float age,float light,float wet){
 auto v=[&](XYZ p,float sign,float distance){
  Vertex q={p[0]+sign*side.x,p[1]+sign*side.y,p[2],sign,distance*.2f,1.f,8192u,.11f*light,.81f*light,.045f*light};
  q.sunU=age;q.sunV=wet;return q;
 };
 quad(particleVertices,v(a,-1,along),v(a,1,along),v(b,1,along+length),v(b,-1,along+length));
}
void slopeRun(const Waste &d,float floor,float age,float wet,const Uniforms &camera){
 auto &path=paths[{d.sector,d.x,d.y,d.born}];
 if(path.points.empty()||path.ticket!=SV_PublishedDestruction()||path.revision!=P_GlobalDigRevision()||path.floor!=floor){
  auto sample=[&](float x,float y){return surface(d.sector,x,y,floor);};
  float z=sample(d.x,d.y);
  if(!std::isfinite(z))return;
  path={SV_PublishedDestruction(),P_GlobalDigRevision(),floor,downhill({d.x,d.y,z},sample)};
 }
 // Integrate the declining flow speed so the stream settles without snapping back.
 float drying=std::clamp(age-freshFor,0.f,dryAt-freshFor);
 float flowTime=std::min(age,dryAt)-.5f*drying*drying/(dryAt-freshFor);
 float light=(.25f+.75f*lighting(&sectors[d.sector]))*pigment(wet),travel=flowTime*9,along=0;
 XYZ tip=path.points.front();
 for(size_t i=1;i<path.points.size()&&along<travel;++i){
  XYZ a=path.points[i-1],b=path.points[i];
  float dx=b[0]-a[0],dy=b[1]-a[1],length=std::hypot(2.f,b[2]-a[2]),step=std::min(travel-along,length);
  for(int j=0;j<3;++j)b[j]=a[j]+(b[j]-a[j])*step/length;
  tip=b;a[2]+=.32f;b[2]+=.32f;
  stream(a,b,{-dy*.94f,dx*.94f},along,step,flowTime,light,wet);along+=step;
 }
 if(wet>0)pixelBlock(particleVertices,camera,tip[0],tip[1],tip[2]+.45f,1.9f,1,{.14f*light,.9f*light,.06f*light},false,nullptr,false,nullptr,wet);
}
void drawFloor(const Waste &d,const Uniforms &camera,float wet){
 const sector_t &sector=sectors[d.sector];if(sector.floorpic==skyflatnum)return;
 // Do not bridge removed terrain with a floating flat card.
 float h=d.size*.5f;
 for(auto p:std::array<Point,5>{{{d.x,d.y},{d.x-h,d.y-h},{d.x+h,d.y-h},{d.x+h,d.y+h},{d.x-h,d.y+h}}})
  if(P_GlobalDigFlatDepth(d.sector,0,p.x,p.y)>.25f||SV_Edited(p.x,p.y,floorZ(&sector)-.25f)){slopeRun(d,floorZ(&sector),gameSeconds()-d.born,wet,camera);return;}
 const Image &image=wasteImage(d.variant);float c=std::cos(d.angle),s=std::sin(d.angle),z=floorZ(&sector)+decalLift(d.x,d.y,camera),light=lighting(&sector);
 auto point=[&](float x,float y){return Point{d.x+c*x-s*y,d.y+s*x+c*y};};
 std::array<Point,4> box={point(-h,-h),point(h,-h),point(h,h),point(-h,h)};
 auto &out=batches[wasteKey+d.variant];unsigned mode=MODE_BLOOD|MODE_TOXIC_WASTE|sectorMode(&sector);
 if(wet>0&&reflectionActive&&std::abs(floorZ(&sector)-reflectionPlane)<.5f)mode|=MODE_MIRROR_FLOOR;
 for(int leaf:sectorFloors[d.sector]){const auto &bounds=floorBounds[leaf];if(bounds[2]<d.x-d.size||bounds[0]>d.x+d.size||bounds[3]<d.y-d.size||bounds[1]>d.y+d.size)continue;
  auto polygon=floors[leaf];for(int edge=0;edge<4&&!polygon.empty();++edge){Point a=box[edge],b=box[(edge+1)%4];polygon=clip(polygon,a,{b.x-a.x,b.y-a.y},false);}
  auto vertex=[&](Point p){float dx=p.x-d.x,dy=p.y-d.y;return Vertex{p.x,p.y,z,((dx*c+dy*s)/d.size+.5f)*image.width,(.5f-(-dx*s+dy*c)/d.size)*image.height,light,mode,wet,pigment(wet),0};};
  for(size_t n=1;n+1<polygon.size();++n)out.insert(out.end(),{vertex(polygon[0]),vertex(polygon[n]),vertex(polygon[n+1])});
 }
}
void drawWall(const Waste &d,const Uniforms &camera,float wet,const BloodWall *blood=nullptr,float wash=0){
 int tint=blood?blood->variant/32:-1;
 int key=blood?bloodWallKey+32*tint:wasteKey;
 float shade=blood?(wash>0?1.f:.72f+.28f*wetness(gameSeconds()-d.born)):pigment(wet);
 if(d.line<0||d.line>=numlines)return;WallSpan span;if(!wallSpan(lines[d.line],d.side,d.section,span))return;
 float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,length=std::hypot(dx,dy);if(length<1||dx*(camera.eye[1]-span.a.y)-dy*(camera.eye[0]-span.a.x)>0)return;
 float z=span.anchor+d.z,h=d.size*.5f,high=h*d.stretch,lo=std::max(0.f,d.x-h),hi=std::min(length,d.x+h),bottom=std::max(span.bottom,z-high),top=std::min(span.top,z+h);
 if(hi<=lo||top<=bottom)return;float tx=dx/length,ty=dy/length;
 float cx=span.a.x+tx*d.x,cy=span.a.y+ty*d.x;if(SV_Edited(cx,cy,z))return;
 const sector_t *sector=sides[lines[d.line].sidenum[d.side]].sector;float light=lighting(sector),lift=decalLift(cx,cy,camera)+.05f;
 const Image &image=wasteImage(d.variant,tint);unsigned mode=MODE_BLOOD|MODE_TOXIC_WASTE|sectorMode(sector);
 auto v=[&](float u,float zz){Vertex q={span.a.x+tx*u+ty*lift,span.a.y+ty*u-tx*lift,zz,(u-d.x+h)/d.size*image.width,(z+h-zz)/(h+high)*image.height,light,mode,wet,shade,wash};bakeWallCoordinates(lines[d.line],d.side,u,q);return q;};
 quad(batches[key+d.variant],v(lo,top),v(hi,top),v(hi,bottom),v(lo,bottom));
 float age=gameSeconds()-d.born;
 // Use the same lighting, palette and wetness as the parent mark. Keep
 // the channel fixed on the wall as the leading bead moves down it.
 int seed=int(d.x*17)+int(d.z*31)+d.variant*137;
 int runs=blood?blood->drips:(hash(0,0,seed)<.38f?2:1);
 for(int i=0;i<runs;++i){
  float t=age-i*.57f-hash(i,4,seed)*.52f;
  if(t<=0)continue;
  float u=d.x+((i-(runs-1)*.5f)*.41f+.22f*(hash(i,6,seed)-.5f))*h;
  float head=std::min(span.top,z+h-.40f*(h+high));
  float run=std::min(head-span.bottom,high*(.39f+.85f*hash(i,8,seed))*(i?.63f:1.f));
  float drop=std::min(run,t*(2.5f+hash(i,9,seed)*5));
  if(drop<.3f||u<=0||u>=length)continue;
  float radius=(.32f+.46f*hash(i,2,seed))*std::min(1.f,h/9);
  float phase=hash(i,3,seed)*6.28f,drift=hash(i,5,seed)-.5f;
  wasteImage(16,tint);
  auto &out=batches[key+16];
  auto section=[&](float down,float width){
   float center=u+drift*down*.12f+.28f*(std::sin(phase+down*.38f)-std::sin(phase));
   center=std::clamp(center,0.f,length);
   auto edge=[&](float sign){
    Vertex q=v(std::clamp(center+width*sign,0.f,length),head-down);
    q.x+=ty*.035f;q.y-=tx*.035f;
    q.u=32+sign*30;q.v=down*3+phase;
    return q;
   };
   return std::array<Vertex,2>{edge(-1),edge(1)};
  };
  auto prev=section(0,radius*2.6f);
  auto append=[&](float down,float width){
   auto next=section(down,width);
   quad(out,prev[0],prev[1],next[1],next[0]);prev=next;
  };
  float tip=std::min(radius*1.6f,drop*.35f),neck=drop-tip;
  for(float f=1;f<neck;f+=1){
   float w=.62f+.18f*std::sin(f*.76f+phase)+.12f*std::cos(f*1.38f-phase);
   append(f,radius*(w+1.9f*std::exp(-f*.42f)));
  }
  append(neck,radius*.65f);
  append(neck+tip*.42f,radius*1.13f);
  append(neck+tip*.77f,radius*.91f);
  append(drop,radius*.18f);
 }
}
}
// Share geometry and motion without adding blood to the barrel waste pool.
void drawBloodWallSplash(const BloodWall &mark,const Uniforms &camera,float wash){
 int variant=8+(mark.variant%32-1)*2+int(mark.flip);
 Waste splash={0,mark.line,mark.side,mark.section,variant,mark.along,0,mark.dz,
               mark.size*mark.stretch,0,1.55f/mark.stretch,mark.born};
 float wet=settings.bloodShine?wetness(gameSeconds()-mark.born):0.f;
 drawWall(splash,camera,wet,&mark,wash);
}
// TuinBlood samples only the alpha of these cached splash textures.
Image &floorSplashMask(int variant){return wasteImage(variant%8);}
void toxicWasteReset(){clearWaste();wasteLevel=~0u;}
void tickToxicSpray(){
 sync();
 if(!settings.barrelToxicWaste){spray.clear();kicks.clear();return;}
 constexpr float dt=1.f/TICRATE;
 float now=gameSeconds();
 for(auto &p:spray){
  p.ox=p.x;p.oy=p.y;p.oz=p.z;p.age+=dt;
  p.vz-=120*dt;
  WallHit hit;
  moveImpactParticle(p,dt,&hit);
  p.vz-=120*dt;
  if(p.age>=p.life)continue;
  const auto &sector=sectors[p.sector];
  if(hit.line>=0){
   p.age=p.life;
   WallSpan span;
   if(!wallSpan(lines[hit.line],hit.side,hit.section,span)||SV_Edited(p.x,p.y,p.z))continue;
   float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);
   if(len<.01f)continue;
   float along=((p.x-span.a.x)*dx+(p.y-span.a.y)*dy)/len;
   splash(p.x,p.y,p.z,dy/len,-dx/len,p.size,now);
   keep({p.sector,hit.line,hit.side,hit.section,8+int(roll()*8),along,0,p.z-span.anchor,
         3+p.size*3.7f,0,range(1.1f,1.8f),now});
   continue;
  }
  if(p.z>=ceilZ(&sector)-.2f){
   p.z=ceilZ(&sector)-.2f;p.vz=-std::abs(p.vz)*.32f;
  }
  float floor=floorZ(&sector);
  if(p.z>floor+.2f)continue;
  float ground=surface(p.sector,p.x,p.y,floor);
  if(!std::isfinite(ground)||p.z>ground+.2f)continue;
  p.age=p.life;
  if(sector.floorpic==skyflatnum)continue;
  splash(p.x,p.y,ground+.25f,0,0,p.size,now);
  if(liquidLook(sector.floorpic)!=LIQUID_LOOK_NONE){
   if(settings.environmentEffects&&settings.debrisLiquids)debrisLiquidSplash(p.x,p.y,ground,p.sector,p.size);
  }else floorMark({p.sector,-1,0,0,int(roll()*8),p.x,p.y,0,4+p.size*4,range(0,2*doomPi),1,now});
 }
 spray.erase(std::remove_if(spray.begin(),spray.end(),[](const auto &p){return p.age>=p.life;}),spray.end());
 kicks.erase(std::remove_if(kicks.begin(),kicks.end(),[&](const Kick &k){return now-k.born>.52f;}),kicks.end());
}
void toxicBarrelSplash(float x,float y,float z){
 if(!settings.barrelToxicWaste||gamestate!=GS_LEVEL)return;sync();float born=gameSeconds();
 int origin=int(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector-sectors);
 if(spray.size()>192)spray.erase(spray.begin(),spray.begin()+(spray.size()-192));
 for(int n=0;n<12;++n){float a=range(0,2*doomPi),distance=n?range(20,112):0,dx=std::cos(a),dy=std::sin(a);WallHit hit;
  if(distance>0&&firstSolidWall(x,y,z+12,dx,dy,0,distance,hit))continue;
  float px=x+dx*distance,py=y+dy*distance;int sector=int(R_PointInSubsector(fixed_t(px*FRACUNIT),fixed_t(py*FRACUNIT))->sector-sectors);
  if(std::abs(floorZ(&sectors[sector])-z)>64||liquidLook(sectors[sector].floorpic)!=LIQUID_LOOK_NONE)continue;
  if(n<6)splash(px,py,floorZ(&sectors[sector])+.25f,0,0,2,born);
  floorMark({sector,-1,0,0,int(roll()*8),px,py,0,range(14,38),range(0,2*doomPi),1,born});
 }
 for(int n=0;n<28;++n){float a=(n+roll())/28*2*doomPi,dz=range(-.30f,.45f),dx=std::cos(a),dy=std::sin(a);WallHit hit;
  float start=z+range(14,38);
  bool contact=firstSolidWall(x,y,start,dx,dy,dz,144,hit);
  // Fast horizontal jets arrive first, heavy lofted drops follow.
  for(int j=0;j<(n<20?2:1);++j){
   bool jet=j==0&&n%2==0;
   float speed=jet?range(165,285):range(32,125),vz=jet?range(-85,22):range(45,155);
   spray.push_back({x,y,z+14,x,y,z+14,dx*speed,dy*speed,vz,0,2.4f,range(.7f,2.4f),0,origin,0,{}});
  }
  if(!contact)continue;
  float px=x+dx*hit.t,py=y+dy*hit.t,pz=start+dz*hit.t;WallSpan span;if(!wallSpan(lines[hit.line],hit.side,hit.section,span))continue;
  float ex=span.b.x-span.a.x,ey=span.b.y-span.a.y,len=std::hypot(ex,ey);if(len<1||pz<span.bottom||pz>span.top)continue;
  float along=((px-span.a.x)*ex+(py-span.a.y)*ey)/len;int sector=int(sides[lines[hit.line].sidenum[hit.side]].sector-sectors);
  splash(px,py,pz,ey/len,-ex/len,1.8f,born);
  keep({sector,hit.line,hit.side,hit.section,8+int(roll()*8),along,0,pz-span.anchor,range(12,30),0,range(1.2f,2.2f),born});
 }
}
void buildToxicWaste(const Uniforms &camera){
 sync();if(!settings.barrelToxicWaste)return;float now=gameSeconds();
 if(paths.size()>wasteLimit)paths.clear();
 float f=std::clamp(renderFraction,0.f,1.f);
 for(const auto &p:spray){
  bead(camera,p.ox+(p.x-p.ox)*f,p.oy+(p.y-p.oy)*f,p.oz+(p.z-p.oz)*f,
       p.size*.6f,1+std::abs(p.vz)*.006f,.85f);
 }
 // Short, non-recursive fans. Wall spray travels back into the room.
 for(const auto &k:kicks){
  float t=now-k.born;if(t<0||t>.52f)continue;
  bool wall=k.nx!=0||k.ny!=0;
  float seed=k.x*.31f+k.y*.75f+k.z;
  for(int i=0;i<(k.size>1.5f?6:3);++i){
   float a=seed+2.4f*i,speed=19+9*k.size+12*std::sin(a*3);
   float dx=std::cos(a),dy=std::sin(a);
   if(wall){float side=std::sin(a);dx=k.nx*.55f-k.ny*side;dy=k.ny*.55f+k.nx*side;}
   float vz=(wall?10.f:35.f)+15*std::cos(a*4)+7*k.size;
   float x=k.x+dx*speed*t,y=k.y+dy*speed*t,z=k.z+t*(vz-150*t);
   if(!wall&&z<k.z)continue;
   if(wall&&z<floorZ(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector))continue;
   float fade=std::clamp(1-t/(wall?.37f:.5f),0.f,1.f);
   if(fade>0)bead(camera,x,y,z,(.17f+.16f*k.size)*(.6f+.4f*fade),1+.009f*std::abs(vz-300*t),.94f,std::min(1.f,fade*3));
  }
 }
 waste.erase(std::remove_if(waste.begin(),waste.end(),[&](const Waste &d){return now<d.born;}),waste.end());
 for(const auto &d:waste){float x=d.line<0?d.x:units(lines[d.line].v1->x),y=d.line<0?d.y:units(lines[d.line].v1->y);
  if(std::hypot(x-camera.eye[0],y-camera.eye[1])>1600)continue;
  float wet=wetness(now-d.born);
  if(d.line<0)drawFloor(d,camera,wet);else drawWall(d,camera,wet);
 }
}
void toxicReflection(const Uniforms &camera){
 if(!settings.barrelToxicWaste||wasteLevel!=r_levelserial||reflectionActive)return;
 float nearest=370,now=gameSeconds();
 for(const auto &d:waste)if(d.line<0&&now>=d.born&&wetness(now-d.born)>0){
  float dx=d.x-camera.eye[0],dy=d.y-camera.eye[1],z=floorZ(&sectors[d.sector]);
  if(z>=camera.eye[2]||dx*camera.forward[0]+dy*camera.forward[1]<-d.size)continue;
  float distance=std::hypot(dx,dy);
  if(distance<nearest){nearest=distance;reflectionPlane=z;reflectionActive=true;}
 }
}
void rewindToxicWaste(){doomrewind::vector(kicks);doomrewind::vector(spray);REWIND_STATE(wasteLevel);REWIND_STATE(wasteRandom);doomrewind::vector(waste);}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestToxicWasteView(int mode){
 if(mode==3){for(auto &d:waste)d.born=gameSeconds()-181;return;}
 settings.look=1;pitch=-.42f;flashlightOn=mode!=0;flashlightHeadlamp=true;
 if(mode==2)for(const auto &d:waste)if(d.line>=0){WallSpan span;if(!wallSpan(lines[d.line],d.side,d.section,span))continue;
  float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);if(length<1)continue;
  float x=span.a.x+(span.b.x-span.a.x)*d.x/length,y=span.a.y+(span.b.y-span.a.y)*d.x/length;
  mobj_t *p=players[displayplayer].mo;p->angle=R_PointToAngle2(p->x,p->y,fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT));
  pitch=std::atan2(span.anchor+d.z-units(p->z)-41,std::hypot(x-units(p->x),y-units(p->y)));break;
 }
}
extern "C" int I_TestToxicWaste(float x,float y,float z){
 auto flow=downhill({0,0,0},[](float x,float y){return std::max(-12.f,-x*.5f)+std::abs(y);});
 if(flow.back()[2]!=-12||flow.back()[0]!=24)I_Error("Toxic runoff failed to settle at slope bottom");
 int random=prndindex;toxicWasteReset();bool old=settings.barrelToxicWaste;settings.barrelToxicWaste=1;
 mobj_t barrel={};barrel.type=MT_BARREL;barrel.subsector=R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT));barrel.x=fixed_t(x*FRACUNIT);barrel.y=fixed_t(y*FRACUNIT);barrel.z=fixed_t(z*FRACUNIT);
 barrelBlast(barrel,x,y,z);if(spray.size()!=48)I_Error("Missing spray");int floors=0,walls=0;std::set<int> shapes;for(const auto &d:waste){(d.line<0?floors:walls)++;shapes.insert(d.variant);}
 if(!floors||!walls||shapes.size()<3)I_Error("Toxic splash missing varied floor/wall marks: %d/%d/%zu",floors,walls,shapes.size());
 kicks.clear();waste.clear();
 for(int tic=0;tic<85;++tic)tickToxicSpray();
 bool landed=false,struck=false;
 for(const auto &k:kicks){if(k.nx||k.ny)struck=true;else landed=true;}
 if(!spray.empty()||!landed||!struck||waste.empty())I_Error("Airborne waste failed to splash on floor and wall");
 for(int n=0;n<40;++n)toxicBarrelSplash(x,y,z);if(waste.size()>wasteLimit)I_Error("Unbounded toxic waste");
 size_t count=waste.size();settings.barrelToxicWaste=0;toxicBarrelSplash(x,y,z);if(waste.size()!=count)I_Error("Disabled toxic waste emitted");
 settings.barrelToxicWaste=old;clearWaste();settings.barrelToxicWaste=1;toxicBarrelSplash(x,y,z);
 bool oldBlood=settings.blood;settings.blood=0;Uniforms view={};view.eye[0]=units(players[displayplayer].mo->x);view.eye[1]=units(players[displayplayer].mo->y);view.eye[2]=units(players[displayplayer].mo->z)+41;
 reflectionActive=false;toxicReflection(view);
 if(!reflectionActive)I_Error("Puddles failed to request a scene reflection");
 buildToxicWaste(view);size_t drawn=0;for(int key=0;key<16;++key){auto found=batches.find(wasteKey+key);if(found!=batches.end())for(const auto &v:found->second){if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||(v.mode&MODE_TOXIC_WASTE)==0)I_Error("Invalid toxic residue geometry");++drawn;}}
 settings.blood=oldBlood;if(!drawn)I_Error("Residue did not draw independently of blood");
 if(wetness(15)!=1||wetness(37.5f)!=.5f||wetness(60)!=0)I_Error("Incorrect waste drying curve");
 auto expected=waste;
 I_TestToxicWasteView(3);
 reflectionActive=false;toxicReflection(view);
 if(reflectionActive)I_Error("Dry waste requested a reflection");
 // Another wet surface may still have the shared mirror active.
 reflectionActive=true;
 for(int key=0;key<=16;++key)batches.erase(wasteKey+key);
 buildToxicWaste(view);
 size_t dry=0;
 for(const auto &batch:batches)if(batch.first>=wasteKey&&batch.first<=wasteKey+16)for(const auto &v:batch.second){
  if(v.red!=0||v.green>=1||v.green<=0||v.blue!=0||(v.mode&MODE_MIRROR_FLOOR))I_Error("Dry stain retained shine or faded away");
  ++dry;
 }
 if(!dry||waste.size()!=expected.size())I_Error("Dry residue disappeared");
 waste=expected;
 P_RewindClear();int oldRewind=p_rewind;p_rewind=1;P_RewindCapture();P_Ticker();toxicBarrelSplash(x+4,y,z);P_RewindCapture();P_RewindKey(1);
 if(!P_RewindTicker()||waste.size()!=expected.size()||memcmp(waste.data(),expected.data(),waste.size()*sizeof(Waste)))I_Error("Rewind lost toxic residue");
 P_RewindKey(0);P_RewindTicker();P_RewindClear();p_rewind=oldRewind;
 if(prndindex!=random)I_Error("Toxic waste changed game RNG");
 printf("PASS toxic barrel waste: actual barrel hook, random floor/wall deposits, bounded cap, independent toggle/blood, finite wet geometry, persistent matte stains, rewind and unchanged game RNG (%d floor, %d wall)\n",floors,walls);return 1;
}
#endif
}
