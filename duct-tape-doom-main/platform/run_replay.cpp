/* Clean gameplay timelines. Independent of classic demos and Camera Director.
   Only forward inputs survive a rewind; checkpoints never use user save slots. */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include <stdexcept>
#include "miniz.h"
extern "C" {
#include "doomstat.h"
#include "p_local.h"
#include "p_tick.h"
#include "p_rewind.h"
#include "p_run_replay.h"
#include "p_fluid.h"
#include "p_digwall.h"
#include "p_solid.h"
#include "p_arena.h"
#include "p_tiny.h"
#include "p_berserk.h"
#include "p_corpse_gibs.h"
#include "p_side_doors.h"
#include "p_bosshealth.h"
#include "g_game.h"
#include "m_misc.h"
#include "m_argv.h"
#include "r_state.h"
#include "w_wad.h"
extern int prndindex,arcade_active,p_fluidfastpistol,p_boostchaingun,p_breakablewalls;
extern boolean gamekeydown[],classicaim;
void (*R_RunReplayView)(float,int);
int (*R_RunReplayLight)(void);
void (*R_FlashlightPutAway)(void);
extern fixed_t attackrange;
}
namespace {
constexpr size_t limit=256u*1024u*1024u;
// Explicit replay schema, not a compilation timestamp. Compatible UI builds
// can play the same file. The legacy tag is the previous compatible release.
constexpr uint32_t replaySchema=0x31524c43u,legacySchema=1485705756u;
enum Mode{Idle,Starting,Recording,Loading,Playing,Finished};
Mode mode=Idle;
std::mutex requests;
int request=0;std::string requestedFile;
std::string status="Ready. Separate from Camera Director.",lastFile;
const char *checkpointPath="RunReplays/.clean-run-checkpoint.dsg";
#define CONFIG(X) X(fastparm) X(respawnparm) X(nomonsters) X(classicmovement) X(uzmovement) X(debugnoclip) X(debuggod) X(debugfly) X(debugnotarget) X(debugnomonsters) X(classicaim) X(p_breakablewalls) X(p_throughwalls) X(p_breachdoors) X(p_wall_damage) X(p_deeperdig) X(p_monster_surface_damage) X(p_player_surface_damage) X(p_fluidweapons) X(p_fluidmonsters) X(p_fluidfastpistol) X(p_boostchaingun) X(p_persistentpursuit) X(p_aggressiveai) X(p_advancedtactics) X(p_destructibledoors) X(p_keydoorshield) X(p_switchdoorshield) X(p_keyarena) X(p_arenaradius) X(p_monsterrecovery) X(sv_chain_collapses) X(sv_hanging_fragments) X(sv_collapse_size) X(tinyJetpack) X(p_timedberserk) X(p_barrelcorpsegibs) X(p_sidewaysdoors) X(p_bossammo) X(p_bossphase) X(g_localrespawn) X(p_adaptiveai)
using Config=std::vector<int>;
Config config(){Config v;
#define GET(vv) v.push_back(int(vv));
CONFIG(GET)
#undef GET
return v;}
void configure(const Config &v){if(v.size()!=config().size())throw std::runtime_error("Different replay settings version");size_t i=0;
#define SET(vv) vv=static_cast<decltype(vv)>(v[i++]);
CONFIG(SET)
#undef SET
}
struct Point{ticcmd_t cmd{};float pitch=0,scale=1;int tic=0,pending=0,aux=0,bullet=0,light=0,aim=0,tiny=0;unsigned char keys[32]{};uint32_t checksum=0;int level=0,rng=0,x=0,y=0,z=0,ammo=0;};
struct Segment{std::vector<unsigned char> save;std::vector<Point> points;Config settings;int rng=0,tic=0;};
std::vector<Segment> segments;
Config liveConfig;
size_t segmentIndex=0,position=0;
unsigned serial=0;
bool inFlight=false,ready=false;
Point point;
uint32_t assetCRC=0;
template<class T> void write(std::vector<unsigned char>&v,const T&t){auto p=(const unsigned char*)&t;v.insert(v.end(),p,p+sizeof t);}
struct Reader{const unsigned char*p;size_t left;void read(void*out,size_t n){if(n>left)throw std::runtime_error("Truncated replay");if(n)memcpy(out,p,n);p+=n;left-=n;}template<class T>T get(){T t{};read(&t,sizeof t);return t;}};
uint32_t assets(){
    if(assetCRC)return assetCRC;
    uint32_t crc=0;
    for(int i=0;i<numlumps;++i){
        crc=mz_crc32(crc,(const unsigned char*)lumpinfo[i].name,8);
        int n=W_LumpLength(i);
        if(n<0||size_t(n)>limit)throw std::runtime_error("Invalid game resource");
        std::vector<unsigned char>b(n);W_ReadLump(i,b.data());
        crc=mz_crc32(crc,b.data(),n);
    }
    /* FluidMonsters is a native feature switch, not a PK3 argument.
       Hash switches independently of any following option or its position. */
    for(const char*flag:{"-fluidmonsters","-solidmaps"}){
        unsigned char enabled=M_CheckParm((char*)flag)!=0;
        crc=mz_crc32(crc,&enabled,1);
    }
    int at=M_CheckParm((char*)"-fluidweapons");
    if(at){
        if(at+1>=myargc||myargv[at+1][0]=='-')throw std::runtime_error("Missing Fluid Weapons filename");
        std::ifstream f(myargv[at+1],std::ios::binary);
        if(!f)throw std::runtime_error("Cannot read Fluid Weapons pack");
        std::array<unsigned char,65536> block;
        while(f){f.read((char*)block.data(),block.size());crc=mz_crc32(crc,block.data(),(mz_ulong)f.gcount());}
        if(!f.eof())throw std::runtime_error("Cannot read Fluid Weapons pack");
    }
    assetCRC=crc?crc:1;return assetCRC;
}
bool allowed(){return gamestate==GS_LEVEL&&!netgame&&!demoplayback&&!demorecording&&!arcade_active&&!r_photoactive;}
void message(const std::string&s){status=s;printf("CLEAN RUN: %s\n",s.c_str());fflush(stdout);}
void capture(Segment&s){RunReplay_ResetActorIds();unsigned char *b=nullptr;int n=G_BuildSaveCheckpoint("CLEAN RUN",&b);s.save.assign(b,b+n);free(b);s.settings=config();s.rng=prndindex;s.tic=P_RewindGameTic();}
void load(Segment&s){configure(s.settings);if(!M_WriteFile((char*)checkpointPath,s.save.data(),(int)s.save.size()))throw std::runtime_error("Cannot write replay checkpoint");ready=false;G_LoadGame((char*)checkpointPath);}
void save(){
    size_t count=0;for(auto&s:segments)count+=s.points.size();if(!count){message("No gameplay recorded.");return;}
    std::vector<unsigned char> raw;write(raw,uint32_t(segments.size()));
    for(auto&s:segments){write(raw,uint32_t(s.save.size()));write(raw,uint32_t(s.points.size()));write(raw,uint32_t(s.settings.size()));write(raw,s.rng);write(raw,s.tic);for(auto v:s.settings)write(raw,v);raw.insert(raw.end(),s.save.begin(),s.save.end());for(auto&p:s.points)write(raw,p);if(raw.size()>limit)throw std::runtime_error("Replay size limit reached");}
    std::vector<unsigned char> packed(mz_compressBound((mz_ulong)raw.size()));mz_ulong n=(mz_ulong)packed.size();if(mz_compress2(packed.data(),&n,raw.data(),(mz_ulong)raw.size(),1)!=MZ_OK)throw std::runtime_error("Cannot compress replay");packed.resize(n);
    std::vector<unsigned char> file;const char magic[8]={'T','U','I','N','R','U','N','1'};file.insert(file.end(),magic,magic+8);write(file,replaySchema);write(file,uint32_t(sizeof(Point)));write(file,uint32_t(sizeof(player_t)));write(file,assets());write(file,uint32_t(raw.size()));write(file,uint32_t(mz_crc32(0,raw.data(),raw.size())));file.insert(file.end(),packed.begin(),packed.end());
    char name[96];time_t now=time(nullptr);tm t{};
#ifdef _WIN32
    localtime_s(&t,&now);
#else
    localtime_r(&now,&t);
#endif
    strftime(name,sizeof name,"RunReplays/run-%Y%m%d-%H%M%S",&t);std::string base=name,path=base+".tcr";for(int i=1;std::filesystem::exists(path);++i)path=base+"-"+std::to_string(i)+".tcr";
    std::string temp=path+".tmp";if(!M_WriteFile((char*)temp.c_str(),file.data(),int(file.size())))throw std::runtime_error("Cannot save replay");std::filesystem::rename(temp,path);lastFile=std::filesystem::absolute(path).string();message("Saved clean run: "+std::to_string(count/TICRATE)+" seconds.");
}
void readFile(const std::string&path){
    auto n=std::filesystem::file_size(path);if(n<32||n>limit)throw std::runtime_error("Invalid replay size");std::vector<unsigned char>b((size_t)n);std::ifstream f(path,std::ios::binary);if(!f.read((char*)b.data(),b.size()))throw std::runtime_error("Cannot read replay");Reader r{b.data(),b.size()};char magic[8];r.read(magic,8);auto buildTag=r.get<uint32_t>();if(memcmp(magic,"TUINRUN1",8)||(buildTag!=replaySchema&&buildTag!=legacySchema)||r.get<uint32_t>()!=sizeof(Point)||r.get<uint32_t>()!=sizeof(player_t)||r.get<uint32_t>()!=assets())throw std::runtime_error("Replay requires a compatible build and matching game files");auto size=r.get<uint32_t>(),crc=r.get<uint32_t>();if(!size||size>limit)throw std::runtime_error("Invalid replay payload");std::vector<unsigned char>raw(size);mz_ulong out=size;if(mz_uncompress(raw.data(),&out,r.p,r.left)!=MZ_OK||out!=size||mz_crc32(0,raw.data(),size)!=crc)throw std::runtime_error("Damaged replay");Reader data{raw.data(),raw.size()};auto count=data.get<uint32_t>();if(!count||count>128)throw std::runtime_error("Invalid replay levels");std::vector<Segment> parsed;
    for(unsigned i=0;i<count;++i){Segment s;auto bytes=data.get<uint32_t>(),points=data.get<uint32_t>(),settings=data.get<uint32_t>();s.rng=data.get<int>();s.tic=data.get<int>();if((settings<35||settings>config().size())||points>504000||bytes<48||bytes>data.left)throw std::runtime_error("Invalid replay checkpoint");for(unsigned j=0;j<settings;++j)s.settings.push_back(data.get<int>());s.settings.resize(config().size(),0);s.save.resize(bytes);data.read(s.save.data(),bytes);if(size_t(points)*sizeof(Point)>data.left)throw std::runtime_error("Invalid replay inputs");s.points.resize(points);data.read(s.points.data(),points*sizeof(Point));for(auto&p:s.points)if(!std::isfinite(p.pitch)||!std::isfinite(p.scale)||p.scale<.01f||p.scale>1||p.pending<0||p.pending>wp_nochange)throw std::runtime_error("Invalid replay command");parsed.push_back(std::move(s));}
    if(data.left)throw std::runtime_error("Unexpected replay data");segments=std::move(parsed);lastFile=std::filesystem::absolute(path).string();
}
void stop(){inFlight=false;if(mode==Recording){save();mode=Idle;}else if(mode!=Idle){mode=Idle;if(!liveConfig.empty())configure(liveConfig);memset(gamekeydown,0,256*sizeof(boolean));P_TinyRelease();P_BulletTimeReset();if(R_WeaponAux)R_WeaponAux(0,0,0);gameaction=ga_nothing;message("Replay stopped. Gameplay resumed.");}P_RewindClear();}
void fail(const std::exception&e){mode=Idle;inFlight=false;ready=false;if(!liveConfig.empty())configure(liveConfig);message(std::string("Replay error: ")+e.what());}
}
extern "C" {
void RunReplay_Record(){std::lock_guard<std::mutex>l(requests);request=1;}
void RunReplay_Stop(){std::lock_guard<std::mutex>l(requests);request=2;}
void RunReplay_PlayLatest(){std::lock_guard<std::mutex>l(requests);request=3;}
void RunReplay_PlayFile(const char*path){std::lock_guard<std::mutex>l(requests);requestedFile=path?path:"";request=4;}
int RunReplay_Recording(){return mode==Recording;}
int RunReplay_Simulating(){return mode==Recording||mode==Playing;}
int RunReplay_Playing(){return mode==Playing||mode==Loading||mode==Finished;}
int RunReplay_Service(){
    static bool registered=[](){std::atexit(RunReplay_Shutdown);return true;}();
    try{int action;std::string path;{std::lock_guard<std::mutex>l(requests);action=request;request=0;path=requestedFile;}
        if(action==2)stop();
        if(action==1){stop();liveConfig.clear();if(!allowed()){message("Start a single-player level first.");return 0;}std::filesystem::create_directories("RunReplays");assets();segments.clear();segments.emplace_back();capture(segments.back());segmentIndex=position=0;mode=Starting;load(segments[0]);message("Preparing clean recording checkpoint...");}
        if(action==3||action==4){stop();if(netgame||demoplayback||demorecording||arcade_active){message("Replay is available in local single player.");return 0;}std::filesystem::create_directories("RunReplays");if(action==3){path=lastFile;if(path.empty()){std::filesystem::file_time_type latest=std::filesystem::file_time_type::min();for(auto&e:std::filesystem::directory_iterator("RunReplays"))if(e.path().extension()==".tcr"&&e.last_write_time()>latest){latest=e.last_write_time();path=e.path().string();}}}if(path.empty()){message("No saved clean runs yet.");return 0;}readFile(path);liveConfig=config();segmentIndex=position=0;mode=Loading;load(segments[0]);message("Loading clean run...");}
        if(mode==Finished)return 1;
        if(mode==Playing&&(gameaction==ga_newgame||gameaction==ga_loadgame||gameaction==ga_playdemo)){auto action=gameaction;stop();gameaction=action;}
        if(mode==Playing){configure(segments[segmentIndex].settings);if(position>=segments[segmentIndex].points.size()&&!menuactive&&!paused){if(segmentIndex+1<segments.size()){++segmentIndex;position=0;mode=Loading;load(segments[segmentIndex]);}else{mode=Finished;gameaction=ga_nothing;message("Replay finished. F4 > Run Replays > Stop replay.");return 1;}}}
        if(mode==Recording&&(gameaction==ga_newgame||gameaction==ga_loadgame||gameaction==ga_playdemo)){stop();}
    }catch(const std::exception&e){fail(e);}return 0;
}
void RunReplay_Loaded(){
    if(mode!=Starting&&mode!=Loading)return;
    /* P_SpawnPuff also runs for homing-rocket trails, outside LineAttack.
       A melee range left over from an earlier run must not change its state. */
    attackrange=0;
    RunReplay_ResetActorIds();
    prndindex=segments[segmentIndex].rng;
    P_RewindSetGameTic(segments[segmentIndex].tic);
    serial=r_levelserial;ready=true;P_BulletTimeReset();
}
int RunReplay_BeforeTick(){
    inFlight=false;try{
    if(mode==Starting||mode==Loading){if(!ready||(R_RewindReady&&!R_RewindReady()))return 0;mode=mode==Starting?Recording:Playing;message(mode==Recording?"Recording clean run. Hold Z to erase mistakes.":"Playing clean run.");}
    if(mode!=Recording&&mode!=Playing)return mode!=Finished;
    if(paused||menuactive||r_photoactive)return 0;
    if(mode==Recording){if(!allowed()){stop();return 1;}if(serial!=r_levelserial){if(segments.size()>=128){stop();return 1;}segments.emplace_back();++segmentIndex;position=0;capture(segments.back());serial=r_levelserial;}if(config()!=segments[segmentIndex].settings){stop();message("Recording saved: gameplay settings changed.");return 1;}point={};point.cmd=players[consoleplayer].cmd;point.pitch=tourpitch;point.scale=P_WorldTimeScale();point.tic=P_RewindGameTic();point.pending=players[consoleplayer].pendingweapon;
        // Store the absolute setting so a rewind branch need not replay toggle events.
        point.aux=(p_runaux&~(RUN_AUX_SHOTTY_STATE|RUN_AUX_SHOTTY_ON|RUN_AUX_CYBER_BARREL|RUN_AUX_MUZZLE_MASK|RUN_AUX_SHOTTY_22))|RUN_AUX_SHOTTY_STATE;
        point.aux|=P_MuzzleMask()<<RUN_AUX_MUZZLE_SHIFT;
        if(R_VoxelCyber && R_VoxelCyber())point.aux|=RUN_AUX_CYBER_BARREL;
        if(players[consoleplayer].cheats&CF_TUINSHOTTY)point.aux|=RUN_AUX_SHOTTY_ON;
        point.bullet=P_BulletTimeActive();point.light=R_RunReplayLight?R_RunReplayLight():0;point.aim=freeaim;point.tiny=P_TinyInput();for(int i=0;i<256;++i)if(gamekeydown[i])point.keys[i/8]|=1<<(i%8);}
    else {auto&s=segments[segmentIndex];if(position>=s.points.size()){if(segmentIndex+1<segments.size()){++segmentIndex;position=0;mode=Loading;load(segments[segmentIndex]);return 0;}mode=Finished;gameaction=ga_nothing;message("Replay finished. F4 > Run Replays > Stop replay.");return 0;}point=s.points[position];p_runaux=point.aux;
        if(point.aux&RUN_AUX_SHOTTY_STATE){
            auto &cheats=players[consoleplayer].cheats;
            cheats=(cheats&~CF_TUINSHOTTY)|((point.aux&RUN_AUX_SHOTTY_ON)?CF_TUINSHOTTY:0);
        }
        players[consoleplayer].cmd=point.cmd;players[consoleplayer].pendingweapon=(weapontype_t)point.pending;tourpitch=point.pitch;freeaim=(boolean)point.aim;P_BulletTimeSet(point.bullet);P_TinySetInput(point.tiny);for(int i=0;i<256;++i)gamekeydown[i]=(boolean)((point.keys[i/8]>>(i%8))&1);if(R_RunReplayView)R_RunReplayView(point.pitch,point.light);if(R_WeaponAux)R_WeaponAux(point.aux&1,point.aux&2,point.aux&4);}
    inFlight=true;return 1;
    }catch(const std::exception&e){fail(e);return 0;}
}
void RunReplay_AfterTick(){
    if(!inFlight)return;
    inFlight=false;
    try{
        uint32_t crc=RunReplay_Checksum();
        if(mode==Recording){
            point.checksum=crc;point.level=leveltime;point.rng=prndindex;
            point.x=players[0].mo->x;point.y=players[0].mo->y;point.z=players[0].mo->z;
            point.ammo=players[0].ammo[am_clip];
            segments[segmentIndex].points.push_back(point);
            position=segments[segmentIndex].points.size();
            size_t bytes=0;for(auto&s:segments)bytes+=s.save.size()+s.points.size()*sizeof(Point);
            if(position>=504000||bytes>128u*1024u*1024u)stop();
        }else if(mode==Playing){
            if(crc!=point.checksum){
                printf("REPLAY MISMATCH tick %zu CRC %u/%u level %d/%d RNG %d/%d xyz %d,%d,%d / %d,%d,%d\n",
                    position,point.checksum,crc,point.level,leveltime,point.rng,prndindex,
                    point.x,point.y,point.z,players[0].mo->x,players[0].mo->y,players[0].mo->z);
                mode=Finished;gameaction=ga_nothing;
                message("Replay diverged at tick "+std::to_string(position)+". Stop replay to resume.");
            }else ++position;
        }
    }catch(const std::exception&e){fail(e);}
}
size_t RunReplay_Cursor(){return mode==Recording?segments[segmentIndex].points.size():0;}
void RunReplay_Branch(size_t cursor){if(mode==Recording&&cursor<segments[segmentIndex].points.size()){segments[segmentIndex].points.resize(cursor);position=cursor;}}
int RunReplay_LogicalTic(){return mode==Playing?point.tic:gametic;}
int RunReplay_AdvanceMore(int previousLevelTime){
    // Consume the slow-motion input substeps in one playback tick. Aim and
    // buffered fire still follow the saved inputs; presentation runs normally.
    return mode==Playing&&point.bullet&&leveltime==previousLevelTime&&position<segments[segmentIndex].points.size()&&!paused&&!menuactive;
}
float RunReplay_TimeScale(){return point.scale;}
float RunReplay_Seconds(){size_t n=0;if(mode==Playing||mode==Finished){for(size_t i=0;i<segmentIndex;++i)n+=segments[i].points.size();n+=position;}else for(auto&s:segments)n+=s.points.size();return float(n)/TICRATE;}
const char*RunReplay_Status(){return status.c_str();}
const char*RunReplay_LastFile(){return lastFile.c_str();}
void RunReplay_Shutdown(){try{if(mode==Recording)stop();}catch(const std::exception&e){fail(e);}}
uint32_t RunReplay_Checksum(){uint32_t crc=0;
#define HASH(v) {auto value=(v);crc=mz_crc32(crc,(const unsigned char*)&value,sizeof value);}
    HASH(leveltime);HASH(prndindex);auto&p=players[consoleplayer];HASH(p.health);HASH(p.armorpoints);HASH(p.readyweapon);HASH(p.pendingweapon);HASH(p.killcount);HASH(p.itemcount);HASH(p.secretcount);for(auto v:p.ammo){HASH(v);}for(auto v:p.powers){HASH(v);}
    for(thinker_t*t=thinkercap.next;t!=&thinkercap;t=t->next)if(t->function.acp1==(actionf_p1)P_MobjThinker){auto*m=(mobj_t*)t;HASH(m->x);HASH(m->y);HASH(m->z);HASH(m->momx);HASH(m->momy);HASH(m->momz);HASH(m->angle);HASH(m->health);HASH(m->type);HASH(m->flags);HASH(m->tics);HASH(m->state-states);HASH(m->reactiontime);HASH(m->threshold);HASH(m->movecount);}
    for(int i=0;i<numsectors;++i){HASH(sectors[i].floorheight);HASH(sectors[i].ceilingheight);HASH(sectors[i].lightlevel);HASH(sectors[i].special);}for(int i=0;i<numlines;++i){/* ML_MAPPED is discovered by rendering and depends on frame rate. */HASH(lines[i].flags&~ML_MAPPED);HASH(lines[i].special);}
#undef HASH
    return crc;}
}
