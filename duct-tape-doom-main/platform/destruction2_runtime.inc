// Bounded physical fragments and cumulative panel fatigue for Destruction 2.0.
// Independent of Doom's random stream. Native snapshots include every body.
static std::vector<d2_fragment_t> d2Fragments;
static std::vector<float> d2DoorEnergy;
static unsigned d2Level=~0u,d2Seed=1993,d2SupportRevision=~0u;
static int d2LastTick=-1,d2FrameTick=-1;
static float d2Random(){d2Seed=d2Seed*1664525u+1013904223u;return float(d2Seed>>8)/16777216.f;}
static void d2Sync(){
 if(d2Level!=r_levelserial){d2Fragments.clear();d2DoorEnergy.assign(numsectors,0);d2Level=r_levelserial;d2LastTick=d2FrameTick=-1;d2Seed=1993;d2SupportRevision=~0u;}
 if(!p_destruction2||!p_breakablewalls)d2Fragments.clear();
}
static void d2Spawn(lab::Vec p,lab::Vec half,lab::Vec velocity,int material,int texture){
 if(!p_destruction2||!p_breakablewalls)return;d2Sync();
 if(d2Fragments.size()>=64)d2Fragments.erase(d2Fragments.begin());
 d2_fragment_t f{};f.material=material;f.texture=texture;f.born=leveltime;f.spin=(d2Random()-.5f)*8;
 float xyz[3]={p.x,p.y,p.z},h[3]={half.x,half.y,half.z},v[3]={velocity.x,velocity.y,velocity.z};
 for(int n=0;n<3;++n){f.position[n]=f.previous[n]=xyz[n];f.half[n]=h[n];f.velocity[n]=v[n];}
 d2Fragments.push_back(f);
}
static void d2Burst(lab::Vec p,lab::Vec normal,float radius,int material,int texture,float sizeScale){
 int count=std::clamp(int(radius/5),2,8);
 for(int n=0;n<count;++n){float size=(1.5f+d2Random()*2.5f)*sizeScale;
  lab::Vec velocity=normal*(30+d2Random()*70)+lab::Vec{(d2Random()-.5f)*50,(d2Random()-.5f)*50,25+d2Random()*60};
  d2Spawn(p+normal*(size+1),{size,size,size},velocity,material,texture);
 }
}
static void d2Unsupported(const std::vector<lab::Vec> &nodes){
 for(size_t n=0;n<nodes.size();){lab::Vec lo=nodes[n],hi=lo;size_t end=std::min(nodes.size(),n+4);
  for(size_t i=n+1;i<end;++i){auto p=nodes[i];if(lab::length(p-nodes[n])>12){end=i;break;}
   lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
  lab::Vec p=(lo+hi)*.5f,h=(hi-lo)*.5f+lab::Vec{1.8f,1.8f,1.8f};int texture,material=D2_Surface(p.x,p.y,p.z,1,0,0,&texture);
  d2Spawn(p,h,{(d2Random()-.5f)*12,(d2Random()-.5f)*12,-8},material,texture);n=end;
 }
}
extern "C" const d2_fragment_t *SV_D2Fragments(int *count){d2Sync();*count=int(d2Fragments.size());return d2Fragments.data();}
extern "C" int SV_D2DoorDamage(int sector,int texture,float area){
 d2Sync();if(!p_destruction2||sector<0||sector>=numsectors)return 0;
 char name[9];R_TextureName(texture,name);int material=D2_Material(name);
 float target=2.5f*std::clamp(area/(128*128),.65f,2.f)/D2_Strength(material);
 d2DoorEnergy[sector]+=1;return d2DoorEnergy[sector]>=target;
}
extern "C" void SV_D2DoorBroken(int sector){
 if(!p_destruction2)return;const auto *d=SD_Description(sector);if(!d)return;
 int texture=sides[lines[d->face[0]].sidenum[d->side[0]]].toptexture;char name[9];R_TextureName(texture,name);int material=D2_Material(name);
 float bottom=unit(sectors[sector].floorheight),height=d->openHeight-bottom;
 for(int row=0;row<3;++row)for(int col=0;col<4;++col){
  float u=(col+.5f)*d->halfWidth*.5f-d->halfWidth,z=bottom+(row+.5f)*height/3;
  float w=std::min(16.f,d->halfWidth*.22f),h=std::min(20.f,height*.14f),depth=std::min(4.f,d->halfDepth*.6f);
  lab::Vec p{d->x+d->ux*u,d->y+d->uy*u,z},half{std::abs(d->ux)*w+std::abs(d->uy)*depth,std::abs(d->uy)*w+std::abs(d->ux)*depth,h};
  d2Spawn(p,half,{(d2Random()-.5f)*130,(d2Random()-.5f)*130,30+d2Random()*80},material,texture);
 }
}
static void d2Tick(){
 d2Sync();if(!p_destruction2||!p_breakablewalls||d2LastTick==leveltime)return;d2LastTick=leveltime;
 d2Fragments.erase(std::remove_if(d2Fragments.begin(),d2Fragments.end(),[](const auto &f){return leveltime<f.born||leveltime-f.born>12*TICRATE;}),d2Fragments.end());
 for(auto &f:d2Fragments){for(int n=0;n<3;++n)f.previous[n]=f.position[n];f.previousAngle=f.angle;if(f.settled)continue;
  constexpr float dt=1.f/TICRATE;f.velocity[2]-=420*dt;
  lab::Vec p{f.position[0],f.position[1],f.position[2]},delta{f.velocity[0]*dt,f.velocity[1]*dt,f.velocity[2]*dt};
  float reach=lab::length(delta),fraction=1;lab::Hit collision{};bool hit=false;
  if(reach>.001f)for(int n=0;n<7;++n){lab::Vec offset{};if(n){float *axis=n<=2?&offset.x:n<=4?&offset.y:&offset.z;*axis=((n%2)?1.f:-1.f)*f.half[(n-1)/2];}
   lab::Hit current;if(mapWorld.ray(p+offset,delta*(1/reach),reach+.15f,current)&&current.distance/reach<fraction){fraction=std::max(0.f,(current.distance-.15f)/reach);collision=current;hit=true;}}
  p=p+delta*fraction;
  if(hit){p=p+collision.normal*.2f;lab::Vec velocity{f.velocity[0],f.velocity[1],f.velocity[2]};float speed=lab::dot(velocity,collision.normal);
   float restitution=f.material==D2_METAL?.4f:f.material==D2_WOOD?.25f:.12f;
   if(speed<0)velocity=(velocity-collision.normal*((1+restitution)*speed))*.72f;
   f.velocity[0]=velocity.x;f.velocity[1]=velocity.y;f.velocity[2]=velocity.z;f.spin*=.6f;
   if(collision.normal.z>.5f&&lab::length(velocity)<24){f.settled=1;f.velocity[0]=f.velocity[1]=f.velocity[2]=f.spin=0;}
  }
  f.position[0]=p.x;f.position[1]=p.y;f.position[2]=p.z;f.angle+=f.spin*dt;
 }
}
static void d2Frames(){
 if(!p_destruction2||!p_breachdoors||leveltime%8)return;
 if(d2FrameTick==leveltime||d2SupportRevision==mapWorld.revision())return;d2FrameTick=leveltime;d2SupportRevision=mapWorld.revision();
 for(int s=0;s<numsectors;++s){const auto *d=SD_Description(s);if(!d||sectors[s].rocketdoorhits>=3)continue;
  bool near=false;size_t first=mapWorld.cutCount()>16?mapWorld.cutCount()-16:0;
  for(size_t n=first;n<mapWorld.cutCount();++n)if(mapWorld.cutNear(n,{d->x,d->y,unit(sectors[s].floorheight)+20},d->halfWidth+80)){near=true;break;}
  if(!near)continue;
  int missing=0;for(int side:{-1,1})for(float z:{8.f,20.f,32.f}){
   float u=side*(d->halfWidth+2),bottom=unit(sectors[s].floorheight);lab::Vec p{d->x+d->ux*u,d->y+d->uy*u,bottom+z};
   if(mapWorld.originalDepth(p)>1&&mapWorld.sample(p)<-.1f)++missing;
  }
  if(missing>=5&&P_D2BreakDoor(s))break;
 }
}
static void d2Save(std::ostream &out){
 d2Sync();uint32_t count=uint32_t(d2Fragments.size()),doors=uint32_t(d2DoorEnergy.size());out.write("D2F1",4);out.write((char*)&count,4);
 if(count)out.write((char*)d2Fragments.data(),count*sizeof(d2_fragment_t));out.write((char*)&doors,4);
 if(doors)out.write((char*)d2DoorEnergy.data(),doors*sizeof(float));out.write((char*)&d2Seed,4);
}
static void d2Load(std::istream &in){
 d2Fragments.clear();d2DoorEnergy.assign(numsectors,0);d2Level=r_levelserial;d2LastTick=d2FrameTick=-1;d2SupportRevision=~0u;
 char magic[4];uint32_t count=0,doors=0;in.read(magic,4);if(!in||memcmp(magic,"D2F1",4))return;
 in.read((char*)&count,4);if(count>64)return;std::vector<d2_fragment_t> next(count);if(count)in.read((char*)next.data(),count*sizeof(d2_fragment_t));
 in.read((char*)&doors,4);if(doors!=uint32_t(numsectors))return;std::vector<float> energy(doors);if(doors)in.read((char*)energy.data(),doors*sizeof(float));unsigned seed;in.read((char*)&seed,4);if(!in)return;
 for(const auto &f:next){if(f.material<0||f.material>=D2_MATERIALS||f.texture< -1||f.texture>=numtextures)return;
  for(int n=0;n<3;++n)if(!std::isfinite(f.position[n])||!std::isfinite(f.previous[n])||!std::isfinite(f.velocity[n])||!std::isfinite(f.half[n])||f.half[n]<=0||f.half[n]>64)return;
  if(!std::isfinite(f.angle)||!std::isfinite(f.previousAngle)||!std::isfinite(f.spin))return;}
 for(float e:energy)if(!std::isfinite(e)||e<0||e>10000)return;
 d2Fragments=std::move(next);d2DoorEnergy=std::move(energy);d2Seed=seed;
}
extern "C" int I_TestDestruction2(void){
 if(!SV_MapMode()||!SV_Active()||!players[0].mo)return 0;
 auto fail=[](const char *why){fprintf(stderr,"Destruction 2.0 check: %s\n",why);return -1;};
 if(!p_destruction2||!p_breakablewalls)return fail("option did not reach native simulation");
 if(D2_Material("WOOD5")!=D2_WOOD||D2_Material("BRICK7")!=D2_BRICK||D2_Material("METAL2")!=D2_METAL||D2_Material("MARBLE1")!=D2_STONE||D2_Material("DIRT1")!=D2_DIRT||D2_Material("GRAY1")!=D2_CONCRETE||D2_Material("SKSNAKE1")!=D2_FLESH||D2_Material("SKIN2")!=D2_FLESH)return fail("material classification");
 if(D2_Strength(D2_WOOD)<=D2_Strength(D2_METAL)||D2_Strength(D2_DIRT)<=D2_Strength(D2_STONE))return fail("material resistance");
 d2Sync();auto originalBodies=d2Fragments;auto originalEnergy=d2DoorEnergy;int time=leveltime;auto seed=d2Seed;
 d2Fragments.clear();p_destruction2=0;d2Spawn({0,0,0},{2,2,2},{},D2_WOOD,-1);if(!d2Fragments.empty())return fail("disabled mode spawned chunks");p_destruction2=1;
 auto *m=players[0].mo;lab::Vec p{unit(m->x),unit(m->y),unit(m->z)+48};
 d2Spawn(p,{2,2,2},{0,0,-80},D2_STONE,-1);
 for(int n=0;n<100;++n){++leveltime;d2Tick();}
 if(d2Fragments.empty()||!d2Fragments.front().settled)return fail("falling body did not collide and settle");
 float floor=unit(m->floorz);if(d2Fragments.front().position[2]<floor+1||d2Fragments.front().position[2]>floor+4)return fail("chunk passed through floor");
 for(int n=0;n<80;++n)d2Spawn(p,{2,2,2},{0,0,10},D2_WOOD,-1);if(d2Fragments.size()!=64)return fail("fragment budget");
 std::ostringstream stream(std::ios::binary);d2Save(stream);auto expected=d2Fragments;auto expectedSeed=d2Seed;
 d2Fragments.clear();std::istringstream input(stream.str(),std::ios::binary);d2Load(input);
 if(d2Fragments.size()!=expected.size()||memcmp(expected.data(),d2Fragments.data(),expected.size()*sizeof(d2_fragment_t))||d2Seed!=expectedSeed)return fail("fragment save/load");
 std::istringstream legacy(std::string{},std::ios::binary);d2Load(legacy);if(!d2Fragments.empty())return fail("old save invented fragments");
 int wood=R_CheckTextureNumForName((char*)"WOOD1"),metal=R_CheckTextureNumForName((char*)"BIGDOOR2");
 if(wood<0||metal<0)return fail("fixture materials missing");
 d2DoorEnergy.assign(numsectors,0);int woodHits=0,metalHits=0;
 do{++woodHits;}while(!SV_D2DoorDamage(0,wood,128*128)&&woodHits<20);
 do{++metalHits;}while(!SV_D2DoorDamage(1,metal,128*128)&&metalHits<20);
 if(woodHits>=metalHits||metalHits>=20)return fail("cumulative material door fatigue");
 d2Fragments=std::move(originalBodies);d2DoorEnergy=std::move(originalEnergy);leveltime=time;d2Seed=seed;d2LastTick=-1;
 if(gameepisode==1&&gamemap==1){
  int breach=p_breachdoors;p_breachdoors=0;
  if(P_D2BreakDoor(26)||sectors[26].rocketdoorhits)return fail("disabled door breaches allowed support failure");
  p_breachdoors=1;
  if(P_D2BreakDoor(83))return fail("secret panel protection");
  line_t *opener=nullptr;for(int n=0;n<sectors[26].linecount;++n){auto *l=sectors[26].lines[n];if(l->backsector==&sectors[26]&&l->special==1){opener=l;break;}}
  if(!opener)return fail("manual panel fixture");
  int special=opener->special,shield=p_keydoorshield;opener->special=26;p_keydoorshield=1;
  if(P_D2BreakDoor(26)||sectors[26].rocketdoorhits)return fail("key-door shield bypassed");opener->special=special;p_keydoorshield=shield;
  if(!P_D2BreakDoor(26)||sectors[26].rocketdoorhits!=3||!sectors[26].specialdata)return fail("panel support failure did not break door");
  T_VerticalDoor((vldoor_t*)sectors[26].specialdata);SV_SectorChanged(&sectors[26]);
  const auto *door=SD_Description(26);float hit[6];int owner;
  float nx=-door->uy,ny=door->ux,span=door->halfDepth+24,z=unit(sectors[26].floorheight)+32;
  if(SV_Trace(door->x-nx*span,door->y-ny*span,z,nx*span*2,ny*span*2,0,hit,&owner)<.99f)return fail("broken panel retains collision");
  if(d2Fragments.empty())return fail("broken panel produced no physical pieces");
  p_breachdoors=breach;
 }
 fprintf(stderr,"PASS Destruction 2.0: seven materials, disabled gating, gravity/collision/rest, 64-body budget, old/new saves, shield/secret protection, broken-panel collision, wood %d vs metal %d hits\n",woodHits,metalHits);return 1;
}
