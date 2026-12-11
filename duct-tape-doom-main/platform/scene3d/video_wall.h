#pragma once
#include "../scene3d.h"
namespace doom3d {
struct WallCard {int line=-1,side=0,section=0;float along=0,z=0,width=0,height=0,border=0,nx=0,ny=0;};
bool wallCardPlace(float aspect,WallCard &result,bool framed=true);
bool wallCardScroll(WallCard &card,float steps);
bool wallCardBuild(const Uniforms &camera,float aspect,const WallCard &card,std::vector<Vertex> &picture,std::vector<Vertex> *border=nullptr);
bool videoWallPlace();
bool videoWallScroll(float steps);
void videoWallBuild(const Uniforms &camera,float aspect);
void videoWallReset();
void videoWallLights(const Uniforms &camera);
extern std::vector<Vertex> videoWallPicture,videoWallBorder;
}
