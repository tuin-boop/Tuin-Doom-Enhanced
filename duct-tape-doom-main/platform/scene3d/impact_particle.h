#pragma once
struct ImpactParticle {
    float x,y,z,ox,oy,oz,vx,vy,vz,age,life,size,spin;
    int sector,kind; // 0 streak, 1 fragment, 2 dust, 3 flame, 4 rocket voxel chunk, 5 barrel spark
    std::array<float,3> color;
    int wallBouncesLeft=0;
};
void moveImpactParticle(ImpactParticle &p,float dt,WallHit *wall=nullptr);
void tickToxicSpray();
