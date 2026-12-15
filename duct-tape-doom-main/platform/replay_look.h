#pragma once
#include <cmath>
#include <cstdint>
// Presentation only: never write the filtered angles back into player input,
// actor angles, tourpitch or the replay timeline/checksum.
struct ReplayLook {
    bool ready=false;
    unsigned level=0;
    uint64_t previous=0;
    float yaw=0,pitch=0;
    void update(float &targetYaw,float &targetPitch,uint64_t now,unsigned serial,bool enabled){
        double dt=previous&&now>=previous?(now-previous)/1e9:0;
        previous=now;
        if(!enabled||!ready||level!=serial||dt>.25){
            yaw=targetYaw;pitch=targetPitch;level=serial;ready=enabled;return;
        }
        float weight=float(1-std::exp(-dt/.04));
        yaw=std::remainder(yaw+std::remainder(targetYaw-yaw,6.28318530718f)*weight,6.28318530718f);
        pitch+=(targetPitch-pitch)*weight;
        targetYaw=yaw;targetPitch=pitch;
    }
};
