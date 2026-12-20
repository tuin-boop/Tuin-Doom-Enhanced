// QuakeVR carved-decal profile adapted from vr_glsl_world.h, GPL-2.0.
// Local q and parent UV share the source texel scale. No depth/collision writes.
float dentRag(vec2 dir,vec2 rot,bool wall){
    float c=dir.x*rot.x-dir.y*rot.y,s=dir.x*rot.y+dir.y*rot.x;
    float rag=1.+.08*(4.*c*c*c-3.*c)+.06*(2.*c*s)+.04*(3.*s-4.*s*s*s);
    // Broken wall material has a stronger, independently rotated perimeter.
    if(wall)rag+=.12*(8.*c*c*c*c-8.*c*c+1.)+.10*(16.*s*s*s*s*s-20.*s*s*s+5.*s);
    return max(.55,rag);
}
float dentProfile(float x,float depth,bool blast){
    float x2=x*x,b=max(1.-x2,0.);
    float bowl=blast?b*(1.-.35*x2):b;
    float rr=(x-1.)/(blast?.35:.25);
    return -depth*bowl+depth*(blast?.4:.32)*exp(-rr*rr);
}
float dentHeight(vec2 q,float radius,float depth,float shape){
    bool wall=mod(shape,2.)>.5,blast=shape>1.5;
    float angle=float(vStatic&65535u)*.000095875;vec2 rot=vec2(cos(angle),sin(angle));
    if(wall&&!blast){
        // QuakeVR CarveHeight's faceted style: an irregular eight-sided
        // perimeter and three linear radial rings rather than a smooth cup.
        float c=rot.x,s=rot.y;q=mat2(c,s,-s,c)*q;
        q*=vec2(mix(.84,1.14,float((vStatic>>16u)&255u)/255.),mix(.85,1.13,float((vStatic>>24u)&255u)/255.));
        const float sector=.78539816;
        float a=floor(atan(q.y,q.x==0.&&q.y==0.?1.:q.x)/sector)*sector;
        vec2 d0=vec2(cos(a),sin(a)),d1=vec2(d0.x-d0.y,d0.x+d0.y)*.70710678;
        vec2 v0=d0*(radius*dentRag(d0,rot,true)),v1=d1*(radius*dentRag(d1,rot,true));
        float x=(q.x*(v1.y-v0.y)+q.y*(v0.x-v1.x))/(v0.x*v1.y-v0.y*v1.x);
        float ring=x*3.,near=floor(ring)/3.;
        return mix(dentProfile(near,depth,blast),dentProfile(near+1./3.,depth,blast),fract(ring));
    }
    float r=length(q);vec2 dir=r>.0001?q/r:vec2(1,0);
    return dentProfile(r/(radius*dentRag(dir,rot,false)),depth,blast);
}
vec3 dentIllumination(vec3 n,vec3 bent){
    vec3 illumination=vec3(clamp(vLight,.04,1.))+unpackUnorm4x8(vLampTint).rgb;
    if(c.effects.z!=0.)return vec3(1);
    float stipple=flashStipple(vWorld,n);vec3 beam=vec3(0);
    for(uint i=0u;i<flashCount;++i){
        if(c.bake.x>0.&&lights[i].baked>.5)continue;
        float amount=flashAt(vWorld,n,i,stipple);if(amount<=0.)continue;
        float facing=mix(flashFacing(vWorld,n,i),flashFacing(vWorld,bent,i),.55);
        if(classicBeam(i))beam+=lights[i].color.rgb*beamSteps(amount)*facing;
        else illumination+=lights[i].color.rgb*amount*facing;
    }
    illumination=clamp(illumination+c.flashlightTint.rgb,vec3(0),vec3(2.2));
    return illumination+beam*max(BEAM_CEILING-illumination,vec3(0));
}
vec4 carvedImpact(){
    vec2 q=vSun;float radius=vTint.r,depth=vTint.g,shape=vTint.b;
    if(length(q)>radius*1.6)discard;
    vec3 dp1=dFdx(vWorld),dp2=dFdy(vWorld);vec2 dq1=dFdx(q),dq2=dFdy(q);
    float det=dq1.x*dq2.y-dq1.y*dq2.x;
    if(abs(det)<1e-10)discard;
    vec3 t=normalize((dp1*dq2.y-dp2*dq1.y)/det),b=normalize((dp2*dq1.x-dp1*dq2.x)/det);
    vec3 n=normalize(cross(t,b)),eye=normalize(vToEye);if(dot(n,eye)<0.)n=-n;
    vec2 ray=vec2(dot(eye,t),dot(eye,b))/max(.25,dot(eye,n));ray=clamp(ray,vec2(-3),vec2(3));
    float lo=-depth*.4,hi=depth;
    // Twelve fixed march steps and four refinements, only on the small mark.
    float hit=hi,previous=lo;
    for(int i=0;i<12;++i){float at=mix(lo,hi,float(i)/11.);
        if(at>=-dentHeight(q-ray*at,radius,depth,shape)){hit=at;break;}previous=at;}
    for(int i=0;i<4;++i){float at=(previous+hit)*.5;
        if(at>=-dentHeight(q-ray*at,radius,depth,shape))hit=at;else previous=at;}
    vec2 at=q-ray*hit;float h=dentHeight(at,radius,depth,shape);
    float e=max(.15,radius*.025);
    vec2 slope=vec2(dentHeight(at+vec2(e,0),radius,depth,shape)-dentHeight(at-vec2(e,0),radius,depth,shape),
                    dentHeight(at+vec2(0,e),radius,depth,shape)-dentHeight(at-vec2(0,e),radius,depth,shape))/(2.*e);
    vec3 bent=normalize(n-t*slope.x-b*slope.y);
    float deep=clamp(-h/depth,0.,1.);float shade;vec3 illumination;
    if(shape>1.5){
        // The floor's original light direction, expressed in the surface's
        // texture frame: identical blast shading on walls, floors and ceilings.
        vec3 light=normalize(n-t*.4-b*.3);float base=max(.3,dot(n,light));
        shade=clamp(max(.12,dot(bent,light))/base,.2,abs(n.z)<.5?1.:1.15);
        // Keep the carved bowl/scorch shading, but illuminate its material
        // with the same occluded flashlight and dynamic lights as bullet chips.
        shade*=1.-(abs(n.z)<.5?.45:.35)*deep;
        // Surface-specific black shading keeps floors stronger and walls lighter. Preserve the
        // distorted material, raised-lip highlights and full light response.
        if(shade<1.)shade=mix(1.,shade,abs(n.z)<.5?.50:.80);
        illumination=dentIllumination(n,bent);
        // A conservative wall-material response keeps the distorted texture
        // from reading as a pale patch against the surrounding shaded face.
        if(abs(n.z)<.5)illumination*=.75;
    }else{
        // Bullet chips need material on their sides and a black puncture,
        // rather than the whole footprint darkening without room lighting.
        vec3 light=normalize(n*.8-b*.6);float base=dot(n,light);
        shade=clamp(dot(bent,light)/base,.65,1.35);
        shade*=1.-.45*deep*deep;
        shade*=mix(.22,1.,smoothstep(.165,.30,length(at)/radius));
        illumination=dentIllumination(n,bent);
    }
    vec2 uv=vUV+(at-q),size=vec2(textureSize(image,0));
    float index=floor(textureLod(image,(floor(mod(uv,size))+.5)/size,0).r*255.+.5);
    vec3 color=texelFetch(dentPalette,ivec2(int(index),0),0).rgb;
    float alpha=1.-smoothstep(1.25,1.6,length(q)/radius);
    // Blend only the actual recess/rim, not a circular stain around it.
    if(mod(shape,2.)>.5)alpha*=clamp(abs(h)/depth*8.+length(slope)*2.,0.,1.);
    vec3 result=color*illumination*shade;
    bool sampledWall=shape>1.5&&abs(n.z)<.5&&dentSceneInfo.z>.5;
    if(sampledWall){
        // Distort the rendered image itself. Multiplying a shifted paint
        // sample by the unshifted image leaves the original dark panel seam
        // visible, producing doubled seams on multi-part walls.
        vec2 centreUV=gl_FragCoord.xy*dentSceneInfo.xy;
        vec3 receiver=textureLod(dentScene,centreUV,0).rgb;
        vec2 shift=at-q;vec3 displaced=vWorld+t*shift.x+b*shift.y;
        vec3 delta=displaced-c.eye.xyz;float viewZ=dot(delta,c.forward.xyz);
        vec2 projected=vec2(dot(delta,c.right.xyz)*c.projection.x,-dot(delta,c.up.xyz)*c.projection.y)/max(viewZ,.01);
        vec2 pixel=dentViewport.xy+(projected*.5+.5)*dentViewport.zw;
        bool inside=all(greaterThanEqual(pixel,dentViewport.xy))&&all(lessThan(pixel,dentViewport.xy+dentViewport.zw));
        float valid=0.;vec3 warped=receiver;
        if(inside&&viewZ>c.projection.z){
            vec2 sourceUV=pixel*dentSceneInfo.xy;
            float z=textureLod(dentSceneDepth,sourceUV,0).r;
            float surfaceZ=c.projection.z*c.projection.w/(c.projection.w-z*(c.projection.w-c.projection.z));
            float tolerance=max(1.5,viewZ*.015);
            valid=1.-smoothstep(tolerance,tolerance*2.,abs(surfaceZ-viewZ));
            warped=textureLod(dentScene,sourceUV,0).rgb;
        }
        result=mix(receiver,warped,valid)*shade;
    }
    // Decals are drawn after the world, so they must receive its fog and
    // exposure here too, or they stand out as the surrounding room dims.
    if(shape>1.5&&!sampledWall){
        vec4 fog=fogAlong(vWorld);result=result*fog.a+fog.rgb;
        if(c.effects.z==0.)result*=c.fx.x;
        if(c.effects.z==32.)result=1.-result;
    }
    return vec4(result,alpha);
}
