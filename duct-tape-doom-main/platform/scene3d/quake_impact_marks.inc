// Scorch cells, chipTexel, cracks and dust adapted from QuakeVR vr_decals.cpp.
// Vittorio Romeo and contributors, GPL-2.0; see licenses/QUAKEVR-GPL-2.0.txt.
// Encoded for dst * (RGB + 1 - A), preserving the receiver's texture/light.
namespace quakeMark {
static float hash(unsigned i,unsigned seed){unsigned h=i*374761393u+seed*668265263u;h=(h^(h>>13))*1274126177u;return float(h&65535u)/65535.f;}
static float smooth(float lo,float hi,float x){float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);return t*t*(3-2*t);}
static float ring(float a,int lobes,int seed){float x=a*lobes;int i=int(std::floor(x));float t=x-i;t=t*t*(3-2*t);return hash(unsigned((i%lobes+lobes)%lobes),seed)*(1-t)+hash(unsigned(((i+1)%lobes+lobes)%lobes),seed)*t;}
static float noise(Point p,int seed){int x=int(std::floor(p.x)),y=int(std::floor(p.y));float sx=p.x-x,sy=p.y-y;sx=sx*sx*(3-2*sx);sy=sy*sy*(3-2*sy);
    auto h=[&](int i,int j){return hash(unsigned(i)*7919u+unsigned(j)*104729u,seed);};
    return (h(x,y)*(1-sx)+h(x+1,y)*sx)*(1-sy)+(h(x,y+1)*(1-sx)+h(x+1,y+1)*sx)*sy;
}
static Point mul(Point p,float s){return {p.x*s,p.y*s};}
static float radius(Point p){return std::hypot(p.x,p.y);}
struct Fleck {Point p;float r;};
struct Crack {std::vector<Point> points;float width;};
struct Chip {std::vector<Fleck> flecks;std::vector<Crack> cracks;};
static Chip chipShape(unsigned seed){
    unsigned rng=seed;auto draw=[&](){rng=rng*1664525u+1013904223u;return float(rng>>8)*(1.f/16777216.f);};
    Chip shape;
    for(int i=0;i<70;++i){float a=draw()*6.2831853f,d=.28f+.5f*draw()*draw();shape.flecks.push_back({{std::cos(a)*d,std::sin(a)*d},.006f+draw()*.012f});}
    int count=3+int(draw()*4);
    for(int i=0;i<count;++i){float a=(i+.2f+draw()*.6f)/count*6.2831853f;Point at{std::cos(a)*.18f,std::sin(a)*.18f};
        Crack c{{at},.012f+draw()*.012f};float length=.25f+draw()*.45f;int steps=4+int(draw()*3);
        for(int s=0;s<steps;++s){a+=(draw()-.5f)*.9f;at.x+=std::cos(a)*length/steps;at.y+=std::sin(a)*length/steps;c.points.push_back(at);}
        shape.cracks.push_back(c);
        if(draw()<.4f){auto from=c.points[c.points.size()/2];float b=a+(draw()<.5f?-.8f:.8f),distance=.08f+draw()*.12f;
            shape.cracks.push_back({{from,{from.x+std::cos(b)*distance,from.y+std::sin(b)*distance}},c.width*.6f});}
    }
    return shape;
}
static std::array<float,3> chipTexel(int seed,const Chip &shape,Point p){
    float r0=.2f+.05f*hash(1,seed);
    auto relative=[&](Point q){float a=std::atan2(q.y,q.x)/6.2831853f+.5f;float edge=r0*(1+.22f*(ring(a,7,seed)-.5f)+.12f*(ring(a,19,seed+1)-.5f));return radius(q)/edge;};
    auto height=[&](Point q){float rr=relative(q);return (rr<1?-.1f*(1-rr*rr):0)+.022f*std::exp(-(rr-1.05f)*(rr-1.05f)/.09f)+.012f*(noise(mul(q,26),seed+2)-.5f)*std::max(0.f,1.3f-rr);};
    float e=1.5f/quakeMarkSize,dx=(height({p.x+e,p.y})-height({p.x-e,p.y}))/(2*e),dy=(height({p.x,p.y+e})-height({p.x,p.y-e}))/(2*e);
    float rr=relative(p),r=radius(p),shade=std::max(0.f,(-dy*.8f+.6f)/std::sqrt(1+dx*dx+dy*dy))/.6f;
    if(rr<1)shade*=1-.55f*smooth(-.2f,.9f,p.y/std::max(r,1e-4f))*(1-rr*rr);
    float albedo=(rr<1?.45f+.4f*rr*rr:1)*(smooth(.12f,.4f,rr)*.9f+.1f),f=albedo*(.1f+.9f*shade),crack=0;
    for(const auto &c:shape.cracks)for(size_t i=0;i+1<c.points.size();++i){auto a=c.points[i],b=c.points[i+1];float ax=b.x-a.x,ay=b.y-a.y;
        float along=std::clamp(((p.x-a.x)*ax+(p.y-a.y)*ay)/std::max(ax*ax+ay*ay,1e-8f),0.f,1.f);
        float distance=std::hypot(p.x-a.x-ax*along,p.y-a.y-ay*along),t=(float(i)+along)/float(c.points.size()-1),w=c.width*(1-.85f*t);
        crack=std::max(crack,smooth(w,w*.3f,distance)*(1-.5f*t));}
    f*=1-.7f*crack*smooth(.7f,1.1f,rr);
    float a=std::atan2(p.y,p.x)/6.2831853f+.5f,halo=smooth(.55f+.25f*ring(a,11,seed+3),.25f,r)*smooth(.8f,1.3f,rr);
    f*=1+.16f*halo*noise(mul(p,9),seed+4);
    float fleck=0;for(auto b:shape.flecks)fleck=std::max(fleck,smooth(b.r,b.r*.4f,std::hypot(p.x-b.p.x,p.y-b.p.y)));
    f*=1-.4f*fleck*smooth(1.1f,1.5f,rr);
    float tint=std::min(1.f,std::abs(f-1)*3);return {std::clamp(f*(1+.03f*tint),0.f,2.f),std::clamp(f,0.f,2.f),std::clamp(f*(1-.05f*tint),0.f,2.f)};
}
static std::vector<byte> pixels(int cell){
    bool scorch=cell<quakeMarkScorches;int seed=(scorch?8+cell:11+cell-quakeMarkScorches)*131+7;
    Chip chip;if(!scorch)chip=chipShape(seed);
    std::vector<byte> rgba(quakeMarkSize*quakeMarkSize*4);
    for(int y=0;y<quakeMarkSize;++y)for(int x=0;x<quakeMarkSize;++x){Point p{(x+.5f)/quakeMarkSize*2-1,(y+.5f)/quakeMarkSize*2-1};std::array<float,3> f;
        if(scorch){float a=std::atan2(p.y,p.x)/6.2831853f+.5f,r=radius(p),edge=.72f+.2f*ring(a,9,seed)+.08f*(noise(mul(p,5),seed+1)-.5f);
            float soot=.55f*noise(mul(p,4),seed+3)+.3f*noise(mul(p,11),seed+4)+.15f*noise(mul(p,29),seed+5);
            float alpha=smooth(edge,.1f,r)*std::clamp(.35f+.85f*soot,0.f,1.f)*.95f;f={1-.9f*alpha,1-.915f*alpha,1-.93f*alpha};
        }else f=chipTexel(seed,chip,p);
        float border=smooth(3,14,float(std::min({x,y,quakeMarkSize-1-x,quakeMarkSize-1-y})));for(float &v:f)v=1+(v-1)*border;
        float dim=std::max(0.f,1-std::min({f[0],f[1],f[2]}));size_t at=(y*quakeMarkSize+x)*4;
        for(int c=0;c<3;++c)rgba[at+c]=byte(std::clamp(int((f[c]-1+dim)*255+.5f),0,255));rgba[at+3]=byte(std::clamp(int(dim*255+.5f),0,255));
    }
    return rgba;
}
static int image(int cell){int key=quakeMarkTextureBase+cell;if(!images.count(-1-key)){
    auto rgba=pixels(cell);Image im;im.width=im.height=quakeMarkSize;im.opaque=false;im.pixels=rgba;
    im.texture=gpuCreateTexture(GpuFormat::RGBA8,quakeMarkSize,quakeMarkSize,rgba.data(),quakeMarkSize*4);images.emplace(-1-key,std::move(im));}
    return key;
}
static int image(const ImpactDent &d){return image(d.depth>2?int(d.seed%quakeMarkScorches):quakeMarkScorches+int(d.seed%quakeMarkChips));}
static void prepare(){for(int i=0;i<quakeMarkScorches+quakeMarkChips;++i)image(i);}
}
