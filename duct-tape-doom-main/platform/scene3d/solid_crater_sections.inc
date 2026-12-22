// Cache small contiguous runs of crater triangles. Keeping the original run
// order also preserves material-batch vertex order across reused sections.
using SolidInteriorVertices=std::map<int,std::vector<Vertex>>;
struct SolidCraterSection {
 std::vector<unsigned char> inputs;SolidInteriorVertices vertices;
};
static std::map<uint64_t,SolidCraterSection> solidCraterSections;
static size_t solidCraterSectionBytes=0;
static bool solidCraterSectionsEnabled(){return p_destruction2&&!M_CheckParm((char*)"-nocratersections");}
static void resetSolidCraterSections(){
 static unsigned level=~0u,epoch=~0u;static int mode=-1;
 int current=settings.materialRubble;
 if(level!=r_levelserial||epoch!=movingDoorEpoch||mode!=current){
  solidCraterSections.clear();solidCraterSectionBytes=0;level=r_levelserial;epoch=movingDoorEpoch;mode=current;
 }
}
static size_t solidCraterSectionEnd(const std::vector<lab::Triangle>& triangles,size_t first){
 auto group=[](const lab::Triangle& t){auto p=(t.a+t.b+t.c)*(1.f/3);return std::array<int,3>{int(std::floor(p.x/16)),int(std::floor(p.y/4)),int(std::floor(p.z/4))};};
 const auto key=group(triangles[first]);size_t end=first+1;
 while(end<triangles.size()&&end-first<48&&group(triangles[end])==key)++end;
 return end;
}
static void appendSolidSectionVertices(SolidInteriorVertices& output,const SolidInteriorVertices& section){
 for(const auto& part:section){auto& out=output[part.first];out.insert(out.end(),part.second.begin(),part.second.end());}
}
static bool sameSolidSectionVertices(const SolidInteriorVertices& a,const SolidInteriorVertices& b){
 if(a.size()!=b.size())return false;
 for(const auto& part:a){auto found=b.find(part.first);
  if(found==b.end()||part.second.size()!=found->second.size()||(!part.second.empty()&&memcmp(part.second.data(),found->second.data(),part.second.size()*sizeof(Vertex))))return false;
 }
 return true;
}
static bool appendSolidCraterSection(const lab::MapWorld *world,const lab::WorldTile& tile,
                                    const std::vector<lab::Triangle>& triangles,size_t first,size_t end,
                                    int concrete,SolidInteriorVertices& output,std::vector<unsigned char> inputs,const SolidInteriorProbes* probes){
 resetSolidCraterSections();
 std::array<bool,48> hiddenTriangles{};
 auto add=[&](const auto& value){const auto* bytes=(const unsigned char*)&value;inputs.insert(inputs.end(),bytes,bytes+sizeof(value));};
 const auto& volume=tile.volume;add(volume.origin);add(volume.spacing);add(volume.nx);add(volume.ny);add(volume.nz);add(concrete);
 for(size_t n=first;n<end;++n){const auto& t=triangles[n];
  if(!t.damaged)continue;
  float exposed=std::max({volume.field(t.a,true),volume.field(t.b,true),volume.field(t.c,true)});
  if(exposed<=lab::excavationEpsilon)continue;
  auto midpoint=(t.a+t.b+t.c)*(1.f/3);int owner,plane;float anchor;
  bool hidden=!movingDoorSectors.empty()&&world->solidOwner(midpoint,owner,plane,anchor)&&plane==1&&movingDoorDamage(owner);add(hidden);hiddenTriangles[n-first]=hidden;if(hidden)continue;
  const auto* sector=R_PointInSubsector((fixed_t)(midpoint.x*FRACUNIT),(fixed_t)(midpoint.y*FRACUNIT))->sector;add(sectorMode(sector));
  int texture=-1,material=d2SurfaceMaterial(midpoint,lab::normalized(t.normal),&texture);add(material);add(texture);
  for(auto p:{t.a,t.b,t.c})add(rubbleSurfaceColor(p.x,p.y,p.z));
 }
 // The caller records the exact depth/normal probes while computing the
 // existing tile fingerprint. No second field-sampling pass is needed.
 uint64_t hash=1469598103934665603ULL;solidHashBytes(hash,inputs.data(),inputs.size());
 auto found=solidCraterSections.find(hash);
 if(found!=solidCraterSections.end()&&found->second.inputs==inputs){
  if(M_CheckParm((char*)"-verifycratersections")){
   SolidInteriorVertices reference;for(size_t n=first;n<end;++n)appendSolidInterior(world,tile,triangles[n],concrete,reference);
   if(!sameSolidSectionVertices(reference,found->second.vertices))I_Error("Reused crater section differs from full rebuild");
  }
  appendSolidSectionVertices(output,found->second.vertices);return true;
 }
 SolidCraterSection section;section.inputs=std::move(inputs);
 for(size_t n=first;n<end;++n)if(!hiddenTriangles[n-first])appendSolidInterior(world,tile,triangles[n],concrete,section.vertices,&probes[n-first],true);
 appendSolidSectionVertices(output,section.vertices);
 size_t bytes=section.inputs.size();for(const auto& part:section.vertices)bytes+=part.second.size()*sizeof(Vertex);
 // A renderer-only bounded cache: eviction never changes gameplay or geometry.
 if(solidCraterSectionBytes+bytes>32*1024*1024||solidCraterSections.size()>=8192){solidCraterSections.clear();solidCraterSectionBytes=0;}
 solidCraterSections[hash]=std::move(section);solidCraterSectionBytes+=bytes;return false;
}
