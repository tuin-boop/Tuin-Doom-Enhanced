/* Effects in the air: mist, sunbeams, heat haze and dust motes. */
#include "internal.h"
#include "handheld_flashlight.h"

namespace doom3d {
static void lightHaze(const Uniforms &camera) {
    auto halo=[&](const StaticFog &f){
        float radius=std::clamp(f.radius*.18f,12.f,64.f);
        float dx=f.x-camera.eye[0],dy=f.y-camera.eye[1],dz=f.z-camera.eye[2];
        auto project=[&](const float *axis){return dx*axis[0]+dy*axis[1]+dz*axis[2];};
        float depth=project(camera.forward);
        if(f.strength<=0||depth<=0||depth>1600||
           (std::abs(project(camera.right))-radius)*camera.projection[0]>depth||
           (std::abs(project(camera.up))-radius)*camera.projection[1]>depth)return false;
        auto corner=[&](float u,float v){
            auto offset=[&](int k){return radius*(camera.right[k]*u+camera.up[k]*v);};
            Vertex a{f.x+offset(0),f.y+offset(1),f.z+offset(2),u,v,.16f*std::min(1.5f,f.strength),
                     MODE_SUNBEAM,f.color[0],f.color[1],f.color[2]};
            a.sunU=2;return a;
        };
        quad(shaftVertices,corner(-1,1),corner(1,1),corner(1,-1),corner(-1,-1));
        return true;
    };
    for(unsigned i=0;i<flashes.count;++i){
        const Flash &f=flashes.lights[i];
        if(f.direction[3]<=0&&!fogOnly[i])
            halo({f.position[0],f.position[1],f.position[2],f.position[3],f.strength,{f.color[0],f.color[1],f.color[2]}});
    }
    // Stable baked sources avoid swapping glows as the nearest dynamic slots change.
    if(bakeOnlyActive)for(int i=0;i<firstWindowSource&&i<(int)bakeSources.size();++i){
        const auto &f=bakeSources[i];
        float intensity=f.strength*groupFlicker(sourceGroups[i]);
        halo({f.x,f.y,f.z,f.radius,intensity,{f.color[0],f.color[1],f.color[2]}});
    }
}
// Use the flat's actual palette for custom slime, sludge and blood.
static std::array<float,3> vaporTint(const sector_t &sector,const SectorMist &mist){
    int look=liquidLook(sector.floorpic);
    if(look==LIQUID_LOOK_HOT)return {1.f,.32f,.08f};
    if(look==LIQUID_LOOK_BLOOD)return {.83f,.055f,.045f};
    auto tint=mist.color;
    float peak=std::max({.05f,tint[0],tint[1],tint[2]});
    for(float &channel:tint)channel=.9f*channel/peak;
    return tint;
}
void appendVapor(std::vector<std::array<float,4>> &info){
    bool active=false;
    for(auto &v:mistVertices)if(v.mode==(MODE_SCREEN|MODE_SUNBEAM)){
        v.lightMask[0]=unsigned(info.size());v.lightMask[1]=unsigned(numsectors);active=true;
    }
    if(!active||!settings.quakeVrLiquidFog)return;
    for(int i=0;i<numsectors;++i){
        auto &m=sectorMist[i];
        if(!m.thick||sectors[i].floorpic==skyflatnum){info.push_back({});continue;}
        auto tint=vaporTint(sectors[i],m);
        // Negative height tags self-lit vapor in the existing fog pass.
        // Doom II's cracked red lava is named SLIME09 through SLIME12.
        int flat=sectors[i].floorpic;
        const char *name=lumpinfo[firstflat+flat].name;
        bool red=!strncmp(name,"SLIME09",8)||!strncmp(name,"SLIME10",8)||
                 !strncmp(name,"SLIME11",8)||!strncmp(name,"SLIME12",8);
        bool green=liquidLook(flat)==LIQUID_LOOK_THICK&&
                   m.color[1]>1.2f*std::max(m.color[0],m.color[2]);
        bool luminous=red||green||liquidLook(flat)==LIQUID_LOOK_HOT;
        if(red)tint={1.f,.105f,.045f};
        float height=std::clamp(ceilZ(&sectors[i])-floorZ(&sectors[i]),0.f,78.f);
        info.push_back({tint[0],tint[1],tint[2],luminous?-height:height});
    }
}
// A screen rectangle bounds the projection of the volume. The shader
// intersects the actual prism or cone, including when the eye is inside.
bool localVolume(const Uniforms &camera,int sector,float x,float y,float z,float nx,float ny,
                 float reach,float width,float height,float strength,const std::array<float,3> &color,bool strip){
    if(reach<4||width<3||strength<.02f)return false;
    bool lamp=height<0;
    // A hidden source can still project through a doorway. Test the entire
    // footprint, including the far end of a wall beam.
    float dx=lamp?0:nx*reach*.5f,dy=lamp?0:ny*reach*.5f;
    if(roomVisibility.misses(x+dx,y+dy,4+(lamp?width:std::abs(dx)+std::abs(ny)*width),
                             4+(lamp?-height:std::abs(dy)+std::abs(nx)*width)))return false;
    float left=1,right=-1,bottom=1,top=-1;
    bool behind=false;
    for(int i=0;i<8;i++){
        float t=(i&1)?reach:0,w=(i&2)?width:-width,h=(i&4)?height:-height;
        float dx=x-camera.eye[0]+(lamp?w:nx*t-ny*w);
        float dy=y-camera.eye[1]+(lamp?((i&4)?-height:height):ny*t+nx*w);
        float dz=z-camera.eye[2]+(lamp?-t:h);
        auto dot=[&](const float *a){return dx*a[0]+dy*a[1]+dz*a[2];};
        float depth=dot(camera.forward);
        if(depth<=0){behind=true;continue;}
        float u=dot(camera.right)*camera.projection[0]/depth,v=dot(camera.up)*camera.projection[1]/depth;
        left=std::min(left,u);right=std::max(right,u);
        bottom=std::min(bottom,v);top=std::max(top,v);
    }
    if(left==1&&right==-1)return false;
    if(behind){left=bottom=-1;right=top=1;}
    if(left>=right||bottom>=top)return false;
    auto channel=[](float f){return unsigned(std::clamp(f,0.f,1.f)*255+.5f);};
    unsigned tint=channel(color[0])|(channel(color[1])<<8)|(channel(color[2])<<16)|(channel(strength)<<24);
    auto corner=[&](float u,float v){
        Vertex out{u,v,0,nx,ny,reach,MODE_SCREEN|MODE_SUNBEAM,x,y,z};
        out.sunU=width;out.sunV=height;out.statics=strip?1u:0u;
        out.lightMask[0]=tint;out.lightMask[1]=unsigned(sector);
        return out;
    };
    quad(shaftVertices,corner(left,top),corner(right,top),corner(right,bottom),corner(left,bottom));
    return true;
}
static void lampVolumes(const Uniforms &camera){
    int count=0;
    auto emit=[&](float x,float y,float z,float radius,float strength,const std::array<float,3>& color){
        float dist=std::hypot(x-camera.eye[0],y-camera.eye[1]);
        if(dist>800||radius<48||strength<.03f)return;
        int cx=int(std::floor((x-mapOrigin[0])/mapCell)),cy=int(std::floor((y-mapOrigin[1])/mapCell));
        if(cx<0||cy<0||cx>=mapWidth||cy>=mapHeight)return;
        int id=seamCells[size_t(cy)*mapWidth+cx].own;
        if(id==noSector)return;
        z=std::min(z,ceilZ(&sectors[id]));
        float reach=std::min({z-floorZ(&sectors[id]),radius*.8f,192.f});
        if(reach<16)return;
        strength*=std::clamp((800-dist)/200,0.f,1.f);
        // Freestanding lights radiate around the bulb, including above it.
        float size=std::clamp(radius*.15f,16.f,36.f);
        std::array<float,3> halo=color;
        for(auto &c:halo)c=.23f+.77f*c;
        if(localVolume(camera,id,x,y,z+size,-1,0,2*size,size,-size,.86f*strength,halo))++count;
    };
    // Use the live, unmerged ceiling samples in both lighting modes.
    // The point-light bake also contains monitors and floors, and loses
    // the footprint when it folds a whole bank of lamps into one point.
    struct Panel {int id;float x,y,w,h,dist;const SurfaceLight *tile;};
    static std::vector<Panel> panels;
    panels.clear();
    for(size_t i=0;i<surfaceLights.size();){
        const auto &p=surfaceLights[i++];
        if(p.key[0]!=0||p.facing!=1||p.strength*p.shine<.03f)continue;
        int id=p.key[1];
        // flatSamples is ordered by sector, then texture column and row.
        // Join complete adjacent columns only, preserving shot-out holes.
        size_t rows=1,cols=1;
        auto matches=[&](size_t k,size_t col,size_t row){
            if(k>=surfaceLights.size())return false;
            const auto &key=surfaceLights[k].key;
            return key[0]==0&&key[1]==id&&key[2]==1&&
                   key[3]==p.key[3]+int(col)&&key[4]==p.key[4]+int(row);
        };
        while(matches(i,0,rows)){++rows;++i;}
        while(matches(i,cols,0)){
            size_t j=1;
            while(j<rows&&matches(i+j,cols,j))++j;
            if(j!=rows||matches(i+j,cols,j))break;
            i+=rows;++cols;
        }
        const auto &image=lumpImage(firstflat+flattranslation[sectors[id].ceilingpic],true);
        float w=.5f*image.width*cols,h=.5f*image.height*rows;
        float x=image.width*p.key[3]+w,y=-image.height*p.key[4]-h;
        float dist=std::hypot(std::max(0.f,std::abs(camera.eye[0]-x)-w),
                              std::max(0.f,std::abs(camera.eye[1]-y)-h));
        if(dist<800)panels.push_back({id,x,y,w,h,dist,&p});
    }
    std::stable_sort(panels.begin(),panels.end(),[](const Panel &a,const Panel &b){return a.dist<b.dist;});
    size_t nextPanel=0;
    auto drawPanels=[&](float distance,int budget){
      while(count<budget&&nextPanel<panels.size()&&panels[nextPanel].dist<=distance){
        const auto &panel=panels[nextPanel++];
        const auto &p=*panel.tile;
        const auto *sector=&sectors[panel.id];
        float z=ceilZ(sector),reach=std::min({z-floorZ(sector),p.radius*.8f,192.f});
        float strength=p.strength*p.shine*std::clamp((800-panel.dist)/200,0.f,1.f);
        // A bank can span several independent prisms. Reduce each
        // contribution before the shader saturates the integrated light.
        float coverage=0;
        for(const auto &other:panels){
            if(std::abs(other.tile->z-p.z)>=16)continue;
            float dx=std::max(0.f,std::abs(panel.x-other.x)-panel.w-other.w);
            float dy=std::max(0.f,std::abs(panel.y-other.y)-panel.h-other.h);
            coverage+=other.w*other.h/1024.f*std::clamp(1.f-(dx+dy)/96.f,0.f,1.f);
            if(coverage>=24)break;
        }
        strength=std::min(1.f,strength*1.35f)/(1.f+.23f*std::max(0.f,coverage-4.f));
        float spread=.32f*reach;
        if(localVolume(camera,panel.id,panel.x,panel.y,z,panel.w,panel.h,reach,
                       panel.w+spread,-(panel.h+spread),strength,p.color))++count;
      }
    };
    // Wall fixtures project out along the actual linedef normal. Use
    // the live tile list so a broken strip stops scattering immediately.
    enum class Fixture {Strip,Key,Switch,Monitor};
    struct Strip {const SurfaceLight *p;float distance;Fixture fixture;};
    static std::vector<Strip> strips;
    strips.clear();
    for(const auto &p:surfaceLights){
        if(p.key[0]!=1||p.strength*p.shine<.03f)continue;
        float distance=std::hypot(p.x-camera.eye[0],p.y-camera.eye[1]);
        if(distance>=480)continue;
        const auto &side=sides[lines[p.key[1]].sidenum[p.key[2]]];
        int tex=p.key[5]==1?side.toptexture:p.key[5]==2?side.bottomtexture:side.midtexture;
        if(tex<=0)continue;
        char name[9];R_TextureName(texturetranslation[tex],name);
        if(Game_ScreenTexture(name,false)&&!wallImage(texturetranslation[tex]).screens.empty()){
            if(distance<320)strips.push_back({&p,distance,Fixture::Monitor});
            continue;
        }
        if(doom_emissive_kind(name,false)!=DOOM_EMISSIVE_LAMP)continue;
        strips.push_back({&p,distance,!strncmp(name,"DOOR",4)?Fixture::Key:Fixture::Strip});
    }
    // Both switch states bypass the static bake. Follow the live indicator.
    for(const auto &p:switchLights){
        float distance=std::hypot(p.x-camera.eye[0],p.y-camera.eye[1]);
        if(p.key[0]==1&&distance<320)strips.push_back({&p,distance,Fixture::Switch});
    }
    std::sort(strips.begin(),strips.end(),[](const Strip &a,const Strip &b){return a.distance<b.distance;});
    for(const auto &strip:strips){
        // Merge the distance-sorted queues, reserving two slots for
        // standing lamps before spending any spare budget on ceiling banks.
        drawPanels(strip.distance,8);
        if(count>=8)break;
        const auto &p=*strip.p;
        const auto &line=lines[p.key[1]];
        float len=std::hypot(units(line.dx),units(line.dy));
        if(len<1)continue;
        float sign=p.key[2]?-1.f:1.f;
        float nx=sign*units(line.dy)/len,ny=-sign*units(line.dx)/len;
        if((camera.eye[0]-p.x)*nx+(camera.eye[1]-p.y)*ny<0)continue;
        int id=int(sides[line.sidenum[p.key[2]]].sector-sectors);
        float gain=p.strength*p.shine*std::clamp((480-strip.distance)/160,0.f,1.f);
        float w=std::min(len*.5f,32.f);
        auto tint=p.color;
        if(tint[2]>.9f&&std::max(tint[0],tint[1])<.25f)tint={.23f,.38f,1.f};
        if(strip.fixture==Fixture::Monitor){
            // A shallow pool of tinted air just in front of the picture tube.
            gain=std::min(.34f,gain*1.6f)*std::clamp((320-strip.distance)/96,0.f,1.f);
            if(localVolume(camera,id,p.x-nx*DOOM_PANEL_OFFSET,p.y-ny*DOOM_PANEL_OFFSET,p.z,
                           nx,ny,40.f,std::min(w+8.f,36.f),std::clamp(p.extent,10.f,24.f),gain,tint,true))++count;
            continue;
        }
        if(strip.fixture==Fixture::Switch){
            float size=10.f+p.extent*.6f;
            gain*=std::clamp((320-strip.distance)/96,0.f,1.f);
            if(localVolume(camera,id,p.x-nx*DOOM_PANEL_OFFSET,p.y-ny*DOOM_PANEL_OFFSET,p.z,
                           nx,ny,32.f,size,size,gain,tint,true))++count;
            continue;
        }
        // Short walls often show only the upper part of a 128-unit
        // strip. Its full-texture centroid can land down by the floor.
        float z=p.z,h=std::clamp(p.extent,12.f,64.f);
        if(strip.fixture==Fixture::Key&&line.backsector&&len<=32){
            // Follow the moving strip without expanding a sliver back to 12 units.
            h=p.extent;
            gain*=1.8f; // Keep scattering visible with the reduced surface spill.
        }
        if(!line.backsector&&len<=32){
            float bottom=floorZ(&sectors[id]),top=ceilZ(&sectors[id]);
            if(top-bottom<=128){z=(bottom+top)*.5f;h=(top-bottom)*.5f;}
        }
        if(h>=3&&localVolume(camera,id,p.x-nx*DOOM_PANEL_OFFSET,p.y-ny*DOOM_PANEL_OFFSET,z,
                       nx,ny,strip.fixture==Fixture::Key?60.f:80.f,w+24,h,gain*1.5f,tint,true))++count;
    }
    drawPanels(800,8);
    if(bakeOnlyActive){
        for(int i=0;i<firstWindowSource&&i<int(bakeSources.size())&&count<10;++i){
            if(bakeSourceKeys[i][0]!=0)continue; // merged surface, handled above
            const auto &p=bakeSources[i];
            emit(p.x,p.y,p.z,p.radius,p.strength*groupFlicker(sourceGroups[i]),{p.color[0],p.color[1],p.color[2]});
        }
    }else for(unsigned i=0;i<flashes.count&&count<10;++i){
        const auto &p=flashes.lights[i];
        if(lightKinds[i]!=I_RENDER3D_LIGHT_DECORATION)continue;
        if(p.direction[3]<0||fogOnly[i])continue;
        emit(p.position[0],p.position[1],p.position[2],p.position[3],p.strength,{p.color[0],p.color[1],p.color[2]});
    }
    drawPanels(800,10);
}
void buildShafts(const Uniforms &camera) {
    shaftVertices.clear();
    if(!handheldFlashlightBeam.empty()&&(handheldFlashlightBeam.front().mode==MODE_SCREEN||handheldFlashlightBeam.front().mode==MODE_SUNBEAM))
        shaftVertices=handheldFlashlightBeam;
    if((settings.quakeVrLiquidFog||settings.quakeVrRoomFog)&&camera.effects[2]==0){
        if(settings.quakeVrRoomFog)lightHaze(camera);
        // A single screen triangle. Its sector buffer offset is fixed up
        // after wear records have been appended, before vertex upload.
        if(seamTexture&&(settings.quakeVrRoomFog||std::any_of(sectorMist.begin(),sectorMist.end(),[](const auto &m){return m.thick;}))){
            for(Point p:{Point{-1,-1},Point{3,-1},Point{-1,3}}){
                Vertex v{p.x,p.y,0,0,0,0,MODE_SCREEN|MODE_SUNBEAM};
                // Independent room and liquid integration flags for the screen pass.
                v.sunU=float(settings.quakeVrRoomFog);v.sunV=float(settings.quakeVrLiquidFog);
                mistVertices.push_back(v);
            }
        }
    }
    if(!seamTexture||camera.effects[2]!=0)return;
    if(settings.volumetricDoor)doorwayVolumes(camera);
    if(settings.volumetricLamps)lampVolumes(camera);
    if(settings.volumetricSun&&sunLevel>0&&contactTexture){
        for(Point p:{Point{-1,-1},Point{3,-1},Point{-1,3}}){
            Vertex v{p.x,p.y,0,sunDirection[0],sunDirection[1],sunDirection[2],MODE_SCREEN|MODE_SUNBEAM,
                     sunTint[0]*sunLevel,sunTint[1]*sunLevel,sunTint[2]*sunLevel};
            v.sunU=2;v.sunV=float(settings.sunScatter);v.lightMask[1]=unsigned(numsectors);
            shaftVertices.push_back(v);
        }
    }
}
void buildMist(const Uniforms &camera) {
    mistVertices.clear();
    if(!settings.fog||camera.effects[2]!=0)return;
    struct Triangle { float depth; Vertex v[3]; };
    std::vector<Triangle> triangles;
    for(int i=0;i<numsubsectors;++i) {
        const auto &poly=floors[i];if(poly.size()<3)continue;
        const sector_t &sector=*subsectors[i].sector;const auto &mist=sectorMist[&sector-sectors];
        // Avoid stacking the old mist over the new layers. Keep water clear.
        if(settings.quakeVrLiquidFog&&mist.liquid)continue;
        if(!(mist.pit||mist.liquid||mist.toxic)||sector.floorpic==skyflatnum)continue;
        const auto &bounds=floorBounds[i];
        if(camera.eye[0]<bounds[0]-2000||camera.eye[0]>bounds[2]+2000||
           camera.eye[1]<bounds[1]-2000||camera.eye[1]>bounds[3]+2000)continue;
        float bottom=floorZ(&sector),top=ceilZ(&sector);
        float extent=std::min(mist.pit?24.0f:16.0f,std::max(0.0f,top-bottom-2));
        int layers=mist.pit?4:3;
        for(int layer=0;layer<layers&&extent>=4;++layer) {
            float z=bottom+extent*(layer+1)/(layers+1);
            float alpha=(mist.toxic?0.09f:mist.liquid?0.075f:0.06f)*(mist.outdoor?0.65f:1.0f);
            alpha*=1.0f-layer*0.15f;
            for(size_t n=1;n+1<poly.size();++n) {
                Triangle triangle={};int v=0;
                for(Point p:{poly[0],poly[n],poly[n+1]}) {
                    triangle.v[v++]={p.x,p.y,z,layer*0.31f,layer*0.17f,alpha,0,mist.color[0],mist.color[1],mist.color[2]};
                    triangle.depth+=(p.x-camera.eye[0])*camera.forward[0]+(p.y-camera.eye[1])*camera.forward[1]+(z-camera.eye[2])*camera.forward[2];
                }
                triangles.push_back(triangle);
            }
        }
    }
    std::stable_sort(triangles.begin(),triangles.end(),[](const auto &a,const auto &b){return a.depth>b.depth;});
    for(const auto &triangle:triangles)mistVertices.insert(mistVertices.end(),triangle.v,triangle.v+3);
}

// Heat haze: hot-air volumes over lava and hot damaging floors (40 units
// high, side walls along the sector's edges to cooler neighbors) and small
// boxes over warm flames. Heat per vertex: full at the source, a third at
// the top; present.frag turns it into a raster shimmer.
void buildHeat(const Uniforms &camera) {
    heatVertices.clear();
    if(!settings.heatHaze||camera.effects[2]!=0||sectorMist.size()!=(size_t)numsectors)return;
    auto vertex=[&](float x,float y,float z,float heat) {
        float fade=std::clamp((2400-std::hypot(x-camera.eye[0],y-camera.eye[1]))/600,0.0f,1.0f);
        return Vertex{x,y,z,0,0,heat*fade,0};
    };
    constexpr float rise=40;
    for(int i=0;i<numsubsectors;++i) {
        const auto &poly=floors[i];if(poly.size()<3)continue;
        const sector_t &sector=*subsectors[i].sector;
        if(!sectorMist[&sector-sectors].hot||sector.floorpic==skyflatnum)continue;
        const auto &b=floorBounds[i];
        if(camera.eye[0]<b[0]-2400||camera.eye[0]>b[2]+2400||camera.eye[1]<b[1]-2400||camera.eye[1]>b[3]+2400)continue;
        float top=std::min(ceilZ(&sector),floorZ(&sector)+rise);
        if(top<=floorZ(&sector)+2)continue;
        for(size_t n=1;n+1<poly.size();++n)for(Point p:{poly[0],poly[n],poly[n+1]})heatVertices.push_back(vertex(p.x,p.y,top,0.35f));
    }
    for(int i=0;i<numlines;++i) {
        const line_t &line=lines[i];
        for(int side=0;side<2;++side) {
            const sector_t *own=side?line.backsector:line.frontsector,*other=side?line.frontsector:line.backsector;
            if(!own||!sectorMist[own-sectors].hot||own->floorpic==skyflatnum||(other&&sectorMist[other-sectors].hot))continue;
            float ax=units(line.v1->x),ay=units(line.v1->y),bx=units(line.v2->x),by=units(line.v2->y);
            if(std::hypot((ax+bx)/2-camera.eye[0],(ay+by)/2-camera.eye[1])>2400)continue;
            float floor=floorZ(own),top=std::min(ceilZ(own),floor+rise);
            if(top<=floor+2)continue;
            quad(heatVertices,vertex(ax,ay,floor,1),vertex(bx,by,floor,1),vertex(bx,by,top,0.35f),vertex(ax,ay,top,0.35f));
        }
    }
    for(int i=0;i<numsectors;++i)for(mobj_t *thing=sectors[i].thinglist;thing;thing=thing->snext) {
        if(!decorationLight(*thing))continue;
        BakeLight flame=decorationSource(*thing);
        if(std::hypot(flame.x-camera.eye[0],flame.y-camera.eye[1])>1200)continue;
        if(!(flame.color[0]>flame.color[1]*1.15f&&flame.color[0]>flame.color[2]*1.5f))continue;
        float h=10,z0=flame.z-12,z1=flame.z+36;
        Point c[4]={{flame.x-h,flame.y-h},{flame.x+h,flame.y-h},{flame.x+h,flame.y+h},{flame.x-h,flame.y+h}};
        for(int n=0;n<4;++n) {
            Point a=c[n],b=c[(n+1)%4];
            quad(heatVertices,vertex(a.x,a.y,z0,0.8f),vertex(b.x,b.y,z0,0.8f),vertex(b.x,b.y,z1,0),vertex(a.x,a.y,z1,0));
        }
        quad(heatVertices,vertex(c[0].x,c[0].y,z1,0),vertex(c[1].x,c[1].y,z1,0),vertex(c[2].x,c[2].y,z1,0),vertex(c[3].x,c[3].y,z1,0));
    }
}
// QuakeVR-inspired dust. The two grids drift in world space so the flashlight
// sweeps across the grains. Size is measured in render pixels.
void buildDust(const Uniforms &camera) {
    if(!settings.dust||camera.effects[2]!=0||seamCells.empty())return;
    const Flash *beam=flashlightOn&&flashes.count&&flashes.lights[0].direction[3]>0?&flashes.lights[0]:nullptr;
    bool sun=(settings.sun||settings.volumetricSun)&&sunLevel>0&&!contactCells.empty();
    float focal=std::max(1.f,camera.fx2[0]*100.f*camera.projection[1]);
    // A denser, independent field of fine grains only inside the flashlight.
    auto field=[&](bool fine){
        float cell=fine?19.f:32.f;
        float t=(leveltime+renderFraction)/(float)TICRATE;
        int gx0=(int)std::floor(camera.eye[0]/cell),gy0=(int)std::floor(camera.eye[1]/cell),gz0=(int)std::floor(camera.eye[2]/cell);
        int vertical=fine?8:4;
        for(int gz=gz0-vertical;gz<=gz0+vertical;++gz)for(int gy=gy0-8;gy<=gy0+8;++gy)for(int gx=gx0-8;gx<=gx0+8;++gx) {
            uint32_t seed=(uint32_t)gz*83492791u;
            if(fine)seed^=0x75bca3d1u;
            if(!fine&&hashUnit(gx,gy,seed)<.24f)continue;
            float phase=hashUnit(gx,gy,seed^7u)*2*doomPi;
            float p[3]={(gx+hashUnit(gx,gy,seed^1u))*cell+6*std::sin(t*0.31f+phase),(gy+hashUnit(gx,gy,seed^2u))*cell+6*std::cos(t*0.27f+phase),
                        (gz+hashUnit(gx,gy,seed^3u))*cell+4*std::sin(t*0.19f+phase*1.7f)};
            float grain=hashUnit(gx,gy,seed^13u);
            if(fine){
                p[0]+=1.6f*std::sin(t*(.6f+grain)+phase);
                p[2]+=2.2f*std::cos(t*.73f+phase);
            }
            float dx=p[0]-camera.eye[0],dy=p[1]-camera.eye[1],dz=p[2]-camera.eye[2],distance=std::sqrt(dx*dx+dy*dy+dz*dz);
            float reach=fine?136.f:244.f;
            if(distance<10||distance>reach)continue;
            float depth=dx*camera.forward[0]+dy*camera.forward[1]+dz*camera.forward[2];
            if(depth<=0||std::abs(dx*camera.right[0]+dy*camera.right[1]+dz*camera.right[2])*camera.projection[0]>depth+1||
               std::abs(dx*camera.up[0]+dy*camera.up[1]+dz*camera.up[2])*camera.projection[1]>depth+1)continue;
            int cx=(int)std::floor((p[0]-mapOrigin[0])/mapCell),cy=(int)std::floor((p[1]-mapOrigin[1])/mapCell);
            if(cx<0||cy<0||cx>=mapWidth||cy>=mapHeight)continue;
            int own=seamCells[(size_t)cy*mapWidth+cx].own;
            if(own==noSector)continue;
            const sector_t &sector=sectors[own];
            // Rain washes the air under the sky clear of dust (weather.cpp).
            if(rainNow>0.01f&&sector.ceilingpic==skyflatnum)continue;
            float floor=floorZ(&sector);
            if(p[2]<floor+2||p[2]>ceilZ(&sector)-2)continue;
            float bright=0,color[3]={};
            if(!fine){
                // Reuse the room light grid instead of tracing rays per particle.
                float room=lighting(&sector);
                float lamp[3]={};
                if(bakedLightsActive&&!flatLightCells.empty()){
                    size_t cellIndex=(size_t)cy*mapWidth+cx;
                    auto lo=flatCell(floorLight,cellIndex),hi=flatCell(ceilingLight,cellIndex);
                    float height=(p[2]-floor)/(ceilZ(&sector)-floor);
                    for(int c=0;c<3;++c)lamp[c]=(lo[c]+height*(hi[c]-lo[c]))*(2.f/255.f);
                }
                float peak=std::max({lamp[0],lamp[1],lamp[2]});
                float amount=.36f*std::clamp((room+peak-.48f)*2.f,0.f,1.f);
                for(int c=0;c<3;++c)color[c]=amount*(room+lamp[c])/std::max(.01f,room+peak);
                bright=amount;
                if(settings.quakeVrLiquidFog&&p[2]-floor<32&&sectorMist[own].thick){
                    auto tint=vaporTint(sector,sectorMist[own]);
                    float glow=.34f*(1-(p[2]-floor)/32);
                    for(int c=0;c<3;++c)color[c]+=tint[c]*glow;
                    bright+=glow;
                }
            }
            if(beam&&beam->strength>0) {
                float amount=flashAt(p[0],p[1],p[2],*beam)/beam->strength;
                bright+=amount;for(int c=0;c<3;++c)color[c]+=beam->color[c]*amount;
            }
            if(!fine&&sun&&(size_t)own<beamAir.size()&&beamAir[own]) {
                float lift=(p[2]-floor)/std::tan(sunElevation);
                int fx=std::clamp((int)std::floor((p[0]-sunAzimuth[0]*lift-mapOrigin[0])/mapCell),0,mapWidth-1);
                int fy=std::clamp((int)std::floor((p[1]-sunAzimuth[1]*lift-mapOrigin[1])/mapCell),0,mapHeight-1);
                float visible=contactCells[4*((size_t)fy*mapWidth+fx)+2]/255.0f*0.6f;
                bright+=visible;for(int c=0;c<3;++c)color[c]+=sunTint[c]*visible;
            }
            if(bright<.01f)continue;
            float fade=std::clamp((distance-10)/18,0.f,1.f)*std::clamp((reach-distance)/(.3f*reach),0.f,1.f);
            if(!fine)fade*=std::clamp((120.f-std::abs(dz))/32.f,0.f,1.f);
            float flicker=.72f+.28f*std::sin(phase+t*(.5f+grain));
            float pixels=(.095f+.21f*grain)*focal/depth;
            float alpha=fade*flicker*std::min(.68f,bright)*std::min(1.f,pixels*pixels);
            if(alpha<.012f)continue;
            float h=.5f*std::clamp(std::round(pixels),1.f,2.f)*depth/focal;
            auto vertex=[&](float sx,float sz) {
                Vertex v={p[0]+camera.right[0]*sx+camera.up[0]*sz,p[1]+camera.right[1]*sx+camera.up[1]*sz,p[2]+camera.right[2]*sx+camera.up[2]*sz,0,0,alpha,0};
                v.red=std::min(1.0f,color[0]/bright);v.green=std::min(1.0f,color[1]/bright);v.blue=std::min(1.0f,color[2]/bright);
                return v;
            };
            quad(particleVertices,vertex(-h,h),vertex(h,h),vertex(h,-h),vertex(-h,-h));
        }
    };
    field(false);
    if(beam)field(true);
}
} // namespace doom3d
