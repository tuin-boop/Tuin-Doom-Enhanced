#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set=2,binding=0) uniform sampler2D image;
layout(location=0) out vec4 outColor;
void main() {
    // Negative light selects the soft, bowed reflection of a ceiling fixture.
    if(vLight<0.){
        vec2 p=vUV*2.-1.;
        p.y-=.32*p.x*p.x;
        float falloff=1.-smoothstep(.45,1.,dot(p,p));
        float glow=exp(-dot(p,p)*3.)+.7*exp(-p.y*p.y*52.-p.x*p.x*5.);
        outColor=vec4(vTint,-vLight*falloff*glow);
    }else{
        outColor=textureLod(image,vUV,0.);
        outColor.a*=vLight;
    }
}
