// Original 1.0.3pre1 GunFlash psprite (-PSP_FLASH-1), independent of GunLight.
#ifndef DOOM_FLUID_FLASH_H
#define DOOM_FLUID_FLASH_H
#include "weapon_transform.h"
namespace doomfluid {
struct FlashSample {char frame=0;doomweapon::Transform transform;};
inline FlashSample pistolShotgunFlash(int weapon,int age,float fraction,float shotgunX=0) {
    if((weapon!=1&&weapon!=2)||age<0||age>=6)return {};
    float f=std::clamp(fraction,0.f,1.f);
    FlashSample result;result.frame=(weapon==1?"DEEDDD":"ABBAAA")[age];
    auto &t=result.transform;
    t.pivotX=.5f;t.pivotY=weapon==1?(age<4?1.f:.8f):(age<4?.5f:1.f);
    // Pistol E starts with interpolation disabled. The two final states shrink
    // the flash about the current pivot, not the gun's recoil/rotation pivot.
    float scale=age==0&&weapon==1?.85f:age<4?1.f:age==4?1.f-.4f*f:.6f-.24f*f;
    t.scaleX=t.scaleY=scale;
    // Shotgun GunFire nudges Lay4 sideways once, on its first recoil tic.
    if(weapon==2&&age>=1)t.x=shotgunX*(age==1?f:1.f);
    return result;
}
}
#endif
