extern "C" {extern int r_photoactive,r_photodof,r_photostyle;extern float r_photofocus;}
extern "C" int Menu_BrandOpen(void);
extern "C" float I_PhotoFlash(void);
/* One frame: the scene prepared by prepareFrame drawn in passes (liquid and
   glass reflections, depth for the mist, the main view with mist and overlays,
   bloom), then presented with the HUD and the settings panel. */
#include "internal.h"
extern "C" {
#include "r_state.h"
}
#include "../lag_indicator.h"
#include "../../assets/lag-indicator/embedded.h"
#include "../impact_mark_ids.h"
#include "../video_player.h"
#include "../scene3d/video_wall.h"
#include "../scene3d/teleporter_preview.h"
#include "../scene3d/picture_wall.h"
#include "../scene3d/graffiti.h"
#include "../scene3d/smoke.h"
#include "../scene3d/romero_portrait.h"
extern "C" int Arcade_PodiumRect(float*);
extern "C" int Arcade_MenuOpen(void);
extern "C" int director_view_active;
namespace doom3d {extern GpuTextureRef arcadeRankTexture,scanPanelTexture,engineBrandTexture;extern float engineBrandAspect;extern bool scanPanelVisible;extern float scanPopupAlpha,scanPopupSlide;}

namespace gpu3d {
// The in-game settings panel: a quad over the whole drawable whose texture
// coordinates place the 640x400 image at a whole-pixel scale in the middle;
// beyond it the clamped border texels dim the view.
static LagIndicator lagIndicator;
static GpuTextureRef lagTexture;
static std::vector<Vertex> lagQuad;
static bool lagCapturePrevious=false;
static std::vector<Vertex> settingsQuad;
static std::vector<Vertex> guidePortraitQuad;
static GpuTextureRef guidePortraitTexture;
static const unsigned *guidePortraitPixels=nullptr;
static bool guidePortraitSmooth=false;
static std::vector<Vertex> videoQuad,videoBackdropQuad;
static GpuTextureRef videoTexture,videoBackdrop;
static GpuTextureRef videoBezel;
static GpuTextureRef picturePreviewTexture;
static std::vector<Vertex> picturePreviewQuad;
static int videoWidth=0,videoHeight=0;
static uint64_t videoSerial=0;
static std::vector<Vertex> toastyQuad,romeroQuad,arcadePodiumQuad;
static std::vector<Vertex> commentaryQuad,engineBrandQuad;
static std::vector<Vertex> arcadeRankQuad,scanQuad,pdaCursorQuad,scanPanelQuad;
static SDL_GPUTexture *scanColor=nullptr,*scanDepth=nullptr;
static float settingsOrigin[2]={},settingsScale=1;
static void present(SDL_GPUCommandBuffer *command,SDL_GPUTexture *target,const FrameView &view,int outputWidth,int outputHeight) {
    SDL_GPUColorTargetInfo info={};
    info.texture=target;info.load_op=SDL_GPU_LOADOP_DONT_CARE;info.store_op=SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass *pass=SDL_BeginGPURenderPass(command,&info,1,nullptr);
    SDL_BindGPUGraphicsPipeline(pass,presentPipeline);
    float hudRect[8]={view.uiX/width,view.uiY/height,view.uiWidth/width,view.uiHeight/height,((settings.hudStyle==4||settings.hudStyle==5)||(settings.hudStyle<3&&settings.hudLayout==1))?0.f:1.f,
        worldPending?float(settings.retroPixels):0.f,
        retroWideHudQuad.empty()?1.f:(view.uiY+(1-retroWideHudQuad[0].y)*view.uiHeight*.5f)/height,
        retroHudQuad.empty()?-1.f:(1-retroHudQuad[0].y)*.5f};
    SDL_PushGPUFragmentUniformData(command,0,hudRect,sizeof(hudRect));
    SDL_PushGPUFragmentUniformData(command,1,&view.camera,sizeof(view.camera));
    float photo[20]={(float)r_photoactive,(float)r_photodof,r_photofocus,(float)r_photostyle,I_PhotoFlash(),visorQuad.empty()?0.f:1.f,visorQuad.empty()?0.f:visorQuad[0].x,visorQuad.empty()?0.f:visorQuad[0].y,
        worldPending?float(settings.hsvDither):0.f,settings.hsvBrightness,settings.hsvSaturation,settings.hsvCurve,
        settings.hsvBrightnessLevels,float(settings.hsvBrightnessDither),settings.hsvColorLevels,float(settings.hsvColorDither),
        settings.hsvDitherScale,float(leveltime),float(outputWidth),float(outputHeight)};
    SDL_PushGPUFragmentUniformData(command,2,photo,sizeof(photo));
    SDL_GPUTextureSamplerBinding samplers[]={{colorTexture,linearClamp},{bloomTexture,linearClamp},{hudTexture,linearClamp},{paletteLUT,nearestClamp},{sampleCount!=SDL_GPU_SAMPLECOUNT_1?sceneDepth:depthTexture,nearestClamp},{retroHudTexture?gpu(retroHudTexture):hudTexture,nearestClamp},{visorQuad.empty()?hudTexture:gpu(visorFrame),linearClamp}};
    SDL_BindGPUFragmentSamplers(pass,0,samplers,7);
    SDL_DrawGPUPrimitives(pass,3,1,0,0);
    if(!lagQuad.empty()&&lagTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding badge={gpu(lagTexture),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&badge,1);drawVertices(pass,lagQuad);
    }
    if(!scanPanelQuad.empty()&&scanPanelTexture){SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);SDL_GPUTextureSamplerBinding panel={gpu(scanPanelTexture),nearestClamp};SDL_BindGPUFragmentSamplers(pass,0,&panel,1);drawVertices(pass,scanPanelQuad);}
    if(!scanQuad.empty()&&scanColor){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding scan={scanColor,linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&scan,1);drawVertices(pass,scanQuad);
    }
    if(!pdaCursorQuad.empty()&&pdaCursorTexture){SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);SDL_GPUTextureSamplerBinding cursor={gpu(pdaCursorTexture),nearestClamp};SDL_BindGPUFragmentSamplers(pass,0,&cursor,1);drawVertices(pass,pdaCursorQuad);}
    if(!toastyQuad.empty() && toastyTexture) {
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding portrait={gpu(toastyTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&portrait,1);
        drawVertices(pass,toastyQuad);
    }
    if(!romeroQuad.empty() && romeroTexture) {
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding portrait={gpu(romeroTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&portrait,1);drawVertices(pass,romeroQuad);
    }
    if(!commentaryQuad.empty()&&commentaryTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding portrait={gpu(commentaryTexture),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&portrait,1);drawVertices(pass,commentaryQuad);
    }
    if(!arcadePodiumQuad.empty()&&arcadePodiumTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding art={gpu(arcadePodiumTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&art,1);drawVertices(pass,arcadePodiumQuad);
    }
    if(!engineBrandQuad.empty()&&engineBrandTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding logo={gpu(engineBrandTexture),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&logo,1);drawVertices(pass,engineBrandQuad);
    }
    if(!arcadeRankQuad.empty()&&arcadeRankTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding lettering={gpu(arcadeRankTexture),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&lettering,1);drawVertices(pass,arcadeRankQuad);
    }
    if(!videoBackdropQuad.empty()&&videoBackdrop){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding background={gpu(videoBackdrop),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&background,1);drawVertices(pass,videoBackdropQuad);
    }
    if(!videoQuad.empty()&&videoTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding movie={gpu(videoTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&movie,1);drawVertices(pass,videoQuad);
    }
    if(!picturePreviewQuad.empty()&&picturePreviewTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding image={gpu(picturePreviewTexture),nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&image,1);drawVertices(pass,picturePreviewQuad);
    }
    if(!settingsQuad.empty()) {
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding panel={settingsTexture,nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&panel,1);
        drawVertices(pass,settingsQuad);
    }
    if(!guidePortraitQuad.empty()&&guidePortraitTexture){
        SDL_BindGPUGraphicsPipeline(pass,settingsPipeline);
        SDL_GPUTextureSamplerBinding portrait={gpu(guidePortraitTexture),guidePortraitSmooth?linearClamp:nearestClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&portrait,1);drawVertices(pass,guidePortraitQuad);
    }
    SDL_EndGPURenderPass(pass);
}
static void capture(SDL_GPUCommandBuffer *command,const FrameView &view,int w,int h) {
    SDL_GPUTexture *image=createTexture(swapchainFormat,w,h,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
    SDL_GPUTransferBufferCreateInfo info={SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD,(Uint32)(w*h*4),0};
    SDL_GPUTransferBuffer *download=image?SDL_CreateGPUTransferBuffer(device,&info):nullptr;
    if(!download) {
        release(image);SDL_SubmitGPUCommandBuffer(command);
        saveScreenshot(nullptr,0,0,0);return;
    }
    present(command,image,view,w,h);
    SDL_GPUCopyPass *copy=SDL_BeginGPUCopyPass(command);
    SDL_GPUTextureRegion source={};source.texture=image;source.w=(Uint32)w;source.h=(Uint32)h;source.d=1;
    SDL_GPUTextureTransferInfo target={download,0,(Uint32)w,(Uint32)h};
    SDL_DownloadFromGPUTexture(copy,&source,&target);
    SDL_EndGPUCopyPass(copy);
    SDL_GPUFence *fence=SDL_SubmitGPUCommandBufferAndAcquireFence(command);
    if(fence) {SDL_WaitForGPUFences(device,true,&fence,1);SDL_ReleaseGPUFence(device,fence);}
    std::vector<unsigned> pixels((size_t)w*h);
    memcpy(pixels.data(),SDL_MapGPUTransferBuffer(device,download,false),pixels.size()*4);
    SDL_UnmapGPUTransferBuffer(device,download);
    SDL_ReleaseGPUTransferBuffer(device,download);release(image);
    if(swapchainFormat==SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
        for(unsigned &p:pixels)p=(p&0xff00ff00u)|((p&0xffu)<<16)|((p>>16)&0xffu);
    saveScreenshot(fence?pixels.data():nullptr,w,h,w*4);
}
std::vector<Vertex> panelQuad(Uint32 drawableWidth,Uint32 drawableHeight,float origin[2],float &scale) {
    float dw=(float)drawableWidth,dh=(float)drawableHeight;
    scale=std::max(1.0f,std::floor(std::min(dw/DOOM_SETTINGS_WIDTH,dh/DOOM_SETTINGS_HEIGHT)));
    float pw=DOOM_SETTINGS_WIDTH*scale,ph=DOOM_SETTINGS_HEIGHT*scale;
    origin[0]=std::floor((dw-pw)/2);origin[1]=std::floor((dh-ph)/2);
    std::vector<Vertex> quad;
    screenQuad(quad,-1,1,2,2,-origin[0]/pw,-origin[1]/ph,(dw-origin[0])/pw,(dh-origin[1])/ph);
    return quad;
}
// Draws the settings panel into image and places it over the drawable.
static void layoutSettingsPanel(Uint32 drawableWidth,Uint32 drawableHeight,std::vector<unsigned> &image) {
    static bool logged=false;
    if(!logged){fprintf(stderr,"F4 settings: starting panel draw.\n");fflush(stderr);}
    image.assign((size_t)DOOM_SETTINGS_WIDTH*DOOM_SETTINGS_HEIGHT,0);
    I_Render3DSettingsDraw(image.data());
    settingsQuad=panelQuad(drawableWidth,drawableHeight,settingsOrigin,settingsScale);
    if(!I_Render3DSettingsOpen()&&(Menu_BrandOpen()||(!menuactive&&gamestate==GS_DEMOSCREEN))){
        // Anchor the prompt to the actual display corner, even when the
        // integer-scaled settings image would otherwise sit in the centre.
        float promptScale=std::min(settingsScale,drawableWidth*.28f/I_Render3DShortcutPromptWidth());
        settingsQuad.clear();screenQuad(settingsQuad,-1,1,2,2,0,0,
            drawableWidth/(DOOM_SETTINGS_WIDTH*promptScale),drawableHeight/(DOOM_SETTINGS_HEIGHT*promptScale));
    }
    const unsigned *art=nullptr;int aw=0,ah=0,rect[4];
    int portraitKind=I_Render3DGuidePortrait(&art,&aw,&ah,rect);
    if(portraitKind){
        if(portraitKind>=2||!guidePortraitTexture||guidePortraitPixels!=art){
            bool replace=!guidePortraitTexture||guidePortraitPixels!=art;
            std::vector<unsigned> rgba((size_t)aw*ah);
            for(size_t i=0;i<rgba.size();++i){unsigned c=art[i];rgba[i]=(c&0xff00ff00u)|(c&255)<<16|(c>>16&255);}
            if(replace){guidePortraitTexture.reset();guidePortraitTexture=gpuCreateTexture(GpuFormat::RGBA8,aw,ah,rgba.data(),aw*4);}
            else gpuUpdateTexture(guidePortraitTexture,GpuFormat::RGBA8,{{0,0,aw,ah}},rgba.data(),aw*4);
            guidePortraitPixels=art;
        }
        float x=settingsOrigin[0]+rect[0]*settingsScale,y=settingsOrigin[1]+rect[1]*settingsScale;
        float pw=rect[2]*settingsScale,ph=rect[3]*settingsScale;
        if(portraitKind==3){
            x=8+std::max(0.f,drawableWidth-pw-16)*rect[0]/10000.f;
            y=8+std::max(0.f,drawableHeight-ph-16)*rect[1]/10000.f;
        }
        guidePortraitSmooth=portraitKind>=2||(int)pw%aw!=0||(int)ph%ah!=0;
        screenQuad(guidePortraitQuad,2*x/drawableWidth-1,1-2*y/drawableHeight,2*pw/drawableWidth,2*ph/drawableHeight,0,0,1,1);
    }
    if(!logged){fprintf(stderr,"F4 settings: panel draw ready.\n");fflush(stderr);logged=true;}
}
// Mirrors and probes draw the whole map from elsewhere; a depth prepass of
// the opaque batches first, as in the main view, lets each pixel shade once.
static void mirrorPrepass(SDL_GPURenderPass *pass) {
    SDL_BindGPUGraphicsPipeline(pass,reflectPrepassPipeline);
    for(const auto &batch:batches) if(opaqueBatch(batch)) drawVertices(pass,batch.second);
}
// A mirror's render target at the reflection resolution, reallocated when the view changes size.
struct MirrorTarget { SDL_GPUTexture *color=nullptr,*depth=nullptr; int width=0,height=0; };
static MirrorTarget liquidMirror,glassMirror,teleporterTarget;
static bool glassReflected; // This frame drew a glass reflection.
// Glass probes: per probe a row of six glassProbeSize faces (+x, -x, +y,
// -y, +z, -z; glass.frag reads them the same way), for glassProbeSerial.
static SDL_GPUTexture *probeAtlas,*probeDepth;
static unsigned probeAtlasSerial=~0u;
// The world drawn again at reduced resolution from the mirrored camera,
// clipped to the eye's side of plane (unit normal toward the eye, offset).
// Its sprites: the main view's, or extra in their place.
static void drawMonsterScan(SDL_GPUCommandBuffer *command){
    if(!scanVisible)return;
    if(!scanColor){
        scanColor=createTexture(SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,320,264,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
        scanDepth=createTexture(depthFormat,320,264,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
        if(!scanColor||!scanDepth)I_Error("Could not allocate monster scan target");
    }
    SDL_GPUColorTargetInfo color={};color.texture=scanColor;color.clear_color={.02f,.055f,.035f,1};color.load_op=SDL_GPU_LOADOP_CLEAR;color.store_op=SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth={};depth.texture=scanDepth;depth.clear_depth=1;depth.load_op=SDL_GPU_LOADOP_CLEAR;depth.store_op=SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    auto pass=SDL_BeginGPURenderPass(command,&color,1,&depth);setView(pass,0,0,320,264);
    SDL_BindGPUGraphicsPipeline(pass,reflectWorldPipeline);pushWorldUniforms(command,scanCamera);
    float plane[4]={0,0,0,-4096};SDL_PushGPUVertexUniformData(command,1,plane,sizeof(plane));bindWorld(pass,nullptr);
    drawVoxels(command,pass,scanVoxels,true);
    for(auto &b:scanSprites){bindSurface(command,pass,b.first,3);drawVertices(pass,b.second);}
    SDL_EndGPURenderPass(pass);
}
static void drawMirror(SDL_GPUCommandBuffer *render,const FrameView &view,const Uniforms &mirror,const float plane[4],MirrorTarget &target,
                       const std::map<int,std::vector<Vertex>> *extra=nullptr) {
    int divisor=settings.retroReflections?8:2;
    int rw=std::max(1,(int)(view.worldW/divisor)),rh=std::max(1,(int)(view.worldH/divisor));
    if(!target.color||rw!=target.width||rh!=target.height) {
        release(target.color);release(target.depth);
        target.color=createTexture(SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,rw,rh,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
        target.depth=createTexture(depthFormat,rw,rh,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
        if(!target.color||!target.depth)I_Error((char*)"Could not allocate reflection targets");
        target.width=rw;target.height=rh;
    }
    SDL_GPUColorTargetInfo color={};
    color.texture=target.color;color.load_op=SDL_GPU_LOADOP_CLEAR;color.store_op=SDL_GPU_STOREOP_STORE;
    color.clear_color={0.025f,0.025f,0.03f,1};
    SDL_GPUDepthStencilTargetInfo depth={};
    depth.texture=target.depth;depth.clear_depth=1;depth.load_op=SDL_GPU_LOADOP_CLEAR;depth.store_op=SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass *pass=SDL_BeginGPURenderPass(render,&color,1,&depth);
    pushWorldUniforms(render,mirror);
    SDL_PushGPUVertexUniformData(render,1,plane,4*sizeof(float));
    mirrorPrepass(pass);
    drawWorld(render,pass,reflectOpaquePipeline,reflectSkySurfacePipeline,reflectSkyPipeline,reflectWorldPipeline,nullptr,nullptr,nullptr,!extra);
    if(extra) {
        SDL_BindGPUGraphicsPipeline(pass,reflectWorldPipeline);bindWorld(pass,nullptr);
        for(const auto &batch:*extra) if(!batch.second.empty()) {bindSurface(render,pass,batch.first,3);drawVertices(pass,batch.second);}
        drawVoxels(render,pass,voxelMirrorDraws,true);
    }
    SDL_EndGPURenderPass(pass);
}
// A destination capture uses the reflection renderer, with no mirror plane
// and no recursive glass/portal passes. One fixed-size target, at most 15 Hz.
static void drawTeleporterPreview(SDL_GPUCommandBuffer *command){
    const auto &portal=teleporterPreview;
    if(!portal.active||!portal.update)return;
    if(!teleporterTarget.color){
        teleporterTarget.color=createTexture(SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,320,400,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
        teleporterTarget.depth=createTexture(depthFormat,320,400,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
        if(!teleporterTarget.color||!teleporterTarget.depth)I_Error("Could not allocate teleporter preview");
    }
    SDL_GPUColorTargetInfo color={};color.texture=teleporterTarget.color;color.clear_color={0,0,0,1};
    color.load_op=SDL_GPU_LOADOP_CLEAR;color.store_op=SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth={};depth.texture=teleporterTarget.depth;depth.clear_depth=1;
    depth.load_op=SDL_GPU_LOADOP_CLEAR;depth.store_op=SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    auto pass=SDL_BeginGPURenderPass(command,&color,1,&depth);setView(pass,0,0,320,400);
    pushWorldUniforms(command,portal.camera);
    float plane[4]={0,0,0,-4096};SDL_PushGPUVertexUniformData(command,1,plane,sizeof(plane));
    mirrorPrepass(pass);
    drawWorld(command,pass,reflectOpaquePipeline,reflectSkySurfacePipeline,reflectSkyPipeline,reflectWorldPipeline,nullptr,nullptr,nullptr,false);
    SDL_BindGPUGraphicsPipeline(pass,reflectWorldPipeline);bindWorld(pass,nullptr);
    for(const auto &batch:portal.sprites)if(!batch.second.empty()){bindSurface(command,pass,batch.first,3);drawVertices(pass,batch.second);}
    drawVoxels(command,pass,portal.voxels,true);
    SDL_EndGPURenderPass(pass);
    if(M_CheckParm((char*)"-verifyteleporter"))fprintf(stderr,"Teleporter capture: line %d, destination %.1f %.1f %.1f, forward %.3f %.3f %.3f, 320x400, nonrecursive\n",portal.line,
        portal.camera.eye[0],portal.camera.eye[1],portal.camera.eye[2],portal.camera.forward[0],portal.camera.forward[1],portal.camera.forward[2]);
}
// Liquid reflections: the camera mirrored at the liquid height, clipped to
// above the surface. Its alpha holds how near each point is to the surface
// along the mirrored ray; the mirror pass is flagged by water = (plane, 0, 0, 1).
static void drawReflection(SDL_GPUCommandBuffer *render,const FrameView &view,Uniforms &camera) {
    camera.water[2]=camera.water[3]=0;
    if(!worldPending||!reflectionActive)return;
    Uniforms mirror=camera;
    mirror.eye[2]=2*reflectionPlane-camera.eye[2];mirror.forward[2]=-camera.forward[2];mirror.up[2]=-camera.up[2];
    mirror.water[0]=reflectionPlane;mirror.water[3]=1;
    float plane[4]={0,0,1,reflectionPlane};
    drawMirror(render,view,mirror,plane,liquidMirror);
    camera.water[0]=view.worldX;camera.water[1]=view.worldY;camera.water[2]=1/view.worldW;camera.water[3]=1/view.worldH;
}
// Glass probes: each probe in glassCaptures drawn six times into its row of
// the atlas, a 90-degree view per cube face from the probe. Only the map,
// as its bakes light it: no sprites, no dynamic lights (they would freeze
// in the glass), no fog and no eye adaptation.
static void captureGlassProbes(SDL_GPUCommandBuffer *render,const Uniforms &camera) {
    if(!worldPending)return;
    if(probeAtlasSerial!=glassProbeSerial) {
        release(probeAtlas);release(probeDepth);probeAtlasSerial=glassProbeSerial;
        if(!glassProbes.empty()) {
            int w=6*glassProbeSize,h=(int)glassProbes.size()*glassProbeSize;
            probeAtlas=createTexture(SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,w,h,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
            probeDepth=createTexture(depthFormat,w,h,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
            if(!probeAtlas||!probeDepth)I_Error((char*)"Could not allocate the glass probe atlas");
        }
    }
    if(glassCaptures.empty()||!probeAtlas)return;
    static const float faces[6][2][3]={{{1,0,0},{0,0,1}},{{-1,0,0},{0,0,1}},{{0,1,0},{0,0,1}},{{0,-1,0},{0,0,1}},{{0,0,1},{0,1,0}},{{0,0,-1},{0,1,0}}};
    SDL_GPUColorTargetInfo color={};
    color.texture=probeAtlas;color.load_op=SDL_GPU_LOADOP_LOAD;color.store_op=SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo depth={};
    depth.texture=probeDepth;depth.clear_depth=1;depth.load_op=SDL_GPU_LOADOP_CLEAR;depth.store_op=SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass *pass=SDL_BeginGPURenderPass(render,&color,1,&depth);
    static const FlashSet noFlashes;static const FogLights noFog;
    const float noClip[4]={0,0,0,-1e9f};
    for(int index:glassCaptures) {
        const GlassProbe &probe=glassProbes[index];
        for(int face=0;face<6;++face) {
            Uniforms view=camera;
            const float *f=faces[face][0],*u=faces[face][1];
            for(int i=0;i<3;++i) {view.eye[i]=probe.at[i];view.forward[i]=f[i];view.up[i]=u[i];}
            view.right[0]=f[1]*u[2]-f[2]*u[1];view.right[1]=f[2]*u[0]-f[0]*u[2];view.right[2]=f[0]*u[1]-f[1]*u[0];
            view.projection[0]=view.projection[1]=1;
            for(float &w:view.water)w=0;
            view.materials[2]=0;view.fx[0]=1;view.fx2[0]=glassProbeSize/200.0f;
            setView(pass,(float)(face*glassProbeSize),(float)(index*glassProbeSize),(float)glassProbeSize,(float)glassProbeSize);
            pushWorldUniforms(render,view);
            SDL_PushGPUFragmentUniformData(render,1,&noFlashes,sizeof(noFlashes));
            SDL_PushGPUFragmentUniformData(render,2,&noFog,sizeof(noFog));
            SDL_PushGPUVertexUniformData(render,1,noClip,sizeof(noClip));
            mirrorPrepass(pass);
            drawWorld(render,pass,reflectOpaquePipeline,reflectSkySurfacePipeline,reflectSkyPipeline,reflectWorldPipeline,nullptr,nullptr,nullptr,false);
        }
    }
    SDL_EndGPURenderPass(pass);
}
// Glass reflections: the camera and its axes mirrored across the chosen
// window's upright plane (glassMirrorPlane), so each point of the mirrored
// view lands where its reflection shows on the pane and glass.frag reads it
// at its own screen position. water stays 0: nothing in it is a liquid
// mirror. Its sprites are its own (mirrorBatches), the player's included.
static bool drawGlassReflection(SDL_GPUCommandBuffer *render,const FrameView &view,const Uniforms &camera) {
    if(!worldPending||!glassMirrorActive)return false;
    const float *n=glassMirrorPlane;
    Uniforms mirror=camera;
    float side=n[0]*camera.eye[0]+n[1]*camera.eye[1]-n[3];
    mirror.eye[0]-=2*side*n[0];mirror.eye[1]-=2*side*n[1];
    for(float *axis:{mirror.forward,mirror.right,mirror.up}) {
        float along=n[0]*axis[0]+n[1]*axis[1];
        axis[0]-=2*along*n[0];axis[1]-=2*along*n[1];
    }
    for(float &w:mirror.water)w=0;
    drawMirror(render,view,mirror,n,glassMirror,&mirrorBatches);
    return true;
}
// Soft mist needs single-sample scene depth; under MSAA a depth-only prepass supplies it.
static void drawMistDepth(SDL_GPUCommandBuffer *render,const FrameView &view,const Uniforms &camera) {
    SDL_GPUDepthStencilTargetInfo depth={};
    depth.texture=sceneDepth;depth.clear_depth=1;depth.load_op=SDL_GPU_LOADOP_CLEAR;depth.store_op=SDL_GPU_STOREOP_STORE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass *pass=SDL_BeginGPURenderPass(render,nullptr,0,&depth);
    setView(pass,view.worldX,view.worldY,view.worldW,view.worldH);
    SDL_BindGPUGraphicsPipeline(pass,depthPipeline);
    SDL_PushGPUVertexUniformData(render,0,&camera,sizeof(camera));
    for(const auto &batch:batches) if(!batch.second.empty()) {bindImage(pass,images.at(batch.first).texture,nearestClamp);drawVertices(pass,batch.second);}
    drawVoxels(render,pass,voxelDraws,false,true);
    SDL_GPUTextureSamplerBinding solid={solidTexel,nearestClamp};
    SDL_BindGPUFragmentSamplers(pass,0,&solid,1);drawVertices(pass,skyVertices);
    SDL_EndGPURenderPass(pass);
}
// The reference colour/depth passes run only for visible wall blast meshes.
static bool wallCraterReferenceNeeded(){
#ifdef DOOM_TEST_DRIVER
    if(std::getenv("DOOM_TEST_DENT_SCENE_DISABLE"))return false;
#endif
    if(worldPending)for(const auto &batch:decalBatches)if(batch.first<0)for(const auto &v:batch.second)
        if((v.mode&MODE_IMPACT_DENT)&&v.green>2)return true;
    return false;
}
// The world, its shadows, decals, particles and heat haze.
static void drawScene(SDL_GPUCommandBuffer *render,SDL_GPURenderPass *&pass,const FrameView &view,const Uniforms &camera,
                      bool captureWall,const SDL_GPUColorTargetInfo &finalColor,const SDL_GPUDepthStencilTargetInfo &finalDepth) {
    setView(pass,view.worldX,view.worldY,view.worldW,view.worldH);
    // Only fully covered textures use early depth writes. Cutouts and
    // sprites retain discard-aware shading after the sky background.
    // The whole map is drawn each frame in texture order, so without a
    // depth prepass hidden walls and floors would run the full lighting
    // before nearer ones cover them; with it each pixel shades once.
    SDL_BindGPUGraphicsPipeline(pass,prepassPipeline);
    for(const auto &batch:batches) if(opaqueBatch(batch)) drawVertices(pass,batch.second);
    drawWorld(render,pass,opaquePipeline,skySurfacePipeline,skyPipeline,worldPipeline,camera.water[2]>0?liquidMirror.color:nullptr,
              coveragePipeline,cutoutPipeline);
    // The completed world depth hides shadows behind walls and enemies.
    SDL_BindGPUGraphicsPipeline(pass,shadowPipeline);
    for(const auto &batch:shadowBatches) {bindImage(pass,images.at(-1-batch.first).texture,linearClamp);drawVertices(pass,batch.second);}
    if(captureWall){
        SDL_EndGPURenderPass(pass);
        if(sampleCount==SDL_GPU_SAMPLECOUNT_1){
            SDL_GPUBlitInfo copy={};copy.source={colorTexture,0,0,0,0,Uint32(width),Uint32(height)};
            copy.destination={wallDentTexture,0,0,0,0,Uint32(width),Uint32(height)};
            copy.load_op=SDL_GPU_LOADOP_DONT_CARE;copy.filter=SDL_GPU_FILTER_NEAREST;
            SDL_BlitGPUTexture(render,&copy);
        }
        auto color=finalColor;auto depth=finalDepth;color.load_op=SDL_GPU_LOADOP_LOAD;depth.load_op=SDL_GPU_LOADOP_LOAD;
        pass=SDL_BeginGPURenderPass(render,&color,1,&depth);
        setView(pass,view.worldX,view.worldY,view.worldW,view.worldH);
    }
    SDL_BindGPUGraphicsPipeline(pass,decalPipeline);
    pushWorldUniforms(render,camera);bindLightBlockers(pass);
    const float sceneInfo[8]={1.f/width,1.f/height,captureWall?1.f:0.f,0,view.worldX,view.worldY,view.worldW,view.worldH};
    SDL_PushGPUFragmentUniformData(render,3,sceneInfo,sizeof(sceneInfo));
    SDL_GPUTextureSamplerBinding sourceWall[]={{wallDentTexture?wallDentTexture:paletteTexture,nearestClamp},
                                             {sceneDepth?sceneDepth:paletteTexture,nearestClamp}};
    SDL_BindGPUFragmentSamplers(pass,2,sourceWall,2);
    SDL_GPUTextureSamplerBinding dentColors={paletteTexture,nearestClamp};
    SDL_BindGPUFragmentSamplers(pass,1,&dentColors,1);
    for(const auto &batch:decalBatches) {
        SDL_BindGPUGraphicsPipeline(pass,quakeMarkMaterial(batch.first)?modulateDecalPipeline:decalPipeline);
        bindImage(pass,images.at(-1-batch.first).texture,linearClamp);drawVertices(pass,batch.second);
    }
    SDL_BindGPUGraphicsPipeline(pass,particlePipeline);drawVertices(pass,particleVertices);
    if(!handheldFlashlightBeam.empty()&&handheldFlashlightBeam.front().mode!=MODE_SCREEN&&handheldFlashlightBeam.front().mode!=MODE_SUNBEAM)drawVertices(pass,handheldFlashlightBeam);
    SDL_BindGPUGraphicsPipeline(pass,decalPipeline);
    for(const auto &batch:effectBatches) {bindImage(pass,images.at(-1-batch.first).texture,linearClamp);drawVertices(pass,batch.second);}
    SDL_BindGPUGraphicsPipeline(pass,effectAddPipeline);
    for(const auto &batch:effectAddBatches) {bindImage(pass,images.at(-1-batch.first).texture,linearClamp);drawVertices(pass,batch.second);}
    SDL_BindGPUGraphicsPipeline(pass,paintPipeline);
    for(const auto &paint:graffitiDraws){SDL_GPUTextureSamplerBinding image={gpu(paint.texture),linearClamp};SDL_BindGPUFragmentSamplers(pass,0,&image,1);drawVertices(pass,paint.vertices);}
    SDL_BindGPUGraphicsPipeline(pass,particlePipeline);drawVertices(pass,graffitiMist);
    if(videoTexture&&!videoWallPicture.empty()){
        SDL_BindGPUGraphicsPipeline(pass,videoWallPipeline);
        SDL_GPUTextureSamplerBinding bezel={gpu(videoBezel),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&bezel,1);drawVertices(pass,videoWallBorder);
        SDL_GPUTextureSamplerBinding picture={gpu(videoTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&picture,1);drawVertices(pass,videoWallPicture);
    }
    if(!pictureWallDraws.empty()){
        SDL_BindGPUGraphicsPipeline(pass,pictureWallPipeline);
        for(const auto &picture:pictureWallDraws){
            SDL_GPUTextureSamplerBinding image={gpu(picture.texture),nearestClamp};
            SDL_BindGPUFragmentSamplers(pass,0,&image,1);drawVertices(pass,picture.vertices);
        }
    }
    if(teleporterPreview.active&&teleporterTarget.color){
        SDL_BindGPUGraphicsPipeline(pass,pictureWallPipeline);
        SDL_GPUTextureSamplerBinding portal={teleporterTarget.color,linearClamp};
        SDL_BindGPUFragmentSamplers(pass,0,&portal,1);drawVertices(pass,teleporterPreview.surface);
        // Flat particles use vertex colour and opacity, no sampled texture.
        SDL_BindGPUGraphicsPipeline(pass,particlePipeline);drawVertices(pass,teleporterPreview.rim);
    }
    SDL_BindGPUGraphicsPipeline(pass,crestPipeline);drawVertices(pass,crestVertices);
    // Window glass over everything behind it, shards included; it writes no depth.
    if(!glassVertices.empty()) {
        SDL_BindGPUGraphicsPipeline(pass,glassPipeline);
        SDL_GPUTextureSamplerBinding images[]={{gpu(wallImage(skytexture).texture),linearRepeat},{paletteTexture,nearestClamp},
                                              {glassReflected?glassMirror.color:paletteTexture,nearestClamp},
                                              {probeAtlas?probeAtlas:paletteTexture,nearestClamp}};
        SDL_BindGPUFragmentSamplers(pass,0,images,4);bindLightBlockers(pass);
        // Where the mirrored view sits on screen (z is 0 without a
        // reflection), the probe face size and the mirror's fade-in, then each
        // probe's point and box.
        static std::vector<std::array<float,4>> mirror(2+3*maxGlassProbes);
        mirror[0]={view.worldX,view.worldY,glassReflected?1/view.worldW:0,1/view.worldH};
        mirror[1]={(float)glassProbeSize,glassMirrorFade,0,0};
        for(size_t i=0;i<glassProbes.size();++i) {
            const GlassProbe &p=glassProbes[i];
            mirror[2+3*i]={p.at[0],p.at[1],p.at[2],0};mirror[3+3*i]={p.low[0],p.low[1],p.low[2],0};mirror[4+3*i]={p.high[0],p.high[1],p.high[2],0};
        }
        SDL_PushGPUFragmentUniformData(render,3,mirror.data(),(Uint32)(mirror.size()*sizeof(mirror[0])));
        drawVertices(pass,glassVertices);
    }
    // Hot air marks the color target's alpha for the shimmer in present.
    if(!heatVertices.empty()) {SDL_BindGPUGraphicsPipeline(pass,heatPipeline);drawVertices(pass,heatVertices);}
}
// Soft mist and sunbeams over the finished scene, against its depth.
static void drawMistPass(SDL_GPUCommandBuffer *render,SDL_GPURenderPass *pass,const Uniforms &camera,bool msaa) {
    SDL_BindGPUGraphicsPipeline(pass,mistPipeline);
    SDL_PushGPUVertexUniformData(render,0,&camera,sizeof(camera));
    SDL_PushGPUFragmentUniformData(render,0,&camera,sizeof(camera));
    SDL_GPUTextureSamplerBinding mist[]={{gpu(cloudTexture),linearRepeat},{msaa?sceneDepth:depthTexture,nearestClamp},
        {seamTexture?gpu(seamTexture):dummySeam,nearestClamp},
        {flatLightTexture?gpu(flatLightTexture):dummyBake,linearClamp},
        {contactTexture?gpu(contactTexture):dummyContact,linearClamp}};
    bindMistSectors(pass);
    SDL_BindGPUFragmentSamplers(pass,0,mist,5);
    drawVertices(pass,mistVertices);
    if(!shaftVertices.empty()) {
        SDL_BindGPUGraphicsPipeline(pass,shaftPipeline);bindMistSectors(pass);SDL_BindGPUFragmentSamplers(pass,0,mist,5);
        drawVertices(pass,shaftVertices);
    }
}
// The scene with mist and the overlays on top, into colorTexture.
static void drawMainView(SDL_GPUCommandBuffer *render,const FrameView &view,const Uniforms &camera,bool drawMist,bool drawSmoke,bool msaa,
                  const std::vector<SpriteDraw> &weapons,const std::vector<Vertex> &hud,const std::vector<Vertex> &cross) {
    SDL_GPUColorTargetInfo color={};
    color.texture=msaa?multisampleTexture:colorTexture;color.clear_color={0.025f,0.025f,0.03f,1};
    color.load_op=SDL_GPU_LOADOP_CLEAR;
    bool composite=drawMist||drawSmoke;
    color.store_op=msaa&&!composite?SDL_GPU_STOREOP_RESOLVE:SDL_GPU_STOREOP_STORE;
    color.resolve_texture=msaa&&!composite?colorTexture:nullptr;
    SDL_GPUDepthStencilTargetInfo depth={};
    depth.texture=depthTexture;depth.clear_depth=1;depth.load_op=SDL_GPU_LOADOP_CLEAR;
    depth.store_op=(composite||r_photoactive||(worldPending&&settings.dynamicAO))&&!msaa?SDL_GPU_STOREOP_STORE:SDL_GPU_STOREOP_DONT_CARE;
    depth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;depth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    bool captureWall=wallCraterReferenceNeeded();
    if(captureWall&&!wallDentTexture){
        wallDentTexture=createTexture(SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,width,height,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
        if(!wallDentTexture)I_Error((char*)"Could not allocate wall impact colour snapshot");
    }
    auto firstColor=color;auto firstDepth=depth;
    if(captureWall){
        firstDepth.store_op=SDL_GPU_STOREOP_STORE;
        if(msaa){firstColor.store_op=SDL_GPU_STOREOP_RESOLVE_AND_STORE;firstColor.resolve_texture=wallDentTexture;}
    }
    SDL_GPURenderPass *pass=SDL_BeginGPURenderPass(render,&firstColor,1,&firstDepth);
    pushWorldUniforms(render,camera);
    if(worldPending)drawScene(render,pass,view,camera,captureWall,color,depth);
    if(composite) {
        SDL_EndGPURenderPass(pass);
        color.load_op=SDL_GPU_LOADOP_LOAD;
        color.store_op=msaa?SDL_GPU_STOREOP_RESOLVE:SDL_GPU_STOREOP_STORE;
        color.resolve_texture=msaa?colorTexture:nullptr;
        pass=SDL_BeginGPURenderPass(render,&color,1,nullptr);
        setView(pass,view.worldX,view.worldY,view.worldW,view.worldH);
        if(drawSmoke){
            SDL_BindGPUGraphicsPipeline(pass,smokePipeline);
            SDL_PushGPUVertexUniformData(render,0,&camera,sizeof(camera));
            SDL_PushGPUFragmentUniformData(render,0,&camera,sizeof(camera));
            SDL_GPUTextureSamplerBinding depthImage={msaa?sceneDepth:depthTexture,nearestClamp};
            SDL_BindGPUFragmentSamplers(pass,1,&depthImage,1);
            for(const auto &batch:smokeBatches){bindImage(pass,images.at(-1-batch.first).texture,linearClamp);drawVertices(pass,batch.second);}
        }
        if(drawMist)drawMistPass(render,pass,camera,msaa);
        pushWorldUniforms(render,camera);
    }
    drawOverlays(render,pass,view,weapons,hud,cross,!composite);
    SDL_EndGPURenderPass(pass);
}
// Bloom: emissive texels drawn at half resolution, then blurred.
static void drawBloom(SDL_GPUCommandBuffer *render,const FrameView &view,const Uniforms &camera,const std::vector<SpriteDraw> &weapons) {
    int bw=std::max(1,width/2),bh=std::max(1,height/2);
    float sx=(float)bw/width,sy=(float)bh/height;
    SDL_GPUColorTargetInfo glow={};
    glow.texture=emissionTexture;glow.load_op=SDL_GPU_LOADOP_CLEAR;glow.store_op=SDL_GPU_STOREOP_STORE;glow.clear_color={0,0,0,1};
    SDL_GPUDepthStencilTargetInfo glowDepth={};
    glowDepth.texture=emissionDepth;glowDepth.clear_depth=1;glowDepth.load_op=SDL_GPU_LOADOP_CLEAR;
    glowDepth.store_op=SDL_GPU_STOREOP_DONT_CARE;glowDepth.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE;glowDepth.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass *glowPass=SDL_BeginGPURenderPass(render,&glow,1,&glowDepth);
    SDL_Rect area={0,0,bw,bh};
    setView(glowPass,view.worldX*sx,view.worldY*sy,view.worldW*sx,view.worldH*sy,&area);
    SDL_BindGPUGraphicsPipeline(glowPass,emissionPipeline);
    SDL_PushGPUVertexUniformData(render,0,&camera,sizeof(camera));
    SDL_GPUTextureSamplerBinding palette={paletteTexture,nearestClamp};
    SDL_BindGPUFragmentSamplers(glowPass,1,&palette,1);
    bindEmissionEdges(render,glowPass,camera);
    for(const auto &batch:batches) if(!batch.second.empty()) {bindSurface(render,glowPass,batch.first,0,false);drawVertices(glowPass,batch.second);}
    drawVoxels(render,glowPass,voxelDraws,false,false,true);
    // The sky hides glow behind it: a covered texel with no emission.
    SDL_GPUTextureSamplerBinding solid={solidTexel,nearestClamp};
    SDL_BindGPUFragmentSamplers(glowPass,0,&solid,1);SDL_BindGPUFragmentSamplers(glowPass,2,&solid,1);
    float noBlend[4]={};SDL_PushGPUFragmentUniformData(render,0,noBlend,sizeof(noBlend));
    drawVertices(glowPass,skyVertices);
    // Use the completed world depth to keep rubble emission behind intact
    // walls. Reuse the existing HDR blur, with no extra full-screen pass.
    if(!rubbleEmissionVertices.empty()){
        SDL_BindGPUGraphicsPipeline(glowPass,rubbleEmissionPipeline);
        drawVertices(glowPass,rubbleEmissionVertices);
        SDL_BindGPUGraphicsPipeline(glowPass,emissionPipeline);
    }
    // The weapon hides glow behind it too; it is drawn over the view in
    // the HUD's frame, so the glow from lamps behind it would otherwise
    // show through it.
    if(!weapons.empty()) {
        setView(glowPass,0,view.uiY*sy,width*sx,view.uiHeight*sy,&area);
        for(const auto &draw:weapons) {
            SDL_GPUTextureSamplerBinding image[]={{gpu(draw.image->texture),nearestClamp},{paletteTexture,nearestClamp},{gpu(draw.image->texture),nearestClamp}};
            SDL_BindGPUFragmentSamplers(glowPass,0,image,3);drawVertices(glowPass,draw.vertices);
        }
    }
    SDL_EndGPURenderPass(glowPass);
    // Fine emissive creases need a continuous prefilter before the wide halo.
    // Only pay for it while rubble heat is visible.
    const int blurPasses=rubbleEmissionVertices.empty()?2:6;
    for(int pass=0;pass<blurPasses;++pass) {
        int axis=pass&1;
        SDL_GPUColorTargetInfo blur={};
        blur.texture=axis?bloomTexture:bloomScratch;blur.load_op=SDL_GPU_LOADOP_DONT_CARE;blur.store_op=SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass *blurPass=SDL_BeginGPURenderPass(render,&blur,1,nullptr);
        SDL_BindGPUGraphicsPipeline(blurPass,blurPipeline);
        SDL_GPUTextureSamplerBinding source={axis?bloomScratch:(pass?bloomTexture:emissionTexture),linearClamp};
        SDL_BindGPUFragmentSamplers(blurPass,0,&source,1);
        // Radius scales with resolution, retaining a similar halo at 50–100%.
        float dx=0.0035f,dy=0.0056f;
        if(blurPasses>2 && pass<4){
            float texels=pass<2?1.0f:2.0f;
            dx=texels/bw;dy=texels/bh;
        }
        float direction[4]={axis?0:dx,axis?dy:0,0,0};
        SDL_PushGPUFragmentUniformData(render,0,direction,sizeof(direction));
        SDL_DrawGPUPrimitives(blurPass,3,1,0,0);
        SDL_EndGPURenderPass(blurPass);
    }
}
// Profiling: submits the scene's own command buffer and times it.
static void submitProfiled(SDL_GPUCommandBuffer *render,uint64_t frameStart) {
    flushUploads();
    uint64_t submit=SDL_GetTicksNS();
    SDL_GPUFence *fence=SDL_SubmitGPUCommandBufferAndAcquireFence(render);
    if(!fence) I_Error((char*)"GPU rendering failed: %s",SDL_GetError());
    SDL_WaitForGPUFences(device,true,&fence,1);SDL_ReleaseGPUFence(device,fence);
    uint64_t done=SDL_GetTicksNS();
    profile.frame.cpuMs=(submit-frameStart)/1e6;profile.frame.gpuMs=(done-submit)/1e6;
}
void releaseReflection() {
    lagTexture.reset();lagQuad.clear();lagIndicator={};lagCapturePrevious=false;
    picturePreviewTexture.reset();picturePreviewQuad.clear();
    guidePortraitTexture.reset();guidePortraitPixels=nullptr;guidePortraitQuad.clear();
    videoTexture.reset();videoBackdrop.reset();videoBezel.reset();videoSerial=0;videoWidth=videoHeight=0;
    release(scanColor);release(scanDepth);
    for(MirrorTarget *t:{&liquidMirror,&glassMirror,&teleporterTarget}) {release(t->color);release(t->depth);t->width=t->height=0;}
    release(probeAtlas);release(probeDepth);probeAtlasSerial=~0u;
}
} // namespace gpu3d

using namespace gpu3d;
void I_Render3DPresent(const unsigned *pixels,const unsigned *palette) {
    const uint64_t lagFrameNow=SDL_GetTicksNS();
    const bool lagLoading=loadPending();
    const bool allFrames=M_CheckParm((char*)"-profileallframes")!=0;
    const bool trace=allFrames||M_CheckParm((char*)"-profilespikes")!=0;
    static uint64_t previousEnd=0;
    uint64_t begin=trace?SDL_GetTicksNS():0,mark=begin;
    double stages[5]={};
    auto stage=[&](int n){if(trace){auto now=SDL_GetTicksNS();stages[n]=(now-mark)/1e6;mark=now;}};
    applySampleCount();
    // A new level's build and bakes run first, with the loading screen up.
    if(loadPending()) {
        int w=width,h=height;
        if(!colorTexture) {
            int pw=1,ph=1;SDL_GetWindowSizeInPixels(gameWindow,&pw,&ph);
            w=std::max(1,pw*settings.scale/100);h=std::max(1,ph*settings.scale/100);
        }
        runLoading(w,h,showLoading);
    }
    SDL_GPUCommandBuffer *command=SDL_AcquireGPUCommandBuffer(device);
    if(!command) {fprintf(stderr,"GPU command buffer: %s\n",SDL_GetError());return;}
    SDL_GPUTexture *swapchain=nullptr;Uint32 drawableWidth=0,drawableHeight=0;
    // A hidden window (render checks) has no swapchain: the frame is drawn for capture() alone.
    if(SDL_GetWindowFlags(gameWindow)&SDL_WINDOW_HIDDEN) {
        int pw=1,ph=1;SDL_GetWindowSizeInPixels(gameWindow,&pw,&ph);drawableWidth=(Uint32)pw;drawableHeight=(Uint32)ph;
    }
    else if(!SDL_WaitAndAcquireGPUSwapchainTexture(command,gameWindow,&swapchain,&drawableWidth,&drawableHeight)||!swapchain) {
        flushUploads();SDL_SubmitGPUCommandBuffer(command);return;
    }
    uint64_t frameStart=SDL_GetTicksNS();
    stage(0);
    int w=std::max(1,(int)drawableWidth*settings.scale/100),h=std::max(1,(int)drawableHeight*settings.scale/100);
    if(w!=width||h!=height||!colorTexture) {
        width=w;height=h;allocateTargets(w,h);
        fprintf(stderr,"GPU resolution: %dx%d (display %ux%u, %d%%).\n",w,h,drawableWidth,drawableHeight,settings.scale);
    }
    if(!paletteLUT||((settings.palette||settings.retroPixels||(settings.reflections&&settings.retroReflections))&&worldPending))updatePaletteLUT(palette);
    std::vector<unsigned> overlay=hudPixels(pixels);
    FrameView view=prepareFrame(w,h);Uniforms &camera=view.camera;
    stage(1);
    bool drawMist=!mistVertices.empty()||!shaftVertices.empty();
    bool drawSmoke=worldPending&&std::any_of(smokeBatches.begin(),smokeBatches.end(),[](const auto &b){return !b.second.empty();});
#ifdef DOOM_TEST_DRIVER
    static bool smokeLogged=false;
    if(drawSmoke&&!smokeLogged&&M_CheckParm((char*)"-rendersmokeseam")){size_t count=0;for(auto &b:smokeBatches)count+=b.second.size();fprintf(stderr,"SMOKE pass: %zu vertices, MSAA %d\n",count,int(sampleCount));smokeLogged=true;}
#endif
    bool msaa=sampleCount!=SDL_GPU_SAMPLECOUNT_1;
    // Transient quads join the frame upload; textures created while drawing
    // go through the upload command buffer, which is submitted first.
    std::vector<SpriteDraw> weapons;if(worldPending&&!director_view_active&&!I_GraffitiEquipped())weapons=weaponDraws(camera);
    // Keep the original weapon scale, but allow its artwork outside the 4:3
    // UI rectangle. A full scissor alone cannot undo clip-space clipping.
    for(auto &draw:weapons)for(auto &v:draw.vertices)
        v.x=(v.x*view.uiWidth+2*view.uiX+view.uiWidth-width)/width;
    std::vector<Vertex> hud;screenQuad(hud,-1,1,2,2,0,0,1,.5f);
    // Separate HUD atlas layer: dock side panels to widescreen edges without
    // stretching lettering or shifting menus, notices, or the weapon wheel.
    const float edges[]={0,136,202,320};
    for(int group=0;group<3;++group) {
        float shift=(settings.hudStyle==4||settings.hudStyle==5)||(settings.hudStyle<3&&settings.hudLayout==1)?0.f:(group==0?-view.uiX:group==2?width-view.uiX-view.uiWidth+(settings.hudStyle<3?scanPopupSlide*view.uiWidth/320:0):0.f);
        screenQuad(hud,-1+2*edges[group]/320+2*shift/view.uiWidth,1,
            2*(edges[group+1]-edges[group])/320,2,edges[group]/320,.5f,edges[group+1]/320,1);
    }
    for(auto &v:hud)v.x=(v.x*view.uiWidth+2*view.uiX+view.uiWidth-width)/width;
    std::vector<Vertex> cross;if(!director_view_active&&!pdaActive)cross=crosshairVertices(view.worldW,view.worldH);
    buildRetroWideHud(view.uiWidth,width);
    buildVisor(camera,worldPending&&settings.hudHelmet&&gamestate==GS_LEVEL&&!automapactive&&!pdaActive&&!r_photoactive&&!director_view_active);
    std::vector<const std::vector<Vertex>*> transient={&hud,&cross,&retroWideHudQuad,&retroHudQuad,&visorQuad,&reflectionQuad};
    if(teleporterPreview.active){
        transient.push_back(&teleporterPreview.surface);transient.push_back(&teleporterPreview.rim);
        for(const auto &batch:teleporterPreview.sprites)transient.push_back(&batch.second);
    }
    videoPlayer::pump();
    pictureWallPump();
    // Keep source detail at the actual display size, including fullscreen.
    // The small overlay only needs its own pixels, never a full 4K upload.
    videoPlayer::setOutputSize((videoPlayer::fullscreen||videoPlayer::onWall)?(int)drawableWidth:(int)std::ceil(drawableWidth*std::clamp(videoPlayer::size,15,40)*.01f),
        (videoPlayer::fullscreen||videoPlayer::onWall)?(int)drawableHeight:(int)std::ceil(drawableHeight*.45f));
    videoPlayer::Frame movie;
    if(videoPlayer::frame(movie,videoSerial)){
        videoSerial=movie.serial;
        if(movie.rgba.empty()){videoTexture.reset();videoWidth=videoHeight=0;}
        else {
            if(!videoTexture||videoWidth!=movie.width||videoHeight!=movie.height){
                videoTexture.reset();videoTexture=gpuCreateTexture(GpuFormat::RGBA8,movie.width,movie.height,movie.rgba.data(),movie.width*4);
            }else gpuUpdateTexture(videoTexture,GpuFormat::RGBA8,{{0,0,movie.width,movie.height}},movie.rgba.data(),movie.width*4);
            videoWidth=movie.width;videoHeight=movie.height;
        }
    }
    // Hidden render checks can exercise the same four-tap transition.
    static bool fullVideoChecked=false;
    if(!fullVideoChecked&&videoWidth&&M_CheckParm((char*)"-rendercheck")&&M_CheckParm((char*)"-renderfullvideo")){
        uint64_t time=SDL_GetTicks();videoPlayer::resetUseTaps();
        for(int i=0;i<4;++i)videoPlayer::useTap(time+i*100);
        fullVideoChecked=true;
    }
    videoWallBuild(camera,videoHeight?(float)videoWidth/videoHeight:0);
    static bool wallVideoChecked=false;
    if(!wallVideoChecked&&videoWidth&&M_CheckParm((char*)"-rendercheck")&&M_CheckParm((char*)"-renderwallvideo")){
        uint64_t time=SDL_GetTicks();videoPlayer::resetUseTaps();
        for(int i=0;i<3;++i)videoPlayer::useTap(time+i*100);
        videoPlayer::updateUseTaps(time+601);
        if(!videoPlayer::onWall)I_Error((char*)"Video wall check: no suitable wall at this viewpoint");
        videoWallBuild(camera,(float)videoWidth/videoHeight);
        if(videoWallPicture.size()!=6||videoWallBorder.size()!=6)I_Error((char*)"Video wall check: missing framed picture");
        if(M_CheckParm((char*)"-renderwallresize")){
            auto span=[](){const auto &v=videoWallPicture;return std::hypot(v[1].x-v[0].x,v[1].y-v[0].y);};
            float initial=span();
            if(!videoWallScroll(-2))I_Error((char*)"Video wall resize: aimed screen did not accept scrolling");
            videoWallBuild(camera,(float)videoWidth/videoHeight);float small=span();
            if(small>=initial)I_Error((char*)"Video wall resize: scroll down did not shrink screen");
            if(!videoWallScroll(4))I_Error((char*)"Video wall resize: scroll up was not accepted");
            videoWallBuild(camera,(float)videoWidth/videoHeight);
            if(span()<=small)I_Error((char*)"Video wall resize: scroll up did not enlarge screen");
            Uniforms away=camera;away.forward[0]*=-1;away.forward[1]*=-1;
            videoWallBuild(away,(float)videoWidth/videoHeight);
            if(videoWallScroll(1))I_Error((char*)"Video wall resize: scrolling away from screen changed it");
            videoWallBuild(camera,(float)videoWidth/videoHeight);
        }
        wallVideoChecked=true;
    }
    graffitiBuild(camera);
    for(const auto &paint:graffitiDraws)transient.push_back(&paint.vertices);
    transient.push_back(&graffitiMist);
    transient.push_back(&graffitiCan);
    transient.push_back(&handheldFlashlightVertices);transient.push_back(&handheldFlashlightBeam);
    pictureWallBuild(camera);
    for(const auto &picture:pictureWallDraws)transient.push_back(&picture.vertices);
    int pngWidth=0,pngHeight=0;bool pngFull=false;
    picturePreviewTexture=pictureWallPreview(pngWidth,pngHeight,pngFull);picturePreviewQuad.clear();
    if(picturePreviewTexture&&pngWidth&&pngHeight){
        float w=drawableWidth*(pngFull?1.f:.25f),h=w*pngHeight/pngWidth;
        float maxH=drawableHeight*(pngFull?1.f:.45f);if(h>maxH){w*=maxH/h;h=maxH;}
        float x=pngFull?(drawableWidth-w)*.5f:std::max(8.f,drawableHeight*.012f);
        float y=pngFull?(drawableHeight-h)*.5f:std::max(8.f,drawableHeight*.012f);
        screenQuad(picturePreviewQuad,2*x/drawableWidth-1,1-2*y/drawableHeight,2*w/drawableWidth,2*h/drawableHeight,0,0,1,1);
        transient.push_back(&picturePreviewQuad);
    }
    if(!videoWallPicture.empty()&&videoTexture){
        if(!videoBezel){
            unsigned bezel[64*64];
            for(int y=0;y<64;++y)for(int x=0;x<64;++x){
                int edge=std::min({x,y,63-x,63-y});
                unsigned grey=edge==0?10:edge==1?112:edge==2?62:edge==3?22:14;
                bezel[y*64+x]=0xff000000u|grey|(grey<<8)|(grey<<16);
                if(y>=60&&y<=61&&x>=49&&x<=54)bezel[y*64+x]=0xff55e088u;
            }
            videoBezel=gpuCreateTexture(GpuFormat::RGBA8,64,64,bezel,64*4);
        }
        transient.push_back(&videoWallBorder);transient.push_back(&videoWallPicture);
    }
    videoQuad.clear();videoBackdropQuad.clear();
    if(videoPlayer::visible&&!videoPlayer::onWall&&videoTexture&&videoWidth&&videoHeight){
        float vw=drawableWidth*std::clamp(videoPlayer::size,15,40)*.01f;
        float vh=vw*videoHeight/videoWidth;
        if(vh>drawableHeight*.45f){vw*=drawableHeight*.45f/vh;vh=drawableHeight*.45f;}
        float margin=std::max(8.f,drawableHeight*.012f);
        float x=margin,y=margin;
        if(videoPlayer::fullscreen){
            const unsigned black=0xff000000u;
            if(!videoBackdrop)videoBackdrop=gpuCreateTexture(GpuFormat::RGBA8,1,1,&black,4);
            screenQuad(videoBackdropQuad,-1,1,2,2,0,0,1,1);transient.push_back(&videoBackdropQuad);
            vw=std::min((float)drawableWidth,(float)drawableHeight*videoWidth/videoHeight);vh=vw*videoHeight/videoWidth;
            x=(drawableWidth-vw)*.5f;y=(drawableHeight-vh)*.5f;
        }
        screenQuad(videoQuad,2*x/drawableWidth-1,1-2*y/drawableHeight,2*vw/drawableWidth,2*vh/drawableHeight,0,0,1,1);
        transient.push_back(&videoQuad);
    }
    const float scanShift=scanPanelVisible&&!pdaActive?width-view.uiX-view.uiWidth+(settings.hudStyle<3?scanPopupSlide*view.uiWidth/320:0):0.f;
    scanPanelQuad.clear();
    if(scanPanelVisible&&!pdaActive){screenQuad(scanPanelQuad,2*(view.uiX+scanShift)/width-1,1-2*view.uiY/height,2*view.uiWidth/width,2*view.uiHeight/height,0,0,1,1);for(auto &v:scanPanelQuad)v.light=scanPopupAlpha;transient.push_back(&scanPanelQuad);}
    scanQuad.clear();
    if(scanVisible){
        float x=(view.uiX+scanShift+scanRect[0]*view.uiWidth/320)/width,y=(view.uiY+scanRect[1]*view.uiHeight/200)/height;
        screenQuad(scanQuad,x*2-1,1-y*2,scanRect[2]*view.uiWidth/320/width*2,scanRect[3]*view.uiHeight/200/height*2,0,0,1,1);
        if(scanPanelVisible&&!pdaActive)for(auto &v:scanQuad)v.light=scanPopupAlpha;transient.push_back(&scanQuad);
        for(auto &b:scanSprites)transient.push_back(&b.second);
    }
    pdaCursorQuad.clear();if(pdaActive&&pdaCursorTexture){float x=(view.uiX+(pdaCursor[0]-3)*view.uiWidth/320)/width,y=(view.uiY+(pdaCursor[1]-1)*view.uiHeight/200)/height;screenQuad(pdaCursorQuad,x*2-1,1-y*2,10.f*view.uiWidth/320/width*2,10.f*view.uiHeight/200/height*2,0,0,1,1);transient.push_back(&pdaCursorQuad);}
    engineBrandQuad.clear();
    if(Menu_BrandOpen()&&engineBrandTexture){
        // Fit the compact mark in the upper-right menu signature area.
        // Rotate in physical pixels so its aspect and tilt survive widescreen.
        float cx=view.uiX+246.f*view.uiWidth/320,cy=view.uiY+30.f*view.uiHeight/200;
        float w=136.f*view.uiWidth/320,h=w/engineBrandAspect,angle=-6.f*3.14159265f/180;
        auto vertex=[&](float x,float y,float u,float v){
            float px=cx+std::cos(angle)*x-std::sin(angle)*y,py=cy+std::sin(angle)*x+std::cos(angle)*y;
            return Vertex{2*px/width-1,1-2*py/height,0,u,v,1,MODE_SCREEN};
        };
        Vertex a=vertex(-w/2,-h/2,0,0),b=vertex(w/2,-h/2,1,0),c=vertex(w/2,h/2,1,1),d=vertex(-w/2,h/2,0,1);
        engineBrandQuad.insert(engineBrandQuad.end(),{a,b,c,a,c,d});
        transient.push_back(&engineBrandQuad);
    }
    arcadeRankQuad.clear();
    if((Arcade_MenuOpen()||Menu_BrandOpen())&&arcadeRankTexture){
        // Composite after palette/post-processing so purple stays purple.
        screenQuad(arcadeRankQuad,2*view.uiX/width-1,1-2*view.uiY/height,
            2*view.uiWidth/width,2*view.uiHeight/height,0,0,1,1);
        transient.push_back(&arcadeRankQuad);
    }
    arcadePodiumQuad.clear();float artRect[4];
    if(arcadePodiumTexture&&Arcade_PodiumRect(artRect)){
        // Logical menu coordinates locate the box; fit the original aspect
        // in physical pixels, then composite after the low-resolution HUD.
        float x=(view.uiX+artRect[0]*view.uiWidth/320)/width;
        float y=(view.uiY+artRect[1]*view.uiHeight/200)/height;
        float bw=artRect[2]*view.uiWidth/320/width*drawableWidth;
        float bh=artRect[3]*view.uiHeight/200/height*drawableHeight;
        float aw=std::min(bw,bh*1.5f),ah=aw/1.5f;
        x+=(bw-aw)*.5f/drawableWidth;y+=(bh-ah)*.5f/drawableHeight;
        screenQuad(arcadePodiumQuad,x*2-1,1-y*2,aw*2/drawableWidth,ah*2/drawableHeight,0,0,1,1);
        transient.push_back(&arcadePodiumQuad);
    }
    commentaryQuad.clear();
    if(commentaryVisible&&commentaryTexture){
        // Fit the unmodified PNG in physical pixels: no 320x200 resampling or
        // Doom pixel-aspect stretch. Nearest sampling preserves the pixel art.
        float x=(view.uiX+9*view.uiWidth/320)/width,y=(view.uiY+24*view.uiHeight/200)/height;
        float bw=28*view.uiWidth/320/width*drawableWidth,bh=28*view.uiHeight/200/height*drawableHeight;
        float pw=std::min(bw,bh*commentaryAspect),ph=pw/commentaryAspect;
        x+=(bw-pw)*.5f/drawableWidth;y+=(bh-ph)*.5f/drawableHeight;
        screenQuad(commentaryQuad,x*2-1,1-y*2,pw*2/drawableWidth,ph*2/drawableHeight,0,0,1,1);
        transient.push_back(&commentaryQuad);
    }
    romeroQuad.clear();
    if(romeroAge>=0 && romeroTexture){
        float t=romeroAge,rise=std::clamp(t/.15f,0.f,1.f),fly=std::clamp((t-.65f)/.6f,0.f,1.f);
        float h=1.0f*(1-.65f*fly),w=h*romeroAspect*drawableHeight/drawableWidth;
        float shake=(t>.15f&&t<.65f)?1.f:0.f;
        float cx=romeroCorner*1.5f*fly*fly+.055f*std::sin(t*173)*shake;
        float top=-1+(1-std::pow(1-rise,3.f))*1.3f+1.8f*fly*fly+.07f*std::sin(t*219)*shake;
        screenQuad(romeroQuad,cx-w*.5f,top,w,h,0,0,1,1);transient.push_back(&romeroQuad);
    }
    toastyQuad.clear();
    if(toastyVisible>0 && toastyTexture) {
        float h=.88f,w=h*toastyAspect*drawableHeight/drawableWidth;
        screenQuad(toastyQuad,1-w,-1+h*toastyVisible,w,h,0,0,1,1);
        transient.push_back(&toastyQuad);
    }
    lagQuad.clear();
    bool lagEligible=settings.lagIndicator&&worldPending&&gamestate==GS_LEVEL&&!lagLoading&&!paused&&!menuactive&&!pdaActive&&!r_photoactive&&!director_view_active&&!I_Render3DSettingsOpen()&&!screenshotPending&&!lagCapturePrevious;
#ifndef DOOM_TEST_DRIVER
    lagEligible=lagEligible&&(SDL_GetWindowFlags(gameWindow)&SDL_WINDOW_INPUT_FOCUS)!=0;
#endif
    auto lagPose=lagIndicator.sample(lagFrameNow,r_levelserial,lagEligible,settings.lagThreshold);
#ifdef DOOM_TEST_DRIVER
    if(M_CheckParm((char*)"-renderlagindicator")&&lagEligible)lagPose={true,1,2,-1};
#endif
    // Decode during ordinary warm-up, so the first warning adds no asset load.
    if(lagEligible&&!lagTexture){
        SDL_Surface *png=SDL_LoadPNG_IO(SDL_IOFromConstMem(lag_indicator_png,sizeof(lag_indicator_png)),true);
        SDL_Surface *rgba=png?SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32):nullptr;SDL_DestroySurface(png);
        if(rgba){lagTexture=gpuCreateTexture(GpuFormat::RGBA8,rgba->w,rgba->h,rgba->pixels,rgba->pitch);SDL_DestroySurface(rgba);}
    }
    if(lagPose.visible&&lagTexture){
        float ph=std::round(std::clamp(drawableHeight*.13f,34.f,171.f)),pw=std::round(ph*142/171);
        float px=std::round(drawableWidth-pw-12+lagPose.x*ph/171),py=std::round(12+lagPose.y*ph/171);
        screenQuad(lagQuad,px*2/drawableWidth-1,1-py*2/drawableHeight,pw*2/drawableWidth,ph*2/drawableHeight,0,0,1,1,lagPose.alpha,MODE_SCREEN);
        transient.push_back(&lagQuad);
    }
    for(const auto &draw:weapons)transient.push_back(&draw.vertices);
    std::vector<unsigned> settingsImage;settingsQuad.clear();guidePortraitQuad.clear();
    const bool settingsOpen=(I_Render3DSettingsOpen()||menuactive||gamestate==GS_DEMOSCREEN);
    static uint64_t settingsGpuTraceAt=0;
    const uint64_t settingsGpuTraceNow=SDL_GetTicksNS();
    const bool traceSettingsGpu=settingsOpen&&(!settingsGpuTraceAt||settingsGpuTraceNow-settingsGpuTraceAt>=5000000000ULL);
    if(traceSettingsGpu)settingsGpuTraceAt=settingsGpuTraceNow;
    if(settingsOpen) {layoutSettingsPanel(drawableWidth,drawableHeight,settingsImage);transient.push_back(&settingsQuad);if(!guidePortraitQuad.empty())transient.push_back(&guidePortraitQuad);}
    // Profiling: the scene goes in a command buffer of its own, timed by a
    // fence. The swapchain's may wait for the compositor, which in a window
    // keeps the display's rate even without vsync.
    SDL_GPUCommandBuffer *render=profile.enabled?SDL_AcquireGPUCommandBuffer(device):command;
    if(!render) I_Error((char*)"GPU command buffer: %s",SDL_GetError());
    uploadFrame(render,transient,sectorInfo(),palette,overlay,settingsImage);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: upload complete.\n");fflush(stderr);}
    stage(2);
    drawMonsterScan(render);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: monster scan complete.\n");fflush(stderr);}
    drawTeleporterPreview(render);
    drawReflection(render,view,camera);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: reflections complete.\n");fflush(stderr);}
    captureGlassProbes(render,camera);
    glassReflected=drawGlassReflection(render,view,camera);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: glass complete.\n");fflush(stderr);}
    bool wallReference=wallCraterReferenceNeeded();
    if(wallReference&&!sceneDepth){
        sceneDepth=createTexture(depthFormat,width,height,SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);
        if(!sceneDepth)I_Error((char*)"Could not allocate wall impact reference depth");
    }
    if(((drawMist||drawSmoke||r_photoactive||(worldPending&&settings.dynamicAO))&&msaa)||wallReference)drawMistDepth(render,view,camera);
    drawMainView(render,view,camera,drawMist,drawSmoke,msaa,weapons,hud,cross);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: main view complete.\n");fflush(stderr);}
    if(camera.materials[1]>0)drawBloom(render,view,camera,weapons);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: bloom complete.\n");fflush(stderr);}
    stage(3);
    if(render!=command)submitProfiled(render,frameStart);
    if(swapchain)present(command,swapchain,view,(int)drawableWidth,(int)drawableHeight);
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: presentation recorded.\n");fflush(stderr);}
    flushUploads();
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: uploads flushed.\n");fflush(stderr);}
    lagCapturePrevious=screenshotPending||renderCheckDue();
    if(lagCapturePrevious) {screenshotPending=false;capture(command,view,(int)drawableWidth,(int)drawableHeight);}
    else if(!swapchain&&M_CheckParm((char*)"-waitrendercheck")) {
        // Offscreen stress checks have no swapchain to bound frames in flight.
        // Keep this diagnostic path from accumulating unbounded upload buffers.
        SDL_GPUFence *fence=SDL_SubmitGPUCommandBufferAndAcquireFence(command);
        if(!fence)I_Error((char*)"GPU rendering failed: %s",SDL_GetError());
        if(!SDL_WaitForGPUFences(device,true,&fence,1))I_Error((char*)"GPU render check failed: %s",SDL_GetError());
        SDL_ReleaseGPUFence(device,fence);
    }
    else if(!SDL_SubmitGPUCommandBuffer(command)) I_Error((char*)"GPU rendering failed: %s",SDL_GetError());
    if(traceSettingsGpu){fprintf(stderr,"F4 GPU trace: command submitted.\n");fflush(stderr);}
    char renderer[64];snprintf(renderer,sizeof(renderer),"%s 3D",SDL_GetGPUDeviceDriver(device));
    if(renderer[0])renderer[0]=(char)toupper((unsigned char)renderer[0]);
    updateTitle(w,h,renderer);
    if(trace) {
        stage(4);auto end=SDL_GetTicksNS();
        double outside=previousEnd?(begin-previousEnd)/1e6:0,elapsed=(end-begin)/1e6;
        if(previousEnd&&(allFrames||elapsed+outside>16.67))
            fprintf(stderr,"Frame spike tic %d: total %.3f outside %.3f acquire %.3f prepare %.3f upload %.3f draw %.3f submit %.3f ms\n",gametic,elapsed+outside,outside,stages[0],stages[1],stages[2],stages[3],stages[4]);
        previousEnd=SDL_GetTicksNS();
    }
}

void I_Render3DSettingsMouse(float x,float y,int button) {
    float density=gameWindow?SDL_GetWindowPixelDensity(gameWindow):1;
    if(density<=0)density=1;
    float px=(x*density-settingsOrigin[0])/settingsScale,py=(y*density-settingsOrigin[1])/settingsScale;
    I_Render3DSettingsClick((int)std::floor(px),(int)std::floor(py),button);
}
