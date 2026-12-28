#include "../platform/fluid_weapons.h"
#include "../platform/fluid_flash.h"
#include "../platform/fluid_gloves.h"
#include <iostream>
#include <stdexcept>
#include <set>
#include <fstream>
#include <sstream>
#include <deque>
static void check(bool good,const char*message){if(!good)throw std::runtime_error(message);}
int main(){try{
    // Recorded original GZDoom GunFlash states, not expectations inferred from
    // native playback. Verify every frame, scale, position and pivot.
    for(int weapon:{1,2}){
        std::ifstream reference(std::string(DOOM_FLUID_FIXTURES)+(weapon==1?"/pistol-flash.trace":"/shotgun-flash.trace"));
        check(reference.good(),"original muzzle-flash reference missing");
        std::string line;int count=0;
        while(std::getline(reference,line)){
            std::istringstream row(line);std::string tag;int tic,id,frame;
            doomweapon::Transform expected;
            row>>tag>>tic>>id>>frame>>expected.x>>expected.y>>expected.rotation>>expected.scaleX>>expected.scaleY>>expected.pivotX>>expected.pivotY;
            auto actual=doomfluid::pistolShotgunFlash(weapon,tic-70,1,-1.605917f);
            check(actual.frame=='A'+frame,"muzzle flash differs from original frame sequence");
            const auto &t=actual.transform;
            check(std::abs(t.x-expected.x)<.00001f&&std::abs(t.y-expected.y)<.00001f&&std::abs(t.rotation-expected.rotation)<.00001f&&
                  std::abs(t.scaleX-expected.scaleX)<.00001f&&std::abs(t.scaleY-expected.scaleY)<.00001f&&
                  std::abs(t.pivotX-expected.pivotX)<.00001f&&std::abs(t.pivotY-expected.pivotY)<.00001f,
                  "muzzle flash transform differs from original runtime");
            ++count;
        }
        check(count==6&&!doomfluid::pistolShotgunFlash(weapon,6,1).frame,"original muzzle flash lifetime changed");
        for(float strength:{0.f,.5f,1.f}){
            doomfluid::Weapons w;w.reset(weapon);w.shot(weapon,strength);
            const auto shot=w.layers(1);const auto &gun=shot[1].transform;
            check(gun.scaleX==1&&gun.scaleY==1&&gun.x==0&&gun.y==(weapon==1?-2:0),"recoil starts before original neutral shot frame");
            float shift=0;
            for(int age=0;age<7;++age){
                if(weapon==2&&age==1){const auto body=w.layers(1)[1].transform;shift=-(body.pivotX-.65f)*(.3f+.1f*strength)*80+body.x;}
                for(float fraction:{0.f,.5f,1.f}){
                    auto layers=w.layers(fraction);
                    if(weapon==2&&age==1)check(std::abs(layers[1].transform.scaleX-(1.3f+.1f*strength))<.00001f,"first shotgun recoil interpolated before original snap");
                    if(age<6){
                        check(layers.front().overlay==-1001&&layers.front().bright&&layers.front().additive,"flash no longer draws behind barrel");
                        auto t=layers.front().transform;
                        check(t.rotation==0&&t.y==0&&t.scaleX<=1&&t.scaleX==t.scaleY,"flash inherited gun recoil or rotation");
                        if(weapon==1)check(t.x==0&&t.pivotY==(age<4?1.f:.8f),"pistol flash moved with recoil or used wrong shrink pivot");
                        else check(std::abs(t.x-(age==0?0:age==1?shift*fraction:shift))<.00001f,"shotgun flash did not retain its one-time sideways offset");
                    }else check(layers.front().overlay!=-1001,"stale flash survived firing sequence");
                    if(age<4){
                        std::string light=std::string(weapon==1?"P1SF":"SH1F")+(weapon==1?"ABBC":"CDDC")[age]+"0";
                        auto at=std::find_if(layers.begin(),layers.end(),[&](const auto &l){return l.sprite==light;});
                        check(at!=layers.end()&&at>layers.begin()+1,"gun reflection sequence changed");
                    }
                }
                w.tick(weapon);
            }
            w.shot(weapon,strength);check(w.layers(1).front().transform.y==0,"repeated shot reused stale muzzle offset");
        }
    }
    if(const char*mode=std::getenv("DOOM_TEST_CHAINGUN_CONTROL_TRACE")){int m=std::atoi(mode);doomfluid::Weapons w;w.reset(3);for(int t=0;t<240;++t){w.input(m==3&&t>=1&&t<9||m==4&&t>=30&&t<150,t==0||m==1&&t==17||m==2&&t==60);w.tick(3);std::cout<<t<<" "<<w.ambientLevel();for(const auto&l:w.layers(1))if(l.overlay==40||l.overlay==-4)std::cout<<" "<<l.sprite;std::cout<<"\n";}return 0;}

    if(const char*trace=std::getenv("DOOM_TEST_SOURCE_TRACE")){std::cout.precision(10);int weapon=std::atoi(trace);doomfluid::GestureProgram g;unsigned rng=0x73ad46b1;std::map<std::pair<float,float>,std::deque<float>> recorded;if(const char*file=std::getenv("DOOM_TEST_SOURCE_RNG")){std::ifstream input(file);std::string line;while(std::getline(input,line))if(line.rfind("RNG ",0)==0){std::istringstream row(line);std::string tag,type;float a,b,v;row>>tag>>type>>a>>b>>v;recorded[{a,b}].push_back(v);}}
        doomweapon::Transform body;body.pivotX=.5f;body.pivotY=1;if(weapon==6)body.scaleX=body.scaleY=1.0128f;if(const char*seed=std::getenv("DOOM_TEST_SOURCE_BODY")){std::istringstream in(seed);in>>body.x>>body.y>>body.rotation>>body.scaleX>>body.scaleY>>body.pivotX>>body.pivotY;}g.start(weapon,[&](float a,float b){auto&values=recorded[{a,b}];if(!values.empty()){float v=values.front();values.pop_front();return v;}rng=rng*1664525u+1013904223u;return a+(b-a)*(rng>>8)/16777215.f;},body);for(int tic=0;tic<300;++tic){g.trace(std::cout,tic);g.input(false,false,99);if(weapon==3)g.preStep();g.tick();}return 0;}

    // Repeated shots and pending delayed heat must not restart fumes after
    // a weapon has spent three seconds holstered, including multiple switches.
    for(int weapon:{1,2,3,4,8}){
        doomfluid::Weapons w;w.reset(weapon);w.effects(false,false,true,false,false);
        w.barrelSmokeDuration(3);
        for(int i=0;i<30;++i){w.shot(weapon);for(int t=0;t<20;++t)w.tick(weapon);}
        w.shot(weapon);w.switchWeapon(0);
        for(int t=0;t<50;++t)w.tick(0);
        w.switchWeapon(7);
        for(int t=0;t<56;++t)w.tick(7);
        w.switchWeapon(weapon);
        for(int t=0;t<100;++t){w.tick(weapon);check(w.barrelEmitters().empty(),"holstered weapon restarted fumes");}
    }
    for(int weapon:{1,2,3,4,8}){
        int lifetime[2]={};
        for(int setting=0;setting<2;++setting){
            doomfluid::Weapons w;w.reset(weapon);w.effects(false,false,true,false,false);
            w.barrelSmokeDuration(setting?3:1);w.shot(weapon);
            for(int tic=0;tic<1800;++tic){w.tick(weapon);if(!w.barrelEmitters().empty())lifetime[setting]=tic+1;}
            check(w.barrelEmitters().empty(),"barrel fumes did not eventually cool away");
        }
        std::cout<<"Weapon "<<weapon<<" last fume tic: "<<lifetime[0]<<" (1x), "<<lifetime[1]<<" (3x)\n";
        check(lifetime[1]>lifetime[0]+5,"duration control did not extend post-shot fumes");
    }
    {
        doomfluid::Weapons w;w.reset(2);w.effects(false,false,true,false,false);
        w.barrelSmokeDuration(3);
        for(int shot=0;shot<20;++shot){w.shot(2);for(int t=0;t<35;++t)w.tick(2);}
        int last=0;
        for(int t=0;t<350;++t){w.tick(2);if(!w.barrelEmitters().empty())last=t+1;}
        check(last>35&&last<=158,"repeated shotgun shots accumulated excessive fume duration");
        std::cout<<"Repeated shotgun shots: emission ends after "<<last/35.f<<" seconds at 3x\n";
    }
    {
        doomfluid::Weapons w;w.reset(2);w.effects(true,true,true,true,true);
        w.shot(2);check(!w.takeFireSmoke().empty(),"muzzle smoke missing");
        for(int i=0;i<18;++i)w.tick(2);
        check(!w.smokeLayers(1).empty(),"shotgun chamber smoke missing");
        w.effects(false,false,false,false,false);
        check(w.smokeLayers(1).empty(),"disabled smoke retained");
        w.reset(1);w.effects(false,false,true,false,false);w.input(false,false,true);
        for(int i=0;i<8;++i)w.shot(1);
        for(int i=0;i<55;++i)w.tick(1);
        for(int i=0;i<6;++i)w.tick(1);auto fumes=w.barrelEmitters();check(fumes.size()==1,"pistol source emitter missing");
        check(fumes[0].y>1,"smoke omitted weapon baseline");
        w.reset(3);for(int i=0;i<10;++i){w.shot(3);w.tick(3);}
        check(w.barrelEmitters().size()==3,"chaingun must track three fired barrels");
        w.effects(false,false,false,false,false);check(w.barrelEmitters().empty(),"barrel toggle retained emitter");
        w.reset(7);w.effects(false,false,false,true,true);w.sawHit();
        bool blood=false;for(auto&l:w.layers(1))if(l.sprite.rfind("SAC1",0)==0&&l.bloodTint==0)blood=true;
        check(blood,"chainsaw contact blood missing");
        for(int i=0;i<100;++i)w.tick(7);
        check(!w.smokeLayers(.5f).empty(),"chainsaw exhaust missing");
        w.reset(1);check(w.smokeLayers(1).empty(),"smoke leaked across switch/reset");
        w.effects(true,true,true,true,true);
        for(int i=0;i<1000;++i){w.shot(1);w.tick(1);check(w.smokeLayers(1).size()<=64,"smoke budget exceeded");}
        w.effects(false,false,false,false,false);
        for(int i=0;i<800;++i)w.tick(1);
        check(w.smokeLayers(1).empty(),"smoke never expired");
    }

    {
        doomfluid::Weapons fists;fists.reset(0);
        fists.attack(0);check(fists.layers(1).back().sprite=="PUN3D0","first punch missing");
        fists.attack(0);auto left=fists.layers(1).back();
        check(left.sprite=="PUN3E0"&&left.flipX&&left.mirror,"alternate punch missing or incorrectly mirrored");
        fists.punchDirection(-800,0);fists.attack(0);
        check(fists.layers(1).back().sprite=="PUN3D0","turn-directed punch incorrect");
        fists.punchDirection(0,-20);fists.attack(0);
        check(fists.layers(1).back().sprite=="PUN3E0","strafe-directed punch incorrect");
    }
    {
        doomfluid::Weapons pistol;pistol.reset(1);
        for(int tic=0;tic<250;++tic){pistol.movement(800,0,0,0,false,false,tic);pistol.tick(1);}
        check(std::abs(pistol.layers(1)[0].transform.x+4)<.1f,"turn sway never reached the source target");
        pistol.reset(1);pistol.movement(0,0,0,0,false,false,0);pistol.tick(1);
        check(std::abs(pistol.layers(1)[0].transform.x)<.001f,"weapon switch retained turn sway");
    }
    {
        doomfluid::Weapons gun;gun.reset(2);gun.effects(false,false,false,false,false,true);
        bool sawGesture=false;
        for(int t=0;t<8000;++t){gun.input(false,false,true);gun.movement(0,0,0,0,false,false,t);gun.tick(2);for(auto&l:gun.layers(.5f)){check(doomweapon::valid(l.transform),"idle hand transform invalid");if(l.sprite=="SH1GZ0"){sawGesture=true;check(gun.layers(.5f).front().sprite=="MRD1H0","idle hand must draw behind shotgun");}}}
        check(sawGesture,"shotgun supporting-hand idle never played");
        gun.shot(2);for(auto&l:gun.layers(1))check(l.sprite!="SH1GZ0","shot did not interrupt idle");
    }
    {
        doomfluid::Weapons w;w.reset(1);
        w.input(false,true);w.tick(1);
        check(w.layers(1).front().sprite=="MRD1G0","grip approach hand missing behind pistol");
        w.input(false,false);for(int t=0;t<16;++t)w.tick(1);
        check(w.layers(1).back().sprite=="P1SGX0","two-handed grip did not settle");
        w.input(false,true);w.tick(1);
        check(w.layers(1).front().sprite=="MRD1H0","grip withdrawal vanished immediately");
        w.input(false,false);for(int t=0;t<5;++t)w.tick(1);
        check(w.layers(1).front().sprite=="MRD1H0","grip withdrawal cut short");
        for(int t=0;t<10;++t)w.tick(1);
        check(w.layers(1).size()==1,"withdrawal never finished");
        w.reset(7);w.effects(false,false,false,false,true);
        w.sawHit(1);w.sawHit(2);
        bool blue=false,green=false;
        for(auto &l:w.layers(1)){blue|=l.bloodTint==1;green|=l.bloodTint==2;}
        check(blue&&green,"chainsaw lost independently coloured blood stains");
    }
    std::array<uint8_t,768> palette{};for(int i=0;i<256;++i)palette[i*3]=palette[i*3+1]=palette[i*3+2]=uint8_t(i);
    auto tan=doomfluid::gloveTranslation(palette.data(),0,true);
    check(tan[112]==55&&tan[126]==79&&tan[127]==1,"classic glove range");
    check(tan[198]==9&&tan[201]==12&&tan[250]==125&&tan[254]==127&&tan[175]==152&&tan[181]==159,"pistol metal and sleeve restoration");
    check(tan[100]==100&&tan[210]==210,"gloves recolored unrelated artwork");
    for(const char* name:{"PL1GA0","PL1GB0","PL1GH0","PLSRA0","PLSRB0","PLSOI0","SH1GH0"})
        check(doomfluid::spriteTranslation(name)==2,"weapon frame lost metal-marker translation");
    for(const char* name:{"PLSOA0","PLSOB0","PL1FA0","BFGMA0"})
        check(doomfluid::spriteTranslation(name)==0,"muzzle artwork incorrectly recolored as gloves");
    for(int color=0;color<=7;++color){auto t=doomfluid::gloveTranslation(palette.data(),color,true);check(t[198]==9&&t[201]==12&&t[175]==152&&t[181]==159&&t[202]==202,"glove choice changed gun material or firing blue");}
    auto black=doomfluid::gloveTranslation(palette.data(),1,false);
    check(black[112]==40&&black[127]==0&&black[198]==198,"black glove gradient");
    for(int w:{1,2,4,5,6,8}) {
        doomfluid::Weapons controller;controller.reset(w);controller.shot(w,1);
        unsigned down=0,up=0;std::set<std::string> frames;
        for(int tick=0;tick<90;++tick){auto layers=controller.layers(.5f);check(!layers.empty(),"missing weapon");for(const auto&layer:layers){check(doomweapon::valid(layer.transform),"invalid transform");frames.insert(layer.sprite);}for(auto&sound:controller.takeSounds()){if(sound=="ShotgunPumpDown")++down;if(sound=="ShotgunPumpUp")++up;}controller.tick(w);}
        auto settled=controller.layers(1);check(settled.size()==(w==5||w==6?2:1)&&settled[0].transform.scaleX==1&&settled[0].transform.x==0,"animation never settled");
        if(w==1)check(frames.count("P1SGJ0")&&frames.count("P1SGI0")&&frames.count("P1SFC0"),"pistol frames skipped");
        if(w==2)check(down==1&&up==1&&frames.count("SH1GH0"),"pump sequence or sound events missing");
        controller.reset(1);check(controller.layers(1).size()==1,"switch leaked an old flash");
    }
    for(int w:{0,3,7}){
        doomfluid::Weapons controller;controller.reset(w);
        for(int tic=0;tic<500;++tic){
            if(tic<250&&tic%8==0){controller.attack(w);if(w==3)controller.shot(w);}
            for(bool bare:{false,true})for(const auto&layer:controller.layers(.5f,bare))check(doomweapon::valid(layer.transform),"held fire generated invalid overlay");
            controller.tick(w);
        }
        if(w==0)check(controller.layers(1,false)[0].sprite=="PUN1A0"&&controller.layers(1,true)[0].sprite=="PUN3A0","fist glove choice lost");
    }
    doomfluid::Weapons bfg;bfg.reset(6);bfg.attack(6);
    doomfluid::Weapons chaingun;chaingun.reset(3);chaingun.shot(3);
    check(chaingun.layers(1).front().sprite=="CH1FA0","chaingun flash covers barrel geometry");
    // At every spin angle the tip's top-center must stay on its orbit;
    // scaling around the bottom moves outer tips behind the opaque disk.
    for(int tic=0;tic<80;++tic){
        if(tic%8==0)chaingun.shot(3);
        for(float fraction:{0.f,.5f,1.f}){
            int tips=0;
            for(const auto& layer:chaingun.layers(fraction)){
                if(layer.sprite.rfind("CH1M",0)!=0&&layer.sprite.rfind("CH2M",0)!=0)continue;
                ++tips;auto t=layer.transform;t.pivotX*=114;t.pivotY*=83;
                auto top=doomweapon::point(t,57,0);
                check(std::abs(top[0]-(t.x+57))<.001f&&std::abs(top[1]-t.y)<.001f,
                    "rotating barrel tip sinks behind the disk");
            }
            check(tips==6,"chaingun lost a rotating barrel tip");
        }
        chaingun.tick(3);
    }
    for(int w:{1,3,4,8}){
        doomfluid::Weapons c;c.reset(w);c.shot(w);bool casing=false,expansion=false;
        for(int tic=0;tic<90;++tic){
            auto layers=c.layers(1);
            for(const auto& l:layers){casing|=l.sprite==(w==8?"SHTCA0":"PISCA0");expansion|=l.sprite=="MI1FE0";}
            if(w==3&&tic==5)check(layers.front().sprite=="CH1FB0"&&layers.front().transform.scaleX<.6f,"chaingun shrinking flash missing");
            if(w==4&&tic==3)check(layers.front().sprite=="MI1FD0","rocket expansion must be behind launcher");
            c.tick(w);
        }
        check(w==4?expansion:casing,"firing casing or rocket expansion missing");
    }
    {
        doomfluid::Weapons rocket;rocket.reset(4);rocket.shot(4);
        rocket.tick(4);auto flash=rocket.layers(1).back().transform;
        for(int tic=2;tic<10;++tic){
            rocket.tick(4);auto layers=rocket.layers(1);const auto &fire=layers.front();
            check(fire.sprite.rfind("MI1F",0)==0,"rocket fire expansion missing");
            check(std::abs(fire.transform.x-flash.x)<.001f&&std::abs(fire.transform.y-flash.y)<.001f,
                  "rocket fire followed launcher recoil instead of source flash position");
            check(fire.transform.rotation==0,"rocket fire inherited launcher rotation");
        }
    }
    for(bool reload:{false,true}){
        doomfluid::Weapons c;c.reset(8);int load=0,close=0;bool shells=false,catchHand=false,split=false;int catchTick=-1;
        for(int tic=0;tic<150;++tic){
            c.input(!reload&&tic<60,reload&&tic<60);c.tick(8);
            auto layers=c.layers(1);
            if(!split&&layers[0].sprite=="SH12J0"){
                split=true;catchTick=tic;
                check(layers[0].transform.x==45&&layers[0].transform.y==45&&layers[0].transform.rotation==50,"SSG split pose changed");
            }
            if(split&&tic==catchTick+1)check(layers[0].sprite=="SH12J0"&&layers[0].transform.x==25&&layers[0].transform.y==25&&layers[0].transform.rotation==35,"SSG fidget took normal reload steps before catching");
            if(split&&tic==catchTick+2)check(layers[0].sprite=="SH12J0"&&layers[0].transform.x==10&&layers[0].transform.rotation==25,"SSG loaded breech vanished before shell ejection");
            if(split&&tic==catchTick+3)check(layers[0].sprite=="SH12F0"&&layers[0].transform.rotation==16,"SSG catch failed to switch to empty breech");
            for(const auto& l:c.layers(1)){shells|=l.sprite=="SHTCA0";catchHand|=l.sprite=="SH12H0"&&l.transform.x<-50;}
            for(const auto& s:c.takeSounds()){load+=s=="SSGLoad";close+=s=="SSGClose";}
        }
        check(split&&shells&&catchHand&&load==1&&close==1,"SSG catch fidget or sound sequence missing");
        check(c.layers(1).size()==1&&c.layers(1)[0].sprite=="SH12A0","SSG catch did not settle");
    }
    {
        doomfluid::Weapons gun;
        gun.reset(2);
        for(int tic=0;tic<60;++tic){
            if(tic==0||tic==15)gun.shot(2);
            gun.input(false,tic>35);
            gun.tick(2,true);
            bool readyFrame=false;
            for(const auto &layer:gun.layers(1))
                if(layer.sprite=="SH1GA0")readyFrame=true;
            check(readyFrame,"tuinshotty entered a pump frame");
            for(const auto &sound:gun.takeSounds())
                check(sound.find("ShotgunPump")==std::string::npos,"tuinshotty played a pump sound");
        }
    }
    for(bool reload:{false,true}){
        doomfluid::Weapons shotgun;shotgun.reset(2);bool caught=false;int down=0,up=0,catchSound=0;
        for(int tic=0;tic<160;++tic){
            shotgun.input(!reload&&tic<90,reload&&tic<90);shotgun.tick(2);
            auto layers=shotgun.layers(1);
            if(tic==80)check(layers[0].sprite=="SH1GH0","held shotgun pump closed before release");
            for(const auto& layer:layers)if(layer.sprite=="MRD1J0")caught=true;
            for(const auto& s:shotgun.takeSounds()){down+=s=="ShotgunPumpDown";up+=s=="ShotgunPumpUp";catchSound+=s=="ShotgunCatch";}
            if(tic==80)check(down==1&&up==0,"held pump repeats or closes sound early");
        }
        check(caught&&catchSound==1&&down==1&&up==1,"shotgun catch or release sequence missing");
        check(shotgun.layers(1)[0].sprite=="SH1GA0","shotgun failed to return after release");
    }
    check(bfg.layers(1)[0].sprite=="BFGMA0"&&bfg.layers(1)[1].sprite=="BFG1A0","BFG rear barrel obscures front casing");
    doomfluid::Weapons plasma;plasma.reset(5);
    check(plasma.layers(1)[0].sprite=="PLSOA0"&&plasma.layers(1)[1].sprite=="PL1GA0","plasma rear barrel obscures front casing");
    for(int tic=0;tic<45;++tic){for(const auto&layer:bfg.layers(1))check(layer.sprite.rfind("BF1F",0)!=0,"BFG fired before gameplay projectile");bfg.tick(6);}
    bfg.shot(6);check(bfg.layers(1).front().sprite=="BF1FA0","BFG release missing");
    {
        doomfluid::Weapons starter;starter.reset(7);
        float lowered=0;bool pulling=false;
        for(int tic=0;tic<40;++tic){
            starter.input(tic==0,false);starter.tick(7);
            auto layers=starter.layers(1);
            if(tic==5)lowered=layers.front().transform.y;
            for(const auto& layer:layers)if(layer.sprite=="SAW1Y0"){
                pulling=true;
                check(lowered>=25 && layers.front().transform.y>=lowered,
                      "chainsaw idle reset starter pose and exposed the third hand");
            }
        }
        check(pulling,"chainsaw starter regression did not exercise pull");
        check(std::abs(starter.layers(1).front().transform.y)<1,"chainsaw starter failed to return to idle");
    }
    for(int weapon=0;weapon<9;++weapon){
        doomfluid::Weapons controller;controller.reset(weapon);std::set<std::string> frames;
        for(int tic=0;tic<400;++tic){
            controller.input(tic<40,tic>=200&&tic<210);
            controller.tick(weapon);
            for(const auto&layer:controller.layers(.5f)){check(doomweapon::valid(layer.transform),"fidget generated invalid transform");frames.insert(layer.sprite);}
        }
        if(weapon==1)check(frames.count("P1SHA0")&&frames.count("P1SGX0")&&frames.count("MRD1H0")&&frames.count("PISCD0"),"pistol slide rack, bullet catch, or grip toggle absent");
        if(weapon==2)check(frames.count("SH1GH0")&&frames.count("SHTCA0"),"manual shotgun pump or ejected shell absent");
        if(weapon==8)check(frames.count("SH12G0"),"manual SSG reload absent");
        if(weapon==3||weapon==5)check(frames.count("MRD1G0"),"inspection hand absent");
        if(weapon==7)check(frames.count("SAW1Y0")&&frames.count("SAW1Z0"),"chainsaw starter pull absent");
        controller.reset(weapon);check(controller.ambientSound()[0]==0,"switch/reset leaked fidget loop");
    }
    for(int weapon=0;weapon<9;++weapon){
        doomfluid::Weapons controller,stationary;controller.reset(weapon);stationary.reset(weapon);
        bool moved=false;
        for(int tic=0;tic<600;++tic){
            const bool active=tic<100;
            controller.movement(active?800.f:0,active?.5f:0,active?8.f:0,active?-4.f:0,active,true,tic);
            controller.tick(weapon);
            stationary.tick(weapon);
            const auto baseline=stationary.layers(1)[0].transform;
            for(const auto& layer:controller.layers(.5f))check(doomweapon::valid(layer.transform),"movement produced invalid transform");
            const auto pose=controller.layers(1)[0].transform;
            if(active&&std::abs(pose.x-baseline.x)>.1f)moved=true;
            if(tic==599)check(std::abs(pose.x-baseline.x)<.01f&&std::abs(pose.y-baseline.y)<.1f,"sway or landing bounce failed to return to rest");
        }
        check(moved,"walking and turning did not move weapon");
    }
    for(float pitch:{-1.55334f,1.55334f}){
        doomfluid::Weapons saw,baseline;saw.reset(7);baseline.reset(7);
        for(int tic=0;tic<150;++tic){saw.movement(0,pitch,0,0,false,false,tic);saw.tick(7);baseline.tick(7);}
        check(std::abs(saw.layers(1)[0].transform.y-baseline.layers(1)[0].transform.y)<3.91f,"chainsaw pitch sway exposes bottom edge");
    }
    for(int held:{1,40}){
        doomfluid::Weapons fists;fists.reset(0);int impacts=0;
        for(int tic=0;tic<70;++tic){
            fists.input(tic<held,false);fists.tick(0);
            auto layers=fists.layers(.5f);
            if(tic==2)check(layers.size()==2&&layers[0].sprite=="PUN3E0"&&layers[1].sprite=="PUN3H0"&&layers[0].flipX,"fist bump layer order or handedness incorrect");
            for(const auto&s:fists.takeSounds())if(s=="FistPuch")++impacts;
            for(const auto&layer:layers)check(doomweapon::valid(layer.transform),"invalid fist fidget transform");
        }
        check(impacts==(held==1?1:2),"fist tap/hold impact sequence incorrect");
        check(fists.layers(1).size()==1&&fists.layers(1)[0].sprite=="PUN3A0","fists did not return to ready");
    }
    {doomfluid::Weapons p;p.reset(5);for(int tic=0;tic<60;++tic){if(tic%3==0)p.shot(5);p.tick(5);for(const auto&layer:p.layers(.5f))check(layer.sprite.substr(0,4)!="PLSR","plasma entered recovery between continuous shots");}}
    {doomfluid::Weapons s;s.reset(2);bool spawned=false;float x=0,y=0;
        for(int tic=0;tic<20&&!spawned;++tic){s.input(true,false);s.tick(2);for(const auto&l:s.layers(1))if(l.sprite=="SHTCA0"){spawned=true;x=l.transform.x;y=l.transform.y;}}
        check(spawned,"shotgun shell not spawned");s.tick(2);
        for(const auto&l:s.layers(1))if(l.sprite=="SHTCA0")check(l.transform.x==x&&l.transform.y==y,"shell moved before its first source movement tick");
        s.tick(2);for(const auto&l:s.layers(1))if(l.sprite=="SHTCA0")check(l.transform.x>x&&l.transform.y<y,"shell did not start moving on its source tick");
    }
    {doomfluid::Weapons c;c.reset(3);c.shot(3);float last=c.ambientLevel();for(int tic=0;tic<60;++tic){c.tick(3);if(tic>5)check(c.ambientLevel()<=last,"chaingun spin volume increased after release");last=c.ambientLevel();}check(c.ambientLevel()<.025f,"chaingun spin sound did not fade to silence");}
    {doomfluid::Weapons c;c.reset(3);
        // Alt starts the idle spin. Primary can interrupt it without releasing alt.
        for(int tic=0;tic<20;++tic){c.input(true,false,true);c.tick(3);}
        check(c.ambientLevel()>.30f,"held alt did not spin idle chaingun");
        for(int burst=0;burst<3;++burst){
            for(int tic=0;tic<12;++tic){c.input(true,false,false);if(tic%4==0)c.shot(3);c.tick(3);}
            check(c.ambientLevel()>.95f,"chaingun did not reach firing speed");
            for(int tic=0;tic<90;++tic){c.input(true,false,true);c.tick(3);check(c.ambientLevel()>.95f,"held alt slowed or reversed chaingun after firing");}
            c.shot(3);check(c.layers(1).front().sprite=="CH1FA0","primary did not resume firing while alt held");
        }
        c.input(false,false,true);for(int tic=0;tic<70;++tic)c.tick(3);
        check(c.ambientLevel()<.025f,"chaingun failed to stop after both buttons released");
        c.input(true,false,true);c.tick(3);c.reset(1);
        check(std::string(c.ambientSound()).empty(),"chaingun spin persisted after switching weapons");
    }
    {doomfluid::Weapons w;w.reset(1);w.effects(false,false,true,false,false);for(int i=0;i<25;++i)w.shot(1);
        for(int i=0;i<6;++i)w.tick(1);const float before=w.barrelEmitters()[0].alpha;w.switchWeapon(2);for(int i=0;i<20;++i)w.tick(2);w.switchWeapon(1);
        check(!w.barrelEmitters().empty(),"holstering lost retained heat");check(w.barrelEmitters()[0].alpha<before,"holstered weapon did not cool");
        w.reset(1);check(w.barrelEmitters().empty(),"new game retained old heat");}
    {doomfluid::Weapons w;w.reset(2);w.effects(false,false,true,false,false);w.shot(2);check(w.barrelEmitters().empty(),"shotgun heat must wait for pump stage");for(int i=0;i<30;++i)w.tick(2);check(!w.barrelEmitters().empty(),"shotgun fumes cooled away before pump completed");}
    {doomfluid::Weapons s;s.reset(8);std::set<int> openingLengths;
        for(int shot=0;shot<40;++shot){s.shot(8);int d=0,j=0;
            for(int tic=0;tic<90;++tic){auto layers=s.layers(1);if(layers.front().sprite=="SH12D0")++d;if(layers.front().sprite=="SH12J0")++j;s.tick(8);}
            openingLengths.insert(d);check(d+j==13,"SSG variant changed total opening duration");
        }check(openingLengths.size()==2,"SSG randomized reload branch never selected");}
    {doomfluid::Weapons w;w.reset(1);w.shot(1);w.ammoEmpty(true);for(int i=0;i<20;++i)w.tick(1);check(w.layers(1)[0].sprite=="P1SGC0","empty pistol slide did not stay open");}
    {doomfluid::Weapons w;w.reset(2);w.effects(true,false,false,false,false);w.shot(2);int puffs=int(w.takeFireSmoke().size());for(int i=0;i<8;++i){w.tick(2);puffs+=int(w.takeFireSmoke().size());}check(puffs==5,"shotgun firing smoke must emit on exactly five source tics");}
    for(int weapon:{0,5,6,7}){doomfluid::Weapons w;w.reset(weapon);w.effects(true,false,false,false,false);w.shot(weapon);for(int i=0;i<30;++i)w.tick(weapon);check(w.takeFireSmoke().empty(),"weapon emitted unsupported firing puffs");}
    // Normal firing cadence must preserve the source sub-threshold heat.
    for(int weapon:{1,2}){doomfluid::Weapons w;w.reset(weapon);w.effects(false,false,true,false,false);
        int visible=0;for(int shot=0;shot<12;++shot){w.shot(weapon);for(int tic=0;tic<(weapon==1?14:35);++tic){w.tick(weapon);if(!w.barrelEmitters().empty())++visible;}}
        check(visible>40,"normal cadence failed to produce barrel fumes");
    }
    for(int weapon:{4,5,6})for(bool use:{false,true}){
        doomfluid::Weapons w;w.reset(weapon);bool hand=false,rocket=false,detached=false;
        for(int t=0;t<180;++t){w.input(false,t==0||t==140,true,use);w.tick(weapon);for(const auto&l:w.layers(.5f)){check(doomweapon::valid(l.transform),"new R gesture invalid");hand|=l.sprite=="MRD1G0"||l.sprite=="SAW1Y0";rocket|=l.sprite=="ROCKA0";detached|=l.sprite=="P1SHE0";}}
        check(use?hand:weapon==4?rocket:weapon==5?detached:hand,"new R gesture missing");
        for(int at:{5,35,65}){w.reset(weapon);for(int t=0;t<at;++t){w.input(false,t==0);w.tick(weapon);}w.shot(weapon);for(int t=0;t<100;++t){w.input(false,false);w.tick(weapon);}for(const auto&l:w.layers(1))check((weapon==4||l.sprite!="ROCKA0")&&l.sprite!="P1SHE0"&&l.sprite!="SAW1Y0","fidget leaked after firing");}
    }
    {doomfluid::Weapons w;w.reset(5);w.input(false,true,false);w.tick(5);w.input(false,false,true);w.tick(5);bool active=false;for(const auto&l:w.layers(1))active|=l.sprite=="MRD1G0";check(active,"R tap lost while raising weapon");}
    {doomfluid::Weapons w;w.reset(4);w.availableRockets(1);w.input(false,true);w.tick(4);for(const auto&l:w.layers(1))check(l.sprite!="ROCKA0","rocket fidget ignored ammo requirement");}
    {doomfluid::Weapons w;w.reset(5);bool thrown=false,highInsert=false,lowInsert=false,pushed=false;
        for(int t=0;t<400;++t){w.input(false,t==0);w.tick(5);for(const auto&e:w.takeGestureSounds()){
            if(e.name=="PlasmaRifleThrew"){thrown=true;check(e.pitch>=3.6f&&e.pitch<=4.1f&&e.volume>=.5f&&e.volume<=.8f,"original plasma release pitch/volume lost");}
            if(e.name=="PlasmaRifleInsert"){highInsert|=e.pitch>=1.1f&&e.pitch<=1.3f;lowInsert|=e.pitch>=.3f&&e.pitch<=.5f;}
            if(e.name=="PlasmaRiflePushed")pushed=e.pitch>=2.1f&&e.pitch<=2.4f;
        }}check(thrown&&highInsert&&lowInsert&&pushed,"original plasma sound stages absent");}
    {doomfluid::Weapons w;w.reset(4);w.shot(4);w.input(false,true,false);w.tick(4);bool rocket=false;for(const auto&l:w.layers(1))rocket|=l.sprite=="ROCKA0";check(rocket,"R cannot start rocket handling while firing");
        for(int t=0;t<18;++t){w.input(false,false);if(t==4)w.shot(4);w.tick(4);bool visible=false;for(const auto&l:w.layers(1))visible|=l.sprite=="ROCKA0";check(visible,"shooting cancelled independent rocket overlay");}}
    {doomfluid::Weapons w;w.reset(3);for(int t=0;t<16;++t){w.input(false,t==0);w.tick(3);}int ring=-1,hand=-1,index=0;for(const auto&l:w.layers(1)){if(l.sprite.rfind("CH1R",0)==0)ring=index;if(l.sprite=="P1SHE0")hand=index;++index;}check(ring>=0&&hand>ring,"manual chaingun hand drawn behind its front disk");}
    {doomfluid::Weapons w;w.reset(3);
        for(int t=0;t<=70;++t){w.input(false,t==0);w.tick(3);}
        check(w.ambientLevel()>.10f,"R flick lost visible momentum before two seconds");
        for(int t=71;t<240;++t){w.input(false,false);w.tick(3);}
        check(w.ambientLevel()<.005f,"manual chaingun flick never settled");}
    for(int again:{17,60}){doomfluid::Weapons w;w.reset(3);bool followup=false;
        for(int t=0;t<130;++t){w.input(false,t==0||t==again);w.tick(3);if(t>=again)for(const auto&l:w.layers(1))followup|=l.overlay==40&&(l.sprite=="MRD1C0"||l.sprite=="MRD1D0");}
        check(followup,"second R tap did not reach an authored spin trick");}
    {doomfluid::Weapons w;w.reset(3);w.input(false,true);w.tick(3);
        for(int t=1;t<=5;++t){w.input(true,false);w.tick(3);}
        check(w.ambientLevel()>.25f,"R program overwrote right-click acceleration");}
    {doomfluid::Weapons w;w.reset(3);
        for(int t=0;t<20;++t){w.input(true,false);w.tick(3);}
        check(w.ambientLevel()>.95f,"right-click failed to reach fast spin speed");
        for(int t=0;t<35;++t){w.input(true,true);w.tick(3);}
        check(w.ambientLevel()<.05f,"right-click spun barrels while the hand held the disk");
        for(int t=0;t<70;++t){w.input(true,false);w.tick(3);}
        check(w.ambientLevel()>.95f,"right-click failed to maintain spin after releasing the disk");}
    {auto barrelAngle=[](const doomfluid::Weapons&w){doomweapon::Transform body,barrel;bool haveBody=false,haveBarrel=false;
        for(const auto&l:w.layers(1)){if(!haveBody&&l.sprite.rfind("CH1G",0)==0){body=l.transform;haveBody=true;}if(!haveBarrel&&l.sprite.rfind("CH1M",0)==0){barrel=l.transform;haveBarrel=true;}}
        check(haveBody&&haveBarrel,"spin direction check lacks physical barrel layers");
        return std::atan2((barrel.y-body.y-20)/20,(barrel.x-body.x+2)/30);
      };
      auto delta=[](float a,float b){return std::remainder(b-a,6.28318530718f);};
      doomfluid::Weapons motor;motor.reset(3);for(int t=0;t<12;++t){motor.input(true,false);motor.tick(3);}
      float before=barrelAngle(motor);motor.tick(3);check(delta(before,barrelAngle(motor))>.01f,"right-click motor spin direction changed");
      doomfluid::Weapons manual;manual.reset(3);for(int t=0;t<50;++t){manual.input(false,t==0);manual.tick(3);}
      before=barrelAngle(manual);manual.tick(3);check(delta(before,barrelAngle(manual))<-.01f,"R flick does not rotate opposite to the motor");
      before=barrelAngle(manual);manual.input(true,false);manual.tick(3);check(delta(before,barrelAngle(manual))>.01f,"right-click did not reverse the R-driven barrels");
      before=barrelAngle(manual);manual.input(false,false);manual.tick(3);check(delta(before,barrelAngle(manual))>.01f,"releasing right-click reversed the coasting barrels");
      before=barrelAngle(manual);manual.input(false,true);manual.tick(3);check(delta(before,barrelAngle(manual))<-.01f,"another R trick did not restore the hand-flick direction");
    }
    for(int stopAt:{2,15,34,40,47,70}){doomfluid::Weapons w;w.reset(4);
        for(int t=0;t<stopAt;++t){w.input(false,t==0);w.tick(4);w.takeSounds();w.takeGestureSounds();}
        w.input(false,true);w.tick(4);
        for(const auto&l:w.layers(1))check(l.sprite!="ROCKA0","second R tap left the tossed rocket visible");
        for(int t=0;t<80;++t){w.input(false,false);if(t==2)w.shot(4);w.tick(4);
            for(const auto&l:w.layers(1)){check(l.sprite!="ROCKA0","cancelled rocket trick restarted after a short R tap");if(t>=15)check(!(l.overlay<=-3&&l.overlay>=-6),"rocket gesture failed to finish putting the hand away");}
            for(const auto&e:w.takeGestureSounds())check(e.name!="RocketThrow"&&e.name!="RocketCatch"&&e.name!="RocketCatchFail","cancelled rocket controller still emitted a toss/catch sound");
        }
        w.input(false,true);w.tick(4);bool restarted=false;for(const auto&l:w.layers(1))restarted|=l.sprite=="ROCKA0";check(restarted,"R could not start a new trick after cancellation");
    }
    if(std::getenv("DOOM_TEST_HAND_TRACE")){doomfluid::Weapons s;s.reset(2);for(int t=0;t<30;++t){s.input(true,false);s.tick(2);for(const auto&l:s.layers(1))if(l.sprite=="MRD1I0"||l.sprite=="SHTCA0")std::cout<<t<<" "<<l.sprite<<" "<<l.transform.x<<" "<<l.transform.y<<" "<<l.transform.rotation<<"\n";}}
    std::cout<<"Fluid animation, movement, shell and glove translation tests passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}

