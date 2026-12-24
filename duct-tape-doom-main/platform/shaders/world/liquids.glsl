// Native adaptation of ProjectRemap LTP 6.7. Liquid materials borrow the
// glass sampler. The original flat remains available for glow and distance.
vec3 liquidMap(int tile,vec2 uv){
    vec2 cell=vec2(tile%4,tile/4);
    // Feather only the outer 20% on each side of a lava mask texel.
    // The central 60% stays flat, keeping the pixel-art outline.
    if(tile==13){
        vec2 pos=fract(uv)*256.0;
        vec2 offset=fract(pos)-.5;
        vec2 blend=(offset-clamp(offset,vec2(-.3),vec2(.3)))*2.5;
        vec2 samplePos=clamp(floor(pos)+.5+blend,vec2(.5),vec2(255.5));
        return textureLod(glassFrame,(cell*256.0+samplePos)/1024.0,0.0).rgb;
    }
    // Read the original texels for the color, crust and layer boundaries.
    // Keep interpolation on wave fields, reflection and waterfall foam.
    if(tile<=4||tile>=10)
        return texelFetch(glassFrame,ivec2(cell)*256+ivec2(fract(uv)*256.0),0).rgb;
    return textureLod(glassFrame,(cell*256.0+.5+fract(uv)*255.0)/1024.0,0.0).rgb;
}
vec2 liquidSlope=vec2(0);

void animateLiquid(inout vec3 paint,vec3 normal){
    int id=int(-cycleMean.a)-1;
    bool falling=id>=5;
    int kind=id%5;
    bool thick=kind>=3;
    float t=c.fog.w;
    vec3 eye=normalize(c.eye.xyz-vWorld);
    float facing=abs(dot(eye,normal));
    float detail=1.0-smoothstep(220.0,940.0,vDistance/max(.35,facing));
    vec2 p=falling?vUV/128.0:vec2(vWorld.x,-vWorld.y)/128.0;

    vec2 look=falling?vec2(dot(eye.xy,vec2(normal.y,-normal.x)),-eye.z):vec2(eye.x,-eye.y);
    // Intersect the view ray with rolling swells in world space. Keep the
    // floor silhouette fixed so the waterline cannot open gaps at walls.
    vec2 tilt=vec2(0);
    if(!falling){
        float speed=kind==4?.82:kind==3?1.05:1.32;
        vec2 phase=vec2(dot(p,vec2(4.6,2.4)),dot(p,vec2(-3.2,6.1)))+t*speed*vec2(1.42,-1.89);
        float lift=dot(sin(phase),vec2(2.15,1.18));
        float reach=1.0-smoothstep(260.0,720.0,vDistance);
        p+=look*(lift/128.0)*reach/max(.23,facing);
        vec2 slope=cos(phase)*vec2(2.15,1.18);
        tilt=-(slope.x*vec2(4.6,2.4)+slope.y*vec2(-3.2,6.1))*reach/128.0;
    }
    if(id==0)p*=1.55;
    if(kind==1)p*=1.6;
    vec2 drift=falling?vec2(.025,-.7):vec2(.01,.25);
    float height=liquidMap(falling?7:6,p+drift*t).r-.5;
    p+=look*height*(thick?.0195:.039)*detail/max(.28,facing);
    p+=sin(3.14159*(p.yx+t*.075))*(falling?vec2(.014,.06):vec2(.03));
    vec2 flow=falling?vec2(0,-1.4):thick?vec2(.12,0):vec2(0,.11);
    vec2 a=p*vec2(1,1.5)+flow*t;
    vec2 b=p+(falling?vec2(.01,-.6):-flow)*t;
    vec2 n=liquidMap(5,a).xy+liquidMap(5,b).xy-1.0;
    liquidSlope=n*detail+tilt*1.6;
    vec3 base=.5*(liquidMap(kind,a*.4+n*.12)+liquidMap(kind,b*.4+n*.12));
    vec3 refractColor=liquidMap(kind,b-n*.18);
    base=base*1.35+refractColor*.55;
    float coat=0.0;
    if(thick){
        // Slow floating crust over two faster, opposing currents.
        vec2 crust=p*(kind==4?.24:.56)+(falling?vec2(0,-.36):vec2(.009,.022))*t+n*.013;
        if(!falling){
            // Cross waves stretch the floating patches independently of the current.
            // Heavier lava rolls in broader, slower waves than nukage.
            vec2 wavePos=p*(kind==4?.68:1.0);
            float phase=t*(kind==4?.84:1.0);
            vec2 swell=sin(wavePos.yx*4.2+vec2(.78,-.63)*phase);
            vec2 ripple=sin(wavePos.xy*10.5+wavePos.yx*6.2+vec2(-1.16,1.34)*phase+swell);
            crust+=(.021*swell+.006*ripple)*(kind==4?.77:1.0);
        }
        if(!falling)crust*=kind==4?1.04:.76;
        float mask=liquidMap((falling?14:12)+kind-3,crust).r;
        vec3 layer=liquidMap(10+kind-3,crust*(id==4?5.4:2.7)+n*.025);
        if(id==4)layer=max(vec3(.012),(layer-.055)*1.48+.055);
        float flecks=liquidMap(6,crust*6.0+n*.11).r;
        // Fine surface breakup follows the crust. Fade it before it aliases.
        vec2 grainUV=crust*vec2(840,720);
        vec3 noiseSeed=fract(floor(grainUV).xyx*vec3(.1031,.1030,.0973));
        noiseSeed+=dot(noiseSeed,noiseSeed.yzx+33.33);
        float grain=fract((noiseSeed.x+noiseSeed.y)*noiseSeed.z)-.5;
        float grainWeight=1.0-smoothstep(.5,2.0,length(fwidth(grainUV)));
        flecks+=grain*grainWeight*.60;
        vec3 currents=liquidMap(kind,a+n*.14)+liquidMap(kind,b-n*.14);
        if(id==4){
            // LTP lava: the same mask closes the current, builds a thin red
            // transition and then exposes the cooler slag in the middle.
            vec2 shift=(n+1.0)*.15;
            vec3 molten=liquidMap(4,a+shift)+liquidMap(4,b-shift)
                       +liquidMap(4,(a+shift)*.25)+liquidMap(4,(b-shift)*.25);
            coat=clamp(mask*40.0,0.0,1.0);
            vec3 channels=max(min(molten*.60,vec3(1.0))-coat,vec3(0));
            float rim=max(.35*coat-.55*mask,0.0);
            // Fine convection rides the current, independent of the slower plates.
            vec2 fineUV=p*4.8+shift*2.7+flow*t*.55;
            float fine=liquidMap(4,fineUV).r+liquidMap(4,fineUV.yx*1.72-shift).r;
            float contrast=1.0-smoothstep(.03,.12,length(fwidth(p)));
            channels*=mix(1.0,.62+.42*fine,contrast);
            base=layer*clamp(mask*10.0,0.0,1.0)*.81+vec3(rim,0,0)
                +channels*vec3(.94,.79,.14);
        }else if(kind==4){
            coat=smoothstep(.005,.055,mask);
            vec3 hot=base*.42+currents*.62+vec3(.34,.018,0);
            hot*=vec3(.91,.70,.13)*(.52+flecks*.84);
            vec3 rim=vec3(.38,.008,0)*(1.0-smoothstep(.03,.46,mask));
            base=mix(hot,layer*(.75+flecks*.67)+rim*.78,coat);
        }else{
            coat=smoothstep(.025,.075,mask);
            vec3 foam=(base*.95+currents*1.4+vec3(.01,.17,.002))*vec3(.56,1.3,.28);
            if(id==3){
                vec3 eddies=liquidMap(3,crust*4.5+n*.26+flow*t*.21);
                float moss=liquidMap(6,crust*12.0+n*.33).r;
                foam=foam*.68+eddies*1.1;
                layer=layer*.80+eddies*.06;
                flecks=mix(flecks,moss,.32);
                coat=smoothstep(.003,.026,mask);
            }
            base=mix(foam,layer*1.8+currents*.13,coat)*(.32+1.23*flecks);
        }
    }else if(kind==1){
        base=(base*.52+liquidMap(1,a*1.8-n*.27)*.64)*(.64+.62*liquidMap(6,b*3.0+n*.15).r);
    }
    if(falling)base+=liquidMap(9,b+n*.06).r*mix(base,vec3(1),kind==0?.48:.12);
    float sky=liquidMap(8,look+n*.30).r;
    vec3 tint=kind==0?vec3(.18,.25,.30):kind==1?vec3(.30,.14,.10):
              kind==2?vec3(.30,.26,.15):kind==3?vec3(.14,.30,.09):vec3(.42,.14,.03);
    float liquidSheen=id==4?0.0:(1.0-coat)*detail;
    base+=sky*tint*(.32+.8*(1.0-facing))*liquidSheen;
    if(!falling)base*=1.0+dot(tilt,vec2(.65,-.88));
    if(id==3)base*=vec3(.28,.68,.25);
    if(id==0){
        float fine=liquidMap(6,a*2.7+n*.18).r;
        base*=.66+.63*fine;
    }
    if(id==0||id==3){
        // Fine mottling travels with the waves. Limit high frequencies at grazing angles.
        vec2 uv=p*8.6+n*.98+flow*t*.18;
        float speck=liquidMap(6,uv).r+liquidMap(6,uv.yx*1.83-n*.55).r-1.0;
        float visibility=1.0-smoothstep(.04,.16,length(fwidth(p)));
        base*=clamp(1.0+speck*visibility*.60,.52,1.58);
    }
    paint=mix(paint,base,thick?.99:.65+.32*detail);
}
