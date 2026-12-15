#include "../linuxdoom-1.10/time_controls.h"
#include "../platform/replay_look.h"
#include <iostream>
#include <stdexcept>
#include <utility>
static void check(bool value,const char *reason) { if(!value)throw std::runtime_error(reason); }
int main() {try {
    time_key_t key={};
    check(TimeKeyEvent(&key,1,1000,1)==TIME_KEY_NONE,"press acted before tap/hold resolved");
    check(TimeKeyEvent(&key,1,1100,1)==TIME_KEY_NONE,"repeat acted");
    check(TimeKeyEvent(&key,0,1200,1)==TIME_KEY_TAP,"tap missing");
    check(TimeKeyEvent(&key,0,1201,1)==TIME_KEY_NONE,"duplicate release acted");
    TimeKeyEvent(&key,1,2000,1);
    check(TimeKeyPoll(&key,2299,1)==TIME_KEY_NONE,"hold fired early");
    check(TimeKeyPoll(&key,2300,1)==TIME_KEY_HOLD,"hold threshold missed");
    check(TimeKeyPoll(&key,3500,1)==TIME_KEY_NONE,"holding repeatedly toggled flashlight");
    check(TimeKeyEvent(&key,0,3501,1)==TIME_KEY_NONE,"hold also toggled bullet time");
    TimeKeyEvent(&key,1,4000,1);
    check(TimeKeyEvent(&key,0,4600,1)==TIME_KEY_HOLD,"delayed polling misread long release as tap");
    TimeKeyEvent(&key,1,5000,1);
    check(TimeKeyPoll(&key,5100,0)==TIME_KEY_NONE,"losing focus acted");
    check(TimeKeyEvent(&key,0,5200,1)==TIME_KEY_NONE,"focus/menu cancellation left sticky tap");
    TimeKeyEvent(&key,1,6000,0);
    check(TimeKeyEvent(&key,0,6100,1)==TIME_KEY_NONE,"menu press leaked into game");
    time_cadence_t clock={};int ticks=0;
    for(int i=0;i<140;++i)ticks+=TimeCadenceStep(&clock,4);
    check(ticks==35,"bullet time rate");
    ticks=0;for(int i=0;i<40;++i)ticks+=TimeCadenceStep(&clock,20);
    check(ticks==2,"wheel rate");
    check(TimeCadenceStep(&clock,1)==1,"normal speed did not resume immediately");
    TimeCadenceStep(&clock,20);
    ticks=0;for(int i=0;i<4;++i)ticks+=TimeCadenceStep(&clock,4);
    check(ticks==1,"wheel/bullet time transition inherited stale phase");
    ticks=0;for(int i=0;i<140;++i)ticks+=TimeCadenceRatio(&clock,3,10);
    check(ticks==42,"30 percent bullet time cadence drifted");
    for(unsigned percent=10;percent<=100;percent+=5){
        clock={};ticks=0;for(int i=0;i<1000;++i)ticks+=TimeCadenceRatio(&clock,percent,100);
        check(ticks==int(percent*10),"configurable bullet time cadence drifted");
    }
    check(TimeCadenceStep(&clock,1)==1,"fractional cadence did not resume immediately");
    ticks=0;for(int i=0;i<140;++i)ticks+=TimeCadenceStep(&clock,4);
    check(ticks==35,"legacy quarter-speed replay cadence changed");
    auto sample=[](int fps){
        ReplayLook look;float y=0,p=0;look.update(y,p,1000000000,1,true);
        for(int i=1;i<=fps;++i){y=1;p=.7f;look.update(y,p,1000000000+uint64_t(i)*1000000000/fps,1,true);}
        return std::pair<float,float>{y,p};
    };
    auto a=sample(60),b=sample(144);
    check(std::abs(a.first-b.first)<.00001f&&std::abs(a.second-b.second)<.00001f,"replay smoothing depends on frame rate");
    ReplayLook look;float y=6.25f,p=0;look.update(y,p,1000000000,1,true);
    y=.04f;p=.6f;look.update(y,p,1007000000,1,true);
    check(std::abs(std::remainder(y-6.25f,6.28318530718f))<.04f&&p>0&&p<.2f,"replay smoothing snapped or took the long yaw path");
    float previous=p;y=.04f;p=.6f;look.update(y,p,1014000000,1,true);
    check(p>previous&&p<.6f,"vertical look did not advance between input ticks");
    y=2;p=-1;look.update(y,p,1021000000,2,true);
    check(y==2&&p==-1,"level change carried camera lag across maps");
    y=3;p=.8f;look.update(y,p,1028000000,2,false);
    check(y==3&&p==.8f,"smoothing affected disabled/live view");
    std::cout<<"PASS F tap, hold, repeats, focus/menu cancellation and simulation cadence\n";
    return 0;
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;} }
