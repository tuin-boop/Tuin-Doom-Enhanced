#include "map_world.h"
#include <iostream>
#include <stdexcept>
using namespace lab;
void check(bool v,const char *s){if(!v)throw std::runtime_error(s);}
MapRegion box(int id,float x0,float y0,float x1,float y1,float top){
 MapRegion r;r.sector=id;r.floor=0;r.ceiling=top;
 Vec p[]={{x0,y0,0},{x1,y0,0},{x1,y1,0},{x0,y1,0}};
 for(int i=0;i<4;++i)r.edges.push_back({p[i],p[(i+1)%4],i});return r;
}
int main(){try{
 auto door=box(1,-64,-8,64,8,0);door.slideHalfWidth=64;door.slideTop=124;door.slideAxis={1,0,0};
 MapSource s;s.reset({box(0,-96,-128,96,-8,128),door,box(2,-96,8,96,128,128)});
 check(s.sample({0,0,64})>0,"Closed ordinary door leaked");
 s.heights(1,0,62);check(s.sample({48,0,32})<0&&s.sample({0,0,100})>0,"Default vertical behaviour changed");
 s.slidingDoors(true);
 check(s.sample({0,0,100})<0&&s.sample({48,0,32})>0,"Half open door did not split horizontally at full height");
 for(float height:{31.f,93.f,124.f,0.f,62.f}){s.heights(1,0,height);auto tile=s.tile(-1,0,1,false);
  for(int z=0;z<17;++z)for(int y=0;y<17;++y)for(int x=0;x<17;++x)
   check(std::abs(tile.density[tile.index(x,y,z)]-s.sample(tile.point(x,y,z)))<.001f,"Sliding tile and source disagree");}
 check(!s.damageAllowed({48,0,32},1,1)&&!s.damageAllowed({48,0,32}),"Panel allowed excavation");
 MapWorld w;w.reset(s);w.slidingDoors(true);Hit hit;
 check(!w.ray({0,-40,100},{0,1,0},80,hit),"Central upper gap blocks shots");
 check(w.ray({48,-40,32},{0,1,0},80,hit),"Panel fails to block shots");
 check(w.fits({0,0,0},16,56)&&!w.fits({48,0,0},16,56),"Actor fit ignores centre gap");
 w.tile({0,0,1});auto stamp=w.supportStamp({0,0,0},16);w.heights(1,0,0);
 check(w.ray({0,-40,100},{0,1,0},80,hit)&&!w.fits({0,0,0},16,56),"Cached upper gap survived closing");
 check(w.supportStamp({0,0,0},16)!=stamp,"Closing failed to invalidate actor support");
 w.heights(1,0,124);check(w.fits({42,0,0},16,56),"Fully opened door retains solid panels");
 auto state=w.rewindState();w.heights(1,0,0);w.rewindRestore(state);check(w.fits({0,0,0},16,56),"Rewind did not reopen gap");
 w.heights(1,0,62);w.slidingDoors(false);check(w.ray({0,-40,100},{0,1,0},80,hit),"Off mode retained horizontal gap");
 w.slidingDoors(true);check(!w.ray({0,-40,100},{0,1,0},80,hit),"Toggle retained stale tiles");
 // Different adjoining ceiling heights: the entire tall face slides, while
 // the far room's real ceiling still closes the upper end of the passage.
 auto tall=door;tall.slideTop=192;tall.slideOpen=124;tall.ceiling=62;
 MapSource stepped;stepped.reset({box(0,-96,-128,96,-8,192),tall,box(2,-96,8,96,128,128)});
 MapWorld full;full.reset(stepped);full.slidingDoors(true);
 check(!full.ray({0,-40,160},{0,1,0},40,hit),"Upper front gap retained fixed header");
 check(full.ray({0,-40,160},{0,1,0},80,hit),"Upper gap opened a hole into the far ceiling");
 check(full.fits({0,0,96},8,56)&&!full.fits({48,0,96},8,56),"Tall panel collision does not follow split");
 full.heights(1,0,124);check(full.fits({48,0,96},8,56),"Original travel does not fully open taller panels");
 std::cout<<"PASS sliding doors: opt-in, rigid full-height gap, panel rays and actor fit, closure cache, rewind, toggle.\n";
 return 0;
 }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}}
