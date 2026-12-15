// Native execution of the original compiled overlay states, independent of game RNG.
#ifndef DOOM_FLUID_GESTURE_PROGRAM_H
#define DOOM_FLUID_GESTURE_PROGRAM_H
struct GestureSound {std::string name;float volume=1,pitch=1;};
class GestureProgram {
    struct Vec {double x=0,y=0;Vec()=default;Vec(double a,double b):x(a),y(b){} Vec operator+(Vec b)const{return {x+b.x,y+b.y};} Vec operator-(Vec b)const{return {x-b.x,y-b.y};} Vec operator*(double n)const{return {x*n,y*n};}};
    struct Overlay {double x=0,y=0,rotation=0;Vec scale{1,1},pivot{0,0};int pc=-1,tics=0,frame=0,createdClock=-1;std::string sprite;double alpha=1;bool additive=false,red=false,hidden=false,bright=false,flip=false,mirror=false;bool active=false,firstTic=true,interpolate=true;doomweapon::Motion motion;};
    struct Node {const char*sprite;char frame;int tics,next;bool bright=false;};
    std::map<int,Overlay> overlays;
    std::function<float(float,float)> rng;
    int kind=0,current=0,clock=0;
    std::vector<int> ledSequence;double ledPower=0;
    const std::array<Vec,6> ledPositions={{{119,101.5},{137,101.5},{108,109},{149,109},{108,112.5},{149,112.5}}};
    const std::array<Vec,6> ledScales={{{.22,.04},{.22,.04},{.25,.05},{.25,.05},{.25,.05},{.25,.05}}};
    Vec miscVec;int rocketAmmo=99,buttons=0,oldButtons=0;
    double muzzle=0,misc=0;int interpolateMuzzle=1;
    static constexpr int Hand1=-4,Hand=40,AnimLay=1001,LayRocket=-4,OverlayHand=-3,IdleAnimLay=18,Lay3=3,Lay5=-4,LED1=10;
    static constexpr int WOF_ADD=1,WOF_INTERPOLATE=2,PSPF_INTERPOLATE=1,PSPF_FORCESTYLE=2,PSPF_FORCEALPHA=4,PSPF_RENDERSTYLE=8,PSPF_ALPHA=16,PSPF_FLIP=32,PSPF_MIRROR=64,STYLE_None=0,STYLE_ADD=1,STYLE_Translucent=2,BT_RELOAD=1,BT_USE=2,BT_ATTACK=4;
    std::vector<GestureSound> sounds;
    double altSpinTarget=10,altSpinAcceleration=1;
    double barrelSpeed=0,handPos=1;bool manualHand=true,counterClock=false,dontSpin=false,dontStop=false,firing=false,trickQueued=false,rocketStopping=false;int lastRotation=-1;
    int bodyId()const{return kind==3?8:2;}
    double clamp(double x,double a,double b){return std::clamp(x,a,b);}
    double Min(double a,double b){return std::min(a,b);}
    int handId()const{return kind==4?-5:-4;}
    int muzzleId()const{return kind==5?-3:-2;}
    int hand2()const{return kind==5?-2:17;}
    double random(double a,double b){return rng(float(a),float(b));}
    int irandom(int a,int b){return std::min(b,int(random(a,b+1.0)));}
    double pick(double a,double b){return irandom(0,1)?a:b;}
    Overlay& ps(int id){return overlays[id];}
    bool exists(int id){return ps(id).active;}
    int label(const std::string&s)const{return kind==5?plasmaLabel(s):kind==6?bfgLabel(s):kind==4?rocketLabel(s):chainLabel(s);}
    const Node* nodes()const{return kind==5?plasmaNodes():kind==6?bfgNodes():kind==4?rocketNodes():chainNodes();}
    void duration(int n){ps(current).tics=n;}
    void clear(int a,int b){for(auto&item:overlays)if(item.first>=a&&item.first<=b)item.second.active=false;}
    void offset(int id,double x,double y,int mode=0){auto&o=ps(id);if(mode==WOF_ADD){o.x+=x;o.y+=y;}else{o.x=x;o.y=y;}}
    void scale(int id,double x,double y,int mode=0){auto&o=ps(id);if(mode==WOF_ADD)o.scale=o.scale+Vec(x,y);else o.scale={x,y};}
    void pivot(int id,double x,double y){ps(id).pivot={x,y};}
    void rotate(int id,double r,int mode=0){if(mode==WOF_ADD)ps(id).rotation+=r;else ps(id).rotation=r;}
    Vec move(int id,double x,double y,double sx=.8,double sy=-1){auto&o=ps(id);if(sy==-1)sy=sx;Vec old{o.x,o.y};o.x=x+(o.x-x)*sx;o.y=y+(o.y-y)*sy;return Vec(o.x,o.y)-old;}
    void flags(int id,int flag,bool enabled){if(flag==PSPF_INTERPOLATE)ps(id).interpolate=enabled;if(flag==PSPF_FLIP)ps(id).flip=enabled;if(flag==PSPF_MIRROR)ps(id).mirror=enabled;}
    void style(int id,int value){ps(id).hidden=value==STYLE_None;ps(id).additive=value==STYLE_ADD;}
    void alpha(int id,double value){ps(id).alpha=value;}
    void translation(int id,const std::string&){ps(id).red=true;}
    void sound(const std::string&name,double volume=1,double pitch=1){sounds.push_back({kind==5?"PlasmaRifle"+name:kind==4?"Rocket"+name:std::string("FistPunchWallKnuckles"),float(volume),float(pitch)});}
    void jumpIf(bool yes,const std::string&target){
        if(kind==3&&trickQueued&&(target=="HandIdle3"||target=="HandIdle3bAltEnd")){yes=true;trickQueued=false;}
        if(yes)set(current,label(target));
    }
    void jumpIf(bool yes,int offset){if(yes)set(current,ps(current).pc+offset);}
    void overlay(int id,const std::string&name){overlays[id]=Overlay{};set(id,name);}
    void set(int id,const std::string&name){set(id,label(name));}
    void set(int id,int state){auto&o=ps(id);if(state<0){o.active=false;o.pc=-1;return;}if(!o.active){o.alpha=1;o.hidden=false;o.firstTic=true;o.createdClock=clock;}o.createdClock=clock;o.active=true;o.pc=state;enter(id);}
    void enter(int id){int caller=current;current=id;auto&o=ps(id);for(int guard=0;guard<512&&o.active;++guard){int state=o.pc;const auto&n=nodes()[state];if(std::string(n.sprite)!="####")o.sprite=n.sprite;if(n.frame!='#')o.frame=n.frame-'A';o.tics=n.tics;o.bright=n.bright;if(kind==5)plasmaAction(state);else if(kind==6)bfgAction(state);else if(kind==4)rocketAction(state);else chainAction(state);if(o.pc!=state||!o.active||o.tics>0)break;if(n.next<0){o.active=false;o.pc=-1;break;}o.pc=n.next;}current=caller;}
    doomweapon::Transform transform(const Overlay&o)const{return {float(o.x),float(o.y),float(o.scale.x),float(o.scale.y),float(o.rotation),float(o.pivot.x),float(o.pivot.y)};}
#include "fluid_gesture_states.h"
public:
    void reset(){overlays.clear();sounds.clear();kind=0;clock=0;muzzle=misc=0;interpolateMuzzle=1;
        buttons=oldButtons=0;altSpinTarget=10;altSpinAcceleration=1;barrelSpeed=0;handPos=1;manualHand=true;counterClock=dontSpin=dontStop=firing=trickQueued=rocketStopping=false;lastRotation=-1;ledPower=0;ledSequence.clear();miscVec={};}
    void start(int weapon,std::function<float(float,float)> random,const doomweapon::Transform&body,int ammo=99,int actorAge=0){reset();kind=weapon;rocketAmmo=ammo;clock=actorAge;rng=std::move(random);auto&b=ps(bodyId());b.x=body.x;b.y=body.y;b.rotation=body.rotation;b.scale={body.scaleX,body.scaleY};b.pivot={.5,weapon==5?1.:0.};b.sprite=weapon==5?"PL1G":"BFG1";b.motion.set(transform(b),false);auto&m=ps(muzzleId());m.sprite=weapon==5?"PLSO":"BFGM";m.pivot={.5,0};m.scale=b.scale;m.motion.set(transform(m),false);set(weapon==5?handId():weapon==4?handId():weapon==3?Hand1:hand2(),label(weapon==5?"PushingMuzzle":weapon==4?"ShowingRocket":weapon==3?"HandIdle2":"HandHitTheGun"));snapshot();}
    void input(bool reload,bool use,int ammo,bool fire=false){if(use)trickQueued=false;firing=fire;oldButtons=buttons;buttons=(reload?BT_RELOAD:0)|(use?BT_USE:0)|(fire?BT_ATTACK:0);rocketAmmo=ammo;}
    bool active()const{for(const auto&o:overlays)if(o.second.active)return true;return false;}
    void snapshot(){for(auto&o:overlays)o.second.motion.set(transform(o.second),!o.second.firstTic&&o.second.interpolate);}
    void tick(){++clock;for(auto&o:overlays)o.second.motion.beforeTick();
        // Negative overlay IDs tick before the body, matching psprite ordering.
        for(auto &entry:overlays){int id=entry.first;
            auto&o=ps(id);
            if(id==muzzleId()&&(kind==5||kind==6)&&interpolateMuzzle==1){auto&b=ps(bodyId());o.x=b.x;o.y=b.y+(kind==5?std::min(2.,muzzle):muzzle)*3;o.scale=b.scale+Vec(.01,.01)*std::min(2.,muzzle);o.rotation=b.rotation;if(kind==6)o.pivot=b.pivot;}
            if(!o.active){if(id==bodyId()&&kind==5){if(muzzle>.05){if(!(buttons&BT_RELOAD))muzzle*=.5;}else muzzle=0;}continue;}if(o.createdClock==clock)continue;o.firstTic=false;if(--o.tics>0)continue;int next=nodes()[o.pc].next;if(next<0){o.active=false;o.pc=-1;}else{o.pc=next;enter(id);}
        }snapshot();}
    std::vector<Layer> layers(float fraction)const{std::vector<Layer> out;for(const auto&entry:overlays){int id=entry.first;const auto&o=entry.second;if(id!=bodyId()&&id!=muzzleId()&&!o.active)continue;if(o.hidden||o.sprite=="TNT1"||o.sprite.empty())continue;if((kind==4||kind==3)&&(id==bodyId()||id==muzzleId()&&o.sprite=="BFGM"))continue;auto sprite=o.sprite+char('A'+o.frame)+"0";out.push_back({sprite,o.motion.sample(fraction),o.bright,float(o.alpha),o.additive,o.flip,o.mirror});out.back().overlay=id;if(o.red)out.back().bloodTint=3;}
        return out;}
    float speed()const{return float(barrelSpeed);}
    void speed(float value){barrelSpeed=value;}
    doomweapon::Transform body()const{return transform(overlays.at(bodyId()));}
    void body(const doomweapon::Transform&t){auto&o=ps(bodyId());o.x=t.x;o.y=t.y;o.rotation=t.rotation;o.scale={t.scaleX,t.scaleY};}
    void preStep(double stopTime=.3,bool alt=false,bool ready=true,bool shooting=false){if(kind==3){
        if(ready&&alt&&!dontSpin){double target=altSpinTarget;if(std::abs(barrelSpeed)<target)barrelSpeed=(barrelSpeed>0?1:-1)*std::min(target,std::abs(barrelSpeed)+altSpinAcceleration);dontStop=true;}
        if(!shooting&&!dontStop&&handPos>.3)barrelSpeed*=1-stopTime;
        dontStop=dontSpin=false;
    }}
    void stopRocket(){
        if(kind!=4||rocketStopping)return;
        rocketStopping=true;
        // Stop the airborne-rocket controller as well as its visible overlays;
        // otherwise it can continue the toss or emit a catch sound after R.
        clear(handId()-1,handId()-1);
        clear(LayRocket,LayRocket);
        sounds.clear();
        set(handId(),label("LowerRocket"));
        // Input is handled before tick() advances the program clock.
        ps(handId()).createdClock=clock+1;
    }
    void queueTrick(){if(kind==3)trickQueued=true;}
    void chainTrick(){if(kind==3){clear(Hand1,Hand1);overlay(Hand,"HandIdle3");trickQueued=false;}}
    void spinControl(double target,double acceleration){altSpinTarget=target;altSpinAcceleration=acceleration;}
    void fire(){if(kind==3&&exists(Hand)&&ps(Hand).pc<label("HandBackoff")&&(ps(Hand).frame<2||ps(Hand).frame>3))set(Hand,label("HandBackoff"));}
    void trace(std::ostream&out,int tic)const{for(const auto&e:overlays){if(!e.second.active&&e.first!=bodyId()&&e.first!=muzzleId())continue;auto&o=e.second;out<<"TRACE "<<tic<<" "<<e.first<<" native "<<o.frame<<" "<<o.x<<" "<<o.y<<" "<<o.rotation<<" "<<o.scale.x<<" "<<o.scale.y<<" "<<o.pivot.x<<" "<<o.pivot.y<<"\n";}}
    std::vector<GestureSound> takeSounds(){auto out=std::move(sounds);sounds.clear();return out;}
};
#endif
