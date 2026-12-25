#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set=2,binding=0) uniform sampler2D cloud;
layout(set=2,binding=1) uniform sampler2D depth;
layout(set=2,binding=2) uniform sampler2D seams;
layout(set=2,binding=3) uniform sampler2D roomBake;
layout(set=2,binding=4) uniform sampler2D sunMap;
layout(std430,set=2,binding=5) readonly buffer Sectors { vec4 sectorInfo[]; };
layout(std140,set=3,binding=0) uniform Camera CAMERA_BLOCK c;
layout(location=0) out vec4 outColor;
float heightFogTau(float oz,float pz,float distance,float density,float falloff,float reference) {
    float x=falloff*abs(pz-oz);
    float f=x<1e-3?1.0-x*0.5+x*x/6.0:(1.0-exp(-x))/x;
    return density*distance*exp(clamp(-falloff*(min(oz,pz)-reference),-80.0,80.0))*f;
}
// World-space drifting density shared by the QuakeVR-style light volumes.
float airHash(vec3 cell) {
    vec3 h=fract(cell*vec3(.1031,.1030,.0973));
    h+=dot(h,h.yzx+33.33);
    return fract((h.x+h.y)*h.z);
}
float airNoise(vec3 p) {
    vec3 a=floor(p),f=smoothstep(vec3(0),vec3(1),fract(p));
    vec3 x=vec3(1,0,0),y=x.zxy,z=x.yzx;
    return mix(mix(mix(airHash(a),airHash(a+x),f.x),mix(airHash(a+y),airHash(a+x+y),f.x),f.y),
               mix(mix(airHash(a+z),airHash(a+x+z),f.x),mix(airHash(a+y+z),airHash(a+x+y+z),f.x),f.y),f.z);
}
// Project air samples down the sunlight direction to the visibility
// map. Require the projected floor to be at the same elevation, so
// a sunlit yard cannot project its shadow pattern into a basement.
uint roomAt(vec2 xy){
    ivec2 cell=ivec2(floor((xy-c.map.xy)*c.map.z));
    if(any(lessThan(cell,ivec2(0)))||any(greaterThanEqual(cell,textureSize(seams,0))))return 65535u;
    return uint(round(texelFetch(seams,cell,0).x*65535.0));
}
float dustDensity(vec3 p){
    vec2 uv=p.xy+p.z*vec2(.47,-.73);
    return .42+textureLod(cloud,uv/105.+c.fog.w*vec2(.018,-.012),0.).r;
}
vec4 sunlight(vec3 ray,float stop){
    vec3 sun=vec3(vUV,vLight);
    // Outdoor glare belongs to the sun-facing sky. Horizontal bearing
    // separates opposite views even when the camera is pitched up.
    float bearing=dot(ray.xy,sun.xy)/max(.001,length(ray.xy)*length(sun.xy));
    float facing=smoothstep(.04,.94,bearing)*smoothstep(.05,.94,dot(ray,sun));
    float sum=0.;
    const float stepSize=20.;
    float jitter=bayer4(ivec2(gl_FragCoord.xy));
    for(int i=0;i<32;++i){
        float base=float(i)*stepSize;
        if(base>=stop)break;
        float ds=min(stepSize,stop-base);
        float t=base+ds*(.2+.6*jitter);
        vec3 p=c.eye.xyz+ray*t;
        uint id=roomAt(p.xy);
        if(id>=vLightMask.y)continue;
        vec4 room=sectorInfo[id];
        if(p.z<room.y||p.z>room.z)continue;
        vec2 foot=p.xy-sun.xy*((p.z-room.y)/max(.1,sun.z));
        uint target=roomAt(foot);
        if(target>=vLightMask.y||abs(sectorInfo[target].y-room.y)>6.)continue;
        vec2 uv=(foot-c.map.xy)*c.map.z/vec2(textureSize(sunMap,0));
        float vis=textureLod(sunMap,uv,0.).b;
        if(vis<.01)continue;
        // Reduce the broad veil over open ground. Keep shafts defined
        // beside rooflines and other breaks in the sun shadow.
        float density=dustDensity(p);
        if(room.w>0.){
            vec2 side=vec2(-sun.y,sun.x)*48.*c.map.z/vec2(textureSize(sunMap,0));
            float adjacent=min(textureLod(sunMap,uv+side,0.).b,textureLod(sunMap,uv-side,0.).b);
            density*=mix(.88,.16,adjacent)*mix(.035,1.,facing);
        }
        sum+=vis*density*ds*smoothstep(0.,36.,t)*(1.-smoothstep(384.,640.,t));
    }
    float phase=mix(1.,.88/pow(1.1225-.7*dot(ray,sun),1.5),vSun.y);
    return vec4(vTint*c.fx.x,.24*(1.-exp(-sum*.0038*phase)));
}
// Intersect the view ray with a doorway prism or lamp cone's bounding
// box before integrating. Screen depth clips opaque actors and walls.
vec4 localLight(vec3 ray,float stop){
    bool lamp=vSun.y<0.;
    vec3 axis=lamp?vec3(0,0,-1):vec3(vUV,0);
    vec3 across=lamp?vec3(1,0,0):vec3(-axis.y,axis.x,0);
    mat3 basis=transpose(mat3(across,cross(axis,across),axis));
    vec3 origin=basis*(c.eye.xyz-vTint),dir=basis*ray;
    vec2 radius=abs(vSun.xy);
    vec3 inv=1./mix(dir,vec3(.000001),lessThan(abs(dir),vec3(.000001)));
    vec3 a=(vec3(-radius,0)-origin)*inv,b=(vec3(radius,vLight)-origin)*inv;
    vec3 lo=min(a,b),hi=max(a,b);
    float start=max(0.,max(lo.x,max(lo.y,lo.z)));
    float end=min(stop,min(hi.x,min(hi.y,hi.z)));
    if(end<=start)discard;
    vec4 tint=unpackUnorm4x8(vLightMask.x);
    float ds=(end-start)/10.,sum=0.;
    for(int i=0;i<10;++i){
        float t=start+(float(i)+.5)*ds;
        vec3 q=origin+dir*t;
        float u=q.z/vLight;
        vec2 r=abs(q.xy)/radius;
        float edge=lamp?1.-smoothstep(.15,1.,length(r)/(.30+.70*u)):
                         1.-smoothstep(.56,1.,max(r.x,r.y));
        // A ceiling bank starts at its emitting footprint. Round the
        // corners and spread the light gently as it leaves the panel.
        if(lamp&&vUV.x>0.){
            vec2 halfSize=mix(.88*vUV,radius,u);
            vec2 qEdge=abs(q.xy)/halfSize;
            edge=1.-smoothstep(.48,1.,length(max(qEdge-.32,vec2(0)))+.32);
        }
        if(lamp&&vUV.x<0.){
            float d=length(vec3(r,2.*u-1.));
            edge=1.-smoothstep(.06,1.,d);
            u=0.;
        }else if(!lamp&&vStatic==1u){
            float width=radius.x-24.+24.*sqrt(u);
            edge=(1.-smoothstep(.15,1.,abs(q.x)/width))*(1.-smoothstep(.67,1.,r.y));
        }
        if(edge<=0.)continue;
        vec3 p=c.eye.xyz+ray*t;
        if(roomAt(p.xy)!=vLightMask.y)continue;
        sum+=edge*(1.-smoothstep(.04,1.,u))*dustDensity(p)*smoothstep(0.,16.,t);
    }
    // Long sightlines through an array should not hit the same opacity
    // ceiling as a single fixture on every overlapping panel.
    float opacity=.34;
    if(lamp&&vUV.x>0.){
        float tiles=vUV.x*vUV.y/1024.;
        opacity*=inversesqrt(1.+.38*max(0.,tiles-4.));
    }
    return vec4(tint.rgb*c.fx.x,opacity*(1.-exp(-sum*ds*(lamp?.040:(vStatic==1u?.048:.022))*tint.a)));
}
void main() {
    float d=texelFetch(depth,ivec2(gl_FragCoord.xy),0).r;
    float sceneZ=c.projection.z*c.projection.w/(c.projection.w-d*(c.projection.w-c.projection.z));
    if((vMode&MODE_SCREEN)!=0u) {
        // Integrate light through the air up to the nearest visible surface.
        vec2 slope=vWorld.xy/c.projection.xy;
        vec3 ray=normalize(c.forward.xyz+c.right.xyz*slope.x+c.up.xyz*slope.y);
        if((vMode&MODE_SUNBEAM)!=0u){
            float limit=sceneZ/max(.001,dot(ray,c.forward.xyz));
            if(vSun.x>1.5&&vSun.x<2.5){outColor=sunlight(ray,limit);return;}
            if(vSun.x>=2.5){outColor=localLight(ray,limit);return;}
            // A stable integration lattice along the ray. Only the density
            // drifts. No temporal jitter or dependence on the camera sector.
            float stop=min(768.0,sceneZ/max(.001,dot(ray,c.forward.xyz)));
            vec3 haze=vec3(0);
            float tau=0.0;
            ivec2 size=textureSize(seams,0);
            for(int i=0;i<32;++i){
                float start=24.0*float(i);
                if(start>=stop)break;
                float stepLen=min(stop-start,24.0);
                float t=start+.5*stepLen;
                vec3 pos=c.eye.xyz+ray*t;
                ivec2 cell=ivec2(floor((pos.xy-c.map.xy)*c.map.z));
                if(any(lessThan(cell,ivec2(0)))||any(greaterThanEqual(cell,size)))continue;
                uint id=uint(round(texelFetch(seams,cell,0).x*65535.0));
                if(id>=vLightMask.y)continue;
                vec4 room=sectorInfo[id];
                if(pos.z<room.y||pos.z>=room.z)continue;
                // QuakeVR shaft density: two world-space octaves advected at
                // 10 units/s. Sample the broader air at every fourth step.
                if(vSun.x>.5&&(i&3)==1){
                    vec2 uv=clamp((pos.xy-c.map.xy)*c.map.z,vec2(.5),vec2(size)-.5)/vec2(size);
                    vec3 light=vec3(.11+.42*room.x);
                    if(c.bake.x>0.0){
                        vec2 st=uv*vec2(1,.25);
                        float h=clamp((pos.z-room.y)/max(room.z-room.y,1.0),0.0,1.0);
                        light+=mix(textureLod(roomBake,st,0.).rgb,textureLod(roomBake,st+vec2(0,.25),0.).rgb,h)*1.25;
                    }
                    vec3 p=(pos+vec3(3,1,-10)*c.fog.w)/36.;
                    float n=mix(airNoise(p),airNoise(2.6*p+17.),.35);
                    float cloudWeight=smoothstep(.31,.77,n)*(.2+1.45*n);
                    float span=min(96.0,max(0.,stop-start));
                    float amount=span*.00085*cloudWeight*(1.-smoothstep(480.,768.,t));
                    amount*=room.w>0.0?.25:1.0;
                    // A faint warm scattering component stays visible in dark passages.
                    haze+=min(vec3(.26,.225,.19)+light,vec3(1.0))*amount;
                    tau+=amount;
                }
                if(vSun.y<.5)continue;
                vec4 vapor=sectorInfo[vLightMask.x+id];
                if(vapor.w==0.0)continue;
                float h=(pos.z-room.y)/abs(vapor.w);
                if(h<0.0||h>=1.0)continue;
                vec2 uv=pos.xy+pos.z*vec2(.6,-.7);
                float n=textureLod(cloud,uv/128.0+c.fog.w*vec2(.018,-.012),0.0).r;
                float detail=textureLod(cloud,uv/53.0+c.fog.w*vec2(-.021,.009),0.0).r;
                // Vary the vapor ceiling slowly, keeping a continuous base.
                float billow=smoothstep(.18,.82,.72*n+.28*detail);
                float density=(1.0-smoothstep(.02,.52+.48*billow,h))*(.46+1.25*billow);
                density*=1.0-smoothstep(520.0,768.0,t);
                float amount=density*stepLen*.0042;
                // Scatter light from the pool near its surface without
                // increasing extinction or adding another layer of fog.
                float glow=vapor.w<0.?1.-smoothstep(.0,.78,h):0.;
                haze+=vapor.rgb*amount*(1.+glow*(.65+.65*billow));
                tau+=amount;
            }
            float opacity=.74*(1.0-exp(-tau));
            outColor=vec4((.091+.43*haze/max(tau,.001))*c.fx.x,opacity);
            return;
        }
        vec3 axis=normalize(vec3(vUV,vLight));
        float cosRay=dot(ray,axis);
        float start=max(0.0,dot(vTint,axis)/max(cosRay,0.001));
        float stop=min(sceneZ/max(dot(ray,c.forward.xyz),0.001),start+vSun.x);
        if(cosRay<0.25||stop<=start){outColor=vec4(0);return;}
        // Reject rays outside the outer cone before sampling cloud noise.
        // Squared radial distance minus squared cone radius is quadratic in t.
        float axial=dot(vTint,axis);
        vec3 side=ray-axis*cosRay, offset=vTint-axis*axial;
        float base=1.55-axial*0.195, slopeR=cosRay*0.195;
        float a=dot(side,side)-5.0*slopeR*slopeR;
        float b=dot(side,offset)+5.0*base*slopeR;
        float h=dot(offset,offset)-5.0*base*base;
        float closest=a>0.0?clamp(b/a,start,stop):start;
        if(min((a*closest-2.0*b)*closest,(a*stop-2.0*b)*stop)+h>0.0){
            outColor=vec4(0);return;
        }
        float scatter=0.0;
        // Quadratic spacing concentrates samples near the lens.
        for(int i=0;i<14;i++){
            float u=(float(i)+0.5)/14.0;
            float t=start+(stop-start)*u*u;
            vec3 q=ray*t-vTint;
            float z=max(dot(q,axis),0.0);
            vec3 radial=q-axis*z;
            float r2=dot(radial,radial);
            float width=1.55+z*0.195;
            float r=r2/(width*width);
            if(r>5.0)continue;
            float cone=(exp2(-2.2*r)+0.23*exp2(-0.75*r))*(1.0-smoothstep(3.0,5.0,r));
            vec3 pos=c.eye.xyz+ray*t;
            vec2 uv=pos.xy+pos.z*vec2(0.47,-0.73);
            float cloudiness=textureLod(cloud,uv/85.0+c.fog.w*vec2(0.012,-0.008),0.0).r;
            float density=0.62+0.78*cloudiness;
            scatter+=cone*density*(2.0*u/14.0)*(stop-start)/(66.0+z);
        }
        vec3 tint=mix(vec3(1.0,0.96,0.86),vec3(1.0,0.86,0.62),vSun.y);
        outColor=vec4(tint*c.fx.x,0.17*(1.0-exp(-0.68*scatter)));
        return;
    }
    float layerZ=dot(vWorld-c.eye.xyz,c.forward.xyz);
    vec3 delta=vWorld-c.eye.xyz;
    float distance=length(delta);
    float transmission=exp(-heightFogTau(c.eye.z,vWorld.z,distance,c.fog.x,c.fog.y,c.fog.z));
    if((vMode&MODE_SUNBEAM)!=0u) {
        // sunU identifies the optional volume in the additive shaft pass.
        if(vSun.x>0.0){
            float gap=sceneZ-layerZ;
            if(gap<=0.0)discard;
            float weight=vLight;
            if(vSun.x<1.5){ // two flashlight shells, facing and eye fade baked into vertices
                weight*=saturate(gap/6.0);
            }else{
                weight*=saturate(gap/24.0)*smoothstep(8.0,40.0,distance)*(1.0-smoothstep(1200.0,1600.0,distance));
                float edge=max(0.0,1.0-dot(vUV,vUV));
                weight*=edge*edge;
                if(weight<.0004)discard;
                vec3 p=(vWorld+vec3(3,1,-10)*c.fog.w)/36.0;
                weight*=.2+1.45*mix(airNoise(p),airNoise(2.6*p+17.0),.35);
            }
            outColor=vec4(vTint*c.fx.x,weight);
            return;
        }
        discard;
    }
    float soft=saturate((sceneZ-layerZ)/8.0);
    // Suppress sheets edge-on and soften the camera crossing a layer.
    soft*=smoothstep(0.025,0.18,abs(delta.z)/max(distance,0.001));
    soft*=smoothstep(0.0,3.0,abs(delta.z));
    vec2 uv=vWorld.xy/160.0+vec2(c.fog.w*0.009,c.fog.w*0.005)+vUV;
    float noise=textureLod(cloud,uv,0.0).r;
    float alpha=vLight*(0.25+noise*0.75)*soft;
    outColor=vec4(mix(fogHaze(c.fx.yzw),vTint,transmission)*c.fx.x,alpha);
}
