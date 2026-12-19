#include "internal.h"
#include "secret_dissolve.h"
extern "C" {
#include "doomdata.h"
#include "m_swap.h"
#ifdef DOOM_TEST_DRIVER
#include "p_spec.h"
#endif
}

namespace doom3d {
namespace {
unsigned serial=~0u;
std::vector<unsigned char> eligible;
bool ordinaryWall(int texture){
    if(texture<=0)return false;
    char name[9];R_TextureName(texture,name);
    return !strstr(name,"DOOR")&&!strstr(name,"EXIT")&&strncmp(name,"SW",2)!=0;
}
bool smallConnector(int sector){
    const auto &s=sectors[sector];float lowX=1e9f,lowY=1e9f,highX=-1e9f,highY=-1e9f;int links=0;
    for(int n=0;n<s.linecount;++n){const auto *l=s.lines[n];
        if(l->frontsector&&l->backsector&&l->frontsector!=l->backsector)++links;
        for(const auto *v:{l->v1,l->v2}){float x=units(v->x),y=units(v->y);lowX=std::min(lowX,x);lowY=std::min(lowY,y);highX=std::max(highX,x);highY=std::max(highY,y);}
    }
    return links<=2&&highX-lowX<=128&&highY-lowY<=128;
}
}
void secretDissolvePrepare(){
    if(serial==r_levelserial)return;
    serial=r_levelserial;eligible.assign(numsectors,0);
    char map[9];if(gamemode==commercial)snprintf(map,sizeof(map),"MAP%02d",gamemap);else snprintf(map,sizeof(map),"E%dM%d",gameepisode,gamemap);
    int marker=W_CheckNumForName(map);if(marker<0)return;
    int lump=marker+ML_SECTORS;
    if(lump>=numlumps||W_LumpLength(lump)!=numsectors*int(sizeof(mapsector_t)))return;
    // Read the original secret flags, which remain valid after discovering a
    // secret, restoring a save, or rewinding. Never inspect undiscovered flags
    // to show hints: a closed secret wall keeps its ordinary appearance.
    const auto *original=(const mapsector_t*)W_CacheLumpNum(lump,PU_CACHE);
    std::vector<unsigned char> secret(numsectors,0);
    for(int i=0;i<numsectors;++i)secret[i]=SHORT(original[i].special)==9;
    for(int i=0;i<numsectors;++i){
        const auto *door=SD_Description(i);if(!door)continue;
        if(SHORT(original[i].ceilingheight)>SHORT(original[i].floorheight))continue;
        bool manual=false,excluded=false,leadsToSecret=secret[i]!=0;
        const auto &room=sectors[i];
        for(int n=0;n<room.linecount;++n){const auto &line=*room.lines[n];
            if(line.backsector==&room&&line.special){
                if(line.special==1||line.special==31||line.special==117||line.special==118)manual=true;
                else excluded=true;
            }
            const auto *other=line.frontsector==&room?line.backsector:line.frontsector;
            if(!other||other==&room)continue;int adjacent=int(other-sectors);
            if(secret[adjacent])leadsToSecret=true;
            else if(smallConnector(adjacent))for(int k=0;k<other->linecount;++k){const auto &link=*other->lines[k];
                const auto *beyond=link.frontsector==other?link.backsector:link.frontsector;
                if(beyond&&beyond!=&room&&secret[beyond-sectors])leadsToSecret=true;
            }
        }
        // A concealed entrance can have ordinary door artwork on its inside.
        // Require a disguised face, not two; retain the map-secret evidence,
        // unkeyed activation and explicit exit/switch-art exclusions.
        bool concealed=false;
        for(int face=0;face<2;++face){const auto &line=lines[door->face[face]];
            int texture=sides[line.sidenum[door->side[face]]].toptexture;
            concealed|=ordinaryWall(texture);
            char name[9];R_TextureName(texture,name);
            if(texture<=0||strstr(name,"EXIT")||strncmp(name,"SW",2)==0)excluded=true;
        }
        if(room.tag)for(int n=0;n<numlines;++n)if(lines[n].tag==room.tag&&lines[n].special){excluded=true;break;}
        eligible[i]=manual&&!excluded&&concealed&&leadsToSecret;
    }
}
bool secretDissolveDoor(int sector){
    if(!settings.secretDissolve||netgame||demoplayback||demorecording)return false;
    secretDissolvePrepare();return sector>=0&&sector<int(eligible.size())&&eligible[sector];
}
// Hidden render-check fixture; ordinary play never changes door heights here.
void secretDissolveTestCamera(Uniforms &camera){
    if(!M_CheckParm((char*)"-rendercheck"))return;
    secretDissolvePrepare();settings.secretDissolve=1;
    for(int s=0;s<numsectors;++s)if(eligible[s]){
        const auto *d=SD_Description(s);float bottom=units(sectors[s].floorheight),mid=(bottom+d->openHeight)*.5f;
        sectors[s].ceilingheight=int(mid*FRACUNIT);oldHeights[s][1]=mid;
        for(int face=0;face<2;++face){const auto &line=lines[d->face[face]];int side=d->side[face];
            Point a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)},b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
            float length=std::hypot(b.x-a.x,b.y-a.y),nx=(b.y-a.y)/length,ny=-(b.x-a.x)/length;
            for(float distance:{112.f,80.f,56.f,40.f}){
                float x=(a.x+b.x)*.5f+nx*distance,y=(a.y+b.y)*.5f+ny*distance;
                const auto *room=R_PointInSubsector(int(x*FRACUNIT),int(y*FRACUNIT))->sector;
                if(room!=sides[line.sidenum[side]].sector)continue;
                float z=units(room->floorheight)+41,target=(bottom+d->top)*.5f;
                float dz=target-z,reach=std::hypot(distance,dz);WallHit hit;
                if(firstSolidWall(x,y,z,-nx*distance/reach,-ny*distance/reach,dz/reach,reach-2,hit))continue;
                camera.eye[0]=x;camera.eye[1]=y;camera.eye[2]=z;
                float pitch=std::atan2(dz,distance),flat=std::cos(pitch),up=std::sin(pitch);
                camera.forward[0]=-nx*flat;camera.forward[1]=-ny*flat;camera.forward[2]=up;
                camera.right[0]=-ny;camera.right[1]=nx;camera.right[2]=0;
                camera.up[0]=nx*up;camera.up[1]=ny*up;camera.up[2]=flat;
                return;
            }
        }
    }
    I_Error((char*)"Secret dissolve screenshot: no recognised secret door");
}
// The complete original wall fractures into independent pieces. Native door
// progress supplies the clock, but no rising/sideways panel silhouette remains.
void secretDissolveParticles(const Uniforms &camera){
    if(!settings.secretDissolve)return;
    int emitted=0;
    for(int sector=0;sector<numsectors;++sector){
        if(!secretDissolveDoor(sector))continue;const auto *door=SD_Description(sector);
        float floor=floorZ(&sectors[sector]),extent=door->openHeight-floor;
        float progress=std::clamp((sectorHeight(&sectors[sector],true)-floor)/std::max(1.f,extent),0.f,1.f);
        for(int face=0;face<2;++face){
            const auto &line=lines[door->face[face]];int side=door->side[face];const auto &art=sides[line.sidenum[side]];
            Point a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)},b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
            int texture=art.toptexture;if(texture<=0)continue;int key=texturetranslation[texture];wallImage(key);
            auto &out=batches[key];float length=std::hypot(b.x-a.x,b.y-a.y),tx=(b.x-a.x)/length,ty=(b.y-a.y)/length,nx=ty,ny=-tx;
            float bottom=std::max(floor,floorZ(art.sector)),roof=ceilZ(art.sector),top=std::min(door->top,roof);
            float anchor=((line.flags&ML_DONTPEGTOP)?roof:floor+units(textureheight[texture]))+units(art.rowoffset),offset=units(art.textureoffset);
            float light=lighting(art.sector);unsigned mode=sectorMode(art.sector);
            auto vertex=[&](float u,float z){
                Vertex v={a.x+tx*u,a.y+ty*u,z,offset+u,anchor-z,light,mode};
                bakeWallCoordinates(line,side,u,v,true);v.statics=unsigned(&line-lines)*8u+unsigned(side)*4u+2u;return v;
            };
            // Fixed lintel above the actual aperture, never a moving door strip.
            if(roof>top)quad(out,vertex(0,roof),vertex(length,roof),vertex(length,top),vertex(0,top));
            if(top<=bottom||progress>=.9999f)continue;
            if(progress<=.0001f){quad(out,vertex(0,top),vertex(length,top),vertex(length,bottom),vertex(0,bottom));continue;}
            int limit=std::hypot(door->x-camera.eye[0],door->y-camera.eye[1])<1024?32:8;
            int columns=std::clamp(int(std::ceil(length/9)),1,limit),rows=std::clamp(int(std::ceil((top-bottom)/9)),1,std::min(limit,24));
            for(int row=0;row<rows;++row)for(int col=0;col<columns;++col){
                int index=row*columns+col;unsigned seed=unsigned(sector)*7919u+unsigned(face)*337u;
                float u0=length*col/columns,u1=length*(col+1)/columns,z0=bottom+(top-bottom)*row/rows,z1=bottom+(top-bottom)*(row+1)/rows;
                float u=(u0+u1)*.5f,z=(z0+z1)*.5f;
                float radial=std::min(1.f,std::hypot(2*u/length-1,2*(z-bottom)/(top-bottom)-1));
                float start=.025f+.32f*radial+.14f*hashUnit(index,0,seed);
                float age=std::clamp((progress-start)/(.98f-start),0.f,1.f);if(age>=.995f)continue;
                float shrink=1-age*age;
                float push=age*(16+32*hashUnit(index,1,seed)),scatter=(u-length*.5f)*age*.35f;
                float cx=a.x+tx*(u+scatter)+nx*push,cy=a.y+ty*(u+scatter)+ny*push,cz=z+age*(8+20*hashUnit(index,2,seed))-age*age*28;
                float spin=age*(hashUnit(index,3,seed)-.5f)*6,pitch=age*(hashUnit(index,4,seed)-.5f)*5;
                auto point=[&](float x,float y,float depth){
                    float rx=(x*std::cos(spin)-y*std::sin(spin))*shrink,ry=(x*std::sin(spin)+y*std::cos(spin))*shrink;
                    float vertical=ry*std::cos(pitch)-depth*std::sin(pitch),normal=ry*std::sin(pitch)+depth*std::cos(pitch);
                    auto v=vertex(u+x,z+y);v.x=cx+tx*rx+nx*normal;v.y=cy+ty*rx+ny*normal;v.z=cz+vertical;return v;
                };
                float hw=(u1-u0)*.5f,hh=(z1-z0)*.5f,depth=age>.001f?.9f*shrink:0;
                Vertex front[4]={point(-hw,hh,depth),point(hw,hh,depth),point(hw,-hh,depth),point(-hw,-hh,depth)};
                quad(out,front[0],front[1],front[2],front[3]);
                if(age>.001f){Vertex back[4]={point(-hw,hh,-depth),point(hw,hh,-depth),point(hw,-hh,-depth),point(-hw,-hh,-depth)};
                    quad(out,back[3],back[2],back[1],back[0]);
                    for(int edge=0;edge<4;++edge){int next=(edge+1)%4;quad(out,front[edge],back[edge],back[next],front[next]);}
                }
                if(age>.02f&&age<.95f&&emitted<384&&std::hypot(cx-camera.eye[0],cy-camera.eye[1])<768){
                    float size=(.4f+hashUnit(index,5,seed))*(1-age);
                    Vertex spark={cx+nx*2,cy+ny*2,cz,0,0,(1-age)*.9f,0,.4f,.8f,1};
                    auto p=[&](float x,float y){auto v=spark;v.x+=camera.right[0]*x;v.y+=camera.right[1]*x;v.z+=y;return v;};
                    quad(particleVertices,p(-size,size),p(size,size),p(size,-size),p(-size,-size));++emitted;
                }
            }
        }
    }
}

}

#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestSecretSaved(void){
    using namespace doom3d;
    if(gamestate!=GS_LEVEL||!worldPending)return 0;
    int sector=atoi(getenv("DOOM_TEST_SECRET_SAVED"));
    auto fail=[](const char *why){fprintf(stderr,"Saved secret check: %s\n",why);return -1;};
    if(gameepisode!=1||gamemap!=2||(sector!=116&&sector!=140))return fail("wrong saved fixture");
    if(settings.secretDissolve)return fail("must default off");
    settings.secretDissolve=1;secretDissolvePrepare();
    if(!secretDissolveDoor(sector))return fail("concealed entrance with interior door artwork missed");
    const auto *d=SD_Description(sector);auto &room=sectors[sector];
    if(std::hypot(units(players[0].mo->x)-d->x,units(players[0].mo->y)-d->y)>128)return fail("save not facing expected door");
    line_t *trigger=nullptr;
    for(int n=0;n<room.linecount;++n)if(room.lines[n]->backsector==&room&&room.lines[n]->special==1){trigger=room.lines[n];break;}
    if(!trigger)return fail("manual trigger missing");
    EV_VerticalDoor(trigger,players[0].mo);
    if(!room.specialdata)return fail("use did not open door");
    float halfway=(units(room.floorheight)+d->openHeight)*.5f;
    for(int n=0;n<256&&units(room.ceilingheight)<halfway;++n)T_VerticalDoor((vldoor_t*)room.specialdata);
    oldHeights[sector][1]=units(room.ceilingheight);
    Uniforms eye{};eye.eye[0]=units(players[0].mo->x);eye.eye[1]=units(players[0].mo->y);eye.eye[2]=units(players[0].viewz);eye.right[0]=1;
    auto savedGeometry=std::move(batches);batches.clear();particleVertices.clear();
    secretDissolveParticles(eye);
    if(particleVertices.empty()||batches.empty())return fail("opened saved door has no breakup");
    batches=std::move(savedGeometry);particleVertices.clear();
    // Discovering the secret must not remove its breakup classification.
    int special=room.special;room.special=0;serial=~0u;
    bool retained=secretDissolveDoor(sector);room.special=special;
    if(!retained)return fail("discovered secret lost classification");
    fprintf(stderr,"PASS saved secret: sector %d, real manual activation, concealed/interior artwork, moving fragments and discovery persistence\n",sector);
    return 1;
}
extern "C" int I_TestSecretDissolve(void){
    using namespace doom3d;
    if(gamestate!=GS_LEVEL||!worldPending)return 0;
    auto fail=[](const char *why){fprintf(stderr,"Secret dissolve check: %s\n",why);return -1;};
    if(settings.secretDissolve)return fail("must default off");
    secretDissolvePrepare();int chosen=-1,count=0;
    for(int s=0;s<numsectors;++s)if(eligible[s]){chosen=s;++count;if(secretDissolveDoor(s))return fail("off option changed a door");}
    if(chosen<0)return fail("no recognised secret door");
    if(gameepisode==1&&gamemap==2){
        if(!eligible[116]||!eligible[140])return fail("E1M2 concealed entrances with interior DOOR1 artwork missed");
        for(int s:{26,55,78,99})if(eligible[s])return fail("ordinary, exit or keyed door included");
        // Both normal door faces must still fail the concealment requirement.
        auto *d=SD_Description(116);auto &art=sides[lines[d->face[0]].sidenum[d->side[0]]];
        auto *opposite=&sides[lines[d->face[1]].sidenum[d->side[1]]];
        int a=art.toptexture,b=opposite->toptexture,doorArt=R_TextureNumForName((char*)"DOOR1");
        art.toptexture=opposite->toptexture=doorArt;serial=~0u;secretDissolvePrepare();
        bool wrong=eligible[116]!=0;art.toptexture=a;opposite->toptexture=b;serial=~0u;secretDissolvePrepare();
        if(wrong)return fail("two obvious door faces accepted");
    }
    settings.secretDissolve=1;if(!secretDissolveDoor(chosen))return fail("enable option");
    for(int i=0;i<numlines;++i)if(lines[i].backsector&&(lines[i].special==26||lines[i].special==27||lines[i].special==28||lines[i].special==32||lines[i].special==33||lines[i].special==34))
        if(secretDissolveDoor(int(lines[i].backsector-sectors)))return fail("keyed door classified as secret");
    const auto *door=SD_Description(chosen);auto &room=sectors[chosen];auto original=room.ceilingheight;
    float previous=oldHeights[chosen][1];room.ceilingheight=int((units(room.floorheight)+door->openHeight)*.5f*FRACUNIT);oldHeights[chosen][1]=units(room.ceilingheight);
    Uniforms eye{};eye.eye[0]=door->x-door->uy*(door->halfDepth+80);eye.eye[1]=door->y+door->ux*(door->halfDepth+80);eye.eye[2]=units(room.floorheight)+41;eye.right[0]=1;
    auto savedGeometry=std::move(batches);batches.clear();
    particleVertices.clear();secretDissolveParticles(eye);auto first=particleVertices;auto firstGeometry=batches;
    bool above=false,below=false;
    for(const auto &batch:batches)for(const auto &v:batch.second){above|=v.z>units(room.ceilingheight)+8;below|=v.z<units(room.ceilingheight)-8;}
    if(!above||!below)return fail("fragments still follow a single door opening edge");
    if(door->top>door->openHeight+16){
        bool upperMoving=false;
        for(const auto &batch:batches)for(const auto &v:batch.second){
            float across=-(v.x-door->x)*door->uy+(v.y-door->y)*door->ux;
            if(v.z>door->openHeight+8&&std::min(std::abs(across-door->halfDepth),std::abs(across+door->halfDepth))>1.5f)upperMoving=true;
        }
        if(!upperMoving)return fail("upper door artwork remains a stationary lintel");
    }
    if(first.empty())return fail("no dissolution fragments");
    particleVertices.clear();batches.clear();secretDissolveParticles(eye);
    if(firstGeometry.size()!=batches.size())return fail("fragment geometry rewind");
    for(const auto &entry:firstGeometry){const auto &repeat=batches[entry.first];if(entry.second.size()!=repeat.size()||memcmp(entry.second.data(),repeat.data(),repeat.size()*sizeof(Vertex)))return fail("fragment geometry determinism");}
    batches=std::move(savedGeometry);
    if(first.size()!=particleVertices.size()||memcmp(first.data(),particleVertices.data(),first.size()*sizeof(Vertex)))return fail("rewind/replay determinism");
    room.ceilingheight=original;oldHeights[chosen][1]=previous;
    settings.secretDissolve=0;particleVertices.clear();secretDissolveParticles(eye);if(!particleVertices.empty())return fail("disabled fragments");
    fprintf(stderr,"PASS secret dissolve: %d conservative doors, default off, keyed exclusion, fragments and deterministic rewind\n",count);
    return 1;
}
#endif
