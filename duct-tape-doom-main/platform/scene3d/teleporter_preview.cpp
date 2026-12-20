#include "internal.h"
#include "teleporter_preview.h"
extern "C" {
#include "p_local.h"
}

namespace doom3d {
TeleporterPreview teleporterPreview;
namespace {
struct Entrance {int line,sector;float x,y,radius;};
std::vector<Entrance> entrances;
int cachedLevel=-1,lastTic=-1;
uint64_t lastUpdate=0;
float destination[4]={};
// Bounds include the outer pixel rim, not only the destination picture.
constexpr float rimExtent=(1.f+3*.045f)*1.025f;
bool bounds(const Entrance &entry,float &centre,float &height){
    float bottom=units(sectors[entry.sector].floorheight)+2;
    float top=std::min(units(sectors[entry.sector].floorheight)+80,units(sectors[entry.sector].ceilingheight)-2);
    centre=(bottom+top)*.5f;height=(top-bottom)/rimExtent;
    return height>=32;
}

void findEntrances(){
    entrances.clear();
    for(int n=0;n<numlines;++n){
        const auto &line=lines[n];
        // 125/126 are monster-only; an already-used 39 is no longer active.
        if(line.special!=39&&line.special!=97)continue;
        sector_t *pad=line.backsector?line.backsector:line.frontsector;
        if(!pad)continue;
        int sector=int(pad-sectors);
        float lowX=1e9f,lowY=1e9f,highX=-1e9f,highY=-1e9f;
        for(int i=0;i<pad->linecount;++i)for(const auto *v:{pad->lines[i]->v1,pad->lines[i]->v2}){
            float x=units(v->x),y=units(v->y);
            lowX=std::min(lowX,x);lowY=std::min(lowY,y);highX=std::max(highX,x);highY=std::max(highY,y);
        }
        float x=(lowX+highX)*.5f,y=(lowY+highY)*.5f,radius=36;
        // Small pads use their centre. A teleport line across a large room
        // uses the entry itself rather than placing a portal across the map.
        if(highX-lowX>192||highY-lowY>192||R_PointInSubsector(int(x*FRACUNIT),int(y*FRACUNIT))->sector!=pad){
            x=units(line.v1->x)/2+units(line.v2->x)/2;
            y=units(line.v1->y)/2+units(line.v2->y)/2;
            float length=std::hypot(units(line.dx),units(line.dy));
            if(length>0){x-=units(line.dy)/length*12;y+=units(line.dx)/length*12;}
            radius=std::clamp(length*.35f,20.f,40.f);
        }else radius=std::clamp(std::min(highX-lowX,highY-lowY)*.42f,16.f,40.f);
        entrances.push_back({n,sector,x,y,radius});
    }
}
Vertex vertex(float x,float y,float z,float u,float v,float alpha=1){return {x,y,z,u,v,alpha,0};}
}

// A reproducible preview viewpoint for hidden screenshots and the native test.
void teleporterPreviewTestCamera(Uniforms &camera){
    if(cachedLevel!=r_levelserial){findEntrances();cachedLevel=r_levelserial;lastUpdate=0;}
    for(const auto &entry:entrances){
        if(!P_TeleportDestination(&lines[entry.line]))continue;
        float length=std::hypot(units(lines[entry.line].dx),units(lines[entry.line].dy));if(length<1)continue;
        float nx=units(lines[entry.line].dy)/length,ny=-units(lines[entry.line].dx)/length;
        for(int side:{1,-1})for(float distance:{112.f,80.f,56.f}){
            float x=entry.x+nx*distance*side,y=entry.y+ny*distance*side;
            auto *sector=R_PointInSubsector(int(x*FRACUNIT),int(y*FRACUNIT))->sector;
            float z=units(sector->floorheight)+41;
            WallHit hit;float dx=entry.x-x,dy=entry.y-y,dz=units(sectors[entry.sector].floorheight)+58-z;
            float d=std::sqrt(dx*dx+dy*dy+dz*dz);
            if(firstSolidWall(x,y,z,dx/d,dy/d,dz/d,d-2,hit))continue;
            camera.eye[0]=x;camera.eye[1]=y;camera.eye[2]=z;
            camera.forward[0]=-nx*side;camera.forward[1]=-ny*side;camera.forward[2]=0;
            camera.right[0]=camera.forward[1];camera.right[1]=-camera.forward[0];camera.right[2]=0;
            camera.up[0]=camera.up[1]=0;camera.up[2]=1;
            return;
        }
    }
}

void teleporterPreviewReset(){
    teleporterPreview={};entrances.clear();cachedLevel=lastTic=-1;lastUpdate=0;
}
void teleporterPreviewPrepare(const Uniforms &eye){
    auto &p=teleporterPreview;
    p.active=p.update=false;p.surface.clear();p.rim.clear();
    if(!settings.teleporterPreviews||!worldPending||gamestate!=GS_LEVEL||!players[displayplayer].mo){
        p.sprites.clear();p.voxels.clear();lastUpdate=0;return;
    }
    if(cachedLevel!=r_levelserial){findEntrances();cachedLevel=r_levelserial;lastUpdate=0;p.line=-1;}
    const Entrance *chosen=nullptr;mobj_t *exit=nullptr;
    float best=320.f*320.f;
    for(const auto &entry:entrances){
        const auto &line=lines[entry.line];if(line.special!=39&&line.special!=97)continue;
        float z,height;if(!bounds(entry,z,height))continue;
        float dx=entry.x-eye.eye[0],dy=entry.y-eye.eye[1],dz=z-eye.eye[2];
        float d2=dx*dx+dy*dy+dz*dz;
        if(d2>=best||d2<4)continue;
        float distance=std::sqrt(d2),forward=dx*eye.forward[0]+dy*eye.forward[1]+dz*eye.forward[2];
        if(forward<0||forward/distance<.25f)continue;
        if(std::abs(dx*eye.right[0]+dy*eye.right[1]+dz*eye.right[2])*eye.projection[0]>forward+entry.radius)continue;
        if(std::abs(dx*eye.up[0]+dy*eye.up[1]+dz*eye.up[2])*eye.projection[1]>forward+58)continue;
        WallHit hit;
        if(firstSolidWall(eye.eye[0],eye.eye[1],eye.eye[2],dx/distance,dy/distance,dz/distance,distance-2,hit))continue;
        mobj_t *target=P_TeleportDestination(&line);if(!target)continue;
        best=d2;chosen=&entry;exit=target;
    }
    if(!chosen){p.sprites.clear();p.voxels.clear();lastUpdate=0;p.line=-1;return;}
    float height,centre;if(!bounds(*chosen,centre,height))return;
    float half=std::min(chosen->radius,height*.38f);
    float rx=eye.eye[1]-chosen->y,ry=chosen->x-eye.eye[0],length=std::hypot(rx,ry);
    if(length<.1f)return;rx/=length;ry/=length;
    float fade=std::clamp((320-std::sqrt(best))/64.f,0.f,1.f);
    // Keep the destination picture unchanged; only the surrounding energy
    // uses square pixels instead of smooth, alpha-feathered bands.
    for(int i=0;i<64;++i){
        float a=2*doomPi*i/64,b=2*doomPi*(i+1)/64;
        auto picturePoint=[&](float angle){return vertex(chosen->x+rx*std::cos(angle)*half,
            chosen->y+ry*std::cos(angle)*half,centre+std::sin(angle)*height*.5f,
            .5f+std::cos(angle)*.5f,.5f-std::sin(angle)*.5f,fade);};
        p.surface.insert(p.surface.end(),{vertex(chosen->x,chosen->y,centre,.5f,.5f,fade),picturePoint(b),picturePoint(a)});
    }
    constexpr float pixel=2.f;
    float time=std::floor(gameSeconds()*10)*.1f,vertical=height*.5f;
    int columns=int(std::ceil(half*rimExtent/pixel)),rows=int(std::ceil(vertical*rimExtent/pixel));
    auto point=[&](float x,float z,float alpha){
        return vertex(chosen->x+rx*x,chosen->y+ry*x,centre+z,.5f+x/(2*half),.5f-z/height,alpha);
    };
    for(int y=-rows;y<rows;++y)for(int x=-columns;x<columns;++x){
        float cx=(x+.5f)*pixel,cz=(y+.5f)*pixel;
        // Keep every corner inside the existing height/ceiling envelope.
        if(std::hypot((std::abs(cx)+pixel*.5f)/half,(std::abs(cz)+pixel*.5f)/vertical)>rimExtent)continue;
        float radius=std::hypot(cx/half,cz/vertical);
        if(radius<=1.f)continue;
        float flicker=std::sin(x*1.7f+y*2.3f-time*6);
        float alpha=fade*(radius<1.055f?.95f:radius<1.105f?.6f:.3f);
        Vertex a=point(x*pixel,y*pixel,alpha),b=point((x+1)*pixel,y*pixel,alpha),
            c=point((x+1)*pixel,(y+1)*pixel,alpha),d=point(x*pixel,(y+1)*pixel,alpha);
        for(auto *v:{&a,&b,&c,&d}){
            v->red=flicker>.5f?.55f:.1f;v->green=flicker>.5f?1.f:.72f;v->blue=flicker>.5f?.22f:.03f;
        }
        p.rim.insert(p.rim.end(),{a,c,b,a,d,c});
    }
    // A small fixed population of drifting pixel motes. Derive their paths
    // from simulation time so rewinding also reverses the effect, without
    // consuming gameplay randomness or creating persistent particle actors.
    float motion=gameSeconds();
    float low=units(sectors[chosen->sector].floorheight)+2;
    float high=std::min(units(sectors[chosen->sector].floorheight)+80,units(sectors[chosen->sector].ceilingheight)-2);
    for(int i=0;i<28;++i){
        float phase=i*2.39996323f;
        float angle=phase+motion*(i%2?.24f:-.19f);
        float drift=std::sin(motion*.8f+phase);
        float x=std::cos(angle)*(half+5+(i%5)*1.5f)+drift;
        float size=.45f+(i%3)*.2f;
        float z=std::sin(angle)*vertical*1.07f+.6f*std::sin(motion*1.6f+phase);
        z=std::clamp(z,low-centre+size,high-centre-size);
        float shimmer=.5f+.5f*std::sin(motion*2+phase);
        float alpha=fade*(.35f+.5f*shimmer);
        Vertex a=point(x-size,z-size,alpha),b=point(x+size,z-size,alpha),
            c=point(x+size,z+size,alpha),d=point(x-size,z+size,alpha);
        for(auto *v:{&a,&b,&c,&d}){v->red=.25f+.4f*shimmer;v->green=1;v->blue=.06f+.12f*shimmer;}
        p.rim.insert(p.rim.end(),{a,c,b,a,d,c});
    }
    float yaw=float(double(exit->angle)*(2.0*doomPi/4294967296.0));
    float at[4]={units(exit->x),units(exit->y),units(exit->subsector->sector->floorheight)+units(players[displayplayer].viewheight),yaw};
    uint64_t now=SDL_GetTicksNS();
    bool changed=p.line!=chosen->line||p.level!=r_levelserial||std::memcmp(at,destination,sizeof(at))!=0;
    p.active=true;p.update=changed||!lastUpdate||now<lastUpdate||now-lastUpdate>=66666667ULL||gametic<lastTic;
    p.line=chosen->line;p.level=r_levelserial;lastTic=gametic;
    if(p.update){
        p.camera=eye;std::copy(at,at+3,p.camera.eye);p.camera.eye[3]=eye.eye[3];
        float vertical=std::clamp(eye.forward[2],-.95f,.95f),flat=std::sqrt(1-vertical*vertical);
        p.camera.forward[0]=std::cos(yaw)*flat;p.camera.forward[1]=std::sin(yaw)*flat;p.camera.forward[2]=vertical;
        p.camera.right[0]=std::sin(yaw);p.camera.right[1]=-std::cos(yaw);p.camera.right[2]=0;
        p.camera.up[0]=-std::cos(yaw)*vertical;p.camera.up[1]=-std::sin(yaw)*vertical;p.camera.up[2]=flat;
        p.camera.projection[0]=1.25f;p.camera.projection[1]=1.25f*(2*half/height);p.camera.projection[2]=1;
        std::fill(p.camera.water,p.camera.water+4,0.f);
        p.sprites.clear();p.voxels.clear();std::copy(at,at+4,destination);lastUpdate=now;
    }
}
}

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestTeleporterPreview(void){
    using namespace doom3d;
    if(!worldPending||gamestate!=GS_LEVEL||!players[displayplayer].mo)return 0;
    auto fail=[](const char *why){fprintf(stderr,"Teleporter check: %s\n",why);return -1;};
    const auto *initial=players[displayplayer].mo;
    fixed_t originalX=initial->x,originalY=initial->y,originalZ=initial->z;angle_t originalAngle=initial->angle;
    Uniforms eye{};eye.projection[0]=1;eye.projection[1]=1;eye.projection[2]=1;eye.projection[3]=32768;
    settings.teleporterPreviews=1;teleporterPreviewReset();teleporterPreviewTestCamera(eye);teleporterPreviewPrepare(eye);
    auto &p=teleporterPreview;
    if(!p.active||!p.update||p.surface.size()!=192||p.rim.empty())return fail("no nearby preview");
    auto entrance=std::find_if(entrances.begin(),entrances.end(),[&](const Entrance &e){return e.line==p.line;});
    if(entrance==entrances.end())return fail("missing entrance bounds");
    float floor=units(sectors[entrance->sector].floorheight),ceiling=units(sectors[entrance->sector].ceilingheight);
    for(const auto *vertices:{&p.surface,&p.rim})for(const auto &v:*vertices)
        if(v.z<floor+1.99f||v.z>floor+80.01f||v.z>ceiling-1.99f)return fail("portal or rim exceeds height bounds");
    int line=p.line;mobj_t *destination=P_TeleportDestination(&lines[line]);if(!destination)return fail("missing destination");
    if(std::abs(p.camera.eye[0]-units(destination->x))>.001f||std::abs(p.camera.eye[1]-units(destination->y))>.001f)return fail("destination position");
    float yaw=float(double(destination->angle)*(2.0*doomPi/4294967296.0));
    if(std::abs(p.camera.forward[0]-std::cos(yaw))>.001f||std::abs(p.camera.forward[1]-std::sin(yaw))>.001f)return fail("arrival facing");
    if(std::abs(p.camera.eye[2]-units(destination->subsector->sector->floorheight+players[displayplayer].viewheight))>.001f)return fail("arrival eye height");
    teleporterPreviewPrepare(eye);if(p.update)return fail("capture rate limit");
    // Destination walls must exist even when they face away from the real
    // player's camera and glass probes are disabled. Sample physical wall
    // rays and require the matching rendered wall faces in the capture mesh.
    settings.windowGlass=0;lastUpdate=0;geometry(eye,1.f);
    if(!p.active||!p.update)return fail("capture geometry fixture");
    int testedWalls=0;
    for(int ray=-4;ray<=4;++ray){
        float angle=yaw+ray*.15f;WallHit hit;
        if(!firstSolidWall(p.camera.eye[0],p.camera.eye[1],p.camera.eye[2],std::cos(angle),std::sin(angle),0,2048,hit))continue;
        unsigned seed=unsigned(hit.line)*8u+unsigned(hit.side)*4u+unsigned(hit.section)+1u;
        bool rendered=false;
        for(const auto &batch:batches)for(const auto &v:batch.second)if(!(v.mode&MODE_SPRITE)&&v.statics==seed){rendered=true;break;}
        if(!rendered)return fail("destination wall missing from render geometry");
        ++testedWalls;
    }
    if(!testedWalls)return fail("no destination occlusion rays tested");

    auto far=eye;far.eye[0]=far.eye[1]=1000000;teleporterPreviewPrepare(far);if(p.active||!p.surface.empty())return fail("distance gate");
    teleporterPreviewPrepare(eye);if(!p.active||!p.update)return fail("return to nearby gate");
    settings.teleporterPreviews=0;teleporterPreviewPrepare(eye);if(p.active||!p.sprites.empty()||!p.voxels.empty())return fail("disabled preview");
    settings.teleporterPreviews=1;
    teleporterPreviewReset();if(p.active||!p.sprites.empty()||!p.voxels.empty())return fail("level reset");
    teleporterPreviewPrepare(eye);if(!p.active||!p.update)return fail("preview after level reset");
    line_t missing=lines[line];missing.tag=-32768;if(P_TeleportDestination(&missing))return fail("unmatched tag produced an exit");
    short originalSpecial=lines[line].special;lines[line].special=0;
    teleporterPreviewPrepare(eye);if(p.active&&p.line==line)return fail("used one-shot trigger still previewed");
    lines[line].special=originalSpecial;
    // Crossing must agree with the shared lookup and preview, without doing
    // any teleport/fog/gameplay work while the preview itself is built.
    auto *player=players[displayplayer].mo;
    if(player->x!=originalX||player->y!=originalY||player->z!=originalZ||player->angle!=originalAngle)return fail("preview moved the player");
    if(!EV_Teleport(&lines[line],0,player))return fail("actual teleport failed");
    if(player->x!=destination->x||player->y!=destination->y||player->angle!=destination->angle)return fail("preview differs from real arrival");
    fprintf(stderr,"PASS teleporter preview: destination wall occlusion, bounded rim, facing, eye height, rate limit, distance, toggle and real teleport\n");
    return 1;
}
#endif
