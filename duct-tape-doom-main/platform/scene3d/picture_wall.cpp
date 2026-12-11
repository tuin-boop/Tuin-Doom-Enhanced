#include "internal.h"
#include "picture_wall.h"
#include "video_wall.h"
#include "../video_player.h"
#include <deque>
#include <mutex>

namespace doom3d {
std::vector<PictureWallDraw> pictureWallDraws;
namespace {
constexpr size_t maxPictures=64,maxBytes=256*1024*1024;
size_t residentBytes=0;
struct Asset {
    GpuTextureRef texture;int width=0,height=0;size_t bytes=0,transparent=0;std::string path;
    ~Asset(){residentBytes-=bytes;}
};
struct Picture {std::shared_ptr<Asset> asset;WallCard mount;};
std::vector<Picture> pictures;
std::map<std::string,std::weak_ptr<Asset>> cache;
std::shared_ptr<Asset> preview;
std::mutex loadMutex;
std::deque<std::string> pendingFiles;
bool replacePreview=false,closing=false;
bool full=false,pendingPlacement=false;
int taps=0,target=-1;
uint64_t lastTap=0,firstTap=0;
WallCard pendingMount;
std::string notice="Load PNG pictures, then tap Use three times at a wall. PNG transparency is preserved.";
void resetTaps(){taps=0;lastTap=firstTap=0;target=-1;pendingPlacement=false;}
int aimedPicture(){for(int i=(int)pictures.size()-1;i>=0;--i)if(wallCardScroll(pictures[i].mount,0))return i;return -1;}
bool placePreview(){
    if(!preview||pictures.size()>=maxPictures){notice="Picture limit reached (64). Remove pictures before placing more.";return false;}
    pictures.push_back({preview,pendingMount});preview.reset();full=false;notice="Picture placed. Load another PNG to add more.";return true;
}
void updateTaps(uint64_t now){if(taps&&now>=lastTap&&now-lastTap>400){if(taps==3&&pendingPlacement)placePreview();resetTaps();}}
int useTap(uint64_t now){
    updateTaps(now);
    if(!preview&&!taps){target=aimedPicture();if(target<0)return -1;}
    if(!taps||now<lastTap||now-lastTap>400||now-firstTap>1200){taps=0;firstTap=now;if(!preview)target=aimedPicture();}
    if(!preview&&target<0){resetTaps();return -1;}
    lastTap=now;++taps;
    if(taps==3&&preview&&!full){
        pendingPlacement=wallCardPlace(float(preview->width)/preview->height,pendingMount,false);
        if(pendingPlacement){pendingMount.width*=.5f;pendingMount.height*=.5f;}
        return pendingPlacement?1:0;
    }
    if(taps<4)return 0;
    if(preview){if(full){preview.reset();full=false;}else full=true;}
    else if(target>=0&&target<(int)pictures.size())pictures.erase(pictures.begin()+target);
    resetTaps();return 1;
}
std::shared_ptr<Asset> loadPng(const std::string &path){
    if(auto existing=cache[path].lock())return existing;
    SDL_IOStream *file=SDL_IOFromFile(path.c_str(),"rb");unsigned char header[24];
    bool valid=file&&SDL_GetIOSize(file)<=32*1024*1024&&SDL_ReadIO(file,header,sizeof(header))==sizeof(header);
    if(file)SDL_CloseIO(file);
    static const unsigned char signature[]={137,80,78,71,13,10,26,10};
    auto read32=[](const unsigned char *p){return unsigned(p[0])<<24|unsigned(p[1])<<16|unsigned(p[2])<<8|p[3];};
    unsigned width=valid?read32(header+16):0,height=valid?read32(header+20):0;
    if(!valid||memcmp(header,signature,8)||!width||!height||width>4096||height>4096){notice="Cannot load PNG. Use a valid PNG up to 4096 pixels per side and 32 MB.";return {};}
    size_t bytes=size_t(width)*height*4;
    if(residentBytes+bytes>maxBytes){notice="Picture memory limit reached. Remove some wall pictures first.";return {};}
    SDL_Surface *png=SDL_LoadPNG(path.c_str());
    SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;SDL_DestroySurface(png);
    if(!rgba){notice=std::string("Cannot load PNG: ")+SDL_GetError();return {};}
    auto asset=std::make_shared<Asset>();asset->width=rgba->w;asset->height=rgba->h;asset->path=path;
    for(int y=0;y<rgba->h;++y)for(int x=0;x<rgba->w;++x)
        if(((const unsigned char*)rgba->pixels)[y*rgba->pitch+x*4+3]<255)++asset->transparent;
    asset->texture=gpuCreateTexture(GpuFormat::RGBA8,rgba->w,rgba->h,rgba->pixels,rgba->pitch);SDL_DestroySurface(rgba);
    if(!asset->texture){notice="Could not upload PNG to the graphics card.";return {};}
    asset->bytes=bytes;residentBytes+=bytes;cache[path]=asset;return asset;
}
void chosen(void *,const char *const *files,int){
    if(!files||!files[0])return;
    std::lock_guard<std::mutex> guard(loadMutex);if(closing)return;
    pendingFiles.clear();for(int i=0;files[i]&&i<(int)maxPictures;++i)pendingFiles.emplace_back(files[i]);replacePreview=true;
}
}
void pictureWallChoose(){static const SDL_DialogFileFilter filter{"PNG pictures","png"};SDL_ShowOpenFileDialog(chosen,nullptr,SDL_GetKeyboardFocus(),&filter,1,nullptr,true);}
void pictureWallLoad(const char *path){const char *files[]={path,nullptr};chosen(nullptr,files,0);}
void pictureWallPump(){
    std::string path;
    {std::lock_guard<std::mutex> guard(loadMutex);
        if(replacePreview){preview.reset();full=false;resetTaps();replacePreview=false;}
        if(!preview&&!pendingFiles.empty()){path=std::move(pendingFiles.front());pendingFiles.pop_front();}
    }
    if(!path.empty())if(auto asset=loadPng(path)){
        preview=asset;notice="PNG ready: "+path.substr(path.find_last_of("/\\")+1)+". Tap Use three times at a wall to place it.";
        if(videoPlayer::visible&&!videoPlayer::onWall){videoPlayer::visible=0;videoPlayer::fullscreen=0;}
    }
    updateTaps(SDL_GetTicks());
}
void pictureWallCancelPreview(){preview.reset();full=false;resetTaps();std::lock_guard<std::mutex> guard(loadMutex);pendingFiles.clear();replacePreview=false;}
void pictureWallRemoveTarget(){int index=aimedPicture();if(index>=0){pictures.erase(pictures.begin()+index);notice="Picture removed.";}else notice="Look at a wall picture first.";resetTaps();}
void pictureWallClear(){pictures.clear();pictureWallDraws.clear();resetTaps();notice="Wall pictures cleared.";}
void pictureWallShutdown(){pictureWallCancelPreview();pictureWallClear();cache.clear();std::lock_guard<std::mutex> guard(loadMutex);closing=true;}
std::string pictureWallStatus(){return notice+" Placed: "+std::to_string(pictures.size())+" / 64.";}
GpuTextureRef pictureWallPreview(int &width,int &height,bool &fullscreen){width=preview?preview->width:0;height=preview?preview->height:0;fullscreen=full;return preview?preview->texture:GpuTextureRef{};}
void pictureWallBuild(const Uniforms &camera){
    static bool checked=false;
    if(!checked&&preview&&M_CheckParm((char*)"-renderpicturetest")){
        checked=true;auto asset=preview;
        if(!asset->transparent||asset->transparent>=size_t(asset->width)*asset->height)I_Error((char*)"PNG check: expected a picture with transparent and opaque pixels");
        uint64_t time=SDL_GetTicks();resetTaps();
        for(int i=0;i<3;++i)useTap(time+i*100);updateTaps(time+601);
        if(pictures.size()!=1||preview)I_Error((char*)"PNG check: three Use presses did not place the first picture");
        preview=asset;
        for(int i=0;i<3;++i)useTap(time+1000+i*100);updateTaps(time+1601);
        if(pictures.size()!=2||preview)I_Error((char*)"PNG check: placing another picture removed the first");
        WallSpan span;if(!wallSpan(lines[pictures[0].mount.line],pictures[0].mount.side,pictures[0].mount.section,span))I_Error((char*)"PNG check: missing wall");
        float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);
        pictures[0].mount.along=length*.25f;pictures[1].mount.along=length*.75f;
        auto &card=pictures[0].mount;Uniforms aim=camera;
        float tx=(span.b.x-span.a.x)/length,ty=(span.b.y-span.a.y)/length;
        float dx=span.a.x+tx*card.along-camera.eye[0],dy=span.a.y+ty*card.along-camera.eye[1],dz=span.bottom+card.z-camera.eye[2];
        float distance=std::sqrt(dx*dx+dy*dy+dz*dz);
        aim.forward[0]=dx/distance;aim.forward[1]=dy/distance;aim.forward[2]=dz/distance;
        videoWallBuild(aim,0);float width=card.width;
        if(!wallCardScroll(card,-2)||card.width>=width)I_Error((char*)"PNG check: picture did not shrink");
        float small=card.width;
        if(!wallCardScroll(card,2)||card.width<=small)I_Error((char*)"PNG check: picture did not enlarge");
        videoWallBuild(camera,0);
        fprintf(stderr,"PNG wall check: two independent pictures, %dx%d, %zu transparent pixels, resize passed.\n",asset->width,asset->height,asset->transparent);
    }
    pictureWallDraws.clear();
    for(auto it=pictures.begin();it!=pictures.end();){
        PictureWallDraw draw;draw.texture=it->asset->texture;
        if(!wallCardBuild(camera,float(it->asset->width)/it->asset->height,it->mount,draw.vertices)){it=pictures.erase(it);continue;}
        if(!draw.vertices.empty())pictureWallDraws.push_back(std::move(draw));++it;
    }
}
}
extern "C" int I_VideoUseTap(uint64_t now){int result=doom3d::useTap(now);return result<0?videoPlayer::useTap(now):result;}
extern "C" int I_VideoFullscreen(void){return videoPlayer::fullscreen||doom3d::full;}
extern "C" void I_VideoResetUseTaps(void){videoPlayer::resetUseTaps();doom3d::resetTaps();}
extern "C" int I_VideoWallScroll(float steps){int index=doom3d::aimedPicture();if(index>=0)return doom3d::wallCardScroll(doom3d::pictures[index].mount,steps);return doom3d::videoWallScroll(steps);}
