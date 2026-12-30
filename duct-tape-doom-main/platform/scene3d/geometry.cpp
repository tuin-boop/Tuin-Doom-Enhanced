#include "p_bosshealth.h"
/* The visible world each frame: leaf visibility, walls, flats and things
   batched per texture. */
#include "internal.h"
extern "C" {
#include "p_local.h"
}
#include "teleporter_preview.h"
#include "secret_dissolve.h"
#include "frame_workers.h"
#include <atomic>
#include "p_digwall.h"
extern "C" {
#include "p_solid.h"
#include "p_destruction2.h"
#include "p_rewind.h"
extern int p_breakablewalls;
}
#include "../../../scene.h"
#include "../../../map_world.h"
#include "../../../skin_partition.h"
extern "C" int director_view_active;
extern const lab::Scene *SV_Scene();
extern const lab::MapWorld *SV_MapWorld();
extern const lab::MapWorld *SV_PreviewDestruction(uint64_t*);
extern uint64_t SV_PublishedDestruction();
extern float SV_DoorRenderZ(float fraction);
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestProtectedBulletMarks(int,int,float,float,float);
#endif

namespace doom3d {
bool customGunPuff(const mobj_t *puff);
void quad(std::vector<Vertex> &out,Vertex a,Vertex b,Vertex c,Vertex d) {
    out.insert(out.end(),{a,b,c,a,c,d});
}
#include "dig_mesh.inc"
#include "dig_wall_mesh.inc"
#include "dig_flat_mesh.inc"
#include "solid_mesh.inc"
// Only reject whole bounds outside a side plane. Secondary views may see
// behind the player, so keep their complete geometry and simulation.
struct GeometryView {
    struct Plane {lab::Vec n;float offset;};
    Plane planes[4];
    bool enabled;
    GeometryView(const Uniforms &c,bool requested):enabled(requested &&
        c.projection[0]>0 && c.projection[1]>0 && !reflectionActive &&
        !settings.windowGlass && !teleporterPreview.active) {
        if(!enabled)return;
        for(int i=0;i<4;++i){
            const auto &axis=i<2?c.right:c.up;
            float k=c.projection[i/2]*(i%2?1.f:-1.f);
            lab::Vec n{c.forward[0]+k*axis[0],c.forward[1]+k*axis[1],c.forward[2]+k*axis[2]};
            planes[i]={n,n.x*c.eye[0]+n.y*c.eye[1]+n.z*c.eye[2]-4.f*lab::length(n)};
        }
    }
    bool visible(lab::Vec lo,lab::Vec hi) const {
        if(!enabled)return true;
        for(const auto &plane:planes){
            const auto &n=plane.n;
            // Test the corner furthest inside, allowing four units of edge padding.
            if(n.x*(n.x<0?lo.x:hi.x)+n.y*(n.y<0?lo.y:hi.y)+n.z*(n.z<0?lo.z:hi.z)<plane.offset)return false;
        }
        return true;
    }
};
#include "destruction2_render.inc"
#include "moving_door_damage.inc"
#include "solid_map_mesh.inc"
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestScrollingDamage(int final){
    static int line=-1;static fixed_t offset;int count=0;
    auto *player=players[displayplayer].mo;float x=units(player->x),y=units(player->y);
    for(const auto &batch:batches)for(const auto &v:batch.second){
        if(!(v.mode&MODE_ROCK)||std::hypot(v.x-x,v.y-y)>180)continue;
        ++count;
    }
    if(count)I_Error("Protected scrolling wall retained old holes");
    if(!final){
        for(int i=0;i<numlines;++i)if(lines[i].special==48&&lines[i].sidenum[0]>=0){
            auto &l=lines[i];float cx=units(l.v1->x+l.dx/2),cy=units(l.v1->y+l.dy/2);
            if(std::hypot(cx-x,cy-y)<180){line=i;break;}}
        if(line<0)I_Error("Missing scrolling-wall fixture");
        auto &l=lines[line];auto &s=sides[l.sidenum[0]];offset=s.textureoffset;
        int special=l.special,mid=s.midtexture,top=s.toptexture,bottom=s.bottomtexture;
        l.special=0;s.midtexture=R_TextureNumForName((char*)"FIREBLU1");
        if(!P_AnimatedWallProtected(line,0))I_Error("Animation first-frame detection failed");
        s.midtexture=R_TextureNumForName((char*)"FIREBLU2");
        if(!P_AnimatedWallProtected(line,0))I_Error("Animation later-frame detection failed");
        s.midtexture=R_TextureNumForName((char*)"GRAY1");s.toptexture=s.bottomtexture=0;
        if(P_AnimatedWallProtected(line,0))I_Error("Static wall was protected");
        l.special=48;if(!P_AnimatedWallProtected(line,0))I_Error("Scroll-only detection failed");
        l.special=special;s.midtexture=mid;s.toptexture=top;s.bottomtexture=bottom;
        float dx=units(l.dx),dy=units(l.dy),length=std::hypot(dx,dy),nx=dy/length,ny=-dx/length;
        float cx=units(l.v1->x+l.dx/2),cy=units(l.v1->y+l.dy/2),z=std::clamp(units(player->player->viewz),units(s.sector->floorheight)+4,units(s.sector->ceilingheight)-4),hit[6];int owner;
        if(SV_Trace(cx+nx*8,cy+ny*8,z,-nx*16,-ny*16,0,hit,&owner)>=1)I_Error("Restored animated wall has no collision");
        size_t before=SV_MapWorld()->cutCount();SV_Impact(hit,owner,2);
        if(p_destruction2){int count;auto *pieces=SV_D2Fragments(&count);bool found=false;
            for(int n=0;n<count;++n)if(pieces[n].born==leveltime&&pieces[n].half[0]<=2)found=true;
            if(!found)I_Error("Protected wall lost half-size gun chunks");}
        SV_Impact(hit,owner,24);
        if(SV_MapWorld()->cutCount()!=before)I_Error("Protected wall accepted new bullet/blast holes");
        I_TestProtectedBulletMarks(line,0,hit[0],hit[1],hit[2]);
        return;
    }
    if(sides[lines[line].sidenum[0]].textureoffset==offset)I_Error("Protected wall stopped scrolling");
    printf("PASS animated-wall protection: old holes removed, collision restored, no new bullet/blast cuts, static/animated/scroll-only detection, scrolling preserved\n");
}
#endif
// Cache only plain mesh data, before lamp tint and per-frame light masks.
// Fixed slots keep memory bounded even on very large maps.
struct SurfaceMesh {
    unsigned id=0,mode=0;
    float bottom=0,top=0,u=0,anchor=0,light=0;
    std::vector<Vertex> vertices;
    bool append(std::vector<Vertex> &out,unsigned key,unsigned flags,float shade,float low,
                float high=0,float offset=0,float origin=0){
        if(id==key&&mode==flags&&light==shade&&bottom==low&&top==high&&u==offset&&anchor==origin){
            out.insert(out.end(),vertices.begin(),vertices.end());
            return true;
        }
        id=key;mode=flags;light=shade;bottom=low;top=high;u=offset;anchor=origin;
        return false;
    }
};
static SurfaceMesh wallMesh[4096],flatMesh[4096];
static bool cacheWorld;
using FlatBounds=std::array<float,4>;
static std::vector<FlatBounds> nodeFlatBounds;
// Doom node boxes enclose wall segments. Reconstructed floor and ceiling
// polygons also have corners on BSP cuts with no wall segment at all.
static FlatBounds collectFlatBounds(unsigned node,int depth=0){
    if(node&NF_SUBSECTOR){
        unsigned leaf=node&~NF_SUBSECTOR;
        if(leaf>=floorBounds.size())I_Error((char*)"Invalid visibility leaf");
        return floorBounds[leaf];
    }
    if(node>=nodeFlatBounds.size()||depth>numnodes)I_Error((char*)"Invalid visibility node");
    auto a=collectFlatBounds(nodes[node].children[0],depth+1);
    auto b=collectFlatBounds(nodes[node].children[1],depth+1);
    return nodeFlatBounds[node]={std::min(a[0],b[0]),std::min(a[1],b[1]),
                                 std::max(a[2],b[2]),std::max(a[3],b[3])};
}
void invalidateWorldMeshes(){
    nodeFlatBounds.clear();
    for(auto &m:wallMesh)m.id=0;
    for(auto &m:flatMesh)m.id=0;
}
static void addWall(const line_t &line,int side,Point a,Point b,float bottom,float top,int tex,float anchor,float light,bool facing,int span,const GeometryView &view) {
    wallLights(line,side,a,b,bottom,top,tex,anchor,span);
    if(!facing||top<=bottom)return;
    // Keep wallLights above the rejection so unseen emitters still light the room.
    if(!view.visible({std::min(a.x,b.x),std::min(a.y,b.y),bottom},
                     {std::max(a.x,b.x),std::max(a.y,b.y),top})){
        float damage[4];
        if(!P_GlobalDigEnabled()||!P_GlobalDigBounds(int(&line-lines),side,damage))return;
    }
    const sector_t *back=side?line.frontsector:line.backsector;
    if(span==1&&back&&secretDissolveDoor(int(back-sectors)))return;
    if(span==1&&back&&movingDoorDamage(int(back-sectors))){
        const auto *door=SD_Description(int(back-sectors));int id=int(&line-lines);
        if(id==door->face[0]||id==door->face[1])return;
    }
    if(tex<=0){
        // Some classic maps omit a required upper/lower texture and rely on
        // software flat filling. Seal that solid span with its backing flat.
        const sector_t *back=side?line.frontsector:line.backsector;
        if(!back||(span!=1&&span!=2))return;
        int flat=span==1?back->ceilingpic:back->floorpic;
        if(flat==skyflatnum)return;
        tex=-1-(firstflat+flattranslation[flat]);
    }else tex=texturetranslation[tex];
    const Image &material=tex<0?lumpImage(-1-tex,true):wallImage(tex);
    float u=units(sides[line.sidenum[side]].textureoffset),len=std::hypot(b.x-a.x,b.y-a.y);
    if(addExcavatedWall(line,side,span,a,b,bottom,top,tex,anchor,light))return;
    auto &out=batches[tex];unsigned mode=sectorMode(sides[line.sidenum[side]].sector);
    if(material.leaded&&settings.emissive)mode|=MODE_STAINED_GLASS;
    size_t first=out.size();
    // Wall coordinates restart on every line, so each section seeds its own tiles.
    unsigned seed=(unsigned)(&line-lines)*8u+(unsigned)side*4u+(unsigned)span+1u;
    if(!addBrokenWall(out,line,side,span,material,a,b,bottom,top,u,anchor,light,mode,seed)) {
        auto &mesh=wallMesh[(seed^(seed>>12))&4095];
        if(!cacheWorld||!mesh.append(out,seed,mode,light,bottom,top,u,anchor)){
            Vertex corners[4]={{a.x,a.y,top,u,anchor-top,light,mode},{b.x,b.y,top,u+len,anchor-top,light,mode},
                           {b.x,b.y,bottom,u+len,anchor-bottom,light,mode},{a.x,a.y,bottom,u,anchor-bottom,light,mode}};
            for(int n=0;n<4;++n) {bakeWallCoordinates(line,side,n==1||n==2?len:0,corners[n],true);corners[n].statics=seed;}
            quad(out,corners[0],corners[1],corners[2],corners[3]);
            if(cacheWorld)mesh.vertices.assign(out.end()-6,out.end());
        }
    }
    lampGlow(out,first,sides[line.sidenum[side]].sector,material);
}
#include "sliding_doors.inc"
// The mirrored pass draws the world a second time, so it runs only while a
// reflective floor can be on screen. Doom's own visibility answers that: the
// BSP front to back from the eye, one-sided walls and closed doors covering
// the view angles behind them until the whole view is covered. Walls are full
// height and the sky hides what lies past it, so the map's plan is enough; a
// closed door under a sky ceiling still counts as open, since sky ceilings
// rise above their walls (skyTop). Angles run from the view direction.
struct ViewCover {
    std::vector<std::pair<float,float>> spans; // Sorted, merged.
    // A span from lo across width radians, split where it wraps past behind.
    template<class F> static bool parts(float lo,float width,F &&f) {
        float hi=lo+width;
        if(hi<=doomPi) return f(lo,hi);
        return f(lo,(float)doomPi)&&f((float)-doomPi,hi-2*(float)doomPi);
    }
    bool hidden(float lo,float width) const {
        return parts(lo,width,[&](float a,float b){
            for(const auto &s:spans) if(s.first<=a&&s.second>=b) return true;
            return false;
        });
    }
    void cover(float lo,float width) {
        parts(lo,width,[&](float a,float b){
            spans.push_back({a,b});std::sort(spans.begin(),spans.end());
            size_t count=0;
            for(size_t i=0;i<spans.size();++i) {
                auto s=spans[i];
                if(count&&s.first<=spans[count-1].second)spans[count-1].second=std::max(spans[count-1].second,s.second);
                else spans[count++]=s;
            }
            spans.resize(count);return true;
        });
    }
    bool full() const {return spans.size()==1&&spans[0].first<=-doomPi&&spans[0].second>=doomPi;}
};
RoomVisibility roomVisibility;
// Which of the candidate leaves the eye can see (visible[leaf] set).
static void visibleLeaves(const Uniforms &camera,const std::vector<char> &candidate,std::vector<char> &visible,bool mapLines=false,bool rooms=false) {
    float ex=camera.eye[0],ey=camera.eye[1];
    float yaw=std::atan2(camera.right[0],-camera.right[1]);
    auto relative=[&](float x,float y){return std::remainder(std::atan2(y-ey,x-ex)-yaw,2*(float)doomPi);};
    // Looking up or down widens the view's footprint on the map: the frustum's
    // corners lean back toward the eye, and once its lower or upper edge passes
    // straight down or up the footprint is the whole circle.
    float tanH=1/camera.projection[0],tanV=1/camera.projection[1];
    float flat=std::hypot(camera.forward[0],camera.forward[1]),reach=flat-tanV*std::abs(camera.forward[2]);
    float half=reach>0.05f?std::min((float)doomPi,std::atan2(tanH,reach)+0.05f):(float)doomPi;
    static ViewCover view;view.spans.clear();
    // Horizontal reflections share the same XY eye. Traverse a full circle
    // for room rejection so pitch, roll and reflected rays stay covered.
    if(!rooms&&half<doomPi){view.spans={{-(float)doomPi,-half},{half,(float)doomPi}};}
    // A convex shape's angles from the eye, a little wider so a wall's end
    // never quite hides a floor running up to it; false when the eye is inside.
    auto extent=[&](const Point *points,size_t count,float &lo,float &width) {
        float base=relative(points[0].x,points[0].y),low=0,high=0;
        for(size_t i=1;i<count;++i) {
            float d=std::remainder(relative(points[i].x,points[i].y)-base,2*(float)doomPi);
            low=std::min(low,d);high=std::max(high,d);
        }
        if(high-low>=doomPi-0.01f) return false;
        lo=std::remainder(base+low-0.01f,2*(float)doomPi);width=high-low+0.02f;return true;
    };
    auto seen=[&](const Point *points,size_t count) {
        float lo,width;
        return !extent(points,count,lo,width)||!view.hidden(lo,width);
    };
    std::function<void(unsigned)> walk=[&](unsigned node) {
        if(view.full()) return;
        if(node&NF_SUBSECTOR) {
            unsigned leaf=node&~NF_SUBSECTOR;
            if(leaf>=(unsigned)numsubsectors) return;
            if(rooms){
                roomVisibility.leaf[leaf]=1;
                roomVisibility.room[subsectors[leaf].sector-sectors]=1;
                roomVisibility.visible.push_back(int(leaf));
            }
            const auto &poly=floors[leaf];
            if(!candidate.empty()&&candidate[leaf]&&poly.size()>=3&&seen(poly.data(),poly.size())) visible[leaf]=1;
            const subsector_t &sub=subsectors[leaf];
            for(int i=0;i<sub.numlines;++i) {
                const seg_t &seg=segs[sub.firstline+i];
                const sector_t *front=seg.frontsector,*back=seg.backsector;
                bool solid=!back||(front->ceilingpic!=skyflatnum&&back->ceilingpic!=skyflatnum&&
                    (ceilZ(back)<=floorZ(front)||floorZ(back)>=ceilZ(front)));
                if(rooms){
                    // Reject only beyond opaque spans. Keep sky gaps, moving
                    // panels and near-plane intersections open.
                    if(!solid||front->ceilingpic==skyflatnum||front->floorpic==skyflatnum||
                       (back&&(back->floorpic==skyflatnum||SD_Enabled()||secretDissolveDoor(int(back-sectors)))))continue;
                    int tex=!back?seg.sidedef->midtexture:
                        ceilZ(back)<=floorZ(front)?seg.sidedef->toptexture:seg.sidedef->bottomtexture;
                    if(tex<=0||!wallImage(texturetranslation[tex]).opaque)continue;
                    float dx=units(seg.v2->x)-units(seg.v1->x),dy=units(seg.v2->y)-units(seg.v1->y);
                    float cross=dx*(ey-units(seg.v1->y))-dy*(ex-units(seg.v1->x));
                    if(cross*cross<=16.f*(dx*dx+dy*dy))continue;
                }
                float a1=relative(units(seg.v1->x),units(seg.v1->y)),a2=relative(units(seg.v2->x),units(seg.v2->y));
                float span=std::remainder(a1-a2,2*(float)doomPi);
                if(span>0){
                    if(mapLines&&!view.hidden(a2,span))seg.linedef->flags|=ML_MAPPED;
                    if(solid&&!P_GlobalDigBreachFace(int(seg.linedef-lines),seg.sidedef==&sides[seg.linedef->sidenum[0]]?0:1))view.cover(a2,span);
                }
            }
            return;
        }
        if(node>=(unsigned)numnodes) return;
        const node_t &n=nodes[node];
        float px=ex-units(n.x),py=ey-units(n.y);
        int side=units(n.dy)*px-units(n.dx)*py>0?0:1;
        walk(n.children[side]);
        // The far side only if some of its box is still in view.
        const fixed_t *box=n.bbox[side^1];
        Point corners[4]={{units(box[BOXLEFT]),units(box[BOXTOP])},{units(box[BOXRIGHT]),units(box[BOXTOP])},
                          {units(box[BOXRIGHT]),units(box[BOXBOTTOM])},{units(box[BOXLEFT]),units(box[BOXBOTTOM])}};
        if(rooms){
            unsigned child=n.children[side^1];
            const auto &b=(child&NF_SUBSECTOR)?floorBounds[child&~NF_SUBSECTOR]:nodeFlatBounds[child];
            corners[0].x=corners[3].x=std::min(corners[0].x,b[0]);
            corners[2].y=corners[3].y=std::min(corners[2].y,b[1]);
            corners[1].x=corners[2].x=std::max(corners[1].x,b[2]);
            corners[0].y=corners[1].y=std::max(corners[0].y,b[3]);
        }
        bool inside=ex>=corners[0].x&&ex<=corners[1].x&&ey>=corners[2].y&&ey<=corners[0].y;
        if(inside||seen(corners,4)) walk(n.children[side^1]);
    };
    walk(numnodes?unsigned(numnodes-1):unsigned(NF_SUBSECTOR));
}
// The nearest reflective liquid below the eye that it can see sets this
// frame's mirror plane (visibleLeaves).
static void findReflection(const Uniforms &camera) {
    reflectionActive=false;
    if((profile.skip&I_RENDER3D_SKIP_REFLECTIONS)||camera.effects[2]!=0)return;
    if(!settings.reflections){toxicReflection(camera);return;}
    static std::vector<char> candidate,visible;
    static std::vector<std::pair<float,int>> near;near.clear();
    for(int i=0;i<numsectors;++i) {
        if(!sectorMist[i].reflective||sectors[i].floorpic==skyflatnum)continue;
        float z=floorZ(&sectors[i]);if(camera.eye[2]<z+1)continue;
        for(int leaf:sectorFloors[i]) {
            const auto &b=floorBounds[leaf];
            float dx=std::max({b[0]-camera.eye[0],0.0f,camera.eye[0]-b[2]}),dy=std::max({b[1]-camera.eye[1],0.0f,camera.eye[1]-b[3]});
            float d=std::hypot(dx,dy);
            if(d<1024)near.push_back({d,leaf});
        }
    }
    if(!near.empty()) {
        candidate.assign(numsubsectors,0);visible.assign(numsubsectors,0);
        for(const auto &n:near)candidate[n.second]=1;
        visibleLeaves(camera,candidate,visible);
        float nearest=1024;
        for(const auto &[d,leaf]:near) if(visible[leaf]&&d<nearest) {
            nearest=d;reflectionPlane=floorZ(subsectors[leaf].sector);reflectionActive=true;
        }
    }
}
// Decorative building returns extend away from the playable courtyard,
// perpendicular to the adjoining facade, rather than along its low boundary.
struct OutdoorFinish {int line,source,texture;Point a,b;float bottom,top,anchor,u;bool existingSide;};
static const std::vector<OutdoorFinish> &outdoorFinishes() {
    static std::vector<OutdoorFinish> result;
    static int level=-1;
    if(!settings.outdoorWallFinish){result.clear();level=-1;return result;}
    if(level==r_levelserial)return result;
    level=r_levelserial;result.clear();
    std::vector<std::vector<int>> touching(numvertexes);
    for(int i=0;i<numlines;++i){
        touching[lines[i].v1-vertexes].push_back(i);
        touching[lines[i].v2-vertexes].push_back(i);
    }
    for(int i=0;i<numlines;++i){
        const line_t &low=lines[i];
        if(low.backsector||low.sidenum[0]<0||!low.frontsector||low.special||
           low.frontsector->ceilingpic!=skyflatnum||sides[low.sidenum[0]].midtexture<=0)continue;
        float bottom=ceilZ(low.frontsector);
        for(vertex_t *corner:{low.v1,low.v2}){
            for(int j:touching[corner-vertexes]){
                const line_t &facade=lines[j];
                if(j==i||facade.backsector||facade.sidenum[0]<0||!facade.frontsector||
                   facade.frontsector->ceilingpic!=skyflatnum)continue;
                const side_t &art=sides[facade.sidenum[0]];
                float top=ceilZ(facade.frontsector),dx=units(facade.dx),dy=units(facade.dy),length=std::hypot(dx,dy);
                if(art.midtexture<=0||top<=bottom+16||top-bottom>512||length<1)continue;
                // Only facade ends beside a low boundary; do not invent a
                // corner on a perpendicular existing side wall.
                float lx=units(low.dx),ly=units(low.dy);
                bool existingSide=std::abs(dx*ly-dy*lx)>0.05f*length*std::hypot(lx,ly);
                int texture=art.midtexture;
                float anchor=(facade.flags&ML_DONTPEGBOTTOM)?floorZ(art.sector)+units(textureheight[texture]):top;
                if(existingSide){
                    // Continue an already angled side along its own direction,
                    // beyond the low boundary. Keeping only its existing face
                    // left another abrupt cutoff when walking around it.
                    Point a={units(facade.v1->x),units(facade.v1->y)};
                    Point b={units(facade.v2->x),units(facade.v2->y)};
                    float u=units(art.textureoffset),keep=std::min(length,192.0f);
                    Point end={units(corner->x),units(corner->y)};
                    float direction=corner==facade.v1?-1.0f:1.0f;
                    Point far={end.x+direction*dx/length*192,end.y+direction*dy/length*192};
                    if(corner==facade.v1){
                        b={a.x+dx/length*keep,a.y+dy/length*keep};
                        a=far;u-=192;
                    }else{
                        a={b.x-dx/length*keep,b.y-dy/length*keep};u+=length-keep;
                        b=far;
                    }
                    result.push_back({i,j,texture,a,b,bottom,top,anchor+units(art.rowoffset),u,true});
                    continue;
                }
                char name[9];R_TextureName(texture,name);
                if(name[0]=='S'&&name[1]=='W'&&(name[2]=='1'||name[2]=='2')){
                    // A switch recess borrows nearby plain masonry, while
                    // keeping the height of the facade actually at the corner.
                    float nearest=129;
                    for(int k=0;k<numlines;++k)for(int side=0;side<2;++side){
                        const line_t &other=lines[k];if(other.sidenum[side]<0)continue;
                        const side_t &candidate=sides[other.sidenum[side]];
                        const sector_t *back=side?other.frontsector:other.backsector;
                        int tex=back?candidate.toptexture:candidate.midtexture;
                        if(tex<=0||candidate.sector->ceilingpic!=skyflatnum||
                           (back&&back->ceilingpic==skyflatnum)||ceilZ(candidate.sector)<top)continue;
                        char plain[9];R_TextureName(tex,plain);
                        if(plain[0]=='S'&&plain[1]=='W'&&(plain[2]=='1'||plain[2]=='2'))continue;
                        float gap=std::min(std::hypot(units(other.v1->x-corner->x),units(other.v1->y-corner->y)),
                                           std::hypot(units(other.v2->x-corner->x),units(other.v2->y-corner->y)));
                        if(gap<nearest){nearest=gap;texture=tex;}
                    }
                    if(nearest>128)continue;
                }
                Point a={units(corner->x),units(corner->y)};
                // Map fronts face right of their oriented line. The left
                // normal therefore goes back into the building, away from play.
                Point b={a.x-dy/length*192,a.y+dx/length*192};
                if(corner==low.v2)std::swap(a,b);
                float u=units(art.textureoffset)+(corner==facade.v2?length:0);
                result.push_back({i,j,texture,a,b,bottom,top,anchor+units(art.rowoffset),u,false});
            }
        }
    }
    fprintf(stderr,"Outdoor wall finish: %zu cosmetic returns\n",result.size());
    return result;
}
static void outdoorFinishGeometry(const Uniforms &camera,const std::vector<float> &skyTop) {
    static int diagnosticLevel=-1;
    if(M_CheckParm((char*)"-verifywallfinish")&&diagnosticLevel!=r_levelserial){
        diagnosticLevel=r_levelserial;
        fprintf(stderr,"Wall finish view: %.2f %.2f %.2f yaw %.2f\n",camera.eye[0],camera.eye[1],camera.eye[2],std::atan2(camera.forward[1],camera.forward[0])*180/doomPi);
        for(int n=0;n<numlines;++n){const line_t &l=lines[n];if(l.backsector||l.sidenum[0]<0||!l.frontsector||l.frontsector->ceilingpic!=skyflatnum)continue;
            const side_t &art=sides[l.sidenum[0]];char name[9];R_TextureName(art.midtexture,name);
            fprintf(stderr,"Wall finish boundary %d: %.0f %.0f -> %.0f %.0f top %.0f sector %d tex %s\n",n,units(l.v1->x),units(l.v1->y),units(l.v2->x),units(l.v2->y),ceilZ(l.frontsector),int(l.frontsector-sectors),name);}
    }
    for(const auto &f:outdoorFinishes()){
        const line_t &low=lines[f.line],&source=lines[f.source];
        if(std::abs(ceilZ(low.frontsector)-f.bottom)>0.1f||std::abs(ceilZ(source.frontsector)-f.top)>0.1f)continue;
        // Match the *visible* top of the adjoining facade, including the
        // original map's low sky ceilings. They can clip that facade lower
        // than its sector ceiling when the camera moves sideways.
        Point corner=std::hypot(f.a.x-units(source.v1->x),f.a.y-units(source.v1->y))<0.1f||
                     std::hypot(f.a.x-units(source.v2->x),f.a.y-units(source.v2->y))<0.1f?f.a:f.b;
        float mx=(units(source.v1->x)+units(source.v2->x))*0.5f;
        float my=(units(source.v1->y)+units(source.v2->y))*0.5f;
        // Sample just inside the facade to avoid ambiguous shared BSP edges.
        corner.x+=(mx-corner.x)*0.001f;corner.y+=(my-corner.y)*0.001f;
        auto visibleTop=[&](float z){
            float rx=corner.x-camera.eye[0],ry=corner.y-camera.eye[1],rz=z-camera.eye[2];
            for(size_t n=0;n+2<skyVertices.size();n+=3){
                const Vertex &a=skyVertices[n],&b=skyVertices[n+1],&c=skyVertices[n+2];
                float ex=b.x-a.x,ey=b.y-a.y,ez=b.z-a.z;
                float fx=c.x-a.x,fy=c.y-a.y,fz=c.z-a.z;
                float px=ry*fz-rz*fy,py=rz*fx-rx*fz,pz=rx*fy-ry*fx;
                float det=ex*px+ey*py+ez*pz;if(std::abs(det)<0.0001f)continue;
                float tx=camera.eye[0]-a.x,ty=camera.eye[1]-a.y,tz=camera.eye[2]-a.z;
                float u=(tx*px+ty*py+tz*pz)/det;if(u<0||u>1)continue;
                float qx=ty*ez-tz*ey,qy=tz*ex-tx*ez,qz=tx*ey-ty*ex;
                float v=(rx*qx+ry*qy+rz*qz)/det;if(v<0||u+v>1)continue;
                float t=(fx*qx+fy*qy+fz*qz)/det;
                if(t>0.0001f&&t<0.9999f)return false;
            }
            return true;
        };
        float top=f.top;
        if(!f.existingSide&&!visibleTop(top)){
            float lo=f.bottom,hi=top;if(!visibleTop(lo+0.01f))continue;
            for(int step=0;step<12;++step){float mid=(lo+hi)*0.5f;if(visibleTop(mid))lo=mid;else hi=mid;}
            top=lo;
        }
        if(top<=f.bottom+0.25f)continue;
        float dx=units(low.dx),dy=units(low.dy),norm=std::hypot(dx,dy);
        float nx=-dy/norm,ny=dx/norm,plane=nx*units(low.v1->x)+ny*units(low.v1->y);
        auto panel=[&](Point a,Point b,int texture,float u,float anchor){
            if((b.x-a.x)*(camera.eye[1]-a.y)-(b.y-a.y)*(camera.eye[0]-a.x)>=0)return;
            int tex=texturetranslation[texture];wallImage(tex);
            float length=std::hypot(b.x-a.x,b.y-a.y),light=lighting(source.frontsector);
            if(std::abs(b.y-a.y)<0.01f)light=std::max(0.1f,light-0.04f);
            if(std::abs(b.x-a.x)<0.01f)light=std::min(1.0f,light+0.04f);
            unsigned mode=sectorMode(source.frontsector)|MODE_SCENERY_RETURN;
            Vertex v[4]={{a.x,a.y,top,u,anchor-top,light,mode},
                         {b.x,b.y,top,u+length,anchor-top,light,mode},
                         {b.x,b.y,f.bottom,u+length,anchor-f.bottom,light,mode},
                         {a.x,a.y,f.bottom,u,anchor-f.bottom,light,mode}};
            for(auto &vertex:v){vertex.red=nx;vertex.green=ny;vertex.blue=plane;
                vertex.sunU=skyTop[low.frontsector-sectors];vertex.sunV=f.bottom;}
            quad(batches[tex],v[0],v[1],v[2],v[3]);
        };
        panel(f.a,f.b,f.texture,f.u,f.anchor);
    }
}
// Original sky ceilings and curtains continue to hide everything beyond
// the playable map, independently of decorative wall returns.
static const std::vector<float> &skyTops(float fraction) {
    static std::vector<float> skyTop;skyTop.resize(numsectors);
    for(int i=0;i<numsectors;++i) {
        skyTop[i]=ceilZ(&sectors[i]);
        if(sectors[i].ceilingpic!=skyflatnum)continue;
        for(const mobj_t *thing=sectors[i].thinglist;thing;thing=thing->snext) {
            if(thing->sprite<0||thing->sprite>=numsprites)continue;
            const auto &sprite=sprites[thing->sprite];int frame=thing->frame&FF_FRAMEMASK;
            if(frame>=sprite.numframes)continue;
            const auto &sf=sprite.spriteframes[frame];
            float x,y,z;interpolatedPosition(*thing,fraction,x,y,z);
            for(int r=0;r<(sf.rotate?8:1);++r)skyTop[i]=std::max(skyTop[i],z+units(spritetopoffset[sf.lump[r]])+1);
        }
    }
    // A low sky strip beside a taller exterior wall can cut off the
    // wall before the sightline reaches it. Move the sky mask up to
    // the adjoining wall's height. wallGeometry closes the gap above
    // the low perimeter with sky, leaving the actual walls unchanged.
    static int boundaryLevel=-1;
    static std::vector<std::pair<int,int>> corners;
    if(boundaryLevel!=r_levelserial){
        boundaryLevel=r_levelserial;
        corners.clear();
        std::vector<std::vector<int>> ends(numvertexes);
        for(int i=0;i<numlines;++i){
            const line_t &wall=lines[i];
            if(wall.backsector||!wall.frontsector||wall.sidenum[0]<0||
               sides[wall.sidenum[0]].midtexture<=0)continue;
            for(auto *v:{wall.v1,wall.v2})
                ends[v-vertexes].push_back(int(wall.frontsector-sectors));
        }
        for(int i=0;i<numlines;++i){
            const line_t &edge=lines[i];
            if(!edge.frontsector||!edge.backsector||edge.frontsector==edge.backsector)continue;
            int a=int(edge.frontsector-sectors),b=int(edge.backsector-sectors);
            for(auto *v:{edge.v1,edge.v2}){
                const auto &walls=ends[v-vertexes];
                if(std::find(walls.begin(),walls.end(),a)==walls.end()||
                   std::find(walls.begin(),walls.end(),b)==walls.end())continue;
                corners.emplace_back(a,b);
                break;
            }
        }
    }
    // Heights may change with lifts and doors. Use only actual ceilings
    // so the adjustment cannot propagate across a chain of sky sectors.
    for(const auto &corner:corners){
        int a=corner.first,b=corner.second;
        if(sectors[a].ceilingheight>sectors[b].ceilingheight)std::swap(a,b);
        const sector_t &low=sectors[a],&high=sectors[b];
        if(low.ceilingpic!=skyflatnum||high.ceilingpic!=skyflatnum||
           low.floorheight!=high.floorheight||low.ceilingheight<=low.floorheight||
           low.ceilingheight==high.ceilingheight)continue;
        skyTop[a]=std::max(skyTop[a],ceilZ(&high));
    }
    return skyTop;
}
// Floors and ceilings, batched per flat; sky flats go into skyVertices.
static void flatGeometry(const std::vector<float> &skyTop,const GeometryView &view) {
    for(int i=0;i<numsubsectors;++i) {
        if(!roomVisibility.leaf.empty()&&!roomVisibility.leaf[i])continue;
        const auto &poly=floors[i]; if(poly.size()<3) continue;
        const sector_t *sector=subsectors[i].sector;
        if(digMeshEnabled()&&sector->tag==19001)continue;
        int support=P_GlobalDigBreachSupportRoom(int(sector-sectors));
        // Excavations and dissolved doors can extend beyond the original bounds.
        if(view.enabled&&support<0&&!secretDissolveDoor(int(sector-sectors))){
            const auto &b=floorBounds[i];
            float floor=floorZ(sector),top=sector->ceilingpic==skyflatnum?skyTop[sector-sectors]:ceilZ(sector);
            if(!view.visible({b[0],b[1],std::min(floor,top)},{b[2],b[3],std::max(floor,top)})&&
               !(P_GlobalDigEnabled()&&(P_GlobalDigSolidFlat(int(sector-sectors),0)||P_GlobalDigSolidFlat(int(sector-sectors),1))))continue;
        }
        for(int ceiling=0;ceiling<2;++ceiling) {
            // A destroyed closed slab needs a roof at the exposed room's
            // ceiling, not its original coincident floor/ceiling plane.
            int flat=ceiling?(support>=0?sectors[support].ceilingpic:sector->ceilingpic):support>=0?sectors[support].floorpic:sector->floorpic;
            if(flat==skyflatnum) {
                float z=ceiling?skyTop[sector-sectors]:floorZ(sector);
                for(size_t n=1;n+1<poly.size();++n) for(Point p:{poly[0],poly[n],poly[n+1]}) skyVertices.push_back({p.x,p.y,z});
                continue;
            }
            int lump=firstflat+flattranslation[flat];
            const Image &material=lumpImage(lump,true);
            float z=ceiling?ceilZ(sector):floorZ(sector),light=lighting(support>=0?&sectors[support]:sector);
            if(ceiling&&secretDissolveDoor(int(sector-sectors)))z=SD_Description(int(sector-sectors))->top;
            if(ceiling&&support>=0){float floor=floorZ(sector);P_GlobalDigBreachRoomBounds(int(sector-sectors),&floor,&z);}
            // MODE_MIRROR_FLOOR: this floor samples the mirrored pass.
            unsigned mirror=settings.reflections&&reflectionActive&&!ceiling&&sectorMist[sector-sectors].reflective&&std::abs(z-reflectionPlane)<0.5f?MODE_MIRROR_FLOOR:0;
            if(!ceiling&&sectorMist[sector-sectors].liquid)mirror|=MODE_LIQUID;

            if(addExcavatedFlat(i,ceiling,-1-lump,z,light,mirror|sectorMode(sector)))continue;
            auto &out=batches[-1-lump];size_t first=out.size();
            if(!addBrokenFlat(out,i,int(sector-sectors),ceiling,material,z,light,mirror|sectorMode(sector))){
                const unsigned key=unsigned(i)*2+ceiling+1;
                auto &mesh=flatMesh[key&4095];
                bool retain=cacheWorld&&poly.size()<=12;
                if(!retain||!mesh.append(out,key,mirror|sectorMode(sector),light,z)){
                    for(size_t n=1;n+1<poly.size();++n) for(Point p:{poly[0],poly[n],poly[n+1]})
                        out.push_back({p.x,p.y,z,p.x,-p.y,light,mirror|sectorMode(sector)});
                    if(retain)mesh.vertices.assign(out.begin()+first,out.end());
                }
            }
            lampGlow(out,first,sector,material);
        }
    }
}
// The upper, lower, middle and one-sided wall sections of every line side,
// and sky walls along the edges of sky ceilings.
// allSides: also wall sides facing away from the eye, for frames that
// capture glass probes from elsewhere.
static void wallGeometry(const Uniforms &camera,const std::vector<float> &skyTop,bool allSides,const GeometryView &view) {
    auto skyWall=[](Point a,Point b,float bottom,float top) {
        if(top<=bottom)return;
        for(const Vertex &v:{Vertex{a.x,a.y,bottom},Vertex{b.x,b.y,bottom},Vertex{b.x,b.y,top},
                             Vertex{a.x,a.y,bottom},Vertex{b.x,b.y,top},Vertex{a.x,a.y,top}})skyVertices.push_back(v);
    };
    for(int i=0;i<numlines;++i) {
        const line_t &line=lines[i];
        if(digMeshEnabled()&&((line.frontsector&&line.frontsector->tag==19001)||(line.backsector&&line.backsector->tag==19001)))continue;
        for(int side=0;side<2;++side) {
            if(line.sidenum[side]<0) continue;
            const side_t &s=sides[line.sidenum[side]];
            const sector_t *front=s.sector,*back=side?line.frontsector:line.backsector;
            Point a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)};
            Point b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
            bool facing=allSides||(b.x-a.x)*(camera.eye[1]-a.y)-(b.y-a.y)*(camera.eye[0]-a.x)<=0;
            if(roomVisibility.hidden(int(front-sectors)))facing=false;
            if(!facing&&P_GlobalDigEnabled()){float damage[4];facing=P_GlobalDigBounds(i,side,damage)!=0;}
            float floor=floorZ(front),ceil=ceilZ(front),row=units(s.rowoffset),light=lighting(front);
            if(secretDissolveDoor(int(front-sectors)))ceil=SD_Description(int(front-sectors))->top;
            if(std::abs(b.y-a.y)<0.01) light=std::max(0.1f,light-0.04f);
            if(std::abs(b.x-a.x)<0.01) light=std::min(1.0f,light+0.04f);
            if(!back) {
                P_GlobalDigBreachRoomBounds(int(front-sectors),&floor,&ceil);
                float anchor=ceil;
                if(s.midtexture && (line.flags&ML_DONTPEGBOTTOM)) anchor=floor+units(textureheight[s.midtexture]);
                addWall(line,side,a,b,floor,ceil,s.midtexture,anchor+row,light,facing,0,view);
            } else {
                float bf=floorZ(back),bc=ceilZ(back);
                if(secretDissolveDoor(int(back-sectors)))bc=SD_Description(int(back-sectors))->top;
                bool sharedSky=front->ceilingpic==skyflatnum&&back->ceilingpic==skyflatnum;
                if(bc<ceil&&!sharedSky) {
                    float anchor=(line.flags&ML_DONTPEGTOP)?ceil:((SD_Enabled()&&SD_Description(int(back-sectors)))?bf:bc)+(s.toptexture?units(textureheight[s.toptexture]):0);
                    addWall(line,side,a,b,std::max(bc,floor),ceil,s.toptexture,anchor+row,light,facing,1,view);
                }
                if(bf>floor) {
                    float anchor=(line.flags&ML_DONTPEGBOTTOM)?ceil:bf;
                    addWall(line,side,a,b,floor,std::min(bf,ceil),s.bottomtexture,anchor+row,light,facing,2,view);
                }
                if(s.midtexture) {
                    int tex=texturetranslation[s.midtexture]; Image &image=wallImage(tex);
                    float low=std::max(floor,bf),high=std::min(ceil,bc);
                    float anchor=(line.flags&ML_DONTPEGBOTTOM)?low+image.height:high;
                    anchor+=row;
                    float top=std::min(high,anchor),bottom=std::max(low,anchor-image.height);
                    addWall(line,side,a,b,bottom,top,s.midtexture,anchor,light,facing,3,view);
                }
            }
            if(front->ceilingpic==skyflatnum){
                float bottom=back&&back->ceilingpic==skyflatnum?std::max(skyTop[back-sectors],floor):ceil;
                skyWall(a,b,bottom,skyTop[front-sectors]);
            }
        }
    }
}
struct Caster { const mobj_t *thing;const Image *image;int lump;bool flip;float x,y,z,distance;RagdollCard card{}; };
// The rotation of a sprite seen from (dx,dy) away, for a thing facing angle.
static unsigned spriteRotation(float dx,float dy,angle_t facing) {
    angle_t angle=(angle_t)(int64_t)(atan2(dy,dx)*(4294967296.0/(2*doomPi)));
    return (angle-facing+(unsigned)(ANG45/2)*9)>>29;
}
// The dynamic light on a thing (pulse, rgb) and the strongest light above it
// that can cast its shadow; returns that light's strength. The classic
// flashlight goes to beam instead, in the shaders' 1/8 steps (beamSteps).
static void dynamicThingLight(const mobj_t *thing,float x,float y,float z,std::array<float,3> &pulse,std::array<float,3> &beam,ShadowLights &shadowLights) {
    for(unsigned n=0;n<flashes.count;++n) {
        if(fogOnly[n])continue;
        float contribution=flashAt(x,y,z+units(thing->height)*0.5f,flashes.lights[n]);
        if(settings.classicFlashlight&&flashes.lights[n].direction[3]>0) {
            float stepped=std::floor(std::min(contribution,1.0f)*8+0.5f)/8;
            for(int c=0;c<3;++c) beam[c]+=stepped*flashes.lights[n].color[c];
        } else {
            // Static lights reach sprites through the baked light at their feet.
            float dynamic=contribution*(1-(bakedLightsActive?flashes.lights[n].baked:0));
            for(int c=0;c<3;++c) pulse[c]+=dynamic*flashes.lights[n].color[c];
        }
        bool bounce=lightKinds[n]==I_RENDER3D_LIGHT_FLASHLIGHT&&flashes.lights[n].direction[3]<=0;
        if(!bounce&&lightSources[n]!=thing&&flashes.lights[n].position[2]>z+8) {
            const Flash &f=flashes.lights[n];
            shadowLights.add({f.position[0],f.position[1],f.position[2],contribution});
        }
    }
}
// Immutable scene inputs, independent output per actor. No image-cache or
// geometry mutation occurs in the workers.
struct ThingLighting {
    mobj_t *thing;int sector;float x,y,z;bool mirrored;
    std::array<float,3> pulse{},beam{},baked{};
    ShadowLights shadows;StaticSample statics;
};
static void lightThing(ThingLighting &v) {
    v.pulse={};v.beam={};v.shadows={};v.statics={};
    dynamicThingLight(v.thing,v.x,v.y,v.z,v.pulse,v.beam,v.shadows);
    v.baked=bakedLightAt(v.x,v.y,v.z+units(v.thing->height)*0.5f,&sectors[v.sector],&v.statics);
    staticShadows(v.statics,v.z,v.shadows);
}
// Things standing in a liquid sink in a little, like Heretic's
// footclip (the floor hides their feet; small pickups only a
// little), and thick liquids wrap a wobbling collar of goo around
// them. Pools are often several sectors at one height, so every
// liquid floor counts, not only pits. Returns how far the sprite sinks.
static float sinkInLiquid(const mobj_t *thing,int i,const Image &image,float x,float y,const Uniforms &camera,bool collar=true,bool down=false) {
    if(!settings.splashes||(size_t)i>=sectorMist.size()||!sectorMist[i].liquid||(!down&&thing->z>sectors[i].floorheight)||
       (thing->flags&(MF_MISSILE|MF_NOBLOCKMAP|MF_FLOAT))||sectors[i].floorpic==skyflatnum)return 0;
    if(collar&&sectorMist[i].thick&&!(thing->flags&MF_SPECIAL)&&std::hypot(x-camera.eye[0],y-camera.eye[1])<1024) {
        float r=units(thing->radius)*0.55f;int tic=leveltime/4;
        uint32_t seed=(uint32_t)(uintptr_t)thing;
        auto color=gooColor(i,seed,x,y,floorZ(&sectors[i]),camera);
        for(int k=0;k<6;++k) {
            float angle=(k+hashUnit(k,tic,seed)*0.5f)*doomPi/3,wobble=r*(0.9f+0.25f*hashUnit(k,tic,seed^3u));
            pixelBlock(particleVertices,camera,x+std::cos(angle)*wobble,y+std::sin(angle)*wobble,floorZ(&sectors[i])+0.2f,2.0f,0.6f,color,true,&color);
        }
    }
    return std::min(8.0f,image.height*0.35f);
}
// The glass mirror's view (glassMirrorActive) for the sprites drawn into it:
// the mirrored eye, and the right of an ordinary camera there. The mirror
// pass's own axes are reflected, which already flips its whole image left
// to right, so sprites are laid out as that unflipped camera sees them, the
// reflected right reversed; otherwise they turn the wrong way in the glass.
struct MirrorView { float eye[2],right[2]; };
// One thing in sector i: its shadows, light, liquid footclip and sprite
// quad. Things the flashlight beam can outline join casters. With mirror,
// also its quad for the glass mirror (mirrorBatches), from the same light:
// seen from the mirrored eye, so its frame shows the side facing the glass,
// and facing the mirrored camera. The player's own sprite gets only that one.
static void addThing(mobj_t *thing,int i,const Uniforms &camera,float fraction,const Flash *beam,std::vector<Caster> &casters,
                     const MirrorView *mirror,const ThingLighting &lit,std::map<int,std::vector<Vertex>> *preview=nullptr) {
    if(P_BossHidden(thing))return;
    // Stationary Spectres fade, with a brief shimmer every few ticks.
    if(thing->type==MT_SHADOWS && P_AdaptiveCloaked(thing) && (leveltime&3))return;
    float bossScale=P_BossActorScale(thing);
    bool self=thing==players[displayplayer].mo&&!director_view_active;
    if(thing->type==MT_BLOOD&&settings.bloodStyle==1&&settings.blood&&settings.bloodSpray)return;
    bool body=self&&!preview&&firstPersonBody(camera);
    if((self&&!mirror&&!body)||thing->sprite<0||thing->sprite>=numsprites) return;
    if(customGunPuff(thing)||liquidProjectileHidden(thing)||quakeRocketImpactHidden(thing))return;
    // QuakeVR replaces the player rocket blast, including voxel replacements.
    // The flying rocket and its gameplay actor remain intact.
    DeathView death={thing->sprite,thing->frame,thing->angle,false,1,0,{}};
    bool directed=!self&&settings.deathDirector&&deathView(*thing,fraction,death);
    if(death.sprite<0||death.sprite>=numsprites)return;
    const auto &sprite=sprites[death.sprite]; int frame=death.frame&FF_FRAMEMASK;
    if(frame>=sprite.numframes) return;
    const auto &sf=sprite.spriteframes[frame];
    auto rotationFrom=[&](const float *eye){return sf.rotate&&!death.fall.active?spriteRotation(units(thing->x)-eye[0],units(thing->y)-eye[1],death.facing):0u;};
    auto flipped=[&](unsigned seen){return (bool)sf.flip[seen]!=death.mirror;};
    unsigned rotation=rotationFrom(camera.eye);
    int lump=firstspritelump+sf.lump[rotation]; Image &image=lumpImage(lump,false);
    float x,y,z;interpolatedPosition(*thing,fraction,x,y,z);
    // A ragdoll is lit, sunk and grounded where its body lies, not where the corpse slid to: thrown
    // across a light's edge or down steps, it was lit as where it died.
    bool dollDown=false;
    if(death.ragdoll) {
        dollDown=ragdollWhere(*death.ragdoll,fraction,x,y,z);
        i=(int)(R_PointInSubsector((fixed_t)(x*FRACUNIT),(fixed_t)(y*FRACUNIT))->sector-sectors);
    }
    // Hit flinches and death jolts (body_motion.cpp): drawn in strips, a hop lifts the body.
    // A directed death scales the jolt by its phase and adds the landing's settle.
    BodyPose pose;bool posed=!self&&!death.fall.active&&(thing->flags&MF_COUNTKILL)&&bodyPose(*thing,fraction,pose);
    if(directed) {
        if(!posed)pose={};
        for(int k=0;k<2;++k){pose.lean[k]*=death.bend;pose.whip[k]*=death.bend;}
        pose.squash*=death.bend;pose.flatten=death.settle;
        posed=posed||death.settle>0;
    }
    if(bossScale!=1)posed=false;
    if(posed)z+=pose.lift;
    bool ragdoll=false;
    float strongest=0;ShadowLight shadowLight{};
    if(!self)addEnemyShadow(*thing,image,lump,flipped(rotation),x,y,z,camera);
    if(!self&&beam&&!(thing->flags&(MF_MISSILE|MF_NOBLOCKMAP|MF_SPECIAL))&&(thing->flags&(MF_SOLID|MF_SHOOTABLE))&&!(death.frame&FF_FULLBRIGHT))
        casters.push_back({thing,&image,lump,(bool)flipped(rotation),x,y,z,std::hypot(x-camera.eye[0],y-camera.eye[1])});
    auto pulse=lit.pulse,beamLight=lit.beam,baked=lit.baked;
    const auto &shadowLights=lit.shadows;
    const auto &statics=lit.statics;
    if(!self&&!preview)for(const auto &light:shadowLights.lights)if(light.strength>0.025f)
        addEnemyShadow(*thing,image,lump,flipped(rotation),x,y,z,camera,&light);
    float light=lighting(&sectors[i],death.frame&FF_FULLBRIGHT); unsigned mode=MODE_SPRITE|(thing->flags&MF_SHADOW?MODE_FUZZ:0);
    // Per-pixel lighting from silhouette normals (flipped with a mirrored frame, below).
    if(settings.detail&&!(death.frame&FF_FULLBRIGHT))mode|=MODE_RELIT;
    // Airborne blood shines like the floor blood (needs the normals of MODE_RELIT).
    if(settings.bloodShine&&Game_ThingRole(thing->type)==GAME_THING_BLOOD&&(mode&MODE_RELIT))mode|=MODE_WET_SPRITE;
    if(settings.glowingEyes&&(thing->flags&MF_COUNTKILL)&&thing->health>0)mode|=MODE_GLOWING_EYES;
    if(!(death.frame&FF_FULLBRIGHT))light=roomLightAt(x,y,&sectors[i],light);
    // MODE_SOFT: effect sprites (shots, puffs, fogs) dither out at floors
    // and ceilings and draw in front of walls within half their width.
    bool soft=settings.softSprites&&((thing->flags&MF_MISSILE)||((thing->flags&MF_NOBLOCKMAP)&&(thing->flags&MF_NOGRAVITY)));
    if(soft)mode|=MODE_SOFT|sectorMode(&sectors[i]);
    if(thing->flags&MF_SPECIAL) {
        // Keep supplies readable; reserve bloom for light-emitting pickups.
        float phase=(float)((uintptr_t)thing%997)*0.37f;
        light=std::max(light,0.5f+0.08f*std::sin(gameSeconds()*3.0f+phase));if(glowingPickup(thing->sprite))mode|=MODE_PICKUP;
    }
    // Emissive WAD frames keep their original white cores and artwork;
    // their light still illuminates surrounding surfaces and other sprites.
    // Detail sprites light themselves per pixel from the light mask, so
    // their tint carries only the baked light. With bake-only lights they
    // shape it by where it comes from (statics).
    // The classic beam lifts toward BEAM_CEILING (lighting.glsl), never past it, as in world.frag.
    if(mode&MODE_RELIT)pulse=baked;
    else for(int c=0;c<3;++c) {pulse[c]+=baked[c];pulse[c]+=beamLight[c]*std::max(0.0f,1.2f-light-pulse[c]);}
    unsigned packedStatics=(mode&MODE_RELIT)?packedStaticDirection(statics):0;
    if(death.frame&FF_FULLBRIGHT) pulse={};
    unsigned tint=death.frame&FF_FULLBRIGHT?0xFFFFFFFFu:packedLampTint(statics,light);
    // MODE_GROUNDED: grounding darkens the feet of things that rest on the floor.
    // Sprites have no sun map, so vSun carries strength and height above floor.
    float lift=units(thing->z-thing->floorz)+(posed?pose.lift:0),grounding=1-lift/32;
    bool grounded=settings.detail&&grounding>0&&!(death.frame&FF_FULLBRIGHT)&&!soft&&Game_ThingRole(thing->type)!=GAME_THING_BLOOD&&
        !(thing->flags&(MF_SHADOW|MF_MISSILE|MF_SPAWNCEILING));
    // The quad for one view: that view's frame, facing along its right.
    auto emit=[&](std::map<int,std::vector<Vertex>> &out,unsigned seen,float rx,float ry,bool collar) {
        if(drawDeathPack(out,*thing,x,y,z,light,pulse,tint))return;
        if(!death.ragdoll&&drawVoxel(out,*thing,death.sprite,death.frame,death.facing,x,y,z,light,baked,packedStatics,tint,camera))return;
        int lump=firstspritelump+sf.lump[seen],spriteKey=-1-lump;
        int bloodTint=thing->type==MT_BLOOD?(thing->flags&MF_TRANSLATION)>>MF_TRANSSHIFT:0;
        Image &sourceImage=bloodTint?bloodSpriteImage(lump,bloodTint,spriteKey):lumpImage(lump,false);
        Image &image=thing->player?playerColourImage(sourceImage,spriteKey,(thing->flags&MF_TRANSLATION)>>MF_TRANSSHIFT,spriteKey):sourceImage;
        float left=-float(image.left)*bossScale,right=left+image.width*bossScale,top=z+image.top*bossScale,bottom=top-image.height*bossScale;
        if((thing->flags&MF_COUNTKILL)&&thing->health>0){
            float floor=floorZ(&sectors[i]),ceiling=ceilZ(&sectors[i]);
            float shift=std::max(0.f,floor-bottom);
            if(sectors[i].ceilingpic!=skyflatnum&&ceiling-floor>=image.height*bossScale)shift=std::min(shift,ceiling-top);
            top+=shift;bottom+=shift;
        }
        float fittedFeet=top-image.top*bossScale;
        if(death.fall.active&&!death.fall.rig) {
            // A fall's drawing set down on the floor, lifted, pressed flat.
            float keep=1-death.fall.flatten;
            top=z+(image.top-death.fall.ground)*keep+death.fall.lift;bottom=z+(image.top-image.height-death.fall.ground)*keep+death.fall.lift;
        }
        float sink=!ragdoll?sinkInLiquid(thing,i,image,x,y,camera,collar):dollDown?sinkInLiquid(thing,i,image,x,y,camera,collar,true):0;top-=sink;bottom-=sink;
        float u0=flipped(seen)?image.width:0,u1=flipped(seen)?0:image.width;
        unsigned m=mode|((mode&MODE_RELIT)&&flipped(seen)?MODE_FLIPPED:0);
        auto &vertices=out[spriteKey];size_t first=vertices.size();
        auto finish=[&](std::vector<Vertex> &batch,size_t from) {
            for(size_t n=from;n<batch.size();++n) {
                batch[n].red=pulse[0];batch[n].green=pulse[1];batch[n].blue=pulse[2];batch[n].statics=packedStatics;
                batch[n].lampTint=tint;
                if(grounded) {batch[n].mode|=MODE_GROUNDED;batch[n].sunU=grounding;batch[n].sunV=batch[n].z-z+lift;}
                if(soft)batch[n].sunU=std::clamp(image.width*0.5f,8.0f,64.0f);
            }
        };
        RagdollCard card;
        if(ragdoll) {
            // A ragdoll: its virtual camera's picture on an upright card (ragdoll.cpp), already mirrored.
            if(ragdollCard(*death.ragdoll,fraction,sink,camera.eye,card)) {
                auto &batch=out[card.key];size_t from=batch.size();unsigned cm=m&~MODE_FLIPPED;
                float l=-card.half,r=card.half,t=card.top,b=card.top-card.size,s=(float)card.size;
                quad(batch,{card.x+rx*l,card.y+ry*l,t,0,0,light,cm},{card.x+rx*r,card.y+ry*r,t,s,0,light,cm},
                     {card.x+rx*r,card.y+ry*r,b,s,s,light,cm},{card.x+rx*l,card.y+ry*l,b,0,s,light,cm});
                finish(batch,from);
                if(collar) {
                    const Image &shadow=images.at(card.key);
                    int shadowLump=-1-card.key; // the shadow renderer resolves images by -1-lump
                    addEnemyShadow(*thing,shadow,shadowLump,false,card.x,card.y,z,camera,nullptr,false,&card);
                    if(strongest>0.025f)addEnemyShadow(*thing,shadow,shadowLump,false,card.x,card.y,z,camera,&shadowLight,false,&card);
                    if(beam&&!(thing->flags&(MF_MISSILE|MF_NOBLOCKMAP|MF_SPECIAL))&&(thing->flags&(MF_SOLID|MF_SHOOTABLE))&&!(death.frame&FF_FULLBRIGHT))
                        casters.push_back({thing,&shadow,shadowLump,false,card.x,card.y,z,std::hypot(card.x-camera.eye[0],card.y-camera.eye[1]),card});
                }
            }
            return;
        }
        if(death.fall.rig)fallQuads(vertices,{0,0,0,0,0,light,m},death.fall,x,y,z-sink,rx,ry,flipped(seen));
        // The flinch strips need the same fitted sprite origin as the plain
        // quad; vanilla patch offsets often extend several rows below z.
        else if(posed)bodyQuads(vertices,pose,{0,0,0,0,0,light,m},x,y,fittedFeet-sink,rx,ry,left,right,image.top,image.height,u0,u1);
        else quad(vertices,{x+rx*left,y+ry*left,top,u0,0,light,m},{x+rx*right,y+ry*right,top,u1,0,light,m},
            {x+rx*right,y+ry*right,bottom,u1,(float)image.height,light,m},{x+rx*left,y+ry*left,bottom,u0,(float)image.height,light,m});
        finish(vertices,first);
    };
    if(body){
        // Only the main view gets a cropped model. Keep the mirror pose intact.
        float bodyLight=roomLightAt(x,y,&sectors[i],lighting(&sectors[i]));
        drawVoxel(batches,*thing,SPR_PLAY,0,death.facing,x,y,z,bodyLight,
                  baked,packedStaticDirection(statics),packedLampTint(statics,bodyLight),camera,true);
    }
    if(!self)emit(preview?*preview:batches,rotation,camera.right[0],camera.right[1],!preview);
    if(mirror)emit(mirrorBatches,rotationFrom(mirror->eye),mirror->right[0],mirror->right[1],false);
}
#ifdef DOOM_TEST_DRIVER
extern "C" void I_TestSpriteFlinchGrounding(){
    auto saved=settings;int time=leveltime;settings.voxelModels=0;settings.splashes=0;
    settings.hitFlinch=1;settings.bodyMotionStrength=1;settings.deathDirector=0;
    settings.blood=settings.bloodSpray=0;
    mobj_t *player=players[displayplayer].mo;int checked=0;
    for(int type:{MT_POSSESSED,MT_SHOTGUY,MT_TROOP,MT_SERGEANT,MT_BRUISER}){
        auto *actor=P_SpawnMobj(player->x,player->y,ONFLOORZ,(mobjtype_t)type);
        int sector=int(actor->subsector->sector-sectors);
        watchBodies();actor->health-=5;watchBodies();leveltime+=3;
        Uniforms view{};view.right[0]=1;view.up[2]=1;
        float x=units(actor->x),y=units(actor->y),floor=floorZ(&sectors[sector]);
        ThingLighting lit{actor,sector,x,y,units(actor->z),false};
        std::vector<Caster> casters;
        for(int angle=0;angle<8;++angle)for(float fraction:{0.f,.5f,1.f}){
            float a=angle*doomPi/4;view.eye[0]=x+128*std::cos(a);view.eye[1]=y+128*std::sin(a);view.eye[2]=floor+48;
            BodyPose pose;if(!bodyPose(*actor,fraction,pose))I_Error("Flinch grounding fixture has no active pose");
            std::map<int,std::vector<Vertex>> output;
            addThing(actor,sector,view,fraction,nullptr,casters,nullptr,lit,&output);
            float bottom=1e30f;size_t count=0;
            for(const auto &batch:output)for(const auto &v:batch.second){bottom=std::min(bottom,v.z);++count;}
            if(!count||bottom<floor-.001f)I_Error("Hit flinch sinks below floor: monster %d rotation %d fraction %.1f bottom %.3f floor %.3f",type,angle,fraction,bottom,floor);
            ++checked;
        }
        P_RemoveMobj(actor);
    }
    leveltime=time;settings=saved;bodyMotionShutdown();
    printf("PASS sprite flinch grounding: %d monster/rotation/interpolation cases stay above dry floor\n",checked);
}
#endif
// The player's own shadow: the player sprite as seen from the strongest
// light above (not the flashlight or the player's own shots), or from
// the sun where the player stands in it.
static void playerShadow(const Uniforms &camera,float fraction) {
    mobj_t *self=players[displayplayer].mo;
    if(!(settings.playerShadow&&camera.effects[2]==0&&self&&self->sprite>=0&&self->sprite<numsprites))return;
    float x,y,z;interpolatedPosition(*self,fraction,x,y,z);
    ShadowLights lights;
    for(unsigned n=0;n<flashes.count;++n) {
        const Flash &f=flashes.lights[n];
        if(fogOnly[n]||lightSources[n]==self||lightKinds[n]==I_RENDER3D_LIGHT_FLASHLIGHT||f.position[2]<=z+8)continue;
        float amount=flashAt(x,y,z+28,f);
        lights.add({f.position[0],f.position[1],f.position[2],amount});
    }
    if(bakeOnlyActive||gridLightActive()) {
        StaticSample statics;
        bakedLightAt(x,y,z+28,self->subsector->sector,&statics);
        staticShadows(statics,z,lights);
    }
    bool found=std::any_of(lights.lights.begin(),lights.lights.end(),[](const auto&light){return light.strength>0.025f;});
    if(!found&&settings.sun&&sunLevel>0&&!contactCells.empty()) {
        int cx=std::clamp((int)std::floor((x-mapOrigin[0])/mapCell),0,mapWidth-1),cy=std::clamp((int)std::floor((y-mapOrigin[1])/mapCell),0,mapHeight-1);
        float visible=contactCells[4*((size_t)cy*mapWidth+cx)+2]/255.0f;
        if(visible>0.5f)lights.add({x+sunAzimuth[0]*766,y+sunAzimuth[1]*766,z+643,0.6f*visible});
    }
    int frame=self->frame&FF_FRAMEMASK;
    if(frame<sprites[self->sprite].numframes)for(const auto &light:lights.lights)if(light.strength>0.025f) {
        const auto &sf=sprites[self->sprite].spriteframes[frame];
        unsigned rotation=sf.rotate?spriteRotation(light.x-x,light.y-y,self->angle):0;
        int lump=firstspritelump+sf.lump[rotation];
        addEnemyShadow(*self,lumpImage(lump,false),lump,sf.flip[rotation],x,y,z,camera,&light,true);
    }
}
// Mount the active sprite patch on the switch face. No sprite copies in
// the PWAD, and no dummy actors for targeting, collisions or kill counts.
static void arenaPortraits(){
    for(int i=0;i<numlines;++i){
        auto &line=lines[i];
        const char *name;
        int type=P_ArenaButton(&line,&name);
        if(type<0)continue;
        const auto &state=states[mobjinfo[type].spawnstate];
        int frame=state.frame&FF_FRAMEMASK;
        if(state.sprite>=numsprites || frame>=sprites[state.sprite].numframes)continue;
        const auto &sf=sprites[state.sprite].spriteframes[frame];
        int portrait=firstspritelump+sf.lump[0];
        auto &pic=lumpImage(portrait,false);
        float dx=units(line.dx),dy=units(line.dy),len=std::hypot(dx,dy);
        if(len<1)continue;
        float x=units(line.v1->x)+dx*.5f,y=units(line.v1->y)+dy*.5f;
        dx/=len;dy/=len;
        auto patch=[&](int lump,float left,float top,float scale,bool flip,unsigned mode){
            auto &im=lumpImage(lump,false);
            auto v=[&](float u,float t){
                float along=left+u*scale;
                return Vertex{x+along*dx+dy*.65f,y+along*dy-dx*.65f,top-t*scale,
                              flip?im.width-u:u,t,1.f,mode};
            };
            quad(batches[-1-lump],v(0,0),v(im.width,0),v(im.width,im.height),v(0,im.height));
        };
        int team=P_ArenaButtonTeam(&line);
        float size=std::min(52.f/pic.width,(team?39.f:48.f)/pic.height);
        patch(portrait,-pic.width*size*.5f,70+size*pic.height,size,sf.flip[0],
              MODE_SPRITE|(type==MT_SHADOWS?MODE_FUZZ:0));
        auto glyph=[](char c){
            char key[9];snprintf(key,sizeof(key),"STCFN%03d",int(c));
            return c==' '?-1:W_CheckNumForName(key);
        };
        auto label=[&](const char *name,float top,float limit){
        float width=0;
        for(auto c=name;*c;c++){
            int lump=glyph(*c);
            width+=lump<0?4:lumpImage(lump,false).width+1;
        }
        float scale=std::min(.82f,limit/width),cursor=-width*scale*.5f;
        for(auto c=name;*c;c++){
            int lump=glyph(*c);
            if(lump>=0)patch(lump,cursor,top,scale,false,MODE_SPRITE);
            cursor+=scale*(lump<0?4:lumpImage(lump,false).width+1);
        }
        };
        label(name,67,58.f);
        if(team){
            int card=W_CheckNumForName(team==ARENA_ALLY?"BKEYA0":"RKEYA0");
            if(card>=0)patch(card,-30,124,.65f,false,MODE_SPRITE);
            label(team==ARENA_ALLY?"ALLY":"ENEMY",123,36.f);
        }
    }
}

void geometry(const Uniforms &camera,float fraction) {
    prepareVoxelModels();
#ifdef DOOM_TEST_DRIVER
    testSolidSkinStage();
    testSolidCraterSections();
#endif
    // Material decoding/palette conversion and first uploads belong to level
    // warm-up, before a rocket starts the time-budgeted preparation path.
    static unsigned craterWarmLevel=~0u;
    if(p_destruction2&&p_breakablewalls&&craterWarmLevel!=r_levelserial){
        craterWarmLevel=r_levelserial;
        int rock=W_CheckNumForName((char*)"DIGROCK"),fallback=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
        for(int material=0;material<D2_MATERIALS;++material)d2Interior(material,fallback);
    }
    const bool spike=M_CheckParm((char*)"-profilespikes")!=0;
    const bool detailed=spike||M_CheckParm((char*)"-profilegeometry")!=0;
    uint64_t mark=detailed?SDL_GetTicksNS():0;
    static std::array<double,10> totals{};static int frames=0;
    std::array<double,10> current{};
    auto timing=[&](int n){if(detailed){auto now=SDL_GetTicksNS();current[n]=(now-mark)/1e6;totals[n]+=current[n];mark=now;}};

    // The hardware renderer bypasses R_StoreWallRange, which normally records
    // automap discovery. Reuse our front-to-back occlusion traversal once a tic.
    static int mappedTic=-1;static unsigned mappedLevel=~0u;
    if(mappedTic!=gametic||mappedLevel!=r_levelserial){
        mappedTic=gametic;mappedLevel=r_levelserial;
        std::vector<char> unused;
        visibleLeaves(camera,unused,unused,true);
    }
    retainSolidAssembly();
    vertexSections.clear();voxelDraws.clear();voxelMirrorDraws.clear();
    for(auto &batch:batches)batch.second.clear();
    for(auto &batch:shadowBatches)batch.second.clear();
    for(auto &batch:mirrorBatches)batch.second.clear();
    surfaceLights.clear();
    std::copy(camera.eye,camera.eye+3,surfaceEye);collectFlashes(fraction,camera);
    timing(0);collectFlatLights();timing(1);
    findReflection(camera);
    if(!(profile.skip&I_RENDER3D_SKIP_REFLECTIONS)&&camera.effects[2]==0){
        if(settings.reflections)toxicReflection(camera);
        extern void retroBloodReflection(const Uniforms &);
        retroBloodReflection(camera);
    }
    teleporterPreviewPrepare(camera);
    skyVertices.clear();
    const auto &skyTop=skyTops(fraction);
    const GeometryView damageView(camera,p_destruction2 && !M_CheckParm((char*)"-nodamagecull"));
    timing(2);
    roomVisibility.leaf.clear();roomVisibility.room.clear();roomVisibility.visible.clear();
    cacheWorld=!M_CheckParm((char*)"-noworldcache")&&!loadingOnThisThread()&&!bakesPending();
    if(!buildSolidScene(fraction)){
        // Keep the full map during resource warmup and secondary passes.
        bool allSides=planGlassCaptures(camera)||teleporterPreview.update;
        const GeometryView worldView(camera,!allSides&&!loadingOnThisThread()&&!bakesPending()&&
                                   !M_CheckParm((char*)"-nogeometrycull"));
        if(!allSides&&!settings.windowGlass&&!teleporterPreview.active&&!loadingOnThisThread()&&
           !bakesPending()&&!p_breakablewalls&&!P_GlobalDigEnabled()&&numnodes>0&&
           !M_CheckParm((char*)"-noroomcull")){
            if(nodeFlatBounds.empty()){
                nodeFlatBounds.resize(numnodes);
                collectFlatBounds(numnodes-1);
            }
            roomVisibility.leaf.assign(numsubsectors,0);
            roomVisibility.room.assign(numsectors,0);
            std::vector<char> unused;
            visibleLeaves(camera,unused,unused,false,true);
        }
        flatGeometry(skyTop,worldView);timing(3);
        prepareMovingDoorSkins();
        auto wallDiag=SDL_GetTicksNS();
        wallGeometry(camera,skyTop,allSides,worldView);
        // Keep one resident prefix per material, never one GPU draw per wall.
        // Bit 63 separates these from the destruction renderer's section ids.
        if(cacheWorld)for(auto &batch:batches)if(batch.second.size()>=48&&!vertexSections.count(&batch.second))
            vertexSections[&batch.second].push_back({(1ULL<<63)|uint32_t(batch.first),0,batch.second.size(),0});
        slidingDoorGeometry(camera);
        outdoorFinishGeometry(camera,skyTop);
        auto digDiag=SDL_GetTicksNS();
        buildDigMesh();
        auto solidDiag=SDL_GetTicksNS();
        buildSolidMapMesh(damageView);
        prepareSolidCraterTiles();
        auto doneDiag=SDL_GetTicksNS();
        if(M_CheckParm((char*)"-profileskins")&&gametic%5==0)printf("DOORGEOM tic %d wall %.3f dig %.3f solid %.3f ms\n",gametic,(digDiag-wallDiag)/1e6,(solidDiag-digDiag)/1e6,(doneDiag-solidDiag)/1e6);
    }
    timing(4);collectSurfaceLights();timing(5);
    buildImpacts(camera);
    if(p_attackarena)arenaPortraits();
    buildD2Fragments(damageView);
    buildGlass(camera);
    timing(6);static std::vector<Caster> casters;casters.clear();
    const Flash *beam=settings.flashlightShadows&&flashlightOn&&camera.effects[2]==0&&flashes.count&&flashes.lights[0].direction[3]>0?&flashes.lights[0]:nullptr;
    uint64_t spritesStart=profileStart();
    // The glass mirror's sprites: every thing on the eye's side of its plane.
    MirrorView mirror;
    if(glassMirrorActive&&camera.effects[2]==0) {
        const float *n=glassMirrorPlane;
        float side=n[0]*camera.eye[0]+n[1]*camera.eye[1]-n[3],along=n[0]*camera.right[0]+n[1]*camera.right[1];
        mirror={{camera.eye[0]-2*side*n[0],camera.eye[1]-2*side*n[1]},{2*along*n[0]-camera.right[0],2*along*n[1]-camera.right[1]}};
    }
    bool mirrored=glassMirrorActive&&camera.effects[2]==0;
    const bool cullActors=!roomVisibility.room.empty()&&!mirrored&&!M_CheckParm((char*)"-noactorcull");
    static std::vector<ThingLighting> lightingJobs;lightingJobs.clear();
    for(int i=0;i<numsectors;++i) for(mobj_t *thing=sectors[i].thinglist;thing;thing=thing->snext) {
        if(thing->adaptive.move && (thing->type==MT_ROCKET || thing->type==MT_CYBORG))
            drawStrikeMarks(thing);
        bool inFront=mirrored&&glassMirrorPlane[0]*units(thing->x)+glassMirrorPlane[1]*units(thing->y)>glassMirrorPlane[3];
        if((thing==players[displayplayer].mo&&!inFront&&!director_view_active&&!firstPersonBody(camera))||thing->sprite<0||thing->sprite>=numsprites||
            (thing->frame&FF_FRAMEMASK)>=sprites[thing->sprite].numframes)continue;
        ThingLighting item{};item.thing=thing;item.sector=i;item.mirrored=inFront;
        interpolatedPosition(*thing,fraction,item.x,item.y,item.z);
        // Ground shadows are clipped to the owner's sector. Keep long flashlight
        // casters and directed deaths whose visible body can leave that sector.
        if(cullActors&&roomVisibility.hidden(i)&&!thing->player&&
           ((thing->info->flags&MF_COUNTKILL)||(thing->flags&MF_CORPSE)||Game_ThingRole(thing->type)==GAME_THING_UNCOUNTED_MONSTER)&&
           !(beam&&(thing->flags&(MF_SOLID|MF_SHOOTABLE)))&&
           !(settings.deathDirector&&thing->health<=0)&&P_BossActorScale(thing)==1){
            auto &frame=sprites[thing->sprite].spriteframes[thing->frame&FF_FRAMEMASK];
            float radius=units(thing->radius);
            for(int r=0;r<(frame.rotate?8:1);++r){
                int lump=frame.lump[r];
                float left=units(spriteoffset[lump]);
                radius=std::max({radius,std::abs(left),std::abs(units(spritewidth[lump])-left)});
            }
            radius=std::max(radius,actorVoxelRadius(thing->sprite,thing->frame))+32.f;
            if(roomVisibility.misses(item.x,item.y,radius,radius))continue;
        }
        lightingJobs.push_back(item);
    }
    auto calculate=[&](int n){lightThing(lightingJobs[n]);};
    if(lightingJobs.size()>=32)frameParallelFor((int)lightingJobs.size(),calculate);
    else for(int n=0;n<(int)lightingJobs.size();++n)calculate(n);
    if(M_CheckParm((char*)"-verifylightthreads"))for(const auto &item:lightingJobs) {
        auto serial=item;lightThing(serial);
        if(serial.pulse!=item.pulse||serial.beam!=item.beam||serial.baked!=item.baked||
            memcmp(&serial.statics,&item.statics,sizeof(StaticSample))||
            memcmp(&serial.shadows,&item.shadows,sizeof(ShadowLights)))
            I_Error((char*)"Parallel sprite lighting differs from serial lighting");
    }
    for(const auto &item:lightingJobs)
        addThing(item.thing,item.sector,camera,fraction,beam,casters,item.mirrored?&mirror:nullptr,item);
    if(teleporterPreview.active&&teleporterPreview.update){
        const auto &remote=teleporterPreview.camera;
        for(const auto &item:lightingJobs){
            float dx=item.x-remote.eye[0],dy=item.y-remote.eye[1];
            if(dx*remote.forward[0]+dy*remote.forward[1]<-128||dx*dx+dy*dy>4096.f*4096.f)continue;
            addThing(item.thing,item.sector,remote,fraction,nullptr,casters,nullptr,item,&teleporterPreview.sprites);
        }
    }
    timing(7);profileAdd(profile.frame.spritesMs,spritesStart);
    std::sort(casters.begin(),casters.end(),[](const Caster &a,const Caster &b){return a.distance<b.distance;});
    for(size_t n=0;n<std::min(size_t(6),casters.size());++n) {
        const Caster &c=casters[n];
        flashlightSilhouette(*c.thing,*c.image,c.lump,c.flip,c.x,c.y,c.z,camera,*beam,c.card.key?&c.card:nullptr);
    }
    playerShadow(camera,fraction);
    timing(8);buildBlood(camera);buildToxicWaste(camera);
    buildHeat(camera);
    buildDust(camera);
    buildEmbers(camera);
    buildOutdoorWind(camera);
    buildRain(camera);
    buildBubbles(camera);secretDissolveParticles(camera);timing(9);
    if(spike) {
        double sum=0;for(double t:current)sum+=t;
        if(sum>8)fprintf(stderr,"Geometry spike tic %d: total %.3f collect %.3f flatlights %.3f visibility %.3f flats %.3f walls %.3f surface %.3f glass %.3f actors %.3f shadows %.3f effects %.3f ms\n",gametic,sum,current[0],current[1],current[2],current[3],current[4],current[5],current[6],current[7],current[8],current[9]);
    }
    if(detailed&&++frames==128) {
        fprintf(stderr,"Geometry ms: collect %.3f flatsources %.3f visibility %.3f flats %.3f walls %.3f surface %.3f glass %.3f actors %.3f shadows %.3f effects %.3f\n",
            totals[0]/frames,totals[1]/frames,totals[2]/frames,totals[3]/frames,totals[4]/frames,totals[5]/frames,totals[6]/frames,totals[7]/frames,totals[8]/frames,totals[9]/frames);
        totals={};frames=0;
    }
}
} // namespace doom3d

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestSlidingDoorSurfaces(int index) {
    using namespace doom3d;
    const auto *d=SD_Description(index);if(!d)return 0;
    const auto &room=sectors[index];int roof=0,tracks=0;float edgeLow=INFINITY,edgeHigh=-INFINITY;std::set<int> materials;
    for(int n=0;n<room.linecount;++n){const auto &line=*room.lines[n];int side=line.frontsector==&room?0:1;
        if(line.sidenum[side]>=0){int tex=sides[line.sidenum[side]].midtexture;if(tex>0)materials.insert(texturetranslation[tex]);}}
    int ceiling=-1-(firstflat+flattranslation[room.ceilingpic]);
    for(const auto &batch:batches)for(size_t n=0;n+2<batch.second.size();n+=3){
        const auto &a=batch.second[n],&b=batch.second[n+1],&c=batch.second[n+2];
        float x=(a.x+b.x+c.x)/3-d->x,y=(a.y+b.y+c.y)/3-d->y,z=(a.z+b.z+c.z)/3;
        float u=x*d->ux+y*d->uy,v=-x*d->uy+y*d->ux;
        if(std::abs(u)>=d->halfWidth-.1f||std::abs(v)>=d->halfDepth-.1f)continue;
        if(batch.first==ceiling){if(std::abs(z-d->top)>.01f)return 0;++roof;}
        if(materials.count(batch.first)&&z>floorZ(&room)+1&&z<d->top-1){++tracks;edgeLow=std::min({edgeLow,a.z,b.z,c.z});edgeHigh=std::max({edgeHigh,a.z,b.z,c.z});}
    }
    printf("Sliding door surfaces: %d fixed roof triangles, %d track edge triangles\n",roof,tracks);
    return roof>0&&tracks>=4&&std::abs(edgeLow-floorZ(&room))<.01f&&std::abs(edgeHigh-d->top)<.01f;
}
#endif
