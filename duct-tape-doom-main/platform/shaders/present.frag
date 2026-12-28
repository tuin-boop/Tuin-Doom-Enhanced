#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set=2,binding=0) uniform sampler2D image;
layout(set=2,binding=1) uniform sampler2D bloom;
layout(set=2,binding=2) uniform sampler2D hud;
layout(set=2,binding=3) uniform sampler3D paletteLUT;
layout(std140,set=3,binding=0) uniform HudRect { vec4 hudRect; vec4 hudDock; };
layout(std140,set=3,binding=1) uniform Camera CAMERA_BLOCK c;
layout(set=2,binding=4) uniform sampler2D photoDepth;
layout(std140,set=3,binding=2) uniform Photo { vec4 photo; vec4 shutter; vec4 hsvAdjust; vec4 hsvBands; vec4 hsvPattern; };
#include "hsv_dither.glsl"
layout(set=2,binding=5) uniform sampler2D retroHud;
layout(set=2,binding=6) uniform sampler2D helmet;
layout(location=0) out vec4 outColor;
// Preserve all UI at native overlay resolution, including animated HUDs.
float uiCoverage(vec2 at){
    vec2 uv=(at-hudRect.xy)/hudRect.zw;
    float a=0.;
    if(all(greaterThanEqual(uv,vec2(0)))&&all(lessThanEqual(uv,vec2(1))))a=textureLod(hud,vec2(uv.x,uv.y*.5),0).a;
    if(at.y>=hudDock.z)a=1.;
    for(int group=0;group<3;++group){
        float shift=hudDock.x*(group==0?-hudRect.x:group==2?1.-hudRect.x-hudRect.z:0.);
        vec2 p=(at-hudRect.xy-vec2(shift,0))/hudRect.zw;
        float lo=group==0?0.:group==1?136./320.:202./320.;
        float hi=group==0?136./320.:group==1?202./320.:1.;
        if(p.x>=lo&&p.x<hi&&p.y>=0.&&p.y<=1.)a=max(a,textureLod(hud,vec2(p.x,.5+p.y*.5),0).a);
        p.y-=max(0.,hudDock.w);
        if(hudDock.w>=0.&&p.x>=lo&&p.x<hi&&p.y>=0.&&p.y<=1.)a=max(a,textureLod(retroHud,p,0).a);
    }
    return a;
}
float photoZ(vec2 uv){float d=textureLod(photoDepth,uv,0).r;return c.projection.z*c.projection.w/(c.projection.w-d*(c.projection.w-c.projection.z));}
// Opposite view-space slopes cancel on a flat receiver. Ignore depth
// breaks beyond the contact radius so distant scenery casts no halo.
float contactSlope(vec2 uv,float z,float radius){
    float dz=z-photoZ(uv);
    return dz*inversesqrt(radius*radius+dz*dz)*(1.-smoothstep(8.,22.,abs(dz)));
}
float contactAO(vec2 uv){
    float z=photoZ(uv);
    if(z<1.||z>850.)return 1.;
    vec2 px=1./vec2(textureSize(photoDepth,0));
    vec2 project=.5*c.projection.xy/z;
    float occ=0.;
    const vec2 axes[4]=vec2[](vec2(1,0),vec2(0,1),vec2(.707,.707),vec2(.707,-.707));
    for(int i=0;i<4;i++){
        float r=i<2?2.5:6.;
        vec2 delta=round(axes[i]*project*r/px)*px;
        float sum=contactSlope(uv+delta,z,r)+contactSlope(uv-delta,z,r);
        occ+=clamp(sum-.12,0.,1.);
    }
    return 1.-.095*occ*(1.-smoothstep(480.,850.,z));
}
void main() {
    vec2 sceneUV=vUV;
    bool retro=hudDock.y>0.;
    bool psx=c.style.y>.5;
    bool chunky=retro||psx;
    ivec2 cell=ivec2(0);
    if(chunky){
        float aspect=float(textureSize(image,0).x)/float(textureSize(image,0).y);
        vec2 grid=retro?vec2(hudDock.y*1.6*aspect/(4./3.),hudDock.y):vec2(round(240.*aspect),240.);
        cell=ivec2(floor(vUV*grid));
        vec2 snapped=(vec2(cell)+.5)/grid;
        if(uiCoverage(vUV)<.01&&uiCoverage(snapped)<.01)sceneUV=snapped;else chunky=false;
    }
    vec4 color=chunky?texelFetch(image,clamp(ivec2(sceneUV*vec2(textureSize(image,0))),ivec2(0),textureSize(image,0)-1),0):textureLod(image,vUV,0.0);
    // 253 marks a sky receiver, 254 an enhanced liquid. Both are
    // outside the heat-haze range. Test before any photo or heat effects.
    bool sky=abs(color.a*255.-253.)<.5;
    // Weapon silhouettes clear alpha. The moving metal rim covers the world
    // independently, while glass scratches still receive scene lighting.
    bool foreground=color.a<.004;
    if(shutter.y>.5){
        vec2 lens=(sceneUV*2.-1.-vec2(shutter.z,-shutter.w))/2.08;
        foreground=foreground||textureLod(helmet,lens,0.).a>.5;
    }
    if(!foreground&&c.style.z>.5&&!sky&&uiCoverage(vUV)<.01)color.rgb*=contactAO(sceneUV);
    if(photo.x>0.5&&photo.y>0.0){
        float z=photoZ(vUV),coc=clamp(abs(z-photo.z)/max(z,1.0)*photo.y*5.0,0.0,12.0);
        vec3 sum=color.rgb;float total=1.0;
        for(int i=0;i<24;++i){float a=float(i)*2.399963,r=sqrt((float(i)+.5)/24.0);
            vec2 uv=clamp(vUV+vec2(cos(a),sin(a))*r*coc/vec2(textureSize(image,0)),vec2(0),vec2(1));
            float other=photoZ(uv);float w=other<z-max(8.0,photo.z*.08)?0.0:1.0;
            sum+=textureLod(image,uv,0).rgb*w;total+=w;
        }color.rgb=sum/total;
    }
    // Heat haze: hot-air volumes left 1-heat in alpha. Rows of Doom pixels
    // slide sideways by whole Doom pixels at the tic rate, like an old
    // raster wobble; samples outside the hot area (weapon, HUD) are kept.
    float heat=1.0-color.a;
    if(!foreground&&heat>0.01&&c.fx2.x>0.0&&uiCoverage(vUV)<.01) {
        vec2 size=vec2(textureSize(image,0));
        float row=floor(vUV.y*size.y/c.fx2.x),tic=floor(c.fog.w*35.0);
        float shift=round(heat*(1.4*sin(row*0.83+tic*0.61)+0.7*sin(row*0.29-tic*0.37)));
        if(shift!=0.0) {
            vec4 moved=textureLod(image,vUV+vec2(shift*c.fx2.x/size.x,0.0),0.0);
            if(moved.a>.004&&moved.a<0.999) color.rgb=moved.rgb;
        }
    }
    if(!foreground&&c.materials.y>0.0) {
        vec2 uv=(vUV-hudRect.xy)/hudRect.zw;
        float coverage=all(greaterThanEqual(uv,vec2(0)))&&all(lessThanEqual(uv,vec2(1)))?textureLod(hud,vec2(uv.x,uv.y*.5),0.0).a:0.0;
        for(int group=0;group<3;++group) {
            float shift=hudDock.x*(group==0?-hudRect.x:group==2?1.0-hudRect.x-hudRect.z:0.0);
            vec2 panel=(vUV-hudRect.xy-vec2(shift,0))/hudRect.zw;
            float lo=group==0?0.0:group==1?136.0/320.0:202.0/320.0;
            float hi=group==0?136.0/320.0:group==1?202.0/320.0:1.0;
            if(panel.x>=lo&&panel.x<hi&&panel.y>=0.0&&panel.y<=1.0)
                coverage=max(coverage,textureLod(hud,vec2(panel.x,.5+panel.y*.5),0.0).a);
        }
        // Screen-like additive glow retains detail without clipping to white.
        vec3 glow=textureLod(bloom,sceneUV,0.0).rgb*(1.0-coverage)*0.8;
        color.rgb=1.0-(1.0-color.rgb)*exp(-glow);
    }
    // Detailed skies and enhanced liquids keep continuous cloud and haze gradients.
    // Retain the palette for classic skies.
    bool continuousColor=(sky&&c.skyLayers.w>0.)||(color.a>0.995&&color.a<0.998);
    if((c.materials.w>0.0&&!continuousColor)||(retro&&chunky)){
        vec3 src=saturate(color.rgb);
        vec3 nearest=texelFetch(paletteLUT,ivec3(round(src*31.0)),0).rgb;
        // A missing blue-grey ramp can turn a shaft into a hard silhouette.
        // Keep close palette matches, easing out only large blue errors.
        if(!(retro&&chunky)){
            float blue=smoothstep(.01,.07,src.b-max(src.r,src.g));
            float error=smoothstep(.035,.105,distance(src,nearest));
            nearest=mix(nearest,src,blue*error);
        }
        color.rgb=nearest;
    }
    if(hsvAdjust.x>.5&&uiCoverage(vUV)<.01){
        // GZDoom's scene shader excludes HUD/menu layers. Use drawable pixel
        // coordinates (bottom-up like gl_FragCoord in the supplied shader).
        vec2 pixel=floor(vec2(gl_FragCoord.x,hsvPattern.w-gl_FragCoord.y)/max(1.,floor(hsvPattern.x)));
        color.rgb=clamp(hsvd_colround(pixel,vec4(clamp(color.rgb,0.,1.),1.)).rgb,0.,1.);
    }
    if(photo.x>0.5){
        float l=dot(color.rgb,vec3(.2126,.7152,.0722));
        if(photo.w==1.0)color.rgb=vec3(l);
        else if(photo.w==2.0)color.rgb=mix(color.rgb,vec3(l)*vec3(1.2,.96,.72),.65);
        else if(photo.w==3.0)color.rgb=color.rgb*vec3(.80,1.03,1.20);
        else if(photo.w==4.0)color.rgb=clamp((mix(vec3(l),color.rgb,1.35)-.5)*1.15+.5,0.0,1.0);
    }
    if(psx&&chunky){
        // Apply signed offsets once per virtual pixel before dropping the low three bits.
        const int pattern[16]=int[16](-4,0,-3,1, 2,-2,3,-1, -3,1,-4,0, 3,-1,2,-2);
        float offset=float(pattern[(cell.y&3)*4+(cell.x&3)]);
        color.rgb=floor(clamp(round(color.rgb*255.)+offset,0.,255.)/8.)/31.;
    }
    outColor=vec4(mix(color.rgb,vec3(1.0),shutter.x),1.0);
}
