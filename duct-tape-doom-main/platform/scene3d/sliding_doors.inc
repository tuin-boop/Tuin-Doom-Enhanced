/* The native ceiling is the animation clock; the visible door is two rigid
   panels clipped to the original aperture. UVs travel with each panel. */
static void slidingDoorGeometry(const Uniforms &camera) {
    if(!SD_Enabled())return;
    for(int sector=0;sector<numsectors;++sector) {
        const auto *d=SD_Description(sector);if(!d)continue;
        if(secretDissolveDoor(sector))continue;
        const auto &room=sectors[sector];float bottom=floorZ(&room),top=d->top;
        float fraction=std::clamp((sectorHeight(&room,true)-bottom)/std::max(.01f,d->openHeight-bottom),0.f,1.f);
        if(fraction>=.99999f)continue;
        float gap=d->halfWidth*fraction;
        auto point=[&](float u,float v){return Point{d->x+d->ux*u-d->uy*v,d->y+d->uy*u+d->ux*v};};
        auto face=[&](Point a,Point b,float ua,float ub,const line_t &line,int side,int texture,bool track=false,float faceTop=INFINITY) {
            float high=std::min(faceTop,top);
            if((b.x-a.x)*(camera.eye[1]-a.y)-(b.y-a.y)*(camera.eye[0]-a.x)>0)return;
            if(texture<=0)return;
            int tex=texturetranslation[texture];wallImage(tex);
            const auto &s=sides[line.sidenum[side]];
            float light=lighting(s.sector),anchor=(track?((line.flags&ML_DONTPEGBOTTOM)?bottom+units(textureheight[texture]):top):((line.flags&ML_DONTPEGTOP)?ceilZ(s.sector):bottom+units(textureheight[texture])))+units(s.rowoffset);
            if(std::abs(b.y-a.y)<.01f)light=std::max(.1f,light-.04f);
            if(std::abs(b.x-a.x)<.01f)light=std::min(1.f,light+.04f);
            float offset=units(s.textureoffset);unsigned mode=sectorMode(s.sector);
            Vertex c[4]={{a.x,a.y,high,offset+ua,anchor-high,light,mode},{b.x,b.y,high,offset+ub,anchor-high,light,mode},
                         {b.x,b.y,bottom,offset+ub,anchor-bottom,light,mode},{a.x,a.y,bottom,offset+ua,anchor-bottom,light,mode}};
            float length=std::hypot(units(line.dx),units(line.dy));
            // Baked illumination stays on the doorway; only the texture moves.
            Point start={units((side?line.v2:line.v1)->x),units((side?line.v2:line.v1)->y)};
            Point end={units((side?line.v1:line.v2)->x),units((side?line.v1:line.v2)->y)};
            for(int n=0;n<4;++n){float along=((c[n].x-start.x)*(end.x-start.x)+(c[n].y-start.y)*(end.y-start.y))/std::max(.01f,length);
                bakeWallCoordinates(line,side,std::clamp(along,0.f,length),c[n],true);}
            auto &out=batches[tex];size_t first=out.size();quad(out,c[0],c[1],c[2],c[3]);lampGlow(out,first,s.sector,wallImage(tex));
        };
        for(int f=0;f<2;++f) {
            const auto &line=lines[d->face[f]];int side=d->side[f];const auto &s=sides[line.sidenum[side]];
            const vertex_t *start=side?line.v2:line.v1,*end=side?line.v1:line.v2;
            float startU=(units(start->x)-d->x)*d->ux+(units(start->y)-d->y)*d->uy;
            float direction=((units(end->x)-units(start->x))*d->ux+(units(end->y)-units(start->y))*d->uy)>0?1.f:-1.f;
            float v=f?d->halfDepth:-d->halfDepth;
            for(int half=0;half<2;++half){float lo=half?gap:-d->halfWidth,hi=half?d->halfWidth:-gap;
                float a=direction>0?lo:hi,b=direction>0?hi:lo,shift=half?gap:-gap;
                face(point(a,v),point(b,v),(a-shift-startU)*direction,(b-shift-startU)*direction,line,side,s.toptexture,false,std::min(top,ceilZ(s.sector)));}
        }
        // Carry the original jamb/track material onto each exposed inner edge.
        // The front door artwork belongs only on the two broad panel faces.
        if(gap>.001f)for(int half=0;half<2;++half){
            const line_t *track=nullptr;int trackSide=0;
            for(int n=0;n<room.linecount;++n){const auto *line=room.lines[n];
                float u=((units(line->v1->x)+units(line->v2->x))*.5f-d->x)*d->ux+((units(line->v1->y)+units(line->v2->y))*.5f-d->y)*d->uy;
                if(std::abs(u-(half?d->halfWidth:-d->halfWidth))>.1f)continue;
                int side=line->frontsector==&room?0:1;
                if(line->sidenum[side]>=0&&sides[line->sidenum[side]].midtexture>0){track=line;trackSide=side;break;}
            }
            const auto &line=track?*track:lines[d->face[0]];int side=track?trackSide:d->side[0];
            const auto &material=sides[line.sidenum[side]];
            float u=half?gap:-gap,a=half?d->halfDepth:-d->halfDepth,b=-a;
            face(point(u,a),point(u,b),0,2*d->halfDepth,line,side,track?material.midtexture:material.toptexture,track!=nullptr);
        }
    }
}
