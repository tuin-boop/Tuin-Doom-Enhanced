/* Blood splats on floors, walls and ceilings from hits, and pools under corpses. */
#include "internal.h"
#include "blood_tint.h"
#include "../../linuxdoom-1.10/blood_translation.h"
#include <memory>
#include "../../linuxdoom-1.10/p_rewind.h"
#include "../../assets/doomretro-blood/images.h"
#include "../../assets/doomretro-blood/translations.h"
extern "C" int prndindex;
#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestNativeBloodDropCount();
#endif

namespace doom3d {
// Blood: decals drawn in the world pass and lit like the surface under them.
// Their artwork is generated per WAD from the BLUD sprite's own palette
// indices, ordered dark to bright by how often each is used: one pool shape,
// four splat shapes, three specks, a drip run and a smear.
int bloodSourceTint=0;
int monsterBloodTint(const mobj_t *thing) {
    if(!thing)return 0;
    return thing->type==MT_HEAD||(settings.bloodStyle==1&&thing->type==MT_MISC61)?1:(thing->type==MT_BRUISER||thing->type==MT_KNIGHT)?2:0;
}
static byte bloodTintIndex(byte index,int tint) {
    if(settings.bloodStyle==1)return tint==1?retroCRBLUE[index]:tint==2?retroCRGREEN[index]:retroCRRED[index];
    if(!tint)return index;
    const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    return DoomBloodTranslation(pal,tint)[index];
}
constexpr int bloodKeyBase=-0x40000000; // Image keys clear of walls and lumps.
constexpr int bloodPool=0,bloodSplats=4,bloodSpeckFirst=1+bloodSplats,bloodSpecks=3,bloodDrip=bloodSpeckFirst+bloodSpecks,bloodSmear=bloodDrip+1;
static std::vector<byte> bloodShades;static bool bloodShadesLoaded=false;
const std::vector<byte> &bloodPalette() {
    if(bloodShadesLoaded)return bloodShades;
    bloodShadesLoaded=true;
    int sprite=Game_Sprite(GAME_SPRITE_BLOOD);
    if(sprite<0||sprite>=numsprites)return bloodShades;
    const byte *palette=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    std::vector<std::pair<float,byte>> pixels;
    const auto &blood=sprites[sprite];
    for(int frame=0;frame<blood.numframes;++frame) {
        const Image &image=lumpImage(firstspritelump+blood.spriteframes[frame].lump[0],false);
        for(size_t i=0;i+1<image.pixels.size();i+=2) if(image.pixels[i+1]) {
            const byte *rgb=palette+image.pixels[i]*3;
            pixels.push_back({0.299f*rgb[0]+0.587f*rgb[1]+0.114f*rgb[2],image.pixels[i]});
        }
    }
    std::sort(pixels.begin(),pixels.end());
    for(const auto &pixel:pixels)bloodShades.push_back(pixel.second);
    return bloodShades;
}
bool bloodOn() {return settings.blood&&gamestate==GS_LEVEL&&!floors.empty()&&!bloodPalette().empty();}
static byte bloodIndex(float shade) {
    const auto &shades=bloodPalette();
    return shades[std::clamp((int)std::lround(std::clamp(shade,0.0f,1.0f)*(shades.size()-1)),0,(int)shades.size()-1)];
}
std::array<float,3> bloodColor(float shade) {
    if(bloodPalette().empty())return {0.5f,0,0};
    const byte *rgb=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE)+bloodTintIndex(settings.bloodStyle==1?186:bloodIndex(shade),bloodSourceTint)*3;
    return {rgb[0]/255.0f,rgb[1]/255.0f,rgb[2]/255.0f};
}
Image &bloodSpriteImage(int lump,int tint,int &key) {
    key=-1-lump;
    if(!tint)return lumpImage(lump,false);
    key=(settings.bloodStyle==1?-16000000:-15000000)-lump*3-std::clamp(tint,1,2);
    auto found=images.find(key);if(found!=images.end())return found->second;
    const auto &source=lumpImage(lump,false);auto pixels=source.pixels;
    for(size_t i=0;i<pixels.size();i+=2)pixels[i]=bloodTintIndex(pixels[i],tint);
    return images.emplace(key,upload(source.width,source.height,pixels.data(),source.left,source.top)).first->second;
}
Image &bloodVoxelImage(const Image &source,int sourceKey,int tint,int &key,const std::vector<byte> &texels){
    static std::map<std::array<int,3>,int> keys;static int next=-70000000;
    auto &cached=keys[{sourceKey,std::clamp(tint,1,2),settings.bloodStyle}];
    if(!cached)cached=next--;key=cached;
    auto found=images.find(key);if(found!=images.end())return found->second;
    auto pixels=source.pixels;std::vector<byte> normals(pixels.size());
    const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
    for(size_t i=0;i<pixels.size();i+=2){
        const byte original=pixels[i];pixels[i]=bloodTintIndex(original,tint);
        // External voxel palettes include shades outside Retro's red ramp.
        // Extend its tint to those shades instead of leaving red/brown flecks.
        if(settings.bloodStyle==1&&pixels[i]==original)pixels[i]=DoomBloodTranslation(pal,tint)[original];
        normals[i]=normals[i+1]=texels[i+1]?255:128;
    }
    return images.emplace(key,upload(source.width,source.height,pixels.data(),source.left,source.top,nullptr,normals.data())).first->second;
}
static Image &bloodImage(int variant) {
    int key=bloodKeyBase+variant;
    auto found=images.find(key);if(found!=images.end())return found->second;
    int tint=variant/32;variant%=32;
    if(variant>=12&&variant<24){
        const auto &asset=retroBloodAssets[variant-12];
        SDL_Surface *png=SDL_LoadPNG_IO(SDL_IOFromConstMem(asset.data,asset.size),true);
        SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;SDL_DestroySurface(png);
        if(rgba){
            std::vector<byte> mask(size_t(rgba->w)*rgba->h*2);
            for(int y=0;y<rgba->h;++y)for(int x=0;x<rgba->w;++x){size_t at=(size_t(y)*rgba->w+x)*2;mask[at]=bloodTintIndex(186,tint);mask[at+1]=((byte*)rgba->pixels)[y*rgba->pitch+x*4+3];}
            Image image=upload(rgba->w,rgba->h,mask.data());SDL_DestroySurface(rgba);
            return images.emplace(key,std::move(image)).first->second;
        }
    }
    uint32_t seed=hash32(variant*7919u+17u);
    int width=variant==bloodPool?64:variant==bloodDrip?3:variant==bloodSmear?32:variant>=bloodSpeckFirst?8:32;
    int height=variant==bloodDrip?40:variant==bloodSmear?16:width;
    std::vector<byte> pixels((size_t)width*height*2,0);
    auto put=[&](int x,int y,float shade) {
        if(x<0||y<0||x>=width||y>=height)return;
        size_t i=((size_t)y*width+x)*2;
        pixels[i]=bloodTintIndex(bloodIndex(shade),tint);pixels[i+1]=255;
    };
    if(variant==bloodDrip) {
        // A run one texel wide down to a bead three wide: drawn from the
        // bottom up as it grows, so the bead leads.
        for(int y=0;y<height-4;++y)put(1,y,0.22f+0.12f*valueNoise(0,(float)y,3,seed));
        for(int y=height-4;y<height;++y)for(int x=0;x<3;++x)
            if(x==1||(y>height-4&&y<height-1))put(x,y,x==1&&y==height-3?0.6f:0.4f);
    } else if(variant==bloodSmear) {
        // Dragged blood: thick where the body was, thinning to streaks
        // along the drag, broken where the streaks run dry.
        float middle=height*0.5f;
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            float along=(x+0.5f)/width,reach=middle*(0.95f-0.6f*along)*(0.85f+0.3f*valueNoise((float)x,0,6,seed));
            float d=std::abs(y+0.5f-middle);
            if(d>=reach)continue;
            float streak=valueNoise((float)x*0.15f,(float)y,1.5f,seed^3u);
            if(streak<0.2f+0.55f*along*d/reach)continue;
            put(x,y,0.12f+0.35f*streak*(1-0.5f*along));
        }
    } else if(variant>=bloodSpeckFirst) {
        // A drop's splat at one texel a unit: a blob and a stray texel or two.
        float center=width*0.5f,radius=1.6f+0.6f*(variant-bloodSpeckFirst)+0.4f*hashUnit(0,0,seed);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            float d=std::hypot(x+0.5f-center,y+0.5f-center)+(hashUnit(x,y,seed)-0.5f)*0.9f;
            if(d<radius)put(x,y,0.3f+0.3f*(1-d/radius));
        }
        for(int n=int(hash32(seed)%3);n>0;--n) {
            float a=hashUnit(n,1,seed)*2*doomPi,r=radius+1+hashUnit(n,2,seed);
            put((int)(center+std::cos(a)*r),(int)(center+std::sin(a)*r),0.35f);
        }
    } else {
        bool pool=variant==bloodPool;
        int size=width;float center=size*0.5f;
        float phase[3];for(int i=0;i<3;++i)phase[i]=hashUnit(i,variant,seed)*2*doomPi;
        for(int y=0;y<size;++y)for(int x=0;x<size;++x) {
            float dx=x+0.5f-center,dy=y+0.5f-center,d=std::hypot(dx,dy),a=std::atan2(dy,dx);
            float edge=pool?size*0.40f*(0.82f+0.10f*std::sin(2*a+phase[0])+0.06f*std::sin(5*a+phase[1])+0.04f*std::sin(9*a+phase[2]))
                           :size*0.30f*(0.70f+0.22f*std::sin(3*a+phase[0])+0.12f*std::sin(7*a+phase[1]));
            edge+=(valueNoise((float)x,(float)y,4,seed)-0.5f)*size*0.08f;
            if(d>=edge)continue;
            float rim=1-d/edge;
            put(x,y,pool?0.12f+0.30f*valueNoise((float)x,(float)y,6,seed^1u)+0.12f*(1-rim)
                        :0.25f+0.45f*std::pow(rim,0.6f)+0.2f*(valueNoise((float)x,(float)y,3,seed^2u)-0.5f));
        }
        // Droplets thrown past the edge.
        int drops=pool?3:6+int(hash32(seed)%5);
        for(int n=0;n<drops;++n) {
            float a=hashUnit(n,1,seed)*2*doomPi,reach=size*(pool?0.42f:0.30f+0.17f*hashUnit(n,2,seed));
            float radius=pool?1.5f+hashUnit(n,3,seed)*1.5f:0.8f+hashUnit(n,3,seed)*1.4f,shade=0.35f+0.25f*hashUnit(n,4,seed);
            float px=center+std::cos(a)*reach,py=center+std::sin(a)*reach;
            for(int y=(int)(py-radius);y<=(int)(py+radius)+1;++y)for(int x=(int)(px-radius);x<=(int)(px+radius)+1;++x)
                if(std::hypot(x+0.5f-px,y+0.5f-py)<radius)put(x,y,pool?shade*0.6f:shade);
        }
    }
    return images.emplace(key,upload(width,height,pixels.data())).first->second;
}
static int variantOf(int kind) {
    if(settings.bloodStyle==1)return 12+int(randomRange(0,12))%12;
    int pick=int(randomRange(0,4));
    return kind==BLOOD_SPECK?bloodSpeckFirst+pick%bloodSpecks:kind==BLOOD_SMEAR?bloodSmear:1+pick%bloodSplats;
}
struct BloodFloor { float x,y,born,size,angle,stretch;int sector,variant;bool flip,ceiling; };

struct BloodPool { float x,y,born,size,angle;int sector,tint; };
static std::vector<BloodFloor> bloodFloors;static std::vector<BloodWall> bloodWalls;static std::vector<BloodPool> bloodPools;
static std::unordered_map<const mobj_t*,bool> pooledCorpses;
// Settled floor marks do not change every tick. Keep immutable 256-mark
// chunks across rewind frames, copying only chunks whose contents changed.
// Account shared storage once, including chunks still held after old frames expire.
struct BloodFloorChunk {
    std::vector<BloodFloor> marks;
    size_t bytes;
    BloodFloorChunk(const BloodFloor *begin,size_t count):marks(begin,begin+count),bytes(sizeof(BloodFloorChunk)+marks.capacity()*sizeof(BloodFloor)){P_RewindSharedBytes(bytes,1);}
    ~BloodFloorChunk(){P_RewindSharedBytes(bytes,0);}
};
using BloodFloorHistory=std::vector<std::shared_ptr<const BloodFloorChunk>>;
static BloodFloorHistory bloodFloorHistory;
static size_t bloodFloorHead;
static unsigned bloodLevelSerial;
static int bloodStyleCache=-1;
constexpr size_t maxFloorBlood=320,maxWallBlood=160;
static void checkBloodLevel() {
    if(bloodLevelSerial==r_levelserial&&bloodStyleCache==settings.bloodStyle)return;
    bloodStyleCache=settings.bloodStyle;
    bloodFloors.clear();bloodFloorHead=0;bloodFloorHistory.clear();bloodWalls.clear();bloodPools.clear();pooledCorpses.clear();bloodLevelSerial=r_levelserial;
}
void bloodFloorSplat(float x,float y,int sector,float size,float angle,float stretch,bool ceiling,float born,int kind) {
    if(!bloodOn()||sector<0||sector>=numsectors)return;
    checkBloodLevel();
    int variant=variantOf(kind)+32*bloodSourceTint;
    if(settings.bloodStyle==1){
        if(ceiling||sectors[sector].floorpic==skyflatnum||(size_t(sector)<sectorMist.size()&&sectorMist[sector].liquid))return;
        size=float(bloodImage(variant).height);stretch=1;
    }
    size_t limit=settings.bloodStyle==1?131072:maxFloorBlood;
    BloodFloor mark={x,y,born,size,angle,std::max(1.0f,stretch),sector,variant,settings.bloodStyle!=1&&kind!=BLOOD_SMEAR&&randomRange(0,1)<0.5f,ceiling};
    if(settings.bloodStyle==1&&bloodFloors.size()==limit){
        bloodFloors[bloodFloorHead]=mark;bloodFloorHead=(bloodFloorHead+1)%limit;return;
    }
    bloodFloorHead=0;
    if(bloodFloors.size()>=limit)bloodFloors.erase(bloodFloors.begin());
    bloodFloors.push_back(mark);
}
#include "doomretro_blood.inc"
void bloodWallSplat(const WallHit &hit,float x,float y,float z,float size,float stretch,float born,int kind,bool drips) {
    if(!bloodOn())return;
    checkBloodLevel();
    WallSpan span;if(!wallSpan(lines[hit.line],hit.side,hit.section,span))return;
    float ex=span.b.x-span.a.x,ey=span.b.y-span.a.y,len=std::hypot(ex,ey);if(len<1)return;
    if(z<span.bottom||z>span.top)return;
    float along=std::clamp(((x-span.a.x)*ex+(y-span.a.y)*ey)/len,0.0f,len);
    if(bloodWalls.size()>=maxWallBlood)bloodWalls.erase(bloodWalls.begin());
    // Retro's tiny BLD2 floor masks include filled rectangles. Walls need
    // the irregular, transparent splatter art at a consistent aspect ratio.
    bool retro=settings.bloodStyle==1;
    int mask=retro?1+retroRandom(0,bloodSplats-1):variantOf(kind);
    if(retro){size*=1.45f;stretch=randomRange(.81f,1.22f);}
    BloodWall wall={hit.line,hit.side,hit.section,along,z-span.anchor,born,size,retro?stretch:std::max(1.0f,stretch),mask+32*bloodSourceTint,randomRange(0,1)<0.5f,0,{},{}};
    // Runs from a heavy splat: one or two, down from its lower half.
    if(retro&&drips){
        wall.drips=1+(size>12&&randomRange(0,1)<.32f);
        for(int n=0;n<wall.drips;++n){
            wall.dripU[n]=(n-(wall.drips-1)*.5f+randomRange(-.22f,.22f))*size*stretch*.11f;
            wall.dripLength[n]=size*randomRange(.37f,1.05f);
        }
    }else if(drips) {
        wall.drips=1+(randomRange(0,1)<0.4f);
        for(int n=0;n<wall.drips;++n) {wall.dripU[n]=randomRange(-0.3f,0.3f)*size;wall.dripLength[n]=randomRange(8,26);}
    }
    bloodWalls.push_back(wall);
}
// Hitscan blood without the spray: splats land on the floor a little past
// the hit after their fall, and with harder hits on a wall close behind.
static void placeSplats(float x,float y,float z,float dx,float dy,int damage) {
    float now=gameSeconds();
    int count=1+(randomRange(0,30)<damage);
    for(int i=0;i<count;++i) {
        float reach=randomRange(4,36),side=randomRange(-10,10);
        float px=x+dx*reach-dy*side,py=y+dy*reach+dx*side,sx=px-x,sy=py-y,span=std::hypot(sx,sy);
        WallHit wall;
        if(span>0.5f&&firstSolidWall(x,y,z,sx/span,sy/span,0,span,wall))continue;
        const sector_t *sector=R_PointInSubsector((fixed_t)(px*FRACUNIT),(fixed_t)(py*FRACUNIT))->sector;
        float drop=z-floorZ(sector);
        if(sector->floorpic==skyflatnum||drop<0||drop>160)continue;
        float fall=(70+std::sqrt(4900+2450*drop))/1225; // Doom gravity after the 2 unit/tic hop.
        bloodFloorSplat(px,py,int(sector-sectors),randomRange(14,24)*(damage>=15?1.25f:1.0f),randomRange(0,2*doomPi),1,false,now+fall,BLOOD_SPLAT);
    }
    if(randomRange(0,1)>=std::min(0.75f,damage/16.0f))return;
    float sz=z+randomRange(-10,6);
    WallHit hit;
    if(!firstSolidWall(x,y,sz,dx,dy,0,96,hit))return;
    bloodWallSplat(hit,x+dx*hit.t,y+dy*hit.t,sz,randomRange(16,26),1,now+hit.t/400,BLOOD_SPLAT,false);
}
void bloodHit(mobj_t *target,mobj_t *shooter,fixed_t fx,fixed_t fy,fixed_t fz,fixed_t fdx,fixed_t fdy,fixed_t slope,int damage) {
    BloodSourceScope bloodSource(target);
    shotThrough(target,fx,fy,fz,fdx,fdy,damage);
    bodyHit(target,fx,fy,fz,fdx,fdy,damage);
    if(!bloodOn())return;
    checkBloodLevel();
    float x=units(fx),y=units(fy),z=units(fz),dx=units(fdx),dy=units(fdy),length=std::hypot(dx,dy);
    if(length<0.001f)return;
    dx/=length;dy/=length;
    if(settings.bloodStyle==1){retroShotHit(target,x,y,z,dx,dy,units(slope),damage);return;}
    if(settings.bloodSpray)sprayHit(target,x,y,z,dx,dy,units(slope),damage);
    else placeSplats(x,y,z,dx,dy,damage);
}
// A rotated rectangle of blood clipped to its sector's floor (or ceiling)
// polygons: size across, stretched along angle.
bool retroBloodBinding(int key,SurfaceBinding &binding){
    int packed=key-bloodKeyBase-128;
    if(packed<0||packed/128>=numflats)return false;
    int variant=packed%128;
    if(variant%32<12||variant%32>=24||variant/32>2)return false;
    binding={variant<32?&floorSplashMask(variant):&bloodImage(variant),&lumpImage(firstflat+flattranslation[packed/128],true),0};
    return true;
}
static float retroSplatDrawHeight(const Uniforms &camera,float x,float y,float top,float height){
    float depth=(x-camera.eye[0])*camera.forward[0]+(y-camera.eye[1])*camera.forward[1]+(top-camera.eye[2])*camera.forward[2];
    float focal=std::max(1.f,std::abs(camera.projection[1])*100.f);
    // Doom Retro's inclusive column endpoints retain at least one source
    // pixel. Preserve those raster steps instead of shrinking to a hairline.
    float pixelWorld=std::max(.001f,depth)/focal;
    return (std::floor(height/pixelWorld)+1)*pixelWorld;
}
static int retroSplatColor(const Uniforms &camera,const sector_t &sector,float x,float y,int tint){
    // Doom Retro uses 128 light levels / 384 scale slots, not vanilla's
    // 16 / 48. Reusing the vanilla table turned distant red into brown.
    float depth=std::max(1.f,(x-camera.eye[0])*-camera.right[1]+(y-camera.eye[1])*camera.right[0]);
    float focal=std::abs(camera.projection[1])*std::max(1.f,camera.fx2[0])*100.f;
    int light=std::clamp(((sector.lightlevel-2)>>1)+players[displayplayer].extralight*2,0,127);
    int start=((128-2-light)*2)*32/128;
    int scale=std::clamp(int(16*focal/depth),0,383);
    int level=std::clamp(start-scale/2,0,31);
    return colormaps[level*256+bloodTintIndex(186,tint)];
}
static std::array<Point,4> retroSplatCorners(const Uniforms &camera,float x,float y,float floor,float width,float height){
    float z=floor+std::min(decalLift(x,y,camera),std::max(.001f,(camera.eye[2]-floor)*.1f));
    float top=floor+std::min(1.f,std::max(.001f,(camera.eye[2]-floor)*.5f));
    float drawHeight=retroSplatDrawHeight(camera,x,y,top,height);
    auto corner=[&](float u,float v){
        float sx=x+camera.right[0]*(u-width*.5f)-camera.up[0]*v;
        float sy=y+camera.right[1]*(u-width*.5f)-camera.up[1]*v;
        float sz=top-camera.up[2]*v;
        float t=(z-camera.eye[2])/(sz-camera.eye[2]);
        return Point{camera.eye[0]+(sx-camera.eye[0])*t,camera.eye[1]+(sy-camera.eye[1])*t};
    };
    // Face the full camera, including look pitch, before projecting onto
    // the floor. A yaw-only billboard collapses when looking down.
    return {corner(0,drawHeight),corner(width,drawHeight),corner(width,0),corner(0,0)};
}
// Reject only when every corner lies outside the same camera plane.
// This includes steep look angles and close-up splats crossing the near plane.
static bool bloodQuadVisible(const std::array<Point,4> &square,float z,const Uniforms &camera){
    unsigned outside=31;
    for(Point p:square){
        float x=p.x-camera.eye[0],y=p.y-camera.eye[1],h=z-camera.eye[2];
        float depth=x*camera.forward[0]+y*camera.forward[1]+h*camera.forward[2];
        float across=(x*camera.right[0]+y*camera.right[1]+h*camera.right[2])*camera.projection[0];
        float up=(x*camera.up[0]+y*camera.up[1]+h*camera.up[2])*camera.projection[1];
        outside&=(depth<-.01f?1u:0u)|(across>depth+.01f?2u:0u)|(across< -depth-.01f?4u:0u)
                 |(up>depth+.01f?8u:0u)|(up< -depth-.01f?16u:0u);
    }
    return outside==0;
}
// Match clip()'s arithmetic and edge tolerance without allocating four
// temporary vectors for every tiny splat. Large custom-map cells fall back.
template<class Emit> static void clippedBloodFloor(int leaf,const std::array<Point,4> &square,Emit emit){
    const auto &floor=floors[leaf];
    if(floor.size()>56){
        auto polygon=floor;
        for(int edge=0;edge<4&&!polygon.empty();++edge){Point a=square[edge],b=square[(edge+1)%4];polygon=clip(polygon,a,{b.x-a.x,b.y-a.y},false);}
        emit(polygon.data(),polygon.size());return;
    }
    std::array<Point,64> buffers[2];size_t count=floor.size();std::copy(floor.begin(),floor.end(),buffers[0].begin());
    for(int edge=0;edge<4&&count;++edge){
        const auto &input=buffers[edge%2];auto &output=buffers[(edge+1)%2];size_t next=0;
        Point origin=square[edge],end=square[(edge+1)%4],direction={end.x-origin.x,end.y-origin.y};
        auto distance=[&](Point p){return double(direction.x)*(p.y-origin.y)-double(direction.y)*(p.x-origin.x);};
        Point a=input[count-1];double da=distance(a);
        for(size_t n=0;n<count;++n){Point b=input[n];double db=distance(b);
            if((da>=-.01)!=(db>=-.01)){double t=da/(da-db);output[next++]={float(a.x+(b.x-a.x)*t),float(a.y+(b.y-a.y)*t)};}
            if(db>=-.01)output[next++]=b;a=b;da=db;
        }
        count=next;
    }
    emit(buffers[0].data(),count); // four passes finish in buffer zero
}
void retroBloodReflection(const Uniforms &camera){
    if(reflectionActive||settings.bloodStyle!=1||!settings.blood)return;
    checkBloodLevel();
    float now=gameSeconds(),nearest=320;
    // Search recent marks only, even when the persistent ring is full.
    size_t count=bloodFloors.size();
    for(size_t n=0;n<std::min(count,size_t(1024));++n){
        const auto &d=bloodFloors[(bloodFloorHead+count-1-n)%count];
        if(now-d.born>=60||d.born>now)continue;
        float dx=d.x-camera.eye[0],dy=d.y-camera.eye[1],z=floorZ(&sectors[d.sector]);
        if(z>=camera.eye[2]||dx*camera.forward[0]+dy*camera.forward[1]<-12)continue;
        float dist=std::hypot(dx,dy);
        if(dist<nearest){nearest=dist;reflectionPlane=z;reflectionActive=true;}
    }
}
static void flatRetroBlood(int variant,int sectorIndex,float x,float y,const Uniforms &camera,float wet=0){
    const sector_t &sector=sectors[sectorIndex];const Image &image=bloodImage(variant);
    float floor=floorZ(&sector);if(camera.eye[2]<=floor+.002f)return;
    // Keep red puddles fixed on the floor, including when looking straight down.
    bool puddle=variant<32;
    float radius=2.5f+.78f*image.width;
    std::array<Point,4> square;
    if(puddle)square={Point{x-radius,y-radius},Point{x+radius,y-radius},Point{x+radius,y+radius},Point{x-radius,y+radius}};
    else square=retroSplatCorners(camera,x,y,floor,float(image.width),float(image.height));
    float lift=std::min(decalLift(x,y,camera),std::max(.001f,(camera.eye[2]-floor)*.1f)),z=floor+lift;
    if(!bloodQuadVisible(square,z,camera))return;
    float minx=square[0].x,maxx=minx,miny=square[0].y,maxy=miny;
    for(Point p:square){minx=std::min(minx,p.x);maxx=std::max(maxx,p.x);miny=std::min(miny,p.y);maxy=std::max(maxy,p.y);}
    int color=retroSplatColor(camera,sector,x,y,variant/32);
    int key=bloodKeyBase+128+sector.floorpic*128+variant;
    const Image &mask=puddle?floorSplashMask(variant):image;
    if(!images.count(key))images.emplace(key,mask);
    auto &out=batches[key];
    // Invert the eye-ray projection to recover the original sprite UVs
    // for vertices introduced by clipping at a sector edge.
    float top=floor+std::min(1.f,std::max(.001f,(camera.eye[2]-floor)*.5f));
    float drawHeight=retroSplatDrawHeight(camera,x,y,top,float(image.height));
    float light=lighting(&sector);
    float origin=(x-camera.eye[0])*camera.forward[0]+(y-camera.eye[1])*camera.forward[1]+(top-camera.eye[2])*camera.forward[2];
    for(int leaf:sectorFloors[sectorIndex]) {
        if(!roomVisibility.leaf.empty()&&!roomVisibility.leaf[leaf])continue;
        const auto &b=floorBounds[leaf];if(b[2]<minx||b[0]>maxx||b[3]<miny||b[1]>maxy)continue;
        auto vertex=[&](Point p){
            float u,v;
            if(puddle){
                u=(.5f+(p.x-x)/ (2*radius))*mask.width;
                v=(.5f-(p.y-y)/ (2*radius))*mask.height;
            }else{
                float px=p.x-camera.eye[0],py=p.y-camera.eye[1],pz=z-camera.eye[2];
                float den=px*camera.forward[0]+py*camera.forward[1]+pz*camera.forward[2];
                float t=std::abs(den)>.0001f?origin/den:1;
                float sx=camera.eye[0]+px*t-x,sy=camera.eye[1]+py*t-y,sz=camera.eye[2]+pz*t-top;
                u=sx*camera.right[0]+sy*camera.right[1]+sz*camera.right[2]+image.width*.5f;
                v=-(sx*camera.up[0]+sy*camera.up[1]+sz*camera.up[2])*image.height/drawHeight;
            }
            Vertex result={p.x,p.y,z,u,v,light,MODE_BLOOD|MODE_SPRITE|MODE_RELIT|sectorMode(&sector)};
            if(wet>0&&reflectionActive&&std::abs(floor-reflectionPlane)<.5f){
                result.mode|=MODE_MIRROR_FLOOR;
            }
            result.red=wet;result.sunU=-3;result.sunV=.5f;result.statics=unsigned(color)|(unsigned(variant/32)<<8);return result;
        };
        clippedBloodFloor(leaf,square,[&](const Point *polygon,size_t count){
            if(count<3)return;Vertex first=vertex(polygon[0]),previous=vertex(polygon[1]);
            for(size_t n=2;n<count;++n){Vertex next=vertex(polygon[n]);out.push_back(first);out.push_back(previous);out.push_back(next);previous=next;}
        });
    }
}
static void flatBlood(int variant,int sectorIndex,float cx,float cy,float size,float angle,float stretch,bool flip,bool ceiling,
                      float wet,float dark,float wash,const Uniforms &camera) {
    const sector_t &sector=sectors[sectorIndex];
    if((ceiling?sector.ceilingpic:sector.floorpic)==skyflatnum)return;
    if(settings.bloodStyle==1){flatRetroBlood(variant,sectorIndex,cx,cy,camera);return;}
    const Image &image=bloodImage(variant);
    float h=size*0.5f,w=h*stretch*image.width/std::max(1,image.height),c=std::cos(angle),s=std::sin(angle),reach=std::hypot(w,h);
    Point across={c,s},up={-s,c};
    auto corner=[&](float u,float v){return Point{cx+across.x*u+up.x*v,cy+across.y*u+up.y*v};};
    std::array<Point,4> square={corner(-w,-h),corner(w,-h),corner(w,h),corner(-w,h)};
    float lift=decalLift(cx,cy,camera),z=ceiling?ceilZ(&sector)-lift:floorZ(&sector)+lift,light=lighting(&sector);
    if(!bloodQuadVisible(square,z,camera))return;
    unsigned mode=MODE_BLOOD|sectorMode(&sector);
    auto &out=batches[bloodKeyBase+variant];
    for(int leaf:sectorFloors[sectorIndex]) {
        if(!roomVisibility.leaf.empty()&&!roomVisibility.leaf[leaf])continue;
        const auto &b=floorBounds[leaf];
        if(b[2]<cx-reach||b[0]>cx+reach||b[3]<cy-reach||b[1]>cy+reach)continue;
        auto vertex=[&](Point p) {
            float u=((p.x-cx)*across.x+(p.y-cy)*across.y+w)/(2*w),v=(h-((p.x-cx)*up.x+(p.y-cy)*up.y))/size;
            Vertex result={p.x,p.y,z,(flip?1-u:u)*image.width,v*image.height,light,mode,wet,dark,wash};
            return result;
        };
        clippedBloodFloor(leaf,square,[&](const Point *polygon,size_t count){
            if(count<3)return;Vertex first=vertex(polygon[0]),previous=vertex(polygon[1]);
            for(size_t n=2;n<count;++n){Vertex next=vertex(polygon[n]);out.push_back(first);out.push_back(previous);out.push_back(next);previous=next;}
        });
    }
}
// Wet blood steps from glossy to matte, darkening as it dries; values move
// in quarters and eighths at tic-rate ages, never smoothly.
static void bloodAge(float age,float wetFor,float dryOver,float &wet,float &dark) {
    float fresh=std::clamp(1-(age-wetFor)/dryOver,0.0f,1.0f);
    wet=settings.bloodShine?std::ceil(fresh*4)/4:0;
    dark=1-std::round((1-fresh)*0.28f*8)/8;
}
// Rained on (under the open sky, or on the floor a broken window lets the
// rain soak), blood never dries dark: it pales over 6 seconds, its red
// fading toward a dull grey in four steps (never brighter), on the floor
// spreading as it thins (spread: up to 1.6 times as big), then the rain
// takes it texel by texel, all gone 21 seconds after it was spilled. Not a
// simulation: exaggerated, so it shows. Returns what the shader reads
// (world.frag): the pale step (0-4) times two plus how much is washed away
// (in eighths, below 1); 2 or more with the wash at 1: gone.
static bool rainedOn(int sector,float x,float y) {
    if(!settings.weather||rainNow<=0.01f)return false;
    return sectors[sector].ceilingpic==skyflatnum||rainSoaked(sector,x,y);
}
static float rainWash(bool rained,float age,float &dark,float &spread) {
    spread=1;
    if(!rained)return 0;
    float pale=std::ceil(std::clamp(age/6,0.0f,1.0f)*4);
    dark=1;spread=1+0.15f*pale;
    float wash=std::clamp(std::floor((age-6)/15*8)/8,0.0f,1.0f);
    return wash>=1?-1:pale*2+wash;
}
void buildBlood(const Uniforms &camera) {
    if(!settings.blood||bloodPalette().empty())return;
    checkBloodLevel();
    float now=gameSeconds();
    // Pools: corpses that came to rest, once each, sized to the body.
    for(auto &entry:pooledCorpses)entry.second=false;
    for(int i=0;i<numsectors;++i)for(mobj_t *thing=sectors[i].thinglist;thing;thing=thing->snext) {
        bool retroDecoration=settings.bloodStyle==1&&((thing->type>=MT_MISC51&&thing->type<=MT_MISC75)||(thing->type>=MT_MISC78&&thing->type<=MT_MISC86));
        if((!(thing->flags&MF_CORPSE)&&!retroDecoration)||(thing->flags&MF_NOBLOOD))continue;
        auto seen=pooledCorpses.find(thing);
        if(seen!=pooledCorpses.end()) {seen->second=true;continue;}
        if(settings.bloodStyle==1){pooledCorpses[thing]=true;
            // Retro scatters pools around preplaced corpses; fresh kills bleed
            // through impact droplets and the shared 512-splat sliding budget.
            if(!(thing->info->flags&MF_SHOOTABLE))retroBloodKill(*thing);continue;}
        if(thing->z>thing->floorz||thing->momx||thing->momy||sectors[i].floorpic==skyflatnum)continue;
        pooledCorpses[thing]=true;
        if(bloodPools.size()>=64)bloodPools.erase(bloodPools.begin());
        bloodPools.push_back({units(thing->x),units(thing->y),now,std::clamp(units(thing->radius)*2.4f,28.0f,64.0f),randomRange(0,2*doomPi),i,monsterBloodTint(thing)});
    }
    for(auto it=pooledCorpses.begin();it!=pooledCorpses.end();) it=it->second?std::next(it):pooledCorpses.erase(it);
    for(const auto &pool:bloodPools) {
        if(roomVisibility.hidden(pool.sector))continue;
        float age=now-pool.born;
        // The pool spreads over four seconds in eight steps.
        float grow=0.3f+0.7f*std::min(1.0f,std::floor(age*2)/8);
        float wet,dark;bloodAge(age,4,6,wet,dark);
        float spread,wash=rainWash(rainedOn(pool.sector,pool.x,pool.y),age,dark,spread);
        if(wash<0)continue;
        flatBlood(bloodPool+32*pool.tint,pool.sector,pool.x,pool.y,pool.size*grow*spread,pool.angle,1,false,false,wet,dark,wash,camera);
    }
    if(settings.bloodStyle!=1)bloodFloors.erase(std::remove_if(bloodFloors.begin(),bloodFloors.end(),[&](const BloodFloor &d){return now-d.born>180;}),bloodFloors.end());
    // Bound overdraw in crowded gib piles. Keep the two newest marks per
    // tint and 8-unit floor cell, then draw survivors in original order.
    // The persistent ring and rewind history retain every mark.
    static std::vector<unsigned char> covered;
    const bool dense=settings.bloodStyle==1&&bloodFloors.size()>2;
    if(dense){
        struct Cell {int x,y,sector,tint,count;};
        static std::array<Cell,8192> cells;
        for(auto &cell:cells)cell.count=0;
        covered.assign(bloodFloors.size(),0);
        for(size_t n=bloodFloors.size();n-->0;){
            const auto &d=bloodFloors[(n+bloodFloorHead)%bloodFloors.size()];
            if(now<d.born)continue;
            int x=int(std::floor(d.x/8)),y=int(std::floor(d.y/8)),tint=d.variant/32;
            unsigned hash=x*73856093u ^ y*19349663u ^ d.sector*83492791u ^ tint*2654435761u;
            auto &cell=cells[hash&(cells.size()-1)];
            if(!cell.count||cell.x!=x||cell.y!=y||cell.sector!=d.sector||cell.tint!=tint)
                cell={x,y,d.sector,tint,1};
            else if(++cell.count>2)covered[n]=1;
        }
    }
    for(size_t n=0;n<bloodFloors.size();++n) {
        if(dense&&covered[n])continue;
        const auto &d=bloodFloors[bloodFloorHead?(n+bloodFloorHead)%bloodFloors.size():n];
        if(now<d.born||roomVisibility.hidden(d.sector))continue;
        if(d.ceiling?camera.eye[2]>ceilZ(&sectors[d.sector]):camera.eye[2]<floorZ(&sectors[d.sector]))continue; // Back of the flat.
        if(settings.bloodStyle==1){flatRetroBlood(d.variant,d.sector,d.x,d.y,camera,std::clamp((60-(now-d.born))/45,0.f,1.f));continue;}
        float wet,dark;bloodAge(now-d.born,0,3,wet,dark);
        float spread,wash=rainWash(!d.ceiling&&rainedOn(d.sector,d.x,d.y),now-d.born,dark,spread);
        if(wash<0)continue;
        flatBlood(d.variant,d.sector,d.x,d.y,d.size*spread,d.angle,d.stretch,d.flip,d.ceiling,d.ceiling?0:wet,dark,wash,camera);
    }
    // Retro wall splashes use the wet material while fresh.
    bloodWalls.erase(std::remove_if(bloodWalls.begin(),bloodWalls.end(),[&](const BloodWall &d){return now-d.born>180;}),bloodWalls.end());
    for(const auto &d:bloodWalls) {
        if(now<d.born||roomVisibility.hidden(int(sides[lines[d.line].sidenum[d.side]].sector-sectors)))continue;
        if(settings.bloodStyle==1&&d.variant<32){
            float age=now-d.born,dark=1,spread;
            auto front=sides[lines[d.line].sidenum[d.side]].sector;
            float wash=rainWash(settings.weather&&rainNow>.01f&&front->ceilingpic==skyflatnum,age,dark,spread);
            if(wash>=0)drawRedWallSplash(d,camera,wash);
            continue;
        }
        WallSpan span;if(!wallSpan(lines[d.line],d.side,d.section,span))continue;
        float ex=span.b.x-span.a.x,ey=span.b.y-span.a.y,len=std::hypot(ex,ey);
        if(len<1||ex*(camera.eye[1]-span.a.y)-ey*(camera.eye[0]-span.a.x)>0)continue; // Back of the wall.
        const Image &image=bloodImage(d.variant);
        float zc=span.anchor+d.dz,h=d.size*0.5f,hu=h*d.stretch*image.width/std::max(1,image.height);
        float u0=std::max(0.0f,d.along-hu),u1=std::min(len,d.along+hu),z0=std::max(span.bottom,zc-h),z1=std::min(span.top,zc+h);
        if(u1<=u0||z1<=z0)continue;
        float wet,dark;bloodAge(now-d.born,0,3,wet,dark);
        const line_t &line=lines[d.line];const sector_t *front=sides[line.sidenum[d.side]].sector;
        float spread,wash=rainWash(settings.weather&&rainNow>0.01f&&front->ceilingpic==skyflatnum,now-d.born,dark,spread);
        if(wash<0)continue;
        float light=lighting(front);
        if(std::abs(ey)<0.01f)light=std::max(0.1f,light-0.04f);
        if(std::abs(ex)<0.01f)light=std::min(1.0f,light+0.04f);
        float tx=ex/len,ty=ey/len,lift=decalLift(span.a.x+tx*d.along,span.a.y+ty*d.along,camera)+0.25f,nx=ty*lift,ny=-tx*lift;
        unsigned mode=MODE_BLOOD|sectorMode(front);
        auto vertex=[&](float u,float z,float s,float t) {
            Vertex v={span.a.x+tx*u+nx,span.a.y+ty*u+ny,z,s,t,light,mode,settings.bloodStyle==1?wet:0.f,dark,wash};
            bakeWallCoordinates(line,d.side,u,v);
            return v;
        };
        auto texU=[&](float u){float t=(u-(d.along-hu))/(2*hu);return (d.flip?1-t:t)*image.width;};
        auto texV=[&](float z){return ((zc+h)-z)/(2*h)*image.height;};
        quad(batches[bloodKeyBase+d.variant],vertex(u0,z1,texU(u0),texV(z1)),vertex(u1,z1,texU(u1),texV(z1)),
             vertex(u1,z0,texU(u1),texV(z0)),vertex(u0,z0,texU(u0),texV(z0)));
        if(settings.bloodStyle==1){
            // Sample the opaque heart of the same stain for each tapered
            // channel. Only the leading bead moves as the trail lengthens.
            auto &out=batches[bloodKeyBase+d.variant];
            for(int n=0;n<d.drips;++n){
                float age=now-d.born-.12f-n*.29f;
                if(age<=0)continue;
                float top=std::min(span.top,zc),t=std::min(1.f,age/(2.2f+n*.6f));
                float run=std::min(top-span.bottom,d.dripLength[n]*t*(2-t));
                if(run<.25f)continue;
                float phase=d.along*.93f+n*2.7f,base=d.along+d.dripU[n];
                float radius=std::clamp(d.size*.036f,.19f,.55f);
                auto section=[&](float down,float width){
                    float u=base+radius*.64f*(std::sin(phase+down*.55f)-std::sin(phase));
                    auto edge=[&](float sign){
                        Vertex q=vertex(std::clamp(u+width*sign,0.f,len),top-down,
                                        16+sign*1.6f,16+1.4f*std::sin(down*.7f));
                        q.x+=ty*.025f;q.y-=tx*.025f;
                        return q;
                    };
                    return std::array<Vertex,2>{edge(-1),edge(1)};
                };
                auto prev=section(0,radius*2);
                auto append=[&](float down,float width){
                    auto next=section(down,width);
                    quad(out,prev[0],prev[1],next[1],next[0]);prev=next;
                };
                float tip=std::min(run*.35f,radius*1.9f),neck=run-tip;
                for(float f=1;f<neck;f+=1)
                    append(f,radius*(.56f+.16f*std::sin(phase+f*.79f)+1.4f*std::exp(-f*.56f)));
                append(neck,radius*.62f);
                append(neck+tip*.48f,radius*1.1f);
                append(neck+tip*.82f,radius*.82f);
                append(run,radius*.12f);
            }
            continue;
        }
        // Drips run down from the splat's lower half over three seconds,
        // slowing, in four-tic steps: the bead leads, the run follows.
        const Image &drip=bloodImage(bloodDrip+(d.variant/32)*32);
        for(int n=0;n<d.drips;++n) {
            float age=std::floor((now-d.born-0.3f)*TICRATE/4)*4/TICRATE;
            if(age<=0)continue;
            float grow=std::min(1.0f,age/3),length=std::round(d.dripLength[n]*(1-(1-grow)*(1-grow))),u=d.along+d.dripU[n];
            float top=zc-h*0.35f,bottom=std::max(span.bottom,top-length);
            if(length<1||top<=bottom||u<0.5f||u>len-1.5f)continue;
            float shown=std::min((float)drip.height,top-bottom);
            quad(batches[bloodKeyBase+bloodDrip+(d.variant/32)*32],vertex(u,top,0,drip.height-shown),vertex(u+drip.width,top,(float)drip.width,drip.height-shown),
                 vertex(u+drip.width,bottom,(float)drip.width,(float)drip.height),vertex(u,bottom,0,(float)drip.height));
        }
    }
    buildSpray(camera);
    buildRetroBlood(camera);
}
void bloodShutdown() {
    bloodFloors.clear();bloodFloorHead=0;bloodFloorHistory.clear();bloodWalls.clear();bloodPools.clear();pooledCorpses.clear();bloodShades.clear();bloodShadesLoaded=false;
    sprayShutdown();
    retroBloodReset();
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestBloodStress(){
    const Settings saved=settings;
    const mobj_t &player=*players[displayplayer].mo;
    Uniforms camera{};camera.eye[0]=units(player.x);camera.eye[1]=units(player.y);camera.eye[2]=units(players[displayplayer].viewz);
    camera.projection[0]=1;camera.projection[1]=1.333333f;camera.fx2[0]=4;
    float a=player.angle*(2.0*doomPi/4294967296.0),fx=std::cos(a),fy=std::sin(a);
    for(int style:{0,1}){
        settings.blood=1;settings.bloodSpray=1;settings.bloodStyle=style;checkBloodLevel();retroBloodReset();
        bloodFloors.clear();bloodPools.clear();bloodWalls.clear();pooledCorpses.clear();impactRandom.seed(1993);
        int count=style?20000:320;
        for(int i=0;i<count;++i){
            float across=float(i%100)-50,forward=128+float((i/100)%100);
            float x=camera.eye[0]+fx*forward+fy*across,y=camera.eye[1]+fy*forward-fx*across;
            int sector=int(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector-sectors);
            bloodFloorSplat(x,y,sector,8,float(i%6),1,false,gameSeconds(),BLOOD_SPLAT);
        }
        for(int direction:{1,-1}){
            camera.right[0]=fy*direction;camera.right[1]=-fx*direction;
            camera.forward[0]=fx*direction;camera.forward[1]=fy*direction;camera.up[2]=1;
            batches.clear();buildBlood(camera); // warm textures and vector allocations
            uint64_t start=SDL_GetTicksNS();size_t vertices=0;
            for(int frame=0;frame<12;++frame){for(auto &entry:batches)entry.second.clear();buildBlood(camera);}
            double ms=(SDL_GetTicksNS()-start)/12e6;
            for(const auto &entry:batches)vertices+=entry.second.size();
            printf("BLOOD STRESS style=%s marks=%zu view=%s build_ms=%.3f vertices=%zu\n",style?"Retro":"Native",bloodFloors.size(),direction==1?"toward":"away",ms,vertices);fflush(stdout);
        }
        P_RewindClear();int oldTime=leveltime;int oldRewind=p_rewind;p_rewind=1;
        uint64_t start=SDL_GetTicksNS();
        for(int frame=0;frame<16;++frame){++leveltime;P_RewindCapture();}
        printf("BLOOD STRESS style=%s rewind_ms=%.3f history_bytes=%zu\n",style?"Retro":"Native",(SDL_GetTicksNS()-start)/16e6,P_RewindMemory());fflush(stdout);
        auto expected=bloodFloors;size_t expectedHead=bloodFloorHead;
        ++leveltime;
        bloodFloorSplat(camera.eye[0],camera.eye[1],int(player.subsector->sector-sectors),8,0,1,false,gameSeconds(),BLOOD_SPLAT);
        P_RewindCapture();P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
        if(bloodFloorHead!=expectedHead||bloodFloors.size()!=expected.size()||memcmp(bloodFloors.data(),expected.data(),expected.size()*sizeof(BloodFloor)))
            I_Error((char*)"Blood stress rewind did not restore exact splats");
        P_RewindClear();leveltime=oldTime;p_rewind=oldRewind;
        if(style){
            uint64_t start=SDL_GetTicksNS();
            const int limit=131072;int replacements=200;
            int add=limit-int(bloodFloors.size())+replacements;
            for(int n=0;n<add;++n)bloodFloorSplat(camera.eye[0],camera.eye[1],int(player.subsector->sector-sectors),8,float(n),1,false,gameSeconds(),BLOOD_SPLAT);
            if(bloodFloors.size()!=size_t(limit)||bloodFloorHead!=size_t(replacements)||bloodFloors[(bloodFloorHead+limit-1)%limit].angle!=float(add-1))
                I_Error((char*)"Retro blood FIFO cap/order failed");
            printf("BLOOD STRESS Retro full cap=%zu replacements=%d fill_ms=%.3f\n",bloodFloors.size(),replacements,(SDL_GetTicksNS()-start)/1e6);fflush(stdout);
            P_RewindClear();oldRewind=p_rewind;p_rewind=1;++leveltime;P_RewindCapture();
            expected=bloodFloors;expectedHead=bloodFloorHead;++leveltime;
            bloodFloorSplat(camera.eye[0],camera.eye[1],int(player.subsector->sector-sectors),8,-99,1,false,gameSeconds(),BLOOD_SPLAT);P_RewindCapture();
            P_RewindKey(1);P_RewindTicker();P_RewindKey(0);P_RewindTicker();
            if(bloodFloorHead!=expectedHead||bloodFloors.size()!=expected.size()||memcmp(bloodFloors.data(),expected.data(),expected.size()*sizeof(BloodFloor)))
                I_Error((char*)"Retro full-cap rewind did not restore ring order");
            P_RewindClear();leveltime=oldTime;p_rewind=oldRewind;
        }
        // Simultaneous gib bursts exercise the moving particles as well.
        mobj_t body=player;body.type=MT_POSSESSED;body.info=&mobjinfo[MT_POSSESSED];body.sprite=SPR_POSS;body.flags=MF_CORPSE;
        body.x=fixed_t((camera.eye[0]+fx*128)*FRACUNIT);body.y=fixed_t((camera.eye[1]+fy*128)*FRACUNIT);
        body.subsector=R_PointInSubsector(body.x,body.y);body.z=body.floorz=body.subsector->sector->floorheight;
        camera.right[0]=fy;camera.right[1]=-fx;camera.forward[0]=fx;camera.forward[1]=fy;
        uint64_t burstStart=SDL_GetTicksNS();
        for(int n=0;n<32;++n){if(style)retroBloodGib(body);else sprayKill(body,1,0,4,-1,true,100);}
        double spawnMs=(SDL_GetTicksNS()-burstStart)/1e6;
        int dropCount=style?int(retroDrops.size()):I_TestNativeBloodDropCount();
        if(dropCount<(style?960:768))I_Error((char*)"Blood stress did not fill airborne particles");
        burstStart=SDL_GetTicksNS();for(int frame=0;frame<8;++frame){for(auto &entry:batches)entry.second.clear();particleVertices.clear();buildBlood(camera);}
        printf("BLOOD STRESS style=%s 32_gib_bursts particles=%d spawn_ms=%.3f build_ms=%.3f\n",style?"Retro":"Native",dropCount,spawnMs,(SDL_GetTicksNS()-burstStart)/8e6);fflush(stdout);
        sprayShutdown();retroBloodReset();
    }
    settings=saved;checkBloodLevel();bloodFloors.clear();bloodPools.clear();bloodWalls.clear();pooledCorpses.clear();retroBloodReset();batches.clear();
}
extern "C" void I_TestRetroBloodView(){
    const char *lamp=getenv("DOOM_TEST_SPLAT_LAMP");
    if(lamp){flashlightOn=atoi(lamp)>0;flashlightHeadlamp=atoi(lamp)==2;}
    if(getenv("DOOM_TEST_SPLAT_DIM"))
        for(int i=0;i<numsectors;i++)sectors[i].lightlevel=64;
    checkBloodLevel();bloodFloors.clear();retroBloodReset();impactRandom.seed(1993);
    const mobj_t &player=*players[displayplayer].mo;
    float angle=player.angle*(2.0*doomPi/4294967296.0),fx=std::cos(angle),fy=std::sin(angle),rx=fy,ry=-fx;
    // Repeatable floor-only fixture: actual source scatter at three distances.
    // No corpses, scorch marks or moving particles obscure the splat shapes.
    for(int n=0;n<3;++n){
        mobj_t body=player;body.type=MT_POSSESSED;body.info=&mobjinfo[MT_POSSESSED];
        body.sprite=SPR_POSS;body.frame=states[S_POSS_DIE5].frame;
        float side=n==1?28.f:-28.f,reach=32.f+n*45.f;
        if(lamp&&n==1)side=0;
        body.x=fixed_t((units(player.x)+fx*reach+rx*side)*FRACUNIT);
        body.y=fixed_t((units(player.y)+fy*reach+ry*side)*FRACUNIT);
        body.subsector=R_PointInSubsector(body.x,body.y);body.floorz=body.z=body.subsector->sector->floorheight;
        if(const char *tint=getenv("DOOM_TEST_SPLAT_TINT"))body.type=!strcmp(tint,"blue")?MT_HEAD:MT_KNIGHT;
        if(const char *test=getenv("DOOM_TEST_NASH_GIBS");test&&n==1){
            if(!nashGibsActive())I_Error("NashGore voxel pack missing");
            body.flags=MF_CORPSE;
            retroBloodGib(body);
            if(nashGibs.size()!=6)I_Error("Native voxel gib count");
            int ticks=atoi(test);
            for(int t=0;t<ticks;++t)tickNashGibs();
            if(lamp){
                retroDrops.clear();retroSplashes.clear();
                int slot=0;
                for(auto &g:nashGibs){
                    float offset=(slot++-2.5f)*6;
                    g.ox=g.x=units(body.x)+rx*offset;
                    g.oy=g.y=units(body.y)+ry*offset;
                    g.oz=g.z=units(body.z);
                }
            }
            int settled=0;
            for(const auto &g:nashGibs)settled+=g.resting;
            if(ticks==100&&!settled)I_Error("Gibs did not settle");
            printf("PASS NashGore native gibs: %zu pieces, %d settled after %d tics\n",nashGibs.size(),settled,ticks);
            continue;
        }
        if(getenv("DOOM_TEST_SPLAT_COMPARE")&&n==1){
            settings.barrelToxicWaste=1;
            toxicBarrelSplash(units(body.x),units(body.y),units(body.z));
            continue;
        }
        body.flags=MF_CORPSE;retroBloodKill(body);retroSlides.clear();
    }
    if(getenv("DOOM_TEST_RETRO_WALL")){
        float x=units(player.x),y=units(player.y),z=units(player.z)+41;
        WallHit hit;
        for(int i=0;i<32;++i){
            float a=i*doomPi/16,dx=std::cos(a),dy=std::sin(a);
            if(!firstSolidWall(x,y,z,dx,dy,0,160,hit)||hit.t<30)continue;
            players[displayplayer].mo->angle=angle_t(i)<<27;
            settings.barrelToxicWaste=0;
            if(getenv("DOOM_TEST_SPLAT_BEHIND")){
                mobj_t live=player;live.type=MT_POSSESSED;live.sprite=SPR_POSS;live.flags=MF_COUNTKILL;live.health=20;
                float reach=std::max(0.f,hit.t-68.f);
                bloodWalls.clear();
                for(int n=0;n<12;n++)retroShotHit(&live,x+dx*reach,y+dy*reach,z,dx,dy,0,15);
                for(int t=0;t<8;t++)tickRetroBlood();
                if(bloodWalls.empty())I_Error("Shot left no splatter behind monster");
                printf("PASS TuinBlood rear wall: %zu splats\n",bloodWalls.size());
                flashlightOn=true;flashlightHeadlamp=true;pitch=0;return;
            }
            const char *testAge=getenv("DOOM_TEST_WALL_AGE");
            float age=testAge?float(atof(testAge)):4.f;
            for(int n=-1;n<=1;++n)bloodWallSplat(hit,x+dx*hit.t-dy*n*16,y+dy*hit.t+dx*n*16,z+n*4,13,1,gameSeconds()-age,BLOOD_SPLAT,true);
            if(bloodWalls.empty()||bloodWalls.back().variant%32>bloodSplats)I_Error("Retro wall used a floor mask");
            flashlightOn=true;flashlightHeadlamp=true;pitch=0;return;
        }
        I_Error("No test wall");
    }
    const char *look=getenv("DOOM_TEST_RETRO_SPLAT_LOOK");pitch=look?float(atof(look)):-.35f;
}
extern "C" void I_TestRocketGibTrail(mobj_t *body){
    auto found=retroSlides.find(body);
    if(found==retroSlides.end()||!found->second.trailTics)I_Error("Rocket gib did not start a trail");
    float x=units(body->x),y=units(body->y);
    if(std::hypot(x-found->second.x,y-found->second.y)<5)I_Error("Rocket test gib did not travel");
    retroDrops.clear();
    tickRetroBlood();
    for(const auto &d:retroDrops)if(d.x==x&&d.y==y&&d.z>units(body->z)){
        puts("PASS rocket gib sheds fresh blood at its displaced position");return;
    }
    I_Error("Rocket gib left its spray at the blast origin");
}
extern "C" int I_TestRetroSplashCount(){return int(retroSplashes.size());}
extern "C" void I_TestRetroBloodParticles(mobj_t *target){
    auto require=[](bool pass,const char *why){if(!pass)I_Error((char*)why);};
    int rng=prndindex;
    checkBloodLevel();retroBloodReset();bloodFloors.clear();
    for(int view=0;view<4;++view)for(float look:{0.f,-.7f,-1.15f})for(float distance:{32.f,128.f,512.f}){
        Uniforms camera{};float a=view*doomPi*.5f;
        camera.eye[2]=41;camera.right[0]=std::sin(a);camera.right[1]=-std::cos(a);
        camera.forward[0]=std::cos(a)*std::cos(look);camera.forward[1]=std::sin(a)*std::cos(look);camera.forward[2]=std::sin(look);
        camera.up[0]=-std::cos(a)*std::sin(look);camera.up[1]=-std::sin(a)*std::sin(look);camera.up[2]=std::cos(look);
        camera.projection[1]=1.333333f;camera.fx2[0]=4;
        float x=std::cos(a)*distance,y=std::sin(a)*distance;
        auto corners=retroSplatCorners(camera,x,y,0,7,2);float z=decalLift(x,y,camera);
        auto project=[&](Point p){float dx=p.x,dy=p.y,dz=z-41;float d=dx*camera.forward[0]+dy*camera.forward[1]+dz*camera.forward[2];return (dx*camera.up[0]+dy*camera.up[1]+dz*camera.up[2])/d;};
        float pixelHeight=std::abs(project(corners[0])-project(corners[3]))*camera.projection[1]*100;
        require(std::isfinite(pixelHeight)&&pixelHeight>=.999f,"Retro splat collapsed when distant or looking down");
        sector_t sector{};sector.lightlevel=144;
        int shade=retroSplatColor(camera,sector,x,y,0);
        const byte *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
        require(pal[shade*3]>pal[shade*3+1]*2&&pal[shade*3]>pal[shade*3+2]*2,"Distant Retro blood lost its red hue");
    }
    for(int variant=12;variant<24;++variant){
        const auto &image=bloodImage(variant);int opaque=0,clear=0;
        for(size_t p=1;p<image.pixels.size();p+=2){opaque+=image.pixels[p]!=0;clear+=image.pixels[p]==0;}
        require(image.width>0&&image.height>0&&opaque&&(variant<15||clear),"Retro original BLD2 mask failed to decode");
    }
    for(int mask=1;mask<=bloodSplats;++mask){
        const auto &image=bloodImage(mask);
        require(image.width==32&&image.height==32&&image.pixels[1]==0&&image.pixels[2*(16*32+16)+1]!=0,"Invalid wall blood mask");
    }
    retroBloodHit(target,units(target->x),units(target->y),units(target->z)+20,1,0,20);
    require(retroDrops.size()==6,"Retro damage-scaled blood count");
    require(std::abs(retroDrops[0].vx+1.5f)<.01f&&retroDrops[0].vz==3&&retroDrops[0].state==S_BLOOD1,"Retro graded momentum, direction or state");
    retroDrops.clear();retroBloodHit(target,units(target->x),units(target->y),units(target->z)+20,1,0,8);
    require(retroDrops.size()==3&&retroDrops[0].state==S_BLOOD3&&retroDrops[0].tics==8,"Retro small-hit animation");
    auto savedRng=impactRandom;impactRandom.seed(1993);
    for(int axis=0;axis<2;++axis){
        int left=0,right=0,normal=0;
        for(int hit=0;hit<256;++hit){
            retroDrops.clear();
            retroBloodHit(target,units(target->x),units(target->y),units(target->z)+20,1-axis,axis,8);
            require(retroDrops.size()==3,"Side spray changed hit count");
            auto lateral=[&](const RetroDrop &d){return axis?-d.vx:d.vy;};
            float speed=lateral(retroDrops.back());
            if(std::abs(speed)<1){++normal;continue;}
            require(lateral(retroDrops[1])*speed>0,"Side spray split across both sides");
            if(speed>0)++left;else ++right;
        }
        fprintf(stderr,"Retro spray axis %d: %d left, %d right, %d regular\n",axis,left,right,normal);
        require(left>=25&&right>=25&&normal>=115&&normal<=192,"Missing shot-relative spray variation");
    }
    mobj_t live=*target;live.health=20;live.flags=(live.flags&~MF_CORPSE)|MF_COUNTKILL;
    int forward=0;
    for(int hit=0;hit<256;++hit){
        retroDrops.clear();
        retroShotHit(&live,units(live.x),units(live.y),units(live.z)+20,0,-1,.25f,15);
        require(retroDrops.size()==4,"Forward spray changed particle count");
        const auto &d=retroDrops.back();
        if(d.vy>=-10)continue;
        ++forward;
        require(std::abs(d.vx)<2&&d.vz>-.25f*d.vy&&retroDrops.front().vy>0,"Forward spray missed shot direction");
    }
    require(forward>30&&forward<110,"Forward spray frequency");
    printf("PASS TuinBlood forward spray: %d of 256 hits\n",forward);
    impactRandom=savedRng;retroSplashes.clear();
    retroDrops.clear();retroBloodHit(target,units(target->x),units(target->y),units(target->z)+20,1,0,1000);
    require(retroDrops.size()==128,"Retro MAXHITBLOOD");
    retroDrops.clear();retroBloodGib(*target);
    require(retroDrops.size()==30,"Retro thirty-drop gib burst");
    auto &trail=retroSlides.at(target);
    retroGibTrail(*target,trail);
    require(retroDrops.size()==30,"Gib spurt started too early");
    trail.nextSpurt=1;
    trail.x+=12;trail.z-=4;
    retroGibTrail(*target,trail);
    require(retroDrops.size()>=34&&retroDrops.size()<=36&&trail.spurts==2,"Moving gib missed breakup spurt");
    require(retroDrops[30].z>units(target->z)&&retroDrops[30].vz>4&&retroDrops[30].vx<0
        &&retroDrops[30].oldx==units(target->x)+12,"Gib spurt lost height or motion");
    require(retroDrops.back().x==units(target->x)&&retroDrops.back().vx<0
        &&retroDrops.back().z>units(target->z),"Gib trail missed moving body");
    size_t moving=retroDrops.size();
    for(int i=0;i<12;++i)retroGibTrail(*target,trail);
    require(!trail.spurts&&retroDrops.size()>=moving+4&&retroDrops.size()<=moving+8,"Missing follow-up gib spurts");
    size_t settled=retroDrops.size();
    retroGibTrail(*target,trail);
    require(retroDrops.size()==settled,"Settled gib kept spraying");
    trail.x+=128;retroGibTrail(*target,trail);
    require(!trail.trailTics&&retroDrops.size()==settled,"Gib trail crossed teleport");
    retroDrops.clear();bloodFloors.clear();
    retroAdd(units(target->x),units(target->y),units(target->floorz)-1,0,0,-1,20);
    retroSplashes.clear();tickRetroBlood();require(!retroSplashes.empty(),"Missing Retro landing spray");require(retroDrops.empty()&&bloodFloors.size()==3,"Retro floor impact must leave three splats");
    for(const auto &splat:bloodFloors)require(splat.variant%32>=12&&splat.variant%32<24&&!splat.flip,"Retro floor art or mirroring");
    unsigned oldflags=target->flags;target->flags|=MF_NOBLOOD;
    retroBloodHit(target,0,0,0,1,0,20);retroBloodGib(*target);
    require(retroDrops.empty(),"Bloodless actors emitted Retro blood");target->flags=oldflags;
    require(prndindex==rng,"Cosmetic Retro blood consumed gameplay RNG");
    bloodFloors.clear();retroBloodReset();
}
#endif
} // namespace doom3d

#include "../rewind_state.h"
namespace doom3d {
void rewindBlood() {
 REWIND_STATE(bloodFloorHead);
 if(!P_RewindRestoring()){
    constexpr size_t chunkSize=256;
    size_t chunks=(bloodFloors.size()+chunkSize-1)/chunkSize;bloodFloorHistory.resize(chunks);
    for(size_t i=0;i<chunks;++i){
        size_t first=i*chunkSize,count=std::min(chunkSize,bloodFloors.size()-first);
        auto &chunk=bloodFloorHistory[i];
        if(!chunk||chunk->marks.size()!=count||memcmp(chunk->marks.data(),bloodFloors.data()+first,count*sizeof(BloodFloor)))
            chunk=std::make_shared<BloodFloorChunk>(bloodFloors.data()+first,count);
    }
    auto *copy=new BloodFloorHistory(bloodFloorHistory);
    P_RewindAttach(copy,sizeof(BloodFloorHistory)+copy->capacity()*sizeof(BloodFloorHistory::value_type),
        +[](void *p){
            const auto &chunks=*static_cast<BloodFloorHistory*>(p);bloodFloors.clear();
            size_t count=0;for(const auto &chunk:chunks)count+=chunk->marks.size();bloodFloors.reserve(count);
            for(const auto &chunk:chunks)bloodFloors.insert(bloodFloors.end(),chunk->marks.begin(),chunk->marks.end());
            bloodFloorHistory=chunks;
        },+[](void *p){delete static_cast<BloodFloorHistory*>(p);});
 }
 doomrewind::vector(bloodWalls);doomrewind::vector(bloodPools);
 doomrewind::object(pooledCorpses,pooledCorpses.size()*64);
 doomrewind::vector(nashGibs);
 doomrewind::vector(retroSplashes);doomrewind::vector(retroDrops);doomrewind::object(retroSlides,retroSlides.size()*64);
}
}
