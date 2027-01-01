// The intermission renders to the indexed 320x200 buffer without a world pass.
// Project KVX faces directly, retaining their individual texels and depth.
int highlightVoxel(int sprite,int frame,float angle,int cx,int floorY,int span){
    if(!settings.accelerated||!settings.voxelModels||!voxelDetected())return 0;
    try{
        registerVoxels();
        std::string key=sprnames[sprite];key+=char('A'+frame);
        auto it=voxelEntries.find(key);
        if(it==voxelEntries.end())return 0;
        auto &entry=it->second;
        loadModel(entry);
        const auto &m=*entry.model;
        if(m.faces.empty())return 0;
        angle+=entry.angle*doomPi/180;
        float c=std::cos(angle),s=std::sin(angle);
        float scale=std::min(76.f/m.size[2],span/std::hypot(float(m.size[0]),float(m.size[1])));
        // Orthographic basis with a slight downward pitch.
        float X[]={scale*c,-scale*s,0},Y[]={.13f*scale*s,.13f*scale*c,scale},Z[]={s,c,-.13f};
        static float depth[320*200];
        std::fill_n(depth,320*200,-1.e9f);
        const auto *pal=(const byte*)W_CacheLumpName((char*)"PLAYPAL",PU_CACHE);
        int colors[3][256];for(auto &row:colors)std::fill_n(row,256,-1);
        for(const auto &face:m.faces){
            int a=face.axis,u=(a+1)%3,v=(a+2)%3;
            if(Z[a]*face.sign<=.0001f)continue;
            float x=float(cx),y=float(floorY),z=0;
            for(int k=0;k<3;k++){
                float d=face.p[k]-m.size[k]*(k==2?1.f:.5f);
                x+=X[k]*d;y+=Y[k]*d;z+=Z[k]*d;
            }
            float du=X[u]*face.w,dv=X[v]*face.h,eu=Y[u]*face.w,ev=Y[v]*face.h;
            int x0=std::max(0,int(x+std::min(0.f,du)+std::min(0.f,dv)));
            int x1=std::min(319,int(x+std::max(0.f,du)+std::max(0.f,dv)));
            int y0=std::max(36,int(y+std::min(0.f,eu)+std::min(0.f,ev)));
            int y1=std::min(133,int(y+std::max(0.f,eu)+std::max(0.f,ev)));
            float inv=1.f/(X[u]*Y[v]-X[v]*Y[u]);
            for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
                float dx=i+.5f-x,dy=j+.5f-y;
                float r=(dx*Y[v]-dy*X[v])*inv,t=(dy*X[u]-dx*Y[u])*inv;
                if(r<0||t<0||r>=face.w||t>=face.h)continue;
                int idx=j*320+i;float d=z+r*Z[u]+t*Z[v];
                if(d<=depth[idx])continue;
                depth[idx]=d;
                int col=m.texels[2*((face.ty+int(t))*m.texWidth+face.tx+int(r))];
                int &out=colors[a][col];
                if(out<0){
                    float gain=a==2?1.18f:a==0?.93f:1.04f;
                    int best=INT_MAX;
                    for(int n=0;n<256;n++){
                        int err=0;
                        for(int k=0;k<3;k++){int delta=int(gain*m.palette[col*3+k])-pal[n*3+k];err+=delta*delta;}
                        if(err<best){best=err;out=n;}
                    }
                }
                screens[0][idx]=byte(out);
            }
        }
        return 1;
    }catch(const std::exception&){return 0;}
}
