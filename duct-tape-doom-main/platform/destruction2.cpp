// Tuin Engine's material rules. Inspired by QuakeVR's separation of the
// original surface, exposed interior and resistance; no Quake assets required.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cctype>
extern "C" {
#include "doomstat.h"
#include "p_local.h"
#include "r_state.h"
#include "r_data.h"
#include "w_wad.h"
#include "p_destruction2.h"
#include "p_digwall.h"
int p_destruction2=0;
}
extern "C" int D2_Material(const char *input){
    char name[9]={};if(input)for(int n=0;n<8&&input[n];++n)name[n]=(char)std::toupper((unsigned char)input[n]);
    auto has=[&](const char *s){return strstr(name,s)!=nullptr;};
    if(has("SKSNAKE")||has("SKIN")||has("SKSPINE")||has("BLODGR"))return D2_FLESH;
    if(has("WOOD")||has("CRATE"))return D2_WOOD;
    if(has("BRICK")||has("GSTONE"))return D2_BRICK;
    if(has("ROCK")||has("MARB")||has("STONE")||has("ASHWALL"))return D2_STONE;
    if(has("DIRT")||has("GRASS")||has("FLOOR7")||has("MUD"))return D2_DIRT;
    if(has("DOOR")||has("METAL")||has("COMP")||has("TEK")||has("PIPE")||has("STARTAN")||has("SHAWN")||has("SUPPORT")||has("LITE"))return D2_METAL;
    return D2_CONCRETE;
}
extern "C" int P_AnimatedWallPoint(float x,float y,float z,float nx,float ny,float nz){
    if(std::abs(nz)>.7f)return 0;
    for(int i=0;i<numlines;++i){const auto &l=lines[i];
        float ax=l.v1->x/(float)FRACUNIT,ay=l.v1->y/(float)FRACUNIT,dx=l.dx/(float)FRACUNIT,dy=l.dy/(float)FRACUNIT,len=std::hypot(dx,dy);
        if(len<.01f)continue;
        float t=std::clamp(((x-ax)*dx+(y-ay)*dy)/(len*len),0.f,1.f);
        if(std::hypot(x-ax-t*dx,y-ay-t*dy)>3.f)continue;
        for(int side=0;side<2;++side){
            if((nx*dy-ny*dx)/len*(side?-1:1)<.25f||!P_AnimatedWallProtected(i,side))continue;
            const auto &s=sides[l.sidenum[side]];
            if(z>=s.sector->floorheight/(float)FRACUNIT-1&&z<=s.sector->ceilingheight/(float)FRACUNIT+1)return 1;
        }
    }
    return 0;
}
extern "C" float D2_Strength(int m){
    static constexpr float scale[D2_MATERIALS]={.9f,.65f,1.05f,.8f,1.35f,1.5f,.9f};
    return m>=0&&m<D2_MATERIALS?scale[m]:1;
}
extern "C" const char *D2_InsideTexture(int m){
    static const char *names[D2_MATERIALS]={"GRAY7","METAL1","STONE2","MARBLE1","WOOD1","ASHWALL","SKSNAKE1"};
    return names[m>=0&&m<D2_MATERIALS?m:0];
}
extern "C" int D2_Surface(float x,float y,float z,float nx,float ny,float nz,int *texture){
    int selected=-1;float best=1e30f;char name[9]={};
    if(std::abs(nz)>.7f){
        const auto *s=R_PointInSubsector((fixed_t)(x*FRACUNIT),(fixed_t)(y*FRACUNIT))->sector;
        int flat=nz>0?s->floorpic:s->ceilingpic;
        memcpy(name,lumpinfo[firstflat+flat].name,8);
    }else{
        for(int i=0;i<numlines;++i){const auto &l=lines[i];
            float ax=l.v1->x/(float)FRACUNIT,ay=l.v1->y/(float)FRACUNIT,dx=l.dx/(float)FRACUNIT,dy=l.dy/(float)FRACUNIT,len=std::hypot(dx,dy);if(len<.01f)continue;
            if(std::abs(nx*dy/len-ny*dx/len)<.5f)continue;
            float t=std::clamp(((x-ax)*dx+(y-ay)*dy)/(len*len),0.f,1.f),distance=std::hypot(x-ax-t*dx,y-ay-t*dy);
            if(distance>best)continue;
            for(int side=0;side<2;++side){if(l.sidenum[side]<0)continue;const auto &art=sides[l.sidenum[side]];
                const sector_t *back=side?l.frontsector:l.backsector;int tex=art.midtexture;
                float lo=art.sector->floorheight/(float)FRACUNIT,hi=art.sector->ceilingheight/(float)FRACUNIT;
                if(back){if(z>=back->ceilingheight/(float)FRACUNIT-4){tex=art.toptexture;lo=back->ceilingheight/(float)FRACUNIT;}
                    else if(z<=back->floorheight/(float)FRACUNIT+4){tex=art.bottomtexture;hi=back->floorheight/(float)FRACUNIT;}else continue;}
                float dz=std::max({lo-z,z-hi,0.f}),score=std::hypot(distance,dz);
                if(tex>0&&score<best){best=score;selected=tex;}
            }
        }
        if(selected>0)R_TextureName(selected,name);
    }
    if(texture)*texture=selected;return D2_Material(name);
}
