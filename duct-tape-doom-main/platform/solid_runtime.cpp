#include "../../scene.h"
#include "../../map_source.h"
#include "../../map_world.h"
#include <sstream>
#include <chrono>
#include <cstring>
#include <algorithm>
#include <future>
#include <memory>
extern "C" {
#include "doomstat.h"
#include "p_local.h"
#include "r_state.h"
#include "m_argv.h"
#include "w_wad.h"
#include "p_solid.h"
#include "p_side_doors.h"
#include "r_main.h"
#include "r_data.h"
#include "p_destruction2.h"
#include "p_spec.h"
#include "p_digwall.h"
#include "p_rewind.h"
#include "i_system.h"
void P_ExplodeMissile(mobj_t *m);
extern int p_breakablewalls;
extern int numtextures;
extern int p_keydoorshield;
}
extern "C" {int sv_chain_collapses=1,sv_hanging_fragments=1,sv_collapse_size=12;}
extern "C" int SV_Edited(float x,float y,float z);
static lab::Scene scene;
static lab::MapWorld mapWorld;
static void d2CancelBlasts();
static void d2PollBlasts(bool finish=false);
extern "C" int SV_Edited(float x,float y,float z){return SV_MapMode()&&mapWorld.edited({x,y,z});}
static std::vector<std::array<fixed_t,2>> mapHeights;
static unsigned serial=~0u;
static std::string saved;
static float previousDoorZ=0;
static mobj_t *pendingMissile=nullptr;
static mobj_t *directImpact=nullptr;
static mobj_t *actorMissile=nullptr;
static int actorImpactTic=-1,actorImpactResult=0;
static float pendingPoint[6];
static int pendingOwner;
static float unit(fixed_t x){return x/(float)FRACUNIT;}
#include "destruction2_runtime.inc"
static bool sectorMoves(int s,int plane){
 auto& sector=sectors[s];
 if(sector.tag||sector.specialdata)return true;
 if(!plane)return false;
 if(sector.ceilingheight<=sector.floorheight)return true;
 for(int j=0;j<sector.linecount;++j){
  const auto* l=sector.lines[j];if(l->backsector!=&sector)continue;
  switch(l->special){case 1:case 26:case 27:case 28:case 31:case 32:case 33:case 34:case 117:case 118:return true;}
 }
 return false;
}
// Ordinary map adapter: original sector/line IDs are retained for subsequent
// material, mover and trigger integration. Internal self-referencing lines
// are not boundaries of a solid.
static bool mappedSideways=false;
static lab::MapSource readMapSource(){
 std::vector<lab::MapRegion> regions;
 for(int s=0;s<numsectors;++s){
  auto& sector=sectors[s];lab::MapRegion region;
  region.sector=s;region.floor=unit(sector.floorheight);region.ceiling=unit(sector.ceilingheight);
  region.breakFloor=P_GlobalDigSolidFlat(s,0)!=0;region.breakCeiling=P_GlobalDigSolidFlat(s,1)!=0;
  region.movingFloor=sectorMoves(s,0);region.movingCeiling=sectorMoves(s,1);
  for(int j=0;j<sector.linecount;++j){
   auto* line=sector.lines[j];if(line->frontsector==line->backsector)continue;
   region.edges.push_back({{unit(line->v1->x),unit(line->v1->y),0},
    {unit(line->v2->x),unit(line->v2->y),0},int(line-lines)});
  }
  if(const auto *door=SD_Description(s)){region.slideCenter={door->x,door->y,0};region.slideAxis={door->ux,door->uy,0};region.slideHalfWidth=door->halfWidth;region.slideTop=door->top;region.slideOpen=door->openHeight;}
  regions.push_back(std::move(region));
 }
 lab::MapSource result;result.reset(std::move(regions));return result;
}
extern "C" int SV_CheckMapSource(){
 auto source=readMapSource();auto* player=players[0].mo;if(!player)return 0;
 lab::Vec p{unit(player->x),unit(player->y),unit(player->z)+28};
 if(source.sample(p)>=0){printf("FAIL map source: player starts inside solid\n");return 0;}
 int tx=int(std::floor(p.x/64)),ty=int(std::floor(p.y/64)),tz=int(std::floor(p.z/64));
 auto a=source.tile(tx,ty,tz),b=source.tile(tx+1,ty,tz);
 for(int z=0;z<17;++z)for(int y=0;y<17;++y){
  if(a.density[a.index(16,y,z)]!=b.density[b.index(0,y,z)])return 0;
 }
 int checked=0;
 for(int s=0;s<numsectors;++s){
  auto& sector=sectors[s];if(sector.ceilingheight<=sector.floorheight)continue;
  for(int j=0;j<sector.linecount;++j){
   auto* l=sector.lines[j];if(l->frontsector==l->backsector)continue;
   // Interior-facing samples on both sides of each original boundary test
   // overlapping/adjacent region membership across the actual map topology.
   float x=(unit(l->v1->x)+unit(l->v2->x))*.5f;
   float y=(unit(l->v1->y)+unit(l->v2->y))*.5f;
   float z=(unit(sector.floorheight)+unit(sector.ceilingheight))*.5f;
   if(!std::isfinite(source.sample({x,y,z})))return 0;
   ++checked;
  }
 }
 printf("PASS ordinary map source E%dM%d: %zu sectors, %d boundary probes, player air, exact adjacent tile samples\n",
  gameepisode,gamemap,source.regionCount(),checked);
 return 1;
}
static lab::Vec position(const mobj_t *m){return {unit(m->x),unit(m->y),unit(m->z)};}
int SV_MapMode(){return M_CheckParm((char*)"-solidmaps")!=0&&!netgame&&!demoplayback&&!demorecording;}
int SV_Active(){
 if(SV_MapMode()){
  if(!numsectors||!sectors)return 0;
  if(serial!=r_levelserial){
   d2CancelBlasts();
   mapWorld.reset(readMapSource());mappedSideways=SD_Enabled()!=0;mapWorld.slidingDoors(mappedSideways);mapHeights.clear();directImpact=nullptr;actorMissile=nullptr;
   for(int i=0;i<numsectors;++i)mapHeights.push_back({sectors[i].floorheight,sectors[i].ceilingheight});
   serial=r_levelserial;
  }
  if(mappedSideways!=(SD_Enabled()!=0)){mappedSideways=SD_Enabled()!=0;mapWorld.slidingDoors(mappedSideways);}
  return 1;
 }
 if(!M_CheckParm((char*)"-solidlab")||W_CheckNumForName((char*)"SOLIDLAB")<0||numsectors!=1||gameepisode!=1||gamemap!=1)return 0;
 if(serial!=r_levelserial){scene.createDoorTest();previousDoorZ=scene.doorZ;serial=r_levelserial;}
 return 1;
}
float SV_DoorRenderZ(float fraction){return paused?scene.doorZ:previousDoorZ+(scene.doorZ-previousDoorZ)*std::clamp(fraction,0.f,1.f);}
const lab::Scene *SV_Scene(){return !SV_MapMode()&&SV_Active()?&scene:nullptr;}
const lab::MapWorld *SV_MapWorld(){return SV_MapMode()&&SV_Active()?&mapWorld:nullptr;}
int SV_MapPosition(mobj_t *m,fixed_t x,fixed_t y){
 return SV_MapMode()&&SV_Active()&&(mapWorld.slidingNear({unit(x),unit(y),unit(m->z)},unit(m->radius),unit(m->height))||mapWorld.affected({unit(x),unit(y),unit(m->z)},unit(m->radius),unit(m->height)));
}
void SV_SectorChanged(sector_t *s){
 if(!SV_MapMode()||!SV_Active())return;
 int i=int(s-sectors);if(i<0||i>=numsectors)return;
 if(mapHeights[i][0]==s->floorheight&&mapHeights[i][1]==s->ceilingheight)return;
 mapHeights[i]={s->floorheight,s->ceilingheight};
 auto begin=std::chrono::steady_clock::now();
 mapWorld.heights(i,unit(s->floorheight),unit(s->ceilingheight));
 if(M_CheckParm((char*)"-profilesolid"))printf("SOLID sector %d tic %d %.3f ms\n",i,gametic,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
}
int SV_Slide(mobj_t* m){
 if(!SV_MapPosition(m,m->x+m->momx,m->y+m->momy))return 0;
 fixed_t dx=m->momx,dy=m->momy;
 // Surface collision has already rejected the full movement. Try tangent
 // directions, including diagonals for rounded crater rims, with projected
 // velocity so this cannot turn into a speed boost.
 float desiredX=unit(dx),desiredY=unit(dy),best=0;fixed_t bx=0,by=0;
 for(int i=0;i<16;++i){
  float angle=i*6.28318530718f/16,x=std::cos(angle),y=std::sin(angle);
  float amount=x*desiredX+y*desiredY;if(amount<=best)continue;
  fixed_t sx=(fixed_t)(x*amount*FRACUNIT),sy=(fixed_t)(y*amount*FRACUNIT),floor,ceiling;
  if(SV_Position(m,m->x+sx,m->y+sy,&floor,&ceiling)==1){best=amount;bx=sx;by=sy;}
 }
 if(best>0&&P_TryMove(m,m->x+bx,m->y+by)){m->momx=bx;m->momy=by;}
 else m->momx=m->momy=0;
 return 1;
}
static int solidPositionUncached(mobj_t *m,fixed_t x,fixed_t y,fixed_t *floor,fixed_t *ceiling){
 if(!SV_Active())return -1;
 float height=std::max(1.f,unit(m->height)),radius=std::min(unit(m->radius),height*.5f);
 lab::Vec p{unit(x),unit(y),unit(m->z)};
 bool mapped=SV_MapMode();
 if(mapped&&!SV_MapPosition(m,x,y))return -1;
 auto fits=[&](lab::Vec at){return mapped?mapWorld.fits(at,radius,height):scene.fits(at,radius,height);};
 if(!fits(p)){
  bool stepped=false;
  // A crater can lower support by less than our two-unit search stride.
  // Test the exact sector floor first: a full-height actor in a low room
  // cannot overshoot that floor without colliding with the ceiling.
  if(mapped&&!(m->flags&MF_MISSILE)){
   float floorZ=unit(R_PointInSubsector(x,y)->sector->floorheight);
   if(floorZ>p.z&&floorZ-p.z<=24&&fits({p.x,p.y,floorZ})){
    p.z=floorZ;stepped=true;
   }
  }
  // Doom step height is retained; missiles cannot step up.
  for(float dz=2;!stepped&&dz<=((m->flags&MF_MISSILE)?0:24);dz+=2)
   if(fits(p+lab::Vec{0,0,dz})){p.z+=dz;stepped=true;break;}
  if(!stepped)return 0;
 }
 // Missiles use the swept impact ray and the capsule fit above. They do not
 // stand on slopes, so searching for walkable support below/above a crater
 // adds no useful collision information.
 if(m->flags&MF_MISSILE){
  if(mapped){*floor=m->z-1024*FRACUNIT;*ceiling=m->z+1024*FRACUNIT;return 1;}
  *floor=(fixed_t)(scene.terrain.origin.z*FRACUNIT);
  *ceiling=(fixed_t)((scene.terrain.origin.z+(scene.terrain.nz-1)*scene.terrain.spacing)*FRACUNIT);
  return 1;
 }
 // The first vertical surface bounds the search, so it cannot jump through
 // a thin shelf. Refine capsule support only when an edge/slope needs it.
 auto bound=[&](bool upward){
  lab::Hit hit;int owner;
  lab::Vec start=p+lab::Vec{0,0,height*.5f},direction{0,0,upward?1.f:-1.f};
  if(!(mapped?mapWorld.ray(start,direction,4224,hit):scene.ray(start,direction,1024,hit,owner)))return p.z;
  float target=hit.point.z-(upward?height:0);
  if(fits({p.x,p.y,target}))return target;
  float good=p.z,bad=target;
  for(int i=0;i<16&&std::abs(good-bad)>.01f;++i){
   float mid=(good+bad)*.5f;
   if(fits({p.x,p.y,mid}))good=mid;else bad=mid;
  }
  return good;
 };
 *floor=(fixed_t)(bound(false)*FRACUNIT);*ceiling=(fixed_t)((bound(true)+height)*FRACUNIT);
 return 1;
}
int SV_Position(mobj_t *m,fixed_t x,fixed_t y,fixed_t *floor,fixed_t *ceiling){
 if(!SV_Active())return -1;
 if(!SV_MapMode())return solidPositionUncached(m,x,y,floor,ceiling);
 struct Support {std::array<fixed_t,6> query{};uint64_t revision=~uint64_t(0);int result=-1;fixed_t floor=0,ceiling=0;};
 static std::map<mobj_t*,Support> supports;
 static unsigned level=~0u;
 if(level!=r_levelserial||supports.size()>4096){supports.clear();level=r_levelserial;}
 auto& support=supports[m];
 std::array<fixed_t,6> query{x,y,m->z,m->height,m->radius,m->flags&MF_MISSILE};
 auto stamp=mapWorld.supportStamp({unit(x),unit(y),unit(m->z)},unit(m->radius));
 if(support.query==query&&support.revision==stamp){
  if(support.result==1){*floor=support.floor;*ceiling=support.ceiling;}
  return support.result;
 }
 int result=solidPositionUncached(m,x,y,floor,ceiling);
 support.query=query;support.revision=mapWorld.supportStamp({unit(x),unit(y),unit(m->z)},unit(m->radius));support.result=result;
 if(result==1){support.floor=*floor;support.ceiling=*ceiling;}
 return result;
}
void SV_Refresh(mobj_t *m){
 if(!SV_Active()||m->type==MT_PUFF)return;
 // A spent, gravity-free projectile is only an explosion animation. Its
 // impact point may overlap the crater rim; trying to step its old collision
 // capsule out of that rim every tic is both unnecessary and expensive.
 if((m->info->flags&MF_MISSILE)&&!(m->flags&MF_MISSILE)
    &&(m->flags&MF_NOGRAVITY))return;
 auto started=std::chrono::steady_clock::now();
 fixed_t floor,ceiling;
 if(SV_Position(m,m->x,m->y,&floor,&ceiling)==1){m->floorz=floor;m->ceilingz=ceiling;}
 if(M_CheckParm((char*)"-profilesolid")){double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();if(ms>.3)printf("SOLID support tic %d type %d flags %x %.3f ms\n",gametic,m->type,m->flags,ms);}
}
struct PendingCollapse {size_t cut;int due,generation;};
struct FallingSupport {lab::Vec start;int due,generation;};
static std::vector<PendingCollapse> pendingCollapses;
static std::vector<FallingSupport> fallingSupports;
static unsigned collapseLevel=~0u;
static int collapseGeneration=0,collapseTic=-1;
static void impact(float *point,int owner,float radius,float depth,bool smallChips=false,bool spherical=false);
static void collapseSync(){
 if(collapseLevel!=r_levelserial||(!sv_chain_collapses&&!p_destruction2)||!p_breakablewalls){pendingCollapses.clear();fallingSupports.clear();collapseLevel=r_levelserial;}
}
struct D2BlastRequest {
 lab::MapCut cut;int material,texture,generation,due;float chipScale=1;
};
struct D2BlastResult {
 lab::MapWorld world;std::vector<size_t> indices;std::vector<lab::Vec> crumbled;uint64_t version,ticket=0;double ms=0;
};
static std::vector<D2BlastRequest> d2BlastQueue;
static std::future<D2BlastResult> d2BlastJob;
static size_t d2BlastCount=0;
static std::unique_ptr<D2BlastResult> d2Prepared;
static uint64_t d2Ticket=0,d2PublishedTicket=0;
static bool d2LastPublishPrepared=false; // Profiling/test observation only.
static void d2CancelBlasts(){
 // Worker reads private C++ data only. Join before forgetting its future,
 // never apply an old level's or a rewound timeline's result.
 if(d2BlastJob.valid()){d2BlastJob.wait();try{d2BlastJob.get();}catch(...){}}
 d2Prepared.reset();++d2Ticket;d2PublishedTicket=0;
 d2BlastCount=0;d2BlastQueue.clear();
}
static bool d2ApplyCut(lab::MapWorld& world,const lab::MapCut& c){
 return world.blast(c.center,c.radius,c.sector,c.plane,c.anchor,c.capOrigin,c.capNormal,c.capDepth,c.maxDepth,c.stretch);
}
static void d2FinishedCut(const D2BlastRequest& request,size_t index){
 const auto& c=request.cut;
 auto origin=c.capOrigin;
 if(c.sector>=0&&c.sector<numsectors)origin.z+=unit(c.plane?sectors[c.sector].ceilingheight:sectors[c.sector].floorheight)-c.anchor;
 d2Burst(origin,c.capNormal*-1,c.radius,request.material,request.texture,request.chipScale);
 if(c.sector>=0)return; // Moving-panel cleanup already ran on the worker.
 collapseSync();
 auto nearby=std::find_if(pendingCollapses.begin(),pendingCollapses.end(),[&](const auto& p){return mapWorld.cutNear(p.cut,c.center,24);});
 if(nearby!=pendingCollapses.end()){nearby->cut=index;nearby->generation=std::min(nearby->generation,request.generation);}
 else if(pendingCollapses.size()<16)pendingCollapses.push_back({index,leveltime+18,request.generation});
}
static void d2StartBlasts(){
 if(d2BlastJob.valid()||d2Prepared||d2BlastQueue.empty())return;
 // Batch same-tick blast faces together. The bounded queue has one worker;
 // it cannot create a thread per fragment or read mutable engine globals.
 d2BlastCount=0;std::vector<lab::MapCut> cuts;
 for(const auto& r:d2BlastQueue){if(r.due!=d2BlastQueue.front().due)break;cuts.push_back(r.cut);++d2BlastCount;}
 auto start=std::chrono::steady_clock::now();
 auto snapshot=mapWorld.blastSnapshot(cuts);auto version=mapWorld.editVersion();auto ticket=++d2Ticket;
 // SV_Tick runs before the movers. Predict their intervening normal steps
 // using copied values only. A blocked/reversed door fails validation at
 // publication and takes the conservative current-height rebase path.
 std::vector<std::array<float,3>> heights;
 int steps=std::max(0,d2BlastQueue.front().due-leveltime);
 for(int i=0;i<numsectors;++i){auto* thinker=(thinker_t*)sectors[i].specialdata;
  if(!thinker||thinker->function.acp1!=(actionf_p1)T_VerticalDoor)continue;
  auto* door=(vldoor_t*)thinker;fixed_t ceiling=sectors[i].ceilingheight;
  if(door->direction==1)ceiling=(fixed_t)std::min<int64_t>(door->topheight,int64_t(ceiling)+int64_t(door->speed)*steps);
  else if(door->direction==-1)ceiling=(fixed_t)std::max<int64_t>(sectors[i].floorheight,int64_t(ceiling)-int64_t(door->speed)*steps);
  heights.push_back({float(i),unit(sectors[i].floorheight),unit(ceiling)});
 }
 if(M_CheckParm((char*)"-profilesolid"))printf("SOLID background snapshot tic %d faces %zu %.3f ms\n",leveltime,d2BlastCount,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
 try{
  d2BlastJob=std::async(std::launch::async,[world=std::move(snapshot),cuts=std::move(cuts),heights=std::move(heights),version,ticket]()mutable{
   auto start=std::chrono::steady_clock::now();D2BlastResult result;result.version=version;result.ticket=ticket;
   for(const auto& h:heights)world.heights(int(h[0]),h[1],h[2]);
   for(const auto& c:cuts){bool applied=d2ApplyCut(world,c);result.indices.push_back(applied?world.cutCount()-1:size_t(-1));
    if(applied&&c.sector>=0){auto removed=world.crumble();result.crumbled.insert(result.crumbled.end(),removed.begin(),removed.end());}}
   result.world=std::move(world);result.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   return result;
  });
 }catch(...){d2BlastCount=0;} // Resource failure: deadline path applies synchronously.
}
static void d2PollBlasts(bool finish){
 if(d2BlastQueue.empty())return;
 if(!p_destruction2||!p_breakablewalls){d2CancelBlasts();return;}
 if(!p_breachdoors&&std::any_of(d2BlastQueue.begin(),d2BlastQueue.end(),[](const auto& r){return r.cut.sector>=0&&r.cut.plane==1&&SD_Description(r.cut.sector);})){
  auto keep=d2BlastQueue;
  keep.erase(std::remove_if(keep.begin(),keep.end(),[](const auto& r){return r.cut.sector>=0&&r.cut.plane==1&&SD_Description(r.cut.sector);}),keep.end());
  d2CancelBlasts();d2BlastQueue=std::move(keep);
  if(d2BlastQueue.empty())return;
 }
 d2StartBlasts();
 // A fixed two-tick deadline keeps replay/rewind independent of CPU speed.
 // Normally the worker has finished in the intervening frames. On a slow
 // machine wait here rather than publishing geometry on a random tick.
 while(!d2BlastQueue.empty()&&(finish||leveltime>=d2BlastQueue.front().due)){
  size_t count=d2BlastCount?d2BlastCount:d2BlastQueue.size();bool installed=false;
  std::vector<size_t> indices;std::vector<lab::Vec> crumbled;double workerMs=0;
  auto start=std::chrono::steady_clock::now();
  if(d2Prepared||d2BlastJob.valid())try{
   auto result=d2Prepared?std::move(*d2Prepared):d2BlastJob.get();d2Prepared.reset();indices=std::move(result.indices);crumbled=std::move(result.crumbled);workerMs=result.ms;
   installed=mapWorld.commitBlasts(std::move(result.world),result.version);
   d2PublishedTicket=installed?result.ticket:0;
  }catch(...){installed=false;}
  // Gunfire, a moving sector or a collapse may have changed the field while
  // it was built. Reapply against that field; never overwrite newer damage.
  if(!installed){d2PublishedTicket=0;indices.clear();crumbled.clear();for(size_t n=0;n<count;++n){const auto& c=d2BlastQueue[n].cut;
   bool applied=d2ApplyCut(mapWorld,c);indices.push_back(applied?mapWorld.cutCount()-1:size_t(-1));
   if(applied&&c.sector>=0){auto removed=mapWorld.crumble();crumbled.insert(crumbled.end(),removed.begin(),removed.end());}}}
  d2LastPublishPrepared=installed;
  for(size_t n=0;n<count;++n)if(indices[n]!=size_t(-1))d2FinishedCut(d2BlastQueue[n],indices[n]);
  if(R_CraterCrumble)for(auto p:crumbled)R_CraterCrumble(p.x,p.y,p.z);
  d2BlastQueue.erase(d2BlastQueue.begin(),d2BlastQueue.begin()+count);d2BlastCount=0;
  if(M_CheckParm((char*)"-profilesolid"))printf("SOLID background blast tic %d faces %zu worker %.3f ms publish %.3f ms %s\n",leveltime,count,workerMs,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),installed?"prepared":"rebased");
  d2StartBlasts();
 }
}
// Renderer-only preview. Taking a ready result never changes live collision or
// the deterministic publication tick. The private field stays immutable here.
const lab::MapWorld *SV_PreviewDestruction(uint64_t *ticket){
 if(!p_destruction2||!p_breakablewalls||d2BlastQueue.empty())return nullptr;
 // Moving surfaces keep the existing predicted-height publication path.
 size_t count=0;for(const auto& request:d2BlastQueue){if(request.due!=d2BlastQueue.front().due)break;++count;}
 for(size_t n=0;n<count;++n){const auto& cut=d2BlastQueue[n].cut;
  if(cut.sector>=0&&sectorMoves(cut.sector,cut.plane))return nullptr;
 }
 // Start between ticks as soon as the complete impact batch is available.
 d2StartBlasts();
 if(!d2Prepared&&d2BlastJob.valid()&&d2BlastJob.wait_for(std::chrono::seconds(0))==std::future_status::ready){
  try{d2Prepared=std::make_unique<D2BlastResult>(d2BlastJob.get());}catch(...){return nullptr;}
 }
 if(!d2Prepared)return nullptr;
 *ticket=d2Prepared->ticket;return &d2Prepared->world;
}
uint64_t SV_PublishedDestruction(){return d2PublishedTicket;}
extern "C" void SV_FinishDestruction(){d2PollBlasts(true);}
extern "C" int I_TestBackgroundBlasts(){
 auto fail=[](const char* why){fprintf(stderr,"FAIL background destruction: %s\n",why);return -1;};
 if(!p_destruction2||!p_breakablewalls||!SV_Active())return fail("fixture options");
 auto* m=players[0].mo;if(!m)return 0;
 const int start=leveltime;const size_t original=mapWorld.cutCount();
 p_rewind=1;P_RewindClear();P_RewindCapture();
 float hit[6];int owner=0;bool queued=false;
 for(int n=0;n<16&&!queued;++n){float a=n*6.283185307f/16;
  if(SV_Trace(unit(m->x),unit(m->y),unit(m->z)+40,std::cos(a)*2048,std::sin(a)*2048,0,hit,&owner)<1){
   impact(hit,owner,24,0);queued=!d2BlastQueue.empty();
  }
 }
 if(!queued)return fail("no ordinary wall queued");
 auto request=d2BlastQueue.front();
 auto expected=mapWorld.blastSnapshot({request.cut});d2ApplyCut(expected,request.cut);
 const size_t expectedCount=expected.cutCount();
 if(expectedCount<=original)return fail("fixture cut removes no solid");
 ++leveltime;d2PollBlasts();P_RewindCapture();
 if(!d2BlastJob.valid())return fail("worker was not launched");
 d2BlastJob.wait(); // Even a completed worker must not publish before its tick.
 uint64_t previewTicket=0;const auto *preview=SV_PreviewDestruction(&previewTicket);
 if(!preview||preview->cutCount()!=expectedCount||!d2Prepared)return fail("ready immutable preview missing");
 d2StartBlasts();if(d2BlastJob.valid())return fail("preview started duplicate worker");
 if(mapWorld.cutCount()!=original)return fail("worker published early");
 ++leveltime;d2PollBlasts();P_RewindCapture();
 if(!d2BlastQueue.empty()||mapWorld.cutCount()!=expectedCount)return fail("deadline did not publish");
 if(SV_PublishedDestruction()!=previewTicket||d2Prepared)return fail("preview publication ticket did not match");
 for(const auto& entry:expected.tiles())if(mapWorld.tile(entry.first).volume.density!=entry.second.volume.density)return fail("serial field differs");
 P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
 if(leveltime!=start+1||mapWorld.cutCount()!=original||d2BlastQueue.size()!=1)return fail("rewind lost pending request");
 ++leveltime;d2PollBlasts();
 if(mapWorld.cutCount()!=expectedCount||!d2BlastQueue.empty())return fail("rewound pending request did not restart");
 // A save made immediately after impact must include its crater, not lose
 // an unfinished job. Loading discards any different, in-flight timeline.
 request.cut.radius+=3;request.due=leveltime+2;d2BlastQueue.push_back(request);d2StartBlasts();
 int size=SV_SaveSize();std::vector<unsigned char> bytes(size);SV_Save(bytes.data());
 auto savedCount=mapWorld.cutCount();if(!d2BlastQueue.empty()||savedCount<=expectedCount)return fail("save dropped pending blast");
 request.cut.radius+=3;d2BlastQueue.push_back(request);d2StartBlasts();SV_Load(bytes.data(),size);
 if(!d2BlastQueue.empty()||mapWorld.cutCount()!=savedCount)return fail("load applied an obsolete worker");
 // A moving sector forces a conservative rebase; newer gun cuts survive.
 request.cut.radius+=3;request.due=leveltime+2;d2BlastQueue.push_back(request);d2StartBlasts();
 auto gun=request.cut;gun.center.z+=16;gun.capOrigin.z+=16;gun.radius=4;d2ApplyCut(mapWorld,gun);
 auto beforeRebase=mapWorld.cutCount();leveltime+=2;d2PollBlasts();
 if(mapWorld.cutCount()!=beforeRebase+1)return fail("stale worker overwrote gunfire");
 request.cut.radius+=3;d2BlastQueue.push_back(request);d2StartBlasts();auto disabledCount=mapWorld.cutCount();
 p_destruction2=0;d2PollBlasts();p_destruction2=1;
 if(mapWorld.cutCount()!=disabledCount||!d2BlastQueue.empty()||d2BlastJob.valid())return fail("disabled worker survived");
 if(gameepisode==1&&gamemap==1){
  const auto* panel=SD_Description(26);if(!panel)return fail("moving door fixture");
  p_breachdoors=1;
  line_t* opener=nullptr;for(int n=0;n<sectors[26].linecount;++n){auto* l=sectors[26].lines[n];if(l->backsector==&sectors[26]&&l->special==1){opener=l;break;}}
  if(!opener)return fail("moving door opener");
  float nx=-panel->uy,ny=panel->ux,span=panel->halfDepth+24,z=unit(sectors[26].floorheight)+40;
  if(SV_Trace(panel->x-nx*span,panel->y-ny*span,z,nx*span*2,ny*span*2,0,hit,&owner)>=1)return fail("moving door ray");
  impact(hit,owner,4,.12f,true);
  if(d2BlastQueue.size()!=1||d2BlastQueue.front().cut.sector!=26)return fail("door bullet did not use worker queue");
  EV_VerticalDoor(opener,players[0].mo);auto* moving=(vldoor_t*)sectors[26].specialdata;
  if(!moving)return fail("door did not start opening");
  d2StartBlasts();
  for(int n=0;n<2;++n){T_VerticalDoor(moving);SV_SectorChanged(&sectors[26]);++leveltime;}
  d2PollBlasts();
  if(!d2LastPublishPrepared||!d2BlastQueue.empty())return fail("moving door rebuilt on the game thread");
  auto movingCut=mapWorld.damageCuts().back();
  float shift=unit(sectors[26].ceilingheight)-movingCut.anchor;
  if(mapWorld.sample(movingCut.capOrigin+lab::Vec{0,0,shift}+movingCut.capNormal*.05f)>=0)return fail("door cut lost its anchor");
  D2BlastRequest reversed{movingCut,D2_METAL,-1,0,leveltime+2};reversed.cut.radius+=2;
  d2BlastQueue.push_back(reversed);d2StartBlasts();moving->direction=-1;
  for(int n=0;n<2;++n){T_VerticalDoor(moving);SV_SectorChanged(&sectors[26]);++leveltime;}
  d2PollBlasts();if(d2LastPublishPrepared||!d2BlastQueue.empty())return fail("reversed door accepted obsolete height");
  auto protectedCount=mapWorld.cutCount();reversed.cut.radius+=2;reversed.due=leveltime+2;
  d2BlastQueue.push_back(reversed);d2StartBlasts();p_breachdoors=0;d2PollBlasts(true);
  if(!d2BlastQueue.empty()||d2BlastJob.valid()||mapWorld.cutCount()!=protectedCount)return fail("door-breach disable left queued damage active");
 }
 P_RewindClear();fprintf(stderr,"PASS background destruction: real impact dispatch, immutable preview and publication ticket, fixed deadline, serial-equivalent field, pending rewind, pending save/load, stale rebase, disable cancellation\n");
 fprintf(stderr,"PASS background door damage: bullet dispatch, predicted opening height, worker publication, anchored crater, reversal rebase\n");
 return 1;
}
static void tickCollapses(){
 collapseSync();if((!sv_chain_collapses&&!p_destruction2)||!p_breakablewalls||collapseTic==leveltime||leveltime%4)return;collapseTic=leveltime;
 for(auto it=pendingCollapses.begin();it!=pendingCollapses.end();++it)if(it->due<=leveltime){
  auto item=*it;pendingCollapses.erase(it);
  auto begin=std::chrono::steady_clock::now();
  auto removed=mapWorld.crumble(p_destruction2?64:std::clamp(sv_collapse_size,4,24),item.cut,p_destruction2?64:24);
  if(p_destruction2)d2Unsupported(removed);
  if(M_CheckParm((char*)"-profilesolid"))printf("SOLID collapse tic %d cut %zu removed %zu %.3f ms\n",leveltime,item.cut,removed.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
  int falling=0;
  for(auto p:removed){
   if(!p_destruction2&&R_CraterCrumble)R_CraterCrumble(p.x,p.y,p.z);
   if(item.generation>=2||falling>=2||fallingSupports.size()>=8)continue;
   lab::Hit hit;
   if(mapWorld.ray(p,{0,0,-1},192,hit)&&hit.distance>12){
    int delay=int(std::sqrt(2*hit.distance/420)*TICRATE);
    fallingSupports.push_back({p,leveltime+std::max(4,delay),item.generation+1});++falling;
   }
  }
  break;
 }
 for(auto it=fallingSupports.begin();it!=fallingSupports.end();++it)if(it->due<=leveltime){
  auto fall=*it;fallingSupports.erase(it);lab::Hit hit;
  if(mapWorld.ray(fall.start,{0,0,-1},192,hit)&&hit.normal.z>.5f){
   float point[6]={hit.point.x,hit.point.y,hit.point.z,hit.normal.x,hit.normal.y,hit.normal.z};
   collapseGeneration=fall.generation;impact(point,0,6,.4f);collapseGeneration=0;
   if(R_RubbleImpact)R_RubbleImpact(MT_TROOPSHOT,point[0],point[1],point[2],point[3],point[4],point[5]);
  }
  break;
 }
}
void SV_Tick(){
 if(!SV_Active()||!players[consoleplayer].mo)return;
 if(SV_MapMode()){
  d2PollBlasts();
  tickCollapses();
  for(int i=0;i<numsectors;++i)if(mapHeights[i][0]!=sectors[i].floorheight||mapHeights[i][1]!=sectors[i].ceilingheight){
   SV_SectorChanged(&sectors[i]);
  }
  d2Tick();d2Frames();
  return;
 }
 auto *p=players[consoleplayer].mo;float previous=scene.doorZ;previousDoorZ=previous;
 if(scene.doorZ==scene.doorTarget)return;
 scene.tick(1.f/TICRATE,position(p),unit(p->radius),unit(p->height));
 // Other actors can obstruct the leaf too.
 for(int i=0;i<numsectors;++i)for(mobj_t *m=sectors[i].thinglist;m;m=m->snext){
  if(!(m->flags&MF_SOLID)||m==p)continue;
  float height=std::max(1.f,unit(m->height)),radius=std::min(unit(m->radius),height*.5f);
  if(!scene.door.fits(position(m)-lab::Vec{0,0,scene.doorZ},radius,height,false)){
   scene.doorZ=previous;scene.doorTarget=scene.doorTravel;return;
  }
 }
}
void SV_Use(player_t *p){
 if(!SV_Active()||!p->mo)return;
 if(std::abs(unit(p->mo->x)-128)<80&&unit(p->mo->y)>24&&unit(p->mo->y)<168)
  scene.toggleDoor();
}
void SV_Player(player_t *p){
 if(!SV_Active()||SV_MapMode())return;
 p->mo->z=FRACUNIT/10;
 p->weaponowned[wp_missile]=true;p->weaponowned[wp_shotgun]=true;
 p->ammo[am_misl]=50;p->ammo[am_shell]=50;
 p->readyweapon=wp_missile;p->pendingweapon=wp_nochange;
 p->message="SOLID GEOMETRY TEST - USE OPENS DOOR";
 SV_Refresh(p->mo);
}
float SV_Trace(float x,float y,float z,float dx,float dy,float dz,float *point,int *owner){
 if(!SV_Active())return 1;
 lab::Vec delta{dx,dy,dz};float distance=lab::length(delta);if(distance<.001f)return 1;
 lab::Hit hit;int selected;
 if(SV_MapMode()){
  auto traceStart=std::chrono::steady_clock::now();
  bool traced=mapWorld.ray({x,y,z},delta*(1/distance),distance,hit);
  if(M_CheckParm((char*)"-profilegamesteps")){
   double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-traceStart).count();
   if(ms>2)printf("SOLID trace tic %d range %.1f %.3f ms\n",gametic,distance,ms);
  }
  if(!traced)return 1;
  selected=0;
 }else if(!scene.ray({x,y,z},delta*(1/distance),distance,hit,selected))return 1;
 if(point){point[0]=hit.point.x;point[1]=hit.point.y;point[2]=hit.point.z;
  point[3]=hit.normal.x;point[4]=hit.normal.y;point[5]=hit.normal.z;}
 if(owner)*owner=selected;
 return hit.distance/distance;
}
static void impact(float *point,int owner,float radius,float depth,bool smallChips,bool spherical){
 if(!SV_Active())return;
 if(SV_MapMode()){
  if(!p_breakablewalls)return;
  if(P_AnimatedWallPoint(point[0],point[1],point[2],point[3],point[4],point[5])){
   if(p_destruction2){int texture=-1,material=D2_Surface(point[0],point[1],point[2],point[3],point[4],point[5],&texture);
    d2Burst({point[0],point[1],point[2]},{point[3],point[4],point[5]},radius,material,texture,smallChips?.5f:1.f);}
   if(depth>0&&depth<=.5f&&R_SurfaceChip)R_SurfaceChip(point[0],point[1],point[2],point[3],point[4],point[5]);
   return;
  }
  int sector=-1,plane=0;float anchor=0;
  lab::Vec origin{point[0],point[1],point[2]},inward{-point[3],-point[4],-point[5]};
  float gain=spherical||std::abs(point[5])>.8f?1.f:std::clamp(float(p_wall_damage)/100,1.f,5.f);
  float stretch=depth>0?std::max(.01f,depth*2/radius)*gain:gain;
  lab::Vec center=origin+inward*(depth>0?-depth*gain:radius*.4f*gain);
  // Include the entire anisotropic cut and its inward offset, not just the hit.
  float shieldReach=radius*std::max(1.f,stretch)+std::abs(depth>0?-depth*gain:radius*.4f*gain);
  if(P_DoorShieldVolume(origin.x*FRACUNIT,origin.y*FRACUNIT,origin.z*FRACUNIT,shieldReach))return;
  mapWorld.solidOwner(origin+inward*.5f,sector,plane,anchor);
  // Off protects the whole panel, including shallow bullet/rocket craters.
  // The explicitly enabled third-rocket blowout remains a separate rule.
  if(sector>=0&&plane==1&&SD_Description(sector)&&!p_breachdoors)return;
  if(sector>=0&&plane==1&&P_DoorShieldImpact(sector,point[0]*FRACUNIT,point[1]*FRACUNIT,point[2]*FRACUNIT))return;
  if(sector>=0&&std::abs(point[5])>.8f&&!P_GlobalDigSolidFlat(sector,plane))return;
  if(sector>=0&&!sectorMoves(sector,plane))sector=-1;
  int material=D2_CONCRETE,texture=-1;
  if(p_destruction2){material=D2_Surface(origin.x,origin.y,origin.z,point[3],point[4],point[5],&texture);
   float scale=D2_Strength(material);radius=std::clamp(radius*std::sqrt(scale),1.f,spherical?128.f:64.f);depth*=scale;
   stretch=depth>0?std::max(.01f,depth*2/radius)*gain:gain;
   center=origin+inward*(depth>0?-depth*gain:radius*.4f*gain);
  }
  if(M_CheckParm((char*)"-profilesolid"))printf("MAP impact %.2f %.2f %.2f normal %.2f %.2f %.2f owner %d plane %d anchor %.2f\n",
   point[0],point[1],point[2],point[3],point[4],point[5],sector,plane,anchor);
  float cap=1e9f;
  // Crater facets can face upward/downward. The owning panel, rather than
  // the new facet's slope, decides whether the door-breach switch applies.
  bool door=sector>=0&&plane==1&&SD_Description(sector);
  if(!(door?p_breachdoors:p_throughwalls)){
   // Retain a backing layer before the next original air interval. This
   // stops a cosmetic crater silently opening a shortcut with breaches off.
   bool entered=false;
   for(float d=1;d<=P_GlobalDigMaxDepth()+4;d+=2){
    float solid=mapWorld.originalDepth(origin+inward*d);
    if(solid>0)entered=true;
    else if(entered){
     // Four units can fit between adjacent field samples and disappear
     // after another hit. A protected door needs a sampled solid core.
     float backing=door?lab::MapSource::step*2+2:4;
     cap=std::max(0.f,d-backing);break;
    }
   }
  }
  else if(p_destruction2&&radius>=16&&depth>0){
   // Only finish a thin backing when the corresponding breach is permitted.
   bool entered=false;for(float d=1;d<=128;++d){float solid=mapWorld.originalDepth(origin+inward*d);
    if(solid>0)entered=true;else if(entered){
     if(d>depth*gain&&d-depth*gain<=4){depth=(d+2)/gain;stretch=std::clamp(depth*2/radius*gain,.01f,5.f);center=origin-inward*(depth*gain);}
     break;
    }}
  }
  auto blastStart=std::chrono::steady_clock::now();
  if(M_CheckParm((char*)"-profilesolid"))printf("MAP cut cap %.2f door %d sector %d plane %d breach %d\n",cap,int(door),sector,plane,p_breachdoors);
  if(p_destruction2&&((!smallChips&&radius>=12)||(sector>=0&&plane==1&&SD_Description(sector)))&&!M_CheckParm((char*)"-syncsolidblasts")){
   if(d2BlastQueue.size()>=128)d2PollBlasts(true);
   d2BlastQueue.push_back({{center,radius,sector,plane,anchor,origin,inward,cap,float(P_GlobalDigMaxDepth()),stretch},material,texture,collapseGeneration,leveltime+2,smallChips?.5f:1.f});
   if(depth>0&&depth<=.5f&&R_SurfaceChip)R_SurfaceChip(point[0],point[1],point[2],point[3],point[4],point[5]);
   return;
  }
  bool applied=mapWorld.blast(center,radius,sector,plane,anchor,origin,inward,cap,float(P_GlobalDigMaxDepth()),stretch);
  if(applied&&p_destruction2)d2Burst(origin,inward*-1,radius,material,texture,smallChips?.5f:1.f);
  if(M_CheckParm((char*)"-profilesolid"))printf("SOLID map blast tic %d radius %.2f depth %.2f: %.3f ms\n",gametic,radius,depth,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-blastStart).count());
  if(M_CheckParm((char*)"-profilesolid"))printf("MAP cut applied %d center %.2f %.2f %.2f sample %.2f\n",
   int(applied),center.x,center.y,center.z,mapWorld.sample(origin+inward*.5f));
  if(depth>0&&depth<=.5f&&R_SurfaceChip)R_SurfaceChip(point[0],point[1],point[2],point[3],point[4],point[5]);
  if(applied){
   collapseSync();
   // Dynamic doors/lifts retain their existing immediate tiny-fragment cleanup.
   if((sv_chain_collapses||p_destruction2)&&sector<0&&radius>=4){
    // A full queue drops extra cosmetic support checks rather than falling
    // back to synchronous scans during sustained plasma fire.
    auto nearby=std::find_if(pendingCollapses.begin(),pendingCollapses.end(),[&](const auto &p){return mapWorld.cutNear(p.cut,center,24);});
    if(nearby!=pendingCollapses.end()){nearby->cut=mapWorld.cutCount()-1;nearby->generation=std::min(nearby->generation,collapseGeneration);}
    else if(pendingCollapses.size()<16)pendingCollapses.push_back({mapWorld.cutCount()-1,leveltime+((sv_hanging_fragments||p_destruction2)?18:1),collapseGeneration});
   }else for(auto p:mapWorld.crumble())if(R_CraterCrumble)R_CraterCrumble(p.x,p.y,p.z);
  }
  return;
 }
 auto begin=std::chrono::steady_clock::now();
 scene.blast({point[0]-point[3]*radius*.4f,point[1]-point[4]*radius*.4f,point[2]-point[5]*radius*.4f},radius,owner);
 if(M_CheckParm((char*)"-profilesolid"))printf("SOLID impact owner %d radius %.0f: %.3f ms\n",owner,radius,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
}
// A single isotropic volume for the energy-test explosion. Reuse normal
// surface shields, material strength, depth caps and background publication.
void SV_SphericalImpact(float *point,float radius){impact(point,0,radius,0,false,true);}
void SV_Impact(float *point,int owner,float radius){
 if(SV_MapMode()&&radius<=2)impact(point,owner,4,.12f,true);
 else impact(point,owner,radius,0);
}
void SV_Missile(mobj_t *m){
 if(!SV_Active()||!(m->flags&MF_MISSILE))return;
 float hit[6];int owner;
 float f=SV_Trace(unit(m->x),unit(m->y),unit(m->z),unit(m->momx),unit(m->momy),unit(m->momz),hit,&owner);
 if(f>=1)return;
 P_UnsetThingPosition(m);
 m->x=(fixed_t)((hit[0]+hit[3]*.2f)*FRACUNIT);m->y=(fixed_t)((hit[1]+hit[4]*.2f)*FRACUNIT);m->z=(fixed_t)((hit[2]+hit[5]*.2f)*FRACUNIT);
 P_SetThingPosition(m);
 if(P_RomeroStick(m,hit[3],hit[4],hit[5]))return;
 pendingMissile=m;pendingOwner=owner;std::copy(hit,hit+6,pendingPoint);
 P_ExplodeMissile(m);
 pendingMissile=nullptr;
}
// Actor collisions stop a missile before its forward surface trace. Probe
// the victim's actual support, including excavated floors, before death moves it.
int SV_ActorGroundImpact(mobj_t *m,mobj_t *victim){
 if(!m||!victim||m->type!=MT_ROCKET||!SV_MapMode()||!SV_Active()||!p_breakablewalls)return 0;
 if(!(m->target&&m->target->player?p_player_surface_damage:p_monster_surface_damage))return 0;
 float hit[6];int owner;
 if(SV_Trace(unit(victim->x),unit(victim->y),unit(victim->z)+2,0,0,-6,hit,&owner)>=1||hit[5]<.5f)return 0;
 impact(hit,owner,24.f,4.f);
 if(R_RubbleImpact)R_RubbleImpact(m->type,hit[0],hit[1],hit[2],hit[3],hit[4],hit[5]);
 return 1;
}
void SV_MonsterContact(mobj_t *m,mobj_t *victim){
 if(!SV_MapMode()||!SV_Active())return;
 actorMissile=m;actorImpactTic=gametic;
 actorImpactResult=SV_ActorGroundImpact(m,victim);
}
int SV_Explode(mobj_t *m){
 if(!SV_Active()||!(m->flags&MF_MISSILE))return 0;
 directImpact=nullptr;
 if(actorMissile==m&&actorImpactTic==gametic){
  actorMissile=nullptr;
  // A direct actor collision must not also carve a wall behind the victim.
  // Rocket radius damage still runs, but does not repeat this surface cut.
  directImpact=m;return actorImpactResult;
 }
 if(SV_MapMode()&&
    !(m->target&&m->target->player?p_player_surface_damage:p_monster_surface_damage))return 0;
 float hit[6];int owner;
 if(pendingMissile==m){std::copy(pendingPoint,pendingPoint+6,hit);owner=pendingOwner;}
 else {
  lab::Vec direction=lab::normalized({unit(m->momx),unit(m->momy),unit(m->momz)});
  float range=lab::length({unit(m->momx),unit(m->momy),unit(m->momz)})+unit(m->radius)+2;
  if(SV_Trace(unit(m->x),unit(m->y),unit(m->z),direction.x*range,direction.y*range,direction.z*range,hit,&owner)>=1)return 0;
 }
 if(SV_MapMode()){
  float radius=m->type==MT_PLASMA?8.f:24.f;
  float depth=m->type==MT_ROCKET?4.f:m->type==MT_BFG?8.f:m->type==MT_PLASMA?.35f:.5f;
  impact(hit,owner,radius,depth,m->type==MT_PLASMA);
  if(p_breakablewalls&&R_RubbleImpact)R_RubbleImpact(m->type,hit[0],hit[1],hit[2],hit[3],hit[4],hit[5]);
 }else SV_Impact(hit,owner,m->type==MT_ROCKET?18.f:4.f);
 directImpact=m;return 1;
}
void SV_Blast(mobj_t *m,int radius){
 if(!SV_MapMode()||!SV_Active()||!p_breakablewalls)return;
 if(m->type!=MT_BARREL&&!(m->target&&m->target->player?p_player_surface_damage:p_monster_surface_damage))return;
 if(directImpact==m){directImpact=nullptr;return;}
 lab::Vec start=position(m);if(m->type==MT_BARREL)start.z+=unit(m->height)*.5f;
 float nearest=std::min(96.f,float(radius)),best[6];bool found=false;
 for(int z=-1;z<=1;++z)for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
  if(!x&&!y&&!z)continue;
  lab::Vec d=lab::normalized({float(x),float(y),float(z)});float point[6];int owner;
  float fraction=SV_Trace(start.x,start.y,start.z,d.x*nearest,d.y*nearest,d.z*nearest,point,&owner);
  if(fraction<1){nearest*=fraction;std::copy(point,point+6,best);found=true;}
 }
 if(found){
  impact(best,0,24.f,std::max(.5f,4.f*(1-nearest/128)));
  if(R_RubbleImpact)R_RubbleImpact(m->type==MT_BARREL?MT_ROCKET:m->type,best[0],best[1],best[2],best[3],best[4],best[5]);
 }
}
static bool sightNeedsSolid(const lab::MapWorld& world,const mobj_t *a,const mobj_t *b,bool sideways){
 // Native BSP sight already follows ordinary vertical doors and platforms.
 // Sideways panels have different apertures, so keep their solid queries.
 if(sideways)return true;
 if(!world.cutCount())return false;
 // Enclose the whole sight cone (eye to target's full height), rather than
 // checking only its endpoints: a breach may lie halfway along the view.
 float ax=unit(a->x),ay=unit(a->y),az=unit(a->z)+unit(a->height)*.75f;
 float bx=unit(b->x),by=unit(b->y),bz=unit(b->z),top=bz+unit(b->height);
 float low=std::min({az,bz,top}),high=std::max({az,bz,top});
 float radius=std::max(std::abs(ax-bx),std::abs(ay-by))*.5f+1;
 // affected() includes each cut's conservative fracture/stretch bounds and
 // its current mover anchor. False positives retain the detailed path.
 return world.affected({(ax+bx)*.5f,(ay+by)*.5f,low-1},radius,high-low+2);
}
int SV_Sight(mobj_t *a,mobj_t *b){
 if(!SV_Active())return -1;
 if(SV_MapMode()&&!sightNeedsSolid(mapWorld,a,b,mappedSideways))return -1;
 for(float factor:{.25f,.5f,.75f})
  if(SV_Trace(unit(a->x),unit(a->y),unit(a->z)+unit(a->height)*.75f,
     unit(b->x-a->x),unit(b->y-a->y),unit(b->z)+unit(b->height)*factor-unit(a->z)-unit(a->height)*.75f,nullptr,nullptr)>=1)return 1;
 return 0;
}
extern "C" int SV_CheckSightRouting(){
 if(!SV_MapMode()||!SV_Active()||!players[0].mo)return 0;
 auto original=mapWorld.rewindState();auto state=original;state.cuts.clear();
 mapWorld.rewindRestore(state);
 mobj_t a=*players[0].mo,b=a;b.x+=128*FRACUNIT;
 auto needed=[&](){return sightNeedsSolid(mapWorld,&a,&b,false);};
 if(needed()||SV_Sight(&a,&b)!=-1)I_Error("Intact map sight did not delegate to BSP");
 lab::MapCut cut;cut.center={unit(a.x)+64,unit(a.y)+1024,unit(a.z)+42};cut.radius=16;
 state.cuts={cut};mapWorld.rewindRestore(state);
 if(needed()||SV_Sight(&a,&b)!=-1)I_Error("Distant excavation disabled BSP sight");
 cut.center.y=unit(a.y);state.cuts={cut};mapWorld.rewindRestore(state);
 if(!needed()||SV_Sight(&a,&b)<0)I_Error("Sight cone crossing excavation did not retain solid trace");
 std::stringstream saved(std::ios::in|std::ios::out|std::ios::binary);
 if(!mapWorld.save(saved))I_Error("Sight routing save fixture failed");
 mapWorld.rewindRestore(original);saved.seekg(0);
 if(!mapWorld.load(saved)||!needed())I_Error("Loaded excavation lost solid sight");
 cut.center.z+=1024;state.cuts={cut};mapWorld.rewindRestore(state);
 if(needed())I_Error("Vertically distant excavation disabled BSP sight");
 // A stretched crater can overlap the cone even when its centre is far away.
 cut.center={unit(b.x)+48,unit(a.y),unit(a.z)+42};cut.radius=16;cut.stretch=5;cut.capNormal={1,0,0};
 state.cuts={cut};mapWorld.rewindRestore(state);
 if(!needed())I_Error("Stretched excavation escaped sight bounds");
 // Door-anchored cuts must follow their current sector height.
 int sector=int(a.subsector->sector-sectors);
 cut.center={unit(a.x)+64,unit(a.y),unit(a.z)+42};cut.stretch=1;cut.sector=sector;cut.plane=0;cut.anchor=unit(sectors[sector].floorheight);
 state=original;state.cuts={cut};mapWorld.rewindRestore(state);
 if(!needed())I_Error("Anchored excavation lost solid sight");
 for(auto &height:state.heights)if(int(height[0])==sector)height[1]+=1024;
 mapWorld.rewindRestore(state);
 if(needed())I_Error("Sight bounds did not follow moving excavation");
 state=original;state.cuts.clear();mapWorld.rewindRestore(state);
 if(needed())I_Error("Rewind to intact geometry retained solid sight");
 if(!sightNeedsSolid(mapWorld,&a,&b,true))I_Error("Sliding panel sight bypassed solid geometry");
 mapWorld.rewindRestore(original);
 puts("PASS solid sight routing: intact/distant BSP fallback, crossing/stretched/moving cuts, save/load, rewind and sliding panels");return 1;
}
int SV_SaveSize(){
 if(!SV_Active())return 0;
 d2PollBlasts(true);
 std::ostringstream stream(std::ios::binary);
 if(SV_MapMode()){mapWorld.save(stream);d2Save(stream);}else scene.save(stream);
 saved=stream.str();return (int)saved.size()+8;
}
int SV_Save(unsigned char *data){
 if(!SV_Active())return 0;
 int length=(int)saved.size();memcpy(data,saved.data(),length);memcpy(data+length,&length,4);memcpy(data+length+4,"SVEN",4);return length+8;
}
void SV_Load(const unsigned char *data,int length){
 d2CancelBlasts();
 pendingCollapses.clear();fallingSupports.clear();collapseLevel=r_levelserial;
 if(!SV_Active()||length<8||memcmp(data+length-4,"SVEN",4))return;
 int size;memcpy(&size,data+length-8,4);if(size<0||size>length-8)return;
 std::string bytes((const char*)data+length-8-size,size);std::istringstream stream(bytes,std::ios::binary);
 if(SV_MapMode()){
  // The native save has already restored the sector heights. Rebuild the
  // source from those heights before applying anchored damage records.
  mapWorld.reset(readMapSource());mappedSideways=SD_Enabled()!=0;mapWorld.slidingDoors(mappedSideways);mapHeights.clear();
  for(int i=0;i<numsectors;++i)mapHeights.push_back({sectors[i].floorheight,sectors[i].ceilingheight});
  if(!mapWorld.load(stream))printf("Solid map damage record was rejected; no geometry edits restored.\n");
  else {
   auto state=mapWorld.rewindState();auto count=state.cuts.size();
   state.cuts.erase(std::remove_if(state.cuts.begin(),state.cuts.end(),[](const auto &cut){
    auto p=cut.capOrigin;
    if(cut.sector>=0&&cut.sector<numsectors)p.z+=unit(cut.plane?sectors[cut.sector].ceilingheight:sectors[cut.sector].floorheight)-cut.anchor;
    return P_AnimatedWallPoint(p.x,p.y,p.z,-cut.capNormal.x,-cut.capNormal.y,-cut.capNormal.z)!=0;
   }),state.cuts.end());
   if(state.cuts.size()!=count){mapWorld.rewindRestore(state);printf("Protected animated walls: removed %zu old cuts from loaded geometry.\n",count-state.cuts.size());}
   if(sv_chain_collapses||p_destruction2){
   size_t first=mapWorld.cutCount()>16?mapWorld.cutCount()-16:0;
   for(size_t i=first;i<mapWorld.cutCount();++i)if(mapWorld.staticCut(i))pendingCollapses.push_back({i,leveltime+18,0});
   }
  }
  d2Load(stream);
 }else {scene.load(stream);previousDoorZ=scene.doorZ;}
}

#include "rewind_state.h"
extern "C" void SV_RewindState(void) {
 int active=SV_Active();REWIND_STATE(active);
 if(!active)return;
 if(SV_MapMode()) {
  if(P_RewindRestoring())d2CancelBlasts();
  auto state=mapWorld.rewindState();
  doomrewind::vector(state.cuts);doomrewind::vector(state.heights);
  if(P_RewindRestoring()){
   auto start=std::chrono::steady_clock::now();mapWorld.rewindRestore(state);
   if(M_CheckParm((char*)"-profilerewind"))printf("REWIND solid cuts %zu %.3f ms\n",state.cuts.size(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
  }
  doomrewind::vector(mapHeights);
  // Pending cuts belong to the snapshot too; futures never do. Restoring
  // restarts the isolated work with the original deterministic deadline.
  doomrewind::vector(d2BlastQueue);
 }else doomrewind::object(scene,scene.terrain.density.size()*16+scene.door.density.size()*16);
 doomrewind::vector(pendingCollapses);doomrewind::vector(fallingSupports);
 doomrewind::vector(d2Fragments);doomrewind::vector(d2DoorEnergy);REWIND_STATE(d2Level);REWIND_STATE(d2Seed);REWIND_STATE(d2LastTick);REWIND_STATE(d2FrameTick);REWIND_STATE(d2SupportRevision);
 REWIND_STATE(collapseLevel);REWIND_STATE(collapseGeneration);REWIND_STATE(collapseTic);
 REWIND_STATE(previousDoorZ);REWIND_STATE(actorImpactTic);REWIND_STATE(actorImpactResult);
 REWIND_STATE(actorMissile);REWIND_STATE(directImpact);REWIND_STATE(pendingMissile);
 REWIND_STATE(pendingPoint);REWIND_STATE(pendingOwner);
}
