/* Local, bounded undo history. World payloads retain their original addresses;
   allocator metadata, GPU resources, input devices and real clocks never rewind. */
#include <algorithm>
#include <cstring>
#include <deque>
#include <memory>
#include <vector>
#include <new>
#include <stdexcept>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include "miniz.h"
void rewindWorkerPriority();
extern "C" {
#include "doomstat.h"
#include "d_event.h"
#include "p_local.h"
#include "p_rewind.h"
#include "p_bosshealth.h"
#include "p_run_replay.h"
#include "r_state.h"
#include "z_zone.h"
#include "s_sound.h"
#include "m_argv.h"
extern int arcade_active,prndindex,rndindex,validcount;
void G_RewindState(void),P_SpecialRewindState(void),P_MobjRewindState(void);
void P_FluidRewindState(void),P_EnemyRewindState(void),P_NoticeRewindState(void);
void P_InterRewindState(void),P_WeaponRewindState(void),P_DigRewindState(void);
void P_ArenaRewindState(void),P_TimeRewindState(void),ST_RewindState(void);
void SV_RewindState(void);
void S_StopEffects(void);
int p_rewind=1;
void (*R_RewindState)(void);
void (*R_RewindRestored)(void);
void (*R_RewindSilence)(void);
int (*R_RewindReady)(void);
}
namespace {
constexpr size_t budget=128u*1024u*1024u;
constexpr int historyTics=20*TICRATE;
struct Block {void *payload;int size,tag;void **owner;};
struct Attachment {
    void *object;size_t bytes;void (*restore)(void*),(*destroy)(void*);
};
struct Frame {
    int tic=0,logicTic=0;size_t rawSize=0,bytes=0;
    size_t runCursor=0;
    std::vector<Block> blocks;
    std::vector<unsigned char> packed;
    std::vector<Attachment> attached;
    ~Frame(){for(auto &a:attached)a.destroy(a.object);for(auto &b:blocks)Z_RewindRelease(b.payload);}
};
// Only an immutable byte copy crosses this boundary. Heap references, visual
// attachments, history ordering and all restores remain on the game thread.
class Compressor {
    std::mutex mutex;
    std::condition_variable changed;
    std::vector<unsigned char> input,output;
    bool stop=false,ready=false,done=false,ok=false;
    size_t size=0;
    std::thread thread;
    void work(){
        rewindWorkerPriority();
        std::unique_lock<std::mutex> lock(mutex);
        for(;;){
            changed.wait(lock,[&]{return stop||ready;});if(stop)return;
            ready=false;lock.unlock();
            bool success=false;size_t compressed=0;
            try{
                output.resize(mz_compressBound((mz_ulong)input.size()));mz_ulong n=(mz_ulong)output.size();
                success=mz_compress2(output.data(),&n,input.data(),(mz_ulong)input.size(),1)==MZ_OK;compressed=n;
            }catch(const std::exception&){}
            lock.lock();ok=success;size=compressed;done=true;changed.notify_all();
        }
    }
public:
    Compressor():thread([this]{work();}){}
    ~Compressor(){ {std::lock_guard<std::mutex> lock(mutex);stop=true;}changed.notify_all();thread.join(); }
    void submit(std::vector<unsigned char> &bytes){
        std::lock_guard<std::mutex> lock(mutex);input.swap(bytes);done=false;ready=true;changed.notify_all();
    }
    bool finish(std::vector<unsigned char> &bytes,std::vector<unsigned char> *packed){
        std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return done;});
        if(packed&&ok)packed->assign(output.data(),output.data()+size);
        bytes.swap(input);done=false;return ok;
    }
};
std::deque<std::unique_ptr<Frame>> history;
std::vector<unsigned char> raw;
std::unique_ptr<Compressor> compressor;
std::unique_ptr<Frame> pending;
Frame *collecting;
size_t cursor=0,memory=0,sharedMemory=0;
bool restoring=false,held=false,active=false,failed=false;
unsigned serial=~0u;
int logicOffset=0;
bool allowed(){return p_rewind&&!failed&&gamestate==GS_LEVEL&&!netgame&&!demoplayback&&!demorecording&&!arcade_active&&!RunReplay_Playing();}
void removeFirst(){memory-=history.front()->bytes;history.pop_front();}
void removeLast(){memory-=history.back()->bytes;history.pop_back();}
void finishPending(bool keep){
    if(!pending)return;
    bool ok=compressor->finish(raw,keep?&pending->packed:nullptr);
    auto frame=std::move(pending);
    if(!keep)return;
    if(!ok)throw std::runtime_error("rewind compression failed");
    frame->bytes+=frame->packed.size()+frame->blocks.capacity()*sizeof(Block)+sizeof(Frame);
    memory+=frame->bytes;history.push_back(std::move(frame));
}
void state(){
    REWIND_STATE(players);REWIND_STATE(leveltime);REWIND_STATE(thinkercap);
    REWIND_STATE(prndindex);REWIND_STATE(rndindex);REWIND_STATE(validcount);
    REWIND_STATE(totalkills);REWIND_STATE(totalitems);REWIND_STATE(totalsecret);
    G_RewindState();P_SpecialRewindState();P_MobjRewindState();
    P_FluidRewindState();P_EnemyRewindState();P_NoticeRewindState();
    P_InterRewindState();P_WeaponRewindState();P_DigRewindState();
    P_ArenaRewindState();P_BossHealthRewindState();P_TimeRewindState();ST_RewindState();SV_RewindState();
    if(R_RewindState)R_RewindState();
}
void visit(void *payload,int size,int tag,void **owner,void*){
    Block block{payload,size,tag,owner};
    collecting->blocks.push_back(block);Z_RewindRetain(payload);
    P_RewindBytes(payload,size);
}
void restore(Frame &frame){
    auto started=std::chrono::steady_clock::now();
    raw.resize(frame.rawSize);mz_ulong size=(mz_ulong)raw.size();
    if(mz_uncompress(raw.data(),&size,frame.packed.data(),(mz_ulong)frame.packed.size())!=MZ_OK||size!=raw.size())
        throw std::runtime_error("invalid rewind snapshot");
    auto inflated=std::chrono::steady_clock::now();
    /* Validate before touching live memory. These snapshots are session-local. */
    size_t heapSize=0;for(auto &b:frame.blocks){if(b.size<0||size_t(b.size)>raw.size()-heapSize)throw std::runtime_error("invalid rewind payload");heapSize+=b.size;}
    Z_RewindRetireLevel();
    cursor=0;
    for(auto &b:frame.blocks){memcpy(b.payload,raw.data()+cursor,b.size);cursor+=b.size;}
    for(auto &b:frame.blocks)Z_RewindRestore(b.payload,b.tag,b.owner);
    auto heap=std::chrono::steady_clock::now();
    restoring=true;state();restoring=false;
    auto stateDone=std::chrono::steady_clock::now();
    if(cursor!=raw.size())throw std::runtime_error("rewind state layout changed");
    for(auto &a:frame.attached)a.restore(a.object);
    gameaction=ga_nothing;
    logicOffset=frame.logicTic-gametic;
    RunReplay_Branch(frame.runCursor);
    if(R_RewindRestored)R_RewindRestored();
    if(M_CheckParm((char*)"-profilerewind")){
        auto ended=std::chrono::steady_clock::now();
        auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        printf("REWIND restore tic %d raw %zu inflate %.3f heap %.3f state %.3f attachments %.3f total %.3f ms\n",frame.tic,frame.rawSize,ms(started,inflated),ms(inflated,heap),ms(heap,stateDone),ms(stateDone,ended),ms(started,ended));
    }
}
}
extern "C" {
int P_RewindRestoring(void){return restoring;}
void P_RewindBytes(void *data,size_t size){
    if(restoring){
        if(cursor>raw.size()||size>raw.size()-cursor)throw std::runtime_error("rewind state overflow");
        if(size)memcpy(data,raw.data()+cursor,size);cursor+=size;
    }else if(collecting){
        size_t at=raw.size();if(size>budget||at>budget-size)throw std::bad_alloc();
        raw.resize(at+size);if(size)memcpy(raw.data()+at,data,size);
    }
}
void P_RewindAttach(void *object,size_t bytes,void (*restoreObject)(void*),void (*destroy)(void*)){
    try {collecting->attached.push_back({object,bytes,restoreObject,destroy});}
    catch(...){destroy(object);throw;}
    collecting->bytes+=bytes;
}
void P_RewindClear(void){
    finishPending(false);
    active=held=false;history.clear();memory=0;raw.clear();serial=r_levelserial;logicOffset=0;
    failed=false;restoring=false;collecting=nullptr;
}
void P_RewindKey(int down){held=down&&allowed();}
int P_RewindActive(void){return active&&allowed();}
float P_RewindSeconds(void){return history.empty()?0.f:float((pending?pending->tic:history.back()->tic)-history.front()->tic)/TICRATE;}
void P_RewindSharedBytes(size_t bytes,int retain){if(retain)sharedMemory+=bytes;else sharedMemory-=bytes;}
size_t P_RewindMemory(void){return memory+sharedMemory+Z_RewindRetiredBytes()+(pending?pending->bytes+pending->rawSize*2+pending->blocks.capacity()*sizeof(Block)+sizeof(Frame):0);}
int P_RewindGameTic(void){return RunReplay_Playing()?RunReplay_LogicalTic():gametic+logicOffset;}
void P_RewindSetGameTic(int tic){logicOffset=tic-gametic;}
void P_RewindCapture(void){
    if(!allowed()||gameaction!=ga_nothing||active)return;
    if(R_RewindReady&&!R_RewindReady())return;
    if(serial!=r_levelserial)P_RewindClear();
    Z_RewindClearHistory=P_RewindClear;
    if((pending&&pending->tic==leveltime)||(!pending&&!history.empty()&&history.back()->tic==leveltime))return;
    try {
        finishPending(true);
        auto frame=std::make_unique<Frame>();frame->tic=leveltime;frame->logicTic=P_RewindGameTic();collecting=frame.get();
        frame->runCursor=RunReplay_Cursor();
        raw.clear();Z_RewindVisit(visit,nullptr);state();collecting=nullptr;
        frame->rawSize=raw.size();
        // The reference path is retained for repeatable performance comparisons.
        if(M_CheckParm((char*)"-sync-rewind")){
            frame->packed.resize(mz_compressBound((mz_ulong)raw.size()));mz_ulong size=(mz_ulong)frame->packed.size();
            if(mz_compress2(frame->packed.data(),&size,raw.data(),(mz_ulong)raw.size(),1)!=MZ_OK)throw std::bad_alloc();
            frame->packed.resize(size);frame->packed.shrink_to_fit();
            frame->bytes+=size+frame->blocks.capacity()*sizeof(Block)+sizeof(Frame);memory+=frame->bytes;history.push_back(std::move(frame));
        }else{
            if(!compressor)compressor=std::make_unique<Compressor>();
            compressor->submit(raw);pending=std::move(frame);
        }
        while(history.size()>1&&(P_RewindMemory()>budget||leveltime-history.front()->tic>historyTics||Z_FreeMemory()<8*1024*1024))removeFirst();
    }catch(const std::exception&){
        collecting=nullptr;P_RewindClear();failed=true;
        players[consoleplayer].message=(char*)"REWIND HISTORY DISABLED: MEMORY LIMIT";
    }
}
int P_RewindTicker(void){
    if(!allowed()||serial!=r_levelserial) {if(!history.empty()||active)P_RewindClear();return 0;}
    if(!held||paused||menuactive||r_photoactive||
        (gameaction!=ga_nothing&&gameaction!=ga_completed&&gameaction!=ga_victory)) {
        if(active){active=false;if(R_RewindRestored)R_RewindRestored();}
        return 0;
    }
    try {
        finishPending(true);
        if(history.empty())return 0;
        if(!active){active=true;S_StopEffects();if(R_RewindSilence)R_RewindSilence();}
        if(history.size()>1)removeLast();
        restore(*history.back());
    }catch(const std::exception &){
        P_RewindClear();failed=true;
        players[consoleplayer].message=(char*)"REWIND STOPPED: STATE RESTORE FAILED";
    }
    return 1;
}
}
