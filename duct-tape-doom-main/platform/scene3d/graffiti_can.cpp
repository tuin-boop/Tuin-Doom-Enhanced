// A genuine voxel viewmodel. Exposed cube faces are meshed once, then posed
// in camera space. The aerosol emitter uses the exact same nozzle transform.
#include "internal.h"
#include "graffiti.h"
#include <tuple>

namespace doom3d {
std::vector<Vertex> graffitiCan;
namespace {
struct Cell {int x,y,z;bool operator<(const Cell &b)const{return std::tie(x,y,z)<std::tie(b.x,b.y,b.z);}};
enum Material {Steel=1,Rim,Label,Nozzle,Hole};
struct Face {std::array<std::array<float,3>,4> points;int material;float shade,grain,depth;};
std::vector<Face> mesh;
constexpr float unit=.22f;
float tremble(){return graffitiSpraying()?std::sin(float(SDL_GetTicks()%10000)*.065f)*.035f:0;}
std::array<float,3> pose(float x,float y,float z){return {5+x*unit-z*.04f,18+y*unit+z*.05f,-4.8f+z*unit};}
std::array<float,3> world(const Uniforms &eye,const std::array<float,3> &p){
    float scale=P_TinyActive()?1.f/TINY_FACTOR:1.f;
    std::array<float,3> out;for(int k=0;k<3;++k)out[k]=eye.eye[k]+scale*(eye.right[k]*p[0]+eye.forward[k]*p[1]+eye.up[k]*p[2]);return out;
}
void makeMesh(){
    if(!mesh.empty())return;
    std::map<Cell,int> cells;
    for(int z=-14;z<=17;++z)for(int y=-8;y<=8;++y)for(int x=-8;x<=8;++x){
        float radius=z>13?2.5f:z>9?6.6f-(z-9)*.85f:z==8||z<=-12?6.9f:6.4f;
        if(x*x+y*y>radius*radius)continue;
        int material=z>13?Nozzle:z==8||z<=-12?Rim:z>=-10&&z<=3?Label:Steel;
        if(z==16&&std::abs(x)<=1&&y>=2)material=Hole;
        cells[{x,y,z}]=material;
    }
    static const int normals[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    static const float corners[6][4][3]={
        {{.5f,-.5f,-.5f},{.5f,.5f,-.5f},{.5f,.5f,.5f},{.5f,-.5f,.5f}},
        {{-.5f,.5f,-.5f},{-.5f,-.5f,-.5f},{-.5f,-.5f,.5f},{-.5f,.5f,.5f}},
        {{-.5f,.5f,-.5f},{-.5f,.5f,.5f},{.5f,.5f,.5f},{.5f,.5f,-.5f}},
        {{.5f,-.5f,-.5f},{.5f,-.5f,.5f},{-.5f,-.5f,.5f},{-.5f,-.5f,-.5f}},
        {{-.5f,-.5f,.5f},{.5f,-.5f,.5f},{.5f,.5f,.5f},{-.5f,.5f,.5f}},
        {{-.5f,.5f,-.5f},{.5f,.5f,-.5f},{.5f,-.5f,-.5f},{-.5f,-.5f,-.5f}}};
    for(const auto &[c,material]:cells)for(int side=0;side<6;++side){
        auto n=normals[side];if(cells.count({c.x+n[0],c.y+n[1],c.z+n[2]}))continue;
        Face face{};face.material=material;face.depth=0;
        for(int i=0;i<4;++i){face.points[i]=pose(c.x+corners[side][i][0],c.y+corners[side][i][1],c.z+corners[side][i][2]);face.depth+=face.points[i][1]*.25f;}
        // Geometric normal after the slight forward lean, facing the viewer.
        const auto &a=face.points[0],&b=face.points[1],&d=face.points[2];
        float ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],vx=d[0]-a[0],vy=d[1]-a[1],vz=d[2]-a[2];
        float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
        if(nx*a[0]+ny*a[1]+nz*a[2]>=0)continue;
        float length=std::sqrt(nx*nx+ny*ny+nz*nz);
        face.shade=.55f+.4f*std::max(0.f,(-nx*.4f-ny*.5f+nz*.75f)/length);
        unsigned noise=unsigned(c.x)*73856093u^unsigned(c.y)*19349663u^unsigned(c.z)*83492791u;
        face.grain=.96f+(noise%9)*.01f;mesh.push_back(face);
    }
    // The viewmodel is opaque and cube faces never cross. Back-to-front
    // sorting makes it self-occlude without disturbing the level's depth.
    std::stable_sort(mesh.begin(),mesh.end(),[](const Face&a,const Face&b){return a.depth>b.depth;});
}
}
std::array<float,3> graffitiNozzle(const Uniforms &eye){auto p=pose(0,2.55f,16);p[0]+=tremble();return world(eye,p);}
void graffitiCanBuild(const Uniforms &eye){
    graffitiCan.clear();if(!graffitiVisible())return;makeMesh();
    auto paint=graffitiPaintColor();float shake=tremble();
    graffitiCan.reserve(mesh.size()*6);
    for(const auto &face:mesh){
        std::array<float,3> color;
        switch(face.material){
        case Label:color={paint[0]*.7f+.07f,paint[1]*.7f+.07f,paint[2]*.7f+.07f};break;
        case Hole:color={.025f,.03f,.035f};break;
        case Nozzle:color={.35f,.37f,.39f};break;
        case Rim:color={.72f,.75f,.77f};break;
        default:color={.57f,.60f,.63f};break;
        }
        auto vertex=[&](int i){auto local=face.points[i];local[0]+=shake;auto p=world(eye,local);Vertex v{p[0],p[1],p[2],0,0,1,0};v.red=color[0]*face.shade*face.grain;v.green=color[1]*face.shade*face.grain;v.blue=color[2]*face.shade*face.grain;return v;};
        quad(graffitiCan,vertex(0),vertex(1),vertex(2),vertex(3));
    }
}
}
