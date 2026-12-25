// Preserve the previous concrete assembly while ordinary map batches rebuild.
struct SolidAssembly {
 struct Range {size_t first,count;unsigned revision;};
 std::vector<Vertex> vertices;
 std::map<uint64_t,Range> ranges;
 int material=0;bool active=false;
};
static SolidAssembly solidAssembly;
#ifdef DOOM_TEST_DRIVER
static unsigned scrollingSkinReuse;
#endif
static void retainSolidAssembly(){
 if(!solidAssembly.active)return;
 auto it=batches.find(solidAssembly.material);
 if(it!=batches.end())it->second.swap(solidAssembly.vertices);
 solidAssembly.active=false;
}
using SolidInteriorProbes=std::array<std::array<float,4>,3>;
// Surface preparation is shared by the immediate and staged paths, preserving
// vertex order, source texture colours and all field/normal sampling exactly.
static void appendSolidInterior(const lab::MapWorld *world,const lab::WorldTile& tile,
                                const lab::Triangle& triangle,int concrete,std::map<int,std::vector<Vertex>>& vertices,const SolidInteriorProbes* probes=nullptr,bool ownershipChecked=false){
    if(!triangle.damaged)return;
    // The mesh is the zero set of the excavated field, whose samples never
    // exceed the original field. Its triangles therefore already lie inside
    // the original solid. Re-clipping near-zero rim vertices at large map
    // coordinates amplified float error into holes on shallow, slanted cuts.
    // Drop wholly unchanged faces; retain complete triangles at crater rims.
    float exposed=probes?std::max({(*probes)[0][0],(*probes)[1][0],(*probes)[2][0]}):std::max({tile.volume.field(triangle.a,true),
                           tile.volume.field(triangle.b,true),tile.volume.field(triangle.c,true)});
    if(exposed<=lab::excavationEpsilon)return;
    std::vector<lab::Vec> polygon{triangle.a,triangle.b,triangle.c};
    auto midpoint=(triangle.a+triangle.b+triangle.c)*(1.f/3);
    int owner,plane;float anchor;
    if(!ownershipChecked&&(!p_destruction2||!movingDoorSectors.empty())&&world->solidOwner(midpoint,owner,plane,anchor)&&plane==1&&movingDoorDamage(owner))return;
    const sector_t* owning=R_PointInSubsector((fixed_t)(midpoint.x*FRACUNIT),(fixed_t)(midpoint.y*FRACUNIT))->sector;
    // Orthonormal face coordinates preserve texel size even on steep cuts.
    // Dominant-axis projection compressed the texture into bands there.
    auto normal=lab::normalized(triangle.normal);
    int sourceTexture=-1;
    int interiorMaterial=p_destruction2?d2SurfaceMaterial(midpoint,normal,&sourceTexture):D2_CONCRETE;
    int inside=d2Interior(interiorMaterial,concrete,sourceTexture);
    lab::Vec reference=std::abs(normal.z)>.75f?lab::Vec{1,0,0}:lab::Vec{0,0,1};
    auto texU=lab::normalized(lab::cross(reference,normal));
    auto texV=lab::cross(normal,texU);
    auto vertex=[&](lab::Vec p,int index){
     Vertex v{};v.x=p.x;v.y=p.y;v.z=p.z;v.mode=sectorMode(owning)|MODE_ROCK;
     auto field=[&](lab::Vec q){return tile.volume.field(q,false);};
     lab::Vec gradient=probes?lab::Vec{(*probes)[index][1],(*probes)[index][2],(*probes)[index][3]}:lab::Vec{field(p+lab::Vec{1,0,0})-field(p-lab::Vec{1,0,0}),
         field(p+lab::Vec{0,1,0})-field(p-lab::Vec{0,1,0}),
         field(p+lab::Vec{0,0,1})-field(p-lab::Vec{0,0,1})};
     auto smooth=lab::length(gradient)>.001f?lab::normalized(gradient):normal;
     v.red=std::abs(smooth.x);v.green=std::abs(smooth.y);v.blue=std::abs(smooth.z);
     auto tint=rubbleSurfaceColor(p.x,p.y,p.z);
     v.lampTint=0xff000000u|unsigned(tint[0]*255)|(unsigned(tint[1]*255)<<8)|(unsigned(tint[2]*255)<<16);
     v.u=lab::dot(p,texU);v.v=lab::dot(p,texV);
     d2MaterialVertex(v,p,normal,interiorMaterial);
     float facet=.82f+.10f*std::abs(smooth.z);
     v.light=facet*(.58f+.42f*std::min(1.f,std::max(0.f,probes?(*probes)[index][0]:tile.volume.field(p,true))/1.5f));
     return v;
    };
    auto& out=vertices[inside];
    for(size_t n=1;n+1<polygon.size();++n){
     Vertex a=vertex(polygon[0],0),b=vertex(polygon[n],int(n)),c=vertex(polygon[n+1],int(n+1));
     excavationNormal(a,b,c);out.insert(out.end(),{a,b,c});
    }
}
static void solidHashBytes(uint64_t& hash,const void* data,size_t size){
 const auto* bytes=(const unsigned char*)data;for(size_t n=0;n<size;++n)hash=(hash^bytes[n])*1099511628211ULL;
}
static uint64_t solidJournalStamp(const lab::MapWorld *world){
 uint64_t stamp=1469598103934665603ULL;const auto& cuts=world->damageCuts();
 solidHashBytes(stamp,cuts.data(),cuts.size()*sizeof(lab::MapCut));
 for(const auto& cut:cuts)if(cut.sector>=0&&cut.sector<numsectors){float height=units(cut.plane?sectors[cut.sector].ceilingheight:sectors[cut.sector].floorheight);solidHashBytes(stamp,&height,sizeof(height));}
 return stamp;
}
static void solidTriangleStamp(uint64_t& stamp,const lab::WorldTile& tile,const lab::Triangle& t,std::vector<unsigned char>* inputs=nullptr,SolidInteriorProbes* samples=nullptr){
 auto hash=[&](const void* data,size_t size){solidHashBytes(stamp,data,size);if(inputs){const auto* bytes=(const unsigned char*)data;inputs->insert(inputs->end(),bytes,bytes+size);}};
 const auto& volume=tile.volume;if(!t.damaged)return;
 float exposed=std::max({volume.field(t.a,true),volume.field(t.b,true),volume.field(t.c,true)});
 if(exposed<=lab::excavationEpsilon)return;
 hash(&t.a,sizeof(lab::Vec));hash(&t.b,sizeof(lab::Vec));hash(&t.c,sizeof(lab::Vec));hash(&t.normal,sizeof(lab::Vec));
 int index=0;
 for(auto p:{t.a,t.b,t.c}){
  float probes[]={volume.field(p,true),
   volume.field(p+lab::Vec{1,0,0})-volume.field(p-lab::Vec{1,0,0}),
   volume.field(p+lab::Vec{0,1,0})-volume.field(p-lab::Vec{0,1,0}),
   volume.field(p+lab::Vec{0,0,1})-volume.field(p-lab::Vec{0,0,1})};
  if(samples)std::copy(probes,probes+4,(*samples)[index++].begin());
  hash(probes,sizeof(probes));
 }
}
#include "solid_skin_stage.inc"
#include "solid_crater_sections.inc"
struct SolidInteriorWork {
 const void *density=nullptr,*chunks=nullptr;uint64_t meshStamp=0;
 size_t chunk=0,triangle=0;bool complete=false,reuseSections=true;uint64_t interiorStamp=0;
 size_t reusedSections=0,builtSections=0;
 std::map<int,std::vector<Vertex>> vertices;
};
static uint64_t solidMeshStamp(const lab::WorldTile& tile){
 uint64_t hash=1469598103934665603ULL;
 for(const auto& c:tile.volume.chunks){hash=(hash^c.revision)*1099511628211ULL;hash=(hash^c.triangles.size())*1099511628211ULL;}
 return hash;
}
static bool advanceSolidInterior(SolidInteriorWork& work,const lab::WorldTile& tile,const lab::MapWorld *world,int concrete,uint64_t until){
 while(work.chunk<tile.volume.chunks.size()){
  const auto& triangles=tile.volume.chunks[work.chunk].triangles;
  while(work.triangle<triangles.size()){
   if(!triangles[work.triangle].damaged){++work.triangle;if(until&&SDL_GetTicksNS()>=until)return false;continue;}
   if(work.reuseSections&&solidCraterSectionsEnabled()){
    size_t end=solidCraterSectionEnd(triangles,work.triangle);
    std::array<SolidInteriorProbes,48> probes{};
    std::vector<unsigned char> inputs;inputs.reserve((end-work.triangle)*100);uint64_t unused=1469598103934665603ULL;
    for(size_t n=work.triangle;n<end;++n)solidTriangleStamp(work.interiorStamp?work.interiorStamp:unused,tile,triangles[n],&inputs,&probes[n-work.triangle]);
    if(appendSolidCraterSection(world,tile,triangles,work.triangle,end,concrete,work.vertices,std::move(inputs),probes.data()))++work.reusedSections;else ++work.builtSections;
    work.triangle=end;
   }else{
    const auto& triangle=triangles[work.triangle++];
    if(work.interiorStamp)solidTriangleStamp(work.interiorStamp,tile,triangle);
    appendSolidInterior(world,tile,triangle,concrete,work.vertices);
   }
   // A small section (or one immediate triangle) is indivisible.
   if(until&&SDL_GetTicksNS()>=until)return false;
  }
  ++work.chunk;work.triangle=0;
 }
 work.complete=true;return true;
}
struct SolidCraterStage {
 uint64_t ticket=0;unsigned level=~0u,epoch=~0u;int mode=-1;size_t next=0;
 std::map<lab::TileKey,SolidInteriorWork> tiles;std::vector<lab::TileKey> order;
} solidCraterStage;
static void prepareSolidCraterTiles(){
 if(!p_destruction2||!p_breakablewalls||paused||P_RewindActive()||M_CheckParm((char*)"-nostagedcraters")){solidCraterStage={};return;}
 uint64_t ticket=0;const auto* preview=SV_PreviewDestruction(&ticket);
 if(!preview){solidCraterStage={};return;}
 int mode=settings.materialRubble+2;
 if(solidCraterStage.ticket!=ticket||solidCraterStage.level!=r_levelserial||solidCraterStage.epoch!=movingDoorEpoch||solidCraterStage.mode!=mode){
  solidCraterStage={};solidCraterStage.ticket=ticket;solidCraterStage.level=r_levelserial;solidCraterStage.epoch=movingDoorEpoch;solidCraterStage.mode=mode;
  const auto* live=SV_MapWorld();auto journal=solidJournalStamp(preview);
  for(const auto& entry:preview->tiles())if(entry.second.edited){
   auto old=live->tiles().find(entry.first);
   if(old!=live->tiles().end()&&old->second.volume.density==entry.second.volume.density&&old->second.volume.base==entry.second.volume.base)continue;
   auto &work=solidCraterStage.tiles[entry.first];const auto& volume=entry.second.volume;
   work.interiorStamp=journal;work.density=volume.density.data();work.chunks=volume.chunks.data();work.meshStamp=solidMeshStamp(entry.second);
   solidCraterStage.order.push_back(entry.first);
  }
 }
 if(solidCraterStage.next>=solidCraterStage.order.size()){advanceSolidSkinStage(preview,ticket,SDL_GetTicksNS()+2000000ULL);return;}
 int rock=W_CheckNumForName((char*)"DIGROCK"),concrete=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
 if(rock>=0)lumpImage(rock,true);else wallImage(concrete);
 uint64_t begin=SDL_GetTicksNS(),until=begin+2000000ULL;size_t before=solidCraterStage.next;
 d2MaterialWorldOverride=preview;
 while(solidCraterStage.next<solidCraterStage.order.size()){
  auto key=solidCraterStage.order[solidCraterStage.next];auto &work=solidCraterStage.tiles.at(key);
  if(!advanceSolidInterior(work,preview->tiles().at(key),preview,concrete,until))break;
  ++solidCraterStage.next;if(SDL_GetTicksNS()>=until)break;
 }
 d2MaterialWorldOverride=nullptr;
 // Keep the larger interior preparation ahead of the cheaper clipping.
 // Spend only spare budget on skin patches, preserving the previous win.
 if(solidCraterStage.next>=solidCraterStage.order.size())advanceSolidSkinStage(preview,ticket,until);
 if(M_CheckParm((char*)"-profileskins"))printf("CRATER stage ticket %llu %.3f ms tiles %zu/%zu (+%zu)\n",(unsigned long long)ticket,(SDL_GetTicksNS()-begin)/1e6,solidCraterStage.next,solidCraterStage.order.size(),solidCraterStage.next-before);
}
// Replace only edited world tiles. Original map faces outside these boxes
// retain their texture coordinates, lighting and material.
static void buildSolidMapMesh(const GeometryView &view){
 const auto* world=SV_MapWorld();if(!world)return;
 if(!world->cutCount()){captureSolidSkinStage();return;}
 const bool profileMesh=M_CheckParm((char*)"-profileskins")!=0;
 auto meshStart=SDL_GetPerformanceCounter();
 struct Face {int material;Vertex a,b,c;lab::Vec normal;};
 struct Cached {uint64_t id=0,interiorStamp=0;unsigned revision=~0u,checkedRevision=~0u,movingEpoch=~0u;std::map<int,std::vector<Vertex>> vertices;std::map<int,uint64_t> materialIds;};
 using SkinCache=SolidSkinCache;
 static uint64_t nextSection=0;
 static int colorMode=-1;
 static unsigned level=~0u;static std::map<lab::TileKey,Cached> cached;
 struct BatchCache {SkinCache whole;std::vector<Vertex> work;std::map<uint64_t,SkinCache> skins,patches;};
 static std::map<int,BatchCache> batchCaches;
 struct DamageBounds {unsigned revision=~0u;lab::Vec lo,hi;};
 static std::map<lab::TileKey,DamageBounds> damageBounds;
 int materialMode=settings.materialRubble+(p_destruction2?2:0);
 if(level!=r_levelserial||colorMode!=materialMode){colorMode=materialMode;level=r_levelserial;cached.clear();batchCaches.clear();damageBounds.clear();solidAssembly.vertices.clear();solidAssembly.ranges.clear();}
 auto pos=[](const Vertex& v){return lab::Vec{v.x,v.y,v.z};};
 auto interpolate=[](Vertex a,const Vertex& b,float t){
  auto lerp=[&](float x,float y){return x+(y-x)*t;};
  a.x=lerp(a.x,b.x);a.y=lerp(a.y,b.y);a.z=lerp(a.z,b.z);
  a.u=lerp(a.u,b.u);a.v=lerp(a.v,b.v);a.light=lerp(a.light,b.light);
  a.red=lerp(a.red,b.red);a.green=lerp(a.green,b.green);a.blue=lerp(a.blue,b.blue);
  a.sunU=lerp(a.sunU,b.sunU);a.sunV=lerp(a.sunV,b.sunV);return a;
 };
 auto overlap=[](const Face& f,lab::Vec lo,lab::Vec hi){
  return std::max({f.a.x,f.b.x,f.c.x})>=lo.x&&std::min({f.a.x,f.b.x,f.c.x})<=hi.x&&
   std::max({f.a.y,f.b.y,f.c.y})>=lo.y&&std::min({f.a.y,f.b.y,f.c.y})<=hi.y&&
   std::max({f.a.z,f.b.z,f.c.z})>=lo.z&&std::min({f.a.z,f.b.z,f.c.z})<=hi.z;
 };
 int rock=W_CheckNumForName((char*)"DIGROCK");
 int concrete=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
 if(rock>=0)lumpImage(rock,true);else wallImage(concrete);
 // Keep the original faces and cut only the opening, rather than replacing
 // an entire tile with an approximation of its textures and light bakes.
 std::vector<std::pair<lab::Vec,lab::Vec>> boxes;
 std::vector<unsigned> boxRevisions;
 uint64_t revision=1469598103934665603ULL;
 for(const auto& entry:world->tiles())if(entry.second.edited){
  auto& bounds=damageBounds[entry.first];const auto& volume=entry.second.volume;
  if(bounds.revision!=entry.second.revision){
   bounds.revision=entry.second.revision;
   bounds.lo=volume.point(16,16,16);bounds.hi=volume.origin;
   for(int z=0;z<volume.nz;++z)for(int y=0;y<volume.ny;++y)for(int x=0;x<volume.nx;++x){
    auto i=volume.index(x,y,z);if(volume.density[i]>=volume.base[i]-.01f)continue;
    auto p=volume.point(x,y,z);
    bounds.lo={std::min(bounds.lo.x,p.x-4),std::min(bounds.lo.y,p.y-4),std::min(bounds.lo.z,p.z-4)};
    bounds.hi={std::max(bounds.hi.x,p.x+4),std::max(bounds.hi.y,p.y+4),std::max(bounds.hi.z,p.z+4)};
   }
  }
  boxes.push_back({bounds.lo,bounds.hi});
  boxRevisions.push_back(entry.second.revision);
  revision=(revision^entry.second.revision)*1099511628211ULL;
 }
 auto boxesEnd=SDL_GetPerformanceCounter();
 solidSkinStageHits=0;solidSkinStageChecks=0;
 adoptSolidSkinStage(batchCaches);
 captureSolidSkinStage();
 // Give each material exclusive cache ownership before dispatch. Geometry and
 // sampled world fields are read-only until all workers have joined.
 struct SkinJob {std::pair<const int,std::vector<Vertex>>* batch;BatchCache* cache;};
 std::vector<SkinJob> jobs;
 for(auto& batch:batches)jobs.push_back({&batch,&batchCaches[batch.first]});
 auto clipBatch=[&](int index){
  auto& batch=*jobs[index].batch;auto& cache=*jobs[index].cache;
  auto& skins=cache.skins;auto& patches=cache.patches;
  if(skins.size()>30000)skins.clear();
  if(patches.size()>100000)patches.clear();
  auto& whole=cache.whole;
  if(whole.revision==revision&&whole.source.size()==batch.second.size()&&
     (batch.second.empty()||!memcmp(whole.source.data(),batch.second.data(),batch.second.size()*sizeof(Vertex)))){
   batch.second=whole.output;return;
  }
  whole.source=batch.second;whole.revision=revision;
  auto& output=cache.work;output.clear();output.reserve(batch.second.size());
  auto carve=[&](auto&& self,Vertex a,Vertex b,Vertex c,int depth,const std::vector<size_t>& candidates)->void{
   Face face{batch.first,a,b,c,{}};std::vector<size_t> nearby;
   for(size_t i:candidates)if(overlap(face,boxes[i].first,boxes[i].second))nearby.push_back(i);
   if(nearby.empty()){output.insert(output.end(),{a,b,c});return;}
   float ab=lab::length(pos(a)-pos(b)),bc=lab::length(pos(b)-pos(c)),ca=lab::length(pos(c)-pos(a));
   float edge=std::max({ab,bc,ca});
   if(edge>16&&depth<32){
    // Long, thin door strips must not subdivide in both directions until
    // their short edge is thousands of times smaller than a field cell.
    if(ab>=bc&&ab>=ca){Vertex middle=interpolate(a,b,.5f);self(self,a,middle,c,depth+1,nearby);self(self,middle,b,c,depth+1,nearby);}
    else if(bc>=ca){Vertex middle=interpolate(b,c,.5f);self(self,a,b,middle,depth+1,nearby);self(self,a,middle,c,depth+1,nearby);}
    else {Vertex middle=interpolate(c,a,.5f);self(self,a,b,middle,depth+1,nearby);self(self,middle,b,c,depth+1,nearby);}
    return;
   }
   auto& patch=patches[solidSkinKey(batch.first,a,b,c)];
   prepareSolidSkinPatch(world,a,b,c,patch);
   output.insert(output.end(),patch.output.begin(),patch.output.end());
  };
  for(size_t i=0;i+2<batch.second.size();i+=3){
   const Vertex* vertices=batch.second.data()+i;
   Face face{batch.first,vertices[0],vertices[1],vertices[2],{}};
   std::vector<size_t> candidates;uint64_t localRevision=1469598103934665603ULL;
   for(size_t j=0;j<boxes.size();++j)if(overlap(face,boxes[j].first,boxes[j].second)){
    candidates.push_back(j);localRevision=(localRevision^boxRevisions[j])*1099511628211ULL;
   }
   if(candidates.empty()){output.insert(output.end(),vertices,vertices+3);continue;}
   uint64_t hash=uint64_t(batch.first);
   // A scrolling skin changes UV origin, not its cutout. Cache the clipping
   // by geometry and relative UVs, then translate the retained skin's UVs.
   Vertex key[3]={vertices[0],vertices[1],vertices[2]};
   for(auto &v:key){v.u-=vertices[0].u;v.v-=vertices[0].v;}
   const auto* bytes=reinterpret_cast<const unsigned char*>(key);
   for(size_t j=0;j<3*sizeof(Vertex);++j)hash=(hash^bytes[j])*1099511628211ULL;
   auto& skin=skins[hash];
   bool same=skin.revision==localRevision&&skin.source.size()==3;float du=0,dv=0;
   if(same){du=vertices[0].u-skin.source[0].u;dv=vertices[0].v-skin.source[0].v;
    for(int j=0;j<3&&same;++j){auto a=skin.source[j],b=vertices[j];
     if(std::abs(b.u-a.u-du)>.001f||std::abs(b.v-a.v-dv)>.001f)same=false;
     a.u=b.u;a.v=b.v;if(memcmp(&a,&b,sizeof(Vertex)))same=false;}}
   if(same){
    if(du==0&&dv==0)output.insert(output.end(),skin.output.begin(),skin.output.end());
    else {
#ifdef DOOM_TEST_DRIVER
     ++scrollingSkinReuse;
#endif
     for(auto v:skin.output){v.u+=du;v.v+=dv;output.push_back(v);}
    }
    continue;
   }
   size_t start=output.size();
   carve(carve,vertices[0],vertices[1],vertices[2],0,candidates);
   skin.revision=localRevision;skin.source.assign(vertices,vertices+3);
   skin.output.assign(output.begin()+start,output.end());
  }
  whole.output=output;batch.second.swap(output);
 };
 const bool verifySkins=M_CheckParm((char*)"-verifyskinthreads")!=0;
 decltype(batches) originalBatches;
 decltype(batchCaches) originalCaches;
 if(verifySkins){originalBatches=batches;originalCaches=batchCaches;}
 if(M_CheckParm((char*)"-singlethreadskins"))for(int i=0;i<(int)jobs.size();++i)clipBatch(i);
 else if(M_CheckParm((char*)"-profileskins")){
  std::vector<double> costs(jobs.size());
  frameParallelFor((int)jobs.size(),[&](int i){auto start=SDL_GetPerformanceCounter();clipBatch(i);costs[i]=1000.0*(SDL_GetPerformanceCounter()-start)/SDL_GetPerformanceFrequency();});
  if(gametic%5==0)for(size_t i=0;i<jobs.size();++i)if(costs[i]>1)printf("SKIN material %d source %zu output %zu %.3f ms\n",jobs[i].batch->first,jobs[i].cache->whole.source.size(),jobs[i].batch->second.size(),costs[i]);
 }else frameParallelFor((int)jobs.size(),clipBatch);
 if(verifySkins){
  auto threaded=batches;
  // Assign values rather than map containers: jobs retain pointers to nodes.
  for(auto& batch:batches)batch.second=originalBatches.at(batch.first);
  for(auto& cache:batchCaches)cache.second=std::move(originalCaches.at(cache.first));
  for(int i=0;i<(int)jobs.size();++i)clipBatch(i);
  for(const auto& batch:batches){const auto& expected=threaded.at(batch.first);
   if(expected.size()!=batch.second.size()||(!expected.empty()&&memcmp(expected.data(),batch.second.data(),expected.size()*sizeof(Vertex))))
    I_Error("Parallel skin clipping differs from serial geometry");
  }
 }
 auto skinsEnd=SDL_GetPerformanceCounter();
 if(solidSkinStageHits&&(profileMesh||M_CheckParm((char*)"-verifystagedskins")))printf("SKIN reused %u prepared patches verified %u\n",solidSkinStageHits.load(),solidSkinStageChecks.load());
 int retainedInteriors=0,rebuiltInteriors=0,verifiedInteriors=0,stagedInteriors=0;
 std::vector<Cached*> visibleTiles;visibleTiles.reserve(boxes.size());
 uint64_t journalStamp=0;
 for(const auto& entry:world->tiles()){
  const auto& tile=entry.second;if(!tile.edited)continue;
  lab::Vec lo=tile.volume.origin,hi=tile.volume.point(16,16,16);
  auto& cache=cached[entry.first];if(!cache.id)cache.id=++nextSection;
  // Keep the full skin cuts and revision cache even for hidden tiles.
  // Only the visible list is assembled, light-masked and sent to the GPU.
  if(view.visible(lo,hi))visibleTiles.push_back(&cache);
  if(cache.checkedRevision!=tile.revision||cache.movingEpoch!=movingDoorEpoch){
   auto staged=solidCraterStage.tiles.find(entry.first);
   if(solidCraterStage.ticket&&solidCraterStage.ticket==SV_PublishedDestruction()&&solidCraterStage.level==r_levelserial&&solidCraterStage.epoch==movingDoorEpoch&&solidCraterStage.mode==materialMode&&staged!=solidCraterStage.tiles.end()){
    auto& work=staged->second;
    if(work.density==tile.volume.density.data()&&work.chunks==tile.volume.chunks.data()&&work.meshStamp==solidMeshStamp(tile)){
     // At the normal simulation deadline, finish only any remainder. The
     // complete picture and collision still first appear on the same frame.
     if(!work.complete)advanceSolidInterior(work,tile,world,concrete,0);
     if(M_CheckParm((char*)"-verifystagedcraters")){
      SolidInteriorWork reference;reference.reuseSections=false;reference.interiorStamp=solidJournalStamp(world);advanceSolidInterior(reference,tile,world,concrete,0);
      if(reference.interiorStamp!=work.interiorStamp)I_Error("Staged crater cache stamp differs");
      if(reference.vertices.size()!=work.vertices.size())I_Error("Staged crater material batches differ");
      for(const auto& part:reference.vertices){auto found=work.vertices.find(part.first);
       if(found==work.vertices.end()||found->second.size()!=part.second.size()||(!part.second.empty()&&memcmp(part.second.data(),found->second.data(),part.second.size()*sizeof(Vertex))))I_Error("Staged crater vertices differ from immediate preparation");}
     }
     if(profileMesh)printf("CRATER sections reused %zu built %zu\n",work.reusedSections,work.builtSections);
     cache.vertices=std::move(work.vertices);cache.interiorStamp=work.interiorStamp;cache.revision=cache.checkedRevision=tile.revision;cache.movingEpoch=movingDoorEpoch;
     solidCraterStage.tiles.erase(staged);++rebuiltInteriors;++stagedInteriors;continue;
    }
   }

   // A mover changes the tile's ordinary solid boundary too. Reuse crater
   // vertices when only that undamaged part changed. Hash exactly the field
   // probes used below for the interior geometry, normals and depth shading.
   if(!journalStamp)journalStamp=solidJournalStamp(world);
   uint64_t stamp=journalStamp;
   for(const auto& chunk:tile.volume.chunks)for(const auto& t:chunk.triangles)solidTriangleStamp(stamp,tile,t);
   bool same=cache.checkedRevision!=~0u&&cache.interiorStamp==stamp&&cache.movingEpoch==movingDoorEpoch;
   cache.checkedRevision=tile.revision;
   bool verify=same&&M_CheckParm((char*)"-verifycratercache");
   if(same&&!verify){++retainedInteriors;continue;}
   ++rebuiltInteriors;
   decltype(cache.vertices) reference;
   if(verify)reference=cache.vertices;
   cache.interiorStamp=stamp;
   cache.revision=tile.revision;cache.movingEpoch=movingDoorEpoch;cache.vertices.clear();
   SolidInteriorWork immediate;immediate.reuseSections=!verify;
   advanceSolidInterior(immediate,tile,world,concrete,0);
   if(profileMesh)printf("CRATER sections reused %zu built %zu\n",immediate.reusedSections,immediate.builtSections);
   cache.vertices=std::move(immediate.vertices);
   if(verify){
    ++verifiedInteriors;
    if(reference.size()!=cache.vertices.size())I_Error("Retained crater material batches differ from full rebuild");
    for(const auto& batch:reference){auto found=cache.vertices.find(batch.first);
     if(found==cache.vertices.end()||batch.second.size()!=found->second.size()||(!batch.second.empty()&&memcmp(batch.second.data(),found->second.data(),batch.second.size()*sizeof(Vertex))))I_Error("Retained crater vertices differ from full rebuild");
    }
   }
  }
 }
 if(profileMesh&&gametic%35==0)printf("Visible crater tiles %zu/%zu\n",visibleTiles.size(),boxes.size());
 auto tilesEnd=SDL_GetPerformanceCounter();
 if(profileMesh&&stagedInteriors)printf("CRATER publish staged %d tiles %.3f ms\n",stagedInteriors,(tilesEnd-skinsEnd)*1000.0/SDL_GetPerformanceFrequency());
 // Add replacements after clipping ALL tiles; otherwise later boxes would
 // clip the replacement meshes of earlier neighbours.
 std::map<int,size_t> finalSizes;
 for(auto *part:visibleTiles)
  for(const auto& batch:part->vertices)finalSizes[batch.first]+=batch.second.size();
 const bool reuse=visibleTiles.size()==boxes.size()&&finalSizes.size()==1&&finalSizes.begin()->first==concrete&&batches[concrete].empty()&&!M_CheckParm((char*)"-nocachedassembly");
 size_t cursor=0;
 if(reuse){
  auto& out=batches[concrete];out.swap(solidAssembly.vertices);
  out.resize(finalSizes.begin()->second);
  solidAssembly.material=concrete;solidAssembly.active=true;
 }else{
  solidAssembly.vertices.clear();solidAssembly.ranges.clear();
  for(const auto& size:finalSizes){auto& out=batches[size.first];out.reserve(out.size()+size.second);}
 }
 const bool verifyAssembly=M_CheckParm((char*)"-verifyassembly")!=0;
 for(auto *part:visibleTiles)
  for(const auto& batch:part->vertices){
   auto& out=batches[batch.first];auto& tile=*part;
   // Each material owns a different resident buffer. Sharing the tile ID
   // could release a buffer already referenced by another material's draw.
   auto &partId=tile.materialIds[batch.first];if(!partId)partId=++nextSection;
   size_t first=reuse?cursor:out.size(),count=batch.second.size();
   if(count)vertexSections[&out].push_back({partId,first,count,tile.revision});
   if(reuse){
    auto prior=solidAssembly.ranges.find(partId);
    if(prior==solidAssembly.ranges.end()||prior->second.first!=first||prior->second.count!=count||prior->second.revision!=tile.revision)
     std::copy(batch.second.begin(),batch.second.end(),out.begin()+first);
    solidAssembly.ranges[partId]={first,count,tile.revision};cursor+=count;
    if(verifyAssembly)for(size_t i=0;i<count;++i){
     Vertex actual=out[first+i],expected=batch.second[i];
     actual.lightMask[0]=actual.lightMask[1]=expected.lightMask[0]=expected.lightMask[1]=0;
     if(memcmp(&actual,&expected,sizeof(Vertex)))I_Error("Retained concrete differs from rebuilt assembly");
    }
   }else out.insert(out.end(),batch.second.begin(),batch.second.end());
  }
 if(profileMesh&&gametic%5==0){double scale=1000.0/SDL_GetPerformanceFrequency();printf("MESH boxes %.3f skins %.3f tiles %.3f append %.3f ms retained %d rebuilt %d verified %d staged %d\n",(boxesEnd-meshStart)*scale,(skinsEnd-boxesEnd)*scale,(tilesEnd-skinsEnd)*scale,(SDL_GetPerformanceCounter()-tilesEnd)*scale,retainedInteriors,rebuiltInteriors,verifiedInteriors,stagedInteriors);}
 buildMovingDoorSkins();
}

#ifdef DOOM_TEST_DRIVER
static void testSolidCraterSections(){
 static bool done=false;if(done||!M_CheckParm((char*)"-testcratersections"))return;done=true;
 lab::MapRegion room;room.sector=0;room.floor=0;room.ceiling=128;
 lab::Vec corners[]={{-128,-128,0},{128,-128,0},{128,128,0},{-128,128,0}};
 for(int i=0;i<4;++i)room.edges.push_back({corners[i],corners[(i+1)%4],i});
 lab::MapSource source;source.reset({room});lab::MapWorld world;world.reset(std::move(source));
 world.blast({64,0,0},18);world.blast({128,0,64},18);auto initial=world.rewindState();
 int rock=W_CheckNumForName((char*)"DIGROCK"),concrete=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
 auto saved=d2MaterialWorldOverride;d2MaterialWorldOverride=&world;
 solidCraterSections.clear();solidCraterSectionBytes=0;
 auto verify=[&](bool mustReuse){
  size_t reused=0,built=0;SolidInteriorVertices cached,reference;
  for(const auto& entry:world.tiles())if(entry.second.edited){
   SolidInteriorWork work;advanceSolidInterior(work,entry.second,&world,concrete,0);
   SolidInteriorWork full;full.reuseSections=false;advanceSolidInterior(full,entry.second,&world,concrete,0);
   if(!sameSolidSectionVertices(work.vertices,full.vertices))I_Error("Crater section fixture differs from full tile");
   reused+=work.reusedSections;built+=work.builtSections;
   appendSolidSectionVertices(cached,work.vertices);appendSolidSectionVertices(reference,full.vertices);
  }
  if(!sameSolidSectionVertices(cached,reference)||(mustReuse&&(!reused||built)))I_Error("Crater sections failed repeated unchanged reuse");
  return std::pair<size_t,size_t>{reused,built};
 };
 verify(false);auto repeated=verify(true);
 world.blast({76,0,0},12);auto changed=verify(false);
 if(!changed.first||!changed.second)I_Error("Crater fixture did not retain remote sections and rebuild changed sections");
 // Keep triangle positions identical while changing the sampled original
 // boundary. A geometry-only cache would reuse incorrect depth shading.
 bool tested=false;
 for(const auto& entry:world.tiles())if(entry.second.edited){
  auto altered=entry.second;for(auto& value:altered.volume.base)value+=.25f;
  SolidInteriorWork work;advanceSolidInterior(work,altered,&world,concrete,0);
  SolidInteriorWork full;full.reuseSections=false;advanceSolidInterior(full,altered,&world,concrete,0);
  if(!work.builtSections||!sameSolidSectionVertices(work.vertices,full.vertices))I_Error("Crater sections retained stale field/depth probes");
  tested=true;break;
 }
 if(!tested)I_Error("No crater field fixture");
 world.rewindRestore(initial);verify(false);verify(true);
 d2MaterialWorldOverride=saved;solidCraterSections.clear();solidCraterSectionBytes=0;
 printf("PASS crater section reuse: %zu unchanged sections, %zu retained/%zu rebuilt after overlapping hit; field-only changes, seams and rewind match full rebuild\n",repeated.first,changed.first,changed.second);
}
#endif

