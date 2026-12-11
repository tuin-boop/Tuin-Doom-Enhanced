#include "internal.h"
#include "video_wall.h"
#include "../video_player.h"

namespace doom3d {
std::vector<Vertex> videoWallPicture,videoWallBorder;
namespace {
Uniforms eye{};bool eyeValid=false;
using Mount=WallCard;
Mount mount;
float pictureAspect=16.f/9;
videoPlayer::ScreenColors screenGlow{};
uint64_t glowTime=0;
bool glowActive=false;
bool glowVerified=false;
}
void videoWallReset(){mount=Mount{};eyeValid=glowActive=glowVerified=false;glowTime=0;screenGlow={};videoWallPicture.clear();videoWallBorder.clear();videoPlayer::onWall=0;videoPlayer::resetUseTaps();}
void videoWallLights(const Uniforms &camera){
    if(!videoPlayer::visible||!videoPlayer::onWall||mount.line<0||mount.line>=numlines){glowActive=false;return;}
    auto light=videoPlayer::screenLight();WallSpan span;
    if(!light.valid||!wallSpan(lines[mount.line],mount.side,mount.section,span)){glowActive=false;return;}
    float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y),outerH=mount.height+2*mount.border;
    if(length<mount.width+2*mount.border+4||span.top-span.bottom<outerH+4){glowActive=false;return;}
    uint64_t time=SDL_GetTicksNS();
    float dt=glowTime&&time>=glowTime?std::min(.25f,float((time-glowTime)*1e-9)):.1f;
    float blend=glowActive?1-std::exp(-dt/.085f):1.f;glowTime=time;glowActive=true;
    for(int band=0;band<videoPlayer::screenRegions;++band)for(int channel=0;channel<3;++channel)
        screenGlow[band][channel]+=(light.colors[band][channel]-screenGlow[band][channel])*blend;
    float tx=(span.b.x-span.a.x)/length,ty=(span.b.y-span.a.y)/length;
    float z=std::clamp(span.bottom+mount.z,span.bottom+outerH*.5f+2,span.top-outerH*.5f-2);
    float pictureWidth=std::min(mount.width,mount.height*pictureAspect),pictureHeight=pictureWidth/pictureAspect;
    float size=std::sqrt(pictureWidth*pictureHeight);
    float radius=std::clamp(240.f+size*1.5f,256.f,640.f);
    float gain=std::clamp(size/108.f,.35f,2.f)*2.2f/videoPlayer::screenRegions;
    float cx=span.a.x+tx*mount.along,cy=span.a.y+ty*mount.along;
    if(std::hypot(cx-camera.eye[0],cy-camera.eye[1])>radius+512)return;
    // Panel emission faces into the room, with the same wall/door blockers
    // and soft vertical source extent used by the engine's glowing monitors.
    // Color changes reuse cached blocker geometry; no light baking is done.
    uint8_t previous=lightKind;lightKind=I_RENDER3D_LIGHT_DECORATION;
    unsigned first=flashes.count;
    for(int band=0;band<videoPlayer::screenRegions;++band){
        const auto &color=screenGlow[band];if(std::max({color[0],color[1],color[2]})<.0005f)continue;
        float along=mount.along+(band%videoPlayer::screenColumns-1)*pictureWidth*.28f;
        float height=z+(band/videoPlayer::screenColumns==0?.24f:-.24f)*pictureHeight;
        appendLight(span.a.x+tx*along+mount.nx*4,span.a.y+ty*along+mount.ny*4,height,radius,gain,color,nullptr,.35f,true,0,
            {pictureHeight*.18f,mount.nx,mount.ny,0});
    }
    lightKind=previous;
    if(!glowVerified&&flashes.count>first&&M_CheckParm((char*)"-verifyvideolight")){
        float front=0,back=0;
        for(unsigned i=first;i<flashes.count;++i){
            front+=flashAt(cx+mount.nx*64,cy+mount.ny*64,z,flashes.lights[i]);
            back+=flashAt(cx-mount.nx*64,cy-mount.ny*64,z,flashes.lights[i]);
        }
        if(flashes.count-first>videoPlayer::screenRegions||front<=0||back>.001f)I_Error((char*)"Video lighting check: invalid emitter count or light leaking behind wall");
        fprintf(stderr,"Video lighting check: %u emitters, front %.3f, behind wall %.3f.\n",flashes.count-first,front,back);
        glowVerified=true;
    }
}
bool wallCardPlace(float requestedAspect,WallCard &result,bool framed){
    if(!eyeValid||gamestate!=GS_LEVEL||!players[displayplayer].mo)return false;
    float flat=std::hypot(eye.forward[0],eye.forward[1]);if(flat<.1f)return false;
    float dx=eye.forward[0]/flat,dy=eye.forward[1]/flat,dz=eye.forward[2]/flat;
    WallHit hit;WallSpan span;
    if(!firstSolidWall(eye.eye[0],eye.eye[1],eye.eye[2],dx,dy,dz,256,hit)||
       hit.line<0||hit.line>=numlines||!wallSpan(lines[hit.line],hit.side,hit.section,span)||span.texture<=0)return false;
    float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);
    if(length<40||span.top-span.bottom<32)return false;
    float tx=(span.b.x-span.a.x)/length,ty=(span.b.y-span.a.y)/length,nx=ty,ny=-tx;
    if((eye.eye[0]-span.a.x)*nx+(eye.eye[1]-span.a.y)*ny<0){nx=-nx;ny=-ny;}
    if(-(dx*nx+dy*ny)<.2f)return false; // a grazing view is not a useful screen target
    float aspect=std::clamp(requestedAspect,.1f,10.f);
    float w=std::min({144.f,length-14.f,(span.top-span.bottom-14.f)*aspect}),h=w/aspect;
    if(w<24||h<16)return false;
    float border=framed?std::clamp(std::min(w,h)*.045f,1.5f,4.f):0;
    float along=(eye.eye[0]+dx*hit.t-span.a.x)*tx+(eye.eye[1]+dy*hit.t-span.a.y)*ty;
    along=std::clamp(along,w*.5f+border+3,length-w*.5f-border-3);
    float z=std::clamp(eye.eye[2]+dz*hit.t,span.bottom+h*.5f+border+3,span.top-h*.5f-border-3);
    result={hit.line,hit.side,hit.section,along,z-span.bottom,w,h,border,nx,ny};
    return true;
}
bool videoWallPlace(){return wallCardPlace(pictureAspect,mount);}
bool wallCardScroll(WallCard &target,float steps){
    auto &mount=target;
    if(!eyeValid||!std::isfinite(steps)||mount.line<0||mount.line>=numlines)return false;
    WallSpan span;if(!wallSpan(lines[mount.line],mount.side,mount.section,span))return false;
    float flat=std::hypot(eye.forward[0],eye.forward[1]);if(flat<.01f)return false;
    WallHit hit;float dx=eye.forward[0]/flat,dy=eye.forward[1]/flat,dz=eye.forward[2]/flat;
    // Test the actual aimed-at surface, so another wall cannot resize a hidden screen.
    if(!firstSolidWall(eye.eye[0],eye.eye[1],eye.eye[2],dx,dy,dz,4096,hit)||hit.line!=mount.line||hit.side!=mount.side||hit.section!=mount.section)return false;
    float length=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);if(length<1)return false;
    float tx=(span.b.x-span.a.x)/length,ty=(span.b.y-span.a.y)/length;
    float along=(eye.eye[0]+dx*hit.t-span.a.x)*tx+(eye.eye[1]+dy*hit.t-span.a.y)*ty;
    float z=eye.eye[2]+dz*hit.t,halfOuter=mount.height*.5f+mount.border;
    if(span.top-span.bottom<2*halfOuter+4)return false;
    float center=std::clamp(span.bottom+mount.z,span.bottom+halfOuter+2,span.top-halfOuter-2);
    if(std::abs(along-mount.along)>mount.width*.5f+mount.border||std::abs(z-center)>halfOuter)return false;
    if(steps==0)return true; // target query, without resizing
    float aspect=mount.width/mount.height;
    float maximum=std::min(length-14,(span.top-span.bottom-14)*aspect);
    if(maximum<=0)return true;
    float minimum=std::min(maximum,std::max(mount.border>0?24.f:8.f,(mount.border>0?16.f:8.f)*aspect));
    mount.width=std::clamp(mount.width*std::pow(1.12f,std::clamp(steps,-8.f,8.f)),minimum,maximum);
    mount.height=mount.width/aspect;if(mount.border>0)mount.border=std::clamp(std::min(mount.width,mount.height)*.045f,1.5f,4.f);
    mount.along=std::clamp(mount.along,mount.width*.5f+mount.border+3,length-mount.width*.5f-mount.border-3);
    mount.z=std::clamp(center,span.bottom+mount.height*.5f+mount.border+3,span.top-mount.height*.5f-mount.border-3)-span.bottom;
    return true;
}
bool videoWallScroll(float steps){return videoPlayer::onWall&&videoPlayer::visible&&wallCardScroll(mount,steps);}
bool wallCardBuild(const Uniforms &camera,float aspect,const WallCard &target,std::vector<Vertex> &picture,std::vector<Vertex> *border){
    const auto &mount=target;picture.clear();if(border)border->clear();
    if(mount.line<0||mount.line>=numlines)return false;
    WallSpan span;if(!wallSpan(lines[mount.line],mount.side,mount.section,span))return false;
    float len=std::hypot(span.b.x-span.a.x,span.b.y-span.a.y);
    float outerH=mount.height+2*mount.border;
    if(len<mount.width+2*mount.border+4||span.top-span.bottom<outerH+4)return false;
    float tx=(span.b.x-span.a.x)/len,ty=(span.b.y-span.a.y)/len;
    // The movie has one front face and stays attached to the actual wall plane.
    if((camera.eye[0]-span.a.x)*mount.nx+(camera.eye[1]-span.a.y)*mount.ny<=0)return true;
    float z=std::clamp(span.bottom+mount.z,span.bottom+outerH*.5f+2,span.top-outerH*.5f-2);
    auto card=[&](std::vector<Vertex> &out,float w,float h,float lift){
        auto vertex=[&](float a,float b,float u,float v){return Vertex{span.a.x+tx*(mount.along+a)+mount.nx*lift,
            span.a.y+ty*(mount.along+a)+mount.ny*lift,z+b,u,v,1,0};};
        quad(out,vertex(-w*.5f,h*.5f,0,0),vertex(w*.5f,h*.5f,1,0),vertex(w*.5f,-h*.5f,1,1),vertex(-w*.5f,-h*.5f,0,1));
    };
    if(border)card(*border,mount.width+2*mount.border,outerH,.45f);
    // Keep the mounted frame when replacing a movie; fit a different aspect
    // ratio inside it instead of stretching the new picture or moving it.
    float width=std::min(mount.width,mount.height*aspect);
    card(picture,width,width/aspect,.6f);return true;
}
void videoWallBuild(const Uniforms &camera,float aspect){
    eye=camera;eyeValid=gamestate==GS_LEVEL&&worldPending;
    if(aspect>0)pictureAspect=aspect;
    videoWallPicture.clear();videoWallBorder.clear();
    if(videoPlayer::onWall&&videoPlayer::visible&&!wallCardBuild(camera,pictureAspect,mount,videoWallPicture,&videoWallBorder))videoWallReset();
}
}
