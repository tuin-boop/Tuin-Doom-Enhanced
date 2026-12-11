#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set=2,binding=0) uniform sampler2D image;
layout(location=0) out vec4 outColor;
void main(){vec4 paint=texture(image,vUV);outColor=vec4(paint.rgb*vTint,paint.a*vLight);}
