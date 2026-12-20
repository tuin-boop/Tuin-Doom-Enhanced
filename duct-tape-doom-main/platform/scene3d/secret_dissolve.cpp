#include "internal.h"
#include "secret_dissolve.h"
extern "C" {
#include "doomdata.h"
#include "m_swap.h"
#include "s_sound.h"
#include "sounds.h"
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
// Height alone encodes the wind-up, so saves and rewind need no extra timer.
// First 0.6 units take 24 tics; then the mover accelerates to 1.5x normal.
fixed_t secretSlabSpeed(sector_t *sector,fixed_t speed){
    if(!secretDissolveDoor(int(sector-sectors)))return speed;
    float lift=units(sector->ceilingheight-sector->floorheight);
    float step=lift<.6f?.025f:std::min(units(speed)*1.5f,.18f+(lift-.6f)*.16f);
    return std::max(fixed_t(1),fixed_t(step*FRACUNIT));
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
// A heavy stone slab follows the native opening, with a solid underside,
// a restrained normal-direction shudder, falling dust and stone grinding.
void secretDissolveParticles(const Uniforms &camera){
    if(!settings.secretDissolve)return;
    int emitted=0;
    static unsigned soundSerial=~0u;static std::vector<int> lastStoneSound;
    if(soundSerial!=r_levelserial||lastStoneSound.size()!=size_t(numsectors)){
        soundSerial=r_levelserial;lastStoneSound.assign(numsectors,-9);
    }
    for(int sector=0;sector<numsectors;++sector){
        if(!secretDissolveDoor(sector))continue;const auto *door=SD_Description(sector);
        float floor=floorZ(&sectors[sector]),extent=door->openHeight-floor;
        float height=sectorHeight(&sectors[sector],true);
        float progress=std::clamp((height-floor)/std::max(1.f,extent),0.f,1.f);
        float lift=std::clamp(height-floor,0.f,std::max(0.f,extent));
        bool winding=sectors[sector].specialdata&&lift>0&&lift<.6f;
        float phase=lift<.6f?lift/.025f:24.f+(lift-.6f)*2.f;
        float shake=winding?.32f:.16f*std::sin(progress*float(doomPi));
        float shudder=shake*std::sin(phase*1.7f+sector*.37f);
        if(progress>.0001f&&progress<.9999f&&sectors[sector].specialdata&&!M_CheckParm((char*)"-rendercheck")){
            if(leveltime<lastStoneSound[sector])lastStoneSound[sector]=leveltime-8;
            if(leveltime-lastStoneSound[sector]>=8){S_StartSound(&sectors[sector].soundorg,sfx_stnmov);lastStoneSound[sector]=leveltime;}
        }
        // Concealed artwork belongs to the whole slab, including its back and caps.
        int materialFace=0;
        for(int f=0;f<2;++f)if(ordinaryWall(sides[lines[door->face[f]].sidenum[door->side[f]]].toptexture)){materialFace=f;break;}
        const auto &material=sides[lines[door->face[materialFace]].sidenum[door->side[materialFace]]];
        for(int face=0;face<2;++face){
            const auto &line=lines[door->face[face]];int side=door->side[face];const auto &art=sides[line.sidenum[side]];
            Point a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)},b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
            int texture=material.toptexture;if(texture<=0)continue;int key=texturetranslation[texture];wallImage(key);
            auto &out=batches[key];float length=std::hypot(b.x-a.x,b.y-a.y);if(length<.01f)continue;
            float tx=(b.x-a.x)/length,ty=(b.y-a.y)/length,nx=ty,ny=-tx;
            float bottom=std::max(floor,floorZ(art.sector)),roof=ceilZ(art.sector),top=std::min(door->top,roof);
            bool sliding=SD_Enabled()!=0;
            float aperture=sliding?top:std::min(top,door->openHeight);
            float anchor=((line.flags&ML_DONTPEGTOP)?roof:floor+units(textureheight[texture]))+units(art.rowoffset),offset=units(art.textureoffset);
            float light=lighting(art.sector);unsigned mode=sectorMode(art.sector);
            auto vertex=[&](float u,float z,float move=0.f,float recess=0.f){
                Vertex v={a.x+tx*u-nx*recess,a.y+ty*u-ny*recess,z,offset+u,anchor-z+move,light,mode};
                bakeWallCoordinates(line,side,u,v,true);v.statics=unsigned(&line-lines)*8u+unsigned(side)*4u+2u;return v;
            };
            auto slab=[&](float u,float z,float move=0.f){auto v=vertex(u,z,move);v.x-=door->uy*shudder;v.y+=door->ux*shudder;return v;};
            int stoneKey=key;
            auto &edges=batches[stoneKey];
            auto stoneVertex=[&](float u,float z,float depth,bool vertical){
                auto v=slab(u,z);v.x-=nx*depth;v.y-=ny*depth;
                v.u=offset+u+depth;v.v=vertical?anchor-z+lift:anchor-floor-depth;v.light=light*.85f;
                v.red=v.green=v.blue=0;v.sunU=-1;v.sunV=0;v.statics=0;return v;
            };
            auto underside=[&](float low,float high,float z){
                if(progress<=.0001f)return;
                quad(edges,stoneVertex(low,z,0,false),stoneVertex(high,z,0,false),
                           stoneVertex(high,z,door->halfDepth,false),stoneVertex(low,z,door->halfDepth,false));
            };
            auto sideEdge=[&](float u,float low,float high){
                if(progress<=.0001f)return;
                quad(edges,stoneVertex(u,high,0,true),stoneVertex(u,high,door->halfDepth,true),
                           stoneVertex(u,low,door->halfDepth,true),stoneVertex(u,low,0,true));
            };
            // Fixed wall above the usable aperture forms the hidden pocket.
            if(roof>aperture)quad(out,vertex(0,roof),vertex(length,roof),vertex(length,aperture),vertex(0,aperture));
            float edge=sliding?bottom:std::max(bottom,height);
            if(aperture<=edge||progress>=.9999f)continue;
            if(sliding){
                // Preserve the native centre-gap collision when the global
                // sliding-door experiment is enabled.
                for(int part=0;part<2;++part){
                    float shift=(part?1.f:-1.f)*length*.5f*progress;
                    float low=std::max(0.f,length*.5f*part+shift),high=std::min(length,length*.5f*(part+1)+shift);
                    if(high<=low)continue;
                    auto panel=[&](float u,float z){auto v=slab(u,z);v.u-=shift;return v;};
                    quad(out,panel(low,aperture),panel(high,aperture),panel(high,edge),panel(low,edge));
                    sideEdge(part?low:high,edge,aperture);
                }
            }else{
                quad(out,slab(0,aperture,lift),slab(length,aperture,lift),slab(length,edge,lift),slab(0,edge,lift));
                underside(0,length,edge);sideEdge(0,edge,aperture);sideEdge(length,edge,aperture);
            }
            if(progress<=.0001f)continue; // No closed-wall hints or particles.
            if(std::hypot(door->x-camera.eye[0],door->y-camera.eye[1])>768)continue;
            float seamAlpha=.45f*std::min(1.f,progress/.025f)*(1-progress);
            auto seam=[&](float u,float z){auto v=vertex(u,z);v.x+=nx*.04f;v.y+=ny*.04f;v.mode=0;v.light=seamAlpha;v.red=v.green=v.blue=.025f;return v;};
            float width=std::min(.55f,length*.015f);
            for(float u:{0.f,length-width})quad(particleVertices,seam(u,aperture),seam(u+width,aperture),seam(u+width,bottom),seam(u,bottom));
            quad(particleVertices,seam(0,aperture),seam(length,aperture),seam(length,aperture-width),seam(0,aperture-width));
            auto dustColor=averageColor(wallImage(key));unsigned seed=unsigned(sector)*7919u+unsigned(face)*337u;
            for(int k=0;k<18&&emitted<64;++k){
                float start=.025f+.9f*k/18,age=(progress-start)/.28f;if(age<=0||age>=1)continue;
                float u=(k&1)?length-width:width;
                u+=(hashUnit(k,0,seed)-.5f)*age*2;
                float cx=a.x+tx*u+nx*(.3f+age*2),cy=a.y+ty*u+ny*(.3f+age*2);
                float cz=floor+start*extent+age-age*age*10,size=.4f+age*1.6f;
                Vertex dust={cx,cy,cz,0,0,.36f*(1-age)*(1-age),0};
                dust.red=(dustColor[0]*.6f+.12f)*light;dust.green=(dustColor[1]*.6f+.12f)*light;dust.blue=(dustColor[2]*.6f+.12f)*light;
                auto point=[&](float x,float z){auto v=dust;v.x+=camera.right[0]*x;v.y+=camera.right[1]*x;v.z+=z;return v;};
                quad(particleVertices,point(-size,size),point(size,size),point(size,-size),point(-size,-size));++emitted;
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
    if(!Settings{}.secretDissolve||Settings{}.slidingDoors)return fail("slabs must default on, sliding doors off");
    settings.secretDissolve=0;
    settings.secretDissolve=1;secretDissolvePrepare();
    if(!secretDissolveDoor(sector))return fail("concealed entrance with interior door artwork missed");
    const auto *d=SD_Description(sector);auto &room=sectors[sector];
    if(std::hypot(units(players[0].mo->x)-d->x,units(players[0].mo->y)-d->y)>128)return fail("save not facing expected door");
    line_t *trigger=nullptr;
    for(int n=0;n<room.linecount;++n)if(room.lines[n]->backsector==&room&&room.lines[n]->special==1){trigger=room.lines[n];break;}
    if(!trigger)return fail("manual trigger missing");
    EV_VerticalDoor(trigger,players[0].mo);
    if(!room.specialdata)return fail("use did not open door");
    fixed_t startHeight=room.ceilingheight;
    for(int n=0;n<24;++n)T_VerticalDoor((vldoor_t*)room.specialdata);
    float windup=units(room.ceilingheight-startHeight);
    if(windup<.55f||windup>.65f)return fail("wind-up must shake for about 24 tics before lifting");
    fixed_t slowStep=secretSlabSpeed(&room,((vldoor_t*)room.specialdata)->speed);
    float halfway=(units(room.floorheight)+d->openHeight)*.5f;
    for(int n=0;n<256&&units(room.ceilingheight)<halfway;++n)T_VerticalDoor((vldoor_t*)room.specialdata);
    if(secretSlabSpeed(&room,((vldoor_t*)room.specialdata)->speed)<=slowStep*2)return fail("slab failed to accelerate");
    oldHeights[sector][1]=units(room.ceilingheight);
    Uniforms eye{};eye.eye[0]=units(players[0].mo->x);eye.eye[1]=units(players[0].mo->y);eye.eye[2]=units(players[0].viewz);eye.right[0]=1;
    auto savedGeometry=std::move(batches);batches.clear();particleVertices.clear();
    secretDissolveParticles(eye);
    if(particleVertices.empty()||batches.empty())return fail("opened saved door has no panel or dust");
    int concealed=-1;
    for(int f=0;f<2;++f){int t=sides[lines[d->face[f]].sidenum[d->side[f]]].toptexture;if(ordinaryWall(t)){concealed=texturetranslation[t];break;}}
    for(const auto &batch:batches)for(const auto &v:batch.second){
        float along=(v.x-d->x)*d->ux+(v.y-d->y)*d->uy;
        float across=-(v.x-d->x)*d->uy+(v.y-d->y)*d->ux;
        if(std::abs(along)<=d->halfWidth+.5f&&std::abs(across)<=d->halfDepth+.5f&&batch.first!=concealed)
            return fail("slab back or underside uses a different material");
    }
    batches=std::move(savedGeometry);particleVertices.clear();
    // Discovering the secret must not remove its breakup classification.
    int special=room.special;room.special=0;serial=~0u;
    bool retained=secretDissolveDoor(sector);room.special=special;
    if(!retained)return fail("discovered secret lost classification");
    fprintf(stderr,"PASS saved secret: sector %d, real manual activation, concealed/interior artwork, stone slab and discovery persistence\n",sector);
    return 1;
}
extern "C" int I_TestSecretDissolve(void){
    using namespace doom3d;
    if(gamestate!=GS_LEVEL||!worldPending)return 0;
    auto fail=[](const char *why){fprintf(stderr,"Secret dissolve check: %s\n",why);return -1;};
    if(!Settings{}.secretDissolve||Settings{}.slidingDoors)return fail("slabs must default on, sliding doors off");
    settings.secretDissolve=0;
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
    fixed_t halfway=room.ceilingheight;
    room.ceilingheight=room.floorheight;oldHeights[chosen][1]=units(room.floorheight);
    particleVertices.clear();secretDissolveParticles(eye);
    if(!particleVertices.empty())return fail("closed wall leaks seams or dust before activation");
    room.ceilingheight=halfway;oldHeights[chosen][1]=units(halfway);batches.clear();
    particleVertices.clear();secretDissolveParticles(eye);auto first=particleVertices;auto firstGeometry=batches;
    int panelVertices=0;
    float opening=units(room.ceilingheight);
    for(const auto &batch:batches)for(const auto &v:batch.second){
        float along=(v.x-door->x)*door->ux+(v.y-door->y)*door->uy;
        float across=-(v.x-door->x)*door->uy+(v.y-door->y)*door->ux;
        if(std::abs(along)>door->halfWidth+.1f||std::abs(across)>door->halfDepth+1.5f)continue;
        if(SD_Enabled()){
            float progress=std::clamp((opening-units(room.floorheight))/std::max(1.f,door->openHeight-units(room.floorheight)),0.f,1.f);
            if(std::abs(along)<door->halfWidth*progress-.01f)return fail("panel obscures the native sliding gap");
        }else if(v.z<opening-.01f)return fail("panel obscures the native opening");
        float recess=door->halfDepth-std::abs(across);
        if(recess>.05f){
            if(recess>door->halfDepth+.25f)return fail("slab geometry scattered outside its solid thickness");
            ++panelVertices;
        }
    }
    if(panelVertices<6)return fail("missing solid stone slab thickness");
    if(first.empty())return fail("missing scraping dust");
    particleVertices.clear();batches.clear();secretDissolveParticles(eye);
    if(firstGeometry.size()!=batches.size())return fail("fragment geometry rewind");
    for(const auto &entry:firstGeometry){const auto &repeat=batches[entry.first];if(entry.second.size()!=repeat.size()||memcmp(entry.second.data(),repeat.data(),repeat.size()*sizeof(Vertex)))return fail("fragment geometry determinism");}
    batches=std::move(savedGeometry);
    if(first.size()!=particleVertices.size()||memcmp(first.data(),particleVertices.data(),first.size()*sizeof(Vertex)))return fail("rewind/replay determinism");
    room.ceilingheight=original;oldHeights[chosen][1]=previous;
    settings.secretDissolve=0;particleVertices.clear();secretDissolveParticles(eye);if(!particleVertices.empty())return fail("disabled fragments");
    fprintf(stderr,"PASS secret dissolve: %d conservative doors, slabs default on/sliding off, keyed exclusion, heavy stone slab, falling dust and deterministic rewind\n",count);
    return 1;
}
#endif
