#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Far-plane sky in uncovered pixels; early depth skips fog behind geometry.
// SURFACE: sky ceilings and the open band above lower sky neighbors, drawn
// into depth so the level beyond them stays hidden as in vanilla.
layout(early_fragment_tests) in;
layout(set=2,binding=0) uniform sampler2D image;
layout(set=2,binding=1) uniform sampler2D palette;
layout(std140,set=3,binding=0) uniform Camera CAMERA_BLOCK c;
layout(std140,set=3,binding=1) uniform Lights FLASH_BLOCK;
layout(std140,set=3,binding=2) uniform Fog FOG_BLOCK;
layout(location=0) out vec4 outColor;
#include "indexed.glsl"
// The flashlight beam ends at geometry; through the sky it would gather its
// whole length of fog and seem to light the sky itself.
#define NO_BEAM_FOG
#define NO_LOCAL_FOG
#include "lighting.glsl"
layout(set=2,binding=2) uniform sampler2D layers;
layout(set=2,binding=3) uniform sampler2D layerLight;
layout(set=2,binding=4) uniform sampler2D cloudField;
layout(set=2,binding=5) uniform sampler3D cloudNoise;

#define WEATHER_RAIN 1.0
#define WEATHER_SNOW 2.0
#define WEATHER_NUKAGE 3.0
#define WEATHER_SAND 4.0
#define WEATHER_ASH 5.0
#define WEATHER_FOG 6.0
#define WEATHER_DRY_ICE 7.0
#define WEATHER_FIRESTORM 8.0
uint pcgHash(uint v) {uint s=v*747796405u+2891336453u;uint w=((s>>((s>>28u)+4u))^s)*277803737u;return (w>>22u)^w;}
float hash3(ivec3 p) {return float(pcgHash(uint(p.x)+pcgHash(uint(p.y)+pcgHash(uint(p.z)))))/4294967295.0;}
float noise3(vec3 p) {
    ivec3 i=ivec3(floor(p));vec3 f=fract(p);f=f*f*(3.0-2.0*f);
    float a=mix(hash3(i),hash3(i+ivec3(1,0,0)),f.x),b=mix(hash3(i+ivec3(0,1,0)),hash3(i+ivec3(1,1,0)),f.x);
    float d=mix(hash3(i+ivec3(0,0,1)),hash3(i+ivec3(1,0,1)),f.x),e=mix(hash3(i+ivec3(0,1,1)),hash3(i+ivec3(1,1,1)),f.x);
    return mix(mix(a,b,f.y),mix(d,e,f.y),f.z);
}

#include "sky/clouds.glsl"
#include "sky/cloud_state.glsl"
#include "sky/cloud_field.glsl"
#include "sky/sun.glsl"
#include "sky/sun_rake.glsl"
#include "sky/rainbow.glsl"
#include "sky/cloud_volume.glsl"
#include "sky/rock_clouds.glsl"
#include "sky/depth.glsl"
#include "sky/city.glsl"
#include "sky/hell.glsl"
#include "sky/spire.glsl"
#include "sky/trees.glsl"
#include "sky/rays.glsl"


void main() {
    vec2 size=vec2(textureSize(image,0));
#ifdef SURFACE
    vec3 ray=normalize(vWorld-c.eye.xyz);
#else
    vec2 screen=vUV*2.0-1.0;
    vec3 ray=normalize(c.forward.xyz+c.right.xyz*screen.x/c.projection.x-c.up.xyz*screen.y/c.projection.y);
#endif
    // World-anchored cylinder: yaw and height come from the view ray, so the
    // sky no longer shears with pitch or stretches with FOV. Scaled a little
    // toward vanilla proportions; the horizon row moves down with it so the
    // painted top edge stays near 46 degrees up.
    float angle=atan(ray.y,ray.x);
    float rise=ray.z/max(length(ray.xy),1e-4);
    float v=skyHorizon()-rise*skyScale();
    vec2 uv=vec2(-angle/6.2831853*size.x*4.0,clamp(v,0.001,0.999)*size.y);
    bool filtered=c.effects.x>0.0;
    // Light distance softening: blend in a 2x2 texel box so the sky sits a
    // touch softer than the crisp walls in front of it. Taps stay inside the
    // texture rows so the top and bottom don't wrap into each other.
    vec4 color=indexed(image,palette,uv,filtered,true);
    vec3 soft=vec3(0);
    for(int i=0;i<4;++i) {
        vec2 o=vec2(i&1,i>>1)-0.5;
        soft+=indexed(image,palette,vec2(uv.x+o.x,clamp(uv.y+o.y,0.5,size.y-0.5)),filtered,true).rgb;
    }
    color.rgb=mix(color.rgb,soft/4.0,0.6);
    float towerDistance=1e30;
    if(c.skyLayers.w>0.0)color.rgb=skyDepth(ray,vec2(uv.x,v*float(depthSize().y)),towerDistance);
    // The sky's own low-row color, the tint of air at the horizon.
    vec3 low=vec3(0);
    for(int i=0;i<8;++i)
        low+=indexed(image,palette,vec2((float(i)+0.5)*size.x/8.0,size.y*0.92),false,true).rgb;
    low/=8.0;
    if(c.skyLayers.w>0.0&&cloudSky()&&c.skyExtent.z>0.0)low=hazeColor(depthSize());
    if(c.skyLayers.w>0.0&&fieldSky())low*=mix(1.0,weatherShade(),0.8);
    // Aerial perspective: contrast and saturation fall toward the horizon,
    // pulled toward a grey-tinted mix of that low color. Restrained overall.
    float air=0.12+0.33*(1.0-smoothstep(0.0,0.6,rise));
    if(c.skyLayers.w>0.0&&cloudSky()&&towerDistance<1e29)air*=0.4;
    if(c.skyLayers.w>0.0&&(hellSky()||citySky()))air*=0.3;
    float luma=dot(color.rgb,vec3(0.299,0.587,0.114));
    color.rgb=mix(color.rgb,mix(vec3(luma),low,0.6),air);
    // High-altitude haze in the sky's own upper-row color hides the clamped,
    // stretched top rows. It begins just above the frame top when looking
    // level and is opaque a little past the painted edge.
    float high=c.skyLayers.w>0.0?0.0:smoothstep(0.12,-0.08,v);
    if(high>0.0) {
        vec3 cap=vec3(0);
        for(int i=0;i<8;++i)
            for(int j=0;j<2;++j)
                cap+=indexed(image,palette,vec2((float(i)+0.5)*size.x/8.0,size.y*(0.03+0.08*float(j))),false,true).rgb;
        color.rgb=mix(color.rgb,cap/16.0,high);
    }
    // Past the painted bottom edge, fade into the low color the same way so
    // the clamped bottom row doesn't streak when looking down from a ledge.
    color.rgb=mix(color.rgb,low,smoothstep(0.88,1.02,v));
    // Haze toward the horizon in the sky's own low-row color, so distant
    // silhouettes meet a soft band rather than a hard painted edge.
    if(c.materials.z>0.0&&c.effects.z==0.0)
        color.rgb=mix(color.rgb,low,0.55*(1.0-smoothstep(-0.05,0.3,ray.z)));
    // The sun at the baked yaw and the height the sky paints it (c.outdoor.w;
    // bakeSun in scene3d/bake_sun.cpp, 40 degrees for DOOM): a small
    // disc and a wide glow in its tint. Smooth, like the softened sky around
    // it; a dither here shimmers over a large part of the sky.
    if(c.fx2.w>0.0) {
        vec3 toward=vec3(cos(c.fx2.z)*cos(c.outdoor.w),sin(c.fx2.z)*cos(c.outdoor.w),sin(c.outdoor.w));
        vec2 seen=sunSeen(ray);
        float disc=seen.x,glow=seen.y;
        if(towerDistance<1e29){disc=0.0;glow=0.0;}
        float amount=saturate(disc*0.75+glow)*c.fx2.w;
        color.rgb=mix(color.rgb,max(color.rgb,c.sun.rgb),saturate(disc*c.fx2.w))+c.sun.rgb*amount*(1.0-disc*0.5);
    }
    // Sky depth's cloud deck over the sky and behind the towers, after the
    // sun so thick cloud hides it, and the god rays the sun casts past them
    // (sky/clouds.glsl, sky/rays.glsl).
    if(c.skyLayers.w>0.0) {
        if(fieldSky()) {
            // The high layer goes as the weather closes in: under a storm you don't
            // see it, and through the deck's gaps it stood out as bright patches.
            if(fieldCirrus())color.rgb=mix(color.rgb,cirrusOver(color.rgb,ray,towerDistance),1.0-volumeWeather().y);
            color.rgb=volumeOver(color.rgb,ray,towerDistance);
            color.rgb=volumeScud(color.rgb,ray,towerDistance);
            if(treeSky())color.rgb=treeHorizon(color.rgb,ray);   // the painting's foot, trees and mist, under the clouds
        } else if(hellSky()) color.rgb=hellSmoke(color.rgb,ray,towerDistance);   // hell's own: smoke, no fair-weather cloud
        else {
            color.rgb=cirrusOver(color.rgb,ray,towerDistance);   // the high layer, under the deck
            color.rgb=deckOver(color.rgb,ray,towerDistance,hazeColor(depthSize()));
        }
        // A city's plumes stand on this side of its skyline and under the deck:
        // over the clouds and every building. Drawn before the clouds, they
        // showed only on the towers, which the clouds leave alone.
        if(citySky()) {
            vec3 eye=c.eye.xyz-c.skyLayers.xyz;
            color.rgb=citySmoke(cityLow(color.rgb,eye,ray,towerDistance),eye,ray);
        }
        color.rgb=godRays(color.rgb,ray,depthSize());
        color.rgb=rainbowOver(color.rgb,ray,towerDistance);   // (a sun shower's: skyState.w)
    }
    // Far rain: weather.cpp drops rain only in the map's open sectors near
    // the eye, and the sky (ceilings and the band over lower neighbors
    // included) hides everything past it, so the rain would end at the
    // courtyard walls and the sky ceiling. Past them it falls on in the sky
    // itself: two sheets of streaks one Doom pixel wide, about 900 and 1800
    // units out, world-anchored like the sky, falling at the rain's speed
    // and slanted by its wind, stepping at the tic rate. Pale, the far sheet
    // fainter, fading out toward the zenith.
    if(c.weather.x>0.0) {
        float pixel=160.0*c.projection.x; // Doom pixels per radian
        float tic=floor(c.fog.w*35.0)/35.0;
        vec2 across=vec2(-sin(angle),cos(angle));
        float slant=dot(c.weather.yz,across)/520.0;
        float drops=0.0;
        for(int layer=0;layer<2;++layer) {
            float far=layer==0?900.0:1800.0;
            vec2 cellAt=floor(vec2(angle,rise)*pixel);
            float column=floor(cellAt.x+slant*cellAt.y+0.5)+float(layer)*7919.0;
            float seed=fract(sin(column*12.9898+float(layer)*78.233)*43758.5453);
            if(seed>=0.45*c.weather.x) continue;
            float period=36.0+28.0*fract(seed*91.7),streak=3.0+4.0*fract(seed*37.1);
            float along=cellAt.y+520.0/far*pixel*tic+seed*period*11.0;
            if(mod(along,period)<streak) drops=max(drops,layer==0?0.42:0.22);
        }
        drops*=1.0-smoothstep(0.9,1.8,rise);
        color.rgb=mix(color.rgb,max(color.rgb*1.5,low*1.3+0.05),drops);
    }
    // An episode whose outdoors lie dark (Game_Mood) dims its sky with them,
    // and its hour can tint it.
    color.rgb*=c.mood.x*c.mood.yzw;
    if(c.skyLayers.w>0.0&&fieldSky())color.rgb*=skyBurns()?mix(vec3(1),vec3(1.35,1.1,1)*(cloudSky()?0.55:1),c.skyState.y):vec3(mix(1,mix(0.45,0.95,skyDarkness()),c.skyState.y));
    vec4 fog=fogAlong(c.eye.xyz+ray*2000.0);
    color.rgb=(color.rgb*fog.a+fog.rgb)*c.fx.x;
    // Mirror pass (world.frag): the sky is far, but stays a faint reflection.
    // Sky portals write real depth to hide geometry. Reserve alpha 253
    // for them so contact AO ignores the invisible portal edges.
    color.a=(c.water.z==0.0&&c.water.w>0.0)?0.35:253.0/255.0;
    outColor=color;
}
