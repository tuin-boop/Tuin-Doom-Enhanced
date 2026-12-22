// Cosmetic carved impacts, inspired by QuakeVR vr_decal_carve (GPL-2.0).
// Render-only, clipped to original faces. Never edits the solid world.
struct ImpactDent {int line,side,section,sector;bool ceiling;float u,v,radius,depth;unsigned seed;};
static std::vector<ImpactDent> impactDents;
static bool dentsEnabled(){return settings.impactDents&&!settings.breakableWalls;}
static void keepDent(ImpactDent d){
    if(!dentsEnabled())return;
    d.seed=unsigned(impactRandom());const bool blast=d.depth>2;
    for(auto &old:impactDents)if(old.line==d.line&&old.side==d.side&&old.section==d.section&&old.sector==d.sector&&old.ceiling==d.ceiling&&
        (old.depth>2)==blast&&std::hypot(old.u-d.u,old.v-d.v)<std::min(old.radius,d.radius)*.5f){old=d;return;}
    const int limit=blast?64:192;
    if(std::count_if(impactDents.begin(),impactDents.end(),[&](const ImpactDent &p){return (p.depth>2)==blast;})>=limit){
        auto first=std::find_if(impactDents.begin(),impactDents.end(),[&](const ImpactDent &p){return (p.depth>2)==blast;});impactDents.erase(first);
    }
    if(impactDents.size()>=256)impactDents.erase(impactDents.begin());
    impactDents.push_back(d);
}
static void dentWall(int line,int side,int section,float along,float relativeZ,bool blast,float scale=1){
    if(!dentsEnabled()||line<0||line>=numlines||P_AnimatedWallProtected(line,side))return;
    keepDent({line,side,section,-1,false,along,relativeZ,(blast?14.f:1.8f)*scale,(blast?4.f:.9f)*scale,0});
}
static void dentFlatScaled(int sector,bool ceiling,float x,float y,bool blast,float scale){
    if(!dentsEnabled()||sector<0||sector>=numsectors)return;
    int pic=ceiling?sectors[sector].ceilingpic:sectors[sector].floorpic;
    if(pic==skyflatnum||(!ceiling&&sectorMist.size()>size_t(sector)&&sectorMist[sector].liquid))return;
    keepDent({-1,0,blast?2:0,sector,ceiling,x,y,(blast?14.f:1.8f)*scale,(blast?4.f:.9f)*scale,0});
}
void dentFlat(int sector,bool ceiling,float x,float y,bool blast){dentFlatScaled(sector,ceiling,x,y,blast,1);}
static float projectileDentScale(mobjtype_t type){
    switch(type){
        case MT_ROCKET:return 1;
        case MT_TROOPSHOT:case MT_HEADSHOT:case MT_BRUISERSHOT:
        case MT_FATSHOT:case MT_TRACER:case MT_ARACHPLAZ:return .75f;
        default:return 0;
    }
}
// Only spans the synchronous collision/damage/explosion call, not save state.
static std::vector<const mobj_t*> actorDentContacts;
static unsigned actorDentSerial=~0u;static int actorDentTic=-1;
static void syncActorDentContacts(){
    if(actorDentSerial!=r_levelserial||actorDentTic!=gametic){actorDentContacts.clear();actorDentSerial=r_levelserial;actorDentTic=gametic;}
}
void projectileActorImpact(mobj_t *mo,mobj_t *victim,fixed_t hitX,fixed_t hitY){
    if(!dentsEnabled()||!mo||!victim)return;
    float scale=projectileDentScale(mo->type);if(!scale)return;
    dropOldLevelImpacts();syncActorDentContacts();
    if(actorDentContacts.size()>=64)actorDentContacts.erase(actorDentContacts.begin());
    actorDentContacts.push_back(mo);
    // Remember every supported actor collision to suppress a phantom surface
    // mark on explosion, but only rockets project a crater onto nearby ground.
    if(mo->type!=MT_ROCKET)return;
    float x=units(hitX),y=units(hitY),z=units(mo->z)+units(mo->height)*.5f;
    auto *room=R_PointInSubsector(hitX,hitY)->sector;float floor=units(room->floorheight),height=z-floor;
    if(height<0||height>64*scale)return;
    // Do not project through an intervening solid wall, even if the native
    // blockmap found an actor bounding box first.
    float dx=x-units(mo->x),dy=y-units(mo->y),reach=std::hypot(dx,dy);WallHit wall;
    if(reach>.1f&&firstSolidWall(units(mo->x),units(mo->y),z,dx/reach,dy/reach,0,reach-.1f,wall))return;
    dentFlatScaled(int(room-sectors),false,x,y,true,scale);
}
static void dentProjectile(const mobj_t *mo){
    if(!dentsEnabled()||!mo||!mo->subsector)return;
    float scale=projectileDentScale(mo->type);if(!scale)return;
    syncActorDentContacts();
    auto actor=std::find(actorDentContacts.begin(),actorDentContacts.end(),mo);
    if(actor!=actorDentContacts.end()){actorDentContacts.erase(actor);return;}
    dropOldLevelImpacts();
    float x=units(mo->x),y=units(mo->y),z=units(mo->z),h=units(mo->height);
    bool ceiling=z+h>=units(mo->ceilingz)-2;
    if(ceiling||z<=units(mo->floorz)+2){dentFlatScaled(int(mo->subsector->sector-sectors),ceiling,x,y,true,scale);return;}
    // Actor hits must not leave a crater on an unrelated wall behind them.
    for(auto *other=mo->subsector->sector->thinglist;other;other=other->snext)
        if(other!=mo&&other!=mo->target&&(other->flags&MF_SHOOTABLE)&&
           std::hypot(units(other->x)-x,units(other->y)-y)<units(other->radius+mo->radius)+4&&
           z<units(other->z+other->height)&&z+h>units(other->z))return;
    float vx=units(mo->momx),vy=units(mo->momy),vz=units(mo->momz),len=std::hypot(vx,vy);
    WallHit hit;if(len<.01f||!firstSolidWall(x,y,z+h*.5f,vx/len,vy/len,vz/len,len+units(mo->radius)+8,hit))return;
    WallSpan span;if(!wallSpan(lines[hit.line],hit.side,hit.section,span))return;
    float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,l=std::hypot(dx,dy);
    float along=((x+vx/len*hit.t-span.a.x)*dx+(y+vy/len*hit.t-span.a.y)*dy)/std::max(.01f,l);
    dentWall(hit.line,hit.side,hit.section,along,z+h*.5f+vz/len*hit.t-span.anchor,true,scale);
}
static Vertex dentVertex(float x,float y,float z,float u,float v,float qx,float qy,const ImpactDent &d,float light,unsigned baked){
    Vertex p{x,y,z,u,v,light,MODE_IMPACT_DENT};p.sunU=qx;p.sunV=qy;
    p.red=d.radius;p.green=d.depth;p.blue=d.depth>2?2.f:(d.line>=0?1.f:0.f);p.statics=d.seed;p.lampTint=baked;return p;
}
static unsigned dentBaked(float x,float y,float z,const sector_t *room){
    auto rgb=bakedLightAt(x,y,z,room);unsigned packed=0;
    for(int c=0;c<3;++c)packed|=unsigned(std::clamp(int(rgb[c]*255+.5f),0,255))<<(c*8);
    return packed;
}
// Use the wall's directional bake instead of an omnidirectional actor sample.
// This avoids bright decal patches on faces pointing away from a nearby lamp.
static unsigned dentWallBaked(int line,int side,float along,float z,const sector_t *room,float x,float y){
    size_t index=size_t(line)*2+side;
    if(!bakedLightsActive||index>=bakeStrips.size())return dentBaked(x,y,z,room);
    const auto &strip=bakeStrips[index];
    if(strip.x<0||strip.width<1||strip.height<1||wallBakeCells.empty())return dentBaked(x,y,z,room);
    float gx=std::clamp(along*strip.scale-.5f,0.f,float(strip.width-1));
    float gy=std::clamp((z-strip.low)*strip.scale-.5f,0.f,float(strip.height-1));
    int ix=int(gx),iy=int(gy);float fx=gx-ix,fy=gy-iy;
    std::array<float,3> direct{},bounce{};
    for(int k=0;k<4;++k){int ox=k&1,oy=k>>1;
        int column=std::min(ix+ox,strip.width-1),row=std::min(iy+oy,strip.height-1);
        size_t cell=size_t(strip.y+row)*atlasStride+strip.x+column;
        float weight=(ox?fx:1-fx)*(oy?fy:1-fy);
        size_t direction=(size_t(strip.y+row)*atlasWidth+strip.x+column)*4+3;
        if(direction<wallDirectionCells.size()){
            unsigned packed=wallDirectionCells[direction],group=packed>>4;
            if(group)weight*=1-float(packed&15)/15*(1-groupFlicker(group));
        }
        for(int c=0;c<3;++c){
            direct[c]+=wallBakeCells[cell*4+c]*(2.f/255)*weight;
            if(settings.bounce)bounce[c]+=wallBakeCells[(cell+atlasWidth)*4+c]*(2.f/255)*weight;
        }
    }
    fillHeadroom(direct.data(),lighting(room));
    // Blend between the formerly unlit wall crater and the full wall bake.
    // Ambient sector light and live flashlight/dynamic lights remain intact.
    unsigned packed=0;for(int c=0;c<3;++c)packed|=unsigned(std::clamp(int((direct[c]+bounce[c]*bounceStrength)*.5f*255+.5f),0,255))<<(c*8);
    return packed;
}
// Follow actual shared linedef endpoints. A single unwrapped coordinate is
// carried across seams/corners; each receiving face keeps its own texture UVs.
struct DentWallFace {int line,side,section;float base;WallSpan span;};
static std::vector<DentWallFace> dentWallFaces(const ImpactDent &d,float z,float extent){
    std::vector<DentWallFace> result;WallSpan root;
    if(d.line<0||d.line>=numlines||P_AnimatedWallProtected(d.line,d.side)||!wallSpan(lines[d.line],d.side,d.section,root)||root.texture<=0)return result;
    result.push_back({d.line,d.side,d.section,0,root});
    if(d.depth<=2)return result; // The approved bullet chips do not change.
    using Key=std::pair<fixed_t,fixed_t>;
    static std::map<Key,std::vector<int>> adjacency;static unsigned serial=~0u;static int count=-1;
    auto key=[](const vertex_t *v){return Key{v->x,v->y};};
    if(serial!=r_levelserial||count!=numlines){
        adjacency.clear();for(int i=0;i<numlines;++i){adjacency[key(lines[i].v1)].push_back(i);adjacency[key(lines[i].v2)].push_back(i);}
        serial=r_levelserial;count=numlines;
    }
    std::set<std::array<int,3>> seen;seen.insert({d.line,d.side,d.section});
    for(size_t at=0;at<result.size()&&result.size()<64;++at){
        const auto face=result[at];auto &line=lines[face.line];
        float dx=face.span.b.x-face.span.a.x,dy=face.span.b.y-face.span.a.y,len=std::hypot(dx,dy);if(len<.01f)continue;
        for(int edge=0;edge<2&&result.size()<64;++edge){
            float end=face.base+(edge?len:0);
            if(edge?end>=d.u+extent-.001f:end<=d.u-extent+.001f)continue;
            const vertex_t *vertex=edge?(face.side?line.v1:line.v2):(face.side?line.v2:line.v1);
            std::vector<DentWallFace> candidates;int bestLine=-1,bestSide=0;float bestScore=-2;
            for(int next:adjacency[key(vertex)])for(int side=0;side<2;++side){
                auto &other=lines[next];if(next==face.line||other.sidenum[side]<0||P_AnimatedWallProtected(next,side))continue;
                const vertex_t *join=edge?(side?other.v2:other.v1):(side?other.v1:other.v2);
                if(key(join)!=key(vertex))continue;
                for(int section=0;section<3;++section){
                    WallSpan span;if(!wallSpan(other,side,section,span)||span.texture<=0||span.top<=z-extent||span.bottom>=z+extent)continue;
                    float nx=span.b.x-span.a.x,ny=span.b.y-span.a.y,nlen=std::hypot(nx,ny);if(nlen<.01f)continue;
                    float turn=(dx*nx+dy*ny)/(len*nlen);if(turn<-.7072f)continue;
                    float base=edge?end:end-nlen;if(base>=d.u+extent||base+nlen<=d.u-extent)continue;
                    // At T junctions continue along the most aligned solid face,
                    // favouring the same room. Do not fork into unrelated walls.
                    float score=turn+(sides[other.sidenum[side]].sector==sides[line.sidenum[face.side]].sector?.02f:0);
                    if(score>bestScore){bestScore=score;bestLine=next;bestSide=side;}
                    candidates.push_back({next,side,section,base,span});
                }
            }
            for(auto &next:candidates)if(next.line==bestLine&&next.side==bestSide&&result.size()<64){
                // Choose the continuation before checking visited faces: an
                // already visited parent must not redirect us down a branch.
                if(seen.insert({next.line,next.side,next.section}).second)result.push_back(next);
            }
        }
    }
    return result;
}
static Point dentJoinOffset(const DentWallFace &face,bool end,const std::vector<DentWallFace> &faces){
    float dx=face.span.b.x-face.span.a.x,dy=face.span.b.y-face.span.a.y,len=std::hypot(dx,dy);
    Point normal{dy/len,-dx/len},point=end?face.span.b:face.span.a;float coordinate=face.base+(end?len:0);
    for(const auto &other:faces){
        if(other.line==face.line&&other.side==face.side)continue;
        float ox=other.span.b.x-other.span.a.x,oy=other.span.b.y-other.span.a.y,olen=std::hypot(ox,oy);if(olen<.01f)continue;
        Point join=end?other.span.a:other.span.b;
        float otherCoordinate=other.base+(end?0:olen);
        if(std::hypot(point.x-join.x,point.y-join.y)>.01f||std::abs(coordinate-otherCoordinate)>.01f)continue;
        Point n{oy/olen,-ox/olen};float denominator=1+normal.x*n.x+normal.y*n.y;
        if(denominator>.1f)return {(normal.x+n.x)*(.08f/denominator),(normal.y+n.y)*(.08f/denominator)};
    }
    return {normal.x*.08f,normal.y*.08f};
}
#ifdef DOOM_TEST_DRIVER
static Uniforms dentCaptureCamera;
#endif
#include "quake_impact_marks.inc"
// The same QuakeVR cell follows a mark across connected surface polygons.
static float dentMarkExtent(const ImpactDent &d){return d.radius*(d.depth>2?1.65f:1.81f);}
static Vertex dentScorchVertex(Vertex p,const ImpactDent &d,float nx,float ny,float nz=0,float opacity=.5f){
    p.x+=nx*.02f;p.y+=ny*.02f;p.z+=nz*.02f;
    float extent=dentMarkExtent(d),u=.5f+p.sunU/(extent*2),v=.5f+p.sunV/(extent*2);
    p.u=((d.seed&1)?1-u:u)*quakeMarkSize;p.v=v*quakeMarkSize;
    p.mode=MODE_RGBA_EFFECT;p.light=opacity;p.red=p.green=p.blue=opacity;return p;
}
// An unfolded floor frame: q = dot(world XY, axis) + offset. Crossing a
// step adds its vertical length before continuing onto the neighbouring flat.
struct DentFlatFrame {int sector;float tx,ty,bx,by,ox,oy;};
static Point dentFlatQ(const DentFlatFrame &f,float x,float y){return {x*f.tx+y*f.ty+f.ox,x*f.bx+y*f.by+f.oy};}
static bool dentFlatAllowed(int sector,bool ceiling){
    if(sector<0||sector>=numsectors)return false;
    const auto &s=sectors[sector];return (ceiling?s.ceilingpic:s.floorpic)!=skyflatnum&&
        (ceiling||sectorMist.size()<=size_t(sector)||!sectorMist[sector].liquid);
}
static int buildDentFlats(const ImpactDent &d,DentFlatFrame first){
    if(!dentFlatAllowed(first.sector,d.ceiling))return 0;
    float extent=d.radius*1.65f;
    std::vector<DentFlatFrame> pending{first};std::set<int> visited{first.sector};
    std::set<std::pair<int,int>> drawnWalls;
    for(size_t n=0;n<pending.size()&&n<64;++n){
        auto f=pending[n];auto &room=sectors[f.sector];
        float plane=d.ceiling?ceilZ(&room):floorZ(&room),z=plane+(d.ceiling?-.08f:.08f);
        int lump=firstflat+flattranslation[d.ceiling?room.ceilingpic:room.floorpic];lumpImage(lump,true);
        std::vector<Point> square;for(auto q:std::array<Point,4>{{{-extent,-extent},{extent,-extent},{extent,extent},{-extent,extent}}})
            square.push_back({f.tx*(q.x-f.ox)+f.bx*(q.y-f.oy),f.ty*(q.x-f.ox)+f.by*(q.y-f.oy)});
        // Reflected q frames still need the same world-space polygon winding.
        if(f.tx*f.by-f.ty*f.bx<0)std::reverse(square.begin(),square.end());
        unsigned baked=0;
        auto v=[&](Point p){auto q=dentFlatQ(f,p.x,p.y);return dentVertex(p.x,p.y,z,p.x,-p.y,q.x,q.y,d,lighting(&room),baked);};
        for(int leaf:sectorFloors[f.sector]){
            auto poly=floors[leaf];for(size_t k=0;k<4&&!poly.empty();++k){auto a=square[k],b=square[(k+1)%4];poly=clip(poly,a,{b.x-a.x,b.y-a.y},false);}
            if(poly.size()<3)continue;
            Point sample{};for(auto p:poly){sample.x+=p.x;sample.y+=p.y;}
            baked=dentBaked(sample.x/poly.size(),sample.y/poly.size(),z+(d.ceiling?-1:1),&room);
            for(size_t k=1;k+1<poly.size();++k)for(auto p:{poly[0],poly[k],poly[k+1]}){
                auto vertex=v(p);decalBatches[lump].push_back(vertex);
                if(d.depth>2)decalBatches[quakeMark::image(d)].push_back(dentScorchVertex(vertex,d,0,0,d.ceiling?-1.f:1.f,.8f));
            }
        }
        if(d.depth<=2)continue;
        for(int k=0;k<room.linecount;++k){
            auto &line=*room.lines[k];int side=line.frontsector==&room?0:1;
            if(line.sidenum[side]<0)continue;
            auto *va=side?line.v2:line.v1,*vb=side?line.v1:line.v2;
            Point a{units(va->x),units(va->y)},b{units(vb->x),units(vb->y)};
            float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);if(len<.01f)continue;
            auto qa=dentFlatQ(f,a.x,a.y),qb=dentFlatQ(f,b.x,b.y);
            float along=std::clamp(-(qa.x*(qb.x-qa.x)+qa.y*(qb.y-qa.y))/(len*len),0.f,1.f);
            if(std::hypot(qa.x+(qb.x-qa.x)*along,qa.y+(qb.y-qa.y)*along)>extent)continue;
            auto *other=side?line.frontsector:line.backsector;
            float next=other?(d.ceiling?ceilZ(other):floorZ(other)):(d.ceiling?floorZ(&room):ceilZ(&room));
            float height=std::abs(next-plane),outx=-dy/len,outy=dx/len;
            float qnx=outx*f.tx+outy*f.ty,qny=outx*f.bx+outy*f.by;
            int li=int(&line-lines);
            if(height>.001f&&li!=d.line){
                // The exposed riser can face either sector, depending on which
                // side has the lower floor (or higher ceiling).
                for(int ws=0;ws<2;++ws)for(int section=0;section<3;++section){
                    WallSpan span;if(!wallSpan(line,ws,section,span)||span.texture<=0||P_AnimatedWallProtected(li,ws))continue;
                    if(!drawnWalls.insert({li,ws*3+section}).second)continue;
                    float low=std::max(span.bottom,std::max(std::min(plane,next),plane-extent));
                    float high=std::min(span.top,std::min(std::max(plane,next),plane+extent));if(high<=low)continue;
                    auto &s=sides[line.sidenum[ws]];auto *front=s.sector,*back=ws?line.frontsector:line.backsector;
                    int texture=texturetranslation[span.texture];wallImage(texture);float anchor=ceilZ(front);
                    if(section==0&&(line.flags&ML_DONTPEGBOTTOM))anchor=floorZ(front)+units(textureheight[span.texture]);
                    if(section==1)anchor=(line.flags&ML_DONTPEGTOP)?ceilZ(front):ceilZ(back)+units(textureheight[span.texture]);
                    if(section==2)anchor=(line.flags&ML_DONTPEGBOTTOM)?ceilZ(front):floorZ(back);
                    anchor+=units(s.rowoffset);
                    float wdx=span.b.x-span.a.x,wdy=span.b.y-span.a.y;
                    float center=along*len,lo=std::max(0.f,center-extent),hi=std::min(len,center+extent);
                    float sample=(lo+hi)*.5f;
                    unsigned baked=dentWallBaked(li,ws,ws==side?sample:len-sample,(low+high)*.5f,front,a.x+dx*sample/len+wdy/len,a.y+dy*sample/len-wdx/len);
                    auto w=[&](float u,float zz){
                        float xx=a.x+dx*u/len,yy=a.y+dy*u/len;auto q=dentFlatQ(f,xx,yy);
                        q.x+=qnx*std::abs(zz-plane);q.y+=qny*std::abs(zz-plane);
                        float wu=ws==side?u:len-u;
                        return dentVertex(xx+wdy/len*.08f,yy-wdx/len*.08f,zz,units(s.textureoffset)+wu,anchor-zz,q.x,q.y,d,lighting(front),baked);
                    };
                    quad(decalBatches[-1-texture],w(lo,high),w(hi,high),w(hi,low),w(lo,low));
                    auto soot=[&](float u,float zz){return dentScorchVertex(w(u,zz),d,wdy/len,-wdx/len);};
                    quad(decalBatches[quakeMark::image(d)],soot(lo,high),soot(hi,high),soot(hi,low),soot(lo,low));
                }
            }
            if(!other||pending.size()>=64||height>extent||visited.count(int(other-sectors))||!dentFlatAllowed(int(other-sectors),d.ceiling))continue;
            // Cross only open boundaries or a visible step, never a closed door.
            if(std::min(ceilZ(&room),ceilZ(other))<=std::max(floorZ(&room),floorZ(other)))continue;
            DentFlatFrame nf=f;nf.sector=int(other-sectors);nf.ox+=qnx*height;nf.oy+=qny*height;
            auto edge=dentFlatQ(nf,a.x+dx*along,a.y+dy*along);
            if(std::hypot(edge.x,edge.y)>extent)continue;
            visited.insert(nf.sector);pending.push_back(nf);
        }
    }
    return int(pending.size());
}
static void buildImpactDents(const Uniforms &camera){
#ifdef DOOM_TEST_DRIVER
    dentCaptureCamera=camera;
#endif
    if(!dentsEnabled())return;
    quakeMark::prepare();
    for(const auto &d:impactDents){
        float extent=dentMarkExtent(d);
        if(d.line>=0){
            if(d.line>=numlines)continue;
            WallSpan root;if(!wallSpan(lines[d.line],d.side,d.section,root))continue;
            float zc=root.anchor+d.v,rdx=root.b.x-root.a.x,rdy=root.b.y-root.a.y,rlen=std::hypot(rdx,rdy);if(rlen<1)continue;
            float xc=root.a.x+rdx*d.u/rlen,yc=root.a.y+rdy*d.u/rlen;
            if(std::hypot(xc-camera.eye[0],yc-camera.eye[1])>1024)continue;
            if(d.depth>2&&zc-root.bottom<extent){
                int room=int(sides[lines[d.line].sidenum[d.side]].sector-sectors);
                float floor=floorZ(&sectors[room]);
                if(std::abs(root.bottom-floor)<.01f){
                    ImpactDent flat=d;flat.ceiling=false;
                    float tx=rdx/rlen,ty=rdy/rlen,bx=ty,by=-tx;
                    buildDentFlats(flat,{room,tx,ty,bx,by,-xc*tx-yc*ty,zc-floor-xc*bx-yc*by});
                }
            }
            auto faces=dentWallFaces(d,zc,extent);
            for(const auto &face:faces){
                const auto &span=face.span;auto &line=lines[face.line];auto &side=sides[line.sidenum[face.side]];auto *front=side.sector;
                auto *back=face.side?line.frontsector:line.backsector;
                float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<.01f)continue;
                if(dx*(camera.eye[1]-span.a.y)-dy*(camera.eye[0]-span.a.x)>0)continue;
                float center=d.u-face.base;
                float a=std::max(0.f,center-extent),b=std::min(len,center+extent);
                float low=std::max(span.bottom,zc-extent),high=std::min(span.top,zc+extent);if(b<=a||high<=low)continue;
                int texture=texturetranslation[span.texture];wallImage(texture);float anchor=ceilZ(front);
                if(face.section==0&&(line.flags&ML_DONTPEGBOTTOM))anchor=floorZ(front)+units(textureheight[span.texture]);
                if(face.section==1)anchor=(line.flags&ML_DONTPEGTOP)?ceilZ(front):ceilZ(back)+units(textureheight[span.texture]);
                if(face.section==2)anchor=(line.flags&ML_DONTPEGBOTTOM)?ceilZ(front):floorZ(back);
                anchor+=units(side.rowoffset);float offset=units(side.textureoffset),light=lighting(front);
                float sample=(a+b)*.5f;
                unsigned baked=d.depth>2?dentWallBaked(face.line,face.side,sample,(low+high)*.5f,front,span.a.x+dx*sample/len+dy/len,span.a.y+dy*sample/len-dx/len):dentBaked(xc+dy/len,yc-dx/len,zc,front);
                Point start=dentJoinOffset(face,false,faces),end=dentJoinOffset(face,true,faces);
                auto v=[&](float at,float z){
                    Point push=at<.001f?start:at>len-.001f?end:Point{dy/len*.08f,-dx/len*.08f};
                    return dentVertex(span.a.x+dx*at/len+push.x,span.a.y+dy*at/len+push.y,z,
                        offset+at,anchor-z,at+face.base-d.u,zc-z,d,light,baked);
                };
                if(d.depth>2)quad(decalBatches[-1-texture],v(a,high),v(b,high),v(b,low),v(a,low));
                else{
                    auto chip=[&](float at,float z){return dentScorchVertex(v(at,z),d,dy/len,-dx/len,0,1);};
                    quad(decalBatches[quakeMark::image(d)],chip(a,high),chip(b,high),chip(b,low),chip(a,low));
                }
                if(d.depth>2){
                    auto soot=[&](float at,float z){return dentScorchVertex(v(at,z),d,dy/len,-dx/len);};
                    quad(decalBatches[quakeMark::image(d)],soot(a,high),soot(b,high),soot(b,low),soot(a,low));
                }
            }
        }else{
            if(d.sector<0||d.sector>=numsectors||std::hypot(d.u-camera.eye[0],d.v-camera.eye[1])>1024)continue;
            if(d.depth>2){buildDentFlats(d,{d.sector,1,0,0,-1,-d.u,d.v});continue;}
            auto &room=sectors[d.sector];int pic=d.ceiling?room.ceilingpic:room.floorpic;
            if(pic==skyflatnum||(!d.ceiling&&sectorMist.size()>size_t(d.sector)&&sectorMist[d.sector].liquid))continue;
            int lump=firstflat+flattranslation[pic];lumpImage(lump,true);
            float z=(d.ceiling?ceilZ(&room)-.08f:floorZ(&room)+.08f),light=lighting(&room);
            unsigned baked=dentBaked(d.u,d.v,z+(d.ceiling?-1:1),&room);
            std::vector<Point> square={{d.u-extent,d.v-extent},{d.u+extent,d.v-extent},{d.u+extent,d.v+extent},{d.u-extent,d.v+extent}};
            auto v=[&](Point p){return dentVertex(p.x,p.y,z,p.x,-p.y,p.x-d.u,d.v-p.y,d,light,baked);};
            for(int leaf:sectorFloors[d.sector]){
                auto &bounds=floorBounds[leaf];if(bounds[2]<d.u-extent||bounds[0]>d.u+extent||bounds[3]<d.v-extent||bounds[1]>d.v+extent)continue;
                auto poly=floors[leaf];for(size_t n=0;n<4&&!poly.empty();++n){Point a=square[n],b=square[(n+1)%4];poly=clip(poly,a,{b.x-a.x,b.y-a.y},false);}
                for(size_t n=1;n+1<poly.size();++n)for(auto p:{poly[0],poly[n],poly[n+1]})decalBatches[quakeMark::image(d)].push_back(dentScorchVertex(v(p),d,0,0,d.ceiling?-1.f:1.f,1));
            }
        }
    }

}

#ifdef DOOM_TEST_DRIVER
extern "C" void I_CheckDentPixels(const unsigned char *bgra,int width,int height,int stride){
    const auto &camera=dentCaptureCamera;int checked=0;double worst=100;
    for(auto &d:impactDents){
        if(d.line<0||d.depth>2)continue;
        WallSpan span;if(!wallSpan(lines[d.line],d.side,d.section,span))continue;
        float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);
        float point[3]={span.a.x+dx*d.u/len,span.a.y+dy*d.u/len,span.anchor+d.v};
        float delta[3]={point[0]-camera.eye[0],point[1]-camera.eye[1],point[2]-camera.eye[2]};
        auto dot=[&](const float *v){return delta[0]*v[0]+delta[1]*v[1]+delta[2]*v[2];};
        float z=dot(camera.forward);if(z<=1)continue;
        float x=(1+dot(camera.right)*camera.projection[0]/z)*width*.5f;
        float y=(1-dot(camera.up)*camera.projection[1]/z)*height*.5f;
        float radius=d.radius*height*.5f*camera.projection[1]/z;
        double inside=0,outside=0;int ni=0,no=0;
        for(int yy=std::max(0,int(y-radius*2.2f));yy<std::min(height,int(y+radius*2.2f+1));++yy)
            for(int xx=std::max(0,int(x-radius*2.2f));xx<std::min(width,int(x+radius*2.2f+1));++xx){
                float r=std::hypot(xx+.5f-x,yy+.5f-y)/radius;auto p=bgra+yy*stride+xx*4;
                double brightness=.2126*p[2]+.7152*p[1]+.0722*p[0];
                if(r<.6f){inside+=brightness;++ni;}
                else if(r>1.8f&&r<2.2f){outside+=brightness;++no;}
            }
        if(!ni||!no||outside/no<8)continue;
        double ratio=inside/ni/(outside/no);worst=std::min(worst,ratio);++checked;
        if(ratio<.25)I_Error("Bullet dent became a black disc: brightness ratio %.3f",ratio);
    }
    if(checked<3)I_Error("Not enough lit bullet dents for colour regression");
    printf("PASS carved dent pixels: %d textured chips, minimum brightness %.3f of surrounding wall\n",checked,worst);
}
extern "C" int I_TestImpactDents(int visual){
    if(gamestate!=GS_LEVEL||!players[displayplayer].mo)return 0;
    auto saved=settings;auto old=impactDents;auto random=impactRandom;auto oldBatches=decalBatches;
    auto *mo=players[displayplayer].mo;int gameplayRandom=::prndindex;
    auto *world=SV_MapWorld();unsigned revision=world?world->revision():0;
    settings.breakableWalls=0;settings.fluidWeapons=0;settings.gunImpacts=0;settings.shootableLights=0;
    float x=units(mo->x),y=units(mo->y),z=units(players[displayplayer].viewz);
    dropOldLevelImpacts();impactDents.clear();
    if(!visual&&(!Settings{}.impactDents||Settings{}.breakableWalls))I_Error("Cosmetic impacts must default on, real destruction off");
    settings.impactDents=0;dentFlat(int(mo->subsector->sector-sectors),false,x,y,true);
    if(!impactDents.empty())I_Error("Disabled dents accepted a mark");
    settings.impactDents=1;
    if(!visual){
        quakeMark::prepare();
        for(int cell=0;cell<quakeMarkScorches+quakeMarkChips;++cell){
            const auto &pixels=images.at(-1-quakeMark::image(cell)).pixels;
            if(pixels.size()!=size_t(quakeMarkSize*quakeMarkSize*4))I_Error("Quake mark has wrong dimensions");
            int dark=0,bright=0,flecks=0;
            for(int y=0;y<quakeMarkSize;++y)for(int x=0;x<quakeMarkSize;++x){size_t at=(y*quakeMarkSize+x)*4;
                float factor=1+(int(pixels[at+1])-int(pixels[at+3]))/255.f;
                float radius=std::hypot((x+.5f)/quakeMarkSize*2-1,(y+.5f)/quakeMarkSize*2-1);
                if(factor<.7f)++dark;if(factor>1.015f)++bright;
                if(radius>.3f&&radius<.8f&&factor<.93f)++flecks;
                if((x==0||y==0||x==quakeMarkSize-1||y==quakeMarkSize-1)&&(pixels[at]||pixels[at+1]||pixels[at+2]||pixels[at+3]))I_Error("Quake mark has a visible square border");
            }
            if(!dark||(cell>=quakeMarkScorches&&(!bright||!flecks)))I_Error("Quake mark is missing its pit, dust halo or debris flecks");
        }
        if(quakeMark::pixels(3)!=images.at(-1-quakeMark::image(3)).pixels)I_Error("Quake chip generation is not deterministic");
        printf("PASS Quake impact marks: three scorches, five chip variants, cracks, dust halo/flecks, neutral borders and deterministic generation\n");
        auto source=*mo;source.z=source.floorz;
        for(int type:{MT_ROCKET,MT_TROOPSHOT,MT_HEADSHOT,MT_BRUISERSHOT,MT_FATSHOT,MT_TRACER,MT_ARACHPLAZ}){
            impactDents.clear();source.type=mobjtype_t(type);dentProjectile(&source);
            float scale=type==MT_ROCKET?1.f:.75f;
            if(impactDents.size()!=1||std::abs(impactDents[0].radius-14*scale)>.001f||std::abs(impactDents[0].depth-4*scale)>.001f)
                I_Error("Projectile cosmetic crater missing or incorrectly scaled: %d",type);
        }
        for(int type:{MT_PLASMA,MT_BFG,MT_PLAYER}){
            impactDents.clear();source.type=mobjtype_t(type);dentProjectile(&source);
            if(!impactDents.empty())I_Error("Unsupported projectile received monster crater");
        }
        // A pre-damage actor contact projects onto nearby ground, then consumes
        // the explosion notification so it cannot also mark a wall behind it.
        auto victim=*mo;source=*mo;source.height=8*FRACUNIT;source.target=mo;
        for(int type:{MT_ROCKET,MT_TROOPSHOT,MT_HEADSHOT,MT_BRUISERSHOT,MT_FATSHOT,MT_TRACER,MT_ARACHPLAZ}){
            source.type=mobjtype_t(type);source.z=source.floorz+32*FRACUNIT;impactDents.clear();
            projectileActorImpact(&source,&victim,source.x,source.y);dentProjectile(&source);
            if(type==MT_ROCKET){
                if(impactDents.size()!=1||impactDents[0].line!=-1||impactDents[0].ceiling)I_Error("Low rocket actor hit did not produce exactly one ground crater");
            }else if(!impactDents.empty())I_Error("Non-rocket actor hit projected a ground crater: %d",type);
            // Infighting has the same exclusion as hitting the player.
            auto infighting=victim;infighting.player=nullptr;infighting.type=MT_TROOP;impactDents.clear();
            projectileActorImpact(&source,&infighting,source.x,source.y);dentProjectile(&source);
            if(type!=MT_ROCKET&&!impactDents.empty())I_Error("Infighting fireball projected a crater: %d",type);
            source.z=source.floorz+96*FRACUNIT;impactDents.clear();
            projectileActorImpact(&source,&victim,source.x,source.y);dentProjectile(&source);
            if(!impactDents.empty())I_Error("High actor hit projected a crater onto a distant surface");
        }
        // Exercise the real blockmap collision, a lethal hit, and explosion.
        mobj_t *target=P_SpawnMobj(mo->x,mo->y,mo->floorz,MT_TROOP);bool spot=false;float nx=0,ny=0;
        for(int i=0;i<16&&!spot;++i){float a=i*float(doomPi)*2/16;nx=std::cos(a);ny=std::sin(a);
            fixed_t xx=mo->x+fixed_t(nx*64*FRACUNIT),yy=mo->y+fixed_t(ny*64*FRACUNIT);
            auto *room=R_PointInSubsector(xx,yy)->sector;WallHit wall;
            if(room->ceilingheight-room->floorheight<64*FRACUNIT||!P_CheckPosition(target,xx,yy)||
               firstSolidWall(units(mo->x),units(mo->y),units(room->floorheight)+36,nx,ny,0,64,wall))continue;
            P_UnsetThingPosition(target);target->x=xx;target->y=yy;target->z=room->floorheight;P_SetThingPosition(target);spot=true;
        }
        if(!spot)I_Error("No clear actor-impact fixture near map start");
        target->health=1;int oldCheats=players[displayplayer].cheats,oldKills=players[displayplayer].killcount;
        players[displayplayer].cheats|=CF_GODMODE;
        auto *rocket=P_SpawnMobj(target->x-fixed_t(nx*32*FRACUNIT),target->y-fixed_t(ny*32*FRACUNIT),target->z+32*FRACUNIT,MT_ROCKET);
        rocket->target=mo;rocket->momx=fixed_t(nx*20*FRACUNIT);rocket->momy=fixed_t(ny*20*FRACUNIT);
        impactDents.clear();
        if(P_TryMove(rocket,target->x,target->y)||target->health>0)I_Error("Real projectile did not lethally hit the monster");
        if(impactDents.size()!=1||impactDents[0].line!=-1)I_Error("Lethal actor collision lost its ground crater");
        P_ExplodeMissile(rocket);
        if(impactDents.size()!=1||impactDents[0].line!=-1)I_Error("Actor explosion duplicated the ground crater or marked a wall behind it");
        P_RemoveMobj(rocket);P_RemoveMobj(target);players[displayplayer].cheats=oldCheats;players[displayplayer].killcount=oldKills;
        gameplayRandom=::prndindex; // The fixture's intentional damage/explosion uses gameplay RNG.
        impactDents.clear();
        puts("PASS actor ground craters: rockets only, player and infighting exclusions, direct surface fireballs retained, lethal native collision and no phantom wall crater");
        settings.impactDents=0;source.type=MT_TROOPSHOT;dentProjectile(&source);
        if(!impactDents.empty())I_Error("Disabled monster cosmetic craters still active");
        settings.impactDents=1;settings.breakableWalls=1;dentProjectile(&source);
        if(!impactDents.empty())I_Error("Monster cosmetic craters overlapped real destruction");
        settings.breakableWalls=0;impactDents.clear();
        puts("PASS monster cosmetic craters: six projectile types at 75 percent rocket size, supported types and mode guards");
    }
    int tested=0;
    if(visual){
        if(std::getenv("DOOM_TEST_DENT_SAVED_VIEW")){
            float angle=float(mo->angle*(2.0*doomPi/4294967296.0));WallHit hit;
            if(!firstSolidWall(x,y,z,std::cos(angle),std::sin(angle),0,512,hit))I_Error("Saved view has no wall ahead");
            WallSpan span;if(!wallSpan(lines[hit.line],hit.side,hit.section,span))I_Error("Saved view wall has no span");
            float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);
            float along=((x+std::cos(angle)*hit.t-span.a.x)*dx+(y+std::sin(angle)*hit.t-span.a.y)*dy)/len;
            dentWall(hit.line,hit.side,hit.section,along,z-span.anchor,true);
            printf("Saved crater: line %d side %d distance %.1f\n",hit.line,hit.side,hit.t);
            return 1;
        }
        if(std::getenv("DOOM_TEST_DENT_FLOOR_SEAM_VIEW")){
            for(int i=0;i<numlines;++i){auto &line=lines[i];
                if(!line.frontsector||!line.backsector)continue;
                float height=floorZ(line.frontsector)-floorZ(line.backsector);if(height<8||height>32)continue;
                float dx=units(line.v2->x-line.v1->x),dy=units(line.v2->y-line.v1->y),len=std::hypot(dx,dy);if(len<64)continue;
                float mx=(units(line.v1->x)+units(line.v2->x))*.5f,my=(units(line.v1->y)+units(line.v2->y))*.5f;
                // Camera on the lower side shows both the top and riser.
                float px=mx-dy/len*70,py=my+dx/len*70;
                if(!P_TeleportMove(mo,fixed_t(px*FRACUNIT),fixed_t(py*FRACUNIT)))continue;
                mo->z=mo->floorz;players[displayplayer].viewz=mo->z+players[displayplayer].viewheight;
                mo->angle=angle_t(int64_t((std::atan2(my-py,mx-px)+.18f)/doomPi*2147483648.));pitch=tourpitch=-.45f;settings.look=1;freeaim=true;
                dentFlat(int(line.frontsector-sectors),false,mx+dy/len*3,my-dx/len*3,true);
                return 1;
            }
            I_Error("No floor step for crater wrapping capture");
        }
        if(std::getenv("DOOM_TEST_DENT_WALL_VIEW")){
            for(int i=0;i<numlines;++i)for(int side=0;side<2;++side){
                WallSpan span;if(!wallSpan(lines[i],side,0,span)||span.texture<=0||P_AnimatedWallProtected(i,side)||span.top-span.bottom<96)continue;
                bool redView=std::getenv("DOOM_TEST_DENT_RED_WALL_VIEW")!=nullptr;
                if(redView){auto mean=averageColor(wallImage(texturetranslation[span.texture]));
                    if(mean[0]<.15f||mean[0]<mean[1]*1.8f||mean[0]<mean[2]*1.8f)continue;
                }else if(span.texture!=R_TextureNumForName((char*)"STARTAN3")&&span.texture!=R_TextureNumForName((char*)"GRAY1"))continue;
                float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<96)continue;
                float mx=(span.a.x+span.b.x)*.5f,my=(span.a.y+span.b.y)*.5f,px=mx+dy/len*80,py=my-dx/len*80;
                if(redView){px+=dx/len*48;py+=dy/len*48;}
                const bool seamView=std::getenv("DOOM_TEST_DENT_SEAM_VIEW")!=nullptr;
                if(seamView){
                    ImpactDent probe{i,side,0,-1,false,len-6,units(players[displayplayer].viewz)-span.anchor,14,4,0};
                    auto joins=dentWallFaces(probe,span.anchor+probe.v,probe.radius*1.65f);
                    auto next=std::find_if(joins.begin(),joins.end(),[&](const DentWallFace &f){return f.line!=i&&std::abs(f.base-len)<.01f;});
                    if(next==joins.end())continue;
                    float nx=next->span.b.x-next->span.a.x,ny=next->span.b.y-next->span.a.y,nlen=std::hypot(nx,ny);
                    if(std::abs((dx*nx+dy*ny)/(len*nlen))>.95f)continue;
                    mx=span.b.x;my=span.b.y;px=mx+(dy/len+ny/nlen)*64;py=my-(dx/len+nx/nlen)*64;
                }
                if(!P_TeleportMove(mo,fixed_t(px*FRACUNIT),fixed_t(py*FRACUNIT)))continue;
                mo->z=mo->floorz;players[displayplayer].viewz=mo->z+players[displayplayer].viewheight;
                mo->angle=angle_t(int64_t(std::atan2(my-py,mx-px)/doomPi*2147483648.));
                float height=units(players[displayplayer].viewz)-span.anchor;
                for(int n=-2;n<=2;++n)dentWall(i,side,0,len*.5f+n*12,height-10,false);
                dentWall(i,side,0,seamView?len-6:len*.5f,seamView?height:height+30,true);
                if(std::getenv("DOOM_TEST_DENT_LIGHT_VIEW"))I_Render3DToggleFlashlight();
                return 1;
            }
            I_Error("No tech wall for carved dent capture");
        }

        float a=float(mo->angle*(2.0*doomPi/4294967296.0));
        float fx=x+std::cos(a)*64,fy=y+std::sin(a)*64;
        int room=int(R_PointInSubsector(fixed_t(fx*FRACUNIT),fixed_t(fy*FRACUNIT))->sector-sectors);
        dentFlat(room,false,fx,fy,true);dentFlat(room,false,fx-26,fy-12,false);
        WallHit hit;if(firstSolidWall(x,y,z,std::cos(a),std::sin(a),0,256,hit)){
            WallSpan span;if(wallSpan(lines[hit.line],hit.side,hit.section,span)){
                float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);
                float along=((x+std::cos(a)*hit.t-span.a.x)*dx+(y+std::sin(a)*hit.t-span.a.y)*dy)/len;
                dentWall(hit.line,hit.side,hit.section,along,z-span.anchor,true);
                dentWall(hit.line,hit.side,hit.section,along+24,z-span.anchor-14,false);
            }
        }
        return 1;
    }
    for(int i=0;i<numlines&&!tested;++i)for(int side=0;side<2&&!tested;++side){
        WallSpan span;if(lines[i].sidenum[side]<0||P_AnimatedWallProtected(i,side)||!wallSpan(lines[i],side,0,span)||span.texture<=0||span.top-span.bottom<48)continue;
        float fx=(span.a.x+span.b.x)*.5f,fy=(span.a.y+span.b.y)*.5f,fz=(span.bottom+span.top)*.5f;
        size_t before=impactDents.size();int flags=lines[i].flags;
        wallImpact(&lines[i],side,fixed_t(fx*FRACUNIT),fixed_t(fy*FRACUNIT),fixed_t(fz*FRACUNIT));
        if(impactDents.size()!=before+1||lines[i].flags!=flags)I_Error("Bullet dent did not remain cosmetic");
        Uniforms camera{};float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);
        camera.eye[0]=fx+dy/len*32;camera.eye[1]=fy-dx/len*32;camera.eye[2]=fz;
        for(auto &b:decalBatches)b.second.clear();buildImpactDents(camera);
        bool found=false;for(auto &b:decalBatches)for(auto &v:b.second)if(quakeMarkMaterial(b.first)){
            if(b.first!=quakeMark::image(impactDents.back())||v.mode!=MODE_RGBA_EFFECT)I_Error("Bullet did not use the QuakeVR material-modulating chip");found=true;
        }
        if(!found)I_Error("Wall dent geometry missing");tested=1;
    }
    if(!tested)I_Error("No testable wall for impact dents");
    int seams=0,corners=0;
    for(int i=0;i<numlines;++i)for(int side=0;side<2;++side){
        if(lines[i].sidenum[side]<0)continue;WallSpan span;
        if(!wallSpan(lines[i],side,0,span)||span.texture<=0||span.top-span.bottom<48||P_AnimatedWallProtected(i,side))continue;
        float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<2)continue;
        ImpactDent probe{i,side,0,-1,false,len-.25f,(span.top+span.bottom)*.5f-span.anchor,14,4,0};
        float z=span.anchor+probe.v;auto faces=dentWallFaces(probe,z,probe.radius*1.65f);
        for(auto &face:faces)if(face.line!=i&&std::abs(face.base-len)<.01f){
            ++seams;float nx=face.span.b.x-face.span.a.x,ny=face.span.b.y-face.span.a.y,nlen=std::hypot(nx,ny);
            if((dx*nx+dy*ny)/(len*nlen)<.95f)++corners;
            float qSource=len-probe.u,qNext=face.base-probe.u;
            if(std::abs(qSource-qNext)>.001f)I_Error("Rocket crater phase jumped at a linedef");
            auto rootPush=dentJoinOffset(faces.front(),true,faces),nextPush=dentJoinOffset(face,false,faces);
            if(std::hypot(span.b.x+rootPush.x-face.span.a.x-nextPush.x,span.b.y+rootPush.y-face.span.a.y-nextPush.y)>.01f)I_Error("Rocket crater has a gap at a corner");
        }
        auto sootA=dentScorchVertex(dentVertex(0,0,0,0,0,3,-2,probe,1,0),probe,1,0);
        auto sootB=dentScorchVertex(dentVertex(10,20,0,40,50,3,-2,probe,1,0),probe,0,1);
        if(sootA.u!=sootB.u||sootA.v!=sootB.v||sootA.mode!=MODE_RGBA_EFFECT||sootA.light!=.5f)
            I_Error("Wall scorch lost continuous crater coordinates or partial opacity");
        probe.depth=.9f;probe.radius=1.8f;if(dentWallFaces(probe,z,3).size()!=1)I_Error("Bullet rendering changed by rocket seam fix");
        auto wallBlast=probe;wallBlast.depth=4;auto floorBlast=wallBlast;floorBlast.line=-1;
        if(dentVertex(0,0,0,0,0,0,0,wallBlast,1,0).blue!=dentVertex(0,0,0,0,0,0,0,floorBlast,1,0).blue)I_Error("Wall/floor rockets use different crater profiles");
    }
    int flatSeams=0,steps=0;
    for(int i=0;i<numlines;++i){
        auto &line=lines[i];if(!line.frontsector||!line.backsector||line.frontsector==line.backsector)continue;
        int room=int(line.frontsector-sectors);if(!dentFlatAllowed(room,false)||!dentFlatAllowed(int(line.backsector-sectors),false))continue;
        if(std::min(ceilZ(line.frontsector),ceilZ(line.backsector))<=std::max(floorZ(line.frontsector),floorZ(line.backsector)))continue;
        float x=(units(line.v1->x)+units(line.v2->x))*.5f,y=(units(line.v1->y)+units(line.v2->y))*.5f;
        float height=std::abs(floorZ(line.frontsector)-floorZ(line.backsector));if(height>48)continue;
        ImpactDent probe{-1,0,2,room,false,x,y,32,4,123};
        for(auto &b:decalBatches)b.second.clear();
        int count=buildDentFlats(probe,{room,1,0,0,-1,-x,y});
        if(count<2)I_Error("Floor crater stopped at open neighbouring sector %d",i);
        ++flatSeams;
        bool wall=false;
        if(height>0){
            for(auto &batch:decalBatches)if(batch.first<0&&!batch.second.empty())wall=true;
            if(wall)++steps;
        }
        auto soot=decalBatches.find(quakeMark::image(probe));int flats=0,risers=0;
        if(soot==decalBatches.end())I_Error("Floor crater has no scorch layer");
        for(const auto &v:soot->second){
            if(v.mode!=MODE_RGBA_EFFECT||v.red!=v.light||v.green!=v.light||v.blue!=v.light)I_Error("Scorch lost its texture-preserving modulation strength");
            if(v.light==.8f)++flats;else if(v.light==.5f)++risers;else I_Error("Scorch opacity differs from floor/wall settings");
        }
        if(!flats||(height>0&&wall&& !risers))I_Error("Scorch did not wrap over a floor or exposed step");
        if(count>64)I_Error("Floor crater traversal exceeded cap");
    }
    if(!flatSeams||!steps)I_Error("Floor crater tests missed sector joins or step faces");
    printf("PASS floor crater wrapping: %d sector joins, %d textured steps, bounded traversal\n",flatSeams,steps);
    if(!seams||!corners)I_Error("No connected seams/corners exercised by rocket crater test");
    printf("PASS rocket crater seams: %d joins, %d corners, continuous coordinates and shared floor/wall profile\n",seams,corners);
    dentFlat(int(mo->subsector->sector-sectors),false,x,y,true);
    if(impactDents.back().radius<=10||impactDents.back().depth<=2)I_Error("Blast crater is not larger than bullets");
    settings.breakableWalls=1;size_t before=impactDents.size();dentFlat(int(mo->subsector->sector-sectors),false,x,y,true);
    if(impactDents.size()!=before)I_Error("Visual dents overlapped real destruction");settings.breakableWalls=0;
    size_t count=impactDents.size();dentFlat(int(mo->subsector->sector-sectors),false,x,y,true);
    if(impactDents.size()!=count)I_Error("Repeated blast layered duplicate craters");
    for(int n=0;n<400;++n)dentFlat(int(mo->subsector->sector-sectors),false,x+n*8,y,n%4==0);
    if(impactDents.size()!=256)I_Error("Dent budget exceeded");
    if((world&&world->revision()!=revision)||prndindex!=gameplayRandom)I_Error("Cosmetic dent changed gameplay/solid state");
    impactDents=std::move(old);impactRandom=random;decalBatches=std::move(oldBatches);settings=saved;
    puts("PASS carved impact dents: source wall texture, bullet/blast sizes, disabled/real-destruction guards, solid collision untouched, bounded 256 marks");return 1;
}
#endif
