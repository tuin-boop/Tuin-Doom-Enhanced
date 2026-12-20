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
static void dentWall(int line,int side,int section,float along,float relativeZ,bool blast){
    if(!dentsEnabled()||line<0||line>=numlines||P_AnimatedWallProtected(line,side))return;
    keepDent({line,side,section,-1,false,along,relativeZ,blast?14.f:1.8f,blast?4.f:.9f,0});
}
void dentFlat(int sector,bool ceiling,float x,float y,bool blast){
    if(!dentsEnabled()||sector<0||sector>=numsectors)return;
    int pic=ceiling?sectors[sector].ceilingpic:sectors[sector].floorpic;
    if(pic==skyflatnum||(!ceiling&&sectorMist.size()>size_t(sector)&&sectorMist[sector].liquid))return;
    keepDent({-1,0,blast?2:0,sector,ceiling,x,y,blast?14.f:1.8f,blast?4.f:.9f,0});
}
static void dentRocket(const mobj_t *mo){
    if(!dentsEnabled()||!mo||mo->type!=MT_ROCKET)return;
    dropOldLevelImpacts();
    float x=units(mo->x),y=units(mo->y),z=units(mo->z),h=units(mo->height);
    bool ceiling=z+h>=units(mo->ceilingz)-2;
    if(ceiling||z<=units(mo->floorz)+2){dentFlat(int(mo->subsector->sector-sectors),ceiling,x,y,true);return;}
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
    dentWall(hit.line,hit.side,hit.section,along,z+h*.5f+vz/len*hit.t-span.anchor,true);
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
static int fluidImage(int mask);
// Reuse the existing rocket scorch mask over wall blasts. Its coordinates
// follow the same unwrapped crater space, including adjoining linedefs.
static Vertex dentScorchVertex(Vertex p,const ImpactDent &d,float nx,float ny){
    p.x+=nx*.02f;p.y+=ny*.02f;
    float extent=d.radius*1.65f;
    float u=.5f+p.sunU/(extent*2),v=.5f+p.sunV/(extent*2);
    p.u=((d.seed&1)?1-u:u)*78;p.v=v*84;
    p.mode=0;p.light=.5f;p.red=p.green=p.blue=0;
    return p;
}
static void buildImpactDents(const Uniforms &camera){
#ifdef DOOM_TEST_DRIVER
    dentCaptureCamera=camera;
#endif
    if(!dentsEnabled())return;
    for(const auto &d:impactDents){
        float extent=d.radius*1.65f;
        if(d.line>=0){
            if(d.line>=numlines)continue;
            WallSpan root;if(!wallSpan(lines[d.line],d.side,d.section,root))continue;
            float zc=root.anchor+d.v,rdx=root.b.x-root.a.x,rdy=root.b.y-root.a.y,rlen=std::hypot(rdx,rdy);if(rlen<1)continue;
            float xc=root.a.x+rdx*d.u/rlen,yc=root.a.y+rdy*d.u/rlen;
            if(std::hypot(xc-camera.eye[0],yc-camera.eye[1])>1024)continue;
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
                unsigned baked=d.depth>2?0:dentBaked(xc+dy/len,yc-dx/len,zc,front);
                Point start=dentJoinOffset(face,false,faces),end=dentJoinOffset(face,true,faces);
                auto v=[&](float at,float z){
                    Point push=at<.001f?start:at>len-.001f?end:Point{dy/len*.08f,-dx/len*.08f};
                    return dentVertex(span.a.x+dx*at/len+push.x,span.a.y+dy*at/len+push.y,z,
                        offset+at,anchor-z,at+face.base-d.u,zc-z,d,light,baked);
                };
                quad(decalBatches[-1-texture],v(a,high),v(b,high),v(b,low),v(a,low));
                if(d.depth>2){
                    auto soot=[&](float at,float z){return dentScorchVertex(v(at,z),d,dy/len,-dx/len);};
                    quad(decalBatches[fluidImage(5)],soot(a,high),soot(b,high),soot(b,low),soot(a,low));
                }
            }
        }else{
            if(d.sector<0||d.sector>=numsectors||std::hypot(d.u-camera.eye[0],d.v-camera.eye[1])>1024)continue;
            auto &room=sectors[d.sector];int pic=d.ceiling?room.ceilingpic:room.floorpic;
            if(pic==skyflatnum||(!d.ceiling&&sectorMist.size()>size_t(d.sector)&&sectorMist[d.sector].liquid))continue;
            int lump=firstflat+flattranslation[pic];lumpImage(lump,true);
            float z=(d.ceiling?ceilZ(&room)-.08f:floorZ(&room)+.08f),light=lighting(&room);
            unsigned baked=d.depth>2?0:dentBaked(d.u,d.v,z+(d.ceiling?-1:1),&room);
            std::vector<Point> square={{d.u-extent,d.v-extent},{d.u+extent,d.v-extent},{d.u+extent,d.v+extent},{d.u-extent,d.v+extent}};
            auto v=[&](Point p){return dentVertex(p.x,p.y,z,p.x,-p.y,p.x-d.u,d.v-p.y,d,light,baked);};
            for(int leaf:sectorFloors[d.sector]){
                auto &bounds=floorBounds[leaf];if(bounds[2]<d.u-extent||bounds[0]>d.u+extent||bounds[3]<d.v-extent||bounds[1]>d.v+extent)continue;
                auto poly=floors[leaf];for(size_t n=0;n<4&&!poly.empty();++n){Point a=square[n],b=square[(n+1)%4];poly=clip(poly,a,{b.x-a.x,b.y-a.y},false);}
                for(size_t n=1;n+1<poly.size();++n)for(auto p:{poly[0],poly[n],poly[n+1]})decalBatches[lump].push_back(v(p));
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
    if(!visual&&Settings{}.impactDents)I_Error("Cosmetic impact dents must default off");
    settings.impactDents=0;dentFlat(int(mo->subsector->sector-sectors),false,x,y,true);
    if(!impactDents.empty())I_Error("Disabled dents accepted a mark");
    settings.impactDents=1;
    int tested=0;
    if(visual){
        if(std::getenv("DOOM_TEST_DENT_WALL_VIEW")){
            for(int i=0;i<numlines;++i)for(int side=0;side<2;++side){
                WallSpan span;if(!wallSpan(lines[i],side,0,span)||span.texture<=0||P_AnimatedWallProtected(i,side)||span.top-span.bottom<96)continue;
                if(span.texture!=R_TextureNumForName((char*)"STARTAN3")&&span.texture!=R_TextureNumForName((char*)"GRAY1"))continue;
                float dx=span.b.x-span.a.x,dy=span.b.y-span.a.y,len=std::hypot(dx,dy);if(len<96)continue;
                float mx=(span.a.x+span.b.x)*.5f,my=(span.a.y+span.b.y)*.5f,px=mx+dy/len*80,py=my-dx/len*80;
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
        bool found=false;for(auto &b:decalBatches)for(auto &v:b.second)if(v.mode&MODE_IMPACT_DENT){
            if(b.first!=-1-texturetranslation[span.texture])I_Error("Dent did not sample its parent wall texture");found=true;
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
        if(sootA.u!=sootB.u||sootA.v!=sootB.v||sootA.mode||sootA.light!=.5f)
            I_Error("Wall scorch lost continuous crater coordinates or partial opacity");
        probe.depth=.9f;probe.radius=1.8f;if(dentWallFaces(probe,z,3).size()!=1)I_Error("Bullet rendering changed by rocket seam fix");
        auto wallBlast=probe;wallBlast.depth=4;auto floorBlast=wallBlast;floorBlast.line=-1;
        if(dentVertex(0,0,0,0,0,0,0,wallBlast,1,0).blue!=dentVertex(0,0,0,0,0,0,0,floorBlast,1,0).blue)I_Error("Wall/floor rockets use different crater profiles");
    }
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
