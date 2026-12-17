/* Derived rectangular-door catalogue; no extra mutable thinker/save state. */
#include <algorithm>
#include <cmath>
#include <vector>
extern "C" {
#include "doomstat.h"
#include "p_local.h"
#include "p_solid.h"
#include "p_side_doors.h"
#include "m_argv.h"
#include "r_state.h"
extern int arcade_active;
int p_sidewaysdoors=0;
}
namespace {
std::vector<side_door_t> doors;
std::vector<unsigned char> valid;
unsigned serial=~0u;
float unit(fixed_t f){return f/float(FRACUNIT);}
bool manual(int s){switch(s){case 1:case 26:case 27:case 28:case 31:case 32:case 33:case 34:case 117:case 118:return true;default:return false;}}
bool tagged(int s){switch(s){case 2:case 4:case 16:case 29:case 63:case 86:case 90:case 103:case 105:case 106:case 108:case 109:case 111:case 112:case 114:case 115:return true;default:return false;}}
void build(){
 serial=r_levelserial;doors.assign(numsectors,{});valid.assign(numsectors,0);
 std::vector<unsigned char> candidate(numsectors,0);
 for(int i=0;i<numlines;++i){const auto &l=lines[i];
  if(manual(l.special)&&l.backsector)candidate[l.backsector-sectors]=1;
  if(l.tag&&tagged(l.special))for(int s=0;s<numsectors;++s)if(sectors[s].tag==l.tag)candidate[s]=1;
 }
 for(int s=0;s<numsectors;++s){
  if(!candidate[s])continue;const auto &sector=sectors[s];const line_t *axis=nullptr;float longest=0;
  for(int n=0;n<sector.linecount;++n){const auto *l=sector.lines[n];if(!l->frontsector||!l->backsector||l->frontsector==l->backsector)continue;
   float length=std::hypot(unit(l->dx),unit(l->dy));if(length>longest){longest=length;axis=l;}}
  if(!axis||longest<32)continue;
  float ux=unit(axis->dx)/longest,uy=unit(axis->dy)/longest,vx=-uy,vy=ux;
  float loU=1e9f,hiU=-1e9f,loV=1e9f,hiV=-1e9f,top=1e9f,roof=-1e9f;
  bool rectangular=true;
  for(int n=0;n<sector.linecount;++n){const auto *l=sector.lines[n];if(l->frontsector==l->backsector)continue;
   float dx=unit(l->dx),dy=unit(l->dy),length=std::hypot(dx,dy);if(length<.01f)continue;
   if(std::min(std::abs(dx*ux+dy*uy),std::abs(dx*vx+dy*vy))>.01f*length){rectangular=false;break;}
   for(const auto *p:{l->v1,l->v2}){float u=unit(p->x)*ux+unit(p->y)*uy,v=unit(p->x)*vx+unit(p->y)*vy;loU=std::min(loU,u);hiU=std::max(hiU,u);loV=std::min(loV,v);hiV=std::max(hiV,v);}
   auto *other=l->frontsector==&sector?l->backsector:l->frontsector;if(other){top=std::min(top,unit(other->ceilingheight)-4);roof=std::max(roof,unit(other->ceilingheight));}
  }
  float width=hiU-loU,depth=hiV-loV;
  if(!rectangular||depth<1||depth>64||width<32||width>512||width<depth*1.5f||top-unit(sector.floorheight)<48||roof-unit(sector.floorheight)>256)continue;
  side_door_t d{};d.sector=s;d.face[0]=d.face[1]=-1;d.ux=ux;d.uy=uy;d.halfWidth=width*.5f;d.halfDepth=depth*.5f;d.top=roof;d.openHeight=top;
  d.x=(loU+hiU)*.5f*ux+(loV+hiV)*.5f*vx;d.y=(loU+hiU)*.5f*uy+(loV+hiV)*.5f*vy;
  for(int n=0;n<sector.linecount;++n){auto *l=sector.lines[n];if(l->frontsector==l->backsector)continue;
   float u=(unit(l->v1->x)+unit(l->v2->x))*.5f*ux+(unit(l->v1->y)+unit(l->v2->y))*.5f*uy;
   float v=(unit(l->v1->x)+unit(l->v2->x))*.5f*vx+(unit(l->v1->y)+unit(l->v2->y))*.5f*vy;
   if(std::min(std::abs(u-loU),std::abs(u-hiU))>.1f&&std::min(std::abs(v-loV),std::abs(v-hiV))>.1f){rectangular=false;break;}
   if(std::abs(unit(l->dx)*ux+unit(l->dy)*uy)<width-.1f)continue;
   int face=v<(loV+hiV)*.5f?0:1,side=l->backsector==&sector?0:1;
   if(l->sidenum[side]<0||!l->frontsector||!l->backsector||sides[l->sidenum[side]].toptexture<=0)continue;
   if(d.face[face]>=0){rectangular=false;break;}d.face[face]=int(l-lines);d.side[face]=side;
  }
  if(rectangular&&d.face[0]>=0&&d.face[1]>=0){doors[s]=d;valid[s]=1;}
 }
}
}
extern "C" int SD_Enabled(void){return p_sidewaysdoors&&SV_MapMode()&&!netgame&&!demoplayback&&!demorecording&&!arcade_active;}
extern "C" const side_door_t *SD_Description(int s){if(serial!=r_levelserial)build();return s>=0&&s<int(valid.size())&&valid[s]?&doors[s]:nullptr;}
extern "C" float SD_RenderCeiling(int s,float ordinary){if(!SD_Enabled())return ordinary;const auto *d=SD_Description(s);return d?d->top:ordinary;}
