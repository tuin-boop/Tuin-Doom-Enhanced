// Optional cosmetic fragments. Motion is simulated at Doom's tic rate.
bool nashGibsActive();
void drawNashGib(int,int,float,float,float,float,float,const Uniforms &);
struct NashGib {
    float x,y,z,ox,oy,oz,vx,vy,vz,yaw,roll,spin;
    int type,tint,life,bounces;
    bool resting;
};
static std::vector<NashGib> nashGibs;
static void spawnNashGib(const RetroDrop &drop,int index){
    if(nashGibs.size()>=96)nashGibs.erase(nashGibs.begin());
    float yaw=std::atan2(drop.vy,drop.vx);
    int model=(int(std::abs(yaw)*113)+index)%10;
    nashGibs.push_back({drop.x,drop.y,drop.z,drop.x,drop.y,drop.z,
        drop.vx*.6f,drop.vy*.6f,1.5f+std::abs(drop.vz)*.55f,yaw,0,
        (index%2?1.f:-1.f)*(.19f+.025f*model),model,drop.tint,12*TICRATE,0,false});
}
static void tickNashGibs(){
    if(!nashGibsActive()){nashGibs.clear();return;}
    for(auto &g:nashGibs){
        --g.life;g.ox=g.x;g.oy=g.y;g.oz=g.z;
        if(!g.resting){
            float speed=std::hypot(g.vx,g.vy);
            WallHit hit;
            if(speed>.01f&&firstSolidWall(g.x,g.y,g.z,g.vx/speed,g.vy/speed,g.vz/speed,speed,hit)){
                float step=std::max(0.f,hit.t-.1f)/speed;
                g.x+=g.vx*step;g.y+=g.vy*step;
                const line_t &line=lines[hit.line];
                float nx=units(line.dy),ny=-units(line.dx);
                float factor=2*(nx*g.vx+ny*g.vy)/std::max(.001f,nx*nx+ny*ny);
                g.vx=(g.vx-nx*factor)*.45f;g.vy=(g.vy-ny*factor)*.45f;
                BloodSourceScope tint(nullptr);bloodSourceTint=g.tint;
                bloodWallSplat(hit,g.x,g.y,g.z+step*g.vz,8,1,gameSeconds(),BLOOD_SPLAT,true);
            }else{g.x+=g.vx;g.y+=g.vy;}
            g.z+=g.vz;g.vz-=.575f;g.roll+=g.spin;
        }
        auto sector=R_PointInSubsector(fixed_t(g.x*FRACUNIT),fixed_t(g.y*FRACUNIT))->sector;
        float floor=floorZ(sector);
        if(ceilZ(sector)-floor<4){g.life=0;continue;}
        if(g.resting){g.z=floor;continue;}
        if(g.z>ceilZ(sector)){g.z=ceilZ(sector);g.vz=-std::abs(g.vz)*.4f;}
        if(g.z<=floor){
            g.z=floor;
            BloodSourceScope tint(nullptr);bloodSourceTint=g.tint;
            if(!retroFloor(g.x,g.y,floor+.1f)){g.life=0;continue;}
            retroSplash(g.x,g.y,floor+.2f,.7f,g.tint);
            if(g.bounces++<2&&g.vz< -2.f){
                g.vz*=-.5f;g.vx*=.55f;g.vy*=.55f;g.spin*=.6f;
            }else{g.resting=true;g.roll=0;g.oz=floor;}
        }
    }
    nashGibs.erase(std::remove_if(nashGibs.begin(),nashGibs.end(),[](const NashGib &g){return g.life<=0;}),nashGibs.end());
}
static void buildNashGibs(const Uniforms &camera){
    float f=std::clamp(renderFraction,0.f,1.f);
    for(const auto &g:nashGibs)drawNashGib(2*g.type+int(g.resting),g.tint,
        g.ox+f*(g.x-g.ox),g.oy+f*(g.y-g.oy),g.oz+f*(g.z-g.oz),g.yaw,
        g.resting?0.f:g.roll-(1-f)*g.spin,camera);
}