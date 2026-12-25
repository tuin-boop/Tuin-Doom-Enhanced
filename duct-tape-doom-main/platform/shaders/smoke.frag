#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set=2,binding=0) uniform sampler2D image;
layout(set=2,binding=1) uniform sampler2D depth;
layout(std140,set=3,binding=0) uniform Camera CAMERA_BLOCK c;
layout(location=0) out vec4 outColor;
void main(){
    vec2 uv=vUV/vec2(textureSize(image,0));
    vec4 paint=texture(image,uv);
    bool rgba=(vMode&MODE_RGBA_EFFECT)!=0u;
    float coverage=rgba?paint.a:paint.g;
    // Full scene depth includes nearby walls, ceilings, floors and monsters.
    // No depth attachment is bound in this pass: sampling cannot feed back.
    float d=texelFetch(depth,ivec2(gl_FragCoord.xy),0).r;
    float sceneZ=c.projection.z*c.projection.w/(c.projection.w-d*(c.projection.w-c.projection.z));
    float layerZ=dot(vWorld-c.eye.xyz,c.forward.xyz);
    bool compact=(vMode&MODE_SOFT_PARTICLE)!=0u;
    float soft=smoothstep(0.0,compact?3.5:24.0,sceneZ-layerZ);
    soft*=(vMode&MODE_MUZZLE_FUME)!=0u?smoothstep(1.0,5.0,layerZ):smoothstep(4.0,32.0,layerZ);
    // Even an authored texture with a nonzero border cannot expose its quad.
    vec2 rim=min(uv,vec2(1)-uv);
    if(!compact)soft*=smoothstep(0.0,.07,min(rim.x,rim.y));
    outColor=vec4((rgba?paint.rgb:vec3(1))*vTint,coverage*vLight*soft);
}
