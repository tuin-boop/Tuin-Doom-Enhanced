#include "internal.h"
#include "gpu_sky_bakes.h"
#include "../gpu_compute.h"
namespace doom3d {
struct GpuMapUniforms {uint32_t mapA[4],mapB[4];};
struct OpenDoors {bool any=false;std::vector<char> door;BakeMap map;};
static gpucompute::Buffer *mapBuffer=nullptr;
static std::vector<uint32_t> words;
static uint32_t f2u(float f){uint32_t u;memcpy(&u,&f,4);return u;}
bool gpuUploadMap(const BakeMap &map,const OpenDoors *doors,const std::vector<char> *roofless,GpuMapUniforms &u,gpucompute::Buffer **target=nullptr,const BakeMap *before=nullptr) {
    if(before&&before->sectors.size()!=map.sectors.size())before=nullptr;
    words.clear();
    const size_t sectorCount=map.sectors.size(),lineCount=map.lines.size();
    // Coverage of masks and decorations, a bit a texel; one copy per picture.
    std::vector<uint32_t> bits;
    std::map<std::pair<const unsigned char*,long long>,uint32_t> pictures;
    auto picture=[&](const unsigned char *pixels,int width,int height) {
        auto key=std::make_pair(pixels,(long long)width<<32|(unsigned)height);
        auto found=pictures.find(key);
        if(found!=pictures.end())return found->second;
        uint32_t start=(uint32_t)bits.size()*32;
        size_t count=(size_t)width*height;
        bits.resize(bits.size()+(count+31)/32,0);
        for(size_t i=0;i<count;++i)if(pixels[2*i+1])bits[start/32+i/32]|=1u<<(i%32);
        pictures[key]=start;
        return start;
    };
    std::vector<uint32_t> masks,things,nodes,lists;
    std::vector<int> maskOf(lineCount,-1);
    for(size_t i=0;i<lineCount;++i) {
        const BakeMask &m=map.lines[i].mask;
        if(!m.pixels||m.width<1||m.height<1)continue;
        const BakeLine &l=map.lines[i];
        maskOf[i]=(int)(masks.size()/12);
        masks.insert(masks.end(),{picture(m.pixels,m.width,m.height),(uint32_t)m.width,(uint32_t)m.height,0,
            f2u(m.u),f2u(m.direction),f2u(m.anchor),f2u(m.bottom),f2u(m.top),f2u(std::hypot(l.bx-l.ax,l.by-l.ay)),0,0});
    }
    for(const BakeThing &t:map.things)
        things.insert(things.end(),{f2u(t.x),f2u(t.y),f2u(t.top),f2u(t.left),(uint32_t)t.width,(uint32_t)t.height,
                                    t.pixels&&t.width>0&&t.height>0?picture(t.pixels,t.width,t.height):0,
                                    f2u(0.5f),f2u(0.5f),f2u(0.5f),0,0});
    std::vector<uint32_t> sectorWords;sectorWords.reserve(sectorCount*12);
    for(size_t s=0;s<sectorCount;++s) {
        const BakeSector &b=map.sectors[s];
        float door=b.ceiling;
        if(doors&&doors->any&&s<doors->door.size()&&doors->door[s])door=doors->map.sectors[s].ceiling;
        uint32_t flags=(b.sky?1u:0u)|(roofless&&s<roofless->size()&&(*roofless)[s]?2u:0u);
        uint32_t lineStart=(uint32_t)lists.size();
        for(int l:b.lines)lists.push_back((uint32_t)l);
        int tree=-1;uint32_t orderStart=(uint32_t)lists.size();
        uint32_t thingStart=(uint32_t)lists.size();
        for(int t:b.things)lists.push_back((uint32_t)t);
        const BakeSector &was=before?before->sectors[s]:b;
        sectorWords.insert(sectorWords.end(),{f2u(b.floor),f2u(b.ceiling),f2u(door),flags,lineStart,(uint32_t)b.lines.size(),
            (uint32_t)tree,orderStart,thingStart,(uint32_t)b.things.size(),f2u(was.floor),f2u(was.ceiling)});
    }
    std::vector<uint32_t> lineWords;lineWords.reserve(lineCount*8);
    for(size_t i=0;i<lineCount;++i) {
        const BakeLine &l=map.lines[i];
        lineWords.insert(lineWords.end(),{f2u(l.ax),f2u(l.ay),f2u(l.bx),f2u(l.by),(uint32_t)l.front,(uint32_t)l.back,(uint32_t)maskOf[i],0});
    }
    auto append=[&](const std::vector<uint32_t> &part) {
        uint32_t at=(uint32_t)words.size();
        words.insert(words.end(),part.begin(),part.end());
        // Each part on a 16-byte line, so a record never straddles one for nothing.
        while(words.size()%4)words.push_back(0);
        return at;
    };
    u.mapA[0]=append(sectorWords);u.mapA[1]=append(lineWords);u.mapA[2]=append(nodes);u.mapA[3]=append(lists);
    u.mapB[0]=append(masks);u.mapB[1]=append(things);u.mapB[2]=append(bits);u.mapB[3]=(uint32_t)sectorCount;
    words.push_back(0);   // never empty
    size_t bytes=words.size()*4;
    gpucompute::Buffer *&buffer=target?*target:mapBuffer;
    if(!buffer||gpucompute::size(buffer)<bytes) {
        gpucompute::destroy(buffer);
        buffer=gpucompute::create(bytes+bytes/4);
        if(!buffer)return false;
    }
    gpucompute::upload(buffer,words.data(),bytes);
    return true;
}


bool gpuSunBake(const std::vector<std::array<float,4>> &points,const float direction[3],std::vector<uint8_t>&values) {
 static bool failed=false;
 if(failed||!settings.gpuBakes||!gpucompute::available())return false;
 GpuMapUniforms m;if(!gpuUploadMap(bakeMap,nullptr,nullptr,m))return false;
 struct Job {uint32_t a[4],b[4],job[4];float rays[16][4];} u={};memcpy(u.a,m.mapA,16);memcpy(u.b,m.mapB,16);
 const float offsets[4][2]={{-.125f,-.375f},{.375f,-.125f},{.125f,.375f},{-.375f,.125f}};
 for(int k=0;k<4;++k){float x=direction[0]+offsets[k][0]*.1f,y=direction[1]+offsets[k][1]*.1f,z=direction[2],n=std::sqrt(x*x+y*y+z*z);u.rays[k][0]=x/n;u.rays[k][1]=y/n;u.rays[k][2]=z/n;}
 std::vector<std::array<uint32_t,4>> input;for(auto &p:points)input.push_back({f2u(p[0]),f2u(p[1]),f2u(p[2]),uint32_t(p[3])|(1u<<24)});
 auto in=gpucompute::create(input.size()*16),out=gpucompute::create(input.size()*4);bool ok=in&&out;std::vector<uint32_t> result(input.size());
 if(ok){gpucompute::upload(in,input.data(),input.size()*16);u.job[1]=(uint32_t)input.size();u.job[2]=4;gpucompute::dispatch(gpucompute::Kernel::Sun,{mapBuffer,in},{out},&u,sizeof(u),((uint32_t)input.size()+63)/64);gpucompute::download(out,result.data(),result.size()*4);ok=gpucompute::finish();}
 gpucompute::destroy(in);gpucompute::destroy(out);gpucompute::destroy(mapBuffer);
 if(ok){values.resize(result.size());for(size_t i=0;i<result.size();++i)values[i]=(uint8_t)std::lround(result[i]*255.f/4);}
 if(ok){for(size_t k=0;k<points.size();k+=std::max<size_t>(1,points.size()/64)){auto &p=points[k];int cpu=(int)std::lround(sunVisibility(bakeMap,(int)p[3],p[0],p[1],p[2],direction)*255);if(std::abs(cpu-(int)values[k])>1){fprintf(stderr,"GPU sunlight validation differs at sample %zu (%d vs %d); using CPU.\n",k,cpu,(int)values[k]);failed=true;return false;}}}
 return ok;
}

bool gpuAmbientBake(const std::vector<GpuAmbientSample>&samples,float reach,std::vector<std::array<float,2>>&values){
 if(samples.empty()||!settings.gpuBakes||!gpucompute::available())return false;
 GpuMapUniforms m;if(!gpuUploadMap(bakeMap,nullptr,nullptr,m))return false;
 std::vector<std::array<uint32_t,4>> input;input.reserve(samples.size()*2);
 for(const auto &s:samples){input.push_back({f2u(s.x),f2u(s.y),f2u(s.z),uint32_t(s.sector)|(1u<<24)});input.push_back({f2u(s.normal[0]),f2u(s.normal[1]),f2u(s.normal[2]),s.seed});}
 float pattern[12][4]={};for(int n=0;n<12;++n){float u=((n&3)+.5f)/4,v=((n>>2)+.5f)/3,rad=std::sqrt(u),angle=v*2*doomPi;pattern[n][0]=rad*std::cos(angle);pattern[n][1]=rad*std::sin(angle);pattern[n][2]=std::sqrt(1-u);}
 auto in=gpucompute::create(input.size()*16),rays=gpucompute::create(sizeof(pattern)),out=gpucompute::create(samples.size()*8);bool ok=in&&rays&&out;values.resize(samples.size());
 if(ok){gpucompute::upload(in,input.data(),input.size()*16);gpucompute::upload(rays,pattern,sizeof(pattern));struct {uint32_t a[4],b[4],job[4];} job={};memcpy(job.a,m.mapA,16);memcpy(job.b,m.mapB,16);job.job[1]=(uint32_t)samples.size();job.job[2]=12;job.job[3]=f2u(reach);gpucompute::dispatch(gpucompute::Kernel::Ambient,{mapBuffer,in,rays},{out},&job,sizeof(job),((uint32_t)samples.size()+63)/64);gpucompute::download(out,values.data(),samples.size()*8);ok=gpucompute::finish();}
 gpucompute::destroy(in);gpucompute::destroy(rays);gpucompute::destroy(out);gpucompute::destroy(mapBuffer);
 if(ok)for(auto &v:values){v[0]/=12;v[1]/=12;}return ok;
}
}
