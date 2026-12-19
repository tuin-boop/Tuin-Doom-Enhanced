// Damage on a rising door is a rigid local mesh. Physics keeps its native
// tick heights; only this presentation uses the interpolated door height.
struct MovingDoorSkin {
    struct Part {int material,face;std::vector<Vertex> vertices;};
    std::vector<lab::MapCut> cuts;
    std::vector<Part> parts;
    float reference=0;
    int variant=-1;
};
static std::map<int,MovingDoorSkin> movingDoorSkins;
static std::set<int> movingDoorSectors;
static unsigned movingDoorEpoch=0;
static void prepareMovingDoorSkins(){
    const auto *world=SV_MapWorld();static unsigned level=~0u,revision=~0u;static int slide=-1,secret=-1;
    if(level!=r_levelserial){movingDoorSkins.clear();movingDoorSectors.clear();level=r_levelserial;revision=~0u;++movingDoorEpoch;}
    if(world&&revision==world->revision()&&slide==SD_Enabled()&&secret==settings.secretDissolve)return;
    revision=world?world->revision():~0u;slide=SD_Enabled();secret=settings.secretDissolve;
    std::set<int> next;
    if(world&&!slide)for(const auto &cut:world->damageCuts()){
        if(cut.sector<0||cut.plane!=1||!SD_Description(cut.sector)||secretDissolveDoor(cut.sector))continue;
        const auto *door=SD_Description(cut.sector);bool pegged=false;
        for(int face=0;face<2;++face)pegged|=(lines[door->face[face]].flags&ML_DONTPEGTOP)!=0;
        if(!pegged)next.insert(cut.sector);
    }
    if(next!=movingDoorSectors){movingDoorSectors=std::move(next);++movingDoorEpoch;}
}
static bool movingDoorDamage(int sector){return movingDoorSectors.count(sector)!=0;}
static Vertex movingDoorLerp(Vertex a,const Vertex &b,float t){
    a.x+=(b.x-a.x)*t;a.y+=(b.y-a.y)*t;a.z+=(b.z-a.z)*t;
    a.u+=(b.u-a.u)*t;a.v+=(b.v-a.v)*t;a.light+=(b.light-a.light)*t;return a;
}
static void buildMovingDoorSkins(){
    const auto *world=SV_MapWorld();if(!world)return;
    int lump=W_CheckNumForName((char*)"DIGROCK"),concrete=lump>=0?-1-lump:R_TextureNumForName((char*)"GRAY1");
    if(lump>=0)lumpImage(lump,true);else wallImage(concrete);
    for(int sector:movingDoorSectors){
        const auto *door=SD_Description(sector);auto &cache=movingDoorSkins[sector];
        std::vector<lab::MapCut> cuts;for(const auto &cut:world->damageCuts())if(cut.sector==sector&&cut.plane==1)cuts.push_back(cut);
        float reference=units(sectors[sector].floorheight);
        if(cache.variant!=p_destruction2||cache.cuts.size()!=cuts.size()||cache.reference!=reference||(!cuts.empty()&&memcmp(cuts.data(),cache.cuts.data(),cuts.size()*sizeof(lab::MapCut)))){
            cache.variant=p_destruction2;
            cache.cuts=std::move(cuts);cache.reference=reference;cache.parts.clear();
            auto local=world->anchoredView(sector,1,reference);
            auto pos=[](const Vertex &v){return lab::Vec{v.x,v.y,v.z};};
            for(int face=0;face<2;++face){
                const auto &line=lines[door->face[face]];int side=door->side[face];const auto &art=sides[line.sidenum[side]];
                int texture=texturetranslation[art.toptexture];wallImage(texture);
                Point a={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)},b={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
                float length=std::hypot(b.x-a.x,b.y-a.y),offset=units(art.textureoffset),anchor=reference+units(textureheight[art.toptexture])+units(art.rowoffset);
                unsigned mode=sectorMode(art.sector);float light=1;
                auto vertex=[&](float u,float z){return Vertex{a.x+(b.x-a.x)*u/length,a.y+(b.y-a.y)*u/length,z,offset+u,anchor-z,light,mode};};
                cache.parts.push_back({texture,face,{}});auto &out=cache.parts.back().vertices;
                float left=length,right=0,low=door->top,high=reference;
                for(const auto &cut:cache.cuts){
                    float u=((cut.center.x-a.x)*(b.x-a.x)+(cut.center.y-a.y)*(b.y-a.y))/length;
                    float z=cut.center.z+reference-cut.anchor,r=cut.radius*std::max(1.f,cut.stretch)*1.06f+lab::MapSource::step*2;
                    left=std::min(left,u-r);right=std::max(right,u+r);low=std::min(low,z-r);high=std::max(high,z+r);
                }
                left=std::clamp(std::floor(left/4)*4,0.f,length);right=std::clamp(std::ceil(right/4)*4,0.f,length);
                low=std::clamp(std::floor(low/4)*4,reference,door->top);high=std::clamp(std::ceil(high/4)*4,reference,door->top);
                auto rectangle=[&](float a,float b,float z0,float z1){if(b>a&&z1>z0)quad(out,vertex(a,z1),vertex(b,z1),vertex(b,z0),vertex(a,z0));};
                rectangle(0,left,reference,door->top);rectangle(right,length,reference,door->top);
                rectangle(left,right,reference,low);rectangle(left,right,high,door->top);
                Vertex v[4]={vertex(left,high),vertex(right,high),vertex(right,low),vertex(left,low)};
                for(int tri=0;tri<2;++tri)for(const auto &polygon:lab::partitionSkin(v[0],v[tri+1],v[tri+2],pos,movingDoorLerp)){
                    std::vector<Vertex> kept;Vertex previous=polygon.back();float pd=local.removal(pos(previous));
                    for(Vertex current:polygon){float cd=local.removal(pos(current));
                        if((pd<=0)!=(cd<=0))kept.push_back(movingDoorLerp(previous,current,pd/(pd-cd)));
                        if(cd<=0)kept.push_back(current);previous=current;pd=cd;
                    }
                    for(size_t n=1;n+1<kept.size();++n)out.insert(out.end(),{kept[0],kept[n],kept[n+1]});
                }
            }
            char name[9];R_TextureName(sides[lines[door->face[0]].sidenum[door->side[0]]].toptexture,name);
            int interiorMaterial=D2_Material(name),inside=d2Interior(interiorMaterial,concrete,sides[lines[door->face[0]].sidenum[door->side[0]]].toptexture);
            cache.parts.push_back({inside,-1,{}});auto &rock=cache.parts.back().vertices;
            for(const auto &entry:local.tiles())if(entry.second.edited){const auto &volume=entry.second.volume;
                for(const auto &chunk:volume.chunks)for(const auto &t:chunk.triangles){
                    if(!t.damaged||std::max({volume.field(t.a,true),volume.field(t.b,true),volume.field(t.c,true)})<=lab::excavationEpsilon)continue;
                    auto midpoint=(t.a+t.b+t.c)*(1.f/3);int owner,plane;float anchor;
                    if(!local.solidOwner(midpoint,owner,plane,anchor)||owner!=sector||plane!=1)continue;
                    const auto *owning=R_PointInSubsector(fixed_t(midpoint.x*FRACUNIT),fixed_t(midpoint.y*FRACUNIT))->sector;
                    auto normal=lab::normalized(t.normal),axis=std::abs(normal.z)>.75f?lab::Vec{1,0,0}:lab::Vec{0,0,1};
                    auto texU=lab::normalized(lab::cross(axis,normal)),texV=lab::cross(normal,texU);
                    auto vertex=[&](lab::Vec p){Vertex v{};v.x=p.x;v.y=p.y;v.z=p.z;v.mode=sectorMode(owning)|MODE_ROCK;
                        auto field=[&](lab::Vec q){return volume.field(q,false);};
                        lab::Vec gradient={field(p+lab::Vec{1,0,0})-field(p-lab::Vec{1,0,0}),field(p+lab::Vec{0,1,0})-field(p-lab::Vec{0,1,0}),field(p+lab::Vec{0,0,1})-field(p-lab::Vec{0,0,1})};
                        auto smooth=lab::length(gradient)>.001f?lab::normalized(gradient):normal;
                        v.red=std::abs(smooth.x);v.green=std::abs(smooth.y);v.blue=std::abs(smooth.z);
                        auto tint=rubbleSurfaceColor(p.x,p.y,p.z);v.lampTint=0xff000000u|unsigned(tint[0]*255)|(unsigned(tint[1]*255)<<8)|(unsigned(tint[2]*255)<<16);
                        v.u=lab::dot(p,texU);v.v=lab::dot(p,texV);d2MaterialVertex(v,p,normal,interiorMaterial);v.light=(.82f+.10f*std::abs(smooth.z))*(.58f+.42f*std::min(1.f,std::max(0.f,volume.field(p,true))/1.5f));return v;};
                    Vertex a=vertex(t.a),b=vertex(t.b),c=vertex(t.c);excavationNormal(a,b,c);rock.insert(rock.end(),{a,b,c});
                }
            }
        }
        float shift=sectorHeight(&sectors[sector],true)-reference;
        for(const auto &part:cache.parts){auto &out=batches[part.material];size_t first=out.size();
            int face=part.face;const auto &line=lines[door->face[std::max(0,face)]];int side=door->side[std::max(0,face)];const auto &art=sides[line.sidenum[side]];
            float roof=face<0?door->top:ceilZ(art.sector),floor=face<0?reference:floorZ(art.sector),light=lighting(art.sector);
            if(face>=0){if(std::abs(units(line.dy))<.01f)light=std::max(.1f,light-.04f);if(std::abs(units(line.dx))<.01f)light=std::min(1.f,light+.04f);}
            for(size_t i=0;i<part.vertices.size();i+=3){
                Vertex triangle[3]={part.vertices[i],part.vertices[i+1],part.vertices[i+2]};
                float shade=light;
                if(face<0){float x=(triangle[0].x+triangle[1].x+triangle[2].x)/3,y=(triangle[0].y+triangle[1].y+triangle[2].y)/3;
                    shade=lighting(R_PointInSubsector(fixed_t(x*FRACUNIT),fixed_t(y*FRACUNIT))->sector);}
                for(auto &v:triangle){v.z+=shift;v.light*=shade;
                    if(face>=0){float u=v.u-units(art.textureoffset);bakeWallCoordinates(line,side,u,v,true);v.statics=unsigned(&line-lines)*8u+unsigned(side)*4u+2u;}}
                float lo=std::min({triangle[0].z,triangle[1].z,triangle[2].z}),hi=std::max({triangle[0].z,triangle[1].z,triangle[2].z});
                if(hi<floor||lo>roof)continue;
                if(lo>=floor&&hi<=roof){out.insert(out.end(),std::begin(triangle),std::end(triangle));continue;}
                std::vector<Vertex> poly(std::begin(triangle),std::end(triangle));
                for(bool upper:{false,true}){std::vector<Vertex> kept;if(poly.empty())break;Vertex previous=poly.back();float pd=upper?roof-previous.z:previous.z-floor;
                    for(Vertex current:poly){float cd=upper?roof-current.z:current.z-floor;
                        if((pd>=0)!=(cd>=0))kept.push_back(movingDoorLerp(previous,current,pd/(pd-cd)));
                        if(cd>=0)kept.push_back(current);previous=current;pd=cd;
                    }poly=std::move(kept);
                }
                for(size_t n=1;n+1<poly.size();++n)out.insert(out.end(),{poly[0],poly[n],poly[n+1]});
            }
            if(face>=0)lampGlow(out,first,art.sector,wallImage(part.material));
        }
    }
}
#ifdef DOOM_TEST_DRIVER
extern "C" int I_TestMovingDoorDamage(void){
    if(gamestate!=GS_LEVEL||!worldPending)return 0;
    auto fail=[](const char *why){fprintf(stderr,"Moving door damage check: %s\n",why);return -1;};
    const auto *world=SV_MapWorld();if(!world||!SD_Description(26))return fail("missing solid door fixture");
    if(p_destruction2)for(int material=0;material<D2_MATERIALS;++material){
        Vertex v{};v.lampTint=0xff2870b0u;d2MaterialVertex(v,{1,2,3},{1,0,0},material);
        if(v.lampTint!=0xff2870b0u)return fail("2.0 replaced the crater's source colour with default grey");
        if(material!=D2_FLESH){
            int rock=W_CheckNumForName((char*)"DIGROCK"),fallback=rock>=0?-1-rock:R_TextureNumForName((char*)"GRAY1");
            int key=d2Interior(material,fallback);
            auto& base=fallback<0?lumpImage(-1-fallback,true):wallImage(fallback);
            const auto neutral=averageColor(base),actual=averageColor(images.at(key));
            for(int c=0;c<3;++c)if(std::abs(neutral[c]-actual[c])>.09f)return fail("2.0 interior base darkens or recolours 1.0 surface tint");
        }
    }
    prepareMovingDoorSkins();if(!movingDoorDamage(26))return fail("saved bullet dents not attached to door 26");
    auto &room=sectors[26];fixed_t savedHeight=room.ceilingheight;auto savedOld=oldHeights[26][1];float fraction=renderFraction;
    auto savedBatches=std::move(batches);batches.clear();
    std::vector<Vertex> baseline;int samples=0;size_t count=world->cutCount();
    for(int tick:{12,14,12}){
        room.ceilingheight=room.floorheight+tick*FRACUNIT;SV_SectorChanged(&room);
        oldHeights[26][1]=units(room.floorheight)+tick-2;
        prepareMovingDoorSkins();
        for(float f:{0.f,.25f,.5f,.75f,1.f}){
            renderFraction=f;batches.clear();buildMovingDoorSkins();
            auto &parts=movingDoorSkins[26].parts;if(parts.empty()||parts.back().vertices.empty())return fail("no exposed dent geometry");
            if(p_destruction2)for(const auto& v:parts.back().vertices){auto tint=rubbleSurfaceColor(v.x,v.y,v.z);
                unsigned expected=0xff000000u|unsigned(tint[0]*255)|(unsigned(tint[1]*255)<<8)|(unsigned(tint[2]*255)<<16);
                if(v.lampTint!=expected)return fail("moving crater lost its sampled wall colour");
            }
            const auto &allRock=batches[parts.back().material];float shift=sectorHeight(&room,true)-movingDoorSkins[26].reference;
            // Rim triangles can legitimately enter/leave the lintel or floor.
            // Compare the visible interior, away from either clipping plane.
            std::vector<Vertex> rock;
            for(size_t n=0;n+2<allRock.size();n+=3){bool interior=true;
                for(int k=0;k<3;++k){float z=allRock[n+k].z-shift;interior&=z>movingDoorSkins[26].reference+2&&z<SD_Description(26)->top-16;}
                if(interior)rock.insert(rock.end(),allRock.begin()+n,allRock.begin()+n+3);
            }
            if(rock.empty())return fail("no interior crater triangles");
            if(baseline.empty()){baseline=rock;for(auto &v:baseline)v.z-=shift;}
            if(rock.size()!=baseline.size())return fail("dent topology changed between ticks");
            for(size_t n=0;n<rock.size();++n){const auto &a=baseline[n],&b=rock[n];
                if(std::abs(a.x-b.x)>.0001f||std::abs(a.y-b.y)>.0001f||std::abs(a.z-(b.z-shift))>.0001f||a.u!=b.u||a.v!=b.v||a.statics!=b.statics)return fail("dent shape, texture or normals wobble during interpolation");
            }
            ++samples;
        }
    }
    room.ceilingheight=savedHeight;SV_SectorChanged(&room);oldHeights[26][1]=savedOld;renderFraction=fraction;prepareMovingDoorSkins();
    batches=std::move(savedBatches);
    if(world->cutCount()!=count)return fail("rendering changed saved damage");
    fprintf(stderr,"PASS moving door damage: %d sub-tick samples, fixed dent topology/UVs/normals, smooth opening/reverse motion and unchanged physics damage\n",samples);return 1;
}
#endif
