// Embedded LibreQuake MDL, drawn as a lit world mesh. No Quake runtime.
#include "internal.h"
#include "p_deathpack.h"
#include "../../assets/librequake-backpack/backpack_mdl.h"
#include "../../assets/librequake-backpack/backpack_palette.h"
#include <stdexcept>
namespace doom3d {
namespace {
constexpr int packImageKey=-31000001;
struct PackVertex {float p[3],u,v;};
std::vector<std::array<PackVertex,3>> packMesh;
float packFloor=0;
int word(size_t at){if(at+4>sizeof(backpack_mdl))throw std::runtime_error("Truncated backpack MDL");int32_t v;memcpy(&v,backpack_mdl+at,4);return v;}
float real(size_t at){int v=word(at);float f;memcpy(&f,&v,4);if(!std::isfinite(f))throw std::runtime_error("Invalid backpack coordinate");return f;}
void loadPack(){
 if(!packMesh.empty()&&images.count(packImageKey))return;
 if(word(0)!=0x4f504449||word(4)!=6||word(48)!=1)throw std::runtime_error("Invalid backpack MDL");
 int w=word(52),h=word(56),nv=word(60),nt=word(64);
 if(w<1||w>1024||h<1||h>1024||nv<1||nv>4096||nt<1||nt>8192||word(84)!=0)throw std::runtime_error("Unsupported backpack MDL");
 size_t skin=88,st=skin+size_t(w)*h,tris=st+nv*12,pose=tris+nt*16;
 if(word(pose)!=0||pose+28+size_t(nv)*4>sizeof(backpack_mdl))throw std::runtime_error("Invalid backpack pose");
 size_t verts=pose+28;std::vector<std::array<PackVertex,3>> mesh;packFloor=1e9f;
 for(int i=0;i<nt;++i){std::array<PackVertex,3> tri;
  for(int c=0;c<3;++c){int index=word(tris+i*16+4+c*4);if(index<0||index>=nv)throw std::runtime_error("Invalid backpack triangle");
   auto &v=tri[c];for(int k=0;k<3;++k)v.p[k]=backpack_mdl[verts+index*4+k]*real(8+k*4)+real(20+k*4);
   packFloor=std::min(packFloor,v.p[2]);int s=word(st+index*12+4),t=word(st+index*12+8);
   if(!word(tris+i*16)&&word(st+index*12))s+=w/2;v.u=s+.5f;v.v=t+.5f;
  }mesh.push_back(tri);
 }
 byte remap[256];const byte *palette=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
 for(int q=0;q<256;++q){int best=0,distance=INT_MAX;for(int d=0;d<256;++d){int score=0;for(int c=0;c<3;++c){int delta=int(backpack_palette[q*3+c])-int(palette[d*3+c]);score+=delta*delta;}if(score<distance){distance=score;best=d;}}remap[q]=(byte)best;}
 std::vector<byte> pixels(size_t(w)*h*2);for(size_t n=0;n<size_t(w)*h;++n){pixels[n*2]=remap[backpack_mdl[skin+n]];pixels[n*2+1]=255;}
 images[packImageKey]=upload(w,h,pixels.data());packMesh=std::move(mesh);
}
}
bool drawDeathPack(std::map<int,std::vector<Vertex>> &out,const mobj_t &thing,float x,float y,float z,float light,const std::array<float,3> &pulse,unsigned tint){
 if(!P_IsDeathPack(&thing))return false;
 try{loadPack();}catch(const std::exception &e){I_Error("Backpack: %s",e.what());}
 float angle=float(thing.angle)*(2*doomPi/4294967296.0f),cs=std::cos(angle),sn=std::sin(angle);
 auto &batch=out[packImageKey];
 for(const auto &tri:packMesh){Vertex v[3];
  for(int c=0;c<3;++c){auto &p=tri[c];v[c]={x+cs*p.p[0]-sn*p.p[1],y+sn*p.p[0]+cs*p.p[1],z+p.p[2]-packFloor,p.u,p.v,light,MODE_SPRITE|MODE_VOXEL};v[c].red=pulse[0];v[c].green=pulse[1];v[c].blue=pulse[2];v[c].lampTint=tint;}
  // Reversed alias winding is outward; world depth handles occlusion.
  batch.insert(batch.end(),{v[2],v[1],v[0]});
 }
 return true;
}
#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestDeathPackModel(){loadPack();if(packMesh.size()!=104||images.at(packImageKey).width!=128||images.at(packImageKey).height!=128)return 0;printf("PASS embedded LibreQuake backpack: 132 vertices, 104 triangles, 128x128 skin\n");return 1;}
#endif
}
