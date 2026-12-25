// Original IWAD textures supply the exposed materials; no external texture
// pack is required. Brick courses remain horizontal on sloping fractures.
static int d2Interior(int material,int fallback,int source=-1){
    if(!p_destruction2)return fallback;
    // Exposed living tissue retains the source colour/pattern, but not its
    // animated texture translation or scrolling offset: the cavity is fixed.
    if(material==D2_FLESH&&source>0&&source<numtextures){wallImage(source);return source;}
    int texture=R_CheckTextureNumForName((char*)D2_InsideTexture(material));
    if(texture<0){const char *names[]={"GRAY1","METAL","STONE2","BROWN96","WOOD1"};
        for(const char *name:names){texture=R_CheckTextureNumForName((char*)name);if(texture>=0)break;}}
    if(texture<0)return fallback;
    // rubbleSurfaceColor is calibrated against 1.0's neutral DIGROCK base.
    // Applying that tint to raw METAL/GRAY1 multiplies in their dark/green
    // albedo a second time. Keep their pattern as restrained neutral relief,
    // balanced to the same base that the surface-colour sampler expects.
    const int key=-0x34000000-texture;
    if(!images.count(key)){
        auto& pattern=wallImage(texture);
        int rock=W_CheckNumForName((char*)"DIGROCK");
        auto& reference=rock>=0?lumpImage(rock,true):wallImage(R_TextureNumForName((char*)"GRAY1"));
        auto neutral=averageColor(reference);
        const byte* palette=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
        auto luma=[](float r,float g,float b){return .2126f*r+.7152f*g+.0722f*b;};
        double mean=0;size_t count=0;
        for(size_t p=0;p+1<pattern.pixels.size();p+=2)if(pattern.pixels[p+1]){
            const auto* rgb=palette+3*pattern.pixels[p];mean+=luma(rgb[0]/255.f,rgb[1]/255.f,rgb[2]/255.f);++count;
        }
        mean=count?mean/count:.5;
        byte lookup[256];
        for(int p=0;p<256;++p){const auto* rgb=palette+3*p;
            float detail=std::clamp(luma(rgb[0]/255.f,rgb[1]/255.f,rgb[2]/255.f)/std::max(.02f,float(mean)),.75f,1.25f);
            float best=1e30f;int nearest=0;
            for(int q=0;q<256;++q){float error=0;for(int c=0;c<3;++c){float delta=palette[3*q+c]/255.f-neutral[c]*detail;error+=delta*delta;}
                if(error<best){best=error;nearest=q;}}
            lookup[p]=byte(nearest);
        }
        auto pixels=pattern.pixels;for(size_t p=0;p+1<pixels.size();p+=2){pixels[p]=lookup[pixels[p]];pixels[p+1]=255;}
        images.emplace(key,upload(pattern.width,pattern.height,pixels.data(),0,0,nullptr,nullptr,nullptr,true));
    }
    return key;
}
// Private, immutable worker result used only while staging crater vertices.
static const lab::MapWorld *d2MaterialWorldOverride=nullptr;
static int d2SurfaceMaterial(lab::Vec p,lab::Vec normal,int *texture=nullptr){
    static unsigned serial=~0u,revision=~0u;
    static std::map<std::array<int,4>,std::pair<int,int>> cache;
    static std::map<std::array<float,6>,std::pair<int,int>> sourceMaterials;
    struct Source {lab::Vec center,normal;float radius,stretch;int material,texture;};
    static std::vector<Source> sources;
    const auto *world=d2MaterialWorldOverride?d2MaterialWorldOverride:SV_MapWorld();
    static const lab::MapWorld *materialWorld=nullptr;
    if(materialWorld!=world||serial!=r_levelserial||revision!=(world?world->revision():0)){
        if(serial!=r_levelserial)sourceMaterials.clear();
        materialWorld=world;serial=r_levelserial;revision=world?world->revision():0;cache.clear();sources.clear();
        if(world)for(const auto &cut:world->damageCuts()){
            if(lab::length(cut.capNormal)<.5f)continue;
            auto origin=cut.capOrigin,center=cut.center;
            if(cut.sector>=0&&cut.sector<numsectors){float shift=units(cut.plane?sectors[cut.sector].ceilingheight:sectors[cut.sector].floorheight)-cut.anchor;origin.z+=shift;center.z+=shift;}
            std::array<float,6> key={origin.x,origin.y,origin.z,cut.capNormal.x,cut.capNormal.y,cut.capNormal.z};
            auto found=sourceMaterials.find(key);int tex=-1,material;
            if(found!=sourceMaterials.end()){material=found->second.first;tex=found->second.second;}
            else {material=D2_Surface(origin.x,origin.y,origin.z,-cut.capNormal.x,-cut.capNormal.y,-cut.capNormal.z,&tex);
                if(sourceMaterials.size()>16384)sourceMaterials.clear();sourceMaterials[key]={material,tex};}
            sources.push_back({center,cut.capNormal,cut.radius,std::max(.01f,cut.stretch),material,tex});
        }
    }
    int axis=std::abs(normal.z)>.7f?(normal.z>0?4:5):std::abs(normal.x)>std::abs(normal.y)?0:2;
    std::array<int,4> key{int(std::floor(p.x/16)),int(std::floor(p.y/16)),int(std::floor(p.z/16)),axis};
    auto found=cache.find(key);if(found!=cache.end()){if(texture)*texture=found->second.second;return found->second.first;}
    int tex=-1,material=-1;float best=1e30f;
    for(const auto &source:sources){
        auto delta=p-source.center;float along=lab::dot(delta,source.normal);
        auto across=delta-source.normal*along;
        float distance=std::sqrt(lab::dot(across,across)+along*along/(source.stretch*source.stretch))/std::max(1.f,source.radius);
        float score=std::abs(distance-1.f);
        if(score<best){best=score;material=source.material;tex=source.texture;}
    }
    if(material<0)material=D2_Surface(p.x,p.y,p.z,normal.x,normal.y,normal.z,&tex);
    if(texture)*texture=tex;
    if(cache.size()>32768)cache.clear();cache[key]={material,tex};return material;
}
static void d2MaterialVertex(Vertex &v,lab::Vec p,lab::Vec normal,int material){
    if(!p_destruction2)return;
    if(material==D2_BRICK||material==D2_WOOD||material==D2_METAL){v.u=std::abs(normal.x)>std::abs(normal.y)?p.y:p.x;v.v=-p.z;}
    // Keep the sampled surface tint, as in 1.0. Clearing it to white made
    // concrete/metal interiors turn default grey when 2.0 was enabled.
}
static void buildD2Fragments(const GeometryView &view){
    if(!p_destruction2)return;int count=0;const auto *fragments=SV_D2Fragments(&count);
    static constexpr int faces[6][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
    for(int n=0;n<count;++n){const auto &f=fragments[n];float fraction=std::clamp(renderFraction,0.f,1.f);
        lab::Vec p{f.previous[0]+(f.position[0]-f.previous[0])*fraction,f.previous[1]+(f.position[1]-f.previous[1])*fraction,f.previous[2]+(f.position[2]-f.previous[2])*fraction};
        const float radius=lab::length({f.half[0],f.half[1],f.half[2]});
        const lab::Vec extent{radius,radius,radius};
        if(!view.visible(p-extent,p+extent))continue;
        float angle=f.previousAngle+(f.angle-f.previousAngle)*fraction,ca=std::cos(angle),sa=std::sin(angle),cp=std::cos(angle*.7f),sp=std::sin(angle*.7f);
        const auto *room=R_PointInSubsector(fixed_t(p.x*FRACUNIT),fixed_t(p.y*FRACUNIT))->sector;float light=lighting(room);
        int inside=d2Interior(f.material,R_TextureNumForName((char*)"GRAY1"),f.texture);
        int skin=f.texture>0&&f.texture<numtextures?texturetranslation[f.texture]:inside;wallImage(skin);
        lab::Vec corners[8];for(int c=0;c<8;++c){float x=(c&1?1:-1)*f.half[0],y=(c&2?1:-1)*f.half[1],z=(c&4?1:-1)*f.half[2];
            float yy=y*cp-z*sp,zz=y*sp+z*cp;corners[c]=p+lab::Vec{x*ca-yy*sa,x*sa+yy*ca,zz};}
        for(int face=0;face<6;++face){int material=face<4?skin:inside;auto &out=batches[material];Vertex v[4];
            float w=face<2?f.half[0]*2:f.half[1]*2,h=f.half[2]*2;
            for(int c=0;c<4;++c){auto at=corners[faces[face][c]];v[c]={at.x,at.y,at.z,c==1||c==2?w:0,c>=2?h:0,light*(face==0?.7f:face==1?1.f:.85f),sectorMode(room)};}
            // Double-sided pieces retain their skin while tumbling through a
            // crater. Bodies collide with the world, not players or monsters.
            quad(out,v[0],v[1],v[2],v[3]);quad(out,v[3],v[2],v[1],v[0]);
        }
    }
}
