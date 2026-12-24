// Both paths use exactly the same leaf clipping. The private preparation only
// warms patch caches; ordinary rendering still decides visibility and lighting.
static std::atomic<unsigned> solidSkinStageHits{0},solidSkinStageChecks{0};
struct SolidSkinCache {
 uint64_t revision=0;std::vector<Vertex> source,output;bool staged=false;
};
static lab::Vec solidSkinPosition(const Vertex& v){return {v.x,v.y,v.z};}
static Vertex solidSkinInterpolate(Vertex a,const Vertex& b,float t){
 auto lerp=[&](float x,float y){return x+(y-x)*t;};
 a.x=lerp(a.x,b.x);a.y=lerp(a.y,b.y);a.z=lerp(a.z,b.z);
 a.u=lerp(a.u,b.u);a.v=lerp(a.v,b.v);a.light=lerp(a.light,b.light);
 a.red=lerp(a.red,b.red);a.green=lerp(a.green,b.green);a.blue=lerp(a.blue,b.blue);
 a.sunU=lerp(a.sunU,b.sunU);a.sunV=lerp(a.sunV,b.sunV);return a;
}
static uint64_t solidSkinKey(int material,const Vertex& a,const Vertex& b,const Vertex& c){
 Vertex source[3]={a,b,c};uint64_t hash=uint64_t(material);solidHashBytes(hash,source,sizeof(source));return hash;
}
static void prepareSolidSkinPatch(const lab::MapWorld *world,Vertex a,Vertex b,Vertex c,SolidSkinCache& patch){
 Vertex source[3]={a,b,c};bool mayRemove=true;
 // Include the backing samples in the fingerprint for both live and staged cuts.
 const auto origin=solidSkinPosition(a);
 const auto normal=lab::normalized(lab::cross(solidSkinPosition(b)-origin,solidSkinPosition(c)-origin));
 const auto offset=normal*lab::MapSource::step;
 const lab::Vec pad{std::abs(offset.x),std::abs(offset.y),std::abs(offset.z)};
 uint64_t stamp=world->skinStamp({std::min({a.x,b.x,c.x})-pad.x,std::min({a.y,b.y,c.y})-pad.y,std::min({a.z,b.z,c.z})-pad.z},
                               {std::max({a.x,b.x,c.x})+pad.x,std::max({a.y,b.y,c.y})+pad.y,std::max({a.z,b.z,c.z})+pad.z},&mayRemove);
 if(patch.revision==stamp&&patch.source.size()==3&&!memcmp(patch.source.data(),source,sizeof(source))){
  if(patch.staged)++solidSkinStageHits;
  if(patch.staged&&M_CheckParm((char*)"-verifystagedskins")){
   ++solidSkinStageChecks;SolidSkinCache reference;prepareSolidSkinPatch(world,a,b,c,reference);
   if(reference.output.size()!=patch.output.size()||(!patch.output.empty()&&memcmp(reference.output.data(),patch.output.data(),patch.output.size()*sizeof(Vertex))))
    I_Error("Staged wall/floor clipping differs from live clipping");
  }
  patch.staged=false;return;
 }
 patch.staged=false;patch.revision=stamp;patch.source.assign(source,source+3);patch.output.clear();
 if(!mayRemove){patch.output=patch.source;return;}
 auto removal=[&](lab::Vec p){return world->skinRemoval(p,offset);};
 bool fullyKept=true;
 for(const auto& polygon:lab::partitionSkin(a,b,c,solidSkinPosition,solidSkinInterpolate)){
  std::vector<Vertex> kept;Vertex previous=polygon.back();float pd=removal(solidSkinPosition(previous));
  for(Vertex current:polygon){
   float cd=removal(solidSkinPosition(current));fullyKept=fullyKept&&cd<=0;
   if((pd<=0)!=(cd<=0))kept.push_back(solidSkinInterpolate(previous,current,pd/(pd-cd)));
   if(cd<=0)kept.push_back(current);previous=current;pd=cd;
  }
  for(size_t n=1;n+1<kept.size();++n)patch.output.insert(patch.output.end(),{kept[0],kept[n],kept[n+1]});
 }
 if(fullyKept)patch.output=patch.source;
}
struct SolidSkinNode {int material,depth;Vertex a,b,c;};
struct SolidSkinStage {
 uint64_t ticket=0;unsigned level=~0u,epoch=~0u;int mode=-1;
 std::vector<std::pair<lab::Vec,lab::Vec>> boxes;
 std::vector<SolidSkinNode> stack;
 std::map<int,std::map<uint64_t,SolidSkinCache>> patches;
} solidSkinStage;
static bool solidSkinOverlap(const SolidSkinNode& n,lab::Vec lo,lab::Vec hi){
 return std::max({n.a.x,n.b.x,n.c.x})>=lo.x&&std::min({n.a.x,n.b.x,n.c.x})<=hi.x&&
        std::max({n.a.y,n.b.y,n.c.y})>=lo.y&&std::min({n.a.y,n.b.y,n.c.y})<=hi.y&&
        std::max({n.a.z,n.b.z,n.c.z})>=lo.z&&std::min({n.a.z,n.b.z,n.c.z})<=hi.z;
}
static bool solidSkinStageEnabled(){
 return p_destruction2&&p_breakablewalls&&!paused&&!P_RewindActive()&&
        !M_CheckParm((char*)"-nostagedcraters")&&!M_CheckParm((char*)"-nostagedskins");
}
// Capture original source triangles before the live clipper replaces batches.
// Later camera/light changes simply fail the normal byte-for-byte cache check.
static void captureSolidSkinStage(){
 if(!solidSkinStageEnabled()){solidSkinStage={};return;}
 uint64_t ticket=0;const auto* preview=SV_PreviewDestruction(&ticket);
 if(!preview){solidSkinStage={};return;}
 if(solidSkinStage.ticket==ticket&&solidSkinStage.level==r_levelserial&&solidSkinStage.epoch==movingDoorEpoch&&solidSkinStage.mode==settings.materialRubble)return;
 solidSkinStage={};solidSkinStage.ticket=ticket;solidSkinStage.level=r_levelserial;
 solidSkinStage.epoch=movingDoorEpoch;solidSkinStage.mode=settings.materialRubble;
 const auto* live=SV_MapWorld();
 for(const auto& entry:preview->tiles())if(entry.second.edited){
  auto old=live->tiles().find(entry.first);const auto& v=entry.second.volume;
  if(old!=live->tiles().end()&&old->second.volume.density==v.density&&old->second.volume.base==v.base)continue;
  lab::Vec lo=v.point(16,16,16),hi=v.origin;
  for(int z=0;z<v.nz;++z)for(int y=0;y<v.ny;++y)for(int x=0;x<v.nx;++x){
   auto i=v.index(x,y,z);if(v.density[i]>=v.base[i]-.01f)continue;auto p=v.point(x,y,z);
   lo={std::min(lo.x,p.x-4),std::min(lo.y,p.y-4),std::min(lo.z,p.z-4)};
   hi={std::max(hi.x,p.x+4),std::max(hi.y,p.y+4),std::max(hi.z,p.z+4)};
  }
  solidSkinStage.boxes.push_back({lo,hi});
 }
 for(const auto& batch:batches)for(size_t i=0;i+2<batch.second.size();i+=3){
  SolidSkinNode node{batch.first,0,batch.second[i],batch.second[i+1],batch.second[i+2]};
  for(const auto& box:solidSkinStage.boxes)if(solidSkinOverlap(node,box.first,box.second)){solidSkinStage.stack.push_back(node);break;}
 }
}
static void advanceSolidSkinStage(const lab::MapWorld *preview,uint64_t ticket,uint64_t until){
 if(!solidSkinStageEnabled()||solidSkinStage.ticket!=ticket||solidSkinStage.stack.empty())return;
 auto start=SDL_GetTicksNS();size_t completed=0;
 while(!solidSkinStage.stack.empty()&&SDL_GetTicksNS()<until){
  auto n=solidSkinStage.stack.back();solidSkinStage.stack.pop_back();bool nearby=false;
  for(const auto& box:solidSkinStage.boxes)if(solidSkinOverlap(n,box.first,box.second)){nearby=true;break;}
  if(!nearby)continue;
  float ab=lab::length(solidSkinPosition(n.a)-solidSkinPosition(n.b)),bc=lab::length(solidSkinPosition(n.b)-solidSkinPosition(n.c)),ca=lab::length(solidSkinPosition(n.c)-solidSkinPosition(n.a));
  if(std::max({ab,bc,ca})>16&&n.depth<32){
   auto push=[&](Vertex a,Vertex b,Vertex c){solidSkinStage.stack.push_back({n.material,n.depth+1,a,b,c});};
   if(ab>=bc&&ab>=ca){auto m=solidSkinInterpolate(n.a,n.b,.5f);push(m,n.b,n.c);push(n.a,m,n.c);}
   else if(bc>=ca){auto m=solidSkinInterpolate(n.b,n.c,.5f);push(n.a,m,n.c);push(n.a,n.b,m);}
   else {auto m=solidSkinInterpolate(n.c,n.a,.5f);push(m,n.b,n.c);push(n.a,n.b,m);}
   continue;
  }
  auto& patch=solidSkinStage.patches[n.material][solidSkinKey(n.material,n.a,n.b,n.c)];
  prepareSolidSkinPatch(preview,n.a,n.b,n.c,patch);patch.staged=true;++completed;
 }
 if(M_CheckParm((char*)"-profileskins"))printf("SKIN stage ticket %llu %.3f ms leaves %zu pending %zu\n",(unsigned long long)ticket,(SDL_GetTicksNS()-start)/1e6,completed,solidSkinStage.stack.size());
}
template<class Caches> static void adoptSolidSkinStage(Caches& caches){
 if(!solidSkinStage.ticket)return;
 if(!solidSkinStageEnabled()||solidSkinStage.level!=r_levelserial||solidSkinStage.epoch!=movingDoorEpoch||solidSkinStage.mode!=settings.materialRubble){solidSkinStage={};return;}
 if(solidSkinStage.ticket!=SV_PublishedDestruction())return;
 size_t count=0;
 for(auto& material:solidSkinStage.patches)for(auto& patch:material.second){
  // The live clipper validates each field stamp before using any output.
  caches[material.first].patches[patch.first]=std::move(patch.second);++count;
 }
 if(M_CheckParm((char*)"-profileskins"))printf("SKIN publish prepared %zu patches\n",count);
 solidSkinStage={};
}
#ifdef DOOM_TEST_DRIVER
static void testSolidSkinStage(){
 static bool done=false;if(done||!M_CheckParm((char*)"-teststagedskins"))return;done=true;
 lab::MapRegion room;room.sector=0;room.floor=0;room.ceiling=128;
 lab::Vec corners[]={{-128,-128,0},{128,-128,0},{128,128,0},{-128,128,0}};
 for(int i=0;i<4;++i)room.edges.push_back({corners[i],corners[(i+1)%4],i});
 lab::MapSource source;source.reset({room});lab::MapWorld live;live.reset(std::move(source));
 auto before=live.rewindState();auto version=live.editVersion();
 std::vector<lab::MapCut> cuts{{{64,0,0},18},{{128,0,64},18}};
 auto preview=live.blastSnapshot(cuts);for(const auto& c:cuts)preview.blast(c.center,c.radius);
 auto saved=std::move(solidSkinStage);solidSkinStage={};solidSkinStage.ticket=123;
 for(const auto& entry:preview.tiles())if(entry.second.edited)
  solidSkinStage.boxes.push_back({entry.second.volume.origin,entry.second.volume.point(16,16,16)});
 auto vertex=[](float x,float y,float z){Vertex v{};v.x=x;v.y=y;v.z=z;v.u=x+y;v.v=z-y;v.light=.7f;return v;};
 Vertex floor[]={vertex(48,-16,0),vertex(80,-16,0),vertex(80,16,0),vertex(48,16,0)};
 Vertex wall[]={vertex(128,-16,48),vertex(128,16,48),vertex(128,16,80),vertex(128,-16,80)};
 for(auto quad:{floor,wall}){solidSkinStage.stack.push_back({1,0,quad[0],quad[1],quad[2]});solidSkinStage.stack.push_back({1,0,quad[0],quad[2],quad[3]});}
 int slices=0;while(!solidSkinStage.stack.empty()&&slices++<5000)advanceSolidSkinStage(&preview,123,SDL_GetTicksNS()+100000ULL);
 if(!solidSkinStage.stack.empty()||slices<2)I_Error("Clipping fixture did not resume across slices");
 auto prepared=std::move(solidSkinStage.patches);solidSkinStage=std::move(saved);
 if(!live.commitBlasts(std::move(preview),version))I_Error("Clipping fixture failed publication");
 size_t floors=0,walls=0,removed=0;
 auto equal=[](const SolidSkinCache& a,const SolidSkinCache& b){return a.output.size()==b.output.size()&&(a.output.empty()||!memcmp(a.output.data(),b.output.data(),a.output.size()*sizeof(Vertex)));};
 for(auto& material:prepared)for(auto& entry:material.second){
  auto& patch=entry.second;const auto vertices=patch.source;
  auto a=vertices[0],b=vertices[1],c=vertices[2];SolidSkinCache reference;
  prepareSolidSkinPatch(&live,a,b,c,reference);
  if(patch.revision!=reference.revision||!equal(patch,reference))I_Error("Clipping fixture differs after publication");
  if(a.z==0&&b.z==0&&c.z==0)++floors;else ++walls;
  removed+=patch.output.size()!=3||(!patch.output.empty()&&memcmp(patch.output.data(),vertices.data(),3*sizeof(Vertex)));
  a.light+=.1f;SolidSkinCache relit;prepareSolidSkinPatch(&live,a,b,c,relit);
  prepareSolidSkinPatch(&live,a,b,c,patch);
  if(!equal(patch,relit))I_Error("Staged clipping retained stale lighting");
 }
 if(!floors||!walls||!removed)I_Error("Clipping fixture did not excavate both surface orientations");
 live.blast({64,4,0},24);live.rewindRestore(before);
 for(auto& material:prepared)for(auto& entry:material.second){
  auto& patch=entry.second;auto a=patch.source[0],b=patch.source[1],c=patch.source[2];SolidSkinCache reference;
  prepareSolidSkinPatch(&live,a,b,c,reference);prepareSolidSkinPatch(&live,a,b,c,patch);
  if(!equal(patch,reference))I_Error("Staged clipping survived stale field/rewind");
 }
 printf("PASS staged wall/floor clipping: %zu floor and %zu wall patches across tile seams; resumed slices, publication, lighting, stale field and rewind\n",floors,walls);
}
#endif
