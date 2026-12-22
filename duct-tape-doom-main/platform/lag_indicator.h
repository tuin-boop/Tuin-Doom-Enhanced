#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
struct LagPose {bool visible=false;float alpha=0,x=0,y=0;};
struct LagIndicator {
 uint64_t previous=0,ready=0,spike=0,started=0;unsigned level=~0u;
 LagPose sample(uint64_t now,unsigned serial,bool eligible,float thresholdMs){
  if(!eligible||serial!=level||!previous||now<previous){
   *this={};level=serial;previous=now;ready=now+5000000000ULL;return {};
  }
  double ms=(now-previous)/1e6;previous=now;
  if(now>=ready&&ms>std::clamp(thresholdMs,20.f,200.f)){
   if(!spike||now-spike>=900000000ULL)started=now;
   spike=now;
  }
  if(!spike||now-spike>=900000000ULL)return {};
  float age=float((now-started)/1e9),since=float((now-spike)/1e9);
  float shake=std::max(0.f,1-since/.45f);
  return {true,std::min(1.f,(.9f-since)/.25f),std::sin(age*73)*5*shake,std::cos(age*91)*3*shake};
 }
};
